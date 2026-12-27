/* p1_tests.inc - P1's tests (plans/p1.md 4): items rows, the » menu, docks, N-way splits; under
   GUICY_TILING_FULL strictness, wrap rows and sticky headings. Included into gytest.c. */

static void w_pump_frames(void (*body)(void));

/* the passes a frame asked for, run as gy_frame's loop runs them: how many ran (20 at most) */
static int p1_settle(scene_fn f) {
    int k = 0;
    while (gy__c.passes > 0 && k < 20) { gy__c.passes--; f(); k++; }
    return k;
}
static int p1_open(int w, int h, float s) {
    if (!open_at(w, h)) return 0;
    gy_scale_set(s);
    gy_input_mouse(-100, -100);
    return 1;
}
static int p1_inside(gy__ir a, gy__ir b) { return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h; }
GY__FN int p1_overlap(gy__ir a, gy__ir b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
static int p1_req(gy__ir a, gy__ir b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
GY__FN gy__irow *p1_row(const char *id) {   /* a row's slot, by its id at the top of the id stack */
    uint32_t h = gy__hash(id, 0);
    int i;
    for (i = 0; i < GY__IROWS; i++) if (gy__c.irows[i].seen && gy__c.irows[i].id == h) return &gy__c.irows[i];
    return NULL;
}
static int p1_lw(const char *s) { return gy__text_w(s, gy__label_end(s)); }
static int p1_has_ell(void) {                  /* any recorded text with U+2026 */
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) if (strstr(t[i].s, "\xe2\x80\xa6")) return 1;
    return 0;
}
static int p1_text(const char *s, gy__ir *r) {   /* the first recorded text equal to s */
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) if (!strcmp(t[i].s, s)) { if (r) *r = (gy__ir){ (int)t[i].r.x, (int)t[i].r.y, (int)t[i].r.w, (int)t[i].r.h }; return 1; }
    return 0;
}
GY__FN int p1_layer_of(int i0, int i1) {       /* the layer of the instances i0..i1 (-1: mixed or none) */
    int i, l = -1;
    for (i = i0; i < i1 && i < gy__c.ninst; i++) { int k = (int)(gy__c.inst[i].c >> 24); if (l < 0) l = k; else if (l != k) return -1; }
    return l;
}

/* --- p1_units: each unit sizes as 2.5 says, with P1's rounding ----------------------------------------- */
static gy__ir pu_r[2][5];
static gy_rect pu_lr[2];
static void pu_scene(void) {
    gy_item it[5] = { GY_ITEM(GY_PX, 101), GY_ITEM(GY_PCT, 25), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 2) };
    int row;
    gy_begin();
    for (row = 0; row < 2; row++) {
        if (row) it[0] = GY_ITEM(GY_PX, 102);
        gy_items_begin(row ? "units2" : "units", 5, it, 0);
        gy_button("A"); pu_r[row][0] = gy__c.last; if (!row) pu_lr[0] = gy_last_rect();
        gy_button("B"); pu_r[row][1] = gy__c.last;
        gy_button("Open"); pu_r[row][2] = gy__c.last;
        gy_button("C"); pu_r[row][3] = gy__c.last;
        gy_button("D"); pu_r[row][4] = gy__c.last; if (!row) pu_lr[1] = gy_last_rect();
        gy_items_end();
    }
    gy_end();
}
static int pu_check(float s, int pxv) {
    int W, x0, GG, avail, w[5], fl[5], free, e1, i, x;
    static const char *const lab[5] = { "A", "B", "Open", "C", "D" };
    gy_rect d0, d4;
    frames(pu_scene, 3);
    GG = gy__c.rs.gap; x0 = gy__c.rs.pad; W = gy__c.w - 2 * gy__c.rs.pad; avail = W - 4 * GG;
    for (i = 0; i < 5; i++) fl[i] = p1_lw(lab[i]) + 2 * GG;
    w[0] = gy__maxi(gy__rnd(101 * s), fl[0]);
    w[1] = gy__maxi(gy__rndd(25.0 * avail / 100.0), fl[1]);
    w[2] = fl[2];
    free = avail - w[0] - w[1] - w[2] - fl[3] - fl[4];
    e1 = (int)((2LL * free * 65536 + 3 * 65536) / (2LL * 3 * 65536));
    w[3] = fl[3] + e1; w[4] = fl[4] + free - e1;
    for (x = x0, i = 0; i < 5; i++) {
        gy__ir e = { x, pu_r[0][0].y, w[i], gy__c.rs.row_h };
        CHECK(p1_req(pu_r[0][i], e), "at %.2f cell %d is %d,%d %dx%d, want %d,%d %dx%d", (double)s, i, pu_r[0][i].x, pu_r[0][i].y, pu_r[0][i].w, pu_r[0][i].h, e.x, e.y, e.w, e.h);
        x += w[i] + GG;
    }
    CHECK(pu_r[0][4].x + pu_r[0][4].w == x0 + W, "at %.2f the last cell ends at %d, the row at %d", (double)s, pu_r[0][4].x + pu_r[0][4].w, x0 + W);
    d0 = gy__to_dip(pu_r[0][0]); d4 = gy__to_dip(pu_r[0][4]);
    CHECK(!memcmp(&d0, &pu_lr[0], sizeof d0) && !memcmp(&d4, &pu_lr[1], sizeof d4), "at %.2f gy_last_rect is not the cell's rect", (double)s);
    CHECK(pu_r[1][0].w == pxv, "at %.2f PX 102 is %d px, want %d", (double)s, pu_r[1][0].w, pxv);
    LOG("at %.2f: PX 101 = %d px, PCT 25 = %d, AUTO = %d, stretch 1 and 2 = %d and %d (free %d), PX 102 = %d; ", (double)s, w[0], w[1], w[2], w[3], w[4], free, pu_r[1][0].w);
    return 1;
}
static int t_p1_units(void) {
    if (!p1_open(1020, 150, 1.25f)) return 0;
    if (!pu_check(1.25f, 128)) return 0;       /* gy__rnd(127.5) = 128, where gy_split's (int) would give 127 */
    CHECK(gy__rnd(101 * 1.25f) == 126 && pu_r[0][0].w == 126, "PX 101 at 1.25 is %d px, want 126", pu_r[0][0].w);
    gy_shutdown();
    if (!p1_open(816, 120, 1)) return 0;
    return pu_check(1, 102);
}

/* --- p1_minmax_align: min and max clamp, spare room aligns, a max never cuts a label ------------------- */
static gy__ir pm_r[4][3];
static void pm_scene(void) {
    gy_item it[3] = { GY_ITEM_MM(GY_PX, 30, 60, 0), GY_ITEM_MM(GY_STRETCH, 1, 0, 80), GY_ITEM(GY_PX, 120) };
    gy_item sp[2] = { GY_ITEM_MM(GY_STRETCH, 1, 0, 80), GY_ITEM(GY_PX, 100) };
    int a;
    gy_begin();
    for (a = 0; a < 3; a++) {
        gy_id_push(a);
        gy_items_begin("mm", 3, it, a);
        gy_button("Min"); pm_r[a][0] = gy__c.last;
        gy_button("Max"); pm_r[a][1] = gy__c.last;
        gy_button("Fixed"); pm_r[a][2] = gy__c.last;
        gy_items_end();
        gy_id_pop();
    }
    gy_items_begin("mm_label", 2, sp, GY_ALIGN_RIGHT);
    gy_button("Export settings now"); pm_r[3][0] = gy__c.last;
    gy_button("Next"); pm_r[3][1] = gy__c.last;
    gy_items_end();
    gy_end();
}
static int t_p1_minmax_align(void) {
    int a, GG, W, x0, avail, mx, left, fl, tw;
    gy__ir tr;
    if (!p1_open(616, 180, 1)) return 0;
    frames(pm_scene, 3);
    GG = gy__c.rs.gap; x0 = gy__c.rs.pad; W = gy__c.w - 2 * x0;
    avail = W - 2 * GG; mx = 80;
    left = avail - 60 - mx - 120;
    for (a = 0; a < 3; a++) {
        int off = a == 0 ? 0 : a == 1 ? left / 2 : left;
        CHECK(pm_r[a][0].x == x0 + off && pm_r[a][0].w == 60, "align %d: the min cell is %d+%d, want %d+60", a, pm_r[a][0].x, pm_r[a][0].w, x0 + off);
        CHECK(pm_r[a][1].x == x0 + off + 60 + GG && pm_r[a][1].w == mx, "align %d: the max cell is %d+%d, want %d+%d", a, pm_r[a][1].x, pm_r[a][1].w, x0 + off + 60 + GG, mx);
        CHECK(pm_r[a][2].x == x0 + off + 60 + mx + 2 * GG && pm_r[a][2].w == 120, "align %d: the fixed cell is %d+%d", a, pm_r[a][2].x, pm_r[a][2].w);
    }
    tw = p1_lw("Export settings now"); fl = tw + 2 * GG;
    CHECK(fl > mx, "the label's floor %d px is not over 80 DIPs", fl);
    CHECK(pm_r[3][0].w == fl, "the stretch cell with max 80 holding a wider label is %d px, want its floor %d", pm_r[3][0].w, fl);
    CHECK(pm_r[3][1].w == 100 && pm_r[3][1].x + 100 == x0 + W && pm_r[3][0].x == x0 + W - 100 - GG - fl, "the right-aligned row: %d+%d, %d+%d", pm_r[3][0].x, pm_r[3][0].w, pm_r[3][1].x, pm_r[3][1].w);
    CHECK(p1_text("Export settings now", &tr) && p1_inside((gy__ir){ tr.x, pm_r[3][0].y, tr.w, 1 }, pm_r[3][0]), "the long label is not inside its cell");
    CHECK(!p1_has_ell(), "a label got an ellipsis");
    LOG("min 30->60, max 80, spare %d px left / split / right; a stretch cell with max 80 holds a %d px label at %d px; ", left, tw, pm_r[3][0].w);
    return 1;
}

/* --- p1_sweep: the toolbar over 30 widths, down and up ------------------------------------------------- */
#define SW_NA 12
#define SW_NB 5
static const char *const swA_lab[SW_NA] = { "New", "Open", "Save", "Export", "Print", "Settings", NULL, "Undo", "Redo", "Help", "Cut", "Paste" };
static gy_item sw_A(int k) {
    static const int fold[SW_NA] = { 0, 1, 2, 0, 3, 0, 0, 4, 5, 6, 2, 0 };
    if (k == 3) return GY_ITEM(GY_PX, 20);
    if (k == 5) return GY_ITEM(GY_PCT, 10);
    if (k == 6) return GY_ITEM(GY_STRETCH, 1);
    return GY_ITEM_FOLD(GY_AUTO, 0, fold[k]);
}
static gy_item sw_B(int k) {
    if (k == 1) return GY_ITEM(GY_PX, 20);
    if (k == 2) return GY_ITEM_MM(GY_AUTO, 0, 0, 120);   /* max 8 em */
    return GY_ITEM_FOLD(GY_AUTO, 0, k == 3 ? 1 : k == 4 ? 2 : 0);
}
static struct {
    gy__ir a[SW_NA], b[SW_NB], more_a, more_b, edit_field, num_field;
    uint32_t fa, fb;
    int over_a, over_b, err_a, err_b;
    char name[16]; float zoom;
} P1W;
static void sw_body(void) {
    gy_item ia[SW_NA], ib[SW_NB];
    int k, n0;
    for (k = 0; k < SW_NA; k++) ia[k] = sw_A(k);
    for (k = 0; k < SW_NB; k++) ib[k] = sw_B(k);
    P1W.fa = P1W.fb = 0;
    gy_items_begin("tbA", SW_NA, ia, 0);
    P1W.more_a = gy__c.ir_row->more;
    for (k = 0; k < SW_NA; k++) {
        if (swA_lab[k]) gy_button(swA_lab[k]); else gy_spacer();
        P1W.a[k] = gy__c.last; P1W.fa |= (uint32_t)gy_item_folded() << k;
    }
    gy_items_end();
    P1W.over_a = gy_items_over();
    if (strstr(gy_last_error(), "tbA: too narrow")) P1W.err_a = 1;
    gy_items_begin("tbB", SW_NB, ib, GY_ALIGN_RIGHT);
    P1W.more_b = gy__c.ir_row->more;
    gy_button("Find"); P1W.b[0] = gy__c.last;
    n0 = gy__c.ninst; gy_edit("Name", P1W.name, sizeof P1W.name); P1W.b[1] = gy__c.last;
    for (k = n0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && (gy__c.inst[k].col0 == gy_theme_get()->field || gy__c.inst[k].col0 == gy_theme_get()->field_hot))
        P1W.edit_field = (gy__ir){ gy__c.inst[k].x0, gy__c.inst[k].y0, gy__c.inst[k].x1 - gy__c.inst[k].x0, gy__c.inst[k].y1 - gy__c.inst[k].y0 };
    n0 = gy__c.ninst; gy_number("Zoom factor", &P1W.zoom, 0.1f, 0, 10); P1W.b[2] = gy__c.last;
    for (k = n0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && (gy__c.inst[k].col0 == gy_theme_get()->field || gy__c.inst[k].col0 == gy_theme_get()->field_hot))
        P1W.num_field = (gy__ir){ gy__c.inst[k].x0, gy__c.inst[k].y0, gy__c.inst[k].x1 - gy__c.inst[k].x0, gy__c.inst[k].y1 - gy__c.inst[k].y0 };
    gy_button("Go"); P1W.b[3] = gy__c.last;
    gy_button("Stop"); P1W.b[4] = gy__c.last;
    for (k = 0; k < SW_NB; k++) P1W.fb |= (uint32_t)(P1W.b[k].w == 0) << k;
    gy_items_end();
    P1W.over_b = gy_items_over();
    if (strstr(gy_last_error(), "tbB: too narrow")) P1W.err_b = 1;
}
static void sw_scene(void) { gy_begin(); sw_body(); gy_end(); }
/* the test's own model: the fold-0 cells at their floors with every fold cell folded: what they need
   beyond W (px, <= 0: they fit), as 2.5 steps 1-3 say */
static int sw_need(int which, int W) {
    int GG = gy__c.rs.gap, M = gy__c.rs.row_h, n = which ? SW_NB : SW_NA, nv = 0, k, avail, sum = 0;
    for (k = 0; k < n; k++) if ((which ? sw_B(k) : sw_A(k)).fold == 0) nv++;
    avail = W - GG * (nv - 1) - M - GG;
    for (k = 0; k < n; k++) {
        gy_item t = which ? sw_B(k) : sw_A(k);
        int b, fl;
        if (t.fold) continue;
        if (!which) {
            fl = swA_lab[k] ? p1_lw(swA_lab[k]) + 2 * GG : 0;
            b = t.unit == GY_PX ? 20 : t.unit == GY_PCT ? gy__rndd(10.0 * avail / 100.0) : t.unit == GY_STRETCH ? 0 : fl;
        } else if (k == 0) fl = b = p1_lw("Find") + 2 * GG;
        else if (k == 1) { fl = p1_lw("Name") + GG + gy__px(4); b = 20; }
        else { int lg = p1_lw("Zoom factor") + GG; fl = lg + gy__maxi(gy__px(4), 2 * gy__c.rs.button_w + gy__px(1)); b = gy__mini(lg + gy__px(8), 120); }
        sum += gy__maxi(b, fl);
    }
    return sum - avail;
}
static int sw_fit(int which) { int W; for (W = 1; W < 3000 && sw_need(which, W) > 0; W++) {} return W; }
static int sw_check_row(int which, int W, int *fits_fold) {
    int n = which ? SW_NB : SW_NA, GG = gy__c.rs.gap, x0 = gy__c.rs.pad, k, j, nf = 0, last = -1, over = which ? P1W.over_b : P1W.over_a, need = sw_need(which, W);
    gy__ir *c = which ? P1W.b : P1W.a, more = which ? P1W.more_b : P1W.more_a;
    uint32_t fm = 0, folded = which ? P1W.fb : P1W.fa;
    for (k = 0; k < n; k++) if ((which ? sw_B(k) : sw_A(k)).fold) fm |= 1u << k;
    for (k = 0; k < n; k++) {                  /* visible cells: in order, one gap apart */
        if (folded >> k & 1) { nf++; CHECK(c[k].w == 0, "row %d at %d: folded cell %d has a %d px rect", which, W, k, c[k].w); continue; }
        if (last >= 0) CHECK(c[k].x == c[last].x + c[last].w + GG, "row %d at %d: cells %d and %d are %d px apart", which, W, last, k, c[k].x - c[last].x - c[last].w);
        last = k;
    }
    {   /* the folded set: the first nf of the order highest priority first, ties right to left */
        int ord[SW_NA], no = 0, f, i2;
        uint32_t want = 0;
        for (f = 255; f > 0; f--) for (k = n - 1; k >= 0; k--) if ((which ? sw_B(k) : sw_A(k)).fold == f) ord[no++] = k;
        for (i2 = 0; i2 < nf && i2 < no; i2++) want |= 1u << ord[i2];
        CHECK(folded == want, "row %d at %d: folded %x, the priorities say %x", which, W, folded, want);
        (void)j;
    }
    if (over == 0) {
        CHECK(need <= 0 || nf < 0, "row %d at %d: over 0 but the model needs %d px", which, W, need);
        for (k = 0; k < n; k++) if (!(folded >> k & 1)) CHECK(c[k].x >= x0 && c[k].x + c[k].w <= x0 + W, "row %d at %d: cell %d leaves the row", which, W, k);
        if (nf) CHECK(more.x + more.w == x0 + W && c[last].x + c[last].w <= more.x - GG, "row %d at %d: the » is at %d+%d", which, W, more.x, more.w);
        else CHECK(c[last].x + c[last].w == x0 + W, "row %d at %d: the last cell ends at %d, the row at %d", which, W, c[last].x + c[last].w, x0 + W);
        if (nf && fits_fold) (*fits_fold)++;
    } else {
        CHECK(folded == fm, "row %d at %d: over %d but not every fold cell folded (%x of %x)", which, W, over, folded, fm);
        CHECK(over == need, "row %d at %d: over %d DIPs, the model's deficit %d", which, W, over, need);
        for (k = 0, j = x0; k < n; k++) if (!(folded >> k & 1)) { CHECK(c[k].x == j, "row %d at %d: cell %d at %d, want %d", which, W, k, c[k].x, j); j += c[k].w + GG; }
        CHECK(which ? P1W.err_b : P1W.err_a, "row %d at %d: too narrow and no error names the row", which, W);
    }
    if (!which) {
        CHECK(c[3].w >= p1_lw("Export") + 2 * GG && c[5].w >= p1_lw("Settings") + 2 * GG, "at %d the PX 20 or PCT cell is under its label", W);
    } else {
        int lg = p1_lw("Zoom factor") + GG;
        CHECK(c[1].w == p1_lw("Name") + GG + gy__px(4), "at %d the edit's cell is %d, want its floor %d", W, c[1].w, p1_lw("Name") + GG + gy__px(4));
        CHECK(c[2].w >= lg + gy__maxi(gy__px(4), 2 * gy__c.rs.button_w + gy__px(1)), "at %d the number's cell %d is under its floor", W, c[2].w);
        CHECK(P1W.edit_field.w >= gy__px(4) && P1W.num_field.w >= gy__px(4), "at %d a field is %d / %d px, under 4 em", W, P1W.edit_field.w, P1W.num_field.w);
        CHECK(P1W.edit_field.x >= c[1].x + p1_lw("Name") && P1W.num_field.x >= c[2].x + p1_lw("Zoom factor"), "at %d a field starts inside its label", W);
    }
    {   /* every text lies in a visible cell; no ellipsis */
        const gy_test_text *t;
        int nt = gy_test_texts(&t), i, in;
        for (i = 0; i < nt; i++) {
            gy__ir tr = { (int)t[i].r.x, 0, (int)t[i].r.w, 0 };
            for (in = 0, k = 0; k < SW_NA && !in; k++) if (P1W.a[k].w && tr.x >= P1W.a[k].x && tr.x + tr.w <= P1W.a[k].x + P1W.a[k].w && (int)t[i].r.y >= P1W.a[k].y && (int)t[i].r.y < P1W.a[k].y + P1W.a[k].h) in = 1;
            for (k = 0; k < SW_NB && !in; k++) if (P1W.b[k].w && tr.x >= P1W.b[k].x && tr.x + tr.w <= P1W.b[k].x + P1W.b[k].w && (int)t[i].r.y >= P1W.b[k].y && (int)t[i].r.y < P1W.b[k].y + P1W.b[k].h) in = 1;
            CHECK(in, "at %d the text \"%s\" at %d+%d is in no visible cell", W, t[i].s, tr.x, tr.w);
        }
        CHECK(!p1_has_ell(), "at %d a label got an ellipsis", W);
    }
    return 1;
}
static int t_p1_sweep(void) {
    uint32_t down_a[30], down_b[30];
    int i, pass, ws[30], fitA, fitB, fits_fold = 0, prev = -1, fit0 = 0;
    if (!p1_open(1216, 200, 1)) return 0;
    memset(&P1W, 0, sizeof P1W); P1W.zoom = 1;
    frames(sw_scene, 2);
    fitA = sw_fit(0); fitB = sw_fit(1);
    for (i = 0; i < 30; i++) ws[i] = 120 + i * 1080 / 29;
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < 30; i++) {
            int k = pass ? i : 29 - i, W = ws[k], nfa = 0, j;
            P1W.err_a = P1W.err_b = pass && !i;   /* the same width twice in a row: the error is not set again (once per change of W) */
            gy_offscreen(W + 2 * gy__c.rs.pad, 200);
            sw_scene(); p1_settle(sw_scene); sw_scene();
            if (!sw_check_row(0, W, pass ? NULL : &fits_fold) || !sw_check_row(1, W, NULL)) return 0;
            for (j = 0; j < SW_NA; j++) nfa += P1W.fa >> j & 1;
            if (!pass) {
                down_a[k] = P1W.fa; down_b[k] = P1W.fb;
                CHECK(prev < 0 || nfa >= prev, "the folded count rose from %d to %d as the row narrowed to %d", prev, nfa, W);
                prev = nfa;
                if (!P1W.over_a) fit0++;
            } else CHECK(down_a[k] == P1W.fa && down_b[k] == P1W.fb, "at %d the up sweep folds %x/%x, the down sweep %x/%x", W, P1W.fa, P1W.fb, down_a[k], down_b[k]);
            if (k == 29) CHECK(P1W.fa == 0, "the widest width folds %x", P1W.fa);
            if (k == 0) CHECK(P1W.fa == 0x796, "the narrowest width folds %x, want every fold cell (796)", P1W.fa);
        }
    LOG("Wfit %d (toolbar) and %d (fields); %d of 30 widths fit, %d of them with a fold; ", fitA, fitB, fit0, fits_fold);
    CHECK(fits_fold >= 4, "only %d fitting widths fold a cell (need 4)", fits_fold);
    return 1;
}
static int sw_picture(int which) {
    int fit, W;
    if (!p1_open(1216, 120, 1)) return 0;
    memset(&P1W, 0, sizeof P1W); P1W.zoom = 1;
    frames(sw_scene, 2);
    fit = gy__maxi(sw_fit(0), sw_fit(1));
    W = which == 0 ? fit : which == 1 ? (fit + 1200) / 2 : 1200;
    gy_offscreen(W + 2 * gy__c.rs.pad, 120);
    frames(sw_scene, 3);
    CHECK(P1W.over_a == 0 && P1W.over_b == 0, "the picture's row at %d is too narrow", W);
    LOG("toolbar at %d DIPs, folded %x / %x; ", W, P1W.fa, P1W.fb);
    return 1;
}
static int t_p1_toolbar_narrow(void) { return sw_picture(0); }
static int t_p1_toolbar_mid(void) { return sw_picture(1); }
static int t_p1_toolbar_wide(void) { return sw_picture(2); }

