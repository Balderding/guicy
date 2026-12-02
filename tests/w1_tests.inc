/* w1_tests.inc - W1's tests (plans/w1.md 4): tables and lists. Included into gytest.c after p1_tests.inc.
   The scene: a frame with one line of text above a table of 5 columns (Name frozen, Size right-aligned,
   Type, Date, Notes stretch; Name / Size / Type sortable), MULTI. Every cell is formatted at a fixed
   width with the C library's snprintf, so each row pushes the same glyphs whatever its index. Mod mode
   (v = i % 100) is for the runs whose dirty tiles are compared between 100 and 100,000 rows; index mode
   (v = i) for the rest. */

#define W1_SELN 500000
static const gy_theme g_old_theme;                /* gytest.c defines it (--old-theme) */
static unsigned char w1_sel[W1_SELN];
static int w1_rev[100000];
static struct {
    gy_table t;
    gy_column cols[5];
    int mode;                                  /* 1: mod mode */
    float th;                                  /* the table's h (DIPs, 0: the rest) */
    int fb, fe;                                /* the flags begin and end returned, or-ed since the last reset */
    int every;                                 /* the app draws every row (w1_clipper_exact) */
    int checks;                                /* the Type cells hold a gy_check("##on") */
    int chk[2000];
    int outer;                                 /* the table inside an outer scroll region */
    int above, below;                          /* a button above / below the table (the walk scene) */
    int edit;                                  /* an edit box above */
    char ebuf[32];
    int list, listcalls;                       /* a gy_list instead of the table; its callback's calls */
    int cut;                                   /* Notes cells get a long text (cut cells) */
} W1;
static void w1_cols(void) {
    gy_column c[5] = { { "Name", 120, 0, 120, GY_COLUMN_SORT }, { "Size", 90, 0, 90, GY_COLUMN_SORT | GY_COLUMN_RIGHT },
                       { "Type", 80, 0, 80, GY_COLUMN_SORT }, { "Date", 110, 0, 110, 0 }, { "Notes", 160, 0, 160, GY_COLUMN_STRETCH } };
    memcpy(W1.cols, c, sizeof c);
}
static void w1_reset(int nrows, int flags) {
    memset(&W1, 0, sizeof W1);
    w1_cols();
    gy_table_init(&W1.t, W1.cols, 5, nrows, flags);
    W1.t.frozen = 1;
    if (flags & GY_TABLE_MULTI) { W1.t.sel = w1_sel; memset(w1_sel, 0, (size_t)(nrows < W1_SELN ? nrows : W1_SELN)); }
}
static void w1_reverse(int on) {
    int i, n = W1.t.nrows < 100000 ? W1.t.nrows : 100000;
    for (i = 0; i < n; i++) w1_rev[i] = n - 1 - i;
    W1.t.order = on ? w1_rev : NULL;
}
static const char *w1_list_text(void *u, int r) {
    static char b[32];
    (void)u;
    W1.listcalls++;
    snprintf(b, sizeof b, "item %08d", W1.mode ? r % 100 : r);
    return b;
}
static void w1_row(int i) {
    int d = W1.t.order ? W1.t.order[i] : i, v = W1.mode ? i % 100 : d;
    char b[48];
    gy_table_row(i);
    snprintf(b, sizeof b, "row %08d", v); gy_table_text("%s", b);
    snprintf(b, sizeof b, "%08d", v); gy_table_text("%s", b);
    if (W1.checks) { if (gy_table_cell()) gy_check("##on", &W1.chk[d % 2000]); }
    else { snprintf(b, sizeof b, "t%02d", v % 100); gy_table_text("%s", b); }
    snprintf(b, sizeof b, "2026-%02d-%02d", v % 12 + 1, v % 28 + 1); gy_table_text("%s", b);
    if (W1.cut) snprintf(b, sizeof b, "note %08d with a long tail of words", v);
    else snprintf(b, sizeof b, "note %08d", v);
    gy_table_text("%s", b);
}
static void w1_body(void) {
    int i;
    gy_text("Files");
    if (W1.edit) gy_edit("Find", W1.ebuf, sizeof W1.ebuf);
    if (W1.above) gy_button("Above");
    if (W1.outer) { gy_scroll_begin("outer", 300); gy_text("over the table"); }
    if (W1.list) W1.fe |= gy_list("files", &W1.t, W1.th, w1_list_text, NULL);
    else {
        W1.fb |= gy_table_begin("files", &W1.t, W1.th);
        if (W1.every) for (i = 0; i < W1.t.nrows; i++) w1_row(i);
        else for (i = W1.t.first; i <= W1.t.last; i++) w1_row(i);
        W1.fe |= gy_table_end();
    }
    if (W1.outer) { for (i = 0; i < 20; i++) gy_text("under the table %d", i); gy_scroll_end(); }
    if (W1.below) gy_button("Below");
}
static void w1_scene(void) { gy_begin(); w1_body(); gy_end(); }
/* the passes a frame asked for, as gy_frame runs them */
static void w1_settle(void) { int k = 0; while (gy__c.passes > 0 && k < 8) { gy__c.passes--; w1_scene(); k++; } }
static int w1_open(int w, int h, float s, int nrows, int flags) {
    if (!open_at(w, h)) return 0;
    gy_scale_set(s);
    w1_reset(nrows, flags);
    gy_input_mouse(-100, -100);
    frames(w1_scene, 2);
    return 1;
}
#define W1B (gy__c.tb)
static const char *w1_more_label(int i, int *fl) {   /* the » list's callback, as gy__more calls it inside the table */
    const char *s; gy__c.tb.t = &W1.t; s = gy__tb_more_label(&gy__c.tb, i, fl); gy__c.tb.t = NULL; return s;
}
static int w1_rowy(int i) { return (int)(W1B.top + (int64_t)i * W1B.pitch) + W1B.pitch / 2; }   /* the middle of display row i */
static void w1_click(int x, int y, int mods) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 1);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 1);
    gy__c.nkev = 0;                            /* the modifiers are held, not pressed keys */
    tick(500);
    click_at(w1_scene, x, y);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 0);
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, 0);
    w1_scene();
}
static void w1_key(int mods, int k) { key(w1_scene, mods, k); w1_settle(); }
static void w1_wheel(float n) { gy_input_wheel(n); w1_scene(); w1_settle(); }
static void w1_focus_body(void) { gy__c.kfocus = W1B.bid; gy__c.kvis = 1; w1_scene(); }
static int w1_text_at(const char *s, gy__ir *r) { return p1_text(s, r); }

/* --- w1_counts and w1_list: 100 and 100,000 rows format, push and dirty the same ----------------------- */
typedef struct { int nfmt, ninst, ndirty, thumb_h; uint64_t lhash; unsigned char dirty[4096]; } w1_rec;
static void w1_take(w1_rec *r) {
    int tx, ty, bx = (W1B.view.x + W1B.view.w - GY__S.scroll) / GY__TILE, n = 0, x, y;
    uint64_t h = 1469598103934665603ull;
    memset(r->dirty, 0, sizeof r->dirty);
    for (ty = 0; ty < gy__c.tiles_y; ty++)
        for (tx = 0; tx < gy__c.tiles_x && tx < bx; tx++) if (gy__c.tile_dirty[ty * gy__c.tiles_x + tx]) { r->dirty[(ty * 64 + tx) & 4095] = 1; n++; }
    for (y = 0; y < gy__c.h; y++) for (x = 0; x < bx * GY__TILE && x < gy__c.w; x++) h = (h ^ gy__c.px[(size_t)y * (size_t)gy__c.w + (size_t)x]) * 1099511628211ull;
    r->nfmt = gy__c.nfmt; r->ninst = gy__c.ninst; r->ndirty = n; r->lhash = h;
    r->thumb_h = 0;
}
#define W1_STEPS 12
static int w1_script(int nrows, int list, w1_rec *out, int *nout) {
    int s, k = 0;
    if (!w1_open(640, 400, 1, nrows, list ? 0 : GY_TABLE_MULTI)) return 0;
    if (list) { W1.t.cols = NULL; W1.t.ncols = 0; W1.list = 1; }
    W1.mode = 1;
    gy_input_mouse(300, 200);
    for (s = 0; s < W1_STEPS; s++) {
        int f;
        switch (s) {
        case 0: break;                         /* the top */
        case 1: gy_input_wheel(-3); break;
        case 2: gy_input_mouse(300, 150); gy_input_button(0, 1); break;   /* a click on a row: the body's focus */
        case 3: gy_input_button(0, 0); break;
        case 4: case 5: gy_input_key(GY_KEY_PGDN, 1); break;
        case 6: gy_input_key(GY_KEY_CTRL, 1); gy_input_key('A', 1); gy_input_key('A', 0); gy_input_key(GY_KEY_CTRL, 0); break;
        case 7: gy_input_mouse(300, 250); break;   /* a hover move */
        case 8: gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_END, 1); gy_input_key(GY_KEY_END, 0); gy_input_key(GY_KEY_SHIFT, 0); break;
        case 9: gy_input_key(GY_KEY_END, 1); break;
        case 10: gy_input_key(GY_KEY_PGUP, 1); break;
        case 11: gy_input_key(GY_KEY_END, 1); break;
        }
        for (f = 0; f < 2; f++) { w1_scene(); w1_take(&out[k++]); }
        if (s == 4 || s == 5 || s == 9 || s == 10 || s == 11) gy_input_key(s == 9 || s == 11 ? GY_KEY_END : s == 10 ? GY_KEY_PGUP : GY_KEY_PGDN, 0);
    }
    w1_scene(); w1_take(&out[k++]);            /* an unchanged frame */
    *nout = k;
    return 1;
}
static int w1_compare_runs(int list) {
    static w1_rec a[64], b[64];
    int na, nb, i, calls_small;
    char text[48];
    gy__ir r;
    if (!w1_script(100, list, a, &na)) return 0;
    calls_small = W1.listcalls;
    gy_shutdown();
    if (!w1_script(100000, list, b, &nb)) return 0;
    CHECK(na == nb, "step counts differ");
    for (i = 0; i < na; i++) {
        CHECK(a[i].nfmt == b[i].nfmt, "frame %d: %d formats with 100 rows, %d with 100,000", i, a[i].nfmt, b[i].nfmt);
        CHECK(a[i].ninst == b[i].ninst, "frame %d: %d instances with 100 rows, %d with 100,000", i, a[i].ninst, b[i].ninst);
        CHECK(a[i].ndirty == b[i].ndirty && !memcmp(a[i].dirty, b[i].dirty, sizeof a[i].dirty), "frame %d: the dirty tiles left of the bar differ (%d, %d)", i, a[i].ndirty, b[i].ndirty);
        CHECK(a[i].lhash == b[i].lhash, "frame %d: the pixels left of the bar differ", i);
    }
    CHECK(a[na - 1].ndirty == 0 && b[na - 1].ndirty == 0, "an unchanged frame dirtied %d / %d tiles", a[na - 1].ndirty, b[na - 1].ndirty);
    CHECK(W1.t.cursor == 99999 || list, "End: the cursor is on %d", W1.t.cursor);
    snprintf(text, sizeof text, list ? "item %08d" : "row %08d", 99);   /* mod mode: the last row reads 99 */
    CHECK(w1_text_at(text, &r) && r.y + r.h <= W1B.B.y + W1B.B.h, "End: the last row's text is not at the bottom");
    if (list) { CHECK(W1.listcalls - calls_small < 64 * 26, "the callback ran %d times over the script", W1.listcalls); }
    LOG("%d frames, formats / instances / dirty tiles / pixels left of the bar equal at 100 and 100,000 rows (%d formats, %d instances at the top); ", na, a[0].nfmt, a[0].ninst);
    return 1;
}
static int t_w1_counts(void) { return w1_compare_runs(0); }

/* --- w1_text: the cell text follows the real index ---------------------------------------------------- */
static int t_w1_text(void) {
    int i;
    char s[48];
    if (!w1_open(640, 1500, 1, 100000, GY_TABLE_MULTI)) return 0;
    CHECK(w1_text_at("row 00000042", NULL) && w1_text_at("00000042", NULL), "row 42's Name / Size records are missing at the top");
    for (i = W1.t.first; i <= W1.t.last && w1_rowy(i) + W1B.pitch / 2 <= W1B.view.y + W1B.view.h; i++) { snprintf(s, sizeof s, "row %08d", i); CHECK(w1_text_at(s, NULL), "row %d's Name is missing", i); }
    w1_focus_body(); w1_key(0, GY_KEY_END);
    CHECK(w1_text_at("row 00099999", NULL) && w1_text_at("note 00099999", NULL), "after End the last row's Name / Notes are missing");
    gy_shutdown();
    if (!w1_open(640, 400, 1, 100000, 0)) return 0;
    W1.t.cols = NULL; W1.t.ncols = 0; W1.list = 1;
    frames(w1_scene, 2);
    w1_focus_body(); w1_key(0, GY_KEY_END);
    CHECK(w1_text_at("item 00099999", NULL), "gy_list: after End the last item is missing");
    LOG("row 42, every visible row, row 99,999 after End and the list's last item read their own index; ");
    return 1;
}

