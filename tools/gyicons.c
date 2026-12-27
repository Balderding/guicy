/* gyicons - GUICy's icon workshop, made with GUICy.

   Build:   clang -O2 gyicons.c -lgdi32 -luser32 -lshell32   (or gcc; build.cmd builds build\gyicons.exe)
   Run:     gyicons.exe [FILE.gyi]          the workshop (it starts with the built-in set, then FILE if given)
            gyicons.exe --shot OUT.png W H [pixels|glyphs|compare] [light]
                                            draws a page off screen, writes a PNG, exits (no window)
            gyicons.exe --export [IN.gyi] OUT.h   writes the C table (the built-in set, then IN if given), exits
            gyicons.exe --sheet [IN.gyi] OUT.png  writes every icon as one picture (16 a row, at 200 %), exits
            gyicons.exe --export-sizes [IN.gyi] OUT.h   the 16, 20 and 24 px tables (IN's hand fixes from IN.sizes)
            gyicons.exe --used DIR          lists which GY_PIX_* icons the .c / .h files under DIR use, and which not
            gyicons.exe --selftest          proves the editor, the import, the glyph browser and the export off
                                            screen (no window, no real clipboard), prints PASS / FAIL lines

   Three pages, one key each:
     1 Pixel icons   GUICy's 16 x 16 pixel icons (GY_PIX_*): a grid with pen, line, box, filled box and fill
                     tools, a left-right mirror, undo for every step, turn, flip, invert and move; a preview
                     at 100, 200 and 300 % on a dark and a light card; a picture made into an icon (a file, a
                     file dropped on the window, or a picture pasted from the clipboard), with its threshold
                     live; each icon's origin: "raygui" (raygui's picture, as it came), "raygui-changed"
                     (raygui's picture, edited here) or "own" (drawn here). A counter shows how many icons
                     still come from raygui; raygui's notice can leave GUICy only when that count is 0.
     2 Glyphs        every icon glyph of Windows' installed icon fonts (Segoe Fluent Icons, Segoe MDL2
                     Assets), searchable by name or code point, copied as U+XXXX, a UTF-8 C string or a
                     gy_icon_glyph call. Only the installed fonts are read; nothing of them is shipped.
     3 Compare       GUICy's own line icons (GY_ICON_*), the pixel icons and the glyphs side by side for the
                     same idea (search, close, open, save, ...).
   Files: .gyi (text, see guicy.h) to load and save, and a C table to export. It runs from an empty folder and
   needs no other file.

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
    "1 / 2 / 3        the pages: pixel icons, glyphs, compare",
    "Up / Down        the previous / next icon (or glyph) in the list",
    "P L B G F        the tools: pen, line, box, filled box, fill",
    "M                mirror left-right while drawing",
    "Left / right     draw with the tool / erase with it",
    "Delete           clear the icon",
    "I                invert",
    "H / V            flip left-right / top-bottom",
    "T                turn a quarter to the right",
    "Shift+arrows     move the picture one pixel",
    "R                put raygui's picture back",
    "O                mark the icon as your own",
    "Ctrl+Z / Ctrl+Y  undo / redo (every edit, at every size)",
    "F5 / F6 / F7     edit at 16 / 20 / 24 px (20 and 24: a hand fix over the scaled picture)",
    "Ctrl+Shift+X     export 16, 20 and 24 px tables (icons_gy_sizes.h)",
    "Ctrl+C / Ctrl+V  copy the icon (or glyph) / paste rows or a picture",
    "Ctrl+I           make a picture file into the icon (or drop one)",
    "Ctrl+O / Ctrl+S  load / save the .gyi file",
    "Ctrl+E           export the C table; Ctrl+Shift+E the picture sheet",
    "F2               light or dark",
    "F1               about, credits and these keys",
};

/* --- the state ---------------------------------------------------------------------------------------- */
enum { PG_PIXELS, PG_GLYPHS, PG_COMPARE };
enum { T_PEN, T_LINE, T_BOX, T_FILLED, T_FILL, T_COUNT };
static const char *const PAGES[] = { "1  Pixel icons", "2  Glyphs", "3  Compare" };
static const char *const TOOLS[] = { "Pen", "Line", "Box", "Filled", "Fill" };
static const char TOOL_KEYS[] = "PLBGF";
static int page = PG_PIXELS, tool = T_PEN, mirror;
static int cur = GY_PIX_FIRST;                 /* the icon being edited */
static char search[64], path[MAX_PATH * 3] = "icons.gyi", cpath[MAX_PATH * 3] = "icons_gy.h", spath[MAX_PATH * 3] = "icons_gy.png",
            status[300 + MAX_PATH * 3];        /* UTF-8: up to 3 bytes a UTF-16 unit */
static uint16_t orig[GY_PIX_COUNT][16];        /* the built-in pictures (raygui's), to tell changed from unchanged */
static int orig_src[GY_PIX_COUNT];
static int list[GY_PIX_COUNT], nlist;          /* the icons the search shows */
static float split_pos = 300;
static int big_font = -1;                      /* a large font for the glyph on show */
#define UNDO 128
typedef struct { int id, src; uint16_t rows[16]; int size, fixed; uint32_t big[24]; } step;   /* size 0: the 16 px
                                               picture; 20 or 24: that size's hand fix (fixed 0: none, the scaled one) */
static step undo[UNDO], redo[UNDO];            /* the state before each change / after each undone one */
static int nundo, nredo, merge_mark = -1;      /* merge_mark: the undo depth a running stroke (or import) owns */

static void say(const char *fmt, ...) GY__PRINTF(1, 2);
static void say(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(status, sizeof status, fmt, ap); va_end(ap); }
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
    int i;
    *ray = *chg = *own = *none = 0;
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) {
        int s = gy_icon_get(i, NULL);
        if (s == GY_PIX_SRC_RAYGUI) (*ray)++; else if (s == GY_PIX_SRC_CHANGED) (*chg)++; else if (s == GY_PIX_SRC_OWN) (*own)++; else (*none)++;
    }
}

/* --- 16, 20 and 24 px (new in 1.0): the 16 px picture scaled (nearest pixel centre), or a hand fix per size,
   kept with the icon in FILE.gyi.sizes (a side file, so .gyi stays as it was: an old reader never sees it) --- */
#define NSIZES 3
static const int SIZES[NSIZES] = { 16, 20, 24 };
static int view_size = 16;                    /* the grid's size */
static uint32_t fix_rows[2][GY_PIX_COUNT][24]; /* [0] 20 px, [1] 24 px; bit (n-1-x) of row y */
static unsigned char fix_on[2][GY_PIX_COUNT];
static int size_slot(int n) { return n == 20 ? 0 : n == 24 ? 1 : -1; }
static void scaled_rows(int id, int n, uint32_t *out) {   /* the 16 px picture at n px */
    uint16_t r[16];
    int x, y;
    gy_icon_get(id, r);
    for (y = 0; y < n; y++) {
        uint32_t v = 0;
        int sy = (2 * y + 1) * 16 / (2 * n);
        for (x = 0; x < n; x++) { int sx = (2 * x + 1) * 16 / (2 * n); if (r[sy] >> (15 - sx) & 1) v |= 1u << (n - 1 - x); }
        out[y] = v;
    }
}
static void size_rows(int id, int n, uint32_t *out) {      /* what n px shows: the hand fix, else the scaled picture */
    int z = size_slot(n);
    if (n == 16) { uint16_t r[16]; int y; gy_icon_get(id, r); for (y = 0; y < 16; y++) out[y] = r[y]; return; }
    if (z >= 0 && fix_on[z][id - GY_PIX_FIRST]) memcpy(out, fix_rows[z][id - GY_PIX_FIRST], sizeof(uint32_t) * (size_t)n);
    else scaled_rows(id, n, out);
}

/* every change goes through here: the undo copy, then the origin follows the picture. merge (M_*): who made the
   change; a pen stroke's next step, or a live import's next tuning, keeps the one undo copy its first step took,
   as long as nothing else came between */
enum { M_NONE, M_PEN, M_IMPORT };
static int merge_who;
static void change(int id, const uint16_t *rows, int force_src, int merge) {
    uint16_t old[16];
    int s = gy_icon_get(id, old), k = id - GY_PIX_FIRST, n;
    if (!merge || merge != merge_who || merge_mark != nundo || !nundo || undo[nundo - 1].id != id) {
        if (nundo == UNDO) { memmove(undo, undo + 1, sizeof undo[0] * (UNDO - 1)); nundo--; }
        undo[nundo].id = id; undo[nundo].src = s; undo[nundo].size = 0; memcpy(undo[nundo].rows, old, sizeof old); nundo++; nredo = 0;
    }
    merge_mark = nundo; merge_who = merge;
    if (force_src) n = force_src;
    else if (s == GY_PIX_SRC_RAYGUI || s == GY_PIX_SRC_CHANGED) n = memcmp(rows, orig[k], sizeof old) ? GY_PIX_SRC_CHANGED : GY_PIX_SRC_RAYGUI;
    else n = GY_PIX_SRC_OWN;
    gy_icon_set(id, rows, n);
}
/* a size's hand fix: rows (NULL: drop the fix, back to the scaled picture); one undo step, a pen stroke merged */
static void change_size(int id, int n, const uint32_t *rows, int merge) {
    int z = size_slot(n), k = id - GY_PIX_FIRST;
    if (z < 0) return;
    if (!merge || merge != merge_who || merge_mark != nundo || !nundo || undo[nundo - 1].id != id || undo[nundo - 1].size != n) {
        if (nundo == UNDO) { memmove(undo, undo + 1, sizeof undo[0] * (UNDO - 1)); nundo--; }
        undo[nundo].id = id; undo[nundo].size = n; undo[nundo].fixed = fix_on[z][k];
        memcpy(undo[nundo].big, fix_rows[z][k], sizeof undo[0].big); nundo++; nredo = 0;
    }
    merge_mark = nundo; merge_who = merge;
    if (rows) { memset(fix_rows[z][k], 0, sizeof fix_rows[z][k]); memcpy(fix_rows[z][k], rows, sizeof(uint32_t) * (size_t)n); fix_on[z][k] = 1; }
    else { memset(fix_rows[z][k], 0, sizeof fix_rows[z][k]); fix_on[z][k] = 0; }
}
static void swap_step(step *from, int *nfrom, step *to, int *nto) {   /* undo: undo -> redo; redo: the other way */
    step *f;
    if (!*nfrom) return;
    f = &from[--*nfrom];
    to[*nto].id = f->id; to[*nto].size = f->size;
    if (f->size) {
        int z = size_slot(f->size), k = f->id - GY_PIX_FIRST;
        to[*nto].fixed = fix_on[z][k]; memcpy(to[*nto].big, fix_rows[z][k], sizeof f->big);
        fix_on[z][k] = (unsigned char)f->fixed; memcpy(fix_rows[z][k], f->big, sizeof f->big);
        view_size = f->size;
    } else {
        to[*nto].src = gy_icon_get(f->id, to[*nto].rows);
        gy_icon_set(f->id, f->src ? f->rows : NULL, f->src);
    }
    ++*nto;
    cur = f->id; merge_mark = -1;
}
static void act_undo(void) { swap_step(undo, &nundo, redo, &nredo); }
static void act_redo(void) { swap_step(redo, &nredo, undo, &nundo); }

