#!/usr/bin/env python3

from __future__ import annotations

import argparse
import concurrent.futures
import functools
import os
import pathlib
import platform
import re
import subprocess
import sys
import tempfile
import threading
import time
from datetime import datetime, timezone
from typing import Any


ROOT = pathlib.Path(__file__).resolve().parent.parent
SCRIPTS_DIR = str(ROOT / ".scripts")
if SCRIPTS_DIR not in sys.path:
    sys.path.insert(0, SCRIPTS_DIR)
from verification_impl import STATE, command, read_json, resolve, select, unlimited_stack, write_json

DEFAULT_WORKERS = 1
PROBLEM_DEFINE_RE = re.compile(r"^\s*#\s*define\s+PROBLEM\b", re.MULTILINE)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Measure PROBLEM tests with assertions disabled (-ULOCAL -DNDEBUG); skip STANDALONE tests.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
    )
    parser.add_argument("paths", nargs="*", help="PROBLEM test paths; omit to measure all PROBLEM tests")
    parser.add_argument("-j", "--jobs", type=int, default=DEFAULT_WORKERS, help="number of tests to measure in parallel")
    parser.add_argument("--compile-jobs", type=int, default=1, help="number of compilations to run in parallel")
    parser.add_argument("--tle", type=float, default=60.0, help="testcase time limit")
    parser.add_argument("--skip-self-check", action="store_true", help="skip scripts/codex_self_check.py")
    parser.add_argument("--no-download", action="store_true", help="require existing testcase caches")
    parser.add_argument("--cases", action="store_true", help="print per-testcase time and memory")
    parser.add_argument("--json", dest="json_path", type=pathlib.Path, help="write measurement results to a JSON file")
    parser.add_argument("--list", action="store_true", help="list selected PROBLEM tests without running them")
    args = parser.parse_args()
    if args.jobs < 1 or args.compile_jobs < 1 or args.tle <= 0:
        parser.error("--jobs, --compile-jobs, and --tle must be positive")
    return args


def list_test_paths(paths: list[str]) -> list[pathlib.Path]:
    if paths:
        return list(dict.fromkeys(ROOT / pathlib.Path(path) for path in paths))
    return sorted(
        path
        for path in (ROOT / "test").glob("*.test.cpp")
        if PROBLEM_DEFINE_RE.search(path.read_text())
    )


def relative_test_path(path: pathlib.Path) -> str:
    return path.resolve().relative_to(ROOT.resolve()).as_posix()


@functools.lru_cache(maxsize=1)
def get_environment_info() -> dict[str, Any]:
    compiler = subprocess.run(["g++", "--version"], cwd=ROOT, capture_output=True, text=True, check=False)
    revision = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True, check=False)
    compiler_line = compiler.stdout.splitlines()[0] if compiler.stdout else None
    revision_text = revision.stdout.strip() if revision.returncode == 0 else None
    return {
        "gitRevision": revision_text,
        "compiler": compiler_line,
        "platform": platform.platform(),
        "processor": platform.processor() or None,
        "logicalCpuCount": os.cpu_count(),
    }


def parse_verification_result(result: dict[str, Any], standalone: dict[str, Any] | None = None) -> dict[str, Any]:
    cases = result.get("testcases") or []
    if standalone is not None:
        status = "AC" if standalone["returncode"] == 0 else "TLE" if standalone["returncode"] == 124 else "RE"
        cases = [{
            "name": "standalone",
            "status": status,
            "elapsed": standalone["elapsed"],
            "memory": standalone["memory"],
        }]
    slowest = max(cases, key=lambda case: case["elapsed"], default=None)
    with_memory = [case for case in cases if case.get("memory") is not None]
    heaviest = max(with_memory, key=lambda case: case["memory"], default=None)
    return {
        "cases": [
            {
                "name": case["name"],
                "status": case["status"],
                "timeSec": case["elapsed"],
                "memoryMb": case.get("memory"),
            }
            for case in cases
        ],
        "caseCount": len(cases),
        "timedCaseCount": len(cases),
        "passedCaseCount": sum(case["status"] == "AC" for case in cases),
        "slowestSec": slowest["elapsed"] if slowest else None,
        "slowestCase": slowest["name"] if slowest else None,
        "averageSec": sum(case["elapsed"] for case in cases) / len(cases) if cases else None,
        "maxMemoryMb": heaviest["memory"] if heaviest else None,
        "maxMemoryCase": heaviest["name"] if heaviest else None,
        "summary": result["status"],
    }


