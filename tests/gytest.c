/* gytest - GUICy's own test host. Runs hidden: everything is drawn off screen, no window, no focus.

     gytest              run every test; print PASS/FAIL per test; exit code = number of failures
     gytest --update     take the current pictures as the new goldens (only after looking at them)
     gytest --shots      also write every picture to work\out (they are written anyway when a test fails)
     gytest --old-theme  the 11-23 theme against tests\golden\hashes-old-theme.txt
     gytest --speed-off  every test under gy_speed(0) (no input-path shortcuts): the same goldens
     gytest --windowed   the w_* tests, on a desktop of their own, in two relaunched halves (each 300 s at most; 600 s in gytest_gpu)
     gytest --no-more    strips as before G2 (no », no tab_menu key, no list), against the same goldens;
                         the g2 tests are left out (g2.md 4.1), and fix_tile_many is a SKIP (its golden is its » picture)
     gytest --no-strip   T5's neutrality proof: every context starts without the closed strip (gy__test_no_strip),
                         against the same goldens; the t5 rows set their options themselves
     gytest --trace      l1_fuzz writes work\l1_fuzz_trace.txt (g2.md 4.1); its events are the --long count
     gytest --long       the slow rows (the fuzzes, the speed audits) with their whole event counts; without it
                         they run a tenth of them, same seeds ("quick"). Each line says which mode ran and its time.
                         Every tile fuzzer checks save, load, save after each step with --long, after every 10th quick
     gytest --seed N     every fuzzer starts from seed N (decimal or 0x hex); a fuzz FAIL line names the fuzzer, its
                         seed and its step, and the exact command that replays it
     gytest NAME...      run only the named tests
     gytest_gpu (built with GUICY_GPU): every existing test runs on the CPU renderer (GY_RENDER_CPU) against
                         the same goldens, plus the g1_* rows; and
     gytest_gpu --gpu    every off-screen test again on the GPU, its last frame against the CPU's by the
                         pixel rule (plans/g1.md 4: g1_goldens_gpu); --warp the same on WARP (g1_goldens_warp)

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
static int g_long;                             /* --long: the slow rows' whole event counts */
#define QN(n) (g_long || g_trace ? (n) : (n) / 10)   /* a slow row's event count: a tenth unless --long */
static void l1_trace(int i, unsigned rng);
static char g_log[16384];                       /* what a test reports (shown with its result) */
static char g_root[MAX_PATH];                  /* the repo folder: the parent of the exe's build\ */

/* --- the tile fuzzers (Master Control, 2026-12-01): --seed N starts every fuzzer from N (a fuzzer with several
   runs from N, N + 1, ...); each fuzzer checks that save, load, save is byte-equal after every step under --long
   and after every FZ_EVERY_QUICK-th step in the quick run; a failure names the fuzzer, its seed and its step, so
   "gytest_full --long --seed N NAME" replays it. The check runs on a copy: the context is put back afterwards,
   so the walk itself goes on exactly as without it (a drag held, the undo ring, the zoom, the panels' state).
   What it checks: the line A saved now loads, and the line B saved after that load loads again to B (a loaded
   line is a fixed point). And A == B itself unless a tile holds a code lock that re-places it (MOVE, SIZE,
   TABS, SPLIT) or a template region: the loader never takes such a tile's place from a line (g2.md 2.5, its
   lock rule), so its place and its container's share are made again by its rule on the first load */
