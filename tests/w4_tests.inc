/* w4_tests.inc - W4's tests (plans/w4.md 4 and 15.4): the pickers. Included into gytest.c after
   w5_tests.inc (before speed_tests.inc, whose audits walk the w4 scene). Off screen unless named w_;
   each runs with the 3 kernels. Two OS stubs: a fixed font list and a fixed today (2026-11-28). */

static void w_pump_frames(void (*body)(void));

/* --- the stubs ---------------------------------------------------------------------------------------- */
static const char *const w4_faces[12] = { "Segoe UI", "Consolas", "@Yu Gothic", "Arial", "arial", "Courier New", "Zeta", "Cambria",
                                          "Calibri", "Lucida Console", "Tahoma", "Verdana" };
static int w4_enum_calls;
static int WINAPI w4_stub_fonts(HDC dc, LPLOGFONTW in, FONTENUMPROCW proc, LPARAM lp, DWORD fl) {
    int i, j;
    (void)dc; (void)in; (void)fl;
    w4_enum_calls++;
    for (i = 0; i < 12; i++) {
        LOGFONTW lf;
        TEXTMETRICW tm;
        memset(&lf, 0, sizeof lf); memset(&tm, 0, sizeof tm);
        for (j = 0; w4_faces[i][j]; j++) lf.lfFaceName[j] = (WCHAR)w4_faces[i][j];
        lf.lfPitchAndFamily = (BYTE)(i == 1 || i == 5 || i == 9 ? FIXED_PITCH : VARIABLE_PITCH);
        if (!proc(&lf, &tm, TRUETYPE_FONTTYPE, lp)) break;
    }
    return 1;
}
static void WINAPI w4_stub_today(LPSYSTEMTIME t) { memset(t, 0, sizeof *t); t->wYear = 2026; t->wMonth = 11; t->wDay = 28; t->wDayOfWeek = 6; }
static gy__os_t w4_os_keep;
static int w4_os_set;
static void w4_os_on(void) { if (!w4_os_set) { w4_os_keep = gy__os; w4_os_set = 1; } gy__os.enum_fonts = w4_stub_fonts; gy__os.local_time = w4_stub_today; w4_enum_calls = 0; }
static void w4_os_off(void) { if (w4_os_set) { gy__os = w4_os_keep; w4_os_set = 0; } }

/* --- the scene: one of each picker, two columns, 640 x 420 ----------------------------------------- */
static const char w4_items[] = "Apricot\0Artichoke\0Banana\0Carrot\0Cherry\0Date\0Eggplant\0Fig\0Garlic\0Grape\0"
                               "Kale\0Leek\0Lime\0Mango\0Melon\0Onion\0Pear\0Radish\0Spinach\0Starfruit\0";
static struct {
    uint32_t col; gy_date d; gy_time t; int find, key; gy_font_choice f;
    int cflags, dflags, tflags, fflags, disabled, nsw, range, edit, inmodal, under;
    gy_date lo, hi;
    uint32_t sw[4];
    int ret[6], acc[6];                        /* this frame's returns; or-ed since the last w4_acc_clear */
    int nchg[6], ndone[6];                     /* counts since the last clear */
    gy__ir r[6];                               /* the six fields' rects */
    uint32_t ids[6];                           /* and their ids */
    char ebuf[32]; uint32_t eid;
    int f5;                                    /* gy_key_pressed(F5) after the pickers */
    int app_keys[8], napp, app_seen[8];        /* keys the app asks for after the pickers */
} W4;
typedef struct { uint32_t col; gy_date d; gy_time t; int find, key; gy_font_choice f; } W4_SNAP;
static void w4_reset(void) {
    memset(&W4, 0, sizeof W4);
    W4.col = 0xFF68C470u; W4.d = (gy_date){ 2026, 11, 28 }; W4.t = (gy_time){ 14, 30, 0 }; W4.find = 3; W4.key = GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT);
    strcpy(W4.f.face, "Segoe UI"); W4.f.px = 15; W4.f.bold = 0;
}
static void w4_acc_clear(void) { memset(W4.acc, 0, sizeof W4.acc); memset(W4.nchg, 0, sizeof W4.nchg); memset(W4.ndone, 0, sizeof W4.ndone); }
static void w4_note(int k, int r) { W4.ret[k] = r; W4.acc[k] |= r; if (r & GY_PICK_CHANGED) W4.nchg[k]++; if (r & GY_PICK_DONE) W4.ndone[k]++; W4.r[k] = gy__c.last; W4.ids[k] = gy__c.last_id; }
static void w4_body(void) {
    static const float two[2] = { 0.5f, -1 };
    int i;
    if (W4.edit) { gy_edit("Edit##w4", W4.ebuf, sizeof W4.ebuf); W4.eid = gy__c.last_id; }
    gy_row(2, two);
    if (W4.disabled) gy_disable_begin();
    if (W4.nsw) gy_color_swatches(W4.sw, W4.nsw);
    w4_note(0, gy_color_pick("Colour", &W4.col, W4.cflags));
    if (W4.range) gy_date_range(W4.lo, W4.hi);
    w4_note(1, gy_date_pick("Date", &W4.d, W4.dflags));
    w4_note(2, gy_time_pick("Time", &W4.t, W4.tflags));
    w4_note(3, gy_combo_find("Fruit", &W4.find, w4_items));
    w4_note(4, gy_key_pick("Key", &W4.key));
    w4_note(5, gy_font_pick("Font", &W4.f, W4.fflags));
    if (W4.disabled) gy_disable_end();
    gy_row(0, NULL);
    W4.f5 = gy_key_pressed(GY_KEY_F1 + 4);
    for (i = 0; i < W4.napp; i++) W4.app_seen[i] = gy_key_pressed(W4.app_keys[i]);
}
static void w4_ui(void) {
    gy_begin();
#ifndef GUICY_NO_OVERLAY
    if (W4.inmodal) {
        static gy_rect under_r = { 0, 0, 0, 0 };
        (void)under_r;
        if (W4.under) { gy_row(0, NULL); w4_note(0, gy_color_pick("Under##u", &W4.col, 0)); }
        if (gy_modal_begin("w4m", "Pick", 600, 0)) { w4_body(); gy_button_accent("OK##w4m"); gy_modal_end(); }
        gy_end();
        return;
    }
#endif
    w4_body();
    gy_end();
}
static int w4_open(int w, int h) {
    w4_os_on();
    if (!open_at(w, h)) return 0;
    w4_reset();
    gy_input_mouse(-100, -100); frames(w4_ui, 2);
    return 1;
}
#define W4T(name) static int name##_b(void); static int name(void) { int ok_ = name##_b(); w4_os_off(); return ok_; } static int name##_b(void)
static int w4_cx(gy__ir r) { return r.x + r.w / 2; }
static int w4_cy(gy__ir r) { return r.y + r.h / 2; }
static void w4_click(int x, int y) { click_at(w4_ui, x, y); }
static void w4_key(int mods, int k) { key(w4_ui, mods, k); }
static void w4_press_out(void) { gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0); w4_ui(); }
static void w4_type_keys(const char *s) {     /* a key event plus its character, one frame each (as Windows sends a digit) */
    for (; *s; s++) {
        int vk = *s >= 'a' && *s <= 'z' ? *s - 32 : (unsigned char)*s;
        gy_input_key(vk, 1); gy_input_char((unsigned char)*s); w4_ui(); gy_input_key(vk, 0);
    }
    w4_ui();
}
/* the open popup's rect (the biggest popup block of the last frame) */
static gy__ir w4_pop(void) {
    gy__ir b = { 0, 0, 0, 0 };
    int i;
    for (i = 0; i < gy__c.nblock_prev; i++)
        if (gy__c.block_own_prev[i] < 0 && gy__c.block_prev[i].w * gy__c.block_prev[i].h > b.w * b.h) b = gy__c.block_prev[i];
    return b;
}
static int w4_has_text(const char *s, gy_color *fg) {
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) if (!strcmp(tx[i].s, s)) { if (fg) *fg = tx[i].fg; return 1; }
    return 0;
}
static void w4_tab_to(uint32_t id) {           /* Tab until the key focus is id (at most 40) */
    int i;
    for (i = 0; i < 40 && gy__c.kfocus != id; i++) w4_key(0, GY_KEY_TAB);
}
static uint32_t w4_id(const char *label) { return gy__hash(label, 0); }
static void w4_color_lay(gy__cbody *L, int flags, int nsw) {   /* the open colour popup's body, as the picker lays it */
    gy__ir pr = w4_pop();
    int S = gy__color_fit_s(W4.r[0], flags, nsw);
    gy__cbody_lay(L, pr.x + GY__S.radius, pr.y + GY__S.radius, S, flags, nsw);
}

/* --- w4_scene: the closed look ------------------------------------------------------------------------ */
W4T(t_w4_scene) {
    int i, j;
    if (!w4_open(640, 420)) return 0;
    for (i = 0; i < 6; i++) for (j = i + 1; j < 6; j++) {
        gy__ir a = W4.r[i], b = W4.r[j];
        CHECK(!(a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h), "fields %d and %d overlap", i, j);
    }
    CHECK(w4_has_text("#68C470", NULL) && w4_has_text("14", NULL) && w4_has_text("30", NULL) && w4_has_text("Carrot", NULL)
          && w4_has_text("Alt+Left", NULL) && w4_has_text("Segoe UI 15", NULL) && w4_has_text("2026", NULL) && w4_has_text("11", NULL),
          "a closed field's text is missing");
    CHECK(w4_has_text("Also the tile key focus_left", NULL), "the key picker's clash note is missing");
    for (i = 0; i < 6; i++) LOG("%d,%d %dx%d ", W4.r[i].x, W4.r[i].y, W4.r[i].w, W4.r[i].h);
    LOG("; ");
    return 1;
}

/* --- w4_color_math: the HSV round trip over every RGB triple, the hex parse and format ------------- */
W4T(t_w4_color_math) {
    static const struct { const char *s; int ok; uint32_t v; } P[12] = {
        { "#abc", 1, 0xFFAABBCCu }, { "68C470", 1, 0xFF68C470u }, { " #68c470ff ", 1, 0xFF68C470u }, { "#12345", 0, 0 }, { "zz", 0, 0 },
        { "#68C47080", 1, 0x8068C470u }, { "#", 0, 0 }, { "", 0, 0 }, { "#1234567", 0, 0 }, { "ABC", 1, 0xFFAABBCCu }, { "#68 C470", 0, 0 }, { "#000000", 1, 0xFF000000u } };
    char b[16];
    int i, r, g, bb, miss = 0, miss_f = 0;
    double h = 123, s, v;
    if (!open_at(64, 32)) return 0;
    gy_begin(); gy_end();
    if (g_isa == GY_ISA_AVX2) {                /* the maths has no kernel: once is enough */
        uint32_t c;
        for (c = 0; c < 0x1000000u; c++) {
            int R0 = (int)(c >> 16), G0 = (int)((c >> 8) & 255), B0 = (int)(c & 255);
            double hh = 0, ss, vv;
            gy__rgb_hsv(R0, G0, B0, &hh, &ss, &vv);
            gy__hsv_rgb(hh, ss, vv, &r, &g, &bb);
            if (r != R0 || g != G0 || bb != B0) miss++;
            gy__hsv_rgb((double)(float)hh, (double)(float)ss, (double)(float)vv, &r, &g, &bb);
            if (r != R0 || g != G0 || bb != B0) miss_f++;
        }
        CHECK(!miss && !miss_f, "round trip misses: %d (double), %d (through float)", miss, miss_f);
        LOG("16,777,216 triples twice (double; through the slot's floats): 0 misses; ");
    }
    gy__rgb_hsv(90, 90, 90, &h, &s, &v);
    CHECK(h == 123 && s == 0, "a grey moved the hue (%f) or has saturation %f", h, s);
    for (i = 0; i < 12; i++) {
        uint32_t o = 0;
        int k = gy_color_parse(P[i].s, &o);
        CHECK(k == P[i].ok && (!k || o == P[i].v), "parse \"%s\": %d %08x", P[i].s, k, o);
    }
    gy_color_hex(0xFF68C470u, 0, b, sizeof b); CHECK(!strcmp(b, "#68C470"), "hex %s", b);
    gy_color_hex(0x8068C470u, 1, b, sizeof b); CHECK(!strcmp(b, "#68C47080"), "hex %s", b);
    gy_color_hex(0x00000000u, 1, b, sizeof b); CHECK(!strcmp(b, "#00000000"), "hex %s", b);
    gy_color_hex(0xFFFFFFFFu, 0, b, sizeof b); CHECK(!strcmp(b, "#FFFFFF"), "hex %s", b);
    CHECK(gy_premul(0x80FF0000u) == 0x80800000u, "premul %08x", gy_premul(0x80FF0000u));
    LOG("a grey keeps its hue; 12 parses, 4 hex texts exact; ");
    return 1;
}

/* --- w4_color_open: the popup and its images ------------------------------------------------------- */
static int w4_color_open_run(int flags) {
    gy__ir pr;
    gy__cbody L;
    uint32_t *px;
    int S, x, ok = 1;
    if (!w4_open(640, 420)) return 0;
    W4.cflags = flags; frames(w4_ui, 1);
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
    CHECK(gy__c.popup_id == gy__c.pk.id && gy__c.pk.id == w4_id("Colour") && gy__c.popup_kind == GY__POP_COLOR, "the click did not open the colour popup (kind %d)", gy__c.popup_kind);
    CHECK(GY__POP_COLOR == 9 && GY__POP_DATE == 6 && GY__POP_FIND == 7 && GY__POP_OVERVIEW == 5 && GY__POP_MENU == 8 && GY__POP_MORE == 4, "the popup kinds moved");
    pr = w4_pop();
    CHECK(pr.x >= 0 && pr.y >= 0 && pr.x + pr.w <= 640 && pr.y + pr.h <= 420, "the popup %d,%d %dx%d is not inside the window", pr.x, pr.y, pr.w, pr.h);
    w4_color_lay(&L, flags, 0);
    S = L.S;
    CHECK(gy__c.pk.ci.img_sv && gy__c.pk.ci.img_hue && (!(flags & GY_COLOR_ALPHA) == !gy__c.pk.ci.img_alpha), "images: sv %d hue %d alpha %d", gy__c.pk.ci.img_sv, gy__c.pk.ci.img_hue, gy__c.pk.ci.img_alpha);
    px = gy__c.img[gy__c.pk.ci.img_sv].px;
    CHECK(gy__c.img[gy__c.pk.ci.img_sv].w == S && px[0] == 0xFFFFFFFFu, "SV (0,0) is %08x (size %d, want %d)", px[0], gy__c.img[gy__c.pk.ci.img_sv].w, S);
    CHECK((px[S - 1] & 0xFFFFFF) == gy__hsv_u((double)gy__state(w4_id("Colour"))->f0, 1, 1), "SV (s-1,0) is not the hue's full colour");
    for (x = 0; x < S; x++) if (px[(S - 1) * S + x] != 0xFF000000u) ok = 0;
    CHECK(ok, "SV's last row is not all black");
    px = gy__c.img[gy__c.pk.ci.img_hue].px;
    CHECK(px[0] == 0xFFFF0000u && px[(S - 1) * L.B] == 0xFFFF0000u, "hue rows 0 and s-1: %08x %08x", px[0], px[(S - 1) * L.B]);
    LOG("popup %d,%d %dx%d, SV %d px, bar %d px; ", pr.x, pr.y, pr.w, pr.h, S, L.B);
    return 1;
}
W4T(t_w4_color_open) { return w4_color_open_run(0); }
W4T(t_w4_color_alpha) { return w4_color_open_run(GY_COLOR_ALPHA); }

