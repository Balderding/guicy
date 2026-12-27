# Getting started (new in 1.0)

GUICy is one C header for Windows. Put `guicy.h` beside your `.c`, define `GUICY_IMPLEMENTATION` in one
file, and link `gdi32` and `user32`. No other library and no C runtime call is needed.

```c
#define GUICY_IMPLEMENTATION
#include "guicy.h"

int main(void) {
    int clicks = 0;
    if (!gy_open(&(gy_desc){ .title = "Hello", .w = 320, .h = 120 })) return 1;
    while (gy_frame()) {                     /* sleeps until there is input */
        gy_text("Clicked %d times", clicks);
        if (gy_button("Click me")) clicks++;
    }
    gy_shutdown();
    return 0;
}
```

Build it with `clang -O2 hello.c -lgdi32 -luser32` (or `gcc`).

## How a frame works

GUICy is *immediate mode*: your code runs once a frame and says what is on screen now. A widget call
draws the widget and returns what the user did with it (`gy_button` returns 1 on the frame it was
clicked). There are no widget objects to keep; your own variables are the state. `gy_frame` sleeps
until something happens, so an idle program draws nothing and uses no CPU.

## The examples

Each one is a small, commented program in [examples/](../examples). Each builds alone from a folder
holding only itself, `guicy.h` and `example_shot.h`, and each has a `--render OUT.bmp [light]` run that
draws it off screen; `tools/examples_check.py` checks those pictures against `examples/golden.txt`.

| Example | Shows | Picture |
|---|---|---|
| [hello.c](../examples/hello.c) | the smallest program | ![](img/ex_hello.png) |
| [form.c](../examples/form.c) | a settings form: fields, number, slider, combo, radios, checks, accent button | ![](img/ex_form.png) |
| [table.c](../examples/table.c) | a sortable 10,000-row table with multi-select and copy | ![](img/ex_table.png) |
| [ide.c](../examples/ide.c) | a dock IDE: menu bar, tiles you drag, tab and swap, a status bar | ![](img/ex_ide.png) |
| [anim.c](../examples/anim.c) | an animation tour with a motion level switch | ![](img/ex_anim.png) |
| [toasts.c](../examples/toasts.c) | toasts, a popup menu and a modal dialog | ![](img/ex_toasts.png) |
| [files.c](../examples/files.c) | Open, Save and folder dialogs, dropped files | ![](img/ex_files.png) |
| [docks.c](../examples/docks.c) | a tool bar that folds into a menu, a status bar, a three-way split | ![](img/ex_docks.png) |
| [hello.rs](../bindings/rust/examples/hello.rs) | hello.c in Rust (see [Rust](rust.md)) | same as hello.c |

`fifteen.c` (GUICy in 15 lines) and `demo.c` (every widget, page by page) are there too.

Next: [Widgets](widgets.md), [Layout and tiles](layout.md).
