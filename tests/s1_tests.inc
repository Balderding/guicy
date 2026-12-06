/* s1_tests.inc - styles (plans/s1-styles-tools.md 1.5, gates 4-6): overrides, the .gys file, high contrast,
   the reset split, font 0's face. Included into gytest.c after d1_tests.inc (stub_spi) and v1_tests.inc (v_scene).
   Every row counts only: no picture golden; pictures are compared with each other by hash */

#ifndef GUICY_NO_STYLES
static uint64_t s1_shot(void) { gy_input_mouse(-100, -100); frames(v_scene, 2); return frame_hash(); }
static char s1_path[MAX_PATH];
static const char *s1_file(const char *name) {
    char d[MAX_PATH];
    snprintf(d, sizeof d, "%s\\work\\tmp", g_root); CreateDirectoryA(d, NULL);
    snprintf(s1_path, sizeof s1_path, "%s\\work\\tmp\\%s", g_root, name);
    return s1_path;
}
static int s1_read(const char *path, char *buf, int cap) {   /* the file's bytes, NUL-ended; -1 when unreadable */
    FILE *f = fopen(path, "rb");
    int n;
    if (!f) return -1;
    n = (int)fread(buf, 1, (size_t)cap - 1, f);
    fclose(f);
    buf[n] = 0;
    return n;
}
/* a style with something in every part of the file */
static void s1_some_style(void) {
    gy_theme t = *gy_theme_get();
    t.accent = gy_premul(0xFFD0A040u); t.radius = 0.2f; t.shadow = gy_premul(0x40000000u);
    gy_theme_set(&t);
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), 0xFF2A2010u);
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BORDER(GY_STATE_HOT), 0xFFF0C060u);
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BORDER_W, 2);
    gy_style_set(GY_CTL_FIELD, GY_PROP_TEXT(GY_STATE_OFF), 0x806A5A3Au);
    gy_style_set(GY_CTL_FIELD, GY_PROP_PAD, 450);
    gy_style_set(GY_CTL_COMBO, GY_PROP_RADIUS, 0);
    gy_style_set(GY_CTL_ACCENT, GY_PROP_ALIGN, 0);
    gy_style_set(GY_CTL_TOGGLE, GY_PROP_ON, 0xFF3050A0u);
    gy_style_set(GY_CTL_TILE, GY_PROP_BASE(GY_STATE_NORMAL), 0);   /* 0 is a real value */
}

/* gate 4: save, load: the same table, the same bytes, the same picture */
static int t_s1_round_trip(void) {
    static char a[65536], b[65536];
    gy__style keep;
    gy_theme tk;
    uint64_t h0, h1;
    int na, nb;
    if (!v_open()) return 0;
    s1_some_style();
    CHECK(gy_font_face("Consolas"), "Consolas is not installed: %s", gy_last_error());
    h0 = s1_shot();
    CHECK(gy_style_save(s1_file("s1_a.gys")), "the save failed: %s", gy_last_error());
    na = s1_read(s1_path, a, (int)sizeof a);
    CHECK(na > 0, "the saved file can't be read");
    LOG("%d bytes; ", na);
    keep = gy__c.sty; tk = *gy_theme_get();
    gy_style_clear(); gy_theme_default(); gy_font_face(NULL);
    CHECK(s1_shot() != h0, "the reset changed no pixel");
    CHECK(gy_style_load(s1_path), "its own file was refused: %s", gy_last_error());
    CHECK(!memcmp(&keep, &gy__c.sty, sizeof keep), "the override table differs after the load");
    CHECK(!memcmp(&tk, gy_theme_get(), sizeof tk), "the theme differs after the load");
    CHECK(!strcmp(gy__c.face0, "Consolas"), "the face came back as '%s'", gy__c.face0);
    h1 = s1_shot();
    CHECK(h1 == h0, "the picture differs after the load");
    CHECK(gy_style_save(s1_file("s1_b.gys")), "the second save failed: %s", gy_last_error());
    nb = s1_read(s1_path, b, (int)sizeof b);
    CHECK(na == nb && !memcmp(a, b, (size_t)na), "save, load, save is not byte-equal");
    CHECK(strstr(a, "gys 1\n") == a && strstr(a, "font = Consolas, 15\n") && strstr(a, "button.border_w = 2\n")
          && strstr(a, "field.pad = 0.450\n") && strstr(a, "accent.align = left\n") && strstr(a, "tile.base.normal = #00000000\n")
          && strstr(a, "field.text.off = #6A5A3A80\n") && strstr(a, "theme.shadow = #00000040\n"), "the text is not as written: %.300s", a);
    return 1;
}

