/* images: gy_image_load / gy_image_load_mem (Windows Imaging Component, off screen, no window), pictures on the
   clipboard (GUICy's own off screen, and the window path through the gy__os stand-ins: never the user's clipboard),
   and a table's Ctrl+C. The pictures below are whole files of a few pixels:
     im_png  4 x 3, RGBA with alphas 0, 1, 68, 77, 100, 128, 200, 254, 255
     im_bmp  3 x 2, 24 bits, bottom-up: red green blue / white black (10,20,30)
     im_gif  2 x 2, 4 colours: red green / blue white (a clear code before every pixel keeps the codes 3 bits)
     im_jpg  8 x 8, grey, every pixel 131 (quantisers 1, one DC code and one AC code)
     im_tif  2 x 2, RGB, no compression: (1,2,3) (4,5,6) / (7,8,9) (250,251,252)
     im_ico  one 2 x 2 picture of 32 bits: (255,0,0,255) (0,255,0,128) / (0,0,255,255) (0,0,0,0) */
static const unsigned char im_png[107] = {
    137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,4,0,0,0,3,
    8,6,0,0,0,180,244,174,198,0,0,0,50,73,68,65,84,120,218,99,248,207,192,240,
    31,8,27,64,212,137,20,35,95,6,46,17,185,255,64,192,8,196,255,24,153,152,79,48,
    0,193,255,6,32,248,85,203,154,34,168,100,236,2,0,30,136,20,179,160,183,79,42,0,
    0,0,0,73,69,78,68,174,66,96,130,
};
static const unsigned char im_bmp[78] = {
    66,77,78,0,0,0,0,0,0,0,54,0,0,0,40,0,0,0,3,0,0,0,2,0,
    0,0,1,0,24,0,0,0,0,0,24,0,0,0,19,11,0,0,19,11,0,0,0,0,
    0,0,0,0,0,0,255,255,255,0,0,0,30,20,10,0,0,0,0,0,255,0,255,0,
    255,0,0,0,0,0,
};
static const unsigned char im_gif[43] = {
    71,73,70,56,57,97,2,0,2,0,129,0,0,255,0,0,0,255,0,0,0,255,255,255,
    255,44,0,0,0,0,2,0,2,0,0,2,4,4,67,113,5,0,59,
};
static const unsigned char im_jpg[141] = {
    255,216,255,219,0,67,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,255,
    192,0,11,8,0,8,0,8,1,1,17,0,255,196,0,20,0,1,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,5,255,196,0,20,16,1,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,255,218,0,8,1,1,0,0,63,0,97,255,217,
};
static const unsigned char im_tif[140] = {
    73,73,42,0,8,0,0,0,9,0,0,1,3,0,1,0,0,0,2,0,0,0,1,1,
    3,0,1,0,0,0,2,0,0,0,2,1,3,0,3,0,0,0,122,0,0,0,3,1,
    3,0,1,0,0,0,1,0,0,0,6,1,3,0,1,0,0,0,2,0,0,0,17,1,
    4,0,1,0,0,0,128,0,0,0,21,1,3,0,1,0,0,0,3,0,0,0,22,1,
    3,0,1,0,0,0,2,0,0,0,23,1,4,0,1,0,0,0,12,0,0,0,0,0,
    0,0,8,0,8,0,8,0,1,2,3,4,5,6,7,8,9,250,251,252,
};
static const unsigned char im_ico[86] = {
    0,0,1,0,1,0,2,2,0,0,1,0,32,0,64,0,0,0,22,0,0,0,40,0,
    0,0,2,0,0,0,4,0,0,0,1,0,32,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,0,0,255,0,0,0,0,0,0,
    255,255,0,255,0,128,0,0,0,0,0,0,0,0,
};
static uint32_t im_at(int img, int x, int y) { return gy__c.img[img].px[y * gy__c.img[img].w + x]; }
static int im_same(int a, int b) {
    return a > 0 && b > 0 && gy__c.img[a].w == gy__c.img[b].w && gy__c.img[a].h == gy__c.img[b].h
        && !memcmp(gy__c.img[a].px, gy__c.img[b].px, (size_t)gy__c.img[a].w * (size_t)gy__c.img[a].h * 4);
}
static const unsigned char im_png_rgba[48] = { 255,0,0,255, 0,255,0,128, 0,0,255,0, 200,100,50,77,
    10,20,30,255, 255,255,255,1, 255,255,255,254, 1,2,3,200,  0,0,0,255, 128,128,128,128, 250,125,5,100, 17,34,51,68 };

