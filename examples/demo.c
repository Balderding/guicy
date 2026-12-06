/* demo.c - every feature of GUICy in one window, laid out with GUICy's own tiles.

   Build:   clang -O2 demo.c -lgdi32 -luser32        (or gcc)
   Run:     demo.exe                  the window (it sleeps until there is input)
            demo.exe --shot out.png [w h [tile]]   draws a few frames off screen, writes a PNG, exits
            (tile "+": the Containers page; "+list": that page with the notes' tab list open; "+lock":
            Widgets pinned by the user, with its title menu open; "+p1": the Layout page with the
            toolbar's » menu open; "+w3": the Inputs page, the text box typed in; "+w1": the Table
            page with its column list open; "+t1": the Drop zones page with a title drag held over a
            zone; "+w5": the Windows page with the Find window and the dialog open; "+t2": the Auto layouts
            page, its five tiles in master and stack; "+w4": the Pickers page with the colour popup open;
            "+t4": the Floats page with Text floating, Canvas shown from the scratchpad and Pictures
            folded on the left; "+t5": the Slots page with gaps, Find and Log closed by the close key into
            the closed strip, and a dot on Doc2 while it is a hidden tab; "+t3": the Workspaces page on
            workspace 2, Writing sent there, the Clock pinned in the band on top; "+g1": every frame drawn by the
            GPU, when built with GUICY_GPU; "+w2": the Menus page with File open and its Recent submenu open, by the
            keys F10, Enter, Down to Recent, Right; "+move": OUT.png is a prefix, and the Drop zones page writes
            OUT-NNN.png frames of three title drags and drops, with OUT.txt the pointer per frame, for
            tools/apng.py)

   The tiles: "Guide" (a side panel the code locks in place), "Widgets", "Text", "Canvas" and
   "Pictures" (a tab in Canvas's stack). The Containers page (a choice in Guide) shows the tile
   containers: side by side, top to bottom, tabbed and stacked, and one stack of twelve notes whose
   tabs do not all fit (the » lists them). The Layout page shows docks, a toolbar whose buttons fold
   into a » menu when it is narrow, and a three-way split. The Inputs page shows every button, slider
   and edit box: switches, three-state checks, radios, icon, image, split and repeat buttons, links,
   sliders with steps, ticks and a log scale, a vertical slider, a range, a knob, a spinner, password,
   search, number and read-only fields, and a multi-line text box with word wrap, undo and the IME. The Table page (W1) shows a sortable, scrolling
   table of 100,000 rows whose columns shrink and then hide behind a » that lists them, and a list.
   The Drop zones page shows what a title drag does: the tile under the pointer shows five zones and a
   tinted preview of the exact place. The Pickers page (W4) shows a colour picker (closed and inline), a
   date picker (closed and inline), a time field, a searchable combo over 100,000 items, a key picker
   and a font picker.
   F12 (or the check in Guide) switches X-ray on: every redrawn screen tile flashes gold and fades, and a
   small HUD shows each frame's time and redrawn tiles, and when the CPU is asleep.
   The user may pin tiles of their own (Alt+Shift+L, or a right-click
   on a title) and step the layout back (Alt+Backspace): GUICY_TILING_FULL. Everything is made in code:
   no files are read. */
#ifndef GUICY_TILING_FULL                      /* (build.cmd's demo_full.exe sets it on the command line too) */
#define GUICY_TILING_FULL                      /* user locks, layout undo, the title menu (plans/full.md), automatic layouts (T2) */
#endif
#define GUICY_IMPLEMENTATION
#include "../guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* --- the app's state ---------------------------------------------------------------------------- */
static int clicks, middle_clicks, opt_a = 1, grey_out, choice = 1, chip, pick = -1, style;
static int detail = 3, count = 12, animate, rings = 5, isa_sel, theme_sel, font_sel = 1, scale_sel;
static int tiles_on = 1, layout_locked, shot_mode, render_sel;
static float size = 48, amount = 0.62f, split_pos = 300, split_pos_v = 260, split_pos_t = 500;
static char name[64] = "Lantern", note[128] = "", typed[128] = "Type here: ABC, 日本語, 한국어", layout_line[512] = "";
static char entered[64] = "";
static int popup_open;
static gy_rect popup_at;
static int img_pixel, img_alpha, img_tiny, img_grad, img_rings;
static gy_theme dark, light;
static volatile LONG work_done = -1;          /* a background job's progress, 0..100 (-1: not running) */
static void page_set(int p);
static void page_containers(void), page_layout(void), page_inputs(void), page_table(void), page_drops(void), page_windows(void), page_auto(void), page_pickers(void), page_floats(void), page_slots(void), page_ws(void), page_menus(void);
/* the pages (a choice in Guide): later groups append a row here; each opens its own tiles and layout */
static const struct { const char *name; void (*open)(void); } pages[] = {
    { "Showcase", NULL }, { "Containers", page_containers }, { "Layout", page_layout }, { "Inputs", page_inputs },
    { "Table", page_table }, { "Drop zones", page_drops }, { "Windows", page_windows },
    { "Auto layouts", page_auto },             /* T2 */
    { "Pickers", page_pickers },               /* W4 */
    { "Floats", page_floats },                 /* T4 */
    { "Slots", page_slots },                   /* T5 */
    { "Workspaces", page_ws },                 /* T3 */
    { "Menus", page_menus },                   /* W2 */
};
#define PAGE_SLOTS 10
#define PAGE_WS 11
#define PAGE_MENUS 12
#define NPAGES ((int)(sizeof pages / sizeof pages[0]))
static int page, page_sel, group_arr = GY_ARR_TABBED, side_arr = GY_ARR_STACKED;   /* the Containers page (G2) */

/* --- pictures made in code ------------------------------------------------------------------------ */
static uint32_t rgba(int r, int g, int b, int a) { return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)a << 24; }

static void make_rings(uint32_t *px, int n) {  /* 64x64 rings, n of them (redone when the slider moves) */
    int x, y;
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            int dx = x - 32, dy = y - 32, d = (int)sqrtf((float)(dx * dx + dy * dy));
            int band = d * n / 32;
            px[y * 64 + x] = d >= 32 ? rgba(0, 0, 0, 0) : band & 1 ? rgba(230, 190, 90, 255) : rgba(46, 74, 128, 255);
        }
}

static void make_images(void) {
    /* 16x16 pixel art from a map of letters: a little house under a tree */
    static const char *art[16] = {
        "................", "..........ggg...", ".........ggGgg..", "....yy...gGggg..", "...yyyy...ggg...",
        "..yyyyyy...b....", ".yyyyyyyy..b....", "..wwwwww...b....", "..wnnwww...b....", "..wnnwdw..ggg...",
        "..wwwwdw.ggggg..", "..wwwwdw........", "GGGGGGGGGGGGGGGG", "gGgGgGgGgGgGgGgG", "gggggggggggggggg", "................" };
    static uint32_t pix[16 * 16], alpha[48 * 48], tiny[8 * 8], grad[96 * 96], rng[64 * 64];
    int x, y;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 16; x++) {
            char c = art[y][x];
            pix[y * 16 + x] = c == 'g' ? rgba(70, 150, 70, 255) : c == 'G' ? rgba(110, 196, 112, 255) : c == 'y' ? rgba(230, 190, 90, 255)
                            : c == 'w' ? rgba(200, 204, 212, 255) : c == 'n' ? rgba(46, 74, 128, 255) : c == 'd' ? rgba(120, 90, 50, 255)
                            : c == 'b' ? rgba(110, 80, 50, 255) : rgba(0, 0, 0, 0);
        }
    for (y = 0; y < 48; y++)                   /* a green disc whose edge fades out (straight alpha) */
        for (x = 0; x < 48; x++) {
            int dx = x - 24, dy = y - 24, d2 = dx * dx + dy * dy, a = d2 < 18 * 18 ? 255 : d2 < 24 * 24 ? 255 - (d2 - 18 * 18) * 255 / (24 * 24 - 18 * 18) : 0;
            alpha[y * 48 + x] = rgba(104, 196, 112, a);
        }
    for (y = 0; y < 8; y++)                    /* 8x8 checks, to see nearest against smooth scaling */
        for (x = 0; x < 8; x++) tiny[y * 8 + x] = (x + y) & 1 ? rgba(230, 190, 90, 255) : rgba(46, 74, 128, 255);
    for (y = 0; y < 96; y++)                   /* navy to gold */
        for (x = 0; x < 96; x++) {
            int t = (x + y) * 255 / 190;
            grad[y * 96 + x] = rgba(30 + (230 - 30) * t / 255, 50 + (190 - 50) * t / 255, 110 + (90 - 110) * t / 255, 255);
        }
    make_rings(rng, rings);
    img_pixel = gy_image_make(16, 16, pix, GY_FMT_RGBA);
    img_alpha = gy_image_make(48, 48, alpha, GY_FMT_RGBA);
    img_tiny = gy_image_make(8, 8, tiny, GY_FMT_RGBA);
    img_grad = gy_image_make(96, 96, grad, GY_FMT_RGBA);
    img_rings = gy_image_make(64, 64, rng, GY_FMT_RGBA);
}

/* a light theme: the dark one's sizes with other colours (green, gold, navy and greys, never red or teal) */
static void make_themes(void) {
    dark = *gy_theme_get();
    light = dark;
    light.bg = GY_RGB(222, 224, 228);       light.panel = GY_RGB(240, 241, 244);   light.card = GY_RGB(226, 229, 234);
    light.border = GY_RGB(132, 138, 150);   light.text = GY_RGB(22, 24, 28);       light.text_dim = GY_RGB(70, 74, 84);
    light.text_off = GY_RGB(140, 144, 152); light.heading = GY_RGB(128, 92, 10);   light.button = GY_RGB(208, 212, 220);
    light.button_hot = GY_RGB(190, 196, 208); light.button_down = GY_RGB(172, 178, 192);
    light.accent = GY_RGB(36, 120, 52);     light.accent_hot = GY_RGB(46, 140, 64); light.accent_text = GY_RGB(255, 255, 255);
    light.field = GY_RGB(255, 255, 255);    light.field_hot = GY_RGB(248, 249, 251); light.select = GY_RGB(176, 198, 236);
    light.good = GY_RGB(30, 120, 48);       light.warn = GY_RGB(128, 92, 10);      light.bad = GY_RGB(96, 76, 180);
    light.divider = GY_RGB(196, 200, 208);  light.divider_hot = light.accent;     light.tip = GY_RGB(250, 250, 252);
    light.shadow = 0x33000000u;
}

/* a job on another thread: it only sets a number and calls gy_wake, the UI shows it */
static DWORD WINAPI work(LPVOID arg) {
    int i;
    (void)arg;
    for (i = 0; i <= 100; i += 2) { InterlockedExchange(&work_done, i); gy_wake(); Sleep(40); }
    InterlockedExchange(&work_done, -1); gy_wake();
    return 0;
}

