/* w2_tests.inc - W2a (plans/w2.md, revision 9): menus, the menu bar, the context menu and its keys.
   Included into gytest.c before speed_tests.inc (it uses the v1 scene, h1's contrast() and the tile helpers). */

/* --- W2.0: today's right-click menu, pinned before any W2 code (w2.md 2.7) ------------------------ */
/* the v1 scene's context menu (Copy, Paste on Build##k) open; the mouse at (dx, dy) inside its popup
   rect, measured from the rect's corner (dy < 0: from the bottom); hold: the left button held there */
static gy__ir w2_ctx_rect(void) {              /* the open popup's block rect (the only popup in the v1 scene) */
    int i;
    for (i = 0; i < gy__c.nblock_prev; i++) if (gy__c.block_own_prev[i] < 0) return gy__c.block_prev[i];
    return (gy__ir){ 0, 0, 0, 0 };
}
static int w2_fills(gy_color col, gy__ir in) { /* row-sized BOX fills of colour col inside the rect in */
    int i, n = 0;
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        if (s->kind == GY__K_BOX && s->col0 == col && s->x0 >= in.x && s->x1 <= in.x + in.w && s->y0 >= in.y && s->y1 <= in.y + in.h
            && s->y1 - s->y0 >= GY__S.row_h / 2 && s->x1 - s->x0 >= in.w / 2) n++;
    }
    return n;
}
static int w2_ctx_at(int row, int hold, int *hot, int *down) {
    gy__ir r;
    int y;
    if (!v_open()) return 0;
    gy_input_mouse(AT_BUILD); v_scene();
    gy_input_button(1, 1); v_scene(); gy_input_button(1, 0); v_scene(); v_scene();
    r = w2_ctx_rect();
    CHECK(r.w > 0 && gy__c.popup_id, "the context menu did not open");
    /* row -1: the gap under the last row; else the middle of row `row` (rows are row_h high, gap apart) */
    y = row < 0 ? r.y + r.h - GY__S.radius / 2 - 1 : r.y + GY__S.radius + row * (GY__S.row_h + GY__S.gap) + GY__S.row_h / 2;
    gy_input_mouse(r.x + r.w / 2, y); v_scene(); v_scene();
    if (hold) { gy_input_button(0, 1); v_scene(); v_scene(); }
    *hot = w2_fills(GY__T.button_hot, r); *down = w2_fills(GY__T.button_down, r);
    return 1;
}
static int t_w2_ctx_rest(void) {
    int hot, down;
    if (!w2_ctx_at(-1, 0, &hot, &down)) return 0;
    CHECK(hot == 0 && down == 0, "a row is filled with the mouse over no row (%d hot, %d down)", hot, down);
    return 1;
}
static int t_w2_ctx_hot(void) {
    int hot, down;
    if (!w2_ctx_at(1, 0, &hot, &down)) return 0;
    CHECK(hot == 1 && down == 0, "the second row: %d hot, %d down fills (want 1, 0)", hot, down);
    return 1;
}
static int t_w2_ctx_held(void) {
    int hot, down;
    if (!w2_ctx_at(1, 1, &hot, &down)) return 0;
    CHECK(hot == 0 && down == 1, "the second row held: %d hot, %d down fills (want 0, 1)", hot, down);
    return 1;
}

/* --- the W2a scene (w2.md section 4): a root bar over two tiles, Log and Main ---------------------- */
enum { MP_NEW, MP_OPEN, MP_R1, MP_R2, MP_R3, MP_M1, MP_M2, MP_TOFF, MP_TRUN, MP_WRAP, MP_EXPORT, MP_QUIT, MP_UNDO, MP_COPY, MP_CUT,
       MP_PASTE, MP_CLEAR, MP_ABOUT, MP_VIEW, MP_TWO, MP_E1, MP_E2, MP_CTX1, MP_CTX2, MP_CTXSUB, MP_DEEP, MP_ROW, MP_N };
enum { MK_DOWN, MK_CTRL_S, MK_ALT_LEFT, MK_U, MK_ALT_X, MK_ALT_1, MK_F10, MK_SHIFT_F10, MK_APPS, MK_ALT_E, MK_BACK, MK_ALT_2, MK_N };
static struct {
    int pick[MP_N], keys[MK_N], wrap, size, go, combo, ctx_chk, ctx_rad, vlast, sel3;
    int no_bar, no_file, in_tile, in_panel, undo_off, first_div, tools, view_rows, digit_top, dup_f, zoom_menu, ctx_on, two_e, deep, win_tools;
    int ubtn, upopup, combo_on, window_on, wopen, modal_on, modal_code, table_on, btn_menu, nomenu_btn, field_menu, disabled_btn, ctx_in_modal;
    uint32_t off_id, win_btn;
    char text[64], field[32];
    gy_rect wr;
    gy_table tb;
} M;
static void w2_reset(void) { memset(&M, 0, sizeof M); strcpy(M.text, "x"); strcpy(M.field, "x"); M.view_rows = 12; }
static const char *const w2_deep_names[6] = { "&Deep##1", "&Deep##2", "&Deep##3", "&Deep##4", "&Deep##5", "&Deep##6" };
static void w2_bar_body(void) {
    int i;
    if (gy_menu_begin("&File")) {
        if (M.first_div) { gy_menu_divider(); gy_disable_begin(); gy_menu_item("Off##first"); gy_disable_end(); }
        if (gy_menu_item("New")) M.pick[MP_NEW]++;
        if (gy_menu_item("&Open...\tCtrl+O")) M.pick[MP_OPEN]++;
        gy_menu_divider();
        if (gy_menu_begin("&Recent")) {
            if (gy_menu_item("one.txt")) M.pick[MP_R1]++;
            if (gy_menu_item("two.txt")) M.pick[MP_R2]++;
            if (gy_menu_item("three.txt")) M.pick[MP_R3]++;
            if (gy_menu_begin("&More")) {
                if (gy_menu_item("four.txt")) M.pick[MP_M1]++;
                if (gy_menu_item("five.txt")) M.pick[MP_M2]++;
                gy_menu_end();
            }
            gy_menu_end();
        }
        if (M.tools && gy_menu_begin("&Tools")) {
            gy_disable_begin(); if (gy_menu_item("Off##tools")) M.pick[MP_TOFF]++; gy_disable_end();
            if (gy_menu_item("&Run")) M.pick[MP_TRUN]++;
            gy_menu_end();
        }
        gy_menu_divider();
        if (gy_menu_check("&Wrap", &M.wrap)) M.pick[MP_WRAP]++;
        gy_menu_radio("&Small", &M.size, 0);
        gy_menu_radio("&Large", &M.size, 1);
        gy_disable_begin(); if (gy_menu_item("E&xport")) M.pick[MP_EXPORT]++; gy_disable_end();
        if (gy_menu_item("&Quit\tAlt+F4")) M.pick[MP_QUIT]++;
        if (M.deep) {                          /* seven nested gy_menu_begin (the title is the first): the seventh is refused */
            int d = 0;
            while (d < 6 && gy_menu_begin(w2_deep_names[d])) d++;
            if (gy_menu_item("&Bottom")) M.pick[MP_DEEP]++;
            while (d-- > 0) gy_menu_end();
        }
        gy_menu_end();
    }
    if (M.zoom_menu && gy_menu_begin("&Zoom")) { gy_menu_item("In"); gy_menu_end(); }
    if (gy_menu_begin("&Edit")) {
        if (M.undo_off) gy_disable_begin();
        if (gy_menu_item("Undo")) M.pick[MP_UNDO]++;
        if (M.undo_off) gy_disable_end();
        if (gy_menu_item("&Copy")) M.pick[MP_COPY]++;
        if (gy_menu_item("C&ut")) M.pick[MP_CUT]++;
        if (gy_menu_item("&Paste")) M.pick[MP_PASTE]++;
        if (gy_menu_item("Cl&ear")) M.pick[MP_CLEAR]++;
        if (M.two_e) { if (gy_menu_item("&Each")) M.pick[MP_E1]++; if (gy_menu_item("&Every")) M.pick[MP_E2]++; }
        gy_menu_end();
    }
    if (gy_menu_begin("&View")) {
        char b[32];
        for (i = 0; i < M.view_rows; i++) {
            sprintf(b, "Row %d", i);
            if (gy_menu_item(b)) { M.pick[MP_VIEW]++; M.vlast = i; }
        }
        gy_menu_end();
    }
    if (gy_menu_begin("&Help")) { if (gy_menu_item("&About")) M.pick[MP_ABOUT]++; gy_menu_end(); }
    if (M.digit_top && gy_menu_begin("&2 Recent")) { if (gy_menu_item("&2 Two")) M.pick[MP_TWO]++; gy_menu_end(); }
    if (M.dup_f && gy_menu_begin("&Format")) { gy_menu_item("Bold"); gy_menu_end(); }
    if (M.win_tools && gy_menu_begin("&Window")) { gy_menu_item("Cascade"); gy_menu_end(); }   /* the old ini keys close=Alt+W, next_tab=Alt+T */
    if (M.win_tools && gy_menu_begin("&Tools")) { gy_menu_item("Options"); gy_menu_end(); }
}
static void w2_bar(void) { if (gy_menubar_begin()) { if (!M.no_file) w2_bar_body(); gy_menubar_end(); } }   /* no_file: the bar alone, no menu drawn */
static void w2_ctx_menu(void) {                /* the richer right-click menu (w2_context) */
    if (gy_context_begin()) {
        if (gy_menu_check("&Check\tCtrl+K", &M.ctx_chk)) M.pick[MP_CTX1]++;
        if (gy_menu_radio("&Radio", &M.ctx_rad, 1)) M.pick[MP_CTX2]++;
        gy_menu_divider();
        if (gy_menu_item("&2 Ctx")) M.pick[MP_TWO]++;
        if (gy_menu_begin("&Sub")) { if (gy_menu_item("&Inner")) M.pick[MP_CTXSUB]++; gy_menu_end(); }
        gy_context_end();
    }
}
static void w2_main_body(void) {
    static const float half[2] = { 0.5f, -1 };
    if (M.in_tile) w2_bar();
    if (M.in_panel) { gy_row(2, half); M.ubtn += gy_button_key("U-button", 'U'); w2_bar(); gy_row(0, NULL); }
    gy_field("Text", M.text, sizeof M.text, M.field_menu ? GY_FIELD_MENU : 0, NULL);
    if (gy_button("Go")) M.go++;
    if (M.combo_on) gy_combo("Combo", &M.combo, "One\0Two\0Three\0");
    if (M.ctx_on) { gy_button("Context area"); w2_ctx_menu(); }
    if (M.btn_menu) {
        gy_button("Menu button");
        if (gy_context_begin()) { if (gy_menu_item("First")) M.pick[MP_CTX1]++; if (gy_menu_item("Second")) M.pick[MP_CTX2]++; gy_context_end(); }
    }
    if (M.nomenu_btn) gy_button("Plain button");
    if (M.disabled_btn) {
        gy_disable_begin();
        gy_button("Off button"); M.off_id = gy__c.last_id;
        if (gy_context_begin()) { gy_menu_item("Never"); gy_context_end(); }
        gy_disable_end();
    }
    if (M.table_on) {
        static gy_column cols[1] = { { "Name", 100, 0, 0, GY_COLUMN_STRETCH } };
        int i;
        if (!M.tb.cols) gy_table_init(&M.tb, cols, 1, 6, 0);
        gy_table_begin("w2tb", &M.tb, 150);
        for (i = M.tb.first; i <= M.tb.last; i++) {
            gy_table_row(i);
            gy_table_text("row %d", i);
            if (gy_context_begin()) { char b[32]; sprintf(b, "Row menu %d", i); if (gy_menu_item(b)) M.pick[MP_ROW] = 100 + i; gy_context_end(); }
        }
        gy_table_end();
    }
}
static void w2_keys_read(void) {
    M.keys[MK_DOWN] += gy_key_pressed(GY_KEY_DOWN);
    M.keys[MK_CTRL_S] += gy_key_pressed(GY_KEYCODE(GY_MOD_CTRL, 'S'));
    M.keys[MK_ALT_LEFT] += gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT));
    M.keys[MK_U] += gy_key_pressed('U');
    M.keys[MK_ALT_X] += gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, 'X'));
    M.keys[MK_ALT_1] += gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, '1'));
    M.keys[MK_ALT_2] += gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, '2'));
    M.keys[MK_F10] += gy_key_pressed(GY_KEY_F10);
    M.keys[MK_SHIFT_F10] += gy_key_pressed(GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_F10));
    M.keys[MK_APPS] += gy_key_pressed(GY_KEY_APPS);
    M.keys[MK_ALT_E] += gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, 'E'));
    M.keys[MK_BACK] += gy_key_pressed(GY_KEY_BACK);
}
static void w2_ui(void) {
    gy_begin();
    if (!M.no_bar && !M.in_tile && !M.in_panel) w2_bar();
    if (gy_tile("Log")) gy_text("log");
    if (gy_tile("Main")) w2_main_body();
    if (M.upopup) {
        if (M.upopup == 2) { gy_popup_open("w2pop"); M.upopup = 1; }
        if (gy_popup_begin("w2pop", (gy_rect){ 300, 300, 120, 60 })) { gy_text("user popup"); gy_popup_end(); }
    }
#ifndef GUICY_NO_OVERLAY
    if (M.window_on && gy_window_begin("Win", &M.wopen, &M.wr, 0)) { if (gy_button("In window")) M.go += 100; M.win_btn = gy__c.last_id; gy_window_end(); }
    if (M.modal_code) { gy_modal_open("w2modal"); M.modal_code = 0; }
    if (M.modal_on && gy_modal_begin("w2modal", "Modal", 300, 0)) {
        gy_field("Inner", M.field, sizeof M.field, GY_FIELD_MENU, NULL);
        gy_button("Modal button");
        if (M.ctx_in_modal) w2_ctx_menu();
        gy_modal_end();
    }
#endif
    w2_keys_read();
    gy_end();
}
static int w2_open(int w, int h) {
    w2_reset();
    if (!open_at(w, h)) return 0;
    gy_input_mouse(-100, -100);
    frames(w2_ui, 3);
    return 1;
}
/* the rect of the last drawn text run s (a row's name part), from the test texts */
static gy__ir w2_txt(const char *s) {
    int i;
    for (i = gy__c.ntexts - 1; i >= 0; i--) if (!strcmp(gy__c.texts[i].s, s)) { gy_rect t = gy__c.texts[i].r; return (gy__ir){ (int)t.x, (int)t.y, (int)t.w, (int)t.h }; }
    return (gy__ir){ -1000, -1000, 0, 0 };
}
static gy_color w2_txt_fg(const char *s) { int i; for (i = gy__c.ntexts - 1; i >= 0; i--) if (!strcmp(gy__c.texts[i].s, s)) return gy__c.texts[i].fg; return 0; }
#define W2CX(r) ((r).x + (r).w / 2)
#define W2CY(r) ((r).y + (r).h / 2)
static void w2_click_txt(const char *s) { gy__ir r = w2_txt(s); click_at(w2_ui, W2CX(r), W2CY(r)); }
static void w2_hover_txt(const char *s) { gy__ir r = w2_txt(s); gy_input_mouse(W2CX(r), W2CY(r)); frames(w2_ui, 2); }
static void w2_title_click(int i) { gy__ir r = gy__c.mb.top_r[i]; click_at(w2_ui, W2CX(r), W2CY(r)); frames(w2_ui, 2); }   /* the passes it asks (a measure pass) */
static void w2_key(int mods, int k) { key(w2_ui, mods, k); }
static void w2_alt_tap(void) { gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2); }
static void w2_rclick(gy__ir r) { gy_input_mouse(W2CX(r), W2CY(r)); w2_ui(); gy_input_button(1, 1); w2_ui(); gy_input_button(1, 0); frames(w2_ui, 2); }
static int w2_under(gy_color col) {            /* letter underlines: BOXes GY__S.line high, about a glyph wide, in col */
    int i, n = 0;
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        if (s->kind == GY__K_BOX && s->col0 == col && s->y1 - s->y0 == GY__S.line && s->x1 - s->x0 < 2 * GY__S.check && s->x1 - s->x0 > 1) n++;
    }
    return n;
}
static int w2_leaf_of(const char *name) {      /* the leaf node a tile is shown in, -1 */
    int i;
    for (i = 0; i < gy__c.ntl; i++) if (!strcmp(gy__c.tl[i].name, name)) return gy__tile_leaf(i);
    return -1;
}
static int w2_top_of(const char *name) { int i; for (i = 0; i < gy__c.mb.tops_prev; i++) if (!strcmp(gy__c.mb.names[i], name)) return i; return -1; }
static int w2_closed(void) { int d; for (d = 0; d < GY__MENU_DEPTH; d++) if (gy__c.mlev[d].id) return 0; return gy__c.mb.mode == 0 && !gy__c.mb.ctx; }

