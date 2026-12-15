/* Z1 tests: per-widget size overrides (gy_push_size / gy_pop_size) and icon glyphs from Windows' icon fonts
   (gy_icon_glyph, private-use characters in labels). Included by gytest.c.
   The icon tests never ask for Segoe Fluent Icons or Segoe MDL2 Assets by name where a picture or a count
   depends on it: a stand-in face (Arial, in every Windows) plays the icon font, with a character table made
   here and H1's synthetic glyphs, so the goldens are the same on Windows 10, 11 and a Windows with neither. */

/* the whole pixels D1's rule gives em at the scale now: floor(em x font_px x scale + 0.5) */
static int z1_px(float em) {
    float v = em * (float)gy_theme_get()->font_px * gy_scale() + 0.5f;
    int i = (int)v;
    return i - (v < (float)i);
}
static const char *const z1_size_names[GY_SIZE_COUNT] = { "pad", "gap", "row_h", "radius" };
static int *z1_field(int which) { return which == GY_SIZE_PAD ? &gy__c.rs.pad : which == GY_SIZE_GAP ? &gy__c.rs.gap : which == GY_SIZE_ROW_H ? &gy__c.rs.row_h : &gy__c.rs.radius; }
static float z1_theme(int which) { const gy_theme *t = gy_theme_get(); return which == GY_SIZE_PAD ? t->pad : which == GY_SIZE_GAP ? t->gap : which == GY_SIZE_ROW_H ? t->row_h : t->radius; }

/* every size, at four scales, for a run of em values: the pushed size is D1's whole pixels, only that size
   changes, and the pop puts the theme's pixels back */
static int t_z1_size_px(void) {
    static const float scales[] = { 1.0f, 1.25f, 1.5f, 2.0f }, ems[] = { 0.0f, 0.1f, 0.25f, 0.3f, 0.5f, 0.55f, 1.0f, 1.3f, 2.0f, 3.7f };
    int s, w, e, n = 0;
    for (s = 0; s < 4; s++) {
        gy_shutdown();
        if (!open_at(200, 100)) return 0;
        gy_scale_set(scales[s]);
        for (w = 0; w < GY_SIZE_COUNT; w++) for (e = 0; e < (int)(sizeof ems / sizeof ems[0]); e++) {
            gy__sizes before = gy__c.rs, want;
            int px = z1_px(ems[e]);
            if (w == GY_SIZE_ROW_H && px < 1) px = 1;
            want = before; ((int *)&want)[z1_field(w) - (int *)&gy__c.rs] = px;
            gy_push_size(w, ems[e]);
            CHECK(*z1_field(w) == px, "%s %.2f em at %.0f %%: %d px, want %d", z1_size_names[w], (double)ems[e], (double)scales[s] * 100, *z1_field(w), px);
            CHECK(!memcmp(&gy__c.rs, &want, sizeof want), "pushing %s changed another size", z1_size_names[w]);
            gy_pop_size();
            CHECK(!memcmp(&gy__c.rs, &before, sizeof before), "the pop of %s did not put the sizes back", z1_size_names[w]);
            n++;
        }
        for (w = 0; w < GY_SIZE_COUNT; w++) CHECK(*z1_field(w) == (w == GY_SIZE_ROW_H && z1_px(z1_theme(w)) < 1 ? 1 : z1_px(z1_theme(w))), "the theme's %s is not its own px", z1_size_names[w]);
    }
    LOG("%d pushes (4 sizes, 10 em values, 100/125/150/200 %%): floor(em x font_px x scale + 0.5), only that size, exact pop; ", n);
    return 1;
}

/* the stack: nesting, the same size twice, bad calls, the 32 cap, what is left open at gy_end and outside a
   frame, and a scale change while a size is pushed */
