/* L1 tests: developer locks (included by gytest.c). The scene: "Side" (a rule: the left side, 200 DIPs,
   with the lock under test), then "Main" and "Log". */

static void l1_scene(void) {
    gy_begin();
    if (gy_tile("Side")) gy_text("side panel");
    if (gy_tile("Main")) gy_text("main");
    if (gy_tile("Log")) gy_text("log");
    gy_end();
}
static int l1_open_w(int lock, float side_w, int w, int h) {
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(1);
    gy_tile_rule("Side", (gy_rule){ .side = GY_SIDE_LEFT, .w = side_w, .lock = lock });
    gy_input_mouse(-100, -100);
    frames(l1_scene, 3);
    return 1;
}
static int l1_tall;
static int l1_open(int lock) { return l1_open_w(lock, 200, 900, l1_tall ? 800 : 500); }
static int l1_leaf(const char *nm) { int t = gy__tile_find(gy__hash(nm, 0x711E)); return t >= 0 ? gy__tile_leaf(t) : -1; }
static gy__ir l1_r(const char *nm) { int l = l1_leaf(nm); gy__ir z = { 0, 0, 0, 0 }; return l >= 0 ? gy__c.tn[l].r : z; }
static void l1_focus(const char *nm) { gy_tile_focus(nm); l1_scene(); }
static void l1_drag(int x0, int y0, int x1, int y1) {
    gy_input_mouse(x0, y0); l1_scene();
    gy_input_button(0, 1); l1_scene();
    gy_input_mouse((x0 + x1) / 2, (y0 + y1) / 2); l1_scene();
    gy_input_mouse(x1, y1); l1_scene(); l1_scene();
    gy_input_button(0, 0); l1_scene();
    gy_input_mouse(-100, -100); frames(l1_scene, 2);
}
/* the user's actions, each guarded by one flag */
static void a_swap(void) { l1_focus("Side"); key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT); }
static void a_grow(void) { l1_focus("Side"); key(l1_scene, GY_MOD_ALT, GY_KEY_PLUS); }
static void a_divider(void) { gy__ir r = l1_r("Side"); int x = r.x + r.w + gy__c.rs.split / 2; l1_drag(x, r.y + r.h / 2, x + 90, r.y + r.h / 2); }
static void a_flip(void) { l1_focus("Side"); key_tk(l1_scene, GY__TA_FLIP); }
static void a_close(void) { l1_focus("Side"); key_tk(l1_scene, GY__TA_CLOSE); }
static void a_stack(void) {                    /* Main's title dropped on the middle of Side */
    gy__ir m = l1_r("Main"), s = l1_r("Side");
    l1_drag(m.x + 20, m.y + gy__c.rs.title / 2, s.x + s.w / 2, s.y + s.h / 2);
}
static void a_drag_out(void) {                 /* Side's title dropped on Main (a swap) */
    gy__ir m = l1_r("Main"), s = l1_r("Side");
    l1_drag(s.x + 20, s.y + gy__c.rs.title / 2, m.x + 10, m.y + m.h - 10);
}

