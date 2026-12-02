/* gytest - GUICy's own test host. Runs hidden: everything is drawn off screen, no window, no focus.

     gytest              run every test; print PASS/FAIL per test; exit code = number of failures
     gytest --update     take the current pictures as the new goldens (only after looking at them)
     gytest --shots      also write every picture to work\out (they are written anyway when a test fails)
     gytest --old-theme  the 11-23 theme against tests\golden\hashes-old-theme.txt
     gytest --speed-off  every test under gy_speed(0) (no input-path shortcuts): the same goldens
     gytest --windowed   the w_* tests, on a desktop of their own
     gytest --no-more    strips as before G2 (no », no tab_menu key, no list), against the same goldens;
                         the g2 tests are left out (g2.md 4.1)
     gytest --trace      l1_fuzz writes work\l1_fuzz_trace.txt (g2.md 4.1)
     gytest NAME...      run only the named tests

   Every test is drawn three times, with the scalar, SSE2 and AVX2 kernels, and the three frames
   must be equal byte for byte. The frame is written to work\out\NAME.bmp, and its hash must match
   the line for NAME in tests\golden\hashes.txt. tools\golden_png.py makes the PNGs beside it for
   people to look at. */
#define GUICY_IMPLEMENTATION
#include "../guicy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

static int g_isa;                              /* the kernels the current run uses */
static int g_trace;                            /* --trace: l1_fuzz writes its trace (g2.md 4.1) */
static void l1_trace(int i, unsigned rng);
static char g_log[16384];                       /* what a test reports (shown with its result) */

static int frame_open(int w, int h) {
    if (!gy_offscreen(w, h)) return 0;
    return gy_isa_set(g_isa) == g_isa;
}

/* --- the widget scene, drawn the same way by every widget test ------------------------------- */
static int s_check_a = 0, s_check_b = 1, s_sel = 1;

static void scene(void) {
    static const float two[2] = { 0.5f, -1 }, three[3] = { 110, 110, -1 };
    gy_begin();
    gy_text("GUICy: widgets, step %d", 2);
    gy_row(3, three);
    if (gy_button("Build")) strcat(g_log, "Build clicked; ");
    gy_button("Stop##1");
    gy_button("Open folder");
    gy_row(2, two);
    if (gy_check("Pixel look", &s_check_a)) { char b[64]; sprintf(b, "check -> %d; ", s_check_a); strcat(g_log, b); }
    gy_check("Textures", &s_check_b);
    gy_row(3, three);
    if (gy_select("Small", s_sel == 0)) s_sel = 0;
    if (gy_select("Medium", s_sel == 1)) s_sel = 1;
    if (gy_select("Large", s_sel == 2)) s_sel = 2;
    gy_row(0, NULL);
    gy_text_col(gy_theme_get()->heading, "Disabled:");
    gy_row(3, three);
    gy_disable_begin();
    gy_button("Stop##2");
    gy_check("Off", &s_check_a);
    gy_select("Chosen", 1);
    gy_disable_end();
    gy_row(0, NULL);
    gy_text_col(gy_theme_get()->text_dim, "Unicode: caf\xc3\xa9, na\xc3\xafve, \xe2\x82\xac 12.50, %.2f", 3.14159);
    gy_end();
}

static int scene_at(int mx, int my, int press) {
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!frame_open(420, 250)) return 0;
    gy_input_mouse(mx, my);
    scene();                                   /* first frame: hover settles */
    if (press) { gy_input_button(0, 1); scene(); }
    scene();
    return 1;
}

static int t_blank(void) { if (!frame_open(256, 160)) return 0; gy_begin(); gy_end(); return 1; }
static int t_widgets(void) { return scene_at(-100, -100, 0); }
static int t_button_hot(void) { return scene_at(60, 56, 0); }
static int t_button_down(void) { return scene_at(60, 56, 1); }
static int t_check_hot(void) { return scene_at(40, 90, 0); }
static int t_select_hot(void) { return scene_at(60, 124, 0); }
static int t_disabled_hot(void) { return scene_at(60, 192, 1); }   /* pressing a disabled button does nothing */