/* --- p1_fold_hidden: a hidden folded cell leaves nothing behind -------------------------------------- */
static struct {
    int mode, f5, grid, keys_r;
    float size, level, zoom;
    char name[16], other[16];
    gy__ir cell[6];
    uint32_t fold;
} P1H;
static void fh_counts_scene(void) {            /* mode 0: the widgets; mode 1: in their place an empty text */
    gy_item it[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 300, 0, 0, 1, 0, 0), GY_ITEM_ALL(GY_PX, 300, 0, 0, 2, 0, 0),
                      GY_ITEM_ALL(GY_PX, 300, 0, 0, 3, 0, 0), GY_ITEM_ALL(GY_PX, 300, 0, 0, 4, 0, 0) };
    gy_begin();
    gy_items_begin("fh", 5, it, 0);
    gy_button("Keep");
    if (P1H.mode == 0) {
        if (gy_button_key("Export", GY_KEY_F1 + 4)) P1H.f5++;
        gy_check("Grid", &P1H.grid);
        gy_slider("Size", &P1H.size, 0, 10);
        gy_edit("Name", P1H.name, sizeof P1H.name);
    } else { gy_text("%s", ""); gy_text("%s", ""); gy_text("%s", ""); gy_text("%s", ""); }
    gy_items_end();
    gy_end();
}
static void fh_scene(void) {                   /* a width-driven row: the edit, the slider and the number fold when narrow */
    gy_item it[4] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2), GY_ITEM_FOLD(GY_AUTO, 0, 3) };
    gy_begin();
    gy_items_begin("fw", 4, it, 0);
    gy_button("Keep"); P1H.cell[0] = gy__c.last;
    gy_edit("Name", P1H.name, sizeof P1H.name); P1H.cell[1] = gy__c.last;
    gy_slider("Size", &P1H.size, 0, 10); P1H.cell[2] = gy__c.last;
    gy_number("Zoom", &P1H.zoom, 1, 0, 100); P1H.cell[3] = gy__c.last;
    gy_items_end();
    P1H.keys_r = gy_key_pressed(GY_KEY_RIGHT) || gy_key_pressed(GY_KEY_LEFT);
    gy_edit("Other", P1H.other, sizeof P1H.other);
    gy_end();
}
static void fh_drag_scene(void) {              /* the slider's value shown in the next cell: dragging it widens that cell */
    gy_item it[2] = { GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM(GY_AUTO, 0) };
    gy_begin();
    gy_items_begin("fd", 2, it, 0);
    gy_slider("Level", &P1H.level, 0, 1000000); P1H.cell[0] = gy__c.last; P1H.fold = (uint32_t)gy_item_folded();
    gy_text("%d", (int)P1H.level);
    gy_items_end();
    gy_end();
}
static void fh_width(int W) { gy_offscreen(W + 2 * gy__c.rs.pad, 200); fh_scene(); p1_settle(fh_scene); fh_scene(); }
static int t_p1_fold_hidden(void) {
    int n_inst[2], n_text[2], n_kf[2], m, i;
    const gy_test_text *tx;
    char keep[16];
    float sv, zv;
    if (!p1_open(216, 120, 1)) return 0;
    memset(&P1H, 0, sizeof P1H);
    for (m = 0; m < 2; m++) {                  /* the counts: the folded widgets against empty texts in their cells */
        P1H.mode = m;
        frames(fh_counts_scene, 3);
        n_inst[m] = gy__c.ninst; n_text[m] = gy_test_texts(&tx); n_kf[m] = gy__c.nkf;
    }
    CHECK(n_inst[0] == n_inst[1] && n_text[0] == n_text[1] && n_kf[0] == n_kf[1], "hidden widgets left %d/%d/%d instances/texts/kf, the empty row %d/%d/%d",
          n_inst[0], n_text[0], n_kf[0], n_inst[1], n_text[1], n_kf[1]);
    P1H.mode = 0;
    key(fh_counts_scene, 0, GY_KEY_F1 + 4);
    CHECK(P1H.f5 == 1, "F5 on the folded Export fired %d times (want 1: a shortcut works hidden)", P1H.f5);
    LOG("4 hidden widgets: %d instances, %d texts, %d in the walk, as the empty row; F5 still fires; ", n_inst[0], n_text[0], n_kf[0]);
    /* the focus case: typed into while shown, then folded */
    gy_shutdown();
    if (!p1_open(616, 200, 1)) return 0;
    memset(&P1H, 0, sizeof P1H); P1H.zoom = 5;
    fh_width(600);
    CHECK(P1H.cell[1].w > 0, "the edit is folded at 600");
    click_at(fh_scene, P1H.cell[1].x + P1H.cell[1].w - 10, P1H.cell[1].y + 10);
    type(fh_scene, "xy"); fh_scene();
    CHECK(!strcmp(P1H.name, "xy") && gy__c.focus, "typing into the shown edit gave [%s]", P1H.name);
    gy_offscreen(80 + 16, 200); fh_scene();
    CHECK(P1H.cell[1].w == 0 && gy__c.focus == 0, "folded: the edit's cell %d px, focus %x (want 0)", P1H.cell[1].w, gy__c.focus);
    memcpy(keep, P1H.name, sizeof keep);
    type(fh_scene, "abc"); fh_scene();
    CHECK(!memcmp(keep, P1H.name, sizeof keep) && P1H.other[0] == 0 && gy__c.focus == 0, "typed while folded: [%s], other [%s]", P1H.name, P1H.other);
    /* the arrow case: the slider and the number Tabbed to, then folded */
    fh_width(600);
    gy__c.kfocus = 0; gy__c.kvis = 0; gy__c.focus = 0;
    key(fh_scene, 0, GY_KEY_TAB); key(fh_scene, 0, GY_KEY_TAB); key(fh_scene, 0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == gy__hash("Size", 0) && gy__c.kvis, "three Tabs did not reach the slider");
    gy_offscreen(80 + 16, 200); fh_scene(); fh_scene();
    CHECK(P1H.cell[2].w == 0 && P1H.cell[3].w == 0, "the slider and number did not fold at 80");
    sv = P1H.size; zv = P1H.zoom;
    for (i = 0; i < 3; i++) key(fh_scene, 0, GY_KEY_LEFT);
    for (i = 0; i < 5; i++) { gy_input_key(GY_KEY_RIGHT, 1); fh_scene(); CHECK(P1H.keys_r, "a Right key was taken by the hidden slider"); gy_input_key(GY_KEY_RIGHT, 0); fh_scene(); }
    CHECK(!memcmp(&sv, &P1H.size, sizeof sv) && !memcmp(&zv, &P1H.zoom, sizeof zv), "hidden: the slider went %.2f -> %.2f, the number %.2f -> %.2f", (double)sv, (double)P1H.size, (double)zv, (double)P1H.zoom);
    fh_width(600);
    CHECK(gy__c.kfocus == gy__hash("Size", 0), "unfolded, the keyboard focus is not on the slider any more");
    key(fh_scene, 0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == gy__hash("Zoom", 0), "a Tab from the slider did not reach the number");
    gy_offscreen(80 + 16, 200); fh_scene(); fh_scene();
    for (i = 0; i < 3; i++) key(fh_scene, 0, GY_KEY_RIGHT);
    CHECK(!memcmp(&zv, &P1H.zoom, sizeof zv), "hidden: the number went %.2f -> %.2f on Right", (double)zv, (double)P1H.zoom);
    /* the typing case: typing a value into the number, then folded: the value is taken (as a click elsewhere) */
    for (m = 0; m < 2; m++) {
        fh_width(600);
        key(fh_scene, 0, GY_KEY_ENTER);
        CHECK(gy__state(gy__hash("Zoom", 0))->i0 == 1, "Enter did not start typing into the number");
        type(fh_scene, m ? ".." : "42");
        zv = P1H.zoom;
        gy_offscreen(80 + 16, 200); fh_scene();
        CHECK(gy__state(gy__hash("Zoom", 0))->i0 == 0, "folded while typing: still typing");
        if (!m) CHECK(P1H.zoom == 42, "folded while typing 42: the value is %.2f", (double)P1H.zoom);
        else CHECK(!memcmp(&zv, &P1H.zoom, sizeof zv), "folded while typing ..: the value went %.2f -> %.2f", (double)zv, (double)P1H.zoom);
        fh_scene();
    }
    /* the drag case: dragging the slider widens its neighbour until the slider folds */
    gy_shutdown();
    if (!p1_open(216, 120, 1)) return 0;
    memset(&P1H, 0, sizeof P1H);
    frames(fh_drag_scene, 3);
    CHECK(!P1H.fold, "the slider is folded before the drag");
    gy_input_mouse(P1H.cell[0].x + 2, P1H.cell[0].y + P1H.cell[0].h - 6); fh_drag_scene();
    gy_input_button(0, 1); fh_drag_scene();
    CHECK(gy__c.active == gy__hash("Level", 0), "the press did not take the slider");
    gy_input_mouse(P1H.cell[0].x + P1H.cell[0].w + 40, P1H.cell[0].y + 10); fh_drag_scene();
    for (i = 0; i < 4 && !P1H.fold; i++) fh_drag_scene();
    CHECK(P1H.fold, "the slider did not fold as its value text widened (value %.0f)", (double)P1H.level);
    CHECK(gy__c.active == 0, "folded while dragged: active is %x", gy__c.active);
    sv = P1H.level;
    for (i = 0; i < 4; i++) { gy_input_mouse(20 + i * 7, 30); fh_drag_scene(); }
    CHECK(!memcmp(&sv, &P1H.level, sizeof sv), "moves with the button held changed the hidden slider: %.0f -> %.0f", (double)sv, (double)P1H.level);
    gy_input_button(0, 0); fh_drag_scene();
    LOG("focus dropped, keys not taken, typing taken, the drag ends at the fold; ");
    return 1;
}

/* --- p1_fold_menu: folded widgets work in the » menu ---------------------------------------------------- */
static struct {
    int grid, save, close, combo, draw_ctx, popup_used, n0, n1;
    float size;
    gy__ir save_r, grid_r, size_r, close_r, file_r, ctx_r;
    gy__irow *r;
} P1M;
static void fm_scene(void) {
    gy_item it[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 1, 0, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 2, 0, 0),
                      GY_ITEM_ALL(GY_PX, 400, 0, 0, 3, 0, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 4, 0, 0) };
    gy_begin();
    gy_items_begin("fm", 5, it, 0); P1M.r = gy__c.ir_row;
    gy_button("File"); P1M.file_r = gy__c.last;
    P1M.n0 = gy__c.ninst; if (gy_button("Save")) P1M.save++; P1M.save_r = gy__c.last; P1M.n1 = gy__c.ninst;
    gy_check("Grid", &P1M.grid); P1M.grid_r = gy__c.last;
    gy_slider("Size", &P1M.size, 0, 10); P1M.size_r = gy__c.last;
    if (gy_button("Close")) P1M.close++;
    P1M.close_r = gy__c.last;
    gy_items_end();
    gy_text("under the menu");
    gy_combo("Mode", &P1M.combo, "One\0Two\0");
    gy_button("Ctx"); P1M.ctx_r = gy__c.last;
    if (P1M.draw_ctx && gy_context_begin()) { gy_menu_item("Cut"); gy_context_end(); }
    gy_end();
    P1M.popup_used = gy__c.popup_used;
}
static void fm_click(gy__ir r) { click_at(fm_scene, r.x + r.w / 2, r.y + r.h / 2); gy_input_mouse(-100, -100); fm_scene(); }
static int fm_open(void) { if (!P1M.r->fold_open) fm_click(P1M.r->more); return P1M.r->fold_open; }
static int t_p1_fold_menu(void) {
    const gy_test_text *tx;
    int n, i, k, prev_y = -1, found = 0, box = 0;
    static const char *const want[4] = { "Save", "Grid", "Size", "Close" };
    if (!p1_open(320, 260, 1)) return 0;
    memset(&P1M, 0, sizeof P1M);
    frames(fm_scene, 3);
    CHECK(P1M.r && P1M.r->folded == 0x1E && !P1M.r->fold_open, "the row did not fold its 4 cells (%x)", P1M.r ? P1M.r->folded : 0);
    CHECK(fm_open(), "a click on the more button did not open the menu");
    n = gy_test_texts(&tx);
    for (k = 0; k < 4; k++)
        for (i = 0; i < n; i++) if (!strcmp(tx[i].s, want[k])) {
            CHECK((gy__c.inst[tx[i].inst].c >> 24) == GY__LAY_POP, "%s in the menu is not on the popup layer", want[k]);
            CHECK((int)tx[i].r.y > prev_y, "%s is not below the row before it", want[k]);
            prev_y = (int)tx[i].r.y; found++; break;
        }
    CHECK(found == 4, "the menu lists %d of the 4 folded labels", found);
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && in->col0 == gy_theme_get()->tip && in->x0 == P1M.r->menu.x && in->y0 == P1M.r->menu.y) box = in->y1 - in->y0;
    }
    CHECK(box == 4 * gy__c.rs.row_h + 3 * gy__c.rs.gap + 2 * gy__c.rs.radius, "the menu box is %d px tall, want %d", box, 4 * gy__c.rs.row_h + 3 * gy__c.rs.gap + 2 * gy__c.rs.radius);
    CHECK(P1M.close_r.y + P1M.close_r.h == P1M.r->menu.y + P1M.r->menu.h - gy__c.rs.radius, "the last row ends at %d, the box's inner bottom at %d", P1M.close_r.y + P1M.close_r.h, P1M.r->menu.y + P1M.r->menu.h - gy__c.rs.radius);
    for (i = P1M.n0; i < P1M.n1; i++) CHECK(!(gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col1 && gy__c.inst[i].border > 0 && gy__c.inst[i].col0 != gy_theme_get()->tip && gy__c.inst[i].col0 != gy_theme_get()->shadow), "the menu's Save button has a border (not the flat menu look)");
    CHECK(P1M.popup_used == 0, "a frame with only the more menu open says a popup was drawn");
    LOG("menu: 4 rows in row order on layer 1, box %d px, flat buttons; ", box);
    fm_click(P1M.save_r);
    CHECK(P1M.save == 1 && !P1M.r->fold_open, "Save in the menu: %d clicks, menu open %d", P1M.save, P1M.r->fold_open);
    CHECK(fm_open(), "the menu did not open again");
    fm_click(P1M.grid_r);
    CHECK(P1M.grid == 1 && P1M.r->fold_open, "the folded check: %d, menu open %d (want 1, 1)", P1M.grid, P1M.r->fold_open);
    {   float s0 = P1M.size;
        gy_input_mouse(P1M.size_r.x + 4, P1M.size_r.y + P1M.size_r.h - 6); fm_scene();
        gy_input_button(0, 1); fm_scene();
        gy_input_mouse(P1M.size_r.x + P1M.size_r.w - 4, P1M.size_r.y + P1M.size_r.h - 6); fm_scene(); fm_scene();
        gy_input_button(0, 0); fm_scene();
        CHECK(P1M.size > s0 + 5 && P1M.r->fold_open, "the folded slider did not drag in the menu (%.2f -> %.2f)", (double)s0, (double)P1M.size);
    }
    click_at(fm_scene, 300, 240); fm_scene();
    CHECK(!P1M.r->fold_open, "a click outside did not close the menu");
    CHECK(fm_open(), "the menu did not open again");
    key(fm_scene, 0, GY_KEY_ESC);
    CHECK(!P1M.r->fold_open, "Esc did not close the menu");
    CHECK(fm_open(), "the menu did not open again");
    gy__c.kfocus = gy__hash("Mode", 0); gy__c.kvis = 1;
    key(fm_scene, 0, GY_KEY_SPACE); fm_scene();
    CHECK(gy__c.popup_id == gy__hash("Mode", 0) && !P1M.r->fold_open, "a combo opened by key: popup %x, menu open %d", gy__c.popup_id, P1M.r->fold_open);
    key(fm_scene, 0, GY_KEY_ESC); gy__c.kvis = 0; gy__c.kfocus = 0;
    /* a context menu nobody draws any more is gone, and stays gone */
    P1M.draw_ctx = 1;
    gy_input_mouse(P1M.ctx_r.x + 5, P1M.ctx_r.y + 5); fm_scene();
    gy_input_button(1, 1); fm_scene(); gy_input_button(1, 0); fm_scene();
    CHECK(gy__c.popup_id == (gy__hash("Ctx", 0) ^ 0xC0E7u), "the right-click did not open the context menu (%x)", gy__c.popup_id);
    P1M.draw_ctx = 0; gy_input_mouse(-100, -100); fm_scene();
    CHECK(gy__c.popup_id == 0, "a context menu nobody drew is still open");
    P1M.draw_ctx = 1; fm_scene(); fm_scene();
    CHECK(gy__c.popup_id == 0, "drawing the context menu again reopened it");
    P1M.draw_ctx = 0;
    CHECK(fm_open(), "the menu did not open for the picture");
    gy_input_mouse(P1M.save_r.x + 5, P1M.save_r.y + 5); fm_scene(); fm_scene();
    return 1;
}

