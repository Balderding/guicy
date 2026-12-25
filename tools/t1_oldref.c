/* STATUS: one-off (T1; its output is tests/golden/t1-*.txt). Not run by tools/gate.py; kept for the record. */
/* oldref.c - built once against the pre-T1 guicy.h (9b45b4d, work/t1/old/guicy.h) to write the two
   reference files T1's tests compare with: the t_scene instance list at rest, and today's swap drag line.
   Not part of the build; tests/golden/t1-*.txt are its output. */
#define GUICY_IMPLEMENTATION
#include GY_HEADER
#include <stdio.h>
#include <string.h>

static void t_scene(void) {                    /* tests/v1_tests.inc's t_scene, without its key counters' side effects */
    static const char *const names[] = { "Picker", "Preview", "Log", "Settings" };
    int i;
    gy_begin();
    for (i = 0; i < 4; i++)
        if (gy_tile(names[i])) {
            gy_text("%s", names[i]);
            gy_button(names[i]);
        }
    if (gy_key_pressed('D')) {}
    if (gy_key_pressed(GY_KEYCODE(GY_MOD_ALT, GY_KEY_LEFT))) {}
    gy_end();
}
static int open720(void) {
    if (!gy_offscreen(720, 460)) return 0;
    gy_isa_set(GY_ISA_AVX2);
    gy_input_time(1000);
    gy_input_mouse(-100, -100);
    gy_tile_close("Extra");
    t_scene(); t_scene(); t_scene();
    return 1;
}
static unsigned long long fnv(const void *p, size_t n) {
    const unsigned char *b = (const unsigned char *)p;
    unsigned long long x = 1469598103934665603ull;
    size_t i;
    for (i = 0; i < n; i++) x = (x ^ b[i]) * 1099511628211ull;
    return x;
}
int main(int argc, char **argv) {
    char line[2048];
    FILE *f;
    if (argc < 3) return 2;
    if (!open720()) return 1;
    f = fopen(argv[1], "w");
    if (!f) return 1;
    fprintf(f, "%d %016llx\n", gy__c.ninst, fnv(gy__c.inst, sizeof(gy__inst) * (size_t)gy__c.ninst));
    fclose(f);
    /* today's swap: Log's title dropped on Picker outside its middle box */
    gy_input_mouse(30, 245); t_scene();
    gy_input_button(0, 1); t_scene();
    gy_input_mouse(20, 120); t_scene();
    gy_input_mouse(15, 200); t_scene(); t_scene();
    gy_input_button(0, 0); t_scene();
    gy_input_mouse(-100, -100); t_scene(); t_scene();
    gy_tiles_save(line, sizeof line);
    f = fopen(argv[2], "w");
    if (!f) return 1;
    fprintf(f, "%s\n", line);
    fclose(f);
    gy_shutdown();
    return 0;
}
