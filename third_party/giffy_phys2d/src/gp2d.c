#include "gp2d.h"

#define GP2_U32_HIGH16 ((gp2_u32)65535u)
#define GP2_U32_SIGN   ((gp2_u32)2147483648UL)
#define GP2_U32_POSMAX ((gp2_u32)2147483647UL)

static gp2_u32 gp2_abs_to_u32(gp2_i32 v)
{
    gp2_u32 r;
    if (v < 0) {
        r = (gp2_u32)(-(v + (gp2_i32)1));
        r = r + (gp2_u32)1;
        return r;
    }
    return (gp2_u32)v;
}

static gp2_i32 gp2_i32_from_mag(gp2_u32 mag, int negative)
{
    if (negative) {
        if (mag >= GP2_U32_SIGN) {
            return GP2_Q_MIN;
        }
        return (gp2_i32)(-(gp2_i32)mag);
    }
    if (mag > GP2_U32_POSMAX) {
        return GP2_Q_MAX;
    }
    return (gp2_i32)mag;
}

static void gp2_umul32(gp2_u32 a, gp2_u32 b, gp2_u32 *hi, gp2_u32 *lo)
{
    gp2_u32 a0;
    gp2_u32 a1;
    gp2_u32 b0;
    gp2_u32 b1;
    gp2_u32 p0;
    gp2_u32 p1;
    gp2_u32 p2;
    gp2_u32 p3;
    gp2_u32 mid;

    a0 = a & GP2_U32_HIGH16;
    a1 = a >> 16;
    b0 = b & GP2_U32_HIGH16;
    b1 = b >> 16;

    p0 = a0 * b0;
    p1 = a0 * b1;
    p2 = a1 * b0;
    p3 = a1 * b1;

    mid = (p0 >> 16) + (p1 & GP2_U32_HIGH16) + (p2 & GP2_U32_HIGH16);
    *lo = (p0 & GP2_U32_HIGH16) | ((mid & GP2_U32_HIGH16) << 16);
    *hi = p3 + (p1 >> 16) + (p2 >> 16) + (mid >> 16);
}

static gp2_u32 gp2_udiv_fixed_mag(gp2_u32 num, gp2_u32 den, int negative)
{
    gp2_u32 ip;
    gp2_u32 rem;
    gp2_u32 frac;
    gp2_u32 limit;
    gp2_u32 mag;
    int i;

    if (den == (gp2_u32)0) {
        return negative ? GP2_U32_SIGN : GP2_U32_POSMAX;
    }

    ip = num / den;
    rem = num % den;
    limit = negative ? (gp2_u32)32768u : (gp2_u32)32767u;
    if (ip > limit) {
        return negative ? GP2_U32_SIGN : GP2_U32_POSMAX;
    }

    frac = (gp2_u32)0;
    for (i = 0; i < 16; ++i) {
        frac = frac << 1;
        if (rem >= den - rem) {
            rem = rem - (den - rem);
            frac = frac | (gp2_u32)1;
        } else {
            rem = rem + rem;
        }
    }

    if (negative && ip == (gp2_u32)32768u && frac != (gp2_u32)0) {
        return GP2_U32_SIGN;
    }

    mag = (ip << 16) | frac;
    if (!negative && mag > GP2_U32_POSMAX) {
        mag = GP2_U32_POSMAX;
    }
    return mag;
}

static gp2_q gp2_half_positive_sum(gp2_q a, gp2_q b)
{
    return (gp2_q)((a >> 1) + (b >> 1) + (a & b & (gp2_q)1));
}

static int gp2_valid_body(const gp2_world *w, int id)
{
    if (w == (const gp2_world *)0) {
        return GP2_FALSE;
    }
    if (id < 0 || id >= w->body_capacity) {
        return GP2_FALSE;
    }
    if (w->bodies == (gp2_body *)0) {
        return GP2_FALSE;
    }
    if (!w->bodies[id].active) {
        return GP2_FALSE;
    }
    return GP2_TRUE;
}

static gp2_vec2 gp2_endpoint(const gp2_world *w, int id, gp2_vec2 offset)
{
    gp2_vec2 r;
    if (id == GP2_ANCHOR_WORLD) {
        return offset;
    }
    if (!gp2_valid_body(w, id)) {
        return offset;
    }
    r = gp2_v2_add(w->bodies[id].position, offset);
    return r;
}

static gp2_vec2 gp2_body_velocity_at(const gp2_world *w, int id)
{
    gp2_vec2 z;
    z = gp2_v2_zero();
    if (!gp2_valid_body(w, id)) {
        return z;
    }
    return w->bodies[id].velocity;
}