/* --- drawing on 16 rows (top bit = left pixel) ---------------------------------------------------------- */
static int px_get(const uint16_t *r, int x, int y) { return x >= 0 && x < 16 && y >= 0 && y < 16 && (r[y] >> (15 - x) & 1); }
static void px_put(uint16_t *r, int x, int y, int v) {
    int k;
    for (k = 0; k < 1 + mirror; k++, x = 15 - x) {   /* the mirror draws the same at 15 - x */
        uint16_t b;
        if (x < 0 || x > 15 || y < 0 || y > 15) continue;
        b = (uint16_t)(0x8000 >> x);
        r[y] = (uint16_t)(v ? r[y] | b : r[y] & ~b);
    }
}
static void draw_line(uint16_t *r, int x0, int y0, int x1, int y1, int v) {   /* Bresenham */
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int e2 = 2 * e;
        px_put(r, x0, y0, v);
        if (x0 == x1 && y0 == y1) return;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void draw_box(uint16_t *r, int x0, int y0, int x1, int y1, int filled, int v) {
    int x, y, t;
    if (x0 > x1) { t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { t = y0; y0 = y1; y1 = t; }
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++)
            if (filled || y == y0 || y == y1 || x == x0 || x == x1) px_put(r, x, y, v);
}
static void flood(uint16_t *r, int x, int y, int v) {   /* 4-connected, from x, y (and its mirror) */
    int sx[256], sy[256], n = 0, k, from = px_get(r, x, y), m = mirror;
    if (from == v) return;
    mirror = 0;
    for (k = 0; k < 1 + m; k++, x = 15 - x) {
        if (px_get(r, x, y) != from) continue;
        sx[n] = x; sy[n++] = y; px_put(r, x, y, v);
        while (n) {
            int cx = sx[--n], cy = sy[n], d;
            static const int ox[4] = { 1, -1, 0, 0 }, oy[4] = { 0, 0, 1, -1 };
            for (d = 0; d < 4; d++) {
                int nx = cx + ox[d], ny = cy + oy[d];
                if (nx < 0 || nx > 15 || ny < 0 || ny > 15 || px_get(r, nx, ny) != from) continue;
                px_put(r, nx, ny, v); sx[n] = nx; sy[n++] = ny;   /* set before the push: 256 is enough */
            }
        }
    }
    mirror = m;
}
static void turn(uint16_t *r) {                /* a quarter to the right */
    uint16_t t[16]; int x, y;
    memset(t, 0, sizeof t);
    for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) if (px_get(r, x, y)) t[x] |= (uint16_t)(0x8000 >> (15 - y));
    memcpy(r, t, sizeof t);
}

/* --- the actions --------------------------------------------------------------------------------------- */
typedef void (*rows_fn)(uint16_t *r);
static void edit(rows_fn f) { uint16_t r[16]; gy_icon_get(cur, r); f(r); change(cur, r, 0, 0); }
static void f_clear(uint16_t *r) { memset(r, 0, 32); }
static void f_invert(uint16_t *r) { int i; for (i = 0; i < 16; i++) r[i] = (uint16_t)~r[i]; }
static void f_flip_h(uint16_t *r) { int i, b; for (i = 0; i < 16; i++) { uint16_t v = 0; for (b = 0; b < 16; b++) if (r[i] >> b & 1) v |= (uint16_t)(0x8000 >> b); r[i] = v; } }
static void f_flip_v(uint16_t *r) { int i; for (i = 0; i < 8; i++) { uint16_t t = r[i]; r[i] = r[15 - i]; r[15 - i] = t; } }
static void act_move(int dx, int dy) {
    uint16_t r[16], t[16]; int i;
    gy_icon_get(cur, r);
    for (i = 0; i < 16; i++) { int s = i - dy; t[i] = s < 0 || s > 15 ? 0 : (uint16_t)(dx > 0 ? r[s] >> dx : dx < 0 ? r[s] << -dx : r[s]); }
    change(cur, t, 0, 0);
}
static void act_revert(void) {
    int k = cur - GY_PIX_FIRST;
    if (!orig_src[k]) { say("%s has no raygui picture", gy_icon_name(cur)); return; }
    change(cur, orig[k], GY_PIX_SRC_RAYGUI, 0);
}
static void act_own(void) { uint16_t r[16]; gy_icon_get(cur, r); change(cur, r, GY_PIX_SRC_OWN, 0); }
static int sizes_load(const char *p);
static int sizes_save(const char *p);
static void act_load(void) {
    int n = gy_icons_load(path);
    if (n < 0) say("Not loaded: %s", gy_last_error());
    else { int f = sizes_load(path); say("Loaded %d icons from %s (%d size fix(es))", n, path, f < 0 ? 0 : f); nundo = nredo = 0; merge_mark = -1; }
}
/* all or nothing: the text goes to P.tmp, which then replaces P, so a failed write never leaves half a file */
static int write_file(const char *p, const void *data, size_t n) {   /* p is UTF-8, as gy_icons_load reads it */
    wchar_t wp[MAX_PATH], tmp[MAX_PATH + 8];
    FILE *f;
    size_t w;
    int ok;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p, -1, wp, MAX_PATH)) return 0;
    wcscpy(tmp, wp); wcscat(tmp, L".tmp");
    f = _wfopen(tmp, L"wb");
    if (!f) return 0;
    w = fwrite(data, 1, n, f);
    ok = fclose(f) == 0 && w == n;
    if (ok) ok = MoveFileExW(tmp, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileW(tmp);
    return ok;
}
static void act_save(void) {
    int n = gy_icons_save(NULL, 0);
    char *b = (char *)malloc((size_t)n + 1);
    if (!b) { say("Out of memory"); return; }
    gy_icons_save(b, n + 1);
    say(write_file(path, b, (size_t)n) && sizes_save(path) ? "Saved %s" : "Could not write %s", path);
    free(b);
}
/* FILE.gyi.sizes: "gyi-sizes 1", then a line a hand fix: NAME SIZE and SIZE hex rows. Unknown names are skipped */
static void sizes_path(const char *p, char *out, size_t cap) { snprintf(out, cap, "%s.sizes", p); }
#define SZ_AT (b && at < cap ? b + at : NULL), (b && at < cap ? cap - at : 0)
static size_t sizes_text(char *b, size_t cap) {
    size_t at = 0;
    int z, i, y;
    at += (size_t)snprintf(SZ_AT, "gyi-sizes 1\n");
    for (z = 0; z < 2; z++) for (i = 0; i < GY_PIX_COUNT; i++) if (fix_on[z][i]) {
        int n = SIZES[z + 1];
        at += (size_t)snprintf(SZ_AT, "%s %d", gy_icon_name(GY_PIX_FIRST + i), n);
        for (y = 0; y < n; y++) at += (size_t)snprintf(SZ_AT, " %06x", (unsigned)fix_rows[z][i][y]);
        at += (size_t)snprintf(SZ_AT, "\n");
    }
    return at;
}
static int sizes_count(void) { int z, i, n = 0; for (z = 0; z < 2; z++) for (i = 0; i < GY_PIX_COUNT; i++) n += fix_on[z][i]; return n; }
static int sizes_parse(const char *t) {        /* the fixes read (-1: not a sizes file); the old ones are dropped first */
    int n = 0;
    memset(fix_on, 0, sizeof fix_on); memset(fix_rows, 0, sizeof fix_rows);
    if (strncmp(t, "gyi-sizes 1", 11)) return -1;
    while ((t = strchr(t, '\n')) != NULL) {
        char name[64];
        int sz, id, y, z, ok = 1, used = 0;
        uint32_t rows[24];
        t++;
        if (sscanf(t, "%63s %d%n", name, &sz, &used) != 2 || (z = size_slot(sz)) < 0) continue;
        for (id = GY_PIX_FIRST; id < GY_PIX_END && strcmp(gy_icon_name(id), name); id++) {}
        if (id >= GY_PIX_END) continue;
        t += used;
        for (y = 0; y < sz && ok; y++) { unsigned v; int u = 0; ok = sscanf(t, " %x%n", &v, &u) == 1; t += u; rows[y] = v & ((1u << sz) - 1); }
        if (!ok) continue;
        memcpy(fix_rows[z][id - GY_PIX_FIRST], rows, sizeof(uint32_t) * (size_t)sz); fix_on[z][id - GY_PIX_FIRST] = 1; n++;
    }
    return n;
}
static int sizes_load(const char *p) {         /* p: the .gyi (UTF-8); no side file: no fixes (0) */
    char sp[MAX_PATH * 3 + 8], *b;
    wchar_t w[MAX_PATH];
    FILE *f;
    long n;
    int r;
    sizes_path(p, sp, sizeof sp);
    memset(fix_on, 0, sizeof fix_on); memset(fix_rows, 0, sizeof fix_rows);
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, sp, -1, w, MAX_PATH) || !(f = _wfopen(w, L"rb"))) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    b = (char *)malloc((size_t)n + 1);
    if (!b) { fclose(f); return 0; }
    b[fread(b, 1, (size_t)n, f)] = 0;
    fclose(f);
    r = sizes_parse(b);
    free(b);
    return r;
}
static int sizes_save(const char *p) {         /* the side file beside p; none needed (no fix): an old one is removed */
    char sp[MAX_PATH * 3 + 8], *b;
    size_t n;
    int ok;
    sizes_path(p, sp, sizeof sp);
    if (!sizes_count()) { wchar_t w[MAX_PATH]; if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, sp, -1, w, MAX_PATH)) DeleteFileW(w); return 1; }
    n = sizes_text(NULL, 0);
    b = (char *)malloc(n + 1);
    if (!b) return 0;
    sizes_text(b, n + 1);
    ok = write_file(sp, b, n);
    free(b);
    return ok;
}

/* a growing byte buffer: each piece is measured first, so nothing is ever written past the block (a fixed size
   once overflowed it: an exported line is about 200 bytes, not the 160 it allowed) */
typedef struct { char *p; size_t at, cap; int bad; } sbuf;
static void sb_room(sbuf *sb, size_t n) {
    if (sb->bad || sb->at + n + 1 <= sb->cap) return;
    {   size_t c = sb->cap ? sb->cap : 4096;
        char *q;
        while (sb->at + n + 1 > c) c *= 2;
        q = (char *)realloc(sb->p, c);
        if (!q) { sb->bad = 1; return; }
        sb->p = q; sb->cap = c;
    }
}
static void sb_raw(sbuf *sb, const void *p, size_t n) { sb_room(sb, n); if (sb->bad) return; if (n) memcpy(sb->p + sb->at, p, n); sb->at += n; }
static void sb_put(sbuf *sb, const char *fmt, ...) GY__PRINTF(2, 3);
static void sb_put(sbuf *sb, const char *fmt, ...) {
    va_list ap;
    int n;
    if (sb->bad) return;
    va_start(ap, fmt); n = vsnprintf(NULL, 0, fmt, ap); va_end(ap);
    if (n < 0) { sb->bad = 1; return; }
    sb_room(sb, (size_t)n);
    if (sb->bad) return;
    va_start(ap, fmt); vsnprintf(sb->p + sb->at, sb->cap - sb->at, fmt, ap); va_end(ap);
    sb->at += (size_t)n;
}
static const char *src_macro(int s) { return s == GY_PIX_SRC_RAYGUI ? "RAYGUI" : s == GY_PIX_SRC_CHANGED ? "CHANGED" : "OWN"; }
/* the export's whole text (the caller frees .p; .bad is set when memory ran out) */
static sbuf export_text(void) {
    sbuf sb = { 0, 0, 0, 0 };
    uint16_t r[16];
    int i, k, ray, chg, own, none;
    const char *s;
    counts(&ray, &chg, &own, &none);
    sb_put(&sb, "/* GUICy pixel icons, exported by gyicons: %d from raygui (%d of them changed), %d own.\n"
                "   Install them with gyicons_install() after including guicy.h. Each line names the icon's origin\n"
                "   and shows its picture in the comment ('#' a set pixel).\n", ray + chg, chg, own);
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
        sb_put(&sb, "    { GY_PIX_%s, GY_PIX_SRC_%s, {", gy_icon_name(i), src_macro(sr));
        for (k = 0; k < 16; k++) sb_put(&sb, "%s0x%04x", k ? ", " : " ", r[k]);
        sb_put(&sb, " } },   /* %s */\n", src_name(sr));
    }
    sb_put(&sb, "};\nstatic void gyicons_install(void) {\n    int i;\n"
                "    for (i = 0; i < (int)(sizeof gyicons_set / sizeof gyicons_set[0]); i++) gy_icon_set(gyicons_set[i].id, gyicons_set[i].rows, gyicons_set[i].src);\n}\n");
    return sb;
}
/* --export-sizes: the icons at 16, 20 and 24 px as C tables (each row's top bit, bit n-1, the left pixel), the
   hand fix where there is one; gyicons_rows(id, n) gives a row set for drawing with the app's own code */