#define FZ_EVERY_QUICK 10
static int g_seed_on;                          /* --seed N given */
static unsigned g_seed;
static const char *g_fz_name;                  /* the fuzzer running (NULL: none) and where it is, for its FAIL line */
static unsigned g_fz_seed;
static int g_fz_step, g_fz_checks;
static unsigned fz_begin(const char *name, unsigned def) {   /* the seed to start from: --seed N, else the fuzzer's own */
    g_fz_name = name; g_fz_seed = g_seed_on ? g_seed : def; g_fz_step = -1; g_fz_checks = 0;
    return g_fz_seed;
}
static char fz_a[GY__LINE_MAX + 2], fz_b[GY__LINE_MAX + 2], fz_c[GY__LINE_MAX + 2];
static unsigned char fz_ctx[sizeof gy__c];
static int fz_replaced(void) {                 /* a tile the loader places again by its rule (its code lock or region) */
    int t;
    for (t = 0; t < gy__c.ntl; t++)
        if (gy__tile_leaf(t) >= 0 && ((gy__c.tl[t].lock & (GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_TABS | GY_LOCK_SPLIT)) || gy__t_reg(t))) return 1;
    return 0;
}
static void fz_diff(char *why, int cap, const char *what, const char *a, const char *b) {
    int k = 0;
    while (a[k] && a[k] == b[k]) k++;
    snprintf(why, (size_t)cap, "%s differ at byte %d of %d: ...%.60s... then ...%.60s...", what, k, (int)strlen(a), a + (k > 20 ? k - 20 : 0), b + (k > 20 ? k - 20 : 0));
}
/* the state before step `step` (that is, after step - 1): save, load, save byte-equal; 0 with the log when not */
static int fz_at(int step) {
    int ok = 1, re;
    char why[300];
    g_fz_step = step;
    if (step <= 0 || (!g_long && step % FZ_EVERY_QUICK)) return 1;
    g_fz_checks++;
    if (!gy__c.ready) return 1;
    if (!gy_tiles_save(fz_a, (int)sizeof fz_a)) { snprintf(why, sizeof why, "the save failed: %s", gy_last_error()); ok = 0; }
    if (ok && !fz_a[0]) return 1;              /* no layout */
    re = fz_replaced();
    memcpy(fz_ctx, &gy__c, sizeof gy__c);
    if (ok && !gy_tiles_load(fz_a)) { snprintf(why, sizeof why, "its own saved line was refused: %s", gy_last_error()); ok = 0; }
    if (ok && !gy_tiles_save(fz_b, (int)sizeof fz_b)) { snprintf(why, sizeof why, "the save after the load failed: %s", gy_last_error()); ok = 0; }
    if (ok && !gy_tiles_load(fz_b)) { snprintf(why, sizeof why, "the line saved after a load was refused: %s", gy_last_error()); ok = 0; }
    if (ok && !gy_tiles_save(fz_c, (int)sizeof fz_c)) { snprintf(why, sizeof why, "the second save after a load failed: %s", gy_last_error()); ok = 0; }
    memcpy(&gy__c, fz_ctx, sizeof gy__c);
    if (ok && !re && strcmp(fz_a, fz_b)) { fz_diff(why, (int)sizeof why, "save, load, save", fz_a, fz_b); ok = 0; }
    else if (ok && strcmp(fz_b, fz_c)) { fz_diff(why, (int)sizeof why, "a loaded line is not a fixed point: load, save, load, save", fz_b, fz_c); ok = 0; }
    return ok;
}
#define FZ_AT(i) do { if (!fz_at(i)) return 0; } while (0)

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
#include "t1_tests.inc"
#include "m1_tests.inc"
#include "t2_tests.inc"
#ifdef GUICY_TILING_FULL
#include "full_tests.inc"
#endif
#include "p1_tests.inc"
#include "w3_tests.inc"
#include "w1_tests.inc"
#include "images_tests.inc"
#include "w5_tests.inc"
#include "w4_tests.inc"
#include "t4_tests.inc"
#include "r1_tests.inc"
#include "t5_tests.inc"
#include "s0_tests.inc"
#include "t3_tests.inc"
#include "w2_tests.inc"
#include "speed_tests.inc"
#include "s1_tests.inc"
#include "s1b_tests.inc"
#include "s1c_tests.inc"
#include "light_tests.inc"
#include "a5_tests.inc"
#include "files_tests.inc"
#include "q1_tests.inc"
#include "pacing_tests.inc"
#include "anim_tests.inc"                      /* 0.10: the motion core */
#include "p3_tests.inc"                        /* 0.10 P3: scrolling and lists in motion */
#include "p4_tests.inc"                        /* 0.10 P4: focus, tabs and shared moves */
#include "anp1_tests.inc"                      /* 0.10 P1: controls feedback */
#include "p2_tests.inc"                        /* 0.10 P2: popups and overlays in motion */
#include "p5_tests.inc"                        /* 1.0 p5: charts (GUICY_PLOT builds only) */
#include "l2_tests.inc"                        /* 1.0 L2: the log view and the debug inspector */
#include "t7_tests.inc"                        /* 1.0 T7: tree view, drag and drop, property grid */
#include "c1_tests.inc"                        /* 1.0 C1: commands, the palette, info bars */
#include "a11y_tests.inc"
#include "sizes_tests.inc"
#include "rel_tests.inc"                       /* 1.0: the version, old names, formats and the state text */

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
typedef struct { const char *name; test_fn fn; int counts_only; } gy_test_row;
#ifdef GUICY_GPU
#include "g1_tests.inc"
#endif
static const gy_test_row TESTS[] = {   /* counts_only: no picture golden */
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
    { "w2_ctx_rest", t_w2_ctx_rest, 0 },        /* W2.0 (w2.md 2.7): today's right-click menu, pinned before W2a */
    { "w2_ctx_hot", t_w2_ctx_hot, 0 },
    { "w2_ctx_held", t_w2_ctx_held, 0 },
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
    { "d1_hc_text", t_d1_hc_text, 1 },
    { "w3_slider_grid", t_w3_slider_grid, 1 },
    { "d1_settingchange", t_d1_settingchange, 1 },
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
    { "l1_zoom_settles", t_l1_zoom_settles, 1 },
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
    { "p1_units", t_p1_units, 0 },
    { "p1_minmax_align", t_p1_minmax_align, 0 },
    { "p1_sweep", t_p1_sweep, 1 },
    { "p1_toolbar_narrow", t_p1_toolbar_narrow, 0 },
    { "p1_toolbar_mid", t_p1_toolbar_mid, 0 },
    { "p1_toolbar_wide", t_p1_toolbar_wide, 0 },
    { "p1_fold_hidden", t_p1_fold_hidden, 1 },
    { "p1_fold_menu", t_p1_fold_menu, 0 },
    { "p1_fold_refuse", t_p1_fold_refuse, 1 },
    { "p1_fold_layers", t_p1_fold_layers, 1 },
    { "p1_fold_keys", t_p1_fold_keys, 1 },
    { "p1_items_containers", t_p1_items_containers, 1 },
    { "p1_items_more", t_p1_items_more, 1 },
    { "p1_chips_cells", t_p1_chips_cells, 0 },
    { "p1_wrap_cell", t_p1_wrap_cell, 1 },
    { "p1_split_nested", t_p1_split_nested, 1 },
    { "p1_auto_settle", t_p1_auto_settle, 1 },
    { "p1_many_rows", t_p1_many_rows, 1 },
    { "p1_overflow_none", t_p1_overflow_none, 1 },
    { "p1_dock_layout", t_p1_dock_layout, 0 },
    { "p1_dock_refuse", t_p1_dock_refuse, 1 },
    { "p1_dock_drag", t_p1_dock_drag, 1 },
    { "p1_dock_lock", t_p1_dock_lock, 1 },
    { "p1_dock_small", t_p1_dock_small, 1 },
    { "p1_dock_too_small", t_p1_dock_too_small, 1 },
    { "p1_dock_order", t_p1_dock_order, 1 },
    { "p1_dock_tiles", t_p1_dock_tiles, 1 },
    { "p1_splitn", t_p1_splitn, 1 },
    { "p1_splitn_lock", t_p1_splitn_lock, 1 },
    { "p1_scales", t_p1_scales, 0 },
    { "p1_dirty_exact", t_p1_dirty_exact, 1 },
    { "p1_contrast", t_p1_contrast, 1 },
    { "w1_counts", t_w1_counts, 1 },               /* W1 (plans/w1.md 4): tables and lists */
    { "w1_text", t_w1_text, 1 },
    { "w1_clipper_exact", t_w1_clipper_exact, 1 },
    { "w1_scroll_bottom", t_w1_scroll_bottom, 1 },
    { "w1_big", t_w1_big, 1 },
    { "w1_select_keys", t_w1_select_keys, 1 },
    { "w1_select_mouse", t_w1_select_mouse, 1 },
    { "w1_single", t_w1_single, 1 },
    { "w1_sort", t_w1_sort, 1 },
    { "w1_resize", t_w1_resize, 1 },
    { "w1_fit", t_w1_fit, 1 },
    { "w1_more", t_w1_more, 1 },
    { "w1_page_cols", t_w1_page_cols, 1 },
    { "w1_wheel_outer", t_w1_wheel_outer, 1 },
    { "w1_frozen", t_w1_frozen, 1 },
    { "w1_lock", t_w1_lock, 1 },
    { "w1_save_load", t_w1_save_load, 1 },
    { "w1_scale", t_w1_scale, 1 },
    { "w1_small", t_w1_small, 1 },
    { "w1_dirty", t_w1_dirty, 1 },
    { "w1_focus_walk", t_w1_focus_walk, 1 },
    { "w1_contrast", t_w1_contrast, 1 },
    { "w1_tip", t_w1_tip, 1 },
    { "w1_misuse", t_w1_misuse, 1 },
    { "w1_table", t_w1_table, 0 },
    { "w1_table_shrunk", t_w1_table_shrunk, 0 },
    { "w1_table_more", t_w1_table_more, 0 },
    { "w1_table_125", t_w1_table_125, 0 },
    { "w1_list", t_w1_list, 0 },
    { "w1_row_ctx_owner", t_w1_row_ctx_owner, 1 },   /* W1 bug: every row's right-click menu had one owner */
    { "m1_key_swap", t_m1_key_swap, 1 },       /* 0.10: tile motion (gy_motion) */
    { "m1_drop", t_m1_drop, 1 },
    { "m1_cancel", t_m1_cancel, 1 },
    { "rv_drop_jump", t_rv_drop_jump, 1 },     /* 0.10: tile motion review fixes */
    { "rv_clear", t_rv_clear, 1 },
    { "t1_threshold", t_t1_threshold, 1 },     /* T1 (plans/t1.md 4): drop zones for title drags */
    { "t1_zone_geom", t_t1_zone_geom, 1 },
    { "t1_zone_left", t_t1_zone_left, 0 },
    { "t1_zone_right", t_t1_zone_right, 0 },
    { "t1_zone_top", t_t1_zone_top, 0 },
    { "t1_zone_bottom", t_t1_zone_bottom, 0 },
    { "t1_zone_mid", t_t1_zone_mid, 0 },
    { "t1_preview_exact", t_t1_preview_exact, 1 },
    { "t1_round_trip", t_t1_round_trip, 1 },
    { "t1_cancel", t_t1_cancel, 1 },
    { "t1_locks", t_t1_locks, 1 },
    { "t1_side_panel", t_t1_side_panel, 1 },
    { "t1_min_size", t_t1_min_size, 1 },
    { "t1_fuzz", t_t1_fuzz, 1 },
    { "t1_dirty", t_t1_dirty, 1 },
    { "t1_idle", t_t1_idle, 1 },
    { "t1_keys_move", t_t1_keys_move, 1 },
    { "t1_scale", t_t1_scale, 1 },
    { "t1_zone_mid_150", t_t1_zone_mid_150, 0 },
    { "t1_rest_neutral", t_t1_rest_neutral, 1 },
    { "t1_tabs16", t_t1_tabs16, 1 },
    { "t1_fit_edge", t_t1_fit_edge, 0 },
    { "t1_stale", t_t1_stale, 1 },
    { "t1_ctrl_swap", t_t1_ctrl_swap, 0 },
    { "t2_mask", t_t2_mask, 1 },               /* T2 (plans/t2.md 4): layout types */
    { "t2_line", t_t2_line, 1 },
    { "t2_keys_owned", t_t2_keys_owned, 1 },
    { "t2_keys_line", t_t2_keys_line, 1 },
    { "t2_keys_reserved", t_t2_keys_reserved, 1 },   /* the key review (2026-11-30) */
    { "w2_default_keys", t_w2_default_keys, 1 },   /* W2a.0: no default tile key is a plain Alt+letter (w2.md 3.4a) */
    { "t2_cycle_key", t_t2_cycle_key, 1 },
    { "t2_old", t_t2_old, 1 },
#ifndef GUICY_TILING_FULL
    { "t2_cycle_default", t_t2_cycle_default, 1 },
#else
    { "t2_pure", t_t2_pure, 1 },
    { "t2_master", t_t2_master, 0 },
    { "t2_grid", t_t2_grid, 0 },
    { "t2_spiral", t_t2_spiral, 0 },
    { "t2_centred", t_t2_centred, 0 },
    { "t2_monocle", t_t2_monocle, 0 },
    { "t2_one", t_t2_one, 0 },
    { "t2_cycle", t_t2_cycle, 0 },
    { "t2_master_keys", t_t2_master_keys, 1 },
    { "t2_master_drag", t_t2_master_drag, 1 },
    { "t2_flip", t_t2_flip, 1 },
    { "t2_locked", t_t2_locked, 0 },
    { "t2_locked_fuzz", t_t2_locked_fuzz, 1 },
    { "t2_fallback", t_t2_fallback, 0 },
    { "t2_count_rules", t_t2_count_rules, 1 },
    { "t2_insert", t_t2_insert, 1 },
    { "t2_monocle_step", t_t2_monocle_step, 1 },
    { "t2_scale", t_t2_scale, 1 },
    { "t2_dirty", t_t2_dirty, 1 },
    { "t2_bench", t_t2_bench, 1 },
    { "t2_move_mode", t_t2_move_mode, 1 },
#endif
#ifdef GUICY_TILING_FULL                       /* plans/full.md 5: the full build's rows */
    { "full_neutral", t_full_neutral, 1 },
    { "full_allow_off", t_full_allow_off, 1 },
    { "full_user_lock", t_full_user_lock, 1 },
    { "full_user_padlock", t_full_user_padlock, 0 },
    { "full_code_final", t_full_code_final, 1 },
    { "full_layout_lock", t_full_layout_lock, 1 },
    { "full_size_dips", t_full_size_dips, 1 },
    { "full_size_conflict", t_full_size_conflict, 1 },
    { "full_line_roundtrip", t_full_line_roundtrip, 1 },
    { "full_hostile_tail", t_full_hostile_tail, 1 },
    { "full_allow_off_load", t_full_allow_off_load, 1 },
    { "full_undo_steps", t_full_undo_steps, 1 },
    { "full_undo_ring16", t_full_undo_ring16, 1 },
    { "full_undo_quiet", t_full_undo_quiet, 1 },
    { "full_undo_gate", t_full_undo_gate, 1 },
    { "full_undo_lock", t_full_undo_lock, 1 },
    { "full_undo_load_clears", t_full_undo_load_clears, 1 },
    { "full_app_place", t_full_app_place, 1 },
    { "full_fuzz", t_full_fuzz, 1 },
    { "full_dirty_exact", t_full_dirty_exact, 1 },
    { "full_nary", t_full_nary, 1 },
    { "full_nary_pinned", t_full_nary_pinned, 0 },
    { "full_hiders", t_full_hiders, 1 },
    { "full_menu_rows", t_full_menu_rows, 1 },
    { "full_menu_actions", t_full_menu_actions, 1 },
#ifndef GUICY_NO_OVERLAY
    { "full_menu_t4", t_full_menu, 0 },        /* T4: the title menu has the Float row (full_menu is the picture without it) */
#else
    { "full_menu", t_full_menu, 0 },
#endif
    { "p1f_strict", t_p1f_strict, 1 },
    { "p1f_wrap", t_p1f_wrap, 0 },
    { "p1f_sticky", t_p1f_sticky, 0 },
    { "p1f_sticky_many", t_p1f_sticky_many, 1 },
    { "t1f_neutral", t_t1f_neutral, 1 },       /* T1 full: strips, Alt+drags, the preselection, the divider menu */
    { "t1f_alt_drag", t_t1f_alt_drag, 1 },
    { "t1f_alt_resize", t_t1f_alt_resize, 1 },
    { "t1f_edges", t_t1f_edges, 0 },
    { "t1f_presel", t_t1f_presel, 0 },
    { "t1f_divider_menu", t_t1f_divider_menu, 0 },
    { "t1f_fuzz", t_t1f_fuzz, 1 },
#endif
    { "w3_old_same", t_w3_old_same, 1 },
    { "clip_bound", t_clip_bound, 1 },         /* fix/clip-bound: another program's unterminated text, read only up to its block */
    { "w3_widgets", t_w3_widgets, 0 },
    { "w3_widgets_150", t_w3_widgets_150, 0 },
    { "w3_widgets_200", t_w3_widgets_200, 0 },
    { "w3_scale", t_w3_scale, 1 },
    { "w3_switch", t_w3_switch, 1 },
    { "w3_check3", t_w3_check3, 1 },
    { "w3_radio", t_w3_radio, 1 },
    { "w3_buttons", t_w3_buttons, 1 },
    { "w3_split", t_w3_split, 1 },
    { "w3_split_open", t_w3_split_open, 0 },
    { "w3_repeat", t_w3_repeat, 1 },
    { "w3_slider_ex", t_w3_slider_ex, 1 },
    { "w3_vslider", t_w3_vslider, 1 },
    { "w3_range", t_w3_range, 1 },
    { "w3_knob", t_w3_knob, 1 },
    { "w3_knob_0", t_w3_knob_0, 0 },
    { "w3_knob_50", t_w3_knob_50, 0 },
    { "w3_knob_100", t_w3_knob_100, 0 },
    { "w3_spin", t_w3_spin, 1 },
    { "w3_password", t_w3_password, 1 },
    { "w3_filters", t_w3_filters, 1 },
    { "w3_search", t_w3_search, 1 },
    { "w3_readonly", t_w3_readonly, 1 },
    { "w3_field_value", t_w3_field_value, 1 },
    { "w3_done", t_w3_done, 1 },
    { "w3_undo_per_box", t_w3_undo_per_box, 1 },
    { "w3_menu", t_w3_menu, 1 },
    { "w3_text_keys", t_w3_text_keys, 1 },
    { "w3_text_mouse", t_w3_text_mouse, 1 },
    { "w3_text_clip", t_w3_text_clip, 1 },
    { "w3_text_wrap", t_w3_text_wrap, 1 },
    { "w3_wrap_fuzz", t_w3_wrap_fuzz, 1 },
    { "w3_text_undo", t_w3_text_undo, 1 },
    { "w3_text_big", t_w3_text_big, 1 },
    { "w3_text_many", t_w3_text_many, 1 },
    { "w3_text_ime", t_w3_text_ime, 1 },
    { "w3_caret_tiles", t_w3_caret_tiles, 1 },
    { "w3_exact", t_w3_exact, 1 },
    { "w3_focus_walk", t_w3_focus_walk, 1 },
    { "w3_idle", t_w3_idle, 1 },
    { "w3_contrast", t_w3_contrast, 1 },
#ifndef GUICY_NO_OVERLAY                       /* W5 core (plans/w5core.md 4) */
    { "w3_modal", t_w3_modal, 1 },
    { "w5_layers_neutral", t_w5_layers_neutral, 1 },
    { "w5_window_basic", t_w5_window_basic, 0 },
    { "w5_window_locks", t_w5_window_locks, 1 },
    { "w5_window_z", t_w5_window_z, 1 },
    { "w5_rank_frame", t_w5_rank_frame, 1 },
    { "w5_cover_hit", t_w5_cover_hit, 1 },
    { "w5_keys", t_w5_keys, 1 },
    { "w5_modal", t_w5_modal, 0 },
    { "w5_modal_midframe", t_w5_modal_midframe, 1 },
    { "w5_modal_nested", t_w5_modal_nested, 1 },
    { "w5_modal_cancels", t_w5_modal_cancels, 1 },
    { "w5_hc", t_w5_hc, 0 },
    { "w5_dirty", t_w5_dirty, 1 },
    { "w5_scale", t_w5_scale, 1 },
    { "w5_125", t_w5_125, 0 },
    { "w5_200", t_w5_200, 0 },
    { "w5_clamp", t_w5_clamp, 1 },
    { "w5_speed", t_w5_speed, 1 },
    { "w5_lock_fuzz", t_w5_lock_fuzz, 1 },
    { "t4_float_toggle", t_t4_float_toggle, 0 },   /* T4 (plans/t4.md 4): floating tiles, the scratchpad, auto-hide tiles */
    { "t4_float_drag", t_t4_float_drag, 0 },
    { "t4_float_keys", t_t4_float_keys, 1 },
    { "t4_tree_scans", t_t4_tree_scans, 1 },
    { "t4_float_z", t_t4_float_z, 1 },
    { "t4_cover_hit", t_t4_cover_hit, 1 },
    { "t4_float_trap", t_t4_float_trap, 1 },
    { "t4_scratch", t_t4_scratch, 1 },
    { "t4_autohide", t_t4_autohide, 1 },
    { "t4_autohide_left", t_t4_autohide_left, 0 },
    { "t4_autohide_bottom", t_t4_autohide_bottom, 0 },
    { "t4_autohide_left_150", t_t4_autohide_left_150, 0 },
    { "t4_autohide_bottom_150", t_t4_autohide_bottom_150, 0 },
    { "t4_fit_edge", t_t4_fit_edge, 1 },
    { "t4_turned_text", t_t4_turned_text, 0 },
    { "t4_locks", t_t4_locks, 1 },
    { "t4_hostile_load", t_t4_hostile_load, 1 },
    { "t4_save_load", t_t4_save_load, 1 },
    { "t4_backplace_roundtrip", t_t4_backplace_roundtrip, 1 },
    { "t4_line_worst", t_t4_line_worst, 1 },
    { "t4_load_fuzz", t_t4_load_fuzz, 1 },
    { "t4_clamp", t_t4_clamp, 1 },
    { "t4_lock_fuzz", t_t4_lock_fuzz, 1 },
#ifdef GUICY_TILING_FULL
    { "t4_load_fixpoint", t_t4_load_fixpoint, 1 },   /* bug t3-load-fixpoint (T3 lock block) */
#endif
    { "t4_hc", t_t4_hc, 0 },
    { "t4_dirty", t_t4_dirty, 1 },
    { "t4_scale", t_t4_scale, 1 },
    { "t4_125", t_t4_125, 0 },
    { "t4_200", t_t4_200, 0 },
    { "t4_speed", t_t4_speed, 1 },
#ifdef GUICY_TILING_FULL
    { "t4_title_menu", t_t4_title_menu, 1 },
#endif
#endif
    { "t5_template_parse", t_t5_template_parse, 1 },   /* T5 (plans/t5.md 4, R.4): slots, regions, dots, the closed strip, gaps, FFM */
    { "t5_slots_fill", t_t5_slots_fill, 0 },
    { "t5_slots_collapse", t_t5_slots_collapse, 1 },
    { "t5_slots_save_load", t_t5_slots_save_load, 1 },
    { "t5_regions_gate", t_t5_regions_gate, 1 },
    { "t5_regions_load", t_t5_regions_load, 1 },
    { "t5_regions_tags", t_t5_regions_tags, 1 },
    { "t5_attention", t_t5_attention, 0 },
    { "t5_attention_hosts", t_t5_attention_hosts, 1 },
    { "t5_attention_keys", t_t5_attention_keys, 1 },
    { "t5_closed_strip", t_t5_closed_strip, 0 },
    { "t5_closed_more", t_t5_closed_more, 0 },
    { "t5_closed_150", t_t5_closed_150, 0 },
    { "t5_closed_save", t_t5_closed_save, 1 },
    { "t5_last_tile", t_t5_last_tile, 0 },
    { "t5_last_tmpl", t_t5_last_tmpl, 0 },
    { "t5_gaps", t_t5_gaps, 0 },
    { "t5_gaps_150", t_t5_gaps_150, 0 },
    { "t5_ffm", t_t5_ffm, 1 },
    { "t5_focus_border", t_t5_focus_border, 0 },
    { "t5_keys", t_t5_keys, 1 },
    { "t5_api", t_t5_api, 1 },
    { "t5_lock_fuzz", t_t5_lock_fuzz, 1 },
    { "t5_dirty", t_t5_dirty, 1 },
    { "t5_idle", t_t5_idle, 1 },
    { "t5_line_worst", t_t5_line_worst, 1 },
    { "t5_line_escapes", t_t5_line_escapes, 1 },
    { "t5_t2_arrange", t_t5_t2_arrange, 1 },
#ifndef GUICY_NO_OVERLAY
    { "t5_float_slot", t_t5_float_slot, 1 },
#endif
#ifdef GUICY_TILING_FULL
    { "t5_full_undo", t_t5_full_undo, 1 },
#endif
    { "s0_stack", t_s0_stack, 1 },            /* T3's S0 (plans/t3.md R11.5): the tile work area off the stack */
    { "s0_nest", t_s0_nest, 1 },
#ifdef GUICY_TILING_FULL                       /* T3 (plans/t3.md 4, R.15): workspaces */
    { "t3_off_default", t_t3_off_default, 1 },
    { "t3_line_g2_equal", t_t3_line_g2_equal, 1 },
    { "t3_old_layouts", t_t3_old_layouts, 1 },
    { "t3_switch_same", t_t3_switch_same, 1 },
    { "t3_switch_counts", t_t3_switch_counts, 1 },
    { "t3_empty_card", t_t3_empty_card, 0 },
    { "t3_empty_card_band", t_t3_empty_card_band, 0 },
    { "t3_note", t_t3_note, 0 },
    { "t3_send", t_t3_send, 1 },
    { "t3_send_tab", t_t3_send_tab, 1 },
    { "t3_close_root", t_t3_close_root, 1 },
    { "t3_band_right", t_t3_band_right, 0 },
    { "t3_pin_band", t_t3_pin_band, 1 },
    { "t3_pin_two", t_t3_pin_two, 1 },
    { "t3_band_sides", t_t3_band_sides, 1 },
    { "t3_band_left", t_t3_band_left, 0 },
    { "t3_band_top", t_t3_band_top, 0 },
    { "t3_band_125", t_t3_band_125, 0 },
    { "t3_band_scale", t_t3_band_scale, 1 },
    { "t3_band_divider", t_t3_band_divider, 1 },
    { "t3_unpin_only", t_t3_unpin_only, 1 },
    { "t3_keys_after", t_t3_keys_after, 1 },
    { "t3_code_pin_final", t_t3_code_pin_final, 1 },
    { "t3_locks", t_t3_locks, 1 },
    { "t3_drag_refuse", t_t3_drag_refuse, 1 },
    { "t3_new_tile_lands", t_t3_new_tile_lands, 1 },
    { "t3_code_api", t_t3_code_api, 1 },
    { "t3_load_unseen", t_t3_load_unseen, 1 },
    { "t3_shrink", t_t3_shrink, 1 },
    { "t3_line_roundtrip", t_t3_line_roundtrip, 1 },
    { "t3_line_fewer", t_t3_line_fewer, 1 },
    { "t3_line_hostile", t_t3_line_hostile, 1 },
    { "t3_line_fuzz", t_t3_line_fuzz, 1 },
    { "t3_line_locks", t_t3_line_locks, 1 },
    { "t3_line_worst", t_t3_line_worst, 1 },
    { "t3_reset", t_t3_reset, 1 },
    { "t3_keys_line", t_t3_keys_line, 1 },
    { "t3_keys_owned", t_t3_keys_owned, 1 },
    { "t3_keys_two", t_t3_keys_two, 1 },
    { "t3_keys_unique", t_t3_keys_unique, 1 },
    { "t3_keys_dead", t_t3_keys_dead, 1 },
    { "t3_focus_keys", t_t3_focus_keys, 1 },
    { "t3_zoom", t_t3_zoom, 1 },
    { "t3_dirty_exact", t_t3_dirty_exact, 1 },
    { "t3_idle", t_t3_idle, 1 },
    { "t3_undo", t_t3_undo, 1 },
    { "t3_ulock_roots", t_t3_ulock_roots, 1 },
    { "t3_unplace_band", t_t3_unplace_band, 1 },
#ifndef GUICY_NO_OVERLAY
    { "t3_floats", t_t3_floats, 1 },
#endif
    { "t3_slots", t_t3_slots, 1 },
    { "t3_presel", t_t3_presel, 1 },
#ifndef GUICY_NO_OVERLAY
    { "t3_windows", t_t3_windows, 1 },
#endif
    { "t3_pool", t_t3_pool, 1 },
    { "t3_move_path", t_t3_move_path, 1 },
    { "t3_drop_hidden", t_t3_drop_hidden, 1 },
    { "t3_auto", t_t3_auto, 1 },
    { "t3_fit_dock", t_t3_fit_dock, 1 },
    { "t3_fuzz", t_t3_fuzz, 1 },
    { "t3_fz_list", t_t3_fz_list, 1 },          /* a test aid: replays T3FZLIST (no list: nothing) */
    { "t3_fuzz_7f3e", t_t3_fuzz_7f3e, 1 },      /* bug t3-hidden-drop */
#endif
    { "w4_scene", t_w4_scene, 0 },            /* W4 (plans/w4.md 4, 15.4): the pickers */
    { "w4_color_math", t_w4_color_math, 1 },
    { "w4_color_open", t_w4_color_open, 0 },
    { "w4_color_alpha", t_w4_color_alpha, 0 },
    { "w4_color_drag", t_w4_color_drag, 1 },
    { "w4_color_keys", t_w4_color_keys, 1 },
    { "w4_color_inline", t_w4_color_inline, 0 },
    { "w4_color_clip", t_w4_color_clip, 1 },
    { "w4_color_fit", t_w4_color_fit, 0 },
    { "w4_date_math", t_w4_date_math, 1 },
    { "w4_date_field", t_w4_date_field, 1 },
    { "w4_date_orders", t_w4_date_orders, 0 },
    { "w4_date_popup", t_w4_date_popup, 0 },
    { "w4_date_sunday", t_w4_date_sunday, 0 },
    { "w4_time_field", t_w4_time_field, 0 },
    { "w4_find_filter", t_w4_find_filter, 0 },
    { "w4_find_counts", t_w4_find_counts, 1 },
    { "w4_find_keys", t_w4_find_keys, 1 },
    { "w4_combo_same", t_w4_combo_same, 1 },
    { "w4_font_list", t_w4_font_list, 1 },
    { "w4_font_real", t_w4_font_real, 1 },
    { "w4_font_pick", t_w4_font_pick, 1 },
    { "w4_font_preview", t_w4_font_preview, 0 },
    { "w4_key_capture", t_w4_key_capture, 0 },
    { "w4_key_names", t_w4_key_names, 1 },
    { "w4_scale", t_w4_scale, 0 },
    { "w4_disabled", t_w4_disabled, 0 },
    { "w4_contrast", t_w4_contrast, 1 },
    { "w4_dirty", t_w4_dirty, 1 },
    { "w4_idle_counts", t_w4_idle_counts, 1 },
    { "w4_fold_refuse", t_w4_fold_refuse, 1 },
#ifndef GUICY_NO_OVERLAY
    { "w4_modal", t_w4_modal, 1 },
#endif
    { "w4_keys_free", t_w4_keys_free, 1 },
    { "w2_bar", t_w2_bar, 0 },                 /* W2a (plans/w2.md section 4, R9.4): menus, the bar, the context menu keys */
    { "w2_bar_150", t_w2_bar_150, 0 },
    { "w2_dropdown", t_w2_dropdown, 0 },
    { "w2_pick_mouse", t_w2_pick_mouse, 1 },
    { "w2_submenu", t_w2_submenu, 0 },
    { "w2_f10", t_w2_f10, 0 },
    { "w2_alt", t_w2_alt, 0 },
    { "w2_clash", t_w2_clash, 1 },
    { "w2_queue", t_w2_queue, 1 },
    { "w2_context", t_w2_context, 0 },
    { "w2_kinds", t_w2_kinds, 1 },
    { "w2_long", t_w2_long, 0 },
    { "w2_tiles_under_bar", t_w2_tiles_under_bar, 1 },
    { "w2_dirty", t_w2_dirty, 1 },
    { "w2_idle", t_w2_idle, 1 },
    { "w2_scale", t_w2_scale, 1 },
    { "w2_alt_digit", t_w2_alt_digit, 1 },
#ifdef GUICY_TILING_FULL
    { "keys_alt_digit_menu", t_keys_alt_digit_menu, 1 },   /* T3 + W2: the shared Alt+digit rule with workspaces on */
    { "keys_ws_letter_live", t_keys_ws_letter_live, 1 },   /* T3 + W2: the menu-letter clash skips a T3 key not live */
#endif
    { "w2_ctx_key", t_w2_ctx_key, 1 },
    { "w2_popup_contrast", t_w2_popup_contrast, 1 },   /* Master Control: no menu part within 1.5 : 1 of its ground */
#ifndef GUICY_NO_OVERLAY
    { "w2_modal", t_w2_modal, 1 },
    { "w2_window", t_w2_window, 0 },
    { "w2_float", t_w2_float, 0 },
    { "w2_measure_blocks", t_w2_measure_blocks, 1 },   /* uses an inner window: overlay builds only */
    { "w2_open_press", t_w2_open_press, 1 },   /* W2a review: the opening key and a press under the drop-down in one frame */
#endif
    { "w2_bar_dock", t_w2_bar_dock, 1 },       /* a root dock under the root menu bar */
    { "r1_key_down", t_r1_key_down, 1 },       /* R1.0 (plans/r1.md 8): gy_key_down, gy_drag_area, gy_wake's window */
    { "r1_drag_left", t_r1_drag_left, 1 },
    { "r1_drag_right", t_r1_drag_right, 1 },
    { "r1_drag_wheel", t_r1_drag_wheel, 1 },
    { "r1_drag_moves", t_r1_drag_moves, 1 },
    { "r1_wake", t_r1_wake, 1 },
    { "r1_text_long", t_r1_text_long, 1 },
    { "fmt_args", t_fmt_args, 1 },                /* 0.6.1: gy__vfmt takes every argument (a bug fix) */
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
    { "speed_xray", t_speed_xray, 1 },                  /* X-ray: off by default; the wash fades without frames, then idle */
#ifndef GUICY_NO_STYLES                        /* S1a (plans/s1-styles-tools.md 1.5): styles, the .gys file, font 0 */
    { "s1_round_trip", t_s1_round_trip, 1 },
    { "s1_parse", t_s1_parse, 1 },
    { "s1_fuzz", t_s1_fuzz, 1 },
    { "s1_contrast", t_s1_contrast, 1 },
    { "s1_set_unset", t_s1_set_unset, 1 },
    { "s1_reset_split", t_s1_reset_split, 1 },
    { "s1_font_face", t_s1_font_face, 1 },
    { "s1_zero_sizes", t_s1_zero_sizes, 1 },
    { "s1_w081", t_s1_w081, 1 },
    /* S1b (1.4, 1.5.2): the ready styles, the contrast gate, each style's goldens */
    { "s1b_ready", t_s1b_ready, 1 },
    { "s1b_colours", t_s1b_colours, 1 },
    { "s1b_contrast_gate", t_s1b_contrast_gate, 1 },
    { "s1b_texts_drawn", t_s1b_texts_drawn, 1 },
    { "s1b_dark_widgets", t_s1b_dark_widgets, 0 },
    { "s1b_dark_sheet", t_s1b_dark_sheet, 0 },
    { "s1b_dark_tiles", t_s1b_dark_tiles, 0 },
    { "s1b_light_widgets", t_s1b_light_widgets, 0 },
    { "s1b_light_sheet", t_s1b_light_sheet, 0 },
    { "s1b_light_tiles", t_s1b_light_tiles, 0 },
    { "s1b_contrast_widgets", t_s1b_contrast_widgets, 0 },
    { "s1b_contrast_sheet", t_s1b_contrast_sheet, 0 },
    { "s1b_contrast_tiles", t_s1b_contrast_tiles, 0 },
    { "s1b_amber_widgets", t_s1b_amber_widgets, 0 },
    { "s1b_amber_sheet", t_s1b_amber_sheet, 0 },
    { "s1b_amber_tiles", t_s1b_amber_tiles, 0 },
    { "s1b_paper_widgets", t_s1b_paper_widgets, 0 },
    { "s1b_paper_sheet", t_s1b_paper_sheet, 0 },
    { "s1b_paper_tiles", t_s1b_paper_tiles, 0 },
#else
    { "s1_off", t_s1_off, 1 },
#endif
    { "s1c_pix_100", t_s1c_pix_100, 0 },                /* pixel icons: the one-bit path, its API, the .gyi text */
    { "s1c_pix_125", t_s1c_pix_125, 0 },
    { "s1c_pix_150", t_s1c_pix_150, 0 },
    { "s1c_pix_200", t_s1c_pix_200, 0 },
    { "s1c_pix_scale", t_s1c_pix_scale, 1 },
    { "s1c_pix_empty", t_s1c_pix_empty, 1 },
    { "s1c_raygui", t_s1c_raygui, 1 },
    { "s1c_gyi", t_s1c_gyi, 1 },
    { "s1c_w081", t_s1c_w081, 1 },
    { "light_mode", t_light_mode, 1 },                  /* gy_theme_mode: light colours, Windows' app mode, the title bar */
    { "light_system", t_light_system, 1 },
    { "light_hc", t_light_hc, 1 },
    { "light_title", t_light_title, 1 },
    { "light_contrast", t_light_contrast, 1 },
#ifndef GUICY_NO_STYLES
    { "light_style", t_light_style, 1 },
#endif
    { "light_table", t_light_table, 0 },
    { "a5_scroll_100", t_a5_scroll_100, 1 },
    { "a5_scroll_150", t_a5_scroll_150, 1 },
    { "a5_item", t_a5_item, 1 },
    { "a5_item_spin", t_a5_item_spin, 1 },
    { "a5_scroll_table", t_a5_scroll_table, 1 },
    { "a5_item_review", t_a5_item_review, 1 },
    { "a5_clipboard", t_a5_clipboard, 1 },
    { "q1_int_exact", t_q1_int_exact, 1 },            /* the review rounds' library fixes */
    { "q1_null", t_q1_null, 1 },
    { "q1_dash", t_q1_dash, 1 },
    { "q1_ids", t_q1_ids, 1 },
    { "q1_gdi", t_q1_gdi, 1 },
    IMAGES_TEST_ROWS                                  /* pictures from files, the clipboard's pictures, a table's Ctrl+C */
    FILES_TEST_ROWS                                    /* F1: file dialogs and dropped files (files_tests.inc) */
    { "q2_paste_utf8", t_q2_paste_utf8, 1 },            /* round 2's library fixes */
    { "q2_caret_cs", t_q2_caret_cs, 1 },
    { "q2_numfmt", t_q2_numfmt, 1 },
    { "q2_chars", t_q2_chars, 1 },
    { "q2_ime_long", t_q2_ime_long, 1 },
    { "q2_numslots", t_q2_numslots, 1 },
    { "q2_scroll_rows", t_q2_scroll_rows, 1 },
#ifndef GUICY_NO_OVERLAY
    { "q2_tile_x", t_q2_tile_x, 1 },               /* t4_open_ex (floating tiles) is an overlay part */
#endif
    { "q2_glyphs", t_q2_glyphs, 1 },
    { "q2_combo_empty", t_q2_combo_empty, 1 },
    { "q3_scroll_wheel", t_q3_scroll_wheel, 1 },        /* round 3's library fixes */
    { "q3_cal_ends", t_q3_cal_ends, 1 },
    { "q3_date_range", t_q3_date_range, 1 },
    { "q3_view_load", t_q3_view_load, 1 },
    { "q3_null", t_q3_null, 1 },
    ANIM_TEST_ROWS                                      /* anim_tests.inc: the motion core (0.10) */
    P3_TEST_ROWS                                        /* p3_tests.inc: scrolling and lists in motion (0.10) */
    T7_TEST_ROWS                                        /* t7_tests.inc: tree view, drag and drop, property grid (1.0) */
    P4_TEST_ROWS                                        /* p4_tests.inc: focus, tabs and shared moves (0.10) */
    ANP1_TEST_ROWS                                      /* anp1_tests.inc: controls feedback (0.10 P1) */
    P2_TEST_ROWS                                        /* p2_tests.inc: popups and overlays in motion (0.10) */
    P5_TEST_ROWS                                        /* p5_tests.inc: charts (1.0, GUICY_PLOT builds only) */
    L2_TEST_ROWS                                        /* l2_tests.inc: the log view and the debug inspector (1.0) */
    C1_TEST_ROWS                                        /* c1_tests.inc: commands, the palette, info bars (1.0) */
    PACING_TEST_ROWS                                    /* pacing_tests.inc: the frame wait's timer, gy_anim */
#ifdef GUICY_GPU                               /* plans/g1.md 4.1 */
    { "g1_shader_bytes", t_g1_shader_bytes, 1 },
    { "g1_selftest", t_g1_selftest, 1 },
    { "g1_exact_kit", t_g1_exact_kit, 1 },
    { "g1_layout", t_g1_layout, 1 },
    { "g1_classes", t_g1_classes, 1 },
    { "g1_counts", t_g1_counts, 1 },
    { "g1_chooser", t_g1_chooser, 1 },
    { "g1_switch_same", t_g1_switch_same, 1 },
    { "g1_mode_p_tiles", t_g1_mode_p_tiles, 1 },
    { "g1_names", t_g1_names, 1 },
    { "g1_lost_offscreen", t_g1_lost_offscreen, 1 },
    { "g1_images_change", t_g1_images_change, 1 },
    { "g1_images_many", t_g1_images_many, 1 },
    { "g1_atlas_grow", t_g1_atlas_grow, 1 },
    { "g1_w4_color", t_g1_w4_color, 1 },       /* W4: the colour popup on the GPU, its uploads */
#endif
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
    { "w_p1_idle", t_w_p1_idle, 1 },
    { "w_w3_ime", t_w_w3_ime, 1 },
    { "w_w3_password_ime", t_w_w3_password_ime, 1 },
    { "w_w3_clipboard", t_w_w3_clipboard, 1 },
    { "w_w3_repeat_idle", t_w_w3_repeat_idle, 1 },
    { "w_w1_idle", t_w_w1_idle, 1 },
    { "w_w4_keys", t_w_w4_keys, 1 },             /* W4: real key messages; 5 s of rest */
    { "w_w4_idle", t_w_w4_idle, 1 },
    { "w_t1_drag", t_w_t1_drag, 1 },
#ifndef GUICY_NO_OVERLAY
    { "w_w5_idle", t_w_w5_idle, 1 },
    { "w_w5_capture", t_w_w5_capture, 1 },
    { "w_t4_idle", t_w_t4_idle, 1 },          /* T4 */
    { "w_t4_capture", t_w_t4_capture, 1 },
#endif
    { "w_sysmenu_alt_space", t_w_sysmenu_alt_space, 1 },
#ifdef GUICY_TILING_FULL
    { "w_full_idle", t_w_full_idle, 1 },
    { "w_t2_idle", t_w_t2_idle, 1 },
#endif
#ifdef GUICY_GPU                               /* plans/g1.md 4.2 */
    { "w_g1_mode_p", t_w_g1_mode_p, 1 },
    { "w_g1_mode_c", t_w_g1_mode_c, 1 },
    { "w_g1_no_black", t_w_g1_no_black, 1 },
    { "w_g1_lost", t_w_g1_lost, 1 },
    { "w_g1_occluded", t_w_g1_occluded, 1 },
    { "w_g1_wait", t_w_g1_wait, 1 },
    { "w_g1_idle", t_w_g1_idle, 1 },
    { "w_g1_minimize", t_w_g1_minimize, 1 },
    { "w_g1_focus", t_w_g1_focus, 1 },
    { "w_g1_resize_dpi", t_w_g1_resize_dpi, 1 },
    { "w_g1_start", t_w_g1_start, 1 },
    { "w_g1_attach", t_w_g1_attach, 1 },
    { "w_g1_mode_race", t_w_g1_mode_race, 1 },
    { "w_g1_remote", t_w_g1_remote, 1 },
#endif
    { "w_t5_idle", t_w_t5_idle, 1 },          /* T5: a dot, the closed strip, gaps and FFM, 5 s at rest (--half2) */
#ifdef GUICY_TILING_FULL
    { "w_t3_idle", t_w_t3_idle, 1 },          /* T3: a posted Alt+2, then 5 s at rest (--half2) */
#endif
    { "w_w2_real_keys", t_w_w2_real_keys, 1 },   /* W2: real Alt, Alt+F, F10, Shift+F10 and Apps messages: no Windows menu */
    { "a11y_defaults", t_a11y_defaults, 1 },          /* accessibility basics: Text size, the caret's look, the system caret */
    { "a11y_text_size", t_a11y_text_size, 1 },
    { "a11y_caret_look", t_a11y_caret_look, 1 },
    { "a11y_system_caret", t_a11y_system_caret, 1 },
    { "a11y_caret_dialog", t_a11y_caret_dialog, 1 },
    { "z1_size_px", t_z1_size_px, 1 },                /* gy_push_size / gy_pop_size, icon glyphs (sizes_tests.inc) */
    { "z1_size_stack", t_z1_size_stack, 1 },
    { "z1_sizes", t_z1_sizes, 0 },
    { "z1_size_neutral", t_z1_size_neutral, 1 },
    { "z1_size_radius_cache", t_z1_size_radius_cache, 1 },
    { "z1_cmap_pua", t_z1_cmap_pua, 1 },
    { "z1_icon_glyph", t_z1_icon_glyph, 0 },
    { "z1_icon_second", t_z1_icon_second, 1 },
    { "z1_icon_none", t_z1_icon_none, 1 },
    { "z1_icon_own", t_z1_icon_own, 1 },
    { "z1_icon_installed", t_z1_icon_installed, 1 },
    REL_TEST_ROWS                                     /* rel_tests.inc: 1.0 freeze (formats fuzzed, gy_state_save) */
};
#define NTESTS ((int)(sizeof TESTS / sizeof TESTS[0]))
/* known bugs: a test named here that fails prints KNOWN-FAIL with the bug's name and is not counted; one that
   passes is a FAIL (the bug is fixed: take its row out). The last row is the end mark. */
