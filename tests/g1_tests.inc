/* g1_tests.inc - the G1 rows (plans/g1.md 4), only in gytest_gpu.exe (GUICY_GPU).

   The pixel rule: a pixel whose last write was opaque and full (or a full-coverage translucent write
   over such a pixel: blending is checked exact on each device) is "exact" and must be byte-equal; a
   pixel whose last coverage write was partial, or a smooth image, is "fuzzy" and may be 1 level off
   per channel. Every compare prints a histogram. The GPU tests run their work once (the AVX2 pass)
   and end on the same small CPU frame in every pass, so the harness's three-kernel check holds. */

typedef struct { long exact, fuzzy, ex_diff, fz0, fz1, fz2, multi; int worst_x, worst_y; } g1_hist;
static g1_hist g1_total;                       /* --gpu / --warp: over every test */

static void g1_hist_add(g1_hist *a, const g1_hist *b) {
    a->exact += b->exact; a->fuzzy += b->fuzzy; a->ex_diff += b->ex_diff; a->fz0 += b->fz0; a->fz1 += b->fz1; a->fz2 += b->fz2; a->multi += b->multi;
}

/* the CPU's coverages of a box pixel at the CPU's points (gy__draw_box_cpu's regions) */
static void g1_box_cov(const gy__inst *in, int x, int y, uint32_t *co, uint32_t *ci) {
    float cx = (float)(in->x0 + in->x1) * 0.5f, cy = (float)(in->y0 + in->y1) * 0.5f;
    float hx = (float)(in->x1 - in->x0) * 0.5f, hy = (float)(in->y1 - in->y0) * 0.5f, px, py;
    int band = (int)(gy__maxf(in->radius, in->border) + 1.0f), cw = (int)(in->radius + in->border) + 3, corner, middle;
    if (2 * cw >= in->x1 - in->x0) cw = in->x1 - in->x0;
    corner = x < in->x0 + cw || x >= in->x1 - cw;
    middle = y >= in->y0 + band && y < in->y1 - band;
    if (middle && !corner) { *co = 255; *ci = in->border > 0 ? 255 : 0; return; }
    px = corner ? (float)x + 0.5f : cx; py = middle ? cy : (float)y + 0.5f;
    *co = gy__box_cov(px, py, cx, cy, hx, hy, in->radius);
    *ci = in->border > 0 ? gy__box_cov(px, py, cx, cy, hx - in->border, hy - in->border, gy__maxf(in->radius - in->border, 0)) : 0;
}
/* what one instance's write is at (x, y): -1 none, 0 full coverage (alpha out in *a), 1 partial */
static int g1_write(const gy__inst *in, int x, int y, uint32_t *a) {
    uint32_t cov = 255, col = in->col0;
    if (in->kind == GY__K_BOX) {
        uint32_t co, ci;
        if (in->radius <= 0 && in->border <= 0) { *a = col >> 24; return col ? 0 : -1; }
        g1_box_cov(in, x, y, &co, &ci);
        if (!co) return -1;
        if (co == 255 && in->border <= 0) { *a = col >> 24; return 0; }
        if (co == 255 && (ci == 0 || ci == 255)) { col = ci ? in->col0 : in->col1; *a = col >> 24; return 0; }
        return 1;
    }
    if (in->kind == GY__K_GLYPH) cov = gy__c.pages[in->page][(size_t)(in->v + y - in->y0) * GY__ATLAS + in->u + (x - in->x0)];
    else if (in->kind == GY__K_MASK) cov = gy__c.masks[in->u].cov[(size_t)(y - in->y0) * gy__c.masks[in->u].w + (x - in->x0)];
    else if (in->kind == GY__K_LINE) {
        float ax = in->border, ay = in->soft, bx = gy__bitsf(in->a), by = gy__bitsf(in->b), hw = in->radius, R = hw + 0.5f, d2, c;
        d2 = gy__seg_dist2((float)x + 0.5f, (float)y + 0.5f, ax, ay, bx, by);
        if (!(d2 < R * R)) return -1;
        c = gy__clampf(hw + 0.5f - gy__sqrtf(d2), 0, 1);
        if (!(c > 0)) return -1;
        cov = (uint32_t)(c * 255.0f + 0.5f);
    } else if (in->kind == GY__K_IMAGE) {
        const gy__image *im = &gy__c.img[in->a < GY__IMAGES ? in->a : 0];
        int dw = in->x1 - in->x0, dh = in->y1 - in->y0;
        if (!im->px || dw <= 0 || dh <= 0) return -1;
        if (in->c & 1) return 1;               /* smooth: weights, fuzzy */
        col = im->px[(size_t)(((int64_t)(y - in->y0) * 2 + 1) * im->h / (2 * dh)) * im->w + (size_t)(((int64_t)(x - in->x0) * 2 + 1) * im->w / (2 * dw))];
        *a = col >> 24;
        return col ? 0 : -1;
    } else return -1;
    if (!cov || !col) return -1;
    if (cov < 255) return 1;
    *a = col >> 24;
    return 0;
}
/* the class of every pixel of the finished frame: bit 0 fuzzy, bits 1.. the count of partial writes */
static unsigned char *g1_mask(void) {
    int w = gy__c.w, h = gy__c.h, n = gy__c.ninst, i, k, L, cnt[GY__LAYERS + 1], x, y;
    unsigned char *cls = (unsigned char *)calloc((size_t)w * h, 1);
    int *ord = (int *)malloc(sizeof(int) * (size_t)(n + 1));
    if (!cls || !ord) { free(cls); free(ord); return NULL; }
    for (L = 0; L <= GY__LAYERS; L++) cnt[L] = 0;
    for (i = 0; i < n; i++) cnt[gy__mini((int)(gy__c.inst[i].c >> 24), GY__LAYERS - 1) + 1]++;
    for (L = 1; L <= GY__LAYERS; L++) cnt[L] += cnt[L - 1];
    for (i = 0; i < n; i++) ord[cnt[gy__mini((int)(gy__c.inst[i].c >> 24), GY__LAYERS - 1)]++] = i;
    for (k = 0; k < n; k++) {
        const gy__inst *in = &gy__c.inst[ord[k]];
        gy__ir cl = gy__c.clips[in->clip];
        int xs = gy__maxi(gy__maxi(in->x0, cl.x), 0), ys = gy__maxi(gy__maxi(in->y0, cl.y), 0);
        int xe = gy__mini(gy__mini(in->x1, cl.x + cl.w), w), ye = gy__mini(gy__mini(in->y1, cl.y + cl.h), h);
        for (y = ys; y < ye; y++)
            for (x = xs; x < xe; x++) {
                uint32_t a = 255;
                unsigned char *c = &cls[(size_t)y * w + x];
                int r = g1_write(in, x, y, &a);
                if (r < 0) continue;
                if (r == 1) *c = (unsigned char)(((*c >> 1) < 120 ? (*c | 1) + 2 : *c) | 1);
                else if (a == 255) *c = 0;     /* opaque and full: exact again */
            }
    }
    free(ord);
    return cls;
}
/* the pixel rule; 1 = holds */
static int g1_rule(const uint32_t *gpu, const uint32_t *cpu, const unsigned char *cls, int w, int h, g1_hist *hs) {
    long i, n = (long)w * h;
    memset(hs, 0, sizeof *hs); hs->worst_x = hs->worst_y = -1;
    for (i = 0; i < n; i++) {
        uint32_t a = gpu[i], b = cpu[i];
        int d = 0, ch;
        for (ch = 0; ch < 32; ch += 8) { int e = abs((int)((a >> ch) & 255) - (int)((b >> ch) & 255)); if (e > d) d = e; }
        if (!cls || !(cls[i] & 1)) { hs->exact++; if (d) { hs->ex_diff++; if (hs->worst_x < 0) { hs->worst_x = (int)(i % w); hs->worst_y = (int)(i / w); } } }
        else {
            hs->fuzzy++;
            if ((cls[i] >> 1) >= 2) hs->multi++;
            if (!d) hs->fz0++; else if (d == 1) hs->fz1++; else { hs->fz2++; if (hs->worst_x < 0) { hs->worst_x = (int)(i % w); hs->worst_y = (int)(i / w); } }
        }
    }
    return !hs->ex_diff && !hs->fz2;
}
/* which instances write pixel (x, y), last first: for a failure's report */
static void g1_who(int x, int y, const uint32_t *gpu, const uint32_t *cpu) {
    int k, n = 0;
    LOG("pixel %d,%d cpu %08x gpu %08x, written by:", x, y, cpu[y * gy__c.w + x], gpu[y * gy__c.w + x]);
    for (k = gy__c.ninst - 1; k >= 0 && n < 3; k--) {
        const gy__inst *in = &gy__c.inst[k];
        gy__ir cl = gy__c.clips[in->clip];
        uint32_t a;
        if (x < gy__maxi(in->x0, cl.x) || x >= gy__mini(in->x1, cl.x + cl.w) || y < gy__maxi(in->y0, cl.y) || y >= gy__mini(in->y1, cl.y + cl.h)) continue;
        if (g1_write(in, x, y, &a) < 0) continue;
        LOG(" [#%d kind %d layer %u %d,%d-%d,%d col %08x/%08x r %g b %g s %g a %08x b %08x]", k, in->kind, in->c >> 24, in->x0, in->y0, in->x1, in->y1,
            in->col0, in->col1, (double)in->radius, (double)in->border, (double)in->soft, in->a, in->b);
        n++;
    }
    LOG("; ");
}
static void g1_hist_log(const char *what, const g1_hist *hs) {
    LOG("%s: exact %ld (%ld differ), fuzzy %ld (0 off %ld, 1 off %ld, 2+ off %ld; %ld with 2+ partial writes)", what,
        hs->exact, hs->ex_diff, hs->fuzzy, hs->fz0, hs->fz1, hs->fz2, hs->multi);
    if (hs->worst_x >= 0 && (hs->ex_diff || hs->fz2)) LOG(" first bad pixel %d,%d", hs->worst_x, hs->worst_y);
    LOG("; ");
}
/* the end of every GPU row: the same small CPU frame in every pass */
static int g1_done(int ok) {
    gy_shutdown();
    if (!frame_open(32, 32)) return 0;
    gy_begin(); gy_end();
    return ok;
}
#define G1_AVX2_ONLY() do { if (g_isa != GY_ISA_AVX2) return g1_done(1); } while (0)
static int g1_hw(void) {                       /* is there a hardware device here? (asked once) */
    static int known, have;
    if (!known) {
        gy_shutdown();
        known = 1;
        if (frame_open(16, 16)) have = gy_render_set(GY_RENDER_GPU) == GY_RENDER_GPU && gy__c.g1.state == GY__G1_READY;
        gy_shutdown();
    }
    return have;
}

/* a frame run under a renderer: the scene function, its pixels and its mask (CPU run) kept */
typedef void (*g1_scene_fn)(int step);
static uint32_t *g1_run(int render, g1_scene_fn fn, int steps, int w, int h, unsigned char **mask) {
    uint32_t *px;
    int i;
    gy_shutdown();
    if (!frame_open(w, h)) return NULL;
    gy_input_time(1000);
    if (render != GY_RENDER_CPU && gy_render_set(render) != render) { LOG("renderer %d refused: %s; ", render, gy_renderer_name()); return NULL; }
    for (i = 0; i < steps; i++) fn(i);
    px = (uint32_t *)malloc((size_t)w * h * 4);
    if (!px) return NULL;
    memcpy(px, gy_pixels(), (size_t)w * h * 4);
    if (mask) *mask = g1_mask();
    return px;
}
static int g1_compare_run(const char *what, g1_scene_fn fn, int steps, int w, int h, int render) {
    unsigned char *mask = NULL;
    uint32_t *cpu = g1_run(GY_RENDER_CPU, fn, steps, w, h, &mask), *gpu;
    g1_hist hs;
    int ok;
    if (!cpu || !mask) { free(cpu); free(mask); return 0; }
    gpu = g1_run(render, fn, steps, w, h, NULL);
    if (!gpu) { free(cpu); free(mask); return 0; }
    ok = g1_rule(gpu, cpu, mask, w, h, &hs);
    if (gy__c.g1.gpu_frames == 0) { LOG("%s: the GPU drew no frame; ", what); ok = 0; }
    g1_hist_log(what, &hs);
    free(cpu); free(gpu); free(mask);
    return ok;
}

/* --- g1_layout: one instance per kind with a distinct value in every field, inside the frame and
   at negative x0 / y0 (cut by the frame's edge and by a scrolled panel's clip) ---------------------- */
