#include "atln/atln_spline.h"

ATLN_Fixed atln_spline_lerp(ATLN_Fixed a, ATLN_Fixed b, ATLN_Fixed t)
{
    return a + atln_fixed_mul(b - a, t);
}

static ATLN_Fixed atln_spline_bezier(const ATLN_SplinePoint *points, int count, ATLN_Fixed t)
{
    ATLN_Fixed temp[ATLN_MAX_KNOTS + 1];
    int i;
    int n;
    if (points == 0 || count <= 0) return 0;
    if (count > ATLN_MAX_KNOTS + 1) count = ATLN_MAX_KNOTS + 1;
    i = 0;
    while (i < count) {
        temp[i] = points[i].value;
        i = i + 1;
    }
    n = count;
    while (n > 1) {
        i = 0;
        while (i < n - 1) {
            temp[i] = atln_spline_lerp(temp[i], temp[i + 1], t);
            i = i + 1;
        }
        n = n - 1;
    }
    return temp[0];
}

static ATLN_Fixed atln_spline_catmull4(ATLN_Fixed p0, ATLN_Fixed p1, ATLN_Fixed p2, ATLN_Fixed p3, ATLN_Fixed t)
{
    ATLN_Fixed t2;
    ATLN_Fixed t3;
    ATLN_Fixed a;
    ATLN_Fixed b;
    ATLN_Fixed c;
    ATLN_Fixed d;
    t2 = atln_fixed_mul(t, t);
    t3 = atln_fixed_mul(t2, t);
    a = p1 << 1;
    b = atln_fixed_mul(p2 - p0, t);
    c = atln_fixed_mul((p0 << 1) - (p1 * 5L) + (p2 << 2) - p3, t2);
    d = atln_fixed_mul(-p0 + (p1 * 3L) - (p2 * 3L) + p3, t3);
    return (a + b + c + d) >> 1;
}

ATLN_Fixed atln_spline_eval(ATLN_SplineKind kind, const ATLN_SplinePoint *points, int count, ATLN_Fixed t)
{
    ATLN_Fixed u;
    if (points == 0 || count <= 0) return 0;
    if (t < 0) u = 0;
    else if (t > ATLN_FIXED_ONE) u = ATLN_FIXED_ONE;
    else u = t;
    if (count == 1) return points[0].value;
    if (kind == ATLN_SPLINE_BEZIER) {
        return atln_spline_bezier(points, count, u);
    }
    if (kind == ATLN_SPLINE_CATMULL && count >= 4) {
        return atln_spline_catmull4(points[0].value, points[1].value, points[2].value, points[3].value, u);
    }
    return atln_spline_lerp(points[0].value, points[count - 1].value, u);
}

ATLN_Fixed atln_spline_eval_loop(ATLN_SplineKind kind, const ATLN_SplinePoint *points, int count, ATLN_Fixed t, int circles)
{
    ATLN_Fixed period;
    ATLN_Fixed u;
    if (circles <= 0) {
        return atln_spline_eval(kind, points, count, t);
    }
    period = atln_fixed_div(ATLN_FIXED_ONE, atln_fixed_from_int((long) circles));
    if (period == 0) {
        return atln_spline_eval(kind, points, count, t);
    }
    u = t;
    while (u >= period) {
        u = u - period;
    }
    u = atln_fixed_div(u, period);
    return atln_spline_eval(kind, points, count, u);
}
