/* gyicons - GUICy's pixel icon editor, made with GUICy.

   Build:   clang -O2 gyicons.c -lgdi32 -luser32        (or gcc; build.cmd builds build\gyicons.exe)
   Run:     gyicons.exe [FILE.gyi]          the editor (it starts with the built-in set, then FILE if given)
            gyicons.exe --shot OUT.png W H  draws the main page off screen, writes a PNG, exits (no window)
            gyicons.exe --export [IN.gyi] OUT.h   writes the C table (the built-in set, then IN if given), exits

   It edits GUICy's pixel icons (GY_PIX_*): a 16 x 16 grid per icon, a preview at 100, 200 and 300 % and beside a
   text label, the names with a search, and each icon's origin: "raygui" (raygui's picture, as it came),
   "raygui-changed" (raygui's picture, edited here) or "own" (drawn here). A counter shows how many icons still
   come from raygui; raygui's notice can leave GUICy only when that count is 0. Files: .gyi (text, see guicy.h)
   to load and save, and a C table to export. It runs from an empty folder and needs no other file.

   The built-in set is raygui's icons, by Ramon Santamaria (raysan5), https://github.com/raysan5/raygui, under
   the zlib/libpng licence (see LICENSE-raygui-icons.txt), included for testing until GUICy has its own set.

   Keys (outside the text fields): see the "gyicons keys" section of README.md, or F1. */
#define GUICY_RAYGUI_ICONS                     /* the editor starts from raygui's set */
#define GUICY_IMPLEMENTATION
#include "../guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <shellapi.h>

static const char RAYGUI_NOTICE[] =
    "The built-in pixel icons are raygui's, by Ramon Santamaria (raysan5),\n"
    "https://github.com/raysan5/raygui, included for testing until GUICy has its own set.\n"
    "raygui 5.0, commit 020a61bebcbe288b4414de3416e219ef40af847a. Its licence:\n"
    "\n"
    "LICENSE: zlib/libpng\n"
    "\n"
    "Copyright (c) 2014-2026 Ramon Santamaria (@raysan5)\n"
    "\n"
    "This software is provided \"as-is\", without any express or implied warranty. In no event\n"
    "will the authors be held liable for any damages arising from the use of this software.\n"
    "\n"
    "Permission is granted to anyone to use this software for any purpose, including commercial\n"
    "applications, and to alter it and redistribute it freely, subject to the following restrictions:\n"
    "\n"
    "  1. The origin of this software must not be misrepresented; you must not claim that you\n"
    "  wrote the original software. If you use this software in a product, an acknowledgment\n"
    "  in the product documentation would be appreciated but is not required.\n"
    "\n"
    "  2. Altered source versions must be plainly marked as such, and must not be misrepresented\n"
    "  as being the original software.\n"
    "\n"
    "  3. This notice may not be removed or altered from any source distribution.\n";

static const char *const KEYS[] = {
    "Up / Down        the previous / next icon in the list",
    "Left click       paint a pixel (it starts as the opposite of the first one)",
    "Right click      clear a pixel",
    "Delete           clear the icon",
    "I                invert",
    "H / V            flip left-right / top-bottom",
    "Shift+arrows     move the picture one pixel",
    "R                put raygui's picture back",
    "O                mark the icon as your own",
    "Ctrl+Z / Ctrl+Y  undo / redo",
    "Ctrl+O / Ctrl+S  load / save the .gyi file",
    "Ctrl+E           export the C table",
    "F1               about, credits and these keys",
};

/* --- the state ---------------------------------------------------------------------------------------- */
static int cur = GY_PIX_FIRST;                 /* the icon being edited */
static char search[64], path[MAX_PATH * 3] = "icons.gyi", cpath[MAX_PATH * 3] = "icons_gy.h", status[300 + MAX_PATH * 3];   /* UTF-8: up to 3 bytes a UTF-16 unit */
static uint16_t orig[GY_PIX_COUNT][16];        /* the built-in pictures (raygui's), to tell changed from unchanged */
static int orig_src[GY_PIX_COUNT];
static int list[GY_PIX_COUNT], nlist;          /* the icons the search shows */
static float split_pos = 300;
static int paint_val = -1;                     /* while a left drag paints: the value it paints */
#define UNDO 128
static struct { int id, src; uint16_t rows[16]; } undo[UNDO];   /* the state before each change */
static int nundo, nredo;
static struct { int id, src; uint16_t rows[16]; } redo[UNDO];