static void gp2_body_apply_velocity_delta(gp2_world *w, int id, gp2_vec2 impulse)
{
    gp2_body *b;
    gp2_vec2 dv;

    if (!gp2_valid_body(w, id)) {
        return;
    }
    b = &w->bodies[id];
    if (b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    dv = gp2_v2_scale(impulse, b->inverse_mass);
    b->velocity = gp2_v2_add(b->velocity, dv);
}

static gp2_q gp2_body_inv_mass_at(const gp2_world *w, int id)
{
    if (!gp2_valid_body(w, id)) {
        return GP2_Q_ZERO;
    }
    if (w->bodies[id].type != GP2_BODY_DYNAMIC) {
        return GP2_Q_ZERO;
    }
    return w->bodies[id].inverse_mass;
}

static void gp2_apply_spring(gp2_world *w, gp2_spring *s, gp2_q h)
{
    gp2_vec2 pa;
    gp2_vec2 pb;
    gp2_vec2 delta;
    gp2_vec2 n;
    gp2_vec2 va;
    gp2_vec2 vb;
    gp2_vec2 rv;
    gp2_vec2 impulse;
    gp2_q dist;
    gp2_q ext;
    gp2_q rel;
    gp2_q fmag;
    gp2_q imag;
    gp2_q max_impulse;

    if (s == (gp2_spring *)0 || !s->active) {
        return;
    }

    pa = gp2_endpoint(w, s->a, s->offset_a);
    pb = gp2_endpoint(w, s->b, s->offset_b);
    delta = gp2_v2_sub(pb, pa);
    dist = gp2_v2_len(delta);
    if (dist <= (gp2_q)0) {
        return;
    }

    n = gp2_v2_scale(delta, gp2_q_div(GP2_Q_ONE, dist));
    va = gp2_body_velocity_at(w, s->a);
    vb = gp2_body_velocity_at(w, s->b);
    rv = gp2_v2_sub(vb, va);
    rel = gp2_v2_dot(rv, n);

    ext = gp2_q_sub(dist, s->rest_length);
    fmag = gp2_q_add(gp2_q_mul(s->stiffness, ext), gp2_q_mul(s->damping, rel));
    imag = gp2_q_mul(fmag, h);

    if (s->max_force > (gp2_q)0 && s->max_force != GP2_NO_LIMIT) {
        max_impulse = gp2_q_mul(s->max_force, h);
        imag = gp2_q_clamp(imag, -max_impulse, max_impulse);
    }

    impulse = gp2_v2_scale(n, imag);
    gp2_body_apply_velocity_delta(w, s->a, impulse);
    gp2_body_apply_velocity_delta(w, s->b, gp2_v2_scale(impulse, (gp2_q)-GP2_Q_ONE));
}

static void gp2_project_distance(gp2_world *w, gp2_distance *d)
{
    gp2_vec2 pa;
    gp2_vec2 pb;
    gp2_vec2 delta;
    gp2_vec2 n;
    gp2_vec2 ca;
    gp2_vec2 cb;
    gp2_q dist;
    gp2_q err;
    gp2_q wa;
    gp2_q wb;
    gp2_q wsum;
    gp2_q corr_mag;
    gp2_q fa;
    gp2_q fb;

    if (d == (gp2_distance *)0 || !d->active) {
        return;
    }

    wa = gp2_body_inv_mass_at(w, d->a);
    wb = gp2_body_inv_mass_at(w, d->b);
    wsum = gp2_q_add(wa, wb);
    if (wsum <= (gp2_q)0) {
        return;
    }

    pa = gp2_endpoint(w, d->a, d->offset_a);
    pb = gp2_endpoint(w, d->b, d->offset_b);
    delta = gp2_v2_sub(pb, pa);
    dist = gp2_v2_len(delta);
    if (dist <= (gp2_q)0) {
        return;
    }

    n = gp2_v2_scale(delta, gp2_q_div(GP2_Q_ONE, dist));
    err = gp2_q_sub(dist, d->rest_length);
    corr_mag = gp2_q_mul(err, d->stiffness);
    fa = gp2_q_div(wa, wsum);
    fb = gp2_q_div(wb, wsum);
    ca = gp2_v2_scale(n, gp2_q_mul(corr_mag, fa));
    cb = gp2_v2_scale(n, gp2_q_mul(corr_mag, fb));

    if (gp2_valid_body(w, d->a) && w->bodies[d->a].type == GP2_BODY_DYNAMIC) {
        w->bodies[d->a].position = gp2_v2_add(w->bodies[d->a].position, ca);
    }
    if (gp2_valid_body(w, d->b) && w->bodies[d->b].type == GP2_BODY_DYNAMIC) {
        w->bodies[d->b].position = gp2_v2_sub(w->bodies[d->b].position, cb);
    }
}

static void gp2_integrate_body(gp2_world *w, gp2_body *b, gp2_q h)
{
    gp2_vec2 a;
    gp2_vec2 dv;
    gp2_vec2 dp;
    gp2_q d;
    gp2_q f;
    gp2_q speed;
    gp2_q drop;
    gp2_q keep;
    gp2_q angular_a;
    gp2_q denom;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }

    b->step_position = b->position;
    b->step_angle = b->angle;

    if (b->type == GP2_BODY_STATIC) {
        b->velocity = gp2_v2_zero();
        b->angular_velocity = GP2_Q_ZERO;
        return;
    }

    if (b->type == GP2_BODY_DYNAMIC) {
        a = b->acceleration;
        a = gp2_v2_add(a, w->wind_acceleration);
        a = gp2_v2_add(a, gp2_v2_scale(w->gravity, b->gravity_scale));
        a = gp2_v2_add(a, gp2_v2_scale(b->force, b->inverse_mass));
        dv = gp2_v2_scale(a, h);
        b->velocity = gp2_v2_add(b->velocity, dv);

        angular_a = gp2_q_add(b->angular_acceleration, gp2_q_mul(b->torque, b->inverse_inertia));
        b->angular_velocity = gp2_q_add(b->angular_velocity, gp2_q_mul(angular_a, h));
    }

    if (b->linear_damping > (gp2_q)0) {
        d = gp2_q_mul(b->linear_damping, h);
        denom = gp2_q_add(GP2_Q_ONE, d);
        f = gp2_q_div(GP2_Q_ONE, denom);
        b->velocity = gp2_v2_scale(b->velocity, f);
    }

    if (b->dry_friction > (gp2_q)0 && b->type == GP2_BODY_DYNAMIC) {
        speed = gp2_v2_len(b->velocity);
        drop = gp2_q_mul(b->dry_friction, h);
        if (speed <= drop) {
            b->velocity = gp2_v2_zero();
        } else {
            keep = gp2_q_div(gp2_q_sub(speed, drop), speed);
            b->velocity = gp2_v2_scale(b->velocity, keep);
        }
    }

    if (b->max_speed > (gp2_q)0 && b->max_speed != GP2_NO_LIMIT) {
        b->velocity = gp2_v2_clamp_len(b->velocity, b->max_speed);
    }

    if (b->max_fall_speed > (gp2_q)0 && b->max_fall_speed != GP2_NO_LIMIT) {
        if (b->velocity.y > b->max_fall_speed) {
            b->velocity.y = b->max_fall_speed;
        }
    }

    if (b->angular_damping > (gp2_q)0) {
        d = gp2_q_mul(b->angular_damping, h);
        denom = gp2_q_add(GP2_Q_ONE, d);
        f = gp2_q_div(GP2_Q_ONE, denom);
        b->angular_velocity = gp2_q_mul(b->angular_velocity, f);
    }

    dp = gp2_v2_scale(b->velocity, h);
    b->position = gp2_v2_add(b->position, dp);
    b->angle = gp2_q_add(b->angle, gp2_q_mul(b->angular_velocity, h));
}

