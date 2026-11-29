/* speed_tests.inc - the speed group's tests (plans/speed.md 4), included by gytest.c. */

/* --- windowed ------------------------------------------------------------------------------------ */

/* pump the queue empty and run every frame it asks for (the gy_frame loop of an app) */
static void w_pump_frames(void (*body)(void)) {
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    while (gy_wants_frame()) { gy_frame(); body(); gy_end(); }
}

/* S0, the leave question: does a WM_MOUSELEAVE follow every posted move on gytest's hidden desktop?
   100 posted moves to a gy_open window, each pumped with its frames; leaves / moves is logged */
static int t_w_speed_leaves(void) {
    int i, l0, l1;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_speed_leaves", .w = 420, .h = 200 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    w_chk = 0;
    w_pump_frames(w_body);
    l0 = gy_get_stats().leaves;
    for (i = 0; i < 100; i++) {
        int x = 20 + (i * 37) % 380, y = 20 + (i * 53) % 160;
        PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        w_pump_frames(w_body);
    }
    l1 = gy_get_stats().leaves;
    LOG("100 posted moves: %d leaves (%.2f per move); ", l1 - l0, (double)(l1 - l0) / 100.0);
    return 1;
}