def make_empty_entry(path: pathlib.Path) -> dict[str, Any]:
    return {
        "path": relative_test_path(path),
        "phase": "pending",
        "problem": None,
        "compiler": {"command": [], "wallSec": None},
        "run": {
            "command": [],
            "returnCode": None,
            "wallSec": None,
            "ok": False,
            "parsed": {
                "cases": [],
                "caseCount": 0,
                "timedCaseCount": 0,
                "passedCaseCount": 0,
                "slowestSec": None,
                "slowestCase": None,
                "averageSec": None,
                "maxMemoryMb": None,
                "maxMemoryCase": None,
                "summary": None,
            },
            "output": "",
        },
    }


def run_one_test(
    resolved_all: dict[str, Any],
    path: pathlib.Path,
    *,
    tle: float,
    compile_slots: threading.Semaphore,
) -> dict[str, Any]:
    relative_path = relative_test_path(path)
    resolved = select(resolved_all, [relative_path])
    verification = resolved["files"][relative_path]["verification"][0]
    compile_command = verification.pop("compile")
    directory = ROOT / compile_command[3]
    (directory / "run.json").unlink(missing_ok=True)
    with compile_slots:
        compiled = command(compile_command, capture=True)
    compile_info = read_json(directory / "compile.json")
    entry = make_empty_entry(path)
    entry["phase"] = "done"
    entry["problem"] = verification.get("problem")
    entry["compiler"] = {
        "command": compile_command[5:],
        "wallSec": compile_info["elapsed"] if compile_info else None,
    }
    if compiled.returncode:
        entry["phase"] = "error"
        entry["run"].update({"returnCode": compiled.returncode, "output": compiled.stdout})
        return entry
    STATE.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="measure-", dir=STATE) as temporary:
        temporary_path = pathlib.Path(temporary)
        input_path = temporary_path / "input.json"
        result_path = temporary_path / "result.json"
        write_json(input_path, resolved)
        args = [
            "competitive-verifier",
            "verify",
            "--verify-json",
            str(input_path),
            "--output",
            str(result_path),
            "--check-error",
            "--no-download",
            "--tle",
            str(tle),
        ]
        started = time.perf_counter()
        completed = command(args, capture=True)
        elapsed = time.perf_counter() - started
        results = read_json(result_path, {}).get("files", {}).get(relative_path, {}).get("verifications", [])
    result = results[0] if results else {"status": "failure"}
    standalone = read_json(directory / "run.json") if verification["type"] == "command" else None
    parsed = parse_verification_result(result, standalone)
    entry["run"] = {
        "command": verification["command"],
        "returnCode": completed.returncode,
        "wallSec": elapsed,
        "ok": completed.returncode == 0 and result["status"] == "success",
        "parsed": parsed,
        "output": compiled.stdout + completed.stdout,
    }
    return entry


def format_entry_summary(entry: dict[str, Any]) -> str:
    path = entry["path"]
    compile_sec = entry["compiler"]["wallSec"]
    compile_text = f"{compile_sec:.2f}s" if compile_sec is not None else "n/a"
    if entry["phase"] == "error":
        if compile_sec is not None:
            return f"{path}: compile error (compile={compile_text})"
        return f"{path}: error"
    parsed = entry["run"]["parsed"]
    status = "ok" if entry["run"]["ok"] else "failed"
    counts = f"{parsed['passedCaseCount']}/{parsed['caseCount']} AC"
    if parsed["slowestSec"] is not None:
        slowest_text = f"{parsed['slowestSec']:.4f}s ({parsed['slowestCase']})"
    else:
        slowest_text = "n/a"
    avg_text = f"{parsed['averageSec']:.4f}s" if parsed["averageSec"] is not None else "n/a"
    if parsed["maxMemoryMb"] is not None:
        mem_text = f"{parsed['maxMemoryMb']:.3f}MB ({parsed['maxMemoryCase']})"
    else:
        mem_text = "n/a"
    return f"{path}: {status} ({counts}) compile={compile_text} slowest={slowest_text} avg={avg_text} max_mem={mem_text}"