/* --- im_load_mem: the six formats from memory, pixel for pixel ------------------------------------------ */
static int t_im_load_mem(void) {
    static const uint32_t bmp[6] = { 0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu, 0xFF000000u, 0xFF0A141Eu };
    static const uint32_t gif[4] = { 0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu };
    static const uint32_t tif[4] = { 0xFF010203u, 0xFF040506u, 0xFF070809u, 0xFFFAFBFCu };
    static const unsigned char ico_bgra[16] = { 0,0,255,255, 0,255,0,128, 255,0,0,255, 0,0,0,0 };
    int a, b, w = -1, h = -1, i;
    if (!open_at(64, 64)) return 0;
    if (!gy__wic_os.co_create) CHECK(!GetModuleHandleW(L"windowscodecs.dll"), "windowscodecs.dll was loaded before the first gy_image_load");
    gy__c.error[0] = 0;
    a = gy_image_load_mem(im_png, (int)sizeof im_png);
    CHECK(a > 0, "the PNG: %s", gy_last_error());
    CHECK(gy_image_size(a, &w, &h) && w == 4 && h == 3 && gy_image_size(a, NULL, NULL), "the PNG is %d x %d, want 4 x 3", w, h);
    b = gy_image_make(4, 3, im_png_rgba, GY_FMT_RGBA);
    for (i = 0; i < 12; i++) CHECK(gy__c.img[a].px[i] == gy__c.img[b].px[i], "the PNG's pixel %d is %08x, gy_image_make's of the same RGBA %08x", i, gy__c.img[a].px[i], gy__c.img[b].px[i]);
    gy_image_free(a); gy_image_free(b);
    CHECK(!gy_image_size(a, &w, &h) && w == 0 && h == 0, "gy_image_size of a freed image: %d x %d", w, h);
    a = gy_image_load_mem(im_bmp, (int)sizeof im_bmp);
    CHECK(a > 0 && gy__c.img[a].w == 3 && gy__c.img[a].h == 2 && !memcmp(gy__c.img[a].px, bmp, sizeof bmp), "the BMP: %s", gy_last_error());
    gy_image_free(a);
    a = gy_image_load_mem(im_gif, (int)sizeof im_gif);
    CHECK(a > 0 && gy__c.img[a].w == 2 && gy__c.img[a].h == 2 && !memcmp(gy__c.img[a].px, gif, sizeof gif), "the GIF: %s", gy_last_error());
    gy_image_free(a);
    a = gy_image_load_mem(im_jpg, (int)sizeof im_jpg);
    CHECK(a > 0 && gy__c.img[a].w == 8 && gy__c.img[a].h == 8, "the JPEG: %s", gy_last_error());
    for (i = 0; i < 64; i++) CHECK(gy__c.img[a].px[i] == 0xFF838383u, "the JPEG's pixel %d is %08x, want ff838383", i, gy__c.img[a].px[i]);
    gy_image_free(a);
    a = gy_image_load_mem(im_tif, (int)sizeof im_tif);
    CHECK(a > 0 && gy__c.img[a].w == 2 && gy__c.img[a].h == 2 && !memcmp(gy__c.img[a].px, tif, sizeof tif), "the TIFF: %s", gy_last_error());
    gy_image_free(a);
    a = gy_image_load_mem(im_ico, (int)sizeof im_ico);
    b = gy_image_make(2, 2, ico_bgra, GY_FMT_BGRA);
    CHECK(a > 0 && im_same(a, b), "the ICO: %s (pixel 1 %08x, want %08x)", gy_last_error(), a > 0 ? im_at(a, 1, 0) : 0, im_at(b, 1, 0));
    gy_image_free(a); gy_image_free(b);
    CHECK(!gy_last_error()[0], "an error was left: %s", gy_last_error());
    gy_begin(); gy_end();
    LOG("PNG (alpha as gy_image_make's), BMP, GIF, JPEG, TIFF, ICO from memory, each pixel; ");
    return 1;
}