static int ci(const char *a, const char *b) {  /* b occurs in a, ignoring case */
    size_t i, j;
    for (i = 0; a[i]; i++) {
        for (j = 0; b[j] && a[i + j]; j++) {
            char x = a[i + j], y = b[j];
            if (x >= 'a' && x <= 'z') x = (char)(x - 32);
            if (y >= 'a' && y <= 'z') y = (char)(y - 32);
            if (x != y) break;
        }
        if (!b[j]) return 1;
    }
    return !b[0];
}
static void filter(void) {
    int i;
    nlist = 0;
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) if (ci(gy_icon_name(i), search)) list[nlist++] = i;
}
static const char *src_name(int s) { return s == GY_PIX_SRC_RAYGUI ? "raygui" : s == GY_PIX_SRC_CHANGED ? "raygui-changed" : s == GY_PIX_SRC_OWN ? "own" : "empty"; }
static void counts(int *ray, int *chg, int *own, int *none) {
    uint16_t r[16];
    int i;
    *ray = *chg = *own = *none = 0;
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) {
        int s = gy_icon_get(i, r);
        if (s == GY_PIX_SRC_RAYGUI) (*ray)++; else if (s == GY_PIX_SRC_CHANGED) (*chg)++; else if (s == GY_PIX_SRC_OWN) (*own)++; else (*none)++;
    }
}

/* every change goes through here: the undo copy, then the origin follows the picture. A paint stroke (one press
   held across the grid) keeps one undo copy, taken at its first pixel: in_stroke says one is taken */
static int in_stroke, stroke_id, painting;   /* painting: the grid's own change (a key mid-stroke is a step) */
static void change(int id, const uint16_t *rows, int force_src) {
    uint16_t old[16];
    int s = gy_icon_get(id, old), k = id - GY_PIX_FIRST, n;
    if (!painting || !in_stroke || id != stroke_id) {
        if (!painting) in_stroke = 0;          /* a key's change ends the stroke: its next pixel is a step of its own */
        if (nundo == UNDO) { memmove(undo, undo + 1, sizeof undo[0] * (UNDO - 1)); nundo--; }
        undo[nundo].id = id; undo[nundo].src = s; memcpy(undo[nundo].rows, old, sizeof old); nundo++; nredo = 0;
    }
    if (force_src) n = force_src;
    else if (s == GY_PIX_SRC_RAYGUI || s == GY_PIX_SRC_CHANGED) n = memcmp(rows, orig[k], sizeof old) ? GY_PIX_SRC_CHANGED : GY_PIX_SRC_RAYGUI;
    else n = GY_PIX_SRC_OWN;
    gy_icon_set(id, rows, n);
}
static void step_back(int from_undo) {         /* undo (1) or redo (0) */
    uint16_t now[16];
    int s, id;
    in_stroke = 0;                             /* an undo mid-stroke: the stroke's next pixel is a new step */
    if (from_undo ? !nundo : !nredo) return;
    if (from_undo) { nundo--; id = undo[nundo].id; s = gy_icon_get(id, now); redo[nredo].id = id; redo[nredo].src = s; memcpy(redo[nredo].rows, now, sizeof now); nredo++;
                     gy_icon_set(id, undo[nundo].src ? undo[nundo].rows : NULL, undo[nundo].src); }
    else { nredo--; id = redo[nredo].id; s = gy_icon_get(id, now); undo[nundo].id = id; undo[nundo].src = s; memcpy(undo[nundo].rows, now, sizeof now); nundo++;
           gy_icon_set(id, redo[nredo].src ? redo[nredo].rows : NULL, redo[nredo].src); }
    cur = id;
}

