/* w3_tests.inc - W3's tests (plans/w3.md 4): every button, slider and edit box, included by gytest.c. */

/* --- the scene: every new widget once, each with a fixed value ------------------------------------ */
enum { R_SW, R_C3, R_RAD0, R_RAD1, R_RAD2, R_TOG, R_ICON, R_ICON2, R_IMG, R_LINK, R_SPLIT, R_REP, R_SL, R_RANGE, R_VS, R_KNOB,
       R_SPIN, R_F1, R_F2, R_F3, R_F4, R_F5, R_PW, R_FF, R_FI, R_TB, R_N };
static struct {
    int sw, c3, rsel, tog, split, rep, link, icon, picked, main, fi, img;
    float sl, vs, ra, rb, kn, sp, ff, pos;
    char f1[64], f2[64], f3[64], f4[64], f5[64], pw[64];
    char tb[4096];
    gy_textdoc doc;
    int rf[8], rtb, rsp, rff, rfi;
    gy__ir r[R_N];
    int i0[R_N], i1[R_N];
} W;
#define WW(k, call) do { W.i0[k] = gy__c.ninst; call; W.r[k] = gy__c.last; W.i1[k] = gy__c.ninst; } while (0)
static const char *const w3_radios[3] = { "Small", "Medium", "Large" };
static void w3_reset(void) {
    static uint32_t px[16 * 16];
    int i;
    memset(&W, 0, sizeof W);
    W.sw = 1; W.c3 = GY_CHECK_MIXED; W.rsel = 1; W.tog = 1; W.split = 1;
    W.sl = 0.25f; W.vs = 0.25f; W.ra = 0.2f; W.rb = 0.7f; W.kn = 0.5f; W.sp = 12; W.ff = 2.5f; W.fi = 7; W.pos = 380;
    strcpy(W.f1, "abc"); strcpy(W.f2, "abc"); strcpy(W.f3, "abc"); strcpy(W.f4, "abc"); strcpy(W.f5, "abc"); strcpy(W.pw, "pw");
    W.doc.buf = W.tb; W.doc.cap = sizeof W.tb;
    gy_textdoc_set(&W.doc, "The first line of the text box.\nA second line, long enough to wrap at the box's width when WRAP is on.\nThird\n\tA tab first\nFifth line\nSixth line");
    for (i = 0; i < 256; i++) px[i] = ((i / 16 + i % 16) & 2) ? 0xFF5A78C8u : 0xFFE6BE5Au;
    W.img = gy_image_make(16, 16, px, GY_FMT_BGRA);
}
static void w3_body(void) {
    static const float half[2] = { 0.5f, -1 }, four[4] = { 32, 32, 40, -1 };
    gy_split("w3", GY_H, &W.pos, 380);
        WW(R_SW, gy_switch("A switch", &W.sw));
        WW(R_C3, gy_check3("Some of them", &W.c3));
        {   int n0 = gy__c.w3_nrect, k;
            gy_radios(w3_radios, 3, &W.rsel);
            for (k = 0; k < 3; k++) W.r[R_RAD0 + k] = gy__c.w3_rect_px[gy__mini(n0 + k, 63)];
        }
        WW(R_TOG, gy_button_toggle("Toggle", &W.tog));
        gy_row(4, four);
        WW(R_ICON, if (gy_button_icon("Add one##i", GY_ICON_PLUS)) W.icon++);
        WW(R_ICON2, gy_button_icon("Search##i", GY_ICON_SEARCH));
        WW(R_IMG, gy_button_image("Picture##b", W.img, 16, 16));
        WW(R_LINK, if (gy_link("A link")) W.link++);
        gy_row(0, NULL);
        WW(R_SPLIT, if (gy_button_split("Run##s", &W.split, "Build\0Test\0Clean\0")) W.main++);
        WW(R_REP, W.rep += gy_button_repeat("Repeat"));
        WW(R_SL, gy_slider_ex("Level", &W.sl, 0, 1, 0.05f, "%.2f", GY_SLIDER_TICKS));
        WW(R_RANGE, gy_range("Range", &W.ra, &W.rb, 0, 1, 0));
        gy_row(2, half);
        WW(R_VS, gy_vslider("Vertical", &W.vs, 0, 1, 0, 80));
        WW(R_KNOB, gy_knob("Knob", &W.kn, 0, 1, 0.5f, "%.2f"));
        gy_row(0, NULL);
    gy_pane();
        WW(R_SPIN, W.rsp |= gy_spin("Spin", &W.sp, 1, 0, 100, "%.0f"));
        WW(R_F1, W.rf[0] |= gy_field("Name", W.f1, 64, 0, "Your name"));
        WW(R_F2, W.rf[1] |= gy_field("Find", W.f2, 64, GY_FIELD_SEARCH, "Search"));
        WW(R_F3, W.rf[2] |= gy_field("Fixed", W.f3, 64, GY_FIELD_READONLY, NULL));
        WW(R_F4, W.rf[3] |= gy_field("Menu", W.f4, 64, GY_FIELD_MENU, NULL));
        WW(R_F5, W.rf[4] |= gy_field("Number", W.f5, 64, GY_FIELD_NUMBER, NULL));
        WW(R_PW, W.rf[5] |= gy_field("Password", W.pw, 64, GY_FIELD_PASSWORD, NULL));
        WW(R_FF, W.rff |= gy_field_float("Float", &W.ff, 0, 10, NULL));
        WW(R_FI, W.rfi |= gy_field_int("Int", &W.fi, 0, 100));
        WW(R_TB, W.rtb |= gy_textbox("Notes", &W.doc, 140, GY_TEXT_WRAP));
    gy_split_end();
}
static void w3_scene(void) { gy_begin(); w3_body(); gy_end(); }
static int w3_open_at(float f) {
    if (!open_at((int)(760 * f), (int)(560 * f))) return 0;
    if (f != 1) gy_scale_set(f);
    w3_reset();                                /* the image: made on the open context */
    gy_input_mouse(-100, -100); frames(w3_scene, 3);
    return 1;
}
static int t_w3_widgets(void) { return w3_open_at(1); }
static int t_w3_widgets_150(void) { return w3_open_at(1.5f); }
static int t_w3_widgets_200(void) { return w3_open_at(2); }

/* --- helpers: a small UI of a test's own, keys, clicks, instances --------------------------------- */
static void (*w3_ui)(void);
static void w3_mods(int mods, int down);
static int mn_row_y(int k);
static double sd_qpc(void);
static int w3_probe, w3_seen;                  /* an app key the UI asks gy_key_pressed for, and its answer */
static void w3_run(void) { gy_begin(); w3_ui(); if (w3_probe) w3_seen |= gy_key_pressed(w3_probe); gy_end(); }
/* the app sees a key (mods + k) pressed while nothing else took it: gy_key_pressed, asked inside the frame */
static int w3_app_sees(int mods, int k) {
    int s;
    w3_probe = GY_KEYCODE(mods, k); w3_seen = 0;
    w3_mods(mods, 1); gy_input_key(k, 1); w3_run(); s = w3_seen;
    gy_input_key(k, 0); w3_mods(mods, 0); w3_run();
    w3_probe = 0;
    return s;
}
static void w3_mods(int mods, int down) {
    if (mods & GY_MOD_CTRL) gy_input_key(GY_KEY_CTRL, down);
    if (mods & GY_MOD_ALT) gy_input_key(GY_KEY_ALT, down);
    if (mods & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, down);
}
/* a key pressed and let go (two frames): 1 when the press frame used it, 0 unused, -1 not seen */
static int w3_key(int mods, int k) {
    int used;
    w3_mods(mods, 1); gy_input_key(k, 1); w3_run();
    used = gy__test_key_used(k, mods);
    gy_input_key(k, 0); w3_mods(mods, 0); w3_run();
    return used;
}
static void w3_tab(int n) { while (n-- > 0) w3_key(0, GY_KEY_TAB); }
/* Tab until widget id has the keyboard focus (from wherever it is now) */
static void w3_tab_to(uint32_t id) { int n = 0; while ((gy__c.kfocus != id || !gy__c.kvis) && n++ < 80) w3_key(0, GY_KEY_TAB); }
static void w3_type(const char *s) { while (*s) gy_input_char((unsigned char)*s++); w3_run(); }
static void w3_click(int x, int y) { click_at(w3_run, x, y); }
static void w3_rclick(int x, int y) { gy_input_mouse(x, y); w3_run(); gy_input_button(1, 1); w3_run(); gy_input_button(1, 0); w3_run(); }
static int w3_cx(gy__ir r) { return r.x + r.w / 2; }
static int w3_cy(gy__ir r) { return r.y + r.h / 2; }
/* the nth instance of a kind in [i0, i1) of the last frame (NULL: none) */
static const gy__inst *w3_nth(int i0, int i1, int kind, int nth) {
    int i;
    for (i = i0; i < i1 && i < gy__c.ninst; i++) if (gy__c.inst[i].kind == kind && nth-- == 0) return &gy__c.inst[i];
    return NULL;
}
static int w3_count(int i0, int i1, int kind) { int i, n = 0; for (i = i0; i < i1 && i < gy__c.ninst; i++) n += gy__c.inst[i].kind == kind; return n; }
static int w3_count_col(int kind, gy_color c) { int i, n = 0; for (i = 0; i < gy__c.ninst; i++) n += gy__c.inst[i].kind == kind && gy__c.inst[i].col0 == c; return n; }
static const gy__inst *w3_find_col(int kind, gy_color c) { int i; for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == kind && gy__c.inst[i].col0 == c) return &gy__c.inst[i]; return NULL; }
static int w3_text_has(const char *s) {
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) if (strstr(t[i].s, s)) return 1;
    return 0;
}
static uint32_t w3_item_id(const char *item, int i) { return gy__hash(item, (uint32_t)i * 16777619u + 0x9E3779B9u); }   /* an item of gy_radios at depth 0 */
#define W3RUN(ui) do { w3_ui = (ui); } while (0)

/* --- w3_old_same: the old widgets draw exactly as the new calls with no flags ---------------------- */
static int os_new;
static float os_v; static char os_buf[64];
static void os_ui(void) {
    if (os_new) { gy_slider_ex("Size", &os_v, 8, 512, 0, NULL, 0); (void)(gy_field("Name", os_buf, 64, 0, NULL) & 3); }
    else { gy_slider("Size", &os_v, 8, 512); (void)gy_edit("Name", os_buf, 64); }
}
static int os_frame(int isnew, gy__inst *out, int *n) {
    os_new = isnew; os_v = 100; strcpy(os_buf, "base kit");
    if (!open_at(420, 120)) return 0;
    W3RUN(os_ui);
    gy_input_mouse(60, 20); frames(w3_run, 2);
    w3_click(200, 50);                         /* the field takes the keys: the caret and the box */
    *n = gy__c.ninst; memcpy(out, gy__c.inst, sizeof(gy__inst) * (size_t)gy__mini(*n, 512));
    gy_shutdown();
    return 1;
}
static int t_w3_old_same(void) {
    static gy__inst a[512], b[512];
    int na, nb;
    if (!os_frame(0, a, &na) || !os_frame(1, b, &nb)) return 0;
    CHECK(na == nb && na <= 512 && !memcmp(a, b, sizeof(gy__inst) * (size_t)na), "gy_slider/gy_edit drew %d instances, gy_slider_ex/gy_field %d, or they differ", na, nb);
    LOG("%d instances byte-equal; ", na);
    return w3_open_at(1);
}

/* --- w3_scale: every size from its own formula at every factor -------------------------------------- */
static int w3_scale_at(float f, gy_rect *dip, char *err, int cap) {
    const gy__sizes *z = &gy__c.rs;
    const gy__inst *in;
    int k;
#define SC(cond, ...) do { if (!(cond)) { snprintf(err, (size_t)cap, __VA_ARGS__); return 0; } } while (0)
    if (!w3_open_at(f)) return 0;
    in = w3_nth(W.i0[R_SW], W.i1[R_SW], GY__K_BOX, 0);
    SC(in && in->x1 - in->x0 == 2 * z->check && in->y1 - in->y0 == z->check, "switch track %dx%d, want %dx%d", in ? in->x1 - in->x0 : -1, in ? in->y1 - in->y0 : -1, 2 * z->check, z->check);
    {   const gy__inst *kn = w3_nth(W.i0[R_SW], W.i1[R_SW], GY__K_BOX, 1);
        SC(kn && kn->x1 - kn->x0 == z->check - 4 * z->line && kn->x0 == in->x1 - (z->check - 4 * z->line) - 2 * z->line, "switch knob"); }
    {   const gy_test_text *t; int n = gy_test_texts(&t), i, ok = 0;
        for (i = 0; i < n; i++) if (!strcmp(t[i].s, "A switch")) ok = (int)t[i].r.w == gy__text_w("A switch", NULL) && (int)t[i].r.x == W.r[R_SW].x + 2 * z->check + z->gap;
        SC(ok, "the switch's label is not its measured width at its place"); }
    in = w3_nth(W.i0[R_C3], W.i1[R_C3], GY__K_BOX, 0);
    SC(in && in->x1 - in->x0 == z->check, "check3 box");
    SC(W.r[R_RAD1].y == W.r[R_RAD0].y + z->row_h + z->gap && W.r[R_C3].y == W.r[R_SW].y + z->row_h + z->gap, "rows are not row_h + gap apart");
    SC(W.r[R_ICON].w == z->row_h && W.r[R_ICON].h == z->row_h, "icon button %dx%d, want %d square", W.r[R_ICON].w, W.r[R_ICON].h, z->row_h);
    in = w3_nth(W.i0[R_SPLIT], W.i1[R_SPLIT], GY__K_BOX, 1);
    SC(in && in->x1 - in->x0 == z->button_w, "split arrow part %d wide, want %d", in ? in->x1 - in->x0 : -1, z->button_w);
    in = w3_nth(W.i0[R_VS], W.i1[R_VS], GY__K_BOX, 0);
    SC(in && in->x1 - in->x0 == z->track && in->y1 - in->y0 == gy__dip(80), "vertical track %dx%d, want %dx%d", in ? in->x1 - in->x0 : -1, in ? in->y1 - in->y0 : -1, z->track, gy__dip(80));
    SC(W.r[R_VS].h == gy__lineh() + z->gap + gy__dip(80) + z->gap + gy__lineh(), "vertical slider row %d tall", W.r[R_VS].h);
    {   int cw = W.r[R_KNOB].w, d = gy__mini(cw, 2 * z->row_h);
        SC(W.r[R_KNOB].h == gy__lineh() + z->gap + d, "knob row %d, want %d (diameter %d)", W.r[R_KNOB].h, gy__lineh() + z->gap + d, d); }
    {   const gy__inst *tk = NULL; int i, n = 0;
        for (i = W.i0[R_SL]; i < W.i1[R_SL]; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == gy_theme_get()->text_dim) { tk = &gy__c.inst[i]; n++; }
        SC(n == 21 && tk->x1 - tk->x0 == z->line && tk->y1 - tk->y0 == z->track, "ticks: %d, %dx%d", n, tk ? tk->x1 - tk->x0 : -1, tk ? tk->y1 - tk->y0 : -1); }
    {   const gy__inst *ab = w3_nth(W.i0[R_SPIN], W.i1[R_SPIN], GY__K_BOX, 1);
        SC(ab && ab->x1 - ab->x0 == z->button_w && ab->y1 - ab->y0 == z->row_h, "spinner arrows %d wide", ab ? ab->x1 - ab->x0 : -1); }
    SC(W.r[R_TB].h == gy__dip(140), "text box %d tall, want %d", W.r[R_TB].h, gy__dip(140));
    {   const gy_test_text *t; int n = gy_test_texts(&t), i, ys[16], ny = 0, j;   /* the line pitch: the text box's lines */
        for (i = 0; i < n && ny < 16; i++)
            if ((int)t[i].r.x >= W.r[R_TB].x && (int)t[i].r.y >= W.r[R_TB].y && (int)t[i].r.y < W.r[R_TB].y + W.r[R_TB].h - gy__lineh()) {
                for (j = 0; j < ny && ys[j] != (int)t[i].r.y; j++) {}
                if (j == ny) ys[ny++] = (int)t[i].r.y;
            }
        SC(ny >= 3, "the text box drew %d lines", ny);
        for (j = 1; j < ny; j++) SC(ys[j] - ys[j - 1] == gy__lineh(), "line pitch %d, want %d", ys[j] - ys[j - 1], gy__lineh()); }
    for (k = 0; k < R_N; k++) dip[k] = (gy_rect){ (float)W.r[k].x / f, (float)W.r[k].y / f, (float)W.r[k].w / f, (float)W.r[k].h / f };
#undef SC
    return 1;
}
static int t_w3_scale(void) {
    static const float fs[4] = { 1, 1.25f, 1.5f, 2 };
    gy_rect base[R_N], r[R_N];
    char err[200];
    int i, k;
    for (i = 0; i < 4; i++) {
        gy_shutdown();
        CHECK(w3_scale_at(fs[i], i ? r : base, err, sizeof err), "at %.2f: %s", (double)fs[i], err);
        if (i) for (k = 0; k < R_N; k++) CHECK(gy__absf(r[k].h - base[k].h) <= (k == R_VS || k == R_KNOB ? 2.01f : 1.01f), "at %.2f widget %d is %.2f DIPs tall, at 1 %.2f", (double)fs[i], k, (double)r[k].h, (double)base[k].h);
    }
    {   int j, ok = 0;                         /* the caret: one line wide, a line tall */
        W3RUN(w3_body); w3_click(W.r[R_TB].x + 40, W.r[R_TB].y + 10);
        for (j = W.i0[R_TB]; j < W.i1[R_TB]; j++)
            if (gy__c.inst[j].kind == GY__K_BOX && gy__c.inst[j].col0 == gy_theme_get()->text && gy__c.inst[j].x1 - gy__c.inst[j].x0 == gy__c.rs.line && gy__c.inst[j].y1 - gy__c.inst[j].y0 == gy__lineh()) ok = 1;
        CHECK(ok, "no caret one line wide in the text box");
    }
    LOG("sizes from their formulas at 1, 1.25, 1.5, 2; heights within 1 DIP; ");
    gy_shutdown();
    return w3_open_at(1);
}

/* --- w3_switch ------------------------------------------------------------------------------------- */
static int sw_on, sw_ret, sw_dis, sw_i0, sw_i1;
static gy__ir sw_r;
static void sw_ui(void) {
    int r;
    gy_button("Before");
    if (sw_dis) gy_disable_begin();
    sw_i0 = gy__c.ninst; r = gy_switch("Switch", &sw_on); sw_i1 = gy__c.ninst; sw_r = gy__c.last;
    if (sw_dis) gy_disable_end();
    sw_ret += r;
}
static int t_w3_switch(void) {
    const gy__sizes *z;
    const gy__inst *tr, *kn;
    sw_on = 0; sw_ret = 0; sw_dis = 0;
    if (!open_at(300, 120)) return 0;
    W3RUN(sw_ui); frames(w3_run, 2);
    z = &gy__c.rs;
    tr = w3_nth(sw_i0, sw_i1, GY__K_BOX, 0); kn = w3_nth(sw_i0, sw_i1, GY__K_BOX, 1);
    CHECK(tr && kn && kn->x0 == tr->x0 + 2 * z->line, "off: the knob is not at the track's left + 2 lines");
    w3_click(sw_r.x + 10, w3_cy(sw_r));
    CHECK(sw_on == 1 && sw_ret == 1, "a click gave on %d, %d returns", sw_on, sw_ret);
    tr = w3_nth(sw_i0, sw_i1, GY__K_BOX, 0); kn = w3_nth(sw_i0, sw_i1, GY__K_BOX, 1);
    CHECK(tr && kn && kn->x0 == tr->x1 - (z->check - 4 * z->line) - 2 * z->line, "on: the knob is not at the track's right");
    gy_input_mouse(-100, -100); w3_run();
    w3_tab(2); w3_key(0, GY_KEY_SPACE);
    CHECK(sw_on == 0 && sw_ret == 2, "Tab, Space gave on %d, %d returns", sw_on, sw_ret);
    sw_dis = 1; w3_click(sw_r.x + 10, w3_cy(sw_r));
    CHECK(sw_on == 0 && sw_ret == 2, "disabled, a click changed it");
    sw_dis = 0; gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}

/* --- w3_check3 ------------------------------------------------------------------------------------- */
static int c3_state, c3_i0, c3_i1;
static gy__ir c3_r;
static void c3_ui(void) { gy_button("Before"); c3_i0 = gy__c.ninst; gy_check3("Parent", &c3_state); c3_i1 = gy__c.ninst; c3_r = gy__c.last; }
static int t_w3_check3(void) {
    const gy__inst *g;
    gy__glyph *mg;
    c3_state = GY_CHECK_MIXED;
    if (!open_at(300, 120)) return 0;
    W3RUN(c3_ui); frames(w3_run, 2);
    mg = gy__icon(GY__I_MINUS, gy__c.rs.check);
    g = w3_nth(c3_i0, c3_i1, GY__K_GLYPH, 0);
    CHECK(g && g->u == mg->u && g->v == mg->v, "MIXED does not draw the minus");
    w3_click(c3_r.x + 5, w3_cy(c3_r)); CHECK(c3_state == GY_CHECK_ON, "MIXED + click gave %d", c3_state);
    w3_click(c3_r.x + 5, w3_cy(c3_r)); CHECK(c3_state == GY_CHECK_OFF, "ON + click gave %d", c3_state);
    w3_click(c3_r.x + 5, w3_cy(c3_r)); CHECK(c3_state == GY_CHECK_ON, "OFF + click gave %d", c3_state);
    gy_input_mouse(-100, -100); w3_run();
    w3_tab(2); w3_key(0, GY_KEY_ENTER);
    CHECK(c3_state == GY_CHECK_OFF, "Enter after Tab gave %d", c3_state);
    c3_state = GY_CHECK_MIXED; frames(w3_run, 2);
    return 1;
}

/* --- w3_radio -------------------------------------------------------------------------------------- */
static const char *const rd_items[4] = { "One", "Two", "Three", "Four" };
static int rd_sel, rd_ret, rd_singles, rd_s;
static void rd_ui(void) {
    gy_button("Before");
    rd_ret += gy_radios(rd_items, 4, &rd_sel);
    gy_button("After");
    if (rd_singles) { gy_radio("Alpha", &rd_s, 0); gy_radio("Beta", &rd_s, 1); gy_radio("Gamma", &rd_s, 2); }
}
static int t_w3_radio(void) {
    rd_sel = 1; rd_ret = 0; rd_singles = 0;
    if (!open_at(300, 300)) return 0;
    W3RUN(rd_ui); frames(w3_run, 2);
    CHECK(gy__c.nkf == 3, "%d Tab stops, want 3 (Before, the group, After)", gy__c.nkf);
    CHECK(gy__c.kf[1] == w3_item_id("Two", 1), "the group's stop is not the chosen item");
    w3_tab(2);
    CHECK(gy__c.kfocus == w3_item_id("Two", 1), "Tab did not reach the group");
    w3_key(0, GY_KEY_DOWN); CHECK(rd_sel == 2 && gy__c.kfocus == w3_item_id("Three", 2), "Down gave %d", rd_sel);
    w3_key(0, GY_KEY_DOWN); CHECK(rd_sel == 3, "Down gave %d", rd_sel);
    w3_key(0, GY_KEY_DOWN); CHECK(rd_sel == 0 && gy__c.kfocus == w3_item_id("One", 0), "Down did not wrap: %d", rd_sel);
    w3_key(0, GY_KEY_UP); CHECK(rd_sel == 3, "Up did not wrap back: %d", rd_sel);
    CHECK(rd_ret == 4, "%d changes returned, want 4", rd_ret);
    w3_tab(1); CHECK(gy__c.kfocus == gy__id("After"), "Tab from the group did not reach After");
    {   gy__ir r = gy__c.w3_rect_px[1];       /* a click on "Two" */
        w3_click(r.x + 5, w3_cy(r)); CHECK(rd_sel == 1 && rd_ret == 5, "a click gave %d (%d returns)", rd_sel, rd_ret);
        w3_click(r.x + 5, w3_cy(r)); CHECK(rd_ret == 5, "a click on the chosen one returned 1"); }
    rd_singles = 1; frames(w3_run, 2);
    CHECK(gy__c.nkf == 6, "three gy_radio calls: %d stops in all, want 6", gy__c.nkf);
    rd_sel = 1; rd_singles = 0; gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}

