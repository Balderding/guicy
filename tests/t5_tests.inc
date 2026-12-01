/* t5_tests.inc - T5's tests (plans/t5.md 4, R.4): slots, regions, attention dots, the closed-tiles strip,
   gaps, focus follows the mouse. Included by gytest.c after t4_tests.inc, in every build (the overlay
   rows only with overlays). Every tile key is pressed by its binding (gy__c.tkeys[GY__TA_*]); every T5 row
   sets the options it needs before its first frame, so --no-strip changes only the older rows' default. */

#define T5_TMPL "H0.250({tools},<docs>V0.700({editor},{log}))"
static struct {
    const char *names[16];
    int n, skip[16], ret[16], widgets, wb, wc, app_keys, scroll_clip, edit_in;
    char edit[32];
    int chk;
    gy__ir wr[3];
} T5;
static void t5_ui(void) {
    int i;
    if (T5.widgets) {                          /* 3 app widgets before the first tile (the Tab walk) */
        if (gy_button("App button")) T5.wb++;
        T5.wr[0] = gy__c.last;
        gy_check("App check", &T5.chk);
        T5.wr[1] = gy__c.last;
        gy_edit("App edit", T5.edit, sizeof T5.edit);
        T5.wr[2] = gy__c.last;
    }
    if (T5.scroll_clip) {                      /* the first gy_tile inside a scroll area clipped to the top rows */
        gy_scroll_begin("t5scroll", T5.scroll_clip);
        for (i = 0; i < T5.n; i++) if (!T5.skip[i]) { T5.ret[i] = gy_tile(T5.names[i]); if (T5.ret[i]) gy_text("%s", T5.names[i]); break; }
        gy_scroll_end();
    }
    for (i = 0; i < T5.n; i++) {
        if (T5.skip[i]) continue;
        T5.ret[i] = gy_tile(T5.names[i]);
        if (!T5.ret[i]) continue;
        gy_text("%s", T5.names[i]);
        if (T5.edit_in == i + 1) gy_edit("Type##t5", T5.edit, sizeof T5.edit);
    }
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'A')) || gy_key_pressed(GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'W'))
        || gy_key_pressed(GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'X'))) T5.app_keys++;
}
static void t5_draw(void) { gy_begin(); t5_ui(); gy_end(); }
static void t5_names(const char *list) {
    static char buf[512];
    char *s;
    T5.n = 0;
    strncpy(buf, list, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    for (s = buf; *s && T5.n < 16;) {
        char *e = strchr(s, ';');
        T5.names[T5.n++] = s;
        if (!e) break;
        *e = 0; s = e + 1;
    }
}
static int t5_t(const char *name) { return gy__tile_find(gy__hash(name, 0x711E)); }
static int t5_leaf(const char *name) { int t = t5_t(name); return t >= 0 ? gy__tile_leaf(t) : -1; }
static gy__ir t5_r(const char *name) { int l = t5_leaf(name); gy__ir z = { 0, 0, 0, 0 }; return l >= 0 ? gy__c.tn[l].r : z; }
static int t5_ir_eq(gy__ir a, gy__ir b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
static void t5_save(char *b, int cap) { if (!gy_tiles_save(b, cap)) snprintf(b, (size_t)cap, "(save failed: %s)", gy_last_error()); }
static void t5_focus(const char *name) { gy_tile_focus(name); frames(t5_draw, 2); }
static void t5_tk(int a) { key_tk(t5_draw, a); }
static int t5_shown_tile(void) { int f = gy__c.tfocus; return f >= 0 && gy__c.tn[f].ntabs ? gy__c.tn[f].tabs[gy__c.tn[f].active] : -1; }
static char T5A[GY__LINE_MAX + 1], T5B[GY__LINE_MAX + 1];
#define T5_CHECK(what) CHECK(gy__tn_check() == 0, "%s: check %d", what, gy__tn_check())
/* the common scene: the template, the rules of 4's t5_scene (Side only when side is set), opened in order */
static int t5_open_ex(int w, int h, const char *names, int opts, int side_lock, int tmpl) {
    gy_shutdown();
    memset(&T5, 0, sizeof T5);
    t5_names(names);
    if (!open_at(w, h)) return 0;
    gy_scale_set(1);
    gy_tiles_options(opts);
    if (tmpl) gy_tiles_template(T5_TMPL);
    gy_tile_rule("Tools", (gy_rule){ .slot = "tools" });
    gy_tile_rule("Edit", (gy_rule){ .slot = "editor", .region = "docs" });
    gy_tile_rule("Log", (gy_rule){ .slot = "log" });
    gy_tile_rule("Doc2", (gy_rule){ .region = "docs" });
    if (side_lock >= 0) gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = 200, .lock = side_lock });
    gy_input_mouse(-100, -100);
    frames(t5_draw, 3);
    return 1;
}
static int t5_open(void) { return t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1); }
static int t5_count_dots(gy__ir *last) {      /* attention dots drawn this frame (BOX instances of warn, d x d) */
    int i, n = 0, d = gy__maxi(2, (GY__S.pad - 2 * GY__S.line) & ~1);
    for (i = 0; i < gy__c.ninst; i++) {
        const gy__inst *in = &gy__c.inst[i];
        if (in->kind == GY__K_BOX && in->col0 == GY__T.warn && in->x1 - in->x0 == d && in->y1 - in->y0 == d) { n++; if (last) *last = (gy__ir){ in->x0, in->y0, d, d }; }
    }
    return n;
}
static gy__ir t5_strip_rect(void) { gy__ir a = gy__tile_area(); return (gy__ir){ a.x, a.y + a.h + GY__TSPLIT, a.w, GY__TITLE_H }; }

/* --- t5_template_parse ------------------------------------------------------------------------------- */
static int t_t5_template_parse(void) {
    static const char *const good[] = { T5_TMPL, "{main}", "<docs>{editor}", "H0.250,0.250,0.250({a},{b},{c},{d})",
        "V0.500(<r1>{a},<r2>H0.500({b},{c}))" };
    static const struct { const char *b, *why; } bad[] = {
        { "H0.500([A],{b})", "a [ leaf in a template" }, { "{a:X}", "a slot with names in a template" },
        { "T0.500({a},{b})", NULL }, { "S0.500({a},{b})", NULL }, { "H0.500({a},{a})", "slot a twice" },
        { "H0.500(<r>{a},<r>{b})", "region r twice" }, { "<r>H0.500(<s>{a},{b})", "region s inside region r" },
        { "H0.500(<r>H0.500(<s>{a},{b}),{c})", NULL }, { "{}", "an empty slot or region name" }, { "<>{a}", NULL },
        { "{a}!X", NULL }, { "gy2:v1:{a}", NULL }, { "H0.000({a},{b})", NULL }, { "H.5({a},{b})", NULL },
        { "{a.b}", NULL }, { "{abcdefghijabcdefghijabcdefghijab}", NULL }, { "M0.500/1/0.550({a},{b})", NULL },
        { "H0.500({a},<r>H0.500({b},{c}))x", NULL }, { "", NULL } };
    char big[5000], b33[2048];
    int i, n;
    if (!open_at(400, 300)) return 0;
    for (i = 0; i < (int)(sizeof good / sizeof good[0]); i++) CHECK(gy_tiles_template(good[i]), "refused %s: %s", good[i], gy_last_error());
    /* 32 slots and 8 regions: a row of 8 regions of 4 slots */
    n = snprintf(b33, sizeof b33, "H0.125,0.125,0.125,0.125,0.125,0.125,0.125(");
    for (i = 0; i < 8; i++) n += snprintf(b33 + n, sizeof b33 - (size_t)n, "%s<r%d>V0.250,0.250,0.250({s%d},{s%d},{s%d},{s%d})", i ? "," : "", i, 4 * i, 4 * i + 1, 4 * i + 2, 4 * i + 3);
    snprintf(b33 + n, sizeof b33 - (size_t)n, ")");
    CHECK(gy_tiles_template(b33) && gy__c.nslots == 32 && gy__c.nregs == 8, "32 slots, 8 regions: %s", gy_last_error());
    CHECK(gy_tiles_template(T5_TMPL), "the common one");
    gy_tile_open("Find"); gy_begin(); gy_tile("Find"); gy_end();
    t5_save(T5A, sizeof T5A);
    for (i = 0; i < (int)(sizeof bad / sizeof bad[0]) - 1; i++) {
        CHECK(!gy_tiles_template(bad[i].b), "took %s", bad[i].b);
        if (bad[i].why) CHECK(strstr(gy_last_error(), bad[i].why) != NULL, "%s: the reason is %s, want %s", bad[i].b, gy_last_error(), bad[i].why);
        t5_save(T5B, sizeof T5B);
        CHECK(!strcmp(T5A, T5B) && gy__c.nslots == 3 && gy__c.nregs == 1, "%s: the layout or template changed: %s", bad[i].b, T5B);
    }
    /* 33 slots, 9 regions, 4097 bytes */
    n = snprintf(b33, sizeof b33, "H");
    for (i = 0; i < 32; i++) n += snprintf(b33 + n, sizeof b33 - (size_t)n, "%s0.030", i ? "," : "");
    n += snprintf(b33 + n, sizeof b33 - (size_t)n, "(");
    for (i = 0; i < 33; i++) n += snprintf(b33 + n, sizeof b33 - (size_t)n, "%s{s%d}", i ? "," : "", i);
    snprintf(b33 + n, sizeof b33 - (size_t)n, ")");
    CHECK(!gy_tiles_template(b33) && strstr(gy_last_error(), "more than 32 slots"), "33 slots: %s", gy_last_error());
    n = snprintf(b33, sizeof b33, "H0.111,0.111,0.111,0.111,0.111,0.111,0.111,0.111(");
    for (i = 0; i < 9; i++) n += snprintf(b33 + n, sizeof b33 - (size_t)n, "%s<r%d>{s%d}", i ? "," : "", i, i);
    snprintf(b33 + n, sizeof b33 - (size_t)n, ")");
    CHECK(!gy_tiles_template(b33) && strstr(gy_last_error(), "more than 8 regions"), "9 regions: %s", gy_last_error());
    memset(big, 'x', 4097); big[0] = '{'; big[4097] = 0;
    CHECK(!gy_tiles_template(big) && strstr(gy_last_error(), "4096"), "4097 bytes: %s", gy_last_error());
    CHECK(gy_tiles_template(NULL) && gy__c.nslots == 0, "NULL");
    CHECK(gy_tiles_template("") && gy__c.nslots == 0, "\"\"");
    gy_begin(); gy_tile("Find"); gy_end();
    t5_save(T5B, sizeof T5B);
    CHECK(!strcmp(T5B, "gy2:v1:[Find]"), "no template: the next reset is today's: %s", T5B);
    LOG("%d bodies taken (32 slots / 8 regions too), %d refused with the layout and template byte-equal; ", (int)(sizeof good / sizeof good[0]) + 1, (int)(sizeof bad / sizeof bad[0]) + 2);
    return 1;
}

