/* rel_tests.inc - 1.0 freeze and release (plans/plan-1.0.md 6): the version, the old names, frozen enums, every
   saved format's version header with its 0.9 / 0.10 fixtures, a deterministic fuzzer for each reader, and the
   state text. Included into gytest.c after g2_tests.inc (v1_tests.inc's LOG, CHECK, open_at; g2's scene). */

/* the fuzzer: xorshift32 from a fixed seed, so every run feeds the readers the same bytes */
static uint32_t rel_seed;
static uint32_t rel_rand(void) { uint32_t x = rel_seed; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return rel_seed = x; }
#define REL_ROUNDS 5000
#define REL_CAP 70000
static char rel_in[REL_CAP], rel_a[REL_CAP], rel_b[REL_CAP];
/* one to four edits of base into rel_in (NUL-ended): a byte changed (often to a byte the grammars use), a range cut,
   a byte put in, a piece doubled, or the end cut off */
static void rel_mutate(const char *base) {
    static const char spice[] = "=;:,.()[]{}<>|*#\n\r -+0123456789abcfgkvyHVWPL\x80\xff";
    int n = (int)strlen(base), k, edits = 1 + (int)(rel_rand() % 4);
    if (n > REL_CAP / 2) n = REL_CAP / 2;
    memcpy(rel_in, base, (size_t)n);
    for (k = 0; k < edits; k++) {
        int at = n ? (int)(rel_rand() % (unsigned)n) : 0, op = (int)(rel_rand() % 5), len = 1 + (int)(rel_rand() % 8);
        if (op == 0 && n) rel_in[at] = (rel_rand() & 1) ? spice[rel_rand() % (sizeof spice - 1)] : (char)(rel_rand() & 0xFF);
        else if (op == 1 && n) { if (at + len > n) len = n - at; memmove(rel_in + at, rel_in + at + len, (size_t)(n - at - len)); n -= len; }
        else if (op == 2 && n < REL_CAP / 2 + 64) { memmove(rel_in + at + 1, rel_in + at, (size_t)(n - at)); rel_in[at] = spice[rel_rand() % (sizeof spice - 1)]; n++; }
        else if (op == 3 && n < REL_CAP / 2 && n) { if (at + len > n) len = n - at; memmove(rel_in + at + len, rel_in + at, (size_t)(n - at)); n += len; }
        else if (op == 4) n = at;
        if (!n) break;
    }
    rel_in[n] = 0;
    for (k = 0; k < n; k++) if (!rel_in[k]) rel_in[k] = ' ';   /* a NUL put in would only cut the text short */
}

static int t_rel_version(void) {
    char b[16];
    CHECK(gy_version() == GUICY_VERSION_NUM, "gy_version() %d, the header %d", gy_version(), GUICY_VERSION_NUM);
    snprintf(b, sizeof b, "%d.%d.%d", GUICY_VERSION_MAJOR, GUICY_VERSION_MINOR, GUICY_VERSION_PATCH);
    CHECK(!strcmp(b, GUICY_VERSION), "the numbers %s, the string %s", b, GUICY_VERSION);
    LOG("GUICy %s, gy_version %d; ", GUICY_VERSION, gy_version());
    return 1;
}

/* the old names still compile and are the new functions (GUICY_NO_COMPAT hides them: build.cmd's guicy_nocompat.o) */
static int t_rel_compat(void) {
    int own[1] = { GY_KEYCODE(GY_MOD_CTRL, 'Q') };
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    CHECK(gy_get_stats().frames == gy_stats_get().frames, "gy_get_stats and gy_stats_get differ");
    gy_keys_owned(own, 1); gy_keys_own(own, 1);
    gy_font_size(14); CHECK(gy__c.user_font == 14, "gy_font_size(14): %d", gy__c.user_font);
    gy_font_size_set(0); CHECK(gy__c.user_font == 0, "gy_font_size_set(0): %d", gy__c.user_font);
    CHECK((int (*)(int))gy_render_set == gy_renderer_set, "gy_render_set is not gy_renderer_set");
    CHECK((void (*)(const char *, int, int, float *, const gy_item *))gy_splitn == gy_split_n, "gy_splitn is not gy_split_n");
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(1); gy_tile_user_lock_allow(0);
#endif
    gy_keys_own(NULL, 0);
    LOG("6 old names compile and call the new ones; ");
    return 1;
}

