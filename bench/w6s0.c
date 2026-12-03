/* w6s0 - W6's S0 measurement (plans/w6.md "S0 (2026-11-30)"). Spike branch spike/w6-s0 only, never merged.
   Off screen (two gy_offscreen contexts), no window, one thread pinned to one core.

     w6s0            prints W6S0 lines: case, variant, per-run medians (QPC ns and thread cycles)

   Built in two ways from one source:
     without GY__S0_P   variant S: gy__c is today's static; a switch copies the whole gy__c out to the
                        current slot's heap store and the other slot's store in (an SSE2 16-byte loop,
                        and the CRT memcpy for comparison)
     with GY__S0_P      variant P: gy__c is (*gy__cp) (guicy.h spike block); a switch writes the pointer
   Cases (each run repeats the case REPS times and keeps the median; RUNS runs are printed, and
   tools/w6s0.py takes the median of the runs and their spread):
     switch     one switch (a round trip A->B->A, divided by 2), back to back
     pair       one hover frame in A (1920x1080, the benchscene UI, the mouse on/off a button), a switch
                to B, one unchanged frame in B (640x480), a switch back: two switches with a real
                frame's cache traffic between them
     single     the hover frame in A alone (no second context touched): the one-window frame */
#define GUICY_IMPLEMENTATION
#include "../guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emmintrin.h>

#define RUNS 15
#define REPS 200

