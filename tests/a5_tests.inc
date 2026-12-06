/* A5 tests: scrolling and focus from code, the last widget's state, the clipboard (included by gytest.c) */

/* --- scrolling from code: gy_scroll_set, gy_scroll_get, gy_scroll_here in a 50-row region --------- */
static float a5_abs(float v) { return v < 0 ? -v : v; }
static int a5_set = -1, a5_row = 40, a5_here, a5_get;
static float a5_where, a5_top, a5_vh;
static gy_rect a5_r;
static void a5_scroll_scene(void) {
    int i;
    gy_begin();
    gy_text("rows");
    gy_scroll_begin("a5s", 120);
    a5_vh = gy__state(GY__L.id)->f2 / gy__c.scale;   /* the view, DIPs */
    a5_top = (float)GY__L.top / gy__c.scale;
    a5_get = gy_scroll_get();
    if (a5_set >= 0) { gy_scroll_set(a5_set); a5_set = -1; }
    for (i = 0; i < 50; i++) {
        gy_id_push(i); gy_button("row"); gy_id_pop();
        if (i == a5_row) { a5_r = gy_last_rect(); if (a5_here) { gy_scroll_here(a5_where); a5_here = 0; } }
    }
    gy_scroll_end();
    gy_end();
}
static void a5_scroll_to(int y) { a5_set = y; frames(a5_scroll_scene, 3); }
static void a5_scroll_here(int row, float where) { a5_row = row; frames(a5_scroll_scene, 1); a5_here = 1; a5_where = where; frames(a5_scroll_scene, 3); }

static int a5_scroll_at(float k) {
    int max;
    gy_shutdown();
    if (!open_at((int)(320 * k), (int)(260 * k))) return 0;
    gy_scale_set(k);
    frames(a5_scroll_scene, 2);
    CHECK(a5_get == 0, "a new region starts at %d, not 0", a5_get);
    CHECK(gy_scroll_get() == 0, "gy_scroll_get outside a region: %d", gy_scroll_get());
    a5_scroll_to(200);
    CHECK(a5_get == 200, "gy_scroll_set(200): the region reads %d", a5_get);
    a5_scroll_to(100000);
    max = a5_get;
    a5_row = 49; frames(a5_scroll_scene, 1);
    CHECK(max > 200 && a5_r.y + a5_r.h <= a5_top + a5_vh + 1, "gy_scroll_set past the end: offset %d, the last row's bottom %.1f below the view's %.1f", max, a5_r.y + a5_r.h, a5_top + a5_vh);
    LOG("set: 200, then the end at %d; ", max);
    a5_scroll_to(0);
    a5_scroll_here(40, 0);
    CHECK(a5_abs(a5_r.y - a5_top) <= 1, "gy_scroll_here(0): row 40's top %.1f, the view's top %.1f", a5_r.y, a5_top);
    a5_scroll_here(40, 1);
    CHECK(a5_abs(a5_r.y + a5_r.h - a5_top - a5_vh) <= 1, "gy_scroll_here(1): row 40's bottom %.1f, the view's bottom %.1f", a5_r.y + a5_r.h, a5_top + a5_vh);
    a5_scroll_here(40, 0.5f);
    CHECK(a5_abs(a5_r.y + a5_r.h / 2 - a5_top - a5_vh / 2) <= 1, "gy_scroll_here(0.5): row 40's middle %.1f, the view's %.1f", a5_r.y + a5_r.h / 2, a5_top + a5_vh / 2);
    {   int was = a5_get;
        a5_scroll_here(40, GY_SCROLL_SHOW);
        CHECK(a5_get == was, "GY_SCROLL_SHOW on a row in view moved the region %d -> %d", was, a5_get);
    }
    a5_scroll_here(5, GY_SCROLL_SHOW);
    CHECK(a5_abs(a5_r.y - a5_top) <= 1, "GY_SCROLL_SHOW on row 5 above the view: its top %.1f, the view's %.1f", a5_r.y, a5_top);
    a5_scroll_here(45, GY_SCROLL_SHOW);
    CHECK(a5_abs(a5_r.y + a5_r.h - a5_top - a5_vh) <= 1, "GY_SCROLL_SHOW on row 45 below the view: its bottom %.1f, the view's %.1f", a5_r.y + a5_r.h, a5_top + a5_vh);
    a5_scroll_here(49, 0);
    CHECK(a5_get == max, "gy_scroll_here(0) on the last row: offset %d, kept at the end %d", a5_get, max);
    LOG("here: top, bottom, middle, show (no move; up; down), clamped at the end; ");
    return 1;
}
static int t_a5_scroll_100(void) { return a5_scroll_at(1.0f); }
static int t_a5_scroll_150(void) { return a5_scroll_at(1.5f); }

