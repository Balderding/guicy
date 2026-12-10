/* q1: the library fixes from the review rounds (tools/rounds): each test fails on the code before its fix */

/* the int widgets keep an app value a float can't hold, and INT_MAX stays INT_MAX */
static int q1_v[4];
static void q1_int_scene(void) {
    gy_begin();
    gy_slider_i("s", &q1_v[0], 0, 2147483647);
    gy_number_i("n", &q1_v[1], 0, 2147483647);
    gy_spin_i("p", &q1_v[2], 1, 0, 2147483647);
    gy_field_int("f", &q1_v[3], 0, 2147483647);
    gy_end();
}
static int t_q1_int_exact(void) {
    int i;
    gy_shutdown();
    if (!open_at(400, 300)) return 0;
    gy_input_mouse(-100, -100);
    for (i = 0; i < 4; i++) q1_v[i] = 16777217;   /* 2^24 + 1: a float rounds it to 2^24 */
    frames(q1_int_scene, 3);
    for (i = 0; i < 4; i++) CHECK(q1_v[i] == 16777217, "int widget %d changed 16777217 to %d just by being shown", i, q1_v[i]);
    for (i = 0; i < 4; i++) q1_v[i] = 2147483647;
    frames(q1_int_scene, 3);
    for (i = 0; i < 4; i++) CHECK(q1_v[i] == 2147483647, "int widget %d changed INT_MAX to %d", i, q1_v[i]);
    CHECK(gy__f2i(2147483648.0f, 0, 2147483647) == 2147483647 && gy__f2i(-5.0f, 0, 10) == 0 && gy__f2i(4.6f, 0, 10) == 5
          && gy__f2i(-4.6f, -10, 10) == -5, "gy__f2i rounds and holds the value in [lo, hi]");
    return 1;
}

/* NULL from the app: an error, not a crash */
static int t_q1_null(void) {
    gy_theme t;
    gy_shutdown();
    CHECK(gy_open(NULL) == 0 && strstr(gy_last_error(), "NULL"), "gy_open(NULL): \"%s\"", gy_last_error());
    if (!open_at(200, 100)) return 0;
    t = *gy_theme_get();
    gy_theme_set(NULL);
    CHECK(!memcmp(&t, gy_theme_get(), sizeof t) && strstr(gy_last_error(), "NULL"), "gy_theme_set(NULL): \"%s\"", gy_last_error());
    return 1;
}

/* a dash far under a pixel returns (t stopped moving: a hang), with a bounded number of dashes */
static void q1_dash_scene(void) { gy_begin(); gy_canvas_dash(0, 10, 300, 10, 1, 1e-6f, GY_RGB(255, 255, 255)); gy_end(); }
static int t_q1_dash(void) {
    gy_shutdown();
    if (!open_at(320, 40)) return 0;
    frames(q1_dash_scene, 2);
    CHECK(gy__c.ninst < 20000, "a tiny dash drew %d instances", gy__c.ninst);
    return 1;
}

/* ids pushed past 32: their pops come first, so the outer scope's id stays */
static int t_q1_ids(void) {
    int i, d;
    gy_shutdown();
    if (!open_at(200, 100)) return 0;
    gy_begin();
    gy_id_push(7);
    for (i = 0; i < 40; i++) gy_id_push(i);
    for (i = 0; i < 40; i++) gy_id_pop();
    d = gy__c.id_depth;
    gy_id_pop();
    gy_end();
    CHECK(d == 1 && gy__c.id_over == 0, "after 41 pushes and 40 pops the depth is %d (1 wanted)", d);
    CHECK(strstr(gy_last_error(), "32 deep") != NULL, "the overflow set no error: \"%s\"", gy_last_error());
    return 1;
}

