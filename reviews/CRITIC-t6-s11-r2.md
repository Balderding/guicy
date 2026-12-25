# Critic round 2: plans/t6.md section 11 (11-11.6), at 4f8fec2

Read-only. Every `guicy.h:N` is main 3d292b2 (the worktree's guicy.h). Counts: **P1 0, P2 4, P3 9.**

## Round-1 fixes

Every round-1 fix holds against guicy.h. Details:

- **P1-1:** the flag rule `key != gy__tkey_def[a]` / `gy__tkey_def[a] != 0` sits on the two writes at 15559 / 15556. `gy__tkey_def` (8162) is defined before the loader. Rows 2, 3, 4 and 6a pull apart the enum rule and the user rule as they claim. The new code at 8267-8272 is right for every pair. When `i` goes off, `tkeys[a]` stays set, so the loop goes on.
- **P2-1, P2-2, P2-6, P3-1..P3-4, P3-6..P3-13:** right as written. The change-19 branch is inside the FULL block that opens at 12930. The P3-2 lines in `gy__twork_off` give the right offsets for TRY, PS and PS2 (10812-10820).
- **P2-3:** the V/V and H/H shapes do reach the band split from both trees. The SIZE case in the first bullet is still wrong (P2-2 below).
- **P2-4:** the step is exact; see "Band-step rounding" below.
- **P2-5:** the placement is right; see "Switches" below.
- **P2-7:** the formula and the estimates (about 170 kB, and about 118 kB with `GUICY_NO_OVERLAY`) check out. The doc sentence about when the area is made is wrong (P3-5).
- **P3-5:** t3.md now has the new signature. Its rule text still has the old share formula (P3-6 below).

### Band-step rounding (checked, no finding)

The band step can only run when `gy__may_band` (11292) has passed. That means `GY__FIXA` is 0 on both roots, so `gy__bkfix` is 0 and `gy__band_rects` takes the share branch, `(int)((float)avail * pshare)` (9490). With `pshare = (bw + 0.5f) / avail`, the product is `bw + 0.5` with a relative float error of about 1e-7. That is under 0.001 px even at avail around 8,000, so the floor gives `bw` exactly. This holds for odd and even avail and at every scale. `px` is an integer at scale 1, 1.25, 1.5 and 2. The reverse step reads `b0` from the real rect, so the round trip is byte-equal in px unless the 0.1/0.9 clamp or the stop takes part. After `gy__band_fit` the bisection resolution is `(px/avail)/4096`, far below 1/avail, so the stop lands on the largest fitting px B, not B-1. That makes "the next step moves 0" sound.

### Switches (checked, no finding)

- 11300 sits inside the FULL block that opens at 11020.
- `gy__band_fit` placed before `gy__band_grow` has a user (the band drag, 13585) in every FULL build, the T6_OFF twin included.
- `gy__band_nudge` under `#ifndef GUICY_T6_OFF` has its caller only where it is compiled.
- Everything both functions call is defined earlier: 9456, 9471, 9480, 9504, 9563, 11292.
- So `-Wunused-function -Werror` passes in default, FULL, NO_OVERLAY, FULL+NO_OVERLAY, T6_OFF and NO_CRT, with clang and with gcc. Neither function adds a CRT call.

---

## P2

### P2-1. T6's three keys are dead on an empty shown workspace
- **Where:** 11.2 change 19 (and 11.6 P2-6); section 1 line 79 ("Does nothing when there is no tile").
- **What is wrong:** take a shown workspace that is empty, with no band, no tile slot and no closed tile, while other workspaces hold tiles. Chrome runs (`gy__tiles_any`, 11023, is true because `nws > 1`). But `gy__tile_keys` returns at guicy.h:12899 (12908 under `GUICY_NO_OVERLAY`) right after `gy__ws_keys`, before the action loop. So the change-19 branch never runs: Alt+Shift+O and Alt+Shift+Y do nothing. The overview is exactly the tool for jumping from an empty workspace to a tile elsewhere, and line 79 says "no tile", not "no tile on this workspace".
- **Fix:** take T6's three right after `gy__ws_keys()` at 12893 and 12906, before the empty-tree return, as T3 does for its switch keys. Resize mode keeps its own `tfocus < 0` refusal. Or write down that the overview and the list are off there. Add a `t6_ov_*` row: workspace 2 empty, Alt+Shift+O opens.

### P2-2. `t6_band_steps`, first bullet: "a SIZE tile on either side" gives no "Locked" on the band side
- **Where:** 11.2 change 3, first bullet (LEFT band H(Log, Help)).
- **What is wrong:** the band axis is H and the band root is an H container. `gy__fix` returns 0 for a container on its own axis (guicy.h:8912), and so does `gy__fixu` (8933). So `GY__FIXA(br, GY_H)` is 0 and `gy__may_band` (11295) does not refuse when Log or Help holds a SIZE lock. The step moves `pshare`, and Help takes up the change. Only a SIZE tile in the rest V(Main, Side) refuses. As written, half of the case fails.
- **Fix:** run the SIZE case in the V/V scene of the "New in T6" bullet, where the band root is across the axis, or with a one-leaf band. Or say "a SIZE tile in the rest; in the band only when its root is not on the band axis".

### P2-3. The stop row can pass on the 0.1/0.9 clamp without `gy__band_fit` ever running
- **Where:** 11.2 change 3, "The stop".
- **What is wrong:** the checks are "`gy__tiles_short()` stays 0, the px changed by more than 0 and less than one step, the next step moves 0". A step that only hits `gy__clampf(..., 0.1f, 0.9f)` in `gy__band_nudge` meets all three, so a build with a broken or missing `gy__band_fit` passes. The spec gives no window size or tile count that makes the minimum size bind before the clamp.
- **Fix:** name a scene where the minimum binds first (for example, three leaves in the shrinking tree), and assert `0.1f < pshare && pshare < 0.9f` after the stop. Better still, assert that the un-stopped share would give `gy__tiles_short() > 0`.

### P2-4. `t6_keys_unique` row 5 ("two loads") proves nothing
- **Where:** 11.2 change 8, row 5.
- **What is wrong:** after the first load, pin is already 0. The second load (`flip=Alt+Shift+G`) leaves no pair on one chord, so the loop (8262-8267) never reads a flag. The row passes even with a loader that clears the flags of actions it does not name, which is the claim the row is meant to guard ("a later load keeps the flags of actions it does not name").
- **Fix:** make the second line `pin=Alt+Shift+P` (pin back on its default, so pin's bit is 0 and presets' bit is kept at 1). Expect pin to be 0, presets to keep Alt+Shift+P, and the banner to name pin first. A loader that clears unnamed flags turns presets off instead.

---

## P3

1. **Row 7 (`keys_user_over_default`):** the quoted banner leaves out the real tail " Give it another key in the ini." (8268 and change 8's code). Use `strstr` on the quoted part, or quote it in full. "A posted Alt+Shift+X runs reopen (a user-closed tile comes back)" also needs the tile closed **before** the load, because close is off after it. Say how.
2. **Change 8, "no shipped test puts a user key on a default":** t2_tests.inc:1156-1158 does. It sets `layout=Alt+F1`, and the saved line also holds `scratch=Alt+F1`, T4's default (8169), in overlay builds. The outcome is the same under both rules: layout is earlier and the user's, so scratch goes off. Correct the sentence and list the row.
3. **Change 8, "`none` = the user switched a default off":** that is not always what happened. When a clash turns a default off (row 2: pin) and the app saves its keys, the saved line holds `pin=none`, and from then on pin is "the user's" for good. If the user later takes `presets=Alt+Shift+P` back out of the ini, pin stays off with no banner. Row 6 even asserts this bit. State it as a known effect, or add it to the CHANGELOG line.
4. **Stop row, "pushes no undo step":** steps never push one by one. The push comes at leave (`rz.changed`), and the earlier stop step already set it. Say: "enter the mode again at the stop, one step, Enter: ring +0".
5. **When the work area is made (11.5 CHANGELOG/README sentences, change 44):** "made on the first layout load, undo step or workspace switch" is wrong. `gy__ws_switch` (11244) takes no part. The parts are taken by a load (15065), `gy__uend` (10890), `gy__uundo` (10965), every send, pin, `gy_tile_pin` and `gy_tile_send` through `gy__ws_move` (11164), and `gy_workspaces` lowering the count (15603). Write "first layout load, undo step, send or pin".
6. **plans/t3.md 2.5 (679-684)** still gives `pshare = clampf((float)bw / (float)avail, ...)` with no `+ 0.5f` and no "nothing moved: put `pshare` back". 11.1 says the two specs agree. Bring t3.md's rule text in line with change 1, or point it at change 1.
7. **Stale "one change" lines:** section 0 (line 26, "exactly one behaviour change"), 4 (1078) and 7 (1277) still describe the default build as gaining only the repeat fix. Change 8 adds a second default-build change. Section 11 wins, but 11.1 does not list these.
8. **`t6_ws_cut`'s 2,100 ms wait:** `gy__umsg` writes `lock_msg` (10856), and resize mode's "layout changed" note is a `lock_msg` note too (2.3), so Back's note replaces "Workspace 2" at once. The wait is not needed, and if the builder advances the clock **after** Back, the resize note has also expired and the check fails. Say "check `gy_test_texts` in the frame after Back".
9. **Change 2's "one rule for every step":** `gy__band_grow` (Alt+= / Alt+- on a root, 11310) keeps the old roll-back. Either say so or route it through `gy__band_fit` too. This is not required by the rulings.

## Checked and right (new this round)

- The `tkey_user` flag gets no write outside the loader and `gy__tile_keys_default`. It is cleared by the init memset (2700) and the shutdown memset (22223), and it is not in the carry (17829ff).
- The P3-2 `gy__twork_off` lines are right. The `nm[]` place is 10823-10826.
- The memory sums are about 55 kB plus 2 x 57,344 B (overlays) and about 36 kB plus 2 x 40,960 B (NO_OVERLAY). An app-defined smaller `GY_TILES_LINE` (1529) only makes these smaller.
- The `t6_ws_cut` counts are right: send run +3 (with `gy__ws_send_user` ending in `gy__uend`, 11381), switch run +0 then +1, and in the empty-workspace run the mode leaves in `gy__rz_steps` after `gy__tile_keys` returns at 12899 (chrome still runs, because `nws > 1`).
- The sign rule for every side and tree, and the V/V and H/H walks.
