# Upgrading GUICy

- **0.9 or 0.10 to 1.0:** the next section.
- **0.5 to 0.9:** the numbered sections after it.

The full list of changes is in [CHANGELOG.md](CHANGELOG.md).

## 0.9 / 0.10 to 1.0

In short: **an app that builds against 0.9 or 0.10 builds against 1.0 unchanged**, and every file
and ini line it saved loads in 1.0. Three things to know:

### 25 functions have new names

The old names still work in 1.0: they are macros for the new ones. They go away in 1.1. Define
`GUICY_NO_COMPAT` before including `guicy.h` to check that your app no longer uses them. Nothing
else about these functions changed (same arguments, same results).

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

The last four (`gy_propgrid_*`, `gy_treeview`, `gy_infobar`) only ever existed in 1.0 work
before the release. In the Rust crate the old names are `pub use` aliases of the new ones.

### Two saved lines get a version at the start

- `gy_view_save` now writes `gyv1;zoom=1.10;font=15` (0.10: `zoom=1.10;font=15`).
- `gy_tile_keys_save` now writes `gyk1;focus_left=...` (0.10: `focus_left=...`).

1.0 reads both the old and the new lines. A 0.9 or 0.10 build reading a 1.0 view line skips the
`gyv1` part. A 0.9 or 0.10 build reading a 1.0 keys line applies every key and returns 0 (it does
not know the `gyk1` part). So if two versions of your app share one ini, load the keys line and
ignore that 0.

The other formats were versioned already and do not change: `.gys` (`gys 1`), `.gyi` (`gyi 1`),
the tile line (`gy2:v<n>:`), the table line (`gyt1:`), `.gyl` (`gyl 1`). Each format is now
written down in `docs/<format>-format.md`, and each reader is fuzz-tested.

### One call saves everything

`gy_state_save(buf, cap, tables, ntables)` writes the view, the tile layout, the tile keys, your
tables and the style as one text; `gy_state_load(text, tables, ntables)` reads it back. You can
keep your five separate ini lines, or move to the one text. See `docs/state-format.md`.

### Version checks

`GUICY_VERSION_MAJOR`, `GUICY_VERSION_MINOR`, `GUICY_VERSION_PATCH` and `GUICY_VERSION_NUM`
(`MAJOR*10000 + MINOR*100 + PATCH`) are for `#if` checks; `gy_version()` returns the number of
the library that is built in.

---

## Upgrading from GUICy 0.5


How to move an app built against 0.5.0 to 0.9.0. In short: **every 0.5 function is
still there with the same signature**, so an app keeps compiling. What can change is when frames run,
and which keys the tiles use. The full list of changes is in [CHANGELOG.md](CHANGELOG.md).

(Checked by comparing the public part of `guicy.h` at v0.5.0 with v0.9.0: no function removed, no
signature changed; about 170 functions added. No function was renamed in any release either.)

## 1. Frames run less often (0.6.0)

Since 0.6.0 a mouse move that changes no hit test runs no frame, and the second pass after a move
runs only when the first one changed something. Two things to check in your app:

- **Don't count frames per move.** A loop that assumes "one move = two frames" is wrong now. Run
  frames while `gy_wants_frame()` says so.
- **Call `gy_wake()` when something outside a frame changes what you draw.** Your own timer, worker
  thread or file watcher must call `gy_wake()` (or use `gy_animate`). In 0.5 the change showed on the
  next mouse move, because every move ran a frame; now it shows on the next click, key, animation or
  wake. (It never showed with a still mouse in 0.5 either, so this was always a bug in the app.)
- If your app changes, during a frame, something that a widget drawn earlier in that same frame
  shows, call `gy_again()` to get one more frame.

`gy_speed(0)` turns all of this off if you need the old behaviour while you change your app.
An app that feeds its own input through `gy_input_mouse` decides itself when to run frames, as before.

## 2. Tile keys moved to Alt+Shift (0.7.0)

The default tile keys no longer use a plain Alt+letter, so they can't meet a menu's Alt+letter:

| Action | 0.5 / 0.6 | 0.7 and later |
|---|---|---|
| flip | Alt+F | Alt+Shift+F |
| zoom | Alt+Z | Alt+Shift+Z |
| close | Alt+W | Alt+Shift+X |
| next tab | Alt+T | Alt+Shift+N |

A keys line your app saved before keeps the keys it holds (`flip=`, `zoom=`, `close=`, `next_tab=`).
If your own docs or help text name these keys, update them. The tile preselection keys are
Ctrl+Alt+Shift+arrows, and Alt+Space goes back to Windows.

## 3. Size

The library is bigger: about 169 kB at 0.6.0 and about 497 kB at 0.7.0 (default build), and more since. If size
matters, `GUICY_NO_OVERLAY` leaves out the overlay layer (inner windows, modals, floating tiles), and the GPU renderer is only built in
with `GUICY_GPU`.

## 4. gcc builds before 0.6.1

If you build an older version with MinGW gcc, an AVX2 CPU could crash in the pixel code at `-O1`,
`-O2` or `-Os`. Upgrade to 0.6.1 or later. If you can't: build with `-O3`, or add
`-Wa,-muse-unaligned-vector-move`, or set `GUICY_ISA=sse2` in the environment.

## 5. Format strings

`gy_text`, `gy_text_col` and `gy_table_text` now handle flags, widths, precisions and lengths (`%5d`,
`%lld`, `%X`, `%p`, `%zu`) correctly (0.6.1). If you worked around the old behaviour, for example by
formatting numbers yourself first, you can drop that. Define `GUICY_FORMAT_CHECK` to have the compiler
check your format strings.

## 6. Rebuild for 0.7.0

`gy_desc`, `gy_stats` and `gy_rule` got new last fields in 0.7.0, so they changed size. Rebuild
everything with the new header. `gy_desc d = {0}` and designated initializers work as before. Other
behaviour that changed in 0.7.0:

- A plain drop of a tile's title beside a tile now splits that tile. Hold Ctrl as you let go for the
  old swap.
- There are many new default keys (see [CHANGELOG.md](CHANGELOG.md)). If your app uses one, list it
  in `gy_keys_owned` or rebind it in the keys line. Alt+Enter is a common one.
- In `gy_menu_item`, `&` before a letter marks the menu letter (`&&` draws one `&`).
- `gy_attach` apps must return when `gy_event` returns 1.

## 7. gylayout names (0.8.2)

gylayout refuses names that start with a capital letter, `_` or `gy_`, and names that a C library
or `windows.h` macro would replace. Rename them in a `.gyl` file from 0.8.1 before it loads. A
`tab_of` longer than 39 bytes is refused.

## 8. Text size, file names and clipboard pictures (0.9.0)

- Windows' Text size now grows the whole UI by default. To turn that off, call
  `gy_a11y(GY_A11Y_ALL & ~GY_A11Y_TEXT_SIZE)`.
- `gy_file_save` offers the text already in its buffer as the file name. If you reuse a path buffer,
  set `buf[0] = 0` first to offer none.
- If you built against the 0.9 feature branch before the release: `gy_clip_image` is now
  `gy_clipboard_image_get`, and `gy_clip_image_set` is now `gy_clipboard_image_set`. The old names
  were never in a release.
