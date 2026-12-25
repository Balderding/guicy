# GUICy 0.10: release plan

Plan only, 2026-12-25, on main 4f40b34 (v0.9.0). No code changed. Read first: plans/research-next.md
(the ranked gap list), work/release/notes-0.9.0.md, README.md, the public part of guicy.h, and the
three tools under tools/.

Rules every item keeps: C11; the import table stays kernel32, user32, gdi32 (anything else through
`LoadLibraryW` on first use); no CRT; idle is 0 frames; every existing golden stays bit-exact (new
features add new goldens only); no red and no teal colours, in dark and light themes; every test runs
off screen, with stand-ins for OS calls.

Sizes use research-next.md section 1's measured units (estimates there ran 2-4x low before those
units were used, so treat these as the middle of a range, not a promise). kB = `guicy.o` text + data,
clang -O2, default build.

---

## 1. What 0.9 finished from research-next.md

| # | Gap | State |
|---|---|---|
| 1 | Even frame pacing (high-resolution waitable timer) | **Done in 0.9** |
| 2 | Accessibility basics (system caret, Text size, caret blink and width) | **Done in 0.9** |
| 3 | Icon glyphs from Segoe Fluent Icons / MDL2 Assets | **Done in 0.9** |
| 4 | Light theme, follow Windows' mode, dark title bar | **Done in 0.9** |
| 5 | Pictures from files and memory (WIC) | **Done in 0.9** |
| 6 | Clipboard pictures and table copy as tab-separated text | **Done in 0.9** |
| 7 | Per-widget size overrides (`gy_push_size`) | **Done in 0.9** |
| 9 | Small animation helpers (`gy_anim`) | **Done in 0.9** |
| 11 | File dialogs and file drop | **Done in 0.9** |
| 8 | One app-state line and a theme line | Half done: `gy_style_save` / `gy_style_load_mem` give the theme text (gystyler uses it); one `gy_state_save` that gathers view, tiles, keys, tables and style is still open |
| 10, 12-29 | Debug inspector, log view, property grid, toasts, ... UIA, RTL | Open |

So the "o1 Windows polish" and "f1 Files and pictures" waves of research-next.md section 4 are
complete. The next items in Master Control's order (section 7) were the log view, the command
palette and charts. This plan keeps that order near the top.

---

## 2. Features for 0.10, ranked by value to app authors

### F1. Log view (`gy_log`) - research item 12

**Why.** Every one of the user's tools has a log tile, and the README's own examples do. Today authors
fake it with a read-only `gy_textbox` (no colour per line, no ring, no follow-the-tail). Dear ImGui
ships it only as a demo ("Example: Log"); a built-in one is a real lead over ImGui, Nuklear and microui.

