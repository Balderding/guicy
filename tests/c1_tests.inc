/* c1_tests.inc - 1.0 C1: commands, the command palette (by keys alone, off screen) and info bars.
   Included after anim_tests.inc (an_on, an_off) and v1_tests.inc (key, type, click_at). */
static struct { int save, open_, build, menu, ctrl_o, bar[4], closed; gy__ir close_r; } C1;
static void c1_reset(void) {
    memset(&C1, 0, sizeof C1);
    memset(gy__cmds, 0, sizeof gy__cmds); gy__ncmd = 0; gy__pal_on = 0; gy__pal_open = 0; gy__pal_want = 0;
    memset(gy__pal_recent, 0, sizeof gy__pal_recent); gy__pal_q[0] = 0;
}
#ifndef GUICY_NO_OVERLAY
static void c1_scene(void) {
    gy_begin();
    (void)gy_command_palette();
    if (gy_menubar_begin()) {
        if (gy_menu_begin("&File")) { if (gy_menu_item("&Open\tCtrl+O")) C1.menu++; (void)gy_menu_item("&Quit"); gy_menu_end(); }
        gy_menubar_end();
    }
    if (gy_command("File: Save", GY_KEYCODE(GY_MOD_CTRL, 'S'))) C1.save++;
    if (gy_command("Build: Run", GY_KEYCODE(0, GY_KEY_F5))) C1.build++;
    if (gy_command("View: Toggle sidebar", 0)) C1.open_++;
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_CTRL, 'O'))) C1.ctrl_o++;
    gy_text("The app's page");
    gy_end();
}
static void c1_palette_key(void) { key(c1_scene, GY_MOD_CTRL | GY_MOD_SHIFT, 'P'); }

/* the palette by keys alone: Ctrl+Shift+P opens it, typing filters (fuzzy), Enter runs, the command's
   gy_command returns 1; the run one comes first next time; Esc closes; the picture: "sv" typed */
static int t_c1_palette(void) {
    c1_reset();
    if (!open_at(520, 360)) return 0;
    gy_input_mouse(-100, -100);
    frames(c1_scene, 2);
    CHECK(gy_command_count() == 3, "%d commands, not 3", gy_command_count());
    c1_palette_key();
    CHECK(gy__pal_open, "Ctrl+Shift+P did not open the palette");
    type(c1_scene, "tog"); frames(c1_scene, 1);
    {   int idx[GY__CMDS], n = gy__pal_list(idx);
        CHECK(n >= 1 && gy__streq(gy__cmds[idx[0]].name, "View: Toggle sidebar"), "\"tog\" matched %d", n);
    }
    key(c1_scene, 0, GY_KEY_ENTER); frames(c1_scene, 1);
    CHECK(C1.open_ == 1 && !gy__pal_open, "Enter did not run the command (%d, open %d)", C1.open_, gy__pal_open);
    c1_palette_key();
    CHECK(gy__pal_open && gy__pal_q[0] == 0, "the palette did not open again empty");
    {   int idx[GY__CMDS], n = gy__pal_list(idx);
        CHECK(n >= 3 && gy__streq(gy__cmds[idx[0]].name, "View: Toggle sidebar"), "the recent command is not first");
    }
    key(c1_scene, 0, GY_KEY_DOWN); key(c1_scene, 0, GY_KEY_ENTER); frames(c1_scene, 1);
    CHECK(C1.save == 1 || C1.build == 1, "Down, Enter ran nothing (save %d build %d)", C1.save, C1.build);
    c1_palette_key(); key(c1_scene, 0, GY_KEY_ESC); frames(c1_scene, 2);
    CHECK(!gy__pal_open, "Esc did not close the palette");
    key(c1_scene, GY_MOD_CTRL, 'S');
    CHECK(C1.save >= 1, "Ctrl+S did not run File: Save");
    gy_command_run("Build: Run"); frames(c1_scene, 1);
    CHECK(C1.build >= 1, "gy_command_run did not run it");
    CHECK(gy__fuzzy("fs", "File: Save") > gy__fuzzy("fs", "Build: Run Fast"), "fuzzy: word starts do not win");
    CHECK(gy__fuzzy("xyz", "File: Save") < 0, "fuzzy: a miss matched");
    c1_palette_key(); type(c1_scene, "sv"); frames(c1_scene, 2);   /* the golden: the palette with "sv" */
    gy__pal_on = 0;
    return 1;
}