/* a scripted click: move, press, release over the check box; the log must say it turned on */
static int t_click_check(void) {
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!frame_open(420, 250)) return 0;
    gy_input_mouse(40, 90); scene();
    gy_input_button(0, 1); scene();
    gy_input_button(0, 0); scene();
    gy_input_mouse(-100, -100); scene();
    if (s_check_a != 1) { strcat(g_log, "the check did not turn on; "); return 0; }
    gy_input_mouse(60, 124); scene();          /* and a select click moves the choice to Small */
    gy_input_button(0, 1); scene();
    gy_input_button(0, 0); scene();
    if (s_sel != 0) { strcat(g_log, "the select did not move; "); return 0; }
    gy_input_mouse(60, 192); scene();          /* a disabled button ignores the click */
    gy_input_button(0, 1); scene();
    gy_input_button(0, 0); scene();
    gy_input_mouse(-100, -100); scene();
    return 1;
}

/* dirty tiles: the same frames with tiles on and off must be equal at every frame, an unchanged
   frame draws no tile, and a hover over one button draws at most 4 tiles */
static uint64_t frame_hash(void);
static int run_tiles(int on, uint64_t *hs, int *dirty) {
    static const int path[][3] = { { -100, -100, 0 }, { -100, -100, 0 }, { 60, 56, 0 }, { 60, 56, 1 }, { 60, 56, 0 },
                                   { 40, 90, 1 }, { 40, 90, 0 }, { 300, 124, 1 }, { 300, 124, 0 }, { -100, -100, 0 } };
    int i;
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!frame_open(420, 250)) return 0;
    gy_tiles(on);
    for (i = 0; i < 10; i++) {
        gy_input_mouse(path[i][0], path[i][1]);
        gy_input_button(0, path[i][2]);
        scene();
        hs[i] = frame_hash();
        dirty[i] = gy_get_stats().dirty_tiles;
    }
    return 1;
}
static int t_tiles(void) {
    uint64_t on[10], off[10];
    int don[10], doff[10], i;
    char b[160];
    if (!run_tiles(0, off, doff)) return 0;
    gy_shutdown();
    if (!run_tiles(1, on, don)) return 0;
    for (i = 0; i < 10; i++) if (on[i] != off[i]) { sprintf(b, "frame %d differs from a full redraw; ", i); strcat(g_log, b); return 0; }
    sprintf(b, "dirty tiles per frame (of %d): %d %d %d %d %d %d %d %d %d %d; ", gy_get_stats().tiles,
            don[0], don[1], don[2], don[3], don[4], don[5], don[6], don[7], don[8], don[9]);
    strcat(g_log, b);
    if (don[1] != 0) { strcat(g_log, "an unchanged frame drew tiles; "); return 0; }
    if (don[2] > 4) { strcat(g_log, "a hover drew more than 4 tiles; "); return 0; }
    return 1;
}

static HWND g_win_to_destroy;                  /* a test's own app window, closed after gy_shutdown */
#include "v1_tests.inc"
#include "h1_tests.inc"
#include "d1_tests.inc"
#include "x1_tests.inc"
#include "a1_tests.inc"
#include "l1_tests.inc"
#include "g2_tests.inc"
#include "speed_tests.inc"

/* 0.6.1 (r1_text_long from R1, ae85f97): a %s longer than the format buffer: cut, never a hang (GY__PUT evaluated its
   argument only while there was room, so gy_text("%s", s) with 1024+ bytes looped forever) */
static int gy__vfmt_test(char *out, int cap, const char *f, ...) { va_list ap; int n; va_start(ap, f); n = gy__vfmt(out, cap, f, ap); va_end(ap); return n; }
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

/* the default theme before 2026-11-23 (teal), kept only for --old-theme */
static const gy_theme g_old_theme = {
    GY_RGB(30,31,34), GY_RGB(40,41,45), GY_RGB(50,52,57), GY_RGB(64,66,72), GY_RGB(224,226,230), GY_RGB(160,164,172), GY_RGB(100,103,110),
    GY_RGB(230,190,90), GY_RGB(56,58,64), GY_RGB(70,73,80), GY_RGB(44,46,51),
    GY_RGB(0,150,150), GY_RGB(0,175,175), GY_RGB(255,255,255),
    GY_RGB(24,25,28), GY_RGB(32,33,37), GY_RGB(0,95,110), GY_RGB(90,190,110), GY_RGB(230,190,90), GY_RGB(120,120,220),
    GY_RGB(52,54,59), GY_RGB(0,150,150), GY_RGB(58,60,66), 0x66000000u,
    8.0f / 15, 6.0f / 15, 28.0f / 15, 4.0f / 15, 16.0f / 15, 10.0f / 15, 6.0f / 15,
    24.0f / 15, 160.0f / 15, 110.0f / 15, 6.0f / 15, 12.0f / 15, 22.0f / 15, 6.0f / 15,
    15,
};

