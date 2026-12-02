# GUICy research: what other GUI libraries have that GUICy does not (yet)

Research only, 2026-12-01, on main 4ab4218 (0.6.0 + T4, T5, W4, R1, gccavx). No code, no builds, no
tests. The ask: "keep doing research and expanding the ability of the application". This file is a
ranked gap list against Dear ImGui (with docking, tables, multi-select, ImPlot and its add-ons),
Nuklear, microui, egui (with AccessKit), the Win32 common controls and WinUI 3, plus Windows'
own accessibility, input and shell services.

What was read first, so nothing here repeats it: README.md, BENCH.md (every group's size section),
PLAN-v2.md, PLAN-tiling.md, plans/QUESTIONS.md, plans/t3.md, t6.md, w2.md, w6.md, r1.md (its
section 15 gap list), research/cpu.md, gpu.md, tiling-locks-gpu.md (its sections 0 and 5), and the
public part of guicy.h (lines 1-955).

**Not gaps, because a plan already covers them:** menubar, submenus, F10 and `gy_tabs` (W2);
a second OS window and tile pop-out (W6); workspaces (T3); resize mode, minimap, overview,
presets, slide animations (T6); Present1 dirty rects (PLAN-v2 section 6 "later"). Where an item
below touches one of those, it says which.

---

## 1. How the sizes are estimated

Spec estimates so far came in 2-4 times low (T4 10.6 -> 36.5 kB, T5 7.9 -> 26.9, W1 8.4 -> 24.6,
W3 27.2 -> 58.9, W4 13.2 -> 58.1, W5-core 8.0 -> 30.0, P1 6.6 -> 29.8, G2 12.4 -> 28.5). The
integrator's T4 breakdown (BENCH.md "t4 size") showed why: the logic was counted, the drawing and
the save/load were not. So every size below is built from **measured parts**, not from a logic count:

| Part | Measured anchor | Unit used here |
|---|---|---|
| A new kind of thing drawn every frame (cards, strips, plot area) | T4 drawing 10.8 kB; T5 drawing 8.9 | **9-11 kB** a family; a single card or row kind 4 kB (`gy__leaf_draw` 4.0) |
| State in a saved line, with its loader | T4 save/load 4.0; T5 5.7 | **4-6 kB** |
| A popup body with its own keys | W4 `gy__color_body` 6.6, `gy__calendar` 5.0, `gy_date_pick` 4.8 | **5-7 kB** |
| A searchable list | W4 `gy__find_core` 4.0 | **4 kB** |
| A clipped, selectable, keyboard-driven list widget | W1 tables +24.6 (after `GY__SMALL`) | **15-25 kB** |
| Public API wrappers | T4 API 2.6 kB for ~6 functions | **~0.4 kB a function** |
| Moving state between places | T4 moves 5.1 | **5 kB** |
| -O2 inlining of hot helpers into each new call site | W1 first build 32.2 -> 24.6 with `GY__SMALL` | x1.3 on hot code until `GY__SMALL` is applied |
| Cold OS glue (COM client calls, registry, DWM), no drawing | **no GUICy anchor**; R1 section 15 guessed 1.5-2.5 kB for a file dialog | x1.5 on R1's guess; said as a guess |

"Agent-days" means one build agent's day on a written spec (wave groups have taken about one to
three), plus about half a day of spec and review each. kB are 1,000 bytes of `guicy.o` text + data,
clang -O2, default build, as in BENCH.md.

**Value** is for GUICy's users: the user's own tools (bbb_kit, voxup, pixelhunter, 3ddowns through
R1) first, then the public library's users. **Risk** names what it touches: the frame loop and the
0-frames idle rule, the GPU path, the bit-exact goldens, the speed audit (`gy_speed`, the move
filter), no-CRT builds, the import rule (PLAN-v2 section 3: linked kernel32, user32, gdi32; loaded at
run time only d3d11, dxgi, imm32, dwrite), and the user's focus rules (no window on their screen, no
focus taken).