static int l1_case(const char *what, int flag, void (*act)(void)) {
    char a[512], b[512];
    int refused, changed;
    if (!l1_open(flag)) return 0;
    gy_tiles_save(a, sizeof a); act(); gy_tiles_save(b, sizeof b);
    refused = !strcmp(a, b) && strstr(gy__c.lock_msg, "Locked:") != NULL;
    if (!l1_open(0)) return 0;
    gy_tiles_save(a, sizeof a); act(); gy_tiles_save(b, sizeof b);
    changed = strcmp(a, b) != 0;
    if (!refused || !changed) { LOG("%s: locked %s, unlocked %s; ", what, refused ? "refused" : "NOT refused", changed ? "changed" : "NOT changed"); return 0; }
    return 1;
}
static int t_l1_flags(void) {
    int ok = 1;
    ok &= l1_case("swap key (MOVE)", GY_LOCK_MOVE, a_swap);
    ok &= l1_case("drag its title (MOVE)", GY_LOCK_MOVE, a_drag_out);
    ok &= l1_case("grow key (SIZE)", GY_LOCK_SIZE, a_grow);
    ok &= l1_case("divider drag (SIZE)", GY_LOCK_SIZE, a_divider);
    l1_tall = 1;                               /* flipped, the tiles need the height */
    ok &= l1_case("flip key (SIZE)", GY_LOCK_SIZE, a_flip);
    l1_tall = 0;
    ok &= l1_case("close key (CLOSE)", GY_LOCK_CLOSE, a_close);
    ok &= l1_case("a tab dropped in (TABS)", GY_LOCK_TABS, a_stack);
    ok &= l1_case("a tab dropped in (SPLIT)", GY_LOCK_SPLIT, a_stack);
    if (ok) LOG("8 actions: each refused (line byte-equal, \"Locked\" shown) on the locked tile, each done on the unlocked one; ");
    /* a refused tile key never reaches the app */
    if (!l1_open(GY_LOCK_MOVE)) return 0;
    l1_focus("Side");
    gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_SHIFT, 1); gy_input_key(GY_KEY_RIGHT, 1);
    gy_begin();
    if (gy_tile("Side")) {}
    if (gy_key_pressed(GY_KEY_RIGHT | (GY_MOD_ALT | GY_MOD_SHIFT) << 16)) { LOG("a refused tile key reached the app; "); ok = 0; }
    gy_end();
    gy_input_key(GY_KEY_RIGHT, 0); gy_input_key(GY_KEY_SHIFT, 0); gy_input_key(GY_KEY_ALT, 0);
    l1_scene();
    return ok;
}

/* SIZE: the width in DIPs holds while the window grows and shrinks; unlocked, it follows the window */
static int t_l1_size_resize(void) {
    int w0, w1, u0, u1;
    if (!l1_open(GY_LOCK_SIZE)) return 0;
    w0 = l1_r("Side").w;
    gy_offscreen(1300, 500); frames(l1_scene, 3); w1 = l1_r("Side").w;
    if (!l1_open(0)) return 0;
    u0 = l1_r("Side").w;
    gy_offscreen(1300, 500); frames(l1_scene, 3); u1 = l1_r("Side").w;
    if (w0 != 200 || w1 != 200) { LOG("locked width %d then %d px, want 200 both; ", w0, w1); return 0; }
    if (u0 == u1) { LOG("unlocked width did not follow the window (%d); ", u0); return 0; }
    LOG("locked 200 px at 900 and 1300 wide; unlocked %d -> %d; ", u0, u1);
    gy_offscreen(900, 500); frames(l1_scene, 2);
    return 1;
}

/* the whole layout locked: nothing the user does changes it; off again, the tile's own lock stays */
static int t_l1_layout_lock(void) {
    char a[512], b[512];
    if (!l1_open(GY_LOCK_MOVE)) return 0;
    gy_layout_lock(1);
    gy_tiles_save(a, sizeof a);
    l1_focus("Main"); key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT);
    l1_focus("Log"); key(l1_scene, GY_MOD_ALT, GY_KEY_PLUS);
    l1_focus("Log"); key_tk(l1_scene, GY__TA_CLOSE);
    l1_focus("Main"); key_tk(l1_scene, GY__TA_FLIP);
    gy_tiles_save(b, sizeof b);
    if (strcmp(a, b)) { LOG("with the layout locked the line changed: %s -> %s; ", a, b); return 0; }
    gy_layout_lock(0);
    a_swap(); gy_tiles_save(b, sizeof b);
    if (strcmp(a, b)) { LOG("the layout lock off took the tile's own lock with it; "); return 0; }
    l1_focus("Main"); key(l1_scene, GY_MOD_ALT, GY_KEY_PLUS); gy_tiles_save(b, sizeof b);
    if (!strcmp(a, b)) { LOG("the layout lock off: an unlocked tile still can't change; "); return 0; }
    LOG("locked layout: 4 actions refused, line byte-equal; off: the tile's own lock stays, others move; ");
    return 1;
}

/* a hostile hand-edited line: the locked tile comes back to its rule place and size */
static int t_l1_hostile_load(void) {
    gy__ir r0, r1;
    char b[512];
    if (!l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE)) return 0;
    r0 = l1_r("Side");
    gy_tiles_load("H0.800([Main|Side]*1,V0.100([Log],[Side]))");
    frames(l1_scene, 3);
    r1 = l1_r("Side");
    gy_tiles_save(b, sizeof b);
    if (gy__c.tn[l1_leaf("Side")].ntabs != 1 || r1.x != r0.x || r1.y != r0.y || r1.w != r0.w || r1.h != r0.h) {
        LOG("after the hostile line Side is at %d,%d %dx%d (want %d,%d %dx%d), line %s; ", r1.x, r1.y, r1.w, r1.h, r0.x, r0.y, r0.w, r0.h, b);
        return 0;
    }
    LOG("hostile line: Side back at %d,%d %dx%d alone; line %s; ", r1.x, r1.y, r1.w, r1.h, b);
    return 1;
}