/* --- p1_fold_refuse: combos and menus can't open in a foldable cell ------------------------------------ */
static struct {
    int sel1, sel2, ctx_ret, mode, inner, open_after, ir_after, layer_after, items_layer, n_pop;
    gy__ir cell[4], item[2], pop_area, kind_r, kind2_r, x_r;
    char err[256];
} P1R;
static void fr_scene(void) {
    gy_item it[3] = { GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1) };
    gy_begin();
    gy_items_begin("frc", 3, it, 0);
    gy_combo("Kind", &P1R.sel1, "One\0Two\0Three\0"); P1R.kind_r = gy__c.last;
    gy_combo("Kind2", &P1R.sel2, "One\0Two\0Three\0"); P1R.kind2_r = gy__c.last;
    gy_button("X"); P1R.x_r = gy__c.last;
    P1R.ctx_ret = gy_context_begin();
    if (P1R.ctx_ret) gy_context_end();
    gy_items_end();
    gy_end();
}
static void frm_scene(void) {                  /* mode 0: a context menu after cell 0; 1: a popup; 2: a row opened inside a context menu */
    gy_item it[4] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1) };
    gy_begin();
    if (P1R.mode == 2) {
        gy_button("Outer"); P1R.cell[0] = gy__c.last;
        if (gy_context_begin()) {
            gy_items_begin("inner", 2, it, 0);
            gy_button("q");
            gy_context_end();
            P1R.ir_after = gy__c.ir_open; memcpy(P1R.err, gy_last_error(), sizeof P1R.err - 1);
        }
        gy_end();
        return;
    }
    gy_items_begin("frm", 4, it, 0);
    gy_button("File"); P1R.cell[0] = gy__c.last;
    if (P1R.mode == 0 && gy_context_begin()) {
        int n0 = gy__c.ninst;
        P1R.pop_area = GY__L.area;
        gy_menu_item("Cut"); P1R.item[0] = gy__c.last;
        gy_menu_item("Paste"); P1R.item[1] = gy__c.last;
        P1R.items_layer = p1_layer_of(n0, gy__c.ninst);
        gy_context_end();
        P1R.ir_after = gy__c.ir_open; P1R.n_pop++;
    }
    if (P1R.mode == 1 && gy_popup_begin("frp", (gy_rect){ 100, 120, 160, 90 })) {
        int n0 = gy__c.ninst;
        P1R.pop_area = GY__L.area;
        gy_select("Cut", 0); P1R.item[0] = gy__c.last;
        gy_select("Paste", 0); P1R.item[1] = gy__c.last;
        P1R.items_layer = p1_layer_of(n0, gy__c.ninst);
        gy_popup_end();
        P1R.ir_after = gy__c.ir_open; P1R.n_pop++;
    }
    {   int n0 = gy__c.ninst;
        gy_button("One"); P1R.cell[1] = gy__c.last;
        P1R.layer_after = p1_layer_of(n0, gy__c.ninst);
    }
    gy_button("Two"); P1R.cell[2] = gy__c.last;
    gy_button("Three"); P1R.cell[3] = gy__c.last;
    gy_items_end();
    gy_end();
}
static int t_p1_fold_refuse(void) {
    gy__ir closed[4];
    int m;
    if (!p1_open(616, 300, 1)) return 0;
    memset(&P1R, 0, sizeof P1R);
    frames(fr_scene, 3);
    gy__c.error[0] = 0;
    click_at(fr_scene, P1R.kind_r.x + P1R.kind_r.w - 8, P1R.kind_r.y + 8); fr_scene();
    CHECK(gy__c.popup_id == 0, "a combo in a fold-1 cell opened (popup %x)", gy__c.popup_id);
    CHECK(strstr(gy_last_error(), "frc"), "the refusal does not name the row: %s", gy_last_error());
    click_at(fr_scene, P1R.kind2_r.x + P1R.kind2_r.w - 8, P1R.kind2_r.y + 8); fr_scene();
    CHECK(gy__c.popup_id == gy__hash("Kind2", 0), "the same combo in a fold-0 cell did not open");
    click_at(fr_scene, P1R.kind2_r.x + P1R.kind2_r.w - 8, P1R.kind2_r.y + P1R.kind2_r.h + 2 * gy__c.rs.line + gy__c.rs.radius + gy__c.rs.row_h + gy__c.rs.gap + 8); fr_scene();
    CHECK(P1R.sel2 == 1 && gy__c.popup_id == 0, "the fold-0 combo's pick: sel %d, popup %x", P1R.sel2, gy__c.popup_id);
    gy_input_mouse(P1R.x_r.x + 4, P1R.x_r.y + 4); fr_scene();
    gy_input_button(1, 1); fr_scene(); gy_input_button(1, 0); fr_scene(); fr_scene();
    CHECK(P1R.ctx_ret == 0 && gy__c.popup_id == 0, "gy_context_begin after a foldable cell returned %d", P1R.ctx_ret);
    /* a context menu and a popup after a fold-0 cell keep the row open */
    for (m = 0; m < 2; m++) {
        gy_shutdown();
        if (!p1_open(616, 300, 1)) return 0;
        memset(&P1R, 0, sizeof P1R); P1R.mode = m;
        frames(frm_scene, 3);
        memcpy(closed, P1R.cell, sizeof closed);
        if (m == 0) { gy_input_mouse(P1R.cell[0].x + 4, P1R.cell[0].y + 4); frm_scene(); gy_input_button(1, 1); frm_scene(); gy_input_button(1, 0); }
        else gy_popup_open("frp");
        gy__c.error[0] = 0;
        frm_scene(); frm_scene();
        CHECK(P1R.n_pop, "%s did not open", m ? "the popup" : "the context menu");
        CHECK(P1R.ir_after == 1 && gy_last_error()[0] == 0, "%s end: the row open %d, error [%s]", m ? "gy_popup_end" : "gy_context_end", P1R.ir_after, gy_last_error());
        CHECK(!memcmp(closed, P1R.cell, sizeof closed), "%s open moved the row's cells", m ? "the popup" : "the context menu");
        CHECK(p1_inside(P1R.item[0], P1R.pop_area) && p1_inside(P1R.item[1], P1R.pop_area) && P1R.item[1].y > P1R.item[0].y, "the menu items are not inside the popup, one under the other");
        CHECK(P1R.items_layer == GY__LAY_POP && P1R.layer_after == GY__LAY_WIN, "the menu items on layer %d, the next cell on %d", P1R.items_layer, P1R.layer_after);
    }
    /* a row opened inside a context menu still closes at its end */
    gy_shutdown();
    if (!p1_open(616, 300, 1)) return 0;
    memset(&P1R, 0, sizeof P1R); P1R.mode = 2;
    frames(frm_scene, 2);
    gy_input_mouse(P1R.cell[0].x + 4, P1R.cell[0].y + 4); frm_scene(); gy_input_button(1, 1); frm_scene(); gy_input_button(1, 0); frm_scene();
    CHECK(P1R.ir_after == 0 && strstr(P1R.err, "gy_context_end"), "a row inside a context menu: open %d after the end, error [%s]", P1R.ir_after, P1R.err);
    LOG("refused in a fold cell, fine in a fold-0 cell; menus after a fold-0 cell leave the row open; ");
    return 1;
}

/* --- p1_fold_layers: popups go back to the layer they came from --------------------------------------- */
static struct { int nest, sel_layer, next_layer, ctx, v_layer, after_layer, p_layer, q_layer; gy__ir p, q; gy__irow *r; } P1L;
static void fl_scene(void) {
    gy_item it[3] = { GY_ITEM_ALL(GY_PX, 400, 0, 0, 1, 0, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 2, 0, 0) };
    int n0;
    gy_begin();
    gy_button("Ctx");
    if (gy_context_begin()) {
        P1L.ctx = 1;
        if (P1L.nest) gy_popup_open("nest");
        if (gy_popup_begin("nest", (gy_rect){ 40, 40, 100, 60 })) { gy_text("in"); gy_popup_end(); }
        n0 = gy__c.ninst; gy_select("after", 0); P1L.sel_layer = p1_layer_of(n0, gy__c.ninst);
        gy_context_end();
    }
    n0 = gy__c.ninst; gy_button("Next"); P1L.next_layer = p1_layer_of(n0, gy__c.ninst);
    gy_items_begin("fl", 3, it, 0); P1L.r = gy__c.ir_row;
    n0 = gy__c.ninst; gy_button("P"); P1L.p = gy__c.last; P1L.p_layer = (int)(gy__c.layer);
    n0 = gy__c.ninst; gy_button("V"); P1L.v_layer = p1_layer_of(n0, gy__c.ninst);
    gy_button("Q"); P1L.q = gy__c.last; P1L.q_layer = (int)(gy__c.layer);
    gy_items_end();
    n0 = gy__c.ninst; gy_button("After"); P1L.after_layer = p1_layer_of(n0, gy__c.ninst);
    gy_end();
}
static int t_p1_fold_layers(void) {
    if (!p1_open(416, 300, 1)) return 0;
    memset(&P1L, 0, sizeof P1L);
    frames(fl_scene, 3);
    gy_input_mouse(20, 20); fl_scene(); gy_input_button(1, 1); fl_scene();
    P1L.nest = 1; gy_input_button(1, 0); fl_scene(); P1L.nest = 0;
    CHECK(P1L.ctx && P1L.sel_layer == GY__LAY_POP && P1L.next_layer == GY__LAY_WIN, "a select after a popup inside a context menu is on layer %d, the widget after the menu on %d", P1L.sel_layer, P1L.next_layer);
    gy_input_mouse(-100, -100); frames(fl_scene, 2);
    click_at(fl_scene, P1L.r->more.x + 4, P1L.r->more.y + 4); gy_input_mouse(-100, -100); fl_scene();
    CHECK(P1L.r->fold_open && P1L.r->folded == 5, "the menu did not open (open %d, folded %x)", P1L.r->fold_open, P1L.r->folded);
    CHECK(P1L.p_layer == GY__LAY_POP && P1L.q_layer == GY__LAY_POP && P1L.v_layer == GY__LAY_WIN && P1L.after_layer == GY__LAY_WIN, "layers: P %d, V %d, Q %d, after %d", P1L.p_layer, P1L.v_layer, P1L.q_layer, P1L.after_layer);
    CHECK(P1L.q.y == P1L.p.y + P1L.p.h + gy__c.rs.gap && P1L.q.x == P1L.p.x, "the menu's second visit put Q at %d, P at %d", P1L.q.y, P1L.p.y);
    LOG("nested popup back to layer 1, then 0; the menu's lay pushed twice, its rows in order; ");
    return 1;
}

/* --- p1_fold_keys: the » menu is keyboard reachable and traps Tab ------------------------------------- */
static struct { int save, grid, close, keys_seen; gy__irow *r; } P1K;
static void fk_scene(void) {
    gy_item it[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 1, 0, 0),
                      GY_ITEM_ALL(GY_PX, 400, 0, 0, 2, 0, 0), GY_ITEM_ALL(GY_PX, 400, 0, 0, 3, 0, 0) };
    gy_begin();
    gy_items_begin("fk", 5, it, 0); P1K.r = gy__c.ir_row;
    gy_button("A"); gy_button("B");
    if (gy_button("Save")) P1K.save++;
    gy_check("Grid", &P1K.grid);
    if (gy_button("Close")) P1K.close++;
    gy_items_end();
    P1K.keys_seen |= gy_key_pressed(GY_KEY_ENTER) | gy_key_pressed(GY_KEY_TAB) | gy_key_pressed(GY_KEY_ESC);
    gy_end();
}
static int t_p1_fold_keys(void) {
    uint32_t mid, menu[3];
    int i, log_n = 0;
    char walk[64] = "";
    if (!p1_open(316, 200, 1)) return 0;
    memset(&P1K, 0, sizeof P1K);
    frames(fk_scene, 3);
    mid = P1K.r->id ^ 0x4D0Eu;
    menu[0] = gy__hash("Save", 0); menu[1] = gy__hash("Grid", 0); menu[2] = gy__hash("Close", 0);
    for (i = 0; i < 3; i++) key(fk_scene, 0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == mid && gy__c.nkf == 3, "three Tabs: focus %x, the walk %d (want the more button, 3)", gy__c.kfocus, gy__c.nkf);
    key(fk_scene, 0, GY_KEY_ENTER);
    CHECK(P1K.r->fold_open && gy__c.fold_kf, "Enter did not open the menu by keys");
    CHECK(gy__c.nkf == 3 && gy__c.kfocus == menu[0] && gy__c.kvis, "the open menu: %d in the walk (want 3), focus %x (want Save)", gy__c.nkf, gy__c.kfocus);
    for (i = 0; i < 8; i++) {
        int k;
        key(fk_scene, 0, GY_KEY_TAB);
        for (k = 0; k < 3 && menu[k] != gy__c.kfocus; k++) {}
        CHECK(k < 3, "Tab %d left the menu (focus %x)", i + 1, gy__c.kfocus);
        log_n += snprintf(walk + log_n, sizeof walk - (size_t)log_n, "%d", k);
    }
    while (gy__c.kfocus != menu[0]) key(fk_scene, 0, GY_KEY_TAB);
    key(fk_scene, 0, GY_KEY_ENTER);
    CHECK(P1K.save == 1 && !P1K.r->fold_open && gy__c.kfocus == mid && !gy__c.fold_kf, "Enter on Save: %d clicks, open %d, focus %x", P1K.save, P1K.r->fold_open, gy__c.kfocus);
    key(fk_scene, 0, GY_KEY_ENTER);
    CHECK(P1K.r->fold_open, "Enter on the more button did not reopen the menu");
    key(fk_scene, 0, GY_KEY_ESC);
    CHECK(!P1K.r->fold_open && gy__c.kfocus == mid && gy__c.kvis, "Esc: open %d, focus %x", P1K.r->fold_open, gy__c.kfocus);
    key(fk_scene, 0, GY_KEY_ENTER);
    CHECK(P1K.r->fold_open && gy__c.fold_kf, "the menu did not reopen");
    click_at(fk_scene, 300, 180); fk_scene();
    CHECK(!P1K.r->fold_open && !gy__c.fold_kf && gy__c.nkf == 3, "a click outside: open %d, fold_kf %d, the walk %d", P1K.r->fold_open, gy__c.fold_kf, gy__c.nkf);
    CHECK(!P1K.keys_seen, "a key the menu used reached gy_key_pressed");
    LOG("Tab reaches the more button, Enter opens, 8 Tabs stay in the menu (%s), Enter clicks and refocuses, Esc closes; ", walk);
    return 1;
}

/* --- p1_items_containers: containers in an open row close it ------------------------------------------- */
enum { IC_ROW, IC_GRID, IC_TILE, IC_SPLIT, IC_SPLITN, IC_DOCK, IC_SCROLL, IC_TREE_SHUT, IC_TREE_OPEN, IC_PANEL, IC_SECTION, IC_NSTART };
static const char *const ic_start_name[IC_NSTART] = { "gy_row", "gy_grid", "gy_tile", "gy_split", "gy_split_n", "gy_dock_begin", "gy_scroll_begin", "gy_tree", "gy_tree", "gy_panel_begin", "gy_row" };
enum { IE_PANEL, IE_SCROLL, IE_ROWS, IE_TREE, IE_PANE, IE_PANE_NEXT, IE_SPLIT_END, IE_DOCK, IE_CONTEXT, IE_POPUP, IE_NEND };
static const char *const ic_end_name[IE_NEND] = { "gy_panel_end", "gy_scroll_end", "gy_scroll_rows", "gy_tree_end", "gy_pane", "gy_pane_next", "gy_split_end", "gy_dock_end", "gy_context_end", "gy_popup_end" };
static struct {
    int which, ended, used, nlay_after, layer_after, ir_after, mlay_after, ncell, menu;
    float pos, dock, sizes[3];
    gy__ir after, inner, panel_btn;
    gy__irow *r;
    char err[256];
} P1C;
static void ic_row(void) {                      /* one used cell, one hidden folded cell */
    gy_item it[3] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 3000, 0, 0, 1, 0, 0), GY_ITEM(GY_AUTO, 0) };
    gy_items_begin("icr", 3, it, 0); P1C.r = gy__c.ir_row;
    gy_button("A"); gy_button("H");
}
static void ic_start_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    static const float w2[2] = { 100, -1 };
    gy_begin();
    if (P1C.which == IC_DOCK) gy_split("wrap", GY_V, &P1C.pos, 300);   /* a dock in a pane: the root would refuse it after the row */
    ic_row();
    if (P1C.ended) gy_items_end();
    P1C.ncell = P1C.r->used_now;
    switch (P1C.which) {
    case IC_ROW: gy_row(2, w2); gy_button("X"); break;
    case IC_GRID: gy_grid(80); gy_button("X"); break;
    case IC_TILE: if (gy_tile("T")) gy_button("X"); break;
    case IC_SPLIT: gy_split("sp", GY_H, &P1C.pos, 150); gy_button("X"); gy_pane(); gy_split_end(); break;
    case IC_SPLITN: gy_splitn("sn", GY_H, 3, P1C.sizes, pn); gy_button("X"); gy_split_end(); break;
    case IC_DOCK: gy_dock_begin("dk", GY_SIDE_TOP, &P1C.dock, 0); gy_button("X"); gy_dock_end(); gy_pane(); gy_split_end(); break;
    case IC_SCROLL: gy_scroll_begin("sc", 100); gy_button("X"); gy_scroll_end(); break;
    case IC_TREE_SHUT: gy_tree("tr"); gy_button("X"); break;
    case IC_TREE_OPEN: if (gy_tree("tr")) { P1C.inner = GY__L.area; gy_button("X"); gy_tree_end(); } break;
    case IC_PANEL: gy_panel_begin(); P1C.inner = GY__L.area; gy_button("X"); gy_panel_end(); break;
    case IC_SECTION: gy_section("Heading"); gy_button("X"); break;
    }
    if (P1C.which != IC_SPLIT && P1C.which != IC_SPLITN && P1C.which != IC_DOCK && P1C.which != IC_SCROLL && P1C.which != IC_TREE_OPEN && P1C.which != IC_PANEL) P1C.after = gy__c.last;
    else { gy_button("Y"); P1C.after = gy__c.last; }
    P1C.ir_after = gy__c.ir_open;
    memcpy(P1C.err, gy_last_error(), sizeof P1C.err - 1);
    gy_end();
}
static void ic_end_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    int first, last;
    gy_begin();
    gy__c.error[0] = 0;
#define IC_IN() do { ic_row(); if (P1C.menu) { gy_button("M"); } if (P1C.ended) gy_items_end(); } while (0)
    switch (P1C.which) {
    case IE_PANEL: gy_panel_begin(); IC_IN(); gy_panel_end(); break;
    case IE_SCROLL: gy_scroll_begin("sc", 150); IC_IN(); gy_scroll_end(); break;
    case IE_ROWS: gy_scroll_begin("sc", 150); IC_IN(); gy_scroll_rows(3, &first, &last); gy_scroll_end(); break;
    case IE_TREE: if (gy_tree("tr")) { IC_IN(); gy_tree_end(); } break;
    case IE_PANE: gy_split("sp", GY_H, &P1C.pos, 300); IC_IN(); gy_pane(); gy_split_end(); break;
    case IE_PANE_NEXT: gy_splitn("sn", GY_H, 3, P1C.sizes, pn); IC_IN(); gy_pane_next(); gy_split_end(); break;
    case IE_SPLIT_END: gy_split("sp", GY_H, &P1C.pos, 100); gy_pane(); IC_IN(); gy_split_end(); break;
    case IE_DOCK: gy_dock_begin("dk", GY_SIDE_TOP, &P1C.dock, 0); IC_IN(); gy_dock_end(); break;
    case IE_CONTEXT: gy_button("Ctx"); if (gy_context_begin()) { IC_IN(); gy_context_end(); } break;
    case IE_POPUP: if (gy_popup_begin("pp", (gy_rect){ 20, 20, 500, 200 })) { IC_IN(); gy_popup_end(); } break;
    }
