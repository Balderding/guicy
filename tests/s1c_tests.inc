/* s1c_tests.inc - pixel icons: the one-bit 16 x 16 path, its API and the .gyi text format. Included into
   gytest.c after the other test files (v1_tests.inc's open_at, frames, LOG, CHECK). The pictures use a small
   set of the tests' own icons, loaded from text, so they are the same with and without GUICY_RAYGUI_ICONS. */

/* three icons of the tests' own: a frame with a diagonal, a 2 x 2 checker, an arrow */
static const char S1C_GYI[] =
    "gyi 1\n"
    "# the tests' own icons\n"
    "icon FILE_OPEN own\n"
    "ffff\n8003\n8005\n8009\n8011\n8021\n8041\n8081\n8101\n8201\n8401\n8801\n9001\na001\nc001\nffff\n"
    "icon gear own\n"
    "cccc\ncccc\n3333\n3333\ncccc\ncccc\n3333\n3333\ncccc\ncccc\n3333\n3333\ncccc\ncccc\n3333\n3333\n"
    "icon GY_PIX_HEART raygui-changed\n"
    "0000\n0100\n0380\n07c0\n0fe0\n1ff0\n3ff8\n0380\n0380\n0380\n0380\n0380\n0380\n0380\n0000\n0000\n";

static void s1c_clear(void) { int i; for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) gy_icon_set(i, NULL, 0); }

static void s1c_scene(void) {
    static const float four[4] = { -1, -1, -1, -1 }, two[2] = { -1, -1 }, three[3] = { -1, -1, -1 };
    gy_begin();
    gy_text("Pixel icons at %d %%", (int)(gy_scale() * 100 + 0.5f));
    gy_row(4, four);
    gy_icon(GY_PIX_FILE_OPEN); gy_icon(GY_PIX_GEAR); gy_icon(GY_PIX_HEART); gy_text("beside");
    gy_row(2, two);
    gy_label_icon(GY_PIX_FILE_OPEN, "Open a file"); gy_label_icon(GY_PIX_GEAR, "Settings");
    gy_row(3, three);
    gy_button_pix("Open##s1c", GY_PIX_FILE_OPEN); gy_button_icon("Settings", GY_PIX_GEAR); gy_button_pix("Heart", GY_PIX_HEART);
    gy_row(0, NULL);
    gy_disable_begin(); gy_label_icon(GY_PIX_HEART, "Greyed out"); gy_disable_end();
    gy_canvas_icon(GY_PIX_HEART, 200, 10, 1, GY_RGB(230, 190, 90));
    gy_canvas_icon(GY_PIX_HEART, 220, 10, 2, GY_RGB(230, 190, 90));
    gy_canvas_icon(GY_PIX_HEART, 260, 10, 3, GY_RGB(90, 190, 110));
    gy_end();
}

static int s1c_pix_at(float k) {
    s1c_clear();
    if (gy_icons_load_mem(S1C_GYI, -1) != 3) { LOG("the test set did not load: %s; ", gy_last_error()); return 0; }
    if (!open_at((int)(320 * k), (int)(200 * k))) return 0;
    gy_scale_set(k);
    gy_input_mouse(-100, -100); frames(s1c_scene, 2);
    s1c_clear();
    return 1;
}
static int t_s1c_pix_100(void) { return s1c_pix_at(1.0f); }
static int t_s1c_pix_125(void) { return s1c_pix_at(1.25f); }
static int t_s1c_pix_150(void) { return s1c_pix_at(1.5f); }
static int t_s1c_pix_200(void) { return s1c_pix_at(2.0f); }

static int s1c_bits(const uint16_t *rows) { int i, n = 0; for (i = 0; i < 16; i++) { unsigned v = rows[i]; while (v) { n += v & 1; v >>= 1; } } return n; }
static int s1c_white(int *x0, int *y0, int *x1, int *y1) {   /* pure white pixels in the frame, and their box */
    const uint32_t *p = gy_pixels();
    int x, y, n = 0;
    *x0 = *y0 = 1 << 30; *x1 = *y1 = -1;
    for (y = 0; y < gy_height(); y++)
        for (x = 0; x < gy_width(); x++)
            if ((p[(size_t)y * gy_width() + x] & 0xFFFFFF) == 0xFFFFFF) {
                n++; if (x < *x0) *x0 = x; if (y < *y0) *y0 = y; if (x > *x1) *x1 = x; if (y > *y1) *y1 = y;
            }
    return n;
}
static int s1c_canvas_id;
static void s1c_canvas_scene(void) { gy_begin(); gy_canvas_icon(s1c_canvas_id, 10, 10, 0, 0xFFFFFFFFu); gy_end(); }
static gy_rect s1c_icon_rect;
static int s1c_icon_id;
static void s1c_icon_scene(void) { gy_begin(); gy_icon(s1c_icon_id); s1c_icon_rect = gy_last_rect(); gy_end(); }

