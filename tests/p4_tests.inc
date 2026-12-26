/* p4_tests.inc - 0.10 P4 (plans/plan-animation.md items 8, 22, 23, 27, 33): the focus ring glide, the tab
   fill slide and page fade, gy_connect, the caret glide, the theme fade, a floating tile's card. All on the
   fake clock, off screen. Included after anim_tests.inc (an_on, an_off) and t4_tests.inc. Each test turns
   motion on and off again (gytest runs every other test with motion off). */
static gy__tw *p4_tw(uint32_t id) {            /* the tween slot of id, NULL when none (no slot is made) */
    int i;
    for (i = 0; i < GY__TWN; i++) if (gy__c.tw[i].id == id) return &gy__c.tw[i];
    return NULL;
}
static int p4_fade(uint32_t key) { int i; for (i = 0; i < GY__FADES; i++) if (gy__c.fades[i].key == key) return 1; return 0; }
static int p4_idle(scene_fn f) { gy__c.anim_on = 0; tick(16); f(); return !gy_anim_busy() && !gy__c.anim_on; }
static int p4_settle(scene_fn f) { int n = 0; while (n < 80 && gy_anim_busy()) { tick(16); f(); n++; } return n; }

/* item 8: Tab moves the ring; it glides 150 ms and lands exactly; reduced and off jump */
static void p4_ring_scene(void) { gy_begin(); gy_button("Alpha"); gy_button("Bravo"); gy_button("Charlie wide"); gy_end(); }
static int t_p4_ring(void) {
    gy__tw *w;
    float a[4];
    int f, mid = 0;
    uint64_t on, off;
    if (!open_at(320, 200)) return 0;
    an_on(GY_MOTION_FULL);
    frames(p4_ring_scene, 2);
    key(p4_ring_scene, 0, GY_KEY_TAB);         /* the first stop: no ring before, so no glide */
    w = p4_tw(GY__P4_RING);
    CHECK(w && !w->moving, "the first Tab: a glide (slot %p)", (void *)w);
    memcpy(a, w->to, sizeof a);
    key(p4_ring_scene, 0, GY_KEY_TAB);
    CHECK(w->moving && gy_anim_busy(), "the second Tab: no glide");
    CHECK(w->to[1] != a[1] || w->to[0] != a[0], "the ring's target did not move");
    for (f = 0; f < 40 && gy_anim_busy(); f++) {
        tick(16); p4_ring_scene();
        if (w->moving && w->now[1] != a[1] && w->now[1] != w->to[1]) mid++;
    }
    CHECK(!w->moving && !memcmp(w->now, w->to, sizeof a), "not landed exactly");
    CHECK(f >= 8 && f <= 11 && mid >= 6, "%d frames (%d between) for 150 ms", f, mid);
    CHECK(p4_idle(p4_ring_scene), "a frame asked for after the ring landed");
    on = frame_hash();
    an_off(); frames(p4_ring_scene, 2); off = frame_hash();
    CHECK(on == off, "the settled ring differs from the motion-off ring");
    an_on(GY_MOTION_REDUCED);
    key(p4_ring_scene, 0, GY_KEY_TAB);
    CHECK(!gy_anim_busy(), "reduced: the ring glided");
    gy_motion(GY_MOTION_OFF);
    key(p4_ring_scene, 0, GY_KEY_TAB);
    CHECK(!gy_anim_busy(), "off: the ring glided");
    LOG("glide %d frames, lands exactly, 0 frames idle, settled = off, reduced and off instant; ", f);
    an_off();
    return 1;
}