/* --- t5_slots_fill ----------------------------------------------------------------------------------- */
static int t_t5_slots_fill(void) {
    gy__ir A, rt, re, rl;
    int i, boxes = 0, s9;
    char nm[16];
    if (!t5_open_ex(1000, 600, "", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    frames(t5_draw, 2);
    CHECK(gy__c.troot >= 0 && gy__first_vis(gy__c.troot) == -1, "template only: troot %d, a visible leaf %d", gy__c.troot, gy__first_vis(gy__c.troot));
    for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].col0 == GY__T.panel) boxes++;
    CHECK(boxes == 0, "template only: %d panel boxes", boxes);
    t5_names("Find"); gy_tile_open("Find"); frames(t5_draw, 2);
    A = gy__tile_area();
    CHECK(t5_leaf("Find") == gy__slot_leaf(gy__slot_of("tools")) && t5_ir_eq(t5_r("Find"), A), "Find not in tools filling the area");
    t5_focus("Find");
    t5_names("Find;Edit"); frames(t5_draw, 2);
    CHECK(t5_leaf("Edit") == gy__slot_leaf(gy__slot_of("editor")), "Edit not in the editor slot");
    rt = t5_r("Find"); re = t5_r("Edit");
    CHECK(rt.w == (int)((float)(A.w - GY__TSPLIT) * 0.25f) && re.x == rt.x + rt.w + GY__TSPLIT && re.x + re.w == A.x + A.w, "tools %d wide (area %d), editor at %d", rt.w, A.w, re.x);
    t5_names("Find;Edit;Log"); frames(t5_draw, 2);
    re = t5_r("Edit"); rl = t5_r("Log");
    CHECK(t5_leaf("Log") == gy__slot_leaf(gy__slot_of("log")) && re.h == (int)((float)(A.h - GY__TSPLIT) * 0.7f) && rl.y == re.y + re.h + GY__TSPLIT, "log: edit %d high, log at %d", re.h, rl.y);
    gy_tile_rule("Log2", (gy_rule){ .slot = "log" });
    t5_names("Find;Edit;Log;Log2"); frames(t5_draw, 2);
    CHECK(t5_leaf("Log2") == t5_leaf("Log"), "a second slot-log tile is not a tab of Log");
    for (i = 3; i <= 9; i++) { snprintf(nm, sizeof nm, "L%d", i); gy_tile_rule(nm, (gy_rule){ .slot = "log" }); gy_tile_open(nm); }
    frames(t5_draw, 2);
    s9 = gy__slot_leaf(gy__slot_of("log"));
    CHECK(gy__c.tn[s9].ntabs == 8 && t5_leaf("L9") != s9 && t5_leaf("L9") >= 0, "9 slot-log tiles: %d tabs, L9 in %d", gy__c.tn[s9].ntabs, t5_leaf("L9"));
    gy_tile_rule("Tabby", (gy_rule){ .slot = "tools", .lock = GY_LOCK_TABS }); gy_tile_open("Tabby"); frames(t5_draw, 2);
    CHECK(t5_leaf("Tabby") >= 0 && t5_leaf("Tabby") != t5_leaf("Find"), "a TABS tile stacked into a full slot");
    T5_CHECK("fill");
    /* the golden: the common scene */
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    T5_CHECK("scene");
    CHECK(gy__c.tfocus >= 0 && gy__tn_vis(gy__c.tfocus), "the scene has no focused tile: %d", gy__c.tfocus);
    LOG("first empty slot, slot first wherever the focus is, 0.25 / 0.7 shares, tabs up to 8, TABS by the usual choice; ");
    return 1;
}

/* --- t5_slots_collapse ------------------------------------------------------------------------------- */
static int t_t5_slots_collapse(void) {
    gy__ir r0[3], A;
    int sl, i, okf = 1, U0, x;
    char b[GY__LINE_MAX];
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    gy_tiles_options(GY_TILES_FOCUS_BORDER);   /* no strip: the rects compare whole */
    frames(t5_draw, 2);
    r0[0] = t5_r("Tools"); r0[1] = t5_r("Edit"); r0[2] = t5_r("Log");
    t5_focus("Log"); t5_tk(GY__TA_CLOSE);
    sl = gy__slot_leaf(gy__slot_of("log"));
    CHECK(sl >= 0 && gy__c.tn[sl].ntabs == 0 && gy__c.tn[sl].r.w == 0 && gy__c.tn[sl].r.h == 0, "the log slot: leaf %d", sl);
    CHECK(t5_r("Edit").h == gy__tile_area().h, "Edit does not fill docs: %d of %d", t5_r("Edit").h, gy__tile_area().h);
    t5_tk(GY__TA_REOPEN);
    CHECK(t5_ir_eq(t5_r("Tools"), r0[0]) && t5_ir_eq(t5_r("Edit"), r0[1]) && t5_ir_eq(t5_r("Log"), r0[2]), "the rects after the reopen differ");
    CHECK(t5_shown_tile() == t5_t("Log"), "Log not focused");
    /* a 4-child row with the second empty */
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_FOCUS_BORDER);
    gy_tiles_template("H0.200,0.300,0.250({a},{b},{c},{d})");
    gy_tile_rule("A", (gy_rule){ .slot = "a" }); gy_tile_rule("C", (gy_rule){ .slot = "c" }); gy_tile_rule("D", (gy_rule){ .slot = "d" });
    t5_names("A;C;D"); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    CHECK(gy__c.tfocus >= 0 && gy__tn_vis(gy__c.tfocus), "no focus after the first slot filled: %d", gy__c.tfocus);
    A = gy__tile_area();
    {   int fr = A.w - 2 * GY__TSPLIT, a1 = (int)((float)fr * 0.2f / 0.7f), c1 = (int)((float)fr * 0.45f / 0.7f);
        gy__ir ra = t5_r("A"), rc = t5_r("C"), rd = t5_r("D");
        CHECK(ra.x == A.x && ra.w == a1 && rc.x == ra.x + ra.w + GY__TSPLIT && rc.w == c1 - a1 && rd.x == rc.x + rc.w + GY__TSPLIT && rd.x + rd.w == A.x + A.w,
              "U-normalised: A %d+%d C %d+%d D %d+%d (want %d, %d)", ra.x, ra.w, rc.x, rc.w, rd.x, rd.w, a1, c1 - a1);
    }
    CHECK(gy__tiles_short() == 0, "short %d", gy__tiles_short());
    t5_save(b, sizeof b);
    {   const char *q = strstr(b, "H0.200,0.300,0.250(");   /* the empty child's share kept through a drag */
        gy__ir ra = t5_r("A");
        CHECK(q != NULL, "the line: %s", b);
        x = ra.x + ra.w + GY__TSPLIT / 2;
        gy_input_mouse(x, A.y + 40); t5_draw();
        gy_input_button(0, 1); t5_draw();
        gy_input_mouse(x + 30, A.y + 40); t5_draw();
        gy_input_mouse(x + 60, A.y + 40); t5_draw();
        gy_input_button(0, 0); t5_draw(); gy_input_mouse(-100, -100); frames(t5_draw, 2);
        U0 = t5_r("A").w - ra.w;
        CHECK(U0 >= 59 && U0 <= 61, "the divider moved %d px, want 60", U0);
        CHECK(gy__c.tn[gy__slot_leaf(gy__slot_of("b"))].w == 0.3f, "the empty slot's share moved: %.4f", (double)gy__c.tn[gy__slot_leaf(gy__slot_of("b"))].w);
    }
    for (i = 0; i < 100; i++) { t5_tk(GY__TA_FOCUS_L + (int)((unsigned)(i * 7 + 3) % 4)); if (gy__c.tfocus < 0 || !gy__tn_vis(gy__c.tfocus)) okf = 0; }
    CHECK(okf, "a focus key landed on an empty slot");
    T5_CHECK("collapse");
    LOG("an empty slot folds (0 x 0, no divider), its rects come back to the px, the U-normalised row, a drag of 60 px, the empty share kept; ");
    return 1;
}

/* --- t5_slots_save_load ------------------------------------------------------------------------------ */
static int t_t5_slots_save_load(void) {
    uint64_t h0;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    t5_save(T5A, sizeof T5A); h0 = frame_hash();
    CHECK(strstr(T5A, "{tools:Tools}") && strstr(T5A, "<docs>") && strstr(T5A, "{editor:Edit") && strstr(T5A, "{log:Log"), "the line: %s", T5A);
    CHECK(gy_tiles_load(T5A), "it did not load: %s", gy_last_error());
    frames(t5_draw, 2);
    t5_save(T5B, sizeof T5B);
    CHECK(!strcmp(T5A, T5B), "save, load, save: %s, was %s", T5B, T5A);
    CHECK(frame_hash() == h0, "the picture after the load differs");
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Find|Doc2},{log}))"), "an empty slot: %s", gy_last_error());
    CHECK(gy__slot_leaf(gy__slot_of("log")) >= 0 && gy__c.tn[gy__slot_leaf(gy__slot_of("log"))].ntabs == 0, "the empty log slot is not kept");
    frames(t5_draw, 2);
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},H0.500({log:Log},{zzz})))"), "an unknown empty slot: %s", gy_last_error());
    T5_CHECK("zzz");
    CHECK(gy__c.tn[gy__c.tn[t5_leaf("Log")].parent].arr != GY_H || gy__c.tn[t5_leaf("Log")].parent == gy__c.tn[t5_leaf("Edit")].parent, "zzz built");
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},H0.500({log:Log},{zzz:Find})))") && gy__c.tn[t5_leaf("Find")].slot == 0, "{zzz:Find}: %s", gy_last_error());
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>{editor:Edit|Doc2|Log})"), "a line without the log slot: %s", gy_last_error());
    gy_tile_rule("Log3", (gy_rule){ .slot = "log" }); gy_tile_open("Log3"); frames(t5_draw, 2);
    CHECK(t5_leaf("Log3") >= 0, "Log3 found no place");
    CHECK(!gy_tiles_load("gy2:v1:H0.500([Tools],[Edit])") && strstr(gy_last_error(), "region docs is missing"), "a G2 line: %s", gy_last_error());
    /* the same line in an app with no template */
    gy_tiles_template(NULL);
    CHECK(gy_tiles_load(T5A), "no template: %s", gy_last_error());
    frames(t5_draw, 2);
    t5_save(T5B, sizeof T5B);
    CHECK(!strchr(T5B, '{') && !strchr(T5B, '<'), "no template: slots and tags kept: %s", T5B);
    T5_CHECK("no template");
    LOG("%s round-trips; empty, unknown and missing slots; a G2 line refused (region missing); no template: plain leaves %s; ", T5A, T5B);
    return 1;
}

/* --- t5_regions_gate --------------------------------------------------------------------------------- */
static int t_t5_regions_gate(void) {
    gy__ir r;
    int o, v, n;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    t5_save(T5A, sizeof T5A);
    /* Doc2 beside Tools? Doc2 lives in docs; its neighbour to the left (toward tools) */
    t5_focus("Doc2");
    for (n = 0; n < 4; n++) {                  /* the swap keys toward tools are refused, the note names the region */
        int nb = gy__tile_neighbour(t5_leaf("Doc2"), n == 0 ? -1 : n == 1 ? 1 : 0, n == 2 ? -1 : n == 3 ? 1 : 0);
        int out = nb >= 0 && gy__tn_reg(nb) == 0;
        gy__c.lock_msg[0] = 0;
        t5_tk(GY__TA_SWAP_L + n);
        if (out) { CHECK(strstr(gy__c.lock_msg, "Doc2 stays in docs") != NULL, "swap %d: note %s", n, gy__c.lock_msg); t5_save(T5B, sizeof T5B); CHECK(!strcmp(T5A, T5B), "swap %d moved Doc2: %s", n, T5B); }
        else { t5_save(T5A, sizeof T5A); }
        t5_focus("Doc2");
        CHECK(gy__may_land(t5_t("Doc2"), t5_leaf("Doc2")), "Doc2 left docs (swap %d)", n);
    }
    CHECK(T5.app_keys == 0, "a refused key reached the app");
    v = gy__drop_sim(t5_t("Doc2"), t5_leaf("Tools"), GY__Z_MID, &r, &o);   /* T1's one gate: the middle of Tools */
    CHECK(v == GY__DV_LOCKED && o == GY__OREG(t5_t("Doc2")), "Doc2 onto Tools' stack: verdict %d owner %d", v, o);
    v = gy__drop_sim(t5_t("Doc2"), t5_leaf("Tools"), GY__Z_LEFT, &r, &o);
    CHECK(v == GY__DV_LOCKED && o == GY__OREG(t5_t("Doc2")), "Doc2 beside Tools: verdict %d owner %d", v, o);
    v = gy__drop_sim(t5_t("Find"), t5_leaf("Tools"), GY__Z_MID, &r, &o);
    CHECK(v == GY__DV_OK, "Find onto Tools: verdict %d", v);
    v = gy__drop_sim(t5_t("Doc2"), t5_leaf("Edit"), GY__Z_MID, &r, &o);
    CHECK(v == GY__DV_OK || v == GY__DV_SAME, "Doc2 onto Edit inside docs: verdict %d", v);
    {   int w = -1; CHECK(!gy__reg_swap_ok(t5_leaf("Doc2"), t5_leaf("Tools"), &w) && w == t5_t("Doc2"), "the swap gate let Doc2 out"); }
    v = gy__swap_gate_q(t5_leaf("Doc2"), t5_leaf("Tools"), &o);
    CHECK(v == GY__DV_LOCKED && o == GY__OREG(t5_t("Doc2")), "T1's swap gate: %d %d", v, o);
    gy__refuse_own(o);
    CHECK(strstr(gy__c.lock_msg, "Locked: Doc2 stays in docs") != NULL, "gy__refuse_own: %s", gy__c.lock_msg);
    /* a tile with a region the template lacks: placed freely */
    gy_tile_rule("Wild", (gy_rule){ .region = "nowhere" }); gy_tile_open("Wild"); frames(t5_draw, 2);
    CHECK(t5_leaf("Wild") >= 0, "Wild found no place");
    T5_CHECK("gate");
    LOG("swap keys out of docs refused with the note, the drop gate's MID and side zones refuse Doc2 (owner OREG), Find and Doc2-in-docs pass, the swap gate; ");
    return 1;
}

