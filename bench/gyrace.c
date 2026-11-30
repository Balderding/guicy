/* gyrace - the race of G1 (plans/g1.md 4.3): the CPU renderer, the GPU, and the hybrid, on the same frames.
   Grown from bench/gyspike.c's idea, with GUICy's own GPU renderer (GUICY_GPU) instead of the spike's.

   gyrace [runs]   runs itself again on a desktop of its own (never the user's), then prints a table

   For each resolution (1540x950, 1920x1080, 2560x1440) and case (hover, typing, slider, scroll, full
   redraw, zoom, a large image scaled smooth, a grid of 200 icons scrolling) it opens a GUICy window with
   each renderer (CPU, GPU = every frame on the GPU in mode P, hybrid P, hybrid C, auto = the hybrid with
   its mode race), runs 160 warm-up frames (the chooser's warm-up is 16 per class, a mode P trial needs 32 frames to start), then 60 timed frames,
   and takes the median of gy_end's wall time (QPC: the draw, the readback in mode C, the present). Three
   runs; the median of the runs and their spread (max - min) are printed. The hybrid "never loses" when
   its median is at most the better single path's plus the larger spread of the two.
   Kept light on purpose: one small draw per frame, about 25,000 frames in all, a few minutes. */
#define GUICY_GPU
#define GUICY_IMPLEMENTATION
#include "../guicy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { R_CPU, R_GPU, R_HP, R_HC, R_AUTO, R_N };
static const char *rname[R_N] = { "CPU", "GPU", "hybrid P", "hybrid C", "auto" };
static const int rval[R_N] = { GY_RENDER_CPU, GY_RENDER_GPU, GY_RENDER_HYBRID_P, GY_RENDER_HYBRID_C, GY_RENDER_AUTO };
enum { C_HOVER, C_TYPING, C_SLIDER, C_SCROLL, C_FULL, C_ZOOM, C_IMAGE, C_ICONS, C_N };
static const char *cname[C_N] = { "hover", "typing", "slider", "scroll", "full redraw", "zoom", "image scaled", "icon grid scroll" };
static const int res[3][2] = { { 1540, 950 }, { 1920, 1080 }, { 2560, 1440 } };

static int s_case, s_frame, s_img, s_icons[200], s_check;
static float s_slider = 30;
static char s_name[64] = "base";

static void ui(void) {                         /* the UI pass, between gy_begin and gy_end */
    static const float three[3] = { 150, 150, -1 };
    int i;
    gy_text("GUICy G1 race: %s", cname[s_case]);
    gy_row(3, three);
    gy_button("Build"); gy_button("Stop"); gy_button("Open folder");
    gy_row(0, NULL);
    gy_check("Pixel look", &s_check);
    gy_slider("Size", &s_slider, 0, 100);
    gy_edit("Name", s_name, sizeof s_name);
    gy_progress((float)(s_frame % 100) / 100.0f);
    if (s_case == C_IMAGE) gy_canvas_image(s_img, (gy_rect){ 520, 60, 640, 600 }, 1);
    gy_scroll_begin("lines", 420);
    if (s_case == C_ICONS) for (i = 0; i < 200; i++) gy_canvas_image(s_icons[i], (gy_rect){ (float)(i % 20) * 36, (float)(i / 20) * 36, 32, 32 }, 0);
    else for (i = 0; i < 40; i++) gy_text("Line %d of text so the frame has about five hundred instances to draw, as an app's screen", i + 1);
    gy_scroll_end();
}

static double qms(LARGE_INTEGER a, LARGE_INTEGER b) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart; }
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static void pump(void) { MSG m; while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } }

/* one frame's input for the case */
static void step(int f) {
    s_frame = f;
    switch (s_case) {
    case C_HOVER: gy_input_mouse(f & 1 ? 80 : 400, f & 1 ? 56 : 58); break;
    case C_TYPING: gy_input_char(f & 1 ? 'a' : 'b'); break;
    case C_SLIDER: s_slider = (float)(f % 100); break;
    case C_SCROLL: case C_ICONS: gy_input_mouse(200, 300); gy_input_wheel(f & 8 ? 1.0f : -1.0f); break;
    case C_FULL: gy_tiles(0); break;
    case C_ZOOM: gy_zoom_set(f & 1 ? 1.1f : 1.0f); break;
    case C_IMAGE: gy_input_mouse(f & 1 ? 80 : 400, f & 1 ? 56 : 58); break;
    }
}