static const struct { const char *test, *bug; } KNOWN_FAIL[] = {
    { NULL, NULL }
};
static const char *known_bug(const char *name) {
    int i;
    for (i = 0; KNOWN_FAIL[i].test; i++) if (!strcmp(KNOWN_FAIL[i].test, name)) return KNOWN_FAIL[i].bug;
    return NULL;
}

static uint64_t fnv64(const uint32_t *px, int n, int w, int h) {
    uint64_t x = 1469598103934665603ull;
    const unsigned char *b = (const unsigned char *)px;
    size_t i, len = (size_t)n * 4;
    x = (x ^ (uint64_t)w) * 1099511628211ull;
    x = (x ^ (uint64_t)h) * 1099511628211ull;
    for (i = 0; i < len; i++) x = (x ^ b[i]) * 1099511628211ull;
    return x;
}

#define GT_MAXGOLD 1024                        /* golden lines at most (w5core 4: was 256, and names past it were dropped) */
static char g_names[GT_MAXGOLD][32];
static uint64_t g_hash[GT_MAXGOLD];
static int g_nh, g_gold_full;                  /* g_gold_full: a line was left unread or a name could not be added */

static void load_hashes(const char *path) {
    FILE *f = fopen(path, "r");
    char name[64];
    unsigned long long h;
    if (!f) return;
    while (fscanf(f, "%63s %llx", name, &h) == 2) {
        if (g_nh >= GT_MAXGOLD) { printf("FAIL golden table full at %s\n", name); g_gold_full = 1; break; }
        { size_t n = strlen(name); if (n > 31) n = 31; memcpy(g_names[g_nh], name, n); g_names[g_nh][n] = 0; } g_hash[g_nh++] = h;
    }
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
/* one relaunch per half (--half1, --half2): each half of the w_* tests gets its own 300 s, so the
   windowed run stays far from the limit as tests are added (W3, 2026-11-30); in the GPU build
   each half gets 600 s (G1) */
static int relaunch_on_test_desktop(const WCHAR *extra) {
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    HDESK desk = CreateDesktopW(L"gytest_windowed", NULL, NULL, 0, GENERIC_ALL, NULL);
    DWORD code = 99;
    static WCHAR cmd[4096];
    WCHAR desk_name[] = L"gytest_windowed";
    lstrcpynW(cmd, GetCommandLineW(), 4000); lstrcatW(cmd, extra);
    if (!desk) { printf("FAIL --windowed: CreateDesktop failed (%lu)\n", GetLastError()); return 1; }
    memset(&si, 0, sizeof si); si.cb = sizeof si; si.lpDesktop = desk_name;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE); si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    fflush(stdout);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf("FAIL --windowed: CreateProcess failed (%lu)\n", GetLastError()); CloseDesktop(desk); return 1; }