/* --- w1_clipper_exact: drawing only first..last equals drawing every row -------------------------------- */
static int w1_clip_run(int every, int wheel, int *inst, int *nf, uint64_t *h) {
    if (!w1_open(640, 400, 1, 2000, GY_TABLE_MULTI)) return 0;
    W1.every = every;
    gy_input_mouse(300, 200); frames(w1_scene, 2);
    if (wheel) { gy_input_wheel(-7); frames(w1_scene, 2); }
    *inst = gy__c.ninst; *nf = gy__c.nfmt; *h = frame_hash();
    gy_shutdown();
    return 1;
}
static int t_w1_clipper_exact(void) {
    int w, i0, i1, f0, f1;
    uint64_t h0, h1;
    for (w = 0; w < 2; w++) {
        if (!w1_clip_run(1, w, &i0, &f0, &h0) || !w1_clip_run(0, w, &i1, &f1, &h1)) return 0;
        CHECK(h0 == h1 && i0 == i1 && f0 == f1, "%s: every row %d instances %d formats, first..last %d / %d, hashes %s", w ? "scrolled" : "top", i0, f0, i1, f1, h0 == h1 ? "equal" : "differ");
    }
    LOG("2,000 rows: every row and first..last give equal pictures, instances (%d) and formats (%d), top and scrolled; ", i1, f1);
    return w1_open(640, 400, 1, 2000, GY_TABLE_MULTI);
}

/* --- w1_scroll_bottom: the content height is exact ------------------------------------------------------ */
static int w1_bottom_case(int n) {
    gy__ir r;
    if (!w1_open(640, 400, 1, n, 0)) return 0;
    w1_focus_body(); w1_key(0, GY_KEY_END);
    CHECK(W1.t.cursor == n - 1 && W1.t.last == n - 1, "%d rows: End put the cursor on %d, last %d", n, W1.t.cursor, W1.t.last);
    r = (gy__ir){ 0, (int)(W1B.top + (int64_t)(n - 1) * W1B.pitch), 0, W1B.pitch };
    CHECK(r.y + r.h == W1B.B.y + W1B.B.h, "%d rows: the last row's bottom %d, the body's %d", n, r.y + r.h, W1B.B.y + W1B.B.h);
    CHECK(gy__state(W1B.bid)->f1 == (float)((int64_t)n * W1B.pitch), "%d rows: the content is %.0f, not %d x %d", n, (double)gy__state(W1B.bid)->f1, n, W1B.pitch);
    return 1;
}
static int t_w1_scroll_bottom(void) {
    if (!w1_bottom_case(1000)) return 0;
    gy_shutdown();
    if (!w1_bottom_case(500000)) return 0;
    LOG("1,000 and 500,000 rows: End's row ends at the body's bottom, f1 = rows x pitch; ");
    return 1;
}

/* --- w1_big: no overflow at 50,000,000 rows at 200 % ---------------------------------------------------- */
static int w1_big_step(int n, int what, int *nf, int *ni) {
    switch (what) {
    case 0: w1_key(0, GY_KEY_HOME); break;
    case 1: w1_key(0, GY_KEY_END); break;
    case 2: w1_key(0, GY_KEY_PGUP); break;
    case 3: w1_key(0, GY_KEY_END); break;
    }
    (void)n;
    *nf = gy__c.nfmt; *ni = gy__c.ninst;
    return 1;
}
static int t_w1_big(void) {
    static const int N = 50000000;
    int s, nf[4], ni[4], tf[4], ti[4], last_vis;
    gy__ir bar, thumb;
    if (!w1_open(640, 400, 2, 100, 0)) return 0;   /* the twin: 100 rows at the same scale */
    w1_focus_body();
    for (s = 0; s < 4; s++) w1_big_step(100, s, &tf[s], &ti[s]);
    gy_shutdown();
    if (!w1_open(640, 400, 2, N, 0)) return 0;
    w1_focus_body();
    gy__c.error[0] = 0;
    for (s = 0; s < 4; s++) {
        w1_big_step(N, s, &nf[s], &ni[s]);
        CHECK(nf[s] == tf[s] && ni[s] == ti[s], "step %d: %d formats %d instances, the 100-row twin %d / %d", s, nf[s], ni[s], tf[s], ti[s]);
        if (s == 0) CHECK(W1.t.first == 0 && W1B.top == W1B.in.y, "Home: first %d, row 0 at %lld (in.y %d)", W1.t.first, (long long)W1B.top, W1B.in.y);
        if (s == 1 || s == 3) {
            CHECK(W1.t.last == N - 1 && W1.t.cursor == N - 1, "End: last %d cursor %d", W1.t.last, W1.t.cursor);
            CHECK(W1B.top + (int64_t)N * W1B.pitch == W1B.B.y + W1B.B.h, "End: the last row's bottom is not the body's bottom");
            CHECK(w1_text_at("row 49999999", NULL), "End: no \"row 49999999\" record");
        }
    }
    bar.x = W1B.view.x + W1B.view.w - GY__S.scroll; bar.y = W1B.view.y + 3 * GY__S.line; bar.h = W1B.view.h - 6 * GY__S.line;
    thumb.h = gy__maxi(2 * GY__S.scroll, (int)((float)bar.h * gy__state(W1B.bid)->f2 / gy__state(W1B.bid)->f1));
    thumb.y = bar.y + (int)((float)(bar.h - thumb.h) * gy__state(W1B.bid)->f0 / gy__maxf(1, gy__state(W1B.bid)->f1 - gy__state(W1B.bid)->f2));
    CHECK(thumb.h == 2 * GY__S.scroll && thumb.y + thumb.h == bar.y + bar.h, "End: the thumb is %d high at %d, the bar ends at %d", thumb.h, thumb.y, bar.y + bar.h);
    last_vis = W1.t.last - 1;
    w1_click(W1B.in.x + 20, w1_rowy(last_vis), 0);
    CHECK(W1.t.cursor == last_vis, "a click on row %d put the cursor on %d", last_vis, W1.t.cursor);
    CHECK(!gy_last_error()[0], "an error: %s", gy_last_error());
    W1.t.nrows = N + 1; w1_scene();
    CHECK(strstr(gy_last_error(), "nrows"), "50,000,001 rows were not refused");
    W1.t.nrows = N; w1_scene(); w1_scene();
    LOG("50,000,000 rows at 200 %% (content %lld px): Home, End, PgUp, End exact, thumb at the bar's end, a click on row %d; 50,000,001 refused; ", (long long)W1B.content, last_vis);
    return 1;
}

/* --- w1_select_keys: every key of 3.4 against a model ----------------------------------------------------- */
typedef struct { int mods, key; } w1_k;
static int w1_model(const w1_k *ks, int n, int rows, int page, const int *order, unsigned char *sel, int *cur, int *anc) {
    int i, c = -1, a = -1, j;
    memset(sel, 0, (size_t)rows);
    for (i = 0; i < n; i++) {
        int m = ks[i].mods, k = ks[i].key, nc = c, mv = 0;
        if (k == GY_KEY_DOWN) { nc = c < 0 ? 0 : gy__mini(rows - 1, c + 1); mv = 1; }
        if (k == GY_KEY_UP) { nc = c < 0 ? 0 : gy__maxi(0, c - 1); mv = 1; }
        if (k == GY_KEY_PGDN) { nc = c < 0 ? 0 : gy__mini(rows - 1, c + page); mv = 1; }
        if (k == GY_KEY_PGUP) { nc = c < 0 ? 0 : gy__maxi(0, c - page); mv = 1; }
        if (k == GY_KEY_HOME) { nc = 0; mv = 1; }
        if (k == GY_KEY_END) { nc = rows - 1; mv = 1; }
        if (mv && m != GY_MOD_SHIFT && m != GY_MOD_CTRL && m != 0) mv = 0;
        if (mv) {
            int a0 = a >= 0 ? a : c >= 0 ? c : nc;
            c = nc;
            if (m == GY_MOD_SHIFT) { a = a0; memset(sel, 0, (size_t)rows); for (j = gy__mini(a, c); j <= gy__maxi(a, c); j++) sel[order ? order[j] : j] = 1; }
            else if (m == 0) { a = c; memset(sel, 0, (size_t)rows); sel[order ? order[c] : c] = 1; }
        } else if (k == GY_KEY_SPACE && m == 0 && c >= 0) { a = c; memset(sel, 0, (size_t)rows); sel[order ? order[c] : c] = 1; }
        else if (k == GY_KEY_SPACE && m == GY_MOD_CTRL && c >= 0) { a = c; sel[order ? order[c] : c] ^= 1; }
        else if (k == 'A' && m == GY_MOD_CTRL) memset(sel, 1, (size_t)rows);
    }
    *cur = c; *anc = a;
    return 1;
}
static int t_w1_select_keys(void) {
    static const w1_k ks[24] = { { 0, GY_KEY_DOWN }, { GY_MOD_SHIFT, GY_KEY_DOWN }, { GY_MOD_SHIFT, GY_KEY_DOWN }, { GY_MOD_SHIFT, GY_KEY_DOWN },
        { GY_MOD_CTRL, GY_KEY_DOWN }, { GY_MOD_CTRL, GY_KEY_SPACE }, { GY_MOD_CTRL, GY_KEY_DOWN }, { GY_MOD_CTRL, GY_KEY_SPACE },
        { GY_MOD_SHIFT, GY_KEY_END }, { GY_MOD_CTRL, 'A' }, { 0, GY_KEY_HOME }, { 0, GY_KEY_SPACE }, { 0, GY_KEY_PGDN },
        { GY_MOD_SHIFT, GY_KEY_PGUP }, { 0, GY_KEY_UP }, { GY_MOD_SHIFT, GY_KEY_UP }, { 0, GY_KEY_END }, { GY_MOD_SHIFT, GY_KEY_HOME },
        { 0, GY_KEY_PGDN }, { GY_MOD_CTRL, GY_KEY_PGDN }, { GY_MOD_CTRL, GY_KEY_SPACE }, { GY_MOD_SHIFT, GY_KEY_PGDN }, { 0, GY_KEY_DOWN },
        { GY_MOD_CTRL, GY_KEY_UP } };
    static unsigned char ref[1000];
    int rev, i, c, a, page;
    for (rev = 0; rev < 2; rev++) {
        if (rev) gy_shutdown();
        if (!w1_open(640, 400, 1, 1000, GY_TABLE_MULTI)) return 0;
        w1_reverse(rev);
        frames(w1_scene, 1);
        page = gy__maxi(1, W1B.B.h / W1B.pitch - 1);
        w1_focus_body();
        for (i = 0; i < 24; i++) {
            w1_key(ks[i].mods, ks[i].key);
            w1_model(ks, i + 1, 1000, page, W1.t.order, ref, &c, &a);
            CHECK(W1.t.cursor == c && W1.t.anchor == a && !memcmp(ref, w1_sel, 1000), "%s order, key %d (mods %d, key %d): cursor %d anchor %d, the model %d %d, sel %s",
                  rev ? "reversed" : "identity", i, ks[i].mods, ks[i].key, W1.t.cursor, W1.t.anchor, c, a, memcmp(ref, w1_sel, 1000) ? "differs" : "equal");
        }
    }
    LOG("24 keys, identity and reversed order: cursor, anchor and sel equal the model; ");
    return 1;
}