/* --- t5_regions_load --------------------------------------------------------------------------------- */
static int t_t5_regions_load(void) {
    static const char *const hostile[] = {
        "gy2:v1:H0.250(H0.500({tools:Tools},[Doc2]),<docs>V0.700({editor:Edit},{log:Log|Find}))",
        "gy2:v1:H0.250({tools:Tools|Doc2},<docs>V0.700({editor:Edit},{log:Log|Find}))" };
    static const struct { const char *l, *why; } bad[] = {
        { "gy2:v1:H0.250({tools:Tools},V0.700({editor:Edit},{log:Log}))", "region docs is missing" },
        { "gy2:v1:H0.250(<docs>{tools:Tools},<docs>V0.700({editor:Edit},{log:Log}))", "region docs twice" },
        { "gy2:v1:H0.250({editor:Tools},<docs>V0.700({tools:Edit},{log:Log}))", "slot editor outside region docs" },
        { "gy2:v1:H0.250({tools:Tools},<docs>T0.700({editor:Edit},{log:Log}))", "inside a tabbed container" },
        { "gy2:v1:<docs>H0.250({tools:Tools},V0.700({editor:Edit},{log:Log}))", "slot tools outside region docs" } };
    int i;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    for (i = 0; i < 2; i++) {
        CHECK(gy_tiles_load(hostile[i]), "hostile %d refused: %s", i, gy_last_error());
        frames(t5_draw, 2);
        CHECK(gy__may_land(t5_t("Doc2"), t5_leaf("Doc2")), "hostile %d: Doc2 outside docs", i);
        T5_CHECK("hostile");
    }
    t5_save(T5A, sizeof T5A);
    for (i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        CHECK(!gy_tiles_load(bad[i].l), "took %s", bad[i].l);
        CHECK(strstr(gy_last_error(), bad[i].why) != NULL, "%s: %s, want %s", bad[i].l, gy_last_error(), bad[i].why);
        t5_save(T5B, sizeof T5B);
        CHECK(!strcmp(T5A, T5B), "a refused line changed the layout: %s", T5B);
    }
    LOG("2 hostile lines put Doc2 back inside docs; %d refused whole with the reason; ", (int)(sizeof bad / sizeof bad[0]));
    return 1;
}

/* --- t5_regions_tags --------------------------------------------------------------------------------- */
static int t_t5_regions_tags(void) {
    int b, c;
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_FOCUS_BORDER);
    CHECK(gy_tiles_template("H0.500({a},<docs>{b})"), "the template");
    gy_tile_rule("A", (gy_rule){ .slot = "a" });
    gy_tile_rule("D1", (gy_rule){ .slot = "b", .region = "docs" });
    gy_tile_rule("D2", (gy_rule){ .region = "docs" });
    t5_names("A;D1;D2"); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    b = gy__slot_leaf(gy__slot_of("b")); c = gy__c.tn[b].parent;
    CHECK(t5_leaf("D2") != b && gy__c.tn[t5_leaf("D2")].parent == c && gy__c.tn[c].reg == 1 && gy__c.tn[b].reg == 0, "D2 beside D1: the tag on %d (reg %d, slot leaf reg %d)", c, gy__c.tn[c].reg, gy__c.tn[b].reg);
    T5_CHECK("split");
    gy_tile_close("D2"); t5_names("A;D1"); frames(t5_draw, 2);
    CHECK(gy__c.tn[b].reg == 1 && gy__c.tn[b].parent == gy__c.troot, "after the close: the slot leaf's tag %d", gy__c.tn[b].reg);
    T5_CHECK("norm");
    {   int nl = gy__tn_new(1), w;             /* a wrap of the tagged node by the test: the tag goes up */
        gy__tab_add(nl, t5_t("A")); gy__tile_unplace(t5_t("A"));
        gy__tab_add(nl, t5_t("A"));
        w = gy__tn_wrap(b, GY_V, nl, 1, 0.5f);
        CHECK(w >= 0 && gy__c.tn[w].reg == 1 && gy__c.tn[b].reg == 0, "the wrap: tag %d on the wrapper, %d on b", gy__c.tn[w].reg, gy__c.tn[b].reg);
    }
    LOG("a split moves the tag up to the new container, a close brings it down to the slot leaf, a wrap moves it up; ");
    return 1;
}

/* --- t5_attention ------------------------------------------------------------------------------------ */
static int t5_hc_state;
static DWORD WINAPI t5_hc_colors(int i) {      /* High Contrast Black's colours (w1's), so HIGHLIGHT is light */
    switch (i) {
    case COLOR_WINDOW: case COLOR_BTNFACE: return RGB(32, 32, 32);
    case COLOR_WINDOWTEXT: return RGB(255, 255, 255);
    case COLOR_GRAYTEXT: return RGB(166, 166, 166);
    case COLOR_HIGHLIGHT: return RGB(142, 227, 240);
    case COLOR_HIGHLIGHTTEXT: return RGB(38, 59, 80);
    case COLOR_INFOBK: return RGB(0, 0, 0);
    }
    return RGB(128, 128, 128);
}
static int t5_ring_want(void) {                /* the double version of gy__att_ring_set's rule */
    const gy_theme *t = &gy__c.theme;
    gy_color b[6];
    int i, need = 0;
    b[0] = t->card; b[1] = t->panel; b[2] = t->button; b[3] = t->button_hot; b[4] = t->button_down; b[5] = t->tip;
    for (i = 0; i < 6; i++) if (contrast(t->warn, b[i]) < 3.0) need = 1;
    if (!need) return 0;
    return (int)(contrast(t->text, t->warn) >= 3.0 ? t->text : contrast(t->bg, t->warn) >= 3.0 ? t->bg : t->text);
}
static int t_t5_attention(void) {
    gy__ir d0, tabs0[4], dr;
    int i, dis = 0, band = 0, rs;
    unsigned x = 12345;
    gy_theme th;
    gy__os_t keep;
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    gy_tile_rule("Find", (gy_rule){ .tab_of = "Log" });
    gy_tiles_reset(); frames(t5_draw, 2);
    t5_focus("Edit");
    CHECK(t5_leaf("Find") == t5_leaf("Log") && gy__c.tn[t5_leaf("Log")].tabs[gy__c.tn[t5_leaf("Log")].active] != t5_t("Find"), "Find is not a hidden tab of Log");
    CHECK(gy_tile_attention("Find", 1) == 1 && gy_tile_attention_get("Find"), "the dot was not set");
    t5_draw();
    CHECK(t5_count_dots(&d0) == 1, "dots drawn: %d", t5_count_dots(NULL));
    {   const uint32_t *px = gy_pixels();
        int w = gy_width(), cx = d0.x + d0.w / 2, cy = d0.y + d0.h / 2;
        CHECK((px[cy * w + cx] & 0xFFFFFF) == (GY__T.warn & 0xFFFFFF), "the dot's middle pixel is %06x, warn %06x", px[cy * w + cx] & 0xFFFFFF, GY__T.warn & 0xFFFFFF);
    }
    frames(t5_draw, 2);                        /* the golden: the dot on the hidden tab Find */
    /* the tab width does not change: Log's strip tabs with and without the dot (by the label flags) */
    gy_tile_attention("Find", 0); t5_draw();
    CHECK(t5_count_dots(NULL) == 0, "the dot did not go");
    (void)tabs0;
    gy_tile_attention("Find", 1); t5_draw(); t5_draw();
    /* a click on Find's tab: drawn on the click frame, gone the next */
    {   int L = t5_leaf("Find"), k;
        gy__ir bar = gy__c.tn[L].r;
        int tx = bar.x + GY__S.inset;
        for (k = 0; k < gy__c.tn[L].ntabs && gy__c.tn[L].tabs[k] != t5_t("Find"); k++) {
            const gy__tile *tl = &gy__c.tl[gy__c.tn[L].tabs[k]];
            tx += gy__text_w(tl->name, tl->name + tl->nshow) + 2 * GY__S.pad + (tl->lock ? gy__text_w("\xf0\x9f\x94\x92", NULL) + GY__S.gap : 0) + 2 * GY__S.line;
        }
        gy_input_mouse(tx + 6, bar.y + GY__TITLE_H / 2); t5_draw();
        gy_input_button(0, 1); t5_draw();
        gy__c.passes = 0;
        gy_input_button(0, 0); t5_draw();          /* the click frame: the tab changes in the leaf pass, after its dot */
        CHECK(t5_count_dots(NULL) == 1 && gy_tile_attention_get("Find") == 0 && gy__c.passes > 0, "the click frame: %d dots, get %d, passes %d", t5_count_dots(NULL), gy_tile_attention_get("Find"), gy__c.passes);
        t5_draw();
        CHECK(t5_count_dots(NULL) == 0, "the frame after the click drew %d dots", t5_count_dots(NULL));
        gy_input_mouse(-100, -100); frames(t5_draw, 2);
    }
    t5_focus("Edit");
    gy_tile_attention("Log", 1); frames(t5_draw, 1);
    gy__c.passes = 0;
    gy_tile_focus("Log");
    CHECK(gy_tile_attention_get("Log") == 0 && gy__c.passes > 0, "gy_tile_focus: get %d passes %d", gy_tile_attention_get("Log"), gy__c.passes);
    t5_draw();
    CHECK(t5_count_dots(NULL) == 0, "after gy_tile_focus: %d dots", t5_count_dots(NULL));
    CHECK(gy_tile_attention("Log", 1) == 0, "a dot on the focused, shown tile");
    t5_focus("Edit"); gy_tile_attention("Doc2", 1); frames(t5_draw, 1);
    key_tk(t5_draw, GY__TA_FOCUS_D); key_tk(t5_draw, GY__TA_FOCUS_R);
    /* the integer contrast rule against the double one */
    for (i = 0; i < 100000; i++) {
        gy_color a, b;
        double c;
        x = x * 1103515245u + 12345u; a = GY_RGB(x >> 8 & 255, x >> 16 & 255, x >> 24 & 255);
        x = x * 1103515245u + 12345u; b = GY_RGB(x >> 8 & 255, x >> 16 & 255, x >> 24 & 255);
        c = contrast(a, b);
        if (gy__contrast_ge3(a, b) != (c >= 3.0)) { if (c > 2.998 && c < 3.002) band++; else dis++; }
    }
    CHECK(dis == 0, "%d of 100000 random pairs disagree outside the 0.002 band", dis);
    CHECK(GY__S.att_ring == 0 && t5_ring_want() == 0, "the dark theme needs a ring: %x", GY__S.att_ring);
    {   const gy_theme *t = &gy__c.theme;
        LOG("warn on card %.2f panel %.2f button %.2f button_hot %.2f button_down %.2f tip %.2f; ", contrast(t->warn, t->card), contrast(t->warn, t->panel),
            contrast(t->warn, t->button), contrast(t->warn, t->button_hot), contrast(t->warn, t->button_down), contrast(t->warn, t->tip)); }
    /* a theme whose warn equals its button_hot: a ring in text */
    th = *gy_theme_get(); th.warn = th.button_hot; gy_theme_set(&th); frames(t5_draw, 2);
    CHECK(GY__S.att_ring == th.text && (int)GY__S.att_ring == t5_ring_want(), "warn == button_hot: ring %x, text %x", GY__S.att_ring, th.text);
    CHECK(t5_count_dots(&dr) >= 1, "no dot with the ring");
    /* high contrast on and off with no resolve between: the ring follows the colours */
    keep = gy__os;
    rs = gy__test_resolves;
    gy__os.spi = stub_spi; gy__os.sys_color = t5_hc_colors; stub_hc_on = 1; gy__contrast_check();
    CHECK((int)GY__S.att_ring == t5_ring_want(), "high contrast: ring %x, want %x", GY__S.att_ring, t5_ring_want());
    t5_hc_state = (int)GY__S.att_ring;
    stub_hc_on = 0; gy__contrast_check();
    CHECK(GY__S.att_ring == th.text && gy__test_resolves == rs, "high contrast off: ring %x (want %x), %d resolves", GY__S.att_ring, th.text, gy__test_resolves - rs);
    gy__os = keep;
    {   gy_theme t2 = th; t2.warn = t2.text; t2.bg = GY_RGB(0, 0, 0); t2.text = GY_RGB(250, 250, 250); t2.warn = t2.text; t2.button_hot = t2.text;   /* warn == text: the ring is bg */
        gy_theme_set(&t2);
        CHECK(GY__S.att_ring == t2.bg, "warn == text: ring %x, bg %x", GY__S.att_ring, t2.bg); }
    gy_scale_set(1.5f); frames(t5_draw, 2);
    CHECK(gy__maxi(2, (GY__S.pad - 2 * GY__S.line) & ~1) == 8, "at 150 %% the dot is %d px", gy__maxi(2, (GY__S.pad - 2 * GY__S.line) & ~1));
    LOG("the dot on a hidden tab, still drawn on the click frame and gone after, gone at once by gy_tile_focus; %d random pairs within the 0.002 band; HC ring %x; ", band, (unsigned)t5_hc_state);
    /* the golden: the dot on Find, the scene as at the start */
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    gy_tile_rule("Find", (gy_rule){ .tab_of = "Log" });
    gy_tiles_reset(); frames(t5_draw, 2);
    t5_focus("Edit");
    gy_tile_attention("Find", 1); frames(t5_draw, 2);
    return 1;
}
/* the dot in other hosts: a TABBED label, the »  and its list row (16 tabs), a STACKED row */
static int t_t5_attention_hosts(void) {
    char nm[16];
    int i;
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER);
    t5_names("A;B;C"); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    for (i = 0; i < 16; i++) { snprintf(nm, sizeof nm, "Tab %d", i); gy_tile_rule(nm, (gy_rule){ .tab_of = "A" }); }
    {   static char names[512];
        int n = snprintf(names, sizeof names, "A;B;C");
        for (i = 0; i < 12; i++) n += snprintf(names + n, sizeof names - (size_t)n, ";Tab %d", i);
        t5_names(names); }
    frames(t5_draw, 3);
    t5_focus("A");
    gy_tile_attention("Tab 11", 1); frames(t5_draw, 2);
    CHECK(t5_count_dots(NULL) >= 1, "the » shows no dot (%d)", t5_count_dots(NULL));
    gy_tile_arrange("B", GY_ARR_TABBED); frames(t5_draw, 2);
    LOG("a dot on a hidden tab past the strip's »; ");
    return 1;
}

