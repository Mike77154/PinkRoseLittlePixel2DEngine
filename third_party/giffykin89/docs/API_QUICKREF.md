# GK89 v0.2 API Quick Reference

## GameMaker-style

```c
gk_gm_place_meeting(w, self, x, y, obj)
gk_gm_place_empty(w, self, x, y, obj_optional)
gk_gm_place_free(w, self, x, y)
gk_gm_instance_place(w, self, x, y, obj)
gk_gm_instance_place_list(w, self, x, y, obj, &list, ordered)
gk_gm_position_meeting(w, x, y, obj)
gk_gm_position_empty(w, x, y, obj_optional)
gk_gm_collision_point(...)
gk_gm_collision_rectangle(...)
gk_gm_collision_circle(...)
gk_gm_collision_ellipse(...)
gk_gm_collision_line(...)
gk_gm_move_contact_solid(w, self, dir, maxdist)
gk_gm_move_outside_solid(w, self, dir, maxdist)
gk_gm_move_bounce_solid(w, self, advanced)
gk_gm_move_and_collide(w, self, dx, dy, obj)
```

## Construct-style

```c
gk_c3_is_overlapping(w, self, obj)
gk_c3_is_overlapping_at_offset(w, self, ox, oy, obj)
gk_c3_on_collision(w, self, obj)
gk_c3_solid_is_enabled(w, id)
gk_c3_solid_set_enabled(w, id, enabled)
gk_c3_platform_is_on_floor(w, id)
gk_c3_platform_is_by_wall(w, id, GK89_SIDE_LEFT/GK89_SIDE_RIGHT/GK89_SIDE_ANY)
gk_c3_platform_is_jumping(w, id)
gk_c3_platform_is_falling(w, id)
gk_c3_platform_is_moving(w, id)
gk_c3_platform_set_vector_x(w, id, vx)
gk_c3_platform_set_vector_y(w, id, vy)
gk_c3_bullet_set_speed(w, id, speed)
gk_c3_bullet_set_angle_of_motion(w, id, angle)
gk_c3_custom_push_out_solid(w, id, mode)
gk_c3_tile_can_move_to(w, id, col, row)
```

## Neutral GK style

```c
gk_meet(w, self, x, y, obj)
gk_hit(w, self, x, y, obj)
gk_meet_solid(w, self, x, y)
gk_hit_solid(w, self, x, y)
gk_touch_solid(w, self)
gk_is_on_floor(w, self)
gk_is_by_wall(w, self)
gk_is_under_ceiling(w, self)
gk_is_jumping(w, self)
gk_is_falling(w, self)
gk_can_move(w, self, dx, dy)
gk_move_slide_solid(w, self, dx, dy)
gk_move_bounce_solid(w, self, advanced)
```

## v0.2 probe

```c
gk89_probe probe;
gk89_probe_at(w, self, x, y, GK89_TARGET_SOLID, &probe);

probe.hit;
probe.hit_id;
probe.count;
probe.on_floor;
probe.by_wall;
probe.under_ceiling;
probe.nx;
probe.ny;
```

## v0.2 generic filter

```c
gk89_filter f;
gk89_result_list list;

gk89_filter_any(&f);
gk89_filter_family(&f, FAMILY_ENEMY);
gk89_filter_tag_any(&f, GK89_TAG0 | GK89_TAG1);
gk89_filter_flag_all(&f, GK89_FLAG_TRIGGER);

gk89_query_hit_list_at(w, self, x, y, &f, &list);
```

## v0.2 GameMaker-like variables

```c
gk89_x(w, id);              gk89_x_set(w, id, x);
gk89_y(w, id);              gk89_y_set(w, id, y);
gk89_xprevious(w, id);      gk89_yprevious(w, id);
gk89_xstart(w, id);         gk89_ystart(w, id);
gk89_hspeed(w, id);         gk89_hspeed_set(w, id, vx);
gk89_vspeed(w, id);         gk89_vspeed_set(w, id, vy);
gk89_speed(w, id);          gk89_speed_set(w, id, speed);
gk89_direction(w, id);      gk89_direction_set(w, id, angle);
gk89_solid(w, id);          gk89_solid_set(w, id, enabled);
```
