# Changelog

What changed in each GUICy version, for people who use the library. Function and define names are
exactly as in `guicy.h`. How to move an app from 0.5 to today is in [UPGRADING.md](UPGRADING.md).
GUICy's own step-by-step numbers (sizes, timings, tests) are in [BENCH.md](BENCH.md).

## 1.0.0 (2026-12-27)

1.0 freezes the API and every saved format for all of 1.x. Apps built against 0.9 or 0.10 build
unchanged; see [UPGRADING.md](UPGRADING.md). It also has everything listed under 0.10 below,
which was never released on its own.

### Added
- **Charts** behind `GUICY_PLOT` (`gy_plot_*`): lines, scatter, bars, areas, two y axes, ring
  buffers for live data, hover and zoom.
- **Log view and debug inspector:** `gy_log_*` (a log other threads can add to, with filter and
  follow), `gy_debug_inspect` and `gy_debug_stats`.
- **Tree view, drag and drop, property grid:** `gy_tree_view`, `gy_drag_source`, `gy_drop_target`,
  `gy_drag_*`, and `gy_prop_grid_begin` with the `gy_prop_*` rows.
- **Command palette and info bars:** `gy_command`, `gy_command_palette`, `gy_command_run`,
  `gy_info_bar`; box selection with `gy_box_select`.
- **Examples, tools and docs** for each of these (see the README).
- **Version numbers:** `GUICY_VERSION_MAJOR`, `GUICY_VERSION_MINOR`, `GUICY_VERSION_PATCH`,
  `GUICY_VERSION_NUM` and `gy_version()`.
- **One call for the whole state:** `gy_state_save` and `gy_state_load` write and read the view,
  the tile layout, the tile keys, the app's tables and the style as one `gystate 1` text. In Rust:
  `Gui::state_save`, `Gui::state_load` and `Gui::version`.
- **Format documents:** `docs/gys-format.md`, `gyi-format.md`, `gyl-format.md`, `tiles-format.md`,
  `table-format.md`, `view-format.md`, `keys-format.md` and `state-format.md`.
- **Budgets:** the size and speed budgets are written in BENCH.md and checked by
  `gate.py budgets`.

### Changed
- **25 names (the 1.0 API review):** the old names stay as macros for 1.0 and go in 1.1;
  `GUICY_NO_COMPAT` hides them. The Rust crate has the old names as `pub use` aliases.

| 0.10 name | 1.0 name |
|---|---|
| `gy_get_stats` | `gy_stats_get` |
| `gy_allow_user_lock` | `gy_tile_user_lock_allow` |
| `gy_splitn` | `gy_split_n` |
| `gy_keys_owned` | `gy_keys_own` |
| `gy_font_size` | `gy_font_size_set` |
| `gy_render_set` | `gy_renderer_set` |
| `gy_push_col` | `gy_col_push` |
| `gy_pop_col` | `gy_col_pop` |
| `gy_push_size` | `gy_size_push` |
| `gy_pop_size` | `gy_size_pop` |
| `gy_menubar_begin` | `gy_menu_bar_begin` |
| `gy_menubar_end` | `gy_menu_bar_end` |
| `gy_check3` | `gy_check_tri` |
| `gy_field_int` | `gy_field_i` |
| `gy_field_float` | `gy_field_f` |
| `gy_count` | `gy_anim_count` |
| `gy_on_log` | `gy_log_hook` |
| `gy_error` | `gy_error_show` |
| `gy_today` | `gy_date_today` |
| `gy_premul` | `gy_color_premul` |
| `gy_tile_layouts` | `gy_tiles_layouts` |
| `gy_propgrid_begin` | `gy_prop_grid_begin` |
| `gy_propgrid_end` | `gy_prop_grid_end` |
| `gy_treeview` | `gy_tree_view` |
| `gy_infobar` | `gy_info_bar` |

- **Saved lines:** the view line starts with `gyv1;` and the tile keys line with `gyk1;`. Both
  readers still take the 0.9 / 0.10 lines; a later version number is refused and changes nothing.
- **Frozen:** every `GY_*` enum and flag keeps its value (a test checks a sample of each).

