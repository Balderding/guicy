# GUICy

An immediate-mode GUI library for Windows in **one C header**. It draws with its own CPU renderer
(scalar, SSE2 and AVX2 versions that give the same bytes), redraws only the 64x64 tiles that changed,
and uses **no CPU at all** while nothing happens. It needs nothing but Windows itself: link GDI32 and
USER32, and the program is one exe.

![The GUICy demo](docs/img/demo.png)

```c
#define GUICY_IMPLEMENTATION
#include "guicy.h"

int main(void) {
    int clicks = 0;
    if (!gy_open(&(gy_desc){ .title = "Hello", .w = 320, .h = 120 })) return 1;
    while (gy_frame()) {                       /* sleeps until something happens */
        gy_text("Clicked %d times", clicks);
        if (gy_button("Click me")) clicks++;
    }
    gy_shutdown();
    return 0;
}
```

```
clang -O2 hello.c -lgdi32 -luser32        (or gcc)
```

Version 0.6.1 (0.6.0 plus three bug fixes, no new features; see "Fixed in 0.6.1" below). `examples/demo.c` shows
every feature in one window: `build\demo.exe`, or download `guicy-demo-0.6.1.exe` from the release.

## What is in it

- **Widgets:** text and wrapped text, buttons, check boxes, choices and chips, sliders, number
  boxes, edit boxes (selection, clipboard, undo), combo boxes, trees, progress bars, tooltips,
  right-click menus, popups, scroll regions, split panes, images, and a canvas for lines, dashes,
  rectangles, circles, ellipses and filled polygons.
- **Tiling:** each part of a tool lives in its own tile. Tiles split, stack as tabs, swap, grow,
  zoom and close with Alt keys or the mouse, and the layout saves as one line for an ini file.
  A container holds any number of tiles side by side, top to bottom, tabbed or stacked
  (`gy_tile_arrange`); a stack whose tabs don't fit shows a » that lists them all (Alt+Shift+T).
  Up to 64 tiles, 16 tabs a stack, names up to 63 bytes.
- **Developer locks:** a rule pins a tile to a side of the window at a fixed size, and locks can stop
  the user moving, resizing, closing or stacking it. A lock can't be undone by the user: not by key,
  click or a hand-edited saved line. Only a window too small for the locked sizes, even after GUICy
  shrinks its own scale to 75 %, makes them give way, and they come back when the window grows.
  The layout reset (Alt+Shift+Backspace) is the code's layout: it puts a locked tile back where your
  code places it. A locked tile is never inside a tabbed or stacked container.

  ![Locked side panel with a padlock](docs/img/tiles-locked.png)

- **Containers (new in 0.6):** a container holds any number of tiles and lays them out side by side,
  top to bottom, tabbed (one shown, with a tab strip) or stacked (one title row each, one shown under
  them). The app or the user can switch a container's arrangement, and switching back keeps the sizes.
  A stack holds up to 16 tabs; the tabs that fit are shown around the one picked, and the » button
  (or Alt+Shift+T) lists them all. A tile's whole name, up to 63 bytes, is saved in the layout line.

  ![Containers: tabbed and stacked](docs/img/containers.png)

  ![A stack of twelve tabs with its » list open](docs/img/tab-list.png)

- **Scaling:** every size is in font units, so the whole UI follows the monitor's DPI, the screen's
  resolution, the font size and Ctrl+= / Ctrl+- / Ctrl+wheel zoom, the way VS Code does. It works per
  monitor, and follows Windows' high contrast mode.

  ![The same widgets at 125 %](docs/img/widgets-125.png)

- **Any script:** a character the font lacks comes from the first of Windows' own fonts that has it
  (Japanese, Chinese, Korean, symbols, emoji in one colour). GUICy reads the fonts' character tables
  itself, so the look stays GDI's.

  ![Mixed scripts](docs/img/any-script.png)

- **IME:** Japanese, Chinese and Korean input. The text being composed is drawn underlined at the
  caret, and the candidate list opens below it.

  ![IME composition](docs/img/ime.png)

- **Keyboard:** Tab and Shift+Tab walk every widget, Enter or Space presses the focused one, and
  arrows step sliders and numbers. The focus outline shows only after a Tab.
- **Long labels** are cut with "…", and the whole text shows as a tooltip.

  ![Polygons and ellipses](docs/img/shapes.png)

## Speed and size

![GUICy beside other GUI libraries](docs/img/speed.png)

