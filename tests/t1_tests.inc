/* t1_tests.inc - T1: drop zones for title drags (plans/t1.md 4 and its Master Control wave B review).
   Included by gytest.c after l1_tests.inc and g2_tests.inc. Scenes: t1_scene (t_scene's four tiles,
   with click and key counters), l1_scene (Side, Main, Log), t1p_scene (l1's three and Pad). The zone
   tests run t1_scene at 1100 x 700: at 720 x 460 a 173 px tile has no room for a side split. */

static char g_root[MAX_PATH];                  /* (gytest.c defines it below: the repo folder) */
static struct { int clicks[4], before, after, esc, ctx; const char *extra[4]; int nextra; } T1;
static void t1_scene(void) {
    static const char *const names[] = { "Picker", "Preview", "Log", "Settings" };
    int i;
    gy_begin();
    if (T1.ctx) {                              /* a context popup opened before the first tile (t1_cancel) */
        gy_button("ctx");
        if (gy_context_begin()) { gy_menu_item("One"); gy_context_end(); }
    }
    if (gy_key_pressed(GY_KEY_ESC)) T1.esc++;  /* the app's own keys, before its first gy_tile */
    if (gy_key_pressed(GY_KEY_ENTER) || gy_key_pressed(GY_KEY_TAB) || gy_key_pressed(GY_KEY_LEFT) || gy_key_pressed(GY_KEY_RIGHT)
        || gy_key_pressed(GY_KEY_UP) || gy_key_pressed(GY_KEY_DOWN) || gy_key_pressed('M')) T1.before++;
    for (i = 0; i < 4; i++)
        if (gy_tile(names[i])) {
            gy_text("%s", names[i]);
            if (gy_button(names[i])) T1.clicks[i]++;
        }
    for (i = 0; i < T1.nextra; i++) if (gy_tile(T1.extra[i])) gy_text("%s", T1.extra[i]);
    if (gy_key_pressed(GY_KEY_ENTER) || gy_key_pressed(GY_KEY_TAB) || gy_key_pressed(GY_KEY_LEFT) || gy_key_pressed(GY_KEY_RIGHT)
        || gy_key_pressed(GY_KEY_UP) || gy_key_pressed(GY_KEY_DOWN) || gy_key_pressed(GY_KEY_ESC)) T1.after++;
    gy_end();
}
static scene_fn t1_f = t1_scene;
static int t1_open_at(int w, int h) {
    memset(&T1, 0, sizeof T1);
    t1_f = t1_scene;
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(1);
    gy_input_mouse(-100, -100);
    gy_tile_close("Extra");
    frames(t1_scene, 3);
    return 1;
}
static int t1_open(void) { return t1_open_at(1400, 900); }
static int t1_t(const char *nm) { return gy__tile_find(gy__hash(nm, 0x711E)); }
static void t1_press(int x, int y) { tick(450); gy_input_mouse(x, y); t1_f(); gy_input_button(0, 1); t1_f(); }
static void t1_move(int x, int y) { gy_input_mouse(x, y); t1_f(); }
static void t1_up(void) { gy_input_button(0, 0); t1_f(); }
static void t1_rest(void) { gy_input_mouse(-100, -100); t1_f(); t1_f(); }
static int t1_settle(void) { int n = 0; while (gy__c.passes > 0 && n < 20) { gy__c.passes--; t1_f(); n++; } return n; }   /* the passes asked for, run as gy_frame runs them */
static void t1_save(char *b) { if (!gy_tiles_save(b, GY__LINE_MAX)) strcpy(b, "(save failed)"); }
static void t1_title(const char *nm, int *x, int *y) {   /* the tab with nm's name in its leaf's title bar */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    gy__ir r = l1_r(nm);
    *x = r.x + 20; *y = r.y + gy__c.rs.title / 2;
    for (i = 0; i < n; i++)
        if (!strcmp(tx[i].s, nm) && (int)tx[i].r.y >= r.y && (int)tx[i].r.y < r.y + gy__c.rs.title && (int)tx[i].r.x >= r.x && (int)tx[i].r.x < r.x + r.w) {
            *x = (int)tx[i].r.x + (int)tx[i].r.w / 2; *y = (int)tx[i].r.y + (int)tx[i].r.h / 2; return;
        }
}
/* a point in zone z of tile nm's leaf: its guide's centre when it shows guides, else a point of the zone's region */
static void t1_zone_xy(const char *nm, int z, int *x, int *y) {
    gy__ir r = l1_r(nm), q;
    if (gy__guides_on(r) && z >= GY__Z_LEFT && z <= GY__Z_MID) { q = gy__guide_r(r, z); *x = q.x + q.w / 2; *y = q.y + q.h / 2; return; }
    *x = r.x + r.w / 2; *y = r.y + r.h / 2;
    if (z == GY__Z_LEFT) *x = r.x + r.w / 10; else if (z == GY__Z_RIGHT) *x = r.x + r.w - r.w / 10;
    else if (z == GY__Z_TOP) *y = r.y + r.h / 10; else if (z == GY__Z_BOTTOM) *y = r.y + r.h - r.h / 10;
}
static void t1_drag_to(const char *nm, int x, int y) {   /* press on nm's tab, move there in two steps, one more frame */
    int x0, y0;
    t1_title(nm, &x0, &y0);
    t1_press(x0, y0); t1_move((x0 + x) / 2, (y0 + y) / 2); t1_move(x, y); t1_f();
}
static int t1_tree_ok(void) { int i; if (gy__tn_check()) return 0; for (i = 0; i < gy__c.ntl; i++) if (!gy__c.tl[i].hidden && gy__c.tl[i].seen >= 0 && gy__tile_leaf(i) < 0) return 0; return 1; }
static int t1_req(gy__ir a, gy__ir b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
#define T1R(r) (r).x, (r).y, (r).w, (r).h
static const char *const t1_zn[GY__Z_COUNT] = { "none", "left", "right", "top", "bottom", "mid", "edge_l", "edge_r", "edge_t", "edge_b" };

/* 1. a click on a title moves nothing; the drag starts at 4 DIPs */
static int t_t1_threshold(void) {
    int f, x, y, L, a0;
    char a[2048];
    for (f = 1; f <= 2; f++) {
        if (!t1_open()) return 0;
        gy_scale_set((float)f); frames(t1_scene, 2);
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y); t1_up(); t1_rest();
        L = l1_leaf("Picker");
        CHECK(L >= 0 && L == l1_leaf("Log") && gy__c.tn[L].ntabs == 2, "factor %d: Log did not stack onto Picker", f);
        a0 = gy__c.tn[L].active;
        t1_title(gy__c.tl[gy__c.tn[L].tabs[!a0]].name, &x, &y);
        t1_save(a); tick(2100); t1_f();
        t1_press(x, y); t1_move(x + 3 * f, y);
        CHECK(gy__c.td.tile >= 0 && gy__c.td.on == 0, "factor %d: 3 DIPs: tile %d on %d", f, gy__c.td.tile, gy__c.td.on);
        t1_up(); t1_rest();
        CHECK(gy__c.tn[L].ntabs == 2 && gy__c.tn[L].active == !a0 && !gy__c.lock_msg[0] && gy__c.td.tile == -1, "factor %d: a 3-DIP click: active %d (want %d), note \"%s\"", f, gy__c.tn[L].active, !a0, gy__c.lock_msg);
        t1_title(gy__c.tl[gy__c.tn[L].tabs[a0]].name, &x, &y);   /* the other tab, not active now */
        t1_press(x, y); t1_move(x + 4 * f, y);
        CHECK(gy__c.td.on == 1 && gy__c.active == GY__DRAG_ID(gy__c.tn[L].tabs[a0]), "factor %d: 4 DIPs: on %d", f, gy__c.td.on);
        t1_move(x, y);                         /* back over the tab it was pressed on */
        t1_up(); t1_rest();
        CHECK(l1_leaf("Log") != l1_leaf("Picker") || gy__c.tn[L].active == !a0, "factor %d: the release after 4 DIPs counted as a tab click", f);
        LOG("factor %d: 3 DIPs a click, 4 DIPs a drag (%d px); ", f, gy__dip(4));
    }
    if (!l1_open(GY_LOCK_MOVE)) return 0;
    t1_f = l1_scene;
    t1_title("Side", &x, &y);
    t1_press(x, y); t1_move(x + 3, y); t1_up(); t1_rest();
    CHECK(!gy__c.lock_msg[0], "a 3-DIP click on a MOVE-locked title showed \"%s\"", gy__c.lock_msg);
    t1_press(x, y); t1_move(x + 4, y);
    CHECK(!strcmp(gy__c.lock_msg, "Locked: Side") && gy__c.td.tile == -1, "4 DIPs on a MOVE-locked title: \"%s\", tile %d", gy__c.lock_msg, gy__c.td.tile);
    t1_up(); t1_rest();
    return 1;
}

/* 2. the zone under every probe point is the 2.3 formula (guides, strips, middle box, diagonals) */
static int t1_zone_want(int L, int mx, int my) {
    gy__ir r = gy__c.tn[L].r;
    int g = gy__c.rs.title, s = gy__c.rs.gap, cx = r.x + r.w / 2, cy = r.y + r.h / 2, z, dx, dy;
    if (r.w >= 5 * g && r.h >= 5 * g)
        for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) {
            int qx = cx - g / 2 + (z == GY__Z_LEFT ? -(g + s) : z == GY__Z_RIGHT ? g + s : 0), qy = cy - g / 2 + (z == GY__Z_TOP ? -(g + s) : z == GY__Z_BOTTOM ? g + s : 0);
            if (mx >= qx && mx < qx + g && my >= qy && my < qy + g) return z;
        }
#ifdef GUICY_TILING_FULL
    {   gy__ir A = gy__tile_area();
        int d = 2 * gy__c.rs.split;
        if (mx >= A.x && mx < A.x + d && my >= A.y && my < A.y + A.h) return GY__Z_EDGE_L;
        if (mx >= A.x + A.w - d && mx < A.x + A.w && my >= A.y && my < A.y + A.h) return GY__Z_EDGE_R;
        if (mx >= A.x + d && mx < A.x + A.w - d && my >= A.y && my < A.y + d) return GY__Z_EDGE_T;
        if (mx >= A.x + d && mx < A.x + A.w - d && my >= A.y + A.h - d && my < A.y + A.h) return GY__Z_EDGE_B; }
#endif
    if (mx >= r.x + r.w * 3 / 10 && mx < r.x + r.w * 3 / 10 + r.w * 4 / 10 && my >= r.y + r.h * 3 / 10 && my < r.y + r.h * 3 / 10 + r.h * 4 / 10) return GY__Z_MID;
    dx = mx - cx; dy = my - cy;
    if (abs(dx) * r.h >= abs(dy) * r.w) return dx < 0 ? GY__Z_LEFT : GY__Z_RIGHT;
    return dy < 0 ? GY__Z_TOP : GY__Z_BOTTOM;
}
static int t_t1_zone_geom(void) {
    static const float fs[3] = { 1, 1.5f, 2 };
    int k, x, y, z, L, bad = 0, n = 0, hit[GY__Z_COUNT];
    memset(hit, 0, sizeof hit);
    for (k = 0; k < 3; k++) {
        if (!l1_open(0)) return 0;
        gy_scale_set(fs[k]); frames(l1_scene, 2);
        L = l1_leaf("Main");
        for (y = gy__c.tn[L].r.y; y < gy__c.tn[L].r.y + gy__c.tn[L].r.h; y += 4)
            for (x = gy__c.tn[L].r.x; x < gy__c.tn[L].r.x + gy__c.tn[L].r.w; x += 4) {
                gy_input_mouse(x, y);
                z = gy__zone_at(L); n++; hit[z]++;
                if (z != t1_zone_want(L, x, y)) { if (bad < 3) LOG("(%d,%d) at %.2f: zone %d, the formula %d; ", x, y, (double)fs[k], z, t1_zone_want(L, x, y)); bad++; }
            }
        for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) {   /* the guide rects, against 2.5 written out */
            gy__ir q = gy__guide_r(gy__c.tn[L].r, z), r = gy__c.tn[L].r;
            int g = gy__c.rs.title, s = gy__c.rs.gap;
            CHECK(q.w == g && q.h == g && q.x == r.x + r.w / 2 - g / 2 + (z == GY__Z_LEFT ? -(g + s) : z == GY__Z_RIGHT ? g + s : 0)
                  && q.y == r.y + r.h / 2 - g / 2 + (z == GY__Z_TOP ? -(g + s) : z == GY__Z_BOTTOM ? g + s : 0), "factor %.2f: guide %d at %d,%d %dx%d", (double)fs[k], z, T1R(q));
        }
    }
    CHECK(!bad, "%d of %d probes differ from the formula", bad, n);
    for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) CHECK(hit[z] > 0, "zone %s never hit", t1_zn[z]);
    if (!l1_open_w(0, 200, 520, 125)) return 0;   /* a tile under 5 guides tall: no guides, the regions alone */
    L = l1_leaf("Main");
    CHECK(!gy__guides_on(gy__c.tn[L].r), "a %dx%d tile shows guides", gy__c.tn[L].r.w, gy__c.tn[L].r.h);
    for (y = gy__c.tn[L].r.y; y < gy__c.tn[L].r.y + gy__c.tn[L].r.h; y += 4)
        for (x = gy__c.tn[L].r.x; x < gy__c.tn[L].r.x + gy__c.tn[L].r.w; x += 4) { gy_input_mouse(x, y); if (gy__zone_at(L) != t1_zone_want(L, x, y)) bad++; n++; }
    CHECK(!bad, "%d probes on the small tile differ", bad);
    LOG("%d probes at factors 1, 1.5, 2 and a small tile: every zone the formula's (left %d right %d top %d bottom %d mid %d); ", n,
        hit[1], hit[2], hit[3], hit[4], hit[5]);
    gy_input_mouse(-100, -100); frames(l1_scene, 2);
    return 1;
}