/* --- the last widget's state and gy_focus_next: a slider, a check box, an edit box, a button ------- */
static float a5_sv = 0.25f;
static int a5_cb, a5_fnext, a5_ed[4], a5_ac[4], a5_dn[4], a5_fo[4], a5_edn[4];
static char a5_buf[32];
static gy_rect a5_wr[4];
static void a5_rec(int i) {
    a5_ed[i] = gy_item_edited(); a5_ac[i] = gy_item_active(); a5_fo[i] = gy_item_focused();
    a5_dn[i] += gy_item_done(); a5_edn[i] += a5_ed[i];
    a5_wr[i] = gy_last_rect();
}
static void a5_item_scene(void) {
    gy_begin();
    gy_slider("level", &a5_sv, 0, 1); a5_rec(0);
    gy_check("on", &a5_cb); a5_rec(1);
    if (a5_fnext) { gy_focus_next(); a5_fnext = 0; }
    gy_edit("name", a5_buf, sizeof a5_buf); a5_rec(2);
    gy_button("other"); a5_rec(3);
    gy_end();
}
static void a5_zero(void) { memset(a5_dn, 0, sizeof a5_dn); memset(a5_edn, 0, sizeof a5_edn); }
static int a5_px(float v) { return (int)(v * gy__c.scale + 0.5f); }
static void a5_mouse_in(int i, float fx) { gy_input_mouse(a5_px(a5_wr[i].x + a5_wr[i].w * fx), a5_px(a5_wr[i].y + a5_wr[i].h / 2)); }

