/* a11y tests: accessibility basics without UI Automation (included by gytest.c): Windows' Text size in the
   scale, the caret's blink time and width from Windows, the hidden system caret. Every OS call is a stub here;
   no setting of the PC is read (but for one registry read, which only looks) and none is changed */

static char ay_buf[64];
static gy_textdoc ay_doc;
static char ay_text[256];
static int ay_which;                            /* 0 a field, 1 a text box, 2 a read-only field, 3 no edit box */
static HWND ay_fake;                            /* set: the frame ends as a window's would (the caret path) */
static gy__ir ay_r;
static void ay_scene(void) {
    gy_begin();
    gy_button("Before");
    if (ay_which == 0) gy_field("F##ay", ay_buf, 64, 0, NULL);
    else if (ay_which == 1) gy_textbox("T##ay", &ay_doc, 100, 0);
    else if (ay_which == 2) gy_field("F##ay", ay_buf, 64, GY_FIELD_READONLY, NULL);
    ay_r = gy__c.last;
    gy_button("After");
    if (ay_fake) { gy__c.hwnd = ay_fake; gy_end(); gy__c.hwnd = NULL; }
    else gy_end();
}
static void ay_tick(int ms) { g_now += (unsigned)ms; gy_input_time(g_now); ay_scene(); }
static void ay_click(int x, int y) {
    gy_input_mouse(x, y); ay_tick(10);
    gy_input_button(0, 1); ay_tick(10);
    gy_input_button(0, 0); ay_tick(10);
}
static void ay_key(int k) { gy_input_key(k, 1); ay_tick(10); gy_input_key(k, 0); ay_tick(10); }
static int ay_open(int which) {
    gy_shutdown();
    strcpy(ay_buf, "hello");
    memset(&ay_doc, 0, sizeof ay_doc); ay_doc.buf = ay_text; ay_doc.cap = (int)sizeof ay_text; gy_textdoc_set(&ay_doc, "one\ntwo\nthree");
    ay_which = which; ay_fake = NULL;
    if (!open_at(360, 220)) return 0;
    gy_input_mouse(-100, -100); frames(ay_scene, 2);
    return 1;
}
static void ay_focus(void) { ay_click(ay_r.x + ay_r.w / 2, ay_r.y + gy__lineh() / 2 + gy__c.rs.inset); gy_input_mouse(-100, -100); ay_tick(10); }
static int ay_settle(void) {                    /* run the asked-for passes (an off-screen gy_begin takes none) */
    int n = 0;
    while (gy__c.passes > 0 && n++ < 10) { ay_scene(); if (gy__c.passes > 0) gy__c.passes--; }
    return gy__c.passes == 0;
}

