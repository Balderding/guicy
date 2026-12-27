/* gys_cvd.h - colour-blind simulation for GUICy styles (new in 1.0). Machado, Oliveira and Fernandes 2009,
   "A physiologically-based model for simulation of color vision deficiency", severity 1.0 matrices, applied
   in linear sRGB. Protanopia (no L cones), deuteranopia (no M cones), tritanopia (no S cones).

   gycvd_sim(kind, c) gives what such a viewer sees. gycvd_pairs lists the theme colour pairs that carry
   meaning by hue (good / warn / bad, the accent against text and ground, ...); a pair "merges" when its
   colour difference (CIE76 delta E in Lab) is below GYCVD_MERGE under a simulation while it was not merged
   in normal vision, or when a text row of gys_contrast.h drops below its limit. Include after gys_contrast.h.
   Nothing in it keeps state. */
#ifndef GYS_CVD_H
#define GYS_CVD_H
#include <math.h>

enum { GYCVD_NONE, GYCVD_PROTAN, GYCVD_DEUTAN, GYCVD_TRITAN, GYCVD_COUNT };
static const char *const gycvd_name[GYCVD_COUNT] = { "none", "protan", "deutan", "tritan" };
#define GYCVD_MERGE 12.0     /* delta E under which two colours read as one */

static const double gycvd_m[GYCVD_COUNT][9] = {
    { 1, 0, 0, 0, 1, 0, 0, 0, 1 },
    { 0.152286, 1.052583, -0.204868, 0.114503, 0.786281, 0.099216, -0.003882, -0.048116, 1.051998 },
    { 0.367322, 0.860646, -0.227968, 0.280085, 0.672501, 0.047413, -0.011820, 0.042940, 0.968881 },
    { 1.255528, -0.076749, -0.178779, -0.078411, 0.930809, 0.147602, 0.004733, 0.691367, 0.303900 },
};
static double gycvd_lin(int v) { double x = v / 255.0; return x <= 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4); }
static int gycvd_enc(double x) {
    if (x <= 0) return 0;
    if (x >= 1) return 255;
    x = x <= 0.0031308 ? x * 12.92 : 1.055 * pow(x, 1 / 2.4) - 0.055;
    return (int)(x * 255 + 0.5);
}
/* an opaque 0xAARRGGBB as a viewer with kind sees it (alpha kept) */
static uint32_t gycvd_sim(int kind, uint32_t c) {
    const double *m;
    double r, g, b;
    if (kind <= GYCVD_NONE || kind >= GYCVD_COUNT) return c;
    m = gycvd_m[kind];
    r = gycvd_lin((int)(c >> 16 & 255)); g = gycvd_lin((int)(c >> 8 & 255)); b = gycvd_lin((int)(c & 255));
    return (c & 0xFF000000u) | (uint32_t)gycvd_enc(m[0] * r + m[1] * g + m[2] * b) << 16
         | (uint32_t)gycvd_enc(m[3] * r + m[4] * g + m[5] * b) << 8 | (uint32_t)gycvd_enc(m[6] * r + m[7] * g + m[8] * b);
}
static double gycvd_f(double t) { return t > 0.008856 ? cbrt(t) : 7.787 * t + 16.0 / 116; }
static void gycvd_lab(uint32_t c, double *L, double *a, double *b) {
    double r = gycvd_lin((int)(c >> 16 & 255)), g = gycvd_lin((int)(c >> 8 & 255)), bl = gycvd_lin((int)(c & 255));
    double x = (0.4124 * r + 0.3576 * g + 0.1805 * bl) / 0.95047, y = 0.2126 * r + 0.7152 * g + 0.0722 * bl,
           z = (0.0193 * r + 0.1192 * g + 0.9505 * bl) / 1.08883;
    double fx = gycvd_f(x), fy = gycvd_f(y), fz = gycvd_f(z);
    *L = 116 * fy - 16; *a = 500 * (fx - fy); *b = 200 * (fy - fz);
}
static double gycvd_de(uint32_t p, uint32_t q) {
    double l1, a1, b1, l2, a2, b2;
    gycvd_lab(p, &l1, &a1, &b1); gycvd_lab(q, &l2, &a2, &b2);
    return sqrt((l1 - l2) * (l1 - l2) + (a1 - a2) * (a1 - a2) + (b1 - b2) * (b1 - b2));
}

typedef struct gycvd_pair { const char *name; int a, b; } gycvd_pair;   /* two theme fields (GY_COL_*) */
static const gycvd_pair gycvd_pairs[] = {
    { "good vs bad", GY_COL_GOOD, GY_COL_BAD },       { "good vs warn", GY_COL_GOOD, GY_COL_WARN },
    { "warn vs bad", GY_COL_WARN, GY_COL_BAD },       { "accent vs text", GY_COL_ACCENT, GY_COL_TEXT },
    { "accent vs panel", GY_COL_ACCENT, GY_COL_PANEL }, { "accent vs button", GY_COL_ACCENT, GY_COL_BUTTON },
    { "accent vs border", GY_COL_ACCENT, GY_COL_BORDER }, { "heading vs text", GY_COL_HEADING, GY_COL_TEXT },
    { "good vs text", GY_COL_GOOD, GY_COL_TEXT },     { "bad vs text", GY_COL_BAD, GY_COL_TEXT },
    { "select vs field", GY_COL_SELECT, GY_COL_FIELD },
};
#define GYCVD_NPAIRS ((int)(sizeof gycvd_pairs / sizeof gycvd_pairs[0]))

static uint32_t gycvd_field(int f) { return (&gy_theme_get()->bg)[f] | 0xFF000000u; }
/* pair i under kind: its delta E; *merged 1 when it merges there but not in normal vision */
static double gycvd_pair_de(int kind, int i, int *merged) {
    uint32_t a = gycvd_field(gycvd_pairs[i].a), b = gycvd_field(gycvd_pairs[i].b);
    double d0 = gycvd_de(a, b), d = gycvd_de(gycvd_sim(kind, a), gycvd_sim(kind, b));
    if (merged) *merged = d < GYCVD_MERGE && d0 >= GYCVD_MERGE;
    return d;
}
/* text rows of gys_contrast.h that pass in normal vision but miss under kind: the count; each goes to fn */
static int gycvd_rows(int kind, double lim, void (*fn)(int row, double was, double now, void *u), void *u) {
    int s, n = 0;
    for (s = 0; s < GYC_NROWS; s++) {
        gyc_result r = gyc_check(s, lim);
        double now;
        if (r.limit <= 0 || !r.pass || gyc_rows[s].kind != GYC_TEXT) continue;
        now = gyc_ratio(gycvd_sim(kind, r.fg | 0xFF000000u), gycvd_sim(kind, r.bg | 0xFF000000u));
        if (now < r.limit) { n++; if (fn) fn(s, r.ratio, now, u); }
    }
    return n;
}
/* every flag under kind (pairs merged, text rows missed) */
static int gycvd_flags(int kind, double lim) {
    int i, m, n = 0;
    for (i = 0; i < GYCVD_NPAIRS; i++) { gycvd_pair_de(kind, i, &m); n += m; }
    return n + gycvd_rows(kind, lim, NULL, NULL);
}
#endif
