/* F1: file dialogs and dropped files. No dialog is ever shown: gy__fos.show, the one place that shows it, is
   the stand-in below (f1_show), which gives the answer a test chose (a path, a cancel, an error) and can
   send GUICy's window procedure the messages a real dialog's loop would. The dropped files come from
   stand-ins for shell32's drop calls. f1_com runs the real COM code up to the call that would show. */
#include <initguid.h>
#include <shobjidl.h>

static int f1_ret, f1_calls, f1_kind, f1_n;
static const WCHAR *f1_path;
static char f1_names[GY__FILE_SPECS][80], f1_specs[GY__FILE_SPECS][80], f1_ext[80], f1_name[300];
static void (*f1_inside)(void);
static int f1_show(gy__fdlg *d) {
    int i;
    f1_calls++; f1_kind = d->kind; f1_n = d->nspec;
    for (i = 0; i < d->nspec; i++) {
        WideCharToMultiByte(CP_UTF8, 0, d->spec[i].name, -1, f1_names[i], sizeof f1_names[i], NULL, NULL);
        WideCharToMultiByte(CP_UTF8, 0, d->spec[i].spec, -1, f1_specs[i], sizeof f1_specs[i], NULL, NULL);
    }
    WideCharToMultiByte(CP_UTF8, 0, d->ext, -1, f1_ext, sizeof f1_ext, NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, d->name, -1, f1_name, sizeof f1_name, NULL, NULL);
    if (f1_inside) f1_inside();
    if (f1_ret < 0) gy__set_error("the stand-in dialog", "failed as asked");
    d->path = f1_ret > 0 ? f1_path : NULL;
    return f1_ret;
}
static void f1_reset(void) {
    gy_shutdown();
    gy__fos.show = f1_show;
    f1_ret = 1; f1_calls = 0; f1_kind = -1; f1_n = -1; f1_path = L"C:\\a.txt"; f1_inside = NULL;
}
#define F1_SPEC(i, n, s) (!strcmp(f1_names[i], n) && !strcmp(f1_specs[i], s))