/* 3. each zone: the preview is the result, to the pixel; mid-drag nothing hovers, nothing clicks */
static int t1_zone_run(int z, int release, gy__ir *prev, char *before, char *after) {
    int x, y, t;
    if (!t1_open()) return 0;
    t = t1_t("Log");
    t1_save(before);
    t1_zone_xy("Picker", z, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.td.on && gy__c.td.target == l1_leaf("Picker") && gy__c.td.zone == z && gy__c.td.verdict == GY__DV_OK,
          "zone %s: on %d, target %d (Picker %d), zone %d, verdict %d", t1_zn[z], gy__c.td.on, gy__c.td.target, l1_leaf("Picker"), gy__c.td.zone, gy__c.td.verdict);
    CHECK(gy__c.active == GY__DRAG_ID(t), "zone %s: active %x, not the drag's id", t1_zn[z], gy__c.active);
    *prev = gy__c.td.prev;
    if (!release) return 1;
    t1_up(); t1_rest();
    t1_save(after);
    CHECK(t1_req(l1_r("Log"), *prev), "zone %s: Log at %d,%d %dx%d, the preview was %d,%d %dx%d", t1_zn[z], T1R(l1_r("Log")), T1R(*prev));
    CHECK(strcmp(before, after) && t1_tree_ok(), "zone %s: the line did not change or the tree is bad: %s", t1_zn[z], after);
    return 1;
}
static int t1_zone_test(int z) {
    static char a[2048], b[2048];
    gy__ir p;
    if (!t1_zone_run(z, 1, &p, a, b)) return 0;
    LOG("%s: Log at %d,%d %dx%d = the preview; %s; ", t1_zn[z], T1R(p), b);
    if (z == GY__Z_LEFT) {                     /* over Picker's button and its divider mid-drag: nothing hot, no resize arrow, no click */
        const gy_test_text *tx;
        int n, i, bx = -1, by = -1, dvx;
        if (!t1_zone_run(z, 0, &p, a, b)) return 0;
        n = gy_test_texts(&tx);
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "Picker") && (int)tx[i].r.y > l1_r("Picker").y + gy__c.rs.title + gy__c.rs.row_h) { bx = (int)tx[i].r.x + 4; by = (int)tx[i].r.y + 4; }
        CHECK(bx >= 0, "no Picker button found");
        t1_move(bx, by); t1_f();
        CHECK(gy__c.active == GY__DRAG_ID(t1_t("Log")) && gy__c.cur_shape == NULL, "over the button: active %x, a cursor shape set", gy__c.active);
        dvx = l1_r("Picker").x + l1_r("Picker").w + gy__c.rs.split / 2;
        t1_move(dvx, l1_r("Picker").y + l1_r("Picker").h / 2);
        CHECK(gy__c.cur_shape == NULL, "over the Picker|Settings divider the resize arrow was asked for");
        t1_move(bx, by); t1_up(); t1_rest();
        CHECK(T1.clicks[0] == 0, "the release over Picker's button clicked it");
        LOG("mid-drag over the button and the divider: the drag's id held, no arrow, no click; ");
    }
    return t1_zone_run(z, 0, &p, a, b);        /* the picture: the guides and the preview, held */
}
static int t_t1_zone_left(void) { return t1_zone_test(GY__Z_LEFT); }
static int t_t1_zone_right(void) { return t1_zone_test(GY__Z_RIGHT); }
static int t_t1_zone_top(void) { return t1_zone_test(GY__Z_TOP); }
static int t_t1_zone_bottom(void) { return t1_zone_test(GY__Z_BOTTOM); }
static int t_t1_zone_mid(void) { return t1_zone_test(GY__Z_MID); }

/* 4 and 9. every (dragged, target, zone) from the same start: shown <=> it changes something; shown: the
   result is the preview; hidden: nothing moves. Hover changes nothing live. */
static void t1_geom(gy__ir *out) { int i; for (i = 0; i < GY__TILEMAX; i++) { int l = i < gy__c.ntl ? gy__tile_leaf(i) : -1; out[i] = l >= 0 ? gy__c.tn[l].r : (gy__ir){ 0, 0, 0, 0 }; } }
static int t1_exact_all(int w, int h, int sized, int *cnt) {
    static const char *const nm[4] = { "Picker", "Preview", "Log", "Settings" };
    static char l0[2048], l1b[2048], lh[2048];
    static gy__ir g0[GY__TILEMAX], g1[GY__TILEMAX];
    int a, b, z, x, y, s0, short0;
    float fz0, gv0;
    if (!t1_open_at(w, h)) return 0;
    if (sized) { gy_tile_rule("Settings", (gy_rule){ .w = 180, .lock = GY_LOCK_SIZE }); frames(t1_scene, 3); }
    t1_save(l0);
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) {
        unsigned tg;
        int ta = t1_t(nm[a]), shown, changed;
        gy__ir prev;
        CHECK(gy_tiles_load(l0), "the start line did not load");
        tick(2100); gy_input_mouse(-100, -100); frames(t1_scene, 2);
        t1_geom(g0); fz0 = gy__c.fitz; gv0 = gy__c.giveway; short0 = gy__tiles_short();
        t1_zone_xy(nm[b], z, &x, &y);
        {   int x0, y0; t1_title(nm[a], &x0, &y0); t1_press(x0, y0); tg = gy__c.tgen; t1_move((x0 + x) / 2, (y0 + y) / 2); t1_move(x, y); }
        s0 = gy__test_drop_sims;
        t1_f();                                /* a hover frame with the cache warm */
        CHECK(gy__tn_check() == 0 && gy__c.td.tile == ta && gy__c.td.on == 1 && gy__c.active == GY__DRAG_ID(ta) && gy__c.tgen == tg,
              "%s onto %s %s: hover: check %d, tile %d, on %d, tgen %u (was %u)", nm[a], nm[b], t1_zn[z], gy__tn_check(), gy__c.td.tile, gy__c.td.on, gy__c.tgen, tg);
        CHECK(gy__test_drop_sims == s0, "%s onto %s %s: a hover frame in one zone ran %d drops", nm[a], nm[b], t1_zn[z], gy__test_drop_sims - s0);
        t1_save(lh); t1_geom(g1);
        CHECK(!strcmp(lh, l0) && !memcmp(g0, g1, sizeof g0), "%s onto %s %s: hovering changed the live tree", nm[a], nm[b], t1_zn[z]);
        if (gy__c.td.zone != z || gy__c.td.target != l1_leaf(nm[b])) { cnt[5]++; t1_up(); t1_rest(); continue; }   /* the point is not that zone (a small tile) */
        shown = gy__c.td.verdict == GY__DV_OK; prev = gy__c.td.prev;
        cnt[shown ? 0 : gy__c.td.verdict == GY__DV_LOCKED ? 1 : gy__c.td.verdict == GY__DV_NOROOM ? 2 : 3]++;
        t1_up(); t1_rest();
        t1_save(l1b); t1_geom(g1);
        changed = strcmp(l1b, l0) || memcmp(g0, g1, sizeof g0);
        CHECK(shown == changed, "%s onto %s %s: shown %d (verdict %d) but changed %d: %s", nm[a], nm[b], t1_zn[z], shown, gy__c.td.verdict, changed, l1b);
        if (shown) CHECK(t1_req(l1_r(nm[a]), prev), "%s onto %s %s: at %d,%d %dx%d, the preview %d,%d %dx%d", nm[a], nm[b], t1_zn[z], T1R(l1_r(nm[a])), T1R(prev));
        CHECK(gy__tiles_short() <= short0 && t1_tree_ok(), "%s onto %s %s: a tile went under its minimum (%d, was %d) or the tree is bad", nm[a], nm[b], t1_zn[z], gy__tiles_short(), short0);
        if (sized) CHECK(l1_r("Settings").w == 180 && gy__c.fitz == fz0 && gy__c.giveway == gv0, "%s onto %s %s: Settings %d px, fitz %.2f, giveway %.2f", nm[a], nm[b], t1_zn[z], l1_r("Settings").w, (double)gy__c.fitz, (double)gy__c.giveway);
    }
    return 1;
}
static int t_t1_preview_exact(void) {
    int c[6] = { 0 }, d[6] = { 0 };
    if (!t1_exact_all(1100, 700, 0, c) || !t1_exact_all(1100, 700, 1, d)) return 0;
    LOG("80 cases: %d shown, %d locked, %d no room, %d same, %d not that zone; Settings SIZE-locked at 180: %d shown, %d locked, %d no room, %d same; ",
        c[0], c[1], c[2], c[3], c[5], d[0], d[1], d[2], d[3]);
    CHECK(c[0] > 0 && d[0] > 0 && c[2] > 0 && c[3] > 0, "a kind of verdict never happened");
    return t1_open();
}
static int t_t1_min_size(void) {
    int c[6] = { 0 };
    if (!t1_exact_all(330, 240, 0, c)) return 0;
    LOG("330 x 240, 80 cases: %d shown, %d locked, %d no room, %d same, %d not that zone; tiles_short never grew; ", c[0], c[1], c[2], c[3], c[5]);
    CHECK(c[2] > 0, "no zone was closed for room");
    return t1_open_at(330, 240);
}

static int t1_cmp_s(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }
static void t1_nofocus(char *g) {              /* geom_dump without the focus mark (not in the line), its leaves in name order (node numbers differ after a load) */
    static char ent[GY__TNODES][256];
    char *p, *q, *e[GY__TNODES];
    int n = 0, i;
    while ((p = strstr(g, " F]"))) memmove(p, p + 2, strlen(p + 2) + 1);
    for (p = g; *p && n < GY__TNODES && (q = strchr(p, ']')); p = q + 1) {
        size_t len = (size_t)(q - p + 1) < sizeof ent[0] - 1 ? (size_t)(q - p + 1) : sizeof ent[0] - 1;
        memcpy(ent[n], p, len); ent[n][len] = 0; e[n] = ent[n]; n++;
    }
    qsort(e, (size_t)n, sizeof e[0], t1_cmp_s);
    g[0] = 0;
    for (i = 0; i < n; i++) strcat(g, e[i]);
}
/* 5. every zone's result saves, loads in a new context and lays out the same */
static int t_t1_round_trip(void) {
    static char a[2048], b[2048], c[2048], g1[8192], g2[8192];
    int z;
    for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) {
        gy__ir p;
        if (!t1_zone_run(z, 1, &p, a, b)) return 0;
        geom_dump(g1, sizeof g1);
        if (!t1_open()) return 0;
        CHECK(gy_tiles_load(b), "zone %s: its line did not load", t1_zn[z]);
        frames(t1_scene, 3);
        t1_save(c); geom_dump(g2, sizeof g2);
        CHECK(!strcmp(b, c), "zone %s: saved %s, loaded %s", t1_zn[z], b, c);
        t1_nofocus(g1); t1_nofocus(g2);
        CHECK(!strcmp(g1, g2), "zone %s: the geometry differs: %s / %s", t1_zn[z], g1, g2);
    }
    LOG("5 zones: line and geometry the same after a save, a new context and a load; ");
    return 1;
}

/* 6. Esc, a release over a gap, outside, on its own tile; a stolen capture; the pseudo keys */
static int t_t1_cancel(void) {
    static char a[2048], b[2048];
    int x, y, i, k;
    LRESULT res;
    for (k = 0; k < 4; k++) {
        if (!t1_open()) return 0;
        t1_save(a);
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
        CHECK(gy__c.td.on, "case %d: no drag", k);
        if (k == 0) { gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0); CHECK(gy__c.td.tile == -1 && T1.esc == 0, "Esc: tile %d, the app saw %d Esc", gy__c.td.tile, T1.esc); }
        if (k == 1) t1_move(l1_r("Picker").x + l1_r("Picker").w + gy__c.rs.split / 2, l1_r("Picker").y + 40);   /* the gap between Picker and Settings */
        if (k == 2) t1_move(-50, 300);
        if (k == 3) { gy__ir r = l1_r("Log"); t1_move(r.x + r.w / 2, r.y + r.h / 2); }
        t1_up(); t1_rest();
        t1_save(b);
        CHECK(!strcmp(a, b) && !gy__c.lock_msg[0] && gy__c.td.tile == -1, "case %d: %s, note \"%s\"", k, b, gy__c.lock_msg);
        i = t1_settle();
        CHECK(!gy_wants_frame() && i <= 2, "case %d: still asking for frames (passes %d, anim %d, %d settle frames)", k, gy__c.passes, gy__c.anim_on, i);
    }
    /* Esc with the app's popup open: the drag takes it, the app sees none, the popup stays */
    if (!t1_open()) return 0;
    T1.ctx = 1; frames(t1_scene, 2);
    {   gy_rect r;
        const gy_test_text *tx;
        int n = gy_test_texts(&tx), cx = -1, cy = -1;
        (void)r;
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "ctx")) { cx = (int)tx[i].r.x + 2; cy = (int)tx[i].r.y + 2; }
        CHECK(cx >= 0, "no ctx button");
        gy_input_mouse(cx, cy); t1_f(); gy_input_button(1, 1); t1_f(); gy_input_button(1, 0); t1_f();
        CHECK(gy__c.popup_id != 0, "the context menu did not open");
        t1_zone_xy("Picker", GY__Z_MID, &x, &y);
        {   int x0, y0; t1_title("Log", &x0, &y0); tick(450); gy_input_mouse(x0, y0); t1_f(); gy_input_button(0, 1); t1_f(); t1_move(x, y); t1_move(x, y + 2); }
        CHECK(gy__c.td.on, "no drag with the popup open (the press closed it: %x)", gy__c.popup_id);
        k = (int)gy__c.popup_id;
        gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0);
        CHECK(gy__c.td.tile == -1 && T1.esc == 0, "Esc with a popup: tile %d, the app saw %d", gy__c.td.tile, T1.esc);
        CHECK((int)gy__c.popup_id == k, "the popup's state changed on the drag's Esc (%x, was %x)", gy__c.popup_id, (unsigned)k);
        T1.ctx = 0;
    }
    /* after an Esc with the button held, a release over Picker's button clicks nothing */
    {   const gy_test_text *tx;
        int n, bx = -1, by = -1;
        t1_up(); t1_rest();
        if (!t1_open()) return 0;
        n = gy_test_texts(&tx);
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "Picker") && (int)tx[i].r.y > l1_r("Picker").y + gy__c.rs.title + gy__c.rs.row_h) { bx = (int)tx[i].r.x + 4; by = (int)tx[i].r.y + 4; }
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
        gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0);
        t1_move(bx, by); t1_up(); t1_rest();
        CHECK(T1.clicks[0] == 0, "the release after Esc clicked Picker's button");
        /* a stolen capture: the drag ends, active is 0, and the next press reaches the button */
        t1_drag_to("Log", x, y);
        gy__handle(NULL, WM_CAPTURECHANGED, 0, (LPARAM)(intptr_t)0x1234, &res);
        CHECK(gy__c.td.tile == -1 && gy__c.active == 0, "a stolen capture: tile %d, active %x", gy__c.td.tile, gy__c.active);
        t1_up(); t1_rest();
        gy_input_mouse(bx, by); t1_f(); gy_input_button(0, 1); t1_f(); gy_input_button(0, 0); t1_f();
        CHECK(T1.clicks[0] == 1, "after the stolen capture the button's click was lost (%d)", T1.clicks[0]);
    }
    /* the pseudo keys never come in as keys */
    {   int n0 = gy__c.nkev;
        gy_input_key(GY_KEY_ALT, 1);
        gy_input_key(0xFE, 1); gy_input_key(0xFD, 1); gy_input_key(0xFF, 1);
        CHECK(gy__c.nkev == n0 && gy__c.keys_down[0xFE] == 0 && gy__c.keys_down[0xFD] == 0, "a pseudo key came in: nkev %d (was %d)", gy__c.nkev, n0);
        gy_input_key(GY_KEY_ALT, 0); t1_f(); }
    LOG("Esc, gap, outside, own tile: nothing, no note, idle; Esc beats the app and its popup; no click after; a stolen capture frees the mouse; 0xFD-0xFF dropped; ");
    return 1;
}

static void t1p_scene_fn(void) {               /* the l1 scene and Pad */
    gy_begin();
    if (gy_tile("Side")) gy_text("side panel");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) gy_text("log");
    if (gy_tile("Pad")) gy_text("pad");
    gy_end();
}