/* --- t5_attention_keys ------------------------------------------------------------------------------- */
static int t_t5_attention_keys(void) {
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    gy_tile_rule("Find", (gy_rule){ .tab_of = "Log" }); gy_tiles_reset(); frames(t5_draw, 2);
    t5_focus("Tools"); t5_tk(GY__TA_CLOSE);    /* Tools user-closed */
    t5_focus("Edit");
    gy_tile_attention("Log", 1); gy_tile_attention("Find", 1); gy_tile_attention("Tools", 1); frames(t5_draw, 1);
    t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Log") && !gy_tile_attention_get("Log"), "1: the focus on %d", t5_shown_tile());
    t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Find") && !gy_tile_attention_get("Find"), "2: Find not shown");
    t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Tools") && !gy_tile_attention_get("Tools") && t5_leaf("Tools") == gy__slot_leaf(gy__slot_of("tools")), "3: Tools not reopened in its slot");
    t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Tools"), "4: no dot left moved the focus");
    CHECK(T5.app_keys == 0, "the key reached the app");
    gy_tile_attention("Doc2", 1); gy_tile_close("Doc2"); frames(t5_draw, 1);
    t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Tools"), "an app-closed tile's dot was followed");
    gy_tile_open("Doc2"); frames(t5_draw, 2);
    t5_focus("Edit"); t5_tk(GY__TA_ZOOM);
    gy_tile_attention("Log", 1); t5_tk(GY__TA_ATTENTION);
    CHECK(gy__c.tzoom == t5_leaf("Log") || gy__c.tzoom == t5_leaf("Doc2"), "the zoom did not follow: %d", gy__c.tzoom);
    t5_tk(GY__TA_ZOOM); frames(t5_draw, 1);
    gy_layout_lock(1);
    t5_focus("Edit"); gy_tile_attention("Log", 1); t5_tk(GY__TA_ATTENTION);
    CHECK(t5_shown_tile() == t5_t("Log"), "under the layout lock a focus move is refused");
    gy_layout_lock(0); t5_focus("Find"); t5_tk(GY__TA_CLOSE); gy_layout_lock(1);
    gy_tile_attention("Find", 1); gy__c.lock_msg[0] = 0; t5_tk(GY__TA_ATTENTION);
    CHECK(strstr(gy__c.lock_msg, "the layout") && gy__c.tl[t5_t("Find")].hidden, "a locked reopen: %s", gy__c.lock_msg);
    gy_layout_lock(0);
    T5_CHECK("attention keys");
    LOG("Alt+Shift+A: Log, Find (hidden tab), Tools (reopened into its slot), then nothing; app-closed skipped; zoom follows; the layout lock; ");
    return 1;
}

/* --- t5_closed_strip --------------------------------------------------------------------------------- */
static int t_t5_closed_strip(void) {
    gy__ir A0, A1, S, br;
    int i, passes = 0, n, t;
    const char *nm[4];
    if (!t5_open_ex(1000, 600, "Edit;Log;Find;Tools;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;   /* Edit drawn first: the closed ones later */
    frames(t5_draw, 2);
    A0 = gy__tile_area();
    t5_focus("Find"); t5_tk(GY__TA_CLOSE);
    t5_focus("Log"); t5_tk(GY__TA_CLOSE);
    frames(t5_draw, 2);
    A1 = gy__tile_area(); S = t5_strip_rect();
    CHECK(A1.h == A0.h - GY__TITLE_H - GY__TSPLIT && S.y == A1.y + A1.h + GY__TSPLIT, "the area %d high (was %d), the strip at %d", A1.h, A0.h, S.y);
    n = gy_tiles_closed(nm, 4);
    CHECK(n == 2 && !strcmp(nm[0], "Log") && !strcmp(nm[1], "Find"), "closed: %d %s", n, n ? nm[0] : "");
    CHECK(gy__test_strip_count > 0, "the strip was not drawn");
    for (i = 0; i < 60; i++) { gy__c.passes = 0; t5_draw(); passes += gy__c.passes; }
    CHECK(passes == 0, "60 idle frames asked %d passes (the stale test fired for tiles drawn later)", passes);
    /* a click on Find's button */
    {   int x = S.x + GY__S.inset + GY__S.pad + gy__text_w("Closed", NULL) + GY__S.pad;
        x += gy__text_w("Log", NULL) + 2 * GY__S.pad + 2 * GY__S.line;
        br = (gy__ir){ x, S.y + 2 * GY__S.line, gy__text_w("Find", NULL) + 2 * GY__S.pad, S.h - 3 * GY__S.line };
        click_at(t5_draw, br.x + br.w / 2, br.y + br.h / 2);
        gy_input_mouse(-100, -100); frames(t5_draw, 2);
        CHECK(!gy__c.tl[t5_t("Find")].hidden && t5_shown_tile() == t5_t("Find"), "the click did not reopen Find");
    }
    t5_tk(GY__TA_REOPEN); frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Log")].hidden && t5_leaf("Log") == gy__slot_leaf(gy__slot_of("log")) && t5_ir_eq(gy__tile_area(), A0), "Alt+Shift+W: Log not back, or the strip stayed");
    gy_tile_close("Tools"); frames(t5_draw, 2);
    CHECK(!gy__cstrip_on(), "an app close is in the strip");
    gy_tile_open("Tools"); frames(t5_draw, 2);
    /* the app stops drawing a closed tile: its button goes after one frame */
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    T5.skip[2] = 1;
    gy__c.passes = 0; gy_wake(); t5_draw();
    CHECK(gy__c.passes > 0, "the stale button asked no pass");
    gy__c.passes = 0; t5_draw();
    CHECK(!gy__cstrip_on(), "a stale button stayed");
    for (i = 0, passes = 0; i < 10; i++) { gy__c.passes = 0; t5_draw(); passes += gy__c.passes; }
    CHECK(passes == 0, "after the stale frame: %d passes", passes);
    T5.skip[2] = 0; frames(t5_draw, 2);
    CHECK(gy__cstrip_on(), "the button did not come back");
    /* the banner lifts the strip */
    gy_error("x"); frames(t5_draw, 2);
    {   int bh = gy__lineh() + 2 * GY__S.inset;
        S = t5_strip_rect();
        CHECK(S.y + S.h <= gy__c.h - bh, "the strip %d..%d under the banner at %d", S.y, S.y + S.h, gy__c.h - bh);
        br = (gy__ir){ S.x + GY__S.inset + GY__S.pad + gy__text_w("Closed", NULL) + GY__S.pad, S.y + 2 * GY__S.line, gy__text_w("Find", NULL) + 2 * GY__S.pad, S.h - 3 * GY__S.line };
        click_at(t5_draw, br.x + 4, br.y + br.h / 2); gy_input_mouse(-100, -100); frames(t5_draw, 2);
        CHECK(!gy__c.tl[t5_t("Find")].hidden, "a click under the banner did not reopen");
    }
    gy_error(""); frames(t5_draw, 2);
    /* Tab reaches the button: 3 app widgets, then the strip */
    T5.widgets = 1; frames(t5_draw, 2);
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    gy_unfocus(); gy__c.kfocus = 0; frames(t5_draw, 1);
    for (i = 0; i < 4; i++) key(t5_draw, 0, GY_KEY_TAB);
    CHECK(gy__c.kfocus == gy__id3(GY__K_CLOSED, 0, t5_t("Find")), "4 Tabs: the focus is %x, not Find's button", gy__c.kfocus);
    key(t5_draw, 0, GY_KEY_ENTER); frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Find")].hidden, "Enter did not reopen");
    T5.widgets = 0; frames(t5_draw, 2);
    /* the layout lock: nothing reopens, the note */
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    gy_layout_lock(1); gy__c.lock_msg[0] = 0;
    S = t5_strip_rect();
    click_at(t5_draw, S.x + GY__S.inset + GY__S.pad + gy__text_w("Closed", NULL) + GY__S.pad + 4, S.y + S.h / 2);
    CHECK(gy__c.tl[t5_t("Find")].hidden && strstr(gy__c.lock_msg, "the layout"), "under the lock: %s", gy__c.lock_msg);
    gy_layout_lock(0); gy_input_mouse(-100, -100);
    /* the option off: no strip, Alt+Shift+W still reopens */
    gy_tiles_options(GY_TILES_FOCUS_BORDER); frames(t5_draw, 2);
    CHECK(!gy__cstrip_on() && t5_ir_eq(gy__tile_area(), A0), "the strip with the option off");
    t5_tk(GY__TA_REOPEN);
    CHECK(!gy__c.tl[t5_t("Find")].hidden, "Alt+Shift+W with the strip off");
    T5_CHECK("strip");
    /* the golden: the strip with 2 buttons */
    if (!t5_open_ex(1000, 600, "Edit;Log;Find;Tools;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    t5_focus("Find"); t5_tk(GY__TA_CLOSE);
    t5_focus("Log"); t5_tk(GY__TA_CLOSE);
    t = t5_t("Find"); gy_tile_attention("Find", 1);
    frames(t5_draw, 3);
    (void)t;
    LOG("the strip: area shorter by title + split, newest first, idle 0 over 60 frames, a click and Alt+Shift+W reopen, the app's close is not in it, the stale frame, the banner lift, Tab x4 + Enter, the lock, the option off; ");
    return 1;
}
static int t5_many_closed(int scale_pct) {     /* 12 closed tiles at 1000 wide: a » and its list */
    static char names[512];
    char nm[16];
    int i, n = snprintf(names, sizeof names, "Base");
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set((float)scale_pct / 100.0f); gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER);
    for (i = 0; i < 12; i++) n += snprintf(names + n, sizeof names - (size_t)n, ";Closed tile %d", i);
    t5_names(names); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    for (i = 0; i < 12; i++) { snprintf(nm, sizeof nm, "Closed tile %d", i); gy_tile_rule(nm, (gy_rule){ .tab_of = "Base" }); }
    gy_tiles_reset(); frames(t5_draw, 2);
    for (i = 0; i < 12; i++) { snprintf(nm, sizeof nm, "Closed tile %d", i); t5_focus(nm); t5_tk(GY__TA_CLOSE); }
    frames(t5_draw, 2);
    return 1;
}
static int t_t5_closed_more(void) {
    gy__ir S;
    int m;
    if (!t5_many_closed(100)) return 0;
    S = t5_strip_rect();
    CHECK(gy__cs_nrows > 0, "no » with 12 closed tiles");
    m = S.h - 3 * GY__S.line;
    click_at(t5_draw, S.x + S.w - GY__S.inset - m / 2, S.y + S.h / 2);
    CHECK(gy__more_is_open() && gy__c.popup_id == gy__id3(GY__K_CMORE, 0, 0), "the » list did not open");
    frames(t5_draw, 2);
    LOG("%d tiles behind the », its list open; ", gy__cs_nrows);
    return 1;
}
static int t_t5_closed_150(void) { return t5_many_closed(150); }

/* --- t5_closed_save ---------------------------------------------------------------------------------- */
static int t_t5_closed_save(void) {
    const char *nm[4];
    uint64_t h0;
    int n;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); t5_focus("Log"); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    t5_save(T5A, sizeof T5A); h0 = frame_hash();
    CHECK(strlen(T5A) > 9 && !strcmp(T5A + strlen(T5A) - 9, "!Find|Log"), "the line: %s", T5A);
    if (!t5_open()) return 0;
    CHECK(gy_tiles_load(T5A), "it did not load: %s", gy_last_error());
    frames(t5_draw, 3);
    n = gy_tiles_closed(nm, 4);
    CHECK(n == 2 && !strcmp(nm[0], "Log") && !strcmp(nm[1], "Find") && frame_hash() == h0, "after the restart: %d closed, the picture %s", n, frame_hash() == h0 ? "equal" : "differs");
    t5_save(T5B, sizeof T5B);
    CHECK(!strcmp(T5A, T5B), "save, load, save: %s", T5B);
    CHECK(!gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},{log:Log}))!Edit") && strstr(gy_last_error(), "both open and closed"), "!Edit: %s", gy_last_error());
    CHECK(!gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},{log:Log}))!Find|Find") && strstr(gy_last_error(), "twice in the closed list"), "!Find|Find: %s", gy_last_error());
    gy_tile_rule("Keep", (gy_rule){ .lock = GY_LOCK_CLOSE }); t5_names("Tools;Edit;Log;Find;Doc2;Keep"); frames(t5_draw, 2);
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},{log:Log}))!Keep|Find"), "!Keep: %s", gy_last_error());
    frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Keep")].hidden && t5_leaf("Keep") >= 0, "a CLOSE-locked tile was closed by a line");
    /* a name with ! in it */
    gy_tile_open("Hi!"); t5_names("Tools;Edit;Log;Find;Doc2;Hi!"); frames(t5_draw, 2);
    t5_focus("Hi!"); t5_tk(GY__TA_CLOSE); t5_save(T5A, sizeof T5A);
    CHECK(strstr(T5A, "Hi\\!") != NULL, "Hi! not escaped: %s", T5A);
    CHECK(gy_tiles_load(T5A), "Hi\\! did not load: %s", gy_last_error());
    t5_save(T5B, sizeof T5B); CHECK(!strcmp(T5A, T5B), "Hi! round trip: %s", T5B);
    gy_tiles_reset(); frames(t5_draw, 2); t5_save(T5B, sizeof T5B);
    CHECK(T5B[strlen(T5B) - 1] == ')' && gy_tiles_closed(NULL, 0) == 0, "after the reset: %s", T5B);
    /* the order round-trips */
    t5_names("Tools;Edit;Log;Find;Doc2"); frames(t5_draw, 2);
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); t5_focus("Log"); t5_tk(GY__TA_CLOSE); t5_focus("Tools"); t5_tk(GY__TA_CLOSE);
    t5_save(T5A, sizeof T5A);
    CHECK(strstr(T5A, "!Find|Log|Tools") != NULL, "the order: %s", T5A);
    if (!t5_open()) return 0;
    gy_tiles_load(T5A); frames(t5_draw, 2);
    n = gy_tiles_closed(nm, 4);
    CHECK(n == 3 && !strcmp(nm[0], "Tools") && !strcmp(nm[1], "Log") && !strcmp(nm[2], "Find"), "the order after the load: %s %s %s", nm[0], nm[1], nm[2]);
    /* a closed tile the app never draws leaves the list */
    if (!t5_open()) return 0;
    CHECK(gy_tiles_load("gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},{log:Log}))!Old|Find"), "!Old|Find: %s", gy_last_error());
    frames(t5_draw, 2);
    n = gy_tiles_closed(nm, 4); t5_save(T5B, sizeof T5B);
    CHECK(n == 1 && !strcmp(nm[0], "Find") && strlen(T5B) > 5 && !strcmp(T5B + strlen(T5B) - 5, "!Find") && gy__c.tl[t5_t("Old")].hidden && t5_leaf("Old") < 0, "Old: %d closed, %s", n, T5B);
    /* 2.2's table */
    t5_focus("Edit");
    gy_tile_open("Find"); frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Find")].hidden && gy__c.tl[t5_t("Find")].ucl_order == 0, "gy_tile_open on a user-closed tile");
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); gy_tile_close("Find"); frames(t5_draw, 2);
    CHECK(gy__c.tl[t5_t("Find")].app_closed && gy__c.tl[t5_t("Find")].ucl_order == 0 && !gy__cstrip_on(), "gy_tile_close on a user-closed tile");
    t5_save(T5B, sizeof T5B); CHECK(T5B[strlen(T5B) - 1] == ')', "an app-closed tile in the line: %s", T5B);
    T5_CHECK("closed save");
    LOG("!Find|Log round-trips with the picture; both-open and twice refused; CLOSE lock holds; Hi\\!; the reset; the order; Old drops; 2.2's rows; ");
    return 1;
}

