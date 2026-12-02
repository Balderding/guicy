/* full_tests.inc - the GUICY_TILING_FULL group (plans/full.md 5): user locks, layout undo, the title menu.
   Included by gytest.c in the full build only (build\gytest_full.exe). The scene is the l1 scene: Side (a
   left rule at 200 DIPs, with the lock under test), Main, Log, at 900 x 500: H(Side, H(Main, Log)). */

static char FA[GY_TILES_LINE], FB[GY_TILES_LINE], FC[GY_TILES_LINE], FD[GY_TILES_LINE + 16];
static char FL[24][GY_TILES_LINE];             /* a test's saved lines (static: 36 KB each) */
static uint64_t FM[24];                        /* and the user-closed masks beside them */
static const char *fu_extra[4];                /* tiles the scene asks for beside Side, Main and Log */
static int fu_nextra, fu_combo_on, fu_combo_sel;
static void fu_scene(void) {
    int i;
    gy_begin();
    if (gy_tile("Side")) gy_text("side panel");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) { gy_text("log"); if (fu_combo_on) gy_combo("Pick", &fu_combo_sel, "one\0two\0three\0four\0"); }
    for (i = 0; i < fu_nextra; i++) if (gy_tile(fu_extra[i])) gy_text("%s", fu_extra[i]);
    gy_end();
}
static int full_open(int lock) {
    fu_nextra = 0; fu_combo_on = 0; fu_combo_sel = 0;
    if (!l1_open(lock)) return 0;
    gy_allow_user_lock(1);
    fu_scene();
    return 1;
}
static int full_line(const char *s) { int r = gy_tiles_load(s); fu_scene(); return r; }
static int fu_t(const char *nm) { return gy__tile_find(gy__hash(nm, 0x711E)); }
static int fu_u(const char *nm) { int u = 0; gy_tile_locks(nm, &u); return u; }
static int fu_stored(const char *nm) { int t = fu_t(nm); return t >= 0 ? gy__c.tl[t].ulock : 0; }
static float fu_uw(const char *nm) { int t = fu_t(nm); return t >= 0 ? gy__c.tl[t].uw : 0; }
static void fu_save(char *b) { if (!gy_tiles_save(b, GY_TILES_LINE)) strcpy(b, "(save failed)"); }
static void fu_key(int mods, int k) { key(fu_scene, mods, k); }
static void fu_tk(int a) { key_tk(fu_scene, a); }   /* W2a.0: the binding, not a literal chord */
static void fu_focus(const char *nm) { gy_tile_focus(nm); fu_scene(); }
static void fu_lock(const char *nm) { fu_focus(nm); fu_tk(GY__TA_LOCK); }
static void fu_undo(void) { fu_key(GY_MOD_ALT, GY_KEY_BACK); }
static void fu_reset(void) { fu_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); }
static int fu_count(void) { return gy_layout_undo_count(); }
static int fu_tabs(const char *nm) { int l = l1_leaf(nm); return l >= 0 ? gy__c.tn[l].ntabs : 0; }
static int fu_same_leaf(const char *a, const char *b) { return l1_leaf(a) >= 0 && l1_leaf(a) == l1_leaf(b); }
static int fu_msg(const char *m) { return !strcmp(gy__c.lock_msg, m); }
static int fu_req(gy__ir a, gy__ir b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
/* press, move, release, each a frame, with time between drags so no two presses make a double-click */
static void fu_press(int x, int y) { tick(450); gy_input_mouse(x, y); fu_scene(); gy_input_button(0, 1); fu_scene(); }
static void fu_move(int x, int y) { gy_input_mouse(x, y); fu_scene(); }
static void fu_release(void) { gy_input_button(0, 0); fu_scene(); gy_input_mouse(-100, -100); fu_scene(); fu_scene(); }
static void fu_lost(void) { gy__c.down[0] = 0; fu_scene(); gy_input_mouse(-100, -100); fu_scene(); }   /* the button gone, no release message */
static void fu_drag(int x0, int y0, int x1, int y1) { fu_press(x0, y0); fu_move((x0 + x1) / 2, (y0 + y1) / 2); fu_move(x1, y1); fu_scene(); fu_release(); }
static void fu_div_xy(const char *a, int *x, int *y) { gy__ir r = l1_r(a); *x = r.x + r.w + gy__c.rs.split / 2; *y = r.y + r.h / 2; }   /* the divider right of a */
static void fu_title_xy(const char *nm, int *x, int *y) {   /* the tab with nm's name in its leaf's title bar */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    gy__ir r = l1_r(nm);
    *x = r.x + 20; *y = r.y + gy__c.rs.title / 2;
    for (i = 0; i < n; i++)
        if (!strcmp(tx[i].s, nm) && (int)tx[i].r.y >= r.y && (int)tx[i].r.y < r.y + gy__c.rs.title && (int)tx[i].r.x >= r.x && (int)tx[i].r.x < r.x + r.w) {
            *x = (int)tx[i].r.x + (int)tx[i].r.w / 2; *y = (int)tx[i].r.y + (int)tx[i].r.h / 2; return;
        }
}
/* the user's actions on Main (the l1 helpers a_* act on Side) */
static void m_swap(void) { fu_focus("Main"); fu_key(GY_MOD_ALT | GY_MOD_SHIFT, l1_r("Log").x > l1_r("Main").x ? GY_KEY_RIGHT : GY_KEY_DOWN); }   /* toward Log (below it at 900 x 800) */
static void m_grow(void) { fu_focus("Main"); fu_key(GY_MOD_ALT, GY_KEY_PLUS); }
static void m_shrink(void) { fu_focus("Main"); fu_key(GY_MOD_ALT, GY_KEY_MINUS); }
static void m_divider(void) { int x, y; fu_div_xy("Main", &x, &y); fu_drag(x, y, x + 90, y); }
static void m_flip(void) { fu_focus("Main"); fu_tk(GY__TA_FLIP); }
static void m_close(void) { fu_focus("Main"); fu_tk(GY__TA_CLOSE); }
static void m_stack(void) { gy__ir l = l1_r("Log"); int x, y; fu_title_xy("Main", &x, &y); fu_drag(x, y, l.x + l.w / 2, l.y + l.h / 2); }
static void m_stack_into(void) { gy__ir m = l1_r("Main"); int x, y; fu_title_xy("Log", &x, &y); fu_drag(x, y, m.x + m.w / 2, m.y + m.h / 2); }
static void m_drag_out(void) { gy__ir l = l1_r("Log"); int x, y; fu_title_xy("Main", &x, &y); fu_drag(x, y, l.x + 10, l.y + l.h - 30); }   /* T1: Log's LEFT zone (30 px up: clear of the bottom strip) */
static void m_tabclick(const char *nm) { int x, y; fu_title_xy(nm, &x, &y); fu_press(x, y); fu_release(); }
static void m_lost_drag(void) { gy__ir l = l1_r("Log"); int x, y; fu_title_xy("Main", &x, &y); fu_press(x, y); fu_move(l.x + l.w / 2, l.y + l.h / 2); fu_lost(); }
static void m_lost_div(void) { int x, y; fu_div_xy("Main", &x, &y); fu_press(x, y); fu_move(x + 30, y); fu_move(x + 60, y); fu_lost(); }
static void m_divclick(void) { int x, y; fu_div_xy("Main", &x, &y); fu_press(x, y); fu_release(); }
/* the title menu: a right press and release on the tab's title, no movement, then one frame */
static void m_rclick(const char *nm) {
    int x, y;
    fu_title_xy(nm, &x, &y);
    tick(450);
    gy_input_mouse(x, y); fu_scene();
    gy_input_button(1, 1); fu_scene();
    gy_input_button(1, 0); fu_scene();
    fu_scene();
}
static int fu_row(const char *label, gy__ir *r, gy_color *fg) {   /* a menu row's text, in the popup's block */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) {
        gy__ir b = gy__c.nblock_prev ? gy__c.block_prev[0] : (gy__ir){ 0, 0, 0, 0 };
        if (strcmp(tx[i].s, label) || !gy__inside(b, (int)tx[i].r.x + 1, (int)tx[i].r.y + 1)) continue;
        if (r) *r = (gy__ir){ (int)tx[i].r.x, (int)tx[i].r.y, (int)tx[i].r.w, (int)tx[i].r.h };
        if (fg) *fg = tx[i].fg;
        return 1;
    }
    return 0;
}
static int fu_row_live(const char *label) { gy_color c; return fu_row(label, NULL, &c) && c == gy_theme_get()->text; }
static int fu_row_grey(const char *label) { gy_color c; return fu_row(label, NULL, &c) && c == gy_theme_get()->text_off; }
static int fu_text_shown(const char *s) { const gy_test_text *tx; int n = gy_test_texts(&tx), i; for (i = 0; i < n; i++) if (!strncmp(tx[i].s, s, sizeof tx[i].s - 1)) return 1; return 0; }   /* a test text keeps 47 bytes */
/* the pointer on the row, 600 ms on the test clock: its hint shows */
static int fu_hint(const char *label, const char *hint) {
    gy__ir r;
    if (!fu_row(label, &r, NULL)) return 0;
    gy_input_mouse(r.x + 2, r.y + r.h / 2); fu_scene();
    tick(600); fu_scene();
    return fu_text_shown(hint);
}
/* a left press and release on a row; with run, one more frame so the pick runs */
static int m_pick_n(const char *label, int run) {
    gy__ir r;
    if (!fu_row(label, &r, NULL)) return 0;
    gy_input_mouse(r.x + 2, r.y + r.h / 2); fu_scene();
    gy_input_button(0, 1); fu_scene();
    gy_input_button(0, 0); fu_scene();
    if (run) { fu_scene(); gy_input_mouse(-100, -100); fu_scene(); }
    return 1;
}
static int m_pick(const char *label) { return m_pick_n(label, 1); }
static uint32_t fu_menu_owner(const char *nm) { return gy__id3(GY__K_TMENU, fu_t(nm), 0) ^ 0xC0E7u; }
static int fu_menu_open(const char *nm) { return gy__c.popup_id == fu_menu_owner(nm) && gy__c.popup_kind == 2 && gy__c.umenu == fu_t(nm) + 1; }
static int fu_inner(void) { int l = l1_leaf("Main"); return l >= 0 ? gy__c.tn[l].parent : -1; }   /* Main's container */
#define FZ() (gy__c.fitz > 0 ? gy__c.fitz : 1.0f)   /* fitz 0: never set, 100 % */
#define FCHK(cond, ...) do { if (gy__tn_check()) { LOG("gy__tn_check() = %d; ", gy__tn_check()); return 0; } CHECK(cond, __VA_ARGS__); } while (0)

/* the l1 tree: H(Side, H(Main, Log)), Main/Log the inner container's divider 0 */
static int fu_l1_tree(void) {
    char b[512];
    int l = l1_leaf("Main"), p;
    gy_tiles_save(b, sizeof b);
    if (l < 0 || (p = gy__c.tn[l].parent) < 0) return 0;
    return !strncmp(b, "gy2:v1:H0.", 10) && strstr(b, ",H0.") && strstr(b, "([Side],H") && strstr(b, "([Main],[Log]))")
        && gy__c.tn[p].arr == GY_H && gy__c.tn[p].nkids == 2 && gy__tn_kid(p, 0) == l && gy__c.tn[p].parent == gy__c.troot;
}

/* 2. the full build with nothing turned on: the l1 scene saves the default build's line */
static int t_full_neutral(void) {
    char b[512];
    if (!l1_open(0)) return 0;
    gy_tiles_save(b, sizeof b);
    CHECK(!strcmp(b, "gy2:v1:H0.226([Side],H0.500([Main],[Log]))"), "the l1 line is %s", b);
    CHECK(gy__c.user_lock_ok == 0 && gy__c.uring_n == 0, "allow %d, ring %d at the start", gy__c.user_lock_ok, gy__c.uring_n);
    LOG("the l1 scene saves %s, as the default build; ", b);
    return 1;
}

/* 3. allow off: the lock key (Alt+Shift+L) is the app's key, no lock; allow on: an unknown name gets 0 and no message */
static int t_full_allow_off(void) {
    int got = 0, u = -1;
    if (!l1_open(0)) return 0;
    fu_nextra = 0;
    gy_tiles_save(FA, GY_TILES_LINE);
    gy_tile_focus("Main"); l1_scene();
    hold_tk(GY__TA_LOCK, 1);
    gy_begin();
    if (gy_tile("Side")) {}
    if (gy_tile("Main")) {}
    if (gy_tile("Log")) {}
    got = gy_key_pressed(gy__c.tkeys[GY__TA_LOCK]);
    gy_end();
    hold_tk(GY__TA_LOCK, 0); l1_scene();
    gy_tile_locks("Main", &u);
    gy_tiles_save(FB, GY_TILES_LINE);
    CHECK(got == 1 && u == 0 && !strcmp(FA, FB), "allow off: the app got the lock key %d, Main's user bits %d, line %s", got, u, FB);
    CHECK(gy_tile_user_lock("Main", 1) == 0 && !gy__c.lock_msg[0], "allow off: gy_tile_user_lock gave 1 or a message (%s)", gy__c.lock_msg);
    gy_allow_user_lock(1);
    CHECK(gy_tile_user_lock("Nope", 1) == 0 && !gy__c.lock_msg[0], "an unknown name: 1 or a message (%s)", gy__c.lock_msg);
    LOG("allow off: the lock key reached the app, no lock, line equal; an unknown name: 0, no message; ");
    return 1;
}

