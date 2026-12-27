/* example_shot.h - the "--render" run every example in this folder has (new in 1.0).

       example.exe --render OUT.bmp [light]

   draws the example's UI off screen (no window) for a few frames, at scale 1, with the mouse outside,
   a fixed clock and motion off, writes the last frame as a BMP and prints its hash. tools/examples_check.py
   builds each example, runs this and compares the hash with examples/golden.txt. The hash is the same
   FNV-1a 64 as bindings/rust/examples/hello.rs prints (width, height, then the pixels' bytes).

   Use it like this, after guicy.h:

       static void ui(void) { ...the widgets of one frame... }
       int main(int argc, char **argv) {
           int r = ex_render(argc, argv, 640, 400, ui);
           if (r >= 0) return r;             // it was a --render run
           ...gy_open and the gy_frame loop, calling ui()...
       }

   ex_frame is -1 in a window, and 0, 1, 2, ... in a --render run: an example may use it to do on its
   first frame what a user would click (open a popup, show a toast) so the picture shows it. */
#ifndef EXAMPLE_SHOT_H
#define EXAMPLE_SHOT_H
#include <stdio.h>
#include <string.h>

static int ex_frame = -1;
enum { EX_FRAMES = 6 };

static unsigned long long ex_hash(void) {
    unsigned long long x = 1469598103934665603ull;
    const unsigned char *p = (const unsigned char *)gy_pixels();
    size_t n = (size_t)gy_width() * (size_t)gy_height() * 4, i;
    x = (x ^ (unsigned long long)gy_width()) * 1099511628211ull;
    x = (x ^ (unsigned long long)gy_height()) * 1099511628211ull;
    for (i = 0; p && i < n; i++) x = (x ^ p[i]) * 1099511628211ull;
    return x;
}

/* -1: not a --render run (go on and open the window); else the exit code */
static int ex_render(int argc, char **argv, int w, int h, void (*ui)(void)) {
    int i;
    if (argc < 3 || strcmp(argv[1], "--render")) return -1;
    if (!gy_offscreen(w, h)) { printf("render: no off-screen frame\n"); return 1; }
    gy_scale_mode(GY_SCALE_FIXED);
    gy_scale_set(1.0f);
    gy_motion(GY_MOTION_OFF);                   /* a settled picture: the same as with motion, once at rest */
    if (argc > 3 && !strcmp(argv[3], "light")) gy_theme_mode(GY_THEME_LIGHT);
    gy_input_mouse(-100, -100);
    for (i = 0; i < EX_FRAMES; i++) {
        ex_frame = i;
        gy_input_time(1000u + 16u * (unsigned)i);
        gy_begin();
        ui();
        gy_end();
    }
    if (!gy_shot(argv[2])) { printf("render: could not write %s\n", argv[2]); return 1; }
    printf("render %016llx %dx%d %s\n", ex_hash(), gy_width(), gy_height(), argv[2]);
    gy_shutdown();
    return 0;
}
#endif