/* the multiple is max(1, floor(scale)): every set bit is an m x m square of exactly the colour, nothing else
   drawn; the picture sits centred in a 16-DIP box, which gy_icon keeps */
static int t_s1c_pix_scale(void) {
    static const float ks[6] = { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 3.0f };
    uint16_t rows[16];
    int i, x0, y0, x1, y1;
    s1c_clear();
    CHECK(gy_icons_load_mem(S1C_GYI, -1) == 3, "load: %s", gy_last_error());
    CHECK(gy_icon_get(GY_PIX_GEAR, rows) == GY_PIX_SRC_OWN, "the checker's origin");
    for (i = 0; i < 6; i++) {
        int m = (int)ks[i], n, want = s1c_bits(rows) * m * m;
        if (!open_at(200, 200)) return 0;
        gy_scale_set(ks[i]);
        s1c_canvas_id = GY_PIX_GEAR; frames(s1c_canvas_scene, 2);
        n = s1c_white(&x0, &y0, &x1, &y1);
        CHECK(n == want, "at %.2f: %d white pixels, want %d (multiple %d)", (double)ks[i], n, want, m);
        CHECK(x1 - x0 + 1 == 16 * m && y1 - y0 + 1 == 16 * m, "at %.2f: the picture is %d x %d, want %d", (double)ks[i], x1 - x0 + 1, y1 - y0 + 1, 16 * m);
        CHECK(x0 == (int)(10 * ks[i] + 0.5f) && y0 == x0, "at %.2f: the picture starts at %d,%d", (double)ks[i], x0, y0);
        s1c_icon_id = GY_PIX_GEAR; frames(s1c_icon_scene, 2);
        CHECK(s1c_icon_rect.w > 15.9f && s1c_icon_rect.w < 16.9f, "at %.2f: gy_icon's box is %.2f DIPs wide", (double)ks[i], (double)s1c_icon_rect.w);
        gy_shutdown();
    }
    s1c_clear();
    LOG("multiples 1 1 1 1 2 3 at 100-300 %%; ");
    return 1;
}

/* with no data an icon draws nothing and its box keeps its size (only a build without raygui's data has an
   id with none; with it, a loaded icon taken out shows raygui's again) */
static int t_s1c_pix_empty(void) {
    gy_rect with;
    int x0, y0, x1, y1, n0;
    uint16_t rows[16];
    s1c_clear();
    if (!open_at(200, 100)) return 0;
    gy_scale_set(1);
    s1c_icon_id = GY_PIX_END; frames(s1c_icon_scene, 2);   /* not an icon: surely nothing drawn */
    n0 = gy_get_stats().instances;
    s1c_icon_id = GY_PIX_GEAR; frames(s1c_icon_scene, 2);
#ifndef GUICY_RAYGUI_ICONS
    CHECK(gy_icon_get(GY_PIX_GEAR, rows) == GY_PIX_SRC_NONE, "the default build has data for GEAR");
    CHECK(gy_get_stats().instances == n0, "an icon with no data drew: %d instances, %d with nothing", gy_get_stats().instances, n0);
#endif
    with = s1c_icon_rect;
    CHECK(gy_icons_load_mem(S1C_GYI, -1) == 3, "load: %s", gy_last_error());
    frames(s1c_icon_scene, 2);
    CHECK(gy_get_stats().instances == n0 + 1, "a loaded icon: %d instances, want %d", gy_get_stats().instances, n0 + 1);
    CHECK(with.w == s1c_icon_rect.w && with.h == s1c_icon_rect.h, "the box changed: %.2f x %.2f, then %.2f x %.2f",
          (double)with.w, (double)with.h, (double)s1c_icon_rect.w, (double)s1c_icon_rect.h);
    s1c_clear();
    s1c_icon_id = GY_PIX_END; frames(s1c_icon_scene, 2);   /* not an icon id: nothing, the same box */
    CHECK(s1c_white(&x0, &y0, &x1, &y1) == 0 && with.w == s1c_icon_rect.w, "a bad id drew something or changed the box");
    s1c_icon_id = GY_ICON_SEARCH; frames(s1c_icon_scene, 2);   /* a line icon's id is not a pixel icon */
    CHECK(gy_icon_get(GY_ICON_SEARCH, rows) == GY_PIX_SRC_NONE && gy_icon_set(GY_ICON_SEARCH, rows, GY_PIX_SRC_OWN) == 0, "a line icon id took pixel data");
    return 1;
}

