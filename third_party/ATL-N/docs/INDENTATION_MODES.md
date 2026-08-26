# ATL-N Indentation Modes

ATL-N now supports three layout styles.

## 1. Ren'Py-style indentation

```renpy
transform pulse:
    alpha 0.0
    linear 0.25 alpha 1.0
    repeat
```

This remains supported for readability and Ren'Py familiarity.

## 2. Brace/semicolon style

```renpy
transform pulse: { alpha 0.0; linear 0.25 alpha 1.0; repeat }
```

This is the safest no-indent style because block boundaries are explicit.

## 3. Loose newline style

```renpy
transform pulse:
alpha 0.0
linear 0.25 alpha 1.0
repeat

transform next:
xalign 0.0
```

This is accepted for top-level transform bodies. For nested blocks, braces are recommended because they remove ambiguity.

## Parser rule

Indentation is no longer a hard grammar requirement. It is treated as an optional organization aid. Braces and semicolons can define structure when indentation is absent.
