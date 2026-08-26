# ATL-N Build Report

Verified commands:

```sh
make clean
make CFLAGS='-std=c89 -pedantic -Wall -Wextra -Iinclude'
./atln --check examples/renpy_like.atln
./atln --check examples/no_indent_braces.atln
./atln --check examples/no_indent_loose.atln
./atln --check examples/transition_spin.atln
make check-core-policy
```

Policy enforced by Makefile:

```sh
! grep -R "malloc\|realloc\|free\|<stdio.h>\|double\|float" include/atln src
```

Core policy result: pass.

CLI and examples are host programs and may use the C I/O layer.
