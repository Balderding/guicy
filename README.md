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

**Build** (the flags `build.cmd examples` uses; `-mwindows` makes a program with no console window,
leave it out to keep one for `printf`):

```
clang --target=x86_64-w64-windows-gnu -std=c11 -O2 -static -mwindows -o hello.exe hello.c -lgdi32 -luser32
clang --target=x86_64-w64-windows-gnu -std=c11 -O2 -static -o hello.exe hello.c -lgdi32 -luser32
gcc -std=c11 -O2 -static -mwindows -o hello.exe hello.c -lgdi32 -luser32
gcc -std=c11 -O2 -static -o hello.exe hello.c -lgdi32 -luser32
```

clang needs a MinGW-w64 sysroot (add `--sysroot=...` when it does not find one); gcc is MinGW-w64 gcc.

Version 1.0.0. `examples/demo.c` shows every feature in one window: `build\demo.exe`, or download
`guicy-demo-1.0.0.exe` from the release.

**1.0 is a promise:** every public name, every `GY_*` value and every saved format (`.gys`, `.gyi`, `.gyl`, the
tile, table, view, keys and state lines) stays as it is for all of 1.x. Each format is written down in
`docs/<format>-format.md`, and each reader is fuzz-tested. `gy_state_save` and `gy_state_load` keep everything the
user changes in one text. 25 functions got clearer names in 1.0; the old names still work until 1.1 (see
[UPGRADING.md](UPGRADING.md)), and `GUICY_NO_COMPAT` hides them.

**Cheat sheet:** every public function on one page, grouped by area, with a search box:
[docs/cheatsheet.html](docs/cheatsheet.html). Open it in a browser; it is one file and works offline. Each function
shows its signature and its note from guicy.h, a "new in 0.9" mark where it fits, and a link to the README section
that explains it; each area has a picture. Press `/` to search; the "Look" button switches light and dark.
`python -I tools/cheatsheet.py` makes it again from guicy.h, and `python -I tools/cheatsheet.py --check` (run by
`build.cmd`) fails when a public function has no note or the page is out of date.

**What changed:** [CHANGELOG.md](CHANGELOG.md) lists what is new and fixed in each version, and
[UPGRADING.md](UPGRADING.md) says what to change in an app built against an older version.

## How the tiles move

A GUICy window is made of **tiles**: each part of your tool (a list, an editor, a log) lives in its own tile
with a title bar. You write the contents; GUICy places the tiles, and the user can rearrange them while the
program runs. Your app's own locks are never broken.

![Tiles being dragged and dropped](docs/img/tiles-move.png)

- **Drag a title.** Press on a tile's title and move at least 4 DIPs (so a click on a tab never moves it).
  The tile under the pointer then shows five guides: its four sides and its middle, and a tinted box shows
  exactly where your tile will land.
- **Drop on a side** and that tile splits: yours takes the side you picked, the other keeps the rest.
- **Drop in the middle** and your tile becomes a tab in that tile; a click on a tab shows it.
- **Hold Ctrl as you let go** to swap the two tiles instead. **Esc** cancels the drag.
- **By keys:** Alt+Shift+M picks up the focused tile, the arrows pick the tile to drop on, Tab the zone and
  Enter drops. Alt+Shift+Period and Alt+Shift+Comma step a group of tiles through side by side, top to
  bottom, tabbed and stacked.
- **Dividers** between tiles drag to resize them; Alt+F2 floats a tile above the layout, Alt+Shift+F1 sends
  it to the scratchpad and Alt+F5 folds it into a strip on the edge.
- A zone your locks forbid, or one that would squeeze a tile under its minimum size, is never offered. The
  layout saves to one ini line (`gy_tiles_save` / `gy_tiles_load`), so it comes back the same next time.

### Tile motion (new in 0.10)

- **While you drag** a title, a card of the tile (its title and a body, at most 320 x 200 DIPs) follows the
  pointer on the same frame, held where you grabbed it. The guides and the tinted landing box show on top.
- **When you drop**, the layout changes at once and the tile flies from the card into its slot (180 ms,
  ease-out). A Ctrl swap flies the other tile too.
- **Esc, or a drop on nothing,** flies the card back home (150 to 250 ms, longer for a longer way). The
  layout does not change.
- **By keys:** Alt+Shift+arrows (`swap_left` ... `swap_down`) swap the focused tile with its neighbour; both
  tiles slide to their new places (220 ms, ease-in-out). Every other tile key that moves tiles (grow,
  shrink, flip, Enter in the Alt+Shift+M move mode) slides the same way.
- Frames run only while something moves; then GUICy is idle again.
- **To turn it off:** call `gy_motion(0)`, or switch off Windows' "Animation effects" (Settings >
  Accessibility > Visual effects; GUICy reads `SPI_GETCLIENTAREAANIMATION`). Off, there is no card and every
  move is instant, exactly as in 0.9.

## What is in it

- **Widgets:** text and wrapped text, buttons, check boxes, choices and chips, sliders, number
  boxes, edit boxes (selection, clipboard, undo), combo boxes, trees, progress bars, tooltips,
  right-click menus, popups, scroll regions, split panes, images, and a canvas for lines, dashes,
  rectangles, circles, ellipses and filled polygons.
- **More buttons, sliders and edit boxes:** switches, three-state checks, radio buttons and groups,
  icon, image, toggle, split and repeat buttons, links; sliders with a step, ticks, a format and a log
  scale, vertical sliders, two-knob ranges, knobs, spinners; password, number, search and read-only
  fields with a hint, float and int fields, an optional right-click edit menu, per-box undo and redo;
  and a multi-line text box with word wrap, selection, scrolling, undo, the IME and the clipboard,
  that stays fast with a 10 MB text.
- **From code:** `gy_scroll_set`, `gy_scroll_get` and `gy_scroll_here` move a scroll region (`gy_scroll_here(0.5f)`
  centres the last widget; `GY_SCROLL_SHOW` only brings it into view); `gy_focus_next` gives the next widget
  the keyboard focus (an edit box the keys, its text selected); `gy_item_focused`, `gy_item_active`,
  `gy_item_edited` and `gy_item_done` tell the last widget's state (`gy_item_done` is 1 once, when a drag
  is released or an edit box is left after a change: the moment to keep an undo step); `gy_clipboard_set`
  and `gy_clipboard_get` copy and paste text.

  ![Every button, slider and edit box](docs/img/inputs.png)

- **Docks, items rows and N-way splits (new in 0.7):** `gy_dock_begin` cuts a strip off any side of a
  tile, a pane or the window, with a handle the user drags or moves with the arrow keys; it can be locked
  or fixed. `gy_items_begin` is a toolbar row where each widget gets a width in pixels, a percentage, a
  stretch share or its own natural width, with a min and a max; when the row is too narrow, widgets fold
  away from the end into a » menu and still work there by mouse and keys. `gy_split_n` is 2 to 16 panes in
  one split, each in pixels, a percentage or a stretch share, with lockable panes. With GUICY_TILING_FULL:
  strict rows, wrapping rows and sticky section headings in scroll regions. `examples/docks.c` shows them.

  ![Docks and a toolbar folded into its » menu](docs/img/layout.png)

- **Pictures from files, and the clipboard beyond text (new in 0.9):** `gy_image_load(path)` and
  `gy_image_load_mem(bytes, n)` read PNG, JPEG, BMP, GIF, ICO and TIFF through Windows Imaging Component
  into an image id (frame 0, with its alpha); `gy_image_size` gives its size and `gy_image_pixels` copies its pixels out (RGBA, BGRA or premultiplied BGRA). ole32 and windowscodecs are
  loaded on the first load only, so the import table stays kernel32, user32, gdi32, and COM is started
  only when your thread has not done it (`gy_shutdown` gives it back). On failure they return 0 and
  `gy_last_error` says why. `gy_clipboard_image_set(img)` copies an image to the clipboard with its alpha and
  `gy_clipboard_image_get()` pastes the clipboard's picture as a new image (`CF_DIBV5`, so screen shots and pictures
  from other programs work). Ctrl+C on a table or list copies the selected rows as tab-separated text, the
  columns shown, ready for a spreadsheet.