/* --- the stubs ------------------------------------------------------------------------------------- */
static UINT ay_pct = 100, ay_blink = 530, ay_cw = 1;
static int ay_n_pct, ay_n_blink, ay_n_cw, ay_spi_ok = 1;
static UINT ay_text_scale(void) { ay_n_pct++; return ay_pct; }
static UINT WINAPI ay_caret_blink(void) { ay_n_blink++; return ay_blink; }
static BOOL WINAPI ay_spi(UINT a, UINT n, PVOID p, UINT w) {
    (void)n; (void)w;
    if (a == SPI_GETCARETWIDTH) { ay_n_cw++; if (!ay_spi_ok) return FALSE; *(DWORD *)p = ay_cw; return TRUE; }
    if (a == SPI_GETHIGHCONTRAST) { ((HIGHCONTRASTW *)p)->dwFlags = 0; return TRUE; }
    return FALSE;
}
static int ay_n_make, ay_n_pos, ay_n_gone, ay_live, ay_cx, ay_cy, ay_bw, ay_bh, ay_bbits, ay_blank, ay_make_ok = 1;
static HWND ay_make_hw, ay_focus_hw;
static BOOL WINAPI ay_caret_create(HWND hw, HBITMAP bm, int w, int h) {
    BITMAP b;
    unsigned char bits[4 * 512];
    int i, n;
    (void)w; (void)h;
    if (!ay_make_ok) return FALSE;
    ay_n_make++; ay_live++; ay_make_hw = hw; ay_cx = ay_cy = -9999;
    memset(&b, 0, sizeof b);
    ay_bw = ay_bh = ay_bbits = 0; ay_blank = 0;
    if (bm && GetObjectW(bm, sizeof b, &b)) {
        ay_bw = b.bmWidth; ay_bh = b.bmHeight; ay_bbits = b.bmBitsPixel;
        memset(bits, 0xFF, sizeof bits);
        n = (int)GetBitmapBits(bm, (LONG)(b.bmWidthBytes * b.bmHeight), bits);
        ay_blank = n > 0;
        for (i = 0; i < n; i++) if (bits[i]) ay_blank = 0;
    }
    return TRUE;
}
static BOOL WINAPI ay_caret_pos(int x, int y) { ay_n_pos++; ay_cx = x; ay_cy = y; return TRUE; }
static BOOL WINAPI ay_caret_destroy(void) { ay_n_gone++; ay_live--; return TRUE; }
static HWND WINAPI ay_get_focus(void) { return ay_focus_hw; }
static void ay_stubs(void) {
    gy__os.text_scale = ay_text_scale; gy__os.caret_blink = ay_caret_blink; gy__os.spi = ay_spi;
    gy__os.caret_create = ay_caret_create; gy__os.caret_pos = ay_caret_pos; gy__os.caret_destroy = ay_caret_destroy;
    gy__os.get_focus = ay_get_focus;
    ay_pct = 100; ay_blink = 530; ay_cw = 1; ay_spi_ok = 1; ay_make_ok = 1;
    ay_n_pct = ay_n_blink = ay_n_cw = ay_n_make = ay_n_pos = ay_n_gone = ay_live = 0;
    ay_fake = NULL; ay_focus_hw = NULL;
}
#define AY_END(ok) do { gy_shutdown(); gy__test_a11y_sys = 0; ay_fake = NULL; gy__os = keep; return (ok); } while (0)
#define AY_CHECK(cond, ...) do { if (!(cond)) { LOG(__VA_ARGS__); LOG("; "); AY_END(0); } } while (0)
static uint32_t *ay_shot(void) {                /* the frame, copied (the caller frees it) */
    size_t n = (size_t)gy_width() * (size_t)gy_height() * 4;
    uint32_t *p = (uint32_t *)malloc(n);
    if (p) memcpy(p, gy_pixels(), n);
    return p;
}
static int ay_same(const uint32_t *a) { return a && !memcmp(a, gy_pixels(), (size_t)gy_width() * (size_t)gy_height() * 4); }
static int ay_lit(void) {                       /* the caret's own pixels: every one the text colour, or none */
    int x, y, n = 0, w = gy__c.car_w, h = gy__c.car_h;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) n += ((gy_pixels()[(gy__c.car_y + y) * gy_width() + gy__c.car_x + x] ^ gy_theme_get()->text) & 0xFFFFFFu) == 0;
    return n == w * h ? 1 : n == 0 ? 0 : -1;
}