/* the filter string: pairs, a pattern alone, a pair without a pattern, 16 at most, UTF-8, too long; save's extension */
static int t_fl_filter(void) {
    char buf[64], big[4000];
    int i, n;
    f1_reset();
    CHECK(gy_file_open(NULL, buf, sizeof buf) == 1 && f1_n == 0 && f1_kind == 0, "NULL filter: %d specs, kind %d", f1_n, f1_kind);
    CHECK(gy_file_open("", buf, sizeof buf) == 1 && f1_n == 0, "\"\": %d specs", f1_n);
    CHECK(gy_file_save("Pictures|*.png;*.jpg|All files|*.*", buf, sizeof buf) == 1 && f1_kind == 1 && f1_n == 2
          && F1_SPEC(0, "Pictures", "*.png;*.jpg") && F1_SPEC(1, "All files", "*.*") && !strcmp(f1_ext, "png"),
          "two pairs: %d specs, \"%s\" \"%s\", ext \"%s\"", f1_n, f1_names[0], f1_specs[0], f1_ext);
    CHECK(gy_file_save("*.txt", buf, sizeof buf) == 1 && f1_n == 1 && F1_SPEC(0, "*.txt", "*.txt") && !strcmp(f1_ext, "txt"),
          "a pattern alone: %d specs, \"%s\" \"%s\", ext \"%s\"", f1_n, f1_names[0], f1_specs[0], f1_ext);
    CHECK(gy_file_open("Text|*.txt|*.md", buf, sizeof buf) == 1 && f1_n == 2 && F1_SPEC(0, "Text", "*.txt") && F1_SPEC(1, "*.md", "*.md"),
          "an odd last part: %d specs, \"%s\" \"%s\"", f1_n, f1_names[1], f1_specs[1]);
    CHECK(gy_file_open("A||B|*.b|", buf, sizeof buf) == 1 && f1_n == 1 && F1_SPEC(0, "B", "*.b"), "a pair without a pattern: %d specs, \"%s\"", f1_n, f1_names[0]);
    CHECK(gy_file_open("|*.c", buf, sizeof buf) == 1 && f1_n == 1 && F1_SPEC(0, "*.c", "*.c"), "no name: %d specs, \"%s\"", f1_n, f1_names[0]);
    CHECK(gy_file_open("|||", buf, sizeof buf) == 1 && f1_n == 0, "only bars: %d specs", f1_n);
    CHECK(gy_file_open("Bilder \xc3\xa4\xe4\xb8\xad|*.png", buf, sizeof buf) == 1 && f1_n == 1 && F1_SPEC(0, "Bilder \xc3\xa4\xe4\xb8\xad", "*.png"),
          "a UTF-8 name: \"%s\"", f1_names[0]);
    CHECK(gy_file_save("All|*.*", buf, sizeof buf) == 1 && !f1_ext[0], "*.* gave the extension \"%s\"", f1_ext);
    CHECK(gy_file_save("Tar|*.tar.gz;*.tgz", buf, sizeof buf) == 1 && !strcmp(f1_ext, "tar.gz"), "*.tar.gz gave \"%s\"", f1_ext);
    CHECK(gy_file_save("Odd|*.p?g", buf, sizeof buf) == 1 && !f1_ext[0], "*.p?g gave \"%s\"", f1_ext);
    CHECK(gy_file_save("Name|readme", buf, sizeof buf) == 1 && !f1_ext[0], "a pattern without *. gave \"%s\"", f1_ext);
    for (n = 0, i = 0; i < 20; i++) n += sprintf(big + n, "N%d|*.e%d|", i, i);
    CHECK(gy_file_open(big, buf, sizeof buf) == 1 && f1_n == GY__FILE_SPECS && F1_SPEC(15, "N15", "*.e15"), "20 pairs: %d specs, last \"%s\"", f1_n, f1_names[15]);
    CHECK(gy_file_folder(buf, sizeof buf) == 1 && f1_kind == 2 && f1_n == 0, "the folder dialog: kind %d, %d specs", f1_kind, f1_n);
    /* GY__FILE_TEXT - 1 characters fit; one more is refused before any dialog */
    memset(big, 'x', sizeof big); memcpy(big, "N|*.", 4);
    big[GY__FILE_TEXT - 1] = 0; f1_calls = 0;
    CHECK(gy_file_open(big, buf, sizeof buf) == 1 && f1_calls == 1 && f1_n == 1, "a filter of %d characters: %d specs", GY__FILE_TEXT - 1, f1_n);
    big[GY__FILE_TEXT - 1] = 'x'; big[GY__FILE_TEXT] = 0; f1_calls = 0; strcpy(buf, "old");
    CHECK(gy_file_open(big, buf, sizeof buf) == -1 && f1_calls == 0 && !buf[0] && strstr(gy_last_error(), "too long") && !gy__fl.busy,
          "a filter of %d characters: %d dialogs, \"%s\"", GY__FILE_TEXT, f1_calls, gy_last_error());
    return 1;
}