static int t_z1_size_stack(void) {
    gy__sizes base;
    unsigned tg;
    int i;
    if (!open_at(200, 100)) return 0;
    gy_scale_set(1.0f);
    base = gy__c.rs; tg = gy__c.tgen;
    /* nesting, and one size pushed twice */
    gy_push_size(GY_SIZE_RADIUS, 1.0f); gy_push_size(GY_SIZE_GAP, 2.0f); gy_push_size(GY_SIZE_RADIUS, 0.2f);
    CHECK(GY__S.radius == z1_px(0.2f) && GY__S.gap == z1_px(2.0f), "the inner push does not win");
    gy_pop_size();
    CHECK(GY__S.radius == z1_px(1.0f) && GY__S.gap == z1_px(2.0f), "the inner pop did not give the outer radius back");
    gy_pop_size();
    CHECK(GY__S.radius == z1_px(1.0f) && GY__S.gap == base.gap, "the gap's pop is wrong");
    gy_pop_size();
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base) && !gy__c.nszstack, "three pops did not empty the stack");
    CHECK(gy__c.tgen == tg, "a push or a pop counted as a size change of the tiles (tgen)");
    /* bad calls do nothing, as gy_push_col's: a bad `which`, a pop with nothing pushed */
    gy_push_size(-1, 1.0f); gy_push_size(GY_SIZE_COUNT, 1.0f); gy_pop_size(); gy_pop_size();
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base) && !gy__c.nszstack, "a bad which or an empty pop changed something");
    /* odd values: NaN and a negative are 0, a row is at least 1 px, a huge em is 64 */
    {   volatile float zero = 0.0f;
        float nan = zero / zero;
        gy_push_size(GY_SIZE_PAD, nan); CHECK(GY__S.pad == 0, "a NaN pad is %d px", GY__S.pad); gy_pop_size();
        gy_push_size(GY_SIZE_GAP, -3.0f); CHECK(GY__S.gap == 0, "a negative gap is %d px", GY__S.gap); gy_pop_size();
        gy_push_size(GY_SIZE_ROW_H, 0.0f); CHECK(GY__S.row_h == 1, "a 0 row is %d px", GY__S.row_h); gy_pop_size();
        gy_push_size(GY_SIZE_RADIUS, 1e9f); CHECK(GY__S.radius == z1_px(64.0f), "a huge radius is %d px", GY__S.radius); gy_pop_size();
    }
    /* 32 deep: the 33rd and 34th push do nothing, 32 pops come back to the start, more pops do nothing */
    for (i = 0; i < 34; i++) gy_push_size(GY_SIZE_PAD, (float)(i + 1) * 0.1f);
    CHECK(gy__c.nszstack == 32 && GY__S.pad == z1_px(3.2f), "the cap: %d pushed, pad %d px (want 32, %d)", gy__c.nszstack, GY__S.pad, z1_px(3.2f));
    for (i = 0; i < 31; i++) gy_pop_size();
    CHECK(GY__S.pad == z1_px(0.1f), "31 pops from the cap: pad %d px", GY__S.pad);
    for (i = 0; i < 4; i++) gy_pop_size();
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base) && !gy__c.nszstack, "the pops past the cap did not end at the theme's sizes");
    /* left open in a frame: gy_end puts the theme's sizes back (the next frame starts clean) */
    gy_begin();
    gy_push_size(GY_SIZE_ROW_H, 3.0f); gy_push_size(GY_SIZE_PAD, 2.0f);
    gy_button("left open");
    gy_end();
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base) && !gy__c.nszstack, "sizes left pushed at gy_end stayed");
    gy_pop_size();                             /* and the late pop of that frame does nothing */
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base), "a late pop changed a size");
    /* pushed outside a frame: gy_begin starts from the theme's sizes */
    gy_push_size(GY_SIZE_PAD, 4.0f);
    gy_begin();
    CHECK(!memcmp(&gy__c.rs, &base, sizeof base) && !gy__c.nszstack, "a size pushed outside a frame reached the frame");
    gy_end();
    /* a new scale while a size is pushed: the pushed em at the new scale, and the pop gives the theme's there */
    gy_push_size(GY_SIZE_RADIUS, 0.7f);
    gy_scale_set(1.5f);
    CHECK(GY__S.radius == z1_px(0.7f) && gy_scale() == 1.5f, "after a rescale the pushed radius is %d px, want %d", GY__S.radius, z1_px(0.7f));
    gy_pop_size();
    CHECK(GY__S.radius == z1_px(gy_theme_get()->radius) && GY__S.pad == z1_px(gy_theme_get()->pad), "the pop after a rescale: radius %d px", GY__S.radius);
    LOG("nesting, a size twice, bad which, empty pop, NaN / negative / 0 row / huge, the 32 cap, left open at gy_end, pushed outside a frame, a rescale while pushed; ");
    return 1;
}

