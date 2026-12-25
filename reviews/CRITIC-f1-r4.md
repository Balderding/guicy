# Critic round 4: plans/f1.md revision 4 (spec/f1 at c30105d)

Read-only review. Every `guicy.h:N` is main 3d292b2's line (the worktree's guicy.h). Nothing was built or run.

Counts: **P1 0, P2 4, P3 11.**

**Round 3's fixes:** they hold in substance.
- P1-1: `GY_FILE_TOO_SMALL` (-3) is consistent across 1.2, 3.3 step 7, 5.7 R1 and `f1_dialog_flow`.
- P1-2: `GY_FILE_BUSY`, the process-wide `gy__dialogs` and the "only my own slots" walk are right.
- P2-1: `trust_alpha` is right.
- P2-2: the `clip_enum` test default and the per-case enum stub are right.
- Every P3 is right.

What is left:
- The `gy_begin` re-entry refusal and the guard need their exact place and order (P2-1).
- The refusal's effect on a nested begin/end pair is not defined (P2-2).
- The walk and step 6 disagree for a dialog called outside a frame (P2-3).
- Some sentences replaced in r4 are still in the text (P3-1).

## The gy_begin re-entry change: every caller found

- **guicy.h `gy_frame`** (22145-22163): ends an open frame first (22148), then calls `gy_begin` (22161).
  Safe. It is the only `gy_begin` call in guicy.h.
- **W6 on the cut head** (w6.md 2.5):
  - `gy_frame`'s step 0 and step 1 end the current slot and the home before step 3's `gy_begin`. Safe.
  - `gy__kid_begin` calls `gy_begin` in the kid slot only when `begun != home frames`. A kid's frame always
    ends by `gy__kid_finish`, by `gy_frame`'s step 0, or by being dropped with its slot (`GY__BACK_UNBEGUN`).
    `gy__slot_new` zeroes a reused store. So the kid's own `in_frame` is 0 there. Safe, **provided the
    refusal comes before W6's first line `gy__multi_begin()`** (P2-1).
- **Tests and examples** (tests/*.inc, tests/gytest.c, examples/*.c, bench/**/*.c):
  - A scan of every function found no `gy_begin` reached with a frame open. It followed helper calls one level
    deep, and the `break`/`continue` hits are switch and inner-loop cases.
  - gytest's runner calls `gy_shutdown` after every kernel and on every failure (tests/gytest.c:1094, 1105,
    1111), which clears `in_frame`. A failing row's open frame therefore never reaches the next row.
  - Four functions call `gy_end` more often than `gy_begin`: h1 `t_w_open`, examples/benchscene.c:59,
    speed `t_speed_hover_app` and w4 `w4_ui`. Each is a `gy_frame` followed by `gy_end`, or a conditional early
    end, so none ends a frame that is not open.
  - **No existing row relies on the silent restart.**
- **R1** (bindings/rust/src/lib.rs):
  - `Gui::draw` (lib.rs:323) is `gy_begin`/`gy_end`, and `Gui::frame` is `gy_frame`.
  - An app that calls `frame()` and then `draw()` (the borrow checker allows it once the `Ui` is dropped)
    now has `draw`'s `gy_begin` refused. The closure then draws into the frame `gy_frame` began, and `draw`'s
    `gy_end` ends it. That is one frame, the same picture.
  - No R1 example or test mixes the two: hello.rs and orbit.rs use `draw` only on their off-screen `--shot`
    path. `pictures.rs` passes unchanged.
- **Outside GUICy:**
  - X:/bases' `gy_face.c` (bbb_kit) uses the documented attached loop (`gy_frames`, :481). Safe.
  - Its test-only `gy_shot_view` (:476) runs a whole frame from `WM_TIMER` (bbb_kit.c:1964). If a modal loop
    ever runs inside a GUICy frame there, that is exactly the nested pair of P2-2.
  - 3ddowns, voxup and pixelhunter call no `gy_begin`.

---

## P2

### P2-1. Where the three refusals sit, and in which order, is not said; the natural merge order with W6 puts them too late
- **Where:**
  - 3.3 "No frame inside `Show`" (`gy_begin`/`gy_end` "return at once", "one test of `md.on` at their top";
    the `in_frame` bullet);
  - 3.4 (the drop swap "right after the clock read");
  - section 10's `gy_begin` row;
  - w6.md's `gy_begin` row ("first line: `if (gy__nslots > 1) gy__multi_begin();`").