/* reset: back to the code layout, byte for byte */
static int t_l1_reset(void) {
    char c[512], b[512];
    if (!l1_open(GY_LOCK_MOVE)) return 0;
    gy_tiles_save(c, sizeof c);
    l1_focus("Main"); key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_RIGHT);
    l1_focus("Log"); key(l1_scene, GY_MOD_ALT, GY_KEY_PLUS);
    l1_focus("Log"); key_tk(l1_scene, GY__TA_CLOSE);
    gy_tiles_save(b, sizeof b);
    if (!strcmp(c, b)) { LOG("the user's changes did nothing; "); return 0; }
    key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK);
    frames(l1_scene, 2);
    gy_tiles_save(b, sizeof b);
    if (strcmp(c, b)) { LOG("after reset %s, the code layout is %s; ", b, c); return 0; }
    LOG("swap, grow and close undone by Alt+Shift+Backspace: %s; ", b);
    return 1;
}

/* too small: fits at 100 %; fits by GUICy's own zoom; below 75 % the locked size gives way; grown back,
   both return exactly. Side is SIZE-locked at 400 DIPs. */
static int l1_side_dip(void) { return (int)((float)l1_r("Side").w / gy__c.scale + 0.5f); }
static int t_l1_too_small(void) {
    int ok = 1, path0;
    float z;
    if (!l1_open_w(GY_LOCK_SIZE | GY_LOCK_MOVE, 400, 1000, 500)) return 0;
    path0 = gy__c.tn[l1_leaf("Side")].parent;
    if (gy_scale() != 1 || l1_side_dip() != 400) { LOG("at 1000 wide: scale %.2f, side %d DIPs; ", (double)gy_scale(), l1_side_dip()); ok = 0; }
    gy_offscreen(700, 500); frames(l1_scene, 4);
    z = gy_scale();
    if (!(z < 1 && z >= 0.75f) || l1_side_dip() < 399 || l1_side_dip() > 401 || gy__c.giveway < 1) { LOG("at 700 wide: scale %.2f, side %d DIPs, give way %.2f; ", (double)z, l1_side_dip(), (double)gy__c.giveway); ok = 0; }
    else LOG("700 wide: zoom %.0f %%, side still 400 DIPs; ", (double)(z * 100));
    gy_offscreen(380, 300); frames(l1_scene, 4);
    if (gy_scale() != 0.75f || !(gy__c.giveway < 1) || l1_side_dip() >= 400 || gy__c.tn[l1_leaf("Side")].parent != path0) {
        LOG("at 380 wide: scale %.2f, give way %.2f, side %d DIPs; ", (double)gy_scale(), (double)gy__c.giveway, l1_side_dip()); ok = 0;
    } else LOG("380 wide: 75 %%, sizes give way (%.2f), side %d DIPs, same place; ", (double)gy__c.giveway, l1_side_dip());
    gy_offscreen(1000, 500); frames(l1_scene, 4);
    if (gy_scale() != 1 || l1_side_dip() != 400 || gy__c.giveway < 1) { LOG("grown back: scale %.2f, side %d DIPs; ", (double)gy_scale(), l1_side_dip()); ok = 0; }
    else LOG("grown back: 100 %%, side 400 DIPs; ");
    gy_offscreen(380, 300); frames(l1_scene, 4);   /* the picture: the gold note while sizes give way */
    return ok;
}

/* the zoom settles: Pad (MOVE), Fix (SIZE 200), A and B at 900 x 500 x 1.5 once swung 80 / 85 % on
   every frame (the need rounds differently at the two zooms). Ten quiet frames: the zoom is the same on
   frames 3-10 and no frame after the 2nd asks for a pass. Then a sweep of window sizes: each settles in
   3 frames (the next 3 keep the zoom and ask nothing); the whole grid with --long, every 7th width quick,
   on the AVX2 pass only */