/* 7. the locks (L1): each refused with its note, the line byte-equal; unlocked the same drags change it */
static int t1_l1_case(int lock, const char *drag, const char *onto, int z, const char *want, const char *what) {
    static char a[2048], b[2048];
    int x, y;
    if (!l1_open(lock)) return 0;
    t1_f = l1_scene;
    t1_save(a);
    t1_zone_xy(onto, z, &x, &y); t1_drag_to(drag, x, y);
    t1_up(); t1_rest();
    t1_save(b);
    if (want) CHECK(!strcmp(a, b) && !strcmp(gy__c.lock_msg, want), "%s: %s, note \"%s\" (want \"%s\")", what, b, gy__c.lock_msg, want);
    else CHECK(strcmp(a, b), "%s unlocked: the line did not change", what);
    return 1;
}
static int t_t1_locks(void) {
    int x, y, L, ok = 1;
    ok &= t1_l1_case(GY_LOCK_MOVE, "Side", "Main", GY__Z_MID, "Locked: Side", "Side MOVE");
    ok &= ok && t1_l1_case(GY_LOCK_SPLIT, "Main", "Side", GY__Z_RIGHT, "Locked: Side", "Side SPLIT");
    ok &= ok && t1_l1_case(0, "Main", "Log", GY__Z_LEFT, NULL, "Main onto Log");
    if (!ok) return 0;
    if (!l1_open(GY_LOCK_SPLIT)) return 0;
    t1_f = l1_scene;
    t1_zone_xy("Side", GY__Z_RIGHT, &x, &y); t1_drag_to("Main", x, y);
    CHECK((gy__c.td.open & 0x3E) == 0 && gy__c.td.target == l1_leaf("Side"), "Main over a SPLIT Side: open %x", gy__c.td.open);
    t1_up(); t1_rest();
    if (!l1_open(GY_LOCK_TABS)) return 0;
    t1_zone_xy("Side", GY__Z_MID, &x, &y); t1_drag_to("Main", x, y);
    CHECK(!(gy__c.td.open >> GY__Z_MID & 1), "Main over a TABS Side: MID open");
    t1_up(); t1_rest();
    /* Main TABS in a stack with Log: tearing Log out is refused at the start */
    if (!l1_open(0)) return 0;
    t1_zone_xy("Main", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y); t1_up(); t1_rest();
    CHECK(l1_leaf("Log") == l1_leaf("Main"), "Log did not stack onto Main");
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_TABS }); frames(l1_scene, 2);
    if (l1_leaf("Log") == l1_leaf("Main")) {   /* the rule re-places a TABS tile out of a stack; if it stayed, test the start */
        t1_title("Log", &x, &y); t1_press(x, y); t1_move(x + 20, y + 40);
        CHECK(gy__c.td.tile == -1 && !strcmp(gy__c.lock_msg, "Locked: Main"), "tearing Log out of Main's TABS stack: tile %d, \"%s\"", gy__c.td.tile, gy__c.lock_msg);
        t1_up(); t1_rest();
    } else LOG("Main's TABS rule took it out of the stack (as the loader does); ");
    /* the layout lock: every drag refused at the start */
    if (!l1_open(0)) return 0;
    gy_layout_lock(1); frames(l1_scene, 2);
    t1_zone_xy("Log", GY__Z_LEFT, &x, &y); t1_drag_to("Main", x, y);
    CHECK(gy__c.td.tile == -1 && !strncmp(gy__c.lock_msg, "Locked: ", 8), "the layout lock: tile %d, \"%s\"", gy__c.td.tile, gy__c.lock_msg);
    t1_up(); t1_rest(); gy_layout_lock(0);
    /* a stack [Log, Main] with Main MOVE-locked, Log free: the drag starts, every zone that would shift Main is closed */
    if (!l1_open(0)) return 0;
    t1_zone_xy("Log", GY__Z_MID, &x, &y); t1_drag_to("Main", x, y); t1_up(); t1_rest();
    L = l1_leaf("Log");
    CHECK(L >= 0 && L == l1_leaf("Main") && gy__c.tn[L].tabs[0] == t1_t("Log"), "not the stack [Log, Main]");
    gy__c.tl[t1_t("Main")].lock = GY_LOCK_MOVE; gy__c.tgen++; frames(l1_scene, 2);   /* a MOVE lock set where it stands */
    {   static char a[2048], b[2048];
        int z, opened = 0;
        t1_save(a);
        for (z = GY__Z_LEFT; z <= GY__Z_MID; z++) {
            t1_zone_xy("Side", z, &x, &y); t1_drag_to("Log", x, y);
            CHECK(gy__c.td.on, "Log's drag out of [Log, Main] did not start");
            if (gy__c.td.target == l1_leaf("Side") && (gy__c.td.open >> z & 1)) opened++;
            gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0); t1_up(); t1_rest();
        }
        t1_zone_xy("Side", GY__Z_RIGHT, &x, &y); t1_drag_to("Log", x, y); t1_up(); t1_rest();
        t1_save(b);
        CHECK(opened == 0 && !strcmp(a, b), "a drop that shifts Main's tab index: %d zones open, %s", opened, b);
    }
    /* (a) the hider rule, loaded from a G2 line; Side SIZE only, Pad TABS only */
    {   static char a[2048], b[2048];
        static const char *const ex[1] = { "Pad" };
        int z, C, I, P;
        gy_shutdown();
        if (!open_at(900, 500)) return 0;
        gy_scale_set(1);
        gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 180, .lock = GY_LOCK_SIZE });
        gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_TABS });
        T1.nextra = 0; (void)ex;
        t1_f = t1p_scene_fn;
        gy_input_mouse(-100, -100); frames(t1_f, 3);
        CHECK(gy_tiles_load("gy2:v1:H0.200,0.533([Side],T0.500([Main],[Log]),[Pad])"), "the hider line did not load: %s", gy_last_error());
        frames(t1_f, 3);
        C = gy__c.tn[l1_leaf("Main")].parent; I = C >= 0 ? gy__c.tn[C].parent : -1; P = l1_leaf("Pad");
        CHECK(C >= 0 && gy__c.tn[C].arr == GY_ARR_TABBED && I >= 0 && gy__c.tn[I].arr == GY_ARR_H && gy__c.tn[I].parent == gy__c.troot
              && gy__tn_kid(gy__c.troot, 0) == l1_leaf("Side") && gy__c.tn[P].parent == I && !gy__tn_under_hider(P),
              "the loaded tree is not H(Side, H(T(Main, Log), Pad)): root %d, C %d, I %d, Pad's parent %d", gy__c.troot, C, I, gy__c.tn[P].parent);
        t1_save(a);
        t1_zone_xy("Main", GY__Z_MID, &x, &y); t1_drag_to("Side", x, y); t1_up(); t1_rest();
        t1_save(b);
        CHECK(!strcmp(a, b) && !strcmp(gy__c.lock_msg, "Locked: Side"), "Side onto MID under a hider: %s, \"%s\"", b, gy__c.lock_msg);
        for (z = GY__Z_LEFT; z <= GY__Z_BOTTOM; z++) {
            CHECK(gy_tiles_load(a), "reload"); tick(2100); frames(t1_f, 2);
            t1_zone_xy("Main", z, &x, &y); t1_drag_to("Pad", x, y);
            CHECK(gy__c.td.verdict == GY__DV_OK, "Pad onto Main's %s: verdict %d", t1_zn[z], gy__c.td.verdict);
            t1_up(); t1_rest();
            t1_save(b);
            CHECK(strcmp(a, b) && !gy__tn_under_hider(l1_leaf("Pad")) && gy__tn_check() == 0, "Pad onto Main's %s: %s", t1_zn[z], b);
        }
        LOG("hider (a): Side refused onto MID, Pad's four side zones of Main land beside the tabbed container; ");
    }
    LOG("MOVE, SPLIT, TABS, the layout lock, a locked tab's index and the hider rule: each refused, the line byte-equal; ");
    return 1;
}

/* 8. a side panel (an unlocked side rule) offers only its middle */
static int t_t1_side_panel(void) {
    int x, y;
    static char a[2048];
    if (!l1_open(0)) return 0;
    t1_f = l1_scene;
    t1_zone_xy("Side", GY__Z_MID, &x, &y); t1_drag_to("Main", x, y);
    CHECK(gy__c.td.target == l1_leaf("Side") && (gy__c.td.open & 0x3E) == (1 << GY__Z_MID), "over the side panel: open %x", gy__c.td.open);
    t1_up(); t1_rest();
    t1_save(a);
    CHECK(l1_leaf("Main") == l1_leaf("Side"), "the middle drop onto the side panel did not stack: %s", a);
    LOG("the side panel: only MID open, and it works; ");
    return 1;
}

/* 11. dirty tiles: frames equal with tiles on and off; moves inside one zone draw nothing and try nothing */
static int t1_dirty_run(int on, uint64_t *hs, int *dirty, int *sims, int *ok_state) {
    int x, y, i, n = 0, bx = -1, by = -1, k;
    const gy_test_text *tx;
    gy__ir p;
    if (!t1_open()) return 0;
    gy_tiles(on); frames(t1_scene, 2);
    k = gy_test_texts(&tx);
    for (i = 0; i < k; i++) if (!strcmp(tx[i].s, "Picker") && (int)tx[i].r.y > l1_r("Picker").y + gy__c.rs.title + gy__c.rs.row_h) { bx = (int)tx[i].r.x; by = (int)tx[i].r.y; }
    p = l1_r("Picker");
    t1_title("Log", &x, &y);
    t1_press(x, y); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    t1_move(x + 30, y + 30); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    {   unsigned tg = gy__c.tgen; int tt = gy__c.td.tile;
        t1_move(p.x + 12, by + 2);             /* into Picker's LEFT zone, over its button */
        *ok_state = gy__c.td.tile == tt && gy__c.td.on && gy__c.tgen == tg && gy__c.active == GY__DRAG_ID(tt) && gy__tn_check() == 0 && gy__c.td.zone == GY__Z_LEFT; }
    hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    for (i = 0; i < 5; i++) { t1_move(p.x + 14 + i * 3, by + 3 + (i & 1)); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims; }
    (void)bx;
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_move(x, y); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    t1_move(p.x + p.w + 300, p.y + p.h + 300); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    t1_up(); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    t1_f(); t1_f(); hs[n] = frame_hash(); dirty[n] = gy_get_stats().dirty_tiles; sims[n++] = gy__test_drop_sims;
    return n;
}
static int t_t1_dirty(void) {
    uint64_t a[16], b[16];
    int da[16], db[16], sa[16], sb[16], i, n, m, ok1 = 0, ok2 = 0;
    n = t1_dirty_run(0, a, da, sa, &ok1);
    m = t1_dirty_run(1, b, db, sb, &ok2);
    CHECK(n && n == m, "the runs differ in length");
    for (i = 0; i < n; i++) CHECK(a[i] == b[i], "frame %d differs from a full redraw", i);
    CHECK(ok1 && ok2, "the frame entering Picker changed td, tgen or active, or the zone is not LEFT");
    for (i = 3; i < 8; i++) CHECK(db[i] == 0 && sb[i] == sb[2], "move %d inside the LEFT zone: %d dirty tiles, %d drops tried", i - 2, db[i], sb[i] - sb[2]);
    CHECK(db[8] > 0, "the zone change dirtied nothing");
    CHECK(db[n - 1] == 0, "the second frame at rest after the drop drew %d tiles", db[n - 1]);
    LOG("dirty tiles per frame:"); for (i = 0; i < n; i++) LOG(" %d", db[i]);
    LOG("; drops tried entering Picker: %d; ", sb[2] - sb[1]);
    {   LARGE_INTEGER q0, q1, fq;              /* a time beside the counts (BENCH.md), never a pass or fail */
        int k, o, t = t1_t("Log"), L = l1_leaf("Picker");
        gy__ir r;
        QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&q0);
        for (k = 0; k < 200; k++) (void)gy__drop_sim(t, L, GY__Z_TOP, &r, &o);
        QueryPerformanceCounter(&q1);
        LOG("one drop tried (Log onto Picker's top, 1400 x 900): %.1f us; ", (double)(q1.QuadPart - q0.QuadPart) * 1e6 / (double)fq.QuadPart / 200.0); }
    CHECK(sb[2] - sb[1] == 5, "entering Picker tried %d drops, want 5", sb[2] - sb[1]);
    return 1;
}

/* 12. after a drop, a cancel and a refusal: idle */
static int t_t1_idle(void) {
    int x, y, k, i, n;
    for (k = 0; k < 3; k++) {
        if (k < 2 ? !t1_open() : !l1_open(GY_LOCK_SPLIT)) return 0;
        t1_f = k < 2 ? t1_scene : l1_scene;
        if (k < 2) { t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y); }
        else { t1_zone_xy("Side", GY__Z_RIGHT, &x, &y); t1_drag_to("Main", x, y); }
        if (k == 1) { gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0); }
        t1_up(); t1_rest();
        tick(2100); t1_f(); t1_settle();
        CHECK(!gy_wants_frame(), "case %d: still asking for frames", k);
        for (i = n = 0; i < 60; i++) { tick(1000); if (gy__c.anim_on && (int)(gy__c.now - gy__c.anim_at) >= 0) { gy__c.anim_on = 0; gy__ask(1); } n += t1_settle(); }
        CHECK(n == 0, "case %d: %d frames in 60 s of test time with no input", k, n);
    }
    LOG("after a drop, a cancel and a refusal: no frame wanted, 0 frames in 60 s of test time; ");
    return 1;
}

