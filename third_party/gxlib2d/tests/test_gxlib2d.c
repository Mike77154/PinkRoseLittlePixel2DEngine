/*
 * gxlib2d self tests
 * Pruebas mínimas para validar invariantes básicos de la librería.
 */

#include <stdio.h>
#include <stdlib.h>

#include "gx2d_affine2d.h"
#include "gx2d_camera.h"
#include "gx2d_move2d.h"
#include "gx2d_rotate.h"
#include "gx2d_scale.h"
#include "gx2d_transform.h"
#include "math_helpers/gx2d_math.h"

static int g_failures = 0;

static void expect_true(int cond, const char *name)
{
    if (!cond) {
        ++g_failures;
        printf("FAIL: %s\n", name);
    }
}

static void expect_real(gx2_real got, gx2_real expected, const char *name)
{
    if (!gx2d_almost_equal(got, expected, (gx2_real)1e-4)) {
        ++g_failures;
        printf("FAIL: %s (got=%f expected=%f)\n",
               name, (double)got, (double)expected);
    }
}

static void test_math_wrap(void)
{
    expect_real(gx2d_wrap_range((gx2_real)1000.0,
                                (gx2_real)0.0,
                                (gx2_real)10.0),
                (gx2_real)0.0,
                "gx2d_wrap_range huge positive");

    expect_real(gx2d_wrap_range((gx2_real)-1.25,
                                (gx2_real)0.0,
                                (gx2_real)10.0),
                (gx2_real)8.75,
                "gx2d_wrap_range negative");
}

static void test_move_wrap(void)
{
    gx2_body b;

    gx2_body_init(&b, (gx2_real)1000.0, (gx2_real)-21.0);
    gx2_body_wrap_rect(&b,
                       (gx2_real)0.0, (gx2_real)0.0,
                       (gx2_real)10.0, (gx2_real)10.0);

    expect_real(b.pos.x, (gx2_real)0.0, "body wrap x");
    expect_real(b.pos.y, (gx2_real)9.0, "body wrap y");
}

static void test_rotate_inverse(void)
{
    gx2_rotate2d r;
    gx2_real x;
    gx2_real y;
    gx2_real ox;
    gx2_real oy;

    gx2_rotate2d_init_deg(&r, (gx2_real)90.0);
    gx2_rotate2d_apply_point(&r, (gx2_real)3.0, (gx2_real)4.0, &x, &y);
    gx2_rotate2d_apply_inverse_point(&r, x, y, &ox, &oy);

    expect_real(ox, (gx2_real)3.0, "rotate inverse x");
    expect_real(oy, (gx2_real)4.0, "rotate inverse y");
}

static void test_scale_inverse(void)
{
    gx2_scale2d s;
    gx2_real x;
    gx2_real y;
    int ok;

    gx2_scale2d_init(&s, (gx2_real)2.0, (gx2_real)-4.0);
    gx2_scale2d_apply_point(&s, (gx2_real)5.0, (gx2_real)3.0, &x, &y);
    ok = gx2_scale2d_apply_inverse_point(&s, x, y, &x, &y);

    expect_true(ok, "scale inverse success");
    expect_real(x, (gx2_real)5.0, "scale inverse x");
    expect_real(y, (gx2_real)3.0, "scale inverse y");
}

static void test_transform_inverse(void)
{
    gx2_transform2d t;
    gx2_real x;
    gx2_real y;
    int ok;

    gx2_transform2d_init(&t,
                         (gx2_real)7.0, (gx2_real)-3.0,
                         (gx2_real)2.0, (gx2_real)0.5,
                         gx2_transform2d_deg_to_rad((gx2_real)30.0));

    gx2_transform2d_apply_point(&t, (gx2_real)4.0, (gx2_real)-2.0, &x, &y);
    ok = gx2_transform2d_apply_inverse_point(&t, x, y, &x, &y);

    expect_true(ok, "transform inverse success");
    expect_real(x, (gx2_real)4.0, "transform inverse x");
    expect_real(y, (gx2_real)-2.0, "transform inverse y");
}

