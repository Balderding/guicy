/* t4_tests.inc - T4's tests (plans/t4.md 4): floating tiles, the scratchpad, auto-hide tiles, included by
   gytest.c after w5_tests.inc (it uses W5 core's runner and window scene). Every key is pressed by its
   binding (gy__c.tkeys[GY__TA_*]). "check" is gy__tn_check() == 0 && gy__ovl_check() == 0. */
#ifndef GUICY_NO_OVERLAY

/* --- the scene: up to 12 tiles by name, each with its name and a button; W5 core's windows when on ----- */
static struct {
    const char *names[16];
    int n, btn[16], ret[16], edit_in, key_d, combo_in, combo_sel, menu_in, menu_pick;
    gy__ir br[16], er, cr, dock_r;
    int dock;
    float dsize;
    void (*each)(void);
    char edit[64];
    uint32_t bid[16];
} T4;
static void t4_scene(void) {
    int i, k;
    if (T4.each) T4.each();                     /* an app that calls its rules every frame */
    if (T4.dock) { gy_dock_begin("t4dock", GY_SIDE_LEFT | GY_DOCK_LOCK, &T4.dsize, 200); T4.dock_r = GY__L.area; gy_dock_end(); }
    for (i = 0; i < T4.n; i++) {
        T4.ret[i] = gy_tile(T4.names[i]);
        if (!T4.ret[i]) continue;
        gy_text("%s", T4.names[i]);
        if (gy_button(T4.names[i])) T4.btn[i]++;
        T4.br[i] = gy__c.last; T4.bid[i] = gy__c.last_id;
        if (T4.edit_in == i + 1) { gy_edit("Type", T4.edit, sizeof T4.edit); T4.er = gy__c.last; }
        if (T4.combo_in == i + 1) { gy_combo("Pick##t4", &T4.combo_sel, "One\0Two\0Three\0"); T4.cr = gy__c.last; }
    }
    for (k = 0; k < 4; k++) w5_win_ui(k);
    if (gy_key_pressed('D')) T4.key_d++;
    (void)0;
}
static void t4_names(const char *list) {      /* "A;B;C" */
    static char buf[512];
    char *s;
    T4.n = 0;
    strncpy(buf, list, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    for (s = buf; *s && T4.n < 16;) {
        char *e = strchr(s, ';');
        T4.names[T4.n++] = s;
        if (!e) break;
        *e = 0; s = e + 1;
    }
}
/* a fresh 1540x950 (or w x h) frame with these tiles, the line loaded (NULL: the code layout), 3 frames */
static int t4_open_ex(int w, int h, const char *names, const char *line) {
    gy_shutdown();                             /* each scene starts clean (notes, locks, slots) */
    w5_reset(); X5.w[0].on = 0; X5.ntiles = 0;
    memset(&T4, 0, sizeof T4);
    t4_names(names);
    if (!open_at(w, h)) return 0;
    w5_ui = t4_scene;
    gy_input_mouse(-100, -100);
    w5_frames(2);
    if (line && !gy_tiles_load(line)) { LOG("the line %s did not load: %s; ", line, gy_last_error()); return 0; }
    w5_frames(3);
    return 1;
}
static __attribute__((unused)) int t4_open(const char *line) { return t4_open_ex(1540, 950, "Picker;Preview;Log;Settings", line); }
static int t4_t(const char *name) { return gy__tile_find(gy__hash(name, 0x711E)); }
static int t4_leaf(const char *name) { int t = t4_t(name); return t >= 0 ? gy__tile_leaf(t) : -1; }
static int t4_o(const char *name) { int t = t4_t(name); return t >= 0 ? gy__tl_ovl(t) : -1; }
static gy__ir t4_r(const char *name) { int l = t4_leaf(name); gy__ir z = { 0, 0, 0, 0 }; return l >= 0 ? gy__c.tn[l].r : z; }
static void t4_save(char *b, int cap) { if (!gy_tiles_save(b, cap)) snprintf(b, (size_t)cap, "(save failed: %s)", gy_last_error()); }
static void t4_focus(const char *name) { gy_tile_focus(name); w5_frames(2); }
static int t4_key(int a) { int u = w5_tkey(a); w5_frames(1); return u; }
static int t4_ok(void) { return gy__tn_check() == 0 && gy__ovl_check() == 0; }
#define T4_CHECK(what) CHECK(t4_ok(), "%s: check %d / %d", what, gy__tn_check(), gy__ovl_check())
/* every tile's leaf rect, in tile order (the "geom" of t4.md 4) */
static void t4_geom(gy__ir *g) { int i; for (i = 0; i < GY__TILEMAX; i++) { int l = i < gy__c.ntl ? gy__tile_leaf(i) : -1; g[i] = l >= 0 && gy__in_tree(l) ? gy__c.tn[l].r : (gy__ir){ 0, 0, 0, 0 }; } }
static int t4_paths_eq(const unsigned char (*pa)[GY__TDEPTH + 2], const int *na) {
    unsigned char p[GY__TDEPTH + 2];
    int i;
    for (i = 0; i < gy__c.ntl; i++) { int n = gy__tpath(i, p); if (n != na[i] || (n > 0 && memcmp(p, pa[i], (size_t)n))) return 0; }
    return 1;
}
static char T4A[GY__LINE_MAX + 1], T4B[GY__LINE_MAX + 1], T4C[GY__LINE_MAX + 1];

/* --- t4_float_toggle: float and back, case by case --------------------------------------------------- */
static int t4_round(const char *names, const char *line, const char *lift, float scale, const char *what) {
    gy__ir g0[GY__TILEMAX], g1[GY__TILEMAX], lr;
    unsigned char pa[GY__TILEMAX][GY__TDEPTH + 2];
    int na[GY__TILEMAX], i, o, P = -1, idx = 0;
    float sh0[GY__TILEMAX], sh1[GY__TILEMAX];
    gy_rect fr;
    if (!t4_open_ex(1540, 950, names, line)) return 0;
    if (scale != 1) { gy_scale_set(scale); w5_frames(3); }
    t4_save(T4A, sizeof T4A); t4_geom(g0);
    for (i = 0; i < gy__c.ntl; i++) na[i] = gy__tpath(i, pa[i]);
    if (t4_leaf(lift) >= 0 && gy__c.tn[t4_leaf(lift)].parent >= 0) {
        int c, k = 0;
        P = gy__c.tn[t4_leaf(lift)].parent;
        for (c = gy__c.tn[P].first; c >= 0; c = gy__c.tn[c].next, k++) sh0[k] = gy__c.tn[c].w;
        idx = k;
    }
    lr = t4_r(lift);
    t4_focus(lift);
    t4_key(GY__TA_FLOAT);
    o = t4_o(lift);
    CHECK(gy_tile_place_get(lift) == GY_PLACE_FLOAT && o >= 0, "%s: %s not floating (%d)", what, lift, gy_tile_place_get(lift));
    T4_CHECK(what);
    CHECK(gy_tile_float_rect(lift, &fr) && fr.x == (float)lr.x / gy__c.scale + 24 && fr.y == (float)lr.y / gy__c.scale + 24
          && fr.w == (float)lr.w / gy__c.scale && fr.h == (float)lr.h / gy__c.scale,
          "%s: the float's rect %.2f,%.2f %.2fx%.2f, the leaf was %d,%d %dx%d px", what, fr.x, fr.y, fr.w, fr.h, lr.x, lr.y, lr.w, lr.h);
    CHECK(gy__c.ofocus == o && gy__c.tfocus == gy__c.ovl[o].root, "%s: the float has not the focus", what);
    t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get(lift) == GY_PLACE_TREE, "%s: not back in the tree", what);
    t4_save(T4B, sizeof T4B); t4_geom(g1);
    CHECK(!strcmp(T4A, T4B), "%s: the line %s, before %s", what, T4B, T4A);
    CHECK(!memcmp(g0, g1, sizeof g0), "%s: the geometry changed", what);
    CHECK(t4_paths_eq((const unsigned char (*)[GY__TDEPTH + 2])pa, na), "%s: a path changed", what);
    if (P >= 0 && gy__c.tn[t4_leaf(lift)].parent >= 0) {   /* the shares, compared as floats */
        int c, k = 0;
        P = gy__c.tn[t4_leaf(lift)].parent;
        for (c = gy__c.tn[P].first; c >= 0 && k < idx; c = gy__c.tn[c].next, k++) sh1[k] = gy__c.tn[c].w;
        CHECK(k == idx && !memcmp(sh0, sh1, sizeof(float) * (size_t)idx), "%s: the parent's shares are not bit for bit", what);
    }
    T4_CHECK(what);
    return 1;
}
static int t_t4_float_toggle(void) {
    int t;
    if (!t4_round("Picker;Preview;Log", "gy2:v1:H0.500([Picker],V0.400([Preview],[Log]))", "Picker", 1, "case 1")) return 0;
    if (!t4_round("A;B;C", "gy2:v1:H0.300,0.300([A],[B],[C])", "B", 1, "case 2 B")) return 0;
    if (!t4_round("A;B;C", "gy2:v1:H0.300,0.300([A],[B],[C])", "A", 1, "case 2 A")) return 0;
    if (!t4_round("A;B;C", "gy2:v1:H0.300,0.300([A],[B],[C])", "C", 1, "case 2 C")) return 0;
    if (!t4_round("A;B", "gy2:v1:H0.500([A],[B])", "A", 1, "case 3")) return 0;
    if (!t4_round("A", "gy2:v1:[A]", "A", 1, "case 4")) return 0;
    if (!t4_round("A;B;C;D", "gy2:v1:H0.500([D],T0.300,0.300*1([A],[B],[C]))", "B", 1, "case 5")) return 0;
    if (!t4_round("A;B;C;D", "gy2:v1:H0.500([D],[A|B|C]*1)", "B", 1, "case 6")) return 0;
    CHECK(gy__c.tn[t4_leaf("B")].active == 1, "case 6: B is not the active tab again");
    if (!t4_round("A;B;C", "gy2:v1:H0.300,0.300([A],[B],[C])", "B", 1.25f, "case 7")) return 0;
    {   /* (8) case 2, B floats, C closes: back at index 1, shape H(A, B) */
        if (!t4_open_ex(1540, 950, "A;B;C", "gy2:v1:H0.300,0.300([A],[B],[C])")) return 0;
        t4_focus("B"); t4_key(GY__TA_FLOAT);
        gy_tile_close("C"); w5_frames(2);
        t4_focus("B"); t4_key(GY__TA_FLOAT);
        t4_save(T4B, sizeof T4B);
        CHECK(!strncmp(T4B, "gy2:v1:H0.", 10) && strstr(T4B, "([A],[B])"), "case 8: %s", T4B);
        T4_CHECK("case 8");
    }
    {   /* (9) case 1, Picker floats, Preview splits: (c) wraps the node at the prefix */
        if (!t4_open_ex(1540, 950, "Picker;Preview;Log;New", "gy2:v1:H0.500([Picker],V0.400([Preview],[Log]))")) return 0;
        t4_focus("Picker"); t4_key(GY__TA_FLOAT);
        t4_focus("Preview"); gy_tile_open("New"); w5_frames(2);
        t4_focus("Picker"); t4_key(GY__TA_FLOAT);
        t4_save(T4B, sizeof T4B);
        CHECK(gy_tile_place_get("Picker") == GY_PLACE_TREE && strstr(T4B, "[Picker]"), "case 9: %s", T4B);
        T4_CHECK("case 9");
    }
#if GY__AUTO
    {   /* (10) T2: a lift from and a lower into an automatic container */
        if (!t4_open_ex(1540, 950, "A;B;C;D", "gy2:v1:M0.250,0.250,0.250/1/0.550([A],[B],[C],[D])")) return 0;
        t4_focus("C"); t4_key(GY__TA_FLOAT);
        CHECK(gy_tile_place_get("C") == GY_PLACE_FLOAT, "case 10: C not floating");
        T4_CHECK("case 10 lift");
        t4_key(GY__TA_FLOAT);
        t = t4_leaf("C");
        CHECK(t >= 0 && gy__c.tn[gy__c.tn[t].parent].arr == GY_ARR_MASTER, "case 10: C not back in the MASTER container");
        T4_CHECK("case 10 lower");
    }
#else
    (void)t;
#endif
    LOG("cases 1-7 exact (line, geometry, paths, shares bit for bit; 7 at 125 %%), 8 and 9 by shape%s; ", GY__AUTO ? ", 10 through MASTER" : "");
    /* the golden: case 1 with Picker floating */
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log", "gy2:v1:H0.500([Picker],V0.400([Preview],[Log]))")) return 0;
    t4_focus("Picker"); t4_key(GY__TA_FLOAT);
    w5_frames(2);
    return 1;
}