/* the parser's rules, one by one */
static int s1_snap_eq(const gy__style *s, const gy_theme *t, const char *face) {
    return !memcmp(s, &gy__c.sty, sizeof *s) && !memcmp(t, gy_theme_get(), sizeof *t) && !strcmp(face, gy__c.face0);
}
static int t_s1_parse(void) {
    static char big[70000];
    uint32_t v;
    gy__style ks;
    gy_theme kt;
    char kf[32];
    if (!v_open()) return 0;
    /* a BOM, CR LF, comments (a # after a space, not a colour right after =), the last key wins, clamps */
    CHECK(gy_style_load_mem("\xEF\xBB\xBF# a style\r\ngys 1\r\nname = Test   # its name\r\nbutton.base.normal = #123   # a comment\r\n"
                            "button.base.normal = #112233\r\nbutton.border_w = 9\r\nbutton.radius = 5\r\nfield.pad = -1\r\n"
                            "combo.align = center\r\ntoggle.align = 2\r\ntheme.radius = 0.5\r\n", -1), "a good file was refused: %s", gy_last_error());
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), &v) && v == 0xFF112233u, "the last key did not win: %08x", v);
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_BORDER_W, &v) && v == 4, "border_w 9 was not clamped to 4: %u", v);
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_RADIUS, &v) && v == 1000, "radius 5 was not clamped to 1 em: %u", v);
    CHECK(gy_style_get(GY_CTL_FIELD, GY_PROP_PAD, &v) && v == 0, "pad -1 was not clamped to 0: %u", v);
    CHECK(gy_style_get(GY_CTL_COMBO, GY_PROP_ALIGN, &v) && v == 1, "center is not 1: %u", v);
    CHECK(gy_style_get(GY_CTL_TOGGLE, GY_PROP_ALIGN, &v) && v == 2, "2 is not right: %u", v);
    CHECK(!gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), &v) && v == 0, "an unset prop reads as set");
    CHECK(gy_theme_get()->radius == 0.5f, "theme.radius was not read");
    CHECK(!strcmp(gy__c.sty.name, "Test"), "the name is '%s'", gy__c.sty.name);
    CHECK(gy__c.sty.val[GY_CTL_BUTTON][GY_PROP_BASE(GY_STATE_NORMAL)] == 0xFF112233u, "the stored colour is not premultiplied as it should be");
    /* unknown keys: skipped, the load succeeds, the first is named */
    gy__c.error[0] = 0;
    CHECK(gy_style_load_mem("gys 2\nbutton.glow = 3\nfrobnicator.base.normal = #fff\nbutton.base.normal = #ffffff\n", -1), "a newer file was refused: %s", gy_last_error());
    CHECK(strstr(gy_last_error(), "button.glow") && !strstr(gy_last_error(), "frobnicator"), "the first unknown key is not named: %s", gy_last_error());
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), &v) && v == 0xFFFFFFFFu, "the known key after the unknown ones was lost");
    CHECK(!gy_style_get(GY_CTL_COMBO, GY_PROP_ALIGN, &v), "a load did not start from no overrides");
    CHECK(gy_theme_get()->radius == gy__theme_builtin()->radius, "a load did not start from the built-in theme");
    /* the version is a whole number >= 1; a tab after the font's comma is a space */
    CHECK(!gy_style_load_mem("gys 0\n", -1) && !gy_style_load_mem("gys -5\n", -1) && !gy_style_load_mem("gys 1.5\n", -1), "a bad version loaded");
    CHECK(gy_style_load_mem("gys 1\nfont = Segoe UI,\t16\n", -1) && gy_theme_get()->font_px == 16, "a tab after the comma was refused: %s", gy_last_error());
    CHECK(gy_style_load_mem("gys 1\n", -1), "a bare file was refused: %s", gy_last_error());
    /* hard errors change nothing */
    ks = gy__c.sty; kt = *gy_theme_get(); strcpy(kf, gy__c.face0);
    CHECK(!gy_style_load_mem("button.base.normal = #fff\n", -1) && s1_snap_eq(&ks, &kt, kf), "a file without the gys line loaded");
    CHECK(!gy_style_load_mem("gys 1\nbutton.base.normal #fff\n", -1) && strstr(gy_last_error(), "line 2"), "a line without = loaded (%s)", gy_last_error());
    CHECK(!gy_style_load_mem("gys 1\ncombo.base.normal = #ff\n", -1) && s1_snap_eq(&ks, &kt, kf), "a bad colour loaded");
    CHECK(!gy_style_load_mem("gys 1\ncombo.radius = wide\n", -1) && s1_snap_eq(&ks, &kt, kf), "a bad number loaded");
    CHECK(!gy_style_load_mem("gys 1\nfont = Segoe UI, big\n", -1) && s1_snap_eq(&ks, &kt, kf), "a bad font size loaded");
    CHECK(!gy_style_load_mem("", -1) && s1_snap_eq(&ks, &kt, kf), "an empty text loaded");
    memset(big, 0, sizeof big);
    strcpy(big, "gys 1\nname = "); memset(big + 13, 'x', 300); strcat(big, "\n");
    CHECK(!gy_style_load_mem(big, -1) && strstr(gy_last_error(), "256") && s1_snap_eq(&ks, &kt, kf), "a 313-byte line loaded (%s)", gy_last_error());
    memset(big, 0, sizeof big);
    strcpy(big, "gys 1\n"); { int i; for (i = 6; i < 66000; i++) big[i] = (i % 40) == 39 ? '\n' : '#'; }
    CHECK(!gy_style_load_mem(big, -1) && strstr(gy_last_error(), "64 KB") && s1_snap_eq(&ks, &kt, kf), "a 66000-byte text loaded (%s)", gy_last_error());
    /* a NUL ends the text (len past it); a # right after = is a colour */
    CHECK(gy_style_load_mem("gys 1\ncheck.on = #102030\n\0this is not a style line", 48), "a NUL did not end the text: %s", gy_last_error());
    CHECK(gy_style_get(GY_CTL_CHECK, GY_PROP_ON, &v) && v == 0xFF102030u, "check.on = #102030 read %08x", v);
    /* the API: out of range is ignored, get gives back the straight value */
    gy_style_set(GY_CTL_COUNT, 0, 1); gy_style_set(0, GY_PROP_COUNT, 1); gy_style_set(-1, 0, 1);
    CHECK(!gy_style_get(GY_CTL_COUNT, 0, &v) && v == 0, "an out-of-range control reads as set");
    gy_style_set(GY_CTL_MENU, GY_PROP_TEXT(GY_STATE_FOCUS), 0x80FF8040u);
    CHECK(gy_style_get(GY_CTL_MENU, GY_PROP_TEXT(GY_STATE_FOCUS), &v) && v == 0x80FF8040u, "get did not give back the straight colour: %08x", v);
    CHECK(gy__c.sty.val[GY_CTL_MENU][GY_PROP_TEXT(GY_STATE_FOCUS)] == gy_premul(0x80FF8040u), "set did not store the premultiplied colour");
    gy_style_unset(GY_CTL_MENU, GY_PROP_TEXT(GY_STATE_FOCUS));
    CHECK(!gy_style_get(GY_CTL_MENU, GY_PROP_TEXT(GY_STATE_FOCUS), &v), "unset left it set");
    return 1;
}