static double g_ns;                            /* ns per QPC tick */
static int64_t qpc(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
static uint64_t cyc(void) { ULONG64 c = 0; QueryThreadCycleTime(GetCurrentThread(), &c); return c; }
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double med(double *v, int n) { qsort(v, (size_t)n, sizeof *v, cmpd); return v[n / 2]; }

/* --- the scene (examples/benchscene.c's UI) ----------------------------------------------------- */
static int g_clicks, g_pixel, g_tex = 1, g_size = 1;
static gy_rect g_btn;
static void body(void) {
    static const float three[3] = { 160, 160, -1 }, two[2] = { 0.5f, -1 };
    int i;
    gy_text("GUICy %s, kernels: %s.  Clicks: %d", GUICY_VERSION, gy_isa_name(), g_clicks);
    gy_row(3, three);
    if (gy_button("Build")) g_clicks++;
    g_btn = gy_last_rect();
    if (gy_button("Stop")) g_clicks = 0;
    gy_button("Open folder");
    gy_row(2, two);
    gy_check("Pixel look", &g_pixel);
    gy_check("Textures", &g_tex);
    gy_row(3, three);
    if (gy_select("Small", g_size == 0)) g_size = 0;
    if (gy_select("Medium", g_size == 1)) g_size = 1;
    if (gy_select("Large", g_size == 2)) g_size = 2;
    gy_row(0, NULL);
    for (i = 0; i < 20; i++) gy_text("Line %d of a longer panel of text, to give the renderer something to skip.", i + 1);
}
static unsigned g_clock = 1000;
static void frame(void) { gy_input_time(g_clock += 16); gy_begin(); body(); gy_end(); }

/* --- the two ways to hold the current context --------------------------------------------------- */
static int g_cur;
#ifdef GY__S0_P
static gy__ctx *g_slot[2];
static void go(int j) { if (j == g_cur) return; gy__s0_go(g_slot[j]); g_cur = j; }
static const char *g_var = "P";
#else
static gy__ctx *g_store[2];
static int g_use_crt;
/* the named wide copy of w6.md 2.1: SSE2 16-byte moves, four a loop, a byte tail */
GY__NO_BUILTIN("memcpy") static void ctx_copy(void *d, const void *s, size_t n) {
    __m128i *D = (__m128i *)d;
    const __m128i *S = (const __m128i *)s;
    size_t k = n / 64, i;
    for (i = 0; i < k; i++) {
        __m128i a = _mm_loadu_si128(S), b = _mm_loadu_si128(S + 1), c = _mm_loadu_si128(S + 2), e = _mm_loadu_si128(S + 3);
        _mm_storeu_si128(D, a); _mm_storeu_si128(D + 1, b); _mm_storeu_si128(D + 2, c); _mm_storeu_si128(D + 3, e);
        S += 4; D += 4;
    }
    for (i = k * 64; i < n; i++) ((unsigned char *)d)[i] = ((const unsigned char *)s)[i];
}
static void *(*volatile g_memcpy)(void *, const void *, size_t) = memcpy;
static void go(int j) {
    if (j == g_cur) return;
    if (g_use_crt) { g_memcpy(g_store[g_cur], &gy__c, sizeof(gy__ctx)); g_memcpy(&gy__c, g_store[j], sizeof(gy__ctx)); }
    else { ctx_copy(g_store[g_cur], &gy__c, sizeof(gy__ctx)); ctx_copy(&gy__c, g_store[j], sizeof(gy__ctx)); }
    g_cur = j;
}
static const char *g_var = "S";
#endif

static void hover_step(int i) {                /* A's mouse: on the Build button, then off every widget */
    if (i & 1) gy_input_mouse((int)(g_btn.x + 4), (int)(g_btn.y + 4));
    else gy_input_mouse(1900, 1070);
}

static void out(const char *cas, const char *var, const double *ns, const double *cy) {
    int r;
    printf("W6S0 %s %s ns", cas, var);
    for (r = 0; r < RUNS; r++) printf(" %.1f", ns[r]);
    printf(" cyc");
    for (r = 0; r < RUNS; r++) printf(" %.0f", cy[r]);
    printf("\n");
    fflush(stdout);
}

/* one case: RUNS runs of REPS repetitions, each repetition timed, the run's median kept */
typedef void (*rep_fn)(int i);
static void measure(const char *cas, const char *var, rep_fn f, double div) {
    static double t[REPS], c[REPS];
    double ns[RUNS], cy[RUNS];
    int r, i;
    for (i = 0; i < 20; i++) f(i);             /* warm */
    for (r = 0; r < RUNS; r++) {
        for (i = 0; i < REPS; i++) {
            int64_t q0 = qpc();
            uint64_t c0 = cyc();
            f(i);
            c[i] = (double)(cyc() - c0) / div; t[i] = (double)(qpc() - q0) * g_ns / div;
        }
        ns[r] = med(t, REPS); cy[r] = med(c, REPS);
    }
    out(cas, var, ns, cy);
}
static void rep_switch(int i) { (void)i; go(1); go(0); }
static void rep_pair(int i) { hover_step(i); frame(); go(1); frame(); go(0); }
static void rep_single(int i) { hover_step(i); frame(); }

int main(void) {
    LARGE_INTEGER f;
#ifdef GUICY_TILING_FULL
    const char *build = "full";
#else
    const char *build = "default";
#endif
    QueryPerformanceFrequency(&f); g_ns = 1e9 / (double)f.QuadPart;
    SetThreadAffinityMask(GetCurrentThread(), 4);
    /* A: slot 0, 1920x1080 */
    if (!gy_offscreen(1920, 1080)) { printf("gy_offscreen A failed: %s\n", gy_last_error()); return 1; }
    gy_isa_set(GY_ISA_AVX2);
    gy_input_mouse(1900, 1070);
    frame(); frame();
#ifdef GY__S0_P
    g_slot[0] = &gy__c;                        /* gy__c0 */
    g_slot[1] = (gy__ctx *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(gy__ctx));
    if (!g_slot[1]) return 1;
    gy__s0_go(g_slot[1]); g_cur = 1;
#else
    g_store[0] = (gy__ctx *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(gy__ctx));
    g_store[1] = (gy__ctx *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(gy__ctx));
    if (!g_store[0] || !g_store[1]) return 1;
    ctx_copy(g_store[0], &gy__c, sizeof(gy__ctx));
    memset(&gy__c, 0, sizeof(gy__ctx)); g_cur = 1;   /* slot 1 starts zeroed (HEAP_ZERO_MEMORY in W6) */
#endif
    /* B: slot 1, 640x480 */
    if (!gy_offscreen(640, 480)) { printf("gy_offscreen B failed: %s\n", gy_last_error()); return 1; }
    gy_isa_set(GY_ISA_AVX2);
    gy_input_mouse(630, 470);
    frame(); frame();
    go(0);
    printf("W6S0 info build %s variant %s sizeof_gy__ctx %zu\n", build, g_var, sizeof(gy__ctx));
#ifdef GY__S0_P
    measure("switch", "P", rep_switch, 2);
    measure("pair", "P", rep_pair, 1);
    measure("single", "P", rep_single, 1);
#else
    g_use_crt = 0;
    measure("switch", "S-sse2", rep_switch, 2);
    measure("pair", "S-sse2", rep_pair, 1);
    g_use_crt = 1;
    measure("switch", "S-memcpy", rep_switch, 2);
    measure("pair", "S-memcpy", rep_pair, 1);
    measure("single", "S", rep_single, 1);
#endif
    return 0;
}
