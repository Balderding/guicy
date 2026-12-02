/* G2 tests: containers and tab overflow (g2.md 4.3). Included by gytest.c before the speed tests, so
   speed's audits can use the G2 scenes; listed in the test table after the L1 tests. */
static char g_root[MAX_PATH];                  /* (gytest.c defines it below: the repo folder) */
/* the 40-name old line's tree at 720x460 after the T scene, as the pre-G2 commit (2a5c686) loads it
   (made with work/dump40.c against that commit's guicy.h) */
#define G2_WANT40 "[4,4,353,223 N00|N01|N02|N03|N04|N05|N06|N07 a0 F][363,4,353,223 N08|N09|N10|N11|N12|N13|N14|N15 a0][4,233,353,223 N16|N17|N18|N19|N20|N21|N22|N23 a0][363,233,173,223 N24|N25|N26 a0][542,233,174,223 Picker a0]"

/* --trace (g2.md 4.1): one line per l1_fuzz event: its index, the generator state before it
   (tools/fuzz_trace_cmp.py replays the draws to name the event) and the saved line before it */
static void l1_trace(int i, unsigned rng) {
    static FILE *f;
    char line[512], path[MAX_PATH];
    if (g_isa != GY_ISA_AVX2) return;          /* one of the three kernel runs is enough */
    if (!f) { snprintf(path, sizeof path, "%s\\work\\l1_fuzz_trace.txt", g_root); f = fopen(path, "w"); }
    if (!f) return;
    gy_tiles_save(line, sizeof line);
    fprintf(f, "%d %u %s\n", i, rng, line);
    fflush(f);
}

/* --- the G2 scene: named tiles, each with its name; an app button and text box before the first tile -- */
static struct { int n, pre, up, ctrl_s, alt_keys, clicks, letters; char names[64][64]; char text[32]; } G;
static void g2_names(const char *csv) {   /* names split at ';' */
    const char *s = csv;
    G.n = 0;
    while (s && *s && G.n < 64) {
        int k = 0;
        while (*s && *s != ';' && k < 63) G.names[G.n][k++] = *s++;
        G.names[G.n++][k] = 0;
        if (*s == ';') s++;
    }
}
static void g2_scene(void) {
    int i;
    gy_begin();
    if (G.pre) { gy_row(2, (const float[2]){ 60, 80 }); if (gy_button("App")) G.clicks++; gy_edit("##Text", G.text, sizeof G.text); gy_row(0, NULL); }   /* small: clear of the » */
    for (i = 0; i < G.n; i++) if (gy_tile(G.names[i])) { gy_text("%s", G.names[i]); gy_button("ok"); }
    if (gy_key_pressed(GY_KEY_UP)) G.up++;
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_CTRL, 'S'))) G.ctrl_s++;
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT)) || gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_RIGHT)) || gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_PLUS))
        || gy_key_pressed(gy__c.tkeys[GY__TA_TAB]) || gy_key_pressed(gy__c.tkeys[GY__TA_TABMENU]) || gy_key_pressed(gy__c.tkeys[GY__TA_FLIP])) G.alt_keys++;
    gy_end();
}
static int g2_open(int w, int h, const char *names, const char *line) {
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(1);
    memset(&G, 0, sizeof G);
    g2_names(names);
    gy_input_mouse(-100, -100);
    if (line && !gy_tiles_load(line)) { LOG("did not load %s: %s; ", line, gy_last_error()); return 0; }
    frames(g2_scene, 3);
    return 1;
}
static int g2_leaf(const char *nm) { int t = gy__tile_find(gy__hash(nm, 0x711E)); return t >= 0 ? gy__tile_leaf(t) : -1; }
static gy__ir g2_r(const char *nm) { int l = g2_leaf(nm); gy__ir z = { 0, 0, 0, 0 }; return l >= 0 ? gy__c.tn[l].r : z; }
static int g2_shown(const char *nm) { gy_rect r; return gy_tile_rect(nm, &r); }
static int g2_focus_is(const char *nm) { return gy__c.tfocus >= 0 && gy__c.tfocus == g2_leaf(nm); }
static void g2_save(char *b, int cap) { if (!gy_tiles_save(b, cap)) b[0] = 0; }
static int g2_is_zero(gy__ir r) { return !r.x && !r.y && !r.w && !r.h; }
/* a text drawn last frame: the nth one with this string (and its top at or below ymin) */
static int g2_text(const char *s, int nth, int ymin, int *x, int *y) {
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) if (!strcmp(t[i].s, s) && (int)t[i].r.y >= ymin && nth-- == 0) { *x = (int)(t[i].r.x + t[i].r.w / 2); *y = (int)(t[i].r.y + t[i].r.h / 2); return 1; }
    return 0;
}
static int g2_click_text(const char *s, int nth, int ymin) {
    int x, y;
    if (!g2_text(s, nth, ymin, &x, &y)) { LOG("no text \"%s\" on screen; ", s); return 0; }
    click_at(g2_scene, x, y);
    gy_input_mouse(-100, -100); frames(g2_scene, 2);
    return 1;
}
static __attribute__((unused)) void g2_char(uint32_t c) { gy_input_char(c); g2_scene(); g2_scene(); }
/* the hider (TABBED or STACKED container) nearest above a tile, -1: none */
static __attribute__((unused)) int g2_hider_of(const char *nm) { int l = g2_leaf(nm); return l >= 0 ? gy__tn_hider_up(l, l) : -1; }
#define G2_CHECK_TREE(what) CHECK(gy__tn_check() == 0, "%s: gy__tn_check %d", what, gy__tn_check())

/* the dump of every leaf (rect, tabs, active, focus, zoom), as old_layouts' geom_dump, and the frame */
static int g2_geom(int many, int w, int h, const char *line, char *dump, int cap, uint64_t *hash, char *saved, int scap) {
    if (!open_at(w, h)) return 0;
    gy_input_mouse(-100, -100);
    memset(&T, 0, sizeof T); T.n = 4;
    if (!many) gy_tile_close("Extra");
    if (!gy_tiles_load(line)) { LOG("did not load %s: %s; ", line, gy_last_error()); gy_shutdown(); return 0; }
    if (many) { many_n = 32; frames(many_scene, 3); } else frames(t_scene, 3);
    geom_dump(dump, cap); *hash = frame_hash();
    if (saved) g2_save(saved, scap);
    gy_shutdown();
    return 1;
}
static int g2_named_geom(const char *names, const char *line, char *dump, int cap, uint64_t *hash, char *saved, int scap) {
    if (!g2_open(720, 460, names, line)) return 0;
    geom_dump(dump, cap); *hash = frame_hash();
    if (saved) g2_save(saved, scap);
    gy_shutdown();
    return 1;
}
static char g2_big[3][40000];                   /* long lines and dumps */
static int t_g2_old_convert(void) {
    char path[MAX_PATH], line[2048], geom[8192], *d1 = g2_big[0], *d2 = g2_big[1], *sv = g2_big[2], want[2100];
    uint64_t h1, h2;
    FILE *f;
    int cases = 0, w, h, many, i;
    snprintf(path, sizeof path, "%s\\tests\\golden\\layouts-2026-11-22.txt", g_root);
    f = fopen(path, "r");
    CHECK(f != NULL, "no %s", path);
    while (fscanf(f, "%d %d %d %2047s", &many, &w, &h, line) == 4) {
        if (!fgets(geom, sizeof geom, f) || !fgets(geom, sizeof geom, f)) break;
        geom[strcspn(geom, "\r\n")] = 0;
        cases++;
        if (!g2_geom(many, w, h, line, d1, 8192, &h1, sv, 4096)) { fclose(f); return 0; }
        snprintf(want, sizeof want, "gy2:v1:%s", line);
        if (strcmp(sv, want)) { fclose(f); LOG("case %d saves %s, want %s; ", cases, sv, want); return 0; }
        if (!g2_geom(many, w, h, sv, d2, 8192, &h2, NULL, 0)) { fclose(f); return 0; }
        if (strcmp(d1, geom) || strcmp(d2, geom) || h1 != h2) { fclose(f); LOG("case %d: the gy2 line gives other geometry or another frame; ", cases); return 0; }
    }
    fclose(f);
    CHECK(cases == 5, "%d cases in the layouts file", cases);
    {   /* old lines with today's odd bytes in names: loaded as today, saved escaped, reloaded the same */
        static const char *const c[][3] = {
            { "Log (debug);Find, replace*", "H0.500([Log (debug)],[Find, replace*])", "gy2:v1:H0.500([Log \\(debug\\)],[Find\\, replace\\*])" },
            { "A\\B;C", "[A\\B|C]", "gy2:v1:[A\\\\B|C]" },
            { "Main;Side;Log", "H0.500([Main|Side]*1,[Side|Log])", "gy2:v1:H0.500([Main|Side]*1,[Log])" } };
        for (i = 0; i < 3; i++) {
            if (!g2_named_geom(c[i][0], c[i][1], d1, 8192, &h1, sv, 4096)) return 0;
            CHECK(!strcmp(sv, c[i][2]), "%s saves as %s, want %s", c[i][1], sv, c[i][2]);
            if (!g2_named_geom(c[i][0], sv, d2, 8192, &h2, NULL, 0)) return 0;
            CHECK(!strcmp(d1, d2) && h1 == h2, "%s: its gy2 line reloads to other geometry", c[i][1]);
        }
    }
    {   /* 40 distinct names, 8 a stack, 5 stacks: new names past today's 32-tile pool are skipped */
        char l40[2048];
        static const char *const want40 = G2_WANT40;
        int at = 0, s, k;
        at += snprintf(l40 + at, sizeof l40 - at, "V0.500(H0.500([");
        for (s = 0; s < 5; s++) {
            for (k = 0; k < 8; k++) {
                if (s == 4 && k == 0) at += snprintf(l40 + at, sizeof l40 - at, "Picker");
                else at += snprintf(l40 + at, sizeof l40 - at, "%sN%02d", k ? "|" : "", s * 8 + k - (s == 4));
            }
            at += snprintf(l40 + at, sizeof l40 - at, "%s", s == 0 ? "],[" : s == 1 ? "]),H0.500([" : s == 2 ? "],H0.500([" : s == 3 ? "],[" : "])))");
        }
        if (!open_at(720, 460)) return 0;
        memset(&T, 0, sizeof T); T.n = 4;
        gy_input_mouse(-100, -100); gy_tile_close("Extra");
        frames(t_scene, 2);
        CHECK(gy_tiles_load(l40), "the 40-name line did not load: %s", gy_last_error());
        gy__tlayout(gy__c.troot, gy__tile_area());
        geom_dump(d1, 8192);
        CHECK(!strcmp(d1, want40), "40 names: %s, want %s", d1, want40);
        gy_shutdown();
    }
    {   /* identity: the whole label is the tile; two tiles that show the same text keep their own places */
        static const char *const pairs[][2] = {
            { "Log##1", "Log##2" },
            { "a long label that starts the same for 45 byt one12", "a long label that starts the same for 45 byt two22" },   /* 50 bytes, 45 shared */
            { "##editor", "Main" } };
        for (i = 0; i < 3; i++) {
            char names[200], l1[512], l2[512];
            gy_rect a0, b0, a1, b1;
            snprintf(names, sizeof names, "%s;%s", pairs[i][0], pairs[i][1]);
            if (!g2_open(900, 500, names, NULL)) return 0;
            g2_save(l1, sizeof l1);
            CHECK(strstr(l1, pairs[i][0]) && strstr(l1, pairs[i][1]), "the save %s does not hold both whole labels", l1);
            CHECK(gy_tile_rect(pairs[i][0], &a0) && gy_tile_rect(pairs[i][1], &b0), "pair %d not shown", i);
            if (i == 0) { int x, y; CHECK(g2_text("Log", 0, 0, &x, &y) && g2_text("Log", 1, 0, &x, &y), "the tabs do not show \"Log\" twice"); }
            if (!g2_open(900, 500, names, l1)) return 0;
            g2_save(l2, sizeof l2);
            CHECK(!strcmp(l1, l2), "pair %d: %s reloads as %s", i, l1, l2);
            CHECK(gy_tile_rect(pairs[i][0], &a1) && gy_tile_rect(pairs[i][1], &b1) && !memcmp(&a0, &a1, sizeof a0) && !memcmp(&b0, &b1, sizeof b0), "pair %d: a tile is not back in its own place", i);
        }
    }
    {   /* a 64-byte label: refused, nothing placed */
        char lab[65];
        int r, n0 = gy__c.ntl;
        memset(lab, 'x', 64); lab[64] = 0;
        gy_begin(); r = gy_tile(lab); gy_end();
        CHECK(!r && strstr(gy_last_error(), "63 bytes at most") && gy__c.ntl == n0, "a 64-byte label: %d, \"%s\"", r, gy_last_error());
    }
    LOG("5 saved layouts convert 1:1; odd names escaped; 40 names as before; 3 identity pairs round-trip; 64 bytes refused; ");
    return g2_open(720, 460, "Log (debug);Find, replace*", "gy2:v1:H0.500([Log \\(debug\\)],[Find\\, replace\\*])");
}

/* --- N-ary rows ---------------------------------------------------------------------------------- */
static int g2_absi(int v) { return v < 0 ? -v : v; }
/* each child of the root row against the formula of g2.md 2.7 (no fixed child) */
static int g2_row_formula(const char *what) {
    int p = gy__c.troot, c, n = gy__c.tn[p].nkids, s = gy__c.rs.split, x, fr, sum = 0, H = gy__c.tn[p].arr == GY_H;
    gy__ir A = gy__tile_area();
    float S = 0;
    fr = gy__maxi(0, (H ? A.w : A.h) - (n - 1) * s); x = H ? A.x : A.y;
    for (c = gy__c.tn[p].first; c >= 0; c = gy__c.tn[c].next) {
        int a0 = (int)((float)fr * S), a1, w;
        S += gy__c.tn[c].w;
        a1 = c == gy__c.tn[p].last ? fr : (int)((float)fr * S);
        w = gy__maxi(0, a1 - a0);
        CHECK((H ? gy__c.tn[c].r.x : gy__c.tn[c].r.y) == x && (H ? gy__c.tn[c].r.w : gy__c.tn[c].r.h) == w, "%s: child at %d+%d, want %d+%d", what, H ? gy__c.tn[c].r.x : gy__c.tn[c].r.y, H ? gy__c.tn[c].r.w : gy__c.tn[c].r.h, x, w);
        x += w + s; sum += w;
    }
    if ((H ? A.w : A.h) - (n - 1) * s >= 0) CHECK(sum + (n - 1) * s == (H ? A.w : A.h), "%s: widths + splits %d, the area %d", what, sum + (n - 1) * s, H ? A.w : A.h);
    return 1;
}
static int t_g2_nary_layout(void) {
    static const int ws[3] = { 720, 1000, 1540 };
    static const float sc[2] = { 1, 1.5f };
    int i, j;
    char what[64];
    for (i = 0; i < 3; i++) for (j = 0; j < 2; j++) {
        if (!g2_open(ws[i], 500, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])")) return 0;
        gy_scale_set(sc[j]); frames(g2_scene, 3);
        snprintf(what, sizeof what, "%d wide at %.1f", ws[i], (double)sc[j]);
        if (!g2_row_formula(what)) return 0;
    }
    if (!g2_open(720, 500, "A;B;C", "gy2:v1:H0.333,0.333([A],[B],[C])")) return 0;
    gy_offscreen(14, 300); frames(g2_scene, 3);   /* a tile area narrower than two splits */
    if (!g2_row_formula("3 children, 14 px wide")) return 0;
    if (!g2_open(720, 500, "A;B", "gy2:v1:H0.500([A],[B])")) return 0;
    gy_offscreen(10, 300); frames(g2_scene, 3);   /* narrower than one split: b's width as the old code gives it */
    {   gy__ir A = gy__tile_area(), b = g2_r("B");
        int aw = gy__clampi((int)((float)(A.w - gy__c.rs.split) * 0.5f), 0, gy__maxi(0, A.w - gy__c.rs.split));
        CHECK(b.w == A.w - aw - gy__c.rs.split && b.w < 0, "2 children at 10 px: b is %d px, want %d", b.w, A.w - aw - gy__c.rs.split); }
    LOG("4 children at 720, 1000, 1540 and 100 %%, 150 %%: the formula, no gap or overlap; tiny rows: no negative width in 3, the old negative b in 2; ");
    return g2_open(720, 500, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])");
}

