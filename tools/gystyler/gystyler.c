/* gystyler.c - GUICy's style editor, made with GUICy: every control kind on one page, in every state, drawn
   live in the style being edited. Click a control (or pick it on the left) to show its props: each colour
   with a picker, the theme field it falls back to, and a set / unset toggle; then the edge width, radius,
   padding, alignment and the "on" colour. "Theme" edits the gy_theme fields, sizes and font. Start from any
   ready style, undo every step, load and save .gys files (always through gy_style_save: canonical text),
   and export a C header for gy_style_load_mem. A style may have a light variant (NAME.light.gys beside it):
   the tool bar shows and edits Dark, Light or what Windows uses (System). A contrast panel lists every pair the
   gate checks (tools/gystyler/gys_contrast.h); a miss is marked in gold with a "!" (never red text), and the
   pair above the table shows its colours now and fixed (the nearest lightness that passes, hue kept). Below
   the controls a gallery shows the other widget families (icon glyphs, an image, a table, ...) in the style.

   Build:   clang -O2 tools/gystyler/gystyler.c -lgdi32 -luser32 -lshell32   (build.cmd does it)
   Run:     gystyler.exe [file.gys]                 the editor (drop a .gys on it to open it)
            gystyler.exe --shot OUT.png W H [style [light]]  the editor's page off screen, as a PNG (no window);
                                                    with a second style, that one is the light variant, shown
            gystyler.exe --sheet OUT.png style      a picture sheet of every control in every state
            gystyler.exe --resave in.gys out.gys    load, then save (a canonical file gives the same bytes)
            gystyler.exe --header in.gys out.h      the C header (with gy_style_<id>_light for a pair)
            gystyler.exe --check style...           the contrast gate (a .gys with a light variant: both)
            gystyler.exe --selftest                 round trips, undo, variants, fixes, drops (build.cmd gystyler)
            gystyler.exe --cvd style...             colour-blind check: FLAG lines for pairs that merge (1.0)
            gystyler.exe --cvd-shot OUT.png W H style protan|deutan|tritan   the page as that viewer sees it (1.0)
            gystyler.exe --diff A.gys B.gys         the keys that differ, old -> new; exit 1 when any does (1.0)
   [style] / style: dark, light, contrast, amber, paper (or a ready style's name, 0..4, or a .gys file).

   Keys (outside text fields; every one is also a menu row or a button): F1, or README "gystyler". */
#define GUICY_IMPLEMENTATION
#include "../../guicy.h"
#include <shellapi.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../gylayout/gyl_shot.h"
#include "gys_contrast.h"
#include "gys_cvd.h"

/* --- names ----------------------------------------------------------------------------------------- */
#define THEME_SEL (-1)                         /* the "Theme" entry of the control list */
static const char *const ctl_label[GY_CTL_COUNT] = { "Default text", "Button", "Accent button", "Toggle", "Check / radio",
    "Slider", "Progress", "Combo", "Field", "List / table", "Tabs", "Scroll bar", "Menu", "Tip / popup", "Tile / window", "Status / dock" };
static const char *const ctl_key[GY_CTL_COUNT] = { "default", "button", "accent", "toggle", "check", "slider", "progress",
    "combo", "field", "list", "tabs", "scroll", "menu", "tip", "tile", "status" };
static const char *const ctl_calls[GY_CTL_COUNT] = {
    "gy_text, gy_text_col, gy_text_wrap, gy_section; the labels beside widgets",
    "gy_button, _key, _icon, _image, _repeat, _split, gy_link (on: the link's colour)",
    "gy_button_accent",
    "gy_button_toggle, gy_switch, gy_select, gy_chips (on: the chosen fill)",
    "gy_check, gy_check3, gy_radio, gy_radios (on: the ticked box, the dot)",
    "gy_slider, gy_range, gy_knob, gy_vslider: base the knob, border its edge, on the filled part",
    "gy_progress: base the track, on the filled part",
    "gy_combo, gy_combo_find, the colour picker's closed box",
    "gy_edit, gy_field*, gy_number*, gy_spin*, gy_textbox (focus: while it has the keys)",
    "gy_table_*, gy_list, gy_tree: base the frame and a hot row, on the selected row",
    "the tile tab strips (no call of their own): the shown tab is down, its fill on",
    "the scroll bars: base the thumb",
    "the menu bar, menus, right-click menus: base normal the ground, hot and down the rows",
    "gy_tip, gy_popup_*, a combo's open list",
    "tiles, inner windows, modal dialogs: base the title bar, border the edge",
    "docks (border: the edge and the handle) and gy_error's banner" };
static const char *const state_name[5] = { "normal", "hot", "down", "off", "focus" };
static const char *const kind_label[3] = { "Border", "Base (fill)", "Text" };
static const char *const col_name[GY_COL_COUNT] = { "bg", "panel", "card", "border", "text", "text_dim", "text_off",
    "heading", "button", "button_hot", "button_down", "accent", "accent_hot", "accent_text", "field", "field_hot", "select",
    "good", "warn", "bad", "divider", "divider_hot", "tip", "shadow" };
#define TSIZES 14                              /* gy_theme's em sizes, pad .. inset, in order */
static const char *const tsize_name[TSIZES] = { "pad", "gap", "row_h", "radius", "check", "scroll", "split", "title",
    "tile_w", "tile_h", "track", "knob", "button_w", "inset" };
static const float tsize_min[TSIZES] = { 0, 0, 0.5f, 0, 0.25f, 0.1f, 0.1f, 0.5f, 1, 1, 0.1f, 0.1f, 0.25f, 0 };
static const float tsize_max[TSIZES] = { 2, 2, 4, 1.5f, 3, 2, 2, 4, 60, 60, 2, 3, 20, 2 };   /* the sliders' ends */
static const char *const ready_key[GY_STYLE_COUNT] = { "dark", "light", "contrast", "amber", "paper" };

/* the theme field each colour prop falls back to (plans/s1-theme-map.md): border x5, base x5, text x5, on */
#define FB(x) GY_COL_##x
#define FB_NONE (-1)
static const signed char fallback[GY_CTL_COUNT][16] = {
    /* default  */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB_NONE, FB_NONE, FB_NONE, FB_NONE, FB_NONE,
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* button   */ { FB(BORDER), FB(ACCENT), FB(ACCENT), FB(BORDER), FB(ACCENT),  FB(BUTTON), FB(BUTTON_HOT), FB(BUTTON_DOWN), FB(BUTTON), FB(BUTTON),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* accent   */ { FB(BORDER), FB(ACCENT), FB(ACCENT), FB(BORDER), FB(ACCENT),  FB(ACCENT), FB(ACCENT_HOT), FB(ACCENT), FB(BUTTON), FB(ACCENT),
                     FB(ACCENT_TEXT), FB(ACCENT_TEXT), FB(ACCENT_TEXT), FB(TEXT_OFF), FB(ACCENT_TEXT), FB(ACCENT) },
    /* toggle   */ { FB(BORDER), FB(ACCENT), FB(TEXT), FB(BORDER), FB(ACCENT),  FB(BUTTON), FB(BUTTON_HOT), FB(BUTTON_DOWN), FB(BUTTON), FB(BUTTON),
                     FB(TEXT), FB(TEXT), FB(ACCENT_TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* check    */ { FB(BORDER), FB(ACCENT), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(FIELD), FB(FIELD_HOT), FB(FIELD), FB(FIELD), FB(FIELD),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* slider   */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(TEXT), FB(ACCENT_HOT), FB(ACCENT_HOT), FB(BUTTON), FB(TEXT),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* progress */ { FB_NONE, FB_NONE, FB_NONE, FB_NONE, FB(ACCENT),  FB(FIELD), FB(FIELD), FB(FIELD), FB(FIELD), FB(FIELD),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* combo    */ { FB(BORDER), FB(ACCENT), FB(ACCENT), FB(BORDER), FB(ACCENT),  FB(BUTTON), FB(BUTTON_HOT), FB(BUTTON_HOT), FB(BUTTON), FB(BUTTON),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* field    */ { FB(BORDER), FB(ACCENT), FB(ACCENT), FB(BORDER), FB(ACCENT),  FB(FIELD), FB(FIELD_HOT), FB(FIELD_HOT), FB(FIELD), FB(FIELD_HOT),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(SELECT) },
    /* list     */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(PANEL), FB(BUTTON_HOT), FB(SELECT), FB(PANEL), FB(PANEL),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(SELECT) },
    /* tabs     */ { FB_NONE, FB_NONE, FB_NONE, FB_NONE, FB(ACCENT),  FB_NONE, FB_NONE, FB(BUTTON), FB_NONE, FB_NONE,
                     FB(TEXT_OFF), FB(TEXT_OFF), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(BUTTON) },
    /* scroll   */ { FB_NONE, FB_NONE, FB_NONE, FB_NONE, FB(ACCENT),  FB(DIVIDER), FB(ACCENT), FB(ACCENT), FB(DIVIDER), FB(DIVIDER),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* menu     */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(CARD), FB(BUTTON_HOT), FB(BUTTON_DOWN), FB_NONE, FB(CARD),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(SELECT) },
    /* tip      */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(TIP), FB(TIP), FB(TIP), FB(TIP), FB(TIP),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) },
    /* tile     */ { FB(BORDER), FB(BORDER), FB(BORDER), FB(BORDER), FB(ACCENT),  FB(CARD), FB(CARD), FB(CARD), FB(CARD), FB(CARD),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(SELECT) },
    /* status   */ { FB(BORDER), FB(DIVIDER_HOT), FB(DIVIDER_HOT), FB(BORDER), FB(ACCENT),  FB(CARD), FB(CARD), FB(CARD), FB(CARD), FB(CARD),
                     FB(TEXT), FB(TEXT), FB(TEXT), FB(TEXT_OFF), FB(TEXT), FB(ACCENT) } };
#undef FB
#undef FB_NONE
static int fb_field(int c, int p) { return p < GY_PROP_BORDER_W ? fallback[c][p] : p == GY_PROP_ON ? fallback[c][15] : -1; }

static const char *const KEYS[] = {
    "Ctrl+N             a new style (Dark)",
    "Ctrl+O             open a .gys file",
    "Ctrl+S             save (Ctrl+Shift+S: save as)",
    "Ctrl+E             export a C header (gy_style_load_mem)",
    "Ctrl+1 .. Ctrl+5   start from Dark, Light, High contrast, Amber terminal, Paper",
    "Ctrl+Z             undo (Ctrl+Y or Ctrl+Shift+Z: redo)",
    "F8 / F7            the next / previous control in the list (Tab walks the widgets)",
    "Delete             unset the focused prop (back to its theme field)",
    "Ctrl+F             fix the contrast pair shown above the table (Ctrl+Shift+F: every miss)",
    "F1                 these keys",
    "F2                 rename the style",
    "F5                 show every state's colours on the live page (on / off)",
    "F6                 a 2x magnifier of the live page",
    "F9                 show and edit: the dark style, its light variant, or what Windows uses",
    "Drop a .gys        on the window to open it (NAME.light.gys opens with its style)",
};

/* --- the state ------------------------------------------------------------------------------------- */
static int sel = GY_CTL_BUTTON;                /* the control shown on the right; THEME_SEL the theme */
static int fprop = -1;                         /* the focused prop of sel (Delete unsets it) */
static int show_all = 1, mag_on, lim_mode, shot_mode, ask_close, quit_now;
static wchar_t path_w[MAX_PATH];               /* the file, "" when never saved */
static char path_u[MAX_PATH * 3];
static char msg_line[300];
static char rename_buf[48];
#define SAVED_MAX 32
static struct { wchar_t *path; char *text; } saved[SAVED_MAX];   /* each file's text as last saved or opened ("" the
                                                  start with no file): the "*" compares the step against its own file */
static int nsaved;
static int unsaved;
#define HIST_MAX 200
static char *hist[HIST_MAX];                   /* each step's document text (doc_text: both variants) */
static wchar_t *hist_path[HIST_MAX];           /* and its file ("" never saved): undo brings both back */
static unsigned char hist_act[HIST_MAX];       /* and the variant that was being edited */
static int hist_n, hist_at = -1, last_key;
/* the document: a style and, when it has one, its light variant (saved beside it as NAME.light.gys). The variant
   being edited is in the library; the other one is kept as text */
static int act;                                /* 0 the dark (main) style, 1 the light variant */
static int has_light;
static char *other;                            /* the variant not being edited (NULL: none) */
static int view_mode = GY_THEME_DARK;          /* what the page shows: GY_THEME_DARK, _LIGHT or _SYSTEM */
#define DOC_SEP '\x1e'                         /* between the two variants in a document text (never in a .gys) */
static gy_rect live_r;                         /* the live page's area this frame (DIPs) */

static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); vsnprintf(msg_line, sizeof msg_line, fmt, ap); va_end(ap);
}
static int ci_has(const char *a, const char *b) {   /* b occurs in a, ignoring ASCII case */
    size_t i, j;
    for (i = 0; a[i]; i++) {
        for (j = 0; b[j] && a[i + j]; j++) {
            char x = a[i + j], y = b[j];
            if (x >= 'A' && x <= 'Z') x = (char)(x + 32);
            if (y >= 'A' && y <= 'Z') y = (char)(y + 32);
            if (x != y) break;
        }
        if (!b[j]) return 1;
    }
    return !b[0];
}
/* the style as text (malloc'ed), or NULL */
static char *style_text(void) {
    char *b = (char *)malloc(65536);
    if (b && gy_style_save_mem(b, 65536) < 0) { free(b); b = NULL; }
    return b;
}
/* a "key = value" line's value from style text into out ("" when there is none) */
static void text_value(const char *t, const char *key, char *out, int cap) {
    size_t kl = strlen(key);
    const char *s = t;
    out[0] = 0;
    while (s && *s) {
        if (!strncmp(s, key, kl) && !strncmp(s + kl, " = ", 3)) {
            const char *v = s + kl + 3, *e = strchr(v, '\n');
            int n = e ? (int)(e - v) : (int)strlen(v);
            if (n > cap - 1) n = cap - 1;
            memcpy(out, v, (size_t)n); out[n] = 0;
            return;
        }
        s = strchr(s, '\n');
        if (s) s++;
    }
}
static void cur_name(char *out, int cap) { char *t = style_text(); if (t) text_value(t, "name", out, cap); else out[0] = 0; free(t); }
static char *dup_n(const char *s, size_t n) { char *d = (char *)malloc(n + 1); if (d) { memcpy(d, s, n); d[n] = 0; } return d; }
/* the document as text (malloc'ed): the dark style, DOC_SEP, the light variant ("" when there is none) */
static char *doc_text(void) {
    char *cur = style_text(), *o;
    const char *d, *l;
    size_t nd, nl;
    if (!cur) return NULL;
    d = act && other ? other : cur;
    l = act ? cur : has_light && other ? other : "";
    nd = strlen(d); nl = strlen(l);
    if ((o = (char *)malloc(nd + nl + 2)) != NULL) { memcpy(o, d, nd); o[nd] = DOC_SEP; memcpy(o + nd + 1, l, nl + 1); }
    free(cur);
    return o;
}
/* one variant's text out of a document text (malloc'ed; "" for a light variant that is not there) */
static char *doc_part(const char *t, int light) {
    const char *s = strchr(t, DOC_SEP);
    if (!s) return light ? dup_n("", 0) : dup_n(t, strlen(t));
    return light ? dup_n(s + 1, strlen(s + 1)) : dup_n(t, (size_t)(s - t));
}
/* a document text into the editor, editing variant a (the dark one when there is no light variant) */
static int doc_load(const char *t, int a) {
    char *d = doc_part(t, 0), *l = doc_part(t, 1);
    int ok;
    if (!d || !l) { free(d); free(l); return 0; }
    has_light = l[0] != 0;
    a = a && has_light;
    ok = gy_style_load_mem(a ? l : d, -1);
    if (!ok) { free(d); free(l); return 0; }
    free(other);
    if (a) { other = d; free(l); }             /* the library holds the light one: keep the dark */
    else if (has_light) { other = l; free(d); }
    else { other = NULL; free(d); free(l); }
    act = a;
    return 1;
}
static void name_of(const char *t, char *out, int cap) { text_value(t, "name", out, cap); }
static void cur_face(char *out, int cap) {     /* the face of font 0 ("Segoe UI" when the style names none) */
    char *t = style_text(), v[96];
    char *comma;
    v[0] = 0;
    if (t) text_value(t, "font", v, (int)sizeof v);
    free(t);
    if ((comma = strchr(v, ',')) != NULL) *comma = 0;
    snprintf(out, (size_t)cap, "%s", v[0] ? v : "Segoe UI");
}
static double text_limit(void) {               /* 4.5, or 7 for a high contrast style (or as the user chose) */
    char n[64];
    if (lim_mode == 1) return 4.5;
    if (lim_mode == 2) return 7.0;
    cur_name(n, (int)sizeof n);
    return ci_has(n, "high contrast") ? 7.0 : 4.5;
}
static uint32_t straight(gy_color c) {         /* premultiplied to straight ARGB (for the pickers) */
    uint32_t a = c >> 24, out;
    int sh;
    if (a == 255) return c;
    if (a == 0) return 0;
    out = a << 24;
    for (sh = 0; sh < 24; sh += 8) {
        uint32_t v = (c >> sh) & 255, s = (v * 255 + a / 2) / a;
        out |= (s > 255 ? 255 : s) << sh;
    }
    return out;
}
static gy_color theme_col(int f) { return f < 0 ? 0 : (&gy_theme_get()->bg)[f]; }
static gy_color prop_col(int c, int p) {       /* a colour prop as drawn now: the override, else its theme field */
    uint32_t v;
    if (gy_style_get(c, p, &v)) return gy_premul(v);
    return theme_col(fb_field(c, p));
}
static int set_count(int c) { int p, n = 0; for (p = 0; p < GY_PROP_COUNT; p++) n += gy_style_get(c, p, NULL); return n; }

/* --- undo: every step is the document's text (both variants) ----------------------------------------------------------- */
static int saved_of(const wchar_t *p) { int i; for (i = 0; i < nsaved; i++) if (!wcscmp(saved[i].path, p)) return i; return -1; }
static void update_unsaved(void) {
    int i = saved_of(path_w);
    unsaved = !(i >= 0 && hist_at >= 0 && hist[hist_at] && !strcmp(hist[hist_at], saved[i].text));
}
static void saved_clear(void) {
    while (nsaved) { nsaved--; free(saved[nsaved].path); free(saved[nsaved].text); }
}
static void mark_saved(void) {                 /* the style now is what path_w holds on disk */
    int i = saved_of(path_w);
    char *t = doc_text();
    if (t && i < 0) {
        if (nsaved == SAVED_MAX) {             /* the oldest file is forgotten: it shows "*" (never a wrong "saved") */
            free(saved[0].path); free(saved[0].text);
            memmove(saved, saved + 1, sizeof saved[0] * (SAVED_MAX - 1));
            nsaved--;
        }
        if ((saved[nsaved].path = _wcsdup(path_w)) != NULL) { saved[nsaved].text = NULL; i = nsaved++; }
    }
    if (i >= 0) { free(saved[i].text); saved[i].text = t; } else free(t);
    update_unsaved();
}
static void set_path(const wchar_t *p);
static void hist_set_path(int at) { free(hist_path[at]); hist_path[at] = _wcsdup(path_w); }
static void hist_set(int at) {
    char *t = doc_text();
    if (!t) return;
    free(hist[at]);
    hist[at] = t;
    hist_act[at] = (unsigned char)act;
    hist_set_path(at);
}
static void hist_push(void) {
    int i;
    for (i = hist_at + 1; i < hist_n; i++) { free(hist[i]); hist[i] = NULL; free(hist_path[i]); hist_path[i] = NULL; }
    hist_n = hist_at + 1;
    if (hist_n == HIST_MAX) {
        free(hist[0]); memmove(hist, hist + 1, sizeof(char *) * (HIST_MAX - 1)); hist[HIST_MAX - 1] = NULL;
        free(hist_path[0]); memmove(hist_path, hist_path + 1, sizeof(wchar_t *) * (HIST_MAX - 1)); hist_path[HIST_MAX - 1] = NULL;
        memmove(hist_act, hist_act + 1, HIST_MAX - 1);
        hist_n--;
    }
    hist_at = hist_n++;
    hist_set(hist_at);
}
/* the style changed: one undo step, or the same step again for the same key != 0 (a drag, typing) */
static void commit(int key) {
    if (key && key == last_key && hist_at >= 0) hist_set(hist_at);
    else {
        char *t = doc_text();
        int same = t && hist_at >= 0 && hist[hist_at] && !strcmp(t, hist[hist_at]);
        free(t);
        if (same) { hist_set_path(hist_at); hist_act[hist_at] = (unsigned char)act; last_key = key; return; }   /* the same style: no step (the file may be new) */
        hist_push();
    }
    last_key = key;
    update_unsaved();
}
static void hist_load(int at) {
    if (!hist[at] || !doc_load(hist[at], hist_act[at])) { say("Undo: %s", gy_last_error()); return; }
    hist_at = at;
    if (hist_path[at]) set_path(hist_path[at]);
    last_key = 0;
    update_unsaved();
}
static void act_undo(int redo) {
    if (redo ? hist_at + 1 >= hist_n : hist_at <= 0) { say(redo ? "Nothing to redo" : "Nothing to undo"); return; }
    hist_load(hist_at + (redo ? 1 : -1));
    if (view_mode != GY_THEME_SYSTEM) view_mode = act ? GY_THEME_LIGHT : GY_THEME_DARK;   /* the page shows the step's variant */
    say(redo ? "Redone (%d of %d)" : "Undone (%d of %d)", hist_at + 1, hist_n);
}

/* --- the light variant and the preview mode ---------------------------------------------------------- */
static int st_sys = -1;                        /* the self test's stand-in for Windows' app mode (-1: ask Windows) */
static int sys_light(void) {                   /* Windows' "app mode" is light (Settings > Personalisation > Colours) */
    DWORD v = 0, n = sizeof v;
    if (st_sys >= 0) return st_sys;
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &v, &n) == ERROR_SUCCESS && v;
}
static void act_rename(const char *name);
/* edit (and show) variant v. A light variant that is not there yet starts from the Light ready style, named after
   the dark one: one undo step. Moving between the two is no step (the document is the same) */
