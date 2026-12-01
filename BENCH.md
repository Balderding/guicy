# GUICy benchmarks

Every speed or size claim GUICy makes has a row here, measured on this PC.
Machine: Windows 11 Pro 26200, RTX 4090 desktop. Compiler: clang 23.1.4 (X:\tools\llvm), MinGW target.

## Step 0: the three Nuklear apps today (2026-11-22)

All three draw with Nuklear on the CPU through GDI (voxup, pixelhunter) or GDI+ (bbb_kit).
Measured from the outside by `tools/baseline.py`:
- Each exe is **copied** into `work\baseline\<app>\` and run there, so the apps' own folders are
  never touched.
- It runs on a **separate Windows desktop** (`CreateDesktop`, never switched to), so no window
  reaches the user's screen or takes focus.
- No input for 60 s gives the idle numbers. Then 600 `WM_MOUSEMOVE` messages are posted to the
  window at 60 a second, and their CPU cost (minus idle) gives "per mouse move".

| App | exe KB | start to window | idle CPU (% of one core) | idle CPU ms per 60 s | CPU ms per mouse move | client size | peak working set |
|---|---|---|---|---|---|---|---|
| bbb_kit (GDI+) | 23,608 | 497 ms | **31.5 %** | 18,891 | **26.1** | 2176x1183 | 36.5 MB |
| voxup (GDI) | 86,794 | 432 ms | 0.03 % | 16 | **14.4** | 2560x1369 | 119.2 MB |
| pixelhunter (GDI) | 674 | 107 ms | 1.3 % | 781 | **7.2** | 1540x950 | 122.1 MB |

What the numbers say:
- **Every mouse move costs a full redraw:** 7-26 ms of CPU. That is about 1-2 frames' worth of
  time at 60 Hz, spent even when the pointer crosses empty space. GUICy's budget for a hover is
  0.3 ms (section 6 of PLAN.md).
- **bbb_kit at idle burns about a third of a core.** Its PC-meters timer redraws the whole window
  twice a second (`SetTimer(hMain, 3, 500)`), and one full GDI+ redraw at 2176x1183 costs roughly
  150 ms. With dirty tiles, a meter tick redraws only the meter's few tiles.
- voxup idles well (it doesn't redraw without input) but has the most expensive moves (the
  largest window, plus its preview images).
- pixelhunter's 1.3 % idle includes a startup search: with the user's ini copied beside it, it
  searched and cached a few pictures during the run. Its true idle is likely lower. Its
  per-move number is not affected.
- The exe sizes are mostly the apps' own content (bbb_kit's models, voxup's built-in drawing
  engine), not their GUI.

**Nuklear's share of each exe:** Nuklear plus its backend, compiled alone with -O2 using each
app's own nk_conf (section sizes from llvm-size):

| App | text | data | bss | total |
|---|---|---|---|---|
| pixelhunter (nuklear.h + nuklear_gdi.h) | 214,249 | 21,958 | 18,540 | **254,747 B (249 KB)** |
| voxup (nuklear.h + nuklear_gdi.h) | 214,681 | 21,994 | 18,540 | **255,215 B (249 KB)** |
| bbb_kit (nk_ui.c: nuklear.h + nuklear_gdip.h) | 216,345 | 22,178 | 18,693 | **257,216 B (251 KB)** |

GUICy's budget: 120 KB or less for the CPU-only build, 140 KB with the GPU path.

**Not measured yet: frame ms inside the app.** That needs a timing hook in each app's code,
and the apps' folders are read-only for this session. The hook goes in on each app's port
branch (steps 6, 8, 10, coordinated through Master Control), before its Nuklear code changes.
Until then, "CPU ms per mouse move" stands in for the frame cost.

**Reference pictures** (each app's own hidden selftest, in `bench/baseline/`):
- `bbb_kit.png`, `bbb_kit.help.png`, `bbb_kit.small.png`: from `--resizetest`. Its sizes were
  start 1650x1240, larger 2154x1501, smallest 921x560.
- `voxup.png`: from `--selftest --novulkan`.
- `pixelhunter.png`: from `--selftest --no-sites`, so no network.

### The apps' own helpers, mapped to GUICy (for the ports)

| App | Helper | GUICy call |
|---|---|---|
| voxup | `nk_ext_row(h, n, w)` | `gy_row(n, widths)` with `gy_row_h` |
| voxup | `nk_ext_wrap_label` | `gy_text_wrap` (the row grows to fit) |
| voxup | `nk_ext_splitter` | `gy_split` / `gy_pane` (drag, double-click reset, tip) |
| voxup | `nk_ext_tooltip`, `nk_ext_tip_waiting`, `nk_ext_frame` | `gy_tip` (delay built in; wake timing via `gy_animate`) |
| pixelhunter | `label_fit(text, col)` | `gy_text_col` with fit-to-width (an ellipsis option on `gy_opt`) |
| pixelhunter | `splitter(id, &v, sign, def)` | `gy_split` |
| pixelhunter | `edit_field` | `gy_edit` |
| pixelhunter | `styled_button(label, kind, enabled)` | `gy_button_ex(&gy_opt{.accent})` inside `gy_disable_begin/end` |
| pixelhunter | `draw_asset_card`, `draw_asset_list_row` | `gy_grid` + `gy_image` + canvas calls (app code stays app code) |
| pixelhunter | `handle_shortcuts`, `draw_keys_overlay` | `gy_button_key`, `gy_keys_owned`, a layer for the overlay |
| bbb_kit | `nk_theme(t)`, `nkc(ARGB)` | `gy_theme_set(&t)` (three theme tables) |
| bbb_kit | `nk_section(label)` | `gy_section` |
| bbb_kit | `nk_chips(label, items, n, cols, sel, ...)` | `gy_chips(items, n, &sel)` in `gy_grid` |
| bbb_kit | `nk_act(kind, idx)` + `nkActed` redraw | not needed: a GUICy change redraws its own tiles |
| bbb_kit | `nk_dash_line`, `nk_preview` | `gy_canvas_dash`, canvas calls |
| bbb_kit | `nk_side(H)`, `nk_top(mx, mw)` | `gy_tile("Side")`, `gy_tile("Top")` or `gy_split` |
| bbb_kit | `nkui_init`, `nkui_font_of`, `nkui_image` | `gy_attach(hwnd)`, `gy_font(i)`, `gy_image_make` |
| bbb_kit | the card grid, drawn with its own GDI+ code (not Nuklear) | `gy_grid` + canvas, a separate decision at its port |

## Step 1: the skeleton (2026-11-22)

| Thing | Number |
|---|---|
| `guicy.o` (the library alone, -O2): text / data / bss | 1,798 / 544 / 664 = **3,006 B** |
| What `guicy.o` needs from outside | `CloseHandle`, `CreateFileA`, `VirtualAlloc`, `VirtualFree`, `WriteFile` (kernel32). **No C library.** |
| `gytest.exe` imports | kernel32 plus the Windows-shipped UCRT `api-ms-win-crt-*` (from the test host's stdio, not from GUICy) |
| `gytest.exe` / `probe_dwrite.exe` | 50,176 B / 43,008 B |
| `blank` golden (256x160) | equal byte for byte on repeated runs, and with `GUICY_USE_CRT` |
| DirectWrite from plain C | works through the MinGW `dwrite.h` C vtables, loaded at run time: 457 font families, Segoe UI found |

Found while proving: clang turns GUICy's own byte loop into a `memset` call, which would call
itself forever without the CRT. `__attribute__((no_builtin("memset")))` on the helpers stops it,
and `llvm-nm -u` now lists only the five kernel32 functions.

## Step 2: core, CPU renderer, first widgets (2026-11-22)

| Thing | Number |
|---|---|
| `guicy.o` (-O2): text / data / bss | 22,216 / 3,396 / 10,848 = **36,460 B** (Nuklear + GDI backend: about 255,000 B) |
| What `guicy.o` needs from outside | kernel32: `CloseHandle CreateFileA GetEnvironmentVariableA VirtualAlloc VirtualFree WriteFile`; gdi32: `CreateCompatibleDC CreateFontW DeleteDC DeleteObject GetGlyphOutlineW GetTextMetricsW SelectObject`. No C library. |
| Tests | 8 of 8 pass, each drawn with the **scalar, SSE2 and AVX2 kernels, all three byte-identical**, and equal to its golden hash. Also passes with `GUICY_USE_CRT`. |
| Scripted input | `click_check`: move, press, release over the check box turns it on; a select click moves the choice; a press on a disabled button does nothing |
| Draw list entry | 48 bytes (checked at compile time) |

Kernels (all exact-integer, rounded /255): solid fill, row blend (rounded-corner and border rows),
glyph coverage blend. Rounded corners and borders are worked out per pixel only in the top and
bottom bands; the rows between reuse one precomputed row.

Deviation from PLAN 3.8: there are no subpixel x phases yet. GDI's `GetGlyphOutline` can't offset
a glyph by a fraction of a pixel, so glyphs sit on whole pixels, the same as Nuklear's GDI backend.
The 4 phases come with DirectWrite (step 9).

## Step 3: sleep when idle, redraw only changed tiles (2026-11-22)

The demo (`examples/demo.c`: the step-2 widgets plus 20 lines of text, at pixelhunter's 1540x950)
was measured with the same tool and method as the Nuklear apps (hidden desktop, 60 s idle,
600 posted mouse moves):

| App | start to window | idle CPU ms per 60 s | CPU ms per mouse move | peak working set | exe |
|---|---|---|---|---|---|
| **GUICy demo** | **52 ms** | **15.6** (0.026 % of a core; one 15.6 ms scheduler tick) | **0.073** | 34.4 MB | 83 KB |
| pixelhunter (Nuklear GDI), same size | 107 ms | 781 | 7.2 | 122 MB | 674 KB |
| voxup (Nuklear GDI) | 432 ms | 16 | 14.4 | 119 MB | |
| bbb_kit (Nuklear GDI+) | 497 ms | 18,891 | 26.1 | 36.5 MB | |

So a mouse move costs about **100 times less** CPU than pixelhunter's at the same window size,
and about 200 and 360 times less than voxup's and bbb_kit's (their windows are bigger and fuller,
so those two ratios aren't like for like). Idle is under the 20 ms per 60 s budget.

`gytest tiles` (offscreen, 420x250, 28 tiles), dirty tiles per frame through a scripted sequence:
28 (first frame), **0** (nothing changed), **4** (hover over a button), 4, 4, 4, 5, 9, 8, 12.
Every frame equals a full redraw byte for byte.

How: `gy_frame` blocks in `MsgWaitForMultipleObjectsEx` with no timeout unless `gy_animate` asked
for one. An input event gets two UI passes. Each instance's 48 bytes plus its clip are hashed into
the 64x64 tiles it covers. Only tiles whose hash changed are cleared, drawn again (clipped to the
tile) and `BitBlt`ed to the window.

`guicy.o` is now 42,700 B in all (27,816 B of code).

Not proven yet: "a caret blink costs 2 frames a second". There is no caret until the edit box
(step 4). `gy_animate` is in, and its proof moves to step 4 with the caret.

## Step 4: the rest of v1, layers, tiling (2026-11-22)

| Thing | Number |
|---|---|
| Tests | **28 of 28 pass**, each drawn with the scalar, SSE2 and AVX2 kernels (byte-identical), each equal to its golden. Also pass with `GUICY_USE_CRT`. |
| `guicy.o` (-O2): text / data / bss | 78,520 / 7,623 / 73,284. In the exe that is about **86 KB** of code and data (bss takes no file space); the budget is 120 KB, and Nuklear plus its backend is about 255 KB. |
| What `guicy.o` needs | user32, gdi32 and kernel32 only. `memcpy` is the one other symbol: clang emits it for struct copies, every C runtime has it, and `GUICY_NO_CRT` defines it (that build has no undefined C symbols). |
| `guicy.h` | 2,974 lines |
| Demo window, hidden desktop, 3 runs | idle **15.6, 15.6, 62.5** ms CPU per 60 s (the 62.5 is a single run; the re-runs were one 15.6 ms tick); per mouse move **0.085, 0.28, 0.31 ms** (other sessions were busy on the PC). pixelhunter: 781 and 7.2. |
| Caret blink (`v1_caret`, test clock) | a window that only wakes when asked runs **4 frames in 2.12 s** (530 ms on, 530 ms off) |
| Tooltip (`v1_tip`) | nothing at 450 ms, shown at 510 ms |

What the scripted tests prove (all hidden, offscreen):
- `v1_slider`: a drag past the left end gives the minimum; one wheel notch over it gives 1/20 of the range.
- `v1_edit`: typing; Ctrl+Left; backspace; undo; Ctrl+A, cut, paste (GUICy's own clipboard when there is no window); two-byte characters typed and deleted whole; Enter reported; a click elsewhere takes the keys away.
- `v1_scroll`: the wheel outside the list does nothing, over it the list scrolls.
- `v1_split`: the divider drags, and a double-click puts it back to its default.
- `v1_keys`: `gy_button_key` fires on its key, the app gets its own D key, and while an edit box is focused neither happens.
- `v1_combo_pick`: a pick changes the value, a click outside closes the list without changing it.
- **`v1_popup_trap`** (Master Control's case from pixelhunter): open and close a combo (by Esc, by a click outside, by a pick), a tooltip, a context menu (by a click outside, and by an item), and the app's own popup (by Esc). Afterwards typing into an edit box arrives ("ok"), and the app's own key arrives.
- `tile_layout`: four tiles fill the window, the focused one outlined.
- `tile_keys`: Alt+Right moves the focus, Alt+Shift+Left swaps, Alt+F flips, Alt+Plus grows; the app's D key still arrives, and no tile key reaches the app.
- `tile_zoom`: Alt+Z fills the window with one tile.
- `tile_stack`: dragging Log's title onto the middle of Picker stacks them as tabs.
- `tile_restore`: the saved line loads in a new context and saves back the same. A tile the app no longer has is dropped.
- `tile_online`: a tile the app opens by itself joins the layout without taking the keys.
- `tile_clash`: with the app owning Alt+Left, that tile key is turned off, a gold banner says so in the window, the app gets its Alt+Left, and `focus_left=Ctrl+Alt+Left` rebinds it.
- `tile_small`: in a 330x240 window new tiles become tabs instead of splits that would be under the minimum tile size (160x110).

## Step 5: the kernel race, hand asm against C intrinsics (2026-11-22)

`bench/gybench.c` (build: `build.cmd`, run: `build\gybench.exe`). Each asm kernel is checked for the
same bytes as the C one on the same random input, at 6 sizes and 8 start offsets, and timed
(median of 31 runs of about 1 ms, one core, buffer reset subtracted). The rule: asm stays only if
bit-exact and at least 5 % faster at 1920 px.

CPU: Intel(R) Core(TM) i9-10980XE CPU @ 3.00GHz

| Kernel | asm version | pixels | C (intrinsics) ns/px | asm ns/px | asm vs C | bit-exact | verdict |
|---|---|---|---|---|---|---|---|
| fill, opaque | rep stosd | 16 | 0.397 | 0.477 | +20 % | yes |  |
| fill, opaque | rep stosd | 128 | 0.083 | 0.088 | +6 % | yes |  |
| fill, opaque | rep stosd | 256 | 0.062 | 0.060 | -3 % | yes |  |
| fill, opaque | rep stosd | 512 | 0.066 | 0.030 | -55 % | yes |  |
| fill, opaque | rep stosd | 1024 | 0.056 | 0.019 | -67 % | yes |  |
| fill, opaque | rep stosd | 1920 | 0.054 | 0.017 | -68 % | yes | **asm kept** |
| fill, opaque | AVX2 asm, 4 stores a loop | 16 | 0.392 | 0.418 | +7 % | yes |  |
| fill, opaque | AVX2 asm, 4 stores a loop | 128 | 0.083 | 0.076 | -9 % | yes |  |
| fill, opaque | AVX2 asm, 4 stores a loop | 256 | 0.062 | 0.063 | +1 % | yes |  |
| fill, opaque | AVX2 asm, 4 stores a loop | 512 | 0.066 | 0.066 | +0 % | yes |  |
| fill, opaque | AVX2 asm, 4 stores a loop | 1024 | 0.057 | 0.057 | -0 % | yes |  |
| fill, opaque | AVX2 asm, 4 stores a loop | 1920 | 0.055 | 0.054 | -0 % | yes | C kept, asm dropped |
| fill, blended | AVX2 asm | 16 | 0.562 | 0.595 | +6 % | yes |  |
| fill, blended | AVX2 asm | 128 | 0.263 | 0.276 | +5 % | yes |  |
| fill, blended | AVX2 asm | 256 | 0.236 | 0.246 | +4 % | yes |  |
| fill, blended | AVX2 asm | 512 | 0.226 | 0.241 | +7 % | yes |  |
| fill, blended | AVX2 asm | 1024 | 0.216 | 0.226 | +5 % | yes |  |
| fill, blended | AVX2 asm | 1920 | 0.215 | 0.223 | +4 % | yes | C kept, asm dropped |
| row blend | AVX2 asm | 16 | 0.430 | 0.539 | +25 % | yes |  |
| row blend | AVX2 asm | 128 | 0.338 | 0.390 | +15 % | yes |  |
| row blend | AVX2 asm | 256 | 0.323 | 0.374 | +16 % | yes |  |
| row blend | AVX2 asm | 512 | 0.319 | 0.375 | +17 % | yes |  |
| row blend | AVX2 asm | 1024 | 0.324 | 0.355 | +10 % | yes |  |
| row blend | AVX2 asm | 1920 | 0.317 | 0.350 | +11 % | yes | C kept, asm dropped |
| glyph blend | AVX2 asm | 16 | 0.661 | 0.751 | +14 % | yes |  |
| glyph blend | AVX2 asm | 128 | 0.607 | 0.640 | +6 % | yes |  |
| glyph blend | AVX2 asm | 256 | 0.620 | 0.637 | +3 % | yes |  |
| glyph blend | AVX2 asm | 512 | 0.614 | 0.634 | +3 % | yes |  |
| glyph blend | AVX2 asm | 1024 | 0.601 | 0.621 | +3 % | yes |  |
| glyph blend | AVX2 asm | 1920 | 0.599 | 0.613 | +2 % | yes | C kept, asm dropped |


**Result:**
- **Kept: `rep stosd` for opaque fills of 512 pixels or more**, 55-68 % faster than the AVX2 store
  loop on this CPU (fast strings). It's in `guicy.h` as `gy__asm_stosd`, used by the SSE2 and AVX2
  fill kernels when the run is long enough. `GUICY_NO_ASM` turns it off. It's used when a whole
  frame is cleared and for wide plain rectangles. It isn't used when a single 64-pixel tile is
  cleared, which is below the 512-pixel threshold.
- **Dropped:** the hand AVX2 fill loop (no faster), blended fill (4 % slower), row blend (11 % slower)
  and glyph blend (2 % slower). They stay in `bench/gybench.c` so the race can be run again on
  another CPU (an AMD Zen may differ), but they're not in the library.
- **Found by the race:** the first run had the glyph asm **70 % faster**. The cause was the C side:
  its 8-byte coverage load went through GUICy's own byte-by-byte copy helper. A plain unaligned
  load made the C glyph kernel **3.4 times faster** (2.04 to 0.60 ns per pixel), and then the asm
  no longer won. All 28 tests still pass with the same bytes on all three kernel sets.

`guicy.o` after step 5: 78,600 / 7,599 / 73,284 (text / data / bss).

## F1: fix what the stress tests found (PLAN-v2, 2026-11-23)

All pixel changes are proven byte-equal by the 33 gytest goldens on all three kernel sets, except
the tile focus outline (item 6), which was re-baselined once after a side-by-side look (at most
22 levels on anti-aliased corner pixels). gystress at 1920x1080, AVX2, median:

| Case | Before F1 | After F1 | F1 budget |
|---|---|---|---|
| hover over one button, 1080p | 0.354 ms | **0.046 ms** | 0.15 |
| full redraw of the typical screen, 1080p | 4.17 ms | **0.63 ms** | 2 |
| one rounded box with a border (92x24, r 4) | 30.0 us | **2.3 us** | - |
| 1,000 visible buttons, full redraw | 24.9 ms | **2.87 ms** | 4 |
| 100,000-line list, unchanged frame, culling only | 83 ms | **3.64 ms** | 20 |
| the same list with `gy_scroll_rows` | - | draws exactly what a 100-line list draws (test `f1_cull`) | 0.5 |
| 4-tile focus move | 135 tiles, 2.2 ms | **51 tiles, 0.18 ms** | 0.4 |
| a 1,040 px line, 2 px wide | 1.45 ms | **0.11 ms** | 0.02 (miss) |
| 512 -> 1024 image, bilinear | 19.2 ns/px | **6.4 ns/px** | 3 (miss) |
| 512 -> 1024 image, nearest | 2.6 ns/px | **0.8 ns/px** | 1 |
| startup to the first frame | 6.95 ms | **3.8 ms** | 30 |
| a glyph miss | 34 us | 34 us | 20 (miss) |

What changed:
1. **Boxes:** per-pixel work only in the corner columns, the straight span one fill, the inside of
   middle rows one fill, and a corner cache per (radius, border). Test `f1_corner_cache` checks it
   against working out every pixel on 400 random boxes in quarter-pixel radii and borders.
2. **Culling:** an instance or a line of text outside the clip isn't kept. The renderer sorts by
   layer once and walks the list once (it was 3 times). Over half the tiles dirty means one plain
   full redraw.
3. `gy_scroll_rows(n, &first, &last)`.
4. **Lines:** each row (or each column, for flat lines) only checks the span the line can reach.
5. **Images:** source columns and weights worked out once per draw; bilinear does two channels
   per multiply.
6. **Tile focus outline:** drawn on its own.
7. **Small:** SelectObject only on a font change; SSE2 for glyph rows under 16 px.
8. **Frozen layouts:** `tests/golden/layouts-2026-11-22.txt` holds 5 saved layout lines with their
   geometry, and test `old_layouts` checks every later step against it.
9. **check_px.py:** 50 unscaled pixel sizes in the widget code (report only; D1 brings it to 0).

Misses, said plainly:
- **The line** is 13 times faster but over budget: the exact per-pixel division is kept for the
  same bytes.
- **Bilinear** is 3 times faster but over budget: SIMD lerp is the next step there if an app
  needs it.
- **The glyph miss** is GDI's own time. A single 1 MB-buffer GetGlyphOutline call was tried: GDI
  was then 11 times slower and gave other pixels, so it was dropped.

Size: `guicy.o` is now 87,728 / 7,958 / 75,520 (text / data / bss), about **95.7 KB** in an exe.
That's +9.6 KB for F1 against the +4 KB estimate, leaving 24 KB of the 120 KB core.

Demo window, hidden desktop, 3 runs: idle 0, 15.6 and 31.2 ms per 60 s (0 to 2 scheduler ticks);
per mouse move 0.16, 0.33 and 0.23 ms (the PC was busy).

## H1: an app's own window, the test desktop, the test font (PLAN-v2, 2026-11-23)

| Thing | Number |
|---|---|
| New API | `gy_attach(hwnd)`, `gy_event(hwnd, msg, wp, lp)` (1 = taken), `gy_wants_frame()`; the app runs `gy_begin`..`gy_end` itself |
| Tests | **37/37** normal (`gytest`) and **2/2** windowed (`gytest --windowed`, relaunched on its own desktop) |
| `w_attach` | an app-made window driven through `gy_event`: the same instance list and the same pixels as off screen, through hovers and a click |
| `w_open` | `gy_open` + `gy_frame` driven by posted messages: 14 frames run, the same instance list and pixels as off screen |
| `h1_guard` | in a test build, `gy_open` and `gy_attach` refuse on the Default desktop, with a plain error |
| `h1_texts` | the text-record hook lists 26 texts of the v1 scene with their colour and the colour under them (Build on the button colour, Name on the bg) |
| `h1_test_font` | the synthetic font, through the OS table: at 16/32/48 px, widths 24/48/72, lines 16/32/48, glyph boxes exactly 2x |
| Examples | `examples/hello.c` and `examples/fifteen.c` build from a bare folder with clang **and MinGW gcc 16.2**, both at `-Werror` (`build.cmd examples`); hello.exe 157 KB with clang, 166 KB with gcc (all of GUICy + the static C runtime; the plan's optional `GUICY_SMALL` isn't built) |
| Size | `guicy.o` 89,712 + 8,082 = **97.8 kB** (+2.1 against the +2.5 budget) |

Found and fixed while making the windowed tests honest:
- **Clicks use their own position.** A click now takes its position from the button message itself.
- **A late mouse-leave waits for the frame.** A mouse-leave that arrives while a click is being
  handled now waits for the end of the frame. Before, a fast click and a quick leave could lose the
  click. The hidden desktop showed it: Windows queues the leave after the button messages.
- **No more made-up end pointers.** gcc found `s + 0x7FFFFFFF`, which is undefined behaviour in C.
  Text functions now take NULL for "to the end".
- **gcc gets its own no-builtin attribute** (`optimize("no-tree-loop-distribute-patterns")`).

## G0: the one-day GPU spike (PLAN-v2, 2026-11-23)

`bench/gyspike.c` (not part of guicy.h). D3D11 on the RTX 4090: a FLIP_DISCARD swap chain on a
child window, and per frame GUICy's tile hash pass, one Map of the frame's instances (798 here),
one DrawInstanced and Present(1, 0). It runs on a desktop of its own and is timed with
QueryThreadCycleTime (this thread's CPU cycles) and D3D11 timestamp queries; 9 runs of 200 frames,
medians. The CPU path is timed the same way on the same scene (gy_end only; the UI pass is the
same on both paths).

| Running case | CPU path, CPU ms | GPU path, CPU ms (hash + Map + Draw + Present) | GPU time on the GPU | Under "every case, ties lose" |
|---|---|---|---|---|
| typing one character | **0.013** | 0.124 | 2.83 | CPU |
| hover on and off a button | **0.080** | 0.124 | 2.83 | CPU |
| full redraw | 0.385 | **0.124** | 2.83 | GPU on CPU time alone, CPU once the GPU's own time counts |

- **Spread:** the GPU path's CPU cost was 0.103 to 0.128 ms across the 9 runs; the hash pass alone
  is 0.013 ms.
- **Present:** all 1,800 presents came back occluded (the test desktop is never shown), so a shown
  window's present cost isn't in these numbers; on a shown window it can only be higher.
- **The 2.83 ms of GPU time** is far more than 798 quads should take on this card. Most likely the
  GPU sits in its idle power state between such small frames. It's reported as measured, not
  explained away.

**Result:** the GPU path's fixed CPU cost per frame, before any GPU time, is about 10 times the CPU
path's typing frame and 1.5 times its hover frame. Under the user's rule (every running case must
win; a tie loses) **the CPU renderer stays the default**. G1 becomes opt-in work after the ports,
as PLAN-v2 planned for this outcome, and the visible race (check A) isn't needed. The GPU stays
worth building for apps that redraw everything every frame (animation, big canvases), where the
full-redraw row is the one that counts.

## D1: everything scales (PLAN-v2, M1, 2026-11-23)

| Thing | Number |
|---|---|
| Tests | **49/49** normal + **3/3** windowed (`w_attach`, `w_open`, `w_dpi`); every golden PNG made again from one clean run |
| Size | `guicy.o` 97,520 + 9,290 = **106.8 kB**: +9.0 against the +6 budget, 3 kB over |
| A scale change and its first frame at 1925x1188 (fonts, atlas, full redraw) | **2.5-2.9 ms** (budget 10) |
| `check_px.py` | **0** unscaled pixel sizes in the widget, layout and tiling code (50 at F1) |

What is in it:
- **The factor:** monitor factor x zoom x font ratio. The monitor factor is max(DPI/96, the shorter
  side/1080) in 25 % steps (`d1_monitors`: 4K/96 200 %, 1440p/96 125 %, portrait 1440x2560/96 125 %,
  1080p/144 150 %, DPI-only 1440p/96 100 %). `GY_SCALE_DPI_ONLY`, `GY_SCALE_FIXED` + `gy_scale_set`.
- **Sizes in em of the font,** resolved once per scale or font change into whole pixels. At 100 % the
  resolved theme is exactly today's integers (`d1_resolved`), so every old golden stayed byte-equal
  through stages A-E. At 125 %: rows 35 px, gaps 8, the font 19 px, lines 1 px.
- **The API is in DIPs** (`gy_rect` is float); inside everything is whole device pixels (`gy__ir`), so
  floats never reach the tile hash. Line and border widths are whole pixels (at least 1), and thin
  axis-aligned canvas lines are snapped to pixels.
- **Fonts and the glyph atlas** are made again at the new scale; the atlas pages are reused.
- **Zoom, VS Code style:** Ctrl+= / Ctrl+- (and the numpad) in 10 % steps from 75 % to 300 %, Ctrl+0,
  Ctrl+wheel. Saved with the font size in one line (`gy_view_save/load`). The keys are clash-checked
  through `gy_keys_owned` (`d1_zoom`: an app that owns Ctrl+= keeps it, a banner says so, and
  numpad + still zooms).
- **Monitors:** per-monitor DPI v2 for `gy_open`, WM_DPICHANGED takes Windows' suggested rect at
  once, a same-DPI monitor of another size switches once at the end of the move around the window's
  centre, and the opening size is capped to the work area (`w_dpi`, on its own desktop with stubbed
  monitors). **The user's case:** both monitors are 125 %, and a move between them changes nothing.
- **High contrast:** the system's colours while it is on, the app's own back when it goes off, live
  on WM_SETTINGCHANGE (`d1_contrast`).
- **Images:** `gy_image` scales nearest by default (pixel art stays sharp at 125 %), and
  `GY_IMG_DEVICE_PX` draws 1:1. This is the only pixel change at 100 %: the 16 goldens with the
  test images. A copy built with the old image rule matched every old golden, which proves nothing
  else moved.
- **No seams** (`d1_seams`): at 125 % x every zoom step down to 0.75, pixel -> DIP -> pixel is the
  identity, and a 1-DIP canvas line is exactly 1 px.
- **Exact scaling** (`d1_exact`, synthetic font): 80 instances at factors 2, 3 and 4, each rect k
  times the 1x one within the rounding of one halving (k/2 px).

**Before/after on the user's monitors:** `bench/d1_before_after_125.png` (today at 100 %; 125 % on
DISPLAY2 2560x1440; 125 % on the portrait DISPLAY3, where the 1540 DIP window opens 1440 px wide
and the layout reflows).

Deviation, said plainly: the plan's "a zoom-in first grows the window up to the work area" is not
in. Zoom keeps the window's size, as VS Code does. Growing the window matters only for locked
layouts, so it moves to L1.

Found on the way:
- The zoom's 10 % rounding ran on every frame, so 75 % came back as 80 %.
- The golden PNGs for people had gone stale: the hashes were right, but the PNGs were made from
  left-over pictures. gytest now empties `work\out` at the start of a full run, and every PNG was
  made again.

## X1: text and input - fallback glyphs, keyboard focus, IME (PLAN-v2, 2026-11-23)

| | |
|---|---|
| Commits | 674c2b4 fallback glyphs, 83796c6 keyboard focus, bbe4376 IME, 3f2d489 gcc fix |
| Tests | **54/54** normal and **4/4** windowed; every old golden byte-equal |
| Size | `guicy.o` 104,944 + 10,079 = **115.0 kB**: +8.2 against the +10 budget. With `GUICY_NO_IME` and `GUICY_NO_FALLBACK` 111.0 kB |
| Examples | hello.c and fifteen.c build clean with clang and MinGW gcc at `-Werror` |

- **Fallback glyphs** (`x1_fallback_100`, `x1_fallback_125`): Japanese, Chinese, Korean, symbols
  and emoji (above U+FFFF too, which were boxes before) in a mixed list, at 100 % and 125 %. 22 of
  the 23 non-Latin characters come from a fallback font, 1 is the font's own, 0 have no font. The
  first frame with every fallback font loaded takes **3.4-4.3 ms** (budget 30 ms); 0 glyph misses
  after it. The user's language puts its own Han face first (Yu Gothic, YaHei, JhengHei or Malgun).
  Emoji are one colour: the atlas holds coverage only (colour emoji were out of scope).
- **Deviation, said plainly:** the plan said DirectWrite with a hand-written
  `IDWriteTextAnalysisSource`. Instead GUICy reads each font's own `cmap` table (formats 4 and 12,
  every offset bounds-checked) and takes a missing character from the first of 14 of Windows' own
  fonts that has it, by glyph number, through the same GDI rasteriser. No COM, about 2 kB against the
  5-8 planned, and the glyphs look exactly like GDI's. What it gives up: DirectWrite's own fallback
  list; ours is fixed in the code (`gy__fb_faces`). `GUICY_NO_FALLBACK` drops it.
- **Keyboard focus** (`x1_focus_walk`, `x1_focus_keys`, `x1_focus_ring`): Tab and Shift+Tab visit all
  12 widgets of the v1 scene once, in order, and wrap. Enter or Space presses buttons, checks,
  selects, combos and trees, and starts typing in a number box. Left/Right step sliders and numbers.
  A Tab into an edit box gives it the keys with all the text selected. The outline shows only after a
  Tab; a click moves the focus without it, so mouse use looks as before.
- **IME** (`w_ime`, windowed, imm32 stood in for, real `WM_IME_*` messages): the composition is drawn
  in the edit box at the caret, underlined, in the fallback font. The candidate window goes under the
  caret, so it never covers the line. Shown, changed, committed and cancelled all work, typing
  arrives after it, and undo takes a commit back in one step. imm32 loads at run time, so there is no
  new library to link. `GUICY_NO_IME` drops it.

## L1: developer locks (PLAN-v2, M2, 2026-11-23)

| | |
|---|---|
| Commit | 7c3e343 |
| Tests | **69/69** normal, **5/5** windowed; `--old-theme` 61/61 byte-equal to the pre-theme goldens |
| Size | `guicy.o` 113,209 + 11,218 = **124.4 kB**: +5.0 against the +4 budget, 0.6 kB under the 125 kB cap |

- **API:** `gy_tile_rule(name, (gy_rule){ .side, .w, .h, .tab_of, .lock })`, the flags `GY_LOCK_MOVE`,
  `SIZE`, `CLOSE`, `FLOAT`, `TABS`, `SPLIT`, `ALL`, `gy_layout_lock(on)`, `gy_tiles_reset()` (the user's
  key Alt+Shift+Backspace), and `GY_SPLIT_LOCK` for `gy_split` dividers.
- **One gate** for the tile keys, title drags, drops and dividers. A refusal changes nothing, shows
  "Locked: <name>" for 2 s, and eats the key. Locked titles show a padlock; locked dividers give no
  resize cursor.
- **`l1_flags`:** 8 user actions (swap key, title drag, grow key, divider drag, flip key, close key, a
  tab dropped in, for TABS and for SPLIT). Each is refused on the locked tile, with the saved line
  byte-equal, and done on the unlocked one. A refused tile key never reaches the app.
- **`l1_size_resize`:** a SIZE-locked side panel stays 200 px at 900 and 1300 wide; unlocked, it goes
  200 -> 290.
- **`l1_layout_lock`:** with the layout locked, 4 actions on unlocked tiles are refused. Turned off,
  the tile's own lock stays and the others move again.
- **`l1_hostile_load`:** a hand-edited line put the locked tile in two places and stacked it with
  Main. After the load it is back at its rule place and size, alone. The loader now refuses a tile
  named twice and an empty stack.
- **`l1_reset`:** after a swap, a grow and a close, Alt+Shift+Backspace gives the code layout's line
  byte for byte.
- **`l1_too_small`** (side locked at 400 DIPs):
  - 1000 wide: 100 %, nothing changes.
  - 700 wide: GUICy's own zoom goes to 90 % and the side stays 400 DIPs.
  - 380 wide: 75 %, the locked size gives way (0.68, 272 DIPs) in the same place, with a gold note.
  - Grown back: 100 % and 400 DIPs exactly.
  - The window's smallest drag size is raised to fit the locked sizes, capped at the work area.
- **`l1_split_lock`:** a locked `gy_split` divider doesn't move under a drag.
- **`l1_fuzz`:** 10,000 random tile keys, drags, loads (including garbage), resets, resizes and opens.
  After each one the locked panel is at x 4, 200 px, alone (or fills the window when it is the last
  tile). Over the run the unlocked tiles moved and resized.
- Placement found on the way: a tile with a side rule is never split or stacked into. When it is the
  only tile, the next one goes beside the whole layout, opposite it.
- Not built (as planned): the `GUICY_TILING_FULL` user locks and layout undo, and the plan's "one log
  line" after a load re-applies the locks (GUICy has no log yet; the result is in the tests).

## speed: a faster input path (plans/speed.md, wave A, 2026-11-29)

### bbb_kit walk

Read only, as the first step of S2 and before any S2 code was committed: X:\bases, branch
`guicy-port` at af67817 (that day's head). `redraw()` is `gy_wake()` (gui/bbb_kit.c:195). A site that
changes drawn state without `redraw()` used to show on the next mouse move; with S2 a move that
crosses no hit rect runs no frame, so it shows only on the next edge input, animation or wake.

| site (gui/bbb_kit.c at af67817) | what it changes | drawn | reaches `redraw()` | verdict |
|---|---|---|---|---|
| 1894, timer 7 (tooltip's 500 ms) | `tipShown` | yes | yes | fine |
| 1927-1935, timer 3 (meters) | the meters | yes | yes, falls through when `meters_shown()` changed | fine |
| 1936-1947, timer 1 (`anim++`), timers 2 and 5 | the picked-card outline; digit entry; the Big view shrink | yes | yes (fall through to 1948) | fine |
| 1895, timer 8, `th_poll` (gui/theme_sample.c:38) | the theme picture | yes, while `thShow` | yes | fine |
| 1892, `WM_ENDED`, `on_ended` | the job's end state | yes | yes (ends in `redraw()`) | fine |
| 425-448 and 449, `WM_LINE` records `log` (only while Details shows), `error`, `fetch`, `fetched`, `choice`, `skip`, `retry`, `built` | head, sub, cells, the log | yes | yes | fine |
| gui/gy_face.c:456, 471 | the footer height, the hint | yes | yes (`gy_wake`) | fine |
| **1937-1945, timer 4, `live_poll()` then `return 0`** | each building card's live note (`L->nt`, stage segments, plan picture, `shownLeft`) | yes | **no** | **needs a fix**: `redraw()` when `live_poll` changed a note. Hidden today by timer 1's 60 ms redraw while `busy`; late when `throttle_ok(1)` holds a tick back |
| **424, `on_line`, a line that is not a JSON record** | `logw(t)`: the Details log | yes, while Details shows | **no** | **needs a fix**: `if (showDetails) redraw();` as the `log` record does |
| 427, the `folder` record | `outFolder` | no (used by Open folder only) | no | fine, not drawn |

The two fixes are for the bbb session on guicy-port (through the Master Control session), not made by
this group. S2 lands before them: each stale picture is the app's bug, and both are named in
plans/speed.md risk 3.

### What was built (branch wave-a/speed)

| Part | Commit | What |
|---|---|---|
| S0 | a9fe2c3 | counters (`presents`, `leaves`, the seven `gy_stats` fields), demo.c's `GY_STATS_FILE` line after every `gy_end`, baseline.py (measured spans, cycles, `GY_MOVES`, idle-only mode), speed_rounds.py, speed_gate.py, gystress section 9 and its `GY__SPEED_OUT` twin |
| S1 | a99df74 | the same list: an equal draw list hashes no tiles |
| S2 | 2b3f267 | the move filter, the cancel, `WM_SETCURSOR` and the arrow back |
| S3 | 08888bd | the settle skip, `gy_again` |
| S4 | not built | its gate read 22.6 % at S0 and 18.2 % after S3, under the 25 % bar |

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| main 0a114b3 (before) | 113,209 | 11,218 | **124.4** | 84,200 |
| S1 | 113,993 | 11,258 | 125.3 | 88,392 |
| S2 | 117,415 | 11,294 | 128.7 | 252,280 |
| S3 (the branch head) | 128,997 | 11,346 | **140.3** | 238,152 |

+15.9 kB against the spec's estimate of about 2.7. Most of it (about 11.5 kB) is S3's `GY__HOT`:
`gy__mouse_in` and `gy__button_logic` always inlined, which the per-frame gate needed (the 1,000-button
scene was +12 % without it). bss +154 kB (the two hit lists, the snapshots, the tile copy).

### The leave question (S0)

| desktop | posted moves | `WM_MOUSELEAVE` | per move |
|---|---|---|---|
| baseline.py's hidden desktop (`build\demo.exe`, 600 moves) | 600 | 600 | **1.00** |
| gytest's windowed desktop (`w_speed_leaves`, 100 moves) | 100 | 100 | **1.00** |

A leave follows every posted move on both hidden desktops (the real cursor is never over the window),
so the "with leaves" rows are the measured path. With the cancel, a posted move and its leave cost no
frame at all on the demo scene.

### The input path in counts (`speed_demo_path`, the demo scene, baseline.py's 600 moves)

| run | UI passes | gy_speed(0) | moves skipped | settles skipped | frames drawn | hits per frame (median / max) |
|---|---|---|---|---|---|---|
| plain (a real mouse on a real desktop) | **72** | 1,200 | 528 of 600 | 72 | 72 | 9 / 9 |
| a leave after each move (the hidden desktop) | **0** | 1,200 | 1,200 of 1,200 (moves and leaves) | 0 | 0 | - |

The last picture equals `gy_speed(0)`'s in both runs.

### gystress section 9 (offscreen, AVX2, 1540x950, the demo scene, 600 moves)

Medians are per move over all passes; most moves run no pass at all once S2 is on, so the medians
there are 0 and the p95 shows the moves that cross a widget's edge.

| case | total ms per move (median) | p95 | UI ms | gy_end ms | UI passes per move | moves skipped | settles skipped | same lists | leaves |
|---|---|---|---|---|---|---|---|---|---|
| gy_speed(0): the 0.5.0 path | 0.0946 | 0.1731 | 0.0535 | 0.0411 | 2.00 | 0 | 0 | 0 | 0 |
| gy_speed(0), with leaves | 0.0948 | 0.1734 | 0.0537 | 0.0410 | 2.00 | 0 | 0 | 0 | 600 |
| S1 | 0.0596 | 0.1502 | 0.0535 | 0.0061 | 2.00 | 0 | 0 | 1,128 | 0 |
| S1, with leaves | 0.0594 | 0.0671 | 0.0534 | 0.0060 | 2.00 | 0 | 0 | 1,200 | 600 |
| S1+S2 | 0 | 0.1450 | 0 | 0 | 0.24 | 528 | 0 | 72 | 0 |
| S1+S2, with leaves | 0 | 0 | 0 | 0 | 0.00 | 1,200 | 0 | 0 | 600 |
| S1+S2+S3 (all on) | 0 | 0.1154 | 0 | 0 | 0.12 | 528 | 72 | 0 | 0 |
| S1+S2+S3, with leaves | 0 | 0 | 0 | 0 | 0.00 | 1,200 | 0 | 0 | 600 |
| S1+S3 (moves not filtered) | 0.0304 | 0.1156 | 0.0269 | 0.0034 | 1.00 | 0 | 600 | 528 | 0 |

No scene ran into `GY__HITS` (hits_max 9 here; 38 at most in the audit scenes).

**S4 gate** (hash loop as a share of a hover-change move): 22.6 % at S0, 13.3 % after S1, **18.2 %**
after S3. Under 25 % each time, so S4 and `speed_rehash_equal` were not built.

### The per-frame gate (gystress against its `GY__SPEED_OUT` twin, tools/speed_gate.py)

Median UI pass + gy_end per frame, 200 frames, the two exes run alternately (7 or 9 rounds). Scenes 1-3
run with S1 off in both builds, so the rows show the cost of the rest, not S1's saving; scene 4 is never
a same list, so it shows the S1 compare's cost.

| gate | scene | full | compiled out | more |
|---|---|---|---|---|
| S1 compare (before S1 landed) | demo, hover on/off | 0.0252 / 0.0519 | 0.0252 / 0.0515 | +0.5 % **pass** |
| S2 recording, first version (`{rect, answer}` entries, dedup) | 1,000 buttons | 0.1283 / 0.0303 | 0.1092 / 0.0301 | +13.9 % MISS |
| S2 recording as landed (rect-only entries, the answer recomputed from the frame's mouse place) | worst scene (stateful widgets) | | | +2.4 % **pass** |
| S3 settle half, as landed | 1,000 buttons, move frames | 0.1014 / 0.0292 | 0.1026 / 0.0290 | -0.8 % pass |
| | 1,000 stateful widgets + `gy_hovered`, plain | 0.1137 / 0.0328 | 0.1049 / 0.0330 | +6.2 % MISS |
| | 1,000 stateful widgets + `gy_hovered`, move frames | 0.1153 / 0.0332 | 0.1051 / 0.0330 | **+7.5 % MISS** |
| | tiles, plain / move frames | 0.0200 / 0.0154, 0.0205 / 0.0162 | 0.0194 / 0.0155, 0.0195 / 0.0155 | +1.4 %, +4.9 % MISS |
| | demo, hover on/off | 0.0249 / 0.0517 | 0.0244 / 0.0519 | +0.4 % pass |

**The S3 gate is missed** (stateful widgets +6-7.5 %, tiles' move frames +4.9 %). What was tried: the
snapshot out of line, a cheaper hover signature, consecutive-rect dedup, function and loop alignment.
The numbers move by several percent with code layout alone (the tile scene went from +1.4 % to +7 %
for a compare added to a function it hardly calls), so part of the miss is layout, not work; it was
not reworked further in this step and is left for a review.

### The audits (gytest, every scene at factors 1, 1.25 and 2, with and without leaves)

| test | what | result |
|---|---|---|
| speed_move_audit | 2,000-move walks with drags and the clock moved 0-3 s; every skip and cancel checked by a forced frame at the same clock; per-step pixels against the `gy_speed(0)` replay | 0 mismatches in about 92,000 checks; moves skipped 88-96 % per scene; tip walk clean; `sp_fault` seen (147 mismatches) |
| speed_settle_audit | the same walks with moves not filtered, checking settle skips | 0 mismatches; about 11,600 settle skips per scene |
| speed_off_equal | tiles, click_check, v1_popup_trap, tile_keys, l1_fuzz (49,005 inputs) | every frame hash equal between `GY_SPEED_ALL` and 0 |
| w_speed_idle | 60 s in one `gy_frame`, with a `WM_SETCURSOR` and two moves sent in the middle | 0 frames, 0 presents; moves +3, skipped +3 (2 moves and 1 leave) |

The audits found three exactness bugs the spec had not named, all fixed on this branch: a tile
inserted or dropped after the tile chrome was drawn now asks for one more pass; the "Locked" note asks
`gy_animate` for its end every frame (an earlier animation could take the one the refusal asked for);
and S3 does not skip the settle pass after a frame that read the mouse as numbers (a slider or number
drag writes the app's value through its pointer).

### Timing against the Win32 controls app (tools/speed_rounds.py, 2026-11-29 04:29-06:41)

9 rounds, the exes in an order rotated each round, each through baseline.py on its own hidden desktop
with `GY_IDLE_S=10` and `GY_MOVES=6000` (measured spans, idle subtracted). `demo-0.5.0` is built from
the 0.5.0 release commit 5cfd825 in a worktree; `demo-S0` is this branch at S0; `demo` is the branch
head. 131.8 minutes. Raw lines: bench/speed/results.jsonl.

| exe | CPU ms per move, median [min-max] | cycles per move, median [min-max] | frames for the 6,000 moves (count run) |
|---|---|---|---|
| Win32 controls (`X:\gui-compare\build\win32_native.exe`) | **0.0391** [-0.0615-0.0703] | **132,411** [96,515-147,897] | - |
| GUICy 0.5.0 | 0.2396 [0.1484-0.3125] | 901,497 [592,982-953,214] | (no counters) |
| GUICy S0 | 0.2500 [0.1361-0.2865] | 895,324 [586,783-964,445] | 11,998 (and 5,999 leaves) |
| **GUICy, the branch head** | **0.0651** [0.0188-0.1484] | **245,610** [165,183-274,009] | **0** |

- **The bar is not met.** GUICy's median is under 0.5.0's by 3.7 times on both figures, but above
  Win32's: 0.0651 against 0.0391 ms, 245,610 against 132,411 cycles.
- **GUICy runs no frame on these moves at all** (0 frames, 0 presents in the count run; every posted
  move and its leave are skipped or cancelled, `speed_demo_path` with leaves: 0 UI passes against
  1,200). What is left is the message path: on this desktop each posted move brings a
  `WM_MOUSELEAVE` back (1,000 leaves per 1,000 posted moves, S0), so GUICy handles two messages and
  calls `TrackMouseEvent` once per move, where the Win32 app's own code handles one and asks for no
  tracking (its themed controls may track inside comctl32; that app was not changed to count it). On
  a real desktop a mouse inside the window brings no leave, and `speed_demo_path` plain (72 UI
  passes for 600 moves, against 1,200) is the path a user gets.
- **S0 against 0.5.0:** 0.2500 against 0.2396 ms and 895,324 against 901,497 cycles: inside the noise
  between rounds (the ranges overlap widely), as the bar for S0 asked.
- Per spec the README makes no claim (user decision 1).

### Idle, counted (60 s, idle-only mode, `GY_STATS_FILE`)

| exe | stats lines in [idle_from, idle_to] | exit line - pre-idle line (frames, drawn, presents) | closed clean | idle CPU ms / 60 s |
|---|---|---|---|---|
| GUICy, the branch head | 0 | 0, 0, 0 | yes | 31.2 (two 15.6 ms ticks) |
| GUICy S0 | 0 | 0, 0, 0 | yes | 46.9 |
| GUICy 0.5.0 (no stats hook: CPU only) | - | - | yes | 15.6 |

The first idle run's check reported the exit line (written after the close, in the same 15.6 ms tick as
`idle_to`) as a frame; speed_rounds.py now leaves the exit line out of the window check, and the two
GUICy exes were checked again with `--idle-only`. `w_speed_idle` in gytest counts the same thing in
one `gy_frame` call: 0 frames, 0 presents over 60 s.

### Open follow-ups (merged as is, Master Control's call, 2026-11-29)

- **The S3 gate missed its 3 % bar:** the worst scene is +7.5 % per frame (1,000 stateful widgets +
  `gy_hovered`); tiles' move frames +4.9 %. An out-of-line snapshot, a cheaper hover signature, rect
  dedup and code alignment were tried. Part of the miss is code layout, not work: the same source
  swings several percent with layout alone. The cost lands only on frames that still run; most moves
  now run none.
- **Win32 is still faster per mouse move:** 0.065 ms (GUICy head) against 0.039 ms (Win32 controls),
  medians of 9 rounds. GUICy runs 0 frames on these moves; what is left is the `WM_MOUSELEAVE` that
  every posted move brings back on the hidden desktop and the `TrackMouseEvent` that re-arms it. The
  "beat Win32 controls" goal is not met, and the README makes no speed claim (Q1).
- **Size:** +15.9 kB (124.4 to 140.3) against the spec's estimate of about 2.7. About 11.5 kB of it is
  S3 always-inlining `gy__mouse_in` and `gy__button_logic`, which the button scene's gate needed.

## G2: containers and tab overflow (plans/g2.md, wave A, 2026-11-29)

### What was built (branch wave-a/g2)

The tile tree is N-ary: a container holds any number of children (first/next lists) and has one
arrangement, `GY_ARR_H`, `GY_ARR_V`, `GY_ARR_TABBED` or `GY_ARR_STACKED` (`gy_tile_arrange`). Pools:
64 tiles, 16 tabs a stack (automatic placement still stops at 8), 128 nodes, depth 64. A tile's whole
label (`##` part too, 63 bytes) is what is saved. Lines are `gy2:v<n>:...` with a strict grammar; old
lines load by the old rules; the loader checks the whole line before it changes anything. A strip
whose tabs don't fit shows the tabs around the active one and a » that lists them all; Alt+Shift+T
opens the same list (with every tabbed or stacked container around the stack); Alt+T steps the tabs,
then the containers' branches, odometer style. No MOVE, SIZE or TABS tile is ever inside a tabbed or
stacked container.

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss | `sizeof gy__c` |
|---|---|---|---|---|---|
| main 2a5c686 (before) | 129,013 | 11,346 | **140.4** | 238,152 | 236,024 |
| wave-a/g2 | 155,189 | 13,696 | **168.9** | 277,304 | 274,512 |