/* 13. the move mode (Alt+Shift+M): the same zones, preview and gate, by keys */
static int t1_mouse_line(const char *drag, const char *onto, int z, char *out) {   /* the line a mouse drop gives, from a fresh open */
    int x, y;
    if (!t1_open()) return 0;
    t1_zone_xy(onto, z, &x, &y); t1_drag_to(drag, x, y);
    CHECK(gy__c.td.verdict == GY__DV_OK, "the mouse drop of %s onto %s's %s is not offered (%d)", drag, onto, t1_zn[z], gy__c.td.verdict);
    t1_up(); t1_rest(); t1_save(out);
    return 1;
}
static void t1_k(int mods, int k) { key(t1_f, mods, k); }
static int t1_tab_to(int z) { int i; for (i = 0; i < 9 && gy__c.td.zone != z; i++) t1_k(0, GY_KEY_TAB); return gy__c.td.zone == z; }
static int t_t1_keys_move(void) {
    static char want[2048], got[2048], a[2048], k[1024];   /* T2: the full key line is over 600 bytes */
    int alt, n, P, S, Pv, owned = GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
    /* t_scene's tree, scaled up: Picker and Settings side by side top-left, Log under both, Preview the right half */
    if (!t1_open()) return 0;
    P = l1_leaf("Picker"); S = l1_leaf("Settings"); Pv = l1_leaf("Preview");
    CHECK(gy__c.tn[gy__c.troot].arr == GY_ARR_H && gy__tn_kid(gy__c.troot, 1) == Pv && gy__c.tn[P].parent == gy__c.tn[S].parent
          && l1_r("Picker").x < l1_r("Settings").x && l1_r("Log").y > l1_r("Picker").y, "not the t_scene tree: Picker %d,%d Settings %d,%d Log %d,%d Preview %d,%d",
          l1_r("Picker").x, l1_r("Picker").y, l1_r("Settings").x, l1_r("Settings").y, l1_r("Log").x, l1_r("Log").y, l1_r("Preview").x, l1_r("Preview").y);
    if (!t1_mouse_line("Picker", "Preview", GY__Z_LEFT, want)) return 0;
    for (alt = 0; alt < 2; alt++) {            /* path A, then with Alt held on every key */
        int m = alt ? GY_MOD_ALT : 0;
        if (!t1_open()) return 0;
        gy_tile_focus("Picker"); t1_f();
        t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
        CHECK(gy__c.td.keys && gy__c.td.target == l1_leaf("Settings"), "Alt+Shift+M on Picker: keys %d, target %d (Settings %d)", gy__c.td.keys, gy__c.td.target, l1_leaf("Settings"));
        if (alt) { t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); CHECK(gy__c.td.keys && gy__c.td.target == l1_leaf("Settings"), "a repeat of the start key changed the mode"); }
        t1_k(m, GY_KEY_DOWN); CHECK(gy__c.td.target == l1_leaf("Log"), "Down: target %d, want Log %d", gy__c.td.target, l1_leaf("Log"));
        t1_k(m, GY_KEY_RIGHT); CHECK(gy__c.td.target == l1_leaf("Preview"), "Right: target %d, want Preview", gy__c.td.target);
        for (n = 0; n < 9 && gy__c.td.zone != GY__Z_LEFT; n++) t1_k(m, GY_KEY_TAB);
        CHECK(gy__c.td.zone == GY__Z_LEFT, "Tab never reached LEFT (zone %d, open %x)", gy__c.td.zone, gy__c.td.open);
        if (alt) { int z0 = gy__c.td.zone; t1_k(m, GY_KEY_TAB); t1_k(m | GY_MOD_SHIFT, GY_KEY_TAB); CHECK(gy__c.td.zone == z0, "Shift+Tab did not step back (zone %d, want %d)", gy__c.td.zone, z0); }
        t1_k(m, GY_KEY_ENTER);
        t1_save(got);
        CHECK(!strcmp(got, want) && !gy__c.td.keys, "path A%s: %s, the mouse drop gave %s", alt ? " with Alt" : "", got, want);
        CHECK(T1.before == 0 && T1.after == 0, "the app saw %d keys before its first tile and %d after", T1.before, T1.after);
    }
    /* path B: Log alone starts at Preview; Left is a tie the tree settles; each step is read from the neighbour rule */
    if (!t1_mouse_line("Log", "Picker", GY__Z_RIGHT, want)) return 0;
    if (!t1_open()) return 0;
    gy_tile_focus("Log"); t1_f();
    t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
    CHECK(gy__c.td.target == l1_leaf("Preview"), "Alt+Shift+M on Log: target %d, want Preview", gy__c.td.target);
    for (n = 0; n < 4 && gy__c.td.target != l1_leaf("Picker"); n++) {
        int want_t, dir = GY_KEY_LEFT;
        if (gy__c.td.target == l1_leaf("Log")) { want_t = gy__tile_neighbour(gy__c.td.target, 0, -1); dir = GY_KEY_UP; }   /* its own leaf: no zone; up */
        else if (gy__c.td.target == l1_leaf("Settings") && l1_r("Settings").y == l1_r("Picker").y) want_t = gy__tile_neighbour(gy__c.td.target, -1, 0);
        else want_t = gy__tile_neighbour(gy__c.td.target, -1, 0);
        t1_k(0, dir);
        CHECK(gy__c.td.target == want_t, "path B step %d: target %d, the neighbour rule says %d", n, gy__c.td.target, want_t);
    }
    CHECK(gy__c.td.target == l1_leaf("Picker") && t1_tab_to(GY__Z_RIGHT), "path B did not reach Picker's RIGHT (target %d, zone %d)", gy__c.td.target, gy__c.td.zone);
    t1_k(0, GY_KEY_ENTER); t1_save(got);
    CHECK(!strcmp(got, want), "path B: %s, the mouse drop gave %s", got, want);
    /* Esc, Ctrl+Left, Ctrl+Enter, the zoom key, Ctrl+=: the mode ends, eaten, nothing moves */
    {   static const int ends[5][2] = { { 0, GY_KEY_ESC }, { GY_MOD_CTRL, GY_KEY_LEFT }, { GY_MOD_CTRL, GY_KEY_ENTER }, { -1, GY__TA_ZOOM }, { GY_MOD_CTRL, GY_KEY_PLUS } };   /* -1: a tile action's binding */
        int e;
        for (e = 0; e < 5; e++) {
            float z0;
            if (!t1_open()) return 0;
            t1_save(a); gy_tile_focus("Log"); t1_f();
            t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
            CHECK(gy__c.td.keys, "case %d: no mode", e);
            z0 = gy__c.zoom;
            if (ends[e][0] < 0) key_tk(t1_f, ends[e][1]); else t1_k(ends[e][0], ends[e][1]);
            t1_save(got);
            CHECK(!gy__c.td.keys && gy__c.td.tile == -1 && !strcmp(a, got) && gy__c.tzoom == -1 && gy__c.zoom == z0, "key %d+%x: mode %d, line %s, zoom %d / %.2f", ends[e][0], ends[e][1], gy__c.td.keys, got, gy__c.tzoom, (double)gy__c.zoom);
        }
        gy_tile_focus("Log"); t1_f();
        {   uint32_t kf = gy__c.kfocus;
            t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); t1_k(0, GY_KEY_TAB);
            CHECK(gy__c.td.keys && gy__c.kfocus == kf && gy__c.ktabbed == 0, "Tab in the mode moved the widget focus");
            gy_input_char('m'); gy_begin();
            CHECK(gy__c.nchars == 0, "a typed m reached the frame in the mode");
            gy_end(); t1_f();
            t1_k(0, GY_KEY_ESC); }
        {   const gy_test_text *tx;
            int i, nt = gy_test_texts(&tx), bx = -1, by = -1;
            for (i = 0; i < nt; i++) if (!strcmp(tx[i].s, "Picker") && (int)tx[i].r.y > l1_r("Picker").y + gy__c.rs.title + gy__c.rs.row_h) { bx = (int)tx[i].r.x + 4; by = (int)tx[i].r.y + 4; }
            t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
            gy_input_mouse(bx, by); t1_f(); gy_input_button(0, 1); t1_f(); gy_input_button(0, 0); t1_f(); t1_f();
            CHECK(!gy__c.td.keys && gy__c.td.tile == -1 && T1.clicks[0] == 0, "a press in the mode: mode %d, tile %d, clicks %d", gy__c.td.keys, gy__c.td.tile, T1.clicks[0]); }
    }
    /* an Enter after the app locked the target: refused fresh, the note */
    if (!t1_open()) return 0;
    t1_save(a); gy_tile_focus("Picker"); t1_f();
    t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); t1_k(0, GY_KEY_DOWN); t1_k(0, GY_KEY_RIGHT);
    gy_tile_rule("Preview", (gy_rule){ .lock = GY_LOCK_SPLIT });
    gy_input_key(GY_KEY_ENTER, 1); t1_f(); gy_input_key(GY_KEY_ENTER, 0); t1_f();
    t1_save(got);
    CHECK(!strcmp(a, got) && !strcmp(gy__c.lock_msg, "Locked: Preview"), "Enter onto a target locked mid-mode: %s, \"%s\"", got, gy__c.lock_msg);
    /* a MOVE-locked tile: Alt+Shift+M eaten, the note */
    if (!l1_open(GY_LOCK_MOVE)) return 0;
    t1_f = l1_scene;
    gy_tile_focus("Side"); l1_scene();
    key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'M');
    CHECK(!gy__c.td.keys && !strcmp(gy__c.lock_msg, "Locked: Side"), "Alt+Shift+M on a MOVE-locked tile: mode %d, \"%s\"", gy__c.td.keys, gy__c.lock_msg);
    /* the key line */
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "move=Alt+Shift+M"), "the keys line has no move=Alt+Shift+M: %s", k);
    CHECK(gy_tile_keys_load("flip=Alt+F;"), "an old key line did not load");
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "move=Alt+Shift+M"), "an old line without move lost it: %s", k);
    gy_keys_owned(&owned, 1);
    CHECK(strstr(gy_last_error(), "move"), "owning Alt+Shift+M gave no banner: %s", gy_last_error());
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "move=none"), "the owned move key is not off: %s", k);
    LOG("paths A (and with Alt held) and B equal the mouse drops; the start key's repeat, Shift+Tab, five ending keys, Tab, a typed m, a press, a fresh lock, a MOVE lock and the key line; ");
    frames(l1_scene, 2);
    return 1;
}

/* 14. the MID and RIGHT drops at other factors: the preview is the result; the threshold scales */
static int t1_scale_run(float f, int z, int release, int *shown) {
    int x, y;
    gy__ir p;
    if (!t1_open_at(1400, 900)) return 0;
    gy_scale_set(f); frames(t1_scene, 3);
    CHECK(gy__dip(4) == (int)(4 * f + 0.5f), "at %.2f the threshold is %d px", (double)f, gy__dip(4));
    t1_zone_xy("Picker", z, &x, &y); t1_drag_to("Log", x, y);
    *shown = gy__c.td.zone == z && gy__c.td.verdict == GY__DV_OK;
    p = gy__c.td.prev;
    if (!release) return 1;
    t1_up(); t1_rest();
    if (*shown) CHECK(t1_req(l1_r("Log"), p), "%.2f %s: Log at %d,%d %dx%d, the preview %d,%d %dx%d", (double)f, t1_zn[z], T1R(l1_r("Log")), T1R(p));
    return 1;
}
static int t_t1_scale(void) {
    static const float fs[3] = { 1.25f, 1.5f, 2 };
    static const int zs[2] = { GY__Z_RIGHT, GY__Z_MID };
    int k, z, s, n = 0;
    for (k = 0; k < 3; k++) for (z = 0; z < 2; z++) { if (!t1_scale_run(fs[k], zs[z], 1, &s)) return 0; n += s; }
    LOG("%d of 6 drops at 1.25, 1.5 and 2 offered, each the preview; ", n);
    CHECK(n >= 3, "too few drops offered at the larger factors");
    return 1;
}
static int t_t1_zone_mid_150(void) { int s; if (!t1_scale_run(1.5f, GY__Z_MID, 0, &s)) return 0; CHECK(s, "MID not offered at 1.5"); return 1; }   /* the picture */

/* 15. at rest the t_scene draw list is the build before T1's, byte for byte */
static int t_t1_rest_neutral(void) {
    char path[MAX_PATH];
    FILE *f;
    int n = 0;
    unsigned long long h = 0, me = 1469598103934665603ull;
    size_t i;
    const unsigned char *b;
    gy_shutdown(); if (!tiles_open(720, 460)) return 0;
    snprintf(path, sizeof path, "%s\\tests\\golden\\t1-rest-instances.txt", g_root);
    f = fopen(path, "r");
    CHECK(f != NULL, "can't read %s", path);
    if (fscanf(f, "%d %llx", &n, &h) != 2) n = -1;
    fclose(f);
    b = (const unsigned char *)gy__c.inst;
    for (i = 0; i < sizeof(gy__inst) * (size_t)gy__c.ninst; i++) me = (me ^ b[i]) * 1099511628211ull;
    if (gy__test_theme) { CHECK(gy__c.ninst == n, "count %d, pre-T1 %d", gy__c.ninst, n); LOG("old theme: %d instances, as the pre-T1 build (the colours differ); ", n); return 1; }
    CHECK(gy__c.ninst == n && me == h, "at rest: %d instances %016llx, the pre-T1 build %d %016llx", gy__c.ninst, me, n, h);
    LOG("t_scene at rest: %d instances %016llx, as the pre-T1 build (tests/golden/t1-rest-instances.txt); ", n, h);
    return 1;
}

/* 16. a stack of 15 takes a 16th by MID; one of 16 takes no more */
static void t16_scene(void) {
    int i;
    char nm[8];
    gy_begin();
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Drag")) gy_text("drag");
    for (i = 1; i <= 15; i++) { snprintf(nm, sizeof nm, "S%d", i); if (gy_tile(nm)) gy_text("%s", nm); }
    gy_end();
}
static int t_t1_tabs16(void) {
    static char line[1024], a[1024], b[1024];
    int i, x, y, at, L;
    gy_shutdown();
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); t1_f = t16_scene;
    gy_input_mouse(-100, -100); frames(t16_scene, 2);
    at = snprintf(line, sizeof line, "gy2:v1:H0.600([");
    for (i = 1; i <= 15; i++) at += snprintf(line + at, sizeof line - (size_t)at, "%sS%d", i > 1 ? "|" : "", i);
    snprintf(line + at, sizeof line - (size_t)at, "],V0.500([Drag],[Main]))");
    CHECK(gy_tiles_load(line), "the 15-tab line did not load: %s", gy_last_error());
    frames(t16_scene, 3);
    L = l1_leaf("S1");
    CHECK(gy__c.tn[L].ntabs == 15, "the stack has %d tabs", gy__c.tn[L].ntabs);
    t1_zone_xy("S1", GY__Z_MID, &x, &y); t1_drag_to("Drag", x, y);
    CHECK(gy__c.td.open >> GY__Z_MID & 1, "MID into a stack of 15 is closed");
    t1_up(); t1_rest();
    CHECK(gy__c.tn[L].ntabs == 16, "the 16th tab did not land (%d)", gy__c.tn[L].ntabs);
    t1_save(a);
    t1_zone_xy("S1", GY__Z_MID, &x, &y); t1_drag_to("Main", x, y);
    CHECK(gy__c.td.target == L && !(gy__c.td.open >> GY__Z_MID & 1), "MID into a stack of 16 is open");
    t1_up(); t1_rest(); t1_save(b);
    CHECK(!strcmp(a, b), "a release on a full stack changed the line");
    LOG("15 + 1 by MID lands; a 17th is closed, the line byte-equal; ");
    return 1;
}