/* the answer: a path (ASCII, UTF-8 of every length, long), the buffer's cap to the byte, cancel, an error */
static int t_fl_result(void) {
    static WCHAR w[3200];
    static char want[8000], buf[8000];
    int i, nw = 0, nu = 0, r;
    f1_reset();
    strcpy(buf, "old");
    CHECK(gy_file_open("*.txt", buf, sizeof buf) == 1 && !strcmp(buf, "C:\\a.txt"), "a picked path came back as \"%s\"", buf);
    f1_ret = 0; strcpy(buf, "old");
    CHECK(gy_file_open("*.txt", buf, sizeof buf) == 0 && !buf[0] && !gy__fl.busy, "cancel: \"%s\"", buf);
    f1_ret = -1; strcpy(buf, "old");
    CHECK(gy_file_save("*.txt", buf, sizeof buf) == -1 && !buf[0] && strstr(gy_last_error(), "failed as asked") && !gy__fl.busy, "an error: \"%s\", \"%s\"", buf, gy_last_error());
    f1_ret = 5; f1_path = NULL; strcpy(buf, "old");
    CHECK(gy_file_open(NULL, buf, sizeof buf) == -1 && !buf[0] && strstr(gy_last_error(), "no path"), "picked without a path: \"%s\"", gy_last_error());
    /* 2, 3 and 4 byte characters (the last a surrogate pair), in a path far beyond MAX_PATH */
    {
        static const WCHAR head[] = L"\\\\?\\C:\\caf\x00e9\\\x4e2d\x6587\\\xd83d\xde00\\";
        static const char head8[] = "\\\\?\\C:\\caf\xc3\xa9\\\xe4\xb8\xad\xe6\x96\x87\\\xf0\x9f\x98\x80\\";
        memcpy(w, head, sizeof head - sizeof(WCHAR)); nw = (int)(sizeof head / sizeof(WCHAR)) - 1;
        memcpy(want, head8, sizeof head8 - 1); nu = (int)sizeof head8 - 1;
        for (i = 0; i < 1000; i++) {
            if (i % 50 == 49) { w[nw++] = '\\'; want[nu++] = '\\'; }
            else if (i % 7 == 3) { w[nw++] = 0x00e4; want[nu++] = (char)0xc3; want[nu++] = (char)0xa4; }
            else { w[nw++] = (WCHAR)('a' + i % 26); want[nu++] = (char)('a' + i % 26); }
        }
        w[nw] = 0; want[nu] = 0;
    }
    f1_ret = 1; f1_path = w;
    CHECK(nu > 1100 && gy_file_open(NULL, buf, sizeof buf) == 1 && !strcmp(buf, want), "a long UTF-8 path of %d bytes came back wrong (%d bytes)", nu, (int)strlen(buf));
    /* the cap: exactly enough is enough; one byte less is an error and never a cut path, and nothing past cap is written */
    memset(buf, '#', sizeof buf);
    CHECK(gy_file_save(NULL, buf, nu + 1) == 1 && !strcmp(buf, want) && buf[nu + 1] == '#', "cap = the path's bytes + 1 failed");
    for (i = 0; i < 3; i++) {
        int cap = i == 0 ? nu : i == 1 ? 20 : 1;
        memset(buf, '#', sizeof buf);
        r = gy_file_open(NULL, buf, cap);
        CHECK(r == -1 && !buf[0] && buf[cap] == '#' && strstr(gy_last_error(), "longer than the buffer"), "cap %d for %d bytes: %d, \"%.20s\", \"%s\"", cap, nu, r, buf, gy_last_error());
    }
    f1_calls = 0; memset(buf, '#', 8);
    CHECK(gy_file_open(NULL, NULL, 100) == -1 && gy_file_open(NULL, buf, 0) == -1 && gy_file_folder(buf, -4) == -1 && f1_calls == 0 && buf[0] == '#',
          "no buffer: %d dialogs", f1_calls);
    return 1;
}

