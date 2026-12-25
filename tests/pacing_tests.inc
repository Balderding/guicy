/* pacing_tests.inc - even frame pacing (the frame wait's high-resolution timer, plans/research-next.md 2.1 note 1)
   and gy_anim (note 9). Included into gytest.c after q1_tests.inc (v1_tests.inc's LOG, CHECK, open_at, tick).
   All off screen: gy__frame_sleep is gy_frame's own wait loop, run here without a window. The pc_ stubs stand in
   for the clock, the timer and the wait (gy__pace), so the counts are exact and no test sleeps; pacing_real runs
   the real three once, for a third of a second. */
#define PC_TIMER ((HANDLE)(intptr_t)0x5A5A0)
#define PC_MS 10000u                           /* 100 ns units in a millisecond */
static uint64_t pc_now;                        /* the stub clock, 100 ns units */
static int64_t pc_due;                         /* the armed timer: that long from pc_now */
static int pc_timer_ok, pc_armed, pc_creates, pc_sets, pc_waits, pc_idle_waits, pc_timeouts, pc_bad, pc_anim_ms;
static gy__pace_t pc_keep;
static uint64_t pc_clock(void) { return pc_now; }
static HANDLE WINAPI pc_create(LPSECURITY_ATTRIBUTES sa, LPCWSTR name, DWORD flags, DWORD access) {
    (void)sa; (void)name; (void)access;
    pc_creates++;
    if (flags != 2) pc_bad++;                  /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, auto-reset */
    return pc_timer_ok ? PC_TIMER : NULL;
}
static BOOL WINAPI pc_set(HANDLE h, const LARGE_INTEGER *due, LONG period, PTIMERAPCROUTINE fn, LPVOID arg, BOOL resume) {
    (void)arg;
    pc_sets++;
    if (h != PC_TIMER || due->QuadPart > 0 || period || fn || resume) pc_bad++;
    pc_due = -due->QuadPart; pc_armed = 1;
    return TRUE;
}
static DWORD WINAPI pc_wait(DWORD n, const HANDLE *hs, DWORD ms, DWORD mask, DWORD flags) {
    pc_waits++;
    if (mask != QS_ALLINPUT || flags != MWMO_INPUTAVAILABLE) pc_bad++;
    if (n == 1 && hs[0] == PC_TIMER && pc_armed && ms != INFINITE) {   /* the timer ends it, to 100 ns */
        if ((int64_t)ms * PC_MS < pc_due) pc_bad++;                    /* the timeout would have cut it short */
        pc_now += (uint64_t)pc_due; pc_armed = 0;
        return WAIT_OBJECT_0;
    }
    if (n) pc_bad++;                           /* a handle that is not the armed timer */
    if (ms == INFINITE) {                      /* at rest: 60 s pass, then the test's own event ends the wait */
        pc_idle_waits++;
        pc_now += 60000 * (uint64_t)PC_MS;
        gy__c.passes = 1;
        return WAIT_OBJECT_0;
    }
    pc_timeouts++;                             /* a millisecond timeout ends on Windows' next 15.625 ms step */
    pc_now = (pc_now + (uint64_t)ms * PC_MS + 156249u) / 156250u * 156250u;
    return WAIT_TIMEOUT;
}
static void pc_stub(int timer_ok) {
    pc_keep = gy__pace;
    gy__pace.clock = pc_clock; gy__pace.create = pc_create; gy__pace.set = pc_set; gy__pace.wait = pc_wait;
    gy__pace.timer = NULL; gy__pace.tried = 0;
    pc_now = 5000000 * (uint64_t)PC_MS + 4321; /* not on a millisecond */
    pc_timer_ok = timer_ok;
    pc_armed = pc_creates = pc_sets = pc_waits = pc_idle_waits = pc_timeouts = pc_bad = 0;
}
static void pc_unstub(void) { gy__pace = pc_keep; }
/* one frame of the app's loop after gy__frame_sleep said 1 (what gy_frame does next); it costs 0.7 ms */
static void pc_frame(void) {
    if (gy__c.passes > 0) gy__c.passes--;
    gy_begin(); gy_text("pacing"); if (pc_anim_ms) gy_animate(pc_anim_ms); gy_end();
    pc_now += 7000;
}
static void pc_settle(void) { int n = 0; pc_frame(); while (gy__c.passes > 0 && n++ < 20) pc_frame(); }
/* frames in one second of the loop; lo, hi: the shortest and longest time from one frame's start to the next */
static int pc_second(int64_t *lo, int64_t *hi) {
    uint64_t t0 = pc_now, last = 0;
    int n = 0;
    *lo = INT64_MAX; *hi = 0;
    for (;;) {
        if (!gy__frame_sleep() || pc_now - t0 >= 1000 * (uint64_t)PC_MS || n > 5000) break;
        if (last) { int64_t g = (int64_t)(pc_now - last); if (g < *lo) *lo = g; if (g > *hi) *hi = g; }
        last = pc_now;
        pc_frame(); n++;
    }
    return n;
}

