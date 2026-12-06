/* speed_tests.inc - the speed group's tests (plans/speed.md 4), included by gytest.c. */

static char g_root[MAX_PATH];                  /* (gytest.c defines it below: the repo folder) */

/* --- S1: the same list ----------------------------------------------------------------------------- */
static int ss_img, ss_clip_w, ss_cap;          /* the image drawn; the clip's width; 1: the ord push must fail */
static void ss_scene(void) {
    static const float three[3] = { 110, 110, -1 };
    gy_begin();
    gy_text("GUICy: the same list");
    gy_row(3, three);
    gy_button("Build"); gy_button("Stop"); gy_button("Open folder");
    gy_row(0, NULL);
    gy_check("Pixel look", &s_check_a);
    gy_image(ss_img, 32, 32);
    {   /* a box under a clip of its own: the clip changes, the instance does not */
        int c = gy__clip_push((gy__ir){ 200, 150, ss_clip_w, 40 }), old = GY__L.clip;
        GY__L.clip = c;
        gy__box((gy__ir){ 190, 140, 120, 60 }, gy_theme_get()->accent, gy_theme_get()->border, 6, 1);
        GY__L.clip = old;
    }
    if (ss_cap) gy__c.frame.reserved = gy__c.frame.used;   /* the arena is full: gy__render's ord push fails */
    gy_end();
}

static int ss_run(int flags, uint64_t *tp, int *dirty, int *same, int *hashed, int *nfr) {
    static unsigned char px[8 * 8 * 4];
    static gy_theme th;
    size_t keep;
    int n = 0, i;
    s_check_a = 0; ss_clip_w = 60; ss_cap = 0;
    for (i = 0; i < (int)sizeof px; i++) px[i] = (unsigned char)(i * 7);
    if (!open_at(420, 250)) return 0;
    gy_speed(flags);
    ss_img = gy_image_make(8, 8, px, GY_FMT_RGBA);
    gy_input_mouse(-100, -100);
#define SS_FRAME() do { int s0 = gy_get_stats().same_lists; ss_scene(); dirty[n] = gy_get_stats().dirty_tiles; \
                        same[n] = gy_get_stats().same_lists - s0; hashed[n] = gy_get_stats().hashed; n++; } while (0)
    SS_FRAME(); SS_FRAME();                    /* 0, 1: unchanged */
    memcpy(tp, gy__c.tile_prev, sizeof(uint64_t) * (size_t)(gy__c.tiles_x * gy__c.tiles_y));
    for (i = 0; i < (int)sizeof px; i++) px[i] = (unsigned char)(i * 11);
    gy_image_update(ss_img, px, GY_FMT_RGBA); SS_FRAME();   /* 2: (a) the image changed */
    SS_FRAME();                                /* 3: unchanged again */
    ss_clip_w = 90; SS_FRAME();                /* 4: (b) a clip changed, the instances did not */
    SS_FRAME();                                /* 5 */
    th = *gy_theme_get(); th.bg = GY_RGB(20, 22, 40); gy_theme_set(&th); SS_FRAME();   /* 6: (c) another background */
    SS_FRAME();                                /* 7 */
    keep = gy__c.frame.reserved;
    ss_clip_w = 70; ss_cap = 1;                /* 8: (d) a changed list whose ord push fails */
    {   int s0 = gy_get_stats().same_lists; ss_scene(); same[n] = gy_get_stats().same_lists - s0; }
    ss_cap = 0; gy__c.frame.reserved = keep;
    dirty[n] = gy_get_stats().dirty_tiles; hashed[n] = gy_get_stats().hashed; n++;
    SS_FRAME();                                /* 9: an equal list after the failure */
    SS_FRAME();                                /* 10 */
#undef SS_FRAME
    *nfr = n;
    return 1;
}

static int t_speed_same_list(void) {
    static uint64_t tp_on[GY__MAX_TILES], tp_off[GY__MAX_TILES];
    int d_on[16], d_off[16], s_on[16], s_off[16], h_on[16], h_off[16], n_on, n_off, i, nt;
    uint64_t pic, pic_off;
    if (!ss_run(0, tp_off, d_off, s_off, h_off, &n_off)) return 0;
    pic_off = frame_hash();
    gy_shutdown();
    if (!ss_run(GY_SPEED_ALL, tp_on, d_on, s_on, h_on, &n_on)) return 0;
    pic = frame_hash();
    nt = gy__c.tiles_x * gy__c.tiles_y;
    LOG("same lists per frame:"); for (i = 0; i < n_on; i++) LOG(" %d", s_on[i]);
    LOG("; dirty tiles on/off:"); for (i = 0; i < n_on; i++) LOG(" %d/%d", d_on[i], d_off[i]);
    LOG("; ");
    CHECK(s_on[1] == 1 && h_on[1] == 0 && d_on[1] == 0, "the unchanged frame 2: same %d, hashed %d, dirty %d", s_on[1], h_on[1], d_on[1]);
    CHECK(!memcmp(tp_on, tp_off, sizeof(uint64_t) * (size_t)nt), "tile_prev after the same list differs from the S1-off run");
    CHECK(s_on[2] == 0 && s_on[4] == 0 && s_on[6] == 0 && s_on[8] == 0 && s_on[9] == 0, "a changed image, clip, background or a failed render was taken as a same list");
    CHECK(s_on[3] == 1 && s_on[5] == 1 && s_on[7] == 1 && s_on[10] == 1, "an unchanged frame after a change was not a same list");
    for (i = 0; i < n_on; i++) CHECK(d_on[i] == d_off[i] && s_off[i] == 0, "frame %d: dirty tiles %d with S1, %d without", i, d_on[i], d_off[i]);
    CHECK(pic == pic_off, "the last picture differs from the S1-off run");
    return 1;
}

/* --- the driver (plans/speed.md 4): one step the way gy_frame and gy__handle do it ------------------
   1. due animations first (as gy_frame does), 2. the input (as gy__handle feeds it), 3. the passes.
   The clock moves only between steps. In audit mode every skip (a move after which no frame runs, or a
   settle pass not run) is checked against a frame forced at the same gy__c.now: its record (the draw
   list, clips, texts, carried state, widget states, the tile tree) must equal the last real frame's. */
enum { SD_MOVE = 1, SD_LEAVE, SD_DOWN, SD_UP, SD_KEY_DOWN, SD_KEY_UP, SD_CHAR, SD_WHEEL, SD_NONE };
typedef struct { unsigned now; int kind, x, y, a; } sd_ev;
#define SD_MAXEV 24000
#define SD_MAXI 8192
static sd_ev sd_evs[SD_MAXEV];                 /* a walk */
static int sd_nev;
static uint64_t sd_hash[SD_MAXEV];             /* the pixel hash after each step */
static int sd_nhash;
static void (*sd_ui)(void);
static int sd_leaves;                          /* SP_LEAVES: a free leave after every move, in the same step */
static int sd_audit;                           /* check every skip against a forced frame */
static int sd_mismatch, sd_checks, sd_cancels, sd_anim_cap, sd_glyph_new, sd_selfcheck_bad;
static char sd_mlog[2048];                     /* the first mismatches of a walk, kept out of g_log (a walk trims g_log back) */
static void *sd_app;                           /* the scene's own state, kept across a forced frame */
static size_t sd_app_n;

typedef struct sd_rec {
    int ninst, nclips, ntexts, ntl, over;
    gy__inst inst[SD_MAXI];
    gy__ir clips[256];
    gy_test_text texts[1024];
    gy__carry carry;                           /* gy__carry_take(at_end 1): what S3 trusts */
    gy__st states[GY__STATES];                 /* seen masked */
    gy__tnode tn[GY__TNODES];
    gy__tile tl[GY__TILEMAX];                  /* seen as (seen >= 0) */
} sd_rec;
static sd_rec sd_last, sd_forced;

static void sd_record(sd_rec *r) {
    const gy_test_text *tx;
    int i;
    r->over = gy__c.ninst > SD_MAXI;
    r->ninst = gy__mini(gy__c.ninst, SD_MAXI);
    memcpy(r->inst, gy__c.inst, sizeof(gy__inst) * (size_t)r->ninst);
    r->nclips = gy__c.nclips; memcpy(r->clips, gy__c.clips, sizeof(gy__ir) * (size_t)r->nclips);
    r->ntexts = gy_test_texts(&tx);
    for (i = 0; i < r->ntexts; i++) {          /* field by field: s[] holds old bytes after its terminator */
        memset(&r->texts[i], 0, sizeof r->texts[i]);
        r->texts[i].r = tx[i].r; r->texts[i].fg = tx[i].fg; r->texts[i].inst = tx[i].inst;
        strncpy(r->texts[i].s, tx[i].s, sizeof r->texts[i].s - 1);
    }
    gy__carry_take(&r->carry, 1);
    memcpy(r->states, gy__c.states, sizeof r->states);
    for (i = 0; i < GY__STATES; i++) r->states[i].seen = 0;
    memcpy(r->tn, gy__c.tn, sizeof r->tn);
    memcpy(r->tl, gy__c.tl, sizeof r->tl);
    for (i = 0; i < GY__TILEMAX; i++) r->tl[i].seen = r->tl[i].seen >= 0;
    r->ntl = gy__c.ntl;
}

/* 0 if equal; else which part differs, with the first differing instance or field */
static const char *sd_rec_diff(const sd_rec *a, const sd_rec *b, int *at) {
    int i, ntl = gy__maxi(a->ntl, b->ntl);
    *at = -1;
    if (a->over || b->over) return "over SD_MAXI instances";
    if (a->ninst != b->ninst) { *at = gy__mini(a->ninst, b->ninst); return "instance count"; }
    for (i = 0; i < a->ninst; i++) if (memcmp(&a->inst[i], &b->inst[i], sizeof a->inst[i])) { *at = i; return "instance"; }
    if (a->nclips != b->nclips || memcmp(a->clips, b->clips, sizeof(gy__ir) * (size_t)a->nclips)) return "clips";
    if (a->ntexts != b->ntexts || memcmp(a->texts, b->texts, sizeof(gy_test_text) * (size_t)a->ntexts)) return "texts";
    if (memcmp(&a->carry, &b->carry, sizeof a->carry)) {
        const unsigned char *p = (const unsigned char *)&a->carry, *q = (const unsigned char *)&b->carry;
        for (i = 0; i < (int)sizeof a->carry && p[i] == q[i]; i++) {}
        *at = i; return "carried state (byte offset)";
    }
    for (i = 0; i < GY__STATES; i++) if (memcmp(&a->states[i], &b->states[i], sizeof a->states[i])) { *at = i; return "widget state"; }
    if (memcmp(a->tn, b->tn, sizeof a->tn)) return "tile tree";
    for (i = 0; i < ntl; i++) if (memcmp(&a->tl[i], &b->tl[i], sizeof a->tl[i])) { *at = i; return "tile"; }
    return NULL;
}

/* the forced frame: everything it could touch is saved and put back, so the real run never sees it */
static gy__ctx sd_save;                        /* static: gy__c is far too big for the stack (EVAL change 2) */
static gy__glyph sd_gsave[GY__GLYPH_SLOTS];
static unsigned char *sd_fbuf, *sd_pbuf, *sd_abuf;
static size_t sd_fcap, sd_pcap, sd_acap;
static uint64_t sd_tsave[3][GY__MAX_TILES];
static unsigned char sd_dsave[GY__MAX_TILES];
static char sd_logsave[sizeof g_log];
static void sd_grow(unsigned char **b, size_t *cap, size_t n) { if (n > *cap) { free(*b); *cap = n + (1 << 20); *b = (unsigned char *)malloc(*cap); } }
static double sd_t_force, sd_t_ui, sd_t_fui;
static double sd_qpc(void) { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart * 1000.0 / (double)f.QuadPart; }
static void sd_force(const char *why) {
    double tf0 = sd_qpc(), tf1;
    int nt = gy__c.tiles_x * gy__c.tiles_y, miss0 = gy__c.glyph_misses, at;
    size_t fu = gy__c.frame.used, pu = gy__c.frame_prev.used;
    uint32_t owner = gy__ctx_owner;
    const char *d;
    sd_grow(&sd_fbuf, &sd_fcap, fu); sd_grow(&sd_pbuf, &sd_pcap, pu); sd_grow(&sd_abuf, &sd_acap, sd_app_n);
    sd_save = gy__c;
    memcpy(sd_gsave, gy__c.glyphs, sizeof sd_gsave);
    if (fu) memcpy(sd_fbuf, gy__c.frame.base, fu);
    if (pu) memcpy(sd_pbuf, gy__c.frame_prev.base, pu);
    if (gy__c.tile_prev && nt) { memcpy(sd_tsave[0], gy__c.tile_prev, 8 * (size_t)nt); memcpy(sd_tsave[1], gy__c.tile_cur, 8 * (size_t)nt); memcpy(sd_dsave, gy__c.tile_dirty, (size_t)nt); }
    if (sd_app_n) memcpy(sd_abuf, sd_app, sd_app_n);
    memcpy(sd_logsave, g_log, sizeof g_log);
    gy__c.test_norender = 1;
    tf1 = sd_qpc(); sd_ui(); sd_t_fui += sd_qpc() - tf1;   /* gy_begin ... gy_end, at the same now */
    sd_record(&sd_forced);
    if (gy__c.glyph_misses != miss0) sd_glyph_new++;
    gy__c = sd_save;                           /* and back */
    memcpy(gy__c.glyphs, sd_gsave, sizeof sd_gsave);
    if (fu) memcpy(gy__c.frame.base, sd_fbuf, fu);
    if (pu) memcpy(gy__c.frame_prev.base, sd_pbuf, pu);
    if (gy__c.tile_prev && nt) { memcpy(gy__c.tile_prev, sd_tsave[0], 8 * (size_t)nt); memcpy(gy__c.tile_cur, sd_tsave[1], 8 * (size_t)nt); memcpy(gy__c.tile_dirty, sd_dsave, (size_t)nt); }
    if (sd_app_n) memcpy(sd_app, sd_abuf, sd_app_n);
    memcpy(g_log, sd_logsave, sizeof g_log);
    gy__ctx_owner = owner;
    if (gy__c.dc && gy__c.dc_font) SelectObject(gy__c.dc, gy__c.dc_font);   /* the DC's font is outside gy__c */
    if (memcmp(&gy__c, &sd_save, sizeof gy__c) || memcmp(gy__c.glyphs, sd_gsave, sizeof sd_gsave)) sd_selfcheck_bad++;
    sd_checks++;
    d = sd_rec_diff(&sd_forced, &sd_last, &at);
    if (!d && gy__c.glyph_misses != miss0) d = "a glyph the last real frame did not draw";
    if (d) {
        if (sd_mismatch < 2) { size_t k = strlen(sd_mlog); snprintf(sd_mlog + k, sizeof sd_mlog - k, "MISMATCH (%s skip, step %d, now %u, mouse %d,%d): %s at %d [forced k%d %d,%d-%d,%d c%08x, real k%d %d,%d-%d,%d c%08x]; ", why, sd_nhash, gy__c.now, gy__c.mx, gy__c.my, d, at, at >= 0 ? sd_forced.inst[at].kind : 0, at >= 0 ? sd_forced.inst[at].x0 : 0, at >= 0 ? sd_forced.inst[at].y0 : 0, at >= 0 ? sd_forced.inst[at].x1 : 0, at >= 0 ? sd_forced.inst[at].y1 : 0, at >= 0 ? sd_forced.inst[at].col0 : 0u, at >= 0 ? sd_last.inst[at].kind : 0, at >= 0 ? sd_last.inst[at].x0 : 0, at >= 0 ? sd_last.inst[at].y0 : 0, at >= 0 ? sd_last.inst[at].x1 : 0, at >= 0 ? sd_last.inst[at].y1 : 0, at >= 0 ? sd_last.inst[at].col0 : 0u); }
        sd_mismatch++;
    }
    sd_t_force += sd_qpc() - tf0;
}

static int sd_spin;                            /* steps whose passes never stopped asking for more */
static int sd_popup_steps;                     /* steps that ended with a popup, menu or » menu open */
/* the pixel hash after a step: a word-wise hash, and only made again when a frame drew (px changes
   only then), so a 1540x950 walk doesn't spend its time hashing the same picture */