#undef IC_IN
    P1C.ir_after = gy__c.ir_open; P1C.mlay_after = gy__c.ir_mlay; P1C.layer_after = gy__c.layer; P1C.nlay_after = gy__c.nlay;
    memcpy(P1C.err, gy_last_error(), sizeof P1C.err - 1);
    gy_button("After"); P1C.after = gy__c.last;
    gy_panel_begin(); gy_button("InPanel"); P1C.panel_btn = gy__c.last; gy_panel_end();
    gy_end();
}
static int ic_open(void) {
    if (!p1_open(616, 420, 1)) return 0;
    P1C.pos = 0; P1C.dock = 0; memset(P1C.sizes, 0, sizeof P1C.sizes);
    gy__state(gy__hash("tr", 0))->i0 = 1;     /* the tree open */
    return 1;
}
static int t_p1_items_containers(void) {
    int w, m;
    gy__ir ref_after, ref_inner;
    for (w = 0; w < IC_NSTART; w++) {          /* container starts */
        uint32_t used;
        gy_shutdown();
        if (!ic_open()) return 0;
        if (w == IC_TREE_SHUT) gy__state(gy__hash("tr", 0))->i0 = 0;
        P1C.which = w; P1C.ended = 1;
        frames(ic_start_scene, 3);
        ref_after = P1C.after; ref_inner = P1C.inner;
        P1C.ended = 0; gy__c.error[0] = 0;
        frames(ic_start_scene, 2);
        used = P1C.r->used;
        CHECK(P1C.ir_after == 0, "%s in an open row: the row is still open", ic_start_name[w]);
        CHECK(strstr(P1C.err, ic_start_name[w]) && strstr(P1C.err, "container in an items row"), "%s: the error is [%s]", ic_start_name[w], P1C.err);
        CHECK(p1_req(P1C.after, ref_after), "%s: the widget after it is at %d,%d %dx%d, with the row ended %d,%d %dx%d", ic_start_name[w], P1C.after.x, P1C.after.y, P1C.after.w, P1C.after.h, ref_after.x, ref_after.y, ref_after.w, ref_after.h);
        if (w == IC_TREE_OPEN || w == IC_PANEL) CHECK(p1_req(P1C.inner, ref_inner), "%s: its area differs from the ended-row case", ic_start_name[w]);
        CHECK(used == 3, "%s: the row's used cells are %x (want 3: the container took no cell)", ic_start_name[w], used);
    }
    for (m = 0; m < 2; m++)                    /* container ends: the » menu closed, then open with its lay on top */
        for (w = 0; w < IE_NEND; w++) {
            gy__ir ref_panel;
            int ref_nlay;
            gy_shutdown();
            if (!ic_open()) return 0;
            if (w == IE_POPUP) gy_popup_open("pp");
            P1C.which = w; P1C.ended = 1; P1C.menu = 0;
            frames(ic_end_scene, 2);
            if (w == IE_CONTEXT) {              /* open the context menu on "Ctx" (the first row of the root) */
                gy_input_mouse(gy__c.rs.pad + 4, gy__c.rs.pad + 4); ic_end_scene();
                gy_input_button(1, 1); ic_end_scene(); gy_input_button(1, 0); ic_end_scene();
                gy_input_mouse(-100, -100); ic_end_scene();
            }
            if (m) {                            /* the menu open: a click on the row's » */
                P1C.menu = 1;
                frames(ic_end_scene, 2);
                CHECK(P1C.r && P1C.r->folded == 2, "%s: the row did not fold its hidden cell", ic_end_name[w]);
                click_at(ic_end_scene, P1C.r->more.x + 4, P1C.r->more.y + 4); gy_input_mouse(-100, -100); ic_end_scene();
                CHECK(P1C.r->fold_open, "%s: the menu did not open", ic_end_name[w]);
            }
            ic_end_scene();
            ref_after = P1C.after; ref_panel = P1C.panel_btn; ref_nlay = P1C.nlay_after;
            P1C.ended = 0;
            ic_end_scene();
            CHECK(P1C.ir_after == 0 && P1C.mlay_after == 0, "%s (menu %s): the row open %d, the menu lay %d", ic_end_name[w], m ? "open" : "closed", P1C.ir_after, P1C.mlay_after);
            CHECK(P1C.layer_after == GY__LAY_WIN, "%s (menu %s): layer %d after it", ic_end_name[w], m ? "open" : "closed", P1C.layer_after);
            CHECK(strstr(P1C.err, ic_end_name[w]) != NULL, "%s (menu %s): the error is [%s]", ic_end_name[w], m ? "open" : "closed", P1C.err);
            CHECK(P1C.nlay_after == ref_nlay && p1_req(P1C.after, ref_after) && p1_req(P1C.panel_btn, ref_panel),
                  "%s (menu %s): nlay %d (ended %d), after %d,%d (ended %d,%d), panel %d,%d (ended %d,%d)", ic_end_name[w], m ? "open" : "closed",
                  P1C.nlay_after, ref_nlay, P1C.after.x, P1C.after.y, ref_after.x, ref_after.y, P1C.panel_btn.x, P1C.panel_btn.y, ref_panel.x, ref_panel.y);
        }
    LOG("11 starts and 10 ends (each with the menu closed and open) close the row as gy_items_end would; ");
    return 1;
}

/* more and fewer widgets than n; leftovers across tiles and at gy_end */
static struct { int mode, ref, nsn_in_t2, nsn_end; gy__ir c[5], plain[2], pane2[3], alone[3]; gy__irow *r; int ir4; char err[256]; float s1[3], s2[3], dk; } P1N;
static void in_more_scene(void) {
    gy_item it[3] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0) };
    gy_item f5[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2) };
    gy_begin();
    if (P1N.mode == 0) {
        gy_items_begin("more", 3, it, 0); P1N.r = gy__c.ir_row;
        gy_button("w1"); P1N.c[0] = gy__c.last;
        gy_button("w2"); P1N.c[1] = gy__c.last;
        gy_button("w3"); P1N.c[2] = gy__c.last;
        if (P1N.ref) gy_items_end();           /* the reference: the same calls after a row that ended */
        gy_button("w4"); P1N.c[3] = gy__c.last; P1N.ir4 = gy__c.ir_open; memcpy(P1N.err, gy_last_error(), sizeof P1N.err - 1);
        gy_button("w5"); P1N.c[4] = gy__c.last;
        gy_items_end();
    } else {
        if (P1N.mode == 2) f5[2] = GY_ITEM_FOLD(GY_AUTO, 0, 3);
        gy_items_begin("fewer", 5, f5, 0); P1N.r = gy__c.ir_row;
        gy_button("one"); P1N.c[0] = gy__c.last;
        gy_button("two"); P1N.c[1] = gy__c.last;
        gy_button("three"); P1N.c[2] = gy__c.last;
        gy_items_end();
        memcpy(P1N.err, gy_last_error(), sizeof P1N.err - 1);
    }
    gy_end();
}
static void in_tiles_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    gy_item it[2] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 3000, 0, 0, 1, 0, 0) };
    int k;
    gy_begin();
    if (gy_tile("T1")) { gy_splitn("s1", GY_H, 3, P1N.s1, pn); gy_text("left open"); }
    if (gy_tile("T2")) { P1N.nsn_in_t2 = -1; gy_splitn("s2", GY_H, 3, P1N.s2, pn); P1N.nsn_in_t2 = gy__c.nsn; for (k = 0; k < 3; k++) P1N.pane2[k] = gy__c.sn[gy__c.nsn - 1].pane[k]; gy_split_end(); }
    if (gy_tile("T3")) gy_text("three");
    if (gy_tile("T4")) {
        if (P1N.mode == 1) { gy_dock_begin("dk", GY_SIDE_TOP, &P1N.dk, 0); gy_items_begin("left", 2, it, 0); gy_button("a"); gy_button("b"); P1N.r = gy__c.ir_row; }
    }
    gy_end();
    P1N.nsn_end = gy__c.nsn;
}
static void in_alone_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    int k;
    gy_begin();
    if (gy_tile("T1")) gy_text("t1");
    if (gy_tile("T2")) { gy_splitn("s2", GY_H, 3, P1N.s2, pn); for (k = 0; k < 3; k++) P1N.alone[k] = gy__c.sn[gy__c.nsn - 1].pane[k]; gy_split_end(); }
    if (gy_tile("T3")) gy_text("three");
    if (gy_tile("T4")) {}
    gy_end();
}
static int t_p1_items_more(void) {
    gy__irow keep;
    int k;
    if (!p1_open(616, 300, 1)) return 0;
    memset(&P1N, 0, sizeof P1N);
    P1N.ref = 1; frames(in_more_scene, 3);
    P1N.plain[0] = P1N.c[3]; P1N.plain[1] = P1N.c[4];
    P1N.ref = 0; frames(in_more_scene, 2);
    keep = *P1N.r;
    in_more_scene();
    CHECK(P1N.ir4 == 0 && strstr(P1N.err, "more: more than n widgets"), "the 4th widget of 3: the row open %d, error [%s]", P1N.ir4, P1N.err);
    CHECK(p1_req(P1N.c[3], P1N.plain[0]) && p1_req(P1N.c[4], P1N.plain[1]), "widgets 4 and 5 are not laid out as outside a row");
    for (k = 3; k < GY__ICELLS; k++) CHECK(P1N.r->nat[k] == keep.nat[k] && P1N.r->flo[k] == keep.flo[k] && P1N.r->x[k] == keep.x[k] && P1N.r->w[k] == keep.w[k] && P1N.r->line[k] == keep.line[k], "the row's slot changed past cell 2 (cell %d)", k);
    /* fewer than n: unused cells take 8 em, never listed in the menu */
    gy_shutdown();
    if (!p1_open(1016, 300, 1)) return 0;
    P1N.mode = 1;
    frames(in_more_scene, 3);
    CHECK(P1N.r->w[3] == gy__px(8) && P1N.r->w[4] == gy__px(8), "the unused AUTO cells are %d and %d px, want 8 em (%d)", P1N.r->w[3], P1N.r->w[4], gy__px(8));
    CHECK(strstr(P1N.err, "fewer: fewer than n widgets") != NULL, "no error for fewer than n: [%s]", P1N.err);
    gy_offscreen(P1N.c[2].x + P1N.c[2].w + 20, 300); frames(in_more_scene, 3);
    CHECK((P1N.r->folded & 0x18) == 0x18 && !(P1N.r->folded & P1N.r->used), "narrow: folded %x, used %x (want 3 and 4 folded, no » )", P1N.r->folded, P1N.r->used);
    P1N.mode = 2;
    gy_shutdown();
    if (!p1_open(1016, 300, 1)) return 0;
    frames(in_more_scene, 3);
    gy_offscreen(P1N.c[1].x + P1N.c[1].w + 20 + gy__c.rs.row_h, 300); frames(in_more_scene, 3);
    CHECK(P1N.r->folded & 4, "cell 2 did not fold (folded %x)", P1N.r->folded);
    click_at(in_more_scene, P1N.r->more.x + 4, P1N.r->more.y + 4); gy_input_mouse(-100, -100); in_more_scene();
    CHECK(P1N.r->fold_open && P1N.r->menu.h == gy__c.rs.row_h + 2 * gy__c.rs.radius, "the menu of one used folded cell is %d px tall (open %d), want %d", P1N.r->menu.h, P1N.r->fold_open, gy__c.rs.row_h + 2 * gy__c.rs.radius);
    /* leftovers: a splitn left open in a tile, then a dock and a row at gy_end */
    gy_shutdown();
    if (!p1_open(800, 500, 1)) return 0;
    P1N.mode = 0; memset(P1N.s1, 0, sizeof P1N.s1); memset(P1N.s2, 0, sizeof P1N.s2);
    frames(in_alone_scene, 3);
    frames(in_tiles_scene, 3);
    CHECK(P1N.nsn_in_t2 == 1 && P1N.nsn_end == 0, "a splitn left open in tile 1: tile 2's lands at nsn %d (want 1), the frame ends with %d", P1N.nsn_in_t2, P1N.nsn_end);
    CHECK(!memcmp(P1N.pane2, P1N.alone, sizeof P1N.alone), "tile 2's panes differ from the same split drawn alone");
    P1N.mode = 1;
    frames(in_tiles_scene, 2);
    click_at(in_tiles_scene, P1N.r->more.x + 4, P1N.r->more.y + 4); gy_input_mouse(-100, -100); in_tiles_scene();
    CHECK(P1N.r->fold_open && gy__c.layer == GY__LAY_WIN && gy__c.ir_mlay == 0 && !gy__c.ir_open, "a row and a dock left open at gy_end: open %d, layer %d, mlay %d, row %d", P1N.r->fold_open, gy__c.layer, gy__c.ir_mlay, gy__c.ir_open);
    LOG("more than n closes the row, fewer than n takes 8 em and no menu row; leftovers dropped by gy_tile and gy_end; ");
    return 1;
}

/* --- p1_chips_cells: chips take one cell each ----------------------------------------------------------- */
static struct { int sel, on; gy__ir c[5]; } P1P;
static void pc_scene(void) {
    static const char *const ch[3] = { "Small", "Medium", "Large" };
    gy_item it[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0) };
    gy_begin();
    gy_items_begin("chips", 5, it, 0);
    gy_chips(ch, 3, &P1P.sel);
    {   int k; for (k = 0; k < 3; k++) P1P.c[k] = gy__c.ir_row->w[k] ? (gy__ir){ gy__c.ir_row->x[k], gy__c.ir_y, gy__c.ir_row->w[k], gy__c.rs.row_h } : (gy__ir){ 0, 0, 0, 0 }; }
    gy_button("Apply"); P1P.c[3] = gy__c.last;
    gy_check("Live", &P1P.on); P1P.c[4] = gy__c.last;
    gy_items_end();
    gy_end();
}
static int t_p1_chips_cells(void) {
    static const char *const ch[3] = { "Small", "Medium", "Large" };
    int k, GG;
    if (!p1_open(616, 80, 1)) return 0;
    memset(&P1P, 0, sizeof P1P);
    frames(pc_scene, 3);
    GG = gy__c.rs.gap;
    for (k = 0; k < 3; k++) CHECK(P1P.c[k].w == p1_lw(ch[k]) + 2 * GG, "chip %d is %d px, want %d", k, P1P.c[k].w, p1_lw(ch[k]) + 2 * GG);
    CHECK(P1P.c[3].x == P1P.c[2].x + P1P.c[2].w + GG && P1P.c[4].x == P1P.c[3].x + P1P.c[3].w + GG, "the button and check are not cells 3 and 4");
    CHECK(P1P.c[4].w == gy__c.rs.check + GG + p1_lw("Live"), "the check's cell is %d px", P1P.c[4].w);
    click_at(pc_scene, P1P.c[1].x + 5, P1P.c[1].y + 5); pc_scene();
    CHECK(P1P.sel == 1, "a click on chip 1 left sel %d", P1P.sel);
    LOG("3 chips, a button and a check in 5 cells; a click on cell 1 picks it; ");
    gy_input_mouse(-100, -100); frames(pc_scene, 2);
    return 1;
}

/* --- p1_wrap_cell: a wrapped text grows its row ---------------------------------------------------------- */
static struct { int fold; gy__ir name, wrap, btn, next; int n0, n1, extra_hidden; } P1T;
static const char p1_words[] = "one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen twenty "
                               "one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen twenty";
static void pt_scene(void) {
    gy_item it[3] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_STRETCH, 1, 0, 0, P1T.fold, 0, 0), GY_ITEM(GY_AUTO, 0) };
    gy_begin();
    gy_items_begin("wrap", 3, it, 0);
    gy_text("Name"); P1T.name = gy__c.last;
    P1T.n0 = gy_test_texts(&(const gy_test_text *){ NULL });
    gy_text_wrap(p1_words); P1T.wrap = gy__c.last;
    P1T.n1 = gy_test_texts(&(const gy_test_text *){ NULL });
    gy_button("OK"); P1T.btn = gy__c.last;
    gy_items_end();
    gy_button("Next"); P1T.next = gy__c.last;
    gy_end();
}
static void pt_hidden_scene(void) {            /* a fresh row whose wrapped cell folds on its first pass */
    gy_item it[2] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_ALL(GY_PX, 3000, 0, 0, 1, 0, 0) };
    gy_begin();
    gy_items_begin("wrap_hidden", 2, it, 0);
    gy_text("X");
    gy_text_wrap(p1_words);
    gy_items_end();
    gy_button("Next"); P1T.next = gy__c.last;
    gy_end();
}
static int t_p1_wrap_cell(void) {
    static const int ws[3] = { 300, 500, 800 };
    int k;
    for (k = 0; k < 3; k++) {
        const gy_test_text *t;
        int i, lines = 0, prev = -100000, lh, h;
        gy_shutdown();
        if (!p1_open(ws[k] + 16, 400, 1)) return 0;
        memset(&P1T, 0, sizeof P1T);
        frames(pt_scene, 3);
        gy_test_texts(&t);
        for (i = P1T.n0; i < P1T.n1; i++) if ((int)t[i].r.y != prev) { lines++; prev = (int)t[i].r.y; }
        lh = gy__lineh();
        h = P1T.next.y - P1T.name.y - gy__c.rs.gap;
        CHECK(lines > 1 && h == gy__c.rs.row_h + (lines - 1) * lh, "at %d: %d lines, the row %d px tall, want %d", ws[k], lines, h, gy__c.rs.row_h + (lines - 1) * lh);
        CHECK(P1T.btn.y == P1T.name.y && P1T.btn.h == gy__c.rs.row_h, "at %d the button left the row's top", ws[k]);
        LOG("%d: %d lines; ", ws[k], lines);
    }
    P1T.fold = 2;                              /* given fold 2 it never folds, and says so */
    gy_shutdown();
    if (!p1_open(216, 400, 1)) return 0;
    gy__c.error[0] = 0;
    frames(pt_scene, 3);
    CHECK(p1_row("wrap") && !(p1_row("wrap")->folded & 2), "the wrapped cell with fold 2 folded");
    CHECK(strstr(gy_last_error(), "wrap: a cell with gy_text_wrap never folds") != NULL, "no error for the fold number it ignores: [%s]", gy_last_error());
    gy_shutdown();
    if (!p1_open(216, 400, 1)) return 0;
    pt_hidden_scene();
    CHECK(p1_row("wrap_hidden")->folded & 2, "the wrapped cell did not fold on its first pass");
    CHECK(P1T.next.y == gy__c.rs.pad + gy__c.rs.row_h + gy__c.rs.gap, "a hidden wrapped text grew its row (next at %d)", P1T.next.y);
    return 1;
}

/* --- p1_split_nested: a two-pane split inside a splitn pane closes only itself -------------------------- */
static struct { float sizes[3], pos; int nsn_mid, nsn_end; gy__ir pane[3], w; } P1S;
static void ps_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    int k;
    gy_begin();
    gy_splitn("outer", GY_H, 3, P1S.sizes, pn);
    for (k = 0; k < 3; k++) P1S.pane[k] = gy__c.sn[gy__c.nsn - 1].pane[k];
    gy_text("pane 0");
    gy_pane_next();
    gy_split("inner", GY_V, &P1S.pos, 80); gy_text("top"); gy_pane(); gy_text("bottom"); gy_split_end();
    P1S.nsn_mid = gy__c.nsn;
    gy_pane_next();
    gy_button("in pane 2"); P1S.w = gy__c.last;
    gy_split_end();
    P1S.nsn_end = gy__c.nsn;
    gy_end();
}
static int t_p1_split_nested(void) {
    if (!p1_open(616, 300, 1)) return 0;
    memset(&P1S, 0, sizeof P1S);
    gy__c.error[0] = 0;
    frames(ps_scene, 3);
    CHECK(P1S.nsn_mid == 1 && P1S.nsn_end == 0, "nsn %d inside, %d after (want 1, 0)", P1S.nsn_mid, P1S.nsn_end);
    CHECK(P1S.w.x == P1S.pane[2].x && P1S.w.y == P1S.pane[2].y && P1S.w.w == P1S.pane[2].w, "the widget after gy_pane_next is not in pane 2");
    CHECK(gy_last_error()[0] == 0, "an error: %s", gy_last_error());
    LOG("gy_split's end inside pane 1 closed only itself; ");
    return 1;
}

/* --- p1_auto_settle: AUTO costs at most one extra pass, then stillness --------------------------------- */
static struct { char label[48]; int flip, tog; gy__irow *r; } P1A;
static void pa_scene(void) {
    gy_item it[3] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0) };
    gy_begin();
    gy_items_begin("settle", 3, it, 0); P1A.r = gy__c.ir_row;
    gy_button("Fixed");
    if (P1A.flip) { P1A.tog ^= 1; gy_button(P1A.tog ? "Short##f" : "A much longer label##f"); }
    else gy_button(P1A.label);
    gy_text("tail");
    gy_items_end();
    gy_end();
}
static int pa_frame(void) { gy__c.passes = 0; pa_scene(); return p1_settle(pa_scene); }   /* one input frame: its extra passes */
static int t_p1_auto_settle(void) {
    uint32_t g0;
    int n, i;
    if (!p1_open(616, 100, 1)) return 0;
    memset(&P1A, 0, sizeof P1A); strcpy(P1A.label, "Open");
    g0 = gy__c.input_gen;
    gy_input_mouse(5, 5); CHECK(gy__c.input_gen == g0 + 1, "gy_input_mouse did not count");
    gy_input_button(0, 1); gy_input_button(0, 0); CHECK(gy__c.input_gen == g0 + 3, "gy_input_button did not count");
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_SHIFT, 0); CHECK(gy__c.input_gen == g0 + 5, "gy_input_key did not count");
    gy_input_wheel(0); gy_input_char('a'); CHECK(gy__c.input_gen == g0 + 7, "gy_input_wheel or gy_input_char did not count");
    gy_input_mouse(-100, -100);
    n = pa_frame(); CHECK(n <= 2, "a new row took %d extra passes", n);
    LOG("new row: %d extra; ", n);
    strcpy(P1A.label, "Open the file"); gy_input_mouse(-100, -99);
    n = pa_frame(); CHECK(n <= 2 && P1A.r->nat[1] == p1_lw("Open the file") + 2 * gy__c.rs.gap, "a label change took %d extra passes, nat %d", n, P1A.r->nat[1]);
    strcpy(P1A.label, "Save"); n = pa_frame(); CHECK(n <= 2, "a second change took %d", n);
    strcpy(P1A.label, "Save as"); n = pa_frame(); CHECK(n <= 2, "a third change took %d", n);
    gy__c.error[0] = 0;
    P1A.flip = 1; gy_input_mouse(-100, -98);
    n = pa_frame();
    CHECK(n == 2 && P1A.r->settle == 2, "a label flipping every pass: %d extra passes, settle %d (want 2, 2)", n, P1A.r->settle);
    CHECK(strstr(gy_last_error(), "settle: its widths change on every pass") != NULL, "no error names the flipping row: [%s]", gy_last_error());
    for (i = 0; i < 10; i++) { pa_scene(); CHECK(gy__c.passes == 0, "with no input the flipping row asked a pass"); }
    gy_input_mouse(-100, -97);
    n = pa_frame(); CHECK(n <= 2 && gy__c.passes == 0, "after a move: %d extra passes", n);
    P1A.flip = 0; strcpy(P1A.label, "Something new"); gy_input_mouse(-100, -96);
    n = pa_frame();
    CHECK(P1A.r->nat[1] == p1_lw("Something new") + 2 * gy__c.rs.gap && n <= 2, "after the flipping stopped, a new text measured %d (want %d), %d passes", P1A.r->nat[1], p1_lw("Something new") + 2 * gy__c.rs.gap, n);
    LOG("each change settles in 2 or fewer, a flipping label stops at 2 per input; ");
    return 1;
}