/* the filled (highlighted) row of level 0 shows text s */
__attribute__((unused)) static int w2_hl(const char *s) {
    gy__ir t = w2_txt(s);
    int i, cx = W2CX(t), cy = W2CY(t);
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && (in->col0 == GY__T.button_hot || in->col0 == GY__T.button_down) && cx >= in->x0 && cx < in->x1 && cy >= in->y0 && cy < in->y1) return 1;
    }
    return 0;
}
/* w2_bar: the bar at the top, the tiles under it (100 %) */
static int t_w2_bar(void) {
    gy__mbar *B = &gy__c.mb;
    gy__ir lr, lr0;
    int i, x, ok, lg;
    if (!w2_open(800, 600)) return 0;
    CHECK(B->bar.x == 0 && B->bar.y == 0 && B->bar.w == 800 && B->bar.h == GY__TITLE_H, "the bar is %d,%d %dx%d", B->bar.x, B->bar.y, B->bar.w, B->bar.h);
    CHECK(B->tops_prev == 4, "%d top menus, want 4", B->tops_prev);
    for (i = 0, x = GY__S.pad / 2; i < 4; i++) {
        gy__ir r = B->top_r[i];
        CHECK(r.x == x && r.w == gy__text_w(B->names[i], NULL) + 2 * GY__S.pad && r.y == 0 && r.h == GY__TITLE_H, "title %d (%s) at %d w %d", i, B->names[i], r.x, r.w);
        x += r.w;
    }
    lg = w2_leaf_of("Log");
    CHECK(lg >= 0, "no Log leaf");
    lr = gy__c.tn[lg].r;
    CHECK(lr.y >= GY__TITLE_H + GY__S.pad / 2, "the Log tile starts at y %d, under the bar is %d", lr.y, GY__TITLE_H + GY__S.pad / 2);
    CHECK(gy__c.lay[0].area.y == GY__S.pad + GY__TITLE_H && gy__c.lay[0].area.y + gy__c.lay[0].area.h == 600 - GY__S.pad,
          "the root area is y %d h %d (the bottom moved)", gy__c.lay[0].area.y, gy__c.lay[0].area.h);
    M.no_bar = 1; frames(w2_ui, 3);
    lr0 = gy__c.tn[lg].r;
    CHECK(lr0.y == lr.y - GY__TITLE_H && lr0.h == lr.h + GY__TITLE_H, "without the bar the Log tile is y %d h %d (with: y %d h %d)", lr0.y, lr0.h, lr.y, lr.h);
    M.no_bar = 0; M.in_tile = 1; frames(w2_ui, 3);
    CHECK(gy__c.tn[lg].r.y == lr0.y && gy__c.tn[lg].r.h == lr0.h, "a bar inside a tile cut the tile area");
    CHECK(B->bar.y > lr0.y && B->bar.x > 0, "the bar in a tile is not one of its rows (%d,%d)", B->bar.x, B->bar.y);
    M.in_tile = 0; frames(w2_ui, 3);
    gy_begin(); w2_bar(); ok = gy_menubar_begin(); gy_end();
    CHECK(!ok && strstr(gy_last_error(), "one menu bar a frame"), "a second bar in a frame: %d, %s", ok, gy_last_error());
    frames(w2_ui, 2);
    return 1;
}
/* w2_bar_150: the same at 150 %, File open */
static int t_w2_bar_150(void) {
    gy__mbar *B = &gy__c.mb;
    int i, w100;
    if (!w2_open(800, 600)) return 0;
    w2_title_click(0);
    w100 = gy__c.mlev[0].r.w;
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_scale_set(1.5f); frames(w2_ui, 3);
    CHECK(B->bar.h == GY__TITLE_H && GY__TITLE_H > 0, "the bar is %d high at 150 %%, the title height %d", B->bar.h, GY__TITLE_H);
    for (i = 0; i < 4; i++) CHECK(B->top_r[i].w == gy__text_w(B->names[i], NULL) + 2 * GY__S.pad, "title %d is %d wide at 150 %%", i, B->top_r[i].w);
    w2_title_click(0);
    CHECK(gy__c.mlev[0].id && abs(gy__c.mlev[0].r.w - w100 * 3 / 2) <= 8, "the drop-down is %d wide at 150 %%, %d at 100 %%", gy__c.mlev[0].r.w, w100);
    gy_input_mouse(700, 500); frames(w2_ui, 2);
    return 1;
}
/* w2_dropdown: opening, every row kind, the measure pass, the colours on a fill */
static int t_w2_dropdown(void) {
    gy__mlev *L = &gy__c.mlev[0];
    gy__ir k, r;
    int m0, i, n;
    if (!w2_open(800, 600)) return 0;
    m0 = gy__test_menu_measure;
    w2_title_click(0);
    CHECK(gy__test_menu_measure - m0 == 1, "%d measure passes on the first opening", gy__test_menu_measure - m0);
    CHECK(gy__c.mb.mode == 2 && L->id && L->r.y == gy__c.mb.bar.h && L->r.x == gy__c.mb.top_r[0].x, "the drop-down is at %d,%d (mode %d)", L->r.x, L->r.y, gy__c.mb.mode);
    CHECK(L->r.w == gy__menu_w(L) && L->r.w > gy__px(10.0f), "the drop-down is %d wide, the formula %d", L->r.w, gy__menu_w(L));
    k = w2_txt("Ctrl+O");
    CHECK(L->arrow && k.x + k.w == L->r.x + L->r.w - GY__S.radius - GY__S.gap - GY__S.check - GY__S.gap, "the shortcut ends at %d, want %d (left of the arrow column)",
          k.x + k.w, L->r.x + L->r.w - GY__S.radius - 2 * GY__S.gap - GY__S.check);
    CHECK(w2_txt_fg("Export") == GY__T.text_off || w2_txt_fg("E") == GY__T.text_off, "the disabled row is not text_off");
    w2_click_txt("xport");
    CHECK(M.pick[MP_EXPORT] == 0 && gy__c.mb.mode == 2, "a click on the disabled row picked it or closed the menu (%d, mode %d)", M.pick[MP_EXPORT], gy__c.mb.mode);
    w2_title_click(0);
    CHECK(gy__c.mb.mode == 0, "a click on the open title did not close it");
    w2_title_click(0);
    CHECK(gy__test_menu_measure - m0 == 1 && gy__c.mb.mode == 2, "the second opening measured again (%d)", gy__test_menu_measure - m0);
    /* the row flash: the mouse from New to Open, pass by pass: one filled row each pass */
    w2_hover_txt("New");
    r = w2_txt("Open...");
    gy_input_mouse(W2CX(r), W2CY(r));
    for (i = 0; i < 3; i++) {
        w2_ui();
        n = w2_fills(GY__T.button_hot, L->r);
        CHECK(n == 1, "pass %d after the move: %d filled rows", i, n);
    }
    /* text on a fill (3.5): the hot row's parts are text, >= 4.5 : 1 on button_hot; the open title's on select */
    CHECK(w2_txt_fg("Open...") == GY__T.text && w2_txt_fg("Ctrl+O") == GY__T.text, "the hot row's text is not GY__T.text");
    CHECK(contrast(GY__T.text, GY__T.button_hot) >= 4.5 && contrast(GY__T.text, GY__T.select) >= 4.5 && contrast(GY__T.text, GY__T.button_down) >= 4.5,
          "text on a fill under 4.5 : 1 (%.2f %.2f %.2f)", contrast(GY__T.text, GY__T.button_hot), contrast(GY__T.text, GY__T.select), contrast(GY__T.text, GY__T.button_down));
    LOG("unfilled on tip: text %.2f, text_dim %.2f, accent %.2f; ", contrast(GY__T.text, GY__T.tip), contrast(GY__T.text_dim, GY__T.tip), contrast(GY__T.accent, GY__T.tip));
    CHECK(gy__test_theme || (contrast(GY__T.text, GY__T.tip) >= 4.5 && contrast(GY__T.text_dim, GY__T.tip) >= 4.5 && contrast(GY__T.accent, GY__T.tip) >= 3.0),
          "an unfilled pair is under its ratio");   /* the theme of today (the 11-23 theme's text_dim on tip is 4.41 : 1) */
    CHECK(w2_txt_fg("File") == GY__T.text, "the open title's text is not GY__T.text");
    gy__c.high_contrast = 1; w2_ui();
    CHECK(w2_txt_fg("Open...") == GY__T.accent_text && w2_txt_fg("Ctrl+O") == GY__T.accent_text && w2_txt_fg("File") == GY__T.accent_text,
          "in high contrast the filled parts are not accent_text");
    gy__c.high_contrast = 0; w2_ui();
    /* a submenu's shadow is drawn with clip 0 */
    w2_hover_txt("Recent");
    CHECK(gy__c.mlev[1].id && gy__c.inst[gy__c.mlev[1].first].col0 == GY__T.shadow && gy__c.inst[gy__c.mlev[1].first].clip == 0,
          "the submenu's shadow is not the first instance of its level with clip 0");
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    CHECK(w2_closed(), "Esc x3 did not close everything");
    /* a first opening by Alt+letter of a menu whose first row is a divider and second disabled: sel lands on the third */
    gy_shutdown();
    if (!w2_open(800, 600)) return 0;
    M.first_div = 1; frames(w2_ui, 2);
    w2_key(GY_MOD_ALT, 'F'); frames(w2_ui, 2);
    CHECK(gy__c.mb.mode == 2 && L->sel == 2, "Alt+F on a first-divider menu: sel %d, want 2", L->sel);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    M.first_div = 0;
    /* the picture: File open with every kind, Wrap on, Large chosen, the mouse on Open */
    M.wrap = 1; M.size = 1;
    w2_title_click(0);
    w2_hover_txt("Open...");
    return 1;
}
/* w2_pick_mouse: picks by mouse, the toggle, the switch, the click outside, the mouse highlight */
static int t_w2_pick_mouse(void) {
    gy__mlev *L = &gy__c.mlev[0];
    int lg;
    gy__ir mr;
    if (!w2_open(800, 600)) return 0;
    w2_title_click(0); w2_click_txt("Open...");
    CHECK(M.pick[MP_OPEN] == 1 && !gy__c.popup_id && w2_closed(), "Open: %d picks, popup %x", M.pick[MP_OPEN], gy__c.popup_id);
    w2_title_click(0); w2_click_txt("Wrap");
    CHECK(M.wrap == 1 && M.pick[MP_WRAP] == 1 && w2_closed(), "Wrap: %d, %d picks", M.wrap, M.pick[MP_WRAP]);
    w2_title_click(0); w2_click_txt("Large");
    CHECK(M.size == 1 && w2_closed(), "Large: size %d", M.size);
    w2_title_click(0); w2_title_click(0);
    CHECK(w2_closed(), "two clicks on File left it open");
    w2_title_click(0); w2_hover_txt("New");
    gy_input_mouse(L->r.x + GY__S.radius / 2 + 1, L->r.y + L->r.h - 2); frames(w2_ui, 2);
    CHECK(L->sel == -1 && w2_fills(GY__T.button_hot, L->r) == 0, "the mouse on the padding left row %d filled", L->sel);
    w2_title_click(0);
    w2_key(GY_MOD_ALT, 'F'); frames(w2_ui, 2);
    gy_input_mouse(700, 550); frames(w2_ui, 2);
    CHECK(L->sel == 0 && w2_fills(GY__T.button_hot, L->r) == 1, "opened by Alt+F, the mouse away: sel %d", L->sel);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_title_click(0);
    mr = w2_txt("Open...");
    gy_input_mouse(W2CX(mr), W2CY(mr)); w2_ui(); gy_input_button(0, 1); frames(w2_ui, 2);
    CHECK(w2_fills(GY__T.button_down, L->r) == 1, "a held press on Open draws no button_down row");
    gy_input_mouse(700, 550); w2_ui(); gy_input_button(0, 0); frames(w2_ui, 2);
    CHECK(M.pick[MP_OPEN] == 1 && gy__c.mb.mode == 2, "a release off the row picked it or closed the menu");
    gy_input_mouse(W2CX(gy__c.mb.top_r[1]), W2CY(gy__c.mb.top_r[1])); frames(w2_ui, 2);
    CHECK(gy__c.mb.mode == 2 && gy__c.mb.hot == 1, "the mouse onto Edit did not switch (hot %d)", gy__c.mb.hot);
    lg = w2_leaf_of("Main");
    click_at(w2_ui, gy__c.tn[lg].r.x + gy__c.tn[lg].r.w - 12, gy__c.tn[lg].r.y + gy__c.tn[lg].r.h - 12);
    CHECK(w2_closed() && !gy__c.popup_id, "a click outside left a menu open");
    M.combo_on = 1; frames(w2_ui, 2);
    w2_title_click(0);
    w2_click_txt("One");
    CHECK(gy__c.mb.mode == 0 && gy__c.popup_id && gy__c.popup_kind == GY__POP_COMBO, "opening the combo did not close File (mode %d kind %d)", gy__c.mb.mode, gy__c.popup_kind);
    return 1;
}
/* w2_submenu: submenus by mouse, the hand-over delay, the flip and the layer order, the depth limit */
static int t_w2_submenu(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir l0, l2;
    unsigned t;
    int x, y;
    uint32_t px;
    if (!w2_open(800, 600)) return 0;
    w2_title_click(0); w2_hover_txt("Recent");
    CHECK(L[1].id && L[1].r.x > L[0].r.x, "Recent did not open at once on the right (%x, x %d)", L[1].id, L[1].r.x);
    w2_hover_txt("More");
    CHECK(L[2].id, "More did not open");
    w2_hover_txt("New");
    t = g_now;
    CHECK(L[0].want && gy_get_stats().next_wake_ms == t + GY__MENU_DELAY, "the hand-over asked wake %u, want %u", gy_get_stats().next_wake_ms, t + GY__MENU_DELAY);
    tick(GY__MENU_DELAY - 1); w2_ui();
    CHECK(L[1].id, "Recent closed before 300 ms");
    tick(1); frames(w2_ui, 2);
    CHECK(!L[1].id && !L[2].id && !L[0].child && gy__c.mb.mode == 2, "Recent still open after 300 ms");
    w2_hover_txt("Recent"); w2_hover_txt("New");
    gy_input_mouse(L[1].r.x + L[1].r.w / 2, L[1].r.y + 2); frames(w2_ui, 2);
    tick(400); frames(w2_ui, 2);
    CHECK(L[1].id && !L[0].want, "the mouse over the submenu did not cancel the hand-over");
    /* seven nested levels: the seventh is refused */
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    M.deep = 1; frames(w2_ui, 2);
    w2_key(GY_MOD_ALT, 'F'); frames(w2_ui, 2);
    for (x = 0; x < 6; x++) { w2_key(0, 'D'); frames(w2_ui, 2); }
    CHECK(L[5].id && strstr(gy_last_error(), "6 levels at most"), "six levels: depth 5 %x, error \"%s\"", L[5].id, gy_last_error());
    w2_key(0, 'B'); frames(w2_ui, 2);
    CHECK(M.pick[MP_DEEP] == 1 && w2_closed(), "the row at depth 5 was not picked (%d)", M.pick[MP_DEEP]);
    M.deep = 0;
    /* the flip: a window 420 wide; More opens to the left over its parents, on its own layer */
    gy_shutdown();
    if (!w2_open(420, 600)) return 0;
    w2_title_click(0); w2_hover_txt("Recent"); w2_hover_txt("More");
    l0 = L[0].r; l2 = L[2].r;
    CHECK(L[2].id && l2.x + l2.w <= 420 && l2.x < L[1].r.x, "More is at x %d w %d (Recent at %d)", l2.x, l2.w, L[1].r.x);
    x = l2.x + l2.w / 2; y = l2.y + GY__S.radius / 2 + 1;
    CHECK(x >= l0.x && x < l0.x + l0.w && y >= l0.y && y < l0.y + l0.h, "no overlap with File's drop-down to test (%d,%d)", x, y);
    gy_input_mouse(x, y); frames(w2_ui, 2);
    px = gy_pixels()[y * gy_width() + x];
    CHECK((px & 0xFFFFFF) == (GY__T.tip & 0xFFFFFF), "the pixel at the overlap is %06x, not the submenu's ground %06x", px & 0xFFFFFF, GY__T.tip & 0xFFFFFF);
    CHECK(L[0].hot_id == 0 && L[1].hot_id == 0, "a parent row under the submenu is hot (%x, %x)", L[0].hot_id, L[1].hot_id);
    CHECK(L[2].id, "More closed when the mouse went over it");
    return 1;
}
/* w2_f10: F10 and the keys in the bar and in menus */
static int t_w2_f10(void) {
    gy__mbar *B = &gy__c.mb;
    gy__mlev *L = gy__c.mlev;
    int i;
    LRESULT res;
    if (!w2_open(800, 600)) return 0;
    w2_key(0, GY_KEY_F10);
    CHECK(B->mode == 1 && B->hot == 0, "F10: mode %d hot %d", B->mode, B->hot);
    for (i = 0; i < 4; i++) w2_key(0, GY_KEY_RIGHT);
    CHECK(B->hot == 0, "Right x4 gave %d", B->hot);
    w2_key(0, GY_KEY_LEFT);
    CHECK(B->hot == 3, "Left gave %d (Help is 3)", B->hot);
    w2_key(0, GY_KEY_DOWN);
    CHECK(B->mode == 2 && B->hot == 3 && L[0].sel == 0, "Down: mode %d hot %d sel %d", B->mode, B->hot, L[0].sel);
    w2_key(0, GY_KEY_ESC);
    CHECK(B->mode == 1, "Esc in Help: mode %d", B->mode);
    w2_key(0, GY_KEY_ESC);
    CHECK(B->mode == 0, "Esc at the bar: mode %d", B->mode);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER);
    CHECK(B->mode == 2 && B->hot == 0 && L[0].sel == 0, "F10 Enter: mode %d sel %d", B->mode, L[0].sel);
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_DOWN);
    CHECK(L[0].sel == 3, "Down x2 over the divider: sel %d, want 3 (Recent)", L[0].sel);
    w2_key(0, GY_KEY_END);
    CHECK(L[0].sel == 9, "End: sel %d, want 9 (Quit, not the disabled Export)", L[0].sel);
    w2_key(0, GY_KEY_HOME);
    CHECK(L[0].sel == 0, "Home: sel %d", L[0].sel);
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_RIGHT);
    CHECK(L[1].id && L[1].sel == 0, "Right on Recent: depth 1 %x sel %d", L[1].id, L[1].sel);
    w2_key(0, GY_KEY_LEFT);
    CHECK(!L[1].id && B->mode == 2 && L[0].id, "Left in Recent: depth 1 %x", L[1].id);
    w2_key(0, GY_KEY_HOME); w2_key(0, GY_KEY_RIGHT);
    CHECK(B->hot == 1 && B->mode == 2, "Right on a plain row: hot %d", B->hot);
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    CHECK(M.pick[MP_COPY] == 1 && w2_closed(), "Enter on Copy: %d", M.pick[MP_COPY]);
    /* another menu's facts: Edit's Undo disabled; File's facts at depth 0, then Right + Enter in one frame */
    M.undo_off = 1; frames(w2_ui, 2);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER);
    M.pick[MP_COPY] = 0;
    gy_input_key(GY_KEY_RIGHT, 1); gy_input_key(GY_KEY_ENTER, 1); w2_ui(); gy_input_key(GY_KEY_RIGHT, 0); gy_input_key(GY_KEY_ENTER, 0); frames(w2_ui, 3);
    CHECK(M.pick[MP_COPY] == 1 && M.pick[MP_UNDO] == 0 && w2_closed(), "Right + Enter: Copy %d, Undo %d, closed %d", M.pick[MP_COPY], M.pick[MP_UNDO], w2_closed());
    /* the same at depth 1: Recent's facts there, then Tools (first row disabled) by Right + Enter */
    M.tools = 1; frames(w2_ui, 2);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_RIGHT); w2_key(0, GY_KEY_LEFT);
    w2_key(0, GY_KEY_DOWN);
    CHECK(L[0].sel == 4, "the highlight is on %d, want 4 (Tools)", L[0].sel);
    gy_input_key(GY_KEY_RIGHT, 1); gy_input_key(GY_KEY_ENTER, 1); w2_ui(); gy_input_key(GY_KEY_RIGHT, 0); gy_input_key(GY_KEY_ENTER, 0); frames(w2_ui, 3);
    CHECK(M.pick[MP_TRUN] == 1 && M.pick[MP_TOFF] == 0 && w2_closed(), "Tools by Right + Enter: Run %d, the disabled row %d", M.pick[MP_TRUN], M.pick[MP_TOFF]);
    M.tools = 0; M.undo_off = 0; frames(w2_ui, 2);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_F10);
    CHECK(B->mode == 0, "F10 twice: mode %d", B->mode);
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER);
    (void)gy__handle(NULL, WM_KILLFOCUS, 0, 0, &res); frames(w2_ui, 2);
    CHECK(w2_closed() && !gy__c.popup_id, "a focus loss left File open");
    w2_key(0, GY_KEY_F10);                     /* the picture: the bar has the keys, File highlighted */
    return 1;
}
/* w2_alt: the lone Alt tap, Alt letters, the same-frame keys, the cues */
static int t_w2_alt(void) {
    gy__mbar *B = &gy__c.mb;
    gy__mlev *L = gy__c.mlev;
    int m0, k, n;
    if (!w2_open(800, 600)) return 0;
    w2_alt_tap();
    CHECK(B->mode == 1, "a lone Alt tap: mode %d", B->mode);
    w2_key(0, GY_KEY_ESC);
    gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key('X', 1); w2_ui(); gy_input_key('X', 0); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0 && M.keys[MK_ALT_X] == 1, "Alt+X: mode %d, the app saw it %d times", B->mode, M.keys[MK_ALT_X]);
    gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_button(0, 1); w2_ui(); gy_input_button(0, 0); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0, "Alt with a press: mode %d", B->mode);
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(GY_KEY_CTRL, 0); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0, "AltGr (Ctrl up first): mode %d", B->mode);
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(GY_KEY_ALT, 0); gy_input_key(GY_KEY_CTRL, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0, "AltGr (Alt up first): mode %d", B->mode);
    gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(GY_KEY_ALT, 1); gy_input_button(0, 1); w2_ui(); gy_input_button(0, 0); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0, "a held Alt's repeat after a press: mode %d", B->mode);
    gy_input_key(GY_KEY_ALT, 1); w2_ui(); gy_input_key(VK_SNAPSHOT, 0); w2_ui(); gy_input_key(GY_KEY_ALT, 0); frames(w2_ui, 2);
    CHECK(B->mode == 0, "Alt+PrintScreen (only a key-up of VK_SNAPSHOT) ended in a tap: mode %d", B->mode);   /* BENCH w2a follow-up */
    w2_alt_tap();
    CHECK(B->mode == 1, "a lone Alt tap after Alt+PrintScreen: mode %d", B->mode);
    w2_key(0, GY_KEY_ESC);
    /* the same-frame keys: the edit box has the caret; Alt+F, Down and a typed 'o' in one frame on a never-opened File */
    w2_click_txt("x");
    CHECK(gy__c.focus, "the edit box did not take the caret");
    k = gy__c.focus;
    gy_input_key(GY_KEY_ALT, 1); gy_input_key('F', 1); gy_input_key('F', 0); gy_input_key(GY_KEY_ALT, 0); gy_input_key(GY_KEY_DOWN, 1); gy_input_char('o');
    w2_ui(); gy_input_key(GY_KEY_DOWN, 0); frames(w2_ui, 3);
    CHECK(B->mode == 2 && B->hot == 0 && L[0].sel == 1, "Alt+F Down 'o' in one frame: mode %d sel %d", B->mode, L[0].sel);
    CHECK(!strcmp(M.text, "x") && (int)gy__c.focus == k, "the edit box got a key: \"%s\"", M.text);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_input_key(GY_KEY_ALT, 1); gy_input_key('F', 1); gy_input_key('F', 0); gy_input_key(GY_KEY_ALT, 0); gy_input_key(GY_KEY_DOWN, 1);
    w2_ui(); gy_input_key(GY_KEY_DOWN, 0); frames(w2_ui, 3);
    CHECK(L[0].sel == 1, "measured File: Alt+F Down gave sel %d", L[0].sel);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    /* another menu's facts: Edit measured, then File, then Alt+E and Enter in one frame */
    M.undo_off = 1; frames(w2_ui, 2);
    w2_key(GY_MOD_ALT, 'E'); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(GY_MOD_ALT, 'F'); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    m0 = gy__test_menu_measure;
    gy_input_key(GY_KEY_ALT, 1); gy_input_key('E', 1); gy_input_key('E', 0); gy_input_key(GY_KEY_ALT, 0); gy_input_key(GY_KEY_ENTER, 1);
    w2_ui(); gy_input_key(GY_KEY_ENTER, 0); frames(w2_ui, 3);
    CHECK(M.pick[MP_COPY] == 1 && M.pick[MP_UNDO] == 0 && gy__test_menu_measure == m0, "Alt+E Enter: Copy %d, Undo %d, measures %d", M.pick[MP_COPY], M.pick[MP_UNDO], gy__test_menu_measure - m0);
    M.undo_off = 0; frames(w2_ui, 2);
    /* a title click and a Down in one pass: the Down goes to the menu */
    gy_input_mouse(W2CX(B->top_r[0]), W2CY(B->top_r[0])); w2_ui(); gy_input_button(0, 1); w2_ui();
    gy_input_button(0, 0); gy_input_key(GY_KEY_DOWN, 1); w2_ui(); gy_input_key(GY_KEY_DOWN, 0); frames(w2_ui, 2);
    CHECK(B->mode == 2 && L[0].sel == 0 && M.keys[MK_DOWN] == 0, "a click and Down in one pass: sel %d, the app saw Down %d", L[0].sel, M.keys[MK_DOWN]);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_unfocus(); frames(w2_ui, 2);
    w2_key(GY_MOD_ALT, 'E');
    CHECK(B->mode == 2 && B->hot == 1, "Alt+E: mode %d hot %d", B->mode, B->hot);
    w2_key(0, 'U');
    CHECK(M.pick[MP_CUT] == 1 && w2_closed(), "u in Edit: Cut %d", M.pick[MP_CUT]);
    w2_key(GY_MOD_ALT, 'E'); w2_key(0, 'C');
    CHECK(M.pick[MP_COPY] == 2 && w2_closed(), "c in Edit: Copy %d (Clear has its letter on e)", M.pick[MP_COPY]);
    w2_key(GY_MOD_ALT | GY_MOD_CTRL, 'E');
    CHECK(B->mode == 0, "Ctrl+Alt+E opened a menu");
    M.two_e = 1; frames(w2_ui, 2);
    w2_key(GY_MOD_ALT, 'E'); w2_key(0, 'E');
    k = L[0].sel;
    w2_key(0, 'E');
    CHECK(L[0].sel != k && L[0].sel >= 4 && M.pick[MP_CLEAR] + M.pick[MP_E1] + M.pick[MP_E2] == 0 && B->mode == 2, "two e rows: sel %d then %d, a pick", k, L[0].sel);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    M.two_e = 0; frames(w2_ui, 2);
    /* the cues: none at rest; one per live title with Alt held; per row in a menu after F10 */
    CHECK(w2_under(GY__T.text) == 0, "%d underlines at rest", w2_under(GY__T.text));
    w2_key(0, GY_KEY_F10); w2_key(0, GY_KEY_ENTER);
    n = w2_under(GY__T.text);
    CHECK(n == 4 + 6, "%d underlines with File open after F10, want 10 (4 titles, 6 rows)", n);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_input_key(GY_KEY_ALT, 1); frames(w2_ui, 2);
    CHECK(w2_under(GY__T.text) == 4, "%d underlines with Alt held, want 4", w2_under(GY__T.text));
    return 1;                                  /* the picture: Alt held, the cues on */
}
/* w2_clash: menu letters through the clash check */
static int t_w2_clash(void) {
    gy__mbar *B = &gy__c.mb;
    char a[512], b[512], k[1024];
    int i, own[2];
    if (!w2_open(800, 600)) return 0;
    for (i = 0; i < GY__TA_COUNT; i++) CHECK(gy__c.tkeys[i] == gy__tkey_def[i], "tile key %s changed with the bar", gy__tkey_names[i]);
    CHECK(!gy__c.banner[0], "a banner with the default keys: %s", gy__c.banner);
    gy_tiles_save(a, sizeof a);
    w2_key(GY_MOD_ALT, 'F');
    gy_tiles_save(b, sizeof b);
    CHECK(B->mode == 2 && B->hot == 0 && !strcmp(a, b), "Alt+F: mode %d, the layout %s", B->mode, b);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    CHECK(gy_tile_keys_load("flip=Alt+F"), "the old line did not load");
    frames(w2_ui, 2);
    gy_tile_keys_save(k, sizeof k);
    CHECK(gy__c.tkeys[GY__TA_FLIP] == 0 && strstr(k, "flip=none;") && strstr(gy__c.banner, "flip (Alt+F) is the File menu's letter"), "flip=Alt+F: %x, banner \"%s\"", gy__c.tkeys[GY__TA_FLIP], gy__c.banner);
    CHECK(gy_tile_keys_load("flip=Alt+Shift+F") && gy__c.tkeys[GY__TA_FLIP] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'F'), "flip did not come back");
    CHECK(gy_tile_keys_load("flip=Alt+F") && gy__c.tkeys[GY__TA_FLIP] == 0, "flip=Alt+F again stayed on");
    gy_shutdown();
    if (!w2_open(800, 600)) return 0;
    M.zoom_menu = 1; frames(w2_ui, 3);
    CHECK(gy__c.tkeys[GY__TA_ZOOM] == gy__tkey_def[GY__TA_ZOOM] && !gy__c.banner[0], "the Zoom menu turned the zoom key off: %s", gy__c.banner);
    w2_key(GY_MOD_ALT, 'Z');
    CHECK(B->mode == 2 && B->hot == 1, "Alt+Z did not open Zoom (hot %d)", B->hot);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_tile_focus("Main"); frames(w2_ui, 2);
    w2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'Z');
    CHECK(gy__c.tzoom >= 0, "Alt+Shift+Z did not zoom with the Zoom menu");
    w2_key(GY_MOD_ALT | GY_MOD_SHIFT, 'Z');
    CHECK(gy_tile_keys_load("zoom=Alt+Z") && gy__c.tkeys[GY__TA_ZOOM] == 0 && strstr(gy__c.banner, "zoom (Alt+Z) is the Zoom menu's letter")
          && strstr(gy_last_error(), "zoom (Alt+Z)"), "zoom=Alt+Z: banner \"%s\"", gy__c.banner);
    gy_shutdown();
    if (!w2_open(800, 600)) return 0;
    M.digit_top = 1; frames(w2_ui, 3);
    i = w2_top_of("2 Recent");
    CHECK(i == 4 && B->keys[i] == 0 && B->tlet[i] == '2' && !gy__c.banner[0], "the digit title: index %d key %x", i, i >= 0 ? B->keys[i] : -1);
    w2_key(GY_MOD_ALT, '2');
    CHECK(B->mode == 0 && M.keys[MK_ALT_2] == 1, "Alt+2 opened a menu or did not reach the app (%d)", M.keys[MK_ALT_2]);
    w2_key(0, GY_KEY_F10); w2_key(0, '2');
    CHECK(B->mode == 2 && B->hot == 4, "F10 then 2: mode %d hot %d", B->mode, B->hot);
    w2_key(0, '2');
    CHECK(M.pick[MP_TWO] == 1 && w2_closed(), "2 in the open menu: %d", M.pick[MP_TWO]);
    M.digit_top = 0; frames(w2_ui, 3);
    own[0] = GY_KEYCODE(GY_MOD_ALT, 'E');
    gy_keys_owned(own, 1);
    CHECK((B->off >> 1 & 1) && !gy__c.banner[0] && strstr(gy_last_error(), "Alt+E for Edit is one of the app's own keys"), "owned Alt+E: off %x, error \"%s\"", B->off, gy_last_error());
    w2_key(GY_MOD_ALT, 'E');
    CHECK(B->mode == 0 && M.keys[MK_ALT_E] == 1, "owned Alt+E opened Edit or missed the app");
    gy_input_key(GY_KEY_ALT, 1); frames(w2_ui, 2);
    CHECK(w2_under(GY__T.text) == 3, "with Alt held and E owned: %d underlines, want 3", w2_under(GY__T.text));
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_ALT, 0); gy_input_key(GY_KEY_SHIFT, 0); frames(w2_ui, 2);   /* Shift before the Alt up: no tap */
    CHECK(B->mode == 0, "the Alt release was a tap after Shift");
    w2_key(0, GY_KEY_F10); w2_key(0, 'E');
    CHECK(B->mode == 2 && B->hot == 1, "F10 then e did not open Edit");
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_keys_owned(NULL, 0);
    w2_key(GY_MOD_ALT, 'E');
    CHECK(B->off == 0 && B->mode == 2 && B->hot == 1, "Alt+E did not come back (off %x)", B->off);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    own[0] = GY_KEYCODE(0, GY_KEY_F10);
    gy_keys_owned(own, 1);
    w2_key(0, GY_KEY_F10);
    CHECK(B->mode == 0 && M.keys[MK_F10] == 1 && !gy__c.banner[0], "owned F10: mode %d, the app saw it %d", B->mode, M.keys[MK_F10]);
    w2_alt_tap();
    CHECK(B->mode == 1, "owned F10: the Alt tap did not work");
    w2_key(0, GY_KEY_ESC);
    own[1] = GY_KEYCODE(0, GY_KEY_ALT);
    gy_keys_owned(own, 2);
    CHECK(!gy__c.banner[0] && strstr(gy_last_error(), "F10 and the Alt key are both the app's own keys"), "both owned: error \"%s\"", gy_last_error());
    w2_key(0, GY_KEY_F10);
    CHECK(B->mode == 1 && M.keys[MK_F10] == 1, "both owned: F10 mode %d", B->mode);
    w2_key(0, GY_KEY_ESC);
    w2_alt_tap();
    CHECK(B->mode == 0, "both owned: the tap entered mode %d", B->mode);
    gy_keys_owned(NULL, 0);
    M.dup_f = 1; frames(w2_ui, 3);
    i = w2_top_of("Format");
    CHECK(i == 4 && B->keys[i] == 0 && B->tlet[i] == 'F' && strstr(gy_last_error(), "two menus use the same letter"), "two F menus: key %x error \"%s\"", i >= 0 ? B->keys[i] : -1, gy_last_error());
    w2_key(GY_MOD_ALT, 'F');
    CHECK(B->mode == 2 && B->hot == 0, "Alt+F with two F menus: hot %d", B->hot);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(0, GY_KEY_F10); w2_key(0, 'F');     /* two titles with F: each press highlights the next of them after hot, none opens */
    CHECK(B->hot == 4 && B->mode == 1, "F10 f: hot %d mode %d", B->hot, B->mode);
    w2_key(0, 'F');
    CHECK(B->hot == 0 && B->mode == 1, "F10 f f: hot %d mode %d", B->hot, B->mode);
    w2_key(0, GY_KEY_ESC);
    gy_shutdown();                             /* an ini from before W2a.0 (BENCH w2a follow-up): close=Alt+W, next_tab=Alt+T */
    if (!w2_open(800, 600)) return 0;
    M.win_tools = 1; frames(w2_ui, 3);
    CHECK(gy__c.tkeys[GY__TA_CLOSE] == gy__tkey_def[GY__TA_CLOSE] && gy__c.tkeys[GY__TA_TAB] == gy__tkey_def[GY__TA_TAB] && !gy__c.banner[0],
          "the Window and Tools menus changed the default keys: %s", gy__c.banner);
    CHECK(gy_tile_keys_load("close=Alt+W;next_tab=Alt+T"), "the old line did not load");
    frames(w2_ui, 2);
    gy_tile_keys_save(k, sizeof k);
    CHECK(gy__c.tkeys[GY__TA_CLOSE] == 0 && gy__c.tkeys[GY__TA_TAB] == 0 && strstr(k, "close=none;") && strstr(k, "next_tab=none;"),
          "the old keys stayed on: close %x next_tab %x, saved \"%s\"", gy__c.tkeys[GY__TA_CLOSE], gy__c.tkeys[GY__TA_TAB], k);
    CHECK(strstr(gy_last_error(), "menu's letter") && gy__c.banner[0], "no banner for the old keys (error \"%s\")", gy_last_error());
    w2_key(GY_MOD_ALT, 'W');
    CHECK(B->mode == 2 && !strcmp(B->names[B->hot], "Window"), "Alt+W did not open Window (mode %d hot %d)", B->mode, B->hot);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(GY_MOD_ALT, 'T');
    CHECK(B->mode == 2 && !strcmp(B->names[B->hot], "Tools"), "Alt+T did not open Tools (mode %d hot %d)", B->mode, B->hot);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    CHECK(gy_tile_keys_load("close=Alt+Shift+X;next_tab=Alt+Shift+N") && gy__c.tkeys[GY__TA_CLOSE] == gy__tkey_def[GY__TA_CLOSE]
          && gy__c.tkeys[GY__TA_TAB] == gy__tkey_def[GY__TA_TAB], "the new keys did not come back");
    return 1;
}

