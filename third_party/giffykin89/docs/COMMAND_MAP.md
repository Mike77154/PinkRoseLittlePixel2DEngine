# Command Map: GameMaker + Construct + GK89

| Idea | GameMaker-ish | Construct-ish | GK89 neutral |
|---|---|---|---|
| Would my mask collide at x/y? | `place_meeting` | `Is overlapping at offset` | `gk_meet` |
| Is this position empty? | `place_empty` | inverted overlap | `gk_empty` |
| Is this position free of solids? | `place_free` | Solid behavior query | `gk_free` |
| Return collided object | `instance_place` | picked overlapped object | `gk_hit` |
| Point query | `position_meeting`, `collision_point` | point/overlap check | `gk89_hit_point` |
| Rect query | `collision_rectangle` | overlap area | `gk89_hit_rect` |
| Line query | `collision_line` | line/raycast-ish | `gk89_hit_line` / `gk89_probe_line` |
| On floor | manual `place_meeting(x,y+1,solid)` | `Is on floor` / `isOnFloor` | `gk_is_on_floor` |
| By wall | manual side checks | `Is by wall` / `isByWall` | `gk_is_by_wall` |
| Under ceiling | manual check above | ceiling collision | `gk_is_under_ceiling` |
| Moving | `speed != 0` | `Is moving` | `gk_is_moving` |
| Jumping | `vspeed < 0` style | `Is jumping` | `gk_is_jumping` |
| Falling | `vspeed > 0` style | `Is falling` | `gk_is_falling` |
| Solid flag | `solid` | Solid behavior enabled | `gk89_solid` / `gk_c3_solid_is_enabled` |
| Move until contact | `move_contact_solid` | behavior collision resolution | `gk89_move_contact_dir_solid` |
| Push out | `move_outside_solid` | `Push out solid` | `gk89_move_pushout_solid` |
| Bounce | `move_bounce_solid` | Bullet bounce off solids | `gk89_move_bounce_solid` |
| Tile movement blocker | tilemap collision target | Tile Movement blocked by Solid | `gk89_tilemap_*` + bake |