typedef int (*test_fn)(void);
static const struct { const char *name; test_fn fn; int counts_only; } TESTS[] = {   /* counts_only: no picture golden */
    { "blank", t_blank, 0 },
    { "widgets", t_widgets, 0 },
    { "button_hot", t_button_hot, 0 },
    { "button_down", t_button_down, 0 },
    { "check_hot", t_check_hot, 0 },
    { "select_hot", t_select_hot, 0 },
    { "disabled_hot", t_disabled_hot, 0 },
    { "click_check", t_click_check, 0 },
    { "tiles", t_tiles, 0 },
    { "v1_widgets", t_v1_widgets, 0 },
    { "v1_combo_open", t_v1_combo_open, 0 },
    { "v1_combo_pick", t_v1_combo_pick, 0 },
    { "v1_slider", t_v1_slider, 0 },
    { "v1_edit", t_v1_edit, 0 },
    { "v1_caret", t_v1_caret, 0 },
    { "v1_tip", t_v1_tip, 0 },
    { "v1_scroll", t_v1_scroll, 0 },
    { "v1_split", t_v1_split, 0 },
    { "v1_keys", t_v1_keys, 0 },
    { "v1_popup_trap", t_v1_popup_trap, 0 },
    { "tile_layout", t_tile_layout, 0 },
    { "tile_keys", t_tile_keys, 0 },
    { "tile_zoom", t_tile_zoom, 0 },
    { "tile_stack", t_tile_stack, 0 },
    { "tile_restore", t_tile_restore, 0 },
    { "tile_online", t_tile_online, 0 },
    { "tile_clash", t_tile_clash, 0 },
    { "tile_small", t_tile_small, 0 },
    { "fix_offscreen_leak", t_fix_offscreen_leak, 0 },
    { "fix_tile_many", t_fix_tile_many, 0 },
    { "f1_cull", t_f1_cull, 0 },
    { "f1_corner_cache", t_f1_corner_cache, 0 },
    { "old_layouts", t_old_layouts, 0 },
    { "fix_tile_min", t_fix_tile_min, 0 },
    { "h1_guard", t_h1_guard, 0 },
    { "h1_texts", t_h1_texts, 0 },
    { "h1_test_font", t_h1_test_font, 0 },
    { "d1_resolved", t_d1_resolved, 0 },
    { "d1_exact", t_d1_exact, 0 },
    { "d1_look_125", t_d1_look_125, 0 },
    { "d1_look_150", t_d1_look_150, 0 },
    { "d1_look_200", t_d1_look_200, 0 },
    { "d1_seams", t_d1_seams, 0 },
    { "d1_zoom", t_d1_zoom, 0 },
    { "d1_monitors", t_d1_monitors, 0 },
    { "d1_contrast", t_d1_contrast, 0 },
    { "d1_sheet_100", t_d1_sheet_100, 0 },
    { "d1_sheet_125", t_d1_sheet_125, 0 },
    { "d1_sheet_125_portrait", t_d1_sheet_125_portrait, 0 },
    { "x1_fallback_100", t_x1_fallback_100, 0 },
    { "x1_fallback_125", t_x1_fallback_125, 0 },
    { "x1_focus_walk", t_x1_focus_walk, 0 },
    { "x1_focus_keys", t_x1_focus_keys, 0 },
    { "x1_focus_ring", t_x1_focus_ring, 0 },
    { "a1_shapes_exact", t_a1_shapes_exact, 0 },
    { "a1_shapes", t_a1_shapes, 0 },
    { "a1_shapes_dirty", t_a1_shapes_dirty, 0 },
    { "a1_cut", t_a1_cut, 0 },
    { "a1_scroll_canvas", t_a1_scroll_canvas, 0 },
    { "a1_wheel", t_a1_wheel, 0 },
    { "l1_flags", t_l1_flags, 0 },
    { "l1_size_resize", t_l1_size_resize, 0 },
    { "l1_layout_lock", t_l1_layout_lock, 0 },
    { "l1_hostile_load", t_l1_hostile_load, 0 },
    { "l1_reset", t_l1_reset, 0 },
    { "l1_too_small", t_l1_too_small, 0 },
    { "l1_split_lock", t_l1_split_lock, 0 },
    { "l1_fuzz", t_l1_fuzz, 0 },
    { "g2_old_convert", t_g2_old_convert, 0 },
    { "g2_nary_layout", t_g2_nary_layout, 0 },
    { "g2_nary_locked", t_g2_nary_locked, 0 },
    { "g2_divider_nary", t_g2_divider_nary, 0 },
    { "g2_keys_nary", t_g2_keys_nary, 0 },
    { "g2_norm", t_g2_norm, 0 },
    { "g2_pools", t_g2_pools, 0 },
    { "g2_hostile_load", t_g2_hostile_load, 0 },
    { "g2_version", t_g2_version, 0 },
    { "g2_api", t_g2_api, 0 },
    { "g2_tabbed", t_g2_tabbed, 0 },
    { "g2_tabbed_locks", t_g2_tabbed_locks, 0 },
    { "g2_load_bounds", t_g2_load_bounds, 0 },
    { "g2_load_fuzz", t_g2_load_fuzz, 0 },
    { "g2_lock_fuzz", t_g2_lock_fuzz, 0 },
    { "g2_more_fit", t_g2_more_fit, 0 },
    { "g2_more_stable", t_g2_more_stable, 0 },
    { "g2_more_pick", t_g2_more_pick, 0 },
    { "g2_more_locks", t_g2_more_locks, 0 },
    { "g2_more_dirty", t_g2_more_dirty, 0 },
    { "g2_more_idle", t_g2_more_idle, 0 },
    { "speed_same_list", t_speed_same_list, 0 },
    { "speed_move_filter", t_speed_move_filter, 1 },
    { "speed_move_audit", t_speed_move_audit, 1 },
    { "speed_off_equal", t_speed_off_equal, 1 },
    { "speed_raw_reads", t_speed_raw_reads, 1 },
    { "speed_cursor", t_speed_cursor, 1 },
    { "speed_demo_path", t_speed_demo_path, 1 },
    { "speed_settle_audit", t_speed_settle_audit, 1 },
    { "speed_hover_app", t_speed_hover_app, 1 },
    { "speed_carry_fields", t_speed_carry_fields, 1 },
    { "r1_text_long", t_r1_text_long, 1 },        /* 0.6.1: the gy__vfmt fix */
    { "fmt_args", t_fmt_args, 1 },                /* 0.6.1: gy__vfmt takes every argument */
    { "w_ime", t_w_ime, 0 },
    { "w_app_msgs", t_w_app_msgs, 0 },
    { "x1_no_font", t_x1_no_font, 0 },
    { "w_attach", t_w_attach, 0 },
    { "w_open", t_w_open, 0 },
    { "w_dpi", t_w_dpi, 0 },
    { "w_speed_leaves", t_w_speed_leaves, 1 },
    { "w_speed_open", t_w_speed_open, 1 },
    { "w_speed_attach", t_w_speed_attach, 1 },
    { "w_speed_cursor", t_w_speed_cursor, 1 },
    { "w_speed_idle", t_w_speed_idle, 1 },
    { "w_g2_idle", t_w_g2_idle, 1 },
};
#define NTESTS ((int)(sizeof TESTS / sizeof TESTS[0]))