/* the defaults: a test build asks Windows nothing, and off screen no caret call is ever made */
static int t_a11y_defaults(void) {
    gy__os_t keep = gy__os;
    gy_shutdown();
    ay_stubs();
    ay_pct = 200; ay_blink = 1000; ay_cw = 4;   /* what "Windows" says: not asked */
    if (!ay_open(0)) AY_END(0);
    AY_CHECK(gy_text_size() == 100 && gy__c.blink_ms == 530 && gy__c.caret_w == 1 && gy__c.a11y == GY_A11Y_ALL && gy_scale() == 1.0f,
             "the defaults: text %d, blink %d, width %d, flags %d, scale %.3f", gy_text_size(), gy__c.blink_ms, gy__c.caret_w, gy__c.a11y, gy_scale());
    gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    AY_CHECK(ay_n_pct + ay_n_blink + ay_n_cw == 0 && gy_text_size() == 100, "a test build asked Windows (%d %d %d)", ay_n_pct, ay_n_blink, ay_n_cw);
    ay_focus();
    AY_CHECK(gy__c.focus && gy__c.car_seen && gy__c.car_w == gy__c.rs.line && gy__c.car_h == gy__lineh(), "the field's caret was not noted: focus %u seen %d w %d h %d",
             gy__c.focus, gy__c.car_seen, gy__c.car_w, gy__c.car_h);
    AY_CHECK(gy__c.car_x == gy__c.ime_x && gy__c.car_y == gy__c.ime_y, "the caret %d,%d is not where the IME is sent %d,%d", gy__c.car_x, gy__c.car_y, gy__c.ime_x, gy__c.ime_y);
    ay_tick(100); ay_tick(600); ay_tick(600);
    AY_CHECK(ay_n_make + ay_n_pos + ay_n_gone == 0 && !gy__c.sc_on, "off screen a caret call was made (%d %d %d)", ay_n_make, ay_n_pos, ay_n_gone);
    {   UINT v = gy__text_scale_reg();          /* the real read (advapi32, loaded at run time): it only looks */
        LOG("off screen: no caret call; Windows not asked; this PC's TextScaleFactor reads %u; ", v);
    }
    AY_END(1);
}

/* Windows' Text size multiplies the font ratio of the scale; read again on WM_SETTINGCHANGE; off with a flag */
static int t_a11y_text_size(void) {
    gy__os_t keep = gy__os;
    uint32_t *base = NULL, *big = NULL;
    int ok = 1, w0;
    gy_shutdown();
    ay_stubs();
    if (!ay_open(0)) AY_END(0);
    base = ay_shot();
    w0 = gy__text_w("hello", NULL);
    gy__test_a11y_sys = 1;
    gy_event(NULL, WM_SETTINGCHANGE, 0, 0);     /* 100: nothing changes, no frame, the same picture */
    if (ok && (gy_wants_frame() || gy_scale() != 1.0f || ay_n_pct != 1)) { LOG("Text size 100 on WM_SETTINGCHANGE: frame %d scale %.3f reads %d; ", gy_wants_frame(), gy_scale(), ay_n_pct); ok = 0; }
    frames(ay_scene, 2);
    if (ok && !ay_same(base)) { LOG("with Text size 100 from Windows the picture differs from the default's; "); ok = 0; }
    ay_pct = 150;
    gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    if (ok && (!gy_wants_frame() || gy_scale() != 1.5f || gy_text_size() != 150)) { LOG("Text size 150: frame %d scale %.3f text %d; ", gy_wants_frame(), gy_scale(), gy_text_size()); ok = 0; }
    if (ok && !ay_settle()) { LOG("Text size 150 did not settle; "); ok = 0; }
    if (ok && gy__text_w("hello", NULL) <= w0) { LOG("the text is no wider at 150 %% (%d, was %d); ", gy__text_w("hello", NULL), w0); ok = 0; }
    gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    if (ok && gy_wants_frame()) { LOG("an unchanged Text size asked for a frame; "); ok = 0; }
    gy_scale_set(2);                            /* the font ratio's factor: it multiplies a fixed scale too */
    if (ok && gy_scale() != 3.0f) { LOG("Text size 150 at a fixed 2.0: scale %.3f, want 3; ", gy_scale()); ok = 0; }
    gy_scale_set(1);
    ay_pct = 200; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    frames(ay_scene, 3);
    big = ay_shot();
    ay_pct = 100; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    gy_font_size(2 * gy_theme_get()->font_px);  /* the same ratio by the app's own font size: the same picture */
    frames(ay_scene, 3);
    if (ok && (gy_scale() != 2.0f || !ay_same(big))) { LOG("Text size 200 is not gy_font_size at twice the theme's (scale %.3f); ", gy_scale()); ok = 0; }
    ay_pct = 200; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    if (ok && gy_scale() != 4.0f) { LOG("Text size 200 with a doubled font: scale %.3f, want 4; ", gy_scale()); ok = 0; }
    gy_font_size(0);
    {   static const UINT bad[5] = { 0, 99, 226, 1000, 0xFFFFFFFFu }, good[3] = { 101, 175, 225 };
        int i;
        for (i = 0; i < 5 && ok; i++) {
            ay_pct = bad[i]; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (gy_text_size() != 100 || gy_scale() != 1.0f) { LOG("TextScaleFactor %u was taken (text %d, scale %.3f); ", bad[i], gy_text_size(), gy_scale()); ok = 0; }
        }
        for (i = 0; i < 3 && ok; i++) {
            ay_pct = good[i]; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (gy_text_size() != (int)good[i] || gy_scale() != (float)good[i] / 100.0f) { LOG("TextScaleFactor %u: text %d, scale %.4f; ", good[i], gy_text_size(), gy_scale()); ok = 0; }
        }
    }
    ay_pct = 175; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    ay_settle(); frames(ay_scene, 2);
    ay_n_pct = 0;
    gy_a11y(GY_A11Y_ALL & ~GY_A11Y_TEXT_SIZE);  /* off: 100 again at once, a frame asked for, Windows no longer asked */
    if (ok && (gy_text_size() != 100 || gy_scale() != 1.0f || !gy_wants_frame() || ay_n_pct != 0)) { LOG("the flag off: text %d scale %.3f frame %d reads %d; ", gy_text_size(), gy_scale(), gy_wants_frame(), ay_n_pct); ok = 0; }
    gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
    if (ok && (ay_n_pct != 0 || gy_scale() != 1.0f)) { LOG("with the flag off Windows' Text size was read (%d); ", ay_n_pct); ok = 0; }
    ay_settle(); frames(ay_scene, 3);
    if (ok && !ay_same(base)) { LOG("with the flag off the picture differs from the default's; "); ok = 0; }
    gy_a11y(GY_A11Y_ALL);
    if (ok && (gy_text_size() != 175 || gy_scale() != 1.75f)) { LOG("the flag on again: text %d scale %.3f; ", gy_text_size(), gy_scale()); ok = 0; }
    {   /* a context made while Windows says 125: its first frame is at 1.25 */
        gy_shutdown();
        ay_pct = 125;
        if (ok && (!open_at(360, 220) || gy_scale() != 1.25f || gy_text_size() != 125)) { LOG("a new context at Text size 125: scale %.3f; ", gy_scale()); ok = 0; }
        if (ok) { frames(ay_scene, 2); if (gy__lineh() <= 0) ok = 0; }
    }
    free(base); free(big);
    if (ok) { LOG("100: the default picture, no frame; 150: scale 1.5 and one frame; x a fixed 2.0 = 3; 200 = gy_font_size x 2 (same picture); "); LOG("0, 99, 226, 1000 refused; flag off: 100, not read; a new context starts at 125; "); }
    AY_END(ok);
}