/* --- the actions --------------------------------------------------------------------------------------- */
static void act_clear(void) { uint16_t r[16]; memset(r, 0, sizeof r); change(cur, r, 0); }
static void act_invert(void) { uint16_t r[16]; int i; gy_icon_get(cur, r); for (i = 0; i < 16; i++) r[i] = (uint16_t)~r[i]; change(cur, r, 0); }
static void act_flip_h(void) {
    uint16_t r[16]; int i, b;
    gy_icon_get(cur, r);
    for (i = 0; i < 16; i++) { uint16_t v = 0; for (b = 0; b < 16; b++) if (r[i] >> b & 1) v |= (uint16_t)(0x8000 >> b); r[i] = v; }
    change(cur, r, 0);
}
static void act_flip_v(void) { uint16_t r[16], t[16]; int i; gy_icon_get(cur, r); for (i = 0; i < 16; i++) t[i] = r[15 - i]; change(cur, t, 0); }
static void act_move(int dx, int dy) {
    uint16_t r[16], t[16]; int i;
    gy_icon_get(cur, r);
    for (i = 0; i < 16; i++) { int s = i - dy; t[i] = s < 0 || s > 15 ? 0 : (uint16_t)(dx > 0 ? r[s] >> dx : dx < 0 ? r[s] << -dx : r[s]); }
    change(cur, t, 0);
}
static void act_revert(void) {
    int k = cur - GY_PIX_FIRST;
    if (!orig_src[k]) { snprintf(status, sizeof status, "%s has no raygui picture", gy_icon_name(cur)); return; }
    change(cur, orig[k], GY_PIX_SRC_RAYGUI);
}
static void act_own(void) { uint16_t r[16]; gy_icon_get(cur, r); change(cur, r, GY_PIX_SRC_OWN); }
static void act_load(void) {
    int n = gy_icons_load(path);
    if (n < 0) snprintf(status, sizeof status, "Not loaded: %s", gy_last_error());
    else { snprintf(status, sizeof status, "Loaded %d icons from %s", n, path); nundo = nredo = 0; }
}
/* all or nothing: the text goes to P.tmp, which then replaces P, so a failed write never leaves half a file */
static int write_file(const char *p, const char *text, size_t n) {   /* p is UTF-8, as gy_icons_load reads it */
    wchar_t wp[MAX_PATH], tmp[MAX_PATH + 8];
    FILE *f;
    size_t w;
    int ok;
    if (!MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, MAX_PATH)) return 0;
    wcscpy(tmp, wp); wcscat(tmp, L".tmp");
    f = _wfopen(tmp, L"wb");
    if (!f) return 0;
    w = fwrite(text, 1, n, f);
    ok = fclose(f) == 0 && w == n;
    if (ok) ok = MoveFileExW(tmp, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileW(tmp);
    return ok;
}
static void act_save(void) {
    int n = gy_icons_save(NULL, 0);
    char *b = (char *)malloc((size_t)n + 1);
    if (!b) { snprintf(status, sizeof status, "Out of memory"); return; }
    gy_icons_save(b, n + 1);
    snprintf(status, sizeof status, write_file(path, b, (size_t)n) ? "Saved %s" : "Could not write %s", path);
    free(b);
}
/* a growing text buffer for the export: each piece is measured first, so nothing is ever written past the block
   (a fixed size once overflowed it: an exported line is about 200 bytes, not the 160 it allowed) */