**Score** = value / (kB x risk), with high/med/low value = 3/2/1 (med-high 2.5), risk low = 1,
low-med 1.5, med 2, high 3, and kB at the middle of the range. It is a sorting aid, not a verdict:
it favours small items by design, so section 4 also names the big items worth their size.

**One rule touches many items: the import list.** Items 2, 4, 5, 6, 11 and most of the tail need a
DLL that is not on PLAN-v2's run-time list (advapi32 or kernelbase for the registry, dwmapi,
ole32, shell32, windowscodecs, uiautomationcore, msctf). Each is loaded with `LoadLibraryW` /
`GetProcAddress` through `gy__os`, so the import table stays kernel32, user32, gdi32, but the
list itself is a rule the user set, so **adding a DLL to it is a question for Master Control**
(section 6, Q1). COM from C works through `lpVtbl` with GUIDs as GUICy's own static data (no
uuid.lib), so none of it needs the CRT.

---

## 2. The top 10 (by score)

| # | Gap | Who has it | GUICy today | Value | Size | Risk | Score |
|---|---|---|---|---|---|---|---|
| 1 | **Even frame pacing for animation and live data** (a high-resolution waitable timer in the frame wait) | ImGui backends and games pace by vsync; Windows 10 1803+ has `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION` | `gy_animate(ms)` waits with a millisecond timeout in `MsgWaitForMultipleObjectsEx` (guicy.h:19722), which ends on the 15.6 ms system tick, so `gy_animate(16)` lands on a 15.6/31.2 ms grid | med (high once plots or T6 slides exist) | 0.5-1 kB; 0.5-1 day | med (frame loop, idle) | 13.3 |
| 2 | **Accessibility basics without UIA:** a hidden system caret at the text caret, Windows' Text size setting, caret blink and width from the system | Native edit controls, WPF and Qt keep a hidden system caret; WinUI follows Text size | High contrast is followed (D1, guicy.h:2868); no system caret, so Windows Magnifier's "follow the text cursor" and the text cursor indicator lose GUICy's caret; Text size is not read | high | 2-3 kB; 1 day | low | 12.0 |
| 3 | **Icon glyphs from Windows' icon fonts** (Segoe Fluent Icons on 11, Segoe MDL2 Assets on 10) by code point, in buttons and labels | WinUI (`SymbolIcon`, `FontIcon`); ImGui apps add icon fonts by hand | 9 own line icons (`GY_ICON_*`, guicy.h:235); the fallback-font reader (X1) can already read any installed font's cmap | med | 1-2 kB; 0.5-1 day | low-med (fonts differ by Windows version; goldens need the test font) | 8.9 |
| 4 | **A light theme, following Windows' dark/light app mode live, and a dark title bar** | egui (light and dark visuals, follows the system), WinUI, every native app; Microsoft documents `AppsUseLightTheme` + `WM_SETTINGCHANGE` "ImmersiveColorSet" + `DWMWA_USE_IMMERSIVE_DARK_MODE` | One dark theme; `gy_theme_set` for the app's own; w1.md and t5.md say "GUICy has no built-in light theme" | high | 2-4 kB; 2 days (most of it is the palette and its contrast tests) | low-med (default stays dark, so old goldens stay; new DLLs: registry, dwmapi) | 6.7 |
| 5 | **Pictures from files and memory:** `gy_image_load(path)` / `gy_image_load_mem(p, n)` for PNG, JPEG, BMP, GIF, ICO, TIFF through Windows Imaging Component | egui (`egui_extras` image loaders), ImGui apps add stb_image; Win32 apps use WIC | `gy_image_make` takes raw pixels only; every app brings its own decoder | high | 3.5-5.5 kB; 1 day | low (cold code; ole32 + windowscodecs at run time) | 6.7 |
| 6 | **Clipboard beyond plain text:** copy and paste pictures (`CF_DIBV5`) to and from a `gy_image`; Ctrl+C on selected table rows as tab-separated text | WinUI, Win32 list views (apps add it), ImGui tables (`LogToClipboard`) | `CF_UNICODETEXT` only (guicy.h:4060, :4081); W1 tables copy nothing | med | 2-4 kB; 1 day | low | 6.7 |
| 7 | **Per-widget size overrides** (`gy_push_size(GY_SIZE_PAD/GAP/RADIUS/ROW_H, em)` / `gy_pop_size`) | ImGui `PushStyleVar`, egui per-`Ui` style | `gy_push_col` for colours, `gy_row_h`, `gy_font`; sizes are resolved once per factor (D1) | low-med | 1-2 kB; 0.5-1 day | low-med (D1's whole-pixel resolve and F1's radius-keyed corner cache must see the pushed size) | 6.7 |
| 8 | **One app-state line and a theme line:** `gy_theme_save/load` (colours and sizes as text, for theme files) and `gy_state_save/load` that gathers the view, tiles, keys, registered tables and the theme into one ini block | ImGui's imgui.ini saves windows, docking and tables on its own; egui persistence | Separate lines: `gy_view_save`, `gy_tiles_save`, `gy_tile_keys_save`, `gy_table_save`; no theme line | med | 4-6 kB; 1-1.5 days | low (the computed line caps of T5/T3 must count it) | 4.0 |
| 9 | **Small animation helpers:** `gy_anim(id, target, ms)` returns an eased value and keeps frames coming only while it moves | egui `animate_bool` / `animate_value_with_time` | `gy_animate(ms)` only; T6's slides are FULL-only and tile-only | low-med | 2-3 kB; 1 day | med (idle rule; "animations off by default and off when Windows says so", PLAN-v2 section 3) | 3.0 |
| 10 | **A debug inspector** behind `GUICY_DEBUG`: the hovered widget's id and rect, dirty tiles tinted, frame cost, instance counts, and a loud **duplicate-id** warning | ImGui Metrics window, ID Stack Tool, item picker; egui debug options | `gy_get_stats`, `gy_on_log`, test hooks | med (duplicate ids are the commonest immediate-mode bug, and the repo is public) | 6-8 kB, 0 in the default build; 1.5 days | low (behind a switch) | 2.9 |