/* the tree API: one container of arrangement arr, one leaf per name, equal shares */
static void g2_build_row(int arr, const char *names) {
    int c, i;
    for (i = 0; i < GY__TNODES; i++) gy__c.tn[i].used = 0;
    gy__c.tleaf_stale = 1; gy__c.troot = gy__c.tfocus = gy__c.tzoom = -1;
    g2_names(names);
    c = gy__tn_new(0); gy__c.tn[c].arr = arr;
    for (i = 0; i < G.n; i++) { int t = gy__tile_add(G.names[i]), l = gy__tn_new(1); gy__tab_add(l, t); gy__tn_link(c, -1, l, 1.0f / (float)(i + 1)); }
    gy__c.troot = c; gy__c.tfocus = gy__first_leaf(c);
    gy__tlayout(c, gy__tile_area());
}
static void g2_drag(int x0, int y0, int x1, int y1) {
    gy_input_mouse(x0, y0); g2_scene();
    gy_input_button(0, 1); g2_scene();
    gy_input_mouse((x0 + x1) / 2, (y0 + y1) / 2); g2_scene();
    gy_input_mouse(x1, y1); g2_scene(); g2_scene();
    gy_input_button(0, 0); g2_scene();
    gy_input_mouse(-100, -100); frames(g2_scene, 2);
}
static gy__ir g2_kid_r(int p, int i) { return gy__c.tn[gy__tn_kid(p, i)].r; }
static int g2_div_x(int p, int i) { gy__ir r = g2_kid_r(p, i); return r.x + r.w + gy__c.rs.split / 2; }
static int t_g2_nary_locked(void) {
    static const int ws[2] = { 900, 1300 };
    static const float sc[2] = { 1, 1.5f };
    int i, j;
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) {
        gy__ir a, s, b;
        int fx, fr;
        if (!g2_open(ws[i], 500, "A;Side;B", NULL)) return 0;
        gy_tile_rule("Side", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE });
        g2_build_row(GY_H, "A;Side;B");
        gy_scale_set(sc[j]); frames(g2_scene, 3);
        a = g2_r("A"); s = g2_r("Side"); b = g2_r("B");
        fx = (int)(200 * gy__c.scale + 0.5f); fr = gy__tile_area().w - 2 * gy__c.rs.split - fx;
        CHECK(s.w == fx, "%d wide at %.1f: Side %d px, want %d", ws[i], (double)sc[j], s.w, fx);
        CHECK(a.w + b.w == fr && g2_absi(a.w - b.w) <= 1, "%d wide at %.1f: A %d, B %d, the free px %d", ws[i], (double)sc[j], a.w, b.w, fr);
        if (i == 0 && j == 0) {
            char l0[512], l1[512];
            g2_save(l0, sizeof l0);
            gy__c.lock_msg[0] = 0;
            CHECK(!gy__may_div(gy__c.troot, 0) && !strcmp(gy__c.lock_msg, "Locked: Side"), "divider 0 not refused (%s)", gy__c.lock_msg);
            gy__c.lock_msg[0] = 0;
            CHECK(!gy__may_div(gy__c.troot, 1) && !strcmp(gy__c.lock_msg, "Locked: Side"), "divider 1 not refused (%s)", gy__c.lock_msg);
            g2_drag(g2_div_x(gy__c.troot, 0), 250, g2_div_x(gy__c.troot, 0) + 80, 250);
            g2_save(l1, sizeof l1);
            CHECK(!strcmp(l0, l1), "a drag on Side's divider changed the line: %s -> %s", l0, l1);
        }
    }
    {   /* 4 children A, Side, B, C: the divider between B and C still moves, by the mouse's px */
        gy__ir b0, c0, b1, c1;
        int x;
        if (!g2_open(1300, 500, "A;Side;B;C", NULL)) return 0;
        gy_tile_rule("Side", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE });
        g2_build_row(GY_H, "A;Side;B;C");
        frames(g2_scene, 3);
        b0 = g2_r("B"); c0 = g2_r("C"); x = g2_div_x(gy__c.troot, 2);
        g2_drag(x, 250, x + 60, 250);
        b1 = g2_r("B"); c1 = g2_r("C");
        CHECK(g2_absi(b1.w - b0.w - 60) <= 1 && g2_absi(c0.w - c1.w - 60) <= 1 && g2_r("Side").w == 200, "B %d -> %d, C %d -> %d after +60 px", b0.w, b1.w, c0.w, c1.w);
        G2_CHECK_TREE("4 children");
    }
    LOG("Side holds 200 DIPs at 900 and 1300, 100 %% and 150 %%; dividers 0 and 1 refused (line byte-equal); B|C moved 60 px beside it; ");
    return 1;
}

static int t_g2_divider_nary(void) {
    gy__ir r0[4], r1[4];
    int i, x, p;
    if (!g2_open(1540, 500, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])")) return 0;
    p = gy__c.troot;
    for (i = 0; i < 4; i++) r0[i] = g2_kid_r(p, i);
    x = g2_div_x(p, 1);
    g2_drag(x, 250, x + 90, 250);
    for (i = 0; i < 4; i++) r1[i] = g2_kid_r(p, i);
    CHECK(!memcmp(&r0[0], &r1[0], sizeof r0[0]) && !memcmp(&r0[3], &r1[3], sizeof r0[3]), "children 0 and 3 moved");
    CHECK(g2_absi(r1[1].w - r0[1].w - 90) <= 1 && g2_absi(r0[2].w - r1[2].w - 90) <= 1, "child 1 %d -> %d, child 2 %d -> %d after +90", r0[1].w, r1[1].w, r0[2].w, r1[2].w);
    x = g2_div_x(p, 1);
    g2_drag(x, 250, x + 3000, 250);           /* past the end: stops at the minimum size (it comes before 0.9 P) */
    {   gy__ir r3 = g2_kid_r(p, 3);
        CHECK(gy__tiles_short() == 0 && g2_kid_r(p, 2).w >= gy__c.rs.tile_w && !memcmp(&r0[3], &r3, sizeof r3), "a hard drag left a tile at %d px", g2_kid_r(p, 2).w); }
    {   gy__tnode *a = &gy__c.tn[gy__tn_kid(p, 1)], *b = &gy__c.tn[gy__tn_kid(p, 2)];
        float P = a->w + b->w;
        CHECK(a->w <= 0.9f * P + 1e-6f && b->w >= 0.1f * P - 1e-6f, "the shares passed 0.1 P .. 0.9 P"); }
    x = g2_div_x(p, 1);                        /* a double-click: both halves equal */
    gy_input_mouse(x, 250); g2_scene();
    gy_input_button(0, 1); g2_scene(); gy_input_button(0, 0); g2_scene();
    gy_input_button(0, 1); g2_scene(); gy_input_button(0, 0); g2_scene();
    gy_input_mouse(-100, -100); frames(g2_scene, 2);
    CHECK(g2_absi(g2_kid_r(p, 1).w - g2_kid_r(p, 2).w) <= 1, "after a double-click %d and %d px", g2_kid_r(p, 1).w, g2_kid_r(p, 2).w);
    G2_CHECK_TREE("4 children");
    {   /* 2 children: the old formula, to the bit */
        int mx;
        float want;
        if (!g2_open(1540, 500, "A;B", "gy2:v1:H0.500([A],[B])")) return 0;
        p = gy__c.troot;
        x = g2_div_x(p, 0); mx = x + 90;
        g2_drag(x, 250, mx, 250);
        want = gy__clampf((float)(mx - gy__c.tn[p].r.x) / (float)gy__maxi(1, gy__c.tn[p].r.w), 0.1f, 0.9f);
        CHECK(gy__c.tn[gy__c.tn[p].first].w == want && gy__c.tn[gy__c.tn[p].last].w == 1 - want, "2 children: share %.9f, the old formula %.9f", (double)gy__c.tn[gy__c.tn[p].first].w, (double)want);
    }
    LOG("divider 1 of 4 moved 90 px, children 0 and 3 kept; a hard drag stops at the minimum; double-click halves; 2 children: the old ratio to the bit; ");
    return g2_open(1540, 500, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])");
}

static int t_g2_keys_nary(void) {
    int p, i;
    float b0, c0, d0;
    if (!g2_open(1540, 950, "A;B;C;D", "gy2:v1:H0.250,0.250,0.250([A],[B],[C],[D])")) return 0;
    p = gy__c.troot;
    b0 = gy__c.tn[gy__tn_kid(p, 1)].w; c0 = gy__c.tn[gy__tn_kid(p, 2)].w;
    gy_tile_focus("B"); g2_scene();
    key(g2_scene, GY_MOD_ALT, GY_KEY_PLUS);
    CHECK(gy__absf(gy__c.tn[gy__tn_kid(p, 1)].w - b0 - 0.05f) < 1e-5f && gy__absf(c0 - gy__c.tn[gy__tn_kid(p, 2)].w - 0.05f) < 1e-5f, "Alt+= on child 1: %.4f, %.4f", (double)gy__c.tn[gy__tn_kid(p, 1)].w, (double)gy__c.tn[gy__tn_kid(p, 2)].w);
    c0 = gy__c.tn[gy__tn_kid(p, 2)].w; d0 = gy__c.tn[gy__tn_kid(p, 3)].w;
    gy_tile_focus("D"); g2_scene();
    key(g2_scene, GY_MOD_ALT, GY_KEY_PLUS);   /* the last child: the divider before it */
    CHECK(gy__absf(gy__c.tn[gy__tn_kid(p, 3)].w - d0 - 0.05f) < 1e-5f && gy__absf(c0 - gy__c.tn[gy__tn_kid(p, 2)].w - 0.05f) < 1e-5f, "Alt+= on the last child: %.4f, %.4f", (double)gy__c.tn[gy__tn_kid(p, 2)].w, (double)gy__c.tn[gy__tn_kid(p, 3)].w);
    gy_tile_focus("A"); g2_scene();
    for (i = 0; i < 3; i++) key(g2_scene, GY_MOD_ALT, GY_KEY_RIGHT);
    CHECK(g2_focus_is("D"), "Alt+Right 3 times did not reach D");
    for (i = 0; i < 3; i++) key(g2_scene, GY_MOD_ALT, GY_KEY_LEFT);
    CHECK(g2_focus_is("A"), "Alt+Left 3 times did not come back to A");
    {   gy__ir rb = g2_r("B"), rc = g2_r("C"), nb, nc;
        gy_tile_focus("B"); g2_scene();
        key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT);
        nb = g2_r("B"); nc = g2_r("C");
        CHECK(!memcmp(&rb, &nc, sizeof rb) && !memcmp(&rc, &nb, sizeof rc) && g2_focus_is("B"), "Alt+Shift+Right did not swap B and C"); }
    key_tk(g2_scene, GY__TA_FLIP);
    CHECK(gy__c.tn[gy__c.troot].arr == GY_V, "Alt+Shift+F did not flip the row");
    CHECK(G.alt_keys == 0, "%d tile keys reached the app", G.alt_keys);
    G2_CHECK_TREE("keys");
    LOG("Alt+= on child 1 and the last child moved 0.05; Alt+arrows walked 0..3 and back; swap and flip; no key reached the app; ");
    return 1;
}

static int t_g2_version(void) {
    char b[256], c[256];
    if (!g2_open(720, 460, "A;B", NULL)) return 0;
    gy_tiles_version(3);
    CHECK(gy_tiles_load("gy2:v3:H0.500([A],[B])"), "a v3 line did not load at version 3: %s", gy_last_error());
    frames(g2_scene, 2); g2_save(b, sizeof b);
    CHECK(!strncmp(b, "gy2:v3:", 7), "the save at version 3 is %s", b);
    CHECK(!gy_tiles_load("gy2:v2:[A|B]") && strstr(gy_last_error(), "version 2, the app is at 3"), "a v2 line: %s", gy_last_error());
    CHECK(!gy_tiles_load("[A|B]") && strstr(gy_last_error(), "version 1, the app is at 3"), "an old line: %s", gy_last_error());
    g2_save(c, sizeof c);
    CHECK(!strcmp(b, c), "a refused line changed the layout");
    gy_tiles_version(1);
    CHECK(gy_tiles_load("[A|B]"), "an old line at version 1: %s", gy_last_error());
    gy_tiles_version(0);
    CHECK(gy__c.tversion == 1 && strstr(gy_last_error(), "gy_tiles_version: 1..999999"), "version 0 taken (%d)", gy__c.tversion);
    gy_tiles_version(1000000);
    CHECK(gy__c.tversion == 1, "version 1000000 taken");
    gy_shutdown();
    if (!open_at(720, 460)) return 0;
    gy_begin(); gy_end();
    CHECK(gy_tiles_save(b, sizeof b) && b[0] == 0, "an empty layout saves \"%s\"", b);
    CHECK(!gy_tiles_load(""), "\"\" loaded");
    LOG("v3 loads, v2 and old refused at 3 with the reasons; old loads at 1; 0 and 1000000 refused; empty saves \"\"; ");
    return g2_open(720, 460, "A;B", "gy2:v1:H0.500([A],[B])");
}

static int t_g2_hostile_load(void) {
    static const char *const lines[] = { "gy2:v1:H0.700,0.200([Main],[Log],[Side])", "gy2:v1:T0.500([Main],[Side])",
                                         "gy2:v1:S0.500([Main],[Side])", "gy2:v1:[Main|Side]*1" };
    int i;
    for (i = 0; i < 4; i++) {
        gy__ir r0, r1;
        char b[512];
        if (!l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE)) return 0;
        r0 = l1_r("Side");
        CHECK(gy_tiles_load(lines[i]), "%s did not load: %s", lines[i], gy_last_error());
        frames(l1_scene, 3);
        r1 = l1_r("Side");
        g2_save(b, sizeof b);
        CHECK(gy__c.tn[l1_leaf("Side")].ntabs == 1 && gy__tn_shown(l1_leaf("Side")) && !memcmp(&r0, &r1, sizeof r0) && r1.x == 4 && r1.w == 200,
              "%s: Side at %d,%d %dx%d (want %d,%d %dx%d), line %s", lines[i], r1.x, r1.y, r1.w, r1.h, r0.x, r0.y, r0.w, r0.h, b);
        CHECK(strstr(b, "[Side]") && !strstr(b, "T0.") && !strstr(b, "S0."), "%s: the save %s holds Side in a hider or a stack", lines[i], b);
        G2_CHECK_TREE(lines[i]);
    }
    LOG("4 hostile gy2 lines: Side back at x 4, 200 px, alone and shown; ");
    return 1;
}

