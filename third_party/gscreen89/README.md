# gscreen89

`gscreen89` es una libreria C89 para crear screens tipo novela visual usando solo llamadas C.
La idea es tomar el espiritu de las pantallas de Ren'Py, pero sin parser, sin sintaxis nueva y sin depender de Python.

## Que trae

- Screens visibles, ocultables, apilables por layer y con modo modal.
- Widgets en arbol: panel, window, label, button, image, image button, bar, vbox, hbox, grid y viewport.
- Eventos por IDs enteros: show, hide, click, hover, focus, change, submit y cancel.
- Renderer abstracto: tu engine decide como dibujar rectangulos, texto, imagenes y clips.
- Input generico para mouse y teclado.
- Layout simple: vbox, hbox y grid.
- Punto fijo 16.16 para utilidades numericas.
- Storage fijo dentro de `GS89_Context`.

## Estructura

```txt
gscreen89/
|-- include/gscreen89.h
|-- src/gscreen89.c
|-- examples/demo_console.c
|-- tests/test_api.c
|-- Makefile
`-- README.md
```

## Compilar

```sh
make
```

Compilacion manual:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Iinclude -c src/gscreen89.c -o gscreen89.o
ar rcs libgscreen89.a gscreen89.o
cc -std=c89 -pedantic -Wall -Wextra -Iinclude examples/demo_console.c libgscreen89.a -o demo_console
```

## Uso minimo

```c
#include "gscreen89.h"

enum {
    ACT_START = 100,
    ACT_QUIT = 101
};

int main(void)
{
    GS89_Context ui;
    int screen;
    int root;
    int box;

    gs89_init(&ui, 320, 240);

    screen = gs89_screen_create(&ui, "main_menu", 0, 0);
    root = gs89_screen_root(&ui, screen);

    box = gs89_vbox(&ui, root, 80, 50, 160, 120, 4, 6);
    gs89_label(&ui, box, 0, 0, 0, 20, "MAIN MENU");
    gs89_button(&ui, box, 0, 0, 0, 24, "Start", ACT_START);
    gs89_button(&ui, box, 0, 0, 0, 24, "Quit", ACT_QUIT);

    gs89_screen_show(&ui, screen);
    return 0;
}
```

## Loop de juego

```c
GS89_Input in;
GS89_Event ev;

/* llenar `in` con datos del engine */
gs89_update(&ui, &in);
gs89_render(&ui, &renderer);

while (gs89_poll_event(&ui, &ev) != 0) {
    if (ev.action_id == ACT_START) {
        /* iniciar partida */
    }
}
```

## Renderer

La libreria no dibuja directo. Debes pasar callbacks:

```c
GS89_Renderer renderer;
renderer.user = my_engine;
renderer.draw_rect = my_draw_rect;
renderer.draw_frame = my_draw_frame;
renderer.draw_text = my_draw_text;
renderer.draw_image = my_draw_image;
renderer.clip_begin = my_clip_begin;
renderer.clip_end = my_clip_end;
```

## Ajustes de capacidad

Puedes cambiar los limites antes de incluir el header:

```c
#define GS89_MAX_SCREENS 32
#define GS89_MAX_WIDGETS 512
#define GS89_MAX_TEXTS 512
#include "gscreen89.h"
```

## Filosofia

`gscreen89` no interpreta scripts. Solo construye y maneja UI desde C.
Encima de esto puedes montar despues un DSL como `lumi`, `rpyl` o cualquier sistema propio que emita llamadas a esta API.