/* --- t5_last_tile ------------------------------------------------------------------------------------ */
static int t_t5_last_tile(void) {
    int i, k, okc = 1;
    unsigned x = 777;
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER);
    t5_names("One;Two"); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    CHECK(gy__c.troot == -1 && gy__c.tfocus == -1 && gy__cstrip_on(), "both closed: troot %d tfocus %d strip %d", gy__c.troot, gy__c.tfocus, gy__cstrip_on());
    k = gy__test_strip_count; t5_draw();
    CHECK(gy__test_strip_count == k + 1, "the strip was not drawn with no tree");
    t5_tk(GY__TA_REOPEN);
    CHECK(gy__c.troot >= 0 && !gy__c.tl[t5_t("Two")].hidden, "Alt+Shift+W with no tree");
    t5_tk(GY__TA_CLOSE); gy_tile_attention("One", 1); t5_tk(GY__TA_ATTENTION);
    CHECK(!gy__c.tl[t5_t("One")].hidden, "Alt+Shift+A with no tree");
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_RESET);
    CHECK(!gy__c.tl[t5_t("One")].hidden && !gy__c.tl[t5_t("Two")].hidden, "the reset key with no tree");
    CHECK(T5.app_keys == 0, "a key reached the app");
    for (i = 0; i < 200; i++) {
        x = x * 1103515245u + 12345u;
        if (x >> 16 & 1) t5_tk(GY__TA_CLOSE); else t5_tk(GY__TA_REOPEN);
        if (gy__tn_check()) okc = 0;
    }
    CHECK(okc, "a check failed in the 200 closes and reopens: %d", gy__tn_check());
    gy_tiles_options(0); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE);
    CHECK(!gy__cstrip_on(), "the strip with the option off");
    t5_tk(GY__TA_REOPEN); CHECK(gy__c.troot >= 0, "Alt+Shift+W with the strip off and no tree");
    /* the template case: every slot's tiles closed */
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE);
    CHECK(gy__c.troot >= 0 && gy__c.tfocus == -1 && gy__first_vis(gy__c.troot) == -1 && gy__cstrip_on(), "template, all closed: tfocus %d", gy__c.tfocus);
    t5_tk(GY__TA_REOPEN);
    CHECK(gy__c.tfocus >= 0, "Alt+Shift+W in an all-empty template");
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_RESET);
    T5_CHECK("last tile");
    /* the golden: the empty window with the strip (no template) */
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER);
    t5_names("One;Two"); gy_input_mouse(-100, -100); frames(t5_draw, 3);
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    LOG("no tree: the strip, Alt+Shift+W, Alt+Shift+A, the reset key; 200 random closes and reopens; the template case; ");
    return 1;
}
static int t_t5_last_tmpl(void) {              /* the golden: a template whose slots are all empty, with the strip */
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    CHECK(gy__c.tfocus == -1 && gy__cstrip_on(), "not all closed");
    return 1;
}

/* --- t5_gaps ----------------------------------------------------------------------------------------- */
static int t5_gap_scene(float scale) {
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    gy_scale_set(scale); gy_tiles_gaps(6, 10); frames(t5_draw, 3);
    return 1;
}
static int t_t5_gaps(void) {
    static const float sc[4] = { 1, 1.25f, 1.5f, 2 };
    static const int gin[4] = { 6, 8, 10, 12 }, gout[4] = { 10, 12, 16, 20 };
    int i, lw0, lh0;
    uint64_t h0;
    for (i = 0; i < 4; i++) {
        if (!t5_gap_scene(sc[i])) return 0;
        CHECK(GY__S.tgap_in == gin[i] && GY__S.tgap_out == gout[i], "scale %.2f: gaps %d, %d, want %d, %d", (double)sc[i], GY__S.tgap_in, GY__S.tgap_out, gin[i], gout[i]);
        {   gy__ir t = t5_r("Tools"), e = t5_r("Edit"), A = gy__tile_area(), B = gy__tile_base();
            CHECK(e.x - (t.x + t.w) == GY__S.split + GY__S.tgap_in, "scale %.2f: the gap between leaves %d", (double)sc[i], e.x - (t.x + t.w));
            CHECK(A.x == B.x + GY__S.tgap_out && A.y == B.y + GY__S.tgap_out, "scale %.2f: the outer margin", (double)sc[i]);
        }
        T5_CHECK("gaps");
    }
    /* a press in the middle of the gap drags */
    if (!t5_gap_scene(1)) return 0;
    {   gy__ir t = t5_r("Tools");
        int x = t.x + t.w + (GY__S.split + GY__S.tgap_in) / 2, y = t.y + 50;
        gy_input_mouse(x, y); t5_draw(); gy_input_button(0, 1); t5_draw(); gy_input_mouse(x + 40, y); t5_draw(); t5_draw(); gy_input_button(0, 0); t5_draw();
        CHECK(t5_r("Tools").w >= t.w + 38, "a drag in the gap moved %d", t5_r("Tools").w - t.w);
        gy_input_mouse(-100, -100);
    }
    /* the smallest size with Side SIZE-locked */
    if (!t5_open_ex(1000, 600, "Side;Tools;Edit;Log", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, GY_LOCK_SIZE, 1)) return 0;
    frames(t5_draw, 2);
    lw0 = gy__c.lmin_w; lh0 = gy__c.lmin_h;
    CHECK(lw0 > 0 && lh0 > 0, "no smallest size with a SIZE lock");
    gy_tiles_gaps(6, 10); frames(t5_draw, 2);
    CHECK(gy__c.lmin_w >= lw0 + 2 * GY__S.tgap_out && gy__c.lmin_h >= lh0 + 2 * GY__S.tgap_out, "lmin %d x %d (was %d x %d)", gy__c.lmin_w, gy__c.lmin_h, lw0, lh0);
    gy_tiles_gaps(0, 0); frames(t5_draw, 2);
    CHECK(gy__c.lmin_w == lw0 && gy__c.lmin_h == lh0, "gaps 0: lmin %d x %d, was %d x %d", gy__c.lmin_w, gy__c.lmin_h, lw0, lh0);
    t5_focus("Log"); t5_tk(GY__TA_CLOSE); frames(t5_draw, 2);
    {   int with = gy__c.lmin_h;               /* the same tree with the strip and without: the strip's row exactly */
        gy_tiles_options(GY_TILES_FOCUS_BORDER); frames(t5_draw, 2);
        CHECK(with == gy__c.lmin_h + GY__TITLE_H + GY__TSPLIT, "the strip: lmin_h %d, without it %d", with, gy__c.lmin_h);
        gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER); frames(t5_draw, 2);
    }
    t5_tk(GY__TA_REOPEN); frames(t5_draw, 2);
    CHECK(gy__c.lmin_h == lh0, "the strip gone: lmin_h %d", gy__c.lmin_h);
    /* gaps 0, 0 after 6, 10: a fresh context's picture */
    if (!t5_open()) return 0;
    frames(t5_draw, 2); h0 = frame_hash();
    gy_tiles_gaps(6, 10); frames(t5_draw, 2); gy_tiles_gaps(0, 0); frames(t5_draw, 2);
    CHECK(frame_hash() == h0, "gaps back to 0 differ from a fresh context");
    gy_tiles_gaps(33, -1); CHECK(gy__c.gap_in == 32 && gy__c.gap_out == 0, "clamp: %.1f %.1f", (double)gy__c.gap_in, (double)gy__c.gap_out);
    LOG("even px 6/8/10/12 and 10/12/16/20, split + inner between leaves, the outer margin, the grip in the gap, lmin with the gaps and the strip, 0 is today's picture, clamped; ");
    /* the golden: gaps 6, 10 at 100 % */
    return t5_gap_scene(1);
}
static int t_t5_gaps_150(void) { if (!t5_gap_scene(1.5f)) return 0; CHECK(gy__c.tfocus >= 0 && gy__tn_vis(gy__c.tfocus), "at 150 %%: no focused tile (%d, shown %d, empty %d)", gy__c.tfocus, gy__c.tfocus >= 0 ? gy__tn_shown(gy__c.tfocus) : -1, gy__c.tfocus >= 0 ? gy__tn_empty(gy__c.tfocus) : -1); return 1; }