/* --- the new public calls ------------------------------------------------------------------------- */
static int t_g2_api(void) {
    char l0[512], l1[512];
    int p;
    if (!g2_open(1540, 950, "A;B;C", "gy2:v1:H0.333,0.333([A],[B],[C])")) return 0;
    p = gy__c.troot;
    CHECK(gy_tile_arrange("B", GY_ARR_V) && gy__c.tn[p].arr == GY_V, "arrange to V");
    CHECK(gy_tile_arrange("B", GY_ARR_H), "arrange back to H");
    g2_save(l0, sizeof l0);
    CHECK(gy_tile_arrange("B", GY_ARR_TABBED) && gy__c.tn[gy__c.troot].arr == GY_ARR_TABBED && gy__c.tn[gy__c.troot].nkids == 3, "arrange to TABBED (no fold)");
    g2_save(l1, sizeof l1);
    CHECK(strstr(l1, ":T0.333,0.333*1("), "the TABBED save is %s", l1);
    CHECK(gy_tile_arrange("B", GY_ARR_STACKED) && gy__c.tn[gy__c.troot].active == 1, "arrange to STACKED keeps the active child");
    g2_save(l1, sizeof l1);
    CHECK(strstr(l1, ":S0.333,0.333*1("), "the STACKED save is %s", l1);
    CHECK(gy_tile_arrange("B", GY_ARR_H), "back to H");
    g2_save(l1, sizeof l1);
    CHECK(!strcmp(l0, l1), "the shares changed: %s -> %s", l0, l1);
    CHECK(!gy_tile_arrange("B", GY__ARR_TOP + 1) && !gy_tile_arrange("B", -1), "arr %d or -1 taken", GY__ARR_TOP + 1);   /* T2: 4 in gytest, 9 in gytest_full */
    G2_CHECK_TREE("arrange");
    {   /* a MOVE-locked tile's row */
        if (!g2_open(1540, 950, "A;B;C", NULL)) return 0;
        gy_tile_rule("B", (gy_rule){ .lock = GY_LOCK_MOVE });
        g2_build_row(GY_H, "A;B;C"); frames(g2_scene, 2);
        gy__c.lock_msg[0] = 0;
        CHECK(!gy_tile_arrange("A", GY_ARR_V) && strstr(gy__c.lock_msg, "Locked:"), "a row with a MOVE tile was arranged (%s)", gy__c.lock_msg);
    }
    {   /* the stale active: a hider made H, a child closed, made a hider again naming a tile */
        int k;
        for (k = 0; k < 2; k++) {
            if (!g2_open(1540, 950, "A;B;C;D", "gy2:v1:T0.250,0.250,0.250*3([A],[B],[C],[D])")) return 0;
            CHECK(gy_tile_arrange("A", GY_ARR_H), "T to H");
            gy_tile_close("C"); frames(g2_scene, 2);
            CHECK(gy_tile_arrange(k ? "D" : "B", GY_ARR_TABBED), "H to T again");
            CHECK(gy__c.tn[gy__c.troot].active == (k ? 2 : 1) && g2_shown(k ? "D" : "B"), "active %d after naming %s", gy__c.tn[gy__c.troot].active, k ? "D" : "B");
            frames(g2_scene, 2);
            G2_CHECK_TREE("stale active");
        }
    }
    {   /* gy_tile_rect in DIPs; 0 for a hidden tab and a hidden branch */
        gy_rect r;
        gy__ir px;
        if (!g2_open(1540, 950, "A;B;C;D", "gy2:v1:H0.500([A|D],T0.500([B],[C]))")) return 0;
        gy_scale_set(1.5f); frames(g2_scene, 3);
        CHECK(gy_tile_rect("A", &r) && gy__tile_rect_px("A", &px), "A not shown");
        CHECK(gy__absf(r.x - (float)px.x / 1.5f) <= 0.5f && gy__absf(r.w - (float)px.w / 1.5f) <= 0.5f && gy__absf(r.h - (float)px.h / 1.5f) <= 0.5f, "gy_tile_rect is not the px rect / 1.5");
        CHECK(!gy_tile_rect("D", &r) && !gy_tile_rect("C", &r) && gy_tile_rect("B", &r), "a hidden tab or branch gave a rect");
    }
    LOG("V, TABBED (no fold), STACKED (active kept), back to H byte-equal; MOVE refused; stale active fixed; rects in DIPs; ");
    return g2_open(1540, 950, "A;B;C", "gy2:v1:T0.333,0.333*1([A],[B],[C])");
}

/* --- the pools: 64 tiles, 16 tabs, depth 64 ----------------------------------------------------- */
static void g2_chain(char *b, int cap, int n, const char *arr, int hider_star) {   /* H0.500([T0],H0.500([T1],...[Tn-1])...) */
    int at = snprintf(b, (size_t)cap, "gy2:v1:"), k;
    for (k = 0; k < n - 1; k++) at += snprintf(b + at, (size_t)(cap - at), "%s0.500%s([T%d],", arr, hider_star ? "*1" : "", k);
    at += snprintf(b + at, (size_t)(cap - at), "[T%d]", n - 1);
    for (k = 0; k < n - 1; k++) at += snprintf(b + at, (size_t)(cap - at), ")");
}
static char g2_names64[64 * 8];
static const char *g2_tnames(int n) { int k, at = 0; for (k = 0; k < n; k++) at += sprintf(g2_names64 + at, "%sT%d", k ? ";" : "", k); return g2_names64; }
static int t_g2_pools(void) {
    char *a = g2_big[0], *b = g2_big[1], *c = g2_big[2];
    int k, n0;
    if (!g2_open(1540, 950, g2_tnames(64), NULL)) return 0;
    for (k = 0; k < 64; k++) { char nm[8]; sprintf(nm, "T%d", k); CHECK(g2_leaf(nm) >= 0, "T%d not placed", k); }
    CHECK(gy__tiles_short() == 0, "a shown tile is %d px under the minimum", gy__tiles_short());
    CHECK(!strstr(gy_last_error(), "64 tiles"), "an error with 64 tiles: %s", gy_last_error());
    n0 = gy__c.ntl; g2_save(a, 40000);
    {   int r; gy_begin(); r = gy_tile("T64"); gy_end();
        g2_save(b, 40000);
        CHECK(!r && strstr(gy_last_error(), "64 tiles at most") && gy__c.ntl == n0 && !strcmp(a, b), "a 65th tile: %d, %s", r, gy_last_error()); }
    if (!g2_open(1540, 950, g2_tnames(64), a)) return 0;   /* a 64-tile line saves and reloads byte-equal */
    g2_save(b, 40000);
    CHECK(!strcmp(a, b), "the 64-tile line reloads as another one");
    {   /* a 16-tab stack loads; a 17th by a drop is refused; a 17-name line is refused */
        char l16[512];
        int at = snprintf(l16, sizeof l16, "gy2:v1:H0.500([");
        for (k = 0; k < 16; k++) at += snprintf(l16 + at, sizeof l16 - at, "%sT%d", k ? "|" : "", k);
        snprintf(l16 + at, sizeof l16 - at, "],[T16])");
        if (!g2_open(1540, 950, g2_tnames(17), l16)) return 0;
        CHECK(gy__c.tn[g2_leaf("T0")].ntabs == 16, "the 16-tab stack has %d tabs", gy__c.tn[g2_leaf("T0")].ntabs);
        g2_save(a, 40000);
        {   gy__ir s = g2_r("T16"), d = g2_r("T0");
            g2_drag(s.x + 20, s.y + gy__c.rs.title / 2, d.x + d.w / 2, d.y + d.h / 2); }
        g2_save(b, 40000);
        CHECK(!strcmp(a, b), "a 17th tab was dropped in: %s", b);
        snprintf(l16, sizeof l16, "gy2:v1:[");   /* a lone stack of 17 names */
        at = 8;
        for (k = 0; k < 17; k++) at += snprintf(l16 + at, sizeof l16 - at, "%sT%d", k ? "|" : "", k);
        snprintf(l16 + at, sizeof l16 - at, "]");
        CHECK(!gy_tiles_load(l16) && strstr(gy_last_error(), "17 tabs"), "a 17-name stack: %s", gy_last_error());
    }
    {   /* automatic placement stops a stack at 8, a tab_of rule too */
        if (!g2_open(1540, 950, "X", NULL)) return 0;
        for (k = 0; k < 9; k++) { char nm[8]; sprintf(nm, "U%d", k); gy_tile_rule(nm, (gy_rule){ .tab_of = "X" }); }
        g2_names("X;U0;U1;U2;U3;U4;U5;U6;U7;U8"); frames(g2_scene, 3);
        CHECK(gy__c.tn[g2_leaf("X")].ntabs == 8 && g2_leaf("U8") != g2_leaf("X") && g2_leaf("U8") >= 0, "tab_of: the stack has %d tabs, U8 in leaf %d", gy__c.tn[g2_leaf("X")].ntabs, g2_leaf("U8"));
    }
    {   /* depth 64: the tree API and a typed line give the same line, which reloads byte-equal */
        int leaf;
        if (!g2_open(1540, 950, g2_tnames(64), NULL)) return 0;
        for (k = 0; k < GY__TNODES; k++) gy__c.tn[k].used = 0;
        gy__c.tleaf_stale = 1;
        gy__c.troot = leaf = gy__tn_new(1); gy__tab_add(leaf, gy__tile_add("T0"));
        for (k = 1; k < 64; k++) {
            char nm[8];
            int nl = gy__tn_new(1);
            sprintf(nm, "T%d", k);
            gy__tab_add(nl, gy__tile_add(nm));
            CHECK(gy__tn_wrap(leaf, GY_H, nl, 1, 0.5f) >= 0, "the wrap %d failed", k);
            leaf = nl;
        }
        gy__c.tfocus = gy__first_leaf(gy__c.troot);
        G2_CHECK_TREE("the depth-64 chain");
        g2_save(a, 40000);
        g2_chain(b, 40000, 64, "H", 0);
        CHECK(!strcmp(a, b), "the tree API chain saves %s", a);
        CHECK(gy_tiles_load(b), "the depth-64 line: %s", gy_last_error());
        g2_save(c, 40000);
        CHECK(!strcmp(b, c), "the depth-64 line reloads as another one");
    }
    {   /* the fullest lock case: 64 tiles, two SIZE tiles each stacked with another (62 leaves, 123 nodes) */
        int at = snprintf(a, 40000, "gy2:v1:");
        gy__ir A;
        if (!g2_open(1540, 950, "L1;R1", NULL)) return 0;
        gy_tile_rule("L1", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE });
        gy_tile_rule("R1", (gy_rule){ .side = GY_SIDE_RIGHT, .w = 200, .lock = GY_LOCK_SIZE });
        {   /* a chain of 62 leaves: [L1|T0], [R1|T1], then T2..T61 */
            at = snprintf(a, 40000, "gy2:v1:");
            for (k = 0; k < 61; k++) {
                if (k == 0) at += snprintf(a + at, 40000 - at, "V0.500([L1|T0],");
                else if (k == 1) at += snprintf(a + at, 40000 - at, "V0.500([R1|T1],");
                else at += snprintf(a + at, 40000 - at, "V0.500([T%d],", k);
            }
            at += snprintf(a + at, 40000 - at, "[T61]");
            for (k = 0; k < 61; k++) at += snprintf(a + at, 40000 - at, ")");
        }
        {   char nm[64 * 8];
            snprintf(nm, sizeof nm, "L1;R1;%s", g2_tnames(62));
            g2_names(nm); }
        CHECK(gy_tiles_load(a), "the fullest lock line: %s", gy_last_error());
        frames(g2_scene, 3);
        A = gy__tile_area();
        CHECK(gy__c.tn[g2_leaf("L1")].ntabs == 1 && gy__c.tn[g2_leaf("R1")].ntabs == 1, "a locked tile still shares its stack");
        CHECK(g2_r("L1").x == A.x && g2_r("R1").x + g2_r("R1").w == A.x + A.w, "the locked tiles are not at their sides");
        G2_CHECK_TREE("the fullest lock case");
    }
    {   /* a short buffer */
        char s[8];
        if (!g2_open(720, 460, "A;B", "gy2:v1:H0.500([A],[B])")) return 0;
        memset(s, 'x', sizeof s);
        CHECK(!gy_tiles_save(s, sizeof s) && !memcmp(s, "xxxxxxxx", 8) && strstr(gy_last_error(), "needs 23 bytes"), "a short buffer: not 0, or written (T4: a loud refusal writes nothing)");
    }
    LOG("64 tiles placed, a 65th refused; 16 tabs load, a 17th refused (drop and line); stacks stop at 8, tab_of too; depth 64 both ways; the fullest lock line; short buffer; ");
    return g2_open(1540, 950, g2_tnames(17), NULL);
}

