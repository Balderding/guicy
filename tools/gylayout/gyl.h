/* gyl.h - gylayout's layout model: the .gyl reader and writer, the checks, the C generator, and the
   runner that makes the same GUICy calls the generated C makes (so the tool's picture and the
   generated program's picture are the same bytes). Included once, by gylayout.c, after guicy.h.
   The file format is described in docs/gyl-format.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define GL_MAXN   512          /* nodes in one layout */
#define GL_ID     24           /* an id: 1..23 bytes of a C name */
#define GL_STR    128          /* a string: 0..127 bytes of UTF-8 */
#define GL_DEPTH  12           /* nesting levels */
#define GL_NUMS   4            /* numbers a node keeps */
#define GL_MAXV   16000000     /* the largest number, in thousandths (16000) */
#define GL_LIST   16           /* entries in a widths or items list */
#define GL_FILE   (1 << 20)    /* the largest .gyl file */
#define GL_LINE   2048         /* the longest line */
#define GL_TABOF  39           /* a tile's tab_of: GUICy keeps 39 bytes of it (a tile's label may be 63) */

enum { GK_ROW, GK_ITEMS, GK_SPLIT, GK_SPLITN, GK_PANE, GK_DOCK, GK_PANEL, GK_SCROLL, GK_TREE, GK_TILE,
       GK_TABLE, GK_COL, GK_TEXT, GK_WRAP, GK_SECTION, GK_BUTTON, GK_ACCENT, GK_TOGGLE, GK_SWITCH,
       GK_CHECK, GK_RADIO, GK_CHIPS, GK_SLIDER, GK_NUMBER, GK_PROGRESS, GK_COMBO, GK_FIELD, GK_LINK,
       GK_SPACER, GK_ICON, GK_IMAGE,
       /* 0.10 widgets (x2): new kinds only, appended, so every older file reads the same */
       GK_SPINNER, GK_SKELETON, GK_TOAST, GK_CONNECT, GK_HEADER, GK_LISTKEY,
       /* the hook for later widgets (log, palette, chart, tree view, ...): add the kind here, its name in
          gl_kind_name, its keys in gl_kind_props, a line in gl_is_container if it holds children, a case in
          gl_run_node1 (the runner) and gl_gen_node1 (the C), its fields in gl_fields, and a palette entry */
       GK_COUNT };
static const char *const gl_kind_name[GK_COUNT] = {
    "row", "items", "split", "splitn", "pane", "dock", "panel", "scroll", "tree", "tile",
    "table", "col", "text", "wrap", "section", "button", "accent", "toggle", "switch",
    "check", "radio", "chips", "slider", "number", "progress", "combo", "field", "link", "spacer", "icon", "image",
    "spinner", "skeleton", "toast", "connect", "header", "listkey" };
/* a kind that holds other nodes (the rest are widgets, which hold nothing) */
static int gl_is_container(int k) { return k < GK_TEXT || k == GK_HEADER || k == GK_LISTKEY; }
static int gl_is_widget(int k) { return !gl_is_container(k); }
/* a widget that takes exactly one cell of an items row */
static int gl_is_cell(int k) { return gl_is_widget(k) && k != GK_SECTION && k != GK_CHIPS; }

/* one node. Numbers are kept in thousandths: the file writes at most 3 decimals, and
   (float)n / 1000.0f is the same float the C compiler makes of the written literal */
typedef struct gl_node {
    int kind, depth;
    char id[GL_ID];
    char str[4][GL_STR];       /* 0 label, 1 the second string (items, widths, hint, group, tab_of), 2 text, 3 tip */
    int n[GL_NUMS];            /* the kind's numbers */
    int e, flags, dis;         /* the kind's choice (dir, side, align), its flag bits, disabled */
    int cu, cv, cmin, cmax, cfold;   /* its cell in an items row or its pane in an N-way split */
    int sz[GY_SIZE_COUNT];     /* gy_push_size for it and what it holds, in thousandths of an em; GL_THEME: the theme's */
} gl_node;
#define GL_THEME (-1000)        /* a size key's default (-1): no gy_push_size, the theme's own size */
typedef struct gl_doc {
    char name[GL_ID];          /* the generated names' prefix: <name>_state, <name>_setup, <name>_frame */
    int w, h;                  /* the app's size, DIPs */
    int theme;                 /* GY_THEME_DARK (not written), _LIGHT or _SYSTEM: gy_theme_mode in <name>_setup */
    int count;
    gl_node node[GL_MAXN];     /* in pre-order; depth 0 is the window's root */
} gl_doc;

/* --- properties ---------------------------------------------------------------------------------- */
enum { P_STR, P_NUM, P_INT, P_BOOL, P_ENUM, P_FLAGS };
typedef struct gl_prop {
    const char *key;
    int type, slot, dip;       /* slot: str[] or n[] index; dip: a size in DIPs (snapped) */
    int lo, hi;                /* numbers: the range in thousandths; strings: the longest */
    const char *names;         /* ENUM and FLAGS: "a\0b\0" (bit i or value i) */
} gl_prop;
#define PS(k, s, max)    { k, P_STR, s, 0, 0, max, NULL }
#define PN(k, s, d, l, h) { k, P_NUM, s, d, l, h, NULL }
#define PI(k, s, d, l, h) { k, P_INT, s, d, (l) * 1000, (h) * 1000, NULL }
#define PB(k, s)         { k, P_BOOL, s, 0, 0, 1000, NULL }
#define PE(k, names)     { k, P_ENUM, 0, 0, 0, 0, names }
#define PF(names)        { "flags", P_FLAGS, 0, 0, 0, 0, names }
#define PEND             { NULL, 0, 0, 0, 0, 0, NULL }
#define LBL PS("label", 0, 127)
static const gl_prop gl_p_row[] = { PS("widths", 1, 127), PEND };
static const gl_prop gl_p_items[] = { PE("align", "left\0centre\0right\0"), PEND };
static const gl_prop gl_p_split[] = { PE("dir", "h\0v\0"), PN("def", 0, 1, 0, GL_MAXV), PF("lock\0"), PEND };
static const gl_prop gl_p_splitn[] = { PE("dir", "h\0v\0"), PF("lock\0"), PEND };
static const gl_prop gl_p_none[] = { PEND };
static const gl_prop gl_p_dock[] = { PE("side", "left\0right\0top\0bottom\0"), PN("def", 0, 1, 0, GL_MAXV), PF("lock\0fixed\0"), PEND };
static const gl_prop gl_p_scroll[] = { PI("h", 0, 1, 0, 16000), PEND };
static const gl_prop gl_p_label[] = { LBL, PEND };
static const gl_prop gl_p_tile[] = { PS("label", 0, 63), PE("side", "none\0left\0right\0top\0bottom\0"), PN("w", 0, 1, 0, GL_MAXV),
                                     PN("h", 1, 1, 0, GL_MAXV), PS("tab_of", 1, GL_TABOF), PF("move\0size\0close\0float\0tabs\0split\0"), PEND };
static const gl_prop gl_p_table[] = { PN("h", 0, 1, 0, GL_MAXV), PI("rows", 1, 0, 0, 100000), PI("frozen", 2, 0, 0, 64),
                                      PF("multi\0stripes\0lock\0noheader\0"), PEND };
static const gl_prop gl_p_col[] = { LBL, PN("w", 0, 1, 1000, GL_MAXV), PN("min", 1, 1, 0, GL_MAXV), PF("sort\0lock\0right\0stretch\0"), PEND };
static const gl_prop gl_p_on[] = { LBL, PB("on", 0), PEND };
/* a glyph: the code point as 1..6 hex digits ("E721"); on a button it goes before the label */
static const gl_prop gl_p_glyph_btn[] = { LBL, PS("glyph", 1, 6), PEND };
static const gl_prop gl_p_toggle[] = { LBL, PB("on", 0), PS("glyph", 1, 6), PEND };
static const gl_prop gl_p_icon[] = { PS("glyph", 1, 6), PEND };
static const gl_prop gl_p_image[] = { PS("path", 2, 127), PI("w", 0, 1, 1, 4096), PI("h", 1, 1, 1, 4096), PEND };
static const gl_prop gl_p_radio[] = { LBL, PS("group", 1, GL_ID - 1), PI("value", 0, 0, 0, 1000), PB("chosen", 1), PEND };
static const gl_prop gl_p_chips[] = { PS("items", 1, 127), PI("sel", 0, 0, 0, GL_LIST - 1), PEND };
static const gl_prop gl_p_slider[] = { LBL, PN("value", 0, 0, -GL_MAXV, GL_MAXV), PN("lo", 1, 0, -GL_MAXV, GL_MAXV), PN("hi", 2, 0, -GL_MAXV, GL_MAXV), PEND };
static const gl_prop gl_p_number[] = { LBL, PN("value", 0, 0, -GL_MAXV, GL_MAXV), PN("step", 1, 0, 0, GL_MAXV),
                                       PN("lo", 2, 0, -GL_MAXV, GL_MAXV), PN("hi", 3, 0, -GL_MAXV, GL_MAXV), PEND };
static const gl_prop gl_p_progress[] = { PN("value", 0, 0, 0, 1000), PEND };
static const gl_prop gl_p_combo[] = { LBL, PS("items", 1, 127), PI("sel", 0, 0, 0, GL_LIST - 1), PEND };
static const gl_prop gl_p_field[] = { LBL, PS("hint", 1, 127), PS("text", 2, 127), PI("cap", 0, 0, 2, 1024),
                                      PF("password\0number\0integer\0search\0readonly\0"), PEND };
/* 0.10 kinds. spinner: gy_spinner(label). skeleton: gy_skeleton(w, h) (0: the cell's width, the row's height).
   toast: a button that calls gy_toast(text, ms) when clicked (ms 0: 4000). connect: a box w x h DIPs drawn at
   gy_connect(label, its cell): the same label in another place flies there. header: gy_header(label), holding
   its children while open. listkey: gy_list_key(key) holding one row's children; the last of a run of
   listkey siblings ends it with gy_list_key_end */
static const gl_prop gl_p_skeleton[] = { PN("w", 0, 1, 0, GL_MAXV), PN("h", 1, 1, 0, GL_MAXV), PEND };
static const gl_prop gl_p_toast[] = { LBL, PS("text", 2, 126), PI("ms", 0, 0, 0, 60000), PEND };
static const gl_prop gl_p_connect[] = { LBL, PN("w", 0, 1, 0, GL_MAXV), PN("h", 1, 1, 0, GL_MAXV), PEND };
static const gl_prop gl_p_listkey[] = { PI("key", 0, 0, 0, 1000000), PEND };
static const gl_prop *const gl_kind_props[GK_COUNT] = {
    gl_p_row, gl_p_items, gl_p_split, gl_p_splitn, gl_p_none, gl_p_dock, gl_p_none, gl_p_scroll, gl_p_label, gl_p_tile,
    gl_p_table, gl_p_col, gl_p_label, gl_p_label, gl_p_label, gl_p_glyph_btn, gl_p_glyph_btn, gl_p_toggle, gl_p_on,
    gl_p_on, gl_p_radio, gl_p_chips, gl_p_slider, gl_p_number, gl_p_progress, gl_p_combo, gl_p_field, gl_p_glyph_btn,
    gl_p_none, gl_p_icon, gl_p_image,
    gl_p_label, gl_p_skeleton, gl_p_toast, gl_p_connect, gl_p_label, gl_p_listkey };
/* the cell of a child of an items row (fold) or a pane of an N-way split (lock) */
static const gl_prop gl_p_cell[] = { { "cell", P_ENUM, 0, 0, 0, 0, "px\0pct\0stretch\0auto\0" }, PN("size", 0, 0, 0, GL_MAXV),
                                     PN("min", 1, 1, 0, GL_MAXV), PN("max", 2, 1, 0, GL_MAXV), PI("fold", 3, 0, 0, 255), PEND };
