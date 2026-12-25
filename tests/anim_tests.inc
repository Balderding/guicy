/* anim_tests.inc - 0.10 motion core (plans/plan-animation.md section 2): the curves, the tweens, the spring,
   the policy, the closing list, gy_anim_busy. All on the fake clock (gy_input_time), off screen.
   Included into gytest.c after pacing_tests.inc (v1_tests.inc's LOG, CHECK, open_at, tick). gytest turns
   motion off for every test; each test here turns it on and off again. */
static int an_win = 1;                         /* the stand-in's answer to SPI_GETCLIENTAREAANIMATION */
static BOOL (WINAPI *an_spi0)(UINT, UINT, PVOID, UINT);
static BOOL WINAPI an_spi(UINT a, UINT n, PVOID p, UINT w) {
    if (a == 0x1042) { *(BOOL *)p = an_win; return TRUE; }
    return an_spi0(a, n, p, w);
}
static void an_on(int level) { if (gy__os.spi != an_spi) { an_spi0 = gy__os.spi; gy__os.spi = an_spi; } an_win = 1; gy_motion(level); }
static void an_off(void) { if (gy__os.spi == an_spi) gy__os.spi = an_spi0; gy_motion(GY_MOTION_OFF); }
static int an_feq(float a, float b, float e) { return a - b <= e && b - a <= e; }

/* the curves: exact ends, the bezier tokens against values solved in double, monotone where they should be */
static int t_anim_ease(void) {
    static const struct { int k; float v[3]; } ref[] = {   /* at x = 0.25, 0.5, 0.75 (bisection in Python, 200 steps) */
        { GY_EASE_STANDARD, { 0.607220f, 0.877834f, 0.975480f } }, { GY_EASE_DECEL, { 0.690551f, 0.889882f, 0.976445f } },
        { GY_EASE_ACCEL, { 0.128502f, 0.372029f, 0.667568f } }, { GY_EASE_EMPH_DECEL, { 0.831530f, 0.950247f, 0.990511f } },
        { GY_EASE_EMPH_ACCEL, { 0.035343f, 0.153998f, 0.405586f } }, { GY_EASE_EASY, { 0.157305f, 0.5f, 0.842695f } },
        { GY_EASE_EASY_MAX, { 0.047644f, 0.5f, 0.952356f } }, { GY_EASE_DECEL_MAX, { 0.849470f, 0.966236f, 0.994933f } },
        { GY_EASE_ACCEL_MAX, { 0.031174f, 0.076903f, 0.170163f } }, { GY_EASE_ACCEL_MID, { 0.023555f, 0.110118f, 0.309449f } },
        { GY_EASE_OUT, { 0.578125f, 0.875f, 0.984375f } }, { GY_EASE_LINEAR, { 0.25f, 0.5f, 0.75f } },
        { GY_EASE_IN, { 0.015625f, 0.125f, 0.421875f } }, { GY_EASE_INOUT, { 0.0625f, 0.5f, 0.9375f } },
        { GY_EASE_OUT_QUINT, { 0.762695f, 0.96875f, 0.999023f } },
    };
    int k, i, n = 0;
    for (k = 0; k < GY_EASE_COUNT; k++) {
        float prev = 0;
        CHECK(gy_ease(k, 0.0f) == 0.0f && gy_ease(k, 1.0f) == 1.0f && gy_ease(k, -1.0f) == 0.0f && gy_ease(k, 2.0f) == 1.0f, "curve %d: the ends are not exact", k);
        for (i = 1; i <= 100 && k != GY_EASE_BACK_OUT; i++) {
            float v = gy_ease(k, (float)i / 100.0f);
            CHECK(v >= prev - 1e-6f, "curve %d falls at %d%%", k, i);
            prev = v;
        }
    }
    CHECK(gy_ease(GY_EASE_BACK_OUT, 0.7f) > 1.0f, "back-out does not overshoot");
    for (k = 0; k < (int)(sizeof ref / sizeof ref[0]); k++)
        for (i = 0; i < 3; i++, n++) {
            float v = gy_ease(ref[k].k, 0.25f * (float)(i + 1));
            CHECK(an_feq(v, ref[k].v[i], 2e-5f), "curve %d at %g: %.6f, want %.6f", ref[k].k, 0.25 * (i + 1), v, ref[k].v[i]);
        }
    LOG("%d curves: ends exact, monotone; %d values within 2e-5 of the reference; ", GY_EASE_COUNT, n);
    return 1;
}

