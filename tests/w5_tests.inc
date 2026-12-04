/* w5_tests.inc - W5 core's tests (plans/w5core.md 4): the layer bands, blocks with owners, inner
   windows and modal dialogs, included by gytest.c. w5_layers_neutral's GUICY_NO_OVERLAY half is P1's
   layer tests (they are written with the layer names), so everything here is compiled out there. */
#ifndef GUICY_NO_OVERLAY

/* --- the runner, input helpers -------------------------------------------------------------------- */
static void (*w5_ui)(void);
static int w5_probe, w5_seen;                  /* an app key asked with gy_key_pressed after the UI, and its answer */
static void w5_run(void) { gy_begin(); w5_ui(); if (w5_probe) w5_seen |= gy_key_pressed(w5_probe); gy_end(); }
static void w5_frames(int n) { while (n--) w5_run(); }
static void w5_move(int x, int y) { gy_input_mouse(x, y); w5_run(); }
static void w5_down(void) { gy_input_button(0, 1); w5_run(); }
static void w5_up(void) { gy_input_button(0, 0); w5_run(); }
static void w5_click(int x, int y) { w5_move(x, y); w5_down(); w5_up(); }
static void w5_rclick(int x, int y) { w5_move(x, y); gy_input_button(1, 1); w5_run(); gy_input_button(1, 0); w5_run(); }
static void w5_drag(int x0, int y0, int x1, int y1) { w5_move(x0, y0); w5_down(); w5_move((x0 + x1) / 2, (y0 + y1) / 2); w5_move(x1, y1); w5_up(); }
static void w5_mods(int mods, int down) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, down);
    if (mods & GY_MOD_ALT) gy_input_key(GY_KEY_ALT, down);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, down);
}
static int w5_key(int mods, int k) {           /* pressed and let go: 1 when the press frame used it */
    int used;
    w5_mods(mods, 1); gy_input_key(k, 1); w5_run();
    used = gy__test_key_used(k, mods);
    gy_input_key(k, 0); w5_mods(mods, 0); w5_run();
    return used;
}
static int w5_tkey(int a) { int k = gy__c.tkeys[a]; return w5_key(k >> 16, k & 0xFFFF); }   /* a tile action's key, as bound */
static int w5_sees(int mods, int k) {          /* the app's gy_key_pressed outside every window and modal */
    w5_probe = GY_KEYCODE(mods, k); w5_seen = 0;
    w5_key(mods, k);
    w5_probe = 0;
    return w5_seen;
}
static void w5_wheel(int x, int y, float d) { gy_input_mouse(x, y); w5_run(); gy_input_wheel(d); w5_run(); w5_run(); }
static void w5_type(const char *s) { while (*s) gy_input_char((unsigned char)*s++); w5_run(); }
static int w5_o(const char *title) { return gy__ovl_find(gy__hash(title, 0x0E1Au), GY__O_WIN); }
static int w5_mo(const char *id) { return gy__ovl_find(gy__hash(id, 0x0E1Au), GY__O_MODAL); }
static gy__ir w5_R(const char *title) { int o = w5_o(title); gy__ir z = { 0, 0, 0, 0 }; return o >= 0 ? gy__c.ovl[o].r : z; }
#define W5_TX(R) ((R).x + 40)
#define W5_TY(R) ((R).y + gy__c.rs.title / 2)
static int w5_cx(gy__ir r) { return r.x + r.w / 2; }
static int w5_cy(gy__ir r) { return r.y + r.h / 2; }
static int w5_rect_eq(gy_rect a, gy_rect b) { return !memcmp(&a, &b, sizeof a); }
static int w5_layer_of(int i) { return (int)(gy__c.inst[i].c >> 24); }
static gy__ir w5_tile_r(const char *name) {    /* a tile's leaf rect */
    int t = gy__tile_find(gy__hash(name, 0x711E)), l = t >= 0 ? gy__tile_leaf(t) : -1;
    gy__ir z = { 0, 0, 0, 0 };
    return l >= 0 ? gy__c.tn[l].r : z;
}
static int w5_text_at(const char *s) {         /* the instance of a text drawn last frame (-1: none) */
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, s)) return tx[i].inst;
    return -1;
}

/* --- the scene: G2's four tiles, up to four windows, the "Delete?" modal -------------------------- */
typedef struct w5_win {
    const char *title;
    int on, use_open, open, flags, ret, kq_before, first_button, edit_ret, extra;
    int clicks[3];
    gy_rect r;
    char edit[64];
    gy__ir re, rb[2], rx, rc;
    uint32_t id_first;
} w5_win;
static struct {
    int ntiles, in_tile, bg, tb[4], key_d, key_zoom, alt_right, under[2];
    uint32_t under_id[2];
    gy__ir under_r[2];
    w5_win w[4];
    int mnoedit, modal_on, mopen_now, mflags, mret, mok, mcancel, ok_closes, msearch, mnum, mtext, mkeys, mcombo, msel, mbg;
    char medit[64];
    int medit_ret, mtb_ret;
    float mnumv;
    gy_textdoc mdoc;
    char mtb[256];
    gy__ir rme, rmc, rmo, rmx, rdel;
    uint32_t id_me, id_mc, id_mo;
    int kgate_after_open, mkp;
} X5;
static void w5_win_ui(int k) {
    static const float three[3] = { 0.33f, 0.5f, -1 };
    w5_win *w = &X5.w[k];
    int o;
    if (!w->on) return;
    o = w5_o(w->title);
    w->kq_before = o >= 0 ? gy__c.ovl[o].kq : -1;
    w->ret = gy_window_begin(w->title, w->use_open ? &w->open : NULL, &w->r, w->flags);
    if (!w->ret) return;
    if (w->first_button) { if (gy_button("Hit")) w->clicks[2]++; w->rx = gy__c.last; w->id_first = gy__c.last_id; }
    w->edit_ret |= gy_edit("What", w->edit, sizeof w->edit); w->re = gy__c.last;
    if (!w->first_button) w->id_first = gy__c.last_id;
    gy_row(3, three);
    if (gy_button("Next")) w->clicks[0]++;
    w->rb[0] = gy__c.last;
    if (gy_button("Done")) w->clicks[1]++;
    w->rb[1] = gy__c.last;
    gy_row(0, NULL);
    if (w->extra == 1) { gy_combo("Pick", &X5.msel, "One\0Two\0Three\0"); w->rc = gy__c.last; }
    gy_window_end();
}
static void w5_modal_ui(void) {
    static const float half[2] = { 0.5f, -1 };
    if (X5.mopen_now) { X5.mopen_now = 0; gy_modal_open("del"); X5.kgate_after_open = gy__c.kgate; }
    X5.mret = gy_modal_begin("del", "Delete?", 0, X5.mflags);
    if (!X5.mret) return;
    if (!X5.mnoedit) X5.medit_ret |= gy_field("Name", X5.medit, sizeof X5.medit, X5.msearch ? GY_FIELD_SEARCH : 0, NULL);
    X5.rme = gy__c.last; X5.id_me = gy__c.last_id;
    if (X5.mnum) gy_number("Count", &X5.mnumv, 1, 0, 100);
    if (X5.mtext) { X5.mtb_ret |= gy_textbox("Notes##m", &X5.mdoc, 60, 0); X5.rmx = gy__c.last; }
    if (X5.mcombo) { gy_combo("Kind", &X5.msel, "Picture\0Folder\0Link\0"); X5.rmx = gy__c.last; }
    gy_row(2, half);
    if (gy_button("Cancel")) { X5.mcancel++; gy_modal_close(); }
    X5.rmc = gy__c.last; X5.id_mc = gy__c.last_id;
    if (gy_button_accent("OK")) { X5.mok++; if (X5.ok_closes) gy_modal_close(); }
    X5.rmo = gy__c.last; X5.id_mo = gy__c.last_id;
    gy_row(0, NULL);
    if (X5.mkeys) X5.mkp |= gy_key_pressed(X5.mkeys);
    gy_modal_end();
}
static void w5_scene(void) {
    static const char *const names[4] = { "Picker", "Preview", "Log", "Settings" };
    static const float half[2] = { 0.5f, -1 };
    int i, k;
    for (i = 0; i < X5.ntiles; i++)
        if (gy_tile(names[i])) {
            gy_text("%s", names[i]);
            if (gy_button(names[i])) X5.tb[i]++;
            if (i == 0 && X5.modal_on) { if (gy_button("Delete...")) gy_modal_open("del"); X5.rdel = gy__c.last; }
            if (i == 1) {                      /* two buttons a window may lie over */
                gy_row(2, half);
                if (gy_button("Under L")) X5.under[0]++;
                X5.under_r[0] = gy__c.last; X5.under_id[0] = gy__c.last_id;
                if (gy_button("Under R")) X5.under[1]++;
                X5.under_r[1] = gy__c.last; X5.under_id[1] = gy__c.last_id;
                gy_row(0, NULL);
                if (X5.in_tile) for (k = 0; k < 4; k++) w5_win_ui(k);
            }
        }
    if (!X5.ntiles) { gy_text("No tiles in this app"); if (gy_button("Background")) X5.bg++; }
    if (!X5.in_tile) for (k = 0; k < 4; k++) w5_win_ui(k);
    if (X5.modal_on) w5_modal_ui();
    if (gy_key_pressed('D')) X5.key_d++;
    if (gy_key_pressed(gy__c.tkeys[GY__TA_ZOOM])) X5.key_zoom++;   /* W2a.0: the zoom key as bound */
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_RIGHT))) X5.alt_right++;
}
static void w5_reset(void) {
    memset(&X5, 0, sizeof X5);
    X5.ntiles = 4; X5.ok_closes = 1;
    X5.w[0].title = "Find"; X5.w[0].on = 1; X5.w[0].use_open = 1; X5.w[0].open = 1;
    X5.w[0].r.x = 200; X5.w[0].r.y = 150; X5.w[0].r.w = 320; X5.w[0].r.h = 240;
    X5.w[1].title = "Note"; X5.w[1].use_open = 1; X5.w[1].open = 1;
    X5.w[1].r.x = 420; X5.w[1].r.y = 180; X5.w[1].r.w = 320; X5.w[1].r.h = 240;
    X5.w[2].title = "Third"; X5.w[2].use_open = 1; X5.w[2].open = 1;
    X5.w[2].r.x = 700; X5.w[2].r.y = 300; X5.w[2].r.w = 300; X5.w[2].r.h = 200;
    X5.w[3].title = "Fourth"; X5.w[3].use_open = 1; X5.w[3].open = 1;
    X5.w[3].r.x = 900; X5.w[3].r.y = 400; X5.w[3].r.w = 300; X5.w[3].r.h = 200;
    strcpy(X5.medit, "picture.png"); X5.mnumv = 5;
    X5.mdoc.buf = X5.mtb; X5.mdoc.cap = sizeof X5.mtb;
}
static int w5_open_ex(int w, int h) {
    if (!open_at(w, h)) return 0;
    if (!X5.mdoc.buf) { X5.mdoc.buf = X5.mtb; X5.mdoc.cap = sizeof X5.mtb; }
    gy_textdoc_set(&X5.mdoc, "one line");
    w5_ui = w5_scene;
    gy_input_mouse(-100, -100);
    w5_frames(3);
    return 1;
}
static int w5_open(void) { w5_reset(); return w5_open_ex(1540, 950); }
#define W5_CHECK20() CHECK(gy__ovl_check() == 0, "the overlay check says %d", gy__ovl_check())

/* --- w5_layers_neutral: popups on GY__LAY_POP, tips on GY__LAY_TIP, nothing in between ------------ */
static struct { int sel, split; char f[64]; } LN;
static void ln_ui(void) {
    gy_combo("Combo##ln", &LN.sel, "One\0Two\0Three\0");
    gy_button("Ctx##ln");
    if (gy_context_begin()) { gy_menu_item("A menu row"); gy_context_end(); }
    gy_field("Menu##ln", LN.f, 64, GY_FIELD_MENU, NULL);
    gy_button_split("Run##ln", &LN.split, "Build\0Testing\0");
    gy_button("Tipped##ln"); gy_tip("A tip text");
}
static int ln_layers(const char *what, const char *row, int want) {
    int i, k = w5_text_at(row);
    if (k < 0) { LOG("%s: no \"%s\" drawn; ", what, row); return 0; }
    if (w5_layer_of(k) != want) { LOG("%s: \"%s\" on layer %d, want %d; ", what, row, w5_layer_of(k), want); return 0; }
    for (i = 0; i < gy__c.ninst; i++) {
        int L = w5_layer_of(i);
        if (L != GY__LAY_WIN && L != GY__LAY_POP && L != GY__LAY_TIP) { LOG("%s: instance %d on layer %d; ", what, i, L); return 0; }
    }
    return 1;
}
static int t_w5_layers_neutral(void) {
    const gy_test_text *tx;
    int n, i, wy = -1;
    gy__ir rc, rx, rf, rs, rt;
    memset(&LN, 0, sizeof LN); strcpy(LN.f, "abc");
    if (!open_at(420, 360)) return 0;
    w5_ui = ln_ui; gy_input_mouse(-100, -100); w5_frames(2);
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "Combo")) wy = i;
    CHECK(wy >= 0, "no combo label");
    rc = (gy__ir){ 200, (int)tx[wy].r.y, 10, 10 };
    rx.x = 40; rx.y = 0; rf = rs = rt = rx;
    {   /* the widgets' rows, from their texts */
        for (i = 0; i < n; i++) {
            if (!strcmp(tx[i].s, "Ctx")) { rx.y = (int)tx[i].r.y + 4; rx.x = (int)tx[i].r.x; }
            if (!strcmp(tx[i].s, "abc")) { rf.y = (int)tx[i].r.y + 4; rf.x = (int)tx[i].r.x; }
            if (!strcmp(tx[i].s, "Run")) { rs.y = (int)tx[i].r.y + 4; }
            if (!strcmp(tx[i].s, "Tipped")) { rt.y = (int)tx[i].r.y + 4; rt.x = (int)tx[i].r.x; }
        }
    }
    w5_click(rc.x, rc.y + 4);                  /* the combo's list */
    CHECK(ln_layers("combo", "Two", GY__LAY_POP), "the combo list");
    w5_click(400, 340);
    w5_rclick(rx.x, rx.y);                     /* the context menu */
    CHECK(ln_layers("context menu", "A menu row", GY__LAY_POP), "the context menu");
    w5_click(400, 340);
    w5_rclick(rf.x, rf.y);                     /* W3's edit menu */
    CHECK(ln_layers("edit menu", "Undo", GY__LAY_POP), "the edit menu");
    w5_click(400, 340);
    w5_click(420 - 2 * gy__c.rs.pad - gy__c.rs.button_w / 2, rs.y);   /* W3's split list (the arrow at the right) */
    CHECK(ln_layers("split list", "Testing", GY__LAY_POP), "the split list");
    w5_click(400, 340);
    gy_input_mouse(rt.x, rt.y); w5_run(); tick(600); w5_run(); w5_run();   /* the tip */
    CHECK(ln_layers("tip", "A tip text", GY__LAY_TIP), "the tip");
    LOG("the combo list, the context and edit menus, the split list on %d, the tip on %d, nothing else above 0; ", GY__LAY_POP, GY__LAY_TIP);
    return 1;
}