typedef struct { char *p; size_t at, cap; int bad; } sbuf;
static void sb_put(sbuf *sb, const char *fmt, ...) {
    va_list ap;
    int n;
    if (sb->bad) return;
    va_start(ap, fmt); n = vsnprintf(NULL, 0, fmt, ap); va_end(ap);
    if (n < 0) { sb->bad = 1; return; }
    if (sb->at + (size_t)n + 1 > sb->cap) {
        size_t c = sb->cap ? sb->cap : 4096;
        char *q;
        while (sb->at + (size_t)n + 1 > c) c *= 2;
        q = (char *)realloc(sb->p, c);
        if (!q) { sb->bad = 1; return; }
        sb->p = q; sb->cap = c;
    }
    va_start(ap, fmt); vsnprintf(sb->p + sb->at, sb->cap - sb->at, fmt, ap); va_end(ap);
    sb->at += (size_t)n;
}
/* the export's whole text (the caller frees .p; .bad is set when memory ran out) */
static sbuf export_text(void) {
    sbuf sb = { 0, 0, 0, 0 };
    uint16_t r[16];
    int i, k, ray, chg, own, none;
    const char *s;
    counts(&ray, &chg, &own, &none);
    sb_put(&sb, "/* GUICy pixel icons, exported by gyicons: %d from raygui (%d of them changed), %d own.\n"
                "   Install them with gyicons_install() after including guicy.h. Each line names the icon's origin.\n", ray + chg, chg, own);
    if (ray + chg) {                           /* raygui's pictures go with raygui's notice */
        sb_put(&sb, "\n");
        for (s = RAYGUI_NOTICE; *s; ) {
            const char *e = strchr(s, '\n');
            sb_put(&sb, "   %.*s\n", (int)(e - s), s);
            s = e + 1;
        }
    }
    sb_put(&sb, "*/\nstatic const struct { int id, src; uint16_t rows[16]; } gyicons_set[] = {\n");
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) {
        int sr = gy_icon_get(i, r);
        if (!sr) continue;
        sb_put(&sb, "    { GY_PIX_%s, GY_PIX_SRC_%s, {", gy_icon_name(i), sr == GY_PIX_SRC_RAYGUI ? "RAYGUI" : sr == GY_PIX_SRC_CHANGED ? "CHANGED" : "OWN");
        for (k = 0; k < 16; k++) sb_put(&sb, "%s0x%04x", k ? ", " : " ", r[k]);
        sb_put(&sb, " } },   /* %s */\n", src_name(sr));
    }
    sb_put(&sb, "};\nstatic void gyicons_install(void) {\n    int i;\n"
                "    for (i = 0; i < (int)(sizeof gyicons_set / sizeof gyicons_set[0]); i++) gy_icon_set(gyicons_set[i].id, gyicons_set[i].rows, gyicons_set[i].src);\n}\n");
    return sb;
}
static void act_export(void) {
    sbuf sb = export_text();
    if (sb.bad) snprintf(status, sizeof status, "Out of memory");
    else snprintf(status, sizeof status, write_file(cpath, sb.p, sb.at) ? "Exported %s" : "Could not write %s", cpath);
    free(sb.p);
}
static void go(int dir) {                      /* the previous / next icon in the list */
    int i;
    if (!nlist) return;
    for (i = 0; i < nlist && list[i] != cur; i++) {}
    i = i == nlist ? 0 : (i + dir + nlist) % nlist;
    cur = list[i];
}

static void keys(void) {
    int c = GY_KEYCODE(GY_MOD_CTRL, 0), s = GY_KEYCODE(GY_MOD_SHIFT, 0);
    if (gy_key_pressed(GY_KEY_UP)) go(-1);
    if (gy_key_pressed(GY_KEY_DOWN)) go(1);
    if (gy_key_pressed(GY_KEY_DELETE)) act_clear();
    if (gy_key_pressed('I')) act_invert();
    if (gy_key_pressed('H')) act_flip_h();
    if (gy_key_pressed('V')) act_flip_v();
    if (gy_key_pressed('R')) act_revert();
    if (gy_key_pressed('O')) act_own();
    if (gy_key_pressed(s | GY_KEY_LEFT)) act_move(-1, 0);
    if (gy_key_pressed(s | GY_KEY_RIGHT)) act_move(1, 0);
    if (gy_key_pressed(s | GY_KEY_UP)) act_move(0, -1);
    if (gy_key_pressed(s | GY_KEY_DOWN)) act_move(0, 1);
    if (gy_key_pressed(c | 'Z')) step_back(1);
    if (gy_key_pressed(c | 'Y')) step_back(0);
    if (gy_key_pressed(c | 'O')) act_load();
    if (gy_key_pressed(c | 'S')) act_save();
    if (gy_key_pressed(c | 'E')) act_export();
    if (gy_key_pressed(GY_KEY_F1)) gy_modal_open("about");
}