/* review: theme sizes of 0 (from a file, or from gy_theme_set) never reach a divisor: the file clamps them to
   a usable minimum, and gy__resolve keeps every size a widget divides by at least 1 px */
static int z_sel;
static gy_rect z_find;                        /* where the find combo went */
static void s1_zero_scene(void) {
    int first, last, i;
    gy_begin();
    gy_combo_find("Find", &z_sel, "alpha\0beta\0gamma\0delta\0");
    z_find = gy_last_rect();
    gy_scroll_begin("rows", 120);
    gy_scroll_rows(500, &first, &last);
    for (i = first; i <= last; i++) gy_text("row %d", i);
    gy_scroll_end();
    gy_end();
}
static int t_s1_zero_sizes(void) {
    gy_theme t;
    int k;
    if (!open_at(400, 300)) return 0;
    CHECK(gy_style_load_mem("gys 1\ntheme.row_h = 0\ntheme.gap = 0\ntheme.check = 0\ntheme.knob = 0\ntheme.track = 0\ntheme.title = 0\n"
                            "theme.scroll = 0\ntheme.split = 0\ntheme.tile_w = 0\ntheme.tile_h = 0\ntheme.button_w = 0\n", -1), "refused: %s", gy_last_error());
    CHECK(gy_theme_get()->row_h == 0.5f && gy_theme_get()->tile_w == 1.0f && gy_theme_get()->gap == 0, "the file's sizes were not clamped to the minimums");
    for (k = 0; k < 2; k++) {                  /* the file's minimums, then a hand-set theme of zeros */
        if (k) {
            t = *gy_theme_get(); t.row_h = t.gap = t.check = t.knob = t.track = t.title = t.scroll = t.split = t.tile_w = t.tile_h = t.button_w = 0;
            gy_theme_set(&t);
            CHECK(GY__S.row_h >= 1 && GY__S.check >= 1 && GY__S.scroll >= 1 && GY__S.title >= 1 && GY__S.knob >= 1, "a 0 size resolved to 0 px");
        }
        gy_input_mouse(-100, -100); frames(s1_zero_scene, 2);
        click_at(s1_zero_scene, (int)(z_find.x + z_find.w - 8), (int)(z_find.y + z_find.h / 2));   /* opens the find list */
        frames(s1_zero_scene, 2);
        CHECK(gy__c.popup_id != 0, "pass %d: the find list did not open", k);
        gy_input_mouse(100, 100); gy_input_wheel(-3); frames(s1_zero_scene, 2);
        gy_input_key(GY_KEY_ESC, 1); s1_zero_scene(); gy_input_key(GY_KEY_ESC, 0); s1_zero_scene();
    }
    return 1;
}