/* item 27: gy_connect: away a frame or more, back elsewhere: it flies from the old place */
static int p4_show; static gy_rect p4_at, p4_got;
static void p4_conn_scene(void) { gy_begin(); if (p4_show) p4_got = gy_connect("card", p4_at); gy_end(); }
static int t_p4_connect(void) {
    int f;
    if (!open_at(320, 200)) return 0;
    an_on(GY_MOTION_FULL);
    p4_show = 1; p4_at = (gy_rect){ 10, 10, 40, 30 };
    frames(p4_conn_scene, 2);
    CHECK(p4_got.x == 10 && !gy_anim_busy(), "the first show is not at rest");
    p4_show = 0; frames(p4_conn_scene, 5);     /* gone five frames: the tween slot may go */
    p4_show = 1; p4_at = (gy_rect){ 200, 120, 80, 60 };
    tick(16); p4_conn_scene();
    CHECK(p4_got.x == 10 && p4_got.y == 10 && gy_anim_busy(), "back: not from the old place (%g,%g)", p4_got.x, p4_got.y);
    tick(125); p4_conn_scene();
    CHECK(p4_got.x > 10 && p4_got.x < 200 && p4_got.w > 40 && p4_got.w < 80, "half way: %g w %g", p4_got.x, p4_got.w);
    f = p4_settle(p4_conn_scene);
    CHECK(p4_got.x == 200 && p4_got.y == 120 && p4_got.w == 80 && p4_got.h == 60, "not landed exactly");
    CHECK(p4_idle(p4_conn_scene), "a frame asked for after the move");
    p4_at.x = 20; tick(16); p4_conn_scene();   /* shown every frame: a move tweens too */
    CHECK(p4_got.x == 200 && gy_anim_busy(), "a move while shown jumped");
    p4_settle(p4_conn_scene);
    an_on(GY_MOTION_REDUCED);
    p4_at.x = 90; tick(16); p4_conn_scene();
    CHECK(p4_got.x == 90 && !gy_anim_busy(), "reduced: it moved");
    LOG("back after 5 frames: from the old place, lands exactly in %d frames, reduced instant; ", f);
    an_off();
    return 1;
}

/* item 33: the caret glide: off by default; on, a step along the line glides 60 ms, another line jumps */
static char p4_buf[64] = "hello world";
static gy__ir p4_er;
static void p4_edit_scene(void) { gy_begin(); gy_edit("##p4e", p4_buf, (int)sizeof p4_buf); p4_er = gy__c.last; gy_end(); }
static int t_p4_caret(void) {
    gy__tw *w;
    int f;
    if (!open_at(320, 120)) return 0;
    an_on(GY_MOTION_FULL);
    frames(p4_edit_scene, 2);
    click_at(p4_edit_scene, p4_er.x + 6, p4_er.y + p4_er.h / 2);
    key(p4_edit_scene, 0, GY_KEY_HOME);
    key(p4_edit_scene, 0, GY_KEY_RIGHT);
    CHECK(!p4_tw(GY__P4_CARET) && !gy_anim_busy(), "off by default: the caret glided");
    gy_caret_glide(1);
    key(p4_edit_scene, 0, GY_KEY_RIGHT);
    key(p4_edit_scene, 0, GY_KEY_RIGHT);
    w = p4_tw(GY__P4_CARET);
    CHECK(w && w->moving && gy_anim_busy(), "on: a step did not glide");
    f = p4_settle(p4_edit_scene);
    CHECK(!w->moving && w->now[0] == w->to[0] && f <= 5, "not landed exactly (%d frames)", f);
    CHECK(p4_idle(p4_edit_scene) || gy__c.blink_ms, "a frame asked for after the glide");
    key(p4_edit_scene, 0, GY_KEY_END);          /* far along the line: instant */
    CHECK(!w->moving, "a long jump glided");
    gy_caret_glide(0);
    LOG("off by default; on: a step glides %d frames, a long jump is instant; ", f);
    an_off();
    return 1;
}