static int g1_img_a, g1_img_b;
static void g1_make_images(void) {
    static uint32_t a[24 * 16], b[40 * 30];
    int i;
    for (i = 0; i < 24 * 16; i++) a[i] = 0xFF000000u | (uint32_t)(i * 2654435761u >> 8);
    for (i = 0; i < 40 * 30; i++) { uint32_t al = (uint32_t)(i * 7) & 255; b[i] = al << 24 | ((uint32_t)(i * 40503u) & 0xFFFFFFu); }
    if (!g1_img_a || !gy__c.img[g1_img_a].px) g1_img_a = gy_image_make(24, 16, a, GY_FMT_BGRA_PM);
    if (!g1_img_b || !gy__c.img[g1_img_b].px) g1_img_b = gy_image_make(40, 30, b, GY_FMT_BGRA);
}
static const float g1_poly[] = { 10, 0, 40, 30, 25, 50, -5, 35 };
static void g1_kinds_at(float ox, float oy) {
    gy_canvas_box((gy_rect){ ox + 3, oy + 5, 57.25f, 41.5f }, 0xC0306090u, 0xFF80C040u, 9.25f, 2.75f);
    gy_canvas_line(ox + 2.5f, oy + 60, ox + 71, oy + 93.5f, 3.5f, 0xE0A0B0C0u);
    gy_canvas_text((int)ox + 4, (int)oy + 100, "Kinds gW@", 0xFFE0E0F0u);
    gy_canvas_image(g1_img_a, (gy_rect){ ox + 80, oy + 4, 61, 43 }, 0);
    gy_canvas_image(g1_img_b, (gy_rect){ ox + 80, oy + 52, 77, 51 }, 1);
    {   float p[8]; int i; for (i = 0; i < 8; i++) p[i] = g1_poly[i] + (i & 1 ? oy + 110 : ox + 90); gy_canvas_poly(p, 4, 0xB0A08020u); }
}
static void g1_layout_scene(int step) {
    (void)step;
    g1_make_images();
    gy_begin();
    g1_kinds_at(20, 10);                       /* inside */
    g1_kinds_at(-60, -70);                     /* past the frame's top-left: negative x0, y0 */
    gy_scroll_begin("g1scroll", 140);          /* a scrolled panel: content cut by its clip */
    gy_input_wheel(0);
    g1_kinds_at(150, -40);
    gy_scroll_end();
    gy_end();
}
static int t_g1_layout(void) {
    int ok;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    LOG("stride %d, offsets x0 %d u %d clip %d col0 %d radius %d a %d c %d (checked at compile time); ", GY__G1_INST_STRIDE,
        GY__G1_OFF_XY0, GY__G1_OFF_UV, GY__G1_OFF_CKP, GY__G1_OFF_COL0, GY__G1_OFF_RADIUS, GY__G1_OFF_A, GY__G1_OFF_C);
    g1_img_a = g1_img_b = 0;
    ok = g1_compare_run("layout", g1_layout_scene, 3, 360, 300, GY_RENDER_GPU);
    return g1_done(ok);
}

/* --- g1_classes: every kind where it must be exact ------------------------------------------------ */
static uint32_t g1_rng;
static uint32_t g1_rand(void) { g1_rng = g1_rng * 1664525u + 1013904223u; return g1_rng >> 8; }
static float g1_frand(float lo, float hi) { return lo + (hi - lo) * (float)(g1_rand() & 0xFFFF) / 65535.0f; }
static void g1_classes_scene(int step) {
    int i, r;
    float x, y;
    (void)step;
    g1_make_images();
    gy_begin();
    gy_canvas_rect((gy_rect){ 0, 0, 900, 700 }, 0xFF202428u, 0);
    for (r = 0; r <= 64; r += 4) {             /* radius 0..64, whole and quarter, borders 0..16 */
        x = 6 + (float)(r % 32) * 13.0f; y = 6 + (float)(r / 32) * 70;
        gy_canvas_box((gy_rect){ x, y, 46.5f + (float)(r & 3), 60 }, 0xFF5080C0u, 0xFFE0C060u, (float)r + 0.25f * (float)(r % 4), (float)(r % 17));
    }
    gy_canvas_box((gy_rect){ 440, 6, 50, 40 }, 0xFF40A060u, 0, 0.3f, 0);   /* an off-quarter radius */
    for (r = 1; r < 30; r += 4) gy_canvas_circle(500 + r * 6, 40, r, 0xFFC0C0C0u);   /* circles: narrow boxes */
    for (i = 0; i < 5; i++) {                  /* lines at 0, 1, 45, 89, 90 degrees (cos, sin) */
        static const float cs[5][2] = { { 1, 0 }, { 0.9998477f, 0.0174524f }, { 0.7071068f, 0.7071068f }, { 0.0174524f, 0.9998477f }, { 0, 1 } };
        gy_canvas_line(30 + (float)i * 60, 220, 30 + (float)i * 60 + 50 * cs[i][0], 220 + 50 * cs[i][1], 1.0f + (float)i, 0xFFF0E0D0u);
    }
    g1_rng = 12345;
    for (i = 0; i < 32; i++) {                 /* 32 random lines, half widths 0.5 .. 8 */
        float x0 = g1_frand(320, 880), y0 = g1_frand(160, 320);
        gy_canvas_line(x0, y0, x0 + g1_frand(-80, 80), y0 + g1_frand(-80, 80), g1_frand(1, 16), 0xFF000000u | (g1_rand() & 0xFFFFFF));
    }
    /* dot lines (zero length) at whole and half points, and lines of length 0.001 and 1 */
    gy_canvas_line(40, 300, 40, 300, 1, 0xFFFFFFFFu);
    gy_canvas_line(60.5f, 300.5f, 60.5f, 300.5f, 4, 0xFFFFFFFFu);
    gy_canvas_line(80, 300, 80, 300, 16, 0xFFFFFFFFu);
    gy_canvas_line(100, 300, 100.001f, 300, 2, 0xFFFFFFFFu);
    gy_canvas_line(120, 300, 121, 300, 3, 0xFFFFFFFFu);
    /* glyphs of 3 fonts */
    gy_canvas_text(10, 330, "The quick brown fox 0123", 0xFFFFFFFFu);
    gy_font(1); gy_canvas_text(10, 352, "Bold glyphs: WMQ", 0xFFE0E0A0u);
    gy_font(2); gy_canvas_text(10, 380, "Big", 0xFFA0E0E0u);
    gy_font(0);
    /* 4 masks */
    gy_canvas_poly(a1_star, 5, 0xFFC08040u);
    gy_canvas_ellipse(420, 400, 50, 30, 0xC060A0C0u, 0xFFF0F0F0u, 2, 0);
    gy_canvas_ellipse(540, 400, 40, 40, 0, 0xFFF08080u, 3, 7);
    gy_canvas_poly(a1_bow, 4, 0x90308830u);
    /* images nearest and smooth, up and down */
    gy_canvas_image(g1_img_a, (gy_rect){ 620, 340, 96, 64 }, 0);
    gy_canvas_image(g1_img_a, (gy_rect){ 720, 340, 13, 9 }, 0);
    gy_canvas_image(g1_img_b, (gy_rect){ 620, 410, 120, 90 }, 1);
    gy_canvas_image(g1_img_b, (gy_rect){ 750, 410, 21, 17 }, 1);
    /* a stack of 4 translucent layers over anti-aliased glyph and line edges */
    gy_canvas_text(30, 520, "Stacked over text", 0xFFFFFFFFu);
    gy_canvas_line(20, 560, 260, 530, 2.5f, 0xFFE0E040u);
    gy_canvas_box((gy_rect){ 20, 510, 240, 60 }, 0x28000000u, 0, 6, 0);
    gy_canvas_box((gy_rect){ 40, 515, 200, 50 }, 0x5A1A2A3Au, 0, 9.5f, 0);
    gy_canvas_box((gy_rect){ 60, 520, 160, 40 }, 0xA0603020u, 0, 0, 0);
    gy_canvas_box((gy_rect){ 80, 525, 120, 30 }, 0xDC102030u, 0xDC405060u, 4.25f, 2);
    /* 2,000 random instances from a fixed seed */
    g1_rng = 777;
    for (i = 0; i < 2000; i++) {
        float bx = g1_frand(300, 880), by = g1_frand(500, 690), bw = g1_frand(1, 60), bh = g1_frand(1, 40);
        uint32_t al = (g1_rand() & 1) ? 255u : (g1_rand() & 255), c = g1_rand();
        uint32_t col = al << 24 | gy__div255(((c >> 16) & 255) * al) << 16 | gy__div255(((c >> 8) & 255) * al) << 8 | gy__div255((c & 255) * al);
        switch (g1_rand() % 4) {
        case 0: gy_canvas_box((gy_rect){ bx, by, bw, bh }, col, (g1_rand() & 1) ? 0xFFFFFFFFu : 0, (float)(g1_rand() % 64) * 0.25f, (float)(g1_rand() % 3)); break;
        case 1: gy_canvas_line(bx, by, bx + bw, by + bh, g1_frand(0.5f, 6), col); break;
        case 2: gy_canvas_text((int)bx, (int)by, "ab", col); break;
        default: gy_canvas_image(g1_img_b, (gy_rect){ bx, by, bw + 2, bh + 2 }, (int)(g1_rand() & 1)); break;
        }
    }
    /* popups on layers 1 and 2 with nested clips */
    if (gy_popup_begin("g1pop", (gy_rect){ 600, 60, 200, 120 })) {
        gy_text("A popup line");
        gy_button("In a popup");
        gy_popup_end();
    }
    gy_end();
}
/* CPU only: gy__draw_box_cpu (cache on and off) against gy__box_px at every pixel centre */
static int g1_box_points_check(void) {
    int i, x, y, bad = 0;
    uint32_t *a = (uint32_t *)malloc(320 * 320 * 4), *b = (uint32_t *)malloc(320 * 320 * 4), *c = (uint32_t *)malloc(320 * 320 * 4);
    uint32_t *save = gy__c.px;
    int sw = gy__c.w, sh = gy__c.h;
    if (!a || !b || !c) return 0;
    g1_rng = 4242;
    gy__c.w = gy__c.h = 320;
    for (i = 0; i < 500 && bad < 3; i++) {
        gy__inst in;
        gy__ir clip = { 0, 0, 320, 320 };
        int k;
        memset(&in, 0, sizeof in);
        in.kind = GY__K_BOX;
        in.x0 = (int16_t)(g1_rand() % 20); in.y0 = (int16_t)(g1_rand() % 20);
        in.x1 = (int16_t)(in.x0 + 1 + g1_rand() % 300); in.y1 = (int16_t)(in.y0 + 1 + g1_rand() % 300);
        in.radius = (float)(g1_rand() % 257) * 0.25f; in.border = (float)(g1_rand() % 65) * 0.25f;
        in.col0 = (g1_rand() & 1) ? (0xFF000000u | g1_rand()) : 0x80402010u; in.col1 = (g1_rand() & 1) ? 0xFFFFFFFFu : 0x60303030u;
        for (k = 0; k < 320 * 320; k++) a[k] = b[k] = c[k] = 0xFF000000u | (uint32_t)(k * 2654435761u >> 8);
        gy__corner_off = 0; gy__c.px = a; gy__draw_box_cpu(&in, clip);
        gy__corner_off = 1; gy__c.px = b; gy__draw_box_cpu(&in, clip);
        gy__corner_off = 0;
        {   float cx = (float)(in.x0 + in.x1) * 0.5f, cy = (float)(in.y0 + in.y1) * 0.5f, hx = (float)(in.x1 - in.x0) * 0.5f, hy = (float)(in.y1 - in.y0) * 0.5f;
            for (y = in.y0; y < in.y1; y++)
                for (x = in.x0; x < in.x1; x++) {
                    uint32_t s = gy__box_px(&in, (float)x + 0.5f, (float)y + 0.5f, cx, cy, hx, hy);
                    if (in.radius <= 0 && in.border <= 0) s = in.col0;
                    c[y * 320 + x] = gy__over(c[y * 320 + x], s);
                }
        }
        for (k = 0; k < 320 * 320; k++)
            if (a[k] != b[k] || a[k] != c[k]) {
                LOG("CPU finding: box %d,%d-%d,%d r %.2f b %.2f differs at %d,%d (cache %08x, no cache %08x, per pixel %08x); ", in.x0, in.y0, in.x1, in.y1,
                    (double)in.radius, (double)in.border, k % 320, k / 320, a[k], b[k], c[k]);
                bad++; break;
            }
    }
    gy__c.px = save; gy__c.w = sw; gy__c.h = sh;
    free(a); free(b); free(c);
    if (!bad) LOG("CPU: 500 random boxes, cache on, cache off and per pixel byte-equal; ");
    return !bad;
}
static int t_g1_classes(void) {
    int ok;
    G1_AVX2_ONLY();
    gy_shutdown();
    if (!frame_open(64, 64)) return 0;
    ok = g1_box_points_check();
    if (!g1_hw()) { LOG("SKIP the GPU part (no hardware GPU); "); return g1_done(ok); }
    {   unsigned char *mask = NULL;
        uint32_t *cpu, *gpu;
        g1_hist hs;
        int i, dots_cpu = 0, dots_gpu = 0;
        gy_shutdown();
        cpu = g1_run(GY_RENDER_CPU, NULL, 0, 900, 700, NULL);
        gy_font_add("Segoe UI", 15, 1); gy_font_add("Georgia", 28, 0);
        g1_classes_scene(0); g1_classes_scene(1);
        memcpy(cpu, gy_pixels(), 900 * 700 * 4);
        mask = g1_mask();
        gy_shutdown();
        gpu = g1_run(GY_RENDER_GPU, NULL, 0, 900, 700, NULL);
        gy_font_add("Segoe UI", 15, 1); gy_font_add("Georgia", 28, 0);
        g1_classes_scene(0); g1_classes_scene(1);
        memcpy(gpu, gy_pixels(), 900 * 700 * 4);
        if (!g1_rule(gpu, cpu, mask, 900, 700, &hs)) { ok = 0; g1_who(hs.worst_x, hs.worst_y, gpu, cpu); }
        g1_hist_log("classes", &hs);
        for (i = 0; i < 3; i++) {              /* the dot lines draw nothing on either side */
            int cx = i == 0 ? 40 : i == 1 ? 60 : 80, x, y;
            for (y = 280; y < 320; y++) for (x = cx - 10; x < cx + 10; x++) {
                dots_cpu += cpu[y * 900 + x] != 0xFF202428u; dots_gpu += gpu[y * 900 + x] != cpu[y * 900 + x];
            }
        }
        LOG("dot lines: %d CPU pixels drawn, %d GPU pixels differ; ", dots_cpu, dots_gpu);
        if (dots_cpu || dots_gpu) ok = 0;
        free(cpu); free(gpu); free(mask);
    }
    return g1_done(ok);
}

