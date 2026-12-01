/* r1_tests.inc - R1.0's C additions (plans/r1.md 8): gy_key_down, gy_drag_area, gy_wake's atomic window.
   Included into gytest.c after speed_tests.inc's helpers (v1_tests.inc's open_at, frames, LOG, CHECK). */

/* --- the scene: a drag area inside a scroll region, a button beside, the deltas summed by the app ------ */
static struct { float dx[3], dy[3], wheel; int presses, releases, rets, hover_frames; char buf[32]; } R1;
static int r1_area_on = 1;                     /* 0: the area is not drawn (the region scrolls freely) */
static int r1_kq, r1_kp, r1_kdn;               /* r1_key_down: the key asked about inside the frame, the answers */
static gy_rect r1_area;
static void r1_scene(void) {
    static const float two[2] = { 0.5f, -1 };
    gy_drag d;
    int b, i;
    gy_begin();
    if (r1_kq) { r1_kp = gy_key_pressed(r1_kq); r1_kdn = gy_key_down(r1_kq); }   /* the frame's key events live until gy_end */
    gy_text("L %.1f %.1f  R %.1f %.1f  M %.1f %.1f  wheel %.1f", (double)R1.dx[0], (double)R1.dy[0], (double)R1.dx[1], (double)R1.dy[1],
            (double)R1.dx[2], (double)R1.dy[2], (double)R1.wheel);
    gy_row(2, two);
    if (gy_button("Reset")) { memset(R1.dx, 0, sizeof R1.dx); memset(R1.dy, 0, sizeof R1.dy); R1.wheel = 0; }
    gy_edit("Name", R1.buf, sizeof R1.buf);
    gy_row(0, NULL);
    gy_scroll_begin("r1_scroll", 150);
    gy_text("presses %d, releases %d", R1.presses, R1.releases);
    if (r1_area_on) {
        memset(&d, 0x5A, sizeof d);            /* every field written by the call */
        if (gy_drag_area("view", 0, 90, &d)) R1.rets++;
        r1_area = gy_last_rect();
        gy_canvas_box(r1_area, d.held ? gy_theme_get()->button_down : gy_theme_get()->field, gy_theme_get()->border, 4, 1);
        if (d.hover || d.held) {               /* a cross where the mouse is: the picture follows every move over it */
            gy_canvas_line(r1_area.x + d.x - 6, r1_area.y + d.y, r1_area.x + d.x + 6, r1_area.y + d.y, 1, gy_theme_get()->accent);
            gy_canvas_line(r1_area.x + d.x, r1_area.y + d.y - 6, r1_area.x + d.x, r1_area.y + d.y + 6, 1, gy_theme_get()->accent);
            R1.hover_frames += d.hover;
        }
        for (b = 0; b < 3; b++) { R1.dx[b] += d.dx[b]; R1.dy[b] += d.dy[b]; if (d.pressed & (1 << b)) R1.presses++; if (d.released & (1 << b)) R1.releases++; }
        R1.wheel += d.wheel;
    }
    for (i = 0; i < 12; i++) gy_text("Row %d below the area", i + 1);
    gy_scroll_end();
    gy_end();
}
static int r1_open(void) {
    memset(&R1, 0, sizeof R1); r1_area_on = 1;
    if (!open_at(420, 250)) return 0;
    gy_input_mouse(-100, -100); frames(r1_scene, 2);
    return 1;
}
static float r1_scroll_y(void) { gy__st *s = gy__state(gy__hash("r1_scroll", 0)); return s->f0; }
#define R1_CX ((int)((r1_area.x + r1_area.w / 2) * gy__c.scale))   /* the area's middle, device px */
#define R1_CY ((int)((r1_area.y + r1_area.h / 2) * gy__c.scale))