static char g_root[MAX_PATH];                  /* the repo folder: the parent of the exe's build\ */

static uint64_t fnv64(const uint32_t *px, int n, int w, int h) {
    uint64_t x = 1469598103934665603ull;
    const unsigned char *b = (const unsigned char *)px;
    size_t i, len = (size_t)n * 4;
    x = (x ^ (uint64_t)w) * 1099511628211ull;
    x = (x ^ (uint64_t)h) * 1099511628211ull;
    for (i = 0; i < len; i++) x = (x ^ b[i]) * 1099511628211ull;
    return x;
}

static char g_names[256][32];
static uint64_t g_hash[256];
static int g_nh;

static void load_hashes(const char *path) {
    FILE *f = fopen(path, "r");
    char name[64];
    unsigned long long h;
    if (!f) return;
    while (g_nh < 256 && fscanf(f, "%63s %llx", name, &h) == 2) { strncpy(g_names[g_nh], name, 31); g_hash[g_nh++] = h; }
    fclose(f);
}

static int find_hash(const char *name) { int i; for (i = 0; i < g_nh; i++) if (!strcmp(g_names[i], name)) return i; return -1; }

static void save_hashes(const char *path) {
    FILE *f = fopen(path, "w");
    int i;
    if (!f) { printf("FAIL could not write %s\n", path); return; }
    for (i = 0; i < g_nh; i++) fprintf(f, "%s %016llx\n", g_names[i], (unsigned long long)g_hash[i]);
    fclose(f);
}

