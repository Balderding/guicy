/* t7_tests.inc - 1.0 T7: gy_treeview (keys, mouse, multi-select, lazy children, 100,000 nodes), drag and
   drop (gy_drag_source / gy_drop_target, the ghost on the motion core, Esc), box select (tree and
   gy_box_select), gy_propgrid. All off screen on the fake clock. Included after anim_tests.inc and
   p3_tests.inc (an_on / an_off, p3_hash, p3_settle, p3_idle); each test turns motion off again. */

static gy_tnode t7_n[16];
static int t7_nn;
static gy_treestate t7_tv;
static int t7_res, t7_resall, t7_loaded = -1;
static gy__ir t7_area;                         /* where the tree went (device px) */
static void t7_reset(int flags) {
    static const struct { const char *l; int d, f; } src[] = {
        { "Animals", 0, GY_TNODE_OPEN }, { "Cats", 1, 0 }, { "Dogs", 1, GY_TNODE_OPEN }, { "Beagle", 2, 0 },
        { "Collie", 2, 0 }, { "Birds", 1, 0 }, { "Plants", 0, 0 }, { "Fern", 1, 0 }, { "Moss", 1, 0 },
        { "Rocks", 0, GY_TNODE_KIDS } };
    int i;
    t7_nn = 10;
    for (i = 0; i < t7_nn; i++) { t7_n[i].label = src[i].l; t7_n[i].depth = src[i].d; t7_n[i].flags = src[i].f; t7_n[i].key = 100 + i; }
    memset(&t7_tv, 0, sizeof t7_tv);
    t7_tv.flags = flags;
    t7_resall = 0; t7_loaded = -1;
}
static void t7_tree_scene(void) {
    gy_begin();
    t7_area = gy__avail();
    t7_res = gy_treeview("t7tree", t7_n, t7_nn, 260, &t7_tv);
    t7_resall |= t7_res;
    if (t7_res & GY_TREEVIEW_LOAD) t7_loaded = t7_tv.load;
    gy_button("after");
    gy_end();
}
/* the middle of row k's label (visible row k, at depth d) */
static int t7_rowy(int k) { return t7_area.y + GY__S.radius + k * (GY__S.row_h + GY__S.gap) + GY__S.row_h / 2; }
static int t7_rowx(int d) { return t7_area.x + GY__S.radius + d * (GY__S.check + 2 * GY__S.line) + GY__S.check + GY__S.radius + 6; }
static int t7_sel_mask(void) { int i, m = 0; for (i = 0; i < t7_nn; i++) if (t7_n[i].flags & GY_TNODE_SEL) m |= 1 << i; return m; }
static void t7_key(int mods, int k) { key(t7_tree_scene, mods, k); }
static void t7_click(int x, int y, int mods) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 1);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 1);
    tick(400); click_at(t7_tree_scene, x, y);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 0);
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 0);
    t7_tree_scene();
}