/* gy_animate(16) with the timer: 62.5 frames a second, every one 16.0 ms after the last */
static int t_pacing_timer(void) {
    int64_t lo, hi;
    int n, ok;
    if (!frame_open(200, 80)) return 0;
    pc_stub(1);
    pc_anim_ms = 16; pc_settle();
    n = pc_second(&lo, &hi);
    ok = n >= 62 && n <= 63 && lo == 16 * (int64_t)PC_MS && hi == lo && pc_creates == 1 && pc_sets == pc_waits && !pc_timeouts && !pc_idle_waits && !pc_bad;
    LOG("gy_animate(16) for 1 s on the stub clock: %d frames (62.5 +- 1), %lld to %lld x 100 ns apart, timer made %d, armed %d of %d waits, %d timeouts, %d endless, %d bad; ",
        n, (long long)lo, (long long)hi, pc_creates, pc_sets, pc_waits, pc_timeouts, pc_idle_waits, pc_bad);
    pc_unstub();
    gy_begin(); gy_text("pacing"); gy_end();
    return ok;
}

/* no timer to be had (before Windows 10 1803): the wait is the millisecond timeout as before, asked for once */
static int t_pacing_fallback(void) {
    int64_t lo, hi;
    int n, ok;
    if (!frame_open(200, 80)) return 0;
    pc_stub(0);
    pc_anim_ms = 16; pc_settle();
    n = pc_second(&lo, &hi);
    ok = n >= 30 && n <= 34 && pc_creates == 1 && !pc_sets && pc_timeouts == pc_waits && !pc_idle_waits && !pc_bad;
    LOG("no timer: %d frames in 1 s (the old 31.25 ms grid: 32), %lld to %lld x 100 ns apart, asked for the timer %d time(s), armed %d, %d timeouts of %d waits, %d bad; ",
        n, (long long)lo, (long long)hi, pc_creates, pc_sets, pc_timeouts, pc_waits, pc_bad);
    pc_unstub();
    gy_begin(); gy_text("pacing"); gy_end();
    return ok;
}

