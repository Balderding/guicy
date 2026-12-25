/* t2_tests.inc - T2: layout types (plans/t2.md 4 and its Master Control wave B review). Included by gytest.c
   after t1_tests.inc. Scenes are built from fixed lines (t2_flat, t2_side), never by opening tiles one by one,
   except in t2_count_rules and t2_insert, which test exactly T2's insert. Every tree check runs after the
   frame that follows the change (gy__tn_check reads fb, a layout result). */

static struct { int n, app; char names[16][64]; int off[16]; } T2;   /* off[i]: the scene does not ask for tile i */
static void t2_names(const char *csv) {
    const char *s = csv;
    T2.n = 0;
    while (s && *s && T2.n < 16) {
        int k = 0;
        while (*s && *s != ';' && k < 63) T2.names[T2.n][k++] = *s++;
        T2.names[T2.n++][k] = 0;
        if (*s == ';') s++;
    }
}
static void t2_scene(void) {
    static const int ak[] = { GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD), GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA), GY_KEYCODE(GY_MOD_ALT, GY_KEY_ENTER),
                              GY_KEYCODE(GY_MOD_ALT, GY_KEY_PERIOD), GY_KEYCODE(GY_MOD_ALT, GY_KEY_COMMA), GY_KEYCODE(GY_MOD_ALT, GY_KEY_PLUS),
                              GY_KEYCODE(GY_MOD_ALT, GY_KEY_MINUS) };
    int i;
    gy_begin();
    for (i = 0; i < T2.n; i++) if (!T2.off[i] && gy_tile(T2.names[i])) gy_text("tile %s", T2.names[i]);
    for (i = 0; i < (int)(sizeof ak / sizeof ak[0]); i++) if (gy_key_pressed(ak[i])) T2.app++;   /* a key the tile keys took never reaches the app */
    if (gy_key_pressed(gy__c.tkeys[GY__TA_FLIP]) || gy_key_pressed(gy__c.tkeys[GY__TA_TAB])) T2.app++;   /* W2a.0: flip and next_tab as bound */
    gy_end();
}
static int t2_open_s(int w, int h, float sc, const char *names, const char *line) {
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(sc);
    memset(&T2, 0, sizeof T2);
    t2_names(names);
    gy_input_mouse(-100, -100);
    if (line && !gy_tiles_load(line)) { LOG("did not load %s: %s; ", line, gy_last_error()); return 0; }
    frames(t2_scene, 3);
    return 1;
}
static int t2_open(int w, int h, const char *names, const char *line) { return t2_open_s(w, h, 1, names, line); }
static const char *t2_flat_line(int k, char L, int side) {   /* k tiles A.. (and [Side] last), the shares of 1/m */
    static char b[512];
    int i, m = k + side, at;
    at = sprintf(b, "gy2:v1:%c", L);
    for (i = 0; i < m - 1; i++) at += sprintf(b + at, "%s%.3f", i ? "," : "", 1.0 / m);
    if (L != 'H' && L != 'V') at += sprintf(b + at, "/1/0.550");
    at += sprintf(b + at, "(");
    for (i = 0; i < k; i++) at += sprintf(b + at, "%s[%c]", i ? "," : "", 'A' + i);
    if (side) at += sprintf(b + at, ",[Side]");
    sprintf(b + at, ")");
    return b;
}
static const char *t2_csv(int k, int side) { static char b[64]; int i, at = 0; for (i = 0; i < k; i++) at += sprintf(b + at, "%s%c", i ? ";" : "", 'A' + i); if (side) sprintf(b + at, ";Side"); return b; }
static int t2_flat(int w, int h, int k, char L) { return t2_open(w, h, t2_csv(k, 0), t2_flat_line(k, L, 0)); }
/* t2_side: Side (200 DIPs, SIZE | MOVE, no side rule) is placed again by the loader: linked back at the end of
   the automatic root as a pinned child */
static int t2_side_s(int w, int h, float sc, int k, char L) {
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(sc);
    memset(&T2, 0, sizeof T2);
    t2_names(t2_csv(k, 1));
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_NONE, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
    gy_input_mouse(-100, -100);
    if (!gy_tiles_load(t2_flat_line(k, L, 1))) { LOG("did not load: %s; ", gy_last_error()); return 0; }
    frames(t2_scene, 3);
    return 1;
}
static __attribute__((unused)) int t2_side(int w, int h, int k, char L) { return t2_side_s(w, h, 1, k, L); }
static int t2_leaf(const char *nm) { int t = gy__tile_find(gy__hash(nm, 0x711E)); return t >= 0 ? gy__tile_leaf(t) : -1; }
static gy__ir t2_r(const char *nm) { int l = t2_leaf(nm); gy__ir z = { 0, 0, 0, 0 }; return l >= 0 ? gy__c.tn[l].r : z; }
static int t2_req(gy__ir a, gy__ir b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
#define T2R(r) (r).x, (r).y, (r).w, (r).h
static void t2_save(char *b, int cap) { if (!gy_tiles_save(b, cap)) strcpy(b, "(save failed)"); }
static void t2_key(int mods, int k) { key(t2_scene, mods, k); }
static void t2_tk(int a) { key_tk(t2_scene, a); }   /* W2a.0: the binding, not a literal chord */
static void t2_focus(const char *nm) { gy_tile_focus(nm); t2_scene(); }
static int t2_root(void) { return gy__c.troot; }
static __attribute__((unused)) int t2_parent(const char *nm) { int l = t2_leaf(nm); return l >= 0 ? gy__c.tn[l].parent : -1; }
static __attribute__((unused)) const char *t2_order(int p) {           /* p's children by their first tile's name, "DABCE" */
    static char b[80];
    int c, k = 0;
    for (c = gy__c.tn[p].first; c >= 0 && k < 70; c = gy__c.tn[c].next) {
        int l = gy__first_leaf(c);
        const char *nm = l >= 0 ? gy__c.tl[gy__c.tn[l].tabs[0]].name : "?";
        b[k++] = !strcmp(nm, "Side") ? 'S' : nm[0];
    }
    b[k] = 0;
    return b;
}
static __attribute__((unused)) int t2_text_on(const char *s) { const gy_test_text *t; int n = gy_test_texts(&t), i; for (i = 0; i < n; i++) if (!strcmp(t[i].s, s)) return 1; return 0; }
static __attribute__((unused)) float t2_zoom(void) { return gy__c.fitz > 0 ? gy__c.fitz : 1; }   /* the window zoom (0: never set, 1) */
#define T2_TREE(what) CHECK(gy__tn_check() == 0, "%s: gy__tn_check %d", what, gy__tn_check())
/* save, load and save again: byte-equal, and every tile's rect after a frame equals the one before */
static __attribute__((unused)) int t2_round(const char *what) {
    static char a[4096], b[4096], fn[64];
    gy__ir rr[16];
    int i, f = gy__c.tfocus;
    t2_save(a, sizeof a);
    strcpy(fn, f >= 0 ? gy__c.tl[gy__c.tn[f].tabs[gy__c.tn[f].active]].name : "");
    for (i = 0; i < T2.n; i++) rr[i] = t2_r(T2.names[i]);
    CHECK(gy_tiles_load(a), "%s: the saved line %s did not load: %s", what, a, gy_last_error());
    if (fn[0]) gy_tile_focus(fn);              /* (in the full build the shown free child follows the focus: keep it) */
    t2_scene();
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b), "%s: save, load, save differs: %s / %s", what, a, b);
    for (i = 0; i < T2.n; i++) CHECK(t2_req(rr[i], t2_r(T2.names[i])), "%s: %s moved on the reload (%d,%d,%d,%d -> %d,%d,%d,%d)", what, T2.names[i], T2R(rr[i]), T2R(t2_r(T2.names[i])));
    return 1;
}

#ifdef GUICY_TILING_FULL
static int t2_net0(const char *what) { CHECK(gy__test_focus_net == 0, "%s: the focus net fired %d times", what, gy__test_focus_net); return 1; }
static gy__lp t2_lp(int p) { gy__lp lp; lp.nmaster = gy__c.tn[p].nmaster; lp.mirror = gy__c.tn[p].mirror; lp.s = gy__c.rs.split; lp.mpm = gy__c.tn[p].mpm; return lp; }
/* every free child of p at or over the scaled minimum in the pure rects of area a (the guard) */
static int t2_guard(int arr, int m, gy__ir a, const gy__lp *lp) {
    gy__ir out[64];
    int i;
    gy__lay_auto(arr, m, a, lp, out, NULL);
    for (i = 0; i < m; i++) if (out[i].w < gy__c.rs.tile_w || out[i].h < gy__c.rs.tile_h) return 0;
    return 1;
}
static int t2_ov(gy__ir a, gy__ir b) { return a.w > 0 && a.h > 0 && b.w > 0 && b.h > 0 && a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

/* --- t2_pure: the five functions are pure, inside the area, never overlap (but MONOCLE), exact tables --- */
static int t2_tab(int arr, int m, int nm, int mpm, const int *want, const char *nmz) {
    gy__lp lp = { nm, 0, 4, mpm };
    gy__ir out[16], a = { 0, 0, 900, 500 };
    int i;
    gy__lay_auto(arr, m, a, &lp, out, NULL);
    for (i = 0; i < m; i++) CHECK(out[i].x == want[4 * i] && out[i].y == want[4 * i + 1] && out[i].w == want[4 * i + 2] && out[i].h == want[4 * i + 3],
                                  "%s child %d: %d,%d,%d,%d, want %d,%d,%d,%d", nmz, i, T2R(out[i]), want[4 * i], want[4 * i + 1], want[4 * i + 2], want[4 * i + 3]);
    return 1;
}
static int t_t2_pure(void) {
    static const int master3[] = { 0, 0, 492, 500, 496, 0, 404, 248, 496, 252, 404, 248 };
    static const int grid5[] = { 0, 0, 297, 248, 301, 0, 297, 248, 602, 0, 298, 248, 0, 252, 448, 248, 452, 252, 448, 248 };
    static const int spiral4[] = { 0, 0, 492, 500, 496, 0, 404, 248, 700, 252, 200, 248, 496, 252, 200, 248 };
    static const int centred5[] = { 205, 0, 490, 500, 699, 0, 201, 248, 0, 0, 201, 248, 699, 252, 201, 248, 0, 252, 201, 248 };
    static const int mono3[] = { 0, 0, 900, 500, 0, 0, 900, 500, 0, 0, 900, 500 };
    static const int ms[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 16, 64 }, mps[] = { 100, 550, 900 }, ss[] = { 4, 9 };
    static const gy__ir areas[] = { { 0, 0, 900, 500 }, { 7, 11, 1540, 950 }, { 0, 0, 101, 37 }, { 3, 3, 3, 3 }, { 0, 0, 0, 0 } };
    gy__ir out[64], out2[64], outm[64], dv[2];
    int arr, mi, nm, pm, ai, si, i, j, cases = 0;
    if (!open_at(320, 200)) return 0;
    if (!t2_tab(GY_ARR_MASTER, 3, 1, 550, master3, "MASTER m=3") || !t2_tab(GY_ARR_GRID, 5, 1, 550, grid5, "GRID m=5") || !t2_tab(GY_ARR_SPIRAL, 4, 1, 550, spiral4, "SPIRAL m=4")
        || !t2_tab(GY_ARR_CENTRED, 5, 1, 550, centred5, "CENTRED m=5") || !t2_tab(GY_ARR_MONOCLE, 3, 1, 550, mono3, "MONOCLE m=3")) return 0;
    for (arr = GY_ARR_MASTER; arr <= GY_ARR_MONOCLE; arr++)
        for (i = 0; i < (int)(sizeof ms / sizeof ms[0]); i++)
            for (mi = 0; mi < 2; mi++) for (nm = 0; nm <= 3; nm++) for (pm = 0; pm < 3; pm++)
                for (ai = 0; ai < 5; ai++) for (si = 0; si < 2; si++) {
                    int m = ms[i], k, l;
                    gy__lp lp = { nm, mi, ss[si], mps[pm] }, lt = lp;
                    gy__ir a = areas[ai], at = { a.y, a.x, a.h, a.w };
                    long long sum = 0;
                    for (k = 0; k < 64; k++) out[k] = out2[k] = (gy__ir){ -7, -7, -7, -7 };
                    gy__lay_auto(arr, m, a, &lp, out, dv);
                    gy__lay_auto(arr, m, a, &lp, out2, NULL);
                    lt.mirror = !mi;
                    gy__lay_auto(arr, m, at, &lt, outm, NULL);
                    cases++;
                    if (m == 0) { CHECK(out[0].x == -7, "m 0 wrote out[0]"); continue; }
                    CHECK(out[m].x == -7 || m == 64, "arr %d m %d wrote past out[m - 1]", arr, m);
                    for (k = 0; k < m; k++) {
                        gy__ir q = out[k];
                        CHECK(q.w >= 0 && q.h >= 0 && q.x >= a.x && q.y >= a.y && q.x + q.w <= a.x + a.w && q.y + q.h <= a.y + a.h,
                              "arr %d m %d mi %d nm %d mpm %d area %dx%d s %d: child %d at %d,%d,%d,%d is outside", arr, m, mi, nm, mps[pm], a.w, a.h, ss[si], k, T2R(q));
                        CHECK(t2_req(q, out2[k]), "arr %d m %d: two calls differ", arr, m);
                        CHECK(outm[k].x == q.y && outm[k].y == q.x && outm[k].w == q.h && outm[k].h == q.w, "arr %d m %d mi %d: mirror is not the transpose", arr, m, mi);
                        sum += (long long)q.w * q.h;
                        if (arr != GY_ARR_MONOCLE) for (l = 0; l < k; l++) CHECK(!t2_ov(q, out[l]), "arr %d m %d mi %d nm %d area %dx%d s %d: children %d and %d overlap", arr, m, mi, nm, a.w, a.h, ss[si], l, k);
                    }
                    if (arr == GY_ARR_MONOCLE) for (k = 0; k < m; k++) CHECK(t2_req(out[k], a), "MONOCLE child %d is not the area", k);
                    if (arr != GY_ARR_MONOCLE) CHECK(sum <= (long long)a.w * a.h, "arr %d m %d: the rects cover more than the area", arr, m);
                    if (m == 1) CHECK(t2_req(out[0], a), "arr %d m 1: out[0] is not the area", arr);
                    for (j = 0; j < 2; j++) CHECK(dv[j].w >= 0 && dv[j].h >= 0, "a gap with a negative size");
                }
    LOG("5 exact tables; %d cases (5 arrangements x m 0..8, 16, 64 x mirror x nmaster 0..3 x mpm 100/550/900 x 5 areas x s 4, 9): inside, no overlap, pure, mirror = transpose; ", cases);
    return 1;
}

/* --- the layout goldens: 2..6 tiles get the pure function's rects --------------------------------------- */
static int t2_layout_row(char L, int arr) {
    int k;
    for (k = 2; k <= 6; k++) {
        gy__ir out[8], A;
        gy__lp lp;
        int p, i;
        if (!t2_flat(1920, 1200, k, L)) return 0;
        p = t2_root(); A = gy__tile_area(); lp = t2_lp(p);
        CHECK(gy__c.tn[p].arr == arr, "k %d: the root is arr %d", k, gy__c.tn[p].arr);
        CHECK(arr == GY_ARR_MONOCLE || t2_guard(arr, k, A, &lp), "k %d: the guard: a pure rect under the minimum", k);
        gy__lay_auto(arr, k, A, &lp, out, NULL);
        CHECK(!gy__c.tn[p].fb, "k %d: fell back", k);
        for (i = 0; i < k; i++) {
            char nm[2] = { (char)('A' + i), 0 };
            if (arr == GY_ARR_MONOCLE) { CHECK(i == 0 ? t2_req(t2_r(nm), A) : !gy__tn_shown(t2_leaf(nm)), "k %d: monocle shows %s wrongly", k, nm); continue; }
            CHECK(t2_req(t2_r(nm), out[i]), "k %d: %s at %d,%d,%d,%d, the pure rect %d,%d,%d,%d", k, nm, T2R(t2_r(nm)), T2R(out[i]));
        }
        if (arr == GY_ARR_MONOCLE) { char q[8]; sprintf(q, "1/%d", k); CHECK(t2_text_on(q), "k %d: no \"%s\" in the title", k, q); }
        T2_TREE("layout");
        CHECK(T2.app == 0, "the app got a tile key");
        if (!t2_net0("layout")) return 0;
    }
    return 1;
}
static int t_t2_master(void) { return t2_layout_row('M', GY_ARR_MASTER); }
static int t_t2_grid(void) { return t2_layout_row('G', GY_ARR_GRID); }
static int t_t2_spiral(void) { return t2_layout_row('P', GY_ARR_SPIRAL); }
static int t_t2_centred(void) { return t2_layout_row('C', GY_ARR_CENTRED); }
static int t_t2_monocle(void) { return t2_layout_row('O', GY_ARR_MONOCLE); }
static int t_t2_one(void) {                    /* one tile: no container, the whole tile area */
    gy__ir A;
    if (!t2_open(1920, 1200, "A", "gy2:v1:[A]")) return 0;
    A = gy__tile_area();
    CHECK(gy__c.tn[t2_root()].leaf && t2_req(t2_r("A"), A), "one tile: leaf %d, rect %d,%d,%d,%d", gy__c.tn[t2_root()].leaf, T2R(t2_r("A")));
    return 1;
}

/* --- t2_cycle: Alt+Shift+Period visits all nine in order and back; Alt+Shift+Comma backwards --------------------- */
static int t_t2_cycle(void) {
    static const int fw[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 0 }, bw[9] = { 8, 7, 6, 5, 4, 3, 2, 1, 0 };
    int i, p, a;
    char what[32];
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    t2_focus("A");
    p = t2_root();
    for (a = GY_ARR_MASTER; a <= GY_ARR_MONOCLE; a++) { gy__lp lp = t2_lp(p); CHECK(a == GY_ARR_MONOCLE || t2_guard(a, 4, gy__tile_area(), &lp), "the guard for arr %d", a); }
    for (i = 0; i < 9; i++) {
        t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
        sprintf(what, "forward %d", i);
        CHECK(gy__c.tn[t2_root()].arr == fw[i], "%s: arr %d, want %d", what, gy__c.tn[t2_root()].arr, fw[i]);
        if (fw[i] >= 4) CHECK(gy__c.tn[t2_root()].manual == 1, "%s: the cycle did not set manual", what);
        T2_TREE(what);
        if (!t2_round(what)) return 0;
        t2_focus("A");
    }
    for (i = 0; i < 9; i++) {
        t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA);
        sprintf(what, "back %d", i);
        CHECK(gy__c.tn[t2_root()].arr == bw[i], "%s: arr %d, want %d", what, gy__c.tn[t2_root()].arr, bw[i]);
        T2_TREE(what);
        if (!t2_round(what)) return 0;
        t2_focus("A");
    }
    for (i = 0; i < 5; i++) t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);   /* the golden: GRID */
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_GRID, "not GRID at the end");
    CHECK(T2.app == 0, "the app got %d tile keys", T2.app);
    if (!t2_net0("cycle")) return 0;
    LOG("forward 1..8, 0; back 8..1, 0; one key each, none to the app; manual 1; every step's line round trips with the same rects; ");
    return 1;
}
#endif