/* the picture: each size pushed around a few widgets, the theme's between them */
static char z1_edit[32] = "a field";
static int z1_on = 1;
static void z1_row(const char *a, const char *b, const char *c) {
    static const float three[3] = { 110, 110, -1 };
    gy_row(3, three);
    gy_button(a); gy_check(b, &z1_on); gy_edit(c, z1_edit, sizeof z1_edit);
}
static void z1_sizes_scene(int pushed) {
    gy_begin();
    gy_text("the theme's sizes");
    z1_row("Plain", "check##0", "##e0");
    gy_row(0, NULL);
    gy_text("radius 0.8 em");
    if (pushed) gy_push_size(GY_SIZE_RADIUS, 0.8f);
    z1_row("Round", "check##1", "##e1");
    if (pushed) gy_pop_size();
    gy_row(0, NULL);
    gy_text("gap 1.2 em");
    if (pushed) gy_push_size(GY_SIZE_GAP, 1.2f);
    z1_row("Apart", "check##2", "##e2");
    z1_row("Apart##b", "check##2b", "##e2b");
    if (pushed) gy_pop_size();
    gy_row(0, NULL);
    gy_text("row_h 2.8 em");
    if (pushed) gy_push_size(GY_SIZE_ROW_H, 2.8f);
    z1_row("Tall", "check##3", "##e3");
    if (pushed) gy_pop_size();
    z1_row("Plain again", "check##4", "##e4");
    gy_row(0, NULL);
    if (pushed) { gy_push_size(GY_SIZE_PAD, 1.6f); gy_push_size(GY_SIZE_RADIUS, 0.0f); }
    gy_panel_begin();
    gy_text("pad 1.6 em and radius 0 in this panel");
    gy_button("Square");
    gy_panel_end();
    if (pushed) { gy_pop_size(); gy_pop_size(); }
    gy_panel_begin();
    gy_text("the theme's panel");
    gy_button("Plain##p");
    gy_panel_end();
    gy_end();
}
static void z1_pushed(void) { z1_sizes_scene(1); }
static int t_z1_sizes(void) {
    const gy_test_text *t;
    int i, n, y_tall = -1, y_next = -1;
    if (!open_at(420, 610)) return 0;
    gy_input_mouse(-100, -100);
    frames(z1_pushed, 2);
    n = gy_test_texts(&t);
    for (i = 0; i < n; i++) { if (!strcmp(t[i].s, "Tall")) y_tall = t[i].r.y; if (!strcmp(t[i].s, "Plain again")) y_next = t[i].r.y; }
    /* the tall row keeps its height when its size is popped before the next row starts */
    {   int H = z1_px(2.8f), h = GY__S.row_h, lh = gy__lineh();
        CHECK(y_tall >= 0 && y_next - y_tall == H + GY__S.gap + (h - lh) / 2 - (H - lh) / 2,
              "the text of the row after the tall one is %d px under the tall row's (tall %d, row %d, gap %d)", y_next - y_tall, H, h, GY__S.gap);
    }
    CHECK(!gy__c.nszstack && GY__S.radius == z1_px(gy_theme_get()->radius), "the sizes are not the theme's after the frame");
    return 1;
}

/* neutral: pushing a size's own theme value changes no pixel; and a frame after the pushed one is the plain one */
static void z1_plain(void) { z1_sizes_scene(0); }
static void z1_same(void) {
    const gy_theme *t = gy_theme_get();
    gy_push_size(GY_SIZE_PAD, t->pad); gy_push_size(GY_SIZE_GAP, t->gap); gy_push_size(GY_SIZE_ROW_H, t->row_h); gy_push_size(GY_SIZE_RADIUS, t->radius);
    z1_sizes_scene(0);                         /* gy_begin takes them off again: pushed outside a frame */
}
static void z1_same_in(void) {                 /* the same four inside the frame, around every widget */
    const gy_theme *t = gy_theme_get();
    gy_begin();
    gy_push_size(GY_SIZE_PAD, t->pad); gy_push_size(GY_SIZE_GAP, t->gap); gy_push_size(GY_SIZE_ROW_H, t->row_h); gy_push_size(GY_SIZE_RADIUS, t->radius);
    gy_text("the theme's sizes");
    z1_row("Plain", "check##0", "##e0");
    gy_panel_begin(); gy_button("In a panel"); gy_panel_end();
    gy_pop_size(); gy_pop_size(); gy_pop_size(); gy_pop_size();
    gy_end();
}
static void z1_plain_in(void) {
    gy_begin();
    gy_text("the theme's sizes");
    z1_row("Plain", "check##0", "##e0");
    gy_panel_begin(); gy_button("In a panel"); gy_panel_end();
    gy_end();
}
static int t_z1_size_neutral(void) {
    uint64_t plain, same, after, in0, in1;
    if (!open_at(420, 610)) return 0;
    gy_input_mouse(-100, -100);
    frames(z1_plain, 2); plain = frame_hash();
    frames(z1_same, 2); same = frame_hash();
    frames(z1_pushed, 2);
    CHECK(frame_hash() != plain, "the pushed sizes changed no pixel");
    frames(z1_plain, 2); after = frame_hash();
    frames(z1_plain_in, 2); in0 = frame_hash();
    frames(z1_same_in, 2); in1 = frame_hash();
    CHECK(same == plain, "pushing the theme's own sizes outside a frame changed pixels");
    CHECK(after == plain, "the frame after a pushed one is not the plain one");
    CHECK(in1 == in0, "pushing the theme's own sizes around the widgets changed pixels");
    LOG("the theme's own values pushed: no pixel changes; a plain frame after a pushed one is the plain picture; ");
    return 1;
}