/* w2_queue: nothing leaks under an open menu, Ctrl and the other Alt keys reach the app, no stray menu mode */
static int t_w2_queue(void) {
    gy__mbar *B = &gy__c.mb;
    uint32_t kf, fo;
    int i, lg, tf, used;
    if (!w2_open(800, 600)) return 0;
    /* part 1: an edit box has the caret */
    w2_click_txt("x");
    fo = gy__c.focus; kf = gy__c.kfocus;
    CHECK(fo, "the edit box has no caret");
    w2_key(0, GY_KEY_F10);
    w2_key(0, GY_KEY_UP); w2_key(0, 'U'); type(w2_ui, "ab"); w2_key(0, GY_KEY_BACK); w2_key(0, GY_KEY_DELETE); w2_key(0, GY_KEY_PGDN);
    type(w2_ui, "-"); gy_input_char(0xE9); w2_ui(); w2_key(0, GY_KEY_TAB);
    w2_key(GY_MOD_CTRL, 'V'); w2_key(GY_MOD_CTRL, 'X'); w2_key(GY_MOD_CTRL, 'A'); w2_key(GY_MOD_CTRL, GY_KEY_BACK); w2_key(GY_MOD_CTRL, GY_KEY_DELETE);
    CHECK(!strcmp(M.text, "x") && gy__c.focus == fo && gy__c.kfocus == kf, "under the bar the edit box changed: \"%s\", focus %x kfocus %x", M.text, gy__c.focus, gy__c.kfocus);
    CHECK(B->mode >= 1, "the keys ended menu mode (%d)", B->mode);
    for (i = 0; i < 20; i++) gy_input_key(GY_KEY_DOWN, 1);
    w2_ui(); gy_input_key(GY_KEY_DOWN, 0);
    for (i = used = 0; i < gy__c.nkev_last; i++) used += gy__c.kev_last[i].used;
    CHECK(used == gy__c.nkev_last && gy__c.nkev_last == 20, "%d of %d queued Downs were used", used, gy__c.nkev_last);
    frames(w2_ui, 2);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);   /* Up in mode 1 opened File: Esc to the bar, Esc out */
    CHECK(w2_closed(), "Esc did not end menu mode (%d)", B->mode);
    type(w2_ui, "ok");
    CHECK(!strcmp(M.text, "okx"), "after the menu the typing gave \"%s\" (the caret was before the x)", M.text);
    /* part 2: no caret */
    gy_shutdown();
    if (!w2_open(800, 600)) return 0;
    M.in_panel = 1; frames(w2_ui, 3);
    lg = w2_leaf_of("Main");
    click_at(w2_ui, gy__c.tn[lg].r.x + gy__c.tn[lg].r.w - 12, gy__c.tn[lg].r.y + gy__c.tn[lg].r.h - 12);
    CHECK(!gy__c.focus, "an edit box has the caret");
    tf = gy__c.tfocus;
    w2_key(0, GY_KEY_F10);
    CHECK(B->mode == 1, "F10 with the bar in a panel: mode %d", B->mode);
    w2_key(0, 'U');
    CHECK(M.ubtn == 0 && M.keys[MK_U] == 0, "U under the bar: button %d, app %d", M.ubtn, M.keys[MK_U]);
    for (i = 0; i < 20; i++) w2_key(0, GY_KEY_DOWN);
    CHECK(M.keys[MK_DOWN] == 0, "Down reached the app %d times", M.keys[MK_DOWN]);
    w2_key(0, GY_KEY_ESC);                     /* the first Down opened File: back to the bar */
    CHECK(B->mode == 1, "Esc after the Downs: mode %d", B->mode);
    w2_key(GY_MOD_CTRL, 'S');
    CHECK(M.keys[MK_CTRL_S] == 1 && B->mode == 1, "Ctrl+S in mode 1: %d, mode %d", M.keys[MK_CTRL_S], B->mode);
    w2_key(GY_MOD_ALT, GY_KEY_LEFT);
    CHECK(M.keys[MK_ALT_LEFT] == 1 && gy__c.tfocus == tf && B->mode == 1, "Alt+Left in mode 1: app %d, tfocus %d -> %d", M.keys[MK_ALT_LEFT], tf, gy__c.tfocus);
    w2_key(0, GY_KEY_BACK);
    CHECK(M.keys[MK_BACK] == 0, "Backspace reached the app in mode 1");
    w2_key(0, GY_KEY_ENTER);
    CHECK(B->mode == 2, "Enter in mode 1 did not open File");
    w2_key(GY_MOD_CTRL, 'S'); w2_key(GY_MOD_ALT, GY_KEY_LEFT);
    CHECK(M.keys[MK_CTRL_S] == 2 && M.keys[MK_ALT_LEFT] == 2 && gy__c.tfocus == tf && B->mode == 2, "Ctrl+S, Alt+Left in mode 2: %d %d, tfocus %d", M.keys[MK_CTRL_S], M.keys[MK_ALT_LEFT], gy__c.tfocus);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(GY_MOD_ALT, GY_KEY_LEFT);
    CHECK(gy__c.tfocus != tf, "after the menu Alt+Left did not move the tile focus");
    M.in_panel = 0; frames(w2_ui, 3);
    /* the stray tap: F10 (or a tap), a click into the edit box, typing */
    w2_key(0, GY_KEY_F10); w2_click_txt("x");
    CHECK(B->mode == 0 && gy__c.focus, "a click after F10: mode %d focus %x", B->mode, gy__c.focus);
    type(w2_ui, "ab");
    CHECK(strstr(M.text, "ab") && strlen(M.text) == 3, "typed after the click: \"%s\"", M.text);
    gy_unfocus(); frames(w2_ui, 2);
    w2_alt_tap(); { char t[64]; strcpy(t, M.text); w2_click_txt(t); }
    CHECK(B->mode == 0 && gy__c.focus, "a click after a tap: mode %d", B->mode);
    gy_unfocus(); frames(w2_ui, 2);
    {   LRESULT res;
        w2_key(0, GY_KEY_F10);
        (void)gy__handle(NULL, WM_KILLFOCUS, 0, 0, &res); (void)gy__handle(NULL, WM_SETFOCUS, 0, 0, &res); frames(w2_ui, 2);
        CHECK(B->mode == 0, "a focus loss and regain left mode %d", B->mode);
    }
    /* no stray mode when the bar goes */
    w2_key(0, GY_KEY_F10);
    M.no_bar = 1; w2_ui();
    CHECK(B->mode == 0, "F10 then a frame with no bar: mode %d", B->mode);
    i = M.keys[MK_DOWN]; w2_key(0, GY_KEY_DOWN);
    CHECK(M.keys[MK_DOWN] == i + 1, "with the bar gone Down did not reach the app");
    M.no_bar = 0; frames(w2_ui, 2);
    w2_title_click(0);
    M.no_bar = 1; w2_ui();
    CHECK(B->mode == 0 && !gy__c.popup_id, "File open then no bar: mode %d popup %x", B->mode, gy__c.popup_id);
    M.no_bar = 0; frames(w2_ui, 2);
    w2_title_click(0);
    M.no_file = 1; w2_ui();
    CHECK(B->mode == 0 && !gy__c.popup_id, "nobody drew File: mode %d", B->mode);
    M.no_file = 0; frames(w2_ui, 2);
    M.upopup = 2; w2_ui(); w2_ui();
    {   uint32_t up = gy__c.popup_id;
        CHECK(up, "the user popup did not open");
        w2_key(0, GY_KEY_F10);
        CHECK(B->mode == 0 && gy__c.popup_id == up, "F10 over a user popup: mode %d", B->mode);
        M.upopup = 0; frames(w2_ui, 2);
    }
    /* T5's focus follows the mouse: mode 1 keeps the tile focus (R9.2 item 12) */
    gy_tiles_options(GY_TILES_FOCUS_MOUSE | GY_TILES_FOCUS_BORDER);
    {   int lo = w2_leaf_of("Log"), ma = w2_leaf_of("Main");
        gy_input_mouse(W2CX(gy__c.tn[ma].body), W2CY(gy__c.tn[ma].body)); frames(w2_ui, 3);
        tf = gy__c.tfocus;
        w2_key(0, GY_KEY_F10);
        gy_input_mouse(W2CX(gy__c.tn[lo].body), W2CY(gy__c.tn[lo].body)); frames(w2_ui, 3);
        CHECK(gy__c.tfocus == tf && B->mode == 1, "a move in mode 1 moved the tile focus (%d -> %d)", tf, gy__c.tfocus);
        w2_key(0, GY_KEY_ESC);
    }
    return 1;
}
/* w2_context: right-click menus gain the rows and keys (the named behaviour change) */
static int t_w2_context(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir ca;
    uint32_t kf;
    int lg;
    if (!w2_open(800, 600)) return 0;
    M.ctx_on = 1; frames(w2_ui, 2);
    ca = w2_txt("Context area");
    w2_rclick(ca); frames(w2_ui, 2);
    CHECK(gy__c.mb.ctx && L[0].id == gy__c.popup_id && gy__c.popup_kind == GY__POP_CONTEXT, "the right-click menu is not W2's level 0");
    CHECK(L[0].r.w == gy__maxi(gy__px(200.0f / 15), gy__menu_w(&L[0])) && gy__state(gy__c.popup_id)->i1 == L[0].r.w, "the context width %d, the formula %d, the memo %d", L[0].r.w, gy__menu_w(&L[0]), gy__state(gy__c.popup_id)->i1);
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    CHECK(M.ctx_rad == 1 && M.pick[MP_CTX2] == 1 && w2_closed(), "Down Down Enter: radio %d", M.ctx_rad);
    w2_rclick(ca); w2_key(0, GY_KEY_END); w2_key(0, GY_KEY_RIGHT);
    CHECK(L[1].id && L[1].sel == 0, "Right on Sub: depth 1 %x sel %d", L[1].id, L[1].sel);
    w2_key(0, GY_KEY_ESC);
    CHECK(!L[1].id && L[0].id, "Esc in Sub closed more than Sub");
    w2_key(0, GY_KEY_LEFT);
    CHECK(L[0].id && gy__c.popup_id, "Left at depth 0 closed the context menu");
    w2_key(0, GY_KEY_ESC);
    CHECK(w2_closed() && !gy__c.popup_id, "Esc did not close the context menu");
    /* the keys under it with an edit box's caret */
    w2_click_txt("x");
    kf = gy__c.kfocus;
    w2_rclick(ca);
    CHECK(gy__c.focus && L[0].id, "the caret went or the menu did not open");
    w2_key(0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == kf && L[0].id, "Tab under the menu moved the focus or closed it");
    w2_key(0, GY_KEY_DOWN);
    CHECK(L[0].sel == 0, "Down: sel %d", L[0].sel);
    w2_key(0, GY_KEY_BACK); type(w2_ui, "-"); w2_key(GY_MOD_CTRL, 'A'); w2_key(GY_MOD_CTRL, GY_KEY_BACK);
    CHECK(!strcmp(M.text, "x") && L[0].id, "under the menu the edit box changed: \"%s\"", M.text);
    w2_key(0, GY_KEY_ESC);
    type(w2_ui, "-");
    CHECK(!strcmp(M.text, "-x"), "after Esc a typed '-' gave \"%s\" (the caret was before the x)", M.text);
    w2_key(0, GY_KEY_TAB);
    CHECK(gy__c.kfocus != kf, "after Esc Tab did not move the focus");
    /* no caret: Ctrl+S reaches the app while it is open */
    lg = w2_leaf_of("Main");
    click_at(w2_ui, gy__c.tn[lg].r.x + gy__c.tn[lg].r.w - 12, gy__c.tn[lg].r.y + gy__c.tn[lg].r.h - 12);
    w2_rclick(ca);
    w2_key(GY_MOD_CTRL, 'S');
    CHECK(M.keys[MK_CTRL_S] == 1 && L[0].id, "Ctrl+S under the menu: %d", M.keys[MK_CTRL_S]);
    w2_key(0, GY_KEY_F10);
    CHECK(w2_closed() && gy__c.mb.mode == 0 && M.keys[MK_F10] == 0, "F10 over the context menu: mode %d", gy__c.mb.mode);
    w2_rclick(ca); w2_alt_tap();
    CHECK(w2_closed() && gy__c.mb.mode == 0, "an Alt tap over the context menu: mode %d", gy__c.mb.mode);
    M.combo_on = 1; frames(w2_ui, 2);
    w2_rclick(ca); w2_click_txt("One");
    CHECK(gy__c.popup_kind == GY__POP_COMBO && gy__c.popup_id && !gy__c.mb.ctx, "the combo did not take the slot from the context menu");
    w2_key(0, GY_KEY_ESC);
    M.combo_on = 0; frames(w2_ui, 2);
    /* the picture: the menu open with its submenu */
    w2_rclick(ca); w2_hover_txt("Sub");
    CHECK(L[1].id, "Sub did not open by the mouse");
    return 1;
}
/* w2_kinds: W2 closes only its own popups */
static int t_w2_kinds(void) {
    gy__mbar *B = &gy__c.mb;
    uint32_t up;
    if (!w2_open(800, 600)) return 0;
    CHECK(GY__POP_MENU != GY__POP_CONTEXT && GY__POP_MENU != GY__POP_COMBO && GY__POP_MENU != GY__POP_USER && GY__POP_MENU != GY__POP_MORE, "kinds");
    M.upopup = 2; frames(w2_ui, 2);
    up = gy__c.popup_id;
    w2_key(0, GY_KEY_F10); w2_alt_tap();
    CHECK(B->mode == 0 && M.keys[MK_F10] == 1 && gy__c.popup_id == up, "over a user popup: mode %d, F10 seen %d", B->mode, M.keys[MK_F10]);
    w2_key(0, GY_KEY_DOWN);
    CHECK(M.keys[MK_DOWN] == 1, "a Down over the user popup did not reach the app");
    M.upopup = 0; frames(w2_ui, 2);
    M.combo_on = 1; frames(w2_ui, 2);
    w2_click_txt("One");
    CHECK(gy__c.popup_kind == GY__POP_COMBO && gy__c.popup_id, "the combo did not open");
    w2_key(0, GY_KEY_F10); w2_key(GY_MOD_ALT, 'F');
    CHECK(B->mode == 0 && gy__c.popup_kind == GY__POP_COMBO, "over a combo F10 / Alt+F: mode %d", B->mode);
    w2_key(0, GY_KEY_ESC);
    CHECK(!gy__c.popup_id, "Esc did not close the combo");
    w2_key(0, GY_KEY_F10);
    M.upopup = 2; frames(w2_ui, 2);
    CHECK(B->mode == 0 && gy__c.popup_id && gy__c.popup_kind == GY__POP_USER, "gy_popup_open in mode 1: mode %d kind %d", B->mode, gy__c.popup_kind);
    M.upopup = 0; gy_popup_close(); frames(w2_ui, 2);
    if (!gy__test_no_more) {                   /* G2's » list (BENCH w2a follow-up): F10 and the Alt tap refused, its keys its own */
        int L = w2_leaf_of("Main"), d0;
        CHECK(L >= 0, "no Main leaf");
        gy__c.tmore_leaf = L; gy__c.tmore_from = -1;
        gy__more_open(gy__id3(GY__K_MORE, L, 0), &gy__c.tmore_sel, 0);
        gy__ask(1); frames(w2_ui, 2);
        CHECK(gy__more_is_open(), "the » list did not open");
        w2_key(0, GY_KEY_F10); w2_alt_tap(); w2_key(GY_MOD_ALT, 'F');
        CHECK(B->mode == 0 && gy__more_is_open(), "over the » list F10 / Alt tap / Alt+F: mode %d, list open %d", B->mode, gy__more_is_open());
        d0 = M.keys[MK_DOWN];
        w2_key(0, GY_KEY_DOWN);
        CHECK(M.keys[MK_DOWN] == d0 && gy__more_is_open(), "a Down over the » list reached the app (%d) or closed it", M.keys[MK_DOWN] - d0);
        w2_key(0, GY_KEY_ESC);
        CHECK(!gy__more_is_open() && B->mode == 0, "Esc did not close the » list");
    }
    return 1;
}
/* w2_long: a menu taller than the window, in a scroll region */
static int t_w2_long(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir r;
    int i;
    if (!w2_open(800, 400)) return 0;
    M.view_rows = 70; frames(w2_ui, 2);
    w2_title_click(2);
    CHECK(L[0].id && L[0].scrolled && L[0].r.h <= 400 - 2 * GY__S.pad, "View: scrolled %d, h %d", L[0].scrolled, L[0].r.h);
    w2_key(0, GY_KEY_END);
    CHECK(L[0].sel == 63, "End stopped at %d, want 63 (the keys reach 64 rows)", L[0].sel);
    frames(w2_ui, 2);
    r = w2_txt("Row 63");
    CHECK(r.y >= L[0].r.y && r.y + r.h <= L[0].r.y + L[0].r.h, "row 63 is not inside the popup after End (y %d)", r.y);
    w2_key(0, GY_KEY_HOME); frames(w2_ui, 2);
    r = w2_txt("Row 0");
    CHECK(r.y >= L[0].r.y && r.y + r.h <= L[0].r.y + L[0].r.h, "row 0 is not inside after Home");
    gy_input_mouse(W2CX(L[0].r), W2CY(L[0].r));
    for (i = 0; i < 30; i++) { gy_input_wheel(-3); w2_ui(); }
    frames(w2_ui, 2);
    w2_click_txt("Row 68");
    CHECK(M.pick[MP_VIEW] == 1 && M.vlast == 68, "a click on row 68 picked %d (%d)", M.vlast, M.pick[MP_VIEW]);
    M.view_rows = 60; frames(w2_ui, 2);
    w2_title_click(2); w2_key(0, GY_KEY_END); frames(w2_ui, 2);   /* the picture: 60 rows at End */
    CHECK(L[0].sel == 59, "End in 60 rows: %d", L[0].sel);
    return 1;
}
/* w2_tiles_under_bar: the tile area and the fit see the bar */
static int w2_px_at(float em, float scale) {     /* gy__px at another scale: the px an em size gets there */
    float v = em * (float)gy__c.theme.font_px * scale + 0.5f;
    return (int)v - (v < (float)(int)v);
}
static int t_w2_tiles_under_bar(void) {
    gy__ir a, b;
    int h0, h1, t1;
    float s0, s75;
    if (!w2_open(800, 600)) return 0;
    s0 = gy__c.scale; s75 = s0 * 0.75f;          /* the px below come from the scale, so the test holds at any DPI */
    t1 = GY__TITLE_H;                            /* the bar at fit zoom 1 */
    gy_tile_rule("Log", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE });
    gy_tiles_reset(); frames(w2_ui, 3);
    a = gy__tile_area();
    h1 = gy__c.lmin_h;
    CHECK(gy__c.tn[w2_leaf_of("Log")].r.w == gy__dip(200), "the SIZE-locked Log is %d wide, want %d", gy__c.tn[w2_leaf_of("Log")].r.w, gy__dip(200));
    M.no_bar = 1; w2_ui();
    h0 = gy__c.lmin_h;
    CHECK(h1 == h0 + GY__TITLE_H, "lmin_h with the bar %d, without %d (the bar is %d): not on the same frame", h1, h0, GY__TITLE_H);
    frames(w2_ui, 2);
    b = gy__tile_area();
    CHECK(b.y == GY__S.pad / 2 && a.y == GY__S.pad / 2 + GY__TITLE_H && a.h == b.h - GY__TITLE_H, "the tile area with the bar %d,%d, without %d,%d", a.y, a.h, b.y, b.h);
    CHECK(gy__c.tn[w2_leaf_of("Log")].r.w == gy__dip(200), "without the bar Log is %d wide", gy__c.tn[w2_leaf_of("Log")].r.w);
    M.no_bar = 0; w2_ui();
    CHECK(gy__c.lmin_h == h1, "the bar came back: lmin_h %d, want %d on the same frame", gy__c.lmin_h, h1);
    {   /* the fit zoom below 1 (BENCH w2a follow-up): a 400 DIP SIZE-locked top tile; the smallest window that
           keeps it at fz 0.75 with no give-way holds the bar at 0.75 too, and one pixel less gives way */
        int H, hmin = 0, lh;
        gy__ir ar, lr;
        gy_tile_rule("Log", (gy_rule){ .side = GY_SIDE_TOP, .h = 400, .lock = GY_LOCK_SIZE });
        gy_tiles_reset(); frames(w2_ui, 3);
        for (H = (int)(440 * s0); H >= (int)(380 * s0); H--) {
            gy_offscreen(800, H); frames(w2_ui, 3);
            if (gy__c.fitz == 0.75f && gy__c.giveway == 1) hmin = H;
            if (gy__c.giveway < 1) break;
        }
        CHECK(hmin && H == hmin - 1, "no height kept fz 0.75 without give-way just above one that gave way (hmin %d, H %d)", hmin, H);
        lh = gy__c.lmin_h;
        CHECK(hmin >= (int)(lh * 0.75f) && hmin <= (int)(lh * 0.75f) + 2, "the smallest window %d px, want lmin_h %d at 0.75 (%d)", hmin, lh, (int)(lh * 0.75f));
        gy_offscreen(800, hmin); frames(w2_ui, 3);
        ar = gy__tile_area(); lr = gy__c.tn[w2_leaf_of("Log")].r;
        CHECK(GY__TITLE_H == w2_px_at(gy__c.theme.title, s75) && ar.y == GY__S.pad / 2 + GY__TITLE_H, "at fz 0.75 the bar is %d px (want %d) and the tile area starts at %d",
              GY__TITLE_H, w2_px_at(gy__c.theme.title, s75), ar.y);
        CHECK(lr.h == w2_px_at(400.0f / (float)gy__c.theme.font_px, s75) && ar.y + ar.h <= hmin, "at %d px: Log %d px high (want %d), the area ends at %d",
              hmin, lr.h, w2_px_at(400.0f / (float)gy__c.theme.font_px, s75), ar.y + ar.h);
        M.no_bar = 1; frames(w2_ui, 3);
        CHECK(gy__c.lmin_h == lh - t1, "without the bar lmin_h %d, want %d", gy__c.lmin_h, lh - t1);
        M.no_bar = 0; gy_offscreen(800, 600); frames(w2_ui, 3);
    }
    return 1;
}
/* w2_dirty: dirty tiles stay exact (the run_tiles method) */
static int w2_dirty_run(int on, int path, uint64_t *hs, int *n) {
    int i = 0;
    if (!w2_open(800, 600)) return 0;
    gy_tiles(on);
#define W2H() do { if (i < 64) hs[i++] = frame_hash(); } while (0)
    if (path == 0) {
        int k[] = { GY_KEY_F10, GY_KEY_RIGHT, GY_KEY_DOWN, GY_KEY_DOWN, GY_KEY_DOWN, GY_KEY_LEFT, GY_KEY_ENTER, GY_KEY_DOWN, GY_KEY_DOWN, GY_KEY_RIGHT, GY_KEY_ESC, GY_KEY_ESC, GY_KEY_ESC }, j;
        for (j = 0; j < (int)(sizeof k / sizeof k[0]); j++) { gy_input_key(k[j], 1); w2_ui(); W2H(); gy_input_key(k[j], 0); w2_ui(); W2H(); }
    } else {
        gy__ir t = gy__c.mb.top_r[0];
        gy_input_mouse(W2CX(t), W2CY(t)); w2_ui(); W2H(); gy_input_button(0, 1); w2_ui(); W2H(); gy_input_button(0, 0); w2_ui(); W2H(); w2_ui(); W2H();
        t = w2_txt("Recent"); gy_input_mouse(W2CX(t), W2CY(t)); w2_ui(); W2H(); w2_ui(); W2H(); w2_ui(); W2H();
        t = w2_txt("More"); gy_input_mouse(W2CX(t), W2CY(t)); w2_ui(); W2H(); w2_ui(); W2H(); w2_ui(); W2H();
        t = w2_txt("New"); gy_input_mouse(W2CX(t), W2CY(t)); w2_ui(); W2H(); tick(150); w2_ui(); W2H(); tick(150); w2_ui(); W2H(); w2_ui(); W2H();
    }
#undef W2H
    *n = i;
    return 1;
}
static int t_w2_dirty(void) {
    uint64_t on[64], off[64];
    int p, i, n1, n0;
    for (p = 0; p < 2; p++) {
        if (!w2_dirty_run(0, p, off, &n0)) return 0;
        gy_shutdown();
        if (!w2_dirty_run(1, p, on, &n1)) return 0;
        gy_shutdown();
        CHECK(n0 == n1, "path %d: %d and %d frames", p, n0, n1);
        for (i = 0; i < n1; i++) CHECK(on[i] == off[i], "path %d: frame %d differs between dirty tiles and a full redraw", p, i);
    }
    return w2_open(800, 600);
}
/* w2_idle: a menu open with nothing moving asks for no frame */
static int t_w2_idle(void) {
    int d0, i, ran = 0;
    if (!w2_open(800, 600)) return 0;
    w2_title_click(0); w2_hover_txt("Recent"); w2_hover_txt("More");
    frames(w2_ui, 3);
    d0 = gy_get_stats().frames_drawn;
    for (i = 0; i < 60; i++) {
        gy_stats s = gy_get_stats();
        tick(1000);
        if (s.next_wake_ms && (int)(g_now - s.next_wake_ms) >= 0) { w2_ui(); ran++; }
    }
    CHECK(gy_get_stats().frames_drawn == d0 && gy_get_stats().next_wake_ms == 0, "60 s at rest: %d frames drawn, %d run, wake %u", gy_get_stats().frames_drawn - d0, ran, gy_get_stats().next_wake_ms);
    w2_hover_txt("New");                       /* the hand-over: one wake, then none */
    CHECK(gy_get_stats().next_wake_ms, "the hand-over asked no wake");
    tick(400); frames(w2_ui, 2);
    CHECK(gy_get_stats().next_wake_ms == 0 && !gy__c.mlev[1].id, "after the hand-over: wake %u, Recent %x", gy_get_stats().next_wake_ms, gy__c.mlev[1].id);
    return 1;
}
/* w2_scale: every size from the em theme */
static int t_w2_scale(void) {
    static const float f[3] = { 1.0f, 1.25f, 2.0f };
    int i;
    for (i = 0; i < 3; i++) {
        gy__ir d;
        if (!w2_open(1200, 900)) return 0;
        gy_scale_set(f[i]); frames(w2_ui, 3);
        CHECK(gy__c.mb.bar.h == GY__TITLE_H, "%.2f: the bar is %d, want %d", (double)f[i], gy__c.mb.bar.h, GY__TITLE_H);
        w2_title_click(0);
        d = gy__c.mlev[0].r;
        CHECK(d.w >= gy__px(10.0f) && d.x == gy__c.mb.top_r[0].x && d.y == gy__c.mb.bar.y + gy__c.mb.bar.h, "%.2f: the drop-down %d,%d w %d", (double)f[i], d.x, d.y, d.w);
        CHECK(w2_txt("New").h > 0 && d.w == gy__menu_w(&gy__c.mlev[0]), "%.2f: the width %d, the formula %d", (double)f[i], d.w, gy__menu_w(&gy__c.mlev[0]));
        gy_shutdown();
    }
    if (!w2_open(800, 600)) return 0;
    M.ctx_on = 1; frames(w2_ui, 2);
    w2_rclick(w2_txt("Context area"));
    CHECK(gy__c.mlev[0].r.w >= gy__px(200.0f / 15), "the context menu is %d wide, under 200 DIP", gy__c.mlev[0].r.w);
    return 1;
}
#ifndef GUICY_NO_OVERLAY
/* w2_modal: a modal refuses the bar's keys and closes the menus; a right-click menu inside it works */
static int t_w2_modal(void) {
    gy__mbar *B = &gy__c.mb;
    if (!w2_open(800, 600)) return 0;
    M.modal_on = 1; M.modal_code = 1; M.ctx_in_modal = 1; frames(w2_ui, 3);
    CHECK(gy__c.nmodal == 1, "the modal did not open");
    w2_key(0, GY_KEY_F10); w2_alt_tap(); w2_key(GY_MOD_ALT, 'F');
    CHECK(B->mode == 0, "under a modal F10 / the tap / Alt+F gave mode %d", B->mode);
    w2_rclick(w2_txt("Modal button"));
    CHECK(gy__c.mb.ctx && gy__c.mlev[0].id, "the right-click menu in the modal did not open");
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    CHECK(M.ctx_chk == 1 && w2_closed(), "Down Enter in the modal's menu: check %d", M.ctx_chk);
    w2_rclick(w2_txt("Modal button")); w2_key(0, GY_KEY_END); w2_key(0, GY_KEY_RIGHT);
    CHECK(gy__c.mlev[1].id, "the submenu in the modal did not open");
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    gy_modal_close(); M.modal_on = 0; frames(w2_ui, 3);
    CHECK(gy__c.nmodal == 0, "the modal did not close");
    w2_title_click(0);
    M.modal_on = 1; M.modal_code = 1; frames(w2_ui, 2);
    CHECK(B->mode == 0 && !gy__c.popup_id, "a modal opened by code over File: mode %d popup %x", B->mode, gy__c.popup_id);
    gy_modal_close(); M.modal_on = 0; frames(w2_ui, 3);
    w2_key(0, GY_KEY_F10);
    M.modal_on = 1; M.modal_code = 1; frames(w2_ui, 2);
    CHECK(B->mode == 0, "a modal opened by code in mode 1: mode %d", B->mode);
    return 1;
}
/* w2_measure_blocks (BENCH w2a follow-up to w2_dropdown): the measure pass is rolled back with its input blocks,
   so the frame that measures a menu ends with the same blocks as a later frame that does not */