/* 4. each user action refused on Main locked by the user, done once it is unlocked */
static int fu_case(const char *what, void (*act)(void), const char *want) {
    if (!full_open(GY_LOCK_MOVE)) return 0;
    FCHK(l1_tall || fu_l1_tree(), "%s: not the l1 tree", what);   /* at 900 x 800 Log splits Main top to bottom */
    fu_lock("Main");
    FCHK(fu_u("Main") == GY_LOCK_USER && (l1_tall ? gy__c.tl[fu_t("Main")].uh > 0 : fu_uw("Main") > 0 && gy__c.tl[fu_t("Main")].uh == 0), "%s: Alt+Shift+L gave %d, uw %.1f", what, fu_u("Main"), (double)fu_uw("Main"));
    fu_save(FA); act(); fu_save(FB);
    FCHK(!strcmp(FA, FB) && fu_msg(want), "%s on Main locked by the user: %s -> %s, message \"%s\"", what, FA, FB, gy__c.lock_msg);
    if (!full_open(GY_LOCK_MOVE)) return 0;
    fu_lock("Main"); fu_tk(GY__TA_LOCK);
    FCHK(fu_u("Main") == 0 && fu_msg("Unlocked: Main"), "%s: Alt+Shift+L twice left %d (%s)", what, fu_u("Main"), gy__c.lock_msg);
    fu_save(FA); act(); fu_save(FB);
    FCHK(strcmp(FA, FB) && strncmp(gy__c.lock_msg, "Locked", 6), "%s unlocked: line %s, message \"%s\"", what, FB, gy__c.lock_msg);
    return 1;
}
static int t_full_user_lock(void) {
    int ok = 1;
    ok &= fu_case("swap key", m_swap, "Locked: Main");
    ok &= ok && fu_case("grow key", m_grow, "Locked: Main");
    ok &= ok && fu_case("the Main/Log divider", m_divider, "Locked: Main");
    l1_tall = 1;
    ok &= ok && fu_case("flip key", m_flip, "Locked: Main");
    l1_tall = 0;
    ok &= ok && fu_case("close key", m_close, "Locked: Main");
    ok &= ok && fu_case("its title on Log's middle", m_stack, "Locked: Main");
    ok &= ok && fu_case("Log's title on its middle", m_stack_into, "Locked: Main");
    ok &= ok && fu_case("its title on Log's edge", m_drag_out, "Locked: Main");
    if (!ok) return 0;
    {   int p;
        if (!full_open(0)) return 0;
        fu_lock("Main"); p = fu_inner();
        CHECK(gy__may_div(p, 0) == 0, "gy__may_div let the Main/Log divider move");
    }
    LOG("8 actions: each refused on Main locked by the user (line byte-equal, \"Locked: Main\"), each done after Alt+Shift+L again; ");
    return 1;
}
static int t_full_user_padlock(void) {         /* the picture: Main's pill beside Side's code padlock */
    if (!full_open(GY_LOCK_MOVE)) return 0;
    fu_lock("Main");
    tick(2100); frames(fu_scene, 2);
    CHECK(fu_u("Main") == GY_LOCK_USER && !gy__c.lock_msg[0], "Main %d, message %s", fu_u("Main"), gy__c.lock_msg);
    return 1;
}

/* 5. code locks stay final */
static int t_full_code_final(void) {
    int code, p, i, w;
    float uw;
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_CLOSE)) return 0;
    fu_lock("Side");
    code = gy_tile_locks("Side", NULL);
    FCHK(fu_u("Side") == (GY_LOCK_SIZE | GY_LOCK_FLOAT | GY_LOCK_TABS) && code == (GY_LOCK_MOVE | GY_LOCK_CLOSE), "Alt+Shift+L on Side: user %d, code %d", fu_u("Side"), code);
    fu_tk(GY__TA_LOCK);
    FCHK(fu_u("Side") == 0 && gy_tile_locks("Side", NULL) == (GY_LOCK_MOVE | GY_LOCK_CLOSE), "Alt+Shift+L again: user %d", fu_u("Side"));
    fu_save(FA); fu_tk(GY__TA_CLOSE); fu_save(FB);
    FCHK(!strcmp(FA, FB) && l1_leaf("Side") >= 0, "Alt+Shift+X closed code-locked Side");
    CHECK(!strstr(FA, ";u="), "a line with code locks only has a tail: %s", FA);
    if (!full_open(GY_LOCK_ALL)) return 0;
    fu_lock("Side");
    FCHK(fu_u("Side") == 0 && fu_msg("Locked: Side"), "Alt+Shift+L on GY_LOCK_ALL: user %d, message %s", fu_u("Side"), gy__c.lock_msg);
    /* a. the same tile gets a code size */
    if (!full_open(0)) return 0;
    FCHK(fu_l1_tree(), "a: not the l1 tree");
    fu_lock("Main");
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_SIZE, .w = 300 }); frames(fu_scene, 2);
    fu_save(FA);
    FCHK((gy_tile_locks("Main", NULL) & GY_LOCK_SIZE) && !(fu_u("Main") & GY_LOCK_SIZE) && l1_r("Main").w == 300 && strstr(FA, ";u=1d,0.000,0.000,Main"),
         "a: code %d, user %d, Main %d px, line %s", gy_tile_locks("Main", NULL), fu_u("Main"), l1_r("Main").w, FA);
    CHECK(gy__may_div(fu_inner(), 0) == 0, "a: the divider moved");
    /* b. a code size on the sibling, the user tile on side a; then the code lock goes */
    if (!full_open(0)) return 0;
    fu_lock("Main"); uw = fu_uw("Main"); w = l1_r("Main").w;
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SIZE, .w = 300 }); frames(fu_scene, 2);
    p = fu_inner();
    FCHK(l1_r("Log").w == 300 && l1_r("Main").w + gy__c.rs.split + 300 == gy__c.tn[p].r.w && fu_u("Main") == GY_LOCK_USER && fu_uw("Main") == uw,
         "b: Log %d, Main %d, container %d, Main's bits %d", l1_r("Log").w, l1_r("Main").w, gy__c.tn[p].r.w, fu_u("Main"));
    CHECK(gy__may_div(p, 0) == 0, "b: the divider moved");
    for (i = 0; i < 5; i++) { gy_offscreen(900 + i * 175, 500); frames(fu_scene, 3); if (l1_r("Log").w != 300) { LOG("b: at %d px Log is %d; ", 900 + i * 175, l1_r("Log").w); return 0; } }
    gy_offscreen(900, 500); frames(fu_scene, 3);
    gy_tile_rule("Log", (gy_rule){ 0 }); frames(fu_scene, 2);
    FCHK(l1_r("Main").w == w, "b: with Log's lock gone Main is %d px, its captured width %d", l1_r("Main").w, w);
    /* c. a code size on side a, the user tile on side b */
    if (!full_open(0)) return 0;
    fu_lock("Log");
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_SIZE, .w = 300 }); frames(fu_scene, 2);
    p = fu_inner();
    FCHK(l1_r("Main").w == 300 && l1_r("Log").w == gy__c.tn[p].r.w - 300 - gy__c.rs.split, "c: Main %d, Log %d", l1_r("Main").w, l1_r("Log").w);
    CHECK(gy__may_div(p, 0) == 0, "c: the divider moved");
    for (i = 0; i < 5; i++) { gy_offscreen(900 + i * 175, 500); frames(fu_scene, 3); if (l1_r("Main").w != 300) { LOG("c: at %d px Main is %d; ", 900 + i * 175, l1_r("Main").w); return 0; } }
    /* e. user sizes never make code sizes give way */
    {   int MIN_W, s, pad, W, extra, MW;
        if (!full_open(GY_LOCK_SIZE)) return 0;
        fu_lock("Main"); uw = fu_uw("Main");
        gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_SIZE, .w = 300 }); frames(fu_scene, 2);
        MIN_W = gy__c.rs.tile_w; s = gy__c.rs.split; pad = gy__c.rs.pad;
        CHECK(uw > MIN_W + 40, "e: uw %.1f is not past MIN_W + 40", (double)uw);
        extra = 900 - gy__tile_area().w;
        W = 200 + s + MIN_W + s + 300 + pad + 20 + extra;
        gy_offscreen(W, 500); frames(fu_scene, 6);
        p = fu_inner(); MW = l1_r("Main").w;
        FCHK(FZ() == 1 && gy__c.giveway == 1 && gy__c.udrop == 0 && l1_r("Log").w == 300 && l1_r("Side").w == 200
             && MW == gy__c.tn[p].r.w - s - 300 && MW >= MIN_W && gy__c.lmin_w <= W && fu_u("Main") == GY_LOCK_USER && fu_uw("Main") == uw,
             "e: at %d px: zoom %.2f, give way %.2f, udrop %d, Log %d, Side %d, Main %d, lmin_w %d", W, (double)FZ(), (double)gy__c.giveway, gy__c.udrop, l1_r("Log").w, l1_r("Side").w, MW, gy__c.lmin_w);
        LOG("e: a losing user size at %d px: no zoom, Main %d px; ", W, MW);
        /* a held user size too big for the window */
        if (!full_open(GY_LOCK_SIZE)) return 0;
        fu_lock("Main");
        gy__c.tl[fu_t("Main")].uw = 600;       /* 200 + 600 + MIN_W + splits = 972: fits at 85 % of 854 px, not at 75 % of 700 */
        gy_offscreen(854, 500); frames(fu_scene, 8);
        fu_save(FA);
        FCHK(FZ() > 0.80f && FZ() < 0.90f && gy__c.giveway == 1 && gy__c.udrop == 0 && l1_r("Main").w == (int)(600 * gy__c.scale + 0.5f),
             "e: W1: zoom %.2f, give way %.2f, udrop %d, Main %d (want %d)", (double)FZ(), (double)gy__c.giveway, gy__c.udrop, l1_r("Main").w, (int)(600 * gy__c.scale + 0.5f));
        gy_offscreen(700, 500); tick(2100); frames(fu_scene, 8);   /* the lock message gone, so the note shows */
        fu_save(FB);
        FCHK(gy__c.udrop == 1 && FZ() == 1 && gy__c.giveway == 1 && l1_r("Side").w == 200 && l1_r("Main").w != 600 && fu_u("Main") == GY_LOCK_USER && !strcmp(FA, FB),
             "e: W2: udrop %d, zoom %.2f, give way %.2f, Side %d, Main %d, lines %s / %s", gy__c.udrop, (double)FZ(), (double)gy__c.giveway, l1_r("Side").w, l1_r("Main").w, FA, FB);
        CHECK(fu_text_shown("The window is too small: the locked sizes give way until it grows"), "e: W2: no gold note");
        gy_offscreen(854, 500); frames(fu_scene, 8);
        FCHK(gy__c.udrop == 0 && l1_r("Main").w == (int)(600 * gy__c.scale + 0.5f), "e: back at W1: udrop %d, Main %d", gy__c.udrop, l1_r("Main").w);
        LOG("e: a held user size: zoom %.2f at 854 px, dropped (udrop) at 700 px with Side 200, held again at 854; ", (double)FZ());
    }
    return 1;
}

/* 6. the layout lock refuses every user lock and undo path, the reset key too */
static int t_full_layout_lock(void) {
    if (!full_open(0)) return 0;
    a_grow(); a_grow();                        /* l1's: focus Side, Alt+= */
    fu_lock("Main");
    CHECK(fu_count() == 3 && fu_u("Main") == GY_LOCK_USER, "three steps: count %d, Main %d", fu_count(), fu_u("Main"));
    gy_layout_lock(1);
    fu_save(FA);
    fu_lock("Main");
    CHECK(fu_msg("Locked: the layout") && fu_u("Main") == GY_LOCK_USER, "Alt+Shift+L: %s", gy__c.lock_msg);
    CHECK(gy_tile_user_lock("Log", 1) == 0 && gy_tile_user_lock("Main", 0) == 0, "gy_tile_user_lock under the layout lock");
    fu_reset();
    FCHK(fu_msg("Locked: the layout") && fu_u("Main") == GY_LOCK_USER, "the reset key: %s, Main %d", gy__c.lock_msg, fu_u("Main"));
    fu_undo();
    CHECK(fu_msg("Locked: the layout"), "Alt+Backspace: %s", gy__c.lock_msg);
    CHECK(gy_layout_undo() == 0, "gy_layout_undo under the layout lock");
    fu_save(FB);
    CHECK(!strcmp(FA, FB) && fu_count() == 3 && strstr(FB, ";u="), "the layout lock: %s -> %s, count %d", FA, FB, fu_count());
    gy_layout_lock(0);
    LOG("the layout lock: Alt+Shift+L, the API, the reset key, Alt+Backspace and gy_layout_undo refused; line, locks and count kept; ");
    return 1;
}