/* the corner cache keys on the radius it is given: boxes drawn under pushed radii get keys of their own, and
   the cached picture equals the one worked out pixel by pixel */
static const float z1_radii[] = { 0.0f, 0.2f, 0.4f, 0.6f, 0.8f };
static void z1_radius_scene(void) {
    static const float three[3] = { 110, 110, -1 };
    int i;
    gy_begin();
    for (i = 0; i < 5; i++) {
        gy_push_size(GY_SIZE_RADIUS, z1_radii[i]);
        gy_id_push(i);
        gy_row(3, three);
        gy_button("Button"); gy_edit("##e", z1_edit, sizeof z1_edit); gy_check("check", &z1_on);
        gy_id_pop();
        gy_pop_size();
    }
    gy_end();
}
static int t_z1_size_radius_cache(void) {
    uint64_t with, without;
    int i, k;
    if (!open_at(420, 260)) return 0;
    gy_input_mouse(-100, -100);
    gy__corner_off = 1; frames(z1_radius_scene, 2); without = frame_hash(); gy__corner_off = 0;
    gy_shutdown();
    if (!open_at(420, 260)) return 0;
    gy_input_mouse(-100, -100);
    frames(z1_radius_scene, 2); with = frame_hash();
    for (i = 0; i < 5; i++) {
        int r4 = 4 * z1_px(z1_radii[i]), hit = 0;
        for (k = 0; k < gy__ncorners; k++) if (gy__corners[k].r4 == r4) hit = 1;
        if (r4 > 0 && !hit) { LOG("no corner key for the pushed radius %d px; ", r4 / 4); return 0; }

    }
    CHECK(with == without, "the corner cache changed pixels under pushed radii");
    LOG("5 pushed radii (%d, %d, %d, %d, %d px): %d corner keys in all, the cached picture equals the uncached one; ",
        z1_px(z1_radii[0]), z1_px(z1_radii[1]), z1_px(z1_radii[2]), z1_px(z1_radii[3]), z1_px(z1_radii[4]), gy__ncorners);
    return 1;
}

/* ---- icon glyphs ------------------------------------------------------------------------------------ */
/* an OpenType cmap with one Unicode subtable, format 4 (BMP) or 12, from a list of runs: first, last, the
   glyph number of first. Returns its size */
static void z1_be16(unsigned char *p, unsigned v) { p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }
static void z1_be32(unsigned char *p, unsigned v) { z1_be16(p, v >> 16); z1_be16(p + 2, v & 0xFFFF); }
static int z1_cmap(unsigned char *o, int fmt, const unsigned (*run)[3], int nrun) {
    unsigned char *t = o + 12;
    int i, n;
    z1_be16(o, 0); z1_be16(o + 2, 1); z1_be16(o + 4, 3); z1_be16(o + 6, fmt == 12 ? 10 : 1); z1_be32(o + 8, 12);
    if (fmt == 12) {
        z1_be16(t, 12); z1_be16(t + 2, 0); z1_be32(t + 4, (unsigned)(16 + 12 * nrun)); z1_be32(t + 8, 0); z1_be32(t + 12, (unsigned)nrun);
        for (i = 0; i < nrun; i++) { z1_be32(t + 16 + 12 * i, run[i][0]); z1_be32(t + 20 + 12 * i, run[i][1]); z1_be32(t + 24 + 12 * i, run[i][2]); }
        return 12 + 16 + 12 * nrun;
    }
    n = nrun + 1;                              /* and the closing 0xFFFF run */
    z1_be16(t, 4); z1_be16(t + 2, (unsigned)(16 + 8 * n)); z1_be16(t + 4, 0); z1_be16(t + 6, (unsigned)(2 * n));
    z1_be16(t + 8, 0); z1_be16(t + 10, 0); z1_be16(t + 12, 0);
    for (i = 0; i < n; i++) {
        unsigned a = i < nrun ? run[i][0] : 0xFFFF, b = i < nrun ? run[i][1] : 0xFFFF, g = i < nrun ? run[i][2] : 1;
        z1_be16(t + 14 + 2 * i, b);                                    /* end */
        z1_be16(t + 16 + 2 * n + 2 * i, a);                            /* start */
        z1_be16(t + 16 + 4 * n + 2 * i, i < nrun ? (g - a) & 0xFFFF : 1);   /* delta (0xFFFF + 1 = 0: no glyph) */
        z1_be16(t + 16 + 6 * n + 2 * i, 0);                            /* no range offset */
    }
    z1_be16(t + 14 + 2 * n, 0);                /* the pad word between the ends and the starts */
    return 12 + 16 + 8 * n;
}

/* the reader takes private-use characters as any other, from both subtable formats (the check the plan
   asked for first); and what the installed icon fonts say, for the log only */
