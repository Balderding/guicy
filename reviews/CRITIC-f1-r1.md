# Critic round 1: plans/f1.md (Files and pictures), spec/f1 at 92d902a

Read-only review. Every `guicy.h:N` is main 3d292b2's line (the worktree's guicy.h). Each finding: where in f1.md,
what is wrong, the evidence, the fix. The GUIDs and vtable slots of 2.4 were checked by hand against the Windows
SDK layouts and, for the GUIDs, against X:/tools/gcc/mingw64/x86_64-w64-mingw32/include/wincodec.h and
shobjidl.h: **every GUID, every slot index and every FOS_/SIGDN/HRESULT value in 2.4 is right** (CLSID
cacaf262 is MinGW's `CLSID_WICImagingFactory`, wincodec.h:5021; IWICStream 16, decoder 12/13, source 3/7,
converter 8, IFileDialog 4-26, GetResults 27, IShellItem 5, IShellItemArray 7/8 all match). The problems are
elsewhere.

Counts: **P1 3, P2 15, P3 20.**

---

## P1 (must fix before building)

### P1-1. The dialog's test-build desktop check refuses every off-screen dialog row

- **Where:** 3.3 step 1 ("In a `GUICY_TESTS` build also refuse on the Default desktop through `gy__desktop_ok()`, before COM"); rows `f1_dialog_flow`, `f1_dialog_no_com`, `f1_modal_guard`, `f1_w6`, `f1_o1` (5.1); 2.3 ("refuses the two dialog classes ... `f1_dialog_refused`").
- **What is wrong:** off-screen gytest runs on the Default desktop. Only `--windowed` relaunches on `gytest_windowed` (tests/gytest.c:915-947, `on_default_desktop` / `relaunch_on_test_desktop`). `gy__desktop_ok()` (guicy.h:22048-22057) returns 0 on "Default". As written, every off-screen dialog row is refused at step 1 and never reaches `co_create`, the fake dialog, the guard or the -2 path. That includes the test-default case "`gy_file_open` returns `GY_FILE_NO_COM` ... `f1_dialog_refused` +1". All these rows fail, or the builder quietly drops the check.
- **Fix:** apply the desktop check only when a real dialog class would be created. Put it in `gy__test_co_create` (which already refuses the dialog classes), or in step 1 only when `co_create` is still the test default. Say that the fake-dialog rows run on the Default desktop on purpose, because a fake shows nothing. Keep `f1_dialog_refused` as the proof.

### P1-2. `WM_DROPFILES` with drops off swallows and frees an attached app's own drops

- **Where:** 3.4 ("`WM_DROPFILES` (0x0233) in `gy__handle`, new case: ... taken (`*res = 0`). Only when `drop.accept` is 1; otherwise it calls `drop_finish` and returns"); 3.4 "Attached apps"; 5.8 ("with no f1 call every behaviour is today's").
- **What is wrong:** an attached app that already calls `DragAcceptFiles` itself and forwards every message to `gy_event` first loses its drops. 3ddowns does exactly this today (section 10: "3ddowns drops its own `WM_DROPFILES` code" only *after* f1 ships). The usual pattern is `if (gy_event(..)) return 0;`. With `accept` 0, f1 now takes the message, calls `DragFinish` (freeing the HDROP the app was about to read) and returns "taken", so the app never sees it. `drop_finish` also loads shell32 through `gy__dll_fn` in an app that never called `gy_drop_accept`, which breaks 0.1's lazy rule. Today `gy__handle` has no such case (guicy.h:21909-22033, default `return 0`), so this is a behaviour change with no f1 call.
- **Fix:** with `drop.accept` 0, return "not taken" (0) and do not touch the handle. The app's window procedure, or `DefWindowProcW` (which frees nothing, so a GUICy-made window never registered for drops then never gets one), keeps it. `gy_drop_accept(0)` on a GUICy window turns `WS_EX_ACCEPTFILES` off, so no drop reaches it. A drop already queued when the app turned drops off is the only one to finish, and only on a window GUICy made (`!gy__c.attached`). Add to `f1_default_unchanged`: an attached context, a fake `WM_DROPFILES` through `gy_event`, which returns 0 and calls `drop_finish` +0 times.