static void variant_edit(int v) {
    char *cur;
    if (v == act) return;
    if (!(cur = style_text())) { say("Out of memory"); return; }
    if (v && !has_light) {
        char n[48], ln[64];
        cur_name(n, (int)sizeof n);
        if (!gy_style_ready(GY_STYLE_LIGHT)) { free(cur); say("No light variant: %s", gy_last_error()); return; }
        free(other); other = cur; has_light = 1; act = 1;
        snprintf(ln, sizeof ln, "%s light", n[0] ? n : "Style");
        act_rename(ln);                        /* the step */
        say("A light variant, from Light: it is saved beside the style as NAME.light.gys (Ctrl+Z takes it away)");
        return;
    }
    if (!gy_style_load_mem(other, -1)) { gy_style_load_mem(cur, -1); free(cur); say("Not switched: %s", gy_last_error()); return; }
    free(other); other = cur; act = v;
    commit(0);
    say(v ? "Editing the light variant" : "Editing the dark style");
}
static const char *const view_name[3] = { "Dark", "Light", "System" };
/* what the page shows: Dark, Light (made when missing) or System (Windows' app mode; without a light variant the
   dark style stands for both) */
static void act_view(int mode) {
    view_mode = mode;
    if (mode == GY_THEME_SYSTEM) {
        int l = sys_light();
        variant_edit(l && has_light);
        say("System: Windows is %s now, so the page shows the %s%s", l ? "light" : "dark", act ? "light variant" : "dark style",
            l && !has_light ? " (there is no light variant: Light makes one)" : "");
    } else variant_edit(mode == GY_THEME_LIGHT);
}
static void follow_system(void) {              /* each frame in System: Windows' mode flipped, the page follows */
    if (view_mode == GY_THEME_SYSTEM && (sys_light() && has_light) != act) variant_edit(!act);
}
static void act_drop_light(void) {
    if (!has_light) { say("There is no light variant"); return; }
    if (act) { variant_edit(0); }
    if (act) return;                           /* not switched (the message says why) */
    has_light = 0; free(other); other = NULL;
    if (view_mode == GY_THEME_LIGHT) view_mode = GY_THEME_DARK;
    commit(0);
    say("The light variant is gone (Ctrl+Z brings it back); a NAME.light.gys on disk stays until you delete it");
}
static void doc_single(void) {                 /* a document of one style: the one in the library */
    has_light = 0; act = 0; free(other); other = NULL;
    if (view_mode == GY_THEME_LIGHT) view_mode = GY_THEME_DARK;
}

/* --- the edits (the page, the keys and the self test all go through these) ------------------------- */
static void prop_set(int c, int p, uint32_t v, int key) { gy_style_set(c, p, v); fprop = p; commit(key); }
static void prop_unset(int c, int p) { gy_style_unset(c, p); fprop = p; commit(0); }
static void theme_put(const gy_theme *t, int key) { gy_theme_set(t); commit(key); }
static void act_unset(void) {
    if (sel == THEME_SEL || fprop < 0) { say("Pick a prop first (click its name on the right)"); return; }
    if (!gy_style_get(sel, fprop, NULL)) { say("%s.%s is not set", ctl_key[sel], fprop < GY_PROP_BORDER_W ? state_name[fprop % 5] : "prop"); return; }
    prop_unset(sel, fprop);
    say("Unset: %s now uses its theme field", ctl_label[sel]);
}
static void act_unset_all(int c) {
    int p, n = 0;
    for (p = 0; p < GY_PROP_COUNT; p++) if (gy_style_get(c, p, NULL)) { gy_style_unset(c, p); n++; }
    commit(0);
    say("%s: %d prop(s) unset", ctl_label[c], n);
}
static void act_ready(int s) {
    if (!gy_style_ready(s)) { say("Not loaded: %s", gy_last_error()); return; }
    path_w[0] = 0; path_u[0] = 0;              /* a new style: Ctrl+S asks for a file */
    commit(0);
    say("Started from %s, not saved yet (Ctrl+Z brings the last style and its file back)", gy_style_ready_name(s));
}
static void act_new(void) {
    gy_style_ready(GY_STYLE_DARK);
    doc_single();
    path_w[0] = 0; path_u[0] = 0;
    commit(0);
    say("A new style from Dark (Ctrl+Z brings the last one back)");
}
/* the style's name: a "name = " line right after "gys 1" ("" drops it) */
static void act_rename(const char *name) {
    char clean[48], *t = style_text(), *out, *s;
    int n = 0, i;
    size_t at = 0;
    for (i = 0; name[i] && n < (int)sizeof clean - 1; i++) {
        unsigned char ch = (unsigned char)name[i];
        if (ch < 32 || ch == '#') continue;   /* one line; a " #" would start a comment */
        clean[n++] = (char)ch;
    }
    clean[n] = 0;
    while (n > 0 && clean[n - 1] == ' ') clean[--n] = 0;
    for (i = 0; clean[i] == ' '; i++) {}
    if (!t) { say("Out of memory"); return; }
    if (!(out = (char *)malloc(strlen(t) + 80))) { free(t); say("Out of memory"); return; }
    at += (size_t)sprintf(out, "gys 1\n");
    if (clean[i]) at += (size_t)sprintf(out + at, "name = %s\n", clean + i);
    s = strchr(t, '\n');                       /* past the "gys 1" line */
    while (s && *++s) {
        char *e = strchr(s, '\n');
        size_t l = e ? (size_t)(e - s) + 1 : strlen(s);
        if (strncmp(s, "name = ", 7)) { memcpy(out + at, s, l); at += l; }
        s = e;
        if (!s) break;
    }
    out[at] = 0;
    if (gy_style_load_mem(out, -1)) { commit(0); say("Renamed \"%s\"", clean + i); }
    else say("Not renamed: %s", gy_last_error());
    free(out); free(t);
}
static void step_ctl(int d) {                  /* Theme, then each control, wrapping */
    int k = sel + 1;                           /* THEME_SEL is -1 */
    k = (k + d + GY_CTL_COUNT + 1) % (GY_CTL_COUNT + 1);
    sel = k - 1; fprop = -1;
}
static void select_ctl(int c) { if (c != sel) fprop = -1; sel = c; }

/* --- files ----------------------------------------------------------------------------------------- */
static void set_path(const wchar_t *p) {
    wcsncpy(path_w, p, MAX_PATH - 1); path_w[MAX_PATH - 1] = 0;
    WideCharToMultiByte(CP_UTF8, 0, path_w, -1, path_u, (int)sizeof path_u, NULL, NULL);
}
static void opened(const wchar_t *p) {         /* a file was loaded: its step, and what is on disk */
    set_path(p);
    commit(0);
    mark_saved();
}
static int ends_with_i(const wchar_t *s, const wchar_t *tail) {
    size_t a = wcslen(s), b = wcslen(tail);
    return a >= b && !_wcsicmp(s + a - b, tail);
}
static int file_there(const wchar_t *p) { DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
/* the light variant's file beside a style: NAME.gys -> NAME.light.gys (0: the name would not fit) */
static int light_path(const wchar_t *p, wchar_t *out) {
    size_t n = wcslen(p);
    if (ends_with_i(p, L".gys")) n -= 4;
    if (n + 11 >= MAX_PATH) return 0;
    memcpy(out, p, n * sizeof(wchar_t)); wcscpy(out + n, L".light.gys");
    return 1;
}
/* the style a light variant belongs to: NAME.light.gys -> NAME.gys (0: p is not a light variant's name) */
static int dark_path(const wchar_t *p, wchar_t *out) {
    size_t n = wcslen(p);
    if (!ends_with_i(p, L".light.gys") || n - 10 + 5 >= MAX_PATH) return 0;
    memcpy(out, p, (n - 10) * sizeof(wchar_t)); wcscpy(out + n - 10, L".gys");
    return 1;
}
static char *file_style(const wchar_t *p) {    /* a .gys read through the library, as canonical text (NULL: not read) */
    char u[MAX_PATH * 3];
    WideCharToMultiByte(CP_UTF8, 0, p, -1, u, (int)sizeof u, NULL, NULL);
    return gy_style_load(u) ? style_text() : NULL;
}
/* open a style and its light variant when there is one beside it (opening NAME.light.gys opens the pair, showing
   the light one). A file that does not load changes nothing */
static int load_path(const wchar_t *p) {
    wchar_t dk[MAX_PATH], lt[MAX_PATH];
    char *was = doc_text(), *d = NULL, *l = NULL, *doc = NULL, err[200];
    int show_light = dark_path(p, dk) && file_there(dk), was_act = act, ok = 0;
    if (!show_light) wcscpy(dk, p);
    gy__c.error[0] = 0;                        /* a load that works leaves the last error as it was: start clean */
    err[0] = 0; lt[0] = 0;
    if ((d = file_style(dk)) != NULL) {
        snprintf(err, sizeof err, "%s", gy_last_error());
        if (light_path(dk, lt) && wcscmp(lt, dk) && file_there(lt)) ok = (l = file_style(lt)) != NULL;
        else ok = 1;
    }
    if (ok) {
        size_t nd = strlen(d), nl = l ? strlen(l) : 0;
        if ((doc = (char *)malloc(nd + nl + 2)) != NULL) { memcpy(doc, d, nd); doc[nd] = DOC_SEP; memcpy(doc + nd + 1, l ? l : "", nl + 1); }
        ok = doc && doc_load(doc, show_light);
    }
    if (!ok) {
        char u[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, d ? lt : dk, -1, u, (int)sizeof u, NULL, NULL);
        say("Not opened: %s: %s", u, gy_last_error());
        if (was) doc_load(was, was_act);      /* the style as it was */
    } else {
        if (view_mode != GY_THEME_SYSTEM) view_mode = act ? GY_THEME_LIGHT : GY_THEME_DARK;
        opened(dk);
        if (err[0]) say("Opened %s%s (%s)", path_u, has_light ? " and its light variant" : "", err);
        else say("Opened %s%s", path_u, has_light ? " and its light variant" : "");
    }
    free(was); free(d); free(l); free(doc);
    return ok;
}
/* mode 0 open a .gys, 1 save a .gys, 2 save a .h into out */
static const wchar_t *st_dialog;               /* the self test's answer to a dialog (never a window off screen) */
/* GUICy's own dialogs (gy_file_open / gy_file_save: Windows' common item dialogs, UTF-8): out comes back as the
   picked path. Off screen (--selftest, --shot) no dialog ever opens: the self test's answer stands in */
static int file_dialog(int mode, wchar_t *out) {
    char u[MAX_PATH * 3];
    int r;
    if (shot_mode) { if (!st_dialog) return 0; wcscpy(out, st_dialog); return 1; }
    r = mode ? gy_file_save(mode == 2 ? "C headers|*.h|All files|*.*" : "GUICy styles|*.gys|All files|*.*", u, (int)sizeof u)
             : gy_file_open("GUICy styles|*.gys|All files|*.*", u, (int)sizeof u);
    if (r < 0) say("No file dialog: %s", gy_last_error());
    if (r != 1 || !MultiByteToWideChar(CP_UTF8, 0, u, -1, out, MAX_PATH)) return 0;
    return 1;
}
static void act_open(void) { wchar_t p[MAX_PATH]; wcscpy(p, path_w); if (file_dialog(0, p)) load_path(p); }
/* a file dropped on the window: a .gys opens (the first one of a drop; the rest are named in the status line) */
static int on_drop(const char *u) {
    wchar_t w[MAX_PATH];
    if (!u || !u[0] || !MultiByteToWideChar(CP_UTF8, 0, u, -1, w, MAX_PATH)) return 0;
    if (!ends_with_i(w, L".gys")) { say("Not a style: %s (drop a .gys file)", u); return 0; }
    return load_path(w);
}
static void take_drops(void) {
    int i, n = gy_dropped_files(), done = 0;
    for (i = 0; i < n && !done; i++) done = on_drop(gy_dropped_file(i));
}
static int write_text_w(const wchar_t *p, const char *t);
/* Save As: the steps of the old file are this file's now (else an undo took the old file back, and Ctrl+S wrote
   over it) */
static void hist_retarget(const wchar_t *was) {
    int i;
    for (i = 0; i < hist_n; i++) if (hist_path[i] && !wcscmp(hist_path[i], was)) { free(hist_path[i]); hist_path[i] = _wcsdup(path_w); }
}
static int act_save(int as) {
    wchar_t was[MAX_PATH], p[MAX_PATH];
    char u[MAX_PATH * 3];
    wcscpy(was, path_w);
    wcscpy(p, path_w);
    if (as || !path_w[0]) {
        if (!p[0]) { char n[48]; int i; cur_name(n, (int)sizeof n); for (i = 0; n[i]; i++) if (strchr("\\/:*?\"<>|", n[i])) n[i] = '_'; MultiByteToWideChar(CP_UTF8, 0, n[0] ? n : "style", -1, p, MAX_PATH - 8); wcscat(p, L".gys"); }
        if (!file_dialog(1, p)) return 0;
    }
    /* the file changes only once the save worked: a failed Save As keeps the old one (else the steps still named
       the old file, a Ctrl+S to the new one retargeted nothing, and an undo then Ctrl+S wrote over the old one) */
    /* a pair: the light variant first (into NAME.light.gys), then the style; a failed write leaves the style's file
       as it was. Every write is all or nothing (write_text_w), and each text is gy_style_save_mem's own */
    {   char *doc = doc_text(), *d = doc ? doc_part(doc, 0) : NULL, *l = doc ? doc_part(doc, 1) : NULL;
        wchar_t lt[MAX_PATH];
        int ok = d && l, lt_ok = light_path(p, lt);
        if (ok && has_light) ok = lt_ok && write_text_w(lt, l);
        if (ok) ok = write_text_w(p, d);
        if (!ok) WideCharToMultiByte(CP_UTF8, 0, p, -1, u, (int)sizeof u, NULL, NULL);
        free(doc); free(d); free(l);
        if (!ok) { say("Not saved: could not write %s", u); return 0; }
        set_path(p);
        hist_retarget(was);
        mark_saved();
        if (has_light) say("Saved %s and its light variant beside it", path_u);
        else if (lt_ok && file_there(lt)) say("Saved %s (the NAME.light.gys beside it is an older light variant: it opens with this style)", path_u);
        else say("Saved %s", path_u);
    }
    return 1;
}
/* the name as a C identifier: lower case letters, digits and single underscores ("style" when empty) */
static void c_ident(const char *name, char *out, int cap) {
    int n = 0, i;
    for (i = 0; name[i] && n < cap - 3; i++) {
        char ch = name[i];
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
        if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) out[n++] = ch;
        else if (n && out[n - 1] != '_') out[n++] = '_';
    }
    while (n && out[n - 1] == '_') n--;
    out[n] = 0;
    if (!n) snprintf(out, (size_t)cap, "style");
    else if (out[0] >= '0' && out[0] <= '9') { memmove(out + 2, out, (size_t)n + 1); out[0] = 's'; out[1] = '_'; }
}
/* one style as C (malloc'ed): static const char gy_style_<id>[] = "..."; with a comment on how to load it (of: the
   id of the style a light variant belongs to, NULL for a style of its own) */
