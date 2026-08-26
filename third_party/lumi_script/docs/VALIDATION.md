# Validation

The package was checked with:

```txt
make clean
make
make test
```

Compiler flags used by the bundled Makefile:

```txt
-std=c89 -Wall -Wextra -Werror -pedantic -Iinclude
```

The textual source scan covered `include`, `src`, `examples`, `tests`, `docs`, `dsl_minimum`, `build`, `README.md`, and `Makefile` for disallowed allocator calls and binary real-number type names.