static int sd_ph_drawn = -1, sd_ph_frames = -1;
static const uint32_t *sd_ph_px;
static uint64_t sd_ph;
static int sd_ph_wh;
static uint64_t sd_px_hash(void) {
    const uint64_t *q = (const uint64_t *)(const void *)gy_pixels();
    size_t i, n = (size_t)gy_width() * (size_t)gy_height() / 2;
    uint64_t h;
    if (!q) return 0;
    if (gy_width() * gy_height() != sd_ph_wh) sd_ph_drawn = -1;
    if (gy__c.frames_drawn == sd_ph_drawn && gy__c.frames == sd_ph_frames && gy_pixels() == sd_ph_px) return sd_ph;
    if (gy__c.frames_drawn == sd_ph_drawn && gy_pixels() == sd_ph_px && !gy__c.want_full) { sd_ph_frames = gy__c.frames; return sd_ph; }
    h = 0x9E3779B97F4A7C15ull ^ (uint64_t)gy_width() << 32 ^ (uint64_t)gy_height();
    for (i = 0; i < n; i++) h = (h ^ q[i]) * 0x100000001B3ull + (h >> 29);
    if ((size_t)gy_width() * (size_t)gy_height() & 1) h ^= gy_pixels()[(size_t)gy_width() * (size_t)gy_height() - 1];
    sd_ph = h; sd_ph_drawn = gy__c.frames_drawn; sd_ph_frames = gy__c.frames; sd_ph_px = gy_pixels();
    return h;
}
static void sd_ph_reset(void) { sd_ph_drawn = sd_ph_frames = -1; sd_ph_px = NULL; }

static void sd_passes(void) {                  /* gy_frame's loop */
    int n = 0;
    while (gy__c.passes > 0) {
        int s0 = gy__c.settles_skipped;
        if (++n > 16) { sd_spin++; gy__c.passes = 0; break; }
        gy__c.passes--;
        { double t0 = sd_qpc(); sd_ui(); sd_t_ui += sd_qpc() - t0; }
        sd_record(&sd_last);
        if (sd_audit && gy__c.settles_skipped != s0) sd_force("settle");
    }
}
static void sd_leave(void) { LRESULT r; gy__handle(NULL, WM_MOUSELEAVE, 0, 0, &r); }   /* as Windows delivers it */

static void sd_step(const sd_ev *e) {
    int k, m0, p1;
    if (gy__c.now != e->now) gy_input_time(e->now);   /* time moves between steps, before anything runs */
    for (k = 0; gy__c.anim_on && (int)(gy__c.now - gy__c.anim_at) >= 0; k++) {   /* 1. due animations, as gy_frame */
        if (k == 8) { sd_anim_cap++; break; }
        gy__c.anim_on = 0; gy__ask(1); sd_passes();
    }
    m0 = gy__c.moves_skipped;
    switch (e->kind) {                         /* 2. the input, as gy__handle feeds it */
    case SD_MOVE:
        gy__input_move(e->x, e->y);
        if (sd_leaves) { p1 = gy__c.passes; sd_leave(); if (p1 > 0 && gy__c.passes == 0) sd_cancels++; }
        break;
    case SD_LEAVE: p1 = gy__c.passes; sd_leave(); if (p1 > 0 && gy__c.passes == 0) sd_cancels++; break;
    case SD_DOWN: gy_input_mouse(e->x, e->y); gy_input_button(e->a, 1); gy__ask(2); break;
    case SD_UP: gy_input_mouse(e->x, e->y); gy_input_button(e->a, 0); gy__ask(2); break;
    case SD_KEY_DOWN: gy_input_key(e->a, 1); gy__ask(2); break;
    case SD_KEY_UP: gy_input_key(e->a, 0); gy__ask(1); break;
    case SD_CHAR: gy_input_char((uint32_t)e->a); gy__ask(2); break;
    case SD_WHEEL: gy_input_wheel((float)e->a); gy__ask(2); break;
    default: break;                            /* SD_NONE: only time, or an app action already done */
    }
    if (sd_audit && gy__c.moves_skipped != m0 && gy__c.passes == 0) sd_force("move");
    sd_passes();                               /* 3. the passes */
    if (sd_nhash < SD_MAXEV) sd_hash[sd_nhash++] = sd_px_hash();
    if (sd_audit && (gy__c.popup_id || gy__c.fold_row)) sd_popup_steps++;
}

/* --- the scenes the audits walk ------------------------------------------------------------------- */
typedef struct sd_scene { const char *name; int (*setup)(void); void (*ui)(void); void *app; size_t app_n; int w, h; } sd_scene;
static struct { int clicks, pixel, tex, size; } SDD;   /* the demo's own state */
static void sd_demo_ui(void) {                 /* examples/benchscene.c's UI at 1540x950 */
    static const float three[3] = { 160, 160, -1 }, two[2] = { 0.5f, -1 };
    int i;
    gy_begin();
    gy_text("GUICy %s, kernels: %s.  Clicks: %d", GUICY_VERSION, "avx2", SDD.clicks);
    gy_row(3, three);
    if (gy_button("Build")) SDD.clicks++;
    if (gy_button("Stop")) SDD.clicks = 0;
    gy_button("Open folder");
    gy_row(2, two);
    gy_check("Pixel look", &SDD.pixel);
    gy_check("Textures", &SDD.tex);
    gy_row(3, three);
    if (gy_select("Small", SDD.size == 0)) SDD.size = 0;
    if (gy_select("Medium", SDD.size == 1)) SDD.size = 1;
    if (gy_select("Large", SDD.size == 2)) SDD.size = 2;
    gy_row(0, NULL);
    for (i = 0; i < 20; i++) gy_text("Line %d of a longer panel of text, to give the renderer something to skip.", i + 1);
    gy_end();
}
static int sd_set_widgets(void) { s_check_a = 0; s_check_b = 1; s_sel = 1; if (!open_at(420, 250)) return 0; gy_input_mouse(-100, -100); scene(); scene(); return 1; }
static int sd_set_v1(void) { if (!v_open()) return 0; gy_input_mouse(-100, -100); frames(v_scene, 2); return 1; }
static int sd_set_tlayout(void) { return tiles_open(720, 460); }
static int sd_set_tstack(void) {
    if (!tiles_open(720, 460)) return 0;
    gy_input_mouse(30, 245); t_scene(); gy_input_button(0, 1); t_scene();
    gy_input_mouse(90, 113); t_scene(); gy_input_mouse(90, 115); t_scene(); gy_input_button(0, 0); t_scene();
    gy_input_mouse(-100, -100); frames(t_scene, 2);
    return 1;
}
static int sd_set_tzoom(void) { if (!tiles_open(720, 460)) return 0; key_tk(t_scene, GY__TA_ZOOM); return 1; }
static int sd_set_split_lock(void) { gy_shutdown(); if (!open_at(600, 200)) return 0; sp_pos = 0; gy_input_mouse(-100, -100); frames(sp_scene, 2); return 1; }
static int sd_set_layout_lock(void) { if (!l1_open(GY_LOCK_MOVE)) return 0; gy_layout_lock(1); frames(l1_scene, 2); return 1; }
static int sd_set_demo(void) { SDD.clicks = 0; SDD.pixel = 0; SDD.tex = 1; SDD.size = 1; if (!open_at(1540, 950)) return 0; gy_input_mouse(-100, -100); frames(sd_demo_ui, 2); return 1; }
typedef struct sd_open { int x, y, button, dx, dy; } sd_open;   /* dx, dy: a drag (W5 core: a window's title) */
static sd_open sd_opens[8];
static int sd_nopen;
static void sd_openers(const struct sd_scene *sc, float factor);
static int sd_set_w3(void) { if (!open_at(760, 560)) return 0; w3_reset(); gy_input_mouse(-100, -100); frames(w3_scene, 2); return 1; }
static int sd_fault_on;
static void sd_fault_ui(void) {                /* the planted fault: the caret phase from the clock, with no gy_animate */
    gy_begin();
    gy_text("fault: %s", ((gy__c.now / 530) & 1) ? "on" : "off");
    gy_button("Build"); gy_button("Stop");
    gy_end();
}
static int sd_set_fault(void) { if (!open_at(420, 250)) return 0; gy_input_mouse(-100, -100); frames(sd_fault_ui, 2); return 1; }
/* T1: a title drag held over Picker's middle guide; the move mode on; (full) a preselection shown */
static int sd_set_t1drag(void) { if (!t1_open_at(720, 460)) return 0; t1_drag_to("Log", 90, 115); return gy__c.td.on; }
static int sd_set_t1move(void) { if (!t1_open_at(720, 460)) return 0; gy_tile_focus("Log"); t1_scene(); key(t1_scene, GY_MOD_ALT | GY_MOD_SHIFT, 'M'); return gy__c.td.keys; }
#ifdef GUICY_TILING_FULL
static int sd_set_t1presel(void) { if (!t1_open_at(720, 460)) return 0; return gy_tile_presel("Preview", GY_SIDE_RIGHT); }
#endif
/* T5: focus follows the mouse on (a move across a leaf edge moves the focus); the closed strip with 2 buttons */
static int st5_set_ffm(void) { return t5_open_ex(900, 560, "Tools;Edit;Log;Find;Doc2", GY_TILES_FOCUS_MOUSE | GY_TILES_FOCUS_BORDER, -1, 1); }
static int st5_set_strip(void) { if (!t5_open_ex(900, 560, "Edit;Log;Find;Tools;Doc2", GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER, -1, 1)) return 0; t5_focus("Find"); t5_tk(GY__TA_CLOSE); t5_focus("Log"); t5_tk(GY__TA_CLOSE); return gy__cstrip_on(); }
static const sd_scene SD_SCENES[] = {
    { "widgets", sd_set_widgets, scene, &s_check_a, sizeof s_check_a, 420, 250 },
    { "v1", sd_set_v1, v_scene, &V, sizeof V, 640, 520 },
    { "tile_layout", sd_set_tlayout, t_scene, &T, sizeof T, 720, 460 },
    { "tile_stack", sd_set_tstack, t_scene, &T, sizeof T, 720, 460 },
    { "tile_zoom", sd_set_tzoom, t_scene, &T, sizeof T, 720, 460 },
    { "l1_split_lock", sd_set_split_lock, sp_scene, &sp_pos, sizeof sp_pos, 600, 200 },
    { "l1_layout_lock", sd_set_layout_lock, l1_scene, NULL, 0, 900, 500 },
    { "demo", sd_set_demo, sd_demo_ui, &SDD, sizeof SDD, 1540, 950 },
    { "g2_tabbed", g2_set_tabbed, g2_scene, &G, sizeof G, 720, 460 },     /* G2 (g2.md 4.3): an overflowing TABBED strip */
    { "g2_stacked", g2_set_stacked, g2_scene, &G, sizeof G, 720, 460 },   /* a STACKED container's 3 title rows */
    { "g2_list", g2_set_list, g2_scene, &G, sizeof G, 720, 460 },         /* the TABBED strip's » list open */
    { "p1_row", sdp_set_row, sdp_row_ui, &SDP, sizeof SDP, 260, 250 },   /* P1 (p1.md 6): a folding items row, its » menu open */
    { "p1_docks", sdp_set_dock, sdp_dock_ui, &SDP, sizeof SDP, 420, 250 }, /* the toolbar dock, a free and a locked handle */
    { "p1_splitn", sdp_set_split, sdp_split_ui, &SDP, sizeof SDP, 420, 250 }, /* a 3-way gy_splitn */
    { "w3", sd_set_w3, w3_scene, &W, sizeof W, 760, 560 },                 /* W3 (w3.md 3.7): every new widget, the split list and edit menus clicked */
#ifndef GUICY_NO_OVERLAY                       /* W5 core (w5core.md 3): a shown window, windows dragged, an open modal */
    { "w5_win", sw5_set_win, sw5_ui, &X5, sizeof X5, 900, 560 },
    { "w5_drag", sw5_set_drag, sw5_ui, &X5, sizeof X5, 900, 560 },
    { "w5_modal", sw5_set_modal, sw5_ui, &X5, sizeof X5, 900, 560 },
    { "t4_float", st4_set_float, st4_ui, &T4, sizeof T4, 900, 560 },       /* T4: a float (its title dragged, its button) */
    { "t4_panel", st4_set_panel, st4_ui, &T4, sizeof T4, 900, 560 },       /* a shown auto-hide panel (its strip entry clicked) */
    { "t4_scratch", st4_set_scratch, st4_ui, &T4, sizeof T4, 900, 560 },   /* a shown scratchpad tile (and the scratch key) */
#endif
#ifdef GUICY_TILING_FULL                       /* full.md 4: user locks, undo, the title menu */
    { "full_pill", sd_set_full_pill, fu_scene, NULL, 0, 900, 500 },       /* Main user-locked: the pill padlock */
    { "full_msg", sd_set_full_msg, fu_scene, NULL, 0, 900, 500 },         /* the lock message showing */
    { "full_div", sd_set_full_div, fu_scene, NULL, 0, 900, 500 },         /* a divider drag held as an open undo step */
    { "full_stack", sd_set_full_stack, fu_scene, NULL, 0, 900, 500 },     /* a two-tab stack with one tab pinned */
    { "full_menu", sd_set_full_menu, fu_scene, NULL, 0, 900, 500 },       /* the title menu open, a greyed row's hint */
#endif
    { "w1_table", sdw_set, sdw_ui, &SDW, sizeof SDW, 420, 300 },          /* W1 (w1.md 3.8): 100,000 rows, a frozen column, a » */
    { "w4", sw4_set, w4_ui, &W4, sizeof W4, 640, 420 },                    /* W4 (w4.md 15.2): one of each picker; the walk opens each */
    { "r1_drag", sr1_set, r1_scene, &R1, sizeof R1, 420, 250 },            /* R1 (r1.md 8.2): a drag area in a scroll region, left and right drags */
    { "t5_ffm", st5_set_ffm, t5_draw, &T5, sizeof T5, 900, 560 },     /* T5: focus follows the mouse */
    { "t5_strip", st5_set_strip, t5_draw, &T5, sizeof T5, 900, 560 },   /* T5: the closed strip, two buttons (the walk clicks them) */
    { "w2_bar", sw2_set_bar, w2_ui, &M, sizeof M, 800, 600 },          /* W2 (0.3): the bar at rest */
    { "w2_menu", sw2_set_menu, w2_ui, &M, sizeof M, 800, 600 },        /* File open with Recent open: the walk crosses rows, the hand-over */
    { "w2_ctx", sw2_set_ctx, w2_ui, &M, sizeof M, 800, 600 },          /* a right-click menu with a check, a shortcut, an open submenu */
    { "t1_drag", sd_set_t1drag, t1_scene, &T1, sizeof T1, 720, 460 },   /* T1: a title drag held over a zone; presses on titles */
    { "t1_move", sd_set_t1move, t1_scene, &T1, sizeof T1, 720, 460 },   /* the move mode on */
#ifdef GUICY_TILING_FULL
    { "t1_presel", sd_set_t1presel, t1_scene, &T1, sizeof T1, 720, 460 },   /* a preselection's preview */
    { "t2_master", sd_set_t2master, t2_scene, &T2, sizeof T2, 720, 460 },   /* T2: MASTER with a pinned Side; the walk cycles it and presses titles */
    { "t2_fallback", sd_set_t2fall, t2_scene, &T2, sizeof T2, 480, 300 },   /* a GRID drawn as the fallback strip */
#endif
};
static const sd_scene SD_FAULT = { "sp_fault", sd_set_fault, sd_fault_ui, NULL, 0, 420, 250 };
#define SD_NSCENES ((int)(sizeof SD_SCENES / sizeof SD_SCENES[0]))

