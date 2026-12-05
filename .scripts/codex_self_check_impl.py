#!/usr/bin/env python3

from __future__ import annotations

import argparse
import posixpath
import re
import shutil
import subprocess
import sys
from importlib import util as importlib_util
from pathlib import Path
from urllib.parse import urlparse


ROOT = Path(__file__).resolve().parents[1]
CORE_DIRS = (
    "datastructure",
    "dp",
    "graph",
    "math",
    "string",
    "tree",
    "geometry",
    "flow",
    "fps",
    "util",
)
FORBIDDEN_LIBRARY_PATTERNS = (
    ("standard include", re.compile(r"^\s*#include\s*<[^>]+>", re.MULTILINE)),
    ("template alias ll", re.compile(r"^\s*using\s+ll\s*=\s*(?:long\s+long|std::int64_t|int64_t)\s*;", re.MULTILINE)),
    ("template alias uint", re.compile(r"^\s*using\s+uint\s*=\s*(?:unsigned(?:\s+int)?|std::uint32_t|uint32_t)\s*;", re.MULTILINE)),
    ("template alias ull", re.compile(r"^\s*using\s+ull\s*=\s*(?:unsigned\s+long\s+long|std::uint64_t|uint64_t)\s*;", re.MULTILINE)),
)
BACKTICK_COMPLEXITY_RE = re.compile(r"`(?:O|Θ)\([^`\n]*\)`")
FENCED_CODE_RE = re.compile(r"```.*?```", re.DOTALL)
INLINE_CODE_RE = re.compile(r"`[^`\n]*`")
MATH_SEGMENT_RE = re.compile(r"\$\$(.*?)\$\$|\$([^$\n]+)\$", re.DOTALL)
HALF_OPEN_INTERVAL_RE = re.compile(r"\[[^\]]*?,[^\)]*?\)|\([^\)]*?,[^\]]*?\]")
LIQUID_TOKEN_RE = re.compile(r"{%-?\s*(raw|endraw)\s*-?%}|\{\{|\{%")
MARKDOWN_LINK_RE = re.compile(r"\[[^\]]+\]\(([^)\s]+)\)")
GUIDES_RELPATH = Path(".competitive-verifier") / "docs" / "static" / "guides"
PROBLEM_DEFINE_RE = re.compile(r'^\s*#define\s+PROBLEM\s+"([^"]+)"\s*$', re.MULTILINE)
TEST_FILE_NAME_RE = re.compile(r"^[a-z0-9_]+\.test\.cpp$")
SCRIPT_IMPL_RE = re.compile(
    r'^IMPL = __file__\.rsplit\("/", 2\)\[0\] \+ "/\.scripts/([^"]+)"$',
    re.MULTILINE,
)
ALLOWED_JUDGE_HOSTS = {
    "judge.u-aizu.ac.jp",
    "judge.yosupo.jp",
    "onlinejudge.u-aizu.ac.jp",
    "yukicoder.me",
}


def line_of(text: str, pos: int) -> int:
    return text.count("\n", 0, pos) + 1


def run_sync_doc_titles() -> bool:
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts" / "sync_doc_titles.py")],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if proc.stdout:
        print(proc.stdout, end="")
    if proc.stderr:
        stream = sys.stderr if proc.returncode else sys.stdout
        print(proc.stderr, end="", file=stream)
    return proc.returncode == 0


def check_library_files() -> list[str]:
    problems: list[str] = []
    for dirname in CORE_DIRS:
        for path in sorted((ROOT / dirname).rglob("*.cpp")):
            relpath = path.relative_to(ROOT).as_posix()
            text = path.read_text()
            for name, pattern in FORBIDDEN_LIBRARY_PATTERNS:
                for match in pattern.finditer(text):
                    if name == "standard include" and match.group(0).strip() == "#include <immintrin.h>":
                        continue
                    if (name == "standard include" and relpath == "datastructure/static_range/swag.cpp"
                            and match.group(0).strip() == "#include <optional>"):
                        continue
                    if (name == "standard include" and relpath == "fps/recurrence/fastkitamasa.cpp"
                            and match.group(0).strip() in {"#include <cassert>", "#include <utility>"}):
                        continue
                    lineno = line_of(text, match.start())
                    problems.append(f"{relpath}:{lineno}: {name}")
    return problems