/* --- t2_cycle_default: the default build cycles H, V, TABBED, STACKED and carries a full build's container -- */
#define T2_O3 "gy2:v1:O0.250,0.250,0.250/1/0.550*3([A],[B],[C],[D])"
#define T2_O3_CLOSED "gy2:v1:O0.500,0.250/1/0.550*2([B],[C],[D])"
#define T2_O3_CLOSED_USER T2_O3_CLOSED "!A"      /* T5: A closed by the close key: its line names it in the closed list */
#ifndef GUICY_TILING_FULL
static int t_t2_cycle_default(void) {
    static const int fw[4] = { 1, 2, 3, 0 };
    char a[1024], b[1024], h[1024];
    int i, p;
    gy__ir hr[4];
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    t2_focus("A");
    for (i = 0; i < 4; i++) { t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == fw[i], "press %d: arr %d", i, gy__c.tn[t2_root()].arr); T2_TREE("cycle"); }
    for (i = 0; i < 4; i++) { char nm[2] = { (char)('A' + i), 0 }; hr[i] = t2_r(nm); }
    t2_save(h, sizeof h);
    if (!t2_flat(1540, 950, 4, 'M')) return 0;
    for (i = 0; i < 4; i++) { char nm[2] = { (char)('A' + i), 0 }; CHECK(t2_req(hr[i], t2_r(nm)), "M laid out as H: %s differs", nm); }
    t2_save(a, sizeof a);
    t2_focus("A");
    t2_tk(GY__TA_FLIP); t2_key(GY_MOD_ALT, GY_KEY_PLUS); t2_key(GY_MOD_ALT, GY_KEY_MINUS);
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b) && T2.app == 0, "Alt+Shift+F, Alt+= or Alt+- changed %s to %s (app %d)", a, b, T2.app);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    t2_save(b, sizeof b);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !strchr(b, '/'), "Alt+Shift+Period from M: arr %d, line %s", gy__c.tn[t2_root()].arr, b);
    if (!t2_flat(1540, 950, 4, 'M')) return 0;
    t2_focus("A");
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_STACKED, "Alt+Shift+Comma from M: arr %d, want 3", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_TABBED, "a second Alt+Shift+Comma: arr %d, want 2", gy__c.tn[t2_root()].arr);
    /* an edit in a carried container */
    if (!t2_open(1540, 950, "A;B;C;D", T2_O3)) return 0;
    p = t2_root();
    for (i = 0; i < 4; i++) { char nm[2] = { (char)('A' + i), 0 }; CHECK(gy__tn_shown(t2_leaf(nm)), "%s is not shown", nm); }
    t2_focus("A");
    CHECK(gy__c.tn[p].active == 3, "focusing A moved active to %d", gy__c.tn[p].active);
    t2_tk(GY__TA_CLOSE); t2_scene();
    T2_TREE("after Alt+Shift+X");
    CHECK(gy__c.tn[t2_root()].active == 2, "active %d after A closed, want 2", gy__c.tn[t2_root()].active);
    t2_save(a, sizeof a);
    CHECK(!strcmp(a, T2_O3_CLOSED_USER), "the line after A closed: %s, want %s", a, T2_O3_CLOSED_USER);
    CHECK(gy_tiles_load(a), "it did not load");
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b), "save, load, save: %s", b);
    LOG("H, V, TABBED, STACKED, H; M laid out as H, Alt+Shift+F / Alt+= / Alt+- eaten, Alt+Shift+Period to H, Alt+Shift+Comma to 3 then 2; T2_O3 with A closed is %s; ", T2_O3_CLOSED);
    return 1;
}
#endif

/* --- t2_mask: gy_tile_layouts skips what is left out; with one bit the key is the app's ------------------ */
static int t_t2_mask(void) {
    char a[1024], b[1024];
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    t2_focus("A");
    gy_tile_layouts(1u << GY_ARR_H | 1u << GY_ARR_V);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == GY_ARR_V, "mask H|V: the first press gave %d", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H, "mask H|V: the second press gave %d", gy__c.tn[t2_root()].arr);
    gy_tile_layouts(1u << GY_ARR_V);
    t2_save(a, sizeof a);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    t2_save(b, sizeof b);
    CHECK(T2.app == 1 && !strcmp(a, b), "one bit: the app got %d keys, the line %s -> %s", T2.app, a, b);
#ifdef GUICY_TILING_FULL
    T2.app = 0;
    gy_tile_layouts(1u << GY_ARR_H | 1u << GY_ARR_MASTER | 1u << GY_ARR_MONOCLE);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == GY_ARR_MASTER, "mask H|M|O: %d", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == GY_ARR_MONOCLE, "mask H|M|O: %d", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H, "mask H|M|O: %d", gy__c.tn[t2_root()].arr);
    CHECK(T2.app == 0, "the app got a key");
    LOG("H|V: 1, 0; one bit: the app's key; H|M|O: 4, 8, 0; ");
#else
    T2.app = 0;
    gy_tile_layouts(0x1F0u);                   /* only the full build's bits: none built here */
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    CHECK(T2.app == 1, "only full-build bits: the key did not reach the app");
    LOG("H|V: 1, 0; one bit: the app's key; only full-build bits: the app's key; ");
#endif
    return 1;
}

#ifdef GUICY_TILING_FULL
/* --- t2_master_keys ---------------------------------------------------------------------------------- */
static int t_t2_master_keys(void) {
    static const int up[9] = { 600, 650, 700, 750, 800, 850, 900, 900, 900 };
    int i, p;
    gy__ir out[8];
    gy__lp lp;
    char what[48];
    if (!t2_flat(1540, 950, 5, 'M')) return 0;
    p = t2_root();
    t2_focus("D"); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
    CHECK(!strcmp(t2_order(p), "DABCE"), "Alt+Enter on D: %s", t2_order(p));
    lp = t2_lp(p); gy__lay_auto(GY_ARR_MASTER, 5, gy__c.tn[p].body, &lp, out, NULL);
    CHECK(t2_req(t2_r("D"), out[0]) && t2_req(t2_r("A"), out[1]) && t2_req(t2_r("E"), out[4]), "D is not the master's rect");
    t2_focus("D"); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
    CHECK(!strcmp(t2_order(p), "ADBCE"), "Alt+Enter again: %s", t2_order(p));
    for (i = 0; i < 3; i++) { t2_key(GY_MOD_ALT, GY_KEY_PERIOD); CHECK(gy__c.tn[p].nmaster == i + 2, "Alt+Period %d: nmaster %d", i, gy__c.tn[p].nmaster); if (!t2_round("Alt+Period")) return 0; }
    for (i = 0; i < 5; i++) { t2_key(GY_MOD_ALT, GY_KEY_COMMA); CHECK(gy__c.tn[p].nmaster == (i < 4 ? 3 - i : 0), "Alt+Comma %d: nmaster %d", i, gy__c.tn[p].nmaster); if (!t2_round("Alt+Comma")) return 0; }
    lp = t2_lp(p); gy__lay_auto(GY_ARR_MASTER, 5, gy__c.tn[p].body, &lp, out, NULL);
    CHECK(out[0].w == gy__c.tn[p].body.w && t2_req(t2_r("A"), out[0]), "nmaster 0: not one column");
    t2_key(GY_MOD_ALT, GY_KEY_PERIOD);
    CHECK(gy__c.tn[p].nmaster == 1, "nmaster %d, want 1", gy__c.tn[p].nmaster);
    lp = t2_lp(p);
    lp.mpm = 900; gy__lay_auto(GY_ARR_MASTER, 5, gy__c.tn[p].body, &lp, out, NULL);
    CHECK(out[1].w < gy__c.rs.tile_w, "the stack at 900 is not under the minimum (%d)", out[1].w);
    lp.mpm = 100; gy__lay_auto(GY_ARR_MASTER, 5, gy__c.tn[p].body, &lp, out, NULL);
    CHECK(out[0].w < gy__c.rs.tile_w, "the master at 100 is not under the minimum (%d)", out[0].w);
    lp.mpm = 550; CHECK(t2_guard(GY_ARR_MASTER, 5, gy__c.tn[p].body, &lp), "at 550 a column is under the minimum");
    for (i = 0; i < 9; i++) {
        t2_key(GY_MOD_ALT, GY_KEY_PLUS);
        sprintf(what, "Alt+= %d", i);
        CHECK(gy__c.tn[p].mpm == up[i], "%s: mpm %d, want %d", what, gy__c.tn[p].mpm, up[i]);
        CHECK(gy__c.tn[p].fb == (up[i] == 900), "%s: fb %d at %d", what, gy__c.tn[p].fb, up[i]);
        T2_TREE(what);
        if (!t2_round(what)) return 0;
    }
    for (i = 0; i < 17; i++) {
        int want = gy__maxi(100, 850 - 50 * i);
        t2_key(GY_MOD_ALT, GY_KEY_MINUS);
        sprintf(what, "Alt+- %d", i);
        CHECK(gy__c.tn[p].mpm == want, "%s: mpm %d, want %d", what, gy__c.tn[p].mpm, want);
        if (want == 550) CHECK(!gy__c.tn[p].fb, "fell back at 550");
        if (want == 100) CHECK(gy__c.tn[p].fb, "no fallback at 100");
        T2_TREE(what);
        if (!t2_round(what)) return 0;
    }
    CHECK(gy_tile_master("A", -1, 0.573f) && gy__c.tn[p].mpm == 573, "gy_tile_master 0.573: %d", gy__c.tn[p].mpm);
    t2_scene(); t2_focus("A"); t2_key(GY_MOD_ALT, GY_KEY_MINUS);
    CHECK(gy__c.tn[p].mpm == 550, "573, Alt+-: %d", gy__c.tn[p].mpm);
    gy_tile_master("A", -1, 0.573f); t2_scene(); t2_key(GY_MOD_ALT, GY_KEY_PLUS);
    CHECK(gy__c.tn[p].mpm == 600, "573, Alt+=: %d", gy__c.tn[p].mpm);
    CHECK(gy_tile_arrange("A", GY_ARR_GRID), "to GRID");
    t2_scene();
    {   char a[1024], b[1024];
        t2_save(a, sizeof a); t2_key(GY_MOD_ALT, GY_KEY_PLUS); t2_save(b, sizeof b);
        CHECK(!strcmp(a, b), "Alt+= in GRID changed the line"); }
    CHECK(T2.app == 0, "the app got %d tile keys", T2.app);
    if (!t2_net0("master keys")) return 0;
    LOG("make-master DABCE, then ADBCE; nmaster 2,3,4 / 3,2,1,0,0 / 1; mpm 600..900 (fb at 900), 850..100 (fb at 100, not at 550); 573 snaps to 550 and 600; GRID eats Alt+=; every step round trips with the same rects; ");
    return 1;
}