### P1-3. `#ifndef`-guarded SDK names collide with the SDK's enums: f1abi.c as specified does not compile, and neither does an app that includes shobjidl.h/objbase.h after the implementation

- **Where:** 2.4 ("Constants under `#ifndef` guards (MinGW versions differ): `FOS_OVERWRITEPROMPT` ..., `SIGDN_FILESYSPATH` ..., `COINIT_APARTMENTTHREADED` ..., `CLSCTX_INPROC_SERVER` ..."); 5.5 f1abi (includes `guicy.h` with `GUICY_IMPLEMENTATION` **then** `<initguid.h>`, `<wincodec.h>`, `<shobjidl.h>` ...).
- **What is wrong:** `FOS_*`, `SIGDN_*`, `COINIT_*` and `CLSCTX_*` are **enum constants**, not macros (MinGW shobjidl.h:21512 `FOS_NOCHANGEDIR = 0x8,`; shobjidl.h:8992 `SIGDN_FILESYSPATH = (int)0x80058000,`; combaseapi/objbase `tagCOINIT`; wtypes `tagCLSCTX`). The preprocessor cannot see an enum, so `#ifndef FOS_NOCHANGEDIR` is always true and GUICy `#define`s the name. Any SDK header parsed after that turns the enum line into `0x8 = 0x8,`, which is a hard compile error. f1abi.c's spec'd include order does exactly that, so F1a's first proof fails to build. The same happens to any app TU with `GUICY_IMPLEMENTATION` that includes `<shobjidl.h>`, `<objbase.h>` or `<ole2.h>` afterwards. It also happens under `GUICY_GPU` if f1's defines land before G1's `d3d11.h` include (guicy.h:1058-1064, which pulls objbase).
- **Fix:** never define an SDK name. Use GUICy-prefixed constants (`GY__FOS_NOCHANGEDIR 0x8`, `GY__SIGDN_FILESYSPATH`, `GY__COINIT_STA`, `GY__CLSCTX_INPROC`), as 2.4 already does for GUIDs (`gy__clsid_*`). f1abi compares each `GY__X` with the SDK's `X`. Macros that winerror.h/winuser.h really define (`RPC_E_CHANGED_MODE`, `CF_DIBV5`) can stay `#ifndef`-guarded, but prefixed copies are simpler. Add an f1abi build-order line: guicy.h first, then the SDK headers (as specified), which proves the fix.

---

## P2 (unclear or incomplete; the builder could go wrong)

### P2-1. Worker decodes go through `gy__os.co_*`, whose real functions resolve through the UI-only `gy__dll_fn`
- **Where:** 2.3 ("The ole32 and shell32 members start as small `gy__*_real` functions that resolve through `gy__dll_fn` on the call"); 3.2 (`gy_pixels_load` calls `gy__com_worker` -> `co_init`, `co_create`); 4.5 (`gy__ole_fn` "reads `gy__dll_fn`'s cached pointer when it is set").
- **What is wrong:** the worker reaches ole32 only through the `gy__os` members, and 2.3 makes those members call `gy__dll_fn`. o1 made that function UI-thread only, unlocked: o1.md 2A.3, "the GPU worker and the image workers never call them". 4.5's `gy__ole_fn` is never wired to the members. It also reads `gy__fns[]` (pointer plus a tried flag) while the UI thread may be writing it, which is a data race: tried=1 can be seen with pointer NULL, giving E_NOTIMPL on a worker for no reason. The `GUICY_TESTS` load counter `gy__test_dll_loads` would also be written from workers.
- **Fix:** say that the four ole32 `_real` functions (`co_init`, `co_uninit`, `co_create`, `task_free`) **always** resolve through `gy__ole_fn`, on every thread. `gy__ole_fn` uses only `gy__ole_any[]` (interlocked) and never reads `gy__fns[]`. The UI thread uses the same path, so there is one cache for ole32. Only shell32 stays on `gy__dll_fn`. Say how the load counter counts a worker's load (an interlocked increment).

