# VNglutoNeu — matriz de mapeo de dialectos

| Idea semántica | Ren'Py-ish | KAG-ish | VNDS-ish | VNS-ish | Canon |
|---|---|---|---|---|---|
| target nombrado | `label start:` | `*start` / tag jump-target | `label start` | `label start` | `LABEL` |
| salto | `jump route_a` | `jump route_a` | `jump route_a` | `jump route_a` | `JUMP` |
| subrutina | `call scene_x` | `call scene_x` | — | — | `CALL` |
| retorno | `return` | `return` | — | — | `RETURN` |
| fondo | `scene bg hall` | `bg storage` | `bgload hall` | `scene hall` | `BACKGROUND` / `SCENE` |
| sprite | `show monika happy` | `image monika` / layer tags | `setimg monika_happy` | `display monika_happy` | `SHOW` / `SPRITE` |
| transición | `with dissolve` | `trans fade` | — | — | `TRANSITION` |
| diálogo | `m "hola"` / `say` | text + tags | `text "m" "hola"` | `say "m" "hola"` | `SAY` |
| narración | narrator line | text line | text line | narrate line | `NARRATE` |
| menú | `menu:` | clickable links/buttons | `choice ...` | `option ...` | `MENU` / `OPTION` / `CHOICE` |
| clear text | `window hide` / clear effects | `cm` | — | — | `CLEAR_TEXT` |
| wait click | `pause` / interaction | `l` | — | — | `WAIT_INPUT` |
| page break | NVL/page change | `p` | — | — | `PAGEBREAK` |
| música | `play music x.ogg` | `bgm x.ogg` | `music x.ogg` | — | `BGM` |
| sfx | `play sound x.wav` | `se x.wav` | `sound x.wav` | — | `SFX` |
| voz | `voice x.ogg` | voice tags | — | — | `VOICE` |
| variable | `$ seen = 1` / `default seen=0` | exp tags / set tags | `setvar` family | local/global/persistent | `SET*` |