/* --- w3_buttons: icon, image, toggle, link ----------------------------------------------------------- */
static int bt_tog, bt_link, bt_icon;
static int bt_i[4][2];
static gy__ir bt_r[4];
static float bt_f = 1;
static void bt_ui(void) {
    static const float four[4] = { 40, 60, 80, -1 };
    gy_row(4, four);
    bt_i[0][0] = gy__c.ninst; bt_icon += gy_button_icon("Add one##x", GY_ICON_PLUS); bt_i[0][1] = gy__c.ninst; bt_r[0] = gy__c.last;
    bt_i[1][0] = gy__c.ninst; gy_button_image("Picture##x", W.img, 24, 16); bt_i[1][1] = gy__c.ninst; bt_r[1] = gy__c.last;
    bt_i[2][0] = gy__c.ninst; gy_button_toggle("Toggle##x", &bt_tog); bt_i[2][1] = gy__c.ninst; bt_r[2] = gy__c.last;
    bt_i[3][0] = gy__c.ninst; bt_link += gy_link("A link##x"); bt_i[3][1] = gy__c.ninst; bt_r[3] = gy__c.last;
}
static int t_w3_buttons(void) {
    const gy__inst *g;
    int k;
    bt_tog = 0; bt_link = 0; bt_icon = 0;
    for (k = 0; k < 2; k++) {
        float f = k ? 2.0f : 1.0f;
        gy_shutdown();
        if (!open_at((int)(420 * f), (int)(120 * f))) return 0;
        if (k) gy_scale_set(f);
        w3_reset();
        W3RUN(bt_ui); frames(w3_run, 2);
        g = w3_nth(bt_i[1][0], bt_i[1][1], GY__K_IMAGE, 0);
        CHECK(g && g->x1 - g->x0 == gy__dip(24) && g->y1 - g->y0 == gy__dip(16) && w3_count(bt_i[1][0], bt_i[1][1], GY__K_IMAGE) == 1,
              "at %.0f the image is %dx%d, want %dx%d", (double)f, g ? g->x1 - g->x0 : -1, g ? g->y1 - g->y0 : -1, gy__dip(24), gy__dip(16));
    }
    gy_shutdown();
    if (!open_at(420, 120)) return 0;
    w3_reset(); frames(w3_run, 2);
    CHECK(w3_count(bt_i[0][0], bt_i[0][1], GY__K_GLYPH) == 1, "the icon button draws text");
    g = w3_nth(bt_i[0][0], bt_i[0][1], GY__K_GLYPH, 0);
    CHECK(g->x0 == bt_r[0].x + (bt_r[0].w - gy__c.rs.check) / 2 && g->y0 == bt_r[0].y + (bt_r[0].h - gy__c.rs.check) / 2, "the icon is not centred");
    gy_input_mouse(w3_cx(bt_r[0]), w3_cy(bt_r[0])); w3_run(); tick(600); w3_run();
    CHECK(w3_text_has("Add one"), "no tooltip with the label's text after 500 ms");
    CHECK(!w3_text_has("##"), "the tooltip shows the ## part");
    w3_click(w3_cx(bt_r[0]), w3_cy(bt_r[0])); CHECK(bt_icon == 1, "the icon button did not click");
    w3_click(w3_cx(bt_r[2]), w3_cy(bt_r[2])); CHECK(bt_tog == 1, "the toggle did not latch");
    gy_input_mouse(-100, -100); w3_run();
    g = w3_nth(bt_i[2][0], bt_i[2][1], GY__K_BOX, 0);
    CHECK(g && g->col0 == gy_theme_get()->accent, "a latched toggle is not drawn in the accent");
    w3_click(w3_cx(bt_r[2]), w3_cy(bt_r[2])); CHECK(bt_tog == 0, "the toggle did not unlatch");
    gy_input_mouse(-100, -100); w3_run();
    CHECK(w3_count(bt_i[3][0], bt_i[3][1], GY__K_BOX) == 0, "a link at rest draws a box");
    gy_input_mouse(bt_r[3].x + 3, w3_cy(bt_r[3])); w3_run();
    CHECK(w3_count(bt_i[3][0], bt_i[3][1], GY__K_BOX) == 1, "a hovered link draws %d boxes, want 1 (the underline)", w3_count(bt_i[3][0], bt_i[3][1], GY__K_BOX));
    gy_input_mouse(-100, -100); w3_run();
    w3_tab_to(gy__id("A link##x")); w3_key(0, GY_KEY_ENTER);
    CHECK(bt_link == 1, "Enter on the link after Tab: %d", bt_link);
    gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}

/* --- w3_split -------------------------------------------------------------------------------------- */
static int sp_choice, sp_ret, sp_main, sp_last;
static gy__ir sp_r;
static void sp_ui(void) {
    int before = sp_choice, r;
    gy_button("Before");
    r = gy_button_split("Run##sp", &sp_choice, "Build\0Test\0Clean\0");
    sp_r = gy__c.last; sp_last = r;
    if (r) { sp_ret++; if (sp_choice == before) sp_main++; }
}
static int sp_row_y(int i) { return sp_r.y + sp_r.h + 2 * gy__c.rs.line + gy__c.rs.radius + i * (gy__c.rs.row_h + gy__c.rs.gap) + gy__c.rs.row_h / 2; }
static int sp_hl(void) {                       /* the row under the select BOX, -1 none */
    const gy__inst *s = w3_find_col(GY__K_BOX, gy_theme_get()->select);
    int i;
    if (!s) return -1;
    for (i = 0; i < 3; i++) if (sp_row_y(i) >= s->y0 && sp_row_y(i) < s->y1) return i;
    return -2;
}
static int t_w3_split(void) {
    uint32_t aid;
    int ax, mx;
    sp_choice = 1; sp_ret = sp_main = 0;
    if (!open_at(360, 260)) return 0;
    W3RUN(sp_ui); frames(w3_run, 2);
    aid = gy__id("Run##sp") ^ 0x5B17u;
    ax = sp_r.x + sp_r.w - gy__c.rs.button_w / 2; mx = sp_r.x + (sp_r.w - gy__c.rs.button_w) / 2;
    w3_click(mx, w3_cy(sp_r));
    CHECK(sp_ret == 1 && sp_main == 1 && sp_choice == 1 && gy__c.popup_id != aid, "the main part: %d returns, choice %d", sp_ret, sp_choice);
    w3_click(ax, w3_cy(sp_r));
    CHECK(gy__c.popup_id == aid && sp_ret == 1, "the arrow did not open the list");
    w3_click(mx, sp_row_y(2));
    CHECK(sp_choice == 2 && sp_ret == 2 && sp_main == 1 && gy__c.popup_id != aid, "a pick of item 2: choice %d, %d returns", sp_choice, sp_ret);
    w3_click(ax, w3_cy(sp_r)); CHECK(gy__c.popup_id == aid, "the arrow did not open the list again");
    w3_key(0, GY_KEY_ESC); CHECK(gy__c.popup_id != aid && sp_choice == 2, "Esc did not close it");
    /* keys */
    sp_choice = 1; sp_ret = sp_main = 0;
    gy_input_mouse(-100, -100); w3_run();
    w3_tab_to(gy__id("Run##sp"));
    CHECK(gy__c.kfocus == gy__id("Run##sp"), "Tab did not reach the split button");
    gy_input_key(GY_KEY_DOWN, 1); w3_run();
    CHECK(gy__c.popup_id == aid && gy__state(gy__id("Run##sp"))->i1 == 1, "Down did not open the list on row 1");
    CHECK(sp_hl() == 1, "the navy row is %d, want 1 on the opening frame", sp_hl());
    gy_input_key(GY_KEY_DOWN, 0); w3_run();
    w3_key(0, GY_KEY_DOWN); CHECK(sp_hl() == 2, "Down: the navy row is %d, want 2", sp_hl());
    w3_key(0, GY_KEY_DOWN); CHECK(sp_hl() == 2, "Down at the last row moved it to %d", sp_hl());
    w3_key(0, GY_KEY_UP); CHECK(sp_hl() == 1, "Up: %d", sp_hl());
    w3_key(0, GY_KEY_DOWN);
    CHECK(w3_key(0, GY_KEY_ENTER) == 1, "Enter was not taken");
    CHECK(sp_choice == 2 && sp_ret == 1 && sp_main == 0 && gy__c.popup_id != aid, "Enter: choice %d, %d returns, %d main runs", sp_choice, sp_ret, sp_main);
    /* the list opened by a click takes the same keys; Esc closes with the choice unchanged */
    w3_click(ax, w3_cy(sp_r)); gy_input_mouse(-100, -100); w3_run();
    w3_key(0, GY_KEY_UP); CHECK(sp_hl() == 1, "a clicked-open list: Up gave %d", sp_hl());
    w3_key(0, GY_KEY_ESC); CHECK(gy__c.popup_id != aid && sp_choice == 2, "Esc changed the choice or kept the list");
    return 1;
}
static int t_w3_split_open(void) {
    sp_choice = 1; sp_ret = sp_main = 0;
    if (!open_at(360, 260)) return 0;
    W3RUN(sp_ui); frames(w3_run, 2);
    w3_click(sp_r.x + sp_r.w - gy__c.rs.button_w / 2, w3_cy(sp_r));
    gy_input_mouse(sp_r.x + 40, sp_row_y(2)); frames(w3_run, 2);
    return 1;
}

/* --- w3_repeat: Windows' keyboard delay and rate, the cap, idle after ------------------------------- */
static BOOL (WINAPI *rp_prev)(UINT, UINT, PVOID, UINT);
static int rp_hc;
static BOOL WINAPI rp_spi(UINT a, UINT n, PVOID p, UINT w) {
    if (a == SPI_GETKEYBOARDDELAY) { *(UINT *)p = 0; return TRUE; }
    if (a == SPI_GETKEYBOARDSPEED) { *(UINT *)p = 31; return TRUE; }
    if (a == SPI_GETHIGHCONTRAST) rp_hc++;
    return rp_prev(a, n, p, w);
}
static int rp_fires, rp_last;
static gy__ir rp_r;
static void rp_ui(void) { gy_button("Before"); rp_last = gy_button_repeat("Repeat"); rp_r = gy__c.last; rp_fires += rp_last; }
static int rp_inner(void) {
    unsigned t0;
    int period = (int)(1000.0f / (2.5f + 31.0f * 27.5f / 31.0f)), i, want, d0;
    gy_theme th0;
    rp_fires = 0;
    if (!open_at(300, 120)) return 0;
    rp_prev = gy__os.spi; gy__os.spi = rp_spi; rp_hc = 0;
    th0 = *gy_theme_get();
    gy__contrast_check();
    CHECK(rp_hc == 1 && !memcmp(&th0, gy_theme_get(), sizeof th0), "the high-contrast question did not pass through, or the theme moved");
    W3RUN(rp_ui); frames(w3_run, 2);
    gy_input_mouse(w3_cx(rp_r), w3_cy(rp_r)); w3_run();
    t0 = g_now;
    gy_input_button(0, 1); w3_run();
    CHECK(rp_last == 1 && gy_get_stats().next_wake_ms - t0 == 250, "the press: %d fires, wake in %u ms", rp_last, gy_get_stats().next_wake_ms - t0);
    for (i = 10; i <= 1000; i += 10) {
        tick(10); w3_run();
        if (g_now - t0 < 250) CHECK(rp_last == 0, "a fire before the delay at %u", g_now - t0);
        if (rp_last) { unsigned nw = gy_get_stats().next_wake_ms; CHECK((int)(nw - g_now) > 0 && (int)(nw - g_now) <= period, "after a fire the wake is %d ms away", (int)(nw - g_now)); }
    }
    want = 1 + 1 + (1000 - 250) / period;
    CHECK(rp_fires == want, "%d fires over a 1,000 ms hold, want %d (period %d ms)", rp_fires, want, period);
    tick(2000); w3_run();
    CHECK(rp_last == 10, "a 2,000 ms jump gave %d fires, want 10 (the cap)", rp_last);
    d0 = rp_fires;
    gy_input_mouse(-100, -100); w3_run();
    for (i = 0; i < 30; i++) { tick(10); w3_run(); }
    CHECK(rp_fires == d0, "%d fires with the mouse off it", rp_fires - d0);
    gy_input_mouse(w3_cx(rp_r), w3_cy(rp_r)); w3_run();
    for (i = 0; i < 30; i++) { tick(10); w3_run(); }
    CHECK(rp_fires > d0, "back over it: no fires");
    gy_input_button(0, 0); w3_run();
    CHECK(gy_get_stats().next_wake_ms == 0, "after the release a wake is still asked for");
    {   int drawn = gy_get_stats().frames_drawn;
        for (i = 0; i < 50; i++) { tick(10); w3_run(); }
        CHECK(gy_get_stats().frames_drawn == drawn, "50 frames after the release drew %d", gy_get_stats().frames_drawn - drawn); }
    LOG("period %d ms, %d fires over 1 s, the cap 10, paused off it, idle after; ", period, want);
    return 1;
}
static int t_w3_repeat(void) { gy__os_t keep = gy__os; int ok = rp_inner(); gy__os = keep; return ok; }

/* --- w3_slider_ex: step, ticks, fmt, log ------------------------------------------------------------ */
static float sx_v, sx_lo, sx_hi, sx_step;
static int sx_flags, sx_i0, sx_i1, sx_old;
static const char *sx_fmt;
static gy__ir sx_r;
static void sx_ui(void) {
    gy_button("Before");
    sx_i0 = gy__c.ninst;
    if (sx_old) gy_slider("S##x", &sx_v, sx_lo, sx_hi); else gy_slider_ex("S##x", &sx_v, sx_lo, sx_hi, sx_step, sx_fmt, sx_flags);
    sx_i1 = gy__c.ninst; sx_r = gy__c.last;
}
static void sx_set(float v, float lo, float hi, float step, const char *fmt, int flags) { sx_v = v; sx_lo = lo; sx_hi = hi; sx_step = step; sx_fmt = fmt; sx_flags = flags; sx_old = 0; frames(w3_run, 2); }
static int sx_ticks(void) { int i, n = 0; for (i = sx_i0; i < sx_i1; i++) n += gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == gy_theme_get()->text_dim; return n; }
static const gy__inst *sx_tick(int k) { int i; for (i = sx_i0; i < sx_i1; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == gy_theme_get()->text_dim && k-- == 0) return &gy__c.inst[i]; return NULL; }
static void sx_drag_to(int x) { gy_input_mouse(sx_r.x + 2, w3_cy(sx_r)); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_mouse(x, w3_cy(sx_r)); w3_run(); gy_input_button(0, 0); w3_run(); gy_input_mouse(-100, -100); w3_run(); }
static int sx_x_of_t(float t) { return sx_r.x + gy__c.rs.knob / 2 + (int)((float)(sx_r.w - gy__c.rs.knob) * t); }
static int t_w3_slider_ex(void) {
    int i, k;
    if (!open_at(420, 120)) return 0;
    W3RUN(sx_ui);
    sx_set(0, 0, 10, 0.5f, NULL, 0);
    for (i = 0; i < 200; i++) {                /* a drag lands on multiples */
        sx_drag_to(sx_r.x + (int)((unsigned)(i * 2654435761u) % (unsigned)sx_r.w));
        CHECK(gy__absf(sx_v * 2 - (float)(int)(sx_v * 2 + 0.5f)) < 1e-4f, "a drag gave %f, not a multiple of 0.5", (double)sx_v);
    }
    sx_set(0, 0, 10, 0.5f, NULL, GY_SLIDER_TICKS); CHECK(sx_ticks() == 21, "step 0.5 over 0..10: %d ticks, want 21", sx_ticks());
    sx_set(0, 0, 10, 0.01f, NULL, GY_SLIDER_TICKS); CHECK(sx_ticks() == 11, "step 0.01: %d ticks, want 11", sx_ticks());
    sx_set(2.5f, 0, 10, 0, "%.1f px", 0); w3_run(); CHECK(w3_text_has("2.5 px"), "fmt \"%%.1f px\" did not show 2.5 px");
    sx_set(2.5f, 0, 10, 0, "%s %d", 0); w3_run(); CHECK(w3_text_has("2.50"), "a bad fmt did not fall back to %%.2f");
    sx_set(1, 1, 1000, 0, NULL, GY_SLIDER_LOG);
    sx_drag_to(sx_x_of_t(0.5f)); CHECK(gy__absf(sx_v - 31.62f) < 31.62f * 0.005f + 0.3f, "LOG middle gave %f", (double)sx_v);
    sx_drag_to(sx_r.x - 50); CHECK(sx_v == 1, "LOG t = 0 gave %f", (double)sx_v);
    sx_drag_to(sx_r.x + sx_r.w + 50); CHECK(sx_v == 1000, "LOG t = 1 gave %f", (double)sx_v);
    sx_set(1, 1, 1000, 0, NULL, GY_SLIDER_LOG);
    w3_tab_to(gy__id("S##x"));
    for (k = 0; k < 10; k++) w3_key(0, GY_KEY_RIGHT);
    CHECK(gy__absf(sx_v - 31.62f) < 0.5f, "10 Right presses on a LOG slider gave %f, want about 31.62", (double)sx_v);
    for (k = 0; k < 10; k++) w3_key(0, GY_KEY_RIGHT);
    CHECK(sx_v == 1000, "20 Right presses gave %f", (double)sx_v);
    sx_set(1, 1, 1000, 0, NULL, GY_SLIDER_LOG); gy_input_mouse(w3_cx(sx_r), w3_cy(sx_r)); w3_run(); gy_input_wheel(1); w3_run();
    CHECK(gy__absf(sx_v - 1.4125f) < 0.01f, "one wheel notch on LOG gave %f, want 10^(3/20)", (double)sx_v);
    gy_input_mouse(-100, -100); w3_run();
    sx_set(1, 1, 1000, 5, NULL, GY_SLIDER_LOG); w3_key(0, GY_KEY_RIGHT);
    CHECK(sx_v == 6, "LOG step 5: Right from 1 gave %f, want 6", (double)sx_v);
    for (k = 0; k < 2; k++) {                  /* TICKS, step 0: 11 at t = 0 .. 1 */
        sx_set(1, 1, 1000, 0, NULL, GY_SLIDER_TICKS | (k ? GY_SLIDER_LOG : 0));
        CHECK(sx_ticks() == 11, "step 0 TICKS%s: %d ticks", k ? " LOG" : "", sx_ticks());
        for (i = 0; i < 11; i++) CHECK(sx_tick(i)->x0 == sx_x_of_t((float)i / 10) - gy__c.rs.line / 2, "tick %d at %d", i, sx_tick(i)->x0);
    }
    sx_set(1, 1, 1000, 100, NULL, GY_SLIDER_TICKS | GY_SLIDER_LOG);
    CHECK(sx_ticks() == 10 || sx_ticks() == 11, "TICKS LOG step 100: %d ticks", sx_ticks());
    CHECK(sx_tick(1)->x0 == sx_x_of_t(gy__log2f(101) / gy__log2f(1000)) - gy__c.rs.line / 2, "the tick of 101 is not at its log place");
    sx_set(5, 0, 10, 0, NULL, GY_SLIDER_NOVALUE); w3_run(); CHECK(!w3_text_has("5.00"), "NOVALUE drew the value");
    {   static const float ends[3][2] = { { 0, 10 }, { -5, 5 }, { 3, 3 } };   /* LOG ignored: exactly linear */
        for (k = 0; k < 3; k++) {
            static gy__inst a[256];
            int na; float va;
            sx_set(ends[k][0], ends[k][0], ends[k][1], 0, NULL, 0); sx_drag_to(w3_cx(sx_r)); w3_key(0, GY_KEY_RIGHT);
            gy_input_mouse(w3_cx(sx_r), w3_cy(sx_r)); w3_run(); gy_input_wheel(1); w3_run(); gy_input_mouse(-100, -100); w3_run();
            va = sx_v; na = sx_i1 - sx_i0; memcpy(a, gy__c.inst + sx_i0, sizeof(gy__inst) * (size_t)gy__mini(na, 256));
            sx_set(ends[k][0], ends[k][0], ends[k][1], 0, NULL, GY_SLIDER_LOG); sx_drag_to(w3_cx(sx_r)); w3_key(0, GY_KEY_RIGHT);
            gy_input_mouse(w3_cx(sx_r), w3_cy(sx_r)); w3_run(); gy_input_wheel(1); w3_run(); gy_input_mouse(-100, -100); w3_run();
            CHECK(sx_v == sx_v && sx_v == va && sx_i1 - sx_i0 == na && !memcmp(a, gy__c.inst + sx_i0, sizeof(gy__inst) * (size_t)gy__mini(na, 256)),
                  "LOG over %g..%g differs from linear (%f against %f)", (double)ends[k][0], (double)ends[k][1], (double)sx_v, (double)va);
        }
    }
    /* the old keys: a plain gy_slider leaves PgUp/PgDn/Home/End to the app; gy_slider_ex takes them */
    sx_set(5, 0, 10, 0, NULL, 0); sx_old = 1; frames(w3_run, 2);
    gy_input_mouse(-100, -100); w3_run(); w3_tab_to(gy__id("S##x"));
    {   int keys[4] = { GY_KEY_PGUP, GY_KEY_PGDN, GY_KEY_HOME, GY_KEY_END };
        for (k = 0; k < 4; k++) {
            int seen = w3_app_sees(0, keys[k]);
            CHECK(sx_v == 5 && seen, "gy_slider: key %d changed it or did not reach the app", keys[k]);
        }
        sx_old = 0; frames(w3_run, 2); w3_tab_to(gy__id("S##x"));
        w3_key(0, GY_KEY_PGUP); CHECK(gy__absf(sx_v - 6) < 1e-4f, "gy_slider_ex PgUp gave %f", (double)sx_v);
        w3_key(0, GY_KEY_HOME); CHECK(sx_v == 0, "Home gave %f", (double)sx_v);
        w3_key(0, GY_KEY_END); CHECK(sx_v == 10, "End gave %f", (double)sx_v);
        w3_key(0, GY_KEY_PGDN); CHECK(gy__absf(sx_v - 9) < 1e-4f, "PgDn gave %f", (double)sx_v);
    }
    sx_set(0.25f, 0, 1, 0.05f, "%.2f", GY_SLIDER_TICKS);
    return 1;
}