static char *export_one(const char *t, const char *id, const char *of) {
    char *o, name[48];
    size_t at = 0, cap = strlen(t) * 4 + 1024;
    const char *s;
    name_of(t, name, (int)sizeof name);
    if (!(o = (char *)malloc(cap))) return NULL;
    {   char *q;                               /* a star then a slash in the name would end the comment, and two ?s in a row
                                                  start a trigraph (one that ends in / then a line end joins two lines): a space goes between them */
        for (q = name; *q && q[1]; q++) if ((q[0] == '*' && q[1] == '/') || (q[0] == '/' && q[1] == '*') || (q[0] == '?' && q[1] == '?')) {
            if (strlen(name) + 2 > sizeof name) { q[1] = ' '; continue; }
            memmove(q + 2, q + 1, strlen(q + 1) + 1); q[1] = ' '; q++;
        }
    }
    if (of) at += (size_t)snprintf(o + at, cap - at, "/* its light variant \"%s\": load the one Windows asks for, as in\n"
                                   "   gy_style_load_mem(gy_theme_mode(GY_THEME_SYSTEM) ? gy_style_%s : gy_style_%s, -1); */\n"
                                   "static const char gy_style_%s[] =\n", name[0] ? name : id, id, of, id);
    else at += (size_t)snprintf(o + at, cap - at, "/* GUICy style \"%s\", exported by gystyler. Load it with\n"
                                "   gy_style_load_mem(gy_style_%s, -1) after the window is open. */\n"
                                "static const char gy_style_%s[] =\n", name[0] ? name : id, id, id);
    for (s = t; *s; ) {
        at += (size_t)snprintf(o + at, cap - at, "    \"");
        for (; *s && *s != '\n'; s++) {
            unsigned char ch = (unsigned char)*s;
            if (ch == '"' || ch == '\\' || ch == '?') { o[at++] = '\\'; o[at++] = (char)ch; }   /* \? : two ? in a row would make a trigraph */
            else if (ch < 32 || ch >= 127) at += (size_t)snprintf(o + at, cap - at, "\\%03o", ch);
            else o[at++] = (char)ch;
        }
        if (*s == '\n') { o[at++] = '\\'; o[at++] = 'n'; s++; }
        at += (size_t)snprintf(o + at, cap - at, "\"%s\n", *s ? "" : ";");
    }
    o[at] = 0;
    return o;
}
static void doc_id(char *id, int cap) {        /* the export's name: the (dark) style's name as a C identifier */
    char *doc = doc_text(), *d = doc ? doc_part(doc, 0) : NULL, name[48];
    name[0] = 0;
    if (d) name_of(d, name, (int)sizeof name);
    c_ident(name, id, cap);
    free(doc); free(d);
}
/* the C header text (malloc'ed): the style, then its light variant (gy_style_<id>_light) when it has one */
static char *export_text(void) {
    char *doc = doc_text(), *d = doc ? doc_part(doc, 0) : NULL, *l = doc ? doc_part(doc, 1) : NULL, *a = NULL, *b = NULL, *o = NULL;
    char id[48], lid[56];
    doc_id(id, (int)sizeof id);
    snprintf(lid, sizeof lid, "%s_light", id);
    if (d && l && (a = export_one(d, id, NULL)) != NULL && (!l[0] || (b = export_one(l, lid, id)) != NULL)) {
        size_t na = strlen(a), nb = b ? strlen(b) : 0;
        if ((o = (char *)malloc(na + nb + 2)) != NULL) { memcpy(o, a, na); if (b) { o[na] = '\n'; memcpy(o + na + 1, b, nb + 1); } else o[na] = 0; }
    }
    free(doc); free(d); free(l); free(a); free(b);
    return o;
}
/* all or nothing: P.tmp, then it replaces P (a failed write never leaves half a file) */
static int write_text_w(const wchar_t *p, const char *t) {
    wchar_t tmp[MAX_PATH + 8];
    FILE *f;
    size_t n = strlen(t);
    int ok;
    if (wcslen(p) + 5 > MAX_PATH + 7) return 0;
    wcscpy(tmp, p); wcscat(tmp, L".tmp");
    if (!(f = _wfopen(tmp, L"wb"))) return 0;
    ok = fwrite(t, 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (ok) ok = MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileW(tmp);
    return ok;
}
static void act_export(void) {
    wchar_t p[MAX_PATH], *slash;
    char id[48], *t;
    int ok;
    doc_id(id, (int)sizeof id);
    wcscpy(p, path_w);                         /* beside the .gys, named after the style */
    slash = wcsrchr(p, L'\\'); if (!slash) slash = wcsrchr(p, L'/');
    if (slash) slash[1] = 0; else p[0] = 0;
    {   wchar_t w[64];
        MultiByteToWideChar(CP_UTF8, 0, id, -1, w, 64);
        if (wcslen(p) + wcslen(w) + 12 < MAX_PATH) { wcscat(p, L"gy_style_"); wcscat(p, w); wcscat(p, L".h"); }
    }
    if (!file_dialog(2, p)) return;
    if (!(t = export_text())) { say("Out of memory"); return; }
    ok = write_text_w(p, t);
    free(t);
    {   char u[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, p, -1, u, (int)sizeof u, NULL, NULL);
        say(ok ? "Exported %s (gy_style_%s)" : "Could not write %s%s", u, ok ? id : "");
    }
}

/* --- the live page: every control at rest and disabled, and each state's colours --------------------- */
static int demo_on = 1, demo_ch = 1, demo_sel = 1;
static float demo_fv = 0.4f;
static char demo_ed[32] = "Edit me";
static gy_table demo_tb;
static int demo_tb_made;
static const char *demo_row(void *u, int row) {
    static const char *const r[4] = { "A row", "A hot row (hover it)", "The selected row", "One more row" };
    (void)u;
    return r[row & 3];
}
/* one real widget of control c (off: inside gy_disable_begin); 1 when the user used it */
static int demo_widget(int c, int off) {
    static const char *const where[GY_CTL_COUNT] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, "the list below", "tab strips: the colours below",
        "the region below", "the menu bar above", 0, "the dialogs (F1, F2)", "the docks around this page" };
    int r = 0;
    if (off) gy_disable_begin();
    switch (c) {
    case GY_CTL_DEFAULT: gy_text("Plain text"); break;
    case GY_CTL_BUTTON: r = gy_button(off ? "Button##off" : "Button"); break;
    case GY_CTL_ACCENT: r = gy_button_accent(off ? "Accent##off" : "Accent"); break;
    case GY_CTL_TOGGLE: r = gy_button_toggle(off ? "Toggle##off" : "Toggle", &demo_on); break;
    case GY_CTL_CHECK: r = gy_check(off ? "Check##off" : "Check", &demo_ch); break;
    case GY_CTL_SLIDER: r = gy_slider(off ? "##slider_off" : "##slider", &demo_fv, 0, 1); break;
    case GY_CTL_PROGRESS: gy_progress(demo_fv); break;
    case GY_CTL_COMBO: r = gy_combo(off ? "##combo_off" : "##combo", &demo_sel, "One\0Two\0Three\0"); break;
    case GY_CTL_FIELD: r = gy_field(off ? "##field_off" : "##field", demo_ed, (int)sizeof demo_ed, 0, "A hint") & GY_EDIT_CHANGED; break;
    case GY_CTL_TIP:
        if (off) gy_spacer();
        else { r = gy_button("Hover for a tip"); gy_tip("A tip, drawn in this style"); }
        break;
    default:
        if (off) gy_spacer();
        else gy_text_col(gy_theme_get()->text_dim, "%s", where[c]);
        break;
    }
    if (off) gy_disable_end();
    return r;
}
/* the text GUICy draws on the "on" colour (a chosen toggle, check or row): the down text when the style sets it;
   else on an accent "on" (toggles, checks) the theme's accent_text (as GY__STX(c, GY_STATE_DOWN, accent_text) in
   guicy.h), and on a selection or tab "on" (field, list, tabs, menu, tile) the down text's own theme field, as
   gys_contrast.h pairs them ("list text, selected row": text on select) */
static gy_color on_ink(int c) {
    uint32_t v;
    if (gy_style_get(c, GY_PROP_TEXT(GY_STATE_DOWN), &v)) return gy_premul(v);
    return fallback[c][15] == GY_COL_ACCENT ? gy_theme_get()->accent_text : prop_col(c, GY_PROP_TEXT(GY_STATE_DOWN));
}
/* the text a control draws in a state, as guicy.h draws it: the style's text prop, else its theme field; a held
   toggle that is not on draws the plain text (its down text's accent_text is the text of a chosen toggle, on_ink) */
static gy_color chip_ink(int c, int st) {
    uint32_t v;
    if (st == GY_STATE_DOWN && c == GY_CTL_TOGGLE && !gy_style_get(c, GY_PROP_TEXT(st), &v)) return gy_theme_get()->text;
    return prop_col(c, GY_PROP_TEXT(st));
}
/* the colours of each state, painted (normal, hot, down, off, focus, on): a click selects the control. A slider's
   base is its knob and a scroll bar's its thumb, with no text on them (a slider's text is on the panel): their chip
   is the mark beside its text on the panel, so every "Aa" stands on the ground the control draws it on */
static void state_chips(int c, int header) {
    static const char *const nm[6] = { "normal", "hot", "down", "off", "focus", "on" };
    const gy_theme *t = gy_theme_get();
    float fpx = (float)t->font_px, bw, rad, cw;
    uint32_t v;
    gy_drag d;
    gy_rect r;
    int st;
    gy_id_push(c + 100 * header);
    gy_drag_area("chips", 0, header ? fpx * 1.4f : fpx * 2.0f, &d);
    gy_id_pop();
    r = gy_last_rect();
    cw = (r.w - 5 * 6) / 6;
    if (cw > 96) cw = 96;
    if (header) {
        for (st = 0; st < 6; st++) gy_canvas_text((int)(r.x + st * (cw + 6) + 4), (int)r.y, nm[st], t->text_dim);
        return;
    }
    bw = gy_style_get(c, GY_PROP_BORDER_W, &v) ? (float)v : 1.0f;
    rad = gy_style_get(c, GY_PROP_RADIUS, &v) ? (float)v / 1000.0f * fpx : t->radius * fpx;
    for (st = 0; st < 6; st++) {
        gy_rect b = { r.x + st * (cw + 6), r.y + 2, cw, r.h - 4 };
        gy_color fill = st < 5 ? prop_col(c, GY_PROP_BASE(st)) : prop_col(c, GY_PROP_ON);
        gy_color edge = st < 5 ? prop_col(c, GY_PROP_BORDER(st)) : 0;
        gy_color ink = st < 5 ? chip_ink(c, st) : on_ink(c);   /* "on": the text a chosen control draws on it */
        if (c == GY_CTL_SLIDER || c == GY_CTL_SCROLL) {   /* a mark with no text on it: the mark, then the text on the panel */
            gy_rect m = { b.x, b.y, b.h, b.h };
            if (st == GY_STATE_FOCUS && edge) gy_canvas_box((gy_rect){ m.x - 2, m.y - 2, m.w + 4, m.h + 4 }, 0, edge, rad + 2, 2);
            gy_canvas_box(m, fill, st == GY_STATE_FOCUS ? prop_col(c, GY_PROP_BORDER(GY_STATE_NORMAL)) : edge, rad, edge ? bw : 0);
            if (st < 5 || c == GY_CTL_SLIDER) gy_canvas_text((int)(m.x + m.w + 8), (int)(b.y + (b.h - fpx * 1.35f) / 2), "Aa",
                                                             st < 5 ? ink : chip_ink(c, GY_STATE_NORMAL));
            continue;
        }
        if (st == GY_STATE_FOCUS && edge) {    /* the Tab ring: outside the box */
            gy_canvas_box((gy_rect){ b.x - 2, b.y - 2, b.w + 4, b.h + 4 }, 0, edge, rad + 2, 2);
            edge = prop_col(c, GY_PROP_BORDER(GY_STATE_NORMAL));
        }
        gy_canvas_box(b, fill, edge, rad, edge ? bw : 0);
        gy_canvas_text((int)(b.x + 6), (int)(b.y + (b.h - fpx * 1.35f) / 2), "Aa", ink);
    }
    if (d.pressed & 1) select_ctl(c);
}
/* --- the gallery: the other widget families, drawn in the style too (icons, images, tables, the 0.9 sizes) --- */
static int density = 1;                        /* the gallery's gy_push_size preview: 0 compact, 1 the theme, 2 roomy */
static int gal_img, gal_sw = 1, gal_radio = 1, gal_chip = 0, gal_c3 = GY_CHECK_MIXED, gal_spin = 12;
static float gal_lo = 0.2f, gal_hi = 0.7f, gal_knob = 0.6f;
static gy_table gal_tb;
/* a picture made in the style's own colours: the accent fading into the card, and a 4 px checker, so an image
   widget shows on the ground it will be drawn on */