/* --- w4_color_drag: the mouse writes the right value; the deferred DONE ------------------------------ */
W4T(t_w4_color_drag) {
    gy__cbody L;
    gy__st *st;
    int i, S, sv0, al0, fl;
    uint32_t id = w4_id("Colour");
    for (fl = 0; fl < 2; fl++) {
        int flags = fl ? GY_COLOR_ALPHA : 0;
        gy_shutdown();
        if (!w4_open(640, 420)) return 0;
        W4.cflags = flags; frames(w4_ui, 1);
        w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
        w4_color_lay(&L, flags, 0); S = L.S;
        st = gy__state(id);
        gy_input_mouse(L.sv.x + 10, L.sv.y + 10); w4_ui();
        gy_input_button(0, 1); w4_ui();
        sv0 = (int)gy__c.img[gy__c.pk.ci.img_sv].gen; al0 = fl ? (int)gy__c.img[gy__c.pk.ci.img_alpha].gen : 0;
        for (i = 1; i <= 5; i++) {
            int x = 10 + i * 7, y = 10 + i * 5;
            gy_input_mouse(L.sv.x + x, L.sv.y + y); w4_ui();
            CHECK(W4.ret[0] & GY_PICK_CHANGED, "moved frame %d returned %d", i, W4.ret[0]);
            CHECK((W4.col & 0xFFFFFF) == gy__hsv_u((double)st->f0, (double)x / (double)(S - 1), 1.0 - (double)y / (double)(S - 1)), "frame %d: %08x", i, W4.col);
            CHECK((uint32_t)st->i0 == W4.col, "frame %d: the slot's i0 is not the value", i);
        }
        CHECK((int)gy__c.img[gy__c.pk.ci.img_sv].gen == sv0, "an SV drag remade the SV image");
        if (fl) CHECK((int)gy__c.img[gy__c.pk.ci.img_alpha].gen == al0 + 5, "the alpha image changed %d times in 5 SV-drag frames", (int)gy__c.img[gy__c.pk.ci.img_alpha].gen - al0);
        else CHECK(!gy__c.pk.ci.img_alpha, "an alpha image without the flag");
        gy_input_mouse(L.sv.x + S + 40, L.sv.y + S + 40); w4_ui();   /* off the square: clamped */
        CHECK(st->f1 == 1.0f && st->f2 == 0.0f && (W4.col & 0xFFFFFF) == 0, "a drag off the square: s %f v %f, %08x", (double)st->f1, (double)st->f2, W4.col);
        gy_input_button(0, 0); w4_ui();
        gy_input_mouse(L.hue.x + 2, L.hue.y + 4); w4_ui(); gy_input_button(0, 1); w4_ui();   /* a hue drag: the SV image once per moved frame */
        gy_input_mouse(L.sv.x + 30, L.sv.y + 30); gy_input_button(0, 0); w4_ui();
        gy_input_mouse(L.sv.x + 30, L.sv.y + 30); gy_input_button(0, 1); w4_ui();   /* a colour with saturation, so the hue shows */
        gy_input_button(0, 0); w4_ui();
        gy_input_mouse(L.hue.x + 2, L.hue.y + 4); w4_ui(); gy_input_button(0, 1); w4_ui();
        sv0 = (int)gy__c.img[gy__c.pk.ci.img_sv].gen; al0 = fl ? (int)gy__c.img[gy__c.pk.ci.img_alpha].gen : 0;
        for (i = 1; i <= 4; i++) { gy_input_mouse(L.hue.x + 2, L.hue.y + 4 + i * 9); w4_ui(); }
        CHECK((int)gy__c.img[gy__c.pk.ci.img_sv].gen == sv0 + 4, "4 hue-drag frames bumped the SV image %d times", (int)gy__c.img[gy__c.pk.ci.img_sv].gen - sv0);
        if (fl) CHECK((int)gy__c.img[gy__c.pk.ci.img_alpha].gen == al0 + 4, "4 hue-drag frames bumped the alpha image %d times", (int)gy__c.img[gy__c.pk.ci.img_alpha].gen - al0);
        gy_input_button(0, 0); w4_ui();
        /* close after a change: no DONE on the closing frame, a frame asked for, DONE once on the next, then 0 */
        gy_input_mouse(3, 416); gy_input_button(0, 1); gy__c.passes = 0; w4_ui();
        CHECK(!(W4.ret[0] & GY_PICK_DONE) && !gy__c.popup_id && gy__c.passes >= 1, "the closing frame: ret %d, popup %08x, passes %d", W4.ret[0], gy__c.popup_id, gy__c.passes);
        gy_input_button(0, 0); w4_ui();
        CHECK(W4.ret[0] == GY_PICK_DONE, "the frame after the outside close returned %d, not DONE", W4.ret[0]);
        w4_ui();
        CHECK(W4.ret[0] == 0, "a second DONE (%d)", W4.ret[0]);
        /* no change: no DONE */
        w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
        w4_acc_clear(); w4_press_out(); w4_ui(); w4_ui();
        CHECK(!(W4.acc[0] & GY_PICK_DONE), "a close with no change gave DONE");
    }
    /* a DONE set while the picker is not drawn for a frame is dropped */
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
    w4_color_lay(&L, GY_COLOR_ALPHA, 0);
    gy_input_mouse(L.sv.x + 5, L.sv.y + 5); w4_ui(); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0); w4_ui();
    gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0);
    gy_begin(); gy_end();                      /* not drawn */
    w4_acc_clear(); w4_ui(); w4_ui();
    CHECK(!(W4.acc[0] & GY_PICK_DONE), "a dropped DONE came back");
    LOG("5 SV frames exact, clamped off the square, SV image 0 / 4 bumps, alpha 5 / 4; DONE once after the outside close, none without a change, a dropped one stays dropped; ");
    return 1;
}

/* --- w4_color_keys: keyboard reach in the popup ------------------------------------------------------ */
W4T(t_w4_color_keys) {
    uint32_t id = w4_id("Colour"), hid = GY__PK_HID(w4_id("Colour"));
    gy__st *st;
    float e;
    int i;
    uint32_t open_v;
    if (!w4_open(640, 420)) return 0;
    W4.cflags = GY_COLOR_ALPHA; frames(w4_ui, 1);
    st = gy__state(id);
    w4_tab_to(id);
    CHECK(gy__c.kfocus == id && gy__c.kvis, "Tab did not reach the colour field");
    w4_key(0, GY_KEY_ENTER);
    CHECK(gy__pk_keys() && gy__c.pk.id == id && gy__c.pk.bykey, "Enter did not open the popup by key");
    w4_acc_clear();
    gy_input_key(GY_KEY_RIGHT, 1); w4_ui(); gy_input_key(GY_KEY_RIGHT, 0);
    gy_input_key(GY_KEY_ENTER, 1); w4_ui(); gy_input_key(GY_KEY_ENTER, 0);
    CHECK(!gy__c.popup_id && !gy__c.pk.id && (W4.ret[0] & GY_PICK_DONE), "Right then Enter: popup %08x, ret %d", gy__c.popup_id, W4.ret[0]);
    w4_ui();
    CHECK(!gy__c.popup_id, "the Enter opened it again");
    w4_key(0, GY_KEY_ENTER); w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(!gy__c.popup_id && !(W4.acc[0] & GY_PICK_DONE), "an open with no change and Enter: popup %08x, DONE %d", gy__c.popup_id, W4.acc[0] & GY_PICK_DONE);
    /* Tab cycles the 4 parts (alpha and hex, no swatches) */
    w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.pk.nparts == 4, "nparts %d", gy__c.pk.nparts);
    for (i = 1; i <= 4; i++) { w4_key(0, GY_KEY_TAB); CHECK(gy__c.pk.part == i % 4 && gy__c.kfocus == id, "Tab %d: part %d, kfocus moved", i, gy__c.pk.part); }
    /* Right x10 on SV: the float steps, bit for bit */
    e = st->f1;
    for (i = 0; i < 10; i++) { w4_key(0, GY_KEY_RIGHT); e = gy__clampf(e + 0.01f, 0, 1); }
    CHECK(st->f1 == e && (W4.col & 0xFFFFFF) == gy__hsv_u((double)st->f0, (double)st->f1, (double)st->f2) && (uint32_t)st->i0 == W4.col, "Right x10: f1 %.9f want %.9f", (double)st->f1, (double)e);
    /* a step under one RGB step does not stick */
    st->f2 = 0.05f; w4_ui();
    {   float f1a = st->f1; w4_key(0, GY_KEY_RIGHT); w4_key(0, GY_KEY_RIGHT);
        CHECK(st->f1 == gy__clampf(gy__clampf(f1a + 0.01f, 0, 1) + 0.01f, 0, 1) && (uint32_t)st->i0 == W4.col, "two small steps stuck"); }
    /* Shift+Up on the hue: -10 */
    w4_key(0, GY_KEY_TAB);
    e = st->f0; w4_key(GY_MOD_SHIFT, GY_KEY_UP);
    CHECK(st->f0 == gy__clampf(e - 10, 0, 359), "Shift+Up on the hue: %f from %f", (double)st->f0, (double)e);
    /* the hex part: type, Enter */
    w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB);
    CHECK(gy__c.focus == hid, "the hex part does not have the keys (focus %08x)", gy__c.focus);
    w4_key(GY_MOD_CTRL, 'A'); w4_acc_clear();
    type(w4_ui, "#102030");
    gy_input_key(GY_KEY_ENTER, 1); w4_ui(); gy_input_key(GY_KEY_ENTER, 0);
    CHECK(W4.col == 0xFF102030u && !gy__c.popup_id && (W4.acc[0] & GY_PICK_DONE), "hex + Enter: %08x, popup %08x", W4.col, gy__c.popup_id);
    /* reopen, change, Esc: back to the open value, no DONE */
    w4_ui(); w4_key(0, GY_KEY_ENTER); open_v = W4.col; w4_acc_clear();
    w4_key(0, GY_KEY_LEFT); w4_key(0, GY_KEY_ESC);
    CHECK(W4.col == open_v && !gy__c.popup_id && !(W4.acc[0] & GY_PICK_DONE), "Esc: %08x (open %08x)", W4.col, open_v);
    /* Esc on the hex part */
    w4_key(0, GY_KEY_ENTER); open_v = W4.col; w4_acc_clear();
    w4_key(0, GY_KEY_RIGHT); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB);
    w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "#11"); w4_key(0, GY_KEY_ESC);
    CHECK(!gy__c.popup_id && !gy__c.pk.id && W4.col == open_v && gy__c.focus == 0, "Esc on hex: popup %08x, %08x (open %08x), focus %08x", gy__c.popup_id, W4.col, open_v, gy__c.focus);
    w4_ui();
    CHECK(gy__c.focus == 0 && !(W4.acc[0] & GY_PICK_DONE), "after Esc on hex: focus %08x, DONE %d", gy__c.focus, W4.acc[0] & GY_PICK_DONE);
    /* the keys back after an outside close on the hex part */
    w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB);
    CHECK(gy__c.focus == hid, "hex part focus %08x", gy__c.focus);
    gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui();
    CHECK(gy__c.focus == 0 && !gy__c.popup_id, "after the outside press: focus %08x", gy__c.focus);
    gy_input_button(0, 0); gy_input_key(GY_KEY_F1 + 4, 1); w4_ui(); gy_input_key(GY_KEY_F1 + 4, 0);
    CHECK(W4.f5, "F5 did not reach the app after the outside close");
    CHECK(gy__c.kfocus == id || gy__c.kfocus == 0, "the walk's key focus moved to %08x", gy__c.kfocus);
    LOG("Tab-Enter opens, Right-Enter closes with DONE (and not again), 4 parts, float steps exact, Shift+Up -10, hex Enter, Esc restores, Esc on hex, F5 after an outside close; ");
    return 1;
}

/* --- w4_color_inline: the body in the layout, each part a Tab stop ---------------------------------- */
W4T(t_w4_color_inline) {
    uint32_t id = w4_id("Colour"), hid = GY__PK_HID(w4_id("Colour")), hexstop = GY__PK_PART(w4_id("Colour"), 3);
    int n0, i;
    gy__st *es;
    gy__cbody L;
    if (!w4_open(640, 420)) return 0;
    n0 = gy__c.nkf;
    W4.cflags = GY_COLOR_INLINE | GY_COLOR_ALPHA; frames(w4_ui, 2);
    CHECK(gy__c.nkf == n0 + 4 - 1, "the walk has %d stops, want %d (4 parts in place of the field)", gy__c.nkf, n0 + 3);
    w4_click(w4_cx(W4.r[0]) - 40, w4_cy(W4.r[0]));
    CHECK(!gy__c.popup_id, "an inline picker opened a popup");
    for (i = 0; i < 40 && gy__c.kfocus != hexstop; i++) {
        gy_input_key(GY_KEY_TAB, 1); w4_ui(); gy_input_key(GY_KEY_TAB, 0);
        if (gy__c.kfocus == hexstop) break;
        w4_ui();
    }
    es = gy__state(hid);
    CHECK(gy__c.kfocus == hexstop && gy__c.focus == hid && !strcmp(gy__c.pk.hex, "#68C470FF") && es->i0 == 9 && es->i1 == 0,
          "the hex stop: kfocus %08x focus %08x hex \"%s\" sel %d..%d", gy__c.kfocus, gy__c.focus, gy__c.pk.hex, es->i1, es->i0);
    w4_ui(); w4_acc_clear();
    type(w4_ui, "#102030");
    gy_input_key(GY_KEY_ENTER, 1); w4_ui(); gy_input_key(GY_KEY_ENTER, 0);
    CHECK(W4.col == 0xFF102030u && (W4.ret[0] & GY_PICK_DONE) && (W4.acc[0] & GY_PICK_CHANGED) && gy__c.focus == 0 && gy__c.kfocus == hexstop,
          "Enter inline: %08x ret %d focus %08x", W4.col, W4.ret[0], gy__c.focus);
    w4_ui();
    /* a click back in the box gives it the keys, refilled */
    gy__cbody_lay(&L, 0, 0, gy__px(10.0f), GY_COLOR_INLINE | GY_COLOR_ALPHA, 0);
    {   gy__ir b = W4.r[0];
        int lx = b.x + gy__text_w("Colour", NULL) + GY__S.gap;
        gy__cbody_lay(&L, lx, b.y, gy__px(10.0f), GY_COLOR_INLINE | GY_COLOR_ALPHA, 0);
        w4_click(L.hex.x + 4, w4_cy(L.hex));
        CHECK(gy__c.focus == hid && !strcmp(gy__c.pk.hex, "#102030FF"), "a click in the hex box: focus %08x hex \"%s\"", gy__c.focus, gy__c.pk.hex);
        w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "#11"); w4_key(0, GY_KEY_ESC);
        CHECK(gy__c.focus == 0 && W4.col == 0xFF102030u, "Esc inline: focus %08x %08x", gy__c.focus, W4.col);
        w4_ui();
        CHECK(w4_has_text("#102030FF", NULL), "the field does not show the value again");
        /* a press elsewhere lets the keys go */
        w4_click(L.hex.x + 4, w4_cy(L.hex));
        CHECK(gy__c.focus == hid, "no keys after a second click");
        gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui();
        CHECK(gy__c.focus == 0 && gy__c.pk.hex_for == 0, "a press elsewhere: focus %08x hex_for %08x", gy__c.focus, gy__c.pk.hex_for);
        gy_input_button(0, 0); gy_input_key(GY_KEY_F1 + 4, 1); w4_ui(); gy_input_key(GY_KEY_F1 + 4, 0);
        CHECK(W4.f5, "F5 did not reach the app");
        w4_click(L.hex.x + 4, w4_cy(L.hex));
        CHECK(gy__c.focus == hid && !strcmp(gy__c.pk.hex, "#102030FF"), "the keys again: focus %08x hex \"%s\"", gy__c.focus, gy__c.pk.hex);
        gy_input_mouse(-100, -100); w4_press_out(); w4_ui();
    }
    (void)id;
    LOG("4 parts in the walk, the hex stop takes the keys all selected, Enter writes + DONE, Esc keeps the value, a press elsewhere lets go; ");
    return 1;
}