static const char *zs_names[4] = { "Pad", "Fix", "A", "B" };
static void zs_scene(void) {
    int i;
    gy_begin();
    for (i = 0; i < 4; i++) if (gy_tile(zs_names[i])) gy_text("tile %s", zs_names[i]);
    gy_end();
}
static int zs_open(int w, int h) {
    gy_shutdown();
    if (!open_at(w, h)) return 0;
    gy_scale_set(1.5f);
    gy_input_mouse(-100, -100);
    if (!gy_tiles_load("gy2:v1:H0.300,0.300,0.200([Pad],[Fix],[A],[B])")) { LOG("did not load: %s; ", gy_last_error()); return 0; }
    gy_tile_rule("Pad", (gy_rule){ .lock = GY_LOCK_MOVE });
    gy_tile_rule("Fix", (gy_rule){ .w = 200, .lock = GY_LOCK_SIZE });
    return 1;
}
static float zs_fit(void) { return gy__c.fitz > 0 ? gy__c.fitz : 1; }
static int t_l1_zoom_settles(void) {
    float z[11], zmin = 1, zmax = 0;
    char seq[160];
    int i, at = 0, asked = 0, w, h, bad = 0, n = 0, slow = 0, step = g_long ? 1 : 7;
    if (g_isa == GY_ISA_AVX2) {                /* the sweep has no pixels: once, on the first kernel, before the scene all three draw */
        if (!zs_open(600, 400)) return 0;
        for (h = 400; h <= 900; h += 10) {
            for (w = 600; w <= 1400; w += step) {
                float z3;
                int k, ok = 1;
                gy_offscreen(w, h);
                for (k = 0; k < 3; k++) { gy__c.passes = 0; zs_scene(); }
                z3 = zs_fit();
                for (k = 0; k < 3; k++) { gy__c.passes = 0; zs_scene(); if (zs_fit() != z3 || gy__c.passes || gy__c.fit_want != gy__c.fitz) ok = 0; }
                n++;
                if (!ok) { if (slow < 4) LOG("%dx%d: no rest after 3 frames (zoom %.0f -> %.0f %%); ", w, h, (double)(z3 * 100), (double)(zs_fit() * 100)); slow++; }
                if (z3 < zmin) zmin = z3;
                if (z3 > zmax) zmax = z3;
            }
        }
        if (slow) LOG("sweep: %d of %d sizes did not settle in 3 frames; ", slow, n);
        else LOG("sweep (%s): %d sizes 600-1400 x 400-900, each at rest after 3 frames, zoom %.0f-%.0f %%; ", g_long ? "every px" : "every 7th px", n, (double)(zmin * 100), (double)(zmax * 100));
    }
    if (!zs_open(900, 500)) return 0;
    for (i = 1; i <= 10; i++) {
        gy__c.passes = 0; zs_scene();
        z[i] = zs_fit();
        at += snprintf(seq + at, sizeof seq - (size_t)at, "%s%.0f", i > 1 ? "," : "", (double)(z[i] * 100));
        if (i > 2 && (gy__c.passes || gy__c.fit_want != gy__c.fitz)) asked++;
    }
    for (i = 4; i <= 10; i++) if (z[i] != z[3]) bad = 1;
    if (bad || asked) { LOG("900x500 x1.5: zoom by frame %s %%, %d of frames 3-10 asked for a pass; ", seq, asked); return 0; }
    LOG("900x500 x1.5: zoom %.0f %% from frame 3 on (%s), give-way %.2f, no pass asked; ", (double)(z[3] * 100), seq, (double)gy__c.giveway);
    return !slow;
}

/* a locked gy_split divider: no drag, no double-click reset */
static float sp_pos;
static void sp_scene(void) { gy_begin(); gy_split("pane", GY_H | GY_SPLIT_LOCK, &sp_pos, 200); gy_text("left"); gy_pane(); gy_text("right"); gy_split_end(); gy_end(); }
static int t_l1_split_lock(void) {
    float p0;
    gy_shutdown();
    if (!open_at(600, 200)) return 0;
    gy_scale_set(1);
    sp_pos = 0; frames(sp_scene, 2); p0 = sp_pos;
    gy_input_mouse((int)p0 + 10, 60); sp_scene(); gy_input_button(0, 1); sp_scene();
    gy_input_mouse((int)p0 + 110, 60); sp_scene(); gy_input_button(0, 0); sp_scene();
    if (sp_pos != p0) { LOG("the locked divider moved %.0f -> %.0f; ", (double)p0, (double)sp_pos); return 0; }
    LOG("locked divider stayed at %.0f under a drag; ", (double)p0);
    return 1;
}

