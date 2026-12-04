# asc-lang
ASC Parallel Programming Language

## Dump an AST

Run the compiler front end with Python 3.10 or later. If your default
`python3` is older, use a versioned executable such as `python3.14`.

```sh
python3 compiler/ascc.py --dump-ast compiler/example.asc
```

An ASC v0.1 program starts execution in `procedure main()`, whose body
ends with `endprocedure;`. Use `--check` in place of `--dump-ast` to
check the source without printing the AST.

## Build and test the CPU runtime

```sh
make -C runtime
make -C runtime test
```

The build produces `runtime/build/libasc_cpu.a`. The test target runs the
C tests, links the hand-written LLVM demo against the archive, and compiles
and runs the ASC search, parallel `if`, row allocation, release, and multiple-field examples.
If needed, set `PYTHON=python3.14` on the test command.

To compile the ASC example directly, run:

```sh
python3 compiler/ascc.py --target=cpu \
  -o /tmp/asc-search.ll --exe /tmp/asc-search runtime/tests/cpu_search.asc
/tmp/asc-search
```

This prototype supports one or more integer fields in one association
with room for 1,024 rows. The association
starts empty. The runtime allocates rows as execution reaches each
`allocate` block, including inside literal-bound scalar `for` loops and
parallel `if` branches. Row initializers can use integer literals or the
current loop counter. Native lowering also covers masked integer arithmetic,
bitwise operators, integer comparisons and Boolean mask expressions, release,
`any`, `setscope`, and parallel `if` alternatives. Integer counts and value
reductions can be printed through `writeln(stdout, ...)` with an unused status
result.

The runtime API also provides indexed access, responder selection, and real
and string field primitives. The compiler's native subset does not yet expose
all of these operations. Run `make -C runtime frontend-test` for the full
source corpus's syntax and semantic checks. Run `make -C runtime conformance`
to see which source programs still require native lowering.
