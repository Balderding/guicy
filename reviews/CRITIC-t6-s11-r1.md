# Critic round 1: plans/t6.md section 11 (rebase on main 3d292b2), at 6b596ec

This is a read-only review. Every `guicy.h:N` is main 3d292b2 (the worktree's guicy.h is the same file). Each finding gives the place in
t6.md, what is wrong, the evidence and the fix. Counts: **P1 1, P2 7, P3 13.**

---

## P1 (must fix before building)

### P1-1. Ruling 1 does nothing for an app that saves its keys with `gy_tile_keys_save`, which is the usual way

- **Where:** 11.2 change 8 ("How 'the user wrote it' is known": `gy_tile_keys_load` sets `tkey_user[a] = 1` on both of its writes), row 6 of `t6_keys_unique`, and 11.5 ruling 1.
- **What is wrong:** `gy_tile_keys_save` (guicy.h:15525-15540) writes **every** action, including the ones still on their defaults. An app that keeps its keys in its ini with save, then load (examples/demo.c:261 and 1037 use save, and README.md:133 tells apps to give it 2048 bytes), loads a line that names every action. So every `tkey_user` bit is 1 after the first start. Then every clash is user against user and falls back to T5's enum rule. 11.4's own example then happens again. The user edits `presets=Alt+Shift+P` in that ini, the line also holds `pin=Alt+Shift+P` (the default, saved), both bits are 1, and presets (later in enum order) goes off. That is exactly what ruling 1 was made to stop. Row 6 even shows this: after the round trip every key is "the user's", but the row checks only that there is no banner, so it passes.
- **Fix:** define "the user's" as "differs from the default": in `gy_tile_keys_load`, `tkey_user[a] = key != gy__tkey_def[a]` (and for `none`, `gy__tkey_def[a] != 0`). Saved defaults then stay defaults. Add a row: `gy_tile_keys_save` of the defaults, change `presets=` in that full line to Alt+Shift+P, load it: presets is Alt+Shift+P and pin is 0. Under today's rule this row fails. The alternative is to make `gy_tile_keys_save` write only the actions whose bit is set, but that changes the documented line format, so it is worse. Whichever is picked, add one sentence to the CHANGELOG line.

---

## P2 (unclear or incomplete; the builder could go wrong)

### P2-1. CHANGELOG: the spec creates a file that already exists when T6 is built

- **Where:** 11.5 "T6's doc steps", CHANGELOG bullet ("Main has no CHANGELOG file ... T6 creates `CHANGELOG.md` ... one entry, 'Unreleased (T6)', and a **Behaviour change** list ... and a **Memory** line").
- **What is wrong:** branch `docs/changelog` (it merges before T6) adds `CHANGELOG.md`. Its layout is `## Unreleased (on main, after 0.6.0)` with `### Added` / `### Changed` / `### Fixed`, then the released versions. A builder who follows the spec literally overwrites that file, or adds a second "Unreleased (T6)" section beside it with headings ("Behaviour change", "Memory") the file does not use. The spec also logs none of T6's features (resize mode, minimap, overview, presets, slides, `gy_workspace_attention`) under Added.
- **Fix:** "CHANGELOG.md exists by the time T6 is built (docs/changelog merges first; if it has not, stop and ask Master Control). T6 adds to its `## Unreleased` section and creates no file: under `### Added` one bullet for T6's public calls and keys (Alt+Shift+R/O/Y); under `### Changed` the 2.8 line, the ruling-1 line (as fixed by P1-1) and the memory line." Keep the fallback sentence only for "release notes kept elsewhere".

### P2-2. `t6_ws_cut`'s second run can't work: switching to the empty workspace 2 ends resize mode

- **Where:** 11.2 change 4 ("A second run with workspace_2 (a switch) instead of send_2: no cut (ring grew by 1 for the steps), and Back after the switch shows the 'layout changed' note").
- **What is wrong:** the scene keeps workspace 2 empty and has no band. `gy__ws_switch` (guicy.h:11256) then sets `tfocus = gy__ws_first()` = -1, and 2.3 "Leave" lists "`tfocus` becoming -1". So the mode leaves and Back is no longer a mode key: it goes to the app and shows no note. The switch also posts its own "Workspace 2" note through `gy__umsg` (11274), which would cover any T6 note for 2 s.
- **Fix:** give the second run a non-empty workspace 2 (one tile D), so the focus lands on D and the mode stays on. Then check: the ring grew by 0 at the switch, Back shows "Resize: the layout changed ..." once the "Workspace 2" note has passed (tick 2,100 ms, or check `gy_test_texts` for the T6 text), and Enter pushes exactly 1. Also add the empty-workspace case as its own check: the switch leaves the mode and pushes the steps (ring +1).

### P2-3. `t6_band_steps`' "both signs, from a band leaf and from a rest leaf" can't be built with "the same scene"

- **Where:** 11.2 change 3, "New in T6" bullet.
- **What is wrong:** the walk stops at the first parent on the arrow's axis with two or more kids (2.3 "Steps"), whatever the direction. In the scene "band H(Log, Help), rest V(Main, Side)":
  - with the band LEFT or RIGHT (the H axis), a band leaf always stops at the band's H container, so the band split is never reached from a band leaf;
  - with the band TOP or BOTTOM (the V axis), a rest leaf always stops at the rest's V container, so it is never reached from a rest leaf.

  Half of the promised cases are therefore impossible in that scene. A builder either writes a row that never calls `gy__band_nudge` for them (it passes and proves nothing), or invents shapes the spec does not give.
- **Fix:** state the shapes per axis. For LEFT/RIGHT: band V(Log, Help), rest V(Main, Side). For TOP/BOTTOM: band H(Log, Help), rest H(Main, Side). Each step should also assert that `pshare` changed (the step really went to the band), not only the px.

### P2-4. `gy__band_nudge` truncates through `pshare`, so "exactly" and "Left gives it back" can be off by 1-2 px

- **Where:** 11.2 change 1 (code: `pshare = clampf((float)bw / (float)avail, ...)`), change 3 ("the band's px goes down by exactly `gy__px(GY__RZ_STEP)` within the float floor (1 px) ... Left gives it back").
- **What is wrong:** `gy__band_rects` turns the share back into px with `(int)((float)avail * gy__c.pshare)` (guicy.h:9490). That is a floor, so `bw / avail * avail` often lands at `bw - 1`. Each step reads `b0` back from the real rect, so the losses add up: Right then Left can end 2 px from the start. The test claims an exact give-back.
- **Fix:** either write `pshare = clampf(((float)bw + 0.5f) / (float)avail, ...)` so the floor gives `bw` back (state it, and check the band drag is unchanged since it keeps its own formula), or give the give-back the same 1-px tolerance in writing. The first is better: the step is then exact and the round trip is byte-equal in px.

### P2-5. `gy__band_fit`: where it goes and which switch covers it are not said; the T6_OFF twin and the definition order depend on it

- **Where:** 11.2 changes 1 and 2 (`gy__band_nudge` "next to T3's `gy__band_grow` (guicy.h:11300-11312)"; `gy__band_fit` moved out of `gy__band_divider`, 13562).
- **What is wrong:**
  - `gy__band_nudge` at about line 11313 calls `gy__band_fit`. If the builder puts `gy__band_fit` beside its other user, the band drag (13585), it is defined about 2,000 lines later with no prototype, and the build fails.
  - `gy__band_fit` is used by the band drag in every FULL build, so it must not be under `#ifndef GUICY_T6_OFF`. `gy__band_nudge` has no caller in the `GUICY_T6_OFF` twin, so it must be under that switch, or `-Wunused-function` with `-Werror` stops the twin (and gcc's build).
- **Fix:** "`gy__band_fit` goes right before `gy__band_grow` (inside T3's FULL block, no T6 switch); `gy__band_nudge` right after `gy__band_grow`, under `#ifndef GUICY_T6_OFF`."

### P2-6. The action branch in `gy__tile_keys` (change 19) is placed outside the FULL block, which breaks the default build

- **Where:** 11.2 change 19 ("right after the take at guicy.h:12929 ... and before the held-drag refusal (12930-12936) ... under `#ifndef GUICY_T6_OFF`").
- **What is wrong:** line 12929 is the take and line 12930 opens `#ifdef GUICY_TILING_FULL`. "Right after 12929, under `#ifndef GUICY_T6_OFF`" puts `GY__TA_RESIZE` into the default build, where the enum has no such value (change 6 adds it only inside FULL), so `gytest` and `guicy.o` fail to compile. Change 43 says "in the FULL part" explicitly; change 19 does not.
- **Fix:** "the first lines inside the `#ifdef GUICY_TILING_FULL` that opens at 12930, before the `gy__udrag()` test, under `#ifndef GUICY_T6_OFF`". The same applies to change 15's `gy__t6_spi()` in `WM_SETTINGCHANGE` (see P3-9).

### P2-7. The "about 155 kB" memory figure does not hold; CHANGELOG and README would print it

- **Where:** 11.2 change 44 ("`gy__try_keep` about 40 kB plus two `GY__LINE_MAX` lines"), 11.5 trade-offs, the CHANGELOG memory line and the README sentence.
- **What is wrong:** `gy__try_keep` starts from `gy__tload_save`. With overlays that is `tn[128]` (160 B each, 20,480 B), `tl[64]` (244 B each, 15,616 B), `ovl[32]` (about 552 B each, about 17,700 B), plus T4's `c`, `raise_q`, `pend`, `own` and T3's fields: about **54 kB**, not 40. The node and tile sizes come from guicy.h:1556-1602 and the sums at spd:1113-1117. So the three parts are about 55 + 2 x 57.3 ≈ **170 kB** in the full build with overlays. In `gytest_full_noovl` they are about 36 kB + 2 x 40,960 ≈ **118 kB** (`GY_TILES_LINE` is 40,960 there, guicy.h:804).
- **Fix:** have the builder print `sizeof(gy__try_keep)` and `GY__TW_TOTAL` before and after, for both FULL builds, in BENCH.md, and write the measured figures in the CHANGELOG and README lines (or "about 170 kB, 118 kB with `GUICY_NO_OVERLAY`"), not 155.

---

## P3 (nits)

1. **Change 28, the name list:** `gy__twork`'s out-of-memory names are `nm[GY__TW_N]` at guicy.h:10823-10826, not 10839-10841 (those lines are the first-use push). The three new names go there, under the same switches.
2. **Change 28, where the type goes:** `GY__TW_TOTAL` and `gy__twork_off` (10804, 10812) take `sizeof(gy__try_keep)`, so the `gy__try_keep` typedef (and the named `gy__tload_save`) must come before line 10796. Say "right after `gy__tload_work`, under `#if FULL && !T6_OFF`". `gy__twork_off` also needs `if (part > GY__TW_SNAP) o += GY__TW_AL(sizeof(gy__ws_snap));` and one line for each later part.
3. **Change 1, a wrong cross-reference:** "never a float's root, which is refused before, change 16" should read 9.3 / change 34 (change 16 is the focus outline).
4. **Change 1, `pshare` drifts:** when `gy__band_fit` (or the clamp) leaves `pshare` slightly off `old` but the px did not move, `gy__band_nudge` returns 0, the caller sets nothing, and `pshare` stays changed with `rz.changed == 0`. Add: `if (moved == 0) { gy__c.pshare = old; gy__tlayout_all(); }`.
5. **t3.md and t6.md still show the old signature:** t3.md:667 and 671 (`gy__band_nudge(int f, int delta)`), t3.md:701, t3.md:1123 ("which T3 defines"), and t6.md 2.3 at line 363 still say `(f, delta)` or name T3 as the owner. 11.1 says these places were edited. Section 11 wins, but fix the text.
6. **Change 26, the size:** the extra `gy__treesnap` fields are `wroot[9]` + `oroot[32]` = 164 B, not 0.5 kB.
7. **Change 30, stale wording:** "the pick's live tail is one `gy__utail` into the heap buffer" should say `GY__TW_PS` (ruling 3).
8. **`t6_keys_unique`:**
   - row 1 says it runs "in `gytest`", but t6_tests.inc is FULL-only; say the default build's check is row 7 (`keys_user_over_default`);
   - row 2's "Alt+Shift+P opens the list" must be skipped under `--no-more` (change 37);
   - row 4's second line needs `gy__tile_keys_default()` before it, or it runs on row 4's first result.
9. **Change 15, the switch:** `gy__t6_spi()` exists only in FULL builds without `GUICY_T6_OFF`. Write the switched form: `#if FULL && !T6_OFF ... gy__contrast_check() | gy__t6_spi() ... #else` today's line.
10. **Change 31, the return value:** `GY__WS_SHOW_OR_RETURN` is `return;` (guicy.h:9541), so `gy__tile_focus_t` stays `void` and the overview can't learn that T3 refused the jump ("a jump refused by T3 leaves the overview open"). Make it return int (1 focused, 0 refused), with its own form of the macro, or check `gy__udrag()` before the jump.
11. **Change 5 against change 21:** in `gy__ws_keys` the cut runs right after the take. A send or pin then refused for a held drag (`gy__ws_user_gate`, 11316) has still cut the steps. Change 21's rule is "a refused key cuts nothing". Either check `gy__udrag()` before the cut there too, or say that the split is accepted.
12. **Change 21, the order in `gy__rz_steps`:** state that the leave tests (`tfocus < 0`, `tzoom >= 0`) run before `if (rz.reopen) gy__rz_reopen();`. Otherwise a CLOSE that empties the tree reopens (`gy__ubegin`) and only then leaves.
13. **Change 18 against 2.4's `want`:** `want` still holds `troot >= 0`, so a band-only screen (an empty workspace beside a band) never shows the map, although change 18 says the map covers the band. Use `GY__TREES()` (guicy.h:13555). Separately, change 19's `break` test could also include `ov.open || ov.pending`, so no later tile key runs in the frame the overview opens.

---

## Checked and right

- **Change 6:** the enum place 1613-1621 and the assert at 1624.
- **Change 7:** `gy__tkey_def` 8162-8180 and `gy__tkey_names` 8183-8195. Alt+Shift+R, O and Y are on no default and no menu letter.
- **Change 8:** T5's loop is at 8257-8274. The only writers of `tkeys[]` are 8181, 8219, 8251, 8271, 15556 and 15559, plus tests (t2_tests.inc:1149, 1156, 1159 write `tkeys[LAYOUT]` directly; they then load a full saved line, so they stay user against user and are unchanged). Every shipped test load listed was checked; none puts a user key on another action's default except through full saved lines.
- **Change 8's code:** with off = i, the inner loop goes on and checks a against the rest. The banner names the dropped action first.
- **Change 1's sign:** for LEFT, Main in the rest, Right gives fwd = 0 and delta = -px, so the band shrinks. This matches t3.md's "b is last" rule.
- **Changes 10-14:** `GY__MENU_MODE` 2335, `GY__MODAL_OPEN` 2328, the Alt branch 2868-2873, the key case 21939-21943, the focus case 21965-21975, the menu loop 21945-21948, `WM_SETTINGCHANGE` 22017-22019. `mm.was_on` is set only in `gy_end` (2.4 step 3), so W2's Alt-up test can read it safely.
- **Changes 16, 17, 22-27:** `topt` / `GY_TILES_FOCUS_BORDER` 13278 and 951; 13535 / 13756; `GY__MORE_ATTN` 1645, `gy__more_t` 10403-10410, `gy__more_open` 10412; `GY__K_BAND` 1654 and the assert 1657; `GY__POP_OVERVIEW` 1222; `GY__LAYERS` 45 / 8; `gy__tsim_in` / `_out` 11554-11582.
- **Changes 29, 30, 34, 37-40:** the line caps 1494-1539 and the `#error` 1525-1527; `gy__tline` 14336-14381 and `gy_tiles_save` 14384; build.cmd 65 and 80; gytest.c's `--no-more` list at 1072 and the windowed rows 856 and 858; `gy__carry` 1311-1351; spd:1090-1112.
- **Change 21:** main's `ubegin` list (12937-12938) and the exits at 12944, 12959, 12966, 13024, 13026, 13041 and 13044.
- **Memory:** the perm arena reserves 1 GB (2702), so the larger work-area push can't fail on reserve.