### Fixed
- A build with both `GUICY_NO_STYLES` and `GUICY_NO_OVERLAY` failed on an unused function.
  build.cmd now builds that combination, and one with `GUICY_NO_COMPAT`.

### Tests
- Every reader (`.gys`, `.gyi`, `.gyl`, tile, table, view, keys and state lines) is fed 5,000
  deterministic mutations of a valid text and loads 0.9 fixtures. A refused text must leave
  everything as it was.

## 0.10 (not released yet)

### Added
- **Tile motion:** a tile dragged by its title shows a card that follows the pointer; a drop flies
  the tile into its slot, Esc or a drop on nothing flies the card home, and the swap keys
  (Alt+Shift+arrows) and the other moving tile keys slide the tiles to their new places. Frames run
  only while something moves. `gy_motion(0)`, or Windows' "Animation effects" off, turns it all off:
  then every move is instant, as in 0.9.

## 0.9.0 (2026-12-25)

Six new features. The exe's import table is still kernel32, user32 and gdi32: every other DLL is
loaded at run time, the first time it is needed.

### Added
- **Even frames:** `gy_frame` waits on a high-resolution timer (Windows 10 1803 and later), so
  `gy_animate(16)` runs 62.5 frames a second. `gy_anim(id, target, ms)` gives a value that eases to
  its target and asks for frames only while it moves. At rest GUICy still runs no frames.
- **Accessibility basics:** Windows' Text size (100 to 225 %) grows the whole UI; a hidden system
  caret follows the edit caret, so Magnifier and IMEs find it; the caret blinks at Windows' rate and
  width. `gy_a11y(flags)` turns each part on or off, `gy_text_size()` reads the percent.
- **Pictures:** `gy_image_load` and `gy_image_load_mem` read PNG, JPEG, BMP, GIF, ICO and TIFF
  through Windows Imaging Component; `gy_image_size` gives the size and `gy_image_pixels` copies the
  pixels out. `gy_clipboard_image_set` and `gy_clipboard_image_get` copy and paste pictures
  (`CF_DIBV5`). Ctrl+C on a table or list copies the selected rows as tab-separated text.
- **Sizes and icon glyphs:** `gy_push_size` / `gy_pop_size` change the pad, gap, row height or corner
  radius for some widgets. Private-use characters in any text come from Segoe Fluent Icons or Segoe
  MDL2 Assets; `gy_icon_glyph`, `gy_icon_glyph_has` and `gy_icon_glyph_utf8` help with them.
- **Light and dark:** `gy_theme_mode(GY_THEME_LIGHT)` gives built-in light colours (every text at
  4.5:1 or better); `GY_THEME_SYSTEM` follows Windows' app mode live. The title bar of `gy_open`'s
  window is dark while the theme is dark (Windows 11).
- **File dialogs and dropped files:** `gy_file_open`, `gy_file_save` and `gy_file_folder` show
  Windows' own dialogs, also in the middle of a frame; `gy_dropped_files()` and `gy_dropped_file(i)`
  give the files dropped from Explorer. Dropping files is opt-in.
- **Tools:** gyicons gets drawing tools, picture import, a glyph page and a compare page; gylayout
  gets file dialogs, drop to open, cut, copy and paste, and light and dark; gystyler gets a light
  variant beside each style and contrast fixes (Ctrl+F, Ctrl+Shift+F).

### Changed
- Text size is on by default, so the UI is bigger above 100 %.
  `gy_a11y(GY_A11Y_ALL & ~GY_A11Y_TEXT_SIZE)` turns it off.
- `gy_file_save` offers the text already in the buffer as the file name. Set `buf[0] = 0` for none.

### Fixed
- A file dialog opened while an edit box had the keys no longer loses the caret for Magnifier.
- With `GY_THEME_SYSTEM`, a flip of Windows' app mode while a file dialog was open is no longer lost.
- A root dock right after the root menu bar is allowed now.
- `gy_image` with no image (a failed load) now takes its place and sets `gy_last_rect`.

## 0.8.2 (2026-12-10)

A fix release. No API change.

### Fixed
- **Text input:** a long paste into a one-line field is cut on a character boundary; typed text is
  always whole Unicode characters; a long IME commit arrives whole.
