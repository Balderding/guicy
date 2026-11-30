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
  clicks the » now and then would. (Both done on wave-a/w3: the windowed run is two relaunched halves, and the quick
  walks click the », see the w3 section.)

## w3: every button, slider and edit box (plans/w3.md rev. 5 + the wave A review, wave A, 2026-11-30)

### What was built (branch wave-a/w3)

- **Buttons**: `gy_switch`, `gy_check3` (OFF / ON / MIXED, only the app sets MIXED), `gy_radio`,
  `gy_radios` (one Tab stop, the arrow keys move the choice and the focus, wrapping),
  `gy_button_toggle`, `gy_button_icon` (the public `GY_ICON_*`, three new icons UP, LEFT, SEARCH; the
  label before `##` is the tooltip), `gy_button_image`, `gy_button_split` (its own list on the combo's
  popup layout: the navy row follows the mouse and Up / Down, Enter picks, Esc closes, Down opens;
  the list keys are taken before the main part's `gy__kfocus`), `gy_button_repeat` (Windows' keyboard
  delay and rate through `gy__os.spi`, 10 fires a frame at most, paused off the button), `gy_link`.
- **Sliders**: `gy_slider_ex` (step, `GY_SLIDER_TICKS`, a checked fmt, `GY_SLIDER_LOG` with its own
  log2 / 2^x, `GY_SLIDER_NOVALUE`; PgUp / PgDn / Home / End; `gy_slider` / `gy_slider_i` keep
  today's keys through the internal V1 gate), `gy_vslider`, `gy_range` / `gy_range_i` (two Tab stops,
  never crossing), `gy_knob` (270-degree arc of LINE instances from a constant table, drag 8 em = the
  range, Shift a tenth, double-click = def), `gy_spin` / `gy_spin_i` (typed text in the two
  `numtype` slots, arrows that repeat and step the typed text while the field has the keys, Up / Down /
  PgUp / PgDn), `gy_field_float` / `gy_field_int`.
- **Fields**: `gy_edit` became `gy_field(.., 0, NULL) & 3` over `gy__field_core` (flags 0: today's
  statements, today's pixels): `GY_FIELD_PASSWORD` (dots, no copy, no undo copy, whole-text word
  keys, IME off), `NUMBER`, `INTEGER`, `SEARCH` (magnifier, clear button, Esc empties then lets go),
  `READONLY` (final), `MENU` (the built-in edit menu, its own owner salt, wins the right-click), the
  grey hint, `GY_EDIT_DONE`, the I-beam. The single-line undo ring belongs to the box that last pushed
  (the old shared-ring bug fixed) and has redo (Ctrl+Y, Ctrl+Shift+Z); no step ever stores or
  restores a text cut to 255 bytes. `gy_unfocus` asks `gy__ask(1)`.
- **The text box** (`gy_textbox`, `gy_textdoc`, `gy_textdoc_set`): line starts cached per box (slots
  that grow, never evicted while drawn), the incremental wrap (from the line before an edit until the
  starts meet again), x checkpoints of long no-WRAP lines (an edit moves the later ones by one constant
  after the first tab), undo records (coalesced typing and Backspace runs, 4 MB a box), the mouse
  (click, drag with auto-scroll, double / triple click, Shift+click, right-click), the keys of 3.3,
  `GY_TEXT_TABS` (with the Tab walk taking Ctrl+Tab / Shift+Tab), scroll bars, the IME composition at
  the caret, its own edit menu, read-only.
- **The IME and the clipboard**: `imm_assoc` turns the IME off while a password or read-only box has
  the keys (`focus_kind`); `gy__ime` and `WM_IME_CHAR` swallow everything for them; every clipboard call
  goes through five `gy__os` entries (so no test touches the real clipboard); copies write `\r\n`
  (`gy__w16_crlf`), pastes turn `\r\n` / `\r` back into `\n` and are not cut at 1,023 bytes; the
  off-screen clipboard keeps the last copy whole (`clip_big`).
