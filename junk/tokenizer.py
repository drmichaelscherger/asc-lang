import re
from typing import NamedTuple
from dataclasses import dataclass
from pathlib import Path
import sys
import argparse
import subprocess


@dataclass
class Integer:
    value: int


@dataclass
class Binary:
    op: str
    left: "Integer | Binary | Name"
    right: "Integer | Binary | Name"

@dataclass
class Name:
    name: str

class Token(NamedTuple):
    kind  : str
    value : int | str
    pos   : int


def emit_expr(
        node: Integer | Name | Binary, 
        instructions: list, 
        symbol_table: dict
) -> str:

    if isinstance(node, Integer):
        return str(node.value)

    if isinstance(node, Name):
        if node.name in symbol_table:
            return str(symbol_table[node.name])
        else:
            raise SyntaxError(f"Unknown identifier {node.name}") 

    if isinstance(node, Binary):
        left = emit_expr(node.left, instructions, symbol_table)
        right = emit_expr(node.right, instructions, symbol_table)
        opcode = {"+": "add", "-": "sub", "*": "mul"}[node.op]
        temp = f"%t{len(instructions)}"
        instructions.append(f"  {temp} = {opcode} i64 {left}, {right}")
        return str(temp)

    raise SyntaxError("Error in emit_expr")


def tokenize(
    code: str
) -> list[Token]:

    token_specification = [
        ("INT",         r"[0-9]+"),                 # Integer
        ("LPAREN",      r"\("),                     # Left parenthesis
        ("RPAREN",      r"\)"),                     # Right parenthesis
        ("PLUS",        r"\+"),                     # Addition operator
        ("MINUS",       r"\-"),                     # Subtraction operator   
        ("MUL",         r"\*"),                     # Multiplication operator
        ("SKIP",        r"[ \t\r\n]+"),             # Whitespace (ignored)
        ("ASSIGN",      r"="),                      # Assign
        ("LET",         r"\blet\b"),                # LET
        ("IDENT",       r"[A-Za-z_][A-Za-z0-9_]*"), # Identifiers
        ("SEMICOLON",   r"\;"),                     # Semicolon
        ("MISMATCH",    r"."),                         # Any other character
    ]
    
    tok_regex = "|".join(f"(?P<{name}>{pattern})" for name, pattern in token_specification)
    tokens: list[Token] = []
    
    for match in re.finditer(tok_regex, code):
        kind = match.lastgroup
        assert kind is not None
        value: int | str = match.group()
        pos = match.start()
        
        if kind == "INT":
            value = int(value)
        elif kind == "SKIP":
            continue
        elif kind == "MISMATCH":
            raise SyntaxError(f"Unexpected character {value!r} at index {pos}")
            
        tokens.append(Token(kind, value, pos))
 #       tokens.append(value)        
    return tokens



def parse_integer(
    tokens: list[Token], 
    index: int
) -> tuple[Integer, int]:
    
    if index >= len(tokens):
        raise SyntaxError("Expected an integer at end of input")

    token = tokens[index]
    if token.kind != "INT":
        raise SyntaxError(f"Expected an integer at index {token.pos}")

    return Integer(int(token.value)), index+1



def parse_multiplication(
    tokens: list[Token], 
    index: int,
    symbol_table: dict
) -> tuple[Integer | Binary | Name, int]:
    
    left, index = parse_unary(tokens, index, symbol_table)

    while index < len(tokens) and tokens[index].kind == "MUL":
        # Consume the '*' token.
        index += 1
        # Parse the integer on its right.
        right, index = parse_unary(tokens, index, symbol_table)
        # Build Binary("*", left, right) and save it back into left.
        left = Binary("*", left, right)
    
    return left, index


def parse_addition(
    tokens: list[Token], 
    index: int,
    symbol_table: dict
) -> tuple[Integer | Binary | Name, int]:

    left, index = parse_multiplication(tokens, index, symbol_table)

    while index < len(tokens) and tokens[index].kind in ("PLUS", "MINUS"):
        op = str(tokens[index].value)
        # Consume the '+' or '-'token.
        index += 1
        # Parse the integer on its right.
        right, index = parse_multiplication(tokens, index, symbol_table)
        # Build Binary("+", left, right) and save it back into left.
        left = Binary(op, left, right)
    return left, index


