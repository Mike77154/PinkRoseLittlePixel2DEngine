#ifndef GK89_GENERAL_H
#define GK89_GENERAL_H

#include "gk89_core.h"

/* Short, engine-neutral API: meet/hit/touch/is/can/move/vel/solid. */

#define gk_meet(w,self,x,y,obj) gk89_meet_at((w),(self),(x),(y),(obj))
#define gk_hit(w,self,x,y,obj) gk89_hit_at((w),(self),(x),(y),(obj))
#define gk_hit_list(w,self,x,y,obj,list) gk89_hit_list_at((w),(self),(x),(y),(obj),(list))
#define gk_meet_solid(w,self,x,y) gk89_meet_at((w),(self),(x),(y),GK89_TARGET_SOLID)
#define gk_hit_solid(w,self,x,y) gk89_hit_at((w),(self),(x),(y),GK89_TARGET_SOLID)
#define gk_meet_any(w,self,x,y) gk89_meet_at((w),(self),(x),(y),GK89_TARGET_ANY)
#define gk_hit_any(w,self,x,y) gk89_hit_at((w),(self),(x),(y),GK89_TARGET_ANY)
#define gk_meet_tag(w,self,x,y,tag) gk89_meet_tag_at((w),(self),(x),(y),(tag))
#define gk_hit_tag(w,self,x,y,tag) gk89_hit_tag_at((w),(self),(x),(y),(tag))
#define gk_meet_family(w,self,x,y,fam) gk89_meet_family_at((w),(self),(x),(y),(fam))
#define gk_hit_family(w,self,x,y,fam) gk89_hit_family_at((w),(self),(x),(y),(fam))
#define gk_meet_layer(w,self,x,y,layer) gk89_meet_layer_at((w),(self),(x),(y),(layer))
#define gk_hit_layer(w,self,x,y,layer) gk89_hit_layer_at((w),(self),(x),(y),(layer))
#define gk_free(w,self,x,y) (!gk89_meet_at((w),(self),(x),(y),GK89_TARGET_SOLID))
#define gk_empty(w,self,x,y) (!gk89_meet_at((w),(self),(x),(y),GK89_TARGET_ANY))

#define gk_point_meet(w,x,y,obj) gk89_meet_point((w),GK89_ID_NONE,(x),(y),(obj))
#define gk_point_hit(w,x,y,obj) gk89_hit_point((w),GK89_ID_NONE,(x),(y),(obj))
#define gk_area_rect(w,r,obj) gk89_hit_rect((w),GK89_ID_NONE,(r),(obj))
#define gk_area_circle(w,cx,cy,rad,obj) gk89_hit_circle((w),GK89_ID_NONE,(cx),(cy),(rad),(obj))
#define gk_area_line(w,x1,y1,x2,y2,obj) gk89_hit_line((w),GK89_ID_NONE,(x1),(y1),(x2),(y2),(obj))
#define gk_ray(w,self,x1,y1,x2,y2,obj,out) gk89_ray_cast((w),(self),(x1),(y1),(x2),(y2),(obj),(out))

#define gk_touch(w,self,obj) gk89_touch((w),(self),(obj))
#define gk_touch_solid(w,self) gk89_touch((w),(self),GK89_TARGET_SOLID)
#define gk_touch_tag(w,self,tag) gk89_touch_tag((w),(self),(tag))
#define gk_touch_floor(w,self) gk89_is_on_floor((w),(self))
#define gk_touch_wall(w,self) gk89_is_by_wall((w),(self))
#define gk_touch_wall_left(w,self) gk89_is_by_wall_left((w),(self))
#define gk_touch_wall_right(w,self) gk89_is_by_wall_right((w),(self))
#define gk_touch_ceiling(w,self) gk89_is_under_ceiling((w),(self))
#define gk_touch_jumpthru(w,self) gk89_is_on_jumpthru((w),(self))
#define gk_touch_slope(w,self) gk89_is_on_slope((w),(self))

#define gk_is_on_floor(w,self) gk89_is_on_floor((w),(self))
#define gk_is_by_wall(w,self) gk89_is_by_wall((w),(self))
#define gk_is_by_wall_left(w,self) gk89_is_by_wall_left((w),(self))
#define gk_is_by_wall_right(w,self) gk89_is_by_wall_right((w),(self))
#define gk_is_under_ceiling(w,self) gk89_is_under_ceiling((w),(self))
#define gk_is_moving(w,self) gk89_is_moving((w),(self))
#define gk_is_stopped(w,self) gk89_is_stopped((w),(self))
#define gk_is_jumping(w,self) gk89_is_jumping((w),(self))
#define gk_is_falling(w,self) gk89_is_falling((w),(self))
#define gk_is_rising(w,self) gk89_is_rising((w),(self))
#define gk_is_airborne(w,self) gk89_is_airborne((w),(self))
#define gk_is_landing(w,self) gk89_is_landing((w),(self))

#define gk_can_move(w,self,dx,dy) gk89_can_move((w),(self),(dx),(dy))
#define gk_can_move_against(w,self,dx,dy,obj) gk89_can_move_against((w),(self),(dx),(dy),(obj))
#define gk_can_move_to(w,self,x,y) gk89_can_move_to((w),(self),(x),(y))
#define gk_can_move_dir(w,self,dir,dist) gk89_can_move_dir((w),(self),(dir),(dist))

#define gk_move(w,self,dx,dy) gk89_move((w),(self),(dx),(dy))
#define gk_move_to(w,self,x,y) gk89_move_to((w),(self),(x),(y))
#define gk_move_slide(w,self,dx,dy,obj) gk89_move_slide((w),(self),(dx),(dy),(obj))
#define gk_move_slide_solid(w,self,dx,dy) gk89_move_slide_solid((w),(self),(dx),(dy))
#define gk_move_contact(w,self,dx,dy,obj) gk89_move_contact_vec((w),(self),(dx),(dy),(obj))
#define gk_move_contact_solid(w,self,dx,dy) gk89_move_contact_vec_solid((w),(self),(dx),(dy))
#define gk_move_bounce(w,self,obj,adv) gk89_move_bounce((w),(self),(obj),(adv))
#define gk_move_bounce_solid(w,self,adv) gk89_move_bounce_solid((w),(self),(adv))
#define gk_move_pushout(w,self,obj) gk89_move_pushout((w),(self),GK89_PUSH_NEAREST,GK89_DEFAULT_PUSHOUT_STEPS,(obj))
#define gk_move_pushout_solid(w,self) gk89_move_pushout_solid((w),(self),GK89_PUSH_NEAREST,GK89_DEFAULT_PUSHOUT_STEPS)
#define gk_step(w,dt) gk89_world_step((w),(dt))

#define gk_vel_set(w,self,vx,vy) gk89_obj_set_vel((w),(self),(vx),(vy))
#define gk_vel_add(w,self,vx,vy) gk89_obj_add_vel((w),(self),(vx),(vy))
#define gk_vel_stop(w,self) gk89_obj_stop((w),(self))
#define gk_solid_set(w,self,on) gk89_obj_set_flag((w),(self),GK89_FLAG_SOLID,(on))
#define gk_solid(w,self) gk89_obj_has_flag((w),(self),GK89_FLAG_SOLID)

#endif
