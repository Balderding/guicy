/* p5_tests.inc - 1.0 p5, charts behind GUICY_PLOT (plans/plan-1.0.md 3): lines, areas, bars, scatter, two y
   axes, the legend, the hover readout, zoom and pan with the motion core's glide, decimation of a 1,000,000-point
   line, live data in a ring, nice ticks and the theme palette. Off screen, on the fake clock. Only in a
   GUICY_PLOT build (gytest_plot.exe); included after anim_tests.inc (an_on / an_off). */
#ifdef GUICY_PLOT
#define P5_N 60
static float p5_x[P5_N], p5_a[P5_N], p5_b[P5_N], p5_c[P5_N], p5_d[P5_N];
static float p5_bx[8], p5_by[8], p5_by2[8];
static void p5_data(void) {
    int i;
    for (i = 0; i < P5_N; i++) {
        float t = (float)i / 6.0f, u = (float)((i * 7) % 23) - 11;
        p5_x[i] = t;
        p5_a[i] = 20 + 8 * t - 0.6f * t * t + (float)(i % 5) * 0.8f;   /* a hump */
        p5_b[i] = 4 + (float)((i * 13) % 17) * 0.5f;
        p5_c[i] = u * u / 12.0f + t;                /* scatter */
        p5_d[i] = 900 + 40 * t;                     /* on the right-hand axis */
    }
    p5_a[30] = __builtin_nanf("");                  /* a gap in the line */
    for (i = 0; i < 8; i++) { p5_bx[i] = (float)i + 0.5f; p5_by[i] = (float)(3 + (i * 5) % 7); p5_by2[i] = (float)(1 + (i * 3) % 5); }
}
static int p5_flags;
static void p5_chart_scene(void) {
    gy_begin();
    gy_text("Charts");
    if (gy_plot_begin("p5c", 260, p5_flags)) {}
    gy_plot_axes("time (s)", "load", "MB");
    gy_plot_area("area", p5_x, p5_b, P5_N, 0);
    gy_plot_line("line", p5_x, p5_a, P5_N, 0);
    gy_plot_scatter("dots", p5_x, p5_c, P5_N, 0);
    gy_plot_line("memory", p5_x, p5_d, P5_N, GY_PLOT_Y2);
    gy_plot_end();
    gy_end();
}
static void p5_bars_scene(void) {
    gy_begin();
    gy_plot_begin("p5b", 200, 0);
    gy_plot_axes(NULL, "count", NULL);
    gy_plot_bars("this year", p5_bx, p5_by, 8, 0);
    gy_plot_bars("last year", p5_bx, p5_by2, 8, 0);
    gy_plot_end();
    gy_end();
}
static int t_p5_chart(void) {
    p5_data(); p5_flags = 0;
    if (!open_at(560, 320)) return 0;
    gy_input_mouse(-100, -100);
    frames(p5_chart_scene, 2);
    CHECK(gy_get_stats().instances > 50, "drew %d instances", gy_get_stats().instances);
    CHECK(gy__pl.view[1] - gy__pl.view[0] == (double)p5_x[P5_N - 1] - (double)p5_x[0], "the x view is the data: %g..%g", gy__pl.view[0], gy__pl.view[1]);
    CHECK(gy__pl.view[4] < 900 && gy__pl.view[5] > 900 + 40 * p5_x[P5_N - 1], "y2 view %g..%g", gy__pl.view[4], gy__pl.view[5]);
    return 1;
}
static int t_p5_bars(void) {
    p5_data();
    if (!open_at(400, 240)) return 0;
    gy_input_mouse(-100, -100);
    frames(p5_bars_scene, 2);
    CHECK(gy__pl.view[2] == 0, "bars start at 0: y view from %g", gy__pl.view[2]);
    return 1;
}
static int t_p5_hover(void) {
    const gy_test_text *tx;
    int n, i, line = 0, dots = 0, hx;
    double x, y;
    p5_data(); p5_flags = 0;
    if (!open_at(560, 320)) return 0;
    gy_input_mouse(-100, -100);
    frames(p5_chart_scene, 2);
    hx = gy__pl.area.x + gy__pl.area.w / 3;
    gy_input_mouse(hx, gy__pl.area.y + gy__pl.area.h / 2);
    frames(p5_chart_scene, 2);
    CHECK(gy_plot_hover(&x, &y), "no hover");
    CHECK(x > gy__pl.view[0] && x < gy__pl.view[1], "hover x %g outside the view", x);
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) { if (!strncmp(tx[i].s, "line ", 5)) line = 1; if (!strncmp(tx[i].s, "dots ", 5)) dots = 1; }
    CHECK(line && dots, "the readout lacks a series (line %d, dots %d)", line, dots);
    return 1;
}