static const gl_prop gl_p_pane[] = { { "cell", P_ENUM, 0, 0, 0, 0, "px\0pct\0stretch\0auto\0" }, PN("size", 0, 0, 0, GL_MAXV),
                                     PN("min", 1, 1, 0, GL_MAXV), PN("max", 2, 1, 0, GL_MAXV), PB("lock", 3), PEND };
static const gl_prop gl_p_widget[] = { PB("disabled", 0), PS("tip", 3, 127), PEND };
/* the theme sizes pushed for a node and what it holds (gy_push_size), in em; -1 (the default): the theme's */
static const gl_prop gl_p_size[] = { PN("pad", GY_SIZE_PAD, 0, GL_THEME, 64000), PN("gap", GY_SIZE_GAP, 0, GL_THEME, 64000),
                                     PN("row_h", GY_SIZE_ROW_H, 0, GL_THEME, 64000), PN("radius", GY_SIZE_RADIUS, 0, GL_THEME, 64000), PEND };
static const char *const gl_theme_names = "dark\0light\0system\0";

/* the i-th "\0"-separated name, or NULL */
static const char *gl_name_at(const char *names, int i) {
    while (*names) { if (!i--) return names; names += strlen(names) + 1; }
    return NULL;
}
static int gl_name_find(const char *names, const char *s, size_t len) {
    int i = 0;
    while (*names) { if (strlen(names) == len && !memcmp(names, s, len)) return i; names += strlen(names) + 1; i++; }
    return -1;
}

/* where a property lives in a node; group 0 the kind's, 1 the cell's, 2 the widget's, 3 the sizes */
static int *gl_num_slot(gl_node *n, const gl_prop *p, int group) {
    if (group == 3) return &n->sz[p->slot];
    if (group == 1) { int *c[4] = { &n->cv, &n->cmin, &n->cmax, &n->cfold }; return p->type == P_ENUM ? &n->cu : c[p->slot]; }
    if (group == 2) return &n->dis;
    if (p->type == P_ENUM) return &n->e;
    if (p->type == P_FLAGS) return &n->flags;
    return &n->n[p->slot];
}

/* the defaults: a property is written only when it differs from these */
static void gl_defaults(gl_node *n, int kind) {
    int k;
    memset(n, 0, sizeof *n);
    n->kind = kind;
    for (k = 0; k < GY_SIZE_COUNT; k++) n->sz[k] = GL_THEME;
    n->cu = 2; n->cv = 1000;   /* stretch, weight 1 */
    switch (kind) {
    case GK_SPLIT: n->n[0] = 200000; break;
    case GK_DOCK: n->e = 2; break;   /* top */
    case GK_TABLE: n->n[1] = 20000; break;
    case GK_COL: n->n[0] = 120000; break;
    case GK_SLIDER: n->n[0] = 500; n->n[2] = 1000; break;
    case GK_NUMBER: n->n[0] = 10000; n->n[1] = 1000; n->n[3] = 100000; break;
    case GK_PROGRESS: n->n[0] = 500; break;
    case GK_FIELD: n->n[0] = 64000; break;
    case GK_ICON: strcpy(n->str[1], "E721"); break;   /* Search */
    case GK_IMAGE: n->n[0] = n->n[1] = 64000; break;
    case GK_CONNECT: n->n[0] = 64000; n->n[1] = 24000; break;
    default: break;
    }
}
/* a glyph key's code point: 1..6 hex digits, U+0020..U+10FFFF and not a surrogate; 0 when it is not one ("" too) */
static unsigned gl_glyph(const char *s) {
    unsigned v = 0;
    int i;
    for (i = 0; s[i]; i++) {
        char c = s[i];
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0 || i >= 6) return 0;
        v = v * 16 + (unsigned)d;
    }
    return v >= 0x20 && v <= 0x10FFFF && (v < 0xD800 || v > 0xDFFF) ? v : 0;
}
static int gl_has_glyph(int k) { return k == GK_BUTTON || k == GK_ACCENT || k == GK_TOGGLE || k == GK_LINK || k == GK_ICON; }
/* a widget's label as GUICy gets it: the glyph (UTF-8) and a space before the label, when it has one */
static const char *gl_label(const gl_node *n, char *out) {
    unsigned cp;
    int k = 0;
    if (n->kind == GK_ICON || !gl_has_glyph(n->kind) || !(cp = gl_glyph(n->str[1]))) return n->str[0];
    if (cp < 0x80) out[k++] = (char)cp;
    else if (cp < 0x800) { out[k++] = (char)(0xC0 | cp >> 6); out[k++] = (char)(0x80 | (cp & 63)); }
    else if (cp < 0x10000) { out[k++] = (char)(0xE0 | cp >> 12); out[k++] = (char)(0x80 | (cp >> 6 & 63)); out[k++] = (char)(0x80 | (cp & 63)); }
    else { out[k++] = (char)(0xF0 | cp >> 18); out[k++] = (char)(0x80 | (cp >> 12 & 63)); out[k++] = (char)(0x80 | (cp >> 6 & 63)); out[k++] = (char)(0x80 | (cp & 63)); }
    if (n->str[0][0] && strncmp(n->str[0], "##", 2)) out[k++] = ' ';
    strcpy(out + k, n->str[0]);
    return out;
}
static float gl_f(int milli) { return (float)milli / 1000.0f; }

/* --- a growing string ---------------------------------------------------------------------------- */
typedef struct gl_sb { char *p; size_t n, cap; int bad; } gl_sb;
static void sb_put(gl_sb *b, const char *s, size_t len) {
    if (b->bad) return;
    if (b->n + len + 1 > b->cap) {
        size_t c = b->cap ? b->cap : 4096;
        char *q;
        while (c < b->n + len + 1) c *= 2;
        if (!(q = (char *)realloc(b->p, c))) { b->bad = 1; return; }
        b->p = q; b->cap = c;
    }
    memcpy(b->p + b->n, s, len); b->n += len; b->p[b->n] = 0;
}
static void sb_puts(gl_sb *b, const char *s) { sb_put(b, s, strlen(s)); }
static void sb_printf(gl_sb *b, const char *fmt, ...) {
    char t[1024];
    int k;
    va_list ap;
    va_start(ap, fmt); k = vsnprintf(t, sizeof t, fmt, ap); va_end(ap);
    if (k < 0 || k >= (int)sizeof t) { b->bad = 1; return; }
    sb_put(b, t, (size_t)k);
}
static void sb_free(gl_sb *b) { free(b->p); b->p = NULL; b->n = b->cap = 0; b->bad = 0; }

/* a number in thousandths as text: "120", "0.62", "-3.5" */
static void gl_numtext(int v, char *out) {
    int a = v < 0 ? -v : v, f = a % 1000;
    char *o = out;
    if (v < 0) *o++ = '-';
    o += sprintf(o, "%d", a / 1000);
    if (f) { o += sprintf(o, ".%03d", f); while (o[-1] == '0') o--; }
    *o = 0;
}
/* "-?d{1,5}(.d{1,3})?" to thousandths; 0 when it is not one */
static int gl_numparse(const char **pp, int *out) {
    const char *p = *pp;
    long v = 0;
    int neg = 0, nd = 0, fd = 0, m = 100;
    if (*p == '-') { neg = 1; p++; }
    while (*p >= '0' && *p <= '9') { if (++nd > 5) return 0; v = v * 10 + (*p++ - '0'); }
    if (!nd) return 0;
    v *= 1000;
    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') { if (++fd > 3) return 0; v += (*p++ - '0') * m; m /= 10; }
        if (!fd) return 0;
    }
    if (v > GL_MAXV) return 0;
    *out = neg ? -(int)v : (int)v; *pp = p;
    return 1;
}

/* a string's bytes: valid UTF-8, no control characters */
static int gl_text_ok(const char *s, size_t len) {
    size_t i = 0;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        int k;
        if (c < 0x20 || c == 0x7F) return 0;
        if (c < 0x80) { i++; continue; }
        k = c >= 0xF5 ? -1 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC2 ? 1 : -1;
        if (k < 0 || i + (size_t)k >= len) return 0;
        for (i++; k; k--, i++) if (((unsigned char)s[i] & 0xC0) != 0x80) return 0;
    }
    return 1;
}
/* why a generated name that starts with a lower-case letter would be replaced by a macro, or NULL. The names
   land in an app's translation unit after guicy.h's implementation (windows.h, the C library, cpuid.h). Names
   that start with a capital or _ are refused whole (gl_ident_why), so this list holds only the object-like
   macros there that start with a lower-case letter. The gate (tools/gylayout_check.py) proves it complete for
   the toolchain it builds with: it lists every macro of gate_host.c's translation unit (clang -E -dM) and fails
   if gylayout --names lets one through. Function-like macros don't matter: no generated name is followed by (. */
static const char *gl_macro_why(const char *s) {
    static const char *const mac[] = {
        "near", "far", "small", "hyper", "interface", "pascal", "cdecl", "errno", "stdin", "stdout", "stderr",
        "assert", "offsetof", "unix", "linux", "i386", "environ", "sys_nerr", "sys_errlist", "abnormal_termination",
        "exception_code", "isascii", "iscsym", "iscsymf", "toascii", "onexit_t", "popen", "pclose", "wpopen", "wcswcs",
        "lstrcat", "lstrcmp", "lstrcmpi", "lstrcpy", "lstrcpyn", "lstrlen", "wsprintf", "wvsprintf",
        "wglUseFontBitmaps", "wglUseFontOutlines", NULL };
    static const char *const pre[] = {         /* whole families: cpuid.h's bit_* and signature_*, winnls.h's ua_* */
        "bit_", "signature_", "ua_", NULL };
    size_t i;
    for (i = 0; mac[i]; i++) if (!strcmp(s, mac[i])) return "it is a macro of the C library or windows.h";
    for (i = 0; pre[i]; i++) if (!strncmp(s, pre[i], strlen(pre[i]))) return "names starting with bit_, signature_ or ua_ may be macros (cpuid.h, windows.h)";
    return NULL;
}
/* why s can't be a generated C name, or NULL when it can. The names land in an app's translation unit after
   guicy.h's implementation, which pulls windows.h in, so a macro of the C library or of windows.h would
   replace the name. windows.h makes thousands of macros that start with a capital (ERROR, TRUE, CreateFile,
   LCS_sRGB, ...), so a name starts with a lower-case letter; the few lower-case ones are gl_macro_why's. */
static const char *gl_ident_why(const char *s) {
    static const char *const kw[] = { "auto", "break", "case", "char", "const", "continue", "default", "do", "double",
        "else", "enum", "extern", "float", "for", "goto", "if", "inline", "int", "long", "register", "restrict",
        "return", "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void",
        "volatile", "while", "bool", "true", "false", "alignas", "alignof", "noreturn", "complex", "imaginary",
        /* C23 and GNU words */
        "asm", "typeof", "typeof_unqual", "constexpr", "nullptr", "static_assert", "thread_local", NULL };
    size_t i, n = strlen(s);
    if (!n) return "it is empty";
    if (n >= GL_ID) return "it is longer than 23 bytes";
    for (i = 0; i < n; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (i && c >= '0' && c <= '9')))
            return "a C name is letters, digits and _, not starting with a digit";
    }
    if (s[0] == '_') return "names starting with _ belong to the compiler";
    if (!strcmp(s, "s")) return "s is the generated functions' parameter";
    for (i = 0; kw[i]; i++) if (!strcmp(s, kw[i])) return "it is a C keyword";
    if ((s[0] == 'g' || s[0] == 'G') && (s[1] == 'y' || s[1] == 'Y') && s[2] == '_') return "names starting with gy_ or GY_ are GUICy's";
    if (!(s[0] >= 'a' && s[0] <= 'z'))
        return "a name starting with a capital may be a macro (NULL, TRUE, ERROR, CreateFile, LCS_sRGB and thousands more in windows.h); start it with a lower-case letter";
    return gl_macro_why(s);
}