def strip_fenced_code(text: str) -> str:
    return FENCED_CODE_RE.sub(lambda match: "\n" * match.group(0).count("\n"), text)


def check_markdown_mathjax(text: str, relpath: str) -> list[str]:
    problems: list[str] = []
    no_inline = INLINE_CODE_RE.sub(lambda match: " " * len(match.group(0)), text)
    for match in MATH_SEGMENT_RE.finditer(no_inline):
        lineno = line_of(no_inline, match.start())
        block_expr = match.group(1)
        expr = block_expr if block_expr is not None else match.group(2)
        if LIQUID_TOKEN_RE.search(expr):
            continue
        if block_expr is not None and "\n" not in block_expr:
            problems.append(f"{relpath}:{lineno}: display math $$...$$ should span multiple lines")
        no_escaped = re.sub(r"\\[{}()\[\]]", "", expr)
        if no_escaped.count("{") != no_escaped.count("}"):
            problems.append(f"{relpath}:{lineno}: unbalanced braces in MathJax expression")
        if len(re.findall(r"\\left\b", expr)) != len(re.findall(r"\\right\b", expr)):
            problems.append(f"{relpath}:{lineno}: unbalanced \\left/\\right in MathJax expression")
        no_intervals = HALF_OPEN_INTERVAL_RE.sub("", no_escaped)
        if no_intervals.count("(") != no_intervals.count(")"):
            problems.append(f"{relpath}:{lineno}: unbalanced parentheses in MathJax expression")

    without_block = re.sub(
        r"\$\$.*?\$\$",
        lambda match: "\n" * match.group(0).count("\n"),
        no_inline,
        flags=re.DOTALL,
    )
    for lineno, line in enumerate(without_block.splitlines(), 1):
        if line.replace(r"\$", "").count("$") % 2 == 1:
            problems.append(f"{relpath}:{lineno}: unbalanced '$' delimiter in MathJax")
    return problems


def check_markdown_liquid(text: str, relpath: str) -> list[str]:
    problems: list[str] = []
    raw_start = None
    for match in LIQUID_TOKEN_RE.finditer(text):
        tag = match.group(1)
        if raw_start is not None:
            if tag == "endraw":
                raw_start = None
            continue
        lineno = line_of(text, match.start())
        if tag == "raw":
            raw_start = match.start()
        elif tag == "endraw":
            problems.append(f"{relpath}:{lineno}: Liquid endraw without raw")
        else:
            problems.append(
                f"{relpath}:{lineno}: unsafe Liquid opener {match.group(0)!r}; "
                "separate the characters with a space or wrap the literal in "
                "{% raw %} ... {% endraw %} (code fences do not escape Liquid)"
            )
    if raw_start is not None:
        problems.append(f"{relpath}:{line_of(text, raw_start)}: Liquid raw block is missing endraw")
    return problems