/* --- t2_master_drag ---------------------------------------------------------------------------------- */
static int t2_gap(int p, int i, gy__ir *d) { gy__ir out[16], dv[2]; gy__lp lp = t2_lp(p); gy__lay_auto(gy__c.tn[p].arr, gy__free_count(p), gy__c.tn[p].body, &lp, out, dv); *d = dv[i]; return d->w > 0 && d->h > 0; }
static void t2_drag(int x0, int y0, int x1, int y1) {
    tick(500);
    gy_input_mouse(x0, y0); t2_scene();
    gy_input_button(0, 1); t2_scene();
    gy_input_mouse((x0 + x1) / 2, (y0 + y1) / 2); t2_scene();
    gy_input_mouse(x1, y1); t2_scene(); t2_scene();
    gy_input_button(0, 0); t2_scene();
    gy_input_mouse(-100, -100); frames(t2_scene, 2);
}
static int t2_pm(int mw, int F) { return gy__clampi((int)(((long long)mw * 1000 + F / 2) / F), 100, 900); }
static int t_t2_master_drag(void) {
    int p, s, h, F, pm0, k, mx, my;
    gy__ir d, R;
    for (k = 0; k < 2; k++) {                  /* MASTER, then MASTER mirrored (/f) */
        if (!t2_open(1920, 1200, "A;B;C", k ? "gy2:v1:M0.333,0.333/1/0.550/f([A],[B],[C])" : t2_flat_line(3, 'M', 0))) return 0;
        p = t2_root(); s = gy__c.rs.split; h = s / 2; R = gy__c.tn[p].body;
        CHECK(t2_gap(p, 0, &d), "no master gap");
        pm0 = gy__c.tn[p].mpm;
        mx = d.x + d.w / 2; my = d.y + d.h / 2;
        t2_drag(mx, my, mx, my);
        CHECK(abs(gy__c.tn[p].mpm - pm0) <= 1, "a press and release on the gap: %d -> %d", pm0, gy__c.tn[p].mpm);
        F = gy__maxi(1, (k ? R.h : R.w) - s);
        if (!k) t2_drag(mx, my, R.x + h + 300, my); else t2_drag(mx, my, mx, R.y + h + 300);
        CHECK(gy__c.tn[p].mpm == t2_pm(300, F), "drag to mw 300: mpm %d, want %d", gy__c.tn[p].mpm, t2_pm(300, F));
        CHECK((k ? t2_r("A").h : t2_r("A").w) == GY__PM(F, gy__c.tn[p].mpm), "the master column is %d, want %d", k ? t2_r("A").h : t2_r("A").w, GY__PM(F, gy__c.tn[p].mpm));
        if (!t2_round("drag")) return 0;
        CHECK(t2_gap(p, 0, &d), "no gap");
        mx = d.x + d.w / 2; my = d.y + d.h / 2;
        if (!k) t2_drag(mx, my, R.x - 50, my); else t2_drag(mx, my, mx, R.y - 50);
        CHECK(gy__c.tn[p].mpm == 100, "past the start: %d", gy__c.tn[p].mpm);
        CHECK(t2_gap(p, 0, &d), "no gap");
        mx = d.x + d.w / 2; my = d.y + d.h / 2;
        if (!k) t2_drag(mx, my, R.x + R.w + 50, my); else t2_drag(mx, my, mx, R.y + R.h + 50);
        CHECK(gy__c.tn[p].mpm == 900, "past the end: %d", gy__c.tn[p].mpm);
        CHECK(t2_gap(p, 0, &d), "no gap at 900");
        mx = d.x + d.w / 2; my = d.y + d.h / 2;
        gy_input_mouse(mx, my); t2_scene();
        gy_input_button(0, 1); t2_scene(); gy_input_button(0, 0); t2_scene();
        gy_input_button(0, 1); t2_scene(); gy_input_button(0, 0); t2_scene();
        gy_input_mouse(-100, -100); frames(t2_scene, 2);
        CHECK(gy__c.tn[p].mpm == 550, "a double-click gave %d", gy__c.tn[p].mpm);
        if (!k) {                              /* off the 50 grid, then Alt+-: the multiple of 50 below */
            int un = gy_layout_undo_count(), want;
            CHECK(t2_gap(p, 0, &d), "no gap"); mx = d.x + d.w / 2; my = d.y + d.h / 2;
            t2_drag(mx, my, R.x + h + 777, my);
            CHECK(gy__c.tn[p].mpm % 50 != 0, "the drag landed on the grid (%d)", gy__c.tn[p].mpm);
            CHECK(gy_layout_undo_count() == un + 1, "a drag is not one undo step (%d -> %d)", un, gy_layout_undo_count());
            want = ((gy__c.tn[p].mpm + 49) / 50 - 1) * 50;
            t2_focus("A"); t2_key(GY_MOD_ALT, GY_KEY_MINUS);
            CHECK(gy__c.tn[p].mpm == want, "Alt+- after the drag: %d, want %d", gy__c.tn[p].mpm, want);
            CHECK(gy_layout_undo() && gy_layout_undo() && gy__c.tn[t2_root()].mpm == 550, "two undos: mpm %d, want 550", gy__c.tn[t2_root()].mpm);
            t2_scene();
        }
    }
    /* CENTRED: either gap, the same formula */
    if (!t2_flat(1920, 1200, 5, 'C')) return 0;
    p = t2_root(); s = gy__c.rs.split; R = gy__c.tn[p].body; F = gy__maxi(1, R.w - 2 * s);
    CHECK(t2_gap(p, 1, &d), "no right gap");
    t2_drag(d.x + d.w / 2, d.y + d.h / 2, R.x + R.w / 2 + 250, d.y + d.h / 2);
    CHECK(gy__c.tn[p].mpm == t2_pm(2 * 250 - s, F), "the right gap to +250: %d, want %d", gy__c.tn[p].mpm, t2_pm(2 * 250 - s, F));
    pm0 = gy__c.tn[p].mpm;
    gy__c.tn[p].mpm = 550; gy__c.tgen++; frames(t2_scene, 2);
    CHECK(t2_gap(p, 0, &d), "no left gap");
    t2_drag(d.x + d.w / 2, d.y + d.h / 2, R.x + R.w / 2 - 250, d.y + d.h / 2);
    CHECK(gy__c.tn[p].mpm == pm0, "the left gap to -250: %d, want %d", gy__c.tn[p].mpm, pm0);
    /* SPIRAL: its first cut */
    if (!t2_flat(1920, 1200, 4, 'P')) return 0;
    p = t2_root(); R = gy__c.tn[p].body; h = gy__c.rs.split / 2; F = gy__maxi(1, R.w - gy__c.rs.split);
    CHECK(t2_gap(p, 0, &d), "no spiral gap");
    t2_drag(d.x + d.w / 2, d.y + d.h / 2, R.x + h + 400, d.y + d.h / 2);
    CHECK(gy__c.tn[p].mpm == t2_pm(400, F), "the spiral's cut: %d, want %d", gy__c.tn[p].mpm, t2_pm(400, F));
    /* with Side pinned: the gap's free part starts after Side, Side never moves */
    if (!t2_side(1920, 1200, 3, 'M')) return 0;
    {   gy__ir s0 = t2_r("Side");
        p = t2_root(); R = gy__c.tn[p].body; h = gy__c.rs.split / 2; F = gy__maxi(1, R.w - gy__c.rs.split);
        CHECK(R.x == s0.x + s0.w + gy__c.rs.split, "the free part does not start after Side");
        CHECK(t2_gap(p, 0, &d), "no gap beside Side");
        t2_drag(d.x + d.w / 2, d.y + d.h / 2, R.x + h + 300, d.y + d.h / 2);
        CHECK(gy__c.tn[p].mpm == t2_pm(300, F) && t2_req(s0, t2_r("Side")), "beside Side: mpm %d (want %d), Side %d,%d,%d,%d", gy__c.tn[p].mpm, t2_pm(300, F), T2R(t2_r("Side"))); }
    LOG("MASTER and mirrored: press and release keeps mpm, mw 300, the ends 100 / 900, a double-click 550, a drag is one undo step and Alt+- snaps; CENTRED both gaps; SPIRAL's cut; Side never moves; ");
    return 1;
}

/* --- t2_flip ------------------------------------------------------------------------------------------ */
static int t_t2_flip(void) {
    uint64_t h0;
    gy__ir a0 = { 0, 0, 0, 0 }, out[4];
    gy__lp lp;
    int p;
    if (!t2_flat(1540, 950, 3, 'M')) return 0;
    h0 = frame_hash(); a0 = t2_r("A"); p = t2_root();
    t2_focus("A"); t2_tk(GY__TA_FLIP);
    lp = t2_lp(p);
    CHECK(gy__c.tn[p].mirror == 1, "Alt+Shift+F did not mirror");
    gy__lay_auto(GY_ARR_MASTER, 3, gy__c.tn[p].body, &lp, out, NULL);
    CHECK(t2_req(t2_r("A"), out[0]) && out[0].w == gy__c.tn[p].body.w, "mirrored: the master is not on top");
    t2_tk(GY__TA_FLIP); gy_input_mouse(-100, -100); frames(t2_scene, 2);
    gy_tile_focus("B"); frames(t2_scene, 2); gy_tile_focus("A"); frames(t2_scene, 2);
    CHECK(gy__c.tn[p].mirror == 0 && t2_req(t2_r("A"), a0), "Alt+Shift+F again: not back");
    (void)h0;
    LOG("Alt+Shift+F: master on top; again: back; ");
    return 1;
}

