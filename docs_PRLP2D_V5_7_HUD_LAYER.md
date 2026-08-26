# PinkRoseLittlePixel2DEngine V5.7 HUD Layer

Adds BigVaderHudder and gbar89 without removing any existing engine library.

Roles:
- BigVaderHudder parses `.bhud` HUD layout files.
- gbar89 renders bar/meter nodes through renderer callbacks.
- visual_stack2d remains the framebuffer renderer.
- flags/entity vars/components provide bind values such as `player.health`.

Commands:

```ddsl2
load_hud = "hud/main.bhud"
hud_show = 1
hud_alpha = 1.0
```

Minimal BVH nodes supported by the bridge:

```bhud
node health_bar -=)
type bar
bind player.health
max player.max_health
size 220,18
color #00FF66
pos bottom_left + 32,28
(=-

node health_wave -=)
type shape
mode waveform
bind player.health_signal
size 220,42
color #00FF66
pos bottom_left + 32,52
(=-
```

This first bridge intentionally keeps HUD passive: it never changes movement, world2d, Phys2D, or collision authority.