def print_entry(entry: dict[str, Any], *, show_cases: bool) -> None:
    print(format_entry_summary(entry), flush=True)
    if entry["phase"] == "error":
        output = entry["run"]["output"].strip()
        if output:
            print(output, file=sys.stderr, flush=True)
        return
    cases = entry["run"]["parsed"]["cases"]
    if show_cases:
        for case in cases:
            mem_part = f"  {case['memoryMb']:.3f}MB" if case.get("memoryMb") is not None else ""
            print(f"  {case['status']:<3} {case['timeSec']:.4f}s{mem_part}  {case['name']}", flush=True)
    elif not entry["run"]["ok"]:
        failed_cases = [case for case in cases if case["status"] != "AC"]
        for case in failed_cases:
            mem_part = f"  {case['memoryMb']:.3f}MB" if case.get("memoryMb") is not None else ""
            print(f"  {case['status']:<3} {case['timeSec']:.4f}s{mem_part}  {case['name']}", flush=True)
        if not failed_cases:
            output = entry["run"]["output"].strip()
            if output:
                print(output, file=sys.stderr, flush=True)


def make_report(entries: list[dict[str, Any]]) -> dict[str, Any]:
    ok_count = sum(1 for entry in entries if entry["phase"] == "done" and entry["run"]["ok"])
    return {
        "generatedAt": datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds"),
        "environment": get_environment_info(),
        "summary": {
            "total": len(entries),
            "ok": ok_count,
            "failed": len(entries) - ok_count,
        },
        "tests": entries,
    }


def main() -> int:
    args = parse_args()
    tests = list_test_paths(args.paths)

    if args.list:
        selected: list[str] = []
        for path in tests:
            if not path.is_file():
                raise ValueError(f"unknown test path: {relative_test_path(path)}")
            relpath = relative_test_path(path)
            if PROBLEM_DEFINE_RE.search(path.read_text()):
                selected.append(relpath)
            else:
                print(f"skip {relpath}: STANDALONE requires assertions; use scripts/run_verify.py")
        for relpath in selected:
            print(relpath)
        return 0

    if not args.skip_self_check:
        self_check = command([sys.executable, "scripts/codex_self_check.py"])
        if self_check.returncode != 0:
            return self_check.returncode

    unlimited_stack()
    resolved_all = resolve(min(8, max(1, os.cpu_count() or 1)), tle=args.tle, release=True)
    problem_tests: list[pathlib.Path] = []
    for path in tests:
        relative_path = relative_test_path(path)
        verifications = resolved_all["files"].get(relative_path, {}).get("verification", [])
        if not verifications:
            raise ValueError(f"unknown test path: {relative_path}")
        if verifications[0]["type"] == "command":
            print(f"skip {relative_path}: STANDALONE requires assertions; use scripts/run_verify.py")
        else:
            problem_tests.append(path)
    tests = problem_tests
    if not tests:
        print("no PROBLEM tests selected")
        return 0

    if not args.no_download:
        STATE.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="measure-download-", dir=STATE) as temporary:
            input_path = pathlib.Path(temporary) / "input.json"
            write_json(input_path, select(resolved_all, [relative_test_path(path) for path in tests]))
            downloaded = command([sys.executable, ".scripts/download_testdata_impl.py", str(input_path)])
            if downloaded.returncode:
                return downloaded.returncode

    worker_count = min(args.jobs, len(tests))
    compile_worker_count = min(args.compile_jobs, worker_count)
    compile_slots = threading.Semaphore(compile_worker_count)
    entries: list[dict[str, Any] | None] = [None] * len(tests)

    print(
        f"parallel tests={worker_count}, compile slots={compile_worker_count}, sequential cases/test",
        flush=True,
    )
    with concurrent.futures.ThreadPoolExecutor(max_workers=worker_count) as executor:
        futures = {
            executor.submit(run_one_test, resolved_all, path, tle=args.tle, compile_slots=compile_slots): index
            for index, path in enumerate(tests)
        }
        for future in concurrent.futures.as_completed(futures):
            index = futures[future]
            path = tests[index]
            try:
                entry = future.result()
            except Exception as exc:
                entry = make_empty_entry(path)
                entry["phase"] = "error"
                entry["run"]["output"] = str(exc)
            entries[index] = entry
            print_entry(entry, show_cases=args.cases)

    completed_entries = [entry for entry in entries if entry is not None]
    if args.json_path is not None:
        write_json(args.json_path, make_report(completed_entries))
        print(f"json: {args.json_path}")

    return int(any(not entry["run"]["ok"] for entry in completed_entries))


if __name__ == "__main__":
    raise SystemExit(main())
