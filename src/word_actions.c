/*
   word_actions.c - shared action words for DDSL2 and later DSLs.
   C89, no heap. These are generic verbs, not MMX/topdown-specific guards.
*/

static void prlp2d_word_action_exec(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslRule *r) {
    {
        const char *argv[2];
        int argc;
        int dr;
        argc = 0;
        if (r->arg1[0] != '\0') argv[argc++] = r->arg1;
        if (r->arg2[0] != '\0') argv[argc++] = r->arg2;
        dr = prlp2d_display89_action(&w->display, r->action, argv, argc);
        if (dr != 0) {
            w->gx2d_action_writes++;
            return;
        }
    }
    if (strcmp(r->action, "draw") == 0) {
        const char *da[5];
        char sx[24], sy[24], sw[24], sh[24];
        int dx, dy, dw, dh;
        dx = prlp2d_world_screen_x(w, e->x); dy = prlp2d_world_screen_y(w, e->y);
        dw = prlp2d_world_screen_w(w, e->w); dh = prlp2d_world_screen_h(w, e->h);
        PRLP2D_SNPRINTF(sx, (int)sizeof(sx), "%d", dx);
        PRLP2D_SNPRINTF(sy, (int)sizeof(sy), "%d", dy);
        PRLP2D_SNPRINTF(sw, (int)sizeof(sw), "%d", dw);
        PRLP2D_SNPRINTF(sh, (int)sizeof(sh), "%d", dh);
        da[0]=r->arg1; da[1]=sx; da[2]=sy; da[3]=sw; da[4]=sh;
        if (prlp2d_droverb_execute("draw", 5, da)) { w->gx2d_action_writes++; return; }
    }
    if (strcmp(r->action, "show") == 0 && r->arg1[0] != '\0') {
        const char *sa[2];
        char target[32];
        if (r->arg2[0] != '\0') {
            sa[0] = r->arg1;
            sa[1] = r->arg2;
        } else {
            PRLP2D_SNPRINTF(target, (int)sizeof(target), "entity_%d", e->id);
            sa[0] = target;
            sa[1] = r->arg1;
        }
        if (prlp2d_droverb_execute("show", 2, sa)) { w->gx2d_action_writes++; return; }
    }
    if (strcmp(r->action, "audio_play") == 0 || strcmp(r->action, "sound") == 0 || strcmp(r->action, "play_sound") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, r->arg2[0] ? r->arg2 : "sfx", 0);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "music") == 0 || strcmp(r->action, "play_music") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, "music", 1);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "weapon_sound") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, "weapons", 0);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "ui_sound") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, "ui", 0);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "dialogue_audio") == 0 || strcmp(r->action, "voice_audio") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, "dialogue", 0);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "ambient_sound") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_audio89_play(r->arg1, "ambience", 1);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "audio_stop_all") == 0) { (void)prlp2d_audio89_stop_all(); w->gx2d_action_writes++; return; }
    if (strcmp(r->action, "audio_pause") == 0) { (void)prlp2d_audio89_pause(); w->gx2d_action_writes++; return; }
    if (strcmp(r->action, "audio_resume") == 0) { (void)prlp2d_audio89_resume(); w->gx2d_action_writes++; return; }
    if (strcmp(r->action, "audio_bus_gain") == 0) {
        int bus;
        bus = prlp2d_audio89_bus_from_name(r->arg1);
        if (bus >= 0 && r->arg2[0]) (void)prlp2d_audio89_set_bus_gain_percent(bus, atoi(r->arg2));
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "audio_bus_mute") == 0) {
        int bus;
        bus = prlp2d_audio89_bus_from_name(r->arg1);
        if (bus >= 0 && r->arg2[0]) (void)prlp2d_audio89_set_bus_mute(bus, atoi(r->arg2) ? 1 : 0);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "text_font") == 0 || strcmp(r->action, "font_use") == 0) {
        if (r->arg1[0] != '\0') (void)prlp2d_text89_select_font(r->arg1);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "text_style") == 0) {
        if (r->arg1[0] != '\0' && prlp2d_text89_find_style(r->arg1))
            prlp2d_strlcpy(prlp2d_text89_state()->default_style, r->arg1, (int)sizeof(prlp2d_text89_state()->default_style));
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "text_size") == 0) {
        int tsz;
        tsz = atoi(r->arg1);
        if (tsz > 0 && tsz <= 256) prlp2d_text89_state()->default_pixel_size = tsz;
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "text_show_style") == 0 && r->arg1[0] != '\0' && r->arg2[0] != '\0') {
        char tag[48];
        char content[256];
        unsigned int ti;
        PRLP2D_SNPRINTF(tag, (int)sizeof(tag), "entity_%d_text", e->id);
        prlp2d_strlcpy(content, r->arg2, (int)sizeof(content));
        for (ti = 0U; content[ti] != '\0'; ++ti) if (content[ti] == '_') content[ti] = ' ';
        (void)prlp2d_text89_show_style(tag, content, prlp2d_world_screen_x(w, e->x), prlp2d_world_screen_y(w, e->y) - 24, 240, 0, r->arg1);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "text") == 0 && r->arg1[0] != '\0') {
        char tag[48];
        char content[256];
        unsigned int ti;
        PRLP2D_SNPRINTF(tag, (int)sizeof(tag), "entity_%d_text", e->id);
        prlp2d_strlcpy(content, r->arg1, (int)sizeof(content));
        for (ti = 0U; content[ti] != '\0'; ++ti) if (content[ti] == '_') content[ti] = ' ';
        (void)prlp2d_text89_show(tag, content, prlp2d_world_screen_x(w, e->x), prlp2d_world_screen_y(w, e->y) - 12, 8, 0xFFFFFFFFUL);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "hide_text") == 0) {
        char tag[48];
        if (r->arg1[0]) prlp2d_strlcpy(tag, r->arg1, (int)sizeof(tag));
        else PRLP2D_SNPRINTF(tag, (int)sizeof(tag), "entity_%d_text", e->id);
        (void)prlp2d_text89_hide(tag);
        w->gx2d_action_writes++;
        return;
    }
    if (strcmp(r->action, "visual_mode") == 0 || strcmp(r->action, "sprite_view") == 0) {
        if (strcmp(r->arg1, "withoutsprite") == 0) w->visual_mode = PRLP2D_VISUAL_WITHOUTSPRITE;
        else if (strcmp(r->arg1, "withsprite") == 0) w->visual_mode = PRLP2D_VISUAL_WITHSPRITE;
    }
    else if (strcmp(r->action, "graphic_scale") == 0 || strcmp(r->action, "graphicscale") == 0) {
        int sx;
        int sy;
        sx = atoi(r->arg1);
        sy = r->arg2[0] ? atoi(r->arg2) : sx;
        if (!r->arg2[0]) { int a; int b; if (prlp2d_parse_int_pair(r->arg1, &a, &b)) { sx = a; sy = b; } }
        (void)prlp2d_apply_graphic_scale_factor(w, e, sx, sy);
    }
    else if (strcmp(r->action, "graphic_scale_percent") == 0 || strcmp(r->action, "graphicscale_percent") == 0) {
        int sx;
        int sy;
        sx = atoi(r->arg1);
        sy = r->arg2[0] ? atoi(r->arg2) : sx;
        if (!r->arg2[0]) { int a; int b; if (prlp2d_parse_int_pair(r->arg1, &a, &b)) { sx = a; sy = b; } }
        (void)prlp2d_apply_graphic_scale_percent(w, e, sx, sy);
    }
    else if (strcmp(r->action, "graphic_size") == 0 || strcmp(r->action, "graphicsize") == 0 || strcmp(r->action, "graphic_stretch") == 0) {
        int gw;
        int gh;
        gw = atoi(r->arg1);
        gh = atoi(r->arg2);
        if (!r->arg2[0]) (void)prlp2d_parse_int_pair(r->arg1, &gw, &gh);
        (void)prlp2d_apply_graphic_size(w, e, gw, gh);
    }
    else if (strcmp(r->action, "graphic_scale_reset") == 0) {
        PRLP2DEntity *v;
        v = prlp2d_visual_target(w, e);
        if (v) gs89_identity(&v->graphic_scale);
    }
    else if (strcmp(r->action, "accel_x") == 0) prlp2d_actor_apply_accel(w, e, (float)atof(r->arg1));
    else if (strcmp(r->action, "face") == 0) e->facing = atoi(r->arg1) < 0 ? -1 : 1;
    else if (strcmp(r->action, "jump") == 0) prlp2d_actor_apply_jump(w, e);
    else if (strcmp(r->action, "wall_jump") == 0) prlp2d_actor_apply_wall_jump(w, e);
    else if (strcmp(r->action, "dash") == 0) prlp2d_actor_apply_dash(w, e);
    else if (strcmp(r->action, "dash_step") == 0) prlp2d_actor_tick_dash(w, e);
    else if (strcmp(r->action, "gravity") == 0) prlp2d_actor_apply_gravity(w, e);
    else if (strcmp(r->action, "friction_ground") == 0) prlp2d_actor_apply_friction_ground(w, e);
    else if (strcmp(r->action, "friction_air") == 0) prlp2d_actor_apply_friction_air(w, e);
    else if (strcmp(r->action, "wall_slide") == 0) prlp2d_actor_apply_wall_slide(w, e);
    else if (strcmp(r->action, "mark_wallslide") == 0 || strcmp(r->action, "set_wallsliding") == 0) prlp2d_actor_mark_wallslide(w, e);
    else if (strcmp(r->action, "shoot") == 0) prlp2d_spawn_projectile(w, e);
    else if (strcmp(r->action, "shoot_buster_small") == 0 || strcmp(r->action, "shoot_small") == 0) prlp2d_spawn_buster_projectile(w, e, 1);
    else if (strcmp(r->action, "shoot_buster_medium") == 0 || strcmp(r->action, "shoot_medium") == 0) prlp2d_spawn_buster_projectile(w, e, 2);
    else if (strcmp(r->action, "shoot_buster_big") == 0 || strcmp(r->action, "shoot_big") == 0) prlp2d_spawn_buster_projectile(w, e, 3);
    else if (strcmp(r->action, "release_buster_small") == 0 || strcmp(r->action, "release_small") == 0) prlp2d_spawn_buster_projectile_release(w, e, 1);
    else if (strcmp(r->action, "release_buster_medium") == 0 || strcmp(r->action, "release_medium") == 0) prlp2d_spawn_buster_projectile_release(w, e, 2);
    else if (strcmp(r->action, "release_buster_big") == 0 || strcmp(r->action, "release_big") == 0) prlp2d_spawn_buster_projectile_release(w, e, 3);
    else if (strcmp(r->action, "buster_charge") == 0 || strcmp(r->action, "charge_buster") == 0) e->buster_charge_frames++;
    else if (strcmp(r->action, "reset_buster_charge") == 0 || strcmp(r->action, "buster_reset") == 0) e->buster_charge_frames = 0;
    else if (strcmp(r->action, "set_vx") == 0) e->vx = (float)atof(r->arg1);
    else if (strcmp(r->action, "set_vy") == 0) e->vy = (float)atof(r->arg1);
    else if (strcmp(r->action, "add_vx") == 0) e->vx += (float)atof(r->arg1);
    else if (strcmp(r->action, "add_vy") == 0) e->vy += (float)atof(r->arg1);
    else if (strcmp(r->action, "stop_x") == 0) e->vx = 0.0f;
    else if (strcmp(r->action, "stop_y") == 0) e->vy = 0.0f;
    else if (strcmp(r->action, "switch_actor") == 0) prlp2d_switch_actor(w);
    else if (strcmp(r->action, "toggle_hitboxes") == 0) w->debug_hitboxes = !w->debug_hitboxes;
    prlp2d_entity_sync_transform(e);
    w->gx2d_action_writes++;
}