/* the button box of the inner window's "In window" (the smallest BOX of colour col round its text), and hot boxes on it */
static gy__ir w2_btn_box(gy_color col) {
    gy__ir t = w2_txt("In window"), bx = { 0, 0, 0, 0 };
    int i;
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        if (s->kind == GY__K_BOX && s->col0 == col && s->x0 <= W2CX(t) && s->x1 > W2CX(t) && s->y0 <= W2CY(t) && s->y1 > W2CY(t)
            && (!bx.w || (s->x1 - s->x0) * (s->y1 - s->y0) < bx.w * bx.h)) bx = (gy__ir){ s->x0, s->y0, s->x1 - s->x0, s->y1 - s->y0 };
    }
    return bx;
}
static int w2_hot_on(gy__ir bx) {
    int i, n = 0;
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        if (s->kind == GY__K_BOX && (s->col0 == GY__T.button_hot || s->col0 == GY__T.button_down) && s->x0 == bx.x && s->y0 == bx.y
            && s->x1 - s->x0 == bx.w && s->y1 - s->y0 == bx.h) n++;
    }
    return n;
}
static int t_w2_measure_blocks(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir bx;
    int m0, i, nb0, nb_meas = -1, hot_next = -1;
    gy__ir mb[GY__BLOCKS];
    int found = 0;
    if (!w2_open(800, 600)) return 0;
    M.window_on = 1; M.wopen = 1;                 /* an inner window under where Edit's drop-down will be */
    M.wr = (gy_rect){ (float)gy__c.mb.top_r[1].x - 10, 40, 300, 200 }; frames(w2_ui, 3);
    bx = w2_btn_box(GY__T.button);
    CHECK(bx.w > 0, "no button box round \"In window\"");
    gy_input_mouse(W2CX(bx), W2CY(bx)); frames(w2_ui, 2);
    CHECK(w2_hot_on(bx), "with no menu the button under the mouse is not hot: the check sees nothing");
    nb0 = gy__c.nblock_prev;                     /* the blocks before the level: the window's */
    m0 = gy__test_menu_measure;
    gy_input_key(GY_KEY_ALT, 1); gy_input_key('E', 1);   /* Alt+E with the mouse resting on the button: Edit's first opening */
    for (i = 0; i < 5 && hot_next < 0; i++) {
        int m = gy__test_menu_measure;
        w2_ui();
        if (i == 0) { gy_input_key('E', 0); gy_input_key(GY_KEY_ALT, 0); }
        if (nb_meas >= 0) hot_next = w2_hot_on(bx);   /* the pass after the measuring one */
        else if (gy__test_menu_measure > m) { nb_meas = gy__c.nblock_prev; memcpy(mb, gy__c.block_prev, sizeof mb); }
    }
    CHECK(gy__test_menu_measure - m0 == 1 && nb_meas >= 0 && hot_next >= 0, "Edit's first opening: %d measure passes", gy__test_menu_measure - m0);
    CHECK(nb_meas == nb0 + 1, "the measuring pass ends with %d blocks, want %d (before the level) + 1 (its true rect)", nb_meas, nb0);
    for (i = 0; i < nb_meas; i++) found += mb[i].x == L[0].r.x && mb[i].y == L[0].r.y && mb[i].w == L[0].r.w && mb[i].h == L[0].r.h;
    CHECK(found == 1, "the measuring pass holds %d blocks at the drop-down's true rect %d,%d %dx%d, want 1 (the 10-em guess rolled back)",
          found, L[0].r.x, L[0].r.y, L[0].r.w, L[0].r.h);
    CHECK(L[0].id && W2CX(bx) >= L[0].r.x && W2CX(bx) < L[0].r.x + L[0].r.w && W2CY(bx) >= L[0].r.y && W2CY(bx) < L[0].r.y + L[0].r.h,
          "the button (%d,%d) is not under the drop-down %d,%d %dx%d", W2CX(bx), W2CY(bx), L[0].r.x, L[0].r.y, L[0].r.w, L[0].r.h);
    CHECK(!hot_next, "on the pass after the measure the window's button under the drop-down is hot (%d)", hot_next);
    frames(w2_ui, 2);
    CHECK(!w2_hot_on(bx) && gy__c.mb.mode == 2, "later passes: the button is hot (%d), mode %d", w2_hot_on(bx), gy__c.mb.mode);
    LOG("the measuring pass ends with the %d blocks from before the level and the drop-down's true rect; the button under it is not hot; ", nb0);
    return 1;
}
/* w2_open_press (W2a review follow-up 1): the key that opens a menu and a left press under where its drop-down
   will be, in one frame: the press never reaches the widget below - neither on the menu's first (measuring)
   opening (that pass reads no input: the menu stays open) nor on a later one (the menu is in place in that
   frame: the press is the row's under it, as for any widget drawn under a press) */