/* --- g1_exact_kit: the kit against divss / sqrtss on 4,194,304 inputs, on hardware and WARP, and from
   a start 3 ULP off either way --------------------------------------------------------------------- */
static int t_g1_exact_kit(void) {
    int n = 4194304, ok = 1, dev, b;
    uint32_t *ab = (uint32_t *)malloc((size_t)n * 8), *gpu = (uint32_t *)malloc((size_t)n * 8), *cpu = (uint32_t *)malloc((size_t)n * 8);
    G1_AVX2_ONLY();
    if (!ab || !gpu || !cpu) return 0;
    gy__g1_kit_inputs(ab, n, 0x3C6EF372u);
    gy__g1_kit_cpu(ab, n, cpu);
    for (dev = 0; dev < 2; dev++) {
        gy_shutdown();
        if (!frame_open(16, 16)) return 0;
        gy__c.g1.selftest_bad = 9;             /* the kit itself: no start-up check (WARP's blending is refused by it) */
        if (gy_render_set(dev ? GY_RENDER_WARP : GY_RENDER_GPU) != (dev ? GY_RENDER_WARP : GY_RENDER_GPU)) {
            LOG("%s: SKIP (%s); ", dev ? "WARP" : "hardware", gy_renderer_name()); continue;
        }
        for (b = -3; b <= 3; b += 3) {
            long diff = 0, i;
            if (!gy__g1_kit_run(&gy__c.g1.d, ab, dev ? n / 4 : n, b, gpu)) { LOG("the kit pass failed; "); ok = 0; break; }
            for (i = 0; i < (long)(dev ? n / 4 : n) * 2; i++) diff += gpu[i] != cpu[i];
            LOG("%s start %+d ULP: %ld of %d results differ; ", dev ? "WARP" : "hardware", b, diff, (dev ? n / 4 : n) * 2);
            if (diff) ok = 0;
        }
    }
    free(ab); free(gpu); free(cpu);
    return g1_done(ok);
}

/* --- g1_selftest: the start-up check refuses a bad device ------------------------------------------ */
static char g1_lines[4096];
static void g1_log_cb(const char *line, void *u) { (void)u; strncat(g1_lines, line, sizeof g1_lines - strlen(g1_lines) - 2); strcat(g1_lines, "\n"); }
static int t_g1_selftest(void) {
    int ok = 1, r, bad, dev, warp_blend = 0;
    G1_AVX2_ONLY();
    for (dev = 0; dev < 2; dev++) {
        int want = dev ? GY_RENDER_WARP : GY_RENDER_GPU;
        if (!dev && !g1_hw()) { LOG("hardware: SKIP (no hardware GPU); "); continue; }
        for (bad = 0; bad <= 2; bad++) {
            gy_shutdown();
            g1_lines[0] = 0;
            gy_on_log(g1_log_cb, NULL);
            if (!frame_open(16, 16)) return 0;
            gy__c.g1.selftest_bad = bad;
            r = gy_render_set(want);
            gy_on_log(NULL, NULL);
            if (!bad) {
                LOG("%s: %s, kit %.1f ms + setup %.1f ms; ", dev ? "WARP" : "hardware", r == want ? "accepted" : "REFUSED", (double)gy__c.g1.d.selftest_ms, (double)gy__c.g1.d.setup_ms);
                if (dev && r != want && strstr(gy_renderer_name(), "blending does not round like GUICy's")) {
                    /* a finding, not a failure: WARP's blend unit is not round-to-nearest (e.g. 191 * 253 / 255 + 2 =
                       191.502 comes back 191); the start-up check refuses it, as the spec's rule says */
                    LOG("WARP refused by part 2 (%s): its blending is not GUICy's, so WARP is never used; ", gy_renderer_name());
                    warp_blend = 1;
                } else if (r != want) { LOG("(%s) ", gy_renderer_name()); ok = 0; }
            } else {
                const char *want_line = bad == 1 ? "outside what GUICy can correct" : warp_blend ? "blending does not round like GUICy's (" : "blending does not round like GUICy's (1 of";
                int said = strstr(g1_lines, want_line) != NULL;
                LOG("%s bad=%d: %s, line %s; ", dev ? "WARP" : "hardware", bad, r == GY_RENDER_CPU ? "refused" : "ACCEPTED", said ? "right" : "MISSING");
                if (r != GY_RENDER_CPU || !said) ok = 0;
            }
        }
    }
    {   /* the blend grid covers every (D, a) pair with the 4 source blocks, on the CPU side */
        static unsigned char seen[256][256];
        int x, y, n = 0;
        memset(seen, 0, sizeof seen);
        for (y = 0; y < 256; y++) for (x = 0; x < 1024; x++) seen[x & 255][y] |= (unsigned char)(1 << (x >> 8));
        for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) n += seen[x][y] == 15;
        LOG("blend grid: %d of 65536 (D, a) pairs with all 4 sources; ", n);
        if (n != 65536) ok = 0;
    }
    return g1_done(ok);
}

/* --- g1_shader_bytes: the arrays in guicy.h are shaders/guicy.hlsl ---------------------------------- */
static int t_g1_shader_bytes(void) {
    char cmd[MAX_PATH * 2];
    STARTUPINFOA si; PROCESS_INFORMATION pi; DWORD code = 99;
    G1_AVX2_ONLY();
    snprintf(cmd, sizeof cmd, "\"%s\\build\\gyshader.exe\" --check", g_root);
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    fflush(stdout);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) { LOG("could not run %s; ", cmd); return g1_done(0); }
    WaitForSingleObject(pi.hProcess, 60000); GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    LOG("gyshader --check exit %lu; ", code);
    return g1_done(code == 0);
}

/* --- g1_counts: the GPU draws as many frames as the CPU ---------------------------------------------- */
static int t_g1_counts(void) {
    uint64_t hs[10];
    int dirty[10], ok = 1, k;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    for (k = 0; k < 2; k++) {
        int fr[2], fd[2], gf = 0, r;
        for (r = 0; r < 2; r++) {
            gy__test_render = r ? GY_RENDER_GPU : GY_RENDER_CPU;
            gy_shutdown();
            if (k == 0) run_tiles(1, hs, dirty);
            else { if (!open_at(300, 200)) return 0; a1_dx = 0; a1_move_scene(); a1_move_scene(); a1_dx = 37.3f; a1_move_scene(); a1_move_scene(); }
            fr[r] = gy_get_stats().frames; fd[r] = gy_get_stats().frames_drawn; if (r) gf = gy_get_stats().gpu_frames;
        }
        gy__test_render = GY_RENDER_CPU;
        LOG("%s: frames %d/%d, drawn %d/%d, GPU frames %d; ", k ? "a1_shapes_dirty" : "tiles", fr[0], fr[1], fd[0], fd[1], gf);
        if (fr[0] != fr[1] || fd[0] != fd[1] || gf != fd[1]) ok = 0;
    }
    return g1_done(ok);
}

/* --- g1_chooser: the rule, exactly, with a scripted clock ------------------------------------------- */
static float g1_cost[2];
static float g1_fake(int cls, int path) { (void)cls; return g1_cost[path]; }
static void g1_hover_frame(int i) { gy_input_mouse(i & 1 ? 60 : 300, 56); scene(); }
static int t_g1_chooser(void) {
    gy__g1_t *g;
    int ok = 1, i, sw;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    gy_shutdown();
    g1_lines[0] = 0; gy_on_log(g1_log_cb, NULL);
    if (!open_at(420, 250)) return 0;
    gy_render_set(GY_RENDER_AUTO);
    g = &gy__c.g1;
    g->fake_ms = g1_fake;
    scene(); scene();                          /* the first (big) frame */
#define G1_SMALL_FRAMES(n, c, gp) do { int j_; g1_cost[0] = (c); g1_cost[1] = (gp); for (j_ = 0; j_ < (n); j_++) g1_hover_frame(i++); } while (0)
    i = 0;
    G1_SMALL_FRAMES(16, 1.0f, 1.0f);           /* ties: stays CPU through warm-up */
    if (g->cost[GY__G1_SMALL].path) { LOG("a tie moved the class; "); ok = 0; }
    LOG("warm-up timed %d samples; ", g->cost[GY__G1_SMALL].n[0]);
    if (g->cost[GY__G1_SMALL].n[0] != 15 || g->cost[GY__G1_SMALL].seen != 16) { LOG("warm-up is not 16 (seen %d); ", g->cost[GY__G1_SMALL].seen); ok = 0; }
    /* 1 in 64 afterwards: 64 more frames give exactly one sample */
    {   int at = g->cost[GY__G1_SMALL].at[0];
        G1_SMALL_FRAMES(64, 1.0f, 1.0f);
        LOG("re-timing: %d sample in 64 frames; ", (g->cost[GY__G1_SMALL].at[0] - at + 15) % 15);
        if ((g->cost[GY__G1_SMALL].at[0] - at + 15) % 15 != 1) ok = 0;
    }
    /* wins: make every frame timed by resetting seen (warm-up) and feed costs */
#define G1_TIMED(n, c, gp) do { int t_; for (t_ = 0; t_ < (n); t_++) { g->cost[GY__G1_SMALL].seen = 0; G1_SMALL_FRAMES(1, c, gp); } } while (0)
    G1_TIMED(15, 1.0f, 1.0f);                  /* fill the rings with ties */
    G1_TIMED(1, 1.0f, 0.5f);                   /* one GPU win: the medians are still 1 and 1 -> a tie */
    if (g->cost[GY__G1_SMALL].wins) { LOG("a win smaller than the medians moved the count; "); ok = 0; }
    G1_TIMED(15, 2.0f, 0.5f);                  /* now the GPU wins clearly: the 8th win in a row switches */
    LOG("GPU wins -> path %s; ", g->cost[GY__G1_SMALL].path ? "GPU" : "CPU");
    if (!g->cost[GY__G1_SMALL].path) ok = 0;
    sw = g->switches;
    /* on the GPU: 7 ties then a win stay; 8 ties go back */
    G1_TIMED(15, 1.0f, 1.0f);                  /* rings of ties: each sample now counts against the GPU */
    LOG("8+ ties on the GPU -> path %s; ", g->cost[GY__G1_SMALL].path ? "GPU" : "CPU");
    if (g->cost[GY__G1_SMALL].path) ok = 0;
    if (!strstr(g1_lines, "GUICy renderer: small frames now on the GPU (") || !strstr(g1_lines, "8 checks in a row)")
        || !strstr(g1_lines, "GUICy renderer: small frames now on the CPU (")) { LOG("the log lines are not the spec's; "); ok = 0; }
    /* alternating winners for 1,000 frames: no switch */
    sw = g->switches;
    for (i = 0; i < 1000; i++) { g->cost[GY__G1_SMALL].seen = 0; g1_cost[0] = i & 1 ? 1.0f : 2.0f; g1_cost[1] = i & 1 ? 2.0f : 1.0f; g1_hover_frame(i); }
    LOG("alternating 1000 frames: %d switches; ", g->switches - sw);
    if (g->switches != sw) ok = 0;
    /* unchanged frames time nothing */
    scene();
    {   int n0 = g->cost[GY__G1_SMALL].at[0];
        g->cost[GY__G1_SMALL].seen = 0;
        for (i = 0; i < 10; i++) scene();
        if (g->cost[GY__G1_SMALL].at[0] != n0) { LOG("an unchanged frame was timed; "); ok = 0; }
    }
    gy_on_log(NULL, NULL);
    g->fake_ms = NULL;
#undef G1_TIMED
#undef G1_SMALL_FRAMES
    return g1_done(ok);
}

