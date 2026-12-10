/* gyl_shot.h - the picture of a layout without a window, the same way in gylayout and in the program
   built from its generated C (tools/gylayout/gate_host.c), so the two pictures can be compared byte
   for byte. Include it after guicy.h (with the implementation) and <stdio.h>, <stdlib.h>, <string.h>.
   Paths are UTF-8: main() takes its argv from gyl_utf8_argv (CommandLineToArgvW: shell32, which MinGW links
   by default). */

/* the frames: off screen at a fixed scale, the mouse outside, a fixed clock, four frames (an items
   row measures its widths on the frame before, a split its panes) */
static int gyl_shot_frames(int w, int h, float scale, void (*setup)(void *u), void (*frame)(void *u), void *u) {
    int i;
    if (!gy_offscreen(w, h)) return 0;
    gy_scale_mode(GY_SCALE_FIXED);
    gy_scale_set(scale);
    setup(u);
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    for (i = 0; i < 4; i++) { gy_begin(); frame(u); gy_end(); }
    return 1;
}

#include <shellapi.h>

/* the command line as UTF-8 (argv is in the ANSI code page, which can't hold every file name); NULL if it fails */
static char **gyl_utf8_argv(int *argc) {
    static char *out[64];
    static char buf[64][MAX_PATH * 3];
    int n, i;
    wchar_t **wa = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!wa) return NULL;
    if (n > 64) n = 64;
    for (i = 0; i < n; i++) { if (!WideCharToMultiByte(CP_UTF8, 0, wa[i], -1, buf[i], (int)sizeof buf[i], NULL, NULL)) buf[i][0] = 0; out[i] = buf[i]; }
    LocalFree(wa);
    *argc = n;
    return out;
}
/* fopen of a UTF-8 path (fopen itself reads the ANSI code page: a name like t\u00EBst.png came out garbled) */
static FILE *gyl_fopen_utf8(const char *path, const wchar_t *mode) {
    wchar_t w[MAX_PATH * 2];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, w, (int)(sizeof w / sizeof w[0]))) return NULL;
    return _wfopen(w, mode);
}

/* a PNG writer (stored deflate: no compression, but a valid PNG; the same bytes for the same pixels) */
static uint32_t gyl_crc_table[256];
static uint32_t gyl_crc(uint32_t c, const unsigned char *p, size_t n) {
    size_t i;
    if (!gyl_crc_table[1]) {
        uint32_t k, v; int j;
        for (k = 0; k < 256; k++) { v = k; for (j = 0; j < 8; j++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; gyl_crc_table[k] = v; }
    }
    for (i = 0; i < n; i++) c = gyl_crc_table[(c ^ p[i]) & 255] ^ (c >> 8);
    return c;
}
static void gyl_be32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16); p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v; }
static void gyl_chunk(FILE *f, const char *type, const unsigned char *data, uint32_t n) {
    unsigned char b[4];
    uint32_t c = gyl_crc(0xFFFFFFFFu, (const unsigned char *)type, 4);
    c = gyl_crc(c, data, n) ^ 0xFFFFFFFFu;
    gyl_be32(b, n); fwrite(b, 1, 4, f); fwrite(type, 1, 4, f); if (n) fwrite(data, 1, n, f);
    gyl_be32(b, c); fwrite(b, 1, 4, f);
}
static int gyl_write_png(const char *path, const uint32_t *px, int w, int h) {   /* path: UTF-8 */
    size_t row = (size_t)w * 3 + 1, raw = row * (size_t)h, blocks = raw / 65535 + 1, at = 0, done = 0, x, y;
    unsigned char *z = (unsigned char *)malloc(raw + blocks * 5 + 6), *r = (unsigned char *)malloc(raw), hdr[13];
    uint32_t s1 = 1, s2 = 0;
    FILE *f;
    int ok;
    if (!z || !r) { free(z); free(r); return 0; }
    for (y = 0; y < (size_t)h; y++) {          /* filter 0, then R G B (the frame is 0xAARRGGBB, opaque) */
        r[y * row] = 0;
        for (x = 0; x < (size_t)w; x++) {
            uint32_t p = px[y * (size_t)w + x];
            r[y * row + 1 + x * 3] = (unsigned char)(p >> 16); r[y * row + 2 + x * 3] = (unsigned char)(p >> 8); r[y * row + 3 + x * 3] = (unsigned char)p;
        }
    }
    z[at++] = 0x78; z[at++] = 0x01;            /* zlib header */
    while (done < raw) {
        size_t n = raw - done > 65535 ? 65535 : raw - done;
        z[at++] = done + n == raw; z[at++] = (unsigned char)n; z[at++] = (unsigned char)(n >> 8);
        z[at++] = (unsigned char)~n; z[at++] = (unsigned char)(~n >> 8);
        memcpy(z + at, r + done, n); at += n; done += n;
    }
    for (x = 0; x < raw; x++) { s1 = (s1 + r[x]) % 65521; s2 = (s2 + s1) % 65521; }
    gyl_be32(z + at, s2 << 16 | s1); at += 4;
    gyl_be32(hdr, (uint32_t)w); gyl_be32(hdr + 4, (uint32_t)h);
    hdr[8] = 8; hdr[9] = 2; hdr[10] = hdr[11] = hdr[12] = 0;   /* 8-bit RGB */
    f = gyl_fopen_utf8(path, L"wb");
    if (f) {
        fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
        gyl_chunk(f, "IHDR", hdr, 13); gyl_chunk(f, "IDAT", z, (uint32_t)at); gyl_chunk(f, "IEND", NULL, 0);
        ok = fclose(f) == 0;
    } else ok = 0;
    free(z); free(r);
    return ok;
}