/* gy_key_down: down, held across frames (an edit box with the keys too), up, a focus loss clears it */
static int t_r1_key_down(void) {
    LRESULT res;
    if (!r1_open()) return 0;
    CHECK(!gy_key_down('W') && !gy_key_down(-1) && !gy_key_down(256) && !gy_key_down(0x10057), "a key reads as held before any input");
    r1_kq = 'W';
    gy_input_key('W', 1); r1_scene();
    CHECK(r1_kdn == 1 && r1_kp, "W down: gy_key_down %d, gy_key_pressed %d (want 1, 1)", r1_kdn, r1_kp);
    r1_scene(); r1_scene();
    CHECK(r1_kdn == 1 && !r1_kp && gy_key_down('W'), "W held two frames later: gy_key_down %d (want 1), gy_key_pressed %d (want 0)", r1_kdn, r1_kp);
    gy_input_key('W', 0); r1_scene();
    CHECK(!gy_key_down('W'), "W up still reads as held");
    {   gy__ir er = { 0, 0, 0, 0 };
        int i;
        for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].x0 > 200 && gy__c.inst[i].y0 > 20 && gy__c.inst[i].y0 < 80) { er.x = gy__c.inst[i].x0; er.y = gy__c.inst[i].y0; er.w = gy__c.inst[i].x1 - er.x; er.h = gy__c.inst[i].y1 - er.y; break; }
        CHECK(er.w > 0, "the edit box was not found in the draw list");
        click_at(r1_scene, er.x + er.w / 2, er.y + er.h / 2);
        CHECK(gy__c.focus != 0, "a click on the edit box gave it no focus");
        r1_kq = GY_KEY_LEFT;
        gy_input_key(GY_KEY_LEFT, 1); r1_scene();
        CHECK(r1_kdn == 1 && !r1_kp, "Left in the edit box: gy_key_down %d (want 1), gy_key_pressed %d (want 0)", r1_kdn, r1_kp);
        gy_input_key(GY_KEY_LEFT, 0); r1_scene();
        click_at(r1_scene, 5, 240);            /* the focus out again */
    }
    gy_input_key(GY_KEY_SHIFT, 1); gy_input_key('A', 1); r1_scene();
    CHECK(gy_key_down(GY_KEY_SHIFT) && gy_key_down('A') && gy_mods() == GY_MOD_SHIFT, "Shift+A: down %d %d, mods %d", gy_key_down(GY_KEY_SHIFT), gy_key_down('A'), gy_mods());
    gy__handle(NULL, WM_KILLFOCUS, 0, 0, &res); r1_scene();
    CHECK(!gy_key_down(GY_KEY_SHIFT) && !gy_key_down('A') && !gy_mods(), "a focus loss left a key held");
    gy_input_key('A', 0); gy_input_key(GY_KEY_SHIFT, 0); r1_scene();
    r1_kq = 0;
    LOG("W down, held 3 frames, up; Left held in a focused edit box (gy_key_pressed 0); Shift+A cleared by WM_KILLFOCUS; ");
    return 1;
}

