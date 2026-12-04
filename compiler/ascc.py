"""Command-line driver for the ASC compiler."""

import argparse
import sys
from pathlib import Path
from pprint import pprint

from parser import parse_compilation_unit
from semantic import SemanticResult, analyze


def emit_program(unit: SemanticResult, *, target: str, output: Path, executable: Path) -> None:
    """Placeholder for lowering the checked AST and building the executable."""
    raise NotImplementedError(f"Code generation for target '{target}' is pending. Use --check or --dump-ast.")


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
    except NotImplementedError as error:
        print(f"{cli.prog}: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