/* --- t4_float_drag: mouse move and size ------------------------------------------------------------- */
static void t4_pick2(void) {                   /* the open 3-item list (last frame's popup block): its 2nd item */
    int i;
    for (i = 0; i < gy__c.nblock_prev; i++) if (gy__c.block_own_prev[i] < 0) {
        gy__ir L = gy__c.block_prev[i];
        w5_click(L.x + 20, L.y + L.h / 2); w5_move(-100, -100);
        return;
    }
}
static int t4_tab2_x(gy__ir r) { return r.x + GY__S.inset + gy__text_w("Log", NULL) + 2 * GY__S.pad + 2 * GY__S.line + 10; }   /* a float's 2nd tab */
static int t_t4_float_drag(void) {
    gy_rect a, b;
    gy__ir r, P;
    int o, x, y, i, okf = 1, ok2 = 1;
#ifdef GUICY_TILING_FULL
    int u0;
#endif
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_focus("Picker"); t4_key(GY__TA_FLOAT);
    gy_tile_float_set("Picker", (gy_rect){ 300, 200, 500, 400 }); w5_frames(2);
    o = t4_o("Picker"); r = gy__c.ovl[o].r;
    gy_tile_float_rect("Picker", &a);
    x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;   /* the title, right of the tab */
#ifdef GUICY_TILING_FULL
    u0 = gy_layout_undo_count();
#endif
    w5_move(x, y); w5_down(); w5_move(x + 50, y + 25); w5_move(x + 100, y + 50); w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(b.x == a.x + 100 && b.y == a.y + 50 && b.w == a.w && b.h == a.h, "a title drag of (100, 50): %.1f,%.1f from %.1f,%.1f", b.x, b.y, a.x, a.y);
#ifdef GUICY_TILING_FULL
    CHECK(gy_layout_undo_count() == u0 + 1, "a drag is %d undo steps", gy_layout_undo_count() - u0);
#endif
    a = b; r = gy__c.ovl[o].r; x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;
    w5_move(x, y); w5_down(); w5_move(x + 3, y); w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(!memcmp(&a, &b, sizeof a), "a 3 px drag moved the float");
    w5_move(r.x + r.w - 1, r.y + r.h - 1); w5_down(); w5_move(r.x + r.w - 900, r.y + r.h - 900); w5_move(r.x + r.w - 2000, r.y + r.h - 2000); w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(b.w == (float)GY__S.tile_w && b.h == (float)GY__S.tile_h && b.x == a.x && b.y == a.y, "the corner to (-2000, -2000): %.0fx%.0f at %.0f,%.0f", b.w, b.h, b.x, b.y);
    gy_tile_float_set("Picker", a); w5_frames(2); r = gy__c.ovl[o].r; x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;
    w5_move(x, y); w5_down(); w5_move(x - 900, y); w5_move(x - 3000, y); w5_up();
    r = gy__c.ovl[o].r;
    CHECK(r.x + r.w == 3 * GY__S.row_h, "past the left edge: %d px inside, want %d", r.x + r.w, 3 * GY__S.row_h);
    gy_tile_float_set("Picker", a); w5_frames(2); r = gy__c.ovl[o].r; x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;
#ifdef GUICY_TILING_FULL
    u0 = gy_layout_undo_count();
#endif
    w5_move(x, y); w5_down(); w5_move(x + 60, y + 40); w5_move(x + 80, y + 40);
    w5_key(0, GY_KEY_ESC); w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(!memcmp(&a, &b, sizeof a), "Esc mid-drag: %.1f,%.1f, want %.1f,%.1f", b.x, b.y, a.x, a.y);
#ifdef GUICY_TILING_FULL
    CHECK(gy_layout_undo_count() == u0, "Esc left an undo step");
#endif
    /* the tab of a single-tab float is its title: a move, never T1's drag */
    x = r.x + GY__S.inset + 12; y = r.y + GY__TITLE_H / 2;
    t4_save(T4A, sizeof T4A);
    w5_move(x, y); w5_down(); okf &= gy__c.td.tile < 0;
    for (i = 1; i <= 4; i++) { w5_move(x + 25 * i, y + 12 * i + (i == 4 ? 2 : 0)); okf &= gy__c.td.tile < 0; }
    w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(okf && b.x == a.x + 100 && b.y == a.y + 50, "the tab dragged: td.tile stayed -1 %d, %.1f,%.1f", okf, b.x, b.y);
    gy_tile_float_set("Picker", a); w5_frames(2);
    t4_save(T4B, sizeof T4B);
    {   char *p = strstr(T4A, ";F"), *q = strstr(T4B, ";F");   /* the tree part */
        CHECK(p && q && p - T4A == q - T4B && !strncmp(T4A, T4B, (size_t)(p - T4A)), "the tree changed under the drag"); }
    gy_layout_lock(1); gy__c.lock_msg[0] = 0;
    w5_move(x, y); w5_down(); w5_move(x + 50, y + 25); w5_move(x + 100, y + 50); w5_up();
    gy_tile_float_rect("Picker", &b);
    CHECK(!memcmp(&a, &b, sizeof a) && strstr(gy__c.lock_msg, "Locked"), "a locked layout: the tab drag moved it (%s)", gy__c.lock_msg);
    gy_layout_lock(0);
    /* Shift+drag of the title: T1's drop drag, a lower into the left zone of Preview */
    P = t4_r("Preview");
    gy_tile_float_set("Picker", (gy_rect){ 900, 600, 400, 250 }); w5_frames(2); r = gy__c.ovl[o].r;
    x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;
    gy_input_key(GY_KEY_SHIFT, 1);
    w5_move(x, y); w5_down(); gy_tile_float_rect("Picker", &a);
    w5_move(x - 30, y + 10); w5_move(P.x + 30, P.y + P.h / 2); w5_move(P.x + 32, P.y + P.h / 2);
    gy_tile_float_rect("Picker", &b);
    ok2 = !memcmp(&a, &b, sizeof a) && gy__c.td.tile == t4_t("Picker") && gy__c.odrag < 0;
    w5_up(); gy_input_key(GY_KEY_SHIFT, 0); w5_frames(2);
    CHECK(ok2, "Shift+drag: a move, or no drop drag (td.tile %d, odrag %d)", gy__c.td.tile, gy__c.odrag);
    CHECK(gy_tile_place_get("Picker") == GY_PLACE_TREE && t4_o("Picker") < 0, "Shift+drag into Preview's left zone: place %d", gy_tile_place_get("Picker"));
    T4_CHECK("Shift+drag");
    /* a 3-tab float: its middle tab is T1's drag; into Preview's middle zone it stacks there */
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Extra", "gy2:v1:H0.500([Picker],[Preview]);F50,500,500,300[Log|Settings|Extra]")) return 0;
    o = t4_o("Log"); r = gy__c.ovl[o].r; P = t4_r("Preview");
    CHECK(o >= 0 && gy__c.tn[gy__c.ovl[o].root].ntabs == 3, "the 3-tab float did not load");
    gy_tile_float_rect("Log", &a);
    {   int ok3 = 1, tab2;
        x = t4_tab2_x(r); y = r.y + GY__TITLE_H / 2;
        w5_move(x, y); w5_down(); w5_move(x + 20, y + 30); w5_move(x + 40, y + 60);
        tab2 = gy__c.td.tile;
        for (i = 0; i < 3; i++) { w5_move(P.x + P.w / 2 - 300 + 100 * i, P.y + P.h / 2); gy_tile_float_rect("Log", &b); ok3 &= gy__c.odrag < 0 && !memcmp(&a, &b, sizeof a); }
        w5_move(P.x + P.w / 2, P.y + P.h / 2); w5_move(P.x + P.w / 2 + 1, P.y + P.h / 2); w5_up(); w5_frames(2);
        CHECK(tab2 == t4_t("Settings") && ok3, "the middle tab: td.tile %d (Settings %d), the float moved %d", tab2, t4_t("Settings"), !ok3);
        CHECK(gy_tile_place_get("Settings") == GY_PLACE_TREE && t4_leaf("Settings") == t4_leaf("Preview") && gy__c.tn[gy__c.ovl[o].root].ntabs == 2, "Settings did not stack into Preview");
        T4_CHECK("a float's tab into a stack");
        t4_save(T4A, sizeof T4A);
        r = gy__c.ovl[o].r; x = t4_tab2_x(r);
        w5_move(x, y); w5_down(); w5_move(x + 20, y + 30); w5_move(x + 40, y + 60); w5_move(r.x + 8, r.y + r.h - 8); w5_move(r.x + 9, r.y + r.h - 8); w5_up(); w5_frames(2);   /* over the float, outside its middle */
        t4_save(T4B, sizeof T4B);
        CHECK(!strcmp(T4A, T4B), "a tab released outside every zone changed the line");
    }
    /* (a 3-tab float holding a TABS-locked tab is not reachable: the loader and the lock fix leave a TABS tile
       alone in its float, t4_hostile_load and t4_locks check that) */
    /* the golden: a moved float */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_focus("Log"); t4_key(GY__TA_FLOAT);
    o = t4_o("Log"); r = gy__c.ovl[o].r; x = r.x + r.w - 60; y = r.y + GY__TITLE_H / 2;
    w5_move(x, y); w5_down(); w5_move(x - 100, y - 100); w5_move(x - 300, y - 200); w5_up(); w5_move(-100, -100);
    LOG("moves, 3 px, corner, edge, Esc, the single tab, layout lock, Shift+drag lower, a 3-tab float's tab stacked; ");
    return 1;
}

/* --- t4_float_keys: keyboard reach ------------------------------------------------------------------ */
static int t_t4_float_keys(void) {
    gy_rect a, b;
    gy__ir R;
    int o, s0;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_focus("Picker"); t4_key(GY__TA_FLOAT);
    o = t4_o("Picker");
    t4_focus("Preview");
    CHECK(gy__c.ofocus < 0, "the tree tile's focus left the float focused");
    t4_key(GY__TA_WINDOW_FOCUS); w5_frames(1);
    CHECK(gy__c.ofocus == o && gy__c.tfocus == gy__c.ovl[o].root && gy__c.ovl[o].z == gy__c.nband - 1, "window_focus: ofocus %d (want %d), z %d", gy__c.ofocus, o, gy__c.ovl[o].z);
    gy_tile_float_rect("Picker", &a);
    t4_key(GY__TA_SWAP_R); t4_key(GY__TA_SWAP_R); t4_key(GY__TA_SWAP_R);
    gy_tile_float_rect("Picker", &b);
    CHECK(b.x == a.x + 48 && b.y == a.y, "swap_right x3: %.1f from %.1f", b.x, a.x);
    t4_key(GY__TA_GROW);
    gy_tile_float_rect("Picker", &a);
    CHECK(a.w == b.w + 16 && a.h == b.h + 16, "grow: %.1fx%.1f from %.1fx%.1f", a.w, a.h, b.w, b.h);
    s0 = gy__c.tzoom;
    CHECK(t4_key(GY__TA_ZOOM) && gy__c.tzoom == s0, "zoom on a float: tzoom %d, not eaten", gy__c.tzoom);
    t4_key(GY__TA_CLOSE); w5_frames(1);
    CHECK(t4_leaf("Picker") < 0 && gy__c.tl[t4_t("Picker")].hidden && gy__c.ntile_ovl == 0, "close on a float");
    T4_CHECK("close on a float");
    /* the zoom covers only the tree */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Picker", GY_PLACE_FLOAT); gy_tile_place("Log", GY_PLACE_SCRATCH); w5_frames(2);
    t4_key(GY__TA_SCRATCH);
    t4_focus("Preview"); t4_key(GY__TA_ZOOM); w5_frames(2);
    R = gy__tile_area();
    {   gy__ir pr, fr, lr;
        int i;
        CHECK(gy__c.tzoom == t4_leaf("Preview") && T4.ret[1] && !T4.ret[3] && T4.ret[0] && T4.ret[2], "zoom: Picker %d Preview %d Log %d Settings %d", T4.ret[0], T4.ret[1], T4.ret[2], T4.ret[3]);
        CHECK(gy__tile_rect_px("Preview", &pr) && pr.x == R.x + GY__S.pad && gy__tile_rect_px("Picker", &fr) && gy__tile_rect_px("Log", &lr)
              && !memcmp(&fr, &gy__c.ovl[t4_o("Picker")].body, sizeof fr) && !memcmp(&lr, &gy__c.ovl[t4_o("Log")].body, sizeof lr), "the zoomed and overlay rects");
        for (i = 0; i < gy__c.ninst; i++) if (w5_layer_of(i) == gy__blk_layer(t4_o("Picker"))) break;
        CHECK(i < gy__c.ninst, "the float drew nothing while the tree is zoomed");
    }
    t4_focus("Preview"); t4_key(GY__TA_FLOAT);
    CHECK(gy__c.tzoom == -1, "a float lifted from the zoomed leaf left tzoom %d", gy__c.tzoom);
    T4_CHECK("zoom");
    LOG("window_focus, swap x3 +48, grow +16, zoom eaten, close; the zoom covers only the tree; ");
    return 1;
}

/* --- t4_tree_scans: overlay leaves never count as tree leaves ------------------------------------- */
static int t_t4_tree_scans(void) {
    int o, tr, tf, l;
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Extra;Ex2", "gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_focus("Picker"); t4_key(GY__TA_FLOAT);
    o = t4_o("Picker"); tf = gy__c.tfocus;
    gy_tile_open("Extra"); w5_frames(2);
    l = t4_leaf("Extra");
    CHECK(l >= 0 && gy__in_tree(l) && !gy__c.tn[gy__c.troot].leaf && gy__c.tn[gy__c.ovl[o].root].ntabs == 1 && gy__c.tn[gy__c.ovl[o].root].parent == -1
          && gy__c.ofocus == o && gy__c.tfocus == tf, "(1) a new tile went into the float or moved the focus");
    gy_tile_rule("Ex2", (gy_rule){ .tab_of = "Picker" }); gy_tile_open("Ex2"); w5_frames(2);
    CHECK(gy__in_tree(t4_leaf("Ex2")), "(1) a tab_of rule stacked into the float");
    T4_CHECK("(1)");
    tr = gy__c.troot; t4_save(T4A, sizeof T4A);
    t4_key(GY__TA_CLOSE);
    t4_save(T4B, sizeof T4B);
    {   char *p = strstr(T4A, ";F");
        CHECK(p && !strncmp(T4A, T4B, (size_t)(p - T4A)) && gy__c.troot == tr && gy__c.ntile_ovl == 0 && gy__c.tfocus == gy__c.tfocus_tree, "(2) close on a single-tab float"); }
    T4_CHECK("(2)");
    gy_tile_place("Log", GY_PLACE_SCRATCH); w5_frames(1); gy_tile_close("Log"); w5_frames(2);
    CHECK(gy__c.ntile_ovl == 0 && t4_leaf("Log") < 0, "(2) gy_tile_close of a scratchpad tile");
    T4_CHECK("(2b)");
    /* (3) a float's stale r never counts in a grow */
    if (!t4_open_ex(1540, 950, "A;B;C", "gy2:v1:H0.500([A],[B])")) return 0;
    gy_tile_open("C"); w5_frames(2); gy_tile_place("C", GY_PLACE_FLOAT); w5_frames(2);
    gy_tile_float_set("C", (gy_rect){ 5000, 5000, 400, 300 }); w5_frames(2);
    gy__c.tn[gy__c.ovl[t4_o("C")].root].r = (gy__ir){ 0, 0, 1, 1 };
    CHECK(gy__tiles_short() == 0, "(3) the float's 1 x 1 rect counts as short");
    t4_save(T4A, sizeof T4A); t4_focus("A"); t4_key(GY__TA_GROW); t4_save(T4B, sizeof T4B);
    CHECK(strcmp(T4A, T4B), "(3) grow refused next to a float");
    /* (4) focus_right from a tree leaf whose right neighbour lies under a float */
    if (!t4_open_ex(1540, 950, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])")) return 0;
    gy_tile_place("D", GY_PLACE_FLOAT); w5_frames(1);
    gy_tile_float_set("D", (gy_rect){ 500, 100, 700, 700 }); w5_frames(2);
    t4_focus("A"); t4_key(GY__TA_FOCUS_R);
    CHECK(gy__c.tfocus == t4_leaf("B"), "(4) focus_right did not reach B");
    t4_focus("D"); t4_key(GY__TA_FOCUS_L);
    CHECK(gy__c.ofocus < 0 && gy__in_tree(gy__c.tfocus), "(4) focus_left from the float did not act from the tree");
    T4_CHECK("(4)");
    /* (5) lower step (d) while the float has the focus */
    if (!t4_open_ex(1540, 950, "A;B;C", "gy2:v1:H0.500([A],[B])")) return 0;
    gy_tile_open("C"); w5_frames(2); t4_focus("C"); t4_key(GY__TA_FLOAT);
    gy__c.ovl[t4_o("C")].back_n = 0; gy__c.ovl[t4_o("C")].back_tab = -1;   /* the back place gone */
    t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("C") == GY_PLACE_TREE && gy__c.ntile_ovl == 0, "(5) the lower by step (d)");
    T4_CHECK("(5)");
    /* (6) the empty tree: every tile in the scratchpad */
    if (!t4_open_ex(1540, 950, "A;B", "gy2:v1:H0.500([A],[B])")) return 0;
    gy_tile_place("A", GY_PLACE_SCRATCH); gy_tile_place("B", GY_PLACE_SCRATCH); w5_frames(2);
    CHECK(gy__c.troot < 0 && gy__c.ntile_ovl == 2, "(6) the tree is not empty");
    t4_key(GY__TA_SCRATCH); w5_frames(1);
    CHECK(T4.ret[0] && gy__c.ninst > 0, "(6) scratch showed nothing");
    t4_key(GY__TA_AUTOHIDE_SHOW); t4_key(GY__TA_FLOAT);
    T4_CHECK("(6)");
    LOG("(1) inserts and tab_of beside a focused float; (2) closes; (3) stale r; (4) neighbours; (5) step (d); (6) empty tree; ");
    return 1;
}

