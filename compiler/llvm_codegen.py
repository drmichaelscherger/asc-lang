from __future__ import annotations

import ast_nodes as ast
from semantic import SemanticResult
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


def emit_cpu_search_program(checked: SemanticResult) -> str:
    """Lower the initial CPU subset with one fixed-capacity association."""
    unsupported = "CPU code generation currently supports the single-association integer subset"
    match checked.unit.units:
        case (ast.MainProgram(declarations=declarations, body=body),):
            pass
        case _:
            raise NotImplementedError(unsupported)

    associations = [decl for decl in declarations if isinstance(decl, ast.AssociationDeclaration)]
    if len(associations) != 1:
        raise NotImplementedError(unsupported)
    association = associations[0].name

    variables: dict[tuple[str, str], list[str]] = {
        ("scalar", "logical"): [],
        ("scalar", "int"): [],
        ("parallel", "int"): [],
        ("parallel", "logical"): [],
        ("parallel", "index"): [],
    }
    for decl in declarations:
        if isinstance(decl, ast.AssociationDeclaration):
            continue
        if not isinstance(decl, ast.VariableDeclaration) or decl.dimensions:
            raise NotImplementedError(unsupported)
        group = variables.get((decl.mode, decl.type_name))
        if group is None:
            raise NotImplementedError(unsupported)
        group.append(decl.name)

    match (variables["scalar", "logical"], variables["parallel", "logical"],
           variables["parallel", "index"]):
        case ([status], [rows], [index]) if rows == association:
            pass
        case _:
            raise NotImplementedError(unsupported)

    field_names = variables["parallel", "int"]
    members = associations[0].fields
    if (not field_names or any(member.indices for member in members) or
        {member.name for member in members} != set(field_names)):
        raise NotImplementedError(unsupported)
    fields = {name: f"%field{position}" for position, name in enumerate(field_names)}
    controls = set(variables["scalar", "int"])
    counters: dict[str, str] = {}
    operations: list[str] = []

    relations = {op: code for code, op in enumerate(("==", "!=", "<", "<=", ">", ">="))}
    integer_ops = {op: code for code, op in enumerate(("+", "-", "*", "/", "%", "&", "^", "|"))}

    field_slots = list(fields.values())

    def emit_integer_field(expression: ast.Expression, destination: str | None = None) -> str:
        if isinstance(expression, ast.ParallelField) and not expression.indices and expression.name in fields:
            source = fields[expression.name]
            if destination is not None:
                operations.append(f"  call void @asc_assign_i64(ptr %ctx, ptr {destination}, ptr {source})")
                return destination
            return source

        if destination is None:
            destination = f"%field{len(field_slots)}"
            field_slots.append(destination)
        match expression:
            case ast.Integer(value):
                operations.append(f"  call void @asc_broadcast_i64(ptr %ctx, ptr {destination}, i64 {value})")
            case ast.Unary("+", operand):
                emit_integer_field(operand, destination)
            case ast.Unary("-", operand):
                emit_integer_field(ast.Binary("-", ast.Integer(0), operand), destination)
            case ast.Unary("~", operand):
                emit_integer_field(ast.Binary("^", operand, ast.Integer(-1)), destination)
            case ast.Binary(op, lhs, rhs) if op in integer_ops:
                left = emit_integer_field(lhs)
                right = emit_integer_field(rhs)
                operations.append(
                    f"  call void @asc_binary_i64(ptr %ctx, ptr {destination}, "
                    f"ptr {left}, ptr {right}, i32 {integer_ops[op]})"
                )
            case _:
                raise NotImplementedError(unsupported)
        return destination

    def emit_search(condition: ast.Expression) -> None:
        match condition:
            case ast.Unary("!", operand):
                operations.append("  call void @asc_save_responders(ptr %ctx)")
                emit_search(operand)
                operations.append("  call void @asc_complement_responders(ptr %ctx)")
            case ast.Binary("&&", lhs, rhs):
                emit_search(lhs)
                emit_search(rhs)
            case ast.Binary("||", lhs, rhs):
                operations.append("  call void @asc_save_responders(ptr %ctx)")
                emit_search(lhs)
                operations.append("  call void @asc_prepare_or_rhs(ptr %ctx)")
                emit_search(rhs)
                operations.append("  call void @asc_union_responders(ptr %ctx)")
            case ast.Binary("^^", lhs, rhs):
                operations.append("  call void @asc_save_responders(ptr %ctx)")
                emit_search(lhs)
                operations.append("  call void @asc_swap_responders(ptr %ctx)")
                emit_search(rhs)
                operations.append("  call void @asc_xor_responders(ptr %ctx)")
            case ast.Binary(op, lhs, ast.Integer(threshold)) if op in relations:
                left = emit_integer_field(lhs)
                operations.append(
                    f"  call void @asc_compare_scalar_i64(ptr %ctx, ptr {left}, "
                    f"i64 {threshold}, i32 {relations[op]})"
                )
            case ast.Binary(op, lhs, rhs) if op in relations:
                left = emit_integer_field(lhs)
                right = emit_integer_field(rhs)
                operations.append(
                    f"  call void @asc_compare_i64(ptr %ctx, ptr {left}, "
                    f"ptr {right}, i32 {relations[op]})"
                )
            case _:
                raise NotImplementedError(unsupported)

    def emit_masked_block(block: ast.StatementBlock) -> None:
        label = len(operations)
        operations.extend([
            f"  %responders{label} = call i32 @asc_any_responders(ptr %ctx)",
            f"  %active{label} = icmp ne i32 %responders{label}, 0",
            f"  br i1 %active{label}, label %mask_body{label}, label %mask_end{label}",
            f"mask_body{label}:",
        ])
        emit_block(block, masked=True)
        operations.extend([f"  br label %mask_end{label}", f"mask_end{label}:"])

    def emit_row_initializer(row_index: str, initializer: ast.StatementBlock) -> None:
        for statement in initializer:
            match statement:
                case ast.Assignment(ast.Subscript(name, (ast.Name(selector),)), expression) if (
                    name in fields and selector == index
                ):
                    match expression:
                        case ast.Integer(value):
                            operand = str(value)
                        case ast.Name(counter) if counter in counters:
                            operand = counters[counter]
                        case _:
                            raise NotImplementedError(unsupported)
                    operations.append(
                        f"  call void @asc_store_index_i64(ptr %ctx, ptr {fields[name]}, i64 {row_index}, i64 {operand})"
                    )
                case _:
                    raise NotImplementedError(unsupported)

    def emit_loop(control: str, start: int, stop: int, direction: str,
                  loop_body: ast.StatementBlock, masked: bool) -> None:
        label = len(operations)
        counter = f"%counter{label}"
        comparison, step = ("sle", 1) if direction == "to" else ("sge", -1)
        operations.extend([
            f"  br label %for_entry{label}",
            f"for_entry{label}:",
            f"  %in_range{label} = icmp {comparison} i64 {start}, {stop}",
            f"  br i1 %in_range{label}, label %for_body{label}, label %for_end{label}",
            f"for_body{label}:",
            f"  {counter} = phi i64 [ {start}, %for_entry{label} ], [ %next{label}, %for_step{label} ]",
        ])
        counters[control] = counter
        emit_block(loop_body, masked)
        del counters[control]
        operations.extend([
            f"  %last{label} = icmp eq i64 {counter}, {stop}",
            f"  br i1 %last{label}, label %for_end{label}, label %for_step{label}",
            f"for_step{label}:",
            f"  %next{label} = add i64 {counter}, {step}",
            f"  br label %for_body{label}",
            f"for_end{label}:",
        ])

    def emit_block(block: ast.StatementBlock, masked: bool = False) -> None:
        for statement in block:
            match statement:
                case ast.Allocate(index_name, rows_name, initializer) if (
                    index_name == index and rows_name == association
                ):
                    row_index = f"%row{len(operations)}"
                    operations.append(f"  {row_index} = call i64 @asc_allocate_row(ptr %ctx)")
                    emit_row_initializer(row_index, initializer)
                    if not masked:
                        operations.append("  call void @asc_activate_all(ptr %ctx)")
                case ast.Release(condition, rows_name) if rows_name == association:
                    operations.append("  call void @asc_save_responders(ptr %ctx)")
                    emit_search(condition)
                    operations.append("  call void @asc_release_responders(ptr %ctx)")
                    operations.append("  call void @asc_restore_responders(ptr %ctx)")
                case ast.ScalarFor(ast.Name(control), ast.Integer(start), ast.Integer(stop),
                                   direction, loop_body) if control in controls and control not in counters:
                    emit_loop(control, start, stop, direction, loop_body, masked)
                case ast.Assignment(ast.ParallelField(name, ()), expression) if name in fields:
                    emit_integer_field(expression, fields[name])
                case ast.Assignment(
                    destination,
                    ast.FunctionCall("writeln", (
                        ast.Name("stdout"),
                        ast.FunctionCall("count", (condition,)),
                    )),
                ) if destination == status:
                    count = f"%count{len(operations)}"
                    operations.append("  call void @asc_save_responders(ptr %ctx)")
                    emit_search(condition)
                    operations.extend([
                        f"  {count} = call i64 @asc_count_responders(ptr %ctx)",
                        "  call void @asc_restore_responders(ptr %ctx)",
                        f"  call i32 (ptr, ...) @printf(ptr @count_format, i64 {count})",
                    ])
                case ast.Assignment(
                    destination,
                    ast.FunctionCall("writeln", (ast.Name("stdout"), ast.FunctionCall(reduction, args))),
                ) if destination == status and reduction in {"minval", "maxval", "nthval"}:
                    match (reduction, args):
                        case ("minval" | "maxval", (ast.ParallelField(name, ()),)) if name in fields:
                            kind, position = int(reduction == "maxval"), 0
                        case ("nthval", (ast.ParallelField(name, ()), ast.Integer(position))) if name in fields:
                            kind = 2
                        case _:
                            raise NotImplementedError(unsupported)
                    result = f"%reduction{len(operations)}"
                    operations.extend([
                        f"  {result} = call i64 @asc_reduce_i64(ptr %ctx, ptr {fields[name]}, "
                        f"i32 {kind}, i64 {position})",
                        f"  call i32 (ptr, ...) @printf(ptr @count_format, i64 {result})",
                    ])
                case ast.SetScope(condition, scope_body):
                    operations.append("  call void @asc_save_responders(ptr %ctx)")
                    emit_search(condition)
                    emit_masked_block(scope_body)
                    operations.append("  call void @asc_restore_responders(ptr %ctx)")
                    if not masked:
                        operations.append("  call void @asc_activate_all(ptr %ctx)")
                case ast.Any(condition, yes, no):
                    emit_existence(condition, yes, no, masked, narrow=False)
                case ast.If(condition, yes, ast.ElseNany() as no):
                    emit_existence(condition, yes, no, masked, narrow=True)
                case ast.If(
                    condition,
                    then_body,
                    alternative,
                ) if (checked.expression_types[id(condition)].mode == "parallel"
                      and (alternative is None or isinstance(alternative, ast.Else))):
                    operations.append("  call void @asc_save_responders(ptr %ctx)")
                    emit_search(condition)
                    if alternative is not None:
                        # Snapshot the false partition before the then arm can change the field.
                        operations.append("  call void @asc_save_nonresponders(ptr %ctx)")
                    emit_masked_block(then_body)
                    if alternative is not None:
                        operations.append("  call void @asc_restore_responders(ptr %ctx)")
                        emit_masked_block(alternative.body)
                    operations.append("  call void @asc_restore_responders(ptr %ctx)")
                    if not masked:
                        operations.append("  call void @asc_activate_all(ptr %ctx)")
                case _:
                    raise NotImplementedError(unsupported)

    def emit_existence(condition: ast.Expression, yes: ast.StatementBlock,
                       no: ast.ElseNany | None, masked: bool, *, narrow: bool) -> None:
        label = len(operations)
        operations.append("  call void @asc_save_responders(ptr %ctx)")
        emit_search(condition)
        operations.extend([
            f"  %exists{label} = call i32 @asc_any_responders(ptr %ctx)",
            f"  %found{label} = icmp ne i32 %exists{label}, 0",
        ])
        if not narrow:
            operations.append("  call void @asc_restore_responders(ptr %ctx)")
        operations.extend([
            f"  br i1 %found{label}, label %exists_yes{label}, label %exists_no{label}",
            f"exists_yes{label}:",
        ])
        emit_block(yes, masked or narrow)
        if narrow:
            operations.append("  call void @asc_restore_responders(ptr %ctx)")
        operations.extend([f"  br label %exists_end{label}", f"exists_no{label}:"])
        if narrow:
            operations.append("  call void @asc_restore_responders(ptr %ctx)")
        if no is not None:
            emit_block(no.body, masked)
        operations.extend([f"  br label %exists_end{label}", f"exists_end{label}:"])
        if not masked:
            operations.append("  call void @asc_activate_all(ptr %ctx)")

    emit_block(body)
    instructions = "\n".join(operations)
    allocations = []
    for position, pointer in enumerate(field_slots):
        next_block = f"allocate_field{position + 1}" if position + 1 < len(field_slots) else "run"
        allocations.extend([
            f"allocate_field{position}:",
            f"  {pointer} = call ptr @asc_alloc_i64(ptr %ctx)",
            f"  %no_field{position} = icmp eq ptr {pointer}, null",
            f"  br i1 %no_field{position}, label %cleanup_failed, label %{next_block}",
        ])
    allocation_instructions = "\n".join(allocations)
    return rf"""declare ptr @asc_init_empty(i64)
declare i64 @asc_allocate_row(ptr)
declare void @asc_activate_all(ptr)
declare ptr @asc_alloc_i64(ptr)
declare void @asc_finalize(ptr)
declare void @asc_broadcast_i64(ptr, ptr, i64)
declare void @asc_assign_i64(ptr, ptr, ptr)
declare void @asc_binary_i64(ptr, ptr, ptr, ptr, i32)
declare void @asc_store_index_i64(ptr, ptr, i64, i64)
declare void @asc_release_responders(ptr)
declare void @asc_save_nonresponders(ptr)
declare i32 @asc_any_responders(ptr)
declare void @asc_save_responders(ptr)
declare void @asc_complement_responders(ptr)
declare void @asc_prepare_or_rhs(ptr)
declare void @asc_union_responders(ptr)
declare void @asc_swap_responders(ptr)
declare void @asc_xor_responders(ptr)
declare void @asc_compare_scalar_i64(ptr, ptr, i64, i32)
declare void @asc_compare_i64(ptr, ptr, ptr, i32)
declare i64 @asc_count_responders(ptr)
declare i64 @asc_reduce_i64(ptr, ptr, i32, i64)
declare void @asc_restore_responders(ptr)
declare i32 @printf(ptr, ...)

@count_format = private unnamed_addr constant [6 x i8] c"%lld\0A\00"

define i32 @main() {{
entry:
  %ctx = call ptr @asc_init_empty(i64 1024)
  %no_context = icmp eq ptr %ctx, null
  br i1 %no_context, label %fail, label %allocate_field0

{allocation_instructions}

run:
{instructions}
  call void @asc_finalize(ptr %ctx)
  ret i32 0

cleanup_failed:
  call void @asc_finalize(ptr %ctx)
  br label %fail

fail:
  ret i32 1
}}
"""