- The demo's Inputs page (`demo.exe --shot out.png 1540 950 +w3`), a W3 section in gystress (200 W3
  widgets and a 1 MB text box).

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| 9b45b4d (before), default build | 182,747 | 15,916 | **198.7** | 336,024 |
| wave-a/w3, default build | 238,756 | 18,868 | **257.6** | 338,264 |
| 9b45b4d, GUICY_TILING_FULL | 198,571 | 16,958 | **215.5** | 979,672 |
| wave-a/w3, GUICY_TILING_FULL | 254,628 | 19,908 | **274.5** | 981,928 |

+58.9 kB default and +59.0 kB full against the spec's 27.2 (report only, no cap). A first build
was +88.7 kB; the new widgets' entry points and the text box's cold paths are `GY__SMALL` now, as P1's
entry points are. What is left, by function: the text box 13.1 kB (+ its wrap, apply, replace,
checkpoints and undo about 9 kB), the field core 8.4 kB (it was inlined into `gy_edit` and
`gy__number_core` before; it is one shared function now, used by every field), the split button 4.0,
the range 2.8, the number fields 2.2, the vertical slider 1.9, the knob 1.9, `gy__ctx_open` 1.8
(was inlined into `gy_context_begin`), the buttons about 1 kB each. BSS +2.2 kB: the redo ring and
the two `numtype` slots. The text box caches are heap blocks (none until a text box is drawn).

Frame time of the typical screen (gystress section 1, 1540x950, AVX2, median of 3 alternating rounds
of the same binary pair, 9b45b4d against wave-a/w3): unchanged 0.011 / 0.011 ms, hover 0.045 /
0.044, full redraw 0.495 / 0.498, typing 0.024 / 0.024, a slider drag 0.047 / 0.046. The per-frame
additions of 3.8 (two compares and two stores with no W3 widget on screen) do not show.

gystress W3 section (1920x1080, AVX2): the first frame with the 1 MB text wrapped whole 12 ms;
unchanged 0.14 ms; hover on a switch 0.24 ms (1 tile); typing in the 1 MB box 0.29 ms (1 tile); the
wheel over it 1.35 ms; a full redraw 2.5 ms.

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 174 (131 + 43), 0 failed | 204 (161 + 43), 0 failed |
| `--old-theme` | 174, 0 failed | 204, 0 failed |
| `--speed-off` | 174, 0 failed | 204, 0 failed |
| `--no-more` | 153, 0 failed, fix_tile_many SKIP | 183, 0 failed, fix_tile_many SKIP |
| `--windowed` | 16 (12 + 4) in two halves, 0 failed | 17 (13 + 4) in two halves, 0 failed |
| `--long` | | 204, 0 failed |

New rows (offscreen): w3_old_same, w3_widgets, w3_widgets_150, w3_widgets_200, w3_scale, w3_switch,
w3_check3, w3_radio, w3_buttons, w3_split, w3_split_open, w3_repeat, w3_slider_ex, w3_vslider,
w3_range, w3_knob, w3_knob_0 / _50 / _100, w3_spin, w3_password, w3_filters, w3_search,
w3_readonly, w3_field_value, w3_done, w3_undo_per_box, w3_menu, w3_text_keys, w3_text_mouse,
w3_text_clip, w3_text_wrap, w3_wrap_fuzz, w3_text_undo, w3_text_big, w3_text_many, w3_text_ime,
w3_caret_tiles, w3_exact, w3_focus_walk, w3_idle, w3_contrast (42); p1_dock_order (Master Control);
windowed w_w3_ime, w_w3_password_ime, w_w3_clipboard, w_w3_repeat_idle. Goldens with old-theme lines:
w3_widgets (and _150, _200), w3_split_open, w3_knob_0 / _50 / _100. Every older line of `hashes.txt`
and `hashes-old-theme.txt` is unchanged (the diff adds 7 lines to each): `gy_edit`, `gy_slider`,
`gy_check` and the number box draw as before, and w3_old_same compares the instance arrays of the
old calls and the new calls with no flags byte for byte.

