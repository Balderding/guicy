/* docks.c - a toolbar dock whose buttons fold into a » menu, a status bar, and a three-way split
   in one small program.

   Build:   clang -O2 docks.c -lgdi32 -luser32        (or gcc)
   Run:     docks.exe      narrow the window: Export, then Settings, go into the » menu
            docks.exe --render out.bmp   the frame off screen (example_shot.h) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static float tb = 0, sb = 0, sizes[3];
static int saves = 0;

static void ui(void) {
    {
        const gy_item tools[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 2),
                                   GY_ITEM(GY_STRETCH, 1), GY_ITEM_FOLD(GY_AUTO, 0, 1) };
        const gy_item panes[3] = { GY_ITEM_MM(GY_PX, 220, 120, 400), GY_ITEM(GY_STRETCH, 1),
                                   GY_ITEM_MM(GY_PX, 260, 160, 0) };
        gy_dock_begin("toolbar", GY_SIDE_TOP | GY_DOCK_FIXED, &tb, 0);
        gy_items_begin("tools", 5, tools, 0);
        gy_button("Open");
        if (gy_button("Save")) saves++;
        gy_button("Export");
        gy_spacer();
        gy_button("Settings");
        gy_items_end();
        gy_dock_end();
        gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &sb, 0);
        gy_text("Ready. Saved %d times.", saves);
        gy_dock_end();
        gy_splitn("main", GY_H, 3, sizes, panes);
        gy_text("Files");
        gy_pane_next();
        gy_text_wrap("Drag a divider, or Tab to it and use the arrow keys. Double-click a divider: the sizes come back.");
        gy_pane_next();
        gy_text("Properties");
        gy_split_end();
    }
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 900, 560, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy docks", .w = 900, .h = 560 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