/* --- w3_vslider ------------------------------------------------------------------------------------ */
static float vs_v;
static gy__ir vs_r;
static int vs_i0, vs_i1, vs_below;
static void vs_ui(void) { gy_button("Before"); vs_i0 = gy__c.ninst; gy_vslider("V##t", &vs_v, 0, 10, 1, 100); vs_i1 = gy__c.ninst; vs_r = gy__c.last; gy_button("Below"); vs_below = gy__c.last.y; }
static int t_w3_vslider(void) {
    const gy__inst *tr;
    int k;
    for (k = 0; k < 2; k++) {
        float f = k ? 2.0f : 1.0f;
        gy_shutdown();
        if (!open_at((int)(300 * f), (int)(300 * f))) return 0;
        if (k) gy_scale_set(f);
        vs_v = 3; W3RUN(vs_ui); frames(w3_run, 2);
        CHECK(vs_below == vs_r.y + gy__lineh() + gy__c.rs.gap + gy__dip(100) + gy__c.rs.gap + gy__lineh() + gy__c.rs.gap,
              "at %.0f the next widget is at %d, want the row's own height", (double)f, vs_below);
    }
    tr = w3_nth(vs_i0, vs_i1, GY__K_BOX, 0);
    gy_input_mouse(w3_cx(vs_r), tr->y1 - 1); w3_run(); gy_input_button(0, 1); w3_run();
    CHECK(vs_v == 0, "the track's bottom gave %f", (double)vs_v);
    gy_input_mouse(w3_cx(vs_r), tr->y0); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(vs_v == 10, "the track's top gave %f", (double)vs_v);
    gy_input_mouse(-100, -100); w3_run();
    w3_tab_to(gy__id("V##t"));
    w3_key(0, GY_KEY_DOWN); CHECK(vs_v == 9, "Down gave %f", (double)vs_v);
    w3_key(0, GY_KEY_UP); CHECK(vs_v == 10, "Up gave %f", (double)vs_v);
    w3_key(0, GY_KEY_PGDN); CHECK(vs_v == 9, "PgDn gave %f", (double)vs_v);
    w3_key(0, GY_KEY_HOME); CHECK(vs_v == 0, "Home gave %f", (double)vs_v);
    w3_key(0, GY_KEY_END); CHECK(vs_v == 10, "End gave %f", (double)vs_v);
    vs_v = 3; frames(w3_run, 2);
    return 1;
}

/* --- w3_range: two knobs never cross -------------------------------------------------------------- */
static float ra_a, ra_b, ra_step;
static gy__ir ra_r;
static void ra_ui(void) { gy_button("Before"); gy_range("R##t", &ra_a, &ra_b, 0, 20, ra_step); ra_r = gy__c.last; gy_button("After"); }
static int ri_a, ri_b;
static void ri_ui(void) { gy_range_i("Ri##t", &ri_a, &ri_b, 0, 9); }
static int t_w3_range(void) {
    unsigned rng = 0x5EEDu;
    int i, bad = 0, nev = QN(2000) < 400 ? 400 : QN(2000);
    ra_a = 4; ra_b = 12; ra_step = 1;
    if (!open_at(420, 160)) return 0;
    W3RUN(ra_ui); frames(w3_run, 2);
    CHECK(gy__c.nkf == 4, "%d Tab stops, want 4 (two for the range)", gy__c.nkf);
    {   int travel = ra_r.w - gy__c.rs.knob, xb = ra_r.x + gy__c.rs.knob / 2 + (int)((float)travel * ra_b / 20);
        gy_input_mouse(xb - 3, w3_cy(ra_r)); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_mouse(xb + 40, w3_cy(ra_r)); w3_run(); gy_input_button(0, 0); w3_run();
        CHECK(ra_a == 4 && ra_b != 12, "a press nearer b moved a (%f) or not b", (double)ra_a); }
    ra_a = ra_b = 10; frames(w3_run, 2);
    {   int travel = ra_r.w - gy__c.rs.knob, x = ra_r.x + gy__c.rs.knob / 2 + (int)((float)travel * 10 / 20);
        gy_input_mouse(x + 1, w3_cy(ra_r)); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_mouse(x + 60, w3_cy(ra_r)); w3_run(); gy_input_button(0, 0); w3_run();
        CHECK(ra_a == 10 && ra_b > 10, "a tie, press to the right: a %f b %f", (double)ra_a, (double)ra_b);
        ra_a = ra_b = 10; frames(w3_run, 2);
        gy_input_mouse(x - 1, w3_cy(ra_r)); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_mouse(x - 60, w3_cy(ra_r)); w3_run(); gy_input_button(0, 0); w3_run();
        CHECK(ra_b == 10 && ra_a < 10, "a tie, press to the left: a %f b %f", (double)ra_a, (double)ra_b); }
    ra_a = 4; ra_b = 12; frames(w3_run, 2);
    for (i = 0; i < nev; i++) {                /* the fuzz */
        unsigned r;
        rng = rng * 1103515245u + 12345u; r = (rng >> 16) % 100;
        if (r < 30) { gy_input_mouse(ra_r.x + (int)((rng >> 8) % (unsigned)(ra_r.w + 40)) - 20, w3_cy(ra_r)); gy_input_button(0, (rng >> 4) & 1); }
        else if (r < 50) gy_input_mouse(ra_r.x + (int)((rng >> 8) % (unsigned)(ra_r.w + 40)) - 20, w3_cy(ra_r) + (int)((rng >> 3) % 9) - 4);
        else if (r < 60) gy_input_key(GY_KEY_TAB, 1);
        else if (r < 85) { static const int ks[6] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_PGUP, GY_KEY_PGDN, GY_KEY_HOME, GY_KEY_END }; gy_input_key(ks[(rng >> 9) % 6], 1); }
        else gy_input_wheel(((rng >> 7) & 1) ? 1.0f : -1.0f);
        w3_run();
        gy_input_key(GY_KEY_TAB, 0);
        if (!(0 <= ra_a && ra_a <= ra_b && ra_b <= 20) || ra_a != (float)(int)ra_a || ra_b != (float)(int)ra_b) bad++;
    }
    gy_input_button(0, 0); gy_input_mouse(-100, -100); w3_run();
    CHECK(!bad, "%d frames of %d broke lo <= a <= b <= hi or the step", bad, nev);
    ri_a = 2; ri_b = 7; W3RUN(ri_ui); frames(w3_run, 2);
    gy__c.kfocus = 0; w3_tab(1); w3_key(0, GY_KEY_RIGHT);
    CHECK(ri_a == 3 && ri_b == 7, "gy_range_i: Right on a gave %d..%d", ri_a, ri_b);
    LOG("%d fuzz events: a, b stayed ordered and on the step; ", nev);
    W3RUN(ra_ui); ra_a = 4; ra_b = 12; frames(w3_run, 2);
    return 1;
}

/* --- w3_knob ------------------------------------------------------------------------------------- */
static float kn_v;
static gy__ir kn_r;
static int kn_i0, kn_i1;
static void kn_ui(void) { gy_button("Before"); kn_i0 = gy__c.ninst; gy_knob("K##t", &kn_v, 0, 1, 0.5f, "%.2f"); kn_i1 = gy__c.ninst; kn_r = gy__c.last; }
static int kn_open(float v) { kn_v = v; if (!open_at(300, 200)) return 0; W3RUN(kn_ui); gy_input_mouse(-100, -100); frames(w3_run, 2); return 1; }
static int t_w3_knob(void) {
    int k, e8;
    float ts[3] = { 0, 0.5f, 1 };
    for (k = 0; k < 3; k++) {
        int want = 24 + (int)(24 * ts[k] + 0.999f) + 1, n;
        gy_shutdown(); if (!kn_open(ts[k])) return 0;
        n = w3_count(kn_i0, kn_i1, GY__K_LINE);
        CHECK(n == want, "at t = %.1f: %d lines, want %d", (double)ts[k], n, want);
    }
    gy_shutdown(); if (!kn_open(0)) return 0;
    e8 = gy__px(8.0f);
    {   int cx = w3_cx(kn_r), cy = kn_r.y + gy__lineh() + gy__c.rs.gap + 10;
        gy_input_mouse(cx, cy); w3_run(); gy_input_button(0, 1); w3_run();
        gy_input_mouse(cx, cy - e8 / 2); w3_run(); gy_input_mouse(cx, cy - e8); w3_run();
        CHECK(gy__absf(kn_v - 1) < 1e-4f, "a drag up 8 em gave %f", (double)kn_v);
        gy_input_button(0, 0); w3_run();
        kn_v = 0; tick(1000); frames(w3_run, 2);
        gy_input_key(GY_KEY_SHIFT, 1);
        gy_input_mouse(cx, cy); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_mouse(cx, cy - e8); w3_run(); gy_input_button(0, 0); w3_run();
        gy_input_key(GY_KEY_SHIFT, 0); w3_run();
        CHECK(gy__absf(kn_v - 0.1f) < 1e-4f, "Shift: a drag of 8 em gave %f, want 0.1", (double)kn_v);
        tick(1000); kn_v = 0.9f; frames(w3_run, 1);
        gy_input_mouse(cx, cy); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
        tick(50); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
        CHECK(kn_v == 0.5f, "a double-click gave %f, want def 0.5", (double)kn_v);
    }
    gy_input_mouse(-100, -100); w3_run();
    w3_tab_to(gy__id("K##t")); w3_key(0, GY_KEY_UP); CHECK(gy__absf(kn_v - 0.55f) < 1e-4f, "Up gave %f", (double)kn_v);
    w3_key(0, GY_KEY_HOME); CHECK(kn_v == 0, "Home gave %f", (double)kn_v);
    w3_key(0, GY_KEY_PGUP); CHECK(gy__absf(kn_v - 0.1f) < 1e-4f, "PgUp gave %f", (double)kn_v);
    w3_key(0, GY_KEY_END); CHECK(kn_v == 1, "End gave %f", (double)kn_v);
    gy_shutdown();
    return kn_open(0.5f);
}
static int t_w3_knob_0(void) { return kn_open(0); }
static int t_w3_knob_50(void) { return kn_open(0.5f); }
static int t_w3_knob_100(void) { return kn_open(1); }

/* --- w3_spin --------------------------------------------------------------------------------------- */
static float spa, spb;
static int spr, spra, sprb, sp_two, sp_bits;
static gy__ir spr_a, spr_b;
static void spn_ui(void) {
    int r;
    gy_button("Before");
    if (sp_two) { r = gy_spin("B##sp", &spb, 1, 0, 100, "%.1f"); spr_b = gy__c.last; sprb += r; sp_bits |= r; }
    r = gy_spin("A##sp", &spa, 1, 0, 100, "%.1f"); spr_a = gy__c.last; spra += r; sp_bits |= r;
    gy_button("After");
}
static uint32_t spn_fid(void) { return gy__id("A##sp"); }
static int spn_slot(void) { return gy__c.numtype_id[0] == spn_fid() ? 0 : gy__c.numtype_id[1] == spn_fid() ? 1 : -1; }
static int t_w3_spin(void) {
    gy__os_t keep = gy__os;
    char u15[256];
    int i, k, ax, ok = 0, up_y, dn_y;
    spa = 12; spra = 0; sp_two = 0;
    if (!open_at(360, 160)) return 0;
    rp_prev = gy__os.spi; gy__os.spi = rp_spi;
    W3RUN(spn_ui); frames(w3_run, 2);
    memcpy(u15, gy__c.undo[15], 256);
    ax = spr_a.x + spr_a.w - gy__c.rs.button_w / 2; up_y = spr_a.y + spr_a.h / 4; dn_y = spr_a.y + spr_a.h * 3 / 4;
    {   int period = (int)(1000.0f / 30.0f), want = 1 + 1 + (1000 - 250) / period;   /* the up arrow held 1 s */
        gy_input_mouse(ax, up_y); w3_run(); gy_input_button(0, 1); w3_run();
        for (i = 0; i < 100; i++) { tick(10); w3_run(); }
        gy_input_button(0, 0); w3_run(); gy_input_mouse(-100, -100); w3_run();
        CHECK_G(spa == 12 + want, "the up arrow held 1 s gave %f, want %d", (double)spa, 12 + want); }
    spa = 12; frames(w3_run, 2);
    w3_tab_to(spn_fid());
    CHECK_G(gy__c.focus == spn_fid() && spn_slot() >= 0, "Tab did not give the spinner's field the keys and a slot");
    CHECK_G(w3_key(0, GY_KEY_UP) == 1 && spa == 13, "Up: %f", (double)spa);
    CHECK_G(w3_key(0, GY_KEY_DOWN) == 1 && spa == 12, "Down: %f", (double)spa);
    CHECK_G(w3_key(0, GY_KEY_PGUP) == 1 && spa == 22, "PgUp: %f", (double)spa);
    CHECK_G(w3_key(0, GY_KEY_PGDN) == 1 && spa == 12, "PgDn: %f", (double)spa);
    CHECK_G(!strcmp(gy__c.numtype[spn_slot()], "12.0"), "the field shows \"%s\"", gy__c.numtype[spn_slot()]);
    w3_type("7"); w3_key(0, GY_KEY_UP);
    CHECK_G(spa == 8, "typed 7 then Up gave %f, want 8", (double)spa);
    gy_unfocus(); w3_run();
    CHECK_G(spn_slot() < 0, "after leaving, a slot still carries the field's id");
    {   int keys[4] = { GY_KEY_UP, GY_KEY_DOWN, GY_KEY_PGUP, GY_KEY_PGDN };
        for (k = 0; k < 4; k++) {
            int seen = w3_app_sees(0, keys[k]);
            CHECK_G(seen && spa == 8, "after leaving, key %d did not reach the app", keys[k]);
        }
    }
    w3_click(spr_a.x + spr_a.w / 2, w3_cy(spr_a));
    CHECK_G(gy__c.focus == spn_fid() && w3_key(0, GY_KEY_UP) == 1 && spa == 9, "after a click, Up gave %f", (double)spa);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("12.5"); w3_key(0, GY_KEY_ENTER);
    CHECK_G(spa == 12.5f, "12.5 Enter gave %f", (double)spa);
    spra = 0;
    w3_key(GY_MOD_CTRL, 'A'); w3_type("99");
    gy_input_key(GY_KEY_ESC, 1); w3_run();
    CHECK_G(spa == 12.5f && spn_slot() < 0, "Esc: %f, slot %d", (double)spa, spn_slot());
    gy_input_key(GY_KEY_ESC, 0); w3_run();
    CHECK_G(w3_text_has("12.5") && spra == 0, "after Esc the old value is not shown, or a frame returned 1");
    gy_unfocus(); w3_run();
    w3_click(spr_a.x + spr_a.w / 2, w3_cy(spr_a)); w3_key(GY_MOD_CTRL, 'A'); w3_type("99"); spra = 0;
    w3_tab(1);
    CHECK_G(spa == 99 && spra == 1, "99 then Tab: %f, %d returns", (double)spa, spra);
    /* the arrow while typing */
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_TAB, 1); w3_run(); gy_input_key(GY_KEY_TAB, 0); gy_input_key(GY_KEY_SHIFT, 0); w3_run();
    CHECK_G(gy__c.focus == spn_fid(), "Shift+Tab did not come back to the spinner");
    w3_key(GY_MOD_CTRL, 'A'); w3_type("7"); spra = 0;
    {   int f0 = gy__c.focus == spn_fid(), done;
        gy_input_mouse(ax, up_y); w3_run(); gy_input_button(0, 1); w3_run();
        done = gy__c.focus == spn_fid();
        gy_input_button(0, 0); w3_run();
        CHECK_G(f0 && done && gy__c.focus == spn_fid() && spa == 8, "click up while typing 7: %f, focus %d", (double)spa, gy__c.focus == spn_fid());
        CHECK_G(!strcmp(gy__c.numtype[spn_slot()], "8.0") && gy__state(spn_fid())->i1 == 0 && gy__state(spn_fid())->i0 == 3, "the slot is not 8.0 all selected");
        gy_input_mouse(ax, dn_y); w3_run(); gy_input_button(0, 1); w3_run();
        for (i = 0; i < 30; i++) { tick(10); w3_run(); }
        gy_input_button(0, 0); w3_run();
        {   int fires = 1 + 1 + (300 - 250) / 33;
            CHECK_G(spa == 8 - fires, "the down arrow held 300 ms gave %f, want %d", (double)spa, 8 - fires); }
    }
    gy_input_mouse(-100, -100); w3_run();
    w3_key(GY_MOD_CTRL, 'A'); w3_type("abc");
    {   float v0 = spa; int i2, bad = 0;
        gy_input_key(GY_KEY_ENTER, 1); w3_run();
        for (i2 = 0; i2 < gy__c.ninst; i2++) if (gy__c.inst[i2].kind == GY__K_BOX && gy__c.inst[i2].col1 == gy_theme_get()->bad) bad++;
        gy_input_key(GY_KEY_ENTER, 0); w3_run();
        CHECK_G(spa == v0 && bad == 1, "abc then Enter: %f (was %f), %d violet borders", (double)spa, (double)v0, bad);
    }
    w3_key(GY_MOD_CTRL, 'A'); w3_type("500"); w3_key(0, GY_KEY_ENTER); CHECK_G(spa == 100, "500 was not clamped: %f", (double)spa);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("-5"); w3_key(0, GY_KEY_ENTER); CHECK_G(spa == 0, "-5 was not clamped: %f", (double)spa);
    gy_unfocus(); w3_run();
    /* two spinners: type 4 in A, click B (drawn first): A takes 4, B keeps its own */
    sp_two = 1; spb = 50; frames(w3_run, 2);
    w3_click(spr_a.x + spr_a.w / 2, w3_cy(spr_a)); w3_key(GY_MOD_CTRL, 'A'); w3_type("4");
    w3_click(spr_b.x + spr_b.w / 2, w3_cy(spr_b));
    CHECK_G(spa == 4 && spb == 50, "two spinners: A %f (want 4), B %f (want 50)", (double)spa, (double)spb);
    CHECK_G(!memcmp(u15, gy__c.undo[15], 256), "the number box's slot 15 changed");
    CHECK_G(!(sp_bits & GY__EDIT_ESC), "a public return carried bit 8");
    gy_unfocus(); sp_two = 0; spa = 12; gy_input_mouse(-100, -100); frames(w3_run, 2);
    ok = 1;
out:
    gy__os = keep;
    return ok;
}

/* --- the fields' own small UI ------------------------------------------------------------------------ */
static char fd_a[512], fd_b[512];
static int fd_fa, fd_fb, fd_capa = 64, fd_ra, fd_rb, fd_edit, fd_bits, fd_num, fd_ctx, fd_ctx_open, fd_tb;
static gy__ir fd_r[4];
static float fd_nv;
static char fd_tbuf[1024];
static gy_textdoc fd_doc;
static void fd_ui(void) {
    int r;
    gy_button("Before");
    r = gy_field("A##f", fd_a, fd_capa, fd_fa, fd_fa & GY_FIELD_SEARCH ? "Search here" : NULL); fd_r[0] = gy__c.last; fd_ra |= r; fd_bits |= r;
    if (fd_edit) { r = gy_edit("B##f", fd_b, 512); fd_bits |= r; fd_rb |= r; }
    else { r = gy_field("B##f", fd_b, 512, fd_fb, NULL); fd_rb |= r; fd_bits |= r; }
    fd_r[1] = gy__c.last;
    if (fd_ctx) {                              /* an app menu after the second field */
        if (gy_context_begin()) { fd_ctx_open++; gy_menu_item("App one"); gy_menu_item("App two"); gy_context_end(); }
    }
    if (fd_num) { gy_number("N##f", &fd_nv, 1, 0, 100); fd_r[3] = gy__c.last; }
    if (fd_tb) { r = gy_textbox("T##f", &fd_doc, 80, fd_tb & ~1); fd_r[2] = gy__c.last; fd_bits |= r;
                 if ((fd_tb & GY_TEXT_NOMENU) && fd_ctx && gy_context_begin()) { fd_ctx_open++; gy_menu_item("App one"); gy_context_end(); } }
    gy_button("After");
}
static int fd_open(int fa, int fb, const char *a, const char *b) {
    fd_fa = fa; fd_fb = fb; fd_capa = 64; fd_ra = fd_rb = fd_edit = fd_bits = fd_num = fd_ctx = fd_ctx_open = fd_tb = 0;
    strcpy(fd_a, a); strcpy(fd_b, b);
    if (!open_at(420, 400)) return 0;
    W3RUN(fd_ui); gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}
static void fd_click_end(int k) { w3_click(fd_r[k].x + fd_r[k].w - 8, w3_cy(fd_r[k])); }

/* --- w3_password ----------------------------------------------------------------------------------- */
static int t_w3_password(void) {
    const gy_test_text *t;
    int n, i, dots = 0;
    if (!fd_open(GY_FIELD_PASSWORD, 0, "", "x")) return 0;
    strcpy(gy__c.clip_text, "kept"); gy__c.clip_big_n = 0;
    fd_click_end(0); w3_type("secret");
    CHECK(!strcmp(fd_a, "secret"), "typing gave \"%s\"", fd_a);
    CHECK(gy__c.focus_kind == 1, "focus_kind %d while a password has the keys", gy__c.focus_kind);
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) { CHECK(!strstr(t[i].s, "secret") && !strstr(t[i].s, "ecre"), "the text \"%s\" was drawn", t[i].s); if (!strcmp(t[i].s, "\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2")) dots = 1; }
    CHECK(dots, "the field did not draw six dots");
    w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'C'); w3_key(GY_MOD_CTRL, 'X');
    CHECK(!strcmp(gy__c.clip_text, "kept") && !strcmp(fd_a, "secret"), "Ctrl+C / Ctrl+X: clipboard \"%s\", text \"%s\"", gy__c.clip_text, fd_a);
    for (i = 0; i < 16; i++) CHECK(!strstr(gy__c.undo[i], "secret") && !strstr(gy__c.undo[i], "secre"), "undo slot %d holds the password", i);
    for (i = 0; i < 8; i++) CHECK(!strstr(gy__c.redo[i], "secret"), "redo slot %d holds the password", i);
    CHECK(w3_key(GY_MOD_CTRL, 'Z') == 1 && !strcmp(fd_a, "secret"), "Ctrl+Z changed the password to \"%s\"", fd_a);
    w3_key(GY_MOD_CTRL, 'A'); w3_key(0, GY_KEY_BACK);
    gy_input_char(0xE9); gy_input_char('a'); w3_run();
    {   const gy__inst *c = NULL; int dw = gy__text_w("\xe2\x80\xa2", NULL), x0 = fd_r[0].x + gy__text_w("A", NULL) + gy__c.rs.gap + gy__c.rs.inset;
        for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == gy_theme_get()->text && gy__c.inst[i].x1 - gy__c.inst[i].x0 == gy__c.rs.line) c = &gy__c.inst[i];
        CHECK(c && c->x0 == x0 + 2 * dw, "the caret after e-acute + a is at %d, want %d (2 dot widths)", c ? c->x0 : -1, x0 + 2 * dw); }
    w3_key(GY_MOD_CTRL, 'A'); w3_key(0, GY_KEY_BACK); w3_type("ab cd ef");
    w3_key(GY_MOD_CTRL, GY_KEY_LEFT); CHECK(gy__state(gy__id("A##f"))->i0 == 0, "Ctrl+Left from the end: %d, want 0", gy__state(gy__id("A##f"))->i0);
    w3_key(GY_MOD_CTRL, GY_KEY_RIGHT); CHECK(gy__state(gy__id("A##f"))->i0 == 8, "Ctrl+Right: %d, want 8", gy__state(gy__id("A##f"))->i0);
    w3_key(GY_MOD_CTRL, GY_KEY_BACK); CHECK(fd_a[0] == 0, "Ctrl+Backspace at the end left \"%s\"", fd_a);
    w3_type("ab cd ef");
    gy_input_mouse(fd_r[0].x + fd_r[0].w - 8, w3_cy(fd_r[0])); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    tick(50); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(gy__state(gy__id("A##f"))->i1 == 0 && gy__state(gy__id("A##f"))->i0 == 8, "a double-click selected %d..%d, want 0..8", gy__state(gy__id("A##f"))->i1, gy__state(gy__id("A##f"))->i0);
    /* a normal field stops at the words */
    gy_unfocus(); w3_run(); fd_fa = 0; strcpy(fd_a, "ab cd ef"); fd_click_end(0); w3_key(0, GY_KEY_END);
    w3_key(GY_MOD_CTRL, GY_KEY_LEFT); CHECK(gy__state(gy__id("A##f"))->i0 == 6, "a normal field: Ctrl+Left gave %d, want 6", gy__state(gy__id("A##f"))->i0);
    w3_key(0, GY_KEY_HOME); w3_key(GY_MOD_CTRL, GY_KEY_RIGHT); CHECK(gy__state(gy__id("A##f"))->i0 == 3, "a normal field: Ctrl+Right gave %d, want 3", gy__state(gy__id("A##f"))->i0);
    gy_unfocus(); fd_fa = GY_FIELD_PASSWORD; frames(w3_run, 2);
    return 1;
}