/* --- g1_switch_same: a path change never shimmers --------------------------------------------------- */
static void g1_switch_scene(int step) {
    static char name[64];
    if (step == 0) { strcpy(name, "ab"); gy__c.focus = 0; }
    if (step == 6) gy_offscreen(380, 230);     /* a resize */
    if (step == 12) gy_theme_set(gy_theme_get());   /* a theme switch */
    gy_input_mouse(step & 1 ? 60 : 200, 40 + (step % 5) * 12);
    if (step >= 2 && step < 10) gy_input_char('a' + (uint32_t)(step % 26));
    if (step == 14) gy_input_wheel(-1);
    gy_begin();
    gy_text("Switch test %d", step);
    gy_edit("Name", name, sizeof name);
    if (step == 1) gy__c.focus = gy__hash("Name", 0);
    gy_button("A button");
    gy_scroll_begin("sw", 90);
    { int k; for (k = 0; k < 12; k++) gy_text("Row %d", k); }
    gy_scroll_end();
    gy_end();
}
static int t_g1_switch_same(void) {
    int ok = 1, s;
    uint32_t *cpu[20];
    unsigned char *mask[20];
    int ws[20], hs_[20];
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    gy_shutdown();
    if (!open_at(420, 250)) return 0;
    for (s = 0; s < 20; s++) {
        g1_switch_scene(s);
        ws[s] = gy__c.w; hs_[s] = gy__c.h;
        cpu[s] = (uint32_t *)malloc((size_t)ws[s] * hs_[s] * 4); memcpy(cpu[s], gy_pixels(), (size_t)ws[s] * hs_[s] * 4);
        mask[s] = g1_mask();
    }
    gy_shutdown();
    if (!open_at(420, 250)) return 0;
    gy_render_set(GY_RENDER_AUTO);
    gy__c.g1.force_path = 2;                   /* the path alternates every frame */
    {   g1_hist tot, h1;
        memset(&tot, 0, sizeof tot);
        for (s = 0; s < 20; s++) {
            g1_switch_scene(s);
            if (gy__c.w != ws[s] || gy__c.h != hs_[s]) { LOG("frame %d has another size; ", s); ok = 0; continue; }
            if (!g1_rule(gy_pixels(), cpu[s], mask[s], ws[s], hs_[s], &h1)) { LOG("frame %d breaks the rule; ", s); ok = 0; }
            g1_hist_add(&tot, &h1);
        }
        LOG("GPU frames %d of %d drawn; ", gy__c.g1.gpu_frames, gy__c.frames_drawn);
        g1_hist_log("alternating paths, 20 frames", &tot);
    }
    for (s = 0; s < 20; s++) { free(cpu[s]); free(mask[s]); }
    return g1_done(ok);
}

/* --- g1_atlas_grow and the upload records: the GPU's atlas texture against gy__c.pages ------------- */
static int g1_atlas_equal(int *pages_checked) {
    gy__g1_t *g = &gy__c.g1;
    ID3D11Device *dv = g->d.dev;
    ID3D11DeviceContext *cx = g->d.ctx;
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D *st = NULL;
    int p, y, bad = 0;
    if (!dv) return 0;
    g->d.atlas->lpVtbl->GetDesc(g->d.atlas, &td);
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (FAILED(dv->lpVtbl->CreateTexture2D(dv, &td, NULL, &st))) return 0;
    cx->lpVtbl->CopyResource(cx, (ID3D11Resource *)st, (ID3D11Resource *)g->d.atlas);
    for (p = 0; p < gy__c.npages; p++) {
        D3D11_MAPPED_SUBRESOURCE ms;
        int rows = p == gy__c.npages - 1 ? gy__mini(gy__c.shelf_y + gy__c.shelf_h, GY__ATLAS) : GY__ATLAS;
        if (FAILED(cx->lpVtbl->Map(cx, (ID3D11Resource *)st, (UINT)p, D3D11_MAP_READ, 0, &ms))) { bad++; continue; }
        for (y = 0; y < rows; y++) if (memcmp((const unsigned char *)ms.pData + (size_t)y * ms.RowPitch, gy__c.pages[p] + (size_t)y * GY__ATLAS, GY__ATLAS)) { bad++; break; }
        cx->lpVtbl->Unmap(cx, (ID3D11Resource *)st, (UINT)p);
    }
    st->lpVtbl->Release(st);
    if (pages_checked) *pages_checked = gy__c.npages;
    return !bad;
}
static const char *g1_grow_text;
static void g1_grow_scene(int step) {
    (void)step;
    gy_begin();
    gy_text("%s", g1_grow_text);
    gy_end();
}
static int t_g1_atlas_grow(void) {
    static const char *texts[] = { "abc", "abcdef", "abcdefghi", "ABCabc" };
    int ok = 1, i, pages = 0, clean;
    char big[2048];
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    gy_shutdown();
    if (!open_at(500, 200)) return 0;
    gy_render_set(GY_RENDER_GPU);
    for (i = 0; i < 4; i++) {                  /* new characters on the current shelf row */
        g1_grow_text = texts[i]; g1_grow_scene(0);
        clean = gy__c.g1.atlas_lo[gy__c.npages - 1] == GY__ATLAS && gy__c.g1.atlas_hi[gy__c.npages - 1] == 0;
        if (!g1_atlas_equal(&pages) || !clean) { LOG("frame %d: the atlas texture differs or ranges not clean; ", i); ok = 0; }
    }
    {   /* one frame that fills a page and moves on: many sizes of one font */
        int f, k, n = 0;
        for (f = 0; f < 10; f++) gy_font_add("Segoe UI", 40 + f * 7, f & 1);
        gy_begin();
        for (f = 1; f < 11; f++) { gy_font(f); for (k = 0; k < 94; k++) big[n++] = (char)(33 + k); big[n] = 0; gy_text("%s", big + n - 94); }
        gy_font(0);
        gy_end();
        LOG("pages after the big frame: %d; ", gy__c.npages);
        if (!g1_atlas_equal(&pages)) { LOG("the big frame's atlas differs; "); ok = 0; }
    }
    /* a CPU frame between two GPU frames adds glyphs the next GPU frame uploads */
    gy__c.g1.force_path = 0; g1_grow_text = "xyz \xc3\xa9\xc3\xa8 Q"; g1_grow_scene(0);
    gy__c.g1.force_path = 1; g1_grow_text = "xyz \xc3\xa9\xc3\xa8 Q!"; g1_grow_scene(0);
    if (!g1_atlas_equal(&pages)) { LOG("glyphs from a CPU frame did not reach the GPU; "); ok = 0; }
    /* a scale change, then 2 frames */
    gy_scale_set(1.5f); g1_grow_text = "Scaled text"; g1_grow_scene(0); g1_grow_scene(1);
    if (!g1_atlas_equal(&pages)) { LOG("after the scale change the atlas differs; "); ok = 0; }
    LOG("%d pages equal byte for byte after every GPU frame; ", pages);
    return g1_done(ok);
}

/* --- images ------------------------------------------------------------------------------------------- */
static int g1_imgs[400];
static void g1_grid_scene(int step) {
    int i;
    gy_begin();
    for (i = 0; i < 200 + (step >= 2 ? 200 : 0); i++) gy_canvas_image(g1_imgs[i], (gy_rect){ (float)(i % 20) * 34, (float)(i / 20) * 34 - (float)step * 3, 32, 32 }, i & 1);
    gy_end();
}
static int t_g1_images_many(void) {
    int ok = 1, i, k;
    static uint32_t px[32 * 32];
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    for (k = 0; k < 2; k++) {
        gy_shutdown();
        if (!open_at(680, 700)) return 0;
        for (i = 0; i < 400; i++) { int j; for (j = 0; j < 32 * 32; j++) px[j] = 0xFF000000u | (uint32_t)((i * 977 + j * 31) * 2654435761u >> 8); g1_imgs[i] = gy_image_make(32, 32, px, GY_FMT_BGRA_PM); }
        if (k) gy_render_set(GY_RENDER_GPU);
        for (i = 0; i < 4; i++) {
            g1_grid_scene(i);
            if (!k) continue;
            if (gy__c.g1.draws != 1) { LOG("frame %d: %d draw calls; ", i, gy__c.g1.draws); ok = 0; }
        }
    }
    gy_shutdown();
    for (i = 0; i < 400; i++) g1_imgs[i] = 0;
    ok = ok && g1_compare_run("200 then 400 images of 32 x 32", g1_grid_scene, 4, 680, 700, GY_RENDER_GPU);
    LOG("one draw call per frame; ");
    return g1_done(ok);
}
static int g1_ch_img, g1_big_img;
static void g1_change_scene(int step) {
    static uint32_t px[48 * 48];
    int j;
    if (!g1_ch_img || !gy__c.img[g1_ch_img].px) {
        static uint32_t *big;
        g1_ch_img = gy_image_make(48, 48, px, GY_FMT_BGRA_PM);
        if (!big) big = (uint32_t *)malloc(1100 * 1100 * 4);
        for (j = 0; j < 1100 * 1100; j++) big[j] = 0xFF000000u | (uint32_t)(j * 2246822519u >> 8);
        g1_big_img = gy_image_make(1100, 1100, big, GY_FMT_BGRA_PM);
    }
    if (step < 3) { for (j = 0; j < 48 * 48; j++) px[j] = 0xFF000000u | (uint32_t)((j + step * 1000) * 2654435761u >> 8); gy_image_update(g1_ch_img, px, GY_FMT_BGRA_PM); }
    gy_begin();
    gy_canvas_image(g1_ch_img, (gy_rect){ 10, 10, 96, 96 }, 0);
    gy_canvas_image(g1_big_img, (gy_rect){ 120, 10, 200, 200 }, 1);
    gy_canvas_image(g1_ch_img, (gy_rect){ 330, 10, 50, 70 }, 1);
    gy_text("frame %d", step);
    gy_end();
}
static int t_g1_images_change(void) {
    int ok;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    g1_ch_img = g1_big_img = 0;
    ok = g1_compare_run("an image changed 3 times beside a 1100 x 1100 one", g1_change_scene, 5, 400, 260, GY_RENDER_GPU);
    LOG("draw calls %d (one: every image sits in the image store); ", gy__c.g1.draws);
    return g1_done(ok);
}

/* --- g1_mode_p_tiles: mode P's F equals a full redraw (off screen, a mode P stand-in) ---------------- */
static int t_g1_mode_p_tiles(void) {
    int ok = 1, s;
    g1_hist tot, h1;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    memset(&tot, 0, sizeof tot);
    for (s = 0; s < 40; s++) {
        uint32_t *full;
        unsigned char *mask;
        int k;
        /* the CPU full redraw of frame s */
        gy_shutdown();
        if (!open_at(420, 250)) return 0;
        for (k = 0; k <= s; k++) { gy_tiles(0); g1_switch_scene(k % 20); }
        full = (uint32_t *)malloc((size_t)gy__c.w * gy__c.h * 4); memcpy(full, gy_pixels(), (size_t)gy__c.w * gy__c.h * 4);
        mask = g1_mask();
        /* mode P stand-in: CPU small frames upload their tiles into F, GPU big frames draw into it */
        gy_shutdown();
        if (!open_at(420, 250)) return 0;
        gy_render_set(GY_RENDER_AUTO);
        gy__c.g1.mode = 'P';
        for (k = 0; k <= s; k++) { gy__c.g1.force_path = gy__c.frames % 3 == 0; g1_switch_scene(k % 20); }
        gy__c.g1.px_stale = 1;                 /* F is the picture: read it back */
        if (!g1_rule(gy_pixels(), full, mask, gy__c.w, gy__c.h, &h1)) { LOG("frame %d breaks the rule; ", s); ok = 0; }
        g1_hist_add(&tot, &h1);
        free(full); free(mask);
        if (!ok) break;
    }
    g1_hist_log("F after 40 scripted frames", &tot);
    return g1_done(ok);
}

