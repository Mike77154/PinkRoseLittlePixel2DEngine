# ScreenLang RenPy Subset v0.4

This profile is a portable Ren'Py-inspired screen-language subset for C89 engines. It is meant for UI import, validation, bytecode/cooker experiments, and engine callback execution. It is not a Python interpreter and is not a full Ren'Py runtime.

## Enabling the profile

CLI:

```sh
./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_4.screen
```

C API:

```c
SlDslParseOptions options;
sldsl_parse_options_renpy_subset(&options);
```

The profile sets:

```text
strict_unknown_statement = 1
strict_unknown_property  = 1
strict_repeated_property = 1
strict_children_mode     = 1
allow_raw_lines          = 0
parse_mode               = SLDSL_PARSE_AUTO
strict_no_python         = 1
strict_portable_actions  = 1
strict_simple_conditions = 1
```

## What it imports

### Screens and hierarchy

```renpy
screen hud(player_hp, max_hp) tag hud zorder 100:
    frame xpos 16 ypos 16:
        vbox spacing 6:
            text "HP"
            bar value player_hp range max_hp
```

Parsed as a screen node, nested displayable nodes, and property/action clauses. The engine receives these through `sldsl_execute_ui` callbacks.

### Common displayables

The registry includes the requested v0.4 subset:

```text
text, frame, window, vbox, hbox, fixed, button, textbutton, imagebutton, add, bar
```

It also keeps/extends practical Ren'Py-like helpers:

```text
null, label, viewport, grid, side, imagemap, hotspot, hotbar, timer, key,
mousearea, dismiss, nearrect, input, vbar, drag, draggroup, transform, areapicker
```

### Properties

The profile validates common properties used by Ren'Py-like screens:

```text
position: xpos, ypos, xalign, yalign, xsize, ysize, pos, align, anchor, area,
          xanchor, yanchor, xoffset, yoffset, xcenter, ycenter,
          xminimum, yminimum, xmaximum, ymaximum, width, height,
          xfill, yfill, xfit, yfit

text:     color, size, font, bold, italic, underline, strikethrough,
          text_align, line_spacing, outlines, slow_cps, kerning, layout,
          substitute, min_width

layout:   spacing, first_spacing, box_wrap, box_wrap_spacing, box_reverse,
          box_layout

window:   background, foreground, padding, xpadding, ypadding,
          left_padding, right_padding, top_padding, bottom_padding,
          margin, xmargin, ymargin, left_margin, right_margin,
          top_margin, bottom_margin

button:   action, hovered, unhovered, selected, alternate, clicked, keysym,
          alternate_keysym, activate_sound, hover_sound

bar:      value, range, adjustment, changed, step, bar_invert, left_bar,
          right_bar, thumb, hovered, unhovered, released
```

Common state-prefixed properties are accepted when their base property exists:

```text
idle_, hover_, insensitive_, selected_, selected_idle_, selected_hover_,
selected_insensitive_, activate_, replaced_, show_, hide_
```

For example, `hover_size` is accepted on `text` because `size` is a known text property.

## Portable symbolic actions

The subset treats actions as symbolic expressions. It does not execute them. The engine receives the string and decides how to map it.

Accepted action names:

```text
Start, Return, Jump, Call, Show, Hide, ShowMenu, ShowTransient,
ToggleScreen, MainMenu, Quit, NullAction,
SetScreenVariable, SetScreenVar, SetVariable,
ToggleScreenVariable, ToggleVariable,
IncrementScreenVariable, IncrementVariable
```

Accepted argument shapes:

```text
Return()
Return(page)
Jump("start")
Show("hud")
ShowMenu("save")
SetScreenVariable("page", "status")
Show("hud", _layer="screens")
```

Rejected:

```renpy
textbutton "Buy" action Function(buy_item)
textbutton "Bad" action Return(player.inventory[item].name)
textbutton "Bad" action Return(i + 1)
```

## Simple conditions

Accepted:

```renpy
if flag:
if not flag:
if hp == 0:
if hp != 0:
if hp < 20:
if hp <= 20:
if hp > 20:
if hp >= 20:
```

Rejected:

```renpy
if renpy.is_skipping():
if inventory[item].durability > 10:
if hp + shield > 20:
if player.hp > 20:
```

## Python rejection

These forms are rejected in `--renpy-subset` mode:

```renpy
$ renpy.notify("hi")
python:
    renpy.notify("hi")
```

Reason: this profile is designed for C89 engines and toolchains that do not embed Python.

## Notes for engine integration

`screenlang` does not render and does not perform action side effects by itself. Use `SlDslUiCallbacks` and `SlDslEvalCallbacks`:

```text
sldsl_parse_source -> AST
sldsl_bytecode_compile_ast -> semantic instruction stream
sldsl_execute_ui -> screen/displayable/property/action callbacks
```

The engine should map actions such as `ShowMenu("inventory")`, `Return(page)`, or `SetScreenVariable("page", "status")` to native UI/game commands.
