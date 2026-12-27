/* gylayout.c - GUICy's layout designer: place rows, splits, docks, item rows, panes, scroll regions,
   panels, tiles and widgets on a canvas at the app's size, save the layout as a .gyl file, and
   generate the C that makes the same GUICy calls. The canvas is GUICy's real drawing of the layout:
   gylayout runs itself off screen (--render) with the same calls the generated C makes.

   Build:   clang -O2 tools/gylayout/gylayout.c -lgdi32 -luser32 -lcomdlg32   (build.cmd does it)
   Run:     gylayout.exe [file.gyl]                     the designer (keys: README, "gylayout")
            gylayout.exe --shot OUT.png W H [file.gyl]  the designer's own page off screen, as a PNG
            gylayout.exe --canvas OUT.png W H file.gyl  the layout's picture alone (the gate compares it)
            gylayout.exe --grid OUT.png file.gyl        the layout at 100, 150 and 225 %, dark (top) and light (bottom)
            gylayout.exe --gen file.gyl OUTDIR          write OUTDIR/<name>.h and <name>.c
            gylayout.exe --resave file.gyl OUT.gyl      read and write again (the same bytes when it is canonical)
            gylayout.exe --selftest                     the editing actions and keys, off screen (the gate runs it)
            gylayout.exe --names < names.txt            the C names a generated name could be (the gate's macro check)
   Paths on the command line may hold any Unicode character.
   The .gyl format: docs/gyl-format.md. */
#define GUICY_IMPLEMENTATION
#include "../../guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "gyl.h"
#include "gyl_shot.h"

/* --- the document, the selection, undo ---------------------------------------------------------- */
static gl_doc doc, tmp;           /* the layout; a scratch copy for trying a change */
static int sel = -1;              /* the selected node; -1 the layout itself */
static wchar_t path_w[MAX_PATH];  /* the file, "" when never saved */
static char path_u[MAX_PATH * 3];
static char status[300];
static int unsaved, gen = 1, need_sync = 1, snap = 1, outlines = 1, shot_mode;
#define HIST_MAX 200
typedef struct { char *text; int sel; wchar_t path[MAX_PATH]; } hist_t;   /* a step: the layout, the selection, the file */
static hist_t hist[HIST_MAX];
static int hist_n, hist_at = -1, last_key;

static const char *const starter =
    "gyl 1\nname layout\nsize 640 400\n"
    "section title label=\"A new layout\"\n"
    "text text1 label=\"Pick a kind on the left (or press its key) to add it after the selection.\"\n"
    "row row1 widths=\"120 -1\"\n"
    "  text text2 label=\"Name\"\n"
    "  field name label=\"##name\" hint=\"Type here\"\n"
    "  text text3 label=\"Volume\"\n"
    "  slider volume label=\"##volume\" value=0.62\n"
    "accent ok label=\"OK\"\n";

static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); vsnprintf(status, sizeof status, fmt, ap); va_end(ap);
}
static char *doc_text(gl_doc *d) {
    gl_sb b = { 0 };
    if (!gl_save(d, &b)) { sb_free(&b); return NULL; }
    return b.p;
}
static void set_path(const wchar_t *p);
static void hist_set(int at) {
    char *t = doc_text(&doc);
    if (!t) return;
    free(hist[at].text);
    hist[at].text = t; hist[at].sel = sel;
    wcscpy(hist[at].path, path_w);             /* undo across Open or New brings the file back too */
}
static void hist_push(void) {
    int i;
    for (i = hist_at + 1; i < hist_n; i++) { free(hist[i].text); hist[i].text = NULL; }
    hist_n = hist_at + 1;
    if (hist_n == HIST_MAX) { free(hist[0].text); memmove(hist, hist + 1, sizeof(hist_t) * (HIST_MAX - 1)); hist[HIST_MAX - 1].text = NULL; hist_n--; }
    hist_at = hist_n++;
    hist_set(hist_at);
}
static void hist_load(int at) {
    char err[256] = "out of memory";
    if (!hist[at].text || !gl_parse(hist[at].text, strlen(hist[at].text), &doc, err, sizeof err)) { say("undo: %s", err); return; }
    hist_at = at;
    set_path(hist[at].path);
    sel = hist[at].sel < doc.count ? hist[at].sel : -1;
    gen++; need_sync = 1; unsaved = 1; last_key = 0;
}
/* the document changed (it passed gl_check): one undo step, or the same step again for key != 0 */
static void commit(int key) {
    if (key && key == last_key && hist_at >= 0) hist_set(hist_at); else hist_push();
    last_key = key;
    gen++; unsaved = 1;
    if (!key) need_sync = 1;
}
/* take tmp as the document when it passes the checks */
static int take(int key, int new_sel) {
    char err[256];
    if (!gl_check(&tmp, err, sizeof err)) { say("Not done: %s", err); return 0; }
    memcpy(&doc, &tmp, sizeof doc);
    sel = new_sel;
    commit(key);
    return 1;
}

/* --- node moves on the pre-order array ---------------------------------------------------------- */
static gl_node blockbuf[GL_MAXN];
/* move nodes [a, b) to sit before index `to` of the array as it is (to outside [a, b]), depths + dd;
   returns the block's new start */
static int move_block(gl_doc *d, int a, int b, int to, int dd) {
    int n = b - a, k;
    if (to == a || to == b) { for (k = a; k < b; k++) d->node[k].depth += dd; return a; }   /* in place (it once ran memmove with a size below 0) */
    memcpy(blockbuf, d->node + a, sizeof(gl_node) * (size_t)n);
    for (k = 0; k < n; k++) blockbuf[k].depth += dd;
    if (to > b) { memmove(d->node + a, d->node + b, sizeof(gl_node) * (size_t)(to - b)); to -= n; }
    else { memmove(d->node + to + n, d->node + to, sizeof(gl_node) * (size_t)(a - to)); }
    memcpy(d->node + to, blockbuf, sizeof(gl_node) * (size_t)n);
    return to;
}
static int insert_nodes(gl_doc *d, int at, const gl_node *nodes, int n) {
    if (d->count + n > GL_MAXN) return 0;
    memmove(d->node + at + n, d->node + at, sizeof(gl_node) * (size_t)(d->count - at));
    memcpy(d->node + at, nodes, sizeof(gl_node) * (size_t)n);
    d->count += n;
    return 1;
}
static int id_used(const gl_doc *d, const char *id) {
    int i;
    for (i = 0; i < d->count; i++) if (!strcmp(d->node[i].id, id)) return 1;
    return 0;
}
static int tile_used(const gl_doc *d, const char *name) {
    int i;
    for (i = 0; i < d->count; i++) if (d->node[i].kind == GK_TILE && !strcmp(d->node[i].str[0], name)) return 1;
    return 0;
}
/* a fresh id "<prefix><n>", the prefix cut so the number always fits in an id (a 23-byte prefix once lost its
   number and came out as the id it was copied from); returns n, 0 when there is none */
static int fresh_id(const gl_doc *d, const char *prefix, char *out) {
    int k;
    for (k = 1; k < 100000; k++) {
        char num[8];
        int nl = snprintf(num, sizeof num, "%d", k), pl = (int)strlen(prefix);
        if (pl > GL_ID - 1 - nl) pl = GL_ID - 1 - nl;
        snprintf(out, GL_ID, "%.*s%s", pl, prefix, num);
        if (!gl_ident_why(out) && !id_used(d, out)) return k;
    }
    out[0] = 0;
    return 0;
}

/* the smallest value (in thousandths) no other radio of node self's group holds; its own when all are taken */
static int radio_free_value(const gl_doc *d, int self) {
    int v, i;
    for (v = 0; v <= 1000; v++) {
        for (i = 0; i < d->count; i++)
            if (i != self && d->node[i].kind == GK_RADIO && !strcmp(d->node[i].str[1], d->node[self].str[1]) && d->node[i].n[0] == v * 1000) break;
        if (i == d->count) return v * 1000;
    }
    return d->node[self].n[0];
}

/* --- adding ------------------------------------------------------------------------------------- */
static void default_label(gl_node *n, int num) {
    static const char *const word[GK_COUNT] = { 0, 0, 0, 0, 0, 0, 0, 0, "Details", "Tile", 0, "Column", "Text", 0, "Section",
        "Button", "OK", "Toggle", "Switch", "Check", "Choice", 0, "Slider", "Number", 0, "Combo", "Field", "Link", 0 };
    if (word[n->kind]) snprintf(n->str[0], GL_STR, "%s %d", word[n->kind], num);
    switch (n->kind) {
    case GK_ROW: strcpy(n->str[1], "120 -1"); break;
    case GK_WRAP: strcpy(n->str[0], "A longer text that wraps to the width of its cell; the row grows to fit it."); break;
    case GK_CHIPS: case GK_COMBO: strcpy(n->str[1], "One|Two|Three"); break;
    case GK_FIELD: strcpy(n->str[1], "Type here"); break;
    case GK_RADIO: strcpy(n->str[1], "choice"); break;
    case GK_SPINNER: snprintf(n->str[0], GL_STR, "Loading %d", num); break;
    case GK_TOAST: snprintf(n->str[0], GL_STR, "Notify %d", num); strcpy(n->str[2], "Saved."); break;
    case GK_CONNECT: snprintf(n->str[0], GL_STR, "thing%d", num); break;
    case GK_HEADER: snprintf(n->str[0], GL_STR, "Header %d", num); break;
    case GK_LISTKEY: n->n[0] = num * 1000; break;
    default: break;
    }
}
/* the new node(s) of a kind: one node, or a container with what it must hold */
static int template_of(int kind, gl_node *t) {
    int n = 1, k;
    gl_defaults(&t[0], kind);
    if (kind == GK_SPLIT || kind == GK_SPLITN) { n = kind == GK_SPLIT ? 3 : 4; for (k = 1; k < n; k++) { gl_defaults(&t[k], GK_PANE); t[k].depth = 1; } }
    if (kind == GK_TABLE) { n = 3; for (k = 1; k < 3; k++) { gl_defaults(&t[k], GK_COL); t[k].depth = 1; } }
    if (kind == GK_ITEMS) { n = 3; for (k = 1; k < 3; k++) { gl_defaults(&t[k], GK_BUTTON); t[k].depth = 1; t[k].cu = 3; t[k].cv = 0; } }
    return n;
}
/* name the nodes [at, at+n) of tmp, which have no ids yet */
static void name_new(int at, int n) {
    int k, i, num;
    for (k = 0; k < n; k++) {
        gl_node *nd = &tmp.node[at + k];
        char id[GL_ID];
        num = fresh_id(&tmp, gl_kind_name[nd->kind], id);
        strcpy(nd->id, id);
        default_label(nd, num);
        if (nd->kind == GK_COL) strcpy(nd->str[0], k == 1 ? "Name" : k == 2 ? "Size" : "Column");
        if (nd->kind == GK_TILE) { nd->str[0][0] = 0; for (i = num; i < num + 1000; i++) { char nm[GL_STR]; snprintf(nm, sizeof nm, "Tile %d", i); if (!tile_used(&tmp, nm)) { strcpy(nd->str[0], nm); break; } } }
        if (nd->kind == GK_RADIO) nd->n[0] = radio_free_value(&tmp, at + k);   /* a value its group has not got (a count repeated one after a delete) */
    }
}
static int can_hold(int kind) { return !gl_is_widget(kind) && kind != GK_COL; }
static void add_kind(int kind) {
    gl_node t[4];
    int n = template_of(kind, t), c, at, dep, k;
    int cand_at[4], cand_dep[4], nc = 0;
    if (sel >= 0 && can_hold(doc.node[sel].kind)) { cand_at[nc] = gl_end(&doc, sel); cand_dep[nc++] = doc.node[sel].depth + 1; }
    if (sel >= 0) { cand_at[nc] = gl_end(&doc, sel); cand_dep[nc++] = doc.node[sel].depth; }
    if (kind == GK_DOCK) { for (k = 0; k < doc.count && (doc.node[k].depth || doc.node[k].kind == GK_DOCK); k++) {} cand_at[nc] = k; cand_dep[nc++] = 0; }
    cand_at[nc] = doc.count; cand_dep[nc++] = 0;
    for (c = 0; c < nc; c++) {
        char err[256];
        at = cand_at[c]; dep = cand_dep[c];
        memcpy(&tmp, &doc, sizeof doc);
        for (k = 0; k < n; k++) t[k].depth = (k ? 1 : 0) + dep;
        if (!insert_nodes(&tmp, at, t, n)) { say("Not done: at most %d nodes", GL_MAXN); return; }
        name_new(at, n);
        if (gl_cell_kind(&tmp, at) == 1) { tmp.node[at].cu = 3; tmp.node[at].cv = 0; }   /* in an items row: its own width */
        if (gl_check(&tmp, err, sizeof err)) { take(0, at); say("Added %s %s", gl_kind_name[kind], tmp.node[at].id); return; }
        if (c == nc - 1) say("Can't add a %s here: %s", gl_kind_name[kind], err);
    }
}

/* --- the other edits ----------------------------------------------------------------------------- */
static void act_delete(void) {
    int e, n;
    if (sel < 0) { say("Select a node to delete"); return; }
    memcpy(&tmp, &doc, sizeof doc);
    e = gl_end(&tmp, sel); n = e - sel;
    memmove(tmp.node + sel, tmp.node + e, sizeof(gl_node) * (size_t)(tmp.count - e));
    tmp.count -= n;
    if (take(0, sel < tmp.count && (sel == 0 || tmp.node[sel].depth >= doc.node[sel].depth) ? sel : gl_parent(&doc, sel))) say("Deleted %d node(s)", n);
}
/* copies at tmp's [at, at+n) get names of their own: an id still free (a cut's) stays, else "<base><n>"; a tile
   label likewise, else "<label> (n)"; a radio a value its group has not got, and only the original stays chosen */
