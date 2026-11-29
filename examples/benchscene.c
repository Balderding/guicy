/* benchscene - the benchmark scene (examples/demo.c until 2026-11-29): a small GUICy window. It sleeps until there is input, and redraws only what changed.
   Used by tools/baseline.py to measure GUICy the same way as the Nuklear apps (hidden desktop).
   With GY_STATS_FILE set, a line of GUICy's counters is appended to that file after every gy_end
   (and one more when the window closes), so tools/speed_rounds.py can count frames over an idle spell. */
#define GUICY_IMPLEMENTATION
#include "../guicy.h"

static HANDLE stats_file = INVALID_HANDLE_VALUE;

static void put_num(char *b, int *n, const char *name, unsigned long long v) {
    char d[24];
    int k = 0;
    while (*name) b[(*n)++] = *name++;
    do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[(*n)++] = d[--k];
}

static void stats_line(void) {
    gy_stats s;
    char b[256];
    int n = 0;
    DWORD wrote;
    if (stats_file == INVALID_HANDLE_VALUE) return;
    s = gy_get_stats();
    put_num(b, &n, "t=", GetTickCount64());
    put_num(b, &n, " frames=", (unsigned)s.frames);
    put_num(b, &n, " drawn=", (unsigned)s.frames_drawn);
    put_num(b, &n, " presents=", (unsigned)s.presents);
    put_num(b, &n, " moves=", (unsigned)s.moves);
    put_num(b, &n, " skipped=", (unsigned)s.moves_skipped);
    put_num(b, &n, " leaves=", (unsigned)s.leaves);
    b[n++] = '\r'; b[n++] = '\n';
    WriteFile(stats_file, b, (DWORD)n, &wrote, NULL);
}

int main(void) {
    static const float three[3] = { 160, 160, -1 }, two[2] = { 0.5f, -1 };
    int clicks = 0, pixel = 0, tex = 1, size = 1, i;
    WCHAR path[MAX_PATH];
    DWORD np = GetEnvironmentVariableW(L"GY_STATS_FILE", path, MAX_PATH);
    if (np && np < MAX_PATH)
        stats_file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!gy_open(&(gy_desc){ .title = "GUICy demo", .w = 1540, .h = 950, .min_w = 640, .min_h = 400 })) return 1;
    while (gy_frame()) {
        gy_text("GUICy %s, kernels: %s.  Clicks: %d", GUICY_VERSION, gy_isa_name(), clicks);
        gy_row(3, three);
        if (gy_button("Build")) clicks++;
        if (gy_button("Stop")) clicks = 0;
        gy_button("Open folder");
        gy_row(2, two);
        gy_check("Pixel look", &pixel);
        gy_check("Textures", &tex);
        gy_row(3, three);
        if (gy_select("Small", size == 0)) size = 0;
        if (gy_select("Medium", size == 1)) size = 1;
        if (gy_select("Large", size == 2)) size = 2;
        gy_row(0, NULL);
        for (i = 0; i < 20; i++) gy_text("Line %d of a longer panel of text, to give the renderer something to skip.", i + 1);
        gy_end();                              /* the same work gy_frame does at its top; here, so a line follows every gy_end */
        stats_line();
    }
    stats_line();                              /* the exit line */
    if (stats_file != INVALID_HANDLE_VALUE) CloseHandle(stats_file);
    gy_shutdown();
    return 0;
}