### 2.1 Notes on the top 10

1. **Frame pacing.** Microsoft added `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION` (value 2) to
   `CreateWaitableTimerExW` in Windows 10 1803. Arm it only while `anim_on` and pass its handle to
   the same `MsgWaitForMultipleObjectsEx`; with nothing animating the wait stays `INFINITE`, so
   idle is still 0 frames. Fall back to today's wait if creating it fails. Proof by counts:
   frames at `gy_animate(16)` over 1 s within one of 62.5 on a stubbed clock; 0 frames over 60 s
   idle. Windows 11 puts minimised and background windows back on the coarse timer, which is fine.
   Needed before charts (item 9 of section 3) or T6's slides look smooth.
2. **Accessibility basics.** (a) `CreateCaret` with a blank bitmap, `SetCaretPos` at the focused
   field's or text box's caret (in client pixels), `DestroyCaret` on blur: Magnifier, the text
   cursor indicator and IMEs that place their windows by the system caret follow it; a call only
   when the place changes. This also helps the IME: modern TSF IMEs run through the IMM32
   compatibility layer and some ignore IMM32's placement but read the caret. (b) Text size:
   `HKCU\Software\Microsoft\Accessibility\TextScaleFactor` (100-225) multiplies the font-size ratio
   in D1's factor, re-read on `WM_SETTINGCHANGE`; off with a flag; tests stub it to 100, so the
   goldens stay. (c) `GetCaretBlinkTime` (and "no blink" when it says `INFINITE`) and
   `SPI_GETCARETWIDTH`. Nothing here changes a picture at the defaults.
3. **Icon glyphs.** `gy_icon_glyph(0xE721)` as text, or `"\xEE\x9C\xA1 Search"` in a label, with
   the face picked by `gy_font_add`. Segoe Fluent Icons ships with Windows 11 only; Windows 10 has
   Segoe MDL2 Assets with mostly the same code points. Not checked: that X1's cmap reader takes
   their private-use code points as it takes any other (it should; it reads format 4/12 tables).
   Apps must not ship these fonts; they use the installed ones.
