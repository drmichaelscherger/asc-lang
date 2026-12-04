"""Command-line driver for the ASC compiler."""

import argparse
import subprocess
import sys
from pathlib import Path
from pprint import pprint

from llvm_codegen import emit_cpu_search_program
from parser import parse_compilation_unit
from semantic import SemanticResult, analyze


def emit_program(unit: SemanticResult, *, target: str, output: Path, executable: Path) -> None:
    """Emit LLVM IR and link it against the selected runtime."""
    ir = emit_cpu_search_program(unit)
    runtime = Path(__file__).resolve().parent.parent / "runtime"
    subprocess.run(["make", "-s", "-C", str(runtime), "all"], check=True)
    output.write_text(ir, encoding="utf-8")
    subprocess.run([
        "clang", "-Wno-override-module", "-x", "ir", str(output.resolve()),
        "-x", "none", str(runtime / "build" / f"libasc_{target}.a"),
        "-o", str(executable.resolve()),
    ], check=True)


def main(argv: list[str] | None = None) -> int:
    cli = argparse.ArgumentParser(description="ASC Compiler")
    cli.add_argument("source_file", type=Path, help="ASC source file")
    cli.add_argument("--target", default="cpu", choices=["cpu"], help="execution target")
    cli.add_argument("--output", "-o", type=Path, default=Path("a.ll"), help="LLVM IR output path")
    cli.add_argument("--exe", type=Path, default=Path("a.out"), help="executable output path")
    front_end = cli.add_mutually_exclusive_group()
    front_end.add_argument("--check", action="store_true", help="check lexical, syntax, and semantic rules")
    front_end.add_argument("--dump-ast", action="store_true", help="print the parsed compilation unit")
    args = cli.parse_args(argv)

    try:
        unit = parse_compilation_unit(args.source_file.read_bytes())
    except (OSError, SyntaxError) as error:
        print(f"{args.source_file}: {error}", file=sys.stderr)
        return 1

    if args.dump_ast:
        pprint(unit)
        return 0
    try:
        checked = analyze(unit)
    except SyntaxError as error:
        print(f"{args.source_file}: {error}", file=sys.stderr)
        return 1

    if args.check:
        return 0

    try:
        emit_program(checked, target=args.target, output=args.output, executable=args.exe)
    except (NotImplementedError, OSError, subprocess.CalledProcessError) as error:
        print(f"{cli.prog}: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