/* --- w3_filters ------------------------------------------------------------------------------------ */
static int t_w3_filters(void) {
    if (!fd_open(GY_FIELD_NUMBER, GY_FIELD_INTEGER, "", "")) return 0;
    fd_click_end(0); w3_type("1a2.-3"); CHECK(!strcmp(fd_a, "12.-3"), "NUMBER kept \"%s\"", fd_a);
    fd_click_end(1); w3_type("1a2.-3"); CHECK(!strcmp(fd_b, "123"), "INTEGER kept \"%s\"", fd_b);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("-5"); CHECK(!strcmp(fd_b, "-5"), "INTEGER -5 kept \"%s\"", fd_b);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("5-"); CHECK(!strcmp(fd_b, "5"), "INTEGER 5- kept \"%s\"", fd_b);
    strcpy(gy__c.clip_text, "x9y8"); gy__c.clip_big_n = 0;
    w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'V'); CHECK(!strcmp(fd_b, "98"), "a paste of x9y8 kept \"%s\"", fd_b);
    gy_unfocus(); frames(w3_run, 2);
    return 1;
}

/* --- w3_search ------------------------------------------------------------------------------------- */
static int t_w3_search(void) {
    gy__glyph *mg;
    int c0, c1;
    if (!fd_open(GY_FIELD_SEARCH, 0, "", "")) return 0;
    mg = gy__icon(GY__I_SEARCH, gy__c.rs.check);
    {   const gy__inst *g = NULL; int i; for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_GLYPH && gy__c.inst[i].u == mg->u && gy__c.inst[i].v == mg->v) g = &gy__c.inst[i];
        CHECK(g && g->x0 < fd_r[0].x + fd_r[0].w / 2, "no magnifier at the left"); }
    CHECK(w3_text_has("Search here"), "the hint is not shown while empty");
    {   const gy_test_text *t; int n = gy_test_texts(&t), i; for (i = 0; i < n; i++) if (!strcmp(t[i].s, "Search here")) CHECK(t[i].fg == gy_theme_get()->text_dim, "the hint is not text_dim"); }
    {   gy__glyph *xg = gy__icon(GY__I_CLOSE, gy__c.rs.check); int i;
        c0 = 0; for (i = 0; i < gy__c.ninst; i++) c0 += gy__c.inst[i].kind == GY__K_GLYPH && gy__c.inst[i].u == xg->u && gy__c.inst[i].v == xg->v;
        fd_click_end(0); w3_type("abc"); gy_input_mouse(-100, -100); w3_run();
        CHECK(!w3_text_has("Search here"), "the hint shows with text in the field");
        c1 = 0; for (i = 0; i < gy__c.ninst; i++) c1 += gy__c.inst[i].kind == GY__K_GLYPH && gy__c.inst[i].u == xg->u && gy__c.inst[i].v == xg->v;
        CHECK(c0 == 0 && c1 == 1, "the clear button: %d while empty, %d with text", c0, c1); }
    fd_ra = 0;
    {   int cx = fd_r[0].x + fd_r[0].w - fd_r[0].h / 2; w3_click(cx, w3_cy(fd_r[0])); }
    CHECK(fd_a[0] == 0 && (fd_ra & GY_EDIT_CHANGED) && gy__c.focus == gy__id("A##f"), "the clear button: \"%s\", flags %d, focus kept %d", fd_a, fd_ra, gy__c.focus == gy__id("A##f"));
    w3_type("xyz"); fd_ra = 0;
    w3_key(0, GY_KEY_ESC);
    CHECK(fd_a[0] == 0 && gy__c.focus == gy__id("A##f") && !(fd_ra & GY_EDIT_DONE), "the first Esc: \"%s\", focus %d", fd_a, gy__c.focus == gy__id("A##f"));
    CHECK(!(fd_ra & GY_EDIT_ESC), "ESC on the first Esc (it only empties)");
    w3_key(0, GY_KEY_ESC);
    CHECK(gy__c.focus == 0 && (fd_ra & GY_EDIT_DONE) && (fd_ra & GY_EDIT_ESC), "the second Esc did not let the keys go with DONE and ESC");
    frames(w3_run, 2);
    return 1;
}

/* --- w3_readonly: nothing changes the text -------------------------------------------------------- */
static int t_w3_readonly(void) {
    static const int keys[][2] = { { 0, GY_KEY_BACK }, { 0, GY_KEY_DELETE }, { GY_MOD_CTRL, 'V' }, { GY_MOD_CTRL, 'X' }, { 0, GY_KEY_ENTER },
                                   { 0, GY_KEY_TAB }, { GY_MOD_CTRL, 'Z' }, { GY_MOD_CTRL, 'Y' } };
    int k, j, i;
    unsigned rev;
    for (j = 0; j < 2; j++) {
        if (!fd_open(GY_FIELD_READONLY | GY_FIELD_MENU, 0, "read me", "")) return 0;
        fd_doc.buf = fd_tbuf; fd_doc.cap = sizeof fd_tbuf; gy_textdoc_set(&fd_doc, "line one\nline two");
        if (j) { fd_tb = GY_TEXT_READONLY | 1; frames(w3_run, 2); }
        strcpy(gy__c.clip_text, "zz"); gy__c.clip_big_n = 0;
        rev = fd_doc.rev;
        for (k = 0; k < (int)(sizeof keys / sizeof keys[0]); k++) {
            if (j) w3_click(fd_r[2].x + 30, fd_r[2].y + 8); else fd_click_end(0);
            w3_type("q");
            w3_key(keys[k][0], keys[k][1]);
            gy__c.ime_commit = 1; gy_input_char('w'); w3_run();
            CHECK(j ? fd_doc.rev == rev && !strcmp(fd_tbuf, "line one\nline two") : !strcmp(fd_a, "read me"), "%s: key %d changed it", j ? "text box" : "field", keys[k][1]);
        }
        for (k = 0; k < 7; k++) {              /* every menu row */
            gy__ir r = j ? fd_r[2] : fd_r[0];
            int ry = 0;
            w3_rclick(r.x + 30, r.y + 8);
            if (gy__c.popup_id != ((j ? gy__id("T##f") : gy__id("A##f")) ^ 0xED17u)) { LOG("%s: the menu did not open; ", j ? "text box" : "field"); return 0; }
            ry = mn_row_y(k);
            w3_click(gy__c.popup_x + 40, ry);
            CHECK(j ? fd_doc.rev == rev : !strcmp(fd_a, "read me"), "%s: menu row %d changed it", j ? "text box" : "field", k);
            if (gy__c.popup_id) { w3_key(0, GY_KEY_ESC); }
        }
        if (j) w3_click(fd_r[2].x + 30, fd_r[2].y + 8); else fd_click_end(0);
        w3_key(0, GY_KEY_HOME); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT);
        w3_key(GY_MOD_CTRL, 'C');
        CHECK(!strcmp(gy__c.clip_text, j ? "line" : "read"), "Shift+Right x4, Ctrl+C copied \"%s\"", gy__c.clip_text);
        for (i = 0; i < gy__c.ninst; i++)
            CHECK(!(gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == gy_theme_get()->text && gy__c.inst[i].x1 - gy__c.inst[i].x0 == gy__c.rs.line && gy__c.inst[i].y1 - gy__c.inst[i].y0 == gy__lineh()), "a caret is drawn");
        gy_unfocus(); frames(w3_run, 2);
        if (j == 0) gy_shutdown();
    }
    return 1;
}

/* --- w3_field_value: float and int fields -------------------------------------------------------- */
static float fv_f; static int fv_i, fv_rf, fv_ri, fv_bits;
static gy__ir fv_r[2];
static void fv_ui(void) {
    int r;
    gy_button("Before");
    r = gy_field_float("F##v", &fv_f, 0, 10, NULL); fv_rf += r; fv_r[0] = gy__c.last; fv_bits |= r;
    r = gy_field_int("I##v", &fv_i, 0, 100); fv_ri += r; fv_r[1] = gy__c.last; fv_bits |= r;
    gy_button("After");
}
static int t_w3_field_value(void) {
    fv_f = 1; fv_i = 5; fv_rf = fv_ri = fv_bits = 0;
    if (!open_at(360, 160)) return 0;
    W3RUN(fv_ui); frames(w3_run, 2);
    CHECK(w3_text_has("1.000"), "the float is not shown as %%.3f");
    w3_tab_to(gy__id("F##v"));
    CHECK(gy__state(gy__id("F##v"))->i0 == 5 && gy__state(gy__id("F##v"))->i1 == 0, "Tab in: not all selected");
    w3_type("3.25"); w3_key(0, GY_KEY_ENTER);
    CHECK(fv_f == 3.25f && fv_rf == 1, "3.25 Enter: %f, %d returns", (double)fv_f, fv_rf);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("4.5"); w3_tab(1);
    CHECK(fv_f == 4.5f && fv_rf == 2, "4.5 then Tab: %f, %d returns", (double)fv_f, fv_rf);
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_TAB, 1); w3_run(); gy_input_key(GY_KEY_TAB, 0); gy_input_key(GY_KEY_SHIFT, 0); w3_run();
    w3_type("8"); w3_key(0, GY_KEY_ESC); w3_run();
    CHECK(fv_f == 4.5f && fv_rf == 2 && w3_text_has("4.500"), "8 then Esc: %f, %d returns", (double)fv_f, fv_rf);
    w3_tab_to(gy__id("I##v")); w3_type("42"); w3_key(0, GY_KEY_ENTER);
    CHECK(fv_i == 42 && fv_ri == 1, "int 42 Enter: %d", fv_i);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("500"); w3_key(0, GY_KEY_ENTER); CHECK(fv_i == 100, "500 not clamped: %d", fv_i);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("3.5"); w3_key(0, GY_KEY_ENTER); CHECK(fv_i == 35, "3.5 in an int field gave %d, want 35 (the filter)", fv_i);
    w3_key(GY_MOD_CTRL, 'A'); w3_type("8"); w3_key(0, GY_KEY_ESC); CHECK(fv_i == 35, "int: Esc took the text");
    CHECK(!(fv_bits & GY__EDIT_ESC), "a public return carried bit 8");
    frames(w3_run, 2);
    return 1;
}

/* --- w3_done: DONE exactly once when the keys go ------------------------------------------------------ */
static int t_w3_done(void) {
    int i, done = 0;
    if (!fd_open(0, 0, "abc", "xyz")) return 0;
    fd_edit = 1; frames(w3_run, 2);
    fd_click_end(0); fd_ra = 0; for (i = 0; i < 3; i++) w3_type("k");
    CHECK(!(fd_ra & GY_EDIT_DONE), "DONE while it has the keys");
    w3_tab(1); CHECK(fd_ra & GY_EDIT_DONE, "no DONE after Tab away"); CHECK(!(fd_ra & GY_EDIT_ESC), "ESC after Tab away");
    fd_ra = 0; frames(w3_run, 3); CHECK(!(fd_ra & GY_EDIT_DONE), "DONE twice");
    fd_click_end(0); fd_ra = 0; w3_click(400, 250); CHECK(fd_ra & GY_EDIT_DONE, "no DONE after a click elsewhere"); CHECK(!(fd_ra & GY_EDIT_ESC), "ESC after a click elsewhere");
    fd_click_end(0); fd_ra = 0; w3_key(0, GY_KEY_ESC); CHECK(fd_ra & GY_EDIT_DONE, "no DONE after Esc"); CHECK(fd_ra & GY_EDIT_ESC, "no ESC after Esc");
    fd_click_end(0); fd_ra = 0;
    gy_unfocus();
    CHECK(gy__c.passes >= 1, "gy_unfocus asked for no frame");
    w3_run(); done = fd_ra & GY_EDIT_DONE;
    CHECK(!(fd_ra & GY_EDIT_ESC), "ESC after gy_unfocus");
    CHECK(done, "no DONE on the frame after gy_unfocus");
    fd_click_end(1); w3_tab(1); fd_click_end(1); w3_click(400, 250);
    CHECK(!(fd_rb & GY_EDIT_DONE), "gy_edit returned DONE");
    CHECK(!(fd_bits & GY__EDIT_ESC), "a public return carried bit 8");
    frames(w3_run, 2);
    return 1;
}

/* --- w3_undo_per_box: the shared ring is gone; redo ---------------------------------------------- */
static int t_w3_undo_per_box(void) {
    static const char *const want[9] = { "ab", "a", "", "a", "ab", "abc", "ab", "a", "" };
    char t300[301];
    int i;
    if (!fd_open(0, 0, "", "")) return 0;
    fd_click_end(0); w3_type("one"); fd_click_end(1); w3_type("two");
    CHECK(w3_key(GY_MOD_CTRL, 'Z') == 1 && fd_b[0] == 0 && !strcmp(fd_a, "one"), "Ctrl+Z in B: A \"%s\", B \"%s\"", fd_a, fd_b);
    fd_click_end(0);
    CHECK(w3_key(GY_MOD_CTRL, 'Z') == 1 && !strcmp(fd_a, "one"), "Ctrl+Z back in A changed it to \"%s\"", fd_a);
    CHECK(w3_key(GY_MOD_CTRL, 'Y') == 1 && !strcmp(fd_a, "one"), "Ctrl+Y in A changed it");
    fd_click_end(1); CHECK(w3_key(GY_MOD_CTRL, 'Y') == 1 && !strcmp(fd_b, "two"), "Ctrl+Y in B gave \"%s\"", fd_b);
    w3_key(GY_MOD_CTRL, 'Z'); tick(10); w3_type("x");
    CHECK(gy__c.redo_n == 0, "a new edit kept %d redo steps", gy__c.redo_n);
    /* the exact sequence */
    gy_unfocus(); strcpy(fd_a, ""); frames(w3_run, 2);
    fd_click_end(0);
    w3_type("a"); tick(1500); w3_type("b"); tick(1500); w3_type("c");
    for (i = 0; i < 9; i++) {
        tick(10);
        w3_key(GY_MOD_CTRL, i >= 3 && i < 6 ? 'Y' : 'Z');
        CHECK(!strcmp(fd_a, want[i]), "key %d of Ctrl+Z x3, Ctrl+Y x3, Ctrl+Z x3 gave \"%s\", want \"%s\"", i + 1, fd_a, want[i]);
    }
    CHECK(gy__c.undo_kind == 0, "undo_kind %d after an undo", gy__c.undo_kind);
    tick(10); w3_type("x"); tick(10); w3_key(GY_MOD_CTRL, 'Z');
    CHECK(fd_a[0] == 0, "a typed x after undo joined the step before: \"%s\"", fd_a);
    /* redo depth: 10 steps, 10 undos, 10 redos: 8 act */
    gy_unfocus(); strcpy(fd_a, ""); frames(w3_run, 2); fd_click_end(0);
    for (i = 0; i < 10; i++) { char s[2] = { (char)('0' + i), 0 }; tick(1500); w3_type(s); }
    for (i = 0; i < 10; i++) { tick(10); w3_key(GY_MOD_CTRL, 'Z'); }
    CHECK(fd_a[0] == 0, "10 undos left \"%s\"", fd_a);
    for (i = 0; i < 10; i++) { tick(10); CHECK(w3_key(GY_MOD_CTRL, 'Y') == 1, "a redo key was not taken"); CHECK(gy__c.redo_n <= 8, "redo_n %d", gy__c.redo_n); }
    CHECK(!strcmp(fd_a, "01234567"), "10 redos gave \"%s\", want the 8 most recent undone steps", fd_a);
    /* a number box's typing empties B's ring; its slot 15 keeps working */
    fd_num = 1; fd_nv = 3; frames(w3_run, 2);
    gy_unfocus(); strcpy(fd_b, ""); frames(w3_run, 2);
    fd_click_end(1); tick(1500); w3_type("q");
    {   int x = w3_cx(fd_r[3]), y = w3_cy(fd_r[3]);   /* the number box: a double-click to type */
        gy_input_mouse(x, y); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
        tick(50); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
        CHECK(gy__c.focus == (gy__id("N##f") ^ 0x5bd1e995u), "the number box did not start typing");
        w3_key(GY_MOD_CTRL, 'A'); w3_type("7"); w3_key(0, GY_KEY_ENTER);
        CHECK(fd_nv == 7, "the number box took %f, want 7 (its slot 15)", (double)fd_nv);
    }
    fd_click_end(1);
    CHECK(w3_key(GY_MOD_CTRL, 'Z') == 1 && !strcmp(fd_b, "q"), "after the number box typed, Ctrl+Z in B gave \"%s\"", fd_b);
    gy_unfocus(); fd_num = 0; frames(w3_run, 2);
    /* long texts: never a cut 255-byte copy */
    fd_capa = 512; memset(t300, 'w', 300); t300[300] = 0;
    gy_unfocus(); strcpy(fd_a, ""); frames(w3_run, 2); fd_click_end(0);
    for (i = 0; i < 300; i++) { gy_input_char('w'); if (i % 50 == 49) { w3_run(); tick(1500); } }
    w3_run();
    CHECK(!strcmp(fd_a, t300), "typing 300 bytes gave %d bytes", (int)strlen(fd_a));
    w3_key(GY_MOD_CTRL, 'Z');
    CHECK(strlen(fd_a) <= 255 && strlen(fd_a) != 255, "Ctrl+Z gave %d bytes", (int)strlen(fd_a));
    CHECK(gy__c.redo_n == 0, "Ctrl+Z on a 300-byte text kept a redo step");
    CHECK(w3_key(GY_MOD_CTRL, 'Y') == 1, "Ctrl+Y was not taken");
    for (i = 0; i < 15; i++) CHECK(memcmp(gy__c.undo[i], t300, 255) || gy__c.undo[i][255] != 0 ? 1 : 0, "undo slot %d holds a cut copy", i);
    for (i = 0; i < 8; i++) CHECK(memcmp(gy__c.redo[i], t300, 255) || gy__c.redo[i][255] != 0 ? 1 : 0, "redo slot %d holds a cut copy", i);
    gy_unfocus(); strcpy(fd_a, "x"); frames(w3_run, 2);
    return 1;
}

/* --- w3_menu: the built-in edit menu ------------------------------------------------------------ */
static int mn_top(void) { return gy__clampi(gy__c.popup_y, 0, gy__maxi(0, gy__c.h - 7 * gy__c.rs.row_h)); }
static int mn_row_y(int k) { return mn_top() + gy__c.rs.radius + k * (gy__c.rs.row_h + gy__c.rs.gap) + gy__c.rs.row_h / 2; }
/* a real click on row k: press frame, release frame, one more; the box keeps the keys on all three */
static int mn_row(int k, int is_tb, int *flags) {
    uint32_t id = is_tb ? gy__id("T##f") : gy__id("A##f");
    int ok = 1, x = gy__c.popup_x + 40, y = mn_row_y(k);
    *flags = 0;
    gy_input_mouse(x, y); w3_run();
    gy_input_button(0, 1); w3_run(); ok &= gy__c.focus == id; *flags |= is_tb ? fd_bits : fd_ra;
    gy_input_button(0, 0); w3_run(); ok &= gy__c.focus == id;
    gy_input_mouse(-100, -100); w3_run(); ok &= gy__c.focus == id;
    return ok;
}
static int mn_case(int is_tb) {
    uint32_t id;
    gy__ir r;
    int fl;
    char *txt = is_tb ? fd_tbuf : fd_a;
#define MN_OPEN() MN_OPEN_AT("abc")
#define MN_OPEN_AT(pre) do { w3_rclick((is_tb ? r.x : r.x + gy__text_w("A", NULL) + gy__c.rs.gap) + gy__c.rs.inset + gy__text_w(pre, NULL), r.y + 8); CHECK(gy__c.popup_id == (id ^ 0xED17u), "the menu did not open"); } while (0)
#define MN_SEL(a, b) do { if (is_tb) { fd_doc.anchor = (a); fd_doc.caret = (b); } else { gy__state(id)->i1 = (a); gy__state(id)->i0 = (b); } } while (0)
    if (!fd_open(GY_FIELD_MENU, 0, "abcdef", "")) return 0;
    fd_doc.buf = fd_tbuf; fd_doc.cap = sizeof fd_tbuf;
    if (is_tb) { gy_textdoc_set(&fd_doc, "abcdef\nline two"); fd_tb = 1 | 0; frames(w3_run, 2); }
    id = is_tb ? gy__id("T##f") : gy__id("A##f"); r = is_tb ? fd_r[2] : fd_r[0];
    gy__c.clip_big_n = 0; strcpy(gy__c.clip_text, "");
    w3_rclick(r.x + 30, r.y + 8);
    CHECK(gy__c.popup_id == (id ^ 0xED17u) && gy__c.focus == id && !(fd_ra & GY_EDIT_DONE), "a right-click on an unfocused box: menu %d, focus %d", gy__c.popup_id == (id ^ 0xED17u), gy__c.focus == id);
    CHECK(gy__state(id ^ 0xED17u)->i0 > 6 * gy__c.rs.row_h, "the menu is not 7 rows tall");
    {   int before = (int)strlen(txt); (void)before;
        CHECK(mn_row(0, is_tb, &fl) && !strcmp(txt, is_tb ? "abcdef\nline two" : "abcdef"), "a click on the disabled Undo changed the text"); }
    if (gy__c.popup_id) w3_key(0, GY_KEY_ESC);
    CHECK(gy__c.focus == id && gy__c.popup_id == 0, "Esc: the menu %s, the box %s the keys", gy__c.popup_id ? "stayed" : "closed", gy__c.focus == id ? "kept" : "lost");
    w3_type("Z"); CHECK(strchr(txt, 'Z') != NULL, "after Esc a typed key did not go into the box"); w3_key(0, GY_KEY_BACK);
    MN_SEL(1, 4); w3_run(); MN_OPEN();
    CHECK(mn_row(3, is_tb, &fl), "Copy: the box lost the keys");
    CHECK(!strcmp(gy__c.clip_text, "bcd"), "Copy put \"%s\"", gy__c.clip_text);
    MN_SEL(1, 4); w3_run(); MN_OPEN();
    CHECK(mn_row(2, is_tb, &fl) && !strncmp(txt, "aef", 3), "Cut left \"%s\"", txt);
    MN_OPEN_AT("a"); CHECK(mn_row(4, is_tb, &fl) && !strncmp(txt, "abcdef", 6), "Paste gave \"%s\"", txt);
    MN_SEL(2, 4); w3_run(); MN_OPEN(); CHECK(mn_row(5, is_tb, &fl) && !strncmp(txt, "abef", 4), "Delete gave \"%s\"", txt);
    MN_OPEN(); CHECK(mn_row(6, is_tb, &fl), "Select all lost the keys");
    {   int a = is_tb ? fd_doc.anchor : gy__state(id)->i1, b = is_tb ? fd_doc.caret : gy__state(id)->i0;
        CHECK(a == 0 && b == (int)strlen(txt), "Select all selected %d..%d", a, b);
        CHECK(w3_find_col(GY__K_BOX, gy_theme_get()->select) != NULL, "Select all: no navy selection drawn"); }
    w3_key(0, GY_KEY_END);
    MN_OPEN(); CHECK(mn_row(0, is_tb, &fl) && !strncmp(txt, "abcdef", 6), "Undo after Delete gave \"%s\"", txt);
    /* a right-click inside the selection keeps it */
    MN_SEL(1, 4); w3_run(); w3_rclick((is_tb ? r.x : r.x + gy__text_w("A", NULL) + gy__c.rs.gap) + gy__c.rs.inset + gy__text_w("abc", NULL), r.y + 8);
    {   int a = is_tb ? fd_doc.anchor : gy__state(id)->i1, b = is_tb ? fd_doc.caret : gy__state(id)->i0;
        CHECK(gy__mini(a, b) == 1 && gy__maxi(a, b) == 4, "a right-click inside the selection changed it to %d..%d", a, b); }
    w3_key(0, GY_KEY_ESC);
    gy_unfocus(); frames(w3_run, 2);
#undef MN_OPEN
#undef MN_OPEN_AT
#undef MN_SEL
    return 1;
}
static int t_w3_menu(void) {
    int k;
    if (!mn_case(0)) return 0;
    gy_shutdown();
    if (!mn_case(1)) { LOG("(the text box); "); return 0; }
    gy_shutdown();
    /* without the flag no menu; an app menu after gy_edit opens as before */
    if (!fd_open(0, 0, "abc", "abc")) return 0;
    fd_edit = 1; fd_ctx = 1; frames(w3_run, 2);
    w3_rclick(fd_r[0].x + 30, w3_cy(fd_r[0])); CHECK(gy__c.popup_id == 0, "a right-click opened a menu without GY_FIELD_MENU");
    w3_rclick(fd_r[1].x + 30, w3_cy(fd_r[1])); CHECK(gy__c.popup_id == (gy__id("B##f") ^ 0xC0E7u) && fd_ctx_open, "the app's menu after gy_edit did not open");
    w3_key(0, GY_KEY_ESC);
    /* one menu per right-click: a GY_FIELD_MENU field followed by the app's gy_context_begin */
    fd_edit = 0; fd_fb = GY_FIELD_MENU; fd_ctx_open = 0; frames(w3_run, 2);
    w3_rclick(fd_r[1].x + 30, w3_cy(fd_r[1]));
    CHECK(gy__c.popup_id == (gy__id("B##f") ^ 0xED17u), "the built-in menu did not win the right-click");
    for (k = 0; k < 5; k++) w3_run();
    CHECK(fd_ctx_open == 0 && !w3_text_has("App one"), "the app's menu opened too");
    w3_key(0, GY_KEY_ESC); gy_unfocus(); frames(w3_run, 2);
    /* a GY_TEXT_NOMENU box: the app's menu, owned by the box */
    fd_doc.buf = fd_tbuf; fd_doc.cap = sizeof fd_tbuf; gy_textdoc_set(&fd_doc, "one\ntwo\nthree\nfour\nfive\nsix\nseven\neight");
    fd_fb = 0; fd_tb = GY_TEXT_NOMENU | 1; fd_ctx_open = 0; frames(w3_run, 2);
    w3_rclick(fd_r[2].x + 30, fd_r[2].y + 8);
    CHECK(gy__c.popup_id == (gy__id("T##f") ^ 0xC0E7u) && fd_ctx_open, "a GY_TEXT_NOMENU box: the app's menu did not open on it");
    w3_key(0, GY_KEY_ESC); gy_unfocus(); frames(w3_run, 2);
    return 1;
}