static void gal_image_make(void) {
    static uint32_t px[48 * 32];
    const gy_theme *t = gy_theme_get();
    int x, y, k;
    for (y = 0; y < 32; y++) for (x = 0; x < 48; x++) {
        uint32_t a = t->accent, b = t->card, o = 0xFF000000u;
        int f = x * 255 / 47;
        for (k = 0; k < 24; k += 8) o |= (((a >> k & 255) * (uint32_t)(255 - f) + (b >> k & 255) * (uint32_t)f) / 255) << k;
        if (y >= 24 && ((x >> 2) + (y >> 2)) & 1) o = t->text | 0xFF000000u;
        px[y * 48 + x] = o;
    }
    if (gal_img) gy_image_update(gal_img, px, GY_FMT_BGRA_PM);
    else gal_img = gy_image_make(48, 32, px, GY_FMT_BGRA_PM);
}
static const char *gal_cell(int row, int col) {
    static const char *const v[4][3] = { { "Button", "button", "4.81:1" }, { "Field", "field", "9.02:1" },
                                         { "Menu", "menu", "6.40:1" }, { "Tip", "tip", "7.75:1" } };
    return v[row & 3][col % 3];
}
/* an icon glyph and a word, or the word alone where Windows has no icon font (before Windows 10) */
static const char *glyph_label(uint32_t cp, const char *word, char *out, int cap) {
    char g[8];
    if (cp && gy_icon_glyph_has(cp) && gy_icon_glyph_utf8(cp, g)) snprintf(out, (size_t)cap, "%s  %s", g, word);
    else snprintf(out, (size_t)cap, "%s", word);
    return out;
}
static void gallery(void) {
    static const uint32_t glyphs[8] = { 0xE8E5, 0xE74E, 0xE7A7, 0xE7A6, 0xE706, 0xE708, 0xE790, 0xE713 };
    static const char *const chips[3] = { "Compact", "Theme", "Roomy" }, *const dchips[3] = { "Day", "Week", "Month" };
    static const float w4[4] = { 150, -1, -1, -1 }, w3[3] = { 150, -1, -1 }, wimg[3] = { 150, 110, -1 },
                       w9[9] = { 150, 40, 40, 40, 40, 40, 40, 40, 40 };
    static gy_column cols[3] = { { "Control", 110, 0, 0, GY_COLUMN_STRETCH }, { "Key", 90, 0, 0, 0 }, { "Ratio", 70, 0, 0, GY_COLUMN_RIGHT } };
    static int made;
    const gy_theme *t = gy_theme_get();
    static const float pushed[3][3] = { { 0.18f, 0.18f, 1.55f }, { 0, 0, 0 }, { 0.55f, 0.55f, 2.4f } };   /* pad, gap, row_h em */
    char lab[64];
    int i, d;
    if (!made) { gy_table_init(&gal_tb, cols, 3, 4, 0); gal_tb.cursor = gal_tb.anchor = 1; made = 1; }
    gal_image_make();                          /* the style's colours of this frame */
    gy_section("More widgets: icons, images, tables, sizes (0.9)");
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Density");
    d = density;
    gy_chips(chips, 3, &d);
    if (d != density) { density = d; say("The gallery at %s density: gy_push_size, a preview only (Theme > sizes saves them)", chips[d]); }
    gy_row(0, NULL);
    if (density != 1) {
        gy_push_size(GY_SIZE_PAD, pushed[density][0]);
        gy_push_size(GY_SIZE_GAP, pushed[density][1]);
        gy_push_size(GY_SIZE_ROW_H, pushed[density][2]);
    }
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Icon glyphs");
    gy_button(glyph_label(glyphs[0], "Open", lab, (int)sizeof lab));
    gy_button_accent(glyph_label(glyphs[1], "Save", lab, (int)sizeof lab));
    gy_row(0, NULL);
    gy_row(9, w9);
    gy_spacer();
    for (i = 0; i < 8; i++) { gy_id_push(i); if (!gy_icon_glyph(glyphs[i])) gy_icon(GY_ICON_CHECK); gy_id_pop(); }
    gy_row(0, NULL);
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Line icons");
    gy_button_icon("Search##gal", GY_ICON_SEARCH);
    gy_button_icon("Add##gal", GY_ICON_PLUS);
    gy_button_icon("Close##gal", GY_ICON_CLOSE);
    gy_row(3, wimg);
    gy_text_col(t->text_dim, "%s", "Image");
    if (gal_img) gy_image(gal_img, 96, 64); else gy_spacer();
    gy_text_wrap("gy_image: a picture in the style's accent and card colours");
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Switch, radios");
    gy_switch("Switch##gal", &gal_sw);
    gy_radio("One##gal", &gal_radio, 0);
    gy_radio("Two##gal", &gal_radio, 1);
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Chips, check3");
    gy_chips(dchips, 2, &gal_chip);
    gy_check3("Mixed##gal", &gal_c3);
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Range, knob, spin");
    gy_range("##range", &gal_lo, &gal_hi, 0, 1, 0.01f);
    gy_knob("##knob", &gal_knob, 0, 1, 0.5f, "%.2f");
    gy_spin_i("##spin", &gal_spin, 1, 0, 99);
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Link, eased bar");
    if (gy_link("A link##gal")) say("A link: on is its colour (button.on)");
    gy_progress(gy_anim("gal_bar", demo_fv, 300));   /* gy_anim: the bar eases when the slider above moves */
    gy_row(0, NULL);
    gy_table_begin("gal_table", &gal_tb, (float)t->font_px * 9.5f);
    for (i = gal_tb.first; i <= gal_tb.last; i++) {
        gy_table_row(i);
        gy_table_text("%s", gal_cell(i, 0));
        gy_table_text("%s", gal_cell(i, 1));
        gy_table_text("%s", gal_cell(i, 2));
    }
    if (gy_table_end() & GY_TABLE_SEL) select_ctl(GY_CTL_LIST);
    if (gy_tree("A tree row##gal")) { gy_text("%s", "Inside the open row"); gy_tree_end(); }
    if (density != 1) { gy_pop_size(); gy_pop_size(); gy_pop_size(); }
}
/* the 0.10 widgets (new in 1.0): spinner, skeleton, toast, header, keyed rows, a shared move; and the
   colour-blind preview: the theme's meaning colours as a protan, deutan or tritan viewer sees them */
static int cvd_view;                           /* GYCVD_*: the preview (and --cvd-shot's whole page) */
static int gal_open = 0, gal_order, gal_side;
static void gal_swatch(uint32_t c, const char *word) {
    const gy_theme *t = gy_theme_get();
    uint32_t s = gycvd_sim(cvd_view, c | 0xFF000000u);
    (void)t;
    gy_text_col(s, "%s", word);
}
static void gallery_new(void) {
    static const char *const cv[GYCVD_COUNT] = { "Normal", "Protan", "Deutan", "Tritan" };
    static const float w4[4] = { 150, -1, -1, -1 }, w3[3] = { 150, -1, -1 }, w6[6] = { 150, -1, -1, -1, -1, -1 };
    const gy_theme *t = gy_theme_get();
    int i, k, m;
    gy_section("New in 0.10: spinner, skeleton, toast, header, keyed rows, a shared move");
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Spinner, skeleton");
    gy_switch("Busy##gal", &gal_open);   /* the spinner runs only while on (off: idle stays 0 frames) */
    if (gal_open) gy_spinner("Loading"); else gy_skeleton(0, 0);
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Toast");
    if (gy_button("Show a toast##gal")) gy_toast("A toast in this style", 2000);
    gy_text_col(t->text_dim, "%d shown", gy_toast_count());
    gy_row(0, NULL);
    if (gy_header("A header##gal")) { gy_text("%s", "Inside the open header"); gy_header_end(); }
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Keyed rows");
    if (gy_button("Turn the order##gal")) gal_order = !gal_order;
    if (gy_button("Move the chip##gal")) gal_side = !gal_side;
    gy_row(0, NULL);
    for (i = 0; i < 3; i++) {
        k = gal_order ? 2 - i : i;
        gy_list_key(k);
        gy_text("Row %c", 'A' + k);
    }
    gy_list_key_end();
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", "Shared move");
    for (i = 0; i < 2; i++) {
        if (i == gal_side) { gy_rect r; gy_button_accent("Chip##galc"); r = gy_last_rect(); (void)gy_connect("gal_chip", r); }
        else gy_spacer();
    }
    gy_row(0, NULL);
    gy_section("Colour-blind preview (Machado 2009, full severity)");
    gy_row(4, w4);
    gy_text_col(t->text_dim, "%s", "Simulate");
    m = cvd_view;
    gy_chips(cv, GYCVD_COUNT, &m);
    if (m != cvd_view) { cvd_view = m; say("Colour-blind preview: %s (%d flag(s))", cv[m], gycvd_flags(m, text_limit())); }
    gy_row(6, w6);
    gy_text_col(t->text_dim, "%s", "As seen");
    gal_swatch(t->good, "good"); gal_swatch(t->warn, "warn"); gal_swatch(t->bad, "bad");
    gal_swatch(t->accent, "accent"); gal_swatch(t->heading, "heading");
    gy_row(0, NULL);
    if (cvd_view) {
        for (i = 0; i < GYCVD_NPAIRS; i++) {
            double d = gycvd_pair_de(cvd_view, i, &m);
            if (m) gy_text_col(t->warn, "Merges: %s (delta E %.1f)", gycvd_pairs[i].name, d);
        }
    }
}
static void live_page(int sheet) {
    static const float w3[3] = { 150, -1, -1 }, w2[2] = { 150, -1 };
    int c, used;
    if (!demo_tb_made) { gy_table_init(&demo_tb, NULL, 0, 4, 0); demo_tb.cursor = demo_tb.anchor = 2; demo_tb_made = 1; }
    gy_id_push(9000);
    gy_row(3, w3);
    gy_text_col(gy_theme_get()->text_dim, "%s", "Control");
    gy_text_col(gy_theme_get()->text_dim, "%s", "At rest");
    gy_text_col(gy_theme_get()->text_dim, "%s", "Disabled");
    if (show_all || sheet) { gy_row(2, w2); gy_spacer(); state_chips(0, 1); }
    for (c = 0; c < GY_CTL_COUNT; c++) {
        gy_id_push(c);
        gy_row(3, w3);
        if (gy_select(ctl_label[c], sel == c)) select_ctl(c);
        used = demo_widget(c, 0);
        used |= demo_widget(c, 1);
        if (used) select_ctl(c);
        if (show_all || sheet) { gy_row(2, w2); gy_spacer(); state_chips(c, 0); }
        gy_row(0, NULL);
        if (c == GY_CTL_LIST && (gy_list("demo_list", &demo_tb, 76, demo_row, NULL) & GY_TABLE_SEL)) select_ctl(c);
        if (c == GY_CTL_SCROLL) {
            int i;
            gy_scroll_begin("demo_scroll", 56);
            for (i = 0; i < 8; i++) gy_text("Line %d of a scroll region", i + 1);
            gy_scroll_end();
        }
        gy_id_pop();
    }
    gallery();
    gallery_new();
    gy_id_pop();
}

/* --- the right column: the selected control's props, or the theme ----------------------------------- */
static void colour_row(int c, int p, const char *label) {
    static const float w4[4] = { 62, -1, 80, 48 };
    const char *fbn;
    uint32_t v;
    int on = gy_style_get(c, p, &v), fb = fb_field(c, p), r;
    char tip[160];
    if (!on) v = straight(theme_col(fb));
    fbn = fb >= 0 ? col_name[fb] : "none";
    gy_id_push(c * 32 + p);
    gy_row(4, w4);
    if (gy_select(label, fprop == p)) fprop = p;
    r = gy_color_pick("##pick", &v, GY_COLOR_ALPHA);
    if (r & GY_PICK_CHANGED) prop_set(c, p, v, 1000 + c * 32 + p);
    if (r & GY_PICK_DONE) last_key = 0;       /* the next change is a step of its own */
    gy_text_col(on ? gy_theme_get()->text_dim : gy_theme_get()->text, "%s", fbn);
    snprintf(tip, sizeof tip, "Unset, it draws theme.%s%s", fbn, on ? " (it is set now: this is only where it falls back to)" : " (used now)");
    gy_tip(tip);
    if (gy_check("set##s", &on)) { if (on) prop_set(c, p, v, 0); else prop_unset(c, p); }
    gy_tip("Set: this control's own value. Unset: the theme field (Delete unsets the focused prop)");
    gy_id_pop();
}
/* border width (DIPs), radius and pad (em) */
static void size_row(int c, int p, const char *label) {
    static const float w3[3] = { 62, -1, 48 };
    const gy_theme *t = gy_theme_get();
    uint32_t v;
    int on = gy_style_get(c, p, &v);
    float f, fr;
    gy_id_push(c * 32 + p);
    gy_row(3, w3);
    if (gy_select(label, fprop == p)) fprop = p;
    if (p == GY_PROP_BORDER_W) {
        f = on ? (float)v : 1.0f;
        fr = f;
        if (f > 4) f = 4;
        if (gy_slider_ex("##w", &f, 0, 4, 1, "%.0f DIPs", 0)) prop_set(c, p, (uint32_t)(f + 0.5f), 1000 + c * 32 + p);
        if (gy_item_done() && last_key == 1000 + c * 32 + p) last_key = 0;   /* the next drag is a step of its own */
    } else {
        uint32_t was;
        float mx = p == GY_PROP_RADIUS ? 1.0f : 2.0f;
        /* unset: what the control draws (fields and tips pad by theme.inset, the rest by theme.gap), held in the
           slider's range: a value past its end would be clamped and reported as a change, setting the prop */
        f = on ? (float)v / 1000.0f : p == GY_PROP_RADIUS ? t->radius : c == GY_CTL_FIELD || c == GY_CTL_TIP ? t->inset : t->gap;
        fr = f;                                /* "set" stores this: what the control draws now */
        if (f > mx) f = mx;
        if (f < 0) f = 0;
        was = (uint32_t)((float)(int)(f / 0.005f + 0.5f) * 5.0f + 0.5f);   /* f on the slider's 0.005 grid, in thousandths */
        /* the slider snaps f to its step each frame (a theme radius off the grid, or a float ulp) and calls that a
           change: set the prop only when the user moved it off the snapped value */
        if (gy_slider_ex("##em", &f, 0, mx, 0.005f, "%.3f em", 0) && (uint32_t)(f * 1000.0f + 0.5f) != was)
            prop_set(c, p, (uint32_t)(f * 1000.0f + 0.5f), 1000 + c * 32 + p);
        if (gy_item_done() && last_key == 1000 + c * 32 + p) last_key = 0;
    }
    gy_tip(p == GY_PROP_BORDER_W ? "Unset: theme line (1 DIP)" : p == GY_PROP_RADIUS ? "Unset: theme.radius" : "Unset: the control's own inset (theme.gap or theme.inset)");
    if (gy_check("set##s", &on)) { if (on) prop_set(c, p, p == GY_PROP_BORDER_W ? (uint32_t)(fr + 0.5f) : (uint32_t)(fr * 1000.0f + 0.5f), 0); else prop_unset(c, p); }
    gy_id_pop();
}
static void ctl_props(int c) {
    static const float w3[3] = { 62, -1, 48 };
    int k, st, on, a;
    uint32_t v;
    gy_section(ctl_label[c]);
    gy_text_col(gy_theme_get()->text_dim, "%s.*  (%d set)", ctl_key[c], set_count(c));
    gy_text_wrap(ctl_calls[c]);
    for (k = 0; k < 3; k++) {
        gy_section(kind_label[k]);
        for (st = 0; st < 5; st++) colour_row(c, k * 5 + st, state_name[st]);
    }
    gy_section("Sizes and the rest");
    size_row(c, GY_PROP_BORDER_W, "border_w");
    size_row(c, GY_PROP_RADIUS, "radius");
    size_row(c, GY_PROP_PAD, "pad");
    gy_id_push(c * 32 + GY_PROP_ALIGN);
    on = gy_style_get(c, GY_PROP_ALIGN, &v);
    a = on ? (int)v : c == GY_CTL_COMBO ? 0 : 1;   /* unset: what the control draws (a combo's text is left) */
    gy_row(3, w3);
    if (gy_select("align", fprop == GY_PROP_ALIGN)) fprop = GY_PROP_ALIGN;
    if (gy_combo("##align", &a, "left\0centre\0right\0")) prop_set(c, GY_PROP_ALIGN, (uint32_t)a, 0);
    if (gy_check("set##s", &on)) { if (on) prop_set(c, GY_PROP_ALIGN, (uint32_t)a, 0); else prop_unset(c, GY_PROP_ALIGN); }
    gy_id_pop();
    colour_row(c, GY_PROP_ON, "on");
    gy_row(0, NULL);
    if (gy_button("Unset all of this control")) act_unset_all(c);
    gy_tip("Every prop of this control back to its theme field (one undo step)");
}
static void theme_props(void) {
    static const float w2[2] = { 96, -1 };
    gy_theme t = *gy_theme_get();
    gy_font_choice fc;
    int i, r;
    gy_section("Theme: the font");
    memset(&fc, 0, sizeof fc);
    cur_face(fc.face, (int)sizeof fc.face);
    fc.px = t.font_px;
    gy_row(2, w2);
    gy_text("%s", "font 0");
    r = gy_font_pick("##font", &fc, GY_FONT_NO_BOLD);
    if (r & GY_PICK_CHANGED) {
        int ok = gy_font_face(strcmp(fc.face, "Segoe UI") ? fc.face : NULL);
        t = *gy_theme_get();
        t.font_px = fc.px < 6 ? 6 : fc.px > 72 ? 72 : fc.px;
        theme_put(&t, 2001);
        if (!ok) say("%s", gy_last_error()); else say("Font: %s, %d", fc.face, t.font_px);
    }
    if (r & GY_PICK_DONE) last_key = 0;
    gy_row(0, NULL);
    gy_section("Theme: the colours");
    for (i = 0; i < GY_COL_COUNT; i++) {
        uint32_t v = straight((&t.bg)[i]);
        gy_id_push(5000 + i);
        gy_row(2, w2);
        gy_text("%s", col_name[i]);
        r = gy_color_pick("##tc", &v, GY_COLOR_ALPHA);
        if (r & GY_PICK_CHANGED) { gy_theme t2 = *gy_theme_get(); (&t2.bg)[i] = gy_premul(v); theme_put(&t2, 3000 + i); }
        if (r & GY_PICK_DONE) last_key = 0;
        gy_id_pop();
    }
    gy_row(0, NULL);
    gy_section("Theme: the sizes (em of the font, live)");
    for (i = 0; i < TSIZES; i++) {
        float f = (&t.pad)[i], was = f, hi = tsize_max[i] > was ? tsize_max[i] : was;
        float grid = (float)(int)(was / 0.005f + 0.5f) * 0.005f;   /* was on the slider's grid */
        gy_id_push(6000 + i);
        gy_row(2, w2);
        gy_text("%s", tsize_name[i]);
        /* the slider snaps to its step and calls that a change: only a move off the snapped value is an edit */
        if (gy_slider_ex("##ts", &f, tsize_min[i], hi, 0.005f, "%.3f em", 0) && fabsf(f - grid) > 0.0001f) {
            gy_theme t2 = *gy_theme_get(); (&t2.pad)[i] = f; theme_put(&t2, 6000 + i);
        }
        if (gy_item_done() && last_key == 6000 + i) last_key = 0;   /* the next drag is a step of its own */
        gy_id_pop();
    }
    gy_row(0, NULL);
    if (gy_button("The built-in theme back")) { gy_theme_default(); commit(0); say("The theme is the built-in one again (the overrides stay)"); }
    gy_tip("gy_theme_default: every theme field and size back to Dark's; control overrides are left alone");
}