/* GDI objects: a rescale and a shutdown free every font (one leaked per rescale, still selected into the dc) */
static void q1_gdi_text(void) { gy_begin(); gy_text("GDI"); gy_end(); }
static int t_q1_gdi(void) {
    DWORD g0, g1;
    int i;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    frames(q1_gdi_text, 2);
    gy_shutdown();
    g0 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (i = 0; i < 10; i++) {
        if (!open_at(300, 200)) return 0;
        gy_scale_set(1.5f); frames(q1_gdi_text, 2);
        gy_scale_set(1.25f); frames(q1_gdi_text, 2);
        gy_scale_set(1.0f); frames(q1_gdi_text, 2);
        gy_shutdown();
    }
    g1 = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    CHECK(g1 <= g0, "GDI objects went from %lu to %lu over 10 opens with 3 rescales each", (unsigned long)g0, (unsigned long)g1);
    return 1;
}

/* --- round 2: each fails on the code before its fix --------------------------------------------- */

/* a paste past 255 bytes into a one-line field: cut on a character boundary (200 x U+00E9 gave 127 and a lone 0xC3) */
static char q2_pbuf[1024];
static void q2_paste_scene(void) { gy_begin(); gy_edit("paste", q2_pbuf, sizeof q2_pbuf); gy_end(); }
static int t_q2_paste_utf8(void) {
    char big[401];
    int i, n;
    gy_shutdown();
    if (!open_at(300, 60)) return 0;
    for (i = 0; i < 200; i++) { big[2 * i] = (char)0xC3; big[2 * i + 1] = (char)0xA9; }
    big[400] = 0;
    q2_pbuf[0] = 0;
    gy_clipboard_set(big);
    frames(q2_paste_scene, 1);
    gy__c.focus = gy__id("paste"); frames(q2_paste_scene, 1);
    key(q2_paste_scene, GY_MOD_CTRL, 'V');
    n = (int)strlen(q2_pbuf);
    CHECK(n > 0 && n % 2 == 0, "the paste kept %d bytes (a character cut in half)", n);
    for (i = 0; i < n; i += 2) CHECK((unsigned char)q2_pbuf[i] == 0xC3 && (unsigned char)q2_pbuf[i + 1] == 0xA9, "byte %d is not a whole U+00E9", i);
    LOG("%d whole characters pasted; ", n / 2);
    return 1;
}

/* a one-line field's caret inside a character snaps back to its start (as the text box's) */
static char q2_cbuf[64];
static void q2_caret_scene(void) { gy_begin(); gy_edit("caret", q2_cbuf, sizeof q2_cbuf); gy_end(); }
static int t_q2_caret_cs(void) {
    gy__st *st;
    gy_shutdown();
    if (!open_at(300, 60)) return 0;
    strcpy(q2_cbuf, "a\xc3\xa9" "b");
    frames(q2_caret_scene, 1);
    gy__c.focus = gy__id("caret"); frames(q2_caret_scene, 1);
    st = gy__state(gy__id("caret"));
    st->i0 = st->i1 = 2;                       /* between U+00E9's two bytes */
    gy_input_char('x');
    frames(q2_caret_scene, 1);
    CHECK(!strcmp(q2_cbuf, "ax\xc3\xa9" "b"), "typing at a caret inside a character gave \"%s\"", q2_cbuf);
    return 1;
}

/* "%d" of a value past int's range: held at INT_MAX / INT_MIN (a cast was undefined: 3e9 showed -2147483648) */
static int t_q2_numfmt(void) {
    char b[64];
    volatile double z = 0;
    gy__numfmt(b, sizeof b, "%d", 3e9, "%.2f");
    CHECK(!strcmp(b, "2147483647"), "3e9 as %%d: \"%s\"", b);
    gy__numfmt(b, sizeof b, "%d", -3e9, "%.2f");
    CHECK(!strcmp(b, "-2147483648"), "-3e9 as %%d: \"%s\"", b);
    gy__numfmt(b, sizeof b, "%d", 1e300, "%.2f");
    CHECK(!strcmp(b, "2147483647"), "1e300 as %%d: \"%s\"", b);
    gy__numfmt(b, sizeof b, "%d", z / z, "%.2f");
    CHECK(!strcmp(b, "0"), "NaN as %%d: \"%s\"", b);
    gy__numfmt(b, sizeof b, "%d", -2.6, "%.2f");
    CHECK(!strcmp(b, "-3"), "-2.6 as %%d: \"%s\"", b);
    return 1;
}

