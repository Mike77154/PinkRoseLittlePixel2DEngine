# VNglutoNeu — Catálogo canónico de statements

Este bundle define **144 statements canónicos** y **374 nombres bindeables** (canónicos + aliases deduplicados).

La idea no es copiar un engine al pie de la letra, sino **colapsar dialectos históricos y variantes de autor a un IR común**, para después dejarlos libres otra vez vía `bind statement`.

## Compilation & Meta

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `SCRIPT` | Script unit declaration | `script`, `story`, `game` | Ren'Py, KAG, VNDS, VNS, Design |
| `VERSION` | Version marker | `version`, `ver` | Design |
| `TITLE` | Game or route title | `title`, `caption` | Ren'Py, Design |
| `AUTHOR` | Author metadata | `author`, `creator` | Design |
| `LANG` | Locale tag | `lang`, `locale`, `language` | Ren'Py, Design |
| `NAMESPACE` | Namespace scope | `namespace`, `ns` | Design |
| `REQUIRE` | Feature requirement gate | `require`, `needs` | Design |
| `PRAGMA` | Compiler/runtime hint | `pragma`, `hint` | Design |
| `SECTION` | Named subdivision | `section`, `chapter`, `route` | Ren'Py, Design |
| `INCLUDE` | Inline another script | `include`, `usefile`, `loadscript` | KAG, Design |
| `IMPORT` | Import definitions | `import`, `using` | Ren'Py, Design |
| `PROFILE` | Activate dialect/profile | `profile`, `dialect` | Design |
| `DEFINE` | Define symbol | `define`, `def` | Ren'Py, Design |
| `DEFAULT` | Default-once initialization | `default`, `initvar` | Ren'Py, Design |
| `CONST` | Compile-time constant | `const`, `constant` | Design |
| `CHARDEF` | Character definition | `character`, `char`, `chardef` | Ren'Py, Design |
| `IMAGEDEF` | Image definition | `image`, `imgdef` | Ren'Py, KAG, Design |
| `STYLEDEF` | Style definition | `style`, `styledef` | Ren'Py, Design |

## Flow Control

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `LABEL` | Named jump target | `label`, `mark`, `node`, `anchor` | Ren'Py, KAG, VNDS, VNS |
| `ENTRY` | Explicit entrypoint | `entry`, `start`, `entrypoint` | Design |
| `JUMP` | Unconditional jump | `jump`, `goto`, `jmp` | Ren'Py, KAG, VNDS, VNS |
| `CALL` | Subroutine call | `call`, `gosub`, `visit` | Ren'Py, KAG |
| `RETURN` | Return from call | `return`, `ret`, `back` | Ren'Py, KAG |
| `END` | Normal script termination | `end`, `finish`, `stop` | Ren'Py, VNDS, VNS |
| `EXIT` | Immediate process/route exit | `exit`, `quit` | Design |
| `NOOP` | No operation | `noop`, `pass` | Design |
| `IF` | Conditional branch start | `if`, `when`, `cond` | Ren'Py, KAG, VNDS |
| `ELIF` | Else-if arm | `elif`, `elseif` | Ren'Py |
| `ELSE` | Fallback branch | `else`, `otherwise` | Ren'Py, KAG, VNDS |
| `ENDIF` | Conditional block end | `endif`, `fi`, `endwhen` | KAG, VNDS, Design |
| `SWITCH` | Multi-branch dispatch | `switch`, `match` | Design |
| `CASE` | Case arm | `case`, `whenis` | Design |
| `DEFAULTCASE` | Default switch arm | `defaultcase`, `elsecase` | Design |
| `ENDSWITCH` | Switch end | `endswitch`, `endmatch` | Design |
| `WHILE` | Loop while true | `while`, `loopif` | Ren'Py, Design |
| `ENDWHILE` | End while block | `endwhile`, `ewhile` | Design |
| `LOOP` | Infinite/iterative loop | `loop`, `repeat` | Design |
| `ENDLOOP` | End loop block | `endloop`, `endrepeat` | Design |
| `BREAK` | Break current loop | `break`, `leave` | Ren'Py, Design |
| `CONTINUE` | Continue current loop | `continue`, `next` | Ren'Py, Design |