/* the lock fuzz: 10,000 random keys, drags, loads, resets and resizes; after each, the locked tile is
   where and as big as its rule says; over the run the unlocked tiles moved and resized */
static unsigned l1_rng = 12345;
static unsigned l1_rand(void) { l1_rng = l1_rng * 1103515245u + 12345u; return l1_rng >> 16; }
static int t_l1_fuzz(void) {
    static const int keys[] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_PLUS, GY_KEY_MINUS, 'F', 'W', 'T', 'Z', 'X', 'N' };   /* W2a.0: X and N reach close and next_tab (Alt+Shift) */
    static const char *const lines[] = { "H0.300([Side],[Main|Log])", "V0.500([Log],H0.700([Main],[Side]))", "[Side|Main|Log]", "H0.9([Main],[Log])", "garbage(" };
    static const char *const names[] = { "Side", "Main", "Log" };
    char before[512], now[512];
    int i, bad = 0, moved = 0, resized = 0, mw0, sx0;
    if (!l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE)) return 0;
    sx0 = l1_r("Side").x; mw0 = l1_r("Main").w;
    l1_rng = fz_begin("l1_fuzz", 12345);       /* every kernel pass replays the same events (gccavx) */
    for (i = 0; i < QN(10000) && !bad; i++) {
        unsigned r;
        FZ_AT(i);
        if (g_trace) l1_trace(i, l1_rng);      /* --trace: the line before event i and the generator state (g2.md 4.1) */
        r = l1_rand() % 100;
        gy_tiles_save(before, sizeof before);
        /* the draws are sequenced left to right: in one call's arguments their order is up to the compiler, and gcc */
        /* took them the other way round from clang, so its run saw other events (gccavx) */
        if (r < 50) { int m, k; gy_tile_focus(names[l1_rand() % 3]); m = (l1_rand() & 1 ? GY_MOD_SHIFT : 0) | GY_MOD_ALT; k = keys[l1_rand() % 12]; key(l1_scene, m, k); }
        else if (r < 75) { int x0 = (int)(l1_rand() % 900), y0 = (int)(l1_rand() % 500), x1 = (int)(l1_rand() % 900), y1 = (int)(l1_rand() % 500); l1_drag(x0, y0, x1, y1); }
        else if (r < 82) { gy_tiles_load(lines[l1_rand() % 5]); frames(l1_scene, 2); }
        else if (r < 86) { key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); }
        else if (r < 94) { int w = 700 + (int)(l1_rand() % 600), h = 400 + (int)(l1_rand() % 300); gy_offscreen(w, h); frames(l1_scene, 3); }
        else { gy_tile_open(names[1 + l1_rand() % 2]); frames(l1_scene, 2); }
        gy_tiles_save(now, sizeof now);
        {   gy__ir s = l1_r("Side");
            int alone = l1_leaf("Main") < 0 && l1_leaf("Log") < 0;   /* alone it fills the window: tiles always do */
            if ((!alone && s.w != 200) || s.x != sx0 || gy__c.tn[l1_leaf("Side")].ntabs != 1) { LOG("event %d: Side at x %d, %d px, %d tabs (line %s, before %s); ", i, s.x, s.w, gy__c.tn[l1_leaf("Side")].ntabs, now, before); bad = 1; }
            if (l1_leaf("Main") >= 0 && l1_r("Main").w != mw0) resized = 1;
            if (l1_leaf("Main") >= 0 && l1_leaf("Log") >= 0 && l1_r("Main").x > l1_r("Log").x) moved = 1;   /* Main went right of Log */
        }
    }
    gy_offscreen(900, 500); key(l1_scene, GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); frames(l1_scene, 2);
    if (bad) return 0;
    if (!moved || !resized) { LOG("over the run the unlocked tiles never %s; ", !moved ? "moved" : "resized"); return 0; }
    LOG("%d events: Side always at x %d, 200 px, alone; the unlocked tiles moved and resized; ", QN(10000), sx0);
    return 1;
}