+28.5 kB against the spec's estimate of about +12.4 kB. The biggest parts: the TABBED/STACKED chrome (4.7 kB), the strip
with its overflow and » (4.4 kB), the gy2 parser (3.0 kB), the generic list (2.5 kB), the tree API
(unlink by px, shares, link, norm: about 2.6 kB) and the tile chrome growing inside `gy_tile`
(+1.6 kB). Every widget call site inlines speed's `GY__HOT` `gy__mouse_in` / `gy__button_logic`, which
is part of the strip's and the list's size. The cold parts (loader, saver, checks, the list, the hider
chrome) are built for size (`GY__SMALL`). The node grows from 84 to 148 bytes and the tile from 116 to
144: with speed's copies of the tree (`carry_tn`, `carry_tl`) that is +38.5 KB of `gy__c` (the spec's
+19 KB counted one copy).

### Tests

| run | tests | result |
|---|---|---|
| normal | 100 off screen (79 + 21 new) | 0 failed |
| `--old-theme` | 100 | 0 failed (the 21 new tests got their old-theme lines with `--update`, named) |
| `--speed-off` | 100 | 0 failed |
| `--windowed` | 11 (10 + `w_g2_idle`) | 0 failed |

The new tests: g2_old_convert, g2_nary_layout, g2_nary_locked, g2_divider_nary, g2_keys_nary, g2_norm,
g2_pools, g2_hostile_load, g2_version, g2_api, g2_tabbed, g2_tabbed_locks, g2_load_bounds (53 bad
lines refused whole, the worst default-build line of 16,956 bytes round-trips), g2_load_fuzz (10,000
lines: 1,151 accepted, 8,849 refused, every accepted one sound and save-load-save byte-equal),
g2_lock_fuzz (10,000 events, 373 list visits), g2_more_fit, g2_more_stable, g2_more_pick,
g2_more_locks, g2_more_dirty, g2_more_idle; and `w_g2_idle` (the list open on a real window: 5 s, 0
frames, 0 presents). Speed's audits got three G2 scenes (an overflowing TABBED strip, a STACKED
container, the TABBED list open): 0 mismatches, moves skipped 92-93 %, settles skipped in all three.
`speed_carry_fields` passes with G2's carry fields (carry 312, node 148, tile 144 bytes, no holes).

