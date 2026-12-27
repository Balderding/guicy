/* ide.c - a dock IDE: a menu bar, then tiles (Files, Editor, Output, Outline) that the user drags by their
   titles into new places, tabs together, floats (Alt+F2) or swaps with the keys; a status bar at the bottom.
   With motion on (gy_motion), a dragged tile follows the cursor as a card and flies into its slot, and a
   key that swaps tiles slides them. View > Motion turns that off.
   Build: clang -O2 ide.c -lgdi32 -luser32 (or gcc)
   Run:   ide.exe   (or ide.exe --render out.bmp) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static char text[4096] =
    "#include \"guicy.h\"\n\nint main(void) {\n    if (!gy_open(&(gy_desc){ .title = \"Hi\" })) return 1;\n"
    "    while (gy_frame()) gy_text(\"Hello\");\n    return 0;\n}\n";
static gy_textdoc doc;
static int file = 0, motion_on = 1, builds;
static float status_h;
static const char *files[5] = { "main.c", "guicy.h", "build.cmd", "README.md", "notes.txt" };

static void menus(void) {
    if (!gy_menubar_begin()) return;
    if (gy_menu_begin("File")) {
        gy_menu_item("New");
        gy_menu_item("Open...");
        gy_menu_divider();
        gy_menu_item("Exit");
        gy_menu_end();
    }
    if (gy_menu_begin("Build")) { if (gy_menu_item("Build all")) builds++; gy_menu_end(); }
    if (gy_menu_begin("View")) {
        if (gy_menu_check("Motion", &motion_on)) gy_motion(motion_on ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_menu_end();
    }
    gy_menubar_end();
}

static void ui(void) {
    int i;
    if (!doc.buf) { doc.buf = text; doc.cap = sizeof text; doc.len = -1; }
    menus();                                   /* the menu bar first: the tiles start under it */
    gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &status_h, 0);
    gy_text("%s  |  %d build%s  |  Alt+Shift+arrows swap tiles", files[file], builds, builds == 1 ? "" : "s");
    gy_dock_end();
    /* each gy_tile is a part of the tool; the first time, GUICy places them itself */
    if (gy_tile("Files")) for (i = 0; i < 5; i++) if (gy_select(files[i], file == i)) file = i;
    if (gy_tile("Editor")) gy_textbox("code", &doc, 0, 0);
    if (gy_tile("Output")) {
        if (gy_button("Build")) builds++;
        gy_text("%d build%s, 0 errors.", builds, builds == 1 ? "" : "s");
    }
    if (gy_tile("Outline")) { gy_text("main()"); gy_text("  gy_open"); gy_text("  gy_frame"); }
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 900, 560, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy IDE", .w = 900, .h = 560 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