/* --- g1_names: the pick is said, and the overrides work ---------------------------------------------- */
static int g1_remote_stub(void) { return 1; }
static int g1_local_stub(void) { return 0; }
static HRESULT g1_basic_render_stub(IDXGIAdapter1 *a, DXGI_ADAPTER_DESC1 *d) {
    HRESULT hr = a->lpVtbl->GetDesc1(a, d);
    d->VendorId = 0x1414; d->DeviceId = 0x8C; d->Flags = 0;
    return hr;
}
static int t_g1_names(void) {
    int ok = 1, r;
    G1_AVX2_ONLY();
    gy_shutdown();
    if (!frame_open(32, 32)) return 0;
    LOG("cpu: \"%s\"; ", gy_renderer_name());
    if (!strstr(gy_renderer_name(), "CPU only")) ok = 0;
    if (g1_hw()) {
        gy_shutdown(); if (!frame_open(32, 32)) return 0;
        r = gy_render_set(GY_RENDER_GPU);
        LOG("gpu: \"%s\"; ", gy_renderer_name());
        if (r != GY_RENDER_GPU || !strstr(gy_renderer_name(), "GPU, mode C")) ok = 0;
        gy_shutdown(); if (!frame_open(32, 32)) return 0;
        r = gy_render_set(GY_RENDER_AUTO);
        LOG("auto: \"%s\"; ", gy_renderer_name());
        if (!strstr(gy_renderer_name(), "hybrid, mode C") || !strstr(gy_renderer_name(), "small frames CPU")) ok = 0;
        /* GUICY_RENDER=cpu wins over GY_RENDER_GPU */
        SetEnvironmentVariableA("GUICY_RENDER", "cpu");
        gy_shutdown(); if (!frame_open(32, 32)) return 0;
        r = gy_render_set(GY_RENDER_GPU);
        LOG("GUICY_RENDER=cpu: %d, \"%s\"; ", r, gy_renderer_name());
        if (r != GY_RENDER_CPU || !strstr(gy_renderer_name(), "GUICY_RENDER=cpu")) ok = 0;
        SetEnvironmentVariableA("GUICY_RENDER", NULL);
        /* the Basic Render Driver is refused unless WARP was asked */
        gy__os.adapter_desc = g1_basic_render_stub;
        gy_shutdown(); if (!frame_open(32, 32)) return 0;
        r = gy_render_set(GY_RENDER_GPU);
        LOG("basic render: \"%s\"; ", gy_renderer_name());
        if (r != GY_RENDER_CPU || !strstr(gy_renderer_name(), "Microsoft Basic Render Driver")) ok = 0;
        gy__os.adapter_desc = gy__adapter_desc1;
    }
    gy_shutdown(); if (!frame_open(32, 32)) return 0;
    r = gy_render_set(GY_RENDER_WARP);
    LOG("warp: \"%s\"; ", gy_renderer_name());   /* asked for: not refused as a software adapter (its blending is another matter) */
    if (r != GY_RENDER_WARP && !strstr(gy_renderer_name(), "blending does not round like GUICy's")) ok = 0;
    /* a remote session at start */
    gy__os.remote = g1_remote_stub;
    gy_shutdown(); if (!frame_open(32, 32)) return 0;
    r = gy_render_set(GY_RENDER_GPU);
    LOG("remote: \"%s\"; ", gy_renderer_name());
    if (r != GY_RENDER_CPU || !strstr(gy_renderer_name(), "remote desktop")) ok = 0;
    gy__os.remote = gy__remote_session;
    (void)g1_local_stub;
#ifdef __FAST_MATH__
    LOG("built with fast-math; ");
#endif
    return g1_done(ok);
}

/* --- g1_lost_offscreen: device loss finishes the frame on the CPU ------------------------------------- */
static void g1_lost_scene(int step) {
    (void)step;
    g1_change_scene(3);
}
static int t_g1_lost_offscreen(void) {
    static const char *calls[] = { "Map", "MapRead", "CreateTexture2D" };
    int ok = 1, c;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    for (c = 0; c < 3; c++) {
        uint64_t golden;
        int fd, pages = 0, fw = c == 2 ? 410 : 400, fh = c == 2 ? 270 : 260;   /* fw, fh: W is w3_tests.inc's scene */
        g1_ch_img = g1_big_img = 0;
        gy_shutdown();
        if (!open_at(fw, fh)) return 0;
        gy_font_add("Segoe UI", 15, 1); gy_font_add("Georgia", 28, 0);
        g1_lost_scene(0); g1_lost_scene(1);
        gy_tiles(0); g1_lost_scene(2);
        golden = frame_hash();
        g1_ch_img = g1_big_img = 0;
        gy_shutdown();
        g1_lines[0] = 0; gy_on_log(g1_log_cb, NULL);
        if (!open_at(400, 260)) return 0;
        gy_font_add("Segoe UI", 15, 1); gy_font_add("Georgia", 28, 0);
        gy_render_set(GY_RENDER_GPU);
        g1_lost_scene(0); g1_lost_scene(1);
        if (c == 2) gy_offscreen(fw, fh);        /* a resize: F made again at the failing frame (the hook's CreateTexture2D) */
        gy__c.g1.fail_name = calls[c]; gy__c.g1.fail_after = 1; gy__c.g1.fail_hr = DXGI_ERROR_DEVICE_REMOVED;
        fd = gy__c.frames_drawn;
        gy_tiles(0); g1_lost_scene(2);
        LOG("%s: frame %s, lost %d, drawn +%d, ev %s; ", calls[c], frame_hash() == golden ? "= CPU golden" : "DIFFERS", gy_get_stats().gpu_lost,
            gy__c.frames_drawn - fd, gy__c.g1.ev);
        if (frame_hash() != golden || gy_get_stats().gpu_lost != 1 || gy__c.frames_drawn - fd != 1) ok = 0;
        if (!strstr(g1_lines, "GUICy renderer: the GPU was lost (")) { LOG("no loss line; "); ok = 0; }
        /* the new device: whole ranges, images not uploaded, then the atlas equal after its first frame */
        g1_lost_scene(3);
        if (gy__c.g1.state != GY__G1_READY) { LOG("no new device; "); ok = 0; }
        else if (!g1_atlas_equal(&pages)) { LOG("the new device's atlas differs; "); ok = 0; }
        else LOG("new device: atlas equal (%d pages); ", pages);
        /* a second loss: the CPU from then on */
        gy__c.g1.fail_name = "Map"; gy__c.g1.fail_after = 1;
        gy_tiles(0); g1_lost_scene(4);
        if (gy_render_set(GY_RENDER_GPU) != GY_RENDER_CPU || !strstr(g1_lines, "the GPU was lost again")) { LOG("a second loss did not give the CPU; "); ok = 0; }
        gy_on_log(NULL, NULL);
    }
    {   /* out of memory for an image is not a loss */
        uint64_t golden;
        int k, cpu_frames = 0;
        g1_ch_img = g1_big_img = 0;
        gy_shutdown();
        if (!open_at(400, 260)) return 0;
        gy_tiles(0); g1_change_scene(3); golden = frame_hash();
        g1_ch_img = g1_big_img = 0;
        gy_shutdown();
        g1_lines[0] = 0; gy_on_log(g1_log_cb, NULL);
        if (!open_at(400, 260)) return 0;
        gy_render_set(GY_RENDER_GPU);
        gy__c.g1.fail_name = "CreateImage"; gy__c.g1.fail_after = 1; gy__c.g1.fail_hr = E_OUTOFMEMORY;
        gy_tiles(0);
        for (k = 0; k < 20; k++) { int gf = gy__c.g1.gpu_frames; g1_change_scene(3); cpu_frames += gy__c.g1.gpu_frames == gf; }
        LOG("out of memory: frame %s, lost %d, %d CPU frames of 20, %s; ", frame_hash() == golden ? "= CPU golden" : "DIFFERS", gy__c.g1.lost, cpu_frames,
            strstr(g1_lines, "ran out of memory") ? "logged" : "NOT LOGGED");
        if (frame_hash() != golden || gy__c.g1.lost || cpu_frames != 20 || gy__c.g1.state != GY__G1_READY) ok = 0;
        {   int gf = gy__c.g1.gpu_frames;      /* a frame without that image is drawn on the GPU again */
            gy_begin(); gy_text("no image"); gy_end();
            LOG("a frame without the image: %s; ", gy__c.g1.gpu_frames == gf + 1 ? "GPU" : "NOT GPU");
            if (gy__c.g1.gpu_frames != gf + 1) ok = 0;
        }
        gy_on_log(NULL, NULL);
    }
    return g1_done(ok);
}

/* --- --gpu / --warp: every off-screen test again on the GPU, against its own CPU frame ---------------- */
static int g1_goldens_one(int (*fn)(void), int render, g1_hist *hs) {
    uint32_t *cpu;
    unsigned char *mask;
    int w, h, ok;
    g_isa = GY_ISA_AVX2;
    gy__test_render = GY_RENDER_CPU;
    g_log[0] = 0;
    if (!fn()) { gy_shutdown(); return -1; }
    w = gy_width(); h = gy_height();
    cpu = (uint32_t *)malloc((size_t)w * h * 4); memcpy(cpu, gy_pixels(), (size_t)w * h * 4);
    mask = g1_mask();
    gy_shutdown();
    if (g_win_to_destroy) { DestroyWindow(g_win_to_destroy); g_win_to_destroy = NULL; }
    gy__test_render = render;
    g_log[0] = 0;
    if (!fn()) { gy_shutdown(); free(cpu); free(mask); gy__test_render = GY_RENDER_CPU; return -2; }
    gy__test_render = GY_RENDER_CPU;
    if (gy_width() != w || gy_height() != h) { gy_shutdown(); free(cpu); free(mask); return -3; }
    ok = g1_rule(gy_pixels(), cpu, mask, w, h, hs);
    gy_shutdown();
    if (g_win_to_destroy) { DestroyWindow(g_win_to_destroy); g_win_to_destroy = NULL; }
    free(cpu); free(mask);
    return ok;
}

/* ==================================================================================================
   Windowed (gytest_gpu --windowed, on gytest's own desktop; plans/g1.md 4.2)
   ================================================================================================== */