static void name_copies(int at, int n) {
    int k, i;
    for (k = 0; k < n; k++) {
        gl_node *nd = &tmp.node[at + k];
        char base[GL_ID], id[GL_ID];
        size_t l = strlen(nd->id);
        memcpy(base, nd->id, l + 1);
        nd->id[0] = 0;
        if (id_used(&tmp, base) || gl_ident_why(base)) {
            while (l > 1 && base[l - 1] >= '0' && base[l - 1] <= '9') l--;
            base[l] = 0;
            fresh_id(&tmp, base, id); strcpy(nd->id, id);
        } else strcpy(nd->id, base);
        if (nd->kind == GK_TILE) {
            char lb[GL_STR], nm[GL_STR];
            int m, cut;
            strcpy(lb, nd->str[0]); nd->str[0][0] = 0;
            if (!tile_used(&tmp, lb)) { strcpy(nd->str[0], lb); continue; }
            cut = (int)strlen(lb);
            if (cut > 56) { cut = 56; while (cut > 0 && ((unsigned char)lb[cut] & 0xC0) == 0x80) cut--; }   /* on a character's start */
            for (m = 2; m < 1000; m++) { snprintf(nm, sizeof nm, "%.*s (%d)", cut, lb, m); if (!tile_used(&tmp, nm)) break; }
            strcpy(nd->str[0], nm);
        }
        if (nd->kind == GK_RADIO) {
            nd->n[0] = radio_free_value(&tmp, at + k);
            for (i = 0; i < tmp.count; i++)
                if (i != at + k && tmp.node[i].kind == GK_RADIO && tmp.node[i].n[1] && !strcmp(tmp.node[i].str[1], nd->str[1])) { nd->n[1] = 0; break; }
        }
    }
}
static void act_dup(void) {
    int e, n;
    if (sel < 0) { say("Select a node to duplicate"); return; }
    memcpy(&tmp, &doc, sizeof doc);
    e = gl_end(&tmp, sel); n = e - sel;
    if (!insert_nodes(&tmp, e, tmp.node + sel, n)) { say("Not done: at most %d nodes", GL_MAXN); return; }
    name_copies(e, n);
    if (take(0, e)) say("Duplicated %s as %s", doc.node[sel].id, tmp.node[e].id);
}
/* the clipboard: a subtree, its depths from 0 (kept in the designer, not Windows' clipboard) */
static gl_node clip[GL_MAXN];
static int clip_n;
static void act_copy(int cut) {
    int e, k;
    if (sel < 0) { say("Select a node to %s", cut ? "cut" : "copy"); return; }
    e = gl_end(&doc, sel); clip_n = e - sel;
    memcpy(clip, doc.node + sel, sizeof(gl_node) * (size_t)clip_n);
    for (k = 0; k < clip_n; k++) clip[k].depth -= doc.node[sel].depth;
    if (!cut) { say("Copied %s (%d node%s): Ctrl+V pastes it after the selection", doc.node[sel].id, clip_n, clip_n == 1 ? "" : "s"); return; }
    act_delete();
    say("Cut %s (%d node%s): Ctrl+V puts it back", clip[0].id, clip_n, clip_n == 1 ? "" : "s");
}
/* the clipboard into the selection, else after it, else at the root's end: the first place the checks take */
static void act_paste(void) {
    int cand_at[3], cand_dep[3], nc = 0, c, k;
    char err[256] = "";
    if (!clip_n) { say("Nothing to paste: copy (Ctrl+C) or cut (Ctrl+X) a node first"); return; }
    if (sel >= 0 && can_hold(doc.node[sel].kind)) { cand_at[nc] = gl_end(&doc, sel); cand_dep[nc++] = doc.node[sel].depth + 1; }
    if (sel >= 0) { cand_at[nc] = gl_end(&doc, sel); cand_dep[nc++] = doc.node[sel].depth; }
    cand_at[nc] = doc.count; cand_dep[nc++] = 0;
    for (c = 0; c < nc; c++) {
        if (cand_dep[c] + clip[0].depth >= GL_DEPTH) continue;
        memcpy(&tmp, &doc, sizeof doc);
        if (!insert_nodes(&tmp, cand_at[c], clip, clip_n)) { say("Not done: at most %d nodes", GL_MAXN); return; }
        for (k = 0; k < clip_n; k++) tmp.node[cand_at[c] + k].depth += cand_dep[c];
        name_copies(cand_at[c], clip_n);
        if (gl_check(&tmp, err, sizeof err)) { take(0, cand_at[c]); say("Pasted %s", doc.node[sel].id); return; }
    }
    say("Can't paste here: %s", err);
}
static int prev_sibling(const gl_doc *d, int i) {
    int j;
    for (j = i - 1; j >= 0 && d->node[j].depth >= d->node[i].depth; j--) if (d->node[j].depth == d->node[i].depth) return j;
    return -1;
}
static void act_move(int dir) {   /* -1 up, 1 down, 2 into the node above, -2 out of its parent */
    int e, p;
    if (sel < 0) { say("Select a node to move"); return; }
    memcpy(&tmp, &doc, sizeof doc);
    e = gl_end(&tmp, sel);
    if (dir == -1) {
        if ((p = prev_sibling(&tmp, sel)) < 0) { say("It is the first in its parent"); return; }
        take(0, move_block(&tmp, sel, e, p, 0));
    } else if (dir == 1) {
        if (e >= tmp.count || tmp.node[e].depth != tmp.node[sel].depth) { say("It is the last in its parent"); return; }
        take(0, move_block(&tmp, sel, e, gl_end(&tmp, e), 0));
    } else if (dir == 2) {
        if ((p = prev_sibling(&tmp, sel)) < 0) { say("No node above it at its level to go into"); return; }
        if (tmp.node[sel].depth + 1 >= GL_DEPTH) { say("At most %d levels", GL_DEPTH); return; }
        for (p = sel; p < e; p++) tmp.node[p].depth++;
        if (gl_cell_kind(&tmp, sel) == 1) { tmp.node[sel].cu = 3; tmp.node[sel].cv = 0; }
        take(0, sel);
    } else {
        if ((p = gl_parent(&tmp, sel)) < 0) { say("It is at the root already"); return; }
        take(0, move_block(&tmp, sel, e, gl_end(&tmp, p), -1));
    }
}
/* the size [ and ] change: a px cell's size, else the kind's first size in DIPs */
static int *main_size(gl_doc *d, int i, int *min) {
    gl_node *n = &d->node[i];
    const gl_prop *p;
    *min = 0;
    if (gl_cell_kind(d, i) && n->cu == 0) return &n->cv;
    for (p = gl_kind_props[n->kind]; p->key; p++) if (p->dip) { *min = p->lo; return gl_num_slot(n, p, 0); }
    return NULL;
}
static void act_size(int steps) {
    int *v, mn, s = snap * 1000, nv;
    if (sel < 0) { say("Select a node to size"); return; }
    memcpy(&tmp, &doc, sizeof doc);
    if (!(v = main_size(&tmp, sel, &mn))) { say("A %s has no size to step", gl_kind_name[tmp.node[sel].kind]); return; }
    nv = (int)floor((double)*v / s + 0.5) * s + steps * s;
    if (nv < mn) nv = mn;
    if (nv > GL_MAXV) nv = GL_MAXV;
    *v = nv;
    if (take(-(sel + 1), sel)) { char t[32]; gl_numtext(nv, t); say("%s: size %s DIPs (snap %d)", tmp.node[sel].id, t, snap); need_sync = 1; }
}

/* --- files --------------------------------------------------------------------------------------- */
static char *read_all_w(const wchar_t *p, size_t *len) {
    FILE *f = _wfopen(p, L"rb");
    char *b;
    long n;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || n > GL_FILE || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    b = (char *)malloc((size_t)n + 1);
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    if (b) { b[n] = 0; *len = (size_t)n; }
    return b;
}
/* all or nothing: a temporary file beside it, then a rename over it */
static int write_all_w(const wchar_t *p, const char *data, size_t len) {
    wchar_t t[MAX_PATH + 8];
    FILE *f;
    int ok;
    if (wcslen(p) + 5 >= MAX_PATH + 8) return 0;
    swprintf(t, MAX_PATH + 8, L"%ls.new", p);
    if (!(f = _wfopen(t, L"wb"))) return 0;
    ok = fwrite(data, 1, len, f) == len;
    ok = fclose(f) == 0 && ok;
    if (ok) ok = MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING) != 0;
    if (!ok) DeleteFileW(t);
    return ok;
}
static void set_path(const wchar_t *p) {
    wcsncpy(path_w, p, MAX_PATH - 1); path_w[MAX_PATH - 1] = 0;
    WideCharToMultiByte(CP_UTF8, 0, path_w, -1, path_u, sizeof path_u, NULL, NULL);
}
static int load_path(const wchar_t *p) {
    size_t len;
    char *t = read_all_w(p, &len), err[256];
    if (!t) { say("Could not read the file (or it is bigger than 1 MB)"); return 0; }
    if (!gl_parse(t, len, &tmp, err, sizeof err)) { free(t); say("Not opened: %s", err); return 0; }
    free(t);
    memcpy(&doc, &tmp, sizeof doc);
    set_path(p);
    sel = doc.count ? 0 : -1;
    commit(0); unsaved = 0;
    say("Opened %s", path_u);
    return 1;
}
static int load_path_u8(const char *u8) {
    wchar_t w[MAX_PATH];
    if (!MultiByteToWideChar(CP_UTF8, 0, u8, -1, w, MAX_PATH)) { say("The path is too long"); return 0; }
    return load_path(w);
}
/* GUICy's own Open and Save dialogs (gy_file_open / gy_file_save); 1 when a file was picked */
static const char *st_dialog;                  /* the self test's answer to a dialog (never a window off screen) */
static int file_dialog(int save) {
    char buf[MAX_PATH * 3];
    int r;
    if (shot_mode) { if (!st_dialog) return 0; snprintf(buf, sizeof buf, "%s", st_dialog); r = 1; }
    else r = save ? gy_file_save("Layouts|*.gyl|All files|*.*", buf, (int)sizeof buf) : gy_file_open("Layouts|*.gyl|All files|*.*", buf, (int)sizeof buf);
    if (r < 0) { say("The file dialog failed: %s", gy_last_error()); return 0; }
    if (r == 0) return 0;
    if (save) { wchar_t w[MAX_PATH]; if (!MultiByteToWideChar(CP_UTF8, 0, buf, -1, w, MAX_PATH)) { say("The path is too long"); return 0; } set_path(w); return 1; }
    return load_path_u8(buf);
}
/* files dropped on the window: the first .gyl among them is opened (the rest are named in the status line) */
static int open_dropped(int n, const char *(*nth)(int)) {
    int i;
    for (i = 0; i < n; i++) {
        const char *p = nth(i);
        size_t l = strlen(p);
        if (l > 4 && !_stricmp(p + l - 4, ".gyl")) return load_path_u8(p);
    }
    say("Dropped %d file%s, none of them a .gyl layout", n, n == 1 ? "" : "s");
    return 0;
}
/* the folder of the layout's file (an image's path is relative to it on the canvas), or "" when never saved */
static void layout_dir(wchar_t *out) {
    wchar_t *s;
    wcscpy(out, path_w);
    s = wcsrchr(out, L'\\'); if (!s || wcsrchr(out, L'/') > s) s = wcsrchr(out, L'/');
    if (s) *s = 0; else out[0] = 0;
}
static void act_save(int as) {
    char *t;
    wchar_t was[MAX_PATH];
    int i;
    wcscpy(was, path_w);
    if ((as || !path_w[0]) && !file_dialog(1)) return;
    if (!(t = doc_text(&doc))) { set_path(was); say("Out of memory"); return; }
    if (write_all_w(path_w, t, strlen(t))) {
        unsaved = 0; say("Saved %s", path_u);
        /* Save As: the steps of the old file are this file's now (else an undo took the old file back, and Ctrl+S
           wrote over it) */
        for (i = 0; i < hist_n; i++) if (!wcscmp(hist[i].path, was)) wcscpy(hist[i].path, path_w);
    } else {                                   /* a failed Save As keeps the old file (else the steps still named it, a
                                                  later good Ctrl+S retargeted nothing, and undo then Ctrl+S overwrote it) */
        say("Could not write %s", path_u);
        set_path(was);
    }
    free(t);
}
/* OUTDIR/<name>.h and .c; 1 on success */
static int gen_files(const gl_doc *d, const wchar_t *dir, char *msg, int cap) {
    gl_sb h = { 0 }, c = { 0 };
    wchar_t p[MAX_PATH], nm[GL_ID];
    int ok;
    MultiByteToWideChar(CP_UTF8, 0, d->name, -1, nm, GL_ID);
    ok = gl_gen(d, d->name, &h, &c);
    if (ok) { swprintf(p, MAX_PATH, L"%ls\\%ls.h", dir, nm); ok = write_all_w(p, h.p, h.n); }
    if (ok) { swprintf(p, MAX_PATH, L"%ls\\%ls.c", dir, nm); ok = write_all_w(p, c.p, c.n); }
    snprintf(msg, (size_t)cap, ok ? "Wrote %s.h and %s.c" : "Could not write %s.h / %s.c", d->name, d->name);
    sb_free(&h); sb_free(&c);
    return ok;
}
static void act_gen(void) {
    wchar_t dir[MAX_PATH];
    char m[200];
    if (!path_w[0]) {                          /* never saved: save it first, the C goes beside it */
        act_save(0);
        if (!path_w[0] || unsaved) { say("Save the layout first: the C goes beside it"); return; }
    }
    layout_dir(dir);
    if (!dir[0]) wcscpy(dir, L".");
    gen_files(&doc, dir, m, sizeof m);
    say("%s beside the layout (%s_setup, %s_frame)", m, doc.name, doc.name);
}
static void act_new(void) {
    char err[256];
    if (!gl_parse(starter, strlen(starter), &doc, err, sizeof err)) { say("%s", err); return; }
    path_w[0] = 0; path_u[0] = 0;
    sel = -1;
    commit(0);
    say("A new layout (Ctrl+Z brings the old one back)");
}
static void act_undo(int redo) {
    if (redo ? hist_at + 1 >= hist_n : hist_at <= 0) { say(redo ? "Nothing to redo" : "Nothing to undo"); return; }
    hist_load(hist_at + (redo ? 1 : -1));
    say(redo ? "Redone (%d of %d)" : "Undone (%d of %d)", hist_at + 1, hist_n);
}

