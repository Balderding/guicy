/* r1_tests.inc - R1.0's C additions (plans/r1.md 8): gy_key_down, gy_drag_area, gy_wake's atomic window.
   Included into gytest.c after speed_tests.inc's helpers (v1_tests.inc's open_at, frames, LOG, CHECK). */

/* --- the scene: a drag area inside a scroll region, a button beside, the deltas summed by the app ------ */
static struct { float dx[3], dy[3], wheel; int presses, releases, rets, hover_frames; char buf[32]; } R1;
static int r1_area_on = 1;                     /* 0: the area is not drawn (the region scrolls freely) */
static int r1_kq, r1_kp, r1_kdn;               /* r1_key_down: the key asked about inside the frame, the answers */
static gy_rect r1_area;
static void r1_scene(void) {
    static const float two[2] = { 0.5f, -1 };
    gy_drag d;
    int b, i;
    gy_begin();
    if (r1_kq) { r1_kp = gy_key_pressed(r1_kq); r1_kdn = gy_key_down(r1_kq); }   /* the frame's key events live until gy_end */
    gy_text("L %.1f %.1f  R %.1f %.1f  M %.1f %.1f  wheel %.1f", (double)R1.dx[0], (double)R1.dy[0], (double)R1.dx[1], (double)R1.dy[1],
            (double)R1.dx[2], (double)R1.dy[2], (double)R1.wheel);
    gy_row(2, two);
    if (gy_button("Reset")) { memset(R1.dx, 0, sizeof R1.dx); memset(R1.dy, 0, sizeof R1.dy); R1.wheel = 0; }
    gy_edit("Name", R1.buf, sizeof R1.buf);
    gy_row(0, NULL);
    gy_scroll_begin("r1_scroll", 150);
    gy_text("presses %d, releases %d", R1.presses, R1.releases);
    if (r1_area_on) {
        memset(&d, 0x5A, sizeof d);            /* every field written by the call */
        if (gy_drag_area("view", 0, 90, &d)) R1.rets++;
        r1_area = gy_last_rect();
        gy_canvas_box(r1_area, d.held ? gy_theme_get()->button_down : gy_theme_get()->field, gy_theme_get()->border, 4, 1);
        if (d.hover || d.held) {               /* a cross where the mouse is: the picture follows every move over it */
            gy_canvas_line(r1_area.x + d.x - 6, r1_area.y + d.y, r1_area.x + d.x + 6, r1_area.y + d.y, 1, gy_theme_get()->accent);
            gy_canvas_line(r1_area.x + d.x, r1_area.y + d.y - 6, r1_area.x + d.x, r1_area.y + d.y + 6, 1, gy_theme_get()->accent);
            R1.hover_frames += d.hover;
        }
        for (b = 0; b < 3; b++) { R1.dx[b] += d.dx[b]; R1.dy[b] += d.dy[b]; if (d.pressed & (1 << b)) R1.presses++; if (d.released & (1 << b)) R1.releases++; }
        R1.wheel += d.wheel;
    }
    for (i = 0; i < 12; i++) gy_text("Row %d below the area", i + 1);
    gy_scroll_end();
    gy_end();
}
static int r1_open(void) {
    memset(&R1, 0, sizeof R1); r1_area_on = 1;
    if (!open_at(420, 250)) return 0;
    gy_input_mouse(-100, -100); frames(r1_scene, 2);
    return 1;
}
static float r1_scroll_y(void) { gy__st *s = gy__state(gy__hash("r1_scroll", 0)); return s->f0; }
#define R1_CX ((int)((r1_area.x + r1_area.w / 2) * gy__c.scale))   /* the area's middle, device px */
#define R1_CY ((int)((r1_area.y + r1_area.h / 2) * gy__c.scale))