/* 17. at the fit edge a drop that would change GUICy's own zoom is not offered; one step wider it is, exact */
static float t1_dock_w;
static int t1_dock_on;
static void t1d_scene(void) {                  /* the l1 scene, with a locked root dock on the left when t1_dock_on */
    gy_begin();
    if (t1_dock_on) { gy_dock_begin("tools", GY_SIDE_LEFT | GY_DOCK_LOCK, &t1_dock_w, 120); gy_text("tools"); gy_dock_end(); }
    if (gy_tile("Side")) gy_text("side panel");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) gy_text("log");
    gy_end();
}
static float t1_fit_after(int t, int L, int z) {   /* the factor the next frame would apply after this drop (gy__tiles_fit_calc on the tried tree) */
    float f, g;
    int lw, lh, ud;
    gy__tsim_in();
    gy__tile_unplace(t); (void)gy__drop_place(t, L, z);
    (void)gy__tiles_fit_calc(&f, &g, &lw, &lh, &ud);
    gy__tsim_out();
    return f;
}
static int t1_fit_case(int dock, int picture) {
    static char a[2048], b[2048];
    int w, W = -1, x, y, t, M, h = 500;
    float fz, fw, gv;
    gy_shutdown();
    if (!open_at(900, h)) return 0;
    gy_scale_set(1);
    t1_dock_on = dock; t1_dock_w = 120; t1_f = t1d_scene;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE });
    gy_input_mouse(-100, -100); frames(t1d_scene, 3);
    CHECK(gy_tiles_load("H0.250([Side],V0.500([Main]*1,[Log]))"), "the start line did not load");
    frames(t1d_scene, 3);
    M = l1_leaf("Main"); t = t1_t("Log");
    CHECK(gy__c.tn[gy__c.troot].arr == GY_ARR_H && gy__tn_kid(gy__c.troot, 0) == l1_leaf("Side") && gy__c.tn[gy__tn_kid(gy__c.troot, 1)].arr == GY_ARR_V
          && gy__c.tn[M].parent == gy__tn_kid(gy__c.troot, 1), "not H(Side, V(Main, Log))");
    for (w = 900; w > 300; w--) {              /* the widest window where the drop first needs a smaller zoom */
        gy_offscreen(w, h); frames(t1d_scene, 2);
        if (gy__c.fitz != 1 && gy__c.fitz != 0) break;
        if (t1_fit_after(t, l1_leaf("Main"), GY__Z_RIGHT) < 1) { W = w; break; }
    }
    CHECK(W > 0, "no fit edge found%s", dock ? " with the dock" : "");
    gy_offscreen(W, h); frames(t1d_scene, 3);
    t1_save(a); fz = gy__c.fitz; fw = gy__c.fit_want; gv = gy__c.giveway;
    t1_zone_xy("Main", GY__Z_RIGHT, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.td.zone == GY__Z_RIGHT && gy__c.td.verdict == GY__DV_NOROOM, "at %d px the RIGHT zone is %d (zone %d)", W, gy__c.td.verdict, gy__c.td.zone);
    t1_up(); t1_rest(); t1_save(b);
    CHECK(!strcmp(a, b) && gy__c.fitz == fz && gy__c.fit_want == fw && gy__c.giveway == gv && !gy__c.lock_msg[0], "at %d px the release changed something", W);
    gy_offscreen(W + 1, h); frames(t1d_scene, 3);
    fz = gy__c.fitz; fw = gy__c.fit_want; gv = gy__c.giveway;
    t1_zone_xy("Main", GY__Z_RIGHT, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.td.verdict == GY__DV_OK, "at %d px the RIGHT zone is %d", W + 1, gy__c.td.verdict);
    if (picture) return 1;
    {   gy__ir p = gy__c.td.prev;
        t1_up(); t1_rest();
        CHECK(t1_req(l1_r("Log"), p) && gy__c.fitz == fz && gy__c.fit_want == fw && gy__c.giveway == gv, "at %d px: Log %d,%d %dx%d, the preview %d,%d %dx%d, fitz %.2f", W + 1, T1R(l1_r("Log")), T1R(p), (double)gy__c.fitz); }
    LOG("%s: the fit edge at %d px: RIGHT closed there, open one wider and exact; lmin_w %d; ", dock ? "with a locked root dock" : "no dock", W, gy__c.lmin_w);
    return 1;
}
static int t_t1_fit_edge(void) {
    int w, x, y;
    if (!t1_fit_case(1, 0) || !t1_fit_case(0, 0)) return 0;
    /* at a steady 0.80, MID keeps the need: open, exact */
    gy_offscreen(900, 500); frames(t1d_scene, 3);
    CHECK(gy_tiles_load("H0.250([Side],V0.500([Main]*1,[Log]))"), "reload");
    for (w = 900; w > 200 && gy__c.fitz != 0.80f; w -= 2) { gy_offscreen(w, 500); frames(t1d_scene, 3); }
    CHECK(gy__c.fitz == 0.80f && gy__c.giveway == 1, "no width gave fit 0.80 (%.2f)", (double)gy__c.fitz);
    t1_zone_xy("Main", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.td.zone == GY__Z_MID && gy__c.td.verdict == GY__DV_OK, "MID at 0.80: verdict %d", gy__c.td.verdict);
    {   gy__ir p = gy__c.td.prev;
        t1_up(); t1_rest();
        CHECK(t1_req(l1_r("Log"), p) && gy__c.fitz == 0.80f, "MID at 0.80: Log %d,%d %dx%d, the preview %d,%d %dx%d", T1R(l1_r("Log")), T1R(p)); }
    LOG("at a steady 0.80 (%d px) MID lands where shown; ", w);
    return t1_fit_case(0, 1);                  /* the picture: the open RIGHT zone one px past the edge */
}

/* 18. a change made while the preview shows: the fresh check at the release decides */
static int t_t1_stale(void) {
    static char a[2048], b[2048];
    int k, x, y, s0;
    for (k = 0; k < 6; k++) {
        if (!t1_open()) return 0;
        t1_save(a);
        t1_zone_xy("Picker", GY__Z_TOP, &x, &y); t1_drag_to("Log", x, y);
        CHECK(gy__c.td.verdict == GY__DV_OK, "case %d: TOP on Picker not open", k);
        if (k == 0) gy_tile_rule("Picker", (gy_rule){ .lock = GY_LOCK_SPLIT });
        if (k == 1) gy_layout_lock(1);
        if (k == 2) { T1.extra[0] = "New"; T1.nextra = 1; }
        if (k == 3) gy_tile_close("Picker");
        if (k == 4) gy_tile_close("Log");
        if (k == 5) hold_tk(GY__TA_ZOOM, 1);
        t1_f();                                /* the frame after the change */
        if (k == 5) { hold_tk(GY__TA_ZOOM, 0); CHECK(gy__c.td.tile == -1 && gy__c.tzoom >= 0, "the zoom key mid-drag: tile %d, zoom %d", gy__c.td.tile, gy__c.tzoom); }
        if (k <= 1) CHECK(gy__c.td.verdict != GY__DV_OK, "case %d: the zone still shows after the change", k);
        s0 = gy__test_drop_sims;
        t1_up(); t1_rest();
        t1_save(b);
        if (k <= 1) CHECK(!strcmp(gy__c.lock_msg, k ? "Locked: the layout" : "Locked: Picker") && gy__test_drop_sims > s0, "case %d: note \"%s\", fresh checks %d", k, gy__c.lock_msg, gy__test_drop_sims - s0);
        if (k == 3 || k == 4 || k == 5) CHECK(!gy__c.lock_msg[0] && gy__c.td.tile == -1, "case %d: note \"%s\"", k, gy__c.lock_msg);
        if (k == 1) gy_layout_lock(0);
        if (k == 0 || k == 1) CHECK(!strcmp(a, b), "case %d: something landed: %s", k, b);
        if (k == 2) LOG("a first gy_tile mid-drag: %s; ", strcmp(a, b) && strstr(b, "New") ? "it took its place; the drop landed or not by the fresh rect" : "nothing landed");
    }
    LOG("a SPLIT lock, the layout lock, a new tile, the target or the dragged tile closed, Alt+Shift+Z: the release obeys the live tree; ");
    return 1;
}

/* 18a. Ctrl held at the release keeps today's swap (user decision 1) */
static int t1_ctrl_drag(int x, int y, int release) {   /* Log's title onto (x, y), Ctrl down on the way */
    int x0, y0;
    t1_title("Log", &x0, &y0);
    t1_press(x0, y0); t1_move((x0 + x) / 2, (y0 + y) / 2);
    gy_input_key(GY_KEY_CTRL, 1); t1_move(x, y); t1_f();
    if (!release) return 1;
    t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest();
    return 1;
}
static int t_t1_ctrl_swap(void) {
    static char want[2048], got[2048], a[2048], path[MAX_PATH];
    int k, x, y, n0, n1;
    FILE *f;
    snprintf(path, sizeof path, "%s\\tests\\golden\\t1-ctrl-swap.txt", g_root);
    f = fopen(path, "r");
    CHECK(f && fgets(want, sizeof want, f), "can't read %s", path);
    fclose(f);
    want[strcspn(want, "\r\n")] = 0;
    for (k = 0; k < 3; k++) {                  /* the middle box, the LEFT guide, a plain side point: all today's swap */
        gy__ir r;
        gy_shutdown(); if (!tiles_open(720, 460)) return 0;
        t1_f = t_scene; r = l1_r("Picker");
        if (k == 0) t1_zone_xy("Picker", GY__Z_MID, &x, &y); else if (k == 1) t1_zone_xy("Picker", GY__Z_LEFT, &x, &y); else { x = 15; y = 200; }
        t1_ctrl_drag(x, y, 1);
        t1_save(got);
        CHECK(!strcmp(got, want) && gy__c.tfocus == l1_leaf("Log") && t1_tree_ok(), "Ctrl at %d,%d (Picker %d,%d %dx%d): %s, the pre-T1 swap %s", x, y, T1R(r), got, want);
        (void)r;
    }
    /* Ctrl comes and goes: the zones come back */
    if (!t1_open()) return 0;
    t1_zone_xy("Picker", GY__Z_TOP, &x, &y); t1_drag_to("Log", x, y);
    n0 = gy__c.ninst;
    gy_input_key(GY_KEY_CTRL, 1); t1_f();
    CHECK(gy__c.td.ctrl && gy__c.td.verdict == GY__DV_OK && t1_req(gy__c.td.prev, l1_r("Picker")) && t1_req(gy__c.td.prev2, l1_r("Log")) && gy__c.td.on,
          "Ctrl down: ctrl %d, verdict %d, prev %d,%d %dx%d", gy__c.td.ctrl, gy__c.td.verdict, T1R(gy__c.td.prev));
    gy_input_key(GY_KEY_CTRL, 0); t1_f();
    n1 = gy__c.ninst;
    CHECK(!gy__c.td.ctrl && gy__c.td.zone == GY__Z_TOP && n1 == n0 && gy__c.td.on, "Ctrl up: zone %d, %d instances (were %d)", gy__c.td.zone, n1, n0);
    t1_up(); t1_rest();
    /* stacks move whole */
    if (!t1_open()) return 0;
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y); t1_up(); t1_rest();
    {   int L = l1_leaf("Picker"), S = l1_leaf("Settings"), a0 = gy__c.tn[L].active, x0, y0;
        t1_title(gy__c.tl[gy__c.tn[L].tabs[!a0]].name, &x0, &y0);
        t1_press(x0, y0); t1_move(x0 + 20, y0 + 20);
        gy_input_key(GY_KEY_CTRL, 1); t1_zone_xy("Settings", GY__Z_MID, &x, &y); t1_move(x, y); t1_f();
        t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest();
        CHECK(gy__c.tn[S].ntabs == 2 && gy__c.tn[L].ntabs == 1 && l1_leaf("Settings") == L && gy__c.tn[S].active == a0, "the stack did not move whole (S %d tabs, L %d)", gy__c.tn[S].ntabs, gy__c.tn[L].ntabs); }
    /* today's gate: Main MOVE-locked */
    if (!l1_open(0)) return 0;
    t1_f = l1_scene;
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_MOVE }); frames(l1_scene, 2);
    t1_save(a);
    {   int x0, y0; gy__ir m = l1_r("Main");
        t1_title("Log", &x0, &y0); t1_press(x0, y0); t1_move(x0 + 30, y0 + 30);
        gy_input_key(GY_KEY_CTRL, 1); t1_move(m.x + 30, m.y + m.h / 2); t1_f();
        CHECK(gy__c.td.verdict == GY__DV_LOCKED, "Ctrl over a MOVE-locked Main: verdict %d", gy__c.td.verdict);
        t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest(); }
    t1_save(got);
    CHECK(!strcmp(a, got) && !strcmp(gy__c.lock_msg, "Locked: Main"), "a Ctrl swap onto a MOVE-locked Main: %s, \"%s\"", got, gy__c.lock_msg);
    /* nothing silently: over its own leaf, over a gap */
    if (!t1_open()) return 0;
    t1_save(a);
    {   gy__ir r = l1_r("Log"); t1_ctrl_drag(r.x + r.w / 2, r.y + r.h / 2, 1); }
    t1_ctrl_drag(l1_r("Picker").x + l1_r("Picker").w + gy__c.rs.split / 2, l1_r("Picker").y + 30, 1);
    t1_save(got);
    CHECK(!strcmp(a, got) && !gy__c.lock_msg[0], "a Ctrl release over its own leaf or a gap: %s", got);
    /* changed during the drag; then idle */
    {   int s0;
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_ctrl_drag(x, y, 0);
        gy_tile_rule("Picker", (gy_rule){ .lock = GY_LOCK_MOVE });
        s0 = gy__test_drop_sims;
        t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest(); t1_save(got);
        CHECK(!strcmp(a, got) && !strcmp(gy__c.lock_msg, "Locked: Picker"), "a MOVE lock set mid Ctrl drag: %s, \"%s\"", got, gy__c.lock_msg);
        (void)s0;
        tick(2100); t1_f(); t1_settle();
        CHECK(!gy_wants_frame(), "not idle after the refused swap"); }
    /* move mode: Ctrl+Enter ends it */
    if (!t1_open()) return 0;
    t1_save(a); gy_tile_focus("Log"); t1_f();
    t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); t1_k(GY_MOD_CTRL, GY_KEY_ENTER); t1_save(got);
    CHECK(!gy__c.td.keys && !strcmp(a, got), "Ctrl+Enter in the move mode: mode %d", gy__c.td.keys);
#ifdef GUICY_TILING_FULL
    /* full: one undo gives the line before the swap back */
    gy_shutdown(); if (!tiles_open(720, 460)) return 0;
    t1_f = t_scene; gy_allow_user_lock(1);
    t1_save(a);
    t1_ctrl_drag(15, 200, 1);
    t1_save(got);
    CHECK(strcmp(a, got) && gy_layout_undo_count() == 1, "the full swap: count %d", gy_layout_undo_count());
    CHECK(gy_layout_undo() == 1, "the undo was refused");
    t_scene(); t1_save(got);
    CHECK(!strcmp(a, got), "the undo of the swap: %s, want %s", got, a);
#endif
    /* the picture: the swap preview, held */
    if (!t1_open()) return 0;
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_ctrl_drag(x, y, 0);
    CHECK(gy__c.td.ctrl && gy__c.td.verdict == GY__DV_OK, "the picture: no swap preview");
    LOG("Ctrl at the release: the pre-T1 swap line (%s) from the middle, a guide and a side; Ctrl comes and goes; stacks move whole; today's gate; nothing silently; a fresh check; Ctrl+Enter ends the mode; ", want);
    return 1;
}