/* gate 5: a fixed-seed run of mutated style texts: no crash, a failed load changes nothing, nothing over the limits */
static int t_s1_fuzz(void) {
    static const char base[] =
        "gys 1\nname = Fuzz\nfont = Segoe UI, 14\ntheme.bg = #1a1408\ntheme.accent = #e0a030\ntheme.radius = 0.15\n"
        "button.base.normal = #2a2010\nbutton.border.hot = #f0c060\nbutton.border_w = 1\nfield.text.off = #6a5a3a\n"
        "toggle.on = #3050a0\ncombo.align = right\nlist.radius = 0.3\ntip.pad = 0.5   # comment\n# a comment line\n";
    static char t[4096];
    gy__style ks;
    gy_theme kt;
    char kf[32];
    unsigned rng = fz_begin("s1_fuzz", 0x51A5EEDu);
    int i, n = QN(3000), ok = 0, bad = 0;
    if (!v_open()) return 0;
    for (i = 0; i < n; i++) {
        int len = (int)sizeof base - 1, k, m;
        memcpy(t, base, sizeof base);
        g_fz_step = i;
        for (m = 1 + (int)((rng = rng * 1664525u + 1013904223u) >> 29); m > 0; m--) {   /* 1..8 mutations */
            unsigned r = rng = rng * 1664525u + 1013904223u;
            int at = len ? (int)((r >> 8) % (unsigned)len) : 0;
            static const char pick[] = "#=.,\n\r 0123456789abcdefxyzF\t-";
            switch ((r >> 4) & 7) {
            case 0: t[at] = pick[(r >> 20) % (sizeof pick - 1)]; break;                     /* a byte changed */
            case 1: if (len < (int)sizeof t - 300) { memmove(t + at + 1, t + at, (size_t)(len - at + 1)); t[at] = pick[(r >> 20) % (sizeof pick - 1)]; len++; } break;
            case 2: if (len > 0) { memmove(t + at, t + at + 1, (size_t)(len - at)); len--; } break;   /* a byte gone */
            case 3: t[at] = (char)(r >> 24); break;                                          /* any byte (a NUL ends the text) */
            case 4: len = at; t[len] = 0; break;                                             /* cut short */
            case 5: if (len < (int)sizeof t - 300) { for (k = 0; k < 270; k++) t[len++] = 'q'; t[len] = 0; } break;   /* a long last line */
            case 6: if (len < (int)sizeof t - 40) { const char *x = "\nbutton.radius = 99999999999\n"; memcpy(t + len, x, strlen(x) + 1); len += (int)strlen(x); } break;
            default: if (len < (int)sizeof t - 40) { const char *x = "\nfont = A Face That Does Not Exist, 7\n"; memcpy(t + len, x, strlen(x) + 1); len += (int)strlen(x); } break;
            }
        }
        ks = gy__c.sty; kt = *gy_theme_get(); strcpy(kf, gy__c.face0);
        if (gy_style_load_mem(t, len)) {
            int c, p;
            ok++;
            for (c = 0; c < GY_CTL_COUNT; c++) for (p = 0; p < GY_PROP_COUNT; p++) {
                uint32_t v;
                if (!gy_style_get(c, p, &v) || p < GY_PROP_BORDER_W || p == GY_PROP_ON) continue;
                CHECK(v <= (p == GY_PROP_BORDER_W ? 4u : p == GY_PROP_RADIUS ? 1000u : p == GY_PROP_PAD ? 2000u : 2u),
                      "s1_fuzz seed %08x step %d: control %d prop %d = %u is over its range", g_fz_seed, i, c, p, v);
            }
            CHECK(gy_theme_get()->font_px >= 6 && gy_theme_get()->font_px <= 72, "s1_fuzz seed %08x step %d: font size %d", g_fz_seed, i, gy_theme_get()->font_px);
        } else {
            bad++;
            CHECK(s1_snap_eq(&ks, &kt, kf), "s1_fuzz seed %08x step %d: a failed load changed the style (%s)", g_fz_seed, i, gy_last_error());
        }
        if (i % 64 == 0) { gy_begin(); v_body(); gy_end(); }
    }
    LOG("%d texts: %d loaded, %d refused; ", n, ok, bad);
    CHECK(ok > 0 && bad > 0, "the fuzz did not reach both outcomes");
    g_fz_name = NULL;
    return 1;
}