## Choice & Input

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `MENU` | Choice menu block | `menu`, `select` | Ren'Py, KAG, VNDS, VNS |
| `ENDMENU` | Menu block end | `endmenu`, `endchoice`, `endselect` | Design |
| `OPTION` | Single branch option | `option`, `item`, `branch` | VNS, Design |
| `CHOICE` | Flat one-line choice statement | `choiceblock`, `choices` | VNDS, Design |
| `INPUT` | Text or value input | `input`, `ask`, `promptinput` | Ren'Py, Design |
| `PROMPT` | Prompt label/text | `prompt`, `question` | Design |
| `TIMEDCHOICE` | Choice with timer | `timedchoice`, `timerchoice` | Design |
| `ENABLE_OPTION` | Enable a conditional option | `enable_option`, `option_on` | Design |
| `DISABLE_OPTION` | Disable a conditional option | `disable_option`, `option_off` | Design |
| `DEFAULT_OPTION` | Default focused option | `default_option`, `defaultchoice` | Design |

## Dialogue & Text

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `MODE` | ADV/NVL/text mode | `mode`, `textmode`, `layout` | Ren'Py, KAG, Design |
| `SAY` | Speaker + text line | `say`, `line`, `speak`, `dialog`, `text` | Ren'Py, KAG, VNDS, VNS |
| `NARRATE` | Nameless narration | `narrate`, `narration`, `narr`, `nvl` | Ren'Py, VNS, Design |
| `THOUGHT` | Internal monologue line | `thought`, `think`, `inner` | Design |
| `CENTERED` | Centered narration | `centered`, `centertext` | Ren'Py |
| `APPEND` | Append/extend previous line | `append`, `extend`, `cont` | Ren'Py, Design |
| `NEWLINE` | Hard line break | `newline`, `br`, `r` | KAG, Design |
| `PAGEBREAK` | Wait + page break | `pagebreak`, `page`, `p` | KAG, Design |
| `WAIT_INPUT` | Wait for player advance | `wait_input`, `waitclick`, `l`, `wait` | KAG, Ren'Py, Design |
| `CLEAR_TEXT` | Clear message area | `clear_text`, `clear`, `cm` | KAG, Design |
| `NAMEBOX` | Speaker box control | `namebox`, `speakerbox` | Ren'Py, Design |
| `WINDOW` | Textbox/window config | `window`, `textbox` | Ren'Py, KAG, Design |
| `WINDOW_SHOW` | Show text window | `window_show`, `windowon` | Ren'Py, KAG, Design |
| `WINDOW_HIDE` | Hide text window | `window_hide`, `windowoff` | Ren'Py, KAG, Design |
| `TEXT_SPEED` | Text speed control | `text_speed`, `speed` | Ren'Py, KAG, Design |
| `FONT` | Font face/size control | `font`, `fontstyle`, `typeface` | KAG, Design |
| `COLOR` | Text color/tone | `color`, `colour`, `fontcolor` | KAG, Design |
| `RUBY` | Ruby/furigana annotation | `ruby`, `furigana` | KAG, Design |
| `EMPHASIS` | Text emphasis effect | `emphasis`, `bold`, `italic` | Ren'Py, Design |