/* --- the left column, the contrast panel, the status bar, the menus, the dialogs ------------------- */
static void draw_left(void) {
    int s, c;
    char lab[96];
    gy_section("Start from");
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        char tip[96];
        if (!(s & 1)) gy_row(2, NULL);
        snprintf(lab, sizeof lab, "%s##ready", gy_style_ready_name(s));
        gy_id_push(s);
        if (gy_button(lab)) act_ready(s);
        snprintf(tip, sizeof tip, "Start the %s from %s (Ctrl+%d)", act ? "light variant" : "style", gy_style_ready_name(s), s + 1);
        gy_tip(tip);
        gy_id_pop();
    }
    gy_row(0, NULL);
    gy_section("Controls");
    gy_scroll_begin("ctl_list", 0);
    if (gy_select("Theme##ctl", sel == THEME_SEL)) select_ctl(THEME_SEL);
    gy_tip("The theme's colours, sizes and font (F8 / F7 walk this list)");
    for (c = 0; c < GY_CTL_COUNT; c++) {
        int n = set_count(c);
        if (n) snprintf(lab, sizeof lab, "%s  (%d set)##ctl%d", ctl_label[c], n, c);
        else snprintf(lab, sizeof lab, "%s##ctl%d", ctl_label[c], c);
        if (gy_select(lab, sel == c)) select_ctl(c);
    }
    gy_scroll_end();
}
static int row_ctl(int i) { return gyc_rows[i].fc >= 0 ? gyc_rows[i].fc : gyc_rows[i].bc >= 0 ? gyc_rows[i].bc : THEME_SEL; }
/* --- contrast fixes: the row's front colour, nearest lightness that passes (gyc_fix), on the control's own prop
   when the row has one (only that control changes), else on the theme field --------------------------------- */
static int ct_pick = -1;                       /* the row shown in the fix strip (-1: the weakest) */
static int fix_put(int i) {
    const gyc_row *r = &gyc_rows[i];
    gy_color c;
    if (!gyc_fix(i, text_limit(), &c)) return 0;
    if (r->fc >= 0 && r->fp >= 0) gy_style_set(r->fc, r->fp, c);   /* opaque: straight and premultiplied are the same */
    else { gy_theme t = *gy_theme_get(); (&t.bg)[r->ff] = c; gy_theme_set(&t); }
    return 1;
}
static void act_fix(int i) {
    double was;
    if (i < 0 || i >= GYC_NROWS) { say("Every pair passes: nothing to fix"); return; }
    was = gyc_check(i, text_limit()).ratio;
    if (!fix_put(i)) { say("%s: %s", gyc_rows[i].name, gyc_check(i, text_limit()).pass ? "passes already" : "no lightness of its colour passes"); return; }
    commit(0);
    say("Fixed %s: %.2f:1 -> %.2f:1 (Ctrl+Z undoes it)", gyc_rows[i].name, was, gyc_check(i, text_limit()).ratio);
}
static int fix_pick(void) { int w; gyc_check_all(text_limit(), &w); return ct_pick >= 0 ? ct_pick : w; }
static void act_fix_all(void) {                /* every miss, in a few rounds (a theme field fix can move other rows): one step */
    int round, i, n = 0, left;
    for (round = 0; round < 4; round++) {
        int any = 0;
        for (i = 0; i < GYC_NROWS; i++) if (fix_put(i)) { n++; any = 1; }
        if (!any) break;
    }
    left = gyc_check_all(text_limit(), NULL);
    if (n) commit(0);
    say(n ? "%d fix(es), one undo step; %d miss(es) left" : "Nothing to fix (%d miss(es) without a fix)", n ? n : left, left);
}
/* "Aa" text in fg on bg, w DIPs wide */
static void swatch(const char *id, gy_color fg, gy_color bg, float w, const char *text) {
    const gy_theme *t = gy_theme_get();
    float fpx = (float)t->font_px;
    gy_drag d;
    gy_rect r;
    gy_drag_area(id, w, fpx * 1.9f, &d);
    r = gy_last_rect();
    gy_canvas_box(r, bg | 0xFF000000u, t->border, t->radius * fpx, 1);
    gy_canvas_text((int)(r.x + 8), (int)(r.y + (r.h - fpx * 1.35f) / 2), text, fg | 0xFF000000u);
}
static void fix_strip(void) {
    static const float w7[7] = { -1, 112, 58, 112, 58, 96, 80 };
    const gy_theme *t = gy_theme_get();
    double lim = text_limit();
    int worst, miss = gyc_check_all(lim, &worst), i = ct_pick >= 0 ? ct_pick : worst;
    gyc_result res;
    gy_color fx;
    int has_fix;
    if (i < 0) return;
    res = gyc_check(i, lim);
    has_fix = gyc_fix(i, lim, &fx);
    gy_row(7, w7);
    if (res.limit <= 0) gy_text_col(t->text_dim, "%s: shown only (no limit)", gyc_rows[i].name);
    else if (res.pass) gy_text_col(t->good, "%s: passes, %.2f:1 of %.1f:1", gyc_rows[i].name, res.ratio, res.limit);
    else gy_text_col(t->warn, "! %s  %.2f < %.1f", gyc_rows[i].name, res.ratio, res.limit);
    swatch("now", res.fg, res.bg, 150, "Aa  now");
    gy_text("%.2f:1", res.ratio);
    if (has_fix) {
        swatch("fixed", fx, res.bg, 150, "Aa  fixed");
        gy_text("%.2f:1", gyc_ratio_with(i, fx));
        if (gy_button_accent("Apply fix")) act_fix(i);
        gy_tip("Ctrl+F: this pair's front colour, the nearest lightness that passes (hue kept; never red or teal)");
    } else { gy_spacer(); gy_spacer(); gy_spacer(); }
    if (miss) { if (gy_button("Fix all")) act_fix_all(); gy_tip("Ctrl+Shift+F: every miss, one undo step"); }
    else gy_spacer();
    gy_row(0, NULL);
}
static void draw_contrast(void) {
    static gy_column cols[5] = { { "Check", 70, 0, 0, 0 }, { "Pair", 220, 0, 0, GY_COLUMN_STRETCH }, { "Ratio", 70, 0, 0, GY_COLUMN_RIGHT },
                                 { "Needs", 64, 0, 0, GY_COLUMN_RIGHT }, { "Colours", 150, 0, 0, 0 } };
    static gy_table ct;
    static int made;
    const gy_theme *t = gy_theme_get();
    double lim = text_limit();
    int r, fl;
    if (!made) { gy_table_init(&ct, cols, 5, GYC_NROWS, 0); made = 1; }
    ct.nrows = GYC_NROWS;
    fix_strip();
    gy_table_begin("contrast", &ct, 0);
    for (r = ct.first; r <= ct.last; r++) {
        gyc_result res = gyc_check(r, lim);
        int miss = res.limit > 0 && !res.pass;
        gy_table_row(r);
        /* gy_table_text takes its cell itself (no gy_table_cell before it); a miss's cells are in the warning gold */
        gy_push_col(GY_COL_TEXT, miss ? t->warn : t->text);
        gy_push_col(GY_COL_TEXT, miss ? t->warn : res.limit > 0 ? t->good : t->text_dim);
        gy_table_text("%s", miss ? "! miss" : res.limit > 0 ? "pass" : "info");
        gy_pop_col();
        gy_table_text("%s", gyc_rows[r].name);
        gy_table_text("%.2f:1", res.ratio);
        if (res.limit > 0) gy_table_text("%.1f:1", res.limit); else gy_table_text("%s", "-");
        gy_table_text("#%06X on #%06X", (unsigned)(res.fg & 0xFFFFFF), (unsigned)(res.bg & 0xFFFFFF));
        gy_pop_col();
    }
    fl = gy_table_end();
    if ((fl & (GY_TABLE_SEL | GY_TABLE_ACTIVATE)) && ct.cursor >= 0 && ct.cursor < GYC_NROWS) {
        select_ctl(row_ctl(ct.cursor));
        ct_pick = ct.cursor;
        say("%s: %s", gyc_rows[ct.cursor].name, sel == THEME_SEL ? "a theme field (Theme)" : ctl_label[sel]);
    }
}
static void draw_status(void) {
    static const float w3[3] = { -1, 300, 170 };
    const gy_theme *t = gy_theme_get();
    double lim = text_limit();
    int worst, miss = gyc_check_all(lim, &worst), lm = lim_mode;
    gy_row(3, w3);
    gy_text_col(t->text_dim, "%s", msg_line);
    if (miss) gy_text_col(t->warn, "! %d pair(s) under the limit, text %.1f:1", miss, lim);
    else gy_text_col(t->good, "Every pair passes, text %.1f:1", lim);
    if (miss && worst >= 0) gy_tip(gyc_rows[worst].name);
    if (gy_combo("##limit", &lm, "Limit: by the name\0Limit: 4.5:1\0Limit: 7:1\0")) lim_mode = lm;
    gy_tip("The text limit: 7:1 when the style's name says high contrast, else 4.5:1; or pick one");
    gy_row(0, NULL);
}
static void open_rename(void) { cur_name(rename_buf, (int)sizeof rename_buf); gy_modal_open("rename"); }
static void ask_exit(void) { if (unsaved) gy_modal_open("unsaved"); else quit_now = 1; }
static void draw_menu(void) {
    int s, lm;
    if (!gy_menubar_begin()) return;
    if (gy_menu_begin("&File")) {
        if (gy_menu_item("&New (Dark)\tCtrl+N")) act_new();
        if (gy_menu_item("&Open...\tCtrl+O")) act_open();
        if (gy_menu_item("&Save\tCtrl+S")) act_save(0);
        if (gy_menu_item("Save &as...\tCtrl+Shift+S")) act_save(1);
        if (gy_menu_item("&Export a C header...\tCtrl+E")) act_export();
        gy_menu_divider();
        if (gy_menu_item("E&xit")) ask_exit();
        gy_menu_end();
    }
    if (gy_menu_begin("&Edit")) {
        if (gy_menu_item("&Undo\tCtrl+Z")) act_undo(0);
        if (gy_menu_item("&Redo\tCtrl+Y")) act_undo(1);
        if (gy_menu_item("U&nset the focused prop\tDelete")) act_unset();
        if (gy_menu_item("Unset &all of this control")) { if (sel != THEME_SEL) act_unset_all(sel); }
        if (gy_menu_item("Re&name the style...\tF2")) open_rename();
        gy_menu_divider();
        if (gy_menu_item("&Fix the shown contrast pair\tCtrl+F")) act_fix(fix_pick());
        if (gy_menu_item("Fix e&very contrast miss\tCtrl+Shift+F")) act_fix_all();
        gy_menu_divider();
        if (gy_menu_item("Ne&xt control\tF8")) step_ctl(1);
        if (gy_menu_item("&Previous control\tF7")) step_ctl(-1);
        gy_menu_end();
    }
    if (gy_menu_begin("&Style")) {
        for (s = 0; s < GY_STYLE_COUNT; s++) {
            char lab[64];
            snprintf(lab, sizeof lab, "Start from &%d %s\tCtrl+%d", s + 1, gy_style_ready_name(s), s + 1);
            if (gy_menu_item(lab)) act_ready(s);
        }
        gy_menu_divider();
        lm = view_mode;
        gy_menu_radio("Show and edit the &dark style", &lm, GY_THEME_DARK);
        gy_menu_radio("Show and edit the &light variant", &lm, GY_THEME_LIGHT);
        gy_menu_radio("Follow &Windows (system)", &lm, GY_THEME_SYSTEM);
        if (lm != view_mode) act_view(lm);
        if (gy_menu_item("Cycle dark, light, system\tF9")) act_view((view_mode + 1) % 3);
        if (gy_menu_item("Drop the light variant")) act_drop_light();
        gy_menu_divider();
        gy_menu_check("Show every &state\tF5", &show_all);
        gy_menu_check("&Magnifier, 2x\tF6", &mag_on);
        gy_menu_divider();
        lm = lim_mode;
        gy_menu_radio("Text limit &by the name", &lm, 0);
        gy_menu_radio("Text limit &4.5:1", &lm, 1);
        gy_menu_radio("Text limit &7:1", &lm, 2);
        lim_mode = lm;
        gy_menu_end();
    }
    if (gy_menu_begin("&Help")) {
        if (gy_menu_item("&Keys and about\tF1")) gy_modal_open("about");
        gy_menu_end();
    }
    gy_menubar_end();
}
static void dialogs(void) {
    static const float w3[3] = { -1, -1, -1 };
    int i;
    if (gy_modal_begin("about", "gystyler: keys", 620, 0)) {
        gy_text_wrap("gystyler edits a GUICy style: the theme plus per-control overrides, saved as .gys text. "
                     "Every action is one click (the menus, the buttons) or one key away:");
        for (i = 0; i < (int)(sizeof KEYS / sizeof KEYS[0]); i++) gy_text("%s", KEYS[i]);
        gy_text_wrap("The contrast panel at the bottom lists every pair the style gate checks; a miss is marked with ! in gold. Click a row to show its control.");
        if (gy_button_accent("Close")) gy_modal_close();
        gy_modal_end();
    }
    if (gy_modal_begin("rename", "Rename the style", 420, 0)) {
        gy_field("Name##rename", rename_buf, (int)sizeof rename_buf, 0, "The style's name");
        gy_row(2, w3);
        if (gy_button_accent("Rename")) { gy_modal_close(); act_rename(rename_buf); }
        if (gy_button("Cancel")) gy_modal_close();
        gy_row(0, NULL);
        gy_modal_end();
    }
    if (gy_modal_begin("unsaved", "Unsaved changes", 440, 0)) {
        gy_text_wrap("The style has changes that are not saved. Save them before closing?");
        gy_row(3, w3);
        if (gy_button_accent("Save")) { gy_modal_close(); if (act_save(0)) quit_now = 1; }
        if (gy_button("Don't save")) { gy_modal_close(); quit_now = 1; }
        if (gy_button("Cancel")) gy_modal_close();
        gy_row(0, NULL);
        gy_modal_end();
    }
}
/* F6: the live page as it was drawn last frame, at twice the size */
static void magnifier(void) {
    static gy_rect wr = { 60, 90, 560, 460 };
    static int img, iw, ih;
    static uint32_t *buf;
    static size_t bufn;
    const uint32_t *px = gy_pixels();
    float sc = gy_scale();
    int x0 = (int)(live_r.x * sc), top = (int)(live_r.y * sc), w = (int)(live_r.w * sc), h = (int)(live_r.h * sc), fw = gy_width(), fh = gy_height(), row;
    gy_drag d;
    if (!mag_on || !gy_window_begin("Magnifier, 2x (F6)##mag", &mag_on, &wr, 0)) return;
    if (x0 < 0) { w += x0; x0 = 0; }
    if (top < 0) { h += top; top = 0; }
    if (x0 + w > fw) w = fw - x0;
    if (top + h > fh) h = fh - top;
    if (px && w > 0 && h > 0) {
        size_t need = (size_t)w * (size_t)h;
        if (need > bufn) { uint32_t *q = (uint32_t *)realloc(buf, need * 4); if (q) { buf = q; bufn = need; } }
        if (buf && need <= bufn) {
            for (row = 0; row < h; row++) memcpy(buf + (size_t)row * (size_t)w, px + (size_t)(top + row) * (size_t)fw + (size_t)x0, (size_t)w * 4);
            if (img && (iw != w || ih != h)) { gy_image_free(img); img = 0; }
            if (img) gy_image_update(img, buf, GY_FMT_BGRA_PM);
            else img = gy_image_make(w, h, buf, GY_FMT_BGRA_PM);
            iw = w; ih = h;
        }
    }
    gy_scroll_begin("mag_view", 0);
    if (img) { gy_drag_area("mag_area", (float)iw / sc * 2, (float)ih / sc * 2, &d); gy_canvas_image(img, gy_last_rect(), 0); }
    else gy_text("%s", "Nothing to show yet");
    gy_scroll_end();
    gy_window_end();
}
static void keys(void) {
    const int C = GY_MOD_CTRL, S = GY_MOD_SHIFT;
    int s;
    if (gy_key_pressed(GY_KEYCODE(C, 'N'))) act_new();
    if (gy_key_pressed(GY_KEYCODE(C, 'O'))) act_open();
    if (gy_key_pressed(GY_KEYCODE(C, 'S'))) act_save(0);
    if (gy_key_pressed(GY_KEYCODE(C | S, 'S'))) act_save(1);
    if (gy_key_pressed(GY_KEYCODE(C, 'E'))) act_export();
    if (gy_key_pressed(GY_KEYCODE(C, 'Z'))) act_undo(0);
    if (gy_key_pressed(GY_KEYCODE(C, 'Y')) || gy_key_pressed(GY_KEYCODE(C | S, 'Z'))) act_undo(1);
    for (s = 0; s < GY_STYLE_COUNT; s++) if (gy_key_pressed(GY_KEYCODE(C, '1' + s))) act_ready(s);
    if (gy_key_pressed(GY_KEY_F8)) step_ctl(1);   /* not Tab: GUICy's focus walk takes Tab before the app sees it */
    if (gy_key_pressed(GY_KEY_F7)) step_ctl(-1);
    if (gy_key_pressed(GY_KEY_DELETE)) act_unset();
    if (gy_key_pressed(GY_KEY_F1)) gy_modal_open("about");
    if (gy_key_pressed(GY_KEY_F2)) open_rename();
    if (gy_key_pressed(GY_KEY_F5)) show_all = !show_all;
    if (gy_key_pressed(GY_KEY_F6)) mag_on = !mag_on;
    if (gy_key_pressed(GY_KEY_F9)) act_view((view_mode + 1) % 3);
    if (gy_key_pressed(GY_KEYCODE(C, 'F'))) act_fix(fix_pick());
    if (gy_key_pressed(GY_KEYCODE(C | S, 'F'))) act_fix_all();
}
static void update_title(void) {
    static char last[400];
    char t[400], n[64];
    wchar_t w[400];
    if (!gy__c.hwnd) return;                   /* off screen: no window */
    cur_name(n, (int)sizeof n);
    snprintf(t, sizeof t, "%sgystyler - %s%s [%s] - %s", unsaved ? "* " : "", n[0] ? n : "(no name)", has_light ? " + light" : "",
             view_name[view_mode], path_u[0] ? path_u : "(not saved)");
    if (!strcmp(t, last)) return;
    strcpy(last, t);
    MultiByteToWideChar(CP_UTF8, 0, t, -1, w, 400);
    SetWindowTextW(gy__c.hwnd, w);
}
/* the tool bar: every file and undo action, the preview mode and the contrast fix, one click each */
static int tb_button(uint32_t cp, const char *word, const char *tip, int accent) {
    char lab[64];
    int r;
    glyph_label(cp, word, lab, (int)sizeof lab);
    r = accent ? gy_button_accent(lab) : gy_button(lab);
    gy_tip(tip);
    return r;
}
static void toolbar(void) {
    static const float w[15] = { 78, 82, 78, 96, 90, 6, 78, 78, 6, 82, 82, 92, 6, 90, -1 };
    static const uint32_t vg[3] = { 0xE708, 0xE706, 0xE7F4 };
    static const char *const vtip[3] = { "Show and edit the dark style (F9 cycles)", "Show and edit the light variant (made from Light the first time; F9 cycles)",
                                         "Follow Windows' app mode: the page shows the variant Windows asks for (F9 cycles)" };
    const gy_theme *t = gy_theme_get();
    char n[48], lab[64];
    int i, miss = gyc_check_all(text_limit(), NULL);
    gy_row(15, w);
    if (tb_button(0xE710, "New", "A new style from Dark (Ctrl+N)", 0)) act_new();
    if (tb_button(0xE8E5, "Open", "Open a .gys (Ctrl+O), or drop one on the window", 0)) act_open();
    if (tb_button(0xE74E, "Save", "Save the style and its light variant (Ctrl+S)", 0)) act_save(0);
    if (tb_button(0xE792, "Save as", "Save under a new name (Ctrl+Shift+S)", 0)) act_save(1);
    if (tb_button(0xEDE1, "Export", "A C header for gy_style_load_mem (Ctrl+E)", 0)) act_export();
    gy_spacer();
    if (tb_button(0xE7A7, "Undo", "Ctrl+Z", 0)) act_undo(0);
    if (tb_button(0xE7A6, "Redo", "Ctrl+Y", 0)) act_undo(1);
    gy_spacer();
    for (i = 0; i < 3; i++) {
        gy_id_push(i);
        if (gy_select(glyph_label(vg[i], view_name[i], lab, (int)sizeof lab), view_mode == i)) act_view(i);
        gy_tip(vtip[i]);
        gy_id_pop();
    }
    gy_spacer();
    if (miss) { if (tb_button(0xE90F, "Fix all", "Fix every contrast miss, one undo step (Ctrl+Shift+F)", 1)) act_fix_all(); }
    else gy_text_col(t->good, "%s", "All pass");
    cur_name(n, (int)sizeof n);
    gy_text_col(t->text_dim, "%s%s%s%s", unsaved ? "* " : "", n[0] ? n : "(no name)", has_light ? (act ? "  (light variant)" : "  (+ light)") : "",
                path_u[0] ? "" : "  - not saved");
    gy_row(0, NULL);
}
static void ui(void) {
    static float top_h, status_h, left_w, right_w, contrast_h;
    follow_system();
    draw_menu();                               /* the root menu bar, then the root docks under it */
    gy_dock_begin("tools", GY_SIDE_TOP | GY_DOCK_FIXED, &top_h, 0);
    toolbar();
    gy_dock_end();
    gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &status_h, 0);
    draw_status();
    gy_dock_end();
    gy_dock_begin("left", GY_SIDE_LEFT, &left_w, 220);
    draw_left();
    gy_dock_end();
    gy_dock_begin("right", GY_SIDE_RIGHT, &right_w, 380);
    gy_scroll_begin("props", 0);
    gy_id_push(sel + 1);
    if (sel == THEME_SEL) theme_props(); else ctl_props(sel);
    gy_id_pop();
    gy_scroll_end();
    gy_dock_end();
    gy_dock_begin("contrast_dock", GY_SIDE_BOTTOM, &contrast_h, 230);
    draw_contrast();
    gy_dock_end();
    live_r = gy_avail();
    gy_scroll_begin("live", 0);
    live_page(0);
    gy_scroll_end();
    magnifier();
    if (ask_close) { ask_close = 0; gy_modal_open("unsaved"); }
    dialogs();
    take_drops();
    keys();
    update_title();
}