def check_markdown_links(text: str, relpath: str, site_dir: str) -> list[str]:
    problems: list[str] = []
    guides_dir = ROOT / GUIDES_RELPATH
    for match in MARKDOWN_LINK_RE.finditer(text):
        raw_target = match.group(1)
        if raw_target.startswith(("#", "http://", "https://", "mailto:")):
            continue
        target = raw_target.split("#", 1)[0].split("?", 1)[0]
        if not target:
            continue
        resolved = posixpath.normpath(posixpath.join(site_dir, target))
        lineno = line_of(text, match.start())
        if target.endswith(".html") and (resolved.startswith("guides/") or "guides/" in target):
            if not resolved.startswith("guides/"):
                problems.append(f"{relpath}:{lineno}: broken guide link {raw_target!r} (resolved to {resolved!r})")
            else:
                guide_md = guides_dir / (resolved[len("guides/") : -len(".html")] + ".md")
                if not guide_md.is_file():
                    problems.append(f"{relpath}:{lineno}: broken guide link {raw_target!r} (expected {guide_md.relative_to(ROOT).as_posix()})")
        elif resolved.endswith(".cpp.html"):
            cpp_file = ROOT / resolved[: -len(".html")]
            if not cpp_file.is_file():
                problems.append(f"{relpath}:{lineno}: broken library link {raw_target!r} (expected {cpp_file.relative_to(ROOT).as_posix()})")
    return problems


def check_markdown_files() -> list[str]:
    problems: list[str] = []
    targets: list[tuple[Path, str]] = []
    md_dir = ROOT / "_md"
    if md_dir.is_dir():
        for path in sorted(md_dir.rglob("*.md")):
            site_dir = path.relative_to(md_dir).parent.as_posix()
            targets.append((path, "" if site_dir == "." else site_dir))
    guides_dir = ROOT / GUIDES_RELPATH
    if guides_dir.is_dir():
        for path in sorted(guides_dir.rglob("*.md")):
            sub_dir = path.relative_to(guides_dir).parent.as_posix()
            site_dir = "guides" if sub_dir == "." else f"guides/{sub_dir}"
            targets.append((path, site_dir))
    for path, site_dir in targets:
        relpath = path.relative_to(ROOT).as_posix()
        text = path.read_text()
        problems += check_markdown_liquid(text, relpath)
        text = strip_fenced_code(text)
        problems += check_markdown_mathjax(text, relpath)
        problems += check_markdown_links(text, relpath, site_dir)
        for match in BACKTICK_COMPLEXITY_RE.finditer(text):
            lineno = line_of(text, match.start())
            problems.append(f"{relpath}:{lineno}: complexity should use MathJax, not backticks")
    return problems


def check_test_files() -> list[str]:
    problems: list[str] = []
    for path in sorted((ROOT / "test").rglob("*.test.cpp")):
        relpath = path.relative_to(ROOT).as_posix()
        if not TEST_FILE_NAME_RE.fullmatch(path.name):
            problems.append(f"{relpath}: test file name must use lowercase letters, digits, and underscores")

        text = path.read_text()
        matches = PROBLEM_DEFINE_RE.findall(text)
        standalone = re.findall(r"^\s*#define\s+STANDALONE\s*$", text, re.MULTILINE)
        if len(matches) + len(standalone) != 1:
            problems.append(f"{relpath}: expected exactly one PROBLEM URL or STANDALONE definition")
            continue

        if standalone:
            continue
        url = matches[0]
        parsed = urlparse(url)
        if parsed.scheme not in {"http", "https"} or parsed.hostname not in ALLOWED_JUDGE_HOSTS:
            problems.append(f"{relpath}: unsupported judge URL: {url}")
    return problems


def check_script_wrappers() -> list[str]:
    problems: list[str] = []
    for path in sorted((ROOT / "scripts").glob("*.py")):
        relpath = path.relative_to(ROOT).as_posix()
        match = SCRIPT_IMPL_RE.search(path.read_text())
        if match is None:
            problems.append(
                f"{relpath}: keep Python implementation under .scripts and keep public commands as thin wrappers"
            )
            continue
        impl_path = ROOT / ".scripts" / match.group(1)
        if not impl_path.is_file():
            problems.append(f"{relpath}: missing implementation: {impl_path.relative_to(ROOT).as_posix()}")
    return problems


