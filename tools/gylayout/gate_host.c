/* gate_host.c - the app side of gylayout's gate: a program built from a layout's generated C that
   draws it the way gylayout draws its canvas (gyl_shot.h), so the two pictures can be compared.

   The check script (tools/gylayout_check.py) writes gate_layout.h beside the generated files:
       #include "settings.h"
       typedef settings_state gate_state;
       #define gate_setup settings_setup
       #define gate_frame settings_frame
   and builds: clang -I<that folder> -I<repo> gate_host.c <folder>/settings.c -lgdi32 -luser32

   Run:  gate_host.exe --shot OUT.png W H     the picture, off screen, no window
         gate_host.exe                        the layout in a window (to try the generated code by hand) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gyl_shot.h"
#include "gate_layout.h"

static gate_state st;
static void host_setup(void *u) { gate_setup((gate_state *)u); }
static void host_frame(void *u) { gate_frame((gate_state *)u); }

int main(int argc, char **argv) {
    int ok;
    {   char **u = gyl_utf8_argv(&argc);       /* the picture's path as UTF-8, as gyl_write_png takes it */
        if (u) argv = u;
    }
    if (argc == 5 && !strcmp(argv[1], "--shot")) {
        if (!gyl_shot_frames(atoi(argv[3]), atoi(argv[4]), 1, host_setup, host_frame, &st)) { fprintf(stderr, "gate_host: %s\n", gy_last_error()); return 1; }
        ok = gyl_write_png(argv[2], gy_pixels(), gy_width(), gy_height());
        gy_shutdown();
        if (!ok) { fprintf(stderr, "gate_host: could not write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (argc != 1) { fprintf(stderr, "usage: gate_host [--shot OUT.png W H]\n"); return 2; }
    if (!gy_open(&(gy_desc){ .title = "gylayout gate", .w = 900, .h = 600 })) return 1;
    gate_setup(&st);
    while (gy_frame()) gate_frame(&st);
    gy_shutdown();
    return 0;
}
