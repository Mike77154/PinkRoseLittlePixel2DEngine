/*
   word_conditions.c - shared condition words for DDSL2 and later DSLs.
   v6.19: public words use official input/time and GKIN/GK89 collision probes
   when possible. If GKIN cannot mirror a query, it falls back to engine AABB.
*/

static gk89_fix prlp2d_gk_fx(float v) {
    return (gk89_fix)(v * (float)GK89_ONE);
}

static int prlp2d_gkin_build_world(PRLP2DWorld *w, PRLP2DEntity *e, gk89_world *gw, int *out_self) {
    int i;
    int self_id;
    unsigned int flags;
    if (gw == NULL || e == NULL) return 0;
    gk89_world_init(gw);
    flags = GK89_FLAG_ENABLED;
    self_id = gk89_world_add(gw, e->kind, prlp2d_gk_fx(e->x), prlp2d_gk_fx(e->y), prlp2d_gk_fx(e->w), prlp2d_gk_fx(e->h), flags);
    if (self_id == GK89_ID_NONE) return 0;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        PRLP2DEntity *s;
        s = &w->ent[i];
        if (s == e) continue;
        if (s->active && s->kind == PRLP2D_KIND_SOLID) {
            (void)gk89_world_add(gw, PRLP2D_KIND_SOLID, prlp2d_gk_fx(s->x), prlp2d_gk_fx(s->y), prlp2d_gk_fx(s->w), prlp2d_gk_fx(s->h), GK89_FLAG_SOLID | GK89_FLAG_ENABLED);
        }
    }
    if (out_self != NULL) *out_self = self_id;
    return 1;
}

static int prlp2d_word_place_check_aabb(PRLP2DWorld *w, PRLP2DEntity *e, float dx, float dy, int want_free) {
    int i;
    PRLP2DEntity probe;
    probe = *e;
    probe.x = e->x + dx;
    probe.y = e->y + dy;
    probe.active = 1;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (&w->ent[i] == e) continue;
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_SOLID && prlp2d_overlap(&probe, &w->ent[i])) {
            w->gkin_fallback_queries++;
            return want_free ? 0 : 1;
        }
    }
    w->gkin_fallback_queries++;
    return want_free ? 1 : 0;
}

static int prlp2d_word_place_check(PRLP2DWorld *w, PRLP2DEntity *e, float dx, float dy, int want_free) {
    gk89_world gw;
    int self_id;
    int hit;
    if (prlp2d_gkin_build_world(w, e, &gw, &self_id)) {
        w->gkin_official_queries++;
        if (want_free) hit = !gk_gm_place_free(&gw, self_id, prlp2d_gk_fx(e->x + dx), prlp2d_gk_fx(e->y + dy));
        else hit = gk_gm_place_meeting(&gw, self_id, prlp2d_gk_fx(e->x + dx), prlp2d_gk_fx(e->y + dy), GK89_TARGET_SOLID);
        return want_free ? !hit : hit;
    }
    return prlp2d_word_place_check_aabb(w, e, dx, dy, want_free);
}

static int prlp2d_word_probe_gkin(PRLP2DWorld *w, PRLP2DEntity *e, int field) {
    gk89_world gw;
    gk89_probe pr;
    int self_id;
    if (e != NULL && e->sensor_frame == w->frames) {
        if (field == 1) return e->on_ground;
        if (field == 2) return e->wall_left || e->wall_right;
        if (field == 3) return e->wall_left;
        if (field == 4) return e->wall_right;
        return 0;
    }
    if (prlp2d_gkin_build_world(w, e, &gw, &self_id)) {
        w->gkin_official_queries++;
        (void)gk89_probe_at(&gw, self_id, prlp2d_gk_fx(e->x), prlp2d_gk_fx(e->y), GK89_TARGET_SOLID, &pr);
        e->on_ground = pr.on_floor;
        e->wall_left = pr.by_wall_left;
        e->wall_right = pr.by_wall_right;
        e->sensor_frame = w->frames;
        if (field == 1) return e->on_ground;
        if (field == 2) return e->wall_left || e->wall_right;
        if (field == 3) return e->wall_left;
        if (field == 4) return e->wall_right;
        return 0;
    }
    w->gkin_fallback_queries++;
    e->sensor_frame = w->frames;
    if (field == 1) return e->on_ground;
    if (field == 2) return e->wall_left || e->wall_right;
    if (field == 3) return e->wall_left;
    if (field == 4) return e->wall_right;
    return 0;
}

static int prlp2d_word_key_condition(PRLP2DWorld *w, const char *op, const char *arg) {
    if (strcmp(op, "key") == 0 || strcmp(op, "key_hold") == 0) return prlp2d_alias_down(w, arg);
    if (strcmp(op, "key_press") == 0) return prlp2d_alias_press(w, arg);
    if (strcmp(op, "key_release") == 0) return prlp2d_alias_release(w, arg);
    if (strcmp(op, "key_none") == 0 || strcmp(op, "key_not") == 0) return !prlp2d_alias_down(w, arg);
    return 0;
}