static int t_z1_cmap_pua(void) {
    static const unsigned runs[3][3] = { { 0x20, 0x7E, 3 }, { 0xE700, 0xE8FF, 200 }, { 0xF8B0, 0xF8FF, 900 } };
    static const unsigned runs12[4][3] = { { 0x20, 0x7E, 3 }, { 0xE000, 0xF8FF, 100 }, { 0xF0000, 0xF00FF, 7000 }, { 0x100000, 0x10FFFD, 8000 } };
    unsigned char buf[2][128];
    gy__cmap m4, m12;
    int f;
    if (!open_at(200, 100)) return 0;
    m4.n = (uint32_t)z1_cmap(buf[0], 4, runs, 3) - 12; m4.t = buf[0] + 12; m4.fmt = 4;
    m12.n = (uint32_t)z1_cmap(buf[1], 12, runs12, 4) - 12; m12.t = buf[1] + 12; m12.fmt = 12;
    CHECK(gy__cmap_gid(&m4, 'A') == 3 + 'A' - 0x20, "format 4: 'A' is glyph %u", gy__cmap_gid(&m4, 'A'));
    CHECK(gy__cmap_gid(&m4, 0xE700) == 200 && gy__cmap_gid(&m4, 0xE721) == 200 + 0x21 && gy__cmap_gid(&m4, 0xE8FF) == 200 + 0x1FF, "format 4: U+E721 is glyph %u, want %d", gy__cmap_gid(&m4, 0xE721), 200 + 0x21);
    CHECK(gy__cmap_gid(&m4, 0xF8FF) == 900 + 0x4F && gy__cmap_gid(&m4, 0xF8B0) == 900, "format 4: the last private-use character U+F8FF is glyph %u", gy__cmap_gid(&m4, 0xF8FF));
    CHECK(!gy__cmap_gid(&m4, 0xE6FF) && !gy__cmap_gid(&m4, 0xE900) && !gy__cmap_gid(&m4, 0xE000) && !gy__cmap_gid(&m4, 0xF8AF) && !gy__cmap_gid(&m4, 0xFFFF) && !gy__cmap_gid(&m4, 0xF0000),
          "format 4: a character outside the runs has a glyph");
    CHECK(gy__cmap_gid(&m12, 0xE000) == 100 && gy__cmap_gid(&m12, 0xE721) == 100 + 0x721 && gy__cmap_gid(&m12, 0xF8FF) == 100 + 0x18FF, "format 12: U+E721 is glyph %u", gy__cmap_gid(&m12, 0xE721));
    CHECK(gy__cmap_gid(&m12, 0xF0042) == 7000 + 0x42 && gy__cmap_gid(&m12, 0x10FFFD) == 8000 + 0xFFFD && !gy__cmap_gid(&m12, 0xDFFF) && !gy__cmap_gid(&m12, 0xF900) && !gy__cmap_gid(&m12, 0xF0100),
          "format 12: the private-use planes 15 and 16 are read wrong");
    LOG("the cmap reader takes U+E000..U+F8FF from format 4 and format 12 (and planes 15, 16 from format 12); installed here:");
    for (f = 0; f < 2; f++) {                  /* for the log: not a condition */
        HFONT hf = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, gy__icon_faces[f]);
        WCHAR got[64];
        gy__cmap m;
        int there;
        gy__select(hf);
        there = GetTextFaceW(gy__c.dc, 64, got) && !lstrcmpiW(got, gy__icon_faces[f]);
        if (there) gy__cmap_load(&m, hf);
        if (!there) LOG(" %ls: not installed;", gy__icon_faces[f]);
        else LOG(" %ls: format %d, U+E721 is glyph %u;", gy__icon_faces[f], m.fmt, m.fmt > 0 ? gy__cmap_gid(&m, 0xE721) : 0);
        gy__select(gy__c.fonts[0].hf);
        DeleteObject(hf);
    }
    LOG(" ");
    return 1;
}

/* the stand-in icon font: the face Arial answers with a table of U+E700..U+E7FF only (glyph 5 + cp - 0xE700),
   every other face with ASCII only, so no real font's private-use characters are seen. A glyph asked for by
   number (a fallback's) is drawn as a hollow em square standing on the baseline, as the icon fonts' are;
   characters are H1's solid boxes */