/* --- the text box's own small UI ---------------------------------------------------------------- */
static char *tb_buf;
static int tb_cap;
static gy_textdoc tb_doc;
static int tb_flags, tb_ret, tb_h = 120, tb_in_scroll, tb_n = 1, tb_hide_from = 99, tb_hide_to = -1;
static gy__ir tb_r;
static gy_textdoc tb_docs[24];
static char tb_bufs[24][256];
static void tb_ui(void) {
    gy_button("Before");
    if (tb_in_scroll) gy_scroll_begin("panel", 150);
    if (tb_in_scroll) { int i; for (i = 0; i < 3; i++) gy_text("above %d", i); }
    tb_ret |= gy_textbox("T##t", &tb_doc, (float)tb_h, tb_flags); tb_r = gy__c.last;
    if (tb_in_scroll) { int i; for (i = 0; i < 12; i++) gy_text("below %d", i); gy_scroll_end(); }
    gy_button("After");
}
static void tbm_ui(void) {                     /* many boxes: tb_n of them, some hidden */
    int i;
    gy_row(4, (const float[4]){ -1, -1, -1, -1 });
    for (i = 0; i < tb_n; i++) {
        if (i >= tb_hide_from && i <= tb_hide_to) continue;
        gy_id_push(i); gy_textbox("M", &tb_docs[i], 40, 0); gy_id_pop();
    }
}
static gy__tx *tb_tx(const char *idl) { int i; uint32_t id = gy__id(idl); for (i = 0; i < gy__c.ntx; i++) if (gy__c.tx[i].id == id) return &gy__c.tx[i]; return NULL; }
static int tb_open(const char *text, int cap, int flags, int h) {
    if (tb_cap < cap) { free(tb_buf); tb_buf = (char *)malloc((size_t)cap); tb_cap = tb_buf ? cap : 0; }
    if (!tb_buf) return 0;
    memset(&tb_doc, 0, sizeof tb_doc);
    tb_doc.buf = tb_buf; tb_doc.cap = cap; gy_textdoc_set(&tb_doc, text);
    tb_flags = flags; tb_h = h; tb_ret = 0; tb_in_scroll = 0;
    if (!open_at(420, 300)) return 0;
    W3RUN(tb_ui); gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}
static int tb_ax(void) { return tb_r.x + gy__c.rs.inset; }
static int tb_ay(void) { return tb_r.y + gy__c.rs.inset; }
static void tb_click_at(int col, int line) { int adv = gy__tx_adv('a'); w3_click(tb_ax() + col * adv + 1, tb_ay() + line * gy__lineh() + 2); }

static float tw_cellw = 100;
static void tw_ui(void) { gy_row(2, (const float[2]){ tw_cellw, -1 }); tb_ret |= gy_textbox("T##t", &tb_doc, 200, tb_flags); tb_r = gy__c.last; gy_button("Right"); }

/* --- w3_text_keys -------------------------------------------------------------------------------- */
static int tk_inner(void) {
    int page, i;
    if (!tb_open("", 4096, 0, 120)) return 0;
    tb_click_at(0, 0);
    w3_type("hello"); CHECK(!strcmp(tb_buf, "hello") && tb_doc.line == 0 && tb_doc.col == 5, "typing: \"%s\" line %d col %d", tb_buf, tb_doc.line, tb_doc.col);
    w3_key(0, GY_KEY_ENTER); w3_type("wo");
    CHECK(!strcmp(tb_buf, "hello\nwo") && tb_doc.line == 1 && tb_doc.col == 2, "Enter + wo: line %d col %d", tb_doc.line, tb_doc.col);
    w3_key(0, GY_KEY_BACK); w3_key(0, GY_KEY_BACK); w3_key(0, GY_KEY_BACK);
    CHECK(!strcmp(tb_buf, "hello") && tb_doc.line == 0 && tb_doc.col == 5, "Backspace joining the lines: \"%s\"", tb_buf);
    w3_key(GY_MOD_CTRL, GY_KEY_HOME); CHECK(tb_doc.caret == 0, "Ctrl+Home: %d", tb_doc.caret);
    w3_key(0, GY_KEY_DELETE); CHECK(!strcmp(tb_buf, "ello"), "Delete gave \"%s\"", tb_buf);
    w3_key(GY_MOD_CTRL, GY_KEY_END); CHECK(tb_doc.caret == 4, "Ctrl+End: %d", tb_doc.caret);
    gy_textdoc_set(&tb_doc, "abcdefgh\nab\nabcdefgh"); w3_run();
    tb_doc.caret = tb_doc.anchor = 6; w3_run();
    w3_key(0, GY_KEY_DOWN); CHECK(tb_doc.line == 1 && tb_doc.col == 2, "Down to a shorter line: line %d col %d", tb_doc.line, tb_doc.col);
    w3_key(0, GY_KEY_DOWN); CHECK(tb_doc.line == 2 && tb_doc.col == 6, "Down kept x: line %d col %d", tb_doc.line, tb_doc.col);
    w3_key(GY_MOD_SHIFT, GY_KEY_LEFT); w3_key(GY_MOD_SHIFT, GY_KEY_LEFT);
    CHECK(tb_doc.anchor - tb_doc.caret == 2, "Shift+Left x2: %d..%d", tb_doc.anchor, tb_doc.caret);
    w3_key(GY_MOD_CTRL, 'A'); CHECK(tb_doc.anchor == 0 && tb_doc.caret == tb_doc.len, "Ctrl+A");
    tb_ret = 0;
    {   int n = tb_doc.len; w3_key(GY_MOD_CTRL, GY_KEY_ENTER);
        CHECK((tb_ret & GY_EDIT_ENTER) && tb_doc.len == n, "Ctrl+Enter: flags %d, len %d", tb_ret, tb_doc.len); }
    {   char many[2048] = ""; for (i = 0; i < 40; i++) { char l[16]; snprintf(l, sizeof l, "line %d\n", i); strcat(many, l); }
        gy_textdoc_set(&tb_doc, many); w3_run(); w3_run(); }
    page = (120 - 2 * gy__c.rs.inset) / gy__lineh() - 1;
    w3_key(0, GY_KEY_PGDN); CHECK(tb_doc.line == page, "PgDn: line %d, want %d", tb_doc.line, page);
    w3_key(0, GY_KEY_PGUP); CHECK(tb_doc.line == 0, "PgUp: line %d", tb_doc.line);
    /* Home / End of a wrapped visual line */
    tb_flags = GY_TEXT_WRAP; gy_textdoc_set(&tb_doc, "aaaa bbbb cccc dddd eeee ffff gggg hhhh iiii jjjj kkkk llll mmmm nnnn oooo pppp qqqq rrrr ssss tttt uuuu vvvv wwww xxxx yyyy zzzz aaaa bbbb cccc dddd eeee ffff gggg hhhh"); frames(w3_run, 2);
    {   gy__tx *t = tb_tx("T##t");
        CHECK(t && t->nls >= 3, "the long line did not wrap twice");
        tb_doc.caret = tb_doc.anchor = t->ls[1] + 2; w3_run();
        w3_key(0, GY_KEY_HOME); CHECK(tb_doc.caret == t->ls[1], "Home on a wrapped line: %d, want %d", tb_doc.caret, t->ls[1]);
        w3_key(0, GY_KEY_END); CHECK(tb_doc.caret == t->ls[2] - 1 && tb_doc.line == 1, "End on a wrapped line: %d (line %d), want %d", tb_doc.caret, tb_doc.line, t->ls[2] - 1); }
    /* Tab walks out without TABS; with TABS it types, Ctrl+Tab walks on, Shift+Tab / Ctrl+Shift+Tab walk back */
    tb_flags = 0; gy_textdoc_set(&tb_doc, "ab"); frames(w3_run, 2);
    w3_key(0, GY_KEY_TAB); CHECK(gy__c.focus == 0 && gy__c.kfocus == gy__id("After"), "Tab without TABS did not walk on");
    tb_flags = GY_TEXT_TABS; tb_click_at(1, 0);
    w3_key(0, GY_KEY_TAB); CHECK(!strcmp(tb_buf, "a\tb") && gy__c.focus == gy__id("T##t"), "Tab with TABS gave \"%s\"", tb_buf);
    w3_key(GY_MOD_CTRL, GY_KEY_TAB); CHECK(gy__c.focus == 0 && gy__c.kfocus == gy__id("After"), "Ctrl+Tab did not walk on");
    tb_click_at(1, 0); w3_key(GY_MOD_SHIFT, GY_KEY_TAB); CHECK(gy__c.kfocus == gy__id("Before") && !strcmp(tb_buf, "a\tb"), "Shift+Tab did not walk back");
    tb_click_at(1, 0); w3_key(GY_MOD_CTRL | GY_MOD_SHIFT, GY_KEY_TAB); CHECK(gy__c.kfocus == gy__id("Before") && !strcmp(tb_buf, "a\tb"), "Ctrl+Shift+Tab did not walk back");
    /* Alt keys are not the box's */
    tb_click_at(1, 0);
    CHECK(w3_key(GY_MOD_ALT, GY_KEY_LEFT) == 0, "Alt+Left was taken by the box");
    w3_key(0, GY_KEY_ESC); CHECK(gy__c.focus == 0, "Esc did not let the keys go");
    CHECK(w3_app_sees(GY_MOD_ALT, GY_KEY_LEFT), "after Esc Alt+Left did not reach the app");
    return 1;
}
static int t_w3_text_keys(void) { int ok; tf_on(); ok = tk_inner(); tf_off(); return ok; }

/* --- w3_text_mouse --------------------------------------------------------------------------- */
static int tm_inner(void) {
    int adv, lh, i;
    if (!tb_open("hello world here\nsecond line\nthird", 4096, 0, 120)) return 0;
    adv = gy__tx_adv('a'); lh = gy__lineh();
    for (i = 0; i < 12; i++) {                 /* a click at x lands on round(x / adv) */
        int x = i * adv + adv / 2 - 1;
        w3_click(tb_ax() + x, tb_ay() + 2);
        CHECK(tb_doc.caret == (x + adv / 2) / adv, "a click at x %d gave %d, want %d", x, tb_doc.caret, (x + adv / 2) / adv);
    }
    gy_input_mouse(tb_ax() + 1, tb_ay() + 2); w3_run(); gy_input_button(0, 1); w3_run();
    gy_input_mouse(tb_ax() + 5 * adv, tb_ay() + 2); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(tb_doc.anchor == 0 && tb_doc.caret == 5, "a drag selected %d..%d", tb_doc.anchor, tb_doc.caret);
    tick(1000);
    gy_input_mouse(tb_ax() + 7 * adv, tb_ay() + 2); w3_run();
    gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run(); tick(100);
    gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(tb_doc.anchor == 6 && tb_doc.caret == 11, "a double-click selected %d..%d, want the word 6..11", tb_doc.anchor, tb_doc.caret);
    tick(100); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(tb_doc.anchor == 0 && tb_doc.caret == 17, "a triple-click selected %d..%d, want the line 0..17", tb_doc.anchor, tb_doc.caret);
    tick(100); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(tb_doc.anchor == tb_doc.caret, "a fourth quick press is not a single click");
    tick(1000); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run(); tick(100);
    gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run(); tick(450);
    gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run();
    CHECK(tb_doc.anchor == tb_doc.caret, "a third press 450 ms later is not a single click");
    tick(1000); tb_click_at(2, 0);
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_mouse(tb_ax() + 4 * adv + 1, tb_ay() + lh + 2); w3_run(); gy_input_button(0, 1); w3_run(); gy_input_button(0, 0); w3_run(); gy_input_key(GY_KEY_SHIFT, 0); w3_run();
    CHECK(tb_doc.anchor == 2 && tb_doc.caret == 17 + 4, "Shift+click extended to %d..%d", tb_doc.anchor, tb_doc.caret);
    /* a drag below the view scrolls a line every 50 ms */
    {   char many[2048] = ""; for (i = 0; i < 40; i++) { char l[16]; snprintf(l, sizeof l, "line %d\n", i); strcat(many, l); }
        gy_textdoc_set(&tb_doc, many); tick(1000); frames(w3_run, 2); }
    gy_input_mouse(tb_ax() + 2, tb_ay() + 2); w3_run(); gy_input_button(0, 1); w3_run();
    gy_input_mouse(tb_ax() + 2, tb_r.y + tb_r.h + 20); w3_run();
    {   float s0 = tb_doc.scroll_y; int steps = 0;
        for (i = 0; i < 5; i++) {
            unsigned nw = gy_get_stats().next_wake_ms;
            CHECK(nw - g_now == 50 || (int)(nw - g_now) <= 50, "while dragging past the edge the wake is %d ms away", (int)(nw - g_now));
            tick(50); w3_run(); steps++;
            CHECK(gy_get_stats().next_wake_ms - g_now == 50, "step %d: the wake is %d ms away, want 50", i, (int)(gy_get_stats().next_wake_ms - g_now));
        }
        CHECK(tb_doc.scroll_y >= s0 + (float)(steps * lh) / gy__c.scale - 0.01f, "5 steps of 50 ms scrolled %.1f DIPs", (double)(tb_doc.scroll_y - s0));
    }
    gy_input_button(0, 0); w3_run();
    CHECK(gy_get_stats().next_wake_ms - g_now != 50 && (int)(gy_get_stats().next_wake_ms - g_now) <= 530, "after the release the auto-scroll's wake stayed");
    /* a right-click on an unfocused box: the keys and the caret */
    gy_unfocus(); gy_textdoc_set(&tb_doc, "hello world"); tick(1000); frames(w3_run, 2);
    w3_rclick(tb_ax() + 3 * adv + 1, tb_ay() + 2);
    CHECK(gy__c.focus == gy__id("T##t") && tb_doc.caret == 3, "a right-click: focus %d, caret %d", gy__c.focus == gy__id("T##t"), tb_doc.caret);
    w3_key(0, GY_KEY_ESC); w3_key(0, GY_KEY_ESC);
    /* the wheel in a scroll panel: the panel until the box is clicked */
    {   char many[2048] = ""; uint32_t pid; gy__st *ps;
        for (i = 0; i < 40; i++) { char l[16]; snprintf(l, sizeof l, "line %d\n", i); strcat(many, l); }
        gy_textdoc_set(&tb_doc, many); tb_in_scroll = 1; tb_h = 100; gy_unfocus(); frames(w3_run, 3);
        pid = gy__id("panel"); ps = gy__state(pid);
        gy__c.kfocus = 0;
        gy_input_mouse(tb_ax() + 10, tb_ay() + 10); w3_run();
        {   float p0 = ps->f0, b0 = tb_doc.scroll_y;
            gy_input_wheel(-1); w3_run();
            CHECK(ps->f0 > p0 && tb_doc.scroll_y == b0, "a never-clicked box in a scroll panel took the wheel (panel %.0f -> %.0f)", (double)p0, (double)ps->f0); }
        ps->f0 = 0; frames(w3_run, 2);
        w3_click(tb_ax() + 10, tb_ay() + 10);
        {   float p0 = ps->f0, b0 = tb_doc.scroll_y;
            gy_input_wheel(-1); w3_run();
            CHECK(ps->f0 == p0 && tb_doc.scroll_y > b0, "after a click the box did not take the wheel"); }
        tb_in_scroll = 0; gy_unfocus(); gy__c.kfocus = 0; tb_doc.scroll_y = 0; frames(w3_run, 2);
        gy_input_mouse(tb_ax() + 10, tb_ay() + 10); w3_run();
        {   float b0 = tb_doc.scroll_y; gy_input_wheel(-1); w3_run();
            CHECK(tb_doc.scroll_y > b0, "outside a panel the box did not take the wheel"); }
    }
    tb_h = 120; gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}
static int t_w3_text_mouse(void) { int ok; tf_on(); ok = tm_inner(); tf_off(); return ok; }

/* --- w3_text_clip --------------------------------------------------------------------------------- */
static int t_w3_text_clip(void) {
    static char big[200001];
    int i;
    if (!tb_open("one\ntwo\nthree\n", 300000, 0, 120)) return 0;
    w3_click(tb_r.x + 20, tb_r.y + 8);
    w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'C'); w3_key(GY_MOD_CTRL, GY_KEY_END); w3_key(GY_MOD_CTRL, 'V');
    CHECK(!strcmp(tb_buf, "one\ntwo\nthree\none\ntwo\nthree\n"), "copy then paste of 3 lines gave \"%s\"", tb_buf);
    gy__clip_set("a\r\nb\rc", 6); w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'V');
    CHECK(!strcmp(tb_buf, "a\nb\nc"), "a paste of a\\r\\nb\\rc gave \"%s\"", tb_buf);
    for (i = 0; i < 200000; i++) big[i] = (char)(i % 61 == 60 ? '\n' : 'a' + i % 26);
    big[200000] = 0;
    gy__clip_set(big, 200000);
    CHECK(gy__c.clip_big_n == 200000, "the 200,000-byte copy is not in clip_big (%d)", gy__c.clip_big_n);
    w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'V');
    CHECK(tb_doc.len == 200000 && !memcmp(tb_buf, big, 200000), "the big paste gave %d bytes", tb_doc.len);
    w3_key(GY_MOD_CTRL, GY_KEY_HOME); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w3_key(GY_MOD_SHIFT, GY_KEY_RIGHT); w3_key(GY_MOD_CTRL, 'C');
    CHECK(gy__c.clip_big_n == 0 && !strcmp(gy__c.clip_text, "ab"), "a short copy after the long one: clip_big_n %d", gy__c.clip_big_n);
    w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'V');
    CHECK(!strcmp(tb_buf, "ab"), "the short copy pasted \"%.20s\" (%d bytes)", tb_buf, tb_doc.len);
    gy__clip_set(big, 200000); w3_key(GY_MOD_CTRL, 'A'); w3_key(GY_MOD_CTRL, 'V');
    CHECK(tb_doc.len == 200000, "the long copy again pasted %d bytes", tb_doc.len);
    gy_shutdown();
    if (!tb_open("", 10, 0, 120)) return 0;
    w3_click(tb_r.x + 20, tb_r.y + 8);
    gy__clip_set("\xe2\x82\xac\xe2\x82\xac\xe2\x82\xac\xe2\x82\xac", 12); w3_key(GY_MOD_CTRL, 'V');
    CHECK(tb_doc.len == 9, "a paste over cap 10 kept %d bytes, want 9", tb_doc.len);
    gy_unfocus(); frames(w3_run, 2);
    return 1;
}

