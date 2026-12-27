/* charts.c - GUICy's charts (new in 1.0): a live line in a ring buffer, bars, and a 1,000,000-point line.
   Wheel: zoom about the mouse. Drag: pan. Double-click: the whole data. Click a legend entry: hide or show it.
   Build: clang -O2 charts.c -lgdi32 -luser32 (or gcc). */
#define GUICY_PLOT
#define GUICY_IMPLEMENTATION
#include "guicy.h"

#define BIG 1000000
static float big[BIG], lx[600], ly[600], ly2[600];

int main(void) {
    static const float bx[6] = { 1, 2, 3, 4, 5, 6 }, b1[6] = { 4, 7, 5, 9, 6, 8 }, b2[6] = { 3, 5, 6, 7, 4, 6 };
    gy_plot_ring live, live2;
    unsigned s = 1;
    float y = 0, t = 0, w = 50;
    int i;
    for (i = 0; i < BIG; i++) { s = s * 1664525u + 1013904223u; y += (float)((int)(s >> 22) - 512) / 512.0f; big[i] = y; }
    gy_plot_ring_init(&live, lx, ly, 600);
    gy_plot_ring_init(&live2, NULL, ly2, 600);
    if (!gy_open(&(gy_desc){ .title = "Charts", .w = 900, .h = 760 })) return 1;
    while (gy_frame()) {
        s = s * 1664525u + 1013904223u;
        w += (float)((int)(s >> 24) - 128) / 64.0f;
        gy_plot_ring_push(&live, t, w);
        gy_plot_ring_push(&live2, 0, w * 0.5f + 20);
        t += 0.05f;
        gy_text("A live line (600 newest points, two y axes)");
        gy_plot_begin("live", 220, GY_PLOT_LOCK_Y);
        gy_plot_axes("seconds", "value", "half");
        gy_plot_ring_series("value", GY_PLOT_AREA, &live, 0);
        gy_plot_ring_series("half", GY_PLOT_LINE, &live2, GY_PLOT_Y2);
        gy_plot_end();
        gy_plot_begin("bars", 180, 0);
        gy_plot_bars("this year", bx, b1, 6, 0);
        gy_plot_bars("last year", bx, b2, 6, 0);
        gy_plot_end();
        gy_plot_begin("big", 0, 0);
        gy_plot_axes("index", "1,000,000 points", NULL);
        gy_plot_line("random walk", NULL, big, BIG, 0);
        gy_plot_end();
        gy_animate(50);                       /* the live data: a new point every 50 ms */
    }
    gy_shutdown();
    return 0;
}
