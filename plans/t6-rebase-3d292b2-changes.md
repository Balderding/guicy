# T6 spec rebased on main 3d292b2: change list for Master Control (2026-12-02)

Branch `spec/t6-rebase-3d292b2`, file plans/t6.md, new section **11** (it wins over sections 0-10).
44 numbered changes in 11.2; in-place edits to earlier sections and to plans/t3.md 2.5 are listed in
11.1; Master Control's answers are recorded in 11.5.

## Most important

1. **`gy__band_nudge` does not exist on main.** T3 merged with `gy__band_grow` and `gy__band_rects`
   only. T6 now writes `gy__band_nudge(delta)` (code given in 11.2 change 1) next to
   `gy__band_grow` (guicy.h:11300), with T3's rule and an exact sign rule at T6's call site.
2. **Band step stops like every other step** (ruling 2). The band drag's bisection (13585-13594)
   becomes `gy__band_fit`, shared by the drag and the nudge. t3.md 2.5's roll-back wording is
   changed to match.
3. **t3_band_divider's T6 part and t3_keys_after's T6 row are carried** as T6 rows `t6_band_steps`
   (both-sides-two-leaves, undo of a band step, plus RIGHT/TOP/BOTTOM and the stop) and `t6_ws_cut`.
4. **Keys: the user's key wins over a default** (ruling 1). Main has no per-key "user set" flag, so
   T6 adds `unsigned char tkey_user[GY__TA_COUNT]`, cleared by `gy__tile_keys_default` and set by
   `gy_tile_keys_load` to "the key differs from the action's default" (for `none`: the default was
   not 0), so a line saved by `gy_tile_keys_save`, which names every action, still loads its defaults
   as defaults (critic P1-1). It changes T5's duplicate loop in `gy__tile_clash_check` (8257-8274):
   a default sharing a chord with a user key goes off; user-user and default-default keep T5's rule
   (the later action in enum order goes off); the banner is today's. Every build. `t6_keys_unique`
   has rows for each case. `gy__tkey_dups` stays dropped.
5. **W2a on main.** Menu mode is `GY__MENU_MODE()` (bar, bar menus and the right-click menu), not
   `mb.mode`; a modal is `GY__MODAL_OPEN()`. W2's "no tap after the minimap showed" rule is not on
   main: T6 writes it in `gy_input_key`'s Alt-up branch (2871).

## Also

- Exact places: enum after `GY__TA_PIN` (1620) with a new `_Static_assert`; defaults after 8178;
  names after 8193; T6's three keys taken right after `gy__ws_keys()` (12893, 12906), before the
  empty-tree return, so the overview and the list work on an empty workspace (critic r2 P2-1);
  overview eat-all after 12888;
  `gy__ovl_keys` skip at 5555-5559; `GY__K_OVER` / `GY__K_PRESET` after `GY__K_BAND` (0x620E/F).
- `GY__MORE_DELETE` must be 16 (T5 took 8 for `GY__MORE_ATTN`).
- The resize cut on main's many exits: a `rz.reopen` mark run at the next loop turn and in
  `gy__rz_steps()`; the cut list includes LOCK, UNDO, T5's REOPEN, T3's SEND/PIN.
- `gy__treesnap` also holds `wroot[]` and T4's slot roots (what `gy__tsim_in` copies on main).
- The try's keep block and the two line buffers are S0 work-area parts `GY__TW_TRY`, `GY__TW_PS`,
  `GY__TW_PS2` (ruling 3), not `HeapAlloc` per call. The work area grows by
  `GY__TW_AL(sizeof(gy__try_keep)) + 2 * GY__TW_AL(GY__LINE_MAX)`: about 170 kB in the full build,
  about 118 kB with `GUICY_NO_OVERLAY` (the first "155 kB" was low), measured at build time, only in
  FULL contexts that use it at all (a load, any undo step, a send or a pin, or a preset defined,
  listed or picked; a plain workspace switch takes no part). A FULL app that only defines presets
  pays the whole area (Master Control's evaluation P2-1). The keep block
  starts from the loader's restore struct (named `gy__tload_save`).
- CHANGELOG: T6 adds to the existing `## Unreleased` section of CHANGELOG.md (from docs/changelog):
  features under Added; the 2.8, ruling-1 and memory lines under Changed. It creates no file. README
  gets one memory sentence in "## Speed and size". Both take the measured numbers.
- Band step: the share is written as `(bw + 0.5) / avail`, so steps are exact px; no share drift
  when nothing moved; `gy__band_fit` before `gy__band_grow` (FULL), `gy__band_nudge` after it (FULL,
  not in the T6_OFF twin).
- Critic round 1 (reviews/CRITIC-t6-s11-r1.md): all 21 findings taken; the list is t6.md 11.6.
- Critic round 2 (reviews/CRITIC-t6-s11-r2.md): all 13 findings taken; the table is t6.md 11.7
  (keys on an empty workspace, band SIZE and stop scenes, row 5, the work area's real users, t3.md's
  share formula, the default build's two changes, a known effect of a saved `none`).
- Master Control's evaluation at 0ccfd70 (GO WITH CHANGES): all required and recommended changes
  made, recorded in t6.md 11.8 (presets as work-area users and the "pays nothing" lines, row 3's
  note, the T6_OFF switch in `gy__ws_keys`, superseded marks, a robust stop row, t3.md:1191 marked,
  `t2_planned`'s structure, the `none` note).
- Line caps: 57,344 / worst 49,777; `GY__LW_T6 0` joins the sum. `;u=` writer becomes `gy__utail`.
- Jump = `gy__tile_focus_in` by index (T3 + T4 + zoom rule already there) plus T5's `gy__att_seen`.
- Focus outline is T5's option now: resize mode draws it in gold even with the option off (ruling 4).
- `gy__tile_full()` (whole area, band included) for the minimap, grid, list anchor, zoomed card.
- WM_SETTINGCHANGE: T6's SPI read asks a frame only when it changed during a slide
  (`d1_settingchange` must pass).
- New rules: R1 bindings (`r1gen.py`, UNWRAPPED.txt), nocrt (no struct copies of big structs),
  `gytest_full_noovl` builds and runs T6, `--no-more` skips the list rows, G1 lookup `gy__g1_imap`
  (21073) was missed and goes through `gy__img_of`.
- All 9.13 line numbers given on main (11.2 change 41).

## Master Control's answers (2026-12-02), all applied

1. A key the user wrote wins over a default; user-user and default-default: T5's enum rule.
2. A band step stops at the last fit.
3. S0 work-area parts (about 170 kB, 118 kB with `GUICY_NO_OVERLAY`; FULL contexts that use the
   work area only).
4. Gold outline in resize mode even with the focus border off.

No open questions remain. Note for the builder: ruling 1 is a second default-build behaviour change
(next to 2.8), seen only when a user's key line puts a key on another action's default.

Not changed: no code. Specs changed: plans/t6.md and plans/t3.md 2.5 (the band step's stop).