/* a 1,000,000-point line: decimated to a few thousand draw commands, also zoomed in */
#define P5_BIG 1000000
static float *p5_big;
static void p5_big_scene(void) {
    gy_begin();
    gy_plot_begin("p5m", 0, GY_PLOT_LOCK_Y);
    gy_plot_line("1M points", NULL, p5_big, P5_BIG, 0);
    gy_plot_end();
    gy_end();
}
static int t_p5_million(void) {
    LARGE_INTEGER f, t0, t1;
    unsigned s = 12345;
    int i, in0, in1;
    float y = 0;
    double ms;
    if (!p5_big) p5_big = (float *)malloc(sizeof(float) * P5_BIG);
    CHECK(p5_big, "no memory");
    for (i = 0; i < P5_BIG; i++) { s = s * 1664525u + 1013904223u; y += (float)((int)(s >> 22) - 512) / 512.0f; p5_big[i] = y; }
    if (!open_at(800, 360)) return 0;
    gy_input_mouse(-100, -100);
    p5_big_scene();
    QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    p5_big_scene();
    QueryPerformanceCounter(&t1);
    ms = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
    in0 = gy_get_stats().instances;
    CHECK(in0 < 4 * 800 + 400, "1M points drew %d instances", in0);
    CHECK(ms < 100, "a 1M-point frame took %.1f ms", ms);
    LOG("[1M points: %d instances, %.1f ms a frame] ", in0, ms);
    gy_input_mouse(400, 180);                     /* zoomed in five notches: still decimated */
    gy_input_wheel(5); p5_big_scene(); p5_big_scene();
    in1 = gy_get_stats().instances;
    CHECK(gy__pl.view[1] - gy__pl.view[0] < 0.5 * (P5_BIG - 1), "the wheel did not zoom (%g..%g)", gy__pl.view[0], gy__pl.view[1]);
    CHECK(in1 < 4 * 800 + 400, "zoomed: %d instances", in1);
    gy_input_mouse(-100, -100); gy_input_button(0, 0);
    gy_input_mouse(400, 180); tick(500); gy_input_button(0, 1); p5_big_scene(); gy_input_button(0, 0); p5_big_scene();
    tick(100); gy_input_button(0, 1); p5_big_scene(); gy_input_button(0, 0); p5_big_scene();   /* a double-click: all of it */
    CHECK(gy__pl.view[0] == 0 && gy__pl.view[1] == P5_BIG - 1, "the double-click view %g..%g", gy__pl.view[0], gy__pl.view[1]);
    gy_input_mouse(-100, -100); p5_big_scene(); p5_big_scene();
    return 1;
}

