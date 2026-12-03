#define GUICY_IMPLEMENTATION
#include "../guicy.h"   /* spike/w6-s0: sizeof(gy__ctx) and its biggest members, plans/w6.md 10.1 */
#include <stdio.h>
#include <stddef.h>
#define F(m) printf("  %-14s %8zu\n", #m, sizeof(((gy__ctx*)0)->m))
int main(void) {
    printf("sizeof gy__ctx = %zu\n", sizeof(gy__ctx));
    F(hits); F(states); F(img); F(tn); F(tl);
#ifdef GUICY_TILING_FULL
    F(uring);
#endif
#ifdef GUICY_GPU
    F(g1); F(g1.made);
#endif
    return 0;
}
