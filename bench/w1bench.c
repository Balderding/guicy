/* w1bench - BENCH.md's W1 section (plans/w1.md 4, "BENCH.md gets a W1 section"): a table at 1080p,
   off screen, AVX2. Every figure is the median of 31 runs, in ms (per-cell figures in ns).

     w1bench            prints the tables (markdown)

   Runs hidden (a console program, no window), about 30 s. */
#define GUICY_IMPLEMENTATION
#include "../guicy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RUNS 31
static double qpc(void) { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart * 1000.0 / (double)f.QuadPart; }
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double median(double *v, int n) { qsort(v, (size_t)n, sizeof *v, cmpd); return v[n / 2]; }

static gy_column cols[64];
static gy_table t;
static unsigned char *sel;
static int *order;
static int ncols = 5, cut, nrows;
static double t_table;                        /* this frame's time inside gy_table_begin .. gy_table_end */
static unsigned now = 1000;

static void ui(void) {
    int i, k;
    char b[64];
    double t0;
    gy_begin();
    gy_text("w1bench");
    t0 = qpc();
    gy_table_begin("bench", &t, 0);
    for (i = t.first; i <= t.last; i++) {
        int d = t.order ? t.order[i] : i;
        gy_table_row(i);
        for (k = 0; k < ncols; k++) {
            if (cut) snprintf(b, sizeof b, "cell %d of row %d, a text far too long for its column", k, d);
            else snprintf(b, sizeof b, "%d.%d", d, k);
            gy_table_text("%s", b);
        }
    }
    gy_table_end();
    t_table = qpc() - t0;
    gy_end();
}
static void frame(void) { gy_input_time(now += 16); ui(); }
static void settle(void) { int k = 0; while (gy__c.passes > 0 && k < 4) { gy__c.passes--; frame(); k++; } }

static void setup(int n, int nc, int w, int h, float colw, int shuffled) {
    int i, k;
    gy_shutdown();
    gy_offscreen(w, h);
    gy_isa_set(GY_ISA_AVX2);
    gy_scale_set(1);
    nrows = n; ncols = nc;
    for (k = 0; k < nc; k++) { cols[k].label = "Column"; cols[k].w = colw; cols[k].min = 0; cols[k].def = colw; cols[k].flags = GY_COLUMN_SORT; }
    free(sel); free(order);
    sel = (unsigned char *)calloc((size_t)n, 1);
    order = (int *)malloc(sizeof(int) * (size_t)n);
    for (i = 0; i < n; i++) order[i] = i;
    if (shuffled) { unsigned r = 12345; for (i = n - 1; i > 0; i--) { int j, s; r = r * 1103515245u + 12345u; j = (int)((r >> 4) % (unsigned)(i + 1)); s = order[i]; order[i] = order[j]; order[j] = s; } }
    gy_table_init(&t, cols, nc, n, GY_TABLE_MULTI);
    t.frozen = 1; t.sel = sel; t.order = shuffled ? order : NULL;
    gy_input_mouse(-100, -100);
    frame(); frame();
    gy__c.kfocus = gy__c.tb.bid;              /* the body has the keys */
    frame();
}
/* one action, 31 times: the frame of the input and its settle pass */
typedef void (*act_fn)(int run);
static double timed(act_fn f, double *tab) {
    double v[RUNS], vt[RUNS];
    int r;
    for (r = 0; r < RUNS; r++) {
        double t0 = qpc(), tt;
        f(r);
        frame(); tt = t_table; settle();
        v[r] = qpc() - t0; vt[r] = tt;
    }
    if (tab) *tab = median(vt, RUNS);
    return median(v, RUNS);
}
static void a_none(int r) { (void)r; }
static void a_hover(int r) { gy_input_mouse(200, gy__c.tb.in.y + 10 + (r & 1) * gy__c.tb.pitch); }
static void a_pgdn(int r) { (void)r; gy_input_key(GY_KEY_PGDN, 1); gy_input_key(GY_KEY_PGDN, 0); }
static void a_ctrl_a(int r) { (void)r; gy_input_key(GY_KEY_CTRL, 1); gy_input_key('A', 1); gy_input_key('A', 0); gy_input_key(GY_KEY_CTRL, 0); }
static void a_shift_end(int r) {
    (void)r;
    t.cursor = t.anchor = 0; gy__state(gy__c.tb.bid)->f0 = 0;
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_END, 1); gy_input_key(GY_KEY_END, 0); gy_input_key(GY_KEY_SHIFT, 0);
}
static void a_page(int r) { gy_input_mouse(400, gy__c.tb.in.y + 10); gy_input_wheel_x(r & 1 ? -1.0f : 1.0f); }
static void a_end(int r) { gy_input_key(r & 1 ? GY_KEY_HOME : GY_KEY_END, 1); gy_input_key(r & 1 ? GY_KEY_HOME : GY_KEY_END, 0); }