/* the caret's blink time and width come from Windows; INFINITE is no blink and no frames */
static int t_a11y_caret_look(void) {
    gy__os_t keep = gy__os;
    uint32_t *base[3] = { NULL, NULL, NULL };
    static const int at[3] = { 100, 600, 1100 };
    int ok = 1, i, which;
    gy_shutdown();
    ay_stubs();
    for (which = 0; which < 2 && ok; which++) {
        for (i = 0; i < 3; i++) { free(base[i]); base[i] = NULL; }
        if (!ay_open(which)) AY_END(0);
        ay_focus(); ay_key(GY_KEY_HOME);
        g_now += 5000; gy_input_time(g_now);
        ay_key(GY_KEY_END);                     /* the blink starts again at a move; nothing is drawn after the line's end */
        {   unsigned t0 = g_now - 10;           /* the key's own frame */
            for (i = 0; i < 3; i++) {
                g_now = t0 + (unsigned)at[i]; gy_input_time(g_now); ay_scene(); base[i] = ay_shot();
                if (ok && ay_lit() != (i != 1)) { LOG("box %d, the default blink: at %d ms the caret is %d; ", which, at[i], ay_lit()); ok = 0; }
            }
            gy__test_a11y_sys = 1;
            gy_event(NULL, WM_SETTINGCHANGE, 0, 0);   /* 530 ms and 1 px from Windows: no frame, the same pictures */
            if (ok && (gy__c.passes || ay_n_blink != 1 || ay_n_cw != 1)) { LOG("blink 530 / width 1 from Windows: passes %d, reads %d %d; ", gy__c.passes, ay_n_blink, ay_n_cw); ok = 0; }
            for (i = 0; i < 3; i++) {
                g_now = t0 + (unsigned)at[i]; gy_input_time(g_now); ay_scene();
                if (ok && !ay_same(base[i])) { LOG("box %d: with Windows' 530 ms the picture at %d ms differs; ", which, at[i]); ok = 0; }
            }
            ay_blink = 1000; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (ok && (gy__c.blink_ms != 1000 || !gy__c.passes)) { LOG("blink 1000: %d, passes %d; ", gy__c.blink_ms, gy__c.passes); ok = 0; }
            ay_settle();
            {   static const int t2[4] = { 100, 900, 1100, 2100 }, lit2[4] = { 1, 1, 0, 1 };
                for (i = 0; i < 4; i++) {
                    g_now = t0 + (unsigned)t2[i]; gy_input_time(g_now); ay_scene();
                    if (ok && ay_lit() != lit2[i]) { LOG("box %d, blink 1000: at %d ms the caret is %d; ", which, t2[i], ay_lit()); ok = 0; }
                }
                g_now = t0 + 2300; gy_input_time(g_now); gy__c.anim_on = 0; ay_scene();   /* the next blink is asked for at 3000 */
                if (ok && (!gy__c.anim_on || gy__c.anim_at != t0 + 3000)) { LOG("blink 1000: the next frame at %u, want %u; ", gy__c.anim_at - t0, 3000u); ok = 0; }
            }
            ay_blink = INFINITE; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            ay_settle();
            for (i = 0; i < 8; i++) {
                g_now = t0 + 4000 + (unsigned)i * 333; gy_input_time(g_now); gy__c.anim_on = 0; ay_scene();
                if (ok && (ay_lit() != 1 || gy__c.anim_on)) { LOG("box %d, no blink: at +%d ms the caret is %d, a frame asked %d; ", which, i * 333, ay_lit(), gy__c.anim_on); ok = 0; }
            }
            if (ok && gy__c.blink_ms != 0) { LOG("INFINITE gave blink %d; ", gy__c.blink_ms); ok = 0; }
            ay_blink = 0; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);   /* GetCaretBlinkTime failed: the default */
            if (ok && gy__c.blink_ms != 530) { LOG("a failed GetCaretBlinkTime gave %d; ", gy__c.blink_ms); ok = 0; }
            ay_blink = 5; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (ok && gy__c.blink_ms != 100) { LOG("a 5 ms blink gave %d, want the floor 100; ", gy__c.blink_ms); ok = 0; }
            ay_blink = 530; ay_cw = 3; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            ay_settle();
            g_now = t0 + 2 * 530 * 20 + 100; gy_input_time(g_now); ay_scene();
            if (ok && (gy__c.caret_w != 3 || gy__c.car_w != 3 * gy__c.rs.line || ay_lit() != 1)) { LOG("box %d, width 3: caret_w %d, drawn %d wide, lit %d; ", which, gy__c.caret_w, gy__c.car_w, ay_lit()); ok = 0; }
            ay_cw = 500; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (ok && gy__c.caret_w != 20) { LOG("width 500 gave %d, want the cap 20; ", gy__c.caret_w); ok = 0; }
            ay_cw = 0; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (ok && gy__c.caret_w != 1) { LOG("width 0 gave %d; ", gy__c.caret_w); ok = 0; }
            ay_cw = 3; ay_spi_ok = 0; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            if (ok && gy__c.caret_w != 1) { LOG("a failed SPI_GETCARETWIDTH gave %d; ", gy__c.caret_w); ok = 0; }
            ay_spi_ok = 1; ay_blink = 1000; gy_event(NULL, WM_SETTINGCHANGE, 0, 0);
            ay_n_blink = ay_n_cw = 0;
            gy_a11y(GY_A11Y_ALL & ~GY_A11Y_CARET_LOOK);   /* off: 530 ms and 1 again, Windows not asked */
            if (ok && (gy__c.blink_ms != 530 || gy__c.caret_w != 1 || ay_n_blink + ay_n_cw != 0)) { LOG("the flag off: blink %d width %d reads %d; ", gy__c.blink_ms, gy__c.caret_w, ay_n_blink + ay_n_cw); ok = 0; }
            ay_settle();
            for (i = 0; i < 3; i++) {
                g_now = t0 + 2 * 530 * 40 + (unsigned)at[i]; gy_input_time(g_now); ay_scene();
                if (ok && !ay_same(base[i])) { LOG("box %d: with the flag off the picture at %d ms differs from the default's; ", which, at[i]); ok = 0; }
            }
        }
        gy__test_a11y_sys = 0; ay_stubs();
    }
    for (i = 0; i < 3; i++) free(base[i]);
    if (ok) { LOG("field and text box: 530 ms / 1 px from Windows give the default pictures; 1000 ms blinks at 1000; INFINITE: lit, 0 frames; "); LOG("0 -> 530, 5 -> 100; width 3 draws 3 lines, 500 -> 20, a failed read -> 1; flag off: the default pictures; "); }
    AY_END(ok);
}