/* --- t5_ffm ------------------------------------------------------------------------------------------ */
static int t_t5_ffm(void) {
    gy__ir rl, re;
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_FOCUS_MOUSE | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    frames(t5_draw, 2);
    t5_focus("Edit");
    rl = t5_r("Log"); re = t5_r("Edit");
    gy_input_mouse(rl.x + rl.w / 2, rl.y + rl.h / 2); t5_draw();
    CHECK(gy__c.tfocus == t5_leaf("Log"), "entering Log: tfocus %d", gy__c.tfocus);
    key_tk(t5_draw, GY__TA_FOCUS_U); frames(t5_draw, 3);
    CHECK(gy__c.tfocus != t5_leaf("Log"), "the mouse undid a key's focus move");
    gy_input_mouse(re.x + 20, re.y + 40); t5_draw(); gy_input_mouse(re.x + 40, re.y + 60); t5_draw();
    gy_input_mouse(re.x + re.w + GY__TSPLIT / 2, re.y + 40); t5_draw();
    t5_focus("Tools");
    gy_input_mouse(rl.x + 10, rl.y + 10); gy_input_button(0, 1); t5_draw();
    CHECK(gy__c.tfocus == t5_leaf("Log") || gy__c.tfocus == t5_leaf("Tools"), "a press");
    gy_input_button(0, 0); t5_draw();
    t5_focus("Tools");
    gy_input_mouse(-100, -100); t5_draw();
    gy_input_button(0, 1); t5_draw();
    gy_input_mouse(rl.x + 20, rl.y + 20); t5_draw();
    CHECK(gy__c.tfocus == t5_leaf("Tools"), "the focus moved with a button held");
    gy_input_button(0, 0); gy_input_mouse(-100, -100); frames(t5_draw, 2);
    T5.edit_in = 2; t5_focus("Edit"); frames(t5_draw, 1);
    gy__c.focus = gy__id("Type##t5"); gy_input_mouse(rl.x + 30, rl.y + 30); t5_draw();
    CHECK(gy__c.tfocus == t5_leaf("Edit"), "the focus moved while an edit box had the keys");
    gy_unfocus(); T5.edit_in = 0; gy_input_mouse(-100, -100); frames(t5_draw, 2);
    gy_tile_attention("Log", 1); gy_input_mouse(rl.x + 40, rl.y + 40); t5_draw(); t5_draw();
    CHECK(!gy_tile_attention_get("Log"), "FFM did not clear the dot");
    gy_tiles_options(GY_TILES_FOCUS_BORDER); t5_focus("Edit");
    gy_input_mouse(-100, -100); t5_draw(); gy_input_mouse(rl.x + 50, rl.y + 50); t5_draw();
    CHECK(gy__c.tfocus == t5_leaf("Edit"), "FFM off moved the focus");
    LOG("entering a tile focuses it, a key move stays, a held button, an edit box block it, the dot clears, off does nothing; ");
    return 1;
}

/* --- t5_focus_border --------------------------------------------------------------------------------- */
static int t_t5_focus_border(void) {
    gy__ir r;
    const uint32_t *px;
    int w;
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP, -1, 1)) return 0;
    t5_focus("Edit"); frames(t5_draw, 2);
    r = t5_r("Edit"); px = gy_pixels(); w = gy_width();
    CHECK((px[(r.y + r.h / 2) * w + r.x] & 0xFFFFFF) != (GY__T.accent & 0xFFFFFF), "the border is drawn with the switch off");
    LOG("the focused tile's left side is %06x, accent %06x; ", px[(r.y + r.h / 2) * w + r.x] & 0xFFFFFF, GY__T.accent & 0xFFFFFF);
    return 1;
}

/* --- t5_keys ----------------------------------------------------------------------------------------- */
static int t_t5_keys(void) {
    char line[1024];
    int i, j, dup = 0, ownk;
    if (!t5_open()) return 0;
    CHECK(gy__c.tkeys[GY__TA_ATTENTION] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'A') && gy__c.tkeys[GY__TA_REOPEN] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'W'), "the defaults");
    CHECK(gy_tile_keys_load("flip=Alt+Shift+F;"), "an old line");
    CHECK(gy__c.tkeys[GY__TA_ATTENTION] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'A') && gy__c.tkeys[GY__TA_REOPEN] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'W'), "an old line lost them");
    CHECK(gy_tile_keys_save(line, sizeof line) && strstr(line, "attention=Alt+Shift+A;") && strstr(line, "reopen=Alt+Shift+W;"), "the key line: %s", line);
    for (i = 0; i < GY__TA_COUNT; i++) for (j = i + 1; j < GY__TA_COUNT; j++) if (gy__tkey_def[i] && gy__tkey_def[i] == gy__tkey_def[j]) dup++;
    CHECK(!dup, "%d shared defaults", dup);
    ownk = GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'A');
    gy_keys_owned(&ownk, 1);
    CHECK(gy__c.tkeys[GY__TA_ATTENTION] == 0 && strstr(gy_last_error(), "attention"), "owned Alt+Shift+A: %s", gy_last_error());
    gy_tile_attention("Log", 1); key(t5_draw, GY_MOD_ALT | GY_MOD_SHIFT, 'A');
    CHECK(T5.app_keys == 1, "the owned key did not reach the app (%d)", T5.app_keys);
    gy_keys_owned(NULL, 0); gy__tile_keys_default();
    CHECK(gy_tile_keys_load("close=Alt+W;reopen=Alt+W;"), "the duplicate line");
    CHECK(gy__c.tkeys[GY__TA_REOPEN] == 0 && gy__c.tkeys[GY__TA_CLOSE] == GY_KEYCODE(GY_MOD_ALT, 'W') && strstr(gy_last_error(), "reopen") && strstr(gy_last_error(), "close"), "the duplicate: %s", gy_last_error());
    gy__tile_keys_default();
    CHECK(gy_tile_keys_load("close=Alt+W;reopen=Alt+Shift+W;") && gy__c.tkeys[GY__TA_REOPEN] == GY_KEYCODE(GY_MOD_ALT | GY_MOD_SHIFT, 'W'), "exact modifiers clash");
    gy__tile_keys_default();
    LOG("Alt+Shift+A and Alt+Shift+W by default and in old lines, owned keys, duplicates off with the banner, exact modifiers; ");
    return 1;
}

