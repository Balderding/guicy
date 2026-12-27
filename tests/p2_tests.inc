/* p2_tests.inc - 0.10 P2: popups and overlays in motion (plans/plan-animation.md, package P2): a combo list's
   reveal and fade, a gy_popup layer, a tooltip's fade, an inner window's grow and fade, a modal's dim, toasts.
   All on the fake clock, off screen. Included after anim_tests.inc (an_on, an_off). Each test turns motion
   on and always off again (p2_run). Checks: frames while it moves, the settled picture equals motion off,
   no frame asked once it settles, and reduced / off. */
static struct { int sel, pop, tip, win, wopen, modal, toast_ms; gy_rect wr; gy__ir combo; const char *toast; } P2;
static void p2_scene(void) {
    gy_begin();
    gy_combo("Pick", &P2.sel, "one\0two\0three\0four\0");
    P2.combo = gy__c.last;
    (void)gy_button("Tip");
    if (P2.tip) gy_tip("A tooltip");
    if (P2.pop && gy_popup_begin("P2pop", (gy_rect){ 120, 20, 120, 80 })) { gy_text("in the popup"); gy_popup_end(); }
#ifndef GUICY_NO_OVERLAY
    if (P2.win) { if (gy_window_begin("P2win", &P2.wopen, &P2.wr, 0)) { gy_text("a window"); gy_window_end(); } }
    if (P2.modal && gy_modal_begin("P2modal", "Modal", 200, 0)) { gy_text("modal text"); gy_modal_end(); }
#endif
    if (P2.toast) { gy_toast(P2.toast, P2.toast_ms); P2.toast = NULL; }
    gy_end();
}
static int p2_settle(void) {                   /* frames until nothing moves (100 at most) */
    int f = 0;
    while (gy_anim_busy() && f < 100) { tick(16); p2_scene(); f++; }
    return f;
}
static void p2_reset(void) { memset(&P2, 0, sizeof P2); P2.wopen = 1; P2.wr = (gy_rect){ 30, 60, 160, 100 }; }
static int p2_open(int level) {
    p2_reset();
    if (!open_at(320, 240)) return 0;
    an_on(GY_MOTION_FULL); gy_motion(level);
    gy_input_mouse(-100, -100);
    frames(p2_scene, 2);
    return 1;
}
static void p2_click(int x, int y) {
    tick(450); gy_input_mouse(x, y); p2_scene(); gy_input_button(0, 1); p2_scene(); gy_input_button(0, 0); p2_scene();
}
static int p2_run(int (*f)(void)) { int ok = f(); an_off(); return ok; }   /* motion off again, pass or fail */

/* the combo list: opens with frames that differ from the end, lands on motion off's picture, closes with a
   fade (frames, then motion off's closed picture), then no frame is asked */
static int p2_combo_body(void) {
    uint64_t h[2][2];
    int k, fo[2], fc[2], mid = 0;
    for (k = 0; k < 2; k++) {
        if (!p2_open(k ? GY_MOTION_FULL : GY_MOTION_OFF)) return 0;
        { int x = P2.combo.x + P2.combo.w / 2, y = P2.combo.y + P2.combo.h / 2; uint32_t p[3]; int hot;
          tick(450); gy_input_mouse(x, y); p2_scene(); p[0] = gy__c.popup_id;
          gy_input_button(0, 1); p2_scene(); p[1] = gy__c.popup_id; hot = (int)gy__c.active; gy_input_button(0, 0); p2_scene(); p[2] = gy__c.popup_id;
          CHECK(gy__c.popup_id == gy__id("Pick"), "motion %d: the combo did not open (%x %x %x, hot %x, want %x, at %d,%d)", k, p[0], p[1], p[2], hot, gy__id("Pick"), x, y); }
        if (k) { uint64_t a = frame_hash(); tick(16); p2_scene(); mid = frame_hash() != a && gy_anim_busy(); }
        fo[k] = p2_settle();
        tick(16); p2_scene();
        CHECK(!gy__c.anim_on, "motion %d: a frame is asked after the list settled", k);
        h[k][0] = frame_hash();
        gy_input_key(GY_KEY_ESC, 1); p2_scene(); gy_input_key(GY_KEY_ESC, 0); tick(16); p2_scene();   /* the next frame (Esc asked it) starts the fade */
        CHECK(gy__c.popup_id == 0, "motion %d: Esc did not close the list", k);
        fc[k] = p2_settle();
        tick(16); p2_scene();
        CHECK(!gy__c.anim_on && !gy_anim_busy(), "motion %d: a frame is asked after the fade out (busy %d, in %d ms, fc %d)", k, gy_anim_busy(), (int)(gy__c.anim_at - g_now), fc[k]);
        h[k][1] = frame_hash();
        an_off();
    }
    CHECK(fo[0] == 0 && fc[0] == 0, "motion off moved (%d, %d frames)", fo[0], fc[0]);
    CHECK(mid, "the opening frames did not change");
    CHECK(fo[1] >= 5 && fo[1] <= 14, "the list took %d frames to open", fo[1]);
    CHECK(fc[1] >= 3 && fc[1] <= 10, "the list took %d frames to fade out", fc[1]);
    CHECK(h[0][0] == h[1][0], "the open list differs from motion off");
    CHECK(h[0][1] == h[1][1], "the closed picture differs from motion off");
    LOG("combo: opens in %d frames, fades out in %d, lands on motion off's pictures, then idle; ", fo[1], fc[1]);
    return 1;
}
static int t_p2_combo(void) { return p2_run(p2_combo_body); }

