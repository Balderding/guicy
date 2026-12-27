/* l2_tests.inc - 1.0 L2 (plans/plan-1.0.md 1): the log view (kinds, filter, search, follow, copy, lines from
   other threads, a million lines) and the debug parts (the duplicate-id check, the inspector, gy_debug_stats).
   Off screen, on the fake clock. Included after p2_tests.inc (p3_hash, an_on / an_off). */
static gy_log l2_g;
static int l2_flags;
static void l2_scene(void) {
    gy_begin();
    l2_flags = gy_log_view("log", &l2_g, 0, 0);
    gy_end();
}
static double l2_off(void) {                   /* the list's scroll offset (gy_table_begin's bid inside the view's id) */
    uint32_t id;
    gy_id_push((int)gy__id("log")); id = gy__id("##rows") ^ 0xB0D1u; gy_id_pop();
    return gy__soff(gy__state(id));
}
static double l2_end(void) {
    uint32_t id;
    gy__st *s;
    gy_id_push((int)gy__id("log")); id = gy__id("##rows") ^ 0xB0D1u; gy_id_pop();
    s = gy__state(id);
    return gy__scont(s) - (double)s->f2 > 0 ? gy__scont(s) - (double)s->f2 : 0;
}

/* kinds, lines split at line breaks, counts, the kind filter, the case-blind search, the cap, clear */
static int t_l2_log_basic(void) {
    int k, i;
    gy_log LG = { 0 }, *g = &LG;                 /* zeroed: made on the first add */
    gy_log_add(g, GY_LOG_INFO, "started");
    gy_log_add(g, GY_LOG_WARN, "disk almost full\r\nsecond line");
    gy_log_addf(g, GY_LOG_ERROR, "error %d: %s", 42, "No Such File");
    gy_log_add(g, GY_LOG_DEBUG, "x = 1");
    gy_log_add(g, 99, "a bad kind is info");
    CHECK(gy_log_count(g, -1) == 6, "6 lines held, got %d", gy_log_count(g, -1));
    CHECK(gy_log_count(g, GY_LOG_WARN) == 2 && gy_log_count(g, GY_LOG_INFO) == 2 && gy_log_count(g, GY_LOG_ERROR) == 1, "counts by kind");
    CHECK(!strcmp(gy_log_line(g, 2, &k), "second line") && k == GY_LOG_WARN, "line 2: '%s' kind %d", gy_log_line(g, 2, NULL), k);
    CHECK(!strcmp(gy_log_line(g, 3, &k), "error 42: No Such File") && k == GY_LOG_ERROR, "the formatted line");
    CHECK(!gy_log_line(g, 6, &k) && k == -1 && !gy_log_line(g, -1, NULL), "outside: NULL");
    gy_log_filter(g, GY_LOG_SHOW_WARN | GY_LOG_SHOW_ERROR, "");
    CHECK(gy_log_shown(g) == 3 && gy_log_shown_line(g, 0) == 1 && gy_log_shown_line(g, 2) == 3, "warn + error: %d shown", gy_log_shown(g));
    gy_log_filter(g, GY_LOG_SHOW_ALL, "no SUCH");
    CHECK(gy_log_shown(g) == 1 && gy_log_shown_line(g, 0) == 3, "the search is case-blind: %d shown", gy_log_shown(g));
    gy_log_add(g, GY_LOG_INFO, "another no such thing");
    CHECK(gy_log_shown(g) == 2 && gy_log_shown_line(g, 1) == 6, "a new line that matches joins the shown list");
    gy_log_filter(g, GY_LOG_SHOW_INFO, NULL);
    CHECK(gy_log_shown(g) == 1, "NULL keeps the search: %d", gy_log_shown(g));
    gy_log_clear(g);
    CHECK(gy_log_count(g, -1) == 0 && gy_log_shown(g) == 0, "clear");
    gy_log_free(g);
    CHECK(!LG.impl && gy_log_count(g, -1) == 0, "free zeroes it");
    CHECK(gy_log_init(g, 1000), "gy_log_init: %s", gy_last_error());                      /* the cap: the oldest eighth goes, the newest stay in order */
    for (i = 0; i < 2500; i++) gy_log_addf(g, i % 3 == 0 ? GY_LOG_WARN : GY_LOG_INFO, "line %d", i);
    k = gy_log_count(g, -1);
    CHECK(k <= 1000 && k > 800, "capped at 1000: %d held", k);
    CHECK(!strcmp(gy_log_line(g, k - 1, NULL), "line 2499"), "the newest last");
    {   char want[32]; snprintf(want, sizeof want, "line %d", 2500 - k);
        CHECK(!strcmp(gy_log_line(g, 0, NULL), want), "oldest '%s', want '%s'", gy_log_line(g, 0, NULL), want); }
    CHECK(gy_log_count(g, GY_LOG_WARN) + gy_log_count(g, GY_LOG_INFO) == k, "counts follow the drop");
    gy_log_filter(g, GY_LOG_SHOW_WARN, "");
    CHECK(gy_log_shown(g) == gy_log_count(g, GY_LOG_WARN), "the shown list follows the drop");
    gy_log_free(g);
    gy_log_free(NULL); gy_log_add(NULL, 0, "x"); gy_log_add_mt(NULL, 0, "x");   /* NULL does nothing */
    LOG("kinds, splits, filter, case-blind search, cap %d of 2500 kept in order; ", k);
    return 1;
}

