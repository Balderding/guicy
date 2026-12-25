/* gys_contrast.h - the contrast gate for GUICy styles: every text-on-base pair a style can draw, and every
   control's edge or fill against what is behind it, worked out from the theme and the style's overrides
   (public calls only: gy_theme_get, gy_style_get, gy_premul). gystyler shows its warnings with it, and the
   test host (tests/s1b_tests.inc) runs it on every ready style.

   The limits: text at 4.5:1 or better (7:1 for a high contrast style); a control's edge or its fill
   against the ground behind it, and the marks drawn on or in a control (a tick, a slider's fill, a
   progress bar), at 3:1 or better. Disabled text is listed but not held to a limit (inactive controls,
   as WCAG 1.4.3 says). A colour that is not opaque is laid over the ground under it first.

   Include it after guicy.h. Nothing in it keeps state. */
#ifndef GYS_CONTRAST_H
#define GYS_CONTRAST_H
#include <math.h>

enum { GYC_TEXT, GYC_MARK, GYC_EDGE, GYC_INFO };   /* what a row checks: text, a mark (3:1), an edge or fill (3:1), only shown */

typedef struct gyc_row {
    const char *name;
    int kind;
    int fc, fp, ff;        /* the front colour: control, prop (-1: the theme field alone), theme field (GY_COL_*) */
    int bc, bp, bf;        /* the base or the fill: the same; bf -1: nothing (transparent) */
    int under;             /* the theme field behind it (a base that is not opaque is laid over it) */
} gyc_row;

#define GYC_TX(st) GY_PROP_TEXT(GY_STATE_##st)
#define GYC_BS(st) GY_PROP_BASE(GY_STATE_##st)
#define GYC_BD(st) GY_PROP_BORDER(GY_STATE_##st)
#define GYC_C(n) GY_COL_##n
/* GYC_EDGE rows: front = the edge (border prop), base = the fill, under = the ground; the edge counts
   only while the control's border width is not 0 */