/* --- the Guide tile: version, live counters, size, look, tiles, keys ------------------------------ */
static void guide_tile(void) {
    static const float two[2] = { -1, -1 }, three[3] = { -1, -1, -1 };
    static const char *const fonts[4] = { "13", "15", "18", "22" }, *const isas[3] = { "Scalar", "SSE2", "AVX2" };
    static const char *const themes[2] = { "Dark", "Light" };
    static const int font_px[4] = { 13, 15, 18, 22 };
    const gy_theme *t = gy_theme_get();
    gy_stats s = gy_get_stats();
    char line[2048];                           /* T3: the FULL key line is 1,145 bytes */

    gy_text_col(t->heading, "GUICy %s, kernels: %s", GUICY_VERSION, gy_isa_name());
    gy_scroll_begin("guide", 0);

    gy_section("Live counters");
    gy_text("Frames run: %d", s.frames);
    gy_text("Frames that changed a pixel: %d", s.frames_drawn);
    gy_text("Last frame drew %d of %d screen tiles", s.dirty_tiles, s.tiles);
    gy_text("Draw items: %d, fonts: %d, atlas pages: %d", s.instances, s.fonts, s.atlas_pages);
    gy_text_col(s.next_wake_ms ? t->warn : t->good, s.next_wake_ms ? "A timer is set: frames keep coming" : "No timer: asleep until there is input");
    gy_text_wrap("Leave the mouse still: the numbers stop, because no frame runs and the CPU is idle.");
    {   int xray = gy_debug_xray_get() != 0;   /* X-ray: each redrawn 64 x 64 tile flashes gold and fades; a HUD in the corner */
        if (gy_check("X-ray: show redrawn tiles", &xray)) gy_debug_xray(xray ? GY_XRAY_ALL : 0);
    }
#ifdef GUICY_GPU
    gy_text_col(t->text_dim, "F12 too. Off in this GPU build: X-ray is for the CPU renderer.");
#else
    gy_text_col(t->text_dim, "F12 too. Gold: tiles drawn again; the HUD says when the CPU sleeps.");
#endif

    gy_section("Size");
    gy_row(3, three);
    if (gy_button("Zoom -")) gy_zoom_set(gy_zoom() - 0.1f);
    if (gy_button("100 %")) gy_zoom_set(1);
    if (gy_button("Zoom +")) gy_zoom_set(gy_zoom() + 0.1f);
    gy_row(0, NULL);
    gy_text("Zoom %d %%, %.2f device px per DIP", (int)(gy_zoom() * 100 + 0.5f), gy_scale());
    gy_push_col(GY_COL_TEXT, t->text_dim);   /* dim wrapped text: one theme colour changed for a moment */
    gy_text_wrap("Ctrl+= / Ctrl+- / Ctrl+0 and Ctrl+wheel zoom too.");
    gy_pop_col();
    gy_row(5, (const float[5]){ 50, -1, -1, -1, -1 });
    gy_text("Font");
    if (gy_chips(fonts, 4, &font_sel)) gy_font_size(font_px[font_sel]);
    gy_row(0, NULL);
    if (gy_combo("Scale by", &scale_sel, "DPI and resolution\0DPI only\0Fixed 100 %\0")) {
        gy_scale_mode(scale_sel == 0 ? GY_SCALE_DPI_AND_RESOLUTION : scale_sel == 1 ? GY_SCALE_DPI_ONLY : GY_SCALE_FIXED);
        if (scale_sel == 2) gy_scale_set(1);
    }

    gy_section("Look");
    gy_row(3, (const float[3]){ 50, -1, -1 });
    gy_text("Theme");
    if (gy_chips(themes, 2, &theme_sel)) gy_theme_set(theme_sel ? &light : &dark);
    gy_row(0, NULL);
    gy_push_col(GY_COL_TEXT, t->text_dim);
    gy_text_wrap("Windows' high contrast mode switches the colours by itself.");
    gy_pop_col();
    gy_text("Pixel kernels (they give the same bytes):");
    gy_row(3, three);
    if (gy_chips(isas, 3, &isa_sel)) isa_sel = gy_isa_set(isa_sel);
    gy_row(0, NULL);
    gy_text("Renderer (G1, with GUICY_GPU):");
    {   static const char *const rends[3] = { "Auto", "CPU", "GPU" };
        gy_row(3, three);
        if (gy_chips(rends, 3, &render_sel)) {
            int r = gy_render_set(render_sel == 0 ? GY_RENDER_AUTO : render_sel == 1 ? GY_RENDER_CPU : GY_RENDER_GPU);
            if (r == GY_RENDER_CPU) render_sel = 1;
        }
        gy_row(0, NULL);
    }
    gy_text_wrap(gy_renderer_name());          /* which path draws, and why */
    gy_text("GPU frames: %d, mode %c, devices lost: %d", s.gpu_frames, s.gpu_mode ? s.gpu_mode : '-', s.gpu_lost);
    if (gy_check("Redraw only the tiles that changed", &tiles_on)) gy_tiles(tiles_on);
    gy_tip("Off: every pixel is drawn again on every frame (watch the counter above)");

    gy_section("Pages");
    {   const char *names[NPAGES];
        int k;
        for (k = 0; k < NPAGES; k++) names[k] = pages[k].name;
        gy_row(2, two);                        /* two a line */
        if (gy_chips(names, NPAGES, &page_sel) && page_sel != page) page_set(page_sel);
        gy_row(0, NULL); }

    gy_section("Tiles");
    gy_text_wrap("This panel is locked by the code: it stays on the left at its width and can't be closed (the padlock).");
    gy_row(2, two);
    if (gy_button_accent("Reset layout")) gy_tiles_reset();
    gy_tip("Alt+Shift+Backspace does it too");
    if (gy_button("Open all tiles")) { gy_tile_open("Widgets"); gy_tile_open("Text"); gy_tile_open("Canvas"); gy_tile_open("Pictures"); }
    if (gy_button("Close Text")) gy_tile_close("Text");
    if (gy_button("Focus Widgets")) gy_tile_focus("Widgets");
    gy_row(0, NULL);
    gy_check("Lock the whole layout", &layout_locked);
    gy_layout_lock(layout_locked);
    gy_edit("Line##layout", layout_line, sizeof layout_line);
    gy_tip("The layout as one line, for an ini file");
    gy_row(2, two);
    if (gy_button("Save layout")) gy_tiles_save(layout_line, sizeof layout_line);
    if (gy_button("Load layout")) gy_tiles_load(layout_line);
    gy_row(0, NULL);
    gy_text_col(t->text_dim, "Alt+arrows: focus a tile");
    gy_text_col(t->text_dim, "Alt+Shift+arrows: swap tiles");
    gy_text_col(t->text_dim, "Alt+= / Alt+-: grow, shrink");
    gy_text_col(t->text_dim, "Alt+Shift+F flip, Alt+Shift+Z zoom");
    gy_text_col(t->text_dim, "Alt+Shift+X close, Alt+Shift+N next tab");
    gy_text_col(t->text_dim, "Alt+Shift+T all tabs");
    gy_text_col(t->text_dim, "Alt+Shift+Backspace reset");
    gy_text_col(t->text_dim, "Drag a title onto a tile: split it or stack a tab");
    gy_text_col(t->text_dim, "Hold Ctrl as you let go: swap the two tiles");
    gy_text_col(t->text_dim, "Alt+Shift+M: move the focused tile with keys");

    gy_section("Your own locks and undo");
    gy_text_wrap("Alt+Shift+L pins the focused tile for you (the green padlock): it stays where it is, at its size. "
                 "Right-click a title for Lock, Close and Undo layout. Rows the app's own locks forbid are greyed.");
    gy_text_col(t->text_dim, "Alt+Shift+L lock or unlock");
    gy_text_col(t->text_dim, "Alt+Backspace undo");
    gy_row(2, two);
    if (gy_button("Undo layout")) gy_layout_undo();
    gy_tip("Alt+Backspace does it too");
    gy_text("Steps to undo: %d", gy_layout_undo_count());
    gy_row(0, NULL);
    if (gy_tree("Ini lines")) {
        gy_tile_keys_save(line, sizeof line); gy_text_wrap(line);   /* (2048 bytes: the full key line is 1,145 with T3) */
        gy_view_save(line, sizeof line);      gy_text_wrap(line);
        gy_tree_end();
    }

    gy_section("Keyboard");
    gy_text_wrap("Tab and Shift+Tab walk every widget; Enter or Space presses the focused one; arrows step sliders and numbers. "
                 "Keys of this app: A turns the animation on or off, C counts.");
    gy_text("Held now:%s%s%s", gy_mods() & GY_MOD_CTRL ? " Ctrl" : "", gy_mods() & GY_MOD_ALT ? " Alt" : "", gy_mods() & GY_MOD_SHIFT ? " Shift" : "");
    if (gy_last_error()[0]) gy_text_col(t->warn, "Last note: %s", gy_last_error());
    gy_scroll_end();
}

/* --- the Containers page: containers of any number of tiles, and a stack of twelve notes ------------ */
static const char *const notes[12] = {         /* longer tile names; the part after ## keeps two equal names apart */
    "Plans for the next build##n1", "Shapes to try on the canvas##n2", "Colours that pass the contrast check##n3",
    "Keys people asked for##n4", "Questions##n5", "A long tile name that the layout line saves whole##n6",
    "Notes##n7", "Notes##n8", "Bugs seen this week##n9", "Words for the guide##n10", "Ideas##n11", "Done##n12" };
static const char *const note_text[12] = {
    "Rows of tiles that hold more than two, without nesting splits.", "A star, rings and a curve that crosses itself.",
    "Text on every panel stays 4.5 : 1 or better.", "Alt+Shift+T lists every tab of the focused stack.",
    "Should a one-tab child of a tabbed container keep its own title bar?", "Names up to 63 bytes are saved whole, the ## part too.",
    "Two tiles may show the same name: each keeps its own place.", "This one is also called Notes, with another ## part.",
    "None today.", "Short words, one idea a line.", "A container that shows its children as title rows.", "Twelve tabs in one stack." };
