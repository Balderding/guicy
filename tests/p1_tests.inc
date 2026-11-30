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
} SW;
static void sw_body(void) {
    gy_item ia[SW_NA], ib[SW_NB];
    int k, n0;
    for (k = 0; k < SW_NA; k++) ia[k] = sw_A(k);
    for (k = 0; k < SW_NB; k++) ib[k] = sw_B(k);
    SW.fa = SW.fb = 0;
    gy_items_begin("tbA", SW_NA, ia, 0);
    SW.more_a = gy__c.ir_row->more;
    for (k = 0; k < SW_NA; k++) {
        if (swA_lab[k]) gy_button(swA_lab[k]); else gy_spacer();
        SW.a[k] = gy__c.last; SW.fa |= (uint32_t)gy_item_folded() << k;
    }
    gy_items_end();
    SW.over_a = gy_items_over();
    if (strstr(gy_last_error(), "tbA: too narrow")) SW.err_a = 1;
    gy_items_begin("tbB", SW_NB, ib, GY_ALIGN_RIGHT);
    SW.more_b = gy__c.ir_row->more;
    gy_button("Find"); SW.b[0] = gy__c.last;
    n0 = gy__c.ninst; gy_edit("Name", SW.name, sizeof SW.name); SW.b[1] = gy__c.last;
    for (k = n0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && (gy__c.inst[k].col0 == gy_theme_get()->field || gy__c.inst[k].col0 == gy_theme_get()->field_hot))
        SW.edit_field = (gy__ir){ gy__c.inst[k].x0, gy__c.inst[k].y0, gy__c.inst[k].x1 - gy__c.inst[k].x0, gy__c.inst[k].y1 - gy__c.inst[k].y0 };
    n0 = gy__c.ninst; gy_number("Zoom factor", &SW.zoom, 0.1f, 0, 10); SW.b[2] = gy__c.last;
    for (k = n0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && (gy__c.inst[k].col0 == gy_theme_get()->field || gy__c.inst[k].col0 == gy_theme_get()->field_hot))
        SW.num_field = (gy__ir){ gy__c.inst[k].x0, gy__c.inst[k].y0, gy__c.inst[k].x1 - gy__c.inst[k].x0, gy__c.inst[k].y1 - gy__c.inst[k].y0 };
    gy_button("Go"); SW.b[3] = gy__c.last;
    gy_button("Stop"); SW.b[4] = gy__c.last;
    for (k = 0; k < SW_NB; k++) SW.fb |= (uint32_t)(SW.b[k].w == 0) << k;
    gy_items_end();
    SW.over_b = gy_items_over();
    if (strstr(gy_last_error(), "tbB: too narrow")) SW.err_b = 1;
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
    int n = which ? SW_NB : SW_NA, GG = gy__c.rs.gap, x0 = gy__c.rs.pad, k, j, nf = 0, last = -1, over = which ? SW.over_b : SW.over_a, need = sw_need(which, W);
    gy__ir *c = which ? SW.b : SW.a, more = which ? SW.more_b : SW.more_a;
    uint32_t fm = 0, folded = which ? SW.fb : SW.fa;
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
        CHECK(which ? SW.err_b : SW.err_a, "row %d at %d: too narrow and no error names the row", which, W);
    }
    if (!which) {
        CHECK(c[3].w >= p1_lw("Export") + 2 * GG && c[5].w >= p1_lw("Settings") + 2 * GG, "at %d the PX 20 or PCT cell is under its label", W);
    } else {
        int lg = p1_lw("Zoom factor") + GG;
        CHECK(c[1].w == p1_lw("Name") + GG + gy__px(4), "at %d the edit's cell is %d, want its floor %d", W, c[1].w, p1_lw("Name") + GG + gy__px(4));
        CHECK(c[2].w >= lg + gy__maxi(gy__px(4), 2 * gy__c.rs.button_w + gy__px(1)), "at %d the number's cell %d is under its floor", W, c[2].w);
        CHECK(SW.edit_field.w >= gy__px(4) && SW.num_field.w >= gy__px(4), "at %d a field is %d / %d px, under 4 em", W, SW.edit_field.w, SW.num_field.w);
        CHECK(SW.edit_field.x >= c[1].x + p1_lw("Name") && SW.num_field.x >= c[2].x + p1_lw("Zoom factor"), "at %d a field starts inside its label", W);
    }
    {   /* every text lies in a visible cell; no ellipsis */
        const gy_test_text *t;
        int nt = gy_test_texts(&t), i, in;
        for (i = 0; i < nt; i++) {
            gy__ir tr = { (int)t[i].r.x, 0, (int)t[i].r.w, 0 };
            for (in = 0, k = 0; k < SW_NA && !in; k++) if (SW.a[k].w && tr.x >= SW.a[k].x && tr.x + tr.w <= SW.a[k].x + SW.a[k].w && (int)t[i].r.y >= SW.a[k].y && (int)t[i].r.y < SW.a[k].y + SW.a[k].h) in = 1;
            for (k = 0; k < SW_NB && !in; k++) if (SW.b[k].w && tr.x >= SW.b[k].x && tr.x + tr.w <= SW.b[k].x + SW.b[k].w && (int)t[i].r.y >= SW.b[k].y && (int)t[i].r.y < SW.b[k].y + SW.b[k].h) in = 1;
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
    memset(&SW, 0, sizeof SW); SW.zoom = 1;
    frames(sw_scene, 2);
    fitA = sw_fit(0); fitB = sw_fit(1);
    for (i = 0; i < 30; i++) ws[i] = 120 + i * 1080 / 29;
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < 30; i++) {
            int k = pass ? i : 29 - i, W = ws[k], nfa = 0, j;
            SW.err_a = SW.err_b = pass && !i;   /* the same width twice in a row: the error is not set again (once per change of W) */
            gy_offscreen(W + 2 * gy__c.rs.pad, 200);
            sw_scene(); p1_settle(sw_scene); sw_scene();
            if (!sw_check_row(0, W, pass ? NULL : &fits_fold) || !sw_check_row(1, W, NULL)) return 0;
            for (j = 0; j < SW_NA; j++) nfa += SW.fa >> j & 1;
            if (!pass) {
                down_a[k] = SW.fa; down_b[k] = SW.fb;
                CHECK(prev < 0 || nfa >= prev, "the folded count rose from %d to %d as the row narrowed to %d", prev, nfa, W);
                prev = nfa;
                if (!SW.over_a) fit0++;
            } else CHECK(down_a[k] == SW.fa && down_b[k] == SW.fb, "at %d the up sweep folds %x/%x, the down sweep %x/%x", W, SW.fa, SW.fb, down_a[k], down_b[k]);
            if (k == 29) CHECK(SW.fa == 0, "the widest width folds %x", SW.fa);
            if (k == 0) CHECK(SW.fa == 0x796, "the narrowest width folds %x, want every fold cell (796)", SW.fa);
        }
    LOG("Wfit %d (toolbar) and %d (fields); %d of 30 widths fit, %d of them with a fold; ", fitA, fitB, fit0, fits_fold);
    CHECK(fits_fold >= 4, "only %d fitting widths fold a cell (need 4)", fits_fold);
    return 1;
}
static int sw_picture(int which) {
    int fit, W;
    if (!p1_open(1216, 120, 1)) return 0;
    memset(&SW, 0, sizeof SW); SW.zoom = 1;
    frames(sw_scene, 2);
    fit = gy__maxi(sw_fit(0), sw_fit(1));
    W = which == 0 ? fit : which == 1 ? (fit + 1200) / 2 : 1200;
    gy_offscreen(W + 2 * gy__c.rs.pad, 120);
    frames(sw_scene, 3);
    CHECK(SW.over_a == 0 && SW.over_b == 0, "the picture's row at %d is too narrow", W);
    LOG("toolbar at %d DIPs, folded %x / %x; ", W, SW.fa, SW.fb);
    return 1;
}
static int t_p1_toolbar_narrow(void) { return sw_picture(0); }
static int t_p1_toolbar_mid(void) { return sw_picture(1); }
static int t_p1_toolbar_wide(void) { return sw_picture(2); }