static int t_w2_open_press(void) {
    gy__ir bx;
    int pass, go0;
    uint32_t act = 0;
    if (!w2_open(800, 600)) return 0;
    M.window_on = 1; M.wopen = 1;                 /* an inner window under where Edit's drop-down will be */
    M.wr = (gy_rect){ (float)gy__c.mb.top_r[1].x - 10, 40, 300, 200 }; frames(w2_ui, 3);
    bx = w2_btn_box(GY__T.button);
    CHECK(bx.w > 0, "no button box round \"In window\"");
    gy_input_mouse(W2CX(bx), W2CY(bx)); frames(w2_ui, 2);
    CHECK(w2_hot_on(bx), "with no menu the button under the mouse is not hot: the check sees nothing");
    for (pass = 0; pass < 2; pass++) {           /* 0: Edit's first opening (the measure pass), 1: Edit measured */
        go0 = M.go;
        gy_input_key(GY_KEY_ALT, 1); gy_input_key('E', 1); gy_input_button(0, 1);   /* Alt+E and the press: one frame */
        w2_ui();
        act = gy__c.active;
        gy_input_key('E', 0); gy_input_key(GY_KEY_ALT, 0); w2_ui();
        gy_input_button(0, 0); frames(w2_ui, 3);
        CHECK(M.go == go0, "pass %d: the press in Alt+E's frame clicked the window's button under the drop-down (go %d -> %d)", pass, go0, M.go);
        CHECK(act != M.win_btn, "pass %d: the press in Alt+E's frame made the window's button under the drop-down active", pass);
        if (pass == 0) {                         /* the measuring pass reads no input: the menu opens and stays open */
            CHECK(gy__c.mb.mode == 2 && gy__c.mlev[0].id, "pass 0: Alt+E with a press: mode %d, level 0 %u", gy__c.mb.mode, gy__c.mlev[0].id);
            CHECK(!w2_hot_on(bx), "pass 0: the button under the open drop-down is hot");
            w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
        } else {                                 /* a measured Edit is in place in that frame: the press is its row's (Copy) */
            CHECK(M.pick[MP_COPY] == 1 && M.pick[MP_UNDO] + M.pick[MP_CUT] + M.pick[MP_PASTE] + M.pick[MP_CLEAR] == 0,
                  "pass 1: the press and release under the drop-down picked copy %d, undo %d cut %d paste %d clear %d",
                  M.pick[MP_COPY], M.pick[MP_UNDO], M.pick[MP_CUT], M.pick[MP_PASTE], M.pick[MP_CLEAR]);
        }
        CHECK(w2_closed(), "pass %d: the menus did not close", pass);
    }
    return 1;
}
/* w2_window: an inner window under File's drop-down. Its hot check runs on an already-measured File;
   the frame that measures a menu (and its rolled-back blocks) is w2_measure_blocks' case, and a press
   in the frame that opens the menu is w2_open_press' */