/* 10. the fuzz: title drags, keys, the move mode, loads, resets, resizes, opens, and changes mid-drag */
static void t1z_scene(void) {                  /* Side MOVE|SIZE|CLOSE, Main, Log SPLIT, Pad SIZE */
    gy_begin();
    if (gy_tile("Side")) gy_text("side panel");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) gy_text("log");
    if (gy_tile("Pad")) gy_text("pad");
    if (T1.nextra && gy_tile(T1.extra[0])) gy_text("new");
    gy_end();
}
static unsigned t1z_rng = 0x7105EEDu;
static unsigned t1z_rand(void) { t1z_rng = t1z_rng * 1103515245u + 12345u; return t1z_rng >> 16; }
static int t1z_side_ok(void) {                 /* Side: x at the left, its 200 DIPs (or less while the window is too small), tab 0 */
    int L = l1_leaf("Side");
    if (L < 0) return 0;
    return gy__c.tn[L].tabs[0] == t1_t("Side") && l1_r("Side").x == gy__tile_area().x
        && (l1_r("Side").w == (int)(200 * gy__c.scale * (gy__c.giveway > 0 ? gy__c.giveway : 1) + 0.5f) || gy__c.giveway < 1);
}
static int t_t1_fuzz(void) {
    static const char *const lines[4] = { "gy2:v1:H0.300([Side],V0.500([Main],[Log|Pad]))", "gy2:v1:H0.250([Side],T0.500([Main],[Log]),[Pad])",
                                          "gy2:v1:H0.200,0.400([Side],S0.500([Main],[Pad]),[Log])", "H0.300([Side],H0.500([Main],[Log]))" };
    static const char *const nm[4] = { "Side", "Main", "Log", "Pad" };
    static const int sizes[4][2] = { { 900, 500 }, { 1200, 700 }, { 700, 420 }, { 1000, 600 } };
    static char a[2048], b[2048];
    int i, n = QN(10000), applied[GY__Z_COUNT], drags = 0, refused_mid = 0, hider = 0, swaps = 0, swap_no = 0, fitdiff = 0, logs = 0, scripted = 0;
    memset(applied, 0, sizeof applied);
    gy_shutdown();
    if (!open_at(900, 500)) return 0;
    gy_scale_set(1); memset(&T1, 0, sizeof T1); t1_f = t1z_scene; t1z_rng = fz_begin("t1_fuzz", 0x7105EEDu);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE });
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SPLIT });
    gy_tile_rule("Pad", (gy_rule){ .w = 180, .lock = GY_LOCK_SIZE });
    gy_input_mouse(-100, -100); frames(t1z_scene, 3);
    for (i = 0; i < n; i++) {
        unsigned r;
        int logleaf;
        FZ_AT(i);
        r = t1z_rand() % 100;
        logleaf = l1_leaf("Log");
        if (r < 55) {                          /* a title drag */
            int t = (int)(t1z_rand() % 4), x0, y0, x, y, ctrl = t1z_rand() % 5 == 0, mid = t1z_rand() % 4 == 0 ? 1 + (int)(t1z_rand() % 5) : 0, esc = t1z_rand() % 10 == 0, tgt, z;
            int sh_v, tg0;
            gy__ir prev, prev2;
            float fz0, gv0;
            if (l1_leaf(nm[t]) < 0) continue;
            t1_title(nm[t], &x0, &y0);
            if (t1z_rand() % 3 == 0) { int o = (int)(t1z_rand() % 4); if (l1_leaf(nm[o]) < 0) continue; t1_zone_xy(nm[o], GY__Z_LEFT + (int)(t1z_rand() % 5), &x, &y); }
            else { x = (int)(t1z_rand() % (unsigned)gy__c.w); y = (int)(t1z_rand() % (unsigned)gy__c.h); }
            t1_save(a); fz0 = gy__c.fitz; gv0 = gy__c.giveway;
            t1_press(x0, y0); t1_move((x0 + x) / 2, (y0 + y) / 2);
            if (ctrl) gy_input_key(GY_KEY_CTRL, 1);
            t1_move(x, y);
            tg0 = (int)gy__c.tgen;
            t1_f();
            if (gy__tn_check()) { LOG("event %d: check %d on a hover frame; ", i, gy__tn_check()); return 0; }
            if (gy__c.td.on && (int)gy__c.tgen != tg0) { LOG("event %d: a hover frame changed tgen; ", i); return 0; }
            if (ctrl && t1z_rand() % 2) { gy_input_key(GY_KEY_CTRL, 0); t1_f(); }   /* Ctrl let go before the release: a frame sees it */
            if (mid && gy__c.td.on) {          /* a change after the preview is shown */
                int k = (int)(t1z_rand() % 4);
                if (mid == 1) { T1.extra[0] = "New"; T1.nextra = 1; }
                else if (mid == 2) { gy_tile_close(nm[1 + t1z_rand() % 3]); }
                else if (mid == 3) gy_tile_rule(nm[1 + k % 3], (gy_rule){ .lock = k == 0 ? GY_LOCK_MOVE : k == 1 ? GY_LOCK_SPLIT : GY_LOCK_SIZE, .w = 160 });
                else if (mid == 4) gy_layout_lock(1);
                else { gy_offscreen(gy__c.w - 40, gy__c.h); }
                t1_f();
            }
            tgt = gy__c.td.target; z = gy__c.td.zone; sh_v = gy__c.td.on ? gy__c.td.verdict : GY__DV_NOROOM; prev = gy__c.td.prev; prev2 = gy__c.td.prev2;
            ctrl = gy__c.td.ctrl;
            drags++;
            if (esc) { gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0); }
            t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest();
            t1_save(b);
            if (gy__c.layout_lock) { CHECK(!strcmp(a, b) || mid == 4, "event %d: a drop landed under the layout lock", i); gy_layout_lock(0); if (strcmp(a, b)) { LOG("event %d: changed under the lock: %s; ", i, b); return 0; } }
            if (!esc && strcmp(a, b) && !mid) {
                if (ctrl) { swaps++; if (!t1_req(l1_r(nm[t]), prev) && gy__c.fitz == fz0) { LOG("event %d: the swap differs from its preview; ", i); return 0; } if (gy__c.fitz != fz0) fitdiff++; }
                else {
                    CHECK(sh_v == GY__DV_OK, "event %d: a drop landed that was not shown (verdict %d): %s", i, sh_v, b);
                    CHECK(t1_req(l1_r(nm[t]), prev), "event %d: %s at %d,%d %dx%d, the preview %d,%d %dx%d", i, nm[t], T1R(l1_r(nm[t])), T1R(prev));
                    CHECK(gy__c.fitz == fz0 && gy__c.giveway == gv0, "event %d: the drop changed the zoom", i);
                    CHECK(tgt != logleaf || t == 2 || z >= GY__Z_EDGE_L, "event %d: a drop of %s targeted Log's SPLIT leaf", i, nm[t]);
                    if (z > 0) applied[z]++;
                }
            } else if (ctrl && !esc && sh_v == GY__DV_LOCKED) swap_no++;
            if (mid && sh_v == GY__DV_OK && !strcmp(a, b)) refused_mid++;
            if (t == 3 && !ctrl && !strcmp(a, b) && sh_v == GY__DV_LOCKED) hider++;
            (void)prev2;
        } else if (r < 70) {                   /* tile keys, and the move mode */
            static const int ks[6][2] = { { GY_MOD_ALT, GY_KEY_RIGHT }, { GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_LEFT }, { -1, GY__TA_FLIP }, { GY_MOD_ALT, GY_KEY_PLUS }, { -1, GY__TA_ZOOM }, { GY_MOD_ALT | GY_MOD_SHIFT, 'M' } };   /* -1: a binding */
            int k = (int)(t1z_rand() % 6);
            gy_tile_focus(nm[t1z_rand() % 4]); t1_f();
            if (ks[k][0] < 0) key_tk(t1_f, ks[k][1]); else key(t1_f, ks[k][0], ks[k][1]);
            if (gy__c.td.keys) {
                int s, m = (int)(t1z_rand() % 5);
                for (s = 0; s < m; s++) key(t1_f, 0, (int[]){ GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_TAB }[t1z_rand() % 5]);
                t1_save(a);
                key(t1_f, 0, t1z_rand() % 3 ? GY_KEY_ENTER : GY_KEY_ESC);
                if (gy__c.td.keys) key(t1_f, 0, GY_KEY_ESC);   /* an Enter with no zone offered is eaten and the mode stays (3.3) */
                CHECK(!gy__c.td.keys, "event %d: the move mode did not end", i);
            }
        } else if (r < 80) { tick(2100); gy_tiles_load(lines[t1z_rand() % 4]); t1_f();
            if (!scripted && strchr(lines[1], 'T') && gy__c.troot >= 0) {   /* one scripted Pad drag onto MID of a leaf under a hider */
                int x, y;
                if (gy_tiles_load(lines[1])) { t1_f(); t1_save(a); t1_zone_xy("Main", GY__Z_MID, &x, &y); t1_drag_to("Pad", x, y); if (gy__c.td.on && gy__c.td.verdict == GY__DV_LOCKED) hider++; t1_up(); t1_rest(); t1_save(b); CHECK(!strcmp(a, b), "the scripted Pad drag landed under a hider"); scripted = 1; }
            } }
        else if (r < 85) { gy_tiles_reset(); t1_f(); }
        else if (r < 95) { int s = (int)(t1z_rand() % 4); gy_offscreen(sizes[s][0], sizes[s][1]); t1_f(); t1_f(); }
        else { gy_tile_open(nm[1 + t1z_rand() % 3]); t1_f(); }
        if (T1.nextra && t1z_rand() % 8 == 0) { gy_tile_close("New"); T1.nextra = 0; }
        if (t1z_rand() % 16 == 0) {            /* the rules back as they started */
            gy_tile_rule("Main", (gy_rule){ 0 }); gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SPLIT }); gy_tile_rule("Pad", (gy_rule){ .w = 180, .lock = GY_LOCK_SIZE });
            gy_tile_open("Main"); gy_tile_open("Log"); gy_tile_open("Pad"); t1_f();
        }
        t1_f();
        CHECK(gy__tn_check() == 0, "event %d: check %d", i, gy__tn_check());
        CHECK(gy__c.td.tile == -1 || gy__c.td.keys, "event %d: a drag left over", i);
        if (gy__c.active && !(gy__c.down[0] | gy__c.down[1] | gy__c.down[2])) { t1_f(); }
        if (!t1z_side_ok() && logs++ < 3) LOG("event %d: Side at x %d, %d px (giveway %.2f); ", i, l1_r("Side").x, l1_r("Side").w, (double)gy__c.giveway);
    }
    LOG("%d events, %d title drags: drops applied left %d right %d top %d bottom %d mid %d; %d Ctrl swaps (%d with a zoom step), %d refused; %d refused after a mid-drag change; %d hider refusals; ",
        n, drags, applied[1], applied[2], applied[3], applied[4], applied[5], swaps, fitdiff, swap_no, refused_mid, hider);
    CHECK(applied[1] && applied[2] && applied[3] && applied[4] && applied[5], "a zone was never applied");
    CHECK(swaps > 0 && swap_no > 0 && hider > 0, "no Ctrl swap, no refused one or no hider refusal");
    CHECK(logs == 0, "Side left its place %d times", logs);
    return 1;
}

/* 19. a real window, driven only by its messages: our own ReleaseCapture never cancels the drop; a right
   click mid-drag keeps the capture; a stolen capture or a focus loss cancels; Ctrl reaches the swap */
static void w_t1_body(void) {
    static const char *const names[] = { "Picker", "Preview", "Log", "Settings" };
    int i;
    for (i = 0; i < 4; i++) if (gy_tile(names[i])) { gy_text("%s", names[i]); gy_button(names[i]); }
}
static void w_t1_pump(void) {
    MSG m;
    int k;
    for (k = 0; k < 4; k++) {
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        while (gy_wants_frame()) { gy_frame(); w_t1_body(); gy_end(); }
    }
}
static void w_t1_msg(UINT msg, WPARAM wp, int x, int y) { SendMessageW(gy__c.hwnd, msg, wp, MAKELPARAM(x, y)); w_t1_pump(); }
static void w_t1_drag(const char *nm, int x, int y, int how) {   /* how 1: a right click in the middle; 2: Ctrl at the release */
    int x0, y0;
    t1_title(nm, &x0, &y0);
    w_t1_msg(WM_MOUSEMOVE, 0, x0, y0);
    w_t1_msg(WM_LBUTTONDOWN, MK_LBUTTON, x0, y0);
    w_t1_msg(WM_MOUSEMOVE, MK_LBUTTON, x0 + 20, y0 + 20);
    w_t1_msg(WM_MOUSEMOVE, MK_LBUTTON, x, y);
    if (how == 1) { w_t1_msg(WM_RBUTTONDOWN, MK_LBUTTON | MK_RBUTTON, x, y); w_t1_msg(WM_RBUTTONUP, MK_LBUTTON, x, y); }
    if (how == 2) { SendMessageW(gy__c.hwnd, WM_KEYDOWN, VK_CONTROL, 0); w_t1_pump(); }
}
static int t_w_t1_drag(void) {
    static char a[2048], want[2048], got[2048];
    int x, y, cap_ok = 0;
    gy__ir pk, lg;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_t1_drag", .w = 1100, .h = 700 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    gy_tile_close("Extra");
    gy__ask(2); w_t1_pump();
    t1_save(a);
    t1_zone_xy("Picker", GY__Z_TOP, &x, &y);
    w_t1_drag("Log", x, y, 0);
    CHECK(gy__c.td.on && gy__c.td.verdict == GY__DV_OK, "the real drag shows no open zone (on %d, verdict %d)", gy__c.td.on, gy__c.td.verdict);
    w_t1_msg(WM_LBUTTONUP, 0, x, y);
    t1_save(want);
    CHECK(strcmp(a, want) && gy__c.td.tile == -1, "the real drop did not land: %s", want);
    /* (a) a right click in the middle: the drop still lands, the capture stays until the left goes up */
    CHECK(gy_tiles_load(a), "reload"); gy__ask(2); w_t1_pump();
    w_t1_drag("Log", x, y, 1);
    cap_ok = GetCapture() == gy__c.hwnd;
    w_t1_msg(WM_LBUTTONUP, 0, x, y);
    t1_save(got);
    CHECK(cap_ok && !strcmp(got, want), "a right click mid-drag: capture %d, line %s", cap_ok, got);
    /* (b) the capture taken by another window: no drop */
    {   HWND o = CreateWindowExW(0, L"STATIC", L"other", WS_POPUP, 0, 0, 10, 10, NULL, NULL, GetModuleHandleW(NULL), NULL);
        CHECK(gy_tiles_load(a), "reload"); gy__ask(2); w_t1_pump();
        w_t1_drag("Log", x, y, 0);
        SetCapture(o); w_t1_pump();
        CHECK(gy__c.td.tile == -1 && gy__c.active == 0, "a stolen capture: tile %d, active %x", gy__c.td.tile, gy__c.active);
        w_t1_msg(WM_LBUTTONUP, 0, x, y);
        ReleaseCapture(); DestroyWindow(o); w_t1_pump();
        t1_save(got);
        CHECK(!strcmp(got, a), "a stolen capture dropped: %s", got); }
    /* (c) the focus lost mid-drag; (d) in the move mode */
    w_t1_drag("Log", x, y, 0);
    SendMessageW(gy__c.hwnd, WM_KILLFOCUS, 0, 0); w_t1_pump();
    CHECK(gy__c.td.tile == -1, "WM_KILLFOCUS did not end the drag");
    w_t1_msg(WM_LBUTTONUP, 0, x, y);
    gy_tile_focus("Log"); gy__ask(1); w_t1_pump();
    SendMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0x20000000); SendMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_SHIFT, 0x20000000);
    SendMessageW(gy__c.hwnd, WM_SYSKEYDOWN, 'M', 0x20000000); w_t1_pump();
    SendMessageW(gy__c.hwnd, WM_SYSKEYUP, 'M', (LPARAM)0xE0000000u); SendMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_SHIFT, (LPARAM)0xE0000000u); SendMessageW(gy__c.hwnd, WM_KEYUP, VK_MENU, (LPARAM)0xC0000000u); w_t1_pump();
    CHECK(gy__c.td.keys, "Alt+Shift+M through the messages started no move mode");
    SendMessageW(gy__c.hwnd, WM_KILLFOCUS, 0, 0); w_t1_pump();
    t1_save(got);
    CHECK(!gy__c.td.keys && !strcmp(got, a), "WM_KILLFOCUS in the move mode: mode %d, %s", gy__c.td.keys, got);
    /* (e) Ctrl down before the release: the swap */
    pk = l1_r("Picker"); lg = l1_r("Log");
    w_t1_drag("Log", x, y, 2);
    w_t1_msg(WM_LBUTTONUP, 0, x, y);
    SendMessageW(gy__c.hwnd, WM_KEYUP, VK_CONTROL, (LPARAM)0xC0000000u); w_t1_pump();
    CHECK(t1_req(l1_r("Log"), pk) && t1_req(l1_r("Picker"), lg), "Ctrl through the messages: Log %d,%d %dx%d (Picker was %d,%d %dx%d)", T1R(l1_r("Log")), T1R(pk));
    LOG("a real drop lands; a right click mid-drag keeps the capture; a stolen capture and a focus loss cancel; the move mode ends on a focus loss; Ctrl swaps; ");
    return 1;
}