/* the view: follow keeps the newest line in sight, a wheel up stops it, back at the end starts it; idle */
static int t_l2_log_view(void) {
    int i;
    uint64_t h0, h1;
    gy_shutdown();
    if (!open_at(600, 400)) return 0;
    gy_log_init(&l2_g, 0);
    for (i = 0; i < 500; i++) gy_log_addf(&l2_g, i & 3, "line %d", i);
    gy_input_mouse(300, 250);
    frames(l2_scene, 2);
    CHECK(gy_log_follow(&l2_g, -1) == 1 && l2_off() == l2_end() && l2_end() > 0, "follow: at the end (%g of %g)", l2_off(), l2_end());
    gy_log_add(&l2_g, GY_LOG_WARN, "newest");
    frames(l2_scene, 2);
    CHECK(l2_off() == l2_end(), "a new line: still at the end (%g of %g)", l2_off(), l2_end());
    gy_input_wheel(1); tick(16); l2_scene(); l2_scene();
    CHECK(l2_off() < l2_end() && !gy_log_follow(&l2_g, -1), "a wheel up stops following (%g of %g)", l2_off(), l2_end());
    {   double o = l2_off();
        gy_log_add(&l2_g, GY_LOG_INFO, "one more");
        frames(l2_scene, 2);
        CHECK(l2_off() == o, "not following: the view stays (%g, was %g)", l2_off(), o); }
    for (i = 0; i < 10; i++) { gy_input_wheel(-1); tick(16); l2_scene(); }
    l2_scene();
    CHECK(gy_log_follow(&l2_g, -1) == 1, "back at the end: following again");
    {   int idle = p3_idle(l2_scene), n = 0;
        while (gy__c.passes > 0 && n++ < 10) { l2_scene(); if (gy__c.passes > 0) gy__c.passes--; }
        CHECK(idle && !gy__c.passes, "frames asked for with no new line (idle %d, passes %d)", idle, gy__c.passes); }
    h0 = p3_hash();
    gy_log_filter(&l2_g, GY_LOG_SHOW_ERROR, "");
    frames(l2_scene, 2);
    h1 = p3_hash();
    CHECK(h0 != h1 && gy_log_shown(&l2_g) == 125, "the filter: %d shown", gy_log_shown(&l2_g));
    gy_log_filter(&l2_g, GY_LOG_SHOW_ALL, "");
    frames(l2_scene, 2);
    CHECK(p3_hash() == h0, "the filter off again: the same picture");
    gy_log_free(&l2_g);
    LOG("follow, wheel stop, end restart, 0 idle frames, filter redraws; ");
    return 1;
}