- **Number fields:** a field that disappears while being typed into no longer costs another field its
  text.
- **`%d` numbers** past the range of `int` show the nearest end instead of a wrong number.
- **Long lists:** `gy_scroll_rows` works past 2^31 pixels of content.
- **Dates:** calendar cells before 1601 and after 9999 are blank; `gy_date_range` with a huge year no
  longer swaps its limits.
- **Saved view settings:** `gy_view_load` matches whole keys only.
- **Glyph cache:** an out-of-bounds read once a font's ASCII table was full is gone.
- **Empty lists:** `gy_combo` and `gy_button_split` with no items work.
- **NULL arguments:** `gy_tiles_save`, `gy_view_save`, `gy_combo` and `gy_popup_open` report an error
  through `gy_last_error` instead of crashing.
- Many fixes in gylayout, gystyler and gyicons. gystyler is now a download of its own.

### Changed
- gylayout refuses names that start with a capital letter, `_` or `gy_`, and names that a C library
  or `windows.h` macro would replace. A `.gyl` file with such a name must be renamed. A `tab_of`
  longer than 39 bytes is refused instead of cut.

## 0.8.1 (2026-12-06)

A fix release. No API change.

### Fixed
- **Sliders with a step** snap only a value the user moved, and no longer report a change in every
  frame.
- **High contrast:** text on the highlight colour stays readable (4.5:1 or better).
- **Style files:** a bad `#` colour is a bad line; `gy_style_save` never leaves half a file.
- `gy_font_face` refuses a face name with `,` or `#`.
- **Icon files:** `gy_icons_load_mem` fails cleanly past 16 MB; comments and tabs in the header load.
- `gy_button_pix` takes the button style's text pad and alignment.
- The gylayout and gyicons tools are downloads of their own.

## 0.8.0 (2026-12-05)

### Added
- **Styles:** the theme plus overrides for each kind of control (`gy_style_set` with `GY_CTL_*`,
  `GY_PROP_*` and `GY_STATE_*`), saved and loaded as `.gys` files (`gy_style_save`, `gy_style_load`,
  `gy_style_load_mem`). `gy_font_face` changes the main font, `gy_style_clear` drops the overrides,
  `gy_theme_default` brings back the built-in theme. `GUICY_NO_STYLES` leaves it out. With nothing
  set, every picture is the same as in 0.7.
- **Pixel icons:** one-bit 16 x 16 icons (`GY_PIX_*`), always sharp: `gy_icon`, `gy_label_icon`,
  `gy_button_pix`, `gy_canvas_icon`, and `gy_button_icon` with a `GY_PIX_*`. Load a set with
  `gy_icons_load` / `gy_icons_load_mem`, set one with `gy_icon_set`, write one with `gy_icons_save`.
  `GUICY_RAYGUI_ICONS` builds in raygui's 256 icons for testing (zlib licence,
  [LICENSE-raygui-icons.txt](LICENSE-raygui-icons.txt)).
- **Tools:** gyicons (`tools/gyicons.c`), a pixel icon editor, and gylayout (`tools/gylayout/`), a
  layout designer that writes C code.
- `gy_field` returns `GY_EDIT_ESC` when Esc let the keys go.
- A cheat sheet of every public function: [docs/cheatsheet.html](docs/cheatsheet.html).

## 0.7.0 (2026-12-03)

### Added
- **Lists and tables:** sorting, frozen columns, columns that don't fit go behind a », and tables
  of 100,000 rows at flat cost (`gy_table_begin`, `gy_table_row`, `gy_table_cell`, `gy_table_text`,
  `gy_table_end`, `gy_table_save` / `gy_table_load`, `gy_list`).
- **More buttons, sliders and edit boxes:** `gy_switch`, `gy_check3`, `gy_radio` / `gy_radios`,
  `gy_button_icon`, `gy_button_image`, `gy_button_toggle`, `gy_button_split`, `gy_button_repeat`,
  `gy_link`; `gy_slider_ex` (step, ticks, format, log scale), `gy_vslider`, `gy_range` / `gy_range_i`,
  `gy_knob`, `gy_spin` / `gy_spin_i`; `gy_field`, `gy_field_int`, `gy_field_float` (password, number,
  search and read-only fields); and `gy_textbox`, a multi-line text box with word wrap, undo, the IME
  and the clipboard that stays fast with a 10 MB text.