/* --- the page ------------------------------------------------------------------------------------------ */
static void icon_list(void) {
    int first, last, i, ray, chg, own, none;
    const gy_theme *t = gy_theme_get();
    gy_section("Icons");
    if (gy_field("##search", search, sizeof search, GY_FIELD_SEARCH, "Search the names") & GY_EDIT_CHANGED) filter();
    counts(&ray, &chg, &own, &none);
    gy_text_col(ray + chg ? t->warn : t->good, "%d still from raygui (%d changed)", ray + chg, chg);
    gy_text_col(t->text_dim, "%d own, %d empty, %d shown", own, none, nlist);
    gy_scroll_begin("list", 0);
    gy_scroll_rows(nlist, &first, &last);
    for (i = first; i <= last && i < nlist; i++) {
        static const float two[2] = { 22, -1 };
        uint16_t r[16];
        char lab[96];
        int s = gy_icon_get(list[i], r);
        gy_row(2, two);
        gy_icon(list[i]);
        snprintf(lab, sizeof lab, "%s  %s##%d", gy_icon_name(list[i]), s == GY_PIX_SRC_RAYGUI ? "" : src_name(s), list[i]);
        if (gy_select(lab, list[i] == cur)) cur = list[i];
    }
    gy_row(0, NULL);
    gy_scroll_end();
}

static void grid(void) {
    const gy_theme *t = gy_theme_get();
    uint16_t r[16];
    gy_drag d;
    gy_rect g;
    float cell = 22, sz = 16 * cell;
    int x, y, s = gy_icon_get(cur, r);
    gy_drag_area("grid", sz, sz, &d);         /* the row grows to the grid */
    g = gy_last_rect();
    if (d.hover || d.held) {
        int cx = (int)(d.x / cell), cy = (int)(d.y / cell);
        if (cx >= 0 && cx < 16 && cy >= 0 && cy < 16) {
            uint16_t bit = (uint16_t)(0x8000 >> cx), want;
            if (d.pressed & 1) paint_val = !(r[cy] & bit);
            if (!(d.held & 1)) paint_val = -1;
            want = (d.held & 1) && paint_val >= 0 ? (uint16_t)(paint_val ? bit : 0) : (d.held & 2) ? 0 : (uint16_t)(r[cy] & bit);
            if ((d.held & 3) && (uint16_t)(r[cy] & bit) != want) {
                r[cy] = (uint16_t)((r[cy] & ~bit) | want);
                painting = 1; change(cur, r, 0); painting = 0;
                in_stroke = 1; stroke_id = cur;
            }
        }
    }
    if (!(d.held & 3)) in_stroke = 0;           /* the stroke ends with the press */
    if (!(d.held & 1)) paint_val = -1;
    gy_canvas_box(g, t->field, t->border, 0, 1);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            gy_rect c = { g.x + x * cell + 1, g.y + y * cell + 1, cell - 2, cell - 2 };
            gy_canvas_rect(c, r[y] & (0x8000 >> x) ? t->text : t->panel, 0);
        }
    (void)s;
}

static void preview(void) {
    static const float two[2] = { -1, -1 };
    const gy_theme *t = gy_theme_get();
    gy_rect a;
    int m;
    gy_drag d;
    gy_section("Preview");
    gy_drag_area("preview", 0, 60, &d);       /* a 60-DIP strip to draw on */
    a = gy_last_rect();
    gy_canvas_rect(a, t->card, 4);
    for (m = 1; m <= 3; m++) {                 /* 100, 200 and 300 %, each beside a label at that size */
        float x = a.x + 10 + (m - 1) * (m + 2) * 22.0f, y = a.y + (60 - 16.0f * m / gy_scale()) / 2;
        gy_canvas_icon(cur, x, y, m, t->text);
        gy_canvas_text((int)(x + 16.0f * m / gy_scale() + 4), (int)(a.y + 22), m == 1 ? "100 %" : m == 2 ? "200 %" : "300 %", t->text_dim);
    }
    gy_row(2, two);
    gy_label_icon(cur, "Beside a text label");
    gy_button_pix("A button##pv", cur);
    gy_row(0, NULL);
}