/* a sample of every public enum group, at its 0.10 value: a change shows here before it breaks a saved file or a
   binding */
static int t_rel_enums(void) {
    static const struct { const char *n; int v, want; } E[] = {
        { "GY_KEY_WHEEL", GY_KEY_WHEEL, 0xFF }, { "GY_KEY_NUM0", GY_KEY_NUM0, 0x60 }, { "GY_KEY_ADD", GY_KEY_ADD, 0x6B },
        { "GY_TABLE_MULTI", GY_TABLE_MULTI, 1 }, { "GY_TABLE_NOHEADER", GY_TABLE_NOHEADER, 8 },
        { "GY_TABLE_COLS", GY_TABLE_COLS, 8 }, { "GY_COLUMN_STRETCH", GY_COLUMN_STRETCH, 8 },
        { "GY_PROP_BORDER_W", GY_PROP_BORDER_W, 15 }, { "GY_PROP_COUNT", GY_PROP_COUNT, 20 },
        { "GY_XRAY_ALL", GY_XRAY_ALL, 3 }, { "GY_SCALE_FIXED", GY_SCALE_FIXED, 2 }, { "GY_PIX_FIRST", GY_PIX_FIRST, 0x100 },
        { "GY_ITEM_LOCK", GY_ITEM_LOCK, 1 },
    };
    int i;
    for (i = 0; i < (int)(sizeof E / sizeof E[0]); i++) CHECK(E[i].v == E[i].want, "%s is %d, frozen at %d", E[i].n, E[i].v, E[i].want);
    LOG("%d enum values at their frozen numbers; ", i);
    return 1;
}

static int t_rel_fmt_view(void) {
    int i, ok = 0;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    CHECK(gy_view_load("zoom=1.20;font=16") && gy_zoom() == 1.2f && gy__c.user_font == 16, "the 0.9 line did not load");
    gy_view_save(rel_a, sizeof rel_a);
    CHECK(!strcmp(rel_a, "gyv1;zoom=1.20;font=16"), "1.0 saved %s", rel_a);
    CHECK(gy_view_load("gyv1;zoom=1.50;font=15") && gy_zoom() == 1.5f, "the 1.0 line did not load");
    CHECK(!gy_view_load("gyv2;zoom=2.00") && gy_zoom() == 1.5f, "a gyv2 line loaded");
    CHECK(gy_view_load("gyv1") && gy_zoom() == 1.5f, "a bare gyv1 line");
    rel_seed = 0x5EED0001u;
    for (i = 0; i < REL_ROUNDS; i++) {
        rel_mutate("gyv1;zoom=1.10;font=15");
        ok += gy_view_load(rel_in);
        CHECK(gy_zoom() >= 0.75f && gy_zoom() <= 3.0f && (!gy__c.user_font || (gy__c.user_font >= 6 && gy__c.user_font <= 96)),
              "round %d \"%s\": zoom %g font %d", i, rel_in, (double)gy_zoom(), gy__c.user_font);
    }
    gy_view_load("zoom=1.00;font=0");
    LOG("0.9 and 1.0 lines, gyv2 refused; %d rounds, %d loaded; ", REL_ROUNDS, ok);
    return 1;
}

static int t_rel_fmt_keys(void) {
    int i, ok = 0;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    gy_tile_keys_save(rel_a, sizeof rel_a);
    CHECK(!strncmp(rel_a, "gyk1;", 5), "the 1.0 line starts %.12s", rel_a);
    CHECK(gy_tile_keys_load(rel_a), "the 1.0 line did not load: %s", gy_last_error());
    CHECK(gy_tile_keys_load(rel_a + 5), "the 0.9 line (no gyk1) did not load: %s", gy_last_error());
    CHECK(gy_tile_keys_load("flip=Alt+Shift+F;zoom=Alt+Shift+Z"), "a 0.9 fixture did not load");
    CHECK(!gy_tile_keys_load("gyk2;flip=Alt+F"), "a gyk2 line loaded");
    gy_tile_keys_save(rel_b, sizeof rel_b);
    CHECK(!strcmp(rel_a, rel_b), "a refused gyk2 line changed the keys");
    rel_seed = 0x5EED0002u;
    for (i = 0; i < REL_ROUNDS; i++) {
        rel_mutate(rel_a);
        ok += gy_tile_keys_load(rel_in);
        gy_tile_keys_load(rel_a);
    }
    gy_tile_keys_save(rel_b, sizeof rel_b);
    CHECK(!strcmp(rel_a, rel_b), "the keys did not come back after the fuzz");
    LOG("0.9 and 1.0 lines, gyk2 refused; %d rounds, %d loaded; ", REL_ROUNDS, ok);
    return 1;
}

