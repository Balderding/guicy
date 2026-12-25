/* m1_tests.inc - 0.10 tile motion (gy_motion): the key swap's slide, the drag's card, the drop's flight,
   Esc's flight home, motion off = instant. Included by gytest.c after t1_tests.inc (t1_scene, its helpers).
   gytest.c's main turns motion off for every other test; each test here turns it on and off again. */

static BOOL (WINAPI *m1_spi0)(UINT, UINT, PVOID, UINT);
static int m1_win_anim = 1;                    /* the stand-in's answer to SPI_GETCLIENTAREAANIMATION */
static BOOL WINAPI m1_spi(UINT a, UINT n, PVOID p, UINT w) {
    if (a == 0x1042) { *(BOOL *)p = m1_win_anim; return TRUE; }
    return m1_spi0(a, n, p, w);
}
static void m1_motion(int on) {               /* gy_motion(on), with Windows' setting answered as on */
    if (on && gy__os.spi != m1_spi) { m1_spi0 = gy__os.spi; gy__os.spi = m1_spi; }
    if (!on && gy__os.spi == m1_spi) gy__os.spi = m1_spi0;
    m1_win_anim = 1;
    gy_motion(on);
}
static const char *const m1_nm[4] = { "Picker", "Preview", "Log", "Settings" };
static void m1_rects(gy__ir *r) { int i; for (i = 0; i < 4; i++) r[i] = l1_r(m1_nm[i]); }
static int m1_between(gy__ir a, gy__ir b, gy__ir m) {   /* m strictly on the way from a to b on some side */
    int s[4], e[4], k, any = 0;
    if (a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h) return 0;
    if (m.x == b.x && m.y == b.y && m.w == b.w && m.h == b.h) return 1;   /* (rounded onto the end before the last frame) */
    { int s0[4] = { m.x - a.x, m.y - a.y, m.x + m.w - a.x - a.w, m.y + m.h - a.y - a.h }, e0[4] = { b.x - a.x, b.y - a.y, b.x + b.w - a.x - a.w, b.y + b.h - a.y - a.h }; memcpy(s, s0, sizeof s); memcpy(e, e0, sizeof e); }
    for (k = 0; k < 4; k++) {
        if (e[k] == 0) { if (s[k]) return 0; continue; }
        if ((e[k] > 0 && (s[k] < 0 || s[k] > e[k])) || (e[k] < 0 && (s[k] > 0 || s[k] < e[k]))) return 0;
        if (s[k] != e[k]) any = 1;
    }
    return any;
}
static int m1_idle(void) { gy__c.anim_on = 0; gy__c.passes = 0; t1_f(); return !gy__c.anim_on; }
static uint64_t m1_hash(void) { const uint32_t *p = gy_pixels(); uint64_t h = 1469598103934665603ull; int i, n = gy_width() * gy_height(); for (i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull; return h; }
static int m1_ghost_text(int mx, int my) {    /* the card's "Log" text, where the card is held at the pointer */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i, mx0 = gy__c.mx, my0 = gy__c.my;
    gy__ir g;
    gy__c.mx = mx; gy__c.my = my;              /* (the pointer of that frame) */
    g = gy__ghost_rect(gy__tile_find(gy__hash("Log", 0x711E)));
    gy__c.mx = mx0; gy__c.my = my0;
    for (i = 0; i < n; i++)
        if (!strcmp(tx[i].s, "Log") && (int)tx[i].r.x == g.x + GY__S.pad && (int)tx[i].r.y >= g.y && (int)tx[i].r.y < g.y + gy__c.rs.title) return 1;
    return 0;
}

/* the swap key: both tiles slide (frames while they move, eased in and out), land exactly, then no frame */
static int m1_swap_case(int on, gy__ir *fin, uint64_t *h) {
    gy__ir a[4], b[4];
    int i, moved = 0;
    if (!t1_open()) return 0;
    m1_motion(on);
    m1_rects(a);
    key_tk(t1_f, GY__TA_SWAP_R);
    m1_rects(b);
    for (i = 0; i < 4; i++) if (gy__c.tm_mask >> t1_t(m1_nm[i]) & 1) moved++;
    if (on) {
        CHECK(moved == 2, "on: %d tiles in flight, want 2", moved);
        for (i = 0; i < 4; i++) CHECK(t1_req(a[i], b[i]), "on: %s left its place on the key's frame", m1_nm[i]);
        CHECK(gy__c.anim_on, "on: no frame asked for");
        tick(110); t1_f(); m1_rects(b);
        tick(300); t1_f();
        CHECK(gy__c.tm_mask == 0, "on: still in flight after 410 ms");
    } else CHECK(moved == 0 && gy__c.tm_mask == 0, "off: %d tiles in flight", moved);
    m1_rects(fin);
    for (i = 0, moved = 0; i < 4; i++) if (!t1_req(a[i], fin[i])) moved++;
    CHECK(moved == 2, "%s: %d tiles moved, want 2", on ? "on" : "off", moved);
    CHECK(m1_idle(), "%s: a frame asked for once it settled", on ? "on" : "off");
    *h = m1_hash();
    m1_motion(0);
    return 1;
}
static int t_m1_key_swap(void) {
    gy__ir fon[4], foff[4], a[4], m[4];
    uint64_t hon, hoff;
    int i, mid = 0, f;
    m1_motion(0);
    if (!m1_swap_case(0, foff, &hoff)) return 0;
    if (!m1_swap_case(1, fon, &hon)) return 0;
    for (i = 0; i < 4; i++) CHECK(t1_req(fon[i], foff[i]), "%s lands at %d,%d %dx%d, instant gives %d,%d %dx%d", m1_nm[i], T1R(fon[i]), T1R(foff[i]));
    CHECK(hon == hoff, "the settled picture differs from motion off");
    /* mid-flight: on the way at every frame, more than one frame */
    if (!t1_open()) return 0;
    m1_motion(1);
    m1_rects(a);
    key_tk(t1_f, GY__TA_SWAP_R);
    for (f = 0; f < 40 && gy__c.tm_mask; f++) {
        tick(16); t1_f(); m1_rects(m);
        if (!gy__c.tm_mask) break;
        for (i = 0; i < 4; i++) if (!t1_req(a[i], foff[i])) { CHECK(m1_between(a[i], foff[i], m[i]), "frame %d: %s at %d,%d %dx%d, not on its way", f, m1_nm[i], T1R(m[i])); mid++; }
    }
    m1_rects(m);
    for (i = 0; i < 4; i++) CHECK(t1_req(m[i], foff[i]), "after the flight %s is not in place", m1_nm[i]);
    CHECK(f >= 8 && f <= 16, "%d frames of 16 ms for a 220 ms slide", f);
    CHECK(m1_idle(), "a frame asked for after the slide");
    if (!t1_open()) return 0;                  /* Windows' animation effects off: instant, as gy_motion(0) */
    m1_motion(1); m1_win_anim = 0;
    key_tk(t1_f, GY__TA_SWAP_R); m1_rects(m);
    CHECK(gy__c.tm_mask == 0, "Windows off: tiles in flight");
    for (i = 0; i < 4; i++) CHECK(t1_req(m[i], foff[i]), "Windows off: %s not in place at once", m1_nm[i]);
    CHECK(m1_idle(), "Windows off: a frame asked for");
    LOG("slide: %d frames, %d mid rects checked, lands as instant, picture equal, Windows off instant; ", f, mid);
    m1_motion(0);
    return 1;
}

/* the drag: a card under the pointer; the drop: the tile flies from the card into its slot */
static int t_m1_drop(void) {
    char loff[GY__LINE_MAX], lon[GY__LINE_MAX];
    gy__ir roff, g, r;
    int x, y, t, f;
    m1_motion(0);
    if (!t1_open()) return 0;                  /* motion off: no card, an instant drop */
    t1_zone_xy("Picker", GY__Z_LEFT, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.td.on, "off: no drag");
    CHECK(!m1_ghost_text(x, y), "off: a card under the pointer");
    t1_up(); t1_rest(); t1_save(loff); roff = l1_r("Log");
    CHECK(gy__c.tm_mask == 0 && gy__c.gf_ms == 0, "off: something in flight");
    if (!t1_open()) return 0;
    m1_motion(1);
    t1_zone_xy("Picker", GY__Z_LEFT, &x, &y); t1_drag_to("Log", x, y);
    CHECK(m1_ghost_text(x, y), "on: no card under the pointer at %d,%d", x, y);
    t1_move(x + 7, y + 3);
    CHECK(m1_ghost_text(x + 7, y + 3), "on: the card did not follow the pointer");
    t = t1_t("Log");
    g = gy__ghost_rect(t);
    t1_up(); t1_f();
    CHECK(gy__c.tm_mask >> t & 1, "on: the dropped tile is not in flight");
    r = l1_r("Log");
    CHECK(t1_req(r, g), "on: the flight starts at %d,%d %dx%d, the card was at %d,%d %dx%d", T1R(r), T1R(g));
    for (f = 0; f < 40 && gy__c.tm_mask; f++) { tick(16); t1_f(); }
    t1_rest(); t1_save(lon); r = l1_r("Log");
    CHECK(!strcmp(lon, loff), "on: the layout differs from the instant drop");
    CHECK(t1_req(r, roff), "on: lands at %d,%d %dx%d, instant %d,%d %dx%d", T1R(r), T1R(roff));
    CHECK(f >= 8 && f <= 14, "%d frames for a 180 ms flight", f);
    CHECK(m1_idle(), "a frame asked for after the flight");
    LOG("card follows the pointer, flight %d frames, lands as instant; ", f);
    m1_motion(0);
    return 1;
}

/* Esc mid-drag, and a drop on nothing: the card flies home; the layout never changes */
static int t_m1_cancel(void) {
    char a[GY__LINE_MAX], b[GY__LINE_MAX];
    int x, y, f, k;
    m1_motion(0);
    for (k = 0; k < 2; k++) {
        if (!t1_open()) return 0;
        m1_motion(1);
        t1_save(a);
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
        CHECK(gy__c.td.on, "case %d: no drag", k);
        if (k == 0) key(t1_f, 0, GY_KEY_ESC);
        else { t1_move(-50, -50); t1_up(); }   /* outside every tile */
        CHECK(!gy__c.td.on, "case %d: the drag did not end", k);
        CHECK(gy__c.gf_ms >= 150 && gy__c.gf_ms <= 250, "case %d: no card flying home (%d ms)", k, gy__c.gf_ms);
        CHECK(gy__c.anim_on, "case %d: no frame asked for", k);
        for (f = 0; f < 40 && gy__c.gf_ms; f++) { tick(16); t1_f(); }
        CHECK(f >= 8 && f <= 17, "case %d: %d frames home", k, f);
        t1_rest(); t1_save(b);
        CHECK(!strcmp(a, b), "case %d: the layout changed", k);
        CHECK(m1_idle(), "case %d: a frame asked for once home", k);
        m1_motion(0);
        if (!t1_open()) return 0;              /* off: no flight */
        t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
        if (k == 0) key(t1_f, 0, GY_KEY_ESC); else { t1_move(-50, -50); t1_up(); }
        CHECK(gy__c.gf_ms == 0, "case %d off: a card in flight", k);
    }
    LOG("Esc and a drop on nothing: home in time, layout kept, off instant; ");
    return 1;
}

/* review fixes on the tile motion (feat/dockanim review) */
static int t_rv_drop_jump(void) {             /* the release frame draws the tile at the card, not at its end */
    gy__ir g, r0, r1;
    int x, y, t;
    if (!t1_open()) return 0;
    m1_motion(1);
    t1_zone_xy("Picker", GY__Z_LEFT, &x, &y); t1_drag_to("Log", x, y);
    t = t1_t("Log"); g = gy__ghost_rect(t);
    t1_up(); r0 = l1_r("Log"); t1_f(); r1 = l1_r("Log");
    CHECK(!t1_req(r1, g) || t1_req(r0, g), "release frame drew the tile at its end rect, then it jumped back to the card");
    m1_motion(0);
    return 1;
}
static int t_rv_clear(void) {                 /* a load and a new drag stop a card in flight; Windows off mid-flight lands */
    char line[GY__LINE_MAX];
    int x, y, f;
    if (!t1_open()) return 0;
    m1_motion(1);
    t1_save(line);
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
    key(t1_f, 0, GY_KEY_ESC); t1_up();
    CHECK(gy__c.gf_ms > 0, "no card flying home");
    CHECK(gy_tiles_load(line), "the load was refused");
    CHECK(gy__c.gf_ms == 0 && gy__c.tm_mask == 0, "a load kept something in flight (%d, %d)", gy__c.gf_ms, (int)gy__c.tm_mask);
    CHECK(gy__c.gf_ms == 0 && gy__c.tm_mask == 0, "a load kept something in flight");
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
    key(t1_f, 0, GY_KEY_ESC); t1_up();
    CHECK(gy__c.gf_ms > 0, "no second card flying home");
    t1_zone_xy("Picker", GY__Z_MID, &x, &y); t1_drag_to("Log", x, y);
    CHECK(gy__c.gf_ms == 0, "a new drag kept the old card flying");
    key(t1_f, 0, GY_KEY_ESC);
    m1_win_anim = 0;                           /* Windows' setting turned off mid-flight: it lands at once */
    tick(16); t1_f();
    CHECK(gy__c.gf_ms == 0, "Windows off mid-flight: the card still flies");
    for (f = 0; f < 3; f++) t1_f();
    CHECK(m1_idle(), "a frame asked for after Windows went off");
    m1_motion(0);
    return 1;
}