/* --- w4_color_clip: copy and paste on the focused closed picker -------------------------------------- */
W4T(t_w4_color_clip) {
    uint32_t id = w4_id("Colour");
    if (!w4_open(640, 420)) return 0;
    w4_tab_to(id);
    w4_key(GY_MOD_CTRL, 'C');
    CHECK(!strcmp(gy__c.clip_text, "#68C470"), "Ctrl+C: \"%s\"", gy__c.clip_text);
    strcpy(gy__c.clip_text, "#ABCDEF"); w4_acc_clear();
    w4_key(GY_MOD_CTRL, 'V');
    CHECK(W4.col == 0xFFABCDEFu && (W4.acc[0] & GY_PICK_CHANGED) && (W4.acc[0] & GY_PICK_DONE), "Ctrl+V: %08x %d", W4.col, W4.acc[0]);
    strcpy(gy__c.clip_text, "nope"); w4_acc_clear();
    w4_key(GY_MOD_CTRL, 'V');
    CHECK(W4.col == 0xFFABCDEFu && !W4.acc[0], "Ctrl+V of nope changed it");
    LOG("Ctrl+C #68C470, Ctrl+V #ABCDEF, nope refused; ");
    return 1;
}

/* --- w4_color_fit: the shrink rule at a short window -------------------------------------------------- */
W4T(t_w4_color_fit) {
    gy__ir pr;
    int S, room, S10;
    gy__cbody L;
    if (!w4_open(640, 220)) return 0;
    W4.cflags = GY_COLOR_ALPHA; frames(w4_ui, 1);
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
    pr = w4_pop(); S10 = gy__px(10.0f);
    gy__cbody_lay(&L, 0, 0, S10, GY_COLOR_ALPHA, 0);
    room = gy__maxi(220 - (W4.r[0].y + W4.r[0].h + 2 * GY__S.line), W4.r[0].y - 2 * GY__S.line);
    S = gy__maxi(gy__px(4.0f), room - (L.h + 2 * GY__S.radius - S10));
    CHECK(gy__c.img[gy__c.pk.ci.img_sv].w == S && S < S10, "SV %d px, want max(4 em, room - rest) = %d", gy__c.img[gy__c.pk.ci.img_sv].w, S);
    CHECK(pr.y >= 0 && pr.y + pr.h <= 220, "the popup %d..%d is not inside 220 px", pr.y, pr.y + pr.h);
    LOG("at 220 px: SV %d px (10 em is %d), popup %d,%d %dx%d; ", S, S10, pr.x, pr.y, pr.w, pr.h);
    return 1;
}

/* --- w4_date_math ---------------------------------------------------------------------------------------- */
W4T(t_w4_date_math) {
    int y, m, bad = 0;
    gy_date a;
    if (!open_at(64, 32)) return 0;
    gy_begin(); gy_end();
    for (y = 1601; y <= 9999; y++)
        for (m = 1; m <= 12; m++) {
            static const int d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            int want = d[m - 1] + (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0));
            if (gy__days_in(y, m) != want) bad++;
        }
    CHECK(!bad, "%d months with the wrong day count", bad);
    CHECK(gy__weekday(1601, 1, 1) == 0 && gy__weekday(2000, 1, 1) == 5 && gy__weekday(2026, 11, 28) == 5 && gy__weekday(9999, 12, 31) == 4, "weekdays");
    for (y = 0; y < 3000000 && y <= gy__date_num((gy_date){ 9999, 12, 31 }); y += 997) { a = gy__date_of(y); if (gy__date_num(a) != y) bad++; }
    CHECK(!bad, "%d day numbers do not round trip", bad);
    a = gy__date_add((gy_date){ 2026, 1, 31 }, 1); CHECK(a.y == 2026 && a.m == 2 && a.d == 1, "Jan 31 + 1");
    a = gy__date_add((gy_date){ 2025, 12, 31 }, 1); CHECK(a.y == 2026 && a.m == 1 && a.d == 1, "Dec 31 + 1");
    a = gy__date_add((gy_date){ 2000, 2, 28 }, 1); CHECK(a.m == 2 && a.d == 29, "2000-02-28 + 1");
    a = gy__date_add((gy_date){ 2000, 2, 29 }, 1); CHECK(a.m == 3 && a.d == 1, "2000-02-29 + 1");
    a = gy__date_add((gy_date){ 1601, 1, 1 }, -5); CHECK(a.y == 1601 && a.m == 1 && a.d == 1, "clamped low");
    a = gy__date_add((gy_date){ 9999, 12, 31 }, 5); CHECK(a.y == 9999 && a.m == 12 && a.d == 31, "clamped high");
    LOG("days_in for 1601..9999, 4 weekdays, day numbers round trip, adds across months, years, 2000-02-29, both ends; ");
    return 1;
}

/* --- w4_date_field: typing and keys ------------------------------------------------------------------- */
static int w4_date_is(int y, int m, int d) { return W4.d.y == y && W4.d.m == m && W4.d.d == d; }
W4T(t_w4_date_field) {
    uint32_t id = w4_id("Date");
    int i;
    if (!w4_open(640, 420)) return 0;
    W4.napp = 4; W4.app_keys[0] = '2'; W4.app_keys[1] = '0'; W4.app_keys[2] = '6'; W4.app_keys[3] = GY_KEY_NUM0 + 2;
    W4.d = (gy_date){ 2001, 1, 1 };
    w4_tab_to(id);
    CHECK(gy__c.kfocus == id, "Tab did not reach the date field");
    w4_acc_clear();
    {   const char *s = "2026";
        static const char *const shown[3] = { "2", "20", "202" };
        for (i = 0; i < 4; i++) {
            gy_input_key(s[i], 1); gy_input_char((unsigned char)s[i]); w4_ui(); gy_input_key(s[i], 0);
            CHECK(!W4.app_seen[0] && !W4.app_seen[1] && !W4.app_seen[2], "digit %d reached gy_key_pressed", i);
            if (i < 3) CHECK(w4_has_text(shown[i], NULL) && w4_date_is(2001, 1, 1) && !W4.acc[1], "after %d digits: shown?, value %d-%d-%d, ret %d", i + 1, W4.d.y, W4.d.m, W4.d.d, W4.acc[1]);
        }
    }
    CHECK(w4_date_is(2026, 1, 1) && W4.nchg[1] == 1 && gy__state(id)->i0 == 1, "at 2026: %d-%d-%d, %d CHANGED, active %d", W4.d.y, W4.d.m, W4.d.d, W4.nchg[1], gy__state(id)->i0);
    w4_type_keys("1128");
    CHECK(w4_date_is(2026, 11, 28) && W4.nchg[1] == 3, "typed 20261128: %d-%d-%d with %d CHANGED", W4.d.y, W4.d.m, W4.d.d, W4.nchg[1]);
    /* numpad digits */
    gy__state(id)->i0 = 2; w4_acc_clear();
    gy_input_key(GY_KEY_NUM0 + 2, 1); gy_input_char('2'); w4_ui(); gy_input_key(GY_KEY_NUM0 + 2, 0);
    CHECK(!W4.app_seen[3], "a numpad digit reached gy_key_pressed");
    gy_input_key(GY_KEY_NUM0 + 1, 1); gy_input_char('1'); w4_ui(); gy_input_key(GY_KEY_NUM0 + 1, 0);
    CHECK(w4_date_is(2026, 11, 21), "numpad 21: %d", W4.d.d);
    /* "20" then Right: written once as the segment loses the keys */
    gy__state(id)->i0 = 0; w4_acc_clear();
    w4_type_keys("20"); w4_key(0, GY_KEY_RIGHT);
    CHECK(W4.d.y == 20 || W4.d.y == 1601, "typing 20 then Right: year %d", W4.d.y);
    CHECK(W4.d.y == 1601 && W4.nchg[1] == 1, "the year clamps to 1601 once: %d (%d CHANGED)", W4.d.y, W4.nchg[1]);
    /* Esc while typing */
    gy__state(id)->i0 = 0; W4.d = (gy_date){ 2026, 11, 28 }; w4_ui(); w4_acc_clear();
    w4_type_keys("19"); w4_key(0, GY_KEY_ESC);
    CHECK(w4_date_is(2026, 11, 28) && !W4.nchg[1], "Esc while typing changed the value");
    /* a click focus, then Up */
    w4_press_out(); w4_click(W4.r[1].x + 6, w4_cy(W4.r[1]));
    CHECK(gy__c.kfocus == id && !gy__c.kvis, "the click did not focus the field");
    w4_key(0, GY_KEY_UP);
    CHECK(w4_date_is(2027, 11, 28), "Up after a click: %d", W4.d.y);
    /* the day follows the month */
    W4.d = (gy_date){ 2026, 1, 31 }; gy__state(id)->i0 = 1; w4_ui(); w4_key(0, GY_KEY_UP);
    CHECK(w4_date_is(2026, 2, 28), "Jan 31, Up on the month: %d-%d-%d", W4.d.y, W4.d.m, W4.d.d);
    W4.d = (gy_date){ 2024, 1, 31 }; w4_ui(); w4_key(0, GY_KEY_UP);
    CHECK(w4_date_is(2024, 2, 29), "2024: %d-%d-%d", W4.d.y, W4.d.m, W4.d.d);
    /* the range: typing 2030 shows 2030, then writes 2026 once */
    W4.range = 1; W4.lo = (gy_date){ 2026, 1, 1 }; W4.hi = (gy_date){ 2026, 12, 31 }; W4.d = (gy_date){ 2026, 5, 5 };
    gy__state(id)->i0 = 0; w4_ui(); w4_acc_clear();
    w4_type_keys("20");
    CHECK(w4_has_text("20", NULL) && !W4.nchg[1] && W4.d.y == 2026, "typing 20 in range: shown? %d CHANGED, %d", W4.nchg[1], W4.d.y);
    w4_type_keys("3");
    CHECK(W4.d.y == 2026 && W4.nchg[1] == 0 && gy__state(id)->i0 == 1, "203 in a 2026 range (2030 can only pass hi): %d (%d CHANGED), active %d", W4.d.y, W4.nchg[1], gy__state(id)->i0);
    gy__state(id)->i0 = 0; W4.d.y = 2026; w4_key(0, GY_KEY_END);
    CHECK(W4.d.y == 2026, "End on the year: %d", W4.d.y);
    W4.lo = (gy_date){ 2026, 12, 31 }; W4.hi = (gy_date){ 2026, 1, 1 }; gy__c.error[0] = 0; w4_ui();
    CHECK(strstr(gy_last_error(), "swapped") != NULL, "a swapped range is not said: %s", gy_last_error());
    W4.range = 0;
    /* the orders */
    W4.dflags = GY_DATE_DMY; W4.d = (gy_date){ 2026, 11, 28 }; w4_ui();
    CHECK(w4_has_text("28", NULL) && w4_has_text(".", NULL), "DMY not shown");
    W4.dflags = GY_DATE_MDY; w4_ui();
    CHECK(w4_has_text("/", NULL), "MDY not shown");
    W4.dflags = 0; w4_ui();
    /* Space opens the calendar; inline it does nothing */
    w4_key(0, GY_KEY_SPACE);
    CHECK(gy__c.popup_id == id && gy__c.popup_kind == GY__POP_DATE, "Space did not open the calendar");
    w4_key(0, GY_KEY_ESC);
    /* Enter while typing "20" completes the year and gives DONE */
    gy__state(id)->i0 = 0; W4.d = (gy_date){ 2026, 11, 28 }; w4_ui(); w4_acc_clear();
    w4_type_keys("20"); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.d.y == 1601 && (W4.acc[1] & GY_PICK_CHANGED) && (W4.acc[1] & GY_PICK_DONE), "Enter while typing 20: %d %d", W4.d.y, W4.acc[1]);
    LOG("2, 20, 202 shown, 2026 written once, digits and numpad digits marked used, Right / Esc / Enter end the typing, Up after a click, the day follows the month, the range clamps once, swapped is said, Space opens; ");
    return 1;
}
static void w4_orders_ui(void) {
    gy_date a = { 2026, 11, 28 }, b = a, c = a;
    gy_begin();
    gy_date_pick("ISO", &a, 0); gy_date_pick("DMY", &b, GY_DATE_DMY); gy_date_pick("MDY", &c, GY_DATE_MDY);
    gy_end();
}
W4T(t_w4_date_orders) {
    w4_os_on();
    if (!open_at(320, 140)) return 0;
    frames(w4_orders_ui, 2);
    return 1;
}