/* --- the canvas: gylayout --render in a hidden child process ---------------------------------- */
typedef struct { float x, y, w, h; int drawn; } nrect;
static int canvas_img, canvas_w, canvas_h, canvas_gen, canvas_n;
static nrect canvas_r[GL_MAXN];
static unsigned changed_at;
static uint32_t canvas_corner;    /* the canvas's top-left pixel (the self test reads the layout's theme from it) */
static gy_rect canvas_area;       /* where the canvas went this frame, and its scale (1, or less to fit) */
static float canvas_fit = 1;
static int last_gen_seen;
static int render_canvas(void) {
    wchar_t exe[MAX_PATH], cmd[MAX_PATH + 64], dir[MAX_PATH];
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    HANDLE in_r, in_w, out_r, out_w;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    char *t = doc_text(&doc), *buf = NULL;
    size_t n = 0, cap = 0;
    DWORD got, ex = 1;
    float sc = gy_scale();
    int pw = (int)(doc.w * sc + 0.5f), ph = (int)(doc.h * sc + 0.5f), ok = 0;
    canvas_gen = gen;
    if (!t) return 0;
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    swprintf(cmd, MAX_PATH + 64, L"\"%ls\" --render %d %d %.4f", exe, pw, ph, (double)sc);
    if (!CreatePipe(&in_r, &in_w, &sa, 0)) { free(t); return 0; }
    if (!CreatePipe(&out_r, &out_w, &sa, 0)) { CloseHandle(in_r); CloseHandle(in_w); free(t); return 0; }
    SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(out_r, HANDLE_FLAG_INHERIT, 0);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in_r; si.hStdOutput = out_w; si.hStdError = out_w;
    layout_dir(dir);                           /* an image's path is relative to the layout's folder */
    if (!CreateProcessW(exe, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, NULL, dir[0] ? dir : NULL, &si, &pi)) {
        CloseHandle(in_r); CloseHandle(in_w); CloseHandle(out_r); CloseHandle(out_w); free(t);
        say("Canvas: could not start the renderer");
        return 0;
    }
    CloseHandle(in_r); CloseHandle(out_w);
    {   /* the child reads all of its input before it writes anything */
        size_t at = 0, len = strlen(t);
        while (at < len && WriteFile(in_w, t + at, (DWORD)(len - at), &got, NULL) && got) at += got;
    }
    CloseHandle(in_w);
    free(t);
    for (;;) {
        if (n + 65536 > cap) { char *q; cap = cap ? cap * 2 : (size_t)pw * ph * 4 + 65536 * 4; if (!(q = (char *)realloc(buf, cap))) break; buf = q; }
        if (!ReadFile(out_r, buf + n, 65536, &got, NULL) || !got) break;
        n += got;
    }
    CloseHandle(out_r);
    WaitForSingleObject(pi.hProcess, 10000);
    GetExitCodeProcess(pi.hProcess, &ex);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    if (ex == 0 && buf && n >= 16 && !memcmp(buf, "GYLR", 4)) {
        int w, h, c;
        memcpy(&w, buf + 4, 4); memcpy(&h, buf + 8, 4); memcpy(&c, buf + 12, 4);
        if (w == pw && h == ph && c >= 0 && c <= GL_MAXN && n == 16 + (size_t)w * h * 4 + (size_t)c * sizeof(nrect)) {
            if (canvas_img && (canvas_w != w || canvas_h != h)) { gy_image_free(canvas_img); canvas_img = 0; }
            if (canvas_img) gy_image_update(canvas_img, buf + 16, GY_FMT_BGRA_PM);
            else canvas_img = gy_image_make(w, h, buf + 16, GY_FMT_BGRA_PM);
            canvas_w = w; canvas_h = h; canvas_n = c;
            memcpy(canvas_r, buf + 16 + (size_t)w * h * 4, (size_t)c * sizeof(nrect));
            ok = 1;
        }
    }
    if (ok) memcpy(&canvas_corner, buf + 16, 4);
    if (!ok) say("Canvas: the renderer failed (%lu)", (unsigned long)ex);
    free(buf);
    return ok;
}

/* --- the run-time side of --render, --canvas and the gate ---------------------------------------- */
static void run_setup(void *u) { gl_setup((gl_run *)u); }
static void run_frame(void *u) { gl_frame((gl_run *)u); }
static int read_stdin(char **out, size_t *len) {
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    size_t n = 0, cap = 65536;
    char *b = (char *)malloc(cap);
    DWORD got;
    if (!b) return 0;
    for (;;) {
        if (n + 4096 > cap) { char *q; if (cap > GL_FILE * 2) { free(b); return 0; } cap *= 2; if (!(q = (char *)realloc(b, cap))) { free(b); return 0; } b = q; }
        if (!ReadFile(in, b + n, 4096, &got, NULL) || !got) break;
        n += got;
    }
    *out = b; *len = n;
    return 1;
}
static int write_out(HANDLE h, const void *p, size_t n) {
    const char *c = (const char *)p;
    DWORD put;
    while (n) { if (!WriteFile(h, c, (DWORD)(n > 65536 ? 65536 : n), &put, NULL) || !put) return 0; c += put; n -= put; }
    return 1;
}
static int mode_render(int argc, char **argv) {   /* --render PW PH SCALE: the layout on stdin, pixels and rects to stdout */
    static gl_doc d;
    gl_run r = { &d, NULL };
    char *t, err[256];
    size_t len;
    int pw, ph, i, c;
    float sc;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (argc != 5) return 2;
    pw = atoi(argv[2]); ph = atoi(argv[3]); sc = (float)atof(argv[4]);
    if (pw < 1 || ph < 1 || pw > 16384 || ph > 16384 || !(sc > 0.2f && sc < 8)) return 2;
    if (!read_stdin(&t, &len)) return 3;
    if (!gl_parse(t, len, &d, err, sizeof err)) return 4;
    free(t);
    if (!gyl_shot_frames(pw, ph, sc, run_setup, run_frame, &r)) return 5;
    c = d.count;
    if (!write_out(out, "GYLR", 4) || !write_out(out, &pw, 4) || !write_out(out, &ph, 4) || !write_out(out, &c, 4)) return 6;
    if (!write_out(out, gy_pixels(), (size_t)pw * ph * 4)) return 6;
    for (i = 0; i < c; i++) {
        nrect q;
        q.x = r.rt[i].r.x; q.y = r.rt[i].r.y; q.w = r.rt[i].r.w; q.h = r.rt[i].r.h; q.drawn = r.rt[i].drawn;
        if (!write_out(out, &q, sizeof q)) return 6;
    }
    gl_run_free(&r);
    gy_shutdown();
    return 0;
}
static int load_arg(const char *a, gl_doc *d) {
    wchar_t w[MAX_PATH];
    size_t len;
    char *t, err[256];
    MultiByteToWideChar(CP_UTF8, 0, a, -1, w, MAX_PATH);
    if (!(t = read_all_w(w, &len))) { fprintf(stderr, "gylayout: could not read %s\n", a); return 0; }
    if (!gl_parse(t, len, d, err, sizeof err)) { fprintf(stderr, "gylayout: %s: %s\n", a, err); free(t); return 0; }
    free(t);
    return 1;
}
static int mode_canvas(int argc, char **argv) {   /* --canvas OUT W H file.gyl */
    static gl_doc d;
    gl_run r = { &d, NULL };
    int ok;
    if (argc != 6) { fprintf(stderr, "usage: gylayout --canvas OUT.png W H file.gyl\n"); return 2; }
    char out[MAX_PATH * 3];
    if (!load_arg(argv[5], &d)) return 1;
    {   /* an image's path is relative to the layout's folder, as on the designer's canvas: work from there */
        wchar_t w[MAX_PATH], full[MAX_PATH], *q, *q2;
        MultiByteToWideChar(CP_UTF8, 0, argv[2], -1, w, MAX_PATH);
        if (!GetFullPathNameW(w, MAX_PATH, full, NULL) || !WideCharToMultiByte(CP_UTF8, 0, full, -1, out, (int)sizeof out, NULL, NULL)) { fprintf(stderr, "gylayout: bad path %s\n", argv[2]); return 1; }
        MultiByteToWideChar(CP_UTF8, 0, argv[5], -1, w, MAX_PATH);
        q = wcsrchr(w, L'\\'); q2 = wcsrchr(w, L'/'); if (q2 > q) q = q2;
        if (q) { *q = 0; SetCurrentDirectoryW(w[0] ? w : L"\\"); }
    }
    if (!gyl_shot_frames(atoi(argv[3]), atoi(argv[4]), 1, run_setup, run_frame, &r)) { fprintf(stderr, "gylayout: %s\n", gy_last_error()); return 1; }
    ok = gyl_write_png(out, gy_pixels(), gy_width(), gy_height());
    gl_run_free(&r);
    gy_shutdown();
    if (!ok) { fprintf(stderr, "gylayout: could not write %s\n", argv[2]); return 1; }
    return 0;
}
/* --grid OUT.png file.gyl: the layout six times, at 100, 150 and 225 % (left to right), dark on top and light
   below, 8 px apart on mid grey: one look shows what a scale or a theme breaks */
static const float grid_scale[3] = { 1.0f, 1.5f, 2.25f };
static int grid_theme;
static void grid_setup(void *u) { gl_setup((gl_run *)u); gy_theme_mode(grid_theme); }
static int grid_picture(const char *out) {
    static gl_doc *dp;
    int gw = 8, gh = 8, i, t, x, y, ok, cw[3], ch[3];
    uint32_t *px;
    dp = &doc;
    for (i = 0; i < 3; i++) { cw[i] = (int)(dp->w * grid_scale[i] + 0.5f); ch[i] = (int)(dp->h * grid_scale[i] + 0.5f); gw += cw[i] + 8; }
    gh += 2 * (ch[2] + 8);
    if (!(px = (uint32_t *)malloc((size_t)gw * gh * 4))) return 0;
    for (i = 0; i < gw * gh; i++) px[i] = 0xFF808080u;
    for (t = 0; t < 2; t++) {
        int ox = 8, oy = 8 + t * (ch[2] + 8);
        for (i = 0; i < 3; i++) {
            gl_run r = { dp, NULL };
            const uint32_t *src;
            grid_theme = t ? GY_THEME_LIGHT : GY_THEME_DARK;
            if (!gyl_shot_frames(cw[i], ch[i], grid_scale[i], grid_setup, run_frame, &r)) { free(px); return 0; }
            src = gy_pixels();
            for (y = 0; y < ch[i]; y++) for (x = 0; x < cw[i]; x++) px[(size_t)(oy + y) * gw + ox + x] = src[(size_t)y * cw[i] + x] | 0xFF000000u;
            gl_run_free(&r);
            gy_shutdown();
            ox += cw[i] + 8;
        }
    }
    ok = gyl_write_png(out, px, gw, gh);
    free(px);
    return ok;
}
static int mode_grid(int argc, char **argv) {     /* --grid OUT.png file.gyl */
    char out[MAX_PATH * 3];
    wchar_t w[MAX_PATH], full[MAX_PATH], *q, *q2;
    if (argc != 4 && !(argc == 5 && !strcmp(argv[4], "here"))) { fprintf(stderr, "usage: gylayout --grid OUT.png file.gyl\n"); return 2; }
    if (!load_arg(argv[3], &doc)) return 1;
    MultiByteToWideChar(CP_UTF8, 0, argv[2], -1, w, MAX_PATH);
    if (!GetFullPathNameW(w, MAX_PATH, full, NULL) || !WideCharToMultiByte(CP_UTF8, 0, full, -1, out, (int)sizeof out, NULL, NULL)) { fprintf(stderr, "gylayout: bad path %s\n", argv[2]); return 1; }
    MultiByteToWideChar(CP_UTF8, 0, argv[3], -1, w, MAX_PATH);   /* images: relative to the layout's folder */
    q = wcsrchr(w, L'\\'); q2 = wcsrchr(w, L'/'); if (q2 > q) q = q2;
    if (q && argc == 4) { *q = 0; SetCurrentDirectoryW(w[0] ? w : L"\\"); }   /* "here": the designer set it */
    if (!grid_picture(out)) { fprintf(stderr, "gylayout: the grid failed (%s)\n", gy_last_error()); return 1; }
    return 0;
}
static int mode_gen(int argc, char **argv) {      /* --gen file.gyl OUTDIR */
    static gl_doc d;
    wchar_t dir[MAX_PATH];
    char m[200];
    if (argc != 4) { fprintf(stderr, "usage: gylayout --gen file.gyl OUTDIR\n"); return 2; }
    if (!load_arg(argv[2], &d)) return 1;
    MultiByteToWideChar(CP_UTF8, 0, argv[3], -1, dir, MAX_PATH);
    if (!gen_files(&d, dir, m, sizeof m)) { fprintf(stderr, "gylayout: %s\n", m); return 1; }
    printf("gylayout: %s in %s\n", m, argv[3]);
    return 0;
}
/* --names: C names on stdin, one a line; prints each one a generated name could be (it starts with a lower-case
   letter, so an id, a group, an id's field or the layout's functions can begin with it, and neither gl_ident_why
   nor gl_macro_why refuses it). The gate feeds it every macro of the app's translation unit: it must print none. */
