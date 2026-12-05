/* s1b_tests.inc - the ready styles (plans/s1-styles-tools.md 1.4, gate 1.5.2): each loads, saves back to its own
   text, keeps clear of teal and red text, passes the contrast gate (tools/gystyler/gys_contrast.h), and has its
   goldens: the v1 widget scene, the every-control sheet (s1_all_body) and a stacked tile scene. Included into
   gytest.c after s1_tests.inc (s1_all_body), v1_tests.inc (v_scene, t_scene) and speed_tests.inc. */

#ifndef GUICY_NO_STYLES
#include "../tools/gystyler/gys_contrast.h"

static const char *const s1b_key[GY_STYLE_COUNT] = { "dark", "light", "contrast", "amber", "paper" };
/* --old-theme: the ready styles are built on the theme a context starts with, so only the pictures are checked */
#define S1B_NOT_OLD() do { if (gy__test_theme) { LOG("not checked under --old-theme; "); return open_at(64, 64) && (gy_begin(), gy_end(), 1); } } while (0)
static double s1b_text_limit(int s) { return s == GY_STYLE_CONTRAST ? 7.0 : 4.5; }

/* dark is today's theme, unchanged (no overrides): the pairs it misses are listed here, with why, and nowhere else */
static int s1b_known_miss(int s, const char *row) {
    /* dark is the look with no style: its tab texts stay as today (text_dim for a shown tab without focus,
       text_off for hidden tabs, 2.38:1 on card), so the gate lists them as known, never as misses */
    return s == GY_STYLE_DARK && (!strcmp(row, "tab text, hidden") || !strcmp(row, "tab text, hidden, hot")
                                  || !strcmp(row, "tab text, shown, no focus"));
}

/* every ready style loads, saves back to exactly its own text, and is small; dark is the look with no style */
static int t_s1b_ready(void) {
    static char buf[8192];
    uint64_t plain, h;
    int s, n;
    S1B_NOT_OLD();
    if (!v_open()) return 0;
    gy_input_mouse(-100, -100); frames(v_scene, 2);
    plain = frame_hash();
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        const char *t = gy_style_ready_text(s);
        CHECK(gy_style_ready(s), "%s did not load: %s", gy_style_ready_name(s), gy_last_error());
        n = gy_style_save_mem(buf, (int)sizeof buf);
        CHECK(n == (int)strlen(t) && !strcmp(buf, t), "%s: the saved text is not the built-in text (gystyler's form): %.200s", gy_style_ready_name(s), buf);
        CHECK(n <= 2048, "%s is %d bytes (2 KB at most)", gy_style_ready_name(s), n);
        CHECK(gy_style_save_mem(buf, 8) == -1 && buf[0] == 0, "a save into 8 bytes did not say -1");
        frames(v_scene, 2);
        h = frame_hash();
        CHECK((h == plain) == (s == GY_STYLE_DARK), "%s: %s", gy_style_ready_name(s), s == GY_STYLE_DARK ? "differs from the look with no style" : "looks the same as no style");
        LOG("%s %d bytes; ", s1b_key[s], n);
    }
    CHECK(gy_style_ready(GY_STYLE_AMBER) && (!strcmp(gy__c.face0, "Cascadia Mono") || !strcmp(gy__c.face0, "Consolas")), "amber's face is '%s'", gy__c.face0);
    LOG("amber's face %s; ", gy__c.face0);
    CHECK(gy_style_ready(GY_STYLE_DARK) && gy__c.face0[0] == 0, "dark after amber kept the face '%s'", gy__c.face0);
    frames(v_scene, 2);
    CHECK(frame_hash() == plain, "dark after amber is not the look with no style");
    CHECK(!memcmp(gy_theme_get(), gy__theme_builtin(), sizeof(gy_theme)), "dark is not the built-in theme");
    CHECK(!gy_style_ready(GY_STYLE_COUNT) && !gy_style_ready(-1), "an unknown style loaded");
    CHECK(!strcmp(gy_style_ready_name(GY_STYLE_PAPER), "Paper") && !gy_style_ready_name(99)[0] && !gy_style_ready_text(-1)[0], "the names");
    return 1;
}