static int prlp2d_word_bool_condition(PRLP2DWorld *w, PRLP2DEntity *e, const char *name) {
    {
        int truth;
        int dr;
        truth = 0;
        dr = prlp2d_display89_condition(&w->display, name, &truth);
        if (dr != 0) return dr > 0 ? truth : 0;
    }
    if (strcmp(name, "ISOnFloor") == 0 || strcmp(name, "isOnFloor") == 0 || strcmp(name, "is_on_floor") == 0) return prlp2d_word_probe_gkin(w, e, 1);
    if (strcmp(name, "ISOffFloor") == 0 || strcmp(name, "off_ground") == 0) return !prlp2d_word_probe_gkin(w, e, 1);
    if (strcmp(name, "ISonWall") == 0 || strcmp(name, "isOnWall") == 0 || strcmp(name, "is_on_wall") == 0) return prlp2d_word_probe_gkin(w, e, 2);
    if (strcmp(name, "ISonLeftWall") == 0 || strcmp(name, "is_on_left_wall") == 0) return prlp2d_word_probe_gkin(w, e, 3);
    if (strcmp(name, "ISonRightWall") == 0 || strcmp(name, "is_on_right_wall") == 0) return prlp2d_word_probe_gkin(w, e, 4);
    if (strcmp(name, "ISWallSliding") == 0 || strcmp(name, "is_wallsliding") == 0 || strcmp(name, "wallsliding") == 0) return e->is_wallsliding;

    if (strcmp(name, "on_ground") == 0 || strcmp(name, "is_on_floor") == 0) return prlp2d_word_probe_gkin(w, e, 1);
    if (strcmp(name, "off_ground") == 0) return !prlp2d_word_probe_gkin(w, e, 1);
    if (strcmp(name, "wall_left") == 0) return prlp2d_word_probe_gkin(w, e, 3);
    if (strcmp(name, "wall_right") == 0) return prlp2d_word_probe_gkin(w, e, 4);
    if (strcmp(name, "is_by_wall") == 0) return prlp2d_word_probe_gkin(w, e, 2);
    if (strcmp(name, "moving") == 0) return (e->vx > 0.05f || e->vx < -0.05f);
    if (strcmp(name, "not_moving") == 0) return !(e->vx > 0.05f || e->vx < -0.05f);

    if (strcmp(name, "no_horizontal_input") == 0) {
        return !prlp2d_alias_down(w, "walkleft") && !prlp2d_alias_down(w, "walkright");
    }
    if (strcmp(name, "horizontal_input") == 0) {
        return prlp2d_alias_down(w, "walkleft") || prlp2d_alias_down(w, "walkright");
    }
    return prlp2d_actor_var_i(e, name) != 0;
}

static int prlp2d_word_time_condition(PRLP2DWorld *w, const char *op, const char *arg) {
    int n;
    n = atoi(arg);
    if (n <= 0) n = 1;
    if (strcmp(op, "time_every") == 0 || strcmp(op, "frame_every") == 0) return (w->frames % n) == 0;
    if (strcmp(op, "frame_gt") == 0) return w->frames > n;
    if (strcmp(op, "frame_lt") == 0) return w->frames < n;
    return 0;
}

static int prlp2d_word_condition_eval(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslCond *c) {
    float a;
    float b;

    if (strcmp(c->op, "key") == 0 || strcmp(c->op, "key_hold") == 0 || strcmp(c->op, "key_press") == 0 || strcmp(c->op, "key_release") == 0 || strcmp(c->op, "key_none") == 0 || strcmp(c->op, "key_not") == 0) {
        return prlp2d_word_key_condition(w, c->op, c->arg);
    }

    if (strcmp(c->op, "place_meeting") == 0) {
        return prlp2d_word_place_check(w, e, (float)atof(c->arg), (float)atof(c->arg2), 0);
    }
    if (strcmp(c->op, "place_free") == 0) {
        return prlp2d_word_place_check(w, e, (float)atof(c->arg), (float)atof(c->arg2), 1);
    }

    if (strcmp(c->op, "time_every") == 0 || strcmp(c->op, "frame_every") == 0 || strcmp(c->op, "frame_gt") == 0 || strcmp(c->op, "frame_lt") == 0) {
        return prlp2d_word_time_condition(w, c->op, c->arg);
    }

    if (strcmp(c->op, "bool") == 0) return prlp2d_word_bool_condition(w, e, c->arg);

    a = prlp2d_actor_var_f(e, c->arg);
    b = (float)atof(c->arg2);
    if (strcmp(c->op, "=") == 0 || strcmp(c->op, "==") == 0) return ((int)a) == ((int)b);
    if (strcmp(c->op, "!=") == 0) return ((int)a) != ((int)b);
    if (strcmp(c->op, ">") == 0) return a > b;
    if (strcmp(c->op, "<") == 0) return a < b;
    return 0;
}
