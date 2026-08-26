# Auditoria no-heap

Estado: cumple a nivel de codigo fuente del proyecto.

Verificado contra archivos `.c` y `.h`:

- sin llamadas de asignacion dinamica del sistema;
- sin liberacion dinamica del sistema;
- sin APIs tipo `sbrk` / `mmap`;
- sin tipos de punto flotante de C;
- memoria por arreglos fijos, stack local y arena embebida `nkd_arena`.

Comando usado:

```sh
make audit
```

Resultado esperado:

```text
checking project source for heap allocation calls and floating-point types...
audit ok
```

Nota honesta: el CLI usa `stdio` C89 para leer archivos. El proyecto no llama asignadores dinamicos, pero la implementacion interna de la libc podria usar buffers propios. Para integracion estricta sin I/O de libc, usar el modulo `API`/`compiler` desde un buffer de memoria ya provisto.