#ifdef GUICY_GPU
    WaitForSingleObject(pi.hProcess, 600000);   /* 10 min a half: the GPU build adds about 60 s of w_g1 rows (all in --half2) */
#else
    WaitForSingleObject(pi.hProcess, 300000);
#endif
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseDesktop(desk);
    return (int)code;
}

int main(int argc, char **argv) {
    char out[MAX_PATH], hashes[MAX_PATH], *s;
    int update = 0, fails = 0, ran = 0, skipped = 0, i, a, named = 0, shots = 0, windowed = 0, old_theme = 0, speed_off = 0, no_more = 0, half = 0, nw = 0, wi = 0, no_strip = 0;
    FILE *counts, *scounts;
    gy_motion(0);                              /* 0.10: tile motion off for every test but m1's, which turn it on */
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
        else if (!strcmp(argv[a], "--no-strip")) no_strip = 1;
        else if (!strcmp(argv[a], "--trace")) g_trace = 1;
        else if (!strcmp(argv[a], "--long")) g_long = 1;
        else if (!strcmp(argv[a], "--seed") && a + 1 < argc) { g_seed_on = 1; g_seed = (unsigned)strtoul(argv[++a], NULL, 0); }
        else if (!strcmp(argv[a], "--half1")) half = 1;
        else if (!strcmp(argv[a], "--half2")) half = 2;
        else if (!strcmp(argv[a], "--gpu") || !strcmp(argv[a], "--warp")) {}
        else named = 1;
    }
    if (windowed && on_default_desktop()) {    /* two halves, each relaunched with its own time limit */
        int f1 = relaunch_on_test_desktop(L" --half1"), f2 = relaunch_on_test_desktop(L" --half2");
        printf("--windowed: two relaunched halves, %d and %d failed\n", f1, f2);
        fflush(stdout);
        return f1 + f2;
    }
    if (half)                                  /* the windowed tests this run would take, to split them in two */
        for (i = 0; i < NTESTS; i++) {
            int want = !named;
            for (a = 1; a < argc && !want; a++) if (!strcmp(argv[a], TESTS[i].name)) want = 1;
            if (want && TESTS[i].name[0] == 'w' && TESTS[i].name[1] == '_') nw++;
        }