/* --- w5_window_basic ------------------------------------------------------------------------------ */
static struct { float sl_in, num_in, sl_out, sl_pop; int popup, in_y; gy_rect r; int region_y; } WH;
static void wh_ui(void) {
    int i;
    if (gy_tile("Picker")) {
        gy_scroll_begin("wh_reg", 400);
        gy_slider("Outside", &WH.sl_out, 0, 1); WH.region_y = gy__c.last.y;
        for (i = 0; i < 40; i++) gy_text("Row %d of a region that can scroll", i);
        if (gy_window_begin("Wheel", NULL, &WH.r, 0)) {
            gy_slider("Inside", &WH.sl_in, 0, 1);
            gy_number("Num", &WH.num_in, 1, 0, 100);
            gy_window_end();
        }
        if (WH.popup) { gy_popup_open("whp"); WH.popup = 0; }
        if (gy_popup_begin("whp", (gy_rect){ 700, 120, 300, 80 })) { gy_slider("Pop", &WH.sl_pop, 0, 1); gy_popup_end(); }
        gy_scroll_end();
    }
}
static int wb_wheel(void) {
    gy__ir R;
    float v;
    int y0;
    memset(&WH, 0, sizeof WH);
    WH.sl_in = WH.sl_out = WH.sl_pop = 0.5f; WH.num_in = 10;
    WH.r.x = 600; WH.r.y = 300; WH.r.w = 360; WH.r.h = 200;
    gy_shutdown();
    if (!open_at(1200, 700)) return 0;
    w5_ui = wh_ui; gy_input_mouse(-100, -100); w5_frames(3);
    R = w5_R("Wheel");
    CHECK(R.w > 0, "the window in the region is not shown");
    y0 = WH.region_y;
    {   int o = w5_o("Wheel"); gy__ir b = gy__c.ovl[o].body;
        w5_wheel(b.x + b.w / 2, b.y + gy__c.rs.row_h / 2, 1);   /* the slider in the window */
        CHECK(WH.sl_in > 0.54f && WH.sl_in < 0.56f, "the window's slider took no wheel step (%f)", (double)WH.sl_in);
        CHECK(WH.region_y == y0, "the region scrolled under the window's slider");
        w5_wheel(b.x + b.w / 2, b.y + gy__c.rs.row_h + gy__c.rs.gap + gy__c.rs.row_h / 2, 1);   /* the number */
        CHECK(WH.num_in == 11, "the window's number took no wheel step (%f)", (double)WH.num_in);
        CHECK(WH.region_y == y0, "the region scrolled under the window's number");
    }
    v = WH.sl_out;
    w5_wheel(200, y0 + gy__c.rs.row_h / 2, -1);   /* the same slider in the region: the region scrolls past it */
    CHECK(WH.sl_out == v, "the region's own slider took the wheel (%f)", (double)WH.sl_out);
    WH.popup = 1; w5_frames(2);
    w5_wheel(750, 120 + gy__c.rs.radius + gy__c.rs.row_h / 2, 1);
    CHECK(WH.sl_pop > 0.54f, "a slider in a popup opened inside the region took no wheel (%f)", (double)WH.sl_pop);
    return 1;
}
static struct { int on, a, b; gy_rect r; } AH;
static void ah_ui(void) {
    if (AH.on && gy_window_begin("Auto", NULL, &AH.r, GY_WIN_AUTO_H)) { gy_text("One"); gy_button("Two"); gy_button("Three"); gy_window_end(); }
}
static struct { int a_on, b_on, close_a, mclose; } MC;
static void mc_ui(void) {
    if (MC.a_on) { gy_modal_open("A"); gy_modal_open("B"); MC.a_on = 0; }
    if (gy_modal_begin("A", "A", 0, 0)) { gy_text("first"); gy_modal_end(); }
    if (gy_modal_begin("B", "B", 0, 0)) { gy_text("second"); if (MC.mclose) { gy_modal_close(); MC.mclose = 0; } gy_modal_end(); }
}
static int t_w5_window_basic(void) {
    gy__ir R;
    gy_rect r0;
    int o, n0, used;
    if (!w5_open()) return 0;
    CHECK(X5.w[0].ret == 1 && w5_o("Find") >= 0, "gy_window_begin returned %d", X5.w[0].ret);
    W5_CHECK20();
    R = w5_R("Find");
    CHECK(R.x == 200 && R.y == 150 && R.w == 320 && R.h == 240, "the drawn rect %d,%d %dx%d", R.x, R.y, R.w, R.h);
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) + 100, W5_TY(R) + 50);   /* a title drag */
    CHECK(X5.w[0].r.x == 300 && X5.w[0].r.y == 200, "a +100, +50 title drag gave %.2f, %.2f", (double)X5.w[0].r.x, (double)X5.w[0].r.y);
    R = w5_R("Find"); r0 = X5.w[0].r;
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) + 3, W5_TY(R) + 3);   /* 3 px: under the 4-DIP threshold */
    CHECK(w5_rect_eq(X5.w[0].r, r0), "a 3 px drag moved the window");
    R = w5_R("Find");
    w5_drag(R.x + R.w - 2, R.y + R.h - 2, R.x + R.w - 2002, R.y + R.h - 2002);   /* the corner, far past the minimum */
    CHECK(X5.w[0].r.w == 160 && X5.w[0].r.h == 110 && X5.w[0].r.x == 300 && X5.w[0].r.y == 200, "a corner drag by -2000 gave %.1f x %.1f at %.1f, %.1f",
          (double)X5.w[0].r.w, (double)X5.w[0].r.h, (double)X5.w[0].r.x, (double)X5.w[0].r.y);
    R = w5_R("Find");
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) - 3000, W5_TY(R));   /* past the left edge */
    R = w5_R("Find");
    CHECK(R.x + R.w == 3 * gy__c.rs.row_h, "past the left edge %d px stay inside, want %d", R.x + R.w, 3 * gy__c.rs.row_h);
    X5.w[0].r = (gy_rect){ 200, 150, 320, 240 }; w5_frames(2);
    r0 = X5.w[0].r; R = w5_R("Find");          /* Esc mid-drag */
    w5_move(W5_TX(R), W5_TY(R)); w5_down(); w5_move(W5_TX(R) + 60, W5_TY(R) + 30); w5_move(W5_TX(R) + 70, W5_TY(R) + 40);
    CHECK(X5.w[0].r.x == 270 && gy__c.odrag >= 0 && gy__c.odrag_on, "the drag did not move it (%.1f)", (double)X5.w[0].r.x);
    w5_key(0, GY_KEY_ESC);
    CHECK(w5_rect_eq(X5.w[0].r, r0) && gy__c.odrag == -1, "Esc mid-drag: %.1f, %.1f (drag %d)", (double)X5.w[0].r.x, (double)X5.w[0].r.y, gy__c.odrag);
    w5_move(W5_TX(R) + 90, W5_TY(R) + 60); w5_up();
    CHECK(w5_rect_eq(X5.w[0].r, r0), "moves after Esc dragged again");
    R = w5_R("Find"); n0 = gy__c.novl;          /* the close button */
    w5_click(R.x + R.w - gy__c.rs.title / 2, W5_TY(R));
    CHECK(X5.w[0].open == 0, "the close button did not set *open = 0");
    w5_run();
    CHECK(X5.w[0].ret == 0 && gy__c.novl == n0 - 1 && w5_o("Find") < 0 && gy__c.nband == 0, "after the close: begin %d, novl %d (was %d), nband %d", X5.w[0].ret, gy__c.novl, n0, gy__c.nband);
    {   int i, in = 0; for (i = 0; i < gy__c.nkf; i++) in |= gy__c.kf[i] == X5.w[0].id_first; CHECK(!in, "a closed window keeps a Tab stop"); }
    w5_frames(3);
    CHECK(X5.w[0].ret == 0 && w5_o("Find") < 0, "the app keeps calling begin: the window came back");
    W5_CHECK20();
    X5.w[0].open = 1; w5_frames(2);            /* not begun for a frame */
    CHECK(w5_o("Find") >= 0, "open again: no slot");
    X5.w[0].on = 0; w5_run();
    CHECK(w5_o("Find") < 0 && gy__c.novl == 0, "a window not begun keeps its slot");
    X5.w[0].on = 1; w5_frames(2);
    R = w5_R("Find");                          /* the close key with the window focused */
    w5_click(W5_TX(R), W5_TY(R));
    CHECK(gy__c.ofocus == w5_o("Find"), "a click on the title did not give the window the focus (%d)", gy__c.ofocus);
    w5_mods(gy__c.tkeys[GY__TA_CLOSE] >> 16, 1); gy_input_key(gy__c.tkeys[GY__TA_CLOSE] & 0xFFFF, 1); w5_run();
    CHECK((X5.w[0].kq_before & 1) && X5.w[0].open == 0 && X5.w[0].ret == 0 && w5_o("Find") < 0,
          "the close key: kq %d, open %d, begin %d, slot %d", X5.w[0].kq_before, X5.w[0].open, X5.w[0].ret, w5_o("Find"));
    gy_input_key(gy__c.tkeys[GY__TA_CLOSE] & 0xFFFF, 0); w5_mods(gy__c.tkeys[GY__TA_CLOSE] >> 16, 0); w5_run();
    X5.w[0].open = 1; X5.w[0].use_open = 0; w5_frames(2);   /* no close button: the key is eaten, nothing changes */
    R = w5_R("Find"); w5_click(W5_TX(R), W5_TY(R));
    used = w5_tkey(GY__TA_CLOSE);
    CHECK(used == 1 && X5.w[0].ret == 1 && w5_o("Find") >= 0, "open NULL: the close key used %d, begin %d", used, X5.w[0].ret);
    X5.w[0].use_open = 1;
    W5_CHECK20();
    {   int ok = wb_wheel(); if (!ok) return 0; }   /* the wheel walk's two stops */
    gy_shutdown();                             /* GY_WIN_AUTO_H */
    if (!open_at(800, 600)) return 0;
    memset(&AH, 0, sizeof AH); AH.on = 1; AH.r = (gy_rect){ 100, 100, 300, 50 };
    w5_ui = ah_ui; w5_frames(4);
    o = w5_o("Auto");
    CHECK(o >= 0 && gy__c.ovl[o].content_h > 2 * gy__c.rs.row_h && gy__c.ovl[o].r.h == gy__c.rs.title + gy__c.ovl[o].content_h,
          "AUTO_H: h %d, title %d, content %d", o >= 0 ? gy__c.ovl[o].r.h : -1, gy__c.rs.title, o >= 0 ? gy__c.ovl[o].content_h : -1);
    w5_reset(); X5.ntiles = 0;                 /* no tiles at all */
    gy_shutdown();
    if (!w5_open_ex(1000, 700)) return 0;
    R = w5_R("Find");
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) + 30, W5_TY(R) + 20);
    CHECK(X5.w[0].r.x == 230 && X5.w[0].r.y == 170, "no tiles: the drag gave %.1f, %.1f", (double)X5.w[0].r.x, (double)X5.w[0].r.y);
    w5_tkey(GY__TA_SWAP_R);
    CHECK(X5.w[0].r.x == 246, "no tiles: the move key gave %.1f", (double)X5.w[0].r.x);
    w5_tkey(GY__TA_CLOSE);
    CHECK(X5.w[0].open == 0, "no tiles: the close key did not close it");
    X5.w[0].open = 1; w5_frames(2);
    R = w5_R("Find");                          /* freed mid-drag: not begun */
    w5_move(W5_TX(R), W5_TY(R)); w5_down(); w5_move(W5_TX(R) + 20, W5_TY(R) + 20);
    CHECK(gy__c.odrag_on, "the drag did not start");
    X5.w[0].on = 0; w5_move(W5_TX(R) + 30, W5_TY(R) + 30);
    CHECK(gy__c.odrag == -1 && gy__c.active == 0, "freed mid-drag: odrag %d, active %x", gy__c.odrag, gy__c.active);
    W5_CHECK20();
    X5.w[1].on = 1; r0 = X5.w[1].r;            /* a new window in the same slot is not dragged */
    w5_move(W5_TX(R) + 40, W5_TY(R) + 40); w5_move(W5_TX(R) + 60, W5_TY(R) + 50);
    CHECK(w5_o("Note") == 0 && w5_rect_eq(X5.w[1].r, r0), "the new window in slot %d was dragged", w5_o("Note"));
    w5_up(); X5.w[1].on = 0; X5.w[0].on = 1; w5_frames(3);
    R = w5_R("Find");                          /* freed mid-drag: *open = 0 by code */
    w5_move(W5_TX(R), W5_TY(R)); w5_down(); w5_move(W5_TX(R) + 20, W5_TY(R) + 20);
    X5.w[0].open = 0; w5_move(W5_TX(R) + 30, W5_TY(R) + 30);
    CHECK(gy__c.odrag == -1 && gy__c.active == 0 && w5_o("Find") < 0, "closed by code mid-drag: odrag %d, active %x", gy__c.odrag, gy__c.active);
    w5_up(); W5_CHECK20();
    gy_shutdown();                             /* gy_modal_close inside the body, a modal under it */
    if (!open_at(800, 600)) return 0;
    memset(&MC, 0, sizeof MC); MC.a_on = 1; w5_ui = mc_ui; w5_frames(3);
    CHECK(gy__c.nmodal == 2, "two modals: %d", gy__c.nmodal);
    MC.mclose = 1; w5_frames(2);
    CHECK(gy__c.nmodal == 1 && gy__c.modal[0] == gy__hash("A", 0x0E1Au) && w5_mo("A") >= 0, "the modal under it closed too (%d open)", gy__c.nmodal);
    W5_CHECK20();
    LOG("drag +100/+50 exact, 3 px still, corner to %dx%d, %d px kept inside, Esc back, close button / key / NULL open, wheel stops, AUTO_H, no tiles, freed mid-drag; ",
        gy__c.rs.tile_w, gy__c.rs.tile_h, 3 * gy__c.rs.row_h);
    gy_shutdown();
    if (!w5_open()) return 0;                  /* the picture: Find over the tiles */
    strcpy(X5.w[0].edit, "needle");
    w5_frames(2);
    return 1;
}