/* --- w1_select_mouse: clicks, double-clicks, a check box in a cell -------------------------------------------- */
static int w1_nsel(int n) { int i, k = 0; for (i = 0; i < n; i++) k += w1_sel[i]; return k; }
static int t_w1_select_mouse(void) {
    int x, i;
    uint32_t id3 = 0, id4 = 0;
    if (!w1_open(640, 400, 1, 1000, GY_TABLE_MULTI)) return 0;
    x = W1B.in.x + 20;
    w1_click(x, w1_rowy(2), 0);
    CHECK(w1_nsel(1000) == 1 && w1_sel[2] && W1.t.cursor == 2 && W1.t.anchor == 2, "click: sel %d, cursor %d", w1_nsel(1000), W1.t.cursor);
    w1_click(x, w1_rowy(4), GY_MOD_CTRL);
    CHECK(w1_nsel(1000) == 2 && w1_sel[4] && W1.t.anchor == 4, "Ctrl+click: sel %d", w1_nsel(1000));
    w1_click(x, w1_rowy(7), GY_MOD_SHIFT);
    CHECK(w1_nsel(1000) == 4 && w1_sel[4] && w1_sel[7] && !w1_sel[2] && W1.t.anchor == 4 && W1.t.cursor == 7, "Shift+click: sel %d anchor %d", w1_nsel(1000), W1.t.anchor);
    w1_click(x, w1_rowy(1), GY_MOD_CTRL | GY_MOD_SHIFT);
    CHECK(w1_nsel(1000) == 7 && w1_sel[1] && w1_sel[7], "Ctrl+Shift+click: sel %d", w1_nsel(1000));
    gy_shutdown();
    if (!w1_open(640, 400, 1, 5, GY_TABLE_MULTI)) return 0;   /* a click below the rows clears */
    w1_click(x, w1_rowy(1), 0);
    w1_click(x, W1B.B.y + W1B.B.h - 4, 0);
    CHECK(w1_nsel(5) == 0 && W1.t.cursor == 1, "a click below the rows: sel %d cursor %d", w1_nsel(5), W1.t.cursor);
    gy_shutdown();
    if (!w1_open(640, 400, 1, 1000, GY_TABLE_MULTI)) return 0;   /* a double-click */
    W1.fe = 0;
    gy_input_mouse(x, w1_rowy(5)); w1_scene();
    gy_input_button(0, 1); w1_scene(); gy_input_button(0, 0); w1_scene();
    tick(100);
    gy_input_button(0, 1); w1_scene(); gy_input_button(0, 0); w1_scene();
    CHECK((W1.fe & GY_TABLE_ACTIVATE) && W1.t.cursor == 5 && w1_nsel(1000) == 1, "double-click: flags %d cursor %d", W1.fe, W1.t.cursor);
    gy_shutdown();
    if (!w1_open(640, 400, 1, 1000, GY_TABLE_MULTI)) return 0;   /* check boxes in the Type cells */
    W1.checks = 1; frames(w1_scene, 2);
    {   int k, n = gy__c.nkf, dup = 0, j;
        for (k = 0; k < n; k++) for (j = k + 1; j < n; j++) if (gy__c.kf[k] == gy__c.kf[j]) dup = 1;
        CHECK(!dup, "the walk holds a widget twice: the cells' check boxes share an id"); }
    w1_click(W1B.x[2] + GY__S.inset + 6, w1_rowy(3), 0);
    CHECK(W1.chk[3] == 1 && W1.chk[4] == 0 && w1_nsel(1000) == 0, "a click on row 3's check: chk3 %d chk4 %d sel %d", W1.chk[3], W1.chk[4], w1_nsel(1000));
    for (i = 0; i < gy__c.nkf; i++) { if (i == 4) id3 = gy__c.kf[i]; if (i == 5) id4 = gy__c.kf[i]; }
    CHECK(id3 && id4 && id3 != id4, "row 3's and row 4's check boxes have one id");
    {   uint64_t h1, h2;                       /* the resting picture equals one drawn fresh with the same state */
        w1_click(x, w1_rowy(6), 0); w1_settle();
        h1 = frame_hash();
        gy_tiles(0); w1_scene(); h2 = frame_hash(); gy_tiles(1);
        CHECK(h1 == h2, "the picture after the click's passes differs from a fresh one"); }
    LOG("click, Ctrl, Shift, Ctrl+Shift, below the rows, a double-click (activate), a check box per row with its own id; ");
    return 1;
}

/* --- w1_single: single mode ------------------------------------------------------------------------------- */
static int t_w1_single(void) {
    if (!w1_open(640, 400, 1, 1000, 0)) return 0;
    w1_focus_body();
    w1_key(0, GY_KEY_DOWN); w1_key(0, GY_KEY_DOWN);
    CHECK(W1.t.cursor == 1, "Down x2: cursor %d", W1.t.cursor);
    w1_key(0, GY_KEY_END); CHECK(W1.t.cursor == 999, "End: %d", W1.t.cursor);
    w1_key(0, GY_KEY_HOME); w1_key(0, GY_KEY_UP); CHECK(W1.t.cursor == 0, "Home, Up: %d", W1.t.cursor);
    CHECK(gy_table_row(0) == 0, "gy_table_row outside a table returned selected");
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key('A', 1);
    gy_begin(); w1_body();
    CHECK(gy_key_pressed(GY_KEYCODE(GY_MOD_CTRL, 'A')), "Ctrl+A was taken in single mode");
    gy_end(); gy_input_key('A', 0); gy_input_key(GY_KEY_CTRL, 0); w1_scene();
    /* Space after a Tab: gy__kfocus takes it; after a click it reaches the app */
    gy__c.kfocus = W1B.bid; gy__c.kvis = 1; w1_scene();
    gy_input_key(GY_KEY_SPACE, 1);
    gy_begin(); w1_body();
    CHECK(!gy_key_pressed(GY_KEY_SPACE) && W1.t.cursor == 0, "Tab focus: Space reached the app or moved the cursor");
    gy_end(); gy_input_key(GY_KEY_SPACE, 0); w1_scene();
    w1_click(W1B.in.x + 20, w1_rowy(3), 0);
    CHECK(gy__c.kfocus == W1B.bid && !gy__c.kvis && W1.t.cursor == 3, "a click did not focus the body quietly");
    gy_input_key(GY_KEY_SPACE, 1);
    gy_begin(); w1_body();
    CHECK(gy_key_pressed(GY_KEY_SPACE) && W1.t.cursor == 3, "click focus: Space did not reach the app");
    gy_end(); gy_input_key(GY_KEY_SPACE, 0); w1_scene();
    LOG("single mode: the cursor is the selection, Ctrl+A not taken, Space taken after Tab and passed after a click; ");
    return 1;
}

/* --- w1_sort: sorting by click and by key ------------------------------------------------------------- */
static int w1_nlines(void) { int i, n = 0; for (i = 0; i < gy__c.ninst; i++) n += gy__c.inst[i].kind == GY__K_LINE; return n; }
static int t_w1_sort(void) {
    int hy, l0, l1;
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) return 0;
    hy = W1B.H.y + W1B.H.h / 2;
    l0 = w1_nlines();
    W1.fb = 0; click_at(w1_scene, W1B.x[1] + 20, hy);
    CHECK((W1.fb & GY_TABLE_SORT) && W1.t.sort_col == 1 && W1.t.sort_desc == 0, "a click on Size: flags %d col %d desc %d", W1.fb, W1.t.sort_col, W1.t.sort_desc);
    frames(w1_scene, 1); l1 = w1_nlines();
    CHECK(l1 == l0 + 2, "the sort mark: %d lines, unsorted %d", l1, l0);
    W1.fb = 0; click_at(w1_scene, W1B.x[1] + 20, hy);
    CHECK((W1.fb & GY_TABLE_SORT) && W1.t.sort_desc == 1, "a second click: desc %d", W1.t.sort_desc);
    W1.fb = 0; click_at(w1_scene, W1B.x[3] + 20, hy);
    CHECK(!(W1.fb & GY_TABLE_SORT) && W1.t.sort_col == 1, "Date (not sortable) sorted");
    W1.fb = 0; click_at(w1_scene, W1B.x[2] + W1B.w[2] - 1, hy);   /* a press on Type's grip */
    CHECK(!(W1.fb & GY_TABLE_SORT) && W1.t.sort_col == 1, "a press on a grip sorted");
    gy__c.kfocus = W1B.hid; gy__c.kvis = 1; gy__state(W1B.id)->i1 = 0; w1_scene();
    W1.fb = 0; w1_key(0, GY_KEY_RIGHT); w1_key(0, GY_KEY_RIGHT); w1_key(0, GY_KEY_ENTER);
    CHECK((W1.fb & GY_TABLE_SORT) && W1.t.sort_col == 2 && W1.t.sort_desc == 0, "the header keys: col %d", W1.t.sort_col);
    LOG("Size by click (asc, desc), Date refused, a grip press never sorts, Type by keys, the mark is 2 lines; ");
    return 1;
}