static int mode_names(void) {
    char *t, *s, *e;
    size_t len;
    if (!read_stdin(&t, &len)) return 3;
    t[len] = 0;
    for (s = t; *s; s = e) {
        char *nl = strchr(s, '\n');
        e = nl ? nl + 1 : s + strlen(s);
        if (nl) *nl = 0;
        if (nl > s && nl[-1] == '\r') nl[-1] = 0;
        if (*s >= 'a' && *s <= 'z' && !gl_macro_why(s) && (strlen(s) >= GL_ID || !gl_ident_why(s))) printf("%s\n", s);
    }
    free(t);
    return 0;
}
static int mode_resave(int argc, char **argv) {   /* --resave in.gyl out.gyl */
    static gl_doc d;
    wchar_t w[MAX_PATH];
    char *t;
    int ok;
    if (argc != 4) { fprintf(stderr, "usage: gylayout --resave in.gyl out.gyl\n"); return 2; }
    if (!load_arg(argv[2], &d)) return 1;
    if (!(t = doc_text(&d))) return 1;
    MultiByteToWideChar(CP_UTF8, 0, argv[3], -1, w, MAX_PATH);
    ok = write_all_w(w, t, strlen(t));
    free(t);
    return ok ? 0 : 1;
}

/* --- the designer's page ------------------------------------------------------------------------ */
static const struct { int kind, key, shift; const char *what; } palette[] = {
    { GK_ROW, 'R', 0, "a row of columns (gy_row)" }, { GK_ITEMS, 'I', 0, "an items row: one cell per widget" },
    { GK_SPLIT, 'H', 0, "two panes and a divider" }, { GK_SPLITN, 'N', 0, "an N-way split" },
    { GK_PANE, 'Z', 0, "one more pane (in a split)" }, { GK_DOCK, 'K', 0, "a strip cut off a side" },
    { GK_PANEL, 'P', 0, "a card around widgets" }, { GK_SCROLL, 'O', 0, "a scroll region" },
    { GK_TREE, 'F', 0, "a fold-out row" }, { GK_TILE, 'U', 0, "a tile (at the root)" },
    { GK_TABLE, 'T', 0, "a table" }, { GK_COL, 'T', 1, "a table column" },
    { GK_TEXT, 'L', 0, "a line of text" }, { GK_WRAP, 'W', 0, "wrapped text" },
    { GK_SECTION, 'S', 0, "a heading row" }, { GK_BUTTON, 'B', 0, "a button" },
    { GK_ACCENT, 'A', 0, "the primary button" }, { GK_TOGGLE, 'G', 0, "a button that stays down" },
    { GK_SWITCH, 'X', 0, "a sliding switch" }, { GK_CHECK, 'C', 0, "a check box" },
    { GK_RADIO, 'Q', 0, "a radio button" }, { GK_CHIPS, 'M', 0, "chips: one choice of n" },
    { GK_SLIDER, 'J', 0, "a slider" }, { GK_NUMBER, 'Y', 0, "a number box" },
    { GK_PROGRESS, 'V', 0, "a progress bar" }, { GK_COMBO, 'D', 0, "a drop-down list" },
    { GK_FIELD, 'E', 0, "a text field" }, { GK_LINK, 'L', 1, "a link" },
    { GK_ICON, 'I', 1, "an icon glyph (Segoe Fluent Icons)" }, { GK_IMAGE, 'P', 1, "a picture from a file" },
    { GK_SPACER, GY_KEY_PERIOD, 0, "an empty cell" },
    /* 0.10 widgets */
    { GK_SPINNER, 'S', 1, "a busy spinner" }, { GK_SKELETON, 'K', 1, "a loading placeholder" },
    { GK_TOAST, 'B', 1, "a button that shows a toast" }, { GK_CONNECT, 'C', 1, "a box that flies between places (gy_connect)" },
    { GK_HEADER, 'H', 1, "a collapsing heading that holds widgets" }, { GK_LISTKEY, 'R', 1, "a keyed list row (grows in, slides)" } };
#define PAL_N ((int)(sizeof palette / sizeof palette[0]))

static void key_name(int i, char *out) {
    if (palette[i].key == GY_KEY_PERIOD) strcpy(out, ".");
    else sprintf(out, "%s%c", palette[i].shift ? "Shift+" : "", palette[i].key);
}
static void draw_palette(void) {
    int i;
    char lbl[64], k[16];
    gy_section("Add (after the selection, or into it)");
    gy_grid(78);
    for (i = 0; i < PAL_N; i++) {
        key_name(i, k);
        snprintf(lbl, sizeof lbl, "%s##pal%d", gl_kind_name[palette[i].kind], i);
        if (gy_button(lbl)) add_kind(palette[i].kind);
        { char tip[96]; snprintf(tip, sizeof tip, "Add %s (%s)", palette[i].what, k); gy_tip(tip); }
    }
    gy_row(0, NULL);
}
/* one outline row's text: indented by depth, kind, id and the label */
static const char *outline_text(void *u, int row) {
    static char buf[4][GL_STR + 96];
    static int at;
    char *o = buf[at = (at + 1) & 3];
    const gl_node *n;
    const char *cut;
    int k, l, p = 0;
    (void)u;
    if (row == 0) { snprintf(o, GL_STR + 96, "layout %s, %d x %d DIPs", doc.name, doc.w, doc.h); return o; }
    if (row - 1 >= doc.count) return "";
    n = &doc.node[row - 1];
    cut = strstr(n->str[0], "##");
    l = cut ? (int)(cut - n->str[0]) : (int)strlen(n->str[0]);
    for (k = 0; k <= n->depth; k++) { o[p++] = ' '; o[p++] = ' '; o[p++] = ' '; o[p++] = ' '; }
    snprintf(o + p, (size_t)(GL_STR + 96 - p), "%s %s%s%.*s%s", gl_kind_name[n->kind], n->id, l ? "  \"" : "", l > 48 ? 48 : l, n->str[0], l ? "\"" : "");
    return o;
}
static void draw_outline(void) {
    static gy_table t;
    static int made;
    gy_section("Outline");
    if (!made) { gy_table_init(&t, NULL, 0, 1, 0); made = 1; }
    t.nrows = doc.count + 1;
    t.cursor = t.anchor = sel + 1;
    if (gy_list("outline", &t, 0, outline_text, NULL) & GY_TABLE_SEL) sel = t.cursor - 1;
}

/* the property panel: text boxes for every value, applied as they are typed when they pass the checks */
#define EB_N 32
static char ebuf[EB_N][GL_STR + 8];
static gy_rect eb_rect[EB_N];     /* where each value's box went (the self test clicks them) */
static int synced_sel = -2;
static void prop_key(const char *key) {
    static const float w2[2] = { 96, -1 };
    gy_row(2, w2);
    gy_text("%s", key);
}
/* a string value: s is where it lives in tmp (the same place as in doc) */
static void prop_str(int idx, const char *key, char *dst_doc, size_t off, int maxlen, int sync) {
    int r;
    if (idx >= EB_N) return;
    if (sync) snprintf(ebuf[idx], sizeof ebuf[idx], "%s", dst_doc);
    prop_key(key);
    gy_id_push(idx);
    r = gy_field("##v", ebuf[idx], maxlen + 1, 0, NULL);
    eb_rect[idx] = gy_last_rect();
    gy_id_pop();
    if ((r & GY_EDIT_CHANGED) && strcmp(ebuf[idx], dst_doc)) {
        char err[256];
        memcpy(&tmp, &doc, sizeof doc);
        snprintf((char *)&tmp + off, (size_t)maxlen + 1, "%s", ebuf[idx]);
        if (gl_check(&tmp, err, sizeof err)) { memcpy(&doc, &tmp, sizeof doc); commit(1000 + (sel + 1) * EB_N + idx); say("%s: %s set", sel >= 0 ? doc.node[sel].id : "layout", key); }
        else say("Not yet: %s", err);
    }
}
/* a number; milli: kept in thousandths (else a whole number, as the layout's size) */
static void prop_num(int idx, const char *key, int *v_doc, size_t off, int lo, int hi, int whole, int milli, int sync) {
    int r, cur = milli ? *v_doc : *v_doc * 1000;
    if (idx >= EB_N) return;
    if (sync) gl_numtext(cur, ebuf[idx]);
    prop_key(key);
    gy_id_push(idx);
    r = gy_field("##v", ebuf[idx], 16, GY_FIELD_NUMBER, NULL);
    eb_rect[idx] = gy_last_rect();
    gy_id_pop();
    if (r & GY_EDIT_CHANGED) {
        const char *p = ebuf[idx];
        int v;
        char err[256];
        if (!gl_numparse(&p, &v) || *p) { say("Not yet: %s wants a number (at most 3 decimals)", key); return; }
        if (v < lo || v > hi) { char a[32], b[32]; gl_numtext(lo, a); gl_numtext(hi, b); say("Not yet: %s is %s..%s", key, a, b); return; }
        if (whole && v % 1000) { say("Not yet: %s wants a whole number%s", key, whole == 2 ? " of DIPs" : ""); return; }
        if (v == cur) return;
        memcpy(&tmp, &doc, sizeof doc);
        *(int *)((char *)&tmp + off) = milli ? v : v / 1000;
        if (gl_check(&tmp, err, sizeof err)) { memcpy(&doc, &tmp, sizeof doc); commit(1000 + (sel + 1) * EB_N + idx); say("%s: %s set", sel >= 0 ? doc.node[sel].id : "layout", key); }
        else say("Not yet: %s", err);
    }
}
static void apply_int(int *v_doc, int nv, const char *key) {
    size_t off = (size_t)((char *)v_doc - (char *)&doc);
    memcpy(&tmp, &doc, sizeof doc);
    *(int *)((char *)&tmp + off) = nv;
    if (take(0, sel)) say("%s: %s set", sel >= 0 ? doc.node[sel].id : "layout", key);
}
static void prop_list(gl_node *n, const gl_prop *p, int group, int *idx, int sync) {
    for (; p->key; p++, (*idx)++) {
        if (p->type == P_STR) {
            prop_str(*idx, p->key, n->str[p->slot], (size_t)((char *)n->str[p->slot] - (char *)&doc), p->hi, sync);
        } else if (p->type == P_NUM || p->type == P_INT) {
            int *v = gl_num_slot(n, p, group);
            prop_num(*idx, p->key, v, (size_t)((char *)v - (char *)&doc), p->lo, p->hi, p->type == P_INT ? 1 : p->dip ? 2 : 0, 1, sync);
        } else if (p->type == P_BOOL) {
            int *v = gl_num_slot(n, p, group), on = *v != 0;
            prop_key(p->key);
            gy_id_push(*idx);
            if (gy_check("##b", &on)) apply_int(v, on ? 1000 : 0, p->key);
            gy_id_pop();
        } else if (p->type == P_ENUM) {
            int *v = gl_num_slot(n, p, group), c = *v;
            prop_key(p->key);
            gy_id_push(*idx);
            if (gy_combo("##e", &c, p->names)) apply_int(v, c, p->key);
            gy_id_pop();
        } else {
            int *v = gl_num_slot(n, p, group), i;
            const char *nm;
            prop_key(p->key);
            gy_id_push(*idx);
            for (i = 0; (nm = gl_name_at(p->names, i)) != NULL; i++) {
                int on = *v >> i & 1;
                char l[48];
                if (i) gy_spacer();
                snprintf(l, sizeof l, "%s##f%d", nm, i);
                if (gy_check(l, &on)) { apply_int(v, on ? (*v | 1 << i) : (*v & ~(1 << i)), p->key); break; }
            }
            gy_id_pop();
        }
    }
}
static void draw_props(void) {
    int sync, idx = 0;
    if (sel >= doc.count) sel = -1;
    sync = sel != synced_sel || need_sync;
    synced_sel = sel; need_sync = 0;
    gy_scroll_begin("props", 0);
    gy_id_push(sel + 1);
    if (sel < 0) {
        gy_section("The layout");
        prop_str(idx++, "name", doc.name, offsetof(gl_doc, name), GL_ID - 1, sync);
        prop_num(idx++, "width", &doc.w, offsetof(gl_doc, w), 64000, 4096000, 2, 0, sync);
        prop_num(idx++, "height", &doc.h, offsetof(gl_doc, h), 64000, 4096000, 2, 0, sync);
        {   int m = doc.theme;
            prop_key("theme");
            if (gy_combo("##theme", &m, "dark\0light\0system\0")) apply_int(&doc.theme, m, "theme");
            gy_tip("The app's colours: <name>_setup calls gy_theme_mode with it (dark: GUICy's default, no call)");
        }
        gy_row(0, NULL);
        gy_text_wrap("The name prefixes the generated C: <name>_state, <name>_setup() and <name>_frame(), in <name>.h and <name>.c. Width and height are the app's size in DIPs: the canvas shows the layout at that size, in its theme.");
    } else {
        gl_node *n = &doc.node[sel];
        char fl[GL_FIELDS][GL_ID + 16];         /* a multi table makes 6 */
        int nf, k, ck = gl_cell_kind(&doc, sel);
        gy_section(gl_kind_name[n->kind]);
        prop_str(idx++, "id", n->id, (size_t)((char *)n->id - (char *)&doc), GL_ID - 1, sync);
        prop_list(n, gl_kind_props[n->kind], 0, &idx, sync);
        if (ck) { gy_row(0, NULL); gy_section(ck == 1 ? "Its cell in the items row" : "Its pane in the split"); prop_list(n, ck == 1 ? gl_p_cell : gl_p_pane, 1, &idx, sync); }
        if (gl_is_widget(n->kind)) prop_list(n, gl_p_widget, 2, &idx, sync);
        if (n->kind != GK_COL && n->kind != GK_PANE) {
            gy_row(0, NULL);
            gy_section(gl_is_widget(n->kind) ? "Theme sizes, em (-1: the theme's)" : "Theme sizes for all it holds, em (-1: the theme's)");
            prop_list(n, gl_p_size, 3, &idx, sync);
        }
        gy_row(0, NULL);
        nf = gl_fields(n, fl);
        if (nf || n->kind == GK_RADIO) {
            char line[GL_FIELDS * (GL_ID + 20) + 64];   /* holds them all: o never passes its size */
            int o = snprintf(line, sizeof line, "In the generated state:");
            for (k = 0; k < nf; k++) o += snprintf(line + o, sizeof line - (size_t)o, " s->%s", fl[k]);
            if (n->kind == GK_RADIO) snprintf(line + o, sizeof line - (size_t)o, " s->%s", n->str[1]);
            gy_text_col(gy_theme_get()->text_dim, "%s", line);
        }
    }
    gy_id_pop();
    gy_scroll_end();
}
/* the designer's own colours: dark, light, or the system's (F7 steps through them); the canvas keeps the layout's */
static int ui_theme;
static const char *const theme_names = "Dark\0Light\0System\0";
static void set_ui_theme(int m) {
    ui_theme = m;
    gy_theme_mode(m);
    say("The designer in its %s colours (F7); the canvas shows the layout's own theme", m == GY_THEME_DARK ? "dark" : m == GY_THEME_LIGHT ? "light" : "system's");
}
/* the toolbar: every action with its icon glyph (Segoe Fluent Icons), its word, its key */
enum { A_NEW, A_OPEN, A_SAVE, A_GEN, A_UNDO, A_REDO, A_UP, A_DOWN, A_INTO, A_OUT, A_CUT, A_COPY, A_PASTE, A_DUP, A_DEL,
       A_SMALLER, A_BIGGER, A_COUNT };