static gy__os_t zi_saved;
static const WCHAR *zi_faces_saved[2];
static unsigned char zi_tab[2][64];
static int zi_tab_n[2], zi_last_gid, zi_by_gid;
static DWORD WINAPI zi_font_data(HDC dc, DWORD tag, DWORD off, PVOID buf, DWORD n) {
    WCHAR face[64];
    int k = GetTextFaceW(dc, 64, face) && !lstrcmpiW(face, L"Arial");
    (void)tag; (void)off;
    if (!buf) return (DWORD)zi_tab_n[k];
    if (n < (DWORD)zi_tab_n[k]) return GDI_ERROR;
    memcpy(buf, zi_tab[k], (size_t)zi_tab_n[k]);
    return (DWORD)zi_tab_n[k];
}
static DWORD WINAPI zi_glyph(HDC dc, UINT ch, UINT fmt, LPGLYPHMETRICS gm, DWORD n, LPVOID buf, const MAT2 *m) {
    int px = tf_px(dc), pitch = (px + 3) & ~3, x, y;
    if (!(fmt & GGO_GLYPH_INDEX)) return tf_glyph(dc, ch, fmt, gm, n, buf, m);
    zi_last_gid = (int)ch; zi_by_gid++;
    memset(gm, 0, sizeof *gm);
    gm->gmCellIncX = (short)px;
    gm->gmBlackBoxX = (UINT)px; gm->gmBlackBoxY = (UINT)px;
    gm->gmptGlyphOrigin.x = 0; gm->gmptGlyphOrigin.y = px;
    if (!buf || n < (DWORD)(pitch * px)) return (DWORD)(pitch * px);
    for (y = 0; y < px; y++) for (x = 0; x < pitch; x++)
        ((unsigned char *)buf)[y * pitch + x] = x < px && (x < 2 || y < 2 || x >= px - 2 || y >= px - 2) ? 64 : 0;
    return (DWORD)(pitch * px);
}
static void zi_on(const WCHAR *first, const WCHAR *second) {
    static const unsigned ascii[1][3] = { { 0x20, 0x7E, 3 } }, pua[1][3] = { { 0xE700, 0xE7FF, 5 } };
    zi_tab_n[0] = z1_cmap(zi_tab[0], 4, ascii, 1); zi_tab_n[1] = z1_cmap(zi_tab[1], 4, pua, 1);
    zi_faces_saved[0] = gy__icon_faces[0]; zi_faces_saved[1] = gy__icon_faces[1];
    gy__icon_faces[0] = first; gy__icon_faces[1] = second;
    zi_saved = gy__os;
    gy__os.glyph_outline = zi_glyph; gy__os.text_metrics = tf_metrics; gy__os.font_data = zi_font_data;
    zi_last_gid = zi_by_gid = 0;
}
static void zi_off(void) { gy__os = zi_saved; gy__icon_faces[0] = zi_faces_saved[0]; gy__icon_faces[1] = zi_faces_saved[1]; }
#define ZI_NONE_A L"GUICy test: no such face A"
#define ZI_NONE_B L"GUICy test: no such face B"