/* the current list drawn whole by the CPU into a new buffer: the reference for a windowed frame */
static uint32_t *g1_cpu_ref(void) {
    int w = gy__c.w, h = gy__c.h, n = gy__c.ninst, i, k, L, cnt[GY__LAYERS + 1];
    uint32_t *out = (uint32_t *)malloc((size_t)w * h * 4), *save = gy__c.px;
    int *ord = (int *)malloc(sizeof(int) * (size_t)(n + 1));
    if (!out || !ord) { free(out); free(ord); return NULL; }
    for (L = 0; L <= GY__LAYERS; L++) cnt[L] = 0;
    for (i = 0; i < n; i++) cnt[gy__mini((int)(gy__c.inst[i].c >> 24), GY__LAYERS - 1) + 1]++;
    for (L = 1; L <= GY__LAYERS; L++) cnt[L] += cnt[L - 1];
    for (i = 0; i < n; i++) ord[cnt[gy__mini((int)(gy__c.inst[i].c >> 24), GY__LAYERS - 1)]++] = i;
    gy__c.px = out; gy_clear();
    for (k = 0; k < n; k++) gy__draw_inst(&gy__c.inst[ord[k]], gy__c.clips[gy__c.inst[ord[k]].clip]);
    gy__c.px = save;
    free(ord);
    return out;
}
/* this window's frame (F read back in mode P) against the CPU's drawing of its list */
static int g1_frame_rule(g1_hist *tot) {
    uint32_t *ref = g1_cpu_ref();
    unsigned char *mask = g1_mask();
    g1_hist hs;
    int ok;
    if (!ref || !mask) { free(ref); free(mask); return 0; }
    ok = g1_rule(gy_pixels(), ref, mask, gy__c.w, gy__c.h, &hs);
    if (tot) g1_hist_add(tot, &hs);
    free(ref); free(mask);
    return ok;
}
static int g1_step;
static void g1_wbody(void) { w_body(); gy_text("step %d", g1_step); }
static void g1_next(void) { g1_step++; gy_wake(); w_pump_frames(g1_wbody); }   /* one changed frame (and its settle pass) */
static void g1_pump(void) { MSG m; while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } }
/* the worker's device: messages pumped until it is taken over (5 s at most) */
static int g1_wait_ready(void) {
    ULONGLONG t0 = GetTickCount64();
    while (gy__c.g1.state == GY__G1_STARTING && GetTickCount64() - t0 < 5000) { g1_pump(); Sleep(5); }
    return gy__c.g1.state == GY__G1_READY;
}
static BOOL CALLBACK g1_child_cb(HWND c, LPARAM lp) { (void)c; (*(int *)lp)++; return TRUE; }
static int g1_children(HWND h) { int n = 0; EnumChildWindows(h, g1_child_cb, (LPARAM)&n); return n; }
static int g1_wopen(int render, int w, int h, const char *title) {
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = title, .w = w, .h = h, .render = render })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    if (render == GY_RENDER_AUTO) gy_render_set(GY_RENDER_AUTO);   /* over the test build's CPU default */
    if (!g1_wait_ready()) { LOG("no device in the window: %s; ", gy_renderer_name()); return 0; }
    w_chk = 0;
    w_pump_frames(g1_wbody);                   /* the first frames: the switch to mode P runs in their gy_end */
    return 1;
}
static int g1_ev_ends(const char *tail) { size_t n = strlen(gy__c.g1.ev), t = strlen(tail); return n >= t && !strcmp(gy__c.g1.ev + n - t, tail); }
#define G1_W_START() do { if (g_isa != GY_ISA_AVX2) return g1_done(1); if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); } } while (0)

/* --- w_g1_mode_p --------------------------------------------------------------------------------- */
static int t_w_g1_mode_p(void) {
    int ok = 1, i, d0, p0, style_before;
    RECT pr, cr;
    g1_hist tot;
    G1_W_START();
    memset(&tot, 0, sizeof tot);
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_g1_mode_p", .w = 640, .h = 400, .render = GY_RENDER_HYBRID_P })) { LOG("gy_open: %s; ", gy_last_error()); return g1_done(0); }
    gy_isa_set(g_isa);
    style_before = (GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) & WS_CLIPCHILDREN) != 0;
    if (!g1_wait_ready()) { LOG("no device: %s; ", gy_renderer_name()); return g1_done(0); }
    w_chk = 0;
    w_pump_frames(w_body);
    LOG("mode %c, ev %s, presents %s; ", gy__c.g1.mode ? gy__c.g1.mode : '-', gy__c.g1.ev, gy__c.g1.occl ? "occluded" : "shown");
    if (gy__c.g1.mode != 'P' || !gy__c.g1.child) { LOG("not in mode P (%s); ", gy_renderer_name()); return g1_done(0); }
    if (style_before || !(GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) & WS_CLIPCHILDREN)) { LOG("WS_CLIPCHILDREN before %d, not set after the first present; ", style_before); ok = 0; }
    GetClientRect(gy__c.hwnd, &pr); GetClientRect(gy__c.g1.child, &cr);
    if (pr.right != cr.right || pr.bottom != cr.bottom) { LOG("the child's client %ldx%ld, the parent's %ldx%ld; ", cr.right, cr.bottom, pr.right, pr.bottom); ok = 0; }
    d0 = gy__c.frames_drawn; p0 = gy__c.presents;
    for (i = 0; i < 20; i++) {                 /* 20 scripted frames, every one against the CPU */
        if (i == 8) PostMessageW(gy__c.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(40, 90));
        if (i == 9) PostMessageW(gy__c.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(40, 90));
        if (i == 12) gy__c.g1.force_path = 1;
        if (i == 16) gy__c.g1.force_path = -1;
        g1_next();
        if (!g1_frame_rule(&tot)) { LOG("frame %d breaks the rule; ", i); ok = 0; }
    }
    LOG("drawn %d, presents %d, GPU frames %d; ", gy__c.frames_drawn - d0, gy__c.presents - p0, gy__c.g1.gpu_frames);
    if (gy__c.frames_drawn - d0 != gy__c.presents - p0) { LOG("presents != frames drawn; "); ok = 0; }
    g1_hist_log("20 frames", &tot);
    {   /* WM_PAINT to the parent is validated and draws no frame */
        RECT u;
        int f0 = gy__c.frames;
        gy__c.g1.occl = 0;                     /* every Present is occluded here; occlusion's own repaint is w_g1_occluded's */
        InvalidateRect(gy__c.hwnd, NULL, FALSE);
        SendMessageW(gy__c.hwnd, WM_PAINT, 0, 0);
        g1_pump();
        if (GetUpdateRect(gy__c.hwnd, &u, FALSE) || gy_wants_frame() || gy__c.frames != f0) { LOG("WM_PAINT left an update rect or a frame; "); ok = 0; }
    }
    {   /* the cursor: WM_SETCURSOR for the child is not GUICy's; the child has no class cursor */
        LRESULT r = SendMessageW(gy__c.hwnd, WM_SETCURSOR, (WPARAM)gy__c.g1.child, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        if (r || GetClassLongPtrW(gy__c.g1.child, GCLP_HCURSOR)) { LOG("cursor: send for the child %d, class cursor set; ", (int)r); ok = 0; }
    }
    return g1_done(ok);
}

/* --- w_g1_mode_c ---------------------------------------------------------------------------------- */
static int t_w_g1_mode_c(void) {
    int ok = 1, i, d0, p0, kids = 0;
    g1_hist tot;
    G1_W_START();
    memset(&tot, 0, sizeof tot);
    if (!g1_wopen(GY_RENDER_HYBRID_C, 640, 400, "gytest w_g1_mode_c")) return g1_done(0);
    d0 = gy__c.frames_drawn; p0 = gy__c.presents;
    for (i = 0; i < 20; i++) {
        gy__c.g1.force_path = i & 1;           /* GPU-drawn frames among them */
        g1_next();
        kids += g1_children(gy__c.hwnd);
        if (!g1_frame_rule(&tot)) { LOG("frame %d breaks the rule; ", i); ok = 0; }
    }
    LOG("mode %c, child windows seen %d, drawn %d, presents %d, GPU frames %d; ", gy__c.g1.mode, kids, gy__c.frames_drawn - d0, gy__c.presents - p0, gy__c.g1.gpu_frames);
    if (kids || gy__c.g1.mode != 'C' || gy__c.frames_drawn - d0 != gy__c.presents - p0 || !gy__c.g1.gpu_frames) ok = 0;
    g1_hist_log("20 frames", &tot);
    return g1_done(ok);
}

/* --- w_g1_no_black, part A: the order of events ---------------------------------------------------- */
static int g1_parent_dc_rule(void) {   /* the parent's window DC holds the CPU frame at its size */
    HDC wdc = GetDC(gy__c.hwnd), mdc = CreateCompatibleDC(wdc);
    BITMAPINFO bi; void *bits = NULL; HBITMAP b;
    int ok, n = gy__c.w * gy__c.h, i, diff = 0;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = gy__c.w; bi.bmiHeader.biHeight = -gy__c.h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    b = CreateDIBSection(mdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    SelectObject(mdc, b);
    BitBlt(mdc, 0, 0, gy__c.w, gy__c.h, wdc, 0, 0, SRCCOPY);
    GdiFlush();
    for (i = 0; i < n; i++) diff += (((const uint32_t *)bits)[i] & 0xFFFFFF) != (gy__c.px[i] & 0xFFFFFF);
    ok = diff == 0;
    if (!ok) LOG("the parent's DC differs in %d of %d pixels; ", diff, n);
    DeleteDC(mdc); DeleteObject(b); ReleaseDC(gy__c.hwnd, wdc);
    return ok;
}
static int t_w_g1_no_black(void) {
    int ok = 1, k;
    G1_W_START();
    for (k = 0; k < 3; k++) {                  /* P to C: between frames; after a resize in mode P; a lost trial */
        size_t n0;
        if (!g1_wopen(k == 2 ? GY_RENDER_AUTO : GY_RENDER_HYBRID_P, 520, 320, "gytest w_g1_no_black")) return g1_done(0);
        if (k == 2) {                          /* a trial forced by the clock, then lost at its verdict */
            int f;
            gy__c.g1.fake_ms = g1_fake; g1_cost[0] = 9; g1_cost[1] = 0.01f; gy__c.g1.fake_present = 50;
            gy_tiles(0);
            for (f = 0; f < 400 && gy__c.g1.mode != 'P'; f++) { gy_begin(); w_body(); gy_end(); g1_pump(); }
            if (gy__c.g1.mode != 'P') { LOG("no trial started (%s); ", gy_renderer_name()); ok = 0; gy__c.g1.fake_ms = NULL; gy_shutdown(); continue; }
            LOG("trial started after %d big frames; ", f);
            for (f = 0; f < 300 && gy__c.g1.mode == 'P'; f++) { gy__c.g1.nev = 0; gy__c.g1.ev[0] = 0; gy_begin(); w_body(); gy_end(); g1_pump(); }
            LOG("back to C after %d trial frames, backoff %d; ", f, gy__c.g1.trial_backoff);
            if (gy__c.g1.trial_backoff != 4096) ok = 0;
        } else {
            const char *ev = gy__c.g1.ev, *c = strchr(ev, 'c'), *s = strchr(ev, 's'), *p = strpbrk(ev, "pof"), *S = strchr(ev, 'S');
            if (!c || !s || !p || p < s || s < c || !S || S < p) { LOG("C to P order wrong: %s; ", ev); ok = 0; }
            if (k == 1) {                      /* a resize made in mode P */
                SetWindowPos(gy__c.hwnd, NULL, 0, 0, 700, 420, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                w_pump_frames(w_body);
            }
            n0 = strlen(gy__c.g1.ev);
            gy_render_set(GY_RENDER_CPU);      /* between frames: nothing happens here */
            if (strlen(gy__c.g1.ev) != n0) { LOG("the switch did something in the call; "); ok = 0; }
            w_pump_frames(w_body);
        }
        LOG("case %d ev %s; ", k, gy__c.g1.ev);
        if (!g1_ev_ends("EFuBrD")) { LOG("P to C does not end E F u B r D; "); ok = 0; }
        if (g1_children(gy__c.hwnd)) { LOG("a child window is left; "); ok = 0; }
        if (GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) & WS_CLIPCHILDREN) { LOG("WS_CLIPCHILDREN left; "); ok = 0; }
        if (!g1_parent_dc_rule()) ok = 0;
        gy__c.g1.fake_ms = NULL;
        gy_shutdown();
    }
    {   /* a failed first Present: the parent's style is never touched, no child is left */
        LONG_PTR st;
        gy_scale_set(1);
        if (!gy_open(&(gy_desc){ .title = "gytest w_g1_no_black 2", .w = 400, .h = 300, .render = GY_RENDER_HYBRID_P })) return g1_done(0);
        st = GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE);
        if (!g1_wait_ready()) return g1_done(0);
        gy__c.g1.fail_name = "Present"; gy__c.g1.fail_after = 1; gy__c.g1.fail_hr = DXGI_ERROR_DEVICE_REMOVED;
        w_chk = 0; w_pump_frames(w_body);
        LOG("failed first Present: ev %s, children %d, style %s; ", gy__c.g1.ev, g1_children(gy__c.hwnd), GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) == st ? "same" : "CHANGED");
        if (g1_children(gy__c.hwnd) || GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) != st) ok = 0;
    }
    LOG("part B (a DWM picture of the switch) is not checked here: listed as not seen; ");
    return g1_done(ok);
}