/* Copy: the shown lines, one a line, no break after the last */
static int t_l2_log_copy(void) {
    gy_log LG = { 0 }, *g = &LG;
    const char *c;
    gy_shutdown();
    if (!open_at(400, 300)) return 0;
    gy_log_add(g, GY_LOG_INFO, "alpha");
    gy_log_add(g, GY_LOG_WARN, "beta");
    gy_log_add(g, GY_LOG_INFO, "gamma");
    gy_log_filter(g, GY_LOG_SHOW_INFO, "");
    CHECK(gy_log_copy(g) == 2, "2 lines copied");
    gy_begin(); c = gy_clipboard_get(); gy_end();
    CHECK(!strcmp(c, "alpha\ngamma") || !strcmp(c, "alpha\r\ngamma"), "the clipboard: '%s'", c);
    gy_log_free(g);
    LOG("copied the shown lines; ");
    return 1;
}

/* lines from 4 threads at once: none lost, each thread's in its own order */
static gy_log l2_mt;
static DWORD WINAPI l2_thread(LPVOID p) {
    int t = (int)(intptr_t)p, i;
    char b[48];
    for (i = 0; i < 20000; i++) { snprintf(b, sizeof b, "t%d %d", t, i); gy_log_add_mt(&l2_mt, t & 3, b); }
    return 0;
}
static int t_l2_log_mt(void) {
    HANDLE th[4];
    int t, i, last[4] = { -1, -1, -1, -1 }, n = 0;
    gy_log_init(&l2_mt, 0);
    for (t = 0; t < 4; t++) th[t] = CreateThread(NULL, 0, l2_thread, (LPVOID)(intptr_t)t, 0, NULL);
    for (i = 0; i < 2000; i++) n += gy_log_drain(&l2_mt);   /* drains while they write */
    WaitForMultipleObjects(4, th, TRUE, INFINITE);
    for (t = 0; t < 4; t++) CloseHandle(th[t]);
    gy_log_drain(&l2_mt);
    CHECK(gy_log_count(&l2_mt, -1) == 80000, "80000 lines, got %d (%d early)", gy_log_count(&l2_mt, -1), n);
    for (i = 0; i < 80000; i++) {
        int k, a, b;
        const char *s = gy_log_line(&l2_mt, i, &k);
        CHECK(sscanf(s, "t%d %d", &a, &b) == 2 && a >= 0 && a < 4 && k == (a & 3), "line %d: '%s'", i, s);
        CHECK(b == last[a] + 1, "thread %d: %d after %d", a, b, last[a]);
        last[a] = b;
    }
    gy_log_free(&l2_mt);
    LOG("80000 lines from 4 threads, in order per thread; ");
    return 1;
}