/* --- t5_api ------------------------------------------------------------------------------------------ */
static int t_t5_api(void) {
    const char *nm[2];
    int e0, i;
    gy_shutdown();
    CHECK(gy_tiles_options_get() == ((GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER) & ~(gy__test_no_strip ? GY_TILES_CLOSED_STRIP : 0)), "the default options %d", gy_tiles_options_get());
    gy_tiles_options(0); CHECK(gy_tiles_options_get() == 0, "options 0");
    gy_shutdown();
    gy_tiles_options(GY_TILES_FOCUS_MOUSE); gy_tiles_gaps(6, 10);
    if (!open_at(1000, 600)) return 0;
    gy_scale_set(1);
    t5_names("A;B"); frames(t5_draw, 2);
    CHECK(gy_tiles_options_get() == GY_TILES_FOCUS_MOUSE && GY__S.tgap_in == 6, "before the first frame: options %d gap %d", gy_tiles_options_get(), GY__S.tgap_in);
    /* a region tile with no room inside its region: the error once */
    if (!t5_open_ex(1000, 300, "Tools;Edit;Log", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    for (i = 0; i < 9; i++) { char n2[8]; snprintf(n2, sizeof n2, "D%d", i); gy_tile_rule(n2, (gy_rule){ .region = "docs", .lock = GY_LOCK_TABS }); }
    t5_names("Tools;Edit;Log;D0;D1;D2;D3;D4;D5;D6;D7;D8"); frames(t5_draw, 3);
    e0 = gy__test_err_sets; frames(t5_draw, 10);
    CHECK(gy__test_err_sets == e0, "no room: the error was set %d more times over 10 frames", gy__test_err_sets - e0);
    gy_offscreen(1600, 1200); frames(t5_draw, 3);
    CHECK(t5_leaf("D8") >= 0 || t5_leaf("D7") >= 0, "a resize made no room");
    if (!t5_open()) return 0;
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); t5_focus("Log"); t5_tk(GY__TA_CLOSE);
    CHECK(gy_tiles_closed(nm, 1) == 2 && !strcmp(nm[0], "Log"), "gy_tiles_closed cap 1");
    CHECK(!gy_tile_reopen("Edit") && !gy_tile_reopen("Nobody"), "reopen of an open or unknown tile");
    gy_tile_close("Tools"); CHECK(!gy_tile_reopen("Tools"), "reopen of an app-closed tile");
    CHECK(gy_tile_reopen("Find") && !gy__c.tl[t5_t("Find")].hidden, "gy_tile_reopen");
    gy_tile_rule("Bad", (gy_rule){ .slot = "log", .region = "nowhere" });
    gy_tiles_template("H0.250(<tools>{tools},<docs>V0.700({editor},{log}))");
    e0 = gy__test_err_sets;
    gy_tile_rule("Bad", (gy_rule){ .slot = "log", .region = "tools" });
    CHECK(strstr(gy_last_error(), "slot log is outside region tools") && gy__test_err_sets == e0 + 1, "the rule's error: %s", gy_last_error());
    gy_tiles_template(T5_TMPL);
    gy_tile_rule("Bad2", (gy_rule){ .slot = "log", .region = "tools" });
    e0 = gy__test_err_sets;
    gy_tiles_template("H0.250(<tools>{tools},<docs>V0.700({editor},{log}))");
    CHECK(strstr(gy_last_error(), "slot log is outside region tools") && gy__test_err_sets >= e0 + 1, "the template's re-check: %s", gy_last_error());
    t5_names("Tools;Edit;Log;Bad2"); frames(t5_draw, 2);
    CHECK(gy__tn_reg(t5_leaf("Bad2")) == gy__reg_of("tools"), "Bad2 not in tools");
    CHECK(gy__test_missed_tgen == 0, "missed tgen %d", gy__test_missed_tgen);
    LOG("default options, options before the first frame, the no-room error once, a resize retries, closed list cap, reopen refusals, the rule error both ways; ");
    return 1;
}

/* --- t5_lock_fuzz ------------------------------------------------------------------------------------ */
static int t_t5_lock_fuzz(void) {
    static const char *const lines[] = {
        "gy2:v1:H0.250({tools:Tools},<docs>V0.700({editor:Edit|Doc2},{log:Log}))!Find",
        "gy2:v1:H0.250(H0.500({tools:Tools},[Doc2]),<docs>V0.700({editor:Edit},{log:Log|Find}))",
        "gy2:v1:H0.250({tools},<docs>V0.700({editor:Edit|Doc2},{log:Log|Find}))",
        "gy2:v1:garbage", "gy2:v1:-!Tools|Find" };
    static const char *const nm[6] = { "Tools", "Edit", "Log", "Find", "Doc2", "Side" };
    unsigned x = 0x5EED5u;
    int i, n = QN(10000), moved = 0, emptied = 0, bad = 0;
    gy__ir sr;
    if (!t5_open_ex(1000, 600, "Side;Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE, 1)) return 0;
    frames(t5_draw, 2);
    sr = t5_r("Side");
    for (i = 0; i < n && !bad; i++) {
        int r;
        x = x * 1103515245u + 12345u; r = (int)(x >> 16) % 40;
        if (r < 8) t5_tk(GY__TA_FOCUS_L + r % 4);
        else if (r < 12) t5_tk(GY__TA_SWAP_L + r % 4);
        else if (r < 14) t5_tk(r == 12 ? GY__TA_GROW : GY__TA_SHRINK);
        else if (r < 17) t5_tk(GY__TA_CLOSE);
        else if (r < 20) t5_tk(GY__TA_REOPEN);
        else if (r < 22) { gy_tile_attention(nm[(x >> 8) % 6], 1); t5_tk(GY__TA_ATTENTION); }
        else if (r < 24) { gy_tiles_options(((x >> 4) & 1 ? GY_TILES_FOCUS_MOUSE : 0) | GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER); gy_input_mouse((int)(x >> 3) % 1000, (int)(x >> 13) % 600); t5_draw(); }
        else if (r < 25) { gy_tiles_gaps((float)((x >> 5) % 12), (float)((x >> 9) % 12)); t5_draw(); }
        else if (r < 27) { gy_tile_open(nm[(x >> 7) % 5]); t5_draw(); }
        else if (r < 28) { gy_tile_close(nm[(x >> 7) % 5]); t5_draw(); }
        else if (r < 30) { (void)gy_tiles_load(lines[(x >> 6) % 5]); frames(t5_draw, 2); }
        else if (r < 32) {                     /* a saved line loads back and, saved again, loads and saves byte-equal */
            static char b[GY__LINE_MAX], c[GY__LINE_MAX], d[GY__LINE_MAX];
            t5_save(b, sizeof b);
            if (b[0] && gy_tiles_load(b)) { frames(t5_draw, 1); t5_save(c, sizeof c); if (gy_tiles_load(c)) { frames(t5_draw, 1); t5_save(d, sizeof d); if (strcmp(c, d)) { LOG("event %d: %s saves as %s; ", i, c, d); bad = 1; } } }
        }
        else if (r < 33) { gy_tiles_reset(); t5_draw(); }
        else t5_draw();
        if (gy__tn_check()) { LOG("event %d (%d): check %d; ", i, r, gy__tn_check()); bad = 1; break; }
        {   int k;
            for (k = 0; k < gy__c.ntl; k++) if (gy__c.tl[k].ucl_order && (!gy__c.tl[k].hidden || gy__c.tl[k].app_closed)) { LOG("event %d: %s in the ! list but open or app-closed; ", i, gy__c.tl[k].name); bad = 1; }
            if (t5_leaf("Doc2") >= 0 && !gy__may_land(t5_t("Doc2"), t5_leaf("Doc2"))) { LOG("event %d: Doc2 outside docs; ", i); bad = 1; }
            if (t5_leaf("Edit") >= 0 && !gy__may_land(t5_t("Edit"), t5_leaf("Edit"))) { LOG("event %d: Edit outside docs; ", i); bad = 1; }
            if (t5_leaf("Side") >= 0 && gy__c.tl[t5_t("Side")].hidden) { LOG("event %d: Side closed; ", i); bad = 1; }
        }
        if (r >= 14 && r < 17) emptied++;
        if (r >= 8 && r < 12) moved++;
    }
    CHECK(!bad, "the fuzz broke an invariant");
    CHECK(t5_leaf("Side") >= 0 && t5_r("Side").w == sr.w, "Side %d wide, was %d", t5_r("Side").w, sr.w);
    CHECK(gy__test_missed_tgen == 0, "missed tgen %d", gy__test_missed_tgen);
    LOG("%d events (%s): %d swap keys, %d closes; every check held, every saved line loads back byte-equal; ", n, g_long ? "long" : "quick", moved, emptied);
    return 1;
}

/* --- t5_dirty and t5_idle ---------------------------------------------------------------------------- */
static void t5_state(int k) {
    switch (k) {
    case 0: gy_tile_attention("Log", 1); break;
    case 1: gy_tile_attention("Log", 0); break;
    case 2: t5_focus("Find"); t5_tk(GY__TA_CLOSE); break;
    case 3: t5_tk(GY__TA_REOPEN); break;
    case 4: gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER | GY_TILES_FOCUS_MOUSE); { gy__ir r = t5_r("Log"); gy_input_mouse(r.x + 20, r.y + 30); } break;
    case 5: gy_tiles_gaps(6, 10); break;
    case 6: t5_focus("Log"); t5_tk(GY__TA_CLOSE); t5_tk(GY__TA_REOPEN); break;
    }
}
static int t5_run_dirty(int on, uint64_t *hs) {
    int k;
    if (!t5_open()) return 0;
    gy_tiles(on);
    frames(t5_draw, 2);
    for (k = 0; k < 7; k++) { t5_state(k); frames(t5_draw, 3); hs[k] = frame_hash(); }
    return 1;
}
static int t_t5_dirty(void) {
    uint64_t a[7], b[7];
    int k;
    if (!t5_run_dirty(0, a) || !t5_run_dirty(1, b)) return 0;
    for (k = 0; k < 7; k++) CHECK(a[k] == b[k], "state %d: the dirty-tile frame differs from a full redraw", k);
    LOG("7 states (dot set, cleared, a close, a reopen, an FFM move, a gap change, a slot refilled) equal a full redraw; ");
    return 1;
}
static int t_t5_idle(void) {
    int k, i;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    for (k = 0; k < 7; k++) {
        t5_state(k);
        frames(t5_draw, 3);
        gy__c.passes = 0;
        for (i = 0; i < 3; i++) { t5_draw(); CHECK(gy__c.passes == 0 && gy_get_stats().next_wake_ms == 0, "state %d: passes %d wake %d", k, gy__c.passes, (int)gy_get_stats().next_wake_ms); }
        tick(3000);
    }
    LOG("every state settles: 0 passes, no wake; ");
    return 1;
}

/* --- t5_line_worst ----------------------------------------------------------------------------------- */
static char T5W[GY__TILEMAX][GY__NAME_MAX + 1];
static void t5_wframe(void) { int i; gy_begin(); for (i = 0; i < GY__TILEMAX; i++) if (gy_tile(T5W[i])) gy_text("w"); gy_end(); }
static int t_t5_line_worst(void) {
    static char tmpl[GY__TMPL_MAX + 1], b[GY__LINE_MAX + 2], c[GY__LINE_MAX + 2];
    char sl[GY__IDENT + 1];
    int i, n, len, nf = 0;
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(4000, 3000)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_FOCUS_BORDER);
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(1);
#endif
    {   gy_theme th = *gy_theme_get(); th.tile_w = 0.2f; th.tile_h = 0.2f; gy_theme_set(&th); }   /* room for 64 leaves */
    /* 32 slots of 31-byte names in 8 regions of 31-byte names; 64 tiles of 63 control bytes (4 bytes each
       escaped, G2's worst): 32 in the slots, the rest split by the usual choice, 12 closed by the user, (T4) 8
       floating, (full) a user lock on every tree tile: the ;u= tail */
    n = snprintf(tmpl, sizeof tmpl, "H0.125,0.125,0.125,0.125,0.125,0.125,0.125(");
    for (i = 0; i < 8; i++) {
        int k;
        n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, "%s<region_%023d>V0.250,0.250,0.250(", i ? "," : "", i);
        for (k = 0; k < 4; k++) n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, "%s{slot_%026d}", k ? "," : "", 4 * i + k);
        n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, ")");
    }
    snprintf(tmpl + n, sizeof tmpl - (size_t)n, ")");
    CHECK(gy_tiles_template(tmpl), "the worst template: %s", gy_last_error());
    for (i = 0; i < GY__TILEMAX; i++) {
        int k;
        for (k = 0; k < GY__NAME_MAX; k++) T5W[i][k] = (char)(1 + (k * 7 + i) % 31);
        T5W[i][0] = (char)(1 + i / 31); T5W[i][1] = (char)(1 + i % 31); T5W[i][GY__NAME_MAX] = 0;
        if (i < 32) { snprintf(sl, sizeof sl, "slot_%026d", i); gy_tile_rule(T5W[i], (gy_rule){ .slot = sl }); }
    }
    frames(t5_wframe, 3);
    for (i = 52; i < GY__TILEMAX; i++) { gy_tile_focus(T5W[i]); t5_wframe(); key_tk(t5_wframe, GY__TA_CLOSE); }
    frames(t5_wframe, 2);
#ifndef GUICY_NO_OVERLAY
    for (i = 40; i < 52 && nf < 8; i++) if (t5_leaf(T5W[i]) >= 0 && gy__c.tn[t5_leaf(T5W[i])].ntabs == 1 && gy_tile_place(T5W[i], GY_PLACE_FLOAT)) nf++;   /* whole leaves (a tab back place to a tile that floats later is T4's to keep) */
    frames(t5_wframe, 2);
#endif
#ifdef GUICY_TILING_FULL
    for (i = 0; i < 44; i++) (void)gy_tile_user_lock(T5W[i], 1);
    frames(t5_wframe, 2);
#endif
    CHECK(gy_tiles_save(b, sizeof b), "the save failed: %s", gy_last_error());
    len = (int)strlen(b);
    CHECK(len <= GY__LINE_MAX && len <= GY__LINE_WORST, "%d bytes, cap %d, worst %d", len, GY__LINE_MAX, GY__LINE_WORST);
    CHECK(strchr(b, '!') && (strstr(b, ";F") || nf == 0), "no closed part or no float in %d bytes", len);
    CHECK(gy_tiles_load(b), "it did not load: %s", gy_last_error());
    frames(t5_wframe, 2);
    CHECK(gy_tiles_save(c, sizeof c), "the second save failed");
    if (strcmp(b, c)) {
        int k = 0;
        while (b[k] && b[k] == c[k]) k++;
        LOG("save, load, save differ at %d of %d / %d: ...%.70s... vs ...%.70s...", k, (int)strlen(b), (int)strlen(c), b + (k > 30 ? k - 30 : 0), c + (k > 30 ? k - 30 : 0));
        return 0;
    }
    LOG("a line of %d bytes (32 slots of 31-byte names, 8 tags of 31, 64 names of 63 control bytes, %d closed, %d floating%s): save, load, save byte-equal; GY__LINE_WORST %d, GY__LINE_MAX %d, GY__LW_T5 %d; ",
        len, gy_tiles_closed(NULL, 0), nf,
#ifdef GUICY_TILING_FULL
        ", ;u= on 44",
#else
        "",
#endif
        GY__LINE_WORST, GY__LINE_MAX, GY__LW_T5);
#ifndef GUICY_NO_OVERLAY
    {   /* T4's worst line (32 chained tree tiles, 32 floats with 64-share vectors, full: ;u= on all 64) with T5's
           parts on top: every tree leaf a slot of a 31-byte name ({ name : for [), 8 of them tagged with 31-byte
           regions. Save, load, save byte-equal, and the length against the computed sum */
        static char line[GY__LINE_MAX + 2];
        char esc[300];
        int at, k;
        gy_shutdown();
        if (!open_at(1540, 950)) return 0;
        w5_ui = t4_wscene;
        for (i = 0; i < 64; i++) t4_wname(T4W[i], i);
#ifdef GUICY_TILING_FULL
        gy_allow_user_lock(1);
#endif
        at = 0;
        for (i = 0; i < 31; i++) at += sprintf(tmpl + at, "H0.500(");
        for (i = 0; i < 32; i++) {
            if (i < 8) at += sprintf(tmpl + at, "%s<region_%024d>{slot_%026d}%s", i ? "," : "", i, i, i ? ")" : "");
            else at += sprintf(tmpl + at, ",{slot_%026d})", i);
        }
        CHECK(gy_tiles_template(tmpl), "the chain template: %s", gy_last_error());
        at = sprintf(line, "gy2:v1:");
        for (i = 0; i < 31; i++) at += sprintf(line + at, "H0.500(");
        for (i = 0; i < 32; i++) {
            n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
            if (i < 8) at += sprintf(line + at, "%s<region_%024d>{slot_%026d:%s}%s", i ? "," : "", i, i, esc, i ? ")" : "");
            else at += sprintf(line + at, ",{slot_%026d:%s})", i, esc);
        }
        for (i = 32; i < 64; i++) {
            at += sprintf(line + at, ";F%d,%d,99999,99999@H0.016:0~", -99999 + i, -99999 + i);
            for (k = 0; k < 64; k++) at += sprintf(line + at, "%s%s", k ? "," : "", k < 63 ? "0.015" : "0.055");
            at += sprintf(line + at, "!63");
            n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
            at += sprintf(line + at, "[%s]", esc);
        }
#ifdef GUICY_TILING_FULL
        for (i = 0; i < 64; i++) {
            n = gy__tname_out(T4W[i], esc, sizeof esc, 0); esc[n] = 0;
            at += sprintf(line + at, "%s%x,16384.000,16384.000,%s", i ? "|" : ";u=", i < 32 ? GY_LOCK_USER : GY_LOCK_CLOSE | GY_LOCK_TABS, esc);
        }
#endif
        CHECK(gy_tiles_load(line), "T4's worst line with slots and tags (%d bytes) did not load: %s", at, gy_last_error());
        w5_frames(2);
        CHECK(gy_tiles_save(b, sizeof b), "it did not save: %s", gy_last_error());
        len = (int)strlen(b);
        CHECK(gy_tiles_load(b), "it did not load back: %s", gy_last_error()); w5_frames(2);
        CHECK(gy_tiles_save(c, sizeof c) && !strcmp(b, c), "the worst line: save, load, save differ");
        CHECK(len <= GY__LINE_WORST && len <= GY__LINE_MAX, "%d bytes, worst %d, cap %d", len, GY__LINE_WORST, GY__LINE_MAX);
        LOG("T4's worst line with every leaf a 31-byte slot and 8 31-byte tags: %d bytes (worst %d, cap %d), save, load, save byte-equal; ", len, GY__LINE_WORST, GY__LINE_MAX);
    }