/* 7. a user size is DIPs */
static int t_full_size_dips(void) {
    int W, lmin, i, x0, P;
    char t0[32], t1[32];
    float uw, k;
    if (!full_open(GY_LOCK_SIZE)) return 0;
    fu_lock("Main");
    W = l1_r("Main").w; lmin = gy__c.lmin_w;
    CHECK(lmin < 900, "lmin_w %d", lmin);
    x0 = gy__maxi(700, lmin + 20);
    for (i = 0; i < 10; i++) {
        int w = x0 + (1600 - x0) * i / 9;
        gy_offscreen(w, 500); frames(fu_scene, 3);
        if (FZ() != 1 || l1_r("Main").w != W) { LOG("at %d px: zoom %.2f, Main %d (want %d); ", w, (double)FZ(), l1_r("Main").w, W); return 0; }
    }
    snprintf(t0, sizeof t0, "%.3f", (double)fu_uw("Main"));
    gy_scale_set(1.25f); frames(fu_scene, 3);
    snprintf(t1, sizeof t1, "%.3f", (double)fu_uw("Main"));
    CHECK(l1_r("Main").w == (int)(W * 1.25f + 0.5f) && !strcmp(t0, t1), "at 1.25: Main %d (want %d), uw %s / %s", l1_r("Main").w, (int)(W * 1.25f + 0.5f), t0, t1);
    gy_scale_set(1); frames(fu_scene, 3);
    fu_tk(GY__TA_LOCK);                   /* unlock, shrink into GUICy's own zoom, lock there */
    CHECK(fu_u("Main") == 0, "unlock");
    for (W = 700; W > 300 && FZ() >= 1; W -= 20) { gy_offscreen(W, 500); frames(fu_scene, 4); }
    CHECK(FZ() < 1, "no zoom down to %d px", W);
    fu_lock("Main"); frames(fu_scene, 4);
    uw = fu_uw("Main"); P = l1_r("Main").w; k = gy__c.scale * (gy__c.giveway > 0 ? gy__c.giveway : 1);
    snprintf(t0, sizeof t0, "%.3f", (double)uw); snprintf(t1, sizeof t1, "%.3f", (double)((float)P / k));
    CHECK(!strcmp(t0, t1), "zoomed: uw %s, px / k %s", t0, t1);
    for (; FZ() < 1 && W < 1600; W += 50) { gy_offscreen(W, 500); frames(fu_scene, 4); }
    CHECK(FZ() == 1 && l1_r("Main").w == (int)(uw * gy__c.scale + 0.5f), "grown back: zoom %.2f, Main %d (want %d)", (double)FZ(), l1_r("Main").w, (int)(uw * gy__c.scale + 0.5f));
    W = l1_r("Main").w; lmin = gy__c.lmin_w;
    for (i = 0; i < 10; i++) {
        int w = gy__maxi(700, lmin + 20) + (1600 - gy__maxi(700, lmin + 20)) * i / 9;
        gy_offscreen(w, 500); frames(fu_scene, 3);
        if (l1_r("Main").w != W) { LOG("second sweep at %d px: Main %d (want %d); ", w, l1_r("Main").w, W); return 0; }
    }
    LOG("Main's user size held its DIPs over two sweeps, at 1.25 and after a lock taken at %.0f %% zoom (uw %s); ", (double)(k * 100), t0);
    return 1;
}

/* 8. one locked size a container: the second lock takes no size */
static int t_full_size_conflict(void) {
    int i, x0, W, p;
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_lock("Log");
    FCHK(fu_uw("Log") == 0 && (fu_u("Log") & GY_LOCK_MOVE) && !(fu_u("Log") & GY_LOCK_SIZE), "Log: uw %.1f, bits %d", (double)fu_uw("Log"), fu_u("Log"));
    W = l1_r("Main").w; x0 = gy__maxi(700, gy__c.lmin_w + 20);
    for (i = 0; i < 10; i++) {
        int w = x0 + (1600 - x0) * i / 9;
        gy_offscreen(w, 500); frames(fu_scene, 3);
        p = fu_inner();
        if (l1_r("Main").w != W || l1_r("Main").w + gy__c.rs.split + l1_r("Log").w != gy__c.tn[p].r.w) { LOG("at %d px: Main %d, Log %d, container %d; ", w, l1_r("Main").w, l1_r("Log").w, gy__c.tn[p].r.w); return 0; }
    }
    LOG("Log's lock took no size beside Main's; Main %d px over the sweep, no gap; ", W);
    return 1;
}

/* 9. the line round trip */
static gy__ir fu_rects[3];
static void fu_keep_rects(void) { fu_rects[0] = l1_r("Side"); fu_rects[1] = l1_r("Main"); fu_rects[2] = l1_r("Log"); }
static int fu_rects_same(void) { return fu_req(fu_rects[0], l1_r("Side")) && fu_req(fu_rects[1], l1_r("Main")) && fu_req(fu_rects[2], l1_r("Log")); }
static char fu_cname(int i, int k) { return (char)(k == 0 ? 1 + i % 31 : k == 1 ? 1 + i / 31 : 1); }
static int t_full_line_roundtrip(void) {
    int i, at, TL, L, sw, mw;
    char want[1024];
    if (!full_open(0)) return 0;
    fu_save(FA);
    fu_lock("Main");
    fu_save(FB);
    snprintf(want, sizeof want, "%s;u=1f,%.3f,0.000,Main", FA, (double)fu_uw("Main"));
    CHECK(!strcmp(FB, want), "the save %s, want %s", FB, want);
    fu_keep_rects();
    gy_shutdown();
    gy_allow_user_lock(1);                     /* the very first call: it makes the context */
    if (!open_at(900, 500)) return 0;
    CHECK(gy__c.user_lock_ok == 1, "the allow flag did not survive the setup");
    gy_scale_set(1);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200 });
    gy_input_mouse(-100, -100);
    CHECK(gy_tiles_load(FB) == 1, "the line did not load");
    frames(fu_scene, 3);
    fu_save(FC);
    CHECK(fu_u("Main") == GY_LOCK_USER && fu_rects_same() && !strcmp(FB, FC), "after the restart: Main %d, rects %s, line %s", fu_u("Main"), fu_rects_same() ? "same" : "moved", FC);
    gy_shutdown();                             /* the wrong order: the load before the allow */
    if (!open_at(900, 500)) return 0;
    gy_scale_set(1);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200 });
    gy_tiles_load(FB); frames(fu_scene, 2);
    gy_allow_user_lock(1); fu_scene();
    fu_save(FC);
    CHECK(fu_u("Main") == 0 && !strstr(FC, ";u="), "loaded before the allow: Main %d, line %s", fu_u("Main"), FC);
    /* two pins in nested containers */
    if (!full_open(0)) return 0;
    FCHK(fu_l1_tree(), "not the l1 tree");
    fu_lock("Side"); fu_lock("Main");
    sw = l1_r("Side").w; mw = l1_r("Main").w;
    FCHK((fu_u("Side") & GY_LOCK_SIZE) && (fu_u("Main") & GY_LOCK_SIZE) && fu_uw("Side") > 0 && fu_uw("Main") > 0, "two pins: Side %d, Main %d", fu_u("Side"), fu_u("Main"));
    fu_save(FA);
    CHECK(full_line(FA) == 1, "the two-pin line did not load");
    frames(fu_scene, 2); fu_save(FB);
    FCHK(!strcmp(FA, FB) && l1_r("Side").w == sw && l1_r("Main").w == mw, "two pins: %s -> %s, Side %d/%d, Main %d/%d", FA, FB, l1_r("Side").w, sw, l1_r("Main").w, mw);
    fu_focus("Log"); fu_tk(GY__TA_CLOSE);
    CHECK(fu_count() == 1 && l1_leaf("Log") < 0, "Alt+Shift+X on Log: count %d", fu_count());
    fu_undo(); fu_save(FB);
    FCHK(fu_count() == 0 && l1_leaf("Log") >= 0 && !strcmp(FA, FB) && l1_r("Side").w == sw && l1_r("Main").w == mw, "two pins through an undo: %s, count %d", FB, fu_count());
    /* a closed pinned tile holds no pin */
    if (!full_open(0)) return 0;
    fu_lock("Main");
    gy_tile_close("Main"); fu_scene();
    fu_save(FA);
    CHECK(fu_u("Main") == 0 && fu_stored("Main") == 0 && !strstr(FA, ";u="), "closed by the app: Main %d, line %s", fu_u("Main"), FA);
    gy_tiles_load(FA); fu_scene(); fu_save(FB);
    CHECK(!strcmp(FA, FB), "closed pin: %s -> %s", FA, FB);
    /* the worst line: 64 names of 63 control bytes, then every tile with the longest tail entry */
    gy_shutdown();
    gy_allow_user_lock(1);
    if (!open_at(4000, 2400)) return 0;
    at = sprintf(FA, "gy2:v1:");                /* H0.500([n0],H0.500([n1],...,H0.500([n62],[n63])...)) */
    for (i = 0; i < 64; i++) {
        int k;
        if (i < 63) at += sprintf(FA + at, "H0.500(");
        at += sprintf(FA + at, "[");
        for (k = 0; k < 63; k++) at += sprintf(FA + at, "\\x%02X", (unsigned char)fu_cname(i, k));
        at += sprintf(FA + at, "]");
        if (i < 63) at += sprintf(FA + at, ",");
    }
    for (i = 0; i < 63; i++) FA[at++] = ')';
    FA[at] = 0;
    TL = at;
    CHECK(TL == 16830, "the chain is %d bytes, want 16830", TL);
    CHECK(gy_tiles_load(FA) == 1, "the 64-tile chain did not load: %s", gy_last_error());
    {   int n, leaves = 0;
        for (n = 0; n < GY__TNODES; n++) if (gy__c.tn[n].used && gy__c.tn[n].leaf) { leaves++; if (gy__c.tn[n].ntabs != 1) leaves = -999; }
        CHECK(leaves == 64, "%d single-tab leaves", leaves); }
    fu_save(FB);
    CHECK(!strcmp(FA, FB), "the chain did not save back the same");
    for (i = 0; i < gy__c.ntl; i++) { gy__c.tl[i].ulock = GY_LOCK_USER; gy__c.tl[i].uw = gy__c.tl[i].uh = 16384; }
    CHECK(gy_tiles_save(FB, GY_TILES_LINE) == 1, "the worst line did not save");
    L = (int)strlen(FB);
    CHECK(L == TL + 17666 && L == 34496 && L < GY_TILES_LINE, "the worst line is %d bytes (tree %d), want %d", L, TL, TL + 17666);
    CHECK(gy_tiles_load(FB) == 1 && gy__tn_check() == 0, "the worst line did not load back (%s)", gy_last_error());
    fu_save(FC);
    CHECK(!strcmp(FB, FC), "the worst line did not save back the same");
    memset(FD, 'x', GY_TILES_LINE + 1); memcpy(FD, FB, (size_t)L); FD[GY_TILES_LINE + 1] = 0;   /* T4: the cap is computed (49,152) */
    CHECK(gy_tiles_load(FD) == 0, "a %d-byte line loaded", GY_TILES_LINE + 1);
    fu_save(FC);
    CHECK(!strcmp(FB, FC), "the refused long line changed the layout");
    LOG("Main's tail round-trips (restart in the documented order; the wrong order drops it); two nested pins keep their sizes through a load and an undo; a closed pin is gone; worst line: tree %d + tail 17666 = %d bytes; ", TL, L);
    return 1;
}