static void sd_openers(const struct sd_scene *sc, float factor) {
    sd_nopen = 0;
    if (strcmp(sc->name, "p1_row") && strcmp(sc->name, "w3") && strncmp(sc->name, "w5_", 3) && strcmp(sc->name, "w4") && strncmp(sc->name, "t4_", 3)
        && strcmp(sc->name, "r1_drag") && strncmp(sc->name, "w2_", 3)) return;
    gy_shutdown();
    if (!sc->setup()) return;
    gy_scale_set(factor); sc->ui(); sc->ui();
    memset(sd_opens, 0, sizeof sd_opens);
#ifndef GUICY_NO_OVERLAY
    if (!strncmp(sc->name, "w5_", 3)) {        /* W5 core: Find's Next, title drags there and back, the modal's opener and Cancel */
        gy__ir R = w5_R("Find");
        if (!strcmp(sc->name, "w5_win")) {
            sd_opens[0].x = w5_cx(X5.w[0].rb[0]); sd_opens[0].y = w5_cy(X5.w[0].rb[0]);
            sd_opens[1].x = W5_TX(R); sd_opens[1].y = W5_TY(R); sd_opens[1].dx = 24; sd_opens[1].dy = 16;
            sd_nopen = 2;
        } else if (!strcmp(sc->name, "w5_drag")) {
            gy__ir N = w5_R("Note");
            sd_opens[0].x = W5_TX(R); sd_opens[0].y = W5_TY(R); sd_opens[0].dx = 40; sd_opens[0].dy = 25;
            sd_opens[1].x = W5_TX(N); sd_opens[1].y = W5_TY(N); sd_opens[1].dx = -30; sd_opens[1].dy = 10;
            sd_opens[2].x = R.x + R.w - 2; sd_opens[2].y = R.y + R.h - 2; sd_opens[2].dx = 20; sd_opens[2].dy = -12;
            sd_nopen = 3;
        } else {
            sd_opens[0].x = w5_cx(X5.rmc); sd_opens[0].y = w5_cy(X5.rmc);
            sd_opens[1].x = w5_cx(X5.rdel); sd_opens[1].y = w5_cy(X5.rdel);
            sd_nopen = 2;
        }
        gy_shutdown();
        return;
    }
    if (!strncmp(sc->name, "t4_", 3)) {        /* T4: a float's title dragged and its button; a strip entry; a scratchpad tile's button */
        int o = sc->name[3] == 'f' ? t4_o("Log") : sc->name[3] == 'p' ? t4_o("Picker") : t4_o("Settings");
        gy__ir R = o >= 0 ? gy__c.ovl[o].r : (gy__ir){ 0, 0, 0, 0 };
        if (sc->name[3] == 'f') {
            sd_opens[0].x = R.x + R.w - 40; sd_opens[0].y = R.y + GY__TITLE_H / 2; sd_opens[0].dx = 30; sd_opens[0].dy = 16;
            sd_opens[1].x = w5_cx(T4.br[2]); sd_opens[1].y = w5_cy(T4.br[2]);
            sd_opens[2].x = R.x + R.w - 40; sd_opens[2].y = R.y + GY__TITLE_H / 2 + 16; sd_opens[2].dx = -30; sd_opens[2].dy = -16;
            sd_nopen = 3;
        } else if (sc->name[3] == 'p') {
            gy__ir e = o >= 0 ? gy__c.ovl[o].er : R;
            sd_opens[0].x = w5_cx(e); sd_opens[0].y = w5_cy(e);
            sd_opens[1].x = w5_cx(T4.br[1]); sd_opens[1].y = w5_cy(T4.br[1]);
            sd_nopen = 2;
        } else {
            sd_opens[0].x = w5_cx(T4.br[3]); sd_opens[0].y = w5_cy(T4.br[3]);
            sd_nopen = 1;
        }
        gy_shutdown();
        return;
    }
#endif
    if (!strcmp(sc->name, "r1_drag")) {        /* R1: a left and a right drag on the drag area, and one out of it */
        float k = gy__c.scale;
        int cx = (int)((r1_area.x + r1_area.w / 2) * k), cy = (int)((r1_area.y + r1_area.h / 2) * k);
        memset(sd_opens, 0, sizeof sd_opens);
        sd_opens[0].x = cx; sd_opens[0].y = cy; sd_opens[0].dx = 30; sd_opens[0].dy = -12;
        sd_opens[1].x = cx - 40; sd_opens[1].y = cy; sd_opens[1].button = 1; sd_opens[1].dx = -20; sd_opens[1].dy = 18;
        sd_opens[2].x = cx + 60; sd_opens[2].y = cy + 10; sd_opens[2].dx = 200; sd_opens[2].dy = 160;
        sd_nopen = 3;
        gy_shutdown();
        return;
    }
    if (!strncmp(sc->name, "w2_", 3)) {        /* W2: presses on the File and Edit titles, a press on Recent, a right press on the context area */
        gy__ir f = gy__c.mb.top_r[0], e = gy__c.mb.top_r[1], rc, ca;
        memset(sd_opens, 0, sizeof sd_opens);
        sd_opens[0].x = W2CX(f); sd_opens[0].y = W2CY(f);
        sd_opens[1].x = W2CX(e); sd_opens[1].y = W2CY(e);
        sd_nopen = 2;
        rc = w2_txt("Recent"); ca = w2_txt("Context area");
        if (rc.w) { sd_opens[2].x = W2CX(rc); sd_opens[2].y = W2CY(rc); sd_nopen = 3; }
        if (ca.w) { sd_opens[sd_nopen].x = W2CX(ca); sd_opens[sd_nopen].y = W2CY(ca); sd_opens[sd_nopen].button = 1; sd_nopen++; }
        gy_shutdown();
        return;
    }
    if (!strcmp(sc->name, "w4")) {             /* W4: the colour field, the calendar button, the find, font and key fields */
        gy__ir d = W4.r[1];
        memset(sd_opens, 0, sizeof sd_opens);
        sd_opens[0].x = w4_cx(W4.r[0]); sd_opens[0].y = w4_cy(W4.r[0]);
        sd_opens[1].x = d.x + d.w - GY__S.check / 2 - GY__S.radius; sd_opens[1].y = w4_cy(d);
        sd_opens[2].x = w4_cx(W4.r[3]); sd_opens[2].y = w4_cy(W4.r[3]);
        sd_opens[3].x = w4_cx(W4.r[5]); sd_opens[3].y = w4_cy(W4.r[5]);
        sd_opens[4].x = W4.r[4].x + 10; sd_opens[4].y = w4_cy(W4.r[4]);
        sd_nopen = 5;
        gy_shutdown();
        return;
    }
    if (!strcmp(sc->name, "p1_row")) {         /* the » */
        gy__irow *r = p1_row("sdp_row");
        if (r) { sd_opens[0].x = r->more.x + r->more.w / 2; sd_opens[0].y = r->more.y + r->more.h / 2; sd_opens[0].button = 0; sd_nopen = 1; }
    } else {                                   /* the split button's arrow, the menu field and the text box (right-clicks) */
        sd_opens[0].x = W.r[R_SPLIT].x + W.r[R_SPLIT].w - gy__c.rs.button_w / 2; sd_opens[0].y = W.r[R_SPLIT].y + W.r[R_SPLIT].h / 2; sd_opens[0].button = 0;
        sd_opens[1].x = W.r[R_F4].x + W.r[R_F4].w - 10; sd_opens[1].y = W.r[R_F4].y + W.r[R_F4].h / 2; sd_opens[1].button = 1;
        sd_opens[2].x = W.r[R_TB].x + 30; sd_opens[2].y = W.r[R_TB].y + 20; sd_opens[2].button = 1;
        sd_nopen = 3;
    }
    gy_shutdown();
}

/* every glyph a walk can draw is in the cache before the first counted step */
static void sd_prewarm(void) {
    char t[160];
    sd_ui(); sd_ui();
    snprintf(t, sizeof t, "0123456789.-%% %s %s", V.name, "Badlands Highland Mine Copy Paste Locked: this divider");
    gy_begin(); gy_canvas_text(0, 0, t, gy_theme_get()->text); gy_font(0); gy_end();
    sd_ui(); sd_ui();
}

static unsigned sd_rng;
static unsigned sd_rand(void) { sd_rng = sd_rng * 1103515245u + 12345u; return sd_rng >> 16; }
static int sd_ty0, sd_ty1;                     /* T1: when set, the walk's presses land on these title rows (real title drags) */
static int sd_cyc;                             /* T2: when set, the walk presses the layout key (Alt+Shift+Period) now and then (the layout cycles) */
static int sd_t4key;                           /* T4: when set, the walk presses the scratch key (Alt+F1) now and then */
/* the openers of a scene's popups and menus (the p1 », W3's split list and edit menus): the walk clicks
   one now and then, so the quick walks see a popup opening and closing too (Master Control, 2026-11-30) */
/* a seeded walk: n moves (most small, some jumps, a few out of the window), a press every 50 moves held
   for 3 moves (a drag), a click on one of the scene's openers every 15 moves, and the clock moved
   0-3,000 ms between steps */
static void sd_walk_make(unsigned seed, int w, int h, int n) {
    int i, x = w / 2, y = h / 2;
    unsigned now = 5000;
    sd_rng = seed; sd_nev = 0;
    for (i = 0; i < n && sd_nev < SD_MAXEV - 2; i++) {
        unsigned r = sd_rand() % 100, dt = r < 50 ? sd_rand() % 50 : r < 90 ? 50 + sd_rand() % 550 : 600 + sd_rand() % 2401;
        sd_ev e;
        now += dt;
        if (i % 50 == 10 && sd_ty0) y = sd_rand() % 2 ? sd_ty0 : sd_ty1;   /* T1: a press on a title, then 3 moves of up to 8 px: a real drag */
        if (i % 50 == 10) { e.now = now; e.kind = SD_DOWN; e.x = x; e.y = y; e.a = 0; sd_evs[sd_nev++] = e; now += sd_rand() % 50; }
        if (i % 50 == 13) { e.now = now; e.kind = SD_UP; e.x = x; e.y = y; e.a = 0; sd_evs[sd_nev++] = e; now += sd_rand() % 50; }
        if (sd_cyc && i % 50 == 30 && sd_nev < SD_MAXEV - 8) {   /* T2: the layout key (Alt+Shift+Period) down and up */
            static const int ks[6][2] = { { SD_KEY_DOWN, GY_KEY_ALT }, { SD_KEY_DOWN, GY_KEY_SHIFT }, { SD_KEY_DOWN, GY_KEY_PERIOD }, { SD_KEY_UP, GY_KEY_PERIOD },
                                          { SD_KEY_UP, GY_KEY_SHIFT }, { SD_KEY_UP, GY_KEY_ALT } };
            int q;
            for (q = 0; q < 6; q++) { e.now = now; e.kind = ks[q][0]; e.x = x; e.y = y; e.a = ks[q][1]; sd_evs[sd_nev++] = e; now += 10 + sd_rand() % 40; }
        }
        if (sd_t4key && i % 50 == 40 && sd_nev < SD_MAXEV - 6) {   /* T4: the scratch key (Alt+F1) down and up */
            static const int ks[4][2] = { { SD_KEY_DOWN, GY_KEY_ALT }, { SD_KEY_DOWN, GY_KEY_F1 }, { SD_KEY_UP, GY_KEY_F1 }, { SD_KEY_UP, GY_KEY_ALT } };
            int q;
            for (q = 0; q < 4; q++) { e.now = now; e.kind = ks[q][0]; e.x = x; e.y = y; e.a = ks[q][1]; sd_evs[sd_nev++] = e; now += 10 + sd_rand() % 40; }
        }
        if (sd_nopen && i % 15 == 5 && sd_nev < SD_MAXEV - 6 && (i % 50 < 10 || i % 50 > 13)) {   /* an opener, clicked (or dragged) */
            const sd_open *o = &sd_opens[(i / 15) % sd_nopen];
            e.now = now; e.kind = SD_MOVE; e.x = o->x; e.y = o->y; e.a = 0; sd_evs[sd_nev++] = e; now += 10;
            e.now = now; e.kind = SD_DOWN; e.a = o->button; sd_evs[sd_nev++] = e; now += 10 + sd_rand() % 40;
            if (o->dx || o->dy) {              /* a drag: two moves with the button held */
                e.now = now; e.kind = SD_MOVE; e.x = o->x + o->dx / 2; e.y = o->y + o->dy / 2; e.a = 0; sd_evs[sd_nev++] = e; now += 10;
                e.now = now; e.kind = SD_MOVE; e.x = o->x + o->dx; e.y = o->y + o->dy; sd_evs[sd_nev++] = e; now += 10;
                e.a = o->button;
            }
            e.now = now; e.kind = SD_UP; sd_evs[sd_nev++] = e; now += sd_rand() % 50;
        }
        r = sd_rand() % 100;
        if (r < 70) { x += (int)(sd_rand() % 17) - 8; y += (int)(sd_rand() % 17) - 8; }
        else if (r < 97) { x = (int)(sd_rand() % (unsigned)w); y = (int)(sd_rand() % (unsigned)h); }
        else { x = -20 - (int)(sd_rand() % 40); y = (int)(sd_rand() % (unsigned)h); }
        if (r < 70) { x = gy__clampi(x, 0, w - 1); y = gy__clampi(y, 0, h - 1); }
        e.now = now; e.kind = SD_MOVE; e.x = x; e.y = y; e.a = 0;
        sd_evs[sd_nev++] = e;
    }
}

/* W1: the table scene's walk also scrolls (the wheel over the rows), clicks the Size header (a sort) and
   the » (its list opens; the next click closes it) now and then: the places in DIPs times the factor */
static void sd_w1_extra(float f, int w) {
    static sd_ev out[SD_MAXEV];
    int i, n = 0;
    for (i = 0; i < sd_nev && n < SD_MAXEV - 4; i++) {
        sd_ev e = sd_evs[i];
        out[n++] = e;
        if (e.kind != SD_MOVE || i % 5) continue;
        {   unsigned r = sd_rand() % 3;
            int x = r == 0 ? (int)(150 * f) : r == 1 ? (int)(130 * f) : w - (int)(31 * f), y = r == 0 ? (int)(130 * f) : (int)(60 * f);
            sd_ev m = { e.now + 1, SD_MOVE, x, y, 0 }, a = m;
            out[n++] = m;
            if (r == 0) { a.kind = SD_WHEEL; a.a = sd_rand() % 3 ? -1 : 1; a.now += 1; out[n++] = a; }
            else { a.kind = SD_DOWN; a.now += 1; out[n++] = a; a.kind = SD_UP; a.now += 1; out[n++] = a; }
        }
    }
    memcpy(sd_evs, out, sizeof(sd_ev) * (size_t)n); sd_nev = n;
}

/* one scene, one factor, one leave mode: the walk with the audit on, then the same steps under
   gy_speed(0) with no audit, pixel hash against pixel hash after every step */
typedef struct sd_res { int steps, mismatch, checks, cancels, moves, skipped, settles, hash_bad, anim_cap, glyph_new, selfbad, hits_max, spin; } sd_res;
static uint64_t sd_hash_on[SD_MAXEV];
static int sd_walk_run(const sd_scene *sc, float factor, int leaves, int flags, sd_res *res) {
    int i, n;
    gy_stats a, b;
    size_t loglen = strlen(g_log);
    memset(res, 0, sizeof *res);
    gy_shutdown();
    if (!sc->setup()) return 0;
    sd_ph_reset();
    gy_scale_set(factor); gy_speed(flags);
    sd_ui = sc->ui; sd_app = sc->app; sd_app_n = sc->app_n; sd_leaves = leaves; sd_audit = 1;
    sd_prewarm();
    sd_mismatch = sd_checks = sd_cancels = sd_anim_cap = sd_glyph_new = sd_selfcheck_bad = sd_spin = 0; sd_nhash = 0; sd_mlog[0] = 0;
    sd_record(&sd_last);
    a = gy_get_stats();
    for (i = 0; i < sd_nev; i++) sd_step(&sd_evs[i]);
    b = gy_get_stats();
    n = sd_nhash; memcpy(sd_hash_on, sd_hash, sizeof(uint64_t) * (size_t)n);
    res->steps = n; res->mismatch = sd_mismatch; res->checks = sd_checks; res->cancels = sd_cancels;
    res->moves = b.moves - a.moves; res->skipped = b.moves_skipped - a.moves_skipped; res->settles = b.settles_skipped - a.settles_skipped;
    res->anim_cap = sd_anim_cap; res->glyph_new = sd_glyph_new; res->selfbad = sd_selfcheck_bad; res->hits_max = gy__c.hits_max; res->spin = sd_spin;
    gy_shutdown();                             /* the reference: the same steps under gy_speed(0), no forced frames */
    if (!sc->setup()) return 0;
    sd_ph_reset();
    gy_scale_set(factor); gy_speed(0);
    sd_audit = 0;
    sd_prewarm();
    sd_nhash = 0;
    for (i = 0; i < sd_nev; i++) sd_step(&sd_evs[i]);
    for (i = 0; i < n && i < sd_nhash; i++) if (sd_hash[i] != sd_hash_on[i]) res->hash_bad++;
    if (sd_nhash != n) res->hash_bad++;
    g_log[gy__mini((int)loglen, (int)sizeof g_log - 1)] = 0;   /* the scenes' own click notes go */
    return 1;
}