/* one drag with button b: press at (x0, y0), moves, the release at the last place (outside the area too) */
static void r1_drag(int b, int x0, int y0, const int *xy, int n) {
    int i;
    gy_input_mouse(x0, y0); r1_scene();
    gy_input_button(b, 1); r1_scene(); r1_scene();
    for (i = 0; i < n; i++) { gy_input_mouse(xy[2 * i], xy[2 * i + 1]); r1_scene(); r1_scene(); }   /* two passes per input, as gy_frame */
    gy_input_button(b, 0); r1_scene(); r1_scene();
}
static int r1_drag_check(int b) {
    int xy[6], ok = 1, o;
    float sx, sy, k;
    if (!r1_open()) return 0;
    for (o = 0; o < 2; o++) {
        float s = o ? 1.5f : 1.0f;
        if (o) { gy_scale_set(s); frames(r1_scene, 2); }
        memset(&R1, 0, sizeof R1);
        k = gy__c.scale;
        xy[0] = R1_CX + 10; xy[1] = R1_CY + 4;   /* inside */
        xy[2] = R1_CX + 30; xy[3] = R1_CY - 6;
        xy[4] = 418; xy[5] = 248;                /* outside the area, still counting; released there */
        r1_drag(b, R1_CX, R1_CY, xy, 3);
        sx = (float)(418 - R1_CX) / k; sy = (float)(248 - R1_CY) / k;
        CHECK(R1.dx[b] > sx - 0.01f && R1.dx[b] < sx + 0.01f && R1.dy[b] > sy - 0.01f && R1.dy[b] < sy + 0.01f,
              "button %d at %.2f: the deltas sum to %.2f, %.2f (want %.2f, %.2f)", b, (double)s, (double)R1.dx[b], (double)R1.dy[b], (double)sx, (double)sy);
        CHECK(R1.dx[!b] == 0 && R1.dy[!b] == 0 && R1.dx[2] == 0 && R1.dy[2] == 0, "button %d: another button's deltas moved", b);
        CHECK(R1.presses == 1 && R1.releases == 1, "button %d: %d presses, %d releases (want 1, 1)", b, R1.presses, R1.releases);
        CHECK(gy__c.active == 0, "button %d: the area still holds the mouse after the release", b);
        /* a press outside the area that moves over it: nothing */
        memset(&R1, 0, sizeof R1);
        xy[0] = R1_CX; xy[1] = R1_CY; xy[2] = R1_CX + 20; xy[3] = R1_CY;
        r1_drag(b, 410, 10, xy, 2);
        CHECK(R1.dx[b] == 0 && R1.presses == 0 && R1.releases == 0, "button %d: a press outside counted (dx %.1f, presses %d)", b, (double)R1.dx[b], R1.presses);
        LOG("button %d at %.2f: dx %.2f dy %.2f over 3 moves, released outside; a press outside ignored; ", b, (double)s, (double)sx, (double)sy);
    }
    /* while held the area keeps the hold over another widget (gy__c.active: Reset does not turn hot), then lets go */
    gy_scale_set(1.0f); frames(r1_scene, 2);
    gy_input_mouse(R1_CX, R1_CY); r1_scene(); gy_input_button(b, 1); r1_scene(); r1_scene();
    {   uint32_t a = gy__c.active;
        CHECK(a != 0, "button %d held: the area took no hold", b);
        gy_input_mouse(30, 40); r1_scene(); r1_scene();   /* over Reset */
        CHECK(gy__c.active == a, "button %d held over Reset: the hold moved", b);
    }
    gy_input_button(b, 0); r1_scene(); r1_scene();
    CHECK(gy__c.active == 0 && R1.dx[b] != 0, "button %d released over Reset: active %u, dx %.1f", b, gy__c.active, (double)R1.dx[b]);
    return ok;
}
static int t_r1_drag_left(void) { return r1_drag_check(0); }
static int t_r1_drag_right(void) { return r1_drag_check(1); }

/* the wheel over the area is the area's (the region around doesn't scroll); elsewhere in the region it scrolls */
static int t_r1_drag_wheel(void) {
    float y0, y1;
    if (!r1_open()) return 0;
    gy_input_mouse(R1_CX, R1_CY); frames(r1_scene, 2);
    y0 = r1_scroll_y();
    gy_input_wheel(-2); r1_scene(); r1_scene();
    CHECK(R1.wheel == -2.0f && r1_scroll_y() == y0, "over the area: wheel %.1f (want -2), the region scrolled %.1f -> %.1f", (double)R1.wheel, (double)y0, (double)r1_scroll_y());
    gy_input_key(GY_KEY_CTRL, 1); gy_input_wheel(1); r1_scene(); r1_scene(); gy_input_key(GY_KEY_CTRL, 0); r1_scene();
    CHECK(R1.wheel == -2.0f, "Ctrl+wheel reached the area (%.1f)", (double)R1.wheel);
    gy_zoom_set(1.0f); r1_scene(); r1_scene();
    gy_input_mouse(R1_CX, (int)(r1_area.y + r1_area.h + 12)); frames(r1_scene, 2);   /* a text row below it, in the region */
    gy_input_wheel(-2); r1_scene(); r1_scene();
    y1 = r1_scroll_y();
    CHECK(y1 > y0 && R1.wheel == -2.0f, "below the area: the region did not scroll (%.1f -> %.1f) or the area took it (%.1f)", (double)y0, (double)y1, (double)R1.wheel);
    r1_area_on = 0;                            /* the same wheel with no area: the region takes it */
    gy_input_mouse(210, 160); frames(r1_scene, 2);
    y0 = r1_scroll_y(); gy_input_wheel(1); r1_scene(); r1_scene();
    CHECK(r1_scroll_y() < y0, "with no area the region did not scroll back");
    LOG("over the area: wheel -2 taken, region still; Ctrl+wheel left to the zoom; below it the region scrolled to %.0f px; ", (double)y1);
    return 1;
}