### The look-neutral proof (g2.md 4.1)

- `gytest --no-more` (no », no tab_menu key, no list): every test from before G2 gives the pre-G2
  golden, byte for byte, in all four runs (`--no-more`, with `--old-theme`, with `--speed-off`, with
  both). The one line that differs from the committed hashes is fix_tile_many, whose committed golden
  is now its » picture: under `--no-more` it gives 8ec9bdac50403198 / 99a9f9755c3480be, which are
  2a5c686's lines exactly. The g2 tests are left out of `--no-more`; the audits keep the tabbed and stacked scenes (no »), and the list scene is the tabbed one there.
- l1_fuzz: `tools/fuzz_trace_cmp.py` on the pre-G2 trace (2a5c686 with `tools/l1_trace.patch`) and
  G2's `--no-more --trace l1_fuzz`: the first difference is in the line after event 53, which loaded
  `garbage(` (the old loader emptied the layout, G2 keeps it); none before it. Its golden did not
  change: the test ends on a reset, so its last picture is the code layout either way.
- With the » on, `tools/g2_golden_rule.py`: one golden changed, fix_tile_many (count 48: its 8-tab
  stacks draw a »), in both hash files. Old tests that drew a » or opened a list: fix_tile_many 48,
  old_layouts 36 (its last frame is blank, golden unchanged), l1_too_small 12 (unchanged), l1_fuzz
  1,326 (unchanged, ends on a reset), the speed audits. x1_focus_walk, x1_focus_keys and
  x1_focus_ring drew none, so no setup change was needed there.