static const char *sd_only_prefix;             /* w5_speed: only the scenes whose name starts with it */
static __attribute__((unused)) void sd_only_set(const char *prefix) { sd_only_prefix = prefix; }
/* the audit over every scene, factor and leave mode; flags: the shortcuts on in the audited run */
static int sd_audit_all(int flags, int want_moves, int want_settles, int nmoves) {
    static const float factors[3] = { 1.0f, 1.25f, 2.0f };
    int s, f, l, ok = 1;
    for (s = 0; s < SD_NSCENES; s++) {
        int sk = 0, mv = 0, st = 0, ca = 0, ck = 0, bad = 0, hm = 0;
        sd_popup_steps = 0;
        {   char only[32];                     /* GYTEST_SD_SCENE=name: one scene only (a debugging aid) */
            if (GetEnvironmentVariableA("GYTEST_SD_SCENE", only, sizeof only) && strcmp(only, SD_SCENES[s].name)) continue; }
        if (sd_only_prefix && strncmp(SD_SCENES[s].name, sd_only_prefix, strlen(sd_only_prefix))) continue;
        for (f = 0; f < 3; f++)
            for (l = 0; l < 2; l++) {
                sd_res r;
                if (!strncmp(SD_SCENES[s].name, "t1_", 3)) { sd_ty0 = 18; sd_ty1 = 245; }   /* T1: the walk presses t_scene's two title rows */
                if (!strncmp(SD_SCENES[s].name, "t2_", 3)) { sd_ty0 = 18; sd_ty1 = 245; sd_cyc = 1; }   /* T2: titles and the cycle key */
                if (!strncmp(SD_SCENES[s].name, "t4_", 3)) sd_t4key = 1;   /* T4: the scratch key now and then */
                sd_openers(&SD_SCENES[s], factors[f]);
                sd_walk_make(0x5EED0000u + (unsigned)(s * 16 + f * 2 + l), SD_SCENES[s].w, SD_SCENES[s].h, nmoves);
                if (!strncmp(SD_SCENES[s].name, "w1_", 3)) sd_w1_extra(factors[f], SD_SCENES[s].w);
                sd_ty0 = sd_ty1 = sd_cyc = sd_t4key = 0;
                {   DWORD t0 = GetTickCount();
                    if (!sd_walk_run(&SD_SCENES[s], factors[f], l, flags, &r)) { LOG("%s: setup failed; ", SD_SCENES[s].name); return 0; }
                    if (GetEnvironmentVariableA("GYTEST_SD_TRACE", NULL, 0)) { FILE *tf = fopen("work/tmp/sd_trace.txt", "a"); if (tf) { fprintf(tf, "  %s %.2f %d: %lu ms, %d steps, %d checks, %d skipped; force %.0f ms (its ui %.0f), real ui %.0f ms\n", SD_SCENES[s].name, (double)factors[f], l, GetTickCount() - t0, r.steps, r.checks, r.skipped, sd_t_force, sd_t_fui, sd_t_ui); sd_t_force = sd_t_fui = sd_t_ui = 0; fclose(tf); } }
                }
                sk += r.skipped; mv += r.moves; st += r.settles; ca += r.cancels; ck += r.checks; hm = gy__maxi(hm, r.hits_max);
                if (r.mismatch || r.hash_bad || r.anim_cap || r.selfbad || r.spin) {
                    LOG("%s at %.2f%s: %d mismatches, %d step hashes differ from gy_speed(0), %d animation caps, %d self-check, %d steps that never settled; ",
                        SD_SCENES[s].name, (double)factors[f], l ? " with leaves" : "", r.mismatch, r.hash_bad, r.anim_cap, r.selfbad, r.spin);
                    bad = 1;
                }
                if (sd_mlog[0]) { LOG("%s at %.2f%s: %s", SD_SCENES[s].name, (double)factors[f], l ? " with leaves" : "", sd_mlog); sd_mlog[0] = 0; }
                if (r.glyph_new) LOG("%s at %.2f%s: %d forced frames drew a new glyph; ", SD_SCENES[s].name, (double)factors[f], l ? " with leaves" : "", r.glyph_new);
            }
        if (sd_popup_steps) LOG("%s: a popup open after %d steps; ", SD_SCENES[s].name, sd_popup_steps);
        LOG("%s: %d moves, %d skipped (%.0f %%, %d cancels), %d settles skipped, %d checks, hits_max %d%s; ", SD_SCENES[s].name, mv, sk,
            mv ? 100.0 * sk / mv : 0.0, ca, st, ck, hm, hm >= GY__HITS ? " (hit list full: no move skips)" : "");
        if (bad) ok = 0;
        w4_os_off();                           /* W4's scene put its OS stubs in */
        if (want_moves && sk == 0) { LOG("%s: no move was skipped; ", SD_SCENES[s].name); ok = 0; }
        if (want_settles && st == 0) { LOG("%s: no settle was skipped; ", SD_SCENES[s].name); ok = 0; }
    }
    return ok;
}

/* the tip walk: into a tipped button, small moves inside it across the 500 ms threshold, then out */
static int sd_tip_walk(int *tip_ids_bad, int *first_after_skipped, int *before_skipped, int *mism) {
    static unsigned tip_since_on[64];
    static uint32_t tip_id_on[64];
    static int skip_on[64];
    int i, n = 0, k;
    unsigned now = 5000;
    sd_nev = 0;
    for (i = 0; i < 2; i++) { sd_ev e = { now += 20, SD_MOVE, 600, 500, 0 }; sd_evs[sd_nev++] = e; }   /* empty space first */
    { sd_ev e = { now += 20, SD_MOVE, 150, 328, 0 }; sd_evs[sd_nev++] = e; }                          /* into Build##k */
    for (i = 0; i < 9; i++) { sd_ev e = { now += 100, SD_MOVE, 150 + (i & 1), 328 + (i % 3 == 0), 0 }; sd_evs[sd_nev++] = e; }   /* 900 ms of small moves */
    { sd_ev e = { now += 100, SD_MOVE, 152, 329, 0 }; sd_evs[sd_nev++] = e; }                         /* the first move after the tip */
    { sd_ev e = { now += 100, SD_MOVE, 600, 500, 0 }; sd_evs[sd_nev++] = e; }                         /* out */
    for (k = 0; k < 2; k++) {
        gy_shutdown();
        if (!sd_set_v1()) return 0;
        V.tip = 1; sd_ph_reset();
        gy_speed(k == 0 ? GY_SPEED_ALL : 0);
        sd_ui = v_scene; sd_app = &V; sd_app_n = sizeof V; sd_leaves = 0; sd_audit = k == 0;
        sd_prewarm();
        sd_mismatch = 0; sd_nhash = 0;
        sd_record(&sd_last);
        for (i = 0; i < sd_nev; i++) {
            int s0 = gy__c.moves_skipped;
            sd_step(&sd_evs[i]);
            if (k == 0) { tip_id_on[i] = gy__c.tip_id; tip_since_on[i] = gy__c.tip_since; skip_on[i] = gy__c.moves_skipped != s0; }
            else if (tip_id_on[i] != gy__c.tip_id || tip_since_on[i] != gy__c.tip_since) (*tip_ids_bad)++;
        }
        if (k == 0) { *mism = sd_mismatch; n = sd_nev; memcpy(sd_hash_on, sd_hash, sizeof(uint64_t) * (size_t)sd_nhash); }
        else for (i = 0; i < sd_nhash; i++) if (sd_hash[i] != sd_hash_on[i]) (*tip_ids_bad)++;
    }
    for (i = 3; i < 3 + 4; i++) if (!skip_on[i]) (*before_skipped)++;   /* the moves in the first 400 ms: all skipped */
    *first_after_skipped = skip_on[n - 2];
    V.tip = 0;
    return 1;
}

/* the audits quick: 60 moves a walk (every scene, factor and leave mode, the same seeds); --long: 2000 */
#define SD_QN(n) (g_long || g_trace ? (n) : (n) * 3 / 100)
static int t_speed_move_audit(void) {
    int ok, tb = 0, fa = 0, bs = 0, mm = 0;
    sd_res r;
    SDW.sorts = SDW.opens = SDW.scrolled = 0;
    ok = sd_audit_all(GY_SPEED_ALL, 1, 0, SD_QN(2000));
    LOG("w1_table's walks: %d sorts, %d frames with the column list open, %d frames scrolled; ", SDW.sorts, SDW.opens, SDW.scrolled);   /* W1 */
    if (!sd_tip_walk(&tb, &fa, &bs, &mm)) return 0;
    LOG("tip walk: %d mismatches, %d moves before the tip not skipped, first move after the tip %s, %d tip_id/tip_since/hash differences; ",
        mm, bs, fa ? "SKIPPED" : "ran a frame", tb);
    if (mm || bs || fa || tb) ok = 0;
    sd_nopen = 0; sd_walk_make(0xFA017u, 420, 250, 400);   /* the check of the check: the planted fault must be seen */
    if (!sd_walk_run(&SD_FAULT, 1.0f, 0, GY_SPEED_ALL, &r)) return 0;
    LOG("sp_fault: %d mismatches in %d checks (must be > 0); ", r.mismatch, r.checks);
    if (r.mismatch == 0) { LOG("the audit did not see the planted fault; "); ok = 0; }
    if (!sd_set_widgets()) return 0;           /* the picture: the widget scene */
    return ok;
}

/* --- S2 unit checks: the move filter decides right ----------------------------------------------- */
static int t_speed_move_filter(void) {
    int i, bad = 0, m0;
    gy__ir b;
    if (!sd_set_widgets()) return 0;
    gy_speed(GY_SPEED_ALL);
    gy_input_mouse(300, 225); scene();         /* empty space */
    b = (gy__ir){ 8, 42, 110, 28 };            /* the Build button: found from the draw list below */
    for (i = 0; i < gy__c.ninst; i++) if (gy__c.inst[i].kind == GY__K_BOX && gy__c.inst[i].x0 == 8 && gy__c.inst[i].y0 > 30) { b = (gy__ir){ gy__c.inst[i].x0, gy__c.inst[i].y0, gy__c.inst[i].x1 - gy__c.inst[i].x0, gy__c.inst[i].y1 - gy__c.inst[i].y0 }; break; }
    for (i = 0; i < 20; i++) if (gy__move_matters(300 + i % 5, 225 - i % 4)) bad++;
    CHECK(!bad, "%d of 20 moves in empty space would run a frame", bad);
    gy_input_mouse(b.x + 5, b.y + 5); scene();
    for (i = 0; i < 20; i++) if (gy__move_matters(b.x + 5 + i % 7, b.y + 5 + i % 5)) bad++;
    CHECK(!bad, "%d of 20 moves inside Build would run a frame", bad);
    CHECK(gy__move_matters(b.x - 1, b.y + 5) && gy__move_matters(b.x + b.w, b.y + 5) && gy__move_matters(b.x + 5, b.y - 1) && gy__move_matters(b.x + 5, b.y + b.h),
          "a move across Build's edge would run no frame");
    gy_input_button(0, 1); scene();
    for (i = 0; i < 20; i++) if (!gy__move_matters(b.x + 5 + i % 7, b.y + 5)) bad++;
    CHECK(!bad, "%d moves with the button held would run no frame", bad);
    gy_input_button(0, 0); scene(); scene();
    gy_speed(GY_SPEED_ALL & ~GY_SPEED_MOVES);
    CHECK(gy__move_matters(b.x + 6, b.y + 6), "GY_SPEED_MOVES off: a move ran no frame");
    gy_speed(GY_SPEED_ALL);
    gy__c.hit_raw[!gy__c.hcur] = 1;
    CHECK(gy__move_matters(b.x + 6, b.y + 6), "after a frame that read the mouse as numbers, a move ran no frame");
    gy_input_mouse(300, 225); scene(); scene();   /* back in empty space, a clean list */
    /* the cancel: a move into Build, then a free leave, before any frame */
    {   uint64_t h0 = frame_hash();
        m0 = gy__c.moves_skipped;
        gy__c.passes = 0;
        gy__input_move(b.x + 5, b.y + 5);
        CHECK(gy__c.passes == 2 && gy__c.only_moves, "the move into Build asked for no frame (passes %d, only_moves %d)", gy__c.passes, gy__c.only_moves);
        sd_leave();
        CHECK(gy__c.passes == 0 && !gy__c.only_moves && gy__c.moves_skipped == m0 + 2, "the cancel: passes %d, only_moves %d, skipped +%d (want 0, 0, +2)",
              gy__c.passes, gy__c.only_moves, gy__c.moves_skipped - m0);
        scene();
        CHECK(frame_hash() == h0, "the frame after the cancel differs from the last one");
        LOG("cancel: move + leave, passes 2 -> 0, skipped +2; ");
    }
    /* no cancel: the button held, a key press between, hit_raw set */
    gy_input_mouse(300, 225); scene(); scene();
    gy__c.passes = 0; gy_input_button(0, 1); gy__ask(2); gy__input_move(b.x + 5, b.y + 5); sd_leave();
    CHECK(gy__c.passes == 2, "held: the leave cancelled the frame");
    while (gy__c.passes) { gy__c.passes--; scene(); }
    gy_input_button(0, 0); gy__ask(2); while (gy__c.passes) { gy__c.passes--; scene(); }
    gy_input_mouse(300, 225); scene(); scene();
    gy__c.passes = 0; gy__input_move(b.x + 5, b.y + 5); gy_input_key('Q', 1); gy__ask(2); sd_leave();
    CHECK(gy__c.passes == 2, "a key between: the leave cancelled the frame");
    while (gy__c.passes) { gy__c.passes--; scene(); }
    gy_input_key('Q', 0); scene();
    gy_input_mouse(300, 225); scene(); scene();
    gy__c.hit_raw[!gy__c.hcur] = 1;
    gy__c.passes = 0; gy__input_move(b.x + 5, b.y + 5); sd_leave();
    CHECK(gy__c.passes == 2, "hit_raw set: the leave cancelled the frame");
    while (gy__c.passes) { gy__c.passes--; scene(); }
    LOG("held, key and hit_raw: no cancel; moves %d, skipped %d; ", gy__c.moves, gy__c.moves_skipped);
    gy_input_mouse(-100, -100); scene(); scene();
    return 1;
}