/* a list "a|b|c" (1..16 non-empty items); returns the count, 0 when bad */
static int gl_items_count(const char *s) {
    int n = 1;
    const char *p;
    if (!*s || *s == '|') return 0;
    for (p = s; *p; p++) if (*p == '|') { if (!p[1] || p[1] == '|') return 0; n++; }
    return n <= GL_LIST ? n : 0;
}
/* widths "120 -1 0.5": 1..16 numbers, one space apart; returns the count, 0 when bad */
static int gl_widths(const char *s, int *out) {
    int n = 0;
    const char *p = s;
    while (*p) {
        int v;
        if (n == GL_LIST || !gl_numparse(&p, &v)) return 0;
        out[n++] = v;
        if (*p == ' ') { p++; if (!*p) return 0; } else if (*p) return 0;
    }
    return n;
}

/* the end of node i's subtree (the first node after it at its depth or above) */
static int gl_end(const gl_doc *d, int i) {
    int j = i + 1;
    while (j < d->count && d->node[j].depth > d->node[i].depth) j++;
    return j;
}
static int gl_parent(const gl_doc *d, int i) {
    int j = i - 1;
    while (j >= 0 && d->node[j].depth >= d->node[i].depth) j--;
    return j;
}
static int gl_children(const gl_doc *d, int i) {
    int j, e, c = 0, dep = i < 0 ? 0 : d->node[i].depth + 1;
    e = i < 0 ? d->count : gl_end(d, i);
    for (j = i + 1; j < e; j++) if (d->node[j].depth == dep) c++;
    return c;
}
/* which cell group a node's parent gives it: 0 none, 1 an items cell, 2 a pane of an N-way split */
static int gl_cell_kind(const gl_doc *d, int i) {
    int p = gl_parent(d, i);
    if (p < 0) return 0;
    if (d->node[p].kind == GK_ITEMS) return 1;
    if (d->node[p].kind == GK_SPLITN) return 2;
    return 0;
}

/* --- the generated struct's field names (also checked for clashes) ------------------------------ */
#define GL_FIELDS 6                        /* the most fields one node makes (a multi table) */
static int gl_fields(const gl_node *n, char out[GL_FIELDS][GL_ID + 16]) {
    int c = 0;
    switch (n->kind) {
    case GK_BUTTON: case GK_ACCENT: case GK_LINK: sprintf(out[c++], "%s_clicked", n->id); break;
    case GK_TOGGLE: case GK_SWITCH: case GK_CHECK: case GK_CHIPS: case GK_SLIDER: case GK_NUMBER: case GK_COMBO:
        sprintf(out[c++], "%s", n->id); sprintf(out[c++], "%s_changed", n->id); break;
    case GK_RADIO: sprintf(out[c++], "%s_changed", n->id); break;
    case GK_PROGRESS: sprintf(out[c++], "%s", n->id); break;
    case GK_FIELD: sprintf(out[c++], "%s", n->id); sprintf(out[c++], "%s_flags", n->id); break;
    case GK_DOCK: sprintf(out[c++], "%s_size", n->id); break;
    case GK_SPLIT: sprintf(out[c++], "%s_pos", n->id); break;
    case GK_SPLITN: sprintf(out[c++], "%s_sizes", n->id); break;
    case GK_TILE: sprintf(out[c++], "%s_shown", n->id); break;
    case GK_TREE: sprintf(out[c++], "%s_open", n->id); break;
    case GK_IMAGE: sprintf(out[c++], "%s_img", n->id); break;
    case GK_TOAST: sprintf(out[c++], "%s_clicked", n->id); break;
    case GK_HEADER: sprintf(out[c++], "%s_open", n->id); break;
    case GK_TABLE: sprintf(out[c++], "%s", n->id); sprintf(out[c++], "%s_cols", n->id); sprintf(out[c++], "%s_flags", n->id);
                   sprintf(out[c++], "%s_text", n->id); sprintf(out[c++], "%s_user", n->id);
                   if (n->flags & 1) sprintf(out[c++], "%s_sel", n->id);   /* multi: the selection's bytes */
                   break;
    default: break;
    }
    return c;
}

/* --- the checks: every layout the tool keeps, saves or runs passes them ------------------------- */
static int gl_fail(char *err, int cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); vsnprintf(err, (size_t)cap, fmt, ap); va_end(ap);
    return 0;
}
static int gl_check(const gl_doc *d, char *err, int cap) {
    static char names[GL_MAXN * GL_FIELDS + 1][GL_ID + 16];
    int i, j, nn = 0, root_seen_other = 0, root_tiles = 0, root_plain = 0;
    const char *why;
    if ((why = gl_ident_why(d->name)) != NULL) return gl_fail(err, cap, "name \"%s\" can't be a C name: %s", d->name, why);
    if ((d->name[0] == 'g' || d->name[0] == 'G') && (d->name[1] == 'y' || d->name[1] == 'Y') && (!d->name[2] || d->name[2] == '_'))
        return gl_fail(err, cap, "name: gy and gy_... belong to GUICy (gy_frame would clash)");
    if (d->w < 64 || d->w > 4096 || d->h < 64 || d->h > 4096) return gl_fail(err, cap, "size: 64..4096 DIPs each way");
    if (d->theme < GY_THEME_DARK || d->theme > GY_THEME_SYSTEM) return gl_fail(err, cap, "theme: dark, light or system");
    if (d->count < 0 || d->count > GL_MAXN) return gl_fail(err, cap, "at most %d nodes", GL_MAXN);
    for (i = 0; i < d->count; i++) {
        const gl_node *n = &d->node[i];
        int p = gl_parent(d, i), pk = p < 0 ? -1 : d->node[p].kind, k = n->kind, nch = gl_children(d, i), w[GL_LIST], f;
        char fl[GL_FIELDS][GL_ID + 16];
        if (k < 0 || k >= GK_COUNT) return gl_fail(err, cap, "node %d: unknown kind", i + 1);
        if (n->depth < 0 || n->depth >= GL_DEPTH || (i == 0 ? n->depth != 0 : n->depth > d->node[i - 1].depth + 1))
            return gl_fail(err, cap, "%s: bad nesting (at most %d levels)", n->id, GL_DEPTH);
        if ((why = gl_ident_why(n->id)) != NULL) return gl_fail(err, cap, "node %d: id \"%s\" can't be a C name: %s", i + 1, n->id, why);
        for (j = 0; j < i; j++) if (!strcmp(d->node[j].id, n->id)) return gl_fail(err, cap, "%s: the id is used twice", n->id);
        for (j = 0; j < 4; j++) if (!gl_text_ok(n->str[j], strlen(n->str[j]))) return gl_fail(err, cap, "%s: a string holds a control character or bad UTF-8", n->id);
        /* where it may sit */
        if (k == GK_PANE && pk != GK_SPLIT && pk != GK_SPLITN) return gl_fail(err, cap, "%s: a pane goes in a split", n->id);
        if ((pk == GK_SPLIT || pk == GK_SPLITN) && k != GK_PANE) return gl_fail(err, cap, "%s: a split holds only panes", n->id);
        if (k == GK_COL && pk != GK_TABLE) return gl_fail(err, cap, "%s: a column goes in a table", n->id);
        if (pk == GK_TABLE && k != GK_COL) return gl_fail(err, cap, "%s: a table holds only columns", n->id);
        if (k == GK_TILE && p >= 0) return gl_fail(err, cap, "%s: tiles sit at the root only", n->id);
        if (k == GK_DOCK && p >= 0 && pk != GK_DOCK && pk != GK_TILE && pk != GK_PANE)
            return gl_fail(err, cap, "%s: a dock goes at the root or in a tile, pane or dock (not in a scroll region, panel, tree or row)", n->id);
        if (pk == GK_ITEMS && !gl_is_cell(k)) return gl_fail(err, cap, "%s: an items row holds one widget per cell (no %s)", n->id, gl_kind_name[k]);
        if (pk == GK_ROW && (!gl_is_widget(k) || k == GK_SECTION)) return gl_fail(err, cap, "%s: a row holds widgets only (no %s)", n->id, gl_kind_name[k]);
        if (p >= 0 && (gl_is_widget(pk) || pk == GK_COL)) return gl_fail(err, cap, "%s: a %s holds nothing", n->id, gl_kind_name[pk]);
        if (p < 0) {
            if (k == GK_DOCK) { if (root_seen_other) return gl_fail(err, cap, "%s: at the root, docks come before everything else", n->id); }
            else { root_seen_other = 1; if (k == GK_TILE) root_tiles++; else root_plain++; }
        }
        /* what it holds */
        if (k == GK_SPLIT && nch != 2) return gl_fail(err, cap, "%s: a split has two panes", n->id);
        if (k == GK_SPLITN && (nch < 2 || nch > 16)) return gl_fail(err, cap, "%s: an N-way split has 2..16 panes", n->id);
        if (k == GK_ITEMS && (nch < 1 || nch > 32)) return gl_fail(err, cap, "%s: an items row has 1..32 widgets", n->id);
        if (k == GK_TABLE && (nch < 1 || nch > 64)) return gl_fail(err, cap, "%s: a table has 1..64 columns", n->id);
        if (k == GK_ROW && !gl_widths(n->str[1], w)) return gl_fail(err, cap, "%s: widths are 1..16 numbers one space apart", n->id);
        if ((k == GK_COMBO || k == GK_CHIPS) && !(f = gl_items_count(n->str[1]))) return gl_fail(err, cap, "%s: items are 1..16 names split by |", n->id);
        if ((k == GK_COMBO || k == GK_CHIPS) && n->n[0] / 1000 >= gl_items_count(n->str[1])) return gl_fail(err, cap, "%s: sel is past the last item", n->id);
        if (k == GK_TABLE && n->n[2] / 1000 > nch) return gl_fail(err, cap, "%s: more frozen columns than columns", n->id);
        if (k == GK_FIELD && (int)strlen(n->str[2]) >= n->n[0] / 1000) return gl_fail(err, cap, "%s: the text is longer than cap - 1", n->id);
        if (k == GK_SLIDER && n->n[1] >= n->n[2]) return gl_fail(err, cap, "%s: lo must be below hi", n->id);
        if (k == GK_NUMBER && n->n[2] >= n->n[3]) return gl_fail(err, cap, "%s: lo must be below hi", n->id);
        if (gl_has_glyph(k) && (n->str[1][0] || k == GK_ICON) && !gl_glyph(n->str[1]))
            return gl_fail(err, cap, "%s: glyph is a code point in 1..6 hex digits (E721): 20..10FFFF, not a surrogate", n->id);
        for (j = 0; j < GY_SIZE_COUNT; j++) {
            if (n->sz[j] == GL_THEME) continue;
            if (k == GK_COL || k == GK_PANE) return gl_fail(err, cap, "%s: a %s takes no size keys (put them on the %s)", n->id, gl_kind_name[k], k == GK_COL ? "table" : "split or its widgets");
            if (n->sz[j] < 0) return gl_fail(err, cap, "%s: a size is -1 (the theme's) or 0..64 em", n->id);
        }
        if (k == GK_RADIO && (why = gl_ident_why(n->str[1])) != NULL) return gl_fail(err, cap, "%s: group \"%s\" (the field holding the choice) can't be a C name: %s", n->id, n->str[1], why);
        if (k == GK_TILE) {
            if (!n->str[0][0] || strlen(n->str[0]) > 63) return gl_fail(err, cap, "%s: a tile needs a label (its name, 1..63 bytes)", n->id);
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_TILE && !strcmp(d->node[j].str[0], n->str[0])) return gl_fail(err, cap, "%s: two tiles named \"%s\"", n->id, n->str[0]);
        }
        /* the generated field names */
        f = gl_fields(n, fl);
        for (j = 0; j < f; j++) { if (nn >= GL_MAXN * GL_FIELDS) return gl_fail(err, cap, "too many fields"); strcpy(names[nn++], fl[j]); }
    }
    for (i = 0; i < d->count; i++) {           /* tab_of names another tile; radio groups clash with nothing else */
        const gl_node *n = &d->node[i];
        if (n->kind == GK_TILE && strlen(n->str[1]) > GL_TABOF)
            return gl_fail(err, cap, "%s: tab_of is at most %d bytes (GUICy keeps no more of it; a tile it names needs a label that short)", n->id, GL_TABOF);
        if (n->kind == GK_TILE && n->str[1][0]) {
            for (j = 0; j < d->count; j++) if (j != i && d->node[j].kind == GK_TILE && !strcmp(d->node[j].str[0], n->str[1])) break;
            if (j == d->count) return gl_fail(err, cap, "%s: tab_of names no other tile", n->id);
        }
        if (n->kind == GK_RADIO) {
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_RADIO && !strcmp(d->node[j].str[1], n->str[1])) break;
            if (j == i) { if (nn >= GL_MAXN * GL_FIELDS) return gl_fail(err, cap, "too many fields"); strcpy(names[nn++], n->str[1]); }
        }
    }
    for (i = 0; i < nn; i++)                   /* an id's own name passed; one with _clicked, _flags, ... must too */
        if ((why = gl_macro_why(names[i])) != NULL) return gl_fail(err, cap, "the generated field %s can't be a C name: %s", names[i], why);
    {   static const char *const fn[] = { "_state", "_setup", "_frame" };
        char nm[GL_ID + 16];
        for (i = 0; i < 3; i++) {
            snprintf(nm, sizeof nm, "%s%s", d->name, fn[i]);
            if ((why = gl_macro_why(nm)) != NULL) return gl_fail(err, cap, "name: the generated %s can't be a C name: %s", nm, why);
        }
    }
    strcpy(names[nn++], "unused_");            /* the struct's own last field */
    for (i = 0; i < nn; i++) for (j = 0; j < i; j++)
        if (!strcmp(names[i], names[j])) return gl_fail(err, cap, "two generated fields are called %s: change an id or a group", names[i]);
    if (root_tiles && root_plain) return gl_fail(err, cap, "with tiles at the root, everything else at the root is a dock");
    return 1;
}