def parse_primary(
    tokens: list[Token], 
    index: int,
    symbol_table: dict
) -> tuple[Integer | Binary | Name, int]:

    if index < len(tokens) and tokens[index].kind == "IDENT":
        return Name(str(tokens[index].value)), index + 1
    
    if index < len(tokens) and tokens[index].kind == "LPAREN":
        node, index = parse_addition(tokens, index+1, symbol_table)

        if index == len(tokens):
            raise SyntaxError("Expected ')' at end of input")

        token = tokens[index]
        if token.kind != "RPAREN":
            raise SyntaxError(f"Expected ')' at index {token.pos}")

        return node, index + 1

    return parse_integer(tokens, index)        


def parse_unary(
    tokens: list[Token], 
    index: int,
    symbol_table: dict
) -> tuple[Integer | Binary | Name, int]:

    if index < len(tokens) and tokens[index].value in ("+", "-"):
        op = str(tokens[index].value)
        node, next_index = parse_unary(tokens, index+1, symbol_table)
        if op == "-":
            return Binary(op, Integer(0), node), next_index
        else:
            return node, next_index
    else:
        return parse_primary(tokens, index, symbol_table)



def parse_declaration(
    tokens: list[Token],
    index: int,
    symbol_table: dict
) -> tuple[str, Integer | Binary | Name, int]:

    # Consume LET, IDENT, and ASSIGN, saving the identifier's value as name
    if index < len(tokens) and tokens[index].kind == "LET":
        index += 1
        if index < len(tokens) and tokens[index].kind == "IDENT":
            name = str(tokens[index].value)
            index += 1
            if index < len(tokens) and tokens[index].kind == "ASSIGN":
                initializer, index = parse_addition(tokens, index+1, symbol_table)
            else:
                raise SyntaxError(f"Missing = at index {tokens[index].pos}")
        else:
            raise SyntaxError("Missing identifier")
    else:
        raise SyntaxError("Missing let statement")

    return name, initializer, index



def parse_program(source:str):
    tokens = tokenize(source)
    name, initializer, next_index = parse_declaration(tokens, 0, symbol_table)
    if next_index == len(tokens):
        raise SyntaxError("Expected ';' at end of input")
    if tokens[next_index].kind != "SEMICOLON":
        raise SyntaxError(f"Missing semicolon at index {tokens[next_index].pos}")

    expression, next_index = parse_addition(tokens, next_index+1, symbol_table)
    if next_index != len(tokens):
        raise SyntaxError(f"Unexpected token at index {tokens[next_index].pos}")


    return name, initializer, expression






# Example usage
if __name__ == "__main__":
    cmdline_parser = argparse.ArgumentParser(description="ASC Compiler")
    cmdline_parser.add_argument("source_file", type=str, help="ASC source file")
    cmdline_parser.add_argument("--target", default="cpu", choices=["cpu", "cpu-simd", "gpu"], help="Execution target")
    cmdline_parser.add_argument("--output", "-o", type=Path, default="a.ll", help="Output file path")
    cmdline_parser.add_argument("--exe", type=Path, default="a.out", help="Executable file path")
    cmdline_args = cmdline_parser.parse_args()

    symbol_table = {"a": "%a", "b": "%b"}
    instructions: list[str] = []

    source = Path(cmdline_args.source_file).read_text(encoding="utf-8")

    try:
        name, initializer, expression = parse_program(source)
        symbol_table[name] = emit_expr(initializer, instructions, symbol_table)
        result = emit_expr(expression, instructions, symbol_table)
    except SyntaxError as error:
        print(f"{cmdline_args.source_file}: {error}", file=sys.stderr)
        raise SystemExit(1)

    llvm_ir = ""
    llvm_ir += "define i64 @asc_add(i64 %a, i64 %b) {" + "\n"
    llvm_ir += "\n".join(instructions) + "\n"
    llvm_ir += f"  ret i64 {result}" + "\n"
    llvm_ir += "}" + "\n"


    outfp = Path(cmdline_args.output)
    bytes_written = outfp.write_text(llvm_ir, encoding="utf-8")
    if bytes_written != len(llvm_ir):
        raise OSError(f"Incomplete write: expected {len(llvm_ir)} bytes, wrote {bytes_written}")


    subprocess.run(
        ["clang", "driver.c", str(cmdline_args.output), "-o", str(cmdline_args.exe)],
        check=True,    
        )