/* a million lines: adding, a search over all of them and a frame of the view stay fast */
static double l2_ms(LARGE_INTEGER a) { LARGE_INTEGER b, f; QueryPerformanceCounter(&b); QueryPerformanceFrequency(&f); return (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart; }
static int t_l2_log_big(void) {
    LARGE_INTEGER t0;
    double add, search, fr = 0, f1;
    int i;
    gy_shutdown();
    if (!open_at(800, 600)) return 0;
    gy_log_init(&l2_g, 0);
    QueryPerformanceCounter(&t0);
    for (i = 0; i < 1000000; i++) gy_log_addf(&l2_g, i % 7 == 0 ? GY_LOG_WARN : GY_LOG_INFO, "%07d some log text of a usual length, here", i);
    add = l2_ms(t0);
    CHECK(gy_log_count(&l2_g, -1) == 1000000, "1,000,000 held: %d", gy_log_count(&l2_g, -1));
    gy_input_mouse(400, 300);
    frames(l2_scene, 2);
    for (i = 0; i < 20; i++) {                 /* 20 wheel notches, then a jump: each a frame */
        QueryPerformanceCounter(&t0);
        gy_input_wheel(i < 10 ? 3.0f : -1.0f); tick(16); l2_scene();
        f1 = l2_ms(t0); if (f1 > fr) fr = f1;
    }
    QueryPerformanceCounter(&t0);
    gy_log_filter(&l2_g, GY_LOG_SHOW_ALL, "0500000 SOME");
    search = l2_ms(t0);
    CHECK(gy_log_shown(&l2_g) == 1, "one line matches: %d", gy_log_shown(&l2_g));
    l2_scene();
    CHECK(add < 4000 && fr < 100 && search < 2000, "too slow: add %.0f ms, worst frame %.1f ms, search %.0f ms", add, fr, search);
    gy_log_free(&l2_g);
    LOG("1M lines: added in %.0f ms, worst scroll frame %.1f ms, search %.0f ms; ", add, fr, search);
    return 1;
}

/* the duplicate-id check: two buttons with one label are caught; "##" ids are not; stats */
static int l2_quiet(scene_fn f) {             /* the asked-for passes run out: idle = 0 frames */
    int n = 0;
    while (gy__c.passes > 0 && n++ < 10) { f(); if (gy__c.passes > 0) gy__c.passes--; }
    return !gy__c.passes;
}
static int l2_dup;
static void l2_dup_scene(void) {
    gy_begin();
    gy_button(l2_dup ? "Same" : "Same##a");
    gy_button(l2_dup ? "Same" : "Same##b");
    gy_button("Other");
    gy_end();
}
static int t_l2_dup_ids(void) {
    gy_debug_info d;
    uint64_t h0, h1, h2;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    l2_dup = 0; frames(l2_dup_scene, 2);
    d = gy_debug_stats();
    CHECK(d.built == 1 && d.dup_ids == 0 && d.widgets == 3, "no duplicate: dups %d widgets %d", d.dup_ids, d.widgets);
    l2_dup = 1; frames(l2_dup_scene, 2);
    d = gy_debug_stats();
    CHECK(d.dup_ids == 1 && d.dup_id == gy__id("Same") && d.dup_total >= 2, "two \"Same\": dups %d id %08x", d.dup_ids, d.dup_id);
    CHECK(d.w == 300 && d.h == 200 && d.frames > 0 && d.instances > 0, "stats: %dx%d frames %d instances %d", d.w, d.h, d.frames, d.instances);
    /* the inspector: off draws exactly what was drawn; on frames the button under the mouse */
    gy_input_mouse(-100, -100); frames(l2_dup_scene, 2); h0 = p3_hash();
    gy_input_mouse(20, 60); frames(l2_dup_scene, 2); h1 = p3_hash();
    gy_debug_inspect(1); frames(l2_dup_scene, 2); h2 = p3_hash();
    CHECK(h2 != h1, "the inspector drew nothing");
    gy_debug_inspect(0); frames(l2_dup_scene, 2);
    CHECK(p3_hash() == h1 && l2_quiet(l2_dup_scene), "the inspector off: the picture is back, then idle");
    gy_input_mouse(-100, -100); frames(l2_dup_scene, 2);
    CHECK(p3_hash() == h0, "no mouse: the same picture");
    l2_dup = 0;
    LOG("a duplicate id caught (%08x); inspector on and off; ", d.dup_id);
    return 1;
}

/* gy_debug_stats sees a tween move and stop */
static int t_l2_stats(void) {
    gy_debug_info d;
    int done = 0, moving = 0, n;
    gy_shutdown();
    if (!open_at(200, 100)) return 0;
    an_on(GY_MOTION_FULL);
    gy_begin(); (void)gy_tween("l2t", 0, 200, GY_EASE_LINEAR, &done); gy_end();
    gy_begin(); (void)gy_tween("l2t", 100, 200, GY_EASE_LINEAR, &done); gy_end();
    for (n = 0; n < 40; n++) {
        tick(16);
        gy_begin(); (void)gy_tween("l2t", 100, 200, GY_EASE_LINEAR, &done); gy_end();
        d = gy_debug_stats();
        if (d.tweens_moving) moving++;
        if (done) break;
    }
    an_off();
    d = gy_debug_stats();
    CHECK(moving > 5 && d.tweens >= 1 && d.tweens_moving == 0, "tween: moving in %d frames, slots %d, moving now %d", moving, d.tweens, d.tweens_moving);
    LOG("a tween seen moving for %d frames, then at rest; ", moving);
    return 1;
}

#define L2_TEST_ROWS \
    { "l2_log_basic", t_l2_log_basic, 1 }, \
    { "l2_log_view", t_l2_log_view, 1 }, \
    { "l2_log_copy", t_l2_log_copy, 1 }, \
    { "l2_log_mt", t_l2_log_mt, 1 }, \
    { "l2_log_big", t_l2_log_big, 1 }, \
    { "l2_dup_ids", t_l2_dup_ids, 1 }, \
    { "l2_stats", t_l2_stats, 1 },