typedef struct { double med, spread, stall; int mode, gpu_frames, frames, w, h; char name[200]; } one;
static one run_one(int r, int w, int h) {
    double t[60], runs[9];
    one o;
    int k, f, nr = 3;
    memset(&o, 0, sizeof o);
    for (k = 0; k < nr; k++) {
        static uint32_t px[256 * 256], ic[32 * 32];
        int i, j;
        if (!gy_open(&(gy_desc){ .title = "gyrace", .w = w, .h = h, .render = rval[r] == GY_RENDER_AUTO ? 0 : rval[r] })) { printf("gyrace: gy_open failed\n"); exit(1); }
        if (rval[r] == GY_RENDER_AUTO) gy_render_set(GY_RENDER_AUTO);
        gy_scale_set(1);
        { ULONGLONG t0 = GetTickCount64(); while (gy__c.g1.state == GY__G1_STARTING && GetTickCount64() - t0 < 5000) { pump(); Sleep(2); } }
        for (j = 0; j < 256 * 256; j++) px[j] = 0xFF000000u | (uint32_t)(j * 2654435761u >> 8);
        s_img = gy_image_make(256, 256, px, GY_FMT_BGRA_PM);
        for (i = 0; i < 200; i++) { for (j = 0; j < 32 * 32; j++) ic[j] = 0xFF000000u | (uint32_t)((i * 977 + j) * 2246822519u >> 8); s_icons[i] = gy_image_make(32, 32, ic, GY_FMT_BGRA_PM); }
        gy__c.focus = gy__hash("Name", 0);
        gy_input_time(1000);
        for (f = 0; f < 220; f++) {
            LARGE_INTEGER a, b;
            step(f);
            gy_begin();
            ui();                              /* the UI pass is the same on every path: only gy_end is timed */
            QueryPerformanceCounter(&a);
            gy_end();
            QueryPerformanceCounter(&b);
            if (f >= 160) t[f - 160] = qms(a, b);
            pump();
        }
        qsort(t, 60, sizeof t[0], cmpd);
        runs[k] = t[30];
        o.mode = gy__c.g1.mode; o.gpu_frames = gy__c.g1.gpu_frames; o.frames = gy__c.frames_drawn; o.w = gy__c.w; o.h = gy__c.h;
        if (gy__c.g1.stall_max_ms > o.stall) o.stall = gy__c.g1.stall_max_ms;
        snprintf(o.name, sizeof o.name, "%s", gy_renderer_name());
        gy_shutdown();
    }
    qsort(runs, (size_t)nr, sizeof runs[0], cmpd);
    o.med = runs[nr / 2]; o.spread = runs[nr - 1] - runs[0];
    return o;
}

int main(int argc, char **argv) {
    WCHAR dname[64]; DWORD need = 0;
    int ri, c, r, losses = 0, cases = 0;
    (void)argc; (void)argv;
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, dname, sizeof dname, &need);
    if (!lstrcmpiW(dname, L"Default")) {       /* never on the user's desktop */
        STARTUPINFOW si; PROCESS_INFORMATION pi; DWORD code = 1; WCHAR dn[] = L"gyrace";
        HDESK d = CreateDesktopW(dn, NULL, NULL, 0, GENERIC_ALL, NULL);
        memset(&si, 0, sizeof si); si.cb = sizeof si; si.lpDesktop = dn; si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); si.hStdError = GetStdHandle(STD_ERROR_HANDLE); si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        fflush(stdout);
        if (!d || !CreateProcessW(NULL, GetCommandLineW(), NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf("gyrace: could not start on a desktop of its own\n"); return 1; }
        WaitForSingleObject(pi.hProcess, 900000); GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseDesktop(d);
        return (int)code;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("gyrace: gy_end wall time per frame (ms), median of 3 runs of 60 frames after 160 warm-up frames [spread]\n");
    for (ri = 0; ri < 3; ri++) {
        printf("\n%d x %d\n%-17s", res[ri][0], res[ri][1], "case");
        for (r = 0; r < R_N; r++) printf(" | %-18s", rname[r]);
        printf(" | winner, hybrid\n");
        for (c = 0; c < C_N; c++) {
            one o[R_N];
            double best, sp;
            int ok;
            s_case = c;
            for (r = 0; r < R_N; r++) o[r] = run_one(r, res[ri][0], res[ri][1]);
            if (!c) printf("(client %d x %d)\n", o[0].w, o[0].h);
            printf("%-17s", cname[c]);
            for (r = 0; r < R_N; r++) printf(" | %6.3f [%5.3f] %c%3s", o[r].med, o[r].spread, o[r].mode ? o[r].mode : '-', o[r].gpu_frames ? "g" : "");
            best = o[R_CPU].med < o[R_GPU].med ? o[R_CPU].med : o[R_GPU].med;
            sp = o[R_CPU].spread > o[R_GPU].spread ? o[R_CPU].spread : o[R_GPU].spread;
            ok = o[R_AUTO].med <= best + sp;     /* the default hybrid (auto); the forced modes are shown, not judged:
                                                    hybrid C can never reach mode P's numbers by construction */
            printf(" | %s, auto %s\n", o[R_CPU].med < o[R_GPU].med ? "CPU" : "GPU", ok ? "never loses" : "LOSES");
            printf("%17s   auto: %s; worst mode C readback wait %.2f ms\n", "", o[R_AUTO].name, o[R_AUTO].stall > o[R_HC].stall ? o[R_AUTO].stall : o[R_HC].stall);
            losses += !ok; cases++;
        }
    }
    printf("\ngyrace: the hybrid lost %d of %d cases (by more than the spread of the better single path)\n", losses, cases);
    return 0;
}