static uint64_t frame_hash(void) { return fnv64(gy_pixels(), gy_width() * gy_height(), gy_width(), gy_height()); }

/* gytest --windowed: the w_* tests need real windows, so gytest runs itself again on a desktop of
   its own (never the user's), inherits this console, and returns its exit code */
static int on_default_desktop(void) {
    WCHAR name[64];
    DWORD need = 0;
    name[0] = 0;
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, name, sizeof name, &need);
    return !lstrcmpiW(name, L"Default");
}
static int relaunch_on_test_desktop(void) {
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    HDESK desk = CreateDesktopW(L"gytest_windowed", NULL, NULL, 0, GENERIC_ALL, NULL);
    DWORD code = 99;
    WCHAR *cmd = GetCommandLineW(), desk_name[] = L"gytest_windowed";
    if (!desk) { printf("FAIL --windowed: CreateDesktop failed (%lu)\n", GetLastError()); return 1; }
    memset(&si, 0, sizeof si); si.cb = sizeof si; si.lpDesktop = desk_name;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE); si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    fflush(stdout);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf("FAIL --windowed: CreateProcess failed (%lu)\n", GetLastError()); CloseDesktop(desk); return 1; }
    WaitForSingleObject(pi.hProcess, 300000);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseDesktop(desk);
    return (int)code;
}