### P2-2. Wrong COM claim: on the UI thread `gy_pixels_load` gets `RPC_E_CHANGED_MODE`, not `S_FALSE`
- **Where:** 3.2 ("the UI thread included (where COM is already set up, so `owe` comes from an `S_FALSE` and is balanced at once)").
- **What is wrong:** `gy__com_ui` makes the UI thread apartment-threaded, and `gy__com_worker` asks for `COINIT_MULTITHREADED`. A different concurrency model returns `RPC_E_CHANGED_MODE`, so `owe` is 0 (CoInitializeEx docs). `S_FALSE` happens only when the UI thread has no GUICy COM yet and the app made it MTA. The code path works either way, but a test written from this sentence (a `co_uninit` +1 on the UI thread) would fail.
- **Fix:** correct the sentence. Add one `f1_com_init` case: `gy_pixels_load_mem` on the UI thread after a `gy_image_load_mem`, where `co_init` is called and returns `RPC_E_CHANGED_MODE`, `co_uninit` +0, and the pixels are right.

### P2-3. 0.1's "exact" DLL table claims what GUICy cannot control: the dialog loads windowscodecs, and shell32 may bring ole32
- **Where:** 0.1 (file dialogs row: windowscodecs "no"; file drop row: ole32 "no"); 1.1 header ("an app that never decodes loads neither"); binding decisions ("an app that never decodes a picture never loads windowscodecs").
- **What is wrong:** the common item dialog draws icons and thumbnails, and the shell loads WindowsCodecs.dll for that. Loading shell32.dll can also pull combase/ole32 in as a dependency. GUICy only controls *its own* loads; transitive ones belong to Windows. f1lazy never tests the dialog or the drop rows (step 1's `gy_drop_accept` is off screen and flag only), so the table states unproven facts.
- **Fix:** reword 0.1 and the header as "GUICy itself loads": the DLLs GUICy asks for, with a note that Windows' dialog and shell32 may load more. Prove the drop row in f1lazy with a message-only window (`HWND_MESSAGE`, invisible), `gy_attach`, then `gy_drop_accept(1)`, and print the three DLLs after it, informational where it is not GUICy's load.

### P2-4. `gy_clip_text`'s header promises `\r\n` -> `\n`, but `gy__clip_get` does no such thing
- **Where:** 1.4 (`gy_clip_text`: "(\r\n comes back as \n)"); 3.5 ("`gy_clip_text` returns `gy__clip_get()` ... exactly as the edit boxes' paste").
- **What is wrong:** `gy__clip_get` (guicy.h:4465-4483) converts `CF_UNICODETEXT` to UTF-8 and returns it with `\r\n` intact. The edit boxes rely on `gy__edit_replace` turning `\r`/`\n` into spaces (guicy.h:4492). `f1_clip_offscreen` passes off screen, where nothing is converted either way, so no row catches it. `w_f1_clipboard` names no check of CR LF on paste.
- **Fix:** either convert in `gy_clip_text` (a copy into the frame arena with `\r\n` -> `\n`) or drop the promise. Add the case to `w_f1_clipboard`: the stub `clip_get` hands "a\r\nb", and `gy_clip_text()` is "a\nb".

### P2-5. `gy_clip_text_set` / `gy_table_copy` report success that `gy__clip_set` cannot give
- **Where:** 1.4 (`gy_clip_text_set`: "1 done"); 1.5/3.6 (`gy_table_copy` returns the rows copied); 3.5.
- **What is wrong:** `gy__clip_set` is `void` (guicy.h:4435). When `OpenClipboard` fails (another program holds the clipboard, a common case), it silently writes GUICy's **off-screen** buffer instead (guicy.h:4436 falls through to 4451). `GlobalAlloc` failure is silent too. The public calls would return 1 or the row count while nothing reached the clipboard, and a later `gy_clip_text` with a window reads the real clipboard, not that buffer.
- **Fix:** give `gy__clip_set` an int result (1 on the real clipboard, or off screen when there is no window, 0 when `clip_open` or `GlobalAlloc` failed with a window). Keep the edit boxes' behaviour (they ignore it). Return 0/-1 from the public calls with a `gy_last_error` "the clipboard is in use by another program". Cover it in `w_f1_clipboard` with a `clip_open` stub returning FALSE.

### P2-6. DIB reader: `GlobalSize` equality and the pixel offset (colour table, `biClrUsed`, masks) are not specified
- **Where:** 3.5 `gy__dib_decode` ("a size that does not match `GlobalSize` returns 0 or -1"; "masks after a 40-byte header"); 3.5 WIC retry ("putting a 14-byte `BITMAPFILEHEADER` before the DIB").
- **What is wrong:** `GlobalSize` returns the block's allocated size, which may be **larger** than the DIB (rounded up), so an equality test refuses good pastes. Only "data shorter than needed" is an error. The pixel offset is header size + 12 (BI_BITFIELDS after a 40-byte header; 16 for BI_ALPHABITFIELDS, value 6) + `biClrUsed * 4` (a colour table may follow even a 24/32-bit header). `biSizeImage` may be 0 for BI_RGB. The WIC retry's `bfOffBits` needs the same sum, plus `2^bpp * 4` when `biClrUsed` is 0 and bpp <= 8. None of this is written, and an off-by-12 is a shifted picture, not a refusal.
- **Fix:** write the offset formula once and use it in both places: a size check `GlobalSize >= offset + stride * |h|` and `bfOffBits = 14 + offset`. Add test material: 32-bit BI_RGB with `biClrUsed` 2 (a colour table before the pixels), a block padded 16 bytes beyond the DIB (accepted), and an 8-bit DIB with `biClrUsed` 0 through the WIC retry (checks `bfOffBits`).

### P2-7. The clipboard round trip loses a fully transparent picture, and `f1_dib_encode`'s exhaustive claim can't pass for alpha 0
- **Where:** 3.5 (decode: "a 32-bit picture whose alpha bytes are all 0 is opaque"); 5.1 `f1_dib_encode` ("decode(encode(x)) gives x back exactly for every alpha in 0, 1, 2, ...").
- **What is wrong:** `gy__dib_encode` writes a V5 header with `bV5AlphaMask` 0xFF000000. A picture whose pixels are all alpha 0 (a cleared canvas, or the alpha-0 slice of an exhaustive loop if it is one picture per alpha) decodes as opaque black. The test passes only if every alpha shares one picture; the spec does not say which.
- **Fix:** apply the "all 0 means opaque" rule only when the header has no alpha mask (BI_RGB, or a V4/V5 `AlphaMask` of 0). A V5 with an alpha mask is taken at its word. Write the test as one picture per alpha, including the all-0 one.

### P2-8. GIF frames from WIC are raw sub-frames, not the animation's pictures
- **Where:** 1.1 ("frame: ... GIF frames ... 0: the first (a GIF's first frame) ... k: the k-th"); Q75.
- **What is wrong:** WIC's GIF decoder gives each frame as stored: its own size, at its own `/imgdesc` Left/Top, with the disposal not applied. Frame k > 0 of most animated GIFs is a small patch, and frame 0 may be smaller than the logical screen. `GY_FRAME_LARGEST` on a GIF picks the largest patch. An app reading "the k-th frame" will show fragments.
- **Fix:** say it in the header ("a GIF's frames as stored: later frames are often small patches; GUICy does not compose an animation"). Add a two-frame GIF with a smaller second frame to the test material, and assert its size in `f1_wic_frames`.

### P2-9. The truncated 20000 x 20000 PNG probably fails in `CreateDecoderFromStream`, not at the size check
- **Where:** 5.1 `f1_wic_errors` ("the truncated 20000 x 20000 PNG: 0 and 'too big: 20000 x 20000' before any pixel allocation"); test material ("IHDR only, truncated after it").
- **What is wrong:** WIC's PNG decoder reads the chunks up to IDAT when it is created. A file that ends after IHDR is likely refused there (a stream or bad-image HRESULT), so the row would see "not a picture" and fail, or the builder bends the reason.
- **Fix:** make the file a valid PNG header with a tiny IDAT (a real zlib stream for one row) and IEND, claiming 20000 x 20000 in IHDR, so creation succeeds and `GetSize` says 20000. Or have the row prove "too big" with the stub factory (`GetSize` answering 20000), and keep the real-file case as "refused, no pixel allocation" with either reason.

### P2-10. A drop writes the mouse at once (also mid-frame), and `gy_drop_on` tests the live mouse, not the drop point
- **Where:** 3.4 `gy__drop_take` ("Then `gy_input_mouse(pt.x, pt.y)` ..."); 3.3 guard ("`WM_DROPFILES` (it fills the `in` list only, 3.4)"); 3.4 `gy_drop_on`.
- **What is wrong:** `gy__drop_take` calls `gy_input_mouse` when the message arrives. A drop delivered while a frame is open (a nested send, a `PostMessage` pumped by the dialog's loop, an attached app's re-entry) moves the mouse half-way through that frame, which is the very thing the guard and the two-list design exist to prevent. The guard's "fills the `in` list only" contradicts 3.4. Also, by the frame that shows the drop (the next one, when it arrived mid-frame), a real `WM_MOUSEMOVE` may already have moved the mouse, so `gy_drop_on` answers for the wrong place.
- **Fix:** keep only the point in `drop.x/y[in]`. Apply it in `gy_begin`'s swap (`gy_input_mouse(x, y)` before any widget runs, so `gy__at` and its speed record see it). Add to `f1_drop` a drop delivered mid-frame followed by a mouse move before the next frame: `gy_drop_on` is still answered at the drop point.

### P2-11. The mouse button held when a dialog opens stays held after it
- **Where:** 3.3 "dropped" list ("a dropped button-up cannot leave a button held, because the replay's focus step clears every held key and the next real `WM_LBUTTONUP` still ends a capture").
- **What is wrong:** the `WM_KILLFOCUS` body clears `keys_down` only (guicy.h:21965-21975), not `gy__c.down[]`. If the dialog is opened while a mouse button is down (an app acting on press, a `gy_drag` area, a W2 item acting on press), the up goes to the dialog. Disabling the owner sends `WM_CANCELMODE`, and `DefWindowProc` releases the capture. `down[0]` then stays 1 after the call, and a slider or drag keeps following the mouse until the next click.
- **Fix:** in `gy__modal_replay`, when any `down[b]` is set, feed `gy_input_button(b, 0)` (a release at the current point, after the capture replay). Add to `f1_modal_guard`: a button held before the call, released after it.

### P2-12. Nothing stops `gy_begin` from running inside the open frame during `Show`
- **Where:** 3.3 "Why a guard" and the guard lists.
- **What is wrong:** the guard covers `gy__handle` and `gy__move_msg` only. An attached app that renders from its own `WM_PAINT` or `WM_TIMER` (common so that a window keeps drawing in Windows' size/move loop) gets those messages from the dialog's loop and calls `gy_begin`/`gy_end` while the caller's frame is open (`in_frame` 1, guicy.h:17983). `gy_begin` has no re-entry check (guicy.h:17882ff), so the arena, layout stack and table state of the open frame are reset under it, and the crash comes after `Show` returns.
- **Fix:** while `md.on` is 1, `gy_begin` returns at once with a one-line log, and so do `gy_end` and `gy_frame` (W6: per context). Say in the header that an attached app's paint or timer handler must not count on a frame while a GUICy dialog is open. Test it in `f1_modal_guard`: the fake `Show` calls `gy_begin`/`gy_end`, which change nothing, and the caller's frame ends normally.

### P2-13. When `cap` is too small, the user's choice is lost, and R1's "retry" shows the dialog again
- **Where:** 1.2 ("when cap is too small it names the bytes needed; buf is then ''"); 3.3 step 7; 5.7 ("the wrapper grows its buffer and retries once when -1 names the bytes needed").
- **What is wrong:** the paths exist only inside the released dialog object. Returning -1 throws away what the user picked, so the C app has to show the dialog again, and R1's wrapper does exactly that: the user sees the same dialog twice. With `GY_FILE_MULTI` the size is easy to get wrong (hundreds of files).
- **Fix:** keep the last result in a heap block in the context until the next dialog or `gy_shutdown`, and add `gy_file_result(char *buf, int cap)` (no re-show), or give the needed size and keep the block for one re-call with a bigger `buf`. R1 then fetches without re-showing. Add the case to `f1_dialog_flow`: too small, then the re-fetch gives the paths and `Show` +0.

### P2-14. `gy_list` tables can never be copied
- **Where:** 1.5/3.6 (`gy_table_copy` "must be called between `gy_table_begin` and `gy_table_end`"; "A list (`cols` NULL) has its one stretch column"); 5.1 `f1_table_copy` ("a list (`cols` NULL): one column").
- **What is wrong:** `gy_list` (guicy.h:552) opens and closes the table inside one call and returns `gy_table_end`'s flags. The app never gets a moment inside the table, and `GY_TABLE_COPY` (a begin flag) is never returned. Ctrl+C on a `GY_TABLE_CTRL_C` list is reported nowhere and `gy_table_copy` always returns -1. The list row in the test only works through a hand-written `gy_table_begin`.
- **Fix:** either let `gy_list` pass `GY_TABLE_COPY` up and do the copy itself through its `text` callback (`gy_list` already has the cell text), or say that lists copy through `gy_table_begin` only. Test the path chosen.

### P2-15. The modal guard and the frame state: W6 stale pointers and capture-loss are not tied to `gy__dialog`
- **Where:** 3.3 steps 6-8; 3.3 "W6"; sources (w6.md 2.1, cited but not applied).
- **What is wrong:** `Show` dispatches messages for the app's other windows through W6's router, which switches the current context. 3.3 never says that `gy__dialog` holds no context pointer (a `gy__ctx_of` result, `&gy__c.md`, `&GY__TB`) across `Show`, or that it re-reads everything through `gy__c` after the call. o1 wrote this rule down for its one synchronous call (o1.md 2A.3 `gy__title_bar`). f1 has the longest re-entry in the library and does not.
- **Fix:** add the w6.md 2.1 rule to 3.3 step 6 in one sentence ("no pointer into a context is kept across `Show`; after it, everything is read through `gy__c`"). Have `f1_w6` check that `gy__c` is the home context when the call returns, after the fake `Show` routed messages to the kid.

---

## P3 (nits)

1. **2.3 `msg_filter`**: a positional initialiser cannot hold a `GetProcAddress` result. Say that it starts as `gy__msg_filter_real`, which resolves `ChangeWindowMessageFilterEx` from user32 on the call (the same for the `drop_*` members).
2. **3.4 `MSGFLT_RESET`** resets the window's filter for that message to Windows' default, which also removes an allowance **the app** made (an elevated app opening `WM_COPYDATA` for its own IPC). Say so in the header, or only reset messages that were not already allowed (check with `CHANGEFILTERSTRUCT.ExtStatus` on the ALLOW call: `MSGFLTINFO_ALREADYALLOWED_FORWND` means do not reset it later).
3. **5.6 rule (a) patterns** `Co*` / `SH*` match user32/gdi32/kernel32 names that GUICy or a later group may import (`CountClipboardFormats`, `CopyRect`, `CombineRgn`, `CopyImage`, `CompareStringW`; with case folding, `ShowWindow`). List the exact ole32/shell32 names instead, or match `Co[A-Z]` only against an explicit ole32 export list.
4. **2.2 `ui_init` -2 is permanent**: a transient `E_OUTOFMEMORY` disables pictures and dialogs for the process's life (`f1_com_init` asserts no retry). Consider retrying on the next call.
5. **3.1 `gy_shutdown` with `ui_init` -1** (the app's MTA) releases the cached factory, possibly after the app's own `CoUninitialize`. Say that the app must call `gy_shutdown` before uninitialising COM, or do not cache the factory when `ui_init` is -1.
6. **Q68 consequence**: the UI thread becomes STA on the **first picture decode**, not only on a dialog. An app that later calls `CoInitializeEx(MTA)` on its UI thread (audio code often does) gets `RPC_E_CHANGED_MODE`. Ruled, but the header of `gy_image_load` should say it, not only `gy_file_open`'s.
7. **3.5 the clipboard is held open during a WIC decode** (including the first COM start and the WIC DLL load). Copy the bytes into a heap block, `clip_close`, then decode, so other programs are not blocked.
8. **3.5 `gy_clip_has_image`**: `cf_png` is "0 until first asked", and `has_image` skips PNG while it is 0. Register it inside `has_image` too.
9. **Off-screen clipboard** keeps a text and a picture at once. The real clipboard holds one set (`EmptyClipboard`). `gy_clip_text_set` off screen should clear `clip_img`, and `gy_clip_image_set` the text.
10. **2.5 `gy__w16`**: `\\?\` turns off normalisation, so `X:\a\..\b.png` or `.\` segments fail once past 259 units. Run `GetFullPathNameW` before adding the prefix. Also say that the prefix logic is for file paths only, not for titles, filters or names.
11. **3.5 `gy__dib_decode`**: negating a height of `INT_MIN` is undefined. Refuse it before the absolute value.
12. **3.5 `gy__dib_encode`**: an app image made with `GY_FMT_BGRA_PM` may hold `c > a`. `c * 255 / a` then passes 255 and wraps. Clamp it to 255.
13. **5.5 f1abi** checks the SDK's `sizeof(DROPFILES) == 20`, not the test's own 20-byte twin that `w_f1_drop` uses. Compare the twin's size and offsets.
14. **5.1 `f1_modal_guard` "`md.eaten` 6"**: say which six (is "a key" one `WM_KEYDOWN`, or down and up?).
15. **3.4 `gy_drop_accept` called every frame** (the demo's "while the page is open") calls `DragAcceptFiles` (a `SetWindowLongPtr` of `GWL_EXSTYLE`) every frame. Skip the call when the flags did not change.
16. **3.4 `gy_shutdown` of an attached window**: reset the filter (as written), and also `DragAcceptFiles(hwnd, FALSE)` when GUICy turned it on, so the app's window does not keep the style.
17. **1.4 `gy_clip_text` "valid until `gy_end`"**: called outside a frame, the frame arena is reset by the next `gy_begin`. Say "until the next `gy_begin` or `gy_end`".
18. **Stale text from revision 1**: 3.2's second item is still `gy_image_load_mem(data, n)` (no `frame`). Section 11 still says "The fifteen open points are 68-82 ... each with the default this spec builds". 5.8's side note says shcore is "not f1's to change" while the top says PLAN-v2.md was fixed in this commit.
19. **2.5 `gy__wic_decode`**: "(N said in words for 1: 'has 1')" is unclear. Give the exact strings for 0, 1 and N frames.
20. **Tests and workers**: `gy__test_dll_loads` and the per-thread stub counters of `f1_pixels_threads` are written from four threads. Say that they are interlocked, or per-thread slots.

---

## Checked and found right (no change)

- 2.4: all eight GUIDs; every slot index (IWICImagingFactory 4/10/14, IWICStream 16, decoder 12/13, source 3/7, converter 8, IModalWindow/IFileDialog 3-22, IFileOpenDialog 27, IShellItem 5, IShellItemArray 7/8); FOS_* values; SIGDN_FILESYSPATH; `RPC_E_WRONG_THREAD` 0x8001010E; `WINCODEC_ERR_COMPONENTNOTFOUND` 0x88982F50; `ERROR_CANCELLED` 0x800704C7; `CF_DIBV5` 17; `WICDecodeMetadataCacheOnDemand`, `WICBitmapDitherTypeNone` and `WICBitmapPaletteTypeCustom` all 0.
- 2.5 `gy__com_ui`: S_OK/S_FALSE owe one `CoUninitialize`, `RPC_E_CHANGED_MODE` owes none. 3.1 releases the factory before uninitialising, and only on `ui_tid`.
- 3.5: premultiply and un-premultiply rounding. `gy__div255` (guicy.h:2484) is exact round(x/255), so `round(c*255/a)` then `div255(s*a)` returns `c` for every `c <= a`.
- 3.6: `GY__TB.t` is set at guicy.h:22851 and cleared at 17991 and 18508. `b->w[k]`/`b->x[k]` exist (guicy.h:1847, "w 0: hidden"). `GY_TABLE_CTRL_C` = 16 and `GY_TABLE_COPY` = 16 are free on 3d292b2 (guicy.h:502-528). `gy_table_begin` passes `b->flags` up (guicy.h:22917-22920).
- `gy__fmt` handles `%08X` (guicy.h:3580-3607).