/* --- the modes without a window -------------------------------------------------------------------- */
/* a ready style by key, name or number, else a .gys file */
static int load_style_arg(const char *a) {
    int s;
    for (s = 0; s < GY_STYLE_COUNT; s++)
        if (!_stricmp(a, ready_key[s]) || !_stricmp(a, gy_style_ready_name(s)) || (a[0] == '0' + s && !a[1])) return gy_style_ready(s);
    return gy_style_load(a);
}
/* the same as a document: a .gys file brings its light variant along (NAME.light.gys beside it) */
static int load_doc_arg(const char *a) {
    wchar_t w[MAX_PATH];
    int s;
    for (s = 0; s < GY_STYLE_COUNT; s++)
        if (!_stricmp(a, ready_key[s]) || !_stricmp(a, gy_style_ready_name(s)) || (a[0] == '0' + s && !a[1])) {
            if (!gy_style_ready(s)) return 0;
            doc_single();
            return 1;
        }
    if (!MultiByteToWideChar(CP_UTF8, 0, a, -1, w, MAX_PATH)) return 0;
    return load_path(w);
}
static void hist_start(void) {                 /* the style now is the first undo step and counts as saved */
    int i;
    for (i = 0; i < hist_n; i++) { free(hist[i]); hist[i] = NULL; free(hist_path[i]); hist_path[i] = NULL; }
    hist_n = 0; hist_at = -1; last_key = 0;
    hist_push();
    saved_clear();
    mark_saved();
}
static const char *shot_style, *shot_light;
static int shot_ok = 1;
/* the document of a dark style a and a light variant b (both ready names or files), editing the light one */
static int doc_pair_args(const char *a, const char *b) {
    char *d, *l, *doc;
    int ok = 0;
    if (!load_style_arg(a) || !(d = style_text())) return 0;
    if (load_style_arg(b) && (l = style_text()) != NULL) {
        size_t nd = strlen(d), nl = strlen(l);
        if ((doc = (char *)malloc(nd + nl + 2)) != NULL) {
            memcpy(doc, d, nd); doc[nd] = DOC_SEP; memcpy(doc + nd + 1, l, nl + 1);
            ok = doc_load(doc, 1);
            free(doc);
        }
        free(l);
    }
    free(d);
    if (ok) view_mode = GY_THEME_LIGHT;
    return ok;
}
static void shot_setup(void *u) {
    (void)u;
    shot_mode = 1;
    if (shot_style && !(shot_light ? doc_pair_args(shot_style, shot_light) : load_doc_arg(shot_style))) shot_ok = 0;
    hist_start();
    sel = GY_CTL_BUTTON;
    say("Ready");
}
static void shot_frame(void *u) { (void)u; ui(); }
static void sheet_frame(void *u) {
    const gy_theme *t = gy_theme_get();
    double lim = text_limit();
    char n[64], title[128];
    int worst, miss = gyc_check_all(lim, &worst);
    (void)u;
    cur_name(n, (int)sizeof n);
    snprintf(title, sizeof title, "GUICy style: %s", n[0] ? n : "(no name)");
    gy_section(title);
    gy_text_wrap("Every control at rest and disabled (real widgets), then the colours of each state: normal, hot, down, off, focus (the Tab ring) and on.");
    live_page(1);
    gy_section("Contrast");
    if (miss) gy_text_col(t->warn, "! %d pair(s) under the limit (text %.1f:1, edges and marks 3:1); the weakest: %s", miss, lim, worst >= 0 ? gyc_rows[worst].name : "-");
    else gy_text_col(t->good, "Every pair passes (text %.1f:1, edges and marks 3:1)", lim);
}
static int mode_shot(int argc, char **argv) {  /* --shot OUT W H [style [light]] */
    int w, h, ok;
    if (argc < 5 || argc > 7) { fprintf(stderr, "usage: gystyler --shot OUT.png W H [style [light variant]]\n"); return 2; }
    w = atoi(argv[3]); h = atoi(argv[4]);
    if (w < 200 || h < 200 || w > 8000 || h > 8000) { fprintf(stderr, "gystyler: W and H must be 200..8000\n"); return 2; }
    shot_mode = 1;
    shot_style = argc >= 6 ? argv[5] : NULL;
    shot_light = argc == 7 ? argv[6] : NULL;
    if (!gyl_shot_frames(w, h, 1, shot_setup, shot_frame, NULL)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    if (!shot_ok) { fprintf(stderr, "gystyler: the style %s did not load\n", shot_style); gy_shutdown(); return 1; }
    ok = gyl_write_png(argv[2], gy_pixels(), gy_width(), gy_height());
    gy_shutdown();
    if (!ok) { fprintf(stderr, "gystyler: could not write %s\n", argv[2]); return 1; }
    return 0;
}
static int mode_sheet(int argc, char **argv) { /* --sheet OUT style */
    int ok;
    if (argc != 4) { fprintf(stderr, "usage: gystyler --sheet OUT.png style\n"); return 2; }
    shot_mode = 1;
    shot_style = argv[3];
    if (!gyl_shot_frames(960, 2240, 1, shot_setup, sheet_frame, NULL)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    if (!shot_ok) { fprintf(stderr, "gystyler: the style %s did not load\n", shot_style); gy_shutdown(); return 1; }
    ok = gyl_write_png(argv[2], gy_pixels(), gy_width(), gy_height());
    gy_shutdown();
    if (!ok) { fprintf(stderr, "gystyler: could not write %s\n", argv[2]); return 1; }
    return 0;
}
/* the command line as Unicode (argv is in the ANSI code page, which can't hold every file name) */
static int warg(int i, wchar_t *out, int cap) {
    int n, ok = 0;
    wchar_t **wa = CommandLineToArgvW(GetCommandLineW(), &n);
    if (wa && i < n && wcslen(wa[i]) < (size_t)cap) { wcscpy(out, wa[i]); ok = 1; }
    if (wa) LocalFree(wa);
    return ok;
}
static int mode_header(int argc, char **argv) {   /* --header in.gys|ready out.h: the export, for builds */
    wchar_t out[MAX_PATH];
    char *t;
    int ok;
    if (argc != 4 || !warg(3, out, MAX_PATH)) { fprintf(stderr, "usage: gystyler --header in.gys out.h\n"); return 2; }
    if (!gy_offscreen(64, 64)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    shot_mode = 1;
    if (!load_doc_arg(argv[2])) { fprintf(stderr, "gystyler: %s: %s\n", argv[2], gy_last_error()); gy_shutdown(); return 1; }
    t = export_text();
    ok = t && write_text_w(out, t);
    free(t);
    if (!ok) fprintf(stderr, "gystyler: could not write %s\n", argv[3]);
    gy_shutdown();
    return ok ? 0 : 1;
}
static int mode_check(int argc, char **argv) {    /* --check style...: the contrast gate, for builds (exit 1 on a miss) */
    int i, s, bad = 0;
    if (argc < 3) { fprintf(stderr, "usage: gystyler --check in.gys|ready ...\n"); return 2; }
    if (!gy_offscreen(64, 64)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    shot_mode = 1;
    for (i = 2; i < argc; i++) {
        int v;
        if (!load_doc_arg(argv[i])) { printf("%s: not loaded: %s\n", argv[i], gy_last_error()); bad++; continue; }
        for (v = 0; v <= has_light; v++) {     /* the style, then its light variant when it has one */
            double lim;
            int worst, miss;
            variant_edit(v);
            lim = text_limit();
            miss = gyc_check_all(lim, &worst);
            printf("%s%s: %d miss(es) at %.1f:1 for text, 3:1 for edges and marks\n", argv[i], v ? " (light variant)" : "", miss, lim);
            for (s = 0; s < GYC_NROWS; s++) { gyc_result r = gyc_check(s, lim); if (r.limit > 0 && !r.pass) printf("    miss: %s %.2f:1 (needs %.1f)\n", gyc_rows[s].name, r.ratio, r.limit); }
            if (miss) bad++;
        }
    }
    gy_shutdown();
    return bad ? 1 : 0;
}
/* --cvd style...: the colour-blind check (new in 1.0). FLAG lines for pairs that merge and text rows that
   miss under each simulation; exit 0 (a report, not a gate) unless a style does not load */
static void cvd_row_say(int row, double was, double now, void *u) {
    printf("FLAG %s %s: %s %.2f:1 -> %.2f:1\n", (const char *)u, "text", gyc_rows[row].name, was, now);
}
static int cvd_report(const char *label) {
    int k, i, m, n = 0;
    char tag[160];
    for (k = GYCVD_PROTAN; k < GYCVD_COUNT; k++) {
        snprintf(tag, sizeof tag, "%s %s", label, gycvd_name[k]);
        for (i = 0; i < GYCVD_NPAIRS; i++) {
            double d = gycvd_pair_de(k, i, &m);
            if (m) { printf("FLAG %s pair: %s merge (delta E %.1f, under %.0f)\n", tag, gycvd_pairs[i].name, d, GYCVD_MERGE); n++; }
        }
        n += gycvd_rows(k, text_limit(), cvd_row_say, tag);
    }
    return n;
}
static int mode_cvd(int argc, char **argv) {
    int i, v, bad = 0;
    if (argc < 3) { fprintf(stderr, "usage: gystyler --cvd in.gys|ready ...\n"); return 2; }
    if (!gy_offscreen(64, 64)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    shot_mode = 1;
    for (i = 2; i < argc; i++) {
        if (!load_doc_arg(argv[i])) { printf("%s: not loaded: %s\n", argv[i], gy_last_error()); bad++; continue; }
        for (v = 0; v <= has_light; v++) {
            char lab[300];
            variant_edit(v);
            snprintf(lab, sizeof lab, "%s%s", argv[i], v ? " (light)" : "");
            printf("%s: %d colour-blind flag(s) (protan, deutan, tritan)\n", lab, cvd_report(lab));
        }
    }
    gy_shutdown();
    return bad ? 1 : 0;
}
/* --cvd-shot OUT.png W H style protan|deutan|tritan: the main page as that viewer sees it */
static int mode_cvd_shot(int argc, char **argv) {
    int w, h, k, ok;
    size_t i, n;
    uint32_t *px;
    if (argc != 7) { fprintf(stderr, "usage: gystyler --cvd-shot OUT.png W H style protan|deutan|tritan\n"); return 2; }
    for (k = GYCVD_PROTAN; k < GYCVD_COUNT && _stricmp(argv[6], gycvd_name[k]); k++) {}
    w = atoi(argv[3]); h = atoi(argv[4]);
    if (k >= GYCVD_COUNT || w < 200 || h < 200 || w > 8000 || h > 8000) { fprintf(stderr, "gystyler: bad --cvd-shot arguments\n"); return 2; }
    shot_mode = 1; shot_style = argv[5]; shot_light = NULL; cvd_view = k;
    if (!gyl_shot_frames(w, h, 1, shot_setup, shot_frame, NULL)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    if (!shot_ok) { fprintf(stderr, "gystyler: the style %s did not load\n", shot_style); gy_shutdown(); return 1; }
    n = (size_t)gy_width() * (size_t)gy_height();
    px = (uint32_t *)malloc(n * 4);
    if (!px) { gy_shutdown(); return 1; }
    for (i = 0; i < n; i++) px[i] = gycvd_sim(k, gy_pixels()[i] | 0xFF000000u);
    ok = gyl_write_png(argv[2], px, gy_width(), gy_height());
    free(px);
    gy_shutdown();
    return ok ? 0 : 1;
}
/* --diff A B: the keys whose values differ ("[section] key: old -> new"); exit 0 same, 1 differ, 2 a load failed */
typedef struct { char k[96], v[160]; } diff_kv;
static int diff_parse(const char *t, diff_kv *o, int cap) {
    char sec[48] = "";
    int n = 0;
    while (t && *t && n < cap) {
        const char *e = strchr(t, '\n'), *q;
        int len = e ? (int)(e - t) : (int)strlen(t);
        if (len && t[len - 1] == '\r') len--;
        if (len > 1 && t[0] == '[') { int l = len < 47 ? len : 47; memcpy(sec, t, (size_t)l); sec[l] = 0; }
        else if (len && t[0] != '#' && (q = strstr(t, " = ")) && q < t + len) {
            snprintf(o[n].k, sizeof o[n].k, "%s%s%.*s", sec, sec[0] ? " " : "", (int)(q - t), t);
            snprintf(o[n].v, sizeof o[n].v, "%.*s", (int)(t + len - q - 3), q + 3);
            n++;
        }
        t = e ? e + 1 : NULL;
    }
    return n;
}
static int diff_texts(const char *a, const char *b, int print) {
    static diff_kv A[1024], B[1024];
    int na = diff_parse(a, A, 1024), nb = diff_parse(b, B, 1024), i, j, d = 0;
    for (i = 0; i < na; i++) {
        for (j = 0; j < nb && strcmp(A[i].k, B[j].k); j++) {}
        if (j == nb) { d++; if (print) printf("%s: %s -> (unset)\n", A[i].k, A[i].v); }
        else if (strcmp(A[i].v, B[j].v)) { d++; if (print) printf("%s: %s -> %s\n", A[i].k, A[i].v, B[j].v); }
    }
    for (j = 0; j < nb; j++) {
        for (i = 0; i < na && strcmp(A[i].k, B[j].k); i++) {}
        if (i == na) { d++; if (print) printf("%s: (unset) -> %s\n", B[j].k, B[j].v); }
    }
    return d;
}
static int mode_diff(int argc, char **argv) {
    char *a, *b;
    int d;
    if (argc != 4) { fprintf(stderr, "usage: gystyler --diff A.gys B.gys\n"); return 2; }
    if (!gy_offscreen(64, 64)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 2; }
    shot_mode = 1;
    if (!load_doc_arg(argv[2])) { fprintf(stderr, "gystyler: %s: %s\n", argv[2], gy_last_error()); gy_shutdown(); return 2; }
    a = doc_text();
    if (!load_doc_arg(argv[3])) { fprintf(stderr, "gystyler: %s: %s\n", argv[3], gy_last_error()); free(a); gy_shutdown(); return 2; }
    b = doc_text();
    d = a && b ? diff_texts(a, b, 1) : -1;
    if (d == 0) printf("the same: no key differs\n"); else if (d > 0) printf("%d key(s) differ\n", d);
    free(a); free(b);
    gy_shutdown();
    return d == 0 ? 0 : d > 0 ? 1 : 2;
}
static int mode_resave(int argc, char **argv) {   /* --resave in.gys out.gys */
    int ok;
    if (argc != 4) { fprintf(stderr, "usage: gystyler --resave in.gys out.gys\n"); return 2; }
    if (!gy_offscreen(64, 64)) { fprintf(stderr, "gystyler: %s\n", gy_last_error()); return 1; }
    if (!gy_style_load(argv[2])) { fprintf(stderr, "gystyler: %s: %s\n", argv[2], gy_last_error()); gy_shutdown(); return 1; }
    ok = gy_style_save(argv[3]);
    if (!ok) fprintf(stderr, "gystyler: %s: %s\n", argv[3], gy_last_error());
    gy_shutdown();
    return ok ? 0 : 1;
}

/* --selftest: round trips, contrast, set and unset, undo all the way, the keys; off screen */
static int st_fails, st_count;
static void st_frames(int n) { int i; for (i = 0; i < n; i++) { gy_begin(); ui(); gy_end(); } }
static void st_check(int ok, const char *what) { st_count++; printf("%s selftest: %s\n", ok ? "PASS" : "FAIL", what); if (!ok) st_fails++; }
static void st_key(int key, int mods) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 1);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 1);
    gy_input_key(key, 1); st_frames(1); gy_input_key(key, 0);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 0);
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 0);
    st_frames(1);
}
static void st_tmp(const wchar_t *name, wchar_t *w, char *u) {   /* a scratch file in %TMP% (build.cmd: work\tmp) */
    DWORD n = GetTempPathW(MAX_PATH - 40, w);
    if (!n || n >= MAX_PATH - 40) wcscpy(w, L".\\");
    wcscat(w, name);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, u, MAX_PATH * 3, NULL, NULL);
}
static int st_same(const char *a) { char *t = style_text(); int r = t && a && !strcmp(t, a); free(t); return r; }
static int mode_selftest(void) {
    static const int lim_styles[4] = { GY_STYLE_LIGHT, GY_STYLE_CONTRAST, GY_STYLE_AMBER, GY_STYLE_PAPER };
    char what[200], id[48], *a, *b, *start, *last;
    int s, i, worst, miss, n0;
    uint32_t v;
    shot_mode = 1;
    if (!gy_offscreen(1280, 800)) { printf("FAIL selftest: no off-screen frame: %s\n", gy_last_error()); return 1; }
    gy_scale_mode(GY_SCALE_FIXED);
    gy_scale_set(1);
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    /* 1. every ready style: loaded, saved, loaded again: the same bytes (and its own built-in text) */
    for (s = 0; s < GY_STYLE_COUNT; s++) {
        int ok = gy_style_ready(s), same;
        a = style_text();
        same = a && (!strcmp(a, gy_style_ready_text(s)) || (s == GY_STYLE_AMBER && strstr(a, "font = Consolas, ")));
        b = NULL;
        if (a && gy_style_load_mem(a, -1)) b = style_text();
        snprintf(what, sizeof what, "%s: loads, saves as its own text, and load + save gives the same bytes", gy_style_ready_name(s));
        st_check(ok && same && b && !strcmp(a, b), what);
        free(a); free(b);
    }
    /* 2. the contrast gate: no miss in light, high contrast, amber and paper */
    for (i = 0; i < 4; i++) {
        double lim = lim_styles[i] == GY_STYLE_CONTRAST ? 7.0 : 4.5;
        gy_style_ready(lim_styles[i]);
        miss = gyc_check_all(lim, &worst);
        snprintf(what, sizeof what, "%s: 0 contrast misses at %.1f:1 (%d; the weakest: %s)", gy_style_ready_name(lim_styles[i]), lim, miss,
                 worst >= 0 ? gyc_rows[worst].name : "-");
        st_check(miss == 0, what);
        if (miss) for (s = 0; s < GYC_NROWS; s++) { gyc_result r = gyc_check(s, lim); if (r.limit > 0 && !r.pass) printf("    miss: %s %.2f:1 (needs %.1f)\n", gyc_rows[s].name, r.ratio, r.limit); }
    }
    st_check(text_limit() == 4.5, "the limit is 4.5:1 for Paper");
    gy_style_ready(GY_STYLE_CONTRAST);
    st_check(text_limit() == 7.0, "the limit is 7:1 for High contrast (by its name)");
    /* 3. set then unset a prop: the same text as before */
    gy_style_ready(GY_STYLE_LIGHT);
    a = style_text();
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), 0xFF336699u);
    b = style_text();
    st_check(a && b && strcmp(a, b) && gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), &v) && v == 0xFF336699u && strstr(b, "button.base.hot = #336699"),
             "a set prop is in the text and reads back");
    gy_style_unset(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT));
    st_check(st_same(a) && !gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), NULL), "unset gives the text before the set back");
    free(a); free(b);
    /* 4. undo all the way gives the start text back, redo all the way the last */
    gy_style_ready(GY_STYLE_PAPER);
    hist_start();
    st_frames(3);
    start = style_text();
    sel = GY_CTL_FIELD;
    prop_set(GY_CTL_FIELD, GY_PROP_BORDER(GY_STATE_HOT), 0xFF1E3478u, 0);
    prop_set(GY_CTL_FIELD, GY_PROP_RADIUS, 250, 0);
    n0 = hist_n;
    prop_set(GY_CTL_FIELD, GY_PROP_RADIUS, 300, 1000 + GY_CTL_FIELD * 32 + GY_PROP_RADIUS);   /* a drag: one step */
    prop_set(GY_CTL_FIELD, GY_PROP_RADIUS, 350, 1000 + GY_CTL_FIELD * 32 + GY_PROP_RADIUS);
    st_check(hist_n == n0 + 1 && hist_n == 4, "a drag of one prop is one undo step");
    { gy_theme t = *gy_theme_get(); t.accent = GY_RGB(0x2A, 0x50, 0x20); theme_put(&t, 0); }
    st_frames(2);
    act_rename("Paper, edited #2");
    { char n[64]; cur_name(n, (int)sizeof n); st_check(!strcmp(n, "Paper, edited 2"), "rename drops a # and keeps the rest"); }
    sel = GY_CTL_FIELD; fprop = GY_PROP_BORDER(GY_STATE_HOT);
    act_unset();
    st_check(!gy_style_get(GY_CTL_FIELD, GY_PROP_BORDER(GY_STATE_HOT), NULL), "Delete's action unsets the focused prop");
    act_ready(GY_STYLE_AMBER);
    st_frames(2);
    last = style_text();
    for (i = 0; i < 300 && hist_at > 0; i++) act_undo(0);
    st_check(st_same(start) && !unsaved, "undo all the way gives the start text back (and nothing unsaved)");
    for (i = 0; i < 300 && hist_at + 1 < hist_n; i++) act_undo(1);
    st_check(st_same(last) && unsaved, "redo all the way gives the last text back");
    free(start); free(last);
    /* 5. the keys */
    gy_style_ready(GY_STYLE_DARK);
    hist_start();
    st_frames(2);
    st_key('2', GY_MOD_CTRL);
    { char n[64]; cur_name(n, (int)sizeof n); st_check(!strcmp(n, "Light"), "Ctrl+2 starts from Light"); }
    st_key('Z', GY_MOD_CTRL);
    { char n[64]; cur_name(n, (int)sizeof n); st_check(!strcmp(n, "Dark"), "Ctrl+Z goes back to Dark"); }
    st_key('Y', GY_MOD_CTRL);
    { char n[64]; cur_name(n, (int)sizeof n); st_check(!strcmp(n, "Light"), "Ctrl+Y redoes it"); }
    sel = GY_CTL_BUTTON;
    st_key(GY_KEY_F5, 0);
    st_check(!show_all, "F5 hides the state colours");
    st_key(GY_KEY_F5, 0);
    st_key(GY_KEY_F6, 0); st_frames(2);
    st_check(mag_on, "F6 opens the magnifier");
    st_key(GY_KEY_F6, 0);
    /* 6. the C header */
    c_ident("High contrast", id, (int)sizeof id);
    st_check(!strcmp(id, "high_contrast"), "the export name: High contrast -> high_contrast");
    c_ident("3 -- ways!", id, (int)sizeof id);
    st_check(!strcmp(id, "s_3_ways"), "the export name: 3 -- ways! -> s_3_ways");
    gy_style_ready(GY_STYLE_AMBER);
    a = export_text();
    st_check(a && strstr(a, "static const char gy_style_amber_terminal[] =\n    \"gys 1\\n\"\n") && strstr(a, "\\n\";\n"), "the export is a C string of the style's text");
    free(a);
    /* 7. F7 / F8 step the controls; undo brings a step's file back; Start from leaves the file; viewing a control
          never sets a prop; two drags are two steps; a name can't end the export's comment */
    gy_style_ready(GY_STYLE_DARK);
    hist_start();
    st_frames(2);
    sel = GY_CTL_BUTTON;
    st_key(GY_KEY_F8, 0);
    { int next = sel; st_key(GY_KEY_F7, 0); st_check(next != GY_CTL_BUTTON && sel == GY_CTL_BUTTON, "F8 steps to the next control, F7 back"); }
    set_path(L"st_a.gys");
    hist_start();
    act_ready(GY_STYLE_LIGHT);
    st_check(!path_w[0], "Start from leaves the open file (Ctrl+S asks for a new one)");
    act_undo(0);
    st_check(!wcscmp(path_w, L"st_a.gys"), "undo brings the step's file back with its style");
    act_undo(1);
    st_check(!path_w[0], "redo takes it away again");
    gy_style_ready(GY_STYLE_DARK);
    { gy_theme t = *gy_theme_get(); t.radius = 1.5f; t.gap = 2.5f; t.inset = 2.5f; gy_theme_set(&t); }
    hist_start();
    for (i = 0; i < GY_CTL_COUNT; i++) { sel = i; st_frames(2); }
    sel = GY_CTL_BUTTON; st_frames(2);
    st_check(hist_n == 1 && !unsaved, "viewing every control with a theme radius and gap past the sliders sets nothing");
    gy_style_ready(GY_STYLE_DARK);
    hist_start();
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 300, 1000 + GY_CTL_BUTTON * 32 + GY_PROP_RADIUS);
    last_key = 0;                              /* what size_row does when a drag is let go */
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 400, 1000 + GY_CTL_BUTTON * 32 + GY_PROP_RADIUS);
    st_check(hist_n == 3, "two drags of one slider are two undo steps");
    set_path(L"st_a.gys");
    hist_start();
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 200, 0);
    set_path(L"st_b.gys"); hist_retarget(L"st_a.gys");   /* what Save As does after the save */
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 250, 0);
    act_undo(0); act_undo(0);
    st_check(!wcscmp(path_w, L"st_b.gys"), "after Save As, undo keeps the new file (Ctrl+S can't write the old one)");
    gy_style_ready(GY_STYLE_DARK);
    { gy_theme t = *gy_theme_get(); t.radius = 1.5f; gy_theme_set(&t); }
    hist_start();
    sel = GY_CTL_BUTTON; st_frames(2);
    {   uint32_t rv = 0;                       /* a 1.5 em theme radius: a prop holds at most 1 em (the library clamps it, like the slider) */
        prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 1500, 0);
        st_check(gy_style_get(GY_CTL_BUTTON, GY_PROP_RADIUS, &rv) && rv == 1000, "a radius past 1 em is stored as 1 em (the library's limit)");
        st_frames(3);
        st_check(gy_style_get(GY_CTL_BUTTON, GY_PROP_RADIUS, &rv) && rv == 1000 && hist_n == 2, "showing it doesn't change it");
    }
    gy_style_ready(GY_STYLE_DARK);
    hist_start();
    act_rename("A */ B /* C");
    a = export_text();
    { char *nl = a ? strchr(a, '\n') : NULL; if (nl) *nl = 0;   /* the comment's first line (the string below may hold the name as it is) */
      st_check(a && strstr(a, "\"A * / B / * C\", exported") && !strstr(a, "A */") && !strstr(a, "B /*"), "a */ or /* in the name can't end or open the export's comment"); }
    free(a);
    /* 8. round 3: a ? can't make a trigraph in the export; a failed Save As keeps the old file; the "*" compares
          against what is on disk for the step's own file */
    gy_style_ready(GY_STYLE_AMBER);
    hist_start();
    act_rename("Really?\?! Path?\?/");
    a = export_text();
    st_check(a && !strstr(a, "?\?") && strstr(a, "Really\\?\\?! Path\\?\\?/\\n"), "a ? in the name is written \\? in the export (no trigraph, the font line stays)");
    free(a);
    gy_style_ready(GY_STYLE_DARK);
    set_path(L"st_a.gys");
    hist_start();
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 200, 0);
    st_dialog = L"st_no_such_folder\\st_b.gys";
    act_save(1);
    st_dialog = NULL;
    {   int all_a = 1;
        for (i = 0; i < hist_n; i++) if (!hist_path[i] || wcscmp(hist_path[i], L"st_a.gys")) all_a = 0;
        st_check(!wcscmp(path_w, L"st_a.gys") && all_a, "a failed Save As keeps the old file (and every step's file)"); }
    gy_style_ready(GY_STYLE_DARK);
    set_path(L"st_a.gys");
    hist_start();                              /* A is open: T0 */
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 200, 0);   /* T1 */
    a = style_text();
    prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 300, 0);   /* T2 */
    if (a && gy_style_load_mem(a, -1)) opened(L"st_b.gys");   /* B holds T1 */
    act_undo(0); act_undo(0);
    st_check(!wcscmp(path_w, L"st_a.gys") && st_same(a) && unsaved, "after opening a second file, undo to the first file's edit shows it unsaved");
    act_undo(1); act_undo(1);
    st_check(!wcscmp(path_w, L"st_b.gys") && st_same(a) && !unsaved, "and redo to the second file's own text shows it saved");
    free(a);
    {   wchar_t wp[MAX_PATH + 32];             /* --shot and --sheet: a PNG under a name that is not ASCII (UTF-8 in) */
        char up[MAX_PATH * 3 + 64];
        static const uint32_t px[4] = { 0xFF000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u };
        FILE *f;
        DWORD n = GetTempPathW(MAX_PATH, wp);
        int ok = n > 0 && n < MAX_PATH;
        if (ok) { wcscat(wp, L"gys_t\u00EBst_\u0436.png"); DeleteFileW(wp); }
        ok = ok && WideCharToMultiByte(CP_UTF8, 0, wp, -1, up, (int)sizeof up, NULL, NULL) && gyl_write_png(up, px, 2, 2);
        f = ok ? _wfopen(wp, L"rb") : NULL;
        st_check(f != NULL, "a picture path that is not ASCII gets the right file name");
        if (f) { fclose(f); DeleteFileW(wp); }
    }
    /* 9. a dropped .gys opens; anything else is refused and changes nothing; a cancelled dialog does nothing */
    {   wchar_t wp[MAX_PATH];
        char up[MAX_PATH * 3], n[64];
        st_tmp(L"gys_drop.gys", wp, up);
        gy_style_ready(GY_STYLE_AMBER);
        gy_style_save(up);
        gy_style_ready(GY_STYLE_DARK);
        hist_start();
        st_check(on_drop(up) && (cur_name(n, (int)sizeof n), !strcmp(n, "Amber terminal")) && !wcscmp(path_w, wp) && !unsaved,
                 "a dropped .gys opens: its style, its file, nothing unsaved");
        a = style_text();
        st_check(!on_drop("st_picture.png") && !on_drop("") && st_same(a), "a dropped file that is not a .gys changes nothing");
        st_dialog = NULL; act_open();
        st_check(st_same(a) && !wcscmp(path_w, wp), "a cancelled Open changes nothing");
        free(a);
        DeleteFileW(wp);
    }
    /* 10. the light variant: made from Light in one step, edited on its own, saved beside the style, opened with it
           (from either file), exported as a second string, and System follows Windows' mode */
    {   wchar_t wp[MAX_PATH], lp[MAX_PATH];
        char up[MAX_PATH * 3], n[64], *dark0, *light1, *h;
        FILE *f;
        st_tmp(L"gys_pair.gys", wp, up);
        light_path(wp, lp);
        DeleteFileW(wp); DeleteFileW(lp);
        gy_style_ready(GY_STYLE_PAPER);
        doc_single();
        path_w[0] = 0; path_u[0] = 0;
        hist_start();
        dark0 = style_text();
        n0 = hist_n;
        act_view(GY_THEME_LIGHT);
        cur_name(n, (int)sizeof n);
        st_check(has_light && act == 1 && hist_n == n0 + 1 && !strcmp(n, "Paper light"), "Light makes a light variant from Light, named after the style: one step");
        st_check(gy_theme_get()->bg != 0 && gyc_check_all(4.5, NULL) == 0, "the new light variant passes the contrast gate");
        prop_set(GY_CTL_BUTTON, GY_PROP_RADIUS, 150, 0);
        light1 = style_text();
        act_view(GY_THEME_DARK);
        st_check(act == 0 && st_same(dark0) && !gy_style_get(GY_CTL_BUTTON, GY_PROP_RADIUS, NULL), "an edit of the light variant leaves the dark style alone");
        n0 = hist_n;
        act_view(GY_THEME_LIGHT); act_view(GY_THEME_DARK);
        st_check(hist_n == n0, "moving between the variants is no undo step");
        st_dialog = wp; act_save(1); st_dialog = NULL;
        st_check(file_there(wp) && file_there(lp) && !unsaved, "Save As writes the style and NAME.light.gys beside it");
        f = _wfopen(lp, L"rb");
        {   char buf[65536]; size_t got = f ? fread(buf, 1, sizeof buf - 1, f) : 0; buf[got] = 0; if (f) fclose(f);
            st_check(light1 && !strcmp(buf, light1), "the light file holds the light variant's text, byte for byte"); }
        gy_style_ready(GY_STYLE_DARK); doc_single(); hist_start();
        st_check(load_path(wp) && has_light && act == 0 && st_same(dark0), "opening the style brings its light variant along");
        st_check(load_path(lp) && has_light && act == 1 && st_same(light1) && !wcscmp(path_w, wp) && !unsaved,
                 "opening NAME.light.gys opens the pair, showing the light one, under the style's file");
        hist_start();                          /* the pair is the first step (as main does for a file on the command line) */
        h = export_text();
        st_check(h && strstr(h, "static const char gy_style_paper[] =") && strstr(h, "static const char gy_style_paper_light[] =")
                 && strstr(h, "gy_theme_mode(GY_THEME_SYSTEM) ? gy_style_paper_light : gy_style_paper"), "the export holds both, and says how to pick");
        free(h);
        st_sys = 0; act_view(GY_THEME_SYSTEM);
        st_check(act == 0, "System with Windows dark shows the dark style");
        st_sys = 1; st_frames(1);
        st_check(act == 1 && st_same(light1), "and Windows going light switches the page to the light variant");
        st_sys = -1; view_mode = GY_THEME_DARK;
        act_drop_light();
        st_check(!has_light && act == 0 && st_same(dark0) && unsaved, "dropping the light variant is one step (shown unsaved)");
        act_undo(0);
        st_check(has_light && !unsaved, "and undo brings it back");
        for (i = 0; i < 300 && hist_at > 0; i++) act_undo(0);
        st_check(has_light, "undo never loses the variant of the file's first step");
        act_new();
        st_check(!has_light && act == 0, "a new style has no light variant");
        free(dark0); free(light1);
        DeleteFileW(wp); DeleteFileW(lp);
    }
    /* 11. contrast fixes: the nearest lightness that passes, on the control's own prop, hue kept, one undo step;
           a red front is fixed as a grey; Fix all leaves no miss that has a fix, and suggests no red or teal */
    {   int bt = -1, dt = -1;
        uint32_t got = 0;
        double h0, s0, l0, h1, s1, l1;
        for (i = 0; i < GYC_NROWS; i++) { if (!strcmp(gyc_rows[i].name, "button text")) bt = i; if (!strcmp(gyc_rows[i].name, "dim text on panel")) dt = i; }
        gy_style_ready(GY_STYLE_LIGHT); doc_single(); hist_start();
        prop_set(GY_CTL_BUTTON, GY_PROP_TEXT(GY_STATE_NORMAL), 0xFF9AA6C0u, 0);   /* a pale blue on a pale button */
        n0 = hist_n;
        st_check(bt >= 0 && !gyc_check(bt, 4.5).pass, "a pale button text misses");
        ct_pick = bt; act_fix(fix_pick()); ct_pick = -1;
        gy_style_get(GY_CTL_BUTTON, GY_PROP_TEXT(GY_STATE_NORMAL), &got);
        gyc_hsl(0xFF9AA6C0u, &h0, &s0, &l0); gyc_hsl(got, &h1, &s1, &l1);
        st_check(gyc_check(bt, 4.5).pass && hist_n == n0 + 1 && fabs(h1 - h0) < 6 && l1 < l0, "Ctrl+F's fix passes, keeps the hue (darker on a light ground), one step");
        st_check(gyc_check(bt, 4.5).ratio < 5.2, "and it is the nearest that passes (not plain black)");
        act_undo(0);
        st_check(!gyc_check(bt, 4.5).pass, "undo takes the fix back");
        prop_set(GY_CTL_BUTTON, GY_PROP_TEXT(GY_STATE_NORMAL), 0xFFE08080u, 0);   /* a red: the house rule says no */
        act_fix(bt);
        gy_style_get(GY_CTL_BUTTON, GY_PROP_TEXT(GY_STATE_NORMAL), &got);
        gyc_hsl(got, &h1, &s1, &l1);
        st_check(gyc_check(bt, 4.5).pass && s1 < 0.02, "a red front is fixed as a grey");
        gy_style_ready(GY_STYLE_LIGHT); doc_single(); hist_start();
        { gy_theme t = *gy_theme_get(); t.text_dim = GY_RGB(0xC8, 0xC8, 0xB0); gy_theme_set(&t); }
        st_check(dt >= 0 && !gyc_check(dt, 4.5).pass, "a pale theme text_dim misses");
        act_fix(dt);
        st_check(gyc_check(dt, 4.5).pass && !gy_style_get(GY_CTL_DEFAULT, GY_PROP_TEXT(GY_STATE_NORMAL), NULL), "a theme pair is fixed on the theme field");
        gy_style_ready(GY_STYLE_DARK); doc_single(); hist_start();
        { gy_theme t = *gy_theme_get(); t.text = GY_RGB(0x60, 0x60, 0x70); t.border = GY_RGB(0x30, 0x30, 0x34); gy_theme_set(&t); }
        miss = gyc_check_all(4.5, NULL);
        {   gy_theme before = *gy_theme_get();
            int left = 0, house = 1, c2, p2;
            gy_color c;
            act_fix_all();
            for (i = 0; i < GYC_NROWS; i++) if (gyc_fix(i, 4.5, &c)) left++;
            for (i = 0; i < GY_COL_COUNT; i++) if (theme_col(i) != (&before.bg)[i] && !gyc_house_ok(theme_col(i))) house = 0;
            for (c2 = 0; c2 < GY_CTL_COUNT; c2++) for (p2 = 0; p2 < GY_PROP_BORDER_W; p2++) if (gy_style_get(c2, p2, &v) && !gyc_house_ok(v)) house = 0;
            snprintf(what, sizeof what, "Fix all: %d miss(es) before, %d after, none left with a fix, no red or teal made", miss, gyc_check_all(4.5, NULL));
            st_check(miss > 0 && left == 0 && house && gyc_check_all(4.5, NULL) < miss, what);
        }
        st_frames(2);                          /* the fix strip draws with a miss and with none */
        gy_style_ready(GY_STYLE_LIGHT); doc_single(); hist_start(); st_frames(2);
        st_check(1, "the fix strip draws with misses and without");
    }
    /* 12. the page: the docks are docks (the live page is right of the left one), the gallery and the theme page
           draw at every density and set nothing, a theme size slider's drag is one step, the tool bar acts */
    {   gy_theme t;
        gy_style_ready(GY_STYLE_DARK); doc_single(); path_w[0] = 0; path_u[0] = 0; hist_start();
        st_frames(3);
        snprintf(what, sizeof what, "the live page sits between the docks (x %.0f, w %.0f of 1280)", live_r.x, live_r.w);
        st_check(live_r.x > 150 && live_r.x + live_r.w < 1100 && live_r.y > 40, what);
        for (density = 0; density < 3; density++) { sel = THEME_SEL; st_frames(2); sel = GY_CTL_BUTTON; st_frames(2); }
        density = 1;
        st_check(hist_n == 1 && !unsaved && gal_img, "the gallery (every density) and the theme page set nothing; the image is made");
        t = *gy_theme_get(); t.row_h = 2.2f; theme_put(&t, 6002);
        t.row_h = 2.4f; theme_put(&t, 6002);
        st_check(hist_n == 2 && fabsf(gy_theme_get()->row_h - 2.4f) < 1e-6f, "a drag of a theme size is one undo step, and it is live");
        act_undo(0);
        st_check(hist_n == 2 && hist_at == 0 && fabsf(gy_theme_get()->row_h - t.row_h) > 0.1f, "and undo takes it back");
        {   char g[8];
            st_check(!strcmp(glyph_label(0, "Save", g, (int)sizeof g), "Save"), "a label without a glyph is the word alone");
        }
    }
    /* 13. (1.0) the new gallery rows, the colour-blind simulation and --diff */
    {   uint32_t g = 0xFF00FF00u, r = 0xFFFF00FFu;
        int k, ok = 1, m;
        char *x, *y;
        st_check(gycvd_sim(GYCVD_NONE, 0xFF123456u) == 0xFF123456u && gycvd_sim(GYCVD_PROTAN, 0xFFFFFFFFu) == 0xFFFFFFFFu
                 && gycvd_sim(GYCVD_DEUTAN, 0xFF000000u) == 0xFF000000u, "cvd: none is identity; white and black stay");
        for (k = GYCVD_PROTAN; k < GYCVD_COUNT; k++) { uint32_t q = gycvd_sim(k, 0xFF808080u); ok &= (q >> 16 & 255) - 128u + 2u <= 4u && (q >> 8 & 255) - 128u + 2u <= 4u; }
        st_check(ok, "cvd: a grey stays grey under each simulation");
        st_check(gycvd_de(gycvd_sim(GYCVD_DEUTAN, 0xFFCC3333u), gycvd_sim(GYCVD_DEUTAN, 0xFF669933u)) < gycvd_de(0xFFCC3333u, 0xFF669933u) / 2,
                 "cvd: red and green come close for a deutan viewer");
        (void)g; (void)r;
        gy_style_ready(GY_STYLE_DARK); doc_single(); hist_start();
        for (cvd_view = 0; cvd_view < GYCVD_COUNT; cvd_view++) st_frames(2);
        cvd_view = 0;
        st_check(hist_n == 1 && !unsaved, "the 0.10 rows and the colour-blind preview draw and set nothing");
        {   gy_theme t = *gy_theme_get();
            t.good = 0xFFCC4444u; t.bad = 0xFF44AA44u;      /* a style test only: never shown */
            gy_theme_set(&t);
            gycvd_pair_de(GYCVD_DEUTAN, 0, &m);
            st_check(m && gycvd_flags(GYCVD_DEUTAN, text_limit()) > 0, "cvd: a good / bad pair by hue alone is flagged for deutan");
            gy_style_ready(GY_STYLE_DARK); doc_single();
        }
        x = doc_text();
        st_check(x && diff_texts(x, x, 0) == 0, "--diff: a style against itself: no key differs");
        gy_style_ready(GY_STYLE_LIGHT); doc_single();
        y = doc_text();
        st_check(x && y && diff_texts(x, y, 0) > 3, "--diff: dark against light: keys differ");
        st_check(diff_texts("[a]\nk = 1\nj = 2\n", "[a]\nk = 3\n", 0) == 2, "--diff: a changed key and a dropped key");
        free(x); free(y);
        gy_style_ready(GY_STYLE_DARK); doc_single(); hist_start();
    }
    path_w[0] = 0; path_u[0] = 0;
    gy_shutdown();
    printf("gystyler selftest: %d of %d checks failed\n", st_fails, st_count);
    return st_fails ? 1 : 0;
}