### Timing (offscreen, AVX2, 1540x950, the tile scene, best of 7 rounds)

| | 8 tiles: full redraw | 8 tiles: a hover frame | 8 tiles: one `gy_tile` | 64 asked: full redraw | 64 asked: hover | 64 asked: `gy_tile` |
|---|---|---|---|---|---|---|
| 2a5c686 | 0.547 ms | 0.003 ms | 0.039 us | 0.795 ms (32 placed: the old pool) | 0.014 ms | 0.061 us |
| wave-a/g2 | 0.554 ms | 0.003 ms | 0.035 us | 1.024 ms (64 placed, 8-tab stacks with ») | 0.030 ms | 0.059 us |

At 8 tiles G2 is inside the noise; `gy_tile` is an index read now (`tleaf[]`), a little cheaper. At 64
the two rows are not the same scene: the old pool placed only 32 tiles. The hover frames are mostly
skipped by speed's move filter, so they cost near nothing on both. Scratch program: work/sz/tbench.c
(offscreen, AVX2, best of 7 rounds of 50 frames).

### Open follow-ups

- Size: +28.5 kB against the estimate of +12.4 kB (see above); the strip and the tile chrome are on
  the per-frame path and were left at -O2.
- A one-tab child of a tabbed container still shows its own title bar under the strip (risk 5).
- The full-build worst-line case of g2_load_bounds (with full's `;u=` tail) is for full's round, as
  g2.md 4.3 says when G2 lands first.

## full: user locks, layout undo, the title menu (plans/full.md rev. 13, wave A, 2026-11-29)

### What was built (branch wave-a/full)

Under `#define GUICY_TILING_FULL` (off by default): `gy_allow_user_lock`, Alt+L pins the focused tile
for the user (`GY_LOCK_USER`: move, size, close, float, tabs; only the bits the code lock leaves free;
SIZE captured in DIPs in the nearest H/V container with no other locked size), the `;u=` tail on the
gy2 line, a 16-step undo ring with the user-closed set (Alt+Backspace, `gy_layout_undo`), and a
right-click menu on a tile's title (Lock or Unlock, Close, Undo layout; rows a code lock forbids greyed
with "Locked by the app"). Code sizes rank first in every container; user sizes drop out of the need
(`udrop`) before any code size gives way; a code-locked tile is placed by its rule as if no user lock
existed (`GY__PLOCK`). The demo is built with the switch (a Guide section; `--shot ... +lock`).
Section 9 question 1 (a global user lock key): QUESTIONS.md question 9 says per-tile Alt+L only (confirmed by Master Control), so it is not built.

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| c47599f (before) and wave-a/full, default build | 155,189 | 13,696 | **168.9** | 277,304 |
| wave-a/full with GUICY_TILING_FULL | 167,941 | 14,530 | **182.5** | 905,864 |