static void test_transform_compose_exact(void)
{
    gx2_transform2d a;
    gx2_transform2d b;
    gx2_transform2d c;
    gx2_real x1;
    gx2_real y1;
    gx2_real x2;
    gx2_real y2;
    int ok;

    gx2_transform2d_init(&a,
                         (gx2_real)1.0, (gx2_real)2.0,
                         (gx2_real)2.0, (gx2_real)2.0,
                         gx2_transform2d_deg_to_rad((gx2_real)15.0));

    gx2_transform2d_init(&b,
                         (gx2_real)-3.0, (gx2_real)5.0,
                         (gx2_real)0.5, (gx2_real)0.5,
                         gx2_transform2d_deg_to_rad((gx2_real)-25.0));

    ok = gx2_transform2d_compose(&c, &a, &b);
    expect_true(ok, "transform compose exact");

    gx2_transform2d_apply_point(&b, (gx2_real)2.0, (gx2_real)3.0, &x1, &y1);
    gx2_transform2d_apply_point(&a, x1, y1, &x1, &y1);

    gx2_transform2d_apply_point(&c, (gx2_real)2.0, (gx2_real)3.0, &x2, &y2);

    expect_real(x1, x2, "transform compose x");
    expect_real(y1, y2, "transform compose y");
}

static void test_transform_compose_shear_rejected(void)
{
    gx2_transform2d a;
    gx2_transform2d b;
    gx2_transform2d c;
    int ok;

    gx2_transform2d_init(&a,
                         (gx2_real)0.0, (gx2_real)0.0,
                         (gx2_real)2.0, (gx2_real)1.0,
                         gx2_transform2d_deg_to_rad((gx2_real)0.0));

    gx2_transform2d_init(&b,
                         (gx2_real)0.0, (gx2_real)0.0,
                         (gx2_real)1.0, (gx2_real)1.0,
                         gx2_transform2d_deg_to_rad((gx2_real)45.0));

    gx2_transform2d_init_identity(&c);
    ok = gx2_transform2d_compose(&c, &a, &b);

    expect_true(!ok, "transform compose shear rejected");
    expect_real(c.tx, (gx2_real)0.0, "transform compose reject keeps dst");
    expect_real(c.sx, (gx2_real)1.0, "transform compose reject keeps dst sx");
}


static void test_transform_pivot_roundtrip(void)
{
    gx2_transform2d t;
    gx2_real x;
    gx2_real y;
    int ok;

    gx2_transform2d_init(&t,
                         (gx2_real)0.0, (gx2_real)0.0,
                         (gx2_real)2.0, (gx2_real)3.0,
                         gx2_transform2d_deg_to_rad((gx2_real)45.0));

    gx2_transform2d_apply_point_pivot(&t,
                                      (gx2_real)6.0, (gx2_real)-2.0,
                                      (gx2_real)1.0, (gx2_real)5.0,
                                      &x, &y);

    ok = gx2_transform2d_apply_inverse_point_pivot(&t,
                                                   x, y,
                                                   (gx2_real)1.0, (gx2_real)5.0,
                                                   &x, &y);

    expect_true(ok, "transform inverse pivot success");
    expect_real(x, (gx2_real)6.0, "transform inverse pivot x");
    expect_real(y, (gx2_real)-2.0, "transform inverse pivot y");
}


static void test_affine_compose_and_inverse(void)
{
    gx2_transform2d ta;
    gx2_transform2d tb;
    gx2_affine2d a;
    gx2_affine2d b;
    gx2_affine2d c;
    gx2_real x;
    gx2_real y;
    gx2_real ox;
    gx2_real oy;
    int ok;

    gx2_transform2d_init(&ta,
                         (gx2_real)1.0, (gx2_real)2.0,
                         (gx2_real)2.0, (gx2_real)1.0,
                         gx2_transform2d_deg_to_rad((gx2_real)0.0));

    gx2_transform2d_init(&tb,
                         (gx2_real)-1.0, (gx2_real)0.5,
                         (gx2_real)1.0, (gx2_real)1.0,
                         gx2_transform2d_deg_to_rad((gx2_real)45.0));

    gx2_affine2d_from_transform(&a, &ta);
    gx2_affine2d_from_transform(&b, &tb);
    gx2_affine2d_compose(&c, &a, &b);

    gx2_affine2d_apply_point(&c, (gx2_real)3.0, (gx2_real)4.0, &x, &y);
    ok = gx2_affine2d_apply_inverse_point(&c, x, y, &ox, &oy);

    expect_true(ok, "affine inverse success");
    expect_real(ox, (gx2_real)3.0, "affine inverse x");
    expect_real(oy, (gx2_real)4.0, "affine inverse y");
}