/* the hidden system caret: made when a box has the keys and the window the focus, moved only when the place
   changes, gone on blur, with the window's focus, with the flag, at shutdown */
static int t_a11y_system_caret(void) {
    gy__os_t keep = gy__os;
    HWND fake = (HWND)(INT_PTR)0x5150;
    int ok = 1, which, made, pos, gone, x0, y0;
    gy_shutdown();
    ay_stubs();
#define AY_C(cond, ...) do { if (ok && !(cond)) { LOG("box %d: ", which); LOG(__VA_ARGS__); LOG("; "); ok = 0; } } while (0)
    for (which = 0; which < 2 && ok; which++) {
        ay_stubs();
        if (!ay_open(which)) AY_END(0);
        gy__c.test_norender = 1;                /* the frames end as a window's would: nothing is drawn or shown */
        ay_fake = fake; ay_focus_hw = fake;
        frames(ay_scene, 3);
        AY_C(ay_n_make + ay_n_pos + ay_n_gone == 0, "no box has the keys, yet a caret call was made (%d %d %d)", ay_n_make, ay_n_pos, ay_n_gone);
        ay_focus();
        AY_C(ay_n_make == 1 && ay_live == 1 && ay_make_hw == fake, "the box took the keys: %d carets made, %d live, window %p", ay_n_make, ay_live, (void *)ay_make_hw);
        AY_C(ay_bw == gy__c.rs.line && ay_bh == gy__lineh() && ay_bbits == 1 && ay_blank, "its bitmap: %d x %d, %d bit, blank %d; want %d x %d, 1 bit, blank", ay_bw, ay_bh, ay_bbits, ay_blank, gy__c.rs.line, gy__lineh());
        AY_C(ay_cx == gy__c.car_x && ay_cy == gy__c.car_y && ay_cx == gy__c.ime_x && ay_cy == gy__c.ime_y, "the system caret at %d,%d, the box's at %d,%d (IME %d,%d)", ay_cx, ay_cy, gy__c.car_x, gy__c.car_y, gy__c.ime_x, gy__c.ime_y);
        AY_C(ay_cx >= ay_r.x && ay_cx < ay_r.x + ay_r.w && ay_cy >= ay_r.y && ay_cy < ay_r.y + ay_r.h, "the caret %d,%d is outside the box %d,%d %dx%d", ay_cx, ay_cy, ay_r.x, ay_r.y, ay_r.w, ay_r.h);
        ay_key(GY_KEY_HOME);
        pos = ay_n_pos; x0 = ay_cx; y0 = ay_cy;
        {   int i; for (i = 0; i < 12; i++) ay_tick(200); }   /* blinking only: the place is the same */
        AY_C(ay_n_pos == pos && ay_n_make == 1 && ay_n_gone == 0, "12 frames with the caret at rest made calls: pos %d -> %d, made %d, gone %d", pos, ay_n_pos, ay_n_make, ay_n_gone);
        gy_input_char('W'); ay_tick(10);
        AY_C(ay_n_pos == pos + 1 && ay_cx == x0 + gy__text_w("W", NULL) && ay_cy == y0, "a typed W: %d calls more, the caret at %d,%d, want %d,%d", ay_n_pos - pos, ay_cx, ay_cy, x0 + gy__text_w("W", NULL), y0);
        ay_tick(10); ay_tick(10);
        AY_C(ay_n_pos == pos + 1, "the frames after the W moved the caret again (%d calls)", ay_n_pos - pos);
        if (which == 1) {                       /* a text box: down a line is a line lower */
            pos = ay_n_pos; y0 = ay_cy;
            ay_key(GY_KEY_DOWN);
            AY_C(ay_n_pos == pos + 1 && ay_cy == y0 + gy__lineh(), "Down: %d calls, y %d, want %d", ay_n_pos - pos, ay_cy, y0 + gy__lineh());
        }
        /* the window loses the focus: gone at once (no frame); it comes back: there again, at the same place, no frame */
        made = ay_n_make; gone = ay_n_gone; x0 = ay_cx; y0 = ay_cy;
        gy__c.hwnd = fake; ay_focus_hw = NULL;
        gy_event(fake, WM_KILLFOCUS, 0, 0);
        AY_C(ay_n_gone == gone + 1 && ay_live == 0 && !gy__c.sc_on && !gy__c.sc_bmp, "WM_KILLFOCUS: %d destroyed, %d live", ay_n_gone - gone, ay_live);
        gy__c.hwnd = NULL;
        frames(ay_scene, 2);
        AY_C(ay_n_make == made && ay_live == 0, "frames without the window's focus made a caret");
        gy__c.hwnd = fake; ay_focus_hw = fake; gy__c.passes = 0;
        gy_event(fake, WM_SETFOCUS, 0, 0);
        AY_C(ay_n_make == made + 1 && ay_live == 1 && ay_cx == x0 && ay_cy == y0 && gy__c.passes == 0, "WM_SETFOCUS: %d made, at %d,%d (want %d,%d), passes %d", ay_n_make - made, ay_cx, ay_cy, x0, y0, gy__c.passes);
        gy__c.hwnd = NULL;
        /* another line height (a zoom): a new caret of the new size */
        made = ay_n_make; gone = ay_n_gone;
        gy_zoom_set(2); frames(ay_scene, 3);
        AY_C(ay_n_make == made + 1 && ay_n_gone == gone + 1 && ay_live == 1 && ay_bh == gy__lineh() && ay_bw == gy__c.rs.line && ay_blank, "zoom 2: made %d, gone %d, bitmap %d x %d (want %d x %d)", ay_n_make - made, ay_n_gone - gone, ay_bw, ay_bh, gy__c.rs.line, gy__lineh());
        gy_zoom_set(1); frames(ay_scene, 3);
        /* the flag off: gone at once and never made; on again: back with the next frame */
        made = ay_n_make; gone = ay_n_gone;
        gy_a11y(GY_A11Y_ALL & ~GY_A11Y_SYSTEM_CARET);
        AY_C(ay_n_gone == gone + 1 && ay_live == 0, "the flag off: %d destroyed, %d live", ay_n_gone - gone, ay_live);
        frames(ay_scene, 3);
        AY_C(ay_n_make == made, "with the flag off a caret was made");
        gy_a11y(GY_A11Y_ALL); frames(ay_scene, 2);
        AY_C(ay_n_make == made + 1 && ay_live == 1, "the flag on again: %d made", ay_n_make - made);
        /* CreateCaret fails: nothing kept, tried again on the next frame */
        gone = ay_n_gone;
        gy__c.hwnd = fake; ay_focus_hw = NULL; gy_event(fake, WM_KILLFOCUS, 0, 0); ay_focus_hw = fake; gy__c.hwnd = NULL;
        ay_make_ok = 0; frames(ay_scene, 2);
        AY_C(!gy__c.sc_on && !gy__c.sc_bmp && ay_live == 0, "a failed CreateCaret left a caret (%d live)", ay_live);
        ay_make_ok = 1; frames(ay_scene, 1);
        AY_C(gy__c.sc_on && ay_live == 1, "after a failed CreateCaret the next frame made none");
        /* blur: a click on the button takes the keys from the box */
        gone = ay_n_gone;
        ay_click(20, 12);
        AY_C(!gy__c.focus && ay_n_gone == gone + 1 && ay_live == 0, "the box lost the keys (focus %u): %d destroyed, %d live", gy__c.focus, ay_n_gone - gone, ay_live);
        ay_focus();
        AY_C(ay_live == 1, "the box has the keys again, and no caret");
        gone = ay_n_gone;
        gy_shutdown();
        AY_C(ay_n_gone == gone + 1 && ay_live == 0, "gy_shutdown left the caret (%d live)", ay_live);
        AY_C(ay_n_make == ay_n_gone, "%d carets made, %d destroyed", ay_n_make, ay_n_gone);
        ay_fake = NULL;
    }
    /* a read-only field shows no caret: none for Windows either */
    which = 2;
    if (ok) {
        if (!ay_open(2)) AY_END(0);
        gy__c.test_norender = 1; ay_fake = fake; ay_focus_hw = fake;
        made = ay_n_make;
        ay_focus();
        AY_C(gy__c.focus && !gy__c.car_seen && ay_n_make == made, "a read-only field with the keys: seen %d, %d carets made", gy__c.car_seen, ay_n_make - made);
    }
#undef AY_C
    if (ok) { LOG("field and text box: made on focus (blank 1-bit bitmap, line x line height), at the IME's place; 12 frames at rest 0 calls; a typed char 1 call; "); LOG("gone on WM_KILLFOCUS, back on WM_SETFOCUS with no frame; a new size a new caret; flag off; a failed CreateCaret retried; "); LOG("gone on blur and at shutdown; made == destroyed; none for a read-only field; "); }
    AY_END(ok);
}