/* --- the test-side reference wrap (fixed advances, the 2.6 rule) ----------------------------------- */
static int ref_wrap(const char *s, int len, int adv, int tw, int wpx, int *ls, int max) {
    int n = 0, p = 0;
    for (;;) {
        int st = p, x = 0, brk = -1;
        if (p >= len && !(n == 0 || s[len - 1] == '\n')) break;
        if (n >= max) break;
        ls[n++] = p;
        if (p >= len) break;
        for (;;) {
            int a;
            if (p >= len) break;
            if (s[p] == '\n') { p++; break; }
            a = s[p] == '\t' ? (x / tw + 1) * tw - x : adv;
            if (wpx > 0 && p > st && s[p] != ' ' && x + a > wpx) { if (brk > st) p = brk; break; }
            x += a;
            if (s[p] == ' ' || s[p] == '\t') brk = p + 1;
            p++;
        }
    }
    return n;
}
static int tw_check(const char *what) {
    gy__tx *t = tb_tx("T##t");
    static int ref[4096];
    int n, i, adv = gy__tx_adv('a');
    if (!t) { LOG("%s: no cache; ", what); return 0; }
    n = ref_wrap(tb_buf, tb_doc.len, adv, 4 * gy__tx_adv(' '), (tb_flags & GY_TEXT_WRAP) ? t->wrap_px : 0, ref, 4096);
    if (n != t->nls) { LOG("%s: %d lines, the reference %d; ", what, t->nls, n); return 0; }
    for (i = 0; i < n; i++) if (ref[i] != t->ls[i]) { LOG("%s: line %d starts at %d, the reference at %d; ", what, i, t->ls[i], ref[i]); return 0; }
    return 1;
}
static int tw_inner(void) {
    static const char *text = "The quick brown fox jumps over the lazy dog and keeps running far away.\nSecond paragraph with more words to wrap.\n\nlast";
    int w, adv, i;
    char word[160];
    if (!tb_open(text, 8192, GY_TEXT_WRAP, 200)) return 0;
    adv = gy__tx_adv('a');
    W3RUN(tw_ui);
    for (w = 5; w <= 60; w++) {                /* box widths of 5 to 60 characters */
        tw_cellw = (float)(w * adv + 2 * gy__c.rs.inset + gy__c.rs.scroll) / gy__c.scale;
        frames(w3_run, 2);
        CHECK(tw_check("a width"), "at %d characters", w);
    }
    for (i = 0; i < 100; i++) word[i] = 'w';
    word[100] = 0;
    gy_textdoc_set(&tb_doc, word);
    tw_cellw = (float)(20 * adv + 2 * gy__c.rs.inset + gy__c.rs.scroll) / gy__c.scale; frames(w3_run, 2);
    {   gy__tx *t = tb_tx("T##t");
        CHECK(t && t->nls == 5 && t->ls[1] == 20 && t->ls[4] == 80, "a 100-character word in 20: %d lines, the second at %d", t ? t->nls : -1, t && t->nls > 1 ? t->ls[1] : -1); }
    W3RUN(tb_ui);
    gy_textdoc_set(&tb_doc, "a\tb\tc\n\tx"); tb_flags = 0; frames(w3_run, 2);
    {   gy__tx *t = tb_tx("T##t"); int tw = 4 * gy__tx_adv(' ');
        CHECK(gy__tx_x(t, &tb_doc, 2, NULL) == tw && gy__tx_x(t, &tb_doc, 4, NULL) == 2 * tw && gy__tx_x(t, &tb_doc, 7, NULL) == tw, "tabs are not on multiples of 4 spaces"); }
    gy_textdoc_set(&tb_doc, text); tb_flags = GY_TEXT_WRAP; frames(w3_run, 2);
    CHECK(tw_check("the default width"), "the default width");
    {   int f0 = gy__c.tx_fullwraps;
        gy_offscreen(380, 300); frames(w3_run, 2); CHECK(tw_check("a resize") && gy__c.tx_fullwraps == f0 + 1, "a resize: %d full wraps", gy__c.tx_fullwraps - f0);
        gy_font_size(18); frames(w3_run, 2); CHECK(tw_check("a font size") && gy__c.tx_fullwraps == f0 + 2, "a font size change");
        gy_font_size(0); gy_scale_set(1.25f); frames(w3_run, 2); CHECK(tw_check("1.25"), "factor 1.25");
        gy_scale_set(2); frames(w3_run, 2); CHECK(tw_check("2"), "factor 2");
        gy_scale_set(1); frames(w3_run, 2); }
    tb_flags = 0; frames(w3_run, 2);
    {   gy__tx *t = tb_tx("T##t"); int mx = 0;
        for (i = 0; i < t->nls; i++) mx = gy__maxi(mx, t->lw[i]);
        CHECK(t->wmax == mx && mx == (int)strlen("The quick brown fox jumps over the lazy dog and keeps running far away.") * adv, "no WRAP: the widest line %d, wmax %d", mx, t->wmax); }
    return 1;
}
static int t_w3_text_wrap(void) { int ok; tf_on(); ok = tw_inner(); tf_off(); return ok; }

/* --- w3_wrap_fuzz: the incremental wrap equals a full one after every edit --------------------- */
static int wf_compare(gy__tx *t, const char *what, int i) {
    gy__tx ref;
    int k, ok = 1;
    memset(&ref, 0, sizeof ref);
    ref.wrap_px = t->wrap_px; ref.flags = t->flags; ref.font = t->font;
    gy__tx_full(&ref, &tb_doc);
    if (ref.nls != t->nls || memcmp(ref.ls, t->ls, sizeof(int) * (size_t)(ref.nls + 1)) || memcmp(ref.lw, t->lw, sizeof(int) * (size_t)ref.nls) || ref.wmax != t->wmax) {
        for (k = 0; k < gy__mini(ref.nls, t->nls) && ref.ls[k] == t->ls[k] && ref.lw[k] == t->lw[k]; k++) {}
        LOG("%s edit %d: lines %d (full %d), first difference at line %d (start %d/%d, width %d/%d), wmax %d/%d; ", what, i, t->nls, ref.nls, k,
            k < t->nls ? t->ls[k] : -1, k < ref.nls ? ref.ls[k] : -1, k < t->nls ? t->lw[k] : -1, k < ref.nls ? ref.lw[k] : -1, t->wmax, ref.wmax);
        ok = 0;
    }
    if (ok && t->nck) {                        /* every checkpoint exact; the gaps between CK/2 and 2 CK */
        int tw = gy__tx_tabw();
        for (k = 0; k < t->nck && ok; k++) {
            int line = gy__tx_line_of(t, t->ckp[k]), c = 0, x = gy__tx_walk(tb_buf, tb_doc.len, t->ls[line], t->ckp[k], 0, &c, tw), e = t->ls[line + 1], nx, tab;
            int prev = k > 0 && t->ckp[k - 1] >= t->ls[line] ? t->ckp[k - 1] : t->ls[line];
            if (e > t->ls[line] && tb_buf[e - 1] == '\n') e--;
            nx = k + 1 < t->nck && t->ckp[k + 1] < t->ls[line + 1] ? t->ckp[k + 1] : e;
            tab = gy__tx_first_tab(tb_buf, t->ckp[k], nx);
            if ((tb_buf[t->ckp[k]] & 0xC0) == 0x80 || x != t->ckx[k] || c != t->ckc[k] || tab != t->ckt[k]) { LOG("%s edit %d: checkpoint %d (byte %d) x %d/%d c %d/%d tab %d/%d; ", what, i, k, t->ckp[k], t->ckx[k], x, t->ckc[k], c, t->ckt[k], tab); ok = 0; }
            if (ok && (t->ckp[k] - prev < GY__TX_CK / 2 || t->ckp[k] - prev > 2 * GY__TX_CK)) { LOG("%s edit %d: the gap before checkpoint %d is %d bytes; ", what, i, k, t->ckp[k] - prev); ok = 0; }
            if (ok && nx - t->ckp[k] > 2 * GY__TX_CK) { LOG("%s edit %d: the gap after checkpoint %d is %d bytes; ", what, i, k, nx - t->ckp[k]); ok = 0; }
        }
    }
    if (ok && !(t->flags & GY_TEXT_WRAP)) {    /* every long line has checkpoints */
        for (k = 0; k < t->nls && ok; k++) if (t->ls[k + 1] - t->ls[k] > GY__TX_CK) { int k0, k1; gy__tx_ck_range(t, k, &k0, &k1); if (k1 == k0) { LOG("%s edit %d: line %d is long with no checkpoint; ", what, i, k); ok = 0; } }
    }
    gy__heap_free(ref.ls); gy__heap_free(ref.lw); gy__heap_free(ref.ckp); gy__heap_free(ref.ckx); gy__heap_free(ref.ckc); gy__heap_free(ref.ckt);
    return ok;
}
static int wf_run(int wrap, int n, unsigned seed) {
    gy__tx *t;
    unsigned r = seed;
    int i;
    t = tb_tx("T##t");
    if (!t) { LOG("no cache; "); return 0; }
    for (i = 0; i < n; i++) {
        int len = tb_doc.len, a, b, k;
        char ins[64];
        g_fz_step = i;                         /* a text fuzzer: no layout to round-trip, its step for the FAIL line */
        r = r * 1103515245u + 12345u; k = (int)((r >> 16) % 100);
        a = len ? (int)((r >> 4) % (unsigned)(len + 1)) : 0; a = gy__tx_cs(tb_buf, a);
        r = r * 1103515245u + 12345u;
        b = gy__tx_cs(tb_buf, gy__mini(len, a + (int)((r >> 16) % (k < 40 ? 3 : 40))));
        if (k < 35) { int m = 1 + (int)((r >> 8) % 6), j; for (j = 0; j < m; j++) ins[j] = " abcdefghij\t"[(r >> (j + 3)) % 12]; tb_doc.caret = gy__tx_replace(t, &tb_doc, a, a, ins, m, 1); }
        else if (k < 55) { if (a != b) tb_doc.caret = gy__tx_replace(t, &tb_doc, a, b, "", 0, 2); }
        else if (k < 70) { static const char *p[4] = { "word\nnext", "x\n\ny", "\n", "long words here\tand\nmore" }; const char *q = p[(r >> 9) % 4]; tb_doc.caret = gy__tx_replace(t, &tb_doc, a, b, q, (int)strlen(q), 3); }
        else if (k < 80) tb_doc.caret = gy__tx_replace(t, &tb_doc, a, a, "\n", 1, 1);
        else if (k < 90) (void)gy__tx_undo(t, &tb_doc, 0);
        else (void)gy__tx_undo(t, &tb_doc, 1);
        tb_doc.anchor = tb_doc.caret = gy__mini(tb_doc.caret, tb_doc.len);
        if (!wf_compare(t, wrap ? "WRAP" : "no WRAP", i)) return 0;
    }
    return 1;
}
static int t_w3_wrap_fuzz(void) {
    char *text;
    int i, n = QN(5000), f0;
    if (!tb_open("The first line of a fuzzed box.\nA second one, long enough to wrap twice at this width, with words.\n\nend", 1 << 20, GY_TEXT_WRAP, 200)) return 0;
    if (!wf_run(1, n, fz_begin("w3_wrap_fuzz", 0xF022u))) return 0;   /* --seed N: N, then N + 1 below */
    text = (char *)malloc(400000);
    {   int p = 0, L;
        for (L = 0; L < 6; L++) {               /* lines of 3 KB to 40 KB with tabs */
            int m = L == 0 ? 3000 : L == 1 ? 40000 : L == 2 ? 9000 : L == 3 ? 12000 : L == 4 ? 4500 : 20000;
            for (i = 0; i < m; i++) text[p++] = i % 997 == 996 ? '\t' : (char)('a' + (i * 7 + L) % 26);
            text[p++] = '\n';
        }
        text[p] = 0;
    }
    gy_shutdown();
    if (!tb_open(text, 1 << 20, 0, 200)) { free(text); return 0; }
    free(text);
    if (!wf_compare(tb_tx("T##t"), "no WRAP start", -1)) return 0;
    if (!wf_run(0, n, g_fz_seed = g_fz_seed + 1)) return 0;
    /* an app write that bumps rev, and one that only changes len, are both caught */
    f0 = gy__c.tx_fullwraps;
    tb_buf[5] = 'Z'; tb_doc.rev++; w3_run();
    CHECK(gy__c.tx_fullwraps == f0 + 1 && tb_tx("T##t")->ucur == 0, "a rev bump was not caught");
    tb_buf[tb_doc.len - 1] = 0; tb_doc.len--; w3_run();
    CHECK(gy__c.tx_fullwraps == f0 + 2, "a len change was not caught");
    LOG("%d edits on a WRAP box and %d on a no-WRAP box with lines of 3-40 KB: every wrap exact; ", n, n);
    return 1;
}

/* --- w3_text_undo ------------------------------------------------------------------------------- */
static int t_w3_text_undo(void) {
    gy__tx *t;
    int i;
    if (!tb_open("", 8192, 0, 120)) return 0;
    w3_click(tb_r.x + 20, tb_r.y + 8);
    for (i = 0; i < 5; i++) { tick(100); w3_type("a"); }
    w3_key(GY_MOD_CTRL, 'Z'); CHECK(tb_doc.len == 0, "typing within 1 s is not one step: \"%s\"", tb_buf);
    w3_type("a"); tick(1500); w3_type("b");
    w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "a"), "after a 1.5 s pause: \"%s\"", tb_buf);
    w3_key(GY_MOD_CTRL, 'Y'); CHECK(!strcmp(tb_buf, "ab") && tb_doc.caret == 2, "redo: \"%s\" caret %d", tb_buf, tb_doc.caret);
    gy__clip_set("paste\nme", 8); w3_key(GY_MOD_CTRL, 'V'); tick(10); w3_type("q");
    w3_key(GY_MOD_CTRL, 'Z'); w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "ab"), "a paste is not one step: \"%s\"", tb_buf);
    tick(10); gy__c.ime_commit = 1; gy_input_char(0x65E5); gy_input_char(0x672C); w3_run();
    CHECK(!strcmp(tb_buf, "ab\xe6\x97\xa5\xe6\x9c\xac"), "the IME commit gave \"%s\"", tb_buf);
    w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "ab"), "an IME commit is not one step: \"%s\"", tb_buf);
    tb_doc.anchor = 0; tb_doc.caret = 1; w3_run(); tick(1500); w3_type("X");
    w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "ab") && tb_doc.anchor == 0 && tb_doc.caret == 1, "undo did not put back the caret and anchor (%d..%d)", tb_doc.anchor, tb_doc.caret);
    gy_textdoc_set(&tb_doc, "new"); w3_run();
    t = tb_tx("T##t");
    CHECK(t && t->un == 0 && t->ucur == 0, "gy_textdoc_set did not empty the history");
    w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "new"), "an undo after gy_textdoc_set changed it");
    /* the limit: the oldest records go, the kept ones still undo exactly */
    gy__c.tx_undo_cap = 4096;
    w3_key(GY_MOD_CTRL, GY_KEY_END);
    for (i = 0; i < 60; i++) { char s[80]; snprintf(s, sizeof s, "%02d-%s", i, "0123456789012345678901234567890123456789012345678901234"); tick(1500); gy__clip_set(s, (int)strlen(s)); w3_key(GY_MOD_CTRL, 'V'); }
    t = tb_tx("T##t");
    CHECK(t->un <= 4096 && t->un > 0, "the history holds %d bytes over a 4096 cap", t->un);
    {   int steps = 0; char keep[8192]; strcpy(keep, tb_buf);
        while (t->ucur > 0 && steps < 100) { w3_key(GY_MOD_CTRL, 'Z'); steps++; t = tb_tx("T##t"); }
        CHECK(steps > 10 && steps < 60 && tb_doc.len == 3 + (60 - steps) * 58, "%d undos left %d bytes", steps, tb_doc.len);
        CHECK(!memcmp(tb_buf, keep, (size_t)tb_doc.len), "the kept undos did not restore exactly"); }
    gy__c.tx_undo_cap = 0;
    /* two boxes keep separate histories */
    gy_shutdown();
    {   int k;
        for (k = 0; k < 2; k++) { tb_docs[k].buf = tb_bufs[k]; tb_docs[k].cap = 256; gy_textdoc_set(&tb_docs[k], ""); }
        tb_n = 2; tb_hide_from = 99; tb_hide_to = -1;
        if (!open_at(420, 200)) return 0;
        W3RUN(tbm_ui); frames(w3_run, 2);
        w3_click(30, 20); w3_type("one"); w3_click(150, 20); w3_type("two");
        w3_click(30, 20); w3_key(GY_MOD_CTRL, 'Z');
        CHECK(tb_bufs[0][0] == 0 && !strcmp(tb_bufs[1], "two"), "two boxes: undo in the first gave \"%s\" / \"%s\"", tb_bufs[0], tb_bufs[1]);
        w3_click(150, 20); w3_key(GY_MOD_CTRL, 'Z'); CHECK(tb_bufs[1][0] == 0, "the second box's undo gave \"%s\"", tb_bufs[1]);
        gy_unfocus(); frames(w3_run, 2);
    }
    return 1;
}

/* --- w3_text_big: the work follows the view, not the text ------------------------------------- */
typedef struct { int inst, glyphs, dirty, walked; } tbg_frame;
static int tbg_glyphs(void) { int i, n = 0; for (i = 0; i < gy__c.ninst; i++) n += gy__c.inst[i].kind == GY__K_GLYPH; return n; }
static void tbg_note(tbg_frame *f) { f->inst = gy__c.ninst; f->glyphs = tbg_glyphs(); f->dirty = gy_get_stats().dirty_tiles; f->walked = gy__c.tx_walked; }
static char *tbg_make(int size, int single) {
    char *s = (char *)malloc((size_t)size + 64);
    int p = 0, k = 0;
    if (!s) return NULL;
    if (single) { for (p = 0; p < size; p++) s[p] = p % 1024 == 1023 ? '\t' : (char)('a' + p % 16); s[size] = 0; return s; }
    while (p < 4096) { int m = 20 + (k * 17) % 51, j; for (j = 0; j < m && p < 4096; j++) s[p++] = j % 6 == 5 ? ' ' : (char)('a' + (j + k) % 26); if (p < 4096) s[p++] = '\n'; k++; }
    while (p < size - 4096) { int m = 20 + (k * 17) % 51, j; for (j = 0; j < m && p < size - 4096; j++) s[p++] = j % 6 == 5 ? ' ' : (char)('a' + (j + k) % 26); if (p < size - 4096) s[p++] = '\n'; k++; }
    k = 7;
    while (p < size) { int m = 30 + (k * 13) % 41, j; for (j = 0; j < m && p < size; j++) s[p++] = j % 5 == 4 ? ' ' : (char)('A' + (j + k) % 26); if (p < size - 1) s[p++] = '\n'; k++; }
    s[size - 1] = 'z';                          /* the last line without \n */
    s[size] = 0;
    return s;
}
/* the script: frames at the start (a caret move, a typed key, a blink), then the same at the end */
static int tbg_run(int size, int single, tbg_frame *fr, int *nf, int *rew, int *line_end, int *col_end, double *ms_full) {
    char *text = tbg_make(size, single);
    double t0;
    int n = 0;
    if (!text) return 0;
    gy_shutdown();
    if (!open_at(420, 300)) { free(text); return 0; }
    if (tb_cap < size + 64) { free(tb_buf); tb_buf = (char *)malloc((size_t)size + 64); tb_cap = size + 64; }
    memset(&tb_doc, 0, sizeof tb_doc); tb_doc.buf = tb_buf; tb_doc.cap = tb_cap;
    gy_textdoc_set(&tb_doc, text); free(text);
    tb_flags = single ? 0 : GY_TEXT_WRAP; tb_h = 120; tb_in_scroll = 0;
    W3RUN(tb_ui);
    t0 = sd_qpc(); w3_run(); *ms_full = sd_qpc() - t0; w3_run();
    w3_click(tb_r.x + 30, tb_r.y + 8); gy_input_mouse(-100, -100); w3_run();
    gy_input_key(GY_KEY_RIGHT, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_RIGHT, 0); w3_run();
    gy_input_char('k'); w3_run(); tbg_note(&fr[n++]);
    tick(530); w3_run(); tbg_note(&fr[n++]);
    gy_input_key(GY_KEY_END, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_END, 0); w3_run();
    gy_input_key(GY_KEY_HOME, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_HOME, 0); w3_run();
    if (single) {                              /* the middle: the app scrolls to the same distance from the end */
        gy__tx *t = tb_tx("T##t");
        tb_doc.scroll_x = (float)((t->wmax - 20000) & ~15) / gy__c.scale;   /* a float holds it exactly */ tick(1000); w3_run(); tbg_note(&fr[n++]);
        gy_input_mouse(tb_r.x + 100, tb_r.y + 10); w3_run(); gy_input_button(0, 1); w3_run(); tbg_note(&fr[n++]); gy_input_button(0, 0); w3_run();
        gy_input_mouse(-100, -100); w3_run();
    }
    w3_key(GY_MOD_CTRL, GY_KEY_END);
    gy_input_key(GY_KEY_LEFT, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_LEFT, 0); w3_run();
    gy_input_char('k'); w3_run(); tbg_note(&fr[n++]); *rew = gy__c.tx_rewrapped;
    tick(530); w3_run(); tbg_note(&fr[n++]);
    gy_input_key(GY_KEY_HOME, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_HOME, 0); w3_run();
    gy_input_key(GY_KEY_END, 1); w3_run(); tbg_note(&fr[n++]); gy_input_key(GY_KEY_END, 0); w3_run();
    *line_end = tb_doc.line; *col_end = tb_doc.col;
    *nf = n;
    return 1;
}
static int tbg_inner(void);
static int t_w3_text_big(void) { int ok; tf_on(); ok = tbg_inner(); tf_off(); return ok; }
static int tbg_inner(void) {
    tbg_frame a[16], b[16];
    int na, nb, ra, rb, la, lb, ca, cb, i, k;
    double fa, fb;
    for (k = 0; k < 2; k++) {
        int s1 = k ? 102400 : 100 * 1024, s2 = k ? 10485760 : 10 * 1024 * 1024;
        if (!tbg_run(s1, k, a, &na, &ra, &la, &ca, &fa) || !tbg_run(s2, k, b, &nb, &rb, &lb, &cb, &fb)) return 0;
        CHECK(na == nb, "frame counts differ");
        for (i = 0; i < na; i++)
            CHECK(a[i].inst == b[i].inst && a[i].glyphs == b[i].glyphs && a[i].walked == b[i].walked && (k || a[i].dirty == b[i].dirty),   /* one line: the thumb's place differs */
                  "%s frame %d: 100 KB %d instances, %d glyphs, %d walked, %d dirty; 10 MB %d, %d, %d, %d", k ? "one line" : "lines", i,
                  a[i].inst, a[i].glyphs, a[i].walked, a[i].dirty, b[i].inst, b[i].glyphs, b[i].walked, b[i].dirty);
        if (!k) CHECK(ra <= 3 && rb <= 3, "an edit at the end rewrapped %d / %d lines", ra, rb);
        else {
            int vis = 420;
            for (i = 0; i < na; i++) CHECK(a[i].walked <= 3 * GY__TX_CK + vis * 4, "one line, frame %d walked %d bytes", i, a[i].walked);
            {   gy__tx *t = tb_tx("T##t"); gy__tx ref; int c = 0;
                memset(&ref, 0, sizeof ref); ref.flags = t->flags; ref.font = t->font;
                gy__tx_full(&ref, &tb_doc);
                CHECK(ref.lw[0] == t->lw[0] && ref.wmax == t->wmax, "the 10 MB line's width %d, a full wrap %d", t->lw[0], ref.lw[0]);
                gy__tx_walk(tb_buf, tb_doc.len, 0, tb_doc.len, 0, &c, gy__tx_tabw());
                CHECK(cb == c, "col at the end %d, the line has %d characters", cb, c);
                gy__heap_free(ref.ls); gy__heap_free(ref.lw); gy__heap_free(ref.ckp); gy__heap_free(ref.ckx); gy__heap_free(ref.ckc); gy__heap_free(ref.ckt); }
            /* a character and a tab typed near the start of the 10 MB line: the widths stay exact */
            {   gy__tx *t = tb_tx("T##t"); gy__tx ref;
                w3_key(GY_MOD_CTRL, GY_KEY_HOME); w3_key(0, GY_KEY_RIGHT); w3_type("q");
                gy_input_key(GY_KEY_TAB, 1); w3_run(); gy_input_key(GY_KEY_TAB, 0); w3_run();
                tb_flags = GY_TEXT_TABS; w3_key(0, GY_KEY_TAB); tb_flags = 0;
                t = tb_tx("T##t");
                memset(&ref, 0, sizeof ref); ref.flags = t->flags; ref.font = t->font;
                gy__tx_full(&ref, &tb_doc);
                CHECK(ref.lw[0] == t->lw[0] && ref.wmax == t->wmax, "after a typed tab the width is %d, a full wrap %d", t->lw[0], ref.lw[0]);
                gy__heap_free(ref.ls); gy__heap_free(ref.lw); gy__heap_free(ref.ckp); gy__heap_free(ref.ckx); gy__heap_free(ref.ckc); gy__heap_free(ref.ckt); }
        }
        LOG("%s: full wrap %.1f ms (100 KB) and %.1f ms (10 MB); per-frame walk %d..%d bytes, equal; ", k ? "one line" : "lines", fa, fb, a[0].walked, a[na - 1].walked);
    }
    gy_shutdown(); free(tb_buf); tb_buf = NULL; tb_cap = 0;
    return tb_open("small", 256, 0, 120);
}

