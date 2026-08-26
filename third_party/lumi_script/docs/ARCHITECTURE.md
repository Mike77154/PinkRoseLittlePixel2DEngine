# Arquitectura Lumi Script

```txt
+----------+      +--------+      +-------+      +--------+
| source   | ---> | stream | ---> | lexer | ---> | token  |
+----------+      +--------+      +-------+      +--------+
                                      |              |
                                      v              v
                                  +--------+      +------+
                                  | parser | ---> | span |
                                  +--------+      +------+
                                      |
                                      v
                                    +-----+
                                    | AST |
                                    +-----+
                                      |
                                      v
                              +---------------+
                              | semantics     |
                              | symtab/types  |
                              +---------------+
                                      |
                                      v
                                    +----+
                                    | IR |
                                    +----+
                                      |
                                      v
                              +----------------+
                              | opcodes        |
                              | bytecode       |
                              +----------------+
                                      |
                                      v
                                    +----+
                                    | VM |
                                    +----+
                                      |
                                      v
                         +----------------------------+
                         | runtime/store/registry     |
                         | built-ins/stdlib/host API  |
                         +----------------------------+
```

La VM ejecuta instrucciones estructuradas, resuelve saltos a bloques por `symtab`, ejecuta comandos por `registry`, permite firmas simples por `polysym` y guarda estado de runtime en `store`.