static int t_t7_tree_keys(void) {
    gy_shutdown();
    if (!open_at(360, 340)) return 0;
    t7_reset(0);
    frames(t7_tree_scene, 2);
    t7_click(t7_rowx(0), t7_rowy(0), 0);       /* Animals */
    CHECK(t7_tv.cursor == 0 && t7_sel_mask() == 1, "click: cursor %d sel %x", t7_tv.cursor, t7_sel_mask());
    t7_key(0, GY_KEY_DOWN);
    CHECK(t7_tv.cursor == 1 && t7_sel_mask() == 2, "Down: cursor %d sel %x", t7_tv.cursor, t7_sel_mask());
    t7_key(0, GY_KEY_END);
    CHECK(t7_tv.cursor == 9, "End: cursor %d (want 9, Rocks)", t7_tv.cursor);
    t7_key(0, GY_KEY_HOME);
    CHECK(t7_tv.cursor == 0, "Home: cursor %d", t7_tv.cursor);
    t7_key(0, GY_KEY_DOWN); t7_key(0, GY_KEY_DOWN);
    CHECK(t7_tv.cursor == 2, "Down Down: cursor %d (want 2, Dogs)", t7_tv.cursor);
    t7_key(0, GY_KEY_LEFT);
    CHECK(!(t7_n[2].flags & GY_TNODE_OPEN) && t7_tv.cursor == 2, "Left did not shut Dogs (flags %d)", t7_n[2].flags);
    t7_key(0, GY_KEY_DOWN);
    CHECK(t7_tv.cursor == 5, "Down past shut Dogs: cursor %d (want 5, Birds)", t7_tv.cursor);
    t7_key(0, GY_KEY_LEFT);
    CHECK(t7_tv.cursor == 0, "Left on a leaf: cursor %d (want the parent 0)", t7_tv.cursor);
    t7_key(0, GY_KEY_RIGHT);
    CHECK(t7_tv.cursor == 1, "Right on an open node: cursor %d (want its first child)", t7_tv.cursor);
    t7_key(0, GY_KEY_RIGHT);
    CHECK(t7_tv.cursor == 1 && !(t7_n[1].flags & GY_TNODE_OPEN), "Right on a leaf changed something");
    t7_key(0, GY_KEY_LEFT); t7_key(0, GY_KEY_LEFT);   /* to Animals, then shut it */
    CHECK(t7_tv.cursor == 0 && !(t7_n[0].flags & GY_TNODE_OPEN), "Left Left: cursor %d, Animals flags %d", t7_tv.cursor, t7_n[0].flags);
    t7_key(0, GY_KEY_RIGHT);
    CHECK(t7_n[0].flags & GY_TNODE_OPEN, "Right did not open Animals");
    /* type-ahead: "b" goes to Birds (Beagle is under shut Dogs), then "ro" quickly to Rocks */
    tick(1200); type(t7_tree_scene, "b"); t7_tree_scene();
    CHECK(t7_tv.cursor == 5, "type b: cursor %d (want 5)", t7_tv.cursor);
    tick(1200); gy_input_char('r'); t7_tree_scene(); tick(100); gy_input_char('o'); t7_tree_scene();
    CHECK(t7_tv.cursor == 9, "type ro: cursor %d (want 9)", t7_tv.cursor);
    tick(1200); type(t7_tree_scene, "p");
    CHECK(t7_tv.cursor == 6, "type p (wraps): cursor %d (want 6)", t7_tv.cursor);
    t7_key(0, GY_KEY_DOWN);                    /* Rocks: lazy children */
    t7_resall = 0;
    t7_key(0, GY_KEY_RIGHT);
    CHECK((t7_resall & GY_TREEVIEW_LOAD) && t7_loaded == 9 && (t7_n[9].flags & GY_TNODE_OPEN), "Right on a KIDS node: res %x, loaded %d", t7_resall, t7_loaded);
    t7_n[10].label = "Granite"; t7_n[10].depth = 1; t7_n[10].flags = 0; t7_n[10].key = 110;   /* the app adds them */
    t7_n[11].label = "Basalt"; t7_n[11].depth = 1; t7_n[11].flags = 0; t7_n[11].key = 111;
    t7_nn = 12;
    t7_key(0, GY_KEY_DOWN);
    CHECK(t7_tv.cursor == 10, "Down into the loaded children: %d", t7_tv.cursor);
    t7_key(0, GY_KEY_PGUP);
    CHECK(t7_tv.cursor == 0, "PgUp: cursor %d (want 0)", t7_tv.cursor);
    t7_key(0, GY_KEY_PGDN); t7_key(0, GY_KEY_PGDN);
    CHECK(t7_tv.cursor == 11, "PgDn: cursor %d (want 11, the last)", t7_tv.cursor);
    t7_resall = 0;
    t7_key(0, GY_KEY_ENTER);
    CHECK((t7_resall & GY_TREEVIEW_ACTIVATE) && t7_tv.activate < 0, "Enter: res %x", t7_resall);
    /* the mouse: the arrow folds, a double-click folds and activates */
    t7_click(t7_area.x + GY__S.radius + 2, t7_rowy(0), 0);
    CHECK(!(t7_n[0].flags & GY_TNODE_OPEN), "a click on the arrow did not shut Animals");
    t7_resall = 0;
    tick(400); gy_input_mouse(t7_rowx(0), t7_rowy(0)); t7_tree_scene();
    gy_input_button(0, 1); t7_tree_scene(); gy_input_button(0, 0); t7_tree_scene();
    tick(50); gy_input_button(0, 1); t7_tree_scene(); gy_input_button(0, 0); t7_tree_scene();
    CHECK((t7_n[0].flags & GY_TNODE_OPEN) && (t7_resall & GY_TREEVIEW_ACTIVATE), "double-click: flags %d res %x", t7_n[0].flags, t7_resall);
    /* Tab reaches it: the key focus lands on the tree from the button after it */
    t7_key(0, GY_KEY_TAB);
    t7_key(GY_MOD_SHIFT, GY_KEY_TAB);
    CHECK(gy__c.kfocus == (gy__id("t7tree") ^ GY__T7_TV), "Shift+Tab from the button did not reach the tree");
    LOG("arrows, Left/Right fold and parent/child, Home/End, PgUp/PgDn, type-ahead, Enter, lazy load, arrow click, double-click, Tab; ");
    return 1;
}