## Visual Staging

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `SCENE` | Replace or reset stage | `scene`, `stage`, `resetstage` | Ren'Py, VNS, Design |
| `SHOW` | Show displayable | `show`, `display`, `put` | Ren'Py, KAG, VNS |
| `HIDE` | Hide displayable | `hide`, `erase`, `remove` | Ren'Py, KAG, VNS |
| `BACKGROUND` | Background display | `background`, `bg`, `bgload`, `backdrop` | Ren'Py, VNDS, VNS, KAG |
| `FOREGROUND` | Foreground display | `foreground`, `fg` | KAG, Design |
| `SPRITE` | Character sprite display | `sprite`, `stand`, `actor`, `setimg` | VNDS, KAG, Design |
| `PORTRAIT` | Face/bust portrait display | `portrait`, `face`, `bust` | KAG, Design |
| `CG` | CG/event illustration | `cg`, `eventcg`, `illustration` | Ren'Py, Design |
| `VIDEO` | Movie/video playback | `video`, `movie`, `playmovie` | Ren'Py, KAG, Design |
| `MASK` | Mask/clip operation | `mask`, `clip` | KAG, Design |
| `SHADE` | Tint/tone/shade | `shade`, `tint`, `tone` | KAG, Design |
| `CLEAR_LAYER` | Clear render layer | `clear_layer`, `clearimage`, `cl` | KAG, Design |
| `LAYER` | Target render layer | `layer`, `lay`, `layopt` | KAG, Design |
| `ZORDER` | Depth ordering | `zorder`, `depth`, `order` | Ren'Py, Design |
| `AT` | Named placement/transform slot | `at`, `place` | Ren'Py, Design |
| `POS` | Explicit position | `pos`, `position`, `loc` | Ren'Py, KAG, Design |
| `MOVE` | Movement operation | `move`, `motion` | Ren'Py, KAG, Design |
| `TWEEN` | Interpolated transform | `tween`, `animate`, `anim`, `transmove` | Ren'Py, Design |
| `TRANSITION` | Visual transition/effect | `transition`, `with`, `trans`, `effect` | Ren'Py, KAG, Design |
| `CAMERA` | Camera preset or command | `camera`, `cam` | Design |
| `PAN` | Pan/scroll operation | `pan`, `scroll` | KAG, Design |
| `ZOOM` | Scale/zoom operation | `zoom`, `scale` | Ren'Py, Design |
| `ROTATE` | Rotation operation | `rotate`, `turn` | Ren'Py, Design |
| `SHAKE` | Shake/quakescreen operation | `shake`, `quake` | Ren'Py, KAG, Design |

## Audio & Voice

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `BGM` | Play music loop | `bgm`, `music`, `playbgm` | Ren'Py, KAG, VNDS |
| `BGM_QUEUE` | Queue upcoming music | `bgm_queue`, `queuebgm`, `music_queue` | Ren'Py, Design |
| `BGM_STOP` | Stop current music | `bgm_stop`, `stopbgm`, `stopmusic` | Ren'Py, KAG, VNDS |
| `BGM_FADE` | Fade music | `bgm_fade`, `fadebgm`, `musicfade` | Ren'Py, KAG, Design |
| `SFX` | Play sound effect | `sfx`, `sound`, `se`, `playsound` | Ren'Py, KAG, VNDS |
| `SFX_STOP` | Stop sound effect | `sfx_stop`, `stopsound`, `stopse` | Ren'Py, KAG |
| `VOICE` | Play voice clip | `voice`, `playvoice`, `vo` | Ren'Py, KAG, Design |
| `VOICE_STOP` | Stop voice clip | `voice_stop`, `stopvoice` | Ren'Py, Design |
| `AMBIENT` | Play ambience/looping environment | `ambient`, `ambience`, `loopse` | KAG, Design |
| `AMBIENT_STOP` | Stop ambience | `ambient_stop`, `stopambient` | Design |
| `VOLUME` | Set volume/gain | `volume`, `vol`, `gain` | Ren'Py, KAG, Design |
| `PAN_AUDIO` | Set stereo pan | `pan_audio`, `audiopan` | Design |
| `DUCK_AUDIO` | Ducking/sidechain hint | `duck_audio`, `duck` | Design |
| `AUDIO_BUS` | Select/mutate audio bus | `audio_bus`, `channel`, `bus` | Ren'Py, Design |

