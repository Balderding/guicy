/* anp1_tests.inc - 0.10 P1, controls feedback (plans/plan-animation.md items 6, 7, 9-15, 31, 32, 36): the
   buttons, checks, switches, radios, sliders and progress bars ease, the spinner, skeleton and busy bar run
   only while drawn, gy_count counts, gy_shake shakes. All on the fake clock, off screen. Included into
   gytest.c after anim_tests.inc (its an_on / an_off; v1_tests.inc's LOG, CHECK, open_at, tick). */
typedef char p1_mc_match[GY__P1_MOVE == GY__MC_MOVE && GY__P1_FADE == GY__MC_FADE && GY__P1_COLOUR == GY__MC_COLOUR && GY__P1_LOOP == GY__MC_LOOP ? 1 : -1];

static int p1_on, p1_chk, p1_sel; static float p1_v, p1_prog; static int p1_cnt, p1_cnt_t;
static void p1_scene(void) {
    gy_begin();
    (void)gy_button("Press");
    (void)gy_switch("Switch", &p1_on);
    (void)gy_check("Check", &p1_chk);
    (void)gy_radio("One", &p1_sel, 0);
    (void)gy_radio("Two", &p1_sel, 1);
    (void)gy_slider("Slide", &p1_v, 0, 1);
    gy_progress(p1_prog);
    p1_cnt = gy_count("count", p1_cnt_t, 200);
    gy_end();
}
static uint64_t p1_hash(void) {
    const uint32_t *p = gy_pixels();
    int i, n = gy_width() * gy_height();
    uint64_t h = 1469598103934665603ull;
    for (i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
/* the start, then every state flipped by the app and the mouse on the button: frames while it moves, an
   exact landing, 0 frames after; the settled picture equals motion off's */
static int p1_run(int level, int *frames_out, int *mid_differs, uint64_t *final) {
    uint64_t first = 0;
    int f;
    if (!open_at(320, 300)) return 0;
    an_on(level);
    p1_on = 0; p1_chk = 0; p1_sel = 0; p1_v = 0; p1_prog = 0; p1_cnt_t = 0;
    gy_input_mouse(-100, -100);
    p1_scene(); tick(16); p1_scene();
    p1_on = 1; p1_chk = 1; p1_sel = 1; p1_v = 1; p1_prog = 1; p1_cnt_t = 1000;
    gy_input_mouse(10, 8);                     /* on the button: it eases to hot */
    tick(16); p1_scene();
    *mid_differs = 0;
    for (f = 0; f < 80 && gy_anim_busy(); f++) {
        tick(16); p1_scene();
        if (f == 2) first = p1_hash();
    }
    *frames_out = f;
    tick(16); p1_scene();
    *final = p1_hash();
    if (first && first != *final) *mid_differs = 1;
    CHECK(p1_cnt == 1000, "the count did not land on 1000: %d", p1_cnt);
    gy__c.anim_on = 0; tick(16); p1_scene();
    CHECK(!gy_anim_busy() && !gy__c.anim_on, "a frame asked for after settling (level %d)", level);
    an_off();
    return 1;
}
static int t_anp1_controls(void) {
    int fo, ff, fr, mo, mf, mr;
    uint64_t ho, hf, hr;
    if (!p1_run(GY_MOTION_OFF, &fo, &mo, &ho)) return 0;
    if (!p1_run(GY_MOTION_FULL, &ff, &mf, &hf)) return 0;
    if (!p1_run(GY_MOTION_REDUCED, &fr, &mr, &hr)) return 0;
    CHECK(fo == 0, "motion off: %d frames of motion", fo);
    CHECK(ff >= 8 && ff <= 40 && mf, "full: %d frames (mid picture %s)", ff, mf ? "moved" : "did not move");
    CHECK(fr >= 3 && fr <= 40, "reduced: the colours did not run (%d frames)", fr);
    CHECK(hf == ho && hr == ho, "the settled picture differs from motion off (full %d, reduced %d)", hf == ho, hr == ho);
    LOG("full: moves %d frames and lands; reduced: %d frames (colours only); off: 0; settled = off to the pixel; ", ff, fr);
    return 1;
}

/* the count: values in between while it counts, the target exactly at rest, off: at once */
static int t_anp1_count(void) {
    int v, f, mid = 0;
    if (!open_at(120, 60)) return 0;
    an_on(GY_MOTION_FULL);
    gy_begin(); v = gy_count("n", 0, 200); gy_end();
    tick(16); gy_begin(); v = gy_count("n", 100, 200); gy_end();
    CHECK(v == 0, "the start frame jumped: %d", v);
    tick(100); gy_begin(); v = gy_count("n", 100, 200); gy_end();
    CHECK(v == 88, "at half time: %d, want 88 (ease-out)", v);   /* 100 * (1 - 0.5^3) = 87.5, rounded */
    for (f = 0; f < 30 && gy_anim_busy(); f++) { tick(16); gy_begin(); v = gy_count("n", 100, 200); gy_end(); if (v > 0 && v < 100) mid++; }
    CHECK(v == 100, "not landed: %d", v);
    gy_motion(GY_MOTION_OFF);
    tick(16); gy_begin(); v = gy_count("n", 7, 200); gy_end();
    CHECK(v == 7 && !gy_anim_busy(), "off: %d, not at once", v);
    LOG("counts through %d values, lands exactly, off at once; ", mid);
    an_off();
    return 1;
}

/* the spinner, skeleton and busy bar: frames only while drawn; off: a still picture and no frame */
static int p1_loop_kind;
static void p1_loop_scene(int show) {
    gy_begin();
    if (show) { if (p1_loop_kind == 0) gy_spinner("Loading"); else if (p1_loop_kind == 1) gy_skeleton(100, 12); else gy_progress_busy(); }
    gy_end();
}
static int t_anp1_loops(void) {
    int k;
    for (k = 0; k < 3; k++) {
        uint64_t a, b;
        int i, changed = 0;
        p1_loop_kind = k;
        if (!open_at(200, 60)) return 0;
        an_on(GY_MOTION_FULL);
        p1_loop_scene(1); a = p1_hash();
        for (i = 0; i < 12; i++) { tick(130); p1_loop_scene(1); if (p1_hash() != a) changed = 1; }
        CHECK(changed && gy_anim_busy() && gy__c.anim_on, "kind %d: does not move while drawn", k);
        tick(16); p1_loop_scene(0);
        gy__c.anim_on = 0; tick(16); p1_loop_scene(0);
        CHECK(!gy_anim_busy() && !gy__c.anim_on, "kind %d: frames after it stopped being drawn", k);
        gy_motion(GY_MOTION_OFF);
        tick(16); p1_loop_scene(1); a = p1_hash();
        gy__c.anim_on = 0; tick(500); p1_loop_scene(1); b = p1_hash();
        CHECK(a == b && !gy__c.anim_on && !gy_anim_busy(), "kind %d: off is not still", k);
        an_off();
    }
    LOG("spinner, skeleton, busy bar move only while drawn; off: still, 0 frames; ");
    return 1;
}

/* the shake: the widgets inside move, back home after 300 ms; reduced and off: no shake */
static int p1_shk_go;
static void p1_shk_scene(void) {
    gy_begin();
    if (p1_shk_go) { gy_shake("Name"); p1_shk_go = 0; }
    gy_shake_begin("Name"); (void)gy_button("Name"); gy_shake_end();
    gy_end();
}
static int t_anp1_shake(void) {
    uint64_t rest, h;
    int f, moved = 0, lv;
    for (lv = 0; lv < 3; lv++) {
        static const int lvs[3] = { GY_MOTION_FULL, GY_MOTION_REDUCED, GY_MOTION_OFF };
        if (!open_at(200, 60)) return 0;
        an_on(lvs[lv]);
        gy_input_mouse(-100, -100);
        p1_shk_scene(); tick(16); p1_shk_scene(); rest = p1_hash();
        p1_shk_go = 1; tick(16); p1_shk_scene();
        moved = 0;
        for (f = 0; f < 40 && gy_anim_busy(); f++) { tick(16); p1_shk_scene(); if (p1_hash() != rest) moved++; }
        tick(16); p1_shk_scene(); h = p1_hash();
        CHECK(h == rest, "level %d: not home after the shake", lvs[lv]);
        if (lv == 0) CHECK(moved >= 5 && f >= 15 && f <= 22, "full: moved in %d of %d frames", moved, f);
        else CHECK(moved == 0 && f == 0, "level %d: it shook", lvs[lv]);
        gy__c.anim_on = 0; tick(16); p1_shk_scene();
        CHECK(!gy__c.anim_on, "level %d: a frame after the shake", lvs[lv]);
        an_off();
    }
    LOG("shakes ~300 ms at full, none reduced or off, lands home; ");
    return 1;
}

#define ANP1_TEST_ROWS \
    { "anp1_controls", t_anp1_controls, 1 }, \
    { "anp1_count", t_anp1_count, 1 }, \
    { "anp1_loops", t_anp1_loops, 1 }, \
    { "anp1_shake", t_anp1_shake, 1 },
