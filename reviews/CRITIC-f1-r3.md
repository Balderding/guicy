# Critic round 3: plans/f1.md revision 3 (spec/f1 at 96701b1)

Read-only review. Every `guicy.h:N` is main 3d292b2's line (the worktree's guicy.h). Nothing was built or run.

Counts: **P1 2, P2 2, P3 11.**

**Round 2's fixes:** P1-2, P2-1, P2-2, P2-3, P2-5, P2-6 (in itself), P2-7, P2-8 and every P3 hold as written; the
stale-text sweep of P2-1 is clean (no ole32 through `gy__dll_fn`, no desktop check anywhere). Three fixes open new
holes: P2-6's size call misreads a kept result (P1-1 below); P2-4's slot walk breaks with a second dialog (P1-2
below); P2-9's marker is not carried into the decoder or its tests (P2-1 below), and its new `clip_enum` member
has a real test default (P2-2 below).

**The P1-1 contract (documented app bug) is safe against corruption on 3d292b2:** every stack a stray widget
pushes is bounded (`nlay` < 24 at guicy.h:3880, `id_depth` < 32 at 3750, `nclips` < 256 at 2968 and 5159), a
second `gy_table_begin` inside the open table is refused and counted (`b->nested`, guicy.h:22831 and 22849), and the
arena returns NULL when full. A widget drawn after a refused `gy_begin` only adds draws and hit tests to the
caller's frame, with duplicate ids: a wrong picture, no overwrite. The contract stops being safe only where the
guard itself is lost (P1-2), because `gy_begin` then runs for real on an open frame.

---

## P1

### P1-1. `gy_file_result_size()` after a real error returns the size of an OLDER kept result, so R1 hands back the previous dialog's paths as the user's new choice
- **Where:** 1.2 header of `gy_file_result_size` ("After a -1 from a dialog: nonzero means 'cap was too small', 0
  means a real error") and of `gy_file_result` ("a cancel or an error keeps it"); 3.3 step 7; 5.7 R1 item 2;
  `f1_dialog_flow` ("after a `Show` failure -1 **with nothing kept**, it is 0").
- **What is wrong:** the two rules contradict each other. Dialog 1 returns "X:\a.png", which is kept. Dialog 2 then
  fails with -1 for a real reason: `Show` E_FAIL, a bad filter, "a dialog is already open", or the off-thread
  refusal. `file_last` still holds dialog 1's result (an error keeps it), so `gy_file_result_size()` is nonzero.
  R1 (and any C app that follows the header) reads that as "too small", fetches, and returns
  `Paths(["X:\a.png"])` for dialog 2. A failed `gy_file_save` then makes the app overwrite the file chosen last
  time. The test row avoids exactly this case ("with nothing kept").
- **Fix:** keep a per-context flag `file_short`, set only when the last dialog call ended in "cap too small" and
  cleared at the start of every dialog call. `gy_file_result_size()` returns the size only while it is set, and 0
  otherwise. `gy_file_result` keeps its own lifetime. Or give "too small" its own return, `GY_FILE_TOO_SMALL`
  (-3). Add the case to `f1_dialog_flow`: open succeeds and is kept; a second open with `Show` E_FAIL gives -1 and
  `gy_file_result_size()` 0; the same after a filter error and after the nested refusal.

### P1-2. A second dialog opened from another, still enabled GUICy window wipes and then ends the first dialog's guard; the first window's frame can then be re-begun under itself
- **Where:** 3.3 "W6 (r3, critic r2 P2-4)" ("sets `md.on` in each slot with `in_frame` 1 (zeroing its other `md`
  fields) ... after `Show` walks them again ... to clear `md.on` and run each slot's replay"); 3.3 step 1 (refuses
  only when `gy__c.md.on` is set **in this context**); Q81 (other windows stay enabled).
- **What is wrong:** take an attached app with two GUICy contexts, A and B, that renders each window from its own
  handler. This is allowed: w6.md section 9 says such an app runs its own loop over its contexts. A opens a
  dialog, so A's `md.on` is 1. B is not disabled (Q81) and is not in a frame, so its handler runs a full frame,
  and a click there calls `gy_file_open`. Step 1 checks only B's `md.on`, which is 0. The walk then:
  1. finds A with `in_frame` 1 and **zeroes A's `md`**, so A's put-aside focus, DPI and setting changes are lost;
  2. after B's `Show`, clears `md.on` in A and runs A's replay, while A's own `Show` is still on the stack.
  From then on A is unguarded inside its open frame, which is round 1's half-frame change. Also,
  `gy_wants_frame()` for A is 1 again, so A's paint or timer handler calls `gy_begin` on A's open frame. 3d292b2's
  `gy_begin` has no re-entry check (guicy.h:17882-17983), so it resets the arena and stacks that A's caller
  still uses: corruption.