/* --- w5_window_locks ------------------------------------------------------------------------------ */
static int t_w5_window_locks(void) {
    gy__ir R;
    gy_rect r0;
    if (!w5_open()) return 0;
    X5.w[0].title = "Find##2"; X5.w[0].flags = GY_LOCK_MOVE; w5_frames(2);
    R = w5_R("Find##2"); r0 = X5.w[0].r;
    CHECK(R.w > 0, "Find##2 is not shown");
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) + 100, W5_TY(R) + 50);
    CHECK(w5_rect_eq(X5.w[0].r, r0), "MOVE: a title drag moved it");
    CHECK(!strcmp(gy__c.lock_msg, "Locked: Find"), "MOVE: the note says \"%s\"", gy__c.lock_msg);
    gy__c.lock_msg[0] = 0;
    w5_tkey(GY__TA_SWAP_R);
    CHECK(w5_rect_eq(X5.w[0].r, r0) && !strcmp(gy__c.lock_msg, "Locked: Find"), "MOVE: the move key: %.1f, note \"%s\"", (double)X5.w[0].r.x, gy__c.lock_msg);
    w5_tkey(GY__TA_GROW);
    CHECK(X5.w[0].r.w == r0.w + 16, "MOVE alone: the size key did not size it");
    X5.w[0].r = r0; X5.w[0].flags = GY_LOCK_SIZE; w5_frames(2); R = w5_R("Find##2");
    gy_input_mouse(R.x + R.w - 2, R.y + R.h - 2); w5_run(); w5_run();
    CHECK(gy__c.cur_shape == NULL, "SIZE: a resize cursor on a locked corner");
    w5_drag(R.x + R.w - 2, R.y + R.h - 2, R.x + R.w + 80, R.y + R.h + 80);
    CHECK(w5_rect_eq(X5.w[0].r, r0) && !strcmp(gy__c.lock_msg, "Locked: Find"), "SIZE: the corner sized it");
    w5_tkey(GY__TA_GROW);
    CHECK(w5_rect_eq(X5.w[0].r, r0), "SIZE: the size key sized it");
    X5.w[0].flags = 0; w5_frames(2);
    gy_input_mouse(R.x + R.w - 2, R.y + R.h - 2); w5_run(); w5_run();
    CHECK(gy__c.cur_shape == (LPCWSTR)IDC_SIZENWSE, "unlocked: no resize cursor on the corner");
    X5.w[0].flags = GY_LOCK_CLOSE; w5_frames(2); R = w5_R("Find##2");   /* CLOSE: no close button, the key refused */
    gy__c.lock_msg[0] = 0;
    w5_click(R.x + R.w - gy__c.rs.title / 2, W5_TY(R));
    CHECK(X5.w[0].open == 1, "CLOSE: a click where the close button would be closed it");
    w5_tkey(GY__TA_CLOSE);
    CHECK(X5.w[0].open == 1 && X5.w[0].ret == 1 && !strcmp(gy__c.lock_msg, "Locked: Find"), "CLOSE: the close key: open %d, note \"%s\"", X5.w[0].open, gy__c.lock_msg);
    X5.w[0].flags = 0; gy_layout_lock(1); w5_frames(2); R = w5_R("Find##2");   /* the layout lock is the tiles' only */
    w5_drag(W5_TX(R), W5_TY(R), W5_TX(R) + 10, W5_TY(R) + 10);
    CHECK(X5.w[0].r.x == r0.x + 10, "gy_layout_lock(1) stopped a window move");
    gy_layout_lock(0); X5.w[0].r = r0; w5_frames(2); R = w5_R("Find##2");
    w5_click(W5_TX(R), W5_TY(R));             /* late locks: the request is judged by the next begin's flags */
    X5.w[0].flags = GY_LOCK_CLOSE; w5_tkey(GY__TA_CLOSE);
    CHECK(X5.w[0].open == 1, "a close key, then CLOSE in the next begin: closed");
    X5.w[0].flags = 0; w5_frames(1);
    X5.w[0].flags = GY_LOCK_MOVE; gy__c.lock_msg[0] = 0;
    {   int k = gy__c.tkeys[GY__TA_SWAP_R];   /* the key reads last frame's flags (none); the begin this frame has MOVE */
        CHECK(gy__c.ovl[w5_o("Find##2")].lock == 0, "the slot already holds this frame's lock");
        w5_key(k >> 16, k & 0xFFFF);
    }
    CHECK(w5_rect_eq(X5.w[0].r, r0), "a move key, then MOVE in the next begin: moved to %.1f", (double)X5.w[0].r.x);
    X5.w[0].flags = 0; w5_frames(2); R = w5_R("Find##2");
    w5_move(W5_TX(R), W5_TY(R)); w5_down(); w5_move(W5_TX(R) + 30, W5_TY(R) + 20);
    CHECK(X5.w[0].r.x == r0.x + 30, "the drag did not start");
    gy__c.lock_msg[0] = 0; X5.w[0].flags = GY_LOCK_MOVE;
    w5_move(W5_TX(R) + 40, W5_TY(R) + 30);
    CHECK(w5_rect_eq(X5.w[0].r, r0) && gy__c.odrag == -1 && !strcmp(gy__c.lock_msg, "Locked: Find"), "MOVE added mid-drag: %.1f, drag %d, note \"%s\"", (double)X5.w[0].r.x, gy__c.odrag, gy__c.lock_msg);
    w5_up();
    W5_CHECK20();
    LOG("MOVE, SIZE, CLOSE refused by drag, grip, button and key with \"Locked: Find\"; no arrows on a locked edge; the layout lock leaves windows; three late locks hold; ");
    return 1;
}

/* --- w5_window_z ---------------------------------------------------------------------------------- */
static int w5_layers_of(int L, int *lo, int *hi) {   /* the instance index range on layer L */
    int i, n = 0;
    *lo = 1 << 30; *hi = -1;
    for (i = 0; i < gy__c.ninst; i++) if (w5_layer_of(i) == L) { n++; if (i < *lo) *lo = i; if (i > *hi) *hi = i; }
    return n;
}
static int t_w5_window_z(void) {
    int oa, ob, lo, hi, za, zb;
    gy__ir R;
    if (!w5_open()) return 0;
    X5.w[0].title = "A"; X5.w[0].first_button = 1; X5.w[0].r = (gy_rect){ 200, 170, 320, 240 };
    X5.w[1].title = "B"; X5.w[1].first_button = 1; X5.w[1].on = 1; X5.w[1].extra = 1; X5.w[1].r = (gy_rect){ 420, 180, 320, 240 };
    w5_frames(3);
    oa = w5_o("A"); ob = w5_o("B");
    CHECK(oa >= 0 && ob >= 0 && gy__c.ovl[ob].z > gy__c.ovl[oa].z, "B, begun second, is not on top");
    {   int x = 470, y = w5_cy(X5.w[1].rx);   /* the overlap: both "Hit" buttons */
        CHECK(gy__inside(X5.w[0].rx, x, y) && gy__inside(X5.w[1].rx, x, y), "the two Hit buttons do not overlap at %d,%d", x, y);
        w5_click(x, y);
        CHECK(X5.w[1].clicks[2] == 1 && X5.w[0].clicks[2] == 0, "a click in the overlap: A %d, B %d", X5.w[0].clicks[2], X5.w[1].clicks[2]);
    }
    w5_click(X5.w[0].rx.x + 20, w5_cy(X5.w[0].rx));   /* A's free part: raised and pressed in one click */
    CHECK(gy__c.ovl[oa].z > gy__c.ovl[ob].z && X5.w[0].clicks[2] == 1, "a click on A's free part: ranks %d/%d, clicks %d", gy__c.ovl[oa].z, gy__c.ovl[ob].z, X5.w[0].clicks[2]);
    za = 1 + gy__c.ovl[oa].z; zb = 1 + gy__c.ovl[ob].z;
    CHECK(w5_layers_of(za, &lo, &hi) > 0 && w5_layers_of(zb, &lo, &hi) > 0 && za > zb, "A's instances are not above B's (layers %d, %d)", za, zb);
    {   static const char *const rows[3] = { "One", "Two", "Three" };
        int i, k, cx = -1, cy = -1, want = -1, z0a, z0b;
        const gy_test_text *tx; int n;
        gy__ir rc = X5.w[1].rc;
        CHECK(rc.w > 0 && !gy__inside(gy__c.ovl[oa].r, rc.x + rc.w - 20, w5_cy(rc)), "B's combo is not clear of A");
        w5_click(rc.x + rc.w - 20, w5_cy(rc));   /* a click on the lower window's combo raises it and opens the list */
        CHECK(gy__c.popup_id != 0 && gy__c.ovl[ob].z > gy__c.ovl[oa].z, "the combo in B did not open (or B not raised)");
        gy_window_raise("A"); w5_run();            /* A on top again; the list stays open over it */
        z0a = gy__c.ovl[oa].z; z0b = gy__c.ovl[ob].z;
        CHECK(z0a > z0b && gy__c.popup_id != 0, "A was not raised over the open list's window");
        n = gy_test_texts(&tx);
        for (k = 0; k < 3 && want < 0; k++) for (i = 0; i < n; i++)
            if (!strcmp(tx[i].s, rows[k]) && w5_layer_of(tx[i].inst) == GY__LAY_POP && gy__inside(gy__c.ovl[oa].r, (int)tx[i].r.x + 6, (int)tx[i].r.y + 4)) {
                cx = (int)tx[i].r.x + 6; cy = (int)tx[i].r.y + 4; want = k; break;
            }
        CHECK(want >= 0, "no row of the list lies over A on the popup layer");
        w5_click(cx, cy);
        CHECK(X5.msel == want && gy__c.ovl[oa].z == z0a && gy__c.ovl[ob].z == z0b, "a pick over A: sel %d (want %d), ranks %d/%d", X5.msel, want, gy__c.ovl[oa].z, gy__c.ovl[ob].z);
    }
    gy_window_raise("B");
    CHECK(gy__c.ovl[ob].z < gy__c.ovl[oa].z, "gy_window_raise outside a frame changed the ranks at once");
    w5_run();
    CHECK(gy__c.ovl[ob].z > gy__c.ovl[oa].z, "gy_window_raise was not applied by the next gy_end");
    X5.w[1].on = 0; X5.in_tile = 1; X5.w[0].r = (gy_rect){ 0, 0, 0, 0 }; w5_frames(3);   /* begun in Preview's code */
    {   gy__ir P = w5_tile_r("Preview"), Rr;
        int i, bad = 0;
        X5.w[0].r = (gy_rect){ (float)(P.x - 100), (float)(P.y + 30), 320, 240 }; w5_frames(2);
        Rr = w5_R("A");
        CHECK(Rr.x < P.x, "the window does not reach out of Preview");
        {   int tile_left = P.x + gy__c.rs.pad - 2 * gy__c.rs.line, card = -1;
            for (i = 0; i < gy__c.ninst; i++) if (w5_layer_of(i) == 1 + gy__c.ovl[w5_o("A")].z) {
                const gy__inst *in = &gy__c.inst[i];
                gy__ir c = gy__c.clips[in->clip];
                if (card < 0 && in->kind == GY__K_BOX && in->x0 == Rr.x && in->y0 == Rr.y && in->x1 == Rr.x + Rr.w && in->col0 == gy_theme_get()->panel) card = i;
                if (in->clip == 0) continue;   /* the shadow */
                if (c.x == tile_left || c.x + c.w > Rr.x + Rr.w || c.x < Rr.x) bad++;
            }
            CHECK(card >= 0 && !memcmp(&gy__c.clips[gy__c.inst[card].clip], &Rr, sizeof Rr), "the window's card is not clipped to the window");
        }
        CHECK(!bad, "%d instances of the window are clipped by the tile it was begun in", bad);
    }
    R = w5_R("A"); (void)R;
    W5_CHECK20();
    LOG("overlap clicks the top one; a click raises and presses; the combo list over both picks and raises nothing; gy_window_raise next frame; a window begun in a tile is not clipped by it; ");
    return 1;
}