static const struct { unsigned glyph; const char *word, *tip; int fold; } tools[A_COUNT] = {
    { 0xE8A5, "New", "A new layout (Ctrl+N; Ctrl+Z brings the old one back)", 0 },
    { 0xE8E5, "Open", "Open a .gyl file (Ctrl+O), or drop one on the window", 0 },
    { 0xE74E, "Save", "Save the .gyl file (Ctrl+S; Ctrl+Shift+S: save as)", 0 },
    { 0xE943, "C code", "Write <name>.h and <name>.c beside the layout (Ctrl+G)", 0 },
    { 0xE7A7, "Undo", "Ctrl+Z", 6 }, { 0xE7A6, "Redo", "Ctrl+Y or Ctrl+Shift+Z", 6 },
    { 0xE74A, "Up", "Move it before the node above (Ctrl+Up)", 5 }, { 0xE74B, "Down", "Move it after the node below (Ctrl+Down)", 5 },
    { 0xE76C, "Into", "Into the node above, as its last child (Ctrl+Right)", 5 }, { 0xE76B, "Out", "Out of its parent, after it (Ctrl+Left)", 5 },
    { 0xE8C6, "Cut", "Cut it and what it holds (Ctrl+X)", 4 }, { 0xE8C8, "Copy", "Copy it and what it holds (Ctrl+C)", 4 },
    { 0xE77F, "Paste", "Paste into the selection, or after it (Ctrl+V)", 4 }, { 0xF413, "Duplicate", "A copy right after it (Ctrl+D)", 3 },
    { 0xE74D, "Delete", "Delete it and what it holds (Delete)", 3 },
    { 0xE738, "Smaller", "Its size one snap step down ([; Shift+[: ten steps)", 2 }, { 0xE710, "Bigger", "Its size one snap step up (]; Shift+]: ten steps)", 2 } };
static void run_tool(int a) {
    switch (a) {
    case A_NEW: act_new(); break;          case A_OPEN: file_dialog(0); break;
    case A_SAVE: act_save(0); break;       case A_GEN: act_gen(); break;
    case A_UNDO: act_undo(0); break;       case A_REDO: act_undo(1); break;
    case A_UP: act_move(-1); break;        case A_DOWN: act_move(1); break;
    case A_INTO: act_move(2); break;       case A_OUT: act_move(-2); break;
    case A_CUT: act_copy(1); break;        case A_COPY: act_copy(0); break;
    case A_PASTE: act_paste(); break;      case A_DUP: act_dup(); break;
    case A_DEL: act_delete(); break;       case A_SMALLER: act_size(-1); break;
    default: act_size(1); break;
    }
}
/* a tool's label: its glyph and word when an icon font has the glyph, else the word */
static const char *tool_label(int a, char *out) {
    char g[8];
    if (gy_icon_glyph_has(tools[a].glyph) && gy_icon_glyph_utf8(tools[a].glyph, g)) snprintf(out, 64, "%s %s##t%d", g, tools[a].word, a);
    else snprintf(out, 64, "%s##t%d", tools[a].word, a);
    return out;
}
static void draw_toolbar(void) {
    static const char *const snaps = "Snap 1\0Snap 2\0Snap 4\0Snap 8\0Snap 16\0";
    static const int snap_v[5] = { 1, 2, 4, 8, 16 };
    gy_item cells[A_COUNT + 4];
    char lb[64];
    int k, sc, th = ui_theme;
    for (k = 0; k < A_COUNT; k++) cells[k] = GY_ITEM_FOLD(GY_AUTO, 0, tools[k].fold);
    cells[A_COUNT] = GY_ITEM_FOLD(GY_AUTO, 0, 1);    /* Outlines */
    cells[A_COUNT + 1] = GY_ITEM(GY_STRETCH, 1);
    cells[A_COUNT + 2] = GY_ITEM(GY_PX, 100);         /* the designer's theme */
    cells[A_COUNT + 3] = GY_ITEM(GY_PX, 100);         /* snap */
    gy_items_begin("toolbar", A_COUNT + 4, cells, 0);
    for (k = 0; k < A_COUNT; k++) {
        if (k == A_GEN ? gy_button_accent(tool_label(k, lb)) : gy_button(tool_label(k, lb))) run_tool(k);
        gy_tip(tools[k].tip);
    }
    gy_button_toggle("Outlines", &outlines);
    gy_tip("Dashed outlines of the containers and pictures on the canvas (F6)");
    gy_spacer();
    if (gy_combo("##uitheme", &th, theme_names)) set_ui_theme(th);
    gy_tip("The designer's colours (F7)");
    for (sc = 0; sc < 4 && snap_v[sc] != snap; sc++) {}
    if (gy_combo("##snap", &sc, snaps)) { snap = snap_v[sc]; say("Snap %d DIPs: [ and ] step sizes by it", snap); }
    gy_tip("The step of [ and ] (Smaller, Bigger), in DIPs");
    gy_items_end();
}
static void hit_test(float x, float y) {
    int i, best = -1;
    float best_a = 0;
    for (i = 0; i < canvas_n && i < doc.count; i++) {
        nrect *q = &canvas_r[i];
        if (!q->drawn || q->w <= 0 || q->h <= 0 || x < q->x || y < q->y || x >= q->x + q->w || y >= q->y + q->h) continue;
        if (best < 0 || doc.node[i].depth > doc.node[best].depth || (doc.node[i].depth == doc.node[best].depth && q->w * q->h < best_a)) { best = i; best_a = q->w * q->h; }
    }
    sel = best;
}
/* the preview grid (F8): gylayout --grid in a hidden child, its picture shown in place of the canvas */
static int grid_view, grid_img, grid_gen = -1, grid_w, grid_h;
static void render_grid(void) {
    wchar_t exe[MAX_PATH], cmd[MAX_PATH * 3 + 64], dir[MAX_PATH], tmpd[MAX_PATH], gyl[MAX_PATH], png[MAX_PATH];
    char *t = doc_text(&doc), pu[MAX_PATH * 3];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD ex = 1;
    grid_gen = gen;
    if (!t) return;
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    GetTempPathW(MAX_PATH, tmpd);
    swprintf(gyl, MAX_PATH, L"%lsgylayout_grid_%lu.gyl", tmpd, (unsigned long)GetCurrentProcessId());
    swprintf(png, MAX_PATH, L"%lsgylayout_grid_%lu.png", tmpd, (unsigned long)GetCurrentProcessId());
    if (!write_all_w(gyl, t, strlen(t))) { free(t); say("Grid: could not write %ls", gyl); return; }
    free(t);
    swprintf(cmd, MAX_PATH * 3 + 64, L"\"%ls\" --grid \"%ls\" \"%ls\" here", exe, png, gyl);
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    layout_dir(dir);
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, NULL, dir[0] ? dir : NULL, &si, &pi)) { say("Grid: could not start the renderer"); return; }
    WaitForSingleObject(pi.hProcess, 20000);
    GetExitCodeProcess(pi.hProcess, &ex);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    DeleteFileW(gyl);
    if (grid_img) { gy_image_free(grid_img); grid_img = 0; }
    WideCharToMultiByte(CP_UTF8, 0, png, -1, pu, (int)sizeof pu, NULL, NULL);
    if (ex == 0) grid_img = gy_image_load(pu);
    DeleteFileW(png);
    if (grid_img) { gy_image_size(grid_img, &grid_w, &grid_h); say("Grid: 100, 150 and 225 %%, dark above and light below (F8: back to the canvas)"); }
    else say("Grid: the renderer failed (%lu)", (unsigned long)ex);
}
static void draw_canvas(void) {
    const gy_theme *th = gy_theme_get();
    gy_drag dr;
    gy_rect a, r;
    float f;
    int i;
    gy_scroll_begin("canvas", 0);
    a = gy_avail();
    if (grid_view && grid_img) {
        float s = gy_scale(), gw = grid_w / s, gh = grid_h / s;
        f = a.w > 0 && a.w < gw ? a.w / gw : 1.0f;
        gy_drag_area("grid_area", gw * f, gh * f, &dr);
        gy_canvas_image(grid_img, gy_last_rect(), 1);
        gy_scroll_end();
        return;
    }
    f = a.w > 0 && a.w < (float)doc.w ? a.w / (float)doc.w : 1.0f;
    gy_drag_area("canvas_area", (float)doc.w * f, (float)doc.h * f, &dr);
    r = gy_last_rect();
    canvas_area = r; canvas_fit = f;
    if (canvas_img) gy_canvas_image(canvas_img, r, f < 1.0f);
    else gy_canvas_rect(r, th->panel, 0);
    gy_canvas_box((gy_rect){ r.x - 1, r.y - 1, r.w + 2, r.h + 2 }, 0, th->border, 0, 1);
    if (outlines)
        for (i = 0; i < canvas_n && i < doc.count; i++) {
            nrect *q = &canvas_r[i];
            int k = doc.node[i].kind;
            if (!q->drawn || (gl_is_widget(k) && k != GK_IMAGE) || k == GK_COL || q->w <= 0) continue;
            gy_canvas_dash(r.x + q->x * f, r.y + q->y * f, r.x + (q->x + q->w) * f, r.y + q->y * f, 1, 3, th->text_dim);
            gy_canvas_dash(r.x + q->x * f, r.y + (q->y + q->h) * f, r.x + (q->x + q->w) * f, r.y + (q->y + q->h) * f, 1, 3, th->text_dim);
            gy_canvas_dash(r.x + q->x * f, r.y + q->y * f, r.x + q->x * f, r.y + (q->y + q->h) * f, 1, 3, th->text_dim);
            gy_canvas_dash(r.x + (q->x + q->w) * f, r.y + q->y * f, r.x + (q->x + q->w) * f, r.y + (q->y + q->h) * f, 1, 3, th->text_dim);
        }
    if (sel >= 0 && sel < canvas_n && canvas_r[sel].drawn) {
        nrect *q = &canvas_r[sel];
        gy_canvas_box((gy_rect){ r.x + q->x * f - 1, r.y + q->y * f - 1, q->w * f + 2, q->h * f + 2 }, 0, th->accent, 2, 2);
    }
    if (dr.pressed & 1) hit_test(dr.x / f, dr.y / f);
    gy_scroll_end();
}
static void select_step(int dir) {   /* Up/Down in the outline order; Left the parent; Right the first child */
    if (dir == -1) sel = sel < 0 ? -1 : sel - 1;
    else if (dir == 1) { if (sel + 1 < doc.count) sel++; }
    else if (dir == -2) { if (sel >= 0) sel = gl_parent(&doc, sel); }
    else if (sel + 1 < doc.count && (sel < 0 || doc.node[sel + 1].depth > doc.node[sel].depth)) sel++;
}
static void do_keys(void) {
    /* gy_key_pressed matches the modifiers exactly: GY_KEYCODE(mods, key) */
    const int C = GY_MOD_CTRL, S = GY_MOD_SHIFT;
    int i;
    if (gy_key_pressed(GY_KEYCODE(C, 'N'))) act_new();
    if (gy_key_pressed(GY_KEYCODE(C, 'O'))) file_dialog(0);
    if (gy_key_pressed(GY_KEYCODE(C, 'S'))) act_save(0);
    if (gy_key_pressed(GY_KEYCODE(C | S, 'S'))) act_save(1);
    if (gy_key_pressed(GY_KEYCODE(C, 'G'))) act_gen();
    if (gy_key_pressed(GY_KEYCODE(C, 'Z'))) act_undo(0);
    if (gy_key_pressed(GY_KEYCODE(C, 'Y')) || gy_key_pressed(GY_KEYCODE(C | S, 'Z'))) act_undo(1);
    if (gy_key_pressed(GY_KEYCODE(C, 'D'))) act_dup();
    if (gy_key_pressed(GY_KEYCODE(C, 'C'))) act_copy(0);
    if (gy_key_pressed(GY_KEYCODE(C, 'X'))) act_copy(1);
    if (gy_key_pressed(GY_KEYCODE(C, 'V'))) act_paste();
    if (gy_key_pressed(GY_KEYCODE(C, GY_KEY_UP))) act_move(-1);
    if (gy_key_pressed(GY_KEYCODE(C, GY_KEY_DOWN))) act_move(1);
    if (gy_key_pressed(GY_KEYCODE(C, GY_KEY_RIGHT))) act_move(2);
    if (gy_key_pressed(GY_KEYCODE(C, GY_KEY_LEFT))) act_move(-2);
    for (i = 0; i < PAL_N; i++) if (gy_key_pressed(GY_KEYCODE(palette[i].shift ? S : 0, palette[i].key))) { add_kind(palette[i].kind); return; }
    if (gy_key_pressed(0xDB)) act_size(-1);                     /* [ */
    if (gy_key_pressed(0xDD)) act_size(1);                      /* ] */
    if (gy_key_pressed(GY_KEYCODE(S, 0xDB))) act_size(-10);
    if (gy_key_pressed(GY_KEYCODE(S, 0xDD))) act_size(10);
    if (gy_key_pressed(GY_KEY_DELETE)) act_delete();
    if (gy_key_pressed(GY_KEY_UP)) select_step(-1);
    if (gy_key_pressed(GY_KEY_DOWN)) select_step(1);
    if (gy_key_pressed(GY_KEY_LEFT)) select_step(-2);
    if (gy_key_pressed(GY_KEY_RIGHT)) select_step(2);
    if (gy_key_pressed(GY_KEY_HOME)) sel = -1;
    if (gy_key_pressed(GY_KEY_F5)) canvas_gen = 0;
    if (gy_key_pressed(GY_KEY_F6)) outlines = !outlines;
    if (gy_key_pressed(GY_KEY_F7)) set_ui_theme((ui_theme + 1) % 3);
    if (gy_key_pressed(GY_KEY_F8)) { grid_view = !grid_view; if (!grid_view) say("The canvas (F8: the preview grid)"); }
}
static void ui(void) {
    static float tb, sb, left = 0, right = 0;
    unsigned now = GetTickCount();
    gy_dock_begin("tools", GY_SIDE_TOP | GY_DOCK_FIXED, &tb, 0);
    draw_toolbar();
    gy_dock_end();
    gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &sb, 0);
    gy_text("%s%s  |  %s", unsaved ? "* " : "", path_u[0] ? path_u : "(not saved)", status);
    gy_dock_end();
    gy_dock_begin("properties", GY_SIDE_RIGHT, &right, 340);
    draw_props();
    gy_dock_end();
    gy_dock_begin("outline_dock", GY_SIDE_LEFT, &left, 330);
    draw_palette();
    draw_outline();
    gy_dock_end();
    draw_canvas();
    do_keys();
    if (!shot_mode) { int nd = gy_dropped_files(); if (nd) open_dropped(nd, gy_dropped_file); }
    /* the canvas follows the document: drawn again 150 ms after the last change (typing stays quick) */
    if (gen != last_gen_seen) { last_gen_seen = gen; changed_at = now; }
    if (grid_view && grid_gen != gen) render_grid();
    if (canvas_gen != gen) {
        if (shot_mode || now - changed_at >= 150) render_canvas();
        else gy_animate(160);
    }
}

