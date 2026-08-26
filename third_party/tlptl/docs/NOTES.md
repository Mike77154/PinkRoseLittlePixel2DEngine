# TLPTL v1.0 preview — notas de robustecimiento

## Mejoras principales

- **Includes** por preprocesado:
  - `include "lib/policies.tlptl"`
  - resolución relativa
  - detección de ciclos
  - límite de profundidad

- **Comparaciones infijas**:
  - `== != < <= > >=`
  - `contains`
  - `starts_with`
  - `ends_with`
  - `is`
  - `is not`

- **Secciones incondicionales explícitas**:
  - `always:`
  - `default:`
  - `otherwise:`

- **VM más fuerte**:
  - `@emit evento`
  - `@emit objeto evento`
  - `@halt`
  - recursión de eventos con límite
  - `--trace`

- **Runtime vars**:
  - `--var name=value`
  - `@set_var "status" approved`
  - `@clear_var "status"`
  - `(var "status")`
  - `exists("x")`
  - `missing("x")`

- **CLI más útil**:
  - `bindings`
  - `pre`
  - `validate`
  - `run`
  - `runbc`

- **Post-compilation relink**:
  - compile a `.gkbc`
  - luego bind por punteros al runtime host

## Nota semántica importante

`@accept` / `@deny` modifican estado, pero **no** cortan la ejecución por sí mismos.  
Si una rama debe terminar de forma terminal, usa también:

```tlptl
@halt
```

## En qué estado queda

Esto ya está muy cerca de un **1.0 útil** para:

- puertas y transiciones de videojuego
- approval gates
- deploy workflows
- control de acceso hosteado
- automatizaciones declarativas compactas
