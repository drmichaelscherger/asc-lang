from ast_nodes import Binary, Integer, Name, WriteLn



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