/* gate 6: high contrast suspends the overrides; they come back when it goes off */
static int t_s1_contrast(void) {
    gy__os_t keep = gy__os;
    uint64_t plain, styled, hc_plain, hc_styled, back;
    if (!v_open()) return 0;
    gy__os.spi = stub_spi; stub_hc_on = 0; gy__contrast_check();
    plain = s1_shot();
    s1_some_style();
    gy_theme_default();                        /* only the overrides differ from plain */
    styled = s1_shot();
    CHECK(styled != plain, "the overrides changed no pixel");
    stub_hc_on = 1; gy__contrast_check();
    hc_styled = s1_shot();
    gy_style_clear();
    hc_plain = s1_shot();
    CHECK(hc_styled == hc_plain, "an override showed while high contrast was on");
    s1_some_style(); gy_theme_default();
    stub_hc_on = 0; gy__contrast_check();
    back = s1_shot();
    CHECK(back == styled, "the overrides did not come back when high contrast went off");
    gy__os = keep;
    return 1;
}

/* a set override changes the picture, and unset brings it back byte-equal: every control, one prop at a time */
static void s1_all_body(void) {
    static int on = 1, ch = 1, sel = 1, chip = 0, radio = 1, sw = 1;
    static float fv = 0.4f, lo = 0.2f, hi = 0.8f;
    static char ed[32] = "text";
    static const char *const chips[] = { "One", "Two" };
    static const float half[2] = { 0.5f, -1 };
    static gy_column cols[2] = { { "Name", 80, 0, 0, 0 }, { "Size", 60, 0, 0, 0 } };
    static gy_table tb;
    static int tb_made;
    int r;
    if (!tb_made) { gy_table_init(&tb, cols, 2, 3, 0); tb_made = 1; }
    gy_section("Section");
    gy_text("plain text");
    gy_row(2, half); gy_button("Button"); gy_button_accent("Accent");
    gy_row(2, half); gy_check("Check", &ch); gy_radios(chips, 2, &radio);
    gy_row(2, half); gy_button_toggle("Toggle", &on); gy_switch("Switch", &sw);
    gy_row(2, half); gy_chips(chips, 2, &chip); gy_link("A link");
    gy_slider("Slider", &fv, 0, 1);
    gy_range("Range", &lo, &hi, 0, 1, 0);
    gy_progress(0.5f);
    gy_combo("Combo", &sel, "A\0B\0C\0");
    gy_edit("Edit", ed, sizeof ed);
    gy_number("Number", &fv, 0.1f, 0, 1);
    gy_table_begin("tbl", &tb, 90);
    for (r = tb.first; r <= tb.last; r++) { gy_table_row(r); if (gy_table_cell()) gy_table_text("row %d", r); if (gy_table_cell()) gy_table_text("%d", r * 7); }
    gy_table_end();
    gy_scroll_begin("sc", 60); for (r = 0; r < 12; r++) gy_text("line %d", r); gy_scroll_end();
    gy_disable_begin(); gy_button("Off"); gy_disable_end();
}
static void s1_all_scene(void) { gy_begin(); s1_all_body(); gy_end(); }
static uint64_t s1_all_shot(void) { gy_input_mouse(-100, -100); frames(s1_all_scene, 2); return frame_hash(); }
static int t_s1_set_unset(void) {
    static const int props[] = { GY_PROP_BASE(GY_STATE_NORMAL), GY_PROP_BORDER(GY_STATE_NORMAL), GY_PROP_TEXT(GY_STATE_NORMAL),
                                 GY_PROP_TEXT(GY_STATE_OFF), GY_PROP_BORDER_W, GY_PROP_RADIUS, GY_PROP_ON };
    static const int ctls[] = { GY_CTL_DEFAULT, GY_CTL_BUTTON, GY_CTL_ACCENT, GY_CTL_TOGGLE, GY_CTL_CHECK, GY_CTL_SLIDER, GY_CTL_PROGRESS,
                                GY_CTL_COMBO, GY_CTL_FIELD, GY_CTL_LIST };
    uint64_t plain, h;
    int i, j, changed = 0, tried = 0;
    if (!open_at(420, 720)) return 0;
    plain = s1_all_shot();
    for (i = 0; i < (int)(sizeof ctls / sizeof ctls[0]); i++) {
        int any = 0;
        for (j = 0; j < (int)(sizeof props / sizeof props[0]); j++) {
            int p = props[j];
            uint32_t v = p == GY_PROP_BORDER_W ? 3 : p == GY_PROP_RADIUS ? 0 : 0xFF3060C0u;
            gy_style_set(ctls[i], p, v);
            h = s1_all_shot();
            tried++;
            if (h != plain) { changed++; any = 1; }
            gy_style_unset(ctls[i], p);
            h = s1_all_shot();
            CHECK(h == plain, "control %d prop %d: unset did not bring the picture back", ctls[i], p);
        }
        CHECK(any, "control %d: no prop changed a pixel", ctls[i]);
    }
    LOG("%d of %d single overrides changed the picture; ", changed, tried);
    /* every prop of every control at once, then gy_style_clear */
    for (i = 0; i < GY_CTL_COUNT; i++) for (j = 0; j < GY_PROP_COUNT; j++)
        gy_style_set(i, j, j == GY_PROP_BORDER_W ? 1 : j == GY_PROP_RADIUS ? 100 : j == GY_PROP_PAD ? 300 : j == GY_PROP_ALIGN ? 2 : 0xFF406080u + (uint32_t)j);
    CHECK(s1_all_shot() != plain, "a full style changed no pixel");
    gy_style_clear();
    CHECK(s1_all_shot() == plain, "gy_style_clear did not bring the picture back");
    return 1;
}

