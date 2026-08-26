# gmenu89

`gmenu89` es un **runtime agnóstico de menús para videojuegos, tools y UIs embebidas** escrito en C89. No dibuja, no lee input real, no tiene backend gráfico, no trae DSL/parser/lenguaje interno y no usa memoria dinámica. El host decide cómo renderizar, cómo mapear controles y qué hacer con cada acción.

Esta versión es `gmenu89 1.1.0-pro`.

## Restricciones cumplidas

```text
C89
sin malloc
sin free
sin realloc
sin heap
sin float
sin double
fixed point con GMENU_FX
sin renderer interno
sin backend de input
sin parser / scripting / DSL
arrays fijos configurables por macros
```

## Archivos

```text
gmenu89/
├─ src/
│  ├─ gmenu89.h
│  └─ gmenu89.c
├─ examples/
│  ├─ demo_console.c
│  └─ demo_pro.c
├─ tests/
│  └─ test_gmenu89.c
├─ Makefile
├─ CHANGELOG.md
├─ LICENSE
└─ README.md
```

## Compilar

```sh
make
make test
./demo_console
./demo_pro
```

O manualmente:

```sh
cc -std=c89 -Wall -Wextra -Wpedantic examples/demo_pro.c src/gmenu89.c -Isrc -o demo_pro
cc -std=c89 -Wall -Wextra -Wpedantic tests/test_gmenu89.c src/gmenu89.c -Isrc -o test_gmenu89
```

## Arquitectura

```text
input del host
    ↓
gmenu_handle / gmenu_input_action / gmenu_pointer_*
    ↓
estado interno + navegación + valores + cola de eventos
    ↓
gmenu_build_draw_list / gmenu_build_draw_cmds
    ↓
renderer del host
```

`gmenu89` no pinta nada. Solo produce estructuras como `GMENU_DrawItem` o `GMENU_DrawCmd` para que tu engine las convierta en texto, sprites, HUD, OpenGL, SDL, DirectX, terminal, UI 3D, etc.

## Features principales

### Menús

```text
vertical
horizontal
grid
manual
stack
tabs
radial fixed-point
scroll por página
wrap opcional
padding / gap / rectángulo base
submenús con stack
back / cancel
```

### Items

```text
label
separator
action
submenu
back
toggle
slider entero
slider fixed-point
choice
custom
```

### Navegación

```text
up / down / left / right
home / end
page up / page down
tab next / tab prev
navegación explícita por item
pointer hover / press / release / accept
```

### Sistemas pro añadidos

```text
draw commands ricos
styles por ID
stable IDs
focus groups
focused / active / hovered / pressed separados
state bits universales
event queue fija
debug snapshot
validación interna
begin_frame / end_frame
```

## Fixed point

`GMENU_FX` usa `GMENU_FX_SHIFT`, por defecto `8`, así que `1.0` equivale a `256`.

```c
GMENU_FX x;
x = gmenu_fx_from_int(10);
```

Puedes cambiar precisión antes de incluir el header:

```c
#define GMENU_FX_SHIFT 12
#include "gmenu89.h"
```

## Configuración de capacidad

Define estas macros antes de incluir `gmenu89.h` si necesitas otros límites:

```c
#define GMENU_MAX_MENUS       32
#define GMENU_MAX_ITEMS       256
#define GMENU_MAX_CHOICES     512
#define GMENU_MAX_EVENTS      64
#define GMENU_MAX_STACK       16
#define GMENU_MAX_STYLES      32
#define GMENU_MAX_GROUPS      16
#define GMENU_MAX_GROUP_LINKS 256
#define GMENU_TEXT_MAX        80
#define GMENU_HELP_MAX        160
#include "gmenu89.h"
```

## Ejemplo mínimo

```c
#include "gmenu89.h"

#define ACT_START 1
#define ACT_EXIT  2

int main(void)
{
    GMENU_Context ctx;
    GMENU_DrawCmd cmds[64];
    int main_menu;
    int options_menu;
    int volume;
    int count;

    volume = 50;
    gmenu_init(&ctx);

    main_menu = gmenu_create_menu(&ctx, "Main");
    options_menu = gmenu_create_menu(&ctx, "Options");

    gmenu_add_action(&ctx, main_menu, "Start", ACT_START);
    gmenu_add_submenu(&ctx, main_menu, "Options", options_menu);
    gmenu_add_action(&ctx, main_menu, "Exit", ACT_EXIT);

    gmenu_add_int_slider(&ctx, options_menu, "Volume", &volume, 0, 100, 5, volume);
    gmenu_add_back(&ctx, options_menu, "Back");

    gmenu_set_current(&ctx, main_menu);
    gmenu_down(&ctx);
    gmenu_accept(&ctx);

    count = gmenu_build_draw_cmds(&ctx, cmds, 64);
    (void)count;

    return 0;
}
```

## Stable IDs