/* --- tidy-up and the share rule ------------------------------------------------------------------- */
static int t_g2_norm(void) {
    char a[2048], b[2048];
    int k;
    if (!g2_open(1540, 950, "A;B;C", "gy2:v1:T0.500*1([A],[B|C]*1)")) return 0;
    g2_save(a, sizeof a);
    CHECK(!strcmp(a, "gy2:v1:T0.500*1([A],[B|C]*1)"), "no fold: saved %s", a);
    if (!g2_open(1540, 950, "A;B", "gy2:v1:H0.500([A],[B])")) return 0;
    gy_tile_close("B"); frames(g2_scene, 2); g2_save(a, sizeof a);
    CHECK(!strcmp(a, "gy2:v1:[A]"), "a 2-child split losing a child saves %s", a);
    {   /* 3 children at 720 losing the middle: by px */
        gy__ir a0, c0, a1, c1;
        if (!g2_open(720, 460, "A;B;C", "gy2:v1:H0.333,0.333([A],[B],[C])")) return 0;
        a0 = g2_r("A"); c0 = g2_r("C"); k = g2_r("B").w;
        gy_tile_close("B"); frames(g2_scene, 2);
        a1 = g2_r("A"); c1 = g2_r("C");
        CHECK(g2_absi(a1.w - a0.w) <= 1 && a1.x == a0.x && g2_absi(c1.w - (c0.w + k + gy__c.rs.split)) <= 1, "A %d -> %d, C %d -> %d (B was %d)", a0.w, a1.w, c0.w, c1.w, k);
        G2_CHECK_TREE("by px");
    }
    {   /* the same row with a SIZE-locked first child */
        float w0;
        int px0;
        if (!g2_open(1540, 460, "A;B;C", NULL)) return 0;
        gy_tile_rule("A", (gy_rule){ .w = 300, .lock = GY_LOCK_SIZE });
        g2_build_row(GY_H, "A;B;C"); frames(g2_scene, 2);
        w0 = gy__c.tn[g2_leaf("A")].w; px0 = g2_r("A").w;
        gy_tile_close("B"); frames(g2_scene, 2);
        CHECK(g2_r("A").w == px0 && gy__absf(gy__c.tn[g2_leaf("A")].w + gy__c.tn[g2_leaf("C")].w - 1) < 1e-5f, "the fixed child: %d -> %d px, shares %.3f + %.3f", px0, g2_r("A").w, (double)gy__c.tn[g2_leaf("A")].w, (double)gy__c.tn[g2_leaf("C")].w);
        (void)w0;
        G2_CHECK_TREE("a fixed child");
    }
    {   /* a 4-child TABBED container losing a hidden child: by shares; back to H the kept sizes */
        if (!g2_open(1540, 950, "A;B;C;D", "gy2:v1:T0.300,0.200,0.200([A],[B],[C],[D])")) return 0;
        gy_tile_close("C"); frames(g2_scene, 2); g2_save(a, sizeof a);
        CHECK(!strcmp(a, "gy2:v1:T0.300,0.200([A],[B],[D])"), "losing a hidden child saves %s", a);
        CHECK(gy__absf(gy__c.tn[g2_leaf("D")].w - 0.5f) < 1e-5f, "D did not gain C's share (%.3f)", (double)gy__c.tn[g2_leaf("D")].w);
        CHECK(gy_tile_arrange("A", GY_ARR_H), "back to H");
        frames(g2_scene, 2); g2_save(a, sizeof a);
        CHECK(!strcmp(a, "gy2:v1:H0.300,0.200([A],[B],[D])"), "back to H saves %s", a);
        G2_CHECK_TREE("by shares");
    }
    {   /* a row of 5, a divider dragged hard left: no share under the minimum */
        int c;
        if (!g2_open(1540, 950, "A;B;C;D;E", "gy2:v1:H0.200,0.200,0.200,0.200([A],[B],[C],[D],[E])")) return 0;
        g2_drag(g2_div_x(gy__c.troot, 0), 400, 0, 400);
        for (c = gy__c.tn[gy__c.troot].first; c >= 0; c = gy__c.tn[c].next) CHECK(gy__c.tn[c].w >= GY__SHARE_MIN(5), "a share %.4f under the minimum", (double)gy__c.tn[c].w);
        G2_CHECK_TREE("5 children");
    }
    {   /* 30 children whose shares round up: the last child's guard keeps the written line valid */
        char nm[30 * 8];
        int at = 0, p, c;
        for (k = 0; k < 30; k++) at += sprintf(nm + at, "%sT%d", k ? ";" : "", k);
        if (!g2_open(1540, 950, nm, NULL)) return 0;
        g2_build_row(GY_H, nm);
        p = gy__c.troot;
        for (c = gy__c.tn[p].first, k = 0; c >= 0; c = gy__c.tn[c].next, k++) gy__c.tn[c].w = k < 29 ? 0.03345f : 1 - 29 * 0.03345f;
        gy__tn_shares(p);
        G2_CHECK_TREE("30 children");
        g2_save(a, sizeof a);
        {   const char *q = strchr(a + 7, 'H') + 1;
            float sum = 0;
            for (k = 0; k < 29; k++) { float v = (float)atof(q); CHECK(v >= GY__SHARE_MIN(30) - 1e-6f, "a written share %.3f", (double)v); sum += v; q = strchr(q, k < 28 ? ',' : '(') + 1; }
            CHECK(1 - sum >= GY__SHARE_MIN(30) - 1e-4f, "the last child's remainder %.4f is under the minimum", (double)(1 - sum)); }
        CHECK(gy_tiles_load(a), "the 30-child line: %s", gy_last_error());
        g2_save(b, sizeof b);
        CHECK(!strcmp(a, b), "save, load, save differs");
    }
    {   /* arrange to TABBED, to STACKED and back: shares byte-equal */
        if (!g2_open(1540, 950, "A;B;C", "gy2:v1:H0.250,0.300([A],[B],[C])")) return 0;
        CHECK(gy_tile_arrange("A", GY_ARR_TABBED) && gy_tile_arrange("A", GY_ARR_STACKED) && gy_tile_arrange("A", GY_ARR_H), "arrange");
        g2_save(a, sizeof a);
        CHECK(!strcmp(a, "gy2:v1:H0.250,0.300([A],[B],[C])"), "the shares after arranging: %s", a);
        G2_CHECK_TREE("arrange");
    }
    LOG("no fold; collapse; unlink by px (A kept, C grew by B + split), beside a fixed child, by shares in a hider; 5 children at the minimum; 30-child guard; arrange keeps shares; ");
    return g2_open(1540, 950, "A;B;C;D", "gy2:v1:T0.100,0.200,0.300*1([A],[B],[C],[D])");
}

/* --- TABBED and STACKED ---------------------------------------------------------------------------- */
static int g2_hider_n(void) { int n; for (n = 0; n < GY__TNODES; n++) if (gy__c.tn[n].used && !gy__c.tn[n].leaf && GY__HIDES(n)) return n; return -1; }
static int g2_list_rows(char rows[][64], int max) {   /* the open tile list's rows, as gy__tlist_label gives them */
    int L = gy__c.tmore_leaf, n, i, fl;
    if (!gy__more_is_open() || L < 0) return 0;
    n = gy__mini(gy__tlist_rows(L), max);
    for (i = 0; i < n; i++) { const char *s = gy__tlist_label((void *)(intptr_t)L, i, &fl); snprintf(rows[i], 64, "%s", fl & GY__MORE_DIVIDER ? "-" : s); }
    return n;
}
static int g2_rows_are(const char *want) {   /* "A;-;A +1;C" */
    char rows[32][64], got[512];
    int n = g2_list_rows(rows, 32), i, at = 0;
    got[0] = 0;
    for (i = 0; i < n; i++) at += snprintf(got + at, sizeof got - at, "%s%s", i ? ";" : "", rows[i]);
    if (strcmp(got, want)) { LOG("the list rows are \"%s\", want \"%s\"; ", got, want); return 0; }
    return 1;
}
static const char *g2_focus_name(void) { int f = gy__c.tfocus; return f >= 0 ? gy__c.tl[gy__c.tn[f].tabs[gy__c.tn[f].active]].name : "-"; }
static int t_g2_tabbed(void) {
    int h, x, y, i;
    if (!g2_open(1540, 950, "A;B;C", "gy2:v1:T0.500*1(H0.500([A],[B]),[C])")) return 0;
    CHECK(g2_text("A +1", 0, 0, &x, &y) && g2_text("C", 0, 0, &x, &y), "the strip does not read \"A +1\" and \"C\"");
    CHECK(g2_shown("C") && !g2_shown("A") && !g2_shown("B") && g2_is_zero(g2_r("A")) && g2_is_zero(g2_r("B")), "only C is shown, A and B have no rect");
    h = g2_hider_n();
    if (!g2_click_text("A +1", 0, 0)) return 0;
    CHECK(g2_shown("A") && g2_shown("B") && g2_r("A").y == gy__c.tn[h].body.y && g2_r("A").x < g2_r("B").x && g2_focus_is("A"), "a click on \"A +1\": A and B side by side in the body, focus on A");
    gy_tile_focus("C"); g2_scene();
    CHECK(g2_shown("C") && !g2_shown("A"), "gy_tile_focus(\"C\") did not show C");
    key_tk(g2_scene, GY__TA_TAB);           /* C has one tab: the hider steps (odometer) */
    CHECK(g2_shown("A") && g2_focus_is("A"), "Alt+Shift+N on C: %s focused", g2_focus_name());
    key_tk(g2_scene, GY__TA_TAB);
    CHECK(g2_shown("C") && g2_focus_is("C"), "Alt+Shift+N on A: %s focused", g2_focus_name());
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    CHECK(gy__more_is_open(), "Alt+Shift+T did not open the list");
    if (!g2_rows_are("C;-;A +1;C")) return 0;
    key(g2_scene, 0, GY_KEY_DOWN); key(g2_scene, 0, GY_KEY_ENTER);
    CHECK(!gy__more_is_open() && g2_shown("A") && g2_focus_is("A"), "Down, Enter on \"A +1\" did not show branch 0");
    {   /* after the list closes by Esc, an Up reaches the app, Alt+Left the tiles */
        int up0;
        key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T'); key(g2_scene, 0, GY_KEY_ESC);
        CHECK(!gy__more_is_open() && gy__c.more_nkeys == 0, "Esc did not close the list");
        up0 = G.up; key(g2_scene, 0, GY_KEY_UP);
        CHECK(G.up == up0 + 1, "an Up after Esc did not reach the app");
        gy_tile_focus("B"); g2_scene();
        key(g2_scene, GY_MOD_ALT, GY_KEY_LEFT);
        CHECK(g2_focus_is("A"), "Alt+Left after the list closed did not move the focus");
    }
    {   /* nested: from A, Alt+Shift+N gives B, C, A; the list holds both hiders, innermost first */
        static const char *const order = "BCA";
        if (!g2_open(1540, 950, "A;B;C", "gy2:v1:T0.500(T0.500([A],[B]),[C])")) return 0;
        gy_tile_focus("A"); g2_scene();
        for (i = 0; i < 3; i++) { char want[2] = { order[i], 0 }; key_tk(g2_scene, GY__TA_TAB); CHECK(g2_focus_is(want) && g2_shown(want), "nested Alt+Shift+N %d: %s, want %s", i, g2_focus_name(), want); }
        key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
        if (!g2_rows_are("A;-;A;B;-;A +1;C")) return 0;
        key(g2_scene, 0, GY_KEY_END); key(g2_scene, 0, GY_KEY_ENTER);
        CHECK(g2_shown("C") && g2_focus_is("C"), "picking \"C\" did not show [C]");
    }
    {   /* STACKED in TABBED, three levels: every leaf by Alt+Shift+N alone */
        int seen = 0;
        if (!g2_open(1540, 950, "A;B;C;D;E", "gy2:v1:T0.500(S0.500([A],[B]),T0.500([C],S0.500([D],[E])))")) return 0;
        gy_tile_focus("A"); g2_scene();
        for (i = 0; i < 5; i++) { seen |= 1 << (g2_focus_name()[0] - 'A'); CHECK(gy__tn_shown(gy__c.tfocus), "the focus on a hidden leaf"); key_tk(g2_scene, GY__TA_TAB); }
        CHECK(seen == 31 && g2_focus_is("A"), "Alt+Shift+N reached %x of the 5 leaves, ends on %s", seen, g2_focus_name());
    }
    {   /* STACKED: three title rows, the shown one navy, B in the body */
        int s, need, mx = 0, c;
        if (!g2_open(1540, 950, "A;B;C", "gy2:v1:S0.333,0.333*1([A],[B],[C])")) return 0;
        s = g2_hider_n();
        CHECK(g2_shown("B") && g2_r("B").y == gy__c.tn[s].r.y + 3 * gy__c.rs.title, "B is not under the three rows");
        CHECK(g2_text("A", 0, 0, &x, &y) && g2_text("C", 0, 0, &x, &y), "the rows do not read A and C");
        if (!g2_click_text("C", 0, 0)) return 0;
        CHECK(g2_shown("C") && g2_focus_is("C"), "a click on row 2 did not show C");
        for (i = 0, x = 0; i < 12 && !x; i++) {   /* Tab to row 0, Enter */
            key(g2_scene, 0, GY_KEY_TAB);
            if (gy__c.kfocus == gy__id3(GY__K_SROW, s, 0)) { key(g2_scene, 0, GY_KEY_ENTER); x = 1; }
        }
        CHECK(x && g2_shown("A"), "Tab did not reach row 0, or Enter did not show A");
        gy_tile_focus("A"); g2_scene();
        key_tk(g2_scene, GY__TA_TAB); CHECK(g2_focus_is("B"), "Alt+Shift+N A -> %s", g2_focus_name());
        key_tk(g2_scene, GY__TA_TAB); CHECK(g2_focus_is("C"), "Alt+Shift+N B -> %s", g2_focus_name());
        need = gy__tneed(s, GY_V);
        for (c = gy__c.tn[s].first; c >= 0; c = gy__c.tn[c].next) mx = gy__maxi(mx, gy__tneed(c, GY_V));
        CHECK(need == mx + 3 * gy__c.rs.title, "the STACKED need on V is %d, want %d", need, mx + 3 * gy__c.rs.title);
    }
    {   /* 100 random Alt+arrows never land on a hidden leaf */
        static const int ks[4] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN };
        unsigned rs = 99;
        if (!g2_open(1540, 950, "A;B;C;D;E", "gy2:v1:H0.500(T0.500(V0.500([A],[B]),[C]),S0.500([D],[E]))")) return 0;
        for (i = 0; i < 100; i++) { rs = rs * 1103515245u + 12345u; key(g2_scene, GY_MOD_ALT, ks[(rs >> 16) % 4]); CHECK(gy__tn_shown(gy__c.tfocus), "Alt+arrow %d put the focus on a hidden leaf", i); }
    }
    {   /* zoom follows the focus through Alt+Shift+N; nothing of a hider takes a click or a Tab while zoomed */
        int stops = 0, k0;
        if (!g2_open(1540, 950, "A;B;C", "gy2:v1:T0.500(H0.500([A],[B]),[C])")) return 0;
        gy_tile_focus("A"); g2_scene();
        key_tk(g2_scene, GY__TA_ZOOM);
        CHECK(gy__c.tzoom == g2_leaf("A"), "Alt+Shift+Z did not zoom A");
        key_tk(g2_scene, GY__TA_TAB);           /* A (one tab, in a row): the hider steps to C */
        CHECK(gy__c.tzoom == g2_leaf("C") && g2_shown("C"), "the zoom did not follow the focus to C (tzoom %d)", gy__c.tzoom);
        h = g2_hider_n();
        k0 = gy__c.tn[h].active;
        click_at(g2_scene, gy__c.tn[h].r.x + 30, gy__c.tn[h].r.y + gy__c.rs.title / 2);
        CHECK(gy__c.tn[h].active == k0, "a click on the strip switched branches while zoomed");
        for (i = 0; i < 6; i++) { key(g2_scene, 0, GY_KEY_TAB); if (gy__c.kfocus == gy__id3(GY__K_MORE, h, 1) || gy__c.kfocus == gy__id3(GY__K_TTAB, h, 0)) stops++; }
        CHECK(!stops, "Tab stopped on the hider's strip while zoomed");
        key_tk(g2_scene, GY__TA_ZOOM);
    }
    {   /* active upkeep: closing child 0 keeps the shown branch; closing the shown one shows the next */
        if (!g2_open(1540, 950, "A;B;C;D", "gy2:v1:T0.250,0.250,0.250*2([A],[B],[C],[D])")) return 0;
        h = g2_hider_n();
        gy_tile_close("A"); frames(g2_scene, 2);
        CHECK(gy__c.tn[h].active == 1 && g2_shown("C"), "closing child 0: active %d", gy__c.tn[h].active);
        gy_tile_focus("C"); g2_scene();
        gy_tile_close("C"); frames(g2_scene, 2);
        CHECK(g2_shown("D") && g2_focus_is("D"), "closing the shown child: %s shown and focused", g2_focus_name());
        G2_CHECK_TREE("active upkeep");
    }
    {   /* a hider made by gy_tile_arrange has a higher index than its first child; it draws under it */
        if (!g2_open(1540, 950, "A;B;C", NULL)) return 0;
        CHECK(gy_tile_arrange("A", GY_ARR_TABBED), "arrange");
        frames(g2_scene, 3);
        h = g2_hider_n();
        CHECK(h > g2_leaf("A") || h > g2_leaf("B"), "the hider is not above its first child in index");
        CHECK(g2_text("A", 0, gy__c.tn[h].body.y, &x, &y), "the shown child's title bar is not drawn");
    }
    LOG("TABBED: labels, branch by click, focus, Alt+Shift+N odometer, list rows and pick; nested and 3 levels by keys; STACKED rows, Tab, need; focus never hidden; zoom follows; active upkeep; chrome order; ");
    return g2_open(1540, 950, "A;B;C;D;E", "gy2:v1:H0.500(T0.500*1(V0.500([A],[B]),[C]),S0.500*1([D],[E]))");
}