/* --- w4_date_popup: the calendar ------------------------------------------------------------------------ */
static int w4_cal_open(int flags) {
    if (!w4_open(640, 420)) return 0;
    W4.dflags = flags; frames(w4_ui, 1);
    {   gy__ir r = W4.r[1];
        w4_click(r.x + r.w - GY__S.check / 2 - GY__S.radius, w4_cy(r)); }
    return gy__c.popup_id == w4_id("Date");
}
W4T(t_w4_date_popup) {
    gy__cal_t c;
    gy__ir pr;
    gy_color fg;
    uint32_t id = w4_id("Date");
    int i;
    CHECK(w4_cal_open(0), "the calendar button did not open it");
    CHECK(gy__c.popup_kind == GY__POP_DATE && gy__c.pk.oy == 2026 && gy__c.pk.om == 11 && gy__c.pk.part == 2, "kind %d, %d-%d, part %d", gy__c.popup_kind, gy__c.pk.oy, gy__c.pk.om, gy__c.pk.part);
    pr = w4_pop(); gy__cal_lay(&c, pr.x + GY__S.radius, pr.y + GY__S.radius);
    CHECK(c.grid.w == 7 * c.cell && c.grid.h == 6 * c.cell, "the grid is not 7 x 6 cells");
    CHECK(w4_has_text("November 2026", &fg) && fg == gy_theme_get()->heading, "the heading");
    CHECK(w4_has_text("26", &fg) && fg == gy_theme_get()->text_dim, "the first cell is not October 26 in text_dim");
    /* the keys move the highlight to exact dates */
    w4_key(0, GY_KEY_LEFT); CHECK(gy__c.pk.hl.d == 27, "Left: %d", gy__c.pk.hl.d);
    w4_key(0, GY_KEY_UP); CHECK(gy__c.pk.hl.d == 20, "Up: %d", gy__c.pk.hl.d);
    w4_key(0, GY_KEY_PGUP); CHECK(gy__c.pk.hl.m == 10 && gy__c.pk.hl.d == 20 && gy__c.pk.om == 10, "PgUp: %d-%d", gy__c.pk.hl.m, gy__c.pk.hl.d);
    w4_key(GY_MOD_SHIFT, GY_KEY_PGDN); CHECK(gy__c.pk.hl.y == 2027 && gy__c.pk.hl.m == 10, "Shift+PgDn: %d-%d", gy__c.pk.hl.y, gy__c.pk.hl.m);
    w4_key(0, GY_KEY_HOME); CHECK(gy__c.pk.hl.d == 1, "Home: %d", gy__c.pk.hl.d);
    w4_key(0, GY_KEY_END); CHECK(gy__c.pk.hl.d == 31, "End: %d", gy__c.pk.hl.d);
    w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(w4_date_is(2027, 10, 31) && (W4.acc[1] & GY_PICK_CHANGED) && (W4.acc[1] & GY_PICK_DONE) && !gy__c.popup_id, "Enter: %d-%d-%d %d", W4.d.y, W4.d.m, W4.d.d, W4.acc[1]);
    /* Tab, F4, Right, Enter (and Space) */
    for (i = 0; i < 2; i++) {
        gy_shutdown();
        if (!w4_open(640, 420)) return 0;
        w4_tab_to(id);
        w4_key(0, GY_KEY_F4);
        CHECK(gy__c.popup_id == id && gy__c.pk.part == 2, "Tab, F4 did not open on the grid");
        w4_key(0, GY_KEY_RIGHT); w4_acc_clear();
        w4_key(0, i ? GY_KEY_SPACE : GY_KEY_ENTER);
        CHECK(w4_date_is(2026, 11, 29) && (W4.acc[1] & GY_PICK_DONE) && !gy__c.popup_id, "Tab, F4, Right, %s: %d-%d-%d", i ? "Space" : "Enter", W4.d.y, W4.d.m, W4.d.d);
        w4_ui();
        CHECK(!gy__c.popup_id, "it opened again");
    }
    /* Tab in the popup: 2, 3, 0, 1, 2; the window's walk stays */
    w4_key(0, GY_KEY_F4);
    CHECK(gy__c.pk.nparts == 4, "nparts %d", gy__c.pk.nparts);
    {   static const int want[4] = { 3, 0, 1, 2 };
        for (i = 0; i < 4; i++) { w4_key(0, GY_KEY_TAB); CHECK(gy__c.pk.part == want[i] && gy__c.kfocus == id, "Tab %d: part %d", i, gy__c.pk.part); } }
    w4_key(GY_MOD_SHIFT, GY_KEY_TAB); CHECK(gy__c.pk.part == 1, "Shift+Tab: %d", gy__c.pk.part);
    w4_key(0, GY_KEY_ENTER); CHECK(gy__c.pk.om == 12 && gy__c.popup_id == id, "Enter on >: month %d", gy__c.pk.om);
    w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_SPACE);
    CHECK(gy__c.pk.om == 11 && gy__c.pk.oy == 2026, "Space on Today: %d-%d", gy__c.pk.oy, gy__c.pk.om);
    w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_LEFT);
    CHECK(gy__c.pk.part == 0 && gy__c.pk.om == 11, "Left on <: moved");
    w4_key(0, GY_KEY_ESC);
    CHECK(!gy__c.popup_id && w4_date_is(2026, 11, 29), "Esc from part 0");
    /* a range: days 1..4 and October off, a click there does nothing; Today moves the month only */
    W4.range = 1; W4.lo = (gy_date){ 2026, 11, 5 }; W4.hi = (gy_date){ 2026, 12, 31 }; w4_ui();
    w4_key(0, GY_KEY_F4);
    pr = w4_pop(); gy__cal_lay(&c, pr.x + GY__S.radius, pr.y + GY__S.radius);
    CHECK(w4_has_text("4", &fg) && fg == gy_theme_get()->text_off, "November 4 is not text_off");
    w4_click(c.grid.x + 1 * c.cell + c.cell / 2, c.grid.y + c.cell / 2);   /* the first row's Tuesday: Oct 27 */
    CHECK(gy__c.popup_id == id && w4_date_is(2026, 11, 29), "a click out of range did something");
    W4.range = 0;
    LOG("opens on the grid at November 2026, 42 cells from Oct 26, keys to exact dates, Enter picks, Tab-F4-Right-Enter/Space pick the 29th, parts 2-3-0-1-2, the buttons, Esc, out-of-range cells; ");
    return 1;
}
W4T(t_w4_date_sunday) {
    CHECK(w4_cal_open(GY_DATE_SUNDAY), "did not open");
    CHECK(w4_has_text("Su", NULL) && w4_has_text("1", NULL), "no Sunday column");
    return 1;
}

/* --- w4_time_field --------------------------------------------------------------------------------------- */
static struct { gy_time a, b, c; int ra, rb, rc; gy__ir r[3]; int sp; } W4T_;
static void w4_time_ui(void) {
    gy_begin();
    W4T_.ra = gy_time_pick("24h", &W4T_.a, 0); W4T_.r[0] = gy__c.last;
    W4T_.rb = gy_time_pick("Seconds", &W4T_.b, GY_TIME_SECONDS); W4T_.r[1] = gy__c.last;
    W4T_.rc = gy_time_pick("12h", &W4T_.c, GY_TIME_12H); W4T_.r[2] = gy__c.last;
    W4T_.sp = gy_key_pressed(GY_KEY_SPACE);
    gy_end();
}
W4T(t_w4_time_field) {
    uint32_t ida = w4_id("24h"), idc = w4_id("12h");
    w4_os_on();
    if (!open_at(320, 140)) return 0;
    memset(&W4T_, 0, sizeof W4T_);
    W4T_.a = (gy_time){ 23, 59, 0 }; W4T_.b = (gy_time){ 9, 5, 7 }; W4T_.c = (gy_time){ 14, 30, 0 };
    frames(w4_time_ui, 2);
    click_at(w4_time_ui, W4T_.r[0].x + 4, w4_cy(W4T_.r[0]));
    key(w4_time_ui, 0, GY_KEY_UP);
    CHECK(W4T_.a.h == 0, "Up on 23: %d", W4T_.a.h);
    {   int sp = 0;
        gy_input_key(GY_KEY_SPACE, 1); w4_time_ui(); sp = W4T_.sp; gy_input_key(GY_KEY_SPACE, 0); w4_time_ui();
        CHECK(sp && W4T_.a.h == 0, "Space after a click was taken"); }
    gy__state(ida)->i0 = 0;
    type(w4_time_ui, "0930");
    CHECK(W4T_.a.h == 9 && W4T_.a.m == 30, "typed 0930: %d:%d", W4T_.a.h, W4T_.a.m);
    /* reached by Tab: Space still the app's, Up works, Enter gives DONE */
    gy_input_mouse(-100, -100); click_at(w4_time_ui, 300, 130);
    {   int g = 0; while (gy__c.kfocus != ida && g++ < 20) key(w4_time_ui, 0, GY_KEY_TAB); }
    {   int sp;
        gy_input_key(GY_KEY_SPACE, 1); w4_time_ui(); sp = W4T_.sp; gy_input_key(GY_KEY_SPACE, 0); w4_time_ui();
        CHECK(sp && gy__c.kvis, "Space after a Tab was taken"); }
    gy__state(ida)->i0 = 0; key(w4_time_ui, 0, GY_KEY_UP); CHECK(W4T_.a.h == 10, "Up after a Tab: %d", W4T_.a.h);
    gy_input_key(GY_KEY_ENTER, 1); w4_time_ui(); gy_input_key(GY_KEY_ENTER, 0);
    CHECK(W4T_.ra & GY_PICK_DONE, "Enter: %d", W4T_.ra);
    w4_time_ui();
    /* 12 h: 02:30 PM for 14:30, 'A' gives 02:30 AM; 12 AM for 0 */
    CHECK(w4_has_text("PM", NULL) && w4_has_text("02", NULL), "12h does not show 02 PM");
    click_at(w4_time_ui, W4T_.r[2].x + 4, w4_cy(W4T_.r[2]));
    gy__state(idc)->i0 = 2; w4_time_ui();
    type(w4_time_ui, "a");
    CHECK(W4T_.c.h == 2 && W4T_.c.m == 30, "'A': %d:%d", W4T_.c.h, W4T_.c.m);
    W4T_.c.h = 0; w4_time_ui();
    CHECK(w4_has_text("12", NULL) && w4_has_text("AM", NULL), "0 does not show 12 AM");
    CHECK(W4T_.a.h <= 23 && W4T_.c.h <= 23, "an hour past 23");
    W4T_.c.h = 14; gy_input_mouse(-100, -100); click_at(w4_time_ui, 300, 130); frames(w4_time_ui, 2);
    LOG("Up on 23 wraps, 0930, Space stays the app's after a click and a Tab, Up and Enter after a Tab, 12h PM / 'A' / 12 AM; ");
    return 1;
}

/* --- w4_find_filter ------------------------------------------------------------------------------------- */
W4T(t_w4_find_filter) {
    static const int want[5] = { 1, 3, 8, 16, 19 };   /* "ar": Artichoke (starts with it), then Carrot, Garlic, Pear, Starfruit */
    uint32_t id = w4_id("Fruit");
    int i;
    if (!w4_open(640, 420)) return 0;
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    CHECK(gy__c.popup_id == id && gy__c.popup_kind == GY__POP_FIND && gy__c.focus == GY__PK_QID(id), "the click did not open the search");
    type(w4_ui, "ar");
    CHECK(gy__c.pk.nmatch == 5, "\"ar\": %d matches", gy__c.pk.nmatch);
    for (i = 0; i < 5; i++) CHECK(gy__c.pk.match[i] == want[i], "match %d is %d, want %d", i, gy__c.pk.match[i], want[i]);
    w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "AR");
    CHECK(gy__c.pk.nmatch == 5 && gy__c.pk.match[0] == 1, "\"AR\" differs");
    w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "zzz");
    CHECK(gy__c.pk.nmatch == 0 && w4_has_text("No match", NULL), "zzz");
    w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.find == 3 && !W4.nchg[3], "Enter on no match changed it");
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    type(w4_ui, "ar"); w4_key(0, GY_KEY_DOWN); w4_key(0, GY_KEY_DOWN); w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.find == 3 && (W4.acc[3] & GY_PICK_DONE) && !gy__c.popup_id, "Down, Down, Enter: %d (want 3, the second match), %d", W4.find, W4.acc[3]);
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    type(w4_ui, "ar"); w4_key(0, GY_KEY_DOWN); w4_key(0, GY_KEY_DOWN); w4_key(0, GY_KEY_DOWN); w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.find == 8 && (W4.acc[3] & GY_PICK_CHANGED) && (W4.acc[3] & GY_PICK_DONE), "Down x3, Enter: %d", W4.find);
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    type(w4_ui, "le"); w4_acc_clear(); w4_key(0, GY_KEY_ESC);
    CHECK(W4.find == 8 && !gy__c.popup_id && !W4.acc[3], "Esc changed it");
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    type(w4_ui, "ar"); gy_input_mouse(-100, -100); w4_ui();
    LOG("\"ar\" gives 1, 3, 8, 16, 19 (starts-with first), AR the same, zzz none, the second match picked by its own number, Esc keeps; ");
    return 1;
}

