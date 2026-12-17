/* light_tests.inc - gy_theme_mode: the built-in light colours, Windows' app mode followed live, the dark title
   bar (plans/research-next.md 2.1 note 4). Included into gytest.c after s1c_tests.inc: it uses the v1 scenes,
   d1's high-contrast stubs and d1_settle, the w1, w3, w4 and t5 contrast scenes, and S1b's Light style and gate.
   No test asks the real DWM about a window or changes a setting: the two OS questions (gy__os_th) are stand-ins,
   and the real ones are only called once each, read-only, to see that they answer. */

static int lt_sys, lt_sys_calls;               /* Windows' app mode as the stand-in tells it; how often it was asked */
static int lt_sys_stub(void) { lt_sys_calls++; return lt_sys; }
static int lt_title_calls, lt_title_last;      /* the title bar: how often DWM was asked, and for what */
static HWND lt_title_hw;
static int lt_title_stub(HWND hw, int dark) { lt_title_calls++; lt_title_last = dark; lt_title_hw = hw; return 1; }
static int lt_fake_hwnd;                       /* a test gave the context a window handle that is no window */
/* a light test: the stand-ins in, and everything it may have left set put back whatever way it ends */
#define LT(name) static int name##_b(void); \
    static int name(void) { \
        int (*s_)(void) = gy__os_th.sys_light; int (*t_)(HWND, int) = gy__os_th.title; gy__os_t keep_ = gy__os; int ok_; \
        gy__os_th.sys_light = lt_sys_stub; gy__os_th.title = lt_title_stub; lt_sys = 0; lt_sys_calls = 0; lt_title_calls = 0; \
        gy__os.spi = stub_spi; gy__os.sys_color = stub_hc_black; stub_hc_on = 0; \
        ok_ = name##_b(); \
        w4_os_off(); gy__os = keep_; gy__os_th.sys_light = s_; gy__os_th.title = t_; gy__test_light = 0; stub_hc_on = 0; \
        if (lt_fake_hwnd) { gy__c.hwnd = NULL; gy__c.attached = 0; lt_fake_hwnd = 0; } \
        return ok_; \
    } \
    static int name##_b(void)
#define LT_COLS (sizeof(gy_color) * GY_COL_COUNT)
static int lt_is_light(void) { return !memcmp(gy_theme_get(), gy__light_cols, LT_COLS); }
static int lt_is_dark(void) { return !memcmp(gy_theme_get(), gy__theme_builtin(), LT_COLS); }
static int lt_sizes_same(const gy_theme *a) {  /* everything after the colours */
    return !memcmp((const char *)a + LT_COLS, (const char *)gy_theme_get() + LT_COLS, sizeof(gy_theme) - LT_COLS);
}