/* the tweens: a number, a rect, a colour; mid values, exact landing, done, then no frame and not busy */
static float an_v; static gy_rect an_r; static gy_color an_c; static int an_dv, an_dr, an_dc;
static float an_tv; static gy_rect an_tr; static gy_color an_tc;
static void an_scene(void) {
    gy_begin();
    an_v = gy_tween("v", an_tv, 200, GY_EASE_LINEAR, &an_dv);
    an_r = gy_tween_rect("r", an_tr, 200, GY_EASE_INOUT, &an_dr);
    an_c = gy_tween_color("c", an_tc, 200, &an_dc);
    gy_canvas_rect(an_r, an_c, 0);
    gy_end();
}
static int t_anim_tween(void) {
    static const gy_rect r0 = { 10, 10, 40, 20 }, r1 = { 110, 30, 60, 40 };
    int f;
    if (!open_at(240, 120)) return 0;
    an_on(GY_MOTION_FULL);
    an_tv = 0; an_tr = r0; an_tc = 0xFF204060u;
    an_scene();
    CHECK(an_v == 0 && an_dv && an_dr && an_dc, "the first call is not the target at rest");
    CHECK(!gy_anim_busy(), "busy at rest");
    tick(100); an_tv = 100; an_tr = r1; an_tc = 0xFF6080A0u;
    an_scene();
    CHECK(an_v == 0 && !an_dv && !an_dr && !an_dc, "the start frame is not the from value");
    CHECK(gy_anim_busy() && gy_get_stats().next_wake_ms == g_now + 16, "no frame asked for while moving");
    tick(100); an_scene();
    CHECK(an_v == 50.0f, "linear at half time: %g, want 50", an_v);
    CHECK(an_r.x == 60.0f && an_r.y == 20.0f, "in-out at half time: %g,%g, want 60,20", an_r.x, an_r.y);
    CHECK(an_c == 0xFF406080u, "colour at half time: %08X, want FF406080", an_c);
    tick(40); an_tv = 0; an_scene();         /* turned round at 70: starts from there, no jump */
    CHECK(an_v == 70.0f && !an_dv, "a turn jumped: %g", an_v);
    for (f = 0; f < 40 && gy_anim_busy(); f++) { tick(16); an_scene(); }
    CHECK(an_v == 0.0f && an_dv && an_dr && an_dc, "not landed exactly: %g", an_v);
    CHECK(an_r.x == r1.x && an_r.y == r1.y && an_r.w == r1.w && an_r.h == r1.h && an_c == 0xFF6080A0u, "rect or colour not exactly on target");
    gy__c.anim_on = 0; tick(16); an_scene();
    CHECK(!gy_anim_busy() && !gy__c.anim_on, "a frame asked for after settling");
    LOG("mid values exact, a turn starts from the value, lands exactly in %d frames, then 0 frames; ", f);
    an_off();
    return 1;
}