/* typed characters are Unicode scalar values: no surrogate half, nothing past U+10FFFF; WM_CHAR pairs
   surrogates, drops a lone low half and a high half not followed by its low one */
static int t_q2_chars(void) {
    LRESULT res;
    gy_shutdown();
    if (!open_at(200, 60)) return 0;
    gy__c.nchars = 0;
    gy_input_char(0xD800); gy_input_char(0xDFFF); gy_input_char(0x110000); gy_input_char(0x1F600);
    CHECK(gy__c.nchars == 1 && gy__c.chars[0] == 0x1F600, "gy_input_char kept %d characters (1 wanted, U+1F600)", gy__c.nchars);
    gy__c.nchars = 0; gy__c.surrogate = 0;
    gy__handle(NULL, WM_CHAR, 0xD83D, 0, &res); gy__handle(NULL, WM_CHAR, 'a', 0, &res);   /* a stale high half, then a */
    gy__handle(NULL, WM_CHAR, 0xDE00, 0, &res);                                            /* a lone low half */
    gy__handle(NULL, WM_CHAR, 0xD83D, 0, &res); gy__handle(NULL, WM_CHAR, 0xDE00, 0, &res);  /* a pair: U+1F600 */
    CHECK(gy__c.nchars == 2 && gy__c.chars[0] == 'a' && gy__c.chars[1] == 0x1F600 && !gy__c.surrogate,
          "WM_CHAR gave %d characters: %x %x (a, 1F600 wanted)", gy__c.nchars, gy__c.chars[0], gy__c.chars[1]);
    gy__c.nchars = 0;
    {   char u[8]; int n = gy__utf8_put(u, 0xD800);
        CHECK(n == 3 && (unsigned char)u[0] == 0xEF && (unsigned char)u[1] == 0xBF && (unsigned char)u[2] == 0xBD, "a surrogate half went out as %d bytes, not U+FFFD", n);
    }
    return 1;
}

/* a long IME commit arrives whole (it was cut at 64 characters, and past 128 UTF-16 units read nothing) */
static char q2_ibuf[1024];
static void q2_ime_scene(void) { gy_begin(); gy_edit("ime", q2_ibuf, sizeof q2_ibuf); gy_end(); }
static int t_q2_ime_long(void) {
    static WCHAR w[200];
    gy__os_t keep;
    int i, ok;
    gy_shutdown();
    if (!open_at(300, 60)) return 0;
    for (i = 0; i < 197; i++) w[i] = 0x65E5;   /* 197 CJK characters, then U+1F600 as a pair: 199 units, 198 characters */
    w[197] = 0xD83D; w[198] = 0xDE00; w[199] = 0;
    q2_ibuf[0] = 0;
    frames(q2_ime_scene, 1);
    gy__c.focus = gy__id("ime"); frames(q2_ime_scene, 1);
    keep = gy__os;
    gy__os.imm_get = ime_get; gy__os.imm_release = ime_release; gy__os.imm_str = ime_str;
    gy__os.imm_comp_win = ime_comp_win; gy__os.imm_cand_win = ime_cand_win;
    ime_result = w; ime_comp = NULL;
    ok = gy__ime(NULL, WM_IME_COMPOSITION, 0x0800);
    gy__os = keep; ime_result = NULL;
    CHECK(ok, "the commit was not taken");
    frames(q2_ime_scene, 1);
    CHECK(strlen(q2_ibuf) == 197 * 3 + 4, "the commit of 198 characters gave %d bytes (%d wanted)", (int)strlen(q2_ibuf), 197 * 3 + 4);
    CHECK(!strcmp(q2_ibuf + 197 * 3, "\xf0\x9f\x98\x80"), "the last character is not U+1F600");
    /* the composition's caret inside a pair: before the pair, not reset to 0 */
    {   static const WCHAR c[3] = { 'a', 0xD83D, 0xDE00 };
        gy__ime_text(c, 3, 0, 2);
        CHECK(gy__c.ime_cur == 1, "a caret inside a surrogate pair went to byte %d (1 wanted)", gy__c.ime_cur);
        gy__c.ime[0] = 0;
    }
    return 1;
}