static int t_g2_tabbed_locks(void) {
    int p;
    char a[1024], b[1024];
#define TL_OPEN(line) do { if (!g2_open(1540, 950, "Side;Main;A;B", line)) return 0; } while (0)
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
    memset(&G, 0, sizeof G);
    /* (a) focus inside a TABBED branch, then open Pad (TABS): beside the container, not in it */
    if (!g2_open(1540, 950, "Main;A;B", "gy2:v1:T0.500(H0.500([A],[B]),[Main])")) return 0;
    gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_TABS });
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE });
    gy_tile_focus("A"); g2_scene();
    g2_names("Main;A;B;Pad"); frames(g2_scene, 3);
    CHECK(g2_leaf("Pad") >= 0 && !gy__tn_under_hider(g2_leaf("Pad")) && gy__c.tn[g2_leaf("Pad")].ntabs == 1, "(a) Pad went into the tabbed container");
    G2_CHECK_TREE("(a)");
    /* (b) a line with Pad as a TABBED branch, and as a STACKED branch: placed outside */
    {   static const char *const lines[2] = { "gy2:v1:T0.500([Main],[Pad])", "gy2:v1:S0.500([Main],[Pad])" };
        int i;
        for (i = 0; i < 2; i++) {
            CHECK(gy_tiles_load(lines[i]), "(b) %s: %s", lines[i], gy_last_error());
            CHECK(g2_leaf("Pad") >= 0 && !gy__tn_under_hider(g2_leaf("Pad")), "(b) %s: Pad stayed in the hider", lines[i]);
            G2_CHECK_TREE("(b)");
        }
    }
    /* (c) Alt+Shift+arrow swapping Pad's leaf with a leaf in a branch: refused */
    if (!g2_open(1540, 950, "Main;A;B;Pad", "gy2:v1:H0.500([Pad],T0.500([A],[B]))")) return 0;
    gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_TABS });
    g2_save(a, sizeof a);
    gy_tile_focus("Pad"); g2_scene();
    gy__c.lock_msg[0] = 0;
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT);
    g2_save(b, sizeof b);
    CHECK(!strcmp(a, b) && !strcmp(gy__c.lock_msg, "Locked: Pad"), "(c) the swap was not refused: %s, \"%s\"", b, gy__c.lock_msg);
    /* (d) a title drop of Pad into a branch's stack: refused */
    {   gy__ir s = g2_r("Pad"), d = g2_r("A");
        g2_drag(s.x + 20, s.y + gy__c.rs.title / 2, d.x + d.w / 2, d.y + d.h / 2);
        g2_save(b, sizeof b);
        CHECK(!strcmp(a, b), "(d) Pad was dropped into a branch: %s", b); }
    /* (e) T1's gate */
    p = g2_hider_n();
    CHECK(!gy__may_insert(p, -1, g2_leaf("Pad")), "(e) gy__may_insert into a hider took Pad");
    /* (f) arrange to TABBED and STACKED over a MOVE | SIZE tile */
    if (!g2_open(1540, 950, "Side;Main;Log", NULL)) return 0;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE });
    gy_tiles_reset(); frames(g2_scene, 3);
    CHECK(!gy_tile_arrange("Side", GY_ARR_TABBED) && !gy_tile_arrange("Side", GY_ARR_STACKED), "(f) a container holding Side was made a hider");
    /* (g) gy_tile_rule giving TABS to a tile in a branch, and to a tile sharing a stack: it leaves */
    if (!g2_open(1540, 950, "Main;A;B;C", "gy2:v1:H0.500([Main|C],T0.500([A],[B]))")) return 0;
    gy_tile_rule("A", (gy_rule){ .lock = GY_LOCK_TABS });
    CHECK(!gy__tn_under_hider(g2_leaf("A")), "(g) A stayed in the hider");
    gy_tile_rule("C", (gy_rule){ .lock = GY_LOCK_TABS });
    CHECK(gy__c.tn[g2_leaf("C")].ntabs == 1, "(g) C still shares its stack");
    G2_CHECK_TREE("(g)");
    /* (h) a window so small no leaf can split, then open Pad: never stacked */
    if (!g2_open(330, 240, "Main;A;B", NULL)) return 0;
    gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_TABS });
    g2_names("Main;A;B;Pad"); frames(g2_scene, 3);
    CHECK(g2_leaf("Pad") < 0 || gy__c.tn[g2_leaf("Pad")].ntabs == 1, "(h) Pad was stacked into a leaf");
    G2_CHECK_TREE("(h)");
    /* (i) Pad with a tab_of rule: placed as if it had none */
    if (!g2_open(1540, 950, "Main", NULL)) return 0;
    gy_tile_rule("Pad", (gy_rule){ .tab_of = "Main", .lock = GY_LOCK_TABS });
    g2_names("Main;Pad"); frames(g2_scene, 3);
    CHECK(g2_leaf("Pad") != g2_leaf("Main"), "(i) Pad was stacked by its tab_of");
    /* (j) tab_of naming the TABS-locked Pad, or a SPLIT-locked tile: not stacked; Side (MOVE) by tab_of into a branch: not */
    gy_tile_rule("Sp", (gy_rule){ .lock = GY_LOCK_SPLIT });
    gy_tile_rule("U1", (gy_rule){ .tab_of = "Pad" });
    gy_tile_rule("U2", (gy_rule){ .tab_of = "Sp" });
    g2_names("Main;Pad;Sp;U1;U2"); frames(g2_scene, 3);
    CHECK(g2_leaf("U1") != g2_leaf("Pad") && g2_leaf("U2") != g2_leaf("Sp"), "(j) a tab_of stacked into a locked stack");
    if (!g2_open(1540, 950, "Main;A;B", "gy2:v1:H0.500([Main],T0.500([A],[B]))")) return 0;
    gy_tile_rule("Mv", (gy_rule){ .tab_of = "A", .lock = GY_LOCK_MOVE });
    g2_names("Main;A;B;Mv"); frames(g2_scene, 3);
    CHECK(g2_leaf("Mv") != g2_leaf("A") && !gy__tn_under_hider(g2_leaf("Mv")), "(j) a MOVE tile went by tab_of into a branch");
    G2_CHECK_TREE("(j)");
    /* (k) an unlocked tab_of naming an unlocked side tile: stacked there, as before */
    if (!g2_open(1540, 950, "Main", NULL)) return 0;
    gy_tile_rule("Explorer", (gy_rule){ .side = GY_SIDE_LEFT });
    gy_tile_rule("Outline", (gy_rule){ .tab_of = "Explorer" });
    g2_names("Main;Explorer"); frames(g2_scene, 3);
    {   gy__ir e0 = g2_r("Explorer"), e1;
        g2_names("Main;Explorer;Outline"); frames(g2_scene, 3);
        e1 = g2_r("Explorer");
        CHECK(g2_leaf("Outline") == g2_leaf("Explorer") && gy__c.tn[g2_leaf("Explorer")].ntabs == 2 && !memcmp(&e0, &e1, sizeof e0), "(k) Outline is not a tab in Explorer's side panel"); }
    G2_CHECK_TREE("(k)");
#undef TL_OPEN
    LOG("(a)..(k): no MOVE, SIZE or TABS tile in a hider by insert, line, swap, drop, gate, arrange or rule; no TABS stacking, tab_of with every lock check; side tab_of kept; ");
    return g2_open(1540, 950, "Main;Explorer;Outline", NULL);
}

/* --- the loader refuses bad lines whole --------------------------------------------------------- */
static int g2_refused(const char *line, const char *why) {
    char a[2048], b[2048];
    int f = gy__c.tfocus, z = gy__c.tzoom, r;
    g2_save(a, sizeof a);
    r = gy_tiles_load(line);
    g2_save(b, sizeof b);
    if (r || strcmp(a, b) || f != gy__c.tfocus || z != gy__c.tzoom) { LOG("%.60s: loaded %d, or the layout changed; ", line, r); return 0; }
    if (why && !strstr(gy_last_error(), why)) { LOG("%.60s: the reason is \"%s\", want \"%s\"; ", line, gy_last_error(), why); return 0; }
    return 1;
}
static int g2_round(const char *line) {     /* in a fresh context: loads; save, load, save byte-equal; no raw control byte */
    char *a = g2_big[1], *b = g2_big[2];
    int i;
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    gy_begin(); gy_end();
    if (!gy_tiles_load(line)) { LOG("%.60s did not load: %s; ", line, gy_last_error()); return 0; }
    g2_save(a, 40000);
    if (!gy_tiles_load(a)) { LOG("%.60s: its save did not load: %s; ", line, gy_last_error()); return 0; }
    g2_save(b, 40000);
    if (strcmp(a, b)) { LOG("%.60s: save, load, save differs; ", line); return 0; }
    for (i = 0; a[i]; i++) if ((unsigned char)a[i] < 0x20 || a[i] == 0x7F) { LOG("%.60s: a raw control byte in the save; ", line); return 0; }
    if (gy__tn_check()) { LOG("%.60s: gy__tn_check %d; ", line, gy__tn_check()); return 0; }
    return 1;
}
static void g2_balanced(char *b, int *at, int lo, int hi) {
    if (hi - lo == 1) { *at += sprintf(b + *at, "[N%d]", lo); return; }
    *at += sprintf(b + *at, "H0.500(");
    g2_balanced(b, at, lo, (lo + hi) / 2);
    *at += sprintf(b + *at, ",");
    g2_balanced(b, at, (lo + hi) / 2, hi);
    *at += sprintf(b + *at, ")");
}
static int t_g2_load_bounds(void) {
    static const char *const bad[] = {
        "gy2:v1:[]", "gy2:v1:H0.5([A])", "gy2:v1:H0.5,0.2([A],[B])", "gy2:v1:H0.5([A],[A])", "gy2:v1:H0.5([Log##1],[Log##1])",
        "gy2:v1:[A\nB]", "gy2:v1:[A\tB]", "gy2:v1:[A\\x00B]",
        "gy2:v1:Hnan([A],[B])", "gy2:v1:Hinf([A],[B])", "gy2:v1:H-1([A],[B])", "gy2:v1:H+0.5([A],[B])", "gy2:v1:H 0.5([A],[B])",
        "gy2:v1:H.5([A],[B])", "gy2:v1:H1.0([A],[B])", "gy2:v1:H0.000([A],[B])", "gy2:v1:H1e999([A],[B])", "gy2:v1:H1e-3([A],[B])",
        "gy2:v1:H0.5x([A],[B])", "gy2:v1:H0,5([A],[B])", "gy2:v1:H0.1234567([A],[B])", "gy2:v1:H0.5([A],[B]", "gy2:v1:H0.5([A],[B])x",
        "gy2:v1:[A|B]*16", "gy2:v1:[A]*", "gy2:v1:[A|B]*0", "gy2:v1:[A|B]*05", "gy2:v1:[A]B]", "gy2:v1:[A(B]", "gy2:v1:[A\\qB]",
        "gy2:v1:T0.5*64([A],[B])", "gy2:v1:T0.5*2([A],[B])", "gy2:v1:H0.5*1([A],[B])",
        "gy2:vX:[A]", "gy2:v0:[A]", "gy2:v01:[A]", "gy2:v1000000:[A]", "gy3:v1:[A]", "gy2:v1:X0.500([A],[B])", "gy2:v1:U0.500([A],[B])",
        "gy2:v2:[A]", "[]", "X0.5([A],[B])", "H0.5([A])", "gy2:v1:[A|]", "gy2:v1:[|A]" };
    char *l = g2_big[0];
    int i, at;
    if (!g2_open(1540, 950, "A;B;C;Log##1;Log##2", "gy2:v1:H0.500([A],V0.500([B],[C]))")) return 0;
    gy_tile_focus("B"); g2_scene();
    for (i = 0; i < (int)(sizeof bad / sizeof *bad); i++) if (!g2_refused(bad[i], NULL)) return 0;
    CHECK(g2_refused("gy2:v1:[A|B|C|D|E|F|G|H|I|J|K|L|M|N|O|P|Q]", "17 tabs in one stack"), "17 tabs");
    CHECK(g2_refused("gy2:v1:H0.5([A],[A])", "A twice"), "a name twice");
    {   char nm[80]; memset(nm, 'n', 64); nm[64] = 0; snprintf(l, 40000, "gy2:v1:[%s]", nm); CHECK(g2_refused(l, NULL), "a 64-byte name"); }
    g2_chain(l, 40000, 66, "H", 0);           /* 65 containers: deeper than 64 */
    for (at = 0; l[at]; at++) if (l[at] == 'T') l[at] = 'N';
    CHECK(g2_refused(l, "deeper than 64"), "depth 65");
    at = sprintf(l, "gy2:v1:"); g2_balanced(l, &at, 0, 65);
    CHECK(g2_refused(l, "more than 128 nodes"), "129 nodes");
    at = sprintf(l, "gy2:v1:H");
    for (i = 0; i < 64; i++) at += sprintf(l + at, "%s0.010", i ? "," : "");
    at += sprintf(l + at, "(");
    for (i = 0; i < 65; i++) at += sprintf(l + at, "%s[N%d]", i ? "," : "", i);
    sprintf(l + at, ")");
    CHECK(g2_refused(l, "65 tiles in the line"), "65 new names");
    memset(l, 0, 20490); memcpy(l, "gy2:v1:[", 8); memset(l + 8, 'a', 20481 - 9); l[20480] = ']';
    CHECK(strlen(l) == 20481 && g2_refused(l, "longer than"), "20,481 bytes");
    /* edge lines that load (a line of 64 new tiles in a context of its own) */
#define G2_FRESH() do { gy_shutdown(); if (!open_at(1540, 950)) return 0; gy_begin(); gy_end(); } while (0)
    G2_FRESH();
    g2_chain(l, 40000, 64, "H", 0);
    if (!g2_round(l)) return 0;
    at = sprintf(l, "gy2:v1:[");
    for (i = 0; i < 16; i++) at += sprintf(l + at, "%sS%d", i ? "|" : "", i);
    sprintf(l + at, "]*15");
    if (!g2_round(l)) return 0;
    G2_FRESH();
    at = sprintf(l, "gy2:v1:T");
    for (i = 0; i < 63; i++) at += sprintf(l + at, "%s0.015", i ? "," : "");
    at += sprintf(l + at, "*63(");
    for (i = 0; i < 64; i++) at += sprintf(l + at, "%s[N%d]", i ? "," : "", i);
    sprintf(l + at, ")");
    if (!g2_round(l)) return 0;
    if (!g2_round("gy2:v1:H0.5([A],[B])") || !g2_round("gy2:v1:H0.250000([A],[B])")) return 0;
    if (!g2_round("gy2:v1:H0.500([A\\|B],V0.500([\\(x\\)],[a\\x0Ab]))")) return 0;
    {   int t = gy__tile_find(gy__hash("a\nb", 0x711E)); CHECK(t >= 0 && gy__tile_leaf(t) >= 0, "a\\x0Ab is not the tile \"a\\nb\""); }
    at = sprintf(l, "gy2:v1:[");
    for (i = 0; i < 63; i++) at += sprintf(l + at, "\\(");
    sprintf(l + at, "]");
    if (!g2_round(l)) return 0;
    {   /* the worst case: 64 names of 63 control bytes (\xHH) in a chain of 63 TABBED, each showing its second child */
        int k, j;
        G2_FRESH();
        at = sprintf(l, "gy2:v1:");
        for (k = 0; k < 64; k++) {
            if (k < 63) at += sprintf(l + at, "T0.500*1(");
            at += sprintf(l + at, "[");
            for (j = 0; j < 63; j++) at += sprintf(l + at, "\\x%02X", j == 0 ? 1 + k % 31 : j == 1 ? 1 + k / 31 : 1);
            at += sprintf(l + at, "]%s", k < 63 ? "," : "");
        }
        for (k = 0; k < 63; k++) at += sprintf(l + at, ")");
        CHECK(at == 16956, "the worst line is %d bytes, want 16,956", at);
        if (!g2_round(l)) return 0;
    }
    if (!g2_round("gy2:v1:H0.500([Log##1],[Log##2])")) return 0;
    G2_FRESH();
    CHECK(gy_tiles_load("gy2:v1:H0.050([A],[B])") && gy__c.tn[gy__c.tn[gy__c.troot].first].w == 0.1f, "H0.050 did not load clamped to 0.100");
    if (!g2_round("gy2:v1:H0.050([A],[B])")) return 0;
    {   /* old lines keep the lenient bytes */
        static const char *const old[] = { "[A]*", "[A]*9", "H0.5([A],[B])junk", "Hx([A],[B])", "H-1([A],[B])", "H 0,5([A],[B])" };
        static const float w0[] = { 0, 0, 0.5f, 0.5f, 0.1f, 0.5f };
        for (i = 0; i < 6; i++) {
            CHECK(gy_tiles_load(old[i]), "the old line %s did not load", old[i]);
            if (i >= 2) CHECK(gy__c.tn[gy__c.tn[gy__c.troot].first].w == w0[i], "%s: share %.3f, want %.3f", old[i], (double)gy__c.tn[gy__c.tn[gy__c.troot].first].w, (double)w0[i]);
            else CHECK(gy__c.tn[gy__c.troot].active == 0, "%s: active %d", old[i], gy__c.tn[gy__c.troot].active);
        }
    }
    CHECK(g2_refused("gy2:v1:[A|B]*16", "a bad * on a stack") && g2_refused("gy2:v2:[A]", "version 2, the app is at 1") && g2_refused("gy2:v1:H0.5([A],[B])x", "junk after the end"), "the reason texts");
    LOG("%d bad lines refused whole (reasons for depth, nodes, 65 names, 17 tabs, a name twice, length); edge lines round-trip, the worst 16,956 bytes; old lines lenient; ", (int)(sizeof bad / sizeof *bad) + 7);
    return g2_open(1540, 950, "A;B;C", "gy2:v1:H0.500([A],V0.500([B],[C]))");
}