/* gy_key_down: down, held across frames (an edit box with the keys too), up, a focus loss clears it */
static int t_r1_key_down(void) {
    LRESULT res;
    if (!r1_open()) return 0;
    CHECK(!gy_key_down('W') && !gy_key_down(-1) && !gy_key_down(256) && !gy_key_down(0x10057), "a key reads as held before any input");
    r1_kq = 'W';
    gy_input_key('W', 1); r1_scene();
    CHECK(r1_kdn == 1 && r1_kp, "W down: gy_key_down %d, gy_key_pressed %d (want 1, 1)", r1_kdn, r1_kp);
    r1_scene(); r1_scene();
    CHECK(r1_kdn == 1 && !r1_kp && gy_key_down('W'), "W held two frames later: gy_key_down %d (want 1), gy_key_pressed %d (want 0)", r1_kdn, r1_kp);
    gy_input_key('W', 0); r1_scene();
    CHECK(!gy_key_down('W'), "W up still reads as held");
    {   gy__ir er = { 0, 0, 0, 0 };
        int i;
        for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].x0 > 200 && gy__c.inst[i].y0 > 20 && gy__c.inst[i].y0 < 80) { er.x = gy__c.inst[i].x0; er.y = gy__c.inst[i].y0; er.w = gy__c.inst[i].x1 - er.x; er.h = gy__c.inst[i].y1 - er.y; break; }
        CHECK(er.w > 0, "the edit box was not found in the draw list");
        click_at(r1_scene, er.x + er.w / 2, er.y + er.h / 2);
        CHECK(gy__c.focus != 0, "a click on the edit box gave it no focus");
        r1_kq = GY_KEY_LEFT;
        gy_input_key(GY_KEY_LEFT, 1); r1_scene();
        CHECK(r1_kdn == 1 && !r1_kp, "Left in the edit box: gy_key_down %d (want 1), gy_key_pressed %d (want 0)", r1_kdn, r1_kp);
        gy_input_key(GY_KEY_LEFT, 0); r1_scene();
        click_at(r1_scene, 5, 240);            /* the focus out again */
    }
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key('A', 1); r1_scene();
    CHECK(gy_key_down(GY_KEY_SHIFT) && gy_key_down('A') && gy_mods() == GY_MOD_SHIFT, "Shift+A: down %d %d, mods %d", gy_key_down(GY_KEY_SHIFT), gy_key_down('A'), gy_mods());
    gy__handle(NULL, WM_KILLFOCUS, 0, 0, &res); r1_scene();
    CHECK(!gy_key_down(GY_KEY_SHIFT) && !gy_key_down('A') && !gy_mods(), "a focus loss left a key held");
    gy_input_key('A', 0); gy_input_key(GY_KEY_SHIFT, 0); r1_scene();
    r1_kq = 0;
    LOG("W down, held 3 frames, up; Left held in a focused edit box (gy_key_pressed 0); Shift+A cleared by WM_KILLFOCUS; ");
    return 1;
}

/* one drag with button b: press at (x0, y0), moves, the release at the last place (outside the area too) */
static void r1_drag(int b, int x0, int y0, const int *xy, int n) {
    int i;
    gy_input_mouse(x0, y0); r1_scene();
    gy_input_button(b, 1); r1_scene(); r1_scene();
    for (i = 0; i < n; i++) { gy_input_mouse(xy[2 * i], xy[2 * i + 1]); r1_scene(); r1_scene(); }   /* two passes per input, as gy_frame */
    gy_input_button(b, 0); r1_scene(); r1_scene();
}
static int r1_drag_check(int b) {
    int xy[6], ok = 1, o;
    float sx, sy, k;
    if (!r1_open()) return 0;
    for (o = 0; o < 2; o++) {
        float s = o ? 1.5f : 1.0f;
        if (o) { gy_scale_set(s); frames(r1_scene, 2); }
        memset(&R1, 0, sizeof R1);
        k = gy__c.scale;
        xy[0] = R1_CX + 10; xy[1] = R1_CY + 4;   /* inside */
        xy[2] = R1_CX + 30; xy[3] = R1_CY - 6;
        xy[4] = 418; xy[5] = 248;                /* outside the area, still counting; released there */
        r1_drag(b, R1_CX, R1_CY, xy, 3);
        sx = (float)(418 - R1_CX) / k; sy = (float)(248 - R1_CY) / k;
        CHECK(R1.dx[b] > sx - 0.01f && R1.dx[b] < sx + 0.01f && R1.dy[b] > sy - 0.01f && R1.dy[b] < sy + 0.01f,
              "button %d at %.2f: the deltas sum to %.2f, %.2f (want %.2f, %.2f)", b, (double)s, (double)R1.dx[b], (double)R1.dy[b], (double)sx, (double)sy);
        CHECK(R1.dx[!b] == 0 && R1.dy[!b] == 0 && R1.dx[2] == 0 && R1.dy[2] == 0, "button %d: another button's deltas moved", b);
        CHECK(R1.presses == 1 && R1.releases == 1, "button %d: %d presses, %d releases (want 1, 1)", b, R1.presses, R1.releases);
        CHECK(gy__c.active == 0, "button %d: the area still holds the mouse after the release", b);
        /* a press outside the area that moves over it: nothing */
        memset(&R1, 0, sizeof R1);
        xy[0] = R1_CX; xy[1] = R1_CY; xy[2] = R1_CX + 20; xy[3] = R1_CY;
        r1_drag(b, 410, 10, xy, 2);
        CHECK(R1.dx[b] == 0 && R1.presses == 0 && R1.releases == 0, "button %d: a press outside counted (dx %.1f, presses %d)", b, (double)R1.dx[b], R1.presses);
        LOG("button %d at %.2f: dx %.2f dy %.2f over 3 moves, released outside; a press outside ignored; ", b, (double)s, (double)sx, (double)sy);
    }
    /* while held the area keeps the hold over another widget (gy__c.active: Reset does not turn hot), then lets go */
    gy_scale_set(1.0f); frames(r1_scene, 2);
    gy_input_mouse(R1_CX, R1_CY); r1_scene(); gy_input_button(b, 1); r1_scene(); r1_scene();
    {   uint32_t a = gy__c.active;
        CHECK(a != 0, "button %d held: the area took no hold", b);
        gy_input_mouse(30, 40); r1_scene(); r1_scene();   /* over Reset */
        CHECK(gy__c.active == a, "button %d held over Reset: the hold moved", b);
    }
    gy_input_button(b, 0); r1_scene(); r1_scene();
    CHECK(gy__c.active == 0 && R1.dx[b] != 0, "button %d released over Reset: active %u, dx %.1f", b, gy__c.active, (double)R1.dx[b]);
    return ok;
}
static int t_r1_drag_left(void) { return r1_drag_check(0); }
static int t_r1_drag_right(void) { return r1_drag_check(1); }