static int zi_ret[3];
static gy_rect zi_box;
static void zi_scene(void) {
    static const float three[3] = { 130, 130, -1 };
    char lab[32], g[5];
    gy_begin();
    gy_text("icons: \xEE\x9C\xA1 search, \xEE\x9C\x93 settings");   /* U+E721, U+E713 inside a label */
    gy_row(3, three);
    gy_button("\xEE\x9C\xA1 Search");
    gy_icon_glyph_utf8(0xE74E, g);             /* a label built from a code point */
    snprintf(lab, sizeof lab, "%s Save##zi", g);
    gy_button(lab);
    gy_disable_begin(); gy_button("\xEE\x9C\x93 Off"); gy_disable_end();
    gy_row(3, three);
    zi_ret[0] = gy_icon_glyph(0xE721); zi_box = gy_last_rect();
    zi_ret[1] = gy_icon_glyph(0xE900);         /* the stand-in has no U+E900: nothing drawn, the box stays */
    gy_text("after two icon boxes");
    gy_end();
}
static int zi_find(const char *s, gy__inst **in) {   /* the first drawn text that is exactly s: its first glyph's box */
    const gy_test_text *t;
    int i, n = gy_test_texts(&t);
    for (i = 0; i < n; i++) if (!strcmp(t[i].s, s)) { *in = &gy__c.inst[t[i].inst]; return 1; }
    return 0;
}
static int t_z1_icon_glyph(void) {
    gy__inst *in = NULL;
    const gy__font *f;
    int ok = 0, px, drop, e0, n0;
    zi_on(L"Arial", ZI_NONE_B);                /* "Windows 11": the first icon face is there */
    if (!open_at(420, 110)) goto out;
    gy_input_mouse(-100, -100);
    zi_scene(); zi_scene();
    f = &gy__c.fonts[0]; px = f->px; drop = (f->height + px) / 2 - f->ascent;
    CHECK_G(gy_icon_glyph_has(0xE721) && gy_icon_glyph_has(0xE7FF) && !gy_icon_glyph_has(0xE900) && !gy_icon_glyph_has(0xF8FF), "gy_icon_glyph_has is wrong for the stand-in's U+E700..U+E7FF");
    CHECK_G(zi_ret[0] == 1 && zi_ret[1] == 0, "gy_icon_glyph returned %d for U+E721 and %d for U+E900 (want 1, 0)", zi_ret[0], zi_ret[1]);
    CHECK_G(f->fbh[GY__FB_N] && gy__c.fbc[0][GY__FB_N].fmt == 4 && gy__c.fbc[0][GY__FB_N + 1].fmt == -1, "the first icon face's table was not read, or the missing second face's was");
    {   UINT code = 0xE721, how = GGO_GRAY8_BITMAP;   /* by the reader: the stand-in's glyph number, by number */
        gy__fallback(&gy__c.fonts[0], 0xE721, &code, &how);
        CHECK_G(code == 5 + 0x21 && (how & GGO_GLYPH_INDEX) && gy__c.dc_font == f->fbh[GY__FB_N], "U+E721 came as code %u (want glyph %d from the icon face)", code, 5 + 0x21);
    }
    /* the widget: a box as wide and tall as the font, in the middle of its row; the glyph's em square is in the
       middle of the font's line, so here it is the box exactly */
    CHECK_G(zi_find("\xEE\x9C\xA1", &in), "gy_icon_glyph drew no text");
    CHECK_G((int)zi_box.w == px && (int)zi_box.h == px, "the icon's box is %d x %d, want %d x %d", (int)zi_box.w, (int)zi_box.h, px, px);
    CHECK_G(in->x0 == (int)zi_box.x && in->x1 - in->x0 == px && in->y1 - in->y0 == px, "the glyph is %d x %d at x %d (box x %d)", in->x1 - in->x0, in->y1 - in->y0, in->x0, (int)zi_box.x);
    CHECK_G(in->y0 == (int)zi_box.y + (px - f->height) / 2 + f->ascent - px + drop, "the glyph's top is %d: not the em square moved %d px down to the line's middle (box y %d)", in->y0, drop, (int)zi_box.y);
    /* in a label: one em wide, so the text after it moves by that */
    CHECK_G(gy_text_width("\xEE\x9C\xA1") == (float)px && gy_text_width("\xEE\x9C\xA1 a") == (float)(px + px / 2 + px / 2), "a label's icon is not one em wide");
    /* no error and no count from the glyph that is not there (the widget and the question are quiet) */
    e0 = gy__test_err_sets; n0 = gy_get_stats().no_font;
    zi_scene();
    CHECK_G(gy__test_err_sets == e0 && n0 == 0, "the missing U+E900 set an error or was counted (no_font %d)", n0);
    LOG("U+E721 from the stand-in icon face by glyph number %d; in a label, in buttons, alone in a %d px box (moved %d px down to the line's middle); U+E900 draws nothing, quietly; ", zi_last_gid, px, drop);
    ok = 1;
out:
    zi_off();
    return ok;
}

/* "Windows 10": the first icon face is not installed, the second is: the same picture as with the first */
static int t_z1_icon_second(void) {
    const gy__font *f;
    uint64_t first;
    int ok = 0;
    zi_on(L"Arial", ZI_NONE_B);
    if (!open_at(420, 110)) goto out;
    gy_input_mouse(-100, -100);
    zi_scene(); zi_scene(); first = frame_hash();
    gy_shutdown();
    zi_off(); zi_on(ZI_NONE_A, L"Arial");
    if (!open_at(420, 110)) goto out;
    gy_input_mouse(-100, -100);
    zi_scene(); zi_scene();
    f = &gy__c.fonts[0];
    CHECK_G(zi_ret[0] == 1 && zi_ret[1] == 0, "gy_icon_glyph returned %d and %d", zi_ret[0], zi_ret[1]);
    CHECK_G(gy__c.fbc[0][GY__FB_N].fmt == -1 && gy__c.fbc[0][GY__FB_N + 1].fmt == 4 && f->fbh[GY__FB_N + 1], "the missing first face was not passed over for the second");
    CHECK_G(frame_hash() == first, "the picture from the second icon face is not the first's");
    LOG("the first icon face is not installed: the glyphs come from the second, the same picture; ");
    ok = 1;
out:
    zi_off();
    return ok;
}

/* neither icon font (an older or stripped Windows): gy_icon_glyph draws nothing, returns 0 and says nothing,
   its box keeps its size; a label shows the font's own mark for the character, as for any character no font
   has; nothing crashes and the layout is the same */