/* the theme fade: a light/dark switch fades the 24 colours 250 ms, then the mode's own exactly */
static void p4_theme_scene(void) { gy_begin(); gy_button("Alpha"); gy_text("text"); gy_end(); }
static int t_p4_theme(void) {
    gy_color dark_bg, light_bg, mid;
    int f;
    uint64_t on, off;
    if (!open_at(240, 120)) return 0;
    gy_theme_mode(GY_THEME_DARK); frames(p4_theme_scene, 2);
    dark_bg = gy__c.theme.bg;
    an_on(GY_MOTION_FULL);
    gy_theme_mode(GY_THEME_LIGHT);
    light_bg = gy__light_cols[GY_COL_BG];
    CHECK(gy__c.theme.bg == dark_bg && p4_fade(GY__P4_THEME), "the switch frame: not the old colours, or no fade");
    p4_theme_scene();
    tick(125); p4_theme_scene(); mid = gy__c.theme.bg;
    CHECK(mid != dark_bg && mid != light_bg, "half way: %08X (dark %08X, light %08X)", mid, dark_bg, light_bg);
    f = p4_settle(p4_theme_scene);
    CHECK(!memcmp(&gy__c.theme.bg, gy__light_cols, sizeof gy__light_cols) && !p4_fade(GY__P4_THEME), "not landed on the light colours exactly");
    CHECK(p4_idle(p4_theme_scene), "a frame asked for after the fade");
    on = frame_hash();
    an_off(); gy_theme_mode(GY_THEME_DARK); gy_theme_mode(GY_THEME_LIGHT);
    CHECK(!p4_fade(GY__P4_THEME), "off: a fade");
    frames(p4_theme_scene, 2); off = frame_hash();
    CHECK(on == off, "the settled light picture differs from the motion-off one");
    an_on(GY_MOTION_REDUCED);
    gy_theme_mode(GY_THEME_DARK);
    CHECK(p4_fade(GY__P4_THEME), "reduced: no colour fade");
    gy_theme_default();                        /* a theme call mid-fade: the fade gives way */
    CHECK(!p4_fade(GY__P4_THEME), "gy_theme_default did not stop the fade");
    an_off(); gy_theme_mode(GY_THEME_DARK); gy_theme_default();
    LOG("fade lands on the light colours in %d frames, then idle; off instant; reduced fades; ", f);
    return 1;
}

/* motion switched off mid-fade: the next gy_begin snaps the colours to the mode's own, then idle */
static int t_p4_theme_off_mid(void) {
    if (!open_at(240, 120)) return 0;
    an_off(); gy_theme_mode(GY_THEME_DARK); frames(p4_theme_scene, 2);
    an_on(GY_MOTION_FULL);
    gy_theme_mode(GY_THEME_LIGHT);
    p4_theme_scene(); tick(100); p4_theme_scene();
    CHECK(p4_fade(GY__P4_THEME) && gy__c.theme.bg != gy__light_cols[GY_COL_BG], "no fade in flight");
    an_off();
    p4_theme_scene();
    CHECK(!memcmp(&gy__c.theme.bg, gy__light_cols, sizeof gy__light_cols) && !p4_fade(GY__P4_THEME), "stuck part-way: %08X", gy__c.theme.bg);
    CHECK(p4_idle(p4_theme_scene), "a frame asked for after the snap");
    gy_theme_default();
    LOG("snaps to the light colours at once; ");
    return 1;
}

#ifndef GUICY_NO_OVERLAY
/* items 22 and 23: a tile stack's tab switch: the fill slides 200 ms, the new page fades in 150 ms */
static int t_p4_tabs(void) {
    gy__tw *w;
    uint32_t sid;
    int f, l;
    uint64_t on, off;
    if (!t4_open("gy2:v1:H0.500([Picker|Log],[Preview])")) return 0;
    an_on(GY_MOTION_FULL);
    w5_frames(2);
    l = t4_leaf("Picker");
    sid = gy__id3(GY__K_LSTRIP, l, 0);
    gy_tile_focus("Log"); w5_frames(1);
    if (gy__c.tn[l].tabs[gy__c.tn[l].active] != t4_t("Log")) { gy_tile_focus("Log"); w5_frames(1); }
    w = p4_tw(sid ^ 0x50345463u);
    CHECK(gy__c.tn[l].tabs[gy__c.tn[l].active] == t4_t("Log"), "Log is not shown");
    CHECK(w && w->moving && gy_anim_busy(), "the fill did not slide");
    CHECK(p4_fade(sid ^ 0x50345067u), "the page did not fade in");
    for (f = 0; f < 40 && gy_anim_busy(); f++) { tick(16); w5_frames(1); }
    CHECK(!w->moving && !memcmp(w->now, w->to, sizeof w->to) && !p4_fade(sid ^ 0x50345067u), "not landed exactly");
    CHECK(f >= 11 && f <= 14, "%d frames for a 200 ms slide", f);
    gy__c.anim_on = 0; tick(16); w5_frames(1);
    CHECK(!gy_anim_busy() && !gy__c.anim_on, "a frame asked for after the slide");
    on = frame_hash();
    an_off(); w5_frames(2); off = frame_hash();
    CHECK(on == off, "the settled strip differs from the motion-off one");
    gy_tile_focus("Picker"); w5_frames(2);
    CHECK(!gy_anim_busy() && !p4_fade(sid ^ 0x50345067u), "off: a slide or a fade");
    an_on(GY_MOTION_REDUCED);                  /* the strip last saw Log (off keeps no record): back to Picker */
    gy_tile_focus("Picker"); w5_frames(1);
    if (gy__c.tn[l].tabs[gy__c.tn[l].active] != t4_t("Picker")) w5_frames(1);
    CHECK(!w->moving && p4_fade(sid ^ 0x50345067u), "reduced: the fill slid (%d) or the page did not fade", w->moving);
    p4_settle(w5_run);
    LOG("slide %d frames, page fades in, lands exactly, idle, settled = off; reduced: fade only; ", f);
    an_off();
    return 1;
}