/* the policy: OFF and Windows off jump; REDUCED jumps moves but runs colour and fades */
static int t_anim_policy(void) {
    float fv; int fd;
    if (!open_at(240, 120)) return 0;
    an_on(GY_MOTION_FULL);
    an_tv = 0; an_tr = (gy_rect){ 0, 0, 10, 10 }; an_tc = 0xFF000000u; an_scene();
    gy_motion(GY_MOTION_OFF);
    tick(16); an_tv = 50; an_tr.x = 50; an_tc = 0xFF808080u; an_scene();
    CHECK(gy_motion_level() == GY_MOTION_OFF, "level %d, want off", gy_motion_level());
    CHECK(an_v == 50 && an_r.x == 50 && an_c == 0xFF808080u && an_dv && an_dr && an_dc && !gy_anim_busy(), "off: not instant");
    an_on(GY_MOTION_FULL); an_win = 0;         /* Windows' animation effects off */
    tick(16); an_tv = 10; an_tr.x = 10; an_tc = 0xFF101010u; an_scene();
    CHECK(gy_motion_level() == GY_MOTION_OFF, "Windows off: level %d", gy_motion_level());
    CHECK(an_v == 10 && an_r.x == 10 && an_c == 0xFF101010u && !gy_anim_busy(), "Windows off: not instant");
    an_on(GY_MOTION_REDUCED);
    tick(16); an_tv = 90; an_tr.x = 90; an_tc = 0xFF909090u; an_scene();
    CHECK(gy_motion_level() == GY_MOTION_REDUCED, "level %d, want reduced", gy_motion_level());
    CHECK(an_v == 90 && an_r.x == 90, "reduced: a move ran (%g, %g)", an_v, an_r.x);
    CHECK(!an_dc && gy_anim_busy(), "reduced: the colour did not run");
    gy_begin(); (void)gy_tween("fade", 0, 100, GY_EASE_LINEAR | GY_EASE_FADE, &fd); gy_end();
    tick(16); gy_begin(); (void)gy_tween("fade", 1, 100, GY_EASE_LINEAR | GY_EASE_FADE, &fd); gy_end();
    tick(50); gy_begin(); fv = gy_tween("fade", 1, 100, GY_EASE_LINEAR | GY_EASE_FADE, &fd); gy_end();
    CHECK(an_feq(fv, 0.5f, 1e-6f) && !fd, "reduced: a fade did not run (%g)", fv);
    gy_begin(); fv = gy_spring("s", 0, 250, 1.0f, &fd); gy_end();
    tick(16); gy_begin(); fv = gy_spring("s", 100, 250, 1.0f, &fd); gy_end();
    CHECK(fv == 100 && fd, "reduced: a spring moved (%g)", fv);
    LOG("off and Windows off instant; reduced: moves and springs instant, colour and fades run; ");
    an_off();
    return 1;
}

/* the spring: the same place at any frame rate, rests exactly on target, then no frame */
static float an_spring_run(const char *id, int steps, unsigned dt, float zeta, int *done) {
    float v = 0;
    int i;
    gy_begin(); (void)gy_spring(id, 0, 300, zeta, done); gy_end();
    gy_begin(); (void)gy_spring(id, 100, 300, zeta, done); gy_end();
    for (i = 0; i < steps; i++) { tick(dt); gy_begin(); v = gy_spring(id, 100, 300, zeta, done); gy_end(); }
    return v;
}
static int t_anim_spring(void) {
    static const float zs[3] = { 1.0f, 0.6f, 1.5f };
    int k, f, d;
    if (!open_at(240, 120)) return 0;
    an_on(GY_MOTION_FULL);
    for (k = 0; k < 3; k++) {
        char a[8] = "sa0", b[8] = "sb0", c[8] = "sc0";
        float va, vb, vc, v = 0, top = 0;
        a[2] = b[2] = c[2] = (char)('0' + k);
        va = an_spring_run(a, 10, 10, zs[k], &d);   /* 10 frames of 10 ms */
        vb = an_spring_run(b, 1, 100, zs[k], &d);   /* 1 frame of 100 ms */
        vc = an_spring_run(c, 25, 4, zs[k], &d);    /* 25 frames of 4 ms (250 Hz) */
        CHECK(an_feq(va, vb, 0.01f) && an_feq(va, vc, 0.01f), "zeta %g: %g (10 x 10 ms), %g (1 x 100 ms), %g (25 x 4 ms)", zs[k], va, vb, vc);
        CHECK(va > 5 && va < 100 + (k == 1 ? 30 : 0), "zeta %g: %g after 100 ms is not on its way", zs[k], va);
        for (f = 0; f < 400; f++) { tick(16); gy_begin(); v = gy_spring(a, 100, 300, zs[k], &d); gy_end(); if (v > top) top = v; if (d) break; }
        CHECK(d && v == 100.0f, "zeta %g: not at rest on target after %d frames (%g)", zs[k], f, v);
        CHECK(k == 1 ? top > 100.0f : top <= 100.0f, "zeta %g: overshoot %g", zs[k], top);
        gy__c.anim_on = 0; tick(16); gy_begin(); v = gy_spring(a, 100, 300, zs[k], &d); gy_end();
        CHECK(!gy_anim_busy() && !gy__c.anim_on && v == 100.0f, "zeta %g: a frame asked for at rest", zs[k]);
        LOG("zeta %g: %.4f / %.4f / %.4f at 100 ms, rests in %d frames; ", zs[k], va, vb, vc, f);
    }
    an_off();
    return 1;
}