- **Pickers:** colour (`gy_color_pick`, `gy_color_swatches`, `gy_color_hex`, `gy_color_parse`),
  date and time (`gy_date_pick`, `gy_date_range`, `gy_time_pick`, `gy_today`), font (`gy_font_pick`),
  key (`gy_key_pick`) and a find list (`gy_combo_find`).
- **Windows inside the window and modals:** `gy_window_begin` / `gy_window_end` / `gy_window_raise`,
  `gy_modal_open` / `gy_modal_begin` / `gy_modal_end` / `gy_modal_close` (not in `GUICY_NO_OVERLAY` builds).
- **Docks and item rows:** `gy_dock_begin` / `gy_dock_end`, `gy_items_begin` / `gy_items_end` with a »
  menu for items that don't fit, N-way splits (`gy_splitn`), sticky headings (`gy_section_sticky`).
- **Tiling:**
  - Drop zones when you drag a tile's title: split to a side, stack as a tab, or (holding Ctrl) swap.
    Alt+Shift+M does the same with keys.
  - With `GUICY_TILING_FULL`: user locks (`gy_allow_user_lock`, `gy_tile_user_lock`), layout undo
    (`gy_layout_undo`), the title's right-click menu, and the layout types master, grid, spiral,
    centred and monocle (`gy_tile_master`). `gy_tile_layouts` is in every build.
  - Floating tiles, a scratchpad and auto-hide tiles (`gy_tile_float_set`, `gy_tile_float_rect`), and
    tile slots and placement rules (`gy_tile_place`, `gy_tile_place_get`); these need the overlay
    layer, so `GUICY_NO_OVERLAY` leaves them out.
  - Attention dots
    (`gy_tile_attention`), a strip of closed tiles to reopen (`gy_tiles_closed`, `gy_tile_reopen`),
    gaps between tiles (`gy_tiles_gaps`), focus that follows the mouse (`gy_tiles_options`), and
    layout templates (`gy_tiles_template`).
- **Menus:** a menu bar with drop-downs and submenus (`gy_menubar_begin` / `gy_menubar_end`,
  `gy_menu_begin` / `gy_menu_end`, `gy_menu_item`, `gy_menu_check`, `gy_menu_radio`,
  `gy_menu_divider`, `gy_menu_active`). Alt or F10 opens the bar, Alt+letter opens a menu, and
  Shift+F10 or the menu key opens the right-click menu from the keyboard.
- **Workspaces** (`GUICY_TILING_FULL`): up to 9 layouts and a pinned band shown on all of them
  (`gy_workspaces`, `gy_workspace`, `gy_workspace_set`, `gy_tile_send`, `gy_tile_workspace`,
  `gy_tile_pin`). Alt+1..9 switches, Alt+Shift+1..9 sends the focused tile, Alt+Shift+P pins it. With
  one workspace (the default) nothing changes and the saved line is the same as before.
- **Keys:** a key table you can read and rebind (`gy_key_name`, `gy_key_parse`, `gy_key_clash`,
  `gy_key_down`).
- **Optional GPU renderer** (`GUICY_GPU`): a Direct3D 11 path that gives the same pixels as the CPU
  renderer (`gy_render_set`, `gy_renderer_name`). `GUICY_NO_GPU` keeps it out.
- **`GUICY_NO_OVERLAY`:** a smaller build without the overlay layer (inner windows, in-app modal
  dialogs, floating tiles and tile placement).
- **`GUICY_FORMAT_CHECK`:** define it and the compiler checks the format strings of `gy_text`,
  `gy_text_col` and `gy_table_text`. It is off unless you define it.
- **Rust bindings:** a crate in `bindings/rust`.
- `gy_on_log`: get GUICy's own log lines.

### Changed
- The library grew from about 169 kB at 0.6.0 to about 497 kB (default build, clang -O2). README's
  size section gives the numbers for the other builds.