/* --- w5_rank_frame -------------------------------------------------------------------------------- */
static struct { int n, step, newk, bad, newret; char names[33][8]; int on[33], open[33]; gy_rect r[33]; } RF;
static int rf_layers_ok(int upto, const unsigned char *snap) {   /* instances before upto keep the layer they were drawn with */
    int i;
    for (i = 0; i < upto && i < gy__c.ninst; i++) if (w5_layer_of(i) != snap[i]) return 0;
    return 1;
}
static int rf_shared(void) {                   /* two used band slots on one layer */
    int i, j;
    for (i = 0; i < GY__OVL; i++) for (j = i + 1; j < GY__OVL; j++)
        if (gy__c.ovl[i].kind == GY__O_WIN && gy__c.ovl[j].kind == GY__O_WIN && gy__c.ovl[i].z >= 0 && gy__c.ovl[i].z == gy__c.ovl[j].z) return 1;
    return 0;
}
static unsigned char rf_snap[8192];
static void rf_take(void) { int i; for (i = 0; i < gy__c.ninst && i < 8192; i++) rf_snap[i] = (unsigned char)w5_layer_of(i); }
static void rf_ui(void) {
    int k, before;
    for (k = 0; k < RF.n; k++) {
        if (!RF.on[k]) continue;
        before = gy__c.ninst; rf_take();
        if (k == RF.newk) { RF.newret = gy_window_begin(RF.names[k], &RF.open[k], &RF.r[k], 0); if (RF.newret) { gy_text("new"); gy_window_end(); } }
        else if (gy_window_begin(RF.names[k], &RF.open[k], &RF.r[k], 0)) { gy_text("%s", RF.names[k]); gy_window_end(); }
        if (!rf_layers_ok(before, rf_snap) || rf_shared()) RF.bad++;
        if (RF.step == 1 && k == 0) { rf_take(); gy_window_raise(RF.names[0]); if (!rf_layers_ok(gy__c.ninst, rf_snap) || rf_shared()) RF.bad++; }
    }
}
static int t_w5_rank_frame(void) {
    int k, o;
    if (!open_at(1540, 950)) return 0;
    memset(&RF, 0, sizeof RF); RF.newk = -1;
    for (k = 0; k < 33; k++) { snprintf(RF.names[k], 8, "W%d", k); RF.open[k] = 1; RF.r[k] = (gy_rect){ (float)(20 + 30 * k), (float)(20 + 20 * k), 300, 200 }; }
    w5_ui = rf_ui;
    RF.n = 3; RF.on[0] = RF.on[1] = 1; w5_frames(2);
    RF.on[2] = 1; RF.step = 1; RF.on[1] = 0;   /* one frame: a new window after others were drawn, a raise of the lowest, one not begun */
    w5_run();
    CHECK(!RF.bad, "%d calls moved the layer of instances already drawn, or two slots shared a layer", RF.bad);
    CHECK(gy__ovl_check() == 0 && gy__c.ovl[w5_o("W0")].z == gy__c.nband - 1 && gy__c.passes > 0, "after gy_end: check %d, W0 rank %d of %d, passes %d",
          gy__ovl_check(), gy__c.ovl[w5_o("W0")].z, gy__c.nband, gy__c.passes);
    RF.step = 0; w5_run();
    {   int i, prev = -1, z0 = 1 + gy__c.ovl[w5_o("W0")].z, bad = 0;   /* the next frame: W0's instances on the top layer */
        for (i = 0; i < gy__c.ninst; i++) { int L = w5_layer_of(i); if (L > prev) prev = L; }
        CHECK(prev == z0, "the top layer drawn is %d, W0's is %d", prev, z0);
        (void)bad;
    }
    gy_shutdown();                             /* free then create: five windows, rank 1 not begun, a new one */
    if (!open_at(1540, 950)) return 0;
    memset(RF.on, 0, sizeof RF.on); RF.bad = 0; RF.n = 6;
    for (k = 0; k < 5; k++) RF.on[k] = 1;
    w5_frames(2);
    o = w5_o("W1"); CHECK(o >= 0 && gy__c.ovl[o].z == 1, "W1 has rank %d", o >= 0 ? gy__c.ovl[o].z : -1);
    RF.on[1] = 0; RF.on[5] = 1;
    gy_begin(); rf_ui();
    o = w5_o("W5");
    CHECK(o >= 0 && gy__c.ovl[o].z == 5, "a new window after a freed rank took rank %d, want 5 (ztop)", o >= 0 ? gy__c.ovl[o].z : -1);
    gy_end();
    W5_CHECK20();
    gy_shutdown();                             /* 32 windows, one closed below the top, a new one: pending */
    if (!open_at(1540, 950)) return 0;
    memset(RF.on, 0, sizeof RF.on); RF.n = 33;
    for (k = 0; k < 32; k++) RF.on[k] = 1;
    w5_frames(2);
    CHECK(gy__c.nband == 32 && gy__c.ztop == 32, "32 windows: nband %d", gy__c.nband);
    RF.open[3] = 0; RF.on[32] = 1; RF.newk = 32;
    {   int ninst0;
        gy_begin(); gy__set_error("", NULL); gy__c.error[0] = 0; rf_ui();
        o = w5_o("W32");
        ninst0 = gy__c.ninst;
        CHECK(RF.newret == 0 && o >= 0 && gy__c.ovl[o].z == -1 && !gy_last_error()[0], "the 33rd begin: %d, rank %d, error \"%s\"", RF.newret, o >= 0 ? gy__c.ovl[o].z : -9, gy_last_error());
        {   int i, blk = 0; for (i = 0; i < gy__c.nblock_cur; i++) blk |= gy__c.block_own_cur[i] == o; CHECK(!blk, "the pending window added a block"); }
        (void)ninst0;
        gy_end();
    }
    CHECK(gy__c.ovl[o].z == 31 && gy__ovl_check() == 0, "after gy_end the pending window has rank %d (check %d)", gy__c.ovl[o].z, gy__ovl_check());
    w5_run();
    CHECK(RF.newret == 1, "the next frame did not draw it");
    W5_CHECK20();
    LOG("drawn layers never move mid-frame; free then create takes ztop; the 33rd is pending, ranked 31 at gy_end, drawn next frame; ");
    return 1;
}

/* --- w5_cover_hit --------------------------------------------------------------------------------- */
static int t_w5_cover_hit(void) {
    gy__ir P, L, R;
    char a[1024], b[1024];
    int tf, i, inl = 0, inr = 0, tips = 0;
    if (!w5_open()) return 0;
    P = w5_tile_r("Preview");
    X5.w[0].r = (gy_rect){ (float)(X5.under_r[0].x + X5.under_r[0].w / 2), (float)P.y, (float)(P.x + P.w - X5.under_r[0].x), 200 };
    w5_frames(3);
    R = w5_R("Find");
    CHECK(R.x < X5.under_r[0].x + X5.under_r[0].w && R.x + R.w >= X5.under_r[1].x + X5.under_r[1].w, "the window does not cover Under R and half of Under L");
    tf = gy__c.tfocus;
    w5_click(R.x + R.w - 30, R.y + R.h - 30);   /* a press on the window */
    CHECK(gy__c.ofocus == w5_o("Find") && gy__c.tfocus == tf, "a press on the window: ofocus %d, tfocus %d (was %d)", gy__c.ofocus, gy__c.tfocus, tf);
    for (i = 0; i < gy__c.nkf; i++) { inl |= gy__c.kf[i] == X5.under_id[0]; inr |= gy__c.kf[i] == X5.under_id[1]; }
    CHECK(inl && !inr, "the Tab walk: Under L (partly covered) %d, Under R (wholly) %d", inl, inr);
    gy_tiles_save(a, sizeof a);
    L = w5_tile_r("Log");                      /* a tab dragged over the window: no target */
    w5_move(L.x + 30, L.y + 10); w5_down(); w5_move(L.x + 60, L.y + 30); w5_move(R.x + R.w / 2, R.y + R.h / 2); w5_move(R.x + R.w / 2 + 2, R.y + R.h / 2);
    for (i = 0; i < gy__c.ninst; i++) tips += w5_layer_of(i) == GY__LAY_TIP;
    w5_up(); gy_tiles_save(b, sizeof b);
    CHECK(!strcmp(a, b) && tips == 0, "a tab released over the window: line changed %d, %d tint instances", strcmp(a, b) != 0, tips);
    w5_move(L.x + 30, L.y + 10); w5_down(); w5_move(L.x + 60, L.y + 30); w5_move(P.x + 40, P.y + P.h - 40); w5_move(P.x + 42, P.y + P.h - 40);
    tips = 0; for (i = 0; i < gy__c.ninst; i++) tips += w5_layer_of(i) == GY__LAY_TIP;
    w5_up(); gy_tiles_save(b, sizeof b);
    CHECK(strcmp(a, b) && tips > 0, "dropped on a free part of Preview: line changed %d, tint %d", strcmp(a, b) != 0, tips);
#ifdef GUICY_TILING_FULL
    gy_input_mouse(R.x + 20, R.y + R.h - 20); gy_begin(); i = gy__upop(); gy_end();
    CHECK(i == 0, "gy__upop counts a window as a popup");
#endif
    X5.w[0].on = 0; w5_frames(3);              /* no window: the slow branch and the cover rule never run */
    gy__c.t_hit_slow = gy__c.t_cover = 0;
    w5_move(300, 300); w5_move(310, 305);
    CHECK(gy__c.t_hit_slow == 0 && gy__c.t_cover == 0, "with no window: %d slow hit tests, %d cover loops", gy__c.t_hit_slow, gy__c.t_cover);
    LOG("the window takes the press, the drop, the Tab stop under it; no window: 0 slow hit tests; ");
    return 1;
}

/* --- w5_keys -------------------------------------------------------------------------------------- */
static int t_w5_keys(void) {
    int oa, ob, tf, z;
    char k[512];
    if (!w5_open()) return 0;
    X5.w[0].first_button = 1; X5.w[1].on = 1; X5.w[1].first_button = 1; w5_frames(3);
    oa = w5_o("Find"); ob = w5_o("Note");
    CHECK(gy__c.ovl[ob].z > gy__c.ovl[oa].z, "Note is not on top");
    w5_key(GY_MOD_ALT, GY_KEY_F3);
    CHECK(gy__c.ofocus == ob && gy__c.kfocus == X5.w[1].id_first && gy__c.kvis, "Alt+F3: ofocus %d (Note %d), kfocus %x (want %x), kvis %d", gy__c.ofocus, ob, gy__c.kfocus, X5.w[1].id_first, gy__c.kvis);
    w5_key(GY_MOD_ALT, GY_KEY_F3);
    CHECK(gy__c.ofocus == oa && gy__c.kfocus == X5.w[0].id_first && gy__c.ovl[oa].z > gy__c.ovl[ob].z, "Alt+F3 again: ofocus %d (Find %d), Find raised %d", gy__c.ofocus, oa, gy__c.ovl[oa].z > gy__c.ovl[ob].z);
    w5_key(GY_MOD_ALT, GY_KEY_F3);
    CHECK(gy__c.ofocus == -1, "Alt+F3 a third time: ofocus %d, want the layout", gy__c.ofocus);
    w5_key(GY_MOD_ALT, GY_KEY_F3);
    CHECK(gy__c.ofocus == oa, "Alt+F3 from the layout: %d, want the top (Find)", gy__c.ofocus);
    {   gy_rect r0 = X5.w[0].r;
        w5_tkey(GY__TA_SWAP_R); w5_tkey(GY__TA_SWAP_R); w5_tkey(GY__TA_SWAP_R);
        CHECK(X5.w[0].r.x == r0.x + 48 && X5.w[0].r.y == r0.y, "swap_right x3: %.1f, want %.1f", (double)X5.w[0].r.x, (double)(r0.x + 48));
        w5_tkey(GY__TA_GROW);
        CHECK(X5.w[0].r.w == r0.w + 16 && X5.w[0].r.h == r0.h + 16, "grow: %.1f x %.1f", (double)X5.w[0].r.w, (double)X5.w[0].r.h);
    }
    z = gy__c.tzoom;
    CHECK(w5_tkey(GY__TA_ZOOM) == 1 && gy__c.tzoom == z && X5.key_zoom == 0, "zoom with a window focused: tzoom %d (was %d), app saw it %d", gy__c.tzoom, z, X5.key_zoom);
    tf = gy__c.tfocus;
    w5_tkey(GY__TA_FOCUS_R);
    CHECK(gy__c.ofocus == -1 && gy__c.tfocus != tf, "focus_right: ofocus %d, tfocus %d (was %d)", gy__c.ofocus, gy__c.tfocus, tf);
    CHECK(gy_tile_keys_load("window_focus=Ctrl+F3;"), "rebinding window_focus");
    w5_key(GY_MOD_CTRL, GY_KEY_F3);
    CHECK(gy__c.ofocus >= 0, "Ctrl+F3 did not step the focus");
    w5_key(GY_MOD_CTRL, GY_KEY_F3); w5_key(GY_MOD_CTRL, GY_KEY_F3);
    CHECK(gy__c.ofocus == -1, "Ctrl+F3 x3: %d", gy__c.ofocus);
    CHECK(w5_sees(GY_MOD_ALT, GY_KEY_F3) && gy__c.ofocus == -1, "Alt+F3 did not reach the app after the rebind");
    gy_tile_keys_save(k, sizeof k);
    CHECK(strstr(k, "window_focus=Ctrl+F3;") != NULL, "the save: %s", k);
    W5_CHECK20();
    LOG("Alt+F3: Note, Find, the layout; +48 / +16 by keys; zoom eaten; focus_right back to the tree; Ctrl+F3 rebinds; ");
    return 1;
}

