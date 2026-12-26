/* p3_tests.inc - 0.10 P3, scrolling and lists in motion (plans/plan-animation.md items 16-19, 24, 25, 34):
   the wheel glide and its exact target, a touchpad's 1:1 steps, gy_scroll_set, a thrown thumb's coast, the
   text box's glide, gy_tree / gy_header folds, the table's sliding selection, gy_list_key rows. All on the
   fake clock, off screen. Included after anim_tests.inc (an_on / an_off); each test turns motion off again. */
static uint64_t p3_hash(void) {
    const uint32_t *p = gy_pixels();
    uint64_t h = 1469598103934665603ull;
    int i, n = gy_width() * gy_height();
    for (i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
/* steps 16 ms until nothing moves; the frames it took (-1: still moving after 200) */
static int p3_settle(scene_fn f) {
    int n;
    for (n = 0; n < 200 && gy_anim_busy(); n++) { tick(16); f(); }
    return n < 200 ? n : -1;
}
static int p3_idle(scene_fn f) { gy__c.anim_on = 0; tick(16); f(); return !gy_anim_busy() && !gy__c.anim_on; }

/* a scroll region of 300 rows */
static gy__ir p3_view;
static int p3_set = -1;
static void p3_scroll_scene(void) {
    int i;
    gy_begin();
    gy_scroll_begin("p3s", 200);
    p3_view = gy__c.clips[GY__L.clip];
    for (i = 0; i < 300; i++) gy_text("row %d", i);
    if (p3_set >= 0) { gy_scroll_set(p3_set); p3_set = -1; }
    gy_scroll_end();
    gy_end();
}
static double p3_off(void) { return gy__soff(gy__state(gy__id("p3s"))); }

static int t_p3_wheel(void) {
    double step, o0, mid, want;
    int f, k;
    uint64_t h[2];
    for (k = 1; k >= 0; k--) {                 /* motion on, then off: the same place and picture */
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_input_mouse(60, 80);
        frames(p3_scroll_scene, 2);
        step = (double)(GY__S.row_h * 3);
        o0 = p3_off();
        tick(16); gy_input_wheel(-1); p3_scroll_scene();
        if (k) {
            CHECK(p3_off() == o0 && gy_anim_busy(), "the notch frame: offset %g (want %g still), busy %d", p3_off(), o0, gy_anim_busy());
            tick(32); p3_scroll_scene(); mid = p3_off();
            CHECK(mid > o0 && mid < o0 + step, "mid-glide offset %g not between %g and %g", mid, o0, o0 + step);
            gy_input_wheel(-1); tick(16); p3_scroll_scene();   /* two more notches mid-glide */
            gy_input_wheel(-1); tick(16); p3_scroll_scene();
        } else {
            CHECK(p3_off() == o0 + step && !gy_anim_busy(), "motion off: the notch did not jump (%g)", p3_off());
            gy_input_wheel(-1); tick(16); p3_scroll_scene();
            gy_input_wheel(-1); tick(16); p3_scroll_scene();
        }
        f = p3_settle(p3_scroll_scene);
        want = o0 + 3 * step;
        CHECK(f >= 0 && p3_off() == want, "landed at %.17g after %d frames, want %.17g exactly", p3_off(), f, want);
        CHECK(p3_idle(p3_scroll_scene), "a frame asked for after the glide settled");
        if (k) LOG("3 notches glide in %d frames to exactly %g px, then 0 frames; ", f + 3, want);
        p3_scroll_scene(); h[k] = p3_hash();
        /* a touchpad's step (under a notch) goes 1:1, at once */
        o0 = p3_off(); tick(16); gy_input_wheel(-0.25f); p3_scroll_scene();
        CHECK(p3_off() == o0 + 0.25 * step && !gy_anim_busy(), "a touchpad step did not go 1:1 (%g -> %g)", o0, p3_off());
        an_off();
    }
    CHECK(h[0] == h[1], "the settled picture differs from motion off");
    LOG("touchpad 1:1; settled picture equals motion off; ");
    return 1;
}

/* REDUCED and Windows' animation effects off: a notch and gy_scroll_set jump */
static int t_p3_policy(void) {
    double o0;
    int lv;
    for (lv = 0; lv < 2; lv++) {
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(lv ? GY_MOTION_REDUCED : GY_MOTION_FULL);
        if (!lv) an_win = 0;
        gy_input_mouse(60, 80);
        frames(p3_scroll_scene, 2);
        o0 = p3_off();
        tick(16); gy_input_wheel(-1); p3_scroll_scene();
        CHECK(p3_off() == o0 + GY__S.row_h * 3 && !gy_anim_busy(), "%s: the notch glided", lv ? "reduced" : "Windows off");
        tick(16); p3_set = 0; p3_scroll_scene();
        CHECK(p3_off() == 0 && !gy_anim_busy(), "%s: gy_scroll_set glided", lv ? "reduced" : "Windows off");
        an_off();
    }
    LOG("reduced and Windows off: notches and gy_scroll_set jump; ");
    return 1;
}

/* gy_scroll_set glides to its place and lands exactly */
static int t_p3_scroll_set(void) {
    int f;
    gy_shutdown();
    if (!open_at(320, 320)) return 0;
    an_on(GY_MOTION_FULL);
    frames(p3_scroll_scene, 2);
    tick(16); p3_set = 1000; p3_scroll_scene();
    tick(16); p3_scroll_scene();
    CHECK(p3_off() > 0 && p3_off() < 1000.0 * gy__c.scale && gy_anim_busy(), "gy_scroll_set did not glide (%g)", p3_off());
    f = p3_settle(p3_scroll_scene);
    CHECK(f >= 0 && p3_off() == 1000.0 * gy__c.scale, "gy_scroll_set landed at %g", p3_off());
    CHECK(p3_idle(p3_scroll_scene), "a frame after gy_scroll_set settled");
    LOG("gy_scroll_set glides, lands exactly in %d frames; ", f + 1);
    an_off();
    return 1;
}

/* the thumb: held it follows 1:1; thrown and let go it coasts on, stops at a place, then no frames */
static int t_p3_fling(void) {
    int x, y, i, f;
    double at, end;
    gy__tw *w;
    gy_shutdown();
    if (!open_at(320, 320)) return 0;
    an_on(GY_MOTION_FULL);
    frames(p3_scroll_scene, 2);
    x = p3_view.x + p3_view.w - GY__S.scroll / 2; y = p3_view.y + 8;
    gy_input_mouse(x, y); tick(16); p3_scroll_scene();
    gy_input_button(0, 1); tick(16); p3_scroll_scene();
    for (i = 0; i < 4; i++) { y += 12; gy_input_mouse(x, y); tick(16); p3_scroll_scene(); }
    at = p3_off();
    CHECK(at > 0 && !gy_anim_busy(), "the held thumb did not move 1:1 (%g, busy %d)", at, gy_anim_busy());
    gy_input_button(0, 0); tick(16); p3_scroll_scene();
    w = gy__tw_get(gy__id("p3s") ^ GY__P3_SC);
    CHECK(gy_anim_busy() && w && w->x[1] > at, "let go while moving: no coast (target %g, at %g)", w ? w->x[1] : 0, at);
    end = w ? w->x[1] : 0;
    tick(16); p3_scroll_scene();
    CHECK(p3_off() > at && p3_off() < end, "coasting: %g not between %g and %g", p3_off(), at, end);
    f = p3_settle(p3_scroll_scene);
    CHECK(f >= 0 && f < 100 && p3_off() <= end && p3_off() > end - 4 * gy__c.scale && p3_off() == w->x[1], "the coast stopped at %g (aimed at %g) after %d frames", p3_off(), end, f);
    end = p3_off();
    CHECK(p3_idle(p3_scroll_scene), "a frame after the coast");
    /* held still, then let go: no coast */
    gy_input_button(0, 1); tick(16); p3_scroll_scene();
    tick(200); p3_scroll_scene();
    gy_input_button(0, 0); tick(16); p3_scroll_scene();
    CHECK(!gy_anim_busy(), "a thumb let go at rest coasted");
    LOG("thrown thumb coasts %.0f px in %d frames and stops exactly; at rest no coast; ", end - at, f + 1);
    an_off();
    return 1;
}

/* a text box: a notch glides (drawn), the scroll value is the exact target at once */
static gy_textdoc p3_doc;
static char p3_buf[8192];
static void p3_tb_scene(void) { gy_begin(); gy_textbox("p3tb", &p3_doc, 200, 0); gy_end(); }
static int t_p3_textbox(void) {
    uint64_t h[2];
    int k, f, i, n;
    for (n = 0, i = 0; i < 200; i++) { gy__fmt(p3_buf + n, (int)sizeof p3_buf - n, "line %d\n", i); n = gy__strlen(p3_buf); }
    for (k = 1; k >= 0; k--) {
        static char text[8192];
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy__memcpy(text, p3_buf, (size_t)n + 1);
        gy__memset(&p3_doc, 0, sizeof p3_doc);
        p3_doc.buf = text; p3_doc.cap = (int)sizeof text; p3_doc.len = -1;
        gy_input_mouse(60, 60);
        frames(p3_tb_scene, 2);
        tick(16); gy_input_wheel(-2); p3_tb_scene();
        CHECK(p3_doc.scroll_y > 0, "the wheel did not scroll the text box");
        if (k) { tick(16); p3_tb_scene(); CHECK(gy_anim_busy(), "the text box did not glide"); }
        f = p3_settle(p3_tb_scene);
        CHECK(f >= 0 && p3_idle(p3_tb_scene), "the text box did not settle");
        p3_tb_scene(); h[k] = p3_hash();
        an_off();
    }
    CHECK(h[0] == h[1], "the text box's settled picture differs from motion off");
    LOG("text box glides, settles to the motion-off picture; ");
    return 1;
}

/* gy_tree and gy_header: the rows below follow the fold; at rest exactly as 0.9; shutting still draws the
   children for the fold, then returns 0 */
static int p3_open_ret, p3_after_y;
static void p3_tree_scene(void) {
    gy_begin();
    p3_open_ret = gy_tree("p3tree");
    if (p3_open_ret) { gy_text("a"); gy_text("b"); gy_text("c"); gy_tree_end(); }
    if (gy_header("p3head")) { gy_text("h1"); gy_header_end(); }
    gy_text("after");
    p3_after_y = gy__c.last.y;
    gy_end();
}
static int t_p3_tree(void) {
    int y0, y1, mid, f, k;
    uint64_t h[2];
    for (k = 1; k >= 0; k--) {
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_input_mouse(-100, -100);
        frames(p3_tree_scene, 2);
        y0 = p3_after_y;
        gy__state(gy__id("p3tree"))->i0 = 1; tick(16); p3_tree_scene();
        if (k) {
            tick(48); p3_tree_scene(); mid = p3_after_y;
            CHECK(gy_anim_busy() && mid > y0, "the tree did not start to open (y %d from %d)", mid, y0);
        }
        f = p3_settle(p3_tree_scene);
        y1 = p3_after_y;
        CHECK(f >= 0 && y1 > y0 && p3_idle(p3_tree_scene), "the tree did not settle open");
        if (k) CHECK(mid < y1, "mid-open y %d is not below the open %d", mid, y1);
        p3_tree_scene(); h[k] = p3_hash();
        gy__state(gy__id("p3tree"))->i0 = 0; tick(16); p3_tree_scene();
        if (k) {
            tick(48); p3_tree_scene();
            CHECK(p3_open_ret == 1 && p3_after_y < y1 && p3_after_y > y0, "folding: returned %d, y %d (between %d and %d)", p3_open_ret, p3_after_y, y0, y1);
        }
        f = p3_settle(p3_tree_scene);
        p3_tree_scene();
        CHECK(f >= 0 && p3_open_ret == 0 && p3_after_y == y0, "the tree did not fold shut (ret %d, y %d, want %d)", p3_open_ret, p3_after_y, y0);
        CHECK(p3_idle(p3_tree_scene), "a frame after the fold");
        an_off();
    }
    CHECK(h[0] == h[1], "the open tree's settled picture differs from motion off");
    LOG("tree opens and folds, rows below follow, settled picture equals motion off; ");
    return 1;
}

/* a table's selected row: the fill slides on a key, the picture at rest is motion off's */
static gy_table p3_t;
static void p3_table_scene(void) {
    int i;
    gy_begin();
    gy_table_begin("p3t", &p3_t, 240);
    for (i = p3_t.first; i <= p3_t.last; i++) { gy_table_row(i); gy_table_text("r%d", i); }
    gy_table_end();
    gy_end();
}
static int t_p3_table(void) {
    uint64_t h[2];
    int k, f;
    for (k = 1; k >= 0; k--) {
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_table_init(&p3_t, NULL, 0, 100000, 0);
        p3_t.cursor = 2;
        gy_input_mouse(-100, -100);
        frames(p3_table_scene, 2);
        tick(16); p3_t.cursor = 5; p3_table_scene();
        if (k) { tick(48); p3_table_scene(); CHECK(GY__TB.selmv == 1 && gy_anim_busy(), "the selection fill did not slide"); }
        f = p3_settle(p3_table_scene);
        CHECK(f >= 0 && p3_idle(p3_table_scene), "the selection did not settle");
        p3_table_scene(); h[k] = p3_hash();
        an_off();
    }
    CHECK(h[0] == h[1], "the table's settled picture differs from motion off");
    LOG("table selection slides; settled picture equals motion off; ");
    return 1;
}

/* 100,000 rows: notches mid-glide sum exactly, deep in the table */
static int t_p3_table_wheel(void) {
    gy__st *sb;
    double o0, want;
    int i, f;
    gy_shutdown();
    if (!open_at(320, 320)) return 0;
    an_on(GY_MOTION_FULL);
    gy_table_init(&p3_t, NULL, 0, 100000, 0);
    gy_input_mouse(60, 100);
    frames(p3_table_scene, 2);
    sb = gy__state(gy__id("p3t") ^ 0xB0D1u);
    gy__soff_set(sb, 1234567.0); frames(p3_table_scene, 2);
    o0 = gy__soff(sb);
    for (i = 0; i < 7; i++) { gy_input_wheel(-1); tick(16); p3_table_scene(); }
    f = p3_settle(p3_table_scene);
    want = o0 + 7.0 * GY__S.row_h * 3;
    CHECK(f >= 0 && gy__soff(sb) == want, "100,000 rows: 7 notches at %g landed at %.17g, want %.17g", o0, gy__soff(sb), want);
    CHECK(p3_idle(p3_table_scene), "a frame after the table settled");
    LOG("100,000 rows: 7 notches mid-glide land exactly; ");
    an_off();
    return 1;
}

/* gy_list_key: a row put in at the top grows; the rows below slide down and land on their places; a row
   taken out: the rows below slide up; a swap slides both */
static int p3_order[8], p3_n, p3_y[8];
static void p3_list_scene(void) {
    int i;
    gy_begin();
    for (i = 0; i < p3_n; i++) { gy_list_key(p3_order[i]); gy_text("item %d", p3_order[i]); p3_y[i] = gy__c.last.y; }
    gy_list_key_end();
    gy_text("after");
    gy_end();
}
static int t_p3_list_key(void) {
    int i, f, nat[8], moved;
    gy_shutdown();
    if (!open_at(320, 320)) return 0;
    an_on(GY_MOTION_FULL);
    gy_input_mouse(-100, -100);
    for (i = 0; i < 4; i++) p3_order[i] = 10 + i;
    p3_n = 4;
    frames(p3_list_scene, 2);
    CHECK(!gy_anim_busy(), "the first frames of a list moved");
    for (i = 0; i < 4; i++) nat[i] = p3_y[i];
    for (i = 4; i > 0; i--) p3_order[i] = p3_order[i - 1];   /* a new row at the top */
    p3_order[0] = 99; p3_n = 5;
    tick(16); p3_list_scene();
    CHECK(gy_anim_busy() && p3_y[1] == nat[0], "insert: the row below did not start from its old place (%d, want %d)", p3_y[1], nat[0]);
    tick(64); p3_list_scene();
    CHECK(p3_y[1] > nat[0] && p3_y[1] < nat[1], "insert: mid-slide y %d not between %d and %d", p3_y[1], nat[0], nat[1]);
    f = p3_settle(p3_list_scene);
    CHECK(f >= 0 && p3_y[1] == nat[1] && p3_y[4] == nat[3] + (nat[1] - nat[0]), "insert: did not land (%d)", p3_y[1]);
    CHECK(p3_idle(p3_list_scene), "insert: a frame after settling");
    /* swap the last two */
    i = p3_order[3]; p3_order[3] = p3_order[4]; p3_order[4] = i;
    for (i = 0; i < 5; i++) nat[i] = p3_y[i];
    tick(16); p3_list_scene();
    moved = p3_y[3] == nat[4] && p3_y[4] == nat[3];
    CHECK(moved && gy_anim_busy(), "swap: the rows did not start from their old places");
    f = p3_settle(p3_list_scene);
    CHECK(f >= 0 && p3_y[3] == nat[3] && p3_y[4] == nat[4], "swap: did not land");
    /* take out the top row */
    for (i = 0; i < 4; i++) p3_order[i] = p3_order[i + 1];
    p3_n = 4;
    tick(16); p3_list_scene();
    CHECK(p3_y[0] == nat[1] && gy_anim_busy(), "remove: the row below did not start from its old place");
    f = p3_settle(p3_list_scene);
    CHECK(f >= 0 && p3_y[0] == nat[0] && p3_idle(p3_list_scene), "remove: did not land");
    /* motion off: every change at once */
    an_off();
    p3_order[0] = 77; tick(16); p3_list_scene();
    CHECK(!gy_anim_busy() && p3_y[0] == nat[0], "motion off: a keyed row moved");
    LOG("keyed rows: insert grows and slides, swap slides, remove closes; exact landings, then 0 frames; ");
    return 1;
}

#define P3_TEST_ROWS \
    { "p3_wheel", t_p3_wheel, 1 }, \
    { "p3_policy", t_p3_policy, 1 }, \
    { "p3_scroll_set", t_p3_scroll_set, 1 }, \
    { "p3_fling", t_p3_fling, 1 }, \
    { "p3_textbox", t_p3_textbox, 1 }, \
    { "p3_tree", t_p3_tree, 1 }, \
    { "p3_table", t_p3_table, 1 }, \
    { "p3_table_wheel", t_p3_table_wheel, 1 }, \
    { "p3_list_key", t_p3_list_key, 1 },
