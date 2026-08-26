#ifndef GK89_SCRIPT_H
#define GK89_SCRIPT_H

#include "gk89.h"

/*
    Optional shortnames for embedders that want tiny script-facing wrappers.
    They are disabled unless GK89_ENABLE_SHORT_NAMES is defined before including
    this header, to avoid polluting host engine namespaces.

    All names are explicit C macros: pass world and self, because C has no
    implicit GameMaker-style self context.
*/

#ifdef GK89_ENABLE_SHORT_NAMES

#define meet(w,self,x,y,obj) gk_meet((w),(self),(x),(y),(obj))
#define hit(w,self,x,y,obj) gk_hit((w),(self),(x),(y),(obj))
#define meet_solid(w,self,x,y) gk_meet_solid((w),(self),(x),(y))
#define hit_solid(w,self,x,y) gk_hit_solid((w),(self),(x),(y))
#define touch(w,self,obj) gk_touch((w),(self),(obj))
#define touch_solid(w,self) gk_touch_solid((w),(self))
#define is_on_floor(w,self) gk_is_on_floor((w),(self))
#define is_by_wall(w,self) gk_is_by_wall((w),(self))
#define is_by_wall_left(w,self) gk_is_by_wall_left((w),(self))
#define is_by_wall_right(w,self) gk_is_by_wall_right((w),(self))
#define is_under_ceiling(w,self) gk_is_under_ceiling((w),(self))
#define is_jumping(w,self) gk_is_jumping((w),(self))
#define is_falling(w,self) gk_is_falling((w),(self))
#define is_moving(w,self) gk_is_moving((w),(self))
#define can_move(w,self,dx,dy) gk_can_move((w),(self),(dx),(dy))
#define move_slide_solid(w,self,dx,dy) gk_move_slide_solid((w),(self),(dx),(dy))

#define place_meeting(w,self,x,y,obj) gk_gm_place_meeting((w),(self),(x),(y),(obj))
#define place_empty(w,self,x,y,obj) gk_gm_place_empty((w),(self),(x),(y),(obj))
#define place_free(w,self,x,y) gk_gm_place_free((w),(self),(x),(y))
#define instance_place(w,self,x,y,obj) gk_gm_instance_place((w),(self),(x),(y),(obj))
#define position_meeting(w,x,y,obj) gk_gm_position_meeting((w),(x),(y),(obj))
#define collision_rectangle(w,x1,y1,x2,y2,obj,prec,notme,self) gk_gm_collision_rectangle((w),(x1),(y1),(x2),(y2),(obj),(prec),(notme),(self))
#define collision_circle(w,x,y,r,obj,prec,notme,self) gk_gm_collision_circle((w),(x),(y),(r),(obj),(prec),(notme),(self))
#define collision_line(w,x1,y1,x2,y2,obj,prec,notme,self) gk_gm_collision_line((w),(x1),(y1),(x2),(y2),(obj),(prec),(notme),(self))

#define c3_is_on_floor(w,self) gk_c3_platform_is_on_floor((w),(self))
#define c3_is_by_wall(w,self,side) gk_c3_platform_is_by_wall((w),(self),(side))
#define c3_is_falling(w,self) gk_c3_platform_is_falling((w),(self))
#define c3_is_jumping(w,self) gk_c3_platform_is_jumping((w),(self))
#define c3_is_overlapping(w,self,obj) gk_c3_is_overlapping((w),(self),(obj))
#define c3_is_overlapping_at_offset(w,self,ox,oy,obj) gk_c3_is_overlapping_at_offset((w),(self),(ox),(oy),(obj))

#define key_down(input,button) gk89_input_button((input),(button))
#define key_pressed(input,button) gk89_input_pressed((input),(button))
#define key_released(input,button) gk89_input_released((input),(button))
#define axis(input,which) gk89_input_axis((input),(which))

#endif

#endif