/* --- w3_text_many: 12 boxes, the cache never thrashes ------------------------------------------ */
static int t_w3_text_many(void) {
    int i, fw;
    for (i = 0; i < 24; i++) { tb_docs[i].buf = tb_bufs[i]; tb_docs[i].cap = 256; gy_textdoc_set(&tb_docs[i], ""); }
    tb_n = 12; tb_hide_from = 99; tb_hide_to = -1;
    if (!open_at(600, 400)) return 0;
    W3RUN(tbm_ui); frames(w3_run, 2);
    for (i = 0; i < 12; i++) {
        int cw = (600 - 2 * gy__c.rs.pad - 3 * gy__c.rs.gap) / 4;
        w3_click(gy__c.rs.pad + (i % 4) * (cw + gy__c.rs.gap) + 20, gy__c.rs.pad + (i / 4) * (gy__dip(40) + gy__c.rs.gap) + 10);
        w3_type("word");
    }
    for (i = 0; i < 12; i++) CHECK(!strcmp(tb_bufs[i], "word"), "box %d holds \"%s\"", i, tb_bufs[i]);
    fw = gy__c.tx_fullwraps;
    for (i = 0; i < 10; i++) { w3_run(); CHECK(gy__c.tx_rewrapped == 0, "a frame with no edit rewrapped %d lines", gy__c.tx_rewrapped); }
    CHECK(gy__c.tx_fullwraps == fw, "frames with no edit made %d full wraps", gy__c.tx_fullwraps - fw);
    CHECK(gy__c.ntx >= 12, "%d slots for 12 boxes", gy__c.ntx);
    w3_click(gy__c.rs.pad + 20, gy__c.rs.pad + 10); w3_key(GY_MOD_CTRL, 'Z');
    CHECK(tb_bufs[0][0] == 0, "Ctrl+Z in box 1 gave \"%s\"", tb_bufs[0]);
    gy_unfocus();
    {   int n0;
        LOG("12 boxes: %d slots; ", gy__c.ntx);
        tb_n = 13; frames(w3_run, 2); n0 = gy__c.ntx; LOG("13: %d; ", n0);
        tb_hide_from = 1; tb_hide_to = 3; frames(w3_run, 3);
        tb_n = 19; frames(w3_run, 2);               /* 6 new: 3 free slots, then the hidden ones' */
        CHECK(gy__c.ntx == n0, "the slots grew from %d to %d with hidden boxes to reuse", n0, gy__c.ntx);
        tb_n = 12; tb_hide_from = 99; tb_hide_to = -1; frames(w3_run, 2);
        w3_click(gy__c.rs.pad + 20, gy__c.rs.pad + 10); w3_type("x");
        tb_hide_from = 0; tb_hide_to = 0; w3_run(); tb_hide_from = 99; tb_hide_to = -1; w3_run();
        w3_click(gy__c.rs.pad + 20, gy__c.rs.pad + 10); w3_key(GY_MOD_CTRL, 'Z');
        CHECK(tb_bufs[0][0] == 0, "a box hidden for 1 frame lost its undo (\"%s\")", tb_bufs[0]);
    }
    LOG("%d slots; no rewrap on quiet frames; ", gy__c.ntx);
    gy_unfocus(); frames(w3_run, 2);
    return 1;
}

/* --- w3_text_ime: a composition in a text box --------------------------------------------------- */
static int ti_inner(void) {
    static const char comp[] = "\xe3\x81\xab\xe3\x81\xbb";
    gy_test_text before[64], after[64];
    int nb, na, i, cw;
    const gy_test_text *t;
    if (!tb_open("line one\nline two\nab cd\nline four", 4096, 0, 120)) return 0;
    tb_click_at(2, 2);
    CHECK(tb_doc.line == 2 && tb_doc.caret == 18 + 2, "the caret is not on line 3 (line %d)", tb_doc.line);
    nb = gy_test_texts(&t); memcpy(before, t, sizeof(gy_test_text) * (size_t)gy__mini(nb, 64));
    strcpy(gy__c.ime, comp); gy__c.ime_cur = 6; w3_run();
    na = gy_test_texts(&t); memcpy(after, t, sizeof(gy_test_text) * (size_t)gy__mini(na, 64));
    cw = gy__text_w(comp, NULL);
    CHECK(w3_text_has(comp), "the composition is not drawn");
    {   int y3 = tb_ay() + 2 * gy__lineh(), ok_rest = 0, ok_under = 0;
        for (i = 0; i < na; i++) if ((int)after[i].r.y == y3 && !strcmp(after[i].s, "cd")) ok_rest = 1;
        for (i = 0; i < na; i++) if ((int)after[i].r.y == y3 && !strcmp(after[i].s, " cd")) ok_rest = (int)after[i].r.x == tb_ax() + 2 * gy__tx_adv('a') + cw;
        for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].x1 - gy__c.inst[i].x0 == cw && gy__c.inst[i].y1 - gy__c.inst[i].y0 == gy__c.rs.line) ok_under = 1;
        CHECK(ok_rest, "the rest of line 3 did not move right by the composition's width");
        CHECK(ok_under, "the composition is not underlined");
        for (i = 0; i < nb; i++) if ((int)before[i].r.y != y3) {
            int j, same = 0;
            for (j = 0; j < na; j++) if (!strcmp(before[i].s, after[j].s) && before[i].r.x == after[j].r.x && before[i].r.y == after[j].r.y) same = 1;
            CHECK(same, "\"%s\" on another line moved", before[i].s);
        }
        CHECK(gy__c.ime_x == tb_ax() + 2 * gy__tx_adv('a') + gy__text_w(comp, comp + 6) && gy__c.ime_y == y3, "ime_x/ime_y %d,%d", gy__c.ime_x, gy__c.ime_y); }
    gy__c.ime[0] = 0;
    {   unsigned rev = tb_doc.rev; gy__tx *tx;
        gy__c.ime_commit = 1; gy_input_char(0x306B); gy_input_char(0x307B); w3_run();
        CHECK(!strncmp(tb_buf + 20, comp, 6) && tb_doc.rev == rev + 1, "the commit did not insert as one edit");
        tx = tb_tx("T##t");
        w3_key(GY_MOD_CTRL, 'Z'); CHECK(!strcmp(tb_buf, "line one\nline two\nab cd\nline four") && tx->ucur == 0, "the commit is not one undo step"); }
    {   unsigned rev = tb_doc.rev; int n0 = tb_doc.len;
        gy__c.ime_commit = 1; for (i = 0; i < 70; i++) gy_input_char(0x3042 + i % 40);
        w3_run();
        CHECK(tb_doc.len == n0 + 70 * 3 && tb_doc.caret == 20 + 70 * 3 && tb_doc.rev == rev + 1, "a 70-character commit inserted %d bytes (round 2: whole, no 64 cap)", tb_doc.len - n0);
        w3_key(GY_MOD_CTRL, 'Z'); CHECK(tb_doc.len == n0, "the long commit is not one undo step"); }
    gy_unfocus(); frames(w3_run, 2);
    return 1;
}
static int t_w3_text_ime(void) { int ok; tf_on(); ok = ti_inner(); tf_off(); return ok; }

/* --- w3_caret_tiles: a blink costs only the caret's tiles --------------------------------------- */
static int ct_case(int tbox) {
    int i, ok = 0;
    if (tbox) { if (!tb_open("hello\nworld", 256, 0, 120)) return 0; w3_click(tb_r.x + 30, tb_r.y + 8); }
    else { if (!fd_open(0, 0, "hello", "x")) return 0; fd_click_end(0); }
    gy_input_mouse(-100, -100); w3_run(); w3_run();
    for (i = 0; i < 3; i++) {
        unsigned nw = gy_get_stats().next_wake_ms;
        const gy__inst *c = NULL;
        int k, tiles;
        g_now = nw; gy_input_time(g_now); w3_run();
        for (k = 0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && gy__c.inst[k].col0 == gy_theme_get()->text && gy__c.inst[k].x1 - gy__c.inst[k].x0 == gy__c.rs.line) c = &gy__c.inst[k];
        if (!c) {                              /* the caret went off: the tiles it covered are the ones drawn */
            gy_input_time(g_now);
        }
        {   const gy__inst *cc = c;
            static gy__ir cr;
            if (cc) cr = (gy__ir){ cc->x0, cc->y0, cc->x1 - cc->x0, cc->y1 - cc->y0 };
            tiles = (cr.x + cr.w - 1) / 64 - cr.x / 64 + 1;
            tiles *= (cr.y + cr.h - 1) / 64 - cr.y / 64 + 1;
            if (i > 0) CHECK(gy_get_stats().dirty_tiles == tiles, "%s blink %d drew %d tiles, the caret covers %d", tbox ? "text box" : "field", i, gy_get_stats().dirty_tiles, tiles);
        }
        CHECK(gy_get_stats().next_wake_ms - g_now == 530, "the next blink is %d ms away", (int)(gy_get_stats().next_wake_ms - g_now));
        ok = 1;
    }
    gy_unfocus(); frames(w3_run, 2);
    return ok;
}
static int t_w3_caret_tiles(void) { if (!ct_case(0)) return 0; gy_shutdown(); return ct_case(1); }

/* --- w3_exact: dirty tiles stay exact through every W3 widget ------------------------------------ */
static int ex_run(int tiles, uint64_t *hs, int *n) {
    int k = 0, i;
#define EXF() do { w3_scene(); if (k < 400) hs[k++] = frame_hash(); } while (0)
    gy_shutdown();
    if (!open_at(760, 560)) return 0;
    w3_reset(); gy_tiles(tiles);
    gy_input_mouse(-100, -100); EXF(); EXF();
    for (i = 0; i < R_N; i++) {                /* hover, press and release on every widget */
        int x = i >= R_SPIN && i <= R_FI ? W.r[i].x + W.r[i].w - 12 : W.r[i].x + gy__mini(W.r[i].w / 2, 40), y = W.r[i].y + gy__mini(W.r[i].h / 2, 30);
        gy_input_mouse(x, y); EXF(); gy_input_button(0, 1); EXF(); tick(20); gy_input_button(0, 0); EXF();
        if (i >= R_SPIN) { gy_input_char('7'); EXF(); }
        gy_input_key(GY_KEY_TAB, 1); EXF(); gy_input_key(GY_KEY_TAB, 0); EXF();
        gy_input_key(GY_KEY_DOWN, 1); EXF(); gy_input_key(GY_KEY_DOWN, 0); EXF();
        tick(300); EXF();
    }
    gy_input_mouse(W.r[R_SPLIT].x + W.r[R_SPLIT].w - 8, w3_cy(W.r[R_SPLIT])); EXF(); gy_input_button(0, 1); EXF(); gy_input_button(0, 0); EXF();
    gy_input_mouse(W.r[R_SPLIT].x + 40, W.r[R_SPLIT].y + W.r[R_SPLIT].h + 40); EXF(); gy_input_button(0, 1); EXF(); gy_input_button(0, 0); EXF();
    gy_input_mouse(W.r[R_F4].x + W.r[R_F4].w - 20, w3_cy(W.r[R_F4])); EXF(); gy_input_button(1, 1); EXF(); gy_input_button(1, 0); EXF();
    gy_input_mouse(-100, -100); EXF(); gy_input_key(GY_KEY_ESC, 1); EXF(); gy_input_key(GY_KEY_ESC, 0); EXF();
    gy_input_mouse(W.r[R_TB].x + 30, W.r[R_TB].y + 10); EXF(); gy_input_button(0, 1); EXF();
    gy_input_mouse(W.r[R_TB].x + 120, W.r[R_TB].y + 50); EXF(); gy_input_button(0, 0); EXF();
    gy_input_wheel(-1); EXF(); tick(530); EXF(); tick(530); EXF();
#undef EXF
    *n = k;
    return 1;
}
static int t_w3_exact(void) {
    static uint64_t a[400], b[400];
    int na, nb, i;
    if (!ex_run(0, a, &na) || !ex_run(1, b, &nb)) return 0;
    CHECK(na == nb, "frame counts differ");
    for (i = 0; i < na; i++) CHECK(a[i] == b[i], "frame %d differs between dirty tiles and a full redraw", i);
    LOG("%d frames equal with tiles on and off; ", na);
    gy_shutdown();
    return w3_open_at(1);
}

/* --- w3_focus_walk: keyboard reach ------------------------------------------------------------ */
static int t_w3_focus_walk(void) {
    static const char *const names[] = { "A switch", "Some of them", NULL, "Toggle", "Add one##i", "Search##i", "Picture##b", "A link", "Run##s", "Repeat",
                                         "Level", NULL, NULL, "Vertical", "Knob", "Spin", "Name", "Find", "Fixed", "Menu", "Number", "Password", "Float", "Int", "Notes" };
    int i, n = (int)(sizeof names / sizeof names[0]);
    if (!w3_open_at(1)) return 0;
    W3RUN(w3_body);
    CHECK(gy__c.nkf == n, "%d Tab stops, want %d", gy__c.nkf, n);
    for (i = 0; i < n; i++) {
        uint32_t want = names[i] ? gy__id(names[i]) : i == 2 ? w3_item_id("Medium", 1) : i == 11 ? gy__id("Range") ^ 0x2A01u : gy__id("Range") ^ 0x2A02u;
        CHECK(gy__c.kf[i] == want, "stop %d is not %s", i, names[i] ? names[i] : "the radio group / a range knob");
    }
    CHECK(w3_count_col(GY__K_BOX, 0) >= 0, "");
    {   int outline_before = 0, k;
        for (k = 0; k < gy__c.ninst; k++) if (gy__c.inst[k].kind == GY__K_BOX && gy__c.inst[k].col0 == 0 && gy__c.inst[k].col1 == gy_theme_get()->accent && gy__c.inst[k].border > 0) outline_before++;
        w3_tab(1);
        CHECK(gy__c.kfocus == gy__c.kf[0] && gy__c.kvis, "Tab did not reach the first stop with an outline");
        (void)outline_before;
    }
    /* after a Tab to each: its keys act (the buttons: Space; sliders: Right / Up; fields: typing) */
    w3_key(0, GY_KEY_SPACE); CHECK(W.sw == 0, "Space on the switch after Tab");
    w3_tab(1); w3_key(0, GY_KEY_SPACE); CHECK(W.c3 == GY_CHECK_ON, "Space on check3 after Tab");
    w3_tab(1); w3_key(0, GY_KEY_DOWN); CHECK(W.rsel == 2, "Down on the radio group after Tab");
    w3_tab(1); w3_key(0, GY_KEY_SPACE); CHECK(W.tog == 0, "Space on the toggle after Tab");
    w3_tab(1); w3_key(0, GY_KEY_ENTER); CHECK(W.icon == 1, "Enter on the icon button after Tab");
    w3_tab(6); w3_key(0, GY_KEY_RIGHT); CHECK(gy__absf(W.sl - 0.3f) < 1e-4f, "Right on the slider after Tab: %f", (double)W.sl);
    w3_tab(1); w3_key(0, GY_KEY_RIGHT); CHECK(gy__absf(W.ra - 0.25f) < 1e-4f, "Right on range knob a: %f", (double)W.ra);
    w3_tab(1); w3_key(0, GY_KEY_LEFT); CHECK(gy__absf(W.rb - 0.65f) < 1e-4f, "Left on range knob b: %f", (double)W.rb);
    w3_tab(1); w3_key(0, GY_KEY_UP); CHECK(gy__absf(W.vs - 0.3f) < 1e-4f, "Up on the vertical slider: %f", (double)W.vs);
    w3_tab(1); w3_key(0, GY_KEY_UP); CHECK(gy__absf(W.kn - 0.55f) < 1e-4f, "Up on the knob: %f", (double)W.kn);
    w3_tab(1); w3_key(0, GY_KEY_UP); CHECK(W.sp == 13, "Up in the spinner after Tab: %f", (double)W.sp);
    w3_tab(1); w3_type("z"); CHECK(!strcmp(W.f1, "z"), "typing after a Tab to the field: \"%s\"", W.f1);
    w3_tab(8); w3_type("q"); CHECK(W.doc.buf[W.doc.caret - 1] == 'q', "typing after a Tab to the text box");
    gy_unfocus(); w3_run();
    /* after a click: kfocus there, no outline, Enter / Space / arrows reach the app */
    {   static const int ks[] = { R_SW, R_C3, R_TOG, R_ICON, R_REP, R_SL, R_VS, R_KNOB };
        int k, j;
        for (k = 0; k < (int)(sizeof ks / sizeof ks[0]); k++) {
            gy__ir r = W.r[ks[k]];
            float sl = W.sl, vs = W.vs, kn = W.kn; int sw = W.sw, c3 = W.c3, tog = W.tog;
            int x = ks[k] == R_VS ? w3_cx(r) : ks[k] == R_KNOB ? w3_cx(r) : r.x + 10, y = ks[k] == R_VS || ks[k] == R_KNOB ? r.y + gy__lineh() + 20 : w3_cy(r);
            w3_click(x, y); gy_input_mouse(-100, -100); w3_run();
            sl = W.sl; vs = W.vs; kn = W.kn; sw = W.sw; c3 = W.c3; tog = W.tog;
            CHECK(!gy__c.kvis, "widget %d: an outline after a click", ks[k]);
            for (j = 0; j < 4; j++) {
                static const int keys[4] = { GY_KEY_ENTER, GY_KEY_SPACE, GY_KEY_RIGHT, GY_KEY_UP };
                CHECK(w3_app_sees(0, keys[j]), "widget %d: key %d did not reach the app after a click", ks[k], keys[j]);
            }
            CHECK(sl == W.sl && vs == W.vs && kn == W.kn && sw == W.sw && c3 == W.c3 && tog == W.tog, "widget %d: keys after a click changed a value", ks[k]);
        }
    }
    w3_click(W.r[R_F2].x + W.r[R_F2].w - 40, w3_cy(W.r[R_F2])); w3_key(0, GY_KEY_END); w3_type("k");
    CHECK(strchr(W.f2, 'k') != NULL, "a click on a field did not give it the edit keys");
    gy_unfocus(); gy_input_mouse(-100, -100); frames(w3_run, 2);
    return 1;
}

/* --- w3_idle: nothing asks for a frame at rest ------------------------------------------------ */
static int t_w3_idle(void) {
    int i, d0;
    if (!w3_open_at(1)) return 0;
    frames(w3_scene, 2);
    CHECK(gy_get_stats().next_wake_ms == 0, "at rest a wake is asked for (%u)", gy_get_stats().next_wake_ms);
    d0 = gy_get_stats().frames_drawn;
    for (i = 0; i < 100; i++) { tick(10); w3_scene(); CHECK(gy_get_stats().dirty_tiles == 0, "frame %d at rest drew %d tiles", i, gy_get_stats().dirty_tiles); }
    CHECK(gy_get_stats().frames_drawn == d0, "100 frames at rest drew %d", gy_get_stats().frames_drawn - d0);
    return 1;
}

/* --- w3_contrast: readable, no red ------------------------------------------------------------- */
static const gy_theme g_old_theme;
static int cr_old;                             /* the 11-23 theme: its own white on teal is 3.6 : 1 (as its chosen gy_select) */
static int cr_redish(gy_color c) { int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255); return (c >> 24) && r > g + 40 && r > b + 40; }
static int cr_check(const char *what, double *worst) {
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) {
        gy_color fg = t[i].fg, bg = gy_test_text_bg(i);
        double c = contrast(fg, bg), need = fg == gy_theme_get()->text_dim || (cr_old && fg == gy_theme_get()->accent_text) ? 3.0 : 4.5;
        if (c < *worst) *worst = c;
        CHECK(!cr_redish(fg), "%s: \"%s\" is drawn red", what, t[i].s);
        CHECK(c >= need, "%s: \"%s\" %.2f:1 against its background", what, t[i].s, c);
    }
    for (i = 0; i < gy__c.ninst; i++)
        CHECK(!cr_redish(gy__c.inst[i].col0) && !(gy__c.inst[i].kind == GY__K_BOX && cr_redish(gy__c.inst[i].col1)), "%s: instance %d (kind %d) is red", what, i, gy__c.inst[i].kind);
    return 1;
}
static int cr_scene(const char *what, double *worst) {
    w3_reset(); W3RUN(w3_body); frames(w3_scene, 2);
    w3_click(W.r[R_SPIN].x + 60, w3_cy(W.r[R_SPIN]));   /* a refused number: the violet border */
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key('A', 1); w3_scene(); gy_input_key('A', 0); gy_input_key(GY_KEY_CTRL, 0); w3_scene();
    gy_input_key(GY_KEY_BACK, 1); w3_scene(); gy_input_key(GY_KEY_BACK, 0); w3_scene();
    gy_input_key(GY_KEY_ENTER, 1); w3_scene();
    {   int i, bad = 0; for (i = 0; i < gy__c.ninst; i++) bad += gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col1 == gy_theme_get()->bad;
        CHECK(bad >= 1, "%s: no refused border to check", what); }
    if (!cr_check(what, worst)) return 0;
    gy_input_key(GY_KEY_ENTER, 0); w3_scene();
    gy_unfocus(); gy_input_mouse(-100, -100); frames(w3_scene, 2);
    return cr_check(what, worst);
}
static int t_w3_contrast(void) {
    gy__os_t keep = gy__os;
    double worst = 99;
    int ok;
    if (!open_at(760, 560)) return 0;
    gy_theme_set(&gy__theme_dark);             /* the dark theme itself, also in an --old-theme run */
    ok = cr_scene("dark", &worst);
    if (ok) { gy_theme_set(&g_old_theme); cr_old = 1; ok = cr_scene("old theme", &worst); cr_old = 0; }
    if (ok) { gy__os.spi = stub_spi; gy__os.sys_color = stub_hc_black; stub_hc_on = 1; gy__contrast_check(); ok = cr_scene("high contrast", &worst); stub_hc_on = 0; gy__contrast_check(); }
    gy__os = keep;
    if (ok) {                                  /* this PC's real colours: reported, never a FAIL (they are the PC's, not ours) */
        gy_color w = gy__sys(COLOR_WINDOW), h = gy__sys(COLOR_HIGHLIGHT), ht = gy__sys(COLOR_HIGHLIGHTTEXT), wt = gy__sys(COLOR_WINDOWTEXT), gt = gy__sys(COLOR_GRAYTEXT);
        LOG("this PC's system colours (report only): text %.2f:1, highlight on window %.2f:1, highlight text %.2f:1, gray text %.2f:1; ",
            contrast(wt, w), contrast(h, w), contrast(ht, h), contrast(gt, w));
    }
    if (ok) LOG("every text in three themes: worst %.2f:1; no red text or instance; ", worst);
    gy_shutdown();
    return ok && w3_open_at(1);
}

/* ================================================================================================
   windowed (gytest --windowed, on its own desktop)
   ================================================================================================ */