/* the window procedure is re-entered while the dialog is open, in the middle of a frame */
static int f1_open_now, f1_res, f1_clicks, f1_ok, f1_nest;
static char f1_buf[300];
static float f1_sl;
static gy__ir f1_rb, f1_rs;
static void f1_scene(void) {
    gy_begin();
    if (gy_button("Open...")) f1_clicks++;
    f1_rb = gy__c.last;
    gy_slider("s", &f1_sl, 0, 1);
    f1_rs = gy__c.last;
    if (f1_open_now) { f1_open_now = 0; f1_res = gy_file_open("Text|*.txt", f1_buf, sizeof f1_buf); }
    gy_button("After");
    gy_end();
}
static void f1_msgs(void) {                    /* what Windows may send GUICy's window from the dialog's loop */
    LRESULT res;
    int taken = 0;
    taken |= gy_event(NULL, WM_MOUSEMOVE, 0, MAKELPARAM(300, 200));
    taken |= gy__handle(NULL, WM_LBUTTONUP, 0, MAKELPARAM(300, 200), &res);
    taken |= gy__handle(NULL, WM_RBUTTONDOWN, 0, MAKELPARAM(300, 200), &res);
    taken |= gy__handle(NULL, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0, &res);
    taken |= gy__handle(NULL, WM_KEYDOWN, 'A', 0, &res);
    taken |= gy__handle(NULL, WM_KEYUP, VK_CONTROL, 0, &res);
    taken |= gy__handle(NULL, WM_CHAR, 'x', 0, &res);
    taken |= gy__handle(NULL, WM_CAPTURECHANGED, 0, 0, &res);
    taken |= gy__handle(NULL, WM_KILLFOCUS, 0, 0, &res);
    taken |= gy__handle(NULL, WM_MOUSELEAVE, 0, 0, &res);
    taken |= gy__handle(NULL, WM_SETTINGCHANGE, SPI_SETHIGHCONTRAST, 0, &res);
    taken |= gy__handle(NULL, WM_DISPLAYCHANGE, 0, 0, &res);
    taken |= gy__handle(NULL, WM_EXITMENULOOP, 0, 0, &res);
    f1_ok = f1_ok && !taken;
}
static void f1_inside_frame(void) {
    char tmp[32];
    gy__ctx *c = &gy__c;
    int frames0 = c->frames, mx = c->mx, my = c->my, nkev = c->nkev, nchars = c->nchars, ninst = c->ninst;
    uint32_t act = c->active;
    f1_ok = gy__fl.busy == 1 && c->in_frame == 1;
    f1_msgs();
    gy_begin(); gy_end();                      /* a nested frame is refused */
    f1_nest = strstr(gy_last_error(), "file dialog is open") != NULL;
    f1_nest = f1_nest && gy_frame() == 0;
    strcpy(tmp, "old");
    f1_nest = f1_nest && gy_file_save(NULL, tmp, sizeof tmp) == -1 && !tmp[0] && strstr(gy_last_error(), "already open") && f1_calls == 1;
    f1_ok = f1_ok && gy__fl.busy == 1 && c->in_frame == 1 && c->frames == frames0 && c->mx == mx && c->my == my && c->nkev == nkev && c->nchars == nchars
         && c->ninst == ninst && c->active == act && c->wheel == 0 && c->down[0] == 1 && c->down[1] == 0 && c->keys_down[GY_KEY_CTRL] == 1 && !c->leave_pending;
}
static int t_fl_reentry(void) {
    int f0, i;
    f1_reset();
    if (!open_at(400, 300)) return 0;
    f1_sl = 0.5f; f1_clicks = 0; f1_open_now = 0;
    gy_input_mouse(-100, -100);
    frames(f1_scene, 2);
    /* Ctrl+O held and the slider being dragged when the dialog opens: none of their ups will ever come */
    gy_input_key(GY_KEY_CTRL, 1); gy_input_key('O', 1);
    gy_input_mouse(f1_rs.x + f1_rs.w / 2, f1_rs.y + f1_rs.h / 2); f1_scene();
    gy_input_button(0, 1); f1_scene();
    CHECK(gy__c.active && gy__c.down[0] && gy_mods() == GY_MOD_CTRL, "the slider is not held (active %u)", gy__c.active);
    f1_inside = f1_inside_frame; f1_open_now = 1; f0 = gy__c.frames;
    f1_scene();
    f1_inside = NULL;
    CHECK(f1_res == 1 && !strcmp(f1_buf, "C:\\a.txt") && f1_calls == 1, "the dialog in a frame gave %d \"%s\"", f1_res, f1_buf);
    CHECK(f1_ok, "a message from the dialog's loop reached the frame code, or the frame's state changed");
    CHECK(f1_nest, "a frame or a second dialog inside the dialog was not refused: \"%s\"", gy_last_error());
    CHECK(gy__c.frames == f0 + 1 && !gy__c.in_frame && !gy__fl.busy, "the frame around the dialog: %d frames, in_frame %d", gy__c.frames - f0, gy__c.in_frame);
    CHECK(gy_mods() == 0 && !gy_key_down(GY_KEY_CTRL) && !gy_key_down('O') && !(gy__c.down[0] | gy__c.down[1] | gy__c.down[2]), "a key or a button is still held after the dialog");
    CHECK(gy__c.mx == -32768 && !gy__c.leave_pending, "the mouse left during the dialog but is at %d", gy__c.mx);
    CHECK(gy__fl.replayed == 3 && gy_wants_frame(), "the display and setting messages were not kept for later: %d", gy__fl.replayed);
    f1_scene();
    CHECK(!gy__c.active && !gy__fl.settle && !gy__fl.hot, "the interrupted drag is still on: active %u", gy__c.active);
    for (i = 0; i < 3; i++) CHECK(!gy__c.pressed[i] && !gy__c.released[i], "a press or release was left over");
    /* the ups that do arrive late (the double click that closed the dialog, Enter's) do nothing */
    gy_input_button(0, 0); gy_input_key(GY_KEY_ENTER, 0); gy_input_key(GY_KEY_CTRL, 0);
    f1_scene();
    CHECK(f1_clicks == 0 && gy_mods() == 0, "a late up did something");
    /* and the window works as before: a click, a key */
    click_at(f1_scene, f1_rb.x + f1_rb.w / 2, f1_rb.y + f1_rb.h / 2);
    CHECK(f1_clicks == 1, "the button was clicked %d times after the dialog", f1_clicks);
    gy_input_key(GY_KEY_CTRL, 1);
    CHECK(gy_mods() == GY_MOD_CTRL, "Ctrl does not arrive after the dialog");
    gy_input_key(GY_KEY_CTRL, 0);
    /* a dialog between frames: the same, at once */
    gy_input_mouse(10, 10); gy_input_key(GY_KEY_SHIFT, 1); gy_input_button(1, 1);
    f1_inside = f1_msgs; f1_ok = 1; f1_ret = 0;
    CHECK(gy_file_folder(f1_buf, sizeof f1_buf) == 0 && f1_ok, "a cancelled dialog between frames");
    f1_inside = NULL;
    CHECK(gy_mods() == 0 && !gy__c.down[1] && gy__c.mx == -32768 && gy__fl.settle, "after a dialog between frames: mods %d, mouse %d", gy_mods(), gy__c.mx);
    f1_scene(); f1_scene();
    CHECK(!gy__fl.hot && !gy__c.active, "the settle did not end");
    return 1;
}

