"""Check the ASC v0.1 source corpus through the compiler's public CLI."""

import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parent.parent
COMPILER = ROOT / "compiler" / "ascc.py"


def run_command(command, directory, input_data=""):
    return subprocess.run(
        command, cwd=directory, input=input_data, text=True, capture_output=True,
        timeout=30, check=False,
    )


def check_case(source: Path, category: str, frontend_only: bool) -> str | None:
    with TemporaryDirectory(prefix="asc-conformance-") as temporary:
        directory = Path(temporary)
        executable = directory / "program"
        command = [sys.executable, str(COMPILER), "--target=cpu"]
        check_only = frontend_only or category == "reject"
        if check_only:
            command.append("--check")
        else:
            command.extend(["-o", str(directory / "program.ll"), "--exe", str(executable)])
        compiled = run_command([*command, str(source)], directory)

        if category == "reject":
            if compiled.returncode != 1 or not compiled.stderr.strip() or "Traceback" in compiled.stderr:
                return "expected a compiler diagnostic and exit status 1"
            return None
        if compiled.returncode:
            return compiled.stderr.strip() or f"compiler exited with status {compiled.returncode}"
        if check_only:
            return None

        input_path = source.with_suffix(".stdin")
        result = run_command(
            [str(executable)], directory,
            input_path.read_text(encoding="utf-8") if input_path.exists() else "",
        )
        if category == "fatal":
            if result.returncode <= 0 or not result.stderr.strip() or "UNREACHABLE" in result.stdout:
                return "expected a runtime diagnostic, failure status, and no UNREACHABLE output"
            return None
        if result.returncode:
            return result.stderr.strip() or f"executable exited with status {result.returncode}"
        expected = source.with_suffix(".stdout").read_text(encoding="utf-8")
        actual = result.stdout
        if source.stem in {"collective_streams", "collective_eof"}:
            def normalize(output):
                lines = output.splitlines(keepends=True)
                return "".join(sorted(lines[:2]) + lines[2:])
            expected, actual = normalize(expected), normalize(actual)
        if expected != actual:
            return f"stdout differs (expected {expected!r}, received {actual!r})"
        return None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frontend-only", action="store_true",
                        help="check accept/reject behavior without generating executables")
    args = parser.parse_args()
    failed = 0
    for category in ("run", "fatal", "reject"):
        cases = sorted((ROOT / "tests" / category).glob("*.asc"))
        passed = 0
        for source in cases:
            try:
                error = check_case(source, category, args.frontend_only)
            except (OSError, subprocess.TimeoutExpired) as exc:
                error = str(exc)
            if error:
                print(f"FAIL {category}/{source.name}: {error}", file=sys.stderr)
                failed += 1
            else:
                passed += 1
        print(f"{category}: {passed}/{len(cases)} passed", flush=True)
    return int(failed != 0)


if __name__ == "__main__":
    raise SystemExit(main())
