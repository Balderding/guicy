/* anim.c - an animation tour: every kind of motion GUICy has, and the switch that turns it down or off.
     motion level   Full: everything moves. Reduced: fades and colour changes only, nothing moves or grows.
                    Off: every change instant (as GUICy 0.9). Windows' "Animation effects" off counts as Off.
     tween          a value eases to a new target (gy_tween, with a curve from GY_EASE_*)
     spring         a value on a damped spring (gy_spring): zeta 1 settles, 0.5 bounces
     colour         a colour fades between theme colours (gy_tween_color)
     shared move    the same thing drawn in a new place flies there (gy_connect)
     count          a number counts up to its new value (gy_count)
     busy           a spinner and a busy bar, or a skeleton placeholder while they are off
   Frames run only while something moves: an idle tour draws nothing.
   Build: clang -O2 anim.c -lgdi32 -luser32 (or gcc)
   Run:   anim.exe   (or anim.exe --render out.bmp) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static int level = GY_MOTION_FULL, right, side, total = 120, busy;

static void ui(void) {
    static const char *const levels[3] = { "Off", "Full", "Reduced" };   /* = GY_MOTION_OFF, FULL, REDUCED */
    const gy_theme *t = gy_theme_get();
    gy_rect box;
    float x;
    gy_section("Motion level");
    gy_row(3, NULL);
    if (gy_radios(levels, 3, &level) && ex_frame < 0) gy_motion(level);   /* a --render run keeps motion off */
    gy_row(0, NULL);
    gy_text("In force now: %s", levels[gy_motion_level()]);

    gy_section("Tween and spring");
    if (gy_button("Move")) right = !right;
    gy_row_h(28);
    gy_spacer();                               /* an empty 28-DIP strip to draw a dot in */
    box = gy_last_rect();
    x = gy_tween("dot", right ? 1.0f : 0.0f, GY_MS_SLOW, GY_EASE_STANDARD, NULL);
    gy_canvas_rect((gy_rect){ box.x + x * (box.w - 24), box.y + 2, 24, 24 }, t->accent, 4);
    gy_spacer();
    box = gy_last_rect();
    x = gy_spring("bouncy", right ? 1.0f : 0.0f, 400, 0.5f, NULL);   /* zeta 0.5: it swings past, then back */
    gy_canvas_rect((gy_rect){ box.x + x * (box.w - 24), box.y + 2, 24, 24 }, t->warn, 12);
    gy_row_h(0);

    gy_section("Colour and shared move");
    if (gy_button("Swap side")) side = !side;
    gy_row(2, NULL);
    gy_spacer(); box = gy_last_rect();         /* two empty cells; the chip is drawn in one of them */
    gy_spacer(); if (side) box = gy_last_rect();
    {   /* gy_connect: the chip drawn at a new rect flies there from where it was drawn before */
        gy_rect c = gy_connect("chip", (gy_rect){ box.x, box.y, 120, box.h });
        gy_canvas_rect(c, gy_tween_color("chipc", side ? t->heading : t->accent, GY_MS_NORMAL, NULL), 4);
    }
    gy_row(0, NULL);

    gy_section("Count and busy");
    if (gy_button("Add 1,000")) total += 1000;
    gy_text("Total: %d", gy_count("total", total, GY_MS_SLOW));
    gy_switch("Busy", &busy);
    if (busy) { gy_spinner("Working..."); gy_progress_busy(); }   /* these loop: frames run while they show */
    else gy_skeleton(0, 18);
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 560, 640, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy animation tour", .w = 560, .h = 640 })) return 1;
    gy_motion(level);
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