/* dropped files: only when asked for, for one frame, UTF-8, long, the drop point, a drop inside a dialog */
static const WCHAR *f1_drop[4];
static int f1_ndrop, f1_finished, f1_accepts;
static void WINAPI f1_dacc(HWND h, BOOL on) { (void)h; (void)on; f1_accepts++; }
static UINT WINAPI f1_dq(HANDLE h, UINT i, LPWSTR w, UINT cap) {
    UINT len, k;
    if ((uintptr_t)h != 0x1234) return 0;
    if (i == 0xFFFFFFFFu) return (UINT)f1_ndrop;
    if ((int)i >= f1_ndrop) return 0;
    len = (UINT)lstrlenW(f1_drop[i]);
    if (!w) return len;
    for (k = 0; k + 1 < cap && k < len; k++) w[k] = f1_drop[i][k];
    if (cap) w[k] = 0;
    return k;
}
static BOOL WINAPI f1_dpt(HANDLE h, POINT *p) { (void)h; p->x = 123; p->y = 45; return TRUE; }
static void WINAPI f1_dfin(HANDLE h) { if ((uintptr_t)h == 0x1234) f1_finished++; }
static void f1_drop_inside(void) { LRESULT res; f1_ok = gy__handle(NULL, 0x0233, 0x1234, 0, &res) == 1; }
static void f1_frame(void) { gy_begin(); gy_button("x"); gy_end(); }
static int t_fl_drop(void) {
    static WCHAR lw[1400];
    static char l8[1400];
    LRESULT res;
    char buf[32];
    int i;
    f1_reset();
    gy__fos.drag_accept = f1_dacc; gy__fos.drag_query = f1_dq; gy__fos.drag_point = f1_dpt; gy__fos.drag_finish = f1_dfin;
    if (!open_at(300, 200)) return 0;
    for (i = 0; i < 1300; i++) { lw[i] = (WCHAR)(i < 3 ? L"C:\\"[i] : 'a' + i % 26); l8[i] = (char)lw[i]; }
    lw[i] = 0; l8[i] = 0;
    f1_drop[0] = L"C:\\one.png"; f1_drop[1] = L"D:\\caf\x00e9\\\x4e2d \xd83d\xde00.txt"; f1_drop[2] = lw; f1_ndrop = 3;
    f1_finished = f1_accepts = 0;
    gy_input_mouse(5, 5);
    frames(f1_frame, 2);
    /* an app that never asked: the message is not GUICy's (an attached window's own drop code gets it) */
    CHECK(gy_event(NULL, 0x0233, 0x1234, 0) == 0 && f1_finished == 0 && !gy__fl.next, "a WM_DROPFILES nobody asked for was taken");
    CHECK(gy_dropped_files() == 0 && !gy_dropped_file(0)[0] && gy__fl.want && f1_accepts == 0, "before any drop: %d files (no window: %d accepts)", gy_dropped_files(), f1_accepts);
    gy__c.passes = 0;
    CHECK(gy_event(NULL, 0x0233, 0x1234, 0) == 1 && f1_finished == 1 && gy_wants_frame(), "the drop was not taken (%d finished)", f1_finished);
    CHECK(gy_dropped_files() == 0, "the files are there before their frame");
    gy_begin();
    CHECK(gy_dropped_files() == 3 && !strcmp(gy_dropped_file(0), "C:\\one.png") && !strcmp(gy_dropped_file(1), "D:\\caf\xc3\xa9\\\xe4\xb8\xad \xf0\x9f\x98\x80.txt")
          && !strcmp(gy_dropped_file(2), l8), "the frame's files: %d, \"%s\", \"%s\"", gy_dropped_files(), gy_dropped_file(0), gy_dropped_file(1));
    CHECK(!gy_dropped_file(3)[0] && !gy_dropped_file(-1)[0], "a file outside the list");
    CHECK(gy__c.mx == 123 && gy__c.my == 45, "the mouse is not at the drop point: %d %d", gy__c.mx, gy__c.my);
    gy_end();
    CHECK(gy_dropped_files() == 3, "the list went before the next gy_begin");
    gy_begin();
    CHECK(gy_dropped_files() == 0 && !gy_dropped_file(0)[0] && !gy__fl.cur && !gy__fl.hot, "the files are there for a second frame");
    gy_end();
    /* two drops before a frame: the later one; a drop with nothing in it */
    gy__handle(NULL, 0x0233, 0x1234, 0, &res);
    f1_drop[0] = L"E:\\two"; f1_ndrop = 1;
    gy__handle(NULL, 0x0233, 0x1234, 0, &res);
    gy_begin();
    CHECK(gy_dropped_files() == 1 && !strcmp(gy_dropped_file(0), "E:\\two") && f1_finished == 3, "two drops: %d files, \"%s\"", gy_dropped_files(), gy_dropped_file(0));
    gy_end();
    f1_ndrop = 0;
    CHECK(gy__handle(NULL, 0x0233, 0x1234, 0, &res) == 1 && f1_finished == 4, "an empty drop");
    gy_begin(); CHECK(gy_dropped_files() == 0, "an empty drop gave files"); gy_end();
    /* a drop while a dialog is open: freed, not kept */
    f1_ndrop = 1; f1_inside = f1_drop_inside; f1_ok = 0;
    CHECK(gy_file_open(NULL, buf, sizeof buf) == 1 && f1_ok && f1_finished == 5 && !gy__fl.next, "a drop inside a dialog: taken %d, finished %d", f1_ok, f1_finished);
    f1_inside = NULL;
    /* a list still waiting at gy_shutdown is freed, and dropping is off again */
    gy__handle(NULL, 0x0233, 0x1234, 0, &res);
    gy_begin(); gy_end();
    gy__handle(NULL, 0x0233, 0x1234, 0, &res);
    CHECK(gy__fl.cur && gy__fl.next, "no lists to free");
    gy_shutdown();
    CHECK(!gy__fl.cur && !gy__fl.next && !gy__fl.want && !gy__fl.hot, "gy_shutdown left the dropped lists");
    return 1;
}