/* the wheel glides through the motion core, lands exactly, then asks for no frame; motion off jumps there */
static uint64_t p5_hash(void) {
    const uint32_t *p = gy_pixels();
    uint64_t h = 1469598103934665603ull;
    int i, n = gy_width() * gy_height();
    for (i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
static int t_p5_zoom(void) {
    double v[2][4], sp, want;
    uint64_t h[2];
    int k, n, mx, my, w;
    p5_data(); p5_flags = GY_PLOT_NO_HOVER;
    for (k = 1; k >= 0; k--) {
        gy_shutdown();
        if (!open_at(560, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_input_mouse(-100, -100);
        frames(p5_chart_scene, 2);
        sp = gy__pl.view[1] - gy__pl.view[0];
        mx = gy__pl.area.x + gy__pl.area.w / 4; my = gy__pl.area.y + gy__pl.area.h / 2;
        gy_input_mouse(mx, my); tick(16); p5_chart_scene();
        tick(16); gy_input_wheel(1); p5_chart_scene();
        if (k) {
            CHECK(gy_anim_busy(), "the wheel did not glide");
            tick(48); p5_chart_scene();
            CHECK(gy__pl.view[1] - gy__pl.view[0] < sp && gy__pl.view[1] - gy__pl.view[0] > sp * 0.8 - 1e-9, "mid-glide span %g", gy__pl.view[1] - gy__pl.view[0]);
        }
        for (n = 0; n < 200 && gy_anim_busy(); n++) { tick(16); p5_chart_scene(); }
        CHECK(n < 200, "still moving after 200 frames");
        want = sp * (double)gy__exp2f(-0.3219281f);
        CHECK(gy__pl.view[1] - gy__pl.view[0] > want * 0.999 && gy__pl.view[1] - gy__pl.view[0] < want * 1.001, "span %g, want %g", gy__pl.view[1] - gy__pl.view[0], want);
        gy__c.anim_on = 0; tick(16); p5_chart_scene();
        CHECK(!gy_anim_busy() && !gy__c.anim_on, "frames asked at rest");
        for (n = 0; n < 4; n++) v[k][n] = gy__pl.view[n];
        h[k] = p5_hash();
        /* a drag pans 1:1 with the mouse (x and y) */
        w = gy__pl.area.w;
        gy_input_button(0, 1); tick(16); p5_chart_scene();
        gy_input_mouse(mx + w / 10, my); tick(16); p5_chart_scene();
        gy_input_button(0, 0); tick(16); p5_chart_scene();
        CHECK(!gy_anim_busy(), "a drag glided");
        {   double d = gy__pl.view[0] - v[k][0], e = -(double)(w / 10) / w * (v[k][1] - v[k][0]);
            CHECK(d < e * 0.99 && d > e * 1.01, "the drag moved x by %g, want %g", d, e);
        }
        /* a double-click: the whole data again (a glide, then exact) */
        tick(500); gy_input_button(0, 1); p5_chart_scene(); gy_input_button(0, 0); tick(16); p5_chart_scene();
        tick(16); gy_input_button(0, 1); p5_chart_scene(); gy_input_button(0, 0); tick(16); p5_chart_scene();
        for (n = 0; n < 200 && gy_anim_busy(); n++) { tick(16); p5_chart_scene(); }
        CHECK(gy__pl.view[0] == p5_x[0] && gy__pl.view[1] == p5_x[P5_N - 1], "the double-click view %g..%g", gy__pl.view[0], gy__pl.view[1]);
        an_off();
    }
    for (n = 0; n < 4; n++) CHECK(v[0][n] == v[1][n], "motion on and off land apart (%d: %g, %g)", n, v[1][n], v[0][n]);
    CHECK(h[0] == h[1], "the settled picture differs from motion off");
    p5_flags = 0;
    return 1;
}

/* the legend: a click hides a series (and the fit leaves it out), a second shows it */
static int t_p5_legend(void) {
    double y1;
    int lx, ly;
    p5_data(); p5_flags = GY_PLOT_NO_HOVER;
    if (!open_at(560, 320)) return 0;
    gy_input_mouse(-100, -100);
    frames(p5_chart_scene, 2);
    y1 = gy__pl.view[3];
    lx = gy__pl.area.x + gy__pl.area.w - 20;
    ly = gy__pl.area.y + GY__S.pad / 2 + GY__S.inset + gy__c.fonts[gy__c.font].height + 2;   /* the second entry: line */
    gy_input_mouse(lx, ly); p5_chart_scene();
    gy_input_button(0, 1); p5_chart_scene(); gy_input_button(0, 0); p5_chart_scene(); p5_chart_scene();
    CHECK(gy__state(gy__id("p5c") ^ GY__PL_SALT)->i0 == 2, "hidden mask %d", gy__state(gy__id("p5c") ^ GY__PL_SALT)->i0);
    CHECK(gy__pl.view[3] < y1, "the fit kept the hidden line (top %g, was %g)", gy__pl.view[3], y1);
    CHECK(gy__pl.view[0] == p5_x[0], "a legend click panned");
    gy_input_button(0, 1); p5_chart_scene(); gy_input_button(0, 0); p5_chart_scene(); p5_chart_scene();
    CHECK(gy__pl.view[3] == y1, "shown again: top %g, want %g", gy__pl.view[3], y1);
    p5_flags = 0;
    return 1;
}

/* live data: a ring of 4 keeps the newest, oldest first; the chart follows it */
static float p5_rx[4], p5_ry[4];
static gy_plot_ring p5_ring;
static void p5_ring_scene(void) {
    gy_begin();
    gy_plot_begin("p5r", 160, 0);
    gy_plot_ring_series("live", GY_PLOT_LINE, &p5_ring, 0);
    gy_plot_end();
    gy_end();
}
static int t_p5_ring(void) {
    int i;
    gy_plot_ring_init(&p5_ring, p5_rx, p5_ry, 4);
    for (i = 0; i < 10; i++) gy_plot_ring_push(&p5_ring, (float)i, (float)(i * i));
    CHECK(p5_ring.count == 4 && p5_ring.next == 2, "count %d next %d", p5_ring.count, p5_ring.next);
    if (!open_at(320, 200)) return 0;
    gy_input_mouse(-100, -100);
    frames(p5_ring_scene, 2);
    CHECK(gy__pl.s[0].start == 2 && gy__pl_x(&gy__pl.s[0], 0) == 6 && gy__pl_x(&gy__pl.s[0], 3) == 9, "the ring's order");
    CHECK(gy__pl.s[0].sorted, "the ring reads as unsorted");
    CHECK(gy__pl.view[0] == 6 && gy__pl.view[1] == 9, "view %g..%g", gy__pl.view[0], gy__pl.view[1]);
    gy_plot_ring_push(&p5_ring, 10, 100); p5_ring_scene();
    CHECK(gy__pl.view[0] == 7 && gy__pl.view[1] == 10, "after a push: view %g..%g", gy__pl.view[0], gy__pl.view[1]);
    return 1;
}

/* nice ticks: 1, 2 or 5 times a power of ten, and their decimals */
static int t_p5_ticks(void) {
    static const struct { double span; int want; double step; int dec; } t[] = {
        { 10, 5, 2, 0 }, { 1, 5, 0.2, 1 }, { 1000, 4, 500, 0 }, { 0.07, 7, 0.01, 2 }, { 7, 7, 1, 0 }, { 3e6, 3, 1e6, 0 },
        { 0.0009, 3, 0.0005, 4 }, { 95, 10, 10, 0 },
    };
    int i, d;
    char b[48];
    for (i = 0; i < (int)(sizeof t / sizeof t[0]); i++) {
        double s = gy__pl_step(t[i].span, t[i].want, &d);
        CHECK(s > t[i].step * 0.999999 && s < t[i].step * 1.000001 && d == t[i].dec, "span %g / %d: step %g dec %d (want %g, %d)", t[i].span, t[i].want, s, d, t[i].step, t[i].dec);
    }
    gy__pl_num(b, sizeof b, -1e-12, 0.1, 1); CHECK(!strcmp(b, "0.0"), "near zero reads %s", b);
    gy__pl_num(b, sizeof b, -2.5, 0.5, 1); CHECK(!strcmp(b, "-2.5"), "-2.5 reads %s", b);
    return 1;
}

/* the palette: theme colours only, never red or teal in the default theme (an app's own theme picks its own) */
static int t_p5_palette(void) {
    int i, k;
    if (!open_at(64, 64)) return 0;
    for (k = 0; k < 1; k++) {
        for (i = 0; i < 6; i++) {
            gy_color c = gy__pl_pal(i);
            int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255);
            CHECK(!(r > 140 && g < 110 && b < 110), "colour %d (%02x%02x%02x) is red", i, r, g, b);
            CHECK(!(g > 110 && b > 110 && r < 100 && g - b < 60 && b - g < 60), "colour %d (%02x%02x%02x) is teal", i, r, g, b);
        }
    }
    return 1;
}
#define P5_TEST_ROWS \
    { "p5_chart", t_p5_chart, 0 }, \
    { "p5_bars", t_p5_bars, 0 }, \
    { "p5_hover", t_p5_hover, 0 }, \
    { "p5_million", t_p5_million, 0 }, \
    { "p5_zoom", t_p5_zoom, 1 }, \
    { "p5_legend", t_p5_legend, 0 }, \
    { "p5_ring", t_p5_ring, 1 }, \
    { "p5_ticks", t_p5_ticks, 1 }, \
    { "p5_palette", t_p5_palette, 1 },
#else
#define P5_TEST_ROWS
#endif