/* reduced: a fade only (no reveal clip), so frames still run; off at Windows: nothing moves */
static int p2_reduced_body(void) {
    int f, nc;
    if (!p2_open(GY_MOTION_REDUCED)) return 0;
    p2_click(P2.combo.x + P2.combo.w / 2, P2.combo.y + P2.combo.h / 2);
    tick(16); nc = gy__c.nclips; p2_scene();
    CHECK(gy__c.nclips == nc, "reduced motion added reveal clips (%d, was %d)", gy__c.nclips, nc);
    f = p2_settle();
    CHECK(f > 0, "reduced motion: no fade");
    an_off();
    if (!p2_open(GY_MOTION_FULL)) return 0;
    an_win = 0;                                /* Windows' animation effects off */
    p2_click(P2.combo.x + P2.combo.w / 2, P2.combo.y + P2.combo.h / 2);
    CHECK(!gy_anim_busy(), "Windows' setting off: the list still moves");
    gy__c.popup_id = 0; tick(16); p2_scene();
    CHECK(!gy_anim_busy(), "Windows' setting off: the list fades out");
    LOG("reduced: fade only, %d frames; Windows off: none; ", f);
    return 1;
}
static int t_p2_reduced(void) { return p2_run(p2_reduced_body); }

/* a gy_popup layer, a window, a modal, a tooltip: frames in, motion off's picture, frames out, idle */
static int p2_one(int what, int *fin, int *fout, uint64_t *hin, uint64_t *hout, int level) {
    if (!p2_open(level)) return 0;
    if (what == 0) { gy_popup_open("P2pop"); P2.pop = 1; }
    if (what == 1) { P2.win = 1; P2.wopen = 1; }
#ifndef GUICY_NO_OVERLAY
    if (what == 2) { gy_modal_open("P2modal"); P2.modal = 1; }
#endif
    if (what == 3) { gy_input_mouse(P2.combo.x + 4, P2.combo.y + P2.combo.h + 8); }
    tick(16); p2_scene();
    if (what == 3) { tick(600); p2_scene(); }
    *fin = p2_settle();
    tick(16); p2_scene();
    if (gy__c.anim_on) return -1;
    *hin = frame_hash();
    if (what == 0) gy_popup_close();
    if (what == 1) P2.wopen = 0;
#ifndef GUICY_NO_OVERLAY
    if (what == 2) gy_modal_close();
#endif
    if (what == 3) gy_input_mouse(-100, -100);
    tick(16); p2_scene();
    *fout = p2_settle();
    tick(16); p2_scene();
    if (gy__c.anim_on || gy_anim_busy()) return -2;
    *hout = frame_hash();
    an_off();
    return 1;
}
static int p2_layers_body(void) {
    static const char *const nm[4] = { "popup", "window", "modal", "tooltip" };
    int w, k;
    for (w = 0; w < 4; w++) {
        int fi[2], fo[2], r;
        uint64_t hi[2], ho[2];
#ifdef GUICY_NO_OVERLAY
        if (w == 1 || w == 2) continue;        /* no windows, no modals in this build */
#endif
        for (k = 0; k < 2; k++) {
            r = p2_one(w, &fi[k], &fo[k], &hi[k], &ho[k], k ? GY_MOTION_FULL : GY_MOTION_OFF);
            CHECK(r == 1, "%s, motion %d: %s", nm[w], k, r == 0 ? "no window" : r == -1 ? "a frame asked once it opened" : "a frame asked once it closed");
        }
        CHECK(fi[0] == 0 && fo[0] == 0, "%s: motion off moved", nm[w]);
        CHECK(fi[1] >= 3 && fo[1] >= 3, "%s: %d frames in, %d out", nm[w], fi[1], fo[1]);
        CHECK(hi[0] == hi[1] && ho[0] == ho[1], "%s: the settled picture differs from motion off", nm[w]);
        LOG("%s %d/%d; ", nm[w], fi[1], fo[1]);
    }
    return 1;
}
static int t_p2_layers(void) { return p2_run(p2_layers_body); }

/* toasts: in with frames, then no frame but one timer wake at the end; out with frames; then gone and idle.
   Motion off: shown at once, gone at the wake */