/* --- w5_modal ------------------------------------------------------------------------------------- */
static struct { float sl, num, kn; int f0_y; gy_textdoc doc; char tb[256]; } MB;
static void mb_bg(void) {                      /* every wheel site under the modal */
    if (gy_tile("Picker")) {
        gy_scroll_begin("mb_reg", 200);
        MB.f0_y = gy__c.lay[gy__c.nlay - 1].cur_y;
        gy_slider("Slider##mb", &MB.sl, 0, 1);
        gy_number("Number##mb", &MB.num, 1, 0, 100);
        gy_knob("Knob##mb", &MB.kn, 0, 1, 0.5f, "%.2f");
        gy_textbox("Text##mb", &MB.doc, 60, 0);
        { int i; for (i = 0; i < 20; i++) gy_text("Row %d", i); }
        gy_scroll_end();
    }
}
static void mb_ui(void) { mb_bg(); X5.ntiles = 0; w5_modal_ui(); }
static int t_w5_modal(void) {
    int n0, kf0, kv0, i;
    gy__ir P;
    if (!w5_open()) return 0;
    X5.w[0].on = 0; X5.modal_on = 1; X5.ok_closes = 0;
    w5_frames(2);
    kf0 = (int)gy__c.kfocus; kv0 = gy__c.kvis;
    X5.mopen_now = 1; w5_frames(3);
    CHECK(gy__c.nmodal == 1 && X5.mret == 1, "the modal did not open");
    CHECK(gy__c.focus == X5.id_me && gy__c.kfocus == X5.id_me && gy__c.kvis, "the edit does not have the focus on open");
    P = w5_tile_r("Picker");
    w5_click(P.x + 40, P.y + gy__c.rs.title + gy__c.rs.row_h + 10);   /* Picker's button */
    w5_click(w5_tile_r("Log").x + 30, w5_tile_r("Log").y + gy__c.rs.title + gy__c.rs.row_h + 10);
    CHECK(X5.tb[0] == 0 && X5.tb[2] == 0, "clicks under the modal counted: %d, %d", X5.tb[0], X5.tb[2]);
    {   char a[1024], b[1024];
        gy_tiles_save(a, sizeof a);
        CHECK(w5_key(GY_MOD_ALT, GY_KEY_LEFT) == 1 && w5_key(GY_MOD_ALT, GY_KEY_F3) == 1, "Alt+Left / Alt+F3 under the modal were not eaten");
        gy_tiles_save(b, sizeof b);
        CHECK(!strcmp(a, b) && gy__c.ofocus == -1, "Alt+Left / Alt+F3 acted under the modal");
        X5.mkeys = GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT); X5.mkp = 0;
        w5_key(GY_MOD_ALT, GY_KEY_LEFT);
        CHECK(!X5.mkp, "gy_key_pressed in the modal saw a tile key");
        gy__c.focus = 0; gy__c.kfocus = 0; gy__c.kvis = 0; w5_run();   /* the same with no widget focused */
        X5.mkp = 0; w5_key(GY_MOD_ALT, GY_KEY_LEFT); w5_key(GY_MOD_ALT, GY_KEY_F3);
        gy_tiles_save(b, sizeof b);
        CHECK(!X5.mkp && !strcmp(a, b) && gy__c.ofocus == -1, "with nothing focused a tile key acted or reached the modal");
        X5.mkeys = 0;
    }
    gy__c.kfocus = X5.id_me; gy__c.kvis = 1; w5_run();   /* the edit again (its take-back) */
    {   char keep[64]; strcpy(keep, X5.medit);
        X5.key_d = 0; X5.mkeys = 'D'; X5.mkp = 0;
        CHECK(!w5_sees(0, 'D') && !X5.mkp && X5.key_d == 0, "D with the edit typing: the app %d, the modal %d", X5.key_d, X5.mkp);
        strcpy(X5.medit, keep);
    }
    w5_key(0, GY_KEY_TAB);                     /* Tab to Cancel: D now reaches gy_key_pressed inside the modal */
    CHECK(gy__c.kfocus == X5.id_mc && gy__c.focus == 0, "Tab did not reach Cancel (%x, focus %x)", gy__c.kfocus, gy__c.focus);
    X5.mkp = 0; X5.key_d = 0; X5.mkeys = 'D';
    w5_key(0, 'D');
    CHECK(X5.mkp == 1 && X5.key_d == 0, "D with Cancel focused: inside %d, outside %d", X5.mkp, X5.key_d);
    X5.mkeys = 0;
    n0 = gy__c.nkf;
    CHECK(n0 == 3, "the Tab walk under the modal has %d stops, want 3", n0);
    w5_key(0, GY_KEY_TAB); w5_key(0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == X5.id_me, "three Tabs did not wrap to the edit");
    X5.medit[0] = 0; w5_type("abc");
    CHECK(!strcmp(X5.medit, "abc"), "the edit took \"%s\"", X5.medit);
    X5.medit_ret = 0;
    w5_key(0, GY_KEY_ENTER); w5_run();         /* Enter in the edit: OK once, the edit keeps the focus */
    CHECK(X5.mok == 1 && (X5.medit_ret & GY_EDIT_ENTER) && gy__c.focus == X5.id_me, "Enter in the edit: OK %d, ENTER %d, focus %d", X5.mok, (X5.medit_ret & GY_EDIT_ENTER) != 0, gy__c.focus == X5.id_me);
    w5_key(0, GY_KEY_ESC);                     /* one Esc closes it */
    CHECK(gy__c.nmodal == 0 && gy__c.focus == 0, "one Esc in the edit: %d open, focus %x", gy__c.nmodal, gy__c.focus);
    CHECK((int)gy__c.kfocus == kf0 && gy__c.kvis == kv0, "the focus from before the open is not back");
    CHECK(w5_sees(0, 'D') && w5_tkey(GY__TA_FOCUS_R) == 1, "after Esc the app's keys and the tile keys are dead");
    X5.msearch = 1; X5.mopen_now = 1; w5_frames(3);   /* a search field with text: Esc empties, then closes */
    strcpy(X5.medit, "abc"); w5_run();
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 1 && !X5.medit[0], "the first Esc in a search field: %d open, text \"%s\"", gy__c.nmodal, X5.medit);
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 0, "the second Esc did not close it");
    X5.msearch = 0;
    X5.mok = X5.mcancel = 0; X5.mopen_now = 1; w5_frames(3);   /* a focused button keeps Enter */
    w5_key(0, GY_KEY_TAB);
    w5_key(0, GY_KEY_ENTER); w5_run();
    CHECK(X5.mcancel == 1 && X5.mok == 0, "Enter on Cancel: Cancel %d, OK %d", X5.mcancel, X5.mok);
    X5.mok = 0; X5.mopen_now = 1; w5_frames(3);   /* the typing focus cleared by code */
    gy__c.focus = 0; w5_run();
    CHECK(gy__c.focus == X5.id_me, "the edit did not take the typing focus back");
    w5_key(0, GY_KEY_ENTER); w5_run();
    CHECK(X5.mok == 1, "Enter after the take-back: OK %d", X5.mok);
    w5_key(0, GY_KEY_ESC); CHECK(gy__c.nmodal == 0, "Esc after the take-back did not close it");
    X5.mok = 0; X5.mopen_now = 1; w5_frames(3);   /* a click on empty modal space */
    {   int o = w5_mo("del"); gy__ir r = gy__c.ovl[o].r;
        w5_click(r.x + r.w - 8, r.y + r.h - 4);
        w5_key(0, GY_KEY_ENTER); w5_run();
        CHECK(X5.mok == 1, "Enter after a click on empty space: OK %d", X5.mok);
        w5_key(0, GY_KEY_ESC); CHECK(gy__c.nmodal == 0, "Esc after a click on empty space did not close it");
    }
    X5.mok = 0; X5.mopen_now = 1; w5_frames(3);   /* nothing focused */
    gy__c.kfocus = 0; gy__c.kvis = 0; gy__c.focus = 0;
    w5_key(0, GY_KEY_ENTER); w5_run();
    CHECK(X5.mok == 1, "Enter with nothing focused: OK %d", X5.mok);
    w5_key(0, GY_KEY_ESC); CHECK(gy__c.nmodal == 0, "Esc with nothing focused did not close it");
    X5.mok = 0; X5.mnum = 1; X5.mopen_now = 1; w5_frames(3);   /* a number box being typed in */
    w5_key(0, GY_KEY_TAB);                     /* the number box */
    w5_key(0, GY_KEY_ENTER);                   /* typing */
    for (i = 0; i < 8; i++) w5_key(0, GY_KEY_BACK);
    w5_type("42");
    w5_key(0, GY_KEY_ENTER);
    CHECK(X5.mnumv == 42 && X5.mok == 0, "Enter in the number box: value %f, OK %d", (double)X5.mnumv, X5.mok);
    w5_key(0, GY_KEY_ENTER); w5_type("7");
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 1, "Esc in the number box closed the modal");
    X5.mnum = 0; gy_modal_close(); w5_frames(2);
    X5.mok = 0; X5.mtext = 1; X5.mopen_now = 1; w5_frames(3);   /* W3's text box in the modal */
    w5_click(X5.rmx.x + 20, X5.rmx.y + 10);
    {   int len0 = X5.mdoc.len;
        w5_key(0, GY_KEY_ENTER); w5_run();
        CHECK(X5.mdoc.len == len0 + 1 && X5.mok == 0, "Enter in the text box: len %d (was %d), OK %d", X5.mdoc.len, len0, X5.mok);
    }
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 0, "Esc in the text box did not close the modal");
    X5.mtext = 0;
    X5.mok = 0; X5.mopen_now = 1; w5_frames(3);   /* Enter -> OK -> gy_modal_close: the keys come back */
    X5.ok_closes = 1;
    w5_key(0, GY_KEY_ENTER); w5_run();
    CHECK(X5.mok == 1 && gy__c.nmodal == 0 && gy__c.focus == 0, "Enter -> OK -> close: OK %d, open %d, focus %x", X5.mok, gy__c.nmodal, gy__c.focus);
    CHECK(w5_sees(0, 'D'), "after OK the app's D is dead");
    {   char a[1024], b[1024]; gy_tiles_save(a, sizeof a); X5.alt_right = 0; w5_key(GY_MOD_ALT, GY_KEY_RIGHT); w5_key(GY_MOD_ALT, GY_KEY_LEFT); gy_tiles_save(b, sizeof b);
        CHECK(X5.alt_right == 0, "Alt+Right reached the app instead of the tiles"); (void)a; (void)b; }
    gy_shutdown();                             /* the wheel at every site, Ctrl+wheel */
    w5_reset(); memset(&MB, 0, sizeof MB); MB.sl = 0.5f; MB.num = 10; MB.kn = 0.5f;
    MB.doc.buf = MB.tb; MB.doc.cap = sizeof MB.tb;
    if (!open_at(1000, 700)) return 0;
    gy_textdoc_set(&MB.doc, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12");
    X5.mdoc.buf = X5.mtb; X5.mdoc.cap = sizeof X5.mtb;
    w5_ui = mb_ui; gy_input_mouse(-100, -100); w5_frames(3);
    X5.mopen_now = 1; w5_frames(3);
    {   float z0 = gy_zoom();
        int y0 = MB.f0_y, sites[5] = { 0, 1, 2, 3, 6 }, s;
        for (s = 0; s < 5; s++) {
            int y = gy__c.rs.pad + gy__c.rs.title + gy__c.rs.pad / 2 + sites[s] * (gy__c.rs.row_h + gy__c.rs.gap) + 8;
            w5_wheel(60, y, -1); w5_wheel(60, y, 1);
        }
        CHECK(MB.sl == 0.5f && MB.num == 10 && MB.kn == 0.5f && MB.f0_y == y0, "the wheel under the modal: slider %f, number %f, knob %f, region %d (was %d)",
              (double)MB.sl, (double)MB.num, (double)MB.kn, MB.f0_y, y0);
        gy_input_key(GY_KEY_CTRL, 1); w5_wheel(60, 200, 1); gy_input_key(GY_KEY_CTRL, 0); w5_run();
        CHECK(gy_zoom() > z0, "Ctrl+wheel under the modal did not zoom");
        gy_zoom_set(1); w5_frames(2);
    }
    gy_shutdown();
    if (!w5_open()) return 0;                  /* the picture: the scrim over the tiles */
    X5.w[0].on = 0; X5.modal_on = 1; X5.mopen_now = 1; w5_frames(4);
    LOG("nothing under it takes the mouse, a key or the wheel; Tab stays in its 3 widgets; Enter / Esc rules for the edit, a search field, a button, a number box, the text box; the keys come back; ");
    return 1;
}