/* number fields' typing slots: a field gone while it had the keys keeps a slot; the next field to get the
   keys takes that stale slot, not the one of a field still holding typed text */
static int q2_ns_mode;
static float q2_nv[4];
static void q2_ns_scene(void) {
    gy_begin();
    if (q2_ns_mode) gy_field_float("A", &q2_nv[0], 0, 1000, "%.0f");
    gy_field_float("C", &q2_nv[2], 0, 1000, "%.0f");   /* drawn before B: it takes its slot first */
    gy_field_float("B", &q2_nv[1], 0, 1000, "%.0f");
    gy_field_float("X", &q2_nv[3], 0, 1000, "%.0f");
    gy_end();
}
static int t_q2_numslots(void) {
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    gy_input_mouse(-100, -100);
    q2_nv[0] = q2_nv[1] = q2_nv[2] = q2_nv[3] = 7;
    q2_ns_mode = 1;
    frames(q2_ns_scene, 1);
    gy__c.focus = gy__id("X"); frames(q2_ns_scene, 2);   /* X: slot 0 */
    gy__c.focus = gy__id("A"); frames(q2_ns_scene, 2);   /* A: slot 1 (X lets 0 go later in that frame) */
    CHECK(gy__numslot(gy__id("A")) == 1, "A is in slot %d (1 wanted: the scene is not as planned)", gy__numslot(gy__id("A")));
    q2_ns_mode = 0; frames(q2_ns_scene, 1);             /* A gone while typing: its slot stays */
    gy__c.focus = gy__id("B"); frames(q2_ns_scene, 1);   /* B: slot 0 */
    gy_input_char('4'); gy_input_char('2'); frames(q2_ns_scene, 1);
    CHECK(gy__numslot(gy__id("B")) == 0 && strstr(gy__c.numtype[0], "42"), "B typed \"%s\" in slot %d", gy__c.numtype[0], gy__numslot(gy__id("B")));
    gy__c.focus = gy__id("C"); frames(q2_ns_scene, 2);   /* C takes A's stale slot; B's text is taken on leaving */
    CHECK(q2_nv[1] != 7, "B lost its typed text (value still %g)", (double)q2_nv[1]);
    LOG("B's typed text became %g; ", (double)q2_nv[1]);
    return 1;
}

/* gy_scroll_rows past 2^31 px: the content height and the rows shown in int64 (int overflowed) */
static int q2_first, q2_last;
#define Q2_ROWS 200000000
static void q2_rows_scene(void) {
    int i;
    gy_begin();
    gy_scroll_begin("rows", 200);
    gy_scroll_rows(Q2_ROWS, &q2_first, &q2_last);
    for (i = q2_first; i <= q2_last && i < q2_first + 40; i++) gy_text("row");
    gy_scroll_end();
    gy_end();
}
static int t_q2_scroll_rows(void) {
    gy__st *st;
    gy_shutdown();
    if (!open_at(300, 300)) return 0;
    gy_input_mouse(-100, -100);
    frames(q2_rows_scene, 2);
    st = gy__state(gy__id("rows"));
    CHECK(q2_first == 0 && st->f1 > 2.2e9f, "at the top: first row %d, content %g px", q2_first, (double)st->f1);
    st->f0 = st->f1 - st->f2;                  /* to the end */
    frames(q2_rows_scene, 2);
    st = gy__state(gy__id("rows"));
    CHECK(q2_last >= Q2_ROWS - 64 && q2_first > Q2_ROWS - 200 && q2_first <= q2_last,
          "at the end: rows %d..%d of %d", q2_first, q2_last, Q2_ROWS);
    LOG("content %g px; at the end rows %d..%d; ", (double)st->f1, q2_first, q2_last);
    return 1;
}

/* the tile loader: a line ending in "\x" reads nothing past its 0 (the next page is no-access here); it opens floating
   tiles with t4_open_ex, so overlay builds only */