#ifdef GUICY_TILING_FULL
/* 21. Alt+drag a tile's body: a title drag from anywhere in it; owned, the app gets it */
static int t1_btn(const char *nm, int *x, int *y) {
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, nm) && (int)tx[i].r.y > l1_r(nm).y + gy__c.rs.title + gy__c.rs.row_h) { *x = (int)tx[i].r.x + 4; *y = (int)tx[i].r.y + 4; return 1; }
    return 0;
}
static int t_t1f_alt_drag(void) {
    static char want[2048], got[2048];
    int x, y, bx, by, owned = GY_KEYCODE(GY_MOD_ALT, GY_KEY_MOUSE_L);
    if (!t1_mouse_line("Picker", "Settings", GY__Z_MID, want)) return 0;
    if (!t1_open()) return 0;
    CHECK(t1_btn("Picker", &bx, &by), "no Picker button");
    t1_zone_xy("Settings", GY__Z_MID, &x, &y);
    gy_input_key(GY_KEY_ALT, 1);
    t1_press(bx, by);
    CHECK(gy__c.td.tile == t1_t("Picker") && gy__c.active == GY__DRAG_ID(t1_t("Picker")), "Alt+press on Picker's body: tile %d", gy__c.td.tile);
    t1_move((bx + x) / 2, (by + y) / 2); t1_move(x, y); t1_f();
    gy_input_key(GY_KEY_ALT, 0);
    t1_up(); t1_rest(); t1_save(got);
    CHECK(!strcmp(got, want) && T1.clicks[0] == 0, "Alt+drag: %s (want %s), clicks %d", got, want, T1.clicks[0]);
    if (!t1_open()) return 0;
    gy_keys_owned(&owned, 1);
    CHECK(strstr(gy_last_error(), "Alt+drag"), "owning Alt+drag gave no banner: %s", gy_last_error());
    t1_save(want); CHECK(t1_btn("Picker", &bx, &by), "no Picker button");
    gy_input_key(GY_KEY_ALT, 1); t1_press(bx, by); gy_input_button(0, 0); t1_f(); gy_input_key(GY_KEY_ALT, 0); t1_rest();
    t1_save(got);
    CHECK(T1.clicks[0] == 1 && !strcmp(got, want) && gy__c.td.tile == -1, "owned: clicks %d, line %s", T1.clicks[0], got);
    LOG("Alt+drag of Picker's body = its title drag, no click; owned: the banner, the click, nothing moves; ");
    return 1;
}

/* 22. Alt+right-drag: the nearest inner divider moves by exactly the pointer's delta */
static int t_t1f_alt_resize(void) {
    static const float fs[3] = { 1, 1.25f, 1.5f };
    static char a[2048], b[2048];
    int k, d, s, bad = 0, n = 0;
    for (k = 0; k < 3; k++) {
        if (!l1_open(0)) return 0;
        t1_f = l1_scene;
        gy_scale_set(fs[k]); frames(l1_scene, 3);
        for (s = -1; s <= 1; s += 2) for (d = 1; d <= 40; d += 3) {
            gy__ir m = l1_r("Main");
            int x = m.x + m.w - 6, y = m.y + m.h / 2, w0 = m.w, want = gy__clampi(w0 + s * d, gy__c.rs.tile_w, w0 + l1_r("Log").w - gy__c.rs.tile_w), sh0 = gy__tiles_short();
            gy_input_key(GY_KEY_ALT, 1);
            tick(450); gy_input_mouse(x, y); l1_scene(); gy_input_button(1, 1); l1_scene();
            CHECK(gy__c.rdrag_c >= 0, "factor %.2f: no Alt+right-drag started", (double)fs[k]);
            gy_input_mouse(x + s * d, y); l1_scene();
            n++;
            if (want != w0 + s * d) { if (gy__tiles_short() > sh0) { if (bad < 3) LOG("factor %.2f delta %d: a tile went under its minimum (short %d, was %d); ", (double)fs[k], s * d, gy__tiles_short(), sh0); bad++; } }   /* clamped: it stops where every tile fits */
            else if (l1_r("Main").w != want) { if (bad < 3) LOG("factor %.2f delta %d: Main %d px, want %d; ", (double)fs[k], s * d, l1_r("Main").w, want); bad++; }
            gy_input_button(1, 0); l1_scene(); gy_input_key(GY_KEY_ALT, 0); l1_scene();
            CHECK(gy__c.rdrag_c < 0 && gy__c.popup_id == 0, "the release left the drag or opened a menu");
        }
    }
    CHECK(!bad, "%d of %d deltas not exact", bad, n);
    /* Esc puts it back */
    if (!l1_open(0)) return 0;
    t1_save(a);
    {   gy__ir m = l1_r("Main"); int x = m.x + m.w - 6, y = m.y + m.h / 2;
        gy_input_key(GY_KEY_ALT, 1); tick(450); gy_input_mouse(x, y); l1_scene(); gy_input_button(1, 1); l1_scene();
        gy_input_mouse(x + 50, y); l1_scene();
        gy_input_key(GY_KEY_ESC, 1); l1_scene(); gy_input_key(GY_KEY_ESC, 0);
        gy_input_button(1, 0); l1_scene(); gy_input_key(GY_KEY_ALT, 0); l1_scene(); }
    t1_save(b);
    CHECK(!strcmp(a, b) && gy__c.popup_id == 0, "Esc did not put the divider back: %s", b);
    /* a SIZE-locked side refuses with the note: Side's divider from Main's left edge */
    if (!l1_open(GY_LOCK_SIZE)) return 0;
    {   gy__ir m = l1_r("Main"); int x = m.x + 6, y = m.y + m.h / 2;
        gy_input_key(GY_KEY_ALT, 1); tick(450); gy_input_mouse(x, y); l1_scene(); gy_input_button(1, 1); l1_scene();
        CHECK(gy__c.rdrag_c < 0 && !strcmp(gy__c.lock_msg, "Locked: Side"), "Alt+right-drag beside a SIZE-locked Side: drag %d, \"%s\"", gy__c.rdrag_c, gy__c.lock_msg);
        gy_input_button(1, 0); l1_scene(); gy_input_key(GY_KEY_ALT, 0); l1_scene(); }
    LOG("%d Alt+right-drags at 1, 1.25 and 1.5: each exact in px; Esc puts it back; no menu; a SIZE lock refuses with the note; ", n);
    return 1;
}

/* 23. the window's outer strips */
static int t1_edge_run(int z, int release, int lock, gy__ir *prev, int *shown) {
    gy__ir A, q;
    int x, y;
    if (!l1_open_w(lock, 260, 1400, 800)) return 0;   /* Side 260 DIPs: a strip scales it by 0.75 and it stays over its minimum */
    t1_f = l1_scene;
    q = gy__strip_r(z); A = gy__tile_area();
    x = q.x + q.w / 2; y = q.y + q.h / 2;
    t1_drag_to("Log", x, y);
    *shown = gy__c.td.zone == z && gy__c.td.verdict == GY__DV_OK; *prev = gy__c.td.prev;
    CHECK(gy__c.td.zone == z, "%s: the zone at %d,%d is %d", t1_zn[z], x, y, gy__c.td.zone);
    if (!*shown && !lock) LOG("%s: verdict %d (open %x, vz %d %d %d %d, target %d); ", t1_zn[z], gy__c.td.verdict, gy__c.td.open, gy__c.td.vz[6], gy__c.td.vz[7], gy__c.td.vz[8], gy__c.td.vz[9], gy__c.td.target);
    if (!release) return 1;
    t1_up(); t1_rest();
    if (*shown) {
        gy__ir r = l1_r("Log");
        int edges = (r.x == A.x) + (r.y == A.y) + (r.x + r.w == A.x + A.w) + (r.y + r.h == A.y + A.h);
        CHECK(t1_req(r, *prev) && edges >= 3, "%s: Log %d,%d %dx%d, the preview %d,%d %dx%d, %d area edges", t1_zn[z], T1R(r), T1R(*prev), edges);
    }
    return 1;
}
static int t_t1f_edges(void) {
    int z, s;
    gy__ir p;
    for (z = GY__Z_EDGE_L; z <= GY__Z_EDGE_B; z++) { if (!t1_edge_run(z, 1, 0, &p, &s)) return 0; CHECK(s, "%s not offered", t1_zn[z]); }
    if (!l1_open_w(GY_LOCK_MOVE, 260, 1400, 800)) return 0;
    CHECK(gy__c.tn[gy__c.troot].arr == GY_ARR_H && gy__tn_kid(gy__c.troot, 0) == l1_leaf("Side"), "l1_scene's root is not H with Side first");
    for (z = GY__Z_EDGE_L; z <= GY__Z_EDGE_B; z++) {
        if (!t1_edge_run(z, 1, GY_LOCK_MOVE, &p, &s)) return 0;
        CHECK(s == (z == GY__Z_EDGE_R), "Side MOVE-locked: %s %s", t1_zn[z], s ? "open" : "closed");
    }
    {   gy__ir g = gy__guide_r(l1_r("Log"), GY__Z_RIGHT), q = gy__strip_r(GY__Z_EDGE_R);
        LOG("a guide reaching into a strip: %s (Log's RIGHT guide ends at %d, the strip starts at %d); ",
            g.x + g.w > q.x ? "it does here" : "not possible with title-sized guides and a 2-split strip", g.x + g.w, q.x); }
    LOG("4 strips: preview = result, the tile on 3 area edges; with Side MOVE-locked only EDGE_R; ");
    return t1_edge_run(GY__Z_EDGE_R, 0, 0, &p, &s);   /* the picture: held on the right strip */
}

/* 24. the preselection: presel_* (Ctrl+Alt+Shift+arrows) mark where the next tile goes; pressed by their binding */
static void t1_ka(int a) { int k = gy__c.tkeys[a]; t1_k(k >> 16, k & 0xFFFF); }
static int t_t1f_presel(void) {
    static char a[2048], b[2048];
    gy__ir p;
    int c0;
    if (!t1_open()) return 0;
    gy_allow_user_lock(1);
    gy_tile_focus("Preview"); t1_f();
    t1_ka(GY__TA_PRESEL_R);
    CHECK(gy__c.presel_leaf == l1_leaf("Preview") && gy__c.presel_side == GY_SIDE_RIGHT, "presel_right: presel %d side %d", gy__c.presel_leaf, gy__c.presel_side);
    t1_ka(GY__TA_PRESEL_R);
    CHECK(gy__c.presel_leaf == -1, "the same key again did not clear it");
    t1_ka(GY__TA_PRESEL_R);
    p = gy__c.presel_r; t1_save(a);
    CHECK(!strstr(a, "presel") && !strcmp(a, a), "");
    tick(2100); t1_f(); t1_settle();
    CHECK(!gy_wants_frame(), "the preselection shown is not idle");
    c0 = gy_layout_undo_count();
    T1.extra[0] = "Extra"; T1.nextra = 1; gy_tile_open("Extra"); t1_f(); t1_f();
    CHECK(t1_req(l1_r("Extra"), p) && gy__c.presel_leaf == -1 && gy_layout_undo_count() == c0, "Extra at %d,%d %dx%d, the preview %d,%d %dx%d; undo count %d (was %d)", T1R(l1_r("Extra")), T1R(p), gy_layout_undo_count(), c0);
    /* a SPLIT-locked leaf refuses with the note; the API answers as the key does */
    if (!t1_open()) return 0;
    gy_tile_rule("Preview", (gy_rule){ .lock = GY_LOCK_SPLIT }); t1_f();
    gy_tile_focus("Preview"); t1_f();
    t1_ka(GY__TA_PRESEL_R);
    CHECK(gy__c.presel_leaf == -1 && !strcmp(gy__c.lock_msg, "Locked: Preview"), "on a SPLIT leaf: presel %d, \"%s\"", gy__c.presel_leaf, gy__c.lock_msg);
    CHECK(gy_tile_presel("Preview", GY_SIDE_RIGHT) == 0 && gy_tile_presel("Log", GY_SIDE_BOTTOM) == 1, "gy_tile_presel's answers");
    t1_save(b); gy_tiles_load(b); t1_f();
    CHECK(gy__c.presel_leaf == -1, "a load kept the preselection");
    CHECK(gy_tile_presel("Log", GY_SIDE_BOTTOM) == 1, "set again"); gy_tiles_reset(); t1_f();
    CHECK(gy__c.presel_leaf == -1, "a reset kept the preselection");
    /* a lock set after it: the preview goes on the next frame, Extra opens by today's placing, no note */
    if (!t1_open()) return 0;
    CHECK(gy_tile_presel("Log", GY_SIDE_BOTTOM) == 1, "set");
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SPLIT }); tick(2100); t1_f();
    CHECK(gy__c.presel_leaf == -1 && !gy__c.lock_msg[0], "the re-check after a lock: presel %d, \"%s\"", gy__c.presel_leaf, gy__c.lock_msg);
    if (!t1_open()) return 0;
    CHECK(gy_tile_presel("Log", GY_SIDE_BOTTOM) == 1, "set");
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SPLIT });
    T1.extra[0] = "Extra"; T1.nextra = 1; gy_tile_open("Extra"); t1_f();
    CHECK(gy__c.presel_leaf == -1 && !gy__c.lock_msg[0] && l1_leaf("Extra") >= 0 && l1_leaf("Extra") != l1_leaf("Log"), "the lock and the open in one frame: \"%s\"", gy__c.lock_msg);
    /* a phantom slot that last held a locked tile */
    if (!t1_open()) return 0;
    gy__c.tl[gy__c.ntl].lock = GY_LOCK_ALL;
    CHECK(gy_tile_presel("Log", GY_SIDE_BOTTOM) == 1, "a slot left over from a locked tile refused the preselection");
    LOG("set, cleared by the same key, idle, Extra at its preview with no undo step; a SPLIT leaf refuses; the API; a load and a reset clear it; a later lock clears it quietly; ");
    gy_tile_focus("Preview"); t1_f();
    return 1;                                  /* the picture: Log's bottom marked */
}