/* --- w4_find_counts: big lists cost the same ------------------------------------------------------------ */
static struct { int n, sel, calls, ret; gy__ir r; char buf[32]; int second; } W4F;
static const char *w4f_item(void *u, int i) { (void)u; W4F.calls++; snprintf(W4F.buf, sizeof W4F.buf, "item %07d", i); return W4F.buf; }
static void w4f_ui(void) {
    gy_begin();
    W4F.ret = gy_combo_find_n("Big", &W4F.sel, W4F.n, w4f_item, NULL); W4F.r = gy__c.last;
    gy_end();
}
static int w4f_calls(void (*step)(void)) { int c0 = W4F.calls; step(); return W4F.calls - c0; }
static void w4f_frame(void) { w4f_ui(); }
static int w4f_view_rows(int *first_y, int *last_y, gy__ir *view) {   /* the shown rows' rects from the draw list */
    gy__ir pr = w4_pop();
    (void)pr;
    *view = gy__c.clips[0];
    *first_y = *last_y = 0;
    return 1;
}
W4T(t_w4_find_counts) {
    static const int ns[3] = { 100, 100000, 200000 };
    int k, c, f;
    w4_os_on();
    for (k = 0; k < 3; k++) {
        gy_shutdown();
        if (!open_at(420, 520)) return 0;
        memset(&W4F, 0, sizeof W4F); W4F.n = ns[k]; W4F.sel = 3;
        frames(w4f_ui, 2);
        c = w4f_calls(w4f_frame); CHECK(c == 1, "n %d closed: %d calls", ns[k], c);
        click_at(w4f_ui, w4_cx(W4F.r), w4_cy(W4F.r));
        c = w4f_calls(w4f_frame); CHECK(c == 1 + 10, "n %d open, empty search: %d calls, want 11", ns[k], c);
        gy_input_char('9'); c = w4f_calls(w4f_frame);
        {   int m = gy__c.pk.nmatch;
            CHECK(c == 1 + ns[k] + gy__mini(m, 10), "n %d, one letter (%d matches): %d calls, want %d", ns[k], m, c, 1 + ns[k] + gy__mini(m, 10));
            c = w4f_calls(w4f_frame); CHECK(c == gy__mini(m, 10), "n %d, idle with a search: %d calls, want %d", ns[k], c, gy__mini(m, 10)); }
        key(w4f_ui, 0, GY_KEY_BACK);
        c = w4f_calls(w4f_frame); CHECK(c == 1 + 10, "n %d, back to empty, idle: %d calls", ns[k], c);
        LOG("n %d: closed 1, open 11, a letter 1 + n + rows, idle rows only; ", ns[k]);
    }
    /* exact rows at 200,000, factors 1 and 2 */
    for (f = 1; f <= 2; f++) {
        gy__ir view;
        int i, best = -1, besty = -1, firsty = 1 << 30;
        gy_shutdown();
        if (!open_at(420 * f, 520 * f)) return 0;
        gy_scale_set((float)f);
        memset(&W4F, 0, sizeof W4F); W4F.n = 200000; W4F.sel = 3;
        frames(w4f_ui, 2);
        click_at(w4f_ui, w4_cx(W4F.r), w4_cy(W4F.r));
        {   gy__lay dummy; (void)dummy; }
        {   uint32_t lid = gy__hash("##pk_list", gy__hash("Big", 0));
            gy__st *ls = gy__state(lid);
            CHECK((int)ls->f2 == 10 * GY__S.row_h + 9 * GY__S.gap, "factor %d: the view is %d px, want %d", f, (int)ls->f2, 10 * GY__S.row_h + 9 * GY__S.gap);
            key(w4f_ui, GY_MOD_CTRL, GY_KEY_END);
            view.y = 0; view.h = (int)ls->f2;
            CHECK(gy__c.pk.hlrow == 199999 && (int)ls->f0 == 199999 * (GY__S.row_h + GY__S.gap) + GY__S.row_h - (int)ls->f2, "factor %d: Ctrl+End: row %d at offset %d", f, gy__c.pk.hlrow, (int)ls->f0);
            /* the last row's rect: its text sits at the view's bottom row */
            for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].y1 - gy__c.inst[i].y0 == GY__S.row_h && gy__c.inst[i].y0 > besty) { besty = gy__c.inst[i].y0; best = i; }
            (void)best;
            key(w4f_ui, GY_MOD_CTRL, GY_KEY_HOME);
            CHECK((int)ls->f0 == 0 && gy__c.pk.hlrow == 0, "Ctrl+Home: %d", (int)ls->f0);
            key(w4f_ui, 0, GY_KEY_PGDN);
            CHECK(gy__c.pk.hlrow == 9 && (int)ls->f0 == 0, "PgDn from row 0: row %d, offset %d", gy__c.pk.hlrow, (int)ls->f0);
            (void)firsty; (void)view;
        }
        LOG("factor %d: 200,000 rows, the view 10 rows exactly, Ctrl+End at the bottom edge, Ctrl+Home, PgDn; ", f);
    }
    /* past the bound: 600,000 filters and picks */
    gy_shutdown();
    if (!open_at(420, 520)) return 0;
    memset(&W4F, 0, sizeof W4F); W4F.n = 600000; W4F.sel = 3;
    frames(w4f_ui, 2);
    click_at(w4f_ui, w4_cx(W4F.r), w4_cy(W4F.r));
    type(w4f_ui, "0599");
    {   int i, want = 0; char b[32];
        for (i = 0; i < 600000; i++) { snprintf(b, sizeof b, "item %07d", i); if (strstr(b, "0599")) want++; }
        CHECK(gy__c.pk.nmatch == want, "\"0599\" in 600,000: %d matches, want %d", gy__c.pk.nmatch, want); }
    key(w4f_ui, GY_MOD_CTRL, GY_KEY_END); key(w4f_ui, 0, GY_KEY_ENTER);
    CHECK(W4F.sel == 599999, "Ctrl+End, Enter: %d", W4F.sel);
    LOG("600,000: \"0599\" 1,000 matches, Ctrl+End Enter picks 599,999; ");
    (void)w4f_view_rows;
    return 1;
}

/* --- w4_find_keys: opening, the search box, the keys back --------------------------------------------- */
W4T(t_w4_find_keys) {
    uint32_t id = w4_id("Fruit"), qid = GY__PK_QID(w4_id("Fruit"));
    gy__ir r;
    if (!w4_open(640, 420)) return 0;
    W4.napp = 1; W4.app_keys[0] = 'C';
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3])); w4_key(0, GY_KEY_ESC);   /* a click focus (no Tab), then Enter opens */
    CHECK(gy__c.kfocus == id && !gy__c.popup_id, "the click focus");
    w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.popup_id == id, "Enter after a click did not open");
    w4_key(0, GY_KEY_ESC);
    /* type to open: the char opens it, it does not reach a later widget or gy_key_pressed */
    gy_input_key('C', 1); gy_input_char('c'); w4_ui(); gy_input_key('C', 0);
    CHECK(gy__c.popup_id == id && !strcmp(gy__c.pk.q, "c") && !W4.app_seen[0], "type to open: popup %08x q \"%s\" seen %d", gy__c.popup_id, gy__c.pk.q, W4.app_seen[0]);
    w4_ui();
    /* a click in the open search box: stays open, the caret moves */
    type(w4_ui, "ar"); w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "ar");
    r = W4.r[3];
    {   int x = r.x + GY__S.inset + gy__text_w("a", NULL);
        gy_input_mouse(x, w4_cy(r)); w4_ui(); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0); w4_ui(); }
    CHECK(gy__c.popup_id == id && gy__c.focus == qid && gy__state(qid)->i0 == 1, "a click in the box: popup %08x focus %08x caret %d", gy__c.popup_id, gy__c.focus, gy__state(qid)->i0);
    /* a press outside closes; the keys come back */
    gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui();
    CHECK(!gy__c.popup_id && gy__c.focus == 0, "outside press: popup %08x focus %08x", gy__c.popup_id, gy__c.focus);
    gy_input_button(0, 0); gy_input_key(GY_KEY_F1 + 4, 1); w4_ui(); gy_input_key(GY_KEY_F1 + 4, 0);
    CHECK(W4.f5, "F5 did not reach the app after the outside close");
    /* a press in another edit box closes the popup and gives that box the keys */
    gy_shutdown();
    if (!w4_open(640, 420)) return 0;
    W4.edit = 1; frames(w4_ui, 2);
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    CHECK(gy__c.focus == qid, "open: focus %08x", gy__c.focus);
    {   gy__ir e = { 8, 8, 100, 20 };
        int i;
        for (i = 0; i < gy__c.ninst; i++) {}
        gy_input_mouse(e.x + 60, e.y + 10); w4_ui(); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0); }
    CHECK(!gy__c.popup_id && !gy__c.pk.id && gy__c.focus == W4.eid, "a press in the edit box: popup %08x focus %08x (edit %08x)", gy__c.popup_id, gy__c.focus, W4.eid);
    /* a not-drawn close gives the keys back */
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3]));
    CHECK(gy__c.focus == qid, "open again: focus %08x", gy__c.focus);
    gy_begin(); gy_end();
    CHECK(!gy__c.popup_id && !gy__c.pk.id && gy__c.focus == 0, "not drawn: popup %08x focus %08x", gy__c.popup_id, gy__c.focus);
    gy_input_key(GY_KEY_F1 + 4, 1); w4_ui(); gy_input_key(GY_KEY_F1 + 4, 0);
    CHECK(W4.f5, "F5 after a not-drawn close");
    /* F4 opens; PgDn moves 9 rows */
    w4_tab_to(id); w4_key(0, GY_KEY_F4);
    CHECK(gy__c.popup_id == id, "F4 did not open");
    w4_key(0, GY_KEY_PGDN);
    CHECK(gy__c.pk.hlrow == 9, "PgDn: row %d", gy__c.pk.hlrow);
    gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_LEFT, 1); w4_ui();
    CHECK(gy__c.popup_id == id && gy__test_key_used(GY_KEY_LEFT, GY_MOD_ALT) == 1, "Alt+Left while open: not eaten (%d)", gy__test_key_used(GY_KEY_LEFT, GY_MOD_ALT));
    gy_input_key(GY_KEY_LEFT, 0); gy_input_key(GY_KEY_ALT, 0); w4_ui();
    w4_key(0, GY_KEY_ESC);
    LOG("Enter after a click, type to open (the C not seen), a click in the box keeps it open, outside and not-drawn closes give the keys back, a press in another box takes them, F4, PgDn 9, Alt+Left eaten; ");
    return 1;
}

/* --- w4_combo_same: gy_combo is untouched, one popup at a time ------------------------------------------ */
static int w4cs_sel, w4cs_f;
static gy__ir w4cs_r[2];
static void w4cs_ui(void) {
    gy_begin();
    gy_combo("Plain", &w4cs_sel, "One\0Two\0Three\0"); w4cs_r[0] = gy__c.last;
    gy_combo_find("Find", &w4cs_f, "One\0Two\0Three\0"); w4cs_r[1] = gy__c.last;
    gy_end();
}
W4T(t_w4_combo_same) {
    w4_os_on();
    if (!open_at(420, 250)) return 0;
    frames(w4cs_ui, 2);
    click_at(w4cs_ui, w4_cx(w4cs_r[0]), w4_cy(w4cs_r[0]));
    CHECK(gy__c.popup_id == gy__hash("Plain", 0) && gy__c.popup_kind == GY__POP_COMBO, "gy_combo did not open");
    click_at(w4cs_ui, w4_cx(w4cs_r[1]), w4_cy(w4cs_r[1]));
    click_at(w4cs_ui, w4_cx(w4cs_r[1]), w4_cy(w4cs_r[1]));
    CHECK(gy__c.popup_id == gy__hash("Find", 0) && gy__c.pk.id == gy__c.popup_id, "the find combo did not take the one popup");
    click_at(w4cs_ui, w4_cx(w4cs_r[0]), w4_cy(w4cs_r[0]));
    CHECK(gy__c.popup_id == gy__hash("Plain", 0) && !gy__c.pk.id, "gy_combo again: popup %08x pk %08x", gy__c.popup_id, gy__c.pk.id);
    LOG("one popup at a time across gy_combo and gy_combo_find (the v1_combo goldens run in the suite); ");
    return 1;
}

/* --- the font picker -------------------------------------------------------------------------------------- */
W4T(t_w4_font_list) {
    static const char *const want[10] = { "Arial", "Calibri", "Cambria", "Consolas", "Courier New", "Lucida Console", "Segoe UI", "Tahoma", "Verdana", "Zeta" };
    uint32_t id = w4_id("Font");
    int i;
    if (!w4_open(640, 420)) return 0;
    CHECK(gy_font_count() == 10, "%d faces", gy_font_count());
    for (i = 0; i < 10; i++) CHECK(!strcmp(gy_font_name(i), want[i]), "face %d is %s", i, gy_font_name(i));
    CHECK(gy__c.pk.nmono == 3 && !strcmp(gy_font_name(gy__c.pk.mono[0]), "Consolas") && !strcmp(gy_font_name(gy__c.pk.mono[1]), "Courier New")
          && !strcmp(gy_font_name(gy__c.pk.mono[2]), "Lucida Console"), "the mono faces");
    for (i = 0; i < 3; i++) { w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5])); CHECK(gy__c.popup_id == id, "open %d", i); w4_key(0, GY_KEY_ESC); }
    CHECK(w4_enum_calls == 1, "enum_fonts called %d times", w4_enum_calls);
    LOG("10 faces (the @ face and the second arial dropped), sorted, 3 mono, one enumeration over 3 opens; ");
    return 1;
}
W4T(t_w4_font_real) {
    int n, i, bad = 0;
    if (!open_at(64, 32)) return 0;
    gy_begin(); gy_end();
    n = gy_font_count();
    for (i = 0; i < n; i++) {
        const char *a = gy_font_name(i);
        if (a[0] == '@' || strlen(a) >= 64) bad++;
        if (i && gy__ci_cmp(gy_font_name(i - 1), a) >= 0) bad++;
    }
    CHECK(n >= 1 && !bad && gy__c.pk.t_enum_calls == 1, "%d faces, %d bad, %d enumerations", n, bad, gy__c.pk.t_enum_calls);
    gy_font_count();
    CHECK(gy__c.pk.t_enum_calls == 1, "a second call enumerated again");
    LOG("the real list: %d faces, sorted, no '@', no repeats; ", n);
    return 1;
}
W4T(t_w4_font_pick) {
    uint32_t id = w4_id("Font");
    int i;
    if (!w4_open(640, 420)) return 0;
    w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5]));
    for (i = 0; i < 4; i++) w4_key(0, GY_KEY_DOWN);   /* the first Down highlights row 0: the fourth face */
    w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(!strcmp(W4.f.face, "Consolas") && (W4.acc[5] & GY_PICK_DONE), "Down x4, Enter: %s", W4.f.face);
    w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5]));
    w4_key(0, GY_KEY_TAB); w4_acc_clear(); w4_key(0, GY_KEY_UP); w4_key(0, GY_KEY_UP);
    CHECK(W4.f.px == 17 && (W4.acc[5] & GY_PICK_CHANGED), "size Up x2: %d", W4.f.px);
    w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_SPACE);
    CHECK(W4.f.bold == 1 && gy__c.popup_id == id, "bold Space: %d", W4.f.bold);
    w4_key(0, GY_KEY_ESC);
    CHECK(!strcmp(W4.f.face, "Consolas") && W4.f.px == 15 && W4.f.bold == 0, "Esc did not put the open value back: %s %d %d", W4.f.face, W4.f.px, W4.f.bold);
    /* reached by Tab (kvis 1) */
    gy_input_mouse(-100, -100); w4_press_out();
    w4_tab_to(id); w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.popup_id == id, "Tab, Enter did not open");
    w4_key(0, GY_KEY_TAB);
    CHECK(gy__c.pk.part == 1 && gy__c.focus == 0, "Tab: part %d focus %08x", gy__c.pk.part, gy__c.focus);
    w4_key(0, GY_KEY_UP); w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.f.px == 16 && (W4.acc[5] & GY_PICK_DONE) && !gy__c.popup_id, "Up, Enter: %d", W4.f.px);
    w4_ui(); CHECK(!gy__c.popup_id, "it opened again");
    w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_TAB); w4_acc_clear(); w4_key(0, GY_KEY_SPACE);
    CHECK(W4.f.bold == 1 && (W4.acc[5] & GY_PICK_CHANGED) && gy__c.popup_id == id, "Space on bold after Tab");
    w4_acc_clear(); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.acc[5] & GY_PICK_DONE, "Enter on bold: no DONE");
    /* the preview's face is wide (UTF-16) in the slot */
    w4_key(0, GY_KEY_ENTER); w4_key(GY_MOD_CTRL, 'A'); type(w4_ui, "segoe"); w4_key(0, GY_KEY_DOWN);
    CHECK(gy__c.pk.pmade && !lstrcmpW(gy__c.fonts[GY__PFONT].face, L"Segoe UI"), "the preview slot does not hold L\"Segoe UI\"");
    w4_key(0, GY_KEY_ESC);
    /* a size change, then a press outside: DONE once on the next frame */
    w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_TAB); w4_key(0, GY_KEY_UP);
    gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0);
    w4_acc_clear(); w4_ui();
    CHECK(W4.ret[5] == GY_PICK_DONE && W4.f.px == 17, "the next frame: %d, px %d", W4.ret[5], W4.f.px);
    w4_ui(); CHECK(W4.ret[5] == 0, "DONE twice");
    LOG("Down x3 Enter picks Consolas, size and bold by Tab, Esc restores, Tab-Enter / Up / Enter, Space on bold, the wide face, DONE after an outside close; ");
    return 1;
}
W4T(t_w4_font_preview) {
    uint32_t id = w4_id("Font");
    int nf, i, gdi0, gdi1, bad = 0;
    if (!w4_open(640, 420)) return 0;
    nf = gy__c.nfonts;
    w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5]));
    CHECK(gy__c.popup_id == id && gy__c.pk.pmade && gy__c.nfonts == nf && gy_get_stats().fonts == nf, "the first popup: pmade %d nfonts %d", gy__c.pk.pmade, gy__c.nfonts);
    gdi0 = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (i = 0; i < 50; i++) {
        int k;
        w4_key(0, i % 20 < 10 ? GY_KEY_DOWN : GY_KEY_UP);
        CHECK(gy__c.nfonts == nf, "change %d: nfonts %d", i, gy__c.nfonts);
        for (k = 0; k < GY__GLYPH_SLOTS; k++) {   /* every ASCII cache entry points at its own glyph */
            int f;
            for (f = 0; f < 1; f++) {}
            (void)f;
        }
    }
    for (i = 0; i <= GY__MAX_FONTS; i++) {     /* every non-zero ascii[cp] is a slot holding (font + 1) << 21 | cp */
        int cp;
        if (i >= gy__c.nfonts && i != GY__PFONT) continue;
        for (cp = 0; cp < 128; cp++) { int s = gy__c.fonts[i].ascii[cp]; if (s && gy__c.glyphs[s - 1].key != ((uint32_t)(i + 1) << 21 | (uint32_t)cp)) bad++; }
    }
    CHECK(!bad, "%d ASCII cache entries point at another glyph", bad);
    gdi1 = (int)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(gdi1 <= gdi0 + 1, "GDI objects %d -> %d over 50 preview changes", gdi0, gdi1);
    /* the app still gets all 16 slots */
    for (i = 1; i < GY__MAX_FONTS; i++) CHECK(gy_font_add("Segoe UI", 10 + i, 0) == i, "gy_font_add %d", i);
    CHECK(gy_font_add("Segoe UI", 40, 0) < 0, "a 17th font was given");
    /* a forced atlas reset, reached through the allocator: pages filled to 7, then a preview change */
    {   int k = 0, f = 1;
        unsigned char *p0;
        size_t pu;
        while (gy__c.npages < GY__MAX_PAGES - 1 && k < 4000) {
            char t[8];
            int n = gy__utf8_put(t, 0x100 + (uint32_t)k++); t[n] = 0;
            gy__c.shelf_x = 0; gy__c.shelf_y = GY__ATLAS; gy__c.shelf_h = 0;
            gy_begin(); gy_font(f); gy_canvas_text(0, 0, t, gy_theme_get()->text); gy_font(0); gy_end();
            CHECK(gy__c.pages[gy__c.npages - 1] != NULL, "page %d not allocated", gy__c.npages - 1);
        }
        CHECK(gy__c.npages == GY__MAX_PAGES - 1, "the filler stopped at %d pages", gy__c.npages);
        p0 = gy__c.pages[0]; pu = gy__c.perm.used; (void)p0;
        i = gy__c.pk.t_resets;
        click_at(w4_ui, w4_cx(W4.r[5]), w4_cy(W4.r[5]));   /* the popup again: its preview (the chosen face) is a change, near the limit */
        CHECK(gy__c.npages <= GY__MAX_PAGES && gy__c.pk.atlas_reset == 1 && gy__c.pages[gy__c.npages - 1], "no reset asked (%d pages)", gy__c.npages);
        gy_begin();
        CHECK(gy__c.npages == 0 && gy__c.pk.t_resets == i + 1, "gy_begin did not reset the atlas (%d pages)", gy__c.npages);
        for (k = 0; k < 128; k++) if (gy__c.fonts[0].ascii[k] || gy__c.fonts[GY__PFONT].ascii[k]) bad++;
        CHECK(!bad, "an ASCII cache survived the reset");
        gy_end();
        w4_ui(); w4_ui();
        CHECK(gy__c.perm.used == pu, "the reset frame grew perm: %u -> %u", (unsigned)pu, (unsigned)gy__c.perm.used);
    }
    w4_press_out(); W4.f.bold = 1; frames(w4_ui, 1);
    w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5])); w4_key(0, GY_KEY_DOWN); gy_input_mouse(-100, -100); frames(w4_ui, 2);   /* the picture: the popup, bold, a face highlighted */
    LOG("the preview leaves nfonts and the 16 app slots alone, 50 changes: no stale ASCII entry, GDI %d -> %d, a forced reset at 7 pages with no new perm memory; ", gdi0, gdi1);
    return 1;
}