static int t_w2_window(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir w;
    int of;
    if (!w2_open(800, 600)) return 0;
    M.window_on = 1; M.wopen = 1; M.wr = (gy_rect){ 20, 50, 300, 200 }; frames(w2_ui, 3);
    of = gy__c.ofocus;
    w2_title_click(0);
    w = w2_txt("Wrap");                        /* a row of the drop-down over the window's body */
    CHECK(w.x > 20 && w.y > 50 + GY__TITLE_H && w.y < 250, "the Wrap row is not over the window (%d,%d)", w.x, w.y);
    gy_input_mouse(W2CX(w), W2CY(w)); frames(w2_ui, 2);
    CHECK(L[0].hot_id != 0 && gy__c.mb.mode == 2, "the Wrap row over the window is not hot");
    click_at(w2_ui, W2CX(w), W2CY(w));
    CHECK(M.wrap == 1 && M.go < 100 && gy__c.ofocus == of && w2_closed(), "a click on a row over the window: wrap %d, go %d, ofocus %d -> %d", M.wrap, M.go, of, gy__c.ofocus);
    w2_title_click(0); w2_hover_txt("Recent");
    gy_input_mouse(W2CX(L[1].r), L[1].r.y + L[1].r.h - 3); frames(w2_ui, 2);
    CHECK(L[1].id && gy__c.ofocus == of, "the submenu over the window");
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    {   /* the window's button under the drop-down is not hot (BENCH w2a follow-up): its own box keeps its colour */
        gy__ir t = w2_txt("In window"), bx = { 0, 0, 0, 0 };
        int i, hot = 0;
        gy_input_mouse(-100, -100); frames(w2_ui, 2);
        t = w2_txt("In window");
        for (i = 0; i < gy__c.ninst; i++) {    /* the button's box: the smallest BOX in button colour round its text */
            const gy__inst *s = &gy__c.inst[i];
            if (s->kind == GY__K_BOX && s->col0 == GY__T.button && s->x0 <= W2CX(t) && s->x1 > W2CX(t) && s->y0 <= W2CY(t) && s->y1 > W2CY(t)
                && (!bx.w || (s->x1 - s->x0) * (s->y1 - s->y0) < bx.w * bx.h)) bx = (gy__ir){ s->x0, s->y0, s->x1 - s->x0, s->y1 - s->y0 };
        }
        CHECK(bx.w > 0, "no button box round \"In window\"");
        w2_title_click(0);
        CHECK(gy__c.mb.mode == 2 && W2CX(bx) >= L[0].r.x && W2CX(bx) < L[0].r.x + L[0].r.w && W2CY(bx) >= L[0].r.y && W2CY(bx) < L[0].r.y + L[0].r.h,
              "the In window button (%d,%d) is not under the drop-down %d,%d %dx%d", W2CX(bx), W2CY(bx), L[0].r.x, L[0].r.y, L[0].r.w, L[0].r.h);
        gy_input_mouse(W2CX(bx), W2CY(bx)); frames(w2_ui, 2);
        for (i = 0; i < gy__c.ninst; i++) {
            const gy__inst *s = &gy__c.inst[i];
            if (s->kind == GY__K_BOX && (s->col0 == GY__T.button_hot || s->col0 == GY__T.button_down) && s->x0 == bx.x && s->y0 == bx.y
                && s->x1 - s->x0 == bx.w && s->y1 - s->y0 == bx.h) hot++;
        }
        CHECK(!hot && gy__c.mb.mode == 2, "the window's button under the drop-down is drawn hot (%d boxes), mode %d", hot, gy__c.mb.mode);
        w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
        gy_input_mouse(W2CX(bx), W2CY(bx)); frames(w2_ui, 2);
        for (i = 0, hot = 0; i < gy__c.ninst; i++) {
            const gy__inst *s = &gy__c.inst[i];
            if (s->kind == GY__K_BOX && s->col0 == GY__T.button_hot && s->x0 == bx.x && s->y0 == bx.y && s->x1 - s->x0 == bx.w && s->y1 - s->y0 == bx.h) hot++;
        }
        CHECK(hot, "with the menu closed the button under the mouse is not hot either: the check sees nothing");
    }
    w2_title_click(0); w2_hover_txt("Recent");  /* the picture: as before, the submenu over the window */
    gy_input_mouse(W2CX(L[1].r), L[1].r.y + L[1].r.h - 3); frames(w2_ui, 2);
    return 1;
}
/* w2_float: a bar inside a floating tile: its drop-down covers the tree and the float; (FULL) the title menu by keys
   floats a tile through T4's gate, one undo step. The FULL part runs first, so both builds end on the same picture */