static int mode_shot(int argc, char **argv) {     /* --shot OUT W H [file.gyl]: the designer's page */
    int i, ok;
    char err[256];
    if (argc != 5 && argc != 6) { fprintf(stderr, "usage: gylayout --shot OUT.png W H [file.gyl]\n"); return 2; }
    shot_mode = 1;
    if (!gy_offscreen(atoi(argv[3]), atoi(argv[4]))) { fprintf(stderr, "gylayout: %s\n", gy_last_error()); return 1; }
    gy_scale_set(1);
    if (argc == 6) { if (!load_arg(argv[5], &doc)) return 1; MultiByteToWideChar(CP_UTF8, 0, argv[5], -1, path_w, MAX_PATH); set_path(path_w); }
    else if (!gl_parse(starter, strlen(starter), &doc, err, sizeof err)) { fprintf(stderr, "gylayout: %s\n", err); return 1; }
    hist_push();
    sel = doc.count ? 0 : -1;
    say("Ready");
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    for (i = 0; i < 4; i++) { gy_begin(); ui(); gy_end(); }
    if (!canvas_img) { fprintf(stderr, "gylayout: the canvas was not drawn (%s)\n", status); return 1; }
    ok = gyl_write_png(argv[2], gy_pixels(), gy_width(), gy_height());
    gy_shutdown();
    if (!ok) { fprintf(stderr, "gylayout: could not write %s\n", argv[2]); return 1; }
    return 0;
}

/* --selftest: the editing actions, the keys, a canvas click and typing into a value box, off screen */
static int st_fails;
static void st_frames(int n) { int i; for (i = 0; i < n; i++) { gy_begin(); ui(); gy_end(); } }
static void st_check(int ok, const char *what) { printf("%s selftest: %s\n", ok ? "PASS" : "FAIL", what); if (!ok) st_fails++; }
static gl_doc st_doc;
static int st_parses(const char *text) { char e[256]; return gl_parse(text, strlen(text), &st_doc, e, sizeof e); }
static void st_key(int key, int mods) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 1);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 1);
    gy_input_key(key, 1); st_frames(1); gy_input_key(key, 0);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 0);
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 0);
    st_frames(1);
}
static void st_click(float x, float y) {
    gy_input_mouse((int)x, (int)y); st_frames(1);
    gy_input_button(0, 1); st_frames(1); gy_input_button(0, 0); st_frames(1);
}
/* the self test's scratch folder: the system's temp folder (the gate points TEMP at work/gylayout/tmp) */
static int st_temp(const wchar_t *name, wchar_t *out) {
    DWORD n = GetTempPathW(MAX_PATH, out);
    if (!n || n + wcslen(name) >= MAX_PATH) return 0;
    wcscat(out, name);
    return 1;
}
static int st_write(const wchar_t *p, const char *text) { return write_all_w(p, text, strlen(text)); }
static int st_find(const char *id) { int i; for (i = 0; i < doc.count && strcmp(doc.node[i].id, id); i++) {} return i < doc.count ? i : -1; }
static int st_use(const char *text) {          /* text as the document, one undo step */
    if (!st_parses(text)) return 0;
    memcpy(&doc, &st_doc, sizeof doc); sel = -1; hist_push(); gen++;
    return 1;
}
static const char *st_drops[3];               /* a drop's files, as gy_dropped_file gives them */
static const char *st_drop_nth(int i) { return i >= 0 && i < 3 ? st_drops[i] : ""; }
static int st_luma(uint32_t bgra) { return (int)((bgra >> 16 & 255) * 3 + (bgra >> 8 & 255) * 6 + (bgra & 255)) / 10; }
static void st_new_features(void) {
    static const char *const full =            /* every 0.9 key once, canonical */
        "gyl 1\nname full\nsize 400 300\ntheme light\n"
        "dock bar flags=fixed row_h=2\n  items tools gap=0.5\n    button open label=\"Open\" glyph=\"E8E5\" cell=auto size=0\n"
        "    toggle grid label=\"##grid\" on=1 glyph=\"E80A\" cell=auto size=0 tip=\"Grid\"\n    icon find cell=auto size=0\n"
        "panel card pad=1 radius=0\n  image pic path=\"pic.png\" w=32 h=48\n  link more label=\"More\" glyph=\"E71B\"\n"
        "  accent go label=\"Go\" glyph=\"1F600\" disabled=1\n  icon star glyph=\"E734\" row_h=3\n";
    char err[256], lb[GL_STR + 8], *t;
    wchar_t wp[MAX_PATH], wq[MAX_PATH];
    char up[MAX_PATH * 3];
    int i, n0, ok;
    /* the format: canonical, the old files unchanged, the label a glyph makes, the C it makes */
    st_check(st_parses(full) && (t = doc_text(&st_doc)) != NULL && !strcmp(t, full) && (free(t), 1), "every 0.9 key (theme, glyph, icon, image, the theme sizes) reads and writes back byte for byte");
    st_check(st_parses(starter) && (t = doc_text(&st_doc)) != NULL && !strcmp(t, starter) && (free(t), 1), "a file without the 0.9 keys writes back unchanged");
    if (st_parses(full)) {
        gl_sb h = { 0 }, c = { 0 };
        int o = st_doc.node[2].kind == GK_BUTTON ? 2 : -1, g = 3;
        st_check(o >= 0 && !strcmp(gl_label(&st_doc.node[o], lb), "\xEE\xA3\xA5 Open") && !strcmp(gl_label(&st_doc.node[g], lb), "\xEE\xA0\x8A##grid"),
                 "a glyph goes before the label with a space, and right before a ## label");
        ok = gl_gen(&st_doc, "full", &h, &c);
        st_check(ok && strstr(c.p, "gy_theme_mode(GY_THEME_LIGHT);") && strstr(c.p, "gy_push_size(GY_SIZE_ROW_H, 2);") && strstr(c.p, "gy_push_size(GY_SIZE_GAP, 0.5f);")
                 && strstr(c.p, "gy_pop_size();") && strstr(c.p, "gy_icon_glyph(0xE721);") && strstr(c.p, "gy_icon_glyph(0xE734);")
                 && strstr(c.p, "s->pic_img = gy_image_load(\"pic.png\");") && strstr(c.p, "gy_image(s->pic_img, 32, 48);") && strstr(h.p, "int pic_img;"),
                 "the generated C sets the theme, pushes and pops the sizes, draws the glyphs and loads the picture");
        sb_free(&h); sb_free(&c);
    } else st_check(0, "the 0.9 layout parses");
    /* the canvas: a pushed row height, the layout's theme, a picture beside the layout */
    if (st_use("gyl 1\nname a\nsize 300 200\nbutton a1 label=\"A\"\nbutton a2 label=\"B\" row_h=3\n")) {
        render_canvas();
        st_check(canvas_n == 2 && canvas_r[1].h > canvas_r[0].h * 1.5f, "row_h=3 makes that button's row taller on the canvas");
    }
    if (st_use("gyl 1\nname a\nsize 200 100\ntext t label=\"x\"\n")) {
        int dark, light;
        render_canvas(); dark = st_luma(canvas_corner);
        doc.theme = GY_THEME_LIGHT; gen++; render_canvas(); light = st_luma(canvas_corner);
        st_check(dark < 100 && light > 180, "theme light turns the canvas light (and dark is dark)");
    }
    ok = st_temp(L"gyl_pic.png", wp) && st_temp(L"gyl_pic.gyl", wq) && WideCharToMultiByte(CP_UTF8, 0, wp, -1, up, (int)sizeof up, NULL, NULL);
    if (ok) {
        static uint32_t px[16 * 16];
        for (i = 0; i < 256; i++) px[i] = 0xFF3462C4u;
        ok = gyl_write_png(up, px, 16, 16) && st_use("gyl 1\nname a\nsize 300 200\nimage gone path=\"no_such.png\" w=40 h=50\nimage there path=\"gyl_pic.png\" w=40 h=50\n");
    }
    if (ok) {
        set_path(wq);                          /* the layout's folder holds the picture */
        render_canvas();
        {   /* since 0.9 a missing picture keeps its box (gy_image with no image), so look at the pixels in each box */
            uint32_t *cp = canvas_img ? (uint32_t *)malloc((size_t)canvas_w * (size_t)canvas_h * 4) : NULL;
            int ok2 = cp && gy_image_pixels(canvas_img, cp, GY_FMT_BGRA_PM) && canvas_n == 2 && canvas_r[1].drawn && canvas_r[1].h == 50;
            if (ok2) {
                uint32_t there = cp[(size_t)(canvas_r[1].y + canvas_r[1].h / 2) * (size_t)canvas_w + (size_t)(canvas_r[1].x + canvas_r[1].w / 2)];
                uint32_t gone = cp[(size_t)(canvas_r[0].y + canvas_r[0].h / 2) * (size_t)canvas_w + (size_t)(canvas_r[0].x + canvas_r[0].w / 2)];
                ok2 = there == 0xFF3462C4u && gone != 0xFF3462C4u;
            }
            free(cp);
            st_check(ok2, "a picture beside the layout is drawn at its size on the canvas, a missing one is not");
        }
        path_w[0] = 0; path_u[0] = 0;
    } else st_check(0, "the picture for the image test was written");
    /* the clipboard: copy and paste a widget, cut and paste puts the same ids back, a container keeps what it holds */
    if (st_use("gyl 1\nname a\nsize 400 300\nrow r widths=\"80 -1\"\n  text l label=\"Name\"\n  field f\nbutton b label=\"Go\"\npanel p\n")) {
        char *before = doc_text(&doc);
        st_frames(1);
        sel = st_find("b"); n0 = doc.count;
        st_key('C', GY_MOD_CTRL); st_key('V', GY_MOD_CTRL);
        st_check(doc.count == n0 + 1 && sel == st_find("b") + 1 && doc.node[sel].kind == GK_BUTTON && strcmp(doc.node[sel].id, "b") && !strcmp(doc.node[sel].str[0], "Go"),
                 "Ctrl+C, Ctrl+V pastes a copy after it with an id of its own");
        st_key('Z', GY_MOD_CTRL);
        sel = st_find("r");
        st_key('X', GY_MOD_CTRL);
        st_check(doc.count == n0 - 3 && st_find("r") < 0 && st_find("f") < 0, "Ctrl+X cuts the row and what it holds");
        sel = -1; st_key('V', GY_MOD_CTRL);
        st_check(doc.count == n0 && st_find("r") >= 0 && st_find("l") == st_find("r") + 1 && st_find("f") == st_find("r") + 2 && doc.node[st_find("f")].depth == 1,
                 "Ctrl+V puts the row back whole, with its own ids (they are free again)");
        sel = st_find("p"); st_key('V', GY_MOD_CTRL);
        st_check(doc.count == n0 + 3 && doc.node[sel].kind == GK_ROW && doc.node[sel].depth == 1 && gl_parent(&doc, sel) == st_find("p") && gl_check(&doc, err, sizeof err),
                 "Ctrl+V on a panel pastes into it, renamed");
        for (i = 0; i < 3; i++) act_undo(0);
        t = doc_text(&doc);
        st_check(t && before && !strcmp(t, before), "three undos give the layout before the cut back");
        free(t); free(before);
        sel = st_find("b");
        clip_n = 0; act_paste();
        st_check(doc.count == n0 && strstr(status, "Nothing to paste"), "paste with nothing copied changes nothing and says so");
    } else st_check(0, "the clipboard layout parses");
    /* the designer's own theme: F7 steps dark, light, system, dark */
    {   int was = gy_theme_light(), l1, l3;
        st_key(GY_KEY_F7, 0); l1 = gy_theme_light();
        st_key(GY_KEY_F7, 0); st_key(GY_KEY_F7, 0); l3 = gy_theme_light();
        st_check(!was && l1 && !l3 && ui_theme == GY_THEME_DARK, "F7 turns the designer light, then system, then dark again");
    }
    /* Open (Ctrl+O, the dialog answered) and a drop: the first .gyl of the dropped files opens */
    if (st_temp(L"gyl_drop.gyl", wp) && st_write(wp, "gyl 1\nname dropped\nsize 300 200\ntext t label=\"Dropped\"\n")
        && WideCharToMultiByte(CP_UTF8, 0, wp, -1, up, (int)sizeof up, NULL, NULL)) {
        st_dialog = up;
        st_key('O', GY_MOD_CTRL);
        st_dialog = NULL;
        st_check(!strcmp(doc.name, "dropped") && !wcscmp(path_w, wp) && !unsaved, "Ctrl+O opens the file the dialog picked");
        st_use(starter);
        st_drops[0] = "notes.txt"; st_drops[1] = "picture.PNG"; st_drops[2] = up;
        st_check(open_dropped(3, st_drop_nth) && !strcmp(doc.name, "dropped"), "a drop opens the first .gyl among the dropped files");
        st_use(starter);
        st_check(!open_dropped(2, st_drop_nth) && !strcmp(doc.name, "layout") && strstr(status, "none of them"), "a drop with no .gyl changes nothing and says so");
        DeleteFileW(wp);
    } else st_check(0, "the file for the drop test was written");
    st_temp(L"gyl_pic.png", wp); DeleteFileW(wp);
}
/* 1.0: the .gyl reader fuzzed: 5,000 deterministic mutations of the starter. Each parse returns 0 or 1; a text that
   parses saves, and that save parses back to the same bytes (the reader and the writer agree) */
