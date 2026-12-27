/* hello.c - the smallest GUICy program. Build: clang -O2 hello.c -lgdi32 -luser32 (or gcc).
   Run:   hello.exe                     a window with a button
          hello.exe --render out.bmp    the same frame off screen into out.bmp (see example_shot.h) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static int clicks;

/* one frame of the UI: GUICy is immediate mode, so this runs every frame and draws what it says */
static void ui(void) {
    gy_text("Clicked %d times", clicks);
    if (gy_button("Click me")) clicks++;
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 320, 120, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "Hello", .w = 320, .h = 120 })) return 1;
    while (gy_frame()) ui();          /* gy_frame sleeps until there is input: an idle app draws nothing */
    gy_shutdown();
    return 0;
}