/* 10. hostile tails never hurt */
static int fu_tail_load(const char *tree, const char *tail, int *ntl_ok) {
    int n0;
    gy_tiles_load(tree); fu_scene();
    n0 = gy__c.ntl;
    snprintf(FD, GY_TILES_LINE, "%s%s", tree, tail);
    if (gy_tiles_load(FD) != 1) return 0;
    *ntl_ok = gy__c.ntl == n0;
    return 1;
}
static int fu_bits_ok(void) {
    static const char *const nm[] = { "Side", "Main", "Log" };
    int i;
    for (i = 0; i < 3; i++) { int t = fu_t(nm[i]); if (t >= 0 && ((gy__c.tl[t].ulock & ~GY_LOCK_USER) || (fu_u(nm[i]) & gy__c.tl[t].lock))) return 0; }
    return 1;
}
static int t_full_hostile_tail(void) {
    static const char tree[] = "gy2:v1:H0.300([Side],H0.500([Main],[Log]))";
    static char big[8192];
    struct { const char *tail; const char *who; int bits; } cs[] = {
        { ";u=ff,0,0,Main", "Main", 0x1d }, { ";u=-1,0,0,Main", "Main", 0 }, { ";u=1f,100,0,Nope", "Main", 0 },
        { ";u=0,0,0,Side", "Side", 0 }, { ";u=1f,0,0,Side", "Side", GY_LOCK_FLOAT | GY_LOCK_TABS },
        { ";u=1f,1e30,0,Main", "Main", 0x1d }, { ";u=1f,-5,0,Main", "Main", 0x1d }, { ";u=1f,nan,0,Main", "Main", 0x1d }, { ";u=1f,abc,0,Main", "Main", 0x1d },
        { ";u=Main", "Main", 0 }, { ";u=", "Main", 0 },
        { ";u=1f,0,0,aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa|1f,10,0,Main", "Main", 0x1f },
        { ";u=1f,0,0,Ma\\qin|1d,0,0,Log", "Log", 0x1d }, { ";u=1f,0,0,Ma\x01in|1d,0,0,Log", "Log", 0x1d },
    };
    int i, ok_ntl, sx0, at, k;
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    sx0 = l1_r("Side").x;
    for (i = 0; i < (int)(sizeof cs / sizeof *cs); i++) {
        CHECK(fu_tail_load(tree, cs[i].tail, &ok_ntl), "tail %d (%s) did not load", i, cs[i].tail);
        frames(fu_scene, 2);
        CHECK(ok_ntl && fu_bits_ok() && fu_u(cs[i].who) == cs[i].bits, "tail %d (%s): %s has %d (want %d), ntl %s", i, cs[i].tail, cs[i].who, fu_u(cs[i].who), cs[i].bits, ok_ntl ? "kept" : "CHANGED");
        CHECK(l1_r("Side").x == sx0 && l1_r("Side").w == 200 && fu_tabs("Side") == 1, "tail %d: Side at %d, %d px, %d tabs", i, l1_r("Side").x, l1_r("Side").w, fu_tabs("Side"));
        if (i == 11) CHECK(fu_uw("Main") == 10, "tail %d: uw %.1f, want 10", i, (double)fu_uw("Main"));
        if (i >= 5 && i <= 8) CHECK(fu_uw("Main") == 0 && !(fu_u("Main") & GY_LOCK_SIZE), "tail %d: an out-of-range axis kept (%.1f)", i, (double)fu_uw("Main"));
    }
    at = sprintf(big, ";u=");                  /* 200 entries of unknown names: no tile slot made, 64 read */
    for (k = 0; k < 200; k++) at += sprintf(big + at, "%s1f,0,0,x%d", k ? "|" : "", k);
    CHECK(fu_tail_load(tree, big, &ok_ntl) && ok_ntl && fu_bits_ok(), "the 200-entry tail");
    {   static const char tab[] = "gy2:v1:H0.300([Side],H0.500([Main],[A\\|B]))";   /* an escaped name that matches a tile */
        CHECK(fu_tail_load(tab, ";u=1d,0,0,A\\|B", &ok_ntl) && ok_ntl && fu_u("A|B") == 0x1d, "the tile \"A|B\": %d", fu_u("A|B")); }
    /* two locked sizes in one container: both kept, the layout holds the first */
    CHECK(fu_tail_load(tree, ";u=1f,300,0,Main|1f,250,0,Log", &ok_ntl) && ok_ntl, "two sizes");
    frames(fu_scene, 2);
    fu_save(FA);
    CHECK(fu_uw("Main") == 300 && fu_uw("Log") == 250 && (fu_u("Log") & GY_LOCK_SIZE) && l1_r("Main").w == 300, "two sizes: Main %.0f, Log %.0f, Main %d px", (double)fu_uw("Main"), (double)fu_uw("Log"), l1_r("Main").w);
    gy_tiles_load(FA); fu_scene(); fu_save(FB);
    CHECK(!strcmp(FA, FB), "two sizes: %s -> %s", FA, FB);
    /* the tree's end */
    fu_save(FA);
    CHECK(gy_tiles_load("gy2:v1:[Main];x=1") == 0 && gy_tiles_load("gy2:v1:[Main] ;u=1f,0,0,Main") == 0, "junk after the tree loaded");
    fu_save(FB);
    CHECK(!strcmp(FA, FB), "a refused line changed the layout");
    /* empty and broken loads change nothing */
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    fu_lock("Main"); fu_lock("Log");
    CHECK(fu_count() == 2, "two steps: %d", fu_count());
    fu_save(FA);
    {   int foc = gy__c.tfocus, zm = gy__c.tzoom;
        CHECK(gy_tiles_load("") == 0 && gy_tiles_load(NULL) == 0 && gy_tiles_load("H0.5([Main") == 0 && gy_tiles_load("gy2:v1:[]") == 0, "an empty or broken line loaded");
        fu_save(FB);
        CHECK(!strcmp(FA, FB) && fu_count() == 2 && fu_u("Main") == GY_LOCK_USER && gy__c.tfocus == foc && gy__c.tzoom == zm, "after empty and broken loads: %s, count %d, Main %d", FB, fu_count(), fu_u("Main"));
    }
    /* the same line after two pasts: the same tree */
    gy_tiles_load(tree); fu_scene(); fu_save(FA);
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    gy_tiles_load(tree); fu_scene(); fu_save(FB);
    CHECK(!strcmp(FA, FB), "the same line after a pinned past and a plain one: %s / %s", FA, FB);
    LOG("%d hostile tails, a 200-entry tail, an escaped name, two sizes in one container, junk, empty and broken lines: all safe; ", (int)(sizeof cs / sizeof *cs));
    return 1;
}

/* 11. allow off: lines load without their user locks */
static int t_full_allow_off_load(void) {
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_save(FA);
    gy_allow_user_lock(0); fu_scene();
    CHECK(fu_u("Main") == 0, "allow off kept Main's lock");
    gy_tiles_load(FA); fu_scene(); fu_save(FB);
    CHECK(fu_u("Main") == 0 && !strstr(FB, ";u="), "allow off: Main %d, line %s", fu_u("Main"), FB);
    gy_allow_user_lock(1);
    gy_tiles_load(FA); fu_scene(); fu_save(FB);
    CHECK(fu_u("Main") == GY_LOCK_USER && !strcmp(FA, FB), "allow on: Main %d, line %s", fu_u("Main"), FB);
    LOG("allow off: the tail is dropped; on: Main's lock is back; ");
    return 1;
}

/* 12. seven steps undone one by one, the closed set with them; reset and its message */
static int t_full_undo_steps(void) {
    int k, ok = 1;
    char tail[512];
    l1_tall = 1;
    if (!full_open(0)) { l1_tall = 0; return 0; }
    fu_save(FL[0]); FM[0] = gy__uclosed_now();
    for (k = 1; k <= 7; k++) {
        if (k == 1) m_swap();
        else if (k == 2) m_grow();
        else if (k == 3) m_flip();
        else if (k == 4) { fu_focus("Log"); fu_tk(GY__TA_CLOSE); }
        else if (k == 5) a_divider();
        else if (k == 6) a_stack();
        else fu_reset();
        fu_save(FL[k]); FM[k] = gy__uclosed_now();
        if (!strcmp(FL[k], FL[k - 1])) { LOG("action %d changed nothing (%s); ", k, FL[k]); ok = 0; }
    }
    l1_tall = 0;
    if (!ok) return 0;
    {   uint64_t lb = 1ull << fu_t("Log");
        CHECK(!(FM[3] & lb) && (FM[4] & lb) && (FM[5] & lb) && (FM[6] & lb) && !(FM[7] & lb), "the closed masks: %llx %llx %llx %llx", (unsigned long long)FM[3], (unsigned long long)FM[4], (unsigned long long)FM[6], (unsigned long long)FM[7]); }
    CHECK(fu_count() == 7, "count %d after seven actions", fu_count());
    for (k = 1; k <= 7; k++) {
        fu_undo();
        fu_save(FA);
        CHECK(!strcmp(FA, FL[7 - k]) && gy__uclosed_now() == FM[7 - k], "undo %d: %s, want %s", k, FA, FL[7 - k]);
        if (k == 1) { frames(fu_scene, 3); CHECK(l1_leaf("Log") < 0, "after the first undo Log came back"); }
    }
    fu_undo(); fu_save(FA);
    CHECK(!strcmp(FA, FL[0]) && fu_msg("Nothing to undo") && fu_count() == 0, "an eighth undo: %s (%s)", FA, gy__c.lock_msg);
    /* reset clears the user's locks, one undo brings them back; the message names the undo key */
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_save(FA);
    strcpy(tail, strstr(FA, ";u=") ? strstr(FA, ";u=") : "");
    fu_reset();
    fu_save(FB);
    CHECK(fu_u("Main") == 0 && !strstr(FB, ";u=") && fu_msg("Code layout (Alt+Backspace to undo)"), "the reset: Main %d, line %s, message %s", fu_u("Main"), FB, gy__c.lock_msg);
    fu_undo(); fu_save(FB);
    CHECK(fu_u("Main") == GY_LOCK_USER && strstr(FB, ";u=") && !strcmp(strstr(FB, ";u="), tail), "the undo of the reset: Main %d, line %s", fu_u("Main"), FB);
    CHECK(gy_tile_keys_load("undo=Ctrl+Z;") == 1, "rebinding undo");
    fu_reset();
    CHECK(fu_msg("Code layout (Ctrl+Z to undo)"), "after the rebind: %s", gy__c.lock_msg);
    fu_key(GY_MOD_CTRL, 'Z'); fu_save(FB);
    CHECK(fu_u("Main") == GY_LOCK_USER && !strcmp(FA, FB), "Ctrl+Z did not undo the reset");
    LOG("swap, grow, flip, close, divider, stack, reset: seven undos give each line and closed set back; reset and Ctrl+Z; ");
    return 1;
}

/* 13. the ring keeps 16 */
static int t_full_undo_ring16(void) {
    int k;
    if (!full_open(0)) return 0;
    fu_save(FL[0]);
    for (k = 1; k <= 20; k++) {
        if (k % 4 == 1 || k % 4 == 2) m_grow(); else m_shrink();
        fu_save(FL[k % 24]);
        CHECK(strcmp(FL[k % 24], FL[(k - 1) % 24]), "action %d changed nothing", k);
    }
    CHECK(fu_count() == 16, "count %d after 20 actions", fu_count());
    for (k = 0; k < 16; k++) fu_undo();
    fu_save(FA);
    CHECK(!strcmp(FA, FL[4]) && fu_count() == 0, "16 undos end on %s, want L4 %s", FA, FL[4]);
    fu_undo(); fu_save(FB);
    CHECK(!strcmp(FA, FB) && fu_msg("Nothing to undo"), "a 17th undo changed the layout");
    LOG("20 steps: 16 kept, 16 undos end on L4; ");
    return 1;
}

/* 14. what is never a step; drags and keys; the double-click */
static int t_full_undo_quiet(void) {
    int c0, x, y, n;
    if (!full_open(0)) return 0;
    fu_focus("Main"); fu_key(GY_MOD_ALT, GY_KEY_RIGHT); fu_key(GY_MOD_ALT, GY_KEY_LEFT);
    fu_tk(GY__TA_ZOOM); fu_tk(GY__TA_ZOOM); fu_tk(GY__TA_TAB);
    CHECK(fu_count() == 0 && gy__c.ubefore_ok == 0, "focus, zoom and next tab: count %d", fu_count());
    m_lost_drag();
    CHECK(fu_count() == 0 && gy__c.ubefore_ok == 0 && gy__c.td.tile < 0, "a lost title drag: count %d, ubefore_ok %d", fu_count(), gy__c.ubefore_ok);
    gy_tile_close("Log"); fu_scene(); gy_tile_open("Log"); fu_scene();
    CHECK(fu_count() == 0 && gy__c.ubefore_ok == 0, "the app's open and close: count %d", fu_count());
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_CLOSE }); fu_scene();
    fu_focus("Log"); fu_tk(GY__TA_CLOSE);
    CHECK(fu_msg("Locked: Log") && l1_leaf("Log") >= 0 && fu_count() == 0 && gy__c.ubefore_ok == 0, "a refused Alt+Shift+X: %s, count %d", gy__c.lock_msg, fu_count());
    /* the last tile's close is a step, and its undo works on an empty tree */
    if (!full_open(0)) return 0;
    for (n = 0; n < 3; n++) { fu_save(FL[n]); fu_tk(GY__TA_CLOSE); }
    CHECK(fu_count() == 3 && gy__c.troot == -1 && gy__c.tfocus == -1, "three closes: count %d, root %d", fu_count(), gy__c.troot);
    CHECK(gy_layout_undo() == 1, "the undo on an empty tree failed");
    fu_save(FA);
    CHECK(!strcmp(FA, FL[2]) && gy__c.tfocus == gy__c.troot && gy__c.troot >= 0, "the undo of the last close: %s, want %s", FA, FL[2]);
    /* a divider press with no movement: a step exactly when it changed the line */
    if (!full_open(0)) return 0;
    FCHK(fu_l1_tree() && fu_count() == 0, "not the l1 tree");
    fu_save(FA); m_divclick(); fu_save(FB);
    CHECK(fu_count() == (strcmp(FA, FB) != 0) && gy__c.ubefore_ok == 0 && gy__c.udiv_n == -1, "a divider click: count %d, changed %d", fu_count(), strcmp(FA, FB) != 0);
    LOG("a divider click %s the line; ", strcmp(FA, FB) ? "nudged" : "kept");
    /* b. a tab click */
    if (!full_open(0)) return 0;
    m_stack();
    fu_save(FA); gy_tiles_load(FA); fu_scene();
    CHECK(fu_count() == 0 && fu_tabs("Main") == 2, "the stack: count %d, tabs %d", fu_count(), fu_tabs("Main"));
    {   int l = l1_leaf("Main"), a0 = gy__c.tn[l].active;
        m_tabclick(gy__c.tn[l].tabs[!a0] == fu_t("Main") ? "Main" : "Log");
        CHECK(gy__c.tn[l].active != a0 && fu_count() == 0, "a tab click: active %d (was %d), count %d", gy__c.tn[l].active, a0, fu_count()); }
    /* c. drags and keys */
    if (!full_open(0)) return 0;
    fu_save(FL[0]); m_lost_div();
    CHECK(fu_count() == 1 && gy__c.active == 0 && gy__c.udiv_n == -1, "a lost divider drag: count %d, active %x, udiv_n %d", fu_count(), gy__c.active, gy__c.udiv_n);
    fu_save(FL[1]);
    {   gy__ir l = l1_r("Log");
        fu_title_xy("Main", &x, &y); fu_press(x, y); fu_move(l.x + 10, l.y + l.h - 40); fu_move(l.x + 10, l.y + l.h - 30);   /* T1: Log's LEFT zone */
        fu_focus("Main");
        gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_PLUS, 1); fu_scene(); gy_input_key(GY_KEY_PLUS, 0); gy_input_key(GY_KEY_ALT, 0); fu_scene();
        CHECK(fu_msg("Let go of the drag first") && fu_count() == 1, "Alt+= mid title drag: %s, count %d", gy__c.lock_msg, fu_count());
        fu_release();
        CHECK(fu_count() == 2, "the title drop: count %d", fu_count()); }
    fu_save(FL[2]);
    fu_div_xy(l1_leaf("Main") >= 0 && l1_r("Main").x < l1_r("Log").x ? "Main" : "Log", &x, &y);
    fu_press(x, y); fu_move(x + 30, y); fu_move(x + 60, y);
    gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_PLUS, 1); fu_scene(); gy_input_key(GY_KEY_PLUS, 0); fu_scene();
    hold_tk(GY__TA_LOCK, 1); fu_scene(); hold_tk(GY__TA_LOCK, 0); fu_scene();   /* Alt is still held; the lock key adds Shift, then all go */
    CHECK(fu_msg("Let go of the drag first") && fu_u("Main") == 0 && fu_count() == 2, "keys mid divider drag: %s, Main %d, count %d", gy__c.lock_msg, fu_u("Main"), fu_count());
    fu_release();
    CHECK(fu_count() == 3, "the divider drop: count %d", fu_count());
    fu_save(FL[3]);
    m_grow();
    CHECK(fu_count() == 4, "a grow: count %d", fu_count());
    for (n = 3; n >= 0; n--) { fu_undo(); fu_save(FA); CHECK(!strcmp(FA, FL[n]), "undo to L%d: %s, want %s", n, FA, FL[n]); }
    if (!full_open(0)) return 0;
    m_lost_div();
    CHECK(gy_layout_undo() == 1, "the undo after a lost divider drag was refused (%s)", gy__c.lock_msg);
    /* d. the double-click */
    if (!full_open(0)) return 0;
    m_divider();
    CHECK(fu_count() == 1, "the 90 px drag: count %d", fu_count());
    fu_save(FL[0]);
    fu_div_xy("Main", &x, &y);
    tick(450);
    gy_input_mouse(x, y); fu_scene();
    gy_input_button(0, 1); fu_scene(); gy_input_button(0, 0); fu_scene();
    fu_save(FL[1]);
    c0 = fu_count();
    gy_input_button(0, 1); fu_scene();         /* the second press: the double-click */
    gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_PLUS, 1); fu_scene();
    CHECK(fu_msg("Let go of the drag first") && gy__c.udiv_n == fu_inner() && gy__c.udiv == 0x7D1Du + (uint32_t)fu_inner() && fu_count() == c0 + 1,
          "Alt+= after the double-click: %s, udiv_n %d, count %d (was %d)", gy__c.lock_msg, gy__c.udiv_n, fu_count(), c0);
    gy_input_key(GY_KEY_PLUS, 0); gy_input_key(GY_KEY_ALT, 0);
    gy_input_button(0, 0); fu_scene(); gy_input_mouse(-100, -100); fu_scene();
    fu_save(FL[2]);
    CHECK(strstr(FL[2], "H0.500([Main],[Log])") && fu_count() == 1 + (strcmp(FL[0], FL[1]) != 0) + (strcmp(FL[1], FL[2]) != 0) && fu_count() == c0 + 1,
          "the double-click: %s, count %d", FL[2], fu_count());
    CHECK(gy__c.udiv_n == -1 && gy__c.ubefore_ok == 0, "after the release: udiv_n %d", gy__c.udiv_n);
    fu_undo(); fu_save(FA);
    CHECK(!strcmp(FA, FL[1]), "the undo of the double-click: %s, want %s", FA, FL[1]);
    LOG("focus, zoom, tabs, lost drags and app calls are no step; the last close is; drags are one step each, keys mid-drag refused; a double-click is one step; ");
    return 1;
}

