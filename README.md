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