/* a floating tile's tab card: Esc flies it home to the float (it stopped at once before 0.10's P4) */
static int t_p4_float_card(void) {
    char a[GY__LINE_MAX], b[GY__LINE_MAX];
    gy__ir r;
    int x, y, f;
    if (!t4_open_ex(1540, 950, "Picker;Preview;Log;Settings;Extra", "gy2:v1:H0.500([Picker],[Preview]);F50,500,500,300[Log|Settings|Extra]")) return 0;
    an_on(GY_MOTION_FULL);
    r = gy__c.ovl[t4_o("Log")].r;
    t4_save(a, sizeof a);
    x = t4_tab2_x(r); y = r.y + GY__TITLE_H / 2;
    w5_move(x, y); w5_down(); w5_move(x + 20, y + 30); w5_move(x + 200, y - 300);
    CHECK(gy__c.td.on && gy__c.td.tile == t4_t("Settings"), "no drag of the float's tab");
    gy_input_key(GY_KEY_ESC, 1); w5_frames(1); gy_input_key(GY_KEY_ESC, 0);
    w5_up();
    CHECK(gy__c.gf_ms >= 150 && gy__c.gf_tile == t4_t("Settings"), "no card flying home (%d ms)", gy__c.gf_ms);
    for (f = 0; f < 40 && gy__c.gf_ms; f++) { tick(16); w5_frames(1); }
    CHECK(f >= 8 && f <= 17, "%d frames home", f);
    t4_save(b, sizeof b);
    CHECK(!strcmp(a, b), "the layout changed");
    gy__c.anim_on = 0; tick(16); w5_frames(1);
    CHECK(!gy__c.anim_on && !gy_anim_busy(), "a frame asked for once home");
    /* a docked tile dropped into the float's middle: the card flies in */
    r = gy__c.ovl[t4_o("Log")].r;
    {   gy__ir P = t4_r("Picker");
        w5_move(P.x + 30, P.y + GY__TITLE_H / 2); w5_down(); w5_move(P.x + 60, P.y + 60);
        w5_move(r.x + r.w / 2, r.y + r.h / 2); w5_move(r.x + r.w / 2 + 1, r.y + r.h / 2); w5_up();
    }
    if (t4_o("Picker") >= 0) {                 /* it stacked into the float */
        CHECK(gy__c.gf_ms == 180 && gy__c.gf_tile == t4_t("Picker"), "into the float: no card flying in (%d)", gy__c.gf_ms);
        p4_settle(w5_run);
        CHECK(gy__c.gf_ms == 0, "the card did not land");
    }
    an_off();
    LOG("a float's tab: Esc flies the card home in %d frames, layout kept; a drop into the float flies in; ", f);
    return 1;
}
#endif

#ifndef GUICY_NO_OVERLAY
#define P4_TILE_ROWS { "p4_tabs", t_p4_tabs, 1 }, { "p4_float_card", t_p4_float_card, 1 },
#else
#define P4_TILE_ROWS
#endif
#define P4_TEST_ROWS \
    { "p4_ring", t_p4_ring, 1 }, \
    { "p4_connect", t_p4_connect, 1 }, \
    { "p4_caret", t_p4_caret, 1 }, \
    { "p4_theme", t_p4_theme, 1 }, \
    { "p4_theme_off_mid", t_p4_theme_off_mid, 1 }, \
    P4_TILE_ROWS