static int t_rel_fmt_gys(void) {
    int i, w, ok = 0, la;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    for (w = 0; w < GY_STYLE_COUNT; w++)       /* the ready styles: the same text 0.9 shipped */
        CHECK(gy_style_load_mem(gy_style_ready_text(w), -1), "%s did not load: %s", gy_style_ready_name(w), gy_last_error());
    CHECK(gy_style_load_mem("gys 1\nname = Old\ntheme.accent = #4CAF50\nbutton.radius = 0.2\nnew.key = 1\n", -1), "a 0.9 fixture did not load");
    CHECK(gy_style_load_mem("gys 2\nname = Later\nlater.key = 1\n", -1), "a gys 2 file did not load what it can: %s", gy_last_error());   /* 0.8 on: a newer file loads what it can */
    CHECK(!gy_style_load_mem("gys 0\nname = Older\n", -1) && !gy_style_load_mem("name = No header\n", -1), "a file without gys 1 or later loaded");
    CHECK(gy_style_load_mem(gy_style_ready_text(GY_STYLE_COUNT - 1), -1), "the base style");
    la = gy_style_save_mem(rel_a, sizeof rel_a);
    CHECK(la > 0, "the save failed");
    rel_seed = 0x5EED0003u;
    for (i = 0; i < REL_ROUNDS; i++) {
        int r;
        rel_mutate(rel_a);
        r = gy_style_load_mem(rel_in, -1);
        CHECK(r == 0 || r == 1, "round %d returned %d", i, r);
        if (!r) { gy_style_save_mem(rel_b, sizeof rel_b); CHECK(!strcmp(rel_a, rel_b), "round %d: a refused file changed the style", i); }
        else { ok++; gy_style_load_mem(rel_a, -1); }
    }
    gy_style_load_mem(gy_style_ready_text(0), -1);
    LOG("%d ready styles and a 0.9 file, a gys 2 file read as far as it goes; %d rounds, %d loaded, refusals left the style alone; ", GY_STYLE_COUNT, REL_ROUNDS, ok);
    return 1;
}

static int t_rel_fmt_gyi(void) {
    static const char old[] = "gyi 1 # GUICy 0.9\n\nicon FOLDER_FILE_OPEN own\n0\n7FFE\n4002\n4002\n4002\n4002\n4002\n4002\n"
                              "4002\n4002\n4002\n4002\n4002\n4002\n7FFE\n0\n# a later icon this build does not know\n"
                              "icon NOT_AN_ICON_YET own\n" "1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n1\n";
    int i, ok = 0, n;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    CHECK((n = gy_icons_load_mem(old, -1)) == 1, "the 0.9 fixture set %d icons: %s", n, gy_last_error());
    CHECK(gy_icons_load_mem("gyi 2\n", -1) == -1, "a gyi 2 file loaded");
    gy_icons_save(rel_a, sizeof rel_a);
    rel_seed = 0x5EED0004u;
    for (i = 0; i < REL_ROUNDS; i++) {
        rel_mutate(rel_a);
        n = gy_icons_load_mem(rel_in, -1);
        CHECK(n >= -1 && n <= GY_PIX_COUNT, "round %d returned %d", i, n);
        if (n < 0) { gy_icons_save(rel_b, sizeof rel_b); CHECK(!strcmp(rel_a, rel_b), "round %d: a refused file changed the icons", i); }
        else { ok++; for (n = GY_PIX_FIRST; n < GY_PIX_END; n++) gy_icon_set(n, NULL, 0); gy_icons_load_mem(rel_a, -1); }
    }
    for (n = GY_PIX_FIRST; n < GY_PIX_END; n++) gy_icon_set(n, NULL, 0);
    LOG("the 0.9 fixture, gyi 2 refused; %d rounds, %d loaded; ", REL_ROUNDS, ok);
    return 1;
}