- **Menus (new in 0.7):** `gy_menu_bar_begin` / `gy_menu_bar_end` at the root, before any tile, is the
  window's top strip and the tiles start under it (anywhere else it is one row of the layout);
  `gy_menu_begin` / `gy_menu_end` are a top menu in the bar and a submenu row inside a menu (6 levels);
  `gy_menu_item`, `gy_menu_check`, `gy_menu_radio` and `gy_menu_divider` are its rows, and
  `gy_menu_active` says a menu holds the keys. In a label, `&` before a letter or digit is the menu letter
  (`&&` draws one `&`; a `&` before anything else is drawn as it is) and the text after `\t` is the
  shortcut, drawn dim at the right (only text: check the key yourself). Picking any row closes every menu;
  wrap rows in `gy_disable_begin` / `gy_disable_end` to grey them out.
  Keys, as in Windows: F10 or a lone Alt tap put the keys on the bar; Alt+letter opens a top menu; arrows,
  Home, End, Enter, Space, Esc and the letters work inside (two rows with one letter: each press moves to
  the next, nothing is picked). A top menu whose letter is a digit ("&2 Recent") has no Alt shortcut
  (Alt+1..9 are tile keys; F10 then 2 opens it); inside an open menu Alt+digit and the plain digit pick
  "&2" rows, and Alt+Shift+digit does nothing. Shift+F10 and the Apps key (`GY_KEY_APPS`) open the focused
  item's right-click menu at its bottom-left: the edit box with the caret (its edit menu, or your
  `gy_context_begin` after it), else the widget with the key focus (for a table, the menu of its cursor
  row), else in GUICY_TILING_FULL the focused tile's title menu; where the item has no menu the key does
  nothing. While a menu holds the keys (also a right-click menu: a change from 0.6) no plain key and
  no typed character reaches a widget under it: Tab, Backspace, Delete, PgUp/PgDn and the F keys are dropped
  and the focus stays; with an edit box's caret the Ctrl keys are dropped too. Ctrl keys (with no caret) and
  the other Alt keys (Alt+arrows, Alt+F4) still reach `gy_key_pressed`, and no tile key runs. A mouse press
  outside the bar, a window focus change, a modal, or a frame that draws no bar end menu mode.
  The menu letters go through the clash check with the tile keys: a letter your app owns (`gy_keys_own`)
  is off (said in `gy_last_error`, no banner); owning F10 or the Alt key turns that way into the bar off (both:
  F10 stays the bar's); owning `GY_KEY_APPS` or Shift+F10 keeps that key yours. No default tile key is a
  plain Alt+letter, so a menu letter only meets a key the user wrote in the ini: the letter wins, the tile key
  goes off and a gold banner says so (an ini saved by 0.6 holds `flip=Alt+F;close=Alt+W;...`: with a File
  menu the user sees that banner until the line changes). Two top menus with one letter: the first gets the
  Alt shortcut, `gy_last_error` names the second. An app on `gy_attach` must return when `gy_event` returns 1
  (else `DefWindowProc` starts Windows' own menu loop on Alt and F10).

  ![The menu bar with File and its Recent submenu open](docs/img/menus.png)

- **Inner windows and modal dialogs (new in 0.7):** `gy_window_begin` / `gy_window_end` are your own
  windows inside the GUICy window, with a title bar, move, resize, close and a z order of their own (32 at
  most). Your app owns their rect, and `GY_LOCK_MOVE`, `GY_LOCK_SIZE` and `GY_LOCK_CLOSE` work on them;
  `GY_WIN_AUTO_H` makes the height follow the contents. `gy_modal_open` / `gy_modal_begin` /
  `gy_modal_end` / `gy_modal_close` are a dialog over the dimmed window, up to 4 deep: from the open on,
  nothing under it takes the mouse or a key; the first widget gets the focus, Tab stays inside, Esc closes
  it and Enter presses its `gy_button_accent`. Alt+F3 (key name `window_focus`) moves the keys to a window.
  `GUICY_NO_OVERLAY` leaves all of it out.

  ![An inner window and a modal dialog](docs/img/windows.png)
- **Tiling:** each part of a tool lives in its own tile. Tiles split, stack as tabs, swap, grow,
  zoom and close with Alt keys or the mouse, and the layout saves as one line for an ini file.
  No default tile key is a plain Alt+letter, so none can meet a menu's Alt+letter: flip is Alt+Shift+F,
  zoom Alt+Shift+Z, close Alt+Shift+X and the next tab Alt+Shift+N (Alt+F, Alt+Z, Alt+W and Alt+T in
  0.6; a keys line saved by 0.6 keeps the keys it holds, `flip=`, `zoom=`, `close=`, `next_tab=`).
  A container holds any number of tiles side by side, top to bottom, tabbed or stacked
  (`gy_tile_arrange`); a stack whose tabs don't fit shows a » that lists them all (Alt+Shift+T).
  Up to 64 tiles, 16 tabs a stack, names up to 63 bytes.
- **Drop zones (new in 0.7):** a title drag starts after 4 DIPs, so a click on a tab never moves it.
  The tile under the pointer shows five guides: its sides split it, its middle stacks the tile there
  as a tab, and a tinted box shows exactly where the tile will land. A zone your locks forbid, or one
  that would put a tile under its smallest size or change GUICy's own zoom, is not offered. Hold Ctrl
  as you let go to swap the two tiles as before; Esc cancels. Alt+Shift+M (key name `move`) does the
  same with keys: arrows pick the tile, Tab the zone, Enter drops, Esc cancels; while it is on every
  key is GUICy's (a key you poll with `gy_key_down` still reads as held). With GUICY_TILING_FULL: the
  window's edges take drops too, Alt+drag moves a tile by its body and Alt+right-drag resizes it
  (`GY_KEY_MOUSE_L` / `GY_KEY_MOUSE_R` in `gy_keys_own` give those gestures to your app),
  Ctrl+Alt+Shift+arrows mark where the next tile opens (`gy_tile_presel`), a right-click on a divider opens
  Equal sizes, Swap sides, Join as tabs and Turn, and Alt+Shift+E (`equal`) is Equal sizes by key.

  ![A title drag held over a drop zone](docs/img/drop-zones.png)

- **Floating tiles, the scratchpad, auto-hide tiles (new in 0.7):** Alt+F2 (key name `float`) lifts the
  focused tile out of the layout into a card above it; drag its title to move it, an edge or a corner to
  size it; Alt+F2 again puts it back exactly where it was when nothing there changed. Alt+Shift+F1
  (`scratch_send`) sends it to the scratchpad, Alt+F1 (`scratch`) shows and hides it (several: one after
  another). Alt+F5 (`autohide`) folds it into a strip on the nearest edge (its name turned on the left
  and right); a click on the name shows it over the layout, a click elsewhere or Esc folds it,
  Alt+Shift+F5 (`autohide_show`) steps through them. The title's right-click menu has Float / Back into
  the layout (GUICY_TILING_FULL). Locked tiles never leave the layout. Your code: `gy_tile_place`,
  `gy_tile_place_get`, `gy_tile_float_rect`, `gy_tile_float_set`, and `gy_rule.place` to open a tile
  floating, in the scratchpad or folded. They save in the layout line; `GUICY_NO_OVERLAY` leaves them out.
- **Slots, regions and the closed strip (new in 0.7):** `gy_tiles_template("H0.250({tools},<docs>V0.700({editor},{log}))")`
  gives the layout named empty places: a tools column, and a docs region holding an editor over a log. A
  rule with `.slot = "log"` opens its tile in that place the first time, wherever the focus is; an empty
  slot takes no room and opens out at its old size when a tile lands in it. A rule with `.region = "docs"`
  keeps the tile inside that region: no key, drag, drop or saved line takes it out. When the user closes a
  tile (Alt+Shift+X), a strip along the bottom shows one button per closed tile; a click, Enter on it or
  Alt+Shift+W (`reopen`) brings it back, and the closed tiles stay closed after a restart (the layout line
  ends `!Find|Log`). `gy_tile_attention("Log", 1)` puts a gold dot on a tile's tab (and on whatever hides it)
  until the user looks at it; Alt+Shift+A (`attention`) goes to the oldest. `gy_tiles_gaps(6, 10)` puts gaps
  between and around the tiles, and `gy_tiles_options` turns the strip, focus follows the mouse and the
  focus border on or off. An app that adds regions to a layout people already saved should bump
  `gy_tiles_version`: an older line without the regions is refused and the template comes back.

  ![Slots with gaps, the closed strip and an attention dot](docs/img/slots.png)

- **Layout types (new in 0.7):** Alt+Shift+Period, the > key (key name `layout`), gives the focused
  tile's container the next arrangement, Alt+Shift+Comma, the < key (`layout_back`), the one before;
  arrangements the locks refuse are skipped (`gy_tiles_layouts` picks which ones it visits). With GUICY_TILING_FULL there are five
  automatic ones (`GY_ARR_MASTER`, `GRID`, `SPIRAL`, `CENTRED`, `MONOCLE`): master and stack, a grid,
  a spiral, a centred master and one tile at a time (Alt+Shift+N steps it). Alt+Enter (`master`) makes the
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
  is a common app key (full screen): list it in `gy_keys_own` and the tile key turns off with a banner.
  No default key is one Windows keeps (Alt+F4, Alt+Tab, Alt+Esc, Alt+Space, Ctrl+Esc, F10, the Win keys):
  Alt+Space always opens the window's own menu (Move, Size, Minimize, Close), as in any program.
  Give `gy_tile_keys_save` 2048 bytes (with GUICY_TILING_FULL the line is about 1,150); the `,` and `.` keys
  are named Comma and Period there.
- **Developer locks:** a rule pins a tile to a side of the window at a fixed size, and locks can stop
  the user moving, resizing, closing or stacking it. A lock can't be undone by the user: not by key,
  click or a hand-edited saved line. Only a window too small for the locked sizes, even after GUICy
  shrinks its own scale to 75 %, makes them give way, and they come back when the window grows.
  The layout reset (Alt+Shift+Backspace) is the code's layout: it puts a locked tile back where your
  code places it. A locked tile is never inside a tabbed or stacked container.

  ![Locked side panel with a padlock](docs/img/tiles-locked.png)

- **The user's own locks and layout undo (`#define GUICY_TILING_FULL`):** with GUICY_TILING_FULL the
  user may add locks of their own (`gy_tile_user_lock_allow(1)`); they never weaken yours. Alt+Shift+L (default)
  pins the focused tile: it can't be moved, resized, closed or stacked onto until Alt+Shift+L again, and its
  title shows a green padlock. Every layout change the user makes can be stepped back with
  Alt+Backspace (default; 16 steps). A right-click on a tile's title opens a menu: Lock or Unlock,
  Close, Undo layout. Rows your locks forbid are greyed and say Locked by the app. Both keys can be
  rebound (`lock=` and `undo=` in the keys line); the reset key clears the user's pins (one undo brings
  them back). With GUICY_TILING_FULL save into a buffer of `GY_TILES_LINE` bytes; a smaller one can
  return 0 once the user has locked tiles. Call `gy_tile_user_lock_allow(1)` before `gy_tiles_load`, or the
  line's user locks are dropped. A keys line saved by a GUICY_TILING_FULL build holds `lock=` and
  `undo=`; a build without the switch applies every other key in it and returns 0 for those two names.
  A line with user locks loads only in a GUICY_TILING_FULL build.

  ![A tile pinned by the user, its title menu open](docs/img/user-lock.png)

- **Workspaces (new in 0.7, `#define GUICY_TILING_FULL`):** `gy_workspaces(3)` gives the user three workspaces, each a
  layout of its own. Alt+1..3 (`workspace_1`..) show one, Alt+Shift+1..3 (`send_1`..) send the focused tile
  to one (the focus stays where you are), and Alt+Shift+P (`pin`) pins the focused tile into the pinned band:
  a strip along one side of the window that shows on every workspace, with a divider of its own (Alt+= and
  Alt+- on a root tile move it too). Alt+Shift+P again puts it back. Until `gy_workspaces` is called nothing
  changes and those keys stay yours; an app that wants workspaces only under its own control turns the keys
  off with `gy_tile_keys_load("workspace_1=none;...;pin=none")` and calls `gy_workspace_set`, `gy_tile_send`
  and `gy_tile_pin` itself (a row of numbered buttons is one click a workspace). `gy_tile_pin(name, 1)` is
  your pin: the user can never take that tile out of the band. Sends and pins are moves: a MOVE lock, the
  layout lock and a held drag refuse them; switching is a view change and works under the layout lock. Call
  `gy_workspaces` before `gy_tiles_load`. All workspaces and the band save as one line: a layout with only
  workspace 1 shown and nothing pinned saves exactly the line it saved before, but a pinned tile or a second
  workspace makes the saved line use the workspace form (`gy2:v1:W2;PL0.250:[Log];1:...;2:...`), which
  builds before workspaces refuse (an ini shared with such a build keeps that build's own layout there).
  The shown workspace is in the line, so the line changes on a switch. A saved line from a version with more
  workspaces loads, its extra workspaces gathered onto workspace 1, as `gy_workspaces` going down does. A
  MOVE-locked tile you sent with `gy_tile_send` comes back on workspace 1 from a saved line: send it again
  after `gy_tiles_load` (where a MOVE tile is belongs to your code). A plain float belongs to the workspace it
  was floated on; scratchpad and auto-hide tiles show on every workspace.

  ![Workspace 2 with the Clock pinned in the band](docs/img/workspaces.png)

- **Containers (new in 0.6):** a container holds any number of tiles and lays them out side by side,
  top to bottom, tabbed (one shown, with a tab strip) or stacked (one title row each, one shown under
  them). The app or the user can switch a container's arrangement, and switching back keeps the sizes.
  A stack holds up to 16 tabs; the tabs that fit are shown around the one picked, and the » button
  (or Alt+Shift+T) lists them all. A tile's whole name, up to 63 bytes, is saved in the layout line.

  ![Containers: tabbed and stacked](docs/img/containers.png)

  ![A stack of twelve tabs with its » list open](docs/img/tab-list.png)

- **Tables and lists (new in 0.7):** `gy_table_begin` / `gy_table_row` / `gy_table_text` / `gy_table_end` draw
  a table on the clipper: the app draws only the rows on screen, so 100 rows and 100,000 cost the
  same per frame. Rows are picked with the mouse and keys (one, or many with `GY_TABLE_MULTI`: Ctrl,
  Shift, Ctrl+A), headers sort (the app sorts its own data) and resize (drag the edge, Shift+arrows,
  a double-click fits the text), and the first `frozen` columns always show. There is no sideways
  scroll bar: columns that don't fit shrink from the right with "…", then hide behind a » that lists
  them; Left / Right, Shift+wheel and a sideways wheel page them. `GY_COLUMN_LOCK` and
  `GY_TABLE_LOCK` are final. `gy_list` is a one-column table in one call, and `gy_table_save` /
  `gy_table_load` keep the user's widths and sort in one ini line. Every scroll position is exact up
  to about 600,000 rows; above that a wheel or key scroll rounds to the float step, while Home, End
  and the bar's ends stay exact (the limit is 50,000,000 rows). After a sort the cursor is a display
  row: set `t.cursor` to the item's new place if it should follow the item.

  ```c
  static gy_column cols[] = { { "Name", 240, 0, 240, GY_COLUMN_SORT },
                              { "Size", 90, 0, 90, GY_COLUMN_SORT | GY_COLUMN_RIGHT },
                              { "Type", 120, 0, 120, GY_COLUMN_SORT | GY_COLUMN_STRETCH } };
  gy_table_init(&t, cols, 3, nfiles, GY_TABLE_MULTI);  /* once */
  t.frozen = 1; t.sel = sel; t.order = order;
  if (gy_table_begin("files", &t, 0) & GY_TABLE_SORT) sort_files(t.sort_col, t.sort_desc, order);
  for (i = t.first; i <= t.last; i++) {
      gy_table_row(i);
      gy_table_text("%s", file[order[i]].name);
      gy_table_text("%d KB", file[order[i]].kb);
      gy_table_text("%s", file[order[i]].type);
  }
  if (gy_table_end() & GY_TABLE_ACTIVATE) open_file(order[t.cursor]);
  ```

- **Pickers (new in 0.7):** `gy_color_pick` (a swatch that opens a saturation/value square, a hue bar, an
  optional alpha bar, a hex field and your preset swatches; or the same body inline), `gy_date_pick`
  (a typeable `2026-11-28` field with a calendar; `GY_DATE_DMY` / `GY_DATE_MDY`, Monday or
  `GY_DATE_SUNDAY` first, `gy_date_range` limits that nothing passes), `gy_time_pick` (24 h or
  `GY_TIME_12H`, seconds optional), `gy_combo_find` / `gy_combo_find_n` (a combo whose open field
  filters the list; 100,000 callback items cost the same per frame as 10), `gy_key_pick` (press a
  key with its modifiers; it says when the key is one of GUICy's own) and `gy_font_pick` (the
  installed faces, a size, bold and a live preview that never takes one of your 16 font slots). Each
  returns `GY_PICK_CHANGED` / `GY_PICK_DONE`; Esc puts the value back. A focused picker takes Enter
  itself (also inside a modal). The Windows key's chords and Print Screen never reach a window, so a
  key picker can't record them. Key names: `gy_tile_keys_save` now names F13-F24, Insert, the numpad
  keys and the punctuation keys (`Num0`, `Semicolon`, ...) that it wrote as a raw byte or `none`
  before, and any other key as `VK<hex>`; GUICy 0.6 and older do not read those names, while every
  older line still loads.

- **Scaling:** every size is in font units, so the whole UI follows the monitor's DPI, the screen's
  resolution, the font size and Ctrl+= / Ctrl+- / Ctrl+wheel zoom, the way VS Code does. It works per
  monitor, and follows Windows' high contrast mode.

  ![The same widgets at 125 %](docs/img/widgets-125.png)

- **Any script:** a character the font lacks comes from the first of Windows' own fonts that has it
  (Japanese, Chinese, Korean, symbols, emoji in one colour). GUICy reads the fonts' character tables
  itself, so the look stays GDI's.

  ![Mixed scripts](docs/img/any-script.png)

- **IME:** Japanese, Chinese and Korean input. The text being composed is drawn underlined at the
  caret, and the candidate list opens below it. A long commit arrives whole (up to 256 characters a
  frame), and typed text is always whole Unicode characters: surrogate pairs from WM_CHAR are joined,
  lone halves and code points past U+10FFFF are dropped. A paste into a one-line field is cut on a
  character boundary, never inside one.

  ![IME composition](docs/img/ime.png)

- **Keyboard:** Tab and Shift+Tab walk every widget, Enter or Space presses the focused one, and
  arrows step sliders and numbers. The focus outline shows only after a Tab.
- **Long labels** are cut with "…", and the whole text shows as a tooltip.
- **Your own view (new in 0.7):** `gy_drag_area(id, w, h, &d)` is a cell that draws nothing and reads the
  mouse for you: how far it moved this frame while the left, right or middle button is held (it keeps
  counting outside the cell until the release), the wheel over it (a scroll region around it doesn't
  scroll; Ctrl+wheel stays GUICy's zoom), the mouse's place in it, and which buttons were pressed or
  released. Draw your 3D view or map into `gy_last_rect()`. `gy_key_down(key)` says a key is held (for
  WASD-style keys), and `gy_wake()` may be called from any thread at any time.

  ![Polygons and ellipses](docs/img/shapes.png)

## Styles (new in 0.8)

A style is the theme plus overrides for each kind of control. `gy_style_set(GY_CTL_BUTTON,
GY_PROP_BASE(GY_STATE_HOT), 0xFF5C6270)` gives hot buttons their own fill; every prop that is not set
draws exactly as the theme says, so with nothing set every picture is the same as before.

- **Controls:** default (text, sections), button, accent, toggle, check, slider, progress, combo, field,
  list, tabs, scroll, menu, tip, tile and status. The pickers are a combo (their box) and a field (their
  text parts).
- **Props:** the border, base and text colours in five states (normal, hot, down, off and focus), the
  border width (DIPs), the corner radius and the text pad (em x 1000), the alignment, and the "on"
  colour of chosen toggles, ticked boxes and selected rows. Colours are straight `0xAARRGGBB`; 0 is a
  real colour (nothing drawn).
- **Reset:** `gy_style_clear()` drops the overrides and leaves the theme; `gy_theme_default()` brings
  back the built-in theme and leaves the overrides.
- **Font:** `gy_font_face("Cascadia Mono")` changes font 0's face. A face that is not installed falls
  back to Segoe UI, and `gy_last_error()` says so.
- **Windows' high contrast** wins: the overrides rest while it is on and come back when it goes off.
- **Ready styles:** `gy_style_ready(GY_STYLE_LIGHT)` loads one of five built-in styles: Dark (the look
  with no style), Light, High contrast, Amber terminal (a monospace face; Consolas when Cascadia Mono is
  not installed) and Paper. `gy_style_ready_name` and `gy_style_ready_text` give each one's name and
  `.gys` text. Every text in Light, Amber and Paper is at least 4.5:1 on what is under it, and 7:1 in High
  contrast; a test checks every pair.
- **Files:** `gy_style_save(path)` writes a `.gys` text file, and `gy_style_load(path)` or
  `gy_style_load_mem(text, len)` reads one. A load is all or nothing: a file with a bad line changes
  nothing, and `gy_last_error()` names the line. Unknown keys are skipped, so a newer file still loads.

```
gys 1
name = Amber terminal
font = Cascadia Mono, 15           # face, size in DIPs
theme.bg = #1a1408
theme.accent = #e0a030
button.base.normal = #2a2010
button.border.hot = #f0c060
button.border_w = 1
field.text.off = #6a5a3a
```

`#define GUICY_NO_STYLES` leaves the overrides and the file code out; the calls stay and change nothing.

## Sizes for a few widgets (new in 0.9)

`gy_size_push` changes one of the theme's sizes for the widgets until `gy_size_pop`, the way `gy_col_push`
changes a colour: the pad inside a panel, the gap between widgets, the row height, the corner radius.

```c
gy_size_push(GY_SIZE_RADIUS, 0.8f);            /* em of the theme font, like gy_theme's sizes */
gy_button("Round");
gy_size_pop();
gy_size_push(GY_SIZE_ROW_H, 2.8f);             /* a tall row; push before the row starts */
gy_button("Tall");
gy_size_pop();
```

The em value becomes whole pixels at the push by the theme's own rule, floor(em x font_px x scale + 0.5), so a
pushed size is as sharp as the theme's at every scale. A new row height ends the row already started, as
`gy_row_h` does; a new gap is used by the next `gy_row`. A control whose style sets its own radius or pad keeps
it. Pushes nest 32 deep; a pop with nothing pushed does nothing, and a size still pushed at `gy_end` goes back
to the theme's.

## Light and dark (new in 0.9)

GUICy is dark unless the app says otherwise. `gy_theme_mode(GY_THEME_LIGHT)` puts the built-in light
colours, and `gy_theme_mode(GY_THEME_SYSTEM)` follows Windows' own setting (Settings > Personalisation >
Colours > "Choose your default app mode") and changes live when the user flips it.

```c
gy_theme_mode(GY_THEME_SYSTEM);   /* once after gy_open, or every frame: it costs nothing when nothing changed */
```

- **Only the colours change.** The sizes, the font and the style overrides stay. The light colours are
  the Light ready style's: a green accent, dark gold for headings and warnings, violet for problems, no
  red and no teal. Every text is at 4.5:1 or better on what is under it; a test checks the palette's
  pairs and the texts drawn in seven scenes.
- **Your own colours** set with `gy_theme_set` stay until dark and light swap; `gy_theme_default()`
  brings the mode's own colours back. `gy_theme_light()` says which is in use. Loading a style
  (`gy_style_load`, `gy_style_ready`) is a whole look of its own and sets the mode back to dark.
- **Windows' high contrast** wins over both; the mode's colours show when it goes off.
- **The title bar** of `gy_open`'s window is dark while the theme's background is dark, whatever set
  it (the mode, `gy_theme_set` or a style). This needs Windows 11; on Windows 10 the title bar stays as
  Windows draws it. A window given to `gy_attach` is left alone.
- **With `gy_attach`,** pass `WM_SETTINGCHANGE` to `gy_event` so that `GY_THEME_SYSTEM` can follow.
- Before Windows 10 1809 there is no app mode to read, and `GY_THEME_SYSTEM` is dark.

The registry and DWM calls come from advapi32 and dwmapi, loaded at run time on first use; the import
table is still kernel32, user32 and gdi32.

## Icons (new in 0.8)

Besides its nine line icons (`GY_ICON_*`), GUICy draws **pixel icons** (`GY_PIX_*`): one-bit 16 x 16
pictures in one colour, always sharp. Each is drawn at a whole multiple of its size, max(1, floor(scale)), so
1x up to 175 % and 2x at 200 %, centred in a 16-DIP box. They never go through the font atlas: the CPU and the
GPU both sample them nearest.

```c
gy_icon(GY_PIX_FILE_OPEN);                     /* the icon alone */
gy_label_icon(GY_PIX_GEAR, "Settings");        /* the icon, then text */
if (gy_button_pix("Open", GY_PIX_FILE_OPEN)) open_file();     /* a button with both */
if (gy_button_icon("Save##tb", GY_PIX_FILE_SAVE)) save_file(); /* a square button; "Save" is its tooltip */
```

No icon data is built in by default. An app loads a set with `gy_icons_load("icons.gyi")` (or
`gy_icons_load_mem`), or sets one icon with `gy_icon_set`; an icon with no data draws nothing and keeps its
box. A `.gyi` file is text: `gyi 1`, then per icon a line `icon NAME ORIGIN` and 16 rows of hex, top first.

**raygui's icons, for testing:** with `#define GUICY_RAYGUI_ICONS` the icons of
[raygui](https://github.com/raysan5/raygui) are built in, all 256 of them. They are raygui's, by Ramon
Santamaria (raysan5), under the zlib/libpng licence (see [LICENSE-raygui-icons.txt](LICENSE-raygui-icons.txt)),
taken from raygui 5.0 and included only until GUICy has its own set. Only the data is used: the `GY_PIX_*` names
are GUICy's, and raygui's icon numbers are not part of the API. A build without the switch holds none of it.

**gyicons** (`tools/gyicons.c`, built by `build.cmd` as `build\gyicons.exe`) is the icon workshop, made with
GUICy. It has three pages:

- **Pixel icons**: a 16 x 16 grid with pen, line, box, filled box and fill tools (left button draws, right
  erases), a left-right mirror, turn, flip, invert and move, and undo for every step (one paint stroke is one
  step). A preview shows the icon at 100, 200 and 300 % on a dark and a light card and beside a label. A picture
  becomes an icon from a file (Ctrl+I), a file dropped on the window or a picture pasted from the clipboard
  (Ctrl+V), with a live threshold and invert. Each icon is marked `raygui`, `raygui-changed` or `own`, with a
  count of how many still come from raygui.
- **Glyphs**: every icon glyph of Windows' installed icon fonts (Segoe Fluent Icons, Segoe MDL2 Assets),
  searchable by name or code point, copied as `U+E721`, a UTF-8 C string or a `gy_icon_glyph(0xE721)` call.
  Only the installed fonts are read; an app must not ship them.
- **Compare**: GUICy's line icons (`GY_ICON_*`), the pixel icons and the glyphs side by side for the same idea.

It loads and saves `.gyi` files, exports a C table and a picture sheet, switches light and dark (F2), and its
About box carries raygui's credit. Without a window: `gyicons.exe --shot OUT.png W H [pixels|glyphs|compare]
[light]` draws a page, `gyicons.exe --export [IN.gyi] OUT.h` writes the C table (the built-in set, then IN), so a
build can make the table from a `.gyi`, `gyicons.exe --sheet [IN.gyi] OUT.png` writes every icon as one picture,
and `gyicons.exe --selftest` proves the tools, the import and the glyph browser off screen.

![gyicons, the pixel icon editor](docs/img/gyicons.png)

### Icon glyphs from Windows' icon fonts (new in 0.9)

Windows 11 has Segoe Fluent Icons and Windows 10 has Segoe MDL2 Assets, with mostly the same code points
(Microsoft's "Segoe Fluent Icons font" page lists them). A private-use character (U+E000 to U+F8FF) in any text
comes from the first of the two that is installed, through the same reader that finds fallback fonts:

```c
gy_button("\xEE\x9C\xA1 Search");              /* U+E721 as UTF-8, then the word */
if (!gy_icon_glyph(0xE713)) gy_icon(GY_PIX_GEAR);   /* the glyph alone; 0: no installed font has it */
char g[5]; gy_icon_glyph_utf8(0xE74E, g);      /* a code point as UTF-8, to build a label */
```

The glyph is as tall as the font (`gy_font` picks a bigger one) and centred on its line. GUICy only uses the
fonts Windows has: an app must not ship them. Where neither is installed `gy_icon_glyph` draws nothing, returns 0
and keeps its box, and `gy_icon_glyph_has(cp)` says so before a label uses the character; a font of the app's
own that has the character (`gy_font_add`) always wins.

### gyicons keys

Every action is one click or one key away. The keys work outside the text fields:

| Key | Action |
|---|---|
| 1 / 2 / 3 | the pages: pixel icons, glyphs, compare |
| Up / Down | the previous / next icon (or glyph) in the list |
| P / L / B / G / F | the tools: pen, line, box, filled box, fill |
| M | mirror left-right while drawing |
| Left mouse button | draw with the tool (the pen paints the opposite of the first pixel's value) |
| Right mouse button | erase with the tool |
| Delete | clear the icon |
| I | invert |
| H / V | flip left-right / top-bottom |
| T | turn a quarter to the right |
| Shift + arrows | move the picture one pixel |
| R | put raygui's picture back |
| O | mark the icon as your own |
| Ctrl+Z / Ctrl+Y | undo / redo |
| Ctrl+C / Ctrl+V | copy the icon's rows (or the glyph in the chosen form) / paste rows or a picture |
| Ctrl+I | make a picture file into the icon (or drop a file on the window) |
| Ctrl+O / Ctrl+S | load / save the `.gyi` file |
| Ctrl+E / Ctrl+Shift+E | export the C table / the picture sheet |
| F2 | light or dark |
| F1 | about: the keys and raygui's credit |

## Accessibility basics (new in 0.9)

No UI Automation yet, but three things Windows' own edit controls do are in, on by default:

- **Text size.** Settings > Accessibility > Text size (100 to 225 %) multiplies the font ratio of GUICy's
  scale, so the whole UI grows with it, as with `gy_font_size_set`. It is read again when Windows says a setting
  changed. `gy_text_size()` returns the percent in effect.
- **A hidden system caret** sits at the caret of the field or text box that has the keys, so Windows
  Magnifier, the text cursor indicator and IMEs follow it. It is moved only when the caret's place changes and
  goes when the box or the window loses the focus. A window only; off screen no caret call is made.
- **The caret's look.** It blinks at Windows' caret blink time (not at all when blinking is switched off
  there) and is as many lines wide as Windows' caret is pixels (1 by default).

`gy_a11y(flags)` switches each part: `GY_A11Y_TEXT_SIZE`, `GY_A11Y_SYSTEM_CARET`, `GY_A11Y_CARET_LOOK`
(`GY_A11Y_ALL` is the default, `0` is none). At Windows' defaults (Text size 100 %, a 530 ms blink, a 1 pixel
caret) every picture is what it was. The registry call comes from advapi32, loaded at run time; the import
table stays kernel32, user32, gdi32.

## File dialogs and dropped files (new in 0.9)

```c
char path[1024];
if (gy_button("Open...") && gy_file_open("Pictures|*.png;*.jpg|All files|*.*", path, sizeof path) == 1) load(path);
if (gy_button("Save as...") && gy_file_save("Text|*.txt", path, sizeof path) == 1) save(path);   /* "notes" becomes notes.txt */
if (gy_button("Folder...") && gy_file_folder(path, sizeof path) == 1) scan(path);
for (int i = 0; i < gy_dropped_files(); i++) load(gy_dropped_file(i));   /* files dropped from Explorer, for one frame */
```

- `gy_file_open`, `gy_file_save` and `gy_file_folder` show Windows' own dialogs and block until they close:
  1 with the path in the buffer (UTF-8, long paths too), 0 when the user cancelled, -1 on an error
  (`gy_last_error` names it). A path that does not fit in the buffer is an error, never a cut path.
- The filter is `"Name|pattern|Name|pattern"`; a pattern alone (`"*.png;*.jpg"`) is its own name; `NULL`
  shows every file.
- They can be called in the middle of a frame. The window takes no input while the dialog is open, GUICy
  runs no frame inside it, and afterwards no key or mouse button is left held and a drag that was going
  on has ended.
- `gy_dropped_files()` returns how many files were dropped for this frame and `gy_dropped_file(i)` their
  paths; in that frame the mouse position is the drop point. The first call turns dropping on for the
  window; an app that never calls it takes no drops.
- `ole32.dll` and `shell32.dll` are loaded at run time on the first dialog and the first
  `gy_dropped_files()` call. The import table stays `kernel32`, `user32`, `gdi32`.
- The dialogs need an apartment-threaded thread (the usual UI thread); on a thread the app made
  multithreaded they return -1. One file per dialog; `gy_file_save` offers the text already in the buffer as the file name; no start folder yet.

## Charts (new in 1.0)

![A chart with two y axes, the legend and the hover readout](tests/golden/p5_hover.png)

Charts are built in only when you write `#define GUICY_PLOT` before `#include "guicy.h"` (where
`GUICY_IMPLEMENTATION` is defined, too). Without it the library is byte for byte what it was.

```c
#define GUICY_PLOT
#define GUICY_IMPLEMENTATION
#include "guicy.h"
...
gy_plot_begin("load", 240, 0);                 /* 240 DIPs high, across the row (0: the rest of the area) */
gy_plot_axes("time (s)", "load", "MB");        /* axis names; NULL for none */
gy_plot_area("cpu", t, cpu, n, 0);             /* x NULL: x is the index */
gy_plot_line("disk", t, disk, n, 0);
gy_plot_scatter("errors", t, err, n, 0);
gy_plot_line("memory", t, mem, n, GY_PLOT_Y2); /* on the right-hand axis */
gy_plot_end();                                 /* fits, lays out and draws everything */
```

- Kinds: `gy_plot_line`, `gy_plot_area` (filled down to 0), `gy_plot_scatter` and `gy_plot_bars` (bars of
  several series stand side by side), or `gy_plot_series(name, GY_PLOT_LINE, ...)`. A NaN in y breaks a line.
- The arrays are read in `gy_plot_end`, not copied: keep them alive until then.
- Axes get "nice" ticks (1, 2 or 5 times a power of ten) and a light grid. `gy_plot_limits` and
  `gy_plot_y2_limits` set the whole view; a pair with low >= high is fitted to the data (with 5 % room above
  and below; bars and areas always show 0).
- The mouse: the wheel zooms about the mouse, a drag pans, a double-click goes back to the whole data. The
  zoom and the double-click glide through the motion core (`gy_motion` off: they jump; a drag is always 1:1).
  `GY_PLOT_LOCK_Y` keeps y still (for a time series), `GY_PLOT_NO_ZOOM` turns the mouse off.
- The hover readout: a guide line at the mouse, a dot on the nearest point of each series and their values
  in a box. `GY_PLOT_NO_HOVER` turns it off; `gy_plot_hover(&x, &y)` gives the mouse in data units.
- The legend (top right; `GY_PLOT_NO_LEGEND` hides it): a click on an entry hides or shows that series, and
  the fit leaves hidden series out.
- Big data: a line or area whose x only goes up (or is NULL) is cut down to the first, lowest, highest and
  last point of each pixel column. A 1,000,000-point line is about 3,000 draw commands and a few
  milliseconds a frame, also while zoomed. Scatter draws at most one dot per 2 x 2 pixels.
- Live data: `gy_plot_ring` keeps the newest points in your buffers. `gy_plot_ring_init(&r, xbuf, ybuf, cap)`,
  `gy_plot_ring_push(&r, x, y)` each time a value comes, and `gy_plot_ring_series("name", GY_PLOT_LINE, &r, 0)`
  in the chart. The zoom is kept as a place in the whole data, so a growing series keeps its zoom.
- Colours come from the theme: accent (green), warn (gold), bad (violet), dim text, then blends of them.
  No red, no teal. `gy_plot_color(c)` sets the next series' colour.
- `gy_plot_view(&x0, &x1, &y0, &y1)` gives the last chart's view as drawn.
- Rust: the `plot` feature; `ui.plot("id", 240.0, 0)` returns a `Plot` that borrows the data until it is
  dropped, and `PlotRing` owns a ring's buffers.
- `examples/charts.c` shows a live area chart with two y axes, bars and a 1,000,000-point line.
  `build.cmd plot` builds it, the `GUICY_PLOT` objects and `build\gytest_plot.exe` (every test plus the
  `p5_*` charts against the same goldens); `tools/gate.py` runs both as the `plot` and `gytest_plot` steps.

## Speed and size

![GUICy beside other GUI libraries](docs/img/speed.png)

The same small scene in each library, built with the same compiler and measured on one PC: three
runs each, medians. The method and every run are in [bench/compare.md](bench/compare.md), and
GUICy's own step-by-step numbers are in [BENCH.md](BENCH.md).

The library alone is about 540 kB of code and data (`guicy.o`, clang -O2, text + data, measured at 0.8.0):
about 622 kB with `GUICY_TILING_FULL`, 614 kB with `GUICY_GPU`, and 481 kB with `GUICY_NO_OVERLAY`. The comparison
above was measured at 0.6.0, when the library was about 169 kB; BENCH.md gives each group's growth.

### X-ray: see the tiles

GUICy splits the window into 64 x 64 pixel tiles and draws again only the tiles whose content changed;
when nothing changes, no frame runs and the CPU sleeps. X-ray shows it: every tile drawn again flashes
gold and fades out over half a second, and a small HUD in the corner draws each frame's time and its
redrawn tiles, and says "CPU: asleep" when no frame runs. Press F12 in the demo (or tick "X-ray: show
redrawn tiles" in its Guide panel); in your own app call `gy_debug_xray(GY_XRAY_ALL)` and
`gy_debug_xray(0)`. It is off by default and changes no pixel and no timing while off; the overlay never
makes a tile dirty, and its fade runs on a timer without running your frames, so the app still goes back
to zero CPU. CPU renderer only (with `GUICY_GPU` it stays off); `GUICY_NO_XRAY` leaves it out.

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

### Even frames and `gy_anim` (new in 0.9)

`gy_frame`'s wait now ends on a high-resolution timer (Windows 10 1803 and later), and GUICy's clock
is GetTickCount's milliseconds read from the performance counter. So `gy_animate(16)` each frame runs
62.5 frames a second, every frame 16 ms after the last; it used to land on Windows' 15.6 ms tick
(frames 15.6 or 31.2 ms apart). The timer is armed only while something asked for a frame: at rest the wait has
no end and GUICy runs 0 frames, as before. Where Windows can't make the timer, the old wait is used.
An app with its own loop (`gy_attach`) waits itself; `gy_stats.next_wake_ms` is still in GetTickCount's
milliseconds.

`gy_anim(id, target, ms)` gives a value that follows `target`:

```c
float w = gy_anim("side", open ? 240.0f : 0.0f, 150);   /* eases over 150 ms when open flips */
```

The first call for an id gives the target. When the target changes, the value eases to it from where
it is (fast first, then slower), and frames are asked for only while it moves. It reads GUICy's own
clock, so a test that sets `gy_input_time` gets exact values. It jumps to the target when Windows'
"Animation effects" setting is off, or when `ms` is 0. GUICy itself still animates nothing.

### Motion: curves, tweens, springs (new in 0.10)

`gy_anim` is now one of a small set. Each takes an id (like a label, it follows `gy_push_id`), asks for
frames only while it moves, lands exactly on its target, and can tell you when it is done:

```c
int done;
float a = gy_tween("fade", shown ? 1.0f : 0.0f, GY_MS_FAST, GY_EASE_DECEL | GY_EASE_FADE, &done);
gy_rect r = gy_tween_rect("box", target_rect, GY_MS_NORMAL, GY_EASE_STANDARD, NULL);
gy_color c = gy_tween_color("fill", hot ? hot_col : base_col, GY_MS_FAST, NULL);
float x = gy_spring("knob", on ? 20.0f : 0.0f, 250, 1.0f, NULL);   /* zeta 1: no overshoot */
```

- **Curves** (`gy_ease(kind, t)`): `GY_EASE_OUT` (the default, `gy_anim`'s), `LINEAR`, `IN`, `INOUT`,
  `OUT_QUINT`, `BACK_OUT` (overshoots a little), and the published cubic-bezier tokens: Material 3
  `STANDARD` (0.2, 0, 0, 1), `DECEL` (0, 0, 0, 1), `ACCEL` (0.3, 0, 1, 1), `EMPH_DECEL` (0.05, 0.7, 0.1, 1),
  `EMPH_ACCEL` (0.3, 0, 0.8, 0.15); Fluent 2 `EASY` (0.33, 0, 0.67, 1), `EASY_MAX` (0.8, 0, 0.2, 1),
  `DECEL_MAX` (0.1, 0.9, 0.2, 1), `ACCEL_MAX` (0.9, 0.1, 1, 0.2), `ACCEL_MID` (1, 0, 1, 1). Every curve
  gives exactly 0 at the start and 1 at the end.
- **Times**: `GY_MS_FAST` 100, `GY_MS_NORMAL` 200, `GY_MS_SLOW` 300 (Fluent 2's faster, normal, slow).
- **A new target** mid-way starts from the value shown at that moment, so nothing jumps. A spring keeps
  its speed.
- **Springs** are solved exactly for the time since the last frame, so they land in the same place at
  30, 60 or 250 frames a second.
- **Turning it off**: `gy_motion(GY_MOTION_FULL)` (the default), `gy_motion(GY_MOTION_REDUCED)` (only fades
  and colour changes run; nothing moves, grows or springs) or `gy_motion(GY_MOTION_OFF)` (every change is
  instant). Windows' "Animation effects" off counts as off; `gy_motion_level()` says which level is in
  force. Mark an opacity tween with `| GY_EASE_FADE` so it still runs at the reduced level.
- **Tests**: on the fake clock (`gy_input_time`), step 16 ms until `gy_anim_busy()` is 0; after that GUICy
  asks for no frame. A settled tween draws exactly what motion off draws.

### Scrolling and lists in motion (new in 0.10)

Scroll regions, tables, lists, text boxes and trees now move smoothly. You do not change your code.

- **The mouse wheel**: one notch glides 3 rows in about a quarter of a second. Quick notches add up: the
  place it goes to is kept exactly (no rounding), even 100,000 rows down a table. A touchpad's small steps
  still move at once, 1:1, because Windows already smooths them.
- **Jumps from code and keys**: `gy_scroll_set`, `gy_scroll_here` and a table's Up / Down / PgUp / PgDn /
  Home / End glide too. A text box's wheel and its scroll while you drag a selection past an edge glide.
- **A thrown scroll-bar thumb**: drag the thumb fast and let go while it still moves, and the content coasts
  on and slows to a stop (no bounce at the ends). Held still, it stays where you let go. While you hold
  the thumb it follows the mouse exactly.
- **Trees and headers**: `gy_tree` opens and folds smoothly; its arrow turns. The new `gy_header(label)` /
  `gy_header_end()` is a full-width collapsing heading (its children are not indented). While one folds
  shut it still returns 1 for the few frames of the fold, so keep drawing its children as usual.
- **Table and list selection**: in a one-select table or `gy_list`, the selected row's fill slides to the
  new row.
- **Your own rows** (`gy_list_key`): start each row with its own key and end the last one. A new key grows
  in, a removed key's space closes up, and rows that change places slide there:

```c
for (i = 0; i < n; i++) {
    gy_list_key(items[i].id);            /* unique in this list */
    gy_checkbox(items[i].name, &items[i].done);
}
gy_list_key_end();
```

- **Turning it off**: all of this is movement, so `gy_motion(GY_MOTION_REDUCED)` or `GY_MOTION_OFF` (or
  Windows' "Animation effects" off) makes every change instant, exactly as in 0.9.

### Focus, tabs and shared moves (new in 0.10)

These need no code; they follow `gy_motion` like the rest:

- **Focus ring**: after Tab, the keyboard focus ring glides from the last control to the next (150 ms).
  A scroll or a resize under the same control moves it 1:1.
- **Tabs**: in a tile stack, the shown tab's fill slides to the new tab (200 ms), and the new page fades
  in (150 ms).
- **Light and dark**: `gy_theme_mode` fades the colours to the other mode (250 ms). A `gy_theme_set`,
  `gy_theme_default` or style load mid-way stops the fade.
- **Floating tiles**: a tab dragged out of a floating tile flies home to it on Esc or a drop on nothing,
  and a tile dropped into a floating tile flies in, as docked tiles do.

Fades (the page and the colours) still run at `GY_MOTION_REDUCED`; the moves run only at `GY_MOTION_FULL`.

Two calls are new:

```c
gy_rect at = gy_connect("photo", r);   /* a shared-element move */
gy_caret_glide(1);                     /* off by default */
```

- `gy_connect(key, r)` returns the rect to draw at. When the same key was drawn somewhere else, even many
  frames or a page ago, it flies from there to `r` (250 ms, decelerate). For a list item that opens as a
  detail view, call it with the same key in both places.
- `gy_caret_glide(1)` lets an edit box's caret glide along its line (60 ms). A jump to another line, or
  further than two lines' height, is instant.

### Controls feedback (new in 0.10)

The controls use these tweens themselves, with no change to your code. With motion off, and once a
change has settled, every control draws exactly what 0.9 drew.

- **Buttons** (all kinds, and chips): hover eases in and out over 100 ms; a press goes down at once and
  eases back up when you let go. A toggle button eases between off and on.
- **Check box**: the box eases to the accent colour, the tick draws on from the left, and an unticked
  mark fades out.
- **Switch**: the knob slides across on a spring (no overshoot); the track colour eases.
- **Radio**: the dot grows from nothing (a move: full motion only).
- **Slider**: arrow keys, Page Up/Down, Home/End, the wheel and a new value from the app make the knob
  glide. A mouse drag stays exactly under the mouse.
- **Progress bar**: a jump in `gy_progress` glides over 200 ms.

New calls:

```c
gy_progress_busy();               /* work of unknown length: a segment runs along the bar */
gy_spinner("Loading");            /* a ring of dots stepping round, then the label (NULL: none) */
gy_skeleton(200, 12);             /* a loading placeholder 200 x 12 DIPs with a light band sweeping across */
gy_text("%d files", gy_anim_count("files", nfiles, GY_MS_SLOW));   /* a number that counts up to its value */

if (bad_input) gy_shake("Name");  /* three small swings over 300 ms */
gy_shake_begin("Name");
gy_edit("Name", name, sizeof name);   /* anything drawn between begin and end moves with the shake */
gy_shake_end();
```

The spinner, skeleton and busy bar ask for frames only while you draw them (the spinner 8 a second).
At `GY_MOTION_REDUCED` colours, the spinner and the skeleton run, but knobs, dots, bars and shakes
jump; at `GY_MOTION_OFF` everything is still.

### Popups, menus and toasts in motion (new in 0.10)

Nothing to call: with motion on, the library's own popups move by themselves.

- **Menus, combo lists, context menus and `gy_popup_begin` layers** open with a reveal (the list grows
  down from its top edge, or up when it opens above its box) and a fade, over 150 ms. They close with a
  100 ms fade: the last picture of the list fades out after your code stops drawing it.
- **Submenus** keep their open delay and fade in and out over 83 ms. **Tooltips** keep their 500 ms delay,
  then fade in and out over 83 ms.
- **Inner windows** (`gy_window_begin`) fade in and grow from 92 % about their middle when they open, and
  fade out when they close. **Modals** fade in with their dim background, and fade out.
- **Toasts**: `gy_toast("Saved", 3000)` shows a short note at the bottom right for 3 s (0 or less: 4 s).
  It slides up and fades in, then fades out; newer ones stack below, and the rest move to make room.
  A toast never takes the keys or a click. Up to 6 at once (a 7th pushes out the oldest).
  `gy_toast_count()` says how many are shown. While a toast waits, GUICy draws no frames: it sets one
  timer for the toast's end.
- **Turning it off**: `gy_motion(GY_MOTION_REDUCED)` keeps the fades but drops the reveal and the grow and
  the toast's slide; `gy_motion(GY_MOTION_OFF)` (or Windows' "Animation effects" off) makes all of it
  instant, and the pictures are exactly those of 0.9.
- Images inside a popup do not fade (they show at full strength while the rest fades).

## Log view and debug inspector (new in 1.0)

```c
static gy_log lg;                              /* zeroed: made on first use */
gy_log_init(&lg, 0);                           /* optional; needed before other threads add (0: 1,000,000 lines) */
gy_log_add(&lg, GY_LOG_INFO, "started");
gy_log_addf(&lg, GY_LOG_WARN, "disk %d%% full", 93);
gy_log_add_mt(&lg, GY_LOG_ERROR, "from a worker thread");   /* any thread */
gy_log_view("log", &lg, 0, 0);                 /* in the frame: the bar and the lines */
```

- `gy_log_view` draws a bar (Info, Warnings, Errors and Debug toggles, a search box, Copy, Follow) and the
  lines. Warnings are gold, errors violet, debug lines dim. `GY_LOG_NOBAR` shows only the lines.
- The search is a piece of text, case-blind for ASCII. `gy_log_filter` sets the kinds and the search
  from code; `gy_log_shown` and `gy_log_shown_line` read the result.
- Follow keeps the newest line in sight. Scrolling up stops it; scrolling back to the end, or the Follow
  box, starts it again (`gy_log_follow`).
- Copy (or `gy_log_copy`) puts the shown lines on the clipboard; Ctrl+C in the list copies the cursor line.
- Other threads call `gy_log_add_mt`. The line waits in a queue under a lock, and `gy_wake` asks for a
  frame once per burst; the UI thread takes the queue in `gy_log_view`, `gy_log_drain` or `gy_log_add`.
- When the log is full, the oldest eighth goes. A million lines cost one pass to search, and a frame
  draws only the rows on screen (in the test: 1,000,000 lines added in about 0.25 s, a search in about
  50 ms, a scroll frame under 1 ms). Nothing runs while no line comes.
- Build with `GUICY_DEBUG` for two checks. Every frame, two focusable widgets with one id (one label used
  twice, without `##`) are caught: the first such id goes to `gy_last_error` and `OutputDebugString`
  once. `gy_debug_inspect(1)` frames the widget under the mouse in gold, with a note: its id, rect,
  hot, active and focus; duplicates get a violet frame. Without `GUICY_DEBUG` none of this is built.
- `gy_debug_stats()` returns frames, tweens (in use and moving), fades, state slots, the frame size, the
  draw list and memory, and with `GUICY_DEBUG` the duplicate counts.

## Tree view, drag and drop, property grid (new in 1.0)

**`gy_tree_view`** draws a whole tree in one call. You keep the nodes in one array, in order: each node's
children come right after it, one `depth` deeper. Only the rows on screen are drawn, so a tree of 100,000
nodes still takes well under a millisecond a frame.

```c
static gy_tnode nodes[] = {
    { "Animals", 0, GY_TNODE_OPEN }, { "Cats", 1 }, { "Dogs", 1 },
    { "Rocks", 0, GY_TNODE_KIDS },             /* children not loaded yet */
};
static gy_treestate tv = { GY_TREEVIEW_MULTI };
int r = gy_tree_view("files", nodes, 4, 300, &tv);
if (r & GY_TREEVIEW_LOAD) { /* add the children of node tv.load right after it, then draw again */ }
if (r & GY_TREEVIEW_ACTIVATE) open_file(tv.activate);
```

- **Choosing rows**: a click chooses a row. With `GY_TREEVIEW_MULTI`, Ctrl+click adds or removes a row,
  Shift+click chooses a range, and dragging from beside the labels draws a box that chooses the rows it
  touches. GUICy sets `GY_TNODE_SEL` on the chosen nodes and `GY_TNODE_OPEN` on the open ones.
- **Keys** (after a click or Tab): Up / Down, PgUp / PgDn, Home / End. Left folds a node, or goes to its
  parent. Right opens a node, or goes to its first child. Enter activates, Space chooses. Typing jumps to the
  next row that starts with what you typed. With `GY_TREEVIEW_MULTI`: Shift with the keys chooses a range,
  Ctrl+Up / Down moves without choosing, Ctrl+Space adds or removes, Ctrl+A chooses every row shown.
- **Children on demand**: a node with `GY_TNODE_KIDS` shows an arrow before it has children. When it opens,
  `tv.load` names it and the result has `GY_TREEVIEW_LOAD`.
- **Motion**: opened children grow in and the rows below slide (`gy_list_key`), and the arrow turns.
  Give each node its own `key` so the slides stay right when you add nodes.

**Drag and drop** inside the app. Mark a widget as a source and another as a target, with a type name so
only the right things land:

```c
gy_button("Apple");
gy_drag_source("fruit", &apple_id, sizeof apple_id, "Apple");   /* the text on the floating copy */
gy_button("Basket");
const int *got = gy_drop_target("fruit", GY_DROP_INTO, NULL);
if (got) put_in_basket(*got);
```

- A drag starts once the mouse moves 4 pixels with the button held. A copy of the source floats after the
  mouse on a soft spring. Let go on a target and the copy settles into it; let go anywhere else, or press
  Esc, and it flies back home as it fades.
- `sides` (`GY_DROP_BEFORE`, `GY_DROP_INTO`, `GY_DROP_AFTER`) picks an insert line above or below the target,
  or a box around it. The marker glides from one target to the next. `*where` says which side was used.
- `gy_drag_active(type)`, `gy_drag_data(&size)` and `gy_drag_cancel()` help you show where things may go.
- In a tree, `GY_TREEVIEW_DRAG` lets rows drag onto rows. On the drop the result has `GY_TREEVIEW_DROP`
  and `tv.drop_from`, `tv.drop_to` and `tv.drop_where` say what to move. A node never drops into itself.
  Dragging near the top or bottom edge scrolls the tree.

**Box select in your own lists**: call `gy_box_select(id, NULL)` after a region's widgets. Then, after each
item, `gy_box_hit()` is 1 when the band covers it, 0 when not, and -1 when no band is drawn:

```c
for (i = 0; i < n; i++) {
    if (gy_select(items[i].name, items[i].sel)) items[i].sel = !items[i].sel;
    int h = gy_box_hit(); if (h >= 0) items[i].sel = h;
}
gy_box_select("items", NULL);
```

**`gy_propgrid`** is a two-column property editor made of the usual fields: names on the left, editors on
the right, and folding groups.

```c
gy_prop_grid_begin("light", 0.4f);              /* the names take 40 % of the width */
gy_prop_text("Name", name, sizeof name);
if (gy_prop_group("Shape")) {                  /* starts folded; a click opens it */
    gy_prop_float("Size", &size, 0.1f, 0, 10);
    gy_prop_int("Count", &count, 0, 9);
    gy_prop_group_end();
}
gy_prop_bool("Visible", &visible);
gy_prop_enum("Kind", &kind, "Point\0Spot\0Sun\0");
gy_prop_color("Colour", &argb);
gy_prop_grid_end();
```

`gy_motion(GY_MOTION_OFF)` (or Windows' "Animation effects" off) makes all of this instant: the floating copy
sits on the mouse and nothing flies back. `GY_MOTION_REDUCED` keeps only the fades.

### Commands, the command palette and info bars (new in 1.0)

- **Commands**: `if (gy_command("File: Save", GY_KEYCODE(GY_MOD_CTRL, 'S'))) save();` names a command
  and its key (0 for none). It returns 1 on the frame the command runs: its key was pressed, it was
  picked in the palette, or the app called `gy_command_run("File: Save")`. A plain key (no Ctrl or Alt)
  does not fire while an edit box has the keys. Up to 128 commands.
- **The palette** is opt-in: call `gy_command_palette()` once a frame, first after `gy_begin`. Then
  Ctrl+Shift+P (or `gy_command_palette_open()`) opens a box with a search field and the list. The search
  is fuzzy: type the letters in order ("fs" finds "File: Save"); word starts and runs of letters rank
  first. Each row shows its key at the right. With nothing typed, the commands you ran last come first.
  Up/Down and PgUp/PgDn choose, Enter or a click runs, Esc or Ctrl+Shift+P closes. It works by keys alone.
- Menu rows with a shortcut (`"&Open\tCtrl+O"`) join the list as "File: Open" once their menu has been
  drawn while the palette is on, and the tile actions that have a key join as "Tile: focus left" and so
  on. Picking one presses its key on the next frame, so your own key check runs it.
- **Info bars**: `gy_info_bar("Saved##save", GY_INFO_SUCCESS, &show)` draws a bar across the layout with
  a coloured stripe and border (`GY_INFO_INFO`, `_SUCCESS`, `_WARNING`, `_ERROR`: the theme's dim text,
  good, warn and bad colours, never red) and a close button. The button sets `show = 0`, and the call
  returns 1 on that frame. Call it every frame: it slides open and shut through the motion core; closed
  and at rest it takes no space. With `gy_motion(GY_MOTION_REDUCED)` or `GY_MOTION_OFF` it appears and
  goes at once.

## GPU renderer (optional, `GUICY_GPU`)

`#define GUICY_GPU` before the implementation turns on a hybrid renderer, **on by default** in that
build (`gy_desc.render` = 0 = `GY_RENDER_AUTO`), with no other change to the app. Direct3D 11 is
loaded at run time (only `d3d11.dll`; the import table stays kernel32, user32, gdi32). Each kind of
changed frame (small, big, an image job) goes to whichever of the CPU and the GPU measured faster on
that machine, and a live race picks who presents (GDI, or a flip swap chain on a child window). Ties
go to the CPU. `gy_renderer_name()` says what draws and why; `gy_log_hook` gets the same lines.

- `GUICY_RENDER=cpu` in the environment, or `gy_renderer_set(GY_RENDER_CPU)`, always gives today's CPU
  renderer back. `GUICY_NO_GPU` drops the GPU part even where `GUICY_GPU` is defined.
- The implementation must be compiled as C (the D3D calls use the C interfaces).
- **The pixels are the CPU's.** The shaders redo the CPU's maths exactly; division and square root are
  corrected to the correctly rounded result, and on each new device GUICy itself checks division,
  square root and blending against the CPU at start-up and logs it. A GPU that fails is not used
  (Windows' software WARP device, for one, is refused here: its blending does not round to nearest).
- **Build the implementation without fast-math contraction.** clang ignores GUICy's
  `#pragma clang fp contract(off)` under `-ffp-contract=fast` (and so under `-ffast-math`), and gcc's
  `-ffast-math` also drops the NaN handling a zero-length line relies on. A build with `-ffast-math`
  (`__FAST_MATH__`) gets the CPU renderer only, and says so. clang's `-ffp-contract=fast` on its own
  cannot be seen from the code: do not use it for the file that holds the implementation.

### Changing the shaders (`gyshader`)

`guicy.h` never compiles HLSL. The bytes of its four shaders come from `shaders/guicy.hlsl` through
`build\gyshader.exe` (built by `build.cmd`, which also runs its `--self-test` and `--check`). It uses
Windows' own `d3dcompiler_47.dll` at build time only.

| Command | What it does |
|---|---|
| `gyshader` | compile and write the block between the `GY__SHADERS` markers in `guicy.h`, only if it changed (through a temp file) |
| `gyshader --check` | compare only; on a difference it names the array and the line in `guicy.h` |
| `gyshader --info` | each shader's size and the instance struct's offsets |
| `gyshader --disasm ps` | the disassembly of one entry (`vs`, `ps`, `vs_full`, `ps_kit`) |
| `gyshader --self-test` | test the tool on copies in `work\tmp` |
| `--hlsl FILE`, `--header FILE` | use other files than the repo's |

Exit codes: 0 = done or equal, 1 = differs or a pixel shader has a float `min`/`max` (it must use a
compare, so a NaN behaves as on the CPU), 2 = error. Compile errors come as `path(line,col): error`.

## Rust

`bindings/rust` is a Rust crate (`guicy`) with no crates.io dependency at all: its own `build.rs` compiles
`guicy.h` with clang for `x86_64-pc-windows-gnu` (the only target for now) and links it with gdi32 and
user32. `guicy::sys` is the whole public header, generated by `tools/r1gen.py`; the safe layer is a `Gui`
(one per process, it stays on its thread), a frame `Ui` with one method per widget, a `Waker` for other
threads, and owned images, tables and text buffers. Text is never a C format: format it with `format!`.

```rust,no_run
let mut gui = guicy::Gui::open(&guicy::Desc { title: "Hello", w: 320, h: 120, ..Default::default() }).unwrap();
let mut clicks = 0;
while let Some(mut ui) = gui.frame() {
    ui.text(&format!("Clicked {clicks} times"));
    if ui.button("Click me") { clicks += 1; }
}
```

From another repo, pin a commit (cargo finds the crate inside the repo by its name):
`guicy = { git = "https://github.com/Balderding/guicy", rev = "<commit>", features = ["gpu"] }`.
Features: `tiling_full`, `gpu`, `no_overlay`, `no_asm`, `use_crt` (the C switches of the same names). Use
`panic = "unwind"` in your release profile on this target. Every test of the crate:
`python -I tools\low.py bindings\rust\test.cmd`. More in `bindings/rust/README.md`.

## gystyler

`tools/gystyler/gystyler.c` is a style editor made with GUICy (`build.cmd gystyler` builds it and runs
its self test). Every kind of control is on one page, in every state, drawn live in the style being
edited. Click a control to see its props: each colour with a picker, the theme field it falls back to
and a set / unset box; then the edge width, radius, pad, alignment and the "on" colour. Start from a
ready style, undo every step, open and save `.gys` files (Windows' own dialogs, or drop a `.gys` on
the window), and export a C header for `gy_style_load_mem`. A tool bar holds every file and undo
action. Below the controls, a gallery shows the other widget families in the style: icon glyphs, an
image, a table, a tree, switches, a knob and more, with a Compact / Theme / Roomy preview of
`gy_size_push`. The theme's sizes are sliders, and the page follows them live.

A style can have a light variant, saved beside it as `NAME.light.gys`. The tool bar's Dark, Light and
System buttons (or F9) choose what the page shows and edits: Light makes the variant from the Light
ready style the first time; System shows the one Windows asks for and follows it when it changes.
Opening either file opens both. The export then holds both strings; load the one Windows asks for with
`gy_style_load_mem(gy_theme_mode(GY_THEME_SYSTEM) ? gy_style_NAME_light : gy_style_NAME, -1)`.

A contrast panel lists every pair the test checks and marks a miss with a "!". Above the table, the
picked pair (or the weakest one) is shown as it is and as fixed: the fix moves only the front colour's
lightness, keeps its hue, never makes a red or teal colour, and never breaks another pair that uses
the same colour. Apply fix (Ctrl+F) or Fix all (Ctrl+Shift+F) is one undo step.

Keys: Ctrl+N new, Ctrl+O open, Ctrl+S save, Ctrl+E export, Ctrl+1 to Ctrl+5 the ready styles, Ctrl+Z /
Ctrl+Y undo and redo, F8 / F7 the next / previous control (Tab walks the widgets), Delete unsets the
focused prop, Ctrl+F / Ctrl+Shift+F contrast fixes, F1 the keys, F2 rename, F5 every state on the page,
F6 a magnifier, F9 Dark / Light / System. Undo brings back each step's file too, and a ready style
(Ctrl+1 to Ctrl+5) starts a new, unsaved file.

Without a window, for builds: `gystyler --sheet OUT.png light` draws a picture sheet of a style,
`gystyler --shot OUT.png W H paper light` draws the editor with a light variant,
`gystyler --header in.gys out.h` writes the C header that Ctrl+E exports, and `gystyler --check a.gys
light ...` runs the contrast test on each style (a file or a ready name; a file's light variant too),
prints every miss and exits 1 when there is one.

## gylayout (new in 0.8)

gylayout is a layout designer made with GUICy (`build\gylayout.exe`; its source is in `tools/gylayout/`).
You put rows, item rows, splits, N-way splits, docks, panes, scroll regions, panels, trees, tiles and
tables on a canvas at your app's size, fill them with widgets, and set each one's id, label, sizes and
flags. The canvas is GUICy's own drawing of the layout: gylayout draws it with the same calls the
generated C makes, in a hidden copy of itself. Click the canvas or the outline to select a node; the
panel on the right shows its values and applies them as you type (a value the checks refuse waits,
and the status bar says why).

- **Files.** It saves a `.gyl` file (plain text, described in [docs/gyl-format.md](docs/gyl-format.md))
  to open and edit again. The same layout always gives the same bytes. A file with any mistake is
  refused as a whole, with the line and the reason.
- **Generated C.** The C code button writes `<name>.h` and `<name>.c` beside the `.gyl`: a
  `<name>_state` struct with a field for each value and each click (`ok_clicked`, `volume`,
  `name[64]`, ...), `<name>_setup(&s)` to call once after `gy_open`, and `<name>_frame(&s)` to call every
  frame. It holds exactly the calls you would write by hand, with your ids and labels.
- **New in 0.9.** A layout can have a theme (`theme light` or `system`: `<name>_setup` calls
  `gy_theme_mode`), icon glyphs (an `icon` node, or a `glyph` before a button's, toggle's or link's
  label), pictures (an `image` node: `gy_image_load` in setup, `gy_image` in the frame; the path is
  relative to the `.gyl` on the canvas and to the app's working folder in the app), and theme sizes for
  any node and what it holds (`pad`, `gap`, `row_h`, `radius` in em: `gy_size_push` ... `gy_size_pop`).
  Older `.gyl` files load and save unchanged. The designer opens and saves with Windows' own dialogs
  (`gy_file_open`, `gy_file_save`), opens a `.gyl` dropped on its window, has cut, copy and paste of a
  node and what it holds, icons on its toolbar, and its own dark, light or system colours (F7; the
  canvas keeps the layout's theme).
- **The gate.** `build.cmd gylayout` builds the designer and, for each sample in
  `tools/gylayout/samples/`, builds a program from the generated C at `-Werror` and checks that its
  picture is byte for byte the designer's canvas. It also checks that bad files are refused, runs the
  designer's own self test, and draws the designer's page off screen.
- **Run it:** `gylayout [file.gyl]`. With no window: `gylayout --shot OUT.png W H [file.gyl]` (the
  designer's page), `--canvas OUT.png W H file.gyl` (the layout alone), `--gen file.gyl DIR`,
  `--resave in.gyl out.gyl`, `--selftest`.

Keys (outside text boxes; each action is also a button):

| key | action |
|---|---|
| R, I, H, N, Z, K | add a row, items row, split, N-way split, pane, dock |
| P, O, F, U, T, Shift+T | add a panel, scroll region, tree, tile, table, table column |
| L, W, S, Shift+L, . | add text, wrapped text, a section, a link, a spacer |
| B, A, G, X, C, Q | add a button, accent button, toggle button, switch, check box, radio |
| M, J, Y, V, D, E | add chips, a slider, a number box, a progress bar, a combo, a field |
| Shift+I, Shift+P | add an icon glyph, a picture |
| Delete, Ctrl+D | delete the selection (and what it holds), duplicate it |
| Ctrl+X, Ctrl+C, Ctrl+V | cut, copy it (and what it holds); paste into the selection, else after it |
| Ctrl+Up, Ctrl+Down | move it before the node above, after the node below |
| Ctrl+Right, Ctrl+Left | move it into the node above (as its last child), out of its parent |
| [ and ] (Shift: ten steps) | its size one snap step smaller or bigger (the snap is 1, 2, 4, 8 or 16 DIPs) |
| Up, Down, Left, Right, Home | select the node above, below, the parent, the first child, the layout |
| Ctrl+Z, Ctrl+Y (Ctrl+Shift+Z) | undo, redo (200 steps; New and Open can be undone too) |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | new, open, save, save as |
| Ctrl+G | generate the C |
| F5, F6, F7 | draw the canvas again; show or hide the outlines; the designer's colours: dark, light, system |

A new node goes into the selection when it can hold it, else after it; a change the checks refuse
(a pane outside a split, a dock in a scroll region) is not made, and the status bar says why.

## Examples, tools and docs (new in 1.0)

- **Docs:** [docs/index.md](docs/index.md) has a page per area: getting started, widgets, layout and tiles,
  motion, looks, files, tools, testing and Rust. The [cheat sheet](docs/cheatsheet.html) links to them.
- **Examples:** eight small, commented programs in `examples/`: `hello`, `form`, `table`, `ide` (a dock
  IDE with tiles), `anim` (an animation tour with a motion level switch), `toasts` (toasts, a popup, a
  modal), `files` (file dialogs, dropped files) and `docks`, plus the Rust `hello.rs` in `bindings/rust`.
  Each builds alone and has a `--render OUT.bmp [light]` run (`examples/example_shot.h`) that draws it
  off screen. `python -I tools/examples_check.py` builds each with clang and gcc and checks its dark and
  light pictures against `examples/golden.txt` (`--update` writes it, `--png DIR` makes PNGs).
- **gylayout:** nodes for the 0.10 widgets (`spinner`, `skeleton`, `toast`, `connect`, `header`,
  `listkey`), and a preview grid at 100, 150 and 225 %, dark and light (F8, or `--grid OUT.png file.gyl`).
- **gystyler:** the 0.10 widgets in the gallery; a colour-blind preview (protan, deutan, tritan) and
  `--cvd style...`, which flags colour pairs that merge, and `--cvd-shot`; `--diff A.gys B.gys`.
- **gyicons:** undo and redo over every edit; 16, 20 and 24 px with a hand fix per size (kept in
  `FILE.gyi.sizes`, so the `.gyi` format is unchanged) and `--export-sizes`; `--used DIR` lists the icons
  your code uses and the ones it does not.
- **gate.py:** new steps `gyshader` (its self test), `examples_render`, `rust_hello` (skipped without
  cargo) and `gate_selftest`.

## Building and testing

- Built and tested with clang 23 (MinGW target) and MinGW gcc 16, at `-Wall -Wextra -Werror`. MSVC is
  not tested yet.
- gcc users of 0.6.0 and older: on an AVX2 CPU, a MinGW gcc build at `-O1`, `-O2` or `-Os` could crash in
  the AVX2 pixel kernels. gcc copied a 32-byte vector to the stack with an aligned move, and Win64 only aligns the
  stack to 16 bytes. This is fixed in 0.6.1: the helpers are always inlined, and `build.cmd gcc` checks gcc's
  output at every optimisation level. To work around it in an older version, build with `-O3`, or add
  `-Wa,-muse-unaligned-vector-move`, or set `GUICY_ISA=sse2` in the environment. Details are in BENCH.md.
- `build.cmd` builds the tests, the demo, the bench scene, the benchmarks and gylayout into `build\`. It expects an LLVM setup
  script; see the top of the file.
- `build\gytest.exe` runs 499 tests off screen (621 in a `GUICY_TILING_FULL` build). Each draws its picture with all three pixel kernels,
  which must agree byte for byte, and compares a hash against `tests/golden/hashes.txt` (PNGs for
  people sit beside it). `gytest --windowed` runs 27 more with real windows on a desktop of its own, so
  they never take your focus. `build\gytest_rgi.exe` runs the same tests with raygui's icons built in.
- **One command for every check: `tools/gate.py`.** `python -I tools\gate.py` (or `all`) runs the release gate:
  the build, gytest, gytest_full, gytest `--old-theme`, gytest_rgi, the gyicons self test, the NO_OVERLAY build and
  its two test hosts, the gcc build and gytest_gcc, the examples, the no-CRT scan, the gylayout and gystyler gates, the gyshader self test, the examples'
  pictures, the Rust hello and `r1gen --check`. `quick` runs only the build, gytest, gytest_full, gyicons and r1gen. Name steps to run only
  those (`gate.py gytest_gcc` builds `gcc` first; `--no-deps` skips that). Each step prints one line, PASS or FAIL,
  its time and its test count; a failure shows its last lines. It stops at the first failure unless you add
  `--keep-going`. `--jobs N` (default 2) sets crtscan's parallel compiles. The output of each step is in
  `work\gate\NAME.log`, the summary in `work\gate\summary.txt` and `summary.json`; the exit code is 0 only when
  every step passed. Everything runs hidden and below normal priority. `--list` shows the steps; `--selftest`
  tests the runner. In a worktree, set `GUICY_LLVM_ENV` to your `env.cmd` first, as for `build.cmd`.
  Not in the gate: `build.cmd native` (needs this PC's CPU), `t3cmp` (needs a base commit), and the timing
  tools (`speed_gate.py`, `speed_rounds.py`, `baseline.py`), whose results depend on how busy the PC is.
  The helpers the check scripts share (finding the compiler, reading a DLL's exports) are in `tools/gytools.py`.

## Not in this version

- The GPU renderer in a default build: it is built in only with `GUICY_GPU` (above), and its picture on a
  shown window (the switch, live resizing, presents that are not occluded) has not been seen by a person yet.
- A second top-level window.
- Colour emoji, and right-to-left or complex-script shaping.
- Anything but Windows.

## Licence

MIT: see [LICENSE](LICENSE).

The pixel icons built in with `GUICY_RAYGUI_ICONS` are raygui's, by Ramon Santamaria (raysan5),
https://github.com/raysan5/raygui, under the zlib/libpng licence: see
[LICENSE-raygui-icons.txt](LICENSE-raygui-icons.txt). They are included for testing until GUICy has its own set.