/* --- the » strip and its list ----------------------------------------------------------------------- */
static const char *const g2_tabnames[16] = { "Log", "Settings", "A", "Preview pane", "Find", "Outline", "Terminal", "Git",
                                            "Problems", "B", "Search results", "Debug", "Ports", "Timeline", "Map", "Notes" };
static void g2_tab_line(char *b, int cap, int n, int active, int off) {   /* one stack of names off..off+n-1 */
    int k, at = snprintf(b, (size_t)cap, "gy2:v1:[");
    for (k = 0; k < n; k++) at += snprintf(b + at, (size_t)(cap - at), "%s%s", k ? "|" : "", g2_tabnames[(off + k) % 16]);
    at += snprintf(b + at, (size_t)(cap - at), "]");
    if (active) snprintf(b + at, (size_t)(cap - at), "*%d", active);
}
static void g2_tab_names(int n, int off, const char *extra) {
    char nm[512];
    int k, at = 0;
    for (k = 0; k < n; k++) at += snprintf(nm + at, sizeof nm - at, "%s%s", k ? ";" : "", g2_tabnames[(off + k) % 16]);
    if (extra) snprintf(nm + at, sizeof nm - at, ";%s", extra);
    g2_names(nm);
}
static const char *g2_tab_csv(int n, int off) {   /* the names, for g2_open (a loaded tile the app never asks for goes) */
    static char nm[512];
    int k, at = 0;
    for (k = 0; k < n; k++) at += snprintf(nm + at, sizeof nm - at, "%s%s", k ? ";" : "", g2_tabnames[(off + k) % 16]);
    return nm;
}
static int g2_tw(const char *s) { return gy__text_w(s, gy__label_end(s)) + 2 * gy__c.rs.pad; }
/* which tabs of leaf L the last frame drew (by their names in its title bar) */
static void g2_shown_tabs(int L, int *lo, int *hi) {
    const gy_test_text *t;
    int n = gy_test_texts(&t), i, k;
    gy__ir r = gy__c.tn[L].r;
    *lo = 99; *hi = -1;
    for (k = 0; k < gy__c.tn[L].ntabs; k++) {
        const char *nm = gy__c.tl[gy__c.tn[L].tabs[k]].name;
        for (i = 0; i < n; i++) if (!strcmp(t[i].s, nm) && (int)t[i].r.y >= r.y && (int)t[i].r.y < r.y + gy__c.rs.title && (int)t[i].r.x >= r.x && (int)t[i].r.x < r.x + r.w) { if (k < *lo) *lo = k; *hi = k; }
    }
}
static gy__ir g2_more_rect(int L) {          /* where the » of leaf L is when its tabs overflow */
    gy__ir r = gy__c.tn[L].r;
    int side = gy__c.rs.title - 3 * gy__c.rs.line;
    return (gy__ir){ r.x + r.w - gy__c.rs.inset - side, r.y + 2 * gy__c.rs.line, side, side };
}
static int g2_fit_case(int n, int w, int active, int *mode) {   /* *mode: 0 all fit, 1 part, 2 only the active one */
    char line[512];
    int L, lo, hi, c0, room, wsum = 0, k, ln;
    uint64_t h_on, h_off;
    gy__ir m;
    g2_tab_line(line, sizeof line, n, active, 0);
    if (!g2_open(w, 300, g2_tab_csv(n, 0), line)) return 0;
    g2_tab_names(n, 0, NULL); frames(g2_scene, 3);
    L = g2_leaf(g2_tabnames[0]);
    c0 = gy__test_more_count; g2_scene();
    g2_shown_tabs(L, &lo, &hi);
    ln = gy__c.rs.line;
    if (gy__test_more_count == c0) {           /* every tab fits: the strip is the old strip */
        h_on = frame_hash();
        gy__test_no_more = 1; g2_scene(); h_off = frame_hash(); gy__test_no_more = 0; g2_scene();
        CHECK(h_on == h_off && lo == 0 && hi == n - 1, "%d tabs at %d: fits, but differs from --no-more or tabs %d..%d", n, w, lo, hi);
        *mode = 0;
        return 1;
    }
    m = g2_more_rect(L);
    room = m.x - 2 * ln - (gy__c.tn[L].r.x + gy__c.rs.inset);
    if (hi < 0) { CHECK(g2_tw(g2_tabnames[active]) > room, "%d tabs at %d: nothing shown, but the active tab fits", n, w); *mode = 2; return 1; }
    CHECK(lo <= active && active <= hi, "%d tabs at %d, active %d: shown %d..%d", n, w, active, lo, hi);
    for (k = lo; k <= hi; k++) wsum += g2_tw(g2_tabnames[k]) + (k > lo ? 2 * ln : 0);
    CHECK(wsum <= room, "%d tabs at %d: the shown tabs end past more.x - 2 line (%d > %d)", n, w, wsum, room);
    CHECK(lo == 0 || wsum + 2 * ln + g2_tw(g2_tabnames[lo - 1]) > room, "%d tabs at %d: tab %d would fit on the left", n, w, lo - 1);
    CHECK(hi == n - 1 || wsum + 2 * ln + g2_tw(g2_tabnames[hi + 1]) > room, "%d tabs at %d: tab %d would fit on the right", n, w, hi + 1);
    *mode = lo == hi ? 2 : 1;
    return 1;
}
static int t_g2_more_fit(void) {
    static const int ws[2][3] = { { 900, 380, 100 }, { 1540, 700, 100 } };
    int ns[2] = { 8, 16 }, i, j, a, modes = 0;
    for (i = 0; i < 2; i++) for (j = 0; j < 3; j++) for (a = 0; a < 3; a++) {
        int act = a == 0 ? 0 : a == 1 ? ns[i] / 2 : ns[i] - 1, mode;
        if (!g2_fit_case(ns[i], ws[i][j], act, &mode)) return 0;
        modes |= 1 << mode;
    }
    CHECK(modes == 7, "the widths did not give all three cases (%x)", modes);
    {   /* at 150 %: the » is bar.h - 3 line on a side, exactly: its corners take a click, the px beside them don't */
        char line[512];
        gy__ir m;
        int L;
        g2_tab_line(line, sizeof line, 16, 0, 0);
        if (!g2_open(700, 400, g2_tab_csv(16, 0), line)) return 0;
        g2_tab_names(16, 0, NULL); gy_scale_set(1.5f); frames(g2_scene, 3);
        L = g2_leaf(g2_tabnames[0]); m = g2_more_rect(L);
        CHECK(m.w == gy__c.rs.title - 3 * gy__c.rs.line, "the » side");
        click_at(g2_scene, m.x - 1, m.y + m.h / 2); CHECK(!gy__more_is_open(), "a click left of the » opened it");
        click_at(g2_scene, m.x + m.w / 2, m.y + m.h); CHECK(!gy__more_is_open(), "a click under the » opened it");
        click_at(g2_scene, m.x, m.y); CHECK(gy__more_is_open(), "a click on the »'s top-left px did not open it");
        click_at(g2_scene, m.x + m.w - 1, m.y + m.h - 1); CHECK(!gy__more_is_open(), "a click on its bottom-right px did not close it");
    }
    LOG("8 and 16 tabs at 3 widths, active at the start, middle and end: fits = the old strip; else the active shown, nothing more fits; the » at 150 %% exact; ");
    {   char line[1024];                       /* the golden: 8 tabs over 16, at the middle width */
        int k, at = snprintf(line, sizeof line, "gy2:v1:V0.500([");
        for (k = 0; k < 8; k++) at += snprintf(line + at, sizeof line - at, "%s%s", k ? "|" : "", g2_tabnames[k]);
        at += snprintf(line + at, sizeof line - at, "]*4,[");
        for (k = 0; k < 16; k++) at += snprintf(line + at, sizeof line - at, "%s%c%s", k ? "|" : "", 'a' + k, g2_tabnames[k]);
        snprintf(line + at, sizeof line - at, "]*9)");
        {   char nm[1024]; int at2 = 0;
            for (k = 0; k < 8; k++) at2 += snprintf(nm + at2, sizeof nm - at2, "%s;", g2_tabnames[k]);
            for (k = 0; k < 16; k++) at2 += snprintf(nm + at2, sizeof nm - at2, "%c%s%s", 'a' + k, g2_tabnames[k], k < 15 ? ";" : "");
            if (!g2_open(380, 500, nm, line)) return 0; }
        frames(g2_scene, 3);
    }
    return 1;
}

static int t_g2_more_stable(void) {
    char line[512];
    int L, lo, hi, lo2, hi2, i, wsum = 0, room;
    g2_tab_line(line, sizeof line, 16, 0, 0);
    if (!g2_open(700, 400, g2_tab_csv(16, 0), line)) return 0;
    g2_tab_names(16, 0, NULL); frames(g2_scene, 3);
    L = g2_leaf(g2_tabnames[0]);
    g2_shown_tabs(L, &lo, &hi);
    CHECK(lo == 0 && hi > 1 && hi < 15, "16 tabs at 700 show %d..%d", lo, hi);
    if (!g2_click_text(g2_tabnames[hi - 1], 0, 0)) return 0;
    g2_shown_tabs(L, &lo2, &hi2);
    CHECK(gy__c.tn[L].active == hi - 1 && lo2 == lo && hi2 == hi, "a click on a shown tab moved the range %d..%d -> %d..%d", lo, hi, lo2, hi2);
    gy_tile_focus(g2_tabnames[hi - 1]); g2_scene();
    key_tk(g2_scene, GY__TA_TAB); key_tk(g2_scene, GY__TA_TAB);   /* to hi + 1 */
    g2_scene();
    g2_shown_tabs(L, &lo2, &hi2);
    CHECK(gy__c.tn[L].active == hi + 1 && hi2 == hi + 1, "Alt+Shift+N past hi: active %d, shown %d..%d", gy__c.tn[L].active, lo2, hi2);
    room = g2_more_rect(L).x - 2 * gy__c.rs.line - (gy__c.tn[L].r.x + gy__c.rs.inset);
    for (i = lo2; i <= hi2; i++) wsum += g2_tw(g2_tabnames[i]) + (i > lo2 ? 2 * gy__c.rs.line : 0);
    CHECK(lo2 > lo && wsum + 2 * gy__c.rs.line + g2_tw(g2_tabnames[lo2 - 1]) > room, "Alt+Shift+N past hi did not move the range by the fewest tabs (%d..%d)", lo2, hi2);
    LOG("16 tabs: %d..%d shown; a click on a shown tab keeps it; Alt+Shift+N past hi gives %d..%d; ", lo, hi, lo2, hi2);
    return 1;
}