/* 15. undo through the gate */
static void fu_scene_tool(void) { fu_extra[0] = "Tool"; fu_nextra = 1; fu_scene(); }
static int t_full_undo_gate(void) {
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_SIZE)) return 0;
    {   int sx = l1_r("Side").x;
        gy__upush("H0.900([Main],[Side])", 0);
        fu_undo();
        CHECK(l1_r("Side").x == sx && l1_r("Side").w == 200 && fu_tabs("Side") == 1, "the hostile step moved Side to %d, %d px", l1_r("Side").x, l1_r("Side").w); }
    if (!full_open(0)) return 0;
    m_grow(); m_grow();
    gy__upush("gy2:v1:[]", 0);
    fu_save(FA); fu_undo(); fu_save(FB);
    CHECK(fu_msg("Undo lost: the saved layout could not be read") && !strcmp(FA, FB) && fu_count() == 0, "an unreadable step: %s, count %d", gy__c.lock_msg, fu_count());
    m_grow(); m_grow();
    gy_tiles_version(2);
    fu_save(FA);
    CHECK(gy_layout_undo() == 0 && fu_count() == 0, "an undo across a version change");
    fu_save(FB);
    gy_tiles_version(1);
    CHECK(!strcmp(strchr(FA, ':') + 1 + 3, strchr(FB, ':') + 1 + 3), "the version change: the layout changed");
    /* closed-set part 1: an undo never reopens a tile the app closed */
    if (!full_open(0)) return 0;
    fu_save(FA); gy_tile_close("Log"); fu_scene();
    gy__upush(FA, 0); fu_undo(); frames(fu_scene, 3);
    CHECK(l1_leaf("Log") < 0 && gy__c.tl[fu_t("Log")].hidden == 1, "the undo reopened Log");
    /* part 2: a tile the app opened after the snapshot comes back */
    if (!full_open(0)) return 0;
    fu_save(FA); gy_tile_open("Tool"); fu_scene_tool();
    gy__upush(FA, 0); fu_extra[0] = "Tool"; fu_nextra = 1; fu_undo(); fu_scene_tool();
    CHECK(l1_leaf("Tool") >= 0, "Tool did not come back after the undo");
    /* an empty tree after the undo, by the key and by the call */
    if (!full_open(0)) return 0;
    fu_save(FA);
    gy_tile_close("Side"); gy_tile_close("Main"); gy_tile_close("Log"); gy_tile_open("Tool"); fu_scene_tool();
    gy__upush(FA, 0);
    fu_extra[0] = "Tool"; fu_nextra = 1;
    fu_undo(); fu_scene_tool();
    CHECK(l1_leaf("Tool") >= 0 && l1_leaf("Side") < 0 && l1_leaf("Main") < 0 && l1_leaf("Log") < 0, "after the key undo: Tool %d, Side %d", l1_leaf("Tool"), l1_leaf("Side"));
    if (!full_open(0)) return 0;
    fu_save(FA);
    gy_tile_close("Side"); gy_tile_close("Main"); gy_tile_close("Log"); gy_tile_open("Tool"); fu_scene_tool();
    gy__upush(FA, 0);
    CHECK(gy_layout_undo() == 1 && gy__c.troot == -1 && gy__c.tfocus == -1, "the call undo: root %d", gy__c.troot);
    fu_scene_tool();
    CHECK(l1_leaf("Tool") >= 0 && l1_leaf("Main") < 0, "after the call undo and a frame Tool is not alone");
    /* an undo while a drag is held */
    if (!full_open(0)) return 0;
    {   gy__ir l = l1_r("Log"); int x, y;
        fu_title_xy("Main", &x, &y); fu_press(x, y); fu_move(l.x + 10, l.y + l.h - 40); fu_move(l.x + 10, l.y + l.h - 30);   /* T1: Log's LEFT zone */
        fu_focus("Main"); gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_BACK, 1); fu_scene(); gy_input_key(GY_KEY_BACK, 0); gy_input_key(GY_KEY_ALT, 0); fu_scene();
        CHECK(fu_msg("Let go of the drag first") && fu_count() == 0, "an undo mid-drag: %s", gy__c.lock_msg);
        fu_release();
        CHECK(fu_count() == 1, "the drop after the refused undo: count %d", fu_count()); }
    LOG("a hostile step puts Side back on its rule; unreadable steps and a version change clear the ring; app-closed tiles stay closed, app-opened ones come back; empty trees; no undo mid-drag; ");
    return 1;
}

/* 16. a lock is one step; undo never touches code bits */
static int t_full_undo_lock(void) {
    if (!full_open(GY_LOCK_MOVE)) return 0;
    fu_save(FA); fu_lock("Main");
    CHECK(fu_count() == 1, "Alt+Shift+L: count %d", fu_count());
    fu_undo(); fu_save(FB);
    CHECK(fu_u("Main") == 0 && !strcmp(FA, FB) && gy_tile_locks("Side", NULL) == GY_LOCK_MOVE, "the undo of a lock: Main %d, line %s, Side %d", fu_u("Main"), FB, gy_tile_locks("Side", NULL));
    LOG("Alt+Shift+L undone alone; Side's code lock untouched; ");
    return 1;
}

/* 17. an app load is a new start */
static int t_full_undo_load_clears(void) {
    if (!full_open(0)) return 0;
    m_grow(); m_shrink(); m_grow();
    CHECK(fu_count() == 3, "count %d", fu_count());
    fu_save(FA); gy_tiles_load(FA); fu_scene();
    CHECK(fu_count() == 0, "an app load kept %d steps", fu_count());
    LOG("3 steps, then the app's load: 0; ");
    return 1;
}

/* 18. the app's tiles and the pin */
static int t_full_app_place(void) {
    gy__ir m0;
    if (!full_open(0)) return 0;
    gy_tile_user_lock("Main", 1); fu_scene();
    m0 = l1_r("Main");
    fu_extra[0] = "Tool"; fu_extra[1] = "Notes"; fu_nextra = 2;
    gy_tile_open("Tool"); fu_scene();
    FCHK(!fu_same_leaf("Tool", "Main") && fu_tabs("Main") == 1 && fu_req(m0, l1_r("Main")), "Tool went into Main's leaf or moved it");
    gy_tile_rule("Notes", (gy_rule){ .tab_of = "Main" }); gy_tile_open("Notes"); fu_scene();
    FCHK(!fu_same_leaf("Notes", "Main") && fu_tabs("Main") == 1 && fu_req(m0, l1_r("Main")), "Notes (tab_of Main) joined pinned Main");
    gy_tile_user_lock("Main", 0); gy_tile_close("Notes"); fu_scene(); gy_tile_open("Notes"); fu_scene();
    FCHK(fu_same_leaf("Notes", "Main"), "unlocked: Notes did not stack with Main");
    if (!full_open(0)) return 0;
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_TABS });
    fu_extra[0] = "Notes"; fu_nextra = 1;
    gy_tile_rule("Notes", (gy_rule){ .tab_of = "Main" }); gy_tile_open("Notes"); fu_scene();
    FCHK(!fu_same_leaf("Notes", "Main"), "code TABS: Notes joined Main");
    /* a code-locked tile ignores the pin */
    if (!full_open(0)) return 0;
    fu_extra[0] = "Pin"; fu_nextra = 1;
    gy_tile_rule("Pin", (gy_rule){ .tab_of = "Main", .lock = GY_LOCK_MOVE });
    gy_tile_user_lock("Main", 1); fu_scene();
    m0 = l1_r("Main");
    gy_tile_open("Pin"); fu_scene();
    FCHK(fu_same_leaf("Pin", "Main") && fu_tabs("Main") == 2 && fu_u("Main") == GY_LOCK_USER && fu_req(m0, l1_r("Main")), "Pin: in Main's leaf %d, tabs %d, Main %d", fu_same_leaf("Pin", "Main"), fu_tabs("Main"), fu_u("Main"));
    fu_save(FA);
    gy_tiles_load(FA); fu_scene(); fu_save(FB);
    FCHK(fu_same_leaf("Pin", "Main") && fu_u("Main") == GY_LOCK_USER && !strcmp(FA, FB), "Pin through the loader: %s", FB);
    strcpy(FC, FA); *strstr(FC, ";u=") = 0;
    gy_tiles_load(FC); fu_scene(); fu_save(FB);
    FCHK(fu_same_leaf("Pin", "Main") && !strcmp(FB, FC), "Pin with the tail cut: %s", FB);
    gy_tiles_load(FA); fu_scene();
    CHECK(fu_count() == 0, "count %d after the load", fu_count());
    fu_focus("Log"); fu_tk(GY__TA_CLOSE);
    CHECK(fu_count() == 1, "Alt+Shift+X on Log: count %d", fu_count());
    fu_undo(); fu_save(FB);
    FCHK(fu_count() == 0 && fu_same_leaf("Pin", "Main") && !strcmp(FA, FB), "Pin through an undo: %s", FB);
    LOG("app tiles never enter the pinned stack; a code-locked tab_of tile joins it, by its rule, with or without the tail, through an undo too; ");
    return 1;
}