static int p2_toast_body(void) {
    int k, fi, fo;
    unsigned t0;
    for (k = 0; k < 2; k++) {
        if (!p2_open(k ? GY_MOTION_FULL : GY_MOTION_OFF)) return 0;
        t0 = g_now + 16;
        P2.toast = "Saved"; P2.toast_ms = 1000; tick(16); p2_scene();
        CHECK(gy_toast_count() == 1, "motion %d: no toast", k);
        fi = p2_settle();
        CHECK(k ? fi >= 5 : fi == 0, "motion %d: the toast came in over %d frames", k, fi);
        tick(16); p2_scene();
        CHECK(gy__c.anim_on && gy__c.anim_at == t0 + 1000u, "motion %d: no single wake at the toast's end (on %d, at %u, want %u)", k, gy__c.anim_on, gy__c.anim_at, t0 + 1000u);
        g_now = t0 + 1000u; gy_input_time(g_now); p2_scene();
        fo = p2_settle();
        CHECK(gy_toast_count() == 0, "motion %d: the toast is still there", k);
        CHECK(k ? fo >= 5 : fo == 0, "motion %d: the toast went over %d frames", k, fo);
        tick(16); p2_scene();
        CHECK(!gy__c.anim_on, "motion %d: a frame asked once the toast went", k);
        an_off();
    }
    {   int i;                                 /* 7 toasts: 6 at most, the oldest goes */
        if (!p2_open(GY_MOTION_OFF)) return 0;
        for (i = 0; i < 7; i++) gy_toast("note", 5000);
        CHECK(gy_toast_count() == 6, "%d toasts kept, want 6", gy_toast_count());
        g_now += 6000; gy_input_time(g_now); p2_scene();
        CHECK(gy_toast_count() == 0, "the toasts did not go");
    }
    LOG("toast: in, one wake while it waits, out, gone; 6 at most; ");
    return 1;
}
static int t_p2_toast(void) { return p2_run(p2_toast_body); }

/* a submenu that closes together with its parent menu (a click outside both) fades out too */
static int p2_sub_body(int pick) {
    int i, top = 0, sub = 0;
    if (!w2_open(800, 600)) return 0;
    an_on(GY_MOTION_FULL);
    w2_title_click(0); w2_hover_txt("Recent");
    for (i = 0; i < 30; i++) { tick(16); w2_ui(); }
    CHECK(gy__c.mlev[1].id, "Recent did not open");
    if (pick == 2) { gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(GY_KEY_ALT, 0); }
    else if (pick) { gy__ir r = w2_txt("two.txt"); click_at(w2_ui, W2CX(r), W2CY(r)); } else click_at(w2_ui, 700, 500);
    tick(16); w2_ui();
    CHECK(!gy__c.mlev[0].id && !gy__c.mlev[1].id, "the menus did not close");
    for (i = 0; i < GY__FADES; i++) if (gy__c.fades[i].key) { if (gy__c.fades[i].layer == GY__LAY_POP) top++; else if (gy__c.fades[i].layer == GY__LAY_POP + 1) sub++; }
    CHECK(top == 1 && sub == 1, "pick %d: fading out: %d menu(s), %d submenu(s)", pick, top, sub);
    for (i = 0; i < 60 && gy_anim_busy(); i++) { tick(16); w2_ui(); }
    CHECK(!gy_anim_busy(), "still busy after the fades");
    LOG("menu and submenu both fade out; ");
    return 1;
}
static int p2_sub_out(void) { return p2_sub_body(0); }
static int p2_sub_pick(void) { return p2_sub_body(1); }
static int p2_sub_alt(void) { return p2_sub_body(2); }
static int t_p2_sub_close(void) { return p2_run(p2_sub_out) && p2_run(p2_sub_pick) && p2_run(p2_sub_alt); }

/* packages together: a theme fade while a combo list opens and a tooltip shows; all settle, the
   picture is motion off's, then no frame is asked */
static int p2_mix_body(void) {
    uint64_t h[2];
    int k, f = 0;
    for (k = 0; k < 2; k++) {
        if (!p2_open(k ? GY_MOTION_FULL : GY_MOTION_OFF)) return 0;
        gy_theme_mode(GY_THEME_DARK); frames(p2_scene, 2);
        gy_theme_mode(GY_THEME_LIGHT); P2.tip = 1;
        p2_click(P2.combo.x + P2.combo.w / 2, P2.combo.y + P2.combo.h / 2);
        CHECK(gy__c.popup_id == gy__id("Pick"), "motion %d: the combo did not open", k);
        f = p2_settle();
        tick(16); p2_scene();
        CHECK(!gy_anim_busy() && !gy__c.anim_on, "motion %d: still busy after %d frames", k, f);
        CHECK(!memcmp(&gy__c.theme.bg, gy__light_cols, sizeof gy__light_cols), "motion %d: the colours are not the light ones", k);
        h[k] = frame_hash();
        an_off(); gy__c.popup_id = 0; tick(16); p2_scene(); gy_theme_default();
    }
    CHECK(h[0] == h[1], "the settled picture differs from motion off");
    LOG("theme fade, combo and tooltip settle together in %d frames, then idle; ", f);
    return 1;
}
static int t_p2_mix(void) { return p2_run(p2_mix_body); }

#define P2_TEST_ROWS \
    { "p2_mix", t_p2_mix, 1 }, \
    { "p2_sub_close", t_p2_sub_close, 1 }, \
    { "p2_combo", t_p2_combo, 1 }, \
    { "p2_reduced", t_p2_reduced, 1 }, \
    { "p2_layers", t_p2_layers, 1 }, \
    { "p2_toast", t_p2_toast, 1 },
