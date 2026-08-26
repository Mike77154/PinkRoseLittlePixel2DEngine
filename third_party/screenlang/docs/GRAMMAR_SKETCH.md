# Grammar sketch

ScreenLang v0.3 has two block syntaxes that normalize into the same AST.

## Indented mode

```text
file        := line*
line        := indent statement [':'] newline
statement   := screen_decl | style_decl | control | displayable | prop_line | raw
screen_decl := 'screen' name ['(' params ')'] screen_prop*
style_decl  := 'style' name style_prop*
control     := if | elif | else | showif | for | on | use | transclude | default | has | python
displayable := name positional* property*
prop_line   := property value property value ...
```

Indentation decides parentage, matching the Ren'Py-like authoring style:

```renpy
screen hud:
    frame:
        text "HP"
```

## Declarative mode

```text
file        := decl_line*
decl_line   := statement [':'] newline | 'end' [positive_int] newline | continuation newline
':'         := open one block
'end'       := close one block
'end N'     := close N open blocks
continuation:= a non-name-starting line appended to previous statement tail
```

Example:

```renpy
screen hud:
frame:
text "HP"
end 2
```

`end N` is validated. Closing too many blocks is an error, and EOF with open blocks is an error.

## Expressions

Expressions are preserved as source text. The library does not embed Python or evaluate arithmetic. Runtime hosts can provide `SlDslEvalCallbacks` for booleans, loop counts, and defaults.