#ifdef GUICY_GPU
    gy__test_render = GY_RENDER_CPU;           /* g1_cpu_unchanged: every existing test on the CPU renderer */
    for (a = 1; a < argc; a++)
        if (!strcmp(argv[a], "--gpu") || !strcmp(argv[a], "--warp")) {   /* g1_goldens_gpu / g1_goldens_warp */
            int render = argv[a][2] == 'g' ? GY_RENDER_GPU : GY_RENDER_WARP, r2, k, bad = 0, n = 0, runfail = 0;
            g1_hist hs;
            memset(&g1_total, 0, sizeof g1_total);
            for (k = 0; k < NTESTS; k++) {
                ULONGLONG t0g = GetTickCount64();
                if (TESTS[k].name[0] == 'w' && TESTS[k].name[1] == '_') continue;
                if (!strncmp(TESTS[k].name, "g1_", 3)) continue;
                if (named) { int b2, want = 0; for (b2 = 1; b2 < argc; b2++) if (!strcmp(argv[b2], TESTS[k].name)) want = 1; if (!want) continue; }
                n++;
                memset(&hs, 0, sizeof hs);
                gy__test_g1_skip_check = render == GY_RENDER_WARP;   /* WARP is refused by the start-up check here: reported only */
                r2 = g1_goldens_one(TESTS[k].fn, render, &hs);
                gy__test_g1_skip_check = 0;
                g1_hist_add(&g1_total, &hs);
                if (known_bug(TESTS[k].name)) {    /* a known bug: as in the CPU run */
                    if (r2 < 0) printf("KNOWN-FAIL %s (bug %s): %s\n", TESTS[k].name, known_bug(TESTS[k].name), g_log);
                    else { bad++; printf("FAIL %s: marked known-fail (bug %s) but it ran (%d): take its KNOWN_FAIL row out\n", TESTS[k].name, known_bug(TESTS[k].name), r2); }
                    fflush(stdout); continue;
                }
                if (r2 == 1 || (render == GY_RENDER_WARP && r2 == 0)) {   /* WARP: reported, not judged */
                    if (r2 != 1) bad++;
                    printf("%s %s [%llu ms]: exact %ld (%ld differ), fuzzy %ld (1 off %ld, 2+ off %ld, %ld with 2+ partial writes)\n", r2 == 1 ? "PASS" : "INFO",
                           TESTS[k].name, (unsigned long long)(GetTickCount64() - t0g), hs.exact, hs.ex_diff, hs.fuzzy, hs.fz1, hs.fz2, hs.multi);
                } else {
                    bad++; runfail += r2 < 0;
                    if (r2 < 0) printf("FAIL %s: the %s run failed (%d): %s\n", TESTS[k].name, r2 == -1 ? "CPU" : r2 == -2 ? "GPU" : "size", r2, g_log);
                    else printf("FAIL %s: exact %ld (%ld differ), fuzzy %ld (2+ off %ld), first bad pixel %d,%d\n", TESTS[k].name, hs.exact, hs.ex_diff, hs.fuzzy, hs.fz2, hs.worst_x, hs.worst_y);
                }
                fflush(stdout);
            }
            if (render == GY_RENDER_WARP) {
                printf("g1_goldens_warp: reported only (WARP is refused by the start-up check on this machine: its blending is not round-to-nearest; run with the check skipped): %d test(s), %d over the rule; total exact %ld (%ld differ), fuzzy %ld (0 off %ld, 1 off %ld, 2+ off %ld)\n",
                       n, bad, g1_total.exact, g1_total.ex_diff, g1_total.fuzzy, g1_total.fz0, g1_total.fz1, g1_total.fz2);
                return runfail;                /* a run that failed is a failure; pixels are reported */
            }
            printf("%s: %d test(s), %d failed; total exact %ld (%ld differ), fuzzy %ld (0 off %ld, 1 off %ld, 2+ off %ld; %ld with 2+ partial writes)\n",
                   render == GY_RENDER_GPU ? "g1_goldens_gpu" : "g1_goldens_warp", n, bad, g1_total.exact, g1_total.ex_diff, g1_total.fuzzy,
                   g1_total.fz0, g1_total.fz1, g1_total.fz2, g1_total.multi);
            return bad;
        }