/* --- t4_float_z: z order with windows and floats ------------------------------------------------- */
static int t_t4_float_z(void) {
    gy__ir r0, r1, w;
    int o0, o1, i, cx, cy, b0, b1, pop = 0;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_place("Settings", GY_PLACE_FLOAT);
    gy_tile_float_set("Log", (gy_rect){ 200, 150, 400, 300 }); gy_tile_float_set("Settings", (gy_rect){ 300, 200, 400, 300 });
    X5.w[0].on = 1; X5.w[0].r = (gy_rect){ 600, 300, 320, 240 };
    w5_frames(3);
    o0 = t4_o("Log"); o1 = t4_o("Settings");
    r0 = gy__c.ovl[o0].r; r1 = gy__c.ovl[o1].r; w = w5_R("Find");
    CHECK(gy__c.ovl[o0].z < gy__c.ovl[o1].z && gy__c.ovl[o1].z < gy__c.ovl[w5_o("Find")].z, "the ranks: Log %d, Settings %d, Find %d", gy__c.ovl[o0].z, gy__c.ovl[o1].z, gy__c.ovl[w5_o("Find")].z);
    {   int lo1 = 1 << 30, hi0 = -1;           /* every instance of the upper float on a layer above the lower one's */
        for (i = 0; i < gy__c.ninst; i++) { int L = w5_layer_of(i); if (L == gy__blk_layer(o1) && i < lo1) lo1 = i; if (L == gy__blk_layer(o0)) hi0 = i; }
        CHECK(gy__blk_layer(o1) > gy__blk_layer(o0) && gy__blk_layer(w5_o("Find")) > gy__blk_layer(o1) && hi0 >= 0 && lo1 < (1 << 30), "the layers"); }
    /* a click where both floats overlap counts on the upper one only */
    cx = T4.br[3].x + 10; cy = T4.br[3].y + T4.br[3].h / 2;
    CHECK(cx >= r0.x && cx < r0.x + r0.w && cy >= r0.y && cy < r0.y + r0.h && !(cx >= w.x && cy >= w.y), "the overlap point is wrong");
    b0 = T4.btn[2]; b1 = T4.btn[3];
    w5_click(cx, cy);
    CHECK(T4.btn[3] == b1 + 1 && T4.btn[2] == b0, "Settings' button: %d, Log's %d", T4.btn[3] - b1, T4.btn[2] - b0);
    /* a click on the lower float raises it and counts in the same frame */
    b0 = T4.btn[2];
    w5_click(T4.br[2].x + 5, T4.br[2].y + T4.br[2].h / 2);
    w5_frames(1);
    CHECK(T4.btn[2] == b0 + 1 && gy__c.ovl[o0].z > gy__c.ovl[o1].z, "a click on the lower float: count %d, z %d / %d", T4.btn[2] - b0, gy__c.ovl[o0].z, gy__c.ovl[o1].z);
    /* a combo in the lower float draws on the popup layer and picks */
    gy_tile_float_set("Settings", (gy_rect){ 700, 560, 400, 300 }); T4.combo_in = 4; w5_frames(3);
    w5_click(T4.cr.x + 10, T4.cr.y + T4.cr.h / 2);
    for (i = 0; i < gy__c.ninst; i++) pop |= w5_layer_of(i) == GY__LAY_POP;
    CHECK(pop && gy__c.popup_id, "the combo list is not on GY__LAY_POP");
    t4_pick2();
    CHECK(T4.combo_sel == 1, "the combo did not pick (%d)", T4.combo_sel);
    T4_CHECK("float z");
    (void)r1;
    LOG("ranks Log < Settings < Find; the overlap click counts on the top float; a click on the lower raises and counts; the combo on the popup layer; ");
    return 1;
}

/* --- t4_cover_hit: layer-0 code is blocked by floats ------------------------------------------------ */
static int t_t4_cover_hit(void) {
    gy__ir P, L, R;
    int o, i, inl = 0, tgt = 0;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    P = t4_r("Preview");
    gy_tile_place("Picker", GY_PLACE_FLOAT); w5_frames(1);
    gy_tile_float_set("Picker", (gy_rect){ (float)(P.x + 100), (float)P.y, (float)(P.w - 200), 300 }); w5_frames(3);
    o = t4_o("Picker"); R = gy__c.ovl[o].r;
    w5_move(R.x + R.w - 30, R.y + R.h - 30); w5_down();
    CHECK(gy__c.ofocus == o && gy__c.tfocus == gy__c.ovl[o].root && gy__ovl_check() == 0, "a press on the float: ofocus %d tfocus %d", gy__c.ofocus, gy__c.tfocus);
    w5_up();
    t4_save(T4A, sizeof T4A);
    L = t4_r("Log");                           /* a tree tab over the float: no zone of Preview under it */
    w5_move(L.x + 20, L.y + 10); w5_down(); w5_move(L.x + 60, L.y + 30); w5_move(R.x + 10, R.y + R.h - 10); w5_move(R.x + 12, R.y + R.h - 10);
    tgt = gy__c.td.target;
    w5_up(); w5_frames(2); t4_save(T4B, sizeof T4B);
    CHECK(tgt != t4_leaf("Preview") && !strcmp(T4A, T4B) && gy__c.td.tile < 0, "over the float: target %d (Preview %d), line changed %d", tgt, t4_leaf("Preview"), strcmp(T4A, T4B) != 0);
    /* hook 1: a tab of a 2-tab float Ctrl-dragged on to Preview swaps nothing, silently */
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings", "gy2:v1:H0.500([Picker],[Preview]);F50,500,500,300[Log|Settings]")) return 0;
    P = t4_r("Preview"); o = t4_o("Log"); R = gy__c.ovl[o].r;
    t4_save(T4A, sizeof T4A); gy__c.lock_msg[0] = 0;
    {   int x = R.x + GY__S.inset + 12, y = R.y + GY__TITLE_H / 2, v;
        gy_input_key(GY_KEY_CTRL, 1);
        w5_move(x, y); w5_down(); w5_move(x + 20, y + 20); w5_move(P.x + 40, P.y + 200); w5_move(P.x + 42, P.y + 200);
        v = gy__c.td.verdict;
        w5_up(); gy_input_key(GY_KEY_CTRL, 0); w5_frames(2);
        t4_save(T4B, sizeof T4B);
        CHECK(v == GY__DV_NOROOM && !strcmp(T4A, T4B) && !gy__c.lock_msg[0], "hook 1: verdict %d, line changed %d, note %s", v, strcmp(T4A, T4B) != 0, gy__c.lock_msg);
        L = t4_r("Picker");                    /* the same from a tree tab swaps */
        x = L.x + GY__S.inset + 12; y = L.y + GY__TITLE_H / 2;
        gy_input_key(GY_KEY_CTRL, 1);
        w5_move(x, y); w5_down(); w5_move(x + 20, y + 20); w5_move(P.x + 40, P.y + 200); w5_move(P.x + 42, P.y + 200);
        w5_up(); gy_input_key(GY_KEY_CTRL, 0); w5_frames(2);
        t4_save(T4B, sizeof T4B);
        CHECK(strcmp(T4A, T4B), "a tree tab's Ctrl drag did not swap");
    }
    /* the Tab walk: a tree widget wholly under the float is not in kf[], one partly under is */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Picker", GY_PLACE_FLOAT); w5_frames(1);
    L = T4.br[1];
    gy_tile_float_set("Picker", (gy_rect){ (float)(L.x + L.w / 2), (float)(L.y - 40), 600, 300 }); w5_frames(3);
    for (i = 0; i < gy__c.nkf; i++) inl |= gy__c.kf[i] == T4.bid[1];
    CHECK(inl, "the partly covered Preview button left the Tab walk");
    gy_tile_float_set("Picker", (gy_rect){ (float)(L.x - 20), (float)(L.y - 40), (float)(L.w + 60), 300 }); w5_frames(3);
    inl = 0; for (i = 0; i < gy__c.nkf; i++) inl |= gy__c.kf[i] == T4.bid[1];
    CHECK(!inl, "the wholly covered Preview button is in the Tab walk");
    /* only a hidden scratchpad tile: no slow hit test, no cover loop */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Log", GY_PLACE_SCRATCH); w5_frames(3);
    CHECK(gy__c.novl == 1 && gy__c.nblk_ovl_prev == 0, "novl %d, nblk_ovl_prev %d", gy__c.novl, gy__c.nblk_ovl_prev);
    gy__c.t_hit_slow = gy__c.t_cover = 0;
    w5_move(300, 300); w5_move(310, 305);
    CHECK(gy__c.t_hit_slow == 0 && gy__c.t_cover == 0, "a hidden scratchpad tile: %d slow hit tests, %d cover loops", gy__c.t_hit_slow, gy__c.t_cover);
    LOG("a press on the float focuses it (check 21); no zone of Preview under the float; hook 1 refuses a swap from a float; the cover rule; a hidden tile costs no slow hit test; ");
    return 1;
}

/* --- t4_float_trap: typing still arrives ------------------------------------------------------------ */
static int t_t4_float_trap(void) {
    if (!t_v1_popup_trap()) return 0;          /* the original, untouched */
    gy_shutdown();
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_place("Settings", GY_PLACE_SCRATCH);
    T4.edit_in = 3; T4.combo_in = 3; w5_frames(2);
    t4_key(GY__TA_SCRATCH);
    gy_tile_focus("Log"); w5_frames(2);
    w5_click(T4.er.x + T4.er.w - 30, T4.er.y + T4.er.h / 2);
    w5_type("ok");
    CHECK(!strcmp(T4.edit, "ok"), "the edit in the float has \"%s\" (er %d,%d %dx%d, Log at %d,%d %dx%d z %d, Settings z %d, ofocus %d focus %x)", T4.edit, T4.er.x, T4.er.y, T4.er.w, T4.er.h,
          gy__c.ovl[t4_o("Log")].r.x, gy__c.ovl[t4_o("Log")].r.y, gy__c.ovl[t4_o("Log")].r.w, gy__c.ovl[t4_o("Log")].r.h, gy__c.ovl[t4_o("Log")].z, gy__c.ovl[t4_o("Settings")].z, gy__c.ofocus, gy__c.focus);
    w5_key(0, GY_KEY_ESC); w5_frames(1);
    w5_click(T4.cr.x + 10, T4.cr.y + T4.cr.h / 2);
    CHECK(gy__c.popup_id != 0, "the combo in the float did not open");
    t4_pick2();
    CHECK(T4.combo_sel == 1 && gy__c.popup_id == 0, "the combo in the float did not pick (%d)", T4.combo_sel);
    w5_click(5, 5); w5_frames(1);
    w5_key(0, 'D');
    CHECK(T4.key_d >= 1, "the app key D did not arrive");
    T4_CHECK("trap");
    LOG("v1_popup_trap passes; the edit in the float takes ok, its combo opens and picks, D arrives; ");
    return 1;
}

/* --- t4_scratch: the scratchpad ------------------------------------------------------------------------ */
static int t4_nleaves(void) { int n, k = 0; for (n = 0; n < GY__TNODES; n++) k += gy__c.tn[n].used && gy__c.tn[n].leaf && gy__in_tree(n); return k; }
static int t_t4_scratch(void) {
    gy_rect r;
    float sc;
    int o, i;
    if (!t4_open("gy2:v1:H0.333,0.333([Picker],V0.400([Preview],[Log]),[Settings])")) return 0;
    CHECK(gy_tile_place("Log", GY_PLACE_SCRATCH), "place SCRATCH: %s", gy_last_error());
    w5_frames(2);
    CHECK(!T4.ret[2] && t4_nleaves() == 3 && gy_tile_place_get("Log") == GY_PLACE_SCRATCH, "Log is drawn or in the tree");
    t4_key(GY__TA_SCRATCH);
    o = t4_o("Log"); sc = gy__c.scale;
    gy_tile_float_rect("Log", &r);
    {   gy__ir A = gy__tile_area();
        float w = (float)(A.w / 2) / sc, h = (float)(A.h / 2) / sc;
        CHECK(T4.ret[2] && gy__c.ofocus == o && gy__c.tfocus == gy__c.ovl[o].root && gy__c.ovl[o].z == gy__c.nband - 1
              && r.w == w && r.h == h && r.x == ((float)gy__c.w / sc - w) / 2 && r.y == ((float)gy__c.h / sc - h) / 2,
              "scratch: shown %d, focus %d, rect %.1f,%.1f %.1fx%.1f", T4.ret[2], gy__c.ofocus == o, r.x, r.y, r.w, r.h); }
    t4_key(GY__TA_SCRATCH);
    CHECK(!T4.ret[2] && !gy__c.ovl[o].shown && gy__c.ofocus < 0 && gy__in_tree(gy__c.tfocus), "scratch again did not hide it");
    T4_CHECK("hide");
    gy_tile_place("Settings", GY_PLACE_SCRATCH); w5_frames(1);
    t4_key(GY__TA_SCRATCH); CHECK(T4.ret[2] && !T4.ret[3], "1st press: Log %d Settings %d", T4.ret[2], T4.ret[3]);
    t4_key(GY__TA_SCRATCH); CHECK(!T4.ret[2] && !T4.ret[3], "2nd press");
    t4_key(GY__TA_SCRATCH); CHECK(!T4.ret[2] && T4.ret[3], "3rd press: Log %d Settings %d", T4.ret[2], T4.ret[3]);
    t4_key(GY__TA_SCRATCH); CHECK(!T4.ret[2] && !T4.ret[3], "4th press");
    t4_key(GY__TA_SCRATCH);                    /* a shown one that lost the focus is focused, not hidden */
    t4_focus("Picker");
    t4_key(GY__TA_SCRATCH);
    CHECK(T4.ret[2] && gy__c.ofocus == t4_o("Log"), "a shown scratchpad tile without the focus was hidden");
    gy_layout_lock(1);
    t4_key(GY__TA_SCRATCH); CHECK(!T4.ret[2], "scratch under the layout lock");
    t4_key(GY__TA_SCRATCH); CHECK(T4.ret[2] || T4.ret[3], "scratch under the layout lock (show the next)");
    t4_focus("Picker"); gy__c.lock_msg[0] = 0;
    t4_key(GY__TA_SCRATCH_SEND);
    CHECK(gy_tile_place_get("Picker") == GY_PLACE_TREE && strstr(gy__c.lock_msg, "Locked"), "scratch_send under the layout lock");
    gy_layout_lock(0);
    T4_CHECK("locked");
    /* the empty tree */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    for (i = 0; i < 4; i++) gy_tile_place(T4.names[i], GY_PLACE_SCRATCH);
    w5_frames(2);
    CHECK(gy__c.troot < 0 && gy__c.ntile_ovl == 4, "every tile sent: troot %d, %d slots", gy__c.troot, gy__c.ntile_ovl);
    for (i = 0; i < 4; i++) { t4_key(GY__TA_SCRATCH); CHECK(T4.ret[i] && gy__c.ninst > 0, "the empty tree: press %d did not show %s", i, T4.names[i]); t4_key(GY__TA_SCRATCH); }
    t4_key(GY__TA_SCRATCH);
    o = gy__c.ofocus;
    t4_key(GY__TA_CLOSE);
    CHECK(o >= 0 && gy__c.ntile_ovl == 3 && gy__c.troot < 0, "close on a shown scratchpad tile in an empty tree");
    T4_CHECK("empty tree");
    /* gy_tile_focus on a hidden one shows and focuses it; on a folded auto-hide tile, its panel */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Log", GY_PLACE_SCRATCH); gy_tile_place("Settings", GY_PLACE_AUTOHIDE); w5_frames(2);
    gy_tile_focus("Log");
    CHECK(gy__c.ofocus == t4_o("Log") && gy__c.tfocus == gy__c.ovl[t4_o("Log")].root && gy__ovl_check() == 0, "gy_tile_focus on a hidden scratchpad tile");
    w5_frames(2);
    CHECK(T4.ret[2], "gy_tile_focus did not show it");
    gy_tile_focus("Settings"); w5_frames(2);
    CHECK(gy__c.ah_shown == t4_o("Settings") && T4.ret[3] && gy__ovl_check() == 0, "gy_tile_focus on a folded tile");
    T4_CHECK("focus");
    LOG("sent, shown centred and focused, hidden; two in turn; focused not hidden; works locked, send refused; the empty tree; gy_tile_focus; ");
    return 1;
}