int main(void) {
    static const struct { const char *name; act_fn f; } acts[6] = { { "unchanged frame", a_none }, { "hover move (row to row)", a_hover },
        { "PgDn", a_pgdn }, { "Ctrl+A (memset)", a_ctrl_a }, { "Shift+End (range)", a_shift_end }, { "sideways page (wheel_x)", a_page } };
    double a[6][2], tb[6][2], v;
    int i, s, vis;
    printf("## w1bench (1920x1080, AVX2, median of %d, ms)\n\n", RUNS);
    for (s = 0; s < 2; s++) {
        setup(s ? 100000 : 100, 8, 1920, 1080, 260, 0);   /* 8 columns: one is behind the » */
        for (i = 0; i < 6; i++) a[i][s] = timed(acts[i].f, &tb[i][s]);
    }
    vis = t.last - t.first + 1;
    printf("| action | 100 rows | 100,000 rows | of it in the table (100,000) |\n|---|---|---|---|\n");
    for (i = 0; i < 6; i++) printf("| %s | %.3f | %.3f | %.3f |\n", acts[i].name, a[i][0], a[i][1], tb[i][1]);
    printf("\n%d rows on screen x 8 columns; the table's own time per frame with no input: %.3f ms, %.0f visible rows per ms\n\n", vis, tb[0][1], vis / tb[0][1]);
    printf("| 10,000,000 rows | identity order | shuffled order |\n|---|---|---|\n");
    {   double ca[2], se[2];
        for (s = 0; s < 2; s++) { setup(10000000, 5, 1920, 1080, 200, s); ca[s] = timed(a_ctrl_a, NULL); se[s] = timed(a_shift_end, NULL); }
        printf("| Ctrl+A (memset) | %.3f | %.3f |\n| Shift+End (range) | %.3f | %.3f |\n\n", ca[0], ca[1], se[0], se[1]);
        setup(100000, 5, 1920, 1080, 200, 1);
        printf("100,000 rows, shuffled: Ctrl+A %.3f ms, Shift+End %.3f ms\n\n", timed(a_ctrl_a, NULL), timed(a_shift_end, NULL));
    }
    printf("| per frame, no input, the table only | 5 columns | 64 columns |\n|---|---|---|\n");
    {   double n5, n64;
        setup(100000, 5, 1920, 1080, 200, 0); timed(a_none, &n5);
        setup(100000, 64, 1920, 1080, 40, 0); timed(a_none, &n64);
        printf("| gy_table_begin .. gy_table_end with the cells | %.3f ms | %.3f ms |\n\n", n5, n64); }
    {   double fit, allcut;                    /* 40 rows x 5 columns = 200 cells */
        setup(1000, 5, 1100, 40 * 28 + 120, 200, 0); timed(a_none, &fit);
        vis = t.last - t.first + 1;
        cut = 1; timed(a_none, &allcut); cut = 0;
        printf("| per cell (%d rows x 5 columns) | fitting | all cut |\n|---|---|---|\n| ns per cell | %.0f | %.0f |\n\n", vis, fit * 1e6 / (vis * 5), allcut * 1e6 / (vis * 5)); }
    gy_shutdown();
    gy_offscreen(1920, 1080); gy_isa_set(GY_ISA_AVX2); gy_scale_set(2);
    nrows = 50000000; ncols = 5;
    gy_table_init(&t, cols, 5, nrows, 0); t.frozen = 1;
    gy_input_mouse(-100, -100); frame(); frame(); gy__c.kfocus = gy__c.tb.bid; frame();
    v = timed(a_end, NULL);
    printf("End / Home on 50,000,000 rows at scale 2: %.3f ms (last row %d)\n", v, t.last);
    gy_shutdown();
    free(sel); free(order);
    return 0;
}