/* a list row's middle: rows under the anchor, right-aligned to it */
static void g2_row_xy(gy__ir anchor, int row, int *x, int *y) {
    *x = anchor.x + anchor.w - 8;
    *y = anchor.y + anchor.h + 2 * gy__c.rs.line + gy__c.rs.radius + row * gy__c.rs.row_h + gy__c.rs.row_h / 2;
}
static const char *g2_my_rows[6] = { "apple", "banana", "", "cherry", "date", "elder" };
static const char *g2_my_label(void *u, int i, int *fl) { (void)u; *fl = i == 2 ? GY__MORE_DIVIDER : 0; return g2_my_rows[i]; }
static int g2_my_pick = -2, g2_my_sel;
static void g2_my_scene(void) {
    gy__more_t m;
    gy_begin();
    m.id = 0x5E1Fu; m.n = 6; m.label = g2_my_label; m.u = NULL; m.sel = &g2_my_sel; m.anchor = (gy__ir){ 300, 20, 20, 20 };
    { int p = gy__more(&m); if (p >= 0) g2_my_pick = p; }
    gy_end();
}
static int t_g2_more_pick(void) {
    char line[512];
    int L, i, x, y, a0;
    gy__ir m;
    g2_tab_line(line, sizeof line, 16, 0, 0);
    if (!g2_open(700, 950, g2_tab_csv(16, 0), line)) return 0;
    G.pre = 1;
    g2_tab_names(16, 0, NULL); frames(g2_scene, 3);
    L = g2_leaf(g2_tabnames[0]); m = g2_more_rect(L);
    click_at(g2_scene, m.x + m.w / 2, m.y + m.h / 2);
    CHECK(gy__more_is_open() && gy__tlist_rows(L) == 16, "a click on » did not open the list of 16");
    {   int fl; (void)gy__tlist_label((void *)(intptr_t)L, gy__c.tn[L].active, &fl); CHECK(fl & GY__MORE_SHOWN, "the active row is not marked shown"); }
    {   /* » toggles: a second click closes, a third opens; no frame closes and reopens on one click */
        int seen_open = 0;
        gy_input_mouse(m.x + m.w / 2, m.y + m.h / 2); g2_scene();
        gy_input_button(0, 1); g2_scene(); seen_open |= gy__more_is_open() ? 0 : 1;
        gy_input_button(0, 0); g2_scene(); seen_open |= gy__more_is_open() ? 2 : 0;
        g2_scene(); seen_open |= gy__more_is_open() ? 2 : 0;
        CHECK(seen_open == 0, "the second click: the list closed early or opened again (%d)", seen_open);
        click_at(g2_scene, m.x + m.w / 2, m.y + m.h / 2);
        CHECK(gy__more_is_open(), "a third click did not open it");
    }
    g2_row_xy(m, 11, &x, &y);
    click_at(g2_scene, x, y); gy_input_mouse(-100, -100); frames(g2_scene, 2);
    {   int lo, hi; g2_shown_tabs(L, &lo, &hi);
        CHECK(!gy__more_is_open() && gy__c.tn[L].active == 11 && g2_shown(g2_tabnames[11]) && lo <= 11 && 11 <= hi, "a click on row 11: active %d, shown %d..%d", gy__c.tn[L].active, lo, hi); }
    a0 = gy__c.tn[L].active;
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    CHECK(gy__more_is_open(), "Alt+Shift+T did not open the list");
    for (i = 0; i < 3; i++) key(g2_scene, 0, GY_KEY_DOWN);
    key(g2_scene, 0, GY_KEY_ENTER);
    CHECK(!gy__more_is_open() && gy__c.tn[L].active == a0 + 3, "Down 3, Enter: active %d, want %d", gy__c.tn[L].active, a0 + 3);
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T'); key(g2_scene, 0, GY_KEY_UP); key(g2_scene, 0, GY_KEY_SPACE);
    CHECK(!gy__more_is_open() && gy__c.tn[L].active == a0 + 2, "Up, Space: active %d", gy__c.tn[L].active);
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T'); key(g2_scene, 0, GY_KEY_DOWN); key(g2_scene, 0, GY_KEY_ESC);
    CHECK(!gy__more_is_open() && gy__c.tn[L].active == a0 + 2, "Esc changed the active tab");
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    g2_char('l'); CHECK(gy__c.tmore_sel == 0, "'l' did not jump to Log (%d)", gy__c.tmore_sel);
    key(g2_scene, 0, GY_KEY_DOWN);
    g2_char('L'); CHECK(gy__c.tmore_sel == 0, "'L' did not jump to Log (%d)", gy__c.tmore_sel);
    {   /* while open: no tile key runs, the app gets no plain key; Ctrl+S reaches it */
        int up0 = G.up, cl0 = G.clicks, f0 = gy__c.tfocus, cs0 = G.ctrl_s;
        char t0[32];
        strcpy(t0, G.text);
        key(g2_scene, GY_MOD_ALT, GY_KEY_LEFT);
        key(g2_scene, 0, GY_KEY_UP); key(g2_scene, 0, GY_KEY_DOWN);
        gy_input_key('X', 1); g2_char('x'); gy_input_key('X', 0);
        key(g2_scene, GY_MOD_CTRL, 'S');
        CHECK(gy__more_is_open() && G.up == up0 && G.clicks == cl0 && !strcmp(G.text, t0) && gy__c.tfocus == f0, "a key went past the open list (up %d, clicks %d, text \"%s\")", G.up - up0, G.clicks - cl0, G.text);
        CHECK(G.ctrl_s == cs0 + 1, "Ctrl+S did not reach the app");
    }
    {   /* after each way of closing: the queue empty, open is 0 while the kind may read 4, keys reach the app */
        int way;
        for (way = 0; way < 4; way++) {
            int up0;
            if (!gy__more_is_open()) key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
            if (way == 0) key(g2_scene, 0, GY_KEY_ESC);
            else if (way == 1) key(g2_scene, 0, GY_KEY_ENTER);
            else if (way == 2) { click_at(g2_scene, 650, 900); gy_input_mouse(-100, -100); g2_scene(); }
            else { gy_popup_open("other"); g2_scene(); }
            CHECK(!gy__more_is_open() && gy__c.more_nkeys == 0, "close %d: the list is open or keys wait", way);
            if (way < 3) CHECK(gy__c.popup_kind == 4 || way == 3, "close %d: the kind changed", way);
            up0 = G.up;
            key(g2_scene, 0, GY_KEY_UP);
            CHECK(G.up == up0 + 1, "close %d: Up did not reach the app", way);
        }
    }
    {   /* the Tab walk reaches »; Enter opens */
        int presses = 0;
        gy__c.kfocus = 0; g2_scene();
        while (presses < 10 && gy__c.kfocus != gy__id3(GY__K_MORE, L, 0)) { key(g2_scene, 0, GY_KEY_TAB); presses++; }
        CHECK(presses == 3, "Tab reached » after %d presses, want 3 (App, Text, »)", presses);
        key(g2_scene, 0, GY_KEY_ENTER);
        CHECK(gy__more_is_open(), "Enter on » did not open the list");
        key(g2_scene, 0, GY_KEY_ESC);
    }
    {   /* 3 tabs that fit: the key still opens the list, under the title bar's right end, for 3 frames */
        if (!g2_open(700, 950, "A;B;C", "gy2:v1:[A|B|C]")) return 0;
        key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
        frames(g2_scene, 3);
        CHECK(gy__more_is_open() && gy__tlist_rows(g2_leaf("A")) == 3, "the list of 3 fitting tabs is not open after 3 frames");
        key(g2_scene, 0, GY_KEY_ESC);
    }
    {   /* the generic list as P1 and W2 will call it: keys skip the divider, the pick is the caller's row */
        gy_shutdown();
        if (!open_at(400, 300)) return 0;
        g2_my_pick = -2; g2_my_sel = 0;
        gy__more_open(0x5E1Fu, &g2_my_sel, 1);
        frames(g2_my_scene, 2);
        key(g2_my_scene, 0, GY_KEY_DOWN);
        CHECK(g2_my_sel == 3, "Down from row 1 went to %d, not over the divider to 3", g2_my_sel);
        key(g2_my_scene, 0, GY_KEY_UP);
        key(g2_my_scene, 0, GY_KEY_END); key(g2_my_scene, 0, GY_KEY_ENTER);
        CHECK(g2_my_pick == 5, "End, Enter picked %d", g2_my_pick);
    }
    {   /* the TABBED strip's own » list holds only its container's children */
        char l[1024];
        int k, at = snprintf(l, sizeof l, "gy2:v1:T");
        for (k = 0; k < 11; k++) at += snprintf(l + at, sizeof l - at, "%s0.083", k ? "," : "");
        at += snprintf(l + at, sizeof l - at, "(");
        for (k = 0; k < 12; k++) at += snprintf(l + at, sizeof l - at, "%s[%s]", k ? "," : "", g2_tabnames[k]);
        snprintf(l + at, sizeof l - at, ")");
        if (!g2_open(500, 600, g2_tab_csv(12, 0), l)) return 0;
        g2_tab_names(12, 0, NULL); frames(g2_scene, 3);
        {   int h = g2_hider_n();
            gy__ir hm = { gy__c.tn[h].r.x + gy__c.tn[h].r.w - gy__c.rs.inset - (gy__c.rs.title - 3 * gy__c.rs.line), gy__c.tn[h].r.y + 2 * gy__c.rs.line, gy__c.rs.title - 3 * gy__c.rs.line, gy__c.rs.title - 3 * gy__c.rs.line };
            click_at(g2_scene, hm.x + hm.w / 2, hm.y + hm.h / 2);
            CHECK(gy__more_is_open() && gy__c.popup_id == gy__id3(GY__K_MORE, h, 1) && gy__c.tmore_from == h, "the TABBED strip's » did not open its own list");
            g2_row_xy(hm, 7, &x, &y); click_at(g2_scene, x, y);
            CHECK(gy__c.tn[h].active == 7 && g2_shown(g2_tabnames[7]), "its row 7 did not show child 7");
        }
    }
    LOG("» opens, toggles, picks by click; Down/Up/Enter/Space/Esc/letters; while open no key passes but Ctrl+S; 4 ways to close free the keys; Tab reaches »; a key list on fitting tabs; the generic list; the TABBED list; ");
    g2_tab_line(line, sizeof line, 16, 3, 0);  /* the golden: the open list at 150 % */
    if (!g2_open(700, 950, g2_tab_csv(16, 0), line)) return 0;
    g2_tab_names(16, 0, NULL); gy_scale_set(1.5f); frames(g2_scene, 3);
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    key(g2_scene, 0, GY_KEY_DOWN);
    frames(g2_scene, 2);
    return 1;
}

static int t_g2_more_locks(void) {
    char line[512];
    int L, fl;
    g2_tab_line(line, sizeof line, 10, 0, 0);
    if (!g2_open(500, 600, g2_tab_csv(10, 0), line)) return 0;
    gy_tile_rule("Settings", (gy_rule){ .w = 300, .lock = GY_LOCK_SIZE });
    g2_tab_names(10, 0, NULL);
    gy_tiles_load(line); frames(g2_scene, 3);
    L = g2_leaf("Log");
    gy_layout_lock(1);
    {   char a[512], b[512];
        g2_save(a, sizeof a);
        key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
        CHECK(gy__more_is_open(), "the list does not open on a locked layout");
        (void)gy__tlist_label((void *)(intptr_t)L, 0, &fl);
        CHECK(fl & GY__MORE_LOCKED, "a locked layout's row shows no padlock");
        key(g2_scene, 0, GY_KEY_DOWN); key(g2_scene, 0, GY_KEY_ENTER);
        CHECK(gy__c.tn[L].active == 1, "a pick on a locked layout did not work");
        g2_save(b, sizeof b);
        CHECK(strstr(b, "]*1") && strlen(a) + 2 == strlen(b), "the pick did more than change the shown tab: %s -> %s", a, b);
    }
    gy_layout_lock(0);
    (void)gy__tlist_label((void *)(intptr_t)L, 0, &fl);
    CHECK(!(fl & GY__MORE_LOCKED), "an unlocked tile's row shows a padlock");
    gy_tile_focus("Settings"); g2_scene();       /* the SIZE tile, placed again by its rule: alone in its leaf */
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T');
    CHECK(gy__more_is_open() && gy__c.tmore_leaf == g2_leaf("Settings"), "the list of the SIZE tile's stack did not open");
    (void)gy__tlist_label((void *)(intptr_t)gy__c.tmore_leaf, 0, &fl);
    CHECK(fl & GY__MORE_LOCKED, "the SIZE-locked tile's row has no padlock");
    frames(g2_scene, 2);
    LOG("locked layout: the list opens, a pick works and only the shown tab changes; the padlocks; ");
    return 1;
}

/* dirty tiles: the same frames with the dirty tiles on and off are equal at every frame */
static int g2_dirty_run(int on, uint64_t *hs, int *n) {
    char line[512];
    gy__ir m;
    int L, x, y, s;
    g2_tab_line(line, sizeof line, 16, 0, 0);
    gy_shutdown();
    if (!open_at(700, 600)) return 0;
    gy_scale_set(1);
    memset(&G, 0, sizeof G);
    gy_tiles(on);
    if (!gy_tiles_load("gy2:v1:H0.500([Log|Settings|A|Preview pane|Find|Outline|Terminal|Git|Problems|B|Search results|Debug|Ports|Timeline|Map|Notes],S0.333,0.333([P],[Q],[R]))")) return 0;
    g2_names("Log;Settings;A;Preview pane;Find;Outline;Terminal;Git;Problems;B;Search results;Debug;Ports;Timeline;Map;Notes;P;Q;R");
    *n = 0;
#define DR() do { g2_scene(); hs[(*n)++] = frame_hash(); } while (0)
    gy_input_mouse(-100, -100); DR(); DR();
    L = g2_leaf("Log"); m = g2_more_rect(L);
    gy_input_mouse(m.x + 4, m.y + 4); DR(); gy_input_button(0, 1); DR(); gy_input_button(0, 0); DR(); DR();
    g2_row_xy(m, 4, &x, &y); gy_input_mouse(x, y); DR();
    gy_input_key(GY_KEY_DOWN, 1); DR(); gy_input_key(GY_KEY_DOWN, 0); DR();
    gy_input_button(0, 1); DR(); gy_input_button(0, 0); DR(); DR();
    s = g2_hider_n();
    gy_input_mouse(gy__c.tn[s].r.x + 40, gy__c.tn[s].r.y + 2 * gy__c.rs.title + gy__c.rs.title / 2); DR();
    gy_input_button(0, 1); DR(); gy_input_button(0, 0); DR();
    gy_input_mouse(-100, -100); DR(); DR();
#undef DR
    return 1;
}
static int t_g2_more_dirty(void) {
    static uint64_t a[64], b[64];
    int na, nb, i;
    if (!g2_dirty_run(0, a, &na) || !g2_dirty_run(1, b, &nb)) return 0;
    CHECK(na == nb, "the runs differ in length");
    for (i = 0; i < na; i++) CHECK(a[i] == b[i], "frame %d differs from a full redraw", i);
    CHECK(gy__c.tn[g2_leaf("R")].r.w > 0, "the STACKED row click did not show R");
    LOG("%d frames: open, highlight, pick, close, a STACKED row click: dirty tiles equal to full redraws; ", na);
    return 1;
}

