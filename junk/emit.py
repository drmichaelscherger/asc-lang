from dataclasses import dataclass


@dataclass
class Integer:
    value: int


@dataclass
class Binary:
    op: str
    left: "Integer | Binary"
    right: "Integer | Binary"


def emit_expr(node, instructions):
    if isinstance(node, Integer):
        return str(node.value)

    left = emit_expr(node.left, instructions)
    right = emit_expr(node.right, instructions)

    opcode = {"+": "add", "*": "mul"}[node.op]
    temp = f"%t{len(instructions)}"
    instructions.append(f"  {temp} = {opcode} i64 {left}, {right}")
    return temp


# Build the tree for (2 + 3) * 4 by hand.
#tree = Binary("*", Binary("+", Integer(2), Integer(3)), Integer(4))
tree = Binary("+", Integer(2), Binary("*", Integer(3), Integer(4)))
instructions = []
result = emit_expr(tree, instructions)

print("define i64 @asc_add(i64 %a, i64 %b) {")
print("\n".join(instructions))
print(f"  ret i64 {result}")
print("}")

