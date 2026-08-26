# Giffy Phys2D

**Giffy Phys2D** es un resolver de física/movimiento 2D para juegos o simulaciones simples:

- C89 estricto.
- Q16.16 de coma fija.
- El usuario entrega los arreglos; la librería no reserva memoria interna.
- Sin colisiones, sin broadphase, sin shapes.
- Enfoque: movimiento, fuerzas, gravedad, fricción abstracta, damping, vuelo, salto, springs y constraints de distancia.

## Estructura

```text
giffy_phys2d/
├── include/gp2d.h
├── src/gp2d.c
├── examples/
│   ├── platformer_no_collision.c
│   └── spring_chain.c
├── tests/test_gp2d.c
├── Makefile
└── README.md
```

## Compilar

```sh
make
make check
```

O directo:

```sh
cc -ansi -pedantic -Wall -Wextra -Iinclude src/gp2d.c examples/platformer_no_collision.c -o platformer
```

## Mini uso

```c
#include "gp2d.h"

#define BODY_CAP 32
#define SPRING_CAP 16
#define DIST_CAP 16

static gp2_body bodies[BODY_CAP];
static gp2_spring springs[SPRING_CAP];
static gp2_distance distances[DIST_CAP];

int main(void)
{
    gp2_world world;
    gp2_body_def def;
    gp2_body *player;
    int player_id;

    gp2_world_init(&world, bodies, BODY_CAP, springs, SPRING_CAP, distances, DIST_CAP);
    world.fixed_dt = gp2_qr(1, 60);
    world.gravity = gp2_v2((gp2_q)0, gp2_qi(980));
    world.substeps = 3;
    world.constraint_iterations = 4;

    def = gp2_body_def_make();
    def.position = gp2_v2(gp2_qi(0), gp2_qi(0));
    def.mass = gp2_qi(1);
    def.max_speed = gp2_qi(360);

    player_id = gp2_world_add_body(&world, &def);
    player = gp2_world_body(&world, player_id);

    gp2_move_input(player, gp2_v2(GP2_Q_ONE, (gp2_q)0),
                   gp2_qi(180), gp2_qi(900), world.fixed_dt);

    gp2_world_step_fixed(&world);
    return 0;
}
```

## Qué trae

| Área | API principal |
|---|---|
| Coma fija | `gp2_qi`, `gp2_qr`, `gp2_q_mul`, `gp2_q_div`, `gp2_q_sqrt` |
| Vectores | `gp2_v2_*`, longitud robusta, normalización, clamp por magnitud |
| Mundo | `gp2_world_init`, `gp2_world_step`, `gp2_world_step_fixed` |
| Cuerpos | dinámicos, cinemáticos, estáticos; masa, inercia, damping, fricción seca |
| Fuerzas | `gp2_body_add_force`, `gp2_body_add_acceleration`, `gp2_body_add_impulse` |
| Movimiento | `gp2_drive_velocity`, `gp2_move_input`, `gp2_flight_input`, `gp2_seek_position` |
| Salto | coyote time, jump buffer, corte por soltar botón, gravedad distinta al subir/bajar |
| Springs | body-body o body-ancla con rigidez, damping y límite de fuerza |
| Constraints | distancia estilo PBD, con iteraciones configurables |
| Render | interpolación de posición y ángulo con `alpha` Q16.16 |

## Pipeline del step

```text
world_step(dt)
├─ guardar estado previo para render interpolation
├─ dividir dt en N substeps
│  ├─ aplicar springs como impulsos
│  ├─ integrar fuerzas, gravedad, damping, fricción y velocidad
│  ├─ integrar posición y ángulo
│  ├─ resolver constraints de distancia por iteraciones
│  └─ recalcular velocidad desde la posición corregida
└─ limpiar acumuladores si GP2_AUTO_CLEAR está activo
```

## Coordenadas

Por defecto, **Y positivo va hacia abajo**:

```c
world.gravity = gp2_v2((gp2_q)0, gp2_qi(980));
```

Para juegos con Y positivo hacia arriba, usa gravedad negativa en Y.

## Notas importantes

- Q16.16 da muy buena precisión, pero el rango útil ronda `-32768..32767` unidades.
- Para mundos enormes, escala tus unidades o divide el mapa por zonas.
- No hay contacto con suelo: para platformers, tu motor debe decirle al jump controller cuándo `grounded` es verdadero.
- Las offsets de springs/constraints son offsets cartesianos simples; no rotan con el cuerpo.
- El solver prioriza determinismo y control de gameplay sobre realismo rígido completo.

## Comparativa de diseño

| Sistema | Qué hace mejor | Qué hace Giffy Phys2D distinto |
|---|---|---|
| Box2D | rigid bodies, colisiones, contactos, joints completos | no trae geometría ni contactos; sólo el resolver ligero de movimiento/control |
| Chipmunk/Pymunk | constraints y springs de alto nivel con motor completo | API mínima, C89, coma fija, storage del usuario |
| PBD/XPBD | estabilidad con constraints posicionales | incluye constraints de distancia sencillos y substeps |
| Loop fixed-step clásico | estabilidad temporal | `fixed_dt`, substeps e interpolación listos para juego |

## Estado

Incluye tests de:

- caída por gravedad,
- frenado por fricción seca,
- constraint de distancia,
- retorno por spring amortiguado.

