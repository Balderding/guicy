# Critic round 2: plans/f1.md revision 2 (spec/f1 at f8e8a20)

Read-only review. Every `guicy.h:N` is main 3d292b2's line (the worktree's guicy.h). Nothing was built or run.

Counts: **P1 2, P2 9, P3 14.**

**Round 1's fixes:** P1-2, P1-3 and P2-2 to P2-11, P2-13 to P2-15 hold as written. Four fixes are incomplete:
- P1-1: rule 2 in section 7 still tells the builder to refuse on the Default desktop (P2-1 below), and a new off-screen row needs `gy_attach` on the Default desktop (P1-2 below).
- P2-1: stale text in 3.1, 4.5, 6, 10 and rule 11 still sends ole32 through `gy__dll_fn` (P2-1 below).
- P2-12: the refusal it adds does not protect the open frame (P1-1 below).
- P1-3: the names are fixed, but the constants' C types are not given, and gcc `-Werror` fails on them (P2-7 below).

---

## P1

### P1-1. A refused `gy_begin` does not stop the app's widgets: they run inside the caller's open frame
- **Where:** 3.3 "No frame inside `Show`"; 1.2 header; `f1_modal_guard` (P2-12 case).
- **What is wrong:** `gy_begin` and `gy_end` are `void` (guicy.h:164-165). Every app that draws from a handler writes `gy_begin(); ui(); gy_end();` (examples/demo.c:1272ff is the house pattern). When `gy_begin` returns at once, `ui()` still runs. Each widget then pushes layouts, ids, instances and hit tests into the caller's half-built frame (`in_frame` 1, guicy.h:17983). The same ids are drawn twice in one frame, and the layout stack grows under the caller. The refusal only moves the corruption from `gy_begin`'s reset to the widgets' appends.
- **The test cannot pass:** `f1_modal_guard` says "the fake `Show` calls `gy_begin`, draws a button, calls `gy_end` ... the caller's frame (its arena use, `nlay`, `GY__TB`, instance count) byte-equal". The button's draw changes exactly those.
- **`gy_frame` is not specified either:** `gy_frame` returns `int`, and 0 means "the window was closed" (guicy.h:133). "Returns at once" does not say which value. If it returns 0, a `while (gy_frame())` loop ends the app.
- **Fix:** give the refused frame a defined effect:
  - (a) While `md.on`, `gy_wants_frame()` returns 0 (guicy.h:22085). Attached apps that gate on it then draw nothing.
  - (b) A refused `gy_begin` sets a per-context "dead frame" flag that the widget prologue (the id/layout entry every widget goes through) tests, so widgets do nothing until the matching refused `gy_end`.
  - Or say plainly that widgets drawn after a refused `gy_begin` are an app bug, and keep the test to "`gy_begin`/`gy_end` change nothing" without a widget in between.
  - Give `gy_frame`'s value while `md.on` (1, with no `gy_begin`).

### P1-2. `f1_default_unchanged`'s attached case cannot run off screen
- **Where:** 5.1 `f1_default_unchanged` (r2, P1-2 part: "an attached context (a message-only window from the test) ... a fake `WM_DROPFILES` through `gy_event` ... the app's own handler (the test's window procedure) receives the message").
- **What is wrong:** this is the same trap as round 1's P1-1. In a `GUICY_TESTS` build, `gy_attach` returns 0 on the Default desktop (guicy.h:22061 calls `gy__desktop_ok`, guicy.h:22048-22057). Off-screen rows run on Default (tests/gytest.c:915-947). The attach fails, `gy_event` returns 0 for any message (`!gy__c.ready || hwnd != gy__c.hwnd`, guicy.h:22079), and the row either fails or "passes" without ever reaching the new `WM_DROPFILES` case. "The app's own handler receives the message" also needs a real window procedure and a `SendMessageW`, which is windowed-row territory.
- **Fix:** move this case to `w_f1_drop` (it already has an attach on the test desktop: drops off, `SendMessageW(WM_DROPFILES)`, the window procedure gets it, stubs +0). Or, off screen, call `gy__handle(NULL, WM_DROPFILES, ..)` with `drop.accept` 0 and assert "not taken, stubs +0" without `gy_attach`.