/* --- t4_autohide: strips and panels ------------------------------------------------------------------ */
static int t4_ahe_click(const char *name) { int o = t4_o(name); gy__ir e = o >= 0 ? gy__c.ovl[o].er : (gy__ir){ 0, 0, 0, 0 }; if (!e.w) return 0; w5_click(e.x + e.w / 2, e.y + e.h / 2); w5_move(-100, -100); return 1; }
static int t_t4_autohide(void) {
    gy__ir A0, A1, pr, e;
    int o, i, t, ok;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_save(T4A, sizeof T4A);
    A0 = gy__tile_area();
    t4_focus("Picker"); t4_key(GY__TA_AUTOHIDE);
    A1 = gy__tile_area();
    o = t4_o("Picker");
    CHECK(o >= 0 && gy__c.ah_sides == 1 << GY_SIDE_LEFT && gy__c.ovl[o].side == GY_SIDE_LEFT && A1.x == A0.x + GY__S.title && A1.w == A0.w - GY__S.title,
          "folded: sides %x, area x %d (was %d)", gy__c.ah_sides, A1.x, A0.x);
    T4_CHECK("fold");
    CHECK(t4_ahe_click("Picker"), "no entry for Picker");
    pr = gy__c.ovl[o].r;
    CHECK(gy__c.ah_shown == o && T4.ret[0] && pr.x == A1.x && pr.y == A1.y && pr.h == A1.h && pr.w == gy__maxi(GY__S.tile_w, gy__mini(gy__rnd(gy__c.ovl[o].w * gy__c.scale), A1.w - GY__S.tile_w)),
          "the panel: shown %d, %d,%d %dx%d", gy__c.ah_shown == o, pr.x, pr.y, pr.w, pr.h);
    w5_click(t4_r("Preview").x + t4_r("Preview").w - 40, t4_r("Preview").y + 200); w5_frames(1);
    CHECK(gy__c.ah_shown < 0 && !T4.ret[0], "a press on Preview did not fold the panel");
    t4_ahe_click("Picker");
    e = gy__c.ovl[o].er;
    CHECK(gy__c.ah_shown == o, "shown again");
    t4_ahe_click("Picker");
    CHECK(gy__c.ah_shown < 0 && !memcmp(&e, &gy__c.ovl[o].er, sizeof e), "a press on its own entry did not fold it once");
    {   uint32_t id = gy__id3(GY__K_AHE, t4_t("Picker"), 0);   /* Tab reaches the entry, Enter shows, Esc folds */
        gy__c.kfocus = 0;
        for (i = 0; i < 40 && gy__c.kfocus != id; i++) w5_key(0, GY_KEY_TAB);
        CHECK(gy__c.kfocus == id, "Tab never reached the strip entry");
        w5_key(0, GY_KEY_ENTER); w5_frames(1);
        CHECK(gy__c.ah_shown == o, "Enter on the entry did not show the panel (kfocus %x id %x kvis %d shown %d)", gy__c.kfocus, id, gy__c.kvis, gy__c.ah_shown);
        w5_key(0, GY_KEY_ESC); w5_frames(1);
        CHECK(gy__c.ah_shown < 0, "Esc did not fold the panel");
    }
    t4_focus("Log"); t4_key(GY__TA_AUTOHIDE);
    t4_ahe_click("Picker");
    t4_ahe_click("Log");
    CHECK(gy__c.ah_shown == t4_o("Log") && !gy__c.ovl[o].shown, "showing Log did not fold Picker");
    t4_ahe_click("Log");
    t4_key(GY__TA_AUTOHIDE_SHOW); CHECK(gy__c.ah_shown == o, "autohide_show 1");
    t4_key(GY__TA_AUTOHIDE_SHOW); CHECK(gy__c.ah_shown == t4_o("Log"), "autohide_show 2");
    t4_key(GY__TA_AUTOHIDE_SHOW); CHECK(gy__c.ah_shown < 0, "autohide_show 3: none");
    t4_ahe_click("Log"); t4_key(GY__TA_AUTOHIDE);
    t4_ahe_click("Picker"); t4_key(GY__TA_AUTOHIDE);
    t4_save(T4B, sizeof T4B);
    CHECK(gy__c.ntile_ovl == 0 && !strcmp(T4A, T4B), "pinned back: %s, before %s", T4B, T4A);
    T4_CHECK("pin back");
    /* a rule: right edge, every frame */
    if (!t4_open_ex(1540, 950, "Picker;Preview", "gy2:v1:H0.500([Picker],[Preview])")) return 0;
    ok = 1;
    for (i = 0; i < 3; i++) {
        gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_RIGHT, .place = GY_PLACE_AUTOHIDE });
        if (!i) t4_names("Picker;Preview;Side");   /* its first open: by the rule */
        w5_frames(1);
        t = t4_t("Side");
        ok &= gy__c.tl[t].side == GY_SIDE_NONE && gy__c.tl[t].ah_side == GY_SIDE_RIGHT;
    }
    o = t4_o("Side");
    CHECK(ok && o >= 0 && gy__c.ovl[o].kind == GY__O_AUTO && gy__c.ovl[o].side == GY_SIDE_RIGHT && !gy__side_leaf(gy__c.ovl[o].root), "the AUTOHIDE rule: side %d ah %d", gy__c.tl[t].side, gy__c.tl[t].ah_side);
    t4_ahe_click("Side"); t4_key(GY__TA_AUTOHIDE);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_RIGHT, .place = GY_PLACE_AUTOHIDE }); w5_frames(1);
    CHECK(gy_tile_place_get("Side") == GY_PLACE_TREE && t4_nleaves() == 3 && !gy__side_leaf(t4_leaf("Side")), "pinned back it is a side panel");
    T4_CHECK("rule");
    /* P1's docks: a locked left root dock and a strip on the left */
    {   gy__ir d0, d1, s;
        if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
        T4.dock = 1; T4.dsize = 200; w5_frames(3);
        d0 = T4.dock_r;
        t4_focus("Picker"); t4_key(GY__TA_AUTOHIDE); w5_frames(2);
        d1 = T4.dock_r; s = gy__c.ovl[t4_o("Picker")].er;
        CHECK(!memcmp(&d0, &d1, sizeof d0) && s.x >= gy__c.dock_area.x && gy__tile_base().x == gy__c.dock_area.x
              && gy__tile_area().x == gy__c.dock_area.x + GY__S.title, "the strip and the dock: dock %d,%d (was %d), entry x %d, dock area x %d", d1.x, d1.w, d0.w, s.x, gy__c.dock_area.x);
        T4_CHECK("dock");
    }
    LOG("left fold, the area +title, the panel by click, a press outside, its own entry, Tab/Enter/Esc, one panel at a time, autohide_show, pinned back byte-equal; a right rule every frame; inside P1's dock; ");
    return 1;
}
/* the strip goldens: left and bottom, at 100 % and 150 % */
static int t4_ah_pic(float scale, int bottom) {
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    if (scale != 1) { gy_scale_set(scale); w5_frames(3); }
    if (bottom) { t4_focus("Settings"); gy__c.tl[t4_t("Settings")].ah_side = GY_SIDE_BOTTOM; t4_key(GY__TA_AUTOHIDE); t4_focus("Log"); gy__c.tl[t4_t("Log")].ah_side = GY_SIDE_BOTTOM; t4_key(GY__TA_AUTOHIDE); }
    else { t4_focus("Picker"); t4_key(GY__TA_AUTOHIDE); t4_focus("Log"); gy__c.tl[t4_t("Log")].ah_side = GY_SIDE_LEFT; t4_key(GY__TA_AUTOHIDE); }
    t4_ahe_click(bottom ? "Settings" : "Picker");
    w5_frames(2);
    T4_CHECK("strip picture");
    return 1;
}
static int t_t4_autohide_left(void) { return t4_ah_pic(1, 0); }
static int t_t4_autohide_bottom(void) { return t4_ah_pic(1, 1); }
static int t_t4_autohide_left_150(void) { return t4_ah_pic(1.5f, 0); }
static int t_t4_autohide_bottom_150(void) { return t4_ah_pic(1.5f, 1); }

/* --- t4_fit_edge: strips in the fit ----------------------------------------------------------------- */
static int t4_fit_scene(int w, int h, float dock, int fold, float *f, int *lw) {
    if (!t4_open_ex(w, h, "Fix;A;B", NULL)) return 0;
    gy_tile_rule("Fix", (gy_rule){ .side = GY_SIDE_LEFT, .w = 300, .lock = GY_LOCK_SIZE });
    T4.dock = dock > 0; T4.dsize = dock; gy_tiles_reset(); w5_frames(4);
    if (fold == 1) { t4_focus("B"); t4_key(GY__TA_AUTOHIDE); }
    if (fold == 2) gy_tile_close("B");
    w5_frames(6);
    *f = gy__c.fitz > 0 ? gy__c.fitz : 1; *lw = gy__c.lmin_w;
    return 1;
}
static int t_t4_fit_edge(void) {
    float f0, f1, f2;
    int l0, l1, l2, w;
    for (w = 1400; w >= 500; w -= 300) {
        if (!t4_fit_scene(w, 600, 200, 1, &f1, &l1)) return 0;   /* B folded to a left strip, a locked 200 DIP dock */
        T4_CHECK("strip");
        if (!t4_fit_scene(w, 600, 200 + (float)GY__S.title, 2, &f2, &l2)) return 0;   /* B closed, the dock title wider */
        if (!t4_fit_scene(w, 600, 200, 2, &f0, &l0)) return 0;   /* B closed, no strip */
        CHECK(f1 == f2 && (f1 < 1 ? gy__absf((float)(l1 - l2)) <= 0.01f * (float)l2 : l1 == l2), "%d px: the strip gives fitz %.2f lmin_w %d, a dock title wider %.2f %d", w, f1, l1, f2, l2);
        CHECK(f0 < 1 || l1 == l0 + (int)((float)GY__S.title / f1 + 0.5f), "%d px: the strip adds %d to lmin_w, want %d", w, l1 - l0, GY__S.title);
    }
    LOG("at 1400, 1100, 800 and 500 px a left strip counts in the fit exactly as a dock %d px wider (fitz, lmin_w); ", GY__S.title);
    return 1;
}

/* --- t4_turned_text: turned glyphs are exact -------------------------------------------------------- */
static int t_t4_turned_text(void) {
    static const uint32_t cps[3] = { 'A', 'g', 0x4E2D };   /* and the missing mark below */
    int i, bad = 0, x, y;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    for (i = 0; i < 4; i++) {
        uint32_t cp = i < 3 ? cps[i] : 0x10FFFD;
        gy__glyph *g = gy__glyph_get(0, cp), *q, keep = *g;
        q = gy__glyph_turned(0, cp);
        CHECK(!memcmp(&keep, g, sizeof keep), "the upright entry of U+%x moved", cp);
        if (!g->ok || !g->w) continue;
        CHECK(q->ok && q->w == g->h && q->h == g->w && q->key == ((uint32_t)1 << 21 | cp | 0x80000000u), "U+%x: the turned entry", cp);
        for (y = 0; y < q->h; y++) for (x = 0; x < q->w; x++)
            bad += gy__c.pages[q->page][(q->v + y) * GY__ATLAS + q->u + x] != gy__c.pages[g->page][(g->v + g->h - 1 - x) * GY__ATLAS + g->u + y];
    }
    CHECK(!bad, "%d turned bytes are not the upright ones transposed", bad);
    {   /* a colliding key: the upright entry is unchanged after the turned one is made in the same run */
        gy__glyph *g = gy__glyph_get(0, 'Q'), keep = *g;
        (void)gy__glyph_turned(0, 'Q');
        CHECK(!memcmp(&keep, g, sizeof keep), "Q's upright entry changed");
    }
    {   /* a turned label's instances sit at the 2.7 formula's rects */
        int n0, k, L = gy__c.fonts[0].height, asc = gy__c.fonts[0].ascent, X = 0, okr = 1;
        const char *s = "Ag";
        gy_begin(); gy__c.font = 0;
        n0 = gy__c.ninst;
        gy__text_turned(100, 200, s, NULL, GY__T.text);
        for (k = 0; k < 2; k++) {
            gy__glyph *g = gy__glyph_get(0, (uint32_t)s[k]);
            gy__inst *in = &gy__c.inst[n0 + k];
            int X0 = X + g->ox, Y0 = asc - g->oy;
            okr &= in->x0 == 100 + L - Y0 - g->h && in->x1 == 100 + L - Y0 && in->y0 == 200 + X0 && in->y1 == 200 + X0 + g->w;
            X += g->adv;
        }
        gy_end();
        CHECK(okr, "a turned label's rects are not the formula's");
    }
    /* the golden: a left strip with three entries */
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Stack", "gy2:v1:H0.333,0.333([Picker],V0.400([Preview],[Log|Settings]),[Stack])")) return 0;
    for (i = 0; i < 3; i++) { const char *nm = i == 0 ? "Picker" : i == 1 ? "Log" : "Stack"; gy__c.tl[t4_t(nm)].ah_side = GY_SIDE_LEFT; gy_tile_place(nm, GY_PLACE_AUTOHIDE); }
    w5_frames(3);
    T4_CHECK("three entries");
    LOG("A, g, a CJK glyph turned byte for byte; the upright entries unchanged; the formula's rects; ");
    return 1;
}

/* --- t4_locks: the gate on every lift and move --------------------------------------------------------- */
static void t4_settings_tabs(void) { gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_TABS }); }
static int t4_refused(int a, const char *nm) {   /* the key on the focused tile changed nothing and named it */
    t4_save(T4A, sizeof T4A); gy__c.lock_msg[0] = 0;
    t4_key(a);
    t4_save(T4B, sizeof T4B);
    return !strcmp(T4A, T4B) && strstr(gy__c.lock_msg, nm) != NULL;
}
static int t_t4_locks(void) {
    static const int fl[3] = { GY_LOCK_FLOAT, GY_LOCK_MOVE, GY_LOCK_SIZE };
    int i, k, o;
    for (i = 0; i < 3; i++) {
        if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
        gy_tile_rule("Preview", (gy_rule){ .lock = fl[i] }); w5_frames(2);
        t4_focus("Preview");
        CHECK(t4_refused(GY__TA_FLOAT, "Locked: Preview") && t4_refused(GY__TA_SCRATCH_SEND, "Locked: Preview") && t4_refused(GY__TA_AUTOHIDE, "Locked: Preview"),
              "lock %d: a key lifted Preview (%s)", fl[i], gy__c.lock_msg);
        CHECK(!gy_tile_place("Preview", GY_PLACE_FLOAT) && strstr(gy_last_error(), "locked into the layout"), "lock %d: gy_tile_place lifted it", fl[i]);
        T4_CHECK("locks");
    }
#ifdef GUICY_TILING_FULL
    /* a stack holding a TABS tile: no tab leaves it (a user lock: a code TABS tile is always alone) */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Settings|Log]*1))")) return 0;
    gy_allow_user_lock(1);
    CHECK(gy_tile_user_lock("Settings", 1), "the user lock on Settings");
    w5_frames(2); t4_focus("Log");
    CHECK(t4_refused(GY__TA_FLOAT, "Locked: Log") && t4_refused(GY__TA_SCRATCH_SEND, "Locked: Log") && t4_refused(GY__TA_AUTOHIDE, "Locked: Log"), "a tab left a TABS stack (%s)", gy__c.lock_msg);
    CHECK(!gy_tile_place("Log", GY_PLACE_FLOAT) && strstr(gy_last_error(), "Log's stack is locked"), "gy_tile_place: %s", gy_last_error());
    gy_allow_user_lock(0);