static sbuf export_sizes_text(void) {
    sbuf sb = { 0, 0, 0, 0 };
    uint32_t r[24];
    int i, z, y, ray, chg, own, none;
    counts(&ray, &chg, &own, &none);
    sb_put(&sb, "/* GUICy pixel icons at 16, 20 and 24 px, exported by gyicons (%d hand fix(es)). Row y of an n px icon:\n"
                "   bit n-1 is the left pixel. %s */\n", sizes_count(),
           ray + chg ? "Some pictures are raygui's (zlib/libpng licence, see gyicons' --export for the notice)." : "All own pictures.");
    sb_put(&sb, "#include <stdint.h>\n");
    for (z = 0; z < NSIZES; z++) {
        int n = SIZES[z];
        sb_put(&sb, "static const uint32_t gyicons_px%d[%d][%d] = {\n", n, GY_PIX_COUNT, n);
        for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) {
            size_rows(i, n, r);
            sb_put(&sb, "    {");
            for (y = 0; y < n; y++) sb_put(&sb, "%s0x%06x", y ? "," : "", (unsigned)r[y]);
            sb_put(&sb, "},   /* %s%s */\n", gy_icon_name(i), n > 16 && fix_on[z - 1][i - GY_PIX_FIRST] ? ", hand fix" : "");
        }
        sb_put(&sb, "};\n");
    }
    sb_put(&sb, "static const uint32_t *gyicons_rows(int id, int n) {   /* id: GY_PIX_*; n: 16, 20 or 24; NULL else */\n"
                "    int k = id - %d;\n    if (k < 0 || k >= %d) return 0;\n"
                "    return n == 16 ? gyicons_px16[k] : n == 20 ? gyicons_px20[k] : n == 24 ? gyicons_px24[k] : 0;\n}\n",
           GY_PIX_FIRST, GY_PIX_COUNT);
    return sb;
}
static char zpath[MAX_PATH * 3] = "icons_gy_sizes.h";
static void act_export_sizes(void) {
    sbuf sb = export_sizes_text();
    if (sb.bad) say("Out of memory");
    else say(write_file(zpath, sb.p, sb.at) ? "Exported 16, 20 and 24 px to %s" : "Could not write %s", zpath);
    free(sb.p);
}
static void act_export(void) {
    sbuf sb = export_text();
    if (sb.bad) say("Out of memory");
    else say(write_file(cpath, sb.p, sb.at) ? "Exported %s" : "Could not write %s", cpath);
    free(sb.p);
}

/* --- a PNG writer (stored deflate: no compression, but a valid PNG), for --shot and the sheet ------------- */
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
static void chunk(sbuf *sb, const char *type, const unsigned char *data, uint32_t n) {
    unsigned char b[4];
    uint32_t c = crc(0xFFFFFFFFu, (const unsigned char *)type, 4);
    c = crc(c, data, n) ^ 0xFFFFFFFFu;
    be32(b, n); sb_raw(sb, b, 4); sb_raw(sb, type, 4); sb_raw(sb, data, n);
    be32(b, c); sb_raw(sb, b, 4);
}
/* px: 0xAARRGGBB (the alpha is ignored), w x h, as a PNG into a buffer (the caller frees .p) */
static sbuf png_bytes(const uint32_t *px, int w, int h) {
    size_t row = (size_t)w * 3 + 1, raw = row * (size_t)h, blocks = raw / 65535 + 1, at = 0, done = 0, x, y;
    unsigned char *z = (unsigned char *)malloc(raw + blocks * 5 + 6), *r = (unsigned char *)malloc(raw), hdr[13];
    uint32_t s1 = 1, s2 = 0;
    sbuf sb = { 0, 0, 0, 0 };
    if (!z || !r) { free(z); free(r); sb.bad = 1; return sb; }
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
    sb_raw(&sb, "\x89PNG\r\n\x1a\n", 8);
    chunk(&sb, "IHDR", hdr, 13); chunk(&sb, "IDAT", z, (uint32_t)at); chunk(&sb, "IEND", NULL, 0);
    free(z); free(r);
    return sb;
}
static int write_png(const char *p, const uint32_t *px, int w, int h) {   /* p is UTF-8 (argv is) */
    sbuf sb = png_bytes(px, w, h);
    int ok = !sb.bad && write_file(p, sb.p, sb.at);
    free(sb.p);
    return ok;
}
/* every icon in one picture: 16 a row at 200 %, each in a 40 px cell, dark ink on a light ground */
#define SHEET_COLS 16
#define SHEET_CELL 40
static uint32_t *sheet_pixels(int *w, int *h) {
    int n = GY_PIX_END - GY_PIX_FIRST, rows = (n + SHEET_COLS - 1) / SHEET_COLS, i, x, y;
    uint32_t *px;
    *w = SHEET_COLS * SHEET_CELL; *h = rows * SHEET_CELL;
    px = (uint32_t *)malloc((size_t)*w * (size_t)*h * 4);
    if (!px) return NULL;
    for (i = 0; i < *w * *h; i++) px[i] = 0xFFF4F4F2u;
    for (i = 0; i < n; i++) {
        uint16_t r[16];
        int ox = i % SHEET_COLS * SHEET_CELL + 4, oy = i / SHEET_COLS * SHEET_CELL + 4;
        gy_icon_get(GY_PIX_FIRST + i, r);
        for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) if (px_get(r, x / 2, y / 2)) px[(size_t)(oy + y) * (size_t)*w + (size_t)(ox + x)] = 0xFF1E1E22u;
    }
    return px;
}
static int write_sheet(const char *p) {
    int w, h, ok;
    uint32_t *px = sheet_pixels(&w, &h);
    ok = px && write_png(p, px, w, h);
    free(px);
    return ok;
}
static void act_sheet(void) { say(write_sheet(spath) ? "Wrote the picture sheet %s" : "Could not write %s", spath); }

/* --- a picture into an icon ------------------------------------------------------------------------------
   The picture is fitted into 16 x 16 (its shape kept, centred) and each pixel takes 4 x 4 samples. What counts
   as ink: with a see-through ground (a transparent corner), how opaque it is; else how far its brightness is
   from the ground's (the corners'), so dark-on-light and light-on-dark both work. A pixel is set when its ink
   reaches the threshold. */
static struct { int img, w, h, live; float threshold; int invert; char from[64]; } imp = { 0, 0, 0, 0, 0.5f, 0, "" };
static const uint32_t *pic_px;                 /* the picture's pixels (premultiplied 0xAARRGGBB, from gy_image_pixels) while picture_rows runs */
static int pic_w;
static uint32_t img_at(int img, int x, int y) { (void)img; return pic_px[(size_t)y * (size_t)pic_w + (size_t)x]; }
static float lum_over_white(uint32_t c) {      /* c premultiplied 0xAARRGGBB, laid over white; 0 black .. 1 white */
    float a = (float)(c >> 24), r = (float)(c >> 16 & 255) + 255 - a, g = (float)(c >> 8 & 255) + 255 - a, b = (float)(c & 255) + 255 - a;
    return (0.2126f * r + 0.7152f * g + 0.0722f * b) / 255.0f;
}
static int picture_rows(int img, float threshold, int invert, uint16_t *out) {
    int w, h, x, y, sx, sy, see_through = 0, k;
    float fit, ox, oy, ground = 0;
    uint32_t *all;
    if (!gy_image_size(img, &w, &h) || w <= 0 || h <= 0) return 0;
    all = (uint32_t *)malloc((size_t)w * (size_t)h * 4);
    if (!all || !gy_image_pixels(img, all, GY_FMT_BGRA_PM)) { free(all); return 0; }
    pic_px = all; pic_w = w;
    {   const int cx[4] = { 0, w - 1, 0, w - 1 }, cy[4] = { 0, 0, h - 1, h - 1 };
        for (k = 0; k < 4; k++) { uint32_t c = img_at(img, cx[k], cy[k]); if ((c >> 24) < 128) see_through = 1; ground += lum_over_white(c) / 4; }
    }
    fit = (float)(w > h ? w : h) / 16.0f;      /* source pixels per icon pixel */
    ox = (16 - w / fit) / 2; oy = (16 - h / fit) / 2;
    memset(out, 0, 32);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            float ink = 0;
            int n = 0;
            for (sy = 0; sy < 4; sy++)
                for (sx = 0; sx < 4; sx++) {
                    int px = (int)((x - ox + (sx + 0.5f) / 4) * fit), py = (int)((y - oy + (sy + 0.5f) / 4) * fit);
                    uint32_t c;
                    float v;
                    n++;
                    if (px < 0 || py < 0 || px >= w || py >= h) continue;   /* outside the picture: no ink */
                    c = img_at(img, px, py);
                    v = see_through ? (float)(c >> 24) / 255.0f : lum_over_white(c) - ground;
                    ink += v < 0 ? -v : v;
                }
            if ((ink / (float)n >= threshold) != !!invert) out[y] |= (uint16_t)(0x8000 >> x);
        }
    free(all); pic_px = NULL;
    return 1;
}
static void import_apply(void) {               /* the live import: one undo step however often it is tuned */
    uint16_t r[16];
    if (!imp.img || !picture_rows(imp.img, imp.threshold, imp.invert, r)) return;
    change(cur, r, GY_PIX_SRC_OWN, imp.live ? M_IMPORT : M_NONE);
    if (!imp.live) merge_who = M_IMPORT;   /* the next tuning joins this step */
    imp.live = 1;
}
static void import_take(int img, const char *from) {   /* a new picture (the import owns img from here) */
    if (!img) { say("Not a picture: %s", gy_last_error()); return; }
    if (imp.img) gy_image_free(imp.img);
    imp.img = img; imp.live = 0;
    gy_image_size(img, &imp.w, &imp.h);
    snprintf(imp.from, sizeof imp.from, "%s", from);
    import_apply();
    say("Made %s (%d x %d) into %s; tune the threshold, or Ctrl+Z", from, imp.w, imp.h, gy_icon_name(cur));
}
static void import_close(void) { if (imp.img) gy_image_free(imp.img); imp.img = 0; imp.live = 0; }
static void import_file(const char *p) {
    const char *base = strrchr(p, '\\'), *b2 = strrchr(p, '/');
    if (b2 > base) base = b2;
    import_take(gy_image_load(p), base ? base + 1 : p);
}
static void act_import_dialog(void) {
    char p[MAX_PATH * 3];
    int r = gy_file_open("Pictures|*.png;*.bmp;*.gif;*.jpg;*.jpeg;*.ico;*.tif;*.tiff|All files|*.*", p, sizeof p);
    if (r > 0) import_file(p);
    else if (r < 0) say("No file dialog: %s", gy_last_error());
}

