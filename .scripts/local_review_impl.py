#!/usr/bin/env python3

from __future__ import annotations

import argparse
import ast
import contextlib
import datetime as dt
import difflib
import fcntl
import http.server
import json
import os
import re
import shutil
import socketserver
import subprocess
import sys
import tempfile
import urllib.parse
import uuid
import webbrowser
from importlib import util as importlib_util
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
ASSETS_DIR = ROOT / "scripts" / "local_review_assets"
STATE_VERSION = 1
_SYNC_DOC_TITLES_MOD: Any = None
VALID_STATUSES = ("doc_review", "ready", "changes_requested", "approved", "integrated", "merged", "rejected")
VALID_REVIEW_ACTIONS = ("approve", "request_changes", "comment", "reject", "pass_doc_review")
ISSUE_BRANCH_RE = re.compile(r"(?:^|/)issue/(\d+)(?:[-_/]|$)")
SAME_PATH_HEADER_RE = re.compile(r'^diff --git ("?)a/(.*)\1 \1b/\2\1$')
HUNK_HEADER_RE = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@(.*)$")
GITHUB_REMOTE_RE = re.compile(
    r"(?:git@github\.com:|https?://github\.com/)([^/\s]+/[^/\s]+?)(?:\.git)?$"
)
SUGGESTION_BLOCK_RE = re.compile(r"```suggestion\r?\n(.*?)```", re.DOTALL)
CPP_EXTS = (".cpp", ".hpp", ".h", ".cc", ".cxx")
ARTIFACT_SUBDIRS = ("investigations", "evidence")
ARTIFACT_ISSUE_RE = re.compile(r"^(?:issue-)?(\d+)(?:-.*)?$")


class LocalReviewError(RuntimeError):
    pass


def _load_sync_doc_titles_module() -> Any:
    global _SYNC_DOC_TITLES_MOD
    if _SYNC_DOC_TITLES_MOD is None:
        mod_path = Path(__file__).resolve().with_name("sync_doc_titles_impl.py")
        spec = importlib_util.spec_from_file_location("sync_doc_titles_impl", mod_path)
        if spec is None or spec.loader is None:
            raise LocalReviewError(f"failed to load {mod_path}")
        mod = importlib_util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        _SYNC_DOC_TITLES_MOD = mod
    return _SYNC_DOC_TITLES_MOD


def now_iso() -> str:
    return dt.datetime.now().astimezone().isoformat(timespec="seconds")


def new_id(prefix: str) -> str:
    return f"{prefix}_{uuid.uuid4().hex[:10]}"


def default_batch_name() -> str:
    return f"batch/{dt.datetime.now().astimezone().strftime('%Y%m%d')}"


def run_git(
    args: list[str],
    cwd: Path | None = None,
    check: bool = True,
) -> subprocess.CompletedProcess[str]:
    raw = subprocess.run(
        ["git", *args],
        cwd=str(cwd or ROOT),
        capture_output=True,
    )
    proc = subprocess.CompletedProcess(
        raw.args, raw.returncode,
        raw.stdout.decode("utf-8", errors="replace"),
        raw.stderr.decode("utf-8", errors="replace"),
    )
    if check and proc.returncode != 0:
        detail = (proc.stderr or proc.stdout).strip()
        raise LocalReviewError(f"git {' '.join(args)} failed: {detail}")
    return proc


def git_common_dir(repo_dir: Path | None = None) -> Path:
    base = repo_dir or ROOT
    raw = run_git(["rev-parse", "--git-common-dir"], cwd=base).stdout.strip()
    path = Path(raw)
    if not path.is_absolute():
        path = (base / path).resolve()
    return path


def git_toplevel(repo_dir: Path | None = None) -> Path:
    base = repo_dir or ROOT
    return Path(run_git(["rev-parse", "--show-toplevel"], cwd=base).stdout.strip()).resolve()


def storage_dir(repo_dir: Path | None = None, create: bool = True) -> Path:
    override = os.environ.get("LOCAL_REVIEW_DIR", "").strip()
    if override:
        directory = Path(override).expanduser().resolve()
    else:
        directory = git_common_dir(repo_dir) / "local-review"
    if create:
        directory.mkdir(parents=True, exist_ok=True)
    return directory


def state_path(repo_dir: Path | None = None, create: bool = True) -> Path:
    return storage_dir(repo_dir, create=create) / "state.json"


def empty_state() -> dict[str, Any]:
    return {"version": STATE_VERSION, "items": {}, "batches": {}}


def load_state_unlocked(path: Path) -> dict[str, Any]:
    if not path.is_file():
        return empty_state()
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        return empty_state()
    data.setdefault("version", STATE_VERSION)
    data.setdefault("items", {})
    data.setdefault("batches", {})
    return data