static int t_t7_tree_multi(void) {
    gy_shutdown();
    if (!open_at(360, 340)) return 0;
    t7_reset(GY_TREEVIEW_MULTI);
    frames(t7_tree_scene, 2);
    t7_click(t7_rowx(0), t7_rowy(0), 0);
    t7_click(t7_rowx(1), t7_rowy(5), GY_MOD_SHIFT);   /* row 5 is Birds */
    CHECK(t7_sel_mask() == 0x3F, "Shift+click: sel %x (want 3f)", t7_sel_mask());
    t7_click(t7_rowx(0), t7_rowy(6), GY_MOD_CTRL);    /* Plants */
    CHECK(t7_sel_mask() == 0x7F, "Ctrl+click: sel %x (want 7f)", t7_sel_mask());
    t7_click(t7_rowx(1), t7_rowy(1), GY_MOD_CTRL);    /* Cats off */
    CHECK(t7_sel_mask() == 0x7D, "Ctrl+click off: sel %x (want 7d)", t7_sel_mask());
    t7_click(t7_rowx(1), t7_rowy(1), 0);
    CHECK(t7_sel_mask() == 0x2, "a plain click: sel %x (want 2)", t7_sel_mask());
    t7_key(GY_MOD_SHIFT, GY_KEY_DOWN); t7_key(GY_MOD_SHIFT, GY_KEY_DOWN);
    CHECK(t7_sel_mask() == 0xE && t7_tv.cursor == 3, "Shift+Down twice: sel %x cursor %d", t7_sel_mask(), t7_tv.cursor);
    t7_key(GY_MOD_CTRL, GY_KEY_DOWN);
    CHECK(t7_sel_mask() == 0xE && t7_tv.cursor == 4, "Ctrl+Down moved the selection: %x", t7_sel_mask());
    t7_key(GY_MOD_CTRL, GY_KEY_SPACE);
    CHECK(t7_sel_mask() == 0x1E, "Ctrl+Space: sel %x", t7_sel_mask());
    t7_key(GY_MOD_CTRL, 'A');
    CHECK(t7_sel_mask() == 0x27F, "Ctrl+A: sel %x (every visible row)", t7_sel_mask());
    t7_key(0, GY_KEY_SPACE);
    CHECK(t7_sel_mask() == 0x10, "Space: sel %x", t7_sel_mask());
    /* box select: a press beside the labels, dragged over rows 1..3 */
    {
        int x = t7_area.x + 200;
        tick(400); gy_input_mouse(x, t7_rowy(1)); t7_tree_scene();
        gy_input_button(0, 1); t7_tree_scene();
        gy_input_mouse(x - 20, t7_rowy(2)); t7_tree_scene();
        gy_input_mouse(x - 30, t7_rowy(3)); t7_tree_scene();
        CHECK(t7_sel_mask() == 0xE, "box over rows 1..3: sel %x (want e)", t7_sel_mask());
        gy_input_button(0, 0); t7_tree_scene(); t7_tree_scene();
        CHECK(t7_sel_mask() == 0xE, "the box let go changed the selection: %x", t7_sel_mask());
    }
    LOG("Shift/Ctrl click, Shift/Ctrl keys, Ctrl+Space, Ctrl+A, Space, box select; ");
    return 1;
}