- **Fix:**
  - Make "a GUICy dialog is open" process-wide: a file-scope count, UI thread only. Step 1 refuses any dialog
    while it is nonzero, with -1 and "a dialog is already open".
  - Make the walk set and clear only the slots it turned on itself (skip a slot whose `md.on` is already 1).
  - Cheap belt and braces: `gy_begin` refuses (and logs) when `gy__c.in_frame` is already 1, whatever `md` says.
    This one compare makes the P1-1 contract hold even if a guard is ever lost.
  - Add an `f1_w6` case: a dialog from slot A, a fake `Show` that runs a frame of slot B which calls
    `gy_file_open`. The result is -1, A's `md` is unchanged, and A's replay runs once, after A's `Show`.

---

## P2

### P2-1. The `"GUICy.alpha"` marker never reaches `gy__dib_decode`, and two r2 test cases now contradict the r3 rule
- **Where:** 2.5 `gy__dib_decode(const void *p, size_t n, int *w, int *h, uint32_t **px)` ("Pure (no OS call), so
  tests feed it bytes"); 3.5 Alpha; `f1_dib_decode` ("r2 (critic P2-7): a V5 DIB with alpha mask `0xFF000000` and
  every alpha 0 decodes transparent"); `f1_dib_encode` ("decode(encode(x)) gives x back exactly ... the all-0
  picture included").
- **What is wrong:** under r3 the "all alpha 0 means opaque" exception depends on clipboard state (the marker). The
  pure decoder has no input that carries it. As written:
  - `f1_dib_decode`'s P2-7 case must fail: no marker, so the picture is opaque.
  - `f1_dib_encode`'s all-0 round trip must fail too: the fully transparent picture decodes opaque.
  - Alternatively, the builder threads a hidden global into a function the spec calls pure.
- **Fix:** add `int trust_alpha` to `gy__dib_decode`. `gy_clip_image` passes 1 only when the marker is present.
  Then rewrite the two cases:
  - `f1_dib_decode`: the V5 with every alpha 0 is transparent with `trust_alpha` 1 and opaque with 0.
  - `f1_dib_encode`: decode(encode(x)) uses `trust_alpha` 1, plus one all-0 case with 0, which comes out opaque.

### P2-2. `clip_enum` (real `EnumClipboardFormats`) is a real test default, and `w_f1_clipboard` does not stub it, so its paste-order expectations cannot hold
- **Where:** 2.3 ("Every other member is real": only `co_create`, `drop_accept` and `clip_has` get test defaults);
  `w_f1_clipboard` ("the W3 stub set plus `clip_has` stubbed ... without `"PNG"`, `CF_DIBV5`"); 3.5 (the order
  rule); rule 6.
- **What is wrong:**
  - In `w_f1_clipboard`, `clip_open` is a stub, so the real clipboard is not open on that thread. The real
    `EnumClipboardFormats` therefore returns 0 with `ERROR_CLIPBOARD_NOT_OPEN`, and by 3.5's rule GUICy reads
    `CF_DIB`. The row expects `CF_DIBV5`, so it fails, or the builder "fixes" the rule.
  - The default also leaves a real clipboard read one stub change away. The clipboard belongs to the window
    station, so gytest's own desktop shares it with the user. Rule 6 wants every clipboard call stubbed.
  - The row's expected stub log "oesc" is stale: r3's copy adds a second `clip_set`, for the marker, so it is
    "oessc".
  - 3.5 does not say how the marker's presence is read: through `clip_has` (stubbed FALSE by default) or in the
    `clip_enum` walk.
- **Fix:**
  - Give `clip_enum` a test default that answers 0 (no formats), as `clip_has` has.
  - Give `w_f1_clipboard` an enum stub whose order matches each case (`"PNG"`, `CF_DIBV5`, `CF_DIB`).
  - Correct the log to "oessc".
  - Say that the marker is detected in the same `clip_enum` walk.

---

## P3

1. **`gy_frame` returning 1 while a dialog is open** invites the documented `while (gy_frame()) ui();` body to draw
   widgets, which the same section calls an app bug. Say that the 1 is for loop shape only. Under W6, `gy_frame`'s
   step 0 and step 1 (w6.md, `gy_frame` row) move to the home h, so the `md.on` test must be on h (or "any slot")
   before step 0 runs `gy_end`, not only on the current kid.
2. **The contract's safety is argued, not tested.** Add one `f1_modal_guard` case that draws a button, a
   `gy_table_begin` (refused as nested), a layout push and an id push inside the refused frame. It asserts no
   crash, the stack depths back to the caller's values, and the caller's frame ends. That proves the "wrong
   picture only" claim on the cut head.
3. **RLE (`BI_RLE8/4`) and `BI_JPEG`/`BI_PNG` DIBs** are smaller than `off + stride * |h|`, so 3.5's one size check
   returns -1 before the WIC retry, although 3.5 says "RLE pictures still paste". Apply the stride check only to
   `BI_RGB`/`BI_BITFIELDS`. For the others, take `biSizeImage` (at most `GlobalSize - off`) for the retry's
   `bfSize`.
4. **`f1_dib_decode`'s "a width x height whose `stride * |h|` passes 2^32 in 32 bits"** cannot happen within the
   16384 limit: the largest case is 16384 x 4 x 16384, which is 2^30. The case also asks for a 1 GiB guard-page
   block per kernel. Drop it, or make it a header claiming 16384 x 16384 in a small block (-1).
5. **o1's miss hook** (o1.md 2A.2: bit 0 is "`GetModuleHandleW(L"advapi32.dll")`") and its `o1_dll_lazy` counts
   need rewording for the pin (bit 0 now means `GetModuleHandleExW`). `GET_MODULE_HANDLE_EX_FLAG_PIN` is a macro,
   so say whether to use it under `#ifndef` (value 0x1) or as a `GY__` name, as 2.4 does for the others.
6. **The ole32 load can be counted twice.** Two workers that both miss `GetModuleHandleExW` both call
   `LoadLibraryExW` and both count a load. That breaks `f1_wic_formats`' "never above 1 over the whole run" when
   `f1_pixels_threads` runs first or alone. Count a load only for the thread whose
   `InterlockedCompareExchangePointer` won, or allow 2 there.
7. **Stale numbers:**
   - Section 10 says "eleven members"; 2.3 lists 13.
   - 1.5's parenthetical list of the 22 functions leaves out `gy_file_result` and `gy_file_result_size`.
   - Section 6 says "20 functions".
8. **2.5 `gy__wic_factory`** still ends "on a worker: a new one in `*made`" in the `own` 0 branch. That branch is
   UI-thread only now, so drop the clause.
9. **`f1_drop`'s row** still carries revision 2's sentence "`gy_drop_accept(0)` then a drop: `drop_finish`
   called, nothing seen" before the r3 sentence that withdraws it. Delete it rather than leave both.
10. **The `finish_ok` drop** (3.4): say whether the message is then "taken" (`*res` 0, return 1) or "not taken".
    `w_f1_drop` should assert the one chosen.
11. **The marker copy:**
    - If `clip_set(CF_DIBV5)` succeeds and the marker's `clip_set` fails, a transparent copy pastes back
      opaque. Say that this is accepted, or make the copy return 0.
    - "An empty 1-byte block" is self-contradictory; say "a 1-byte block (content unused)".
    - `w_f1_clip_synth` (b)'s "test hook" that switches the order rule off is unnamed.

---

## Checked and found right (no change)

- The typed constants: `((HRESULT)0x80010106L)`, `((int)0x80058000)`, `((DWORD)..u)`, `((UINT)17)` and
  `(unsigned)hr` raise no `-Wsign-compare`, `-Woverflow` or `-Wformat` warning under gcc `-Wall -Wextra -Werror`
  (explicit casts never warn). f1abi's like-with-like compares are sound.
- `__atomic_load_n(.., __ATOMIC_ACQUIRE)` is a builtin in gcc and clang, as `gy_wake` already uses it
  (guicy.h:22138). It needs no libatomic for a pointer on x86 or x64, so `GUICY_NO_CRT` adds no import.
  `InterlockedCompareExchangePointer` is an intrinsic or kernel32.
- The import table: every new name (`GetModuleHandleExW`, `GetFullPathNameW`, `GetFileAttributesW`,
  `EnumClipboardFormats`, `RegisterClipboardFormatW`, `GetWindowThreadProcessId`, `GlobalSize`, `HeapReAlloc`) is
  in kernel32 or user32, and rule (c) lists them. ole32 and shell32 are reached only through `GetProcAddress`.
- The `biClrUsed` bound and the 64-bit `off + stride * |h|` close round 2's wrap. The retry's `bfOffBits` and
  `bfSize` are refused over 2^31.
- `drop.finish_ok` gives the off-screen and the GUICy-window cases one testable meaning. `f1_default_unchanged`
  now reaches `WM_DROPFILES` through `gy__handle(NULL, ..)` with no `gy_attach` (P1-2 holds).
- No test shows a window on the user's desktop: the windowed rows run on gytest's desktop, f1lazy's window is
  message-only, and dialogs are refused in `co_create`. The one real-clipboard exposure is P2-2's default.
- The format-order rule reads a placed `CF_DIBV5` and a synthesized `CF_DIB` correctly, whether Windows lists a
  synthesized format right after its source or at the end of the list.