#endif
    /* a TABS tile alone in its leaf floats and comes back */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_settings_tabs(); w5_frames(2);
    t4_save(T4A, sizeof T4A);
    t4_focus("Settings"); t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("Settings") == GY_PLACE_FLOAT, "a TABS tile alone did not float");
    t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("Settings") == GY_PLACE_TREE && gy__c.tn[t4_leaf("Settings")].ntabs == 1, "it did not come back alone");
    T4_CHECK("TABS alone");
    /* gy_tile_rule every frame: H(Settings, Log), Settings TABS */
    if (!t4_open_ex(1540, 950, "Settings;Log", "gy2:v1:H0.500([Settings],[Log])")) return 0;
    T4.each = t4_settings_tabs; w5_frames(2);
    t4_save(T4A, sizeof T4A);
    t4_focus("Settings"); t4_key(GY__TA_FLOAT); w5_frames(3); t4_key(GY__TA_FLOAT);
    t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B), "the rule every frame: %s, before %s", T4B, T4A);
    t4_key(GY__TA_FLOAT); t4_save(T4C, sizeof T4C);
    CHECK(gy_tiles_load(T4C) && gy__ovl_check() == 0 && gy__c.ofocus < 0 && gy__c.tfocus == t4_leaf("Log") && gy__c.tfocus_tree == t4_leaf("Log"), "the load: ofocus %d tfocus %d tft %d Log %d troot %d ovl %d line %s", gy__c.ofocus, gy__c.tfocus, gy__c.tfocus_tree, t4_leaf("Log"), gy__c.troot, gy__ovl_check(), T4C);
    w5_frames(2); gy_tile_focus("Settings"); w5_frames(1); t4_key(GY__TA_FLOAT);
    t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B), "after a load: %s, before %s", T4B, T4A);
    T4.each = NULL;
    /* a TABS float whose back place is gone: never a tab with another tile */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    t4_settings_tabs(); w5_frames(2);
    gy_tile_place("Settings", GY_PLACE_FLOAT); w5_frames(1);
    o = t4_o("Settings"); gy__c.ovl[o].back_n = 0; gy__c.ovl[o].back_tab = -1;
    gy_tile_focus("Settings"); w5_frames(1); t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("Settings") == GY_PLACE_FLOAT || gy__c.tn[t4_leaf("Settings")].ntabs == 1, "a TABS tile became a tab");
    CHECK(gy__c.tn[t4_leaf("Log")].ntabs == 1, "Log's stack changed");
    T4_CHECK("TABS no room");
    /* CLOSE */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_CLOSE }); w5_frames(1);
    t4_focus("Log");
    CHECK(t4_refused(GY__TA_SCRATCH_SEND, "Locked: Log"), "scratch_send of a CLOSE tile");
    t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("Log") == GY_PLACE_FLOAT, "a CLOSE tile did not float");
    CHECK(t4_refused(GY__TA_CLOSE, "Locked: Log"), "close of a CLOSE float");
    CHECK(t4_refused(GY__TA_SCRATCH_SEND, "Locked: Log"), "scratch_send of a float holding a CLOSE tab");
    t4_key(GY__TA_FLOAT); t4_focus("Log"); t4_key(GY__TA_AUTOHIDE);
    CHECK(gy_tile_place_get("Log") == GY_PLACE_AUTOHIDE, "a CLOSE tile did not fold");
    CHECK(gy_tile_place("Log", GY_PLACE_SCRATCH) && gy_tile_place_get("Log") == GY_PLACE_SCRATCH, "the code may send a CLOSE tile");
    gy_tile_rule("Settings", (gy_rule){ 0 }); gy_tile_place("Settings", GY_PLACE_SCRATCH); w5_frames(1);
    gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_CLOSE }); w5_frames(1);
    o = t4_o("Settings");
    CHECK(o >= 0 && !gy__c.ovl[o].scratch && gy__c.ovl[o].shown, "CLOSE added to a hidden scratchpad tile: it did not become a shown float");
    gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_CLOSE }); w5_frames(1);
    CHECK(gy_tile_place_get("Settings") == GY_PLACE_FLOAT, "the same rule again changed it");
    T4_CHECK("CLOSE");
    /* the layout lock: lift, lower, key moves refused; show and hide still work */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Picker", GY_PLACE_FLOAT); gy_tile_place("Log", GY_PLACE_SCRATCH); gy_tile_place("Settings", GY_PLACE_AUTOHIDE); w5_frames(2);
    gy_layout_lock(1);
    t4_focus("Preview");
    CHECK(t4_refused(GY__TA_FLOAT, "Locked") && t4_refused(GY__TA_AUTOHIDE, "Locked"), "a lift under the layout lock");
    gy_tile_focus("Picker"); w5_frames(1);
    {   gy_rect a, b; gy_tile_float_rect("Picker", &a); t4_key(GY__TA_SWAP_R); t4_key(GY__TA_GROW); gy_tile_float_rect("Picker", &b);
        CHECK(!memcmp(&a, &b, sizeof a), "a key move under the layout lock"); }
    CHECK(t4_refused(GY__TA_FLOAT, "Locked"), "a lower under the layout lock");
    t4_key(GY__TA_SCRATCH); CHECK(T4.ret[2], "scratch show under the layout lock");
    t4_key(GY__TA_AUTOHIDE_SHOW); CHECK(gy__c.ah_shown == t4_o("Settings"), "panel show under the layout lock");
    gy_layout_lock(0);
    T4_CHECK("layout lock");
    /* a FLOAT rule with a SIZE lock opens in the tree */
    if (!t4_open_ex(1540, 950, "Picker;Preview", "gy2:v1:H0.500([Picker],[Preview])")) return 0;
    gy_tile_rule("Odd", (gy_rule){ .place = GY_PLACE_FLOAT, .lock = GY_LOCK_SIZE });
    t4_names("Picker;Preview;Odd"); w5_frames(2);
    CHECK(gy_tile_place_get("Odd") == GY_PLACE_TREE && strstr(gy_last_error(), "Odd is locked into the layout"), "the FLOAT + SIZE rule: place %d, %s", gy_tile_place_get("Odd"), gy_last_error());
    /* rule changes: FLOAT, MOVE, SIZE given to a floating, a hidden scratchpad and a folded tile */
    for (i = 0; i < 3; i++) for (k = 0; k < 3; k++) {
        static const int pl[3] = { GY_PLACE_FLOAT, GY_PLACE_SCRATCH, GY_PLACE_AUTOHIDE };
        if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
        gy_tile_place("Log", pl[k]); w5_frames(1);
        gy_tile_rule("Log", (gy_rule){ .lock = fl[i] }); w5_frames(1);
        CHECK(gy_tile_place_get("Log") == GY_PLACE_TREE && gy__c.ntile_ovl == 0 && t4_ok(), "lock %d given to a tile in place %d: place %d, check %d", fl[i], pl[k], gy_tile_place_get("Log"), gy__tn_check());
    }
    /* a TABS lock given to one tab of a 3-tab float */
    if (!t4_open_ex(1540, 950, "Picker;Preview;A;B;C", "gy2:v1:H0.500([Picker],[Preview]);F300,200,500,400[A|B|C]")) return 0;
    gy_tile_rule("B", (gy_rule){ .lock = GY_LOCK_TABS }); w5_frames(1);
    CHECK(gy_tile_place_get("B") == GY_PLACE_FLOAT && gy__c.tn[t4_leaf("B")].ntabs == 1 && gy_tile_place_get("A") == GY_PLACE_TREE && gy_tile_place_get("C") == GY_PLACE_TREE, "TABS on a tab of a 3-tab float");
    T4_CHECK("TABS fix");
    /* a TABS lock given to a floated tab: no back record into the stack */
    if (!t4_open_ex(1540, 950, "Picker;A;B;C", "gy2:v1:H0.500([Picker],[A|B|C]*1)")) return 0;
    t4_focus("B"); t4_key(GY__TA_FLOAT);
    gy_tile_rule("B", (gy_rule){ .lock = GY_LOCK_TABS }); w5_frames(1);
    o = t4_o("B");
    CHECK(o >= 0 && gy__c.ovl[o].back_tab == -1 && gy__c.ovl[o].back_n == 0 && gy__tn_check() == 0, "TABS on a floated tab: back_tab %d", o >= 0 ? gy__c.ovl[o].back_tab : -9);
    t4_key(GY__TA_FLOAT);
    CHECK((gy_tile_place_get("B") == GY_PLACE_FLOAT || gy__c.tn[t4_leaf("B")].ntabs == 1) && gy__c.tn[t4_leaf("A")].ntabs == 2 && t4_leaf("A") == t4_leaf("C"), "B became a tab, or [A, C] changed");
    T4_CHECK("TABS floated tab");
#ifdef GUICY_TILING_FULL
    /* full's lock key on a floating tile lowers it: one undo step */
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_allow_user_lock(1);
    t4_focus("Picker"); t4_key(GY__TA_FLOAT);
    {   int u0 = gy_layout_undo_count();
        t4_key(GY__TA_LOCK);
        CHECK(gy_tile_place_get("Picker") == GY_PLACE_TREE && gy_layout_undo_count() == u0 + 1, "full's lock on a float: place %d, %d steps", gy_tile_place_get("Picker"), gy_layout_undo_count() - u0);
    }
    gy_allow_user_lock(0);
    T4_CHECK("full lock");
#endif
    LOG("FLOAT, MOVE, SIZE refuse every lift%s; a TABS tile alone floats and comes back; the rule every frame and a load keep the line; CLOSE; the layout lock; rule changes lower; TABS fixes; ",
        GY__AUTO ? ", a TABS stack refuses its tabs; full's lock lowers (one step)" : "");
    return 1;
}

/* --- t4_hostile_load: a line can't break a lock ------------------------------------------------------ */
static int t4_hostile(const char *line, const char *what) {
    int r;
    t4_save(T4A, sizeof T4A);
    r = gy_tiles_load(line);
    w5_frames(2);
    t4_save(T4B, sizeof T4B);
    if (!r && strcmp(T4A, T4B)) { LOG("%s: refused but the layout changed; ", what); return 0; }
    if (!t4_ok()) { LOG("%s: check %d / %d; ", what, gy__tn_check(), gy__ovl_check()); return 0; }
    return r ? 1 : 2;
}
static int t_t4_hostile_load(void) {
    char l[4096];
    int i, at, r;
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;A", "gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_rule("Preview", (gy_rule){ .lock = GY_LOCK_SIZE }); gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_TABS }); w5_frames(2);
    r = t4_hostile("gy2:v1:H0.500([Picker],[Log]);F10,10,300,200[Preview];F400,10,300,200[Settings]", "a SIZE tile in a float");
    CHECK(r && (r == 2 || (gy_tile_place_get("Preview") == GY_PLACE_TREE)), "a SIZE tile stayed floating");
    r = t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200[Settings|Log]", "a TABS tile with another");
    CHECK(r && (r == 2 || gy__c.tn[t4_leaf("Settings")].ntabs == 1), "a TABS tile shares a float");
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200[Preview]", "twice") == 2, "a tile in the tree and a float loaded");
    at = sprintf(l, "gy2:v1:[Picker]");
    for (i = 0; i < 33; i++) at += sprintf(l + at, ";F%d,10,300,200[T%d]", i, i);
    CHECK(t4_hostile(l, "33 overlays") == 2, "33 overlays loaded");
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,0,0[Log]", "0 x 0") == 1 && gy__c.ovl[t4_o("Log")].r.w >= GY__S.tile_w, "a 0 x 0 rect");
    at = sprintf(l, "gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200@H0.500:0");
    for (i = 0; i < 64; i++) at += sprintf(l + at, ".0");
    sprintf(l + at, "[Log]");
    CHECK(t4_hostile(l, "65 levels") == 2, "a path of 65 levels loaded");
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200@H0.500:0~1.000[Log]", "1 share") == 2, "a share vector of 1 loaded");
    at = sprintf(l, "gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200@H0.500:0~0.016");
    for (i = 0; i < 64; i++) at += sprintf(l + at, ",0.016");
    sprintf(l + at, "[Log]");
    CHECK(t4_hostile(l, "65 shares") == 2, "a share vector of 65 loaded");
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200@H0.500:0~0.500,1.000[Log]", "sum 1.5") == 2, "a sum of 1.5 loaded");
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);F10,10,300,200@H0.500:2~0.500,0.500[Log]", "past") == 2, "a path index past the vector loaded");
#ifdef GUICY_TILING_FULL
    CHECK(t4_hostile("gy2:v1:H0.500([Picker],[Preview]);u=4,0.000,0.000,Picker;F10,10,300,200[Log]", "u= first") == 2, "a ;u= before a ;F part loaded");
#endif
    /* a single-tab float of a TABS tile with a tab back place naming a tile in a tree stack */
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;A;B", "gy2:v1:H0.500([Picker],[A|B])")) return 0;
    gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_TABS }); w5_frames(1);
    r = t4_hostile("gy2:v1:H0.500([Picker],[A|B]);F10,10,300,200@H1.000:1+1{A}[Settings]", "TABS tabback");
    CHECK(r == 1 && gy__c.ovl[t4_o("Settings")].back_tab == -1, "the TABS tabback line: %d, back_tab %d", r, r == 1 ? gy__c.ovl[t4_o("Settings")].back_tab : -9);
    gy_tile_focus("Settings"); w5_frames(1); t4_key(GY__TA_FLOAT);
    CHECK(gy__c.tn[t4_leaf("A")].ntabs == 2 && t4_leaf("A") == t4_leaf("B"), "A's stack changed");
    T4_CHECK("hostile");
    LOG("SIZE and TABS tiles back in the tree, a duplicate, 33 overlays, 0 x 0, 65 levels, 1 and 65 shares, sum 1.5, an index past the vector%s, the TABS tabback dropped; ",
        GY__AUTO ? ", ;u= first" : "");
    return 1;
}