static void gp2_update_velocity_from_projection(gp2_body *b, gp2_q h)
{
    gp2_vec2 delta;
    gp2_q inv_h;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }
    if (b->type == GP2_BODY_STATIC) {
        return;
    }

    inv_h = gp2_q_div(GP2_Q_ONE, h);
    delta = gp2_v2_sub(b->position, b->step_position);
    b->velocity = gp2_v2_scale(delta, inv_h);
    b->angular_velocity = gp2_q_mul(gp2_q_sub(b->angle, b->step_angle), inv_h);
}

gp2_q gp2_qi(gp2_i32 whole)
{
    if (whole > (gp2_i32)32767) {
        return GP2_Q_MAX;
    }
    if (whole < (gp2_i32)-32768) {
        return GP2_Q_MIN;
    }
    return (gp2_q)(whole << GP2_Q_SHIFT);
}

gp2_q gp2_qr(gp2_i32 numerator, gp2_i32 denominator)
{
    gp2_u32 un;
    gp2_u32 ud;
    gp2_u32 mag;
    int negative;

    if (denominator == (gp2_i32)0) {
        return numerator >= (gp2_i32)0 ? GP2_Q_MAX : GP2_Q_MIN;
    }
    negative = ((numerator < (gp2_i32)0) != (denominator < (gp2_i32)0));
    un = gp2_abs_to_u32(numerator);
    ud = gp2_abs_to_u32(denominator);
    mag = gp2_udiv_fixed_mag(un, ud, negative);
    return gp2_i32_from_mag(mag, negative);
}

gp2_q gp2_q_abs(gp2_q a)
{
    if (a == GP2_Q_MIN) {
        return GP2_Q_MAX;
    }
    return a < (gp2_q)0 ? (gp2_q)-a : a;
}