/* --- light_mode: the call itself ---------------------------------------------------------------------------- */
LT(t_light_mode) {
    gy_theme d, t;
    uint64_t dark_pic, light_pic;
    if (!v_open()) return 0;
    gy__contrast_check();
    gy_input_mouse(-100, -100); frames(v_scene, 2);
    dark_pic = frame_hash();
    d = *gy_theme_get();
    CHECK(d1_settle(), "the scene did not settle");
    CHECK(!gy_theme_light() && gy__c.th_mode == GY_THEME_DARK && lt_is_dark(), "a context does not start dark");
    CHECK(gy_theme_mode(GY_THEME_DARK) == 0 && !memcmp(&d, gy_theme_get(), sizeof d) && !gy_wants_frame(), "DARK when it is dark changed something");
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1 && gy_theme_light() == 1, "LIGHT did not say 1");
    CHECK(lt_is_light(), "LIGHT did not put the light colours");
    CHECK(lt_sizes_same(&d), "LIGHT changed a size or the font");
    CHECK(gy_wants_frame(), "LIGHT asked for no frame");
    frames(v_scene, 2); light_pic = frame_hash();
    CHECK(light_pic != dark_pic, "the light picture is the dark one");
    CHECK(d1_settle(), "the light scene did not settle");
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1 && !gy_wants_frame(), "LIGHT again (as an app may call it every frame) asked for a frame");
    CHECK(gy_theme_mode(3) == 1 && strstr(gy_last_error(), "gy_theme_mode") && gy__c.th_mode == GY_THEME_LIGHT && lt_is_light(), "mode 3 was taken");
    CHECK(gy_theme_mode(-1) == 1 && gy__c.th_mode == GY_THEME_LIGHT && !gy_wants_frame(), "mode -1 was taken");
    /* the app's own colour on top stays until dark and light swap; gy_theme_default brings the mode's own back */
    t = *gy_theme_get(); t.accent = GY_RGB(40, 60, 160); t.radius = 0.5f;
    gy_theme_set(&t);
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1 && gy_theme_get()->accent == t.accent, "LIGHT again took the app's colour away");
    lt_sys = 1;
    CHECK(gy_theme_mode(GY_THEME_SYSTEM) == 1 && gy_theme_get()->accent == t.accent, "LIGHT to SYSTEM (light) took the app's colour away");
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1, "back to LIGHT");
    gy_theme_default();
    CHECK(lt_is_light() && lt_sizes_same(&d) && gy_theme_light(), "gy_theme_default in the light mode is not the light theme with the built-in sizes");
    CHECK(gy_theme_mode(GY_THEME_DARK) == 0 && !memcmp(&d, gy_theme_get(), sizeof d), "DARK did not bring the built-in theme back");
    frames(v_scene, 2);
    CHECK(frame_hash() == dark_pic, "dark after light is not the picture from before");
    gy_theme_mode(GY_THEME_LIGHT); frames(v_scene, 2);
    CHECK(frame_hash() == light_pic, "light a second time is another picture");
    gy_theme_mode(GY_THEME_DARK); frames(v_scene, 2);
    LOG("dark, light, dark: the same pictures; sizes and font untouched; a repeated call costs no frame; ");
    return 1;
}

/* --- light_system: Windows' app mode, followed live ---------------------------------------------------------- */
LT(t_light_system) {
    gy_theme d;
    int real;
    if (!v_open()) return 0;
    gy__contrast_check();
    gy_input_mouse(-100, -100); frames(v_scene, 2);
    d = *gy_theme_get();
    CHECK(d1_settle(), "the scene did not settle");
    lt_sys = 1;
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
    CHECK(lt_sys_calls == 0 && lt_is_dark() && !gy_wants_frame(), "in the DARK mode Windows' app mode was asked (%d) or followed", lt_sys_calls);
    lt_sys = 0;
    CHECK(gy_theme_mode(GY_THEME_SYSTEM) == 0 && lt_sys_calls == 1 && lt_is_dark() && !gy_wants_frame(), "SYSTEM on a dark Windows: asked %d time(s)", lt_sys_calls);
    lt_sys = 1;                                /* the user flips Windows to light: only the message with its area name counts */
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"Environment");
    gy_event(NULL, WM_SETTINGCHANGE, SPI_SETWORKAREA, 0);
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSe");
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSetX");
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"");
    CHECK(lt_sys_calls == 1 && lt_is_dark() && !gy_wants_frame(), "an unrelated WM_SETTINGCHANGE was followed (asked %d)", lt_sys_calls);
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
    CHECK(lt_is_light() && gy_theme_light() && lt_sizes_same(&d), "Windows went light and GUICy did not");
    CHECK(gy_wants_frame(), "the flip to light asked for no frame");
    CHECK(d1_settle(), "the light scene did not settle");
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");   /* Windows sends it several times a flip */
    CHECK(lt_is_light() && !gy_wants_frame(), "the second message of one flip cost a frame");
    lt_sys = 0;
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
    CHECK(!memcmp(&d, gy_theme_get(), sizeof d) && !gy_theme_light() && gy_wants_frame(), "Windows went dark and GUICy did not");
    d1_settle();
    /* SYSTEM asked for on a light Windows; then LIGHT and DARK no longer follow */
    gy_theme_mode(GY_THEME_DARK); lt_sys = 1;
    CHECK(gy_theme_mode(GY_THEME_SYSTEM) == 1 && lt_is_light(), "SYSTEM on a light Windows is not light");
    lt_sys = 0;
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1 && lt_is_light(), "LIGHT after SYSTEM");
    {   int calls = lt_sys_calls;
        gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
        CHECK(lt_is_light() && lt_sys_calls == calls, "the LIGHT mode followed Windows"); }
    gy_theme_mode(GY_THEME_DARK);
    frames(v_scene, 2);
    real = gy__sys_light_reg();                /* this PC's own setting, read only (advapi32 at run time): reported */
    CHECK(real == 0 || real == 1, "the registry answer is %d", real);
    LOG("flips followed, one frame each; other messages 0 frames; this PC's app mode (read only): %s; ", real ? "light" : "dark");
    return 1;
}