/* --- t4_save_load: the line round trip ------------------------------------------------------------- */
static const char *t4_rich(void) {            /* two floats (one of 3 tabs), a hidden and a shown scratchpad tile, a left and a bottom fold */
    return "gy2:v1:H0.500([Picker],[Preview]);F100,100,400,300@H0.500:0~0.500,0.500[A];F600,150,500,350[B|C|D]*1;Fs300,300,400,300[E];FS700,400,300,250[F];AL240@V0.400:1~0.400,0.600[G];AB180[H]";
}
static int t_t4_save_load(void) {
    char *p;
    int o, i;
    if (!t4_open_ex(1540, 950, "Picker;Preview;A;B;C;D;E;F;G;H", t4_rich())) return 0;
    t4_save(T4A, sizeof T4A);
    CHECK(!strcmp(T4A, t4_rich()), "the rich line saved as %s", T4A);
    CHECK(gy__ovl_check() == 0 && gy__c.ofocus < 0 && gy__c.tfocus == gy__first_leaf(gy__c.troot) && gy__c.tfocus_tree == gy__c.tfocus, "after the load: ofocus %d tfocus %d", gy__c.ofocus, gy__c.tfocus);
    CHECK(gy__c.ovl[t4_o("A")].z < gy__c.ovl[t4_o("B")].z && gy__c.ovl[t4_o("B")].z < gy__c.ovl[t4_o("E")].z && gy__c.ovl[t4_o("E")].z < gy__c.ovl[t4_o("F")].z, "the z order");
    CHECK(gy__c.ovl[t4_o("A")].back_pn == 2 && gy__c.ovl[t4_o("A")].back_sh[0] == 0.5f && gy__c.ovl[t4_o("G")].back_n == 1, "the back places");
    CHECK(gy_tiles_load(T4A), "the line did not load again");
    w5_frames(2); t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B), "save, load, save: %s", T4B);
    /* a float focused after the load and lowered: the line equals the same lower before the save */
    gy_tile_focus("A"); w5_frames(1); t4_key(GY__TA_FLOAT); t4_save(T4C, sizeof T4C);
    CHECK(gy_tiles_load(T4A), "reload");
    w5_frames(2); gy_tile_focus("A"); w5_frames(1); t4_key(GY__TA_FLOAT); t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4B, T4C), "a lower after a load: %s, before %s", T4B, T4C);
    T4_CHECK("rich");
    /* the empty tree */
    if (!t4_open_ex(1540, 950, "A;B", "gy2:v1:-;F100,100,400,300[A];Fs200,200,300,300[B]")) return 0;
    o = t4_o("A");
    CHECK(gy__c.troot < 0 && gy__c.ofocus == o && gy__c.tfocus == gy__c.ovl[o].root && gy__c.tfocus_tree < 0 && T4.ret[0], "the empty tree: ofocus %d tfocus %d tft %d drawn %d", gy__c.ofocus, gy__c.tfocus, gy__c.tfocus_tree, T4.ret[0]);
    t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4B, "gy2:v1:-;F100,100,400,300[A];Fs200,200,300,300[B]"), "the empty tree saved %s", T4B);
    t4_key(GY__TA_FLOAT);
    CHECK(gy__c.troot >= 0 && gy_tile_place_get("A") == GY_PLACE_TREE, "the float did not become the tree (b0)");
    T4_CHECK("empty tree");
#ifdef GUICY_TILING_FULL
    /* the user locks over every root */
    if (!t4_open_ex(1540, 950, "Picker;Preview;A;E", NULL)) return 0;
    gy_allow_user_lock(1);
    CHECK(gy_tiles_load("gy2:v1:H0.500([Picker],[Preview]);F100,100,400,300[A];Fs300,300,400,300[E];u=1f,0.000,0.000,Picker|1f,0.000,0.000,Preview|4,0.000,0.000,A|10,0.000,0.000,E"), "the every-root line: %s", gy_last_error());
    w5_frames(2);
    CHECK(gy_tile_place_get("A") == GY_PLACE_FLOAT && gy_tile_place_get("E") == GY_PLACE_SCRATCH && GY__ULK(&gy__c.tl[t4_t("A")]) == GY_LOCK_CLOSE && GY__ULK(&gy__c.tl[t4_t("E")]) == GY_LOCK_TABS,
          "the user bits of the floating tiles: A %x E %x", GY__ULK(&gy__c.tl[t4_t("A")]), GY__ULK(&gy__c.tl[t4_t("E")]));
    t4_save(T4A, sizeof T4A);
    p = strstr(T4A, ";u=");
    CHECK(p && strstr(T4A, ";F") < p && !strstr(p + 1, ";") && strstr(p, "A") && strstr(p, "E") && strstr(p, "Picker") && strstr(p, "Preview"), "the tail: %s", T4A);
    CHECK(gy_tiles_load(T4A), "reload"); w5_frames(2); t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B) && GY__ULK(&gy__c.tl[t4_t("A")]) == GY_LOCK_CLOSE, "the every-root line did not round-trip");
    gy__test_one_root = 1; t4_save(T4B, sizeof T4B); gy__test_one_root = 0;
    CHECK(strcmp(T4A, T4B) && !strstr(strstr(T4B, ";u="), "|4,") , "the old one-root writer kept the overlay entries: %s", T4B);
    gy_allow_user_lock(0);
#endif
    (void)i; (void)p;
    LOG("the rich line round-trips (z, rects, back places, focus); a lower after a load equals it before; the empty tree%s; ", GY__AUTO ? "; ;u= over every root (the old writer drops 2 entries)" : "");
    return 1;
}

/* --- t4_backplace_roundtrip: a tab back place naming a tile that floats later (bug t4backplace) ------- */
/* [A|B] in the tree: float A (one tab of two: its back place is +0{B}, B still in that stack), then float B
   (now a whole leaf). The saver writes A's +0{B}; the load keeps it (it once dropped it: t4backplace), so
   save, load, save is byte-equal and lowering B then A after the load equals the same before the save. Then
   B closed instead of floated, and hand lines whose +0{..} names a missing tile, a tree tile, a scratchpad
   tile, a folded tile and the float's own tab: each loads, check 18-21 and the tree checks hold, A lowers. */
static int t4_bp_lower(const char *first) {   /* lower first (a float), then A; the line into T4C */
    if (first) { t4_focus(first); t4_key(GY__TA_FLOAT); }
    t4_focus("A"); t4_key(GY__TA_FLOAT);
    t4_save(T4C, sizeof T4C);
    return gy_tile_place_get("A") == GY_PLACE_TREE && t4_ok();
}
static int t_t4_backplace_roundtrip(void) {
    static char lowered[GY__LINE_MAX + 1];
    static const struct { const char *line, *what; int keep; } H[] = {
        { "gy2:v1:[Picker];F10,10,300,200@H1.000:1+0{Nope}[A]", "a missing tile", 0 },
        { "gy2:v1:H0.500([Picker],[B]);F10,10,300,200@H1.000:1+0{B}[A]", "a tree tile", 1 },
        { "gy2:v1:[Picker];F10,10,300,200@H1.000:1+0{B}[A];Fs300,300,400,300[B]", "a scratchpad tile", 1 },
        { "gy2:v1:[Picker];F10,10,300,200@H1.000:1+0{B}[A];AL240[B]", "a folded tile", 1 },
        { "gy2:v1:[Picker];F10,10,300,200@H1.000:1+0{A}[A|B]", "the float's own tab", 1 },
    };
    int i, r;
    if (!t4_open_ex(1540, 950, "Picker;A;B", "gy2:v1:H0.500([Picker],[A|B])")) return 0;
    t4_focus("A"); t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("A") == GY_PLACE_FLOAT && gy__c.ovl[t4_o("A")].back_tab == t4_t("B"), "A did not float with B as its tab back place");
    t4_focus("B"); t4_key(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("B") == GY_PLACE_FLOAT && gy__c.ovl[t4_o("A")].back_tab == t4_t("B"), "B did not float, or A lost its back place");
    T4_CHECK("both floating");
    t4_save(T4A, sizeof T4A);
    CHECK(strstr(T4A, "+0{B}"), "A's tab back place is not in the line: %s", T4A);
    CHECK(t4_bp_lower("B") && t4_leaf("A") == t4_leaf("B") && gy__c.tn[t4_leaf("A")].ntabs == 2, "before the save: A is not back in B's stack");
    memcpy(lowered, T4C, sizeof lowered);
    CHECK(gy_tiles_load(T4A), "the line did not load: %s", gy_last_error());
    w5_frames(2);
    T4_CHECK("after the load");
    CHECK(gy__c.ovl[t4_o("A")].back_tab == t4_t("B"), "the load dropped A's tab back place (bug t4backplace)");
    t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B), "bug t4backplace: save, load, save differ: %s, then %s", T4A, T4B);
    CHECK(t4_bp_lower("B") && !strcmp(T4C, lowered), "a lower after the load: %s, before %s", T4C, lowered);
    /* B closed after A's lift: the record still names B, and the line round-trips */
    if (!t4_open_ex(1540, 950, "Picker;A;B", "gy2:v1:H0.500([Picker],[A|B])")) return 0;
    t4_focus("A"); t4_key(GY__TA_FLOAT);
    T4.n = 2;                                  /* the app stops drawing B */
    t4_focus("B"); t4_key(GY__TA_CLOSE);
    CHECK(gy_tile_place_get("B") < 0 && gy__c.ovl[t4_o("A")].back_tab == t4_t("B"), "B closed: place %d, back_tab %d", gy_tile_place_get("B"), gy__c.ovl[t4_o("A")].back_tab);
    t4_save(T4A, sizeof T4A);
    CHECK(gy_tiles_load(T4A), "the closed line did not load: %s", gy_last_error());
    w5_frames(2); t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B) && strstr(T4B, "+0{B}"), "B closed: save, load, save differ: %s, then %s", T4A, T4B);
    CHECK(t4_bp_lower(NULL), "B closed: A did not lower");
    /* hostile lines */
    for (i = 0; i < (int)(sizeof H / sizeof H[0]); i++) {
        if (!t4_open_ex(1540, 950, "Picker;A;B", "gy2:v1:H0.500([Picker],[A])")) return 0;
        r = t4_hostile(H[i].line, H[i].what);
        CHECK(r == 1, "%s: %s", H[i].what, r == 2 ? "refused" : "check failed");
        CHECK((gy__c.ovl[t4_o("A")].back_tab >= 0) == H[i].keep, "%s: back_tab %d", H[i].what, gy__c.ovl[t4_o("A")].back_tab);
        t4_save(T4B, sizeof T4B);
        CHECK(gy_tiles_load(T4B), "%s: the saved line did not load", H[i].what);
        w5_frames(2); t4_save(T4C, sizeof T4C);
        CHECK(!strcmp(T4B, T4C), "%s: save, load, save differ: %s, then %s", H[i].what, T4B, T4C);
        CHECK(t4_bp_lower(NULL), "%s: A did not lower (place %d, check %d / %d)", H[i].what, gy_tile_place_get("A"), gy__tn_check(), gy__ovl_check());
    }
    LOG("a float whose tab back place names a tile that floats later: save, load, save byte-equal, the lower after the load equals it before; B closed: byte-equal; a missing, tree, scratchpad, folded and own tile: loaded, checked, lowered; ");
    return 1;
}

/* --- t4_line_worst: the line caps hold --------------------------------------------------------------- */
static void t4_wname(char *b, int i) { int k; for (k = 0; k < 63; k++) b[k] = k < 3 ? "WXYZ"[i % 4] + 0 * k : (char)(1 + (k + i) % 30); b[1] = (char)('a' + i / 26); b[2] = (char)('a' + i % 26); b[63] = 0; }
static char T4W[64][64];
static void t4_wscene(void) { int i; for (i = 0; i < 64; i++) if (gy_tile(T4W[i])) gy_text("w"); }
static int t_t4_line_worst(void) {
    static char line[GY__LINE_MAX + 2];
    int i, at, n, o, k;
    char esc[300];
    for (i = 0; i < 64; i++) t4_wname(T4W[i], i);
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    w5_ui = t4_wscene;
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(1);
#endif
    /* 32 tiles in a chain, 32 floats each with a 64-share vector at depth 1 */
    at = sprintf(line, "gy2:v1:");
    for (i = 0; i < 31; i++) at += sprintf(line + at, "H0.500(");
    for (i = 0; i < 32; i++) {
        n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
        at += sprintf(line + at, "%s[%s]%s", i ? "," : "", esc, i && i < 32 ? ")" : "");
    }
    for (i = 32; i < 64; i++) {
        at += sprintf(line + at, ";F%d,%d,99999,99999@H0.016:0~", -99999 + i, -99999 + i);
        for (k = 0; k < 64; k++) at += sprintf(line + at, "%s%s", k ? "," : "", k < 63 ? "0.015" : "0.055");
        at += sprintf(line + at, "!63");
        n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
        at += sprintf(line + at, "[%s]", esc);
    }
#ifdef GUICY_TILING_FULL
    for (i = 0; i < 64; i++) {
        n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
        at += sprintf(line + at, "%s%x,16384.000,16384.000,%s", i ? "|" : ";u=", i < 32 ? GY_LOCK_USER : GY_LOCK_CLOSE | GY_LOCK_TABS, esc);
    }
#endif
    CHECK(gy_tiles_load(line), "the worst line (%d bytes) did not load: %s", at, gy_last_error());
    w5_frames(2);
    CHECK(gy_tiles_save(T4A, sizeof T4A), "the worst line did not save: %s", gy_last_error());
    n = (int)strlen(T4A);
    CHECK(gy_tiles_load(T4A), "it did not load back"); w5_frames(2);
    t4_save(T4B, sizeof T4B);
    CHECK(!strcmp(T4A, T4B) && n <= GY__LINE_MAX && GY__LINE_WORST <= GY__LINE_MAX, "%d bytes, cap %d, worst %d", n, GY__LINE_MAX, GY__LINE_WORST);
    {   static char small[8192];
        memset(small, 'q', sizeof small);
        CHECK(!gy_tiles_save(small, sizeof small) && small[0] == 'q' && small[8191] == 'q' && strstr(gy_last_error(), "needs"), "an 8192-byte buffer: %s", gy_last_error());
    }
    /* a writer that would pass its cap refuses loudly: state no layout can reach, poked by hand, step by step
       until the measured line passes GY__LINE_MAX (T3's S0 raised the caps: 64-level paths of three-digit indexes,
       then the user sizes at FLT_MAX on every tile, then the active-child mark; no literal size) */
    for (o = 0; o < GY__OVL; o++) if (gy__c.ovl[o].kind == GY__O_FLOAT) { gy__c.ovl[o].back_n = 64; memset(gy__c.ovl[o].back, 255, 64); }
    if (gy__tline(NULL, 0) <= GY__LINE_MAX)
        for (o = 0; o < GY__OVL; o++) if (gy__c.ovl[o].kind == GY__O_FLOAT) gy__c.ovl[o].back_act = 2147483647;
#ifdef GUICY_TILING_FULL
    if (gy__tline(NULL, 0) <= GY__LINE_MAX)
        for (i = 0; i < GY__TILEMAX; i++) { gy__c.tl[i].ulock = GY_LOCK_USER; gy__c.tl[i].uw = gy__c.tl[i].uh = 3.4e38f; }
#endif
    if (gy__tline(NULL, 0) <= GY__LINE_MAX)   /* every tile also in T5's closed list: each name written twice */
        for (i = 0; i < gy__c.ntl; i++) gy__c.tl[i].ucl_order = (unsigned)i + 1;
    at = gy__tline(NULL, 0);
    CHECK(at > GY__LINE_MAX, "the poked line is %d bytes, not past GY__LINE_MAX %d", at, GY__LINE_MAX);
    memset(T4C, 'q', sizeof T4C);
    k = gy_tiles_save(T4C, sizeof T4C);
    CHECK(!k && T4C[0] == 'q' && strstr(gy_last_error(), "needs"), "a line past GY__LINE_MAX saved (%d) or wrote: %s", k, gy_last_error());
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(0);
#endif
    LOG("the worst line %d bytes (cap %d, GY__LINE_WORST %d = %d + %d + %d) round-trips; 8192 refused; a line past the cap refused loudly (%s); ",
        n, GY__LINE_MAX, GY__LINE_WORST, GY__LW_G2, GY__LW_FULL, GY__LW_T4, gy_last_error());
    return 1;
}