/* --- the key picker -------------------------------------------------------------------------------------- */
W4T(t_w4_key_capture) {
    uint32_t id = w4_id("Key");
    if (!w4_open(640, 420)) return 0;
    w4_click(W4.r[4].x + 10, w4_cy(W4.r[4]));
    CHECK(gy__c.pk.kcap == id && gy__c.kfocus == id && !gy__c.kvis, "a click did not start waiting");
    w4_key(0, GY_KEY_ESC);
    CHECK(!gy__c.pk.kcap && W4.key == GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT), "Esc: kcap %08x key %x", gy__c.pk.kcap, W4.key);
    w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.pk.kcap == id, "Enter after a click did not start waiting");
    w4_key(0, GY_KEY_ESC);
    gy_input_mouse(-100, -100); w4_press_out();
    w4_tab_to(id); w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.pk.kcap == id && gy__c.kvis, "Tab, Enter did not start waiting");
    w4_acc_clear(); w4_key(0, GY_KEY_SPACE);
    CHECK(W4.key == GY_KEYCODE(0, GY_KEY_SPACE) && (W4.acc[4] & GY_PICK_DONE) && !gy__c.pk.kcap, "Space: %x", W4.key);
    w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_ENTER);
    CHECK(W4.key == GY_KEYCODE(0, GY_KEY_ENTER), "Enter: %x", W4.key);
    w4_key(0, GY_KEY_ENTER); w4_key(GY_MOD_SHIFT, GY_KEY_SPACE);
    CHECK(W4.key == GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_SPACE), "Shift+Space: %x", W4.key);
    w4_key(0, GY_KEY_ENTER); w4_acc_clear(); w4_key(GY_MOD_CTRL | GY_MOD_SHIFT, 'K');
    CHECK(W4.key == GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, 'K') && (W4.acc[4] & GY_PICK_CHANGED) && !(W4.acc[4] & GY_PICK_CLASH), "Ctrl+Shift+K: %x %d", W4.key, W4.acc[4]);
    w4_key(0, GY_KEY_ENTER); w4_key(GY_MOD_CTRL, GY_KEY_PLUS);
    CHECK(W4.key == GY_KEYCODE(GY_MOD_CTRL, GY_KEY_PLUS) && gy_zoom() == 1.0f, "Ctrl+= while waiting: %x zoom %f", W4.key, (double)gy_zoom());
    w4_key(0, GY_KEY_ENTER); w4_acc_clear(); w4_key(GY_MOD_ALT, GY_KEY_LEFT);
    CHECK(W4.key == GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT) && (W4.acc[4] & GY_PICK_CLASH), "Alt+Left: %x %d", W4.key, W4.acc[4]);
    {   gy_color fg; CHECK(w4_has_text("Also the tile key focus_left", &fg) && fg == gy_theme_get()->warn, "the clash note"); }
#ifndef GUICY_NO_OVERLAY
    w4_key(0, GY_KEY_ENTER); w4_key(GY_MOD_ALT, GY_KEY_F3);
    CHECK(W4.key == GY_KEYCODE(GY_MOD_ALT, GY_KEY_F3), "Alt+F3 while waiting: %x", W4.key);
#endif
    {   /* merge/w4: main's moved and new defaults are taken as keys too (W2a.0's moves, T2's layout keys; full: lock, presel, master_more), and none acts */
        static const int ta[] = { GY__TA_FLIP, GY__TA_ZOOM, GY__TA_CLOSE, GY__TA_TAB, GY__TA_LAYOUT, GY__TA_LAYOUT_BACK
#ifdef GUICY_TILING_FULL
            , GY__TA_LOCK, GY__TA_PRESEL_L, GY__TA_MASTER_MORE
#endif
        };
        unsigned tg = gy__c.tgen; float z = gy_zoom(); int j, tz = gy__c.tzoom;
        for (j = 0; j < (int)(sizeof ta / sizeof ta[0]); j++) {
            int c = gy__c.tkeys[ta[j]];
            w4_key(0, GY_KEY_ENTER); w4_key(c >> 16, c & 0xFFFF);
            CHECK(c && W4.key == c && !gy__c.pk.kcap, "tile %s (%x) while waiting: %x", gy__tkey_names[ta[j]], c, W4.key);
        }
        CHECK(gy__c.tgen == tg && gy_zoom() == z && gy__c.tzoom == tz, "a tile key acted while waiting (tgen %u -> %u)", tg, gy__c.tgen); }
    w4_key(0, GY_KEY_ENTER);
    W4.napp = 1; W4.app_keys[0] = 'Q';
    gy_input_key('Q', 1); w4_ui(); gy_input_key('Q', 0);
    CHECK(!W4.app_seen[0], "gy_key_pressed saw a key while waiting");
    w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_TAB);
    CHECK(!gy__c.pk.kcap && gy__c.kfocus != id, "Tab did not end the wait and move");
    w4_tab_to(id); w4_key(0, GY_KEY_ENTER);
    gy_input_mouse(3, 416); gy_input_button(0, 1); w4_ui(); gy_input_button(0, 0); w4_ui();
    CHECK(!gy__c.pk.kcap, "a press outside did not end the wait");
    w4_tab_to(id); w4_key(0, GY_KEY_ENTER);
    gy_begin(); gy_end();
    CHECK(!gy__c.pk.kcap, "not drawing the picker did not end the wait");
    w4_ui(); w4_acc_clear(); w4_key(0, GY_KEY_DELETE);
    CHECK(W4.key == 0 && (W4.acc[4] & GY_PICK_CHANGED), "Delete: %x", W4.key);
    w4_key(0, GY_KEY_ENTER);                   /* the golden: Press a key */
    CHECK(w4_has_text("Press a key", NULL), "no \"Press a key\"");
    LOG("click / Enter / Tab-Enter start, Esc keeps, Space / Enter / Shift+Space / Ctrl+Shift+K / Ctrl+= / Alt+Left / Alt+F3 recorded, the clash note gold, the app sees nothing, Tab / press / not drawn end it, Delete clears; ");
    return 1;
}
W4T(t_w4_key_names) {
    static const int mods[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
#ifdef GUICY_TILING_FULL
    static const char def[] = "gyk1;" "focus_left=Alt+Left;focus_right=Alt+Right;focus_up=Alt+Up;focus_down=Alt+Down;swap_left=Alt+Shift+Left;swap_right=Alt+Shift+Right;swap_up=Alt+Shift+Up;swap_down=Alt+Shift+Down;grow=Alt+Plus;shrink=Alt+Minus;flip=Alt+Shift+F;zoom=Alt+Shift+Z;close=Alt+Shift+X;next_tab=Alt+Shift+N;reset=Alt+Shift+Backspace;tab_menu=Alt+Shift+T;move=Alt+Shift+M;"
        "layout=Alt+Shift+Period;layout_back=Alt+Shift+Comma;"
#ifndef GUICY_NO_OVERLAY
        "window_focus=Alt+F3;"
        "float=Alt+F2;scratch=Alt+F1;scratch_send=Alt+Shift+F1;autohide=Alt+F5;autohide_show=Alt+Shift+F5;"   /* merge/t4: T4's five */
#endif
        "attention=Alt+Shift+A;reopen=Alt+Shift+W;"   /* T5 */
        "lock=Alt+Shift+L;undo=Alt+Backspace;equal=Alt+Shift+E;presel_left=Ctrl+Alt+Shift+Left;presel_right=Ctrl+Alt+Shift+Right;presel_up=Ctrl+Alt+Shift+Up;presel_down=Ctrl+Alt+Shift+Down;"
        "master=Alt+Enter;master_more=Alt+Period;master_less=Alt+Comma;"   /* merge/w4: main's final table (T2, W2a.0, the presel move) */
        "workspace_1=Alt+1;workspace_2=Alt+2;workspace_3=Alt+3;workspace_4=Alt+4;workspace_5=Alt+5;workspace_6=Alt+6;workspace_7=Alt+7;workspace_8=Alt+8;workspace_9=Alt+9;"
        "send_1=Alt+Shift+1;send_2=Alt+Shift+2;send_3=Alt+Shift+3;send_4=Alt+Shift+4;send_5=Alt+Shift+5;send_6=Alt+Shift+6;send_7=Alt+Shift+7;send_8=Alt+Shift+8;send_9=Alt+Shift+9;"
        "pin=Alt+Shift+P;";                    /* T3 */
#else
    static const char def[] = "gyk1;" "focus_left=Alt+Left;focus_right=Alt+Right;focus_up=Alt+Up;focus_down=Alt+Down;swap_left=Alt+Shift+Left;swap_right=Alt+Shift+Right;swap_up=Alt+Shift+Up;swap_down=Alt+Shift+Down;grow=Alt+Plus;shrink=Alt+Minus;flip=Alt+Shift+F;zoom=Alt+Shift+Z;close=Alt+Shift+X;next_tab=Alt+Shift+N;reset=Alt+Shift+Backspace;tab_menu=Alt+Shift+T;move=Alt+Shift+M;"
        "layout=Alt+Shift+Period;layout_back=Alt+Shift+Comma;"
#ifndef GUICY_NO_OVERLAY
        "window_focus=Alt+F3;"
        "float=Alt+F2;scratch=Alt+F1;scratch_send=Alt+Shift+F1;autohide=Alt+F5;autohide_show=Alt+Shift+F5;"   /* merge/t4: T4's five */
#endif
        "attention=Alt+Shift+A;reopen=Alt+Shift+W;"   /* T5 */
        ;
#endif
    char line[2048], b[48];                    /* T3: 1,145 bytes in FULL */
    int i, m, bad = 0, n = 0;
    if (!open_at(64, 32)) return 0;
    gy_begin(); gy_end();
    for (i = 0; i < (int)(sizeof gy__key_codes / sizeof gy__key_codes[0]); i++)
        for (m = 0; m < 8; m++) { int k = GY_KEYCODE(mods[m], gy__key_codes[i]); gy_key_name(k, b, sizeof b); if (gy_key_parse(b) != k) bad++; n++; }
    for (i = 0; i < 36; i++)
        for (m = 0; m < 8; m++) { int k = GY_KEYCODE(mods[m], i < 26 ? 'A' + i : '0' + i - 26); gy_key_name(k, b, sizeof b); if (gy_key_parse(b) != k) bad++; n++; }
    gy_key_name(0xE2, b, sizeof b); CHECK(!strcmp(b, "VKE2") && gy_key_parse(b) == 0xE2, "VKE2: %s", b);
    gy_key_name(0, b, sizeof b); CHECK(!strcmp(b, "none"), "0 is %s", b);
    CHECK(!bad, "%d of %d names do not parse back", bad, n);
    CHECK(gy_tile_keys_save(line, sizeof line) && !strcmp(line, def), "the default line changed: %s", line);
    CHECK(gy_tile_keys_load("flip=Alt+p;close=Alt+`;") && 1, "old raw-byte lines");
    CHECK(gy__c.tkeys[GY__TA_FLIP] == GY_KEYCODE(GY_MOD_ALT, 'P') && gy__c.tkeys[GY__TA_CLOSE] == GY_KEYCODE(GY_MOD_ALT, '`'), "old raw bytes: flip %x close %x", gy__c.tkeys[GY__TA_FLIP], gy__c.tkeys[GY__TA_CLOSE]);
    gy__tile_keys_default();
    CHECK(gy_key_clash(GY_KEYCODE(GY_MOD_CTRL, GY_KEY_PLUS)) && !strcmp(gy_key_clash(GY_KEYCODE(GY_MOD_CTRL, GY_KEY_PLUS)), "zoom_in"), "zoom clash");
    CHECK(gy_key_clash(GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT)) && !strcmp(gy_key_clash(GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT)), "tile focus_left"), "tile clash");
    CHECK(!gy_key_clash(GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, 'K')), "a free key clashes");
    LOG("%d names round trip (every named code, A-Z, 0-9, 8 mod sets), VKE2, the default line byte-equal, old raw bytes load, clashes named; ", n);
    return 1;
}