/* --- no later code reads the mouse or asks for frames behind the filter's back ------------------ */
static int t_speed_raw_reads(void) {
    static const char *const ok_mouse[] = { "gy_input_mouse", "gy_input_button", "gy__at", "gy__mxr", "gy__myr", "gy__move_matters", "gy__cursor_back", "gy__hits_begin" };
    static const char *const ok_pass[] = { "gy__ask", "gy__input_move", "gy__settle" };
    static const char *const ok_dec[] = { "gy_begin", "gy_frame" };
    char path[MAX_PATH], line[4096], fn[64] = "";
    FILE *f;
    int ln = 0, bad = 0, nm = 0, np = 0, k;
    snprintf(path, sizeof path, "%s\\guicy.h", g_root);
    f = fopen(path, "r");
    CHECK(f != NULL, "can't read %s", path);
    while (fgets(line, sizeof line, f)) {
        char *p;
        ln++;
        if ((line[0] >= 'a' && line[0] <= 'z') || line[0] == 'G') {   /* a definition at column 0: the function we are in */
            char *q = strchr(line, '(');
            if (q && !strchr(line, ';') ? 1 : q && strchr(line, '{') != NULL) {
                char *e = q;
                while (e > line && (e[-1] == '_' || (e[-1] >= 'a' && e[-1] <= 'z') || (e[-1] >= 'A' && e[-1] <= 'Z') || (e[-1] >= '0' && e[-1] <= '9'))) e--;
                k = (int)(q - e); if (k > 63) k = 63;
                memcpy(fn, e, (size_t)k); fn[k] = 0;
            }
        }
        for (p = line; (p = strstr(p, "gy__c.m")); p += 7) {          /* (a) the raw mouse */
            int ok = 0;
            if ((p[7] != 'x' && p[7] != 'y') || p[8] == '_' || (p[8] >= 'a' && p[8] <= 'z')) continue;
            nm++;
            for (k = 0; k < (int)(sizeof ok_mouse / sizeof *ok_mouse); k++) if (!strcmp(fn, ok_mouse[k])) ok = 1;
            if (!ok) { if (bad < 5) LOG("guicy.h:%d (%s) reads the mouse raw; ", ln, fn); bad++; }
        }
        if (strstr(line, "gy__inside(") && strstr(line, "gy__c.mx") && strcmp(fn, "gy__at")) { if (bad < 5) LOG("guicy.h:%d (%s) tests a rect against the mouse outside gy__at; ", ln, fn); bad++; }   /* (b) */
        for (p = line; (p = strstr(p, "gy__c.passes")); p += 12) {    /* (c) frame requests */
            char *q = p + 12;
            int ok = 0;
            while (*q == ' ') q++;
            if (q[0] == '-' && q[1] == '-') { for (k = 0; k < 2; k++) if (!strcmp(fn, ok_dec[k])) ok = 1; }
            else if ((q[0] == '=' && q[1] != '=') || (q[0] == '+' && q[1] == '=') || (q[0] == '+' && q[1] == '+')) { for (k = 0; k < 3; k++) if (!strcmp(fn, ok_pass[k])) ok = 1; }
            else continue;
            np++;
            if (!ok) { if (bad < 5) LOG("guicy.h:%d (%s) writes gy__c.passes; ", ln, fn); bad++; }
        }
    }
    fclose(f);
    LOG("%d raw mouse reads and %d passes writes, all in their allowed functions; ", nm, np);
    CHECK(!bad, "%d lines break the speed rules", bad);
    CHECK(nm > 0 && np > 0, "found no mouse reads or no passes writes: the scan is broken");
    return sd_set_widgets();
}

/* --- a skipped move keeps the resize arrows; a frame off the divider gives the arrow back -------- */
static int sd_cursor_case(void (*ui)(void), int x_on, int y_on, int x_off, int y_off, const char *what) {
    int b0;
    gy_input_mouse(x_on, y_on); ui(); ui();
    CHECK(gy__c.cur_shape == (LPCWSTR)IDC_SIZEWE, "%s: on the divider cur_shape is not the size-WE arrow", what);
    {   int i, m = 0;
        for (i = 0; i < 10; i++) { gy__c.passes = 0; gy__input_move(x_on, y_on + i * 3 + 1); if (gy__c.passes) m++; }
        CHECK(!m && gy__c.cur_shape == (LPCWSTR)IDC_SIZEWE, "%s: %d of 10 moves along the divider ran a frame, or the shape went", what, m);
        gy_input_mouse(x_on, y_on);
    }
    b0 = gy__c.cur_backs;
    gy_input_mouse(x_off, y_off); ui();
    CHECK(gy__c.cur_shape == NULL && gy__c.cur_backs == b0 + 1, "%s: off the divider: shape %p, cur_backs +%d (want NULL, +1)", what, (const void *)gy__c.cur_shape, gy__c.cur_backs - b0);
    ui();
    CHECK(gy__c.cur_backs == b0 + 1, "%s: a second frame off the divider set the arrow again", what);
    gy_input_mouse(x_on, y_on); ui(); ui();
    b0 = gy__c.cur_backs;
    gy_input_mouse(-32768, -32768); ui();
    CHECK(gy__c.cur_backs == b0, "%s: a frame after a leave set the arrow", what);
    return 1;
}
static int t_speed_cursor(void) {
    LRESULT res = 0;
    HWND hw = (HWND)(uintptr_t)0x1230;
    int r;
    if (!sd_set_v1()) return 0;
    gy_scale_set(1); gy_speed(GY_SPEED_ALL);
    if (!sd_cursor_case(v_scene, 311, 300, 600, 500, "gy_split")) return 0;
    gy_input_mouse(311, 300); v_scene(); v_scene();
    r = gy__handle(hw, WM_SETCURSOR, (WPARAM)hw, HTCLIENT, &res);
    CHECK(r == 1 && res == TRUE, "WM_SETCURSOR over GUICy's own window: %d, res %d (want 1, TRUE)", r, (int)res);
    CHECK(!gy__handle(hw, WM_SETCURSOR, (WPARAM)(uintptr_t)0x1240, HTCLIENT, &res), "a child's WM_SETCURSOR was taken");
    CHECK(!gy__handle(hw, WM_SETCURSOR, 0, HTCLIENT, &res), "a WM_SETCURSOR with wp 0 was taken");
    CHECK(!gy__handle(hw, WM_SETCURSOR, (WPARAM)hw, HTCAPTION, &res), "a WM_SETCURSOR over the caption was taken");
    r = gy__handle(NULL, WM_SETCURSOR, 0, HTCLIENT, &res);   /* NULL == NULL: no special path */
    LOG("NULL window, wp 0: %d; ", r);
    gy_input_mouse(600, 500); v_scene(); v_scene();
    CHECK(!gy__handle(hw, WM_SETCURSOR, (WPARAM)hw, HTCLIENT, &res), "over empty space WM_SETCURSOR was taken");
    {   /* the tile divider of the tile_layout scene */
        int n, x = -1, y = -1;
        if (!tiles_open(720, 460)) return 0;
        gy_speed(GY_SPEED_ALL);
        for (n = 0; n < GY__TNODES; n++) if (gy__c.tn[n].used && !gy__c.tn[n].leaf && gy__c.tn[n].arr == GY_ARR_H) {
            gy__tnode *a = &gy__c.tn[gy__c.tn[n].first];
            x = a->r.x + a->r.w + gy__c.rs.split / 2; y = a->r.y + a->r.h / 2; break;
        }
        CHECK(x >= 0, "no side-by-side divider in tile_layout");
        if (!sd_cursor_case(t_scene, x, y, 600, 30, "tile divider")) return 0;
    }
    LOG("gy_split and the tile divider: shape kept over 10 skipped moves, the arrow back once off it, not after a leave; ");
    return sd_set_v1();
}

/* --- the saving, in counts: the demo scene and baseline.py's 600 moves --------------------------- */
static int sd_demo_path(int flags, int leaves, gy_stats *d, int *passes, int *hmed, uint64_t *pic) {
    static int hp[700];
    int i, n = 0;
    gy_stats a, b;
    gy_shutdown();
    if (!sd_set_demo()) return 0;
    sd_ph_reset();
    gy_scale_set(1); gy_speed(flags);
    sd_ui = sd_demo_ui; sd_app = NULL; sd_app_n = 0; sd_leaves = leaves; sd_audit = 0;
    sd_prewarm();
    a = gy_get_stats();
    *passes = 0;
    for (i = 0; i < 600; i++) {
        sd_ev e;
        int f0 = gy__c.frames;
        e.now = 10000 + (unsigned)i * 16; e.kind = SD_MOVE; e.a = 0;
        e.x = (int)(1540 * (0.1 + 0.8 * ((i * 37) % 100) / 100.0)); e.y = (int)(950 * (0.1 + 0.8 * ((i * 53) % 100) / 100.0));
        sd_step(&e);
        *passes += gy__c.frames - f0;
        if (gy__c.frames != f0 && n < 700) hp[n++] = gy__c.nhits[!gy__c.hcur];
    }
    b = gy_get_stats();
    d->frames = b.frames - a.frames; d->moves = b.moves - a.moves; d->moves_skipped = b.moves_skipped - a.moves_skipped;
    d->settles_skipped = b.settles_skipped - a.settles_skipped; d->same_lists = b.same_lists - a.same_lists; d->leaves = b.leaves - a.leaves;
    d->frames_drawn = b.frames_drawn - a.frames_drawn;
    {   int k, j;                              /* the median of the hit tests per frame */
        for (k = 1; k < n; k++) for (j = k; j > 0 && hp[j - 1] > hp[j]; j--) { int t = hp[j]; hp[j] = hp[j - 1]; hp[j - 1] = t; }
        *hmed = n ? hp[n / 2] : 0; }
    *pic = frame_hash();
    return 1;
}
static int t_speed_demo_path(void) {
    int l, ok = 1;
    for (l = 0; l < 2; l++) {
        gy_stats on, off;
        int p_on, p_off, h_on, h_off;
        uint64_t pic_on, pic_off;
        if (!sd_demo_path(0, l, &off, &p_off, &h_off, &pic_off)) return 0;
        if (!sd_demo_path(GY_SPEED_ALL, l, &on, &p_on, &h_on, &pic_on)) return 0;
        LOG("%s: UI passes %d (gy_speed(0): %d), frames drawn %d, moves %d, skipped %d, settles skipped %d, same lists %d, leaves %d, hits per frame median %d, hits_max %d; ",
            l ? "with leaves" : "plain", p_on, p_off, on.frames_drawn, on.moves, on.moves_skipped, on.settles_skipped, on.same_lists, on.leaves, h_on, gy__c.hits_max);
        if (pic_on != pic_off) { LOG("the last picture differs from gy_speed(0); "); ok = 0; }
        if (!l && 2 * p_on > p_off) { LOG("plain: more than half the UI passes of gy_speed(0); "); ok = 0; }
        if (l && p_on > p_off) { LOG("with leaves: more UI passes than gy_speed(0); "); ok = 0; }
    }
    return ok;
}

/* --- the shortcuts change no pixel: five existing paths through the driver, ALL against 0 ---------- */
static uint64_t *oe_h;
static int oe_n, oe_cap;
static unsigned oe_now;
static int oe_mx, oe_my;
static void oe_push(void) {
    if (oe_n == oe_cap) { oe_cap = oe_cap ? oe_cap * 2 : 65536; oe_h = (uint64_t *)realloc(oe_h, sizeof(uint64_t) * (size_t)oe_cap); }
    oe_h[oe_n++] = sd_px_hash();
}
static void oe_do(int kind, int x, int y, int a) { sd_ev e; oe_now += 16; e.now = oe_now; e.kind = kind; e.x = x; e.y = y; e.a = a; sd_step(&e); oe_push(); }
static void oe_move(int x, int y) { oe_mx = x; oe_my = y; oe_do(SD_MOVE, x, y, 0); }
static void oe_button(int b, int down) { oe_do(down ? SD_DOWN : SD_UP, oe_mx, oe_my, b); }
static void oe_click(int x, int y) { oe_move(x, y); oe_button(0, 1); oe_button(0, 0); }
static void oe_key(int mods, int k) {
    if (mods & GY_MOD_CTRL) oe_do(SD_KEY_DOWN, 0, 0, GY_KEY_CTRL);
    if (mods & GY_MOD_ALT) oe_do(SD_KEY_DOWN, 0, 0, GY_KEY_ALT);
    if (mods & GY_MOD_SHIFT) oe_do(SD_KEY_DOWN, 0, 0, GY_KEY_SHIFT);
    oe_do(SD_KEY_DOWN, 0, 0, k); oe_do(SD_KEY_UP, 0, 0, k);
    if (mods & GY_MOD_SHIFT) oe_do(SD_KEY_UP, 0, 0, GY_KEY_SHIFT);
    if (mods & GY_MOD_ALT) oe_do(SD_KEY_UP, 0, 0, GY_KEY_ALT);
    if (mods & GY_MOD_CTRL) oe_do(SD_KEY_UP, 0, 0, GY_KEY_CTRL);
}
static void oe_tk(int a) { int c = gy__c.tkeys[a]; oe_key(c >> 16, c & 0xFFFF); }   /* W2a.0: the binding, not a literal chord */
static void oe_type(const char *s) { while (*s) oe_do(SD_CHAR, 0, 0, (unsigned char)*s++); }
static void oe_app(void) { gy__ask(1); oe_do(SD_NONE, 0, 0, 0); }   /* an app's own change, then its gy_wake */
static void oe_drag(int x0, int y0, int x1, int y1) { oe_move(x0, y0); oe_button(0, 1); oe_move((x0 + x1) / 2, (y0 + y1) / 2); oe_move(x1, y1); oe_button(0, 0); oe_move(-100, -100); }

static void oe_tiles(void) {                   /* run_tiles' path */
    static const int path[][3] = { { -100, -100, 0 }, { -100, -100, 0 }, { 60, 56, 0 }, { 60, 56, 1 }, { 60, 56, 0 },
                                   { 40, 90, 1 }, { 40, 90, 0 }, { 300, 124, 1 }, { 300, 124, 0 }, { -100, -100, 0 } };
    int i;
    for (i = 0; i < 10; i++) { oe_move(path[i][0], path[i][1]); if (path[i][2] != gy__c.down[0]) oe_button(0, path[i][2]); }
}
static void oe_click_check(void) { oe_click(40, 90); oe_move(-100, -100); oe_click(60, 124); oe_click(60, 192); oe_move(-100, -100); }
static void oe_popup_trap(void) {
    oe_click(AT_COMBO); oe_key(0, GY_KEY_ESC);
    oe_click(AT_COMBO); oe_click(600, 500);
    oe_click(AT_COMBO); oe_click(200, 260);
    V.tip = 1; oe_move(AT_BUILD); oe_now += 600; oe_do(SD_NONE, 0, 0, 0); oe_move(600, 500); V.tip = 0;
    oe_move(AT_BUILD); oe_button(1, 1); oe_button(1, 0);
    oe_click(600, 500);
    oe_move(AT_BUILD); oe_button(1, 1); oe_button(1, 0);
    oe_click(160, 346);
    gy_popup_open("mine"); oe_app();
    oe_key(0, GY_KEY_ESC);
    strcpy(V.name, ""); oe_app();
    oe_click(AT_EDIT); oe_type("ok");
    oe_key(0, GY_KEY_ESC); oe_key(0, 'D');
    oe_move(-100, -100);
}
static void oe_tile_keys(void) {
    oe_key(GY_MOD_ALT, GY_KEY_RIGHT); oe_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_LEFT);
    oe_tk(GY__TA_FLIP); oe_key(GY_MOD_ALT, GY_KEY_PLUS); oe_key(0, 'D');
}
static void oe_l1_fuzz(void) {                 /* l1_fuzz's 10,000 events */
    static const int keys[] = { GY_KEY_LEFT, GY_KEY_RIGHT, GY_KEY_UP, GY_KEY_DOWN, GY_KEY_PLUS, GY_KEY_MINUS, 'F', 'W', 'T', 'Z', 'X', 'N' };   /* W2a.0: X and N reach close and next_tab (Alt+Shift) */
    static const char *const lines[] = { "H0.300([Side],[Main|Log])", "V0.500([Log],H0.700([Main],[Side]))", "[Side|Main|Log]", "H0.9([Main],[Log])", "garbage(" };
    static const char *const names[] = { "Side", "Main", "Log" };
    int i;
    l1_rng = 12345;
    for (i = 0; i < QN(10000); i++) {
        unsigned r = l1_rand() % 100;
        if (r < 50) { int m, k; gy_tile_focus(names[l1_rand() % 3]); oe_app(); m = (l1_rand() & 1 ? GY_MOD_SHIFT : 0) | GY_MOD_ALT; k = keys[l1_rand() % 12]; oe_key(m, k); }   /* left to right (gccavx) */
        else if (r < 75) { int x0 = (int)(l1_rand() % 900), y0 = (int)(l1_rand() % 500), x1 = (int)(l1_rand() % 900); oe_drag(x0, y0, x1, (int)(l1_rand() % 500)); }
        else if (r < 82) { gy_tiles_load(lines[l1_rand() % 5]); oe_app(); }
        else if (r < 86) { oe_key(GY_MOD_ALT | GY_MOD_SHIFT, GY_KEY_BACK); }
        else if (r < 94) { int w = 700 + (int)(l1_rand() % 600), h = 400 + (int)(l1_rand() % 300); gy_offscreen(w, h); gy__ask(2); oe_do(SD_NONE, 0, 0, 0); }
        else { gy_tile_open(names[1 + l1_rand() % 2]); oe_app(); }
    }
}
static int sd_set_l1fuzz(void) { return l1_open(GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE); }
static int sd_set_tiles10(void) { s_check_a = 0; s_check_b = 1; s_sel = 1; return open_at(420, 250); }
static int t_speed_off_equal(void) {
    static const struct { const char *name; int (*setup)(void); void (*ui)(void); void (*path)(void); } P[] = {
        { "tiles", sd_set_tiles10, scene, oe_tiles }, { "click_check", sd_set_tiles10, scene, oe_click_check },
        { "v1_popup_trap", sd_set_v1, v_scene, oe_popup_trap }, { "tile_keys", sd_set_tlayout, t_scene, oe_tile_keys },
        { "l1_fuzz", sd_set_l1fuzz, l1_scene, oe_l1_fuzz }, { "w2_keys", sw2_set_bar, w2_ui, oe_w2_keys } };   /* W2: w2_f10's keys */
    static uint64_t *first;
    int k, run, ok = 1;
    for (k = 0; k < (int)(sizeof P / sizeof P[0]); k++) {
        int n0 = 0, bad = -1, i, skipped = 0, settles = 0, same = 0;
        size_t loglen = strlen(g_log);
        for (run = 0; run < 2; run++) {
            gy_stats a;
            gy_shutdown();
            if (!P[k].setup()) return 0;
            sd_ph_reset();
            gy_speed(run == 0 ? GY_SPEED_ALL : 0);
            sd_ui = P[k].ui; sd_app = NULL; sd_app_n = 0; sd_leaves = 0; sd_audit = 0;
            oe_n = 0; oe_now = 20000; oe_mx = oe_my = -100;
            gy_input_time(oe_now);
            a = gy_get_stats();
            P[k].path();
            if (run == 0) {
                gy_stats b = gy_get_stats();
                skipped = b.moves_skipped - a.moves_skipped; settles = b.settles_skipped - a.settles_skipped; same = b.same_lists - a.same_lists;
                n0 = oe_n; first = (uint64_t *)realloc(first, sizeof(uint64_t) * (size_t)(n0 + 1)); memcpy(first, oe_h, sizeof(uint64_t) * (size_t)n0);
            }
        }
        for (i = 0; i < n0 && i < oe_n && bad < 0; i++) if (first[i] != oe_h[i]) bad = i;
        g_log[gy__mini((int)loglen, (int)sizeof g_log - 1)] = 0;
        LOG("%s: %d inputs, %d moves skipped, %d settles skipped, %d same lists%s; ", P[k].name, n0, skipped, settles, same, bad >= 0 || oe_n != n0 ? "" : ", every hash equal");
        if (bad >= 0 || oe_n != n0) { LOG("%s: the frame after input %d differs between GY_SPEED_ALL and 0 (%d / %d inputs); ", P[k].name, bad, n0, oe_n); ok = 0; }
    }
    return ok;
}