/* --- im_load_file: by name (one not ASCII), and every refusal with its text ----------------------------- */
static int im_write(const char *name8, const void *p, int n) {
    WCHAR w[MAX_PATH];
    HANDLE f;
    DWORD got = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, name8, -1, w, MAX_PATH)) return 0;
    f = CreateFileW(w, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    WriteFile(f, p, (DWORD)n, &got, NULL);
    CloseHandle(f);
    return (int)got == n;
}
static int im_delete(const char *name8) { WCHAR w[MAX_PATH]; return MultiByteToWideChar(CP_UTF8, 0, name8, -1, w, MAX_PATH) && DeleteFileW(w); }
static int t_im_load_file(void) {
    char p1[MAX_PATH + 64], p2[MAX_PATH + 64], p3[MAX_PATH + 64], p4[MAX_PATH + 64];
    int a, b, i, ok = 0;
    if (!open_at(64, 64)) return 0;
    snprintf(p1, sizeof p1, "%s\\work\\out\\im_t.png", g_root);
    snprintf(p2, sizeof p2, "%s\\work\\out\\im_\xC3\xA4\xE2\x82\xAC.bmp", g_root);   /* a-umlaut and the euro sign, UTF-8 */
    snprintf(p3, sizeof p3, "%s\\work\\out\\im_none.png", g_root);
    snprintf(p4, sizeof p4, "%s\\work\\out\\im_bad.png", g_root);
    im_delete(p3);
    CHECK_G(im_write(p1, im_png, (int)sizeof im_png) && im_write(p2, im_bmp, (int)sizeof im_bmp) && im_write(p4, "this is no picture at all", 25), "could not write the test files under work\\out");
    a = gy_image_load(p1); b = gy_image_make(4, 3, im_png_rgba, GY_FMT_RGBA);
    CHECK_G(a > 0 && im_same(a, b), "the PNG file: %s", gy_last_error());
    gy_image_free(a); gy_image_free(b);
    a = gy_image_load(p2);
    CHECK_G(a > 0 && gy__c.img[a].w == 3 && gy__c.img[a].h == 2 && im_at(a, 2, 1) == 0xFF0A141Eu, "the BMP with a name that is not ASCII: %s", gy_last_error());
    gy_image_free(a);
    CHECK_G(im_delete(p1), "the PNG file is still open after the load");
    gy__c.error[0] = 0;
    CHECK_G(!gy_image_load(p3) && !strcmp(gy_last_error(), "gy_image_load: no such file"), "a missing file: \"%s\"", gy_last_error());
    CHECK_G(!gy_image_load(p4) && !strcmp(gy_last_error(), "gy_image_load: not a picture Windows can read"), "a text file: \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK_G(!gy_image_load(NULL) && !gy_image_load("") && !strcmp(gy_last_error(), "gy_image_load: no file name or no bytes"), "no name: \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK_G(!gy_image_load_mem(NULL, 10) && !gy_image_load_mem(im_png, 0) && !gy_image_load_mem(im_png, -1) && !strcmp(gy_last_error(), "gy_image_load: no file name or no bytes"), "no bytes: \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK_G(!gy_image_load_mem("GIF89a and then nothing a decoder could use", 43) && !strncmp(gy_last_error(), "gy_image_load: ", 15), "a bad GIF: \"%s\"", gy_last_error());
    gy__c.error[0] = 0;
    CHECK_G(!gy_image_load_mem(im_png, 20) && !strncmp(gy_last_error(), "gy_image_load: ", 15), "a PNG cut inside its header: \"%s\"", gy_last_error());
    for (i = 1; i < GY__IMAGES; i++) CHECK_G(!gy__c.img[i].px, "image slot %d is still taken after the refusals", i);
    {   static int ids[GY__IMAGES];             /* the 255 slots taken: the load says so and leaves nothing behind */
        int n = 0;
        while (n < GY__IMAGES - 1 && (ids[n] = gy_image_make(1, 1, im_png_rgba, GY_FMT_RGBA)) > 0) n++;
        a = gy_image_load_mem(im_bmp, (int)sizeof im_bmp);
        b = !a && strstr(gy_last_error(), "255 images");
        while (n > 0) gy_image_free(ids[--n]);
        CHECK_G(b, "a load with every slot taken gave %d, \"%s\"", a, gy_last_error());
    }
    gy_begin(); gy_end();
    LOG("a PNG and a BMP by name (one UTF-8), the file closed again; missing, not a picture, no name, no bytes, damaged, no slot: 0 and the text; ");
    ok = 1;
out:
    im_delete(p1); im_delete(p2); im_delete(p4);
    return ok;
}

/* --- im_com: COM is started only when the thread has not, once, and given back by gy_shutdown ------------- */
static gy__wic_os_t im_real;
static int im_ninit, im_nuninit, im_ncreate, im_init_fail, im_create_fail;
static HRESULT im_last_init;
static HRESULT WINAPI im_init(LPVOID r, DWORD f) { im_ninit++; if (im_init_fail) return (HRESULT)0x80004005L; return im_last_init = im_real.co_init(r, f); }
static void WINAPI im_uninit(void) { im_nuninit++; im_real.co_uninit(); }
static HRESULT WINAPI im_create(const GUID *c, void *o, DWORD x, const GUID *i, void **out) {
    im_ncreate++;
    if (im_create_fail) { *out = NULL; return (HRESULT)0x80040154L; }
    return im_real.co_create(c, o, x, i, out);
}
static int t_im_com(void) {
    int a, b, ok = 0;
    HRESULT hr;
    if (!open_at(64, 64)) return 0;
    a = gy_image_load_mem(im_bmp, (int)sizeof im_bmp);   /* (ole32 is loaded now) */
    CHECK(a > 0, "the first load: %s", gy_last_error());
    gy_shutdown();
    CHECK(!gy__wic_thread, "gy_shutdown left COM started");
    if (!open_at(64, 64)) return 0;
    im_real = gy__wic_os;
    gy__wic_os.co_init = im_init; gy__wic_os.co_uninit = im_uninit; gy__wic_os.co_create = im_create;
    im_ninit = im_nuninit = im_ncreate = im_init_fail = im_create_fail = 0;
    /* a thread without COM: started by the first load, kept for the next ones, given back by gy_shutdown */
    a = gy_image_load_mem(im_bmp, (int)sizeof im_bmp); b = gy_image_load_mem(im_png, (int)sizeof im_png);
    CHECK_G(a > 0 && b > 0 && im_last_init == S_OK && im_ninit == 1 && im_nuninit == 0 && im_ncreate == 2 && gy__wic_thread == GetCurrentThreadId(),
            "no COM on the thread: images %d %d, CoInitializeEx %08lx, %d init %d uninit %d create", a, b, (unsigned long)im_last_init, im_ninit, im_nuninit, im_ncreate);
    gy_shutdown();
    CHECK_G(im_nuninit == 1 && !gy__wic_thread, "gy_shutdown: %d CoUninitialize, want 1", im_nuninit);
    hr = im_real.co_init(NULL, 0 /* COINIT_MULTITHREADED */);
    CHECK_G(hr == S_OK, "after gy_shutdown the thread still had an apartment: the app's CoInitializeEx gave %08lx", (unsigned long)hr);
    /* the app's multithreaded apartment: RPC_E_CHANGED_MODE, the load works, nothing is kept or given back */
    if (!open_at(64, 64)) goto out;
    im_ninit = im_nuninit = 0;
    a = gy_image_load_mem(im_png, (int)sizeof im_png);
    gy_shutdown();
    CHECK_G(a > 0 && im_last_init == (HRESULT)0x80010106L && im_ninit == 1 && im_nuninit == 0, "in the app's MTA: image %d (%s), CoInitializeEx %08lx, %d uninit", a, gy_last_error(), (unsigned long)im_last_init, im_nuninit);
    im_real.co_uninit();
    /* the app's own single-threaded apartment: S_FALSE, given back at once, nothing at gy_shutdown, the app's is still there */
    hr = im_real.co_init(NULL, 2);
    CHECK_G(hr == S_OK, "the test's own STA: %08lx", (unsigned long)hr);
    if (!open_at(64, 64)) goto out;
    im_ninit = im_nuninit = 0;
    a = gy_image_load_mem(im_gif, (int)sizeof im_gif);
    CHECK_G(a > 0 && im_last_init == S_FALSE && im_ninit == 1 && im_nuninit == 1 && !gy__wic_thread, "in the app's STA: image %d, CoInitializeEx %08lx, %d uninit", a, (unsigned long)im_last_init, im_nuninit);
    gy_shutdown();
    CHECK_G(im_nuninit == 1, "gy_shutdown gave back the app's own COM");
    hr = im_real.co_init(NULL, 0);
    CHECK_G(hr == (HRESULT)0x80010106L, "the app's STA was closed by the load (CoInitializeEx MTA gave %08lx)", (unsigned long)hr);
    im_real.co_uninit();
    hr = im_real.co_init(NULL, 0);             /* and nothing of it is left: the thread is free again */
    CHECK_G(hr == S_OK, "the thread kept an apartment: %08lx", (unsigned long)hr);
    im_real.co_uninit();
    /* COM refuses, the factory is missing: 0, the text, and no call out of balance */
    if (!open_at(64, 64)) goto out;
    im_ninit = im_nuninit = im_ncreate = 0; im_init_fail = 1;
    CHECK_G(!gy_image_load_mem(im_bmp, (int)sizeof im_bmp) && !strcmp(gy_last_error(), "gy_image_load: COM did not start") && im_nuninit == 0 && im_ncreate == 0 && !gy__wic_thread, "CoInitializeEx failed: \"%s\", %d uninit %d create", gy_last_error(), im_nuninit, im_ncreate);
    im_ninit = im_nuninit = im_init_fail = 0; im_create_fail = 1;
    CHECK_G(!gy_image_load_mem(im_bmp, (int)sizeof im_bmp) && !strcmp(gy_last_error(), "gy_image_load: no Windows Imaging Component") && im_ninit == 1, "CoCreateInstance failed: \"%s\", %d init", gy_last_error(), im_ninit);
    gy_shutdown();
    CHECK_G(im_nuninit == 1, "after a failed CoCreateInstance: %d CoUninitialize by gy_shutdown, want 1", im_nuninit);
    if (g_long) {                              /* --long: what 100 loads cost */
        LARGE_INTEGER f, t0, t1; int k;
        if (!open_at(64, 64)) goto out;
        QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
        for (k = 0; k < 100; k++) gy_image_free(gy_image_load_mem(im_png, (int)sizeof im_png));
        QueryPerformanceCounter(&t1);
        LOG("100 loads: %.1f ms; ", (double)(t1.QuadPart - t0.QuadPart) * 1000 / (double)f.QuadPart);
        gy_shutdown();
    }
    if (!open_at(64, 64)) goto out;
    gy_begin(); gy_end();
    LOG("COM: started once on a bare thread and given back by gy_shutdown, left alone in the app's MTA, S_FALSE given back at once in the app's STA; both failures say why; ");
    ok = 1;
out:
    if (gy__wic_thread) gy_shutdown();
    gy__wic_os = im_real;
    return ok;
}

/* --- im_clip: GUICy's own clipboard off screen: a picture out and in, exact for every alpha -------------- */
static uint32_t im_big[256 * 256];
static int t_im_clip(void) {
    int a, b, x, y;
    if (!open_at(64, 64)) return 0;
    gy_clipboard_set("");
    gy__c.error[0] = 0;
    CHECK(!gy_clipboard_image_get() && !gy_last_error()[0], "an empty clipboard gave a picture or an error (%s)", gy_last_error());
    CHECK(!gy_clipboard_image_set(0) && !gy_clipboard_image_set(77) && !gy_clipboard_image_set(GY__IMAGES) && !strcmp(gy_last_error(), "gy_clipboard_image_set: no such image"), "a bad id: \"%s\"", gy_last_error());
    /* every premultiplied pair: alpha x, colour y (kept under the alpha), and two more channels under the same alpha */
    for (y = 0; y < 256; y++)
        for (x = 0; x < 256; x++) {
            uint32_t c = (uint32_t)(y <= x ? y : x), d = (uint32_t)x - c;
            im_big[y * 256 + x] = (uint32_t)x << 24 | c << 16 | d << 8 | (uint32_t)(x * y % (x + 1));
        }
    a = gy_image_make(256, 256, im_big, GY_FMT_BGRA_PM);
    CHECK(a > 0 && gy_clipboard_image_set(a), "the copy: %s", gy_last_error());
    CHECK(!gy_clipboard_get()[0], "the text clipboard is not empty after a picture was copied");
    b = gy_clipboard_image_get();
    CHECK(b > 0 && b != a && im_same(a, b), "the picture pasted back differs from the one copied (%s)", gy_last_error());
    gy_image_free(b);
    gy_image_free(a);                          /* the clipboard holds its own copy */
    b = gy_clipboard_image_get();
    CHECK(b > 0 && gy__c.img[b].w == 256 && !memcmp(gy__c.img[b].px, im_big, sizeof im_big), "the picture is gone with the image it was copied from");
    gy_image_free(b);
    a = gy_image_make(3, 2, im_png_rgba, GY_FMT_RGBA);   /* a second copy replaces the first; 3 x 2 is not square */
    CHECK(gy_clipboard_image_set(a) && (b = gy_clipboard_image_get()) > 0 && im_same(a, b), "the 3 x 2 picture");
    gy_image_free(a); gy_image_free(b);
    gy_clipboard_set("text now");
    CHECK(!gy_clipboard_image_get() && !strcmp(gy_clipboard_get(), "text now"), "a copied text did not replace the picture");
    gy_begin(); gy_end();
    LOG("off screen: none, a bad id, 65,536 alpha and colour pairs out and in bit for bit, a copy of its own, text and picture replace each other; ");
    return 1;
}

/* --- im_clip_win: the window path through the stand-ins, and other programs' DIBs ------------------------ */
static char imc_log[64];
static HGLOBAL imc_set, imc_give;
static UINT imc_fmt_set, imc_fmt_get;
static BOOL WINAPI imc_open(HWND h) { (void)h; strcat(imc_log, "o"); return TRUE; }
static BOOL WINAPI imc_close(void) { strcat(imc_log, "c"); return TRUE; }
static BOOL WINAPI imc_empty(void) { strcat(imc_log, "e"); return TRUE; }
static HANDLE WINAPI imc_get(UINT f) { strcat(imc_log, "g"); imc_fmt_get = f; return f == CF_DIBV5 ? imc_give : NULL; }
static HANDLE WINAPI imc_setf(UINT f, HANDLE g) { strcat(imc_log, "s"); imc_fmt_set = f; if (imc_set) GlobalFree(imc_set); imc_set = g; return g; }
/* the paste of a block of n bytes, as another program would have left it (the fake window is on only for the call) */
static int imc_paste(const void *p, size_t n) {
    HWND hk = gy__c.hwnd;
    int img;
    void *q;
    imc_give = GlobalAlloc(GMEM_MOVEABLE, n);
    q = GlobalLock(imc_give); memcpy(q, p, n); GlobalUnlock(imc_give);
    gy__c.hwnd = (HWND)(INT_PTR)1;
    img = gy_clipboard_image_get();
    gy__c.hwnd = hk;
    GlobalFree(imc_give); imc_give = NULL;
    return img;
}
static void imc_u32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
/* a DIB header of hs bytes at p (512 bytes zeroed first); returns hs */
static int imc_head(unsigned char *p, int hs, int w, int h, int bits, uint32_t comp, uint32_t used) {
    memset(p, 0, 512);
    imc_u32(p, (uint32_t)hs); imc_u32(p + 4, (uint32_t)w); imc_u32(p + 8, (uint32_t)h); p[12] = 1; p[14] = (unsigned char)bits;
    imc_u32(p + 16, comp); imc_u32(p + 32, used);
    return hs;
}
static int imc_is(int img, int w, int h, const uint32_t *want) {
    int ok = img > 0 && gy__c.img[img].w == w && gy__c.img[img].h == h && !memcmp(gy__c.img[img].px, want, (size_t)w * (size_t)h * 4);
    if (img > 0 && !ok) LOG("(got %d x %d, first pixels %08x %08x) ", gy__c.img[img].w, gy__c.img[img].h, gy__c.img[img].px[0], gy__c.img[img].px[gy__c.img[img].w * gy__c.img[img].h > 1 ? 1 : 0]);
    if (img <= 0) LOG("(%s) ", gy_last_error());
    if (img > 0) gy_image_free(img);
    return ok;
}
static int t_im_clip_win(void) {
    static const uint32_t four[4] = { 0xFF112233u, 0xFF445566u, 0xFF778899u, 0xFFAABBCCu };   /* the top row, then the bottom row */
    static const uint32_t pm[4] = { 0x80402010u, 0xFF445566u, 0x00000000u, 0x01010100u };     /* case 3's pixels, premultiplied */
    static const uint32_t pal3[3] = { 0xFF0000FFu, 0xFF00FF00u, 0xFFFF0000u };
    gy__os_t keep = gy__os;
    HWND hk;
    unsigned char d[512];
    uint32_t want[32];
    int a, b, ok = 0, n, i;
    if (!open_at(64, 64)) return 0;
    gy__os.clip_open = imc_open; gy__os.clip_close = imc_close; gy__os.clip_empty = imc_empty; gy__os.clip_get = imc_get; gy__os.clip_set = imc_setf;
    imc_set = imc_give = NULL; imc_log[0] = 0; imc_fmt_set = imc_fmt_get = 0;
    hk = gy__c.hwnd;
    /* the copy: open, empty, set CF_DIBV5, close; a 124-byte V5 header, 32 bits with masks, bottom-up, straight alpha */
    a = gy_image_make(3, 2, im_png_rgba, GY_FMT_RGBA);
    gy__c.hwnd = (HWND)(INT_PTR)1;
    b = gy_clipboard_image_set(a);
    gy__c.hwnd = hk;
    CHECK_G(b && !strcmp(imc_log, "oesc") && imc_fmt_set == CF_DIBV5 && imc_set, "the copy's calls were \"%s\" with format %u, want open, empty, set, close with CF_DIBV5", imc_log, imc_fmt_set);
    CHECK_G(!gy__c.clip_dib, "the window path also kept an off-screen copy");
    {   const BITMAPV5HEADER *v = (const BITMAPV5HEADER *)GlobalLock(imc_set);
        const unsigned char *px = (const unsigned char *)(v + 1);
        CHECK_G(GlobalSize(imc_set) == 124 + 24 && v->bV5Size == 124 && v->bV5Width == 3 && v->bV5Height == 2 && v->bV5Planes == 1 && v->bV5BitCount == 32
                && v->bV5Compression == BI_BITFIELDS && v->bV5SizeImage == 24 && v->bV5RedMask == 0x00FF0000u && v->bV5GreenMask == 0x0000FF00u
                && v->bV5BlueMask == 0x000000FFu && v->bV5AlphaMask == 0xFF000000u && v->bV5CSType == 0x73524742u, "the V5 header is wrong (size %lu, block %lu)", (unsigned long)v->bV5Size, (unsigned long)GlobalSize(imc_set));
        /* the bottom row comes first: (200,100,50,77) as B G R A, straight again from its premultiplied (60,30,15): 199, 99, 50;
           then the top row: its second pixel (0,255,0,128) straight, its third 0 */
        CHECK_G(px[0] == 50 && px[1] == 99 && px[2] == 199 && px[3] == 77 && px[14] == 255 && px[15] == 255 && px[16] == 0 && px[17] == 255 && px[18] == 0 && px[19] == 128, "the block's pixels are not bottom-up straight BGRA (%d %d %d %d)", px[0], px[1], px[2], px[3]);
        CHECK_G(px[20] == 0 && px[21] == 0 && px[22] == 0 && px[23] == 0, "a pixel of alpha 0 is not written as 0");
        GlobalUnlock(imc_set);
    }
    /* the paste of that block: open, get CF_DIBV5, close; the same image */
    imc_give = imc_set; imc_log[0] = 0;
    gy__c.hwnd = (HWND)(INT_PTR)1;
    b = gy_clipboard_image_get();
    gy__c.hwnd = hk;
    imc_give = NULL;
    CHECK_G(!strcmp(imc_log, "ogc") && imc_fmt_get == CF_DIBV5 && im_same(a, b), "the paste's calls were \"%s\", image %d (%s)", imc_log, b, gy_last_error());
    gy_image_free(a); gy_image_free(b);
    gy__c.error[0] = 0; imc_log[0] = 0;
    gy__c.hwnd = (HWND)(INT_PTR)1;
    b = gy_clipboard_image_get();                       /* no picture there: 0, closed again, no error */
    gy__c.hwnd = hk;
    CHECK_G(!b && !strcmp(imc_log, "ogc") && !gy_last_error()[0], "a clipboard without a picture: %d, \"%s\", \"%s\"", b, imc_log, gy_last_error());
    /* other programs' blocks. 1: a BITMAPINFOHEADER, 24 bits, bottom-up, rows padded to 4 bytes */
    n = imc_head(d, 40, 2, 2, 24, BI_RGB, 0);
    memcpy(d + n, "\x99\x88\x77\xCC\xBB\xAA\0\0" "\x33\x22\x11\x66\x55\x44\0\0", 16);
    CHECK_G(imc_is(imc_paste(d, (size_t)n + 16), 2, 2, four), "24 bits bottom-up");
    /* 2: what Windows makes from a CF_BITMAP or a CF_DIB with masks: a V5 header, BI_BITFIELDS, no alpha mask, and
       the three masks again after the header; the pixels start 12 bytes later (read at 124 they come out shifted) */
    imc_head(d, 124, 2, 2, 32, BI_BITFIELDS, 0);
    imc_u32(d + 40, 0x00FF0000u); imc_u32(d + 44, 0x0000FF00u); imc_u32(d + 48, 0x000000FFu);
    imc_u32(d + 124, 0x00FF0000u); imc_u32(d + 128, 0x0000FF00u); imc_u32(d + 132, 0x000000FFu);
    imc_u32(d + 136, 0x00778899u); imc_u32(d + 140, 0x00AABBCCu); imc_u32(d + 144, 0x00112233u); imc_u32(d + 148, 0x00445566u);
    CHECK_G(imc_is(imc_paste(d, 152), 2, 2, four), "Windows' own V5 block with the masks repeated");
    /* 3: a V5 header with an alpha mask, top-down (a negative height), straight alpha: premultiplied as gy_image_make does */
    imc_head(d, 124, 2, -2, 32, BI_BITFIELDS, 0);
    imc_u32(d + 40, 0x00FF0000u); imc_u32(d + 44, 0x0000FF00u); imc_u32(d + 48, 0x000000FFu); imc_u32(d + 52, 0xFF000000u);
    imc_u32(d + 124, 0x80804020u); imc_u32(d + 128, 0xFF445566u); imc_u32(d + 132, 0x00FFFFFFu); imc_u32(d + 136, 0x01FF8000u);
    CHECK_G(imc_is(imc_paste(d, 140), 2, 2, pm), "V5 with alpha, top-down");
    /* 4: 32 bits BI_RGB under a plain header: the fourth byte is not alpha */
    imc_head(d, 40, 2, 2, 32, BI_RGB, 0);
    imc_u32(d + 40, 0x00778899u); imc_u32(d + 44, 0x12AABBCCu); imc_u32(d + 48, 0x00112233u); imc_u32(d + 52, 0x7F445566u);
    CHECK_G(imc_is(imc_paste(d, 56), 2, 2, four), "32 bits BI_RGB");
    /* 5: an alpha mask with every alpha 0 (some screen shots): opaque */
    imc_head(d, 124, 2, 2, 32, BI_BITFIELDS, 0);
    imc_u32(d + 40, 0x00FF0000u); imc_u32(d + 44, 0x0000FF00u); imc_u32(d + 48, 0x000000FFu); imc_u32(d + 52, 0xFF000000u);
    imc_u32(d + 124, 0x00778899u); imc_u32(d + 128, 0x00AABBCCu); imc_u32(d + 132, 0x00112233u); imc_u32(d + 136, 0x00445566u);
    CHECK_G(imc_is(imc_paste(d, 140), 2, 2, four), "an alpha channel of all 0");
    /* 6: 8 bits with a colour table of 3 (blue, green, red), 3 x 1 */
    imc_head(d, 40, 3, 1, 8, BI_RGB, 3);
    imc_u32(d + 40, 0x000000FFu); imc_u32(d + 44, 0x0000FF00u); imc_u32(d + 48, 0x00FF0000u);
    d[52] = 0; d[53] = 1; d[54] = 2; d[55] = 0;
    CHECK_G(imc_is(imc_paste(d, 56), 3, 1, pal3), "8 bits with a colour table");
    /* 7: 1 bit, 10 x 1: 1010 0000 11 */
    imc_head(d, 40, 10, 1, 1, BI_RGB, 0);
    imc_u32(d + 40, 0x00000000u); imc_u32(d + 44, 0x00FFFFFFu);
    d[48] = 0xA0; d[49] = 0xC0; d[50] = d[51] = 0;
    for (i = 0; i < 10; i++) want[i] = (0xA0C0u >> (15 - i) & 1) ? 0xFFFFFFFFu : 0xFF000000u;
    CHECK_G(imc_is(imc_paste(d, 52), 10, 1, want), "1 bit");
    /* 8: 4 bits, 3 x 1, 16 colours of which 1, 2 and 15 are used */
    imc_head(d, 40, 3, 1, 4, BI_RGB, 0);
    imc_u32(d + 40 + 4, 0x000000FFu); imc_u32(d + 40 + 8, 0x0000FF00u); imc_u32(d + 40 + 60, 0x00FF0000u);
    d[104] = 0x12; d[105] = 0xF0; d[106] = d[107] = 0;
    CHECK_G(imc_is(imc_paste(d, 108), 3, 1, pal3), "4 bits");
    /* 9: 16 bits 5-6-5 with its masks after a plain header: red, green, blue at full, and a mid grey */
    imc_head(d, 40, 4, 1, 16, BI_BITFIELDS, 0);
    imc_u32(d + 40, 0xF800u); imc_u32(d + 44, 0x07E0u); imc_u32(d + 48, 0x001Fu);
    d[52] = 0x00; d[53] = 0xF8; d[54] = 0xE0; d[55] = 0x07; d[56] = 0x1F; d[57] = 0x00; d[58] = 0x10; d[59] = 0x84;
    want[0] = 0xFFFF0000u; want[1] = 0xFF00FF00u; want[2] = 0xFF0000FFu;
    want[3] = 0xFF000000u | (16u * 255 / 31) << 16 | (32u * 255 / 63) << 8 | (16u * 255 / 31);
    CHECK_G(imc_is(imc_paste(d, 60), 4, 1, want), "16 bits 5-6-5");
    /* 10: 16 bits BI_RGB is 5-5-5 */
    imc_head(d, 40, 2, 1, 16, BI_RGB, 0);
    d[40] = 0x00; d[41] = 0x7C; d[42] = 0xFF; d[43] = 0x7F;
    want[0] = 0xFFFF0000u; want[1] = 0xFFFFFFFFu;
    CHECK_G(imc_is(imc_paste(d, 44), 2, 1, want), "16 bits 5-5-5");
    /* refused, each with a text and no image left behind: RLE, a block cut short, an OS/2 header, too large, 0 wide */
    {   static const struct { int hs, w, h, bits; uint32_t comp; int size; const char *what; } R[6] = {
            { 40, 2, 2, 8, BI_RLE8, 300, "RLE" }, { 40, 2, 2, 32, BI_RGB, 55, "cut short" }, { 12, 2, 2, 24, BI_RGB, 100, "an OS/2 header" },
            { 40, 20000, 1, 32, BI_RGB, 400, "20000 wide" }, { 40, 0, 2, 32, BI_RGB, 400, "0 wide" }, { 40, 2, 2, 24, BI_BITFIELDS, 400, "masks on 24 bits" } };
        for (i = 0; i < 6; i++) {
            imc_head(d, R[i].hs, R[i].w, R[i].h, R[i].bits, R[i].comp, 0);
            gy__c.error[0] = 0;
            a = imc_paste(d, (size_t)R[i].size);
            CHECK_G(!a && !strncmp(gy_last_error(), "gy_clipboard_image_get: ", 15), "%s was not refused (%d, \"%s\")", R[i].what, a, gy_last_error());
        }
        gy__c.error[0] = 0;
        a = imc_paste(d, 20);
        CHECK_G(!a && gy_last_error()[0], "a 20-byte block was not refused");
    }
    for (i = 1; i < GY__IMAGES; i++) CHECK_G(!gy__c.img[i].px, "image slot %d is still taken", i);
    gy_begin(); gy_end();
    LOG("with a window: the copy is open, empty, set CF_DIBV5, close, a V5 block of 124 + 4wh bytes; 10 kinds of DIB read to the pixel, 7 refused; ");
    ok = 1;
out:
    gy__c.hwnd = hk;
    if (imc_set) { GlobalFree(imc_set); imc_set = NULL; }
    gy__os = keep;
    return ok;
}

/* --- im_table_copy: Ctrl+C on a table's rows: the selected rows, the columns shown, tab-separated -------- */
static char imt_want[4096];
static void imt_line(int d) {                   /* data row d as w1_row writes it, the shown columns only */
    char f[5][48];
    int k, first = 1;
    snprintf(f[0], 48, "row %08d", d); snprintf(f[1], 48, "%08d", d); snprintf(f[2], 48, "t%02d", d % 100);
    snprintf(f[3], 48, "2026-%02d-%02d", d % 12 + 1, d % 28 + 1); snprintf(f[4], 48, "note %08d", d);
    if (W1.checks) f[2][0] = 0;
    if (W1.list) { snprintf(imt_want + strlen(imt_want), 64, "item %08d\n", d); return; }
    for (k = 0; k < 5; k++) if (W1B.w[k]) { snprintf(imt_want + strlen(imt_want), 64, "%s%s", first ? "" : "\t", f[k]); first = 0; }
    strcat(imt_want, "\n");
}
static gy_table imt_t;
static gy_column imt_cols[2];
static void imt_scene(void) {
    int i;
    gy_begin();
    gy_table_begin("tc", &imt_t, 0);
    for (i = imt_t.first; i <= imt_t.last; i++) {
        gy_table_row(i);
        gy_table_text("%s", i ? "two\nlines" : "a\tb");
        if (i) gy_table_text("%s", "caf\xC3\xA9");   /* row 0 leaves its second cell out */
    }
    gy_table_end();
    gy_end();
}
static int t_im_table_copy(void) {
    uint64_t h0, h1;
    int nshown = 0, k, f0, l0;
    if (!w1_open(360, 300, 1, 1000, GY_TABLE_MULTI)) return 0;
    w1_focus_body();
    for (k = 0; k < 5; k++) nshown += W1B.w[k] != 0;
    CHECK(nshown >= 2 && nshown < 5, "the scene must show some columns and hide some: %d of 5 show", nshown);
    gy_clipboard_set("before");
    w1_key(GY_MOD_CTRL, 'C');                  /* nothing selected: the clipboard is left alone */
    CHECK(!strcmp(gy_clipboard_get(), "before"), "Ctrl+C with no row selected changed the clipboard to \"%s\"", gy_clipboard_get());
    w1_sel[2] = w1_sel[5] = w1_sel[900] = 1;   /* two rows on screen, one far below */
    frames(w1_scene, 2);
    h0 = frame_hash(); f0 = W1.t.first; l0 = W1.t.last;
    CHECK(l0 < 900, "row 900 is on screen (last %d)", l0);
    gy__c.error[0] = 0;
    key(w1_scene, GY_MOD_CTRL, 'C');
    imt_want[0] = 0; imt_line(2); imt_line(5); imt_line(900);
    CHECK(!strcmp(gy_clipboard_get(), imt_want), "3 rows, %d columns: the clipboard is \"%s\", want \"%s\"", nshown, gy_clipboard_get(), imt_want);
    h1 = frame_hash();
    CHECK(W1.t.first == f0 && W1.t.last == l0, "right after the copy's frame first..last is %d..%d, want the rows on screen %d..%d", W1.t.first, W1.t.last, f0, l0);
    w1_settle(); frames(w1_scene, 1);
    CHECK(h1 == h0 && frame_hash() == h0, "the copy changed the picture");
    CHECK(W1.t.first == f0 && W1.t.last == l0 && !gy_last_error()[0], "after the copy first..last is %d..%d, was %d..%d (%s)", W1.t.first, W1.t.last, f0, l0, gy_last_error());
    CHECK(w1_sel[2] && w1_sel[5] && w1_sel[900] && w1_nsel(1000) == 3, "the copy changed the selection");
    /* a reversed order: display order, so data row 900 comes first; a check-box column has no text */
    w1_reverse(1); W1.checks = 1;
    frames(w1_scene, 2);
    w1_key(GY_MOD_CTRL, 'C');
    imt_want[0] = 0; imt_line(900); imt_line(5); imt_line(2);
    CHECK(!strcmp(gy_clipboard_get(), imt_want), "reversed, with check boxes: \"%s\", want \"%s\"", gy_clipboard_get(), imt_want);
    w1_reverse(0); W1.checks = 0;
    /* Ctrl+A, Ctrl+C: all 1000 rows, each once */
    w1_key(GY_MOD_CTRL, 'A'); w1_key(GY_MOD_CTRL, 'C');
    {   const char *s = gy_clipboard_get(), *p;
        int lines = 0;
        for (p = s; *p; p++) lines += *p == '\n';
        imt_want[0] = 0; imt_line(0);
        CHECK(lines == 1000 && !strncmp(s, imt_want, strlen(imt_want)) && strstr(s, "row 00000999"), "Ctrl+A, Ctrl+C gave %d lines", lines);
    }
    /* a gy_list: its callback's text */
    gy_shutdown();
    if (!w1_open(360, 300, 1, 1000, GY_TABLE_MULTI)) return 0;
    W1.t.cols = NULL; W1.t.ncols = 0; W1.t.frozen = 0; W1.list = 1;
    frames(w1_scene, 2);
    w1_focus_body();
    w1_sel[0] = w1_sel[700] = 1;
    w1_key(GY_MOD_CTRL, 'C');
    imt_want[0] = 0; imt_line(0); imt_line(700);
    CHECK(!strcmp(gy_clipboard_get(), imt_want), "a list: \"%s\", want \"%s\"", gy_clipboard_get(), imt_want);
    /* without GY_TABLE_MULTI: the cursor row; no cursor: nothing */
    gy_shutdown();
    if (!w1_open(360, 300, 1, 1000, 0)) return 0;
    w1_focus_body();
    gy_clipboard_set("before");
    w1_key(GY_MOD_CTRL, 'C');
    CHECK(!strcmp(gy_clipboard_get(), "before"), "no cursor: the clipboard changed");
    W1.t.cursor = 400;                         /* (off screen: the view is at the top) */
    w1_key(GY_MOD_CTRL, 'C');
    imt_want[0] = 0; imt_line(400);
    CHECK(!strcmp(gy_clipboard_get(), imt_want), "the cursor row: \"%s\", want \"%s\"", gy_clipboard_get(), imt_want);
    gy_clipboard_set("before");
    gy__c.kfocus = 0; frames(w1_scene, 1);
    w1_key(GY_MOD_CTRL, 'C');
    CHECK(!strcmp(gy_clipboard_get(), "before"), "Ctrl+C without the keys on the rows copied");
    /* a tab or a line break inside a cell is a space; a row with fewer cells still has every tab */
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    imt_cols[0] = (gy_column){ "A", 100, 0, 100, 0 }; imt_cols[1] = (gy_column){ "B", 100, 0, 100, 0 };
    gy_table_init(&imt_t, imt_cols, 2, 2, 0);
    gy_input_mouse(-100, -100);
    frames(imt_scene, 2);
    gy__c.kfocus = gy__id("tc") ^ 0xB0D1u; gy__c.kvis = 1;
    imt_t.cursor = 0; frames(imt_scene, 1);
    key(imt_scene, GY_MOD_CTRL, 'C');
    CHECK(!strcmp(gy_clipboard_get(), "a b\t\n"), "a tab in a cell: \"%s\"", gy_clipboard_get());
    imt_t.cursor = 1; frames(imt_scene, 1);
    key(imt_scene, GY_MOD_CTRL, 'C');
    CHECK(!strcmp(gy_clipboard_get(), "two lines\tcaf\xC3\xA9\n"), "a line break in a cell: \"%s\"", gy_clipboard_get());
    LOG("Ctrl+C: nothing selected, 3 rows (one off screen) of the %d shown columns, the picture unchanged, a reversed order, a check-box column, all 1000, a list, the cursor row, tabs in cells; ", nshown);
    return 1;
}
/* gy_image_pixels: the pixels out in each format; straight alpha that gives the same image back; the errors */
static int t_im_pixels(void) {
    static const unsigned char rgba[4 * 4] = { 255, 0, 0, 255,  10, 200, 30, 128,  0, 0, 255, 0,  77, 66, 55, 1 };
    unsigned char out[4 * 4], again[4 * 4], pm[4 * 4];
    int img, img2;
    gy_shutdown();
    img = gy_image_make(2, 2, rgba, GY_FMT_RGBA);
    CHECK(img > 0, "gy_image_make: %s", gy_last_error());
    CHECK(gy_image_pixels(img, out, GY_FMT_RGBA) == 1, "RGBA out: %s", gy_last_error());
    CHECK(!memcmp(out, rgba, 4) && out[7] == 128, "the opaque pixel came out as %u,%u,%u,%u, the half one's alpha %u", out[0], out[1], out[2], out[3], out[7]);
    CHECK(!out[8] && !out[9] && !out[10] && !out[11] && out[15] == 1, "the 0-alpha pixel is not 0, or alpha 1 changed");
    img2 = gy_image_make(2, 2, out, GY_FMT_RGBA);
    CHECK(img2 > 0 && gy_image_pixels(img2, again, GY_FMT_BGRA_PM) && gy_image_pixels(img, pm, GY_FMT_BGRA_PM) && !memcmp(again, pm, sizeof pm), "RGBA out and in again is another image");
    CHECK(gy_image_pixels(img, out, GY_FMT_BGRA) == 1, "BGRA out");
    CHECK(out[0] == 0 && out[2] == 255 && out[3] == 255, "BGRA: the red pixel came out as %u,%u,%u,%u", out[0], out[1], out[2], out[3]);
    CHECK(!gy_image_pixels(img, NULL, GY_FMT_RGBA) && !gy_image_pixels(99, out, GY_FMT_RGBA) && !gy_image_pixels(img, out, 7), "a bad call gave 1");
    CHECK(strstr(gy_last_error(), "gy_image_pixels") != NULL, "no error said: \"%s\"", gy_last_error());
    gy_image_free(img); gy_image_free(img2);
    LOG("RGBA, BGRA, BGRA_PM out; out and in again is the same image; bad calls 0 with an error; ");
    return 1;
}

/* gy_image of no image (a load that failed): gy_last_rect is its own box, not the widget before it */
static int t_im_missing_rect(void) {
    gy_rect b, m, d;
    gy_shutdown();
    if (!open_at(300, 200)) return 0;
    gy_begin();
    gy_button("Before");
    b = gy_last_rect();
    gy_image(0, 40, 30);
    m = gy_last_rect();
    gy_image(0, GY_IMG_DEVICE_PX, GY_IMG_DEVICE_PX);
    d = gy_last_rect();
    gy_end();
    CHECK(m.y > b.y && m.w == 40 && m.h == 30, "no image, 40 x 30: last rect %g,%g %gx%g (the button's %g,%g)", m.x, m.y, m.w, m.h, b.x, b.y);
    CHECK(d.y > m.y && d.w == 0 && d.h == 0, "no image, its own pixels: last rect %g,%g %gx%g", d.x, d.y, d.w, d.h);
    LOG("a missing image's box is the last rect (40 x 30, and 0 x 0 at its own pixels); ");
    return 1;
}

#define IMAGES_TEST_ROWS \
    { "im_missing_rect", t_im_missing_rect, 1 }, \
    { "im_pixels", t_im_pixels, 1 }, \
    { "im_load_mem", t_im_load_mem, 1 }, \
    { "im_load_file", t_im_load_file, 1 }, \
    { "im_com", t_im_com, 1 }, \
    { "im_clip", t_im_clip, 1 }, \
    { "im_clip_win", t_im_clip_win, 1 }, \
    { "im_table_copy", t_im_table_copy, 1 },
