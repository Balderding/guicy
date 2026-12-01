/* the C twins of the Rust picture tests (built only with GUICY_R1_TESTS=1, into libguicy_r1test.a): the same
   scene drawn by C in the same process, hashed as gytest hashes (fnv64 over w, h and the bytes) */
#include "../../../../guicy.h"

uint64_t r1_fnv64(const uint32_t *px, int w, int h) {
    uint64_t x = 1469598103934665603ull;
    const unsigned char *b = (const unsigned char *)px;
    size_t i, len = (size_t)w * (size_t)h * 4;
    x = (x ^ (uint64_t)w) * 1099511628211ull;
    x = (x ^ (uint64_t)h) * 1099511628211ull;
    for (i = 0; i < len; i++) x = (x ^ b[i]) * 1099511628211ull;
    return x;
}

/* examples/hello.c's scene at 320 x 120, three frames (the spike's frame): drawn in the current context */
uint64_t r1_c_hello(int clicks) {
    int i;
    gy_scale_set(1);
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    for (i = 0; i < 3; i++) { gy_begin(); gy_text("Clicked %d times", clicks); (void)gy_button("Click me"); gy_end(); }
    return r1_fnv64(gy_pixels(), gy_width(), gy_height());
}

/* by-value struct returns across the boundary: C's own view */
void r1_c_last_rect(gy_rect *out) { *out = gy_last_rect(); }
void r1_c_stats(gy_stats *out) { *out = gy_get_stats(); }

#ifndef GUICY_NO_OVERLAY
/* pictures.rs's r1_modal, in C: a modal over two widgets, three frames at 420 x 250 */
uint64_t r1_c_modal(void) {
    int k;
    gy_scale_set(1);
    gy_input_mouse(-100, -100);
    gy_input_time(1000);
    for (k = 0; k < 3; k++) {
        static const float two[2] = { 0.5f, -1 };
        gy_begin();
        gy_text("Behind the dialog");
        (void)gy_button("Under");
        if (k == 0) gy_modal_open("ask");
        if (gy_modal_begin("ask", "Delete the picture?", 300, 0)) {
            gy_text("It can't be undone.");
            gy_row(2, two);
            (void)gy_button("Cancel");
            (void)gy_button_accent("Delete");
            gy_modal_end();
        }
        gy_end();
    }
    return r1_fnv64(gy_pixels(), gy_width(), gy_height());
}
#endif
