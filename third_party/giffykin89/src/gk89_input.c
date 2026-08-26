#include "gk89_input.h"

void gk89_input_init(gk89_input *in)
{
    int i;
    if (in == 0) {
        return;
    }
    for (i = 0; i < GK89_MAX_BUTTONS; ++i) {
        in->held[i] = 0;
        in->pressed[i] = 0;
        in->released[i] = 0;
    }
    for (i = 0; i < GK89_MAX_AXES; ++i) {
        in->axes[i] = 0;
    }
    for (i = 0; i < GK89_MAX_ACTIONS; ++i) {
        in->action_button[i] = -1;
    }
    gk89_input_bind_defaults(in);
}

void gk89_input_begin_frame(gk89_input *in)
{
    int i;
    if (in == 0) {
        return;
    }
    for (i = 0; i < GK89_MAX_BUTTONS; ++i) {
        in->pressed[i] = 0;
        in->released[i] = 0;
    }
}

void gk89_input_set_button(gk89_input *in, int button, int down)
{
    int old;
    int now;
    if (in == 0) {
        return;
    }
    if (button < 0 || button >= GK89_MAX_BUTTONS) {
        return;
    }
    old = in->held[button] ? 1 : 0;
    now = down ? 1 : 0;
    if (now && !old) {
        in->pressed[button] = 1;
    }
    if (!now && old) {
        in->released[button] = 1;
    }
    in->held[button] = (unsigned char)now;
}

int gk89_input_button(const gk89_input *in, int button)
{
    if (in == 0 || button < 0 || button >= GK89_MAX_BUTTONS) {
        return 0;
    }
    return in->held[button] ? 1 : 0;
}

int gk89_input_pressed(const gk89_input *in, int button)
{
    if (in == 0 || button < 0 || button >= GK89_MAX_BUTTONS) {
        return 0;
    }
    return in->pressed[button] ? 1 : 0;
}

int gk89_input_released(const gk89_input *in, int button)
{
    if (in == 0 || button < 0 || button >= GK89_MAX_BUTTONS) {
        return 0;
    }
    return in->released[button] ? 1 : 0;
}

void gk89_input_set_axis(gk89_input *in, int axis, gk89_fix value)
{
    if (in == 0 || axis < 0 || axis >= GK89_MAX_AXES) {
        return;
    }
    in->axes[axis] = GK89_CLAMP(value, -GK89_ONE, GK89_ONE);
}

gk89_fix gk89_input_axis(const gk89_input *in, int axis)
{
    if (in == 0 || axis < 0 || axis >= GK89_MAX_AXES) {
        return 0;
    }
    return in->axes[axis];
}

int gk89_input_dir4(const gk89_input *in)
{
    int x;
    int y;
    if (in == 0) {
        return -1;
    }
    x = gk89_input_button(in, GK89_BTN_RIGHT) - gk89_input_button(in, GK89_BTN_LEFT);
    y = gk89_input_button(in, GK89_BTN_DOWN) - gk89_input_button(in, GK89_BTN_UP);
    if (GK89_ABS(x) > GK89_ABS(y)) {
        return x > 0 ? GK89_CONTROL_RIGHT : GK89_CONTROL_LEFT;
    }
    if (y != 0) {
        return y > 0 ? GK89_CONTROL_DOWN : GK89_CONTROL_UP;
    }
    if (x != 0) {
        return x > 0 ? GK89_CONTROL_RIGHT : GK89_CONTROL_LEFT;
    }
    return -1;
}

int gk89_input_dir8(const gk89_input *in)
{
    int x;
    int y;
    if (in == 0) {
        return -1;
    }
    x = gk89_input_button(in, GK89_BTN_RIGHT) - gk89_input_button(in, GK89_BTN_LEFT);
    y = gk89_input_button(in, GK89_BTN_DOWN) - gk89_input_button(in, GK89_BTN_UP);
    if (x == 0 && y == 0) {
        return -1;
    }
    if (x > 0 && y == 0) return 0;
    if (x > 0 && y < 0) return 45;
    if (x == 0 && y < 0) return 90;
    if (x < 0 && y < 0) return 135;
    if (x < 0 && y == 0) return 180;
    if (x < 0 && y > 0) return 225;
    if (x == 0 && y > 0) return 270;
    return 315;
}

