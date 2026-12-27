/* table.c - a sortable table of 10,000 rows: click a header to sort, drag a header edge to resize,
   arrows / Page Up / Home / Shift+click / Ctrl+click select, Ctrl+C copies the selected rows.
   Build: clang -O2 table.c -lgdi32 -luser32 (or gcc)
   Run:   table.exe   (or table.exe --render out.bmp) */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

enum { N = 10000 };
static int order[N], size_kb[N], ready;
static unsigned char sel[N];         /* GY_TABLE_MULTI: one byte per data row, 1 = selected */
static gy_column cols[3] = {
    { .label = "Name", .w = 180, .flags = GY_COLUMN_SORT | GY_COLUMN_STRETCH },
    { .label = "Size (KB)", .w = 100, .flags = GY_COLUMN_SORT | GY_COLUMN_RIGHT },
    { .label = "Kind", .w = 100, .flags = GY_COLUMN_SORT },
};
static gy_table t;
static const char *kinds[4] = { "Picture", "Text", "Sound", "Program" };

/* the sort is the app's: GUICy only shows the rows in t.order. A plain insertion sort into a scratch
   order keeps this example short; a real app would use qsort */
static int less(int a, int b) {
    int c = t.sort_col == 1 ? size_kb[a] - size_kb[b] : t.sort_col == 2 ? a % 4 - b % 4 : a - b;
    if (!c) c = a - b;
    return t.sort_desc ? c > 0 : c < 0;
}
static void sort_rows(void) {
    int i, j, v;
    for (i = 0; i < N; i++) order[i] = i;
    if (t.sort_col < 0) return;
    for (i = 1; i < N; i++) {           /* the order is nearly sorted after the first time: fast enough */
        v = order[i];
        for (j = i; j > 0 && less(v, order[j - 1]); j--) order[j] = order[j - 1];
        order[j] = v;
    }
}

static void ui(void) {
    int i;
    if (!ready) {                       /* the data and the table, once */
        for (i = 0; i < N; i++) size_kb[i] = (int)((i * 2654435761u) >> 20) % 5000 + 1;
        gy_table_init(&t, cols, 3, N, GY_TABLE_MULTI);
        t.order = order;
        t.sel = sel;
        sort_rows();
        ready = 1;
    }
    gy_text("%d files. Click a header to sort.", N);
    if (gy_table_begin("files", &t, 0) & GY_TABLE_SORT) sort_rows();
    for (i = t.first; i <= t.last; i++) {          /* only the rows on screen are drawn */
        int row = order[i];
        gy_table_row(i);
        gy_table_text("file_%05d.dat", row);
        gy_table_text("%d", size_kb[row]);
        gy_table_text("%s", kinds[row % 4]);
    }
    gy_table_end();
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 560, 400, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy table", .w = 560, .h = 400 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
