# VNglutoNeu — DSL y sintaxis

VNglutoNeu acepta **tres sabores de frontend** que transpilan al mismo IR.

## 1. Bloques estilo guion limpio

```txt
script "hospital"
lang "es-MX"

label start:
scene "hall_night" with "fade"
say "Monika" "Otra noche en el hospital."
menu:
option "Seguir" -> ronda
option "Ir al archivo" -> archivo
endmenu
```

## 2. Tags estilo KAG

```txt
[script "kag-style"]
[label start]
[background "classroom_night"]
[say "Monika" "Línea tag-style."]
[wait_input]
[end]
```

## 3. Línea compacta con aliases históricos

```txt
bind statement "bgload" => BACKGROUND
bind statement "setimg" => SPRITE
bind statement "goto" => JUMP

label start:
bgload "hall_night"
setimg "monika_smile" at left
goto next
```

## Sintaxis de binding

```txt
bind statement "bgload" => BACKGROUND
bind statement "cm" => CLEAR_TEXT
bind statement "chapter" => LABEL
bind native "echo" => print
```

> En el esqueleto C89 del bundle, `bind native` baja el alias al opcode `NATIVE`.
> La asociación nombre→puntero real se hace por API desde C.

## EBNF de trabajo

```ebnf
program         = { line } ;
line            = ws? ( tag_stmt | bare_label | stmt ) ws? newline ;
tag_stmt         = "[" ident { token } "]" ;
bare_label       = ident ":" ;
stmt             = ident { token } ;
token            = ident | string | number | punct ;

bind_stmt        = "bind" ( "statement" | "stmt" | "opcode" ) string "=>" ident
                 | "bind" "native" string "=>" ident
                 | "bind" ident "=>" ident ;

canonical_stmt   = one of the 144 canonical opcodes ;
```

## Regla de oro

- El **script** puede renombrar.
- El **parser** normaliza.
- El **runtime** jamás conoce aliases.
- El **VM** solo ejecuta opcodes canónicos.