+13.6 kB of code and data against the spec's estimate of about +2.9 kB (report only, no cap). The ranked
layout (`gy__kfix` over every child at each layout site) and the gate macros are on the -O2 layout
path and inline into `gy__tlayout`, the divider loop, `gy__tn_unlink` and `gy__tneed`; the helpers,
the tail reader and the menu are `GY__SMALL`. BSS +628,560 bytes: the ring (16 x 36,864), `ubefore`
(36,864), and the 12-byte tile growth in `tl[]` and speed's `carry_tl[]`. The worst line (test 9):
tree 16,830 + tail 17,666 = 34,496 bytes.

### The 2.6 proof (the default build is the same program)

`build\guicy.o` of wave-a/full is byte-equal to c47599f's except the 4-byte COFF time stamp in the
file header (bytes 4-7), which differs between any two builds of the same source
(`work/full/objeq.py` masks it). So the byte-equal form passed; the fallback gate was not needed.
The default gytest's rows and goldens are unchanged.

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 100, 0 failed | 126 (100 + 26), 0 failed |
| `--old-theme` | 100, 0 failed | 126, 0 failed |
| `--speed-off` | 100, 0 failed | 126, 0 failed |
| `--no-more` | 79, 0 failed, fix_tile_many SKIP | 105, 0 failed, fix_tile_many SKIP |
| `--windowed` | 11, 0 failed | 12 (+ `w_full_idle`), 0 failed |
| `--long` | | 126, 0 failed |

Every run exits 0 and has no FAIL line. gytest now runs the slow rows (the four fuzzes,
speed_off_equal's l1 walk, both speed audits) with a tenth of their events by default ("quick", the
same seeds, the same goldens); `--long` runs the whole counts. Each line names the mode and its time,
and is flushed as the test ends. `--no-more` skips fix_tile_many (its golden is its » picture since G2).
clang and gcc build both objects with -Werror; `build.cmd examples` builds hello_full.exe with both.

New rows (gytest_full only): full_neutral, full_allow_off, full_user_lock, full_user_padlock (golden),
full_code_final, full_layout_lock, full_size_dips, full_size_conflict, full_line_roundtrip,
full_hostile_tail, full_allow_off_load, full_undo_steps, full_undo_ring16, full_undo_quiet,
full_undo_gate, full_undo_lock, full_undo_load_clears, full_app_place, full_fuzz (10,000 events),
full_dirty_exact, full_nary, full_nary_pinned (golden), full_hiders, full_menu_rows,
full_menu_actions, full_menu (golden); windowed w_full_idle. The three goldens have old-theme lines
too. `speed_carry_fields` checks the full fields; the speed audits got five full scenes (the pill,
the lock message, a held divider drag, a pinned tab in a stack, the title menu with a hint): 0
mismatches, moves skipped 95 %, settles skipped in all five.

### Deviations from the spec

- Undo puts the focus back on the remembered tile's leaf only (when it is shown), without switching
  that stack's tab: `gy_tile_focus` would change the stack's active tab and the undone line would not
  save back byte for byte (test 12).
- Test 4's flip case at 900 x 800: Log splits Main top to bottom there, so the tree is
  H(Side, V(Main, Log)) and Main captures a height; the l1-tree assert is skipped for that case and
  m_swap goes toward Log (down).
- The fuzz (test 19) checks Side's x against the tile area's x while zoomed (the pad scales), and
  skips the pinned-size check on events where `udrop` is or becomes set.
- w_full_idle rests 5 s, not 60 s (the windowed run's 300 s relaunch limit).
- The three full goldens got old-theme lines (the brief asks for them; spec section 3 said none).
- `gy__carry` gains a spare int so it has no tail pad.

### Open follow-ups

- Size: +13.6 kB against +2.9 kB; computing "any code size in p" once per container in
  `gy__tlayout` and moving the ranked reads out of line would cut it.
- A default build refuses a gy2 line with a `;u=` tail (spec section 7 note for g2).
- T1/T4: `tgen` bumps and the Float row, when those groups land.

## p1: docks, items rows with the » menu, N-way splits, the full-build layout parts (plans/p1.md, wave A, 2026-11-30)

### What was built (branch wave-a/p1)

- **Docks** (`gy_dock_begin/end`): a strip cut off any side of the current area (the root, a tile, a
  `gy_split` / `gy_splitn` pane, another dock; refused in scroll regions, panels, trees and popups),
  a `card` box with the widgets inset by `pad`, a handle the user drags or moves with the arrow keys
  (8 DIPs, Shift 1, Home and double-click: back to `def`), `GY_DOCK_LOCK` / `gy_layout_lock(1)`
  refuse with "Locked: <id>", `GY_DOCK_FIXED` has no handle. Root docks come before root widgets and
  the first tile; the tiles fill what they leave (`gy__tile_area`). A locked root dock is a locked size
  under the too-small rule: the zoom goes to 75 % first, then it gives way with the locked tiles.
- **Items rows** (`gy_items_begin/end`, `GY_PX`, `GY_PCT`, `GY_STRETCH`, `GY_AUTO`, min, max, fold,
  `GY_ITEM*` macros): the integer solver of 2.5 (text floors for every unit, stretch shares by
  cumulative int64 edges, freezing at an effective max, folding highest first, ties right to left, the
  reported fallback `gy_items_over`), widths measured on the frame before through `GY__NAT` (one load
  and an untaken branch outside a row), at most 2 extra passes per input (`settle`, `input_gen`), a
  128-row pool with a scratch slot that asks nothing. Folded widgets are still called: hidden ones are
  rolled back by count and get no focus, keys, typing or drags; the » (G2's `gy__more_button`, no copy)
  opens a flat menu on layer 1 with the folded widgets, by mouse or keys (the Tab trap).
- **N-way splits** (`gy_splitn`, `gy_pane_next`, `gy_split_end`): 2..16 panes, PX / PCT / STRETCH
  (integer weights in 1/65536 steps, cap 127), the deficit rule (locked panes give way last, the gold
  note), the three drag cases of 2.5 (A and B exact, C within 1 px), `GY_SPLIT_LOCK`, `GY_ITEM_LOCK`.
- **Full build** (`GUICY_TILING_FULL`): strictness (`gy_item.strict`), wrap rows (`GY_ROW_WRAP`),
  sticky headings (`gy_section_sticky`, 16 regions + a scratch slot, the pin worked out at
  `gy_scroll_begin` from the last pass's list and this pass's offset, the content clip narrowed under it).
- Speed's rules throughout: every frame asked through `gy__ask`, every mouse test through `gy__at`, drags
  through `gy__mxr` / `gy__myr`, the cursor through `gy__cursor` (`speed_raw_reads` passes).
- `examples/docks.c` (built by `build.cmd examples` with clang and gcc at -Werror), and the demo's
  Layout page (`demo.exe --shot out.png 1100 700 +p1`: the toolbar folded, its » menu open).

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| 435a933 (before), default build | 155,189 | 13,696 | **168.9** | 277,304 |
| wave-a/p1, default build | 182,747 | 15,916 | **198.7** | 336,024 |
| 435a933, GUICY_TILING_FULL | 167,941 | 14,530 | **182.5** | 905,864 |
| wave-a/p1, GUICY_TILING_FULL | 198,571 | 16,958 | **215.5** | 979,672 |

+29.8 kB default and +33.0 kB full against the spec's 6.6 and +1.6 (report only, no cap). The P1 entry
points are `GY__SMALL` (`gy_items_begin` with the solver, `gy_dock_begin`, `gy_splitn`,
`gy_pane_next`, `gy__handle_drag`, `gy__item_next`), which took 7.5 kB off a first build. What is
left: the P1 functions themselves (dock 2.9, splitn 2.7, items row 2.3, the » button out of line now
that two groups call it 1.4, the drag 1.2, the solver and the splitn solve 1.9), and the -O2 widget
paths: one `GY__NAT` guard and its width expression per widget, the `fold_hide` test inlined at each
`gy__button_logic` call site (speed's `GY__HOT`), the flat menu branch of the button, and the
container start / end checks (about 9 kB over the widgets and containers). BSS +58.7 kB: 128 rows of
`gy__irow` and the items copy; the full build adds the 17 sticky slots. The bench of section 3 (the
plain-scene 2 % line) was not run; see the follow-ups.

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 131 (100 + 31), 0 failed | 161 (126 + 35), 0 failed |
| `--old-theme` | 131, 0 failed | 161, 0 failed |
| `--speed-off` | 131, 0 failed | 161, 0 failed |
| `--no-more` | 110, 0 failed, fix_tile_many SKIP | 140, 0 failed, fix_tile_many SKIP |
| `--windowed` | 12 (+ `w_p1_idle`), 0 failed | 13, 0 failed |
| `--long` | | 161, 0 failed |

New rows: p1_units, p1_minmax_align, p1_sweep, p1_toolbar_narrow / mid / wide, p1_fold_hidden,
p1_fold_menu, p1_fold_refuse, p1_fold_layers, p1_fold_keys, p1_items_containers, p1_items_more,
p1_chips_cells, p1_wrap_cell, p1_split_nested, p1_auto_settle, p1_many_rows, p1_overflow_none,
p1_dock_layout, p1_dock_refuse, p1_dock_drag, p1_dock_lock, p1_dock_small, p1_dock_too_small,
p1_dock_tiles, p1_splitn, p1_splitn_lock, p1_scales, p1_dirty_exact, p1_contrast; full only p1f_strict,
p1f_wrap, p1f_sticky, p1f_sticky_many; windowed w_p1_idle. Goldens (with old-theme lines): p1_units,
p1_minmax_align, the three toolbars, p1_fold_menu, p1_chips_cells, p1_dock_layout, p1_scales,
p1f_wrap, p1f_sticky. Every older line of `hashes.txt` and `hashes-old-theme.txt` is unchanged (the
diff adds lines only): `gy_row`, `gy_grid`, `gy_split`, tiles and popups draw as before.

Speed's audits have three P1 scenes (a folding items row with its » menu open, the toolbar and docks
with a free and a locked handle, a 3-way `gy_splitn`): 0 mismatches quick and `--long`, moves
skipped 90-93 %, settles skipped in all three. The `--long` run found one real bug before the merge:
the » menu's block rect reached the widgets under it one pass late after an open or a close (a
skipped move then differed from a forced frame at 2x); every open and close now asks two passes.
`speed_raw_reads` passes with P1's code; `speed_carry_fields` counts 8 block rects.

The audits' quick walks are 60 moves (were 200), every scene, factor and leave mode kept, the same
seeds; `--long` keeps 2,000. Each audit went from about 35 s to 12.6 s in the default quick run
(21 s in the full build, which has 8 more scenes).

### Deviations from the spec

- The » menu closes when `popup_id` changes while it is open, not whenever it is non-zero, and opening
  it clears `popup_id` only from layer 0, so a row inside a context menu or popup can open its own »
  menu. So p1_fold_menu's "the » menu stays open throughout" a context menu elsewhere can't hold; the
  test checks instead that a frame with only the » menu has `popup_used` 0 and that a context menu
  nobody draws is gone and stays gone.
- `gy_text_wrap` in a cell: the spec had both "in a fold > 0 cell it acts as gy_text" and "a wrapped
  cell never folds, with an error". Built: it always wraps in its cell, the cell never folds (the
  error names the row), and shown in the » menu (its first pass, before it is known) it is one line.