/* --- t2_locked: locked tiles keep their place and size in every layout, at every size and scale ----------- */
static int t2_side_ok(const char *what) {
    gy__ir A = gy__tile_area(), s = t2_r("Side"), fr;
    int Tw = (int)(200 * gy__c.scale * gy__c.giveway + 0.5f);
    CHECK(s.x == A.x && s.y == A.y && s.w == Tw && s.h == A.h, "%s: Side at %d,%d,%d,%d, want %d,%d,%d,%d", what, T2R(s), A.x, A.y, Tw, A.h);
    fr = (gy__ir){ A.x + Tw + gy__c.rs.split, A.y, A.w - Tw - gy__c.rs.split, A.h };
    CHECK(gy__c.tn[t2_root()].fb || t2_req(gy__c.tn[t2_root()].body, fr), "%s: the free part is %d,%d,%d,%d, want %d,%d,%d,%d", what, T2R(gy__c.tn[t2_root()].body), T2R(fr));
    return 1;
}
static int t_t2_locked(void) {
    static const int sizes[9][2] = { { 900, 500 }, { 1540, 950 }, { 900, 500 }, { 1540, 950 }, { 900, 500 }, { 1540, 950 }, { 700, 400 }, { 700, 400 }, { 700, 400 } };
    static const float scs[9] = { 1, 1, 1.5f, 1.5f, 2, 2, 1, 1.5f, 2 };
    static const int from_m[5] = { 5, 6, 7, 8, 4 }, root6[6] = { 4, 5, 6, 7, 8, 0 };
    int i, j, p;
    char a[1024], b[1024], what[64];
    for (i = 0; i < 9; i++) {                  /* (a), and (b): 700 x 400 at 2 */
        int w = sizes[i][0], h = sizes[i][1];
        float sc = scs[i];
        if (!t2_side_s(w, h, sc, 4, 'M')) return 0;
        p = t2_root();
        CHECK(t2_parent("Side") == p && gy__c.tn[p].arr == GY_ARR_MASTER, "the tree: Side's parent %d, root %d arr %d", t2_parent("Side"), p, gy__c.tn[p].arr);
        t2_focus("A");
        sprintf(what, "%dx%d at %.1f", w, h, (double)sc);
        if (!t2_side_ok(what)) return 0;
        for (j = 0; j < 5; j++) {
            t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            CHECK(gy__c.tn[t2_root()].arr == from_m[j], "%s: press %d gave %d, want %d", what, j, gy__c.tn[t2_root()].arr, from_m[j]);
            if (!t2_side_ok(what)) return 0;
            T2_TREE(what);
        }
        if (i == 8) CHECK(t2_zoom() < 1 || gy__c.giveway < 1, "700 x 400 at 2: no zoom and no give-way");
    }
    /* (c) the root wrapper H(Side, H(Main, Log)) cycled with Side focused */
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
    memset(&T2, 0, sizeof T2); t2_names("Side;Main;Log");
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
    gy_input_mouse(-100, -100); frames(t2_scene, 3);
    {   gy__ir s0 = t2_r("Side");
        t2_focus("Side");
        for (j = 0; j < 6; j++) {
            t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            CHECK(gy__c.tn[t2_root()].arr == root6[j], "(c) press %d gave %d, want %d", j, gy__c.tn[t2_root()].arr, root6[j]);
            CHECK(t2_req(s0, t2_r("Side")), "(c) press %d moved Side", j);
            T2_TREE("(c)");
        } }
    /* (d) a MOVE-only Pad, its rule made after the load: first child allowed, second child refused */
    for (j = 0; j < 2; j++) {
        if (!t2_open(1540, 950, "Pad;A;B", j ? "gy2:v1:H0.333,0.333([A],[Pad],[B])" : "gy2:v1:H0.333,0.333([Pad],[A],[B])")) return 0;
        gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_MOVE }); frames(t2_scene, 2);
        CHECK(t2_parent("Pad") == t2_root() && gy__c.tn[t2_root()].nkids == 3, "(d) the tree shape");
        {   gy__ir p0 = t2_r("Pad");
            t2_focus("A"); t2_save(a, sizeof a); gy__c.lock_msg[0] = 0;
            t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            if (!j) CHECK(gy__c.tn[t2_root()].arr == GY_ARR_MASTER && t2_req(p0, t2_r("Pad")), "(d) Pad first: arr %d, Pad %d,%d,%d,%d (was %d,%d,%d,%d)", gy__c.tn[t2_root()].arr, T2R(t2_r("Pad")), T2R(p0));
            else { t2_save(b, sizeof b); CHECK(!strcmp(a, b) && gy__c.tn[t2_root()].arr == GY_ARR_H && !strcmp(gy__c.lock_msg, "Locked: Pad"), "(d) Pad second: arr %d, note \"%s\"", gy__c.tn[t2_root()].arr, gy__c.lock_msg); } }
    }
    /* (e) Alt+Enter with Side focused: refused; make-master past a pinned child */
    if (!t2_side(1540, 950, 4, 'M')) return 0;
    t2_focus("Side"); t2_save(a, sizeof a); gy__c.lock_msg[0] = 0;
    t2_key(GY_MOD_ALT, GY_KEY_ENTER); t2_save(b, sizeof b);
    CHECK(!strcmp(a, b) && !strcmp(gy__c.lock_msg, "Locked: Side"), "(e) Alt+Enter on Side: \"%s\"", gy__c.lock_msg);
    T2.n = 6; strcpy(T2.names[5], "E");
    gy_tile_focus("A"); gy_tile_open("E"); frames(t2_scene, 2);
    p = t2_root();
    CHECK(!strcmp(t2_order(p), "ABCDSE"), "(e) E opened: %s", t2_order(p));
    {   unsigned char p0[64], p1[64];
        gy__ir s0 = t2_r("Side");
        int d0 = gy__tn_path(t2_leaf("Side"), p0, 64), d1;
        char sh0[1024], sh1[1024], *q;
        t2_save(sh0, sizeof sh0); q = strchr(sh0, '/'); if (q) *q = 0;
        t2_focus("E"); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
        CHECK(!strcmp(t2_order(p), "EABCSD"), "(e) Alt+Enter on E: %s", t2_order(p));
        d1 = gy__tn_path(t2_leaf("Side"), p1, 64);
        t2_save(sh1, sizeof sh1); q = strchr(sh1, '/'); if (q) *q = 0;
        CHECK(d0 == d1 && !memcmp(p0, p1, (size_t)d0) && t2_req(s0, t2_r("Side")) && !strcmp(sh0, sh1), "(e) Side's path, rect or the shares changed");
        t2_focus("E"); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
        CHECK(!strcmp(t2_order(p), "AEBCSD") && t2_req(s0, t2_r("Side")), "(e) Alt+Enter again: %s", t2_order(p)); }
    /* (f) a SIZE sibling: Pad (MOVE) and Fix (SIZE 200) keep their H rects in MASTER, both orders */
    for (j = 0; j < 4; j++) {
        int w = j & 1 ? 900 : 1540, h = j & 1 ? 500 : 950;
        gy__ir rp, rf;
        if (!t2_open_s(w, h, j & 2 ? 1.5f : 1, "Pad;Fix;A;B", "gy2:v1:H0.300,0.300,0.200([Pad],[Fix],[A],[B])")) return 0;
        gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_MOVE }); gy_tile_rule("Fix", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE });
        gy_tile_focus("A"); frames(t2_scene, 8);   /* the zoom settles (at 900 x 500 x 1.5 L1's own zoom swings 80 / 85 % every frame: compared at the same parity) */
        rp = t2_r("Pad"); rf = t2_r("Fix");
        CHECK(rf.w == (int)(200 * gy__c.scale * gy__c.giveway + 0.5f) && rp.x < rf.x, "(f) H: Fix %d px", rf.w);
        {   float z0 = t2_zoom(), g0 = gy__c.giveway; frames(t2_scene, 4);
            CHECK(t2_req(rp, t2_r("Pad")) && t2_req(rf, t2_r("Fix")), "(f) %dx%d: four quiet frames moved Pad or Fix (zoom %.3f -> %.3f, give-way %.3f -> %.3f)", w, h, (double)z0, (double)t2_zoom(), (double)g0, (double)gy__c.giveway); }
        {   int zoomed = t2_zoom() < 1 || gy__c.giveway < 1;   /* zoomed: H to MASTER changes the need, so the gate refuses it (2.4) */
            t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            CHECK(gy__c.tn[t2_root()].arr == (zoomed ? GY_ARR_H : GY_ARR_MASTER) && t2_req(rp, t2_r("Pad")) && t2_req(rf, t2_r("Fix")), "(f) %dx%d (zoomed %d): arr %d, Pad %d,%d,%d,%d (was %d,%d,%d,%d), Fix %d,%d,%d,%d (was %d,%d,%d,%d)",
                  w, h, zoomed, gy__c.tn[t2_root()].arr, T2R(t2_r("Pad")), T2R(rp), T2R(t2_r("Fix")), T2R(rf)); }
    }
    /* (g) SIZE-only by place: Fix as the second child refuses every automatic arrangement */
    if (!t2_open(1540, 950, "Fix;A;B", "gy2:v1:H0.333,0.333([A],[Fix],[B])")) return 0;
    gy_tile_rule("Fix", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE }); frames(t2_scene, 2);
    t2_focus("A"); gy__c.lock_msg[0] = 0;
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !strcmp(gy__c.lock_msg, "Locked: Fix"), "(g) arr %d, note \"%s\"", gy__c.tn[t2_root()].arr, gy__c.lock_msg);
    /* the golden: MASTER with Side at 1540 x 950 */
    if (!t2_side(1540, 950, 4, 'M')) return 0;
    if (!t2_net0("locked")) return 0;
    LOG("(a) 5 sizes x scales: cycle 5,6,7,8,4, Side fixed; (b) 700 x 400 at 2 zoomed, the same; "); LOG("(c) the root wrapper 4..8, 0; (d) Pad first allowed, second Locked: Pad; (e) Side refused, make-master past Side; (f) Pad and Fix keep their H rects; (g) Locked: Fix; ");
    return 1;
}

/* --- t2_locked_fuzz: no sequence of user events moves a pinned tile or breaks the tree ------------------- */
static unsigned t2_rng;
static unsigned t2_rand(void) { t2_rng = t2_rng * 1103515245u + 12345u; return t2_rng >> 16; }
static int t_t2_locked_fuzz(void) {
    static const int keys[][2] = { { GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD }, { GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA }, { GY_MOD_ALT, GY_KEY_ENTER }, { GY_MOD_ALT, GY_KEY_PERIOD },
        { GY_MOD_ALT, GY_KEY_COMMA }, { GY_MOD_ALT, GY_KEY_PLUS }, { GY_MOD_ALT, GY_KEY_MINUS }, { -1, GY__TA_FLIP }, { -1, GY__TA_TAB }, { GY_MOD_ALT, GY_KEY_LEFT },   /* -1: a binding */
        { GY_MOD_ALT, GY_KEY_RIGHT }, { GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_LEFT }, { GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_UP } };
    static const int ws[6][2] = { { 1540, 950 }, { 1200, 800 }, { 900, 500 }, { 700, 400 }, { 480, 300 }, { 560, 360 } };
    static const float scs[3] = { 1, 1.5f, 2 };
    static char a[4096], b[4096];
    unsigned char p0[64], p1[64];
    int seed, i, bad = 0, ev = 0, opened = 4, nfb = 0, nzoom = 0, renorm = 0;
    unsigned seed0 = fz_begin("t2_locked_fuzz", 7000u);
    for (seed = 0; seed < 4 && !bad; seed++) {
        t2_rng = seed0 + (unsigned)seed;
        g_fz_seed = t2_rng;
        if (!t2_side(1540, 950, 4, 'M')) return 0;
        T2.n = 13; for (i = 4; i < 12; i++) { sprintf(T2.names[i + 1], "%c", 'E' + i - 4); T2.off[i + 1] = 1; }   /* E..L may open */
        opened = 4;
        for (i = 0; i < QN(10000) / 4 && !bad; i++, ev++) {
            unsigned r;
            int d0, d1, user = 1, leaves0 = 0, leaves1 = 0, n, e, free = 0;
            FZ_AT(i);
            r = t2_rand() % 100;
            for (n = 0; n < GY__TNODES; n++) leaves0 += gy__c.tn[n].used && gy__c.tn[n].leaf;
            d0 = gy__tn_path(t2_leaf("Side"), p0, 64);
            for (n = 0; n < T2.n; n++) if (strcmp(T2.names[n], "Side") && t2_leaf(T2.names[n]) >= 0) free++;
            if (r < 55) {                      /* a tile key on a random tile */
                int k = (int)(t2_rand() % (sizeof keys / sizeof keys[0]));
                gy_tile_focus(T2.names[t2_rand() % 5]); t2_scene();
                if (keys[k][0] < 0) t2_tk(keys[k][1]); else t2_key(keys[k][0], keys[k][1]);
            } else if (r < 63) {               /* close a free tile, never the last free one */
                if (free > 1) { int k = (int)(t2_rand() % (unsigned)T2.n); if (strcmp(T2.names[k], "Side") && t2_leaf(T2.names[k]) >= 0) { t2_focus(T2.names[k]); t2_tk(GY__TA_CLOSE); } }
                else { user = 0; goto open_one; }
            } else if (r < 70) {               /* open one (code) */
                user = 0;
            open_one:
                {   int k, tries;
                    for (tries = 0, k = (int)(t2_rand() % (unsigned)T2.n); tries < T2.n; tries++, k = (k + 1) % T2.n)
                        if (strcmp(T2.names[k], "Side") && t2_leaf(T2.names[k]) < 0 && free < 8) { gy_tile_focus(T2.names[0]); T2.off[k] = 0; gy_tile_open(T2.names[k]); break; }
                    frames(t2_scene, 2); }
            } else if (r < 80) {               /* a master-gap drag */
                gy__ir d;
                int p = t2_root();
                if (p >= 0 && !gy__c.tn[p].leaf && gy__c.tn[p].arr >= 4 && t2_gap(p, 0, &d)) t2_drag(d.x + d.w / 2, d.y + d.h / 2, d.x + (int)(t2_rand() % 600) - 300, d.y + d.h / 2);
            } else if (r < 92) {               /* a window size and a scale (code) */
                int k = (int)(t2_rand() % 6);
                user = 0;
                gy_offscreen(ws[k][0], ws[k][1]); gy_scale_set(scs[t2_rand() % 3]); frames(t2_scene, 3);
            } else {                           /* Alt+Shift+T and a pick */
                t2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'T');
                if (gy__more_is_open()) { int k = (int)(t2_rand() % 4); while (k--) t2_key(0, GY_KEY_DOWN); t2_key(0, t2_rand() & 1 ? GY_KEY_ENTER : GY_KEY_ESC); }
            }
            t2_scene();
            if ((e = gy__tn_check())) { t2_save(a, sizeof a); LOG("event %d (r %u): gy__tn_check %d, %s; ", ev, r, e, a); bad = 1; break; }
            if (gy__test_focus_net) { LOG("event %d (r %u): the focus net fired; ", ev, r); bad = 1; break; }
            if (t2_zoom() < 1 || gy__c.giveway < 1) nzoom++;
            if (!gy__c.tn[t2_root()].leaf && gy__c.tn[t2_root()].fb) nfb++;
            {   gy__ir A = gy__tile_area(), s = t2_r("Side");
                int Tw = (int)(200 * gy__c.scale * gy__c.giveway + 0.5f);
                if (gy__c.tn[t2_root()].leaf || t2_parent("Side") != t2_root()) {
                    if (gy__c.tn[t2_root()].arr < 4 && !gy__c.tn[t2_root()].leaf) {}   /* the root went H or V: Side is a child of an H or V root */
                    else { t2_save(a, sizeof a); LOG("event %d: Side is not a child of the root: %s; ", ev, a); bad = 1; break; }
                }
                if (gy__c.tn[t2_root()].arr >= 4 && !(s.x == A.x && s.y == A.y && s.w == Tw && s.h == A.h)) {
                    t2_save(a, sizeof a); LOG("event %d (r %u): Side at %d,%d,%d,%d, want %d,%d,%d,%d (%s); ", ev, r, T2R(s), A.x, A.y, Tw, A.h, a); bad = 1; break; }
            }
            for (n = 0; n < GY__TNODES; n++) leaves1 += gy__c.tn[n].used && gy__c.tn[n].leaf;
            d1 = gy__tn_path(t2_leaf("Side"), p1, 64);
            if (user && d0 >= 0 && d1 >= 0 && (d1 != d0 || memcmp(p0, p1, (size_t)d0))) {
                int k, ok = leaves1 < leaves0 && d1 <= d0;
                for (k = 0; ok && k < d1; k++) if (p1[k] > p0[k + d0 - d1]) ok = 0;
                if (!ok) { LOG("event %d (r %u): Side's path changed by the user; ", ev, r); bad = 1; break; }
            }
            {   gy__psnap s1;                  /* the gate's restored copy equals a fresh layout */
                int n2;
                gy__pin_snap(&s1);
                gy__tlayout(gy__c.troot, gy__tile_area());
                for (n2 = 0; n2 < GY__TNODES; n2++) if (gy__c.tn[n2].used && (!t2_req(s1.r[n2], gy__c.tn[n2].r) || !t2_req(s1.body[n2], gy__c.tn[n2].body) || s1.fb[n2] != gy__c.tn[n2].fb)) break;
                if (n2 < GY__TNODES) { LOG("event %d: node %d differs between two layouts; ", ev, n2); bad = 1; break; }
                (void)gy__may_arrange(t2_root(), gy__c.tn[t2_root()].leaf ? 0 : gy__c.tn[t2_root()].arr == GY_ARR_GRID ? GY_ARR_MASTER : GY_ARR_GRID, 0, 1, 550, -1, 0);
                for (n2 = 0; n2 < GY__TNODES; n2++) if (gy__c.tn[n2].used && (!t2_req(s1.r[n2], gy__c.tn[n2].r) || s1.fb[n2] != gy__c.tn[n2].fb)) break;
                if (n2 < GY__TNODES && !gy__c.tn[t2_root()].leaf) { LOG("event %d: the gate's restore left node %d changed; ", ev, n2); bad = 1; break; }
            }
            if (i % 10 == 0) {                 /* the line round trips (the focus kept: the shown free child follows it) */
                char fn[64];
                int f = gy__c.tfocus;
                strcpy(fn, f >= 0 ? gy__c.tl[gy__c.tn[f].tabs[gy__c.tn[f].active]].name : "A");
                int last = gy__tn_kid(t2_root(), gy__c.tn[t2_root()].nkids - 1) == t2_leaf("Side") && gy__c.tn[t2_root()].nkids > 2;   /* with one free tile
                                                  the loader's re-place of Side meets a lone leaf and splits it (G2): an H line */
                gy__ir s0 = t2_r("Side");
                t2_save(a, sizeof a);
                if (!gy_tiles_load(a)) { LOG("event %d: the saved line did not load: %s; ", ev, a); bad = 1; break; }
                gy_tile_focus(fn); t2_scene(); t2_save(b, sizeof b);
                if (!last && strcmp(a, b)) {   /* Side not last: the loader places it again at the end once (locks are never read from a line) */
                    renorm++; s0 = t2_r("Side");
                    strcpy(a, b);
                    if (!gy_tiles_load(a)) { LOG("event %d: the saved line did not load: %s; ", ev, a); bad = 1; break; }
                    gy_tile_focus(fn); t2_scene(); t2_save(b, sizeof b);
                }
                if (strcmp(a, b)) { LOG("event %d: save, load, save differs: %s / %s; ", ev, a, b); bad = 1; break; }
                if (!t2_req(s0, t2_r("Side"))) { LOG("event %d: a reload moved Side; ", ev); bad = 1; break; }
            }
        }
    }
    if (bad) return 0;
    CHECK(nfb > 0 && nzoom > 0, "the run never fell back (%d) or zoomed (%d)", nfb, nzoom);
    LOG("%d events from 4 seeds: Side always 200 DIPs x k at the left of an automatic root, gy__tn_check 0, the net 0, its path kept; ", ev);
    LOG("the gate's copy = a fresh layout, the line round trips (%d times Side was placed last again first); %d frames in the fallback, %d zoomed; ", renorm, nfb, nzoom);
    (void)opened;
    return 1;
}

