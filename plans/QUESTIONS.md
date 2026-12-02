# Questions for the user from the wave 0 specs

Each spec builds its stated default unless the user picks otherwise.

**Decided by Master Control at the user's word, 2026-11-29** (the user: "Give those questions to mcp and let him decide"). Every question takes its default except 6, 10 and 25, marked below.

## Faster input path (speed.md)

1. If the 9-round median puts GUICy under the Win32 controls app per mouse move, may README and compare.md say 'a mouse move costs less than native Win32 controls' (with the method linked)? Default: the numbers go into BENCH.md and compare.md only, and the README sentence stays out until you say yes.
   **Built unless you say otherwise:** numbers in BENCH.md and compare.md only; no README sentence.

## G1 hybrid GPU renderer (GUICY_GPU) (g1.md)

2. Visible check B: once G1 is built, may one GUICy window with GUICY_RENDER=gpu be shown on your screen (SW_SHOWNOACTIVATE, at a time you name)? It would check the mouse over the GPU child, no black frame at the mode switches, the real present cost, the latency wait on S_OK presents, the repaint after occlusion, and live drag-resize in mode P. If not, these stay 'not seen' in BENCH.md and go on the first-port checklist.
   **Built unless you say otherwise:** not shown; the checks stay 'not seen' and go on the first-port checklist.

## G2 containers + tab overflow (g2.md)

3. New tiles: keep today's rule, where a new tile halves the focused tile and every picture stays the same (the spec's choice), or switch to i3's rule, where it joins the row and the row shares the width equally, which moves some goldens?
   **Built unless you say otherwise:** today's rule (a new tile halves the focused one).