/* --- S3: the settle skip never skips a pass that would have changed ------------------------------- */
static int t_speed_settle_audit(void) {
    int ok = sd_audit_all(GY_SPEED_SAME | GY_SPEED_SETTLE, 0, 1, SD_QN(2000));   /* moves not filtered: every move frame settles */
    if (!sd_set_widgets()) return 0;
    return ok;
}

/* apps that read hover still settle right: a hint at the top set from gy_hovered() by widgets below */
static const char *ha_hint = "";
static int ha_cnt, ha_pending;
static gy_rect ha_r[6];
static void ha_scene(void) {
    static const char *const names[6] = { "One", "Two", "Three", "Four", "Five", "Six" };
    static const float three[3] = { 110, 110, -1 };
    const char *h = "";
    int i;
    gy_begin();
    gy_text("Hint: %s", ha_hint);
    gy_text("Count: %d", ha_cnt);
    for (i = 0; i < 6; i++) {
        if (i % 3 == 0) gy_row(3, three);
        gy_button(names[i]);
        ha_r[i] = gy_last_rect();
        if (gy_hovered()) h = names[i];
    }
    ha_hint = h;                               /* drawn above, so it shows on the second pass */
    if (ha_pending) { ha_cnt++; ha_pending = 0; gy_again(); }   /* the app's own change, mid-frame */
    gy_end();
}
static int ha_run(int flags, int with_again, uint64_t *hs, int *n, int *skipped_on_change) {
    int i, k;
    gy_shutdown();
    ha_hint = ""; ha_cnt = 0; ha_pending = 0;
    if (!open_at(420, 250)) return 0;
    gy_speed(flags);
    sd_ui = ha_scene; sd_app = NULL; sd_app_n = 0; sd_leaves = 0; sd_audit = 0;
    gy_input_mouse(-100, -100); ha_scene(); ha_scene();
    *n = 0; *skipped_on_change = 0;
    for (k = 0; k < 4; k++)
        for (i = 0; i < 6; i++) {
            sd_ev e;
            int s0 = gy__c.settles_skipped;
            e.now = 20000 + (unsigned)(*n) * 30; e.kind = SD_MOVE; e.x = (int)(ha_r[i].x + ha_r[i].w / 2) + k; e.y = (int)(ha_r[i].y + ha_r[i].h / 2); e.a = 0;   /* into each button in turn */
            if (with_again && (i & 1)) ha_pending = 1;
            sd_step(&e);
            if (gy__c.settles_skipped != s0) (*skipped_on_change)++;
            hs[(*n)++] = frame_hash();
        }
    return 1;
}
static int t_speed_hover_app(void) {
    uint64_t on[64], off[64];
    int n_on, n_off, sk, sk_off, i, a, ok = 1;
    for (a = 0; a < 2; a++) {
        if (!ha_run(0, a, off, &n_off, &sk_off)) return 0;
        if (!ha_run(GY_SPEED_ALL, a, on, &n_on, &sk)) return 0;
        for (i = 0; i < n_on; i++) if (on[i] != off[i]) { LOG("%s: step %d differs from gy_speed(0); ", a ? "gy_again" : "hint", i); ok = 0; break; }
        LOG("%s: %d area changes, %d settles skipped on them; ", a ? "counter + gy_again" : "hint from gy_hovered", n_on, sk);
        if (sk) { LOG("a settle was skipped on an area change; "); ok = 0; }
    }
    return ok;
}

/* the carry compare sees the fields the reviews found */
static int cf_same(void) { return gy__carry_same(); }
static void cf_start(void) {                   /* a frame's start, by hand: carry0, the tile copy, no snapshots */
    gy__carry_take(&gy__c.carry0, 0);
    gy__c.carry_ntl = gy__c.ntl;
    memcpy(gy__c.carry_tn, gy__c.tn, sizeof gy__c.tn);
    memcpy(gy__c.carry_tl, gy__c.tl, sizeof gy__c.tl);
    gy__c.nst_before = 0;
}
static int t_speed_carry_fields(void) {
    size_t sum;
    int bad = 0, v;
    gy__ir r0;
    gy__tile t0;
    /* no hole inside, and no field forgotten: sizeof against the written-out member sizes */
    sum = 5 * sizeof(uint64_t) + 7 * sizeof(uint32_t) + 7 * sizeof(int) + 10 * sizeof(int) + 6 * sizeof(int) + 2 * sizeof(unsigned) + 4 * sizeof(float)
        + sizeof(gy__ir) + GY__BLOCKS * sizeof(gy__ir) + GY__BLOCKS + 128 + 16;   /* T5: lock_msg 128 in both builds */   /* P1: 8 block rects (W5 core: GY__BLOCKS, and their owners); G2: tmore_leaf, tmore_from, tmore_sel, more_nkeys, tleaf_stale, tversion; more_keys[16] */
    /* W4: + pk_sig (the 4th 8-byte field) */
    /* W2: + menu_sig (the 5th 8-byte field) */
    sum += 7 * sizeof(int) + sizeof(unsigned) + 2 * sizeof(gy__ir);   /* T1: td_on, td_keys, td_target, td_zone, td_verdict, td_ctrl, td_open; tgen; td_prev, td_prev2 (td_tile took tdrag's slot) */
    sum += sizeof(unsigned) + sizeof(int);    /* T2: lay_mask, ncrules */
    sum += 4 * sizeof(int) + 2 * sizeof(float);   /* T5: topt, ffm_last, cmore_sel, cstrip_was; gap_in, gap_out */
#ifndef GUICY_NO_OVERLAY
    sum += sizeof(uint64_t) + 12 * sizeof(int);   /* W5 core: the overlay hash; ofocus .. ocycle, ospare[2] */
    sum += 6 * sizeof(int);                    /* T4: tfocus_tree, ah_sides, ah_shown, ah_cycle, sc_cycle, ntile_ovl */
#endif
#ifdef GUICY_TILING_FULL
    sum += 6 * sizeof(int) + sizeof(gy__ir);   /* full: user_lock_ok, uring_n, udrop, umenu, umact, uspare; umenu_r (T5: lock_msg is 128 in both) */
    sum += 4 * sizeof(int) + sizeof(gy__ir);   /* T1 full: presel_leaf, presel_side, rdrag_c, dmenu; presel_r */
    sum += 5 * sizeof(int) + sizeof(float);    /* T3: ws, nws, proot, pside, wspare; pshare */
#endif
    CHECK(sizeof(gy__carry) == sum, "gy__carry is %d bytes, its members %d: a hole or a field not in this sum (add it here and to gy__carry_take)", (int)sizeof(gy__carry), (int)sum);
    sum = 9 * sizeof(int) + sizeof(float) + 3 * sizeof(int) + GY__TABS * sizeof(int) + 2 * sizeof(gy__ir);   /* G2's node */
    sum += sizeof(unsigned short) + 4;        /* T2: mpm; nmaster, mirror, manual, fb */
    sum += 2 + 4;                              /* T5: slot, reg (T2's tspare[2]); emp, tspare[3] */
    CHECK(sizeof(gy__tnode) == sum, "gy__tnode is %d bytes, its members %d", (int)sizeof(gy__tnode), (int)sum);
    sum = sizeof(uint32_t) + (GY__NAME_MAX + 1) + 4 * sizeof(int) + 2 * sizeof(int) + 2 * sizeof(float) + 40 + 4;   /* G2: the whole name, nshow + spare[3] */
    sum += 2 * sizeof(int);                    /* T4: place, ah_side */
    sum += 3 * sizeof(unsigned) + sizeof(int) + 2 * (GY__IDENT + 1);   /* T5: att, ucl_order, noroom, noroom_f; rslot, rreg */
#ifdef GUICY_TILING_FULL
    sum += sizeof(int) + 2 * sizeof(float);   /* full: ulock, uw, uh */
#endif
    CHECK(sizeof(gy__tile) == sum, "gy__tile is %d bytes, its members %d", (int)sizeof(gy__tile), (int)sum);
    {   gy__carry a, b;                        /* padding bytes never count */
        if (!tiles_open(720, 460)) return 0;
        memset(&a, 0xAA, sizeof a);
        gy__carry_take(&a, 1); gy__carry_take(&b, 1);
        CHECK(!memcmp(&a, &b, sizeof a), "a carry taken over 0xAA bytes differs from a clean one");
    }
    cf_start();
    CHECK(cf_same(), "an unchanged state compares as changed");
#define CF(what, change, undo) do { change; if (cf_same()) { LOG("changing only %s gave \"same\"; ", what); bad++; } undo; if (!cf_same()) { LOG("undoing %s did not give \"same\"; ", what); bad++; } } while (0)
    v = gy__c.troot; CF("troot", gy__c.troot = v + 1, gy__c.troot = v);
    v = gy__c.tloaded; CF("tloaded", gy__c.tloaded = !v, gy__c.tloaded = v);
    v = (int)gy__c.last_id; CF("last_id", gy__c.last_id = (uint32_t)v + 1, gy__c.last_id = (uint32_t)v);
    r0 = gy__c.last; CF("last", gy__c.last.w++, gy__c.last = r0);
    v = gy__c.td.tile; CF("td.tile", gy__c.td.tile = v + 1, gy__c.td.tile = v);   /* T1: the drag the chrome draws */
    v = gy__c.td.zone; CF("td.zone", gy__c.td.zone = v + 1, gy__c.td.zone = v);
    v = gy__c.td.open; CF("td.open", gy__c.td.open = v ^ 4, gy__c.td.open = v);
    v = (int)gy__c.tgen; CF("tgen", gy__c.tgen = (unsigned)v + 1, gy__c.tgen = (unsigned)v);
    v = (int)gy__c.lay_mask; CF("lay_mask", gy__c.lay_mask = (unsigned)v ^ 2, gy__c.lay_mask = (unsigned)v);   /* T2 */
    v = gy__c.topt; CF("topt", gy__c.topt = v ^ 2, gy__c.topt = v);   /* T5 */
    v = gy__c.ffm_last; CF("ffm_last", gy__c.ffm_last = v + 1, gy__c.ffm_last = v);
    v = gy__c.cmore_sel; CF("cmore_sel", gy__c.cmore_sel = v + 1, gy__c.cmore_sel = v);
    {   float gk = gy__c.gap_in; CF("gap_in", gy__c.gap_in = gk + 1, gy__c.gap_in = gk); }
    v = gy__c.tn[0].slot; CF("a node's slot", gy__c.tn[0].slot = (unsigned char)(v + 1), gy__c.tn[0].slot = (unsigned char)v);
    v = gy__c.tn[0].mpm; CF("a node's mpm", gy__c.tn[0].mpm = (unsigned short)(v + 50), gy__c.tn[0].mpm = (unsigned short)v);
    r0 = gy__c.td.prev; CF("td.prev", gy__c.td.prev.w++, gy__c.td.prev = r0);
    t0 = gy__c.tl[0];
    CF("a tile's name", gy__c.tl[0].name[3] ^= 1, gy__c.tl[0] = t0);
    CF("a tile's tab_of", gy__c.tl[0].tab_of[0] = 'x', gy__c.tl[0] = t0);
    CF("a tile's lock", gy__c.tl[0].lock ^= GY_LOCK_MOVE, gy__c.tl[0] = t0);
    CF("a tile's rw", gy__c.tl[0].rw += 1, gy__c.tl[0] = t0);
    CF("a tile's att", gy__c.tl[0].att += 1, gy__c.tl[0] = t0);   /* T5 */
#ifdef GUICY_TILING_FULL
    CF("a tile's user lock", gy__c.tl[0].ulock ^= GY_LOCK_MOVE, gy__c.tl[0] = t0);
    CF("a tile's uw", gy__c.tl[0].uw += 1, gy__c.tl[0] = t0);
    v = gy__c.user_lock_ok; CF("user_lock_ok", gy__c.user_lock_ok = !v, gy__c.user_lock_ok = v);
    v = gy__c.uring_n; CF("uring_n", gy__c.uring_n = v + 1, gy__c.uring_n = v);
    v = gy__c.udrop; CF("udrop", gy__c.udrop = !v, gy__c.udrop = v);
    v = gy__c.umenu; CF("umenu", gy__c.umenu = v + 1, gy__c.umenu = v);
    v = gy__c.umact; CF("umact", gy__c.umact = v + 1, gy__c.umact = v);
    r0 = gy__c.umenu_r; CF("umenu_r", gy__c.umenu_r.w++, gy__c.umenu_r = r0);
    v = gy__c.presel_leaf; CF("presel_leaf", gy__c.presel_leaf = v + 1, gy__c.presel_leaf = v);
    r0 = gy__c.presel_r; CF("presel_r", gy__c.presel_r.w++, gy__c.presel_r = r0);
    v = gy__c.dmenu; CF("dmenu", gy__c.dmenu = v + 1, gy__c.dmenu = v);
    v = gy__c.ws; CF("ws", gy__c.ws = v + 1, gy__c.ws = v);   /* T3: the band and the shown workspace */
    v = gy__c.nws; CF("nws", gy__c.nws = v + 1, gy__c.nws = v);
    v = gy__c.proot; CF("proot", gy__c.proot = v + 1, gy__c.proot = v);
    v = gy__c.pside; CF("pside", gy__c.pside = v + 1, gy__c.pside = v);
    {   float ps = gy__c.pshare; CF("pshare", gy__c.pshare = ps + 0.05f, gy__c.pshare = ps); }
#endif
    {   gy__mbar mb0 = gy__c.mb;               /* W2: each hashed group of menu_sig */
        gy__mlev ml0[GY__MENU_DEPTH];
        memcpy(ml0, gy__c.mlev, sizeof ml0);
        CF("mb.mode", gy__c.mb.mode = 1, gy__c.mb = mb0);
        CF("mb.hot", gy__c.mb.hot += 3, gy__c.mb = mb0);
        CF("mb.off", gy__c.mb.off ^= 4, gy__c.mb = mb0);
        CF("mb.ctx", gy__c.mb.ctx ^= 1, gy__c.mb = mb0);
        CF("mb.keys", gy__c.mb.keys[2] = GY_KEYCODE(GY_MOD_ALT, 'Q'), gy__c.mb = mb0);
        CF("mb.tlet", gy__c.mb.tlet[5] = 'Q', gy__c.mb = mb0);
        CF("mb.thot", gy__c.mb.thot += 7, gy__c.mb = mb0);
        CF("mb.nq", gy__c.mb.nq += 1, gy__c.mb = mb0);
        CF("mb.drawn", (gy__c.mb.drawn ^= 1, gy__c.mb.drawn_prev ^= 1), gy__c.mb = mb0);
        CF("mlev[0].sel", gy__c.mlev[0].sel += 2, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[1].child", gy__c.mlev[1].child += 9, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[2].fid", gy__c.mlev[2].fid += 9, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[0].hot_id", gy__c.mlev[0].hot_id += 9, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[3].want_t", gy__c.mlev[3].want_t += 9, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[5].want_first", gy__c.mlev[5].want_first ^= 1, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[0].key_w", gy__c.mlev[0].key_w += 9, memcpy(gy__c.mlev, ml0, sizeof ml0));
        CF("mlev[1].can", gy__c.mlev[1].can ^= 8, memcpy(gy__c.mlev, ml0, sizeof ml0));
    }
#ifndef GUICY_NO_OVERLAY
    v = gy__c.ofocus; CF("ofocus", gy__c.ofocus = v + 1, gy__c.ofocus = v);
    v = gy__c.kgate; CF("kgate", gy__c.kgate = v + 1, gy__c.kgate = v);
    v = gy__c.odrag; CF("odrag", gy__c.odrag = v + 1, gy__c.odrag = v);
    {   gy__ovl keep = gy__c.ovl[0];          /* a slot's rect changes it; its seen alone does not */
        gy__c.ovl[0].kind = GY__O_WIN; gy__c.ovl[0].x = 10;
        cf_start();
        CF("ovl[0].x", gy__c.ovl[0].x += 1, gy__c.ovl[0].x -= 1);
        gy__c.ovl[0].seen += 5;
        if (!cf_same()) { LOG("changing only ovl[0].seen gave \"changed\"; "); bad++; }
        gy__c.ovl[0] = keep;
        cf_start();
    }
#endif
    CF("a tile's seen from -1 to a frame", (gy__c.carry_tl[0].seen = -1, gy__c.tl[0].seen = 7), (gy__c.carry_tl[0].seen = t0.seen, gy__c.tl[0] = t0));
    gy__c.carry_tl[0].seen = 5; gy__c.tl[0].seen = 6;
    if (!cf_same()) { LOG("a tile's seen from frame 5 to 6 gave \"changed\"; "); bad++; }
    gy__c.carry_tl[0] = t0; gy__c.tl[0] = t0;
    {   int n = gy__c.ntl;                     /* a tile added past the old count */
        gy__tile keep = gy__c.tl[n];
        gy__c.carry_tl[n] = gy__c.tl[n];
        gy__c.tl[n].id = 0x1234; gy__c.tl[n].seen = 3; gy__c.ntl = n + 1;
        if (cf_same()) { LOG("a tile added past the old count gave \"same\"; "); bad++; }
        gy__c.ntl = n; gy__c.tl[n] = keep;
        if (!cf_same()) { LOG("undoing the added tile did not give \"same\"; "); bad++; }
    }
    {   int slot = 5;                          /* an evicted state slot: its snapshot holds the old id */
        gy__st keep = gy__c.states[slot];
        gy__c.st_before[0] = keep; gy__c.st_slot[0] = slot; gy__c.nst_before = 1;
        gy__c.states[slot].id = keep.id + 77; gy__c.states[slot].f0 = 0;
        if (cf_same()) { LOG("an evicted state slot gave \"same\"; "); bad++; }
        gy__c.states[slot] = keep; gy__c.nst_before = 0;
    }
#undef CF
    {   /* 300 new state slots in one move frame: the count stops one past the end, nothing written past it */
        int i;
        gy__c.st_canary = 0x5AFE5AFEu;
        gy__c.only_moves = 1;
        gy_begin();
        for (i = 0; i < 300; i++) gy__state(0xC0DE0000u + (uint32_t)i);
        CHECK(gy__c.nst_before == GY__ST_SNAP + 1, "nst_before is %d after 300 slots, want %d", gy__c.nst_before, GY__ST_SNAP + 1);
        CHECK(gy__c.st_canary == 0x5AFE5AFEu, "something was written past st_before[]");
        CHECK(!gy__carry_same(), "an overflowed snapshot list gave \"same\"");
        gy__c.passes = 0;
        gy_end();
    }
    LOG("sizes: carry %d, tnode %d, tile %d bytes, no holes; troot, tloaded, last_id, last, tile name/tab_of/lock/rw, seen -1 -> n, an added tile, an evicted slot: changed; seen n -> n+1: same; 300 slots: overflow; ",
        (int)sizeof(gy__carry), (int)sizeof(gy__tnode), (int)sizeof(gy__tile));
    CHECK(!bad, "%d carry checks failed", bad);
    return tiles_open(720, 460);
}