/* 25. the divider menu (right-click on a divider) and the equal key */
static void t1_div_xy(const char *a, int *x, int *y) { gy__ir r = l1_r(a); *x = r.x + r.w + gy__c.rs.split / 2; *y = r.y + r.h / 2; }
static int t1_dmenu_pick(int row) {             /* open the Picker|Settings divider's menu and click a row */
    static const char *const rows[4] = { "Equal sizes", "Swap sides", "Join as tabs", "Turn" };
    const gy_test_text *tx;
    int x, y, i, n;
    t1_div_xy("Picker", &x, &y);
    tick(450); gy_input_mouse(x, y); t1_f(); gy_input_button(1, 1); t1_f(); gy_input_button(1, 0); t1_f();
    if (!gy__c.dmenu || !gy__c.popup_id) return 0;
    gy_input_mouse(-100, -100); t1_f();
    if (row < 0) return 1;
    n = gy_test_texts(&tx);
    for (i = 0; i < n && strcmp(tx[i].s, rows[row]); i++) {}
    if (i == n) return 0;
    x = (int)tx[i].r.x + 4; y = (int)tx[i].r.y + (int)tx[i].r.h / 2;
    gy_input_mouse(x, y); t1_f(); gy_input_button(0, 1); t1_f(); gy_input_button(0, 0); t1_f();
    gy_input_mouse(-100, -100); t1_f(); t1_f();
    return 1;
}
static int t_t1f_divider_menu(void) {
    static char want[2048], got[2048], a[2048], k[1024];   /* T2: the full key line is over 600 bytes */
    int owned = GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'E');
    if (!t1_open()) return 0;
    gy_allow_user_lock(1);
    CHECK(t1_dmenu_pick(0), "the divider menu did not open");
    CHECK(abs(l1_r("Picker").w - l1_r("Settings").w) <= 1, "Equal sizes: %d and %d px", l1_r("Picker").w, l1_r("Settings").w);
    if (!t1_open()) return 0;
    gy_tile_focus("Picker"); t1_f(); t1_k(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT); t1_save(want);
    if (!t1_open()) return 0;
    CHECK(t1_dmenu_pick(1), "open"); t1_save(got);
    CHECK(!strcmp(got, want), "Swap sides: %s, the swap key %s", got, want);
    if (!t1_open()) return 0;
    CHECK(t1_dmenu_pick(2), "open");
    CHECK(l1_leaf("Picker") == l1_leaf("Settings"), "Join as tabs: not one stack");
    if (!t1_open()) return 0;
    gy_tile_focus("Picker"); t1_f(); t1_ka(GY__TA_FLIP); t1_save(want);
    if (!t1_open()) return 0;
    CHECK(t1_dmenu_pick(3), "open"); t1_save(got);
    CHECK(!strcmp(got, want), "Turn: %s, the flip key %s", got, want);
    /* Settings MOVE-locked: Swap and Join greyed; they change nothing, no note */
    if (!t1_open()) return 0;
    gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_MOVE }); t1_f(); tick(2100); t1_f();
    t1_save(a);
    CHECK(gy__div_swap(gy__c.tn[l1_leaf("Picker")].parent, 0, 0) == 0 && gy__div_join(gy__c.tn[l1_leaf("Picker")].parent, 0, 0) == 0, "the quiet gates let Swap or Join through");
    CHECK(t1_dmenu_pick(1), "open"); t1_save(got);
    CHECK(!strcmp(a, got) && !gy__c.lock_msg[0], "a greyed Swap: %s, \"%s\"", got, gy__c.lock_msg);
    CHECK(t1_dmenu_pick(-1), "open"); t1_k(0, GY_KEY_ESC); t1_f();
    CHECK(gy__c.popup_id == 0, "Esc did not close the menu");
    /* the key: Alt+Shift+E equals the menu's Equal sizes; again nothing; locked: the note; owned: the banner */
    if (!t1_open()) return 0;
    CHECK(t1_dmenu_pick(0), "open"); t1_save(want);
    if (!t1_open()) return 0;
    gy_allow_user_lock(1);
    gy_tile_focus("Picker"); t1_f(); t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'E'); t1_save(got);
    CHECK(!strcmp(got, want), "Alt+Shift+E: %s, the menu %s", got, want);
    t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'E'); t1_save(a);
    CHECK(!strcmp(a, got) && !gy__c.lock_msg[0], "Alt+Shift+E again changed something");
    gy_layout_lock(1); t1_k(GY_MOD_ALT | GY_MOD_SHIFT, 'E'); t1_save(a); gy_layout_lock(0);
    CHECK(!strcmp(a, got) && !strncmp(gy__c.lock_msg, "Locked", 6), "Alt+Shift+E under the layout lock: \"%s\"", gy__c.lock_msg);
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "equal=Alt+Shift+E"), "the keys line has no equal=Alt+Shift+E: %s", k);
    gy_keys_owned(&owned, 1);
    CHECK(strstr(gy_last_error(), "equal"), "owning Alt+Shift+E: no banner (%s)", gy_last_error());
    LOG("Equal, Swap (= the swap key), Join, Turn (= the flip key); greyed rows do nothing; Esc; Alt+Shift+E = Equal, again nothing, locked: the note, owned: the banner; ");
    if (!t1_open()) return 0;
    gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_MOVE }); t1_f();
    return t1_dmenu_pick(-1);                  /* the picture: the menu open, Swap and Join greyed */
}

/* 26. the full fuzz: Alt+drags, Alt+right-drags, strip drops, the preselection, Alt+Shift+E, menu picks */
static int t_t1f_fuzz(void) {
    static const char *const nm[3] = { "Main", "Log", "Pad" };
    static char a[2048], b[2048];
    int i, n = QN(6000), strips[GY__Z_COUNT], landed = 0, zoomed_drop = 0;
    memset(strips, 0, sizeof strips);
    gy_shutdown();
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); memset(&T1, 0, sizeof T1); t1_f = t1z_scene; t1z_rng = fz_begin("t1f_fuzz", 0xF11u);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_CLOSE });   /* no MOVE: every strip can land */
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SPLIT });
    gy_allow_user_lock(1);
    gy_input_mouse(-100, -100); frames(t1z_scene, 3);
    for (i = 0; i < n; i++) {
        unsigned r;
        int t, x, y, x0, y0;
        FZ_AT(i);
        r = t1z_rand() % 100;
        t = (int)(t1z_rand() % 3);
        if (l1_leaf(nm[t]) < 0) { gy_tile_open(nm[t]); t1_f(); continue; }
        t1_save(a);
        if (r < 30) {                          /* an Alt+drag of a body or a strip drop from a title */
            int z = GY__Z_EDGE_L + (int)(t1z_rand() % 4), alt = t1z_rand() % 2, ctrl = t1z_rand() % 6 == 0, zm = gy__c.tzoom >= 0;
            gy__ir q = gy__strip_r(z), L = l1_r(nm[t]);
            gy__ir prev;
            int sh, zz, dt;
            x = q.x + q.w / 2; y = q.y + (int)(t1z_rand() % (unsigned)gy__maxi(1, q.h));
            if (alt) { x0 = L.x + L.w / 2; y0 = L.y + L.h / 2; gy_input_key(GY_KEY_ALT, 1); } else t1_title(nm[t], &x0, &y0);
            t1_press(x0, y0); if (alt) gy_input_key(GY_KEY_ALT, 0);
            dt = gy__c.td.tile;                /* an Alt+drag moves the body's active tab */
            t1_move((x0 + x) / 2, (y0 + y) / 2); if (ctrl) gy_input_key(GY_KEY_CTRL, 1);
            t1_move(x, y); t1_f();
            sh = gy__c.td.on && gy__c.td.verdict == GY__DV_OK; prev = gy__c.td.prev; zz = gy__c.td.zone;
            if (t1z_rand() % 8 == 0) { hold_tk(GY__TA_ZOOM, 1); t1_f(); hold_tk(GY__TA_ZOOM, 0); sh = 0; }
            t1_up(); gy_input_key(GY_KEY_CTRL, 0); t1_rest(); t1_save(b);
            if (strcmp(a, b) && !ctrl) {
                CHECK(sh, "event %d: a drop that was not shown landed", i);
                CHECK(dt >= 0 && gy__tile_leaf(dt) >= 0 && t1_req(gy__c.tn[gy__tile_leaf(dt)].r, prev), "event %d (alt %d): %s lands off the preview %d,%d %dx%d (zone %d): %s -> %s", i, alt, dt >= 0 ? gy__c.tl[dt].name : "?", T1R(prev), zz, a, b);
                if (zz >= GY__Z_EDGE_L) strips[zz]++;
                landed++; if (zm) zoomed_drop++;
            }
        } else if (r < 45) {                   /* an Alt+right-drag */
            gy__ir L = l1_r(nm[t]);
            int sh0 = gy__tiles_short(), took;
            x = L.x + (int)(t1z_rand() % (unsigned)gy__maxi(1, L.w)); y = L.y + (int)(t1z_rand() % (unsigned)gy__maxi(1, L.h));
            gy_input_key(GY_KEY_ALT, 1); tick(450); gy_input_mouse(x, y); t1_f(); gy_input_button(1, 1); t1_f();
            took = gy__c.rdrag_eat;            /* the gesture took the press (not while a popup is open or a tile zoomed) */
            t1_move(x + (int)(t1z_rand() % 81) - 40, y + (int)(t1z_rand() % 81) - 40);
            if (t1z_rand() % 6 == 0) { gy_input_key(GY_KEY_ESC, 1); t1_f(); gy_input_key(GY_KEY_ESC, 0); }
            gy_input_button(1, 0); t1_f(); gy_input_key(GY_KEY_ALT, 0); t1_f();
            CHECK(gy__c.rdrag_c < 0 && (!took || gy__c.popup_id == 0) && gy__tiles_short() <= sh0, "event %d: after an Alt+right-drag: drag %d, popup %x, short %d (was %d)", i, gy__c.rdrag_c, gy__c.popup_id, gy__tiles_short(), sh0);
        } else if (r < 60) {                   /* the preselection and Alt+Shift+E */
            static const int ks[5] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, 'E' };
            int k = (int)(t1z_rand() % 5);
            gy_tile_focus(nm[t]); t1_f();
            if (k < 4) t1_ka(GY__TA_PRESEL_L + k); else key(t1_f, GY_MOD_ALT | GY_MOD_SHIFT, ks[k]);   /* presel_* by their binding */
            if (gy__c.presel_leaf >= 0 && t1z_rand() % 2) {
                gy__ir p = gy__c.presel_r;
                T1.extra[0] = "New"; T1.nextra = 1; gy_tile_open("New"); t1_f();
                CHECK(gy__c.presel_leaf == -1 && (t1_req(l1_r("New"), p) || l1_leaf("New") >= 0), "event %d: the preselection", i);
                gy_tile_close("New"); T1.nextra = 0; t1_f();
            }
        } else if (r < 70) {                   /* a divider menu pick */
            int p = gy__c.troot, c;
            for (c = 0; c < GY__TNODES; c++) if (gy__c.tn[c].used && !gy__c.tn[c].leaf && !GY__HIDES(c) && gy__tn_shown(c) && gy__c.tn[c].nkids >= 2) { p = c; if (t1z_rand() % 2) break; }
            if (p >= 0 && !gy__c.tn[p].leaf && !GY__HIDES(p) && gy__c.tn[p].nkids >= 2) {
                gy__tnode *A = &gy__c.tn[gy__c.tn[p].first];
                x = gy__c.tn[p].arr == GY_H ? A->r.x + A->r.w + gy__c.rs.split / 2 : A->r.x + A->r.w / 2;
                y = gy__c.tn[p].arr == GY_H ? A->r.y + A->r.h / 2 : A->r.y + A->r.h + gy__c.rs.split / 2;
                tick(450); gy_input_mouse(x, y); t1_f(); gy_input_button(1, 1); t1_f(); gy_input_button(1, 0); t1_f();
                gy_input_mouse(-100, -100); t1_f();
                if (gy__c.dmenu) {
                    static const char *const rows[4] = { "Equal sizes", "Swap sides", "Join as tabs", "Turn" };
                    const gy_test_text *tx;
                    int k, nt = gy_test_texts(&tx), m = (int)(t1z_rand() % 5);
                    for (k = 0; m < 4 && k < nt && strcmp(tx[k].s, rows[m]); k++) {}
                    if (m < 4 && k < nt) { gy_input_mouse((int)tx[k].r.x + 4, (int)tx[k].r.y + 4); t1_f(); gy_input_button(0, 1); t1_f(); gy_input_button(0, 0); t1_f(); gy_input_mouse(-100, -100); t1_f(); }
                    else t1_k(0, GY_KEY_ESC);
                    t1_f();
                }
            }
        } else if (r < 80) { gy_tile_focus(nm[t]); t1_f(); if (t1z_rand() % 2) key_tk(t1_f, GY__TA_ZOOM); else key(t1_f, GY_MOD_ALT, GY_KEY_BACK); }
        else if (r < 88) { gy_tiles_reset(); t1_f(); }
        else { int w = 700 + (int)(t1z_rand() % 600), h = 420 + (int)(t1z_rand() % 300); gy_offscreen(w, h); t1_f(); t1_f(); }
        t1_f();
        CHECK(gy__tn_check() == 0, "event %d: check %d", i, gy__tn_check());
        CHECK(gy__c.td.tile == -1 || gy__c.td.keys, "event %d: a drag left over", i);
        CHECK(gy__c.down[0] | gy__c.down[1] | gy__c.down[2] || gy__c.active == 0 || gy__c.popup_id, "event %d: active %x with no button down", i, gy__c.active);
    }
    LOG("%d events: %d drops landed (strips left %d right %d top %d bottom %d), none while zoomed (%d); ", n, landed, strips[6], strips[7], strips[8], strips[9], zoomed_drop);
    CHECK(strips[6] && strips[7] && strips[8] && strips[9], "a strip was never applied");
    CHECK(zoomed_drop == 0, "a drop landed while a tile was zoomed");
    return 1;
}

/* 20. the full extras are look-neutral at rest: the pre-T1 full build's draw list */
static int t_t1f_neutral(void) { return t_t1_rest_neutral(); }
#endif