static void test_affine_to_transform(void)
{
    gx2_transform2d t;
    gx2_affine2d a;
    gx2_real x1;
    gx2_real y1;
    gx2_real x2;
    gx2_real y2;
    int ok;

    gx2_transform2d_init(&t,
                         (gx2_real)3.0, (gx2_real)-1.0,
                         (gx2_real)-2.0, (gx2_real)4.0,
                         gx2_transform2d_deg_to_rad((gx2_real)20.0));

    gx2_affine2d_from_transform(&a, &t);
    gx2_transform2d_init_identity(&t);

    ok = gx2_affine2d_to_transform(&a, &t, (gx2_real)1e-5);
    expect_true(ok, "affine to transform exact");

    gx2_affine2d_apply_point(&a, (gx2_real)7.0, (gx2_real)-9.0, &x1, &y1);
    gx2_transform2d_apply_point(&t, (gx2_real)7.0, (gx2_real)-9.0, &x2, &y2);

    expect_real(x1, x2, "affine to transform x");
    expect_real(y1, y2, "affine to transform y");
}

static void test_camera_roundtrip(void)
{
    gx2_camera2d cam;
    gx2_real sx;
    gx2_real sy;
    gx2_real wx;
    gx2_real wy;

    gx2_camera2d_init(&cam);
    gx2_camera2d_set_viewport(&cam,
                              (gx2_real)100.0, (gx2_real)50.0,
                              (gx2_real)-800.0, (gx2_real)-600.0);
    gx2_camera2d_reset_origin_center(&cam);
    gx2_camera2d_set_position(&cam, (gx2_real)10.0, (gx2_real)-20.0);
    gx2_camera2d_set_zoom(&cam, (gx2_real)2.0);

    gx2_camera2d_world_to_screen(&cam, (gx2_real)13.0, (gx2_real)-18.0, &sx, &sy);
    gx2_camera2d_screen_to_world(&cam, sx, sy, &wx, &wy);

    expect_real(cam.viewport_w, (gx2_real)800.0, "camera viewport normalized w");
    expect_real(cam.viewport_h, (gx2_real)600.0, "camera viewport normalized h");
    expect_real(wx, (gx2_real)13.0, "camera roundtrip x");
    expect_real(wy, (gx2_real)-18.0, "camera roundtrip y");
}

static void test_mat_exports(void)
{
    gx2_transform2d t;
    gx2_real m[9];

    gx2_transform2d_init(&t,
                         (gx2_real)5.0, (gx2_real)6.0,
                         (gx2_real)2.0, (gx2_real)3.0,
                         (gx2_real)0.0);
    gx2_transform2d_to_mat3(&t, m);

    expect_real(m[0], (gx2_real)2.0, "mat3 m00");
    expect_real(m[1], (gx2_real)0.0, "mat3 m01");
    expect_real(m[2], (gx2_real)5.0, "mat3 tx");
    expect_real(m[4], (gx2_real)3.0, "mat3 m11");
    expect_real(m[5], (gx2_real)6.0, "mat3 ty");
    expect_real(m[8], (gx2_real)1.0, "mat3 homogeneous");
}

int main(void)
{
    test_math_wrap();
    test_move_wrap();
    test_rotate_inverse();
    test_scale_inverse();
    test_transform_inverse();
    test_transform_compose_exact();
    test_transform_compose_shear_rejected();
    test_transform_pivot_roundtrip();
    test_affine_compose_and_inverse();
    test_affine_to_transform();
    test_camera_roundtrip();
    test_mat_exports();

    if (g_failures != 0) {
        printf("Self-test finished with %d failure(s)\n", g_failures);
        return EXIT_FAILURE;
    }

    printf("All gxlib2d self-tests passed.\n");
    return EXIT_SUCCESS;
}