- **What is wrong:**
  - **The refusal must come before everything else in `gy_begin`.** The lines it would otherwise follow change
    the open frame:
    - `gy__dib` reallocates the frame's pixels on a pending resize (guicy.h:17886) while the open frame's
      `clips[0]` still has the old size (17975). `gy_end` then renders into the smaller buffer.
    - The attached `passes--` (17888) eats a pass.
    - W6's `gy__multi_begin` docks POP kids back (`gy__pop_back` frees slots) and runs `gy__win_keys`
      (`SetActiveWindow`, nested sends), on the stated assumption that "the kid [is] not mid-frame at this
      point".
  - **Placed after the hwnd check, the off-screen `gy_frame` test fails.** `gy_frame`'s `gy__dialogs` test is
    "first, before W6's step 0", but the spec does not say "before `if (!gy__c.hwnd) return 0;`"
    (guicy.h:22147). `f1_modal_guard` runs off screen (owner NULL) and expects `gy_frame()` to return 1 and
    `f1_frames_refused` +3. Placed after the hwnd check, it returns 0 and the count is +2.
  - **The order of the two `gy_begin` tests decides which counter moves.** Inside a dialog both `md.on` and
    `in_frame` are 1. If the `in_frame` test runs first, `f1_begin_nested` +1 and `f1_frames_refused` +2, so
    `f1_modal_guard`'s +3 fails.
- **Fix:**
  - Say: the first statements of `gy_begin` are `if (gy__c.md.on) {count; log; return;}`, then
    `if (gy__c.in_frame) {count; log; return;}`. They come before `gy__init`'s users, W6's `gy__multi_begin`,
    the clock read, the resize and `passes--`.
  - Put `gy_end`'s `md.on` test before line 18502's ready test and before G1's `gy__g1_ev('E')` (18504), so a
    refused end records no 'E'.
  - Put `gy_frame`'s `gy__dialogs` test before 22147.
  - Section 10's `gy_begin` row and w6.md's "first line" then read "after f1's two refusals".

### P2-2. A nested begin/end pair outside a dialog: the refused `gy_begin` is followed by a real `gy_end` that ends the caller's frame half-way, and the caller's own `gy_end` then runs a second time on no frame
- **Where:** 3.3's `in_frame` bullet ("An app that skipped one `gy_end` ... recovers at its next `gy_end` (one
  frame's picture is wrong, nothing is corrupted)"), README's "Changed in this version" line, and
  `f1_default_unchanged`'s r4 case.
- **What is wrong:**
  - **The spec covers only the sequential slip, not the case the belt is for.** The belt exists for a
    re-entrant pair: critic r3 P1-2's attached app whose paint or timer handler runs `gy_begin` ... `gy_end`
    from a modal loop inside a frame. That modal loop may be the app's own `MessageBoxW`, any non-GUICy dialog,
    or W6's nested activation sends. The spec only describes a sequential missing `gy_end`.
  - **What happens on 3d292b2 in the nested case:**
    - The inner `gy_begin` is refused, and the inner widgets land in the caller's frame (fine).
    - The inner `gy_end` is NOT refused (`md.on` is 0, and `gy_end` has no `in_frame` test:
      guicy.h:18500-18502). It ends the caller's frame half-way: the half frame is rendered and presented,
      `frames++`, `hcur` flips, and `pressed[]`, `kev` and `chars` are cleared (18635-18641). So a button drawn
      by the caller after the handler loses that frame's click.
    - On the W6 cut head the same `gy_end` runs `gy__kids_end`. That hides every OSWIN kid not begun yet this
      frame and **docks back every POP kid whose tile was not drawn yet** (`gy__pop_back(k, GY__BACK_IDLE)`).
      The user's pop-out window closes by itself.
    - The caller then keeps drawing with `in_frame` 0, and its own `gy_end` runs the whole end a second time:
      a second render and present, `frames` +2, `hcur` flipped back, and `gy__ovl_end`/`gy__settle` twice.
  - **The claim is therefore wrong for this case:** it is not "one frame's picture is wrong, nothing is
    corrupted". There is no memory corruption (the stacks are bounded and the table calls test `b->t`), but
    there is state loss.
- **Fix:**
  - (a) `gy_end` returns at once, counted and logged, when `gy__c.in_frame` is 0. This is one compare. It turns
    the caller's second end into a no-op. Every existing extra-`gy_end` caller found above runs with a frame
    open, so none changes; the builder repeats the grep on the cut head.
  - (b) Write the nested pair's effect in 3.3 and README: the inner end ends the caller's frame early, and the
    caller's later widgets go to no frame until its next `gy_begin`.
  - (c) Add a row case: `gy_begin`, a button, a nested `gy_begin`/button/`gy_end`, a button, `gy_end`. Assert
    no crash, `frames` +1 only, one present, and `f1_begin_nested` +1. Under W6, add the same with a popped
    tile drawn after the nested pair, and assert it is still popped.
  - Rejected alternative: a "refused begin" depth that makes the next `gy_end` a no-op. It breaks the
    sequential slip, because the frame would then never end.