static int t_rel_fmt_tiles(void) {
    static const char *const old[] = { "gy2:v1:H0.500([A],[B|C]*1)", "gy2:v1:V0.300([A],H0.500([B],[C]))", "H0.5([A],[B|C])", "[A|B|C]" };
    int i, ok = 0;
    if (!g2_open(720, 460, "A;B;C", NULL)) return 0;
    for (i = 0; i < 4; i++) CHECK(gy_tiles_load(old[i]), "the fixture %s did not load: %s", old[i], gy_last_error());
    CHECK(gy_tiles_load(old[0]), "the base line");
    frames(g2_scene, 2);
    g2_save(rel_a, sizeof rel_a);
    CHECK(!strncmp(rel_a, "gy2:v1:", 7), "saved %s", rel_a);
    rel_seed = 0x5EED0005u;
    for (i = 0; i < REL_ROUNDS; i++) {
        rel_mutate(rel_a);
        if (gy_tiles_load(rel_in)) { ok++; gy_tiles_load(rel_a); }
        else if (i % 64 == 0) { g2_save(rel_b, sizeof rel_b); CHECK(!strcmp(rel_a, rel_b), "round %d \"%s\": a refused line changed the layout to %s", i, rel_in, rel_b); }
    }
    frames(g2_scene, 2);
    g2_save(rel_b, sizeof rel_b);
    CHECK(!strcmp(rel_a, rel_b), "the layout after the fuzz is %s", rel_b);
    LOG("2 gy2 and 2 pre-gy2 fixtures; %d rounds, %d loaded; ", REL_ROUNDS, ok);
    return 1;
}

static gy_column rel_cols[3], rel_cols_keep[3];
static gy_table rel_t, rel_t_keep;
static void rel_table(void) {
    gy_column c[3] = { { "Name", 120, 0, 120, GY_COLUMN_SORT }, { "Size", 90, 0, 90, GY_COLUMN_SORT }, { "Notes", 160, 0, 160, GY_COLUMN_STRETCH } };
    memcpy(rel_cols, c, sizeof c);
    gy_table_init(&rel_t, rel_cols, 3, 10, 0);
}
static int t_rel_fmt_table(void) {
    int i, ok = 0;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    rel_table();
    CHECK(gy_table_load(&rel_t, "gyt1:1,1,0,0:100.0,80.5,200.0"), "the 0.9 fixture did not load");
    CHECK(rel_t.sort_col == 1 && rel_t.sort_desc == 1 && rel_cols[1].w == 80.5f, "the fixture loaded wrong");
    CHECK(!gy_table_load(&rel_t, "gyt2:1,1,0,0:100.0,80.5,200.0"), "a gyt2 line loaded");
    gy_table_save(&rel_t, rel_a, sizeof rel_a);
    rel_seed = 0x5EED0006u;
    for (i = 0; i < REL_ROUNDS; i++) {
        rel_mutate(rel_a);
        memcpy(&rel_t_keep, &rel_t, sizeof rel_t); memcpy(rel_cols_keep, rel_cols, sizeof rel_cols);
        if (gy_table_load(&rel_t, rel_in)) { ok++; gy_table_load(&rel_t, rel_a); }
        else CHECK(!memcmp(&rel_t_keep, &rel_t, sizeof rel_t) && !memcmp(rel_cols_keep, rel_cols, sizeof rel_cols), "round %d \"%s\": a refused line changed the table", i, rel_in);
    }
    LOG("the 0.9 fixture, gyt2 refused; %d rounds, %d loaded; ", REL_ROUNDS, ok);
    return 1;
}