/* --- t2_fallback: a small window falls back to tabs and comes back exactly -------------------------------- */
static int t2_strip_tab(int n, int i, int *x, int *y) {   /* the strip's tab i (by its label text) */
    const gy_test_text *tx;
    int k, cnt = gy_test_texts(&tx), j = gy__free_at(n, i), l = gy__first_leaf(gy__tn_kid(n, j));
    gy__ir b = gy__c.tn[n].body;
    const char *nm = gy__c.tl[gy__c.tn[l].tabs[0]].name;
    for (k = 0; k < cnt; k++) if (!strcmp(tx[k].s, nm) && (int)tx[k].r.y < b.y && (int)tx[k].r.y >= b.y - gy__c.rs.title) { *x = (int)(tx[k].r.x + tx[k].r.w / 2); *y = (int)(tx[k].r.y + tx[k].r.h / 2); return 1; }
    return 0;
}
static int t_t2_fallback(void) {
    char a[1024], b[1024];
    uint64_t p1;
    int p, x, y, k;
    if (!t2_flat(1920, 1200, 6, 'M')) return 0;
    {   gy__lp lp = t2_lp(t2_root()); CHECK(t2_guard(GY_ARR_MASTER, 6, gy__tile_area(), &lp), "the guard"); }
    p1 = frame_hash(); t2_save(a, sizeof a);
    gy_offscreen(320, 220); frames(t2_scene, 3);
    p = t2_root();
    CHECK(t2_zoom() >= 1 && gy__c.tn[p].fb == 1 && gy__tiles_short() == 0, "320 x 220: zoom %.2f, fb %d, short %d", (double)t2_zoom(), gy__c.tn[p].fb, gy__tiles_short());
    for (k = 0; k < 6; k++) { char nm[2] = { (char)('A' + k), 0 }; CHECK(gy__tn_shown(t2_leaf(nm)) == (k == gy__act_free(p)), "%s shown %d", nm, gy__tn_shown(t2_leaf(nm))); }
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b), "the fallback changed the line");
    T2_TREE("the fallback");
    gy_offscreen(1920, 1200); frames(t2_scene, 3);
    CHECK(frame_hash() == p1, "back at 1920 x 1200 the picture differs");
    /* pinned: Side stays shown, the strip lists the free children only */
    for (k = 0; k < 2; k++) {
        if (!k) { if (!t2_side(1540, 950, 6, 'M')) return 0; }
        else {
            if (!t2_open(1540, 950, "A;B;C;D;E;F;Side", "gy2:v1:M0.143,0.143,0.143,0.143,0.143,0.143/1/0.550([Side],[A],[B],[C],[D],[E],[F])")) return 0;
            gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_NONE, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE }); frames(t2_scene, 2);
        }
        gy_offscreen(480, 260); frames(t2_scene, 3);
        p = t2_root();
        CHECK(gy__c.tn[p].fb == 1 && gy__tn_shown(t2_leaf("Side")) && t2_zoom() >= 1, "480 x 260: fb %d, Side shown %d, zoom %.2f", gy__c.tn[p].fb, gy__tn_shown(t2_leaf("Side")), (double)t2_zoom());
        {   gy__ir A = gy__tile_area(); CHECK(t2_req(t2_r("Side"), ((gy__ir){ A.x, A.y, 200, A.h })), "Side at %d,%d,%d,%d", T2R(t2_r("Side"))); }
        CHECK(gy__hn(p) == 6, "the strip has %d tabs", gy__hn(p));
        t2_focus("A");
        CHECK(t2_strip_tab(p, 3, &x, &y), "no tab D on the strip");
        click_at(t2_scene, x, y); gy_input_mouse(-100, -100); frames(t2_scene, 2);
        CHECK(gy__c.tn[p].active == (k ? 4 : 3) && gy__tn_shown(t2_leaf("D")) && gy__c.tfocus == t2_leaf("D"), "(%s) the click on D: active %d, D shown %d", k ? "Side first" : "Side last", gy__c.tn[p].active, gy__tn_shown(t2_leaf("D")));
        t2_save(a, sizeof a);
        CHECK(strstr(a, k ? "*4(" : "*3("), "the saved * is not %s: %s", k ? "*4" : "*3", a);
        T2_TREE("the strip");
    }
    /* the focus on a non-first free child */
    if (!t2_flat(1920, 1200, 6, 'M')) return 0;
    gy_tile_focus("C"); t2_scene();
    p = t2_root();
    t2_save(a, sizeof a);
    CHECK(gy__c.tn[p].active == 2 && strstr(a, "*2("), "focus C: active %d, %s", gy__c.tn[p].active, a);
    gy_offscreen(320, 220); frames(t2_scene, 3);
    CHECK(gy__tn_shown(t2_leaf("C")) && gy__c.tfocus == t2_leaf("C"), "320 x 220: C shown %d, focused %d", gy__tn_shown(t2_leaf("C")), gy__c.tfocus == t2_leaf("C"));
    T2_TREE("focus C");
    t2_tk(GY__TA_ZOOM);
    gy_offscreen(1920, 1200); frames(t2_scene, 2); gy_offscreen(320, 220); frames(t2_scene, 2);
    CHECK(gy__c.tzoom == t2_leaf("C") && gy__tn_shown(gy__c.tzoom), "the zoom did not stay on C");
    /* other ways in: gy_tile_arrange to MONOCLE, Alt+Shift+Period from CENTRED, a count rule */
    for (k = 0; k < 3; k++) {
        if (k == 2) {
            gy_shutdown(); if (!open_at(1920, 1200)) return 0; gy_scale_set(1);
            memset(&T2, 0, sizeof T2); t2_names(t2_csv(6, 0));
            {   gy_count_rule cr = { 6, GY_ARR_MONOCLE }; CHECK(gy_tile_count_rules("A", &cr, 1), "the rule"); }
            CHECK(gy_tiles_load(t2_flat_line(6, 'M', 0)), "load");
            gy_tile_focus("C");
            frames(t2_scene, 2);
        } else {
            if (!t2_flat(1920, 1200, 6, k ? 'C' : 'M')) return 0;
            gy_tile_focus("C"); t2_scene();
            if (!k) gy_tile_arrange("A", GY_ARR_MONOCLE); else t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            t2_scene();
        }
        CHECK(gy__c.tn[t2_root()].arr == GY_ARR_MONOCLE && gy__tn_shown(t2_leaf("C")) && gy__c.tfocus == t2_leaf("C"), "way %d: arr %d, C shown %d", k, gy__c.tn[t2_root()].arr, gy__tn_shown(t2_leaf("C")));
        T2_TREE("way in");
    }
    /* the cycle into a fallback: at 480 x 500 every arrangement of 6 but MONOCLE falls back (at 800 x 500 GRID fits) */
    if (!t2_flat(480, 500, 6, 'M')) return 0;
    gy_tile_arrange("A", GY_ARR_TABBED); gy_tile_focus("C"); frames(t2_scene, 2);
    {   static const int want[7] = { 3, 4, 5, 6, 7, 8, 2 };
        gy__lp lp = t2_lp(t2_root());
        for (k = GY_ARR_MASTER; k <= GY_ARR_CENTRED; k++) CHECK(!t2_guard(k, 6, gy__tile_area(), &lp), "480 x 500: arr %d does not fall back", k);
        for (k = 0; k < 7; k++) {
            t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
            CHECK(gy__c.tn[t2_root()].arr == want[k] && gy__tn_shown(t2_leaf("C")) && gy__c.tfocus == t2_leaf("C"), "cycle step %d: arr %d (want %d), C shown %d", k, gy__c.tn[t2_root()].arr, want[k], gy__tn_shown(t2_leaf("C")));
            T2_TREE("cycle into the fallback");
        } }
    gy_offscreen(320, 220); gy_tile_arrange("A", GY_ARR_MASTER); frames(t2_scene, 3);   /* the golden: the fallback strip */
    if (!t2_net0("fallback")) return 0;
    LOG("320 x 220: the strip, no zoom, short 0, the line kept, back exactly; pinned Side shown, 6 tabs, the click on D: *3 (Side last) / *4 (Side first); "); LOG("focus C stays shown and focused, the zoom too; MONOCLE by the app, the cycle, a rule; the cycle 3..8, 2 through fallbacks; ");
    return 1;
}

/* --- t2_count_rules ------------------------------------------------------------------------------------ */
static int t_t2_count_rules(void) {
    static const int want[6] = { -1, GY_ARR_H, GY_ARR_MASTER, GY_ARR_MASTER, GY_ARR_GRID, GY_ARR_GRID };
    gy_count_rule cr[2] = { { 3, GY_ARR_MASTER }, { 5, GY_ARR_GRID } };
    int i, p = -1, nodes = 0, n, runs;
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
    memset(&T2, 0, sizeof T2);
    CHECK(gy_tile_count_rules("A", cr, 2), "the rules");
    gy_input_mouse(-100, -100);
    for (i = 0; i < 6; i++) {
        int nn = 0;
        sprintf(T2.names[i], "%c", 'A' + i); T2.n = i + 1;
        gy_tile_focus("A");
        t2_scene();
        for (n = 0; n < GY__TNODES; n++) nn += gy__c.tn[n].used;
        if (i == 0) CHECK(gy__c.tn[t2_root()].leaf, "after A: not a leaf");
        else {
            CHECK(!gy__c.tn[t2_root()].leaf && gy__c.tn[t2_root()].arr == want[i], "after %c: root arr %d, want %d", 'A' + i, gy__c.tn[t2_root()].arr, want[i]);
            if (i >= 2) CHECK(t2_root() == p && nn == nodes + 1 && gy__c.tn[p].nkids == i + 1, "after %c: not linked into the same container (nodes %d -> %d)", 'A' + i, nodes, nn);
        }
        if (i == 4) CHECK(gy_wants_frame(), "after E's frame no pass was asked (the insert came after the chrome)");
        p = t2_root(); nodes = nn;
        T2_TREE("open");
    }
    frames(t2_scene, 2);
    gy_tile_focus("A"); t2_scene();
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_SPIRAL && gy__c.tn[t2_root()].manual, "Alt+Shift+Period from GRID: arr %d manual %d", gy__c.tn[t2_root()].arr, gy__c.tn[t2_root()].manual);
    sprintf(T2.names[6], "G"); T2.n = 7;
    gy_tile_focus("A"); frames(t2_scene, 2);
    CHECK(gy__c.tn[t2_root()].nkids == 7 && gy__c.tn[t2_root()].arr == GY_ARR_SPIRAL, "G: %d children, arr %d", gy__c.tn[t2_root()].nkids, gy__c.tn[t2_root()].arr);
    for (i = 6; i >= 4; i--) { char nm[2] = { (char)('A' + i), 0 }; t2_focus(nm); t2_tk(GY__TA_CLOSE); }
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_SPIRAL && gy__c.tn[t2_root()].manual && gy__c.tn[t2_root()].nkids == 4, "after the closes: arr %d", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); frames(t2_scene, 2);
    {   int pa = t2_parent("A"), q = pa >= 0 ? gy__free_count(pa) : 0;
        CHECK(pa >= 0 && !gy__c.tn[pa].manual && gy__c.tn[pa].arr == (q >= 5 ? GY_ARR_GRID : q >= 3 ? GY_ARR_MASTER : GY_ARR_H), "after the reset: arr %d for %d free", pa >= 0 ? gy__c.tn[pa].arr : -1, q); }
    /* refused: Side pinned where the rule would move it; cached */
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
    memset(&T2, 0, sizeof T2); t2_names("A;B;Side");
    {   gy_count_rule g = { 2, GY_ARR_GRID }; CHECK(gy_tile_count_rules("A", &g, 1), "the rule"); }
    gy_input_mouse(-100, -100);
    CHECK(gy_tiles_load("gy2:v1:H0.333,0.333([A],[Side],[B])"), "load");
    gy_tile_rule("Side", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
    frames(t2_scene, 3);
    gy__c.lock_msg[0] = 0;
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !gy__c.lock_msg[0], "the refused rule: arr %d, note \"%s\"", gy__c.tn[t2_root()].arr, gy__c.lock_msg);
    runs = gy__test_gate_runs;
    for (i = 0; i < 100; i++) { gy_input_mouse(100 + i, 100 + i); t2_scene(); }
    CHECK(gy__test_gate_runs == runs, "100 mouse moves ran the gate %d times", gy__test_gate_runs - runs);
    gy_offscreen(1500, 950); frames(t2_scene, 2);
    CHECK(gy__test_gate_runs == runs + 1, "a resize ran the gate %d times, want 1", gy__test_gate_runs - runs);
    runs = gy__test_gate_runs;
    gy_layout_lock(1); frames(t2_scene, 2); gy_layout_lock(0); frames(t2_scene, 2);
    CHECK(gy__test_gate_runs == runs + 1, "lock and unlock ran the gate %d times", gy__test_gate_runs - runs);   /* under the lock the gate refuses before it runs */
    gy_tile_rule("Side", (gy_rule){ .w = 200, .lock = 0 }); frames(t2_scene, 2);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_GRID, "with the lock gone the rule did not apply (arr %d)", gy__c.tn[t2_root()].arr);
    if (!t2_net0("count rules")) return 0;
    LOG("A, H(A,B), then C..F linked: MASTER, MASTER, GRID, GRID (E's insert asked a pass); Alt+Shift+Period: SPIRAL, manual; G linked; closes keep it; "); LOG("reset: rules on; refused: no note, cached over 100 moves, once a resize, once a lock change, applied after the lock went; ");
    return 1;
}