#ifndef GUICY_NO_OVERLAY
static int t_q2_tile_x(void) {
    static const char *const L[] = { "gy2:v1:[A\\x", "gy2:v1:[Picker];F10,10,300,200@H1.000:1+0{\\x" };
    char *page = (char *)VirtualAlloc(NULL, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    DWORD old;
    int i;
    if (!page) { LOG("VirtualAlloc failed; "); return 0; }
    if (!VirtualProtect(page + 4096, 4096, PAGE_NOACCESS, &old)) { VirtualFree(page, 0, MEM_RELEASE); LOG("VirtualProtect failed; "); return 0; }
    if (!t4_open_ex(900, 600, "Picker;A;B", "gy2:v1:H0.500([Picker],[A|B])")) { VirtualFree(page, 0, MEM_RELEASE); return 0; }
    for (i = 0; i < 2; i++) {
        size_t n = strlen(L[i]) + 1;
        char *s = page + 4096 - n;             /* its 0 is the page's last byte */
        memcpy(s, L[i], n);
        CHECK(!gy_tiles_load(s), "the line %s loaded", L[i]);
    }
    VirtualFree(page, 0, MEM_RELEASE);
    return 1;
}
#endif

/* the glyph table full: the spare slot is not stored in a font's ASCII cache; a long probe is no atlas reset */
static void q2_glyph_scene(void) { gy_begin(); gy_text("Glyphs"); gy_end(); }
static int t_q2_glyphs(void) {
    int i, slot;
    uint32_t key;
    gy__glyph *g;
    gy_shutdown();
    if (!open_at(200, 60)) return 0;
    frames(q2_glyph_scene, 2);
    /* a long probe that finds its key: no reset */
    key = (uint32_t)(GY__ICON_FONT - 1) << 21 | 0x4E00;
    slot = (int)((key * 2654435761u) & (GY__GLYPH_SLOTS - 1));
    gy__atlas_reset(); gy__c.pk.atlas_reset = 0;
    for (i = 0; i < 300; i++) gy__c.glyphs[(slot + i) & (GY__GLYPH_SLOTS - 1)].key = 0xFFFF0000u + (uint32_t)i;   /* keys nobody asks for */
    gy__c.glyphs[(slot + 300) & (GY__GLYPH_SLOTS - 1)].key = key;
    g = gy__slot(key);
    CHECK(g->key == key && !gy__c.pk.atlas_reset, "a hit 300 slots along set the atlas reset");
    /* full: the spare comes back and stays out of the ASCII cache */
    for (i = 0; i < GY__GLYPH_SLOTS; i++) gy__c.glyphs[i].key = 0xFF000000u + (uint32_t)i;
    gy__ascii_clear();
    g = gy__glyph_get(0, 'Q');
    CHECK(g < gy__c.glyphs || g >= gy__c.glyphs + GY__GLYPH_SLOTS, "a full table gave a table slot");
    CHECK(gy__c.fonts[0].ascii['Q'] == 0, "the spare went into the ASCII cache as %d", gy__c.fonts[0].ascii['Q']);
    CHECK(gy__c.pk.atlas_reset, "a full table did not ask for an atlas reset");
    frames(q2_glyph_scene, 2);                 /* the reset: drawing works again */
    CHECK(gy__c.fonts[0].ascii['G'] > 0, "after the reset 'G' is not cached");
    return 1;
}

/* a combo (and a split button) with no items: the open list is not of negative height */
static int q2_combo_sel, q2_combo_h;
static void q2_combo_scene(void) {
    gy_begin();
    gy_combo("empty", &q2_combo_sel, "");
    q2_combo_h = gy__c.nblock_cur ? gy__c.block_cur[gy__c.nblock_cur - 1].h : -12345;
    gy_end();
}
static int t_q2_combo_empty(void) {
    gy_theme t;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    t = *gy_theme_get();
    t.gap = 1.5f; t.radius = 0.1f;             /* a gap far over twice the radius */
    gy_theme_set(&t);
    gy_input_mouse(-100, -100);
    frames(q2_combo_scene, 1);
    gy__c.popup_id = gy__id("empty"); gy__c.popup_kind = GY__POP_COMBO;
    frames(q2_combo_scene, 1);
    CHECK(gy__c.popup_id == gy__id("empty") || q2_combo_h != -12345, "the list did not open");
    CHECK(q2_combo_h >= 0, "the empty list is %d px high", q2_combo_h);
    return 1;
}

/* q3: round 3's library fixes */

/* a scroll region past 2^31 px: the wheel still moves it (the offset was a float: 256 px steps there) */
static int q3_first, q3_last;
#define Q3_ROWS 80000000
static void q3_rows_scene(void) {
    int i;
    gy_begin();
    gy_scroll_begin("rows", 200);
    gy_scroll_rows(Q3_ROWS, &q3_first, &q3_last);
    for (i = q3_first; i <= q3_last && i < q3_first + 40; i++) gy_text("row");
    gy_scroll_end();
    gy_end();
}
static int t_q3_scroll_wheel(void) {
    int k, f0, f1;
    gy_shutdown();
    if (!open_at(300, 300)) return 0;
    gy_input_mouse(50, 50);
    frames(q3_rows_scene, 2);
    gy__state(gy__id("rows"))->f0 = 2.3e9f;   /* deep in the rows */
    frames(q3_rows_scene, 2);
    f0 = q3_first;
    for (k = 0; k < 5; k++) { gy_input_wheel(-1); q3_rows_scene(); }
    q3_rows_scene();                           /* the rows follow a frame after the wheel */
    f1 = q3_first;
    CHECK(f1 > f0 + 5, "five wheel notches down at 2.3e9 px: first row %d -> %d", f0, f1);
    for (k = 0; k < 5; k++) { gy_input_wheel(1); q3_rows_scene(); }
    q3_rows_scene();
    CHECK(q3_first == f0, "five notches back up: first row %d, not %d", q3_first, f0);
    LOG("first row %d -> %d -> %d; ", f0, f1, q3_first);
    return 1;
}

/* the calendar at its ends: weekdays stay right at 1601-01, the cells past 9999-12-31 are blank */
static gy_date q3_d;
static int q3_cal_flags;
static void q3_cal_scene(void) { gy_begin(); gy_date_pick("##q3cal", &q3_d, q3_cal_flags); gy_end(); }
static int t_q3_cal_ends(void) {
    const gy_test_text *t;
    int n, i, k = -1, one = -1, mo = -1, n31 = 0;
    gy_shutdown();
    if (!open_at(800, 600)) return 0;
    gy_input_mouse(-100, -100);
    q3_d = (gy_date){ 1601, 1, 1 }; q3_cal_flags = GY_DATE_INLINE | GY_DATE_SUNDAY;
    frames(q3_cal_scene, 3);
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) {
        if (mo < 0 && !strcmp(t[i].s, "Mo")) mo = i;
        if (mo >= 0 && one < 0 && i > mo && !strcmp(t[i].s, "1")) one = i;
    }
    CHECK(mo >= 0 && one >= 0, "no \"Mo\" or no \"1\" in the 1601-01 calendar");
    CHECK(((t[one].r.x + t[one].r.w / 2) - (t[mo].r.x + t[mo].r.w / 2)) * ((t[one].r.x + t[one].r.w / 2) - (t[mo].r.x + t[mo].r.w / 2)) < 36.0f,
          "1601-01-01 (a Monday) is drawn at x %.0f, the Mo column at %.0f", (double)(t[one].r.x + t[one].r.w / 2), (double)(t[mo].r.x + t[mo].r.w / 2));
    gy_shutdown();
    if (!open_at(800, 600)) return 0;
    gy_input_mouse(-100, -100);
    q3_d = (gy_date){ 9999, 12, 1 }; q3_cal_flags = GY_DATE_INLINE;
    frames(q3_cal_scene, 3);
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) if (!strcmp(t[i].s, "31")) { n31++; k = i; }
    CHECK(n31 == 1, "9999-12's grid shows \"31\" %d times (once wanted)", n31);
    for (one = -1, i = 0; i < n; i++) if (!strcmp(t[i].s, "30")) one = i;   /* Dec 30, a Thursday: the cell beside the 31st */
    CHECK(one >= 0, "no \"30\" in 9999-12");
    {   float dx = t[k].r.x - t[one].r.x, cx = t[k].r.x + t[k].r.w / 2 + dx, cy = t[k].r.y + t[k].r.h / 2;   /* the cell after the 31st */
        gy_input_mouse((int)(cx * gy_scale()), (int)(cy * gy_scale()));
        q3_d = (gy_date){ 9999, 12, 1 };
        q3_cal_scene(); gy_input_button(0, 1); q3_cal_scene(); gy_input_button(0, 0); q3_cal_scene();
        CHECK(dx > 0 && q3_d.y == 9999 && q3_d.m == 12 && q3_d.d == 1, "a click past 9999-12-31 picked %d-%d-%d (cell %.0f)", q3_d.y, q3_d.m, q3_d.d, (double)dx);
    }
    return 1;
}