static int t_w2_float(void) {
    gy__mlev *L = gy__c.mlev;
#ifdef GUICY_TILING_FULL
    {   int u0, i;
        if (!w2_open(900, 600)) return 0;
        gy_tile_focus("Log"); frames(w2_ui, 2);
        gy_unfocus(); gy__c.kfocus = 0; frames(w2_ui, 2);
        u0 = gy__c.uring_n;
        w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
        CHECK(gy__c.umenu && gy__c.mb.ctx, "Shift+F10 on Log did not open its title menu");
        for (i = 0; i < 8 && !w2_hl("Float"); i++) w2_key(0, GY_KEY_DOWN);
        CHECK(i < 8, "Down never reached the Float row");
        w2_key(0, GY_KEY_ENTER); frames(w2_ui, 3);
        CHECK(gy_tile_place_get("Log") == GY_PLACE_FLOAT && gy__c.uring_n == u0 + 1, "Float by keys: Log is %d, undo %d -> %d", gy_tile_place_get("Log"), u0, gy__c.uring_n);
        gy_shutdown();
    }
#endif
    if (!w2_open(900, 600)) return 0;
    M.in_tile = 1; frames(w2_ui, 2);
    gy_tile_focus("Main"); frames(w2_ui, 2);
    key_tk(w2_ui, GY__TA_FLOAT); frames(w2_ui, 3);
    CHECK(gy_tile_place_get("Main") == GY_PLACE_FLOAT, "Main did not float (%d)", gy_tile_place_get("Main"));
    gy_tile_float_set("Main", (gy_rect){ 300, 120, 360, 300 }); frames(w2_ui, 3);
    w2_title_click(0);
    CHECK(L[0].id && gy__c.mb.mode == 2, "File in the float did not open");
    w2_hover_txt("Recent");
    CHECK(L[1].id && gy__blk_layer(GY__OWN_MENU(1)) == GY__LAY_POP + 1 && GY__LAY_POP + 1 > GY__LAY_BAND(GY__OVL - 1), "the submenu's layer");
    return 1;
}
#endif
/* w2_alt_digit: a digit top menu has no Alt shortcut (Alt+1..9 are T3's); inside menus Alt+digit picks */
static int t_w2_alt_digit(void) {
    gy__mbar *B = &gy__c.mb;
    if (!w2_open(800, 600)) return 0;
    M.digit_top = 1; M.ctx_on = 1; frames(w2_ui, 3);
    w2_key(GY_MOD_ALT, '2');
    CHECK(B->mode == 0 && M.keys[MK_ALT_2] == 1, "Alt+2 with no menu: mode %d, the app %d", B->mode, M.keys[MK_ALT_2]);
    w2_key(0, GY_KEY_F10); w2_key(GY_MOD_ALT, '2');
    CHECK(B->mode == 2 && B->hot == 4, "F10 then Alt+2: mode %d hot %d", B->mode, B->hot);
    w2_key(GY_MOD_ALT, '2');
    CHECK(M.pick[MP_TWO] == 1 && w2_closed(), "Alt+2 in the open menu: %d", M.pick[MP_TWO]);
    w2_key(0, GY_KEY_F10); w2_key(0, '2'); w2_key(GY_MOD_ALT | GY_MOD_SHIFT, '2');
    CHECK(M.pick[MP_TWO] == 1 && B->mode == 2, "Alt+Shift+2 in a menu picked (%d) or closed it", M.pick[MP_TWO]);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_rclick(w2_txt("Context area")); w2_key(GY_MOD_ALT, '2');
    CHECK(M.pick[MP_TWO] == 2 && w2_closed(), "Alt+2 in the right-click menu: %d", M.pick[MP_TWO]);
    CHECK(M.keys[MK_ALT_2] == 1, "Alt+2 reached the app under a menu (%d)", M.keys[MK_ALT_2]);
    return 1;
}
#ifdef GUICY_TILING_FULL
/* keys_alt_digit_menu (t3.md "Shared rule: Alt+digit"): with workspaces on, Alt+2 switches the workspace while
   no menu holds the keys, and picks the menu's "2" while one does; the digit top keeps no Alt letter, and
   T3's Alt+digit keys are never turned off by the menus */
static int t_keys_alt_digit_menu(void) {
    gy__mbar *B = &gy__c.mb;
    int i, off = 0;
    if (!w2_open(800, 600)) return 0;
    M.digit_top = 1; M.ctx_on = 1;
    gy_workspaces(3); frames(w2_ui, 3);
    CHECK(gy_workspace() == 1, "the start workspace is %d", gy_workspace());
    for (i = 0; i < 9; i++) off += gy__ta_live(GY__TA_WS1 + i) && !gy__c.tkeys[GY__TA_WS1 + i];
    CHECK(!off, "%d live workspace keys were turned off", off);
    w2_key(GY_MOD_ALT, '2'); frames(w2_ui, 2);
    CHECK(gy_workspace() == 2 && B->mode == 0 && M.keys[MK_ALT_2] == 0, "Alt+2 with no menu: workspace %d, mode %d, the app %d", gy_workspace(), B->mode, M.keys[MK_ALT_2]);
    w2_key(0, GY_KEY_F10); w2_key(GY_MOD_ALT, '2');
    CHECK(B->mode == 2 && B->hot == 4 && gy_workspace() == 2, "F10 then Alt+2: mode %d hot %d workspace %d", B->mode, B->hot, gy_workspace());
    w2_key(GY_MOD_ALT, '2');
    CHECK(M.pick[MP_TWO] == 1 && w2_closed() && gy_workspace() == 2, "Alt+2 in the open menu: picked %d, workspace %d", M.pick[MP_TWO], gy_workspace());
    w2_key(GY_MOD_ALT, '1'); frames(w2_ui, 2);  /* back: the Context area is a tile of workspace 1 */
    CHECK(gy_workspace() == 1 && w2_closed(), "Alt+1 after the bar menu: workspace %d", gy_workspace());
    w2_rclick(w2_txt("Context area"));
    CHECK(GY__MENU_MODE(), "the right-click menu did not open (popup %x)", gy__c.popup_id);
    w2_key(GY_MOD_ALT, '3');
    CHECK(gy_workspace() == 1, "Alt+3 in the right-click menu switched to workspace %d", gy_workspace());
    if (!w2_closed()) { w2_key(0, GY_KEY_ESC); frames(w2_ui, 2); }
    CHECK(w2_closed(), "the right-click menu did not close");
    w2_key(GY_MOD_ALT, '3'); frames(w2_ui, 2);
    CHECK(gy_workspace() == 3, "Alt+3 after the menus: workspace %d", gy_workspace());
    CHECK(M.keys[MK_ALT_2] == 0, "Alt+2 reached the app (%d) with workspaces on", M.keys[MK_ALT_2]);
    gy_workspaces(1); frames(w2_ui, 2);
    LOG("Alt+2 switches with no menu, picks the menu's 2 in a menu; Alt+3 under the right-click menu switches nothing; ");
    return 1;
}
/* keys_ws_letter_live: the menu-letter clash (W2 3.4 step 2) skips a T3 key that is not live: with workspaces
   off a T3 key on a menu letter is the app's, so it stays and no banner shows; with them on the letter wins */
static int t_keys_ws_letter_live(void) {
    gy__mbar *B = &gy__c.mb;
    int k;
    if (!w2_open(800, 600)) return 0;
    frames(w2_ui, 3);
    k = B->keys[0];
    CHECK(k && B->tops_prev > 0, "the File menu has no letter (%x)", k);
    gy__c.tkeys[GY__TA_SEND1] = k;             /* as a keys line in the ini would set it */
    gy__set_error("", NULL);
    gy__tile_clash_check();
    CHECK(gy__c.tkeys[GY__TA_SEND1] == k, "workspaces off: send1 on the File letter was turned off (%s)", gy_last_error());
    gy_workspaces(3); frames(w2_ui, 2);
    CHECK(gy__c.tkeys[GY__TA_SEND1] == 0, "workspaces on: send1 on the File letter stayed on");
    gy_workspaces(1); frames(w2_ui, 2);
    LOG("a T3 key on a menu letter: kept while not live, off (the letter wins) once live; ");
    return 1;
}
#endif
/* w2_ctx_key (R9.4): Shift+F10 and the Apps key open the focused item's right-click menu */
static int t_w2_ctx_key(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir b;
    int own, n;
    if (!w2_open(800, 600)) return 0;
    M.btn_menu = M.nomenu_btn = M.field_menu = M.table_on = M.disabled_btn = M.combo_on = 1; frames(w2_ui, 3);
    b = w2_txt("Menu button");
    click_at(w2_ui, W2CX(b), W2CY(b));
    CHECK(gy__c.kfocus, "the click gave no key focus");
    w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
    CHECK(gy__c.popup_id && gy__c.popup_kind == GY__POP_CONTEXT && gy__c.mb.ctx && L[0].sel == 0, "Shift+F10: popup %x kind %d sel %d", gy__c.popup_id, gy__c.popup_kind, L[0].sel);
    CHECK(gy__c.popup_y > b.y && gy__c.popup_y <= b.y + GY__S.row_h + GY__S.pad && gy__c.popup_x <= b.x, "anchored at %d,%d (the button text at %d,%d)", gy__c.popup_x, gy__c.popup_y, b.x, b.y);
    w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    CHECK(M.pick[MP_CTX2] == 1 && w2_closed(), "Down Enter: Second %d", M.pick[MP_CTX2]);
    w2_key(0, GY_KEY_APPS); frames(w2_ui, 2); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    w2_key(GY_MOD_SHIFT, GY_KEY_APPS); frames(w2_ui, 2); w2_key(0, GY_KEY_DOWN); w2_key(0, GY_KEY_ENTER);
    CHECK(M.pick[MP_CTX2] == 3, "Apps and Shift+Apps: Second %d, want 3", M.pick[MP_CTX2]);
    CHECK(M.keys[MK_SHIFT_F10] + M.keys[MK_APPS] == 0, "a taken key reached the app");
    /* the field with the caret: Apps opens its edit menu; the text and the caret stay */
    w2_click_txt("x");
    w2_key(0, GY_KEY_APPS); frames(w2_ui, 2);
    CHECK(gy__c.mb.ctx && gy__c.focus && !strcmp(M.text, "x"), "Apps in the field: menu %d, focus %x, text \"%s\"", gy__c.mb.ctx, gy__c.focus, M.text);
    w2_key(0, GY_KEY_END); w2_key(0, GY_KEY_ENTER); frames(w2_ui, 2);
    type(w2_ui, "q");
    CHECK(!strcmp(M.text, "q"), "Select all by keys then q gave \"%s\"", M.text);
    gy_unfocus(); frames(w2_ui, 2);
    /* the table's cursor row */
    b = w2_txt("row 3");
    click_at(w2_ui, W2CX(b), W2CY(b));
    CHECK(M.tb.cursor == 3, "the table cursor is %d", M.tb.cursor);
    w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
    w2_key(0, GY_KEY_ENTER);
    CHECK(M.pick[MP_ROW] == 103, "Shift+F10 in the table picked %d, want row 3's (103)", M.pick[MP_ROW]);
    /* no menu on the focused item: taken, nothing opens */
    b = w2_txt("Plain button");
    click_at(w2_ui, W2CX(b), W2CY(b));
    w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
    CHECK(!gy__c.popup_id && gy__c.mb.mode == 0 && M.keys[MK_SHIFT_F10] == 0, "no menu: popup %x, the app saw it %d", gy__c.popup_id, M.keys[MK_SHIFT_F10]);
    /* no item */
    gy__c.kfocus = 0; gy_unfocus(); frames(w2_ui, 2);
#ifndef GUICY_TILING_FULL
    w2_key(GY_MOD_SHIFT, GY_KEY_F10);
    CHECK(M.keys[MK_SHIFT_F10] == 1 && !gy__c.popup_id, "with no item Shift+F10 did not reach the app (%d)", M.keys[MK_SHIFT_F10]);
#else
    {   int u0 = gy__c.uring_n, nlog;
        gy_tile_focus("Log"); frames(w2_ui, 2); gy__c.kfocus = 0; frames(w2_ui, 2);
        w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
        CHECK(gy__c.umenu && gy__c.mb.ctx, "Shift+F10 with Log focused did not open its title menu");
        CHECK(gy__c.popup_y == gy__c.tn[w2_leaf_of("Log")].r.y + GY__TITLE_H, "the title menu is at y %d, want under the title row", gy__c.popup_y);
        {   int i;
            for (i = 0; i < 8 && !w2_hl("Close"); i++) w2_key(0, GY_KEY_DOWN);
            CHECK(i < 8, "Down never reached the Close row");
        }
        w2_key(0, GY_KEY_ENTER); frames(w2_ui, 3);
        nlog = w2_leaf_of("Log");
        CHECK(nlog < 0 && gy__c.uring_n == u0 + 1, "Close by keys: Log leaf %d, undo %d -> %d", nlog, u0, gy__c.uring_n);
    }
#endif
    /* owned Apps: the app's; Shift+F10 still works */
    own = GY_KEYCODE(0, GY_KEY_APPS);
    gy_keys_owned(&own, 1);
    CHECK(strstr(gy_last_error(), "Apps key is one of the app's own keys") && !gy__c.banner[0], "owned Apps: \"%s\"", gy_last_error());
    b = w2_txt("Menu button");
    click_at(w2_ui, W2CX(b), W2CY(b));
    n = M.keys[MK_APPS];
    w2_key(0, GY_KEY_APPS);
    CHECK(M.keys[MK_APPS] == n + 1 && !gy__c.popup_id, "owned Apps opened a menu or missed the app");
    w2_key(GY_MOD_SHIFT, GY_KEY_F10); frames(w2_ui, 2);
    CHECK(gy__c.mb.ctx && gy__c.popup_id, "with Apps owned Shift+F10 did not open the menu");
    w2_key(0, GY_KEY_ESC);
    gy_keys_owned(NULL, 0);
    /* other popups and menu mode */
    w2_click_txt("One");
    CHECK(gy__c.popup_kind == GY__POP_COMBO && gy__c.popup_id, "the combo did not open");
    w2_key(GY_MOD_SHIFT, GY_KEY_F10);
    CHECK(gy__c.popup_kind == GY__POP_COMBO && gy__c.popup_id && !gy__c.mb.ctx, "Shift+F10 over a combo was taken");
    w2_key(0, GY_KEY_ESC);
    b = w2_txt("Menu button"); click_at(w2_ui, W2CX(b), W2CY(b));
    w2_key(0, GY_KEY_F10); w2_key(GY_MOD_SHIFT, GY_KEY_F10); w2_key(0, GY_KEY_APPS);
    CHECK(gy__c.mb.mode == 1 && !gy__c.mb.ctx, "Shift+F10 / Apps in mode 1 opened a menu");
    w2_key(0, GY_KEY_ENTER); w2_key(GY_MOD_SHIFT, GY_KEY_F10); w2_key(0, GY_KEY_APPS);
    CHECK(gy__c.mb.mode == 2 && !gy__c.mb.ctx && gy__c.popup_id == gy__c.mb.bar_id, "Shift+F10 / Apps with File open");
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    /* a disabled widget with the focus opens nothing */
    gy__c.kfocus = M.off_id; frames(w2_ui, 1); gy__c.kfocus = M.off_id;
    w2_key(GY_MOD_SHIFT, GY_KEY_F10);
    CHECK(!gy__c.popup_id, "a disabled widget's menu opened by key");
#ifndef GUICY_NO_OVERLAY
    M.modal_on = 1; M.modal_code = 1; frames(w2_ui, 3);
    w2_key(0, GY_KEY_APPS); frames(w2_ui, 2);
    CHECK(gy__c.mb.ctx && gy__c.popup_id && gy__c.nmodal == 1, "in a modal the focused field's menu did not open (kfocus %x focus %x)", gy__c.kfocus, gy__c.focus);
    w2_key(0, GY_KEY_ESC);
#endif
    return 1;
}

/* w2_popup_contrast (Master Control's ruling a): no part of an open menu is drawn within 1.5 : 1 of the colour under
   it, in today's theme: row text, dim text (shortcuts, arrows), dividers, the scroll thumb, check and radio marks,
   and the text on a hot, held or open fill against that fill. Each instance drawn after the popup's ground box and
   wholly inside it is checked against the last opaque box under its middle (the fill, else the ground) */