/* --- copy and paste ----------------------------------------------------------------------------------- */
static void rows_text(const uint16_t *r, char *out, size_t cap) {   /* "{ 0x0000, ... }": a C initializer */
    size_t at = 0; int k;
    for (k = 0; k < 16 && at < cap; k++) at += (size_t)snprintf(out + at, cap - at, "%s0x%04x", k ? ", " : "{ ", r[k]);
    if (at < cap) snprintf(out + at, cap - at, " }");
}
static int text_rows(const char *s, uint16_t *r) {   /* 16 hex numbers anywhere in s (0x optional): 1, else 0 */
    int n = 0;
    while (*s && n < 16) {
        char *e;
        unsigned long v;
        if (!((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F'))) { s++; continue; }
        v = strtoul(s, &e, 16);
        if (e == s || v > 0xFFFF) return 0;
        r[n++] = (uint16_t)v; s = e;
    }
    return n == 16;
}
static uint32_t gsel = 0xE721;                 /* the glyph on show */
static int gformat;                            /* what Ctrl+C copies on the glyph page: GF_* */
enum { GF_CODE, GF_UTF8, GF_CALL, GF_COUNT };
static void glyph_text(uint32_t cp, int f, char *out, size_t cap) {
    char u[5];
    int n = gy_icon_glyph_utf8(cp, u), i;
    size_t at;
    if (f == GF_CODE) { snprintf(out, cap, "U+%04X", (unsigned)cp); return; }
    if (f == GF_CALL) { snprintf(out, cap, "gy_icon_glyph(0x%04X)", (unsigned)cp); return; }
    at = (size_t)snprintf(out, cap, "\"");
    for (i = 0; i < n && at < cap; i++) at += (size_t)snprintf(out + at, cap - at, "\\x%02X", (unsigned char)u[i]);
    if (at < cap) snprintf(out + at, cap - at, "\"");
}
static void act_copy(void) {
    char t[160];
    if (page == PG_GLYPHS) { glyph_text(gsel, gformat, t, sizeof t); gy_clipboard_set(t); say("Copied %s", t); return; }
    {   uint16_t r[16]; gy_icon_get(cur, r); rows_text(r, t, sizeof t); }
    gy_clipboard_set(t);
    say("Copied %s's rows", gy_icon_name(cur));
}
static void act_paste(void) {                  /* a picture first (it is the newer kind); then 16 hex rows */
    uint16_t r[16];
    int img = gy_clipboard_image_get();
    if (img) { import_take(img, "the clipboard's picture"); return; }
    if (text_rows(gy_clipboard_get(), r)) { change(cur, r, 0, 0); say("Pasted rows into %s", gy_icon_name(cur)); return; }
    say("The clipboard holds no picture and no 16 rows");
}

/* --- the glyphs: every private-use character an installed icon font has, with names for the common ones ---- */
static const struct { uint16_t cp; const char *name; } GNAMES[] = {   /* Microsoft's names (Segoe MDL2 / Fluent);
   all 171 checked 2026-12-25 against learn.microsoft.com/windows/apps/design/style/segoe-fluent-icons-font */
    { 0xE700, "GlobalNavButton" }, { 0xE701, "Wifi" }, { 0xE702, "Bluetooth" }, { 0xE703, "Connect" }, { 0xE704, "InternetSharing" },
    { 0xE705, "VPN" }, { 0xE706, "Brightness" }, { 0xE707, "MapPin" }, { 0xE708, "QuietHours" }, { 0xE709, "Airplane" },
    { 0xE70A, "Tablet" }, { 0xE70B, "QuickNote" }, { 0xE70D, "ChevronDown" }, { 0xE70E, "ChevronUp" }, { 0xE70F, "Edit" },
    { 0xE710, "Add" }, { 0xE711, "Cancel" }, { 0xE712, "More" }, { 0xE713, "Settings" }, { 0xE714, "Video" },
    { 0xE715, "Mail" }, { 0xE716, "People" }, { 0xE717, "Phone" }, { 0xE718, "Pin" }, { 0xE719, "Shop" },
    { 0xE71A, "Stop" }, { 0xE71B, "Link" }, { 0xE71C, "Filter" }, { 0xE71D, "AllApps" }, { 0xE71E, "Zoom" },
    { 0xE71F, "ZoomOut" }, { 0xE720, "Microphone" }, { 0xE721, "Search" }, { 0xE722, "Camera" }, { 0xE723, "Attach" },
    { 0xE724, "Send" }, { 0xE725, "SendFill" }, { 0xE727, "InPrivate" }, { 0xE728, "FavoriteList" }, { 0xE729, "PageSolid" },
    { 0xE72A, "Forward" }, { 0xE72B, "Back" }, { 0xE72C, "Refresh" }, { 0xE72D, "Share" }, { 0xE72E, "Lock" },
    { 0xE734, "FavoriteStar" }, { 0xE735, "FavoriteStarFill" }, { 0xE738, "Remove" }, { 0xE739, "Checkbox" },
    { 0xE73A, "CheckboxComposite" }, { 0xE73B, "CheckboxFill" }, { 0xE73C, "CheckboxIndeterminate" }, { 0xE73E, "CheckMark" },
    { 0xE73F, "BackToWindow" }, { 0xE740, "FullScreen" }, { 0xE748, "SwitchUser" }, { 0xE749, "Print" }, { 0xE74A, "Up" },
    { 0xE74B, "Down" }, { 0xE74D, "Delete" }, { 0xE74E, "Save" }, { 0xE74F, "Mute" }, { 0xE750, "BackSpaceQWERTY" },
    { 0xE751, "ReturnKey" }, { 0xE753, "Cloud" }, { 0xE754, "Flashlight" }, { 0xE755, "RotationLock" }, { 0xE756, "CommandPrompt" },
    { 0xE75C, "EraseTool" }, { 0xE760, "PageLeft" }, { 0xE761, "PageRight" }, { 0xE762, "MultiSelect" }, { 0xE765, "KeyboardClassic" },
    { 0xE767, "Volume" }, { 0xE768, "Play" }, { 0xE769, "Pause" }, { 0xE76B, "ChevronLeft" }, { 0xE76C, "ChevronRight" },
    { 0xE76D, "InkingTool" }, { 0xE76E, "Emoji2" }, { 0xE76F, "GripperBarHorizontal" }, { 0xE770, "System" }, { 0xE771, "Personalize" },
    { 0xE772, "Devices" }, { 0xE774, "Globe" }, { 0xE775, "TimeLanguage" }, { 0xE776, "EaseOfAccess" }, { 0xE777, "UpdateRestore" },
    { 0xE778, "HangUp" }, { 0xE779, "ContactInfo" }, { 0xE77A, "Unpin" }, { 0xE77B, "Contact" }, { 0xE77F, "Paste" },
    { 0xE780, "PhoneBook" }, { 0xE783, "Error" }, { 0xE784, "GripperBarVertical" }, { 0xE785, "Unlock" }, { 0xE786, "Slideshow" },
    { 0xE787, "Calendar" }, { 0xE788, "GripperResize" }, { 0xE789, "Megaphone" }, { 0xE78A, "Trim" }, { 0xE78B, "NewWindow" },
    { 0xE790, "Color" }, { 0xE792, "SaveAs" }, { 0xE793, "Light" }, { 0xE799, "AspectRatio" }, { 0xE7A6, "Redo" },
    { 0xE7A7, "Undo" }, { 0xE7A8, "Crop" }, { 0xE7AC, "OpenWith" }, { 0xE7AD, "Rotate" }, { 0xE7B8, "Package" },
    { 0xE7BA, "Warning" }, { 0xE7BC, "ReadingList" }, { 0xE7BE, "Education" }, { 0xE7BF, "ShoppingCart" }, { 0xE7C0, "Train" },
    { 0xE7C1, "Flag" }, { 0xE7C3, "Page" }, { 0xE7C4, "TaskView" }, { 0xE7C5, "BrowsePhotos" }, { 0xE7C8, "Record" },
    { 0xE7E6, "Highlight" }, { 0xE7E7, "ActionCenterNotification" }, { 0xE7E8, "PowerButton" }, { 0xE7F4, "TVMonitor" },
    { 0xE7FC, "Game" }, { 0xE804, "Car" }, { 0xE806, "Bus" }, { 0xE80F, "Home" }, { 0xE81C, "History" },
    { 0xE82D, "Dictionary" }, { 0xE890, "View" }, { 0xE895, "Sync" }, { 0xE896, "Download" }, { 0xE897, "Help" },
    { 0xE898, "Upload" }, { 0xE8A3, "ZoomIn" }, { 0xE8A5, "Document" }, { 0xE8A7, "OpenInNewWindow" }, { 0xE8B3, "SelectAll" },
    { 0xE8B7, "Folder" }, { 0xE8B9, "Picture" }, { 0xE8BB, "ChromeClose" }, { 0xE8BD, "Message" }, { 0xE8C6, "Cut" },
    { 0xE8C8, "Copy" }, { 0xE8C9, "Important" }, { 0xE8CB, "Sort" }, { 0xE8D6, "Audio" }, { 0xE8DE, "MoveToFolder" },
    { 0xE8E3, "AlignCenter" }, { 0xE8E4, "AlignLeft" }, { 0xE8E5, "OpenFile" }, { 0xE8EC, "Tag" }, { 0xE8EF, "Calculator" },
    { 0xE8F1, "Library" }, { 0xE8F4, "NewFolder" }, { 0xE8FB, "Accept" }, { 0xE921, "ChromeMinimize" }, { 0xE922, "ChromeMaximize" },
    { 0xE923, "ChromeRestore" }, { 0xE943, "Code" }, { 0xE946, "Info" }, { 0xE9CE, "Unknown" }, { 0xE9D9, "Diagnostic" },
    { 0xEB51, "Heart" }, { 0xEB52, "HeartFill" }, { 0xEBE8, "Bug" }, { 0xEC50, "FileExplorer" },
};
static uint16_t glyphs[0xF900 - 0xE000];       /* the installed ones, in code-point order */
static int nglyphs = -1, gshow[0xF900 - 0xE000], ngshow;   /* -1: not looked for yet */
static char gsearch[64];
static const char *glyph_name(uint32_t cp) {
    int lo = 0, hi = (int)(sizeof GNAMES / sizeof GNAMES[0]) - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (GNAMES[m].cp == cp) return GNAMES[m].name; if (GNAMES[m].cp < cp) lo = m + 1; else hi = m - 1; }
    return "";
}
static void glyph_filter(void) {
    int i;
    char hex[8];
    const char *q = gsearch;
    if ((q[0] == 'U' || q[0] == 'u') && q[1] == '+') q += 2;
    else if (q[0] == '0' && (q[1] == 'x' || q[1] == 'X')) q += 2;
    ngshow = 0;
    for (i = 0; i < nglyphs; i++) {
        snprintf(hex, sizeof hex, "%04X", glyphs[i]);
        if (ci(glyph_name(glyphs[i]), gsearch) || ci(hex, q)) gshow[ngshow++] = i;
    }
}
static void glyph_scan(void) {                 /* once, on first use: ask the fonts about each private-use character */
    uint32_t cp;
    if (nglyphs >= 0) return;
    nglyphs = 0;
    for (cp = 0xE000; cp < 0xF900; cp++) if (gy_icon_glyph_has(cp)) glyphs[nglyphs++] = (uint16_t)cp;
    glyph_filter();
}
static void glyph_go(int dir) {
    int i;
    if (!ngshow) return;
    for (i = 0; i < ngshow && glyphs[gshow[i]] != gsel; i++) {}
    i = i == ngshow ? 0 : (i + dir + ngshow) % ngshow;
    gsel = glyphs[gshow[i]];
}

/* --- side by side: one idea, three kinds of icon (-1 / 0: that kind has none) -------------------------- */
static const struct { const char *idea; int line, pix; uint16_t glyph; } SIDE[] = {
    { "Search", GY_ICON_SEARCH, GY_PIX_LENS, 0xE721 },     { "Check", GY_ICON_CHECK, GY_PIX_OK_TICK, 0xE73E },
    { "Close", GY_ICON_CLOSE, GY_PIX_CROSS, 0xE711 },      { "Add", GY_ICON_PLUS, -1, 0xE710 },
    { "Remove", GY_ICON_MINUS, -1, 0xE738 },               { "Up", GY_ICON_UP, GY_PIX_ARROW_UP, 0xE70E },
    { "Down", GY_ICON_DOWN, GY_PIX_ARROW_DOWN, 0xE70D },   { "Left", GY_ICON_LEFT, GY_PIX_ARROW_LEFT, 0xE76B },
    { "Right", GY_ICON_RIGHT, GY_PIX_ARROW_RIGHT, 0xE76C }, { "Menu", -1, GY_PIX_BURGER_MENU, 0xE700 },
    { "Open", -1, GY_PIX_FOLDER_OPEN, 0xE8E5 },            { "Save", -1, GY_PIX_FILE_SAVE, 0xE74E },
    { "Folder", -1, GY_PIX_FOLDER, 0xE8B7 },               { "Copy", -1, GY_PIX_FILE_COPY, 0xE8C8 },
    { "Cut", -1, GY_PIX_FILE_CUT, 0xE8C6 },                { "Paste", -1, GY_PIX_FILE_PASTE, 0xE77F },
    { "Undo", -1, GY_PIX_UNDO, 0xE7A7 },                   { "Redo", -1, GY_PIX_REDO, 0xE7A6 },
    { "Delete", -1, GY_PIX_BIN, 0xE74D },                  { "Settings", -1, GY_PIX_GEAR, 0xE713 },
    { "Home", -1, GY_PIX_HOUSE, 0xE80F },                  { "Lock", -1, GY_PIX_LOCK_CLOSE, 0xE72E },
    { "Info", -1, GY_PIX_INFO, 0xE946 },                   { "Help", -1, GY_PIX_HELP, 0xE897 },
    { "Warning", -1, GY_PIX_WARNING, 0xE7BA },             { "Star", -1, GY_PIX_STAR, 0xE734 },
    { "Heart", -1, GY_PIX_HEART, 0xEB51 },                 { "Camera", -1, GY_PIX_PHOTO_CAMERA, 0xE722 },
    { "Print", -1, GY_PIX_PRINTER, 0xE749 },               { "Play", -1, GY_PIX_PLAYER_PLAY, 0xE768 },
    { "Pause", -1, GY_PIX_PLAYER_PAUSE, 0xE769 },          { "Stop", -1, GY_PIX_PLAYER_STOP, 0xE71A },
    { "Link", -1, GY_PIX_LINK, 0xE71B },                   { "Filter", -1, GY_PIX_FILTER, 0xE71C },
    { "Crop", -1, GY_PIX_CROP, 0xE7A8 },                   { "Rotate", -1, GY_PIX_ROTATE, 0xE7AD },
    { "Zoom in", -1, GY_PIX_ZOOM_BIG, 0xE8A3 },            { "Mail", -1, GY_PIX_MAILBOX, 0xE715 },
    { "Monitor", -1, GY_PIX_MONITOR, 0xE7F4 },             { "Edit", -1, GY_PIX_PENCIL, 0xE70F },
};
static const char *const LINE_NAMES[GY_ICON_COUNT] = { "CHECK", "DOWN", "RIGHT", "MINUS", "PLUS", "CLOSE", "UP", "LEFT", "SEARCH" };

/* --- moving through the list ---------------------------------------------------------------------------- */
static void go(int dir) {                      /* the previous / next icon in the list */
    int i;
    if (page == PG_GLYPHS) { glyph_go(dir); return; }
    if (!nlist) return;
    for (i = 0; i < nlist && list[i] != cur; i++) {}
    i = i == nlist ? 0 : (i + dir + nlist) % nlist;
    cur = list[i];
}
static void set_page(int p) { page = p; if (p == PG_GLYPHS) glyph_scan(); }
static void act_theme(void) { gy_theme_mode(gy_theme_light() ? GY_THEME_DARK : GY_THEME_LIGHT); }

static void keys(void) {
    int c = GY_KEYCODE(GY_MOD_CTRL, 0), s = GY_KEYCODE(GY_MOD_SHIFT, 0), i;
    if (gy_key_pressed('1')) set_page(PG_PIXELS);
    if (gy_key_pressed('2')) set_page(PG_GLYPHS);
    if (gy_key_pressed('3')) set_page(PG_COMPARE);
    if (gy_key_pressed(GY_KEY_UP)) go(-1);
    if (gy_key_pressed(GY_KEY_DOWN)) go(1);
    if (gy_key_pressed(c | 'C')) act_copy();
    if (gy_key_pressed(GY_KEY_F2)) act_theme();
    if (gy_key_pressed(GY_KEY_F1)) gy_modal_open("about");
    if (gy_key_pressed(c | 'O')) act_load();
    if (gy_key_pressed(c | 'S')) act_save();
    if (gy_key_pressed(c | 'E')) act_export();
    if (gy_key_pressed(c | s | 'E')) act_sheet();
    if (gy_key_pressed(c | s | 'X')) act_export_sizes();
    if (page != PG_PIXELS) return;
    if (gy_key_pressed(GY_KEY_F5)) view_size = 16;
    if (gy_key_pressed(GY_KEY_F6)) view_size = 20;
    if (gy_key_pressed(GY_KEY_F7)) view_size = 24;
    for (i = 0; i < T_COUNT; i++) if (gy_key_pressed(TOOL_KEYS[i])) tool = i;
    if (gy_key_pressed('M')) mirror = !mirror;
    if (gy_key_pressed(GY_KEY_DELETE)) edit(f_clear);
    if (gy_key_pressed('I')) edit(f_invert);
    if (gy_key_pressed('H')) edit(f_flip_h);
    if (gy_key_pressed('V')) edit(f_flip_v);
    if (gy_key_pressed('T')) edit(turn);
    if (gy_key_pressed('R')) act_revert();
    if (gy_key_pressed('O')) act_own();
    if (gy_key_pressed(s | GY_KEY_LEFT)) act_move(-1, 0);
    if (gy_key_pressed(s | GY_KEY_RIGHT)) act_move(1, 0);
    if (gy_key_pressed(s | GY_KEY_UP)) act_move(0, -1);
    if (gy_key_pressed(s | GY_KEY_DOWN)) act_move(0, 1);
    if (gy_key_pressed(c | 'Z')) act_undo();
    if (gy_key_pressed(c | 'Y')) act_redo();
    if (gy_key_pressed(c | 'V')) act_paste();
    if (gy_key_pressed(c | 'I')) act_import_dialog();
}

/* --- the pixel page ------------------------------------------------------------------------------------- */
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
        char lab[96];
        int s = gy_icon_get(list[i], NULL);
        gy_row(2, two);
        gy_icon(list[i]);
        snprintf(lab, sizeof lab, "%s  %s##%d", gy_icon_name(list[i]), s == GY_PIX_SRC_RAYGUI ? "" : src_name(s), list[i]);
        if (gy_select(lab, list[i] == cur)) cur = list[i];
    }
    gy_row(0, NULL);
    gy_scroll_end();
}