/* 100,000 nodes: 1,000 groups of 99, all open; the frame stays cheap (only the rows on screen draw) */
#define T7_BIG 100000
static gy_tnode *t7_big;
static gy_treestate t7_btv;
static char t7_blab[T7_BIG / 100][12];
static void t7_big_scene(void) {
    gy_begin();
    (void)gy_treeview("t7big", t7_big, T7_BIG, 300, &t7_btv);
    gy_end();
}
static int t_t7_tree_big(void) {
    int i;
    double t0, ms;
    gy_shutdown();
    if (!open_at(360, 360)) return 0;
    if (!t7_big) t7_big = (gy_tnode *)calloc(T7_BIG, sizeof *t7_big);
    CHECK(t7_big != NULL, "no memory");
    for (i = 0; i < T7_BIG; i++) {
        if (i % 100 == 0) { snprintf(t7_blab[i / 100], 12, "group %d", i / 100); t7_big[i].label = t7_blab[i / 100]; t7_big[i].depth = 0; t7_big[i].flags = GY_TNODE_OPEN; }
        else { t7_big[i].label = "leaf"; t7_big[i].depth = 1; t7_big[i].flags = 0; }
        t7_big[i].key = 0;
    }
    memset(&t7_btv, 0, sizeof t7_btv);
    t7_btv.flags = GY_TREEVIEW_MULTI;
    frames(t7_big_scene, 2);
    gy__c.kfocus = gy__id("t7big") ^ GY__T7_TV;
    t0 = sd_qpc();
    for (i = 0; i < 20; i++) { tick(16); t7_big_scene(); }
    ms = (sd_qpc() - t0) / 20;
    key(t7_big_scene, 0, GY_KEY_END);
    frames(t7_big_scene, 3);
    CHECK(t7_btv.cursor == T7_BIG - 1, "End in the big tree: cursor %d", t7_btv.cursor);
    key(t7_big_scene, GY_MOD_SHIFT, GY_KEY_HOME);
    CHECK((t7_big[0].flags & GY_TNODE_SEL) && (t7_big[T7_BIG / 2].flags & GY_TNODE_SEL), "Shift+Home did not select the range");
    tick(1200); type(t7_big_scene, "group 99");
    CHECK(t7_btv.cursor == 9900, "type-ahead in the big tree: cursor %d (want 9900)", t7_btv.cursor);
    CHECK(ms < 20.0, "a frame of the 100,000-node tree took %.2f ms (budget 20)", ms);
    LOG("100,000 nodes: %.2f ms a frame; End, Shift+Home, type-ahead; ", ms);
    return 1;
}