/* --- light_hc: high contrast wins over the mode -------------------------------------------------------------- */
LT(t_light_hc) {
    gy_theme hc;
    if (!v_open()) return 0;
    gy__contrast_check();
    stub_hc_on = 1; gy__contrast_check();
    hc = *gy_theme_get();
    CHECK(hc.bg == gy__sys(COLOR_WINDOW), "high contrast is not on");
    CHECK(gy_theme_mode(GY_THEME_LIGHT) == 1 && !memcmp(&hc, gy_theme_get(), sizeof hc), "the light mode took the system's colours away");
    stub_hc_on = 0; gy__contrast_check();
    CHECK(lt_is_light(), "high contrast off: the light colours did not show");
    stub_hc_on = 1; gy__contrast_check();
    CHECK(!memcmp(&hc, gy_theme_get(), LT_COLS), "high contrast on again over light");
    gy_theme_default();                        /* the mode's own colours wait under the system's */
    CHECK(!memcmp(&hc, gy_theme_get(), LT_COLS), "gy_theme_default took the system's colours away");
    lt_sys = 0;
    CHECK(gy_theme_mode(GY_THEME_SYSTEM) == 0 && !memcmp(&hc, gy_theme_get(), LT_COLS), "SYSTEM (dark) under high contrast");
    lt_sys = 1;
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
    CHECK(gy_theme_light() && !memcmp(&hc, gy_theme_get(), LT_COLS), "a flip under high contrast showed");
    lt_sys = 0;
    gy_event(NULL, WM_SETTINGCHANGE, 0, (intptr_t)L"ImmersiveColorSet");
    stub_hc_on = 0;
    gy_event(NULL, WM_SETTINGCHANGE, SPI_SETHIGHCONTRAST, 0);
    CHECK(lt_is_dark() && !gy_theme_light(), "high contrast off: the mode's colours (dark by now) did not show");
    gy_theme_mode(GY_THEME_LIGHT);
    stub_hc_on = 1; gy__contrast_check();     /* a hidden tab under high contrast keeps GRAYTEXT, not the light mode's rule */
    gy_shutdown();
    gy__test_light = 1;
    if (!tiles_open(720, 460)) return 0;
    gy__contrast_check();
    {   const gy_test_text *tx;
        int n, i, off = 0;
        gy_input_mouse(30, 245); t_scene(); gy_input_button(0, 1); t_scene();   /* S1b's stack: two tabs in one tile */
        gy_input_mouse(90, 113); t_scene(); gy_input_mouse(90, 115); t_scene(); gy_input_button(0, 0); t_scene();
        gy_input_mouse(-100, -100); frames(t_scene, 2);
        n = gy_test_texts(&tx);
        for (i = 0; i < n; i++) off += tx[i].fg == gy__sys(COLOR_GRAYTEXT);
        CHECK(gy_theme_light() && gy__c.high_contrast && off >= 1, "high contrast over light: %d hidden tab(s) in GRAYTEXT", off);
    }
    LOG("the system's colours stay through LIGHT, SYSTEM, a flip and gy_theme_default; the mode's show when it goes off; ");
    return 1;
}