The same small scene in each library, built with the same compiler and measured on one PC: three
runs each, medians. The method and every run are in [bench/compare.md](bench/compare.md), and
GUICy's own step-by-step numbers are in [BENCH.md](BENCH.md).

The library alone is about 169 kB of code and data (`guicy.o`, clang -O2).

### Fewer frames since 0.6

A mouse move that changes the answer of no hit test the last frame made now runs no frame at all,
the second pass after a move runs only when the first changed something, and a frame whose draw list
equals the last one hashes no tiles. Every picture is the same as before (`gy_speed(0)` turns all of it
off). Two things do change for apps:
- **A loop that assumes "one move = two frames" is wrong now.** Run frames while `gy_wants_frame()`
  says so instead.
- **App state changed outside a frame without `gy_wake` now shows later.** If your own timer, worker
  thread or file watcher changes what you draw, call `gy_wake()` (or `gy_animate`) there. It used to
  show on the next mouse move, because every move ran a frame; now it shows on the next click, key,
  animation or wake. (A still mouse never showed it either: it was always a bug, 0.5.0 hid it.)
  If an app changes, during a frame, something a widget drawn earlier in that frame shows, call
  `gy_again()`.

An app that feeds its own input through `gy_input_mouse` (not through `gy_event` or `gy_open`'s
window) bypasses the move filter, as before: it decides itself when to run frames.

## Building and testing

- Built and tested with clang 23 (MinGW target) and MinGW gcc 16, at `-Wall -Wextra -Werror`. MSVC is
  not tested yet.
- `build.cmd` builds the tests, the demo, the bench scene and the benchmarks into `build\`. It expects an LLVM setup
  script; see the top of the file.
- `build.cmd gcc` checks gcc's output (toolsvxscan.py, below) and builds `build\gytest_gcc.exe`, the tests built
  with plain `gcc -O2`.
- `build\gytest.exe` runs 101 tests off screen. Each draws its picture with all three pixel kernels,
  which must agree byte for byte, and compares a hash against `tests/golden/hashes.txt` (PNGs for
  people sit beside it). `gytest --windowed` runs 11 more with real windows on a desktop of its own, so
  they never take your focus.

## Fixed in 0.6.1

- **gcc builds could crash on AVX2 CPUs.** With MinGW gcc at `-O1`, `-O2` or `-Os`, gcc left two AVX2 helpers out
  of line and copied a 32-byte vector to the stack with an aligned move, but Win64 only aligns the stack to 16
  bytes. A gcc-built app on an AVX2 CPU could crash in the row, fill and glyph kernels. clang builds and gcc
  `-O3` were never affected. The helpers are now always inlined, and `build.cmd gcc` checks gcc's output at every
  optimisation level. To work around it in 0.6.0 or 0.5.0: build with `-O3`, or add
  `-Wa,-muse-unaligned-vector-move`, or set `GUICY_ISA=sse2` in the environment.
- **A long `%s` hung.** `gy_text("%s", s)` or `gy_text_col` with a string longer than 1023 bytes looped forever
  at `-O2` (and wrote out of bounds at `-O0`). Now the text is cut at the buffer. To work around it in 0.6.0:
  pass long text through `gy_text_wrap`, or cut it to 1023 bytes yourself before formatting.
- **`gy_text` could read the wrong argument and crash.** GUICy's small printf sent `%5d`, `%lld`, `%X`, `%zu` and
  `%p` to a case that took no argument, so the next `%s` read a number as a pointer. `INT_MIN`, and `%f` of
  infinity, NaN or values past 2^64, were undefined behaviour. Now every C conversion takes its own argument,
  flags (`- + space 0 #`), width and precision (digits or `*`) and the lengths `hh h l ll z j t L` work, and
  `%X`, `%o` and `%p` are formatted; `%f` prints `inf`, `-inf` and `nan`. Conversions GUICy does not format
  (`%e %g %a`) are written out but still take their argument. Every picture GUICy draws is unchanged. Define
  `GUICY_FORMAT_CHECK` to have gcc or clang check `gy_text`'s format strings. To work around it in 0.6.0: use only
  `%d %i %u %x %c %s %f %.Nf %%` with no width, and format other values yourself.

## Not in this version

- A GPU renderer. The plan is a mixed one, where each kind of frame goes to whichever of the GPU and
  the CPU measures faster on that machine; it is being built.
- A second top-level window.
- Colour emoji, and right-to-left or complex-script shaping.
- Anything but Windows.

## Licence

MIT: see [LICENSE](LICENSE).