static int t_z1_icon_none(void) {
    gy__inst *in = NULL;
    gy_rect box;
    int ok = 0, e0, px;
    zi_on(ZI_NONE_A, ZI_NONE_B);
    if (!open_at(420, 110)) goto out;
    gy_input_mouse(-100, -100);
    e0 = gy__test_err_sets;
    CHECK_G(!gy_icon_glyph_has(0xE721), "gy_icon_glyph_has says yes with no icon font");
    CHECK_G(gy__test_err_sets == e0 && gy_get_stats().no_font == 0, "asking for a glyph no font has set an error or was counted");
    zi_scene(); zi_scene();
    box = zi_box; px = gy__c.fonts[0].px;
    CHECK_G(zi_ret[0] == 0 && zi_ret[1] == 0, "gy_icon_glyph returned %d and %d with no icon font", zi_ret[0], zi_ret[1]);
    CHECK_G(!zi_find("\xEE\x9C\xA1", &in) && (int)box.w == px && (int)box.h == px, "the widget drew, or its box is not %d x %d", px, px);
    CHECK_G(zi_by_gid == 0, "%d glyphs were asked for by number with no icon font", zi_by_gid);
    CHECK_G(gy__c.fbc[0][GY__FB_N].fmt == -1 && gy__c.fbc[0][GY__FB_N + 1].fmt == -1, "a face that is not installed was read");
    CHECK_G(zi_find("icons: \xEE\x9C\xA1 search, \xEE\x9C\x93 settings", &in) && gy__glyph_get(0, 0xE713)->ok == 3, "the label's character has no mark of the font's own");
    LOG("no icon font: gy_icon_glyph draws nothing and returns 0 with no error, its box stays %d x %d, a label shows the font's own mark; ", px, px);
    ok = 1;
out:
    zi_off();
    return ok;
}

/* the app's own font wins: with a font that has the character (gy_font_add, gy_font) the glyph is that font's
   own, asked for as a character, and no icon face is made */
static int t_z1_icon_own(void) {
    static const unsigned pua[1][3] = { { 0xE700, 0xE7FF, 5 } };
    int ok = 0, fi;
    zi_on(L"Arial", ZI_NONE_B);
    zi_tab_n[0] = z1_cmap(zi_tab[0], 4, pua, 1);   /* every face has U+E700..U+E7FF now: the font's own */
    if (!open_at(200, 100)) goto out;
    fi = gy_font_add("Segoe UI", 20, 0);
    gy_font(fi);
    CHECK_G(fi > 0 && gy_icon_glyph_has(0xE721), "the font's own private-use character is not found");
    gy_begin(); gy_font(fi); zi_ret[2] = gy_icon_glyph(0xE721); zi_box = gy_last_rect(); gy_end();
    CHECK_G(zi_ret[2] == 1 && zi_by_gid == 0 && !gy__c.fonts[fi].fbh[GY__FB_N], "the font's own glyph was asked of an icon face");
    CHECK_G((int)zi_box.w == 20 && gy__glyph_get(fi, 0xE721)->oy == 10, "the font's own glyph was moved, or the box is %d wide (want 20)", (int)zi_box.w);
    LOG("a font of the app's own that has U+E721 draws it itself, unmoved, in a 20 px box; ");
    ok = 1;
out:
    zi_off();
    return ok;
}

/* the real thing, whatever is installed: passes with Segoe Fluent Icons, with Segoe MDL2 Assets, with both
   and with neither; where one is there, U+E721 comes from it and a missing private-use character is quiet */
static int t_z1_icon_installed(void) {
    const gy__font *f;
    int has, k;
    if (!open_at(200, 100)) return 0;
    has = gy_icon_glyph_has(0xE721);
    f = &gy__c.fonts[0];
    for (k = 0; k < 2; k++) if (gy__c.fbc[0][GY__FB_N + k].fmt > 0) break;
    if (k == 2) {
        CHECK(!f->fbh[GY__FB_N] || gy__c.fbc[0][GY__FB_N].fmt < 0, "an icon face was kept though it is not installed");
        LOG("no icon font is installed here: U+E721 %s; ", has ? "comes from another font" : "is in no font, gy_icon_glyph_has says 0");
        return 1;
    }
    {   UINT code = 0xE721, how = GGO_GRAY8_BITMAP;
        gy__fallback(&gy__c.fonts[0], 0xE721, &code, &how);
        CHECK(has && (how & GGO_GLYPH_INDEX) && gy__c.dc_font == f->fbh[GY__FB_N + k], "U+E721 did not come from %ls", gy__icon_faces[k]);
        LOG("U+E721 comes from %ls (glyph %u), ", gy__icon_faces[k], code);
    }
    gy_begin(); k = gy_icon_glyph(0xE721); gy_end();
    CHECK(k == 1 && gy__glyph_get(0, 0xE721)->w > 0, "gy_icon_glyph drew nothing");
    LOG("drawn %d x %d at %d px; ", gy__glyph_get(0, 0xE721)->w, gy__glyph_get(0, 0xE721)->h, f->px);
    return 1;
}