/* --- p1_many_rows: more rows than the pool still come to rest ------------------------------------------ */
static struct { int n, off, flip, tog; gy__irow *slot[140]; int sw[140]; char err[256]; } P1MR;
static void mr_scene(void) {
    gy_item it[4] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0) };
    int i;
    P1MR.tog ^= 1;
    gy_begin();
    gy__c.error[0] = 0;
    gy_scroll_begin("mr", 300);
    for (i = 0; i < P1MR.n; i++) {
        int k = (i + P1MR.off) % P1MR.n;
        gy_id_push(k);
        gy_items_begin("r", 4, it, 0); P1MR.slot[k] = gy__c.ir_row;
        gy_button("A"); P1MR.sw[k] = gy__c.last.w;
        gy_button(k & 1 ? "Bee" : "B");
        gy_text("Row");
        gy_button(P1MR.flip && k >= 128 ? (P1MR.tog ? "x" : "xxxxx") : "D");
        gy_items_end();
        gy_id_pop();
    }
    gy_scroll_end();
    memcpy(P1MR.err, gy_last_error(), sizeof P1MR.err - 1);
    gy_end();
}
static int mr_idle(int frames_n) { int i; for (i = 0; i < frames_n; i++) { mr_scene(); if (gy__c.passes) return 0; } return 1; }
static int t_p1_many_rows(void) {
    int n, k, i, j;
    if (!p1_open(616, 340, 1)) return 0;
    memset(&P1MR, 0, sizeof P1MR); P1MR.n = 100;
    gy__c.passes = 0; mr_scene(); n = p1_settle(mr_scene);
    CHECK(n <= 1 && gy__c.passes == 0, "100 rows: %d extra passes", n);
    for (k = 0; k < 100; k++) CHECK(!P1MR.slot[k]->scratch && P1MR.slot[k]->nat[0] == p1_lw("A") + 2 * gy__c.rs.gap && P1MR.slot[k]->nat[1] == p1_lw(k & 1 ? "Bee" : "B") + 2 * gy__c.rs.gap, "row %d is not measured", k);
    CHECK(mr_idle(60), "100 rows at rest asked a pass");
    gy_input_mouse(50, 50); gy__c.passes = 2; n = p1_settle(mr_scene);
    CHECK(n <= 2 && gy__c.passes == 0, "a move over 100 rows: %d frames", n);
    /* 130 rows: the pool holds 128, the rest are unmeasured scratch rows that ask nothing */
    P1MR.n = 130;
    gy__c.passes = 0; mr_scene(); n = p1_settle(mr_scene);
    CHECK(n <= 2 && gy__c.passes == 0, "130 rows: %d extra passes", n);
    for (k = 0; k < 128; k++) CHECK(!P1MR.slot[k]->scratch, "row %d is on the scratch slot", k);
    CHECK(P1MR.slot[128]->scratch && P1MR.slot[129]->scratch && P1MR.sw[128] == gy__px(8) && P1MR.sw[129] == gy__px(8), "rows 129 and 130: scratch %d %d, AUTO %d %d px (want 8 em, %d)", P1MR.slot[128]->scratch, P1MR.slot[129]->scratch, P1MR.sw[128], P1MR.sw[129], gy__px(8));
    CHECK(strstr(P1MR.err, "more than 128 items rows in one frame") != NULL, "no pool error: [%s]", P1MR.err);
    P1MR.flip = 1;
    CHECK(mr_idle(60), "scratch rows whose labels change every frame asked a pass");
    P1MR.flip = 0;
    /* drawn from row 2 on: rows 129 and 130 take the slots rows 1 and 2 left; nothing of this pass is evicted */
    P1MR.off = 2;
    gy__c.passes = 0; mr_scene();
    for (i = 0; i < GY__IROWS; i++) {
        CHECK(gy__c.irows[i].seen == gy__c.frames, "slot %d was not used in the last pass (seen %d, frames %d)", i, gy__c.irows[i].seen, gy__c.frames);
        for (j = i + 1; j < GY__IROWS; j++) CHECK(gy__c.irows[i].id != gy__c.irows[j].id, "slots %d and %d hold the same row", i, j);
    }
    CHECK(P1MR.slot[0]->scratch && P1MR.slot[1]->scratch && !P1MR.slot[128]->scratch && !P1MR.slot[129]->scratch, "drawn from row 2: the wrong rows are on scratch");
    n = p1_settle(mr_scene);
    CHECK(n <= 2 && gy__c.passes == 0, "the rotated scene took %d passes to rest", n);
    LOG("100 rows: measured, at rest; 130: 2 on scratch at 8 em, the pool error, at rest; rotated: no eviction inside a pass; ");
    return 1;
}

/* --- p1_overflow_none: too narrow with nothing to fold ---------------------------------------------------- */
static struct { int which, over; gy__ir c[3]; char err[256]; char name[16]; float count; } P1O;
static void po_scene(void) {
    gy_item a[3] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0) };
    gy_item b[2] = { GY_ITEM(GY_PX, 10), GY_ITEM(GY_PX, 10) };
    gy_item c[2] = { GY_ITEM(GY_PX, 20), GY_ITEM(GY_PX, 20) };
    gy_item d[3] = { GY_ITEM(GY_PCT, 20), GY_ITEM(GY_PCT, 20), GY_ITEM(GY_PCT, 20) };
    gy_begin();
    gy__c.error[0] = 0;
    switch (P1O.which) {
    case 0: gy_items_begin("on_auto", 3, a, 0); gy_button("Open"); P1O.c[0] = gy__c.last; gy_button("Save"); P1O.c[1] = gy__c.last; gy_button("Close"); P1O.c[2] = gy__c.last; break;
    case 1: gy_items_begin("on_px10", 2, b, 0); gy_button("Export"); P1O.c[0] = gy__c.last; gy_button("Settings"); P1O.c[1] = gy__c.last; break;
    case 2: gy_items_begin("on_fields", 2, c, 0); gy_edit("Name", P1O.name, sizeof P1O.name); P1O.c[0] = gy__c.last; gy_number("Count", &P1O.count, 1, 0, 9); P1O.c[1] = gy__c.last; break;
    default: gy_items_begin("on_pct", 3, d, 0); gy_button("Settings"); P1O.c[0] = gy__c.last; gy_button("Export"); P1O.c[1] = gy__c.last; gy_button("Preview"); P1O.c[2] = gy__c.last; break;
    }
    if (gy_last_error()[0]) memcpy(P1O.err, gy_last_error(), sizeof P1O.err - 1);   /* set once per change of W */
    gy_items_end();
    P1O.over = gy_items_over();
    gy_end();
}
static int t_p1_overflow_none(void) {
    static const char *const nm[4] = { "on_auto", "on_px10", "on_fields", "on_pct" };
    static const int wd[4] = { 60, 60, 60, 80 };
    int w, k, GG, need;
    for (w = 0; w < 4; w++) {
        int cells = w == 0 || w == 3 ? 3 : 2;
        gy_shutdown();
        if (!p1_open(wd[w] + 16, 100, 1)) return 0;
        memset(&P1O, 0, sizeof P1O); P1O.which = w;
        po_scene(); po_scene();
        GG = gy__c.rs.gap;
        if (w == 0) need = p1_lw("Open") + p1_lw("Save") + p1_lw("Close") + 6 * GG + 2 * GG;
        else if (w == 1) need = p1_lw("Export") + p1_lw("Settings") + 4 * GG + GG;
        else if (w == 2) need = p1_lw("Name") + GG + gy__px(4) + p1_lw("Count") + GG + gy__maxi(gy__px(4), 2 * gy__c.rs.button_w + gy__px(1)) + GG;
        else need = p1_lw("Settings") + p1_lw("Export") + p1_lw("Preview") + 6 * GG + 2 * GG;
        CHECK(P1O.over == need - wd[w], "%s at %d: over %d DIPs, want %d", nm[w], wd[w], P1O.over, need - wd[w]);
        for (k = 1; k < cells; k++) CHECK(P1O.c[k].x == P1O.c[k - 1].x + P1O.c[k - 1].w + GG, "%s: cells %d and %d overlap or part", nm[w], k - 1, k);
        CHECK(P1O.c[0].x == gy__c.rs.pad, "%s: the row does not start at its left edge", nm[w]);
        CHECK(!p1_has_ell(), "%s: a label got an ellipsis", nm[w]);
        CHECK(strstr(P1O.err, nm[w]) && strstr(P1O.err, "too narrow, nothing left to fold"), "%s: the error is [%s]", nm[w], P1O.err);
        LOG("%s at %d: over %d; ", nm[w], wd[w], P1O.over);
    }
    return 1;
}

/* --- docks ------------------------------------------------------------------------------------------------ */
/* the test's model of one cut (p1.md 2.7): the strip on its side of r, the gap, the rest */
static void dk_cut(gy__ir r, int side, float size, gy__ir *strip, gy__ir *rest) {
    int horiz = side == GY_SIDE_LEFT || side == GY_SIDE_RIGHT, axis = horiz ? r.w : r.h, g = gy__c.rs.split;
    int lo = gy__c.rs.row_h + 2 * gy__c.rs.pad, hi = gy__maxi(0, axis - gy__c.rs.row_h - g), px = gy__mini(gy__maxi(gy__rnd(size * gy__c.scale), lo), hi);
    if (px <= 0) { px = 0; g = 0; }
    if (side == GY_SIDE_LEFT) { *strip = (gy__ir){ r.x, r.y, px, r.h }; *rest = (gy__ir){ r.x + px + g, r.y, r.w - px - g, r.h }; }
    else if (side == GY_SIDE_RIGHT) { *strip = (gy__ir){ r.x + r.w - px, r.y, px, r.h }; *rest = (gy__ir){ r.x, r.y, r.w - px - g, r.h }; }
    else if (side == GY_SIDE_TOP) { *strip = (gy__ir){ r.x, r.y, r.w, px }; *rest = (gy__ir){ r.x, r.y + px + g, r.w, r.h - px - g }; }
    else { *strip = (gy__ir){ r.x, r.y + r.h - px, r.w, px }; *rest = (gy__ir){ r.x, r.y, r.w, r.h - px - g }; }
}
static gy__ir dk_in(gy__ir s, int p) { return (gy__ir){ s.x + p, s.y + p, gy__maxi(0, s.w - 2 * p), gy__maxi(0, s.h - 2 * p) }; }
static struct { int order; float size[4]; gy__ir area, strip[4], inner[4], rest, btn[4]; } P1D;
static const int dk_sides[2][4] = { { GY_SIDE_TOP, GY_SIDE_BOTTOM, GY_SIDE_LEFT, GY_SIDE_RIGHT }, { GY_SIDE_LEFT, GY_SIDE_RIGHT, GY_SIDE_TOP, GY_SIDE_BOTTOM } };
static void dl_scene(void) {
    static const char *const nm[4] = { "d0", "d1", "d2", "d3" }, *const lab[4] = { "Tools", "Status", "Files", "Props" };
    int k;
    gy_begin();
    if (gy_tile("Main")) {
        P1D.area = GY__L.area;
        for (k = 0; k < 4; k++) {
            gy_dock_begin(nm[k], dk_sides[P1D.order][k] | GY_DOCK_FIXED, &P1D.size[k], 0);
            P1D.strip[k] = gy__c.clips[GY__L.clip]; P1D.inner[k] = GY__L.area;
            gy_button(lab[k]); P1D.btn[k] = gy__c.last;
            gy_dock_end();
        }
        P1D.rest = GY__L.area;
        gy_text("the rest");
    }
    gy_end();
}
static int t_p1_dock_layout(void) {
    static const float sets[3][4] = { { 50, 40, 120, 100 }, { 70, 60, 150, 90 }, { 300, 300, 300, 300 } };
    int o, s, k, sc;
    for (sc = 0; sc < 2; sc++) {               /* a TOP dock with def 0 and *size 0: one row plus the pad, at 1 and 1.25 */
        float sz = 0;
        gy_shutdown();
        if (!p1_open(600, 400, sc ? 1.25f : 1)) return 0;
        memset(&P1D, 0, sizeof P1D);
        frames(dl_scene, 2);
        CHECK(P1D.strip[0].h == gy__c.rs.row_h + 2 * gy__c.rs.pad, "at %.2f the default TOP strip is %d px, want %d", sc ? 1.25 : 1.0, P1D.strip[0].h, gy__c.rs.row_h + 2 * gy__c.rs.pad);
        CHECK(p1_req(P1D.btn[0], (gy__ir){ P1D.strip[0].x + gy__c.rs.pad, P1D.strip[0].y + gy__c.rs.pad, P1D.strip[0].w - 2 * gy__c.rs.pad, gy__c.rs.row_h }), "at %.2f the button in the default strip is misplaced", sc ? 1.25 : 1.0);
        (void)sz;
    }
    for (o = 0; o < 2; o++)
        for (s = 0; s < 3; s++) {
            gy__ir r, st, rest;
            long long sum = 0;
            gy_shutdown();
            if (!p1_open(600, 400, 1)) return 0;
            memset(&P1D, 0, sizeof P1D); P1D.order = o;
            for (k = 0; k < 4; k++) P1D.size[k] = sets[s][k];
            frames(dl_scene, 2);
            r = P1D.area;
            for (k = 0; k < 4; k++) {
                int g;
                dk_cut(r, dk_sides[o][k], sets[s][k], &st, &rest);
                CHECK(p1_req(P1D.strip[k], st), "order %d set %d: strip %d is %d,%d %dx%d, want %d,%d %dx%d", o, s, k, P1D.strip[k].x, P1D.strip[k].y, P1D.strip[k].w, P1D.strip[k].h, st.x, st.y, st.w, st.h);
                CHECK(p1_req(P1D.inner[k], dk_in(st, gy__c.rs.pad)), "order %d set %d: strip %d's lay is not the strip inset by pad", o, s, k);
                g = st.w && st.h ? gy__c.rs.split : 0;
                sum += (long long)st.w * st.h + (long long)g * ((dk_sides[o][k] == GY_SIDE_LEFT || dk_sides[o][k] == GY_SIDE_RIGHT) ? r.h : r.w);
                r = rest;
            }
            CHECK(p1_req(P1D.rest, r), "order %d set %d: the rest is %d,%d %dx%d, want %d,%d %dx%d", o, s, P1D.rest.x, P1D.rest.y, P1D.rest.w, P1D.rest.h, r.x, r.y, r.w, r.h);
            sum += (long long)r.w * r.h;
            CHECK(sum == (long long)P1D.area.w * P1D.area.h, "order %d set %d: strips, gaps and rest cover %lld px of %d", o, s, sum, P1D.area.w * P1D.area.h);
            for (k = 0; k < 4; k++) { int j; CHECK(p1_inside(P1D.strip[k], P1D.area) && !p1_overlap(P1D.strip[k], P1D.rest), "order %d set %d: strip %d leaves the area or meets the rest", o, s, k); for (j = k + 1; j < 4; j++) CHECK(!p1_overlap(P1D.strip[k], P1D.strip[j]), "strips %d and %d overlap", k, j); }
            if (o == 0) CHECK(P1D.strip[0].w == P1D.area.w, "top first: the toolbar is not full width");
            else CHECK(P1D.strip[0].h == P1D.area.h, "sides first: the side list is not full height");
        }
    gy_shutdown();
    if (!p1_open(600, 400, 1)) return 0;
    memset(&P1D, 0, sizeof P1D);
    for (k = 0; k < 4; k++) P1D.size[k] = sets[1][k];
    frames(dl_scene, 3);
    LOG("both orders at 3 sizes: strips, gaps and rest tile the area exactly; the default strip is one row plus the pad; ");
    return 1;
}

static struct { int place, dock; float s; gy__ir in_r; int ok_kind[4]; char err[256]; } P1F;
static void df_scene(void) {
    gy_item pn[2] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    float sz[2] = { 0, 0 }, pos = 0, s2 = 0;
    gy_begin();
    gy__c.error[0] = 0;
    switch (P1F.place) {
    case 0: gy_panel_begin(); break;
    case 1: gy_tree("tr"); break;
    case 2: gy_scroll_begin("sc", 200); break;
    default: gy_popup_begin("pp", (gy_rect){ 20, 20, 300, 200 }); break;
    }
    if (P1F.dock) { gy_dock_begin("rd", GY_SIDE_LEFT, &P1F.s, 0); memcpy(P1F.err, gy_last_error(), sizeof P1F.err - 1); }
    gy_button("In"); P1F.in_r = gy__c.last;
    if (P1F.dock) gy_dock_end();
    switch (P1F.place) {
    case 0: gy_panel_end(); break;
    case 1: gy_tree_end(); break;
    case 2: gy_scroll_end(); break;
    default: gy_popup_end(); break;
    }
    gy_row(0, NULL);
    gy_split("sp", GY_V, &pos, 200);           /* the places a dock is taken: a split pane, a splitn pane, another dock (and a tile, below) */
    gy_dock_begin("a1", GY_SIDE_LEFT, &s2, 0); P1F.ok_kind[0] = GY__L.kind; gy_dock_end();
    gy_pane();
    gy_splitn("sn", GY_H, 2, sz, pn);
    gy_dock_begin("a2", GY_SIDE_TOP, &s2, 0); P1F.ok_kind[1] = GY__L.kind;
    gy_dock_begin("a3", GY_SIDE_LEFT, &s2, 0); P1F.ok_kind[2] = GY__L.kind; gy_dock_end();
    gy_dock_end();
    gy_split_end();
    gy_split_end();
    if (gy_tile("T")) { gy_dock_begin("a4", GY_SIDE_TOP, &s2, 0); P1F.ok_kind[3] = GY__L.kind; gy_dock_end(); }
    gy_end();
}
static int t_p1_dock_refuse(void) {
    static const char *const where[4] = { "a panel", "a tree", "a scroll region", "a popup" };
    static gy__inst a[4096];
    int p, na, k;
    gy__ir ra;
    for (p = 0; p < 4; p++) {
        gy_shutdown();
        if (!p1_open(600, 600, 1)) return 0;
        memset(&P1F, 0, sizeof P1F); P1F.place = p;
        gy__state(gy__hash("tr", 0))->i0 = 1; gy_popup_open("pp");
        frames(df_scene, 2);
        na = gy__mini(gy__c.ninst, 4096); memcpy(a, gy__c.inst, sizeof(gy__inst) * (size_t)na); ra = P1F.in_r;
        P1F.dock = 1; df_scene();
        CHECK(strstr(P1F.err, "rd: not inside a scroll region, panel, tree or popup") != NULL, "a dock in %s: error [%s]", where[p], P1F.err);
        CHECK(gy__c.ninst == na && !memcmp(a, gy__c.inst, sizeof(gy__inst) * (size_t)na), "a refused dock in %s changed the draw list (%d instances, %d without)", where[p], gy__c.ninst, na);
        CHECK(p1_req(ra, P1F.in_r), "a refused dock in %s moved its widget", where[p]);
        for (k = 0; k < 4; k++) CHECK(P1F.ok_kind[k] == GY__L_DOCK, "a dock in %s was refused", k == 0 ? "a split pane" : k == 1 ? "a splitn pane" : k == 2 ? "another dock" : "a tile");
    }
    LOG("refused in a panel, a tree, a scroll region and a popup (no instance, same layout); taken in a pane, a splitn pane, a dock, a tile; ");
    return 1;
}