/* the grid: the tool draws while a button is held (left: ink, right: erase). The pen paints the opposite of the
   first pixel it touches, one undo step a stroke; the shapes show while dragged and land on release */
static struct { int on, ax, ay, lx, ly, v; uint16_t base[16]; } drag;
#define CELL 22.0f
static gy_rect grid_at;                        /* where the grid went in the last frame (the self test aims at it) */
static void grid(void) {
    const gy_theme *t = gy_theme_get();
    uint16_t r[16], show[16];
    gy_drag d;
    gy_rect g;
    int x, y, hx = -1, hy = -1;
    gy_icon_get(cur, r);
    gy_drag_area("grid", 16 * CELL, 16 * CELL, &d);
    g = grid_at = gy_last_rect();
    if (d.hover || d.held) {
        hx = (int)(d.x / CELL); hy = (int)(d.y / CELL);
        if (d.x < 0) hx = -1;
        if (d.y < 0) hy = -1;
        if (hx > 15) hx = 16;
        if (hy > 15) hy = 16;
    }
    if ((d.pressed & 3) && hx >= 0 && hx < 16 && hy >= 0 && hy < 16) {
        drag.on = 1; drag.ax = drag.lx = hx; drag.ay = drag.ly = hy; memcpy(drag.base, r, sizeof r);
        drag.v = (d.pressed & 2) ? 0 : tool == T_PEN || tool == T_FILL ? !px_get(r, hx, hy) : 1;
        if (tool == T_FILL) { flood(r, hx, hy, drag.v); change(cur, r, 0, 0); drag.on = 0; }
        else if (tool == T_PEN) { px_put(r, hx, hy, drag.v); change(cur, r, 0, M_NONE); merge_who = M_PEN; }
    }
    memcpy(show, r, sizeof r);
    if (drag.on) {
        int cx = hx < 0 ? 0 : hx > 15 ? 15 : hx, cy = hy < 0 ? 0 : hy > 15 ? 15 : hy;
        if (tool == T_PEN) {
            if ((d.held & 3) && (cx != drag.lx || cy != drag.ly)) {   /* a line from the last cell: no gaps */
                draw_line(r, drag.lx, drag.ly, cx, cy, drag.v);
                change(cur, r, 0, M_PEN);
                drag.lx = cx; drag.ly = cy;
            }
            memcpy(show, r, sizeof r);
        } else {
            memcpy(show, drag.base, sizeof show);
            if (tool == T_LINE) draw_line(show, drag.ax, drag.ay, cx, cy, drag.v);
            else draw_box(show, drag.ax, drag.ay, cx, cy, tool == T_FILLED, drag.v);
        }
        if (!(d.held & 3)) {                   /* the release: the shape lands, the stroke ends */
            if (tool != T_PEN && memcmp(show, r, sizeof r)) change(cur, show, 0, 0);
            drag.on = 0; merge_who = M_NONE;
        }
    }
    gy_canvas_box(g, t->field, t->border, 4, 1);
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            gy_rect c = { g.x + x * CELL + 1, g.y + y * CELL + 1, CELL - 2, CELL - 2 };
            int on = px_get(show, x, y);
            gy_canvas_rect(c, on ? t->text : (x / 4 + y / 4) & 1 ? t->panel : t->card, 3);
        }
    for (x = 4; x < 16; x += 4) {              /* the quarters, for counting pixels */
        gy_canvas_line(g.x + x * CELL, g.y + 2, g.x + x * CELL, g.y + 16 * CELL - 2, 1, t->border);
        gy_canvas_line(g.x + 2, g.y + x * CELL, g.x + 16 * CELL - 2, g.y + x * CELL, 1, t->border);
    }
    if (mirror) gy_canvas_dash(g.x + 8 * CELL, g.y, g.x + 8 * CELL, g.y + 16 * CELL, 2, 6, t->accent);
    if (hx >= 0 && hx < 16 && hy >= 0 && hy < 16 && !(d.held & 3)) {
        gy_rect c = { g.x + hx * CELL, g.y + hy * CELL, CELL, CELL };
        gy_canvas_box(c, 0, t->accent, 3, 2);
        if (mirror) { c.x = g.x + (15 - hx) * CELL; gy_canvas_box(c, 0, t->accent_hot, 3, 1); }
    }
}

/* the 20 and 24 px grid: the pen only (left draws, right erases; a stroke is one undo step), on the hand fix;
   the first stroke starts the fix from the scaled picture */
static gy_rect sgrid_at;
static struct { int on, lx, ly, v; } sdrag;
static void size_grid(void) {
    const gy_theme *t = gy_theme_get();
    int n = view_size, z = size_slot(n), x, y, hx = -1, hy = -1;
    float cell = CELL * 16 / (float)n;
    uint32_t r[24];
    gy_drag d;
    gy_rect g;
    size_rows(cur, n, r);
    gy_drag_area("sgrid", (float)n * cell, (float)n * cell, &d);
    g = sgrid_at = gy_last_rect();
    if ((d.hover || d.held) && d.x >= 0 && d.y >= 0) { hx = (int)(d.x / cell); hy = (int)(d.y / cell); if (hx >= n || hy >= n) hx = hy = -1; }
    if ((d.pressed & 3) && hx >= 0) {
        sdrag.on = 1; sdrag.lx = hx; sdrag.ly = hy; sdrag.v = (d.pressed & 2) ? 0 : !(r[hy] >> (n - 1 - hx) & 1);
        r[hy] = sdrag.v ? r[hy] | 1u << (n - 1 - hx) : r[hy] & ~(1u << (n - 1 - hx));
        change_size(cur, n, r, M_NONE); merge_who = M_PEN;
    } else if (sdrag.on && (d.held & 3) && hx >= 0 && (hx != sdrag.lx || hy != sdrag.ly)) {
        r[hy] = sdrag.v ? r[hy] | 1u << (n - 1 - hx) : r[hy] & ~(1u << (n - 1 - hx));
        change_size(cur, n, r, M_PEN); sdrag.lx = hx; sdrag.ly = hy;
    }
    if (sdrag.on && !(d.held & 3)) { sdrag.on = 0; merge_who = M_NONE; }
    gy_canvas_box(g, t->field, t->border, 4, 1);
    for (y = 0; y < n; y++)
        for (x = 0; x < n; x++) {
            gy_rect c = { g.x + x * cell + 1, g.y + y * cell + 1, cell - 2, cell - 2 };
            gy_canvas_rect(c, r[y] >> (n - 1 - x) & 1 ? t->text : (x / 4 + y / 4) & 1 ? t->panel : t->card, 3);
        }
    if (hx >= 0 && !(d.held & 3)) { gy_rect c = { g.x + hx * cell, g.y + hy * cell, cell, cell }; gy_canvas_box(c, 0, t->accent, 3, 2); }
    gy_text_col(t->text_dim, "%d px: %s", n, fix_on[z][cur - GY_PIX_FIRST] ? "a hand fix (Back to scaled drops it)" : "scaled from 16 px (draw to start a hand fix)");
}