- **Default tile keys are Alt+Shift letters now**, so none can clash with a menu's Alt+letter: flip
  Alt+Shift+F, zoom Alt+Shift+Z, close Alt+Shift+X, next tab Alt+Shift+N (they were Alt+F, Alt+Z,
  Alt+W and Alt+T). A keys line saved before keeps the keys it holds.
- The keys that preselect where the next tile goes are Ctrl+Alt+Shift+arrows (Ctrl+Alt+arrows rotate
  the screen on many Intel graphics drivers).
- Alt+Space goes back to Windows (the system menu).

### Fixed
- Everything fixed in 0.6.1 (below).
- A tab's back place that names a tile that floats later is kept when the layout is loaded, so
  save, load and save again gives the same line (`GUICY_TILING_FULL`).
- The zoom step no longer swings between 80 % and 85 %: it steps up only to a zoom that fits.
- `GUICY_NO_CRT` builds no longer call `strlen` (clang put one in the tile line).
- A window no longer redraws for every Windows setting change (`WM_SETTINGCHANGE`), only when high
  contrast turns on or off.
- A table row's right-click menu belongs to the row it was opened on.
- A drop-down menu over an inner window takes the click; the button under it no longer lights up.
- The scrollbar thumb has a border, so it stays visible against its track in every theme.
- **A paste could read past the clipboard's memory:** when another program put text with no end
  marker on the clipboard, pasting it into a field or text box read beyond that program's block.
  GUICy now reads no further than the block.

## 0.6.1 (2026-12-01)

A fix release on top of 0.6.0. Nothing else changed.

### Fixed
- **gcc on AVX2 CPUs:** a MinGW gcc build at `-O1`, `-O2` or `-Os` could crash in the AVX2 pixel
  code (gcc moved a 32-byte vector to the stack with an aligned move, and Win64 only aligns the stack
  to 16 bytes). The SIMD helpers are always inlined now.
- **A long `%s` could hang:** `gy_text` and friends hung when a `%s` argument filled the text buffer.
- **Format arguments:** in `gy_text`, `gy_text_col` and `gy_table_text`, `%5d`, `%lld`, `%X`, `%p`,
  `%zu` and other conversions with flags, a width, a precision or a length did not take their own
  argument, so a later `%s` read the wrong one. Every conversion takes its own argument now, and
  `INT_MIN` and `%f` of inf or NaN print correctly.

## 0.6.0 (2026-11-29)

### Added
- **Containers:** a container holds any number of tiles side by side, top to bottom, tabbed or
  stacked (`gy_tile_arrange`). A stack whose tabs don't fit shows a » that lists them all
  (Alt+Shift+T). `gy_tile_rect` gives a tile's place, `gy_tiles_version` tells when the layout
  changed.
- **Fewer frames:** a mouse move that changes no hit test runs no frame at all, and a frame that
  draws the same as the last one hashes no tiles. Every picture stays the same. `gy_speed(0)` turns
  it off, `gy_speed_get` reads it.
- `gy_again`: ask for one more frame when your app changed, during a frame, something a widget drawn
  earlier in that frame shows.
- The demo (`examples/demo.c`) shows every feature in one window.

### Changed
- Apps that relied on "every mouse move runs a frame" need a small change; see
  [UPGRADING.md](UPGRADING.md).

## 0.5.0 (2026-11-23)

The first public release: an immediate-mode GUI for Windows in one C header, with its own CPU
renderer (scalar, SSE2 and AVX2 kernels that give the same bytes), redrawing only the 64x64 tiles
that changed, and no CPU use while nothing happens.

- Widgets: text, buttons, check boxes, choices and chips, sliders, number and edit boxes, combo
  boxes, trees, progress bars, tooltips, right-click menus, popups, scroll regions, split panes,
  images and a canvas.
- Tiling: tiles split, stack as tabs, swap, grow, zoom and close by key or mouse, and the layout saves
  as one line (`gy_tiles_save` / `gy_tiles_load`). Developer locks that the user can't undo.
- Scaling with DPI, font size and Ctrl+zoom, per monitor, plus Windows' high contrast mode.
- Any script, through Windows' own fallback fonts; Japanese, Chinese and Korean IME input.
- MIT licence.