**API sketch.**
```c
typedef struct gy_logbuf gy_logbuf;                 /* opaque; app owns the memory */
gy_logbuf *gy_log_make(void *mem, int bytes);       /* ring of lines in the app's memory (no CRT malloc) */
void gy_log_add(gy_logbuf *b, int kind, const char *fmt, ...);   /* kind: GY_LOG_INFO/OK/WARN(gold)/BAD(violet) */
void gy_log_clear(gy_logbuf *b);
int  gy_log(const char *id, gy_logbuf *b, float h, int flags);   /* GY_LOG_FOLLOW, GY_LOG_FILTER, GY_LOG_TIME */
```
Mouse and Shift selection, Ctrl+A, Ctrl+C, a filter field (W4's `gy__find_core`), the W1 clipper so a
million lines cost the same as fifty. Follow-the-tail stops when the user scrolls up and comes back at
the bottom.

**Size.** 9-14 kB; 2 agent-days.

**Risks.** Adding lines from another thread: say plainly it is UI-thread only, or add a small locked
`gy_log_add_mt` that wakes the frame with `PostMessage`. A new line must cost one frame, not a frame
every line (coalesce). Kind colours must pass 4.5:1 in both themes.

**Off-screen test.** Golden pictures of a log at top, middle and tail, dark and light; a stubbed clock
adds 1,000,000 lines and frame cost is checked against a 50-line log; scripted input for selection,
Ctrl+C (clipboard stand-in), filter; frame count is 0 over 60 s idle with no new lines.

### F2. Command palette (Ctrl+Shift+P) - research item 16

**Why.** It serves the user's "every action one key away" rule best, and makes GUICy's 40-odd Alt keys
findable. VS Code taught every developer to expect it; no other C immediate-mode library has one.
The menu bar (W2) is built now, so its key table and menu rows can be reused.

**API sketch.**
```c
void gy_command(const char *name, const char *keys);   /* register this frame; 1 on the frame it is run */
int  gy_command_run(const char *name);                 /* same name: returns 1 when picked in the palette */
void gy_palette_open(void);                            /* or GY_KEY Ctrl+Shift+P when gy_palette_keys(1) */
```
Rows: the app's commands, every menu item seen last frame, every tile action, with their keys. Fuzzy
match, recent first.

**Size.** 8-12 kB; 2 agent-days.

**Risks.** Collecting menu items every frame touches the hot path and the speed audit: only collect
while the palette is open (one extra frame to fill it). The default key must pass the key-clash
check; make it opt-in.

**Off-screen test.** Scripted keys open it, type "sav", pick with Enter; check the right `gy_command_run`
returned 1. Goldens of the open palette in both themes. Speed gate: the closed palette adds 0 cost.

### F3. Charts, lines-only first cut (`GUICY_PLOT`) - research item 23

**Why.** The most-wanted add-on in the ImGui world (ImPlot); Nuklear's `nk_chart` and raygui have only
the simplest forms. The bench and stats screens of the user's tools need it, and 0.9's frame pacing
means live plots now move evenly.

**API sketch.**
```c
int  gy_plot_begin(const char *id, float w, float h, int flags);  /* axes, grid, legend */
void gy_plot_axes(const char *x_label, const char *y_label);
void gy_plot_line(const char *name, const float *x, const float *y, int n);
void gy_plot_ring(const char *name, const float *y, int n, int start);   /* live ring buffer */
void gy_plot_end(void);   /* wheel zoom, drag pan, double-click fit, hover readout */
```
Bars, scatter and heatmaps are 0.11.

**Size.** 10-14 kB for this cut; 3 agent-days. Behind its own switch (Master Control's Q2).

**Risks.** 10,000-point lines need one min/max per pixel column, or they cost too much. A live plot
dirties its whole area each frame (fine, it only draws while data changes). Round-number tick choice
must use no CRT `log10`/`pow`: own small helpers.

**Off-screen test.** Goldens of fixed data sets (sine, steps, one huge spike, 1e6 points); scripted
wheel and drag check the axis range numbers exactly; tick labels checked as text; build with and
without `GUICY_PLOT` keeps every old golden.

### F4. Debug inspector and duplicate-id warning (`GUICY_DEBUG`) - research item 10

**Why.** Duplicate ids are the commonest immediate-mode bug, and the repo is public. ImGui has its
Metrics window and ID Stack Tool; GUICy has only `gy_get_stats`. The duplicate-id check alone saves
new users hours.

**API sketch.**
```c
void gy_debug_window(int *open);   /* hovered widget id and rect, frame cost, counts, dirty tiles tinted */
/* always on under GUICY_DEBUG: two widgets with one id in one frame -> one gy_on_log line, both outlined */
```

**Size.** 6-8 kB, 0 kB in the default build; 1.5 agent-days.

**Risks.** The duplicate check must be cheap (a hash set per frame) and say each pair once, not each
frame. The overlay draws on its own layer band and takes no focus.

**Off-screen test.** A test app makes two buttons with one id: exactly one log line, golden of the
outline. Default build proves size and pictures unchanged.

### F5. Toasts and info bars - research item 14

**Why.** Every app needs "Saved", "Export failed" or "Update ready" without a modal box. WinUI has
InfoBar; ImGui users add imgui-notify. It never takes focus, which fits the user's focus rules.

**API sketch.**
```c
void gy_toast(const char *text, int kind, int ms);        /* stacked in a corner; Esc or click closes */
int  gy_toast_action(const char *text, int kind, int ms, const char *button);  /* 1 when pressed */
int  gy_infobar(const char *id, const char *text, int kind, int flags);        /* inline; GY_INFOBAR_CLOSE */
```

**Size.** 7-10 kB; 1.5 agent-days.

**Risks.** The timeout must ask for one wake at the deadline (one timer), not frames while waiting, so
idle stays 0 frames. Slide-in uses `gy_anim` and jumps when Windows' animations are off.

**Off-screen test.** Stubbed clock: a 3,000 ms toast causes exactly the frames for its slide in, one at
timeout and its slide out; goldens in both themes; scripted Esc and click.

### F6. Tree view with selection and keys - research item 20

**Why.** File, scene and asset trees are in most tools. `gy_tree` today is a fold-out row with no
selection and no keys beyond Tab. Win32, WinUI and ImGui (with its clipper and multi-select) all do
more.

**API sketch.**
```c
typedef struct { int id, parent, depth, flags; const char *text; } gy_treenode;   /* app gives a flat list */
int gy_treeview(const char *id, gy_table *sel, int (*node)(void *u, int i, gy_treenode *out),
                void *u, int n, float h, int flags);   /* GY_TREE_MULTI, GY_TREE_CHECKS */
int gy_treeview_opened(void);   /* the node opened this frame (load children on demand) */
```
Arrows, Left/Right fold, type-ahead, Ctrl/Shift select (reusing W1's selection), clipper to a million
nodes. `gy_tree` stays as it is.

**Size.** 15-22 kB; 3 agent-days.

**Risks.** The largest item here; keep the flat-list model so the clipper stays simple. Stable ids are
the app's job: say so in the docs.

**Off-screen test.** A 1,000,000-node generated tree: scripted keys walk it, fold and select; selection
state checked exactly; frame cost stays flat; goldens of a small tree.

### F7. One state line (`gy_state_save` / `gy_state_load`) - rest of research item 8

**Why.** Apps now save the view, tiles, tile keys, each table and the style with five calls and five
lines. ImGui's imgui.ini does it in one. Small, low risk, and every app with tiles gains.

**API sketch.**
```c
int gy_state_save(char *buf, int cap);      /* one [guicy] block; returns bytes or the size needed */
int gy_state_load(const char *text, int n); /* unknown keys skipped; red/teal colours refused with gy_last_error */
void gy_state_table(const char *name, gy_table *t);   /* register a table to be in the block */
```

**Size.** 4-6 kB; 1 agent-day.

**Risks.** The computed line caps of T3 and T5 must count the new block. Old single lines must still
load.

**Off-screen test.** Round trip: save, load into a fresh context, save again, byte-equal. Fuzz with the
existing bad-file corpus. Old lines from 0.9 load unchanged.

### F8 (if time). Tab strip polish - research item 17

Drag to reorder with an insertion mark, close button and middle-click close, an "unsaved" dot. 5-9 kB,
1.5 days; risk is meeting T1's tile drag zones and `GY_LOCK_TABS`. Tested with scripted drags and
goldens. Take it only if F1-F7 land on time.

### Summary

| Rank | Item | Size | Days | Risk |
|---|---|---|---|---|
| 1 | Log view | 9-14 kB | 2 | low |
| 2 | Command palette | 8-12 kB | 2 | med |
| 3 | Charts, lines first | 10-14 kB (switch) | 3 | med |
| 4 | Debug inspector + duplicate ids | 0 default (6-8 switch) | 1.5 | low |
| 5 | Toasts and info bars | 7-10 kB | 1.5 | low-med |
| 6 | Tree view | 15-22 kB | 3 | low-med |
| 7 | One state line | 4-6 kB | 1 | low |
| 8 | Tab strip polish (if time) | 5-9 kB | 1.5 | med |

Default build grows about 43-64 kB with F1, F2, F5, F6, F7 (F3 and F4 sit behind switches).

---

## 3. Helper tools

### gylayout (layout designer)
1. **The new widgets as nodes:** log, tree view, toast/info bar, plot (when built with `GUICY_PLOT`), with
   the generated C calling the new API. Gate: each in a sample, rendered off screen.
2. **Live preview of states:** a toggle that shows the layout at 100/150/225 % Text size and in dark and
   light side by side, so authors see wrapping problems before shipping. Test: `--render` at each size,
   goldens.
3. **Commands in the palette:** every gylayout action registered with `gy_command`, so the tool is the
   first user of F2 and proves it.

### gystyler (style editor)
1. **Preview the new widgets** (log kinds, toast kinds, plot lines) in the gallery, with the contrast
   check covering the log and toast kind colours.
2. **Colour-blind preview:** simulate deuteranopia / protanopia / tritanopia over the gallery, since GUICy's
   good/bad pair is green/violet; flag pairs that merge. Off screen: a pure colour transform, checked on
   fixed swatches.
3. **Diff two styles:** list every key that differs between two `.gys` files (or dark and its light
   variant), with a swatch each; `--diff A.gys B.gys` on the command line for CI.

### gyicons (icon editor and browser)
1. **More than one undo step / redo:** today one undo step per stroke; a real history with Ctrl+Y.
2. **Export at several sizes** with a hand-fix per size (16, 20, 24 px), since pixel icons scaled
   by a factor look soft; the C table keeps each size. Selftest covers the round trip.
3. **"Used by" search:** find which `GY_ICON_*` / glyph code points a source folder uses
   (`--used DIR`), so authors can strip the table to what they ship.

---

## 4. Better left out of 0.10

- **UI Automation provider** (item 28): right in the long run, but 40-70 kB, 8-12 days, high risk.
  Waits for the user's word, as Master Control decided.
- **TSF text store** (27), **right-to-left and complex shaping** (29), **colour emoji** (25): large,
  touch the whole text path and the goldens, and no user tool needs them.
- **OLE drag and drop with other apps** (24): high risk (modal loop, STA, needs a second process to
  test); 0.9's file drop covers the common case.
- **Node editor** (26): no user tool asks; better as a separate add-on header.
- **Touch, pen, pinch** (21): no hardware to test with; stubs alone would prove little.
- **Text editor depth** (22) and **spell check** (19): the text box is hot at 10 MB; give it its own
  release with a speed audit.
- **Drag and drop inside the app and box select** (18), **property grid** (13), **gradient/curve
  editors** (15): worth doing, but after the tree view and the palette, which they build on.
- **Bars, scatter, heatmaps, several y axes**: 0.11, after the lines-only chart has been used.

## 5. Open questions for the user

1. Should the log view take lines from other threads in 0.10 (`gy_log_add_mt`), or stay UI-thread only?
2. Command palette key: opt-in (proposed) or on by default with Ctrl+Shift+P?
3. Charts: ship behind `GUICY_PLOT` (proposed), or in the default build?