/* --- X-ray (gy_debug_xray): off by default; on, the tiles a frame redrew are washed, the fade runs without a
   frame, and once it has faded the picture is the plain one again and nothing more is scheduled -------------- */
#ifdef GY__XRAY
#define XR_W 420
#define XR_H 250
static long long xr_dist(const uint32_t *p, const uint32_t *q) {   /* the summed colour difference of two frames */
    long long s = 0;
    int i, k;
    for (i = 0; i < XR_W * XR_H; i++)
        for (k = 0; k < 24; k += 8) { int d = (int)(p[i] >> k & 255u) - (int)(q[i] >> k & 255u); s += d < 0 ? -d : d; }
    return s;
}
static void xr_click(void) {                  /* a click on "Pixel look" (3 frames), and one frame to settle */
    gy_input_mouse(40, 90); scene();
    gy_input_button(0, 1); scene();
    gy_input_button(0, 0); scene();
    scene();
}
#endif
static int t_speed_xray(void) {
#ifndef GY__XRAY
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!open_at(420, 250)) return 0;
    scene();
    gy_debug_xray(GY_XRAY_ALL);                /* refused (GUICY_GPU: gy_last_error says so) or nothing (GUICY_NO_XRAY) */
    LOG("X-ray is not built in here (GUICY_GPU or GUICY_NO_XRAY): gy_debug_xray_get %d; ", gy_debug_xray_get());
    CHECK(gy_debug_xray_get() == 0, "gy_debug_xray_get is not 0 where X-ray is not built in");
    return 1;
#else
    static uint32_t plain[XR_W * XR_H], before[XR_W * XR_H];
    gy_stats pa, b;
    int passes0, anim0, i, t, tx, nt, lit = 0, diff = 0, outside = 0, in_hud = 0;
    long long d0, d1;
    gy__ir hb;
    /* the plain run: X-ray never switched on */
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!open_at(XR_W, XR_H)) return 0;
    CHECK(gy_debug_xray_get() == 0, "X-ray is on by default (%d)", gy_debug_xray_get());
    gy_input_mouse(-100, -100); scene(); scene();
    xr_click();
    CHECK(s_check_a == 1, "the plain run's click did not turn the check on");
    memcpy(plain, gy_pixels(), sizeof plain);
    pa = gy_get_stats(); passes0 = gy__c.passes; anim0 = gy__c.anim_on;
    gy_shutdown();
    /* the same frames with the wash on from before the click */
    s_check_a = 0; s_check_b = 1; s_sel = 1;
    if (!open_at(XR_W, XR_H)) return 0;
    gy_input_mouse(-100, -100); scene(); scene();
    memcpy(before, gy_pixels(), sizeof before);
    gy_debug_xray(GY_XRAY_TILES);
    CHECK(gy_debug_xray_get() == GY_XRAY_TILES, "gy_debug_xray_get %d after gy_debug_xray(GY_XRAY_TILES)", gy_debug_xray_get());
    CHECK(!memcmp(before, gy_pixels(), sizeof before) && !gy__c.xr.timer, "switching the wash on with nothing redrawn changed the picture or set a timer");
    xr_click();
    CHECK(s_check_a == 1, "the X-ray run's click did not turn the check on");
    b = gy_get_stats();
    CHECK(b.frames == pa.frames && b.frames_drawn == pa.frames_drawn && b.dirty_tiles == pa.dirty_tiles && b.presents == pa.presents,
          "the stats differ from the plain run: frames %d/%d, drawn %d/%d, dirty %d/%d, presents %d/%d",
          b.frames, pa.frames, b.frames_drawn, pa.frames_drawn, b.dirty_tiles, pa.dirty_tiles, b.presents, pa.presents);
    tx = gy__c.tiles_x; nt = tx * gy__c.tiles_y;
    for (t = 0; t < nt; t++) lit += gy__c.xr.lit[t];
    for (i = 0; i < XR_W * XR_H; i++)
        if (gy_pixels()[i] != plain[i]) { diff++; if (!gy__c.xr.lit[(i / XR_W / 64) * tx + (i % XR_W) / 64]) outside++; }
    d0 = xr_dist(gy_pixels(), plain);
    LOG("lit tiles %d of %d, washed pixels %d; ", lit, nt, diff);
    CHECK(lit > 0 && lit < nt && diff > 0, "after the click: %d tiles lit, %d pixels washed", lit, diff);
    CHECK(outside == 0, "%d pixels changed outside the lit tiles", outside);
    CHECK(gy__c.xr.timer, "a wash fades, but no fade step is scheduled");
    /* half way: weaker, still scheduled, and no frame ran */
    tick(250); gy__xr_step();
    d1 = xr_dist(gy_pixels(), plain);
    LOG("colour distance from the plain frame: %lld at 0 ms, %lld at 250 ms; ", d0, d1);
    CHECK(d1 > 0 && d1 < d0 && gy__c.xr.timer, "at 250 ms: distance %lld (was %lld), timer %d", d1, d0, gy__c.xr.timer);
    CHECK(gy_get_stats().frames == b.frames && gy_get_stats().presents == b.presents, "a fade step ran a frame or presented off screen");
    /* faded: the plain picture, nothing scheduled, nothing asked for */
    tick(300); gy__xr_step();
    CHECK(!memcmp(plain, gy_pixels(), sizeof plain), "after the fade the picture differs from the plain run's");
    CHECK(!gy__c.xr.timer && !gy__c.xr.nshown, "after the fade: timer %d, tiles under the overlay %d", gy__c.xr.timer, gy__c.xr.nshown);
    CHECK(gy__c.passes == passes0 && gy__c.anim_on == anim0, "X-ray asked for frames: passes %d (plain %d), animation %d (plain %d)", gy__c.passes, passes0, gy__c.anim_on, anim0);
    tick(1000); gy__xr_step();
    CHECK(!memcmp(plain, gy_pixels(), sizeof plain) && !gy__c.xr.timer && gy_get_stats().frames == b.frames, "a late step changed something");
    /* the HUD: only its own corner changes; idle it schedules nothing; after a frame, one wake to say "asleep" */
    gy_debug_xray(GY_XRAY_ALL);
    CHECK(gy__xr_hud_box(&hb), "the HUD does not fit %d x %d", XR_W, XR_H);
    diff = outside = 0;
    for (i = 0; i < XR_W * XR_H; i++) {
        int x = i % XR_W, y = i / XR_W, in = x >= hb.x && x < hb.x + hb.w && y >= hb.y && y < hb.y + hb.h;
        if (gy_pixels()[i] != plain[i]) { if (in) in_hud++; else outside++; }
    }
    CHECK(in_hud > 0 && outside == 0, "the HUD changed %d pixels in its box and %d outside it", in_hud, outside);
    CHECK(!gy__c.xr.timer, "the HUD, switched on while idle, scheduled a step");
    scene();                                   /* an unchanged frame: "awake", one step to come */
    CHECK(gy__c.xr.timer && gy_get_stats().dirty_tiles == 0, "after an unchanged frame with the HUD: timer %d, dirty %d (want 1, 0)", gy__c.xr.timer, gy_get_stats().dirty_tiles);
    tick(600); gy__xr_step();
    CHECK(!gy__c.xr.timer, "the HUD still schedules steps after it said asleep");
    for (i = 0, outside = 0; i < XR_W * XR_H; i++) {
        int x = i % XR_W, y = i / XR_W, in = x >= hb.x && x < hb.x + hb.w && y >= hb.y && y < hb.y + hb.h;
        if (!in && gy_pixels()[i] != plain[i]) outside++;
    }
    CHECK(outside == 0, "with the HUD %d pixels outside its box differ from the plain run", outside);
    /* off: the plain picture at once (the last frame is the same for every ISA) */
    gy_debug_xray(0);
    CHECK(gy_debug_xray_get() == 0 && !gy__c.xr.timer && !memcmp(plain, gy_pixels(), sizeof plain), "switched off, the picture is not the plain one");
    return 1;
#endif
}

/* --- windowed ------------------------------------------------------------------------------------ */

/* pump the queue empty and run every frame it asks for (the gy_frame loop of an app) */
static void w_pump_frames(void (*body)(void)) {
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    while (gy_wants_frame()) { gy_frame(); body(); gy_end(); }
}

/* S0, the leave question: does a WM_MOUSELEAVE follow every posted move on gytest's hidden desktop?
   100 posted moves to a gy_open window, each pumped with its frames; leaves / moves is logged */
static int t_w_speed_leaves(void) {
    int i, l0, l1;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_speed_leaves", .w = 420, .h = 200 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    w_chk = 0;
    w_pump_frames(w_body);
    l0 = gy_get_stats().leaves;
    for (i = 0; i < 100; i++) {
        int x = 20 + (i * 37) % 380, y = 20 + (i * 53) % 160;
        PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        w_pump_frames(w_body);
    }
    l1 = gy_get_stats().leaves;
    LOG("100 posted moves: %d leaves (%.2f per move); ", l1 - l0, (double)(l1 - l0) / 100.0);
    return 1;
}

/* a watchdog: after ms it posts gy_wake (or WM_QUIT), and the test fails if it fired */
typedef struct { HANDLE stop; DWORD ms; volatile LONG fired; int quit; HWND hw; } sdw_dog;
static DWORD WINAPI sdw_dog_main(void *p) {
    sdw_dog *d = (sdw_dog *)p;
    if (WaitForSingleObject(d->stop, d->ms) == WAIT_TIMEOUT) {
        InterlockedExchange(&d->fired, 1);
        if (d->quit) PostMessageW(d->hw, WM_QUIT, 0, 0); else gy_wake();
    }
    return 0;
}
static HANDLE sdw_dog_start(sdw_dog *d, DWORD ms, int quit) {
    d->stop = CreateEventW(NULL, TRUE, FALSE, NULL); d->ms = ms; d->fired = 0; d->quit = quit; d->hw = gy__c.hwnd;
    return CreateThread(NULL, 0, sdw_dog_main, d, 0, NULL);
}
static int sdw_dog_stop(sdw_dog *d, HANDLE th) { SetEvent(d->stop); WaitForSingleObject(th, INFINITE); CloseHandle(th); CloseHandle(d->stop); return (int)d->fired; }

