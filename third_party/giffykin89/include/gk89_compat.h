#ifndef GK89_COMPAT_H
#define GK89_COMPAT_H

#include "gk89_general.h"
#include "gk89_gamemaker.h"
#include "gk89_construct.h"
#include "gk89_probe.h"

/*
    v0.2 compatibility sugar.
    Default API stays prefixed and safe. Define the optional switches below
    before including gk89.h only in translation units where you want aliases.
*/

/* Neutral GK aliases: compact names for tiny scripts. */
#define gk_isonfloor(w,self) gk89_is_on_floor((w),(self))
#define gk_isbywall(w,self) gk89_is_by_wall((w),(self))
#define gk_isbywallleft(w,self) gk89_is_by_wall_left((w),(self))
#define gk_isbywallright(w,self) gk89_is_by_wall_right((w),(self))
#define gk_isunderceiling(w,self) gk89_is_under_ceiling((w),(self))
#define gk_isjumping(w,self) gk89_is_jumping((w),(self))
#define gk_isfalling(w,self) gk89_is_falling((w),(self))
#define gk_place_meeting(w,self,x,y,obj) gk_gm_place_meeting((w),(self),(x),(y),(obj))
#define gk_place_empty(w,self,x,y,obj) gk_gm_place_empty((w),(self),(x),(y),(obj))
#define gk_place_free(w,self,x,y) gk_gm_place_free((w),(self),(x),(y))

/* Construct scripting-flavored names, still prefixed. */
#define gk_c3_isOnFloor(w,id) gk_c3_platform_is_on_floor((w),(id))
#define gk_c3_isByWall(w,id,side) gk_c3_platform_is_by_wall((w),(id),(side))
#define gk_c3_isJumping(w,id) gk_c3_platform_is_jumping((w),(id))
#define gk_c3_isFalling(w,id) gk_c3_platform_is_falling((w),(id))
#define gk_c3_isMoving(w,id) gk_c3_platform_is_moving((w),(id))
#define gk_c3_vectorX(w,id) gk_c3_platform_vector_x((w),(id))
#define gk_c3_vectorY(w,id) gk_c3_platform_vector_y((w),(id))
#define gk_c3_setVectorX(w,id,v) gk_c3_platform_set_vector_x((w),(id),(v))
#define gk_c3_setVectorY(w,id,v) gk_c3_platform_set_vector_y((w),(id),(v))
#define gk_c3_setGravity(w,id,v) gk_c3_platform_set_gravity((w),(id),(v))

#ifdef GK89_ENABLE_GK_SHORT_NAMES
#define meet gk_meet
#define hit gk_hit
#define meet_solid gk_meet_solid
#define hit_solid gk_hit_solid
#define meet_any gk_meet_any
#define hit_any gk_hit_any
#define meet_tag gk_meet_tag
#define hit_tag gk_hit_tag
#define free_place gk_free
#define empty_place gk_empty
#define touch gk_touch
#define touch_solid gk_touch_solid
#define touch_floor gk_touch_floor
#define touch_wall gk_touch_wall
#define touch_wall_left gk_touch_wall_left
#define touch_wall_right gk_touch_wall_right
#define touch_ceiling gk_touch_ceiling
#define is_on_floor gk_is_on_floor
#define is_by_wall gk_is_by_wall
#define is_by_wall_left gk_is_by_wall_left
#define is_by_wall_right gk_is_by_wall_right
#define is_under_ceiling gk_is_under_ceiling
#define is_jumping gk_is_jumping
#define is_falling gk_is_falling
#define is_moving gk_is_moving
#define can_move gk_can_move
#define move_slide_solid gk_move_slide_solid
#define move_bounce_solid gk_move_bounce_solid
#endif

#ifdef GK89_ENABLE_C3_SHORT_NAMES
#define isOnFloor gk_c3_platform_is_on_floor
#define isByWall gk_c3_platform_is_by_wall
#define isJumping gk_c3_platform_is_jumping
#define isFalling gk_c3_platform_is_falling
#define isMoving gk_c3_platform_is_moving
#define vectorX gk_c3_platform_vector_x
#define vectorY gk_c3_platform_vector_y
#define setVectorX gk_c3_platform_set_vector_x
#define setVectorY gk_c3_platform_set_vector_y
#define setGravity gk_c3_platform_set_gravity
#define setMaxSpeed gk_c3_platform_set_max_speed
#define setAcceleration gk_c3_platform_set_acceleration
#define setDeceleration gk_c3_platform_set_deceleration
#endif

#endif