- Dock arrow keys move the edge (Right / Down move it right / down: a LEFT or TOP dock grows, a RIGHT or
  BOTTOM one shrinks), 8 DIPs or 1 with Shift added to `*size`.
- Drags of dock edges and splitn dividers are incremental (the px moved since the last frame); a dock
  drag adds px / s to `*size`, so +60 px at 1.25 is exactly +48 DIPs.
- A locked root dock giving way is `min(gy__rnd(*size * s * giveway), axis - row_h - split)`: the spec's
  plain formula is wider than the area by construction (the need counts the rest's row), and the rest
  keeps its row. The spec's 700 / 380 widths don't zoom with an AUTO rest; p1_dock_too_small takes 90 %
  and 60 % of the need instead.
- `gy__tiles_fit` reads this frame's dock needs (docks are cut before the tiles, and `gy_end` calls it
  after the frame), so there are no `*_0` copies; unlocked root docks' strips count in the need too (the
  smallest window grows by them, p1_dock_tiles); `dock_lock_was` brings the zoom back when a locked
  dock goes away.
- Data: `gy__irow` has a few more fields (`used_now`, `wrapc_now`, `chg`, `over_w`, `lines`, `mpass`,
  `more`); the context keeps the open row as a pointer and a copy of its items (`ir_it`), and
  `fold_popup`. `gy_item_folded()` reads the open row (0 after `gy_items_end`). `gy_items_over()` is
  rounded DIPs.
- `gy_splitn`: when nothing stretches (or every stretch pane is at its max) the last pane takes the
  rest, so the panes always cover the area. Divider lines are 2 lines wide, as `gy_split`'s.
- Errors: the fold refusal names the label and the row; leftovers set one error each in `gy_tile` and
  `gy_end`, of which `gy_last_error` keeps the last.
- Tests: more / fewer than n and the leftovers are their own row (p1_items_more); the sweep's goldens
  are three rows (p1_toolbar_*); p1f_wrap and p1f_sticky show their 3 widths / offsets in one picture
  (three splitn panes); p1_scales uses the D1 test font and a theme of 4-px multiples (the default 6 px
  gap rounds at 1.25 and the error adds up along a row); p1_contrast leaves out `text_dim` (a slider's
  own label in the menu, under 4.5 : 1 in the old theme); w_p1_idle rests 5 s (the relaunch limit), its
  30 resizes by `SetWindowPos` on gytest's desktop; p1_dock_tiles does not reload old_layouts.
- The audit's row scene opens its » menu at setup (a random walk seldom hits it); a click in the walk
  closes it.
- Section 8: both points undecided, the spec's defaults built (the full parts behind
  `GUICY_TILING_FULL`; `gy_layout_lock(1)` does not lock `gy_split`).

### Open follow-ups

- The three gystress benches of section 3 (the plain scene against 435a933 with the 2 % line, the items
  row scene, the 130-row scene) and the compare.md re-run were not done.
- Size: +29.8 kB against 6.6; moving the `GY__NAT` width expressions into one cold helper per widget
  kind and the container checks out of line would cut part of it.
- `--windowed` takes 189 s default and 219 s full against the 300 s relaunch limit.
- The audits' quick walks did not catch the » block-rect bug (only `--long` did); a quick walk that
  clicks the » now and then would.

## t1: drop zones for tile drags (plans/t1.md and its Master Control wave B review, wave B, 2026-11-30)

### What was built (branch wave-b/t1, cut from main 9b45b4d)

- **The drag** starts only after 4 DIPs (`gy__dip(4)`); a click on a tab never moves anything and never
  shows a note. Past the threshold `gy__c.active` holds the drag's own id (`gy__id3(GY__K_DRAG, t, 0)`), so
  no widget or divider hovers or clicks under it.
- **Five zones** on the shown leaf under the pointer: title-sized guide squares first, then today's 40 %
  middle box (MID stacks a tab), then the nearest side by the diagonals (LEFT / RIGHT / TOP / BOTTOM split
  the leaf, or its tabbed or stacked parent as a whole). A side drop beside a leaf in a same-direction
  parent takes half that leaf's share; otherwise the leaf is wrapped 50/50.