static void st_fuzz_gyl(void) {
    static const char spice[] = "= \n\"#-0123456789abcgyl";
    static gl_doc fd;
    static char in[1 << 16];
    char err[256];
    unsigned x = 0x5EED0101u;
    int n0 = (int)strlen(starter), i, k, ok = 1, parsed = 0, bad01 = 0;
    for (i = 0; i < 5000 && ok; i++) {
        int n = n0 < (int)sizeof in / 2 ? n0 : (int)sizeof in / 2, edits;
        memcpy(in, starter, (size_t)n);
        x ^= x << 13; x ^= x >> 17; x ^= x << 5; edits = 1 + (int)(x % 4);
        for (k = 0; k < edits && n; k++) {
            int at, op, len;
            x ^= x << 13; x ^= x >> 17; x ^= x << 5; at = (int)(x % (unsigned)n); op = (int)((x >> 8) % 4); len = 1 + (int)((x >> 16) % 8);
            if (op == 0) in[at] = spice[(x >> 20) % (sizeof spice - 1)];
            else if (op == 1) { if (at + len > n) len = n - at; memmove(in + at, in + at + len, (size_t)(n - at - len)); n -= len; }
            else if (op == 2) { memmove(in + at + 1, in + at, (size_t)(n - at)); in[at] = spice[(x >> 20) % (sizeof spice - 1)]; n++; }
            else n = at;
        }
        in[n] = 0;
        k = gl_parse(in, (size_t)n, &fd, err, sizeof err);
        if (k != 0 && k != 1) bad01++;
        if (k == 1) {
            char *a = doc_text(&fd), *b = NULL;
            parsed++;
            if (!a || gl_parse(a, strlen(a), &fd, err, sizeof err) != 1 || !(b = doc_text(&fd)) || strcmp(a, b)) ok = 0;
            free(a); free(b);
        }
    }
    st_check(ok && !bad01, "the .gyl reader: 5,000 fuzzed texts, each parsed text saves and parses back to the same bytes");
    printf("gylayout selftest: .gyl fuzz %d rounds, %d parsed\n", i, parsed);
}
static int mode_selftest(void) {
    char err[256], *start, *t;
    int i, n0, k, added = 0, fresh;
    shot_mode = 1;
    if (!gy_offscreen(1280, 800)) return 1;
    gy_scale_set(1);
    if (!gl_parse(starter, strlen(starter), &doc, err, sizeof err)) { printf("FAIL selftest: the starter: %s\n", err); return 1; }
    hist_push();
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    st_frames(3);
    start = doc_text(&doc);
    /* every kind, added after (or into) a moving selection */
    for (k = 0; k < GK_COUNT; k++) {
        n0 = doc.count;
        sel = k % 3 == 0 ? -1 : doc.count - 1;
        add_kind(k);
        if (doc.count > n0) added++;
        st_check(gl_check(&doc, err, sizeof err), "the layout passes the checks after an add");
    }
    st_check(added >= GK_COUNT - 2, "every kind could be added somewhere (pane and col need their parent)");
    t = doc_text(&doc);
    for (i = 0; i < 300 && hist_at > 0; i++) act_undo(0);
    { char *u = doc_text(&doc); st_check(u && start && !strcmp(u, start), "undo all the way gives the starter back"); free(u); }
    for (i = 0; i < 300 && hist_at + 1 < hist_n; i++) act_undo(1);
    { char *u = doc_text(&doc); st_check(u && t && !strcmp(u, t), "redo all the way gives the last layout back"); free(u); }
    free(t);
    /* up then down, into then out, duplicate then delete: the same layout */
    for (sel = 0; sel < doc.count && doc.node[sel].kind != GK_BUTTON; sel++) {}
    t = doc_text(&doc);
    act_move(1); act_move(-1);
    { char *u = doc_text(&doc); st_check(u && !strcmp(u, t), "down then up is the same layout"); free(u); }
    act_dup(); act_delete();
    { char *u = doc_text(&doc); st_check(u && !strcmp(u, t), "duplicate then delete is the same layout"); free(u); }
    free(t);
    /* the keys: B adds a button, Ctrl+Z takes it away, Ctrl+Y puts it back, Delete removes it */
    sel = -1; st_frames(2);
    n0 = doc.count;
    st_key('B', 0); st_check(doc.count == n0 + 1 && doc.node[sel].kind == GK_BUTTON, "the B key adds a button");
    st_key('Z', GY_MOD_CTRL); st_check(doc.count == n0, "Ctrl+Z undoes it");
    st_key('Y', GY_MOD_CTRL); st_check(doc.count == n0 + 1, "Ctrl+Y redoes it");
    st_key('D', GY_MOD_CTRL); st_check(doc.count == n0 + 2 && doc.node[sel].kind == GK_BUTTON, "Ctrl+D duplicates it");
    st_key(GY_KEY_UP, GY_MOD_CTRL); st_check(doc.node[sel + 1].kind == GK_BUTTON && doc.node[sel].kind == GK_BUTTON && sel == doc.count - 2, "Ctrl+Up moves it up");
    st_key(GY_KEY_DELETE, 0); st_check(doc.count == n0 + 1, "Delete removes the copy");
    st_key('T', GY_MOD_SHIFT); st_check(doc.count == n0 + 1, "Shift+T (a column) is refused outside a table");
    st_key(GY_KEY_DELETE, 0); st_check(doc.count == n0, "Delete removes it");
    /* the canvas: a click on the OK button's place selects it */
    st_frames(3);
    for (i = 0; i < doc.count && strcmp(doc.node[i].id, "ok"); i++) {}
    if (i < doc.count && i < canvas_n && canvas_r[i].drawn) {
        gy_rect a;
        sel = -1; st_frames(2);
        /* the canvas's top-left: the drag area is the first thing in the canvas scroll region */
        a.x = canvas_area.x; a.y = canvas_area.y;
        st_click(a.x + (canvas_r[i].x + canvas_r[i].w / 2) * canvas_fit, a.y + (canvas_r[i].y + canvas_r[i].h / 2) * canvas_fit);
        st_check(sel == i, "a click on the canvas selects the widget under it");
    } else st_check(0, "the starter's OK button is on the canvas");
    /* typing into the label box changes the label (one undo step), live */
    fresh = sel;
    st_frames(2);
    if (fresh >= 0) {
        char was[GL_STR];
        strcpy(was, doc.node[fresh].str[0]);
        st_click(eb_rect[1].x + eb_rect[1].w - 4, eb_rect[1].y + eb_rect[1].h / 2);
        gy_input_key(GY_KEY_END, 1); st_frames(1); gy_input_key(GY_KEY_END, 0);
        gy_input_char('!'); st_frames(1); gy_input_char('!'); st_frames(2);
        st_check(strlen(doc.node[fresh].str[0]) == strlen(was) + 2 && !strncmp(doc.node[fresh].str[0], was, strlen(was)), "typing into the label box changes the label");
        gy_unfocus(); st_frames(1);
        act_undo(0);
        st_check(!strcmp(doc.node[fresh].str[0], was), "one undo takes the typed label back");
    }
    /* a change the checks refuse leaves the layout as it was */
    t = doc_text(&doc);
    sel = -1; add_kind(GK_PANE);
    { char *u = doc_text(&doc); st_check(u && !strcmp(u, t), "a pane at the root is refused and nothing changes"); free(u); }
    free(t); free(start);
    st_check(canvas_img != 0, "the canvas was drawn by the renderer");
    /* Out on a parent's last child (it once ran memmove with a size below 0), then undo */
    for (sel = 0; sel < doc.count && strcmp(doc.node[sel].id, "volume"); sel++) {}
    if (sel < doc.count && gl_parent(&doc, sel) >= 0 && gl_end(&doc, gl_parent(&doc, sel)) == gl_end(&doc, sel)) {
        int n1 = doc.count;
        t = doc_text(&doc);
        act_move(-2);
        st_check(doc.count == n1 && sel >= 0 && !strcmp(doc.node[sel].id, "volume") && doc.node[sel].depth == 0 && gl_check(&doc, err, sizeof err),
                 "Out on a parent's last child moves it up a level");
        act_undo(0);
        { char *u = doc_text(&doc); st_check(u && !strcmp(u, t), "undo puts it back"); free(u); }
        free(t);
    } else st_check(0, "the starter's slider is its row's last child");
    /* the name checks: the generated struct and functions must compile */
    memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.name, "gy");
    st_check(!gl_check(&tmp, err, sizeof err), "the layout name gy is refused (gy_frame is GUICy's)");
    for (i = 0; i < doc.count && strcmp(doc.node[i].id, "volume"); i++) {}
    memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.node[i].id, "near");
    st_check(!gl_check(&tmp, err, sizeof err), "the id near is refused (windows.h makes it nothing)");
    memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.node[i].id, "constexpr");
    st_check(!gl_check(&tmp, err, sizeof err), "the id constexpr is refused (C23)");
    memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.node[i].id, "unused_");
    st_check(!gl_check(&tmp, err, sizeof err), "the id unused_ is refused (the struct's own field)");
    {   /* macros: the C library's and windows.h's, and GUICy's GY_ names */
        static const char *const bad[] = { "NULL", "TRUE", "FALSE", "ERROR", "DELETE", "IN", "OUT", "far", "errno", "stdin",
                                           "GY_H", "GY_volume", "gy_volume", "noreturn", NULL };
        int refused = 0, said = 0;
        for (k = 0; bad[k]; k++) {
            memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.node[i].id, bad[k]);
            if (!gl_check(&tmp, err, sizeof err)) refused++;
            if (strstr(err, "can't be a C name: ")) said++;
        }
        st_check(refused == k && said == k, "the ids NULL, TRUE, FALSE, ERROR, DELETE, IN, OUT, far, errno, stdin, GY_*, gy_* and noreturn are refused, saying why");
        memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.node[i].id, "volumeTwo");
        st_check(gl_check(&tmp, err, sizeof err), "a mixed-case id that starts with a lower-case letter is fine");
        st_check(!st_parses("gyl 1\nname a\nsize 200 200\nradio r group=\"TRUE\"\n") && st_parses("gyl 1\nname a\nsize 200 200\nradio r group=\"pick\"\n"),
                 "a radio group TRUE is refused, pick is not");
        memcpy(&tmp, &doc, sizeof doc); strcpy(tmp.name, "NULL");
        st_check(!gl_check(&tmp, err, sizeof err) && strstr(err, "capital"), "the layout name NULL is refused, saying why");
    }
    {   gl_sb h = { 0 }, c = { 0 };
        int ok;
        memcpy(&tmp, &doc, sizeof doc);
        for (i = 0; i < tmp.count && strcmp(tmp.node[i].id, "ok"); i++) {}
        if (i < tmp.count) strcpy(tmp.node[i].str[0], "a */ b /* c");
        ok = i < tmp.count && gl_check(&tmp, err, sizeof err) && gl_gen(&tmp, tmp.name, &h, &c);
        st_check(ok && h.p && strstr(h.p, "a * / b / * c") && !strstr(h.p, "a */"), "a label's */ can't end a comment in the header");
        sb_free(&h); sb_free(&c);
    }
    /* a column holds nothing: neither the reader nor Ctrl+Right (into the node above) puts a node in one */
    st_check(!st_parses("gyl 1\nname a\nsize 200 200\ntable t\n  col c\n    text x\n"), "the reader refuses a node inside a column");
    if (st_parses("gyl 1\nname a\nsize 200 200\ntable t\n  col c\ntext x\n")) {
        st_doc.node[2].depth = 2;              /* the text under the column, as an edit might put it */
        st_check(!gl_check(&st_doc, err, sizeof err) && strstr(err, "holds nothing"), "the checks refuse a node inside a column");
    } else st_check(0, "a table with a column parses");
    /* tab_of: GUICy keeps 39 bytes of it, so a longer one is refused (it would name a different tile) */
    {   char t2[600], l39[40], l40[41];
        memset(l39, 'a', 39); l39[39] = 0; memset(l40, 'a', 40); l40[40] = 0;
        snprintf(t2, sizeof t2, "gyl 1\nname a\nsize 200 200\ntile t1 label=\"%s\"\ntile t2 label=\"B\" tab_of=\"%s\"\n", l39, l39);
        st_check(st_parses(t2), "a tab_of of 39 bytes naming a tile is fine");
        snprintf(t2, sizeof t2, "gyl 1\nname a\nsize 200 200\ntile t1 label=\"%s\"\ntile t2 label=\"B\" tab_of=\"%s\"\n", l40, l40);
        st_check(!st_parses(t2), "the reader refuses a tab_of of 40 bytes");
        snprintf(t2, sizeof t2, "gyl 1\nname a\nsize 200 200\ntile t1 label=\"%s\"\ntile t2 label=\"B\"\n", l40);
        if (st_parses(t2)) { strcpy(st_doc.node[1].str[1], l40); st_check(!gl_check(&st_doc, err, sizeof err) && strstr(err, "tab_of is at most 39"), "the checks refuse a tab_of of 40 bytes, saying why"); }
        else st_check(0, "a tile labelled with 40 bytes parses");
    }
    /* a multi table gets its selection bytes: GY_TABLE_MULTI does nothing without sel */
    if (st_parses("gyl 1\nname a\nsize 300 200\ntable t rows=7 flags=multi\n  col c label=\"C\"\n")) {
        gl_run r = { &st_doc, NULL };
        gl_sb h = { 0 }, c = { 0 };
        int ok = gl_setup(&r);
        st_check(ok && r.rt[0].t.sel && (r.rt[0].t.flags & GY_TABLE_MULTI), "the canvas gives a multi table its sel");
        gl_run_free(&r);
        ok = gl_gen(&st_doc, "a", &h, &c);
        st_check(ok && h.p && c.p && strstr(h.p, "unsigned char t_sel[8];") && strstr(c.p, "s->t.sel = s->t_sel;"), "the generated C gives a multi table its sel");
        sb_free(&h); sb_free(&c);
    } else st_check(0, "a multi table parses");
    /* a layout with no fields: its frame function still uses s (no -Wunused-parameter) */
    {   gl_sb h = { 0 }, c = { 0 };
        int ok = st_parses("gyl 1\nname a\nsize 200 200\npanel p\n  text t label=\"x\"\n") && gl_gen(&st_doc, "a", &h, &c);
        st_check(ok && c.p && strstr(c.p, "void a_frame(a_state *s) {\n    (void)s;\n"), "a layout with no fields marks s used in its frame");
        sb_free(&h); sb_free(&c);
        ok = st_parses("gyl 1\nname a\nsize 200 200\nbutton b\n") && gl_gen(&st_doc, "a", &h, &c);
        st_check(ok && c.p && !strstr(c.p, "(void)s;"), "a layout with a field does not");
        sb_free(&h); sb_free(&c);
    }
    /* undo across New brings the file back */
    set_path(L"st_a.gyl");
    hist_set(hist_at);
    act_new();
    st_check(!path_w[0], "New has no file");
    act_undo(0);
    st_check(!wcscmp(path_w, L"st_a.gyl"), "undo brings the file back with the layout");
    /* Duplicate of an id at the limit (23 bytes): a valid, unused id, every time */
    if (st_parses("gyl 1\nname a\nsize 300 200\nbutton abcdefghijklmnopqrstuvw\ncheck abcdefghijklmnopqrstu99\n")) {
        int dn, dk, ok = 1;
        memcpy(&doc, &st_doc, sizeof doc); hist_push();
        for (dk = 0; dk < 2; dk++) {
            sel = 0; dn = doc.count; act_dup();
            ok = ok && doc.count == dn + 1 && strlen(doc.node[1].id) <= GL_ID - 1 && !gl_ident_why(doc.node[1].id) && gl_check(&doc, err, sizeof err);
        }
        sel = doc.count - 1; dn = doc.count; act_dup();
        ok = ok && doc.count == dn + 1 && gl_check(&doc, err, sizeof err);
        st_check(ok, "Duplicate of a 23-byte id makes a valid unique id (twice), and of one ending in digits");
    } else st_check(0, "a layout with 23-byte ids parses");
    /* new radios get a value their group has not got: after a delete, and on Duplicate */
    if (st_parses("gyl 1\nname a\nsize 300 200\nradio r1 group=\"pick\" chosen=1\nradio r2 group=\"pick\" value=1\nradio r3 group=\"pick\" value=2\n")) {
        int dk, dj, ok = 1;
        memcpy(&doc, &st_doc, sizeof doc); hist_push();
        sel = 1; act_delete();                 /* values 0 and 2 are left: a count gave 2 again */
        sel = doc.count - 1; add_kind(GK_RADIO);
        sel = 0; act_dup();                    /* the copy of the chosen radio 0 */
        for (dk = 0; dk < doc.count; dk++) for (dj = 0; dj < dk; dj++) if (doc.node[dk].kind == GK_RADIO && doc.node[dj].kind == GK_RADIO && !strcmp(doc.node[dk].str[1], doc.node[dj].str[1]) && doc.node[dk].n[0] == doc.node[dj].n[0]) ok = 0;
        for (dk = 1, dj = 0; dk < doc.count; dk++) dj += doc.node[dk].n[1] != 0;
        st_check(ok && doc.count == 4 && dj == 0 && doc.node[0].n[1], "added and duplicated radios get values their group has not got; the copy is not chosen");
    } else st_check(0, "a radio group parses");
    /* round 3: Duplicate cuts a long tile label on a character boundary */
    {   char lb[80], gl[256];
        memset(lb, 'a', 55); strcpy(lb + 55, "\xC3\xA9xx");   /* an e-acute across byte 56 */
        snprintf(gl, sizeof gl, "gyl 1\nname a\nsize 300 200\ntile t label=\"%s\"\n", lb);
        if (st_parses(gl)) {
            int dn;
            memcpy(&doc, &st_doc, sizeof doc); hist_push();
            sel = 0; dn = doc.count; act_dup();
            st_check(doc.count == dn + 1 && gl_check(&doc, err, sizeof err) && gl_text_ok(doc.node[1].str[0], strlen(doc.node[1].str[0])),
                     "Duplicate of a tile whose long label has a 2-byte character at the cut makes a valid copy");
        } else st_check(0, "a tile with a 59-byte label parses");
    }
    /* round 3: a failed Save As keeps the old file, for the document and for every undo step */
    {   int all_a = 1;
        set_path(L"st_a.gyl");
        for (i = 0; i < hist_n; i++) wcscpy(hist[i].path, L"st_a.gyl");
        sel = 0; act_dup();                    /* an edit: a step of st_a.gyl */
        st_dialog = "st_no_such_folder\\st_b.gyl";
        act_save(1);
        st_dialog = NULL;
        for (i = 0; i < hist_n; i++) if (wcscmp(hist[i].path, L"st_a.gyl")) all_a = 0;
        st_check(!wcscmp(path_w, L"st_a.gyl") && all_a, "a failed Save As keeps the old file (and every step's file)");
    }
    /* round 3: the generated names macros would replace (cpuid.h, the C library, windows.h's mixed case) */
    {   static const char *const bad[] = { "environ", "sys_nerr", "sys_errlist", "bit_SSE", "bit_x2APIC", "signature_INTEL_ebx",
                                           "LCS_sRGB", "ExceptionContinueSearch", "VER_PLATFORM_WIN32s", "SAL__in", "Volume2", "toascii", NULL };
        int refused = 0;
        for (k = 0; bad[k]; k++) {
            if (!st_parses("gyl 1\nname a\nsize 300 200\nbutton b\n")) break;
            strcpy(st_doc.node[0].id, bad[k]);
            if (!gl_check(&st_doc, err, sizeof err) && strstr(err, "can't be a C name: ")) refused++;
        }
        st_check(refused == k && !bad[k], "the ids environ, sys_nerr, sys_errlist, bit_*, signature_*, LCS_sRGB, ExceptionContinueSearch, VER_PLATFORM_WIN32s, SAL__in, Volume2 and toascii are refused");
        st_check(st_parses("gyl 1\nname a\nsize 300 200\nbutton volumeUp\ncheck bitrate\n"), "volumeUp and bitrate are fine");
    }
    {   gl_sb h = { 0 }, c = { 0 };            /* round 3: no two ?s in a row anywhere in the generated C (trigraphs) */
        int ok = st_parses("gyl 1\nname a\nsize 300 200\nbutton b label=\"Really?\?! Path?\?/\" tip=\"?\?=\"\ncheck c label=\"?\?(\"\n") && gl_gen(&st_doc, "a", &h, &c);
        st_check(ok && h.p && c.p && !strstr(h.p, "?\?") && !strstr(c.p, "?\?"), "a ?? in a label is never a trigraph in the generated .h (comments) or .c (strings)");
        sb_free(&h); sb_free(&c);
    }
    {   wchar_t wp[MAX_PATH + 32];             /* --shot and --canvas: a PNG under a name that is not ASCII (UTF-8 in) */
        char up[MAX_PATH * 3 + 64];
        static const uint32_t px[4] = { 0xFF000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u };
        FILE *f;
        DWORD n = GetTempPathW(MAX_PATH, wp);
        int ok = n > 0 && n < MAX_PATH;
        if (ok) { wcscat(wp, L"gyl_t\u00EBst_\u0436.png"); DeleteFileW(wp); }
        ok = ok && WideCharToMultiByte(CP_UTF8, 0, wp, -1, up, (int)sizeof up, NULL, NULL) && gyl_write_png(up, px, 2, 2);
        f = ok ? _wfopen(wp, L"rb") : NULL;
        st_check(f != NULL, "a picture path that is not ASCII gets the right file name");
        if (f) { fclose(f); DeleteFileW(wp); }
    }
    st_new_features();
    st_fuzz_gyl();
    path_w[0] = 0; path_u[0] = 0;
    gy_shutdown();
    printf("gylayout selftest: %d failed\n", st_fails);
    return st_fails ? 1 : 0;
}