/* --- w5_modal_midframe ---------------------------------------------------------------------------- */
static struct { int stage, hovered, later_hot, last_x, begin_first, opened, never; uint32_t opener; gy__ir rk; } MM;
static void mm_ui(void) {
    if (MM.begin_first) { X5.mret = gy_modal_begin("del", "Delete?", 0, 0); if (X5.mret) { gy_text("body"); if (gy_button("OK##mm")) gy_modal_close(); gy_modal_end(); } }
    if (gy_button("Opener")) { if (!MM.never) MM.opened++; gy_modal_open("del"); X5.kgate_after_open = gy__c.kgate; }
    MM.opener = gy__c.last_id;
    if (gy_button("Later 1")) MM.later_hot += 100;
    if (gy_button("Later 2")) MM.later_hot += 100;
    MM.rk = gy__c.last;
    MM.hovered = gy_hovered();
    if (gy_button_key("Later 3", 'X')) MM.last_x++;
    if (!MM.begin_first && !MM.never) w5_modal_ui();
}
static int t_w5_modal_midframe(void) {
    int o;
    w5_reset();
    if (!open_at(800, 600)) return 0;
    memset(&MM, 0, sizeof MM);
    w5_ui = mm_ui; gy_input_mouse(-100, -100); w5_frames(3);
    w5_key(0, GY_KEY_TAB);                     /* the opener has the key focus */
    CHECK(gy__c.kfocus == MM.opener, "Tab did not reach the opener");
    gy_input_mouse(w5_cx(MM.rk), w5_cy(MM.rk)); w5_run();   /* the mouse on Later 2 */
    CHECK(MM.hovered, "Later 2 is not hovered before the open");
    gy_input_key(GY_KEY_ENTER, 1); gy_input_key('X', 1); w5_run();   /* Enter opens the modal; X is queued for Later 3 */
    CHECK(MM.opened == 1 && X5.kgate_after_open == GY__LAY_MODAL, "the opener: %d, kgate after the open %d", MM.opened, X5.kgate_after_open);
    CHECK(!MM.hovered && MM.last_x == 0, "after the open in the same frame: hover %d, X fired %d (the key went to the modal's edit: %d)", MM.hovered, MM.last_x, gy__test_key_used('X', 0));
    gy_input_key(GY_KEY_ENTER, 0); gy_input_key('X', 0); w5_run();
    w5_click(w5_cx(MM.rk), w5_cy(MM.rk));
    CHECK(MM.later_hot == 0, "a click under the modal counted");
    CHECK(gy__c.kfocus == X5.id_me && gy__c.nkf == 3, "the next frames: kfocus %x (edit %x), %d Tab stops", gy__c.kfocus, X5.id_me, gy__c.nkf);
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 0, "Esc did not close it");
    MM.begin_first = 1; w5_frames(2);          /* begin before open in one frame */
    CHECK(X5.mret == 0, "begin with no modal: %d", X5.mret);
    w5_click(60, 30);                          /* the opener's place (its first row) */
    {   gy__ir r = { 0, 0, 0, 0 }; (void)r; }
    o = w5_mo("del");
    CHECK(gy__c.nmodal == 1 && o >= 0, "begin first, open later: the modal did not survive the frame (%d)", gy__c.nmodal);
    w5_run();
    CHECK(X5.mret == 1, "the next frame's begin returned %d", X5.mret);
    gy_modal_close(); w5_frames(2);
    MM.begin_first = 0; MM.never = 1;          /* opened and never begun */
    {   uint32_t kf = gy__c.kfocus;
        gy__c.kfocus = MM.opener; gy__c.kvis = 1; kf = gy__c.kfocus;
        gy_input_key(GY_KEY_ENTER, 1); w5_run(); gy_input_key(GY_KEY_ENTER, 0);
        CHECK(gy__c.nmodal == 1, "opened, not begun: closed at once (%d)", gy__c.nmodal);
        w5_run();
        CHECK(gy__c.nmodal == 0 && w5_mo("del") < 0 && gy__c.kgate == 0 && gy__c.kfocus == kf, "the next frame: %d open, slot %d, kgate %d, kfocus back %d",
              gy__c.nmodal, w5_mo("del"), gy__c.kgate, gy__c.kfocus == kf);
    }
    W5_CHECK20();
    LOG("the gate holds from the open (hover, a queued key); begin before open lives; open never begun goes after one frame; ");
    return 1;
}

/* --- w5_modal_nested ------------------------------------------------------------------------------ */
static struct { int open_b, on[3], clicks_a, sel, combo, wbg, wclicks, win_in; uint32_t kfa, kfb; gy_rect wr; } MN;
static void mn_ui(void) {
    static const char *const ids[3] = { "A", "B", "C" };
    int i;
    if (gy_button("Back##mn")) MN.clicks_a += 1000;
    if (MN.wbg && gy_window_begin("Find", NULL, &MN.wr, 0)) { if (gy_button("In find")) MN.wclicks++; gy_window_end(); }
    for (i = 0; i < 3; i++) {
        if (!MN.on[i]) continue;
        if (gy_modal_begin(ids[i], ids[i], 300, i == 0 && MN.on[2] == 2 ? GY_LOCK_CLOSE : 0)) {
            if (gy_button("Press")) { if (i == 0) MN.clicks_a++; }
            if (i == 0 && MN.open_b) { MN.open_b = 0; gy_modal_open("B"); }
            if (MN.combo && i == gy__c.nmodal - 1) gy_combo("Kind##mn", &MN.sel, "x\0y\0z\0");
            if (MN.win_in) { gy_rect r = { 10, 10, 200, 100 }; MN.win_in = gy_window_begin("Inner", NULL, &r, 0) ? 2 : 3; if (MN.win_in == 2) gy_window_end(); }
            gy_modal_end();
        }
    }
}
static int t_w5_modal_nested(void) {
    int o;
    gy__ir r;
    if (!open_at(900, 600)) return 0;
    memset(&MN, 0, sizeof MN);
    w5_ui = mn_ui; gy_input_mouse(-100, -100); w5_frames(2);
    gy__c.kfocus = 0x1111; gy__c.kvis = 1;
    gy_modal_open("A"); MN.on[0] = 1; w5_frames(3);
    MN.kfa = gy__c.kfocus;
    MN.on[1] = 1; MN.open_b = 1; w5_frames(3);   /* a confirm from inside the first */
    CHECK(gy__c.nmodal == 2, "the confirm did not open (%d)", gy__c.nmodal);
    r = gy__c.ovl[w5_mo("A")].body;
    w5_click(r.x + 10, r.y + 6);
    CHECK(MN.clicks_a == 0, "the first modal's button took a click under the confirm");
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 1 && gy__c.modal[0] == gy__hash("A", 0x0E1Au), "Esc closed %d modals", 2 - gy__c.nmodal);
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 0 && gy__c.kfocus == 0x1111, "the second Esc: %d open, kfocus %x", gy__c.nmodal, gy__c.kfocus);
    gy__c.kfocus = 0x2222; gy__c.kvis = 1;     /* A, B, C; B not begun */
    gy_modal_open("A"); MN.on[0] = 1; w5_frames(2); gy__c.kfocus = 0x3333;
    gy_modal_open("B"); MN.on[1] = 1; w5_frames(2); gy__c.kfocus = 0x4444;
    gy_modal_open("C"); MN.on[2] = 1; w5_frames(2);
    CHECK(gy__c.nmodal == 3, "three modals: %d", gy__c.nmodal);
    MN.on[1] = 0; w5_run();
    o = w5_mo("C");
    CHECK(gy__c.nmodal == 2 && gy__c.modal[1] == gy__hash("C", 0x0E1Au) && gy__c.ovl[o].z == 1 && gy__c.kgate == GY__LAY_MODAL + 1, "B not begun: %d open, C rank %d, kgate %d",
          gy__c.nmodal, gy__c.ovl[o].z, gy__c.kgate);
    W5_CHECK20();
    w5_run();
    {   int i, ok = 0; for (i = 0; i < gy__c.ninst; i++) ok |= w5_layer_of(i) == GY__LAY_MODAL + 1; CHECK(ok, "C draws nothing on GY__LAY_MODAL + 1"); }
    gy_modal_close(); w5_run();
    CHECK(gy__c.kfocus == 0x3333, "closing C gave back %x, want the focus from before B opened (3333)", gy__c.kfocus);
    gy_modal_close(); w5_run();
    CHECK(gy__c.kfocus == 0x2222, "closing A gave back %x, want 2222", gy__c.kfocus);
    MN.on[0] = MN.on[1] = MN.on[2] = 0;
    gy__c.kfocus = 0x5555;                     /* A and B both not begun in one frame */
    gy_modal_open("A"); MN.on[0] = 1; w5_frames(2); gy__c.kfocus = 0x6666;
    gy_modal_open("B"); MN.on[1] = 1; w5_frames(2); gy__c.kfocus = 0x7777;
    gy_modal_open("C"); MN.on[2] = 1; w5_frames(2);
    MN.on[0] = MN.on[1] = 0; w5_run();
    CHECK(gy__c.nmodal == 1 && gy__c.ovl[w5_mo("C")].z == 0 && gy__c.kgate == GY__LAY_MODAL, "A and B not begun: %d open", gy__c.nmodal);
    W5_CHECK20();
    gy_modal_close(); w5_run();
    CHECK(gy__c.kfocus == 0x5555, "closing C gave back %x, want 5555", gy__c.kfocus);
    MN.on[2] = 0;
    gy_modal_open("A"); MN.on[0] = 1; MN.combo = 1; w5_frames(3);   /* a combo in the top modal */
    {   const gy_test_text *tx; int n = gy_test_texts(&tx), i, cx = -1, cy = -1;
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "x")) { cx = (int)tx[i].r.x + 4; cy = (int)tx[i].r.y + 4; }
        CHECK(cx >= 0, "no combo in the modal");
        w5_click(cx, cy);
        n = gy_test_texts(&tx);
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "z")) { cx = (int)tx[i].r.x + 4; cy = (int)tx[i].r.y + 4; CHECK(w5_layer_of(tx[i].inst) == GY__LAY_POP, "the list is on layer %d", w5_layer_of(tx[i].inst)); }
        w5_click(cx, cy);
        CHECK(MN.sel == 2, "the combo in the modal picked %d", MN.sel);
    }
    MN.combo = 0;
    gy_modal_close(); w5_run();
    MN.on[2] = 2; gy_modal_open("A"); w5_frames(2);   /* GY_LOCK_CLOSE (on A while on[2] == 2) */
    gy__c.lock_msg[0] = 0;
    w5_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 1 && !strcmp(gy__c.lock_msg, "Locked: A"), "LOCK_CLOSE: Esc: %d open, note \"%s\"", gy__c.nmodal, gy__c.lock_msg);
    r = gy__c.ovl[w5_mo("A")].r;
    w5_click(r.x + r.w - gy__c.rs.title / 2, r.y + gy__c.rs.title / 2);
    CHECK(gy__c.nmodal == 1, "LOCK_CLOSE: the close corner closed it");
    gy_modal_close(); w5_run();
    CHECK(gy__c.nmodal == 0, "gy_modal_close did not close a LOCK_CLOSE modal");
    MN.on[2] = 0;
    MN.wbg = 1; MN.wr = (gy_rect){ 20, 60, 300, 200 }; w5_frames(2);   /* a window raised mid-frame, then a modal */
    gy_begin(); w5_ui(); gy_window_raise("Find"); gy_modal_open("A"); gy_end();
    w5_frames(2);
    {   int L = GY__LAY_MODAL + gy__c.ovl[w5_mo("A")].z, Lw = 1 + gy__c.ovl[w5_o("Find")].z; CHECK(L > Lw && gy__c.kgate == L, "the modal %d is not above the window %d", L, Lw); }
    MN.win_in = 1; w5_run();                   /* a window inside a modal */
    CHECK(MN.win_in == 3 && strstr(gy_last_error(), "inside a modal") && w5_o("Inner") < 0, "a window inside a modal: %d, error \"%s\"", MN.win_in, gy_last_error());
    MN.win_in = 0;
    r = w5_R("Find");                          /* the window outside, under the scrim */
    w5_click(r.x + 30, r.y + gy__c.rs.title + 14);
    CHECK(MN.wclicks == 0, "a click on a window under the modal counted");
    {   int i, has = 0; for (i = 0; i < gy__c.ninst; i++) has |= w5_layer_of(i) == 1 + gy__c.ovl[w5_o("Find")].z; CHECK(has, "the window under the modal is not drawn"); }
    gy_modal_close(); w5_run();
    W5_CHECK20();
    LOG("a confirm over a dialog; non-top modals not begun compact the stack and the focus records; a combo in the top modal; LOCK_CLOSE; a window inside a modal refused; ");
    return 1;
}