/* --- t4_load_fuzz: the loader never crashes or half-applies ---------------------------------------- */
static int t_t4_load_fuzz(void) {
    unsigned rng = fz_begin("t4_load_fuzz", 0x7A41u);
    int i, n, bad = 0, loaded = 0;
    char *src;
    if (!t4_open_ex(1540, 950, "Picker;Preview;A;B;C;D;E;F;G;H", t4_rich())) return 0;
    src = (char *)t4_rich();
    n = QN(10000);
    for (i = 0; i < n; i++) {
        int len = (int)strlen(src), k, m;
        char l[1024];
        FZ_AT(i);
        rng = rng * 1103515245u + 12345u;
        m = (int)(rng >> 16) % 4;
        strcpy(l, src);
        if (m == 0) { k = (int)((rng >> 4) % (unsigned)len); l[k] = (char)(l[k] ^ (1 << ((rng >> 8) & 6))); if (!l[k]) l[k] = '?'; }
        else if (m == 1) { l[(rng >> 4) % (unsigned)len] = 0; }
        else if (m == 2) { char *t = strstr(l, ";F"), tail[1024]; if (t && len + (int)strlen(t) < 1000) { strcpy(tail, t); strcat(l, tail); } }
        else { char *t = strstr(l, ";AL"); if (t) { char tail[512]; strcpy(tail, t); sprintf(t, ";u=4,0.000,0.000,A%s", tail); } }
        t4_save(T4A, sizeof T4A);
        if (gy_tiles_load(l)) { loaded++; if (!t4_ok()) { bad++; LOG("check %d/%d after %s; ", gy__tn_check(), gy__ovl_check(), l); } }
        else { t4_save(T4B, sizeof T4B); if (strcmp(T4A, T4B)) { bad++; LOG("a refused line changed the layout: %s; ", l); } }
        if (bad > 3) break;
        if (i % 50 == 0) w5_frames(1);
    }
    CHECK(!bad, "%d bad of %d", bad, n);
    LOG("%d lines, %d loaded, 0 bad; ", n, loaded);
    return t4_open_ex(1540, 950, "Picker;Preview;A;B;C;D;E;F;G;H", t4_rich());
}

#ifdef GUICY_TILING_FULL
/* --- t4_title_menu: Q10's Float row -------------------------------------------------------------- */
static int t4_menu_row(const char *label, gy_color *fg) {   /* a row of the open title menu: its text and colour */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i, b;
    for (i = 0; i < n; i++) {
        if (strcmp(tx[i].s, label)) continue;
        for (b = 0; b < gy__c.nblock_prev; b++)
            if (gy__c.block_own_prev[b] < 0 && gy__inside(gy__c.block_prev[b], (int)tx[i].r.x + 1, (int)tx[i].r.y + 1)) { if (fg) *fg = tx[i].fg; return 1; }
    }
    return 0;
}
static void t4_rclick_tab(const char *nm) {
    int l = t4_leaf(nm);
    gy__ir r = gy__c.tn[l].r;
    tick(450);
    gy_input_mouse(r.x + GY__S.inset + 10, r.y + GY__TITLE_H / 2); w5_run();
    gy_input_button(1, 1); w5_run(); gy_input_button(1, 0); w5_run(); w5_run();
}
static int t4_menu_pick(const char *label) {
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, label)) { w5_click((int)tx[i].r.x + 4, (int)tx[i].r.y + 4); w5_frames(2); return 1; }
    return 0;
}
static int t_t4_title_menu(void) {
    gy_color c;
    int u0;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_allow_user_lock(1);
    t4_rclick_tab("Picker");
    CHECK(t4_menu_row("Lock", NULL) && t4_menu_row("Close", NULL) && t4_menu_row("Float", &c) && t4_menu_row("Undo layout", NULL) && c == gy_theme_get()->text, "the menu has no live Float row");
    u0 = gy_layout_undo_count();
    CHECK(t4_menu_pick("Float") && gy_tile_place_get("Picker") == GY_PLACE_FLOAT && gy_layout_undo_count() == u0 + 1, "Float picked: place %d, %d steps", gy_tile_place_get("Picker"), gy_layout_undo_count() - u0);
    t4_rclick_tab("Picker");
    CHECK(t4_menu_row("Back into the layout", &c) && c == gy_theme_get()->text, "the float's menu has no Back into the layout row (umenu %d popup %x leaf r %d,%d place %d)", gy__c.umenu, gy__c.popup_id, gy__c.tn[t4_leaf("Picker")].r.x, gy__c.tn[t4_leaf("Picker")].r.y, gy_tile_place_get("Picker"));
    {   int lay = 0, i; for (i = 0; i < gy__c.ninst; i++) lay |= w5_layer_of(i) == GY__LAY_POP; CHECK(lay, "the menu over the float is not on GY__LAY_POP"); }
    CHECK(t4_menu_pick("Back into the layout") && gy_tile_place_get("Picker") == GY_PLACE_TREE, "Back into the layout");
    gy_tile_rule("Preview", (gy_rule){ .lock = GY_LOCK_MOVE }); w5_frames(1);
    t4_rclick_tab("Preview");
    CHECK(t4_menu_row("Float", &c) && c == gy_theme_get()->text_off, "a code MOVE lock: the row is not greyed");
    w5_key(0, GY_KEY_ESC);
    gy_layout_lock(1); t4_rclick_tab("Picker");
    CHECK(t4_menu_row("Float", &c) && c == gy_theme_get()->text_off, "the layout lock: the row is not greyed");
    w5_key(0, GY_KEY_ESC); gy_layout_lock(0);
    gy_tile_user_lock("Picker", 1); w5_frames(1); t4_rclick_tab("Picker");
    CHECK(t4_menu_row("Float", &c) && c == gy_theme_get()->text_off, "a user lock: the row is not greyed");
    w5_key(0, GY_KEY_ESC);
    /* the float's Close closes through the overlay branch */
    gy_tile_user_lock("Picker", 0); w5_frames(1);
    t4_focus("Log"); t4_key(GY__TA_FLOAT);
    {   int tr = gy__c.troot;
        t4_rclick_tab("Log");
        CHECK(t4_menu_pick("Close") && t4_leaf("Log") < 0 && gy__c.troot == tr, "Close on the float's menu: Log %d, troot %d (was %d)", t4_leaf("Log"), gy__c.troot, tr);
    }
    T4_CHECK("menu");
    gy_allow_user_lock(0);
    LOG("Lock, Close, Float, Undo layout; Float is one step; Back into the layout; greyed for a code lock, the layout lock and a user lock; the float's Close; ");
    return 1;
}
#endif

/* --- t4_clamp: DIP rects survive the window ------------------------------------------------------------ */
static int t_t4_clamp(void) {
    gy__ir R0, R1, R2;
    gy_rect r0, r1;
    int o;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_float_set("Log", (gy_rect){ 1200, 300, 320, 240 }); w5_frames(2);
    o = t4_o("Log"); R0 = gy__c.ovl[o].r; gy_tile_float_rect("Log", &r0);
    if (!gy_offscreen(800, 600)) return 0;
    w5_frames(3);
    R1 = gy__c.ovl[o].r; gy_tile_float_rect("Log", &r1);
    CHECK(R1.x <= 800 - 3 * GY__S.row_h && R1.y + GY__S.title <= 600 && !memcmp(&r0, &r1, sizeof r0), "in 800x600: drawn at %d,%d, stored %.1f", R1.x, R1.y, (double)r1.x);
    if (!gy_offscreen(1540, 950)) return 0;
    w5_frames(3);
    R2 = gy__c.ovl[o].r;
    CHECK(!memcmp(&R0, &R2, sizeof R0), "grown back: %d,%d, first %d,%d", R2.x, R2.y, R0.x, R0.y);
    gy_zoom_set(2.0f); w5_frames(3);
    R1 = gy__c.ovl[o].r; gy_tile_float_rect("Log", &r1);
    CHECK(R1.x <= 1540 - 3 * GY__S.row_h && !memcmp(&r0, &r1, sizeof r0), "zoom 2: drawn at %d, stored %.1f", R1.x, (double)r1.x);
    gy_zoom_set(1.0f); w5_frames(3);
    R2 = gy__c.ovl[o].r;
    CHECK(!memcmp(&R0, &R2, sizeof R0), "zoom back to 1: %d,%d, first %d,%d", R2.x, R2.y, R0.x, R0.y);
    T4_CHECK("clamp");
    LOG("the float's DIP rect survives 800x600 and zoom 2; drawn inside; back the same; ");
    return 1;
}

/* --- t4_lock_fuzz: L1's fuzz with overlays ---------------------------------------------------------- */
static void t4_rules_fz(void) { gy_tile_rule("Settings", (gy_rule){ .lock = GY_LOCK_TABS }); gy_tile_rule("Fixed", (gy_rule){ .lock = GY_LOCK_MOVE | GY_LOCK_CLOSE }); }
static int t_t4_lock_fuzz(void) {
    static const char *const nm[8] = { "Picker", "Preview", "Log", "Settings", "Fixed", "Extra", "Late", "Tab" };
    static const int acts[17] = { GY__TA_FLOAT, GY__TA_SCRATCH, GY__TA_SCRATCH_SEND, GY__TA_AUTOHIDE, GY__TA_AUTOHIDE_SHOW, GY__TA_WINDOW_FOCUS,
                                  GY__TA_FOCUS_L, GY__TA_FOCUS_R, GY__TA_SWAP_L, GY__TA_SWAP_R, GY__TA_GROW, GY__TA_SHRINK, GY__TA_CLOSE, GY__TA_TAB, GY__TA_ZOOM, GY__TA_FLIP, GY__TA_RESET };
    int i, n = QN(10000), bad = 0, mx = 700, my = 400, down = 0, floated = 0, sent = 0, folded = 0, back = 0, tabsref = 0, shift = 0, ctrl = 0;
    char fixpath[GY__TDEPTH + 2];
    unsigned char fp0[GY__TDEPTH + 2];
    int fn0;
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Fixed;Extra;Late;Tab", NULL)) return 0;
    T4.each = t4_rules_fz;
    gy_tile_rule("Tab", (gy_rule){ .tab_of = "Settings" });
    gy_tiles_reset(); w5_frames(3);
    fn0 = gy__tpath(t4_t("Fixed"), fp0);
    (void)fixpath;
    lf_rng = fz_begin("t4_lock_fuzz", 0x7A4F5u);
    for (i = 0; i < n; i++) {
        unsigned r;
        int pl[8], k, user = 1, lift = 0;
        FZ_AT(i);
        r = lf_rand() % 100;
        for (k = 0; k < 8; k++) pl[k] = gy_tile_place_get(nm[k]);
        if (r < 30) { mx = gy__clampi(mx + (int)(lf_rand() % 121) - 60, -20, 1560); my = gy__clampi(my + (int)(lf_rand() % 121) - 60, -20, 970); gy_input_mouse(mx, my); }
        else if (r < 36) {                     /* a float's title, a grip, a strip entry */
            int o = (int)(lf_rand() % GY__OVL);
            if (GY__TKIND(&gy__c.ovl[o]) && gy__c.ovl[o].shown) { gy__ir R = gy__c.ovl[o].r; mx = R.x + (int)(lf_rand() % (unsigned)gy__maxi(1, R.w)); my = R.y + (int)(lf_rand() % 2 ? 6 : (unsigned)gy__maxi(1, R.h) - 2); gy_input_mouse(mx, my); }
            else if (gy__c.ovl[o].kind == GY__O_AUTO && gy__c.ovl[o].er.w) { mx = gy__c.ovl[o].er.x + 3; my = gy__c.ovl[o].er.y + 3; gy_input_mouse(mx, my); }
        }
        else if (r < 44) { down = !down; gy_input_button(0, down); }
        else if (r < 46) { shift = !shift; gy_input_key(GY_KEY_SHIFT, shift); }
        else if (r < 48) { ctrl = !ctrl; gy_input_key(GY_KEY_CTRL, ctrl); }
        else if (r < 66) { int a = acts[lf_rand() % 17], kk = gy__c.tkeys[a]; lift = a == GY__TA_FLOAT || a == GY__TA_SCRATCH_SEND || a == GY__TA_AUTOHIDE; gy__c.lock_msg[0] = 0; w5_mods(kk >> 16, 1); gy_input_key(kk & 0xFFFF, 1); gy_input_key(kk & 0xFFFF, 0); w5_mods(kk >> 16, 0); }
        else if (r < 70) { static const int ks[3] = { GY_KEY_TAB, GY_KEY_ESC, GY_KEY_ENTER }; int kk = ks[lf_rand() % 3]; gy_input_key(kk, 1); gy_input_key(kk, 0); }
        else if (r < 73) { user = 0; gy_tile_focus(nm[lf_rand() % 8]); }
        else if (r < 75) { user = 0; if (lf_rand() & 1) gy_tile_open(nm[lf_rand() % 8]); else { k = (int)(lf_rand() % 8); if (k != 4 && k != 3) gy_tile_close(nm[k]); } }
        else if (r < 78) { user = 0; static const int lk[6] = { 0, GY_LOCK_FLOAT, GY_LOCK_MOVE, GY_LOCK_SIZE, GY_LOCK_TABS, GY_LOCK_CLOSE }; k = (int)(lf_rand() % 3); gy_tile_rule(k == 0 ? "Extra" : k == 1 ? "Late" : "Log", (gy_rule){ .lock = lk[lf_rand() % 6], .tab_of = k == 1 ? "Settings" : NULL }); }
        else if (r < 80) { user = 0; gy_tile_place(nm[lf_rand() % 8], (int)(lf_rand() % 4)); }
        else if (r < 81) { user = 0; char b[GY__LINE_MAX + 1]; if (gy_tiles_save(b, sizeof b)) gy_tiles_load(b); }
        else tick(16);
        w5_run();
        if (user) {
            for (k = 0; k < 8; k++) {
                int now = gy_tile_place_get(nm[k]);
                if (pl[k] == GY_PLACE_TREE && now == GY_PLACE_FLOAT) floated++;
                if (pl[k] == GY_PLACE_TREE && now == GY_PLACE_SCRATCH) sent++;
                if (pl[k] == GY_PLACE_TREE && now == GY_PLACE_AUTOHIDE) folded++;
                if (pl[k] > GY_PLACE_TREE && now == GY_PLACE_TREE) back++;
                if ((k == 4) && now != GY_PLACE_TREE) { if (bad < 3) LOG("event %d: Fixed (MOVE+CLOSE) left the tree; ", i); bad++; }
                if (k == 3 && now >= 0 && gy__c.tn[t4_leaf("Settings")].ntabs != 1) { if (bad < 3) LOG("event %d: Settings (TABS) shares a leaf; ", i); bad++; }
                if (now == GY_PLACE_SCRATCH && (GY__TLK(&gy__c.tl[t4_t(nm[k])]) & GY_LOCK_CLOSE) && pl[k] != GY_PLACE_SCRATCH) { if (bad < 3) LOG("event %d: a CLOSE tile sent by the user; ", i); bad++; }
            }
            if (lift && !strncmp(gy__c.lock_msg, "Locked: ", 8)) tabsref++;   /* a lift the gate refused */
        }
        if (gy__tn_check() || gy__ovl_check()) {
            if (bad < 3) LOG("event %d (r %u): check %d / %d (ofocus %d kind %d shown %d root %d, tfocus %d tft %d troot %d ah %d); ", i, r, gy__tn_check(), gy__ovl_check(),
                             gy__c.ofocus, gy__c.ofocus >= 0 ? gy__c.ovl[gy__c.ofocus].kind : -1, gy__c.ofocus >= 0 ? gy__c.ovl[gy__c.ofocus].shown : -1, gy__c.ofocus >= 0 ? gy__c.ovl[gy__c.ofocus].root : -9,
                             gy__c.tfocus, gy__c.tfocus_tree, gy__c.troot, gy__c.ah_shown);
            bad++;
        }
        if (bad > 10) break;
    }
    gy_input_button(0, 0); gy_input_key(GY_KEY_SHIFT, 0); gy_input_key(GY_KEY_CTRL, 0); T4.each = NULL; w5_frames(2);
    (void)fn0;
    LOG("%d events: floated %d, sent %d, folded %d, back %d, lifts refused %d; ", n, floated, sent, folded, back, tabsref);
    CHECK(!bad, "%d bad events", bad);
    CHECK(floated && sent && folded && back && tabsref, "the walk never floated (%d), sent (%d), folded (%d), lowered (%d) a tile or saw a refusal (%d)", floated, sent, folded, back, tabsref);
    return 1;
}