/* a label for a generated comment: a star-slash would end the comment, a slash-star warn, and two ?s in a row
   start a trigraph (one ending in / joins the next line), so a space goes between the two (two buffers: a line
   may hold two) */
static const char *gl_cmt(const char *s) {
    static char buf[2][GL_STR * 2];
    static int k;
    char *o = buf[k ^= 1];
    size_t n = 0;
    for (; *s && n < sizeof buf[0] - 3; s++) {
        o[n++] = *s;
        if ((s[0] == '*' && s[1] == '/') || (s[0] == '/' && s[1] == '*') || (s[0] == '?' && s[1] == '?')) o[n++] = ' ';
    }
    o[n] = 0;
    return o;
}

/* --- the writer: the same layout always gives the same bytes ----------------------------------- */
static void gl_write_str(gl_sb *b, const char *s) {
    sb_puts(b, "\"");
    for (; *s; s++) { if (*s == '"' || *s == '\\') sb_puts(b, "\\"); sb_put(b, s, 1); }
    sb_puts(b, "\"");
}
static void gl_write_props(gl_sb *b, gl_node *n, const gl_node *def, const gl_prop *p, int group) {
    char t[32];
    for (; p->key; p++) {
        if (p->type == P_STR) {
            if (!strcmp(n->str[p->slot], def->str[p->slot])) continue;
            sb_printf(b, " %s=", p->key); gl_write_str(b, n->str[p->slot]);
            continue;
        }
        {
            int v = *gl_num_slot(n, p, group), dv = *gl_num_slot((gl_node *)def, p, group), i;
            if (v == dv) continue;
            sb_printf(b, " %s=", p->key);
            if (p->type == P_ENUM) sb_puts(b, gl_name_at(p->names, v));
            else if (p->type == P_FLAGS) {
                int first = 1;
                for (i = 0; gl_name_at(p->names, i); i++) if (v >> i & 1) { if (!first) sb_puts(b, "|"); sb_puts(b, gl_name_at(p->names, i)); first = 0; }
            } else { gl_numtext(v, t); sb_puts(b, t); }
        }
    }
}
/* the whole file; the caller frees b */
static int gl_save(gl_doc *d, gl_sb *b) {
    int i, k;
    sb_printf(b, "gyl 1\nname %s\nsize %d %d\n", d->name, d->w, d->h);
    if (d->theme) sb_printf(b, "theme %s\n", gl_name_at(gl_theme_names, d->theme));
    for (i = 0; i < d->count; i++) {
        gl_node *n = &d->node[i], def;
        int ck = gl_cell_kind(d, i);
        gl_defaults(&def, n->kind);
        for (k = 0; k < n->depth; k++) sb_puts(b, "  ");
        sb_printf(b, "%s %s", gl_kind_name[n->kind], n->id);
        gl_write_props(b, n, &def, gl_kind_props[n->kind], 0);
        if (ck) gl_write_props(b, n, &def, ck == 1 ? gl_p_cell : gl_p_pane, 1);
        if (gl_is_widget(n->kind)) gl_write_props(b, n, &def, gl_p_widget, 2);
        gl_write_props(b, n, &def, gl_p_size, 3);
        sb_puts(b, "\n");
    }
    return !b->bad;
}

/* --- the reader: all or nothing ------------------------------------------------------------------ */
static int gl_read_prop(gl_node *n, const gl_prop *p, int group, const char **pp, char *err, int cap, int line) {
    const char *s = *pp;
    if (p->type == P_STR) {
        char tmp[GL_STR];
        int len = 0;
        if (*s++ != '"') return gl_fail(err, cap, "line %d: %s wants a \"string\"", line, p->key);
        while (*s != '"') {
            if (!*s) return gl_fail(err, cap, "line %d: the string has no end", line);
            if (*s == '\\') { s++; if (*s != '"' && *s != '\\') return gl_fail(err, cap, "line %d: only \\\" and \\\\ are escapes", line); }
            if (len >= p->hi || len >= GL_STR - 1) return gl_fail(err, cap, "line %d: %s is longer than %d bytes", line, p->key, p->hi);
            tmp[len++] = *s++;
        }
        s++;
        tmp[len] = 0;
        if (!gl_text_ok(tmp, (size_t)len)) return gl_fail(err, cap, "line %d: %s holds a control character or bad UTF-8", line, p->key);
        memcpy(n->str[p->slot], tmp, (size_t)len + 1);
    } else if (p->type == P_ENUM || p->type == P_FLAGS) {
        int v = 0;
        for (;;) {
            const char *a = s;
            int i;
            while ((*s >= 'a' && *s <= 'z')) s++;
            i = gl_name_find(p->names, a, (size_t)(s - a));
            if (i < 0) return gl_fail(err, cap, "line %d: %s: unknown value \"%.*s\"", line, p->key, (int)(s - a), a);
            if (p->type == P_ENUM) { v = i; break; }
            if (v >> i & 1) return gl_fail(err, cap, "line %d: %s: a flag twice", line, p->key);
            v |= 1 << i;
            if (*s != '|') break;
            s++;
        }
        *gl_num_slot(n, p, group) = v;
    } else {
        int v;
        if (!gl_numparse(&s, &v)) return gl_fail(err, cap, "line %d: %s wants a number (at most 3 decimals, up to 16000)", line, p->key);
        if (v < p->lo || v > p->hi) return gl_fail(err, cap, "line %d: %s is out of its range", line, p->key);
        if ((p->type == P_INT || p->type == P_BOOL || p->dip) && v % 1000) return gl_fail(err, cap, "line %d: %s wants a whole number%s", line, p->key, p->dip ? " of DIPs" : "");
        *gl_num_slot(n, p, group) = v;
    }
    *pp = s;
    return 1;
}
static int gl_parse(const char *text, size_t len, gl_doc *out, char *err, int cap) {
    static gl_doc t;
    static char ln[GL_LINE + 1];
    size_t at = 0;
    int line = 0, have_name = 0, have_size = 0, have_theme = 0;
    memset(&t, 0, sizeof t);
    if (len > GL_FILE) return gl_fail(err, cap, "the file is bigger than 1 MB");
    if (memchr(text, 0, len)) return gl_fail(err, cap, "the file holds a NUL byte");
    while (at < len) {
        size_t e = at, l;
        const char *s;
        int ind = 0, k, i;
        while (e < len && text[e] != '\n') e++;
        l = e - at;
        if (l && text[at + l - 1] == '\r') l--;
        line++;
        if (l > GL_LINE) return gl_fail(err, cap, "line %d: longer than %d bytes", line, GL_LINE);
        memcpy(ln, text + at, l); ln[l] = 0;
        at = e + 1;
        if (line == 1) { if (strcmp(ln, "gyl 1")) return gl_fail(err, cap, "line 1: not a gylayout file (\"gyl 1\")"); continue; }
        if (!l || ln[0] == '#') continue;
        if (!strncmp(ln, "name ", 5)) {
            if (have_name || t.count) return gl_fail(err, cap, "line %d: one name, before the nodes", line);
            if (strlen(ln + 5) >= GL_ID) return gl_fail(err, cap, "line %d: the name is too long", line);
            strcpy(t.name, ln + 5); have_name = 1; continue;
        }
        if (!strncmp(ln, "size ", 5)) {
            const char *q = ln + 5;
            int w, h;
            if (have_size || t.count) return gl_fail(err, cap, "line %d: one size, before the nodes", line);
            if (!gl_numparse(&q, &w) || *q++ != ' ' || !gl_numparse(&q, &h) || *q || w % 1000 || h % 1000)
                return gl_fail(err, cap, "line %d: size W H, whole DIPs", line);
            t.w = w / 1000; t.h = h / 1000; have_size = 1; continue;
        }
        if (!strncmp(ln, "theme ", 6)) {
            int m = gl_name_find(gl_theme_names, ln + 6, strlen(ln + 6));
            if (have_theme || t.count || !have_size) return gl_fail(err, cap, "line %d: one theme, after the size and before the nodes", line);
            if (m < 0) return gl_fail(err, cap, "line %d: theme dark, light or system", line);
            t.theme = m; have_theme = 1; continue;
        }
        if (!have_name || !have_size) return gl_fail(err, cap, "line %d: name and size come before the nodes", line);
        if (t.count >= GL_MAXN) return gl_fail(err, cap, "line %d: more than %d nodes", line, GL_MAXN);
        s = ln;
        while (*s == ' ') { s++; ind++; }
        if (ind & 1) return gl_fail(err, cap, "line %d: indent by two spaces a level", line);
        {
            const char *a = s;
            while (*s >= 'a' && *s <= 'z') s++;
            for (k = 0; k < GK_COUNT; k++) if (strlen(gl_kind_name[k]) == (size_t)(s - a) && !memcmp(gl_kind_name[k], a, (size_t)(s - a))) break;
            if (k == GK_COUNT) return gl_fail(err, cap, "line %d: unknown kind \"%.*s\"", line, (int)(s - a), a);
        }
        {
            gl_node *n = &t.node[t.count];
            const char *a;
            int seen[4][8] = { { 0 } };
            gl_defaults(n, k);
            n->depth = ind / 2;
            if (*s++ != ' ') return gl_fail(err, cap, "line %d: a kind, then its id", line);
            a = s;
            while (*s && *s != ' ') s++;
            if ((size_t)(s - a) >= GL_ID) return gl_fail(err, cap, "line %d: the id is too long", line);
            memcpy(n->id, a, (size_t)(s - a)); n->id[s - a] = 0;
            t.count++;
            /* the parent (for the cell keys) is known now: nodes are in pre-order */
            while (*s == ' ') {
                int g, pi = -1, ck;
                const gl_prop *ps[4];
                s++;
                a = s;
                while ((*s >= 'a' && *s <= 'z') || *s == '_') s++;
                if (*s != '=') return gl_fail(err, cap, "line %d: key=value expected", line);
                ck = n->depth > GL_DEPTH ? 0 : gl_cell_kind(&t, t.count - 1);
                ps[0] = gl_kind_props[k]; ps[1] = ck == 1 ? gl_p_cell : ck == 2 ? gl_p_pane : gl_p_none; ps[2] = gl_is_widget(k) ? gl_p_widget : gl_p_none; ps[3] = gl_p_size;
                for (g = 0; g < 4 && pi < 0; g++)
                    for (i = 0; ps[g][i].key; i++)
                        if (strlen(ps[g][i].key) == (size_t)(s - a) && !memcmp(ps[g][i].key, a, (size_t)(s - a))) { pi = i; break; }
                if (pi < 0) return gl_fail(err, cap, "line %d: a %s has no key \"%.*s\" here", line, gl_kind_name[k], (int)(s - a), a);
                g--;
                if (seen[g][pi]) return gl_fail(err, cap, "line %d: \"%.*s\" twice", line, (int)(s - a), a);
                seen[g][pi] = 1;
                s++;
                if (!gl_read_prop(n, &ps[g][pi], g, &s, err, cap, line)) return 0;
            }
            if (*s) return gl_fail(err, cap, "line %d: unexpected text \"%.20s\"", line, s);
        }
    }
    if (line < 1) return gl_fail(err, cap, "the file is empty");
    if (!have_name || !have_size) return gl_fail(err, cap, "the file needs a name and a size");
    if (!gl_check(&t, err, cap)) {
        char e2[256];
        snprintf(e2, sizeof e2, "%s", err);
        return gl_fail(err, cap, "check: %s", e2);
    }
    memcpy(out, &t, sizeof t);
    return 1;
}