static struct { float size, size2; int side, lock2; gy__ir strip, strip2; } P1G;
static void dg_scene(void) {
    gy_begin();
    gy_dock_begin("side", GY_SIDE_LEFT | P1G.side, &P1G.size, 120);
    P1G.strip = gy__c.clips[GY__L.clip];
    gy_text("files");
    gy_dock_end();
    if (P1G.lock2) { gy_dock_begin("other", GY_SIDE_RIGHT | GY_DOCK_LOCK, &P1G.size2, 120); P1G.strip2 = gy__c.clips[GY__L.clip]; gy_dock_end(); }
    gy_text("the rest");
    gy_end();
}
static void dg_drag(int x0, int y, int x1) {
    tick(1000);                                /* never a double-click with the press before */
    gy_input_mouse(x0, y); dg_scene(); dg_scene();
    gy_input_button(0, 1); dg_scene();
    gy_input_mouse(x1, y); dg_scene(); dg_scene();
    gy_input_button(0, 0); dg_scene();
    gy_input_mouse(-100, -100); dg_scene();
}
static int dg_handle_x(void) { return P1G.strip.x + P1G.strip.w + gy__c.rs.split / 2; }
static int t_p1_dock_drag(void) {
    int i;
    if (!p1_open(800, 500, 1.25f)) return 0;
    memset(&P1G, 0, sizeof P1G); P1G.size = 200;
    frames(dg_scene, 2);
    CHECK(P1G.strip.w == 250, "200 DIPs at 1.25 is %d px", P1G.strip.w);
    dg_drag(dg_handle_x(), 200, dg_handle_x() + 60);
    CHECK(P1G.size == 248 && P1G.strip.w == 310, "a drag of +60 px at 1.25: *size %.3f (want 248), strip %d", (double)P1G.size, P1G.strip.w);
    tick(1000);
    click_at(dg_scene, dg_handle_x(), 200); click_at(dg_scene, dg_handle_x(), 200);
    CHECK(P1G.size == 120, "a double-click left *size at %.3f (want def 120)", (double)P1G.size);
    gy_input_mouse(-100, -100); dg_scene();
    key(dg_scene, 0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == (gy__hash("side", 0) ^ 0xD0C4u), "Tab did not reach the handle");
    for (i = 0; i < 3; i++) { key(dg_scene, 0, GY_KEY_RIGHT); CHECK(P1G.strip.w == gy__rnd(P1G.size * 1.25f), "after Right %d the strip is %d, *size %.3f", i + 1, P1G.strip.w, (double)P1G.size); }
    CHECK(P1G.size == 144, "Right x3: *size %.3f (want 144)", (double)P1G.size);
    key(dg_scene, GY_MOD_SHIFT, GY_KEY_RIGHT);
    CHECK(P1G.size == 145 && P1G.strip.w == gy__rnd(145 * 1.25f), "Shift+Right: *size %.3f (want 145), strip %d", (double)P1G.size, P1G.strip.w);
    LOG("drag +60 px = +48 DIPs, double-click back to def, keys +8 and +1 DIPs; ");
    return 1;
}
static int t_p1_dock_lock(void) {
    float keep;
    const gy_test_text *tx;
    int i, n, said = 0;
    if (!p1_open(800, 500, 1)) return 0;
    memset(&P1G, 0, sizeof P1G); P1G.size = 200; P1G.side = GY_DOCK_LOCK;
    frames(dg_scene, 2);
    keep = P1G.size;
    dg_drag(dg_handle_x(), 200, dg_handle_x() + 60);
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) if (strstr(tx[i].s, "Locked: side")) said = 1;
    CHECK(said, "no \"Locked: side\" after a press on the locked handle");
    tick(1000); click_at(dg_scene, dg_handle_x(), 200); click_at(dg_scene, dg_handle_x(), 200);
    key(dg_scene, 0, GY_KEY_TAB); key(dg_scene, 0, GY_KEY_RIGHT);
    CHECK(!memcmp(&keep, &P1G.size, sizeof keep), "the locked dock moved: %.3f -> %.3f", (double)keep, (double)P1G.size);
    CHECK(gy__c.nkf == 0, "the locked handle is in the Tab walk (%d)", gy__c.nkf);
    P1G.side = 0; P1G.lock2 = 1; P1G.size2 = 100;
    gy_layout_lock(1); frames(dg_scene, 2);
    keep = P1G.size;
    dg_drag(dg_handle_x(), 200, dg_handle_x() + 60);
    CHECK(!memcmp(&keep, &P1G.size, sizeof keep), "gy_layout_lock(1) did not lock the dock");
    gy_layout_lock(0); frames(dg_scene, 2);
    dg_drag(dg_handle_x(), 200, dg_handle_x() + 60);
    CHECK(P1G.size == keep + 60, "gy_layout_lock(0) did not free the dock (%.3f)", (double)P1G.size);
    keep = P1G.size2;
    {   int hx = P1G.strip2.x - gy__c.rs.split / 2; dg_drag(hx, 200, hx - 50); }
    CHECK(!memcmp(&keep, &P1G.size2, sizeof keep), "gy_layout_lock(0) freed a GY_DOCK_LOCK dock");
    LOG("the locked dock refuses drag, keys and double-click, and says so; the layout lock locks the others; ");
    return 1;
}

static struct { float size; gy__ir strip, area, root; } P1Q;
static void dq_scene(void) {
    gy_begin();
    gy_dock_begin("top", GY_SIDE_TOP, &P1Q.size, 0);
    P1Q.strip = gy__c.clips[GY__L.clip];
    gy_text("toolbar");
    gy_dock_end();
    P1Q.area = gy__c.dock_area; P1Q.root = GY__L.area;
    gy_text("the rest");
    gy_end();
}
static int t_p1_dock_small(void) {
    gy__ir s0, a0, r0;
    float keep;
    int h;
    if (!p1_open(400, 400, 1)) return 0;
    memset(&P1Q, 0, sizeof P1Q); P1Q.size = 3 * 28;
    frames(dq_scene, 2);
    s0 = P1Q.strip; a0 = P1Q.area; r0 = P1Q.root; keep = P1Q.size;
    h = 2 * gy__c.rs.row_h + gy__c.rs.split - 5;
    gy_offscreen(400, h + gy__c.rs.pad); frames(dq_scene, 2);
    CHECK(P1Q.area.h == gy__c.rs.row_h && P1Q.strip.h == h - gy__c.rs.row_h - gy__c.rs.split, "an area of 2 rows + gap - 5: rest %d (want %d), strip %d (want %d)", P1Q.area.h, gy__c.rs.row_h, P1Q.strip.h, h - gy__c.rs.row_h - gy__c.rs.split);
    CHECK(!memcmp(&keep, &P1Q.size, sizeof keep), "*size changed because the area is small");
    gy_offscreen(400, 20 + gy__c.rs.pad); frames(dq_scene, 2);
    CHECK(P1Q.strip.h == 0 && P1Q.area.h == 20, "an area under one row: strip %d, rest %d (want 0, 20)", P1Q.strip.h, P1Q.area.h);
    gy_offscreen(400, 400); frames(dq_scene, 2);
    CHECK(p1_req(s0, P1Q.strip) && p1_req(a0, P1Q.area) && p1_req(r0, P1Q.root) && !memcmp(&keep, &P1Q.size, sizeof keep), "grown back: the rects differ from before");
    LOG("the rest keeps one row, the strip gives way and comes back; ");
    return 1;
}

static struct { float size; int lock, tiles; gy__ir strip, rest, side_tile; } P1Z;
static void dz_scene(void) {
    gy_begin();
    gy_dock_begin("left", GY_SIDE_LEFT | (P1Z.lock ? GY_DOCK_LOCK : 0), &P1Z.size, 0);
    P1Z.strip = gy__c.clips[GY__L.clip];
    gy_text("dock");
    gy_dock_end();
    P1Z.rest = gy__c.dock_area;
    if (P1Z.tiles) {
        if (gy_tile("Side")) gy_text("side");
        if (gy_tile("Main")) gy_text("main");
        if (gy_tile("Log")) gy_text("log");
        { int l = l1_leaf("Side"); if (l >= 0) P1Z.side_tile = gy__c.tn[l].r; }
    } else gy_text("rest");
    gy_end();
}
static int dz_has_note(void) { const gy_test_text *t; int n = gy_test_texts(&t), i; for (i = 0; i < n; i++) if (strstr(t[i].s, "too small")) return 1; return 0; }
static int dz_run(int tiles) {
    gy__ir s0, r0;
    float keep;
    int w_mid, w_small, hi;
    float s_mid;
    gy_shutdown();
    if (!p1_open(1000, 500, 1)) return 0;
    memset(&P1Z, 0, sizeof P1Z); P1Z.size = 400; P1Z.lock = 1; P1Z.tiles = tiles;
    if (tiles) gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE });
    frames(dz_scene, 4);
    CHECK(gy_scale() == 1 && P1Z.strip.w == 400, "at 1000: scale %.2f, strip %d", (double)gy_scale(), P1Z.strip.w);
    s0 = P1Z.strip; r0 = P1Z.rest; keep = P1Z.size;
    {   int need = gy__c.dock_lock_w + (gy__c.troot >= 0 ? gy__tneed(gy__c.troot, GY_H) : gy__c.rs.row_h);
        w_mid = need * 9 / 10 + gy__c.rs.pad; w_small = need * 6 / 10; }
    gy_offscreen(w_mid, 500); frames(dz_scene, 4);
    CHECK(gy_scale() < 1 && gy_scale() >= 0.75f && P1Z.strip.w == gy__rnd(400 * gy_scale()) && gy__c.giveway == 1 && !dz_has_note(),
          "at %d: scale %.3f, strip %d (want %d), giveway %.3f, note %d", w_mid, (double)gy_scale(), P1Z.strip.w, gy__rnd(400 * gy_scale()), (double)gy__c.giveway, dz_has_note());
    s_mid = gy_scale();
    gy_offscreen(w_small, 500); frames(dz_scene, 4);
    hi = (gy__c.w - gy__c.rs.pad) - gy__c.rs.row_h - gy__c.rs.split;
    CHECK(gy_scale() == 0.75f && gy__c.giveway < 1 && dz_has_note(), "at %d: scale %.3f, giveway %.3f, note %d", w_small, (double)gy_scale(), (double)gy__c.giveway, dz_has_note());
    CHECK(P1Z.strip.w == gy__mini(gy__rnd(400 * 0.75f * gy__c.giveway), hi) && P1Z.rest.w >= (tiles ? 0 : gy__c.rs.row_h), "at %d: strip %d (want min(%d, %d)), rest %d", w_small, P1Z.strip.w, gy__rnd(400 * 0.75f * gy__c.giveway), hi, P1Z.rest.w);
    if (tiles) CHECK(P1Z.side_tile.w == (int)(200 * gy__c.scale * gy__c.giveway + 0.5f), "the locked tile is %d px, want %d (the same give-way)", P1Z.side_tile.w, (int)(200 * gy__c.scale * gy__c.giveway + 0.5f));
    LOG("%s: %d -> scale %.2f; %d -> scale 0.75, giveway %.3f, strip %d; ", tiles ? "with tiles" : "alone", w_mid, (double)s_mid, w_small, (double)gy__c.giveway, P1Z.strip.w);
    gy_offscreen(1000, 500); frames(dz_scene, 6);
    CHECK(gy_scale() == 1 && p1_req(s0, P1Z.strip) && p1_req(r0, P1Z.rest) && !memcmp(&keep, &P1Z.size, sizeof keep), "grown back: scale %.3f, strip %d", (double)gy_scale(), P1Z.strip.w);
    return 1;
}
/* p1_dock_order (Master Control, 2026-11-30): the user's order under a locked root dock, at every width
   from roomy to far too small: the UI scale goes down to the 75 % floor first, and only then do the
   locked sizes (the dock and a locked tile) give way, in proportion. A sweep, not two sample widths */
static int t_p1_dock_order(void) {
    int w, need, steps = 0, floor_w = -1, give_w = -1;
    gy_shutdown();
    if (!p1_open(1000, 500, 1)) return 0;
    memset(&P1Z, 0, sizeof P1Z); P1Z.size = 400; P1Z.lock = 1; P1Z.tiles = 1;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = GY_LOCK_SIZE });
    frames(dz_scene, 4);
    need = gy__c.dock_lock_w + gy__tneed(gy__c.troot, GY_H) + gy__c.rs.pad;
    for (w = need + 40; w >= need * 4 / 10; w -= 7) {
        float sc, gw;
        gy_offscreen(w, 500); frames(dz_scene, 4);
        sc = gy_scale(); gw = gy__c.giveway; steps++;
        CHECK(sc >= 0.75f && sc <= 1, "at %d: scale %.3f", w, (double)sc);
        CHECK(gw >= 1 || sc == 0.75f, "at %d the locked sizes give way (%.3f) while the scale is still %.3f", w, (double)gw, (double)sc);
        if (gw >= 1) CHECK(P1Z.strip.w == gy__rnd(400 * sc) && P1Z.side_tile.w == (int)(200 * gy__c.scale + 0.5f),
                           "at %d (scale %.3f, no give-way) the dock is %d px, the tile %d px, want %d, %d", w, (double)sc, P1Z.strip.w, P1Z.side_tile.w, gy__rnd(400 * sc), (int)(200 * gy__c.scale + 0.5f));
        else {
            int hi = (gy__c.w - gy__c.rs.pad) - gy__c.rs.row_h - gy__c.rs.split;
            CHECK(P1Z.strip.w == gy__mini(gy__rnd(400 * 0.75f * gw), hi) && P1Z.side_tile.w == (int)(200 * gy__c.scale * gw + 0.5f),
                  "at %d (give-way %.3f) the dock is %d px, the tile %d px: not in proportion", w, (double)gw, P1Z.strip.w, P1Z.side_tile.w);
        }
        if (sc == 0.75f && floor_w < 0) floor_w = w;
        if (gw < 1 && give_w < 0) give_w = w;
    }
    CHECK(floor_w > 0 && give_w > 0 && give_w <= floor_w, "the floor came at %d, the give-way at %d", floor_w, give_w);
    LOG("%d widths from %d down: the scale reached 75 %% at %d, the locked sizes gave way from %d on, in proportion; ", steps, need + 40, floor_w, give_w);
    gy_offscreen(1000, 500); frames(dz_scene, 6);
    return 1;
}
static int t_p1_dock_too_small(void) {
    int hi;
    if (!dz_run(0) || !dz_run(1)) return 0;
    gy_shutdown();                             /* unlocked: no zoom, the rest wins */
    if (!p1_open(1000, 500, 1)) return 0;
    memset(&P1Z, 0, sizeof P1Z); P1Z.size = 400;
    frames(dz_scene, 2);
    gy_offscreen(250, 500); frames(dz_scene, 4);
    hi = (gy__c.w - gy__c.rs.pad) - gy__c.rs.row_h - gy__c.rs.split;
    CHECK(gy_scale() == 1 && P1Z.strip.w == hi, "an unlocked dock at 250: scale %.3f, strip %d (want 1, %d)", (double)gy_scale(), P1Z.strip.w, hi);
    return 1;
}

static struct { int docks, lockside, after; float tb, sb, x; gy__ir tool, status; char err[256]; int n0, n1; } P1J;
static void dj_scene(void) {
    static const float w1[1] = { -1 };
    gy_begin();
    gy__c.error[0] = 0;
    if (P1J.after == 2) gy_text("root text");
    if (P1J.after == 3) { gy_row(1, w1); gy_button("root button"); }
    if (P1J.after == 1) gy_tile("a tile name that is far too long to be a tile, longer than the sixty-three bytes allowed");
    if (P1J.after) {
        P1J.n0 = gy__c.ninst; gy_dock_begin("late", GY_SIDE_TOP, &P1J.x, 0); P1J.n1 = gy__c.ninst;
        memcpy(P1J.err, gy_last_error(), sizeof P1J.err - 1); gy_dock_end();
    }
    if (P1J.docks) {
        gy_dock_begin("tool", GY_SIDE_TOP | GY_DOCK_FIXED, &P1J.tb, 0); P1J.tool = gy__c.clips[GY__L.clip]; gy_button("Open"); gy_dock_end();
        if (P1J.docks == 2) { gy_dock_begin("lside", GY_SIDE_LEFT, &P1J.x, 0); gy_dock_end(); }
        gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &P1J.sb, 0); P1J.status = gy__c.clips[GY__L.clip]; gy_text("Ready"); gy_dock_end();
    }
    if (gy_tile("Side")) gy_text("side");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) gy_text("log");
    gy_end();
}
static int dj_open(int docks, int lock) {
    gy_shutdown();
    if (!p1_open(900, 600, 1)) return 0;
    memset(&P1J, 0, sizeof P1J); P1J.docks = docks;
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = lock });
    frames(dj_scene, 3);
    return 1;
}
static int t_p1_dock_tiles(void) {
    char with[1024], without[1024];
    int n, top = 1 << 30, bottom = 0, left = 1 << 30, right = 0, lmin_w, lmin_h, k;
    if (!dj_open(1, 0)) return 0;
    for (n = 0; n < GY__TNODES; n++) {
        gy__tnode *t = &gy__c.tn[n];
        if (!t->used || !t->leaf) continue;
        top = gy__mini(top, t->r.y); bottom = gy__maxi(bottom, t->r.y + t->r.h);
        left = gy__mini(left, t->r.x); right = gy__maxi(right, t->r.x + t->r.w);
    }
    CHECK(top == P1J.tool.y + P1J.tool.h + gy__c.rs.split, "the top tile starts at %d, the toolbar ends at %d", top, P1J.tool.y + P1J.tool.h);
    CHECK(bottom == P1J.status.y - gy__c.rs.split, "the bottom tile ends at %d, the status bar starts at %d", bottom, P1J.status.y);
    CHECK(left == gy__c.rs.pad / 2 && right == gy__c.w - gy__c.rs.pad / 2, "the tiles' sides are %d and %d, want %d and %d", left, right, gy__c.rs.pad / 2, gy__c.w - gy__c.rs.pad / 2);
    gy_tiles_save(with, sizeof with);
    if (!dj_open(0, 0)) return 0;
    gy_tiles_save(without, sizeof without);
    CHECK(!strcmp(with, without), "the saved layout differs with docks: [%s] [%s]", with, without);
    if (!dj_open(0, GY_LOCK_SIZE)) return 0;
    lmin_w = gy__c.lmin_w; lmin_h = gy__c.lmin_h;
    if (!dj_open(1, GY_LOCK_SIZE)) return 0;
    CHECK(gy__c.lmin_w == lmin_w && gy__c.lmin_h == lmin_h + 2 * (P1J.tool.h + gy__c.rs.split), "the smallest window: %dx%d with docks, %dx%d without (want +%d high)", gy__c.lmin_w, gy__c.lmin_h, lmin_w, lmin_h, 2 * (P1J.tool.h + gy__c.rs.split));
    for (k = 1; k <= 3; k++) {                 /* refused after a tile, a root text, a root row */
        if (!dj_open(1, 0)) return 0;
        P1J.after = k; dj_scene();
        CHECK(strstr(P1J.err, "late: a root dock must come before") && P1J.n0 == P1J.n1, "a root dock after %s: error [%s], %d instances", k == 1 ? "gy_tile" : k == 2 ? "a root text" : "a root row", P1J.err, P1J.n1 - P1J.n0);
    }
    if (!dj_open(2, 0)) return 0;
    CHECK(gy_last_error()[0] == 0 || !strstr(gy_last_error(), "root dock"), "TOP, LEFT, BOTTOM in a row were refused: %s", gy_last_error());
    LOG("tiles fill exactly what the docks leave; the line and the minimum window as the spec says; late root docks refused; ");
    return 1;
}