/* a menu row with a shortcut becomes a command once its menu was drawn; picking it presses its key next frame */
static int t_c1_menu_cmd(void) {
    int i, found = -1;
    c1_reset();
    if (!open_at(520, 360)) return 0;
    gy_input_mouse(-100, -100);
    frames(c1_scene, 2);
    key(c1_scene, GY_MOD_ALT, 'F'); frames(c1_scene, 1);       /* File opens: its rows are drawn */
    key(c1_scene, 0, GY_KEY_ESC); frames(c1_scene, 2);
    for (i = 0; i < gy__ncmd; i++) if (gy__streq(gy__cmds[i].name, "File: Open")) found = i;
    CHECK(found >= 0 && gy__cmds[found].kind == 1 && gy__cmds[found].key == GY_KEYCODE(GY_MOD_CTRL, 'O'), "the menu row is not a command (%d)", found);
    for (i = 0; i < gy__ncmd; i++) CHECK(!gy__streq(gy__cmds[i].name, "File: Quit"), "a row without a shortcut is a command");
    c1_palette_key(); type(c1_scene, "fop"); key(c1_scene, 0, GY_KEY_ENTER); frames(c1_scene, 2);
    CHECK(C1.ctrl_o == 1, "picking File: Open did not press Ctrl+O (%d)", C1.ctrl_o);
    gy__cmd_tiles();
    for (i = 0, found = -1; i < gy__ncmd; i++) if (gy__streq(gy__cmds[i].name, "Tile: focus left")) found = i;
    CHECK(found >= 0 && gy__cmds[found].key == gy__c.tkeys[GY__TA_FOCUS_L], "the tile action focus_left is not a command");
    frames(c1_scene, 2);
    gy__pal_on = 0;
    tick(2000); frames(c1_scene, 3);
    CHECK(!gy__c.anim_on, "a frame is asked at rest (passes %d, at %d)", gy__c.passes, (int)(gy__c.anim_at - g_now));
    return 1;
}

#endif

static void c1_bars(void) {
    static const char *const t[4] = { "Info: the file was saved a minute ago", "Success: the build passed",
                                       "Warning: 3 files changed on disk", "Error: the port is in use" };
    int k;
    gy_begin();
    gy_text("Above the bars");
    for (k = 0; k < 4; k++) {
        if (gy_infobar(t[k], k, &C1.bar[k])) C1.closed++;
        if (k == 1) C1.close_r = gy__c.last;
    }
    gy_text("Below the bars");
    gy_end();
}
/* four kinds, open (the golden); the close button shuts one */
static int t_c1_infobar(void) {
    int k;
    c1_reset();
    if (!open_at(420, 240)) return 0;
    gy_input_mouse(-100, -100);
    for (k = 0; k < 4; k++) C1.bar[k] = 1;
    frames(c1_bars, 2);
    CHECK(C1.close_r.h > 0, "the bar takes no space");
    {   gy__ir r = C1.close_r;
        int cs = r.h - 2 * gy__c.rs.line;
        click_at(c1_bars, r.x + r.w - gy__c.rs.line - cs / 2, r.y + r.h / 2);
    }
    CHECK(C1.closed == 1 && !C1.bar[1], "the close button did not close it (%d)", C1.closed);
    C1.bar[1] = 1; gy_input_mouse(-100, -100); frames(c1_bars, 2);
    return 1;
}
/* motion: opening and closing slide (frames that differ), land on motion off's picture, then 0 frames idle */
static int c1_motion_body(void) {
    uint64_t h[2][2];
    int k, f[2] = { 0, 0 }, mid = 0;
    for (k = 0; k < 2; k++) {
        c1_reset();
        if (!open_at(420, 240)) return 0;
        an_on(GY_MOTION_FULL); gy_motion(k ? GY_MOTION_FULL : GY_MOTION_OFF);
        gy_input_mouse(-100, -100);
        frames(c1_bars, 2);
        C1.bar[2] = 1; tick(16); c1_bars();
        if (k) { uint64_t a = frame_hash(); tick(16); c1_bars(); mid = frame_hash() != a && gy_anim_busy(); }
        while (gy_anim_busy() && f[k] < 100) { tick(16); c1_bars(); f[k]++; }
        tick(16); c1_bars();
        CHECK(!gy__c.anim_on, "motion %d: a frame is asked after the bar opened", k);
        h[k][0] = frame_hash();
        C1.bar[2] = 0; tick(16); c1_bars();
        while (gy_anim_busy() && f[k] < 200) { tick(16); c1_bars(); f[k]++; }
        tick(16); c1_bars();
        CHECK(!gy__c.anim_on, "motion %d: a frame is asked after the bar shut", k);
        h[k][1] = frame_hash();
        an_off();
    }
    CHECK(mid, "the bar did not slide");
    CHECK(f[0] == 0 && f[1] > 2, "frames: off %d, on %d", f[0], f[1]);
    CHECK(h[0][0] == h[1][0] && h[0][1] == h[1][1], "the settled pictures differ from motion off");
    LOG("open and shut in %d frames, then idle; ", f[1]);
    return 1;
}
static int t_c1_infobar_motion(void) { int ok = c1_motion_body(); an_off(); return ok; }

#ifndef GUICY_NO_OVERLAY
#define C1_PAL_ROWS { "c1_palette", t_c1_palette, 0 }, { "c1_menu_cmd", t_c1_menu_cmd, 1 },
#else
#define C1_PAL_ROWS
#endif
#define C1_TEST_ROWS C1_PAL_ROWS \
    { "c1_infobar", t_c1_infobar, 0 }, \
    { "c1_infobar_motion", t_c1_infobar_motion, 1 },