static int t_a5_item(void) {
    int i, others = 0;
    gy_shutdown();
    if (!open_at(360, 220)) return 0;
    a5_sv = 0.25f; a5_cb = 0; a5_buf[0] = 0;
    gy_input_mouse(-100, -100); frames(a5_item_scene, 2);
    /* the slider: press, two moves, release */
    a5_zero();
    a5_mouse_in(0, 0.9f); a5_item_scene();
    gy_input_button(0, 1); a5_item_scene();
    CHECK(a5_ac[0] && !a5_ac[1], "the slider held: active %d (the check box %d)", a5_ac[0], a5_ac[1]);
    a5_mouse_in(0, 0.5f); a5_item_scene();
    CHECK(a5_ac[0] && a5_ed[0] && a5_dn[0] == 0, "the slider dragged: active %d, edited %d, done %d", a5_ac[0], a5_ed[0], a5_dn[0]);
    a5_mouse_in(0, 0.6f); a5_item_scene();
    gy_input_button(0, 0); a5_item_scene(); a5_item_scene();   /* active ends with the release frame */
    CHECK(!a5_ac[0], "the slider let go is still active a frame later");
    frames(a5_item_scene, 1);
    CHECK(a5_dn[0] == 1 && a5_edn[0] >= 2, "the slider's drag: done %d times (want 1), edited in %d frames", a5_dn[0], a5_edn[0]);
    for (i = 1; i < 4; i++) others += a5_dn[i] + a5_edn[i];
    CHECK(others == 0, "the drag marked other widgets (%d)", others);
    LOG("slider: active while held, edited in %d frames, done once; ", a5_edn[0]);
    /* the check box: one click */
    a5_zero();
    a5_mouse_in(1, 0.1f); click_at(a5_item_scene, a5_px(a5_wr[1].x + 6), a5_px(a5_wr[1].y + a5_wr[1].h / 2));
    frames(a5_item_scene, 2);
    CHECK(a5_cb == 1 && a5_edn[1] == 1 && a5_dn[1] == 1 && a5_dn[0] == 0, "a click on the check box: on %d, edited %d, done %d (slider done %d)", a5_cb, a5_edn[1], a5_dn[1], a5_dn[0]);
    /* a click with no change (on the button): nothing */
    a5_zero();
    click_at(a5_item_scene, a5_px(a5_wr[3].x + 4), a5_px(a5_wr[3].y + a5_wr[3].h / 2));
    for (i = 0, others = 0; i < 4; i++) others += a5_dn[i] + a5_edn[i];
    CHECK(others == 0, "a button click counted as a change (%d)", others);
    /* the edit box: click in, type, leave by a click on the button */
    a5_zero();
    click_at(a5_item_scene, a5_px(a5_wr[2].x + a5_wr[2].w - 8), a5_px(a5_wr[2].y + a5_wr[2].h / 2));
    CHECK(a5_ac[2] && a5_fo[2], "the clicked edit box: active %d, focused %d", a5_ac[2], a5_fo[2]);
    type(a5_item_scene, "ab");
    CHECK(!strcmp(a5_buf, "ab") && a5_edn[2] >= 1 && a5_dn[2] == 0, "typing \"%s\": edited %d, done %d while it has the keys", a5_buf, a5_edn[2], a5_dn[2]);
    type(a5_item_scene, "c");
    click_at(a5_item_scene, a5_px(a5_wr[3].x + 4), a5_px(a5_wr[3].y + a5_wr[3].h / 2));
    frames(a5_item_scene, 2);
    CHECK(!a5_ac[2] && a5_dn[2] == 1, "the edit box left: active %d, done %d (want 1)", a5_ac[2], a5_dn[2]);
    LOG("check box: one change, done once; edit box: active with the keys, done once on leaving; ");
    /* gy_focus_next before the edit box: the keys, the text selected; typing replaces it */
    a5_zero();
    a5_fnext = 1; frames(a5_item_scene, 2);
    CHECK(a5_fo[2] && a5_ac[2] && gy__c.focus != 0, "gy_focus_next: the edit box focused %d, has the keys %d", a5_fo[2], a5_ac[2]);
    type(a5_item_scene, "zz");
    CHECK(!strcmp(a5_buf, "zz"), "typed after gy_focus_next: \"%s\" (want the old text replaced: \"zz\")", a5_buf);
    key(a5_item_scene, 0, GY_KEY_TAB);
    frames(a5_item_scene, 1);
    CHECK(a5_dn[2] == 1 && a5_fo[3], "Tab out: edit box done %d, the button focused %d", a5_dn[2], a5_fo[3]);
    LOG("gy_focus_next: the edit box takes the keys, all selected; Tab out gives done");
    return 1;
}

/* --- a typed number (gy_spin): its field has the keys under its own id; done only on leaving ------ */
static float a5_spv = 1;
static void a5_spin_scene(void) {
    gy_begin();
    gy_spin("count", &a5_spv, 1, 0, 1000, "%.0f"); a5_rec(0);
    gy_button("other"); a5_rec(3);
    gy_end();
}
static int t_a5_item_spin(void) {
    gy_shutdown();
    if (!open_at(360, 160)) return 0;
    a5_spv = 1;
    gy_input_mouse(-100, -100); frames(a5_spin_scene, 2);
    a5_zero();
    a5_fnext = 0;
    click_at(a5_spin_scene, a5_px(a5_wr[0].x + a5_wr[0].w / 2), a5_px(a5_wr[0].y + a5_wr[0].h / 2));
    key(a5_spin_scene, GY_MOD_CTRL, 'A');
    type(a5_spin_scene, "42");
    frames(a5_spin_scene, 1);
    LOG("typing: value %.0f, active %d, edited %d frames, done %d; ", a5_spv, a5_ac[0], a5_edn[0], a5_dn[0]);
    CHECK(a5_dn[0] == 0, "done while the field has the keys");
    key(a5_spin_scene, 0, GY_KEY_TAB);
    frames(a5_spin_scene, 2);
    LOG("after Tab: value %.0f, done %d; ", a5_spv, a5_dn[0]);
    CHECK(a5_spv == 42 && a5_dn[0] == 1, "after Tab: value %.0f, done %d (want 42, 1)", a5_spv, a5_dn[0]);
    return 1;
}

