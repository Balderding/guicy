# Upgrading from GUICy 0.5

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