/* the build without GUICY_RAYGUI_ICONS has none of raygui's data; the build with it has every icon, drawn */
static int t_s1c_raygui(void) {
    uint16_t rows[16];
    int i, n = 0, x0, y0, x1, y1, lit;
    s1c_clear();
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) if (gy_icon_get(i, rows)) n++;
#ifndef GUICY_RAYGUI_ICONS
    CHECK(gy_icons_builtin() == 0 && n == 0, "the default build has %d built-in icons (%d with data)", gy_icons_builtin(), n);
    LOG("no built-in icon data, %d names; ", GY_PIX_COUNT);
#else
    CHECK(GY_PIX_COUNT == 256 && gy_icons_builtin() == GY_PIX_COUNT && n == GY_PIX_COUNT, "%d built in, %d with data, %d names", gy_icons_builtin(), n, GY_PIX_COUNT);
    CHECK(gy_icon_get(GY_PIX_FILE_OPEN, rows) == GY_PIX_SRC_RAYGUI && rows[0] == 0 && rows[1] == 0x0FFC && rows[15] == 0, "FILE_OPEN's rows: %04x %04x", rows[0], rows[1]);
    if (!open_at(200, 100)) return 0;
    gy_scale_set(2);
    s1c_canvas_id = GY_PIX_FILE_OPEN; frames(s1c_canvas_scene, 2);
    lit = s1c_white(&x0, &y0, &x1, &y1);
    CHECK(lit == s1c_bits(rows) * 4 && lit > 0, "raygui's FILE_OPEN at 200 %%: %d pixels, want %d", lit, s1c_bits(rows) * 4);
    LOG("%d of raygui's icons built in; FILE_OPEN drawn (%d pixels at 200 %%); ", n, lit);
#endif
    (void)x0; (void)y0; (void)x1; (void)y1; (void)lit;
    return 1;
}