4. **Light theme and the OS mode.** `gy_theme_mode(GY_THEME_DARK | GY_THEME_LIGHT |
   GY_THEME_SYSTEM)`, default DARK so every golden stays. The light palette keeps the house rules:
   no red (bad stays violet), no teal, green accent, gold for warnings, and every contrast test
   (w1, w3, w4, t5) gains a light-theme row at 4.5:1. The title bar follows through
   `DwmSetWindowAttribute(hwnd, 20, &on, 4)` (documented from Windows 11 build 22000; attribute 19
   on older 10 builds is undocumented, so 10 keeps a light title bar). A theme change already
   repaints everything. High contrast still wins over both.
5. **Pictures.** `CoCreateInstance(CLSID_WICImagingFactory)`, decoder from file or stream, frame
   0, `IWICFormatConverter` to 32bppPBGRA, then `gy_image_make`. One function, one error string.
   COM is initialised by GUICy only if the thread has not done it (`RPC_E_CHANGED_MODE` means the
   app chose MTA, which WIC also accepts).
6. **Clipboard.** Paste a picture into an app (`gy_clip_image()` returns an image id) and copy one
   out; tables copy the selected rows, visible columns, tab-separated, which pastes into any
   spreadsheet. HTML and RTF formats are left out.
7. **Size overrides.** Each pushed size is an em value resolved with D1's
   `floor(em x font_px x factor + 0.5)` at the push; the corner cache already keys on the radius.
8. **State and theme lines.** The theme line is the colours as `#RRGGBB` and the sizes in em, with
   a version; unknown keys are skipped and a red text colour is refused on load (the house rule
   applies to user themes too, and `gy_last_error` says why). `gy_state_save` writes one
   `[guicy]` block an app can drop into its ini.
9. **Animation helpers.** Values come from `gy_input_time`, so tests stay exact; when Windows'
   client-area animation is off, the value jumps to the target.