gp2_q gp2_q_clamp(gp2_q v, gp2_q lo, gp2_q hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

gp2_q gp2_q_add(gp2_q a, gp2_q b)
{
    if (b > (gp2_q)0 && a > (gp2_q)(GP2_Q_MAX - b)) {
        return GP2_Q_MAX;
    }
    if (b < (gp2_q)0 && a < (gp2_q)(GP2_Q_MIN - b)) {
        return GP2_Q_MIN;
    }
    return (gp2_q)(a + b);
}

gp2_q gp2_q_sub(gp2_q a, gp2_q b)
{
    gp2_q r;

    if (b == GP2_Q_MIN) {
        if (a > (gp2_q)0) {
            return GP2_Q_MAX;
        }
        r = gp2_q_add(a, GP2_Q_MAX);
        return gp2_q_add(r, (gp2_q)1);
    }
    return gp2_q_add(a, (gp2_q)-b);
}

gp2_q gp2_q_mul(gp2_q a, gp2_q b)
{
    gp2_u32 ua;
    gp2_u32 ub;
    gp2_u32 hi;
    gp2_u32 lo;
    gp2_u32 mag;
    int negative;

    if (a == (gp2_q)0 || b == (gp2_q)0) {
        return (gp2_q)0;
    }

    negative = ((a < (gp2_q)0) != (b < (gp2_q)0));
    ua = gp2_abs_to_u32(a);
    ub = gp2_abs_to_u32(b);
    gp2_umul32(ua, ub, &hi, &lo);

    if (!negative && hi > (gp2_u32)32767u) {
        return GP2_Q_MAX;
    }
    if (negative && hi > (gp2_u32)32768u) {
        return GP2_Q_MIN;
    }

    mag = (hi << 16) | (lo >> 16);
    if (!negative && mag > GP2_U32_POSMAX) {
        mag = GP2_U32_POSMAX;
    }
    if (negative && mag > GP2_U32_SIGN) {
        mag = GP2_U32_SIGN;
    }
    return gp2_i32_from_mag(mag, negative);
}

gp2_q gp2_q_div(gp2_q a, gp2_q b)
{
    gp2_u32 ua;
    gp2_u32 ub;
    gp2_u32 mag;
    int negative;

    if (b == (gp2_q)0) {
        return a >= (gp2_q)0 ? GP2_Q_MAX : GP2_Q_MIN;
    }
    if (a == (gp2_q)0) {
        return (gp2_q)0;
    }
    negative = ((a < (gp2_q)0) != (b < (gp2_q)0));
    ua = gp2_abs_to_u32(a);
    ub = gp2_abs_to_u32(b);
    mag = gp2_udiv_fixed_mag(ua, ub, negative);
    return gp2_i32_from_mag(mag, negative);
}

gp2_q gp2_q_sqrt(gp2_q x)
{
    gp2_q r;
    gp2_q d;
    int i;

    if (x <= (gp2_q)0) {
        return (gp2_q)0;
    }
    r = x < GP2_Q_ONE ? GP2_Q_ONE : x;
    for (i = 0; i < 18; ++i) {
        d = gp2_q_div(x, r);
        r = gp2_half_positive_sum(r, d);
        if (r <= (gp2_q)0) {
            return (gp2_q)0;
        }
    }
    return r;
}

gp2_q gp2_q_lerp(gp2_q a, gp2_q b, gp2_q t)
{
    return gp2_q_add(a, gp2_q_mul(gp2_q_sub(b, a), t));
}

gp2_vec2 gp2_v2(gp2_q x, gp2_q y)
{
    gp2_vec2 v;
    v.x = x;
    v.y = y;
    return v;
}

gp2_vec2 gp2_v2_zero(void)
{
    return gp2_v2((gp2_q)0, (gp2_q)0);
}

gp2_vec2 gp2_v2_add(gp2_vec2 a, gp2_vec2 b)
{
    gp2_vec2 r;
    r.x = gp2_q_add(a.x, b.x);
    r.y = gp2_q_add(a.y, b.y);
    return r;
}

gp2_vec2 gp2_v2_sub(gp2_vec2 a, gp2_vec2 b)
{
    gp2_vec2 r;
    r.x = gp2_q_sub(a.x, b.x);
    r.y = gp2_q_sub(a.y, b.y);
    return r;
}

gp2_vec2 gp2_v2_scale(gp2_vec2 v, gp2_q s)
{
    gp2_vec2 r;
    r.x = gp2_q_mul(v.x, s);
    r.y = gp2_q_mul(v.y, s);
    return r;
}

gp2_q gp2_v2_dot(gp2_vec2 a, gp2_vec2 b)
{
    return gp2_q_add(gp2_q_mul(a.x, b.x), gp2_q_mul(a.y, b.y));
}

gp2_q gp2_v2_len2(gp2_vec2 v)
{
    return gp2_v2_dot(v, v);
}

gp2_q gp2_v2_len(gp2_vec2 v)
{
    gp2_q ax;
    gp2_q ay;
    gp2_q m;
    gp2_q sx;
    gp2_q sy;
    gp2_q inner;

    ax = gp2_q_abs(v.x);
    ay = gp2_q_abs(v.y);
    m = ax > ay ? ax : ay;
    if (m <= (gp2_q)0) {
        return (gp2_q)0;
    }
    sx = gp2_q_div(ax, m);
    sy = gp2_q_div(ay, m);
    inner = gp2_q_add(gp2_q_mul(sx, sx), gp2_q_mul(sy, sy));
    return gp2_q_mul(m, gp2_q_sqrt(inner));
}

gp2_vec2 gp2_v2_norm(gp2_vec2 v)
{
    gp2_q l;
    l = gp2_v2_len(v);
    if (l <= (gp2_q)0) {
        return gp2_v2_zero();
    }
    return gp2_v2_scale(v, gp2_q_div(GP2_Q_ONE, l));
}

gp2_vec2 gp2_v2_clamp_len(gp2_vec2 v, gp2_q max_len)
{
    gp2_q l;
    gp2_q s;

    if (max_len <= (gp2_q)0 || max_len == GP2_NO_LIMIT) {
        return v;
    }
    l = gp2_v2_len(v);
    if (l <= max_len || l <= (gp2_q)0) {
        return v;
    }
    s = gp2_q_div(max_len, l);
    return gp2_v2_scale(v, s);
}

gp2_vec2 gp2_v2_lerp(gp2_vec2 a, gp2_vec2 b, gp2_q t)
{
    gp2_vec2 r;
    r.x = gp2_q_lerp(a.x, b.x, t);
    r.y = gp2_q_lerp(a.y, b.y, t);
    return r;
}

gp2_body_def gp2_body_def_make(void)
{
    gp2_body_def d;
    d.type = GP2_BODY_DYNAMIC;
    d.position = gp2_v2_zero();
    d.velocity = gp2_v2_zero();
    d.angle = GP2_Q_ZERO;
    d.angular_velocity = GP2_Q_ZERO;
    d.mass = GP2_Q_ONE;
    d.inertia = GP2_Q_ONE;
    d.gravity_scale = GP2_Q_ONE;
    d.linear_damping = GP2_Q_ZERO;
    d.angular_damping = GP2_Q_ZERO;
    d.dry_friction = GP2_Q_ZERO;
    d.max_speed = GP2_NO_LIMIT;
    d.max_fall_speed = GP2_NO_LIMIT;
    d.user = (void *)0;
    return d;
}

gp2_spring_def gp2_spring_def_make(void)
{
    gp2_spring_def d;
    d.a = GP2_ANCHOR_WORLD;
    d.b = GP2_ANCHOR_WORLD;
    d.offset_a = gp2_v2_zero();
    d.offset_b = gp2_v2_zero();
    d.rest_length = GP2_Q_ZERO;
    d.stiffness = gp2_qi(30);
    d.damping = gp2_qi(4);
    d.max_force = GP2_NO_LIMIT;
    return d;
}

gp2_distance_def gp2_distance_def_make(void)
{
    gp2_distance_def d;
    d.a = GP2_ANCHOR_WORLD;
    d.b = GP2_ANCHOR_WORLD;
    d.offset_a = gp2_v2_zero();
    d.offset_b = gp2_v2_zero();
    d.rest_length = GP2_Q_ZERO;
    d.stiffness = GP2_Q_ONE;
    return d;
}

gp2_jump_desc gp2_jump_desc_make(void)
{
    gp2_jump_desc d;
    d.jump_speed = gp2_qi(420);
    d.coyote_time = gp2_qr(8, 100);
    d.buffer_time = gp2_qr(10, 100);
    d.release_cut = gp2_qr(55, 100);
    d.up_gravity_scale = gp2_qr(75, 100);
    d.down_gravity_scale = gp2_qr(160, 100);
    d.max_fall_speed = gp2_qi(900);
    return d;
}

void gp2_world_init(gp2_world *w,
                    gp2_body *bodies, int body_capacity,
                    gp2_spring *springs, int spring_capacity,
                    gp2_distance *distances, int distance_capacity)
{
    if (w == (gp2_world *)0) {
        return;
    }
    w->bodies = bodies;
    w->body_capacity = body_capacity;
    w->springs = springs;
    w->spring_capacity = spring_capacity;
    w->distances = distances;
    w->distance_capacity = distance_capacity;
    w->gravity = gp2_v2((gp2_q)0, gp2_qi(980));
    w->wind_acceleration = gp2_v2_zero();
    w->fixed_dt = gp2_qr(1, 60);
    w->substeps = 1;
    w->constraint_iterations = 4;
    w->flags = GP2_AUTO_CLEAR;
    gp2_world_clear(w);
}

void gp2_world_clear(gp2_world *w)
{
    int i;
    if (w == (gp2_world *)0) {
        return;
    }
    if (w->bodies != (gp2_body *)0) {
        for (i = 0; i < w->body_capacity; ++i) {
            w->bodies[i].active = GP2_FALSE;
        }
    }
    if (w->springs != (gp2_spring *)0) {
        for (i = 0; i < w->spring_capacity; ++i) {
            w->springs[i].active = GP2_FALSE;
        }
    }
    if (w->distances != (gp2_distance *)0) {
        for (i = 0; i < w->distance_capacity; ++i) {
            w->distances[i].active = GP2_FALSE;
        }
    }
}

int gp2_world_add_body(gp2_world *w, const gp2_body_def *def)
{
    int i;
    gp2_body_def local_def;
    gp2_body *b;

    if (w == (gp2_world *)0 || w->bodies == (gp2_body *)0) {
        return GP2_ERR_BAD;
    }

    local_def = def != (const gp2_body_def *)0 ? *def : gp2_body_def_make();

    for (i = 0; i < w->body_capacity; ++i) {
        if (!w->bodies[i].active) {
            b = &w->bodies[i];
            b->active = GP2_TRUE;
            b->type = local_def.type;
            b->position = local_def.position;
            b->previous_position = local_def.position;
            b->step_position = local_def.position;
            b->velocity = local_def.velocity;
            b->force = gp2_v2_zero();
            b->acceleration = gp2_v2_zero();
            b->angle = local_def.angle;
            b->previous_angle = local_def.angle;
            b->step_angle = local_def.angle;
            b->angular_velocity = local_def.angular_velocity;
            b->torque = GP2_Q_ZERO;
            b->angular_acceleration = GP2_Q_ZERO;
            b->gravity_scale = local_def.gravity_scale;
            b->linear_damping = local_def.linear_damping;
            b->angular_damping = local_def.angular_damping;
            b->dry_friction = local_def.dry_friction;
            b->max_speed = local_def.max_speed;
            b->max_fall_speed = local_def.max_fall_speed;
            b->user = local_def.user;
            gp2_body_set_mass(b, local_def.mass);
            gp2_body_set_inertia(b, local_def.inertia);
            return i;
        }
    }
    return GP2_ERR_FULL;
}

int gp2_world_add_spring(gp2_world *w, const gp2_spring_def *def)
{
    int i;
    gp2_spring_def d;

    if (w == (gp2_world *)0 || w->springs == (gp2_spring *)0 || def == (const gp2_spring_def *)0) {
        return GP2_ERR_BAD;
    }
    d = *def;
    for (i = 0; i < w->spring_capacity; ++i) {
        if (!w->springs[i].active) {
            w->springs[i].active = GP2_TRUE;
            w->springs[i].a = d.a;
            w->springs[i].b = d.b;
            w->springs[i].offset_a = d.offset_a;
            w->springs[i].offset_b = d.offset_b;
            w->springs[i].rest_length = d.rest_length;
            w->springs[i].stiffness = d.stiffness;
            w->springs[i].damping = d.damping;
            w->springs[i].max_force = d.max_force;
            return i;
        }
    }
    return GP2_ERR_FULL;
}

int gp2_world_add_distance(gp2_world *w, const gp2_distance_def *def)
{
    int i;
    gp2_distance_def d;

    if (w == (gp2_world *)0 || w->distances == (gp2_distance *)0 || def == (const gp2_distance_def *)0) {
        return GP2_ERR_BAD;
    }
    d = *def;
    for (i = 0; i < w->distance_capacity; ++i) {
        if (!w->distances[i].active) {
            w->distances[i].active = GP2_TRUE;
            w->distances[i].a = d.a;
            w->distances[i].b = d.b;
            w->distances[i].offset_a = d.offset_a;
            w->distances[i].offset_b = d.offset_b;
            w->distances[i].rest_length = d.rest_length;
            w->distances[i].stiffness = d.stiffness;
            return i;
        }
    }
    return GP2_ERR_FULL;
}

void gp2_world_remove_body(gp2_world *w, int id)
{
    int i;
    if (!gp2_valid_body(w, id)) {
        return;
    }
    w->bodies[id].active = GP2_FALSE;
    if (w->springs != (gp2_spring *)0) {
        for (i = 0; i < w->spring_capacity; ++i) {
            if (w->springs[i].active && (w->springs[i].a == id || w->springs[i].b == id)) {
                w->springs[i].active = GP2_FALSE;
            }
        }
    }
    if (w->distances != (gp2_distance *)0) {
        for (i = 0; i < w->distance_capacity; ++i) {
            if (w->distances[i].active && (w->distances[i].a == id || w->distances[i].b == id)) {
                w->distances[i].active = GP2_FALSE;
            }
        }
    }
}

void gp2_world_remove_spring(gp2_world *w, int id)
{
    if (w == (gp2_world *)0 || w->springs == (gp2_spring *)0) {
        return;
    }
    if (id >= 0 && id < w->spring_capacity) {
        w->springs[id].active = GP2_FALSE;
    }
}

void gp2_world_remove_distance(gp2_world *w, int id)
{
    if (w == (gp2_world *)0 || w->distances == (gp2_distance *)0) {
        return;
    }
    if (id >= 0 && id < w->distance_capacity) {
        w->distances[id].active = GP2_FALSE;
    }
}

gp2_body *gp2_world_body(gp2_world *w, int id)
{
    if (!gp2_valid_body(w, id)) {
        return (gp2_body *)0;
    }
    return &w->bodies[id];
}

gp2_spring *gp2_world_spring(gp2_world *w, int id)
{
    if (w == (gp2_world *)0 || w->springs == (gp2_spring *)0) {
        return (gp2_spring *)0;
    }
    if (id < 0 || id >= w->spring_capacity || !w->springs[id].active) {
        return (gp2_spring *)0;
    }
    return &w->springs[id];
}

gp2_distance *gp2_world_distance(gp2_world *w, int id)
{
    if (w == (gp2_world *)0 || w->distances == (gp2_distance *)0) {
        return (gp2_distance *)0;
    }
    if (id < 0 || id >= w->distance_capacity || !w->distances[id].active) {
        return (gp2_distance *)0;
    }
    return &w->distances[id];
}

void gp2_body_set_mass(gp2_body *b, gp2_q mass)
{
    if (b == (gp2_body *)0) {
        return;
    }
    if (mass <= (gp2_q)0 || b->type != GP2_BODY_DYNAMIC) {
        b->mass = GP2_Q_ZERO;
        b->inverse_mass = GP2_Q_ZERO;
        return;
    }
    b->mass = mass;
    b->inverse_mass = gp2_q_div(GP2_Q_ONE, mass);
}

void gp2_body_set_inertia(gp2_body *b, gp2_q inertia)
{
    if (b == (gp2_body *)0) {
        return;
    }
    if (inertia <= (gp2_q)0 || b->type != GP2_BODY_DYNAMIC) {
        b->inertia = GP2_Q_ZERO;
        b->inverse_inertia = GP2_Q_ZERO;
        return;
    }
    b->inertia = inertia;
    b->inverse_inertia = gp2_q_div(GP2_Q_ONE, inertia);
}

void gp2_body_add_force(gp2_body *b, gp2_vec2 f)
{
    if (b == (gp2_body *)0 || !b->active || b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    b->force = gp2_v2_add(b->force, f);
}

void gp2_body_add_acceleration(gp2_body *b, gp2_vec2 a)
{
    if (b == (gp2_body *)0 || !b->active || b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    b->acceleration = gp2_v2_add(b->acceleration, a);
}

void gp2_body_add_impulse(gp2_body *b, gp2_vec2 impulse)
{
    gp2_vec2 dv;
    if (b == (gp2_body *)0 || !b->active || b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    dv = gp2_v2_scale(impulse, b->inverse_mass);
    b->velocity = gp2_v2_add(b->velocity, dv);
}

void gp2_body_add_torque(gp2_body *b, gp2_q torque)
{
    if (b == (gp2_body *)0 || !b->active || b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    b->torque = gp2_q_add(b->torque, torque);
}

void gp2_body_add_angular_impulse(gp2_body *b, gp2_q impulse)
{
    if (b == (gp2_body *)0 || !b->active || b->type != GP2_BODY_DYNAMIC) {
        return;
    }
    b->angular_velocity = gp2_q_add(b->angular_velocity, gp2_q_mul(impulse, b->inverse_inertia));
}

void gp2_body_clear_forces(gp2_body *b)
{
    if (b == (gp2_body *)0) {
        return;
    }
    b->force = gp2_v2_zero();
    b->acceleration = gp2_v2_zero();
    b->torque = GP2_Q_ZERO;
    b->angular_acceleration = GP2_Q_ZERO;
}

void gp2_body_stop(gp2_body *b)
{
    if (b == (gp2_body *)0) {
        return;
    }
    b->velocity = gp2_v2_zero();
    b->angular_velocity = GP2_Q_ZERO;
}

void gp2_drive_velocity(gp2_body *b, gp2_vec2 target_velocity, gp2_q acceleration, gp2_q dt)
{
    gp2_vec2 delta;
    gp2_q max_delta;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }
    delta = gp2_v2_sub(target_velocity, b->velocity);
    max_delta = gp2_q_mul(acceleration, dt);
    delta = gp2_v2_clamp_len(delta, max_delta);
    b->velocity = gp2_v2_add(b->velocity, delta);
}

void gp2_move_input(gp2_body *b, gp2_vec2 input, gp2_q max_speed, gp2_q acceleration, gp2_q dt)
{
    gp2_vec2 dir;
    gp2_vec2 target;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }
    dir = gp2_v2_clamp_len(input, GP2_Q_ONE);
    target = gp2_v2_scale(dir, max_speed);
    gp2_drive_velocity(b, target, acceleration, dt);
}

void gp2_flight_input(gp2_body *b, gp2_vec2 input, gp2_q thrust, gp2_q max_speed, gp2_q dt)
{
    gp2_vec2 dir;
    gp2_vec2 impulse;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }
    dir = gp2_v2_clamp_len(input, GP2_Q_ONE);
    impulse = gp2_v2_scale(dir, gp2_q_mul(thrust, dt));
    b->velocity = gp2_v2_add(b->velocity, impulse);
    b->velocity = gp2_v2_clamp_len(b->velocity, max_speed);
}

void gp2_seek_position(gp2_body *b, gp2_vec2 target, gp2_q max_speed, gp2_q acceleration, gp2_q slow_radius, gp2_q dt)
{
    gp2_vec2 to;
    gp2_vec2 dir;
    gp2_vec2 desired;
    gp2_q dist;
    gp2_q speed;

    if (b == (gp2_body *)0 || !b->active) {
        return;
    }
    to = gp2_v2_sub(target, b->position);
    dist = gp2_v2_len(to);
    if (dist <= (gp2_q)0) {
        gp2_drive_velocity(b, gp2_v2_zero(), acceleration, dt);
        return;
    }
    dir = gp2_v2_scale(to, gp2_q_div(GP2_Q_ONE, dist));
    speed = max_speed;
    if (slow_radius > (gp2_q)0 && dist < slow_radius) {
        speed = gp2_q_mul(max_speed, gp2_q_div(dist, slow_radius));
    }
    desired = gp2_v2_scale(dir, speed);
    gp2_drive_velocity(b, desired, acceleration, dt);
}

void gp2_jump_init(gp2_jump_state *s)
{
    if (s == (gp2_jump_state *)0) {
        return;
    }
    s->coyote_left = GP2_Q_ZERO;
    s->buffer_left = GP2_Q_ZERO;
    s->was_down = GP2_FALSE;
    s->jumping = GP2_FALSE;
}

void gp2_jump_update(gp2_jump_state *s, gp2_body *b, const gp2_jump_desc *d,
                     gp2_q dt, int grounded, int jump_down, int jump_held)
{
    int pressed;

    if (s == (gp2_jump_state *)0 || b == (gp2_body *)0 || d == (const gp2_jump_desc *)0) {
        return;
    }

    pressed = jump_down && !s->was_down;
    s->was_down = jump_down ? GP2_TRUE : GP2_FALSE;

    if (grounded) {
        s->coyote_left = d->coyote_time;
        s->jumping = GP2_FALSE;
    } else {
        s->coyote_left = gp2_q_sub(s->coyote_left, dt);
        if (s->coyote_left < (gp2_q)0) {
            s->coyote_left = GP2_Q_ZERO;
        }
    }

    if (pressed) {
        s->buffer_left = d->buffer_time;
    } else {
        s->buffer_left = gp2_q_sub(s->buffer_left, dt);
        if (s->buffer_left < (gp2_q)0) {
            s->buffer_left = GP2_Q_ZERO;
        }
    }

    if (s->buffer_left > (gp2_q)0 && s->coyote_left > (gp2_q)0) {
        b->velocity.y = (gp2_q)-d->jump_speed;
        s->buffer_left = GP2_Q_ZERO;
        s->coyote_left = GP2_Q_ZERO;
        s->jumping = GP2_TRUE;
    }

    if (!jump_held && b->velocity.y < (gp2_q)0 && d->release_cut >= (gp2_q)0 && d->release_cut < GP2_Q_ONE) {
        b->velocity.y = gp2_q_mul(b->velocity.y, d->release_cut);
    }

    if (b->velocity.y < (gp2_q)0 && jump_held) {
        b->gravity_scale = d->up_gravity_scale;
    } else {
        b->gravity_scale = d->down_gravity_scale;
    }
    b->max_fall_speed = d->max_fall_speed;
}

void gp2_world_step(gp2_world *w, gp2_q dt)
{
    gp2_q h;
    int substeps;
    int s;
    int i;
    int it;

    if (w == (gp2_world *)0 || w->bodies == (gp2_body *)0) {
        return;
    }
    if (dt <= (gp2_q)0) {
        return;
    }

    for (i = 0; i < w->body_capacity; ++i) {
        if (w->bodies[i].active) {
            w->bodies[i].previous_position = w->bodies[i].position;
            w->bodies[i].previous_angle = w->bodies[i].angle;
        }
    }

    substeps = w->substeps <= 0 ? 1 : w->substeps;
    h = gp2_q_div(dt, gp2_qi(substeps));

    for (s = 0; s < substeps; ++s) {
        if (w->springs != (gp2_spring *)0) {
            for (i = 0; i < w->spring_capacity; ++i) {
                gp2_apply_spring(w, &w->springs[i], h);
            }
        }

        for (i = 0; i < w->body_capacity; ++i) {
            gp2_integrate_body(w, &w->bodies[i], h);
        }

        if (w->distances != (gp2_distance *)0) {
            for (it = 0; it < w->constraint_iterations; ++it) {
                for (i = 0; i < w->distance_capacity; ++i) {
                    gp2_project_distance(w, &w->distances[i]);
                }
            }
        }

        for (i = 0; i < w->body_capacity; ++i) {
            gp2_update_velocity_from_projection(&w->bodies[i], h);
        }
    }

    if ((w->flags & GP2_AUTO_CLEAR) != 0u) {
        for (i = 0; i < w->body_capacity; ++i) {
            if (w->bodies[i].active) {
                gp2_body_clear_forces(&w->bodies[i]);
            }
        }
    }
}

void gp2_world_step_fixed(gp2_world *w)
{
    if (w == (gp2_world *)0) {
        return;
    }
    gp2_world_step(w, w->fixed_dt);
}

gp2_vec2 gp2_body_render_position(const gp2_body *b, gp2_q alpha)
{
    if (b == (const gp2_body *)0) {
        return gp2_v2_zero();
    }
    return gp2_v2_lerp(b->previous_position, b->position, alpha);
}

gp2_q gp2_body_render_angle(const gp2_body *b, gp2_q alpha)
{
    if (b == (const gp2_body *)0) {
        return GP2_Q_ZERO;
    }
    return gp2_q_lerp(b->previous_angle, b->angle, alpha);
}