/* --- p1_splitn: N panes fill exactly; a drag moves what 2.5 says and nothing else ------------------------ */
static struct { int n, lockall, ilock; float sizes[16]; gy_item pn[16]; gy__ir pane[16], area; } P1X;
static void sx_scene(void) {
    gy_begin();
    gy_splitn("sx", GY_H | (P1X.lockall ? GY_SPLIT_LOCK : 0), P1X.n, P1X.sizes, P1X.pn);
    memcpy(P1X.pane, gy__c.sn[gy__c.nsn - 1].pane, sizeof(gy__ir) * (size_t)P1X.n);
    gy_text("pane 0");
    {   int k; for (k = 1; k < P1X.n; k++) { gy_pane_next(); gy_text("pane %d", k); } }
    gy_split_end();
    gy_end();
}
static void sx_seven(void) {
    P1X.n = 7;
    P1X.pn[0] = GY_ITEM_MM(GY_PX, 200, 120, 0); P1X.pn[1] = GY_ITEM_MM(GY_STRETCH, 1, 60, 0); P1X.pn[2] = GY_ITEM(GY_STRETCH, 2);
    P1X.pn[3] = GY_ITEM(GY_PCT, 15); P1X.pn[4] = GY_ITEM(GY_PX, 120); P1X.pn[5] = GY_ITEM(GY_STRETCH, 1); P1X.pn[6] = GY_ITEM(GY_PX, 160);
}
static int sx_mid(int k) { return P1X.pane[k].x + P1X.pane[k].w + gy__c.rs.split / 2; }
static void sx_drag(int k, int d) {
    int x = sx_mid(k), y = P1X.pane[0].y + 20;
    tick(1000);
    gy_input_mouse(x, y); sx_scene();
    gy_input_button(0, 1); sx_scene();
    gy_input_mouse(x + d, y); sx_scene(); sx_scene();
    gy_input_button(0, 0); sx_scene();
    gy_input_mouse(-100, -100); sx_scene();
}
static int sx_cover(const char *what) {
    int k, GG = gy__c.rs.split;
    for (k = 1; k < P1X.n; k++) CHECK(P1X.pane[k].x == P1X.pane[k - 1].x + P1X.pane[k - 1].w + GG, "%s: panes %d and %d are not one divider apart", what, k - 1, k);
    CHECK(P1X.pane[0].x == gy__c.rs.pad && P1X.pane[P1X.n - 1].x + P1X.pane[P1X.n - 1].w == gy__c.w - gy__c.rs.pad, "%s: the panes do not cover the area", what);
    return 1;
}
static long long sx_q(int k) { return P1X.sizes[k] != 0 ? (long long)gy__wq(P1X.sizes[k]) : (long long)gy__wq(P1X.pn[k].v); }
static int sx_case(int k, int d, int kind, const char *what) {   /* kind: 'A', 'B' or 'C'; one drag, then the rules */
    gy__ir before[16];
    float sz[16];
    long long pair = sx_q(k) + sx_q(k + 1);
    int j, moved = 0;
    memcpy(before, P1X.pane, sizeof before); memcpy(sz, P1X.sizes, sizeof sz);
    sx_drag(k, d);
    if (!sx_cover(what)) return 0;
    for (j = 0; j < P1X.n; j++) if (j != k && j != k + 1) CHECK(!memcmp(&sz[j], &P1X.sizes[j], sizeof sz[j]), "%s: sizes[%d] was written", what, j);
    if (kind == 'A' || kind == 'B') {
        CHECK(P1X.pane[k].w == before[k].w + d && P1X.pane[k + 1].w == before[k + 1].w - d, "%s: the pair is %d/%d, want %d/%d", what, P1X.pane[k].w, P1X.pane[k + 1].w, before[k].w + d, before[k + 1].w - d);
        for (j = 0; j < P1X.n; j++) if (j != k && j != k + 1) CHECK(P1X.pane[j].w == before[j].w, "%s: pane %d moved (%d -> %d)", what, j, before[j].w, P1X.pane[j].w);
        if (kind == 'B') {
            CHECK((double)P1X.sizes[k] * 65536.0 == (double)(long long)((double)P1X.sizes[k] * 65536.0) && sx_q(k) + sx_q(k + 1) == pair, "%s: the weights are not whole 1/65536 steps or their sum moved (%lld, was %lld)", what, sx_q(k) + sx_q(k + 1), pair);
        }
    } else {
        int st = P1X.pn[k].unit == GY_STRETCH ? k : k + 1, fx = st == k ? k + 1 : k, tfx = fx == k ? before[k].w + d : before[k + 1].w - d, tst = st == k ? before[k].w + d : before[k + 1].w - d;
        CHECK(P1X.pane[fx].w == tfx, "%s: the PX / PCT pane is %d, want %d", what, P1X.pane[fx].w, tfx);
        CHECK(abs(P1X.pane[st].w - tst) <= 1, "%s: the stretch pane is %d, want %d within 1", what, P1X.pane[st].w, tst);
        for (j = 0; j < P1X.n; j++) {
            if (j == k || j == k + 1) continue;
            if (P1X.pn[j].unit == GY_STRETCH) { CHECK(abs(P1X.pane[j].w - before[j].w) <= 1, "%s: stretch pane %d moved %d px", what, j, P1X.pane[j].w - before[j].w); moved += P1X.pane[j].w != before[j].w; }
            else CHECK(P1X.pane[j].w == before[j].w, "%s: PX / PCT pane %d moved", what, j);
        }
        LOG("%s: %d other stretch panes moved by 1 px; ", what, moved);
    }
    return 1;
}
static int t_p1_splitn(void) {
    int i, sc;
    unsigned rng = 0x5117u;
    if (!p1_open(1216, 200, 1)) return 0;
    memset(&P1X, 0, sizeof P1X); sx_seven();
    for (i = 0; i < 30; i++) {                 /* 30 widths: cover exactly, mins kept, stretch = min + share */
        int W = 900 + i * 31, k, F, avail, sum = 0, sh = 0, em = gy__px(40.0f / 15);
        gy_offscreen(W + 16, 200); frames(sx_scene, 2);
        if (!sx_cover("a width")) return 0;
        avail = W - 6 * gy__c.rs.split;
        for (k = 0; k < 7; k++) {
            int mn = P1X.pn[k].min > 0 ? gy__rnd(P1X.pn[k].min) : em, b;
            CHECK(P1X.pane[k].w >= mn, "at %d pane %d is %d px, under its min %d", W, k, P1X.pane[k].w, mn);
            b = P1X.pn[k].unit == GY_PX ? gy__maxi(gy__rnd(P1X.pn[k].v), mn) : P1X.pn[k].unit == GY_PCT ? gy__maxi(gy__rndd(15.0 * avail / 100.0), mn) : mn;
            sum += b;
            if (P1X.pn[k].unit == GY_STRETCH) sh += P1X.pane[k].w - mn; else CHECK(P1X.pane[k].w == b, "at %d pane %d is %d, want %d", W, k, P1X.pane[k].w, b);
        }
        F = avail - sum;
        CHECK(sh == F, "at %d the stretch shares add to %d, F is %d", W, sh, F);
    }
    for (sc = 0; sc < 2; sc++) {
        float s = sc ? 1.25f : 1;
        gy_shutdown();
        if (!p1_open(sc ? 1520 : 1216, 200, s)) return 0;
        memset(&P1X, 0, sizeof P1X); sx_seven();
        frames(sx_scene, 3);
        if (!sx_case(1, 50, 'B', "B +50") || !sx_case(1, -37, 'B', "B -37") || !sx_case(1, 1, 'B', "B +1") || !sx_case(1, -1, 'B', "B -1")) return 0;
        if (!sx_case(3, 40, 'A', "A +40") || !sx_case(3, -25, 'A', "A -25")) return 0;
        if (!sx_case(4, -30, 'C', "C -30")) return 0;
    }
    {   gy__ir keep[16]; float ks[16]; int k;   /* a resize moves stretch panes by weight, PX panes not at all; back: byte-equal */
        memcpy(keep, P1X.pane, sizeof keep); memcpy(ks, P1X.sizes, sizeof ks);
        gy_offscreen(1520 * 3 / 2, 200); frames(sx_scene, 2);
        for (k = 0; k < 7; k++) if (P1X.pn[k].unit == GY_PX) CHECK(P1X.pane[k].w == keep[k].w, "a resize moved PX pane %d", k);
        gy_offscreen(1520, 200); frames(sx_scene, 2);
        CHECK(!memcmp(keep, P1X.pane, sizeof(gy__ir) * 7) && !memcmp(ks, P1X.sizes, sizeof ks), "resized away and back: the panes or sizes[] differ");
    }
    for (i = 0; i < 200; i++) {                /* the fuzz: dividers 1 and 3, the byte-equal rule after every drag */
        gy__ir before[16]; int k, d, j;
        rng = rng * 1103515245u + 12345u; k = (rng >> 16) & 1 ? 3 : 1;
        rng = rng * 1103515245u + 12345u; d = (int)((rng >> 16) % 81) - 40;
        memcpy(before, P1X.pane, sizeof before);
        sx_drag(k, d);
        for (j = 0; j < 7; j++) if (j != k && j != k + 1) CHECK(P1X.pane[j].w == before[j].w, "fuzz drag %d (divider %d by %d): pane %d moved", i, k, d, j);
        CHECK(P1X.pane[k].w + P1X.pane[k + 1].w == before[k].w + before[k + 1].w, "fuzz drag %d: the pair's sum changed", i);
    }
    tick(1000); click_at(sx_scene, sx_mid(2), P1X.pane[0].y + 20); click_at(sx_scene, sx_mid(2), P1X.pane[0].y + 20);
    for (i = 0; i < 7; i++) CHECK(P1X.sizes[i] == 0, "a double-click left sizes[%d] = %.3f", i, (double)P1X.sizes[i]);
    {   /* the weight cap: 1, 100, 120; an app weight of 200 is 127 */
        float pre;
        gy_shutdown();
        if (!p1_open(1216, 200, 1)) return 0;
        memset(&P1X, 0, sizeof P1X); P1X.n = 3;
        P1X.pn[0] = GY_ITEM(GY_STRETCH, 1); P1X.pn[1] = GY_ITEM(GY_STRETCH, 1); P1X.pn[2] = GY_ITEM(GY_STRETCH, 1);
        P1X.sizes[0] = 1; P1X.sizes[1] = 200; P1X.sizes[2] = 120;
        frames(sx_scene, 2);
        CHECK(sx_q(1) == 127 * 65536, "a weight of 200 gives q %lld, want the cap", sx_q(1));
        P1X.sizes[1] = 100; frames(sx_scene, 2);
        {   gy__ir p0 = P1X.pane[0]; long long pair = sx_q(1) + sx_q(2);
            sx_drag(1, 900);
            CHECK(sx_q(1) == 127 * 65536 && sx_q(1) + sx_q(2) == pair && p1_req(p0, P1X.pane[0]), "a drag far right: q1 %lld (want the cap), the pair %lld (was %lld)", sx_q(1), sx_q(1) + sx_q(2), pair);
            for (i = 0; i < 3; i++) { pre = P1X.sizes[i]; CHECK((long long)gy__wq(pre) == (long long)((double)pre * 65536.0 + 0.5), "weight %d read back gives another q", i); }
        }
    }
    LOG("30 widths covered exactly; cases A and B exact, C within 1 px; resize and back byte-equal; 200 fuzz drags; the cap holds; ");
    return 1;
}

static int t_p1_splitn_lock(void) {
    float keep[16], k1;
    const gy_test_text *tx;
    int i, n, said = 0;
    if (!p1_open(1016, 200, 1)) return 0;
    memset(&P1X, 0, sizeof P1X); P1X.n = 3; P1X.lockall = 1;
    for (i = 0; i < 3; i++) P1X.pn[i] = GY_ITEM(GY_STRETCH, 1);
    frames(sx_scene, 2);
    memcpy(keep, P1X.sizes, sizeof keep);
    sx_drag(0, 40); sx_drag(1, -40);
    CHECK(!memcmp(keep, P1X.sizes, sizeof keep), "a GY_SPLIT_LOCK split moved");
    n = gy_test_texts(&tx);
    for (i = 0; i < n; i++) if (strstr(tx[i].s, "Locked: sx")) said = 1;
    CHECK(said, "no refusal text");
    gy_shutdown();
    if (!p1_open(1016, 200, 1)) return 0;
    memset(&P1X, 0, sizeof P1X); P1X.n = 4;
    P1X.pn[0] = GY_ITEM(GY_STRETCH, 1); P1X.pn[1] = GY_ITEM_ALL(GY_PX, 300, 0, 0, 0, GY_ITEM_LOCK, 0); P1X.pn[2] = GY_ITEM(GY_STRETCH, 1); P1X.pn[3] = GY_ITEM(GY_STRETCH, 1);
    frames(sx_scene, 2);
    memcpy(keep, P1X.sizes, sizeof keep);
    sx_drag(0, 30); sx_drag(1, -30);
    CHECK(!memcmp(keep, P1X.sizes, sizeof keep), "a divider beside the locked pane moved");
    sx_drag(2, 30);
    CHECK(P1X.sizes[2] != 0 && P1X.sizes[3] != 0 && P1X.sizes[1] == 0, "divider 2 did not move (or the locked entry was written)");
    k1 = P1X.sizes[1];
    gy_offscreen(316, 200); frames(sx_scene, 2);
    CHECK(P1X.pane[1].w < 300 && gy__c.sn_give, "the window is too small, but the locked pane is %d px (give %d)", P1X.pane[1].w, gy__c.sn_give);
    sx_drag(2, 10); sx_drag(2, -10);
    tick(1000); click_at(sx_scene, sx_mid(0), P1X.pane[0].y + 20); click_at(sx_scene, sx_mid(0), P1X.pane[0].y + 20);
    tick(1000); click_at(sx_scene, sx_mid(2), P1X.pane[0].y + 20); click_at(sx_scene, sx_mid(2), P1X.pane[0].y + 20);
    CHECK(!memcmp(&k1, &P1X.sizes[1], sizeof k1), "the locked pane's entry was written");
    gy_offscreen(1016, 200); frames(sx_scene, 2);
    CHECK(P1X.pane[1].w == 300, "grown back, the locked pane is %d px", P1X.pane[1].w);
    LOG("locks hold: the whole split, the two dividers beside a locked pane, its entry under give-way; ");
    return 1;
}

/* --- p1_scales: everything scales (D1) -------------------------------------------------------------------- */
static struct { float tb, side, sizes[3]; gy__ir cell[6], strip[2], pane[3]; uint32_t folded; } P1Y;
static void sy_scene(void) {
    gy_item it[6] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2), GY_ITEM(GY_STRETCH, 1), GY_ITEM_FOLD(GY_AUTO, 0, 3), GY_ITEM(GY_PX, 60) };
    gy_item pn[3] = { GY_ITEM_MM(GY_PX, 120, 80, 0), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_PCT, 25) };
    static const char *const lab[6] = { "New", "Open", "Save", NULL, "Export", "Quit" };
    int k;
    gy_begin();
    gy_dock_begin("tb", GY_SIDE_TOP | GY_DOCK_FIXED, &P1Y.tb, 0); P1Y.strip[0] = gy__c.clips[GY__L.clip];
    gy_items_begin("sy", 6, it, 0);
    P1Y.folded = 0;
    for (k = 0; k < 6; k++) { if (lab[k]) gy_button(lab[k]); else gy_spacer(); P1Y.cell[k] = gy__c.last; P1Y.folded |= (uint32_t)gy_item_folded() << k; }
    gy_items_end();
    gy_dock_end();
    gy_dock_begin("side", GY_SIDE_LEFT, &P1Y.side, 100); P1Y.strip[1] = gy__c.clips[GY__L.clip]; gy_text("Files"); gy_dock_end();
    gy_splitn("sy3", GY_H, 3, P1Y.sizes, pn);
    for (k = 0; k < 3; k++) P1Y.pane[k] = gy__c.sn[gy__c.nsn - 1].pane[k];
    gy_text("one"); gy_pane_next(); gy_text("two"); gy_pane_next(); gy_text("three");
    gy_split_end();
    gy_end();
}
static int sy_run(float s, gy_rect *out, uint32_t *folded) {
    gy_theme t;
    int k;
    gy_shutdown();
    if (!open_at((int)(460 * s), (int)(300 * s))) return 0;
    t = even_theme();                          /* every size a multiple of 4 px at 16 px: whole px at 1.25, 1.5 and 2 */
    t.gap = 8.0f / 16; t.split = 8.0f / 16; t.button_w = 24.0f / 16; t.track = 8.0f / 16; t.scroll = 12.0f / 16; t.inset = 8.0f / 16;
    gy_theme_set(&t);
    gy_scale_set(s);
    gy_input_mouse(-100, -100);
    memset(&P1Y, 0, sizeof P1Y);
    frames(sy_scene, 3);
    for (k = 0; k < 6; k++) out[k] = gy__to_dip(P1Y.cell[k]);
    for (k = 0; k < 2; k++) out[6 + k] = gy__to_dip(P1Y.strip[k]);
    for (k = 0; k < 3; k++) out[8 + k] = gy__to_dip(P1Y.pane[k]);
    *folded = P1Y.folded;
    return 1;
}
static int t_p1_scales(void) {
    static const float sc[4] = { 1, 1.5f, 2, 1.25f };
    gy_rect base[11], r[11];
    uint32_t f0, f;
    int i, k, ok = 1;
    tf_on();
    if (!sy_run(1, base, &f0)) { tf_off(); return 0; }
    for (i = 1; i < 4 && ok; i++) {
        if (!sy_run(sc[i], r, &f)) { tf_off(); return 0; }
        if (f != f0) { LOG("at %.2f the folded set is %x, at 1 %x; ", (double)sc[i], f, f0); ok = 0; }
        for (k = 0; k < 11 && ok; k++)
            if (gy__absf(r[k].x - base[k].x) > 1 || gy__absf(r[k].y - base[k].y) > 1 || gy__absf(r[k].w - base[k].w) > 1 || gy__absf(r[k].h - base[k].h) > 1) {
                LOG("at %.2f rect %d is %.2f,%.2f %.2fx%.2f DIPs, at 1 %.2f,%.2f %.2fx%.2f; ", (double)sc[i], k, (double)r[k].x, (double)r[k].y, (double)r[k].w, (double)r[k].h, (double)base[k].x, (double)base[k].y, (double)base[k].w, (double)base[k].h);
                ok = 0;
            }
    }
    tf_off();
    if (ok) LOG("toolbar cells, dock strips and splitn panes within 1 DIP at 1.25, 1.5 and 2; the fold set (%x) the same; ", f0);
    return ok;
}

/* --- p1_dirty_exact: dirty tiles stay exact in every P1 scene ---------------------------------------------- */
static struct { float side, sizes[3]; int narrow, grid; float size; gy__irow *r; gy__ir side_strip; } P1E;
static void de_body(void) {
    gy_item it[5] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2), GY_ITEM_FOLD(GY_AUTO, 0, 3), GY_ITEM(GY_STRETCH, 1) };
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_PX, 120), GY_ITEM(GY_STRETCH, 2) };
    gy_dock_begin("side", GY_SIDE_LEFT, &P1E.side, 140); P1E.side_strip = gy__c.clips[GY__L.clip]; gy_text("Files"); gy_dock_end();
    gy_items_begin("de", 5, it, 0); P1E.r = gy__c.ir_row;
    gy_button("Home"); gy_button("Open file"); gy_check("Grid", &P1E.grid); gy_slider("Size", &P1E.size, 0, 1); gy_spacer();
    gy_items_end();
    gy_splitn("de3", GY_H, 3, P1E.sizes, pn);
    gy_text("one"); gy_pane_next(); gy_text("two"); gy_pane_next(); gy_text("three");
    gy_split_end();
}
static void de_scene(void) { gy_begin(); de_body(); gy_end(); }
static int de_same(const char *what) {         /* this frame, drawn again whole, gives the same pixels */
    size_t n = (size_t)gy__c.w * (size_t)gy__c.h;
    uint32_t *keep = (uint32_t *)malloc(n * 4);
    int same;
    if (!keep) return 0;
    memcpy(keep, gy__c.px, n * 4);
    gy_tiles(0); de_scene();
    same = !memcmp(keep, gy__c.px, n * 4);
    free(keep);
    gy_tiles(1); de_scene(); de_scene();       /* the tables again, so the next step draws by tiles */
    CHECK(same, "%s: the dirty-tile frame differs from a full redraw", what);
    return 1;
}
static int t_p1_dirty_exact(void) {
    int y;
    if (!p1_open(700, 300, 1)) return 0;
    memset(&P1E, 0, sizeof P1E);
    frames(de_scene, 3);
    gy_offscreen(420, 300); frames(de_scene, 3);           /* narrow: cells fold */
    if (!de_same("fold")) return 0;
    gy_input_mouse(P1E.r->more.x + 4, P1E.r->more.y + 4); de_scene(); de_scene();
    if (!de_same("hover on the more button")) return 0;
    click_at(de_scene, P1E.r->more.x + 4, P1E.r->more.y + 4); de_scene();
    if (!de_same("the menu open")) return 0;
    click_at(de_scene, P1E.r->more.x + 4, P1E.r->more.y + 4); de_scene();
    if (!de_same("the menu closed")) return 0;
    gy_offscreen(700, 300); frames(de_scene, 2);
    if (!de_same("unfold")) return 0;
    y = P1E.side_strip.y + 40;
    tick(1000);
    gy_input_mouse(P1E.side_strip.x + P1E.side_strip.w + 3, y); de_scene();
    gy_input_button(0, 1); de_scene(); gy_input_mouse(P1E.side_strip.x + P1E.side_strip.w + 33, y); de_scene(); de_scene();
    if (!de_same("a dock drag")) return 0;
    gy_input_button(0, 0); de_scene();
    if (!de_same("the drop")) return 0;
    LOG("fold, hover, menu open and shut, unfold, a dock drag: every dirty-tile frame equals a full redraw; ");
    return 1;
}

/* --- p1_contrast: the new text is readable ------------------------------------------------------------------ */
static int t_p1_contrast(void) {
    const gy_test_text *t;
    int n, i, checked = 0;
    double worst = 99;
    if (!p1_open(420, 300, 1)) return 0;
    memset(&P1E, 0, sizeof P1E);
    frames(de_scene, 3);
    click_at(de_scene, P1E.r->more.x + 4, P1E.r->more.y + 4); de_scene();
    CHECK(P1E.r->fold_open, "the menu did not open");
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) {
        gy_color fg = t[i].fg, bg = gy_test_text_bg(i);
        int r = (int)(fg >> 16 & 255), g = (int)(fg >> 8 & 255), b = (int)(fg & 255);
        CHECK(!(r > 150 && g < 100 && b < 100), "\"%s\" is drawn red", t[i].s);
        if (fg == gy_theme_get()->text_dim) continue;   /* a slider's own label (its usual look) */
        {   double c = contrast(fg, bg); if (c < worst) worst = c; checked++;
            CHECK(c >= 4.5, "\"%s\": %.2f:1 against its background", t[i].s, c); }
    }
    LOG("%d texts (the open menu, the dock, the panes): worst %.2f:1; ", checked, worst);
    return 1;
}