10. **Debug inspector.** Its overlay draws on its own layer band (W5's bands), takes no focus and no
   keys but its own toggle. The duplicate-id check is the part with the most value: two widgets
   with the same id in one frame print once through `gy_on_log` and outline both.

---

## 3. The rest of the list, ranked

| # | Gap | Who has it | GUICy today | Value | Size | Risk | Score |
|---|---|---|---|---|---|---|---|
| 11 | **File dialogs and file drop:** `gy_file_open/save/folder(filter, buf, cap)` through `IFileOpenDialog` / `IFileSaveDialog`; `gy_dropped_files()` for one frame through `DragAcceptFiles` + `WM_DROPFILES` | Win32 (common item dialog, shell), egui/eframe (dropped files), ImGui via add-ons (ImGuiFileDialog) | None. On R1's gap list (r1.md section 15) and Q52: "they go on the gap list" | high (every tool opens files; 3ddowns asked) | 4-7 kB; 1.5 days | med (the dialog runs its own message loop inside a frame, so GUICy's window procedure is re-entered; COM apartment; it can't be shown in tests, only stubbed) | 2.7 |
| 12 | **A log view:** `gy_log` with an append-only ring of lines, a colour per line, follow-the-tail, mouse and Shift selection, Ctrl+C, a filter field, a million lines through the clipper | ImGui demo "Example: Log", every IDE | `gy_textbox` read-only (no per-line colour, no ring, no follow); `gy_list` | high (the README's own examples have a Log tile; the user's tools all log) | 9-14 kB; 2 days | low | 2.6 |
| 13 | **Property grid:** two resizable columns of name and editor, groups that fold, a filter, a "changed from default" dot with reset, a mixed value shown as "-" for several objects | WinForms PropertyGrid; most ImGui inspectors | Every editor exists (W3, W4), plus `gy_split`, tables | med | 8-12 kB; 2 days | low | 2.0 |
| 14 | **Toasts and info bars:** `gy_toast(text, kind, ms)` stacked in a corner, time out, click or Esc to close, an optional action button; `gy_infobar` inline (WinUI InfoBar) | WinUI (InfoBar, TeachingTip), egui add-ons (egui-notify) | The gold key-clash banner, T5's attention dot, `gy_tip`; PLAN-v2 lists toasts under "later" | med | 7-10 kB; 1.5 days | low-med (timers keep frames only while one shows; a layer band; never takes focus, which fits the focus rules) | 1.6 |
| 15 | **Gradient and curve editors:** colour stops on a ramp (W4's colour body for each stop) and a curve of draggable points | Blender, ImGui add-ons (ImGradient, curve editors) | W4 colour picker; canvas lines and polys | low-med (voxup, 3D tools) | 7-12 kB; 2 days | low | 1.6 |
| 16 | **Command palette** (Ctrl+Shift+P): every tile action with its key, every `gy_button_key` seen last frame, the app's own `gy_command(name, key)`, fuzzy match, recent first | VS Code, WinUI apps by hand; research/tiling-locks-gpu.md rank 18 and section 5.3; PLAN-v2 "later" | W4's `gy__find_core`, the key names, the tile action table | high (the user's "every action one key away" rule; makes 40-odd Alt keys findable) | 8-12 kB; 2 days | med (a new default key through the clash check, or opt-in; collecting button keys each frame touches the hot path and the speed audit) | 1.5 |
| 17 | **Tab strip polish:** drag to reorder inside a strip with an insertion mark, a close button per tab and middle-click close, pinned tabs (always shown, never under »), an "unsaved" dot | ImGui `ImGuiTabBarFlags_Reorderable`, `TabItemFlags_Leading`, close buttons; VS Code; WinUI TabView | G2's strip with » overflow; a tab drag moves the tile (T1); W2b's `gy_tabs` plans click, keys and » only | med | 5-9 kB; 1.5 days | med (W2b is not built yet; reorder must meet T1's zones and `GY_LOCK_TABS`; pinned state goes into the layout line) | 1.4 |
| 18 | **Drag and drop inside the app, and box select:** `gy_drag_source(type, data, n)` / `gy_drop_target(type)` with a small ghost and a target outline; reorder rows with an insertion line; rubber-band selection in lists and grids | ImGui `BeginDragDropSource/Target` and 1.91's multi-select with `BoxSelect1d/2d`; egui `dnd_drag_source` | W1 multi-select (Ctrl, Shift, Ctrl+A); T1's tile drag with a tinted preview | high (asset lists, file lists, reordering) | 10-14 kB; 2-3 days | med (speed's move filter only runs a frame when a hit test changes, so live drop targets must be in that set; capture outside the window) | 1.25 |
| 19 | **Spell check hook:** Windows' `ISpellCheckerFactory` (Windows 8+), squiggles under wrong words in the visible lines of a text box, suggestions in the right-click edit menu | WinUI TextBox and RichEditBox (`IsSpellCheckEnabled`), browsers | W3's right-click edit menu (`GY_FIELD_MENU`), the text box | low-med | 5-8 kB; 1.5 days | med (the text box's draw path; check only changed visible lines) | 1.15 |
| 20 | **A virtualized tree view:** stable ids, single and multi selection, Left/Right fold, arrows, type-ahead, children from a callback when opened, a million nodes through a flattened visible list and the clipper, optional check boxes | Win32 TreeView, WinUI TreeView, ImGui `TreeNode` + clipper + multi-select | `gy_tree` (a fold-out row, guicy.h:352) with no selection, no keys beyond Tab, no clipper | med-high (file and scene trees) | 15-22 kB; 3 days | low-med | 0.9 |
| 21 | **Touch, pen and touchpad:** `WM_POINTER` for pen pressure and tilt in `gy_drag_area`, touch panning with inertia in scroll regions, pinch to zoom | WinUI, egui (touch), ImGui backends (partly) | Wheel and sideways wheel (`gy_input_wheel_x`) | low (desktop mice) | 5-9 kB; 2 days | med (input path, the move filter; no hardware to test with, stubs only) | 0.7 |
| 22 | **Text editor depth for `gy_textbox`:** find and replace bar (Ctrl+F, F3, Ctrl+H), go to line, a line-number gutter, a colour-span callback for syntax colouring, matching brackets | ImGuiColorTextEdit (maintained forks), Scintilla, WinUI RichEditBox | W3's text box (10 MB, wrap, undo, IME); W3 lists line numbers, find and replace, rich text as "not in W3" | med-high | 15-22 kB; 3-4 days | med (the text box is hot at 10 MB; byte-equal with the features off; speed audit) | 0.68 |
| 23 | **Charts and plots:** `gy_plot_begin` / `gy_plot_line` / `_scatter` / `_bars` / `gy_plot_end`; a ring-buffer series for live data; axes with round-number ticks; hover readout; wheel zoom, drag pan, double-click to fit; legend toggles; heatmaps as images; later several y axes and drag lines | ImPlot (line, shaded, scatter, bars, error bars, stairs, pie, heatmap, histograms, subplots, up to three y axes), egui_plot, Nuklear's `nk_chart` (lines and columns) | Canvas lines, polys and images; `gy_drag_area` reads the pan and zoom input | high | 22-35 kB (lines-only first cut 10-14); 3-4 days | med (lines of 10,000 points need one min/max per pixel column; a live plot dirties its whole area each frame; new goldens only) | 0.54 |
| 24 | **Drag and drop with other apps (OLE):** text, files and pictures in with hover feedback, files and text out | Win32 apps, WinUI, egui (files in) | Nothing (item 11 covers files in, the common case) | med | 10-16 kB; 3 days | high (`OleInitialize` needs an STA UI thread; `DoDragDrop` runs a modal loop inside a frame; needs a second process to test) | 0.5 |
| 25 | **Colour emoji** | WinUI (DirectWrite colour fonts), egui (via a font) | One-colour emoji through X1's fallback; README lists it as not in this version | low | 10-20 kB; 3 days | med (glyph atlas becomes colour; goldens) | 0.33 |
| 26 | **Node editor:** nodes as cards with pins, curved links, pan and zoom, box select | imnodes, imgui-node-editor, ImNodeFlow (ImGui add-ons) | Canvas, W5 inner windows | low (no user tool asks) | 25-40 kB; 5 days | low-med | 0.2 |
| 27 | **TSF text store** (`ITextStoreACP`) beside IMM32: the touch keyboard, Win+H dictation, the emoji panel and new IMEs write through it | WinUI, Chromium, Qt; Microsoft's IME guidance says use TSF | IMM32 composition and candidates (X1, W3) | low (IMM32 works for these users) | 15-25 kB; 4 days | high (COM document locks, the IME tests, W3's text box) | 0.17 |
| 28 | **UI Automation provider:** `WM_GETOBJECT` -> `UiaReturnRawElementProvider`, a fragment root for the window, one fragment per widget, patterns Invoke, Toggle, Value, RangeValue, Selection, ExpandCollapse, Grid/Table, Text | egui through AccessKit (on by default in eframe; tables still lack roles, egui issue 8700), WinUI and Win32 controls natively; Dear ImGui, Nuklear and microui have none | None; PLAN-v2 risk 6 and research 5.4 name it as a known gap | med now, high for a public library (screen readers see one blank window; also lets outside test tools drive GUICy) | 40-70 kB; 8-12 days | high (a retained mirror of each frame's widgets with stable runtime ids; UIA calls must be answered safely while frames run; uiautomationcore at run time; can only be proven with an in-process UIA client on the test desktop) | 0.15 |
| 29 | **Right-to-left text and complex-script shaping** (bidi, Arabic, Hebrew, Indic) | WinUI, egui (partial), Win32 through Uniscribe or DirectWrite | None; README "not in this version" | low (no user need) | 40+ kB; 6+ days | high (the whole text path, mirroring of every layout) | 0.07 |

---

## 4. Recommended next wave

The score favours small items. The wave below takes the cheap, safe ones that every app gains from
and adds two items whose value carries their size. Each is its own group and branch.

1. **o1: "Windows polish"** = top-10 items 1, 2, 4 and 3 together (frame pacing, accessibility
   basics, light theme + follow the OS + dark title bar, icon glyphs). About 6-10 kB, 3-4
   agent-days. All OS glue through `gy__os`, so all stubbed in tests; default pictures unchanged.
   Why first: the public repo's first impression (a light theme, Magnifier support, a dark title
   bar), and frame pacing must land before anything that animates or plots. Needs Q1 (registry
   and dwmapi at run time).
2. **f1: "Files and pictures"** = items 5, 11 and 6 (WIC image loading, file dialogs and file drop,
   clipboard pictures and table copy). About 10-16 kB, 3 agent-days. Why: the R1 gap list already
   names it, 3ddowns and every other tool needs it, and each app now carries its own decoder and
   dialog code. Needs Q1 (ole32, shell32, windowscodecs).
3. **l1: the log view** (item 12). 9-14 kB, 2 agent-days, low risk, and every tool has a log tile.
4. **c1: the command palette** (item 16), after W2 lands, because it shares W2's key table and menu
   rows. 8-12 kB, 2 agent-days. Why: it serves the user's standing "every action one key away" rule
   better than anything else on the list.
5. **Then charts (p2, item 23)** as the first large group, after o1's frame pacing: a lines-only
   first cut (10-14 kB), then bars, scatter and heatmaps. It is the most asked-for add-on in the
   ImGui world and fits the bench and stats screens of the user's tools.

Kept for later, on purpose: UIA (item 28) is the right long-term answer for accessibility in a
public library, but at 40-70 kB, 8-12 days and high risk it should follow o1's cheap wins and wait
for the user's word, as PLAN-v2 risk 6 already says.

---

## 5. What could not be verified

- **Every size is an estimate** scaled from measured groups. Items made mostly of COM or registry
  glue (2, 4, 5, 11, 19, 24, 27, 28) have no measured GUICy anchor at all; their kB are guesses
  (R1's own guess, times 1.5).
- Whether `kernel32` exports the registry calls (`RegGetValueW`) on every supported Windows, which
  would avoid loading advapi32: not checked. Falling back to `kernelbase` or `advapi32` through
  `GetProcAddress` covers either answer.
- `DWMWA_USE_IMMERSIVE_DARK_MODE` (20) is documented from Windows 11 build 22000; the older value
  19 on Windows 10 is undocumented and was not tested.
- Whether X1's cmap reader takes the icon fonts' private-use code points: expected, not run.
- Whether a `WM_SETTINGCHANGE` arrives when the user changes Text size: the sources only name the
  registry value and WinRT's `UISettings.TextScaleFactorChanged`; a registry watch may be needed.
- The thread on which UIA calls a server-side provider (and whether
  `ProviderOptions_UseComThreading` brings them onto the UI thread) was not checked in detail.
- ImPlot's drag-line tools (`DragLineX`, `DragPoint`) are from memory, not from the pages read.
- Which Dear ImGui tab-bar fitting flags exist in the newest release (they were renamed around
  1.92): from memory only; it does not change the gap.
- **A side finding:** README.md still says "The library alone is about 169 kB" while BENCH.md
  measures 365.6 kB default after T4 (and T5 adds 26.9). Worth a README fix at the next release.

## 6. Questions for Master Control

1. **Run-time DLLs.** o1 needs the registry (kernelbase or advapi32) and dwmapi; f1 needs ole32,
   shell32 and windowscodecs. Each would be loaded with `LoadLibraryW` like d3d11 and imm32, so the
   import table stays kernel32, user32, gdi32. May they join PLAN-v2 section 3's run-time list?
   Default if unanswered: only the registry and dwmapi (o1); f1 waits.
2. **Default build or a switch?** o1 and f1 are small and serve every app: default build is
   proposed. The debug inspector goes behind `GUICY_DEBUG`; charts, the node editor and the
   gradient editors behind their own switches (`GUICY_PLOT`, ...).
3. **Light theme as the default when Windows is in light mode?** Proposed: no. The default stays
   dark; an app calls `gy_theme_mode(GY_THEME_SYSTEM)` to follow Windows, so no golden moves and
   no app changes look without asking.

---

## Sources

Dear ImGui and add-ons
- https://github.com/ocornut/imgui/releases/tag/v1.91.0 (multi-select, box-select, links)
- https://github.com/ocornut/imgui/wiki/Multi-Select
- https://github.com/ocornut/imgui/issues/2109 (docking and multi-viewports)
- https://github.com/ocornut/imgui/wiki/Useful-Extensions (node editors, colour text editors)
- https://github.com/epezent/implot (plot types, axes, subplots)
- https://github.com/Nelarius/imnodes

egui and AccessKit
- https://github.com/emilk/egui
- https://github.com/emilk/egui/pull/2294 (AccessKit in egui)
- https://github.com/emilk/egui/issues/8700 (tables lack AccessKit roles)
- https://accesskit.dev/

Windows
- https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/ (WinUI controls by group)
- https://learn.microsoft.com/en-us/windows/windows-app-sdk/api/winrt/microsoft.ui.xaml.controls
- https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-windows-themes (dark and light in Win32)
- https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-howto-expose-serverside-uiautomation-provider
- https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-serversideprovider
- https://learn.microsoft.com/en-us/windows/win32/api/spellcheck/nn-spellcheck-ispellcheckerfactory
- https://learn.microsoft.com/en-us/windows/win32/intl/spell-checker-interfaces
- https://learn.microsoft.com/en-us/windows/win32/shell/dragdrop
- https://learn.microsoft.com/en-us/windows/win32/shell/datascenarios
- https://learn.microsoft.com/en-us/windows/win32/inputmsg/functions (pointer input)
- https://learn.microsoft.com/en-us/windows/win32/inputmsg/wm-pointerupdate
- https://devblogs.microsoft.com/oldnewthing/20210728-00/?p=105487 (pointer messages and DefWindowProc)
- https://learn.microsoft.com/en-us/windows/apps/develop/input/input-method-editor-requirements (TSF over IMM32)
- https://learn.microsoft.com/en-us/windows/win32/api/_tsf/
- https://learn.microsoft.com/en-us/answers/questions/923762/text-scaling-value (TextScaleFactor)
- https://learn.microsoft.com/en-us/windows/apps/design/accessibility/accessible-text-requirements
- https://support.microsoft.com/en-us/accessibility/windows/magnifier/appendix-b-magnifier-settings-troubleshooting
- https://devblogs.microsoft.com/oldnewthing/20260108-00/?p=111973 (finding the caret through accessibility)
- https://www.siliceum.com/en/blog/post/windows-high-resolution-timers/ (high-resolution waitable timers)
- https://bugs.python.org/issue45429 (the flag's value and fallback)

Other toolkits' bug reports used as evidence
- https://github.com/spyder-ide/spyder/issues/21620 (Magnifier follows only a system caret)
- https://github.com/TrussC-org/TrussC/pull/488 (high-resolution timer in a frame wait)

## 7. Master Control's decisions (2026-12-01)
- Order: after the current queue (nocrt, T3, T6, W2, W6), o1 "Windows polish" comes next, then f1 "Files and pictures" (3ddowns needs it). After them come the log view, the command palette and charts. Each group gets a spec, a critic run until no P1 is left, and Master Control's evaluation before it is built.
- Q1: o1 may use the registry calls and dwmapi. f1 adds ole32, shell32 and windowscodecs, each loaded at run time only on the first use of its feature: an app that never opens a file dialog never loads them. The import table stays kernel32, user32 and gdi32, and a test proves it.
- Q2: o1 and f1 go in the default build. The inspector, charts and the big editors each sit behind their own switch.
- Q3: the light theme is opt-in, and today's look stays the default. The no-teal and no-red-text rules apply to the light theme too.
- UI Automation is deferred. Master Control will ask the user, with this file's numbers.
- o1's spec carries the unverified items as risks, each with a fallback: DWMWA attribute 19 on Windows 10 (undocumented) and RegGetValueW's home DLL.