/* a strip with the icon at 100, 200 and 300 % on a dark and a light card (the app's look and the other) */
static void preview_card(gy_rect a, gy_color bg, gy_color ink, gy_color dim) {
    int m;
    float x = a.x + 12;
    gy_canvas_rect(a, bg, 6);
    for (m = 1; m <= 3; m++) {
        float s = 16.0f * (float)m / gy_scale();
        gy_canvas_icon(cur, x, a.y + (a.h - s) / 2, m, ink);
        x += s + 14;
    }
    gy_canvas_text((int)x, (int)(a.y + (a.h - gy_line_height()) / 2), gy_icon_name(cur), dim);
}
static void preview(void) {
    static const float two[2] = { -1, -1 };
    gy_drag d;
    gy_rect a;
    gy_section("Preview");
    gy_row(2, two);
    gy_drag_area("pv_dark", 0, 64, &d);
    a = gy_last_rect(); preview_card(a, GY_RGB(0x1E, 0x1F, 0x24), GY_RGB(0xEC, 0xEC, 0xEA), GY_RGB(0x9A, 0x9C, 0xA4));
    gy_drag_area("pv_light", 0, 64, &d);
    a = gy_last_rect(); preview_card(a, GY_RGB(0xF6, 0xF5, 0xF1), GY_RGB(0x1E, 0x1F, 0x24), GY_RGB(0x6A, 0x6C, 0x74));
    gy_label_icon(cur, "Beside a text label");
    gy_button_pix("A button##pv", cur);
    gy_row(0, NULL);
}

static void import_panel(void) {
    static const float three[3] = { -1, 90, 90 };
    const gy_theme *t = gy_theme_get();
    gy_section("Picture into icon");
    if (!imp.img) {
        gy_text_col(t->text_dim, "Ctrl+I a file, drop one on the window, or Ctrl+V a copied picture");
        if (gy_button_pix("Make a picture file into this icon...##imp", GY_PIX_FILETYPE_IMAGE)) act_import_dialog();
        return;
    }
    gy_text_col(t->text_dim, "From %s, %d x %d", imp.from, imp.w, imp.h);
    gy_row(3, three);
    if (gy_slider_ex("Threshold##imp", &imp.threshold, 0.05f, 0.95f, 0.05f, "%.2f", 0)) import_apply();
    if (gy_check("Invert##imp", &imp.invert)) import_apply();
    if (gy_button("Done##imp")) { import_close(); say("Kept the picture in %s", gy_icon_name(cur)); }
    gy_row(0, NULL);
}

static void pixel_page(void) {
    static const float tl[T_COUNT + 2] = { -1, -1, -1, -1, -1, 12, -1 }, ed[9] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    const gy_theme *t = gy_theme_get();
    int s = gy_icon_get(cur, NULL), i, n = gy_dropped_files();
    if (n) import_file(gy_dropped_file(0));    /* a file dropped anywhere on the window */
    gy_split("main", GY_H, &split_pos, 300);
    icon_list();
    gy_pane();
    gy_section("Icon");
    gy_text("GY_PIX_%s   (%s)", gy_icon_name(cur), src_name(s));
    gy_row(T_COUNT + 2, tl);
    for (i = 0; i < T_COUNT; i++) { char lab[24]; snprintf(lab, sizeof lab, "%s  %c##tool", TOOLS[i], TOOL_KEYS[i]); if (gy_select(lab, tool == i)) tool = i; }
    gy_spacer();
    if (gy_select("Mirror  M##mir", mirror)) mirror = !mirror;
    gy_row(9, ed);
    if (gy_button("Clear")) edit(f_clear);
    if (gy_button("Invert")) edit(f_invert);
    if (gy_button("Flip H")) edit(f_flip_h);
    if (gy_button("Flip V")) edit(f_flip_v);
    if (gy_button("Turn")) edit(turn);
    if (gy_button("raygui's")) act_revert();
    if (gy_button("Own")) act_own();
    if (gy_button_pix("Undo##u", GY_PIX_UNDO)) act_undo();
    if (gy_button_pix("Redo##r", GY_PIX_REDO)) act_redo();
    gy_row(0, NULL);
    {   static const char *const zs[NSIZES] = { "16 px  F5", "20 px  F6", "24 px  F7" };
        static const float w5[5] = { -1, -1, -1, 12, -1 };
        int z;
        gy_row(5, w5);
        for (z = 0; z < NSIZES; z++) if (gy_select(zs[z], view_size == SIZES[z])) view_size = SIZES[z];
        gy_spacer();
        if (view_size != 16 && gy_button("Back to scaled##sz") && fix_on[size_slot(view_size)][cur - GY_PIX_FIRST]) change_size(cur, view_size, NULL, 0);
        else if (view_size == 16 && gy_button("Export sizes##sz")) act_export_sizes();
        gy_row(0, NULL);
    }
    if (view_size == 16) grid(); else size_grid();
    gy_text_col(t->text_dim, "%d undo, %d redo   left draws, right erases", nundo, nredo);
    preview();
    import_panel();
}

/* --- the glyph page ----------------------------------------------------------------------------------- */
#define GCOLS 6
static void glyph_page(void) {
    static const float cols[GCOLS] = { -1, -1, -1, -1, -1, -1 }, fmts[GF_COUNT] = { -1, -1, -1 }, two[2] = { -1, -1 };
    const gy_theme *t = gy_theme_get();
    int first, last, i, k;
    char u[5], lab[48], txt[GF_COUNT][64];
    glyph_scan();
    gy_split("main", GY_H, &split_pos, 300);
    gy_section("Glyphs");
    if (gy_field("##gsearch", gsearch, sizeof gsearch, GY_FIELD_SEARCH, "Search: a name or a code (E721)") & GY_EDIT_CHANGED) glyph_filter();
    gy_text_col(nglyphs ? t->text_dim : t->warn, nglyphs ? "%d installed, %d shown, %d named" : "No icon font on this PC (%d)", nglyphs, ngshow,
                (int)(sizeof GNAMES / sizeof GNAMES[0]));
    gy_scroll_begin("glist", 0);
    gy_scroll_rows((ngshow + GCOLS - 1) / GCOLS, &first, &last);
    for (i = first; i <= last && i * GCOLS < ngshow; i++) {
        gy_row(GCOLS, cols);
        for (k = 0; k < GCOLS; k++) {
            uint32_t cp;
            if (i * GCOLS + k >= ngshow) { gy_spacer(); continue; }
            cp = glyphs[gshow[i * GCOLS + k]];
            gy_icon_glyph_utf8(cp, u);
            snprintf(lab, sizeof lab, "%s##g%04X", u, (unsigned)cp);
            if (gy_select(lab, cp == gsel)) gsel = cp;
            if (gy_hovered()) { snprintf(lab, sizeof lab, "U+%04X %s", (unsigned)cp, glyph_name(cp)); gy_tip(lab); }
        }
    }
    gy_row(0, NULL);
    gy_scroll_end();
    gy_pane();
    gy_section("Glyph");
    if (big_font >= 0) gy_font(big_font);
    gy_icon_glyph(gsel);
    gy_font(0);
    gy_text("U+%04X   %s", (unsigned)gsel, glyph_name(gsel)[0] ? glyph_name(gsel) : "(no name here)");
    if (!gy_icon_glyph_has(gsel)) gy_text_col(t->warn, "No installed font has it");
    for (k = 0; k < GF_COUNT; k++) glyph_text(gsel, k, txt[k], sizeof txt[k]);
    gy_section("Copy as (Ctrl+C copies the chosen one)");
    gy_row(GF_COUNT, fmts);
    for (k = 0; k < GF_COUNT; k++) {
        snprintf(lab, sizeof lab, "%s##gf%d", txt[k], k);
        if (gy_select(lab, gformat == k)) { gformat = k; act_copy(); }
    }
    gy_row(0, NULL);
    gy_section("In use");
    gy_icon_glyph_utf8(gsel, u);
    gy_row(2, two);
    snprintf(lab, sizeof lab, "%s  A button##gb", u); gy_button(lab);
    snprintf(lab, sizeof lab, "%s  The accent##ga", u); gy_button_accent(lab);
    gy_row(0, NULL);
    gy_text("%s  beside text: the glyph is as tall as the font", u);
    gy_text_wrap("These glyphs come from the icon fonts installed with Windows (Segoe Fluent Icons on Windows 11, "
                 "Segoe MDL2 Assets on Windows 10). An app uses them by code point and must not ship the fonts. "
                 "Before a label leans on one, ask gy_icon_glyph_has, and keep a GY_PIX_* icon for older Windows.");
    gy_split_end();
}

/* --- the compare page --------------------------------------------------------------------------------- */
static void compare_page(void) {
    static const float cols[5] = { 140, 60, 60, 60, -1 };
    const gy_theme *t = gy_theme_get();
    int i, first, last;
    gy_section("One idea, three kinds of icon");
    gy_text_col(t->text_dim, "GUICy's line icons (GY_ICON_*, drawn at any size), the pixel icons (GY_PIX_*) and Windows' glyphs");
    gy_row(5, cols);
    gy_text_col(t->text_dim, "Idea"); gy_text_col(t->text_dim, "Line"); gy_text_col(t->text_dim, "Pixel");
    gy_text_col(t->text_dim, "Glyph"); gy_text_col(t->text_dim, "Names (click: open it in its page)");
    gy_scroll_begin("side", 0);
    gy_scroll_rows((int)(sizeof SIDE / sizeof SIDE[0]), &first, &last);
    for (i = first; i <= last && i < (int)(sizeof SIDE / sizeof SIDE[0]); i++) {
        char lab[96];
        gy_row(5, cols);
        gy_text("%s", SIDE[i].idea);
        if (SIDE[i].line >= 0) { snprintf(lab, sizeof lab, "GY_ICON_%s##l%d", LINE_NAMES[SIDE[i].line], i); gy_button_icon(lab, SIDE[i].line); } else gy_text_col(t->text_off, "-");
        if (SIDE[i].pix > 0) { snprintf(lab, sizeof lab, "##p%d", i); if (gy_button_pix(lab, SIDE[i].pix)) { cur = SIDE[i].pix; set_page(PG_PIXELS); } } else gy_text_col(t->text_off, "-");
        if (gy_icon_glyph_has(SIDE[i].glyph)) { char u[5]; gy_icon_glyph_utf8(SIDE[i].glyph, u); snprintf(lab, sizeof lab, "%s##q%d", u, i); if (gy_button(lab)) { gsel = SIDE[i].glyph; set_page(PG_GLYPHS); } }
        else gy_text_col(t->text_off, "-");
        snprintf(lab, sizeof lab, "%s%s%s%s  U+%04X %s", SIDE[i].line >= 0 ? "GY_ICON_" : "", SIDE[i].line >= 0 ? LINE_NAMES[SIDE[i].line] : "",
                 SIDE[i].line >= 0 ? "  " : "", SIDE[i].pix > 0 ? gy_icon_name(SIDE[i].pix) : "", (unsigned)SIDE[i].glyph, glyph_name(SIDE[i].glyph));
        gy_text_col(t->text_dim, "%s", lab);
    }
    gy_row(0, NULL);
    gy_scroll_end();
}

