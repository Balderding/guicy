/* w2_tests.inc - W2a (plans/w2.md, revision 9): menus, the menu bar, the context menu and its keys.
   Included into gytest.c after v1_tests.inc (it uses the v1 scene and its helpers). */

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