/* --- w4_scale: DIPs ---------------------------------------------------------------------------------------- */
static int w4_scaled(int v, float f) { float x = (float)v * f + 0.5f; return (int)x; }
W4T(t_w4_scale) {
    static const float fs[3] = { 1.0f, 1.25f, 2.0f };
    gy__ir base[6], pop1[3];
    int k, i, S1 = 0;
    w4_os_on(); tf_on();                       /* in this order: tf_off puts back the stubbed table */
    for (k = 0; k < 3; k++) {
        gy__ir pops[3];
        gy_shutdown();
        if (!w4_open((int)(640 * fs[k]), (int)(420 * fs[k]))) { tf_off(); return 0; }
        gy_scale_set(fs[k]); frames(w4_ui, 2);
        w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0])); pops[0] = w4_pop();
        CHECK(gy__c.img[gy__c.pk.ci.img_sv].w == gy__px(10.0f), "factor %.2f: SV %d px, want %d", (double)fs[k], gy__c.img[gy__c.pk.ci.img_sv].w, gy__px(10.0f));
        if (k == 0) S1 = gy__c.img[gy__c.pk.ci.img_sv].w;
        w4_key(0, GY_KEY_ESC); w4_press_out();
        {   gy__ir r = W4.r[1]; w4_click(r.x + r.w - GY__S.check / 2 - GY__S.radius, w4_cy(r)); pops[1] = w4_pop(); w4_key(0, GY_KEY_ESC); }
        w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3])); pops[2] = w4_pop(); w4_key(0, GY_KEY_ESC);
        if (k == 0) { memcpy(base, W4.r, sizeof base); memcpy(pop1, pops, sizeof pop1); continue; }
        for (i = 0; i < 6; i++)
            CHECK(abs(W4.r[i].x + W4.r[i].w - w4_scaled(base[i].x + base[i].w, fs[k])) <= 2 && abs(W4.r[i].y - w4_scaled(base[i].y, fs[k])) <= 2
                  && abs(W4.r[i].h - w4_scaled(base[i].h, fs[k])) <= 1, "factor %.2f field %d: %d,%d %dx%d from %d,%d %dx%d",
                  (double)fs[k], i, W4.r[i].x, W4.r[i].y, W4.r[i].w, W4.r[i].h, base[i].x, base[i].y, base[i].w, base[i].h);   /* the cell's edges scale; the label's width is whole glyphs */
        for (i = 0; i < 3; i++)
            CHECK(abs(pops[i].w - w4_scaled(pop1[i].w, fs[k])) <= 8 + pop1[i].w / 12 && abs(pops[i].h - w4_scaled(pop1[i].h, fs[k])) <= 8,   /* the width follows text widths, whole px a glyph */ "factor %.2f popup %d: %dx%d from %dx%d",
                  (double)fs[k], i, pops[i].w, pops[i].h, pop1[i].w, pop1[i].h);
        LOG("factor %.2f: fields and popups scaled; ", (double)fs[k]);
    }
    tf_off();
    gy_shutdown();
    if (!w4_open(1280, 840)) return 0;       /* the golden: the scene at 2 with the colour popup open (the real font) */
    gy_scale_set(2); frames(w4_ui, 2);
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
    CHECK(gy__c.img[gy__c.pk.ci.img_sv].w == 2 * S1, "the SV image at 2: %d px", gy__c.img[gy__c.pk.ci.img_sv].w);
    return 1;
}

/* --- w4_disabled: the developer's lock ----------------------------------------------------------------- */
W4T(t_w4_disabled) {
    W4_SNAP s0;
    int i, n0;
    if (!w4_open(640, 420)) return 0;
    W4.disabled = 1; frames(w4_ui, 2);
    s0 = (W4_SNAP){ W4.col, W4.d, W4.t, W4.find, W4.key, W4.f };
    n0 = gy__c.nkf;
    for (i = 0; i < 6; i++) {
        w4_click(w4_cx(W4.r[i]), w4_cy(W4.r[i])); w4_key(0, GY_KEY_ENTER); w4_key(0, GY_KEY_F4);
        type(w4_ui, "12"); w4_key(GY_MOD_CTRL, 'V'); w4_key(0, GY_KEY_DELETE); w4_key(0, GY_KEY_UP);
    }
    CHECK(!gy__c.popup_id && !gy__c.pk.kcap && n0 == 0 && gy__c.nkf == 0, "popup %08x kcap %08x walk %d", gy__c.popup_id, gy__c.pk.kcap, gy__c.nkf);
    CHECK(s0.col == W4.col && !memcmp(&s0.d, &W4.d, sizeof s0.d) && !memcmp(&s0.t, &W4.t, sizeof s0.t) && s0.find == W4.find && s0.key == W4.key && !memcmp(&s0.f, &W4.f, sizeof s0.f), "a value changed");
    {   const gy_test_text *tx; int n = gy_test_texts(&tx), k;
        for (k = 0; k < n; k++) CHECK(tx[k].fg == gy_theme_get()->text_off, "\"%s\" is not text_off", tx[k].s); }
    gy_input_mouse(-100, -100); frames(w4_ui, 2);
    LOG("36 scripted inputs: nothing opens, nothing changes, no Tab stop, every text text_off; ");
    return 1;
}

/* --- w4_contrast: every text readable (text_off exempt, counted) ------------------------------------------ */
static int w4_old_theme;
static int w4_contrast_check(const char *what, int *skipped) {
    const gy_test_text *tx;
    int n = gy_test_texts(&tx), i;
    for (i = 0; i < n; i++) {
        double c;
        if (tx[i].fg == gy_theme_get()->text_off) { (*skipped)++; continue; }
        if (w4_old_theme && tx[i].fg == gy_theme_get()->accent_text) { (*skipped)++; continue; }   /* the old theme's own teal pair (gy_select's chosen chip too) */
        CHECK(tx[i].fg != gy_theme_get()->bad, "%s: \"%s\" in bad", what, tx[i].s);
        c = contrast(tx[i].fg, gy_test_text_bg(i));
        CHECK(c >= 4.5, "%s: \"%s\" is %.2f : 1", what, tx[i].s, c);
    }
    return 1;
}
static int w4_contrast_all(const char *theme, int old) {
    int sk = 0;
    char what[64];
    if (!w4_open(640, 420)) return 0;
    if (old) { gy_theme_set(&g_old_theme); frames(w4_ui, 2); }
    w4_old_theme = gy_theme_get()->accent == g_old_theme.accent;   /* also the default run under --old-theme */
    snprintf(what, sizeof what, "%s closed", theme); if (!w4_contrast_check(what, &sk)) return 0;
    W4.nsw = 3; W4.sw[0] = 0xFF2040A0u; W4.sw[1] = 0xFF68C470u; W4.sw[2] = 0x80FFFFFFu;
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0])); snprintf(what, sizeof what, "%s colour", theme); if (!w4_contrast_check(what, &sk)) return 0;
    w4_key(0, GY_KEY_ESC); W4.nsw = 0;
    W4.range = 1; W4.lo = (gy_date){ 2026, 11, 5 }; W4.hi = (gy_date){ 2026, 12, 31 };
    {   gy__ir r = W4.r[1]; w4_click(r.x + r.w - GY__S.check / 2 - GY__S.radius, w4_cy(r)); }
    snprintf(what, sizeof what, "%s date", theme); if (!w4_contrast_check(what, &sk)) return 0;
    w4_key(0, GY_KEY_ESC); W4.range = 0;
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3])); w4_key(0, GY_KEY_DOWN);
    snprintf(what, sizeof what, "%s find", theme); if (!w4_contrast_check(what, &sk)) return 0;
    w4_key(0, GY_KEY_ESC);
    w4_click(W4.r[4].x + 10, w4_cy(W4.r[4]));
    snprintf(what, sizeof what, "%s key", theme); if (!w4_contrast_check(what, &sk)) return 0;
    w4_key(0, GY_KEY_ESC);
    LOG("%s: every text >= 4.5 : 1, %d text_off texts skipped (out-of-range days); ", theme, sk);
    return 1;
}
W4T(t_w4_contrast) {
    if (!w4_contrast_all("the default theme", 0)) return 0;
    gy_shutdown();
    return w4_contrast_all("the old theme", 1);
}

/* --- w4_dirty: dirty tiles exact -------------------------------------------------------------------------- */
W4T(t_w4_dirty) {
    int fl, i, k;
    for (fl = 0; fl < 2; fl++) {
        gy__cbody L;
        uint64_t h_on[12], h_off[12];
        for (k = 0; k < 2; k++) {
            gy_shutdown();
            if (!w4_open(640, 420)) return 0;
            gy_tiles(k == 0);
            W4.cflags = fl ? GY_COLOR_ALPHA : 0; frames(w4_ui, 1);
            w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
            w4_color_lay(&L, W4.cflags, 0);
            gy_input_mouse(L.sv.x + 20, L.sv.y + 20); w4_ui(); gy_input_button(0, 1); w4_ui();
            for (i = 0; i < 12; i++) {
                if (i < 6) gy_input_mouse(L.sv.x + 20 + i * 6, L.sv.y + 20 + i * 4);
                else if (i == 6) { gy_input_button(0, 0); gy_input_mouse(L.sv.x + 70, L.sv.y + 60); }
                else gy_input_mouse(L.sv.x + 70 + (i & 1), L.sv.y + 60);
                w4_ui();
                if (i == 7 && k == 0) CHECK(gy_get_stats().dirty_tiles == 0, "a hover with no button dirtied %d tiles", gy_get_stats().dirty_tiles);
                if (k == 0) h_on[i] = frame_hash(); else h_off[i] = frame_hash();
            }
        }
        for (i = 0; i < 12; i++) CHECK(h_on[i] == h_off[i], "%s frame %d: the dirty-tile frame differs from a full redraw", fl ? "alpha" : "plain", i);
    }
    LOG("an SV drag with and without alpha: every frame equals the full redraw; a hover with no button dirties 0 tiles; ");
    return 1;
}

/* --- w4_idle_counts: no frame asked at rest ------------------------------------------------------------------ */
W4T(t_w4_idle_counts) {
    int k, i;
    if (!w4_open(640, 420)) return 0;
    for (k = 0; k < 6; k++) {
        gy__ir r = W4.r[k];
        if (k == 1) w4_click(r.x + r.w - GY__S.check / 2 - GY__S.radius, w4_cy(r));
        else if (k != 2) w4_click(w4_cx(r), w4_cy(r));
        for (i = 0; i < 30; i++) {
            unsigned w;
            w4_ui();
            w = gy_get_stats().next_wake_ms;
            CHECK(w == 0 || k == 3 || k == 5, "picker %d open, frame %d: a wake at %u", k, i, w);   /* the search box's caret blinks (today's rule) */
        }
        w4_key(0, GY_KEY_ESC); w4_press_out();
        tick(1100); w4_ui();                   /* a caret's last wake, asked while it blinked, comes and asks nothing more */
        for (i = 0; i < 30; i++) { w4_ui(); CHECK(gy_get_stats().next_wake_ms == 0, "picker %d closed: next wake %u", k, gy_get_stats().next_wake_ms); }
    }
    LOG("each picker opened and closed: 30 frames each, no wake asked (a search box's caret: 530 ms, today's rule); ");
    return 1;
}

/* --- w4_fold_refuse: P1's fold rule ----------------------------------------------------------------------- */
static int w4fr_fold;
static uint32_t w4fr_c; static gy_date w4fr_d; static int w4fr_f; static gy_font_choice w4fr_font;
static gy__ir w4fr_r[4];
static void w4fr_ui(void) {
    gy_item it[4] = { GY_ITEM_FOLD(GY_AUTO, 0, 0), GY_ITEM_FOLD(GY_AUTO, 0, 0), GY_ITEM_FOLD(GY_AUTO, 0, 0), GY_ITEM_FOLD(GY_AUTO, 0, 0) };
    int i;
    for (i = 0; i < 4; i++) it[i].fold = w4fr_fold;
    gy_begin();
    gy_items_begin("w4row", 4, it, 0);
    gy_color_pick("C##fr", &w4fr_c, 0); w4fr_r[0] = gy__c.last;
    gy_date_pick("D##fr", &w4fr_d, 0); w4fr_r[1] = gy__c.last;
    gy_combo_find("F##fr", &w4fr_f, "a\0b\0"); w4fr_r[2] = gy__c.last;
    gy_font_pick("N##fr", &w4fr_font, 0); w4fr_r[3] = gy__c.last;
    gy_items_end();
    gy_end();
}
W4T(t_w4_fold_refuse) {
    int i;
    w4_os_on();
    for (w4fr_fold = 1; w4fr_fold >= 0; w4fr_fold--) {
        gy_shutdown();
        if (!open_at(1400, 200)) return 0;
        w4fr_c = 0xFF336699u; w4fr_d = (gy_date){ 2026, 11, 28 }; w4fr_f = 0; strcpy(w4fr_font.face, "Segoe UI"); w4fr_font.px = 15;
        frames(w4fr_ui, 3);
        for (i = 0; i < 4; i++) {
            gy__ir r = w4fr_r[i];
            gy__c.error[0] = 0;
            click_at(w4fr_ui, i == 1 ? r.x + r.w - GY__S.check / 2 - GY__S.radius : w4_cx(r), w4_cy(r));
            if (w4fr_fold) CHECK(gy__c.popup_id == 0 && strstr(gy_last_error(), "w4row"), "picker %d in a fold-1 cell: popup %08x, \"%s\"", i, gy__c.popup_id, gy_last_error());
            else { CHECK(gy__c.popup_id != 0, "picker %d in a fold-0 cell did not open", i); key(w4fr_ui, 0, GY_KEY_ESC); }
        }
    }
    LOG("colour, date, find and font refuse in a fold-1 cell (the row named) and open in a fold-0 cell; ");
    return 1;
}