/* --- light_title: the title bar follows the theme's ground --------------------------------------------------- */
LT(t_light_title) {
    HWND fake = (HWND)(intptr_t)0x4C54;        /* never given to Windows: the stand-in only notes it */
    gy_theme t;
    int real;
    if (!v_open()) return 0;
    gy__contrast_check();
    gy_theme_mode(GY_THEME_LIGHT); gy_theme_mode(GY_THEME_DARK);
    CHECK(lt_title_calls == 0, "DWM was asked with no window");
    gy__c.hwnd = fake; lt_fake_hwnd = 1;
    gy__title_sync();
    CHECK(lt_title_calls == 1 && lt_title_last == 1 && lt_title_hw == fake, "a dark theme's window: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    gy__title_sync();
    t = *gy_theme_get(); t.radius = 0.4f; gy_theme_set(&t);
    CHECK(lt_title_calls == 1, "DWM was asked again with nothing changed (%d)", lt_title_calls);
    gy_theme_mode(GY_THEME_LIGHT);
    CHECK(lt_title_calls == 2 && lt_title_last == 0, "the light mode: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    t = *gy_theme_get(); t.bg = GY_RGB(12, 12, 16); gy_theme_set(&t);   /* an app's own dark ground, by gy_theme_set */
    CHECK(lt_title_calls == 3 && lt_title_last == 1, "the app's own dark ground: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    t.bg = GY_RGB(128, 128, 128); gy_theme_set(&t);   /* mid grey: black text reads better on it, so a light bar */
    CHECK(lt_title_calls == 4 && lt_title_last == 0, "a mid-grey ground: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    gy_theme_default();                        /* the light mode's colours back: still light, no call */
    CHECK(lt_title_calls == 4, "gy_theme_default (light to light) asked DWM");
    stub_hc_on = 1; gy__contrast_check();     /* High Contrast Black: its window colour is dark */
    CHECK(lt_title_calls == 5 && lt_title_last == 1, "high contrast black: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    stub_hc_on = 0; gy__contrast_check();
    CHECK(lt_title_calls == 6 && lt_title_last == 0, "high contrast off, light again: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
#ifndef GUICY_NO_STYLES
    CHECK(gy_style_ready(GY_STYLE_AMBER) && lt_title_calls == 7 && lt_title_last == 1, "the amber style: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    CHECK(gy_style_ready(GY_STYLE_PAPER) && lt_title_calls == 8 && lt_title_last == 0, "the paper style: asked %d time(s), dark %d", lt_title_calls, lt_title_last);
    gy_style_ready(GY_STYLE_DARK);
#else
    gy_theme_mode(GY_THEME_DARK);
#endif
    {   int calls = lt_title_calls;
        gy__c.attached = 1;                    /* the app's own window (gy_attach) is left alone */
        gy_theme_mode(GY_THEME_LIGHT); gy_theme_mode(GY_THEME_DARK);
        CHECK(lt_title_calls == calls, "an attached window's title bar was set");
        gy__c.attached = 0; }
    gy__c.hwnd = NULL; lt_fake_hwnd = 0;
    real = gy__title_dwm(NULL, 1);             /* the real call with no window: DWM refuses, nothing is changed (ntdll's
                                                  version, dwmapi at run time on Windows 11) */
    CHECK(real == 0, "DWM took a NULL window");
    frames(v_scene, 2);
    LOG("asked only when dark and light swap, for gy_open's window only; the real call with no window: refused; ");
    return 1;
}

/* --- light_contrast: every text the light mode draws, 4.5:1 --------------------------------------------------- */
static int lt_scan(const char *scene, int *count, double *worst) {   /* the last frame's texts on what is under each */
    const gy_test_text *t;
    int n = gy_test_texts(&t), i;
    for (i = 0; i < n; i++) {
        gy_color bg = gy_test_text_bg(i);
        double c;
        if (t[i].fg == gy_theme_get()->text_off) continue;   /* disabled text: no limit (WCAG 1.4.3) */
        c = contrast(t[i].fg, bg);
        (*count)++;
        if (c < *worst) *worst = c;
        CHECK(!cr_redish(t[i].fg), "%s: \"%s\" is drawn red", scene, t[i].s);
        CHECK(c >= 4.5, "the light mode, %s: \"%s\" is %.2f:1 (%08x on %08x)", scene, t[i].s, c, (unsigned)t[i].fg, (unsigned)bg);
    }
    return 1;
}
static void lt_stack(void) {                   /* S1b's tile stack (s1b_stack_scene), after tiles_open */
    gy_input_mouse(30, 245); t_scene(); gy_input_button(0, 1); t_scene();
    gy_input_mouse(90, 113); t_scene(); gy_input_mouse(90, 115); t_scene(); gy_input_button(0, 0); t_scene();
    gy_input_mouse(-100, -100); frames(t_scene, 2);
}
LT(t_light_contrast) {
    static const int fg[] = { GY_COL_TEXT, GY_COL_TEXT_DIM, GY_COL_HEADING, GY_COL_GOOD, GY_COL_WARN, GY_COL_BAD };
    static const int bg[] = { GY_COL_BG, GY_COL_PANEL, GY_COL_CARD };
    static const int fill[] = { GY_COL_BUTTON, GY_COL_BUTTON_HOT, GY_COL_BUTTON_DOWN, GY_COL_FIELD, GY_COL_FIELD_HOT, GY_COL_SELECT, GY_COL_TIP };
    const gy_color *c = gy__light_cols;
    double worst = 99, w3worst = 99;
    int i, k, count = 0, pairs = 0;
    /* the palette's own pairs: each text colour on each ground, text on each fill, the text on the accent */
    for (i = 0; i < 6; i++) for (k = 0; k < 3; k++, pairs++)
        CHECK(contrast(c[fg[i]], c[bg[k]]) >= 4.5, "light colour %d on %d is %.2f:1", fg[i], bg[k], contrast(c[fg[i]], c[bg[k]]));
    for (i = 0; i < 7; i++, pairs += 2) {
        CHECK(contrast(c[GY_COL_TEXT], c[fill[i]]) >= 4.5, "light text on fill %d is %.2f:1", fill[i], contrast(c[GY_COL_TEXT], c[fill[i]]));
        CHECK(contrast(c[GY_COL_TEXT_DIM], c[fill[i]]) >= 4.5, "light dim text on fill %d is %.2f:1", fill[i], contrast(c[GY_COL_TEXT_DIM], c[fill[i]]));
    }
    CHECK(contrast(c[GY_COL_ACCENT_TEXT], c[GY_COL_ACCENT]) >= 4.5 && contrast(c[GY_COL_ACCENT_TEXT], c[GY_COL_ACCENT_HOT]) >= 4.5,
          "text on the accent: %.2f:1, hot %.2f:1", contrast(c[GY_COL_ACCENT_TEXT], c[GY_COL_ACCENT]), contrast(c[GY_COL_ACCENT_TEXT], c[GY_COL_ACCENT_HOT]));
    CHECK(contrast(c[GY_COL_BORDER], c[GY_COL_PANEL]) >= 3 && contrast(c[GY_COL_BORDER], c[GY_COL_BG]) >= 3 && contrast(c[GY_COL_ACCENT], c[GY_COL_PANEL]) >= 3
          && contrast(c[GY_COL_ACCENT], c[GY_COL_FIELD]) >= 3, "an edge or the accent is under 3:1 on its ground");
    for (i = 0; i < GY_COL_COUNT; i++) {       /* no red, and no teal (hue 160..200 with some colour in it) */
        int r = (int)(c[i] >> 16 & 255), g = (int)(c[i] >> 8 & 255), b = (int)(c[i] & 255);
        CHECK(!cr_redish(c[i]), "light colour %d is red (%08x)", i, (unsigned)c[i]);
        CHECK(!(g > r + 30 && b > r + 30 && abs(g - b) < 60), "light colour %d is teal (%08x)", i, (unsigned)c[i]);
    }
    CHECK(c[GY_COL_ACCENT] >> 8 & 255 && (c[GY_COL_ACCENT] >> 8 & 255) > (c[GY_COL_ACCENT] >> 16 & 255) + 40 && (c[GY_COL_ACCENT] >> 8 & 255) > (c[GY_COL_ACCENT] & 255) + 40,
          "the light accent is not green (%08x)", (unsigned)c[GY_COL_ACCENT]);
    CHECK((c[GY_COL_BAD] & 255) > (c[GY_COL_BAD] >> 16 & 255) + 40, "the light bad colour is not violet (%08x)", (unsigned)c[GY_COL_BAD]);
    gy__test_light = 1;                        /* every context from here starts in the light mode */
    /* the widget scene, the tile stack (shown and hidden tabs) */
    if (!v_open()) return 0;
    CHECK(gy_theme_light() && lt_is_light(), "the context did not start light");
    gy_input_mouse(-100, -100); frames(v_scene, 2);
    if (!lt_scan("widgets", &count, &worst)) return 0;
    gy_shutdown();
    if (!tiles_open(720, 460)) return 0;
    lt_stack();
    if (!lt_scan("tiles", &count, &worst)) return 0;
    gy_input_mouse(300, 37); frames(t_scene, 2);   /* the strip under the mouse */
    if (!lt_scan("tiles, a tab hot", &count, &worst)) return 0;
    gy_shutdown();
    /* w1: the table (selected, hot and cursor rows, the header) */
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI | GY_TABLE_STRIPES)) return 0;
    if (!w1_contrast_scene("the light mode")) return 0;
    if (!lt_scan("the table", &count, &worst)) return 0;
    gy_shutdown();
    /* w3: the text widgets, a refused number's violet edge */
    if (!open_at(760, 560)) return 0;
    if (!cr_scene("the light mode", &w3worst)) return 0;
    if (!lt_scan("the text widgets", &count, &worst)) return 0;
    gy_shutdown();
    /* w4: the pickers, closed and each one open */
    if (!w4_contrast_all("the light mode", 0)) return 0;
    w4_os_off();
    gy_shutdown();
    /* t5: the attention dot's ring rule, and the strips with the closed strip */
    if (!t5_open()) return 0;
    CHECK((int)GY__S.att_ring == t5_ring_want(), "the light mode's ring is %x, the rule says %x", GY__S.att_ring, t5_ring_want());
    gy_tile_attention("Find", 1); frames(t5_draw, 2);
    if (!lt_scan("the tiles with a dot", &count, &worst)) return 0;
    LOG("warn on card %.2f panel %.2f button %.2f (ring %x); ", contrast(c[GY_COL_WARN], c[GY_COL_CARD]), contrast(c[GY_COL_WARN], c[GY_COL_PANEL]),
        contrast(c[GY_COL_WARN], c[GY_COL_BUTTON]), GY__S.att_ring);
    LOG("%d palette pairs and %d drawn texts in 7 scenes, the weakest drawn %.2f:1 (w3's %.2f:1); no red, no teal; ", pairs + 2, count, worst, w3worst);
    return 1;
}

#ifndef GUICY_NO_STYLES
/* --- light_style: the light mode is the Light ready style, colour for colour and pixel for pixel -------------- */
LT(t_light_style) {
    uint64_t want, got;
    int i, miss = 0, rows = 0, count = 0;
    S1B_NOT_OLD();
    /* one palette, not two */
    if (!v_open()) return 0;
    CHECK(gy_style_ready(GY_STYLE_LIGHT), "%s", gy_last_error());
    CHECK(lt_is_light(), "the Light style's theme colours are not gy_theme_mode's");
    for (i = 0; i < GY_COL_COUNT; i++) CHECK(!s1b_teal(gy__light_cols[i]), "light colour %d is teal by S1b's rule", i);
    /* a style load is a whole look: the mode starts again from DARK */
    gy_theme_mode(GY_THEME_LIGHT);
    CHECK(gy_style_ready(GY_STYLE_PAPER) && !gy_theme_light() && gy__c.th_mode == GY_THEME_DARK, "a style load left the light mode on");
    lt_sys = 1; gy_theme_mode(GY_THEME_SYSTEM);
    CHECK(gy_style_ready(GY_STYLE_DARK) && !gy_theme_light() && gy__c.th_mode == GY_THEME_DARK && !memcmp(gy_theme_get(), gy__theme_builtin(), sizeof(gy_theme)),
          "the Dark style after SYSTEM (light) is not the built-in theme");
    lt_sys = 0;
    /* the gate's pairs in the light mode with no overrides: all but the two hidden-tab rows, which the gate reads
       from the style's props (the mode draws them by its own rule: lt_scan checks those as drawn) */
    gy_theme_mode(GY_THEME_LIGHT);
    for (i = 0; i < GYC_NROWS; i++) {
        gyc_result r = gyc_check(i, 4.5);
        if (r.limit <= 0 || !strncmp(gyc_rows[i].name, "tab text, hidden", 16)) continue;
        rows++;
        if (!r.pass) { miss++; LOG("%s is %.2f:1 (needs %.1f); ", gyc_rows[i].name, r.ratio, r.limit); }
    }
    CHECK(!miss, "%d pair(s) of the contrast gate under the limit in the light mode", miss);
    gy_shutdown();
    /* the three S1b scenes: the style's picture, then the mode's */
    if (!s1b_widgets(GY_STYLE_LIGHT)) return 0;
    want = frame_hash(); gy_shutdown();
    if (!v_open()) return 0;
    gy_theme_mode(GY_THEME_LIGHT); gy_input_mouse(-100, -100); frames(v_scene, 2);
    got = frame_hash();
    CHECK(got == want, "widgets: the mode's picture is not the Light style's");
    if (!s1b_scan(GY_STYLE_LIGHT, "widgets", &count)) return 0;
    gy_shutdown();
    if (!s1b_sheet(GY_STYLE_LIGHT)) return 0;
    want = frame_hash(); gy_shutdown();
    if (!open_at(420, 720)) return 0;
    gy_theme_mode(GY_THEME_LIGHT); gy_input_mouse(-100, -100); frames(s1_all_scene, 2);
    got = frame_hash();
    CHECK(got == want, "every control: the mode's picture is not the Light style's");
    if (!s1b_scan(GY_STYLE_LIGHT, "every control", &count)) return 0;
    gy_shutdown();
    if (!s1b_stack_scene(GY_STYLE_LIGHT)) return 0;
    want = frame_hash(); gy_shutdown();
    if (!tiles_open(720, 460)) return 0;
    gy_theme_mode(GY_THEME_LIGHT); frames(t_scene, 2);
    lt_stack();
    got = frame_hash();
    CHECK(got == want, "tiles: the mode's picture is not the Light style's (its tab texts are style props there)");
    if (!s1b_scan(GY_STYLE_LIGHT, "tiles", &count)) return 0;
    LOG("one palette; %d gate pairs pass with no overrides; 3 scenes equal the Light style's goldens pixel for pixel; %d drawn texts at 4.5:1; ", rows, count);
    return 1;
}
#endif

/* --- light_table: the golden, the w1 table in the light mode (selected rows, a hot row, the cursor ring) ------ */
LT(t_light_table) {
    gy__test_light = 1;
    if (!w1_open(640, 400, 1, 100, GY_TABLE_MULTI | GY_TABLE_STRIPES)) return 0;
    return w1_contrast_scene("the light mode");
}