def save_state_unlocked(path: Path, state: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp_path = path.with_suffix(".json.tmp")
    tmp_path.write_text(
        json.dumps(state, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    os.replace(tmp_path, path)


@contextlib.contextmanager
def locked_state(repo_dir: Path | None = None, write: bool = True):
    path = state_path(repo_dir, create=write)
    if not write and not path.is_file():
        yield empty_state()
        return
    lock_file = path.with_suffix(".lock")
    if write:
        lock_file.parent.mkdir(parents=True, exist_ok=True)
    elif not lock_file.exists():
        yield load_state_unlocked(path)
        return
    mode = "a+" if write else "r"
    with open(lock_file, mode, encoding="utf-8") as fh:
        fcntl.flock(fh.fileno(), fcntl.LOCK_EX if write else fcntl.LOCK_SH)
        try:
            state = load_state_unlocked(path)
            yield state
            if write:
                save_state_unlocked(path, state)
        finally:
            fcntl.flock(fh.fileno(), fcntl.LOCK_UN)


def current_branch(repo_dir: Path | None = None) -> str:
    branch = run_git(["rev-parse", "--abbrev-ref", "HEAD"], cwd=repo_dir).stdout.strip()
    if branch == "HEAD" or not branch:
        raise LocalReviewError("HEAD is detached; pass --branch explicitly")
    return branch


def branch_exists(branch: str, repo_dir: Path | None = None) -> bool:
    proc = run_git(["show-ref", "--verify", "--quiet", f"refs/heads/{branch}"], cwd=repo_dir, check=False)
    return proc.returncode == 0


def ref_exists(ref: str, repo_dir: Path | None = None) -> bool:
    proc = run_git(["rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}"], cwd=repo_dir, check=False)
    return proc.returncode == 0


def resolve_commit(ref: str, repo_dir: Path | None = None) -> str:
    return run_git(["rev-parse", "--verify", "--end-of-options", f"{ref}^{{commit}}"], cwd=repo_dir).stdout.strip()


def short_sha(sha: str) -> str:
    return sha[:7] if sha else ""


def extract_issue_number(branch: str) -> int | None:
    match = ISSUE_BRANCH_RE.search(branch)
    return int(match.group(1)) if match else None


def github_repo_slug(repo_dir: Path | None = None) -> str:
    proc = run_git(["remote", "get-url", "origin"], cwd=repo_dir, check=False)
    if proc.returncode != 0:
        return ""
    match = GITHUB_REMOTE_RE.search(proc.stdout.strip())
    return match.group(1) if match else ""


def default_branch_title(base: str, branch: str, repo_dir: Path | None = None) -> str:
    proc = run_git(["log", "--reverse", "--format=%s", f"{base}..{branch}"], cwd=repo_dir, check=False)
    lines = [line.strip() for line in proc.stdout.splitlines() if line.strip()]
    if lines:
        return lines[0]
    fallback = run_git(["log", "-1", "--format=%s", branch], cwd=repo_dir, check=False).stdout.strip()
    return fallback or branch


def branch_commits(base: str, branch: str, repo_dir: Path | None = None) -> list[dict[str, str]]:
    if not ref_exists(base, repo_dir) or not ref_exists(branch, repo_dir):
        return []
    proc = run_git(
        ["log", "--reverse", "--format=%H%x1f%h%x1f%s%x1f%an%x1f%cI", f"{base}..{branch}"],
        cwd=repo_dir,
        check=False,
    )
    commits: list[dict[str, str]] = []
    for line in proc.stdout.splitlines():
        parts = line.split("\x1f")
        if len(parts) != 5:
            continue
        commits.append(
            {
                "sha": parts[0],
                "short_sha": parts[1],
                "subject": parts[2],
                "author": parts[3],
                "date": parts[4],
            }
        )
    return commits


def branch_diffstat(base: str, branch: str, repo_dir: Path | None = None) -> dict[str, int]:
    if not ref_exists(base, repo_dir) or not ref_exists(branch, repo_dir):
        return {"files": 0, "additions": 0, "deletions": 0}
    proc = run_git(["diff", "--numstat", f"{base}...{branch}"], cwd=repo_dir, check=False)
    files = 0
    additions = 0
    deletions = 0
    for line in proc.stdout.splitlines():
        parts = line.split("\t")
        if len(parts) < 3:
            continue
        files += 1
        if parts[0].isdigit():
            additions += int(parts[0])
        if parts[1].isdigit():
            deletions += int(parts[1])
    return {"files": files, "additions": additions, "deletions": deletions}


def list_worktrees(repo_dir: Path | None = None) -> list[dict[str, Any]]:
    proc = run_git(["worktree", "list", "--porcelain"], cwd=repo_dir)
    entries: list[dict[str, Any]] = []
    current: dict[str, Any] = {}
    for raw in proc.stdout.splitlines():
        line = raw.strip()
        if not line:
            if current:
                entries.append(current)
                current = {}
            continue
        if line.startswith("worktree "):
            current["path"] = Path(line[len("worktree "):]).resolve()
        elif line.startswith("HEAD "):
            current["head"] = line[len("HEAD "):]
        elif line.startswith("branch "):
            ref = line[len("branch "):]
            current["branch"] = ref[len("refs/heads/"):] if ref.startswith("refs/heads/") else ref
        elif line == "detached":
            current["detached"] = True
        elif line.startswith("prunable"):
            current["prunable"] = True
    if current:
        entries.append(current)
    return entries


def find_worktree_for_branch(branch: str, repo_dir: Path | None = None) -> Path | None:
    for entry in list_worktrees(repo_dir):
        if entry.get("branch") == branch and not entry.get("prunable"):
            path = entry.get("path")
            if isinstance(path, Path) and path.exists():
                return path
    return None


def is_worktree_clean(worktree_dir: Path) -> bool:
    proc = run_git(["status", "--porcelain"], cwd=worktree_dir)
    return proc.stdout.strip() == ""


def decode_git_path(path: str) -> str:
    if path.startswith('"'):
        return ast.literal_eval("b" + path).decode("utf-8", errors="replace")
    return path


def parse_unified_diff(diff_text: str) -> list[dict[str, Any]]:
    files: list[dict[str, Any]] = []
    current_file: dict[str, Any] | None = None
    current_hunk: dict[str, Any] | None = None
    old_line = 0
    new_line = 0

    for line in diff_text.split("\n"):
        line = line.removesuffix("\r")
        if line.startswith("diff --git "):
            if current_file is not None:
                files.append(current_file)
            match = SAME_PATH_HEADER_RE.fullmatch(line)
            path = decode_git_path(match[1] + match[2] + match[1]) if match else ""
            current_file = {
                "old_path": path,
                "new_path": path,
                "path": path,
                "status": "modified",
                "is_binary": False,
                "additions": 0,
                "deletions": 0,
                "hunks": [],
            }
            current_hunk = None
            continue

        if current_file is None:
            continue

        hunk_match = HUNK_HEADER_RE.match(line)
        if hunk_match:
            old_line = int(hunk_match.group(1))
            new_line = int(hunk_match.group(3))
            current_hunk = {
                "header": line,
                "old_start": old_line,
                "old_count": int(hunk_match.group(2) or "1"),
                "new_start": new_line,
                "new_count": int(hunk_match.group(4) or "1"),
                "lines": [],
            }
            current_file["hunks"].append(current_hunk)
            continue

        if current_hunk is None:
            if line.startswith("new file mode "):
                current_file["status"] = "added"
            elif line.startswith("deleted file mode "):
                current_file["status"] = "deleted"
            elif line.startswith("rename from "):
                current_file["status"] = "renamed"
                current_file["old_path"] = decode_git_path(line[len("rename from "):])
            elif line.startswith("rename to "):
                current_file["status"] = "renamed"
                current_file["new_path"] = decode_git_path(line[len("rename to "):])
                current_file["path"] = current_file["new_path"]
            elif line.startswith("Binary files ") or line == "GIT binary patch":
                current_file["is_binary"] = True
            continue

        if line.startswith("+"):
            current_hunk["lines"].append(
                {"type": "add", "old_line": None, "new_line": new_line, "content": line[1:]}
            )
            current_file["additions"] += 1
            new_line += 1
        elif line.startswith("-"):
            current_hunk["lines"].append(
                {"type": "del", "old_line": old_line, "new_line": None, "content": line[1:]}
            )
            current_file["deletions"] += 1
            old_line += 1
        elif line.startswith(" "):
            current_hunk["lines"].append(
                {"type": "context", "old_line": old_line, "new_line": new_line, "content": line[1:]}
            )
            old_line += 1
            new_line += 1
        elif line.startswith("\\ No newline at end of file"):
            current_hunk["lines"].append(
                {"type": "meta", "old_line": None, "new_line": None, "content": line}
            )

    if current_file is not None:
        files.append(current_file)
    return files


def get_diff_payload(
    branch: str,
    base: str,
    mode: str = "base",
    from_sha: str = "",
    to_sha: str = "",
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    new_sha = resolve_commit(to_sha or branch, repo_dir)
    if mode == "range" and from_sha:
        old_sha = resolve_commit(from_sha, repo_dir)
    elif mode == "commit":
        old_sha = resolve_commit(f"{new_sha}^", repo_dir)
    elif mode == "base":
        old_sha = run_git(["merge-base", resolve_commit(base, repo_dir), new_sha], cwd=repo_dir).stdout.strip()
    else:
        raise LocalReviewError(f"invalid diff range: {mode}")

    diff_spec = f"{old_sha}..{new_sha}"
    proc = run_git(
        ["-c", "core.quotePath=true", "-c", "diff.suppressBlankEmpty=false", "diff",
         "--no-color", "--no-ext-diff", "--no-textconv", "--src-prefix=a/", "--dst-prefix=b/",
         "--submodule=short", "-M", "--unified=3", diff_spec, "--"],
        cwd=repo_dir,
    )
    files = parse_unified_diff(proc.stdout)
    titles_text = read_optional_blob_text(new_sha, "meta/doc_titles.yml", repo_dir)
    if titles_text is not None:
        sync_mod = _load_sync_doc_titles_module()
        try:
            titles = parse_titles_text(titles_text)
        except LocalReviewError:
            titles = {}
        for item in files:
            if item.get("is_binary") or item.get("status") == "deleted":
                continue
            file_path = item.get("path", "")
            if not file_path:
                continue
            if file_path.startswith("_md/") and file_path.endswith(".md"):
                md_text = read_optional_blob_text(new_sha, file_path, repo_dir)
                targets = resolve_doc_title_targets(file_path, md_text=md_text)
                if targets is not None:
                    cpp_path, md_path = targets
                    title = titles.get(cpp_path, "")
                    if not title and md_text is not None:
                        title = sync_mod.parse_front_matter_value(md_text, "title") or ""
                    item["doc_title"] = {
                        "cpp_path": cpp_path,
                        "md_path": md_path,
                        "title": title,
                    }
            elif file_path.endswith(".cpp"):
                targets = resolve_doc_title_targets(file_path)
                if targets is not None:
                    cpp_path, md_path = targets
                    if cpp_path in titles or blob_exists(new_sha, md_path, repo_dir):
                        item["doc_title"] = {
                            "cpp_path": cpp_path,
                            "md_path": md_path,
                            "title": titles.get(cpp_path, ""),
                        }
    total_add = sum(item["additions"] for item in files)
    total_del = sum(item["deletions"] for item in files)
    return {
        "spec": diff_spec,
        "old_sha": old_sha,
        "new_sha": new_sha,
        "files": files,
        "stats": {
            "files": len(files),
            "additions": total_add,
            "deletions": total_del,
        },
    }


def discover_untracked_branches(
    state: dict[str, Any],
    base: str = "master",
    repo_dir: Path | None = None,
) -> list[dict[str, Any]]:
    if not ref_exists(base, repo_dir):
        return []
    registered = set(state.get("items", {}).keys())
    batches = set(state.get("batches", {}).keys())
    fields = "%(refname:lstrip=2)%00%(objectname)%00%(subject)%00%(committerdate:iso-strict)"
    proc = run_git(
        ["for-each-ref", "--no-merged", base, "--sort=-committerdate", f"--format={fields}", "refs/heads"],
        cwd=repo_dir,
    )
    candidates: list[dict[str, Any]] = []
    for line in proc.stdout.split("\n"):
        parts = line.split("\x00", 3)
        if len(parts) != 4:
            continue
        name, sha, subject, committed_at = parts
        if name in {base, "master", "main"} or name in registered or name in batches or name.startswith("batch/"):
            continue
        ahead_raw = run_git(["rev-list", "--count", f"{base}..{name}"], cwd=repo_dir, check=False).stdout.strip()
        ahead = int(ahead_raw) if ahead_raw.isdigit() else 0
        if ahead == 0:
            continue
        candidates.append(
            {
                "branch": name,
                "head_sha": sha,
                "short_sha": short_sha(sha),
                "subject": subject,
                "committed_at": committed_at,
                "ahead": ahead,
                "issue": extract_issue_number(name),
            }
        )
    return candidates


def is_doc_path(path: str) -> bool:
    return path.startswith("_md/") or path == "meta/doc_titles.yml"


def branch_has_doc_changes(
    base: str,
    head_sha: str,
    doc_reviewed_sha: str = "",
    repo_dir: Path | None = None,
) -> bool:
    if doc_reviewed_sha and ref_exists(doc_reviewed_sha, repo_dir):
        diff_spec = f"{doc_reviewed_sha}..{head_sha}"
    else:
        if not ref_exists(base, repo_dir):
            return False
        diff_spec = f"{base}...{head_sha}"
    proc = run_git(["diff", "--name-only", diff_spec], cwd=repo_dir, check=False)
    if proc.returncode != 0:
        return False
    return any(is_doc_path(line.strip()) for line in proc.stdout.splitlines() if line.strip())


def is_batch_merged_into_base(batch: dict[str, Any], repo_dir: Path | None = None) -> bool:
    if batch.get("status") == "merged" or batch.get("merged_at"):
        return True
    entries = batch.get("entries") or []
    if not entries:
        return False
    b_name = batch.get("branch", "")
    b_base = batch.get("base", "master")
    if not b_name or not ref_exists(b_base, repo_dir):
        return False
    tip = ""
    if branch_exists(b_name, repo_dir):
        tip = resolve_commit(f"refs/heads/{b_name}", repo_dir)
    else:
        for entry in reversed(entries):
            sha = entry.get("commit_sha", "")
            if sha and ref_exists(sha, repo_dir):
                tip = resolve_commit(sha, repo_dir)
                break
    if not tip:
        return False
    anc = run_git(["merge-base", "--is-ancestor", tip, b_base], cwd=repo_dir, check=False)
    if anc.returncode == 0:
        return True
    cherry = run_git(["cherry", b_base, tip], cwd=repo_dir, check=False)
    if cherry.returncode == 0:
        lines = [line.strip() for line in cherry.stdout.splitlines() if line.strip()]
        if lines and all(line.startswith("- ") for line in lines):
            return True
    return False


def enrich_item(
    item: dict[str, Any],
    repo_dir: Path | None = None,
    merged_batches: set[str] | None = None,
) -> dict[str, Any]:
    copy = dict(item)
    branch = copy["branch"]
    base = copy.get("base", "master")
    exists = branch_exists(branch, repo_dir)
    copy["branch_exists"] = exists
    if copy.get("status") == "integrated" and merged_batches and copy.get("batch") in merged_batches:
        copy["status"] = "merged"
    if exists:
        live_sha = resolve_commit(branch, repo_dir)
        if copy.get("status") == "approved" and copy.get("last_reviewed_sha") != live_sha:
            copy["status"] = "ready"
        copy["live_head_sha"] = live_sha
        copy["live_short_sha"] = short_sha(live_sha)
        copy["commits"] = branch_commits(base, live_sha, repo_dir)
        copy["stats"] = branch_diffstat(base, live_sha, repo_dir)
    else:
        copy["live_head_sha"] = copy.get("head_sha", "")
        copy["live_short_sha"] = short_sha(copy.get("head_sha", ""))
        copy["commits"] = []
        copy["stats"] = {"files": 0, "additions": 0, "deletions": 0}
    threads = copy.get("threads", [])
    copy["unresolved_count"] = sum(1 for thread in threads if not thread.get("is_resolved"))
    copy["thread_count"] = len(threads)
    copy["has_updates_since_review"] = bool(
        copy.get("last_reviewed_sha")
        and copy["live_head_sha"]
        and copy.get("last_reviewed_sha") != copy["live_head_sha"]
    )
    copy["doc_reviewed_sha"] = copy.get("doc_reviewed_sha", "")
    return copy


def submit_branch(
    branch: str,
    base: str | None = None,
    issue: int | None = None,
    close_keyword: str | None = None,
    title: str | None = None,
    summary: str | None = None,
    verification: list[str] | None = None,
    performance: str | None = None,
    review_notes: str | None = None,
    status: str | None = None,
    skip_doc_review: bool = False,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    if not branch_exists(branch, repo_dir):
        raise LocalReviewError(f"local branch not found: {branch}")
    if status is not None and status not in {"doc_review", "ready"}:
        raise LocalReviewError(f"invalid submit status: {status}")

    timestamp = now_iso()

    with locked_state(repo_dir, write=True) as state:
        existing = state["items"].get(branch)
        base = base or (existing or {}).get("base", "master")
        if not ref_exists(base, repo_dir):
            raise LocalReviewError(f"base ref not found: {base}")
        head_sha = resolve_commit(f"refs/heads/{branch}", repo_dir)
        prev_doc_reviewed_sha = (existing or {}).get("doc_reviewed_sha", "")
        if status is not None:
            resolved_status = status
        elif skip_doc_review:
            resolved_status = "ready"
        elif branch_has_doc_changes(base, head_sha, prev_doc_reviewed_sha, repo_dir):
            resolved_status = "doc_review"
        else:
            resolved_status = "ready"

        if existing is None:
            resolved_issue = issue if issue is not None else extract_issue_number(branch)
            resolved_title = title.strip() if title else default_branch_title(base, branch, repo_dir)
            item = {
                "branch": branch,
                "base": base,
                "issue": resolved_issue,
                "close_keyword": close_keyword or "Closes",
                "title": resolved_title,
                "summary": (summary or "").strip(),
                "verification": list(verification or []),
                "performance": (performance or "").strip(),
                "review_notes": (review_notes or "").strip(),
                "status": resolved_status,
                "head_sha": head_sha,
                "last_reviewed_sha": "",
                "doc_reviewed_sha": "",
                "batch": "",
                "integrated_sha": "",
                "created_at": timestamp,
                "updated_at": timestamp,
                "reviews": [],
                "threads": [],
            }
            state["items"][branch] = item
        else:
            existing["base"] = base
            if issue is not None:
                existing["issue"] = issue
            if close_keyword is not None:
                existing["close_keyword"] = close_keyword
            if title is not None:
                existing["title"] = title.strip()
            if summary is not None:
                existing["summary"] = summary.strip()
            if verification:
                existing["verification"] = list(verification)
            if performance is not None:
                existing["performance"] = performance.strip()
            if review_notes is not None:
                existing["review_notes"] = review_notes.strip()
            existing["head_sha"] = head_sha
            existing["status"] = resolved_status
            existing.setdefault("doc_reviewed_sha", "")
            existing["updated_at"] = timestamp
            item = existing

    return enrich_item(item, repo_dir)


def add_inline_comment(
    branch: str,
    path: str,
    line: int,
    body: str,
    side: str = "new",
    start_line: int | None = None,
    author: str = "human",
    repo_dir: Path | None = None,
    anchor_sha: str = "",
) -> dict[str, Any]:
    if not body.strip():
        raise LocalReviewError("comment body must not be empty")
    if side not in {"new", "old"}:
        raise LocalReviewError(f"invalid side: {side}")
    if line < 1:
        raise LocalReviewError(f"invalid line number: {line}")

    timestamp = now_iso()
    head_sha = resolve_commit(branch, repo_dir) if branch_exists(branch, repo_dir) else ""

    with locked_state(repo_dir, write=True) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        thread = {
            "id": new_id("thr"),
            "path": path,
            "side": side,
            "line": int(line),
            "start_line": int(start_line) if start_line is not None else int(line),
            "is_resolved": False,
            "head_sha": head_sha or item.get("head_sha", ""),
            "created_at": timestamp,
            "updated_at": timestamp,
            "comments": [
                {
                    "id": new_id("cmt"),
                    "author": author,
                    "body": body.rstrip(),
                    "commit": "",
                    "created_at": timestamp,
                }
            ],
        }
        if anchor_sha:
            thread["anchor_sha"] = resolve_commit(anchor_sha, repo_dir)
        item.setdefault("threads", []).append(thread)
        item["updated_at"] = timestamp
        return thread


def reply_to_thread(
    branch: str,
    thread_id: str,
    body: str,
    author: str = "agent",
    commit: str = "",
    resolve: bool = False,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    if not body.strip():
        raise LocalReviewError("reply body must not be empty")
    timestamp = now_iso()

    with locked_state(repo_dir, write=True) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        target = None
        for thread in item.get("threads", []):
            if thread.get("id") == thread_id:
                target = thread
                break
        if target is None:
            raise LocalReviewError(f"thread not found: {thread_id}")
        comment = {
            "id": new_id("cmt"),
            "author": author,
            "body": body.rstrip(),
            "commit": commit.strip(),
            "created_at": timestamp,
        }
        target.setdefault("comments", []).append(comment)
        target["updated_at"] = timestamp
        if resolve:
            target["is_resolved"] = True
        item["updated_at"] = timestamp
        return target


def set_thread_resolved(
    branch: str,
    thread_id: str,
    resolved: bool,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    timestamp = now_iso()
    with locked_state(repo_dir, write=True) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        for thread in item.get("threads", []):
            if thread.get("id") == thread_id:
                thread["is_resolved"] = resolved
                thread["updated_at"] = timestamp
                item["updated_at"] = timestamp
                return thread
        raise LocalReviewError(f"thread not found: {thread_id}")


def append_review(item: dict[str, Any], action: str, body: str, author: str, effective_sha: str) -> dict[str, Any]:
    timestamp = now_iso()
    review = {
        "id": new_id("rev"),
        "action": action,
        "author": author,
        "body": body.rstrip(),
        "head_sha": effective_sha,
        "created_at": timestamp,
    }
    item.setdefault("reviews", []).append(review)
    item["head_sha"] = effective_sha
    if action in {"approve", "request_changes", "reject"}:
        item["last_reviewed_sha"] = effective_sha
    if action == "approve":
        item["status"] = "approved"
    elif action == "request_changes":
        item["status"] = "changes_requested"
    elif action == "reject":
        item["status"] = "rejected"
    elif action == "pass_doc_review":
        item["status"] = "ready"
        item["doc_reviewed_sha"] = effective_sha
    item["updated_at"] = timestamp
    return review


def record_review(
    branch: str,
    action: str,
    body: str = "",
    author: str = "human",
    repo_dir: Path | None = None,
    expected_head: str = "",
) -> dict[str, Any]:
    if action not in VALID_REVIEW_ACTIONS:
        raise LocalReviewError(f"invalid review action: {action}")

    with locked_state(repo_dir, write=True) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        if item.get("status") in {"integrated", "merged"}:
            raise LocalReviewError(f"branch is already {item.get('status')}: {branch}")
        effective_sha = resolve_commit(f"refs/heads/{branch}", repo_dir)
        if expected_head and effective_sha != expected_head:
            raise LocalReviewError("branch changed since the diff was loaded; reload before reviewing")
        append_review(item, action, body, author, effective_sha)
        return enrich_item(item, repo_dir)


def validate_repo_relative_path(path: str) -> str:
    if not path or "\x00" in path or "\\" in path or path.startswith("/"):
        raise LocalReviewError(f"invalid repository path: {path!r}")
    parts = path.split("/")
    if any(part in {"", ".", ".."} for part in parts) or parts[0] == ".git":
        raise LocalReviewError(f"invalid repository path: {path!r}")
    return path


def read_blob_text(ref: str, path: str, repo_dir: Path | None = None) -> tuple[str, str, str]:
    validate_repo_relative_path(path)
    repo = repo_dir or ROOT
    sha = resolve_commit(ref, repo)
    ls = run_git(["ls-tree", "-z", sha, "--", path], cwd=repo)
    entry = ls.stdout.split("\x00")[0] if ls.stdout else ""
    if not entry:
        raise LocalReviewError(f"file not found at {short_sha(sha)}: {path}")
    meta, _, _ = entry.partition("\t")
    parts = meta.split()
    if len(parts) != 3 or parts[1] != "blob" or parts[0] == "120000":
        raise LocalReviewError(f"cannot edit non-regular file: {path}")
    mode, _, obj_sha = parts
    raw = subprocess.run(["git", "cat-file", "blob", obj_sha], cwd=str(repo), capture_output=True)
    if raw.returncode != 0:
        detail = raw.stderr.decode("utf-8", errors="replace").strip()
        raise LocalReviewError(f"git cat-file blob failed: {detail}")
    if b"\x00" in raw.stdout:
        raise LocalReviewError(f"cannot edit binary file: {path}")
    try:
        text = raw.stdout.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise LocalReviewError(f"file is not valid UTF-8: {path}") from exc
    return sha, mode, text


def blob_exists(ref: str, path: str, repo_dir: Path | None = None) -> bool:
    validate_repo_relative_path(path)
    repo = repo_dir or ROOT
    sha = resolve_commit(ref, repo)
    ls = run_git(["ls-tree", "-z", sha, "--", path], cwd=repo, check=False)
    if ls.returncode != 0 or not ls.stdout:
        return False
    entry = ls.stdout.split("\x00")[0]
    meta, _, _ = entry.partition("\t")
    parts = meta.split()
    return len(parts) == 3 and parts[1] == "blob" and parts[0] != "120000"


def read_optional_blob_text(ref: str, path: str, repo_dir: Path | None = None) -> str | None:
    if not blob_exists(ref, path, repo_dir):
        return None
    try:
        _, _, text = read_blob_text(ref, path, repo_dir)
    except LocalReviewError:
        return None
    return text


def parse_titles_text(text: str) -> dict[str, str]:
    titles: dict[str, str] = {}
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if ": " not in line:
            raise LocalReviewError(f"meta/doc_titles.yml:{lineno}: invalid line")
        key, value = line.split(": ", 1)
        try:
            parsed = json.loads(value)
        except json.JSONDecodeError as exc:
            raise LocalReviewError(f"meta/doc_titles.yml:{lineno}: invalid JSON string") from exc
        if not isinstance(parsed, str):
            raise LocalReviewError(f"meta/doc_titles.yml:{lineno}: title must be a string")
        titles[key] = parsed
    return titles


def normalize_doc_title(title: str) -> str:
    cleaned = title.strip()
    if not cleaned:
        raise LocalReviewError("doc title must not be empty")
    if "\n" in cleaned or "\r" in cleaned:
        raise LocalReviewError("doc title must be a single line")
    return cleaned


def update_titles_catalog_text(catalog_text: str, updates: dict[str, str]) -> tuple[str, bool]:
    normalized_updates = {key: normalize_doc_title(val) for key, val in updates.items()}
    if not normalized_updates:
        return catalog_text, False
    eol = "\r\n" if "\r\n" in catalog_text else "\n"
    seen: set[str] = set()
    updated_lines: list[str] = []
    for raw_line in catalog_text.splitlines(keepends=True):
        line_no_eol = raw_line.rstrip("\r\n")
        line_eol = raw_line[len(line_no_eol):]
        stripped = line_no_eol.strip()
        if stripped and not stripped.startswith("#") and ": " in line_no_eol:
            key, _ = line_no_eol.split(": ", 1)
            if key in normalized_updates:
                seen.add(key)
                encoded = json.dumps(normalized_updates[key], ensure_ascii=False)
                updated_lines.append(f"{key}: {encoded}{line_eol}")
                continue
        updated_lines.append(raw_line)
    for key, val in normalized_updates.items():
        if key not in seen:
            if updated_lines and not updated_lines[-1].endswith(("\n", "\r\n")):
                updated_lines[-1] = updated_lines[-1] + eol
            encoded = json.dumps(val, ensure_ascii=False)
            updated_lines.append(f"{key}: {encoded}{eol}")
    updated_text = "".join(updated_lines)
    return updated_text, updated_text != catalog_text


def resolve_doc_title_targets(
    path: str,
    wt_dir: Path | None = None,
    md_text: str | None = None,
) -> tuple[str, str] | None:
    validate_repo_relative_path(path)
    sync_mod = _load_sync_doc_titles_module()
    if path.startswith("_md/") and path.endswith(".md"):
        doc_text = md_text
        if doc_text is None and wt_dir is not None:
            md_file = wt_dir / path
            if md_file.is_file():
                doc_text = md_file.read_text(encoding="utf-8")
        cpp_path = ""
        if doc_text is not None:
            doc_of = sync_mod.parse_front_matter_value(doc_text, "documentation_of")
            if doc_of and doc_of.startswith("//"):
                cpp_path = doc_of[2:].strip()
        if not cpp_path:
            cpp_path = path[len("_md/"):-len(".md")] + ".cpp"
        try:
            validate_repo_relative_path(cpp_path)
        except LocalReviewError:
            return None
        top_dir = cpp_path.split("/", 1)[0]
        if top_dir not in sync_mod.CORE_DIRS or not cpp_path.endswith(".cpp"):
            return None
        return cpp_path, path
    if path.endswith(".cpp"):
        top_dir = path.split("/", 1)[0]
        if top_dir not in sync_mod.CORE_DIRS:
            return None
        return path, sync_mod.expected_docs_path(path)
    return None


def _write_utf8_preserving_eol(target: Path, original_text: str, new_text: str) -> None:
    normalized = normalize_edited_content(original_text, new_text)
    with open(target, "w", encoding="utf-8", newline="") as fh:
        fh.write(normalized)


def sync_doc_titles_in_worktree(
    wt_dir: Path,
    edited_path: str,
    old_text: str,
    new_text: str,
) -> list[str]:
    catalog_path = wt_dir / "meta" / "doc_titles.yml"
    if not catalog_path.is_file():
        return []
    sync_mod = _load_sync_doc_titles_module()
    extra_paths: list[str] = []

    if edited_path == "meta/doc_titles.yml":
        try:
            old_titles = parse_titles_text(old_text)
            new_titles = parse_titles_text(new_text)
        except LocalReviewError:
            return []
        for cpp_path, raw_title in new_titles.items():
            if old_titles.get(cpp_path) == raw_title:
                continue
            try:
                title = normalize_doc_title(raw_title)
            except LocalReviewError:
                continue
            targets = resolve_doc_title_targets(cpp_path)
            if targets is None:
                continue
            resolved_cpp, md_path = targets
            cpp_file = wt_dir / resolved_cpp
            if cpp_file.is_file():
                cpp_old = cpp_file.read_text(encoding="utf-8")
                try:
                    cpp_new, changed = sync_mod.replace_block(cpp_old, resolved_cpp, title)
                except ValueError as exc:
                    raise LocalReviewError(str(exc)) from exc
                if changed:
                    _write_utf8_preserving_eol(cpp_file, cpp_old, cpp_new)
                    extra_paths.append(resolved_cpp)
            md_file = wt_dir / md_path
            if md_file.is_file():
                md_old = md_file.read_text(encoding="utf-8")
                md_new, changed = sync_mod.replace_front_matter(md_old, resolved_cpp, title)
                if changed:
                    _write_utf8_preserving_eol(md_file, md_old, md_new)
                    extra_paths.append(md_path)
        return extra_paths

    targets = resolve_doc_title_targets(edited_path, wt_dir=wt_dir, md_text=new_text)
    if targets is None or not (edited_path.startswith("_md/") and edited_path.endswith(".md")):
        return []
    cpp_path, _ = targets
    old_title = sync_mod.parse_front_matter_value(old_text, "title")
    new_title = sync_mod.parse_front_matter_value(new_text, "title")
    if new_title is None or new_title == old_title:
        return []
    try:
        cleaned_title = normalize_doc_title(new_title)
    except LocalReviewError:
        return []

    catalog_old = catalog_path.read_text(encoding="utf-8")
    catalog_new, cat_changed = update_titles_catalog_text(catalog_old, {cpp_path: cleaned_title})
    if cat_changed:
        _write_utf8_preserving_eol(catalog_path, catalog_old, catalog_new)
        extra_paths.append("meta/doc_titles.yml")

    cpp_file = wt_dir / cpp_path
    if cpp_file.is_file():
        cpp_old = cpp_file.read_text(encoding="utf-8")
        try:
            cpp_new, cpp_changed = sync_mod.replace_block(cpp_old, cpp_path, cleaned_title)
        except ValueError as exc:
            raise LocalReviewError(str(exc)) from exc
        if cpp_changed:
            _write_utf8_preserving_eol(cpp_file, cpp_old, cpp_new)
            extra_paths.append(cpp_path)
    return extra_paths


def get_file_content(
    branch: str,
    path: str,
    ref: str = "",
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    if not ref and not branch_exists(branch, repo_dir):
        raise LocalReviewError(f"local branch not found: {branch}")
    target_ref = ref or f"refs/heads/{branch}"
    sha, mode, text = read_blob_text(target_ref, path, repo_dir)
    return {
        "branch": branch,
        "path": path,
        "head_sha": sha,
        "short_sha": short_sha(sha),
        "mode": mode,
        "eol": "crlf" if "\r\n" in text else "lf",
        "content": text,
    }


def normalize_edited_content(original_text: str, new_text: str) -> str:
    if "\r\n" in original_text and "\r\n" not in new_text:
        return new_text.replace("\n", "\r\n")
    return new_text


def build_preview_diff(
    path: str,
    old_text: str,
    new_text: str,
    normalize: bool = True,
) -> dict[str, Any]:
    normalized = normalize_edited_content(old_text, new_text) if normalize else new_text
    diff_lines = list(
        difflib.unified_diff(
            old_text.splitlines(keepends=True),
            normalized.splitlines(keepends=True),
            fromfile=f"a/{path}",
            tofile=f"b/{path}",
            n=3,
        )
    )
    hunks: list[dict[str, Any]] = []
    current_hunk: dict[str, Any] | None = None
    old_line = 0
    new_line = 0
    additions = 0
    deletions = 0

    for raw_line in diff_lines:
        line = raw_line.rstrip("\r\n")
        hunk_match = HUNK_HEADER_RE.match(line)
        if hunk_match:
            old_line = int(hunk_match.group(1))
            new_line = int(hunk_match.group(3))
            current_hunk = {
                "header": line,
                "old_start": old_line,
                "old_count": int(hunk_match.group(2) or "1"),
                "new_start": new_line,
                "new_count": int(hunk_match.group(4) or "1"),
                "lines": [],
            }
            hunks.append(current_hunk)
            continue
        if current_hunk is None:
            continue
        if line.startswith("+"):
            current_hunk["lines"].append(
                {"type": "add", "old_line": None, "new_line": new_line, "content": line[1:]}
            )
            additions += 1
            new_line += 1
        elif line.startswith("-"):
            current_hunk["lines"].append(
                {"type": "del", "old_line": old_line, "new_line": None, "content": line[1:]}
            )
            deletions += 1
            old_line += 1
        elif line.startswith(" "):
            current_hunk["lines"].append(
                {"type": "context", "old_line": old_line, "new_line": new_line, "content": line[1:]}
            )
            old_line += 1
            new_line += 1
        elif line.startswith("\\"):
            current_hunk["lines"].append(
                {"type": "meta", "old_line": None, "new_line": None, "content": line}
            )

    return {
        "path": path,
        "has_changes": old_text != normalized,
        "additions": additions,
        "deletions": deletions,
        "hunks": hunks,
    }


def read_base_blob_for_preview(
    base_sha: str,
    head_sha: str,
    path: str,
    repo_dir: Path | None = None,
) -> tuple[str, str, str]:
    base_text = read_optional_blob_text(base_sha, path, repo_dir)
    if base_text is not None:
        return base_text, path, "modified"
    proc = run_git(
        ["diff", "--name-status", "-z", "-M", base_sha, head_sha],
        cwd=repo_dir,
        check=False,
    )
    if proc.returncode == 0 and proc.stdout:
        tokens = proc.stdout.split("\x00")
        idx = 0
        while idx < len(tokens):
            status = tokens[idx]
            idx += 1
            if not status:
                continue
            if status[0] in {"R", "C"}:
                if idx + 1 >= len(tokens):
                    break
                old_path = tokens[idx]
                new_path = tokens[idx + 1]
                idx += 2
                if status[0] == "R" and new_path == path:
                    renamed_text = read_optional_blob_text(base_sha, old_path, repo_dir)
                    if renamed_text is not None:
                        return renamed_text, old_path, "renamed"
            else:
                idx += 1
    return "", path, "added"


def preview_file_edit(
    branch: str,
    path: str,
    content: str,
    expected_head: str = "",
    base: str | None = None,
    scope: str = "base",
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    if scope not in {"base", "head"}:
        raise LocalReviewError(f"invalid preview scope: {scope}")
    if not branch_exists(branch, repo_dir):
        raise LocalReviewError(f"local branch not found: {branch}")
    head_sha = resolve_commit(f"refs/heads/{branch}", repo_dir)
    if expected_head and head_sha != expected_head:
        raise LocalReviewError("branch changed since the file was loaded; reload before saving")
    _, _, current_text = read_blob_text(head_sha, path, repo_dir)
    normalized = normalize_edited_content(current_text, content)
    has_unsaved_changes = current_text != normalized

    base_ref = base
    if not base_ref:
        with locked_state(repo_dir, write=False) as state:
            item = state["items"].get(branch)
            base_ref = (item or {}).get("base", "master") or "master"

    if scope == "head":
        payload = build_preview_diff(path, current_text, normalized, normalize=False)
        payload.update(
            {
                "scope": "head",
                "base": base_ref,
                "base_sha": "",
                "base_path": path,
                "head_sha": head_sha,
                "file_status": "modified",
                "has_unsaved_changes": has_unsaved_changes,
            }
        )
        return payload

    if ref_exists(base_ref, repo_dir):
        base_sha = run_git(
            ["merge-base", resolve_commit(base_ref, repo_dir), head_sha],
            cwd=repo_dir,
        ).stdout.strip()
        base_text, base_path, file_status = read_base_blob_for_preview(
            base_sha, head_sha, path, repo_dir
        )
    else:
        base_sha = ""
        base_text = current_text
        base_path = path
        file_status = "modified"

    payload = build_preview_diff(path, base_text, normalized, normalize=False)
    payload.update(
        {
            "scope": "base",
            "base": base_ref,
            "base_sha": base_sha,
            "base_path": base_path,
            "head_sha": head_sha,
            "file_status": file_status,
            "has_unsaved_changes": has_unsaved_changes,
        }
    )
    return payload


def run_self_check_in_worktree(wt_dir: Path) -> dict[str, Any]:
    script = wt_dir / "scripts" / "codex_self_check.py"
    if not script.is_file():
        return {
            "ran": False,
            "ok": True,
            "skipped": True,
            "returncode": 0,
            "summary": "scripts/codex_self_check.py not found",
            "output": "",
        }
    try:
        proc = subprocess.run(
            [sys.executable, str(script)],
            cwd=str(wt_dir),
            capture_output=True,
            text=True,
            timeout=60,
        )
    except subprocess.TimeoutExpired:
        return {
            "ran": True,
            "ok": False,
            "skipped": False,
            "returncode": -1,
            "summary": "codex_self_check: timeout",
            "output": "codex_self_check.py timed out",
        }
    combined = "\n".join(part for part in (proc.stdout.strip(), proc.stderr.strip()) if part)
    return {
        "ran": True,
        "ok": proc.returncode == 0,
        "skipped": False,
        "returncode": proc.returncode,
        "summary": "codex_self_check: pass" if proc.returncode == 0 else "codex_self_check: fail",
        "output": combined,
    }


def normalize_suggestion_replacement(raw: str) -> tuple[bool, list[str]]:
    if raw == "":
        return True, []
    trimmed = raw[:-2] if raw.endswith("\r\n") else (raw[:-1] if raw.endswith("\n") else raw)
    return False, trimmed.replace("\r\n", "\n").split("\n")


def apply_lines_replacement(
    current_text: str,
    start_line: int,
    end_line: int,
    raw_suggestion: str,
) -> str:
    lines = current_text.splitlines(keepends=True)
    if start_line < 1 or end_line < start_line or end_line > len(lines):
        raise LocalReviewError(
            f"suggestion line range {start_line}-{end_line} is out of range (1-{len(lines)})"
        )
    is_delete, replacement_lines = normalize_suggestion_replacement(raw_suggestion)
    eol = "\r\n" if "\r\n" in current_text else "\n"
    formatted: list[str] = []
    if not is_delete:
        had_trailing_eol = lines[end_line - 1].endswith(("\n", "\r\n"))
        last_idx = len(replacement_lines) - 1
        for idx, line in enumerate(replacement_lines):
            if idx == last_idx and end_line == len(lines) and not had_trailing_eol:
                formatted.append(line)
            else:
                formatted.append(line + eol)
    return "".join(lines[: start_line - 1] + formatted + lines[end_line:])


def _commit_branch_changes(
    branch: str,
    primary_path: str,
    mutate_worktree: Any,
    commit_message: str,
    expected_head: str = "",
    run_self_check: bool = True,
    pre_check: Any = None,
    post_commit: Any = None,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    validate_repo_relative_path(primary_path)
    repo = repo_dir or ROOT
    if not branch_exists(branch, repo):
        raise LocalReviewError(f"local branch not found: {branch}")

    with locked_state(repo, write=True) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        if item.get("status") in {"integrated", "merged"}:
            raise LocalReviewError(f"branch is already {item.get('status')}: {branch}")

        branch_ref = f"refs/heads/{branch}"
        start_sha = resolve_commit(branch_ref, repo)
        if expected_head and start_sha != expected_head:
            raise LocalReviewError("branch changed since the file was loaded; reload before saving")
        if pre_check is not None:
            pre_check(item, start_sha)

        existing_wt = find_worktree_for_branch(branch, repo)
        if existing_wt is not None:
            if not is_worktree_clean(existing_wt) or resolve_commit("HEAD", existing_wt) != start_sha:
                raise LocalReviewError(f"worktree for {branch} has local changes: {existing_wt}")

        with tempfile.TemporaryDirectory(prefix="local-review-edit-") as scratch:
            wt_dir = Path(scratch) / "worktree"
            run_git(["worktree", "add", "--detach", str(wt_dir), start_sha], cwd=repo)
            try:
                paths_to_stage, is_cpp_edit = mutate_worktree(wt_dir)
                unique_paths = list(dict.fromkeys(paths_to_stage))
                if not unique_paths:
                    raise LocalReviewError("no changes to commit")
                for rel_path in unique_paths:
                    validate_repo_relative_path(rel_path)

                run_git(["add", "--", *unique_paths], cwd=wt_dir)
                staged_raw = run_git(["diff", "--cached", "--name-only"], cwd=wt_dir).stdout.splitlines()
                staged_paths = [line.strip() for line in staged_raw if line.strip()]
                if not staged_paths:
                    raise LocalReviewError("no changes to commit")
                run_git(["commit", "-m", commit_message], cwd=wt_dir)
                new_sha = resolve_commit("HEAD", wt_dir)

                if existing_wt is None:
                    run_git(["update-ref", branch_ref, new_sha, start_sha], cwd=repo)
                else:
                    if not is_worktree_clean(existing_wt) or resolve_commit("HEAD", existing_wt) != start_sha:
                        raise LocalReviewError(f"worktree for {branch} has local changes: {existing_wt}")
                    run_git(["merge", "--ff-only", new_sha], cwd=existing_wt)

                if run_self_check:
                    self_check = run_self_check_in_worktree(wt_dir)
                else:
                    self_check = {
                        "ran": False,
                        "ok": True,
                        "skipped": True,
                        "returncode": 0,
                        "summary": "skipped",
                        "output": "",
                    }
            finally:
                run_git(["worktree", "remove", "--force", str(wt_dir)], cwd=repo)

        timestamp = now_iso()
        had_unreviewed_doc = branch_has_doc_changes(
            item.get("base", "master"),
            start_sha,
            item.get("doc_reviewed_sha", ""),
            repo,
        )
        item["head_sha"] = new_sha
        if item.get("status") == "approved":
            item["status"] = "ready"
        if any(is_doc_path(p) for p in staged_paths) and item.get("status") != "doc_review" and not had_unreviewed_doc:
            item["doc_reviewed_sha"] = new_sha
        item["updated_at"] = timestamp
        extra = post_commit(item, new_sha, timestamp) if post_commit is not None else {}

        result: dict[str, Any] = {
            "item": enrich_item(item, repo),
            "branch": branch,
            "path": primary_path,
            "updated_paths": staged_paths,
            "commit_sha": new_sha,
            "short_sha": short_sha(new_sha),
            "self_check": self_check,
            "is_cpp_edit": is_cpp_edit,
        }
        if extra:
            result.update(extra)
        return result


def _commit_branch_file_change(
    branch: str,
    path: str,
    transform: Any,
    commit_message: str,
    expected_head: str = "",
    run_self_check: bool = True,
    sync_doc_titles: bool = True,
    pre_check: Any = None,
    post_commit: Any = None,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    def mutate_worktree(wt_dir: Path) -> tuple[list[str], bool]:
        raw_target = wt_dir / path
        if raw_target.is_symlink() or not raw_target.exists():
            raise LocalReviewError(f"cannot edit non-regular file: {path}")
        target = raw_target.resolve()
        if not target.is_relative_to(wt_dir.resolve()) or not target.is_file():
            raise LocalReviewError(f"cannot edit non-regular file: {path}")
        raw_bytes = target.read_bytes()
        if b"\x00" in raw_bytes:
            raise LocalReviewError(f"cannot edit binary file: {path}")
        try:
            current_text = raw_bytes.decode("utf-8")
        except UnicodeDecodeError as exc:
            raise LocalReviewError(f"file is not valid UTF-8: {path}") from exc

        new_text = transform(current_text)
        if new_text == current_text:
            raise LocalReviewError("no changes to commit")
        with open(target, "w", encoding="utf-8", newline="") as fh:
            fh.write(new_text)

        paths_to_stage = [path]
        if sync_doc_titles:
            paths_to_stage.extend(sync_doc_titles_in_worktree(wt_dir, path, current_text, new_text))
        return paths_to_stage, path.endswith(CPP_EXTS)

    return _commit_branch_changes(
        branch=branch,
        primary_path=path,
        mutate_worktree=mutate_worktree,
        commit_message=commit_message,
        expected_head=expected_head,
        run_self_check=run_self_check,
        pre_check=pre_check,
        post_commit=post_commit,
        repo_dir=repo_dir,
    )


def commit_file_edit(
    branch: str,
    path: str,
    content: str,
    expected_head: str = "",
    message: str = "",
    run_self_check: bool = True,
    sync_doc_titles: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    commit_msg = (message or "").strip() or f"Edit {path}"
    return _commit_branch_file_change(
        branch=branch,
        path=path,
        transform=lambda current_text: normalize_edited_content(current_text, content),
        commit_message=commit_msg,
        expected_head=expected_head,
        run_self_check=run_self_check,
        sync_doc_titles=sync_doc_titles,
        repo_dir=repo_dir,
    )


def apply_suggestion(
    branch: str,
    thread_id: str = "",
    comment_id: str = "",
    suggestion_index: int = 0,
    path: str = "",
    line: int | None = None,
    start_line: int | None = None,
    replacement: str | None = None,
    expected_head: str = "",
    message: str = "",
    resolve: bool = True,
    run_self_check: bool = True,
    sync_doc_titles: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    repo = repo_dir or ROOT
    if thread_id:
        with locked_state(repo, write=False) as state:
            item = state["items"].get(branch)
            if item is None:
                raise LocalReviewError(f"branch is not registered in local review: {branch}")
            thread = next((t for t in item.get("threads", []) if t.get("id") == thread_id), None)
            if thread is None:
                raise LocalReviewError(f"thread not found: {thread_id}")
            if thread.get("side") != "new":
                raise LocalReviewError("only new-side suggestions can be applied directly")
            comments = thread.get("comments", [])
            if comment_id:
                comment = next((c for c in comments if c.get("id") == comment_id), None)
                if comment is None:
                    raise LocalReviewError(f"comment not found: {comment_id}")
            else:
                comment = next(
                    (c for c in comments if SUGGESTION_BLOCK_RE.search(c.get("body", ""))),
                    None,
                )
                if comment is None:
                    raise LocalReviewError("no suggestion block found in thread")
            blocks = SUGGESTION_BLOCK_RE.findall(comment.get("body", ""))
            if suggestion_index < 0 or suggestion_index >= len(blocks):
                raise LocalReviewError(f"suggestion block not found at index {suggestion_index}")
            raw_suggestion = blocks[suggestion_index]
            target_path = thread["path"]
            end_line = int(thread["line"])
            resolved_start = int(thread.get("start_line") or end_line)

        def check_thread_fresh(current_item: dict[str, Any], start_sha: str) -> None:
            current_thread = next(
                (t for t in current_item.get("threads", []) if t.get("id") == thread_id),
                None,
            )
            if current_thread is None:
                raise LocalReviewError(f"thread not found: {thread_id}")
            if current_thread.get("side") != "new":
                raise LocalReviewError("only new-side suggestions can be applied directly")
            anchor = current_thread.get("anchor_sha") or current_thread.get("head_sha") or ""
            if anchor and anchor != start_sha:
                if not ref_exists(anchor, repo):
                    raise LocalReviewError(
                        "file changed since this suggestion was created; reload or use Edit"
                    )
                diff_proc = run_git(
                    ["diff", "--quiet", anchor, start_sha, "--", target_path],
                    cwd=repo,
                    check=False,
                )
                if diff_proc.returncode != 0:
                    raise LocalReviewError(
                        "file changed since this suggestion was created; reload or use Edit"
                    )

        def update_thread_after_apply(
            current_item: dict[str, Any],
            new_sha: str,
            timestamp: str,
        ) -> dict[str, Any]:
            current_thread = next(
                t for t in current_item.get("threads", []) if t.get("id") == thread_id
            )
            current_thread.setdefault("comments", []).append(
                {
                    "id": new_id("cmt"),
                    "author": "human",
                    "body": "Suggestion を適用しました",
                    "commit": short_sha(new_sha),
                    "created_at": timestamp,
                }
            )
            current_thread["updated_at"] = timestamp
            if resolve:
                current_thread["is_resolved"] = True
            return {"thread": current_thread}

        commit_msg = (message or "").strip() or f"Apply suggestion to {target_path}"
        return _commit_branch_file_change(
            branch=branch,
            path=target_path,
            transform=lambda current_text: apply_lines_replacement(
                current_text, resolved_start, end_line, raw_suggestion
            ),
            commit_message=commit_msg,
            expected_head=expected_head,
            run_self_check=run_self_check,
            sync_doc_titles=sync_doc_titles,
            pre_check=check_thread_fresh,
            post_commit=update_thread_after_apply,
            repo_dir=repo,
        )

    if not path:
        raise LocalReviewError("path is required")
    if line is None or int(line) < 1:
        raise LocalReviewError(f"invalid line number: {line}")
    if replacement is None:
        raise LocalReviewError("replacement is required")
    end_line = int(line)
    resolved_start = int(start_line) if start_line is not None else end_line
    if resolved_start < 1 or resolved_start > end_line:
        raise LocalReviewError(f"invalid line range: {resolved_start}-{end_line}")
    line_label = f"{resolved_start}" if resolved_start == end_line else f"{resolved_start}-{end_line}"
    commit_msg = (message or "").strip() or f"Edit {path}:{line_label}"
    return _commit_branch_file_change(
        branch=branch,
        path=path,
        transform=lambda current_text: apply_lines_replacement(
            current_text, resolved_start, end_line, replacement
        ),
        commit_message=commit_msg,
        expected_head=expected_head,
        run_self_check=run_self_check,
        sync_doc_titles=sync_doc_titles,
        repo_dir=repo,
    )


def update_doc_title(
    branch: str,
    path: str,
    title: str,
    expected_head: str = "",
    message: str = "",
    run_self_check: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    new_title = normalize_doc_title(title)
    targets = resolve_doc_title_targets(path)
    if targets is None:
        raise LocalReviewError(f"not a managed doc/cpp path: {path}")
    resolved_cpp, resolved_md = targets
    sync_mod = _load_sync_doc_titles_module()
    resolved_pair: dict[str, str] = {"cpp_path": resolved_cpp, "md_path": resolved_md}

    def mutate_worktree(wt_dir: Path) -> tuple[list[str], bool]:
        catalog_file = wt_dir / "meta" / "doc_titles.yml"
        if not catalog_file.is_file():
            raise LocalReviewError("meta/doc_titles.yml not found")
        pair = resolve_doc_title_targets(path, wt_dir=wt_dir)
        if pair is None:
            raise LocalReviewError(f"not a managed doc/cpp path: {path}")
        cpp_path, md_path = pair
        resolved_pair["cpp_path"] = cpp_path
        resolved_pair["md_path"] = md_path

        cpp_file = wt_dir / cpp_path
        md_file = wt_dir / md_path
        if not cpp_file.is_file() and not md_file.is_file():
            raise LocalReviewError(f"managed files not found for {path}")

        modified: list[str] = []
        catalog_old = catalog_file.read_text(encoding="utf-8")
        catalog_new, cat_changed = update_titles_catalog_text(catalog_old, {cpp_path: new_title})
        if cat_changed:
            _write_utf8_preserving_eol(catalog_file, catalog_old, catalog_new)
            modified.append("meta/doc_titles.yml")

        if cpp_file.is_file():
            cpp_old = cpp_file.read_text(encoding="utf-8")
            try:
                cpp_new, cpp_changed = sync_mod.replace_block(cpp_old, cpp_path, new_title)
            except ValueError as exc:
                raise LocalReviewError(str(exc)) from exc
            if cpp_changed:
                _write_utf8_preserving_eol(cpp_file, cpp_old, cpp_new)
                modified.append(cpp_path)

        if md_file.is_file():
            md_old = md_file.read_text(encoding="utf-8")
            md_new, md_changed = sync_mod.replace_front_matter(md_old, cpp_path, new_title)
            if md_changed:
                _write_utf8_preserving_eol(md_file, md_old, md_new)
                modified.append(md_path)

        if not modified:
            raise LocalReviewError("no changes to commit")
        return modified, False

    commit_msg = (message or "").strip() or f"Update doc title for {resolved_cpp}"
    res = _commit_branch_changes(
        branch=branch,
        primary_path=path,
        mutate_worktree=mutate_worktree,
        commit_message=commit_msg,
        expected_head=expected_head,
        run_self_check=run_self_check,
        repo_dir=repo_dir,
    )
    res["cpp_path"] = resolved_pair["cpp_path"]
    res["md_path"] = resolved_pair["md_path"]
    res["title"] = new_title
    return res


def get_comments_report(
    branch: str,
    unresolved_only: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    with locked_state(repo_dir, write=False) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        threads = item.get("threads", [])
        if unresolved_only:
            threads = [thread for thread in threads if not thread.get("is_resolved")]
        return {
            "branch": branch,
            "issue": item.get("issue"),
            "status": enrich_item(item, repo_dir)["status"],
            "head_sha": item.get("head_sha", ""),
            "last_reviewed_sha": item.get("last_reviewed_sha", ""),
            "reviews": item.get("reviews", []),
            "threads": threads,
        }


def build_squash_commit_message(item: dict[str, Any], custom_message: str | None = None) -> str:
    if custom_message and custom_message.strip():
        return custom_message.strip()
    title = item.get("title") or item["branch"]
    issue = item.get("issue")
    keyword = item.get("close_keyword") or "Closes"
    lines = [title]
    if item.get("summary"):
        lines.append("")
        lines.append(item["summary"].strip())
    if issue is not None:
        lines.append("")
        lines.append(f"{keyword} #{issue}")
    return "\n".join(lines)


def conflicted_files(worktree_dir: Path) -> list[str]:
    proc = run_git(["diff", "--name-only", "--diff-filter=U", "-z"], cwd=worktree_dir)
    return [path for path in proc.stdout.split("\0") if path]


def try_auto_resolve_doc_titles(worktree_dir: Path) -> bool:
    conflicts = conflicted_files(worktree_dir)
    if conflicts != ["meta/doc_titles.yml"]:
        return False
    sync_script = worktree_dir / "scripts" / "sync_doc_titles.py"
    if not sync_script.is_file():
        return False
    titles = worktree_dir / "meta/doc_titles.yml"
    run_git(["checkout", "--conflict=diff3", "--", "meta/doc_titles.yml"], cwd=worktree_dir)
    lines = titles.read_text(encoding="utf-8").splitlines(keepends=True)
    resolved = []
    keys = set()
    for i, line in enumerate(lines):
        if line.startswith("<<<<<<< ") or line.startswith(">>>>>>> "):
            continue
        if line.startswith("||||||| "):
            if i + 1 >= len(lines) or lines[i + 1].rstrip("\n") != "=======":
                return False
            continue
        if line.rstrip("\n") == "=======":
            continue
        if line.strip() and not line.lstrip().startswith("#"):
            key, separator, _ = line.partition(": ")
            if not separator or key in keys:
                return False
            keys.add(key)
        resolved.append(line)
    titles.write_text("".join(resolved), encoding="utf-8")
    proc = subprocess.run(
        [sys.executable, str(sync_script), "--write"],
        cwd=str(worktree_dir),
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0:
        return False
    run_git(["add", "--update"], cwd=worktree_dir)
    return not conflicted_files(worktree_dir)


class IntegrationConflict(LocalReviewError):
    def __init__(
        self, branch: str, source: str, batch: str, base: str | None, target: str, paths: list[str]
    ):
        super().__init__(f"merge conflict integrating {branch} into {batch}: {', '.join(paths)}")
        self.source = source
        self.batch = batch
        self.base = base
        self.target = target
        self.paths = paths


@contextlib.contextmanager
def integration_state(repo: Path, branch: str):
    with locked_state(repo, write=True) as state:
        try:
            yield state
            return
        except IntegrationConflict as conflict:
            item = state["items"][branch]
            if (
                item.get("status") != "approved"
                or item.get("head_sha") != conflict.source
                or item.get("last_reviewed_sha") != conflict.source
                or resolve_commit(f"refs/heads/{branch}", repo) != conflict.source
                or branch_exists(conflict.batch, repo) != (conflict.base is None)
                or resolve_commit(conflict.base or f"refs/heads/{conflict.batch}", repo) != conflict.target
            ):
                raise
            paths = "\n".join(f"- {path}" for path in conflict.paths)
            body = (
                f"{conflict.batch} への統合時に次のファイルで競合が残ったため、自動で差し戻しました。\n\n"
                f"{paths}\n\n"
                f"{branch} で統合先の変更を確認し、競合を解消してください。"
                "修正を追加コミットし、対象のテストを実行してから `submit` で再提出してください。"
            )
            review = append_review(item, "request_changes", body, "system", conflict.source)
            review.update(reason="merge_conflict", batch=conflict.batch, conflict_paths=conflict.paths)
            failure = conflict
    raise failure


def integrate_branch(
    branch: str,
    batch_branch: str | None = None,
    base: str | None = None,
    message: str | None = None,
    delete_branch: bool = False,
    force: bool = False,
    auto_sync_titles: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    repo = repo_dir or ROOT
    if not branch_exists(branch, repo):
        raise LocalReviewError(f"local branch not found: {branch}")

    with integration_state(repo, branch) as state:
        item = state["items"].get(branch)
        if item is None:
            raise LocalReviewError(f"branch is not registered in local review: {branch}")
        if not force and item.get("status") != "approved":
            raise LocalReviewError(
                f"branch {branch} has status '{item.get('status')}' (expected 'approved'; pass --force to override)"
            )
        source_sha = resolve_commit(f"refs/heads/{branch}", repo)
        if not force and item.get("last_reviewed_sha") != source_sha:
            raise LocalReviewError(f"branch {branch} changed after approval; review the new head before integrating")
        target_batch = batch_branch or item.get("batch") or default_batch_name()
        target_base = base or item.get("base") or "master"
        existing_batch = state["batches"].get(target_batch)
        if existing_batch is not None and is_batch_merged_into_base(existing_batch, repo):
            raise LocalReviewError(
                f"batch {target_batch} is already merged into {existing_batch.get('base', target_base)}; create a new batch"
            )
        commit_message = build_squash_commit_message(item, message)

        if not ref_exists(target_base, repo):
            raise LocalReviewError(f"base ref not found: {target_base}")

        batch_ref = f"refs/heads/{target_batch}"
        batch_exists = branch_exists(target_batch, repo)
        start_sha = resolve_commit(batch_ref if batch_exists else target_base, repo)
        with tempfile.TemporaryDirectory(prefix="local-review-merge-") as scratch:
            wt_dir = Path(scratch) / "worktree"
            run_git(["worktree", "add", "--detach", str(wt_dir), start_sha], cwd=repo)
            try:
                merge_proc = run_git(["merge", "--squash", source_sha], cwd=wt_dir, check=False)
                if merge_proc.returncode and not (auto_sync_titles and try_auto_resolve_doc_titles(wt_dir)):
                    conflicts = conflicted_files(wt_dir)
                    if conflicts:
                        raise IntegrationConflict(
                            branch, source_sha, target_batch, None if batch_exists else target_base, start_sha, conflicts
                        )
                    detail = (merge_proc.stderr or merge_proc.stdout).strip()
                    raise LocalReviewError(f"merge failed integrating {branch} into {target_batch}: {detail}")

                if not run_git(["diff", "--cached", "--name-only"], cwd=wt_dir).stdout:
                    raise LocalReviewError(f"no staged changes when integrating {branch} into {target_batch}")
                run_git(["commit", "-m", commit_message], cwd=wt_dir)
                new_sha = resolve_commit("HEAD", wt_dir)

                existing_wt = find_worktree_for_branch(target_batch, repo)
                if existing_wt is None:
                    expected_sha = start_sha if batch_exists else "0" * len(start_sha)
                    run_git(["update-ref", batch_ref, new_sha, expected_sha], cwd=repo)
                else:
                    if not is_worktree_clean(existing_wt) or resolve_commit("HEAD", existing_wt) != start_sha:
                        raise LocalReviewError(f"worktree for {target_batch} has local changes: {existing_wt}")
                    run_git(["merge", "--ff-only", new_sha], cwd=existing_wt)
            finally:
                run_git(["worktree", "remove", "--force", str(wt_dir)], cwd=repo)

        deleted_branch = False
        if delete_branch:
            branch_wt = find_worktree_for_branch(branch, repo)
            if branch_wt is None:
                proc = run_git(["update-ref", "-d", f"refs/heads/{branch}", source_sha], cwd=repo, check=False)
                deleted_branch = proc.returncode == 0

        timestamp = now_iso()
        item["status"] = "integrated"
        item["batch"] = target_batch
        item["integrated_sha"] = new_sha
        item["updated_at"] = timestamp

        batch = state["batches"].setdefault(
            target_batch,
            {
                "branch": target_batch,
                "base": target_base,
                "created_at": timestamp,
                "updated_at": timestamp,
                "pr_url": "",
                "entries": [],
            },
        )
        batch["updated_at"] = timestamp
        batch["entries"] = [
            entry for entry in batch.get("entries", []) if entry.get("branch") != branch
        ]
        batch["entries"].append(
            {
                "branch": branch,
                "issue": item.get("issue"),
                "close_keyword": item.get("close_keyword") or "Closes",
                "title": item.get("title") or branch,
                "summary": item.get("summary", ""),
                "verification": item.get("verification", []),
                "performance": item.get("performance", ""),
                "commit_sha": new_sha,
                "short_sha": short_sha(new_sha),
                "integrated_at": timestamp,
            }
        )

    return {
        "branch": branch,
        "batch": target_batch,
        "commit_sha": new_sha,
        "short_sha": short_sha(new_sha),
        "deleted_branch": deleted_branch,
    }


def github_base_branch(base: str) -> str:
    for prefix in ("origin/", "refs/remotes/origin/", "refs/heads/"):
        if base.startswith(prefix):
            return base[len(prefix):]
    return base


def build_batch_pr_draft(
    batch_branch: str,
    title: str | None = None,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    repo = repo_dir or ROOT
    with locked_state(repo, write=False) as state:
        batch = state["batches"].get(batch_branch)
        if batch is None:
            raise LocalReviewError(f"batch not found in local review state: {batch_branch}")
        entries = list(batch.get("entries", []))
        base = batch.get("base", "master")

    if not entries:
        raise LocalReviewError(f"batch {batch_branch} has no integrated entries")

    resolved_title = title.strip() if title else f"Batch update ({batch_branch}, {len(entries)} items)"
    issue_lines: list[str] = []
    seen_issues: set[tuple[str, int]] = set()
    for entry in entries:
        issue = entry.get("issue")
        keyword = entry.get("close_keyword") or "Closes"
        if issue is not None and (keyword, issue) not in seen_issues:
            seen_issues.add((keyword, issue))
            issue_lines.append(f"{keyword} #{issue}")

    body_parts: list[str] = []
    if issue_lines:
        body_parts.append("## 関連 issue\n\n" + "\n".join(issue_lines))

    change_lines: list[str] = []
    verify_lines: list[str] = []
    perf_lines: list[str] = []
    for entry in entries:
        issue_tag = f" (#{entry['issue']})" if entry.get("issue") is not None else ""
        sha_tag = f" `{entry['short_sha']}`" if entry.get("short_sha") else ""
        line = f"- **{entry['title']}**{issue_tag}{sha_tag}"
        if entry.get("summary"):
            line += f": {entry['summary']}"
        change_lines.append(line)
        for v in entry.get("verification") or []:
            verify_lines.append(f"- [{entry['title']}] {v}")
        if entry.get("performance"):
            perf_lines.append(f"- [{entry['title']}] {entry['performance']}")

    body_parts.append("## 変更概要\n\n" + "\n".join(change_lines))
    if verify_lines:
        body_parts.append("## 検証\n\n" + "\n".join(verify_lines))
    if perf_lines:
        body_parts.append("## 性能\n\n" + "\n".join(perf_lines))
    body_parts.append(
        "## マージ方針\n\n- 1 issue = 1 コミットを維持するため **Rebase and merge**（または Merge commit）でマージする。"
    )

    commits = branch_commits(base, batch_branch, repo) if branch_exists(batch_branch, repo) else []
    stats = branch_diffstat(base, batch_branch, repo) if branch_exists(batch_branch, repo) else {
        "files": 0,
        "additions": 0,
        "deletions": 0,
    }
    return {
        "batch": batch_branch,
        "base": github_base_branch(base),
        "title": resolved_title,
        "body": "\n\n".join(body_parts),
        "entries": entries,
        "commits": commits,
        "stats": stats,
    }


def delete_local_branch_if_unused(branch: str, repo_dir: Path | None = None) -> bool:
    if not branch_exists(branch, repo_dir):
        return False
    if find_worktree_for_branch(branch, repo_dir) is not None:
        return False
    sha = resolve_commit(f"refs/heads/{branch}", repo_dir)
    proc = run_git(["update-ref", "-d", f"refs/heads/{branch}", sha], cwd=repo_dir, check=False)
    return proc.returncode == 0


def _batch_item_branches_and_issues(state: dict[str, Any], batch_branch: str) -> tuple[list[str], set[int]]:
    batch = state.get("batches", {}).get(batch_branch) or {}
    branches: list[str] = []
    seen_branches: set[str] = set()
    issues: set[int] = set()

    def record_issue(raw_issue: Any, branch_name: str) -> None:
        if isinstance(raw_issue, int) and raw_issue > 0:
            issues.add(raw_issue)
            return
        extracted = extract_issue_number(branch_name)
        if extracted is not None:
            issues.add(extracted)

    for entry in batch.get("entries", []):
        if not isinstance(entry, dict):
            continue
        branch_name = str(entry.get("branch", "")).strip()
        if branch_name and branch_name not in seen_branches:
            seen_branches.add(branch_name)
            branches.append(branch_name)
        record_issue(entry.get("issue"), branch_name)

    for branch_name, item in state.get("items", {}).items():
        if not isinstance(item, dict) or item.get("batch") != batch_branch:
            continue
        if branch_name not in seen_branches:
            seen_branches.add(branch_name)
            branches.append(branch_name)
        record_issue(item.get("issue"), branch_name)

    return branches, issues


def _active_item_references(state: dict[str, Any], excluded_branches: set[str]) -> tuple[set[int], str]:
    active_issues: set[int] = set()
    text_parts: list[str] = []
    for branch_name, item in state.get("items", {}).items():
        if branch_name in excluded_branches or not isinstance(item, dict):
            continue
        if item.get("status") in {"merged", "rejected"}:
            continue
        issue_num = item.get("issue")
        if not isinstance(issue_num, int):
            issue_num = extract_issue_number(branch_name)
        if isinstance(issue_num, int) and issue_num > 0:
            active_issues.add(issue_num)
        for key in ("summary", "review_notes"):
            val = item.get(key)
            if isinstance(val, str) and val:
                text_parts.append(val)
        for review in item.get("reviews", []):
            if isinstance(review, dict) and isinstance(review.get("body"), str) and review["body"]:
                text_parts.append(review["body"])
        for thread in item.get("threads", []):
            if not isinstance(thread, dict):
                continue
            for comment in thread.get("comments", []):
                if isinstance(comment, dict) and isinstance(comment.get("body"), str) and comment["body"]:
                    text_parts.append(comment["body"])
    return active_issues, "\n".join(text_parts)


def find_batch_cleanup_artifacts(
    state: dict[str, Any],
    batch_branch: str,
    repo_dir: Path | None = None,
) -> list[Path]:
    storage = storage_dir(repo_dir, create=False)
    if not storage.is_dir():
        return []
    item_branches, batch_issues = _batch_item_branches_and_issues(state, batch_branch)
    active_issues, active_text = _active_item_references(state, set(item_branches))
    target_issues = batch_issues - active_issues
    if not target_issues:
        return []
    artifacts: list[Path] = []
    for subdir in ARTIFACT_SUBDIRS:
        parent = storage / subdir
        if not parent.is_dir() or parent.is_symlink():
            continue
        for child in sorted(parent.iterdir(), key=lambda p: p.name):
            if child.is_symlink():
                continue
            match = ARTIFACT_ISSUE_RE.fullmatch(child.name)
            if not match:
                continue
            issue_num = int(match.group(1))
            if issue_num in target_issues and child.name not in active_text:
                artifacts.append(child)
    return artifacts


def cleanup_batch_artifacts(
    state: dict[str, Any],
    batch_branch: str,
    repo_dir: Path | None = None,
) -> list[str]:
    storage = storage_dir(repo_dir, create=False)
    removed: list[str] = []
    for path in find_batch_cleanup_artifacts(state, batch_branch, repo_dir):
        if path.is_dir():
            shutil.rmtree(path)
        else:
            path.unlink()
        removed.append(path.relative_to(storage).as_posix())
    return removed


def apply_batch_merged(
    state: dict[str, Any],
    batch_branch: str,
    timestamp: str,
    pr_url: str | None = None,
    delete_branch: bool = False,
    cleanup_artifacts: bool = True,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    batch = state["batches"].get(batch_branch)
    if batch is None:
        raise LocalReviewError(f"batch not found in local review state: {batch_branch}")
    already_merged = batch.get("status") == "merged" or bool(batch.get("merged_at"))
    batch["status"] = "merged"
    batch.setdefault("merged_at", timestamp)
    if not batch["merged_at"]:
        batch["merged_at"] = timestamp
    if pr_url is not None and pr_url.strip():
        batch["pr_url"] = pr_url.strip()
    batch["updated_at"] = timestamp

    updated_items: list[str] = []
    for branch_name, item in state.get("items", {}).items():
        if item.get("batch") == batch_branch and item.get("status") == "integrated":
            item["status"] = "merged"
            item["updated_at"] = timestamp
            updated_items.append(branch_name)

    deleted_branch = False
    deleted_item_branches: list[str] = []
    if delete_branch:
        deleted_branch = delete_local_branch_if_unused(batch_branch, repo_dir)
        item_branches, _ = _batch_item_branches_and_issues(state, batch_branch)
        for item_branch in item_branches:
            if delete_local_branch_if_unused(item_branch, repo_dir):
                deleted_item_branches.append(item_branch)

    deleted_artifacts: list[str] = []
    if cleanup_artifacts:
        deleted_artifacts = cleanup_batch_artifacts(state, batch_branch, repo_dir)

    return {
        "batch": batch_branch,
        "already_merged": already_merged,
        "updated_items": updated_items,
        "deleted_branch": deleted_branch,
        "deleted_item_branches": deleted_item_branches,
        "deleted_artifacts": deleted_artifacts,
    }


def sync_merged_batches(
    delete_branches: bool = False,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    repo = repo_dir or ROOT
    timestamp = now_iso()
    synced_batches: list[dict[str, Any]] = []
    with locked_state(repo, write=True) as state:
        for b_name, batch in state.get("batches", {}).items():
            if not is_batch_merged_into_base(batch, repo):
                continue
            was_merged = batch.get("status") == "merged" and bool(batch.get("merged_at"))
            has_integrated = any(
                item.get("batch") == b_name and item.get("status") == "integrated"
                for item in state.get("items", {}).values()
            )
            item_branches, _ = _batch_item_branches_and_issues(state, b_name)
            needs_delete = delete_branches and branch_exists(b_name, repo)
            needs_item_branch_delete = delete_branches and any(
                branch_exists(br, repo) and find_worktree_for_branch(br, repo) is None
                for br in item_branches
            )
            needs_artifact_cleanup = bool(find_batch_cleanup_artifacts(state, b_name, repo))
            if (
                not was_merged
                or has_integrated
                or needs_delete
                or needs_item_branch_delete
                or needs_artifact_cleanup
            ):
                res = apply_batch_merged(
                    state,
                    b_name,
                    timestamp,
                    delete_branch=delete_branches,
                    repo_dir=repo,
                )
                synced_batches.append(res)
    return {"synced_batches": synced_batches}


def mark_batch_merged(
    batch_branch: str,
    pr_url: str | None = None,
    delete_branch: bool = False,
    repo_dir: Path | None = None,
) -> dict[str, Any]:
    repo = repo_dir or ROOT
    timestamp = now_iso()
    with locked_state(repo, write=True) as state:
        return apply_batch_merged(
            state,
            batch_branch,
            timestamp,
            pr_url=pr_url,
            delete_branch=delete_branch,
            repo_dir=repo,
        )


def discover_local_batch_branches(
    batches: list[dict[str, Any]],
    repo_dir: Path | None = None,
) -> list[dict[str, Any]]:
    tracked: list[dict[str, Any]] = []
    seen: set[str] = set()
    for batch in batches:
        name = batch["branch"]
        seen.add(name)
        if not batch.get("branch_exists") or batch.get("is_merged"):
            continue
        tracked.append(
            {
                "branch": name,
                "entry_count": len(batch.get("entries") or []),
                "commit_count": len(batch.get("commits") or []),
                "pr_url": batch.get("pr_url", ""),
                "updated_at": batch.get("updated_at", ""),
                "tracked": True,
            }
        )
    unshipped = [entry for entry in tracked if not entry["pr_url"]]
    shipped = [entry for entry in tracked if entry["pr_url"]]
    unshipped.sort(key=lambda entry: entry["updated_at"], reverse=True)
    shipped.sort(key=lambda entry: entry["updated_at"], reverse=True)
    result = unshipped + shipped

    proc = run_git(
        ["for-each-ref", "--sort=-committerdate", "--format=%(refname:lstrip=2)", "refs/heads/batch"],
        cwd=repo_dir,
        check=False,
    )
    if proc.returncode == 0:
        for raw in proc.stdout.splitlines():
            name = raw.strip()
            if not name or name in seen:
                continue
            seen.add(name)
            result.append(
                {
                    "branch": name,
                    "entry_count": 0,
                    "commit_count": 0,
                    "pr_url": "",
                    "updated_at": "",
                    "tracked": False,
                }
            )
    return result


def suggest_new_batch_name(existing_names: set[str], repo_dir: Path | None = None) -> str:
    base_name = default_batch_name()
    if base_name not in existing_names and not branch_exists(base_name, repo_dir):
        return base_name
    suffix = 2
    while True:
        candidate = f"{base_name}-{suffix}"
        if candidate not in existing_names and not branch_exists(candidate, repo_dir):
            return candidate
        suffix += 1


def overview_payload(base: str = "master", repo_dir: Path | None = None) -> dict[str, Any]:
    repo = repo_dir or ROOT
    with locked_state(repo, write=False) as state:
        batches: list[dict[str, Any]] = []
        merged_batches: set[str] = set()
        for batch in state.get("batches", {}).values():
            batch_copy = dict(batch)
            b_name = batch_copy["branch"]
            b_base = batch_copy.get("base", base)
            batch_copy["branch_exists"] = branch_exists(b_name, repo)
            is_merged = is_batch_merged_into_base(batch_copy, repo)
            batch_copy["is_merged"] = is_merged
            batch_copy["status"] = "merged" if is_merged else "open"
            if is_merged:
                merged_batches.add(b_name)
            if batch_copy["branch_exists"] and ref_exists(b_base, repo):
                batch_copy["commits"] = branch_commits(b_base, b_name, repo)
                batch_copy["stats"] = branch_diffstat(b_base, b_name, repo)
            else:
                batch_copy["commits"] = []
                batch_copy["stats"] = {"files": 0, "additions": 0, "deletions": 0}
            batches.append(batch_copy)
        batches.sort(key=lambda entry: entry.get("updated_at", ""), reverse=True)
        items = [
            enrich_item(item, repo, merged_batches=merged_batches)
            for item in state.get("items", {}).values()
        ]
        items.sort(key=lambda entry: entry.get("updated_at", ""), reverse=True)
        untracked = discover_untracked_branches(state, base=base, repo_dir=repo)
        all_tracked_batch_names = set(state.get("batches", {}).keys())

    existing_batches = discover_local_batch_branches(batches, repo_dir=repo)
    existing_names = {entry["branch"] for entry in existing_batches} | all_tracked_batch_names
    suggested_new_batch = suggest_new_batch_name(existing_names, repo_dir=repo)
    master_sha = resolve_commit(base, repo) if ref_exists(base, repo) else ""
    return {
        "repo_name": git_toplevel(repo).name,
        "github_slug": github_repo_slug(repo),
        "base": base,
        "base_sha": master_sha,
        "base_short_sha": short_sha(master_sha),
        "default_batch": default_batch_name(),
        "suggested_new_batch": suggested_new_batch,
        "existing_batch_branches": existing_batches,
        "items": items,
        "batches": batches,
        "untracked_branches": untracked,
    }


def build_http_handler(repo_dir: Path, default_base: str = "master"):
    class LocalReviewHandler(http.server.BaseHTTPRequestHandler):
        def log_message(self, format: str, *args: Any) -> None:
            return

        def send_json(self, status: int, payload: Any) -> None:
            raw = json.dumps(payload, ensure_ascii=False).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(raw)

        def send_asset(self, filename: str, content_type: str) -> None:
            asset_path = ASSETS_DIR / filename
            if not asset_path.is_file():
                self.send_json(404, {"error": f"asset not found: {filename}"})
                return
            raw = asset_path.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(raw)

        def read_json_body(self) -> dict[str, Any]:
            length = int(self.headers.get("Content-Length", "0") or "0")
            if length == 0:
                return {}
            raw = self.rfile.read(length)
            data = json.loads(raw.decode("utf-8"))
            if not isinstance(data, dict):
                raise LocalReviewError("JSON body must be an object")
            return data

        def do_GET(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            path = parsed.path
            query = urllib.parse.parse_qs(parsed.query)
            try:
                if path in {"/", "/index.html"}:
                    self.send_asset("app.html", "text/html; charset=utf-8")
                    return
                if path == "/app.css":
                    self.send_asset("app.css", "text/css; charset=utf-8")
                    return
                if path == "/app.js":
                    self.send_asset("app.js", "application/javascript; charset=utf-8")
                    return
                if path == "/api/overview":
                    base = query.get("base", [default_base])[0]
                    self.send_json(200, overview_payload(base=base, repo_dir=repo_dir))
                    return
                if path == "/api/diff":
                    branch = query.get("branch", [""])[0]
                    mode = query.get("mode", ["base"])[0]
                    from_sha = query.get("from", [""])[0]
                    to_sha = query.get("to", [""])[0]
                    if not branch:
                        raise LocalReviewError("branch parameter is required")
                    with locked_state(repo_dir, write=False) as state:
                        item = state["items"].get(branch)
                        base = item.get("base", default_base) if item else default_base
                    diff = get_diff_payload(
                        branch=branch,
                        base=base,
                        mode=mode,
                        from_sha=from_sha,
                        to_sha=to_sha,
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, diff)
                    return
                if path == "/api/batch/draft":
                    batch = query.get("batch", [""])[0]
                    if not batch:
                        raise LocalReviewError("batch parameter is required")
                    self.send_json(200, build_batch_pr_draft(batch, repo_dir=repo_dir))
                    return
                if path == "/api/file":
                    branch = query.get("branch", [""])[0]
                    file_path = query.get("path", [""])[0]
                    ref = query.get("ref", [""])[0]
                    if not branch or not file_path:
                        raise LocalReviewError("branch and path parameters are required")
                    self.send_json(200, get_file_content(branch=branch, path=file_path, ref=ref, repo_dir=repo_dir))
                    return
                self.send_json(404, {"error": f"not found: {path}"})
            except LocalReviewError as exc:
                self.send_json(400, {"error": str(exc)})
            except Exception as exc:
                self.send_json(500, {"error": str(exc)})

        def do_POST(self) -> None:
            parsed = urllib.parse.urlparse(self.path)
            path = parsed.path
            try:
                body = self.read_json_body()
                if path == "/api/submit":
                    branch = str(body.get("branch", "")).strip()
                    if not branch:
                        raise LocalReviewError("branch is required")
                    issue_val = body.get("issue")
                    issue = int(issue_val) if issue_val not in (None, "") else None
                    result = submit_branch(
                        branch=branch,
                        base=str(body.get("base") or default_base),
                        issue=issue,
                        close_keyword=body.get("close_keyword"),
                        title=body.get("title"),
                        summary=body.get("summary"),
                        verification=body.get("verification"),
                        performance=body.get("performance"),
                        review_notes=body.get("review_notes"),
                        status=body.get("status"),
                        skip_doc_review=bool(body.get("skip_doc_review", False)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, {"item": result})
                    return
                if path == "/api/threads":
                    thread = add_inline_comment(
                        branch=str(body.get("branch", "")),
                        path=str(body.get("path", "")),
                        line=int(body.get("line", 0)),
                        start_line=int(body["start_line"]) if body.get("start_line") else None,
                        side=str(body.get("side", "new")),
                        body=str(body.get("body", "")),
                        author=str(body.get("author", "human")),
                        anchor_sha=str(body.get("anchor_sha", "")),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, {"thread": thread})
                    return
                if path == "/api/threads/reply":
                    thread = reply_to_thread(
                        branch=str(body.get("branch", "")),
                        thread_id=str(body.get("thread_id", "")),
                        body=str(body.get("body", "")),
                        author=str(body.get("author", "human")),
                        commit=str(body.get("commit", "")),
                        resolve=bool(body.get("resolve", False)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, {"thread": thread})
                    return
                if path == "/api/threads/resolve":
                    thread = set_thread_resolved(
                        branch=str(body.get("branch", "")),
                        thread_id=str(body.get("thread_id", "")),
                        resolved=bool(body.get("resolved", True)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, {"thread": thread})
                    return
                if path == "/api/review":
                    item = record_review(
                        branch=str(body.get("branch", "")),
                        action=str(body.get("action", "")),
                        body=str(body.get("body", "")),
                        author=str(body.get("author", "human")),
                        expected_head=str(body.get("expected_head", "")),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, {"item": item})
                    return
                if path == "/api/integrate":
                    result = integrate_branch(
                        branch=str(body.get("branch", "")),
                        batch_branch=str(body.get("batch", "")).strip() or None,
                        base=body.get("base"),
                        message=body.get("message"),
                        delete_branch=bool(body.get("delete_branch", False)),
                        force=bool(body.get("force", False)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/batches/sync":
                    result = sync_merged_batches(
                        delete_branches=bool(body.get("delete_branches", False)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/batches/mark-merged":
                    batch_name = str(body.get("batch", "")).strip()
                    if not batch_name:
                        raise LocalReviewError("batch is required")
                    result = mark_batch_merged(
                        batch_branch=batch_name,
                        pr_url=body.get("pr_url"),
                        delete_branch=bool(body.get("delete_branch", False)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/edit/preview":
                    branch = str(body.get("branch", "")).strip()
                    file_path = str(body.get("path", "")).strip()
                    content = body.get("content")
                    if not branch or not file_path:
                        raise LocalReviewError("branch and path are required")
                    if not isinstance(content, str):
                        raise LocalReviewError("content must be a string")
                    scope = str(body.get("scope") or "base").strip()
                    result = preview_file_edit(
                        branch=branch,
                        path=file_path,
                        content=content,
                        expected_head=str(body.get("expected_head", "")),
                        scope=scope,
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/edit/file":
                    branch = str(body.get("branch", "")).strip()
                    file_path = str(body.get("path", "")).strip()
                    content = body.get("content")
                    if not branch or not file_path:
                        raise LocalReviewError("branch and path are required")
                    if not isinstance(content, str):
                        raise LocalReviewError("content must be a string")
                    result = commit_file_edit(
                        branch=branch,
                        path=file_path,
                        content=content,
                        expected_head=str(body.get("expected_head", "")),
                        message=str(body.get("message", "")),
                        run_self_check=bool(body.get("run_self_check", True)),
                        sync_doc_titles=bool(body.get("sync_doc_titles", True)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/edit/suggestion":
                    branch = str(body.get("branch", "")).strip()
                    if not branch:
                        raise LocalReviewError("branch is required")
                    line_val = body.get("line")
                    start_val = body.get("start_line")
                    idx_val = body.get("suggestion_index", 0)
                    result = apply_suggestion(
                        branch=branch,
                        thread_id=str(body.get("thread_id", "")),
                        comment_id=str(body.get("comment_id", "")),
                        suggestion_index=int(idx_val) if idx_val not in (None, "") else 0,
                        path=str(body.get("path", "")).strip(),
                        line=int(line_val) if line_val not in (None, "") else None,
                        start_line=int(start_val) if start_val not in (None, "") else None,
                        replacement=body.get("replacement"),
                        expected_head=str(body.get("expected_head", "")),
                        message=str(body.get("message", "")),
                        resolve=bool(body.get("resolve", True)),
                        run_self_check=bool(body.get("run_self_check", True)),
                        sync_doc_titles=bool(body.get("sync_doc_titles", True)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                if path == "/api/edit/doc-title":
                    branch = str(body.get("branch", "")).strip()
                    file_path = str(body.get("path", "")).strip()
                    title = body.get("title")
                    if not branch or not file_path:
                        raise LocalReviewError("branch and path are required")
                    if not isinstance(title, str):
                        raise LocalReviewError("title must be a string")
                    result = update_doc_title(
                        branch=branch,
                        path=file_path,
                        title=title,
                        expected_head=str(body.get("expected_head", "")),
                        message=str(body.get("message", "")),
                        run_self_check=bool(body.get("run_self_check", True)),
                        repo_dir=repo_dir,
                    )
                    self.send_json(200, result)
                    return
                self.send_json(404, {"error": f"not found: {path}"})
            except LocalReviewError as exc:
                self.send_json(400, {"error": str(exc)})
            except Exception as exc:
                self.send_json(500, {"error": str(exc)})

    return LocalReviewHandler


class ReusableThreadingHTTPServer(socketserver.ThreadingMixIn, http.server.HTTPServer):
    allow_reuse_address = True
    daemon_threads = True


def create_server(host: str, port: int, repo_dir: Path | None = None, base: str = "master") -> ReusableThreadingHTTPServer:
    handler = build_http_handler(repo_dir or ROOT, default_base=base)
    return ReusableThreadingHTTPServer((host, port), handler)


def cmd_serve(args: argparse.Namespace) -> int:
    server = create_server(args.host, args.port, ROOT, base=args.base)
    host, port = server.server_address
    url = f"http://{host}:{port}/"
    print(f"Local Review UI running at {url}")
    print(f"State directory: {storage_dir(ROOT, create=False)}")
    if args.open:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        server.server_close()
    return 0


def cmd_submit(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    close_keyword = "Refs" if args.refs else "Closes"
    status = "doc_review" if args.doc_review else None
    item = submit_branch(
        branch=branch,
        base=args.base,
        issue=args.issue,
        close_keyword=close_keyword if (args.refs or args.issue is not None) else None,
        title=args.title,
        summary=args.summary,
        verification=args.verify,
        performance=args.perf,
        review_notes=args.notes,
        status=status,
        skip_doc_review=args.skip_doc_review,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(item, ensure_ascii=False, indent=2))
    else:
        issue_tag = f" (#{item['issue']})" if item.get("issue") is not None else ""
        print(f"submitted: {item['branch']}{issue_tag} [{item['status']}] {item['live_short_sha']}")
    return 0


def cmd_list(args: argparse.Namespace) -> int:
    data = overview_payload(base=args.base, repo_dir=ROOT)
    items = data["items"]
    if args.status:
        items = [item for item in items if item.get("status") == args.status]
    if args.json:
        print(json.dumps({"items": items, "batches": data["batches"]}, ensure_ascii=False, indent=2))
        return 0
    if not items:
        print("(no items in local review queue)")
        return 0
    for item in items:
        issue_tag = f"#{item['issue']}" if item.get("issue") is not None else "-"
        stats = item.get("stats", {})
        print(
            f"[{item['status']:<17}] {item['branch']} ({issue_tag}) "
            f"{item['live_short_sha']} +{stats.get('additions', 0)}/-{stats.get('deletions', 0)} "
            f"unresolved={item.get('unresolved_count', 0)} | {item.get('title', '')}"
        )
    return 0


def cmd_comments(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    report = get_comments_report(branch, unresolved_only=not args.all, repo_dir=ROOT)
    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
        return 0
    issue_tag = f" (#{report['issue']})" if report.get("issue") is not None else ""
    print(f"Branch: {report['branch']}{issue_tag} [{report['status']}] head={short_sha(report['head_sha'])}")
    if report["reviews"]:
        print("\nReviews:")
        for rev in report["reviews"]:
            body = f": {rev['body']}" if rev.get("body") else ""
            print(f"  - [{rev['action']}] ({rev['author']} @ {short_sha(rev.get('head_sha', ''))}){body}")
    if not report["threads"]:
        print("\n(no matching threads)")
        return 0
    print("\nThreads:")
    for thread in report["threads"]:
        state_tag = "resolved" if thread.get("is_resolved") else "open"
        print(f"  [{thread['id']}] {thread['path']}:{thread['line']} ({thread['side']}, {state_tag})")
        for comment in thread.get("comments", []):
            commit_tag = f" ({comment['commit']})" if comment.get("commit") else ""
            indented = "\n      ".join(comment.get("body", "").splitlines())
            print(f"    - {comment['author']}{commit_tag}: {indented}")
    return 0


def cmd_reply(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    commit = args.commit
    if args.with_head_commit and not commit and branch_exists(branch, ROOT):
        commit = short_sha(resolve_commit(branch, ROOT))
    thread = reply_to_thread(
        branch=branch,
        thread_id=args.thread,
        body=args.body,
        author=args.author,
        commit=commit,
        resolve=args.resolve,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(thread, ensure_ascii=False, indent=2))
    else:
        print(f"replied: {branch} [{thread['id']}]")
    return 0


def cmd_add_comment(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    thread = add_inline_comment(
        branch=branch,
        path=args.path,
        line=args.line,
        start_line=args.start_line,
        side=args.side,
        body=args.body,
        author=args.author,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(thread, ensure_ascii=False, indent=2))
    else:
        print(f"comment added: {branch} [{thread['id']}] {thread['path']}:{thread['line']}")
    return 0


def cmd_resolve(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    thread = set_thread_resolved(
        branch=branch,
        thread_id=args.thread,
        resolved=not args.unresolve,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(thread, ensure_ascii=False, indent=2))
    else:
        verb = "unresolved" if args.unresolve else "resolved"
        print(f"{verb}: {branch} [{thread['id']}]")
    return 0


def cmd_review(args: argparse.Namespace) -> int:
    branch = args.branch or current_branch(ROOT)
    item = record_review(
        branch=branch,
        action=args.action,
        body=args.body,
        author=args.author,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(item, ensure_ascii=False, indent=2))
    else:
        print(f"reviewed: {item['branch']} -> {item['status']} ({item['live_short_sha']})")
    return 0


def cmd_integrate(args: argparse.Namespace) -> int:
    result = integrate_branch(
        branch=args.branch,
        batch_branch=args.batch,
        base=args.base,
        message=args.message,
        delete_branch=args.delete_branch,
        force=args.force,
        auto_sync_titles=not args.no_auto_sync_titles,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        suffix = " (branch deleted)" if result["deleted_branch"] else ""
        print(
            f"integrated: {result['branch']} -> {result['batch']} "
            f"as {result['short_sha']}{suffix}"
        )
    return 0


def cmd_prepare_pr(args: argparse.Namespace) -> int:
    draft = build_batch_pr_draft(args.batch, title=args.title, repo_dir=ROOT)
    if args.push or args.create:
        run_git(["push", "-u", "origin", args.batch], cwd=ROOT)
    if args.create:
        proc = subprocess.run(
            [
                "gh",
                "pr",
                "create",
                "--base",
                draft["base"],
                "--head",
                args.batch,
                "--title",
                draft["title"],
                "--body",
                draft["body"],
            ],
            cwd=str(ROOT),
            capture_output=True,
            text=True,
        )
        if proc.returncode != 0:
            raise LocalReviewError(f"gh pr create failed: {(proc.stderr or proc.stdout).strip()}")
        pr_url = proc.stdout.strip()
        with locked_state(ROOT, write=True) as state:
            if args.batch in state["batches"]:
                state["batches"][args.batch]["pr_url"] = pr_url
                state["batches"][args.batch]["updated_at"] = now_iso()
        draft["pr_url"] = pr_url
    if args.json:
        print(json.dumps(draft, ensure_ascii=False, indent=2))
    else:
        print(f"# {draft['title']}\n")
        print(draft["body"])
        if draft.get("pr_url"):
            print(f"\nPR created: {draft['pr_url']}")
    return 0


def _format_merged_suffix(entry: dict[str, Any]) -> str:
    parts: list[str] = []
    if entry.get("deleted_branch"):
        parts.append("batch branch deleted")
    deleted_items = len(entry.get("deleted_item_branches") or [])
    if deleted_items:
        parts.append(f"{deleted_items} issue branches deleted")
    deleted_artifacts = len(entry.get("deleted_artifacts") or [])
    if deleted_artifacts:
        parts.append(f"{deleted_artifacts} artifacts removed")
    return f" ({', '.join(parts)})" if parts else ""


def cmd_sync(args: argparse.Namespace) -> int:
    result = sync_merged_batches(delete_branches=args.delete_batch_branches, repo_dir=ROOT)
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        synced = result["synced_batches"]
        if not synced:
            print("(no merged batches to sync)")
            return 0
        for entry in synced:
            suffix = _format_merged_suffix(entry)
            print(
                f"merged: {entry['batch']} ({len(entry['updated_items'])} items updated){suffix}"
            )
    return 0


def cmd_mark_merged(args: argparse.Namespace) -> int:
    result = mark_batch_merged(
        batch_branch=args.batch,
        pr_url=args.pr_url,
        delete_branch=args.delete_branch,
        repo_dir=ROOT,
    )
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        suffix = _format_merged_suffix(result)
        print(
            f"marked merged: {result['batch']} ({len(result['updated_items'])} items updated){suffix}"
        )
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Local PR-style review queue UI and batch integration CLI."
    )
    sub = parser.add_subparsers(dest="command", required=True)

    p_serve = sub.add_parser("serve", help="Start the local GitHub PR-style review Web UI.")
    p_serve.add_argument("--host", default="127.0.0.1", help="Bind host (default: 127.0.0.1).")
    p_serve.add_argument("--port", type=int, default=8765, help="Bind port (default: 8765).")
    p_serve.add_argument("--base", default="master", help="Default base ref (default: master).")
    p_serve.add_argument("--open", action="store_true", help="Open browser automatically.")
    p_serve.set_defaults(func=cmd_serve)

    p_submit = sub.add_parser("submit", help="Register or resubmit a local branch for review.")
    p_submit.add_argument("--branch", help="Branch name (default: current HEAD branch).")
    p_submit.add_argument("--base", help="Base ref (default: existing review base, or master).")
    p_submit.add_argument("--issue", type=int, help="GitHub issue number.")
    p_submit.add_argument("--refs", action="store_true", help="Use Refs # instead of Closes #.")
    p_submit.add_argument("--title", help="Short review title.")
    p_submit.add_argument("--summary", help="Change summary.")
    p_submit.add_argument("--verify", action="append", help="Verification result line (repeatable).")
    p_submit.add_argument("--perf", help="Performance measurement note.")
    p_submit.add_argument("--notes", help="Review points or open questions.")
    doc_group = p_submit.add_mutually_exclusive_group()
    doc_group.add_argument(
        "--doc-review",
        action="store_true",
        help="Force status to doc_review even if no docs changed.",
    )
    doc_group.add_argument(
        "--skip-doc-review",
        action="store_true",
        help="Set status to ready directly without doc_review.",
    )
    p_submit.add_argument("--json", action="store_true", help="Output JSON.")
    p_submit.set_defaults(func=cmd_submit)

    p_list = sub.add_parser("list", help="List branches in the local review queue.")
    p_list.add_argument("--status", choices=VALID_STATUSES, help="Filter by status.")
    p_list.add_argument("--base", default="master", help="Base ref (default: master).")
    p_list.add_argument("--json", action="store_true", help="Output JSON.")
    p_list.set_defaults(func=cmd_list)

    p_comments = sub.add_parser("comments", help="Inspect reviews and inline threads for a branch.")
    p_comments.add_argument("branch", nargs="?", help="Branch name (default: current HEAD branch).")
    p_comments.add_argument("--all", action="store_true", help="Include resolved threads.")
    p_comments.add_argument("--json", action="store_true", help="Output JSON.")
    p_comments.set_defaults(func=cmd_comments)

    p_add = sub.add_parser("add-comment", help="Add an inline comment thread to a branch.")
    p_add.add_argument("branch", nargs="?", help="Branch name (default: current HEAD branch).")
    p_add.add_argument("--path", required=True, help="Repository-relative file path.")
    p_add.add_argument("--line", required=True, type=int, help="Line number.")
    p_add.add_argument("--start-line", type=int, help="Start line for multi-line comment.")
    p_add.add_argument("--side", choices=("new", "old"), default="new", help="Diff side (default: new).")
    p_add.add_argument("--body", required=True, help="Comment body.")
    p_add.add_argument("--author", default="human", help="Comment author.")
    p_add.add_argument("--json", action="store_true", help="Output JSON.")
    p_add.set_defaults(func=cmd_add_comment)

    p_reply = sub.add_parser("reply", help="Reply to an inline review thread.")
    p_reply.add_argument("branch", nargs="?", help="Branch name (default: current HEAD branch).")
    p_reply.add_argument("--thread", required=True, help="Thread ID.")
    p_reply.add_argument("--body", required=True, help="Reply body.")
    p_reply.add_argument("--commit", default="", help="Commit hash referencing the fix.")
    p_reply.add_argument("--with-head-commit", action="store_true", help="Attach current branch HEAD short SHA.")
    p_reply.add_argument("--author", default="agent", help="Reply author (default: agent).")
    p_reply.add_argument("--resolve", action="store_true", help="Also resolve the thread.")
    p_reply.add_argument("--json", action="store_true", help="Output JSON.")
    p_reply.set_defaults(func=cmd_reply)

    p_resolve = sub.add_parser("resolve", help="Resolve or unresolve an inline thread.")
    p_resolve.add_argument("branch", nargs="?", help="Branch name (default: current HEAD branch).")
    p_resolve.add_argument("--thread", required=True, help="Thread ID.")
    p_resolve.add_argument("--unresolve", action="store_true", help="Reopen the thread.")
    p_resolve.add_argument("--json", action="store_true", help="Output JSON.")
    p_resolve.set_defaults(func=cmd_resolve)

    p_review = sub.add_parser("review", help="Submit a review decision for a branch.")
    p_review.add_argument("branch", nargs="?", help="Branch name (default: current HEAD branch).")
    p_review.add_argument("--action", required=True, choices=VALID_REVIEW_ACTIONS, help="Review action.")
    p_review.add_argument("--body", default="", help="Review summary body.")
    p_review.add_argument("--author", default="human", help="Reviewer name.")
    p_review.add_argument("--json", action="store_true", help="Output JSON.")
    p_review.set_defaults(func=cmd_review)

    p_integrate = sub.add_parser(
        "integrate",
        help="Squash-integrate an approved branch into a batch branch as 1 commit.",
    )
    p_integrate.add_argument("branch", help="Approved issue branch to integrate.")
    p_integrate.add_argument("--batch", help="Target batch branch (default: batch/YYYYMMDD).")
    p_integrate.add_argument("--base", help="Base ref when creating a new batch branch (default: review base).")
    p_integrate.add_argument("--message", help="Custom squash commit message.")
    p_integrate.add_argument("--delete-branch", action="store_true", help="Delete source branch after integration.")
    p_integrate.add_argument("--force", action="store_true", help="Allow integrating non-approved branch.")
    p_integrate.add_argument(
        "--no-auto-sync-titles",
        action="store_true",
        help="Disable automatic meta/doc_titles.yml conflict resolution.",
    )
    p_integrate.add_argument("--json", action="store_true", help="Output JSON.")
    p_integrate.set_defaults(func=cmd_integrate)

    p_pr = sub.add_parser("prepare-pr", help="Generate batch PR description (and optionally push/create PR).")
    p_pr.add_argument("--batch", required=True, help="Batch branch name.")
    p_pr.add_argument("--title", help="Custom PR title.")
    p_pr.add_argument("--push", action="store_true", help="Push the batch branch to origin.")
    p_pr.add_argument("--create", action="store_true", help="Push and run gh pr create.")
    p_pr.add_argument("--json", action="store_true", help="Output JSON.")
    p_pr.set_defaults(func=cmd_prepare_pr)

    p_sync = sub.add_parser("sync", help="Detect batches merged into base and mark them merged.")
    p_sync.add_argument(
        "--delete-batch-branches",
        action="store_true",
        help="Delete local merged batch branches if unused by worktrees.",
    )
    p_sync.add_argument("--json", action="store_true", help="Output JSON.")
    p_sync.set_defaults(func=cmd_sync)

    p_mark = sub.add_parser("mark-merged", help="Explicitly mark a batch as merged into base.")
    p_mark.add_argument("--batch", required=True, help="Batch branch name.")
    p_mark.add_argument("--pr-url", help="Optional merged PR URL.")
    p_mark.add_argument(
        "--delete-branch",
        action="store_true",
        help="Delete local batch branch if unused by worktrees.",
    )
    p_mark.add_argument("--json", action="store_true", help="Output JSON.")
    p_mark.set_defaults(func=cmd_mark_merged)

    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except LocalReviewError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