/* 19. the fuzz: l1's events plus locks, undos, keys mid-drag and tails */
static unsigned fu_rng = 777;
static unsigned fu_rand(void) { fu_rng = fu_rng * 1103515245u + 12345u; return fu_rng >> 16; }
static int t_full_fuzz(void) {
    static const int keys[] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_PLUS, GY_KEY_MINUS, 'F', 'W', 'T', 'Z', 'X', 'N' };   /* W2a.0: X and N reach close and next_tab (Alt+Shift) */
    static const char *const lines[] = { "H0.300([Side],[Main|Log])", "V0.500([Log],H0.700([Main],[Side]))", "[Side|Main|Log]", "H0.9([Main],[Log])", "garbage(",
        "gy2:v1:H0.300([Side],H0.500([Main],[Log]));u=1f,300.000,0.000,Main", "gy2:v1:H0.300,0.300([Side],[Main],[Log]);u=1f,0.000,0.000,Log",
        "gy2:v1:H0.300([Side],H0.500([Main],T0.500([Log],[Main2])))", "gy2:v1:H0.300([Side],H0.500([Main],[Log]));u=1f,1e30,nan,Main|ff,5,5,Side" };
    static const char *const names[] = { "Side", "Main", "Log" };
    struct { int on, leaf, ntabs, tabs[GY__TABS], w, h; float uw, uh; } pin[3];
    int i, j, bad = 0, sx0, locks = 0, undos = 0, resets = 0, refused = 0, moved = 0, resized = 0, zoomed = 0, mw0;
    if (!full_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    fu_rng = fz_begin("full_fuzz", 777);
    sx0 = l1_r("Side").x; mw0 = l1_r("Main").w;
    for (i = 0; i < QN(10000) && !bad; i++) {
        unsigned r;
        int kind = 0, intree0 = 0, intree1 = 0;
        float fz0, gw0;
        int ud0, lock0 = 0;
        FZ_AT(i);
        r = fu_rand() % 100; fz0 = FZ(); gw0 = gy__c.giveway; ud0 = gy__c.udrop;
        for (j = 0; j < 3; j++) {
            int t = fu_t(names[j]), l = t >= 0 ? gy__tile_leaf(t) : -1;
            pin[j].on = t >= 0 && l >= 0 && GY__ULK(&gy__c.tl[t]) != 0;
            if (pin[j].on) { pin[j].leaf = l; pin[j].ntabs = gy__c.tn[l].ntabs; memcpy(pin[j].tabs, gy__c.tn[l].tabs, sizeof pin[j].tabs); pin[j].w = gy__c.tn[l].r.w; pin[j].h = gy__c.tn[l].r.h; pin[j].uw = gy__c.tl[t].uw; pin[j].uh = gy__c.tl[t].uh; }
            if (l >= 0) intree0 |= 1 << j;
            if (t >= 0 && gy__c.tl[t].ulock) lock0 |= 1 << j;
        }
        if (r < 40) { gy_tile_focus(names[fu_rand() % 3]); fu_key((fu_rand() & 1 ? GY_MOD_SHIFT : 0) | GY_MOD_ALT, keys[fu_rand() % 12]); kind = 1; }
        else if (r < 58) { int x0 = (int)(fu_rand() % 900), y0 = (int)(fu_rand() % 500); fu_drag(x0, y0, (int)(fu_rand() % 900), (int)(fu_rand() % 500)); kind = 2; }
        else if (r < 64) { gy_tile_focus(names[fu_rand() % 3]); fu_tk(GY__TA_LOCK); kind = 3; }
        else if (r < 70) { int c0 = fu_count(); fu_undo(); if (fu_count() < c0) undos++; kind = 4; }
        else if (r < 74) {                     /* a key mid-drag */
            int x0 = (int)(fu_rand() % 900), y0 = (int)(fu_rand() % 500), m0 = 0;
            if (fu_rand() & 1 && l1_leaf("Main") >= 0) { gy__ir mr = l1_r("Main"); x0 = fu_rand() & 1 ? mr.x + mr.w + gy__c.rs.split / 2 : mr.x + 20; y0 = fu_rand() & 1 ? mr.y + mr.h / 2 : mr.y + gy__c.rs.title / 2; }   /* often a divider or a title */
            fu_press(x0, y0); fu_move(x0 + 40, y0 + 10);
            if (gy__udrag()) m0 = 1;
            {   int ka = fu_rand() & 1 ? GY__TA_GROW : GY__TA_LOCK;   /* W2a.0: the bindings (the lock key is Alt+Shift+L) */
                hold_tk(ka, 1); fu_scene(); hold_tk(ka, 0); fu_scene(); }
            if (m0 && fu_msg("Let go of the drag first")) refused++;
            fu_release(); kind = 2;
        }
        else if (r < 80) { gy_tiles_load(lines[fu_rand() % 9]); frames(fu_scene, 2); kind = 5; }
        else if (r < 84) { fu_reset(); if (lock0 && !gy__c.tl[fu_t("Main")].ulock && !gy__c.tl[fu_t("Log")].ulock && !gy__c.tl[fu_t("Side")].ulock) resets++; kind = 6; }
        else if (r < 92) { gy_offscreen(700 + (int)(fu_rand() % 600), 400 + (int)(fu_rand() % 300)); frames(fu_scene, 3); kind = 7; }
        else { gy_tile_open(names[1 + fu_rand() % 2]); frames(fu_scene, 2); kind = 8; }
        if (kind == 3) for (j = 0; j < 3; j++) { int t = fu_t(names[j]); if (t >= 0 && gy__c.tl[t].ulock && !(lock0 >> j & 1)) locks++; }
        for (j = 0; j < 3; j++) if (l1_leaf(names[j]) >= 0) intree1 |= 1 << j;
        {   gy__ir s = l1_r("Side");
            float k = gy__c.scale * (gy__c.giveway > 0 ? gy__c.giveway : 1);
            int alone = l1_leaf("Main") < 0 && l1_leaf("Log") < 0, e = gy__tn_check(), n;
            if (FZ() < 1 || gy__c.giveway < 1) zoomed++;
            if ((!alone && s.w != (int)(200 * k + 0.5f)) || s.x != (FZ() < 1 ? gy__tile_area().x : sx0) || fu_tabs("Side") != 1) { fu_save(FA); LOG("event %d (kind %d): Side at x %d, %d px (want %d), %d tabs, line %s; ", i, kind, s.x, s.w, (int)(200 * k + 0.5f), fu_tabs("Side"), FA); bad = 1; }
            if (fu_count() > 16 || (!gy__c.down[0] && gy__c.udiv_n != -1) || e) { LOG("event %d: count %d, udiv_n %d, check %d; ", i, fu_count(), gy__c.udiv_n, e); bad = 1; }
            for (n = 0; n < gy__c.ntl; n++) { int l = gy__tile_leaf(n); if (l >= 0 && GY__ULK(&gy__c.tl[n]) && gy__tn_under_hider(l)) { LOG("event %d: tile %d user-locked under a hider; ", i, n); bad = 1; } }
            if (l1_leaf("Main") >= 0 && l1_r("Main").w != mw0) resized = 1;
            if (l1_leaf("Main") >= 0 && l1_leaf("Log") >= 0 && l1_r("Main").x > l1_r("Log").x) moved = 1;
            /* a pin held across a plain user event keeps its stack and its DIP size */
            if (kind <= 2 && intree0 == intree1 && fz0 == 1 && gw0 == 1 && FZ() == 1 && gy__c.giveway == 1 && !ud0 && !gy__c.udrop)
                for (j = 0; j < 3; j++) {
                    int t = fu_t(names[j]), l = t >= 0 ? gy__tile_leaf(t) : -1, p, d, c, comp;
                    if (!pin[j].on || l < 0 || !GY__ULK(&gy__c.tl[t])) continue;
                    if (gy__c.tn[l].ntabs != pin[j].ntabs || memcmp(gy__c.tn[l].tabs, pin[j].tabs, sizeof(int) * (size_t)pin[j].ntabs)) { LOG("event %d: %s's stack changed; ", i, names[j]); bad = 1; }
                    if (!(GY__ULK(&gy__c.tl[t]) & GY_LOCK_SIZE)) continue;
                    for (d = GY_H; d <= GY_V; d++) {
                        if ((d == GY_H ? pin[j].uw : pin[j].uh) <= 0) continue;
                        for (p = gy__c.tn[l].parent; p >= 0 && gy__c.tn[p].arr != d; p = gy__c.tn[p].parent) {}
                        if (p < 0) continue;
                        for (comp = 0, c = gy__c.tn[p].first; c >= 0; c = gy__c.tn[c].next) if (gy__fix(c, d) > 0) comp = 1;
                        if (comp) continue;
                        if ((d == GY_H ? gy__c.tn[l].r.w : gy__c.tn[l].r.h) != (d == GY_H ? pin[j].w : pin[j].h)) { LOG("event %d (kind %d): pinned %s's size moved %d -> %d; ", i, kind, names[j], d == GY_H ? pin[j].w : pin[j].h, d == GY_H ? gy__c.tn[l].r.w : gy__c.tn[l].r.h); bad = 1; }
                    }
                }
        }
    }
    gy_offscreen(900, 500); fu_reset(); frames(fu_scene, 2);
    if (bad) return 0;
    CHECK(locks && undos && resets && refused && moved && resized, "over the run: %d locks, %d undos, %d resets that cleared a lock, %d keys refused mid-drag, moved %d, resized %d", locks, undos, resets, refused, moved, resized);
    LOG("%d events: Side on its scaled rule, the tree sound, pins kept; %d locks, %d undos, %d resets, %d keys refused mid-drag, %d events zoomed or giving way; ", QN(10000), locks, undos, resets, refused, zoomed);
    return 1;
}

/* 20. the dirty-tile frame with the user padlock equals a full redraw */
static int fu_dirty_same(const char *what) {
    int n = gy__c.w * gy__c.h, same, t = gy__c.tfocus >= 0 ? gy__c.tn[gy__c.tfocus].tabs[gy__c.tn[gy__c.tfocus].active] : -1;
    uint32_t *keep = (uint32_t *)malloc((size_t)n * 4);
    char msg[96], focus[64];
    unsigned lt = gy__c.lock_t, now = g_now;
    if (!keep) return 0;
    memcpy(keep, gy__c.px, (size_t)n * 4);
    fu_save(FA); strcpy(msg, gy__c.lock_msg);
    strcpy(focus, t >= 0 ? gy__c.tl[t].name : "");
    gy_shutdown();
    if (!open_at(900, 500)) { free(keep); return 0; }
    g_now = now; gy_input_time(now);
    gy_scale_set(1);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200 });
    gy_allow_user_lock(1);
    gy_input_mouse(-100, -100);
    gy_tiles_load(FA);
    if (focus[0]) gy_tile_focus(focus);
    strcpy(gy__c.lock_msg, msg); gy__c.lock_t = lt;
    fu_scene();
    same = gy__c.w * gy__c.h == n && !memcmp(keep, gy__c.px, (size_t)n * 4);
    free(keep);
    if (!same) LOG("%s: the dirty-tile frame differs from a full redraw; ", what);
    return same;
}
static int t_full_dirty_exact(void) {
    if (!full_open(0)) return 0;
    fu_lock("Main");
    CHECK(fu_dirty_same("after Alt+Shift+L"), "Alt+Shift+L");
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_undo();
    CHECK(fu_dirty_same("after Alt+Backspace"), "Alt+Backspace");
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_tk(GY__TA_CLOSE);
    CHECK(fu_msg("Locked: Main") && fu_dirty_same("after a refused key"), "a refused key");
    LOG("the pill, an undo and a refusal: dirty-tile frames equal full redraws; ");
    return 1;
}