/* --- w1_resize: grips, keys, the fit, stretch columns, at 100 % and 125 % --------------------------------- */
static void w1_drag(int x0, int y, int dx) {
    tick(500);                                 /* never a double-click with the last press */
    gy_input_mouse(x0, y); w1_scene();
    gy_input_button(0, 1); w1_scene();
    gy_input_mouse(x0 + dx / 2, y); w1_scene();
    gy_input_mouse(x0 + dx, y); w1_scene();
    gy_input_button(0, 0); w1_scene();
    gy_input_mouse(-100, -100); w1_scene(); w1_settle();
}
static int w1_resize_at(float s) {
    int hy, w0, px0, k;
    float wd;
    tf_on();
    if (!w1_open(900, 400, s, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    hy = W1B.H.y + W1B.H.h / 2;
    k = 2; w0 = W1B.w[k]; wd = W1.cols[k].w;
    W1.fe = W1.fb = 0;
    w1_drag(W1B.x[k] + W1B.w[k] - 1, hy, s == 1 ? 40 : 50);
    CHECK(W1.cols[k].w == wd + 40 && (W1.fb & GY_TABLE_COLS), "a drag of %d px at %.2f: w %.2f, want %.2f", s == 1 ? 40 : 50, (double)s, (double)W1.cols[k].w, (double)(wd + 40));
    CHECK(gy__rnd(W1.cols[k].w * s) == W1B.w[k], "w x scale %d != shown %d", gy__rnd(W1.cols[k].w * s), W1B.w[k]);
    w1_drag(W1B.x[k] + W1B.w[k] - 1, hy, -400);
    CHECK(W1B.w[k] == gy__px(4.0f), "a drag past the min: %d px, the min %d", W1B.w[k], gy__px(4.0f));
    w1_drag(W1B.x[k] + W1B.w[k] - 1, hy, 2000);
    CHECK(W1B.w[k] == gy__rnd(W1.cols[k].w * s) && W1B.w[3] == gy__px(4.0f), "a drag past the room: %d px (w %d), Date %d", W1B.w[k], gy__rnd(W1.cols[k].w * s), W1B.w[3]);
    /* the fit (double-click) and Ctrl+Shift+Home give the widest text + 2 insets */
    gy_input_mouse(W1B.x[k] + W1B.w[k] - 1, hy); w1_scene();
    gy_input_button(0, 1); w1_scene(); gy_input_button(0, 0); w1_scene(); tick(50);
    gy_input_button(0, 1); w1_scene(); gy_input_button(0, 0); w1_scene(); w1_settle();
    px0 = gy__maxi(gy__text_w("t00", NULL), gy__text_w("Type", NULL)) + 2 * GY__S.inset;
    CHECK(W1B.w[k] == gy__maxi(px0, gy__px(4.0f)) && W1.cols[k].w == (float)W1B.w[k] / s, "the fit: %d px, want %d", W1B.w[k], px0);
    w1_drag(W1B.x[k] + W1B.w[k] - 1, hy, 30);
    gy__c.kfocus = W1B.hid; gy__c.kvis = 1; gy__state(W1B.id)->i1 = k; w1_scene();
    w1_key(GY_MOD_CTRL | GY_MOD_SHIFT, GY_KEY_HOME);
    CHECK(W1B.w[k] == gy__maxi(px0, gy__px(4.0f)), "Ctrl+Shift+Home: %d px, the fit %d", W1B.w[k], px0);
    w0 = W1B.w[k];
    W1.fb = 0; w1_key(GY_MOD_SHIFT, GY_KEY_RIGHT);
    CHECK(W1B.w[k] == w0 + gy__rnd(8 * s) && (W1.fb & GY_TABLE_COLS), "Shift+Right: %d px, want %d", W1B.w[k], w0 + gy__rnd(8 * s));
    w1_key(GY_MOD_SHIFT | GY_MOD_CTRL, GY_KEY_RIGHT);
    CHECK(W1B.w[k] == w0 + gy__rnd(8 * s) + gy__rnd(s), "Ctrl+Shift+Right: %d px", W1B.w[k]);
    w1_key(GY_MOD_SHIFT, GY_KEY_HOME);
    CHECK(W1.cols[k].w == 80, "Shift+Home: w %.2f, def 80", (double)W1.cols[k].w);
    /* the frozen Name dragged wider never hides a shown scrolling column */
    {   int last = W1B.lastshown, mw = W1B.mw;
        w1_drag(W1B.x[0] + W1B.w[0] - 1, hy, 600);
        CHECK(W1B.lastshown == last && W1B.mw == mw, "the frozen drag changed the shown set (%d -> %d, » %d -> %d)", last, W1B.lastshown, mw, W1B.mw);
        CHECK(gy__rnd(W1.cols[0].w * s) == W1B.w[0], "Name's w x scale %d != shown %d", gy__rnd(W1.cols[0].w * s), W1B.w[0]);
        w1_key(GY_MOD_SHIFT, GY_KEY_HOME); }
    tf_off();
    return 1;
}
static int w1_stretch_case(float s, int two) {
    int hy, before, after, typ0, k = 4;
    tf_on();
    if (!w1_open(900, 400, s, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    if (two) { W1.cols[2].flags |= GY_COLUMN_STRETCH; frames(w1_scene, 2); }
    hy = W1B.H.y + W1B.H.h / 2;
    before = W1B.w[k]; typ0 = W1B.w[2];
    CHECK(before > gy__rnd(W1.cols[k].w * s), "Notes shows %d, its w %d: no spare", before, gy__rnd(W1.cols[k].w * s));
    W1.fb = 0;                                 /* a press on its grip that never moves changes nothing */
    gy_input_mouse(W1B.x[k] + W1B.w[k] - 1, hy); w1_scene(); gy_input_button(0, 1); w1_scene(); gy_input_button(0, 0); w1_scene(); w1_settle();
    CHECK(W1B.w[k] == before && !(W1.t.sized >> k & 1) && !(W1.fb & GY_TABLE_COLS), "a still press changed Notes");
    {   int gx = W1B.x[k] + W1B.w[k] - 1;
        tick(500); gy_input_mouse(gx, hy); w1_scene(); gy_input_button(0, 1); w1_scene();
        gy_input_mouse(gx - 1, hy); w1_scene(); w1_scene();   /* the hand-over frame: Notes moves by the mouse's 1 px, no jump */
        CHECK(W1B.w[k] == before - 1 && (W1.t.sized >> k & 1) && (!two || W1B.w[2] == typ0 + 1), "the hand-over: Notes %d px (before %d), sized %d, Type %d (was %d)",
              W1B.w[k], before, (int)(W1.t.sized >> k & 1), W1B.w[2], typ0);
        gy_input_mouse(gx - 40, hy); w1_scene(); gy_input_button(0, 0); w1_scene(); gy_input_mouse(-100, -100); w1_settle(); }
    after = W1B.w[k];
    CHECK(after == before - 40 && gy__rnd(W1.cols[k].w * s) == after, "dragged 40 px narrower: %d px (before %d), w x s %d", after, before, gy__rnd(W1.cols[k].w * s));
    if (two) CHECK(W1B.w[2] == typ0 + 40, "Type took %d px, want %d", W1B.w[2], typ0 + 40);
    gy__c.kfocus = W1B.hid; gy__c.kvis = 1; gy__state(W1B.id)->i1 = k; w1_scene();
    w1_key(GY_MOD_SHIFT, GY_KEY_HOME);
    CHECK(!(W1.t.sized >> k & 1) && W1B.w[k] > gy__rnd(W1.cols[k].w * s), "Shift+Home: sized %d, %d px", (int)(W1.t.sized >> k & 1), W1B.w[k]);
    w1_key(GY_MOD_SHIFT, GY_KEY_RIGHT);
    CHECK((W1.t.sized >> k & 1) && W1B.w[k] == gy__rnd(W1.cols[k].w * s), "Shift+Right on a stretch column: sized %d", (int)(W1.t.sized >> k & 1));
    tf_off();
    return 1;
}
static int t_w1_resize(void) {
    if (!w1_resize_at(1)) return 0;
    gy_shutdown(); if (!w1_resize_at(1.25f)) return 0;
    gy_shutdown(); if (!w1_stretch_case(1, 0)) return 0;
    gy_shutdown(); if (!w1_stretch_case(1.25f, 0)) return 0;
    gy_shutdown(); if (!w1_stretch_case(1, 1)) return 0;
    LOG("drags at 100 and 125 %% (+40 DIPs), the min, the room, the fit and Ctrl+Shift+Home, the keys, the frozen drag, stretch hand-over (one and two stretch columns); ");
    return 1;
}

/* --- w1_fit: the shrink rule over a width sweep, no sideways bar --------------------------------------------- */
static int w1_fit_check(int bw) {
    int k, nc = 5, fz = 1, used = 0, R, A, sum, mw = 0, last, x;
    int fl[5], wa[5], ew[5];
    for (k = 0; k < nc; k++) { fl[k] = gy__px(4.0f); wa[k] = gy__maxi(fl[k], gy__rnd(W1.cols[k].w)); }
    /* the frozen column (need: the coloff column's floor and the ») */
    ew[0] = gy__maxi(fl[0], gy__mini(wa[0], bw - fl[W1.t.coloff] - W1B.mwv)); used = ew[0];
    R = bw - used;
    for (sum = 0, k = W1.t.coloff; k < nc; k++) sum += fl[k];
    if (W1.t.coloff == fz && sum <= R) last = nc - 1;
    else { mw = W1B.mwv; for (sum = fl[W1.t.coloff], last = W1.t.coloff; last + 1 < nc && sum + fl[last + 1] <= R - mw; ) sum += fl[++last]; }
    A = R - mw;
    for (sum = 0, k = W1.t.coloff; k <= last; k++) sum += fl[k];
    for (used = 0, k = W1.t.coloff; k <= last; k++) { sum -= fl[k]; ew[k] = gy__maxi(fl[k], gy__mini(wa[k], A - used - sum)); used += ew[k]; }
    CHECK(last == W1B.lastshown && mw == W1B.mw, "W %d: shown to %d with » %d, want %d / %d", bw, W1B.lastshown, W1B.mw, last, mw);
    for (k = W1.t.coloff; k <= last; k++) CHECK(W1B.w0[k] == ew[k], "W %d: column %d is %d px, the formula %d", bw, k, W1B.w0[k], ew[k]);
    CHECK(W1B.w0[0] == ew[0] && W1B.x[0] == W1B.in.x, "W %d: the frozen column %d at %d", bw, W1B.w0[0], W1B.x[0]);
    for (x = W1B.in.x, k = 0; k < nc; k++) {
        if (!W1B.w[k]) continue;
        CHECK(W1B.x[k] >= x && W1B.w[k] >= fl[k], "W %d: column %d overlaps or is under its floor", bw, k);
        x = W1B.x[k] + W1B.w[k];
    }
    CHECK(x <= W1B.in.x + W1B.in.w - W1B.mw || W1B.lastshown == W1.t.coloff, "W %d: the columns pass the body (%d > %d)", bw, x, W1B.in.x + W1B.in.w);
    {   int c, s2, ex = -1;                    /* coloff_max against a brute-force search */
        for (c = fz; c < nc && ex < 0; c++) { for (s2 = 0, k = c; k < nc; k++) s2 += fl[k]; if (s2 <= (c == fz ? W1B.R : W1B.R - W1B.mwv)) ex = c; }
        if (ex < 0) ex = nc - 1;
        CHECK(ex == W1B.cmax, "W %d: coloff_max %d, the search %d", bw, W1B.cmax, ex); }
    return 1;
}
static int t_w1_fit(void) {
    int i, any_more = 0, any_all = 0, any_cut = 0;
    tf_on();
    if (!w1_open(1240, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    for (i = 0; i < 30; i++) {
        int bw = 240 + i * 33, fw = bw + 2 * GY__S.pad + 2 * GY__S.radius + GY__S.scroll + 2 * GY__S.line;
        gy_shutdown(); if (!open_at(fw, 400)) { tf_off(); return 0; }
        { gy_table keep = W1.t; w1_reset(100, GY_TABLE_MULTI); W1.t.coloff = keep.coloff; }
        W1.t.coloff = (i % 3 == 2) ? 2 : 1;
        gy_input_mouse(-100, -100); frames(w1_scene, 2);
        if (!w1_fit_check(W1B.in.w)) { tf_off(); return 0; }
        if (W1B.mw) any_more = 1; else any_all = 1;
        if (W1B.mw) {                          /* exactly the hidden columns are not GY__MORE_SHOWN */
            int k, fl;
            for (k = 1; k < 5; k++) { (void)w1_more_label(k - 1, &fl); CHECK(!!(fl & GY__MORE_SHOWN) == (W1B.w[k] > 0), "W %d: column %d's list flag", W1B.in.w, k); }
        } else CHECK(W1.t.coloff == 1, "W %d: no » with coloff %d", W1B.in.w, W1.t.coloff);
        if (p1_has_ell()) any_cut = 1;
    }
    CHECK(any_more && any_all && any_cut, "the sweep never showed a » (%d), everything (%d) or a cut cell (%d)", any_more, any_all, any_cut);
    gy_shutdown();                             /* a locked column alone, wider than the room: its want, cut by the clip */
    if (!open_at(300, 400)) { tf_off(); return 0; }
    w1_reset(100, GY_TABLE_MULTI); W1.cols[2].flags |= GY_COLUMN_LOCK; W1.cols[2].w = 400; W1.t.coloff = 2;
    gy_input_mouse(-100, -100); frames(w1_scene, 2);
    CHECK(W1B.w[2] == 400 && W1B.lastshown == 2, "a locked 400 px column alone: %d px", W1B.w[2]);
    {   int i2; for (i2 = 0; i2 < gy__c.ninst; i2++) { gy__ir c = gy__c.clips[gy__c.inst[i2].clip]; CHECK(!gy__c.inst[i2].clip || c.x + c.w <= W1B.T.x + W1B.T.w, "an instance's clip passes the table"); } }
    tf_off();
    LOG("30 widths (240..1197 px of body), coloff 1 and 2: the 2.4 formula, the shown set, the » flags, coloff_max; a locked column alone keeps 400 px; ");
    return 1;
}

/* --- w1_more: the » list ------------------------------------------------------------------------------- */
static void w1_click_more(void) { tick(500); click_at(w1_scene, W1B.mr.x + W1B.mr.w / 2, W1B.mr.y + W1B.mr.h / 2); w1_settle(); }
static int t_w1_more(void) {
    int y;
    tf_on();
    if (!w1_open(320, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    CHECK(W1B.mw > 0 && W1B.lastshown < 4, "320 px: no » (lastshown %d)", W1B.lastshown);
    w1_click_more();
    CHECK(gy__more_is_open() && gy__c.popup_id == W1B.mid, "a click did not open the list");
    w1_key(0, GY_KEY_ESC);
    CHECK(!gy__more_is_open(), "Esc did not close the list");
    w1_click_more();
    y = W1B.list_r.y + GY__S.radius + 3 * GY__S.row_h + GY__S.row_h / 2;   /* list row 3: column 4 (Notes) */
    click_at(w1_scene, W1B.list_r.x + 20, y); w1_settle();
    CHECK(W1B.lastshown == 4 && W1.t.coloff <= W1B.cmax, "picking Notes: lastshown %d coloff %d", W1B.lastshown, W1.t.coloff);
    w1_click_more();
    click_at(w1_scene, W1B.list_r.x + 20, W1B.list_r.y + GY__S.radius + GY__S.row_h / 2); w1_settle();
    CHECK(W1.t.coloff == 1, "picking Size: coloff %d", W1.t.coloff);
    /* by keys: Tab to the », Enter, a letter, Enter */
    gy__c.kfocus = W1B.mid; gy__c.kvis = 1; w1_scene();
    w1_key(0, GY_KEY_ENTER);
    CHECK(gy__more_is_open(), "Enter did not open the list");
    gy_input_char('n'); w1_scene(); w1_settle();
    w1_key(0, GY_KEY_ENTER);
    CHECK(W1B.lastshown == 4, "the letter n then Enter did not show Notes (lastshown %d)", W1B.lastshown);
    W1.cols[1].label = "Size##sz"; w1_scene();
    {   int fl; CHECK(!strcmp(w1_more_label(0, &fl), "Size##sz"), "the label pointer was not passed as it is"); }
    w1_click_more();
    CHECK(w1_text_at("Size", NULL) && !w1_text_at("Size##sz", NULL), "the list shows the ## part");
    w1_key(0, GY_KEY_ESC);
    gy_shutdown();
    /* a short table whose list hangs below it: a pick outside T keeps the »'s focus */
    if (!w1_open(320, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    W1.th = 60; frames(w1_scene, 2);
    gy__c.kfocus = W1B.mid; gy__c.kvis = 1; w1_scene();
    w1_key(0, GY_KEY_ENTER);
    CHECK(gy__more_is_open() && W1B.list_r.y + W1B.list_r.h > W1B.T.y + W1B.T.h, "the list does not hang below the short table");
    click_at(w1_scene, W1B.list_r.x + 20, W1B.list_r.y + W1B.list_r.h - GY__S.radius - GY__S.row_h / 2); w1_settle();
    CHECK(gy__c.kfocus == W1B.mid, "a pick outside T dropped the focus (kfocus %08x)", gy__c.kfocus);
    {   int c0 = W1.t.coloff; w1_key(0, GY_KEY_RIGHT); (void)c0; }
    tf_off();
    LOG("opens by click and Enter, Esc closes, picks right and left, a letter jumps, ## not shown, a pick under a short table keeps the focus; ");
    return 1;
}

/* --- w1_page_cols: sideways paging ------------------------------------------------------------------------ */
static int t_w1_page_cols(void) {
    int x0, c, i, k;
    tf_on();
    if (!w1_open(340, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    for (k = 0; k < 5; k++) W1.cols[k].min = 60;
    W1.cols[3].w = W1.cols[3].min = 100; W1.cols[2].min = W1.cols[2].w = 90;
    frames(w1_scene, 2);
    x0 = W1B.x[0];
    CHECK(W1B.cmax >= 4, "the scene pages only to %d", W1B.cmax);
    w1_focus_body();
    w1_key(0, GY_KEY_RIGHT); CHECK(W1.t.coloff == 2 && W1B.x[0] == x0, "Right: coloff %d", W1.t.coloff);
    w1_key(0, GY_KEY_LEFT); w1_key(0, GY_KEY_LEFT); CHECK(W1.t.coloff == 1, "Left x2: coloff %d", W1.t.coloff);
    for (i = 0; i < 6; i++) w1_key(0, GY_KEY_RIGHT);
    CHECK(W1.t.coloff == W1B.cmax, "Right x6: coloff %d, max %d", W1.t.coloff, W1B.cmax);
    c = W1B.cmax;
    gy_input_mouse(W1B.in.x + 60, W1B.in.y + 40);
    gy_input_key(GY_KEY_SHIFT, 1); gy__c.nkev = 0; w1_wheel(1); gy_input_key(GY_KEY_SHIFT, 0); w1_scene();
    CHECK(W1.t.coloff == c - 1, "Shift+wheel up: coloff %d", W1.t.coloff);
    {   static const int own[1] = { GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_WHEEL) };
        gy_keys_owned(own, 1);
        float f0 = gy__state(W1B.bid)->f0;
        gy_input_key(GY_KEY_SHIFT, 1); gy__c.nkev = 0; gy_input_wheel(-1); w1_scene();
        CHECK(W1.t.coloff == c - 1 && gy__state(W1B.bid)->f0 > f0, "an owned Shift+wheel paged (%d) or did not scroll the rows", W1.t.coloff);
        gy_input_key(GY_KEY_SHIFT, 0); gy_keys_owned(NULL, 0); w1_scene(); }
    W1.t.coloff = 1; w1_scene();
    gy_input_wheel_x(1); w1_scene(); CHECK(W1.t.coloff == 2, "wheel_x +1: %d", W1.t.coloff);
    gy_input_wheel_x(-1); w1_scene(); CHECK(W1.t.coloff == 1, "wheel_x -1: %d", W1.t.coloff);
    for (i = 0; i < 10; i++) { gy_input_wheel_x(0.25f); w1_scene(); }
    CHECK(W1.t.coloff == 3 && gy__state(W1B.sid)->f0 == 0.5f, "ten 0.25 notches: coloff %d remainder %.2f", W1.t.coloff, (double)gy__state(W1B.sid)->f0);
    W1.t.coloff = 1; gy__state(W1B.sid)->f0 = 0; w1_scene();
    gy_input_wheel_x(0.25f); w1_scene(); gy_input_wheel_x(-0.25f); w1_scene();
    CHECK(W1.t.coloff == 1, "0.25 then -0.25 paged to %d", W1.t.coloff);
    W1.t.coloff = W1B.cmax; w1_scene(); c = W1.t.coloff;
    for (i = 0; i < 5; i++) { gy_input_wheel_x(0.6f); w1_scene(); }
    gy_input_wheel_x(-0.6f); w1_scene();
    CHECK(W1.t.coloff == c, "at the max, 5 x 0.6 then -0.6: coloff %d, was %d", W1.t.coloff, c);
    gy_shutdown();                             /* growing the frame lowers coloff to the max with a use */
    if (!open_at(1400, 400)) { tf_off(); return 0; }
    W1.t.coloff = 4; gy_input_mouse(-100, -100); frames(w1_scene, 2);
    CHECK(W1.t.coloff == 1, "a wide frame kept coloff %d", W1.t.coloff);
    gy_shutdown();                             /* a NOHEADER table pages by keys and wheels and has no » */
    if (!open_at(300, 400)) { tf_off(); return 0; }
    w1_reset(100, GY_TABLE_NOHEADER); gy_input_mouse(-100, -100); frames(w1_scene, 2);
    CHECK(W1B.mw == 0 && W1B.cmax > 1, "NOHEADER: » %d, cmax %d", W1B.mw, W1B.cmax);
    w1_focus_body(); w1_key(0, GY_KEY_RIGHT); CHECK(W1.t.coloff == 2, "NOHEADER Right: %d", W1.t.coloff);
    gy_input_mouse(W1B.in.x + 40, W1B.in.y + 20); gy_input_wheel_x(1); w1_scene(); CHECK(W1.t.coloff == 3 || W1.t.coloff == W1B.cmax, "NOHEADER wheel_x: %d", W1.t.coloff);
    tf_off();
    LOG("Left / Right, Shift+wheel (owned: left alone), wheel_x +-1, fractions (2 pages + 0.5 kept, +-0.25 nothing, nothing banked at the end), a wide frame, NOHEADER; ");
    return 1;
}

/* --- w1_wheel_outer: the wheel goes back out ---------------------------------------------------------------- */
static int t_w1_wheel_outer(void) {
    float f;
    if (!w1_open(640, 400, 1, 5, GY_TABLE_MULTI)) return 0;
    W1.outer = 1; W1.th = 200; frames(w1_scene, 2);
    gy_input_mouse(W1B.in.x + 20, W1B.in.y + 20); w1_scene();
    f = gy__state(gy__hash("outer", 0))->f0;
    w1_wheel(-1);
    CHECK(gy__state(gy__hash("outer", 0))->f0 > f, "a wheel over a 5-row table did not scroll the outer region");
    gy_shutdown();
    if (!w1_open(640, 400, 1, 1000, GY_TABLE_MULTI)) return 0;
    W1.outer = 1; W1.th = 200; frames(w1_scene, 2);
    gy_input_mouse(W1B.in.x + 20, W1B.in.y + 20); w1_scene();
    f = gy__state(gy__hash("outer", 0))->f0;
    w1_wheel(-1);
    CHECK(gy__state(gy__hash("outer", 0))->f0 == f && gy__state(W1B.bid)->f0 > 0, "a 1,000-row table did not take the wheel");
    LOG("5 rows: the outer region scrolls; 1,000 rows: the table does; ");
    return 1;
}

/* --- w1_frozen ----------------------------------------------------------------------------------------- */
static int t_w1_frozen(void) {
    int x0, w0, c, i, div = 0;
    tf_on();
    if (!w1_open(420, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    x0 = W1B.x[0]; w0 = W1B.w[0];
    for (c = 1; c <= W1B.cmax; c++) { W1.t.coloff = c; w1_scene(); CHECK(W1B.x[0] == x0 && W1B.w[0] == w0, "coloff %d moved the frozen column", c); }
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && in->x1 - in->x0 == GY__S.line && in->x0 == W1B.x[0] + W1B.w[0] - GY__S.line && in->y0 == W1B.H.y) div = 1;
    }
    CHECK(div, "no frozen divider");
    gy__c.error[0] = 0;
    W1.cols[0].min = 600; w1_scene(); w1_scene();
    CHECK(strstr(gy_last_error(), "the frozen columns need 6"), "no note: %s", gy_last_error());
    CHECK(W1B.lastshown < W1.t.coloff || W1B.R <= 0, "frozen over W: a scrolling column shows");
    for (i = 0; i < gy__c.ninst; i++) { gy__ir cl = gy__c.clips[gy__c.inst[i].clip]; CHECK(!gy__c.inst[i].clip || cl.x + cl.w <= W1B.T.x + W1B.T.w, "an instance is drawn past T"); }
    tf_off();
    LOG("the frozen rect stays at every coloff, the divider is drawn, frozen mins over W show no scrolling column; ");
    return 1;
}

/* --- w1_lock: developer locks are final ------------------------------------------------------------------ */
static int w1_lock_t(void) { return (int)gy__c.lock_t; }
static int t_w1_lock(void) {
    int hy, s0, i, lt;
    float sw;
    unsigned rng = 0x10C4u;
    char line[256];
    tf_on();
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    W1.cols[1].flags |= GY_COLUMN_LOCK; frames(w1_scene, 2);
    hy = W1B.H.y + W1B.H.h / 2;
    s0 = W1B.w[1]; sw = W1.cols[1].w;
    gy__c.lock_msg[0] = 0;
    w1_drag(W1B.x[1] + W1B.w[1] - 1, hy, 60);
    CHECK(W1B.w[1] == s0 && W1.cols[1].w == sw && !strcmp(gy__c.lock_msg, "Locked: Size"), "a drag on locked Size: %d px, note \"%s\"", W1B.w[1], gy__c.lock_msg);
    gy__c.kfocus = W1B.hid; gy__c.kvis = 1; gy__state(W1B.id)->i1 = 1; w1_scene();
    w1_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w1_key(GY_MOD_SHIFT, GY_KEY_HOME); w1_key(GY_MOD_CTRL | GY_MOD_SHIFT, GY_KEY_HOME);
    w1_scene();
    CHECK(W1.cols[1].w == sw, "the keys resized locked Size");
    gy_table_save(&W1.t, line, sizeof line);
    {   char *p = strrchr(line, ':'); if (p) snprintf(p + 1, sizeof line - (size_t)(p + 1 - line), "120.0,30.0,80.0,110.0,160.0"); }
    CHECK(gy_table_load(&W1.t, line) && W1.cols[1].w == sw, "a load line changed locked Size to %.1f", (double)W1.cols[1].w);
    w1_scene(); w1_scene();
    /* Name dragged +200 where that would squeeze Size: Size keeps its px; the note once */
    gy__c.lock_msg[0] = 0; lt = -1;
    {   int x = W1B.x[0] + W1B.w[0] - 1, k;
        gy_input_mouse(x, hy); w1_scene(); gy_input_button(0, 1); w1_scene();
        for (k = 1; k <= 20; k++) {
            tick(10); gy_input_mouse(x + k * 20, hy); w1_scene();
            CHECK(W1B.w[1] == s0, "during the drag Size is %d px", W1B.w[1]);
            if (lt < 0 && gy__c.lock_msg[0]) lt = w1_lock_t();
        }
        gy_input_button(0, 0); w1_scene(); gy_input_mouse(-100, -100); w1_settle(); }
    CHECK(W1B.w[1] == s0 && gy__rnd(W1.cols[0].w) == W1B.w[0] && !strcmp(gy__c.lock_msg, "Locked: Size") && w1_lock_t() == lt,
          "Name +400: Size %d px, Name w %.1f shown %d, note \"%s\" (set %s)", W1B.w[1], (double)W1.cols[0].w, W1B.w[0], gy__c.lock_msg, w1_lock_t() == lt ? "once" : "again");
    gy__c.kfocus = W1B.hid; gy__c.kvis = 1; gy__state(W1B.id)->i1 = 0; w1_scene();
    for (i = 0; i < 30; i++) w1_key(GY_MOD_SHIFT, GY_KEY_RIGHT);
    CHECK(W1B.w[1] == s0 && gy__rnd(W1.cols[0].w) == W1B.w[0], "Shift+Right x30 on Name squeezed Size (%d px)", W1B.w[1]);
    w1_key(GY_MOD_SHIFT, GY_KEY_HOME);
    gy_shutdown();
    /* the frame narrowed until Size does not fit: it hides behind », its w unchanged; a pick shows it at its px */
    if (!open_at(300, 400)) { tf_off(); return 0; }
    w1_reset(100, GY_TABLE_MULTI); W1.cols[1].flags |= GY_COLUMN_LOCK; W1.cols[2].w = 200;
    gy_input_mouse(-100, -100); frames(w1_scene, 2);
    W1.t.coloff = 2; frames(w1_scene, 2);
    CHECK(W1B.w[1] == 0 && W1.cols[1].w == sw && W1B.mw > 0, "narrow: Size %d px, w %.1f, » %d", W1B.w[1], (double)W1.cols[1].w, W1B.mw);
    {   int fl; (void)w1_more_label(0, &fl); CHECK(!(fl & GY__MORE_SHOWN), "the list shows hidden Size as shown"); }
    if (!gy__test_no_more) {
        w1_click_more();
        click_at(w1_scene, W1B.list_r.x + 20, W1B.list_r.y + GY__S.radius + GY__S.row_h / 2); w1_settle();
        CHECK(W1B.w[1] == s0, "the pick shows Size at %d px, not %d", W1B.w[1], s0);
    }
    gy_shutdown();
    /* a locked column not at coloff: Type locked, coloff Size; Name +300 and Size +300 stop with Type shown at its px */
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    W1.cols[2].flags |= GY_COLUMN_LOCK; frames(w1_scene, 2);
    {   int t0 = W1B.w[2];
        float n0;
        gy__c.lock_msg[0] = 0;
        w1_drag(W1B.x[0] + W1B.w[0] - 1, hy, 300);
        CHECK(W1B.w[2] == t0 && !strcmp(gy__c.lock_msg, "Locked: Type"), "Name +300: Type %d px (was %d), note \"%s\"", W1B.w[2], t0, gy__c.lock_msg);
        w1_drag(W1B.x[0] + W1B.w[0] - 1, hy, -300);
        gy__c.lock_msg[0] = 0;
        w1_drag(W1B.x[1] + W1B.w[1] - 1, hy, 300);
        CHECK(W1B.w[2] == t0 && !strcmp(gy__c.lock_msg, "Locked: Type"), "Size +300: Type %d px, note \"%s\"", W1B.w[2], gy__c.lock_msg);
        W1.t.flags |= GY_TABLE_LOCK; n0 = W1.cols[3].w;   /* GY_TABLE_LOCK: nothing resizes; sorting still works */
        w1_drag(W1B.x[3] + W1B.w[3] - 1, hy, 40);
        CHECK(W1.cols[3].w == n0, "GY_TABLE_LOCK: Date resized");
        click_at(w1_scene, W1B.x[1] + 10, hy);
        CHECK(W1.t.sort_col == 1, "sorting a locked column failed");
        W1.t.flags &= ~GY_TABLE_LOCK; w1_scene();
        /* the fuzz: events never change a locked width or its shown px, and change an unlocked one */
        {   float w4 = W1.cols[3].w; int changed = 0, nev = QN(2000) + 200;
            for (i = 0; i < nev; i++) {
                int r;
                rng = rng * 1103515245u + 12345u; r = (int)(rng >> 16) % 100;
                if (r < 50) gy_input_mouse((int)((rng >> 8) % 640u), W1B.H.y + (int)((rng >> 4) % 60u));
                else if (r < 60) gy_input_button(0, 1);
                else if (r < 70) gy_input_button(0, 0);
                else if (r < 80) { static const int ks[4] = { GY_KEY_RIGHT, GY_KEY_LEFT, GY_KEY_HOME, GY_KEY_DOWN }; gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(ks[r % 4], 1); gy_input_key(ks[r % 4], 0); gy_input_key(GY_KEY_SHIFT, 0); }
                else if (r < 85) gy_input_wheel(r & 1 ? 1.0f : -1.0f);
                else if (r < 90) { gy__c.kfocus = W1B.hid; gy__state(W1B.id)->i1 = r % 5; }
                else tick(500);
                w1_scene();
                CHECK(W1.cols[2].w == 80 && (W1B.w[2] == 0 || W1B.w[2] == t0), "fuzz event %d: locked Type is %.1f DIPs / %d px", i, (double)W1.cols[2].w, W1B.w[2]);
                if (W1.cols[3].w != w4) changed = 1;
            }
            gy_input_button(0, 0); w1_scene();
            CHECK(changed, "the fuzz never resized an unlocked column");
            LOG("a %d-event fuzz; ", nev); }
    }
    tf_off();
    LOG("drag, keys and a load line leave locked Size; Name dragged and Shift+Right x30 stop at it (the note once); narrow: Size hides, a pick shows it at its px; Type locked off coloff; GY_TABLE_LOCK; ");
    return 1;
}

/* --- w1_save_load: the saved line ------------------------------------------------------------------------ */
static int t_w1_save_load(void) {
    static const char *const bad[16] = { "gyx1:1,0,1,10:120.0,90.0,80.0,110.0,160.0", "gyt1:1,0,1,10:120.0,90.0,80.0,110.0",
        "gyt1:1,0,1,10:120.0,9a.0,80.0,110.0,160.0", "gyt1:1,0,1,10:120.0,NaN,80.0,110.0,160.0", "gyt1:1,0,1,10:120.0,1e30,80.0,110.0,160.0",
        "gyt1:1,0,1,10:120.0,-90.0,80.0,110.0,160.0", "gyt1:1,0,1,10:120.0,,80.0,110.0,160.0", "gyt1:1,0,1,10120.0,90.0,80.0,110.0,160.0",
        NULL, "gyt1:1,0,1,2:120.0,90.0,80.0,110.0,160.0", "gyt1:1,0,1,10000000000000000:120.0,90.0,80.0,110.0,160.0",
        "gyt1:7,0,1,10:120.0,90.0,80.0,110.0,160.0", "gyt1:1,2,1,10:120.0,90.0,80.0,110.0,160.0", "gyt1:1,0,9,10:120.0,90.0,80.0,110.0,160.0",
        "gyt1:1,0,1,:120.0,90.0,80.0,110.0,160.0", "gyt1:1,0,1,10:120.0,90.0,80.0,110.0,160.0,5.0" };
    static char big[10001];
    char line[512], l2[512];
    gy_table keep;
    gy_column kc[5];
    int i;
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) return 0;
    W1.t.sort_col = 2; W1.t.sort_desc = 1; W1.t.coloff = 2; W1.t.sized = 1ull << 4;
    W1.cols[0].w = 133.5f; W1.cols[4].w = 171.0f; W1.cols[3].w = 99.9f;
    CHECK(gy_table_save(&W1.t, line, sizeof line), "save failed");
    CHECK(!strcmp(line, "gyt1:2,1,2,10:133.5,90.0,80.0,99.9,171.0"), "the line is \"%s\"", line);
    CHECK(!gy_table_save(&W1.t, l2, 10) && l2[0] == 0, "a short buffer was not refused");
    W1.t.sort_col = -1; W1.t.sort_desc = 0; W1.t.coloff = 1; W1.t.sized = 0; w1_cols();
    CHECK(gy_table_load(&W1.t, line), "load refused \"%s\"", line);
    CHECK(W1.t.sort_col == 2 && W1.t.sort_desc == 1 && W1.t.coloff == 2 && W1.t.sized == 1ull << 4 && W1.cols[0].w == 133.5f && W1.cols[4].w == 171.0f,
          "after load: sort %d desc %d coloff %d sized %llx", W1.t.sort_col, W1.t.sort_desc, W1.t.coloff, W1.t.sized);
    memset(big, '1', 10000); memcpy(big, "gyt1:1,0,1,0:", 13);
    for (i = 0; i < 16; i++) {
        const char *b = bad[i] ? bad[i] : big;
        keep = W1.t; memcpy(kc, W1.cols, sizeof kc);
        CHECK(!gy_table_load(&W1.t, b), "hostile line %d was loaded", i);
        CHECK(!memcmp(&keep, &W1.t, sizeof keep) && !memcmp(kc, W1.cols, sizeof kc), "hostile line %d changed the table", i);
    }
    CHECK(gy_table_load(&W1.t, "gyt1:-1,0,1,0:10.0,90.0,80.0,110.0,160.0") && W1.cols[0].w == 60.0f, "a width under the min loaded as %.1f", (double)W1.cols[0].w);
    w1_scene();
    LOG("save, change, load: sort, coloff, sized and widths back; 16 hostile lines refused byte-equal; under min loads as min; ");
    return 1;
}

/* --- w1_scale: DIPs at four factors ------------------------------------------------------------------ */
static int t_w1_scale(void) {
    static const float f[4] = { 1, 1.25f, 1.5f, 2 };
    int i, k;
    tf_on();
    for (i = 0; i < 4; i++) {
        if (i) gy_shutdown();
        if (!w1_open((int)(1100 * f[i]), (int)(400 * f[i]), f[i], 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
        CHECK(W1B.H.h == GY__S.row_h && W1B.pitch == GY__S.row_h, "at %.2f: header %d, pitch %d, row_h %d", (double)f[i], W1B.H.h, W1B.pitch, GY__S.row_h);
        for (k = 0; k < 4; k++) CHECK(W1B.w[k] == gy__rnd(W1.cols[k].w * f[i]), "at %.2f: column %d is %d px, want %d", (double)f[i], k, W1B.w[k], gy__rnd(W1.cols[k].w * f[i]));
        W1.cols[4].w = 2000; W1.cols[4].min = 2000; frames(w1_scene, 2);
        CHECK(W1B.mw && W1B.mr.w == GY__S.row_h - 3 * GY__S.line && W1B.mr.h == W1B.mr.w, "at %.2f: the » square %d, want %d", (double)f[i], W1B.mr.w, GY__S.row_h - 3 * GY__S.line);
    }
    tf_off();
    LOG("factors 1, 1.25, 1.5, 2: header and pitch = row_h, columns = rnd(w x scale), the » row_h - 3 lines; ");
    return 1;
}

/* --- w1_small: the minimum height ----------------------------------------------------------------------- */
static void w1_small_scene(void) {
    int i;
    gy_begin();
    gy_scroll_begin("outer", 120);
    for (i = 0; i < 30; i++) gy_text("line %d", i);
    W1.fb |= gy_table_begin("files", &W1.t, W1.th);
    for (i = W1.t.first; i <= W1.t.last; i++) w1_row(i);
    W1.fe |= gy_table_end();
    gy_scroll_end();
    gy_end();
}
static int t_w1_small(void) {
    int hmin;
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) return 0;
    hmin = 2 * GY__S.radius + GY__S.row_h + GY__S.line + GY__S.row_h;
    gy__c.error[0] = 0;
    W1.th = 1; w1_scene();
    CHECK(W1B.T.h == hmin && W1B.B.h == W1B.pitch && W1.t.first <= W1.t.last && !gy_last_error()[0], "h 1: T %d (hmin %d), B %d, %d..%d", W1B.T.h, hmin, W1B.B.h, W1.t.first, W1.t.last);
    gy_begin(); gy_row_h(370); gy_text("tall"); gy_row_h(0);
    W1.th = 0; W1.fb |= gy_table_begin("files", &W1.t, 0);
    CHECK(W1B.T.h == hmin, "little room left: T %d, hmin %d", W1B.T.h, hmin);
    gy_table_end(); gy_end();
    W1.th = 100;
    frames(w1_small_scene, 2);                 /* below the outer region's view */
    CHECK(W1.t.first == 0 && W1.t.last == -1, "a table outside the view: %d..%d", W1.t.first, W1.t.last);
    W1.th = 0; w1_scene();
    LOG("h 1 and little room left: header plus one row; outside an outer view: first 0, last -1; ");
    return 1;
}

/* --- w1_dirty: dirty tiles stay exact ------------------------------------------------------------------- */
static int w1_dirty_run(int on, uint64_t *hs) {
    int i;
    tf_on();
    if (!w1_open(400, 400, 1, 1000, GY_TABLE_MULTI)) { tf_off(); return 0; }
    gy_tiles(on);
    for (i = 0; i < 12; i++) {
        switch (i) {
        case 0: gy_input_mouse(200, 150); break;
        case 1: gy_input_mouse(200, 180); break;
        case 2: gy_input_button(0, 1); break;
        case 3: gy_input_button(0, 0); break;
        case 4: gy_input_mouse(200, 210); break;
        case 5: gy_input_key(GY_KEY_DOWN, 1); break;
        case 6: gy_input_key(GY_KEY_DOWN, 0); gy_input_wheel(-1); break;
        case 7: gy_input_mouse(W1B.mr.x + 3, W1B.mr.y + 3); gy_input_button(0, 1); break;
        case 8: gy_input_button(0, 0); break;
        case 9: gy_input_button(0, 1); break;
        case 10: gy_input_button(0, 0); break;
        case 11: gy_input_mouse(-100, -100); break;
        }
        w1_scene(); w1_scene();
        hs[i] = frame_hash();
    }
    tf_off();
    return 1;
}
static int t_w1_dirty(void) {
    uint64_t a[12], b[12];
    int i, ty, tx, bad = 0, y3, y4;
    if (!w1_dirty_run(0, b)) return 0;
    gy_shutdown();
    if (!w1_dirty_run(1, a)) return 0;
    for (i = 0; i < 12; i++) CHECK(a[i] == b[i], "step %d differs from a full redraw", i);
    frames(w1_scene, 1);
    CHECK(gy_get_stats().dirty_tiles == 0, "an unchanged frame drew %d tiles", gy_get_stats().dirty_tiles);
    gy_input_mouse(W1B.in.x + 20, w1_rowy(3)); w1_scene(); w1_scene();
    gy_input_mouse(W1B.in.x + 20, w1_rowy(4)); w1_scene();
    y3 = (int)(W1B.top + 3 * (int64_t)W1B.pitch); y4 = y3 + 2 * W1B.pitch;
    for (ty = 0; ty < gy__c.tiles_y; ty++) for (tx = 0; tx < gy__c.tiles_x; tx++)
        if (gy__c.tile_dirty[ty * gy__c.tiles_x + tx] && (ty * GY__TILE + GY__TILE <= y3 || ty * GY__TILE >= y4)) bad++;
    CHECK(!bad, "a hover from row 3 to 4 dirtied %d tiles away from those rows", bad);
    LOG("12 steps (hover, click, key, wheel, the » open and closed) equal with tiles on and off; still 0 tiles; a hover from row 3 to 4 dirties only their tiles; ");
    return 1;
}

/* --- w1_focus_walk: keyboard reach ---------------------------------------------------------------------- */
static int w1_kf_index(uint32_t id) { int i; for (i = 0; i < gy__c.nkf; i++) if (gy__c.kf[i] == id) return i; return -1; }
static int t_w1_focus_walk(void) {
    static const int keys[4] = { GY_KEY_DOWN, GY_KEY_SPACE, GY_KEY_ENTER, 'A' };
    int ih, im, ib, ia, iz, k, j;
    tf_on();
    if (!w1_open(320, 420, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    W1.above = W1.below = 1; W1.th = 260; frames(w1_scene, 2);
    ih = w1_kf_index(W1B.hid); im = w1_kf_index(W1B.mid); ib = w1_kf_index(W1B.bid);
    ia = w1_kf_index(gy__hash("Above", 0)); iz = w1_kf_index(gy__hash("Below", 0));
    CHECK(W1B.mw && ia >= 0 && ia < ih && ih < im && im < ib && ib < iz, "the walk: above %d, header %d, » %d, body %d, below %d", ia, ih, im, ib, iz);
    gy__c.kfocus = gy__hash("Above", 0); gy__c.kvis = 1; w1_scene();
    w1_key(0, GY_KEY_TAB); CHECK(gy__c.kfocus == W1B.hid, "Tab 1 did not reach the header");
    w1_key(0, GY_KEY_TAB); CHECK(gy__c.kfocus == W1B.mid, "Tab 2 did not reach the »");
    w1_key(0, GY_KEY_TAB); CHECK(gy__c.kfocus == W1B.bid, "Tab 3 did not reach the body");
    {   int i, ring = 0, g = 2 * GY__S.line;  /* the body's outline is drawn (outside B, not culled) */
        for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].x0 == W1B.B.x - g && gy__c.inst[i].y0 == W1B.B.y - g) ring = 1;
        CHECK(ring, "no outline around the body after a Tab"); }
    w1_key(0, GY_KEY_TAB); CHECK(gy__c.kfocus == gy__hash("Below", 0), "Tab 4 did not reach the button below");
    w1_click(W1B.in.x + 20, w1_rowy(2), 0);
    CHECK(gy__c.kfocus == W1B.bid && !gy__c.kvis, "a row click did not focus the body");
    w1_key(0, GY_KEY_DOWN); CHECK(W1.t.cursor == 3, "Down after a click: cursor %d", W1.t.cursor);
    for (k = 0; k < 2; k++) {                  /* a press outside the table ends its focus; the keys reach the app */
        if (k) { gy__c.kfocus = W1B.bid; gy__c.kvis = 1; w1_scene(); }
        click_at(w1_scene, 300, 8);
        CHECK(gy__c.kfocus == 0, "%s: a press outside kept the focus", k ? "Tab focus" : "click focus");
        for (j = 0; j < 4; j++) {
            if (keys[j] == 'A') gy_input_key(GY_KEY_CTRL, 1);
            gy_input_key(keys[j], 1);
            gy_begin(); w1_body();
            CHECK(gy_key_pressed(keys[j] == 'A' ? GY_KEYCODE(GY_MOD_CTRL, 'A') : keys[j]), "%s: key %d did not reach the app", k ? "Tab focus" : "click focus", keys[j]);
            gy_end(); gy_input_key(keys[j], 0); if (keys[j] == 'A') gy_input_key(GY_KEY_CTRL, 0); w1_scene();
        }
    }
    W1.edit = 1; frames(w1_scene, 2);          /* a focused edit box: the table takes no keys */
    gy__c.kfocus = W1B.bid; gy__c.focus = gy__hash("Find", 0); w1_scene();
    {   int c = W1.t.cursor; gy_input_key(GY_KEY_DOWN, 1); w1_scene(); gy_input_key(GY_KEY_DOWN, 0); w1_scene(); CHECK(W1.t.cursor == c, "the table took a key while an edit box had them"); }
    gy__c.focus = 0; W1.edit = 0; w1_scene();
    {   static const int own[1] = { GY_KEYCODE(GY_MOD_CTRL, 'A') };
        int n;
        gy_keys_owned(own, 1); gy__c.kfocus = W1B.bid; w1_scene();
        memset(w1_sel, 0, 100); w1_key(GY_MOD_CTRL, 'A'); n = w1_nsel(100);
        gy_keys_owned(NULL, 0);
        CHECK(n == 0, "an owned Ctrl+A was taken"); }
    tf_off();
    LOG("walk: above, header, », body, below; the body's outline after a Tab; a row click focuses quietly; a press outside ends the focus (click and Tab) and the keys reach the app; an edit box and owned keys win; ");
    return 1;
}

/* --- w1_contrast: colours in three themes ------------------------------------------------------------------- */
/* High Contrast Black's colours, from [Control Panel\Colors] of C:\Windows\Resources\Ease of Access Themes\hcblack.theme */
static DWORD WINAPI w1_hc_black(int i) {
    switch (i) {
    case COLOR_WINDOW: case COLOR_BTNFACE: return RGB(32, 32, 32);
    case COLOR_WINDOWTEXT: return RGB(255, 255, 255);
    case COLOR_GRAYTEXT: return RGB(166, 166, 166);
    case COLOR_HIGHLIGHT: return RGB(142, 227, 240);
    case COLOR_HIGHLIGHTTEXT: return RGB(38, 59, 80);
    case COLOR_INFOBK: return RGB(0, 0, 0);
    }
    return 0;
}
static int w1_contrast_scene(const char *what) {
    const gy_test_text *tx;
    const gy_theme *t;
    int n, i, worst_i = -1;
    double worst = 99;
    w1_reset(100, GY_TABLE_MULTI | GY_TABLE_STRIPES);
    W1.t.sort_col = 1; w1_sel[2] = 1; w1_sel[3] = 1;
    gy_input_mouse(-100, -100); frames(w1_scene, 1);
    gy_input_mouse(W1B.in.x + 20, w1_rowy(5));
    gy__c.kfocus = W1B.bid; gy__c.kvis = 1; W1.t.cursor = 3;
    frames(w1_scene, 2);
    t = gy_theme_get();
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) {
        double c;
        if (tx[i].r.y < W1B.T.y) continue;     /* the line above the table */
        c = contrast(tx[i].fg, gy_test_text_bg(i));
        if (c < worst) { worst = c; worst_i = i; }
    }
    CHECK(worst >= 4.5, "%s: \"%s\" is %.2f : 1", what, worst_i >= 0 ? tx[worst_i].s : "", worst);
    CHECK(contrast(W1B.rowtext, t->select) >= 3 && contrast(W1B.rowtext, t->button_hot) >= 3 && contrast(t->accent, t->panel) >= 3 && contrast(t->accent, t->field) >= 3,
          "%s: an outline is under 3 : 1", what);
    LOG("%s: texts >= %.2f : 1; ", what, worst);
    return 1;
}
static int t_w1_contrast(void) {
    gy__os_t keep = gy__os;
    gy_theme th;
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI | GY_TABLE_STRIPES)) return 0;
    if (!w1_contrast_scene("the default theme")) return 0;
    th = *gy_theme_get();
    gy_theme_set(&g_old_theme);
    if (!w1_contrast_scene("the old theme")) return 0;
    gy_theme_set(&th);
    gy__os.spi = stub_spi; stub_hc_on = 1; gy__os.sys_color = w1_hc_black;
    gy__contrast_check();
    if (!w1_contrast_scene("High Contrast Black")) { stub_hc_on = 0; gy__os = keep; gy__contrast_check(); return 0; }
    CHECK(W1B.rowtext == gy_theme_get()->accent_text, "high contrast: the selected rows' text is not accent_text");
    CHECK(contrast(gy_theme_get()->text, gy_theme_get()->select) < 4.5, "the HC case is not the hard one (text on highlight passes)");
    stub_hc_on = 0; gy__os = keep; gy__contrast_check();
    frames(w1_scene, 1);
    return 1;
}

/* --- w1_tip: the cut-cell tooltip ------------------------------------------------------------------------- */
static int t_w1_tip(void) {
    uint32_t id1;
    gy__ir r;
    tf_on();
    if (!w1_open(480, 400, 1, 100, GY_TABLE_MULTI)) { tf_off(); return 0; }
    W1.cut = 1; frames(w1_scene, 2);
    gy_input_mouse(W1B.x[4] + 10, w1_rowy(1)); w1_scene(); w1_scene();
    id1 = gy__c.tip_id;
    CHECK(id1 && !w1_text_at("note 00000001 with a long tail of words", NULL), "no tip timer on a cut cell, or a tip at once");
    tick(600); w1_scene();
    CHECK(w1_text_at("note 00000001 with a long tail of words", &r), "the tip did not show the whole text");
    gy_input_mouse(W1B.x[4] + 10, w1_rowy(2)); w1_scene();
    CHECK(gy__c.tip_id != id1 && !w1_text_at("note 00000001 with a long tail of words", NULL), "moving to the next cut cell kept the tip");
    tick(600); w1_scene();
    CHECK(w1_text_at("note 00000002 with a long tail of words", NULL), "the second tip did not show");
    gy_input_mouse(W1B.x[0] + 10, w1_rowy(2)); tick(600); w1_scene(); w1_scene();
    CHECK(!gy__c.tip_id, "a cell that fits gave a tip");
    tf_off();
    LOG("a cut cell's tip after 500 ms, its own id per cell, none for a cell that fits; ");
    return 1;
}

/* --- w1_list: gy_list (and its look) ------------------------------------------------------------------------- */
static int t_w1_list(void) {
    int c0;
    if (!w1_compare_runs(1)) return 0;
    gy_shutdown();
    if (!w1_open(640, 400, 1, 100000, 0)) return 0;
    W1.t.cols = NULL; W1.t.ncols = 0; W1.list = 1;
    frames(w1_scene, 1);
    c0 = W1.listcalls; frames(w1_scene, 1);
    CHECK(W1.listcalls - c0 == W1.t.last - W1.t.first + 1, "the callback ran %d times for %d rows", W1.listcalls - c0, W1.t.last - W1.t.first + 1);
    CHECK(!W1B.header && W1B.H.h == 0, "a list drew a header");
    w1_focus_body(); w1_key(0, GY_KEY_DOWN); w1_key(0, GY_KEY_DOWN);
    CHECK(W1.t.cursor == 1, "list keys: cursor %d", W1.t.cursor);
    w1_click(W1B.in.x + 20, w1_rowy(4), 0);
    CHECK(W1.t.cursor == 4, "list click: cursor %d", W1.t.cursor);
    gy_shutdown();
    if (!w1_open(320, 260, 1, 40, 0)) return 0;   /* the look: a plain list */
    W1.t.cols = NULL; W1.t.ncols = 0; W1.list = 1; W1.t.flags = GY_TABLE_STRIPES; W1.t.cursor = 2;
    gy_input_mouse(60, 150); frames(w1_scene, 2);
    return 1;
}

/* --- w1_misuse: refusals ---------------------------------------------------------------------------------- */
static int w1_mis_mode;
static void w1_mis_scene(void) {
    int i, nl, nd, nlay = w1_mis_mode == 9 ? 22 : 21;
    gy_begin();
    gy_text("Files");
    if (w1_mis_mode == 7 || w1_mis_mode == 8) {   /* clips: ncols + 2 free (refused), ncols + 3 (opens) */
        int free = w1_mis_mode == 7 ? 5 + 2 : 5 + 3;
        while (256 - gy__c.nclips > free) (void)gy__clip_push((gy__ir){ 0, 0, 10, 10 });
    }
    if (w1_mis_mode == 9 || w1_mis_mode == 10) for (i = 0; i < nlay; i++) (void)gy__lay_push(GY__L_PANEL, GY__L.area, GY__L.clip);   /* lays: 23 / 22 of 24 in use */
    if (w1_mis_mode == 11 || w1_mis_mode == 12) while (gy__c.id_depth < (w1_mis_mode == 11 ? 31 : 30)) gy_id_push(gy__c.id_depth);
    nl = gy__c.nlay; nd = gy__c.id_depth;
    W1.fb = gy_table_begin("files", &W1.t, 200);
    for (i = W1.t.first; i <= W1.t.last; i++) {
        w1_row(i);
        if (w1_mis_mode == 3 && i == W1.t.first) { gy_table_begin("inner", &W1.t, 50); gy_table_end(); }
        if (w1_mis_mode == 5 && i == W1.t.first) { gy_table_cell(); gy_panel_begin(); gy_text("in a cell"); }
        if (w1_mis_mode == 6 && i == W1.t.first) gy_id_push(77);
    }
    if (w1_mis_mode != 4) gy_table_end();
    if (w1_mis_mode != 4 && (gy__c.nlay != nl || gy__c.id_depth != nd)) W1.fe = -1;   /* the levels after the table */
    if (w1_mis_mode == 9 || w1_mis_mode == 10) gy__c.nlay -= nlay;
    if (w1_mis_mode == 11 || w1_mis_mode == 12) while (gy__c.id_depth > 0) gy_id_pop();
    gy_end();
}
static int t_w1_misuse(void) {
    static const char *const want[13] = { "ncols", "nrows", NULL, "already open", "gy_table_end missing", "a container in a cell", "unbalanced ids",
                                          "too few clips", NULL, "too few layout", NULL, "id stack full", NULL };
    int m;
    for (m = 0; m < 13; m++) {
        if (m == 2) continue;
        if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) return 0;
        if (m == 0) W1.t.ncols = 65;
        if (m == 1) W1.t.nrows = -1;
        if (m == 12) W1.checks = 1;
        w1_mis_mode = m; gy__c.error[0] = 0; W1.fe = 0;
        w1_mis_scene();
        if (want[m]) CHECK(strstr(gy_last_error(), want[m]) != NULL, "case %d: the error is \"%s\", want \"%s\"", m, gy_last_error(), want[m]);
        else CHECK(!gy_last_error()[0] && W1.t.last >= W1.t.first, "case %d opens: error \"%s\", rows %d..%d", m, gy_last_error(), W1.t.first, W1.t.last);
        CHECK(W1.fe != -1, "case %d: nlay or id_depth not put back", m);
        if (m == 12) {                         /* at depth 30 the row ids are still distinct */
            int i, j, dup = 0;
            for (i = 0; i < gy__c.nkf; i++) for (j = i + 1; j < gy__c.nkf; j++) if (gy__c.kf[i] == gy__c.kf[j]) dup = 1;
            CHECK(!dup && gy__c.nkf > 3, "at id depth 30 two cells share an id (%d stops)", gy__c.nkf);
        }
        w1_mis_mode = 0; gy__c.error[0] = 0; W1.t.ncols = 5; W1.t.nrows = 100;
        w1_mis_scene();
        CHECK(!gy_last_error()[0] && W1.t.last >= 0, "case %d: the next frame is not normal (%s)", m, gy_last_error());
        gy_shutdown();
    }
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI)) return 0;
    gy__c.error[0] = 0;
    CHECK(gy_table_row(0) == 0 && strstr(gy_last_error(), "without"), "gy_table_row without begin: \"%s\"", gy_last_error());
    LOG("ncols 65, nrows -1, a table in a cell, a missing end, a container left open, an unpopped id, clips ncols + 2 / + 3, lays 23 / 22, ids 31 / 30: refused or opened, levels put back; ");
    return 1;
}

/* --- the look goldens ------------------------------------------------------------------------------------- */
static int w1_look(int w, int h, float s, int more) {
    if (!open_at(w, h)) return 0;
    gy_scale_set(s);
    w1_reset(1000, GY_TABLE_MULTI | GY_TABLE_STRIPES);
    W1.t.sort_col = 1; W1.t.sort_desc = 1; w1_reverse(1);
    w1_sel[w1_rev[1]] = 1; w1_sel[w1_rev[2]] = 1; W1.t.cursor = 2; W1.t.anchor = 1;
    gy_input_mouse(-100, -100); frames(w1_scene, 2);
    gy__c.kfocus = W1B.bid; gy__c.kvis = 1;
    gy_input_mouse(W1B.in.x + 30, w1_rowy(5)); frames(w1_scene, 2);
    if (more) {
        CHECK(W1B.mw, "no » at %d px", w);
        w1_click_more();
        gy_input_mouse(W1B.list_r.x + 20, W1B.list_r.y + GY__S.radius + GY__S.row_h / 2); frames(w1_scene, 2);
    }
    return 1;
}
static int t_w1_table(void) { return w1_look(640, 400, 1, 0); }
static int t_w1_table_shrunk(void) { return w1_look(380, 400, 1, 0); }
static int t_w1_table_more(void) { return w1_look(380, 400, 1, 1); }
static int t_w1_table_125(void) { return w1_look(800, 500, 1.25f, 0); }

/* --- w_w1_idle (windowed): 0 frames at rest ------------------------------------------------------------------- */
static void w1_post(UINT m, WPARAM wp, int x, int y) { PostMessageW(gy__c.hwnd, m, wp, MAKELPARAM(x, y)); }
static void w1_idle_wait(int ms, int *ran) {
    ULONGLONG t0 = GetTickCount64();
    while (GetTickCount64() - t0 < (ULONGLONG)ms) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); w1_body(); gy_end(); if (ran) (*ran)++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 20, QS_ALLINPUT);
    }
}
static int t_w_w1_idle(void) {
    gy_stats a, b;
    int ran = 0, i;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w1_idle", .w = 640, .h = 400 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    w1_reset(100000, GY_TABLE_MULTI); W1.cut = 1; W1.cols[1].flags |= GY_COLUMN_LOCK; W1.cols[4].w = 60;
    gy__ask(1);
    w_pump_frames(w1_body);
    for (i = 0; i < 6; i++) {                  /* hovers (one over a cut cell), a click, a key, a refused drag, a sideways wheel */
        int x = i == 1 ? W1B.x[4] + 10 : W1B.in.x + 30, y = w1_rowy(i + 1);
        w1_post(WM_MOUSEMOVE, 0, x, y); w_pump_frames(w1_body);
        if (i == 2) { w1_post(WM_LBUTTONDOWN, MK_LBUTTON, x, y); w1_post(WM_LBUTTONUP, 0, x, y); w_pump_frames(w1_body); }
        if (i == 3) { PostMessageW(gy__c.hwnd, WM_KEYDOWN, VK_DOWN, 0); PostMessageW(gy__c.hwnd, WM_KEYUP, VK_DOWN, 0); w_pump_frames(w1_body); }
        if (i == 4) { int gx = W1B.x[1] + W1B.w[1] - 1, gy = W1B.H.y + 5;
            w1_post(WM_MOUSEMOVE, 0, gx, gy); w1_post(WM_LBUTTONDOWN, MK_LBUTTON, gx, gy); w1_post(WM_LBUTTONUP, 0, gx, gy); w_pump_frames(w1_body); }
        if (i == 5) { w1_post(WM_MOUSEHWHEEL, MAKEWPARAM(0, 120), x, y); w_pump_frames(w1_body); }
    }
    w1_post(WM_MOUSEMOVE, 0, W1B.x[4] + 10, w1_rowy(1)); w_pump_frames(w1_body);
    w1_idle_wait(3000, NULL);                  /* past the tip delay and the Locked note */
    a = gy_get_stats();
    w1_idle_wait(5000, &ran);                  /* 5 s, no input: nothing runs (the relaunch limit: 5 s, not 10) */
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents && b.next_wake_ms == 0, "5 s of rest: %d loop frames, %d frames, %d presents, next wake %u",
          ran, b.frames - a.frames, b.presents - a.presents, b.next_wake_ms);
    LOG("100,000 rows: hovers, a cut cell's tip, a click, a key, a refused drag, a sideways wheel; then 5 s: 0 frames, 0 presents; ");
    return 1;
}

/* --- speed's audits get a W1 scene (w1.md 3.8, wave B review 8): a 100,000-row MULTI table, a frozen
   column and a hidden one behind the »; the walk also scrolls, sort-clicks and opens the » ----------- */
static int sdw_rev[100000];
static struct { gy_table t; gy_column cols[6]; int sorts, opens, scrolled; unsigned char sel[100000]; } SDW;
static void sdw_ui(void) {
    int i;
    char b[32];
    gy_begin();
    gy_text("files");
    if (gy_table_begin("sdw", &SDW.t, 0) & GY_TABLE_SORT) { SDW.t.order = SDW.t.sort_desc ? sdw_rev : NULL; SDW.sorts++; }
    if (gy__more_is_open() && gy__c.popup_id == gy__c.tb.mid) SDW.opens++;
    if (SDW.t.first > 0) SDW.scrolled++;
    for (i = SDW.t.first; i <= SDW.t.last; i++) {
        int d = SDW.t.order ? SDW.t.order[i] : i;
        gy_table_row(i);
        snprintf(b, sizeof b, "row %06d", d); gy_table_text("%s", b);
        gy_table_text("%d", d * 7 % 1000);
        gy_table_text("t%02d", d % 100);
        gy_table_text("2026-%02d", d % 12 + 1);
        gy_table_text("note %d, cut when narrow", d);
        gy_table_text("x");
    }
    gy_table_end();
    gy_end();
}
static int sdw_set(void) {
    static const gy_column c[6] = { { "Name", 110, 0, 110, GY_COLUMN_SORT }, { "Size", 70, 0, 70, GY_COLUMN_SORT | GY_COLUMN_RIGHT },
                                    { "Type", 70, 0, 70, GY_COLUMN_SORT | GY_COLUMN_LOCK }, { "Date", 80, 0, 80, 0 }, { "Notes", 120, 0, 120, GY_COLUMN_STRETCH }, { "X", 60, 0, 60, 0 } };
    int i, s0 = SDW.sorts, o0 = SDW.opens, c0 = SDW.scrolled;   /* the counts add up over every walk of an audit */
    memset(&SDW, 0, sizeof SDW);
    SDW.sorts = s0; SDW.opens = o0; SDW.scrolled = c0;
    memcpy(SDW.cols, c, sizeof c);
    for (i = 0; i < 100000; i++) sdw_rev[i] = 99999 - i;
    gy_table_init(&SDW.t, SDW.cols, 6, 100000, GY_TABLE_MULTI | GY_TABLE_STRIPES);
    SDW.t.frozen = 1; SDW.t.sel = SDW.sel;
    if (!open_at(420, 300)) return 0;
    gy_input_mouse(-100, -100); frames(sdw_ui, 3);
    return 1;
}

/* w1_row_ctx_owner: each row's right-click menu is its own. A table row calls gy_context_begin after its cell; a
   right-click on row 3 opens row 3's menu, and on the next frames only row 3's code runs it (the bug: every row's
   menu had the one owner last_id ^ 0xC0E7u, so the first row drawn, row 0, ran the menu opened on row 3) */
static struct { gy_table t; int opened[8], picked; } W1R;
static void w1r_ui(void) {
    static gy_column c[1] = { { "Name", 100, 0, 0, GY_COLUMN_STRETCH } };
    int i;
    gy_begin();
    if (!W1R.t.cols) gy_table_init(&W1R.t, c, 1, 6, 0);
    gy_table_begin("w1r", &W1R.t, 220);
    for (i = W1R.t.first; i <= W1R.t.last; i++) {
        gy_table_row(i);
        gy_table_text("row %d", i);
        if (gy_context_begin()) { W1R.opened[i]++; if (gy_menu_item("Pick")) W1R.picked = 100 + i; gy_context_end(); }
    }
    gy_table_end();
    gy_end();
}
static int t_w1_row_ctx_owner(void) {
    int i, k = -1, n = 0;
    gy_rect r = { 0, 0, 0, 0 };
    const gy_test_text *tx;
    memset(&W1R, 0, sizeof W1R);
    if (!open_at(400, 300)) return 0;
    gy_input_mouse(-100, -100); frames(w1r_ui, 3);
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "row 3")) r = tx[i].r;
    CHECK(r.w > 0, "no row 3 drawn");
    gy_input_mouse((int)(r.x + r.w / 2), (int)(r.y + r.h / 2)); w1r_ui();
    gy_input_button(1, 1); w1r_ui(); gy_input_button(1, 0); w1r_ui();
    gy_input_mouse((int)(r.x + r.w / 2), (int)(r.y + r.h / 2) + 400); frames(w1r_ui, 2);
    memset(W1R.opened, 0, sizeof W1R.opened);
    w1r_ui();
    for (i = n = 0; i < 6; i++) if (W1R.opened[i]) { n++; k = i; }
    LOG("rows that ran the menu: %d %d %d %d %d %d; ", W1R.opened[0], W1R.opened[1], W1R.opened[2], W1R.opened[3], W1R.opened[4], W1R.opened[5]);
    CHECK(n == 1 && k == 3, "a right-click on row 3: %d rows ran its menu, the last is row %d", n, n ? k : -1);
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, "Pick")) r = tx[i].r;
    click_at(w1r_ui, (int)(r.x + r.w / 2), (int)(r.y + r.h / 2));
    CHECK(W1R.picked == 103, "the pick ran as row %d's, want row 3's (103)", W1R.picked);
    return 1;
}