int main(int argc, char **argv) {
    {   char **u = gyl_utf8_argv(&argc);       /* UTF-8 (gyl_shot.h): the library's file calls and gyl_write_png take it */
        if (u) argv = u;
    }
    if (argc >= 2 && !strcmp(argv[1], "--shot")) return mode_shot(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--sheet")) return mode_sheet(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--resave")) return mode_resave(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--header")) return mode_header(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--check")) return mode_check(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--cvd")) return mode_cvd(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--cvd-shot")) return mode_cvd_shot(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--diff")) return mode_diff(argc, argv);
    if (argc == 2 && !strcmp(argv[1], "--selftest")) return mode_selftest();
    if (argc > 2 || (argc == 2 && argv[1][0] == '-')) {
        fprintf(stderr, "usage: gystyler [file.gys] | --shot OUT.png W H [style] | --sheet OUT.png style | --resave in.gys out.gys\n"
                        "                | --header in.gys out.h | --check style... | --selftest\n"
                        "                | --cvd style... | --cvd-shot OUT.png W H style protan|deutan|tritan | --diff A.gys B.gys\n");
        return 2;
    }
    if (!gy_open(&(gy_desc){ .title = "gystyler", .w = 1200, .h = 820, .min_w = 900, .min_h = 560 })) return 1;
    gy_style_ready(GY_STYLE_DARK);
    hist_start();
    say("Ready: pick a control on the left (or click it on the page); F1 lists the keys");
    if (argc == 2) { wchar_t w[MAX_PATH]; if (warg(1, w, MAX_PATH) && load_path(w)) hist_start(); }   /* the file is the first step */
    for (;;) {
        if (!gy_frame()) {
            if (unsaved && !quit_now && gy__c.hwnd) {   /* the window's close: ask first */
                gy__c.closed = 0;
                ask_close = 1;
                gy_animate(1);
                continue;
            }
            break;
        }
        ui();
        if (quit_now) { gy_end(); break; }
    }
    gy_shutdown();
    return 0;
}