4. Tile labels over 63 bytes: refuse them, so every saved line maps back to the same tiles (the spec's choice), or keep placing them as today but leave them out of the saved line?
   **Built unless you say otherwise:** refuse labels over 63 bytes.

5. Stacked containers (i3 stacking, about 0.5 kB): keep them in the default build (the spec's choice), or move them under GUICY_TILING_FULL?
   **Built unless you say otherwise:** stacked containers in the default build.

## T1 drop zones (t1.md)

6. Dragging a title onto the edge of a tile will split that tile on that side, with a preview, instead of swapping the two tiles as it does today. Swapping stays on Alt+Shift+arrows. Is that fine, or should holding Ctrl on release keep today's swap (about +0.1 kB)?
   **Decided:** YES, holding Ctrl on release keeps today's swap (+0.1 kB): drag-to-swap stays one key away. (was: split on drop, no Ctrl swap.)

## P1 docks and row items (p1.md)

7. Should the full-build parts of P1 (strictness, wrap rows, sticky headings) be on by default, or stay behind GUICY_TILING_FULL as planned? Without a size cap the switch saves only about 1.6 kB of code and 14.6 KB of context.
   **Built unless you say otherwise:** behind GUICY_TILING_FULL.

8. Should gy_layout_lock(1) also lock today's two-pane gy_split dividers? This spec leaves gy_split as it is, because changing it changes behaviour apps already rely on. No pixels move either way.
   **Built unless you say otherwise:** gy_split left as it is.

## GUICY_TILING_FULL: user locks and layout undo (full.md)

9. Should the user also get one key that locks the whole layout for themselves (say Alt+Shift+L, saved in the line), or is per-tile Alt+L enough?
   **Built unless you say otherwise:** per-tile Alt+L only.

10. Should lock, unlock and undo also be one click away with the mouse (a right-click menu on a tile's title), or keys and the app's own menu only?
   **Decided:** YES, a right-click menu on a tile's title with Lock / Unlock / Undo (plus Close and Float where they exist). Items a developer lock forbids show disabled with "Locked by the app"; it never offers to undo a developer lock. (was: keys and the app's own menu only.)

## T2 layout types (t2.md)

11. Where should the five automatic arrangements live? Option A: only in the GUICY_TILING_FULL build. The default build gets Alt+Space over side by side, top to bottom, tabbed and stacked, and reads the new lines, for about +1.75 kB. Option B: all of T2 on by default, with GUICY_NO_AUTO_LAYOUTS to turn it off, for about +4.65 kB more in every app.
   **Built unless you say otherwise:** option A (auto arrangements in FULL only).

## T3 workspaces (t3.md)

12. Default build or FULL only for workspaces? The spec keeps them under GUICY_TILING_FULL, so the default build stays byte-equal; in every build they would cost about +5.4 kB and stay off until gy_workspaces is called.
   **Built unless you say otherwise:** FULL only.

13. Should a pinned tile move into a band along one window side (the spec's choice), or stay at its own place on each workspace, i3-style?
   **Built unless you say otherwise:** pinned tiles in a band along one side.

14. Should gy_layout_lock also stop Alt+1..9 switching? The first build ships 'allowed' and t3_locks is written for that; choosing 'refused' flips that one cell.
   **Built unless you say otherwise:** switching allowed.

## T4 floating/scratchpad/auto-hide + W5 inner windows and modals (t4w5.md)

15. Float by dragging out: keep cancel-on-release outside every drop zone (spec's choice), or float the tile where it is released, as VS and i3 do?
   **Built unless you say otherwise:** cancel on release outside a zone.

16. Auto-hide panels: open on click or Enter only (spec's choice), or also when the mouse rests on the name for 400 ms?
   **Built unless you say otherwise:** open on click or Enter only.

17. Should gy_layout_lock(1) also fix inner windows and modals, or only tiles (spec's choice)?
   **Built unless you say otherwise:** tiles only.

18. Keep the scratchpad and auto-hide in the default build (spec's choice, about 3 kB), or move them under GUICY_TILING_FULL?
   **Built unless you say otherwise:** in the default build.

## T5 slots, regions, attention, closed strip, gaps, focus follows mouse (t5.md)

19. The closed-tiles strip: on by default (spec's choice; changes the pictures of tests that close a tile, proved by the count rule) or off?
   **Built unless you say otherwise:** strip on.

20. Tiles the user closed: keep them closed after a restart via the saved line (spec's choice), or let them all open at start as today?
   **Built unless you say otherwise:** closed tiles stay closed via the saved line.

21. An empty slot: folded away with no room (spec's choice), or an i3-style placeholder card showing the slot's name?
   **Built unless you say otherwise:** empty slot folds away.

## T6 resize mode, minimap, overview, presets, slide animations (t6.md)

22. Which build should T6 go in? This spec puts all of it in GUICY_TILING_FULL, so the default build and bbb_kit only get the modifier-repeat fix. The other choice is resize mode and the minimap in the default build too (about +2.2 kB there).
   **Built unless you say otherwise:** all of T6 in FULL.

23. Should the minimap be on by default in the build that has it? This spec says on, after Alt is held alone for 500 ms. The other choice is off until the app calls gy_tile_minimap(500).
   **Built unless you say otherwise:** minimap on after Alt held 500 ms.

## W1 lists and tables (w1.md)

24. Should gy_layout_lock(1) also lock every table's column widths? The spec follows gy_split today: only GY_COLUMN_LOCK / GY_TABLE_LOCK lock them (section 8, decision 1).
   **Built unless you say otherwise:** only GY_COLUMN_LOCK / GY_TABLE_LOCK.

## W2 menus and tabs (w2.md)

25. Menu letters against the default tile keys (Alt+F flip, Alt+W close, Alt+T next tab meet File, Window, Tools). Pick one. (a) The menu letter wins, the tile key goes off, and a gold banner shows on every start until the key is changed in the ini. (b) The menu letter wins quietly while the tile key is still its default, and the banner shows only when the user's own ini key clashes. (c) The default tile keys that clash move to Alt+Shift letters, so no default ever clashes, and old ini lines keep what they say.
   **Decided:** (c). The default tile keys that clash (Alt+F, Alt+W, Alt+T) move to Alt+Shift+letter; old ini lines keep what they say; the gold banner shows only when the user's OWN ini key clashes. (was: (a): the menu letter wins, gold banner until the ini key changes.)

## W3 every button, slider and edit box (w3.md)

26. Tab in the multi-line box: walk the focus unless the app sets GY_TEXT_TABS (the plan), or type tabs by default?
   **Built unless you say otherwise:** Tab walks focus unless GY_TEXT_TABS.

27. Right-click edit menu in one-line fields: off unless GY_FIELD_MENU (the plan, so no app's right-click changes), or on everywhere?
   **Built unless you say otherwise:** off unless GY_FIELD_MENU.

28. A built-in 'show password' eye button: not in the plan. Do you want one?
   **Built unless you say otherwise:** no eye button.

## W4 pickers (w4.md)

29. Date order in the field: keep ISO 2026-11-28 as the default with flags for DMY/MDY, or read Windows' own short-date setting so each user sees their own order?
   **Built unless you say otherwise:** ISO with DMY/MDY flags.

30. First day of the week: keep Monday as the default (GY_DATE_SUNDAY flag for Sunday), or read it from Windows' setting?
   **Built unless you say otherwise:** Monday, GY_DATE_SUNDAY flag.

## W6 second OS window and gy_ctx_set (w6.md)

31. Should a second window (Models, a pop-out) be owned by the main window by default, with no taskbar button of its own, always above the main window and minimised with it? GY_OSWIN_FREE would give it its own taskbar button.
   **Built unless you say otherwise:** owned by the main window.

32. Should dragging tiles between windows (drag a title out to pop it out, drag the window back in to dock it) be built as a follow-up on T1's drop zones (about +2 kB), or should pop-out stay key, code and close button only?
   **Built unless you say otherwise:** key, code and close button only.

33. (t4, 2026-11-30) Float back records can grow the saved layout line by up to 13,696 bytes. Should the caps go up (GY__LINE_MAX 32,768, GY_TILES_LINE 49,152; about +196 kB of static memory for full's undo ring, no exe growth), or should share vectors be saved only for parents of up to 16 children (smaller caps, but an exact round trip only up to 16 siblings)?
   **MCP pick (2026-11-30, the user handed decisions to MCP):** raise the caps. An exact round trip of any layout matters more than the memory. A line that would still pass its cap is REFUSED loudly (gy_last_error names the size needed) and never cut short.

34. (t5, 2026-11-30) Q17 for W5-core: gy_layout_lock(1) locks tiles only, not windows or modals. **MCP pick:** the default.
35. (t2, 2026-11-30) Should the 5 automatic arrangements go in the default build or in GUICY_TILING_FULL only? **MCP pick:** FULL only (option A).
36. (w1, 2026-11-30) Should gy_layout_lock(1) also lock column widths? **MCP pick:** no; only GY_COLUMN_LOCK and GY_TABLE_LOCK do.
37. (t3, 2026-11-30) Which tile kinds follow a workspace? **MCP pick:** plain floats belong to their workspace; scratchpad tiles and auto-hide strips show on every workspace (they are tools, not content).
38. (t3, 2026-11-30) Should hidden workspaces show attention? **MCP pick:** no marker until T6's overview, and the attention key still switches. T6 adds that the overview and the workspace switcher show the attention dot.
39. (t3, 2026-11-30) The older three stand: FULL only; the band; switching allowed under gy_layout_lock.
40. (t5, 2026-11-30) Slots inside T2's automatic containers? **MCP pick:** not allowed (the default).
41. (t5, 2026-11-30) Focus follows the mouse into floats and W5 windows? **MCP pick:** no, tree tiles only. Floats and windows need a click, so a modal never loses focus to a stray mouse move.
42. (t5, 2026-11-30) The bottom edge? **MCP pick:** two bands, with the closed strip above the auto-hide strip.
43. (t5, 2026-11-30) Full's line cap? **MCP pick:** raise GY_TILES_LINE to 51,200. From now on the cap is COMPUTED: the worst-case line is a named sum in one place, and a static assert (or test) fails if a group's worst case passes it. The loud refusal stays as the runtime guard.
44. (w6, 2026-11-30) Should second windows be owned? **MCP pick:** owned by default; GY_OSWIN_FREE opts out.
45. (w6, 2026-11-30) Should tiles drag between windows? **MCP pick:** not in W6.
46. (w6, 2026-11-30) What if P is still over 3 % after hoisting? **MCP pick:** default AND full shipping must both be within 3 % on every scene, or W6 stops and reports.
47. (w6, 2026-11-30) Memory per extra window? **MCP pick:** accept it, report it in BENCH, no cap.
48. (w2, 2026-12-01) Should Shift+F10 / the Apps key open a right-click menu? **MCP pick:** yes, wherever one exists (title menu, row menus, GY_FIELD_MENU fields), with a test.
49. (w2/t6, 2026-12-01) The other W2 and T6 defaults? **MCP pick:** they all stand. T6's ring-copy removal must keep t4_save_load and the old-line round trip byte for byte.
50. (r1, 2026-12-01) Publish the crate on crates.io? **MCP pick:** no. It lives in the repo, and users pin a git commit.
51. (r1) Which Rust targets? **MCP pick:** GNU only; MSVC later.
52. (r1) File dialogs and drag-and-drop in R1? **MCP pick:** no, they go on the gap list.
53. (r1) The crate name? **MCP pick:** `guicy`.
54. (r1) A public gy_mouse in R1? **MCP pick:** no.
55. (r1) The minimum Rust version? **MCP pick:** whatever X:\tools\rust holds when R1 is built.
56. (t3 rev. 11, 2026-12-01) Where do the tiling's big buffers go once they leave the stack? Today gy_tiles_load uses about 66 KB of stack and gy_layout_undo about 116 KB, which is too much for an app's UI thread. The buffers are the loader's restore copy, the two undo lines and T3's move snapshot. The choices: one work area in GUICy's own memory (the perm arena, VirtualAlloc, no C library needed), made on first use and kept, about 60 KB in the default build and about 193 KB in the full build; a HeapAlloc per call (T6's way); a buffer the app passes in; or static memory in the context. The stack then drops to under 16 KB (measured at the build).
   **Built unless you say otherwise:** the work area in the perm arena, made on first use (t3.md R11.5, step S0, the first commit of T3's branch).
57. (t3 rev. 11, 2026-12-01) The line caps have 2.3 % (default) and 2.8 % (full) headroom left, and T3 adds 102 bytes in the full build. Raise them now? Proposed: GY__LINE_MAX 36,864 (from 32,768), GY_TILES_LINE 57,344 (from 51,200), and 40,960 with NO_OVERLAY + full (from 36,864). The rule is each cap at or above 1.10 x its worst line, plus a compile-time check for 5 % headroom. The cost is about +104 kB of static memory for full's undo ring, +8 to +12 kB for T1's two line buffers, no code and no stack.
   **Built unless you say otherwise:** raise to those values in S0 (t3.md R11.4).
58. (w2 rev. 9, 2026-12-01) Shift+F10 and the Apps key open "the focused item's" right-click menu (Q48). Which item, when several could? And what happens where the item has no menu? Proposed: (1) the edit box with the caret (its edit menu, or the app's menu after it); else (2) the widget with the keyboard focus, by Tab or by a click (its app menu, or a table's cursor row's menu); else (3), in the full build with no widget focused, the focused tile's title menu. The key is GUICy's whenever such an item exists, so on an item with no menu it does nothing and the app does not see it. With no item at all, the key reaches the app. An app can keep either key for itself with gy_keys_owned. The other choice would let the key fall through to the app whenever no menu opens; that needs the key held back until the end of the frame.
   **Built unless you say otherwise:** the order (1)-(3), the key GUICy's when an item exists (w2.md R9.4).

## O1 Windows polish (o1.md, 2026-12-01)

59. (o1) Dark title bar by default? **Built unless you say otherwise:** no; the title bar follows the colours only after the app calls gy_theme_mode (any mode), so an app that never calls it keeps today's look and never loads dwmapi. The other choice: every GUICy window gets a dark title bar while the dark theme shows.
60. (o1; flipped in o1 rev. 5, 2026-12-02, by Master Control's evaluation) Windows' Text size setting on by default? **Built unless you say otherwise:** no, off by default (opt-in): the default flags are GY_A11Y_CARET | GY_A11Y_CARET_STYLE, and gy_a11y(GY_A11Y_ALL) turns Text size on. The reason: with it on, every existing app on a PC with Text size above 100 % would open up to 2.25x bigger after a library update with no code change, which breaks "existing apps unchanged by default". With it off GUICy reads no registry value, arms no watch and loads no advapi32 for it. The other choice (o1 rev. 1-4): on by default, so users with a larger Text size get a bigger UI in every GUICy app without the app asking.
61. (o1) Stop the caret blinking after Windows' caret time-out (about 5 s, as Windows' own edit boxes do), so a focused edit box idles at 0 frames? **Built unless you say otherwise:** no; the caret blinks as today.
62. (o1) Draw GUICy's own icons (check marks, chevrons, the search glass, close crosses) from Segoe Fluent Icons when present? **Built unless you say otherwise:** no; only gy_button_glyph and private-use characters in text use the font, so no picture moves.
63. (o1) Windows' Text size: scale the whole UI (like zoom, through D1's font ratio) or only the text? **Built unless you say otherwise:** the whole UI (every GUICy size is in em of the font).
64. (o1) Save the theme mode in gy_view_save's line? **Built unless you say otherwise:** no; the app picks the mode, and SYSTEM already follows Windows.
65. (o1 rev. 2, 2026-12-01) Windows' caret width (Settings > Accessibility > Text cursor): use it as physical pixels, as SPI_GETCARETWIDTH is documented, or scale it with GUICy's factor (a 2 px setting would then be 4 px at 200 %)? At Windows' default of 1 both give GUICy's 1-line width, so no picture moves. **Built unless you say otherwise:** as pixels, max(GUICy's line width, Windows' width).
66. (o1 rev. 2, 2026-12-01) The demo's own light palette (make_themes in examples/demo.c) next to GUICy's new built-in light theme? **Built unless you say otherwise:** removed; the Guide tile's Dark/Light chips call gy_theme_mode and show gy_theme_mode_get(), so they and the System page agree and the demo shows one light palette. The other choice keeps the demo's palette as a gy_theme_pair example on the System page.
67. (o1 rev. 3, 2026-12-01) GUICy puts a hidden system caret at its text caret so that Magnifier and the text cursor indicator can follow it. Windows may run its own caret blink timer for that hidden caret (undocumented). Keep the caret while a text box has the focus and the app is idle, or destroy it after one blink period without a move and make it again at the next frame? GUICy's "no blink" comes only from Windows' own "no blink" setting, so such a timer would run on that same setting and no wake-up is expected. **Built unless you say otherwise:** kept, so the caret stays findable while the user rests, which matters most to the users who turned blinking off. The other choice guarantees 0 wake-ups whatever Windows does, but the caret vanishes at rest. (o1 rev. 5, 2026-12-02: whether Magnifier and the text cursor indicator follow a hidden caret at all is unverified, because a caret that is never shown reports itself as invisible. The user checks it by hand once o1 is built; if they do not follow it, GY_A11Y_CARET_SHOWN, a shown caret with a blank picture, becomes the default, put to Master Control.)