/* the closing list: a closed thing draws fading, alone, then goes; motion off: no fade */
static int an_fade_calls; static float an_fade_last;
static void an_fade_draw(const gy__fade *f, float alpha) {
    gy_color c;
    memcpy(&c, f->data, sizeof c);
    gy__box(f->r, gy__tint(c, (uint32_t)(alpha * 255.0f + 0.5f)), 0, 0, 0);
    an_fade_calls++; an_fade_last = alpha;
}
static int t_anim_fade(void) {
    gy_color c = 0xFF3060A0u;
    float prev = 2;
    int f;
    if (!open_at(240, 120)) return 0;
    an_on(GY_MOTION_FULL);
    gy_begin(); gy__fade_add(0x1234u, (gy__ir){ 20, 20, 50, 30 }, 150, GY__LAY_TIP, an_fade_draw, &c, sizeof c); gy_end();
    CHECK(an_fade_calls == 1 && an_fade_last == 1.0f && gy_anim_busy(), "the closing frame did not draw it at full");
    for (f = 0; f < 30 && gy_anim_busy(); f++) {
        tick(16); gy_begin(); gy_end();
        if (gy_anim_busy()) { CHECK(an_fade_last < prev, "the fade did not fall"); prev = an_fade_last; }
    }
    CHECK(!gy_anim_busy() && f >= 9 && f <= 11, "%d frames for 150 ms", f);
    gy_begin(); gy__fade_add(0x1234u, (gy__ir){ 20, 20, 50, 30 }, 150, GY__LAY_TIP, an_fade_draw, &c, sizeof c); gy__fade_drop(0x1234u); gy_end();
    CHECK(!gy_anim_busy(), "a dropped fade still draws");
    gy_motion(GY_MOTION_OFF); an_fade_calls = 0;
    gy_begin(); gy__fade_add(0x99u, (gy__ir){ 20, 20, 50, 30 }, 150, GY__LAY_TIP, an_fade_draw, &c, sizeof c); gy_end();
    CHECK(an_fade_calls == 0 && !gy_anim_busy(), "motion off: a fade ran");
    LOG("a closed thing fades over %d frames, a reopen drops it, off: none; ", f);
    an_off();
    return 1;
}

/* settled = motion off, to the pixel: a tween at rest draws what motion off draws */
static int t_anim_settled(void) {
    uint64_t h[2];
    int k, f;
    for (k = 0; k < 2; k++) {
        const uint32_t *p;
        int i, n;
        if (!open_at(240, 120)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        an_tv = 0; an_tr = (gy_rect){ 10, 10, 40, 20 }; an_tc = 0xFF204060u; an_scene();
        tick(16); an_tr = (gy_rect){ 100, 50, 70, 30 }; an_tc = 0xFF608040u; an_scene();
        for (f = 0; f < 40 && gy_anim_busy(); f++) { tick(16); an_scene(); }
        tick(16); an_scene();
        p = gy_pixels(); n = gy_width() * gy_height();
        for (h[k] = 1469598103934665603ull, i = 0; i < n; i++) h[k] = (h[k] ^ p[i]) * 1099511628211ull;
        an_off();
    }
    CHECK(h[0] == h[1], "the settled picture differs from motion off");
    LOG("settled picture equals motion off; ");
    return 1;
}
#define ANIM_TEST_ROWS \
    { "anim_ease", t_anim_ease, 1 }, \
    { "anim_tween", t_anim_tween, 1 }, \
    { "anim_policy", t_anim_policy, 1 }, \
    { "anim_spring", t_anim_spring, 1 }, \
    { "anim_fade", t_anim_fade, 1 }, \
    { "anim_settled", t_anim_settled, 1 },