/* --- the runner: the generated C's calls, made from the model ----------------------------------- */
typedef struct gl_rt {
    int iv, changed, grp;      /* an int value, its changed flag; for a radio the node holding its group's value */
    float fv;
    float sizes[16];
    char *buf;                 /* a field's text; a combo's "a\0b\0\0"; a chips/sample list's text */
    const char *list[GL_LIST + 64];
    gy_table t;
    gy_column *cols;
    unsigned char *sel;        /* a multi table's selection, rows bytes */
    int flags;
    gy_rect r;                 /* where it went (DIPs) */
    int drawn;
} gl_rt;
typedef struct gl_run { gl_doc *d; gl_rt *rt; } gl_run;

static void gl_union(gy_rect *a, gy_rect b) {
    float x0, y0, x1, y1;
    if (b.w <= 0 && b.h <= 0) return;
    if (a->w <= 0 && a->h <= 0) { *a = b; return; }
    x0 = a->x < b.x ? a->x : b.x; y0 = a->y < b.y ? a->y : b.y;
    x1 = a->x + a->w > b.x + b.w ? a->x + a->w : b.x + b.w; y1 = a->y + a->h > b.y + b.h ? a->y + a->h : b.y + b.h;
    a->x = x0; a->y = y0; a->w = x1 - x0; a->h = y1 - y0;
}
static void gl_run_free(gl_run *r) {
    int i;
    if (!r->rt) return;
    for (i = 0; i < r->d->count; i++) {
        free(r->rt[i].buf); free(r->rt[i].cols); free(r->rt[i].sel);
        if (r->d->node[i].kind == GK_IMAGE && r->rt[i].iv) gy_image_free(r->rt[i].iv);
    }
    free(r->rt); r->rt = NULL;
}
/* a "a|b|c" list into buf "a\0b\0c\0\0" and list[] */
static int gl_split_items(gl_rt *rt, const char *s) {
    size_t n = strlen(s), i;
    int c = 0;
    rt->buf = (char *)malloc(n + 2);
    if (!rt->buf) return 0;
    memcpy(rt->buf, s, n + 1); rt->buf[n + 1] = 0;
    rt->list[c++] = rt->buf;
    for (i = 0; i < n; i++) if (rt->buf[i] == '|') { rt->buf[i] = 0; rt->list[c++] = rt->buf + i + 1; }
    return c;
}
/* the start values and the tile rules (the generated <name>_setup) */
static int gl_setup(gl_run *r) {
    gl_doc *d = r->d;
    int i, j;
    r->rt = (gl_rt *)calloc((size_t)(d->count ? d->count : 1), sizeof(gl_rt));
    if (!r->rt) return 0;
    if (d->theme) gy_theme_mode(d->theme);
    for (i = 0; i < d->count; i++) {
        gl_node *n = &d->node[i];
        gl_rt *rt = &r->rt[i];
        switch (n->kind) {
        case GK_TOGGLE: case GK_SWITCH: case GK_CHECK: rt->iv = n->n[0] / 1000; break;
        case GK_CHIPS: case GK_COMBO: rt->iv = n->n[0] / 1000; if (!gl_split_items(rt, n->str[1])) return 0; break;
        case GK_SLIDER: case GK_NUMBER: case GK_PROGRESS: rt->fv = gl_f(n->n[0]); break;
        case GK_IMAGE: rt->iv = n->str[2][0] ? gy_image_load(n->str[2]) : 0; break;
        case GK_RADIO:
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_RADIO && !strcmp(d->node[j].str[1], n->str[1])) break;
            rt->grp = j < i ? r->rt[j].grp : i;
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_RADIO && !strcmp(d->node[j].str[1], n->str[1]) && d->node[j].n[1]) break;
            if (n->n[1] && j == i) r->rt[rt->grp].iv = n->n[0] / 1000;   /* the first chosen radio of the group */
            break;
        case GK_FIELD:
            if (!(rt->buf = (char *)calloc((size_t)(n->n[0] / 1000), 1))) return 0;
            strcpy(rt->buf, n->str[2]);
            break;
        case GK_TABLE: {
            int c = 0, e = gl_end(d, i);
            if (!(rt->cols = (gy_column *)calloc(64, sizeof(gy_column)))) return 0;
            for (j = i + 1; j < e; j++) {
                gl_node *cn = &d->node[j];
                rt->cols[c].label = cn->str[0]; rt->cols[c].w = gl_f(cn->n[0]); rt->cols[c].min = gl_f(cn->n[1]);
                rt->cols[c].def = gl_f(cn->n[0]); rt->cols[c].flags = cn->flags;
                rt->list[c] = cn->str[0];
                c++;
            }
            gy_table_init(&rt->t, rt->cols, c, n->n[1] / 1000, n->flags);
            rt->t.frozen = n->n[2] / 1000;
            if (n->flags & 1) {                /* multi needs sel: a byte a row */
                if (!(rt->sel = (unsigned char *)calloc((size_t)(n->n[1] / 1000 + 1), 1))) return 0;
                rt->t.sel = rt->sel;
            }
            break;
        }
        case GK_TILE:
            if (n->e || n->n[0] || n->n[1] || n->str[1][0] || n->flags) {
                gy_rule ru;
                memset(&ru, 0, sizeof ru);
                ru.side = n->e; ru.w = gl_f(n->n[0]); ru.h = gl_f(n->n[1]); ru.tab_of = n->str[1][0] ? n->str[1] : NULL; ru.lock = n->flags;
                gy_tile_rule(n->str[0], ru);
            }
            break;
        default: break;
        }
    }
    return 1;
}
/* 1 when listkey node i is the last of its run of listkey siblings (then gy_list_key_end follows it) */
static int gl_listkey_last(const gl_doc *d, int i) {
    int nx = gl_end(d, i);
    return !(nx < d->count && d->node[nx].depth == d->node[i].depth && d->node[nx].kind == GK_LISTKEY);
}
static int gl_run_node(gl_run *r, int i);
/* the children of node i (i = -1: the root); returns the end of the subtree */
static int gl_run_kids(gl_run *r, int i, gy_rect *u) {
    gl_doc *d = r->d;
    int e = i < 0 ? d->count : gl_end(d, i), j = i + 1;
    while (j < e) { int nx = gl_run_node(r, j); if (r->rt[j].drawn) gl_union(u, r->rt[j].r); j = nx; }
    return e;
}
static int gl_run_node1(gl_run *r, int i);
/* one node, inside the theme sizes it pushes (gy_push_size ... gy_pop_size around it and what it holds) */
static int gl_run_node(gl_run *r, int i) {
    const gl_node *n = &r->d->node[i];
    int k, pushed = 0, e;
    for (k = 0; k < GY_SIZE_COUNT; k++) if (n->sz[k] != GL_THEME) { gy_push_size(k, gl_f(n->sz[k])); pushed++; }
    e = gl_run_node1(r, i);
    while (pushed--) gy_pop_size();
    return e;
}
static int gl_run_node1(gl_run *r, int i) {
    gl_doc *d = r->d;
    gl_node *n = &d->node[i];
    gl_rt *rt = &r->rt[i];
    int e = gl_end(d, i), j, c, k;
    char lb[GL_STR + 8];
    gy_rect u = { 0, 0, 0, 0 };
    rt->drawn = 1;
    if (gl_is_widget(n->kind) && n->dis) gy_disable_begin();
    switch (n->kind) {
    case GK_ROW: {
        int wv[GL_LIST];
        float wf[GL_LIST];
        c = gl_widths(n->str[1], wv);
        for (k = 0; k < c; k++) wf[k] = gl_f(wv[k]);
        gy_row(c, wf);
        gl_run_kids(r, i, &u);
        gy_row(0, NULL);
        rt->r = u;
        return e;
    }
    case GK_ITEMS: {
        gy_item cells[32];
        for (c = 0, j = i + 1; j < e; j = gl_end(d, j), c++) {
            gl_node *cn = &d->node[j];
            cells[c] = GY_ITEM_ALL(cn->cu + 1, gl_f(cn->cv), gl_f(cn->cmin), gl_f(cn->cmax), cn->cfold / 1000, 0, 0);
        }
        gy_items_begin(n->id, c, cells, n->e);
        gl_run_kids(r, i, &u);
        gy_items_end();
        rt->r = u;
        return e;
    }
    case GK_SPLIT:
        gy_split(n->id, n->e | (n->flags & 1 ? GY_SPLIT_LOCK : 0), &rt->fv, gl_f(n->n[0]));
        for (c = 0, j = i + 1; j < e; j = gl_end(d, j), c++) {
            if (c) gy_pane();
            gl_run_node(r, j); gl_union(&u, r->rt[j].r);
        }
        gy_split_end();
        rt->r = u;
        return e;
    case GK_SPLITN: {
        gy_item panes[16];
        for (c = 0, j = i + 1; j < e; j = gl_end(d, j), c++) {
            gl_node *cn = &d->node[j];
            panes[c] = GY_ITEM_ALL(cn->cu + 1, gl_f(cn->cv), gl_f(cn->cmin), gl_f(cn->cmax), 0, cn->cfold ? GY_ITEM_LOCK : 0, 0);
        }
        gy_splitn(n->id, n->e | (n->flags & 1 ? GY_SPLIT_LOCK : 0), c, rt->sizes, panes);
        for (c = 0, j = i + 1; j < e; j = gl_end(d, j), c++) {
            if (c) gy_pane_next();
            gl_run_node(r, j); gl_union(&u, r->rt[j].r);
        }
        gy_split_end();
        rt->r = u;
        return e;
    }
    case GK_PANE: case GK_TILE: case GK_DOCK: case GK_PANEL: case GK_SCROLL: case GK_TREE: {
        gy_rect a = { 0, 0, 0, 0 };
        if (n->kind == GK_TILE) {
            rt->iv = gy_tile(n->str[0]);
            if (!rt->iv) { rt->drawn = 0; return e; }
            if (!gy_tile_rect(n->str[0], &a)) a = gy_avail();
        } else if (n->kind == GK_TREE) {
            rt->iv = gy_tree(n->str[0]);
            a = gy_last_rect();
            if (!rt->iv) { rt->r = a; return e; }
        } else if (n->kind == GK_DOCK) {
            gy_dock_begin(n->id, (n->e + 1) | (n->flags & 1 ? GY_DOCK_LOCK : 0) | (n->flags & 2 ? GY_DOCK_FIXED : 0), &rt->fv, gl_f(n->n[0]));
            a = gy_avail();
        } else if (n->kind == GK_PANEL) gy_panel_begin();
        else if (n->kind == GK_SCROLL) gy_scroll_begin(n->id, n->n[0] / 1000);
        else a = gy_avail();
        gl_run_kids(r, i, &u);
        if (n->kind == GK_TREE) gy_tree_end();
        else if (n->kind == GK_DOCK) gy_dock_end();
        else if (n->kind == GK_PANEL) gy_panel_end();
        else if (n->kind == GK_SCROLL) gy_scroll_end();
        if (n->kind == GK_PANEL || n->kind == GK_SCROLL) { if (u.w > 0) { u.x -= 4; u.y -= 4; u.w += 8; u.h += 8; } }
        else gl_union(&u, a);
        rt->r = u;
        return e;
    }
    case GK_HEADER: {
        gy_rect a;
        rt->iv = gy_header(n->str[0]);
        a = gy_last_rect();
        if (rt->iv) { gl_run_kids(r, i, &u); gy_header_end(); }
        gl_union(&u, a);
        rt->r = u;
        return e;
    }
    case GK_LISTKEY:
        gy_list_key(n->n[0] / 1000);
        gl_run_kids(r, i, &u);
        if (gl_listkey_last(d, i)) gy_list_key_end();
        rt->r = u;
        return e;
    case GK_TABLE: {
        int nc = 0;
        for (j = i + 1; j < e; j = gl_end(d, j)) nc++;
        rt->flags = gy_table_begin(n->id, &rt->t, gl_f(n->n[0]));
        for (j = rt->t.first; j <= rt->t.last; j++) {
            gy_table_row(j);
            for (c = 0; c < nc; c++) gy_table_text("%s %d", rt->list[c], j + 1);
        }
        rt->flags |= gy_table_end();
        rt->r = gy_last_rect();
        for (j = i + 1; j < e; j++) { r->rt[j].drawn = 0; }
        return e;
    }
    case GK_TEXT: gy_text("%s", n->str[0]); break;
    case GK_WRAP: gy_text_wrap(n->str[0]); break;
    case GK_SECTION: gy_section(n->str[0]); break;
    case GK_BUTTON: rt->changed = gy_button(gl_label(n, lb)); break;
    case GK_ACCENT: rt->changed = gy_button_accent(gl_label(n, lb)); break;
    case GK_LINK: rt->changed = gy_link(gl_label(n, lb)); break;
    case GK_TOGGLE: rt->changed = gy_button_toggle(gl_label(n, lb), &rt->iv); break;
    case GK_SWITCH: rt->changed = gy_switch(n->str[0], &rt->iv); break;
    case GK_CHECK: rt->changed = gy_check(n->str[0], &rt->iv); break;
    case GK_RADIO: rt->changed = gy_radio(n->str[0], &r->rt[rt->grp].iv, n->n[0] / 1000); break;
    case GK_CHIPS: rt->changed = gy_chips(rt->list, gl_items_count(n->str[1]), &rt->iv); break;
    case GK_SLIDER: rt->changed = gy_slider(n->str[0], &rt->fv, gl_f(n->n[1]), gl_f(n->n[2])); break;
    case GK_NUMBER: rt->changed = gy_number(n->str[0], &rt->fv, gl_f(n->n[1]), gl_f(n->n[2]), gl_f(n->n[3])); break;
    case GK_PROGRESS: gy_progress(rt->fv); break;
    case GK_COMBO: rt->changed = gy_combo(n->str[0], &rt->iv, rt->buf); break;
    case GK_FIELD: rt->flags = gy_field(n->str[0], rt->buf, n->n[0] / 1000, n->flags, n->str[1][0] ? n->str[1] : NULL); break;
    case GK_SPACER: gy_spacer(); break;
    case GK_ICON: gy_icon_glyph(gl_glyph(n->str[1])); break;
    case GK_IMAGE: gy_image(rt->iv, n->n[0] / 1000, n->n[1] / 1000); break;
    case GK_SPINNER: gy_spinner(n->str[0][0] ? n->str[0] : NULL); break;
    case GK_SKELETON: gy_skeleton(gl_f(n->n[0]), gl_f(n->n[1])); break;
    case GK_TOAST: rt->changed = gy_button(n->str[0]); if (rt->changed) gy_toast(n->str[2], n->n[0] / 1000); break;
    case GK_CONNECT: {
        gy_rect c0;
        gy_skeleton(gl_f(n->n[0]), gl_f(n->n[1]));   /* takes the cell; the box covers it */
        c0 = gy_last_rect();
        if (n->n[0]) c0.w = gl_f(n->n[0]);
        if (n->n[1]) c0.h = gl_f(n->n[1]);
        c0 = gy_connect(n->str[0], c0);
        gy_canvas_rect(c0, gy_theme_get()->accent, 4);
        break;
    }
    default: break;
    }
    rt->r = gy_last_rect();
    if (n->str[3][0]) gy_tip(n->str[3]);
    if (n->dis) gy_disable_end();
    return e;
}
static void gl_frame(gl_run *r) {
    gy_rect u = { 0, 0, 0, 0 };
    int i;
    for (i = 0; i < r->d->count; i++) r->rt[i].drawn = 0;
    gl_run_kids(r, -1, &u);
}