/* the wheel over the area is the area's (the region around doesn't scroll); elsewhere in the region it scrolls */
static int t_r1_drag_wheel(void) {
    float y0, y1;
    if (!r1_open()) return 0;
    gy_input_mouse(R1_CX, R1_CY); frames(r1_scene, 2);
    y0 = r1_scroll_y();
    gy_input_wheel(-2); r1_scene(); r1_scene();
    CHECK(R1.wheel == -2.0f && r1_scroll_y() == y0, "over the area: wheel %.1f (want -2), the region scrolled %.1f -> %.1f", (double)R1.wheel, (double)y0, (double)r1_scroll_y());
    gy_input_key(GY_KEY_CTRL, 1); gy_input_wheel(1); r1_scene(); r1_scene(); gy_input_key(GY_KEY_CTRL, 0); r1_scene();
    CHECK(R1.wheel == -2.0f, "Ctrl+wheel reached the area (%.1f)", (double)R1.wheel);
    gy_zoom_set(1.0f); r1_scene(); r1_scene();
    gy_input_mouse(R1_CX, (int)(r1_area.y + r1_area.h + 12)); frames(r1_scene, 2);   /* a text row below it, in the region */
    gy_input_wheel(-2); r1_scene(); r1_scene();
    y1 = r1_scroll_y();
    CHECK(y1 > y0 && R1.wheel == -2.0f, "below the area: the region did not scroll (%.1f -> %.1f) or the area took it (%.1f)", (double)y0, (double)y1, (double)R1.wheel);
    r1_area_on = 0;                            /* the same wheel with no area: the region takes it */
    gy_input_mouse(210, 160); frames(r1_scene, 2);
    y0 = r1_scroll_y(); gy_input_wheel(1); r1_scene(); r1_scene();
    CHECK(r1_scroll_y() < y0, "with no area the region did not scroll back");
    LOG("over the area: wheel -2 taken, region still; Ctrl+wheel left to the zoom; below it the region scrolled to %.0f px; ", (double)y1);
    return 1;
}

/* a hover move over the area is never skipped (it reads the mouse as numbers); moves elsewhere still are */
static int t_r1_drag_moves(void) {
    int i, s0, s1, h0;
    if (!r1_open()) return 0;
    gy_speed(GY_SPEED_ALL);
    gy_input_mouse(R1_CX, R1_CY); frames(r1_scene, 2);
    s0 = gy__c.moves_skipped; h0 = R1.hover_frames;
    for (i = 0; i < 20; i++) { gy__input_move(R1_CX + (i % 5), R1_CY + (i % 3)); while (gy__c.passes) { gy__c.passes--; r1_scene(); } }
    s1 = gy__c.moves_skipped;
    CHECK(s1 == s0 && R1.hover_frames > h0, "over the area: %d of 20 moves skipped (want 0), %d hover frames", s1 - s0, R1.hover_frames - h0);
    gy__input_move(410, 245); while (gy__c.passes) { gy__c.passes--; r1_scene(); }   /* out to the corner: empty space */
    gy__input_move(411, 245); while (gy__c.passes) { gy__c.passes--; r1_scene(); }
    s0 = gy__c.moves_skipped;
    for (i = 0; i < 10; i++) { gy__input_move(405 + (i % 4), 244 - (i % 3)); while (gy__c.passes) { gy__c.passes--; r1_scene(); } }
    CHECK(gy__c.moves_skipped > s0, "in empty space no move was skipped");
    LOG("20 moves over the area: 0 skipped; 10 in empty space: %d skipped; ", gy__c.moves_skipped - s0);
    return 1;
}