/* the real window path with the shortcuts on: the same picture as off screen, fewer frames */
static int t_w_speed_open(void) {
    uint64_t ih0, ph0, ih, ph;
    sdw_dog dog;
    HANDLE th;
    int i, f0, d0;
    if (!w_offscreen(&ih0, &ph0)) return 0;
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_speed_open", .w = 420, .h = 200 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa); gy_speed(GY_SPEED_ALL);
    w_chk = 0;
    th = sdw_dog_start(&dog, 5000, 0);
    w_pump_frames(w_body);
    f0 = gy_get_stats().frames; d0 = gy_get_stats().frames_drawn;
    for (i = 0; i < W_STEPS; i++) {
        PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(w_path[i][0], w_path[i][1]));
        if (w_path[i][2] && !gy__c.down[0]) PostMessageW(gy__c.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(w_path[i][0], w_path[i][1]));
        if (!w_path[i][2] && gy__c.down[0]) PostMessageW(gy__c.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(w_path[i][0], w_path[i][1]));
        w_pump_frames(w_body);
    }
    CHECK(!sdw_dog_stop(&dog, th), "the 5 s watchdog fired: a frame loop slept with work to do");
    ih = inst_hash(); ph = frame_hash();
    LOG("gy_open with the shortcuts: %d frames (%d drew) for %d steps, %d moves, %d skipped, %d leaves, inst %s, px %s; ", gy_get_stats().frames - f0,
        gy_get_stats().frames_drawn - d0, W_STEPS, gy__c.moves, gy__c.moves_skipped, gy__c.leaves, ih == ih0 ? "same" : "differ", ph == ph0 ? "same" : "differ");
    CHECK(ih == ih0 && ph == ph0, "the frames differ from off screen");
    CHECK(gy_get_stats().frames - f0 < 2 * W_STEPS, "no saving: %d frames for %d steps", gy_get_stats().frames - f0, W_STEPS);
    return 1;
}

/* --- the split scene for the cursor checks (a gy_split with a free divider) ---------------------- */
static float sdw_pos;
static void sdw_split_body(void) { gy_split("cur", GY_H, &sdw_pos, 200); gy_text("left"); gy_button("A"); gy_pane(); gy_text("right"); gy_split_end(); }
static void sdw_split_frame(void) { gy_begin(); sdw_split_body(); gy_end(); }
static int sdw_attached;                       /* the frames run by the app's own loop (gy_attach) */
static void sdw_frames(void) {
    MSG m;
    while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (sdw_attached) { while (gy_wants_frame()) sdw_split_frame(); }
    else while (gy_wants_frame()) { gy_frame(); sdw_split_body(); gy_end(); }
}
/* the cursor-check rule (plans/speed.md 4.3): no leave may come between the move and its frame */
static int sdw_checked_move(int x, int y, int send, int *l_before, int *l_after) {
    sdw_frames();
    gy__c.tracking = 1;
    *l_before = gy_get_stats().leaves;
    if (send) SendMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); else PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    sdw_frames();
    *l_after = gy_get_stats().leaves;
    LOG("move to %d,%d: leaves %d -> %d; ", x, y, *l_before, *l_after);
    return *l_before == *l_after;
}
static int sdw_div_x(void) { return 8 + (int)sdw_pos + gy__c.rs.split / 2; }   /* pad + the first pane + half the grip */

static LRESULT CALLBACK sdw_app_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (gy_event(h, m, (uintptr_t)w, (intptr_t)l)) return 0;
    return DefWindowProcW(h, m, w, l);
}
static HWND sdw_app_window(int cw, int ch) {
    WNDCLASSW wc;
    RECT r = { 0, 0, cw, ch };
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = sdw_app_proc; wc.hInstance = GetModuleHandleW(NULL); wc.lpszClassName = L"gytest_app_arrow";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    RegisterClassW(&wc);
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    return CreateWindowExW(0, L"gytest_app_arrow", L"gytest app", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, r.right - r.left, r.bottom - r.top, NULL, NULL, GetModuleHandleW(NULL), NULL);
}
static LRESULT CALLBACK sdw_child_proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }

/* gy_event filters the same way, and answers WM_SETCURSOR through an app's procedure */
static int t_w_speed_attach(void) {
    uint64_t ih0, ph0, ih, ph;
    HWND h, child;
    WNDCLASSW wc;
    int i, run, lb, la, frames_off = 0, inputs_off = 0;
    HCURSOR we = LoadCursorW(NULL, (LPCWSTR)IDC_SIZEWE), arrow = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), ibeam = LoadCursorW(NULL, (LPCWSTR)IDC_IBEAM);
    if (!w_offscreen(&ih0, &ph0)) return 0;
    for (run = 0; run < 2; run++) {            /* 0: the shortcuts on; 1: gy_speed(0), exactly 2 frames per input */
        int f0;
        if (!open_at(1, 1)) return 0;
        gy_shutdown();
        h = sdw_app_window(420, 200);
        CHECK(h != NULL, "no app window");
        gy_scale_set(1);
        if (!gy_attach(h)) { LOG("gy_attach: %s; ", gy_last_error()); DestroyWindow(h); return 0; }
        gy_isa_set(g_isa); gy_speed(run ? 0 : GY_SPEED_ALL);
        w_chk = 0;
        while (gy_wants_frame()) { gy_begin(); w_body(); gy_end(); }
        f0 = gy__c.frames;
        for (i = 0; i < W_STEPS; i++) {
            int k, l0 = gy__c.leaves;
            MSG m;
            for (k = 0; k < 3; k++) {          /* each message on its own, then its frames */
                if (k == 0) SendMessageW(h, WM_MOUSEMOVE, 0, MAKELPARAM(w_path[i][0], w_path[i][1]));
                else if (k == 1) { if (!(w_path[i][2] && !gy__c.down[0])) continue; SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(w_path[i][0], w_path[i][1])); }
                else { if (!(!w_path[i][2] && gy__c.down[0])) continue; SendMessageW(h, WM_LBUTTONUP, 0, MAKELPARAM(w_path[i][0], w_path[i][1])); }
                inputs_off += run;
                while (gy_wants_frame()) { gy_begin(); w_body(); gy_end(); }
                while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {   /* a leave Windows posted: its own frames */
                    TranslateMessage(&m); DispatchMessageW(&m);
                    while (gy_wants_frame()) { gy_begin(); w_body(); gy_end(); }
                }
            }
            inputs_off += run * (gy__c.leaves - l0);
        }
        ih = inst_hash(); ph = frame_hash();
        if (run) frames_off = gy__c.frames - f0;
        LOG("attached, %s: %d frames, moves %d, skipped %d, leaves %d, inst %s, px %s; ", run ? "gy_speed(0)" : "shortcuts on", gy__c.frames - f0, gy__c.moves, gy__c.moves_skipped,
            gy__c.leaves, ih == ih0 ? "same" : "differ", ph == ph0 ? "same" : "differ");
        if (ih != ih0 || ph != ph0) { DestroyWindow(h); LOG("differs from off screen; "); return 0; }
        gy_shutdown(); DestroyWindow(h);
    }
    CHECK(frames_off == 2 * inputs_off, "gy_speed(0): %d frames for %d inputs, not 2 each", frames_off, inputs_off);
    /* the split scene in the attached window, under the cursor-check rule */
    h = sdw_app_window(420, 200);
    CHECK(h != NULL, "no app window");
    gy_scale_set(1);
    if (!gy_attach(h)) { DestroyWindow(h); return 0; }
    gy_isa_set(g_isa);
    sdw_pos = 200; sdw_attached = 1;
    sdw_frames();
    if (!sdw_checked_move(sdw_div_x(), 100, 1, &lb, &la)) { LOG("a leave came between the move and its frame; "); DestroyWindow(h); return 0; }
    CHECK(gy__c.cur_shape == (LPCWSTR)IDC_SIZEWE, "the frame over the divider chose no size-WE cursor");
    SendMessageW(h, WM_SETCURSOR, (WPARAM)h, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    CHECK(GetCursor() == we, "over the divider, after WM_SETCURSOR through the app: not the size-WE cursor");
    memset(&wc, 0, sizeof wc);                 /* a child of a class of its own, with the I-beam */
    wc.lpfnWndProc = sdw_child_proc; wc.hInstance = GetModuleHandleW(NULL); wc.lpszClassName = L"gytest_ibeam"; wc.hCursor = ibeam;
    RegisterClassW(&wc);
    child = CreateWindowExW(0, L"gytest_ibeam", L"", WS_CHILD | WS_VISIBLE, 300, 150, 60, 30, h, NULL, GetModuleHandleW(NULL), NULL);
    CHECK(child != NULL, "no child window");
    SendMessageW(h, WM_SETCURSOR, (WPARAM)child, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    CHECK(GetCursor() == ibeam, "over the child, GUICy kept its cursor (want the child's I-beam)");
    DestroyWindow(child);
    if (!sdw_checked_move(380, 60, 1, &lb, &la)) { LOG("a leave came between the move and its frame; "); DestroyWindow(h); return 0; }
    CHECK(gy__c.cur_shape == NULL, "over empty space the frame chose a cursor");
    SendMessageW(h, WM_SETCURSOR, (WPARAM)h, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    CHECK(GetCursor() == arrow, "over empty space: not the class arrow");
    gy__c.tracking = 0;
    LOG("WM_SETCURSOR through the app: size-WE over the divider, the child's I-beam over the child, the arrow over empty space; ");
    g_win_to_destroy = h;
    return 1;
}

/* WM_SETCURSOR through gy_open's own window, and the arrow back with no message in between */
static int t_w_speed_cursor(void) {
    int lb, la, r;
    HCURSOR we = LoadCursorW(NULL, (LPCWSTR)IDC_SIZEWE), arrow = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_speed_cursor", .w = 420, .h = 200 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa);
    sdw_pos = 200; sdw_attached = 0;
    sdw_frames();
    if (!sdw_checked_move(sdw_div_x(), 100, 0, &lb, &la)) { LOG("a leave came between the move and its frame; "); return 0; }
    CHECK(gy__c.cur_shape == (LPCWSTR)IDC_SIZEWE, "the frame over the divider chose no size-WE cursor");
    r = (int)SendMessageW(gy__c.hwnd, WM_SETCURSOR, (WPARAM)gy__c.hwnd, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    CHECK(r == TRUE && GetCursor() == we, "over the divider: WM_SETCURSOR gave %d, cursor %s", r, GetCursor() == we ? "size-WE" : "not size-WE");
    if (!sdw_checked_move(380, 60, 0, &lb, &la)) { LOG("a leave came between the move and its frame; "); return 0; }
    SendMessageW(gy__c.hwnd, WM_SETCURSOR, (WPARAM)gy__c.hwnd, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    CHECK(GetCursor() == arrow, "over empty space: not the class arrow");
    /* no message in between: only gy__cursor_back can set the arrow */
    if (!sdw_checked_move(sdw_div_x(), 100, 0, &lb, &la)) { LOG("a leave came between the move and its frame; "); return 0; }
    CHECK(GetCursor() == we, "the frame over the divider left no size-WE cursor");
    if (!sdw_checked_move(380, 60, 0, &lb, &la)) { LOG("a leave came between the move and its frame; "); return 0; }
    CHECK(GetCursor() == arrow, "after the frame off the divider (no WM_SETCURSOR): not the arrow");
    gy__c.tracking = 0;
    LOG("gy_open: size-WE over the divider, the arrow over empty space, and back to the arrow with no WM_SETCURSOR; ");
    return 1;
}

/* idle is 0 frames and 0 presents, counted over 60 s in one gy_frame call */
typedef struct { HWND hw; DWORD scale; POINT p1, p2; } sdw_idle_t;
static DWORD WINAPI sdw_idle_dog(void *p) {
    sdw_idle_t *d = (sdw_idle_t *)p;
    Sleep(20 * d->scale);
    SendMessageW(d->hw, WM_SETCURSOR, (WPARAM)d->hw, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    Sleep(10 * d->scale);
    PostMessageW(d->hw, WM_MOUSEMOVE, 0, MAKELPARAM(d->p1.x, d->p1.y));
    PostMessageW(d->hw, WM_MOUSEMOVE, 0, MAKELPARAM(d->p2.x, d->p2.y));
    Sleep(30 * d->scale);
    gy_wake();
    return 0;
}
static void sdw_idle_body(void) { static float pos; gy_split("idle", GY_H, &pos, 300); v_body(); gy_pane(); sdw_split_body(); gy_split_end(); }
static int sdw_empty(int x, int y) {          /* no recorded rect of the last frame holds (x, y) */
    int i, h = !gy__c.hcur;
    if (gy__c.hit_raw[h]) return 0;
    for (i = 0; i < gy__c.nhits[h]; i++) if (gy__inside(gy__c.hits[h][i].r, x, y)) return 0;
    return 1;
}
static int t_w_speed_idle(void) {
    sdw_idle_t d;
    sdw_dog quit;
    HANDLE th, tq;
    gy_stats a, b;
    ULONGLONG t0, el;
    int x, y, found = 0, L;
    DWORD scale = g_isa == GY_ISA_AVX2 ? 1000 : 100;   /* 60 s on the first kernel run, 6 s on the other two */
    gy_scale_set(1);
    if (!gy_open(&(gy_desc){ .title = "gytest w_speed_idle", .w = 860, .h = 520 })) { LOG("gy_open: %s; ", gy_last_error()); return 0; }
    gy_isa_set(g_isa); gy_speed(GY_SPEED_ALL);
    v_reset(); make_images(); sdw_pos = 200;
    w_pump_frames(sdw_idle_body);
    for (y = gy__c.h - 4; y > gy__c.h / 2 && found < 2; y -= 7)   /* two empty-space points */
        for (x = 4; x < gy__c.w - 4 && found < 2; x += 9)
            if (sdw_empty(x, y) && (!found || x > d.p1.x + 20)) { if (!found) { d.p1.x = x; d.p1.y = y; } else { d.p2.x = x; d.p2.y = y; } found++; }
    CHECK(found == 2, "no two empty-space points");
    PostMessageW(gy__c.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(d.p1.x, d.p1.y));
    w_pump_frames(sdw_idle_body);
    CHECK(!gy_wants_frame() && gy_get_stats().next_wake_ms == 0, "still busy before the wait (passes %d, next wake %u)", gy__c.passes, gy_get_stats().next_wake_ms);
    a = gy_get_stats();
    d.hw = gy__c.hwnd; d.scale = scale;
    printf("  (w_speed_idle: waiting %lu s in one gy_frame call)\n", (unsigned long)(60 * scale / 1000)); fflush(stdout);
    th = CreateThread(NULL, 0, sdw_idle_dog, &d, 0, NULL);
    tq = sdw_dog_start(&quit, 90 * scale, 1);
    t0 = GetTickCount64();
    {   int r = gy_frame();
        el = GetTickCount64() - t0;
        b = gy_get_stats();
        CHECK(!sdw_dog_stop(&quit, tq), "the 90 s watchdog fired: gy_frame did not wake for gy_wake");
        WaitForSingleObject(th, INFINITE); CloseHandle(th);
        CHECK(r, "gy_frame returned 0");
    }
    L = b.leaves - a.leaves;
    LOG("waited %.1f s: frames %d -> %d, drawn %d -> %d, presents %d -> %d, moves +%d, skipped +%d, leaves +%d; ", (double)el / 1000.0,
        a.frames, b.frames, a.frames_drawn, b.frames_drawn, a.presents, b.presents, b.moves - a.moves, b.moves_skipped - a.moves_skipped, L);
    CHECK(el + 50 >= 60 * scale, "gy_frame woke after %.1f s, before the watchdog's wake", (double)el / 1000.0);
    CHECK(a.frames == b.frames && a.frames_drawn == b.frames_drawn && a.presents == b.presents, "a frame or a present happened while idle");
    CHECK(b.moves - a.moves == 2 + L && b.moves_skipped - a.moves_skipped == 2 + L, "moves +%d, skipped +%d, want both 2 + %d", b.moves - a.moves, b.moves_skipped - a.moves_skipped, L);
    sdw_idle_body();
    gy_end();
    return 1;
}