/* the real COM code, up to the call that would show: GUICy's vtables and ids against Windows' headers, ole32
   loaded only now, the dialog objects made, set and let go, COM left as it was. No window: Show is never called */
static int t_fl_com(void) {
    static const char *const names[3] = { "open", "save", "folder" };
    gy__fdlg d;
    gy__ifd *f;
    char buf[64];
    int k;
    DWORD opt;
    HMODULE ole;
    HRESULT (WINAPI *co_init)(void *, DWORD);
    void (WINAPI *co_uninit)(void);
    HRESULT hr;
    f1_reset();
    CHECK(offsetof(gy__ifd_vt, Release) == offsetof(IFileDialogVtbl, Release) && offsetof(gy__ifd_vt, Show) == offsetof(IFileDialogVtbl, Show)
          && offsetof(gy__ifd_vt, SetFileTypes) == offsetof(IFileDialogVtbl, SetFileTypes) && offsetof(gy__ifd_vt, SetOptions) == offsetof(IFileDialogVtbl, SetOptions)
          && offsetof(gy__ifd_vt, GetOptions) == offsetof(IFileDialogVtbl, GetOptions) && offsetof(gy__ifd_vt, GetResult) == offsetof(IFileDialogVtbl, GetResult)
          && offsetof(gy__ifd_vt, SetDefaultExtension) == offsetof(IFileDialogVtbl, SetDefaultExtension), "gy__ifd_vt is not IFileDialog's vtable");
    CHECK(offsetof(IFileOpenDialogVtbl, GetResult) == offsetof(IFileDialogVtbl, GetResult) && offsetof(IFileSaveDialogVtbl, SetDefaultExtension) == offsetof(IFileDialogVtbl, SetDefaultExtension),
          "the open and save dialogs do not begin with IFileDialog");
    CHECK(offsetof(gy__ish_vt, Release) == offsetof(IShellItemVtbl, Release) && offsetof(gy__ish_vt, GetDisplayName) == offsetof(IShellItemVtbl, GetDisplayName), "gy__ish_vt is not IShellItem's vtable");
    CHECK(sizeof(gy__fspec) == sizeof(COMDLG_FILTERSPEC) && offsetof(gy__fspec, spec) == offsetof(COMDLG_FILTERSPEC, pszSpec), "gy__fspec is not COMDLG_FILTERSPEC");
    CHECK(!memcmp(&gy__clsid_fopen, &CLSID_FileOpenDialog, sizeof(GUID)) && !memcmp(&gy__clsid_fsave, &CLSID_FileSaveDialog, sizeof(GUID))
          && !memcmp(&gy__iid_fdlg, &IID_IFileDialog, sizeof(GUID)), "a class or interface id is wrong");
    CHECK((int)SIGDN_FILESYSPATH == (int)0x80058000u && FOS_FORCEFILESYSTEM == 0x40 && FOS_NOCHANGEDIR == 0x8 && FOS_PICKFOLDERS == 0x20
          && HRESULT_FROM_WIN32(ERROR_CANCELLED) == (HRESULT)0x800704C7 && RPC_E_CHANGED_MODE == (HRESULT)0x80010106, "a constant is wrong");
    for (k = 0; k < 3; k++) {
        memset(&d, 0, sizeof d); d.kind = k; f = NULL; opt = 0;
        CHECK(gy__file_filter(&d, "Pictures|*.png;*.jpg|All files|*.*"), "the filter");
        if (!gy__file_make(&d, &f)) {
            if (d.com) gy__ole.uninit();
            CHECK(0, "the %s dialog object: %s", names[k], gy_last_error());
        }
        hr = f->lpVtbl->GetOptions(f, &opt);
        f->lpVtbl->Release(f);
        gy__ole.uninit();
        CHECK(SUCCEEDED(hr) && (opt & 0x48) == 0x48 && !(opt & 0x20) == (k != 2) && !(opt & FOS_OVERWRITEPROMPT) == (k != 1),
              "the %s dialog's options: 0x%lx (hr 0x%lx)", names[k], (unsigned long)opt, (unsigned long)hr);
    }
    /* the whole call with the real dialog code: a test build stops before Show, with every COM step done and undone */
    ole = GetModuleHandleW(L"ole32.dll");
    CHECK(ole != NULL, "ole32 is not loaded after a dialog");
    co_init = (HRESULT (WINAPI *)(void *, DWORD))(void *)GetProcAddress(ole, "CoInitializeEx");
    co_uninit = (void (WINAPI *)(void))(void *)GetProcAddress(ole, "CoUninitialize");
    gy__fos.show = gy__file_show;
    strcpy(buf, "old");
    k = gy_file_save("Text|*.txt", buf, sizeof buf);
    gy__fos.show = f1_show;
    CHECK(k == -1 && !buf[0] && strstr(gy_last_error(), "never shown") && !gy__fl.busy, "the real dialog code in a test build: %d, \"%s\"", k, gy_last_error());
    hr = co_init(NULL, 0x2);                   /* S_OK: GUICy left this thread without COM, as it found it */
    if (SUCCEEDED(hr)) co_uninit();
    CHECK(hr == S_OK, "COM was left initialised on the thread (CoInitializeEx gave 0x%lx)", (unsigned long)hr);
    /* a multithreaded thread: an error that says so, and COM untouched */
    hr = co_init(NULL, 0x0);                   /* COINIT_MULTITHREADED */
    CHECK(hr == S_OK, "CoInitializeEx(MULTITHREADED) gave 0x%lx", (unsigned long)hr);
    gy__fos.show = gy__file_show;
    k = gy_file_open(NULL, buf, sizeof buf);
    gy__fos.show = f1_show;
    co_uninit();
    CHECK(k == -1 && strstr(gy_last_error(), "multithreaded"), "on a multithreaded thread: %d, \"%s\"", k, gy_last_error());
    return 1;
}