/* --- the frame ---------------------------------------------------------------------------------------- */
static void about(void) {
    if (gy_modal_begin("about", "About gyicons", 680, 0)) {
        const char *s = RAYGUI_NOTICE;
        int i;
        gy_text_wrap("gyicons edits GUICy's pixel icons and browses Windows' icon glyphs. Every action is one click or one key away:");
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
static void top_bar(void) {
    static const float bar[9] = { 150, 150, 150, -1, 240, 70, 70, 70, 70 };
    int p = page;
    gy_row(9, bar);
    if (gy_chips(PAGES, 3, &p)) set_page(p);
    gy_spacer();
    gy_field("##gyi", path, sizeof path, 0, ".gyi file");
    if (gy_button("Load")) act_load();
    if (gy_button("Save")) act_save();
    if (gy_button("Export")) act_export();
    if (gy_button(gy_theme_light() ? "Dark" : "Light")) act_theme();
    gy_row(0, NULL);
}
static void ui(void) {
    if (big_font < 0) big_font = gy_font_add("Segoe UI", 56, 0);
    keys();
    top_bar();
    if (page == PG_PIXELS) { pixel_page(); gy_split_end(); }
    else if (page == PG_GLYPHS) glyph_page();
    else compare_page();
    if (status[0]) gy_text_col(gy_theme_get()->text_dim, "%s", status);
    else gy_text_col(gy_theme_get()->text_dim, "F1: the keys and raygui's credit   Ctrl+E: the C table %s   Ctrl+Shift+E: the sheet %s", cpath, spath);
    about();
}

static void setup(int argc, char **argv) {
    int i;
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) orig_src[i - GY_PIX_FIRST] = gy_icon_get(i, orig[i - GY_PIX_FIRST]);
    filter();
    if (argc >= 2 && argv[1][0] != '-') { snprintf(path, sizeof path, "%s", argv[1]); act_load(); }
}

/* --used DIR: every .c / .h under DIR (not .git, build, work) searched for GY_PIX_NAME (a whole word); prints
   "used NAME N", then "unused NAME", then a count line; GY_ICON_* (the line icons) are counted on the last line */
static int used_n[GY_PIX_COUNT], used_line, used_files;
static int ident_ch(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }
static void used_scan_text(const char *t) {
    const char *p = t;
    while ((p = strstr(p, "GY_")) != NULL) {
        const char *q = p + 3, *e;
        int i;
        if (p > t && ident_ch((unsigned char)p[-1])) { p = q; continue; }
        for (e = q; ident_ch((unsigned char)*e); e++) {}
        if (!strncmp(q, "PIX_", 4)) {
            size_t l = (size_t)(e - q - 4);
            for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) { const char *nm = gy_icon_name(i); if (strlen(nm) == l && !strncmp(nm, q + 4, l)) { used_n[i - GY_PIX_FIRST]++; break; } }
        } else if (!strncmp(q, "ICON_", 5) && e > q + 5) used_line++;
        p = e;
    }
}
static void used_walk(const wchar_t *dir, int depth) {
    wchar_t pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    if (depth > 24 || wcslen(dir) > MAX_PATH) return;
    swprintf(pat, MAX_PATH * 2, L"%ls\\*", dir);
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const wchar_t *n = fd.cFileName;
        size_t l = wcslen(n);
        swprintf(pat, MAX_PATH * 2, L"%ls\\%ls", dir, n);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (n[0] != '.' && wcscmp(n, L"build") && wcscmp(n, L"work") && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) used_walk(pat, depth + 1);
        } else if (l > 2 && (!_wcsicmp(n + l - 2, L".c") || !_wcsicmp(n + l - 2, L".h"))) {
            FILE *f = _wfopen(pat, L"rb");
            if (f) {
                long sz;
                char *b;
                fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
                if (sz >= 0 && (b = (char *)malloc((size_t)sz + 1)) != NULL) { b[fread(b, 1, (size_t)sz, f)] = 0; used_scan_text(b); free(b); used_files++; }
                fclose(f);
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static int used_report(const char *dir) {
    wchar_t w[MAX_PATH];
    int i, u = 0;
    memset(used_n, 0, sizeof used_n); used_line = used_files = 0;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, dir, -1, w, MAX_PATH)) return -1;
    {   DWORD a = GetFileAttributesW(w); if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) return -1; }
    used_walk(w, 0);
    for (i = 0; i < GY_PIX_COUNT; i++) if (used_n[i]) { printf("used %s %d\n", gy_icon_name(GY_PIX_FIRST + i), used_n[i]); u++; }
    for (i = 0; i < GY_PIX_COUNT; i++) if (!used_n[i]) printf("unused %s\n", gy_icon_name(GY_PIX_FIRST + i));
    printf("%d of %d pixel icons used in %d file(s); %d GY_ICON_* use(s)\n", u, GY_PIX_COUNT, used_files, used_line);
    return u;
}
/* --- the self test: everything above, off screen ------------------------------------------------------- */
static int npass, nfail;
static void check(int ok, const char *what) { printf("%s %s\n", ok ? "PASS" : "FAIL", what); if (ok) npass++; else nfail++; }
static void frames(int n) { int i; for (i = 0; i < n; i++) { gy_begin(); ui(); gy_end(); } }
static int popcount16(const uint16_t *r) { int n = 0, k; for (k = 0; k < 16; k++) { uint16_t v = r[k]; while (v) { n += v & 1; v >>= 1; } } return n; }
static void mouse_cell(int x, int y) { gy_input_mouse((int)(grid_at.x + (x + 0.5f) * CELL), (int)(grid_at.y + (y + 0.5f) * CELL)); }
static int selftest(void) {
    uint16_t r[16], a[16], b[16];
    char tmp[MAX_PATH * 3], t[200];
    wchar_t wt[MAX_PATH];
    int k, img, img2, depth;
    if (!gy_offscreen(1100, 820)) { printf("FAIL gy_offscreen: %s\n", gy_last_error()); return 1; }
    gy_scale_set(1);
    setup(1, NULL);
    gy_input_mouse(-100, -100);
    frames(2);

    /* the shapes on rows */
    memset(r, 0, 32); draw_line(r, 0, 0, 15, 15, 1);
    check(popcount16(r) == 16 && px_get(r, 7, 7) && px_get(r, 15, 15), "a line corner to corner sets the 16 diagonal pixels");
    memset(r, 0, 32); draw_box(r, 0, 0, 15, 15, 0, 1);
    check(popcount16(r) == 60 && !px_get(r, 5, 5), "a box round the grid is its 60 edge pixels");
    memset(r, 0, 32); draw_box(r, 3, 3, 0, 0, 1, 1);
    check(popcount16(r) == 16, "a filled box dragged backwards fills 4 x 4");
    memset(r, 0, 32); draw_box(r, 0, 0, 15, 15, 0, 1); flood(r, 5, 5, 1);
    check(popcount16(r) == 256, "fill inside a box fills the rest");
    memset(r, 0, 32); draw_line(r, 0, 8, 15, 8, 1); flood(r, 0, 0, 1);
    check(popcount16(r) == 9 * 16 && !px_get(r, 0, 9), "fill stops at a line");
    mirror = 1; memset(r, 0, 32); px_put(r, 2, 4, 1); draw_line(r, 0, 0, 3, 0, 1); mirror = 0;
    check(px_get(r, 13, 4) && px_get(r, 15, 0) && px_get(r, 12, 0) && popcount16(r) == 10, "the mirror draws at 15 - x");
    for (k = 0; k < 16; k++) a[k] = (uint16_t)(0x1234u * (unsigned)(k + 1) ^ 0x9E37u);
    memcpy(r, a, 32); turn(r); memcpy(b, r, 32); turn(r); turn(r); turn(r);
    check(!memcmp(r, a, 32) && memcmp(b, a, 32) && px_get(b, 15, 0) == px_get(a, 0, 0), "four turns are the picture again; one moves the top-left to the top-right");
    memcpy(r, a, 32); f_flip_h(r); f_flip_v(r); f_flip_h(r); f_flip_v(r);
    check(!memcmp(r, a, 32), "flips twice each are the picture again");

    /* the grid with the mouse: the pen is one undo step a stroke, a box lands on release, undo and redo */
    cur = GY_PIX_FILE; edit(f_clear); depth = nundo;
    page = PG_PIXELS; tool = T_PEN; frames(2);  /* the grid's place is known after a frame */
    check(grid_at.w > 300, "the grid is on the page");
    depth = nundo;
    mouse_cell(1, 1); gy_input_button(0, 1); frames(1);
    mouse_cell(6, 1); frames(1);
    mouse_cell(6, 6); frames(1);
    gy_input_button(0, 0); frames(1);
    gy_icon_get(cur, b);
    check(nundo == depth + 1 && popcount16(b) == 11 && px_get(b, 4, 1) && px_get(b, 6, 4), "a pen stroke with the mouse over three cells is one undo step, 11 pixels, no gaps");
    act_undo(); gy_icon_get(cur, b);
    check(popcount16(b) == 0, "undo takes the whole stroke back");
    act_redo(); gy_icon_get(cur, b);
    check(popcount16(b) == 11, "redo puts it back");
    tool = T_FILLED; depth = nundo;
    mouse_cell(10, 10); gy_input_button(1, 1); frames(1);   /* the right button erases with the tool */
    mouse_cell(0, 0); frames(1);
    gy_icon_get(cur, b);
    check(popcount16(b) == 11 && nundo == depth, "a box being dragged only shows: the icon is unchanged");
    gy_input_button(1, 0); frames(1);
    gy_icon_get(cur, b);
    check(popcount16(b) == 0 && nundo == depth + 1, "on release the erasing box lands, one undo step");
    tool = T_FILL; mirror = 1;
    mouse_cell(3, 3); gy_input_button(0, 1); frames(1); gy_input_button(0, 0); frames(1);
    gy_icon_get(cur, b);
    check(popcount16(b) == 256, "a click with fill fills the empty icon");
    mirror = 0; tool = T_PEN;
    gy_input_mouse(-100, -100); frames(1);

    /* a picture into an icon: in memory, from a PNG file, and through the (off-screen) clipboard */
    {   static uint32_t px[48 * 32];
        int x, y;
        for (y = 0; y < 32; y++) for (x = 0; x < 48; x++) {   /* a dark disc on white, wider than tall */
            int dx = 2 * x - 47, dy = 2 * y - 31;   /* about the picture's centre, 23.5, 15.5 */
            px[y * 48 + x] = dx * dx + dy * dy <= 400 ? 0xFF202020u : 0xFFFFFFFFu;
        }
        img = gy_image_make(48, 32, px, GY_FMT_BGRA);
        check(img && picture_rows(img, 0.5f, 0, a), "a 48 x 32 picture fits into 16 x 16");
        check(px_get(a, 8, 8) && px_get(a, 7, 7) && !px_get(a, 0, 0) && !px_get(a, 15, 8) && !px_get(a, 8, 2), "the disc lands in the middle, the white stays clear");
        memcpy(b, a, 32); f_flip_h(b);
        check(!memcmp(a, b, 32), "the disc's icon is symmetric");
        picture_rows(img, 0.5f, 1, b);
        check(popcount16(a) + popcount16(b) == 256, "invert sets exactly the other pixels");
        for (y = 0; y < 32; y++) for (x = 0; x < 32; x++) px[y * 32 + x] = x >= 8 && x < 24 && y >= 8 && y < 24 ? 0xFFFFFFFFu : 0;   /* white square, see-through */
        img2 = gy_image_make(32, 32, px, GY_FMT_BGRA);
        check(img2 && picture_rows(img2, 0.5f, 0, b) && popcount16(b) == 64 && px_get(b, 4, 4) && !px_get(b, 3, 4), "white on a see-through ground counts by its alpha");
        gy_image_free(img2);

        /* through a PNG file (the drop and the file dialog take this way) */
        GetTempPathW(MAX_PATH, wt);
        WideCharToMultiByte(CP_UTF8, 0, wt, -1, tmp, (int)sizeof tmp - 40, NULL, NULL);
        strcat(tmp, "gyicons_selftest_disc.png");
        for (y = 0; y < 32; y++) for (x = 0; x < 48; x++) { int dx = 2 * x - 47, dy = 2 * y - 31; px[y * 48 + x] = dx * dx + dy * dy <= 400 ? 0xFF202020u : 0xFFFFFFFFu; }
        check(write_png(tmp, px, 48, 32), "the test picture is written as a PNG");
        cur = GY_PIX_FILE_NEW; depth = nundo;
        import_file(tmp);
        gy_icon_get(cur, b);
        check(imp.img && !memcmp(a, b, 32) && gy_icon_get(cur, NULL) == GY_PIX_SRC_OWN, "the PNG read back makes the same icon, marked own");
        imp.threshold = 0.9f; import_apply(); imp.threshold = 0.2f; import_apply();
        check(nundo == depth + 1, "tuning the threshold keeps one undo step");
        act_undo(); gy_icon_get(cur, b);
        check(!memcmp(b, orig[GY_PIX_FILE_NEW - GY_PIX_FIRST], 32), "undo gives the icon its picture back");
        import_close();
        if (MultiByteToWideChar(CP_UTF8, 0, tmp, -1, wt, MAX_PATH)) DeleteFileW(wt);

        /* the clipboard: GUICy's own off screen, never the system's */
        cur = GY_PIX_FILE_ADD;
        check(gy_clipboard_image_set(img), "the picture goes on the (off-screen) clipboard");
        imp.threshold = 0.5f;                  /* the threshold stays from one picture to the next */
        act_paste(); gy_icon_get(cur, b);
        check(!memcmp(a, b, 32), "Ctrl+V of a picture makes the same icon");
        import_close();
        gy_image_free(img);
        act_copy();
        cur = GY_PIX_FILE_DELETE; act_paste(); gy_icon_get(cur, r);
        check(!memcmp(a, r, 32), "Ctrl+C then Ctrl+V of rows copies the icon as text");
        check(text_rows("{ 0x0001, 2, 3, 4, 5, 6, 7, 8, 9, a, b, c, d, e, f, 0x8000 }", r) && r[15] == 0x8000 && r[9] == 0xa && !text_rows("1 2 3", r),
              "the rows' text reads 16 hex numbers and refuses fewer");
    }

    /* the glyphs */
    glyph_scan();
    for (k = 1; k < (int)(sizeof GNAMES / sizeof GNAMES[0]) && GNAMES[k - 1].cp < GNAMES[k].cp; k++) {}
    check(k == (int)(sizeof GNAMES / sizeof GNAMES[0]), "the glyph names are in code-point order (the lookup halves)");
    printf("     %d glyphs installed\n", nglyphs);
    check(nglyphs > 500, "the installed icon fonts have over 500 glyphs");
    snprintf(gsearch, sizeof gsearch, "search"); glyph_filter();
    for (k = 0; k < ngshow && glyphs[gshow[k]] != 0xE721; k++) {}
    check(k < ngshow, "searching \"search\" finds U+E721");
    snprintf(gsearch, sizeof gsearch, "U+E8B7"); glyph_filter();
    check(ngshow == 1 && glyphs[gshow[0]] == 0xE8B7, "searching U+E8B7 finds that one glyph (Folder)");
    gsearch[0] = 0; glyph_filter();
    glyph_text(0xE721, GF_CODE, t, sizeof t); check(!strcmp(t, "U+E721"), "copy as code point: U+E721");
    glyph_text(0xE721, GF_UTF8, t, sizeof t); check(!strcmp(t, "\"\\xEE\\x9C\\xA1\""), "copy as UTF-8 C string: \"\\xEE\\x9C\\xA1\"");
    glyph_text(0xE721, GF_CALL, t, sizeof t); check(!strcmp(t, "gy_icon_glyph(0xE721)"), "copy as a call: gy_icon_glyph(0xE721)");
    page = PG_GLYPHS; gsel = 0xE721; gformat = GF_UTF8; act_copy();
    check(!strcmp(gy_clipboard_get(), "\"\\xEE\\x9C\\xA1\""), "Ctrl+C on the glyph page copies the chosen form");
    gsel = 0xE721; glyph_go(1);
    check(gsel > 0xE721, "Down moves to the next glyph");

    /* the export and the sheet */
    {   sbuf sb = export_text();
        check(!sb.bad && sb.at > 1000 && strstr(sb.p, "gyicons_install") && strstr(sb.p, "GY_PIX_FILE_ADD, GY_PIX_SRC_OWN"), "the C table holds the icons and gyicons_install");
        free(sb.p);
    }
    {   int w, h, x, y, ink = 0;
        uint32_t *px = sheet_pixels(&w, &h);
        for (y = 0; px && y < SHEET_CELL; y++) for (x = 0; x < SHEET_CELL; x++) ink += px[y * w + x] != 0xFFF4F4F2u;
        gy_icon_get(GY_PIX_FIRST, r);
        check(px && w == SHEET_COLS * SHEET_CELL && ink == popcount16(r) * 4, "the sheet draws each icon at 200 %");
        free(px);
    }

    /* (1.0) undo by the keys, the 20 / 24 px hand fixes, their side file and export, --used */
    {   uint32_t z20[24], z24[24], q[24];
        char sp[MAX_PATH * 3 + 8], *bb;
        sbuf sb;
        int before;
        page = PG_PIXELS; view_size = 16;
        cur = GY_PIX_FILE; edit(f_clear); edit(f_invert); depth = nundo;
        gy_input_key(GY_KEY_CTRL, 1); gy_input_key('Z', 1); frames(1); gy_input_key('Z', 0); frames(1);
        gy_icon_get(cur, b);
        check(nundo == depth - 1 && popcount16(b) == 0, "Ctrl+Z undoes the last edit");
        gy_input_key('Y', 1); frames(1); gy_input_key('Y', 0); gy_input_key(GY_KEY_CTRL, 0); frames(1);
        gy_icon_get(cur, b);
        check(nundo == depth && popcount16(b) == 256, "Ctrl+Y redoes it");
        memset(r, 0, 32); r[0] = 0x8000; r[15] = 0x0001; change(cur, r, 0, 0);
        size_rows(cur, 24, z24); size_rows(cur, 20, z20);
        check((z24[0] >> 23 & 1) && (z24[23] & 1) && !(z24[2] >> 23 & 1) && (z20[0] >> 19 & 1) && (z20[19] & 1),
              "20 and 24 px scale the picture: corners stay corners");
        gy_input_key(GY_KEY_F7, 1); frames(1); gy_input_key(GY_KEY_F7, 0); frames(2);
        check(view_size == 24 && sgrid_at.w > 100, "F7 shows the 24 px grid");
        depth = nundo;
        gy_input_mouse((int)(sgrid_at.x + sgrid_at.w * 11.5f / 24), (int)(sgrid_at.y + sgrid_at.h * 11.5f / 24));
        gy_input_button(0, 1); frames(1);
        gy_input_mouse((int)(sgrid_at.x + sgrid_at.w * 13.5f / 24), (int)(sgrid_at.y + sgrid_at.h * 11.5f / 24)); frames(1);
        gy_input_button(0, 0); frames(1); gy_input_mouse(-100, -100); frames(1);
        size_rows(cur, 24, q);
        check(fix_on[1][cur - GY_PIX_FIRST] && nundo == depth + 1 && (q[11] >> 12 & 1) && (q[11] >> 10 & 1) && (q[0] >> 23 & 1),
              "a pen stroke at 24 px starts a hand fix from the scaled picture: one undo step");
        size_rows(cur, 16, q);
        check(popcount16(r) == 2 && q[0] == 0x8000, "the 16 px picture is untouched by the fix");
        act_undo();
        check(!fix_on[1][cur - GY_PIX_FIRST], "undo drops the new fix");
        act_redo();
        check(fix_on[1][cur - GY_PIX_FIRST], "redo puts it back");
        sb = export_sizes_text();
        check(!sb.bad && strstr(sb.p, "gyicons_px20[") && strstr(sb.p, "gyicons_px24[") && strstr(sb.p, "FILE, hand fix"), "the size export holds 16, 20 and 24 px and names the fix");
        snprintf(cpath, sizeof cpath, "%s", tmp); strcat(cpath, "_sizes.h");
        check(write_file(cpath, sb.p, sb.at), "the size export writes");
        free(sb.p);
        snprintf(path, sizeof path, "%s", tmp); strcat(path, "_sz.gyi");
        act_save();
        sizes_path(path, sp, sizeof sp);
        before = sizes_count();
        bb = (char *)malloc(1 << 16);
        {   int nb = bb ? gy_icons_save(bb, 1 << 16) : -1;
            check(nb > 0 && !strstr(bb, "gyi-sizes"), "the .gyi itself is as before (the fixes go to the side file)");
        }
        free(bb);
        change_size(cur, 24, NULL, 0);
        check(!fix_on[1][cur - GY_PIX_FIRST], "Back to scaled drops the fix");
        act_load();
        check(before == 1 && sizes_count() == 1 && fix_on[1][cur - GY_PIX_FIRST], "the side file brings the fix back on load");
        sizes_parse("gyi-sizes 1\nNOSUCH 24 0 0\nFILE 20 x\n");
        check(sizes_count() == 0, "a side file's bad lines are skipped");
        check(sizes_parse("icons 1\n") == -1, "a file that is not a side file is refused");
        view_size = 16;
        used_scan_text("x = GY_PIX_FILE; y = GY_PIX_FILE_OPEN + GY_PIX_FILE; z = MY_GY_PIX_FILE; GY_ICON_SEARCH");
        check(used_n[GY_PIX_FILE - GY_PIX_FIRST] == 2 && used_n[GY_PIX_FILE_OPEN - GY_PIX_FIRST] == 1 && used_line == 1, "--used counts whole names only");
        memset(used_n, 0, sizeof used_n); used_line = 0;
        check(used_report("Z:\\no\\such\\dir\\x2") == -1, "--used refuses a folder that is not there");
        DeleteFileA(sp); DeleteFileA(path); DeleteFileA(cpath);
    }
    /* every page draws, dark and light */
    for (k = 0; k < 6; k++) { page = k % 3; if (k == 3) gy_theme_mode(GY_THEME_LIGHT); frames(2); }
    check(gy_theme_light(), "the pages draw in dark and in light");
    gy_theme_mode(GY_THEME_DARK);
    gy_shutdown();
    printf("%s gyicons self test: %d passed, %d failed\n", nfail ? "FAIL" : "PASS", npass, nfail);
    return nfail ? 1 : 0;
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
    if (argc == 2 && !strcmp(argv[1], "--selftest")) return selftest();
    if (argc == 3 && !strcmp(argv[1], "--used")) {   /* which icons a source tree uses */
        int u;
        setup(1, argv);
        u = used_report(argv[2]);
        if (u < 0) { fprintf(stderr, "gyicons: %s is not a folder\n", argv[2]); return 1; }
        return 0;
    }
    if (argc >= 3 && argc <= 4 && !strcmp(argv[1], "--export-sizes")) {
        sbuf sb;
        int ok;
        setup(1, argv);
        if (argc == 4) { if (gy_icons_load(argv[2]) < 0) { fprintf(stderr, "gyicons: %s: %s\n", argv[2], gy_last_error()); return 1; } sizes_load(argv[2]); }
        sb = export_sizes_text();
        ok = !sb.bad && write_file(argv[argc - 1], sb.p, sb.at);
        free(sb.p);
        if (!ok) { fprintf(stderr, "gyicons: could not write %s\n", argv[argc - 1]); return 1; }
        return 0;
    }
    if (argc >= 3 && argc <= 4 && (!strcmp(argv[1], "--export") || !strcmp(argv[1], "--sheet"))) {   /* without a window, for builds */
        int ok;
        setup(1, argv);
        if (argc == 4 && gy_icons_load(argv[2]) < 0) { fprintf(stderr, "gyicons: %s: %s\n", argv[2], gy_last_error()); return 1; }
        if (argv[1][2] == 's') ok = write_sheet(argv[argc - 1]);
        else { sbuf sb = export_text(); ok = !sb.bad && write_file(argv[argc - 1], sb.p, sb.at); free(sb.p); }
        if (!ok) { fprintf(stderr, "gyicons: could not write %s\n", argv[argc - 1]); return 1; }
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--shot")) {   /* a page without a window */
        int w = argc >= 5 ? atoi(argv[3]) : 1000, h = argc >= 5 ? atoi(argv[4]) : 700, i, ok;
        if (w < 200 || h < 200 || w > 8000 || h > 8000) { fprintf(stderr, "gyicons: W and H must be 200..8000\n"); return 1; }
        if (!gy_offscreen(w, h)) { fprintf(stderr, "gyicons: %s\n", gy_last_error()); return 1; }
        gy_scale_set(1);
        setup(1, argv);
        cur = GY_PIX_FILE_OPEN;
        for (i = 5; i < argc; i++) {
            if (!strcmp(argv[i], "glyphs")) set_page(PG_GLYPHS);
            else if (!strcmp(argv[i], "compare")) set_page(PG_COMPARE);
            else if (!strcmp(argv[i], "light")) gy_theme_mode(GY_THEME_LIGHT);
        }
        gy_input_mouse(-100, -100);
        for (i = 0; i < 3; i++) { gy_begin(); ui(); gy_end(); }
        ok = write_png(argv[2], gy_pixels(), gy_width(), gy_height());
        gy_shutdown();
        if (!ok) { fprintf(stderr, "gyicons: could not write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (!gy_open(&(gy_desc){ .title = "gyicons - GUICy icons", .w = 1100, .h = 820, .min_w = 820, .min_h = 600 })) return 1;
    setup(argc, argv);
    while (gy_frame()) ui();
    import_close();
    gy_shutdown();
    return 0;
}