- **One gate** (`gy__drop_sim`): the drop is run on the live tree (the raw `gy__tile_unplace`, then
  `gy__drop_place`), measured and put back byte for byte (`tleaf_stale` after). Offered only when every
  MOVE path holds (or only shortens by the removal's own collapse), every SIZE px holds, no tile goes
  under its minimum, `gy__tiles_fit_calc` gives the live zoom, give-way and (full) `udrop`, and the line
  or a rect changes (SAME otherwise). The zones are cached per (tile, target, area, scale, fitz, giveway,
  `tgen`); entering a leaf tries 5 drops (full: +4 for the strips, once per key), moving inside it none.
- **The preview** is the tried rect itself: a tint of the accent at 25 % with a 2-line accent border, on
  layer 2. `gy__drop_commit` tries the drop once more on the live tree at the release (and at Enter, and
  for a preselection) and lands it only on a fresh OK with the same rect.
- **Ctrl at the release** (user decision 1): today's swap with today's gate (`gy__swap_gate_q`: MOVE on
  both leaves, G2's hider rule; the hook list for T3/T4/T5 is in its comment). While Ctrl is held the
  guides go and the preview shows both stacks' places.
- **Esc** (taken in `gy_begin`, before any app code or popup), a release over no zone, a lost button,
  `WM_CAPTURECHANGED` from another window and `WM_KILLFOCUS` cancel. The button-up now releases the
  capture only when no button is held, inside `own_release`.
- **Alt+Shift+M** (`move`, Q25's default): the move mode. Arrows pick the leaf (`gy__tile_neighbour`),
  Tab / Shift+Tab the open zone, Enter drops, Esc or any other key ends it; every key event and
  character of the frame is the mode's (taken in `gy_begin`), and a mouse press ends it unseen.
- **Full build** (`GUICY_TILING_FULL`): the window's four outer strips (`2 * GY__S.split` deep, inside
  `gy__tile_area()`, so never over a root dock; a strip acts on the root at 25 %), Alt+drag of a tile
  body, Alt+right-drag from the nearest inner edge (exact in px: `gy__share_for_px` inverts the layout's
  rounding; `GY_KEY_MOUSE_L` / `GY_KEY_MOUSE_R` give the gestures to the app), the preselection
  (Alt+Ctrl+arrows, `gy_tile_presel`, tried with a zeroed phantom slot, placed quietly by
  `gy__tile_insert`, no undo step), the divider menu (right-click: Equal sizes, Swap sides, Join as
  tabs, Turn; greyed rows say "Locked by the app") and Alt+Shift+E (`equal`).
- **The eight `tdrag` sites** are gone: `td.tile` ("a drag exists") and `td.on` ("past 4 DIPs").
  `gy__move_matters` and `gy__udrag` read `GY__DRAG_HELD()` (full: an Alt+right-drag too); the load
  prune keeps `t != td.tile`; full_tests reads `td.tile`.
- **Full's undo step** no longer opens at the press: `gy__drop_apply` and `gy__swap_commit` wrap the
  change in `gy__ubegin` / `gy__uend`, so a click, a refused drop, a cancel and a lost button push
  nothing (full_undo_quiet's lost-drag row: count 0, `ubefore_ok` 0). `move` and `equal` join the
  mid-drag refusal and `gy__ubegin` lists; the presel keys are in neither.
- `gy__tiles_fit` is `gy__tiles_fit_calc` (main's body: P1's dock terms, full's `udrop` rounds, saved and
  restored) plus its writes. `tgen` is bumped by every tree, share, lock, load, reset, fit and drop write.
- Speed's rules: no new `passes` write (`gy__ask` only), the mouse through `gy__at` / `gy__mxr` /
  `gy__myr`; the drag's fields, `tgen` and (full) the preselection, the Alt+right-drag and the divider
  menu are in `gy__carry` (`speed_carry_fields`' sums grow by them).
- `gy_input_key` drops 0xFD-0xFF (the pseudo keys never come in as keys).
- `gy__tn_check`: no new code (T1 relies on 11 and 15); T4 18-21, T5 30-38, T3 40-49 stay free.
- Id kinds: `GY__K_DRAG` 0x6208, `GY__K_DIVMENU` 0x6209, and a `_Static_assert` that the kinds stay
  below full's `GY__K_TMENU` (0x6220).
- The demo's **Drop zones** page (a choice in Guide; the pages are now a table later groups append to):
  `build\demo.exe --shot out.png 1540 950 +t1` holds Draft's title over Outline's left zone.
- README: a Drop zones bullet; the header comment above `gy_tile_keys_save` names the new keys.

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| 9b45b4d (before), default build | 182,747 | 15,916 | **198.7** | 336,024 |
| wave-b/t1, default build | 193,595 | 16,598 | **210.2** | 406,920 |
| 9b45b4d, GUICY_TILING_FULL | 198,571 | 16,958 | **215.5** | 979,672 |
| wave-b/t1, GUICY_TILING_FULL | 216,139 | 18,332 | **234.5** | 1,083,528 |

+11.5 kB default and +19.0 kB full against the spec's about 3.9 and 7.5 (report only, no cap). Most of
it is the gate (the five stages, the MOVE / SIZE / fit / SAME checks, the quiet twins), the move mode,
the swap and the drag frame in the default build; the full build adds the divider menu's four actions,
the preselection, the two Alt gestures and the strips. BSS +70.9 kB default (the tree copy 18.9 kB, the
two `GY__LINE_MAX` lines 41 kB, the paths and rects 9.4 kB) and +103.9 kB full (its lines are 36,864
bytes each: 73.7 kB).

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 155 (131 + 24), 0 failed | 192 (161 + 31), 0 failed |
| `--old-theme` | 155, 0 failed | 192, 0 failed |
| `--speed-off` | 155, 0 failed | 192, 0 failed |
| `--no-more` | 134, 0 failed, fix_tile_many SKIP | 171, 0 failed, fix_tile_many SKIP |
| `--windowed` | 13 (+ `w_t1_drag`), 0 failed, 195 s | 14, 0 failed, 225 s |
| `--long` | | 192, 0 failed |

New rows: t1_threshold, t1_zone_geom, t1_zone_left / right / top / bottom / mid, t1_preview_exact,
t1_round_trip, t1_cancel, t1_locks, t1_side_panel, t1_min_size, t1_fuzz, t1_dirty, t1_idle,
t1_keys_move, t1_scale, t1_zone_mid_150, t1_rest_neutral, t1_tabs16, t1_fit_edge, t1_stale,
t1_ctrl_swap; full only t1f_neutral, t1f_alt_drag, t1f_alt_resize, t1f_edges, t1f_presel,
t1f_divider_menu, t1f_fuzz; windowed w_t1_drag. Goldens (looked at first, old-theme lines too):
the five zones, t1_zone_mid_150, t1_fit_edge, t1_ctrl_swap; full t1f_edges, t1f_presel,
t1f_divider_menu. Every older line of `hashes.txt` and `hashes-old-theme.txt` is unchanged (the diff
adds lines only). No existing golden moved; full_tests' `m_drag_out` and the two title drops of the
undo tests now drop 30 px up from Log's bottom (10 px up is the full build's bottom strip) and land in
Log's LEFT zone; their counts are unchanged.

The proofs: `t1_rest_neutral` (t_scene at rest: 92 instances, the same 48-byte list hash as the
pre-T1 build, default and full); `t1_preview_exact` (80 cases, twice: 54 offered, each the result to
the pixel, 24 closed for room, 2 SAME, the hidden ones byte-equal, hover changes nothing live, Settings
SIZE-locked keeps 180 px and the zoom); `t1_fuzz` (1,000 events quick, 10,000 `--long`; every zone
applied, Ctrl swaps applied and refused, the hider refusals counted); `t1_dirty` (moves inside a zone:
0 dirty tiles, 0 drops tried; entering a tile: 5).

Speed's audits walk three T1 scenes (a title drag held over a zone, the move mode, full: a
preselection) with presses on the title rows, so the quick walks start real title drags: 0 mismatches
quick and `--long`; moves skipped 76-92 % (none while a drag is held), settles skipped.
The first `--long` run found one real bug: an Alt+right-press the gesture took but refused (no inner
divider, or a locked one) still let its release open the title or divider menu; the release is now
eaten too (`rdrag_eat`). It also found two test slips (a Ctrl let go with no frame before the release;
an Enter with no zone offered, which the mode eats and stays on), fixed in the tests.
`speed_raw_reads` and `speed_carry_fields` pass.

One drop tried (`gy__drop_sim`, Log onto Picker's top at 1400 x 900, 200 in a row): 2.4-2.5 us (t1_dirty's
log line; two 19 kB tree copies, two line saves, two layouts of a 4-tile tree). Entering a tile tries
5 (full: once per key, 4 more for the strips): far below a frame.

### Deviations from the spec

- Q25 (W2 3.4a): `move` is Alt+Shift+M and `equal` Alt+Shift+E, not Alt+M / Alt+E.
- MID is also refused onto a leaf holding a MOVE or SIZE tile (today's rule, the old drop block's
  "never onto a MOVE or SIZE tile: a tab joining its stack could hide it"). The spec's step 1 left it
  out and test 10 allowed it; G2's g2_lock_fuzz (`--long`, event 7009) caught Log stacked over a locked
  Side, so today's rule stays and g2_lock_fuzz is unchanged.
- The zone tests (3, 5, 13, 14, 18, 18a's later parts) run `t1_scene` (t_scene's four tiles with click
  and key counters) at 1400 x 900, `t1_preview_exact` at 1100 x 700: at 720 x 460 a 173 px tile has no
  room for a side split (each half under the 160 px minimum), so LEFT / RIGHT on Picker are closed
  there. Test 18a's "same as today" part and test 15 stay at 720 x 460 against the pre-T1 references.
- The two reference files (`tests/golden/t1-rest-instances.txt`, `t1-ctrl-swap.txt`) are written by
  `tools/t1_oldref.c` built against 9b45b4d's guicy.h (the post-G2, pre-T1 build), the default and the
  full build giving the same 92 instances and line.
- GUICy has no log: "one log line" for a commit that finds the layout changed is a test counter
  (`gy__test_drop_stale`); the preselection's quiet refusal counts there too.
- Under `gy_layout_lock(1)` the start gate's note is `gy__may`'s own ("Locked: <the tile>"); the drop
  gate's is "Locked: the layout".
- Guide squares are hit targets wherever a leaf shows guides (>= 5 titles), also for a zone that is
  closed (not drawn): the pointer there gives that closed zone, so nothing is offered.
- `gy__may_insert_q` takes the lock bits of what goes in (owner -2: the dragged tile). The drop gate
  uses it for the hider rule only; a MOVE-locked sibling's index shift is left to the result check (a
  pre-check on the live tree would refuse drops whose removal shifts the index back). The strips are
  result-checked only. `gy__swap_gate_q` has no `reg` out value yet (no region refusal before T5).
- Esc ends a drag with or without Alt held (an Alt+drag or Alt+right-drag holds Alt).
- The divider menu is a context menu: mouse and Esc (GUICy's context menus have no arrow keys yet);
  every row has its own key (swap: Alt+Shift+arrows, turn: the flip key, join: Alt+Shift+M onto MID,
  equal: Alt+Shift+E). Turn is greyed by the flip key's gate (SIZE or MOVE under the container).
- `gy_tile_presel` with the side already set sets it again (only the keys toggle). A tile placed by a
  preselection does not take the focus (`gy_tile_open`'s "focus stays").
- Test 1: the release after 4 DIPs over the pressed tab may land a drop on the tile's own stack (its
  TOP zone is open there), so the check is "no tab click": while both tabs stay, the active one is
  unchanged.
- Test 7 (b) (a V container inside a TABBED branch) and test 17's pending-zoom frame are not scripted;
  (a), the fuzz's 68 hider refusals and the fresh release check cover them. Test 17 adds the locked
  root dock case (the fit edge at 665 px with a 120-DIP locked dock, 539 px without).
- Test 23: Side is 260 DIPs at 1400 x 800 (a strip scales the root's children by 0.75 and a 200-DIP
  Side would go under 160 px, so EDGE_L / EDGE_R were always NOROOM in l1_scene). A guide reaching
  into a strip cannot happen (a guided tile is >= 5 titles wide, its RIGHT guide ends 2 titles in from
  its edge, the strip is 2 splits deep); the test logs it. Its picture is `t1f_edges` (spec:
  `t1f_edge_right`).
- Test 26 (`t1f_fuzz`): Side is SIZE | CLOSE without MOVE, so every strip can land (with MOVE, EDGE_L,
  EDGE_T and EDGE_B never can, by design); 6,000 events (`--long`), 600 quick.
- w_t1_drag checks no menu loop only through the drop and keys landing (the menu-loop hooks live in
  the full tests' window proc); it rests no time (no idle row).
- Section 8: Q1 decided (Ctrl keeps the swap), Q2 (the swap obeys the sibling gates) built as the hook
  comment; nothing else undecided.

### Open follow-ups

- Size: +11.5 kB default and +19.0 kB full against about 3.9 and 7.5.
- Test 7 (b), test 17's pending-zoom frame and arrow keys in the divider menu (GUICy's context menus
  have none yet).
- `--windowed` takes 195 s default and 225 s full of the 300 s relaunch limit; the next groups' windowed
  rows should rest 5 s or split the run.
- T2, T4, T5 and T3 put their gates into `gy__drop_sim` and `gy__swap_gate_q` (the hook comment) and
  take `gy__tn_check` numbers from their own ranges.

## t2: layout types (plans/t2.md and its Master Control wave B review, wave B, 2026-11-30)

### What was built (branch wave-b/t2, cut from wave-b/t1 d08542f)

- **Every build:** Alt+Shift+Period (`layout`) and Alt+Shift+Comma (`layout_back`; Alt+Space and
  Alt+Shift+Space until the key review below) step the focused tile's container
  through the arrangements the build has (H, V, TABBED, STACKED; full: also the five below), skipping the ones the
  gate refuses; `gy_tile_layouts(mask)` picks them (fewer than 2: the keys are the app's). The gate
  `gy__may_arrange` (with `gy__psnap`, `gy__pin_snap` / `_same` / `_restore`) replaces G2's `gy__may(p, MOVE | SIZE)`
  for every arrangement change, `gy_tile_arrange` included: it lays the tree out before and after, and refuses
  when a leaf holding a MOVE or SIZE tile, or a pinned child of an automatic container (before or after), gets
  another rect, a tile goes under its minimum, or T1's `gy__tiles_fit_calc` (P1's dock terms, FULL's udrop) gives
  another zoom, give-way or udrop. G2's hider rule stays in it. The line reads and writes `M G P C O` nodes with
  `/nmaster/mfact[/f][/m]` and `*` (the shown free child, `gy__act_free`); the default build lays them out as H,
  keeps them byte-equal, eats the flip / grow / shrink keys on them and keeps `active` in range
  (`GY__KEEPS_ACTIVE`, the "by shares" unlink). `GY_KEY_COMMA` / `GY_KEY_PERIOD`, the names Comma / Period, and a
  key-line saver that writes `none` for a key it cannot write so that it loads back the same. One file-scope
  default table `gy__tkey_def` (W2 3.4a's shape). `gy__tn_check`: arr 0..8, check 22 (nmaster 0..63, mpm
  100..900), check 23 (an automatic container's shown child is free; only automatic containers draw the fallback).
- **GUICY_TILING_FULL:** `GY_ARR_MASTER`, `GRID`, `SPIRAL`, `CENTRED`, `MONOCLE` as pure functions
  (`gy__lay_auto`, `gy__cut`); tiles locked MOVE, SIZE or TABS are pinned: cut off the container's edge first
  (the side rule, else left / top by the locked axis) at their locked size or G2's own span (`gy__tspan`); the
  fallback (a free child under its minimum: the free part drawn tabbed, the strip lists the free children only);
  `gy__focus_sync` before every layout and the counted focus net after the last; make-master (a rotation through
  the free slots, shares stay with the slot), `master_more` / `master_less`, grow / shrink snapping mfact to the
  next 50 per mille, flip mirroring; the master gaps drag (one undo step through FULL's divider drag, a
  double-click puts 550 back); monocle's "i/q" on the title; `gy_tile_master`; count rules
  (`gy_tile_count_rules`, `gy__count_apply` after the first layout, the refusal cache keyed by want, tgen, area
  and k) and the insert into an automatic or rule container (the rule applied at once). The five new keys join
  FULL's mid-drag refusal and undo lists; `gy__umenu_run` / `gy__dmenu_run` stay right after `gy__tile_keys`.
- **T1's gates:** `gy__drop_place` links a side drop on a leaf of an automatic container before / after it in
  the child order (1/(m+1)); `gy__drop_sim` lays the tried tree out with T2's layout (so the preview is exact) and
  refuses a drop that changes the rect of any tile in a pinned place, before or after (matched by tile);
  `gy__may_swap_q` (so `gy__swap_gate_q` and the swap keys) refuses a swap that moves a MOVE, SIZE or TABS tile
  into or out of an automatic container.
- The demo's **Auto layouts** page (T1's page table; `demo.exe --shot out.png 1540 950 +t2`), and
  `build\demo_full.exe` (`-DGUICY_TILING_FULL`; demo.c keeps its own define behind `#ifndef`).
- README: a Layout types bullet; the header comment above `gy_tile_keys_save` names the new keys.

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| d08542f (wave-b/t1, before), default build | 193,595 | 16,598 | **210.2** | 406,920 |
| wave-b/t2, default build | 197,819 | 17,072 | **214.9** | 410,024 |
| d08542f, GUICY_TILING_FULL | 216,139 | 18,332 | **234.5** | 1,083,528 |
| wave-b/t2, GUICY_TILING_FULL | 236,315 | 19,856 | **256.2** | 1,087,000 |

+4.7 kB default and +21.7 kB full against the spec's about 1.75 and 6.5 (report only, no cap). The default
build carries the every-build part: the gate with its snapshot (`gy__may_arrange`, `gy__pin_*`), the cycle and
mask, the line letters and options, the key-line rules, `gy__act_free` / `gy__hides_now` / the walks over
automatic hiders. The full build adds the five pure functions, pinned carving and `gy__tspan`, the fallback strip,
make-master, the master gaps, count rules and the insert. `sizeof(gy__tnode)` 148 -> 156 bytes (+6, plus two named
spare bytes), `sizeof gy__c` 1,053,672 bytes in gytest_full (t2_bench's log). The default key line is 577 bytes in
the full build (t2_keys_line logs it).
The default key line is 365 bytes in the default build.

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 161 (155 + 6), 0 failed | 218 (192 + 26), 0 failed |
| `--old-theme` | 161, 0 failed | 218, 0 failed |
| `--speed-off` | 161, 0 failed | 218, 0 failed |
| `--no-more` | 140, 0 failed, fix_tile_many SKIP | 197, 0 failed, fix_tile_many SKIP |
| `--windowed` | 13, 0 failed, 195 s | 15 (+ `w_t2_idle`), 0 failed, 246 s |
| `--long` | | 218, 0 failed, 1,616 s |

(The final matrix, on the last commit with a clean tree, is in `work\t2\matrix.txt`; after the key review
below the counts are 2 more in every off-screen run and 1 more under `--windowed`, in `work\t2\keyfix_matrix.txt`.) `--windowed` stays under
270 s, so it is not split. New rows, both builds: t2_mask, t2_line, t2_keys_owned, t2_keys_line, t2_old; default
only: t2_cycle_default; full only: t2_pure, t2_master, t2_grid, t2_spiral, t2_centred, t2_monocle, t2_one,
t2_cycle, t2_master_keys, t2_master_drag, t2_flip, t2_locked, t2_locked_fuzz, t2_fallback, t2_count_rules,
t2_insert, t2_monocle_step, t2_scale, t2_dirty, t2_bench, t2_move_mode; windowed w_t2_idle (full).

**Goldens (new lines only; every older line of both files is unchanged, the diff adds 9 lines to each).** All
eighteen pictures were looked at, in their own theme, before the lines were kept (a contact sheet per theme):
- t2_master (looked at): A as the master on the left (55 %), B..F stacked on the right, equal heights.
- t2_grid (looked at): 3 + 3 cells, no hole. t2_spiral (looked at): A left, B top right, C right, D bottom,
  E and F in the last corner.
- t2_centred (looked at): A in the middle, B / D / F on the right, C / E on the left.
- t2_monocle (looked at): only A, the whole area, "1/6" at the title's right end. t2_one (looked at): one tile,
  the whole area.
- t2_cycle (looked at): the GRID of four after the cycle. t2_locked (looked at): Side (padlock) 200 px on the
  left, A the master, B..D stacked.
- t2_fallback (looked at): at 320 x 220 the strip A..F over the free part with C picked, C's own title and text.
- Old theme (all nine looked at): the same layouts in the 11-23 colours (the old focus outline), nothing else.

**Changed existing rows (no golden moved):** `t_tile_clash` saves the key line into 1024 bytes and checks the
save; `t1_keys_move` and `t1f_divider_menu` likewise (k[512] -> 1024: the full line is 577 bytes);
`g2_api`'s out-of-range probe is `GY__ARR_TOP + 1` (4 in gytest, 9 in gytest_full); `speed_carry_fields`'
sums grow by the node's 8 bytes and the carry's `lay_mask` / `ncrules`, with two more field checks. Run in both
executables, unchanged: `g2_api`'s MOVE row (0 and "Locked: <name>"), `g2_tabbed_locks` (f), `g2_keys_nary`'s
flip, `t1_rest_neutral` (t_scene at rest: the pre-T1 instance list), all inside `t2_old`.

**Proofs.** t2_pure: five hand tables (MASTER m 3, GRID m 5, SPIRAL m 4, CENTRED m 5, MONOCLE m 3) and 13,200
cases (m 0..8, 16, 64 x mirror x nmaster 0..3 x mpm 100/550/900 x 5 areas x s 4, 9): inside, no overlap, pure,
mirror = transpose. The layout rows: 2..6 tiles get the pure rects exactly. t2_locked: Side's rect at 9 sizes x
scales in every arrangement the cycle reaches (5, 6, 7, 8, 4), the zoomed 700 x 400 x 2 too; Pad first allowed,
second "Locked: Pad"; make-master past Side keeps its path, rect and the shares; Fix "Locked: Fix" by place.
t2_locked_fuzz (10,000 events `--long`, 1,000 quick, 4 seeds): gy__tn_check 0, the focus net 0, Side at
`200 x scale x giveway` on the left, its path kept, the gate's restored copy equals a fresh layout, the line round
trips. t2_count_rules: a refused rule runs the gate once per resize and lock change, never on 100 mouse moves.
Speed's audits walk two T2 scenes (MASTER with a pinned Side; the GRID fallback) with the layout key every 50 moves
and title presses: 0 mismatches quick and `--long`; moves skipped 96-97 %.

**Timing (t2_bench, one forced frame of 64 tiles, offscreen 1540 x 950, AVX2):** H 68 us, MASTER 30 us, MONOCLE
15 us, GRID in the fallback 31 us: no cost over H, so the per-layout pinned bit (2.7) was not built. The 60-frame
resize sequence (4 px a frame): 1,211 us a frame with no rules, 1,500 us with 8 refused rule sets (472 gate runs,
about 8 a frame as 2.5 predicts): +0.3 ms a resize frame.

### Deviations from the spec

- No raw `passes` write: G2's `gy__tile_ensure` already asks `gy__ask(1)` for an insert after the chrome.
- The node gains 8 bytes: the six fields and `tspare[2]`, so `speed_carry_fields` sees no hole.
- The fit test compares `gy__tiles_fit_calc` of the after tree with the before tree (not with the live fitz):
  equal by construction when the zoom has settled, and a pending zoom never decides a refusal.
- The swap rule sits in `gy__may_swap_q` (the swap keys and T1's Ctrl swap): a MOVE, SIZE or TABS tile never
  swaps into or out of an automatic container, without the "unless both rects stay" exception of the review.
- The loader's re-place in an automatic container gives the tile back its share (while the loader takes locked
  tiles out, an automatic parent spreads their share over all children), so a saved line reloads byte-equal. A
  pinned tile that is not last is placed last once, and a container of one free tile and one pinned tile becomes
  G2's H split (the insert meets a lone leaf); both are stable from then on, and t2_locked_fuzz checks that.
- After the loader's re-place, a focus on a monocle child it hid moves to the shown one (else check 16).
- t2_fallback's "cycle into a fallback" runs at 480 x 500 (at 800 x 500 a GRID of 6 fits); t2_master_drag at
  1920 x 1200 (at 1540 x 950 mpm 900 falls back and the gap goes away); t2_locked (f) at 900 x 500 x 1.5 is
  zoomed, where H to MASTER changes the need and the gate refuses it (2.4's own rule), and Pad / Fix keep their H
  rects; the row compares after an even number of frames (L1's zoom there swings 80 / 85 % a frame, see below).
- t2_count_rules does not compare E's picture with `t2_flat(5, G)`; it checks the asked pass and the arrangement.
  t2_fallback does not type into a text field (the scene has none); it checks focus and shown. t2_dirty compares
  the cycle with dirty tiles on and off. t1_keys_move is not extended: t2_move_mode covers Alt+Enter in the mode.
  g2_lock_fuzz gets no T2 events (t2_locked_fuzz is its T2 twin). Under `--no-more` t2_monocle_step focuses C
  instead of picking it in the tile list.
- The fallback needs two free children. The list of a monocle or fallback (Alt+Shift+T) lists its free children
  only. A master-gap drag is one undo step through FULL's divider drag (`udiv`). `gy_tile_master` on an H/V/T/S
  container stores the values (refused only by the layout lock).
- Check 23 also catches `fb` on a container that is not automatic. Check numbers: 22 and 23 (free on main and
  T1, outside T4 18-21, T5 30-38, T3 40-49).
- `build\demo_full.exe` equals `demo.exe` (demo.c sets GUICY_TILING_FULL itself, now behind `#ifndef`).
- Section 8 (where the five live) is undecided: the spec's default, option A (GUICY_TILING_FULL only), is built.

### Key review (2026-11-30)

Master Control found that T2's `layout` default, Alt+Space, is Windows' own key for a window's menu (Move, Size,
Minimize, Close), and that GUICy's window procedure took every WM_SYSKEYDOWN but Alt+F4 and every WM_SYSCHAR, so
Alt+Space never opened that menu in a GUICy window. Both are fixed; the tests came first and failed on 7eb4c5c
(`work\t2\keyfix_before.txt`).

- **New keys:** `layout` = Alt+Shift+Period (the > key), `layout_back` = Alt+Shift+Comma (the < key), in
  `gy__tkey_def`. One chord each, a forward / back pair on two keys side by side on every keyboard layout, beside
  the full build's Alt+Period / Alt+Comma (`master_more` / `master_less`), which differ by Shift. Not letters, so
  W2 3.4a's move of plain Alt+letter keys to Alt+Shift+letter can reach neither. Typed text gets no `>` or `<`:
  the WM_SYSCHAR of an Alt chord is still taken.
- **The window procedure (`gy__handle`):** WM_SYSKEYDOWN VK_SPACE is not taken (as Alt+F4 already was), so it
  goes to DefWindowProc; WM_SYSCHAR ' ' is not taken, so DefWindowProc sends WM_SYSCOMMAND SC_KEYMENU and the
  window menu opens. WM_ENTERMENULOOP / WM_EXITMENULOOP clear the held keys (the menu's loop eats Alt's key up;
  without this Alt stayed held after the menu: `w_sysmenu_alt_space` failed with "mods 4"). Everything else is as
  before: bare Alt and F10 are GUICy keys (fed to `gy_input_key`, F10 readable with `gy_key_pressed`) and never
  enter Windows' menu mode (no WM_SYSKEYUP reaches DefWindowProc, so no SC_KEYMENU); Alt+letter tile keys work
  and do not beep (their WM_SYSCHAR is still taken, and that is the beep's path). An app with `gy_attach` gets 0
  from `gy_event` for these two messages and passes them to its own DefWindowProc.
- **Tests (both builds):** `t2_keys_reserved` (every default in `gy__tkey_def` and the seven zoom keys against 14
  reserved chords and the Win / Apps keys), `t2_cycle_key` (Alt+Space and Alt+Shift+Space leave the layout;
  Alt+Shift+Period gives V, Alt+Shift+Comma H), `w_sysmenu_alt_space` (windowed, on gytest's own desktop, the
  window procedure wrapped: a posted Alt+Space gives SC_KEYMENU, the menu loop and WM_INITMENUPOPUP of the window
  menu; two posted Esc presses close it, as in any program, and the 1 s safety timer never fires; no key is held
  after, the layout line is unchanged; then bare Alt, F10, Alt+T and the layout key through the messages give no
  SC_KEYMENU and no menu loop, and the layout key gives V). The older T2 rows, speed's walk (Alt, Shift, Period)
  and the demo's text use the new keys. No picture changed, so no golden line moved.

**The reserved-key check.** Reserved: Alt+F4, Alt+Tab, Alt+Shift+Tab, Alt+Esc, Alt+Shift+Esc, Alt+Space,
Alt+Shift+Space (DefWindowProc opens the window menu for WM_SYSCHAR ' ' with Shift too), Ctrl+Esc,
Ctrl+Shift+Esc, F10, Shift+F10, PrintScreen, Alt+PrintScreen, Ctrl+Alt+Del, Win+anything (and the Apps key);
Alt+Enter is noted, not reserved.

| key | action | from | status |
|---|---|---|---|
| Alt+Left / Right / Up / Down | focus_* | main | ok (Alt+Left is a browser's Back: an app key) |
| Alt+Shift+arrows | swap_* | main | ok |
| Alt+Plus / Alt+Minus | grow / shrink | main | ok (Alt+Minus opens a child window's menu only in MDI programs) |
| Alt+F, Alt+Z, Alt+W, Alt+T | flip, zoom, close, next_tab | main | ok (menu mnemonics need a menu bar; W2 moves them) |
| Alt+Shift+Backspace | reset | main | ok |
| Alt+Shift+T | tab_menu | main | ok |
| Alt+Shift+M | move | T1 | ok |
| Alt+Space -> **Alt+Shift+Period** | layout | T2 | moved: Alt+Space is the window menu |
| Alt+Shift+Space -> **Alt+Shift+Comma** | layout_back | T2 | moved: the window menu too |
| Alt+L, Alt+Backspace | lock, undo | full | ok |
| Alt+Shift+E | equal | T1 full | ok |
| Alt+Ctrl+arrows | presel_* | T1 full | ok for Windows (some Intel graphics drivers rotated the screen on them; noted, not moved) |
| Alt+Enter | master | T2 full | ok, noted: a common app full-screen key (and the console's), not Windows' for a GUI window; `gy_keys_owned` gives it to the app |
| Alt+Period / Alt+Comma | master_more / master_less | T2 full | ok |
| Alt+F3 | window_focus | W5 core (wt-mw5, read only) | ok |
| Ctrl+Plus, Ctrl+numpad +, Ctrl+Minus, Ctrl+numpad -, Ctrl+0, Ctrl+numpad 0, Ctrl+wheel | zoom | main | ok |

Alt+Shift alone is Windows' default input-language switch; like main's Alt+Shift+arrows and T1's Alt+Shift+M, a
chord with a third key does not switch. Clashes: the new keys equal no other default (main, T1, T2, full), none of
W5 core's (Alt+F3), and W1 adds no keys; w3's keys are Ctrl keys (Ctrl+Z, Ctrl+Y, Ctrl+Shift+Z, Ctrl+A,
Ctrl+Tab), none with Alt. `t_tile_clash` and `t2_keys_reserved` pass in both builds.

### Open follow-ups

- Size: +4.7 kB default and +21.7 kB full against about 1.75 and 6.5.
- The resize sequence with 8 refused rule sets costs +0.3 ms a frame (472 gate runs over 60 frames). 2.5's
  proposal stands: drop w and h from the cache key for sets whose free part is far from its minimum (not built).
- L1 (pre-T2): with Pad (MOVE), Fix (SIZE 200), A, B at 900 x 500 x 1.5 the window zoom swings between 80 and
  85 % every frame (the pad rounds differently at the two zooms, so each zoom asks for the other).
- A swap that keeps both pinned rects is still refused (see deviations).
- The fallback strip's tabs have no keyboard step of their own beyond Alt+T and the tile list.