static const char *const arr_names[4] = { "Side by side", "Top to bottom", "Tabbed", "Stacked" };
static const char *const drop_names[4] = { "Inbox", "Draft", "Outline", "Sources" };   /* the Drop zones page */
static const char *const auto_names[4] = { "Plan", "Notes", "Search", "Output" };   /* the Auto layouts page (T2) */
static const char *const slot_names[5] = { "Tools", "Edit", "Log", "Find", "Doc2" };   /* the Slots page (T5) */
static const char *const ws_names[4] = { "Messages", "Writing", "Memo", "Clock" };   /* the Workspaces page (T3) */
static int sl_gaps, sl_ffm, sl_border = 1, sl_strip = 1;
static void page_set(int p) {                  /* every page's own tiles close, then the chosen page opens its own */
    int i;
    if (page == PAGE_SLOTS && p != PAGE_SLOTS) {   /* T5: the Slots page leaves no template, option or rule behind */
        gy_tiles_template(NULL);
        gy_tiles_options(GY_TILES_CLOSED_STRIP | GY_TILES_FOCUS_BORDER); gy_tiles_gaps(0, 0);
        sl_gaps = sl_ffm = 0; sl_border = sl_strip = 1;
        gy_tile_rule("Guide", (gy_rule){ .side = GY_SIDE_LEFT, .w = 300, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE });
        gy_tile_open("Widgets"); gy_tile_open("Text"); gy_tile_open("Canvas"); gy_tile_open("Pictures");
    }
    if (page == PAGE_WS && p != PAGE_WS) {     /* T3: back to one workspace (the gather), the Clock unpinned */
        gy_tile_pin("Clock", 0);
        gy_workspaces(1);
    }
    page = page_sel = p;
    for (i = 0; i < 4; i++) gy_tile_close(ws_names[i]);
    for (i = 0; i < 5; i++) gy_tile_close(slot_names[i]);
    gy_tile_close("Containers");
    gy_tile_close("Layout");
    gy_tile_close("Inputs");
    gy_tile_close("Table");
    gy_tile_close("Windows");
    gy_tile_close("Pickers");
    gy_tile_close("Floats");
    gy_tile_close("Menus");
    for (i = 0; i < 12; i++) gy_tile_close(notes[i]);
    for (i = 0; i < 4; i++) gy_tile_close(drop_names[i]);
    for (i = 0; i < 4; i++) gy_tile_close(auto_names[i]);
    if (pages[p].open) pages[p].open(); else gy_tiles_reset();
}
static void page_layout(void) {                /* docks, a folding toolbar, a three-way split */
    gy_tile_open("Layout");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.700([Layout],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_inputs(void) {                /* every button, slider and edit box (W3) */
    gy_tile_open("Inputs");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.700([Inputs],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_table(void) {                 /* a big sortable table and a list (W1) */
    gy_tile_open("Table");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.720([Table],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_containers(void) {            /* the tiles of the page, then its layout (Guide goes back to its rule place) */
    static const char line[] = "gy2:v1:H0.200([Guide],H0.550(V0.420(T0.500([Widgets],[Text]),"
        "[Plans for the next build##n1|Shapes to try on the canvas##n2|Colours that pass the contrast check##n3|Keys people asked for##n4|"
        "Questions##n5|A long tile name that the layout line saves whole##n6|Notes##n7|Notes##n8|Bugs seen this week##n9|"
        "Words for the guide##n10|Ideas##n11|Done##n12]),S0.333,0.333([Containers],[Canvas],[Pictures])))";
    int i;
    gy_tile_open("Containers");
    for (i = 0; i < 12; i++) gy_tile_open(notes[i]);
    gy_tiles_load(line);
    group_arr = GY_ARR_TABBED; side_arr = GY_ARR_STACKED;
}
static void page_windows(void) {               /* inner windows and a modal dialog (W5 core) */
    gy_tile_open("Windows");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.700([Windows],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_pickers(void) {               /* colour, date, time, find, key, font (W4) */
    gy_tile_open("Pickers");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.720([Pickers],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_drops(void) {                 /* four tiles to drag about (T1) */
    int i;
    for (i = 0; i < 4; i++) gy_tile_open(drop_names[i]);
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.700(V0.500(H0.500([Inbox],[Draft]),H0.500([Outline],[Sources])),T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_auto(void) {                  /* T2: four tiles and the showcase's stack in master and stack */
    int i;
    for (i = 0; i < 4; i++) gy_tile_open(auto_names[i]);
    gy_tiles_load("gy2:v1:H0.200([Guide],M0.200,0.200,0.200,0.200/1/0.550([Plan],[Notes],[Search],[Output],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_floats(void) {                /* T4: floating tiles, the scratchpad, auto-hide tiles */
    gy_tile_open("Floats");
    gy_tiles_load("gy2:v1:H0.200([Guide],H0.700([Floats],T0.333,0.333([Widgets],[Text],[Canvas|Pictures])))");
}
static void page_slots(void) {                 /* T5: a template of named places, a region, dots, the closed strip */
    int i;
    gy_tile_close("Widgets"); gy_tile_close("Text"); gy_tile_close("Canvas"); gy_tile_close("Pictures");
    gy_tile_rule("Guide", (gy_rule){ .side = GY_SIDE_LEFT, .w = 300, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE, .slot = "guide" });
    gy_tile_rule("Tools", (gy_rule){ .slot = "tools" });
    gy_tile_rule("Edit", (gy_rule){ .slot = "editor", .region = "docs" });
    gy_tile_rule("Log", (gy_rule){ .slot = "log" });
    gy_tile_rule("Doc2", (gy_rule){ .region = "docs", .tab_of = "Edit" });
    gy_tiles_template("H0.200({guide},H0.250({tools},<docs>V0.700({editor},{log})))");
    for (i = 0; i < 5; i++) gy_tile_open(slot_names[i]);
}
static void page_ws(void) {                    /* T3: three workspaces, a pinned band */
    int i;
    gy_workspaces(3);
    gy_tile_rule("Clock", (gy_rule){ .side = GY_SIDE_TOP, .h = 180 });
    gy_tile_pin("Clock", 1);
    for (i = 0; i < 4; i++) gy_tile_open(ws_names[i]);
}
/* the Workspaces page's tiles: the band's Clock holds the buttons (it is on every workspace), the others a line */
static void ws_tile(int i) {
    const gy_theme *t = gy_theme_get();
    gy_text_col(t->heading, "%s", ws_names[i]);
    if (i < 3) {
        gy_text_wrap(i == 0 ? "Each workspace is a layout of its own." : i == 1 ? "Send me to another workspace: Alt+Shift+2, or the button in the Clock." : "Pin me: Alt+Shift+P, and I show on every workspace.");
        if (i == 0) gy_text_col(t->text_dim, "On workspace %d", gy_tile_workspace(ws_names[i]));
        return;
    }
    gy_row(4, (const float[4]){ -1, -1, -1, -1 });
    if (gy_button(gy_workspace() == 1 ? "[1]" : "1")) gy_workspace_set(1);
    if (gy_button(gy_workspace() == 2 ? "[2]" : "2")) gy_workspace_set(2);
    if (gy_button(gy_workspace() == 3 ? "[3]" : "3")) gy_workspace_set(3);
    if (gy_button_accent("Back to the showcase")) page_set(0);
    gy_row(2, (const float[2]){ -1, -1 });
    if (gy_button("Send Writing to 2")) gy_tile_send("Writing", 2);
    if (gy_button("Pin Memo")) gy_tile_pin("Memo", gy_tile_workspace("Memo") != 0);
    gy_row(0, NULL);
    gy_text_col(t->text_dim, "Alt+1..3 show a workspace, Alt+Shift+1..3 send the focused tile, Alt+Shift+P pins it to every workspace");
}
/* W2: the Menus page: a root menu bar over the tiles (drawn on this page only), and a right-click area */
static void page_menus(void) { gy_tile_open("Menus"); gy_tiles_load("gy2:v1:H0.200([Guide],H0.550([Menus],[Widgets|Text|Canvas|Pictures]))"); }
static int mn_wrap = 1, mn_size, mn_picks, mn_ctx_on = 1, mn_ctx_mode;
static char mn_last[64] = "nothing yet";
static void mn_said(const char *what) { snprintf(mn_last, sizeof mn_last, "%s", what); mn_picks++; }
static void menus_bar(void) {                  /* the root bar: before any tile */
    if (!gy_menubar_begin()) return;
    if (gy_menu_begin("&File")) {
        if (gy_menu_item("&New")) mn_said("New");
        if (gy_menu_item("&Open...\tCtrl+O")) mn_said("Open...");
        gy_menu_divider();
        if (gy_menu_begin("&Recent")) {
            if (gy_menu_item("&1 notes.txt")) mn_said("notes.txt");
            if (gy_menu_item("&2 plan.md")) mn_said("plan.md");
            if (gy_menu_begin("&Older")) {
                if (gy_menu_item("&3 2025.txt")) mn_said("2025.txt");
                if (gy_menu_begin("&Archive")) { if (gy_menu_item("&4 2024.txt")) mn_said("2024.txt"); gy_menu_end(); }
                gy_menu_end();
            }
            gy_menu_end();
        }
        gy_menu_divider();
        if (gy_menu_item("&Quit\tAlt+F4")) mn_said("Quit (the demo stays open)");
        gy_menu_end();
    }
    if (gy_menu_begin("&View")) {
        if (gy_menu_check("&Wrap lines", &mn_wrap)) mn_said(mn_wrap ? "Wrap on" : "Wrap off");
        gy_menu_divider();
        if (gy_menu_radio("&Small", &mn_size, 0)) mn_said("Small");
        if (gy_menu_radio("&Large", &mn_size, 1)) mn_said("Large");
        gy_menu_end();
    }
    if (gy_menu_begin("&Help")) {
        if (gy_menu_item("&About GUICy")) mn_said("About");
        gy_disable_begin(); gy_menu_item("&Updates (offline)"); gy_disable_end();
        gy_menu_end();
    }
    gy_menubar_end();
}
static void menus_tile(void) {
    const gy_theme *t = gy_theme_get();
    gy_text_col(t->heading, "Menus");
    gy_text_col(t->text_dim, "F10 or Alt: the menu bar; Alt+F: File; arrows, Enter, Esc inside.");
    gy_text_col(t->text_dim, "Shift+F10 or the Apps key: the focused item's right-click menu.");
    gy_text("Last pick: %s (%d picks)", mn_last, mn_picks);
    gy_text("Wrap %s, size %s", mn_wrap ? "on" : "off", mn_size ? "large" : "small");
    gy_button("Right-click here (or Tab here, then Shift+F10)");
    if (gy_context_begin()) {
        if (gy_menu_check("&Enabled\tCtrl+E", &mn_ctx_on)) mn_said(mn_ctx_on ? "Enabled on" : "Enabled off");
        if (gy_menu_radio("&Draw", &mn_ctx_mode, 0)) mn_said("Draw");
        if (gy_menu_radio("&Erase", &mn_ctx_mode, 1)) mn_said("Erase");
        gy_menu_divider();
        if (gy_menu_item("&Copy\tCtrl+C")) mn_said("Copy");
        if (gy_menu_begin("&More")) { if (gy_menu_item("&Rename")) mn_said("Rename"); if (gy_menu_item("De&lete")) mn_said("Delete"); gy_menu_end(); }
        gy_context_end();
    }
    gy_text_col(t->text_dim, "Menu letters never clash with the tile keys: those are on Alt+Shift.");
}
static const char *key_of(const char *action);
/* the Slots page's tiles: the switches and hints in Tools, a line of text in the others */
static void slots_tile(int i) {
    const gy_theme *t = gy_theme_get();
    if (i != 0) {
        gy_text_col(t->heading, "%s", slot_names[i]);
        if (i == 1) gy_text_wrap("The editor slot. Edit and Doc2 stay inside the docs region: no key, drag or saved line takes them out.");
        else if (i == 2) gy_text_wrap("The log slot, under the editor. Close it: the editor takes its room; bring it back: the old size.");
        else if (i == 3) gy_text_wrap("Find has no rule: it opened beside the focused tile.");
        else gy_text_wrap("Doc2: a tab of Edit, kept in docs.");
        return;
    }
    gy_section("Slots, regions and the closed strip");
    if (gy_check("Gaps", &sl_gaps)) gy_tiles_gaps(sl_gaps ? 6.0f : 0.0f, sl_gaps ? 10.0f : 0.0f);
    if (gy_check("Focus follows the mouse", &sl_ffm) || gy_check("Focus border", &sl_border) || gy_check("Closed strip", &sl_strip))
        gy_tiles_options((sl_strip ? GY_TILES_CLOSED_STRIP : 0) | (sl_ffm ? GY_TILES_FOCUS_MOUSE : 0) | (sl_border ? GY_TILES_FOCUS_BORDER : 0));
    if (gy_button("News on Log")) gy_tile_attention("Log", 1);
    if (gy_button("Close Find by code")) gy_tile_close("Find");
    if (gy_button("Open Find")) gy_tile_open("Find");
    gy_section("Keys");
    gy_text_col(t->text_dim, "%s: close the focused tile", key_of("close"));
    gy_text_col(t->text_dim, "%s: the newest closed tile back", key_of("reopen"));
    gy_text_col(t->text_dim, "%s: the oldest news", key_of("attention"));
    gy_text_col(t->text_dim, "Doc2 stays in docs");
    gy_text_col(t->text_dim, "A tile the code closes is not in the strip.");
    if (gy_button_accent("Back to the showcase")) page_set(0);
}
/* one of the Auto layouts page's tiles */
static void auto_tile(int i) {
    static const char *const an[5] = { "Master", "Grid", "Spiral", "Centred", "Monocle" };
    const gy_theme *t = gy_theme_get();
    gy_text_col(t->heading, "%s", auto_names[i]);
    if (i == 0) {
        static int a;                          /* the chosen chip (the keys may change the arrangement too) */
        gy_rect r;
        gy_text_wrap("This container lays its tiles out by itself. Pick an arrangement, or press Alt+Shift+Period, the > key (Alt+Shift+Comma, the < key, goes back).");
        gy_row(3, (const float[3]){ -1, -1, -1 });
        if (gy_chips(an, 5, &a)) gy_tile_arrange("Plan", GY_ARR_MASTER + a);
        gy_row(0, NULL);
        if (gy_button("Side by side")) gy_tile_arrange("Plan", GY_ARR_H);
        if (gy_tile_rect("Plan", &r)) gy_text_col(t->text_dim, "This tile: %.0f x %.0f", (double)r.w, (double)r.h);
    } else if (i == 1) {
        gy_text_col(t->text_dim, "Alt+Enter: the focused tile becomes the master.");
        gy_text_col(t->text_dim, "Alt+Period / Alt+Comma: one master more or less.");
        gy_text_col(t->text_dim, "Alt+= / Alt+-: a wider or narrower master area.");
        gy_text_col(t->text_dim, "Drag the gap beside the master; double-click: back to 55 %%.");
        gy_text_col(t->text_dim, "Alt+Shift+F: mirror it. Alt+Shift+N: the next tile in monocle.");
    } else if (i == 2) {
        gy_text_wrap("Tiles the code locks keep their place and size in every arrangement: the Guide panel never moves.");
        gy_text_wrap("When the window is too small for every tile, the free ones are shown as tabs until it grows again.");
    } else {
        gy_text_col(t->text_dim, "A tile you open here joins this container.");
        if (gy_button_accent("Back to the showcase")) page_set(0);
    }
}
/* one of the Drop zones page's tiles: what the drag does, in short lines */
static void drop_tile(int i) {
    const gy_theme *t = gy_theme_get();
    gy_text_col(t->heading, "%s", drop_names[i]);
    if (i == 0) {
        gy_text_wrap("Drag this title (or any other) onto a tile. It starts after 4 pixels, so a click on a tab never moves it.");
        gy_text_wrap("The tile under the pointer shows five guides: the sides split that tile, the middle stacks your tile there as a tab. "
                     "The tinted box is exactly where your tile goes.");
    } else if (i == 1) {
        gy_text_col(t->text_dim, "Hold Ctrl as you let go: the two tiles swap places, as before.");
        gy_text_col(t->text_dim, "Esc, or letting go over no zone: nothing moves.");
        gy_text_col(t->text_dim, "Alt+Shift+M: move the focused tile with keys.");
        gy_text_col(t->text_dim, "  Arrows pick the tile, Tab the zone, Enter drops it.");
    } else if (i == 2) {
        gy_text_wrap("A zone that a lock forbids, or one that would put a tile under its smallest size, is not offered: "
                     "its guide is not drawn and letting go there changes nothing.");
        if (gy_button_accent("Back to the showcase")) page_set(0);
    } else {
        gy_text_col(t->text_dim, "Alt+drag a tile's body: the same as its title.");
        gy_text_col(t->text_dim, "Alt+right-drag: resize from the nearest inner edge.");
        gy_text_col(t->text_dim, "The window's edges take drops: a whole side.");
        gy_text_col(t->text_dim, "Ctrl+Alt+Shift+arrows: where the next tile opens.");
        gy_text_col(t->text_dim, "Right-click a divider: equal, swap, join, turn.");
    }
}

/* --- the Table page (W1): 100,000 generated rows, a frozen name column, sorting, multi-select, a
   column » when the tile is narrow, and a list of the selected rows' names beside it ------------------ */
#define TB_N 100000
static gy_column tb_cols[6] = { { "Name", 150, 110, 150, GY_COLUMN_SORT }, { "Size", 90, 80, 90, GY_COLUMN_SORT | GY_COLUMN_RIGHT | GY_COLUMN_LOCK },
                                { "Kind", 110, 70, 110, GY_COLUMN_SORT }, { "Changed", 120, 90, 120, GY_COLUMN_SORT },
                                { "Owner", 110, 70, 110, 0 }, { "Notes", 220, 120, 220, GY_COLUMN_STRETCH } };
static gy_table tb_t, tb_l;
static gy_rect tb_more;
static unsigned char tb_sel[TB_N];
static int tb_order[TB_N], tb_ready, tb_lorder[TB_N];
static const char *const tb_kinds[6] = { "Picture", "Sound", "Text", "Level", "Script", "Font" };
static const char *const tb_owners[5] = { "Ana", "Bo", "Chen", "Dee", "Eli" };
static int tb_size(int r) { return (int)((r * 2654435761u) >> 12) % 90000 + 1; }
static int tb_key(int r, int c) { return c == 0 ? r : c == 1 ? tb_size(r) : c == 2 ? (r * 7) % 6 : (int)((r * 40503u) % 366); }
static int tb_col;
static int tb_cmp(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b, kx = tb_key(x, tb_col), ky = tb_key(y, tb_col);
    return kx != ky ? (kx < ky ? -1 : 1) : (x < y ? -1 : x > y);
}
static void tb_sort(void) {
    int i;
    for (i = 0; i < TB_N; i++) tb_order[i] = i;
    if (tb_t.sort_col >= 0) { tb_col = tb_t.sort_col; qsort(tb_order, TB_N, sizeof(int), tb_cmp); }
    if (tb_t.sort_desc) for (i = 0; i < TB_N / 2; i++) { int s = tb_order[i]; tb_order[i] = tb_order[TB_N - 1 - i]; tb_order[TB_N - 1 - i] = s; }
}
static char tb_buf[64];
static const char *tb_name(void *u, int r) { (void)u; snprintf(tb_buf, sizeof tb_buf, "file_%06d.dat", r); return tb_buf; }
static void table_tile(void) {
    const gy_theme *t = gy_theme_get();
    int i, n = 0, f;
    if (!tb_ready) {
        gy_table_init(&tb_t, tb_cols, 6, TB_N, GY_TABLE_MULTI | GY_TABLE_STRIPES);
        tb_t.frozen = 1; tb_t.sel = tb_sel; tb_t.order = tb_order;
        gy_table_init(&tb_l, NULL, 0, 0, 0);
        tb_l.order = tb_lorder;
        tb_sort(); tb_ready = 1;
        tb_t.sort_col = 1; tb_t.sort_desc = 1; tb_sort();
        for (i = 2; i < 5; i++) tb_sel[tb_order[i]] = 1;
        tb_sel[tb_order[7]] = 1; tb_t.cursor = tb_t.anchor = 7;
    }
    gy_section("A table of 100,000 rows");
    gy_text_wrap("Click a header to sort, drag its edge to resize (Size is locked by the code). Ctrl or Shift click to pick many. "
                 "Narrow columns cut their text; columns that still don't fit go behind », which lists them. Left and Right page the columns.");
    (void)t;
    gy_split("tablesplit", GY_H, &split_pos_t, 0);
    if (gy_table_begin("files", &tb_t, 0) & GY_TABLE_SORT) tb_sort();
    {   gy_rect r = gy_last_rect();            /* the table's box: the » sits at its header's right end (for --shot +w1) */
        tb_more = (gy_rect){ r.x + r.w - 35, r.y + 5, 25, 25 }; }
    for (i = tb_t.first; i <= tb_t.last; i++) {
        int k = tb_order[i];
        gy_table_row(i);
        gy_table_text("file_%d.dat", k);
        gy_table_text("%d KB", tb_size(k));
        gy_table_text("%s", tb_kinds[(k * 7) % 6]);
        gy_table_text("2026-%d-%d", (int)((k * 40503u) % 366) / 31 + 1, (int)((k * 40503u) % 366) % 28 + 1);
        gy_table_text("%s", tb_owners[k % 5]);
        gy_table_text("Generated row %d, a longer note that is cut when the column is narrow", k);
    }
    f = gy_table_end();
    (void)f;
    gy_pane();
    for (i = 0; i < TB_N && n < TB_N; i++) if (tb_sel[i]) tb_lorder[n++] = i;
    tb_l.nrows = n;
    gy_text_col(t->heading, "Picked: %d (a gy_list)", n);
    gy_list("picked", &tb_l, 0, tb_name, NULL);
    gy_split_end();
}

/* --- the Layout page (P1): docks cut off the tile's sides, a toolbar row whose buttons fold into a »
   menu when the tile is narrow, and three panes side by side ------------------------------------------ */
static float lay_tb, lay_sb, lay_side, lay_sizes[3], lay_level = 0.4f;
static int lay_grid = 1, lay_saves, lay_mode;
static gy_rect lay_more;                       /* where the » would be (for --shot +p1) */
static void layout_tile(void) {
    const gy_item tools[11] = { GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_AUTO, 0), GY_ITEM_FOLD(GY_AUTO, 0, 2), GY_ITEM_FOLD(GY_AUTO, 0, 3),
                                GY_ITEM_FOLD(GY_AUTO, 0, 4), GY_ITEM_FOLD(GY_AUTO, 0, 5), GY_ITEM_FOLD(GY_AUTO, 0, 1), GY_ITEM(GY_STRETCH, 1),
                                GY_ITEM_FOLD(GY_AUTO, 0, 6), GY_ITEM_FOLD(GY_AUTO, 0, 6), GY_ITEM(GY_AUTO, 0) };
    const gy_item panes[3] = { GY_ITEM_MM(GY_PX, 150, 100, 300), GY_ITEM(GY_STRETCH, 1), GY_ITEM(GY_PCT, 30) };
    const gy_item units[4] = { GY_ITEM(GY_PX, 70), GY_ITEM(GY_PCT, 30), GY_ITEM(GY_AUTO, 0), GY_ITEM(GY_STRETCH, 1) };
    const gy_theme *t = gy_theme_get();
    gy_dock_begin("toolbar", GY_SIDE_TOP | GY_DOCK_FIXED, &lay_tb, 0);
    {   gy_rect a = gy_avail(); lay_more = (gy_rect){ a.x + a.w - 28, a.y, 28, 28 }; }
    gy_items_begin("tools", 11, tools, 0);
    gy_button("New"); gy_button("Open");
    if (gy_button("Save")) lay_saves++;
    gy_button("Save as"); gy_button("Export"); gy_button("Print");
    gy_check("Grid", &lay_grid);
    gy_spacer();
    gy_button("Undo"); gy_button("Redo");
    gy_button("Settings");
    gy_items_end();
    gy_dock_end();
    gy_dock_begin("status", GY_SIDE_BOTTOM | GY_DOCK_FIXED, &lay_sb, 0);
    gy_text_col(t->text_dim, "Saved %d times. In a narrow window the toolbar folds into ».", lay_saves);
    gy_dock_end();
    gy_splitn("panes", GY_H, 3, lay_sizes, panes);
    gy_section("Files");
    gy_text("plans.txt"); gy_text("shapes.svg"); gy_text("colours.ini");
    gy_pane_next();
    gy_section("Docks and items rows");
    gy_text_wrap("The toolbar and the status bar are docks cut off this tile's top and bottom. The toolbar is one items row: "
                 "each cell sized by its unit, and the cells with a fold number go into the » menu, highest first, when it is too narrow. "
                 "These three panes are one gy_splitn: drag a divider, or Tab to it and use the arrow keys.");
    gy_items_begin("units", 4, units, 0);
    gy_button("PX 70"); gy_button("PCT 30"); gy_button("AUTO"); gy_button("STRETCH");
    gy_items_end();
    gy_pane_next();
    gy_section("Properties");
    gy_combo("Mode", &lay_mode, "Draw\0Erase\0Pick\0");
    gy_slider("Level", &lay_level, 0, 1);
    gy_check("Snap to grid", &lay_grid);
    gy_split_end();
    (void)lay_side;
}
/* --- the Inputs page (W3): every button, slider and edit box ------------------------------------------- */
static int in_sw = 1, in_c3 = GY_CHECK_MIXED, in_radio = 1, in_tog = 1, in_run, in_runs, in_rep, in_links, in_icons, in_fi = 42, in_unit;
static float in_lv = 40, in_freq = 440, in_vs = 0.6f, in_ra = 0.2f, in_rb = 0.7f, in_kn = 0.5f, in_sp = 12, in_ff = 2.5f, in_split = 330;
static char in_name[64] = "", in_find[64] = "", in_pw[64] = "secret", in_ro[64] = "Read only: select and copy", in_num[64] = "3.25";
static char in_notes[8192];
static gy_textdoc in_doc;
static void inputs_tile(void) {
    static const char *const units[3] = { "Metres", "Feet", "Miles" };
    static const float four[4] = { 32, 32, 40, -1 }, half[2] = { -1, -1 };
    const gy_theme *t = gy_theme_get();
    if (!in_doc.buf) {
        in_doc.buf = in_notes; in_doc.cap = sizeof in_notes;
        gy_textdoc_set(&in_doc, "A multi-line text box: it wraps at its width, keeps its own undo (Ctrl+Z, Ctrl+Y), "
                       "selects with the mouse and Shift, and takes the IME.\n"
                       "Right-click for Cut, Copy and Paste.\n\tTab types a tab here (GY_TEXT_TABS); Ctrl+Tab walks on.\n");
    }
    gy_split("inputs", GY_H, &in_split, 330);
    gy_scroll_begin("in_left", 0);
    gy_section("Buttons");
    gy_switch("Autosave", &in_sw);
    gy_check3("All layers (some)", &in_c3);
    gy_radios(units, 3, &in_radio);
    gy_button_toggle("Snap to grid", &in_tog);
    gy_row(4, four);
    if (gy_button_icon("Add a layer##in", GY_ICON_PLUS)) in_icons++;
    if (gy_button_icon("Find##in", GY_ICON_SEARCH)) in_icons++;
    if (gy_button_image("The house##in", img_pixel, 16, 16)) in_icons++;
    if (gy_link("Open the guide")) in_links++;
    gy_row(0, NULL);
    if (gy_button_split("Run##in", &in_run, "Build\0Test\0Clean\0")) in_runs++;
    in_rep += gy_button_repeat("Hold to repeat");
    gy_text_col(t->text_dim, "Runs %d, repeats %d, icons %d, links %d", in_runs, in_rep, in_icons, in_links);
    gy_section("Sliders");
    gy_slider_ex("Level", &in_lv, 0, 100, 5, "%.0f %%", GY_SLIDER_TICKS);
    gy_slider_ex("Frequency", &in_freq, 20, 20000, 0, "%.0f Hz", GY_SLIDER_LOG | GY_SLIDER_TICKS);
    gy_range("Range", &in_ra, &in_rb, 0, 1, 0.05f);
    gy_row(2, half);
    gy_vslider("Volume", &in_vs, 0, 1, 0, 90);
    gy_knob("Pan", &in_kn, 0, 1, 0.5f, "%.2f");
    gy_row(0, NULL);
    gy_scroll_end();
    gy_pane();
    gy_section("Fields");
    gy_field("Name##in", in_name, sizeof in_name, GY_FIELD_MENU, "Your name");
    gy_field("Find##in", in_find, sizeof in_find, GY_FIELD_SEARCH, "Search the notes");
    gy_field("Password##in", in_pw, sizeof in_pw, GY_FIELD_PASSWORD, NULL);
    gy_field("Fixed##in", in_ro, sizeof in_ro, GY_FIELD_READONLY, NULL);
    gy_field("Number##in", in_num, sizeof in_num, GY_FIELD_NUMBER, NULL);
    gy_field_float("Width##in", &in_ff, 0, 100, "%.2f");
    gy_field_int("Copies##in", &in_fi, 1, 999);
    gy_spin("Spin##in", &in_sp, 0.5f, 0, 100, "%.1f");
    gy_section("Notes");
    gy_textbox("notes##in", &in_doc, 0, GY_TEXT_WRAP | GY_TEXT_TABS);
    gy_split_end();
    (void)in_unit;
}
static void containers_tile(void) {
    const gy_theme *t = gy_theme_get();
    int a;
    gy_scroll_begin("containers", 0);
    gy_font(1);
    gy_text("Containers");
    gy_font(0);
    gy_text_wrap("A container holds any number of tiles and lays them out one way: side by side, top to bottom, "
                 "tabbed (one shown, a tab strip on top) or stacked (one title row per child, one shown under them).");
    gy_section("Widgets and Text");
    gy_row(2, (const float[2]){ -1, -1 });   /* two chips a row: the names stay whole in a narrow tile */
    a = group_arr;
    if (gy_chips(arr_names, 4, &a) && gy_tile_arrange("Widgets", a)) group_arr = a;
    gy_row(0, NULL);
    gy_section("This container");
    gy_row(2, (const float[2]){ -1, -1 });   /* two chips a row: the names stay whole in a narrow tile */
    a = side_arr;
    if (gy_chips(arr_names, 4, &a) && gy_tile_arrange("Containers", a)) side_arr = a;
    gy_row(0, NULL);
    gy_push_col(GY_COL_TEXT, t->text_dim);
    gy_text_wrap("Each arrangement keeps the sizes, so going back to side by side gives the old widths.");
    gy_pop_col();
    gy_section("A stack of twelve");
    gy_text_wrap("The notes stack holds twelve tabs. The tabs that fit are shown around the one you picked; "
                 "the » button at the right end lists them all. Alt+Shift+T opens the same list from the keys, "
                 "with every tabbed or stacked container around the stack.");
    gy_text_col(t->text_dim, "Alt+Shift+N steps the tabs, then the containers' branches.");
    gy_section("Names");
    gy_text_wrap("A tile's whole name is saved, up to 63 bytes: two tiles may both show the name Notes and still keep their own places.");
    if (gy_button_accent("Back to the showcase")) page_set(0);
    gy_scroll_end();
}
static void note_tile(int i) {
    char shown[64];
    int n = (int)(strstr(notes[i], "##") - notes[i]);
    memcpy(shown, notes[i], (size_t)n); shown[n] = 0;   /* the shown part, up to ## */
    gy_text_col(gy_theme_get()->heading, "%s", shown);
    gy_text_wrap(note_text[i]);
}

/* --- the Widgets tile: two panes side by side (or stacked when the tile is narrow) ---------------- */
static void widgets_left(void) {
    static const float two[2] = { -1, -1 }, three[3] = { -1, -1, -1 }, four[4] = { -1, -1, -1, -1 };
    static const char *const chips[4] = { "Iron", "Wood", "Stone", "Glass" };
    const gy_theme *t = gy_theme_get();
    gy_scroll_begin("left", 0);
    gy_section("Buttons");
    gy_row(3, three);
    if (gy_button("Click me")) clicks++;
    gy_tip("A tooltip: it shows after half a second");
    if (gy_button_accent("Primary")) clicks += 10;
    if (gy_button_key("Count (C)", 'C')) clicks++;
    gy_row(3, (const float[3]){ 110, -1, -1 });
    gy_button("A button whose label is far too long for it");
    gy_spacer();
    gy_push_col(GY_COL_BUTTON, GY_RGB(46, 74, 128));   /* theme colours changed for one widget */
    gy_push_col(GY_COL_TEXT, GY_RGB(236, 238, 242));
    if (gy_button("Navy")) clicks++;
    gy_pop_col(); gy_pop_col();
    gy_row(0, NULL);
    gy_button("Hover or middle-click me");
    if (gy_clicked(2)) middle_clicks++;
    gy_text_col(t->text_dim, "Clicks: %d, middle clicks: %d%s", clicks, middle_clicks, gy_hovered() ? " (hovered)" : "");

    gy_section("Choices");
    gy_row(2, two);
    gy_check("Option", &opt_a);
    gy_check("Grey out", &grey_out);
    gy_tip("Greys out the row below: it ignores input");
    gy_row(3, three);
    if (grey_out) gy_disable_begin();
    if (gy_select("Small", choice == 0)) choice = 0;
    if (gy_select("Medium", choice == 1)) choice = 1;
    if (gy_select("Large", choice == 2)) choice = 2;
    if (grey_out) gy_disable_end();
    gy_row(4, four);
    gy_chips(chips, 4, &chip);
    gy_row(0, NULL);
    gy_combo("Style", &style, "Plain\0Striped\0Dotted\0Checked\0");

    gy_section("Numbers");
    gy_slider("Size", &size, 8, 512);
    gy_slider_i("Detail", &detail, 1, 8);
    gy_row(2, two);
    gy_number("Amount", &amount, 0.01f, 0, 1);
    gy_number_i("Count", &count, 0, 99);
    gy_row(0, NULL);
    gy_progress(amount);
    gy_tip("The progress bar follows Amount");

    gy_section("Text input");
    {
        int f = gy_edit("Name", name, sizeof name);
        if (f & GY_EDIT_ENTER) { snprintf(entered, sizeof entered, "%s", name); gy_unfocus(); }
    }
    gy_edit("Note", note, sizeof note);
    gy_tip("Shift+arrows or the mouse select; Ctrl+C, X, V use the clipboard; Ctrl+Z undoes");
    gy_text_col(t->text_dim, entered[0] ? "Enter took: %s" : "Press Enter in Name to take it.", entered);
    gy_scroll_end();
}

static void widgets_right(void) {
    static const char *const kinds[8] = { "Oak", "Pine", "Birch", "Ash", "Elm", "Fir", "Yew", "Lime" };
    int i, first, last;
    float prog = work_done >= 0 ? (float)work_done / 100.0f : 0;
    gy_scroll_begin("right", 0);
    gy_section("Menus and popups");
    gy_row(2, (const float[2]){ -1, -1 });
    gy_button("Right-click me");
    if (gy_context_begin()) {
        if (gy_menu_item("Count one")) clicks++;
        if (gy_menu_item("Count ten")) clicks += 10;
        if (gy_menu_item("Back to zero")) clicks = 0;
        gy_context_end();
    }
    if (gy_button("Open a popup")) { gy_rect r = gy_last_rect(); popup_at = (gy_rect){ r.x, r.y + r.h + 4, 240, 110 }; popup_open = 1; gy_popup_open("pop"); }
    if (gy_button("Show a banner")) gy_error("A banner at the bottom of the window: for problems the user should see.");
    if (gy_button("Clear banner")) gy_error("");
    gy_row(0, NULL);
    if (popup_open && gy_popup_begin("pop", popup_at)) {
        gy_text("A popup of the app's own.");
        gy_text_col(gy_theme_get()->text_dim, "Esc or the button closes it.");
        if (gy_button("Close")) { gy_popup_close(); popup_open = 0; }
        gy_popup_end();
    }

    gy_section("Work on a thread");
    if (work_done < 0) { if (gy_button("Start a job") && !shot_mode) CreateThread(NULL, 0, work, NULL, 0, NULL); }
    else gy_text("Working: %d %%", (int)work_done);
    gy_progress(prog);
    gy_tip("The thread calls gy_wake; no timer runs while it waits");

    gy_section("Tree");
    if (gy_tree("Garden")) {
        if (gy_tree("Trees")) { gy_text("Oak"); gy_text("Pine"); gy_tree_end(); }
        if (gy_tree("Paths")) { gy_text("Gravel"); gy_text("Stone"); gy_tree_end(); }
        gy_text("Pond");
        gy_tree_end();
    }

    gy_section("A grid of choices");
    gy_grid(70);
    for (i = 0; i < 8; i++) if (gy_select(kinds[i], pick == i)) pick = pick == i ? -1 : i;
    gy_row(0, NULL);
    gy_row_h(36);                              /* taller rows for a moment */
    gy_row(2, (const float[2]){ -1, -1 });
    for (i = 0; i < 2; i++) { gy_id_push(i); if (gy_button("Same label")) clicks++; gy_id_pop(); }   /* one label, two widgets */
    gy_row_h(0);
    gy_row(0, NULL);

    gy_section("10,000 rows");
    gy_scroll_begin("rows", 150);           /* only the rows on screen are made */
    gy_scroll_rows(10000, &first, &last);
    for (i = first; i <= last; i++) gy_text("Row %d of 10,000", i + 1);
    gy_scroll_end();
    gy_scroll_end();
}

static void widgets_tile(void) {
    int narrow = gy_avail().w < 560;
    if (narrow) gy_split("wsv", GY_V, &split_pos_v, 260); else gy_split("wsh", GY_H, &split_pos, 300);
    widgets_left();
    gy_pane();
    widgets_right();
    gy_split_end();
}

/* --- the Text tile --------------------------------------------------------------------------------- */
static void text_tile(void) {
    const gy_theme *t = gy_theme_get();
    gy_scroll_begin("text", 0);
    gy_font(1);
    gy_text("Text and scripts");
    gy_font(0);
    gy_text_wrap("Wrapped text: this paragraph breaks at the edge of its tile, and the row grows to hold every line. "
                 "Drag the divider beside the tile and the lines break again at the new width.");
    gy_section("Any script, through Windows' own fonts");
    gy_text("Japanese: こんにちは、世界");
    gy_text("Chinese: 你好，世界");
    gy_text("Korean: 안녕하세요");
    gy_text("Symbols: → ← ≤ ≥ ∑ √ ∞ ° € ✓ ★ ♪");
    gy_text("One-colour emoji: ☀ ☂ ⛄ 🌲 🐢 🚀 🎲");
    gy_section("Long labels");
    gy_row(2, (const float[2]){ 150, -1 });
    gy_button("Long labels are cut with an ellipsis");
    gy_text_col(t->text_dim, "<- hover it for the whole text");
    gy_row(0, NULL);
    gy_text_col(t->good, "Good: done.");
    gy_text_col(t->warn, "Warn: needs a look.");
    gy_section("Typing");
    gy_edit("Edit", typed, sizeof typed);
    gy_text_col(t->text_dim, "IME input works here (Japanese, Chinese, Korean): the text being made is underlined.");
    gy_text_col(t->text_dim, "This line is %d DIPs wide; a line is %d DIPs high.", (int)gy_text_width("This line is 000 DIPs wide; a line is 00 DIPs high."), (int)gy_line_height());
    gy_scroll_end();
}

/* --- the Canvas tile ------------------------------------------------------------------------------- */
static void star(float cx, float cy, float r, float turn, gy_color c) {   /* five points, crossing itself */
    float xy[10];
    int i;
    for (i = 0; i < 5; i++) {
        float a = turn + (float)i * 4.0f * 3.14159265f / 5.0f - 3.14159265f / 2;
        xy[i * 2] = cx + r * cosf(a); xy[i * 2 + 1] = cy + r * sinf(a);
    }
    gy_canvas_poly(xy, 5, c);                  /* non-zero winding: the middle is filled too */
}

/* a caption, left out when its cell is too narrow for it */
static void caption(float x, float y, float cell_w, const char *s) {
    if (gy_text_width(s) <= cell_w - 16) gy_canvas_text((int)x, (int)y, s, gy_theme_get()->text_dim);
}

static void canvas_tile(void) {
    const gy_theme *t = gy_theme_get();
    float turn = 0, pulse = 0;
    gy_rect a;
    float cw, ch, x, y;
    int i;
    gy_row(2, (const float[2]){ -1, -1 });
    gy_check("Animate (key A)", &animate);
    gy_tip("Off: no timer, no frames, no CPU");
    gy_text_col(t->text_dim, animate ? "gy_animate asks for frames" : "Idle: nothing is drawn");
    gy_row(0, NULL);
    if (animate) {
        unsigned ms = shot_mode ? 1000 : GetTickCount();
        turn = (float)(ms % 6000) / 6000.0f * 2 * 3.14159265f;
        pulse = 0.5f + 0.5f * sinf(turn * 2);
        gy_animate(16);                        /* about 60 frames a second, only while the box is on */
    }
    a = gy_avail();
    if (a.w < 60 || a.h < 60) return;
    gy_canvas_box(a, t->card, t->border, 6, 1);
    cw = a.w / 3; ch = a.h / 2;

    /* lines and dashes */
    x = a.x + 12; y = a.y + 24;
    caption(x, a.y + 4, cw, "Lines, dashes");
    for (i = 0; i < 5; i++) gy_canvas_line(x, y + i * (ch - 40) / 5, x + cw - 24, y + 6 + i * (ch - 40) / 5 + 10, 1 + i, t->accent);
    gy_canvas_dash(x, a.y + ch - 10, x + cw - 24, a.y + ch - 10, 2, 6, t->warn);
    /* rectangles */
    x = a.x + cw + 12;
    caption(x, a.y + 4, cw, "Rectangles");
    gy_canvas_rect((gy_rect){ x, y, cw - 24, (ch - 40) / 2 }, t->select, 8);
    gy_canvas_box((gy_rect){ x, y + (ch - 40) / 2 + 8, cw - 24, (ch - 40) / 2 - 8 }, t->panel, t->accent, 4, 2);
    /* circles */
    x = a.x + 2 * cw + 12;
    caption(x, a.y + 4, cw, "Circles");
    {
        int r = (int)fminf((cw - 24) / 6, (ch - 40) / 2), cy = (int)(a.y + ch / 2 + 8);
        gy_canvas_circle((int)(x + r), cy, r, t->accent);
        gy_canvas_circle((int)(x + 3 * r), cy, (int)(r * (0.6f + 0.4f * pulse)), t->warn);
        gy_canvas_circle((int)(x + 5 * r), cy, r / 2, t->select);
    }
    /* ellipses: filled, a border, a dashed border */
    y = a.y + ch;
    x = a.x + 12;
    caption(x, y + 4, cw, "Ellipses");
    {
        float rx = (cw - 36) / 6, ry = (ch - 40) / 3, cy = y + ch / 2 + 8;
        gy_canvas_ellipse(x + rx, cy, rx, ry, t->accent, 0, 0, 0);
        gy_canvas_ellipse(x + 3 * rx + 6, cy, rx, ry, 0, t->warn, 2, 0);
        gy_canvas_ellipse(x + 5 * rx + 12, cy, rx, ry, t->select, t->text, 2, 5);
    }
    /* polygons */
    x = a.x + cw + 12;
    caption(x, y + 4, cw, "Polygons");
    {
        float r = fminf(cw / 4, (ch - 30) / 2) - 4, cy = y + ch / 2 + 8;
        float arrow[14] = { x, cy - r / 3, x + r, cy - r / 3, x + r, cy - r, x + 2 * r, cy, x + r, cy + r, x + r, cy + r / 3, x, cy + r / 3 };
        gy_canvas_poly(arrow, 7, t->good);     /* concave */
        star(x + 3 * r + 8, cy, r, turn, t->warn);
    }
    /* something that moves while Animate is on */
    x = a.x + 2 * cw + 12;
    caption(x, y + 4, cw, animate ? "Moving" : "Moving (off)");
    {
        float cx = x + (cw - 24) / 2, cy = y + ch / 2 + 8, r = fminf(cw, ch) / 3;
        gy_canvas_ellipse(cx, cy, r, r, 0, t->border, 1, 4);
        gy_canvas_line(cx, cy, cx + r * cosf(turn), cy + r * sinf(turn), 3, t->accent);
        gy_canvas_circle((int)(cx + r * cosf(turn * 2)), (int)(cy + r * sinf(turn * 2)), 6, t->warn);
    }
}

/* --- the Pictures tile (a tab in Canvas's stack) ---------------------------------------------------- */
static void pictures_tile(void) {
    static uint32_t px[64 * 64];
    const gy_theme *t = gy_theme_get();
    gy_rect a;
    float s;
    gy_row(3, (const float[3]){ 80, 80, -1 });
    gy_image(img_pixel, 64, 64);               /* 16x16 drawn at 64 DIPs: nearest, so it stays sharp */
    gy_image(img_pixel, GY_IMG_DEVICE_PX, GY_IMG_DEVICE_PX);   /* the same at its own pixels */
    gy_image(img_alpha, 48, 48);               /* straight alpha, blended over the panel */
    gy_text_col(t->text_dim, "64 DIPs");
    gy_text_col(t->text_dim, "1:1 pixels");
    gy_text_col(t->text_dim, "Soft edge (alpha)");
    gy_row(0, NULL);
    if (gy_slider_i("Rings", &rings, 1, 16)) { make_rings(px, rings); gy_image_update(img_rings, px, GY_FMT_RGBA); }
    gy_tip("The picture is made again in code and sent with gy_image_update");
    a = gy_avail();
    if (a.w < 60 || a.h < 60) return;
    s = fminf((a.w - 48) / 4, a.h - 24);       /* four pictures in a row, as big as the space allows */
    if (s > 160) s = 160;
    gy_canvas_image(img_tiny, (gy_rect){ a.x, a.y, s, s }, 0);
    gy_canvas_image(img_tiny, (gy_rect){ a.x + s + 16, a.y, s, s }, 1);
    gy_canvas_image(img_grad, (gy_rect){ a.x + 2 * (s + 16), a.y, s, s }, 1);
    gy_canvas_image(img_rings, (gy_rect){ a.x + 3 * (s + 16), a.y, s, s }, 0);
    caption(a.x, a.y + s + 4, s + 16, "Nearest");
    caption(a.x + s + 16, a.y + s + 4, s + 16, "Smooth");
    caption(a.x + 2 * (s + 16), a.y + s + 4, s + 16, "Gradient");
    caption(a.x + 3 * (s + 16), a.y + s + 4, s + 16, "Updated");
}

/* --- the Windows page (W5 core): a movable Find window, a locked Note, a modal dialog ---------------- */
static int win_find = 1, win_find_open = 1, win_note = 1, win_deleted;
static gy_rect win_find_r, win_note_r;
static char win_what[64] = "needle", win_name[64] = "sunset.png";
/* the key bound to a tile action, as gy_tile_keys_save writes it ("Alt+F3"), so the hints follow a rebinding */
static const char *key_of(const char *action) {
    static char line[2048], out[4][32];        /* T3: the FULL key line is 1,145 bytes */
    static int n;
    char want[40], *p, *o = out[n = (n + 1) & 3];
    int k = 0;
    snprintf(want, sizeof want, "%s=", action);
    o[0] = 0;
    if (!gy_tile_keys_save(line, sizeof line)) return o;
    for (p = line; (p = strstr(p, want)) != NULL; p++) if (p == line || p[-1] == ';') break;
    if (!p) return o;
    for (p += strlen(want); *p && *p != ';' && k < 31; ) o[k++] = *p++;
    o[k] = 0;
    return o;
}
static void windows_tile(void) {
    const gy_theme *t = gy_theme_get();
    gy_section("Inner windows and dialogs");
    gy_text_wrap("Windows of your own float over the tiles: drag a title to move one, an edge or a corner to size it. "
                 "A click brings one to the front. The Note is locked by the code: it can't be moved or closed (its padlock).");
    if (gy_check("Show the Find window", &win_find_open)) win_find = win_find_open;
    gy_check("Show the Note", &win_note);
    if (gy_button("Delete the picture...")) gy_modal_open("delete");
    if (win_deleted) gy_text_col(t->text_dim, "Deleted: %s", win_name);
    gy_section("Keys");
    gy_text_col(t->text_dim, "%s: step through the windows", key_of("window_focus"));
    gy_text_col(t->text_dim, "%s and the other arrows move the focused window, %s / %s size it", key_of("swap_right"), key_of("grow"), key_of("shrink"));
    gy_text_col(t->text_dim, "Esc closes the dialog, Enter presses its green button");
}
static void fold_pictures(void) {              /* T4: folded on the left edge: a rule names the edge for this one fold */
    gy_tile_rule("Pictures", (gy_rule){ .tab_of = "Canvas", .side = GY_SIDE_LEFT, .place = GY_PLACE_AUTOHIDE });
    gy_tile_place("Pictures", GY_PLACE_AUTOHIDE);
    gy_tile_rule("Pictures", (gy_rule){ .tab_of = "Canvas" });
}
static void floats_tile(void) {                /* T4: each button through gy_tile_place, so the page works without keys */
    const gy_theme *t = gy_theme_get();
    gy_section("Floating tiles, the scratchpad, auto-hide tiles");
    gy_text_wrap("A tile can leave the layout: float above it, wait in the scratchpad, or fold into a strip on an edge. "
                 "Locked tiles never leave (the Guide stays).");
    if (gy_button("Float Text")) gy_tile_place("Text", gy_tile_place_get("Text") == GY_PLACE_FLOAT ? GY_PLACE_TREE : GY_PLACE_FLOAT);
    if (gy_button("Send Canvas to the scratchpad")) gy_tile_place("Canvas", GY_PLACE_SCRATCH);
    if (gy_button("Fold Pictures")) { if (gy_tile_place_get("Pictures") == GY_PLACE_AUTOHIDE) gy_tile_place("Pictures", GY_PLACE_TREE); else fold_pictures(); }
    gy_section("Keys");
    gy_text_col(t->text_dim, "%s: float the focused tile, again to put it back", key_of("float"));
    gy_text_col(t->text_dim, "%s sends it to the scratchpad, %s shows it", key_of("scratch_send"), key_of("scratch"));
    gy_text_col(t->text_dim, "%s folds it to an edge, click its name to show it", key_of("autohide"));
    gy_text_col(t->text_dim, "%s: step through floats and windows", key_of("window_focus"));
}
static void windows_draw(void) {               /* after the tiles: the windows and the dialog sit above them */
    static const float half[2] = { 0.5f, -1 };
    if (win_find_r.w <= 0) win_find_r = (gy_rect){ 360, 600, 340, 170 };
    if (win_note_r.w <= 0) win_note_r = (gy_rect){ 980, 520, 300, 150 };
    win_find_open = win_find;
    if (win_find && gy_window_begin("Find", &win_find, &win_find_r, 0)) {
        gy_edit("What", win_what, sizeof win_what);
        gy_row(2, half);
        gy_button("Find next");
        if (gy_button("Close##find")) win_find = 0;
        gy_row(0, NULL);
        gy_window_end();
    }
    if (win_note && gy_window_begin("Note", NULL, &win_note_r, GY_LOCK_MOVE | GY_LOCK_CLOSE)) {
        gy_text_wrap("Locked by the code: it stays here and has no close button. Its edges still size it.");
        gy_window_end();
    }
    if (gy_modal_begin("delete", "Delete the picture?", 380, 0)) {
        static const float two[2] = { 0.5f, -1 };
        gy_text_wrap("The file goes to the recycle bin. Nothing else under this dialog takes a click or a key.");
        gy_edit("Name", win_name, sizeof win_name);
        gy_row(2, two);
        if (gy_button("Cancel")) gy_modal_close();
        if (gy_button_accent("Delete")) { win_deleted = 1; gy_modal_close(); }
        gy_row(0, NULL);
        gy_modal_end();
    }
}

/* --- the Pickers page (W4): one of each picker and what it holds ----------------------------------- */
static uint32_t pk_colour = 0xFF68C470u, pk_tint = 0xC03C78DCu, pk_inline = 0xFFE6BE5Au;
static gy_date pk_day = { 2026, 11, 28 }, pk_due = { 2026, 12, 1 }, pk_cal = { 2026, 12, 24 };
static gy_rect pk_colour_r;
static gy_time pk_alarm = { 7, 30, 0 }, pk_meet = { 14, 15, 30 };
static int pk_fruit = 3, pk_row = 4242, pk_key = GY_KEYCODE(GY_MOD_CTRL | GY_MOD_SHIFT, 'K'), pk_key2 = GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT);
static gy_font_choice pk_font = { "Segoe UI", 15, 0 };
static char pk_last[96] = "Pick something: the line here says what changed";
static const char *pk_big(void *u, int i) {    /* 100,000 items from a callback: only the shown rows and one pass per search change */
    static char b[32];
    (void)u;
    snprintf(b, sizeof b, "Row %06d", i);
    return b;
}
static void pk_said(const char *what, int r) { if (r & GY_PICK_DONE) snprintf(pk_last, sizeof pk_last, "%s: done", what); else if (r & GY_PICK_CHANGED) snprintf(pk_last, sizeof pk_last, "%s: changed", what); }
static void pickers_tile(void) {
    static const float two[2] = { 0.5f, -1 };
    static const uint32_t sw[8] = { 0xFF68C470u, 0xFFE6BE5Au, 0xFF3C78DCu, 0xFF8C64D2u, 0xFFF0F0F0u, 0xFF202020u, 0xFFD2643Cu, 0x803C78DCu };
    const gy_theme *t = gy_theme_get();
    char b[64];
    int r;
    gy_scroll_begin("##pickers", 0);
    gy_text_col(t->heading, "Pickers");
    gy_text_wrap("Every picker is one call a frame. Click one, or Tab to it and press Enter, Space or F4. "
                 "Esc puts the value back; Enter or a pick finishes.");
    gy_row(2, two);
    gy_color_swatches(sw, 8);
    pk_said("Colour", gy_color_pick("Colour", &pk_colour, 0));
    pk_colour_r = gy_last_rect();
    gy_color_swatches(sw, 8);
    pk_said("Tint", gy_color_pick("Tint", &pk_tint, GY_COLOR_ALPHA));
    pk_said("Date", gy_date_pick("Date", &pk_day, 0));
    gy_date_range((gy_date){ 2026, 1, 1 }, (gy_date){ 2027, 12, 31 });
    pk_said("Due", gy_date_pick("Due (2026-2027)", &pk_due, GY_DATE_DMY));
    pk_said("Alarm", gy_time_pick("Alarm", &pk_alarm, 0));
    pk_said("Meeting", gy_time_pick("Meeting", &pk_meet, GY_TIME_SECONDS | GY_TIME_12H));
    pk_said("Fruit", gy_combo_find("Fruit", &pk_fruit, "Apricot\0Banana\0Cherry\0Date\0Elderberry\0Fig\0Grape\0Kiwi\0Lemon\0Mango\0Melon\0Pear\0"));
    pk_said("Row", gy_combo_find_n("Row (100,000)", &pk_row, 100000, pk_big, NULL));
    r = gy_key_pick("Shortcut", &pk_key); pk_said("Shortcut", r);
    if (r & GY_PICK_CLASH) snprintf(pk_last, sizeof pk_last, "Shortcut: that is one of GUICy's own keys too");
    pk_said("Tile key", gy_key_pick("Tile key", &pk_key2));
    pk_said("Font", gy_font_pick("Font", &pk_font, 0));
    gy_row(0, NULL);
    gy_text_col(t->text_dim, "%s", pk_last);
    gy_color_hex(pk_colour, 0, b, sizeof b);
    {   char line[320];                        /* the C library's snprintf: gy_text's own printf has no field widths */
        snprintf(line, sizeof line, "Colour %s, date %d-%02d-%02d, alarm %02d:%02d, font %s %d%s", b, pk_day.y, pk_day.m, pk_day.d, pk_alarm.h, pk_alarm.m,
                 pk_font.face, pk_font.px, pk_font.bold ? " bold" : "");
        gy_text("%s", line); }
    gy_section("Inline");
    gy_row(2, two);
    pk_said("Inline colour", gy_color_pick("##inline", &pk_inline, GY_COLOR_INLINE));
    pk_said("Calendar", gy_date_pick("##cal", &pk_cal, GY_DATE_INLINE | GY_DATE_SUNDAY));
    gy_row(0, NULL);
    gy_text_col(t->text_dim, "Inline: each part is its own Tab stop (the square, the bars, the hex field; the calendar's buttons and grid).");
    gy_scroll_end();
}

/* --- one frame of the whole UI --------------------------------------------------------------------- */
static void ui(void) {
    if (page == PAGE_MENUS) menus_bar();       /* W2: the root bar, before any tile (on this page only) */
    if (gy_key_pressed('A')) animate = !animate;   /* the app's own key (not while typing) */
    if (gy_key_pressed(GY_KEY_F12)) gy_debug_xray(gy_debug_xray_get() ? 0 : GY_XRAY_ALL);   /* X-ray on and off (GUICy has no F12 key) */
    if (gy_tile("Guide")) guide_tile();
    if (gy_tile("Text")) text_tile();
    if (gy_tile("Widgets")) widgets_tile();
    if (gy_tile("Canvas")) canvas_tile();
    if (gy_tile("Pictures")) pictures_tile();
    if (page == 2 && gy_tile("Layout")) layout_tile();
    if (page == 3 && gy_tile("Inputs")) inputs_tile();
    if (page == 4 && gy_tile("Table")) table_tile();
    if (page == 5) { int i; for (i = 0; i < 4; i++) if (gy_tile(drop_names[i])) drop_tile(i); }
    if (page == 6 && gy_tile("Windows")) windows_tile();
    if (page == 7) { int i; for (i = 0; i < 4; i++) if (gy_tile(auto_names[i])) auto_tile(i); }
    if (page == 8 && gy_tile("Pickers")) pickers_tile();
    if (page == 9 && gy_tile("Floats")) floats_tile();
    if (page == PAGE_SLOTS) { int i; for (i = 0; i < 5; i++) if (gy_tile(slot_names[i])) slots_tile(i); }   /* T5 */
    if (page == PAGE_WS) { int i; for (i = 0; i < 4; i++) if (gy_tile(ws_names[i])) ws_tile(i); }   /* T3 */
    if (page == PAGE_MENUS && gy_tile("Menus")) menus_tile();   /* W2 */
    if (page == 1) {
        int i;
        if (gy_tile("Containers")) containers_tile();
        for (i = 0; i < 12; i++) if (gy_tile(notes[i])) note_tile(i);
    }
    if (page == 6) windows_draw();
}

static void setup(void) {
    /* the developer's rules, before the first frame: Guide on the left, 300 DIPs, locked */
    gy_tile_rule("Guide", (gy_rule){ .side = GY_SIDE_LEFT, .w = 300, .lock = GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE });
    gy_tile_rule("Pictures", (gy_rule){ .tab_of = "Canvas" });
    gy_allow_user_lock(1);                     /* the user's own pins: Alt+Shift+L and the title menu */
    gy_font_add("Segoe UI", 22, 1);            /* font 1: a bold heading */
    isa_sel = gy_isa_set(GY_ISA_AVX2);         /* the best the CPU has */
    make_themes();
    make_images();
}

/* --- a PNG writer for --shot (stored deflate: no compression, but a valid PNG) --------------------- */
static uint32_t crc_table[256];
static uint32_t crc(uint32_t c, const unsigned char *p, size_t n) {
    size_t i;
    if (!crc_table[1]) {
        uint32_t k, v; int j;
        for (k = 0; k < 256; k++) { v = k; for (j = 0; j < 8; j++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_table[k] = v; }
    }
    for (i = 0; i < n; i++) c = crc_table[(c ^ p[i]) & 255] ^ (c >> 8);
    return c;
}
static void be32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void chunk(FILE *f, const char *type, const unsigned char *data, uint32_t n) {
    unsigned char b[4];
    uint32_t c = crc(0xFFFFFFFFu, (const unsigned char *)type, 4);
    c = crc(c, data, n) ^ 0xFFFFFFFFu;
    be32(b, n); fwrite(b, 1, 4, f); fwrite(type, 1, 4, f); fwrite(data, 1, n, f);
    be32(b, c); fwrite(b, 1, 4, f);
}
static int write_png(const char *path, const uint32_t *px, int w, int h) {
    size_t row = (size_t)w * 3 + 1, raw = row * (size_t)h, blocks = raw / 65535 + 1, at = 0, done = 0, x, y;
    unsigned char *z = (unsigned char *)malloc(raw + blocks * 5 + 6), *r = (unsigned char *)malloc(raw), hdr[13];
    uint32_t s1 = 1, s2 = 0;
    FILE *f;
    if (!z || !r) return 0;
    for (y = 0; y < (size_t)h; y++) {          /* filter 0, then R G B (the frame is 0xAARRGGBB, opaque) */
        r[y * row] = 0;
        for (x = 0; x < (size_t)w; x++) {
            uint32_t p = px[y * (size_t)w + x];
            r[y * row + 1 + x * 3] = (unsigned char)(p >> 16); r[y * row + 2 + x * 3] = (unsigned char)(p >> 8); r[y * row + 3 + x * 3] = (unsigned char)p;
        }
    }
    z[at++] = 0x78; z[at++] = 0x01;            /* zlib header */
    while (done < raw || done == 0) {
        size_t n = raw - done > 65535 ? 65535 : raw - done;
        z[at++] = done + n == raw; z[at++] = (unsigned char)n; z[at++] = (unsigned char)(n >> 8);
        z[at++] = (unsigned char)~n; z[at++] = (unsigned char)(~n >> 8);
        memcpy(z + at, r + done, n); at += n; done += n;
        if (!n) break;
    }
    for (x = 0; x < raw; x++) { s1 = (s1 + r[x]) % 65521; s2 = (s2 + s1) % 65521; }
    be32(z + at, s2 << 16 | s1); at += 4;
    be32(hdr, (uint32_t)w); be32(hdr + 4, (uint32_t)h);
    hdr[8] = 8; hdr[9] = 2; hdr[10] = hdr[11] = hdr[12] = 0;   /* 8-bit RGB */
    f = fopen(path, "wb");
    if (f) {
        fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
        chunk(f, "IHDR", hdr, 13); chunk(f, "IDAT", z, (uint32_t)at); chunk(f, "IEND", NULL, 0);
        fclose(f);
    }
    free(z); free(r);
    return f != NULL;
}

int main(int argc, char **argv) {
    if (argc >= 3 && !strcmp(argv[1], "--shot")) {   /* a picture without a window */
        int w = argc >= 5 ? atoi(argv[3]) : 1540, h = argc >= 5 ? atoi(argv[4]) : 950, i;
        shot_mode = 1;
        if (!gy_offscreen(w, h)) { fprintf(stderr, "demo: %s\n", gy_last_error()); return 1; }
        gy_scale_set(1);
        if (argc >= 6 && !strcmp(argv[5], "+g1"))   /* the GPU draws every frame (G1); the Guide panel says so */
            render_sel = gy_render_set(GY_RENDER_GPU) == GY_RENDER_GPU ? 2 : 1;
        setup();
        gy_input_mouse(-100, -100);
        if (argc >= 6 && !strcmp(argv[5], "+lock")) {   /* Widgets pinned by the user, its title menu open */
            gy_rect r;
            unsigned now = 10000;
            int x, y;
            gy_input_time(now);
            for (i = 0; i < 3; i++) { gy_begin(); ui(); gy_end(); }
            gy_tile_user_lock("Widgets", 1);
            gy_input_time(now += 2500);        /* the "Locked by you" note has gone */
            gy_begin(); ui(); gy_end();
            if (!gy_tile_rect("Widgets", &r)) { fprintf(stderr, "demo: no Widgets tile\n"); return 1; }
            x = (int)r.x + 20; y = (int)r.y - 16;  /* on its name in the title bar */
            gy_input_mouse(x, y); gy_begin(); ui(); gy_end();
            gy_input_button(1, 1); gy_begin(); ui(); gy_end();
            gy_input_button(1, 0); gy_begin(); ui(); gy_end();
            gy_input_mouse(x + 20, y + 16 + 40); gy_begin(); ui(); gy_end();   /* onto the greyed Close row */
            gy_input_time(now += 700);
            for (i = 0; i < 2; i++) { gy_begin(); ui(); gy_end(); }
            i = write_png(argv[2], gy_pixels(), gy_width(), gy_height());
            gy_shutdown();
            if (!i) { fprintf(stderr, "demo: could not write %s\n", argv[2]); return 1; }
            return 0;
        }
        if (argc >= 6 && !strcmp(argv[5], "+move")) {   /* tiles moving: argv[2] is a prefix; writes PREFIX-NNN.png and PREFIX.txt (the pointer per frame: x y held) */
            static char fn[1024];
            FILE *log;
            int n = 0, k;
            unsigned now = 10000;
            gy_rect a, b;
            snprintf(fn, sizeof fn, "%s.txt", argv[2]);
            if (!(log = fopen(fn, "w"))) return 1;
            gy_input_time(now);
            gy_begin(); ui(); gy_end();
            page_set(5);                       /* the Drop zones page */
            for (k = 0; k < 4; k++) { gy_begin(); ui(); gy_end(); }
#define MOVE_FRAME(mx, my, down, hold) do { int r_; gy_input_time(now += 40); gy_begin(); ui(); gy_end(); \
            for (r_ = 0; r_ < (hold); r_++) { snprintf(fn, sizeof fn, "%s-%03d.png", argv[2], n++); \
                if (!write_png(fn, gy_pixels(), gy_width(), gy_height())) return 1; fprintf(log, "%d %d %d\n", (mx), (my), (down)); } } while (0)
#define MOVE_DRAG(from, fx, fy, to, tx, ty) do { \
            if (!gy_tile_rect(from, &a) || !gy_tile_rect(to, &b)) { fprintf(stderr, "demo: no tile %s or %s\n", from, to); return 1; } \
            { int x0 = (int)a.x + (fx), y0 = (int)a.y + (fy), x1 = (int)(b.x + b.w * (tx)), y1 = (int)(b.y + b.h * (ty)), s; \
              for (s = 1; s <= 6; s++) { int x = gy_width() / 2 + (x0 - gy_width() / 2) * s / 6, y = gy_height() / 2 + (y0 - gy_height() / 2) * s / 6; gy_input_mouse(x, y); MOVE_FRAME(x, y, 0, 1); } \
              MOVE_FRAME(x0, y0, 0, 4); \
              gy_input_button(0, 1); MOVE_FRAME(x0, y0, 1, 3); \
              for (s = 1; s <= 14; s++) { int x = x0 + (x1 - x0) * s / 14, y = y0 + (y1 - y0) * s / 14; gy_input_mouse(x, y); MOVE_FRAME(x, y, 1, 1); } \
              MOVE_FRAME(x1, y1, 1, 12); \
              gy_input_button(0, 0); MOVE_FRAME(x1, y1, 0, 3); \
              gy_input_mouse(-100, -100); MOVE_FRAME(-100, -100, 0, 18); } } while (0)
            MOVE_FRAME(-100, -100, 0, 10);
            MOVE_DRAG("Draft", 24, -16, "Outline", 0.12f, 0.5f);      /* dropped on Outline's left side: Outline splits */
            MOVE_DRAG("Sources", 24, -16, "Inbox", 0.5f, 0.5f);       /* dropped in Inbox's middle: a tab there */
            MOVE_DRAG("Outline", 24, -16, "Draft", 0.5f, 0.88f);      /* dropped on Draft's bottom side */
#undef MOVE_DRAG
#undef MOVE_FRAME
            fclose(log);
            gy_shutdown();
            return 0;
        }
        for (i = 0; i < 4; i++) {
            if (i == 1 && argc >= 6 && argv[5][0] != '+') gy_tile_focus(argv[5]);   /* an optional tile to show, e.g. Pictures */
            if (i == 1 && argc >= 6 && argv[5][0] == '+' && strcmp(argv[5], "+g1")) page_set(!strcmp(argv[5], "+t3") ? PAGE_WS : !strcmp(argv[5], "+w2") ? PAGE_MENUS : !strcmp(argv[5], "+t5") ? PAGE_SLOTS : !strcmp(argv[5], "+t4") ? 9 : !strcmp(argv[5], "+w4") ? 8 : !strcmp(argv[5], "+t2") ? 7 : !strcmp(argv[5], "+w5") ? 6 : !strcmp(argv[5], "+t1") ? 5 : !strcmp(argv[5], "+w1") ? 4 : !strcmp(argv[5], "+w3") ? 3 : strcmp(argv[5], "+p1") ? 1 : 2);   /* "+": the Containers page; "+p1": Layout; "+w3": Inputs; "+w1": Table; "+t1": Drop zones; "+w5": Windows; "+t2": Auto layouts; "+w4": Pickers; "+t4": Floats; "+t5": Slots; "+t3": Workspaces; "+w2": Menus */
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+w5")) gy_modal_open("delete");   /* the Find window and the dialog open */
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+t5")) {   /* gaps on, Find and Log closed by the close key, a dot on Doc2 (a hidden tab) */
                static const char *const cl[2] = { "Find", "Log" };
                int c2, ck = 0;
                char kl[2048];                 /* T3: the FULL key line is 1,145 bytes */
                const char *q;
                sl_gaps = 1; gy_tiles_gaps(6, 10);
                if (gy_tile_keys_save(kl, sizeof kl) && (q = strstr(kl, ";close=")) != NULL) { char one[48]; int j = 0; q += 7; while (q[j] && q[j] != ';' && j < 47) { one[j] = q[j]; j++; } one[j] = 0; ck = gy_key_parse(one); }
                for (c2 = 0; c2 < 2 && ck; c2++) {
                    int m = ck >> 16;
                    gy_tile_focus(cl[c2]); gy_begin(); ui(); gy_end();
                    if (m & GY_MOD_ALT) gy_input_key(GY_KEY_ALT, 1);
                    if (m & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 1);
                    gy_input_key(ck & 0xFFFF, 1); gy_begin(); ui(); gy_end(); gy_input_key(ck & 0xFFFF, 0);
                    if (m & GY_MOD_SHIFT) gy_input_key(GY_KEY_SHIFT, 0);
                    if (m & GY_MOD_ALT) gy_input_key(GY_KEY_ALT, 0);
                    gy_begin(); ui(); gy_end();
                }
                gy_tile_focus("Edit");
                gy_tile_attention("Doc2", 1);
            }
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+t3")) {   /* Writing sent to 2, workspace 2 shown, the note gone */
                gy_input_time(100000);
                gy_tile_send("Writing", 2); gy_workspace_set(2); gy_tile_focus("Writing");
                gy_input_time(103000);
            }
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+t4")) {   /* Text floating, Canvas shown from the scratchpad, Pictures folded left */
                gy_tile_place("Text", GY_PLACE_FLOAT); gy_tile_float_set("Text", (gy_rect){ 880, 470, 620, 440 }); gy_tile_place("Pictures", GY_PLACE_TREE); fold_pictures(); gy_tile_place("Canvas", GY_PLACE_SCRATCH);
                gy_tile_focus("Canvas");
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+w3")) {   /* the text box typed in: a click, a few words */
                gy_rect r;
                if (gy_tile_rect("Inputs", &r)) {
                    const char *s = "Typed here. ";
                    gy_input_mouse((int)(r.x + r.w - 60), (int)(r.y + r.h - 30)); gy_begin(); ui(); gy_end();
                    gy_input_button(0, 1); gy_begin(); ui(); gy_end();
                    gy_input_button(0, 0); gy_begin(); ui(); gy_end();
                    while (*s) gy_input_char((unsigned char)*s++);
                    gy_begin(); ui(); gy_end();
                    gy_input_mouse(-100, -100);
                }
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+w2")) {   /* File open by the keys, Down to Recent, Right: its submenu */
                static const int k[4] = { GY_KEY_F10, GY_KEY_ENTER, GY_KEY_DOWN, GY_KEY_DOWN };
                int j;
                for (j = 0; j < 4; j++) { gy_input_key(k[j], 1); gy_begin(); ui(); gy_end(); gy_input_key(k[j], 0); gy_begin(); ui(); gy_end(); }
                gy_input_key(GY_KEY_RIGHT, 1); gy_begin(); ui(); gy_end(); gy_input_key(GY_KEY_RIGHT, 0);
                for (j = 0; j < 3; j++) { gy_begin(); ui(); gy_end(); }
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+w1")) {   /* the table's column list open: a click on its » */
                gy_input_mouse((int)(tb_more.x + tb_more.w / 2), (int)(tb_more.y + tb_more.h / 2)); gy_begin(); ui(); gy_end();
                gy_input_button(0, 1); gy_begin(); ui(); gy_end();
                gy_input_button(0, 0); gy_begin(); ui(); gy_end();
                gy_input_mouse(-100, -100);
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+t1")) {   /* Draft's title dragged over Outline's left zone, held */
                gy_rect d, o;
                if (gy_tile_rect("Draft", &d) && gy_tile_rect("Outline", &o)) {
                    int x = (int)d.x + 24, y = (int)d.y - 16;
                    gy_input_mouse(x, y); gy_begin(); ui(); gy_end();
                    gy_input_button(0, 1); gy_begin(); ui(); gy_end();
                    gy_input_mouse(x + 30, y + 10); gy_begin(); ui(); gy_end();
                    gy_input_mouse((int)(o.x + o.w * 0.12f), (int)(o.y + o.h * 0.5f)); gy_begin(); ui(); gy_end();
                }
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+w4")) {   /* the colour popup open: a click on the Colour field */
                gy_rect r = pk_colour_r;
                if (r.w > 0) {
                    gy_input_mouse((int)(r.x + r.w / 2), (int)(r.y + r.h / 2)); gy_begin(); ui(); gy_end();
                    gy_input_button(0, 1); gy_begin(); ui(); gy_end();
                    gy_input_button(0, 0); gy_begin(); ui(); gy_end();
                    gy_input_mouse(-100, -100);
                }
            }
            if (i == 3 && argc >= 6 && !strcmp(argv[5], "+p1")) {   /* the toolbar's » menu open: a click on it */
                gy_input_mouse((int)(lay_more.x + 14), (int)(lay_more.y + 14)); gy_begin(); ui(); gy_end();
                gy_input_button(0, 1); gy_begin(); ui(); gy_end();
                gy_input_button(0, 0); gy_begin(); ui(); gy_end();
                gy_input_mouse(-100, -100);
            }
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+list")) {   /* and the notes' list, by its key */
                gy_tile_focus(notes[4]);
                gy_input_key(GY_KEY_ALT, 1); gy_input_key(GY_KEY_SHIFT, 1); gy_input_key('T', 1);
            }
            gy_begin(); ui(); gy_end();
            if (i == 2 && argc >= 6 && !strcmp(argv[5], "+list")) { gy_input_key('T', 0); gy_input_key(GY_KEY_SHIFT, 0); gy_input_key(GY_KEY_ALT, 0); }
        }
        i = write_png(argv[2], gy_pixels(), gy_width(), gy_height());
        gy_shutdown();
        if (!i) { fprintf(stderr, "demo: could not write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (!gy_open(&(gy_desc){ .title = "GUICy demo", .w = 1540, .h = 950, .min_w = 900, .min_h = 600 })) return 1;
    setup();
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
