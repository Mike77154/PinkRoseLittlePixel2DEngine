#include <stdio.h>
#include "hbx.h"

static void print_events(const hbx_world *w)
{
    int i;
    const hbx_event *e;
    for (i = 0; i < hbx_world_event_count(w); ++i)
    {
        e = hbx_world_event_at(w, i);
        if (!e) continue;
        printf("step=%u type=%u a=%u b=%u dx=%d dy=%d\n",
               (unsigned)e->step,
               (unsigned)e->type,
               (unsigned)e->a,
               (unsigned)e->b,
               (int)hbx_fix_to_int_floor(e->dx),
               (int)hbx_fix_to_int_floor(e->dy));
    }
}

int main(void)
{
    hbx_world w;
    hbx_body_desc bd;
    hbx_box_desc xd;
    hbx_handle p1;
    hbx_handle p2;
    hbx_handle push1;
    hbx_handle push2;
    hbx_handle hit1;
    hbx_handle hurt2;
    hbx_pose pose;

    hbx_world_init(&w, 0);

    bd.user_tag = 1U;
    bd.flags = HBX_BODYF_ACTIVE | HBX_BODYF_USE_INTERNAL;
    bd.pose.x = hbx_fix_from_int(0);
    bd.pose.y = hbx_fix_from_int(0);
    bd.pose.sx = HBX_FIX_ONE;
    bd.pose.sy = HBX_FIX_ONE;
    bd.pose.face_x = 1;
    bd.pose.face_y = 1;
    p1 = hbx_body_create(&w, &bd);

    bd.user_tag = 2U;
    bd.pose.x = hbx_fix_from_int(1);
    p2 = hbx_body_create(&w, &bd);

    xd.body = p1;
    xd.role = HBX_ROLE_PUSH;
    xd.hit_mode = HBX_HITMODE_ON_TOUCH;
    xd.cooldown_steps = 0;
    xd.flags = HBX_BOXF_ACTIVE;
    xd.layer_bits = 1U;
    xd.mask_bits = 1U;
    xd.group = 0;
    xd.priority = 0;
    xd.trait_bits = 0xFFFFFFFFU;
    xd.accept_bits = 0xFFFFFFFFU;
    xd.user_tag = 0U;
    xd.local_rect.min_x = hbx_fix_from_int(-1);
    xd.local_rect.min_y = hbx_fix_from_int(-1);
    xd.local_rect.max_x = hbx_fix_from_int(1);
    xd.local_rect.max_y = hbx_fix_from_int(1);
    push1 = hbx_box_create(&w, &xd);

    xd.body = p2;
    push2 = hbx_box_create(&w, &xd);

    xd.body = p1;
    xd.role = HBX_ROLE_HIT;
    xd.layer_bits = 2U;
    xd.mask_bits = 4U;
    xd.trait_bits = 1U;
    xd.local_rect.min_x = hbx_fix_from_int(0);
    xd.local_rect.max_x = hbx_fix_from_int(2);
    hit1 = hbx_box_create(&w, &xd);

    xd.body = p2;
    xd.role = HBX_ROLE_HURT;
    xd.layer_bits = 4U;
    xd.mask_bits = 2U;
    xd.accept_bits = 1U;
    xd.local_rect.min_x = hbx_fix_from_int(-1);
    xd.local_rect.max_x = hbx_fix_from_int(1);
    hurt2 = hbx_box_create(&w, &xd);

    (void)push1; (void)push2; (void)hit1; (void)hurt2;

    hbx_world_step_internal(&w);
    print_events(&w);

    pose.x = hbx_fix_from_int(4);
    pose.y = hbx_fix_from_int(0);
    pose.sx = HBX_FIX_ONE;
    pose.sy = HBX_FIX_ONE;
    pose.face_x = 1;
    pose.face_y = 1;
    hbx_body_set_pose(&w, p2, &pose);

    hbx_world_step_internal(&w);
    print_events(&w);

    return 0;
}