/* 22. G2's rows: four children, divider 2's hashed id, a code size on another child */
static int t_full_nary(void) {
    int p, x, y, i, d0;
    gy__ir t0;
    if (!full_open(0)) return 0;
    fu_extra[0] = "Tool"; fu_nextra = 1;
    CHECK(full_line("gy2:v1:H0.250,0.250,0.250([Side],[Main],[Log],[Tool])") == 1, "the row of four did not load");
    frames(fu_scene, 2);
    p = gy__c.troot;
    FCHK(gy__c.tn[p].nkids == 4 && gy__c.tn[p].arr == GY_H, "not a row of four");
    fu_lock("Main"); fu_lock("Log");
    FCHK((fu_u("Main") & GY_LOCK_SIZE) && fu_uw("Main") > 0 && fu_uw("Log") == 0 && (fu_u("Log") & GY_LOCK_MOVE), "Main %d %.0f, Log %d %.0f", fu_u("Main"), (double)fu_uw("Main"), fu_u("Log"), (double)fu_uw("Log"));
    CHECK(gy__may_div(p, 0) == 0 && fu_msg("Locked: Main") && gy__may_div(p, 1) == 0 && fu_msg("Locked: Main"), "dividers 0 and 1 beside Main");
    fu_save(FA);
    {   int mw = l1_r("Main").w;
        t0 = l1_r("Tool"); x = t0.x - gy__c.rs.split / 2; y = t0.y + t0.h / 2;
        fu_press(x, y); fu_move(x + 30, y); fu_move(x + 60, y); fu_scene();
        CHECK(gy__c.udiv_n == p && gy__c.udiv == gy__id3(GY__K_DIV, p, 2), "divider 2's drag: udiv_n %d, udiv %x", gy__c.udiv_n, gy__c.udiv);
        fu_release();
        d0 = l1_r("Tool").x - t0.x;
        FCHK(d0 >= 59 && d0 <= 61 && l1_r("Main").w == mw && gy__c.udiv_n == -1 && gy__c.ubefore_ok == 0, "divider 2 moved %d px, Main %d (was %d)", d0, l1_r("Main").w, mw); }
    fu_undo(); fu_save(FB);
    CHECK(!strcmp(FA, FB), "the undo of divider 2: %s, want %s", FB, FA);
    {   int c0 = fu_count();
        t0 = l1_r("Tool"); x = t0.x - gy__c.rs.split / 2; y = t0.y + t0.h / 2;
        fu_press(x, y); fu_move(x + 30, y); fu_lost();
        CHECK(fu_count() == c0 + 1 && gy__c.active == 0 && gy__c.udiv_n == -1, "a lost drag on divider 2: count %d (was %d), active %x", fu_count(), c0, gy__c.active); }
    {   float uw = fu_uw("Main");
        gy_tile_rule("Tool", (gy_rule){ .lock = GY_LOCK_SIZE, .w = 150 }); frames(fu_scene, 2);
        fu_save(FB);
        FCHK(l1_r("Tool").w == 150 && l1_r("Main").w != (int)(uw + 0.5f) && fu_uw("Main") == uw && strstr(FB, "Main"), "a code size on Tool: Tool %d, Main %d (uw %.0f)", l1_r("Tool").w, l1_r("Main").w, (double)uw);
        gy_tile_rule("Tool", (gy_rule){ 0 }); frames(fu_scene, 2);
        FCHK(l1_r("Main").w == (int)(uw * gy__c.scale + 0.5f), "Tool's lock gone: Main %d, uw %.0f", l1_r("Main").w, (double)uw);
        for (i = 0; i < 5; i++) {
            int w = 900 + i * 175, sum;
            gy_offscreen(w, 500); frames(fu_scene, 3);
            sum = l1_r("Side").w + l1_r("Main").w + l1_r("Log").w + l1_r("Tool").w + 3 * gy__c.rs.split;
            if (l1_r("Main").w != (int)(uw * gy__c.scale + 0.5f) || sum != gy__c.tn[gy__c.troot].r.w) { LOG("at %d px: Main %d, sum %d of %d; ", w, l1_r("Main").w, sum, gy__c.tn[gy__c.troot].r.w); return 0; }
        }
        gy_offscreen(900, 500); frames(fu_scene, 3);
        fu_save(FA);
        fu_focus("Tool"); fu_tk(GY__TA_CLOSE);
        FCHK(gy__c.tn[gy__c.troot].nkids == 3 && l1_r("Main").w == (int)(uw * gy__c.scale + 0.5f), "Alt+Shift+X on Tool: %d children, Main %d", gy__c.tn[gy__c.troot].nkids, l1_r("Main").w);
        fu_undo(); fu_save(FB);
        CHECK(!strcmp(FA, FB), "the undo of Tool's close: %s, want %s", FB, FA); }
    LOG("a row of four: one size held, dividers beside it refused, divider 2 a step by its hashed id, code size first; ");
    return 1;
}
static int t_full_nary_pinned(void) {          /* the picture: the row of four with Main pinned */
    if (!full_open(0)) return 0;
    fu_extra[0] = "Tool"; fu_nextra = 1;
    CHECK(full_line("gy2:v1:H0.250,0.250,0.250([Side],[Main],[Log],[Tool])") == 1, "the row of four did not load");
    fu_lock("Main");
    tick(2100); frames(fu_scene, 2);
    return 1;
}

/* 23. tabbed and stacked containers never hold a pinned tile */
static int t_full_hiders(void) {
    static const char *const hl[2] = { "gy2:v1:H0.300([Side],T0.500([Main],[Log]))", "gy2:v1:H0.300([Side],S0.500([Main],[Log]))" };
    int k;
    for (k = 0; k < 2; k++) {
        if (!full_open(0)) return 0;
        CHECK(full_line(hl[k]) == 1, "%s did not load", hl[k]);
        fu_save(FA); fu_lock("Main"); fu_save(FB);
        FCHK(fu_msg("Can't pin a tile inside tabs: Main") && fu_u("Main") == 0 && !strcmp(FA, FB) && fu_count() == 0, "%c: Alt+Shift+L on Main: %s, Main %d, count %d", k ? 'S' : 'T', gy__c.lock_msg, fu_u("Main"), fu_count());
        CHECK(gy_tile_user_lock("Main", 1) == 0, "the API pinned Main inside tabs");
        snprintf(FC, GY_TILES_LINE, "%s;u=1f,0.000,0.000,Main", hl[k]);
        CHECK(full_line(FC) == 1 && fu_u("Main") == 0, "a tail for Main inside tabs: Main %d", fu_u("Main"));
    }
    if (!full_open(0)) return 0;
    fu_lock("Main"); fu_save(FA);
    CHECK(gy_tile_arrange("Main", GY_ARR_TABBED) == 0, "a pinned tile went into tabs");
    fu_save(FB);
    CHECK(!strcmp(FA, FB), "the refused arrange changed the line");
    if (!full_open(0)) return 0;
    m_stack();
    CHECK(fu_tabs("Main") == 2, "no shared stack");
    fu_focus("Main"); fu_tk(GY__TA_LOCK);
    FCHK(fu_u("Main") == GY_LOCK_USER, "the active tab of a shared stack: %d (%s)", fu_u("Main"), gy__c.lock_msg);
    {   gy__ir m = l1_r("Main"); int x, y;
        fu_save(FA);
        fu_title_xy("Side", &x, &y); fu_drag(x, y, m.x + m.w / 2, m.y + m.h / 2);
        fu_save(FB);
        CHECK(!strcmp(FA, FB) && fu_msg("Locked: Main"), "Side dropped on the pinned stack: %s (%s)", FB, gy__c.lock_msg); }
    CHECK(full_line(FA) == 1 && fu_u("Main") == GY_LOCK_USER, "the shared stack did not load back");
    fu_save(FB);
    CHECK(!strcmp(FA, FB), "the shared stack: %s -> %s", FA, FB);
    if (!full_open(0)) return 0;
    CHECK(gy_tile_arrange("Main", GY_ARR_TABBED) == 1, "the app could not tab Main");
    fu_scene(); fu_save(FA);
    a_grow();
    CHECK(fu_count() == 1, "the grow: count %d", fu_count());
    fu_undo(); fu_save(FB);
    CHECK(!strcmp(FA, FB), "the undo over a hider: %s, want %s", FB, FA);
    LOG("Alt+Shift+L, the API and the tail refuse a tile inside tabs; the arrange refuses a pinned tile; one tab of a shared stack holds the stack; ");
    return 1;
}

/* 24. the title menu's rows */
static int t_full_menu_rows(void) {
    int c0, l0;
    if (!full_open(0)) return 0;
    m_rclick("Main");
    CHECK(fu_menu_open("Main"), "the menu did not open (popup %x kind %d, umenu %d)", gy__c.popup_id, gy__c.popup_kind, gy__c.umenu);
    CHECK(fu_row_live("Lock") && fu_row_live("Close") && fu_row_grey("Undo layout") && !fu_row("Unlock", NULL, NULL), "a: the rows");
    CHECK(fu_hint("Undo layout", "Nothing to undo"), "a: no hint on Undo layout");
    /* b. the code lock leaves nothing free */
    if (!full_open(0)) return 0;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_USER }); fu_scene();
    m_rclick("Side");
    CHECK(fu_menu_open("Side") && fu_row_grey("Lock") && fu_row_grey("Close") && !fu_row("Unlock", NULL, NULL), "b: the rows");
    CHECK(fu_hint("Lock", "Locked by the app") && fu_hint("Close", "Locked by the app"), "b: the hints");
    fu_save(FA); c0 = fu_count();
    m_pick("Lock");
    fu_save(FB);
    CHECK(fu_menu_open("Side") && gy__c.umact == 0 && !strcmp(FA, FB) && fu_count() == c0 && gy_tile_locks("Side", NULL) == GY_LOCK_USER && fu_u("Side") == 0, "b: a click on a greyed row did something");
    /* c. some bits free */
    if (!full_open(GY_LOCK_MOVE)) return 0;
    m_rclick("Side");
    CHECK(fu_row_live("Lock"), "c: Lock is not live on a MOVE-only tile");
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_CLOSE }); fu_scene();
    m_rclick("Log");
    CHECK(fu_menu_open("Log") && fu_row_grey("Close") && fu_hint("Close", "Locked by the app"), "c: Log's Close");
    /* d. the user's own lock */
    if (!full_open(0)) return 0;
    fu_lock("Main"); m_rclick("Main");
    CHECK(fu_row_live("Unlock") && fu_row_grey("Close") && fu_row_live("Undo layout") && !fu_row("Lock", NULL, NULL) && fu_hint("Close", "Locked by you"), "d: the rows");
    /* e. never an offer to unlock a code lock */
    if (!full_open(0)) return 0;
    fu_lock("Main");
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_USER }); fu_scene();
    l0 = fu_stored("Main"); c0 = fu_count();
    m_rclick("Main");
    CHECK(fu_row_grey("Unlock") && !fu_row("Lock", NULL, NULL) && fu_hint("Unlock", "Locked by the app"), "e: Unlock under a code lock");
    m_pick("Unlock");
    CHECK(fu_menu_open("Main") && gy__c.umact == 0 && fu_stored("Main") == l0 && fu_count() == c0, "e: the greyed Unlock ran");
    key(fu_scene, 0, GY_KEY_ESC);              /* W2 (2.5): while the title menu holds the keys no tile key runs: close it first */
    CHECK(!gy__c.popup_id, "e: Esc did not close the title menu");
    fu_save(FA);
    fu_tk(GY__TA_LOCK);
    fu_save(FB);
    CHECK(fu_stored("Main") == 0 && gy_tile_locks("Main", NULL) == GY_LOCK_USER && fu_count() == c0 && !strcmp(FA, FB), "e: Alt+Shift+L on hidden bits: stored %d, count %d", fu_stored("Main"), fu_count());
    m_rclick("Main");                          /* W2: open again (it was closed for the key) */
    CHECK(fu_row_grey("Lock") && fu_hint("Lock", "Locked by the app"), "e: the Lock row after");
    if (!full_open(0)) return 0;
    fu_lock("Main");
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_MOVE }); fu_scene();
    m_rclick("Main");
    CHECK(fu_row_live("Unlock"), "e: Unlock with some bits showing");
    m_pick("Unlock");
    CHECK(fu_u("Main") == 0 && fu_stored("Main") == 0 && gy_tile_locks("Main", NULL) == GY_LOCK_MOVE, "e: the Unlock pick");
    if (!full_open(0)) return 0;
    fu_lock("Main"); m_rclick("Main");
    l0 = fu_stored("Main");
    m_pick_n("Unlock", 0);
    gy_tile_rule("Main", (gy_rule){ .lock = GY_LOCK_USER });
    frames(fu_scene, 2);
    CHECK(fu_msg("Locked: Main") && fu_stored("Main") == l0, "e: a stale Unlock: %s, stored %d", gy__c.lock_msg, fu_stored("Main"));
    /* f. the layout lock; g. allow off; h. under a hider */
    if (!full_open(0)) return 0;
    gy_layout_lock(1); m_rclick("Main");
    CHECK(fu_row_grey("Lock") && fu_row_grey("Close") && fu_row_grey("Undo layout") && fu_hint("Undo layout", "Locked by the app") && fu_hint("Lock", "Locked by the app"), "f: the layout lock");
    gy_layout_lock(0);
    if (!full_open(0)) return 0;
    gy_allow_user_lock(0); m_rclick("Main");
    CHECK(!fu_row("Lock", NULL, NULL) && !fu_row("Unlock", NULL, NULL) && fu_row_live("Close") && fu_row("Undo layout", NULL, NULL), "g: allow off");
    if (!full_open(0)) return 0;
    CHECK(full_line("gy2:v1:H0.300([Side],T0.500([Main],[Log]))") == 1, "h: the line");
    m_rclick("Main");
    CHECK(fu_row_grey("Lock") && fu_hint("Lock", "Can't pin a tile inside tabs"), "h: under a hider");
    /* i. opening and closing */
    if (!full_open(0)) return 0;
    {   gy__ir l = l1_r("Log"); int x, y;
        fu_title_xy("Main", &x, &y); fu_press(x, y); fu_move(l.x + l.w / 2, l.y + l.h / 2);
        fu_title_xy("Log", &x, &y);
        gy_input_button(1, 1); fu_scene(); gy_input_button(1, 0); fu_scene();
        CHECK(gy__c.umenu == 0 && gy__c.popup_id == 0, "a right-click mid-drag opened the menu");
        fu_release(); }
    m_rclick("Main"); CHECK(fu_menu_open("Main"), "i: open");
    fu_key(0, GY_KEY_ESC); fu_scene();
    CHECK(gy__c.umenu == 0 && gy__c.popup_id == 0, "i: Esc did not close it");
    m_rclick("Main");
    {   gy__ir s = l1_r("Side"); click_at(fu_scene, s.x + s.w / 2, s.y + s.h - 20); fu_scene(); }
    CHECK(gy__c.umenu == 0 && gy__c.popup_id == 0, "i: a click outside did not close it");
    m_rclick("Main"); m_rclick("Log");
    CHECK(fu_menu_open("Log"), "i: a right-click on Log with Main's menu open");
    gy_tile_close("Log"); fu_scene(); fu_scene();
    CHECK(gy__c.umenu == 0 && gy__c.popup_id == 0, "i: the app closed the tile: umenu %d, popup %x", gy__c.umenu, gy__c.popup_id);
    {   gy__ir keep = { 1, 2, 3, 4 };
        m_rclick("Main");
        gy_begin();
        if (gy_tile("Side")) {}
        gy__c.last = keep; gy__c.last_id = 0xABCDu;
        gy__umenu();
        CHECK(!memcmp(&gy__c.last, &keep, sizeof keep) && gy__c.last_id == 0xABCDu, "i: gy__umenu changed last or last_id");
        gy_end(); }
    LOG("the rows and their hints in every state; a code lock is never offered; Esc, a click outside, another title and the app's close; ");
    return 1;
}
static int t_full_menu(void) {                 /* the picture: case b with the hint */
    if (!full_open(0)) return 0;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_USER }); fu_scene();
    m_rclick("Side");
    CHECK(fu_hint("Lock", "Locked by the app"), "no hint");
    return 1;
}