/* Windows' app mode flips while a dialog is open: the message is put off, and its replay after the dialog still
   names the area, so gy_theme_mode(GY_THEME_SYSTEM) follows the flip (it once replayed with no name: lost) */
static UINT f1_pmsg[4];
static WPARAM f1_pwp[4];
static LPARAM f1_plp[4];
static int f1_npost;
static BOOL WINAPI f1_post(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    (void)h;
    if (f1_npost < 4) { f1_pmsg[f1_npost] = m; f1_pwp[f1_npost] = wp; f1_plp[f1_npost] = lp; f1_npost++; }
    return TRUE;
}
static void f1_flip_inside(void) { LRESULT res; lt_sys = 1; gy__handle(gy__c.hwnd, WM_SETTINGCHANGE, 0, (LPARAM)L"ImmersiveColorSet", &res); }
LT(t_fl_light_replay) {
    BOOL (WINAPI *post)(HWND, UINT, WPARAM, LPARAM) = gy__fos.post;
    char buf[64];
    int i, r, light_inside;
    f1_reset();
    if (!v_open()) return 0;
    frames(v_scene, 2);
    CHECK(gy_theme_mode(GY_THEME_SYSTEM) == 0 && lt_is_dark(), "SYSTEM on a dark Windows is not dark");
    gy__c.hwnd = (HWND)(INT_PTR)0x5152; lt_fake_hwnd = 1;   /* the replay is posted to a window: here to the stand-in */
    gy__fos.post = f1_post; f1_npost = 0;
    f1_inside = f1_flip_inside;
    r = gy_file_open(NULL, buf, sizeof buf);
    light_inside = gy_theme_light();
    f1_inside = NULL; gy__fos.post = post;
    CHECK(r == 1 && !light_inside && lt_is_dark(), "the flip was taken inside the dialog (%d, light %d)", r, light_inside);
    CHECK(gy__fl.replayed == 2 && f1_npost == 1 && f1_pmsg[0] == WM_SETTINGCHANGE, "the setting was not replayed: %d posted", f1_npost);
    for (i = 0; i < f1_npost; i++) gy_event(gy__c.hwnd, f1_pmsg[i], f1_pwp[i], f1_plp[i]);
    CHECK(gy_theme_light() && lt_is_light(), "the flip to light during the dialog was lost");
    gy_theme_mode(GY_THEME_DARK);
    return 1;
}