/* names, the .gyi reader (all or nothing), the writer, a round trip and a file */
static int t_s1c_gyi(void) {
    static char a[64 * 1024], b[64 * 1024];
    static const char *bad[] = {
        "gyx 1\nicon GEAR own\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n",          /* not a .gyi */
        "gyi 2\n",                                                                       /* a newer version */
        "gyi 1\nicon GEAR own\n0\n0\n0\n",                                               /* rows missing */
        "gyi 1\nicon GEAR own\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\nzz\n",       /* not hex */
        "gyi 1\nicon GEAR own\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n10000\n",    /* 17 bits */
        "gyi 1\nicon GEAR mine\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n",       /* an unknown origin */
        "gyi 1\nicon FILE_OPEN own\nffff\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\nbad line\n",   /* junk after a good icon */
    };
    uint16_t rows[16];
    char path[MAX_PATH];
    int i, n, la, lb;
    s1c_clear();
    CHECK(gy_icon_find("FILE_OPEN") == GY_PIX_FILE_OPEN && gy_icon_find("gy_pix_file_open") == GY_PIX_FILE_OPEN && gy_icon_find("file_open") == GY_PIX_FILE_OPEN, "find FILE_OPEN");
    CHECK(gy_icon_find("ONE_UP") == GY_PIX_ONE_UP && gy_icon_find("NO_SUCH") == 0 && gy_icon_find("") == 0 && gy_icon_find(NULL) == 0, "find: ONE_UP or a bad name");
    CHECK(!strcmp(gy_icon_name(GY_PIX_FIRST), "FOLDER_FILE_OPEN") && !strcmp(gy_icon_name(GY_PIX_END - 1), "FILETYPE_ICON") && !strcmp(gy_icon_name(5), ""), "names");
    for (i = GY_PIX_FIRST; i < GY_PIX_END; i++) CHECK(gy_icon_find(gy_icon_name(i)) == i, "name %d does not find itself", i);
    for (i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        CHECK(gy_icons_load_mem(bad[i], -1) == -1, "bad text %d loaded", i);
        CHECK(gy_last_error()[0], "bad text %d: no error text", i);
        CHECK(gy_icon_get(GY_PIX_GEAR, rows) == (gy_icons_builtin() ? GY_PIX_SRC_RAYGUI : GY_PIX_SRC_NONE)
              && gy_icon_get(GY_PIX_FILE_OPEN, rows) == (gy_icons_builtin() ? GY_PIX_SRC_RAYGUI : GY_PIX_SRC_NONE), "bad text %d changed an icon", i);
    }
    CHECK(gy_icons_load_mem("gyi 1\r\n# only a comment\r\n\r\n", -1) == 0, "an empty set: %s", gy_last_error());
    CHECK(gy_icons_load_mem("gyi 1\nicon NOT_AN_ICON own\n1\n2\n3\n4\n5\n6\n7\n8\n9\na\nb\nc\nd\ne\nf\n0\n", -1) == 0, "an unknown name is skipped, not loaded");
    CHECK(gy_icons_load_mem(S1C_GYI, 40) == -1, "a cut text loaded");
    CHECK(gy_icons_load_mem(S1C_GYI, -1) == 3, "load: %s", gy_last_error());
    CHECK(gy_icon_get(GY_PIX_HEART, rows) == GY_PIX_SRC_CHANGED && rows[1] == 0x0100 && rows[6] == 0x3ff8, "HEART: origin or rows");
    CHECK(gy_icon_get(GY_PIX_FILE_OPEN, rows) == GY_PIX_SRC_OWN && rows[0] == 0xffff && rows[1] == 0x8003, "FILE_OPEN: origin or rows");
    la = gy_icons_save(a, (int)sizeof a);
    CHECK(la > 0 && la < (int)sizeof a && (int)strlen(a) == la, "save: %d", la);
    CHECK(gy_icons_save(b, 10) == la && strlen(b) == 9, "a short buffer: the length still comes back, the text is cut");
    n = gy_icons_builtin() ? GY_PIX_COUNT : 3;
    s1c_clear();
    CHECK(gy_icons_load_mem(a, la) == n, "its own text: %d icons, want %d (%s)", gy_icons_load_mem(a, la), n, gy_last_error());
    lb = gy_icons_save(b, (int)sizeof b);
    CHECK(la == lb && !memcmp(a, b, (size_t)la), "save, load, save differs");
    snprintf(path, sizeof path, "%s\\work\\tmp\\s1c_icons.gyi", g_root);
    { FILE *f = fopen(path, "wb"); CHECK(f != NULL, "could not write %s", path); fwrite(S1C_GYI, 1, sizeof S1C_GYI - 1, f); fclose(f); }
    s1c_clear();
    CHECK(gy_icons_load(path) == 3, "the file: %s", gy_last_error());
    CHECK(gy_icon_get(GY_PIX_GEAR, rows) == GY_PIX_SRC_OWN && rows[0] == 0xcccc, "the file's GEAR");
    CHECK(gy_icons_load("no such folder\\x.gyi") == -1 && gy_last_error()[0], "a missing file");
    CHECK(gy_icon_set(GY_PIX_GEAR, NULL, 0) == 1 && gy_icon_get(GY_PIX_GEAR, rows) == (gy_icons_builtin() ? GY_PIX_SRC_RAYGUI : GY_PIX_SRC_NONE), "taking one out");
    s1c_clear();
    LOG("save %d bytes; round trip equal; 7 bad texts refused whole; ", la);
    return 1;
}

/* w081: a gyi line with a comment; a text with no NUL in 16 MB is refused whole; a path past MAX_PATH is
   converted (the open fails, not the path); gy_button_pix takes the button style's alignment and pad */
