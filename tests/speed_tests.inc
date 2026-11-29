/* speed_tests.inc - the speed group's tests (plans/speed.md 4), included by gytest.c. */

/* --- S1: the same list ----------------------------------------------------------------------------- */
static int ss_img, ss_clip_w, ss_cap;          /* the image drawn; the clip's width; 1: the ord push must fail */
static void ss_scene(void) {
    static const float three[3] = { 110, 110, -1 };
    gy_begin();
    gy_text("GUICy: the same list");
    gy_row(3, three);
    gy_button("Build"); gy_button("Stop"); gy_button("Open folder");
    gy_row(0, NULL);
    gy_check("Pixel look", &s_check_a);
    gy_image(ss_img, 32, 32);
    {   /* a box under a clip of its own: the clip changes, the instance does not */
        int c = gy__clip_push((gy__ir){ 200, 150, ss_clip_w, 40 }), old = GY__L.clip;
        GY__L.clip = c;
        gy__box((gy__ir){ 190, 140, 120, 60 }, gy_theme_get()->accent, gy_theme_get()->border, 6, 1);
        GY__L.clip = old;
    }
    if (ss_cap) gy__c.frame.reserved = gy__c.frame.used;   /* the arena is full: gy__render's ord push fails */
    gy_end();
}

static int ss_run(int flags, uint64_t *tp, int *dirty, int *same, int *hashed, int *nfr) {
    static unsigned char px[8 * 8 * 4];
    static gy_theme th;
    size_t keep;
    int n = 0, i;
    s_check_a = 0; ss_clip_w = 60; ss_cap = 0;
    for (i = 0; i < (int)sizeof px; i++) px[i] = (unsigned char)(i * 7);
    if (!open_at(420, 250)) return 0;
    gy_speed(flags);
    ss_img = gy_image_make(8, 8, px, GY_FMT_RGBA);
    gy_input_mouse(-100, -100);
#define SS_FRAME() do { int s0 = gy_get_stats().same_lists; ss_scene(); dirty[n] = gy_get_stats().dirty_tiles; \
                        same[n] = gy_get_stats().same_lists - s0; hashed[n] = gy_get_stats().hashed; n++; } while (0)
    SS_FRAME(); SS_FRAME();                    /* 0, 1: unchanged */
    memcpy(tp, gy__c.tile_prev, sizeof(uint64_t) * (size_t)(gy__c.tiles_x * gy__c.tiles_y));
    for (i = 0; i < (int)sizeof px; i++) px[i] = (unsigned char)(i * 11);
    gy_image_update(ss_img, px, GY_FMT_RGBA); SS_FRAME();   /* 2: (a) the image changed */
    SS_FRAME();                                /* 3: unchanged again */
    ss_clip_w = 90; SS_FRAME();                /* 4: (b) a clip changed, the instances did not */
    SS_FRAME();                                /* 5 */
    th = *gy_theme_get(); th.bg = GY_RGB(20, 22, 40); gy_theme_set(&th); SS_FRAME();   /* 6: (c) another background */
    SS_FRAME();                                /* 7 */
    keep = gy__c.frame.reserved;
    ss_clip_w = 70; ss_cap = 1;                /* 8: (d) a changed list whose ord push fails */
    {   int s0 = gy_get_stats().same_lists; ss_scene(); same[n] = gy_get_stats().same_lists - s0; }
    ss_cap = 0; gy__c.frame.reserved = keep;
    dirty[n] = gy_get_stats().dirty_tiles; hashed[n] = gy_get_stats().hashed; n++;
    SS_FRAME();                                /* 9: an equal list after the failure */
    SS_FRAME();                                /* 10 */
#undef SS_FRAME
    *nfr = n;
    return 1;
}

static int t_speed_same_list(void) {
    static uint64_t tp_on[GY__MAX_TILES], tp_off[GY__MAX_TILES];
    int d_on[16], d_off[16], s_on[16], s_off[16], h_on[16], h_off[16], n_on, n_off, i, nt;
    uint64_t pic, pic_off;
    if (!ss_run(0, tp_off, d_off, s_off, h_off, &n_off)) return 0;
    pic_off = frame_hash();
    gy_shutdown();
    if (!ss_run(GY_SPEED_ALL, tp_on, d_on, s_on, h_on, &n_on)) return 0;
    pic = frame_hash();
    nt = gy__c.tiles_x * gy__c.tiles_y;
    LOG("same lists per frame:"); for (i = 0; i < n_on; i++) LOG(" %d", s_on[i]);
    LOG("; dirty tiles on/off:"); for (i = 0; i < n_on; i++) LOG(" %d/%d", d_on[i], d_off[i]);
    LOG("; ");
    CHECK(s_on[1] == 1 && h_on[1] == 0 && d_on[1] == 0, "the unchanged frame 2: same %d, hashed %d, dirty %d", s_on[1], h_on[1], d_on[1]);
    CHECK(!memcmp(tp_on, tp_off, sizeof(uint64_t) * (size_t)nt), "tile_prev after the same list differs from the S1-off run");
    CHECK(s_on[2] == 0 && s_on[4] == 0 && s_on[6] == 0 && s_on[8] == 0 && s_on[9] == 0, "a changed image, clip, background or a failed render was taken as a same list");
    CHECK(s_on[3] == 1 && s_on[5] == 1 && s_on[7] == 1 && s_on[10] == 1, "an unchanged frame after a change was not a same list");
    for (i = 0; i < n_on; i++) CHECK(d_on[i] == d_off[i] && s_off[i] == 0, "frame %d: dirty tiles %d with S1, %d without", i, d_on[i], d_off[i]);
    CHECK(pic == pic_off, "the last picture differs from the S1-off run");
    return 1;
}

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