/* a file dialog opens while a box has the keys: a thread has one caret, and the dialog's edit boxes take it (the
   focus messages that would drop GUICy's are put off while it is open). GUICy gives its own up first, and the
   frame after the dialog makes it again (it once kept thinking it had one: Magnifier lost the caret) */
static void ay_dialog_caret(void) { ay_live = 0; }   /* the dialog's own CreateCaret ends GUICy's */
static int t_a11y_caret_dialog(void) {
    gy__os_t keep = gy__os;
    HWND fake = (HWND)(INT_PTR)0x5153;
    char buf[64];
    int made, gone, r;
    gy_shutdown();
    ay_stubs();
    if (!ay_open(0)) AY_END(0);
    gy__c.test_norender = 1; ay_fake = fake; ay_focus_hw = fake;
    ay_focus();
    AY_CHECK(gy__c.sc_on && ay_live == 1, "the box took the keys, and no system caret");
    made = ay_n_make; gone = ay_n_gone;
    gy__fos.show = f1_show; f1_ret = 1; f1_path = L"C:\\a.txt";
    f1_inside = ay_dialog_caret;
    r = gy_file_open(NULL, buf, sizeof buf);
    f1_inside = NULL;
    AY_CHECK(r == 1 && ay_n_gone == gone + 1 && !gy__c.sc_on && !gy__c.sc_bmp, "the dialog: %d, %d destroyed, caret kept %d", r, ay_n_gone - gone, gy__c.sc_on);
    frames(ay_scene, 2);
    AY_CHECK(ay_n_make == made + 1 && gy__c.sc_on && ay_cx == gy__c.car_x && ay_cy == gy__c.car_y, "after the dialog: %d made, at %d,%d (want %d,%d)", ay_n_make - made, ay_cx, ay_cy, gy__c.car_x, gy__c.car_y);
    LOG("the caret goes before the dialog and comes back with the next frame; ");
    AY_END(1);
}
