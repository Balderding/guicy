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

Version 0.6.0. `examples/demo.c` shows every feature in one window: `build\demo.exe`, or download
`guicy-demo-0.6.0.exe` from the release.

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
- **Drop zones (new in T1):** a title drag starts after 4 DIPs, so a click on a tab never moves it.
  The tile under the pointer shows five guides: its sides split it, its middle stacks the tile there
  as a tab, and a tinted box shows exactly where the tile will land. A zone your locks forbid, or one
  that would put a tile under its smallest size or change GUICy's own zoom, is not offered. Hold Ctrl
  as you let go to swap the two tiles as before; Esc cancels. Alt+Shift+M (key name `move`) does the
  same with keys: arrows pick the tile, Tab the zone, Enter drops, Esc cancels; while it is on every
  key is GUICy's (a key you poll with `gy_key_down` still reads as held). With GUICY_TILING_FULL: the
  window's edges take drops too, Alt+drag moves a tile by its body and Alt+right-drag resizes it
  (`GY_KEY_MOUSE_L` / `GY_KEY_MOUSE_R` in `gy_keys_owned` give those gestures to your app),
  Alt+Ctrl+arrows mark where the next tile opens (`gy_tile_presel`), a right-click on a divider opens
  Equal sizes, Swap sides, Join as tabs and Turn, and Alt+Shift+E (`equal`) is Equal sizes by key.
- **Layout types (new in T2):** Alt+Shift+Period, the > key (key name `layout`), gives the focused
  tile's container the next arrangement, Alt+Shift+Comma, the < key (`layout_back`), the one before;
  arrangements the locks refuse are skipped (`gy_tile_layouts` picks which ones it visits). With GUICY_TILING_FULL there are five
  automatic ones (`GY_ARR_MASTER`, `GRID`, `SPIRAL`, `CENTRED`, `MONOCLE`): master and stack, a grid,
  a spiral, a centred master and one tile at a time (Alt+T steps it). Alt+Enter (`master`) makes the
  focused tile the master, Alt+Period / Alt+Comma (`master_more`, `master_less`) add or remove one,
  Alt+= / Alt+- step the master area by 5 %, the flip key mirrors it, and the gap beside the master
  drags (a double-click puts 55 % back); `gy_tile_master` sets them from code. A tile locked with
  MOVE, SIZE or TABS keeps its exact place and size in every arrangement (a SIZE lock also keeps the
  tile's place when the arrangement changes); a change that would move it is refused, which can make
  the layout key skip the automatic arrangements for such a tile. When the window is too small, the free
  tiles are drawn as tabs until it grows again. `gy_tile_count_rules` picks an arrangement by the tile
  count ("3 or more: master and stack"); a container with rules gathers the tiles opened into it, and
  a user's own change turns its rules off until the layout reset. A line saved by the full build loads
  in any build (the default build lays an automatic container out side by side and keeps it). Alt+Enter
  is a common app key (full screen): list it in `gy_keys_owned` and the tile key turns off with a banner.
  No default key is one Windows keeps (Alt+F4, Alt+Tab, Alt+Esc, Alt+Space, Ctrl+Esc, F10, the Win keys):
  Alt+Space always opens the window's own menu (Move, Size, Minimize, Close), as in any program.
  Give `gy_tile_keys_save` 1024 bytes; the `,` and `.` keys are named Comma and Period there.
- **Developer locks:** a rule pins a tile to a side of the window at a fixed size, and locks can stop
  the user moving, resizing, closing or stacking it. A lock can't be undone by the user: not by key,
  click or a hand-edited saved line. Only a window too small for the locked sizes, even after GUICy
  shrinks its own scale to 75 %, makes them give way, and they come back when the window grows.
  The layout reset (Alt+Shift+Backspace) is the code's layout: it puts a locked tile back where your
  code places it. A locked tile is never inside a tabbed or stacked container.

  ![Locked side panel with a padlock](docs/img/tiles-locked.png)

- **The user's own locks and layout undo (`#define GUICY_TILING_FULL`):** with GUICY_TILING_FULL the
  user may add locks of their own (`gy_allow_user_lock(1)`); they never weaken yours. Alt+L (default)
  pins the focused tile: it can't be moved, resized, closed or stacked onto until Alt+L again, and its
  title shows a green padlock. Every layout change the user makes can be stepped back with
  Alt+Backspace (default; 16 steps). A right-click on a tile's title opens a menu: Lock or Unlock,
  Close, Undo layout. Rows your locks forbid are greyed and say Locked by the app. Both keys can be
  rebound (`lock=` and `undo=` in the keys line); the reset key clears the user's pins (one undo brings
  them back). With GUICY_TILING_FULL save into a buffer of `GY_TILES_LINE` bytes; a smaller one can
  return 0 once the user has locked tiles. Call `gy_allow_user_lock(1)` before `gy_tiles_load`, or the
  line's user locks are dropped. A keys line saved by a GUICY_TILING_FULL build holds `lock=` and
  `undo=`; a build without the switch applies every other key in it and returns 0 for those two names.
  A line with user locks loads only in a GUICY_TILING_FULL build.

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
- `build\gytest.exe` runs 100 tests off screen. Each draws its picture with all three pixel kernels,
  which must agree byte for byte, and compares a hash against `tests/golden/hashes.txt` (PNGs for
  people sit beside it). `gytest --windowed` runs 11 more with real windows on a desktop of its own, so
  they never take your focus.

## Not in this version

- A GPU renderer. The plan is a mixed one, where each kind of frame goes to whichever of the GPU and
  the CPU measures faster on that machine; it is being built.
- A second top-level window.
- Colour emoji, and right-to-left or complex-script shaping.
- Anything but Windows.

## Licence

MIT: see [LICENSE](LICENSE).