/* 25. a pick does what its key does */
static int fu_pair(const char *what, void (*setup)(void), void (*by_key)(void), const char *tile, const char *row, const char *focus) {
    uint64_t m;
    int c;
    if (!full_open(0)) return 0;
    if (setup) setup();
    by_key();
    fu_save(FC); m = gy__uclosed_now(); c = fu_count();
    if (!full_open(0)) return 0;
    if (setup) setup();
    fu_focus(focus);
    m_rclick(tile);
    CHECK(m_pick(row), "%s: no row %s", what, row);
    fu_save(FD);
    FCHK(!strcmp(FC, FD) && m == gy__uclosed_now() && c == fu_count() && gy__c.popup_id == 0 && gy__c.umact == 0, "%s: key %s / menu %s, counts %d / %d", what, FC, FD, c, fu_count());
    return 1;
}
static void fk_lock_main(void) { fu_lock("Main"); }
static void fk_unlock_main(void) { fu_focus("Main"); fu_tk(GY__TA_LOCK); }
static void fs_lock_main(void) { fu_lock("Main"); }
static void fk_close_log(void) { fu_focus("Log"); fu_tk(GY__TA_CLOSE); }
static void fs_grow(void) { m_grow(); }
static void fk_undo(void) { fu_undo(); }
static int t_full_menu_actions(void) {
    int f0, x, y;
    if (!fu_pair("Lock", NULL, fk_lock_main, "Main", "Lock", "Side")) return 0;
    if (!fu_pair("Unlock", fs_lock_main, fk_unlock_main, "Main", "Unlock", "Side")) return 0;
    if (!fu_pair("Close", NULL, fk_close_log, "Log", "Close", "Main")) return 0;
    fu_undo(); CHECK(l1_leaf("Log") >= 0, "the undo of the menu's close");
    if (!fu_pair("Undo layout", fs_grow, fk_undo, "Main", "Undo layout", "Side")) return 0;
    /* the menu acts on its own tile, and a pick never moves the focus */
    if (!full_open(0)) return 0;
    fu_focus("Main"); f0 = gy__c.tfocus;
    m_rclick("Log"); m_pick("Lock");
    CHECK(fu_u("Log") == GY_LOCK_USER && fu_u("Main") == 0 && gy__c.tfocus == f0, "Lock on Log with Main focused: Log %d, Main %d, focus %d (was %d)", fu_u("Log"), fu_u("Main"), gy__c.tfocus, f0);
    if (!full_open(0)) return 0;
    fu_focus("Log"); f0 = gy__c.tfocus;
    m_rclick("Main");
    {   gy__ir b = gy__c.block_prev[0], mr = l1_r("Main");
        CHECK(gy__inside(mr, b.x + 4, b.y + b.h - 4), "the menu's box is not over Main's body"); }
    m_pick("Lock");
    CHECK(fu_u("Main") == GY_LOCK_USER && gy__c.tfocus == f0, "the box over Main's body: focus %d (was %d)", gy__c.tfocus, f0);
    {   gy__ir l = l1_r("Log"); click_at(fu_scene, l.x + l.w / 2, l.y + l.h - 20); fu_scene(); }
    CHECK(gy__c.tfocus == l1_leaf("Log"), "a press on Log's body did not focus it");
    if (!full_open(0)) return 0;              /* an app combo's open list over Log's body */
    fu_combo_on = 1; fu_scene();
    {   const gy_test_text *tx; int n = gy_test_texts(&tx), i, cx = -1, cy = -1;
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "one")) { cx = (int)tx[i].r.x + 4; cy = (int)tx[i].r.y + (int)tx[i].r.h / 2; }
        CHECK(cx >= 0, "no combo");
        click_at(fu_scene, cx, cy); fu_scene();
        fu_focus("Main"); f0 = gy__c.tfocus;
        CHECK(gy__c.popup_kind == 1 && gy__c.popup_id, "the combo did not open");
        n = gy_test_texts(&tx);
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "three")) { cx = (int)tx[i].r.x + 4; cy = (int)tx[i].r.y + (int)tx[i].r.h / 2; }
        tick(450); click_at(fu_scene, cx, cy); fu_scene();
        CHECK(fu_combo_sel == 2 && gy__c.tfocus == f0, "a press on the combo list: pick %d, focus %d (was %d)", fu_combo_sel, gy__c.tfocus, f0); }
    fu_combo_on = 0;
    /* close the inactive tab of a stack */
    if (!full_open(0)) return 0;
    m_stack();
    {   int l = l1_leaf("Main"), act = gy__c.tl[gy__c.tn[l].tabs[gy__c.tn[l].active]].id == gy__c.tl[fu_t("Main")].id;
        const char *other = act ? "Log" : "Main", *shown = act ? "Main" : "Log";
        m_rclick(other); m_pick("Close");
        CHECK(l1_leaf(other) < 0 && l1_leaf(shown) >= 0 && fu_tabs(shown) == 1, "closing the inactive %s: %s's leaf %d", other, shown, l1_leaf(shown)); }
    /* the last tile */
    if (!full_open(0)) return 0;
    m_rclick("Side"); m_pick("Close"); m_rclick("Main"); m_pick("Close"); m_rclick("Log"); m_pick("Close");
    CHECK(gy__c.troot == -1 && fu_count() == 3, "three closes by the menu: root %d, count %d", gy__c.troot, fu_count());
    /* a stale pick */
    if (!full_open(0)) return 0;
    fu_save(FA);
    m_rclick("Log"); m_pick_n("Close", 0);
    gy_tile_rule("Log", (gy_rule){ .lock = GY_LOCK_CLOSE });
    frames(fu_scene, 2); fu_save(FB);
    CHECK(fu_msg("Locked: Log") && !strcmp(FA, FB), "a stale Close: %s", gy__c.lock_msg);
    if (!full_open(0)) return 0;
    fu_save(FA);
    m_rclick("Log"); m_pick_n("Close", 0);
    gy_tiles_load(FA);
    CHECK(gy__c.umact == 0, "a load kept the pick");
    frames(fu_scene, 2); fu_save(FB);
    CHECK(!strcmp(FA, FB) && l1_leaf("Log") >= 0, "a pick across a load ran");
    /* a drag in the next frame */
    if (!full_open(0)) return 0;
    m_rclick("Side"); m_pick_n("Lock", 0);
    fu_div_xy("Main", &x, &y);
    gy_input_mouse(x, y); gy_input_button(0, 1); fu_scene();
    CHECK(fu_u("Side") == GY_LOCK_USER && gy__c.udiv_n >= 0, "the pick before the drag: Side %d, udiv_n %d", fu_u("Side"), gy__c.udiv_n);
    fu_move(x + 30, y); fu_move(x + 60, y); fu_release();
    CHECK(fu_count() == 2, "the lock and the drag: count %d", fu_count());
    LOG("Lock, Unlock, Close and Undo layout do what their keys do; the tile is the menu's, the focus stays; stale picks re-check; ");
    return 1;
}

/* 21. a real window: Alt+Shift+L and Alt+Backspace as a keyboard sends them; then 5 s of rest */
static int wf_menuloop, wf_keymenu;
static LRESULT CALLBACK wf_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ENTERMENULOOP) wf_menuloop++;
    if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_KEYMENU) wf_keymenu++;
    if (gy_event(h, m, (uintptr_t)w, (intptr_t)l)) return 0;
    return DefWindowProcW(h, m, w, l);
}
static void wf_frames(void) { int n = 0; wm_pump(); while (gy_wants_frame() && n++ < 50) { gy_begin(); if (gy_tile("Side")) gy_text("side panel"); if (gy_tile("Main")) gy_text("main"); if (gy_tile("Log")) gy_text("log"); gy_end(); wm_pump(); } }
static void wf_alt_key(HWND h, WPARAM k) {
    PostMessageW(h, WM_SYSKEYDOWN, VK_MENU, 1 | 1u << 29);
    PostMessageW(h, WM_SYSKEYDOWN, k, 1 | 1u << 29);
    PostMessageW(h, WM_SYSKEYUP, k, 1 | 1u << 29 | 1u << 30 | 1u << 31);
    PostMessageW(h, WM_SYSKEYUP, VK_MENU, 1 | 1u << 29 | 1u << 30 | 1u << 31);
}
static void wf_tk(HWND h, int a) {           /* W2a.0: tile action a's binding (Alt, or Alt+Shift, and a key) as a keyboard sends it */
    int c = gy__c.tkeys[a];
    if (!(c >> 16 & GY_MOD_SHIFT)) { wf_alt_key(h, (WPARAM)(c & 0xFFFF)); return; }
    PostMessageW(h, WM_SYSKEYDOWN, VK_MENU, 1 | 1u << 29);
    PostMessageW(h, WM_SYSKEYDOWN, VK_SHIFT, 1 | 1u << 29);
    PostMessageW(h, WM_SYSKEYDOWN, (WPARAM)(c & 0xFFFF), 1 | 1u << 29);
    PostMessageW(h, WM_SYSKEYUP, (WPARAM)(c & 0xFFFF), 1 | 1u << 29 | 1u << 30 | 1u << 31);
    PostMessageW(h, WM_SYSKEYUP, VK_SHIFT, 1 | 1u << 29 | 1u << 30 | 1u << 31);
    PostMessageW(h, WM_SYSKEYUP, VK_MENU, 1 | 1u << 29 | 1u << 30 | 1u << 31);
}
static int t_w_full_idle(void) {
    WNDCLASSW wc;
    HWND h;
    int u = -1, i;
    gy_stats a, b;
    ULONGLONG t0;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = wf_proc; wc.hInstance = GetModuleHandleW(NULL); wc.lpszClassName = L"gytest_full_idle";
    RegisterClassW(&wc);
    h = CreateWindowExW(0, L"gytest_full_idle", L"gytest w_full_idle", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 900, 500, NULL, NULL, GetModuleHandleW(NULL), NULL);
    CHECK(h != NULL, "no app window");
    g_win_to_destroy = h;
    gy_scale_set(1);
    if (!gy_attach(h)) { LOG("gy_attach: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200 });
    gy_wake(); wf_frames(); gy__ask(2); wf_frames();
    gy_allow_user_lock(1);
    gy_tile_focus("Main");
    gy__ask(1); wf_frames();
    wf_menuloop = wf_keymenu = 0;
    wf_tk(gy__c.hwnd, GY__TA_LOCK);
    for (i = 0; i < 4; i++) { wf_frames(); Sleep(10); }
    gy_tile_locks("Main", &u);
    CHECK(u == GY_LOCK_USER && gy_layout_undo_count() == 1, "after Alt+Shift+L: Main %d, count %d", u, gy_layout_undo_count());
    wf_alt_key(gy__c.hwnd, VK_BACK);
    for (i = 0; i < 4; i++) { wf_frames(); Sleep(10); }
    gy_tile_locks("Main", &u);
    CHECK(u == 0 && gy_layout_undo_count() == 0, "after Alt+Backspace: Main %d, count %d", u, gy_layout_undo_count());
    CHECK(wf_menuloop == 0 && wf_keymenu == 0, "the system menu loop started (%d, %d)", wf_menuloop, wf_keymenu);
    t0 = GetTickCount64();                     /* the 2 s message runs out */
    while (GetTickCount64() - t0 < 2500) { wf_frames(); MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT); }
    wf_frames();
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {     /* 5 s of rest */
        wm_pump();
        if (gy_wants_frame()) wf_frames();
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(a.frames == b.frames && a.frames_drawn == b.frames_drawn && a.presents == b.presents, "5 s of rest: %d frames, %d drawn, %d presents", b.frames - a.frames, b.frames_drawn - a.frames_drawn, b.presents - a.presents);
    LOG("posted Alt+Shift+L and Alt+Backspace: locked, then undone; no menu loop; 5 s of rest: 0 frames, 0 presents; ");
    return 1;
}

/* the speed audits' full scenes (full.md 4) */
static int sd_set_full_pill(void) { if (!full_open(GY_LOCK_MOVE)) return 0; fu_lock("Main"); tick(2100); frames(fu_scene, 2); return 1; }
static int sd_set_full_msg(void) { if (!full_open(GY_LOCK_MOVE)) return 0; fu_lock("Main"); fu_tk(GY__TA_CLOSE); return 1; }
static int sd_set_full_div(void) { int x, y; if (!full_open(0)) return 0; fu_div_xy("Main", &x, &y); fu_press(x, y); fu_move(x + 20, y); return 1; }
static int sd_set_full_stack(void) { if (!full_open(0)) return 0; m_stack(); fu_focus("Main"); fu_tk(GY__TA_LOCK); tick(2100); frames(fu_scene, 2); return 1; }
static int sd_set_full_menu(void) {
    gy__ir r;
    if (!full_open(0)) return 0;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_USER }); fu_scene();
    m_rclick("Side");
    if (!fu_row("Lock", &r, NULL)) return 0;
    gy_input_mouse(r.x + 2, r.y + r.h / 2); fu_scene(); tick(600); fu_scene();
    return 1;
}