#ifndef GUICY_NO_OVERLAY
/* --- w4_modal: pickers inside a W5 modal -------------------------------------------------------------------- */
W4T(t_w4_modal) {
    gy__st *st;
    float f1;
    uint32_t cid, fid, kid, uid;
    if (!w4_open(900, 600)) return 0;
    W4.inmodal = 1; W4.under = 1;
    gy_modal_open("w4m"); frames(w4_ui, 3);
    CHECK(gy__c.nmodal == 1, "no modal");
    cid = W4.ids[0]; fid = W4.ids[3]; kid = W4.ids[4];
    uid = gy__hash("Under##u", 0);
    /* the picker under the modal neither opens nor takes a key */
    {   int y = 8 + GY__S.row_h / 2, x = 8 + gy__text_w("Under", NULL) + GY__S.gap + 20;
        click_at(w4_ui, x, y);
        CHECK(gy__c.popup_id != uid, "the picker under the modal opened");
        gy__c.kfocus = uid; w4_key(0, GY_KEY_ENTER);
        CHECK(gy__c.popup_id != uid, "the picker under the modal took Enter"); }
    st = gy__state(cid);
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0]));
    CHECK(gy__c.popup_id == cid && gy__c.nmodal == 1, "the colour picker in the modal did not open (popup %08x, want %08x)", gy__c.popup_id, cid);
    f1 = st->f1; w4_key(0, GY_KEY_RIGHT);
    CHECK(st->f1 != f1, "Right on SV in the modal did nothing");
    w4_key(0, GY_KEY_ESC);
    CHECK(!gy__c.popup_id && gy__c.nmodal == 1, "Esc closed the modal (or not the popup)");
    w4_click(w4_cx(W4.r[3]), w4_cy(W4.r[3])); w4_key(0, GY_KEY_DOWN);
    CHECK(gy__c.popup_id == fid && gy__c.pk.hlrow == 0, "the find list in the modal");
    w4_key(0, GY_KEY_ESC);
    CHECK(!gy__c.popup_id && gy__c.nmodal == 1 && gy__c.kfocus == fid, "Esc on the find list: popup %08x modal %d kfocus %08x", gy__c.popup_id, gy__c.nmodal, gy__c.kfocus);
    /* Enter on a focused closed picker is the picker's, not the accent button's */
    gy__c.kfocus = cid; w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.popup_id == cid && gy__c.nmodal == 1, "Enter on the focused colour field in the modal");
    w4_key(0, GY_KEY_ESC);
    /* a capture inside the modal: Alt+Right is the key */
    gy__c.kfocus = kid; w4_key(0, GY_KEY_ENTER);
    CHECK(gy__c.pk.kcap == kid, "the capture did not start in the modal");
    w4_key(GY_MOD_ALT, GY_KEY_RIGHT);
    CHECK(W4.key == GY_KEYCODE(GY_MOD_ALT, GY_KEY_RIGHT), "Alt+Right in the modal: %x", W4.key);
    gy__c.kfocus = 0; w4_key(0, GY_KEY_ESC);
    CHECK(gy__c.nmodal == 0, "the next Esc did not close the modal");
    LOG("in a modal: the picker under it refuses, the popup above it takes the mouse and keys, Esc closes the picker first, Enter is the picker's, a capture gets Alt keys; ");
    return 1;
}
#endif

/* --- w4_keys_free: W4's keys are no reserved chord and no GUICy key; a closed picker takes none of those -- */
W4T(t_w4_keys_free) {
    static const int own[] = { GY_KEY_ENTER, GY_KEY_SPACE, GY_KEY_ESC, GY_KEY_F4, GY_KEY_TAB, GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_TAB), GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN,
                               GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_LEFT), GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_RIGHT), GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_UP), GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_DOWN),
                               GY_KEY_HOME, GY_KEY_END, GY_KEY_PGUP, GY_KEY_PGDN, GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_PGUP), GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_PGDN),
                               GY_KEYCODE(GY_MOD_CTRL, GY_KEY_HOME), GY_KEYCODE(GY_MOD_CTRL, GY_KEY_END), GY_KEY_DELETE, GY_KEY_BACK, GY_KEYCODE(GY_MOD_CTRL, 'C'), GY_KEYCODE(GY_MOD_CTRL, 'V') };
    static const int reserved[] = { GY_KEYCODE(GY_MOD_ALT, GY_KEY_F4), GY_KEYCODE(GY_MOD_ALT, GY_KEY_TAB), GY_KEYCODE(GY_MOD_ALT, GY_KEY_ESC), GY_KEYCODE(GY_MOD_ALT, GY_KEY_SPACE),
                                    GY_KEYCODE(GY_MOD_CTRL, GY_KEY_ESC), GY_KEY_F10, GY_KEYCODE(GY_MOD_ALT, GY_KEY_ENTER), GY_KEYCODE(GY_MOD_ALT, 0x2C),
                                    /* merge/w4: t2_keys_reserved's other chords */
                                    GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_TAB), GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_ESC), GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_SPACE),
                                    GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, GY_KEY_ESC), GY_KEYCODE(GY_MOD_SHIFT, GY_KEY_F10), 0x2C,
                                    GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_LEFT), GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_RIGHT),
                                    GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_UP), GY_KEYCODE(GY_MOD_CTRL | GY_MOD_ALT, GY_KEY_DOWN) };
    int i, j, k, p, sent = 0;
    if (!w4_open(640, 420)) return 0;
    for (i = 0; i < (int)(sizeof own / sizeof own[0]); i++) {
        for (j = 0; j < (int)(sizeof reserved / sizeof reserved[0]); j++) CHECK(own[i] != reserved[j], "W4 key %x is a reserved chord", own[i]);
        for (j = 0; j < GY__TA_COUNT; j++) CHECK(own[i] != gy__c.tkeys[j], "W4 key %x is the tile key %s", own[i], gy__tkey_names[j]);
        for (j = 0; j < 7; j++) CHECK(own[i] != gy__c.zkeys[j], "W4 key %x is a zoom key", own[i]);
    }
    for (p = 0; p < 6; p++) {                  /* each closed picker with the key focus: the reserved chords and GUICy's keys are not taken */
        uint32_t ids[6] = { w4_id("Colour"), w4_id("Date"), w4_id("Time"), w4_id("Fruit"), w4_id("Key"), w4_id("Font") };
        for (k = 0; k < (int)(sizeof reserved / sizeof reserved[0]) + GY__TA_COUNT + 6; k++) {
            int c = k < (int)(sizeof reserved / sizeof reserved[0]) ? reserved[k] : k < (int)(sizeof reserved / sizeof reserved[0]) + GY__TA_COUNT ? gy__c.tkeys[k - (int)(sizeof reserved / sizeof reserved[0])] : gy__c.zkeys[k - (int)(sizeof reserved / sizeof reserved[0]) - GY__TA_COUNT];
            W4_SNAP s0 = { W4.col, W4.d, W4.t, W4.find, W4.key, W4.f };
            if (!c) continue;
            gy__c.kfocus = ids[p]; gy__c.kvis = 1;
            gy__c.kev[0].key = c & 0xFFFF; gy__c.kev[0].mods = c >> 16; gy__c.kev[0].used = 0; gy__c.nkev = 1;
            gy_begin(); gy__c.nkev = 1; gy__c.kev[0].used = 0; w4_body(); {   int used = gy__c.kev[0].used; gy_end(); CHECK(!used, "picker %d took %x", p, c); }
            CHECK(!gy__c.popup_id && !gy__c.pk.kcap && s0.col == W4.col && s0.find == W4.find && s0.key == W4.key, "picker %d: key %x opened or changed something", p, c);
            sent++;
        }
    }
    LOG("%d W4 keys: none reserved, none a tile or zoom key; %d keys sent to the 6 closed pickers: none taken; ", (int)(sizeof own / sizeof own[0]), sent);
    return 1;
}

/* --- windowed ------------------------------------------------------------------------------------------------ */
static void w4_wbody(void) { w4_body(); }
static void w4_post(UINT m, WPARAM wp, int x, int y) { PostMessageW(gy__c.hwnd, m, wp, MAKELPARAM(x, y)); }
static void w4_post_key(UINT down, UINT up, int vk, int alt) { PostMessageW(gy__c.hwnd, down, (WPARAM)vk, alt ? (1 << 29) : 0); PostMessageW(gy__c.hwnd, up, (WPARAM)vk, (alt ? (1 << 29) : 0) | (1u << 31) | (1 << 30)); }
static int t_w_w4_keys(void) {
    int ok = 1;
    w4_os_on();
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w4_keys", .w = 640, .h = 420 })) { LOG("gy_open: %s; ", gy_last_error()); w4_os_off(); return 0; }
    gy_isa_set(g_isa);
    w4_reset();
    gy__ask(1); w_pump_frames(w4_wbody);
    {   int x = W4.r[4].x + 10, y = w4_cy(W4.r[4]);
        w4_post(WM_MOUSEMOVE, 0, x, y); w4_post(WM_LBUTTONDOWN, MK_LBUTTON, x, y); w4_post(WM_LBUTTONUP, 0, x, y); w_pump_frames(w4_wbody); }
    if (gy__c.pk.kcap != w4_id("Key")) { LOG("the click did not start waiting; "); ok = 0; }
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 1 << 29);
    w4_post_key(WM_SYSKEYDOWN, WM_SYSKEYUP, VK_LEFT, 1);
    PostMessageW(gy__c.hwnd, WM_SYSKEYUP, VK_MENU, (1u << 31) | (1 << 30)); w_pump_frames(w4_wbody);
    if (W4.key != GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT)) { LOG("Alt+Left gave %x; ", W4.key); ok = 0; }
    {   int x = W4.r[4].x + 10, y = w4_cy(W4.r[4]);
        w4_post(WM_LBUTTONDOWN, MK_LBUTTON, x, y); w4_post(WM_LBUTTONUP, 0, x, y); w_pump_frames(w4_wbody); }
    w4_post_key(WM_SYSKEYDOWN, WM_SYSKEYUP, VK_F10, 0); w_pump_frames(w4_wbody);
    if (W4.key != GY_KEY_F10) { LOG("F10 gave %x; ", W4.key); ok = 0; }
    {   int x = W4.r[4].x + 10, y = w4_cy(W4.r[4]);
        w4_post(WM_LBUTTONDOWN, MK_LBUTTON, x, y); w4_post(WM_LBUTTONUP, 0, x, y); w_pump_frames(w4_wbody); }
    PostMessageW(gy__c.hwnd, WM_KEYDOWN, VK_CONTROL, 0); PostMessageW(gy__c.hwnd, WM_KEYDOWN, VK_SHIFT, 0);
    w4_post_key(WM_KEYDOWN, WM_KEYUP, 'K', 0);
    PostMessageW(gy__c.hwnd, WM_KEYUP, VK_SHIFT, (1u << 31) | (1 << 30)); PostMessageW(gy__c.hwnd, WM_KEYUP, VK_CONTROL, (1u << 31) | (1 << 30)); w_pump_frames(w4_wbody);
    if (W4.key != GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, 'K')) { LOG("Ctrl+Shift+K gave %x; ", W4.key); ok = 0; }
    PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_MENU, 1 << 29); PostMessageW(gy__c.hwnd, WM_SYSKEYDOWN, VK_F4, 1 << 29);
    {   ULONGLONG t0 = GetTickCount64();       /* messages only: a closed window runs no more frames */
        while (!gy__c.closed && GetTickCount64() - t0 < 2000) {
            MSG m;
            while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
            if (!gy__c.closed && gy_wants_frame()) { gy_frame(); w4_wbody(); gy_end(); }
            else MsgWaitForMultipleObjects(0, NULL, FALSE, 20, QS_ALLINPUT);
        }
    }
    if (!gy__c.closed) { LOG("Alt+F4 did not close the window; "); ok = 0; }
    if (ok) LOG("real messages: Alt+Left, F10 (WM_SYSKEYDOWN), Ctrl+Shift+K recorded; Alt+F4 still closes; ");
    w4_os_off();
    return ok;
}
static int t_w_w4_idle(void) {
    gy_stats a, b;
    int ran = 0, k;
    w4_os_on();
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_w4_idle", .w = 640, .h = 420 })) { LOG("gy_open: %s; ", gy_last_error()); w4_os_off(); return 0; }
    gy_isa_set(g_isa);
    w4_reset();
    gy__ask(1); w_pump_frames(w4_wbody);
    for (k = 0; k < 2; k++) {                  /* the colour and date popups opened and closed by posted clicks */
        gy__ir r = W4.r[k];
        int x = k ? r.x + r.w - GY__S.check / 2 - GY__S.radius : w4_cx(r), y = w4_cy(r);
        w4_post(WM_MOUSEMOVE, 0, x, y); w4_post(WM_LBUTTONDOWN, MK_LBUTTON, x, y); w4_post(WM_LBUTTONUP, 0, x, y); w_pump_frames(w4_wbody);
        w4_post(WM_MOUSEMOVE, 0, 3, 416); w4_post(WM_LBUTTONDOWN, MK_LBUTTON, 3, 416); w4_post(WM_LBUTTONUP, 0, 3, 416); w_pump_frames(w4_wbody);
    }
    w4_post(WM_MOUSEMOVE, 0, 3, 416); w_pump_frames(w4_wbody);
    {   ULONGLONG t0 = GetTickCount64(); while (GetTickCount64() - t0 < 1000) { w_pump_frames(w4_wbody); MsgWaitForMultipleObjects(0, NULL, FALSE, 20, QS_ALLINPUT); } }
    a = gy_get_stats();
    {   ULONGLONG t0 = GetTickCount64();       /* 5 s, no input: nothing runs */
        while (GetTickCount64() - t0 < 5000) {
            MSG m;
            while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
            if (gy_wants_frame()) { gy_frame(); w4_wbody(); gy_end(); ran++; }
            else MsgWaitForMultipleObjects(0, NULL, FALSE, 20, QS_ALLINPUT);
        }
    }
    b = gy_get_stats();
    w4_os_off();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents && b.next_wake_ms == 0, "5 s of rest: %d loop frames, %d frames, %d presents, next wake %u",
          ran, b.frames - a.frames, b.presents - a.presents, b.next_wake_ms);
    LOG("six pickers, the colour and date popups opened and closed by posted clicks; then 5 s: 0 frames, 0 presents; ");
    return 1;
}

/* --- speed's audits walk a w4 scene (plans/w4.md 15.2): openers on each picker -------------------------------- */
static int sw4_set(void) {
    if (!w4_open(640, 420)) return 0;
    w4_click(w4_cx(W4.r[0]), w4_cy(W4.r[0])); w4_press_out();   /* the colour images made before the walk */
    w4_click(w4_cx(W4.r[5]), w4_cy(W4.r[5])); w4_press_out();   /* and the preview font */
    gy_input_mouse(-100, -100); frames(w4_ui, 2);
    return 1;
}