static const gyc_row gyc_rows[] = {
    /* plain text and the theme's text colours */
    { "text on panel",            GYC_TEXT, GY_CTL_DEFAULT, GYC_TX(NORMAL), GYC_C(TEXT),     -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "text on bg",               GYC_TEXT, GY_CTL_DEFAULT, GYC_TX(NORMAL), GYC_C(TEXT),     -1, -1, GYC_C(BG), GYC_C(BG) },
    { "dim text on panel",        GYC_TEXT, -1, -1, GYC_C(TEXT_DIM),                         -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "dim text on bg",           GYC_TEXT, -1, -1, GYC_C(TEXT_DIM),                         -1, -1, GYC_C(BG), GYC_C(BG) },
    { "dim text on card",         GYC_TEXT, -1, -1, GYC_C(TEXT_DIM),                         -1, -1, GYC_C(CARD), GYC_C(CARD) },
    { "heading on panel",         GYC_TEXT, -1, -1, GYC_C(HEADING),                          -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "heading on bg",            GYC_TEXT, -1, -1, GYC_C(HEADING),                          -1, -1, GYC_C(BG), GYC_C(BG) },
    { "good on panel",            GYC_TEXT, -1, -1, GYC_C(GOOD),                             -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "warn on panel",            GYC_TEXT, -1, -1, GYC_C(WARN),                             -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "bad on panel",             GYC_TEXT, -1, -1, GYC_C(BAD),                              -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "disabled text on panel",   GYC_INFO, GY_CTL_DEFAULT, GYC_TX(OFF), GYC_C(TEXT_OFF),    -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    /* buttons */
    { "button text",              GYC_TEXT, GY_CTL_BUTTON, GYC_TX(NORMAL), GYC_C(TEXT),      GY_CTL_BUTTON, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "button text, hot",         GYC_TEXT, GY_CTL_BUTTON, GYC_TX(HOT), GYC_C(TEXT),         GY_CTL_BUTTON, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(PANEL) },
    { "button text, down",        GYC_TEXT, GY_CTL_BUTTON, GYC_TX(DOWN), GYC_C(TEXT),        GY_CTL_BUTTON, GYC_BS(DOWN), GYC_C(BUTTON_DOWN), GYC_C(PANEL) },
    { "button text, disabled",    GYC_INFO, GY_CTL_BUTTON, GYC_TX(OFF), GYC_C(TEXT_OFF),     GY_CTL_BUTTON, GYC_BS(OFF), GYC_C(BUTTON), GYC_C(PANEL) },
    { "button arrow",             GYC_MARK, GY_CTL_BUTTON, GYC_TX(NORMAL), GYC_C(TEXT_DIM),  GY_CTL_BUTTON, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "button edge on panel",     GYC_EDGE, GY_CTL_BUTTON, GYC_BD(NORMAL), GYC_C(BORDER),    GY_CTL_BUTTON, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "button edge on bg",        GYC_EDGE, GY_CTL_BUTTON, GYC_BD(NORMAL), GYC_C(BORDER),    GY_CTL_BUTTON, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(BG) },
    { "button edge, hot",         GYC_EDGE, GY_CTL_BUTTON, GYC_BD(HOT), GYC_C(ACCENT),       GY_CTL_BUTTON, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(PANEL) },
    { "focus ring on panel",      GYC_MARK, GY_CTL_BUTTON, GYC_BD(FOCUS), GYC_C(ACCENT),     -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    /* the accent button */
    { "accent text",              GYC_TEXT, GY_CTL_ACCENT, GYC_TX(NORMAL), GYC_C(ACCENT_TEXT), GY_CTL_ACCENT, GYC_BS(NORMAL), GYC_C(ACCENT), GYC_C(PANEL) },
    { "accent text, hot",         GYC_TEXT, GY_CTL_ACCENT, GYC_TX(HOT), GYC_C(ACCENT_TEXT),  GY_CTL_ACCENT, GYC_BS(HOT), GYC_C(ACCENT_HOT), GYC_C(PANEL) },
    { "accent text, down",        GYC_TEXT, GY_CTL_ACCENT, GYC_TX(DOWN), GYC_C(ACCENT_TEXT), GY_CTL_ACCENT, GYC_BS(DOWN), GYC_C(ACCENT), GYC_C(PANEL) },
    { "accent edge on panel",     GYC_EDGE, GY_CTL_ACCENT, GYC_BD(NORMAL), GYC_C(BORDER),    GY_CTL_ACCENT, GYC_BS(NORMAL), GYC_C(ACCENT), GYC_C(PANEL) },
    /* toggles, switches, chips, selects */
    { "toggle text",              GYC_TEXT, GY_CTL_TOGGLE, GYC_TX(NORMAL), GYC_C(TEXT),      GY_CTL_TOGGLE, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "toggle text, hot",         GYC_TEXT, GY_CTL_TOGGLE, GYC_TX(HOT), GYC_C(TEXT),         GY_CTL_TOGGLE, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(PANEL) },
    { "toggle text, down",        GYC_TEXT, GY_CTL_TOGGLE, GYC_TX(DOWN), GYC_C(TEXT),        GY_CTL_TOGGLE, GYC_BS(DOWN), GYC_C(BUTTON_DOWN), GYC_C(PANEL) },
    { "toggle text, on",          GYC_TEXT, GY_CTL_TOGGLE, GYC_TX(DOWN), GYC_C(ACCENT_TEXT), GY_CTL_TOGGLE, GY_PROP_ON, GYC_C(ACCENT), GYC_C(PANEL) },
    { "toggle text, on and hot",  GYC_TEXT, GY_CTL_TOGGLE, GYC_TX(DOWN), GYC_C(ACCENT_TEXT), GY_CTL_TOGGLE, GY_PROP_ON, GYC_C(ACCENT_HOT), GYC_C(PANEL) },
    { "toggle edge on panel",     GYC_EDGE, GY_CTL_TOGGLE, GYC_BD(NORMAL), GYC_C(BORDER),    GY_CTL_TOGGLE, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "toggle on, fill on panel", GYC_MARK, GY_CTL_TOGGLE, GY_PROP_ON, GYC_C(ACCENT),        -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    /* check boxes and radios */
    { "check label",              GYC_TEXT, GY_CTL_CHECK, GYC_TX(NORMAL), GYC_C(TEXT),       -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "check label, hot",         GYC_TEXT, GY_CTL_CHECK, GYC_TX(HOT), GYC_C(TEXT),          -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "check box edge on panel",  GYC_EDGE, GY_CTL_CHECK, GYC_BD(NORMAL), GYC_C(BORDER),     GY_CTL_CHECK, GYC_BS(NORMAL), GYC_C(FIELD), GYC_C(PANEL) },
    { "check ticked on panel",    GYC_MARK, GY_CTL_CHECK, GY_PROP_ON, GYC_C(ACCENT),         -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "check tick on its box",    GYC_MARK, -1, -1, GYC_C(ACCENT_TEXT),                      GY_CTL_CHECK, GY_PROP_ON, GYC_C(ACCENT), GYC_C(PANEL) },
    /* sliders and progress */
    { "slider label",             GYC_TEXT, GY_CTL_SLIDER, GYC_TX(NORMAL), GYC_C(TEXT_DIM),  -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "slider value",             GYC_TEXT, GY_CTL_SLIDER, GYC_TX(NORMAL), GYC_C(TEXT),      -1, -1, GYC_C(PANEL), GYC_C(PANEL) },
    { "slider fill on track",     GYC_MARK, GY_CTL_SLIDER, GY_PROP_ON, GYC_C(ACCENT),        -1, -1, GYC_C(FIELD), GYC_C(PANEL) },
    { "slider knob on panel",     GYC_EDGE, GY_CTL_SLIDER, GYC_BD(NORMAL), GYC_C(BORDER),    GY_CTL_SLIDER, GYC_BS(NORMAL), GYC_C(TEXT), GYC_C(PANEL) },
    { "progress fill on track",   GYC_MARK, GY_CTL_PROGRESS, GY_PROP_ON, GYC_C(ACCENT),      GY_CTL_PROGRESS, GYC_BS(NORMAL), GYC_C(FIELD), GYC_C(PANEL) },
    /* combos */
    { "combo text",               GYC_TEXT, GY_CTL_COMBO, GYC_TX(NORMAL), GYC_C(TEXT),       GY_CTL_COMBO, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    { "combo text, hot",          GYC_TEXT, GY_CTL_COMBO, GYC_TX(HOT), GYC_C(TEXT),          GY_CTL_COMBO, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(PANEL) },
    { "combo edge on panel",      GYC_EDGE, GY_CTL_COMBO, GYC_BD(NORMAL), GYC_C(BORDER),     GY_CTL_COMBO, GYC_BS(NORMAL), GYC_C(BUTTON), GYC_C(PANEL) },
    /* edit fields */
    { "field text",               GYC_TEXT, GY_CTL_FIELD, GYC_TX(NORMAL), GYC_C(TEXT),       GY_CTL_FIELD, GYC_BS(NORMAL), GYC_C(FIELD), GYC_C(PANEL) },
    { "field text, hot",          GYC_TEXT, GY_CTL_FIELD, GYC_TX(HOT), GYC_C(TEXT),          GY_CTL_FIELD, GYC_BS(HOT), GYC_C(FIELD_HOT), GYC_C(PANEL) },
    { "field text, typing",       GYC_TEXT, GY_CTL_FIELD, GYC_TX(FOCUS), GYC_C(TEXT),        GY_CTL_FIELD, GYC_BS(FOCUS), GYC_C(FIELD_HOT), GYC_C(PANEL) },
    { "field hint",               GYC_TEXT, -1, -1, GYC_C(TEXT_DIM),                         GY_CTL_FIELD, GYC_BS(NORMAL), GYC_C(FIELD), GYC_C(PANEL) },
    { "field selected text",      GYC_TEXT, GY_CTL_FIELD, GYC_TX(FOCUS), GYC_C(TEXT),        -1, -1, GYC_C(SELECT), GYC_C(PANEL) },
    { "field edge on panel",      GYC_EDGE, GY_CTL_FIELD, GYC_BD(NORMAL), GYC_C(BORDER),     GY_CTL_FIELD, GYC_BS(NORMAL), GYC_C(FIELD), GYC_C(PANEL) },
    { "field edge, typing",       GYC_EDGE, GY_CTL_FIELD, GYC_BD(FOCUS), GYC_C(ACCENT),      GY_CTL_FIELD, GYC_BS(FOCUS), GYC_C(FIELD_HOT), GYC_C(PANEL) },
    /* lists, tables, trees */
    { "list text",                GYC_TEXT, GY_CTL_LIST, GYC_TX(NORMAL), GYC_C(TEXT),        GY_CTL_LIST, GYC_BS(NORMAL), GYC_C(PANEL), GYC_C(PANEL) },
    { "list text, hot row",       GYC_TEXT, GY_CTL_LIST, GYC_TX(HOT), GYC_C(TEXT),           GY_CTL_LIST, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(PANEL) },
    { "list text, selected row",  GYC_TEXT, GY_CTL_LIST, GYC_TX(DOWN), GYC_C(TEXT),          GY_CTL_LIST, GY_PROP_ON, GYC_C(SELECT), GYC_C(PANEL) },
    { "list header",              GYC_TEXT, GY_CTL_LIST, GYC_TX(NORMAL), GYC_C(TEXT_DIM),    -1, -1, GYC_C(CARD), GYC_C(CARD) },
    /* tab strips */
    { "tab text, shown",          GYC_TEXT, GY_CTL_TABS, GYC_TX(DOWN), GYC_C(TEXT),          GY_CTL_TABS, GY_PROP_ON, GYC_C(BUTTON), GYC_C(CARD) },
    { "tab text, shown, no focus", GYC_TEXT, GY_CTL_TABS, GYC_TX(DOWN), GYC_C(TEXT_DIM),     GY_CTL_TABS, GY_PROP_ON, GYC_C(BUTTON), GYC_C(CARD) },
    { "tab text, hidden",         GYC_TEXT, GY_CTL_TABS, GYC_TX(NORMAL), GYC_C(TEXT_OFF),    GY_CTL_TABS, GYC_BS(NORMAL), -1, GYC_C(CARD) },
    { "tab text, hidden, hot",    GYC_TEXT, GY_CTL_TABS, GYC_TX(HOT), GYC_C(TEXT_OFF),       GY_CTL_TABS, GYC_BS(HOT), -1, GYC_C(CARD) },
    /* menus */
    { "menu bar text",            GYC_TEXT, GY_CTL_MENU, GYC_TX(NORMAL), GYC_C(TEXT),        GY_CTL_MENU, GYC_BS(NORMAL), GYC_C(CARD), GYC_C(BG) },
    { "menu bar title, hot",      GYC_TEXT, GY_CTL_MENU, GYC_TX(HOT), GYC_C(TEXT),           GY_CTL_MENU, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(CARD) },
    { "menu bar title, open",     GYC_TEXT, GY_CTL_MENU, GYC_TX(DOWN), GYC_C(TEXT),          GY_CTL_MENU, GY_PROP_ON, GYC_C(SELECT), GYC_C(CARD) },
    { "menu row",                 GYC_TEXT, GY_CTL_MENU, GYC_TX(NORMAL), GYC_C(TEXT),        GY_CTL_MENU, GYC_BS(NORMAL), GYC_C(TIP), GYC_C(BG) },
    { "menu row, hot",            GYC_TEXT, GY_CTL_MENU, GYC_TX(HOT), GYC_C(TEXT),           GY_CTL_MENU, GYC_BS(HOT), GYC_C(BUTTON_HOT), GYC_C(TIP) },
    { "menu row, down",           GYC_TEXT, GY_CTL_MENU, GYC_TX(DOWN), GYC_C(TEXT),          GY_CTL_MENU, GYC_BS(DOWN), GYC_C(BUTTON_DOWN), GYC_C(TIP) },
    { "menu shortcut",            GYC_TEXT, -1, -1, GYC_C(TEXT_DIM),                         GY_CTL_MENU, GYC_BS(NORMAL), GYC_C(TIP), GYC_C(BG) },
    { "menu mark",                GYC_MARK, GY_CTL_MENU, GY_PROP_ON, GYC_C(ACCENT),          GY_CTL_MENU, GYC_BS(NORMAL), GYC_C(TIP), GYC_C(BG) },
    /* tips and popups */
    { "tip text",                 GYC_TEXT, GY_CTL_TIP, GYC_TX(NORMAL), GYC_C(TEXT),         GY_CTL_TIP, GYC_BS(NORMAL), GYC_C(TIP), GYC_C(BG) },
    { "tip edge on panel",        GYC_EDGE, GY_CTL_TIP, GYC_BD(NORMAL), GYC_C(BORDER),       GY_CTL_TIP, GYC_BS(NORMAL), GYC_C(TIP), GYC_C(PANEL) },
    /* tiles and windows */
    { "tile title",               GYC_TEXT, GY_CTL_TILE, GYC_TX(NORMAL), GYC_C(TEXT),        GY_CTL_TILE, GYC_BS(NORMAL), GYC_C(CARD), GYC_C(PANEL) },
    { "dialog title",             GYC_TEXT, GY_CTL_TILE, GYC_TX(NORMAL), GYC_C(HEADING),     GY_CTL_TILE, GYC_BS(NORMAL), GYC_C(CARD), GYC_C(PANEL) },
    { "tile edge on bg",          GYC_EDGE, GY_CTL_TILE, GYC_BD(NORMAL), GYC_C(BORDER),      -1, -1, GYC_C(PANEL), GYC_C(BG) },
    { "tile focus edge on bg",    GYC_MARK, GY_CTL_TILE, GYC_BD(FOCUS), GYC_C(ACCENT),       -1, -1, GYC_C(BG), GYC_C(BG) },
    /* docks and the error banner */
    { "dock text",                GYC_TEXT, GY_CTL_DEFAULT, GYC_TX(NORMAL), GYC_C(TEXT),     GY_CTL_STATUS, GYC_BS(NORMAL), GYC_C(CARD), GYC_C(BG) },
    { "error banner",             GYC_TEXT, -1, -1, GYC_C(WARN),                             GY_CTL_STATUS, GYC_BS(NORMAL), GYC_C(CARD), GYC_C(BG) },
};
#define GYC_NROWS ((int)(sizeof gyc_rows / sizeof gyc_rows[0]))

static gy_color gyc_theme_col(int f) { return f < 0 ? 0 : (&gy_theme_get()->bg)[f]; }
/* a colour as drawn now: the set override, else the theme field */
static gy_color gyc_col(int ctl, int prop, int fb) {
    uint32_t v;
    if (ctl >= 0 && prop >= 0 && gy_style_get(ctl, prop, &v)) return gy_premul(v);
    return gyc_theme_col(fb);
}
static gy_color gyc_over(gy_color top, gy_color under) {   /* premultiplied top over an opaque colour */
    uint32_t a = top >> 24, out = 0xFF000000u;
    int sh;
    for (sh = 0; sh < 24; sh += 8) {
        uint32_t t = (top >> sh) & 255, u = (under >> sh) & 255;
        out |= ((t + (u * (255 - a) + 127) / 255) & 255) << sh;
    }
    return out;
}
static double gyc_lum(gy_color c) {
    double ch[3];
    int i;
    for (i = 0; i < 3; i++) {
        double v = (double)((c >> (16 - 8 * i)) & 255) / 255.0;
        ch[i] = v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
    }
    return 0.2126 * ch[0] + 0.7152 * ch[1] + 0.0722 * ch[2];
}
static double gyc_ratio(gy_color a, gy_color b) {
    double x = gyc_lum(a), y = gyc_lum(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

typedef struct gyc_result {
    double ratio;          /* the row's contrast (an edge row: the better of edge and fill) */
    double limit;          /* 0 for an info row */
    gy_color fg, bg;       /* the two colours compared (opaque) */
    int pass;
} gyc_result;

/* one row with the current theme and style; text_limit is 4.5 or 7 */
static gyc_result gyc_check(int i, double text_limit) {
    const gyc_row *r = &gyc_rows[i];
    gyc_result o;
    gy_color under = gyc_theme_col(r->under) | 0xFF000000u;
    gy_color base = gyc_col(r->bc, r->bp, r->bf), front = gyc_col(r->fc, r->fp, r->ff);
    if ((base >> 24) != 255) base = gyc_over(base, under);
    if (r->kind == GYC_EDGE) {             /* the edge (when it has a width) or the fill, against the ground */
        uint32_t w = 1;
        double e = 0, f;
        if (gy_style_get(r->fc, GY_PROP_BORDER_W, &w) == 0) w = 1;
        front = gyc_over(front, under);
        if (w > 0 && (gyc_col(r->fc, r->fp, r->ff) >> 24)) e = gyc_ratio(front, under);
        f = gyc_ratio(base, under);
        o.ratio = e > f ? e : f;
        o.fg = e > f ? front : base; o.bg = under;
        o.limit = 3.0;
    } else {
        front = gyc_over(front, base);
        o.ratio = gyc_ratio(front, base);
        o.fg = front; o.bg = base;
        o.limit = r->kind == GYC_TEXT ? text_limit : r->kind == GYC_MARK ? 3.0 : 0;
    }
    o.pass = o.ratio + 1e-9 >= o.limit;
    return o;
}
/* every row: the number that miss their limit; *worst (when not NULL) the row with the lowest ratio over
   its limit among the limited rows */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))   /* the tests include this file but count the rows themselves */
#endif
static int gyc_check_all(double text_limit, int *worst) {
    int i, miss = 0, w = -1;
    double wq = 1e9;
    for (i = 0; i < GYC_NROWS; i++) {
        gyc_result r = gyc_check(i, text_limit);
        if (r.limit <= 0) continue;
        if (!r.pass) miss++;
        if (r.ratio / r.limit < wq) { wq = r.ratio / r.limit; w = i; }
    }
    if (worst) *worst = w;
    return miss;
}

/* --- fixes: the smallest change of lightness that makes a row pass ------------------------------------
   Only the front colour moves (the text, the mark, the edge), along its own lightness: its hue and
   saturation stay, so a fix keeps the style's palette. The house rule stands over that: a colour in the red
   or teal hues is never suggested; such a front is fixed as a grey of the same lightness instead. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static void gyc_hsl(gy_color c, double *h, double *s, double *l) {
    double r = ((c >> 16) & 255) / 255.0, g = ((c >> 8) & 255) / 255.0, b = (c & 255) / 255.0;
    double mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
    *l = (mx + mn) / 2;
    *s = d == 0 ? 0 : d / (1 - fabs(2 * *l - 1));
    if (d == 0) *h = 0;
    else if (mx == r) *h = 60 * fmod((g - b) / d + 6, 6);
    else if (mx == g) *h = 60 * ((b - r) / d + 2);
    else *h = 60 * ((r - g) / d + 4);
}
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static gy_color gyc_from_hsl(double h, double s, double l) {
    double c = (1 - fabs(2 * l - 1)) * s, x = c * (1 - fabs(fmod(h / 60, 2) - 1)), m = l - c / 2, r, g, b;
    int k = (int)(h / 60) % 6;
    r = k == 0 || k == 5 ? c : k == 1 || k == 4 ? x : 0;
    g = k == 1 || k == 2 ? c : k == 0 || k == 3 ? x : 0;
    b = k == 3 || k == 4 ? c : k == 2 || k == 5 ? x : 0;
    return 0xFF000000u | (uint32_t)((r + m) * 255 + 0.5) << 16 | (uint32_t)((g + m) * 255 + 0.5) << 8 | (uint32_t)((b + m) * 255 + 0.5);
}
/* the house palette: no red (hue under 20 or over 340) and no teal (160 to 200), unless nearly grey */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int gyc_house_ok(gy_color c) {
    double h, s, l;
    gyc_hsl(c, &h, &s, &l);
    if (s < 0.2 || l < 0.08 || l > 0.95) return 1;
    return !(h < 20 || h > 340 || (h >= 160 && h <= 200));
}
/* row i's ratio with front f (opaque) in place of its front colour */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static double gyc_ratio_with(int i, gy_color f) {
    const gyc_row *r = &gyc_rows[i];
    gy_color under = gyc_theme_col(r->under) | 0xFF000000u, base = gyc_col(r->bc, r->bp, r->bf);
    if ((base >> 24) != 255) base = gyc_over(base, under);
    if (r->kind == GYC_EDGE) { double e = gyc_ratio(f, under), b = gyc_ratio(base, under); return e > b ? e : b; }
    return gyc_ratio(f, base);
}
/* row j's front is the colour a fix of row i changes: the same control prop, or the same theme field where it
   falls back to it */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int gyc_shares(int j, int i) {
    const gyc_row *a = &gyc_rows[i], *b = &gyc_rows[j];
    if (a->fc >= 0 && a->fp >= 0) return b->fc == a->fc && b->fp == a->fp;
    return b->ff == a->ff && (b->fc < 0 || b->fp < 0 || !gy_style_get(b->fc, b->fp, NULL));
}
/* front c for row i breaks no other row that passes now and draws the same colour (else two fixes would undo each
   other: a toggle's down text is on its held fill and on its accent "on" fill) */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int gyc_keeps(int i, gy_color c, double text_limit) {
    int j;
    for (j = 0; j < GYC_NROWS; j++) {
        gyc_result r;
        if (j == i || !gyc_shares(j, i)) continue;
        r = gyc_check(j, text_limit);
        if (r.limit > 0 && r.pass && gyc_ratio_with(j, c) + 1e-9 < r.limit) return 0;
    }
    return 1;
}
/* a fix for row i: 1 and *out (opaque) when the row misses and some lightness of its front passes (the nearest
   one to the colour now); 0 for a row that passes, an info row, or an edge with no width */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int gyc_fix(int i, double text_limit, gy_color *out) {
    const gyc_row *r = &gyc_rows[i];
    gyc_result now = gyc_check(i, text_limit);
    gy_color front = gyc_col(r->fc, r->fp, r->ff);
    double h, s, l, dir;
    int k;
    if (now.limit <= 0 || now.pass) return 0;
    if (r->kind == GYC_EDGE) { uint32_t w = 1; if (gy_style_get(r->fc, GY_PROP_BORDER_W, &w) && w == 0) return 0; }
    if ((front >> 24) != 255) front = gyc_over(front, gyc_theme_col(r->under) | 0xFF000000u);
    gyc_hsl(front, &h, &s, &l);
    if (!gyc_house_ok(front)) s = 0;           /* a red or teal front: fixed as a grey */
    dir = gyc_lum(front) >= gyc_lum(now.bg) ? 1 : -1;   /* a front lighter than its ground goes lighter first */
    for (k = 1; k <= 100; k++) {               /* 1% steps: the nearest lightness that passes */
        int side;
        for (side = 0; side < 2; side++) {
            double nl = l + (side ? -dir : dir) * k / 100.0;
            gy_color c;
            if (nl < 0 || nl > 1) continue;
            c = gyc_from_hsl(h, s, nl);
            if (gyc_ratio_with(i, c) + 1e-9 >= now.limit && gyc_house_ok(c) && gyc_keeps(i, c, text_limit)) { *out = c; return 1; }
        }
    }
    return 0;
}
#endif