/* gy_state_save / gy_state_load: every part round-trips; then the reader's fuzz */
static int t_rel_state(void) {
    static gy_column c2[3];
    static gy_table t2;
    gy_table *tabs[2];
    int n, i, ok = 0;
    if (!g2_open(720, 460, "A;B;C", "gy2:v1:H0.400([A],[B|C])")) return 0;
    rel_table();
    memcpy(c2, rel_cols, sizeof c2);
    gy_table_init(&t2, c2, 3, 5, 0);
    tabs[0] = &rel_t; tabs[1] = &t2;
    gy_table_load(&rel_t, "gyt1:2,1,0,0:111.0,70.0,160.0");
    gy_view_load("zoom=1.30;font=17");
    gy_style_load_mem(gy_style_ready_text(1), -1);
    frames(g2_scene, 2);
    n = gy_state_save(NULL, 0, tabs, 2);
    CHECK(n > 0 && n < REL_CAP, "the length %d", n);
    CHECK(gy_state_save(rel_a, n, tabs, 2) == n && rel_a[0] == 0, "cap = length: it did not report the cut");
    CHECK(gy_state_save(rel_a, sizeof rel_a, tabs, 2) == n && (int)strlen(rel_a) == n, "the text is not %d bytes", n);
    CHECK(!strncmp(rel_a, "gystate 1\nview gyv1;zoom=1.30;font=17\ntiles gy2:v1:", 51), "the text starts %.60s", rel_a);
    CHECK(strstr(rel_a, "\nkeys gyk1;") && strstr(rel_a, "\ntable 0 gyt1:2,1,") && strstr(rel_a, "\ntable 1 gyt1:") && strstr(rel_a, "\nstyle\ngys 1\n"), "a part is missing: %s", rel_a);
    /* change everything, then load it back */
    gy_view_load("zoom=1.00;font=0"); gy_tiles_load("gy2:v1:[A|B|C]"); gy_tile_keys_load("flip=none");
    gy_table_load(&rel_t, "gyt1:0,0,0,0:120.0,90.0,160.0"); gy_style_load_mem(gy_style_ready_text(0), -1);
    CHECK(gy_state_load(rel_a, tabs, 2), "the state did not load: %s", gy_last_error());
    frames(g2_scene, 2);
    gy_state_save(rel_b, sizeof rel_b, tabs, 2);
    CHECK(!strcmp(rel_a, rel_b), "the state came back different:\n%s\n---\n%s", rel_a, rel_b);
    CHECK(!gy_state_load("gystate 2\nview zoom=2.00\n", tabs, 2) && gy_zoom() == 1.3f, "a gystate 2 text loaded");
    CHECK(!gy_state_load("view zoom=2.00\n", tabs, 2), "a text without gystate loaded");
    CHECK(gy_state_load("gystate 1\nlater part\ntable 9 gyt1:0,0,0,0:1.0\nview gyv1;zoom=1.30;font=17\n", tabs, 2), "unknown parts were not skipped: %s", gy_last_error());
    rel_seed = 0x5EED0007u;
    for (i = 0; i < REL_ROUNDS / 5; i++) {
        int r;
        rel_mutate(rel_a);
        r = gy_state_load(rel_in, tabs, 2);
        CHECK(r == 0 || r == 1, "round %d returned %d", i, r);
        ok += r;
        gy_state_load(rel_a, tabs, 2);
    }
    frames(g2_scene, 2);
    gy_state_save(rel_b, sizeof rel_b, tabs, 2);
    CHECK(!strcmp(rel_a, rel_b), "the state after the fuzz differs");
    gy_view_load("zoom=1.00;font=0"); gy_style_load_mem(gy_style_ready_text(0), -1);
    LOG("%d bytes: view, tiles, keys, 2 tables and a style round-trip; gystate 2 refused; %d rounds, %d loaded; ", n, REL_ROUNDS / 5, ok);
    return 1;
}

#define REL_TEST_ROWS \
    { "rel_version", t_rel_version, 1 }, \
    { "rel_compat", t_rel_compat, 1 }, \
    { "rel_enums", t_rel_enums, 1 }, \
    { "rel_fmt_view", t_rel_fmt_view, 1 }, \
    { "rel_fmt_keys", t_rel_fmt_keys, 1 }, \
    { "rel_fmt_gys", t_rel_fmt_gys, 1 }, \
    { "rel_fmt_gyi", t_rel_fmt_gyi, 1 }, \
    { "rel_fmt_tiles", t_rel_fmt_tiles, 1 }, \
    { "rel_fmt_table", t_rel_fmt_table, 1 }, \
    { "rel_state", t_rel_state, 1 },
