# VM built-ins

Native VM primitives are implemented in `include/luvscript/luv_builtins.h` and `src/luv_builtins.c`.
They are installed through `luv_stdlib_install` and registered in the runtime registry.

Initial primitives:

```text
abs
min
max
clamp
len
truthy
type
fixed
int
trace
print
```