/* gy_date_range with a year past int's room in the old compare: no swap, nothing out of order */
static int t_q3_date_range(void) {
    gy_shutdown();
    if (!open_at(300, 300)) return 0;
    gy__c.error[0] = 0;
    gy_date_range((gy_date){ 2000, 1, 1 }, (gy_date){ 5000000, 1, 1 });
    CHECK(gy__c.pk.lo.y == 2000 && gy__c.pk.hi.y == 9999, "range lo %d-%d-%d hi %d-%d-%d", gy__c.pk.lo.y, gy__c.pk.lo.m, gy__c.pk.lo.d,
          gy__c.pk.hi.y, gy__c.pk.hi.m, gy__c.pk.hi.d);
    CHECK(!strstr(gy_last_error(), "swapped"), "a right-way-round range said \"%s\"", gy_last_error());
    gy__c.pk.range_set = 0;
    gy_date_range((gy_date){ 2000, 1, 1 }, (gy_date){ -5000000, 1, 1 });
    CHECK(gy__c.pk.lo.y == 1601 && gy__c.pk.hi.y == 2000, "range lo %d hi %d", gy__c.pk.lo.y, gy__c.pk.hi.y);
    gy__c.pk.range_set = 0;
    return 1;
}

/* gy_view_load: whole keys only, and font digits that overflowed an int are refused */
static int t_q3_view_load(void) {
    char b[64];
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    gy_view_load("zoom=1.00;font=4294967308");
    gy_view_save(b, sizeof b);
    CHECK(!gy__c.user_font, "\"font=4294967308\" set the font: %s", b);
    gy_view_load("zoom=1.00;myfont=20");
    gy_view_save(b, sizeof b);
    CHECK(!gy__c.user_font, "\"myfont=20\" set the font: %s", b);
    gy_view_load("zoom=1.00;font=0000000020");
    CHECK(!gy__c.user_font, "\"font=0000000020\" (ten digits) set the font to %d", gy__c.user_font);
    gy_view_load("xzoom=2.00");
    CHECK(gy__c.zoom == 1.0f, "\"xzoom=2.00\" set the zoom to %g", (double)gy__c.zoom);
    gy_view_load("font=20;zoom=1.50");
    CHECK(gy__c.user_font == 20 && gy__c.zoom == 1.5f, "\"font=20;zoom=1.50\": font %d zoom %g", gy__c.user_font, (double)gy__c.zoom);
    gy_view_load("zoom=1.00;font=15");
    return 1;
}

/* NULL from the app: an error, not a crash */
static int q3_sel;
static int t_q3_null(void) {
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    gy__c.error[0] = 0;
    CHECK(!gy_tiles_save(NULL, 100) && strstr(gy_last_error(), "NULL"), "gy_tiles_save(NULL, 100): \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK(!gy_view_save(NULL, 100) && strstr(gy_last_error(), "NULL"), "gy_view_save(NULL, 100): \"%s\"", gy_last_error());
    gy_begin();
    gy__c.error[0] = 0;
    CHECK(!gy_combo("c", &q3_sel, NULL) && strstr(gy_last_error(), "NULL"), "gy_combo(items NULL): \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK(!gy_combo("c2", NULL, "a\0b\0") && strstr(gy_last_error(), "NULL"), "gy_combo(sel NULL): \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    gy_popup_open(NULL);
    CHECK(strstr(gy_last_error(), "NULL") != NULL, "gy_popup_open(NULL): \"%s\"", gy_last_error());
    gy_end();
    return 1;
}