Proofs worth naming: w3_wrap_fuzz (5,000 edits on a WRAP box and 5,000 on a no-WRAP box with lines
of 3-40 KB and tabs; after each the incremental line starts, widths and `wmax` equal a full wrap, and
every checkpoint's x, column and first tab equal a walk from its line's start, gaps CK/2..2CK);
w3_text_big (100 KB against 10 MB, many lines and one line: equal instances, glyphs and bytes walked
every frame, the walk under 3 x 4,096 + the visible bytes; a typed tab in the 10 MB line keeps the
width exact through the tab-shift rule; full wraps 1-2 ms and about 56 ms with the test font);
w3_exact (239 frames through every widget equal with dirty tiles on and off); w3_undo_per_box (the
exact Ctrl+Z / Ctrl+Y sequence, redo depth 8, no 255-byte cut ever stored or shown).

**Speed's audits**: a W3 scene (every new widget) joins `speed_move_audit` and `speed_settle_audit`.
Master Control's item: the quick walks now click a scene's openers every 15 moves (fixed seeds): the
p1 row's », the W3 split button's arrow, and right-clicks on the W3 menu field and text box. In the
quick walks a popup or menu was open after 220 (p1_row) and 240 (w3) steps; 0 mismatches quick and
`--long`. `speed_raw_reads` passes with W3's code (every mouse test through `gy__at`, every number
through `gy__mxr` / `gy__myr`, every frame request through `gy__ask`, the cursor through `gy__cursor`).

**--windowed**: Master Control's item: the run is two relaunched halves (`--half1`, `--half2`), each
with its own 300 s, and the parent prints both counts and returns their sum. With the 4 W3 rows (w_w3_repeat_idle holds 1 s and rests 10 s per kernel) the run takes about 235 s
default and 265 s full in all, about half of it in each half, so each half is far under its 300 s.
The exact counts and times of the final run are in work/w3/matrix.txt.

**p1's give-way order** (Master Control's item): p1_dock_too_small checks two sample widths
(90 % of the need: scale under 1 and no give-way; 60 %: scale 0.75 and give-way); l1_too_small does
the same for a locked tile. Neither swept the whole way down, so p1_dock_order does: from 40 px above
the need down to 40 % of it in 7 px steps, with a locked root dock and a locked tile, at every width
the locked sizes give way only once the scale is at 75 %, are exact in DIPs before that, and give way
in the same proportion after it.

### How the clipboard and IME tests stay off the user's desktop

- Every clipboard call GUICy makes goes through `gy__os.clip_open / close / empty / get / set`. The
  offscreen tests have no window, so GUICy's own buffers are used and no clipboard function runs.
  w_w3_clipboard stubs all five entries (each logs its call; the stubbed set keeps the HGLOBAL, which
  the test frees): the real clipboard is never opened.
- The IME tests run in gytest's own desktop (`--windowed`) with imm32 stood in for (`imm_get`,
  `imm_str`, `imm_comp_win`, `imm_cand_win`, `imm_assoc` stubs); messages go to GUICy's own window by
  `PostMessage` / `SendMessage` or through `gy_event`.

### Deviations from the spec

- `gy__ctx_open(owner, hit, n, may_open)` takes the first frame's row count too (the edit menu has 7
  rows; `gy_context_begin` passes today's 6), so the menu is never one frame too short.