/* gy_wake: no window -> nothing (the atomic window is NULL); shutdown clears it */
static int t_r1_wake(void) {
    if (!r1_open()) return 0;
    CHECK(__atomic_load_n(&gy__wake_hwnd, __ATOMIC_ACQUIRE) == NULL, "off screen the wake window is set");
    gy_wake(); gy_wake();                      /* posts nothing, never crashes */
    gy_shutdown();
    CHECK(__atomic_load_n(&gy__wake_hwnd, __ATOMIC_ACQUIRE) == NULL, "after shutdown the wake window is set");
    gy_wake();
    CHECK(gy__wake_msg() != 0 && gy__wake_msg() == gy__wake_msg(), "the wake message id");
    if (!r1_open()) return 0;
    LOG("no window: gy_wake posts nothing; the id cached; ");
    return 1;
}

static int gy__vfmt_test(char *out, int cap, const char *f, ...) { va_list ap; int n; va_start(ap, f); n = gy__vfmt(out, cap, f, ap); va_end(ap); return n; }

/* the audits' scene: speed's walk over the area, with left and right drags on it */
static int sr1_set(void) { return r1_open(); }

/* a %s longer than the format buffer: cut, never a hang (GY__PUT evaluated its argument only while there was
   room, so gy_text("%s", s) with 1024+ bytes looped forever; found by the Rust crate's 4 KB label test) */
static int t_r1_text_long(void) {
    static char s[4100];
    char b[16];
    int i, n;
    for (i = 0; i < 4096; i++) s[i] = "0123456789abcdef"[i % 16];
    s[4096] = 0;
    n = gy__vfmt_test(b, sizeof b, "%s|%c%d", s, 'x', 42);
    CHECK(n == 4096 + 4 && !strcmp(b, "0123456789abcde"), "a 4096-byte %%s into 16 bytes: n %d, \"%s\"", n, b);
    n = gy__vfmt_test(b, sizeof b, "%s%s", "0123456789abcdefgh", "ij");
    CHECK(n == 20 && !strcmp(b, "0123456789abcde"), "two %%s past the end: n %d, \"%s\"", n, b);
    if (!open_at(320, 80)) return 0;
    gy_begin(); gy_text("%s", s); gy_text_col(gy_theme_get()->accent, "%s", s); gy_end();
    CHECK(gy_get_stats().instances > 0, "no frame");
    LOG("a 4096-byte %%s: cut at the buffer, the frame drawn; ");
    return 1;
}

/* 0.6.1 (fmt_args): gy__vfmt reads flags, width, precision and length, and every conversion takes its own argument,
   so a later %s never reads the wrong one. 0.6.0 sent "%5d", "%lld", "%X", "%zu" and "%p" to its default case,
   which took no argument, so the next %s read the number as a pointer (a crash). The desync cases put a pointer to
   "BUG" where the number goes, so a desync prints BUG instead of crashing. The rest is checked against the C
   library's snprintf, plus INT_MIN, inf, nan and a value beyond 2^64 (undefined behaviour in 0.6.0's code) */