int main(int argc, char **argv) {
    char out[MAX_PATH], hashes[MAX_PATH], *s;
    int update = 0, fails = 0, ran = 0, i, a, named = 0, shots = 0, windowed = 0, old_theme = 0, speed_off = 0, no_more = 0;
    FILE *counts;
    GetModuleFileNameA(NULL, g_root, MAX_PATH);
    if ((s = strrchr(g_root, '\\'))) *s = 0;   /* ...\build */
    if ((s = strrchr(g_root, '\\'))) *s = 0;   /* ...\guicy */
    for (a = 1; a < argc; a++) {
        if (!strcmp(argv[a], "--update")) update = 1;
        else if (!strcmp(argv[a], "--shots")) shots = 1;
        else if (!strcmp(argv[a], "--windowed")) windowed = 1;
        else if (!strcmp(argv[a], "--old-theme")) old_theme = 1;
        else if (!strcmp(argv[a], "--speed-off")) speed_off = 1;
        else if (!strcmp(argv[a], "--no-more")) no_more = 1;
        else if (!strcmp(argv[a], "--trace")) g_trace = 1;
        else named = 1;
    }
    if (windowed && on_default_desktop()) return relaunch_on_test_desktop();
    snprintf(out, sizeof out, "%s\\work", g_root); CreateDirectoryA(out, NULL);
    snprintf(out, sizeof out, "%s\\work\\out", g_root); CreateDirectoryA(out, NULL);
    if (!named) {                              /* a full run starts with no old pictures, so none can be taken for new ones */
        WIN32_FIND_DATAA fd;
        HANDLE fh;
        char pat[MAX_PATH], one[MAX_PATH];
        snprintf(pat, sizeof pat, "%s\\work\\out\\%s*.bmp", g_root, windowed ? "w_" : "");
        fh = FindFirstFileA(pat, &fd);
        if (fh != INVALID_HANDLE_VALUE) {
            do { snprintf(one, sizeof one, "%s\\work\\out\\%s", g_root, fd.cFileName); if (windowed || strncmp(fd.cFileName, "w_", 2)) DeleteFileA(one); } while (FindNextFileA(fh, &fd));
            FindClose(fh);
        }
    }
    if (old_theme) {                           /* the proof that the 11-23 theme moved only colours and the choices' look:
                                                  the old theme and flat choices against the old goldens, byte for byte */
        gy__test_theme = &g_old_theme; gy__test_flat_select = 1; update = update && named;   /* only a named new test gets a line */
        snprintf(hashes, sizeof hashes, "%s\\tests\\golden\\hashes-old-theme.txt", g_root);
    } else
    snprintf(hashes, sizeof hashes, "%s\\tests\\golden\\hashes.txt", g_root);
    load_hashes(hashes);
    if (speed_off) { gy__test_speed_off = 1; update = 0; }   /* every test under gy_speed(0): the same goldens */
    if (no_more) { gy__test_no_more = 1; update = 0; }   /* strips as before G2: the same goldens (g2.md 4.1) */
    snprintf(out, sizeof out, "%s\\work\\more_counts%s.txt", g_root, windowed ? "_w" : "");
    counts = fopen(out, "w");                  /* per test: strips that drew a » plus list openings (tools/g2_golden_rule.py) */

    for (i = 0; i < NTESTS; i++) {
        uint64_t h[3] = { 0, 0, 0 };
        int want = !named, isa, ok = 1, k;
        for (a = 1; a < argc && !want; a++) if (!strcmp(argv[a], TESTS[i].name)) want = 1;
        if (!want) continue;
        if ((TESTS[i].name[0] == 'w' && TESTS[i].name[1] == '_') != windowed) continue;   /* w_* only under --windowed */
        if (no_more && strstr(TESTS[i].name, "g2_")) continue;   /* the g2 tests need the » */
        ran++;
        g_log[0] = 0;
        gy__test_more_count = 0;
        for (isa = GY_ISA_AVX2; isa >= GY_ISA_SCALAR; isa--) {
            g_isa = isa;
            if (!TESTS[i].fn()) { ok = 0; break; }
            h[isa] = gy_pixels() ? fnv64(gy_pixels(), gy_width() * gy_height(), gy_width(), gy_height()) : 0;
            if (isa == GY_ISA_AVX2 && !TESTS[i].counts_only) {   /* the picture: kept when asked, or when something is wrong */
                int k2 = find_hash(TESTS[i].name);
                snprintf(out, sizeof out, "%s\\work\\out\\%s.bmp", g_root, TESTS[i].name);
                if ((update || shots || k2 < 0 || g_hash[k2] != fnv64(gy_pixels(), gy_width() * gy_height(), gy_width(), gy_height()))
                    && !gy_shot(out)) { ok = 0; break; }
            }
            gy_shutdown();
            if (g_win_to_destroy) { DestroyWindow(g_win_to_destroy); g_win_to_destroy = NULL; }
        }
        if (counts) { fprintf(counts, "%s %d\n", TESTS[i].name, gy__test_more_count); fflush(counts); }
        if (!ok) { printf("FAIL %s: %s%s\n", TESTS[i].name, g_log, gy_last_error()); fails++; gy_shutdown(); continue; }
        if (h[0] != h[1] || h[1] != h[2]) {
            printf("FAIL %s: the kernels disagree: scalar %016llx sse2 %016llx avx2 %016llx\n", TESTS[i].name,
                   (unsigned long long)h[0], (unsigned long long)h[1], (unsigned long long)h[2]);
            fails++; continue;
        }
        k = find_hash(TESTS[i].name);
        if (TESTS[i].counts_only) {
            printf("PASS %s (3 kernels equal; counts, no picture golden) %s\n", TESTS[i].name, g_log);
        } else if (update) {
            if (k < 0) { k = g_nh++; strncpy(g_names[k], TESTS[i].name, 31); }
            g_hash[k] = h[2];
            printf("UPDATED %s %016llx %s\n", TESTS[i].name, (unsigned long long)h[2], g_log);
        } else if (k < 0) {
            printf("FAIL %s: no golden (look at work\\out\\%s.bmp, then run --update)\n", TESTS[i].name, TESTS[i].name); fails++;
        } else if (g_hash[k] != h[2]) {
            printf("FAIL %s: differs from the golden (%016llx, golden %016llx)\n", TESTS[i].name, (unsigned long long)h[2], (unsigned long long)g_hash[k]); fails++;
        } else printf("PASS %s (3 kernels equal) %s\n", TESTS[i].name, g_log);
    }
    if (counts) fclose(counts);
    if (update) save_hashes(hashes);
    printf("%d test(s), %d failed\n", ran, fails);
    return fails;
}