def check_measure_dashboard_html() -> list[str]:
    problems: list[str] = []
    module_path = ROOT / "scripts" / "generate_verify_dashboard.py"
    spec = importlib_util.spec_from_file_location("generate_verify_dashboard", module_path)
    if spec is None or spec.loader is None:
        return [f"{module_path.relative_to(ROOT).as_posix()}: failed to load module spec"]
    module = importlib_util.module_from_spec(spec)
    spec.loader.exec_module(module)

    report = {
        "generatedAt": "2026-03-12T00:00:00+09:00",
        "root": str(ROOT),
        "testCount": 1,
        "summary": {"pending": 0, "running": 0, "done": 1, "error": 0, "ok": 1, "failed": 0},
        "tests": [],
    }
    html_text = module.render_html(report, json_path=ROOT / ".competitive-verifier" / "measure-dashboard.json")

    ids = re.findall(r'id="([^"]+)"', html_text)
    duplicates = sorted({element_id for element_id in ids if ids.count(element_id) > 1})
    for element_id in duplicates:
        problems.append(f"measure dashboard html: duplicate id={element_id}")

    required_ids = (
        "rows",
        "filter",
        "status-filter",
        "sort-key",
        "sort-direction",
        "summary-live",
        "summary-failed",
        "summary-visible",
    )
    for element_id in required_ids:
        if f'id="{element_id}"' not in html_text:
            problems.append(f"measure dashboard html: missing id={element_id}")

    for column in module.SORT_COLUMNS:
        key = column["key"]
        label = column["label"]
        if f'data-sort="{key}"' not in html_text:
            problems.append(f"measure dashboard html: missing data-sort={key}")
        if f'<option value="{key}">{label}</option>' not in html_text:
            problems.append(f"measure dashboard html: missing mobile sort option={key}")

    required_inline_tokens = (
        'data-detail-tab="case"',
        'data-detail-tab="raw"',
        "data-case-filter",
        "data-case-sort",
    )
    for token in required_inline_tokens:
        if token not in html_text:
            problems.append(f"measure dashboard html: missing token {token}")
    return problems


def check_measure_dashboard_screenshots() -> list[str]:
    if not any(shutil.which(name) for name in ("google-chrome", "chromium", "chromium-browser")):
        print("skip: measure dashboard screenshots (Chrome/Chromium not found)")
        return []

    command = [sys.executable, str(ROOT / "scripts" / "capture_measure_dashboard_screenshots.py")]
    proc = subprocess.run(
        command,
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0:
        detail = (proc.stderr or proc.stdout).strip()
        if "snap-confine is packaged without necessary permissions" in detail:
            print("skip: measure dashboard screenshots (chromium sandbox restriction)")
            return []
        suffix = f": {detail}" if detail else ""
        return [f"measure dashboard screenshots: capture failed{suffix}"]

    output_dir = ROOT / ".competitive-verifier" / "measure-dashboard-regression"
    expected = (
        output_dir / "desktop-top.png",
        output_dir / "desktop-scroll.png",
        output_dir / "mobile-top.png",
        output_dir / "skeleton-top.png",
    )
    problems: list[str] = []
    for path in expected:
        if not path.exists():
            problems.append(f"measure dashboard screenshots: missing output {path.relative_to(ROOT).as_posix()}")
    return problems


def main() -> int:
    parser = argparse.ArgumentParser(description="Run fast repository policy and generated-output checks.")
    parser.add_argument(
        "--full",
        action="store_true",
        help="also run the dashboard screenshot regression check",
    )
    args = parser.parse_args()

    ok = run_sync_doc_titles()
    problems = (
        check_library_files()
        + check_markdown_files()
        + check_test_files()
        + check_script_wrappers()
        + check_measure_dashboard_html()
    )
    if args.full:
        problems += check_measure_dashboard_screenshots()
    if problems:
        for problem in problems:
            print(problem, file=sys.stderr)
        ok = False
    if not ok:
        return 1
    mode = "full" if args.full else "fast"
    print(f"ok: codex self-check ({mode})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