/* gy_file_save offers the buffer's text as the name; open and folder offer none; bad UTF-8 or no 0 in cap: none */
static int t_fl_save_name(void) {
    char buf[64];
    f1_reset();
    strcpy(buf, "notes \xC3\xA9t\xC3\xA9.txt");
    CHECK(gy_file_save("Text|*.txt", buf, sizeof buf) == 1 && !strcmp(f1_name, "notes \xC3\xA9t\xC3\xA9.txt"), "the name offered: \"%s\"", f1_name);
    strcpy(buf, "x.txt");
    gy_file_open(NULL, buf, sizeof buf);
    CHECK(!f1_name[0], "the open dialog was offered \"%s\"", f1_name);
    strcpy(buf, "bad \xC3");
    gy_file_save(NULL, buf, sizeof buf);
    CHECK(!f1_name[0], "a name of bad UTF-8 was offered: \"%s\"", f1_name);
    memcpy(buf, "abcd", 4);
    gy_file_save(NULL, buf, 4);
    CHECK(!f1_name[0], "a buffer with no 0 in cap offered \"%s\"", f1_name);
    buf[0] = 0;
    gy_file_save(NULL, buf, sizeof buf);
    CHECK(!f1_name[0], "an empty buffer offered \"%s\"", f1_name);
    LOG("save offers the buffer's text (UTF-8); open, bad UTF-8, no 0, empty: none; ");
    return 1;
}

#define FILES_TEST_ROWS \
    { "files_filter", t_fl_filter, 1 }, { "files_result", t_fl_result, 1 }, { "files_reentry", t_fl_reentry, 1 }, \
    { "files_drop", t_fl_drop, 1 }, { "files_com", t_fl_com, 1 }, { "files_light_replay", t_fl_light_replay, 1 }, { "files_save_name", t_fl_save_name, 1 },