/* --- w5_modal_cancels ----------------------------------------------------------------------------- */
static struct { float sl, kn, pos; int rep; char f[64]; int split; gy_textdoc doc; char tb[256]; int combo; gy__ir rs, rk, rr, rt, rf, rsp, rc; } MCX;
static void mx_ui(void) {
    static const float half[2] = { 0.5f, -1 };
    if (gy_tile("Picker")) {
        gy_split("mx", GY_H, &MCX.pos, 300);
        gy_slider("S##mx", &MCX.sl, 0, 1); MCX.rs = gy__c.last;
        gy_knob("K##mx", &MCX.kn, 0, 1, 0.5f, "%.2f"); MCX.rk = gy__c.last;
        MCX.rep += gy_button_repeat("R##mx"); MCX.rr = gy__c.last;
        gy_pane();
        gy_textbox("T##mx", &MCX.doc, 80, 0); MCX.rt = gy__c.last;
        gy_field("F##mx", MCX.f, 64, GY_FIELD_MENU, NULL); MCX.rf = gy__c.last;
        gy_row(2, half);
        gy_button_split("Sp##mx", &MCX.split, "a\0b\0"); MCX.rsp = gy__c.last;
        gy_combo("C##mx", &MCX.combo, "p\0q\0"); MCX.rc = gy__c.last;
        gy_row(0, NULL);
        gy_split_end();
    }
    if (gy_tile("Log")) gy_text("Log");
    w5_win_ui(0);
    w5_modal_ui();
}
static int mx_start(int x, int y) { gy_input_mouse(x, y); w5_run(); gy_input_button(0, 1); w5_run(); return 1; }
static int mx_open_then_move(int x, int y) { X5.mopen_now = 1; w5_run(); gy_input_mouse(x, y); w5_run(); gy_input_mouse(x + 7, y + 5); w5_run(); return gy__c.active == 0; }
static void mx_finish(void) { gy_input_button(0, 0); w5_run(); gy_modal_close(); w5_frames(2); }
static int t_w5_modal_cancels(void) {
    char a[1024], b[1024];
    float v;
    int n;
    gy__ir L, R;
    w5_reset(); X5.w[0].r = (gy_rect){ 700, 400, 320, 240 };
    memset(&MCX, 0, sizeof MCX); MCX.sl = 0.5f; MCX.kn = 0.5f; MCX.pos = 300; strcpy(MCX.f, "abc");
    MCX.doc.buf = MCX.tb; MCX.doc.cap = sizeof MCX.tb;
    if (!open_at(1200, 800)) return 0;
    gy_textdoc_set(&MCX.doc, "some words in a box");
    X5.mdoc.buf = X5.mtb; X5.mdoc.cap = sizeof X5.mtb;
    w5_ui = mx_ui; gy_input_mouse(-100, -100); w5_frames(3);
    L = w5_tile_r("Picker");                   /* the tile divider (Picker | Log) */
    gy_tiles_save(a, sizeof a);
    mx_start(L.x + L.w + gy__c.rs.split / 2, L.y + L.h / 2);
    CHECK(mx_open_then_move(L.x + L.w - 60, L.y + L.h / 2), "divider: active after the open");
    mx_finish(); gy_tiles_save(b, sizeof b);
    CHECK(!strcmp(a, b), "a divider drag went on under the modal");
    mx_start(L.x + 40, L.y + 10);              /* the title drag */
    gy_input_mouse(L.x + 60, L.y + 30); w5_run();
    CHECK(gy__c.td.tile >= 0 && gy__c.td.on, "the title drag did not start (td.tile %d, td.on %d)", gy__c.td.tile, gy__c.td.on);
    X5.mopen_now = 1; w5_run();
    CHECK(gy__c.td.tile == -1 && !gy__c.td.on, "the title drag is still on (td.tile %d, td.on %d)", gy__c.td.tile, gy__c.td.on);   /* T1's gy__drop_cancel */
#ifdef GUICY_TILING_FULL
    n = gy__c.uring_n;
#else
    n = 0;
#endif
    gy_input_mouse(w5_tile_r("Log").x + 40, w5_tile_r("Log").y + 60); w5_run();
    mx_finish(); gy_tiles_save(b, sizeof b);
#ifdef GUICY_TILING_FULL
    CHECK(gy__c.uring_n == n, "the undo ring grew by %d", gy__c.uring_n - n);
#endif
    (void)n;
    CHECK(!strcmp(a, b), "the title drag dropped under the modal");
    R = w5_R("Find");                          /* a window drag */
    {   gy_rect r0 = X5.w[0].r;
        mx_start(W5_TX(R), W5_TY(R)); gy_input_mouse(W5_TX(R) + 30, W5_TY(R) + 30); w5_run();
        CHECK(!w5_rect_eq(X5.w[0].r, r0), "the window drag did not start");
        CHECK(mx_open_then_move(W5_TX(R) + 90, W5_TY(R) + 90), "window: active after the open");
        mx_finish();
        CHECK(w5_rect_eq(X5.w[0].r, r0), "the window rect after the open: %.1f, %.1f", (double)X5.w[0].r.x, (double)X5.w[0].r.y);
    }
    v = MCX.sl; mx_start(MCX.rs.x + MCX.rs.w / 2, w5_cy(MCX.rs)); v = MCX.sl;   /* a slider drag */
    CHECK(mx_open_then_move(MCX.rs.x + MCX.rs.w - 4, w5_cy(MCX.rs)), "slider: active after the open");
    CHECK(MCX.sl == v, "the slider moved under the modal"); mx_finish();
    mx_start(w5_cx(MCX.rk), w5_cy(MCX.rk)); v = MCX.kn;   /* a knob drag */
    CHECK(mx_open_then_move(w5_cx(MCX.rk), w5_cy(MCX.rk) - 60), "knob: active after the open");
    CHECK(MCX.kn == v, "the knob moved under the modal"); mx_finish();
    mx_start(w5_cx(MCX.rr), w5_cy(MCX.rr)); n = MCX.rep;   /* a held repeat button */
    X5.mopen_now = 1; w5_run(); n = MCX.rep;
    { int i; for (i = 0; i < 20; i++) { tick(50); w5_run(); } }
    CHECK(MCX.rep == n, "the repeat fired %d more under the modal", MCX.rep - n);
    mx_finish();
    {   int a0, b0;                            /* a text box drag-select */
        mx_start(MCX.rt.x + 10, MCX.rt.y + 8);
        a0 = MCX.doc.caret; b0 = MCX.doc.anchor;
        CHECK(mx_open_then_move(MCX.rt.x + 120, MCX.rt.y + 8), "text box: active after the open");
        CHECK(MCX.doc.caret == a0 && MCX.doc.anchor == b0, "the text box selected under the modal (%d..%d, was %d..%d)", MCX.doc.anchor, MCX.doc.caret, b0, a0);
        mx_finish();
    }
    {   /* open popups close: the combo list, W3's edit menu, the split list */
        w5_click(w5_cx(MCX.rc), w5_cy(MCX.rc)); CHECK(gy__c.popup_id, "the combo did not open");
        X5.mopen_now = 1; w5_run(); CHECK(gy__c.popup_id == 0, "the combo list stayed open"); gy_modal_close(); w5_frames(2);
        w5_rclick(MCX.rf.x + MCX.rf.w - 10, w5_cy(MCX.rf)); CHECK(gy__c.popup_id, "the edit menu did not open");
        X5.mopen_now = 1; w5_run(); CHECK(gy__c.popup_id == 0, "the edit menu stayed open"); gy_modal_close(); w5_frames(2);
        w5_click(MCX.rsp.x + MCX.rsp.w - gy__c.rs.button_w / 2, w5_cy(MCX.rsp)); CHECK(gy__c.popup_id, "the split list did not open");
        X5.mopen_now = 1; w5_run(); CHECK(gy__c.popup_id == 0, "the split list stayed open"); gy_modal_close(); w5_frames(2);
    }
    LOG("a divider, a title, a window, a slider, a knob, a repeat and a text drag stop at the open; the combo list, the edit menu and the split list close; ");
    return 1;
}

/* --- w5_hc ---------------------------------------------------------------------------------------- */
static int t_w5_hc(void) {
    gy__os_t keep = gy__os;
    int i, scrim = 0, shadow = 0, border = 0;
    gy_color s0, g, want;
    gy__os.sys_color = stub_hc_black;          /* fixed colours, not this PC's */
    g = gy__sys(COLOR_GRAYTEXT);
    want = 0x80000000u | gy__div255(((g >> 16) & 255) * 128) << 16 | gy__div255(((g >> 8) & 255) * 128) << 8 | gy__div255((g & 255) * 128);
    if (!w5_open()) return 0;
    s0 = gy_theme_get()->shadow;
    gy__os.spi = stub_spi; stub_hc_on = 1; gy__contrast_check();
    X5.modal_on = 1; X5.mopen_now = 1; w5_frames(3);
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && in->x0 == 0 && in->y0 == 0 && in->x1 == gy__c.w && in->y1 == gy__c.h && in->col0 == want) scrim++;
        if (in->kind == GY__K_BOX && s0 && in->col0 == s0) shadow++;
        if (in->kind == GY__K_BOX && w5_layer_of(i) == 1 + gy__c.ovl[w5_o("Find")].z && in->col1 == gy__sys(COLOR_WINDOWTEXT)) border++;
    }
    gy__os = keep;
    CHECK(scrim == 1 && shadow == 0 && border > 0, "high contrast: %d scrims of GRAYTEXT at 128, %d shadows, %d WINDOWTEXT borders", scrim, shadow, border);
    LOG("the scrim GRAYTEXT at 50 %%, no shadow, the window outlined in WINDOWTEXT; ");
    return 1;
}

/* --- w5_dirty ------------------------------------------------------------------------------------- */
static int wd_run(int tiles, uint64_t *hs, int *dirty, int *n) {
    int i;
    w5_reset();
    if (!open_at(1540, 950)) return 0;
    X5.w[1].on = 1; X5.modal_on = 1;
    w5_ui = w5_scene; gy_input_mouse(-100, -100);
    gy_tiles(tiles);
    w5_frames(3);
    *n = 0;
#define WD() do { w5_run(); hs[*n] = frame_hash(); dirty[(*n)++] = gy_get_stats().dirty_tiles; } while (0)
    for (i = 0; i < 20; i++) { X5.w[0].r.x += 1; WD(); }                   /* moved 1 px a frame */
    gy_window_raise("Find"); WD(); WD();                                   /* a raise: the ask, then the raised frame */
    X5.mopen_now = 1; WD(); WD(); gy_modal_close(); WD(); WD();            /* a modal opened and closed */
    X5.w[1].on = 0; WD(); WD();                                            /* a window freed mid-frame */
#undef WD
    return 1;
}
static int t_w5_dirty(void) {
    static uint64_t on[64], off[64];
    int don[64], doff[64], n1, n2, i;
    char b[400];
    if (!wd_run(0, off, doff, &n1)) return 0;
    gy_shutdown();
    if (!wd_run(1, on, don, &n2)) return 0;
    CHECK(n1 == n2, "the runs differ in length");
    for (i = 0; i < n1; i++) CHECK(on[i] == off[i], "frame %d with dirty tiles differs from a full redraw", i);
    b[0] = 0;
    for (i = 0; i < n1; i++) { char t[16]; snprintf(t, sizeof t, "%d ", don[i]); strcat(b, t); }
    LOG("%d frames equal; dirty tiles: %s; ", n1, b);
    return 1;
}

/* --- w5_scale, w5_125, w5_200, w5_clamp ----------------------------------------------------------- */
static int ws_at(float f, gy_rect *wr, gy__ir *R, gy__ir *M, int pic) {
    w5_reset();
    if (!open_at((int)(1540 * f), (int)(950 * f))) return 0;
    gy_scale_set(f);
    X5.modal_on = 1;
    w5_ui = w5_scene; gy_input_mouse(-100, -100); w5_frames(2);
    X5.mopen_now = 1; w5_frames(3);
    *wr = X5.w[0].r; *R = w5_R("Find"); *M = gy__c.ovl[w5_mo("del")].r;
    (void)pic;
    return 1;
}
static int t_w5_scale(void) {
    static const float fs[3] = { 1, 1.25f, 2 };
    int i;
    tf_on();
    for (i = 0; i < 3; i++) {
        gy_rect wr; gy__ir R, M;
        float f = fs[i];
        gy_shutdown();
        if (!ws_at(f, &wr, &R, &M, 0)) { tf_off(); return 0; }
        if (!(wr.x == 200 && wr.y == 150 && wr.w == 320 && wr.h == 240)) { tf_off(); CHECK(0, "at %.2f the DIP rect moved: %.1f,%.1f %.1fx%.1f", (double)f, (double)wr.x, (double)wr.y, (double)wr.w, (double)wr.h); }
        if (!(R.x == gy__rnd(200 * f) && R.y == gy__rnd(150 * f) && R.w == gy__rnd(520 * f) - R.x && R.h == gy__rnd(390 * f) - R.y)) { tf_off(); CHECK(0, "at %.2f the px rect %d,%d %dx%d", (double)f, R.x, R.y, R.w, R.h); }
        if (!(M.x == gy__rnd(590 * f) && M.w == gy__rnd(950 * f) - M.x)) { tf_off(); CHECK(0, "at %.2f the modal at %d, %d wide", (double)f, M.x, M.w); }
    }
    tf_off();
    LOG("at 1, 1.25, 2: the DIP rect kept, px = rounded edges; ");
    gy_shutdown();
    return w5_open();
}
static int w5_pic_at(float f) {
    gy_rect wr; gy__ir R, M;
    return ws_at(f, &wr, &R, &M, 1);
}
static int t_w5_125(void) { return w5_pic_at(1.25f); }
static int t_w5_200(void) { return w5_pic_at(2.0f); }
static int t_w5_clamp(void) {
    gy__ir R0, R1, R2;
    gy_rect r0;
    if (!w5_open()) return 0;
    X5.w[0].r = (gy_rect){ 1200, 300, 320, 240 }; w5_frames(2);
    R0 = w5_R("Find"); r0 = X5.w[0].r;
    if (!gy_offscreen(800, 600)) return 0;
    w5_frames(3);
    R1 = w5_R("Find");
    CHECK(R1.x <= 800 - 3 * gy__c.rs.row_h && R1.y + gy__c.rs.title <= 600 && w5_rect_eq(X5.w[0].r, r0), "in 800x600: drawn at %d,%d, stored %.1f", R1.x, R1.y, (double)X5.w[0].r.x);
    if (!gy_offscreen(1540, 950)) return 0;
    w5_frames(3);
    R2 = w5_R("Find");
    CHECK(!memcmp(&R0, &R2, sizeof R0), "grown back: %d,%d, first %d,%d", R2.x, R2.y, R0.x, R0.y);
    gy_zoom_set(2.0f); w5_frames(3);
    R1 = w5_R("Find");
    CHECK(R1.x <= 1540 - 3 * gy__c.rs.row_h && w5_rect_eq(X5.w[0].r, r0), "zoom 2: drawn at %d, stored %.1f", R1.x, (double)X5.w[0].r.x);
    gy_zoom_set(1.0f); w5_frames(3);
    R2 = w5_R("Find");
    CHECK(!memcmp(&R0, &R2, sizeof R0), "zoom back to 1: %d,%d, first %d,%d", R2.x, R2.y, R0.x, R0.y);
    LOG("the DIP rect survives a smaller window and zoom 2; drawn inside; back the same; ");
    return 1;
}

