"""Compile the offline fixtures against current production bytes."""
from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import sys

TESTS = Path(__file__).resolve().parent
PACKAGE = TESTS.parent
CHECKS = PACKAGE / "out/tests"
PRODUCTION = PACKAGE / "plugin.c"
SDK = PACKAGE.parent / "Cabbird-1.5.1/include"
BASELINE = CHECKS / "production-baseline.c"
CASES = [
    ("contract", "contract.c", []),
    ("field_shadow", "field_shadow.c", []),
    ("target", "test-bosscompanion-target.c", []),
    ("lifecycle", "test-bosscompanion-lifecycle.c", []),
    ("lifecycle signed-owner", "test-bosscompanion-lifecycle.c", ["signed-owner"]),
    ("lifecycle wrong-entity", "test-bosscompanion-lifecycle.c", ["wrong-entity"]),
    ("combat", "test-bosscompanion-combat.c", []),
    ("startup", "test-bosscompanion-startup.c", []),
    ("growth", "test-bosscompanion-growth.c", []),
    ("control", "test-bosscompanion-control.c", []),
    ("features", "test-bosscompanion-features.c", []),
    ("health-before-combat", "test-bosscompanion-health.c", []),
    ("tactics", "test-bosscompanion-tactics.c", []),
]


def run_case(label, source, args):
    compiler = shutil.which("gcc")
    if not compiler:
        raise SystemExit("Installed MinGW gcc was not found")
    exe = CHECKS / (source.replace(".c", "") + ("-" + "-".join(args) if args else "") + ".exe")
    build = subprocess.run([
        compiler, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-I", str(SDK), "-I", str(CHECKS),
        str(CHECKS / source), "-o", str(exe), "-lkernel32", "-lmsvcrt", "-lbcrypt",
    ], capture_output=True, text=True)
    if build.returncode:
        return {"label": label, "stage": "compile", "exit_code": build.returncode,
                "stderr": build.stderr.strip()[:4000]}
    done = subprocess.run([str(exe), *args], capture_output=True, text=True)
    return {"label": label, "stage": "run", "exit_code": done.returncode,
            "stdout": done.stdout.strip(), "stderr": done.stderr.strip()[:4000]}


def main():
    candidate = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else PRODUCTION
    CHECKS.mkdir(parents=True, exist_ok=True)
    for path in TESTS.iterdir():
        if path.suffix in {".c", ".h"}:
            shutil.copy2(path, CHECKS / path.name)
    source_bytes = candidate.read_bytes()
    source_digest = hashlib.sha256(source_bytes).hexdigest()
    production_before = hashlib.sha256(PRODUCTION.read_bytes()).hexdigest()
    BASELINE.write_bytes(source_bytes)
    results = [run_case(*case) for case in CASES]
    production_after = hashlib.sha256(PRODUCTION.read_bytes()).hexdigest()
    results.append({"label": "production unchanged", "stage": "verify", "exit_code": 0 if production_after == production_before else 1,
                    "stdout": production_after})
    failures = [result for result in results if result["exit_code"] != 0]
    result = {"tested_source_sha256": source_digest, "production_sha256": production_after, "results": results, "failures": len(failures)}
    output = CHECKS / ("result.json" if candidate == PRODUCTION else "result-before-fix.json")
    output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    for case in results:
        print(f"[{'ok' if case['exit_code'] == 0 else 'FAIL'}] {case['label']} exit={case['exit_code']}")
        if case.get("stdout"):
            print("   " + case["stdout"].replace("\n", "\n   ")[:800])
        if case.get("stderr"):
            print(case["stderr"][:2000])
    print(f"failures={len(failures)}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
