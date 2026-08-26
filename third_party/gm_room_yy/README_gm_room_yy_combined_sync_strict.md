# gm_room_yy_combined_sync_strict

Siguiente salto del combinador para `room.yy` de GameMaker en **C89**, **sin `malloc`**, con sincronización de:

- `instances[]` visuales
- `instanceCreationOrder` / `instanceCreationOrderIDs`
- checks reales sobre archivos `.gml` de **room creation code** e **instance creation code**
- auditoría de metadata de **pre-creation**
- auditoría de proyecto completo leyendo un `.yyp`

## Qué añade sobre el combinador anterior

- `patch-strict`
- `sync-strict`
- `audit-strict`
- `project-audit`
- `project-audit-strict`

### Checks nuevos

- valida `creationCodeFile` de room contra el filesystem real
- valida `creationCodeFile` de instance contra el filesystem real
- si una instance usa `hasCreationCode`, busca `InstanceCreationCode_<inst_name>.gml` en la carpeta del room
- detecta `.gml` con bytes NUL (accidente binario obvio)
- avisa cuando hay metadata de `properties[]` / `propertyOverrides[]` que implica estado de pre-creation
- avisa cuando hubo reparaciones de creation order colgante
- avisa si escribes el room en otra carpeta y hay rutas relativas de creation code
- en salida moderna, corrige el `path` de `instanceCreationOrder` para que apunte al archivo de salida real

## Dependencias incluidas en el bundle

- `gm_room_yy_combined_sync_strict.c`
- `gm_room_yy_combined_sync.c`
- `gm_room_yy_order_patcher.c`
- `gm_room_yy_order_patcher.h`

## Compilar

```bash
gcc -std=c89 -pedantic -Wall -Wextra \
  gm_room_yy_combined_sync_strict.c \
  gm_room_yy_order_patcher.c \
  -o gm_room_yy_combined_sync_strict
```

## Uso

### Compatibilidad con lo anterior

```bash
./gm_room_yy_combined_sync_strict patch input.yy patch.gmp output.yy report.txt
./gm_room_yy_combined_sync_strict sync input.yy output.yy report.txt
./gm_room_yy_combined_sync_strict audit room.yy report.txt
```

### Nuevos comandos strict

```bash
./gm_room_yy_combined_sync_strict patch-strict input.yy patch.gmp output.yy report.txt
./gm_room_yy_combined_sync_strict sync-strict input.yy output.yy report.txt
./gm_room_yy_combined_sync_strict audit-strict room.yy report.txt
```

### Auditoría de proyecto completo

```bash
./gm_room_yy_combined_sync_strict project-audit project.yyp project_report.txt
./gm_room_yy_combined_sync_strict project-audit-strict project.yyp project_report.txt
```

## Semántica de strict

- si encuentra referencias `.gml` faltantes, ilegibles o con NUL bytes, devuelve error
- si `project-audit-strict` ve cualquier room roto, devuelve error global
- `patch-strict` y `sync-strict` eliminan el `output.yy` si la validación estricta falla después del sync

## Sample incluido

```text
sample_project_strict/
├── sample_project_strict.yyp
├── sample_patch_good.gmp
└── rooms/
    ├── rm_good/
    │   ├── rm_good.yy
    │   ├── RoomCreationCode.gml
    │   └── InstanceCreationCode_inst_controller.gml
    └── rm_bad/
        ├── rm_bad.yy
        └── InstanceCreationCode_inst_binary_ref.gml   # a propósito binario / roto
```

## Archivos de ejemplo ya generados

- `sample_project_strict/good_audit.txt`
- `sample_project_strict/bad_audit.txt`
- `sample_project_strict/project_audit.txt`
- `sample_project_strict/project_audit_strict.txt`
- `sample_project_strict/patch_good_report.txt`

## Notas honestas

- Sigue habiendo `tmpnam()` heredado del combinador anterior porque el patch visual base ya venía así.
- El check de “archivo GML binario” es deliberadamente simple: busca bytes NUL en un bloque inicial.
- La detección de rooms desde `.yyp` se hace buscando strings `rooms/.../*.yy` dentro del JSON-like del proyecto.