static int g2_settled(const char *what) {   /* 3 frames with no input ask for nothing */
    int i;
    gy__c.passes = 0;
    for (i = 0; i < 3; i++) {
        g2_scene();
        CHECK(gy__c.passes == 0 && !gy__c.anim_on, "%s: settle frame %d asked for frames (passes %d, animation %d)", what, i, gy__c.passes, gy__c.anim_on);
    }
    return 1;
}
static int t_g2_more_idle(void) {
    char line[512];
    g2_tab_line(line, sizeof line, 16, 0, 0);
    if (!g2_open(700, 600, g2_tab_csv(16, 0), line)) return 0;
    g2_tab_names(16, 0, NULL); frames(g2_scene, 3);
    key(g2_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T'); g2_scene();
    CHECK(gy__more_is_open(), "the list is not open");
    if (!g2_settled("open")) return 0;
    key(g2_scene, 0, GY_KEY_ESC); g2_scene();
    if (!g2_settled("closed")) return 0;
    LOG("the open list and the closed one: 3 settle frames ask for nothing; ");
    return 1;
}

/* --- the fuzzes -------------------------------------------------------------------------------- */
static const char *const g2_corpus[22] = {
    "H0.300([Side],[Main|Log])", "V0.500([Log],H0.700([Main],[Side]))", "[Side|Main|Log]",
    "gy2:v1:H0.300,0.300([Side],[Main],[Log])", "gy2:v1:V0.250,0.250,0.250([Main],[Log],[A],[B])",
    "gy2:v1:H0.200(T0.500*1([Main],[Log]),[Side])", "gy2:v1:S0.333,0.333([Main],[Log],[A])",
    "gy2:v1:H0.500(T0.500(S0.500([A],[B]),[Main]),[Log])", "gy2:v1:[Main|Log|A|B|C|D|E|F|G|H|I|J|K|L|M|N]*15",
    "gy2:v1:H0.500([Log##1],[Log##2])", "gy2:v1:H0.500([##editor],V0.500([Main],[Log]))",
    "gy2:v1:H0.200,0.200,0.200,0.200([A],[B],[C],[D],[Main])", "gy2:v1:T0.200,0.200,0.200,0.200*4([A],[B],[C],[D],[Main])",
    "gy2:v1:V0.400(H0.500([Main],[A\\|B]),[\\(x\\)])", "gy2:v1:H0.100,0.400([Side],[Main],S0.500*1([Log],[A]))",
    "H0.9([Main],[Log])", "[Main]", "gy2:v1:[Main|Log]*1", "gy2:v1:H0.500([Main],T0.500([Log],[Side]))",
    "gy2:v1:V0.500(H0.500([A],[B]),H0.500([C],[Main]))", "gy2:v1:T0.500([Main],S0.500*1([A],[Log]))", "H0.5([Main],V0.5([Log],[A]))" };
static unsigned g2_rng = 777;
static unsigned g2_rand(void) { g2_rng = g2_rng * 1103515245u + 12345u; return g2_rng >> 16; }
static void g2_mutate(char *out, int cap) {
    const char *a = g2_corpus[g2_rand() % 22];
    int n = (int)strlen(a), k, op = (int)(g2_rand() % 10);
    if (op == 0) {                             /* 1 in 10: pure random bytes */
        int len = 1 + (int)(g2_rand() % 60);
        for (k = 0; k < len && k < cap - 1; k++) out[k] = (char)(1 + g2_rand() % 255);
        out[k] = 0;
        return;
    }
    snprintf(out, (size_t)cap, "%s", a);
    for (k = 0; k < 1 + (int)(g2_rand() % 3); k++) {
        int at = n ? (int)(g2_rand() % (unsigned)n) : 0, len = (int)strlen(out), m = (int)(g2_rand() % 5);
        if (m == 0 && len) out[at % len] ^= (char)(1 << (g2_rand() % 7));
        else if (m == 1 && len + 1 < cap) { memmove(out + at + 1, out + at, (size_t)(len - at + 1)); out[at] = "[]()|,*HVTS0.123\\x"[g2_rand() % 18]; }
        else if (m == 2 && len > 1) { int d = 1 + (int)(g2_rand() % 4); if (at + d > len) d = len - at; memmove(out + at, out + at + d, (size_t)(len - at - d + 1)); }
        else if (m == 3 && len * 2 < cap) { int d = 1 + (int)(g2_rand() % 6); if (at + d > len) d = len - at; memmove(out + at + d, out + at, (size_t)(len - at + 1)); }   /* copy a span: it is now there twice */
        else {                                 /* splice two lines */
            const char *b = g2_corpus[g2_rand() % 22];
            int bl = (int)strlen(b), cut = (int)(g2_rand() % (unsigned)(bl ? bl : 1));
            if (at + bl - cut < cap) { memcpy(out + at, b + cut, (size_t)(bl - cut)); out[at + bl - cut] = 0; }
        }
        n = (int)strlen(out);
    }
}
static int t_g2_load_fuzz(void) {
    char line[512], before[2048], after[2048], again[2048];
    int i, acc = 0, ref = 0, bad = 0, build_fail = 0;
    g2_rng = fz_begin("g2_load_fuzz", 777);
    if (!l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    gy_tile_close("Gone"); l1_scene();
    for (i = 0; i < QN(10000) && !bad; i++) {
        int r;
        FZ_AT(i);
        g2_mutate(line, sizeof line);
        g2_save(before, sizeof before);
        r = gy_tiles_load(line);
        if (!r) {
            ref++;
            g2_save(after, sizeof after);
            if (strcmp(before, after)) { LOG("line %d \"%.80s\" was refused but changed the layout; ", i, line); bad = 1; }
            if (strstr(gy_last_error(), "check ") || strstr(gy_last_error(), "out of")) build_fail++;
            continue;
        }
        acc++;
        if (gy__tn_check()) { LOG("line %d \"%.80s\": gy__tn_check %d; ", i, line, gy__tn_check()); bad = 1; break; }
        g2_save(after, sizeof after);
        if (!gy_tiles_load(after)) { LOG("line %d: its save %.80s did not load: %s; ", i, after, gy_last_error()); bad = 1; break; }
        g2_save(again, sizeof again);
        if (strcmp(after, again)) { LOG("line %d: save, load, save differs: %.80s / %.80s; ", i, after, again); bad = 1; break; }
        if (i % 16 == 0) {                     /* now and then frames: the locked Side back at x 4, 200 px (once the
                                                  tiles l1_scene never asks for are gone and the fit zoom is back) */
            gy__ir s;
            frames(l1_scene, 4);
            s = l1_r("Side");
            if (l1_leaf("Main") >= 0 && (s.x != 4 || s.w != 200)) { LOG("line %d: Side at x %d, %d px; ", i, s.x, s.w); bad = 1; }
        }
    }
    if (bad) return 0;
    frames(l1_scene, 2);
    CHECK(gy__c.ntl <= 64 && l1_leaf("Side") >= 0 && l1_leaf("Main") >= 0 && l1_leaf("Log") >= 0, "after the run: %d tiles, the app's 3 not all open", gy__c.ntl);
    {   int t = gy__tile_find(gy__hash("Gone", 0x711E)); CHECK(t >= 0 && gy__c.tl[t].app_closed, "the tile the app closed is not app_closed any more"); }
    CHECK(acc > 100 && ref > 100, "accepted %d, refused %d", acc, ref);
    {   /* a pool kept full by lines of 64 names: no load that passed the check fails in the build */
        int k, j;
        for (k = 0; k < 40; k++) {
            int at = snprintf(line, sizeof line, "gy2:v1:[");
            for (j = 0; j < 16; j++) at += snprintf(line + at, sizeof line - at, "%sP%d", j ? "|" : "", (k * 16 + j) % 200);
            snprintf(line + at, sizeof line - at, "]");
            if (!gy_tiles_load(line) && (strstr(gy_last_error(), "check ") || strstr(gy_last_error(), "out of"))) build_fail++;
        }
    }
    CHECK(build_fail == 0, "%d loads passed the check and failed in the build", build_fail);
    LOG("%d lines: %d accepted (each sound, save-load-save byte-equal), %d refused (the layout kept); ", QN(10000), acc, ref);
    frames(l1_scene, 2);
    return 1;
}

/* L1 on N-ary, tabbed and stacked trees: l1_fuzz's mix plus G2's own events */
static int g2_path(const char *nm, unsigned char *p) { int l = l1_leaf(nm); return l >= 0 ? gy__tn_path(l, p, 64) : -1; }
static int t_g2_lock_fuzz(void) {
    static const int keys[] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_PLUS, GY_KEY_MINUS, 'F', 'W', 'T', 'Z', 'X', 'N' };   /* W2a.0: X and N reach close and next_tab (Alt+Shift) */
    static const char *const lines[] = { "H0.300([Side],[Main|Log])", "gy2:v1:H0.300,0.300([Side],[Main],[Log])", "gy2:v1:H0.200(T0.500*1([Main],[Log]),[Side])",
        "gy2:v1:S0.333,0.333([Main],[Log],[Side])", "gy2:v1:T0.500(S0.500([Main],[Log]),[Side])", "gy2:v1:V0.250,0.250,0.250([Main],[Log],[Side],[Main])", "garbage(" };
    static const char *const names[] = { "Side", "Main", "Log" };
    char before[512], now[512], again[512];
    unsigned char p0[64], p1[64];
    int i, bad = 0, moved = 0, resized = 0, mw0, sx0, d0, d1, nk = 0;
    g2_rng = fz_begin("g2_lock_fuzz", 4242);
    if (!l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    sx0 = l1_r("Side").x; mw0 = l1_r("Main").w;
    for (i = 0; i < QN(10000) && !bad; i++) {
        unsigned r;
        FZ_AT(i);
        r = g2_rand() % 100;
        int user = 1, leaves0 = 0, leaves1 = 0, n, e;
        for (n = 0; n < GY__TNODES; n++) leaves0 += gy__c.tn[n].used && gy__c.tn[n].leaf;
        d0 = g2_path("Side", p0);
        g2_save(before, sizeof before);
        if (r < 40) { gy_tile_focus(names[g2_rand() % 3]); key(l1_scene, (g2_rand() & 1 ? GY_MOD_SHIFT : 0) | GY_MOD_ALT, keys[g2_rand() % 12]); }
        else if (r < 60) { int x0 = (int)(g2_rand() % 900), y0 = (int)(g2_rand() % 500); l1_drag(x0, y0, (int)(g2_rand() % 900), (int)(g2_rand() % 500)); }
        else if (r < 66) { int x = (int)(g2_rand() % 900), y = (int)(g2_rand() % 120); gy_input_mouse(x, y); l1_scene(); gy_input_button(0, 1); l1_scene(); gy_input_button(0, 0); l1_scene(); gy_input_mouse(-100, -100); l1_scene(); }   /* strip and row clicks */
        else if (r < 70) { key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'T'); if (gy__more_is_open()) { int k = (int)(g2_rand() % 4); while (k--) key(l1_scene, 0, GY_KEY_DOWN); key(l1_scene, 0, g2_rand() & 1 ? GY_KEY_ENTER : GY_KEY_ESC); nk++; } }
        else if (r < 77) {                     /* code: a line, and its round trip */
            user = 0;
            if (gy_tiles_load(lines[g2_rand() % 7])) {
                g2_save(now, sizeof now);
                if (!gy_tiles_load(now)) { LOG("event %d: the save %s did not load; ", i, now); bad = 1; }
                g2_save(again, sizeof again);
                if (strcmp(now, again)) { LOG("event %d: save, load, save differs; ", i); bad = 1; }
            }
            frames(l1_scene, 2);
        }
        else if (r < 80) { user = 0; key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); }
        else if (r < 85) { user = 0; gy_tile_arrange(names[g2_rand() % 3], (int)(g2_rand() % 4)); frames(l1_scene, 2); }
        else if (r < 92) { user = 0; gy_offscreen(700 + (int)(g2_rand() % 600), 400 + (int)(g2_rand() % 300)); frames(l1_scene, 3); }
        else { user = 0; gy_tile_open(names[1 + g2_rand() % 2]); frames(l1_scene, 2); }
        if (gy__c.popup_id == 0 && gy__more_is_open()) { LOG("event %d: the list reads open with no popup; ", i); bad = 1; }
        if ((e = gy__tn_check())) { LOG("event %d (r %u): gy__tn_check %d, line %s; ", i, r, e, before); bad = 1; break; }
        for (n = 0; n < GY__TNODES; n++) leaves1 += gy__c.tn[n].used && gy__c.tn[n].leaf;
        d1 = g2_path("Side", p1);
        if (user && d0 >= 0 && d1 >= 0 && (d1 != d0 || memcmp(p0, p1, (size_t)d0))) {   /* the MOVE path: kept, or only shortened by a close */
            int k, ok = leaves1 < leaves0 && d1 <= d0;
            for (k = 0; ok && k < d1; k++) if (p1[k] > p0[k + d0 - d1]) ok = 0;
            if (!ok) { g2_save(now, sizeof now); LOG("event %d (r %u): Side's path changed by the user (%d -> %d levels), %s -> %s; ", i, r, d0, d1, before, now); bad = 1; }
        }
        {   gy__ir s = l1_r("Side");
            int alone = l1_leaf("Main") < 0 && l1_leaf("Log") < 0;
            if (l1_leaf("Side") < 0 || (!alone && s.w != 200) || s.x != sx0 || gy__c.tn[l1_leaf("Side")].ntabs != 1 || gy__tn_under_hider(l1_leaf("Side"))) {
                g2_save(now, sizeof now); LOG("event %d (r %u): Side at x %d, %d px (line %s, before %s); ", i, r, s.x, s.w, now, before); bad = 1; }
            if (l1_leaf("Main") >= 0 && l1_r("Main").w != mw0 && l1_r("Main").w > 0) resized = 1;
            if (l1_leaf("Main") >= 0 && l1_leaf("Log") >= 0 && gy__tn_shown(l1_leaf("Log")) && gy__tn_shown(l1_leaf("Main")) && l1_r("Main").x > l1_r("Log").x) moved = 1;
        }
    }
    gy_offscreen(900, 500); key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); frames(l1_scene, 2);
    if (bad) return 0;
    CHECK(moved && resized, "over the run the unlocked tiles never %s", !moved ? "moved" : "resized");
    LOG("%d events (%d list visits): Side always at x %d, 200 px, alone, shown; gy__tn_check 0; the MOVE path kept by the user; ", QN(10000), nk, sx0);
    return 1;
}

/* --- speed's audits get three G2 scenes: tabbed with an overflowing », stacked, and the list open -- */
static int g2_set_tabbed(void) {
    if (!g2_open(720, 460, "A;B;Log;Settings;Preview pane;Find;Outline;Terminal",
                 "gy2:v1:H0.400([A],T0.143,0.143,0.143,0.143,0.143,0.143*2([B],[Log],[Settings],[Preview pane],[Find],[Outline],[Terminal]))")) return 0;
    return 1;
}
static int g2_set_stacked(void) { return g2_open(720, 460, "A;B;C;D", "gy2:v1:H0.500([D],S0.333,0.333*1([A],[B],[C]))"); }
static int g2_set_list(void) {
    if (!g2_set_tabbed()) return 0;
    if (gy__test_no_more) return 1;            /* --no-more: no », no list; the tabbed scene again */
    gy_tile_focus("Log"); g2_scene();
    {   int h = g2_hider_n();
        gy__ir hm = { gy__c.tn[h].r.x + gy__c.tn[h].r.w - gy__c.rs.inset - (gy__c.rs.title - 3 * gy__c.rs.line), gy__c.tn[h].r.y + 2 * gy__c.rs.line, 1, 1 };
        click_at(g2_scene, hm.x + 2, hm.y + 2); }
    gy_input_mouse(-100, -100); frames(g2_scene, 2);
    return gy__more_is_open();
}

/* --- windowed: the open list on a real window rests --------------------------------------------- */
static void w_pump_frames(void (*body)(void));
static void g2_w_body(void) { int i; for (i = 0; i < G.n; i++) if (gy_tile(G.names[i])) gy_text("%s", G.names[i]); }
static int t_w_g2_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int ran = 0, L;
    char line[512];
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_g2_idle", .w = 700, .h = 500 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    memset(&G, 0, sizeof G);
    g2_tab_line(line, sizeof line, 16, 0, 0);
    gy_tiles_load(line);
    g2_tab_names(16, 0, NULL);
    w_pump_frames(g2_w_body);
    L = g2_leaf(g2_tabnames[0]);
    gy__c.tmore_leaf = L; gy__c.tmore_from = -1;
    gy__more_open(gy__id3(GY__K_MORE, L, 0), &gy__c.tmore_sel, 0);
    gy__ask(1);
    w_pump_frames(g2_w_body);
    CHECK(gy__more_is_open(), "the list did not stay open");
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {     /* 5 s, no input: the frame loop runs nothing */
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); g2_w_body(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents && gy__more_is_open(), "5 s of rest with the list open: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("the » list open on a real window: 5 s, 0 frames, 0 presents; ");
    return 1;                                  /* (no gy_frame here: with nothing asked for it would wait for input) */
}
