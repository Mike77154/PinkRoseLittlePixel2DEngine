#ifndef GK89_INPUT_H
#define GK89_INPUT_H

#include "gk89_fixed.h"

#define GK89_BTN_LEFT 0
#define GK89_BTN_RIGHT 1
#define GK89_BTN_UP 2
#define GK89_BTN_DOWN 3
#define GK89_BTN_JUMP 4
#define GK89_BTN_ACTION 5
#define GK89_BTN_FIRE 6
#define GK89_BTN_CANCEL 7
#define GK89_BTN_MENU 8

#define GK89_AXIS_X 0
#define GK89_AXIS_Y 1
#define GK89_AXIS_AIM_X 2
#define GK89_AXIS_AIM_Y 3

#define GK89_CONTROL_LEFT 0
#define GK89_CONTROL_RIGHT 1
#define GK89_CONTROL_UP 2
#define GK89_CONTROL_DOWN 3
#define GK89_CONTROL_JUMP 4
#define GK89_CONTROL_ACTION 5
#define GK89_CONTROL_FIRE 6
#define GK89_CONTROL_CANCEL 7
#define GK89_CONTROL_MENU 8

#define GK89_ACTION_LEFT 0
#define GK89_ACTION_RIGHT 1
#define GK89_ACTION_UP 2
#define GK89_ACTION_DOWN 3
#define GK89_ACTION_JUMP 4
#define GK89_ACTION_ACTION 5
#define GK89_ACTION_FIRE 6
#define GK89_ACTION_CANCEL 7
#define GK89_ACTION_MENU 8

struct gk89_input {
    unsigned char held[GK89_MAX_BUTTONS];
    unsigned char pressed[GK89_MAX_BUTTONS];
    unsigned char released[GK89_MAX_BUTTONS];
    gk89_fix axes[GK89_MAX_AXES];
    int action_button[GK89_MAX_ACTIONS];
};

typedef struct gk89_input gk89_input;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_input_init(gk89_input *in);
void gk89_input_begin_frame(gk89_input *in);
void gk89_input_set_button(gk89_input *in, int button, int down);
int gk89_input_button(const gk89_input *in, int button);
int gk89_input_pressed(const gk89_input *in, int button);
int gk89_input_released(const gk89_input *in, int button);
void gk89_input_set_axis(gk89_input *in, int axis, gk89_fix value);
gk89_fix gk89_input_axis(const gk89_input *in, int axis);
int gk89_input_dir4(const gk89_input *in);
int gk89_input_dir8(const gk89_input *in);

void gk89_input_clear(gk89_input *in);
int gk89_input_any_button(const gk89_input *in);
int gk89_input_any_pressed(const gk89_input *in);
int gk89_input_any_released(const gk89_input *in);
gk89_fix gk89_input_axis_digital(const gk89_input *in, int negative_button, int positive_button);
gk89_fix gk89_input_vector_x(const gk89_input *in);
gk89_fix gk89_input_vector_y(const gk89_input *in);

/* v0.2: no-heap action mapping layer. Bind an action to a button slot. */
void gk89_input_bind_action(gk89_input *in, int action, int button);
int gk89_input_action(const gk89_input *in, int action);
int gk89_input_action_pressed(const gk89_input *in, int action);
int gk89_input_action_released(const gk89_input *in, int action);
void gk89_input_bind_defaults(gk89_input *in);
gk89_fix gk89_input_axis_deadzone(const gk89_input *in, int axis, gk89_fix deadzone);
int gk89_input_axis_sign(const gk89_input *in, int axis, gk89_fix deadzone);

#ifdef __cplusplus
}
#endif

#endif