---

## P2

### P2-1. Stale revision-1 text contradicts the P2-1 and P1-1 fixes
- **Where:** 3.1 first bullet; 4.5 first sentences; 2.3's code comment; section 6; section 10; rule 11; rule 2.
- **What is wrong:**
  - 3.1 still says "`gy__dll_fn` id table gains the nine ids of 2.3 (ole32: `CoInitializeEx`, ...)", with miss bit 3 for "ole32 lookups" through it. 2.3 now says only the five shell32 ids go there.
  - 4.5 opens with "`gy_pixels_load` on a worker calls `gy__dll_fn`, so the cache needs care".
  - 2.3's code comment reads `/* CoInitializeEx (ole32, gy__dll_fn) */`.
  - Section 6 says "nine `gy__dll_fn` ids". Section 10's table says "nine ids, two DLLs, two miss bits".
  - Rule 11 says "ole32 and shell32 only through `gy__dll_fn` (or `gy__ole_fn` on workers)", which allows the UI thread to put ole32 into `gy__fns[]`.
  - Rule 2, one of the rules "every build agent copies", still says "the dialog refuses the Default desktop". That is round 1's P1-1 bug restored.
- **Fix:** make every one of these say: ole32 (4 functions) only through `gy__ole_fn` on every thread; `gy__dll_fn` gains 5 shell32 ids and one DLL; no desktop check in `gy__dialog`.

### P2-2. `gy__wic_factory` reads `gy__com`, so `gy_pixels_load` on the UI thread can cache a factory from a torn-down apartment
- **Where:** 2.5 `gy__wic_factory` ("on the UI thread: ... the cached `gy__com.wic`; on a worker: a new one"); 3.2 (`gy_pixels_load` "reads and writes no context and no `gy__com` field", "any thread ..., the UI thread included").
- **What is wrong:** the two sentences disagree. If the function picks the cache by thread, `gy_pixels_load` on the UI thread before any `gy_image_load` goes like this:
  1. `co_init(MTA)` returns S_OK, so `owe` is 1.
  2. The factory is made and cached in `gy__com.wic`.
  3. `co_uninit` tears that apartment down.
  4. A later `gy_image_load` makes the thread STA and calls through the cached pointer from the dead apartment.
- **Fix:** give `gy__wic_factory` an explicit argument (`own`: always make a new one into `*made`). `gy_pixels_load*` always passes it and never reads `ui_tid`, `ui_init` or `wic`. Add an `f1_com_init` case: `gy_pixels_load_mem` first on the UI thread, then `gy_image_load_mem`. `gy__com.wic` is NULL after the first call, and the second call makes its own factory.

### P2-3. `gy__ole_fn` and `gy__dll_fn` hold no reference on a module found by `GetModuleHandleW`
- **Where:** 4.5 (`GetModuleHandleW(L"ole32.dll")` / `LoadLibraryExW`); 3.1 ("nothing is ever freed"); shell32 through o1's `gy__dll_fn`.
- **What is wrong:** `GetModuleHandleW` does not raise the module's reference count. Suppose ole32 or shell32 was loaded at that moment only by some other component, for example a plugin or an audio library the app `LoadLibrary`'d. When that component does `FreeLibrary`, the DLL unloads. GUICy's cached `CoCreateInstance` or `DragQueryFileW` pointers then point into freed memory, and the next call crashes. shell32 in particular is often loaded and freed dynamically. "Nothing is ever freed" is true of GUICy's own references, but GUICy may hold none.
- **Fix:** always take GUICy's own reference. Either `LoadLibraryExW(.., LOAD_LIBRARY_SEARCH_SYSTEM32)` even when the module is already there (it returns the same handle and adds a count, never freed), or `GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, ..)`. Count a "GUICy load" only when `GetModuleHandleW` was NULL before, so f1lazy and `gy__test_dll_loads` keep their meaning.
- **Also:** the plain read of `gy__ole_any[i]` on a worker is a C data race. Read it with `__atomic_load_n(.., __ATOMIC_ACQUIRE)` as `gy_wake` does (guicy.h:22138).