Los IDs internos son índices de arrays. Para IDs estables tipo engine/tooling, usa `stable_id`:

```c
#define ID_OPTIONS 2001

int item;
item = gmenu_add_submenu(&ctx, main_menu, "Options", options_menu);
gmenu_set_item_stable_id(&ctx, item, ID_OPTIONS);

item = gmenu_find_item_by_stable_id(&ctx, main_menu, ID_OPTIONS);
```

También existen stable IDs para menús, estilos y grupos.

## Styles

Los estilos no dibujan nada ni contienen colores reales obligatorios. Guardan IDs simbólicos para que el renderer los interprete:

```c
int style;
GMENU_Box box;

style = gmenu_style_create(&ctx);
gmenu_style_set_colors(&ctx, style, 1, 2, 3, 4, 5);
gmenu_set_menu_style(&ctx, menu, style);
```

## Focus groups

Sirven para pantallas complejas con paneles, tabs o secciones:

```text
┌──────────────┬────────────────────────────┐
│ Video        │ Resolution                 │
│ Audio        │ Volume                     │
│ Controls     │ Rebind                     │
└──────────────┴────────────────────────────┘
```

Uso:

```c
int group;
group = gmenu_group_create(&ctx, options_menu);
gmenu_group_add_item(&ctx, group, volume_item);
gmenu_group_add_item(&ctx, group, back_item);
gmenu_group_focus(&ctx, group);
```

## Draw list vs draw commands

`gmenu_build_draw_list` entrega elementos de alto nivel:

```c
GMENU_DrawItem draw[128];
int n;
n = gmenu_build_draw_list(&ctx, draw, 128);
```

`gmenu_build_draw_cmds` entrega comandos más ricos:

```c
GMENU_DrawCmd cmds[256];
int n;
n = gmenu_build_draw_cmds(&ctx, cmds, 256);
```

Tipos de comando:

```text
GMENU_DRAW_CMD_PANEL
GMENU_DRAW_CMD_RECT
GMENU_DRAW_CMD_TEXT
GMENU_DRAW_CMD_VALUE_TEXT
GMENU_DRAW_CMD_ICON
GMENU_DRAW_CMD_SLIDER
GMENU_DRAW_CMD_CURSOR
GMENU_DRAW_CMD_SEPARATOR
GMENU_DRAW_CMD_CHECK
GMENU_DRAW_CMD_CLIP_BEGIN
GMENU_DRAW_CMD_CLIP_END
```

## Estados universales

Cada item puede exponer estados combinables:

```text
GMENU_STATE_SELECTED
GMENU_STATE_FOCUSED
GMENU_STATE_ACTIVE
GMENU_STATE_DISABLED
GMENU_STATE_HOVERED
GMENU_STATE_PRESSED
GMENU_STATE_CHECKED
GMENU_STATE_DIRTY
GMENU_STATE_HIDDEN
GMENU_STATE_READONLY
```

Uso:

```c
long state;
state = gmenu_item_state(&ctx, item);
if ((state & GMENU_STATE_HOVERED) != 0L) {
    /* renderer: estilo hover */
}
```

## Eventos

La cola de eventos es fija y no usa memoria dinámica:

```c
GMENU_Event ev;
while (gmenu_poll_event(&ctx, &ev) == GMENU_TRUE) {
    if (ev.type == GMENU_EVENT_ACTION) {
        /* ev.action_id */
    }
}
```

Eventos incluidos:

```text
ACTION
VALUE_CHANGED / CHANGE
MENU_ENTER
MENU_LEAVE
FOCUS_CHANGED / FOCUS
BACK
CANCEL
CUSTOM_ACCEPT
STACK_OVERFLOW
NAVIGATE
HOVER_CHANGED
ACTIVE_CHANGED
PRESS
RELEASE
GROUP_FOCUS
STYLE_CHANGED
FRAME_BEGIN
FRAME_END
VALIDATION_ERROR
```

## Pointer input

Todo con fixed point:

```c
gmenu_pointer_move(&ctx, gmenu_fx_from_int(20), gmenu_fx_from_int(40));
gmenu_pointer_press(&ctx, 0);
gmenu_pointer_release(&ctx, 0);
```

## Debug snapshot

```c
GMENU_DebugSnapshot snap;
gmenu_debug_snapshot(&ctx, &snap);
```

Incluye menú actual, item seleccionado, item focused/active/hover/pressed, grupo enfocado, conteos, frame index, eventos pendientes y etiquetas básicas.

## Validación

```c
GMENU_ValidationReport report;
if (gmenu_validate_report(&ctx, &report) != GMENU_OK) {
    /* report.message */
}
```

Revisa cadenas de items, choices, grupos, estilos, target menus y loops básicos.

## Qué NO hace

```text
no renderiza
no procesa teclado real
no abre ventanas
no carga assets
no parsea archivos
no trae lenguaje/DSL
no crea texto complejo Unicode/shaping
no anima con floats
```