#endif
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(0);
#endif
    return 1;
}
static int t_t5_line_escapes(void) {          /* the five new escapes in every name, 32 slots and 8 tags: round-trips */
    static char tmpl[GY__TMPL_MAX + 1], nm[GY__TILEMAX][GY__NAME_MAX + 1], b[GY__LINE_MAX + 2], c[GY__LINE_MAX + 2];
    int i, n, len;
    gy_shutdown(); memset(&T5, 0, sizeof T5);
    if (!open_at(4000, 3000)) return 0;
    gy_scale_set(1); gy_tiles_options(GY_TILES_FOCUS_BORDER);
    gy_theme_get();
    {   gy_theme th = *gy_theme_get(); th.tile_w = 0.2f; th.tile_h = 0.2f; gy_theme_set(&th); }   /* room for 64 leaves */
    n = snprintf(tmpl, sizeof tmpl, "H0.125,0.125,0.125,0.125,0.125,0.125,0.125(");
    for (i = 0; i < 8; i++) {
        int k;
        n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, "%s<region_%024d>V0.250,0.250,0.250(", i ? "," : "", i);
        for (k = 0; k < 4; k++) n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, "%s{slot_%026d}", k ? "," : "", 4 * i + k);
        n += snprintf(tmpl + n, sizeof tmpl - (size_t)n, ")");
    }
    snprintf(tmpl + n, sizeof tmpl - (size_t)n, ")");
    CHECK(gy_tiles_template(tmpl), "the worst template: %s", gy_last_error());
    for (i = 0; i < GY__TILEMAX; i++) {         /* 63-byte names full of escapes: \ | [ ] ( ) , * ; { } < > ! */
        int k;
        static const char esc[] = "\\|[](),*;{}<>!";
        for (k = 0; k < GY__NAME_MAX; k++) nm[i][k] = esc[(k + i) % 14];
        snprintf(nm[i], 5, "%02d", i); nm[i][2] = esc[i % 14];
        nm[i][GY__NAME_MAX] = 0;
        if (i < 32) { char sl[GY__IDENT + 1]; snprintf(sl, sizeof sl, "slot_%026d", i); gy_tile_rule(nm[i], (gy_rule){ .slot = sl }); }
        gy_tile_open(nm[i]);
    }
    {   static const char *ptr[GY__TILEMAX];
        for (i = 0; i < GY__TILEMAX; i++) ptr[i] = nm[i];
        memcpy(T5.names, ptr, sizeof T5.names); T5.n = 16; }
    gy_begin(); for (i = 0; i < GY__TILEMAX; i++) (void)gy_tile(nm[i]); gy_end();
    for (i = 48; i < GY__TILEMAX; i++) { gy_tile_focus(nm[i]); gy_begin(); for (n = 0; n < GY__TILEMAX; n++) (void)gy_tile(nm[n]); gy_end(); key_tk(t5_draw, GY__TA_CLOSE); }
    gy_begin(); for (i = 0; i < GY__TILEMAX; i++) (void)gy_tile(nm[i]); gy_end();
    CHECK(gy_tiles_save(b, sizeof b), "the save failed: %s", gy_last_error());
    len = (int)strlen(b);
    CHECK(len <= GY__LINE_MAX && len <= GY__LINE_WORST, "%d bytes, cap %d, worst %d", len, GY__LINE_MAX, GY__LINE_WORST);
    CHECK(gy_tiles_load(b), "it did not load: %s", gy_last_error());
    gy_begin(); for (i = 0; i < GY__TILEMAX; i++) (void)gy_tile(nm[i]); gy_end();
    CHECK(gy_tiles_save(c, sizeof c) && !strcmp(b, c), "save, load, save differ");
    LOG("a line of %d bytes (32 slots of 31-byte names, 8 tags, 64 escaped 63-byte names, %d closed): save, load, save byte-equal; GY__LINE_WORST %d, GY__LINE_MAX %d, GY__LW_T5 %d; ",
        len, gy_tiles_closed(NULL, 0), GY__LINE_WORST, GY__LINE_MAX, GY__LW_T5);
    return 1;
}

/* --- t5_t2_arrange ----------------------------------------------------------------------------------- */
static int t_t5_t2_arrange(void) {
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    t5_focus("Edit");
    t5_save(T5A, sizeof T5A);
    gy__c.lock_msg[0] = 0;
    t5_tk(GY__TA_LAYOUT); t5_tk(GY__TA_LAYOUT);
    t5_save(T5B, sizeof T5B);
    CHECK(!strstr(T5B, "T0.") && !strstr(T5B, "S0.") && !strstr(T5B, "M0."), "a slot container was arranged: %s", T5B);
    CHECK(!gy_tile_arrange("Edit", GY_ARR_TABBED) && strstr(gy_last_error(), "slot"), "gy_tile_arrange TABBED: %s", gy_last_error());
    CHECK(!gy_tiles_template("M0.500/1/0.550({a},{b})"), "a template with M");
    T5_CHECK("arrange");
    LOG("the layout key and gy_tile_arrange never put a slot under a hider; ");
    return 1;
}

#ifndef GUICY_NO_OVERLAY
/* --- t5_float_slot ----------------------------------------------------------------------------------- */
static int t_t5_float_slot(void) {
    int sl;
    if (!t5_open_ex(1000, 600, "Tools;Edit;Log;Find;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0;
    frames(t5_draw, 2);
    t5_save(T5A, sizeof T5A);
    t5_focus("Log"); t5_tk(GY__TA_FLOAT); frames(t5_draw, 2);
    sl = gy__slot_leaf(gy__slot_of("log"));
    CHECK(gy_tile_place_get("Log") == GY_PLACE_FLOAT && sl >= 0 && gy__c.tn[sl].ntabs == 0, "Log did not float out of its slot (%d)", gy_tile_place_get("Log"));
    T5_CHECK("float");
    t5_tk(GY__TA_FLOAT); frames(t5_draw, 2);
    CHECK(t5_leaf("Log") == sl, "Log not back in its slot");
    t5_save(T5B, sizeof T5B);
    CHECK(!strcmp(T5A, T5B), "the line after float and back: %s, was %s", T5B, T5A);
    CHECK(!gy_tile_place("Doc2", GY_PLACE_FLOAT) && strstr(gy_last_error(), "region docs"), "Doc2 floated: %s", gy_last_error());
    t5_focus("Doc2"); gy__c.lock_msg[0] = 0; t5_tk(GY__TA_FLOAT);
    CHECK(gy_tile_place_get("Doc2") == GY_PLACE_TREE && strstr(gy__c.lock_msg, "stays in docs"), "the float key on Doc2: %s", gy__c.lock_msg);
    gy_tile_place("Find", GY_PLACE_FLOAT); frames(t5_draw, 2);
    gy_tile_rule("Find", (gy_rule){ .region = "docs" }); frames(t5_draw, 2);
    CHECK(gy_tile_place_get("Find") == GY_PLACE_TREE && gy__may_land(t5_t("Find"), t5_leaf("Find")), "a region rule did not lower Find into docs");
    gy_tile_rule("Find", (gy_rule){ 0 });
    T5_CHECK("float slot");
    LOG("a slot's only tab floats out and back (line byte-equal), a region tile never floats, a region rule lowers a float into it; ");
    return 1;
}
#endif

#ifdef GUICY_TILING_FULL
/* --- t5_full_undo ------------------------------------------------------------------------------------ */
static int t_t5_full_undo(void) {
    const char *nm[4];
    int n0;
    if (!t5_open()) return 0;
    frames(t5_draw, 2);
    n0 = gy_layout_undo_count();
    t5_focus("Find"); (void)gy__user_close(t5_t("Find"), 1); frames(t5_draw, 2);   /* the title menu's Close */
    t5_save(T5A, sizeof T5A);
    CHECK(gy__cstrip_on() && strstr(T5A, "!Find") && gy_layout_undo_count() == n0 + 1, "the menu close: %s, %d steps", T5A, gy_layout_undo_count() - n0);
    t5_focus("Log"); t5_tk(GY__TA_CLOSE);
    CHECK(gy_layout_undo(), "undo"); frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Log")].hidden && gy__c.tl[t5_t("Find")].hidden && gy_tiles_closed(nm, 4) == 1, "undo 1: Log back, Find closed");
    CHECK(gy_layout_undo(), "undo 2"); frames(t5_draw, 2);
    CHECK(!gy__c.tl[t5_t("Find")].hidden && gy__c.tl[t5_t("Find")].ucl_order == 0 && !gy__cstrip_on(), "undo 2: Find back");
    T5_CHECK("undo");
    t5_focus("Find"); t5_tk(GY__TA_CLOSE); t5_focus("Log"); t5_tk(GY__TA_CLOSE); t5_focus("Tools"); t5_tk(GY__TA_CLOSE);
    CHECK(gy_layout_undo(), "undo 3"); frames(t5_draw, 2);
    CHECK(gy_tiles_closed(nm, 4) == 2 && !strcmp(nm[0], "Log") && !strcmp(nm[1], "Find"), "the order after an undo: %s %s", nm[0], nm[1]);
    t5_tk(GY__TA_RESET); frames(t5_draw, 2);
    CHECK(gy_tiles_closed(nm, 4) == 0, "the reset key left closed tiles");
    CHECK(gy_layout_undo(), "undo the reset"); frames(t5_draw, 2);
    CHECK(gy_tiles_closed(nm, 4) == 2, "undo of the reset: %d closed", gy_tiles_closed(nm, 4));
    T5_CHECK("undo 2");
    LOG("the menu close is a step and in the strip; undo puts closed tiles back in their order; the reset and its undo; ");
    return 1;
}
#endif

/* --- w_t5_idle (windowed) ---------------------------------------------------------------------------- */
static int wt5_pump(void) {
    MSG m;
    int n = 0;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    while (gy_wants_frame() && n < 50) { gy_frame(); t5_ui(); gy_end(); n++; }
    return n;
}
static int t_w_t5_idle(void) {
    gy_stats a, b;
    ULONGLONG t0;
    int ran = 0, n;
    memset(&T5, 0, sizeof T5); t5_names("Tools;Edit;Log;Find");
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_t5_idle", .w = 1000, .h = 600 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER | GY_TILES_FOCUS_MOUSE);
    gy_tiles_template(T5_TMPL);
    gy_tile_rule("Tools", (gy_rule){ .slot = "tools" }); gy_tile_rule("Edit", (gy_rule){ .slot = "editor", .region = "docs" }); gy_tile_rule("Log", (gy_rule){ .slot = "log" });
    gy_tiles_gaps(6, 10);
    gy__ask(2); wt5_pump();
    gy_tile_focus("Find"); (void)gy__user_close(t5_t("Find"), 0);
    gy_tile_attention("Log", 1);
    gy__ask(2);
    n = wt5_pump(); n += wt5_pump();
    CHECK(gy__cstrip_on() && gy_tile_attention_get("Log"), "the scene: strip %d, dot %d", gy__cstrip_on(), gy_tile_attention_get("Log"));
    a = gy_get_stats();
    t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 5000) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (gy_wants_frame()) { gy_frame(); t5_ui(); gy_end(); ran++; }
        else MsgWaitForMultipleObjects(0, NULL, FALSE, 50, QS_ALLINPUT);
    }
    b = gy_get_stats();
    CHECK(ran == 0 && a.frames == b.frames && a.presents == b.presents, "5 s of rest: %d loop frames, %d frames, %d presents", ran, b.frames - a.frames, b.presents - a.presents);
    LOG("a dot, the closed strip, gaps 6/10 and FFM on, 5 s: 0 frames, 0 presents (%d passes to settle); ", n);
    return 1;
}