/* --- w_g1_lost: device loss in mode P --------------------------------------------------------------- */
static int t_w_g1_lost(void) {
    static const char *calls[] = { "Present", "ResizeBuffers", "Map" };
    int ok = 1, c;
    G1_W_START();
    for (c = 0; c < 3; c++) {
        int fd, pr, pages = 0;
        size_t n0;
        LONG_PTR st;
        gy_scale_set(1);
        if (!gy_open(&(gy_desc){ .title = "gytest w_g1_lost", .w = 600, .h = 380, .render = GY_RENDER_HYBRID_P })) return g1_done(0);
        st = GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE);
        if (!g1_wait_ready()) return g1_done(0);
        w_chk = 0; w_pump_frames(w_body);
        if (gy__c.g1.mode != 'P') { LOG("not in mode P; "); ok = 0; gy_shutdown(); continue; }
        gy__c.g1.force_path = 1;
        gy__c.g1.fail_name = calls[c]; gy__c.g1.fail_after = 1; gy__c.g1.fail_hr = DXGI_ERROR_DEVICE_REMOVED;
        fd = gy__c.frames_drawn; pr = gy__c.presents; n0 = strlen(gy__c.g1.ev);
        if (c == 1) SetWindowPos(gy__c.hwnd, NULL, 0, 0, 300, 190, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);   /* smaller: the loss in gy_begin */
        if (c == 1) w_pump_frames(g1_wbody); else g1_next();
        LOG("%s: ev %s, drawn +%d, presents +%d, lost %d; ", calls[c], gy__c.g1.ev + n0, gy__c.frames_drawn - fd, gy__c.presents - pr, gy__c.g1.lost);
        if (!strstr(gy__c.g1.ev + n0, "FuBrD") || gy__c.g1.lost != 1) { LOG("no F u B r D; "); ok = 0; }
        if (gy__c.frames_drawn - fd != gy__c.presents - pr) { LOG("frames drawn and presents differ; "); ok = 0; }
        if (c == 1 && strncmp(gy__c.g1.ev + n0, "EFuBrD", 6)) { LOG("something of the sequence came before E; "); ok = 0; }
        {   const char *t = gy__c.g1.ev + n0; int F = 0, B = 0; for (; *t; t++) { F += *t == 'F'; B += *t == 'B'; }
            if (F != 1 || B != 1) { LOG("%d F and %d B for the frame; ", F, B); ok = 0; }
        }
        if (g1_children(gy__c.hwnd) || GetWindowLongPtrW(gy__c.hwnd, GWL_STYLE) != st) { LOG("a child or the style is left; "); ok = 0; }
        if (!g1_parent_dc_rule()) ok = 0;
        {   uint32_t *ref = g1_cpu_ref();   /* the frame finished by the CPU in that gy_end, at the current size */
            if (!ref || memcmp(ref, gy__c.px, (size_t)gy__c.w * gy__c.h * 4)) { LOG("the CPU frame differs from the list's; "); ok = 0; }
            free(ref);
        }
        /* recovery: the worker's new device, the next GPU frame by the rule, its atlas equal */
        gy__c.g1.force_path = -1;
        if (!g1_wait_ready()) { LOG("no new device; "); ok = 0; }
        else {
            gy__c.g1.force_path = 1;
            g1_next();
            if (!g1_frame_rule(NULL) || !g1_atlas_equal(&pages)) { LOG("after recovery the frame or the atlas differs; "); ok = 0; }
            else LOG("recovered: mode %c, frame and atlas equal; ", gy__c.g1.mode);
        }
        gy_shutdown();
    }
    return g1_done(ok);
}

/* --- w_g1_occluded, w_g1_wait, w_g1_idle, w_g1_minimize ---------------------------------------------- */
static int t_w_g1_occluded(void) {
    int ok = 1, f0, p0;
    WINDOWPOS wp;
    G1_W_START();
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_occluded")) return g1_done(0);
    gy__c.g1.force_occl = 1;
    g1_next();
    if (!gy__c.g1.occl) { LOG("occl not set by an occluded Present; "); return g1_done(0); }
    f0 = gy__c.frames_drawn; p0 = gy__c.presents;
    SendMessageW(gy__c.hwnd, WM_ACTIVATE, WA_ACTIVE, 0); w_pump_frames(w_body);
    LOG("WM_ACTIVATE while occluded: +%d frames, +%d presents; ", gy__c.frames_drawn - f0, gy__c.presents - p0);
    if (gy__c.frames_drawn - f0 != 1 || gy__c.presents - p0 != 1) ok = 0;
    memset(&wp, 0, sizeof wp); wp.hwnd = gy__c.hwnd; wp.flags = SWP_SHOWWINDOW | SWP_NOMOVE | SWP_NOSIZE;
    f0 = gy__c.frames_drawn; p0 = gy__c.presents;
    SendMessageW(gy__c.hwnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&wp); w_pump_frames(w_body);
    LOG("WM_WINDOWPOSCHANGED: +%d frames, +%d presents; ", gy__c.frames_drawn - f0, gy__c.presents - p0);
    if (gy__c.frames_drawn - f0 != 1 || gy__c.presents - p0 != 1) ok = 0;
    gy__c.g1.force_occl = 0;
    SendMessageW(gy__c.hwnd, WM_ACTIVATE, WA_ACTIVE, 0); w_pump_frames(w_body);
    LOG("real Present now: occl %d; ", gy__c.g1.occl);
    if (!gy__c.g1.occl) {                      /* shown: the same messages give no frame */
        f0 = gy__c.frames_drawn;
        SendMessageW(gy__c.hwnd, WM_ACTIVATE, WA_ACTIVE, 0); SendMessageW(gy__c.hwnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&wp); w_pump_frames(w_body);
        if (gy__c.frames_drawn != f0) { LOG("frames while shown; "); ok = 0; }
    } else LOG("(every Present is occluded on this desktop: the S_OK path is not seen); ");
    {   ULONGLONG t0 = GetTickCount64();
        f0 = gy__c.frames; p0 = gy__c.presents;
        while (GetTickCount64() - t0 < 3000) { g1_pump(); if (gy_wants_frame()) { gy_frame(); w_body(); gy_end(); } Sleep(20); }
        LOG("3 s idle: %d frames, %d presents; ", gy__c.frames - f0, gy__c.presents - p0);
        if (gy__c.frames != f0 || gy__c.presents != p0) ok = 0;
    }
    return g1_done(ok);
}
static int t_w_g1_wait(void) {
    int ok = 1, i, p0, w0;
    double per;
    G1_W_START();
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_wait")) return g1_done(0);
    p0 = gy__c.presents; w0 = gy__c.g1.waits;
    for (i = 0; i < 10; i++) {
        g1_next();                             /* a changed frame and its settle pass */
        PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(300 + i, 150)); w_pump_frames(g1_wbody);   /* a move that changes nothing */
    }
    per = gy__c.g1.waits ? (double)gy__c.g1.wait_qpc * 1000.0 / (double)gy__c.g1.qpf / gy__c.g1.waits : 0.0;
    LOG("presents %d, waits %d (%.3f ms each), timeouts %d, waits on unchanged frames %d, occluded %d; ", gy__c.presents - p0, gy__c.g1.waits - w0,
        per, gy__c.g1.wait_timeouts, gy__c.g1.waits_idle, gy__c.g1.occl);
    if (gy__c.g1.waits - w0 > gy__c.presents - p0 || gy__c.g1.wait_timeouts || gy__c.g1.waits_idle || per >= 1.0) ok = 0;
    return g1_done(ok);
}
static int g1_idle_case(int render) {
    gy_stats a, b;
    ULONGLONG t0;
    int paints = 0;
    if (!g1_wopen(render, 500, 300, "gytest w_g1_idle")) return 0;
    w_pump_frames(w_body);
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 3000) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { paints += m.message == WM_PAINT; TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); w_body(); gy_end(); }
        Sleep(20);
    }
    b = gy_get_stats();
    LOG("%s: 3 s idle, frames +%d, presents +%d, waits %d, paints %d; ", render == GY_RENDER_HYBRID_P ? "mode P" : "mode C", b.frames - a.frames, b.presents - a.presents,
        gy__c.g1.waits, paints);
    gy_shutdown();
    return a.frames == b.frames && a.presents == b.presents && !paints;
}
static int t_w_g1_idle(void) {
    int ok;
    G1_W_START();
    ok = g1_idle_case(GY_RENDER_HYBRID_P);
    ok = g1_idle_case(GY_RENDER_HYBRID_C) && ok;
    return g1_done(ok);
}
static int t_w_g1_minimize(void) {
    int ok = 1, f0, p0;
    G1_W_START();
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_minimize")) return g1_done(0);
    ShowWindow(gy__c.hwnd, SW_MINIMIZE); w_pump_frames(w_body);
    p0 = gy__c.presents;
    g1_next();
    LOG("minimized: presents +%d; ", gy__c.presents - p0);
    if (gy__c.presents != p0) ok = 0;
    f0 = gy__c.frames_drawn; p0 = gy__c.presents;
    ShowWindow(gy__c.hwnd, SW_RESTORE); w_pump_frames(w_body);
    LOG("restored: frames +%d, presents +%d, last frame %d of %d tiles; ", gy__c.frames_drawn - f0, gy__c.presents - p0, gy__c.dirty_tiles, gy__c.tiles_x * gy__c.tiles_y);
    if (gy__c.frames_drawn - f0 < 1 || gy__c.presents - p0 < 1) ok = 0;
    f0 = gy__c.frames_drawn; w_pump_frames(w_body);
    if (gy__c.frames_drawn != f0) ok = 0;
    return g1_done(ok);
}