### P2-3. A dialog called outside a frame: step 6 guards the caller, but the W6 walk guards only slots with `in_frame` 1
- **Where:**
  - 3.3 step 6 ("**The guard on**: `gy__c.md` zeroed, `md.on = 1`");
  - 3.3 "W6 (r3 ...)" ("sets `md.on` in each slot with `in_frame` 1 whose `md.on` is still 0 ... With one slot
    this is the calling context alone");
  - 1.2 ("it may be called inside a frame ... or outside one");
  - `f1_dialog_flow` ("no window ..., so `md.on` is set and cleared around `Show`");
  - `f1_dialog_no_com` (c) ("`md.on` 0 afterwards and the replay run once").
- **What is wrong:** the walk and step 6 give different answers for a call outside a frame.
  - Under the walk, a call outside a frame turns on no slot. Then nothing is guarded, nothing is replayed,
    `gy_wants_frame()` stays 1, and an attached app's handler draws full frames during `Show`.
  - Under step 6, the caller is guarded.
  - The rows do not say whether they call inside a frame, so either reading fails one of them.
- **Fix:** pick one and say it, e.g. "the walk always turns on the calling slot (whatever its `in_frame`), plus
  every other slot with `in_frame` 1". Then make the "with one slot" sentence match, and say in
  `f1_dialog_flow`/`f1_dialog_no_com` whether the call is inside a frame. Add one case outside a frame.

### P2-4. `f1_dib_decode`'s WIC-retry cases go through `gy_clip_image` in an off-screen row, where `gy_clip_image` never reaches the clipboard path
- **Where:** `f1_dib_decode` (5.1):
  - "the 8-bit one returns 0, and `gy_clip_image`'s WIC retry (with stubbed clipboard calls handing it as
    `CF_DIB`) gives the right pixels";
  - r2's "the 8-bit DIB through the WIC retry ... `bfOffBits = 14 + 40 + 1024`";
  - r4's "a `BI_RLE8` DIB ... reaches the WIC retry (not -1) and decodes right".
  - 3.5: "Off screen: a copy of `clip_img` into a new image".
- **What is wrong:**
  - The clipboard path needs `gy__c.hwnd`. `w_f1_clipboard` says so (guicy.h:4436) and is windowed for that
    reason.
  - Off screen, `gy_clip_image` reads `clip_img` and never calls `clip_open`, `clip_enum` or the retry. These
    three cases (one new in r4) cannot pass as placed.
  - The builder either moves them, or adds a window to an off-screen row (which `gy__desktop_ok` refuses on
    the Default desktop).
- **Fix:** factor the retry as its own internal function, e.g.
  `gy__dib_wic(const void *dib, size_t n, uint32_t **px, int *w, int *h, char *err, int cap)`. It builds the
  14-byte header and calls WIC, with no clipboard call. Test it off screen in `f1_dib_decode`, and keep one
  end-to-end retry case (8-bit, RLE8) in `w_f1_clipboard`.

---

## P3

1. **Text replaced in r4 is still in the spec** (round 3's P3-9 kind: delete, don't leave both):
   - `w_f1_clipboard` still opens with "the W3 stub set plus `clip_has` stubbed. Copy: the stub log 'oesc'"
     before the r4 sentence that says "oessc".
   - `f1_dib_decode` keeps r3's "a width x height whose `stride * |h|` passes 2^32 ... accepted only with a block
     that big" before r4 withdraws it, and r2's single "decodes transparent" before r4's two-value case.
   - 3.3's "**W6.**" paragraph (lines 744-747) still says "a dialog called in one window's frame guards that
     window only" and "Q81 asks whether to disable them too". Both are superseded by the walk and by Q81's
     answer.
   - Rule 6 says "(W3's set plus `clip_has`)" and lacks `clip_enum`.
2. **"No real clipboard call is ever one stub away in a test" (2.3) overstates.**
   - W3's `clip_open`, `clip_close`, `clip_empty`, `clip_get` and `clip_set` start as the real
     `OpenClipboard` ... `SetClipboardData` in every build (guicy.h:1731-1733).
   - So a windowed row that reaches `gy_clip_image_set` or `gy_table_copy` without installing the W3 stubs
     would `EmptyClipboard` the user's clipboard (gytest's desktop shares the window station).
   - No f1 row does that as written; `w_f1_clipboard` and `w_f1_clip_synth` install stubs.
   - Either give `clip_open` a test default answering FALSE (every row that wants it stubs it already), or
     reword the sentence.
3. **3.3 step 1:**
   - "Also refuse or, with a window, when called off the window's thread" is garbled.
   - Do the thread check **before** reading `gy__dialogs`, so a wrong-thread call never reads a UI-only static.
   - Off screen there is no thread check at all. A worker that breaks the UI-thread contract can race the
     count, and a count stuck above 0 makes every later dialog -4 and `gy_frame` return 1 without pumping.
     Say the contract next to the count.