void gk89_input_bind_action(gk89_input *in, int action, int button)
{
    if (in == 0 || action < 0 || action >= GK89_MAX_ACTIONS) {
        return;
    }
    if (button < -1 || button >= GK89_MAX_BUTTONS) {
        return;
    }
    in->action_button[action] = button;
}

void gk89_input_bind_defaults(gk89_input *in)
{
    if (in == 0) {
        return;
    }
    gk89_input_bind_action(in, GK89_ACTION_LEFT, GK89_BTN_LEFT);
    gk89_input_bind_action(in, GK89_ACTION_RIGHT, GK89_BTN_RIGHT);
    gk89_input_bind_action(in, GK89_ACTION_UP, GK89_BTN_UP);
    gk89_input_bind_action(in, GK89_ACTION_DOWN, GK89_BTN_DOWN);
    gk89_input_bind_action(in, GK89_ACTION_JUMP, GK89_BTN_JUMP);
    gk89_input_bind_action(in, GK89_ACTION_ACTION, GK89_BTN_ACTION);
    gk89_input_bind_action(in, GK89_ACTION_FIRE, GK89_BTN_FIRE);
    gk89_input_bind_action(in, GK89_ACTION_CANCEL, GK89_BTN_CANCEL);
    gk89_input_bind_action(in, GK89_ACTION_MENU, GK89_BTN_MENU);
}

static int gk89_input_action_button(const gk89_input *in, int action)
{
    if (in == 0 || action < 0 || action >= GK89_MAX_ACTIONS) {
        return -1;
    }
    return in->action_button[action];
}

int gk89_input_action(const gk89_input *in, int action)
{
    return gk89_input_button(in, gk89_input_action_button(in, action));
}

int gk89_input_action_pressed(const gk89_input *in, int action)
{
    return gk89_input_pressed(in, gk89_input_action_button(in, action));
}

int gk89_input_action_released(const gk89_input *in, int action)
{
    return gk89_input_released(in, gk89_input_action_button(in, action));
}

gk89_fix gk89_input_axis_deadzone(const gk89_input *in, int axis, gk89_fix deadzone)
{
    gk89_fix v;
    v = gk89_input_axis(in, axis);
    if (GK89_ABS(v) <= GK89_ABS(deadzone)) {
        return 0;
    }
    return v;
}

int gk89_input_axis_sign(const gk89_input *in, int axis, gk89_fix deadzone)
{
    gk89_fix v;
    v = gk89_input_axis_deadzone(in, axis, deadzone);
    if (v > 0) return 1;
    if (v < 0) return -1;
    return 0;
}


void gk89_input_clear(gk89_input *in)
{
    gk89_input_init(in);
}

int gk89_input_any_button(const gk89_input *in)
{
    int i;
    if (in == 0) return 0;
    for (i = 0; i < GK89_MAX_BUTTONS; ++i) {
        if (in->held[i]) return 1;
    }
    return 0;
}

int gk89_input_any_pressed(const gk89_input *in)
{
    int i;
    if (in == 0) return 0;
    for (i = 0; i < GK89_MAX_BUTTONS; ++i) {
        if (in->pressed[i]) return 1;
    }
    return 0;
}

int gk89_input_any_released(const gk89_input *in)
{
    int i;
    if (in == 0) return 0;
    for (i = 0; i < GK89_MAX_BUTTONS; ++i) {
        if (in->released[i]) return 1;
    }
    return 0;
}

gk89_fix gk89_input_axis_digital(const gk89_input *in, int negative_button, int positive_button)
{
    int v;
    if (in == 0) return 0;
    v = gk89_input_button(in, positive_button) - gk89_input_button(in, negative_button);
    return GK89_FROM_INT(v);
}

gk89_fix gk89_input_vector_x(const gk89_input *in)
{
    gk89_fix axis;
    gk89_fix digital;
    if (in == 0) return 0;
    axis = gk89_input_axis(in, GK89_AXIS_X);
    digital = gk89_input_axis_digital(in, GK89_BTN_LEFT, GK89_BTN_RIGHT);
    return axis != 0 ? axis : digital;
}

gk89_fix gk89_input_vector_y(const gk89_input *in)
{
    gk89_fix axis;
    gk89_fix digital;
    if (in == 0) return 0;
    axis = gk89_input_axis(in, GK89_AXIS_Y);
    digital = gk89_input_axis_digital(in, GK89_BTN_UP, GK89_BTN_DOWN);
    return axis != 0 ? axis : digital;
}