static gy_rect s1c_w_rect;
static float s1c_w_text_x;
static void s1c_w_scene(void) {
    const gy_test_text *t;
    int i, n;
    gy_begin(); gy_button_pix("Wide", GY_PIX_GEAR); s1c_w_rect = gy_last_rect(); gy_end();
    s1c_w_text_x = -1;
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) if (!strcmp(t[i].s, "Wide")) s1c_w_text_x = t[i].r.x;
}
static int t_s1c_w081(void) {
    static char path[1100];
    uint16_t rows[16];
    char *big;
    size_t cap = ((size_t)1 << 24) + 64;
    int r, n;
    float x0;
    s1c_clear();
    /* item 6: "gyi 1 # comment" is a header; other words after it are not */
    CHECK(gy_icons_load_mem("gyi 1 # the tests' icons\n", -1) == 0, "gyi 1 # comment: %s", gy_last_error());
    CHECK(gy_icons_load_mem("gyi 1 x\n", -1) == -1, "gyi 1 x loaded");
    /* item 5: no NUL in the first 16 MB: -1, nothing changed */
    CHECK(gy_icons_load_mem(S1C_GYI, -1) == 3, "load: %s", gy_last_error());
    big = (char *)malloc(cap);
    CHECK(big != NULL, "no memory for 16 MB");
    {   static const char head[] = "gyi 1\nicon GEAR own\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n0\n";   /* would load, if read */
        memcpy(big, head, sizeof head - 1);
        memset(big + sizeof head - 1, '\n', cap - sizeof head); big[cap - 1] = 0;   /* the NUL past 16 MB */
    }
    r = gy_icons_load_mem(big, -1);
    free(big);
    CHECK(r == -1 && strstr(gy_last_error(), "16 MB"), "a text with no NUL in 16 MB: %d (%s)", r, gy_last_error());
    CHECK(gy_icon_get(GY_PIX_GEAR, rows) == GY_PIX_SRC_OWN && rows[0] == 0xcccc, "the refused text changed GEAR");
    s1c_clear();
    /* item 4: a 600-byte path is converted; the file is not there */
    n = snprintf(path, sizeof path, "%s\\work\\tmp\\", g_root);
    while (n < 600) path[n++] = 'a';
    memcpy(path + n, "\\x.gyi", 7);
    CHECK(gy_icons_load(path) == -1 && strstr(gy_last_error(), "could not open"), "a 600-byte path: %s", gy_last_error());
    /* item 7: the label moves with the button style's alignment, the button stays; unset brings it back */
    if (!open_at(400, 100)) return 0;
    gy_scale_set(1);
    gy_input_mouse(-100, -100); frames(s1c_w_scene, 2);
    x0 = s1c_w_text_x;
    CHECK(x0 > 0, "no Wide text drawn");
#ifndef GUICY_NO_STYLES
    {   gy_rect r0 = s1c_w_rect;
        gy_style_set(GY_CTL_BUTTON, GY_PROP_ALIGN, 0);
        frames(s1c_w_scene, 2);
        CHECK(s1c_w_text_x < x0 - 20 && s1c_w_rect.x == r0.x && s1c_w_rect.w == r0.w, "align left: text at %.1f, centred %.1f", (double)s1c_w_text_x, (double)x0);
        gy_style_set(GY_CTL_BUTTON, GY_PROP_ALIGN, 2);
        frames(s1c_w_scene, 2);
        CHECK(s1c_w_text_x > x0 + 20, "align right: text at %.1f, centred %.1f", (double)s1c_w_text_x, (double)x0);
        gy_style_set(GY_CTL_BUTTON, GY_PROP_ALIGN, 0);
        gy_style_set(GY_CTL_BUTTON, GY_PROP_PAD, 2000);   /* 2 em of pad from the left */
        { float left = 0; frames(s1c_w_scene, 2); left = s1c_w_text_x;
          gy_style_unset(GY_CTL_BUTTON, GY_PROP_PAD); frames(s1c_w_scene, 2);
          CHECK(left > s1c_w_text_x + 10, "pad 2 em did not move the label: %.1f vs %.1f", (double)left, (double)s1c_w_text_x); }
        gy_style_unset(GY_CTL_BUTTON, GY_PROP_ALIGN);
        frames(s1c_w_scene, 2);
        CHECK(s1c_w_text_x == x0, "unset did not bring the label back: %.1f, want %.1f", (double)s1c_w_text_x, (double)x0);
    }
#endif
    LOG("gyi comment line; 16 MB with no NUL refused; long path converted; button_pix aligns; ");
    return 1;
}