#endif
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
    if (no_strip) { gy__test_no_strip = 1; update = 0; }   /* T5 (4.1): no closed strip by default: the same goldens */
    snprintf(out, sizeof out, "%s\\work\\more_counts%s.txt", g_root, windowed ? "_w" : "");
    counts = fopen(out, half == 2 ? "a" : "w");   /* the second windowed half adds to the first's */
    snprintf(out, sizeof out, "%s\\work\\strip_counts%s%s%s.txt", g_root, no_strip ? "_nostrip" : "", old_theme ? "_old" : "", windowed ? "_w" : "");
    scounts = fopen(out, half == 2 ? "a" : "w");   /* T5 (4.1): per test, frames that drew the closed strip and reopens (tools/t5_golden_rule.py) */                  /* per test: strips that drew a » plus list openings (tools/g2_golden_rule.py) */

    for (i = 0; i < NTESTS; i++) {
        uint64_t h[3] = { 0, 0, 0 };
        int want = !named, isa, ok = 1, k;
        ULONGLONG t0 = GetTickCount64();
        char md[48];
        fflush(stdout);                        /* every test's line reaches the log as it ends (a long run shows where it is) */
        for (a = 1; a < argc && !want; a++) if (!strcmp(argv[a], TESTS[i].name)) want = 1;
        if (!want) continue;
        if ((TESTS[i].name[0] == 'w' && TESTS[i].name[1] == '_') != windowed) continue;   /* w_* only under --windowed */
        if (half && (half == 1) != (wi++ < (nw + 1) / 2)) continue;   /* --half1: the first half, --half2: the rest */
        if (no_more && strstr(TESTS[i].name, "g2_")) continue;   /* the g2 tests need the » */
        ran++;
        if (no_more && !strcmp(TESTS[i].name, "fix_tile_many")) {   /* its golden is its » picture since G2 */
            printf("SKIP %s: needs the tab list button (--no-more draws none)\n", TESTS[i].name); skipped++; continue;
        }
        if (no_more && (!strcmp(TESTS[i].name, "w1_more") || !strcmp(TESTS[i].name, "w1_table_more") || !strcmp(TESTS[i].name, "t5_closed_more"))) {   /* W1: they open the column list; T5: the closed strip's list */
            printf("SKIP %s: opens a list behind a » (--no-more opens no list)\n", TESTS[i].name); skipped++; continue;
        }
        if (old_theme && !strncmp(TESTS[i].name, "s1b_", 4) && (strstr(TESTS[i].name, "_widgets") || strstr(TESTS[i].name, "_sheet") || strstr(TESTS[i].name, "_tiles"))) {
            /* S1b: a ready style sets colours and the font, not the old theme's sizes; Dark is the theme itself */
            printf("SKIP %s: a ready style's picture is pinned on the new theme only\n", TESTS[i].name); skipped++; continue;
        }
        g_log[0] = 0;
        g_fz_name = NULL;
        gy__test_twork_nest = 0;
        gy__test_more_count = 0;
        gy__test_strip_count = gy__test_reopen_count = 0;
        for (isa = GY_ISA_AVX2; isa >= GY_ISA_SCALAR; isa--) {
            g_isa = isa;
            if (!TESTS[i].fn()) { ok = 0; break; }
            if (gy__c.twork_busy || gy__test_twork_nest) {   /* S0's assert: no part of the tile work area left busy or asked for twice */
                snprintf(g_log + strlen(g_log), sizeof g_log - strlen(g_log), "the tile work area: busy %x, nested uses %d; ", gy__c.twork_busy, gy__test_twork_nest);
                gy__test_twork_nest = 0; ok = 0; break;
            }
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
        if (ok && g_fz_name)                   /* a fuzzer: its seed and how many round trips it checked (the last kernel's run) */
            snprintf(g_log + strlen(g_log), sizeof g_log - strlen(g_log), "[seed 0x%x, %d save-load-save checks, every %d step(s)] ", g_fz_seed, g_fz_checks, g_long ? 1 : FZ_EVERY_QUICK);
        if (counts) { fprintf(counts, "%s %d\n", TESTS[i].name, gy__test_more_count); fflush(counts); }
        if (scounts) { fprintf(scounts, "%s %d %d\n", TESTS[i].name, gy__test_strip_count, gy__test_reopen_count); fflush(scounts); }
        snprintf(md, sizeof md, "[%s, %llu ms]", g_long ? "long" : "quick", (unsigned long long)(GetTickCount64() - t0));
        if (known_bug(TESTS[i].name)) {        /* a known bug: its failure is reported, a pass is a FAIL */
            if (!ok) printf("KNOWN-FAIL %s %s (bug %s): %s%s\n", TESTS[i].name, md, known_bug(TESTS[i].name), g_log, gy_last_error());
            else { printf("FAIL %s %s: marked known-fail (bug %s) but it passed: take its KNOWN_FAIL row out\n", TESTS[i].name, md, known_bug(TESTS[i].name)); fails++; }
            gy_shutdown(); continue;
        }
        if (!ok) {
            if (g_fz_name) printf("FAIL %s %s: [fuzz %s, seed 0x%x, at step %d; replay: --seed 0x%x%s %s] %s%s\n", TESTS[i].name, md, g_fz_name, g_fz_seed, g_fz_step,
                                  g_fz_seed, g_long ? " --long" : "", TESTS[i].name, g_log, gy_last_error());
            else printf("FAIL %s %s: %s%s\n", TESTS[i].name, md, g_log, gy_last_error());
            fails++; gy_shutdown(); continue;
        }
        if (h[0] != h[1] || h[1] != h[2]) {
            printf("FAIL %s %s: the kernels disagree: scalar %016llx sse2 %016llx avx2 %016llx\n", TESTS[i].name, md,
                   (unsigned long long)h[0], (unsigned long long)h[1], (unsigned long long)h[2]);
            fails++; continue;
        }
        k = find_hash(TESTS[i].name);
        if (TESTS[i].counts_only) {
            printf("PASS %s %s (3 kernels equal; counts, no picture golden) %s\n", TESTS[i].name, md, g_log);
        } else if (update) {
            if (k < 0 && g_nh >= GT_MAXGOLD) { printf("FAIL golden table full at %s\n", TESTS[i].name); g_gold_full = 1; fails++; continue; }
            if (k < 0) { k = g_nh++; strncpy(g_names[k], TESTS[i].name, 31); }
            g_hash[k] = h[2];
            printf("UPDATED %s %016llx %s\n", TESTS[i].name, (unsigned long long)h[2], g_log);
        } else if (k < 0) {
            printf("FAIL %s %s: no golden (look at work\\out\\%s.bmp, then run --update)\n", TESTS[i].name, md, TESTS[i].name); fails++;
        } else if (g_hash[k] != h[2]) {
            printf("FAIL %s %s: differs from the golden (%016llx, golden %016llx)\n", TESTS[i].name, md, (unsigned long long)h[2], (unsigned long long)g_hash[k]); fails++;
        } else printf("PASS %s %s (3 kernels equal) %s\n", TESTS[i].name, md, g_log);
    }
    if (counts) fclose(counts);
    if (scounts) fclose(scounts);
    if (g_gold_full && !fails) fails = 1;      /* a golden table that could not hold every line fails the run */
    if (update) save_hashes(hashes);
    if (skipped) printf("%d test(s), %d failed, %d skipped\n", ran, fails, skipped);
    else printf("%d test(s), %d failed\n", ran, fails);
    fflush(stdout);
    return fails;
}