/* a hover move over the area is never skipped (it reads the mouse as numbers); moves elsewhere still are */
static int t_r1_drag_moves(void) {
    int i, s0, s1, h0;
    if (!r1_open()) return 0;
    gy_speed(GY_SPEED_ALL);
    gy_input_mouse(R1_CX, R1_CY); frames(r1_scene, 2);
    s0 = gy__c.moves_skipped; h0 = R1.hover_frames;
    for (i = 0; i < 20; i++) { gy__input_move(R1_CX + (i % 5), R1_CY + (i % 3)); while (gy__c.passes) { gy__c.passes--; r1_scene(); } }
    s1 = gy__c.moves_skipped;
    CHECK(s1 == s0 && R1.hover_frames > h0, "over the area: %d of 20 moves skipped (want 0), %d hover frames", s1 - s0, R1.hover_frames - h0);
    gy__input_move(410, 245); while (gy__c.passes) { gy__c.passes--; r1_scene(); }   /* out to the corner: empty space */
    gy__input_move(411, 245); while (gy__c.passes) { gy__c.passes--; r1_scene(); }
    s0 = gy__c.moves_skipped;
    for (i = 0; i < 10; i++) { gy__input_move(405 + (i % 4), 244 - (i % 3)); while (gy__c.passes) { gy__c.passes--; r1_scene(); } }
    CHECK(gy__c.moves_skipped > s0, "in empty space no move was skipped");
    LOG("20 moves over the area: 0 skipped; 10 in empty space: %d skipped; ", gy__c.moves_skipped - s0);
    return 1;
}

/* gy_wake: no window -> nothing (the atomic window is NULL); shutdown clears it */
static int t_r1_wake(void) {
    if (!r1_open()) return 0;
    CHECK(__atomic_load_n(&gy__wake_hwnd, __ATOMIC_ACQUIRE) == NULL, "off screen the wake window is set");
    gy_wake(); gy_wake();                      /* posts nothing, never crashes */
    gy_shutdown();
    CHECK(__atomic_load_n(&gy__wake_hwnd, __ATOMIC_ACQUIRE) == NULL, "after shutdown the wake window is set");
    gy_wake();
    CHECK(gy__wake_msg() != 0 && gy__wake_msg() == gy__wake_msg(), "the wake message id");
    if (!r1_open()) return 0;
    LOG("no window: gy_wake posts nothing; the id cached; ");
    return 1;
}

static int gy__vfmt_test(char *out, int cap, const char *f, ...) { va_list ap; int n; va_start(ap, f); n = gy__vfmt(out, cap, f, ap); va_end(ap); return n; }

/* the audits' scene: speed's walk over the area, with left and right drags on it */
static int sr1_set(void) { return r1_open(); }

/* a %s longer than the format buffer: cut, never a hang (GY__PUT evaluated its argument only while there was
   room, so gy_text("%s", s) with 1024+ bytes looped forever; found by the Rust crate's 4 KB label test) */
static int t_r1_text_long(void) {
    static char s[4100];
    char b[16];
    int i, n;
    for (i = 0; i < 4096; i++) s[i] = "0123456789abcdef"[i % 16];
    s[4096] = 0;
    n = gy__vfmt_test(b, sizeof b, "%s|%c%d", s, 'x', 42);
    CHECK(n == 4096 + 4 && !strcmp(b, "0123456789abcde"), "a 4096-byte %%s into 16 bytes: n %d, \"%s\"", n, b);
    n = gy__vfmt_test(b, sizeof b, "%s%s", "0123456789abcdefgh", "ij");
    CHECK(n == 20 && !strcmp(b, "0123456789abcde"), "two %%s past the end: n %d, \"%s\"", n, b);
    if (!open_at(320, 80)) return 0;
    gy_begin(); gy_text("%s", s); gy_text_col(gy_theme_get()->accent, "%s", s); gy_end();
    CHECK(gy_get_stats().instances > 0, "no frame");
    LOG("a 4096-byte %%s: cut at the buffer, the frame drawn; ");
    return 1;
}