/* the reset split: gy_style_clear drops only the overrides, gy_theme_default only the app's theme */
static int t_s1_reset_split(void) {
    gy_theme t;
    uint32_t v;
    if (!v_open()) return 0;
    t = *gy_theme_get(); t.accent = GY_RGB(10, 20, 30); t.gap = 0.5f;
    gy_theme_set(&t);
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), 0xFF102030u);
    gy_style_clear();
    CHECK(gy_theme_get()->accent == GY_RGB(10, 20, 30) && gy_theme_get()->gap == 0.5f, "gy_style_clear changed the theme");
    CHECK(!gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), &v), "gy_style_clear left an override");
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), 0xFF102030u);
    gy_theme_default();
    CHECK(!memcmp(gy_theme_get(), gy__theme_builtin(), sizeof(gy_theme)), "gy_theme_default did not bring back the built-in theme");
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_HOT), &v) && v == 0xFF102030u, "gy_theme_default dropped an override");
    return 1;
}

/* font 0's face: an installed one is used, a missing or too long one falls back to Segoe UI with a reason */
static int t_s1_font_face(void) {
    uint64_t plain, cons, back;
    if (!v_open()) return 0;
    plain = s1_shot();
    CHECK(gy_font_face("Consolas") == 1, "Consolas was refused: %s", gy_last_error());
    cons = s1_shot();
    CHECK(cons != plain, "Consolas changed no pixel");
    gy__c.error[0] = 0;
    CHECK(gy_font_face("GUICy No Such Face 7") == 0, "a missing face was taken");
    CHECK(strstr(gy_last_error(), "Segoe UI") != NULL, "no reason in gy_last_error: '%s'", gy_last_error());
    CHECK(gy__c.face0[0] == 0, "the face is '%s', not Segoe UI", gy__c.face0);
    back = s1_shot();
    CHECK(back == plain, "the fallback is not Segoe UI's picture");
    CHECK(gy_font_face("A Face Name Longer Than Thirty-One Bytes") == 0 && gy__c.face0[0] == 0, "a 40-byte face was taken");
    CHECK(gy_font_face(NULL) == 1 && s1_shot() == plain, "NULL is not Segoe UI");
    CHECK(gy_font_face("Consolas") == 1 && s1_shot() == cons, "Consolas a second time differs");
    CHECK(gy_font_face("Segoe UI") == 1 && gy__c.face0[0] == 0 && s1_shot() == plain, "Segoe UI by name differs");
    return 1;
}