/* --- t2_move_mode: T1's move mode owns Alt+Enter ------------------------------------------------------- */
static int t_t2_move_mode(void) {
    char a[1024], b[1024];
    int p;
    if (!t2_flat(1540, 950, 3, 'M')) return 0;
    p = t2_root();
    t2_focus("C");
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'M');
    CHECK(gy__c.td.keys, "Alt+Shift+M: no move mode");
    t2_key(GY_MOD_ALT, GY_KEY_LEFT); t2_key(0, GY_KEY_TAB);
    t2_key(GY_MOD_ALT, GY_KEY_ENTER);
    t2_save(a, sizeof a);
    CHECK(!gy__c.td.keys && gy__c.tn[t2_root()].nmaster == 1 && gy__c.tn[t2_root()].mpm == 550, "after Alt+Enter: mode %d", gy__c.td.keys);
    if (!t2_flat(1540, 950, 3, 'M')) return 0;
    t2_focus("C");
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); t2_key(GY_MOD_ALT, GY_KEY_LEFT); t2_key(0, GY_KEY_TAB); t2_key(0, GY_KEY_ENTER);
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b), "Alt+Enter in the mode %s, plain Enter %s", a, b);
    if (!t2_flat(1540, 950, 3, 'M')) return 0;
    p = t2_root();
    t2_focus("C");
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'M'); t2_key(0, GY_KEY_ESC);
    CHECK(!gy__c.td.keys, "Esc did not end the mode");
    t2_focus("C"); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
    CHECK(!strcmp(t2_order(p), "CAB"), "Alt+Enter outside the mode: %s", t2_order(p));
    LOG("in the mode Alt+Enter is Enter (the same drop: %s); after Esc Alt+Enter makes C the master; ", a);
    return 1;
}

/* --- t2_insert: a new tile in an automatic container joins it -------------------------------------------- */
static int t_t2_insert(void) {
    int n, nn = 0, n2 = 0, p;
    if (!t2_flat(1540, 950, 3, 'M')) return 0;
    for (n = 0; n < GY__TNODES; n++) nn += gy__c.tn[n].used;
    p = t2_root();
    t2_focus("A");
    strcpy(T2.names[3], "D"); T2.n = 4;
    frames(t2_scene, 2);
    for (n = 0; n < GY__TNODES; n++) n2 += gy__c.tn[n].used;
    CHECK(t2_root() == p && gy__c.tn[p].nkids == 4 && !strcmp(t2_order(p), "ABCD") && n2 == nn + 1, "D: %d children (%s), nodes %d -> %d", gy__c.tn[p].nkids, t2_order(p), nn, n2);
    T2_TREE("insert");
    LOG("D linked last, one node more; ");
    return 1;
}

/* --- t2_monocle_step: every hidden child is reached by keys alone ----------------------------------------- */
static int t_t2_monocle_step(void) {
    static const char want[] = "BCDA";
    gy__ir s0;
    int i, p;
    if (!t2_side(1540, 950, 4, 'O')) return 0;
    p = t2_root(); s0 = t2_r("Side");
    t2_focus("A");
    for (i = 0; i < 4; i++) {
        char nm[2] = { want[i], 0 };
        t2_tk(GY__TA_TAB);
        CHECK(gy__tn_shown(t2_leaf(nm)) && gy__c.tfocus == t2_leaf(nm) && t2_req(s0, t2_r("Side")), "Alt+Shift+N %d: %s not shown and focused", i, nm);
    }
    if (gy__test_no_more) { gy_tile_focus("C"); t2_scene(); goto picked; }   /* --no-more: no tile list (the same end state by focus) */
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    CHECK(gy__more_is_open(), "the list did not open");
    CHECK(gy__tlist_rows(gy__c.tmore_leaf) == 1 + 1 + 4, "the list has %d rows, want 6", gy__tlist_rows(gy__c.tmore_leaf));
    {   int r, a, pick = -1;
        for (r = 0; r < gy__tlist_rows(gy__c.tmore_leaf); r++) if (gy__tlist_map(gy__c.tmore_leaf, r, &a) == 2 && a == p) pick = r;
        CHECK(pick >= 0, "no row for child 2");
        for (r = 1; r <= pick; r++) if (gy__tlist_map(gy__c.tmore_leaf, r, &a) != -2) t2_key(0, GY_KEY_DOWN);   /* Down skips the divider */
        t2_key(0, GY_KEY_ENTER); }
picked:
    t2_scene();
    CHECK(gy__tn_shown(t2_leaf("C")) && t2_text_on("3/4") && t2_req(s0, t2_r("Side")), "the pick: C shown %d, title 3/4 %d", gy__tn_shown(t2_leaf("C")), t2_text_on("3/4"));
    {   gy__ir A = gy__tile_area(); CHECK(t2_req(s0, ((gy__ir){ A.x, A.y, 200, A.h })) && t2_req(t2_r("C"), gy__c.tn[p].body), "Side or C not where they belong"); }
    T2_TREE("monocle");
    LOG("Alt+Shift+N: B, C, D, A; the list: 1 tab + divider + 4 children (no Side); the pick shows C, 3/4; ");
    return 1;
}

/* --- t2_scale: sizes scale (D1) ------------------------------------------------------------------------- */
static int t_t2_scale(void) {
    static const float scs[4] = { 1, 1.25f, 1.5f, 2 };
    static const char Ls[5] = { 'M', 'G', 'P', 'C', 'O' };
    int i, j, k;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 5; j++) {
            gy__ir out[8];
            gy__lp lp;
            int p;
            if (!t2_open_s(1920, 1200, scs[i], t2_csv(5, 0), t2_flat_line(5, Ls[j], 0))) return 0;
            p = t2_root(); lp = t2_lp(p);
            CHECK(Ls[j] == 'O' || t2_guard(4 + j, 5, gy__tile_area(), &lp), "the guard at %.2f %c", (double)scs[i], Ls[j]);
            gy__lay_auto(4 + j, 5, gy__tile_area(), &lp, out, NULL);
            for (k = 0; k < 5; k++) { char nm[2] = { (char)('A' + k), 0 }; if (Ls[j] != 'O' || !k) CHECK(t2_req(t2_r(nm), out[k]), "%.2f %c: %s at %d,%d,%d,%d, want %d,%d,%d,%d", (double)scs[i], Ls[j], nm, T2R(t2_r(nm)), T2R(out[k])); }
        }
    LOG("5 automatic arrangements x scales 1, 1.25, 1.5, 2: every rect the pure one of the scaled area; ");
    return 1;
}

/* --- t2_bench (BENCH.md "t2"): gy_tile at 64 tiles in H against MASTER, MONOCLE and the fallback, and the
   window-resize sequence with 8 refused rule sets against none (the gate runs). Times are reported, not checked. */
static char t2b_names[64][8];
static int t2b_n;
static void t2b_scene(void) { int i; gy_begin(); for (i = 0; i < t2b_n; i++) if (gy_tile(t2b_names[i])) gy_text("%s", t2b_names[i]); gy_end(); }
static double t2b_us(void) { LARGE_INTEGER q, f; QueryPerformanceCounter(&q); QueryPerformanceFrequency(&f); return (double)q.QuadPart * 1e6 / (double)f.QuadPart; }
static int t2b_open(char L, int rules) {       /* 8 containers of 8 tiles under one V root; rules: each holds a SIZE | MOVE tile in its middle */
    static char line[2048];
    int i, j, at;
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
    t2b_n = 64;
    at = sprintf(line, "gy2:v1:V0.125,0.125,0.125,0.125,0.125,0.125,0.125(");
    for (i = 0; i < 8; i++) {
        at += sprintf(line + at, "%s%c0.125,0.125,0.125,0.125,0.125,0.125,0.125%s(", i ? "," : "", L, L == 'H' ? "" : "/1/0.550");
        for (j = 0; j < 8; j++) { sprintf(t2b_names[i * 8 + j], "T%02d", i * 8 + j); at += sprintf(line + at, "%s[T%02d]", j ? "," : "", i * 8 + j); }
        at += sprintf(line + at, ")");
    }
    sprintf(line + at, ")");
    gy_input_mouse(-100, -100);
    if (!gy_tiles_load(line)) { LOG("t2_bench: %s; ", gy_last_error()); return 0; }
    if (rules) for (i = 0; i < 8; i++) {
        gy_count_rule g = { 2, GY_ARR_GRID };
        gy_tile_rule(t2b_names[i * 8 + 3], (gy_rule){ .w = 60, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
        gy_tile_count_rules(t2b_names[i * 8], &g, 1);
    }
    frames(t2b_scene, 3);
    return 1;
}
static double t2b_frames(int n) { int i; double t0 = t2b_us(); for (i = 0; i < n; i++) { gy__c.tgen++; gy__ask(1); t2b_scene(); } return (t2b_us() - t0) / n; }
static int t_t2_bench(void) {
    static const char Ls[4] = { 'H', 'M', 'O', 'G' };
    double us[4], rs[2];
    int k, runs[2], i;
    if (g_isa != GY_ISA_AVX2) return open_at(320, 200);   /* one kernel run is enough for a time */
    for (k = 0; k < 4; k++) {
        if (!t2b_open(Ls[k], 0)) return 0;
        if (k == 3) { gy_offscreen(700, 950); frames(t2b_scene, 3); }   /* GRID of 8 in 700 px: the fallback */
        us[k] = t2b_frames(100);
    }
    for (k = 0; k < 2; k++) {                  /* the 60-frame resize sequence, 4 px a frame, 8 refused rule sets or none */
        double t0;
        if (!t2b_open('H', k)) return 0;
        runs[k] = gy__test_gate_runs; t0 = t2b_us();
        for (i = 0; i < 60; i++) { gy_offscreen(1540 - 4 * i, 950); t2b_scene(); }
        rs[k] = (t2b_us() - t0) / 60; runs[k] = gy__test_gate_runs - runs[k];
    }
    LOG("64 tiles, one frame: H %.0f us, MASTER %.0f, MONOCLE %.0f, GRID in the fallback %.0f; ", us[0], us[1], us[2], us[3]);
    LOG("the resize sequence: %.0f us a frame with no rules, %.0f with 8 refused rule sets (%d gate runs, %d without); ", rs[0], rs[1], runs[1], runs[0]);
    LOG("sizeof gy__tnode %d, gy__c %d; ", (int)sizeof(gy__tnode), (int)sizeof gy__c);
    gy_shutdown();
    return open_at(320, 200);                  /* the same (empty) picture as the other kernels' runs */
}

/* --- t2_dirty: dirty tiles stay exact ----------------------------------------------------------------- */
static int t2_dirty_run(int on, uint64_t *hs) {
    int i;
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    gy_tiles(on);
    t2_focus("A");
    for (i = 0; i < 9; i++) { t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); hs[i] = frame_hash(); }
    return 1;
}
static int t_t2_dirty(void) {
    uint64_t on[9], off[9];
    int i;
    if (!t2_dirty_run(0, off)) return 0;
    if (!t2_dirty_run(1, on)) return 0;
    for (i = 0; i < 9; i++) CHECK(on[i] == off[i], "step %d: the dirty-tile frame differs from a full redraw", i);
    LOG("9 steps of the cycle: each dirty-tile frame equals a full redraw; ");
    return 1;
}
#endif

/* --- t2_line: the line format, strict ------------------------------------------------------------------ */
static int t2_refuse(const char *line) {
    char a[1024], b[1024];
    t2_save(a, sizeof a);
    gy__c.error[0] = 0;
    CHECK(!gy_tiles_load(line), "accepted %s", line);
    t2_save(b, sizeof b);
    CHECK(!strcmp(a, b) && gy_last_error()[0], "a refused line changed something or set no error: %s", line);
    return 1;
}
static int t2_through(const char *line) {      /* loads and saves byte-equal */
    char a[1024];
    CHECK(gy_tiles_load(line), "did not load %s: %s", line, gy_last_error());
    t2_save(a, sizeof a);
    CHECK(!strcmp(a, line), "%s saved as %s", line, a);
    return 1;
}
static int t_t2_line(void) {
    static const char *const bad[] = { "gy2:v1:M0.500/64/0.550([A],[B])", "gy2:v1:M0.500/1/0.950([A],[B])", "gy2:v1:M0.500/1/0.55([A],[B])",
        "gy2:v1:M0.500/01/0.550([A],[B])", "gy2:v1:M0.500/1/0.550/f/f([A],[B])", "gy2:v1:M0.500/1/0.550/m/f([A],[B])", "gy2:v1:M0.500([A],[B])",
        "gy2:v1:H0.500/1/0.550([A],[B])", "gy2:v1:M0.500/1/0.550*2([A],[B])", "gy2:v1:G0.500/1/0.099([A],[B])", "gy2:v1:T0.500/1/0.550([A],[B])" };
    static const char *const good = "gy2:v1:H0.200([E],M0.500/2/0.600/f/m*1([A],G0.500/1/0.550([B],P0.500/0/0.100([C],C0.500/63/0.900/m([D],O0.500/1/0.550*1([F],[G]))))))";
    int i;
    char a[1024], b[1024];
    if (!t2_open(1920, 1200, "A;B;C;D;E;F;G", NULL)) return 0;
    if (!t2_through(good)) return 0;
    for (i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) if (!t2_refuse(bad[i])) return 0;
    if (!t2_through(T2_O3_CLOSED)) return 0;
    /* a * that a re-placed tile lands on is loaded, not refused */
    for (i = 0; i < 2; i++) {
        int p;
        gy_shutdown();
        if (!open_at(1540, 950)) return 0;
        gy_scale_set(1);
        memset(&T2, 0, sizeof T2); t2_names("A;B;C;D;Side");
        gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_NONE, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
        gy_input_mouse(-100, -100);
        CHECK(gy_tiles_load(i ? "gy2:v1:O0.200,0.200,0.200,0.200/1/0.550([A],[B],[C],[D],[Side])" : "gy2:v1:O0.200,0.200,0.200,0.200/1/0.550*4([A],[B],[C],[D],[Side])"), "line (%s) refused: %s", i ? "ii" : "i", gy_last_error());
        frames(t2_scene, 2);
        T2_TREE("a * on Side");
        p = t2_root();
        CHECK(gy__act_free(p) >= 0 && !gy__pinned(gy__tn_kid(p, gy__act_free(p))), "the shown child is pinned");
        t2_save(a, sizeof a);
        {   int af = gy__act_free(p); char st[16]; sprintf(st, "*%d(", af);
            CHECK(af ? strstr(a, st) != NULL : strstr(a, "*") == NULL || strstr(a, "*") > strchr(a, '('), "line (%s): the saved * is not %d: %s", i ? "ii" : "i", af, a); }
#ifndef GUICY_TILING_FULL
        if (i) CHECK(strstr(a, "*1("), "line (ii) in the default build: %s, want *1", a);
#else
        if (i) CHECK(!strchr(a, '*'), "line (ii) in the full build: %s, want no *", a);
#endif
        CHECK(gy_tiles_load(a), "the saved line did not load");
        t2_save(b, sizeof b);
        CHECK(!strcmp(a, b), "save, load, save: %s / %s", a, b);
    }
    LOG("the mixed full line goes through byte-equal; %d bad lines refused, nothing changed; T2_O3_CLOSED; a * on a re-placed tile loads and saves a free child; ", (int)(sizeof bad / sizeof bad[0]));
    return 1;
}

/* --- t2_keys_owned, t2_keys_line --------------------------------------------------------------------- */
static int t_t2_keys_owned(void) {
    int owned[2] = { GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD), GY_KEYCODE(GY_MOD_ALT, GY_KEY_ENTER) };
    char a[1024], b[1024];
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    t2_focus("A");
    gy_keys_owned(owned, 1);
    CHECK(strstr(gy_last_error(), "layout"), "no banner for layout: %s", gy_last_error());
    gy_keys_owned(owned, 2);
#ifdef GUICY_TILING_FULL
    CHECK(strstr(gy_last_error(), "master"), "no banner for master: %s", gy_last_error());
#endif
    t2_save(a, sizeof a);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD); t2_key(GY_MOD_ALT, GY_KEY_ENTER);
    t2_save(b, sizeof b);
    CHECK(T2.app == 2 && !strcmp(a, b), "the app got %d of its 2 keys", T2.app);
    LOG("owning Alt+Shift+Period (and Alt+Enter): the banner names layout (master), the keys reach the app; ");
    return 1;
}
static int t_t2_keys_line(void) {
    char a[2048], b[2048];                     /* T3: the FULL key line is 1,145 bytes (R11.6) */
    int i;
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    CHECK(gy_tile_keys_save(a, sizeof a), "the key line does not fit 2048 bytes");
    CHECK(strstr(a, "layout=Alt+Shift+Period;") && strstr(a, "layout_back=Alt+Shift+Comma;"), "%s", a);
#ifdef GUICY_TILING_FULL
    CHECK(strstr(a, "master=Alt+Enter;") && strstr(a, "master_more=Alt+Period;") && strstr(a, "master_less=Alt+Comma;"), "%s", a);
#endif
    for (i = 0; a[i]; i++) CHECK((unsigned char)a[i] >= 0x20 && (unsigned char)a[i] <= 0x7E, "a byte %02x in the line", (unsigned char)a[i]);
    LOG("the default line is %d bytes; ", (int)strlen(a));
    CHECK(gy_tile_keys_load(a), "it did not load");
    gy_tile_keys_save(b, sizeof b);
    CHECK(!strcmp(a, b), "a second save differs");
    CHECK(gy_tile_keys_load("layout=Alt+.;") && gy__c.tkeys[GY__TA_LAYOUT] == GY_KEYCODE(GY_MOD_ALT, GY_KEY_PERIOD), "Alt+. is not Period");
    CHECK(!gy_tile_keys_load("layout=Alt+\xBE;") && gy__c.tkeys[GY__TA_LAYOUT] == GY_KEYCODE(GY_MOD_ALT, GY_KEY_PERIOD), "a byte 0xBE was taken");
    {   /* merge/w4: W4's one name writer writes every key (a name, or VK<hex>), so the keys T2 saved as "none"
           (no name, no safe byte) now round trip by their names */
        static const int unnamed[3] = { 0x2C, 0x7C, 0x60 };
        static const char *const as[3] = { "layout=Alt+VK2C;", "layout=Alt+F13;", "layout=Alt+Num0;" };
        for (i = 0; i < 3; i++) {
            gy__c.tkeys[GY__TA_LAYOUT] = GY_KEYCODE(GY_MOD_ALT, unnamed[i]);
            gy_tile_keys_save(a, sizeof a);
            CHECK(strstr(a, as[i]), "key %02x saved as %s", unnamed[i], strstr(a, "layout="));
            CHECK(gy_tile_keys_load(a) && gy__c.tkeys[GY__TA_LAYOUT] == GY_KEYCODE(GY_MOD_ALT, unnamed[i]), "key %02x: the line did not load back", unnamed[i]);
            gy_tile_keys_save(b, sizeof b);
            CHECK(!strcmp(a, b), "key %02x: a second save differs", unnamed[i]);
        }
        gy__c.tkeys[GY__TA_LAYOUT] = GY_KEYCODE(GY_MOD_ALT, GY_KEY_F1);   /* a named F key round trips by its name */
        gy_tile_keys_save(a, sizeof a);
        CHECK(strstr(a, "layout=Alt+F1;") && gy_tile_keys_load(a) && gy__c.tkeys[GY__TA_LAYOUT] == GY_KEYCODE(GY_MOD_ALT, GY_KEY_F1), "Alt+F1 did not round trip");
        gy__c.tkeys[GY__TA_LAYOUT] = GY_KEYCODE(GY_MOD_ALT, 'A');
        gy_tile_keys_save(a, sizeof a);
        CHECK(strstr(a, "layout=Alt+A;") && gy_tile_keys_load(a) && gy__c.tkeys[GY__TA_LAYOUT] == GY_KEYCODE(GY_MOD_ALT, 'A'), "Alt+A did not round trip"); }
#ifdef GUICY_TILING_FULL
    {   char s[512];
        CHECK(!gy_tile_keys_save(s, sizeof s) && memchr(s, 0, sizeof s), "512 bytes: the save returned 1 or left no NUL"); }
#endif
    return 1;
}