#ifdef GUICY_TILING_FULL
/* --- t4_load_fixpoint: a loaded line loads to itself (bug t3-load-fixpoint; t4_lock_fuzz seed 0x7a4f5) ---- */
static int t_t4_load_fixpoint(void) {
    static const char *const L[2] = { "gy2:v1:[Preview|Fixed|Log]!Settings", "gy2:v1:H0.500([Preview|Log],[Fixed])!Settings" };
    static char B[4096], C[4096], D[4096];
    int k;
    for (k = 0; k < 2; k++) {                  /* the fuzz's rules at its step 8104: Log SIZE, Fixed MOVE + CLOSE, Settings TABS */
        if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Fixed;Extra;Late;Tab", NULL)) return 0;
        T4.each = t4_rules_fz;
        gy_tile_rule("Tab", (gy_rule){ .tab_of = "Settings" });
        gy_tile_rule("Late", (gy_rule){ .lock = GY_LOCK_MOVE, .tab_of = "Settings" });
        gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SIZE });
        gy_tile_rule("Extra", (gy_rule){ .lock = GY_LOCK_TABS });
        gy_tiles_reset(); w5_frames(3);
        gy_tile_close("Picker"); gy_tile_close("Extra"); gy_tile_close("Late"); gy_tile_close("Tab"); w5_frames(2);
        CHECK(gy_tiles_load(L[k]), "%s: %s", L[k], gy_last_error());
        t4_save(B, sizeof B);
        CHECK(gy_tiles_load(B), "its save %s did not load", B);
        t4_save(C, sizeof C);
        CHECK(!strcmp(B, C), "%s loads to %s, which loads to %s: not a fixed point", L[k], B, C);
        CHECK(gy_tiles_load(C), "again"); t4_save(D, sizeof D);
        CHECK(!strcmp(C, D), "third load %s", D);
    }
    LOG("the fuzz's line and its parent load to fixed points: %s; ", B);
    return 1;
}
#endif
/* --- t4_hc: high contrast --------------------------------------------------------------------------------- */
static int t_t4_hc(void) {
    gy__os_t keep = gy__os;
    int i, shadow = 0, border = 0, o;
    gy_color s0;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    s0 = gy_theme_get()->shadow;
    gy__os.spi = stub_spi; gy__os.sys_color = stub_hc_black; stub_hc_on = 1; gy__contrast_check();
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_place("Picker", GY_PLACE_AUTOHIDE); w5_frames(2);
    t4_ahe_click("Picker"); w5_frames(2);
    o = t4_o("Log");
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && s0 && in->col0 == s0) shadow++;
        if (in->kind == GY__K_BOX && w5_layer_of(i) == gy__blk_layer(o) && in->col1 == gy__sys(COLOR_WINDOWTEXT)) border++;
    }
    gy__os = keep;
    CHECK(shadow == 0 && border > 0, "high contrast: %d shadows, %d WINDOWTEXT borders on the float", shadow, border);
    LOG("no shadow, the float outlined in WINDOWTEXT; ");
    return 1;
}

/* --- t4_dirty: dirty tiles stay exact -------------------------------------------------------------------- */
static int t4d_run(int tiles, uint64_t *hs, int *dirty, int *n) {
    int i;
    if (!t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    gy_tiles(tiles);
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_place("Settings", GY_PLACE_FLOAT); gy_tile_place("Picker", GY_PLACE_AUTOHIDE);
    gy_tile_float_set("Log", (gy_rect){ 200, 150, 400, 300 }); gy_tile_float_set("Settings", (gy_rect){ 500, 300, 400, 300 });
    w5_frames(3);
    *n = 0;
#define TD() do { w5_run(); hs[*n] = frame_hash(); dirty[(*n)++] = gy_get_stats().dirty_tiles; } while (0)
    for (i = 0; i < 20; i++) { gy_rect r; gy_tile_float_rect("Log", &r); r.x += 1; gy_tile_float_set("Log", r); TD(); }
    gy_tile_focus("Log"); TD(); TD();                                    /* a raise */
    gy_tile_focus("Picker"); TD(); TD(); gy__ah_fold(); TD(); TD();       /* a panel shown and hidden */
    gy_tile_close("Settings"); TD(); TD();                                /* a float closed mid-run */
#undef TD
    return 1;
}
static int t_t4_dirty(void) {
    static uint64_t on[64], off[64];
    int don[64], doff[64], n1, n2, i;
    if (!t4d_run(0, off, doff, &n1)) return 0;
    if (!t4d_run(1, on, don, &n2)) return 0;
    CHECK(n1 == n2, "the runs differ in length");
    for (i = 0; i < n1; i++) CHECK(on[i] == off[i], "frame %d with dirty tiles differs from a full redraw", i);
    LOG("%d frames equal (a float moved 1 px a frame, a raise, a panel shown and hidden, a float closed); ", n1);
    return 1;
}

/* --- t4_scale, t4_125, t4_200: DIPs everywhere --------------------------------------------------------- */
static int t4_at(float f) {
    if (!t4_open_ex((int)(1540 * f), (int)(950 * f), "Picker;Preview;Log;Settings", NULL)) return 0;
    gy_scale_set(f);
    if (!gy_tiles_load("gy2:v1:H0.500([Picker],V0.400([Preview],[Log]));F300,200,400,300[Settings];AL240[Picker]") && !gy_tiles_load("gy2:v1:V0.400([Preview],[Log]);F300,200,400,300[Settings];AL240[Picker]")) return 0;
    w5_frames(3);
    t4_ahe_click("Picker"); w5_frames(2);
    return 1;
}
static int t_t4_scale(void) {
    static const float fs[3] = { 1, 1.25f, 2 };
    int i;
    for (i = 0; i < 3; i++) {
        float f = fs[i];
        gy_rect r;
        gy__ir R;
        if (!t4_at(f)) return 0;
        gy_tile_float_rect("Settings", &r); R = gy__c.ovl[t4_o("Settings")].r;
        CHECK(r.x == 300 && r.y == 200 && r.w == 400 && r.h == 300, "at %.2f the DIP rect moved", (double)f);
        CHECK(R.x == gy__rnd(300 * f) && R.y == gy__rnd(200 * f) && R.w == gy__rnd(700 * f) - R.x && R.h == gy__rnd(500 * f) - R.y, "at %.2f the px rect %d,%d %dx%d", (double)f, R.x, R.y, R.w, R.h);
        CHECK(gy__c.ovl[t4_o("Picker")].w == 240 && gy__tile_area().x == gy__tile_base().x + GY__S.title, "at %.2f the strip", (double)f);
    }
    LOG("at 1, 1.25, 2: the float's DIP rect kept, px = rounded edges; the panel depth in DIPs; ");
    return 1;
}
static int t_t4_125(void) { return t4_at(1.25f); }
static int t_t4_200(void) { return t4_at(2.0f); }

/* --- t4_speed: the speed rules hold ------------------------------------------------------------------- */
static int t_t4_speed(void) {
    int ok;
    CHECK(t_speed_raw_reads(), "speed_raw_reads");
    CHECK(t_speed_carry_fields(), "speed_carry_fields");
    sd_only_set("t4_");
    ok = sd_audit_all(GY_SPEED_ALL, 1, 0, QN(300)) && sd_audit_all(GY_SPEED_SAME | GY_SPEED_SETTLE, 0, 1, QN(300));
    sd_only_set(NULL);
    CHECK(ok, "the t4 audit scenes");
    return t4_open("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))");
}
/* the audit scenes (speed_tests.inc): a float with a button, a shown panel, a shown scratchpad tile */
static void st4_ui(void) { gy_begin(); t4_scene(); gy_end(); }
static int st4_base(void) {
    gy_shutdown();
    memset(&T4, 0, sizeof T4); w5_reset(); X5.w[0].on = 0;
    t4_names("Picker;Preview;Log;Settings");
    if (!open_at(900, 560)) return 0;
    w5_ui = t4_scene; gy_input_mouse(-100, -100);
    frames(st4_ui, 2);
    if (!gy_tiles_load("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))")) return 0;
    frames(st4_ui, 2);
    return 1;
}
static int st4_set_float(void) { if (!st4_base()) return 0; gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_float_set("Log", (gy_rect){ 200, 120, 360, 260 }); frames(st4_ui, 3); return 1; }
static int st4_set_panel(void) { if (!st4_base()) return 0; gy_tile_place("Picker", GY_PLACE_AUTOHIDE); frames(st4_ui, 2); gy_tile_focus("Picker"); frames(st4_ui, 3); return 1; }
static int st4_set_scratch(void) { if (!st4_base()) return 0; gy_tile_place("Settings", GY_PLACE_SCRATCH); gy_tile_focus("Settings"); frames(st4_ui, 3); return 1; }

/* --- the windowed rows: idle with a float, a strip and a scratchpad tile; real messages ------------------- */
static void wt4_ui(void) { t4_scene(); }
static int wt4_pump(void) {
    MSG m;
    int n = 0;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    while (gy_wants_frame() && n < 50) { gy_frame(); wt4_ui(); gy_end(); n++; }
    return n;
}
static int wt4_open(const char *title) {
    memset(&T4, 0, sizeof T4); w5_reset(); X5.w[0].on = 0;
    t4_names("Picker;Preview;Log;Settings");
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = title, .w = 1100, .h = 700 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    w5_ui = t4_scene;
    wt4_pump();
    return 1;
}
static void wt4_send(UINT msg, WPARAM wp, int x, int y) { SendMessageW(gy__c.hwnd, msg, wp, MAKELPARAM(x, y)); wt4_pump(); }
static int t_w_t4_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int ran = 0, n;
    if (!wt4_open("gytest w_t4_idle")) return 0;
    gy_tiles_load("gy2:v1:H0.500([Picker],[Preview]);F300,200,400,300[Log];FS500,250,300,200[Settings]");
    gy_tile_place("Picker", GY_PLACE_AUTOHIDE);
    gy__ask(2);
    n = wt4_pump(); n += wt4_pump();
    CHECK(gy__c.ntile_ovl == 3, "the scene: %d tile slots", gy__c.ntile_ovl);
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); wt4_ui(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents, "5 s of rest with a float, a strip and a scratchpad tile: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("a float, a strip, a shown scratchpad tile, 5 s: 0 frames, 0 presents (%d passes to settle); ", n);
    return 1;
}
static int t_w_t4_capture(void) {
    gy_rect r0, r;
    gy__ir R;
    LRESULT res;
    int x, y;
    if (!wt4_open("gytest w_t4_capture")) return 0;
    gy_tiles_load("gy2:v1:H0.500([Picker],V0.400([Preview],[Log|Settings]))");
    gy_tile_place("Log", GY_PLACE_FLOAT); gy_tile_float_set("Log", (gy_rect){ 300, 200, 400, 300 });
    gy__ask(2); wt4_pump(); wt4_pump();
    gy_tile_float_rect("Log", &r0); R = gy__c.ovl[t4_o("Log")].r; x = R.x + R.w - 50; y = R.y + GY__TITLE_H / 2;
    wt4_send(WM_MOUSEMOVE, 0, x, y); wt4_send(WM_LBUTTONDOWN, MK_LBUTTON, x, y);
    wt4_send(WM_MOUSEMOVE, MK_LBUTTON, x + 40, y + 20); wt4_send(WM_MOUSEMOVE, MK_LBUTTON, x + 60, y + 30);
    gy_tile_float_rect("Log", &r);
    CHECK(r.x == r0.x + 60 && GetCapture() == gy__c.hwnd, "the posted float drag: %.1f (want %.1f), capture %d", (double)r.x, (double)(r0.x + 60), GetCapture() == gy__c.hwnd);
    ReleaseCapture(); wt4_pump();
    gy_tile_float_rect("Log", &r);
    CHECK(!memcmp(&r, &r0, sizeof r) && gy__c.odrag == -1, "capture lost: %.1f, drag %d", (double)r.x, gy__c.odrag);
    wt4_send(WM_LBUTTONUP, 0, x + 60, y + 30);
    wt4_send(WM_MOUSEMOVE, 0, x, y); wt4_send(WM_LBUTTONDOWN, MK_LBUTTON, x, y);
    wt4_send(WM_MOUSEMOVE, MK_LBUTTON, x + 30, y + 10);
    SendMessageW(gy__c.hwnd, WM_KILLFOCUS, 0, 0); wt4_pump();
    gy_tile_float_rect("Log", &r);
    CHECK(!memcmp(&r, &r0, sizeof r) && gy__c.odrag == -1, "WM_KILLFOCUS: %.1f, drag %d", (double)r.x, gy__c.odrag);
    wt4_send(WM_LBUTTONUP, 0, x + 30, y + 10);
    {   /* Alt+F1, Alt+F2, Alt+F5 by WM_SYSKEYDOWN: taken, act, no system menu */
        static const UINT vk[3] = { VK_F2, VK_F5, VK_F1 };
        int k, menu = 0;
        gy_tile_focus("Preview"); gy__ask(1); wt4_pump();
        for (k = 0; k < 3; k++) {
            gy__handle(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0, &res);
            if (k == 2) gy__handle(gy__c.hwnd, WM_KEYDOWN, VK_SHIFT, 0, &res);
            CHECK(gy__handle(gy__c.hwnd, WM_SYSKEYDOWN, vk[k], 0, &res) == 1, "WM_SYSKEYDOWN F%d was not taken", k == 0 ? 2 : k == 1 ? 5 : 1);
            wt4_pump();
            gy__handle(gy__c.hwnd, WM_SYSKEYUP, vk[k], 0, &res);
            if (k == 2) gy__handle(gy__c.hwnd, WM_KEYUP, VK_SHIFT, 0, &res);
            gy__handle(gy__c.hwnd, WM_SYSKEYUP, VK_MENU, 0, &res); wt4_pump();
            if (k == 0) { CHECK(gy_tile_place_get("Preview") == GY_PLACE_FLOAT, "Alt+F2 did not float Preview"); gy_tile_place("Preview", GY_PLACE_TREE); gy_tile_focus("Picker"); gy__ask(1); wt4_pump(); }
            if (k == 1) { CHECK(gy_tile_place_get("Picker") == GY_PLACE_AUTOHIDE, "Alt+F5 did not fold Picker"); gy_tile_focus("Settings"); gy__ask(1); wt4_pump(); }
        }
        CHECK(gy_tile_place_get("Settings") == GY_PLACE_SCRATCH, "Alt+Shift+F1 did not send Settings");
        menu = GetMenu(gy__c.hwnd) != NULL;
        CHECK(!menu, "a menu");
    }
    gy__c.ofocus = -1; gy__c.kfocus = 0; gy__c.kvis = 0;
    SendMessageW(gy__c.hwnd, WM_MOUSELEAVE, 0, 0); gy__ask(2); wt4_pump(); gy__ask(2); wt4_pump();
    LOG("a posted float drag; ReleaseCapture and WM_KILLFOCUS put it back; Alt+F2, Alt+F5, Alt+Shift+F1 by WM_SYSKEYDOWN act; ");
    return 1;
}

#endif