/* --- the C generator ------------------------------------------------------------------------------ */
static void gl_cstr(gl_sb *b, const char *s, int fmt) {   /* a C string literal; fmt: % doubled (a gy_text format) */
    sb_puts(b, "\"");
    for (; *s; s++) {
        if (*s == '"' || *s == '\\' || *s == '?') sb_puts(b, "\\");
        if (fmt && *s == '%') sb_puts(b, "%");
        sb_put(b, s, 1);
    }
    sb_puts(b, "\"");
}
static void gl_cnum(gl_sb *b, int v, int isfloat) {   /* thousandths as a C number: 120, 0.62f */
    char t[32];
    gl_numtext(v, t);
    sb_puts(b, t);
    if (isfloat && v % 1000) sb_puts(b, "f");
}
static void gl_cflags(gl_sb *b, int v, const char *const *names, const char *none) {
    int i, first = 1;
    for (i = 0; names[i]; i++) if (v >> i & 1) { if (!first) sb_puts(b, " | "); sb_puts(b, names[i]); first = 0; }
    if (first) sb_puts(b, none);
}
static const char *const gl_c_units[] = { "GY_PX", "GY_PCT", "GY_STRETCH", "GY_AUTO" };
static const char *const gl_c_sides[] = { "GY_SIDE_NONE", "GY_SIDE_LEFT", "GY_SIDE_RIGHT", "GY_SIDE_TOP", "GY_SIDE_BOTTOM" };
static const char *const gl_c_align[] = { "GY_ALIGN_LEFT", "GY_ALIGN_CENTRE", "GY_ALIGN_RIGHT" };
static const char *const gl_c_tile_locks[] = { "GY_LOCK_MOVE", "GY_LOCK_SIZE", "GY_LOCK_CLOSE", "GY_LOCK_FLOAT", "GY_LOCK_TABS", "GY_LOCK_SPLIT", NULL };
static const char *const gl_c_table_flags[] = { "GY_TABLE_MULTI", "GY_TABLE_STRIPES", "GY_TABLE_LOCK", "GY_TABLE_NOHEADER", NULL };
static const char *const gl_c_col_flags[] = { "GY_COLUMN_SORT", "GY_COLUMN_LOCK", "GY_COLUMN_RIGHT", "GY_COLUMN_STRETCH", NULL };
static const char *const gl_c_field_flags[] = { "GY_FIELD_PASSWORD", "GY_FIELD_NUMBER", "GY_FIELD_INTEGER", "GY_FIELD_SEARCH", "GY_FIELD_READONLY", NULL };