4. **`gy__dialogs` is a file static that `gy_shutdown`'s `memset(&gy__c, ..)` (guicy.h:22223) does not
   touch.** Have `gy__test_f1_reset` check it, log it with the previous test's name and zero it, as it does
   for an open guard.
5. **The `f1_modal_guard` r4 case:**
   - `gy_row` does not push a layout (guicy.h:3800-3808, it sets the current layout's widths); use
     `gy_panel_begin` or `gy_scroll_begin` for "a layout push".
   - `gy_table_begin` is "refused as nested" (`b->nested` +1) only when a table is already open
     (guicy.h:22831, 22849). So the row must call the dialog from inside an open table, or the fake's
     `gy_table_begin` opens a real table in the caller's frame.
   - "Its `gy_end` restores `nlay`/`id_depth` as it does today" is half right: `gy_end` drops `nlay` to 1
     (18518) but restores `id_depth` only for an open table (18508). A leaked `gy_id_push` lasts until the next
     `gy_begin` (17979), so the caller's widgets after the dialog get shifted ids in that frame.
6. **1.2 does not say what `buf` holds after -1 and -4** (-2 and -3 say "", a cancel says unchanged).
7. **A compressed DIB with `biSizeImage` 0 "is -1"** (`f1_dib_decode`, r4): say whether
   `gy__dib_decode` itself returns -1 (it has `n`, so it can) or the retry refuses it. The row calls the
   decoder.
8. **`gy_shutdown` (or `gy_ctx_free` of a context outside its frame) called from a handler during `Show`:**
   f1's teardown releases `gy__com.wic` and calls `CoUninitialize` while the dialog object is alive on the
   stack, and `gy__dialog` then reads a zeroed `gy__c`. Refuse both while `gy__dialogs > 0` (with the reason),
   or say it is an app bug.
9. **"Logged once" for `f1_begin_nested`:** say once per what (per context until the next successful
   `gy_begin`, per process?). `f1_default_unchanged` counts one line.
10. **`gy__dialogs` is "raised before `Show`".** The calls before it run on an STA thread and can pump
    messages before either the count or the guard is up: `co_create`, `SHCreateItemFromParsingName`/`SetFolder`
    on a `\\server` start path. A handler can then open a second dialog. Raise the count (and turn the guard
    on) right after step 1's checks, and lower both at the one exit.
11. **The -3 path:** step 7 writes paths with `gy__u8_out` into `buf`, but the choice must be kept even when
    `cap` is too small. Say that the UTF-8 result is built into `file_last` first and then copied to `buf` (or
    `buf` emptied), so the builder does not convert twice or keep a truncated result.

---

## Checked and found right (no change)

- **`GY_FILE_TOO_SMALL`/`GY_FILE_BUSY`:**
  - The enum values are unique.
  - R1's `FileAnswer` maps -1/-2/-4 to errors and fetches only on -3.
  - `f1_dialog_flow` proves that a kept older result is never returned after -1, -2 or -4.
  - `gy_file_result` uses -3 for its own short cap.
- **The walk:**
  - It records its own slots in a local list (at most 8), re-reads them through `gy__ctx_of` after `Show`,
    and skips slots already on.
  - The two-dialog `f1_w6` case asserts A's `md` byte-equal and one replay.
- **`trust_alpha`:** it is threaded through `gy__dib_decode`'s signature (2.5), set from the same `clip_enum`
  walk (3.5), and both rewritten rows use it.
- **`clip_enum`:**
  - Its test default answers 0, and `w_f1_clipboard` and `w_f1_clip_synth` stub the order per case.
  - With enum 0 the rule falls back to `CF_DIB`, which is right.
- **Screen:**
  - No test can show a window on the user's screen: windowed rows run on gytest's desktop, f1lazy's window is
    message-only, `co_create` refuses both dialog classes in every test build, and demo `--shot` is off
    screen (demo.c:1261).
- **Clipboard:**
  - No f1 row touches the real clipboard; see P3-2 for the safety-net wording.
- **Imports:** r4 adds no OS call. `gy__dialogs`, the counters and `GY__MODULE_PIN` are data, and the import
  table stays kernel32, user32 and gdi32 under rule (c)'s list.
- **Variants:**
  - default, gcc (`-Werror`), `GUICY_NO_CRT` (no new library call), `GUICY_NO_OVERLAY`, `GUICY_TILING_FULL`
    and `GUICY_GPU` are each covered in 4.4 and 7.1.
  - The `gy_begin` change is in every build but tested only where f1 rows run (not `gytest_nofb`), which is
    acceptable because it is the same code.
