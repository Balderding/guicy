/* q1: the library fixes from the review rounds (tools/rounds): each test fails on the code before its fix */

/* the int widgets keep an app value a float can't hold, and INT_MAX stays INT_MAX */
static int q1_v[4];
static void q1_int_scene(void) {
    gy_begin();
    gy_slider_i("s", &q1_v[0], 0, 2147483647);
    gy_number_i("n", &q1_v[1], 0, 2147483647);
    gy_spin_i("p", &q1_v[2], 1, 0, 2147483647);
    gy_field_int("f", &q1_v[3], 0, 2147483647);
    gy_end();
}
static int t_q1_int_exact(void) {
    int i;
    gy_shutdown();
    if (!open_at(400, 300)) return 0;
    gy_input_mouse(-100, -100);
    for (i = 0; i < 4; i++) q1_v[i] = 16777217;   /* 2^24 + 1: a float rounds it to 2^24 */
    frames(q1_int_scene, 3);
    for (i = 0; i < 4; i++) CHECK(q1_v[i] == 16777217, "int widget %d changed 16777217 to %d just by being shown", i, q1_v[i]);
    for (i = 0; i < 4; i++) q1_v[i] = 2147483647;
    frames(q1_int_scene, 3);
    for (i = 0; i < 4; i++) CHECK(q1_v[i] == 2147483647, "int widget %d changed INT_MAX to %d", i, q1_v[i]);
    CHECK(gy__f2i(2147483648.0f, 0, 2147483647) == 2147483647 && gy__f2i(-5.0f, 0, 10) == 0 && gy__f2i(4.6f, 0, 10) == 5
          && gy__f2i(-4.6f, -10, 10) == -5, "gy__f2i rounds and holds the value in [lo, hi]");
    return 1;
}

/* NULL from the app: an error, not a crash */
static int t_q1_null(void) {
    gy_theme t;
    gy_shutdown();
    CHECK(gy_open(NULL) == 0 && strstr(gy_last_error(), "NULL"), "gy_open(NULL): \"%s\"", gy_last_error());
    if (!open_at(200, 100)) return 0;
    t = *gy_theme_get();
    gy_theme_set(NULL);
    CHECK(!memcmp(&t, gy_theme_get(), sizeof t) && strstr(gy_last_error(), "NULL"), "gy_theme_set(NULL): \"%s\"", gy_last_error());
    return 1;
}

/* a dash far under a pixel returns (t stopped moving: a hang), with a bounded number of dashes */
static void q1_dash_scene(void) { gy_begin(); gy_canvas_dash(0, 10, 300, 10, 1, 1e-6f, GY_RGB(255, 255, 255)); gy_end(); }
static int t_q1_dash(void) {
    gy_shutdown();
    if (!open_at(320, 40)) return 0;
    frames(q1_dash_scene, 2);
    CHECK(gy__c.ninst < 20000, "a tiny dash drew %d instances", gy__c.ninst);
    return 1;
}

/* ids pushed past 32: their pops come first, so the outer scope's id stays */
static int t_q1_ids(void) {
    int i, d;
    gy_shutdown();
    if (!open_at(200, 100)) return 0;
    gy_begin();
    gy_id_push(7);
    for (i = 0; i < 40; i++) gy_id_push(i);
    for (i = 0; i < 40; i++) gy_id_pop();
    d = gy__c.id_depth;
    gy_id_pop();
    gy_end();
    CHECK(d == 1 && gy__c.id_over == 0, "after 41 pushes and 40 pops the depth is %d (1 wanted)", d);
    CHECK(strstr(gy_last_error(), "32 deep") != NULL, "the overflow set no error: \"%s\"", gy_last_error());
    return 1;
}

/* GDI objects: a rescale and a shutdown free every font (one leaked per rescale, still selected into the dc) */
static void q1_gdi_text(void) { gy_begin(); gy_text("GDI"); gy_end(); }
static int t_q1_gdi(void) {
    DWORD g0, g1;
    int i;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    frames(q1_gdi_text, 2);
    gy_shutdown();
    g0 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (i = 0; i < 10; i++) {
        if (!open_at(300, 200)) return 0;
        gy_scale_set(1.5f); frames(q1_gdi_text, 2);
        gy_scale_set(1.25f); frames(q1_gdi_text, 2);
        gy_scale_set(1.0f); frames(q1_gdi_text, 2);
        gy_shutdown();
    }
    g1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(g1 <= g0, "GDI objects went from %lu to %lu over 10 opens with 3 rescales each", (unsigned long)g0, (unsigned long)g1);
    return 1;
}