## State & Variables

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `SET` | Assign value/expression | `set`, `let`, `assign`, `var` | Ren'Py, KAG, VNDS, VNS |
| `SET_LOCAL` | Set local variable | `set_local`, `local`, `letlocal` | VNS, Design |
| `SET_GLOBAL` | Set global variable | `set_global`, `global`, `letglobal` | VNS, Design |
| `SET_PERSIST` | Set persistent variable | `set_persist`, `persistent`, `letpersist` | Ren'Py, VNS, Design |
| `FLAG` | Enable boolean flag | `flag`, `setflag`, `on` | VNDS, Design |
| `UNFLAG` | Disable boolean flag | `unflag`, `clearflag`, `off` | Design |
| `TOGGLE` | Invert boolean | `toggle`, `flip` | Design |
| `INC` | Increment numeric value | `inc`, `add1`, `plusplus` | Design |
| `DEC` | Decrement numeric value | `dec`, `sub1`, `minusminus` | Design |
| `RANDOM` | Randomize value/range | `random`, `rand` | Ren'Py, Design |
| `SEED` | Random seed control | `seed`, `randseed` | Design |
| `ARRAYSET` | Set indexed array element | `arrayset`, `setindex`, `aset` | Design |
| `MAPSET` | Set keyed map element | `mapset`, `setkey`, `mset` | Design |

## System, Save & UI

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `SAVEPOINT` | Named save point | `savepoint`, `save` | Ren'Py, Design |
| `CHECKPOINT` | Checkpoint marker | `checkpoint`, `checkpointsave` | Design |
| `LOADPOINT` | Load named point | `loadpoint`, `load` | Design |
| `AUTOSAVE` | Automatic save hint | `autosave`, `autoslot` | Design |
| `ROLLBACK_MARK` | Rollback boundary | `rollback_mark`, `rollbackpoint` | Ren'Py, Design |
| `HISTORY` | Backlog/history operation | `history`, `backlog`, `logtext` | Ren'Py, KAG, Design |
| `SKIPMODE` | Skip mode control | `skipmode`, `skip` | Ren'Py, Design |
| `AUTO_MODE` | Auto mode control | `auto_mode`, `auto` | Ren'Py, Design |
| `UI_SHOW` | Show non-text UI | `ui_show`, `showui` | Design |
| `UI_HIDE` | Hide non-text UI | `ui_hide`, `hideui` | Design |
| `CURSOR` | Cursor/mouse control | `cursor`, `mouse` | KAG, Design |
| `HOTSPOT` | Clickable hotspot/link | `hotspot`, `button`, `link` | KAG, Design |
| `NOTIFY` | Transient notification | `notify`, `toast` | Design |
| `LOG` | Debug or script log | `log`, `trace`, `debug` | Design |

## Macros, Native & API

| Canonical | Descripción | Aliases bindeables | Linajes / inspiración |
|---|---|---|---|
| `MACRO` | Begin macro definition | `macro`, `defmacro`, `sub` | KAG, Design |
| `ENDMACRO` | End macro definition | `endmacro`, `enddefmacro` | KAG, Design |
| `USE` | Apply/use macro/template | `use`, `apply`, `callmacro` | KAG, Design |
| `EXPAND` | Inline macro expansion | `expand`, `inline` | Design |
| `EMIT` | Emit event/signal | `emit`, `signal`, `event` | Design |
| `NATIVE` | Invoke registered native hook | `native`, `host`, `syscall` | Design |
| `PLUGIN` | Invoke plugin hook | `plugin`, `extension`, `ext` | Design |
| `BIND` | Bind alias or hook | `bind`, `map`, `aliasbind` | Design |
| `ALIAS` | Alias one symbol to another | `alias`, `rename` | Design |
| `HOSTCALL` | Call host API symbol | `hostcall`, `api`, `ffi` | Design |