static void gl_cind(gl_sb *b, int ind) { int k; for (k = 0; k < ind; k++) sb_puts(b, "    "); }
/* an item for a cell or a pane, with the shortest of guicy.h's macros that says it */
static void gl_citem(gl_sb *b, const gl_node *cn, int pane) {
    int fold = pane ? 0 : cn->cfold / 1000, lock = pane && cn->cfold;
    if (lock || (fold && (cn->cmin || cn->cmax))) {
        sb_printf(b, "GY_ITEM_ALL(%s, ", gl_c_units[cn->cu]); gl_cnum(b, cn->cv, 0); sb_puts(b, ", "); gl_cnum(b, cn->cmin, 0);
        sb_puts(b, ", "); gl_cnum(b, cn->cmax, 0); sb_printf(b, ", %d, %s, 0)", fold, lock ? "GY_ITEM_LOCK" : "0");
    } else if (fold) { sb_printf(b, "GY_ITEM_FOLD(%s, ", gl_c_units[cn->cu]); gl_cnum(b, cn->cv, 0); sb_printf(b, ", %d)", fold); }
    else if (cn->cmin || cn->cmax) {
        sb_printf(b, "GY_ITEM_MM(%s, ", gl_c_units[cn->cu]); gl_cnum(b, cn->cv, 0); sb_puts(b, ", "); gl_cnum(b, cn->cmin, 0);
        sb_puts(b, ", "); gl_cnum(b, cn->cmax, 0); sb_puts(b, ")");
    } else { sb_printf(b, "GY_ITEM(%s, ", gl_c_units[cn->cu]); gl_cnum(b, cn->cv, 0); sb_puts(b, ")"); }
}
static const char *gl_group_of(const gl_doc *d, int i) { return d->node[i].str[1]; }
static void gl_gen_node(const gl_doc *d, int i, gl_sb *b, int ind);
static void gl_gen_node1(const gl_doc *d, int i, gl_sb *b, int ind);
static const char *const gl_c_sizes[GY_SIZE_COUNT] = { "GY_SIZE_PAD", "GY_SIZE_GAP", "GY_SIZE_ROW_H", "GY_SIZE_RADIUS" };
/* one node, inside the theme sizes it pushes */
static void gl_gen_node(const gl_doc *d, int i, gl_sb *b, int ind) {
    const gl_node *n = &d->node[i];
    int k, pushed = 0;
    for (k = 0; k < GY_SIZE_COUNT; k++)
        if (n->sz[k] != GL_THEME) { gl_cind(b, ind); sb_printf(b, "gy_push_size(%s, ", gl_c_sizes[k]); gl_cnum(b, n->sz[k], 1); sb_printf(b, ");   /* %s */\n", n->id); pushed++; }
    gl_gen_node1(d, i, b, ind);
    while (pushed--) { gl_cind(b, ind); sb_puts(b, "gy_pop_size();\n"); }
}
static void gl_gen_kids(const gl_doc *d, int i, gl_sb *b, int ind) {
    int e = i < 0 ? d->count : gl_end(d, i), j = i + 1;
    while (j < e) { gl_gen_node(d, j, b, ind); j = gl_end(d, j); }
}
static void gl_gen_node1(const gl_doc *d, int i, gl_sb *b, int ind) {
    const gl_node *n = &d->node[i];
    const char *id = n->id;
    char lb[GL_STR + 8];
    int e = gl_end(d, i), j, c;
    if (gl_is_widget(n->kind) && n->dis) { gl_cind(b, ind); sb_puts(b, "gy_disable_begin();\n"); }
    gl_cind(b, ind);
    switch (n->kind) {
    case GK_ROW:
        sb_printf(b, "gy_row(%d, %s_widths);\n", gl_widths(n->str[1], (int[GL_LIST]){ 0 }), id);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "gy_row(0, NULL);\n");
        return;
    case GK_ITEMS:
        sb_printf(b, "gy_items_begin(\"%s\", %d, %s_cells, %s);\n", id, gl_children(d, i), id, gl_c_align[n->e]);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "gy_items_end();\n");
        return;
    case GK_SPLIT: case GK_SPLITN:
        if (n->kind == GK_SPLIT) { sb_printf(b, "gy_split(\"%s\", %s%s, &s->%s_pos, ", id, n->e ? "GY_V" : "GY_H", n->flags & 1 ? " | GY_SPLIT_LOCK" : "", id); gl_cnum(b, n->n[0], 1); sb_puts(b, ");\n"); }
        else sb_printf(b, "gy_splitn(\"%s\", %s%s, %d, s->%s_sizes, %s_panes);\n", id, n->e ? "GY_V" : "GY_H", n->flags & 1 ? " | GY_SPLIT_LOCK" : "", gl_children(d, i), id, id);
        for (c = 0, j = i + 1; j < e; j = gl_end(d, j), c++) {
            if (c) { gl_cind(b, ind); sb_puts(b, n->kind == GK_SPLIT ? "gy_pane();\n" : "gy_pane_next();\n"); }
            gl_cind(b, ind + 1); sb_printf(b, "/* pane %s */\n", d->node[j].id);
            gl_gen_kids(d, j, b, ind + 1);
        }
        gl_cind(b, ind); sb_puts(b, "gy_split_end();\n");
        return;
    case GK_DOCK:
        sb_printf(b, "gy_dock_begin(\"%s\", %s%s%s, &s->%s_size, ", id, gl_c_sides[n->e + 1], n->flags & 1 ? " | GY_DOCK_LOCK" : "", n->flags & 2 ? " | GY_DOCK_FIXED" : "", id);
        gl_cnum(b, n->n[0], 1); sb_puts(b, ");\n");
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "gy_dock_end();\n");
        return;
    case GK_PANEL:
        sb_printf(b, "gy_panel_begin();   /* %s */\n", id);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "gy_panel_end();\n");
        return;
    case GK_SCROLL:
        sb_printf(b, "gy_scroll_begin(\"%s\", %d);\n", id, n->n[0] / 1000);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "gy_scroll_end();\n");
        return;
    case GK_TREE:
        sb_printf(b, "s->%s_open = gy_tree(", id); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n");
        gl_cind(b, ind); sb_printf(b, "if (s->%s_open) {\n", id);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind + 1); sb_puts(b, "gy_tree_end();\n");
        gl_cind(b, ind); sb_puts(b, "}\n");
        return;
    case GK_TILE:
        sb_printf(b, "s->%s_shown = gy_tile(", id); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n");
        gl_cind(b, ind); sb_printf(b, "if (s->%s_shown) {\n", id);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind); sb_puts(b, "}\n");
        return;
    case GK_PANE: gl_gen_kids(d, i, b, ind); return;
    case GK_HEADER:
        sb_printf(b, "s->%s_open = gy_header(", id); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n");
        gl_cind(b, ind); sb_printf(b, "if (s->%s_open) {\n", id);
        gl_gen_kids(d, i, b, ind + 1);
        gl_cind(b, ind + 1); sb_puts(b, "gy_header_end();\n");
        gl_cind(b, ind); sb_puts(b, "}\n");
        return;
    case GK_LISTKEY:
        sb_printf(b, "gy_list_key(%d);   /* %s */\n", n->n[0] / 1000, id);
        gl_gen_kids(d, i, b, ind + 1);
        if (gl_listkey_last(d, i)) { gl_cind(b, ind); sb_puts(b, "gy_list_key_end();\n"); }
        return;
    case GK_TABLE:
        sb_printf(b, "s->%s_flags = gy_table_begin(\"%s\", &s->%s, ", id, id, id); gl_cnum(b, n->n[0], 1); sb_puts(b, ");\n");
        gl_cind(b, ind); sb_printf(b, "for (r = s->%s.first; r <= s->%s.last; r++) {\n", id, id);
        gl_cind(b, ind + 1); sb_puts(b, "gy_table_row(r);\n");
        gl_cind(b, ind + 1); sb_printf(b, "for (c = 0; c < %d; c++) {\n", gl_children(d, i));
        gl_cind(b, ind + 2); sb_printf(b, "if (s->%s_text) gy_table_text(\"%%s\", s->%s_text(s->%s_user, r, c));\n", id, id, id);
        gl_cind(b, ind + 2); sb_printf(b, "else gy_table_text(\"%%s %%d\", %s_sample[c], r + 1);\n", id);
        gl_cind(b, ind + 1); sb_puts(b, "}\n");
        gl_cind(b, ind); sb_puts(b, "}\n");
        gl_cind(b, ind); sb_printf(b, "s->%s_flags |= gy_table_end();\n", id);
        return;
    case GK_TEXT: sb_puts(b, "gy_text("); gl_cstr(b, n->str[0], 1); sb_puts(b, ");\n"); break;
    case GK_WRAP: sb_puts(b, "gy_text_wrap("); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n"); break;
    case GK_SECTION: sb_puts(b, "gy_section("); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n"); break;
    case GK_BUTTON: case GK_ACCENT: case GK_LINK:
        sb_printf(b, "s->%s_clicked = %s(", id, n->kind == GK_BUTTON ? "gy_button" : n->kind == GK_ACCENT ? "gy_button_accent" : "gy_link");
        gl_cstr(b, gl_label(n, lb), 0); sb_puts(b, ");\n"); break;
    case GK_TOGGLE: case GK_SWITCH: case GK_CHECK:
        sb_printf(b, "s->%s_changed = %s(", id, n->kind == GK_TOGGLE ? "gy_button_toggle" : n->kind == GK_SWITCH ? "gy_switch" : "gy_check");
        gl_cstr(b, gl_label(n, lb), 0); sb_printf(b, ", &s->%s);\n", id); break;
    case GK_RADIO:
        sb_printf(b, "s->%s_changed = gy_radio(", id); gl_cstr(b, n->str[0], 0); sb_printf(b, ", &s->%s, %d);\n", gl_group_of(d, i), n->n[0] / 1000); break;
    case GK_CHIPS: sb_printf(b, "s->%s_changed = gy_chips(%s_items, %d, &s->%s);\n", id, id, gl_items_count(n->str[1]), id); break;
    case GK_SLIDER:
        sb_printf(b, "s->%s_changed = gy_slider(", id); gl_cstr(b, n->str[0], 0); sb_printf(b, ", &s->%s, ", id);
        gl_cnum(b, n->n[1], 1); sb_puts(b, ", "); gl_cnum(b, n->n[2], 1); sb_puts(b, ");\n"); break;
    case GK_NUMBER:
        sb_printf(b, "s->%s_changed = gy_number(", id); gl_cstr(b, n->str[0], 0); sb_printf(b, ", &s->%s, ", id);
        gl_cnum(b, n->n[1], 1); sb_puts(b, ", "); gl_cnum(b, n->n[2], 1); sb_puts(b, ", "); gl_cnum(b, n->n[3], 1); sb_puts(b, ");\n"); break;
    case GK_PROGRESS: sb_printf(b, "gy_progress(s->%s);\n", id); break;
    case GK_COMBO: {
        const char *p = n->str[1];
        sb_printf(b, "s->%s_changed = gy_combo(", id); gl_cstr(b, n->str[0], 0); sb_printf(b, ", &s->%s, ", id);
        while (*p) {                           /* "a\0" "b\0" "c\0": each item its own literal, so a digit after \0 stays a digit */
            char one[GL_STR];
            size_t l = strcspn(p, "|");
            memcpy(one, p, l); one[l] = 0;
            gl_cstr(b, one, 0); b->n--; b->p[b->n] = 0;   /* reopen the literal to add \0 */
            sb_puts(b, "\\0\"");
            p += l; if (*p) { p++; sb_puts(b, " "); }
        }
        sb_puts(b, ");\n");
        break;
    }
    case GK_FIELD:
        sb_printf(b, "s->%s_flags = gy_field(", id); gl_cstr(b, n->str[0], 0); sb_printf(b, ", s->%s, (int)sizeof s->%s, ", id, id);
        gl_cflags(b, n->flags, gl_c_field_flags, "0"); sb_puts(b, ", ");
        if (n->str[1][0]) gl_cstr(b, n->str[1], 0); else sb_puts(b, "NULL");
        sb_puts(b, ");\n"); break;
    case GK_SPACER: sb_puts(b, "gy_spacer();\n"); break;
    case GK_ICON: sb_printf(b, "gy_icon_glyph(0x%X);\n", gl_glyph(n->str[1])); break;
    case GK_IMAGE: sb_printf(b, "gy_image(s->%s_img, %d, %d);\n", id, n->n[0] / 1000, n->n[1] / 1000); break;
    case GK_SPINNER:
        if (n->str[0][0]) { sb_puts(b, "gy_spinner("); gl_cstr(b, n->str[0], 0); sb_puts(b, ");\n"); }
        else sb_puts(b, "gy_spinner(NULL);\n");
        break;
    case GK_SKELETON: sb_puts(b, "gy_skeleton("); gl_cnum(b, n->n[0], 1); sb_puts(b, ", "); gl_cnum(b, n->n[1], 1); sb_puts(b, ");\n"); break;
    case GK_TOAST:
        sb_printf(b, "if ((s->%s_clicked = gy_button(", id); gl_cstr(b, n->str[0], 0); sb_puts(b, "))) gy_toast(");
        gl_cstr(b, n->str[2], 0); sb_printf(b, ", %d);\n", n->n[0] / 1000); break;
    case GK_CONNECT:
        sb_puts(b, "gy_skeleton("); gl_cnum(b, n->n[0], 1); sb_puts(b, ", "); gl_cnum(b, n->n[1], 1); sb_puts(b, ");   /* the cell */\n");
        gl_cind(b, ind); sb_puts(b, "{   /* the box at its size, flown there by gy_connect */\n");
        gl_cind(b, ind + 1); sb_puts(b, "gy_rect c_ = gy_last_rect();\n");
        if (n->n[0]) { gl_cind(b, ind + 1); sb_puts(b, "c_.w = "); gl_cnum(b, n->n[0], 1); sb_puts(b, ";\n"); }
        if (n->n[1]) { gl_cind(b, ind + 1); sb_puts(b, "c_.h = "); gl_cnum(b, n->n[1], 1); sb_puts(b, ";\n"); }
        gl_cind(b, ind + 1); sb_puts(b, "gy_canvas_rect(gy_connect("); gl_cstr(b, n->str[0], 0); sb_puts(b, ", c_), gy_theme_get()->accent, 4);\n");
        gl_cind(b, ind); sb_puts(b, "}\n"); break;
    default: sb_puts(b, ";\n"); break;
    }
    if (n->str[3][0]) { gl_cind(b, ind); sb_puts(b, "gy_tip("); gl_cstr(b, n->str[3], 0); sb_puts(b, ");\n"); }
    if (n->dis) { gl_cind(b, ind); sb_puts(b, "gy_disable_end();\n"); }
}
/* the .h and the .c; base is the file name without its folder (for the #include) */
static int gl_gen(const gl_doc *d, const char *base, gl_sb *h, gl_sb *c) {
    const char *nm = d->name;
    char up[GL_ID];
    int i, j, k, tables = 0;
    for (i = 0; nm[i]; i++) up[i] = (char)(nm[i] >= 'a' && nm[i] <= 'z' ? nm[i] - 32 : nm[i]);
    up[i] = 0;
    /* the header */
    sb_printf(h, "/* %s.h - made by gylayout from a .gyl layout (gyl 1). Change the .gyl and generate again\n"
                 "   rather than editing this file. */\n", base);
    sb_printf(h, "#ifndef %s_LAYOUT_H\n#define %s_LAYOUT_H\n#include \"guicy.h\"\n\n", up, up);
    sb_printf(h, "/* the layout's state: the app reads and writes these between frames */\ntypedef struct %s_state {\n", nm);
    for (i = 0; i < d->count; i++) {
        const gl_node *n = &d->node[i];
        const char *id = n->id, *lb = gl_cmt(n->str[0]);
        switch (n->kind) {
        case GK_BUTTON: case GK_ACCENT: case GK_LINK: sb_printf(h, "    int %s_clicked;   /* 1 on the frame \"%s\" was clicked */\n", id, lb); break;
        case GK_TOGGLE: case GK_SWITCH: case GK_CHECK: sb_printf(h, "    int %s, %s_changed;   /* %s \"%s\": on; 1 on the frame it changed */\n", id, id, gl_kind_name[n->kind], lb); break;
        case GK_RADIO:
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_RADIO && !strcmp(d->node[j].str[1], n->str[1])) break;
            if (j == i) sb_printf(h, "    int %s;   /* the radio group's choice (the chosen radio's value) */\n", n->str[1]);
            sb_printf(h, "    int %s_changed;   /* radio \"%s\" (value %d): 1 on the frame it was chosen */\n", id, lb, n->n[0] / 1000);
            break;
        case GK_CHIPS: case GK_COMBO: sb_printf(h, "    int %s, %s_changed;   /* %s: the chosen item; 1 on the frame it changed */\n", id, id, gl_kind_name[n->kind]); break;
        case GK_SLIDER: case GK_NUMBER: sb_printf(h, "    float %s; int %s_changed;   /* %s \"%s\" */\n", id, id, gl_kind_name[n->kind], lb); break;
        case GK_PROGRESS: sb_printf(h, "    float %s;   /* progress, 0..1 */\n", id); break;
        case GK_FIELD: sb_printf(h, "    char %s[%d]; int %s_flags;   /* field \"%s\": the text; GY_EDIT_* this frame */\n", id, n->n[0] / 1000, id, lb); break;
        case GK_DOCK: sb_printf(h, "    float %s_size;   /* dock %s: its size in DIPs (0: the default) */\n", id, id); break;
        case GK_SPLIT: sb_printf(h, "    float %s_pos;   /* split %s: the first pane's size */\n", id, id); break;
        case GK_SPLITN: sb_printf(h, "    float %s_sizes[%d];   /* split %s: each pane's size in its unit (0: the default) */\n", id, gl_children(d, i), id); break;
        case GK_TILE: sb_printf(h, "    int %s_shown;   /* tile \"%s\" is shown this frame */\n", id, lb); break;
        case GK_TREE: sb_printf(h, "    int %s_open;   /* tree \"%s\" is open */\n", id, lb); break;
        case GK_HEADER: sb_printf(h, "    int %s_open;   /* header \"%s\" is open */\n", id, lb); break;
        case GK_TOAST: sb_printf(h, "    int %s_clicked;   /* 1 on the frame \"%s\" was clicked (it showed its toast) */\n", id, lb); break;
        case GK_IMAGE: sb_printf(h, "    int %s_img;   /* image \"%s\": gy_image_load's id (0: not loaded); the app frees it with gy_image_free */\n", id, gl_cmt(n->str[2])); break;
        case GK_TABLE:
            tables++;
            sb_printf(h, "    gy_table %s; gy_column %s_cols[%d]; int %s_flags;   /* table %s and what it did this frame */\n", id, id, gl_children(d, i), id, id);
            sb_printf(h, "    const char *(*%s_text)(void *user, int row, int col); void *%s_user;   /* the cells' text (NULL: \"<column> <row>\") */\n", id, id);
            if (n->flags & 1)
                sb_printf(h, "    unsigned char %s_sel[%d];   /* multi: 1 = data row selected; %s.sel points here (more rows than %d: point it at your own) */\n",
                          id, n->n[1] / 1000 + 1, id, n->n[1] / 1000);
            break;
        default: break;
        }
    }
    sb_printf(h, "    int unused_;   /* keeps the struct non-empty */\n} %s_state;\n\n", nm);
    sb_printf(h, "void %s_setup(%s_state *s);   /* the start values and the tile rules: once, after gy_open */\n", nm, nm);
    sb_printf(h, "void %s_frame(%s_state *s);   /* the layout: once a frame, inside the gy_frame() loop */\n\n#endif\n", nm, nm);
    /* setup */
    sb_printf(c, "/* %s.c - made by gylayout from a .gyl layout (gyl 1). Change the .gyl and generate again\n"
                 "   rather than editing this file. */\n#include <string.h>\n#include \"%s.h\"\n\n", base, base);
    sb_printf(c, "void %s_setup(%s_state *s) {\n    memset(s, 0, sizeof *s);\n", nm, nm);
    if (d->theme) sb_printf(c, "    gy_theme_mode(%s);\n", d->theme == GY_THEME_LIGHT ? "GY_THEME_LIGHT" : "GY_THEME_SYSTEM");
    for (i = 0; i < d->count; i++) {
        const gl_node *n = &d->node[i];
        const char *id = n->id;
        switch (n->kind) {
        case GK_TOGGLE: case GK_SWITCH: case GK_CHECK: case GK_CHIPS: case GK_COMBO:
            if (n->n[0]) sb_printf(c, "    s->%s = %d;\n", id, n->n[0] / 1000);
            break;
        case GK_RADIO:
            for (j = 0; j < i; j++) if (d->node[j].kind == GK_RADIO && !strcmp(d->node[j].str[1], n->str[1]) && d->node[j].n[1]) break;
            if (n->n[1] && j == i && n->n[0]) sb_printf(c, "    s->%s = %d;\n", n->str[1], n->n[0] / 1000);
            break;
        case GK_SLIDER: case GK_NUMBER: case GK_PROGRESS:
            if (n->n[0]) { sb_printf(c, "    s->%s = ", id); gl_cnum(c, n->n[0], 1); sb_puts(c, ";\n"); }
            break;
        case GK_IMAGE:
            if (n->str[2][0]) { sb_printf(c, "    s->%s_img = gy_image_load(", id); gl_cstr(c, n->str[2], 0); sb_puts(c, ");   /* relative to the app's working folder */\n"); }
            break;
        case GK_FIELD:
            if (n->str[2][0]) { sb_printf(c, "    memcpy(s->%s, ", id); gl_cstr(c, n->str[2], 0); sb_puts(c, ", sizeof "); gl_cstr(c, n->str[2], 0); sb_puts(c, ");\n"); }
            break;
        case GK_TABLE: {
            int e = gl_end(d, i);
            for (k = 0, j = i + 1; j < e; j++, k++) {
                const gl_node *cn = &d->node[j];
                sb_printf(c, "    s->%s_cols[%d] = (gy_column){ ", id, k); gl_cstr(c, cn->str[0], 0); sb_puts(c, ", ");
                gl_cnum(c, cn->n[0], 1); sb_puts(c, ", "); gl_cnum(c, cn->n[1], 1); sb_puts(c, ", "); gl_cnum(c, cn->n[0], 1); sb_puts(c, ", ");
                gl_cflags(c, cn->flags, gl_c_col_flags, "0"); sb_printf(c, " };   /* %s */\n", cn->id);
            }
            sb_printf(c, "    gy_table_init(&s->%s, s->%s_cols, %d, %d, ", id, id, k, n->n[1] / 1000);
            gl_cflags(c, n->flags, gl_c_table_flags, "0"); sb_puts(c, ");\n");
            if (n->n[2]) sb_printf(c, "    s->%s.frozen = %d;\n", id, n->n[2] / 1000);
            if (n->flags & 1) sb_printf(c, "    s->%s.sel = s->%s_sel;   /* GY_TABLE_MULTI needs it */\n", id, id);
            break;
        }
        case GK_TILE:
            if (n->e || n->n[0] || n->n[1] || n->str[1][0] || n->flags) {
                sb_puts(c, "    gy_tile_rule("); gl_cstr(c, n->str[0], 0); sb_puts(c, ", (gy_rule){ ");
                k = 0;
                if (n->e) { sb_printf(c, ".side = %s", gl_c_sides[n->e]); k = 1; }
                if (n->n[0]) { sb_printf(c, "%s.w = ", k ? ", " : ""); gl_cnum(c, n->n[0], 1); k = 1; }
                if (n->n[1]) { sb_printf(c, "%s.h = ", k ? ", " : ""); gl_cnum(c, n->n[1], 1); k = 1; }
                if (n->str[1][0]) { sb_printf(c, "%s.tab_of = ", k ? ", " : ""); gl_cstr(c, n->str[1], 0); k = 1; }
                if (n->flags) { sb_printf(c, "%s.lock = ", k ? ", " : ""); gl_cflags(c, n->flags, gl_c_tile_locks, "0"); }
                sb_puts(c, " });\n");
            }
            break;
        default: break;
        }
    }
    sb_puts(c, "}\n\n");
    /* frame */
    sb_printf(c, "void %s_frame(%s_state *s) {\n", nm, nm);
    for (i = 0; i < d->count; i++) {
        const gl_node *n = &d->node[i];
        int e = gl_end(d, i), wv[GL_LIST];
        if (n->kind == GK_ROW) {
            k = gl_widths(n->str[1], wv);
            sb_printf(c, "    const float %s_widths[%d] = { ", n->id, k);
            for (j = 0; j < k; j++) { if (j) sb_puts(c, ", "); gl_cnum(c, wv[j], 1); }
            sb_puts(c, " };\n");
        } else if (n->kind == GK_ITEMS || n->kind == GK_SPLITN) {
            sb_printf(c, "    const gy_item %s_%s[%d] = { ", n->id, n->kind == GK_ITEMS ? "cells" : "panes", gl_children(d, i));
            for (k = 0, j = i + 1; j < e; j = gl_end(d, j), k++) { if (k) sb_puts(c, ", "); gl_citem(c, &d->node[j], n->kind == GK_SPLITN); }
            sb_puts(c, " };\n");
        } else if (n->kind == GK_CHIPS) {
            const char *p = n->str[1];
            sb_printf(c, "    static const char *const %s_items[%d] = { ", n->id, gl_items_count(p));
            while (*p) {
                char one[GL_STR];
                size_t l = strcspn(p, "|");
                memcpy(one, p, l); one[l] = 0;
                gl_cstr(c, one, 0);
                p += l; if (*p) { p++; sb_puts(c, ", "); }
            }
            sb_puts(c, " };\n");
        } else if (n->kind == GK_TABLE) {
            sb_printf(c, "    static const char *const %s_sample[%d] = { ", n->id, gl_children(d, i));
            for (k = 0, j = i + 1; j < e; j++, k++) { if (k) sb_puts(c, ", "); gl_cstr(c, d->node[j].str[0], 0); }
            sb_puts(c, " };\n");
        }
    }
    if (tables) sb_puts(c, "    int r, c;\n");
    {   /* a layout whose nodes make no field never reads s (-Wunused-parameter) */
        char fl[GL_FIELDS][GL_ID + 16];
        for (i = 0; i < d->count && !gl_fields(&d->node[i], fl); i++) {}
        if (i == d->count) sb_puts(c, "    (void)s;\n");
    }
    gl_gen_kids(d, -1, c, 1);
    sb_puts(c, "}\n");
    return !h->bad && !c->bad;
}