static int t_fmt_args(void) {
    static const char bug[] = "BUG";
    const intptr_t p = (intptr_t)bug;
    char b[512], e[512];
    int bad = 0, n;
    volatile double big = 1e300, zero = 0;
    double f_inf = big * big, f_nan = zero / zero;
#define FMT_IS(want, ...) do { gy__vfmt_test(b, sizeof b, __VA_ARGS__); \
        if (strcmp(b, (want))) { if (bad < 8) LOG("\"%s\" gave \"%s\", not \"%s\"; ", #__VA_ARGS__, b, (want)); bad++; } } while (0)
#define FMT_CRT(...) do { snprintf(e, sizeof e, __VA_ARGS__); FMT_IS(e, __VA_ARGS__); } while (0)
    /* the desync cases: the number's slot holds a pointer to "BUG" */
    snprintf(e, sizeof e, "%5d OK", (int)p);                  FMT_IS(e, "%5d %s", (long long)p, "OK");
    snprintf(e, sizeof e, "%-6d| OK", (int)p);                FMT_IS(e, "%-6d| %s", (long long)p, "OK");
    snprintf(e, sizeof e, "%lld OK", (long long)p);           FMT_IS(e, "%lld %s", (long long)p, "OK");
    snprintf(e, sizeof e, "%X OK", (unsigned)p);              FMT_IS(e, "%X %s", (long long)p, "OK");
    snprintf(e, sizeof e, "%zu OK", (size_t)p);               FMT_IS(e, "%zu %s", (size_t)p, "OK");
    snprintf(e, sizeof e, "0x%llx OK", (unsigned long long)p); FMT_IS(e, "%p %s", (const void *)bug, "OK");
    /* INT_MIN, inf, nan, beyond 2^64 */
    snprintf(e, sizeof e, "%d", INT_MIN);                     FMT_IS(e, "%d", INT_MIN);
    snprintf(e, sizeof e, "%lld", LLONG_MIN);                 FMT_IS(e, "%lld", LLONG_MIN);
    FMT_IS("inf", "%f", f_inf); FMT_IS("-inf", "%.2f", -f_inf); FMT_IS("nan", "%f", f_nan); FMT_IS("  inf|", "%5.1f|", f_inf);
    snprintf(e, sizeof e, "%.1f", 1e20);                      FMT_IS(e, "%.1f", 1e20);
    n = gy__vfmt_test(b, sizeof b, "%.0f", 1e300);
    if (n != 301 || b[0] < '1' || b[0] > '9') { LOG("%%.0f of 1e300: %d bytes, \"%.12s...\"; ", n, b); bad++; }
    /* flags, width, precision and length, beside the C library */
    FMT_CRT("%d|%i|%u", INT_MAX, -7, 4000000000u); FMT_CRT("%x|%X|%#x|%#X|%o", 0xBEEFu, 0xBEEFu, 255u, 255u, 8u);
    FMT_CRT("%5d|%-5d|%05d|%+d|% d|%+d", 42, 42, -42, 5, 5, -5); FMT_CRT("%.3d|%.0d|%5.3d|%-8.4x|", 7, 0, -7, 0xabu);
    FMT_CRT("%*d|%-*d|%*d|%.*d", 6, 42, 6, 42, -6, 42, 4, 3);
    FMT_CRT("%llu|%llx|%lld", ULLONG_MAX, 0x123456789abcull, -1234567890123ll);
    FMT_CRT("%hd|%hhd|%hhu|%hu", (short)-12345, (signed char)-44, (unsigned char)200, (unsigned short)65000);
    FMT_CRT("%zu|%jd|%td|%ld|%lu", (size_t)123456789, (intmax_t)-5, (ptrdiff_t)-9, -123L, 4000000000ul);
    FMT_CRT("%5s|%-5s|%.2s|%.*s|%s", "ab", "ab", "abcdef", 3, "abcdef", "");
    FMT_CRT("%c|%3c|%-3c|", 'x', 'y', 'z');
    FMT_CRT("%f|%.2f|%8.3f|%-8.1f|%08.2f|%+.1f|%.0f|%f", 3.14159, 1.25, 3.14159, -2.5, -1.5, 1.0, 3.0, 0.0);
    FMT_CRT("%s=%d;%.2f|%x %u%%", "k", 5, 1.5, 255u, 7u);  /* the formats GUICy itself uses */
    FMT_IS("%q|OK", "%q|%s", "OK");                           /* not a C conversion: written out, takes no argument */
    FMT_IS("abc", "abc%");
    if (bad) { LOG("%d case(s) wrong", bad); return 0; }
    /* C conversions GUICy does not format: written out, and their argument is taken, so the %s after them is right */
    FMT_IS("%e|%g|%a|OK", "%e|%g|%a|%s", 1.5, 2.5, 3.5, "OK");
    FMT_IS("%Le|OK", "%Le|%s", (long double)1.5, "OK");
    if (bad) { LOG("%d case(s) wrong", bad); return 0; }
#undef FMT_CRT
#undef FMT_IS
    LOG("every conversion took its own argument; flags, width, precision and length as the C library; INT_MIN, inf, nan and 1e300 printed; ");
    return 1;
}