static POINT wi_comp_pt;
static int wi_comp_n, wi_str_n, wi_assoc_n;
static DWORD wi_assoc_last;
static BOOL WINAPI wi_comp_win(void *c, void *f) { (void)c; wi_comp_pt = ((gy__compform *)f)->pt; wi_comp_n++; return TRUE; }
static LONG WINAPI wi_str(void *c, DWORD what, LPVOID buf, DWORD n) { wi_str_n++; return ime_str(c, what, buf, n); }
static BOOL WINAPI wi_assoc(HWND h, void *c, DWORD fl) { (void)h; (void)c; wi_assoc_n++; wi_assoc_last = fl; return TRUE; }
static void wi_stubs(void) {
    gy__os.imm_get = ime_get; gy__os.imm_release = ime_release; gy__os.imm_str = wi_str;
    gy__os.imm_comp_win = wi_comp_win; gy__os.imm_cand_win = ime_cand_win; gy__os.imm_assoc = wi_assoc;
}
static void (*wi_body)(void);
static int wi_frames(int n) { while (n--) { gy_wake(); if (!gy_frame()) return 0; wi_body(); } return 1; }
static void wi_key(int vk) { PostMessageW(gy__c.hwnd, WM_KEYDOWN, (WPARAM)vk, 0); PostMessageW(gy__c.hwnd, WM_KEYUP, (WPARAM)vk, 0); }
static int wi_ctrl(int k) {                    /* Ctrl+k inside a frame, through GUICy's key input */
    gy_wake(); if (!gy_frame()) return 0;
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key(k, 1); wi_body(); gy_input_key(k, 0); gy_input_key(GY_KEY_CTRL, 0);
    return wi_frames(2);
}

/* --- w_w3_ime: the IME in a text box through real messages ---------------------------------------- */
static void wi_tb_body(void) { gy_textbox("T##w", &tb_doc, 120, 0); }
static int t_w_w3_ime(void) {
    gy__os_t keep = gy__os;
    int ok = 0;
    if (tb_cap < 1024) { free(tb_buf); tb_buf = (char *)malloc(1024); tb_cap = 1024; }
    memset(&tb_doc, 0, sizeof tb_doc); tb_doc.buf = tb_buf; tb_doc.cap = 1024; gy_textdoc_set(&tb_doc, "one\ntwo\nab cd\nfour");
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w3_ime", .w = 420, .h = 200 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    wi_stubs(); wi_comp_n = 0; ime_cand_n = 0; wi_body = wi_tb_body;
    if (!wi_frames(2)) goto out;
    wi_key(VK_TAB); if (!wi_frames(2)) goto out;
    tb_doc.caret = tb_doc.anchor = 8; if (!wi_frames(2)) goto out;   /* line 3's start */
    CHECK_G(gy__c.focus == gy__id("T##w") && tb_doc.line == 2, "the box does not have the keys on line 3");
    {   int caret_x = gy__c.ime_x;               /* the caret's place before anything is composed */
    PostMessageW(gy__c.hwnd, WM_IME_STARTCOMPOSITION, 0, 0);
    ime_comp = L"\x306b\x307b"; ime_cursor = 2;
    PostMessageW(gy__c.hwnd, WM_IME_COMPOSITION, 0, 0x0008 | 0x0080);
    if (!wi_frames(2)) goto out;
    {   int lh = gy__lineh(), y3 = gy__c.rs.pad + gy__c.rs.inset + 2 * lh;
        CHECK_G(wi_comp_n > 0 && wi_comp_pt.y == y3 && wi_comp_pt.x == caret_x, "the composition window is at %ld,%ld, want the caret %d,%d on line 3", wi_comp_pt.x, wi_comp_pt.y, caret_x, y3);
        CHECK_G(ime_cand_n > 0 && ime_cand.y == y3 + lh, "the candidate list is not under line 3"); } }
    ime_result = L"\x65e5"; ime_comp = L"";
    PostMessageW(gy__c.hwnd, WM_IME_COMPOSITION, 0, 0x0800);
    PostMessageW(gy__c.hwnd, WM_IME_ENDCOMPOSITION, 0, 0);
    if (!wi_frames(2)) goto out;
    CHECK_G(!strcmp(tb_buf, "one\ntwo\n\xe6\x97\xa5" "ab cd\nfour"), "after the commit: %d bytes", tb_doc.len);
    wi_key(VK_RETURN); if (!wi_frames(2)) goto out;
    CHECK_G(!strcmp(tb_buf, "one\ntwo\n\xe6\x97\xa5\n" "ab cd\nfour"), "Enter after the commit: %d bytes, caret %d", tb_doc.len, tb_doc.caret);
    gy_unfocus(); if (!wi_frames(2)) goto out;   /* no caret in the picture (the real clock blinks it) */
    LOG("composition window at the caret on line 3, candidates under it, one commit, Enter a new line; ");
    ok = 1;
out:
    gy_end();
    gy__os = keep;
    return ok;
}

/* --- w_w3_password_ime: the IME is off in a password or read-only box ------------------------------ */
static char wp_pw[64], wp_ro[64];
static void wp_body(void) {
    gy_button("Start");
    gy_field("P##w", wp_pw, 64, GY_FIELD_PASSWORD, NULL);
    gy_button("Mid");
    gy_field("R##w", wp_ro, 64, GY_FIELD_READONLY, NULL);
    gy_button("Mid2");
    gy_textbox("T##w", &tb_doc, 80, GY_TEXT_READONLY);
    gy_button("End");
}
static int t_w_w3_password_ime(void) {
    gy__os_t keep = gy__os;
    int ok = 0, j;
    strcpy(wp_pw, "pw"); strcpy(wp_ro, "ro");
    if (tb_cap < 1024) { free(tb_buf); tb_buf = (char *)malloc(1024); tb_cap = 1024; }
    memset(&tb_doc, 0, sizeof tb_doc); tb_doc.buf = tb_buf; tb_doc.cap = 1024; gy_textdoc_set(&tb_doc, "read only");
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w3_password_ime", .w = 420, .h = 300 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    wi_stubs(); wi_body = wp_body;
    if (!wi_frames(2)) goto out;
    wi_key(VK_TAB); if (!wi_frames(2)) goto out;   /* Start */
    for (j = 0; j < 3; j++) {
        static const char *what[3] = { "password", "read-only field", "read-only text box" };
        char before_pw[64], before_ro[64];
        unsigned rev = tb_doc.rev;
        int k;
        if (j) { wi_key(VK_TAB); if (!wi_frames(2)) goto out; }   /* a plain button between (the IME back on) */
        wi_assoc_n = 0;
        wi_key(VK_TAB); if (!wi_frames(2)) goto out;
        (void)k;
        CHECK_G(gy__c.focus_kind == 1 && wi_assoc_n == 1 && wi_assoc_last == 0, "%s: Tab in made %d ImmAssociateContextEx calls (last %lu)", what[j], wi_assoc_n, wi_assoc_last);
        strcpy(before_pw, wp_pw); strcpy(before_ro, wp_ro);
        wi_str_n = 0; ime_comp = L"xyz"; ime_result = L"xyz"; ime_cursor = 3;
        CHECK_G(gy_event(gy__c.hwnd, WM_IME_STARTCOMPOSITION, 0, 0) == 1, "%s: WM_IME_STARTCOMPOSITION not taken", what[j]);
        CHECK_G(gy_event(gy__c.hwnd, WM_IME_COMPOSITION, 0, 0x0008) == 1, "%s: GCS_COMPSTR not taken", what[j]);
        CHECK_G(gy_event(gy__c.hwnd, WM_IME_COMPOSITION, 0, 0x0800) == 1, "%s: GCS_RESULTSTR not taken", what[j]);
        CHECK_G(gy_event(gy__c.hwnd, WM_IME_ENDCOMPOSITION, 0, 0) == 1, "%s: WM_IME_ENDCOMPOSITION not taken", what[j]);
        CHECK_G(gy_event(gy__c.hwnd, WM_IME_CHAR, 'x', 0) == 1, "%s: WM_IME_CHAR not taken", what[j]);
        SendMessageW(gy__c.hwnd, WM_IME_CHAR, 'x', 0);
        if (!wi_frames(2)) goto out;
        CHECK_G(wi_str_n == 0 && !gy__c.ime[0], "%s: the IME string was read (%d) or kept", what[j], wi_str_n);
        CHECK_G(!strcmp(wp_pw, before_pw) && !strcmp(wp_ro, before_ro) && tb_doc.rev == rev, "%s: the text changed", what[j]);
    }
    wi_assoc_n = 0;
    wi_key(VK_TAB); if (!wi_frames(2)) goto out;
    CHECK_G(wi_assoc_n == 1 && wi_assoc_last == 0x10, "Tab out: %d calls (last %lu), want 1 with IACE_DEFAULT", wi_assoc_n, wi_assoc_last);
    LOG("password, read-only field and box: the IME off on the way in, all five messages taken, nothing typed, back on the way out; ");
    ok = 1;
out:
    gy_end();
    gy__os = keep;
    return ok;
}

/* --- clip_bound: another program's text with no 0 at its end is read only up to its block -------------- */
static const WCHAR *cb_ptr;
static SIZE_T cb_size;
static BOOL WINAPI cb_open(HWND h) { (void)h; return TRUE; }
static BOOL WINAPI cb_close(void) { return TRUE; }
static HANDLE WINAPI cb_get(UINT f) { (void)f; return (HANDLE)(INT_PTR)0x1234; }   /* a fake block: only the stubs below see it */
static LPVOID WINAPI cb_lock(HGLOBAL g) { (void)g; return (LPVOID)cb_ptr; }
static BOOL WINAPI cb_unlock(HGLOBAL g) { (void)g; return TRUE; }
static SIZE_T WINAPI cb_gsize(HGLOBAL g) { (void)g; return cb_size; }
static int t_clip_bound(void) {
    static const struct { const char *units; int n; SIZE_T size; const char *want; } C[] = {
        { "ABCD", 4, 8, "ABCD" },              /* no 0 at all: the block's last unit is the text's last */
        { "AB\0D", 4, 8, "AB" },               /* a 0 inside the block ends the text as before */
        { "ABCD", 4, 9, "ABCD" },              /* an odd size: whole units only */
        { "ABCD", 4, 0, "" },                  /* GlobalSize 0 (an error): nothing */
    };
    gy__os_t keep = gy__os;
    char *pg;
    int k, ok = 1;
    DWORD old;
    if (!open_at(320, 200)) return 0;
    pg = (char *)VirtualAlloc(NULL, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!pg || !VirtualProtect(pg + 4096, 4096, PAGE_NOACCESS, &old)) { LOG("VirtualAlloc/VirtualProtect failed; "); return 0; }
    gy__os.clip_open = cb_open; gy__os.clip_close = cb_close; gy__os.clip_get = cb_get;
    gy__os.glock = cb_lock; gy__os.gunlock = cb_unlock; gy__os.gsize = cb_gsize;
    for (k = 0; k < 4 && ok; k++) {
        WCHAR *w = (WCHAR *)(pg + 4096 - 2 * C[k].n);   /* the text ends where the guard page starts */
        HWND hk = gy__c.hwnd;
        const char *p;
        int i;
        for (i = 0; i < C[k].n; i++) w[i] = (WCHAR)(unsigned char)C[k].units[i];
        cb_ptr = w; cb_size = C[k].size;
        gy_begin();
        gy__c.hwnd = (HWND)(INT_PTR)1;           /* the window path; every call it makes is a stub above */
        p = gy__clip_get();
        gy__c.hwnd = hk;
        if (strcmp(p, C[k].want)) { LOG("case %d: \"%s\", want \"%s\"; ", k, p, C[k].want); ok = 0; }
        gy_end();
    }
    gy__os = keep;
    VirtualFree(pg, 0, MEM_RELEASE);
    if (!ok) return 0;
    LOG("4 blocks ending at a guard page: no 0, a 0 inside, an odd size, size 0; read only up to the block; ");
    return 1;
}
/* --- w_w3_clipboard: the real path, never the user's clipboard --------------------------------------- */
static char wc_log[64];
static HGLOBAL wc_set, wc_give;
static BOOL WINAPI wc_open(HWND h) { (void)h; strcat(wc_log, "o"); return TRUE; }
static BOOL WINAPI wc_close(void) { strcat(wc_log, "c"); return TRUE; }
static BOOL WINAPI wc_empty(void) { strcat(wc_log, "e"); return TRUE; }
static HANDLE WINAPI wc_get(UINT f) { (void)f; strcat(wc_log, "g"); return wc_give; }
static HANDLE WINAPI wc_setf(UINT f, HANDLE g) { (void)f; strcat(wc_log, "s"); if (wc_set) GlobalFree(wc_set); wc_set = g; return g; }
static char wc_field[64];
static void wc_body(void) { gy_field("F##w", wc_field, 64, 0, NULL); gy_textbox("T##w", &tb_doc, 120, 0); }
static int t_w_w3_clipboard(void) {
    gy__os_t keep = gy__os;
    int ok = 0, i;
    if (tb_cap < 300000) { free(tb_buf); tb_buf = (char *)malloc(300000); tb_cap = 300000; }
    memset(&tb_doc, 0, sizeof tb_doc); tb_doc.buf = tb_buf; tb_doc.cap = 300000; gy_textdoc_set(&tb_doc, "a\nb\nc");
    strcpy(wc_field, "hello");
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w3_clipboard", .w = 420, .h = 260 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    gy__os.clip_open = wc_open; gy__os.clip_close = wc_close; gy__os.clip_empty = wc_empty; gy__os.clip_get = wc_get; gy__os.clip_set = wc_setf;
    wc_set = wc_give = NULL; wi_body = wc_body;
    if (!wi_frames(2)) goto out;
    wi_key(VK_TAB); if (!wi_frames(2)) goto out; wi_key(VK_TAB); if (!wi_frames(2)) goto out;
    CHECK_G(gy__c.focus == gy__id("T##w"), "Tab did not reach the text box");
    wc_log[0] = 0;
    if (!wi_ctrl('A') || !wi_ctrl('C')) goto out;
    CHECK_G(!strcmp(wc_log, "oesc"), "the copy's calls were \"%s\", want open, empty, set, close", wc_log);
    CHECK_G(gy__c.clip_alloc_bytes == (7 + 1) * 2, "GlobalAlloc asked for %d bytes, want 16", gy__c.clip_alloc_bytes);
    {   const WCHAR *w = (const WCHAR *)GlobalLock(wc_set);
        CHECK_G(w && lstrlenW(w) == 7 && !memcmp(w, L"a\r\nb\r\nc", 14), "the clipboard holds the wrong text");
        GlobalUnlock(wc_set); }
    {   SIZE_T n = 200000; WCHAR *w;           /* a 200 KB clipboard: whole, CRLF made LF */
        wc_give = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * 2); w = (WCHAR *)GlobalLock(wc_give);
        for (i = 0; i < (int)n; i++) w[i] = (WCHAR)(i % 50 == 48 ? '\r' : i % 50 == 49 ? '\n' : 'a' + i % 26);
        w[n] = 0; GlobalUnlock(wc_give);
        wc_log[0] = 0;
        if (!wi_ctrl('A') || !wi_ctrl('V')) goto out;
        CHECK_G(tb_doc.len == 200000 - 4000 && !strchr(tb_buf, '\r'), "the 200 KB paste gave %d bytes", tb_doc.len);
        GlobalFree(wc_give); wc_give = NULL; }
    wi_key(VK_TAB); if (!wi_frames(2)) goto out;   /* from the text box, round to the field */
    CHECK_G(gy__c.focus == gy__id("F##w"), "Tab did not reach the field");
    if (!wi_ctrl('A') || !wi_ctrl('C')) goto out;
    {   const WCHAR *w = (const WCHAR *)GlobalLock(wc_set);
        CHECK_G(w && !lstrcmpW(w, L"hello") && gy__c.clip_alloc_bytes == 12, "a field's copy is not byte-equal to before");
        GlobalUnlock(wc_set); }
    gy_unfocus(); if (!wi_frames(2)) goto out;   /* no caret in the picture (the real clock blinks it) */
    LOG("copy: open, empty, set, close; 16 bytes asked; a\\r\\nb\\r\\nc; a 200 KB paste whole; a field's copy as before; the real clipboard never called; ");
    ok = 1;
out:
    gy_end();
    if (wc_set) { GlobalFree(wc_set); wc_set = NULL; }
    if (wc_give) { GlobalFree(wc_give); wc_give = NULL; }
    gy__os = keep;
    return ok;
}

/* --- w_w3_repeat_idle: real time, real idle ---------------------------------------------------- */
static int wr_fires;
static gy__ir wr_r;
static void wr_body(void) { wr_fires += gy_button_repeat("Repeat##w"); wr_r = gy__c.last; }
static int t_w_w3_repeat_idle(void) {
    gy__os_t keep = gy__os;
    gy_stats a, b;
    ULONGLONG t0;
    int ok = 0, want = 1 + 1 + (1000 - 250) / (int)(1000.0f / 30.0f), ran = 0;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w3_repeat_idle", .w = 300, .h = 100 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    rp_prev = gy__os.spi; gy__os.spi = rp_spi;
    wi_body = wr_body;
    if (!wi_frames(2)) goto out;
    wr_fires = 0;
    PostMessageW(gy__c.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(w3_cx(wr_r), w3_cy(wr_r)));
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 1000) { if (!gy_frame()) goto out; wr_body(); }
    PostMessageW(gy__c.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(w3_cx(wr_r), w3_cy(wr_r)));
    if (!wi_frames(2)) goto out;
    CHECK_G(wr_fires >= want - 2 && wr_fires <= want + 2, "a 1 s hold fired %d times, want %d +- 2", wr_fires, want);
    gy_end();
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 10000) {    /* 10 s, no input: nothing runs */
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); wr_body(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    gy__os = keep;
    if (ran || a.frames != b.frames) { LOG("10 s at rest: %d loop frames, %d frames; ", ran, b.frames - a.frames); return 0; }
    LOG("%d fires in a 1 s hold (want %d +- 2), then 10 s: 0 frames; ", wr_fires, want);
    return 1;
out:
    gy_end();
    gy__os = keep;
    return ok;
}

#ifndef GUICY_NO_OVERLAY
/* --- w3_modal (w3.md 703, built by W5 core): under a modal nothing W3 has acts --------------------- */
static int wm_open;
static char wm_edit[64];
static void wm_ui(void) {
    w3_body();
    if (wm_open) { wm_open = 0; gy_modal_open("w3m"); }
    if (gy_modal_begin("w3m", "Over W3", 300, 0)) { gy_edit("Here##wm", wm_edit, sizeof wm_edit); gy_modal_end(); }
}
#define WM_VALUES ((size_t)((char *)&W.doc - (char *)&W))   /* every value of the scene (ints, floats, the texts) */
static int t_w3_modal(void) {
    static unsigned char before[sizeof W];
    int k, n0, fires;
    uint32_t fid;
    if (!w3_open_at(1)) return 0;
    W3RUN(wm_ui); wm_edit[0] = 0; frames(w3_run, 2);
    w3_click(W.r[R_F1].x + W.r[R_F1].w - 10, w3_cy(W.r[R_F1]));   /* a field focused before the open */
    fid = gy__c.focus;
    CHECK(fid != 0, "the Name field did not take the keys");
    wm_open = 1; w3_run(); w3_run();
    CHECK(gy__c.focus != fid && gy__c.nmodal == 1, "after the open the field still has the keys (focus %x)", gy__c.focus);
    memcpy(before, &W, WM_VALUES);
    gy_input_char('q'); gy_input_char('z'); w3_run(); w3_run();
    CHECK(!strcmp(wm_edit, "qz") && !memcmp(before, &W, WM_VALUES), "typed text went to \"%s\" in the modal; the scene changed %d", wm_edit, memcmp(before, &W, WM_VALUES) != 0);
    for (k = 0; k < R_N; k++) {                /* clicks, right-clicks, drags and the wheel on every W3 widget */
        gy__ir r = W.r[k];
        w3_click(w3_cx(r), w3_cy(r));
        w3_rclick(w3_cx(r), w3_cy(r));
        gy_input_mouse(r.x + 2, w3_cy(r)); w3_run(); gy_input_button(0, 1); w3_run();
        gy_input_mouse(r.x + r.w - 2, w3_cy(r) - 20); w3_run(); gy_input_button(0, 0); w3_run();
        gy_input_mouse(w3_cx(r), w3_cy(r)); w3_run(); gy_input_wheel(1); w3_run(); gy_input_wheel(-2); w3_run();
        if (gy__c.popup_id) { LOG("widget %d opened a popup under the modal; ", k); return 0; }
    }
    {   static const int keys[] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_ENTER, GY_KEY_SPACE, GY_KEY_HOME, GY_KEY_END, GY_KEY_PGUP, GY_KEY_PGDN, GY_KEY_DELETE, GY_KEY_BACK };
        int i;
        for (i = 0; i < (int)(sizeof keys / sizeof keys[0]); i++) { w3_key(0, keys[i]); w3_key(GY_MOD_CTRL, keys[i]); w3_key(GY_MOD_SHIFT, keys[i]); }
        for (i = 0; i < 6; i++) w3_key(0, GY_KEY_TAB);
        gy__c.ime_commit = 1; gy_input_char(0x4E2D); w3_run(); w3_run();   /* an IME commit */
    }
    CHECK(!memcmp(before, &W, WM_VALUES), "a click, drag, key or the wheel changed the W3 scene under the modal");
    CHECK(gy__c.popup_id == 0 && gy__c.nmodal == 1, "a popup open (%x) or the modal closed (%d)", gy__c.popup_id, gy__c.nmodal);
    gy_modal_close(); frames(w3_run, 2);
    gy_input_mouse(w3_cx(W.r[R_REP]), w3_cy(W.r[R_REP])); w3_run();   /* a repeat held when the modal opens */
    gy_input_button(0, 1); w3_run();
    for (k = 0; k < 40; k++) { tick(20); w3_run(); }
    fires = W.rep;
    CHECK(fires > 1, "the repeat did not fire while held (%d)", fires);
    wm_open = 1; w3_run(); n0 = W.rep;
    for (k = 0; k < 40; k++) { tick(20); w3_run(); }
    CHECK(W.rep == n0, "the repeat fired %d more under the modal", W.rep - n0);
    gy_input_button(0, 0); w3_run();
    gy_modal_close(); gy_input_mouse(-100, -100); frames(w3_run, 2);
    LOG("the field let the keys go, the typing reached the modal; %d widgets clicked, dragged, wheeled, %d keys: nothing changed; the repeat stopped at the open; ", R_N, 12 * 3 + 6);
    return 1;
}
#endif

/* --- 0.8.1: a slider with a step leaves an app's value off its grid alone (it reported a change every frame) */
static float w3_sn_v; static int w3_sn_ch; static gy_rect w3_sn_r;
static void w3_sn_scene(void) { gy_begin(); w3_sn_ch += gy_slider_ex("snap", &w3_sn_v, 0, 1, 0.05f, "%.3f", 0); w3_sn_r = gy_last_rect(); gy_end(); }
static int t_w3_slider_grid(void) {
    gy_rect r;
    if (!open_at(320, 80)) return 0;
    w3_sn_v = 0.337f; w3_sn_ch = 0;
    gy_input_mouse(-100, -100); frames(w3_sn_scene, 4);
    CHECK(w3_sn_v == 0.337f && w3_sn_ch == 0, "untouched: value %f, %d changes reported (want 0.337, 0)", (double)w3_sn_v, w3_sn_ch);
    r = w3_sn_r;
    gy_input_mouse((int)(r.x + r.w - 4), (int)(r.y + r.h / 2)); w3_sn_scene();
    gy_input_button(0, 1); w3_sn_scene(); gy_input_button(0, 0); frames(w3_sn_scene, 2);
    CHECK(w3_sn_ch >= 1 && w3_sn_v * 20 - (float)(int)(w3_sn_v * 20 + 0.5f) < 1e-4f && w3_sn_v * 20 - (float)(int)(w3_sn_v * 20 + 0.5f) > -1e-4f,
          "a click: value %f (want a multiple of 0.05), %d changes", (double)w3_sn_v, w3_sn_ch);
    LOG("an off-grid value stays with no change; a click snaps it to the step");
    return 1;
}
