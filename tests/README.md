# ASC v0.1 conformance programs

These programs were written from the [ASC v0.1 specification](../docs/ASC-Language-Specification-v0.1.md). Each source is a standalone compilation unit. Use `make -C runtime frontend-test` for syntax and semantic checks, and `make -C runtime conformance` to attempt native execution. The latter reports unsupported code generation as a failure. Use `make -C runtime test` for the supported CPU subset and direct runtime tests. Set `PYTHON=python3.14` if the default `python3` is older than 3.10.

| Directory | Expected outcome |
|---|---|
| `run/` | Compiles, exits successfully, and matches the sibling `.stdout` file. Use the sibling `.stdin` file when present and empty standard input otherwise. |
| `reject/` | Fails compilation with a diagnostic for the condition named by the file. Specific diagnostic wording is implementation-defined. |
| `fatal/` | Compiles, then reports a run-time diagnostic and exits with failure. The final `"UNREACHABLE"` line must never be printed. |

Run each program in a fresh working directory. `files_and_append` and `evaluation_order` each create a file in that directory. Normalize the implementation's line terminators to LF before comparing output. In `collective_streams` and `collective_eof`, compare the first two lines as an unordered pair and compare the remaining lines in order. No other test relies on a particular association visitation order. Apply the same expectations to each available backend.

## Coverage map

| Specification area | Programs |
|---|---|
| UTF-8, nested comments, case, longest-token matching, long lines and identifiers, base-prefixed and real literals, string escapes, all four constant forms | `lexical_literals` and lexical rejects |
| Storage modes, primitive types, index bindings, compile-time dimension expressions, scalar and parallel subscripts | `arrays_and_calls`, `allocation_and_release`, and array and dimension failures |
| Arithmetic, bitwise and logical operators, comparisons, grouping, sequencing, scalar and masked short-circuiting, integer wrapping and binary64 behavior | `scalar_operators`, `parallel_operators`, `real_arithmetic`, `evaluation_order`, and operator failures |
| Scalar and parallel branching, ordered scalar effects, masked assignments, scalar broadcast, scope restoration and existence tests | `masked_control`, `parallel_operators` |
| Inclusive scalar loops, scalar pre-test and post-test loops, responder snapshots and reevaluation, both parallel post-test conditions, stable `get` and consuming `next` | `scalar_loops`, `selection_and_iteration`, and traversal rejects |
| Associations, atomic row initialization, projected writes, allocation under an existing scope, release and exclusive membership | `allocation_and_release` and association rejects |
| Procedures, scalar-returning functions, value and `var` parameters, direct recursion, returns and call validation | `arrays_and_calls`, `parallel_parameters`, and routine rejects |
| Entry procedure, earlier helper calls, early exit, and entry declaration and call restrictions | `entry_procedure` and entry procedure rejects |
| Mathematical, character and conversion built-ins, scalar/parallel mode propagation, responder counts and value reductions | `builtins`, `value_reductions`, and the corresponding fatal tests |
| Standard input and output, stream inquiries, files, transactional scalar reads, collective transfers, failure handling and output formatting | `scalar_streams`, `eof_and_eoln`, `files_and_append`, `collective_streams`, `collective_eof` |

## Specification boundaries

- Section 8 gives `mindex`, `maxdex`, and `nthdex` signatures. Appendix C.5 limits row projection to indices bound by enclosing selection constructs (with allocation separately defined in §9.2), and no production binds a reduction result for projection. A portable source program cannot verify which row these functions select until that syntax is specified.
- Text output verifies `nan`. Checking the canonical NaN bit pattern requires observing the compiler or runtime representation because ASC has no `real` bit-reinterpretation operation.
- Reserved spellings without productions, such as `stack` and `ifany`, have no positive syntax tests. Allocation failure and host I/O errors that depend on resource exhaustion require fault injection or a documented implementation limit.