/* at rest the wait is endless and holds no timer: 0 frames in 60 s; the same after an animation ends */
static int t_pacing_idle(void) {
    gy_stats a, b;
    uint64_t t0;
    int64_t lo, hi;
    int ok, r, n, waits2, idle2, sets2;
    if (!frame_open(200, 80)) return 0;
    pc_stub(1);
    pc_anim_ms = 0; pc_settle();
    a = gy_get_stats(); t0 = pc_now;
    r = gy__frame_sleep();
    b = gy_get_stats();
    ok = r == 1 && a.frames == b.frames && pc_now - t0 == 60000 * (uint64_t)PC_MS && pc_waits == 1 && pc_idle_waits == 1 && !pc_creates && !pc_sets && !pc_bad;
    LOG("at rest: %d frames in %llu s, %d wait(s), %d endless, timer made %d, armed %d; ", b.frames - a.frames,
        (unsigned long long)((pc_now - t0) / (1000 * (uint64_t)PC_MS)), pc_waits, pc_idle_waits, pc_creates, pc_sets);
    pc_frame(); pc_settle();
    pc_anim_ms = 16; pc_frame();               /* a second of animation, then none */
    n = pc_second(&lo, &hi);
    pc_anim_ms = 0; pc_settle();
    while (gy__c.anim_on && gy__frame_sleep()) pc_frame();   /* the frame the last gy_animate asked for */
    pc_settle();
    waits2 = pc_waits; idle2 = pc_idle_waits; sets2 = pc_sets;
    a = gy_get_stats(); t0 = pc_now;
    r = gy__frame_sleep();
    b = gy_get_stats();
    if (!(r == 1 && n >= 62 && a.frames == b.frames && pc_now - t0 == 60000 * (uint64_t)PC_MS && pc_waits == waits2 + 1 && pc_idle_waits == idle2 + 1 && pc_sets == sets2 && !pc_bad)) ok = 0;
    LOG("after %d animated frames: %d frames in %llu s, %d wait(s), %d endless, armed %d more, %d bad; ", n, b.frames - a.frames,
        (unsigned long long)((pc_now - t0) / (1000 * (uint64_t)PC_MS)), pc_waits - waits2, pc_idle_waits - idle2, pc_sets - sets2, pc_bad);
    pc_unstub();
    gy_begin(); gy_text("pacing"); gy_end();
    return ok;
}

/* the real clock, timer and wait: 20 frames of gy_animate(16) are never early, and the clock stays inside
   GetTickCount's step. How even they are on this PC is logged, not judged (other programs run too) */
static int t_pacing_real(void) {
    LARGE_INTEGER f, q0, q1;
    double ms;
    DWORD tk, fine;
    int i, ok, d;
    if (!frame_open(200, 80)) return 0;
    gy__c.test_clock = 0;
    pc_anim_ms = 16; pc_now = 0;
    gy_begin(); gy_text("pacing"); gy_animate(16); gy_end();
    while (gy__c.passes > 0) { gy__c.passes--; gy_begin(); gy_text("pacing"); gy_animate(16); gy_end(); }
    QueryPerformanceFrequency(&f); QueryPerformanceCounter(&q0);
    for (i = 0; i < 20; i++) { if (!gy__frame_sleep()) break; pc_frame(); }
    QueryPerformanceCounter(&q1);
    ms = (double)(q1.QuadPart - q0.QuadPart) * 1000.0 / (double)f.QuadPart;
    for (d = 0, ok = 1; d < 50; d++) {         /* the fine clock against GetTickCount, 50 readings 1 ms apart */
        tk = GetTickCount(); fine = gy__os.ticks();
        if ((int)(fine - tk) < 0 || (int)(fine - tk) > 48 + 16) ok = 0;
        Sleep(1);
    }
    LOG("real: 20 frames of gy_animate(16) in %.1f ms (%.1f a frame; timer %s), the clock %s GetTickCount's step; ", ms, ms / 20,
        gy__pace.timer ? "made" : "not made", ok ? "inside" : "OUTSIDE");
    if (i != 20 || ms < 19 * 16 - 1) { LOG("too early or cut short (%d frames); ", i); ok = 0; }
    gy_begin(); gy_text("pacing"); gy_end();
    return ok;
}