/* --- w_g1_focus (with the hit test), w_g1_resize_dpi, w_g1_start, w_g1_attach ------------------------ */
static int t_w_g1_focus(void) {
    int ok = 1, c0;
    LRESULT ht;
    G1_W_START();
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_focus")) return g1_done(0);
    if (!gy__c.g1.child) { LOG("no child; "); return g1_done(0); }
    SetFocus(gy__c.g1.child);
    LOG("SetFocus(child): focus on the %s; ", GetFocus() == gy__c.hwnd ? "parent" : GetFocus() == gy__c.g1.child ? "CHILD" : "nothing (a hidden desktop)");
    if (GetFocus() == gy__c.g1.child) ok = 0;
    ht = SendMessageW(gy__c.g1.child, WM_NCHITTEST, 0, MAKELPARAM(10, 10));
    LOG("WM_NCHITTEST on the child: %d; ", (int)ht);
    if (ht != HTTRANSPARENT) ok = 0;
    c0 = w_chk;                                /* a click by posted messages still reaches the parent's check box */
    PostMessageW(gy__c.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(40, 90)); w_pump_frames(w_body);
    PostMessageW(gy__c.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(40, 90)); w_pump_frames(w_body);
    LOG("click: check %d -> %d; ", c0, w_chk);
    if (w_chk == c0) ok = 0;
    return g1_done(ok);
}
static int t_w_g1_resize_dpi(void) {
    static const int sz[5][2] = { { 700, 420 }, { 300, 200 }, { 900, 600 }, { 640, 401 }, { 513, 333 } };
    int ok = 1, i;
    g1_hist tot;
    G1_W_START();
    memset(&tot, 0, sizeof tot);
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_resize")) return g1_done(0);
    for (i = 0; i < 5; i++) {
        RECT r = { 0, 0, sz[i][0], sz[i][1] };
        D3D11_TEXTURE2D_DESC td;
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        SetWindowPos(gy__c.hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        gy__c.g1.force_path = i & 1;
        w_pump_frames(w_body);
        if (!gy__c.g1.bb) { LOG("no back buffer after resize %d; ", i); ok = 0; continue; }
        gy__c.g1.bb->lpVtbl->GetDesc(gy__c.g1.bb, &td);
        if ((int)td.Width != gy__c.w || (int)td.Height != gy__c.h || gy__c.g1.fw != gy__c.w || gy__c.g1.fh != gy__c.h) {
            LOG("size %d: buffers %ux%u, F %dx%d, client %dx%d; ", i, td.Width, td.Height, gy__c.g1.fw, gy__c.g1.fh, gy__c.w, gy__c.h); ok = 0;
        }
        if (!g1_frame_rule(&tot)) { LOG("size %d breaks the rule; ", i); ok = 0; }
    }
    LOG("5 sizes in mode %c; ", gy__c.g1.mode);
    g1_hist_log("frames after each resize", &tot);
    LOG("(WM_DPICHANGED in mode P is not run here: listed); ");
    return g1_done(ok);
}
static int t_w_g1_start(void) {
    int ok = 1, i, pages = 0, threads;
    G1_W_START();
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_g1_start", .w = 500, .h = 300, .render = GY_RENDER_CPU })) return g1_done(0);
    gy__c.g1.worker_hold_ms = 200;
    gy_render_set(GY_RENDER_GPU);
    gy_render_set(GY_RENDER_GPU);              /* asked again before the worker ends: no second worker */
    for (i = 0; i < 50 && gy__c.g1.state == GY__G1_STARTING; i++) {   /* the UI thread draws on the CPU meanwhile */
        if (i == 10) gy_font_add("Segoe UI", 60, 1);
        gy_begin(); gy_text("frame %d %c%c", i, 'A' + i % 26, 'a' + (i * 7) % 26); gy_font(i > 10 ? 1 : 0); gy_text("Big %d", i); gy_font(0); gy_end();
    }
    threads = gy__c.g1.threads;
    LOG("%d CPU frames while the worker was held, %d worker thread(s); ", i, threads);
    if (threads != 1) ok = 0;
    if (!g1_wait_ready()) { LOG("no device: %s; ", gy_renderer_name()); return g1_done(0); }
    gy_begin(); gy_text("after"); gy_end();
    if (!g1_frame_rule(NULL) || !g1_atlas_equal(&pages)) { LOG("the first GPU frame or its atlas differs; "); ok = 0; }
    else LOG("first GPU frame by the rule, atlas equal (%d pages); ", pages);
    gy_shutdown();
    /* the CPU wanted while the worker is held: its device is released on arrival */
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_g1_start 2", .w = 400, .h = 200, .render = GY_RENDER_CPU })) return g1_done(0);
    gy__c.g1.worker_hold_ms = 200;
    gy_render_set(GY_RENDER_GPU);
    gy_render_set(GY_RENDER_CPU);
    Sleep(400); g1_pump();
    LOG("CPU asked meanwhile: state %d, device %s, GPU frames %d; ", gy__c.g1.state, gy__c.g1.d.dev ? "KEPT" : "released", gy__c.g1.gpu_frames);
    if (gy__c.g1.state == GY__G1_READY || gy__c.g1.d.dev) ok = 0;
    return g1_done(ok);
}
static int t_w_g1_attach(void) {
    int ok = 1, i;
    HWND h, ctl;
    LONG_PTR st;
    G1_W_START();
    h = w_app_window(500, 300);
    if (!h) { LOG("no app window; "); return g1_done(0); }
    ctl = CreateWindowExW(0, L"STATIC", L"app control", WS_CHILD | WS_VISIBLE, 10, 250, 120, 20, h, NULL, GetModuleHandleW(NULL), NULL);
    st = GetWindowLongPtrW(h, GWL_STYLE);
    gy_scale_set(1);
    gy_render_set(GY_RENDER_HYBRID_P);
    if (!gy_attach(h)) { DestroyWindow(h); return g1_done(0); }
    gy_isa_set(g_isa);
    if (!g1_wait_ready()) { DestroyWindow(h); return g1_done(0); }
    for (i = 0; i < 4; i++) { w_send(h, i); g1_step++; gy_begin(); g1_wbody(); gy_end(); g1_pump(); }
    LOG("attached: mode %c; ", gy__c.g1.mode ? gy__c.g1.mode : '-');
    if (gy__c.g1.mode != 'P') ok = 0;
    else {
        HWND below = GetWindow(ctl, GW_HWNDNEXT);   /* down the Z order from the app's control */
        int found = 0;
        for (; below; below = GetWindow(below, GW_HWNDNEXT)) if (below == gy__c.g1.child) found = 1;
        LOG("GUICy's child %s the app's control; ", found ? "below" : "NOT below");
        if (!found) ok = 0;
        if (!g1_frame_rule(NULL)) { LOG("frame breaks the rule; "); ok = 0; }
    }
    gy_shutdown();
    LOG("after shutdown: style %s, children %d (the app's control); ", GetWindowLongPtrW(h, GWL_STYLE) == st ? "same" : "CHANGED", g1_children(h));
    if (GetWindowLongPtrW(h, GWL_STYLE) != st || g1_children(h) != 1) ok = 0;
    DestroyWindow(h);
    return g1_done(ok);
}

/* --- w_g1_mode_race: the mode race's rule, with a scripted clock (plans/g1.md 3.7; g1_mode_race) ---- */
static int g1_race_img, g1_race_image_frames;
static void g1_race_body(void) {
    w_body();
    gy_text("step %d", g1_step);
    if (g1_race_image_frames) gy_canvas_image(g1_race_img, (gy_rect){ 10, 120, 560, 520 }, 1);   /* the image class */
}
static int g1_race_frames(int n, int stop_mode) {   /* changed frames until the mode is stop_mode (or n) */
    int f;
    for (f = 0; f < n && gy__c.g1.mode != stop_mode; f++) { gy__c.g1.nev = 0; gy__c.g1.ev[0] = 0; g1_step++; gy_begin(); g1_race_body(); gy_end(); g1_pump(); }
    return f;
}
static int t_w_g1_mode_race(void) {
    int ok = 1, f;
    static uint32_t px[64 * 64];
    G1_W_START();
    /* P cheaper: the trial keeps mode P */
    g1_lines[0] = 0; gy_on_log(g1_log_cb, NULL);
    if (!g1_wopen(GY_RENDER_AUTO, 600, 660, "gytest w_g1_mode_race")) { gy_on_log(NULL, NULL); return g1_done(0); }
    gy__c.g1.fake_ms = g1_fake; g1_cost[0] = 9; g1_cost[1] = 0.01f; gy__c.g1.fake_present = 0.01f;
    gy_tiles(0);
    f = g1_race_frames(400, 'P');
    LOG("trial after %d frames (no trial while a seen class has under 8 samples: c_n %d %d %d); ", f, gy__c.g1.cost[0].c_n, gy__c.g1.cost[1].c_n, gy__c.g1.cost[2].c_n);
    f = g1_race_frames(300, 'C');
    LOG("after 300 more frames: mode %c, trial %s; ", gy__c.g1.mode, gy__c.g1.trial.on ? "running" : "decided");
    if (gy__c.g1.mode != 'P' || gy__c.g1.trial.on || !strstr(g1_lines, "GUICy renderer: mode P (the GPU presents): over 256 frames it cost")) { LOG("P did not stay; "); ok = 0; }
    gy__c.g1.fake_ms = NULL;
    gy_shutdown();
    /* a void trial: most of its frames are of a class mode C never measured */
    g1_lines[0] = 0;
    if (!g1_wopen(GY_RENDER_AUTO, 600, 660, "gytest w_g1_mode_race 2")) { gy_on_log(NULL, NULL); return g1_done(0); }
    {   int j; for (j = 0; j < 64 * 64; j++) px[j] = 0xFF000000u | (uint32_t)(j * 2654435761u >> 8); }
    g1_race_img = gy_image_make(64, 64, px, GY_FMT_BGRA_PM);
    gy__c.g1.fake_ms = g1_fake; g1_cost[0] = 9; g1_cost[1] = 0.01f; gy__c.g1.fake_present = 0.01f;
    gy_tiles(0);
    g1_race_image_frames = 0;
    f = g1_race_frames(400, 'P');
    g1_race_image_frames = 1;                  /* the trial's frames: image jobs, never seen in mode C */
    f = g1_race_frames(300, 'C');
    g1_race_image_frames = 0;
    LOG("void trial: mode %c, backoff %d, %s; ", gy__c.g1.mode, gy__c.g1.trial_backoff, strstr(g1_lines, "mode P trial void: ") ? "logged" : "NOT LOGGED");
    if (gy__c.g1.mode != 'C' || gy__c.g1.trial_backoff != 1024 || !strstr(g1_lines, "of 256 frames were of a kind not yet measured in mode C")) ok = 0;
    /* a resize to twice the pixels clears the backoff and the rings */
    {   RECT r = { 0, 0, 600, 1320 };
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        SetWindowPos(gy__c.hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        g1_next();
        LOG("after a resize to %dx%d: backoff %d, c_n %d; ", gy__c.w, gy__c.h, gy__c.g1.trial_backoff, gy__c.g1.cost[1].c_n);
        if (gy__c.g1.trial_backoff != 0) ok = 0;
    }
    gy__c.g1.fake_ms = NULL;
    gy_on_log(NULL, NULL);
    return g1_done(ok);
}

/* --- w_g1_remote: a remote session mid-run drops the device (not a loss), and coming back makes one again
   (plans/g1.md 3.12; the mid-run part of g1_names) ------------------------------------------------------ */
static int g1_remote_on;
static int g1_remote_flip(void) { return g1_remote_on; }
static int t_w_g1_remote(void) {
    int ok = 1, pages = 0, gf;
    G1_W_START();
    g1_lines[0] = 0; gy_on_log(g1_log_cb, NULL);
    g1_remote_on = 0; gy__os.remote = g1_remote_flip;
    if (!g1_wopen(GY_RENDER_HYBRID_P, 500, 300, "gytest w_g1_remote")) { gy__os.remote = gy__remote_session; gy_on_log(NULL, NULL); return g1_done(0); }
    g1_remote_on = 1;
    SendMessageW(gy__c.hwnd, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
    g1_next();
    LOG("remote: state %d, mode %c, lost %d, children %d, %s; ", gy__c.g1.state, gy__c.g1.mode ? gy__c.g1.mode : '-', gy__c.g1.lost, g1_children(gy__c.hwnd),
        strstr(g1_lines, "a remote desktop session started; the CPU draws until it ends") ? "logged" : "NOT LOGGED");
    if (gy__c.g1.state == GY__G1_READY || gy__c.g1.lost || g1_children(gy__c.hwnd) || !strstr(g1_lines, "a remote desktop session started")) ok = 0;
    {   uint32_t *ref = g1_cpu_ref();          /* the frame is the CPU's */
        if (!ref || memcmp(ref, gy__c.px, (size_t)gy__c.w * gy__c.h * 4)) { LOG("the frame differs from the CPU's; "); ok = 0; }
        free(ref);
    }
    g1_remote_on = 0;
    SendMessageW(gy__c.hwnd, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
    if (!g1_wait_ready()) { LOG("no device after the session ended: %s; ", gy_renderer_name()); ok = 0; }
    else {
        gf = gy__c.g1.gpu_frames;
        gy__c.g1.force_path = 1;
        g1_next();
        if (!g1_frame_rule(NULL) || !g1_atlas_equal(&pages) || gy__c.g1.gpu_frames == gf) { LOG("back: the GPU frame or its atlas differs; "); ok = 0; }
        else LOG("back on the local screen: %s, GPU frame and atlas equal (%d pages); ", strstr(g1_lines, "back on the local screen") ? "logged" : "NOT LOGGED", pages);
        if (!strstr(g1_lines, "back on the local screen; the GPU is being set up again")) ok = 0;
    }
    gy__os.remote = gy__remote_session;
    gy_on_log(NULL, NULL);
    return g1_done(ok);
}

/* --- g1_w4_color (W4, plans/w4.md 15.1.7): the colour popup and a hue drag on the GPU against the CPU;
   the image bytes uploaded per frame, measured ---------------------------------------------------------- */
static int64_t g1w4_up0, g1w4_frames;
static void g1w4_scene(int step) {
    gy__cbody L;
    if (step == 0) { w4_os_on(); w4_reset(); W4.cflags = GY_COLOR_ALPHA; gy_input_mouse(-100, -100); g1w4_frames = 0; }
    if (step == 2) { gy_input_mouse(w4_cx(W4.r[0]), w4_cy(W4.r[0])); gy_input_button(0, 1); }
    if (step == 3) gy_input_button(0, 0);
    if (step >= 5) {
        int S = gy__color_fit_s(W4.r[0], GY_COLOR_ALPHA, 0);
        gy__ir pr = w4_pop();
        gy__cbody_lay(&L, pr.x + GY__S.radius, pr.y + GY__S.radius, S, GY_COLOR_ALPHA, 0);
        if (step == 5) { gy_input_mouse(L.hue.x + 2, L.hue.y + 4); gy_input_button(0, 1); }
        else gy_input_mouse(L.hue.x + 2, L.hue.y + 4 + (step - 5) * 5);
        if (step == 6) g1w4_up0 = gy__c.g1.t_img_up;
    }
    w4_ui();
    if (step >= 6) g1w4_frames++;
}
static int t_g1_w4_color(void) {
    int ok;
    G1_AVX2_ONLY();
    if (!g1_hw()) { LOG("SKIP (no hardware GPU); "); return g1_done(1); }
    g1w4_frames = 0;
    ok = g1_compare_run("the colour popup, 20 hue-drag frames", g1w4_scene, 26, 640, 420, GY_RENDER_GPU);
    LOG("uploads during the hue drag: %lld bytes in %lld frames (%lld a frame; the SV image is %d x %d x 4 = %d bytes); ",
        (long long)(gy__c.g1.t_img_up - g1w4_up0), (long long)g1w4_frames, (long long)(g1w4_frames ? (gy__c.g1.t_img_up - g1w4_up0) / g1w4_frames : 0),
        gy__c.pk.ci.sv_px, gy__c.pk.ci.sv_px, gy__c.pk.ci.sv_px * gy__c.pk.ci.sv_px * 4);
    w4_os_off();
    return g1_done(ok);
}
