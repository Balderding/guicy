/* manualtest.c - the 0.9 hand test: the things only a real screen shows (X:/guicy/work/MANUAL-TEST-0.9.md).
   The real Open, Save and folder dialogs (with a suggested save name), files dragged in from Explorer, the
   real clipboard (text and pictures), the caret that Windows Magnifier follows, the live light/dark switch
   with GY_THEME_SYSTEM, and the dark title bar.
   Build: clang -O2 -mwindows manualtest.c -lgdi32 -luser32 (or gcc), from a folder with guicy.h. */
#define GUICY_IMPLEMENTATION
#include "guicy.h"

static char last[1024] = "(nothing yet)";
static void said(const char *what, int r, const char *path) {
    const char *how = r == 1 ? path : r == 0 ? "(cancelled)" : gy_last_error();
    int i = 0, j = 0;
    while (what[i] && j < (int)sizeof last - 4) last[j++] = what[i++];
    last[j++] = ':'; last[j++] = ' ';
    for (i = 0; how[i] && j < (int)sizeof last - 1; i++) last[j++] = how[i];
    last[j] = 0;
}

int main(void) {
    static char path[1024], name[256] = "my notes.txt", text[256] = "Type here, then copy or paste";
    static char drops[8][512];
    static uint32_t px[64 * 64];
    int ndrop = 0, mode = GY_THEME_SYSTEM, pasted = 0, pw = 0, ph = 0, made = 0, x, y, i;
    for (y = 0; y < 64; y++)                   /* a picture to copy: navy to gold stripes, a white square */
        for (x = 0; x < 64; x++) {
            uint32_t c = ((x / 8) & 1) ? 0xFF1E3478u : 0xFFE6BE5Au;
            if (x >= 24 && x < 40 && y >= 24 && y < 40) c = 0xFFFFFFFFu;
            px[y * 64 + x] = c;               /* BGRA: 0xAARRGGBB */
        }
    if (!gy_open(&(gy_desc){ .title = "GUICy 0.9 manual test", .w = 720, .h = 640 })) return 1;
    gy_theme_mode(mode);
    while (gy_frame()) {
        int n = gy_dropped_files();
        if (!made) made = gy_image_make(64, 64, px, GY_FMT_BGRA);
        gy_theme_mode(mode);                   /* every frame: SYSTEM follows Windows' app mode live */

        gy_text("A. File dialogs");
        if (gy_button("1. Open a file...")) { path[0] = 0; said("Open", gy_file_open("Text|*.txt|All files|*.*", path, (int)sizeof path), path); }
        if (gy_button("2. Save as (suggests the name below)...")) {
            for (i = 0; name[i] && i < (int)sizeof path - 1; i++) path[i] = name[i];
            path[i] = 0;
            said("Save", gy_file_save("Text|*.txt|All files|*.*", path, (int)sizeof path), path);
        }
        gy_edit("Suggested save name", name, (int)sizeof name);
        if (gy_button("3. Pick a folder...")) { path[0] = 0; said("Folder", gy_file_folder(path, (int)sizeof path), path); }
        gy_text("Last result: %s", last);

        gy_text("B. Drop files here from Explorer");
        if (n > 0) { ndrop = n < 8 ? n : 8; for (i = 0; i < ndrop; i++) { const char *f = gy_dropped_file(i); int k; for (k = 0; f[k] && k < 511; k++) drops[i][k] = f[k]; drops[i][k] = 0; } }
        if (!ndrop) gy_text("%s", "(no files dropped yet)");
        else { gy_text("%d file(s) dropped:", n > 0 ? n : ndrop); for (i = 0; i < ndrop; i++) gy_text("  %s", drops[i]); }

        gy_text("C. Clipboard and caret (Magnifier follows the caret in this box)");
        gy_edit("Text", text, (int)sizeof text);
        if (gy_button("4. Copy the text")) gy_clipboard_set(text);
        if (gy_button("5. Paste text into the box")) {
            const char *c = gy_clipboard_get();
            for (i = 0; c[i] && i < (int)sizeof text - 1; i++) text[i] = c[i];
            text[i] = 0;
        }
        if (gy_button("6. Copy the striped picture")) said("Copy picture", gy_clipboard_image_set(made), "copied");
        if (gy_button("7. Paste a picture")) {
            int img = gy_clipboard_image_get();
            if (img) { if (pasted) gy_image_free(pasted); pasted = img; gy_image_size(img, &pw, &ph); said("Paste picture", 1, "pasted"); }
            else said("Paste picture", -1, "");
        }
        gy_image(made, 64, 64);
        if (pasted) { gy_text("Pasted picture: %d x %d pixels", pw, ph); gy_image(pasted, pw > 200 ? 200 : pw, pw > 200 ? ph * 200 / pw : ph); }

        gy_text("D. Theme and title bar (now %s)", gy_theme_light() ? "light" : "dark");
        gy_radio("8. Follow Windows (GY_THEME_SYSTEM)", &mode, GY_THEME_SYSTEM);
        gy_radio("9. Dark", &mode, GY_THEME_DARK);
        gy_radio("10. Light", &mode, GY_THEME_LIGHT);
    }
    if (pasted) gy_image_free(pasted);
    gy_shutdown();
    return 0;
}