int main(int argc, char **argv) {
    char err[256];
    {   char **u = gyl_utf8_argv(&argc);       /* UTF-8 paths (gyl_shot.h): read and written with _wfopen */
        if (u) argv = u;
    }
    if (argc >= 2 && !strcmp(argv[1], "--render")) return mode_render(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--canvas")) return mode_canvas(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--gen")) return mode_gen(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--grid")) return mode_grid(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--resave")) return mode_resave(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "--shot")) return mode_shot(argc, argv);
    if (argc == 2 && !strcmp(argv[1], "--selftest")) return mode_selftest();
    if (argc == 2 && !strcmp(argv[1], "--names")) return mode_names();
    if (argc > 2 || (argc == 2 && argv[1][0] == '-')) {
        fprintf(stderr, "usage: gylayout [file.gyl] | --shot OUT.png W H [file.gyl] | --canvas OUT.png W H file.gyl | --grid OUT.png file.gyl | --gen file.gyl OUTDIR | --resave in.gyl out.gyl | --names\n");
        return 2;
    }
    if (!gy_open(&(gy_desc){ .title = "gylayout", .w = 1400, .h = 860, .min_w = 900, .min_h = 560 })) return 1;
    if (!gl_parse(starter, strlen(starter), &doc, err, sizeof err)) return 1;
    hist_push();
    say("Ready: pick a kind on the left (or press its key); click the canvas to select");
    if (argc == 2) { wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, w, MAX_PATH); load_path(w); }
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