/* --- w_p1_idle: a real window with docks, a folding toolbar and a 3-way split rests after 30 resizes ------ */
static int t_w_p1_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int i, ran = 0, n;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_p1_idle", .w = 700, .h = 400 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    memset(&P1E, 0, sizeof P1E);
    while (gy_wants_frame()) { gy_frame(); de_body(); gy_end(); }
    for (i = 0; i < 30; i++) {                 /* 30 resizes of the real window, each pumped */
        MSG m;
        SetWindowPos(gy__c.hwnd, NULL, 0, 0, 420 + (i * 37) % 500, 300 + (i * 23) % 200, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        n = 0;
        while (gy_wants_frame() && n < 50) { gy_frame(); de_body(); gy_end(); n++; }
    }
    n = 0;
    {   MSG m; while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } }
    while (gy_wants_frame() && n < 50) { gy_frame(); de_body(); gy_end(); n++; }
    CHECK(n <= 2, "after the last resize: %d passes", n);
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {     /* 5 s, no input: nothing runs */
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); de_body(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents, "5 s of rest: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("30 resizes, then 5 s: 0 frames, 0 presents; ");
    return 1;
}

/* --- speed's audits get three P1 scenes (p1.md 6): a folding items row with its » menu open (a click
   in the walk closes it), the toolbar and docks (one free and one locked handle), a 3-way gy_splitn --- */
static struct { int grid, clicks; float level, tb, side, side2, sizes[3]; } SDP;
static void sdp_row_ui(void) {
    gy_item it[6] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2), GY_ITEM_FOLD(GY_AUTO, 0, 3),
                      GY_ITEM(GY_STRETCH, 1), GY_ITEM_FOLD(GY_AUTO, 0, 4) };
    gy_begin();
    gy_items_begin("sdp_row", 6, it, 0);
    if (gy_button("Home")) SDP.clicks++;
    if (gy_button("Open file")) SDP.clicks++;
    gy_check("Grid", &SDP.grid);
    gy_slider("Level", &SDP.level, 0, 1);
    gy_spacer();
    if (gy_button("Settings")) SDP.clicks++;
    gy_items_end();
    gy_text("clicks: %d", SDP.clicks);
    gy_button("Below");
    gy_end();
}
static int sdp_set_row(void) {
    memset(&SDP, 0, sizeof SDP);
    if (!open_at(260, 250)) return 0;
    gy_input_mouse(-100, -100); frames(sdp_row_ui, 3);
    {   gy__irow *r = p1_row("sdp_row");
        if (!r || !r->folded) return 0;
        click_at(sdp_row_ui, r->more.x + 4, r->more.y + 4); gy_input_mouse(-100, -100); frames(sdp_row_ui, 2);
        return r->fold_open; }
}
static void sdp_dock_ui(void) {
    gy_item it[4] = { GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM_FOLD(GY_AUTO, 0, 2) };
    gy_begin();
    gy_dock_begin("sdp_tb", GY_SIDE_TOP | GY_DOCK_FIXED, &SDP.tb, 0);
    gy_items_begin("sdp_tools", 4, it, 0);
    if (gy_button("New")) SDP.clicks++;
    if (gy_button("Export")) SDP.clicks++;
    gy_spacer();
    if (gy_button("Help")) SDP.clicks++;
    gy_items_end();
    gy_dock_end();
    gy_dock_begin("sdp_side", GY_SIDE_LEFT, &SDP.side, 110); gy_text("Files"); gy_dock_end();
    gy_dock_begin("sdp_props", GY_SIDE_RIGHT | GY_DOCK_LOCK, &SDP.side2, 100); gy_text("Props"); gy_dock_end();
    gy_text("clicks: %d", SDP.clicks);
    gy_check("Grid", &SDP.grid);
    gy_end();
}
static int sdp_set_dock(void) { memset(&SDP, 0, sizeof SDP); if (!open_at(420, 250)) return 0; gy_input_mouse(-100, -100); frames(sdp_dock_ui, 3); return 1; }
static void sdp_split_ui(void) {
    gy_item pn[3] = { GY_ITEM_MM(GY_PX, 110, 60, 0), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_PCT, 30) };
    gy_begin();
    gy_splitn("sdp_split", GY_H, 3, SDP.sizes, pn);
    if (gy_button("Left")) SDP.clicks++;
    gy_pane_next(); gy_text("clicks: %d", SDP.clicks); gy_check("Grid", &SDP.grid);
    gy_pane_next(); gy_slider("Level", &SDP.level, 0, 1);
    gy_split_end();
    gy_end();
}
static int sdp_set_split(void) { memset(&SDP, 0, sizeof SDP); if (!open_at(420, 250)) return 0; gy_input_mouse(-100, -100); frames(sdp_split_ui, 3); return 1; }


#ifdef GUICY_TILING_FULL
/* --- p1f_strict: strictness acts before folding ------------------------------------------------------------- */
static struct { gy__ir c[4]; uint32_t folded; } P1FS;
static void fs_scene(void) {
    gy_item it[4] = { GY_ITEM_MM(GY_STRETCH, 1, 40, 0), GY_ITEM_ALL(GY_PX, 200, 0, 0, 0, 0, 0.5f), GY_ITEM_ALL(GY_PX, 160, 0, 0, 0, 0, 0.5f), GY_ITEM_FOLD(GY_AUTO, 0, 1) };
    static const char *const lab[4] = { "A", "Wide", "Other", "Fold" };
    int k;
    gy_begin();
    gy_items_begin("strict", 4, it, 0);
    P1FS.folded = 0;
    for (k = 0; k < 4; k++) { gy_button(lab[k]); P1FS.c[k] = gy__c.last; P1FS.folded |= (uint32_t)gy_item_folded() << k; }
    gy_items_end();
    gy_end();
}
static int t_p1f_strict(void) {
    int W, prev_full = 1, w_stretch_min = 0, w_half = 0, w_fold = 0, base0;
    if (!p1_open(816, 80, 1)) return 0;
    frames(fs_scene, 3);
    base0 = gy__maxi(40, p1_lw("A") + 2 * gy__c.rs.gap);
    for (W = 800; W >= 200; W--) {
        gy_offscreen(W + 16, 80); fs_scene();
        if (P1FS.folded) { if (!w_fold) w_fold = W; continue; }
        CHECK(P1FS.c[1].w >= 100 && P1FS.c[2].w >= 80, "at %d the strict cells are %d / %d, under half", W, P1FS.c[1].w, P1FS.c[2].w);
        if (P1FS.c[1].w < 200 || P1FS.c[2].w < 160) {
            CHECK(P1FS.c[0].w == base0, "at %d the strict cells give (%d / %d) while the stretch cell is %d, above its min %d", W, P1FS.c[1].w, P1FS.c[2].w, P1FS.c[0].w, base0);
            if (prev_full) { w_stretch_min = W; prev_full = 0; }
        }
        if (P1FS.c[1].w == 100 && P1FS.c[2].w == 80 && !w_half) w_half = W;
    }
    CHECK(w_stretch_min && w_half && w_fold && w_stretch_min > w_half && w_half > w_fold, "the order: strict cells give at %d, reach half at %d, the first fold at %d", w_stretch_min, w_half, w_fold);
    gy_offscreen(w_fold + 1 + 16, 80); fs_scene();
    CHECK(!P1FS.folded && P1FS.c[1].w == 100 && P1FS.c[2].w == 80, "just before the fold the strict cells are %d / %d, want exactly half", P1FS.c[1].w, P1FS.c[2].w);
    LOG("stretch at its min below %d, strict cells at half at %d, the first fold at %d; ", w_stretch_min + 1, w_half, w_fold);
    return 1;
}

/* --- p1f_wrap: wrap rows never overlap and fill each line --------------------------------------------------- */
static const char *const fw_lab[12] = { "New", "Open", "Save as", "Export", NULL, "Print preview", "Undo", "Redo", "Cut", "Copy", "Paste", "Settings" };
static struct { gy__ir c[3][12], next[3]; int y0[3]; float sizes[3]; int pane_w[3]; } P1FW;
static void fw_row(int p) {
    gy_item it[12];
    int k;
    for (k = 0; k < 12; k++) it[k] = k == 4 ? GY_ITEM(GY_STRETCH, 1) : GY_ITEM(GY_AUTO, 0);
    gy_id_push(p);
    P1FW.y0[p] = GY__L.cur_y;
    gy_items_begin("wrap", 12, it, GY_ROW_WRAP);
    for (k = 0; k < 12; k++) { if (fw_lab[k]) gy_button(fw_lab[k]); else gy_spacer(); P1FW.c[p][k] = gy__c.last; }
    gy_items_end();
    gy_button("Next"); P1FW.next[p] = gy__c.last;
    gy_id_pop();
}
static int fw_mode;                            /* 0: one row in the window; 1: three panes, three widths (the picture) */
static void fw_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_PX, 170), GY_ITEM(GY_PX, 300), GY_ITEM(GY_STRETCH, 1) };
    int k;
    gy_begin();
    if (!fw_mode) fw_row(0);
    else {
        gy_splitn("fw3", GY_H, 3, P1FW.sizes, pn);
        for (k = 0; k < 3; k++) { if (k) gy_pane_next(); P1FW.pane_w[k] = GY__L.area.w; fw_row(k); }
        gy_split_end();
    }
    gy_end();
}
static int fw_check(int p, int W) {
    int GG = gy__c.rs.gap, k, line = 0, sum = -1, lines = 1, x0 = gy__c.lay[0].area.x, start = 0, last = -1;
    for (k = 0; k < 12; k++) {                 /* the test's own greedy count from the measured bases */
        int b = fw_lab[k] ? p1_lw(fw_lab[k]) + 2 * GG : 0;
        if (sum >= 0 && sum + GG + b > W) { lines++; sum = b; } else sum = sum < 0 ? b : sum + GG + b;
    }
    if (fw_mode) x0 = P1FW.c[p][0].x;
    for (k = 0; k < 12; k++) {
        gy__ir c = P1FW.c[p][k];
        int ln = (c.y - P1FW.y0[p]) / (gy__c.rs.row_h + GG);
        CHECK(c.x >= x0 && c.x + c.w <= x0 + W, "pane %d at %d: cell %d leaves the row", p, W, k);
        if (ln != line) {
            CHECK(ln == line + 1 && c.x == x0, "pane %d at %d: cell %d starts line %d at %d", p, W, k, ln, c.x);
            start = k; line = ln;
        } else if (k > start) CHECK(c.x == P1FW.c[p][k - 1].x + P1FW.c[p][k - 1].w + GG, "pane %d at %d: cells %d and %d", p, W, k - 1, k);
        if (k == 4 && last < 0) last = ln;
    }
    CHECK(line + 1 == lines, "pane %d at %d: %d lines, the greedy count says %d", p, W, line + 1, lines);
    {   int ln4 = (P1FW.c[p][4].y - P1FW.y0[p]) / (gy__c.rs.row_h + GG), e = -1;   /* the stretch cell's line ends at the row's right edge */
        for (k = 0; k < 12; k++) if ((P1FW.c[p][k].y - P1FW.y0[p]) / (gy__c.rs.row_h + GG) == ln4) e = gy__maxi(e, P1FW.c[p][k].x + P1FW.c[p][k].w);
        CHECK(e == x0 + W, "pane %d at %d: the stretch cell's line ends at %d, the row at %d", p, W, e, x0 + W);
    }
    CHECK(P1FW.next[p].y - P1FW.y0[p] - GG == lines * gy__c.rs.row_h + (lines - 1) * GG, "pane %d at %d: the row is %d px tall, want %d", p, W, P1FW.next[p].y - P1FW.y0[p] - GG, lines * gy__c.rs.row_h + (lines - 1) * GG);
    return 1;
}
static int t_p1f_wrap(void) {
    int i;
    if (!p1_open(1016, 400, 1)) return 0;
    memset(&P1FW, 0, sizeof P1FW); fw_mode = 0;
    frames(fw_scene, 3);
    for (i = 0; i < 30; i++) {
        int W = 120 + i * 880 / 29;
        gy_offscreen(W + 16, 400); frames(fw_scene, 2);
        if (!fw_check(0, W)) return 0;
    }
    gy_shutdown();
    if (!p1_open(816, 300, 1)) return 0;
    fw_mode = 1; memset(&P1FW, 0, sizeof P1FW);
    frames(fw_scene, 3);
    for (i = 0; i < 3; i++) if (!fw_check(i, P1FW.pane_w[i])) return 0;
    LOG("30 widths: lines as the greedy count, no overlap, the stretch cell's line full, the row as tall as its lines; ");
    return 1;
}

/* --- p1f_sticky: headings stay pinned and stop clicks under them, in the same frame ------------------------ */
static struct { int rows_mode, clicks[30], combo, many; gy__ir btn[30], head[5], area[3]; float sizes[3]; } P1FK;
static void fq_region(const char *id, int k0) {
    int h, k;
    char t[32];
    gy_scroll_begin(id, 200);
    P1FK.area[k0] = GY__L.area;
    for (h = 0; h < 5; h++) {
        snprintf(t, sizeof t, "Part %d", h + 1);
        gy_section_sticky(t); if (k0 == 0) P1FK.head[h] = gy__c.last;
        for (k = 0; k < 6; k++) {
            snprintf(t, sizeof t, "Item %d.%d", h + 1, k + 1);
            if (gy_button(t) && k0 == 0) P1FK.clicks[h * 6 + k]++;
            if (k0 == 0) P1FK.btn[h * 6 + k] = gy__c.last;
        }
    }
    gy_scroll_end();
}
static void fq_scene(void) {
    gy_item pn[3] = { GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_STRETCH, 1) };
    static const float w2[2] = { 140, -1 };
    gy_begin();
    gy_row(2, w2);
    gy_combo("Mode", &P1FK.combo, "One\0Two\0");
    if (P1FK.rows_mode) {
        int first, last, k;
        gy_scroll_begin("rows", 200);
        gy_scroll_rows(40, &first, &last);
        gy_section_sticky("Never pinned");
        for (k = first; k <= last && k < first + 5; k++) gy_text("row %d", k);
        gy_scroll_end();
    } else {
        gy_splitn("fk3", GY_H, 3, P1FK.sizes, pn);
        fq_region("s0", 0); gy_pane_next(); fq_region("s1", 1); gy_pane_next(); fq_region("s2", 2);
        gy_split_end();
    }
    gy_end();
}
static int t_p1f_sticky(void) {
    gy__sticky *t;
    int i, j, pitch;
    if (!p1_open(760, 300, 1)) return 0;
    memset(&P1FK, 0, sizeof P1FK);
    frames(fq_scene, 3);
    pitch = gy__c.rs.row_h + gy__c.rs.gap;
    for (i = 0; i < 20; i++) {                 /* 20 offsets: the pinned heading and its place */
        int off = i * 47, view_top, pin = -1, want_y, next;
        gy__state(gy__hash("s0", 0))->f0 = (float)off;
        fq_scene();                            /* the first frame at the new offset */
        t = NULL;
        for (j = 0; j < GY__STK_REGIONS; j++) if (gy__c.stk[j].seen && gy__c.stk[j].scroll_id == gy__hash("s0", 0)) t = &gy__c.stk[j];
        CHECK(t && t->nh == 5, "the region's sticky list has %d headings", t ? t->nh : -1);
        off = (int)gy__state(gy__hash("s0", 0))->f0;
        view_top = off;
        for (j = 0; j < 5; j++) if (t->y[j] <= view_top) pin = j;
        CHECK(t->pin == pin, "offset %d: pinned %d, want %d", off, t->pin, pin);
        if (pin >= 0) {
            next = pin + 1 < 5 ? P1FK.head[pin + 1].y : 1 << 29;
            want_y = gy__mini(P1FK.head[0].y - t->y[0] + off, next - t->pin_h);
            CHECK(t->pin_y == want_y, "offset %d: the pinned heading is at %d, want %d", off, t->pin_y, want_y);
            for (j = 0; j < 30; j++) {         /* a button under the heading: no hover, no click, on this first frame */
                gy__ir b = P1FK.btn[j];
                if (b.y + b.h > t->pin_y + 2 && b.y < t->pin_y + t->pin_h - 2 && b.y + 4 < t->pin_y + t->pin_h) {
                    int c0 = P1FK.clicks[j], y = gy__maxi(b.y, t->pin_y) + 2;
                    gy_input_mouse(b.x + 4, y); fq_scene();
                    gy_input_button(0, 1); fq_scene(); gy_input_button(0, 0); fq_scene();
                    CHECK(P1FK.clicks[j] == c0, "offset %d: a click on the pinned heading reached the button under it", off);
                    gy_input_mouse(-100, -100); fq_scene();
                    break;
                }
            }
            (void)pitch;
        }
    }
    {   /* a combo list open elsewhere: a click on the pinned heading closes it */
        gy__ir h;
        gy__state(gy__hash("s2", 0))->f0 = 300; frames(fq_scene, 2);
        for (j = 0; j < GY__STK_REGIONS; j++) if (gy__c.stk[j].seen && gy__c.stk[j].scroll_id == gy__hash("s2", 0)) t = &gy__c.stk[j];
        CHECK(t->pin >= 0, "no heading pinned at 300");
        h = (gy__ir){ P1FK.area[2].x, t->pin_y, P1FK.area[2].w, t->pin_h };
        gy__c.popup_id = gy__hash("Mode", 0); gy__c.popup_kind = 1; fq_scene();
        CHECK(gy__c.popup_id == gy__hash("Mode", 0), "the combo list is not open");
        click_at(fq_scene, h.x + 10, h.y + 5); fq_scene();
        CHECK(gy__c.popup_id == 0, "a click on the pinned heading left the combo list open");
    }
    {   /* the dirty-tile frame equals a full redraw */
        size_t n = (size_t)gy__c.w * (size_t)gy__c.h;
        uint32_t *keep = (uint32_t *)malloc(n * 4);
        int same;
        gy__state(gy__hash("s0", 0))->f0 = 120; gy__state(gy__hash("s1", 0))->f0 = 250; gy__state(gy__hash("s2", 0))->f0 = 470;
        gy_input_mouse(-100, -100); frames(fq_scene, 3);
        if (!keep) return 0;
        memcpy(keep, gy__c.px, n * 4);
        gy_tiles(0); fq_scene(); same = !memcmp(keep, gy__c.px, n * 4); gy_tiles(1);
        free(keep);
        CHECK(same, "the sticky frame by tiles differs from a full redraw");
        fq_scene();
    }
    {   /* gy_scroll_rows: nothing pinned, and it says why */
        gy__state(gy__hash("s0", 0))->f0 = 120; gy__state(gy__hash("s1", 0))->f0 = 250; gy__state(gy__hash("s2", 0))->f0 = 470;
        P1FK.rows_mode = 1; gy__c.error[0] = 0;
        gy__state(gy__hash("rows", 0))->f0 = 200;
        frames(fq_scene, 3);
        for (j = 0; j < GY__STK_REGIONS; j++) if (gy__c.stk[j].seen && gy__c.stk[j].scroll_id == gy__hash("rows", 0)) t = &gy__c.stk[j];
        CHECK(t->pin < 0 && t->nh == 0, "a region with gy_scroll_rows pinned %d", t->pin);
        CHECK(strstr(gy_last_error(), "Never pinned: not with gy_scroll_rows") != NULL, "no error for gy_scroll_rows: [%s]", gy_last_error());
        P1FK.rows_mode = 0;
        frames(fq_scene, 3);
    }
    LOG("20 offsets: the pinned heading and its place, clicks under it stopped on the first frame, a click on it closes a combo, tiles exact, not with gy_scroll_rows; ");
    return 1;
}

/* --- p1f_sticky_many: more scroll regions than the table still come to rest ---------------------------------- */
static int fm_regions;
static void fmany_scene(void) {
    int r;
    char id[16];
    gy_begin();
    gy__c.error[0] = 0;
    for (r = 0; r < fm_regions; r++) {
        snprintf(id, sizeof id, "reg%d", r);
        gy_scroll_begin(id, 60);
        gy_section_sticky("Head A"); gy_text("a"); gy_text("b");
        gy_section_sticky("Head B"); gy_text("c"); gy_text("d");
        gy_scroll_end();
    }
    gy_end();
}
static int t_p1f_sticky_many(void) {
    static const int counts[2] = { 17, 40 };
    int c, i, j, n;
    for (c = 0; c < 2; c++) {
        gy_shutdown();
        if (!p1_open(300, 40 * 66 + 20, 1)) return 0;
        fm_regions = counts[c];
        gy__c.passes = 0; fmany_scene(); n = p1_settle(fmany_scene);
        CHECK(n <= 2 && gy__c.passes == 0, "%d regions: %d extra passes", counts[c], n);
        CHECK(strstr(gy_last_error(), "more than 16 scroll regions with sticky headings") != NULL, "%d regions: no table error [%s]", counts[c], gy_last_error());
        for (i = 0; i < GY__STK_REGIONS; i++) {
            CHECK(gy__c.stk[i].seen == gy__c.frames, "%d regions: slot %d not used in the last pass", counts[c], i);
            for (j = i + 1; j < GY__STK_REGIONS; j++) CHECK(gy__c.stk[i].scroll_id != gy__c.stk[j].scroll_id, "slots %d and %d hold one region", i, j);
        }
        CHECK(gy__c.stk_scratch.pin < 0, "a region past the table pinned a heading");
        for (i = 0; i < 60; i++) { fmany_scene(); CHECK(gy__c.passes == 0, "%d regions asked a pass at rest", counts[c]); }
    }
    LOG("17 and 40 regions: 16 in the table, the rest plain, no pass asked, at rest; ");
    return 1;
}
#endif
