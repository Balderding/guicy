/* files.c - Windows' own file dialogs (Open, Save, pick a folder) and files dropped from Explorer.
   Each dialog call blocks until it closes and returns 1 with the path, 0 when cancelled, -1 on an error
   (gy_last_error says which). ole32 is loaded only when the first dialog opens.
   Build: clang -O2 files.c -lgdi32 -luser32 (or gcc)
   Run:   files.exe   (or files.exe --render out.bmp: no dialog is opened then) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static char path[1024] = "", said[1100] = "Pick a file, or drop one on this window.";

static void show(const char *what, int r) {
    if (r == 1) snprintf(said, sizeof said, "%s: %s", what, path);
    else if (r == 0) snprintf(said, sizeof said, "%s: cancelled", what);
    else snprintf(said, sizeof said, "%s: error: %s", what, gy_last_error());
}

static void ui(void) {
    int i, n;
    gy_section("Dialogs");
    gy_row(3, NULL);
    if (gy_button("Open...")) show("Open", gy_file_open("Pictures|*.png;*.jpg|All files|*.*", path, sizeof path));
    if (gy_button("Save as...")) { snprintf(path, sizeof path, "notes.txt"); show("Save", gy_file_save("Text|*.txt", path, sizeof path)); }
    if (gy_button("Folder...")) show("Folder", gy_file_folder(path, sizeof path));
    gy_row(0, NULL);
    gy_section("Dropped files");
    n = ex_frame < 0 ? gy_dropped_files() : 0;   /* the first call turns dropping on for the window */
    for (i = 0; i < n; i++) snprintf(said, sizeof said, "Dropped %d file%s, the last: %s", n, n == 1 ? "" : "s", gy_dropped_file(i));
    gy_text_wrap(said);
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 520, 240, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy files", .w = 520, .h = 240 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