/* no teal anywhere and no red text: hue in degrees of a straight colour, -1 when it is grey */
static double s1b_hue(gy_color c, double *sat) {
    double r = (double)((c >> 16) & 255) / 255, g = (double)((c >> 8) & 255) / 255, b = (double)(c & 255) / 255;
    double mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn, h;
    *sat = mx > 0 ? d / mx : 0;
    if (d < 1e-9) return -1;
    h = mx == r ? 60 * fmod((g - b) / d, 6) : mx == g ? 60 * ((b - r) / d + 2) : 60 * ((r - g) / d + 4);
    return h < 0 ? h + 360 : h;
}
static int s1b_teal(gy_color c) { double s, h = s1b_hue(c, &s); return h >= 160 && h <= 200 && s > 0.25; }
static int s1b_red(gy_color c) { double s, h = s1b_hue(c, &s); return ((h >= 0 && h < 20) || h > 340) && s > 0.35 && ((c >> 16) & 255) > 120; }
static int t_s1b_colours(void) {
    static const int textish[] = { GY_COL_TEXT, GY_COL_TEXT_DIM, GY_COL_TEXT_OFF, GY_COL_HEADING, GY_COL_ACCENT_TEXT, GY_COL_GOOD, GY_COL_WARN, GY_COL_BAD };
    int s, i, c, p, n = 0;
    S1B_NOT_OLD();
    if (!v_open()) return 0;
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        const gy_color *tc;
        CHECK(gy_style_ready(s), "%s did not load", gy_style_ready_name(s));
        tc = &gy_theme_get()->bg;
        for (i = 0; i < GY_COL_COUNT; i++, n++) CHECK(!s1b_teal(tc[i]), "%s: theme colour %d is teal (%08x)", gy_style_ready_name(s), i, (unsigned)tc[i]);
        for (i = 0; i < (int)(sizeof textish / sizeof textish[0]); i++) CHECK(!s1b_red(tc[textish[i]]), "%s: text colour %d is red (%08x)", gy_style_ready_name(s), textish[i], (unsigned)tc[textish[i]]);
        for (c = 0; c < GY_CTL_COUNT; c++) for (p = 0; p < GY_PROP_COUNT; p++) {
            uint32_t v;
            if (p >= GY_PROP_BORDER_W && p != GY_PROP_ON) continue;
            if (!gy_style_get(c, p, &v)) continue;
            n++;
            CHECK(!s1b_teal(gy_premul(v)), "%s: control %d prop %d is teal (%08x)", gy_style_ready_name(s), c, p, (unsigned)v);
            CHECK(p < GY_PROP_TEXT(0) || p > GY_PROP_TEXT(GY_STATE_FOCUS) || !s1b_red(gy_premul(v)), "%s: control %d text %d is red", gy_style_ready_name(s), c, p);
        }
    }
    LOG("%d colours checked: no teal, no red text; ", n);
    return 1;
}

/* the contrast gate: every pair of every ready style at its limit; the list goes to work\contrast_gate.txt */
static int t_s1b_contrast_gate(void) {
    char path[MAX_PATH];
    FILE *f;
    int s, i, miss = 0;
    S1B_NOT_OLD();
    snprintf(path, sizeof path, "%s\\work\\contrast_gate.txt", g_root);
    f = fopen(path, "w");
    if (!v_open()) { if (f) fclose(f); return 0; }
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        double lim = s1b_text_limit(s), wq = 1e9;
        int worst = -1, nrow = 0;
        gyc_result wr = { 0, 0, 0, 0, 0 };
        CHECK(gy_style_ready(s), "%s did not load", gy_style_ready_name(s));
        if (f) fprintf(f, "%s (text %.1f:1, edges and marks 3:1)\n", gy_style_ready_name(s), lim);
        for (i = 0; i < GYC_NROWS; i++) {
            gyc_result r = gyc_check(i, lim);
            int known = !r.pass && s1b_known_miss(s, gyc_rows[i].name);
            nrow++;
            if (f) fprintf(f, "  %-5s %-28s %6.2f:1  #%06X on #%06X%s\n", r.limit <= 0 ? "info" : r.pass ? "pass" : known ? "known" : "MISS",
                           gyc_rows[i].name, r.ratio, (unsigned)(r.fg & 0xFFFFFF), (unsigned)(r.bg & 0xFFFFFF),
                           r.limit <= 0 ? " (disabled: no limit)" : known ? " (today's dark look, kept as it is)" : "");
            if (r.limit <= 0) continue;
            if (!r.pass && !known) { miss++; LOG("%s: %s is %.2f:1 (needs %.1f); ", gy_style_ready_name(s), gyc_rows[i].name, r.ratio, r.limit); }
            if (!known && r.ratio / r.limit < wq) { wq = r.ratio / r.limit; worst = i; wr = r; }
        }
        if (worst >= 0) LOG("%s: %d pairs, the weakest %s %.2f:1 (limit %.1f); ", s1b_key[s], nrow, gyc_rows[worst].name, wr.ratio, wr.limit);
    }
    if (f) fclose(f);
    CHECK(!miss, "%d pair(s) under the limit (work\\contrast_gate.txt)", miss);
    return 1;
}