static void about(void) {
    if (gy_modal_begin("about", "About gyicons", 640, 0)) {
        const char *s = RAYGUI_NOTICE;
        int i;
        gy_text_wrap("gyicons edits GUICy's pixel icons. Every action is one click or one key away:");
        for (i = 0; i < (int)(sizeof KEYS / sizeof KEYS[0]); i++) gy_text("%s", KEYS[i]);
        gy_section("Credits");
        while (*s) {
            const char *e = strchr(s, '\n');
            char line[160];
            snprintf(line, sizeof line, "%.*s", (int)(e - s), s);
            if (line[0]) gy_text_wrap(line);
            s = e + 1;
        }
        if (gy_button_accent("Close")) gy_modal_close();
        gy_modal_end();
    }
}

static void ui(void) {
    static const float tools[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }, files[4] = { -1, 100, 100, 100 };
    uint16_t r[16];
    int s;
    keys();
    gy_split("main", GY_H, &split_pos, 300);
    icon_list();
    gy_pane();
    s = gy_icon_get(cur, r);
    gy_section("Icon");
    gy_text("GY_PIX_%s   (%s)", gy_icon_name(cur), src_name(s));
    gy_row(8, tools);
    if (gy_button("Clear")) act_clear();
    if (gy_button("Invert")) act_invert();
    if (gy_button("Flip H")) act_flip_h();
    if (gy_button("Flip V")) act_flip_v();
    if (gy_button("raygui's")) act_revert();
    if (gy_button("Own")) act_own();
    if (gy_button("Undo")) step_back(1);
    if (gy_button("Redo")) step_back(0);
    gy_row(0, NULL);
    grid();
    preview();
    gy_section("Files");
    gy_row(4, files);
    gy_field("File##gyi", path, sizeof path, 0, ".gyi file");
    if (gy_button("Load")) act_load();
    if (gy_button("Save")) act_save();
    if (gy_button("About")) gy_modal_open("about");
    gy_row(4, files);
    gy_field("C table##h", cpath, sizeof cpath, 0, ".h file");
    if (gy_button("Export")) act_export();
    gy_spacer(); gy_spacer();
    gy_row(0, NULL);
    if (status[0]) gy_text_col(gy_theme_get()->text_dim, "%s", status);
    gy_split_end();
    about();
}

static void setup(int argc, char **argv) {
    int i;
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) orig_src[i - GY_PIX_FIRST] = gy_icon_get(i, orig[i - GY_PIX_FIRST]);
    filter();
    if (argc >= 2 && argv[1][0] != '-') { snprintf(path, sizeof path, "%s", argv[1]); act_load(); }
}

/* --- a PNG writer for --shot (stored deflate: no compression, but a valid PNG) --------------------------- */
static uint32_t crc_table[256];
static uint32_t crc(uint32_t c, const unsigned char *p, size_t n) {
    size_t i;
    if (!crc_table[1]) {
        uint32_t k, v; int j;
        for (k = 0; k < 256; k++) { v = k; for (j = 0; j < 8; j++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_table[k] = v; }
    }
    for (i = 0; i < n; i++) c = crc_table[(c ^ p[i]) & 255] ^ (c >> 8);
    return c;
}
static void be32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void chunk(FILE *f, const char *type, const unsigned char *data, uint32_t n) {
    unsigned char b[4];
    uint32_t c = crc(0xFFFFFFFFu, (const unsigned char *)type, 4);
    c = crc(c, data, n) ^ 0xFFFFFFFFu;
    be32(b, n); fwrite(b, 1, 4, f); fwrite(type, 1, 4, f); if (n) fwrite(data, 1, n, f);
    be32(b, c); fwrite(b, 1, 4, f);
}
static int write_png(const char *p, const uint32_t *px, int w, int h) {   /* p is UTF-8 (argv is) */
    size_t row = (size_t)w * 3 + 1, raw = row * (size_t)h, blocks = raw / 65535 + 1, at = 0, done = 0, x, y;
    unsigned char *z = (unsigned char *)malloc(raw + blocks * 5 + 6), *r = (unsigned char *)malloc(raw), hdr[13];
    uint32_t s1 = 1, s2 = 0;
    wchar_t wp[MAX_PATH];
    FILE *f;
    int ok;
    if (!z || !r) { free(z); free(r); return 0; }
    for (y = 0; y < (size_t)h; y++) {
        r[y * row] = 0;
        for (x = 0; x < (size_t)w; x++) {
            uint32_t q = px[y * (size_t)w + x];
            r[y * row + 1 + x * 3] = (unsigned char)(q >> 16); r[y * row + 2 + x * 3] = (unsigned char)(q >> 8); r[y * row + 3 + x * 3] = (unsigned char)q;
        }
    }
    z[at++] = 0x78; z[at++] = 0x01;
    while (done < raw) {
        size_t n = raw - done > 65535 ? 65535 : raw - done;
        z[at++] = done + n == raw; z[at++] = (unsigned char)n; z[at++] = (unsigned char)(n >> 8);
        z[at++] = (unsigned char)~n; z[at++] = (unsigned char)(~n >> 8);
        memcpy(z + at, r + done, n); at += n; done += n;
    }
    for (x = 0; x < raw; x++) { s1 = (s1 + r[x]) % 65521; s2 = (s2 + s1) % 65521; }
    be32(z + at, s2 << 16 | s1); at += 4;
    be32(hdr, (uint32_t)w); be32(hdr + 4, (uint32_t)h);
    hdr[8] = 8; hdr[9] = 2; hdr[10] = hdr[11] = hdr[12] = 0;
    f = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p, -1, wp, MAX_PATH) ? _wfopen(wp, L"wb") : NULL;   /* not fopen: ANSI */
    ok = f != NULL;
    if (f) {
        fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
        chunk(f, "IHDR", hdr, 13); chunk(f, "IDAT", z, (uint32_t)at); chunk(f, "IEND", NULL, 0);
        ok = fclose(f) == 0;
    }
    free(z); free(r);
    return ok;
}

