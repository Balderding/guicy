/* toasts.c - the ways to tell the user something: a toast (a short note at the bottom right that never
   takes the focus), a popup menu (right-click), a modal dialog, a tooltip-like hint and an inline status.
   With motion on they slide and fade; motion off (gy_motion(0)) shows them at once.
   Build: clang -O2 toasts.c -lgdi32 -luser32 (or gcc)
   Run:   toasts.exe   (or toasts.exe --render out.bmp: it shows a toast and the modal) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static int deleted, n;
static char why[64] = "";

static void ui(void) {
    gy_section("Toasts");
    if (gy_button("Saved") || ex_frame == 0) gy_toast("Saved notes.txt", 3000);
    if (gy_button("Three at once")) { gy_toast("One", 0); gy_toast("Two", 0); gy_toast("Three", 0); }
    gy_text("%d toast%s showing", gy_toast_count(), gy_toast_count() == 1 ? "" : "s");

    gy_section("Popup");
    if (gy_button("Options...")) gy_popup_open("opts");
    {   gy_rect b = gy_last_rect();             /* the popup opens under its button */
        if (gy_popup_begin("opts", (gy_rect){ b.x, b.y + b.h, 180, 0 })) {
            if (gy_menu_item("Rename")) { gy_toast("Rename picked", 0); gy_popup_close(); }
            if (gy_menu_item("Duplicate")) { n++; gy_popup_close(); }
            gy_popup_end();
        }
    }

    gy_section("Modal dialog");
    if (gy_button("Delete...") || ex_frame == 0) gy_modal_open("del");
    if (gy_modal_begin("del", "Delete the file?", 320, 0)) {
        gy_text_wrap("notes.txt goes to the Recycle Bin. You can type why, if you like.");
        gy_field("##why", why, sizeof why, 0, "Why (not needed)");
        if (gy_button_accent("Delete")) { deleted++; gy_modal_close(); gy_toast("Deleted notes.txt", 0); }
        if (gy_button("Cancel")) gy_modal_close();
        gy_modal_end();
    }
    gy_text("Deleted %d, duplicated %d.", deleted, n);
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 560, 400, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy toasts and popups", .w = 560, .h = 400 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