/* --- t2_old: nothing old moved --------------------------------------------------------------------------- */
static int t_t2_old(void) {
    int r;
    r = t_g2_api(); gy_shutdown(); CHECK(r, "g2_api: %s", g_log);
    r = t_g2_tabbed_locks(); gy_shutdown(); CHECK(r, "g2_tabbed_locks: %s", g_log);
    r = t_g2_keys_nary(); gy_shutdown(); CHECK(r, "g2_keys_nary: %s", g_log);
    r = t_t1_rest_neutral(); gy_shutdown(); CHECK(r, "t1_rest_neutral (the default build at rest): %s", g_log);
    g_log[0] = 0;
    LOG("g2_api (the MOVE row still 0, Locked: <name>), g2_tabbed_locks (f), g2_keys_nary's flip and t_scene at rest (the pre-T1 instance list) are unchanged; ");
    return tiles_open(720, 460);
}

/* --- speed's audits: two T2 scenes (MASTER with a pinned Side; the fallback strip) ------------------------ */
#ifdef GUICY_TILING_FULL
static int sd_set_t2master(void) { return t2_side(720, 460, 3, 'M'); }
static int sd_set_t2fall(void) { return t2_flat(480, 300, 5, 'G') && gy__c.tn[t2_root()].fb; }
#endif

/* --- windowed: rest with a refused, cached rule ---------------------------------------------------------- */
#ifdef GUICY_TILING_FULL
static void w_pump_frames(void (*body)(void));
static void t2_w_body(void) { int i; for (i = 0; i < T2.n; i++) if (gy_tile(T2.names[i])) gy_text("%s", T2.names[i]); }
static int t_w_t2_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int ran = 0;
    gy_count_rule g = { 2, GY_ARR_H };
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_t2_idle", .w = 1540, .h = 950 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    memset(&T2, 0, sizeof T2); t2_names(t2_csv(6, 1));
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_NONE, .w = 200, .lock = GY_LOCK_SIZE | GY_LOCK_MOVE });
    gy_tile_count_rules("A", &g, 1);           /* MASTER to H would move Side: refused, cached */
    gy_tiles_load(t2_flat_line(6, 'M', 1));
    w_pump_frames(t2_w_body);
    CHECK(gy__c.tn[gy__c.troot].arr == GY_ARR_MASTER, "the rule was not refused");
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {     /* 5 s, no input: the frame loop runs nothing */
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); t2_w_body(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents, "5 s of rest: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("MASTER with a pinned Side and a refused rule on a real window: 5 s, 0 frames, 0 presents; ");
    return 1;
}
#endif

/* --- Key review (2026-11-30): no default key shadows a key Windows keeps; Alt+Space is Windows' system menu --- */
/* the chords Windows (or its shell) keeps: a tile key on one of them would shadow it or never arrive.
   Alt+Shift+Space is here too: DefWindowProc opens the system menu for WM_SYSCHAR ' ' whatever Shift does */
static const struct { int code; const char *name; } T2_RESERVED[] = {
    { GY_KEYCODE(GY_MOD_ALT, 0x73), "Alt+F4" }, { GY_KEYCODE(GY_MOD_ALT, GY_KEY_TAB), "Alt+Tab" },
    { GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_TAB), "Alt+Shift+Tab" }, { GY_KEYCODE(GY_MOD_ALT, GY_KEY_ESC), "Alt+Esc" },
    { GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_ESC), "Alt+Shift+Esc" }, { GY_KEYCODE(GY_MOD_ALT, GY_KEY_SPACE), "Alt+Space" },
    { GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_SPACE), "Alt+Shift+Space" }, { GY_KEYCODE(GY_MOD_CTRL, GY_KEY_ESC), "Ctrl+Esc" },
    { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, GY_KEY_ESC), "Ctrl+Shift+Esc" }, { GY_KEYCODE(0, 0x79), "F10" },
    { GY_KEYCODE(GY_MOD_SHIFT, 0x79), "Shift+F10 (W2: the right-click menu)" }, { GY_KEYCODE(0, 0x2C), "PrintScreen" },
    { GY_KEYCODE(GY_MOD_ALT, 0x2C), "Alt+PrintScreen" }, { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_DELETE), "Ctrl+Alt+Del" },
    /* merge/t2 (Master Control): many Intel graphics drivers rotate the whole screen on Ctrl+Alt+arrows */
    { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_LEFT), "Ctrl+Alt+Left" }, { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_RIGHT), "Ctrl+Alt+Right" },
    { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_UP), "Ctrl+Alt+Up" }, { GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_DOWN), "Ctrl+Alt+Down" } };
/* merge/t2: the keys later groups plan (T4: Alt+F1/F2/F5 and their Shift forms, and T5: Alt+Shift+A/W, now built and so checked as defaults; T3: Alt+1..9,
   Alt+Shift+1..9, Alt+Shift+P): no default of today may take one. 1 when code is one of them */
static int t2_planned(int code) {
    int m = code >> 16, k = code & 0xFFFF;
#ifdef GUICY_NO_OVERLAY
    if ((m == GY_MOD_ALT || m == (GY_MOD_ALT | GY_MOD_SHIFT)) && (k == GY_KEY_F1 || k == GY_KEY_F2 || k == GY_KEY_F5)) return 1;   /* T4's (built with overlays) */
#endif
#ifndef GUICY_TILING_FULL                      /* T3's chords are built defaults in FULL; reserved in the default build */
    if ((m == GY_MOD_ALT || m == (GY_MOD_ALT | GY_MOD_SHIFT)) && k >= '1' && k <= '9') return 1;
    return m == (GY_MOD_ALT | GY_MOD_SHIFT) && k == 'P';   /* T5's Alt+Shift+A and Alt+Shift+W are built defaults now */
#else
    (void)m; (void)k;
    return 0;
#endif
}
#define T2_WIN_APPS "a Win or Apps key"        /* W2 (R9.4): Apps opens the focused item's right-click menu */
static int t2_reserved(int code) {             /* the index in T2_RESERVED, or -1; the Win keys (and Apps) with anything are reserved too */
    int i, k = code & 0xFFFF;
    if (k == 0x5B || k == 0x5C || k == 0x5D) return 99;
    for (i = 0; i < (int)(sizeof T2_RESERVED / sizeof T2_RESERVED[0]); i++) if (T2_RESERVED[i].code == code) return i;
    return -1;
}
/* W2a.0 (w2.md 3.4a): no default tile key is a plain Alt+letter, so no default can meet a menu's Alt+letter.
   1 when code is Alt (no Ctrl, no Shift) with A..Z */
static int w2a0_plain_alt_letter(int code) { return code >> 16 == GY_MOD_ALT && (code & 0xFFFF) >= 'A' && (code & 0xFFFF) <= 'Z'; }
static int t_t2_keys_reserved(void) {
    char line[2048];                           /* T3: 1,145 bytes in FULL */
    int a, bad = 0;
    if (!t2_flat(720, 460, 3, 'H')) return 0;
    for (a = 0; a < GY__TA_COUNT; a++) {
        int r = t2_reserved(gy__tkey_def[a]);
        CHECK(gy__c.tkeys[a] == gy__tkey_def[a], "%s: the live key is not the table's", gy__tkey_names[a]);
        if (r >= 0) { LOG("%s is on %s; ", gy__tkey_names[a], r == 99 ? T2_WIN_APPS : T2_RESERVED[r].name); bad++; }
        if (t2_planned(gy__tkey_def[a])) { LOG("%s is on a key a later group plans (%x); ", gy__tkey_names[a], gy__tkey_def[a]); bad++; }
        if (w2a0_plain_alt_letter(gy__tkey_def[a])) { LOG("%s is a plain Alt+letter, which a menu letter can meet (%x); ", gy__tkey_names[a], gy__tkey_def[a]); bad++; }   /* W2a.0 */
    }
    for (a = 0; a < 7; a++) {
        int r = t2_reserved(gy__c.zkeys[a]);
        if (r >= 0) { LOG("zoom key %d is on %s; ", a, r == 99 ? T2_WIN_APPS : T2_RESERVED[r].name); bad++; }
    }
    {   int c, k, n = (int)(sizeof T2_RESERVED / sizeof T2_RESERVED[0]);   /* W2 (0.6, R9.6): no plain Alt+letter is reserved, planned or a
                                                  default (the menus' letters), and a digit top menu gets no Alt shortcut (T3's keys) */
        for (c = 'A'; c <= 'Z'; c++) {
            int code = GY_KEYCODE(GY_MOD_ALT, c);
            if (t2_reserved(code) >= 0 || t2_planned(code)) { LOG("Alt+%c is reserved or planned: a menu letter would meet it; ", c); bad++; }
            for (a = 0; a < GY__TA_COUNT; a++) if (gy__tkey_def[a] == code) { LOG("%s is Alt+%c; ", gy__tkey_names[a], c); bad++; }
        }
        for (c = '0'; c <= '9'; c++) {
            char b[16];
            sprintf(b, "&%c X", c);
            gy_begin();
            if (gy_menubar_begin()) { if (gy_menu_begin(b)) gy_menu_end(); gy_menubar_end(); }
            gy_end();
            if (gy__c.mb.keys[0] || gy__c.mb.tlet[0] != c) { LOG("the top menu \"%s\" got the Alt shortcut %x; ", b, gy__c.mb.keys[0]); bad++; }
        }
        for (k = 0; k < n && T2_RESERVED[k].code != GY_KEYCODE(GY_MOD_SHIFT, 0x79); k++) {}
        CHECK(k < n && strstr(T2_RESERVED[k].name, "W2: the right-click menu") && t2_reserved(GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_APPS)) == 99
              && t2_reserved(GY_KEYCODE(0, GY_KEY_APPS)) == 99 && strstr(T2_WIN_APPS, "Apps"), "the reserved reasons do not name W2's use");
    }
    CHECK(!bad, "%d default keys on reserved or planned chords or a plain Alt+letter", bad);
    CHECK(gy_tile_keys_save(line, sizeof line), "the key line does not fit");
    if (!g_log[0]) LOG("%d tile keys and 7 zoom keys, none on the %d reserved chords or a Win key: %s; ", GY__TA_COUNT, (int)(sizeof T2_RESERVED / sizeof T2_RESERVED[0]), line);
    return 1;
}