/* --- gy_anim ------------------------------------------------------------------------------------------- */
static int pn_on;
static BOOL (WINAPI *pn_prev)(UINT, UINT, PVOID, UINT);
static BOOL WINAPI pn_spi(UINT a, UINT n, PVOID p, UINT w) {
    if (a == 0x1042) { *(BOOL *)p = pn_on; return TRUE; }   /* SPI_GETCLIENTAREAANIMATION */
    return pn_prev(a, n, p, w);
}
static float pn_target, pn_got, pn_got2, pn_other;
static int pn_ms;
static void pn_scene(void) {
    gy_begin();
    gy_text("gy_anim");
    pn_got = gy_anim("slide", pn_target, pn_ms);
    pn_got2 = gy_anim("slide", pn_target, pn_ms);          /* asked twice in a frame: the same value */
    pn_other = gy_anim("other", 7.0f, 200);                /* another id: its own value, at rest */
    (void)gy_button("slide");                              /* a widget with the same label: its own state */
    gy_end();
}
#define PN_STEP(dt, want, wake) do { tick(dt); pn_scene(); \
    if (pn_got != (want) || pn_got2 != pn_got || pn_other != 7.0f || (gy_get_stats().next_wake_ms != 0) != (wake)) { \
        LOG("at +%u ms to %g: %g (twice: %g), want %g; wake %u, want %s; other %g", (unsigned)(dt), pn_target, pn_got, pn_got2, (double)(want), gy_get_stats().next_wake_ms, (wake) ? "one" : "none", pn_other); \
        gy__os = keep; return 0; } } while (0)
static int t_pacing_anim_run(void);
static int t_pacing_anim(void) {               /* 0.10: gy_motion covers gy_anim too, and gytest turns it off */
    int ok;
    gy_motion(GY_MOTION_FULL); ok = t_pacing_anim_run(); gy_motion(GY_MOTION_OFF);
    return ok;
}
static int t_pacing_anim_run(void) {
    gy__os_t keep = gy__os;
    if (!open_at(240, 120)) return 0;
    pn_prev = gy__os.spi; gy__os.spi = pn_spi; pn_on = 1;
    pn_target = 10; pn_ms = 200;
    PN_STEP(0, 10.0f, 0);                      /* the first call: the target, no frame asked */
    PN_STEP(500, 10.0f, 0);
    pn_target = 110;
    PN_STEP(0, 10.0f, 1);                      /* the target moved: from where it is, frames come */
    if (gy_get_stats().next_wake_ms != g_now + 16) { LOG("the next frame is due at %u, want %u; ", gy_get_stats().next_wake_ms, g_now + 16); gy__os = keep; return 0; }
    PN_STEP(100, 97.5f, 1);                    /* half the time: 110 - 100 x 0.5^3 */
    PN_STEP(50, 108.4375f, 1);                 /* three quarters: 110 - 100 x 0.25^3 */
    PN_STEP(50, 110.0f, 0);                    /* there: the target itself, and no more frames */
    PN_STEP(1000, 110.0f, 0);
    pn_target = 10;                            /* turned round half way: it starts from where it is */
    PN_STEP(0, 110.0f, 1);
    PN_STEP(100, 22.5f, 1);                    /* 10 + 100 x 0.125 */
    pn_target = 110;
    PN_STEP(0, 22.5f, 1);
    PN_STEP(100, 99.0625f, 1);                 /* 110 - 87.5 x 0.125 */
    PN_STEP(100, 110.0f, 0);
    pn_on = 0; pn_target = 10;                 /* Windows' animation effects off: it jumps */
    PN_STEP(0, 10.0f, 0);
    PN_STEP(100, 10.0f, 0);
    pn_on = 1; pn_target = 50; pn_ms = 0;      /* no time given: it jumps */
    PN_STEP(0, 50.0f, 0);
    pn_ms = 200; pn_target = 60;
    PN_STEP(0, 50.0f, 1);
    PN_STEP(250, 60.0f, 0);                    /* a late frame: the target, never past it */
    LOG("gy_anim: the first call gives the target; 10 to 110 in 200 ms is 97.5 at 100 and 108.4375 at 150; a turn starts from the value; it jumps with animation effects off; a frame is asked only while it moves; ");
    gy__os = keep;
    return 1;
}
#define PACING_TEST_ROWS \
    { "pacing_timer", t_pacing_timer, 1 }, \
    { "pacing_fallback", t_pacing_fallback, 1 }, \
    { "pacing_idle", t_pacing_idle, 1 }, \
    { "pacing_real", t_pacing_real, 1 }, \
    { "pacing_anim", t_pacing_anim, 1 },