/* w081: a # that starts a value is a colour only when one follows; a face with , or # is refused; a save goes
   through <path>.tmp (none left behind, a failed replace keeps the old file); tabs in the gys line */
static int t_s1_w081(void) {
    static char got[4096];
    char tmp[MAX_PATH + 8], ro[MAX_PATH];
    uint32_t v;
    FILE *f;
    if (!v_open()) return 0;
    /* item 1: "# x" and "#zz" after = are comments (an empty value), "#abc" is a colour */
    CHECK(gy_style_load_mem("gys 1\nname = # x\n", -1) && gy__c.sty.name[0] == 0, "name = # x read '%s'", gy__c.sty.name);
    CHECK(gy_style_load_mem("gys 1\nname = #zz top\n", -1) && gy__c.sty.name[0] == 0, "name = #zz top read '%s'", gy__c.sty.name);
    CHECK(gy_style_load_mem("gys 1\nname = #abc\n", -1) && !strcmp(gy__c.sty.name, "#abc"), "name = #abc read '%s'", gy__c.sty.name);
    CHECK(gy_style_load_mem("gys 1\nname =#12345678\n", -1) && !strcmp(gy__c.sty.name, "#12345678"), "name =#12345678 read '%s'", gy__c.sty.name);
    CHECK(!gy_style_load_mem("gys 1\nbutton.pad = # later\n", -1) && strstr(gy_last_error(), "line 2"), "button.pad = # later loaded (%s)", gy_last_error());
    CHECK(!gy_style_load_mem("gys 1\nbutton.base.normal = #12345\n", -1), "a 5-digit colour loaded");
    CHECK(gy_style_load_mem("gys 1\ntheme.bg = #1a1408 # dark\nbutton.base.normal = #1a1408\n", -1), "a colour was refused: %s", gy_last_error());
    CHECK(gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), &v) && v == 0xFF1A1408u, "the colour read %08x", v);
    /* item 6: tabs in the gys line, and a comment after it */
    CHECK(gy_style_load_mem("gys\t\t1\n", -1), "gys TAB TAB 1 was refused: %s", gy_last_error());
    CHECK(gy_style_load_mem("gys 1 # a comment\n", -1), "gys 1 # a comment was refused: %s", gy_last_error());
    CHECK(gy_style_load_mem("gys 1\ntheme.radius =\t0.5\t\n", -1) && gy_theme_get()->radius == 0.5f, "a number between tabs: %s", gy_last_error());
    /* item 2: a face with , or # is refused and changes nothing */
    CHECK(gy_font_face("Consolas") == 1, "Consolas was refused: %s", gy_last_error());
    CHECK(gy_font_face("Consolas, 9") == 0 && strstr(gy_last_error(), "refused") && !strcmp(gy__c.face0, "Consolas"), "a face with , was taken (%s)", gy_last_error());
    CHECK(gy_font_face("Consolas #x") == 0 && !strcmp(gy__c.face0, "Consolas"), "a face with # was taken");
    gy_font_face(NULL);
    /* item 3: a good save leaves no .tmp; a save that cannot replace the file keeps the old one */
    CHECK(gy_style_save(s1_file("s1_w081.gys")), "the save failed: %s", gy_last_error());
    snprintf(tmp, sizeof tmp, "%s.tmp", s1_path);
    CHECK(GetFileAttributesA(s1_path) != INVALID_FILE_ATTRIBUTES && GetFileAttributesA(tmp) == INVALID_FILE_ATTRIBUTES, "a .tmp was left behind");
    CHECK(!gy_style_save(s1_file("no such folder\\s1_w081.gys")) && strstr(gy_last_error(), "could not create"), "a save into a missing folder: %s", gy_last_error());
    snprintf(ro, sizeof ro, "%s", s1_file("s1_w081_ro.gys"));
    SetFileAttributesA(ro, FILE_ATTRIBUTE_NORMAL);
    f = fopen(ro, "wb"); CHECK(f != NULL, "could not write %s", ro); fputs("old\n", f); fclose(f);
    SetFileAttributesA(ro, FILE_ATTRIBUTE_READONLY);   /* the replace fails: the file must stay as it was */
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BORDER_W, 2);
    {   int saved = gy_style_save(ro), n = s1_read(ro, got, (int)sizeof got);
        snprintf(tmp, sizeof tmp, "%s.tmp", ro);
        SetFileAttributesA(ro, FILE_ATTRIBUTE_NORMAL);
        CHECK(!saved && n == 4 && !strcmp(got, "old\n"), "a failed save changed the file (saved %d, %d bytes)", saved, n);
        CHECK(GetFileAttributesA(tmp) == INVALID_FILE_ATTRIBUTES, "a failed save left its .tmp");
    }
    gy_style_clear();
    return 1;
}
#else
/* GUICY_NO_STYLES: the calls are there and change nothing */
static int t_s1_off(void) {
    uint32_t v;
    if (!v_open()) return 0;
    gy_style_set(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), 0xFF102030u);
    CHECK(!gy_style_get(GY_CTL_BUTTON, GY_PROP_BASE(GY_STATE_NORMAL), &v) && v == 0, "a compiled-out override reads as set");
    CHECK(!gy_style_load_mem("gys 1\n", -1) && strstr(gy_last_error(), "GUICY_NO_STYLES"), "a compiled-out load did not say why");
    return 1;
}
#endif