static int w2_pc_bad;
static void w2_pc_check(const char *what, gy__ir r) {
    int g = -1, i, j;
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        if (s->kind == GY__K_BOX && s->col0 == GY__T.tip && s->x0 == r.x && s->y0 == r.y && s->x1 == r.x + r.w && s->y1 == r.y + r.h) g = i;
    }
    if (g < 0) { LOG("%s: no popup ground found; ", what); w2_pc_bad++; return; }
    for (i = g + 1; i < gy__c.ninst; i++) {
        const gy__inst *s = &gy__c.inst[i];
        gy_color ground = GY__T.tip;
        int cx = (s->x0 + s->x1) / 2, cy = (s->y0 + s->y1) / 2;
        double c;
        if (s->x0 < r.x || s->y0 < r.y || s->x1 > r.x + r.w || s->y1 > r.y + r.h) continue;   /* not this popup's (a child's shadow) */
        if (s->kind == GY__K_BOX && (s->col0 == GY__T.tip || s->col0 == GY__T.button_hot || s->col0 == GY__T.button_down || s->col0 == GY__T.select)) continue;   /* grounds and fills */
        if ((s->col0 >> 24) == 0) continue;    /* a border-only box (its own border is the popup's) */
        for (j = i - 1; j > g; j--) {
            const gy__inst *b = &gy__c.inst[j];
            if (b->kind == GY__K_BOX && (b->col0 >> 24) == 255 && cx >= b->x0 && cx < b->x1 && cy >= b->y0 && cy < b->y1) { ground = b->col0; break; }
        }
        c = contrast(s->col0, ground);
        if (c < 1.5) { LOG("%s: instance %d (kind %d, %08x on %08x) is %.2f : 1; ", what, i, s->kind, (unsigned)s->col0, (unsigned)ground, c); w2_pc_bad++; }
    }
}
static int t_w2_popup_contrast(void) {
    gy__mlev *L = gy__c.mlev;
    gy__ir t;
    w2_pc_bad = 0;
    if (!w2_open(800, 600)) return 0;
    M.wrap = 1; M.size = 1; frames(w2_ui, 2);
    w2_title_click(0); w2_hover_txt("Open...");
    w2_pc_check("File, Open hot", L[0].r);
    t = w2_txt("New");
    gy_input_mouse(W2CX(t), W2CY(t)); w2_ui(); gy_input_button(0, 1); frames(w2_ui, 2);
    CHECK(w2_fills(GY__T.button_down, L[0].r) == 1, "no held row");
    w2_pc_check("File, New held", L[0].r);
    gy_input_mouse(700, 550); w2_ui(); gy_input_button(0, 0); frames(w2_ui, 2);
    w2_hover_txt("Recent"); w2_hover_txt("More");
    w2_pc_check("Recent", L[1].r); w2_pc_check("More", L[2].r);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    w2_key(GY_MOD_ALT, 'F'); frames(w2_ui, 2);
    w2_pc_check("File by keys (the open title, cues)", L[0].r);
    w2_key(0, GY_KEY_ESC); w2_key(0, GY_KEY_ESC);
    M.ctx_on = 1; frames(w2_ui, 2);
    w2_rclick(w2_txt("Context area")); w2_hover_txt("Sub");
    w2_pc_check("the context menu", L[0].r); w2_pc_check("its submenu", L[1].r);
    gy_shutdown();
    if (!w2_open(800, 400)) return 0;
    M.view_rows = 60; frames(w2_ui, 2);
    w2_title_click(2); w2_key(0, GY_KEY_END); frames(w2_ui, 2);
    CHECK(L[0].scrolled, "View is not scrolled");
    w2_pc_check("View scrolled (the thumb)", L[0].r);
    CHECK(gy__test_theme || !w2_pc_bad, "%d popup parts within 1.5 : 1 of their ground", w2_pc_bad);
    return 1;
}

/* w_w2_real_keys (windowed): real key messages start no system menu loop, no SC_KEYMENU and no WM_CONTEXTMENU */
static WNDPROC w2w_old;
static int w2w_enter, w2w_keymenu, w2w_ctx;
static LRESULT CALLBACK w2w_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_ENTERMENULOOP) w2w_enter++;
    if (m == WM_SYSCOMMAND && (wp & 0xFFF0) == SC_KEYMENU) w2w_keymenu++;
    if (m == WM_CONTEXTMENU) w2w_ctx++;
    return CallWindowProcW(w2w_old, h, m, wp, lp);
}
static void w2w_body(void) {
    w2_bar();
    if (gy_tile("Log")) gy_text("log");
    if (gy_tile("Main")) { w2_main_body(); }
}
static void w2w_send(HWND h, UINT m, WPARAM wp, LPARAM lp) { SendMessageW(h, m, wp, lp); }
static int w2w_henter, w2w_hkeymenu, w2w_hsys;
static LRESULT CALLBACK w2w_hook(int code, WPARAM wp, LPARAM lp) {   /* WH_CALLWNDPROCRET: each sent message and its result */
    if (code == HC_ACTION) {
        const CWPRETSTRUCT *c = (const CWPRETSTRUCT *)lp;
        if (c->message == WM_ENTERMENULOOP) w2w_henter++;
        if (c->message == WM_SYSCOMMAND && (c->wParam & 0xFFF0) == SC_KEYMENU) w2w_hkeymenu++;
        if ((c->message == WM_SYSKEYDOWN || c->message == WM_SYSKEYUP || c->message == WM_SYSCHAR) && c->lResult == 0) w2w_hsys++;   /* answered: 0 */
    }
    return CallNextHookEx(NULL, code, wp, lp);
}
static int t_w_w2_real_keys(void) {
    HWND h;
    int s0;
    ULONGLONG t0 = GetTickCount64();
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w2_real_keys", .w = 800, .h = 600 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    w2_reset(); M.btn_menu = 1;
    w_pump_frames(w2w_body); gy__ask(2); w_pump_frames(w2w_body);
    h = gy__c.hwnd;
    w2w_enter = w2w_keymenu = w2w_ctx = 0;
    w2w_old = (WNDPROC)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)w2w_proc);
    s0 = gy__test_sysdef;
    w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 1, "the real lone Alt: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 0, "Esc: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYDOWN, 'F', 0x20210001); w2w_send(h, WM_SYSCHAR, 'f', 0x20210001);
    w2w_send(h, WM_SYSKEYUP, 'F', (LPARAM)0xE0210001u); w2w_send(h, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 2 && gy__c.mb.hot == 0, "the real Alt+F: mode %d hot %d", gy__c.mb.mode, gy__c.mb.hot);
    w2w_send(h, WM_SYSKEYDOWN, VK_F10, 0x00440001); w2w_send(h, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 0, "F10 over File: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_SYSKEYDOWN, VK_F10, 0x00440001); w2w_send(h, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 1, "F10: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_SYSKEYDOWN, VK_F10, 0x00440001); w2w_send(h, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 0, "F10 again: mode %d", gy__c.mb.mode);
    /* Alt+PrintScreen as Windows sends it (W2a review follow-up 4): Alt down, then only a WM_SYSKEYUP of VK_SNAPSHOT
       (no key-down reaches the window), then Alt up: no tap. Messages to this window only: no screenshot, no clipboard */
    w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w_pump_frames(w2w_body);
    w2w_send(h, WM_SYSKEYUP, VK_SNAPSHOT, (LPARAM)0xE1370001u); w2w_send(h, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 0, "the real Alt+PrintScreen ended in a tap: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 1, "a real lone Alt after Alt+PrintScreen: mode %d", gy__c.mb.mode);
    w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.mode == 0, "Esc after Alt+PrintScreen's check: mode %d", gy__c.mb.mode);
    /* R9.4: Shift+F10 and Apps on a focused button with a menu */
    {   gy__ir b = w2_txt("Menu button");
        int k;
        for (k = 0; k < 12; k++) {             /* Tab to the button: its outline is drawn around its text */
            w2w_send(h, WM_KEYDOWN, VK_TAB, 0x000F0001); w2w_send(h, WM_KEYUP, VK_TAB, (LPARAM)0xC00F0001u); w_pump_frames(w2w_body);
            {   int j, on = 0;
                for (j = 0; j < gy__c.ninst; j++) {
                    const gy__inst *s = &gy__c.inst[j];
                    if (s->kind == GY__K_BOX && s->col1 == GY__T.accent && s->col0 == 0 && s->x0 < b.x && s->x1 > b.x + b.w && s->y0 < b.y && s->y1 > b.y + b.h) on = 1;
                }
                if (on) break;
            }
        }
        CHECK(k < 12, "Tab never reached the menu button");
    }
    w2w_send(h, WM_KEYDOWN, VK_SHIFT, 0x002A0001); w2w_send(h, WM_SYSKEYDOWN, VK_F10, 0x00440001);
    w2w_send(h, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u); w2w_send(h, WM_KEYUP, VK_SHIFT, (LPARAM)0xC02A0001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.ctx && gy__c.popup_id, "the real Shift+F10 opened no menu");
    w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
    w2w_send(h, WM_KEYDOWN, VK_APPS, 0x015D0001); w2w_send(h, WM_KEYUP, VK_APPS, (LPARAM)0xC15D0001u); w_pump_frames(w2w_body);
    CHECK(gy__c.mb.ctx && gy__c.popup_id, "the real Apps key opened no menu");
    SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)w2w_old);
    LOG("menu loops %d, SC_KEYMENU %d, WM_CONTEXTMENU %d, passed to DefWindowProc %d, %llu ms; ", w2w_enter, w2w_keymenu, w2w_ctx, gy__test_sysdef - s0, (unsigned long long)(GetTickCount64() - t0));
    CHECK(!w2w_enter && !w2w_keymenu && !w2w_ctx && gy__test_sysdef == s0, "Windows' own menu started");
    w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
    {   /* the WH_CALLWNDPROCRET hook form (BENCH w2a follow-up): what the window proc returned, seen from outside it */
        HHOOK hk = SetWindowsHookExW(WH_CALLWNDPROCRET, w2w_hook, NULL, GetCurrentThreadId());
        CHECK(hk, "SetWindowsHookExW failed (%lu)", (unsigned long)GetLastError());
        w2w_henter = w2w_hkeymenu = w2w_hsys = 0;
        w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
        w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
        w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYDOWN, 'F', 0x20210001); w2w_send(h, WM_SYSCHAR, 'f', 0x20210001);
        w2w_send(h, WM_SYSKEYUP, 'F', (LPARAM)0xE0210001u); w2w_send(h, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
        w2w_send(h, WM_SYSKEYDOWN, VK_F10, 0x00440001); w2w_send(h, WM_SYSKEYUP, VK_F10, (LPARAM)0xC0440001u); w_pump_frames(w2w_body);
        UnhookWindowsHookEx(hk);
        CHECK(w2w_hsys >= 6 && !w2w_henter && !w2w_hkeymenu, "the hook saw %d system key messages answered, %d menu loops, %d SC_KEYMENU", w2w_hsys, w2w_henter, w2w_hkeymenu);
        CHECK(gy__c.mb.mode == 0, "after Alt+F and F10: mode %d", gy__c.mb.mode);
    }
    {   /* Alt+Space through the window menu (BENCH w2a follow-up): Windows' menu opens and closes (w_sm_proc, the
           Esc presses and the 1 s timer of w_sysmenu_alt_space), and the Alt that opened it leaves no tap */
        w_sm_keymenu = w_sm_enter = w_sm_init = w_sm_exit = w_sm_esc = w_sm_ticks = w_sm_ended = 0;
        w_sm_old = (WNDPROC)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)w_sm_proc);
        PostMessageW(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001);
        PostMessageW(h, WM_SYSKEYDOWN, VK_SPACE, 0x20390001);
        w_pump_frames(w2w_body);
        PostMessageW(h, WM_SYSKEYUP, VK_SPACE, (LPARAM)0xE0390001u);
        PostMessageW(h, WM_KEYUP, VK_MENU, (LPARAM)0xC0380001u);
        w_pump_frames(w2w_body);
        SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)w_sm_old);
        CHECK(w_sm_keymenu >= 1 && w_sm_enter >= 1 && w_sm_exit == w_sm_enter && !w_sm_ended, "Alt+Space with the bar: SC_KEYMENU %d, loop %d/%d, timer end %d",
              w_sm_keymenu, w_sm_enter, w_sm_exit, w_sm_ended);
        CHECK(gy__c.mb.mode == 0 && !gy__c.mb.alt_tap, "after the window menu: mode %d, a tap %d", gy__c.mb.mode, gy__c.mb.alt_tap);
        w2w_send(h, WM_SYSKEYDOWN, VK_MENU, 0x20380001); w2w_send(h, WM_SYSKEYUP, VK_MENU, (LPARAM)0xC0380001u); w_pump_frames(w2w_body);
        CHECK(gy__c.mb.mode == 1, "a lone Alt after the window menu: mode %d", gy__c.mb.mode);
        w2w_send(h, WM_KEYDOWN, VK_ESCAPE, 0x00010001); w2w_send(h, WM_KEYUP, VK_ESCAPE, (LPARAM)0xC0010001u); w_pump_frames(w2w_body);
    }
    return 1;
}

/* --- the speed audits' menu scenes (0.3) --- */
static int sw2_set_bar(void) { return w2_open(800, 600); }
static int sw2_set_menu(void) { if (!w2_open(800, 600)) return 0; w2_title_click(0); w2_hover_txt("Recent"); return gy__c.mlev[1].id != 0; }
static int sw2_set_ctx(void) {
    if (!w2_open(800, 600)) return 0;
    M.ctx_on = 1; frames(w2_ui, 2);
    w2_rclick(w2_txt("Context area")); w2_hover_txt("Sub");
    return gy__c.mlev[1].id != 0;
}
/* t_speed_off_equal's w2_keys path: w2_f10's keys and two title clicks */
static void oe_key(int mods, int k);
static void oe_click(int x, int y);
static void oe_move(int x, int y);
static void oe_w2_keys(void) {
    static const int k[] = { GY_KEY_F10, GY_KEY_RIGHT, GY_KEY_RIGHT, GY_KEY_LEFT, GY_KEY_DOWN, GY_KEY_ESC, GY_KEY_ESC, GY_KEY_F10, GY_KEY_ENTER,
                             GY_KEY_DOWN, GY_KEY_DOWN, GY_KEY_RIGHT, GY_KEY_DOWN, GY_KEY_LEFT, GY_KEY_END, GY_KEY_HOME, GY_KEY_RIGHT, GY_KEY_ESC, GY_KEY_ESC };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); i++) oe_key(0, k[i]);
    oe_key(GY_MOD_ALT, 'F'); oe_key(0, GY_KEY_DOWN); oe_key(0, GY_KEY_ESC); oe_key(0, GY_KEY_ESC);
    oe_click(W2CX(gy__c.mb.top_r[1]), W2CY(gy__c.mb.top_r[1])); oe_move(W2CX(gy__c.mb.top_r[2]), W2CY(gy__c.mb.top_r[2]));
    oe_click(W2CX(gy__c.mb.top_r[2]), W2CY(gy__c.mb.top_r[2])); oe_move(-100, -100);
}

/* a root dock under the root menu bar: the bar moves the root's top down, and the dock is still first (it was
   refused: "a root dock must come before root widgets and gy_tile") */
static int t_w2_bar_dock(void) {
    float side = 120;
    gy_rect r;
    gy_shutdown();
    if (!open_at(400, 300)) return 0;
    gy_begin();
    if (gy_menubar_begin()) { if (gy_menu_begin("&File")) gy_menu_end(); gy_menubar_end(); }
    gy_dock_begin("Side##w2bd", GY_SIDE_LEFT, &side, 120);
    gy_button("In the dock");
    r = gy_last_rect();
    gy_dock_end();
    gy_end();
    CHECK(!strstr(gy_last_error(), "root dock"), "the dock under the menu bar was refused: \"%s\"", gy_last_error());
    CHECK(gy__c.dock_cut && r.y >= (float)gy__c.mb.bar.h, "the dock's button at y %g, the bar %d high", r.y, gy__c.mb.bar.h);
    LOG("a root dock after the root menu bar is taken, below the bar; ");
    return 1;
}