/* the command line as UTF-8 (argv is in the ANSI code page, which can't hold every file name; the library's
   file calls and the path field take UTF-8) */
static char **utf8_argv(int *argc) {
    static char *out[64];
    static char buf[64][MAX_PATH * 3];
    int n, i;
    wchar_t **wa = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!wa) return NULL;
    if (n > 64) n = 64;
    for (i = 0; i < n; i++) { if (!WideCharToMultiByte(CP_UTF8, 0, wa[i], -1, buf[i], (int)sizeof buf[i], NULL, NULL)) buf[i][0] = 0; out[i] = buf[i]; }
    LocalFree(wa);
    *argc = n;
    return out;
}
int main(int argc, char **argv) {
    {   char **u = utf8_argv(&argc);
        if (u) argv = u;
    }
    if (argc >= 3 && argc <= 4 && !strcmp(argv[1], "--export")) {   /* the C table without a window, for builds */
        sbuf sb;
        int ok;
        setup(1, argv);
        if (argc == 4 && gy_icons_load(argv[2]) < 0) { fprintf(stderr, "gyicons: %s: %s\n", argv[2], gy_last_error()); return 1; }
        sb = export_text();
        ok = !sb.bad && write_file(argv[argc - 1], sb.p, sb.at);
        free(sb.p);
        if (!ok) { fprintf(stderr, "gyicons: could not write %s\n", argv[argc - 1]); return 1; }
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--shot")) {   /* the main page without a window */
        int w = argc >= 5 ? atoi(argv[3]) : 1000, h = argc >= 5 ? atoi(argv[4]) : 700, i, ok;
        if (w < 200 || h < 200 || w > 8000 || h > 8000) { fprintf(stderr, "gyicons: W and H must be 200..8000\n"); return 1; }
        if (!gy_offscreen(w, h)) { fprintf(stderr, "gyicons: %s\n", gy_last_error()); return 1; }
        gy_scale_set(1);
        setup(1, argv);
        cur = GY_PIX_FILE_OPEN;
        gy_input_mouse(-100, -100);
        for (i = 0; i < 3; i++) { gy_begin(); ui(); gy_end(); }
        ok = write_png(argv[2], gy_pixels(), gy_width(), gy_height());
        gy_shutdown();
        if (!ok) { fprintf(stderr, "gyicons: could not write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (!gy_open(&(gy_desc){ .title = "gyicons - GUICy pixel icons", .w = 1000, .h = 760, .min_w = 760, .min_h = 560 })) return 1;
    setup(argc, argv);
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