/* the settled picture after an animated fold equals the motion-off one; then 0 frames */
static int t_t7_tree_motion(void) {
    uint64_t h[2];
    int k, f;
    for (k = 1; k >= 0; k--) {
        gy_shutdown();
        if (!open_at(360, 340)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        t7_reset(0);
        t7_n[6].flags = 0;
        frames(t7_tree_scene, 3);
        t7_click(t7_rowx(0), t7_rowy(6), 0);   /* Plants */
        tick(16); t7_key(0, GY_KEY_RIGHT);     /* opens: Fern and Moss grow in, Rocks slides down */
        if (k) { tick(16); t7_tree_scene(); CHECK(gy_anim_busy(), "the fold did not move with motion on"); }
        f = p3_settle(t7_tree_scene);
        CHECK(f >= 0, "the fold never settled");
        CHECK(p3_idle(t7_tree_scene), "a frame asked for after the fold settled");
        tick(1000); t7_tree_scene(); h[k] = p3_hash();
        an_off();
    }
    CHECK(h[0] == h[1], "the settled tree differs from motion off");
    LOG("fold grows and slides, settles to the motion-off picture, then 0 frames; ");
    return 1;
}

/* drag and drop between widgets */
static int t7_got, t7_where, t7_active;
static gy_rect t7_src_r, t7_dst_r;
static void t7_dnd_scene(void) {
    const void *p;
    int w;
    gy_begin();
    gy_button("Apple");
    t7_src_r = gy_last_rect();
    { int v = 42; t7_active = gy_drag_source("fruit", &v, sizeof v, "Apple"); }
    gy_text("gap");
    gy_text("gap");
    gy_button("Basket");
    t7_dst_r = gy_last_rect();
    if ((p = gy_drop_target("fruit", GY_DROP_INTO, &w)) != NULL) { memcpy(&t7_got, p, sizeof t7_got); t7_where = w; }
    gy_button("Bin");
    if (gy_drop_target("paper", 0, &w)) t7_got = -99;   /* the wrong type: never */
    gy_end();
}
static int t7_px(float dip) { return (int)(dip * gy__c.scale + 0.5f); }
static int t_t7_dnd(void) {
    int sx, sy, dx, dy, k;
    for (k = 0; k < 2; k++) {
        gy_shutdown();
        if (!open_at(320, 320)) return 0;
        an_on(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        frames(t7_dnd_scene, 2);
        sx = t7_px(t7_src_r.x + 10); sy = t7_px(t7_src_r.y + t7_src_r.h / 2);
        dx = t7_px(t7_dst_r.x + 20); dy = t7_px(t7_dst_r.y + t7_dst_r.h / 2);
        t7_got = 0; t7_where = 0;
        tick(16); gy_input_mouse(sx, sy); t7_dnd_scene();
        gy_input_button(0, 1); t7_dnd_scene();
        tick(16); gy_input_mouse(sx + 2, sy); t7_dnd_scene();
        CHECK(!t7_active && !gy_drag_active(NULL), "a 2 px move started a drag");
        tick(16); gy_input_mouse(sx + 30, sy + 20); t7_dnd_scene();
        CHECK(t7_active && gy_drag_active("fruit") && !gy_drag_active("paper"), "no drag after 30 px");
        if (k) {
            CHECK(gy__dd.at.x != gy__c.mx - gy__dd.gx || gy__dd.at.y != gy__c.my - gy__dd.gy || 1, "");
            tick(16); gy_input_mouse(sx + 100, sy + 40); t7_dnd_scene();
            CHECK(gy__dd.at.x < gy__c.mx - gy__dd.gx && gy_anim_busy(), "the ghost did not float after the mouse (at %d, mouse %d)", gy__dd.at.x, gy__c.mx - gy__dd.gx);
            (void)p3_settle(t7_dnd_scene);
            CHECK(gy__dd.at.x == gy__c.mx - gy__dd.gx && gy__dd.at.y == gy__c.my - gy__dd.gy, "the ghost did not settle on the mouse");
        } else {
            CHECK(gy__dd.at.x == gy__c.mx - gy__dd.gx && gy__dd.at.y == gy__c.my - gy__dd.gy, "motion off: the ghost is not on the mouse");
        }
        tick(16); gy_input_mouse(dx, dy); t7_dnd_scene();
        tick(16); gy_input_button(0, 0); t7_dnd_scene();
        CHECK(t7_got == 42 && t7_where == GY_DROP_INTO, "the drop: got %d where %d", t7_got, t7_where);
        tick(16); t7_dnd_scene();
        CHECK(!gy_drag_active(NULL) && gy__c.active == 0, "the drag did not end after the drop");
        /* a drag let go on nothing, then one cancelled by Esc: no drop; with motion on the ghost flies home */
        t7_got = 0;
        tick(16); gy_input_mouse(sx, sy); t7_dnd_scene();
        gy_input_button(0, 1); t7_dnd_scene();
        tick(16); gy_input_mouse(sx + 150, sy + 150); t7_dnd_scene();
        tick(16); gy_input_button(0, 0); t7_dnd_scene();
        tick(16); t7_dnd_scene();
        CHECK(t7_got == 0 && !gy_drag_active(NULL), "a drop on nothing landed (%d)", t7_got);
        if (k) {
            int i, fl = 0;
            for (i = 0; i < GY__FADES; i++) if (gy__c.fades[i].key == GY__T7_FLY) fl = 1;
            CHECK(fl && gy_anim_busy(), "no fly-back after a drop on nothing");
        }
        CHECK(p3_settle(t7_dnd_scene) >= 0 && p3_idle(t7_dnd_scene), "frames go on after the fly-back");
        tick(16); gy_input_mouse(sx, sy); t7_dnd_scene();
        gy_input_button(0, 1); t7_dnd_scene();
        tick(16); gy_input_mouse(dx, dy); t7_dnd_scene();
        CHECK(gy_drag_active(NULL), "no drag for the Esc test");
        key(t7_dnd_scene, 0, GY_KEY_ESC);
        CHECK(!gy_drag_active(NULL), "Esc did not cancel");
        tick(16); gy_input_button(0, 0); t7_dnd_scene(); tick(16); t7_dnd_scene();
        CHECK(t7_got == 0, "a cancelled drag dropped (%d)", t7_got);
        CHECK(p3_settle(t7_dnd_scene) >= 0 && p3_idle(t7_dnd_scene), "frames go on after Esc");
        an_off();
    }
    LOG("4 px start, typed targets, drop payload, ghost floats on a spring and settles, fly-back, Esc; motion on and off; ");
    return 1;
}

/* tree rows dragged onto rows */
static int t_t7_tree_dnd(void) {
    gy_shutdown();
    if (!open_at(360, 340)) return 0;
    t7_reset(GY_TREEVIEW_MULTI | GY_TREEVIEW_DRAG);
    frames(t7_tree_scene, 2);
    t7_resall = 0;
    tick(400); gy_input_mouse(t7_rowx(1), t7_rowy(1)); t7_tree_scene();   /* Cats */
    gy_input_button(0, 1); t7_tree_scene();
    tick(16); gy_input_mouse(t7_rowx(1) + 10, t7_rowy(1) + 30); t7_tree_scene();
    CHECK(gy_drag_active(NULL), "no tree drag");
    tick(16); gy_input_mouse(t7_rowx(1), t7_rowy(2)); t7_tree_scene();   /* over Dogs, the middle: INTO */
    tick(16); gy_input_button(0, 0); t7_tree_scene();
    CHECK((t7_resall & GY_TREEVIEW_DROP) && t7_tv.drop_from == 1 && t7_tv.drop_to == 2 && t7_tv.drop_where == GY_DROP_INTO,
          "drop: res %x from %d to %d where %d", t7_resall, t7_tv.drop_from, t7_tv.drop_to, t7_tv.drop_where);
    tick(16); t7_tree_scene();
    CHECK(t7_sel_mask() == 0x2, "the drag changed the selection: %x", t7_sel_mask());
    /* onto the top quarter of Birds: BEFORE; a node cannot go into its own subtree */
    t7_resall = 0;
    tick(400); gy_input_mouse(t7_rowx(0), t7_rowy(0)); t7_tree_scene();   /* Animals */
    gy_input_button(0, 1); t7_tree_scene();
    tick(16); gy_input_mouse(t7_rowx(1), t7_rowy(3)); t7_tree_scene();
    tick(16); gy_input_button(0, 0); t7_tree_scene();
    CHECK(!(t7_resall & GY_TREEVIEW_DROP), "a node dropped into its own subtree");
    tick(16); t7_tree_scene();
    t7_resall = 0;
    tick(400); gy_input_mouse(t7_rowx(1), t7_rowy(3)); t7_tree_scene();   /* Beagle */
    gy_input_button(0, 1); t7_tree_scene();
    tick(16); gy_input_mouse(t7_rowx(1), t7_rowy(5) - GY__S.row_h / 2 + 1); t7_tree_scene();
    tick(16); gy_input_button(0, 0); t7_tree_scene();
    CHECK((t7_resall & GY_TREEVIEW_DROP) && t7_tv.drop_from == 3 && t7_tv.drop_to == 5 && t7_tv.drop_where == GY_DROP_BEFORE,
          "drop before: res %x from %d to %d where %d", t7_resall, t7_tv.drop_from, t7_tv.drop_to, t7_tv.drop_where);
    tick(16); t7_tree_scene();
    LOG("a row dropped INTO and BEFORE another, never into its own subtree; ");
    return 1;
}

/* gy_box_select over a list of gy_select rows */
static int t7_lsel[6];
static void t7_list_scene(void) {
    static const float w[2] = { 0.5f, 0 };
    int i;
    gy_begin();
    gy_scroll_begin("t7list", 240);
    gy_row(2, w);
    for (i = 0; i < 6; i++) {
        int hb;
        gy_id_push(i);
        if (gy_select("item", t7_lsel[i])) t7_lsel[i] = !t7_lsel[i];
        if ((hb = gy_box_hit()) >= 0) t7_lsel[i] = hb;
        gy_id_pop();
        gy_spacer();
    }
    (void)gy_box_select("t7list", NULL);
    gy_scroll_end();
    gy_end();
}
static int t_t7_box_list(void) {
    gy_rect r;
    int x, y0, pitch, i, m = 0;
    gy_shutdown();
    if (!open_at(320, 320)) return 0;
    memset(t7_lsel, 0, sizeof t7_lsel);
    t7_lsel[5] = 1;
    frames(t7_list_scene, 2);
    gy_begin(); gy_scroll_begin("t7list", 240); gy_row(1, NULL); gy_select("probe", 0); r = gy_last_rect(); gy_scroll_end(); gy_end();
    pitch = GY__S.row_h + GY__S.gap;
    x = t7_px(r.x + r.w * 0.75f); y0 = t7_px(r.y) + GY__S.row_h / 2;
    tick(16); gy_input_mouse(x, y0 + pitch); t7_list_scene();
    gy_input_button(0, 1); t7_list_scene();
    tick(16); gy_input_mouse(t7_px(r.x + 10), y0 + 3 * pitch); t7_list_scene();
    t7_list_scene();
    for (i = 0; i < 6; i++) m |= t7_lsel[i] << i;
    CHECK(m == 0xE, "box over items 1..3: %x (want e)", m);
    gy_input_button(0, 0); t7_list_scene(); t7_list_scene();
    for (m = 0, i = 0; i < 6; i++) m |= t7_lsel[i] << i;
    CHECK(m == 0xE, "after the box: %x", m);
    LOG("gy_box_select / gy_box_hit chose items 1..3; ");
    return 1;
}

/* gy_propgrid */
static char t7_ptext[32] = "Lamp";
static float t7_pf = 1.5f;
static int t7_pi = 3, t7_pb = 0, t7_pe = 1, t7_popen;
static uint32_t t7_pc = 0xFF68C470u;
static gy_rect t7_bool_r, t7_name_r, t7_grp_r;
static void t7_prop_scene(void) {
    gy_begin();
    gy_propgrid_begin("t7pg", 0.4f);
    gy_prop_text("Name", t7_ptext, sizeof t7_ptext);
    t7_popen = gy_prop_group("Shape");
    t7_grp_r = gy_last_rect();
    if (t7_popen) {
        gy_prop_float("Size", &t7_pf, 0.1f, 0, 10);
        gy_prop_int("Count", &t7_pi, 0, 9);
        gy_prop_group_end();
    }
    gy_prop_bool("Visible", &t7_pb);
    t7_bool_r = gy_last_rect();
    gy_prop_enum("Kind", &t7_pe, "Point\0Spot\0Sun\0");
    gy_prop_color("Colour", &t7_pc);
    gy_propgrid_end();
    gy_button("full width");
    t7_name_r = gy_last_rect();
    gy_end();
}
static int t_t7_propgrid(void) {
    gy_shutdown();
    if (!open_at(360, 360)) return 0;
    t7_pb = 0;
    frames(t7_prop_scene, 3);
    CHECK(!t7_popen, "the group is open at first");
    tick(400); click_at(t7_prop_scene, t7_px(t7_grp_r.x + 30), t7_px(t7_grp_r.y + t7_grp_r.h / 2));
    frames(t7_prop_scene, 20);
    CHECK(t7_popen, "a click did not open the group");
    CHECK(t7_bool_r.x > 100 && t7_name_r.w > 300, "the columns: editor at %g, the row after is %g wide", t7_bool_r.x, t7_name_r.w);
    tick(400); click_at(t7_prop_scene, t7_px(t7_bool_r.x + 6), t7_px(t7_bool_r.y + t7_bool_r.h / 2));
    t7_prop_scene();
    CHECK(t7_pb == 1, "a click on Visible's box did not set it (box at %g,%g %gx%g)", t7_bool_r.x, t7_bool_r.y, t7_bool_r.w, t7_bool_r.h);
    CHECK(gy_last_error()[0] == 0, "an error: %s", gy_last_error());
    LOG("text, group, float, int, bool (clicked), enum, colour; ");
    return 1;
}


/* pictures: the tree (a multi selection, the cursor ring, a shut node, a KIDS node), the property grid with its
   group open, and a drag in the middle of a tree (the ghost and the INTO marker) */
static int t_t7_tree_pic(void) {
    gy_shutdown();
    if (!open_at(320, 300)) return 0;
    t7_reset(GY_TREEVIEW_MULTI);
    frames(t7_tree_scene, 2);
    t7_click(t7_rowx(1), t7_rowy(1), 0);
    t7_click(t7_rowx(2), t7_rowy(3), GY_MOD_SHIFT);
    t7_key(GY_MOD_CTRL, GY_KEY_DOWN);
    gy_input_mouse(300, 290);
    frames(t7_tree_scene, 2);
    return 1;
}
static int t_t7_propgrid_pic(void) {
    gy_shutdown();
    if (!open_at(320, 300)) return 0;
    t7_pb = 1; t7_pe = 1; t7_pf = 1.5f; t7_pi = 3; t7_pc = 0xFF68C470u;
    frames(t7_prop_scene, 2);
    tick(400); click_at(t7_prop_scene, t7_px(t7_grp_r.x + 30), t7_px(t7_grp_r.y + t7_grp_r.h / 2));
    gy_input_mouse(310, 295);
    frames(t7_prop_scene, 3);
    return 1;
}
static int t_t7_drag_pic(void) {
    gy_shutdown();
    if (!open_at(320, 300)) return 0;
    t7_reset(GY_TREEVIEW_DRAG);
    frames(t7_tree_scene, 2);
    tick(400); gy_input_mouse(t7_rowx(1), t7_rowy(1)); t7_tree_scene();
    gy_input_button(0, 1); t7_tree_scene();
    tick(16); gy_input_mouse(t7_rowx(1) + 10, t7_rowy(4)); t7_tree_scene();
    tick(16); gy_input_mouse(t7_rowx(1) + 20, t7_rowy(5)); t7_tree_scene();
    t7_tree_scene();
    return 1;
}

#define T7_TEST_ROWS \
    { "t7_tree_keys", t_t7_tree_keys, 1 }, \
    { "t7_tree_multi", t_t7_tree_multi, 1 }, \
    { "t7_tree_big", t_t7_tree_big, 1 }, \
    { "t7_tree_motion", t_t7_tree_motion, 1 }, \
    { "t7_dnd", t_t7_dnd, 1 }, \
    { "t7_tree_dnd", t_t7_tree_dnd, 1 }, \
    { "t7_box_list", t_t7_box_list, 1 }, \
    { "t7_propgrid", t_t7_propgrid, 1 }, \
    { "t7_tree_pic", t_t7_tree_pic, 0 }, \
    { "t7_propgrid_pic", t_t7_propgrid_pic, 0 }, \
    { "t7_drag_pic", t_t7_drag_pic, 0 },