/* --- review cases: gy_scroll_here in a table's rows; a let-go displaced by another widget's change; a number
   box whose typing a click elsewhere takes ---------------------------------------------------------------- */
static gy_table a5_tb; static int a5_tb_row = -1, a5_tb_here, a5_tb_set = -1; static float a5_tb_top, a5_tb_vh, a5_tb_where; static gy_rect a5_tb_r;
static void a5_table_scene(void) {
    int i;
    gy_begin();
    gy_table_begin("a5t", &a5_tb, 150);       /* returns this frame's GY_TABLE_* changes, not success */
    {
        a5_tb_top = (float)gy__c.tb.in.y / gy__c.scale; a5_tb_vh = (float)gy__c.tb.in.h / gy__c.scale;   /* the rows' view */
        if (a5_tb_set >= 0) { gy_scroll_set(a5_tb_set); a5_tb_set = -1; }
        for (i = a5_tb.first; i <= a5_tb.last; i++) {
            gy_table_row(i);
            if (gy_table_cell()) {
                gy_button("b");
                if (i == a5_tb_row) { a5_tb_r = gy_last_rect(); if (a5_tb_here) { gy_scroll_here(a5_tb_where); a5_tb_here = 0; } }
            }
        }
        gy_table_end();
    }
    gy_end();
}
static int t_a5_scroll_table(void) {
    int row;
    gy_shutdown();
    if (!open_at(320, 240)) return 0;
    gy_table_init(&a5_tb, NULL, 0, 200, GY_TABLE_NOHEADER);
    frames(a5_table_scene, 2);
    a5_tb_set = 1000; frames(a5_table_scene, 3);
    CHECK(a5_tb.first > 20, "gy_scroll_set(1000) in a table: the first row shown is %d (f0 %.1f)", a5_tb.first, (double)gy__state(gy__c.tb.bid)->f0);
    row = a5_tb.first + 3;
    a5_tb_row = row; frames(a5_table_scene, 1);
    a5_tb_here = 1; a5_tb_where = 0; frames(a5_table_scene, 3);
    CHECK(a5_tb_r.h > 0, "table row %d was never drawn", row);
    CHECK(a5_abs(a5_tb_r.y - a5_tb_top) <= 2, "gy_scroll_here(0) on table row %d: its top %.1f, the view's top %.1f", row, a5_tb_r.y, a5_tb_top);
    a5_tb_here = 1; a5_tb_where = 1; frames(a5_table_scene, 3);
    CHECK(a5_abs(a5_tb_r.y + a5_tb_r.h - a5_tb_top - a5_tb_vh) <= 2, "gy_scroll_here(1) on table row %d: its bottom %.1f, the view's bottom %.1f", row, a5_tb_r.y + a5_tb_r.h, a5_tb_top + a5_tb_vh);
    LOG("table row %d to the top and to the bottom; ", row);
    return 1;
}