- `gy__edit_menu`'s `ro` is a bit set: 1 read-only, 2 password (a password greys Cut and Copy). It
  keeps the box as the last widget (`gy__c.last`, `last_id` are put back after its rows), so
  `gy_hovered`, `gy_tip` and `gy_context_begin` after a field see the field while its menu is open
  (found by w3_readonly: the rows' `gy__next` had moved it).
- `gy__tx`: no `hold_bar`; added `scroll_t` (the auto-scroll's last step) and `sx_px`, `sy_px`,
  `sx_f`, `sy_f`: the scroll in px as last written, used while the doc still holds the DIPs GUICy wrote.
  A float DIP can't hold a px offset of a 10 MB line (8 px steps above 2^26), so a scroll written as
  DIPs and read back moved the view (w3_text_big).
- No `gy__clip_len` (the length of `gy__clip_get`'s block serves); the context has `clip_big_cap`
  beside `clip_big_n`, and in test builds `kev_last` / `nkev_last` (the last frame's key events, which
  `gy__test_key_used` reads after the frame).
- `gy__log2f` / `gy__exp2f`: the exponent bits plus an atanh series (log2) and a degree-7 Taylor
  series (2^x) instead of a degree-5 minimax; `gy__slider_v` snaps t within 1e-4 of an end to the end,
  so twenty 1/20 steps land on hi exactly.
- A repeat button and the text box's auto-scroll take back their own wake when let go (only when no
  one else asked for that very moment), so `next_wake_ms` is 0 after a repeat's release. After a drag
  in the text box the box still has the keys, so the caret's blink wakes: w3_text_mouse checks that
  the 50 ms auto-scroll wake is gone, not `next_wake_ms == 0`.
- Look: the search field's clear button is a row-high square at the right, kept free also while empty
  (the text does not move); the hint shows while the field is empty, focused or not; a read-only field
  is drawn on `panel` as the read-only text box; the knob's pointer is a short mark across the arc and
  its value sits in the middle; the spinner's arrows share one box; the vertical slider and the knob
  centre in their cell; slider ticks sit under the track, reaching into the row gap.
- `gy_textbox` takes a cell (`gy__next`) and grows its row to h, so it can sit in columns; with
  h <= 0 it takes the rest of the area below.
- The text box's End on a soft-wrapped line stops before the line's last character (there is no
  caret affinity: the end of a wrapped line is the next line's start); on the last line it is the
  text's end. A triple-click selects the logical line with its new line.
- `gy_range`: a press on the track takes the knob's keyboard focus quietly (as a click does); the wheel
  moves the knob nearer the mouse.
- Tests: w3_scale allows 2 DIPs for the vertical slider's and the knob's heights (each is a sum of 3-5
  rounded sizes), 1 DIP for every other widget; w3_text_big's single line has a tab every 1,024 bytes
  (a period that divides 4,096, so the checkpoints sit at the same offsets from both ends), uses the
  test font, sets the app's scroll to a multiple of 16 px (a float holds it exactly) and does not
  compare dirty tiles (the sideways thumb sits at another place in a 100 KB and a 10 MB line);
  w3_contrast takes 3 : 1 for the old (11-23) theme's white on teal, which is 3.62 : 1 in its own
  chosen `gy_select` too; w3_exact walks the W3 scene (every widget hovered, pressed, typed into, the
  split list, the edit menu, a text box drag, the wheel, two blinks) rather than every small scene of
  the file; w_w3_repeat_idle stubs the keyboard delay and rate (delay 0, speed 31) so the count is
  fixed, and rests 10 s; w3_modal is not built (t4w5 is not in).
- Master Control's first two items went into one commit (c75ecd8): the audit openers and the
  windowed halves both change the test driver; the third is its own (0719d1d).

### Section 8 (user decisions)

None of the three is decided; the spec's defaults are built: Tab walks the focus in the text box
unless the app asks for `GY_TEXT_TABS`; the edit menu is off in one-line fields unless
`GY_FIELD_MENU`, on in the text box (`GY_TEXT_NOMENU` turns it off); no "show password" eye.

### Open follow-ups

- Size: +58.9 kB against the spec's 27.2. The field core was inlined into `gy_edit` and
  `gy__number_core` before; a `GY__SMALL` text box key handler split out of `gy_textbox`, and the
  split button's list loop shared with the combo's, would cut more.
- w3_modal once t4w5 is in (the spec's row: under a modal no W3 widget acts, a held repeat stops).
- The spec's "w3_scene checks no state slot is reused within a frame" is not a row of its own (the W3
  scene uses about 60 of the 1,024 slots).
- p1's open gystress benches (p1.md section 3), still open and not built here: the plain scene against
  435a933 with the 2 % line, the items row scene, the 130-row scene, and the compare.md re-run.

## w5core: layer bands, blocks with owners, inner windows, modals (plans/w5core.md, wave B lane C, 2026-11-30)

### What was built (branch wave-b/w5core, cut from main d36df19)

- **Layers in fixed bands**: `GY__LAY_WIN` 0, windows on `GY__LAY_BAND(z)` = 1..32, `GY__LAY_AUTO` 33 (reserved for
  T4), modals on `GY__LAY_MODAL` 34..37, popups `GY__LAY_POP` 38, tips `GY__LAY_TIP` 39, `GY__LAYERS` 40 (the
  enum keeps that name). `GUICY_NO_OVERLAY` keeps 0 / 1 / 2 and the 8-entry block list. The grep
  `layer *[=!<>]=* *[0-9]` finds nothing in guicy.h or tests/*.inc (P1's four layer tests are written with
  the names).
- **Blocks with owners**: `block_own_prev/_cur` (both builds), `gy__block_own`, `GY__BLOCKS` = 40 (8 with
  NO_OVERLAY). `gy__unblocked` / `gy__hit_ok` / `gy__mouse_in` (all `GY__HOT`; the fast branch is main's tests
  in main's order) and the cold `gy__hit_slow` (the modal gate, the owners' layers), taken only while
  `nblk_ovl_prev | kgate`. `gy__upop` and `gy_end`'s click-outside count popups only; the tile chrome's press
  focus and the tab-drop target go through `gy__hit_ok`; the wheel walk stops at a window's or a popup's lay.
- **The key gate**: `gy__take_key_raw` (gy_begin's Tab, the zoom keys, the window keys) and `gy__take_key` /
  `gy_key_pressed` behind `GY__KGATE`.
- **Inner windows**: `gy_window_begin` / `_end` / `gy_window_raise`, `GY_WIN_AUTO_H`; the record `gy__ovl`
  (164 B), 32 band slots + 4 modal slots, ranks that change only in `gy_begin` and at the end of `gy_end`
  (the raise queue, holes, pending slots), the title drag (4-DIP threshold), grips (`GY__S.split`), the clamp
  (3 rows kept inside, never written to the DIP rect), the lock gate `gy__ovl_may` with `gy__refuse_txt`
  ("Locked: Find" for "Find##2"), key requests (`kq`, `kd*`) applied by the next begin with that begin's flags.
- **Modals**: `gy_modal_open` / `_begin` / `_end` / `_close`, 4 deep, the gate from the open on, the scrim
  (GRAYTEXT at 50 % in high contrast), the first widget focused, Tab inside, Esc and Enter (the accent
  button), the field / number box / text box rules, closing at any depth with the focus records, every popup
  and drag ended at the open.
- **Keys**: `window_focus` (Alt+F3; `GY_KEY_F2..F12` and "F1".."F12" in key lines); with a window focused the
  move / size / close keys act on it, `focus_*` give the focus back, zoom / flip / next_tab / tab_menu are eaten.
- **Capture and focus loss**: `WM_CAPTURECHANGED` with T1's `own_release` flag (and T1's button-up order),
  `WM_KILLFOCUS` split from `WM_SETFOCUS`; both end a window drag where it began.
- **The demo's Windows page** (`demo.exe --shot out.png 1540 950 +w5`): Find (movable, closable), Note
  (MOVE + CLOSE locked, padlock), "Delete the picture..." opens a dialog; hint lines read from the bindings.
- gystress `w5`: the typical screen with 0 overlays, 4 windows and an open modal. `build.cmd nooverlay`.

### Size (`guicy.o`, clang -O2, text + data, 1,000-byte kB)

| | text | data | kB | bss |
|---|---|---|---|---|
| main d6b879a, default | 238,756 | 18,868 | **257.6** | 338,264 |
| wave-b/w5core, default | 267,316 | 20,242 | **287.6** | 346,184 |
| main d6b879a, GUICY_TILING_FULL | 254,628 | 19,908 | **274.5** | 981,928 |
| wave-b/w5core, GUICY_TILING_FULL | 282,836 | 21,426 | **304.3** | 989,832 |
| wave-b/w5core, GUICY_NO_OVERLAY | 240,532 | 19,070 | **259.6** | 338,296 |
| wave-b/w5core, NO_OVERLAY + FULL | 256,196 | 20,112 | **276.3** | 981,960 |

+30.0 kB default and +29.8 kB full against the spec's 8.0 (8-19 honest range); report only, no cap. The
NO_OVERLAY build is +2.0 kB over main: the parts that are in both builds (owners, `gy__refuse_txt`, the
F-key names, T1's capture case, the text box and field branches). `sizeof gy__ovl` 164; `sizeof gy__c`
335,504 -> 343,384 default (+7.9 kB), 979,160 -> 987,032 full; `sizeof gy__carry` 384 -> 984 default,
472 -> 1,072 full (the 40 block rects and owners, the overlay hash, 12 ints).

### Tests

| run | gytest (default) | gytest_full |
|---|---|---|
| normal | 194 (174 + 20), 0 failed | 224 (204 + 20), 0 failed |
| `--old-theme` | 194, 0 failed | 224, 0 failed |
| `--speed-off` | 194, 0 failed | 224, 0 failed |
| `--no-more` | 173, 0 failed, fix_tile_many SKIP | 203, 0 failed, fix_tile_many SKIP |
| `--windowed` | 18 (two halves), 0 failed | 19 (two halves), 0 failed |
| `--long` | | 224, 0 failed |
| gytest_noovl (GUICY_NO_OVERLAY) | 174, 0 failed | |

The final matrix with times and the hash is in work/w5/matrix.txt.

New rows: w3_modal, w5_layers_neutral, w5_window_basic, w5_window_locks, w5_window_z, w5_rank_frame,
w5_cover_hit, w5_keys, w5_modal, w5_modal_midframe, w5_modal_nested, w5_modal_cancels, w5_hc, w5_dirty,
w5_scale, w5_125, w5_200, w5_clamp, w5_speed, w5_lock_fuzz; windowed w_w5_idle, w_w5_capture. Goldens
(default and old-theme lines, looked at first): w5_window_basic, w5_modal, w5_hc, w5_125, w5_200. Every older
line of hashes.txt and hashes-old-theme.txt is unchanged (the diff adds 5 lines to each): popups and tips on
layers 38 and 39 draw the same pixels, and `w5_layers_neutral` checks every popup kind's layer.

Proofs worth naming: w5_rank_frame (instances already drawn never change layer mid-frame; a free then a
create takes `ztop`; the 33rd window is pending, ranked 31 at `gy_end`); w5_cover_hit (no window: 0 slow hit
tests and 0 cover loops over a hover frame); w5_dirty (28 frames of moves, a raise, a modal open and close and
a freed window equal with dirty tiles on and off); w5_lock_fuzz (quick 1,000 / long 10,000 events, checks 20
and 21 after every frame, the MOVE + CLOSE locked window never moved or closed).

**Speed's audits**: three W5 scenes join `speed_move_audit` and `speed_settle_audit` (a shown window with
widgets, two windows dragged, an open modal over the tiles); their openers click Find's button, drag window
titles and a corner (the walk's `sd_open` got a drag), and open and close the modal, fixed seeds. Quick
walks: 0 mismatches; settle audit 373 / 381 / 375 settles skipped in the three scenes (the overlay hash zeroes
`seen`). `speed_raw_reads` and `speed_carry_fields` (new sum; `ovl[0].x` changes, `ovl[0].seen` alone does
not) pass.

### Timing (gystress, offscreen, AVX2, 1540x950, median of 300 frames, 3 alternating rounds)

| | main d6b879a | wave-b/w5core |
|---|---|---|
| hover, typical screen (0 overlays) | 0.045 / 0.046 / 0.061 | 0.045 / 0.047 / 0.047 |
| full redraw, typical screen | 0.500 / 0.509 / 0.496 | 0.497 / 0.507 / 0.518 |
| hover, 4 shown windows | | 0.061 / 0.061 / 0.064 |
| full redraw, 4 shown windows | | 0.785 / 0.799 / 0.792 |
| hover, an open modal (nothing under it turns hot) | | 0.012 / 0.016 / 0.012 |
| full redraw, an open modal (the scrim over everything) | | 0.943 / 0.939 / 0.948 |

The 0-overlay hover cost is main's within the run-to-run noise BENCH already records (0.044-0.046):
`gy__mouse_in` stays inlined and adds one `nblk_ovl_prev | kgate` test.

### Deviations from the spec

- Esc mid-drag and a lock added mid-drag write the press rect back into `*r` in the same begin (the drag code
  has `*r` there); only the out-of-frame paths (capture loss, focus loss, a modal opening after the
  window's begin) go through `kq & 2`.
- A MOVE-locked window sizes from its right and bottom edges only (its left and top grips would move its
  place); the lock fuzz checks x, y and `*open` of its MOVE + CLOSE window.
- `window_focus` acts while a field has the keys (a field leaves Alt keys alone) and lets the field go;
  otherwise a window whose first widget is an edit box would take the keys on Alt+F3 and the cycle could
  never go on. The other window keys still do nothing while a field has the keys.
- The window_focus cycle counts its steps (`ocycle`, one of the carry's 12 ints in place of a spare) so the
  raise of each step does not make it bounce between the top two windows.
- Content-sized cards (AUTO_H windows, modals) take no minimum height; the clamp's tile minimum is for
  user-sized heights.
- Window shadows are drawn on clip 0 (outside the card), as popup shadows are drawn outside the popup.
- `gy_window_begin` inside a popup with no modal is refused too (the error "gy_window_begin inside a popup").
- The pending-slot order is a context array `pend[]`; the gy__ovl record is the spec's.
- The goldens are named by their rows (w5_window_basic, w5_modal, w5_hc, w5_125, w5_200).
- Not built as written: w5_window_basic's "the app's begin before gy_begin's key read" (a frame's keys are
  read in its gy_begin, before any begin of that frame; there is no such order to test); w5_modal_cancels
  checks the moves after the open change nothing (values before the press can't be known for app values),
  and does not open G2's » list, P1's » menu or full's title menu (the open clears `popup_id`, `fold_row`,
  `umenu` in the code); w5_modal_midframe's queued key is a `gy_button_key` letter: the modal's edit, which
  takes the focus in that same frame, uses it, the background button does not; w5_scale checks the window
  and the modal's px rects, not every widget's.

### T1 join points left (whichever lands second writes the join)

- `case WM_CAPTURECHANGED` and `own_release` are T1's text with only the `gy__ovl_cancel()` in it: T1 adds
  `gy__drop_cancel()` beside it, and in `WM_KILLFOCUS`.
- `gy_modal_open` ends the title drag with `tdrag = -1` (+ full's `gy__ucancel()`): with T1 that becomes
  `gy__drop_cancel()`.
- The tab-drop target loop uses `gy__hit_ok(t->r)`; T1's zone tests (guide squares, middle box, strips) must
  be written with `gy__hit_ok` at the chrome's layer.
- `GY__TA_WINDOW_FOCUS` is after `GY__TA_TABMENU`: T1's `GY__TA_MOVE` (and T2's keys) go before it; the id
  kinds 0x6230-0x6232 go into T1's duplicate check.
- `gy__move_matters` has its own `odrag >= 0` line beside `tdrag >= 0`.

### Undecided (spec defaults built)

- Q17: `gy_layout_lock(1)` does not lock windows or modals (tiles only).

### Open follow-ups

- Size: +30 kB against 8. The window and modal begins and the drag are `GY__SMALL`; a shared begin helper and
  the card / title drawing folded with the tile title code would cut more.
- G1: its GPU path must size its layer handling by `GY__LAYERS` (40 now).
- The windowed run: both halves well under 270 s (matrix.txt).