### P2-4. W6: a dialog opened inside a kid scope guards only the kid, while the home's frame is open and its window enabled
- **Where:** 3.3 "W6" and "No frame inside `Show`" ("per context, so another window's frame still runs"); Q81.
- **What is wrong:** under W6, a kid's frame runs nested inside the home's frame (w6.md 2.5, `gy__kid_begin` / `gy__kid_finish`). A button in a kid window that calls `gy_file_open` therefore sets `md.on` in the kid only, and passes the kid's hwnd as the owner, so Windows disables only the kid. The home window stays enabled and its frame stays open. Its clicks, focus, DPI and setting messages reach the home's `gy__handle` unguarded in the middle of the home's frame: the very half-frame change of round 1 that the guard exists to stop. An attached app's `gy_begin` for the home is not refused either. `f1_w6` only tests a dialog opened in the home's frame.
- **Fix:** turn the guard on (and refuse `gy_begin`) for every context whose frame is open when the dialog starts: the current context and its home, or every slot with `in_frame`. Or refuse `gy_file_*` inside a kid scope with a reason. Add the case to `f1_w6`.

### P2-5. The `f1_drop` row contradicts 3.4 about a drop that arrives after `gy_drop_accept(0)`, and "shell32 already loaded" has no test-build meaning
- **Where:** 5.1 `f1_drop` ("`gy_drop_accept(0)` then a drop: `drop_finish` called, nothing seen" and, in the same row, "drops off on a GUICy-made context: the message is not taken and the handle untouched (stubs +0)"); 3.4 ("finished by GUICy only on a window GUICy made ... and only when shell32 is already loaded").
- **What is wrong:** the row is off screen. `gy_drop_accept` there only stores flags and loads nothing, so by 3.4 the late drop is *not* finished, and the first sentence must fail. In a `GUICY_TESTS` build the `drop_*` members are stubs, so "shell32 loaded" (`gy__dll_fn`'s module slot) is unrelated to whether the stub can be called. The builder cannot tell which behaviour to write.
- **Fix:** define the test as a flag in the context, for example `drop.finish_ok`, set when a `drop_accept(hwnd, TRUE)` was made on a GUICy-made window. Write the row as two cases with opposite expectations: off screen, stubs +0; a GUICy-made window that had drops on, `drop_finish` +1. The second case belongs in `w_f1_drop`.

### P2-6. The bytes a too-small `cap` needs come only as text, and -1 also means "the dialog failed"
- **Where:** 1.2 (`gy_file_open` -1 "names the bytes needed"; `gy_file_result` "-1 when cap is still too small (the bytes needed named again)"); 5.7 (R1 "on -1 naming the bytes needed the wrapper grows its buffer").
- **What is wrong:** a C app or R1 has to parse `gy_last_error` to learn both that the buffer was too small (rather than `Show` failing, also -1) and how big it must be. That is fragile. The Rust wrapper would need a text parser for an error string, and the string could change.
- **Fix:** let `gy_file_result(NULL, 0)` (or any too-small `cap`) return the bytes needed as a positive number, with -1 only when nothing is kept. Or add `gy_file_result_size()`. R1 then calls it after any -1 from a dialog: a nonzero size means "too small, fetch", and 0 means "a real error". Say this in `f1_dialog_flow`.

### P2-7. The `GY__` constants have no C type, and gcc `-Wall -Wextra -Werror` fails on them
- **Where:** 2.4 (`GY__HR_* 0x8001...`, `GY__SIGDN_FILESYSPATH 0x80058000`); 5.5 f1abi ("every `GY__` constant equal to its SDK name"); 3.3 step 2 ("the HRESULT through `gy__fmt`'s `%08X`").
- **What is wrong:**
  - A bare `0x80010106` is `unsigned int`, while `HRESULT` is a signed `long`. `hr == GY__HR_CHANGED_MODE` is a signed/unsigned compare whose unsigned constant does not fit the signed type, so `-Wsign-compare` (in `-Wextra`, C mode) warns.
  - f1abi's `GY__SIGDN_FILESYSPATH == SIGDN_FILESYSPATH` compares an unsigned constant with an `int` enum, which warns the same way.
  - Passing `0x80058000` to an `int`-typed SIGDN parameter gives gcc's `-Woverflow` ("conversion changes value"). MinGW writes `(int)0x80058000` for exactly this reason.
  - Passing an `HRESULT` to `%08X` trips `-Wformat`, because `gy__fmt` carries `GY__PRINTF` (guicy.h:3278).
  - With `-Werror` (build.cmd:30, 77, 105 and the examples), the gcc objects and f1abi fail to build.
- **Fix:** write the types in 2.4:
  - `#define GY__HR_CHANGED_MODE ((HRESULT)0x80010106L)` and the same for the others;
  - `GY__SIGDN_FILESYSPATH ((int)0x80058000)`, or type the vtable parameter as `DWORD`;
  - `(unsigned)hr` for `%08X`;
  - f1abi compares like with like.

### P2-8. The DIB offset formula trusts `biClrUsed`, so a corrupt clipboard DIB can overflow it
- **Where:** 3.5 `gy__dib_decode` (`off = hsize + masks + colours * 4`, `colours = biClrUsed`; the size check `GlobalSize >= off + stride * |h|`).
- **What is wrong:** clipboard data comes from any program. With `biClrUsed` near 2^30 to 2^32, `colours * 4` wraps a 32-bit int, or the sum wraps. The size check can then pass with a small `off`, or a negative one, and the reader walks off the block. Only width and height are bounded (1..16384).
- **Fix:**
  - Bound `biClrUsed` first: at most `1 << bpp` for bpp <= 8, and at most 256 (or refuse anything larger) otherwise.
  - Compute `off` and `off + stride * |h|` in 64 bits.
  - Use the same values for the WIC retry's `bfOffBits` and `bfSize`.
  - Add a DIB with `biClrUsed` 0xFFFFFFFF to `f1_dib_decode`: it returns -1.

### P2-9. A Windows-synthesized `CF_DIBV5` may carry an alpha mask over zero alpha bytes (unverified)
- **Where:** 3.5 paste order (`CF_DIBV5` before `CF_DIB`) together with r2's rule "a header with an alpha mask is taken at its word"; risk 10; 7.3 manual checks.
- **What is wrong:** most programs (and the PrintScreen key's `CF_BITMAP`) put a DIB or bitmap whose alpha bytes are 0, and Windows synthesizes `CF_DIBV5` from it. If that synthesized V5 says `BI_BITFIELDS` with `bV5AlphaMask` 0xFF000000 (other toolkits have reported wrong alpha in synthesized V5), r2's rule pastes the screenshot **fully transparent**, and before r2 it was opaque. No test sees this, because the stubs hand made-up blocks. The manual check (Win+Shift+S) does not see it either, because the Snipping Tool also offers `"PNG"`, which is read first.
- **Fix:**
  - Add a manual check: the PrintScreen key with no snipping tool (or Paint's Copy), then "Paste picture".
  - Make the rule safe without that check. Keep "all 0 means opaque" for every DIB, unless GUICy itself wrote it: GUICy's copy also puts a registered marker format, say `L"GUICy.alpha"`, with an empty block. Or read `CF_DIB` before a V5 that `EnumClipboardFormats` lists after `CF_DIB`/`CF_BITMAP`, because synthesized formats come after the placed ones.

---

## P3

1. **4.1** still says "`gy__drop_take` writes the mouse through `gy_input_mouse`". After r2's P2-10 fix, `gy_begin`'s swap does that.
2. **`file_last`** is freed "by `gy_shutdown`", but 3.1 frees only "each context's drop blocks and picture clipboard" where W6 frees per-context memory. A W6 `gy_ctx_free` leaks it. Add it there.
3. **`gy_file_result`'s header** says "kept until the next dialog". The test says "after a cancel the previous result stays", and 3.3 step 7 says "replaced by the next dialog that returns paths". Pick one wording, and use it in the header.
4. **`gy_list`** returns `GY_TABLE_COPY` even when its own `gy_table_copy` failed (the clipboard was busy), and the header says this tells the app "a copy happened". Return the bit only on success, or say so. Also, `gy_table_copy(.., GY_COPY_HEADER)` on a list (`cols` NULL) must not read `t->cols[k].label`. Say that a list has no header line.
5. **5.6 rule (c)'s expected names** leave out `GetFullPathNameW` (kernel32, from 2.5) and `GetWindowThreadProcessId` (user32, from 3.3 step 1). Neither is in guicy.h today.
6. **`gy__clip_get` with a window** still falls back to the private off-screen copy when `clip_open` fails (guicy.h:4466 falls through to 4482). So `gy_clip_text` can return a stale private copy, or "", with no error while the clipboard is busy. With a window, return "" and set the "in use" reason.
7. **The edit boxes' Ctrl+X** removes the selected text even when `gy__clip_set` now returns 0 (busy), so the text is lost. Do the cut only when the copy returned 1.
8. **The drop point:** setting the mouse in `gy_begin` overrides a real `WM_MOUSEMOVE` that came after the drop. The mouse then stays at the drop point until the next real move, so hover is wrong for that time. `f1_drop`'s "the moved mouse arrives as an ordinary later move" is not what happens: that move has already arrived and is lost. Say that it is lost, or keep the drop point apart from `mx`/`my` for `gy_drop_on`'s one test.
9. **The test material** "one with a size that does not match its header" is ambiguous now that a larger block is accepted. Say "shorter than `off + stride * |h|`".
10. **A V4/V5 header with `BI_RGB` and a nonzero `bV5AlphaMask`**: 3.5 lists `BI_RGB` as "names no alpha" and "V4/V5 with an alpha mask of 0" as the other case. Say which one wins (by compression first).
11. **`gy_clip_text` off screen** returns `\r\n` as stored when the app set it with `\r\n`, while the window path converts it. Convert both, or say so.
12. **`gy__test_f1_reset`** does not say whether it empties `gy__ole_any[]`. If it does not, the ole32 miss bit (bit 3) has no effect after the first resolve in the run.
13. **The `WM_CAPTURECHANGED` replay** keeps no `lp` (`md.capture` is a flag). Say that it is replayed with `lp` NULL, so the body cancels the drags. Also, on 3d292b2 that case falls through into `WM_SETCURSOR` (guicy.h:21928-21935, no `return`). The replay inherits that; harmless, but the builder should not "fix" it inside f1.
14. **Section 10** does not list `gy_open`/`gy_attach`, although 3.4 says "A later `gy_open`/`gy_attach` in the same context applies the stored flags". Add the row (W6 and o1 also touch both).

---

## Checked and found right (no change)

- The `GY__FOS_*`, `GY__COINIT_*` (0x2, 0x0, 0x4), `GY__CLSCTX_INPROC` 0x1, `GY__MSGFLT_*` (RESET 0, ALLOW 1) and `MSGFLTINFO_ALREADYALLOWED_FORWND` 1 values, and the HRESULT values (`CO_E_NOTINITIALIZED`, `REGDB_E_CLASSNOTREG`, `E_NOINTERFACE`, `E_OUTOFMEMORY`). The values are right; only their C types are open (P2-7).
- `GY_TABLE_COPY` (16) leaves `gy_table_begin` (`k & ~GY_TABLE_ACTIVATE`, guicy.h:22917-22920), and `b->flags` is cleared there, so `gy_table_end` never repeats it. `gy_list` already returns `f | gy_table_end()` (guicy.h:23063-23072), so the bit reaches the app with no extra code.
- P1-2's "not taken" path: `gy__wndproc` hands an untaken message to `DefWindowProcW` (guicy.h:22040-22043), and `gy_event` returns `gy__handle`'s 0.
- The gytest runner calls `gy_shutdown` after each kernel run (tests/gytest.c:1094), so `gy__com` starts at zero in each row, as `f1_com_init` assumes.
- f1abi: guicy.h with `GUICY_TESTS` needs no symbol from gytest.c (no `extern` in guicy.h), so a separate exe links.