static float a5_nv = 3;
static void a5_num_scene(void) {
    gy_begin();
    if (a5_fnext) { gy_focus_next(); a5_fnext = 0; }
    gy_number("n", &a5_nv, 1, 0, 100); a5_rec(0);
    gy_edit("name", a5_buf, sizeof a5_buf); a5_rec(2);
    gy_button("other"); a5_rec(3);
    gy_slider("level", &a5_sv, 0, 1); a5_rec(1);
    gy_end();
}
static int t_a5_item_review(void) {
    int i, others;
    gy_shutdown();
    if (!open_at(360, 240)) return 0;
    a5_nv = 3; a5_buf[0] = 0; a5_sv = 0.25f;
    gy_input_mouse(-100, -100); frames(a5_num_scene, 2);
    /* the edit box typed in, then a press on the slider (it jumps there): both let go once */
    a5_zero();
    click_at(a5_num_scene, a5_px(a5_wr[2].x + a5_wr[2].w - 8), a5_px(a5_wr[2].y + a5_wr[2].h / 2));
    type(a5_num_scene, "q");
    gy_input_mouse(a5_px(a5_wr[1].x + a5_wr[1].w * 0.9f), a5_px(a5_wr[1].y + a5_wr[1].h / 2)); a5_num_scene();
    gy_input_button(0, 1); a5_num_scene(); gy_input_button(0, 0); frames(a5_num_scene, 3);
    CHECK(a5_dn[2] == 1 && a5_dn[1] == 1, "typed, then a slider press: edit box done %d, slider done %d (want 1, 1)", a5_dn[2], a5_dn[1]);
    /* the number box: focused from code, Enter to type, a new value, a click on the button takes it */
    a5_zero();
    a5_fnext = 1; frames(a5_num_scene, 2);
    key(a5_num_scene, 0, GY_KEY_ENTER);
    type(a5_num_scene, "7");
    CHECK(a5_dn[0] == 0, "the number box reported done while typing");
    click_at(a5_num_scene, a5_px(a5_wr[3].x + 4), a5_px(a5_wr[3].y + a5_wr[3].h / 2));
    frames(a5_num_scene, 2);
    for (i = 1, others = 0; i < 4; i++) others += a5_dn[i];
    CHECK(a5_nv == 7 && a5_dn[0] == 1 && others == 0, "the number box's typing taken by a click: value %.0f, done %d, other widgets done %d (want 7, 1, 0)", a5_nv, a5_dn[0], others);
    LOG("a let-go displaced by a slider press is still reported; the number box's typed value is its own done");
    return 1;
}

/* --- the clipboard from code: off screen GUICy's own copy, short and past 1,023 bytes; a paste ----- */
static char a5_pbuf[64];
static void a5_paste_scene(void) { gy_begin(); gy_edit("paste", a5_pbuf, sizeof a5_pbuf); gy_end(); }
static int t_a5_clipboard(void) {
    static char big[3001];
    int i;
    gy_shutdown();
    if (!open_at(300, 120)) return 0;
    gy_clipboard_set("copy \xc3\xa9t\xc3\xa9");
    CHECK(!strcmp(gy_clipboard_get(), "copy \xc3\xa9t\xc3\xa9"), "set then get: \"%s\"", gy_clipboard_get());
    for (i = 0; i < 3000; i++) big[i] = (char)('a' + i % 26);
    big[3000] = 0;
    gy_clipboard_set(big);
    CHECK(strlen(gy_clipboard_get()) == 3000 && !strcmp(gy_clipboard_get(), big), "3,000 bytes came back as %d", (int)strlen(gy_clipboard_get()));
    gy_clipboard_set("");
    CHECK(gy_clipboard_get()[0] == 0, "an empty set left \"%.20s\"", gy_clipboard_get());
    gy_clipboard_set(NULL);                    /* nothing happens */
    gy_clipboard_set("pasted");
    a5_pbuf[0] = 0;
    frames(a5_paste_scene, 1);
    gy__c.focus = gy__id("paste"); frames(a5_paste_scene, 1);
    key(a5_paste_scene, GY_MOD_CTRL, 'V');
    CHECK(!strcmp(a5_pbuf, "pasted"), "Ctrl+V after gy_clipboard_set: \"%s\"", a5_pbuf);
    LOG("set and get (UTF-8, 3,000 bytes, empty), and an edit box pastes it");
    return 1;
}