/* --- w5_speed: the speed rules hold with this group's code ---------------------------------------- */
static int t_speed_raw_reads(void);
static int t_speed_carry_fields(void);
static int sd_audit_all(int flags, int want_moves, int want_settles, int nmoves);
static void sd_only_set(const char *prefix);
static int t_w5_speed(void) {
    int ok;
    CHECK(t_speed_raw_reads(), "speed_raw_reads");
    CHECK(t_speed_carry_fields(), "speed_carry_fields");
    sd_only_set("w5_");
    ok = sd_audit_all(GY_SPEED_ALL, 1, 0, QN(300)) && sd_audit_all(GY_SPEED_SAME | GY_SPEED_SETTLE, 0, 1, QN(300));
    sd_only_set(NULL);
    CHECK(ok, "the w5 audit scenes");
    return w5_open();
}

/* --- w5_lock_fuzz --------------------------------------------------------------------------------- */
static unsigned lf_rng;
static unsigned lf_rand(void) { lf_rng = lf_rng * 1103515245u + 12345u; return lf_rng >> 16; }
static int t_w5_lock_fuzz(void) {
    int i, n = QN(10000), moved = 0, sized = 0, closed = 0, bad = 0, mx = 700, my = 400, down = 0;
    gy_rect lr;
    w5_reset();
    if (!open_at(1540, 950)) return 0;
    X5.w[1].on = 1; X5.w[1].flags = GY_LOCK_MOVE | GY_LOCK_CLOSE; X5.modal_on = 1; X5.w[0].first_button = 1;
    w5_ui = w5_scene; gy_input_mouse(-100, -100); w5_frames(3);
    lr = X5.w[1].r;
    lf_rng = fz_begin("w5_lock_fuzz", 0x5EED5u);
    for (i = 0; i < n; i++) {
        unsigned r;
        gy_rect before = X5.w[0].r;
        int user = 1;
        FZ_AT(i);
        r = lf_rand() % 100;
        if (r < 40) { mx = gy__clampi(mx + (int)(lf_rand() % 81) - 40, -20, 1560); my = gy__clampi(my + (int)(lf_rand() % 81) - 40, -20, 970); gy_input_mouse(mx, my); }
        else if (r < 47) { gy__ir R = w5_R(lf_rand() & 1 ? "Find" : "Note"); if (R.w) { mx = R.x + (int)(lf_rand() % (unsigned)R.w); my = R.y + (int)(lf_rand() % 8) + ((lf_rand() & 1) ? 0 : R.h - 8); gy_input_mouse(mx, my); } }
        else if (r < 55) { down = !down; gy_input_button(0, down); }
        else if (r < 58) gy_input_wheel(lf_rand() & 1 ? 1.0f : -1.0f);
        else if (r < 70) { static const int acts[6] = { GY__TA_SWAP_L, GY__TA_SWAP_R, GY__TA_GROW, GY__TA_SHRINK, GY__TA_CLOSE, GY__TA_WINDOW_FOCUS };
                           int k = gy__c.tkeys[acts[lf_rand() % 6]]; w5_mods(k >> 16, 1); gy_input_key(k & 0xFFFF, 1); gy_input_key(k & 0xFFFF, 0); w5_mods(k >> 16, 0); }
        else if (r < 76) { static const int ks[3] = { GY_KEY_TAB, GY_KEY_ESC, GY_KEY_ENTER }; int k = ks[lf_rand() % 3]; gy_input_key(k, 1); gy_input_key(k, 0); }
        else if (r < 79) { user = 0; if (gy__c.nmodal) gy_modal_close(); else X5.mopen_now = 1; }
        else if (r < 82) { user = 0; if (!X5.w[0].open) X5.w[0].open = 1; else gy_window_raise("Note"); }
        else if (r < 84) { user = 0; X5.w[0].r = (gy_rect){ 200 + (float)(lf_rand() % 400), 150 + (float)(lf_rand() % 300), 320, 240 }; before = X5.w[0].r; }
        else { tick(16); }
        w5_run();
        if (user && X5.w[0].open && X5.w[0].ret) {
            if (X5.w[0].r.x != before.x || X5.w[0].r.y != before.y) moved++;
            if (X5.w[0].r.w != before.w || X5.w[0].r.h != before.h) sized++;
        }
        if (!X5.w[0].open && user) { closed++; X5.w[0].open = 1; }
        if (X5.w[1].r.x != lr.x || X5.w[1].r.y != lr.y || X5.w[1].open != 1) { if (bad < 3) LOG("event %d: the MOVE+CLOSE-locked window moved or closed; ", i); bad++; X5.w[1].r = lr; X5.w[1].open = 1; }
        if (gy__ovl_check() != 0) { if (bad < 3) LOG("event %d: check %d; ", i, gy__ovl_check()); bad++; }
        if (gy__c.kgate != (gy__c.nmodal ? GY__LAY_MODAL + gy__c.nmodal - 1 : 0)) bad++;
    }
    gy_input_button(0, 0); w5_frames(2);
    LOG("%d events: the unlocked window moved %d, sized %d, closed %d times; ", n, moved, sized, closed);
    CHECK(!bad, "%d bad events", bad);
    CHECK(moved && sized && closed, "the walk never moved (%d), sized (%d) or closed (%d) the unlocked window", moved, sized, closed);
    return 1;
}


/* --- the windowed rows: idle with windows and a modal, real capture and focus messages ------------ */
static void ww_ui(void) { w5_scene(); }
static int ww_pump(void) {                     /* the messages, then every frame they asked for (50 at most) */
    MSG m;
    int n = 0;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    while (gy_wants_frame() && n < 50) { gy_frame(); ww_ui(); gy_end(); n++; }
    return n;
}
static int ww_open(const char *title) {
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = title, .w = 1100, .h = 700 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    ww_pump();
    return 1;
}
static void ww_send(UINT msg, WPARAM wp, int x, int y) { SendMessageW(gy__c.hwnd, msg, wp, MAKELPARAM(x, y)); ww_pump(); }
static int t_w_w5_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int ran = 0, n;
    w5_reset(); X5.w[1].on = 1; X5.modal_on = 1; X5.mopen_now = 1; X5.mnoedit = 1;   /* no field: a caret would blink */
    if (!ww_open("gytest w_w5_idle")) return 0;
    n = ww_pump(); n = ww_pump();
    CHECK(gy__c.nmodal == 1 && w5_o("Find") >= 0 && w5_o("Note") >= 0, "the scene: %d modals, Find %d, Note %d", gy__c.nmodal, w5_o("Find"), w5_o("Note"));
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {     /* 5 s, no input: nothing runs */
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); ww_ui(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents, "5 s of rest with two windows and a modal: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("two windows and a modal, 5 s: 0 frames, 0 presents (%d passes to settle); ", n);
    return 1;
}
static int t_w_w5_capture(void) {
    gy__ir R;
    gy_rect r0;
    LRESULT res;
    int x, y;
    w5_reset();
    if (!ww_open("gytest w_w5_capture")) return 0;
    R = w5_R("Find"); r0 = X5.w[0].r; x = W5_TX(R); y = W5_TY(R);
    CHECK(R.w > 0, "the Find window is not shown");
    ww_send(WM_MOUSEMOVE, 0, x, y); ww_send(WM_LBUTTONDOWN, MK_LBUTTON, x, y);
    ww_send(WM_MOUSEMOVE, MK_LBUTTON, x + 40, y + 20); ww_send(WM_MOUSEMOVE, MK_LBUTTON, x + 60, y + 30);
    CHECK(X5.w[0].r.x == r0.x + 60 && GetCapture() == gy__c.hwnd, "the posted drag: %.1f (want %.1f), capture %d", (double)X5.w[0].r.x, (double)(r0.x + 60), GetCapture() == gy__c.hwnd);
    ReleaseCapture(); ww_pump();               /* a real WM_CAPTURECHANGED */
    CHECK(w5_rect_eq(X5.w[0].r, r0) && gy__c.odrag == -1, "capture lost: the rect %.1f, %.1f (want %.1f, %.1f), drag %d", (double)X5.w[0].r.x, (double)X5.w[0].r.y, (double)r0.x, (double)r0.y, gy__c.odrag);
    ww_send(WM_LBUTTONUP, 0, x + 60, y + 30);
    ww_send(WM_MOUSEMOVE, 0, x, y); ww_send(WM_LBUTTONDOWN, MK_LBUTTON, x, y);   /* WM_KILLFOCUS cancels, WM_SETFOCUS does not */
    ww_send(WM_MOUSEMOVE, MK_LBUTTON, x + 30, y + 10);
    SendMessageW(gy__c.hwnd, WM_SETFOCUS, 0, 0); ww_pump();
    CHECK(X5.w[0].r.x == r0.x + 30 && gy__c.odrag >= 0, "WM_SETFOCUS ended the drag");
    SendMessageW(gy__c.hwnd, WM_KILLFOCUS, 0, 0); ww_pump();
    CHECK(w5_rect_eq(X5.w[0].r, r0) && gy__c.odrag == -1, "WM_KILLFOCUS: the rect %.1f (want %.1f), drag %d", (double)X5.w[0].r.x, (double)r0.x, gy__c.odrag);
    ww_send(WM_LBUTTONUP, 0, x + 30, y + 10);
    ww_send(WM_MOUSEMOVE, 0, x, y); ww_send(WM_LBUTTONDOWN, MK_LBUTTON, x, y);   /* our own button-up: the drag ends where it is */
    ww_send(WM_MOUSEMOVE, MK_LBUTTON, x + 50, y + 25);
    ww_send(WM_LBUTTONUP, 0, x + 50, y + 25);
    CHECK(X5.w[0].r.x == r0.x + 50 && X5.w[0].r.y == r0.y + 25 && GetCapture() != gy__c.hwnd, "our own release: %.1f, %.1f (want +50, +25)", (double)X5.w[0].r.x, (double)X5.w[0].r.y);
    gy__c.ofocus = -1; gy__c.ocycle = 0;      /* the layout has the focus: Alt+F3 reaches the window */
    gy__handle(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 0, &res);   /* Alt+F3: taken, no system menu */
    CHECK(gy__handle(gy__c.hwnd, WM_SYSKEYDOWN, VK_F3, 0, &res) == 1, "WM_SYSKEYDOWN F3 was not taken");
    ww_pump();
    gy__handle(gy__c.hwnd, WM_SYSKEYUP, VK_F3, 0, &res); gy__handle(gy__c.hwnd, WM_SYSKEYUP, VK_MENU, 0, &res); ww_pump();
    CHECK(gy__c.ofocus == w5_o("Find"), "Alt+F3 by WM_SYSKEYDOWN: ofocus %d", gy__c.ofocus);
    X5.w[0].on = 0; gy__c.ofocus = -1; gy__c.kfocus = 0; gy__c.kvis = 0;   /* a last frame the same in every kernel's run */
    SendMessageW(gy__c.hwnd, WM_MOUSELEAVE, 0, 0); gy__ask(2); ww_pump(); gy__ask(2); ww_pump();
    LOG("a posted title drag; ReleaseCapture and WM_KILLFOCUS put it back, WM_SETFOCUS and our own button-up do not; Alt+F3 by WM_SYSKEYDOWN; ");
    return 1;
}

/* --- speed's audits get three W5 scenes (w5core 3): a shown window, a window dragged, an open modal - */
static void sw5_ui(void) { gy_begin(); w5_scene(); gy_end(); }
static int sw5_set_win(void) { w5_reset(); X5.w[0].first_button = 1; if (!open_at(900, 560)) return 0; X5.w[0].r = (gy_rect){ 300, 140, 320, 220 }; gy_input_mouse(-100, -100); w5_ui = w5_scene; frames(sw5_ui, 3); return 1; }
static int sw5_set_drag(void) { if (!sw5_set_win()) return 0; X5.w[1].on = 1; X5.w[1].r = (gy_rect){ 420, 220, 300, 200 }; frames(sw5_ui, 2); return 1; }
static int sw5_set_modal(void) { if (!sw5_set_win()) return 0; X5.modal_on = 1; X5.mopen_now = 1; frames(sw5_ui, 3); return 1; }
#endif