/* W2a.0 (w2.md 3.4a, section 4 w2_default_keys): the moved defaults work, the old chords are free and reach the
   app, the default table has no duplicate and no plain Alt+letter, and an old key line keeps what it says */
static struct { int old[4]; } W2A;
static void w2a_scene(void) {
    static const char *const names[] = { "Picker", "Preview", "Log", "Settings" };
    static const char old[4] = { 'F', 'Z', 'W', 'T' };
    int i;
    gy_begin();
    for (i = 0; i < 4; i++) if (gy_tile(names[i])) gy_text("%s", names[i]);
    for (i = 0; i < 4; i++) if (gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, old[i]))) W2A.old[i]++;
    gy_end();
}
static int t_w2_default_keys(void) {
    static const char old[4] = { 'F', 'Z', 'W', 'T' };
    char k[2048], a[512], b[512];              /* T3: the FULL key line is 1,145 bytes */
    int i, j, dup = 0, plain = 0, s0, s1, act0;
    if (!tiles_open(1400, 1000)) return 0;      /* room: at 720 x 460 a flip would leave a tile under its minimum (refused) */
    memset(&W2A, 0, sizeof W2A);
    frames(w2a_scene, 2);
    CHECK(gy_tile_keys_save(k, sizeof k), "the key line does not fit");
    CHECK(strstr(k, "flip=Alt+Shift+F;") && strstr(k, "zoom=Alt+Shift+Z;") && strstr(k, "close=Alt+Shift+X;") && strstr(k, "next_tab=Alt+Shift+N;"), "the new defaults are not in the line: %s", k);
#ifdef GUICY_TILING_FULL
    CHECK(strstr(k, "lock=Alt+Shift+L;") != NULL, "lock is not on Alt+Shift+L: %s", k);
#endif
    for (i = 0; i < GY__TA_COUNT; i++) {       /* the rule, and no two actions on one key, in every build line */
        if (w2a0_plain_alt_letter(gy__tkey_def[i])) { LOG("%s is a plain Alt+letter (%x); ", gy__tkey_names[i], gy__tkey_def[i]); plain++; }
        for (j = i + 1; j < GY__TA_COUNT; j++) if (gy__tkey_def[i] && gy__tkey_def[i] == gy__tkey_def[j]) { LOG("%s and %s share a key; ", gy__tkey_names[i], gy__tkey_names[j]); dup++; }
    }
    CHECK(!plain && !dup, "%d plain Alt+letter defaults, %d shared keys", plain, dup);
    /* the old chords: no line change, each reaches the app */
    gy_tile_focus("Picker"); frames(w2a_scene, 2);
    gy_tiles_save(a, sizeof a);
    for (i = 0; i < 4; i++) key(w2a_scene, GY_MOD_ALT, old[i]);
    gy_tiles_save(b, sizeof b);
    CHECK(!strcmp(a, b) && gy__c.tzoom == -1, "an old chord moved the layout: %s -> %s, zoom %d", a, b, gy__c.tzoom);
    CHECK(W2A.old[0] == 1 && W2A.old[1] == 1 && W2A.old[2] == 1 && W2A.old[3] == 1, "the old chords reached the app %d %d %d %d times", W2A.old[0], W2A.old[1], W2A.old[2], W2A.old[3]);
    /* the new chords (written out here: this test is the one place that names them) */
    for (i = 0; i < 4; i++) {                  /* the first tile whose split may flip (a flip that leaves a tile too small is refused) */
        static const char *const nm[4] = { "Picker", "Preview", "Log", "Settings" };
        gy_tile_focus(nm[i]); frames(w2a_scene, 2);
        key(w2a_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'F');
        gy_tiles_save(b, sizeof b);
        if (strcmp(a, b)) break;
    }
    CHECK(strcmp(a, b), "Alt+Shift+F did not flip any tile's split: %s", b);
    key(w2a_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'Z');
    CHECK(gy__c.tzoom >= 0, "Alt+Shift+Z did not zoom");
    key(w2a_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'Z');
    CHECK(gy__c.tzoom == -1, "Alt+Shift+Z again did not unzoom");
    for (i = s0 = 0; i < gy__c.ntl; i++) s0 += gy__tile_leaf(i) >= 0;
    gy_tile_focus("Settings"); frames(w2a_scene, 2);
    key(w2a_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'X');
    for (i = s1 = 0; i < gy__c.ntl; i++) s1 += gy__tile_leaf(i) >= 0;
    CHECK(s1 == s0 - 1, "Alt+Shift+X did not close a tile: %d -> %d", s0, s1);
    CHECK(gy_tiles_load("H0.500([Picker|Preview],[Log])"), "the stack line did not load");
    gy_tile_focus("Picker"); frames(w2a_scene, 2);
    act0 = gy__c.tn[gy__c.tfocus].active;
    key(w2a_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'N');
    CHECK(gy__c.tfocus >= 0 && gy__c.tn[gy__c.tfocus].active != act0, "Alt+Shift+N did not step the stack (active %d)", act0);
    /* an old key line keeps what it says; a line without those names keeps the new defaults */
    CHECK(gy_tile_keys_load("flip=Alt+F;zoom=Alt+Z;close=Alt+W;next_tab=Alt+T"), "an old key line did not load");
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "flip=Alt+F;") && strstr(k, "zoom=Alt+Z;") && strstr(k, "close=Alt+W;") && strstr(k, "next_tab=Alt+T;"), "the old line's keys are not kept: %s", k);
    gy_tile_focus("Log"); frames(w2a_scene, 2);   /* Log: the stack line's [Log] beside the [Picker|Preview] stack */
    gy_tiles_save(a, sizeof a);
    key(w2a_scene, GY_MOD_ALT, 'F');
    gy_tiles_save(b, sizeof b);
    CHECK(strcmp(a, b), "an old line's Alt+F did not flip: %s", b);
    gy_shutdown();                             /* the keys back to the defaults */
    if (!tiles_open(720, 460)) return 0;
    CHECK(gy_tile_keys_load("move=Alt+Shift+M"), "a line without the four names did not load");
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "flip=Alt+Shift+F;") && strstr(k, "next_tab=Alt+Shift+N;"), "a line without the four names lost the new defaults: %s", k);
    if (!g_log[0]) LOG("flip, zoom, close, next_tab on Alt+Shift+F, Z, X, N; Alt+F, Z, W, T free and seen by the app; no plain Alt+letter, no shared key in %d defaults; an old line keeps its keys; ", GY__TA_COUNT);
    return 1;
}

/* the new cycle keys step the arrangement; Alt+Space (and Alt+Shift+Space) never do */
static int t_t2_cycle_key(void) {
    char a[1024], b[1024];
    if (!t2_flat(1540, 950, 4, 'H')) return 0;
    t2_focus("A");
    t2_save(a, sizeof a);
    t2_key(GY_MOD_ALT, GY_KEY_SPACE);
    t2_save(b, sizeof b);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !strcmp(a, b), "Alt+Space moved the layout: arr %d, %s", gy__c.tn[t2_root()].arr, b);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_SPACE);
    t2_save(b, sizeof b);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !strcmp(a, b), "Alt+Shift+Space moved the layout: arr %d, %s", gy__c.tn[t2_root()].arr, b);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_PERIOD);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_V, "Alt+Shift+Period: arr %d, want V", gy__c.tn[t2_root()].arr);
    t2_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_COMMA);
    t2_save(b, sizeof b);
    CHECK(gy__c.tn[t2_root()].arr == GY_ARR_H && !strcmp(a, b), "Alt+Shift+Comma: arr %d, %s", gy__c.tn[t2_root()].arr, b);
    LOG("Alt+Space and Alt+Shift+Space leave H as it is; Alt+Shift+Period gives V, Alt+Shift+Comma H again; ");
    return 1;
}

/* windowed: Alt+Space through the real messages reaches DefWindowProc, which opens the system menu; Esc closes
   it; the layout stays and no key is left held. The window procedure is wrapped to see what DefWindowProc sends
   back (WM_SYSCOMMAND SC_KEYMENU, then the menu loop's messages); a 40 ms timer ends a menu Esc did not close */
static void w_pump_frames(void (*body)(void));
static WNDPROC w_sm_old;
static int w_sm_keymenu, w_sm_enter, w_sm_init, w_sm_exit, w_sm_esc, w_sm_ticks, w_sm_ended;
static void w_sm_body(void) { int i; for (i = 0; i < T2.n; i++) if (gy_tile(T2.names[i])) gy_text("%s", T2.names[i]); }
static LRESULT CALLBACK w_sm_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_SYSCOMMAND && (wp & 0xFFF0) == SC_KEYMENU) w_sm_keymenu++;
    if (m == WM_ENTERMENULOOP) { w_sm_enter++; SetTimer(h, 7177, 40, NULL); }
    if (m == WM_EXITMENULOOP) { w_sm_exit++; KillTimer(h, 7177); }
    if (m == WM_INITMENUPOPUP && HIWORD(lp)) w_sm_init++;   /* HIWORD: the window menu (the system menu) */
    if (m == WM_ENTERIDLE && wp == MSGF_MENU && w_sm_esc < 4) {   /* the menu is up and waiting: Esc, as a user would (the first
                                                  closes the popup, the second leaves the menu mode, as in any app) */
        w_sm_esc++;
        PostMessageW((HWND)lp ? (HWND)lp : h, WM_KEYDOWN, VK_ESCAPE, 0x00010001);
        PostMessageW((HWND)lp ? (HWND)lp : h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u);
    }
    if (m == WM_TIMER && wp == 7177 && ++w_sm_ticks >= 25) { KillTimer(h, 7177); w_sm_ended = 1; EndMenu(); }   /* 1 s: never stuck */
    return CallWindowProcW(w_sm_old, h, m, wp, lp);
}
static int t_w_sysmenu_alt_space(void) {
    char a[1024], b[1024];
    int arr0, mods_after;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_sysmenu_alt_space", .w = 900, .h = 600 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    memset(&T2, 0, sizeof T2); t2_names(t2_csv(4, 0));
    CHECK(gy_tiles_load(t2_flat_line(4, 'H', 0)), "load: %s", gy_last_error());
    w_pump_frames(w_sm_body);
    gy_tile_focus("A"); gy__ask(1); w_pump_frames(w_sm_body);
    t2_save(a, sizeof a); arr0 = gy__c.tn[gy__c.troot].arr;
    w_sm_keymenu = w_sm_enter = w_sm_init = w_sm_exit = w_sm_esc = w_sm_ticks = w_sm_ended = 0;
    w_sm_old = (WNDPROC)SetWindowLongPtrW(gy__c.hwnd, GWLP_WNDPROC, (LONG_PTR)w_sm_proc);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0x20380001);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_SPACE, 0x20390001);   /* TranslateMessage makes the WM_SYSCHAR ' ' */
    w_pump_frames(w_sm_body);                  /* the menu, when it opens, runs (and ends) inside this pump */
    mods_after = gy__c.mods;
    PostMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_SPACE, (LPARAM)0xE0390001u);
    PostMessageW(gy__c.hwnd, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u);
    w_pump_frames(w_sm_body);
    SetWindowLongPtrW(gy__c.hwnd, GWLP_WNDPROC, (LONG_PTR)w_sm_old);
    t2_save(b, sizeof b);
    LOG("SC_KEYMENU %d, menu loop %d/%d, system popup %d, Esc presses %d, timer end %d, mods after the menu %d; ", w_sm_keymenu, w_sm_enter, w_sm_exit,
        w_sm_init, w_sm_esc, w_sm_ended, mods_after);
    CHECK(w_sm_keymenu >= 1, "Alt+Space never reached DefWindowProc (no SC_KEYMENU)");
    CHECK(w_sm_enter >= 1 && w_sm_exit == w_sm_enter && w_sm_init >= 1, "the system menu did not open and close");
    CHECK(!w_sm_ended, "Esc did not close the system menu");
    CHECK(mods_after == 0, "a key is left held after the menu (mods %d)", mods_after);
    CHECK(gy__c.tn[gy__c.troot].arr == arr0 && !strcmp(a, b), "the layout changed: %s -> %s", a, b);
    /* the rest stays GUICy's: bare Alt, F10, Alt+T (a plain Alt+letter: no tile key since W2a.0,
       but GUICy's all the same, so no beep) and the layout key (Alt+Shift+Period) never
       reach DefWindowProc, so no menu mode and no beep (SC_KEYMENU is the beep's path); the layout key cycles */
    w_sm_keymenu = w_sm_enter = 0;
    w_sm_old = (WNDPROC)SetWindowLongPtrW(gy__c.hwnd, GWLP_WNDPROC, (LONG_PTR)w_sm_proc);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0x20380001); PostMessageW(gy__c.hwnd, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u);
    w_pump_frames(w_sm_body);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_F10, 0x00440001); PostMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u);
    w_pump_frames(w_sm_body);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0x20380001); PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, 'T', 0x20140001);
    PostMessageW(gy__c.hwnd, WM_SYSKEYUP, 'T', (LPARAM)0xE0140001u); PostMessageW(gy__c.hwnd, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u);
    w_pump_frames(w_sm_body);
    CHECK(gy__c.tn[gy__c.troot].arr == arr0, "bare Alt, F10 or Alt+T moved the layout");
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0x20380001); PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_SHIFT, 0x202A0001);
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_OEM_PERIOD, 0x20340001);
    PostMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_OEM_PERIOD, (LPARAM)0xE0340001u); PostMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_SHIFT, (LPARAM)0xE02A0001u);
    PostMessageW(gy__c.hwnd, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u);
    w_pump_frames(w_sm_body);
    SetWindowLongPtrW(gy__c.hwnd, GWLP_WNDPROC, (LONG_PTR)w_sm_old);
    CHECK(!w_sm_keymenu && !w_sm_enter, "bare Alt, F10, Alt+T or Alt+Shift+Period reached DefWindowProc: SC_KEYMENU %d, menu loop %d", w_sm_keymenu, w_sm_enter);
    CHECK(gy__c.tn[gy__c.troot].arr == GY_ARR_V && gy__c.mods == 0, "Alt+Shift+Period through the messages: arr %d, mods %d", gy__c.tn[gy__c.troot].arr, gy__c.mods);
    LOG("Alt+Space opened the system menu, Esc closed it, the layout stayed %s; bare Alt, F10, Alt+T, Alt+Shift+Period: no SC_KEYMENU, no menu loop; Alt+Shift+Period gave V; ", b);
    return 1;
}
