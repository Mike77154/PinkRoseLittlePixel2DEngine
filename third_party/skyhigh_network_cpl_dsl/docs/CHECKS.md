# Verification notes

Performed on the delivered tree:

```sh
make clean && make
./cplvm examples/shoulder.dsl input.aim input.aim.off cover.block_right
./cplvm --dump-tokens --dump-ast --dump-ir --dump-bc examples/robot_arm.dsl vision.target_seen task.pick
```

Observed result:

```txt
C89 pedantic build: pass
example runtime execution: pass
lexer/parser/AST/IR/bytecode dumps: pass
source scan for banned dynamic-allocation APIs: pass
source scan for binary FP scalar types: pass
```

The source tree stores numeric DSL values through `value/value.c` as decimal fixed-point integers with `CPL_FIXED_SCALE = 10000L`.