/* the texts each style really draws in the three golden scenes, against the opaque colour under each: at the
   text limit, except disabled text (the theme's text_off or a style's off text) */
static int s1b_scan(int s, const char *scene, int *count) {
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    double lim = s1b_text_limit(s);
    uint32_t off_style = 0;
    gy_color off_theme = gy_theme_get()->text_off;
    int has_off = gy_style_get(GY_CTL_DEFAULT, GY_PROP_TEXT(GY_STATE_OFF), &off_style);
    for (i = 0; i < n; i++) {
        gy_color bg = gy_test_text_bg(i);
        double c;
        if (t[i].fg == off_theme || (has_off && t[i].fg == gy_premul(off_style))) continue;
        c = gyc_ratio(gyc_over(t[i].fg, bg), bg);
        (*count)++;
        CHECK(c + 1e-9 >= lim, "%s, %s: \"%s\" is %.2f:1 (%08x on %08x)", gy_style_ready_name(s), scene, t[i].s, c, (unsigned)t[i].fg, (unsigned)bg);
    }
    return 1;
}
static int s1b_stack_scene(int s);
static int t_s1b_texts_drawn(void) {
    int s, count = 0;
    S1B_NOT_OLD();
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        if (!v_open()) return 0;
        gy_style_ready(s);
        gy_input_mouse(-100, -100); frames(v_scene, 2);
        if (!s1b_scan(s, "widgets", &count)) return 0;
        gy_shutdown();
        if (!open_at(420, 720)) return 0;
        gy_style_ready(s);
        gy_input_mouse(-100, -100); frames(s1_all_scene, 2);
        if (!s1b_scan(s, "every control", &count)) return 0;
        gy_shutdown();
        if (!s1b_stack_scene(s)) return 0;
        if (!s1b_scan(s, "tiles", &count)) return 0;
        gy_shutdown();
    }
    LOG("%d drawn texts at their limit; ", count);
    return open_at(64, 64) && (gy_begin(), gy_end(), 1);
}

/* the goldens: per style, the v1 widget scene, the every-control sheet, and a tile stack (tabs, titles) */
static int s1b_widgets(int s) { if (!v_open()) return 0; CHECK(gy_style_ready(s), "%s", gy_last_error()); gy_input_mouse(-100, -100); frames(v_scene, 2); return 1; }
static int s1b_sheet(int s) { if (!open_at(420, 720)) return 0; CHECK(gy_style_ready(s), "%s", gy_last_error()); gy_input_mouse(-100, -100); frames(s1_all_scene, 2); return 1; }
static int s1b_stack_scene(int s) {          /* sd_set_tstack's stack, with the style */
    if (!tiles_open(720, 460)) return 0;
    CHECK(gy_style_ready(s), "%s", gy_last_error());
    frames(t_scene, 2);
    gy_input_mouse(30, 245); t_scene(); gy_input_button(0, 1); t_scene();
    gy_input_mouse(90, 113); t_scene(); gy_input_mouse(90, 115); t_scene(); gy_input_button(0, 0); t_scene();
    gy_input_mouse(-100, -100); frames(t_scene, 2);
    return 1;
}
#define S1B_GOLD(k, S) \
    static int t_s1b_##k##_widgets(void) { return s1b_widgets(S); } \
    static int t_s1b_##k##_sheet(void) { return s1b_sheet(S); } \
    static int t_s1b_##k##_tiles(void) { return s1b_stack_scene(S); }
S1B_GOLD(dark, GY_STYLE_DARK)
S1B_GOLD(light, GY_STYLE_LIGHT)
S1B_GOLD(contrast, GY_STYLE_CONTRAST)
S1B_GOLD(amber, GY_STYLE_AMBER)
S1B_GOLD(paper, GY_STYLE_PAPER)
#undef S1B_GOLD
#endif
