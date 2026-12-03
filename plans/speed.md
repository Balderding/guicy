# Speed: a faster input path

Build spec, 2026-11-28, revised after three reviews the same day and three more on 2026-11-29 (see "Answered review" at the end). Group
id **speed**. Source: bench/compare.md (GUICy 0.104 ms per move against Win32 controls 0.052),
PLAN-v2.md section 1 ("Win32 controls tie GUICy on CPU per move"), research/gpu.md 3.1 ("skip
identical frames"), research/cpu.md 3.1 (the two-pass rule). The freeze is lifted and there is no
size cap; kB are reported, never a stop.

**The goal:** a plain mouse move costs less CPU than it does in the Win32 controls app, measured the
same way, with every golden byte-equal and every dirty-tile frame still equal to a full redraw.

**Where the time goes today.** Every `WM_MOUSEMOVE` sets `gy__c.passes = 2`. So every move runs the
app's UI code twice, and `gy__render` twice. Each render sorts the list by layer, hashes every
instance into every 64x64 tile it touches (375 tiles at 1540x950), and compares. Most moves change
nothing at all (the mouse moves over empty space, or inside the same button). The second pass almost
never changes anything either.

**What gets built, in five parts (one local commit each, in this order):**

| Part | What it does | Saves |
|---|---|---|
| S0 | Measurement first: counters (with a mouse-leave count), an idle proof, a gystress section with a compiled-out twin, baseline.py with cycles and 6,000 moves, a rounds script, and the answer to "does a leave follow every posted move on the hidden desktop?" | nothing; it shows where the time is |
| S1 | **Same list:** if this frame's draw list equals the last one byte for byte, skip the sort and the tile hashing | the hash loop on every unchanged pass |
| S2 | **Move filter:** a move that changes the answer of no hit test the last frame made runs no frame at all | both passes on most moves |
| S3 | **Settle skip:** the second pass is not run when the first pass changed nothing a widget reads | one UI pass on moves that do change hover |
| S4 | **Re-hash only what changed** (built only if S0's numbers say the hash loop is still 25 % or more of a hover move) | part of the hash loop on hover-change moves |

Plus one fix that S2 needs: GUICy answers `WM_SETCURSOR` with the cursor its last frame chose, so a
skipped move over a divider keeps the resize arrows, and a frame that leaves the divider sets the
arrow back itself.

Line numbers below are today's `guicy.h` (0.5.0 + tools commit 42ad55d). They move as parts land;
the function names are what binds.

---

## 1. Public API

Goes in the public header after `gy_tiles`, under a new comment line.

```c
/* --- speed: shortcuts on the input path (all on by default; each one gives the same pixels) ---- */
enum {
    GY_SPEED_SAME   = 1,   /* a frame whose draw list equals the last one hashes no tiles */
    GY_SPEED_MOVES  = 2,   /* a mouse move that changes no hit test of the last frame runs no frame */
    GY_SPEED_SETTLE = 4,   /* after a move, the second pass runs only if the first changed something */
    GY_SPEED_ALL    = 7
};
void gy_speed(int flags);   /* which shortcuts are on; 0 gives two full passes per input, as in 0.5.0 */
int  gy_speed_get(void);
void gy_again(void);        /* call during a frame: run this frame's UI once more before sleeping.
                               For an app that changes its own state during a frame in a way that a
                               widget drawn earlier in the same frame shows (GUICy can't see that) */
```

`gy_stats` gets seven fields, added at the end of the struct (old code that reads the old fields is
unchanged):

```c
    int moves, moves_skipped;     /* since start: mouse moves given to GUICy (a mouse-leave with nothing
                                     held counts as a move to the outside); moves that ran no frame */
    int settles_skipped;          /* since start: second passes not run */
    int same_lists;               /* since start: frames whose draw list equalled the last one */
    int hashed;                   /* this frame: instances hashed into tiles (0 on a same-list frame) */
    int presents;                 /* since start: pictures handed to the window (gy__present calls) */
    int leaves;                   /* since start: WM_MOUSELEAVE messages GUICy handled */
```

`presents` and `leaves` land in S0 (`presents` with `frames` and `frames_drawn` is what the idle
proof counts, 4.3; `leaves` answers the hidden-desktop question in 4.5). The other five land with
the part they count.

**What changes for apps.** Most apps see nothing but fewer frames. Two things do change, and the
README gets a "Fewer frames since 0.6" note that says both plainly:
- **A loop that assumes "one move = two frames" is wrong now.** gytest's `w_open` is such a loop
  (section 4.3 keeps it under `gy_speed(0)`).
- **App state changed outside a frame without `gy_wake` now shows later.** An app that changes what
  it draws from its own `WM_TIMER`, a worker thread or a file watcher, and doesn't call `gy_wake`
  (or `gy_animate`), used to see the change on the next mouse move, because every move ran a frame.
  With S2 a move that crosses no hit rect runs no frame, so the change shows only on the next edge
  input, animation or wake. This was always a bug in the app (a still mouse never showed it), but
  0.5.0 hid it. The fix is one `gy_wake()` where the state changes.
- **Checked before S2 lands.** Who and where: the session that builds this group walks it,
  read only, as the **first step of S2, before any S2 code is committed**, against the guicy-port
  head of that day. The result goes into **BENCH.md, "speed" section, table "bbb_kit walk"** (one
  row per site: file and line, what it changes, drawn or not, reaches `redraw()` or not, verdict).
  The S2 commit message points at that table; the table is the record, the message only a pointer.
  Sites that need a fix go to the bbb session through the MCP session as an expanded brief (a
  bbb_kit commit on guicy-port, not made by this group). S2 may land before that fix, because the
  stale picture is the app's bug and each site below is named in risk 3 with its effect.
  - `examples/` (demo.c, fifteen.c, hello.c): no `SetTimer`, `WM_TIMER` or `CreateThread`. Safe.
  - bbb_kit `guicy-port` (the bbb_kit repo, `gui/bbb_kit.c`, `gui/gy_face.c`, `gui/theme_sample.c`), read
    on 2026-11-28 at today's head; the walk above re-checks it. `redraw()` is `gy_wake()`.
    - Reach `redraw()`: the tooltip timer (7); the meters timer (3, falls through to `redraw()` when
      `meters_shown()` changed); the picked-card outline timer (1, `anim++` then `redraw()`);
      timers 2 and 5 (fall through); the theme picture job (timer 8, `th_poll`, when `thShow`);
      `WM_ENDED` (`on_ended` ends in `redraw()`); the `WM_LINE` records `error`, `fetched`, the
      choice and `built` records, `retry`, and `log` (only while Details is shown, which is when it
      is drawn); `gy_face.c`'s hint and footer changes.
    - **Change drawn state without `redraw()`:**
      1. **Timer 4, `live_poll()`, then `return 0`**: it updates each building card's live note
         (`L->nt`, the stage segments, the plan picture, `shownLeft`). While a build runs, timer 1
         (60 ms, set with `busy`) redraws anyway, so today it shows within one timer 1 tick unless
         `throttle_ok(1)` holds that tick back. Not a visible bug today, but it leans on timer 1.
         Suggested fix: `redraw()` when `live_poll` changed a note.
      2. **`on_line`, a line that is not a JSON record**: `logw(t); return;` with no `redraw()`.
         With Details shown, that line appears only on the next frame from something else. With
         S2 that is no longer "the next mouse move". Suggested fix: `if (showDetails) redraw();`
         as the `log` record already does.
    - Not drawn, so no fix: the `folder` record (`outFolder` is used by Open folder, not drawn).

Unchanged:
- **An app that feeds its own input** by calling the public `gy_input_mouse` directly (not through
  `gy_event` or `gy_open`'s window) bypasses the move filter, as it bypasses the pass count today:
  it decides itself when to run frames. Nothing about that path changes, and the README note says
  so in one line.
- There is still no public way to read the mouse position as numbers. `gy_hovered()` stays the
  only hover query, and S3 watches it (section 3.4).
- An app with its own loop (`gy_attach`) already runs a frame only when `gy_wants_frame()` says so.
  After a skipped move that function returns 0, so the app sleeps too. An app that runs frames
  anyway gets correct frames, just no saving.

---

## 2. Data structures and where they go in guicy.h

### 2.1 New fields in `gy__ctx`

Put them in a new block after `/* dirty tiles */`:

```c
    /* the input path (speed) */
    int speed;                                 /* GY_SPEED_* on (gy__init sets GY_SPEED_ALL) */
    gy__arena frame_prev;                      /* last frame's arena: its list stays readable (S1) */
    gy__inst *inst_prev;                       /* NULL: no list to compare with (before the first frame, after a
                                                  render that failed or had no tile tables); a successful full
                                                  redraw keeps its list here like any other frame */
    int ninst_prev, nclips_prev, w_prev, h_prev;
    gy__ir clips_prev[256];
    gy_color bg_prev;
    gy__hit hits[2][GY__HITS];                 /* the hit tests of this frame [hcur] and the last one (S2) */
    int nhits[2], hcur, hit_raw[2];            /* hit_raw: the frame read the mouse as numbers, or the list was full */
    int hits_max;                              /* the most hit tests one frame made (gystress logs it) */
    int only_moves, edge, again;               /* the pending passes come from moves alone; an edge input
                                                  came this frame; gy_again was called */
    uint64_t hover_sig, hover_sig_prev;        /* gy_hovered's answers, in call order (S3) */
    gy__carry carry0;                          /* the carried state as the frame began (S3) */
    gy__st st_before[GY__ST_SNAP];             /* widget states as they were before this frame touched them */
    int st_slot[GY__ST_SNAP], nst_before;      /* nst_before > GY__ST_SNAP: overflow, read as "changed" */
    gy__tnode carry_tn[GY__TNODES];            /* the tile tree as the frame began (only when tiles are used) */
    gy__tile carry_tl[GY__TILEMAX];
    int carry_ntl;                             /* ntl as the frame began: how much of carry_tl is valid */
    LPCWSTR cur_shape;                         /* the cursor this frame chose (NULL: the class arrow) */
    LPCWSTR cur_prev;                          /* cur_shape of the frame before (gy__cursor_back) */
    int cur_backs;                             /* test only: times gy__cursor_back chose the arrow */
    int moves, moves_skipped, settles_skipped, same_lists, hashed, presents, leaves;
    int moves_pending;                         /* moves since the last gy_begin that asked for a frame (S2 cancel) */
    int test_norender;                         /* test only (like test_clock): gy_end skips gy__render and
                                                  the present; the audit driver's forced frames set it */
```

### 2.2 New internal types (after `gy__st`)

```c
#define GY__HITS 4096                          /* hit tests remembered per frame; more: no move skip */
#define GY__ST_SNAP 256                        /* widget states snapshotted per frame; more: no settle skip */
typedef struct gy__hit { gy__ir r; int in; } gy__hit;   /* a rect the mouse was tested against, and the answer */

typedef struct gy__carry {                     /* what a frame writes that a later frame's widgets read */
    uint64_t keys;                             /* a hash of tkeys[], zkeys[], owned[0..nowned) */
    uint64_t images;                           /* a hash of every img[].gen */
    uint64_t banner;                           /* a hash of banner[] and error[] */
    uint32_t active, focus, kfocus, popup_id, popup_owner, tip_id, last_id;
    int kvis, popup_x, popup_y, popup_kind, nblock, drag_x, drag_y;
    int tfocus, tzoom, tdrag, troot, ntl, tloaded, layout_lock, nowned, high_contrast, want_full;
    unsigned tip_since, lock_t;
    float drag_v, fitz, fit_want, giveway;
    gy__ir last;                               /* the last widget's rect: gy_hovered, gy_tip, gy_context_begin
                                                  read it before a widget of this frame sets it */
    gy__ir block[4];
    char lock_msg[48];
} gy__carry;
```

The `uint64_t` fields go first and the struct holds only 4-byte and 8-byte members after them, so
there is no padding to start with. What keeps `memcmp` right when later groups add fields:
- **The real guard is the memset.** `gy__carry_take` starts with `gy__memset(c, 0, sizeof *c)`
  before it fills a single field, so any padding, wherever a later field puts it, is zero in both
  copies. With it, padding can never make two equal states compare unequal or the reverse.
- **A reminder, not a guard:** the comment above the struct says every new field goes in its size
  group (8-byte fields with the hashes, 4-byte ones in the middle, char arrays last). A
  `sizeof % 8` static check would only prove the end is aligned, not that there is no hole inside,
  so there is none in `guicy.h`.
- **The exact check is a test.** `speed_carry_fields` (4.1) compares `sizeof(gy__carry)` with the
  sum of `sizeof` of every member, written out in the test. A field added in the wrong place
  (a hole) fails it, and so does a field added without updating the sum, which sends the author to
  the test and to `gy__carry_take`. It costs `guicy.h` nothing.

Memory: about 160 kB more bss for the two hit lists at 4,096 entries (20 bytes each), 12 kB of
state snapshots, and the tile-tree copy. The second frame arena reserves virtual space only; it
commits what the frames really use (a few hundred kB at 1440p). All inside the 16 MB budget.

### 2.3 New internal functions

None is `GY__SMALL`; they are on the move path. None runs per pixel.

| Function | Where | What |
|---|---|---|
| `static int gy__at(gy__ir r)` | after `gy__inside` | `gy__inside(r, mx, my)`, and appends `{r, answer}` to `hits[hcur]` (not when it equals the last entry; when the list is full it sets `hit_raw[hcur] = 1`). The **only** place a widget or tile rect is tested against the mouse. (`gy__cursor_back`'s client-rect check is not one: it runs after the frame's output; see 4.1 `speed_raw_reads` (a).) |
| `static int gy__mxr(void)`, `static int gy__myr(void)` | same place | return `mx` / `my` and set `hit_raw[hcur] = 1`: the frame used the position as a number (a drag, a slider, a tip placed by the mouse). |
| `static int gy__move_matters(int x, int y)` | before `gy__handle` | 1 if a move to (x, y) needs a frame. 1 when: `GY_SPEED_MOVES` is off; no frame has finished yet (`frames == 0`); `in_frame` (an attached app pumps messages inside a frame, whose answers would then come from two mouse places); `hit_raw[!hcur]`; any of `down[0..2]`; `active`; `tdrag >= 0`; `leave_pending`. Else 1 if any entry of `hits[!hcur]` answers differently at (x, y). Else 0. |
| `static void gy__input_move(int x, int y)` | before `gy__handle` | the one move entry: `gy_input_mouse(x, y); moves++;` then if `gy__move_matters(x, y)` (tested against the last finished frame's list): `only_moves = passes == 0 \|\| only_moves; passes = 2; moves_pending++;`. Else, **the cancel**: if `only_moves` is set (every pending pass came from moves alone, and no frame of them has begun: a frame that has begun is either still running, so `in_frame` made `gy__move_matters` return 1 above, or has ended, and `gy__settle` cleared `only_moves` at its end), the newest position answers every recorded test as the last frame did, so the pending frame would equal the last one: `passes = 0; only_moves = 0; moves_skipped += 1 + moves_pending; moves_pending = 0;`. Otherwise (nothing pending, or passes asked for by something else) just `moves_skipped++`. `moves_skipped` therefore counts exactly the moves after which no frame ran for them. `gy_begin` sets `moves_pending = 0`. |
| `static void gy__ask(int n)` | after `gy__input_move` | `passes = max(passes, n); only_moves = 0;` Replaces every other write of `gy__c.passes` that asks for frames (full list below). |
| `static void gy__settle(void)` | before `gy_end` | the S3 decision (2.4); the one other place that may write `passes` (it sets it to 0). |
| `static void gy__carry_take(gy__carry *c, int at_end)` | before `gy_begin` | `gy__memset(c, 0, sizeof *c)`, then fills it from `gy__c`. `block` and `nblock` come as a pair from the same frame: `block_prev` / `nblock_prev` when `at_end == 0`, `block_cur` / `nblock_cur` when 1. (At the settle point `gy_end` has already copied `block_cur` into `block_prev` and `nblock_cur` into `nblock_prev`, today's 3924-3925, so with `at_end == 1` either pair gives the same value; the rule is written so a later reorder of `gy_end` can't mix them.) |
| `static int gy__carry_same(void)` | same place | `gy__carry_take(&now, 1)`, then all of: `memcmp` with `carry0`; `nst_before <= GY__ST_SNAP`; every `st_before[i]` against `states[st_slot[i]]` with `seen` masked; when `carry_ntl > 0 \|\| ntl > 0`, `tn[]` against `carry_tn[]`, and `tl[i]` against `carry_tl[i]` for `i < max(carry_ntl, ntl)`, as whole bytes, not field by field: copy each of the two tiles to a local, set `seen = (seen >= 0)` on both copies, and `memcmp` the whole `gy__tile` (a tile's first appearance, `seen` going from -1 to a frame number, is read at today's 3000 and 3928 and so counts as a change). No field list: G2 (`name[64]`, `nshow`) and full (`ulock`, `uw`, `uh`) add tile fields in the same wave, and a list would go stale without anyone noticing, which would let S3 skip a pass it should run. A hole in the struct could hide a stale byte, so `speed_carry_fields` checks that `gy__tile` and `gy__tnode` have none (4.1). 1 if all equal. |
| `static int gy__same_list(void)` | before `gy__render` | 1 when `GY_SPEED_SAME` is on, `tile_prev != NULL` and `tile_dirty != NULL` (the tables exist), `inst_prev != NULL`, `!want_full`, `!tiles_off`, `w == w_prev`, `h == h_prev`, `theme.bg == bg_prev`, `ninst == ninst_prev`, `nclips == nclips_prev`, and `memcmp` of `inst` and of `clips[0..nclips)` both equal. |
| `static void gy__cursor(LPCWSTR shape)` | before `gy__split_px` | `SetCursor(LoadCursorW(NULL, shape)); cur_shape = shape;` |
| `static void gy__cursor_back(void)` | after `gy__cursor` | Gives the arrow back when a frame stops choosing a shape. When `cur_shape == NULL`, `cur_prev != NULL` and the mouse is inside the client (`mx != -32768`, `0 <= mx < w`, `0 <= my < h`): `cur_backs++`, and when `hwnd` is set, `SetCursor` with the window's class cursor (`(HCURSOR)GetClassLongPtrW(hwnd, GCLP_HCURSOR)`, which is `IDC_ARROW` for `gy_open`, today's line 4213), or `LoadCursorW(NULL, IDC_ARROW)` when the class has none (an attached app may register its class with no cursor). Offscreen (`hwnd == NULL`) it only counts, so the offscreen test can see the decision. |
| `static int gy__move_msg(HWND, UINT, WPARAM, LPARAM)` | before `gy__wndproc` | the fast path for `WM_MOUSEMOVE`, outside `GY__SMALL` code (gy__handle is built for size): TrackMouseEvent if not tracking, then `gy__input_move`. `gy__wndproc` and `gy_event` call it before `gy__handle`. |

**The `gy__ask` sites, in full** (today's lines):

| Line | Where | Becomes |
|---|---|---|
| 1245 | `gy__monitor_update`, monitor factor changed | `gy__ask(2)` |
| 2533 | `gy_scroll_end`, scroll moved | `gy__ask(1)` |
| 2784 | the size fit (`fit_want` changed) | `gy__ask(2)` |
| 2973 | tiles: a tile closed or moved | `gy__ask(1)` |
| 3002 | tiles: layout loaded / reset | `gy__ask(1)` |
| 3402 | the zoom keys | `gy__ask(1)` |
| 3936 | `gy_end`, the held-button leave | `gy__ask(1)` |
| 4049 | the IME | `gy__ask(2)` |
| 4063 | `gy__handle`, `gy_wake` message | `gy__ask(1)` |
| 4071 | `gy__handle`, `WM_MOUSEMOVE` | replaced by `gy__move_msg` -> `gy__input_move` |
| 4077 | `gy__handle`, `WM_MOUSELEAVE`, the `passes = 2` after both branches | split by branch (2.4): the held branch (`leave_pending = 1`) `gy__ask(2)`; the free branch `gy__input_move(-32768, -32768)` and no `gy__ask` |
| 4084 | `gy__handle`, button down and double-click (one case) | `gy__ask(2)` |
| 4088 | `gy__handle`, button up | `gy__ask(2)` |
| 4089 | `gy__handle`, `WM_MOUSEWHEEL` | `gy__ask(2)` |
| 4092, 4093 | `gy__handle`, key down, key up | `gy__ask(2)`, `gy__ask(1)` |
| 4104 | `gy__handle`, `WM_CHAR` | `gy__ask(2)` |
| 4108 | `gy__handle`, `WM_SIZE` | `gy__ask(2)` |
| 4145 | `gy__handle`, `WM_DPICHANGED` | `gy__ask(2)` |
| 4148 | `gy__handle`, `WM_SETTINGCHANGE` | `gy__ask(1)` |
| 4194 | `gy_attach` | `gy__ask(2)` |
| 4243 | `gy_open` | `gy__ask(2)` |
| 4264 | `gy_frame`, an animation is due | `gy__c.anim_on = 0; gy__ask(1);` |

The two decrements stay as they are: `gy_begin`'s attached-loop `passes--` (3462) and `gy_frame`'s
`passes--` (4269). A site a later edit adds that isn't in this table fails `speed_raw_reads` (4.1).

### 2.4 Existing functions that change, and how

- **`gy__mouse_in`**: its three `gy__inside(..., gy__c.mx, gy__c.my)` tests become `gy__at(...)`,
  in the same order and with the same early returns. Recording only the tests that really ran is
  enough: if each of them gives the same answer at the new place, the code takes the same path.
- **The other raw reads.** Today 21 lines read `gy__c.mx` or `gy__c.my`. After S2 they are:
  - `gy_input_mouse` (writes them) and `gy_input_button` (press place for double-clicks; a press is
    an edge and always runs a frame): unchanged.
  - Rect tests become `gy__at`: `gy__tile_chrome` and the tile drag-and-drop code after it (the
    tests at today's lines 3157, 3165, 3170, 3174, 3176) and the popup test in `gy_end` (3918).
  - Number reads become `gy__mxr()` / `gy__myr()`: `gy__slider_core` (2001), `gy__number_core`
    (2085, 2086), `gy__edit_core` (2191), `gy__tip_draw` (2310, 2311), `gy_context_begin` (2390),
    `gy_scroll_end` (2542), `gy__split_px` (2623), the tile divider drag in `gy__tile_chrome` (3105).
  - New: `gy__cursor_back` (2.3) reads `gy__c.mx` / `gy__c.my` raw for its client check. Not
    through `gy__mxr` / `gy__myr`: those set `hit_raw[hcur]`, and it runs after `gy__render`,
    near the `hcur ^= 1`, so it would mark a list for no reason and stop every next move from
    being skipped. It draws nothing, so the raw read is safe.
  - Test `speed_raw_reads` (4.1) keeps it that way for every later group.
- **`gy__state`** (1084): the snapshot is taken in one place, before the slot is written, on all
  three paths (found, new, evicted). On a slot's first use in this frame, and only when
  `only_moves` is set:
  ```c
  static void gy__st_snap(gy__st *s) {           /* s is not yet written by this frame */
      if (gy__c.nst_before < GY__ST_SNAP) {
          gy__c.st_before[gy__c.nst_before] = *s;
          gy__c.st_slot[gy__c.nst_before] = (int)(s - gy__c.states);
      }
      if (gy__c.nst_before <= GY__ST_SNAP) gy__c.nst_before++;   /* stops at GY__ST_SNAP + 1: overflow */
  }
  ```
  - Found (`s->id == id`): `if (only_moves && s->seen != frames) gy__st_snap(s);` then set `seen`.
  - New (`!s->id`): `if (only_moves) gy__st_snap(s);` **before** the memset. Its "before" is the
    empty slot (id 0), so `gy__carry_same` sees the new id and reads it as a change. That is
    conservative: a widget seen for the first time keeps the second pass.
  - Evicted (the oldest-slot reuse at 1093): `if (only_moves) gy__st_snap(oldest);` **before** the
    memset, so the "before" holds the old id and old contents, never the cleared slot.
  - No write ever goes to `st_before[GY__ST_SNAP]` or `st_slot[GY__ST_SNAP]`; the counter alone
    goes one past the end, and `gy__carry_same` reads `nst_before > GY__ST_SNAP` as "changed".
  The branch costs one load and one test per call when `only_moves` is 0. It is measured (4.5).
- **`gy_hovered`**: `int a = gy__mouse_in(gy__c.last); hover_sig = gy__mix(hover_sig, a + 1); return a;`
  Measured (4.5).
- **`gy_input_button`, `gy_input_key`, `gy_input_char`, `gy_input_wheel`**: set `gy__c.edge = 1`.
- **`gy_begin`**: swap `frame` and `frame_prev` (a struct swap of the two arena descriptors), then
  empty `frame` as today. Clear `hits[hcur]`, `hit_raw[hcur]`, `hover_sig`, `again`, `nst_before`,
  `cur_shape` (first `cur_prev = cur_shape`). If `only_moves`: `gy__carry_take(&carry0, 0)`, `carry_ntl = ntl`, and when
  `ntl > 0` copy `tn` and `tl[0..ntl)`. Measured (4.5).
- **`gy_end`**, after the tile clean-up and before `gy__render`, `gy__settle()`:
  ```c
  static void gy__settle(void) {
      if (gy__c.only_moves && gy__c.passes == 1 && (gy__c.speed & GY_SPEED_SETTLE) && !gy__c.edge
          && !gy__c.again && gy__c.hover_sig == gy__c.hover_sig_prev && !gy__c.want_full && gy__carry_same())
          { gy__c.passes = 0; gy__c.settles_skipped++; }
      gy__c.only_moves = 0;
      if (gy__c.again) gy__ask(1);
  }
  ```
  After `gy__render`: `hover_sig_prev = hover_sig; hits_max = max(hits_max, nhits[hcur]); hcur ^= 1;`
  then the list is kept **only when render says so**: `gy__render` now returns an `int`, 1 when it
  finished with the tile tables in place (a same list, a full redraw or a dirty-tile frame), 0 on
  every early return (the `ord` push failed, or `gy__tiles_ready` failed so `tile_prev` is NULL).
  On 1: `inst_prev = inst`, `ninst_prev`, `clips_prev`, `nclips_prev`, `w_prev`, `h_prev`,
  `bg_prev`. On 0: `inst_prev = NULL`, whatever it was. A successful full redraw returns 1 and keeps
  its list (its pixels and `tile_prev` are both right). Clear `edge` with the other per-frame input
  at the end. `gy_end` runs `gy__carry_same` only on move frames whose next pass is the settle
  (measured, 4.5). When `test_norender` is set (test only, 4), `gy_end` skips `gy__render`,
  `frames++` and the present; the driver restores everything after such a frame anyway.
- **`gy__render`**, in this order:
  1. `tiles_x`, `tiles_y`, `nt` as today.
  2. **`full = !gy__tiles_ready() || tiles_off || want_full;` moves up to here**, above the `ord`
     push (it uses nothing from `ord`; `gy__tiles_ready` sets up `tile_prev`, `tile_cur` and
     `tile_dirty`, so it must run before anything reads them).
  3. `if (!full && gy__same_list())`: memset `tile_dirty` to 0 for the `nt` tiles,
     `dirty_tiles = 0`, `hashed = 0`, `same_lists++`, return 1. No arena push for `ord`, no pass
     over `ninst`. `tile_prev` is left as it is: an equal list gives equal tile hashes, so it is
     already right. (`gy__same_list` itself also checks `tile_prev` and `tile_dirty`, so it can't
     touch a NULL table even if a later edit moves the call.)
  4. The `ord` push and the counting sort, as today. **If the push fails:** `want_full = 1`,
     return 0 (so `gy_end` clears `inst_prev`, and the next frame can't take the same-list
     shortcut over pixels that were never drawn).
  5. The full draw or the tile loop, as today, with `hashed` counting the instances hashed.
     `if (!tile_prev) return 0;` stays where it is (after the full draw) and now returns 0. The
     normal end returns 1.
- **`gy__present`**: `presents++` (S0).
- **`gy__handle`**: `WM_MOUSEMOVE` is handled by `gy__move_msg` first. `WM_MOUSELEAVE`: `leaves++`
  (S0), `tracking = 0` as today; with nothing held it calls `gy__input_move(-32768, -32768)`, so
  leaving from empty space runs no frame; the held case keeps `leave_pending` and `gy__ask(2)`.
  New case **`WM_SETCURSOR`**: when `(HWND)wp == hw` (the cursor is over GUICy's own window, not a
  child control whose `WM_SETCURSOR` bubbled up to an attached app's procedure),
  `LOWORD(lp) == HTCLIENT` and `cur_shape != NULL`: `SetCursor(LoadCursorW(NULL, cur_shape))`,
  `*res = TRUE`, return 1; otherwise return 0 (DefWindowProc gives the class arrow or the child's
  own cursor, as today).
- **`gy_event`**: unchanged code, but its comment in the public header and at the function says
  what 1 means for `WM_SETCURSOR`: "1: GUICy took it; return 0 from the window procedure. For
  `WM_SETCURSOR` that skips DefWindowProc, so the cursor GUICy set stays." `gy_event` drops `res`;
  returning 0 (FALSE) from the procedure for a handled `WM_SETCURSOR` is fine, because the cursor
  is already set and DefWindowProc is not called to reset it. `w_speed_attach` checks this through
  a real app procedure (4.3).
- **The two `SetCursor` calls** (`gy__split_px`, the tile divider) become `gy__cursor(...)`.
  These two are today's only `SetCursor` calls (2631, 3117). Nothing in `guicy.h` sets the arrow
  back: today the arrow returns because each real move sends `WM_SETCURSOR` to DefWindowProc, and
  Windows sends it during the move's hit test, before the `WM_MOUSEMOVE` is read, so before the
  frame. With the new `WM_SETCURSOR` case, the move that leaves a divider is answered with the
  last frame's `cur_shape` (size-WE) and DefWindowProc is skipped. So `gy_begin` keeps the last
  frame's shape in `cur_prev` and then sets `cur_shape = NULL`, and **`gy_end` calls
  `gy__cursor_back()`** right after `gy__render` (and the present). A frame that chose a shape last
  time and none now sets the class arrow itself, so the resize arrows don't stay over plain
  content while the mouse rests. A frame that runs because of the leave (`mx == -32768`) sets
  nothing: the cursor is over another window then.
- **`gy__init`**: `speed = GY_SPEED_ALL`; reserve `frame_prev` like `frame`; `inst_prev = NULL`.
- **`gy_get_stats`**: fills the seven new fields.
- **`gy_shutdown`**: frees `frame_prev` too.

### 2.5 S4, only if the gate in S0 says so

When `ninst == ninst_prev` and at most 64 indexes differ (a `memcmp` per instance against
`inst_prev`, plus a clip compare):
1. Mark as "candidate" every tile under the old and new boxes of each changed instance.
2. Every other tile keeps `tile_cur[t] = tile_prev[t]` (its chain of instances is the same).
3. Recompute the chain for candidate tiles only: walk the list in order and skip an instance whose
   box touches no candidate tile (a per-tile-row candidate bit mask makes that check cheap).

When the lengths differ, or more than 64 changed, the full loop runs as today. Test
`speed_rehash_equal` proves `tile_cur` is byte-equal either way.

---

## 3. How it works with the rest

### 3.1 Why each part is exact

- **S1:** the tile hash is a function of the instance bytes, the clip rects, the frame size and the
  theme background. All four are compared, so equal inputs give equal hashes, and the dirty set is
  empty either way. Images carry their generation in the instance (`b`), and masks carry a hash of
  their bytes (`a`, `b`), so a changed picture is a changed instance. A glyph-atlas reset already
  sets `want_full`, which S1 checks. A render that returned early for any reason (no `ord`, no
  tile tables) clears `inst_prev`, so the shortcut never trusts a list whose pixels or tile hashes
  were not made.
- **S2:** with no public raw mouse read, a frame's output depends on the mouse only through
  `gy__at` answers and `gy__mxr` / `gy__myr` reads. A frame that read the numbers is never
  skipped after. A frame that only asked rect questions gives the same frame for any position with
  the same answers. Skipped moves don't change the list of answers, so the list stays valid for the
  next move. Held buttons, `active` and tile drags always run frames. A mouse-leave with nothing
  held is a move to (-32768, -32768) and goes through the same test: it runs a frame only when some
  recorded rect held the mouse.
  **The cancel** (2.3) uses the same argument once more. Moves to P1 ... Pn were drained in one
  `PeekMessage` loop and some of them asked for a frame, but none has begun. Only the newest
  position is what that frame would see (`gy_input_mouse` overwrites `mx`, `my`; moves carry no
  edge). If the newest position answers every recorded test of the last finished frame as that
  frame did, and `hit_raw` is 0, the frame at it equals the last frame, so dropping the pending
  passes changes nothing. It is the common case on the hidden desktop: a move to P over a widget and
  its `WM_MOUSELEAVE` arrive in the same drain, and the leave to (-32768, -32768) answers like the
  frame before P did. Without the cancel that pair would cost a full UI pass and the S1/S3 compares
  on nearly every measured move.
- **S3:** pass 2 gets the same mouse and no edge inputs, as pass 1 did. `gy_begin` does re-read
  the clock (`now`) for pass 2, so `now` may differ from pass 1's. That is safe without `now` being
  equal: anything drawn from the clock asks `gy_animate` for its next change, and a due animation
  runs as its own frame in `gy_frame` (and in `sp_drive`), whatever S3 decided; the audit's forced
  frame at the same `now` and `sp_fault` check exactly this (4). It differs from pass 1 only
  through state that pass 1 wrote and a widget reads: that is `gy__carry` (now including `troot`,
  `ntl`, `tloaded`, `last_id` and `last`, which nothing resets in `gy_begin`), the touched widget
  states and the tile tree. If all of that is unchanged, pass 2 has the same inputs, so it draws
  the same list. App state is the one input GUICy can't see. Its usual source is `gy_hovered()`
  (bbb_kit's port sets its hint text that way), so a changed `hover_sig` keeps the second pass;
  `gy_again()` covers anything else.
- **Time:** anything drawn from the clock already asks for its own frame with `gy_animate` (caret
  530 ms, tip 500 ms, "Locked" message 2 s). A skipped move never delays those, because `gy_frame`
  runs a due animation as its own frame whatever the input did. The audit driver does the same
  (section 4), so it compares like with like and still catches any drawing that leans on input to
  refresh instead of asking `gy_animate`.

### 3.2 Locks and the gate

Skipping only removes frames that would have changed nothing. It can't add an action, so no
developer lock can be undone through it. Tile actions are keys and clicks, which are edges and
always run both passes. A refusal's "Locked: <name>" message keeps its `gy_animate(2000)`. The
audit tests run the tile scenes with the developer locks on (the `l1_*` scenes).

### 3.3 Scaling (DIPs)

No new sizes. Hit rects and the mouse are both in device pixels, out of the same layout. A
`WM_DPICHANGED`, a zoom key, a font change or a resize all go through `gy__ask` and set `want_full`
or change the frame size, so S1 and S3 step aside, and the next frame's hits are recorded fresh.
The audits run at factors 1, 1.25 and 2.

### 3.4 Keyboard focus

`kfocus` and `kvis` are in `gy__carry`. Tab, Enter and Space are edges. The focus ring is drawn from
carried state only, so a move never changes it.

### 3.5 Theme

No new colours, nothing drawn differently. `gy_theme_set` sets `want_full`. The existing lines of
both hash files (`hashes.txt`, `hashes-old-theme.txt`) stay byte-equal; the new lines are listed in
4.2.

### 3.6 Dirty tiles

S1 and S4 keep `tile_prev` exactly what today's loop leaves there, so the next frame compares
against the same values. The rule "a dirty-tile frame equals a full redraw" is untouched, and
`tiles` and `a1_shapes_dirty` keep checking it. Dirty-tile counts per frame stay the same numbers.

### 3.7 Idle

Nothing new wakes the loop. `WM_SETCURSOR` and a skipped move run no frame. Idle stays 0 frames and
0 presents over 60 s. That is now **counted**, not inferred from CPU time: `w_speed_idle` (4.3)
counts `frames`, `frames_drawn` and `presents` across 60 s in `gy_frame`, and speed_rounds.py
checks the same three counts for `build\demo.exe` (4.5). baseline.py's CPU figure stays as a second
witness only.

---

## 4. Tests

All new offscreen tests are in `tests/speed_tests.inc`, run under the 3 kernel sets like every
test. Pass and fail are on counts and byte-equality, never on milliseconds.

**The test driver** (in `speed_tests.inc`, test code only): `sp_drive(void (*ui)(void), input)` does
one step the way `gy_frame` plus `gy__handle` do, in this order:
1. **Due animations first, as `gy_frame` does** (today's line 4264): if `gy__c.anim_on` and
   `(int)(gy__c.now - gy__c.anim_at) >= 0`, then `gy__c.anim_on = 0; gy__ask(1);` and run the
   passes (`while (gy__c.passes > 0) { gy__c.passes--; ui(); }`). Repeat until no animation is due
   at this `now` (an animation frame may ask for another at the same time; a cap of 8 rounds,
   which fails the test if reached).
2. **Feed the input** the way `gy__handle` does: `gy__input_move` for moves, `gy_input_button` +
   `gy__ask(2)` for presses and releases, the key and char paths for keys.
3. **Run the passes**: `while (gy__c.passes > 0) { gy__c.passes--; ui(); }`.

The walk moves the test clock (`gy__c.test_clock`, `gy__c.now`) only **between** steps, before
step 1, so step 1 sees the new time first, exactly as a real loop that slept until now would.

**Leaves in the driver.** If S0 finds that a `WM_MOUSELEAVE` follows posted moves on the hidden
desktop (4.5), `sp_drive` has a mode `SP_LEAVES` that feeds, after each move, the leave the way
`gy__handle` does (`leaves++`, `tracking = 0`, then the held or free branch), so the offscreen path
is the path the windowed and measured runs really take. Every audit walk runs both with and
without `SP_LEAVES`.

**Audit mode.** After step 1 the last real frame is what the real loop would be showing at this
`now`. So whenever S2 skips a move in step 2, or S3 skips a settle pass in step 3, the driver checks
the skip against a frame forced at the **same** `gy__c.now`.

What a forced frame can touch outside `gy__c` is the catch: the glyph slot table (`gy__c.glyphs`
points into the `perm` arena, today's 975) and the atlas pages (`pages[]`) are outside the struct,
while `shelf_x`, `shelf_y`, `shelf_h`, `npages` and the font `ascii[]` maps are inside it. A by-value
restore alone would roll the shelf back but leave a new glyph's slot in the table, and a later
real frame would pack another glyph over it. Also `gy_end` renders into `px`. So:
- **Glyphs are pre-warmed.** Before a walk starts, the driver runs every scene once at every
  factor in the walk, plus a test string of the digits, `.`, `-`, `%` and the scene's edit-box
  text (the number and slider drags draw new digits), so every glyph the walk can draw is in the
  cache before the first counted step.
- **The forced frame must add no glyph.** The driver reads `glyph_misses` before and after the
  forced frame. If it went up, the forced frame drew a glyph the last real frame didn't draw, which
  is itself a mismatch (the real frame had no such glyph), so it is reported as one, with the code
  point. That keeps the audit sound even if pre-warming missed something.
- **The glyph table is saved too**, as a second guard: the driver copies the
  `GY__GLYPH_SLOTS` entries of `gy__c.glyphs` before the forced frame and copies them back after.
  With the table, the shelf and `npages` all restored, any atlas pixels a forced frame wrote lie in
  space no slot points at, and the next real pack overwrites them before anything reads them. A
  page the forced frame pushed is rolled back with the `perm` arena descriptor, which is inside
  `gy__c`.
- **No render in a forced frame.** The driver sets `test_norender = 1` (2.1, 2.4), so `gy_end`
  records nothing into `px`, the tile arrays or the present. The record is taken after `gy_end`
  returns, from `inst`, `clips`, `gy_test_texts` and `gy__carry` (the full input of a render),
  **plus the same state set that S3 trusts**: the whole `states[]` array, each slot compared with
  `seen` masked, and the tile tree, `tn[]` whole and `tl[0..max(ntl_real, ntl_forced))` as whole
  bytes with `seen` set to `(seen >= 0)` on both copies first, exactly as `gy__carry_same` compares them. So a
  skipped move whose forced frame draws the same list but writes a widget state or a tile field
  fails at once, not later and only if it ever shows in the pixels.
- Around that, the driver saves `gy__c` by value (a struct copy, test code) into a `static gy__ctx`
  save slot, never a local. After this wave `gy__c` holds speed's ~180 kB of bss, and in the full
  build also full's undo ring (17 x 36864 = ~627 kB, full.md:123). A local copy of ~0.85 MB, plus
  G2's 41 kB loader stack (g2.md:252-254), would overflow the 1 MB main-thread stack in
  `gytest_full`. The driver also saves the used bytes of
  `frame` and `frame_prev`, and the `tile_prev` / `tile_cur` / `tile_dirty` arrays, runs `ui()`
  once with `gy_begin` / `gy_end`, records, then restores everything it saved. The forced frame
  changes nothing the real run sees later. A self-check after each restore: `gy__c` `memcmp`-equal
  to the saved copy, and the glyph table equal to its copy.
- The forced record must be byte-equal to the last real frame's record (kept by the driver after
  every real frame). A mismatch is a real stale frame: the real loop at this moment would show the
  old picture and would not draw again until the next edge, wake or animation. It fails the test
  and logs the step, the first differing instance index and the carry field.
- **Second, independent reference:** the driver logs every step (the clock and the input). The
  same log is replayed under `gy_speed(0)`, which runs no forced frames, and the **pixel hash**
  (`px` over `w * h`) after each step must equal the speed-on run's. Not the instance hash: the
  two runs may meet glyphs in a different order, so `u`, `v` and `page` in the instances can
  differ while the pixels are the same. That proves the end pixels; the forced-frame check proves
  that no skipped frame in between would have looked different.
- Check of the check: a planted fault scene (`sp_fault`, test only) draws the caret phase from
  `gy__c.now` **without** `gy_animate`. The audit must report a mismatch on it; if it reports 0,
  the audit itself is broken and the test fails.

### 4.1 Offscreen

| Test | What it proves | How |
|---|---|---|
| `speed_same_list` | S1 is exact and fires | The widget scene twice, unchanged: frame 2 has `same_lists` +1, `hashed == 0`, `dirty_tiles == 0`. The same with `GY_SPEED_SAME` off: `tile_prev[]` byte-equal to the S1 run. Then (a) `gy_image_update` on a drawn image, (b) a clip change with the same instances, (c) `gy_theme_set` with another bg, (d) a forced `ord` push failure (test arena cap) followed by an equal list: none is a same list, and each run's dirty counts equal the S1-off run. Picture golden `speed_same_list`. |
| `speed_move_filter` | S2 decides right | Widget scene at 420x250. `gy__move_matters` is 0 for 20 moves inside empty space and 20 inside the Build button, 1 for each move that crosses the button's edge, 1 for every move while the left button is held, 1 with `GY_SPEED_MOVES` off, 1 after a frame that drew a tip by the mouse (`hit_raw`). **The cancel:** from a frame with the mouse in empty space, a move into the Build button (asks, `passes == 2`, `only_moves` set) then a free leave fed before any frame: `passes == 0`, `only_moves == 0`, `moves_skipped` up by 2, and the next frame's hash equals the last one's. The same pair with the button held, with a key press between the two (`gy__ask`), or with `hit_raw` set: no cancel, `passes` stays. Counts logged and checked exactly. |
| `speed_move_audit` | S2 never skips a frame that would have changed | Audit driver, seeded walk of 2,000 moves, with a press/release every 50 moves and the test clock moved 0-3,000 ms at random between steps, over: the widget scene, the v1 widgets scene (combo open and closed, context menu, tip showing, focused edit box with caret, slider and number drags, scroll region), the `tile_layout`, `tile_stack` and `tile_zoom` scenes, the `l1_split_lock` and `l1_layout_lock` scenes, and a copy of the demo scene at 1540x950. Each at factors 1, 1.25 and 2, with and without `SP_LEAVES`. In the `SP_LEAVES` walks the driver feeds each move and its leave in one step 2 (as one `PeekMessage` drain does), so the cancel runs there, and every cancel is checked like a skip: a forced frame at the newest position against the last real frame's record. Cancels are counted inside `moves_skipped` and also logged on their own per scene. 0 mismatches against the forced frame, per-step pixel hashes equal to the `gy_speed(0)` replay, `moves_skipped > 0` in every scene; the skip rate per scene is logged. **Plus a tip walk:** in the widget scene, the mouse moves into a tipped button and then makes small moves that stay inside it (each one skipped) while the clock moves past the 500 ms tip threshold in 100 ms steps, then on past it, then out. Checks: the moves before the tip are skipped, the tip's own `gy_animate` frame draws it, the first move after that is not skipped (the tip frame read the mouse, `hit_raw`), `tip_id` and `tip_since` are the same as in the `gy_speed(0)` replay at every step, and 0 mismatches. Then `sp_fault`: at least 1 mismatch. |
| `speed_settle_audit` | S3 never skips a pass that would have changed | The same driver, scenes and walk, checking settle skips: 0 mismatches, per-step hashes equal to the replay, `settles_skipped > 0` in every scene. |
| `speed_hover_app` | apps that read hover still settle | A scene like bbb_kit's: a hint line at the top, set from `gy_hovered()` by widgets drawn below it. Walk across 6 areas: each step's final pixels equal the `gy_speed(0)` run of the same walk (hash per step), and `settles_skipped` is 0 on area changes. A second scene sets its text from a counter that changes during the frame and calls `gy_again()`: equal to `gy_speed(0)` per step. |
| `speed_carry_fields` | the carry compare sees the fields review found | Unit checks on `gy__carry_same` with a hand-built state: changing only `troot`, only `ntl` (a tile added past the old count), only `tloaded`, only a tile's `seen` from -1 to a frame, only `last_id` / `last`, or evicting a state slot, each gives "changed". Changing only a tile's `seen` from frame n to n+1 gives "same". A carry whose padding bytes are filled with 0xAA before `gy__carry_take` compares equal to a clean one. `sizeof(gy__carry)` equals the written-out sum of the `sizeof` of every member (no hole inside; a new field must be added to the sum). The same member-size-sum check for `gy__tile` and for `gy__tnode`, since `gy__carry_same` compares tiles and nodes as whole bytes (2.3): a hole or tail padding (after G2's one-byte `nshow`, say) fails it until the field is placed or padded out by hand. Changing only one tile's `name`, `tab_of`, `lock` or `rw` gives "changed". 300 new state slots in one move frame: `nst_before == GY__ST_SNAP + 1`, `st_before[]` untouched past its end (a guard canary after the array, test build only), result "changed". |
| `speed_off_equal` | the shortcuts change no pixel | The `tiles` path, `click_check`, `v1_popup_trap`, `tile_keys` and `l1_fuzz` (its 10,000 events) run through the driver with `GY_SPEED_ALL` and with 0: the frame hash after every input is equal. |
| `speed_raw_reads` | no later code reads the mouse or asks for frames behind the filter's back | Reads `guicy.h` from the repo folder. (a) Every `gy__c.mx` / `gy__c.my` is allowed only in `gy_input_mouse`, `gy_input_button`, `gy__at`, `gy__mxr`, `gy__myr`, `gy__move_matters`, `gy__cursor_back`; any other is a FAIL naming the line. `gy__cursor_back` is safe to allow: it runs in `gy_end` after the frame's output, sets only the OS cursor and draws nothing, so S2 does not need to see its read. (b) Lines that call `gy__inside` with the mouse, outside `gy__at`'s own body (found by name, as in (a)): must be 0. (c) Every write `gy__c.passes =` (and `gy__c.passes +=`) is allowed only inside `gy__ask`, `gy__input_move` and `gy__settle`; the two `gy__c.passes--` decrements (in `gy_begin` and `gy_frame`) are allowed by name; any other write is a FAIL naming the line. |
| `speed_cursor` | a skipped move keeps the resize arrows | Split scene: hover the divider, `cur_shape == IDC_SIZEWE`; 10 moves along the divider are skipped and `cur_shape` stays; The `hw == wp` rule with real values: a fake non-NULL `hw = (HWND)(uintptr_t)0x1230` (the `WM_SETCURSOR` path calls only `SetCursor` / `LoadCursorW`, never anything on `hw`): `gy__handle(hw, WM_SETCURSOR, (WPARAM)hw, HTCLIENT)` returns 1 with `res == TRUE`; `wp = 0x1240` (a child's) returns 0; `wp = 0` returns 0; `HTCAPTION` returns 0; over empty space after a frame it returns 0. The NULL == NULL case is run once too, only to show it is no special path. The real window handle is covered by `w_speed_cursor` and `w_speed_attach` (4.3). **The arrow comes back:** a frame with the mouse on the divider (`cur_shape == IDC_SIZEWE`, `cur_backs` read), then a move off it into empty space and one frame, with no `WM_SETCURSOR` sent: `cur_shape == NULL` and `cur_backs` up by exactly 1. One more frame there: `cur_backs` does not move (`cur_prev` is NULL now). A frame after a leave (`mx == -32768`) right after a divider frame: `cur_backs` does not move. Both cases also with the tile divider of the `tile_layout` scene. |
| `speed_demo_path` | the saving, in counts | The demo scene at 1540x950, the 600 moves of baseline.py's formula (`x = w*(0.1+0.8*((i*37)%100)/100)`, same for y with 53). Logged: frames, UI passes, moves skipped, settles skipped, same lists, instances hashed, dirty tiles, hits per frame (median and `hits_max`), against the `gy_speed(0)` run. Pass: UI passes at most half of the old run's, and the final pixel hash equal. Run a second time with `SP_LEAVES` (a leave after each move, if S0 found that the hidden desktop does that): logged the same way, with leaves; pass there is no more UI passes than the `gy_speed(0)` run with the same leaves, and the final pixel hash equal. The leaves run is the one that predicts the measured path; the plain run is what a real mouse on a real desktop gets. Both sets of numbers go into BENCH.md beside the timing (4.5). |
| `speed_rehash_equal` (only with S4) | S4 gives the same tile hashes | The `speed_move_audit` walk with S4 on and off: `tile_cur[]` and `dirty_tiles` byte-equal after every frame. |

### 4.2 Existing tests and goldens

- All 69 offscreen and 5 windowed tests pass with the defaults on, and their lines in
  `hashes.txt` stay byte-equal. `gytest --old-theme` stays equal to the existing lines of
  `hashes-old-theme.txt`.
- **New golden lines.** Only one new test is a picture: `speed_same_list`.
  - `tests/golden/hashes.txt` gets the line `speed_same_list <hash>` (made by the normal run).
  - `tests/golden/hashes-old-theme.txt` gets the line `speed_same_list <hash>` (made by
    `gytest --old-theme`), so the old-theme run doesn't report it as missing.
  - The other new tests check counts and equality between runs, not stored hashes, so they add no
    golden lines. The commit that adds `speed_same_list` adds both lines in the same commit.
- New flag **`gytest --speed-off`**: runs the whole suite under `gy_speed(0)`; every hash must match
  the same golden. This proves the shortcuts are look-neutral for every test, not only the new ones.
- `old_layouts` loads every saved line with the same geometry. Speed touches no layout code.

### 4.3 Windowed (`gytest --windowed`, on its own desktop)

| Test | What it proves | How |
|---|---|---|
| `w_open` (changed) | the old two-pass `gy_frame` path is still exact | It calls `gy_frame` twice per posted move, so it now starts with `gy_speed(0)`. Its golden and checks are unchanged. |
| `w_speed_open` | the real window path with the shortcuts on | `gy_open` 420x200, `w_path`. Per step: post the messages, pump them with `PeekMessageW` / `DispatchMessageW`, then `while (gy_wants_frame()) { gy_frame(); w_body(); gy_end(); }`. A watchdog thread posts `gy_wake` after 5 s and the test fails if it fires. Final instance hash and pixel hash equal `w_offscreen`'s; `frames` and `frames_drawn` logged; frames below `2 * W_STEPS`. |
| `w_speed_attach` | `gy_event` filters the same way, and answers `WM_SETCURSOR` through an app's procedure | `gy_attach` to the test app window. Real `WM_MOUSEMOVE` by `SendMessageW` through the app's procedure and `gy_event`, frames only while `gy_wants_frame()`. The same final hashes as offscreen; with `gy_speed(0)` exactly 2 frames per input. Then the split scene in the attached window, with every move below made under **the cursor-check rule** (after this table): after a frame over the divider, `SendMessageW(hwnd, WM_SETCURSOR, (WPARAM)hwnd, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE))` goes through the app's procedure, which returns 0 because `gy_event` returned 1; DefWindowProc is not called, and `GetCursor()` is the size-WE cursor. Over empty space `gy_event` returns 0, the app calls DefWindowProc, and the cursor is the class arrow. Then a child window of a **test-registered class** `gytest_ibeam` (`WNDCLASSW.hCursor = LoadCursorW(NULL, IDC_IBEAM)`, its own class, so no other window's cursor changes; not `STATIC`, whose class cursor is the arrow and is shared by every `STATIC` in the process) inside the attached window. While GUICy's last frame chose the size-WE cursor, `SendMessageW(parent, WM_SETCURSOR, (WPARAM)child, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE))`: `gy_event` returns 0, the app calls DefWindowProc, which sets the class cursor of the window in `wParam`, and after the send `GetCursor() == LoadCursorW(NULL, IDC_IBEAM)` (it becomes the I-beam; GUICy did not keep its size-WE cursor over the child). |
| `w_speed_cursor` | `WM_SETCURSOR` through `gy_open`'s own window | The split scene in a `gy_open` window, with every move below made under **the cursor-check rule** (after this table): after a frame over the divider, `SendMessageW(WM_SETCURSOR, hwnd, HTCLIENT)` returns TRUE and `GetCursor()` is the size-WE cursor; over empty space the class arrow. **No message in between:** a frame over the divider (`GetCursor()` is size-WE), then a posted move into empty space, pumped, and its frame run, with **no** `WM_SETCURSOR` sent by the test after the frame: `GetCursor() == LoadCursorW(NULL, IDC_ARROW)`. (A posted move sends no `WM_SETCURSOR` of its own, so only `gy__cursor_back` can have set the arrow; risk 9.) |

**The cursor-check rule** (`w_speed_cursor` and `w_speed_attach`, for the move onto the divider,
the move into empty space, and the divider frame before the child-window send). The real cursor is
never over the hidden window. So when GUICy is not tracking, each move calls TrackMouseEvent
(today `gy__handle` 4065-4069; in this spec `gy__move_msg`, 2.3), and Windows may post a
`WM_MOUSELEAVE` at once. The leave sets `tracking = 0` (4073), so the next move asks again. The
test's pump would drain that leave, and its frame would run at `mx == -32768`: the divider frame
would never end hot, and after the move into empty space `gy__cursor_back` would do nothing
(it needs `mx != -32768`, 2.3). The checks would then fail on the hidden desktop, which is the
case 3.1 calls common. So, for each of these moves:
1. First pump the queue empty and run frames while `gy_wants_frame()`, so no leave from an
   earlier move is still waiting.
2. Set `gy__c.tracking = 1` (test code may touch `gy__c`, as the offscreen tests do; gytest.c
   defines `GUICY_IMPLEMENTATION`). `gy__move_msg` then skips TrackMouseEvent, and no leave is
   asked for.
3. Read `gy_get_stats().leaves`, deliver the move (posted for `w_speed_cursor`, `SendMessageW`
   through the app's procedure for `w_speed_attach`), pump, and run its frame.
4. Read `leaves` again. Log both values. The check fails if `leaves` moved, so a leave can't slip
   in unseen, and the cursor checks run only after this.
At the end of each test, `gy__c.tracking = 0` again, so the window asks for tracking on its next
real move as today. This rule is test code only: nothing in `guicy.h` changes, and `w_speed_idle`
(which counts leaves as `L`) does not use it.
| `w_speed_idle` | **idle is 0 frames and 0 presents**, counted | `gy_open` 420x250 with the v1 widgets scene (no focused edit box, so no caret animation) and the split scene beside it. Run frames until `gy_wants_frame()` is 0 and no animation is pending (`gy_get_stats().next_wake_ms == 0`). Before the wait the last frame is run with the mouse in **empty space** (a posted move to a point no widget, divider or tile rect covers, checked by `gy__move_matters` against every recorded rect being 0), so a mouse-leave can't hit a widget either. Read `frames`, `frames_drawn`, `presents`, `moves`, `moves_skipped`, `leaves`. A watchdog thread then sleeps: at 20 s it sends `WM_SETCURSOR` (HTCLIENT, `wp` = the window) to the window, at 30 s it posts a `WM_MOUSEMOVE` to the same empty-space point and one to a second empty-space point (both skipped moves), and at 60 s it posts `gy_wake`. The main thread is in one `gy_frame()` call the whole time. When it returns: the elapsed time is at least 60 s (it woke for the watchdog's wake and nothing earlier), and `frames`, `frames_drawn` and `presents` equal the values before the wait (the wake's own frame has started but not ended, so it is not counted yet). The move counts include the leaves: with `L` = how much `leaves` went up during the wait (0, 1 or 2 on the hidden desktop, logged), `moves` went up by exactly `2 + L` and `moves_skipped` by exactly `2 + L`. `L` is not fixed in advance, because whether Windows posts the leave depends on the desktop; what is fixed is that every move and every leave was skipped. Then `gy_end` and the test ends. A second watchdog at 90 s posts `WM_QUIT` and fails the test if it fires. This test takes 60 s; `gytest --windowed` runs it last and prints that it is waiting. |

### 4.4 The driver's own clock rule, once more

Every audit test, offscreen or windowed, follows the same order: time moves, due animations run,
input is fed, passes run. A test that feeds input before running a due animation is wrong by
construction; `sp_drive` is the only way the speed tests feed input, so the rule holds in one place.

### 4.5 Measurement (S0, then again after each part)

**Counters:** `gy_stats` fields above.

**gystress, new section "5. Input path at 1540x950, demo scene".** All offscreen, AVX2, the same
seeded inputs for every build.

- **The path.** The 600-move path of `speed_demo_path`, once plain and once with a leave after each
  move (`SP_LEAVES`, the rows marked "with leaves"; this pair stays even if S0 finds no leaves, so
  the cost of a leave is known). Per move: UI passes, `gy_end` ms, total ms (median, p95). Logged next to the timing, so a reader can see which part gave the saving: moves
  skipped (S2), settles skipped (S3), same lists (S1), instances hashed, dirty tiles, and hits per
  frame (median and `hits_max`). The last one shows whether a scene ran into `GY__HITS`; a scene
  that did is flagged "hit list full: no move skips" in the log, so its numbers aren't read as
  "S2 doesn't help". Rows for 0.5.0 behaviour (`gy_speed(0)`) and each part.
- **The per-frame cost of everything new** (the hot-path rule). A test-only define
  `GY__SPEED_OUT` compiles the new per-frame code to nothing: `gy__at` records nothing, `gy__st_snap`
  and its branch are gone, `gy_hovered` doesn't mix, `gy_begin` takes no carry and copies no tiles,
  `gy__settle` / `gy__carry_same` don't run, and `gy__same_list` returns 0 before its compare.
  gystress is built twice, with and without it, and runs three scenes, each as move frames with
  `only_moves` set (the path where snapshots and carry run) and as plain frames:
  1. 1,000 buttons (every one a `gy__mouse_in` and so a `gy__at`);
  2. 1,000 stateful widgets: 250 each of check box, slider, number box and edit box (every one a
     `gy__state` call), each with a `gy_hovered()` after it;
  3. the `tile_layout` scene with 8 tiles, 2 tab stacks and a zoomed tile, so `tn[]` / `tl[]` are
     copied and compared every move frame.
  For each scene: UI pass time and `gy_end` time, median of 200 frames, full build against
  `GY__SPEED_OUT`. **The gate: under 3 % more per frame in every scene.**
  - The recording half (`gy__at`, `gy__mxr`/`gy__myr`, the `hits` lists) is gated before **S2**
    lands, on scene 1.
  - The settle half (`gy__st_snap`, `hover_sig`, `carry0`, the tile copy, `gy__carry_same`) is
    gated before **S3** lands, on scenes 2 and 3.
  - The S1 compare is gated before S1 lands, as `gy_end` time on a frame that is not a same list
    (the compare fails at the first differing instance, so it is usually short).
  A part that misses its gate is reworked before it lands; the number goes into BENCH.md either way.
- **The S4 gate** is read here: hash time as a share of a hover-change move.

**tools/baseline.py** gets:
- `GY_MOVES` (env, default 600, as today's hard-coded `MOVES`) for the move count. **`GY_MOVES=0`
  is the idle-only mode** (below).
- process cycles by `QueryProcessCycleTime` beside `GetProcessTimes`: `move_cycles_each`.
  `GetProcessTimes` counts in 15.6 ms ticks, so 600 moves at 0.05 ms are only 2 ticks. That is why
  compare.md's ranges are 0.021-0.104. 6,000 moves give 2.6 us steps, and cycles have no steps.
- **Both figures use measured spans, not nominal ones.** Today (lines 152-168) the idle rate is
  `idle / IDLE_S` and the move window is taken as `MOVES * MOVE_GAP + 1` seconds. At 6,000 moves
  that is 100 s nominal, and `time.sleep(1/60)` drifts (it rounds up to the timer tick), so the idle
  share taken off would be scaled wrong. New: `perf_counter` is read with the CPU time and the
  process cycles at both ends of the idle window (`idle_span`) and at both ends of the move window
  (before the first `PostMessageW`, after the trailing `sleep(1)`: `move_span`). Then
  `idle_ms_rate = idle_cpu / idle_span`, `idle_cyc_rate = idle_cycles / idle_span`,
  `busy_ms = move_cpu - idle_ms_rate * move_span`, `busy_cyc = move_cycles - idle_cyc_rate *
  move_span`, `move_cpu_ms_each = busy_ms / MOVES`, `move_cycles_each = busy_cyc / MOVES`. The JSON
  line also carries `idle_span_s` and `move_span_s`, so a drift is seen. The same code runs for all
  three exes, so the columns mean the same thing for each. (This also changes the existing
  `move_cpu_ms_each` slightly; compare.md's new row says it was taken with measured spans.)
- **The idle-only mode (`GY_MOVES=0`).** It skips the move window and the divide by `MOVES` (no
  `move_*` fields in the JSON line). After the idle window it writes `idle_to`, then posts
  `WM_CLOSE` to the app's window and waits up to 10 s for the process to exit; the JSON line gets
  `closed_clean: true` and the exit code. Only if it has not exited does the existing `finally`
  fall back to `TerminateProcess` (`closed_clean: false`). Move runs (`GY_MOVES > 0`) keep today's
  `TerminateProcess` end; they never set `GY_STATS_FILE` (below), so nothing reads an exit line
  from them.
- `GY_STATS_FILE` (env): passed to the app under test. `examples/demo.c` reads it at start. Its
  loop becomes `while (gy_frame()) { ...the UI...; gy_end(); stats_line(); }`. Calling `gy_end`
  at the end of the body is the same work `gy_frame` does today at its top (`if (in_frame)
  gy_end()`, which then finds nothing to end), so demo.exe draws and presents exactly as before;
  it is done always, not only with the variable set, so the measured exe is one build. When the
  variable is set, `stats_line` appends `t=<GetTickCount64> frames=<n> drawn=<n> presents=<n>
  moves=<n> skipped=<n> leaves=<n>` right after that `gy_end`, so **a line follows every `gy_end`
  in the run**, and one more, the exit line, after `gy_frame` returns 0 and before
  `gy_shutdown`. Presents happen only inside `gy_end` (`gy__present` has the one call site in
  `gy_end`; `WM_PAINT` only copies the existing picture and is no frame). A line follows every
  `gy_end`, frames and presents are both counted in `gy_end`, so between two lines nothing is
  counted that the second line doesn't show.
- **The leave question (S0).** One `GY_STATS_FILE` move run of `build\demo.exe` (600 moves) on
  baseline.py's hidden desktop, and the same in gytest's windowed desktop with a small loop of 100
  posted moves: the ratio `leaves / moves` is written to BENCH.md. Near 1 means a leave follows
  every posted move (the real cursor is never over the hidden window, so `TrackMouseEvent` reports
  a leave at once); then `SP_LEAVES` is the model for `speed_demo_path` and gystress, and
  compare.md says so. Near 0 means it doesn't, and the plain model is the measured one. This one
  leave run is a move run with `GY_STATS_FILE` set; it is not timed and reads only the counts,
  from the last line written before the trailing `TerminateProcess` (no exit line needed).
- baseline.py writes `idle_from` and `idle_to` (also `GetTickCount64`, through ctypes) around its
  idle window. Writing the stats file costs time, so `GY_STATS_FILE` is set only on the idle-only
  runs and the untimed count runs, never on the timed move runs.

**tools/speed_rounds.py** (new): 9 rounds. Each round runs `<gui-compare>\build\win32_native.exe`,
`work\speed\demo-0.5.0.exe` and `build\demo.exe`, one at a time, in an order rotated each round. It
uses baseline.py with `GY_IDLE_S=10` and `GY_MOVES=6000`, all on baseline.py's own hidden desktop,
one run at a time, no priority or affinity changes.
- **The before-exe** is built from the 0.5.0 release commit (5cfd825), before S0, in a worktree under
  `work\speed\v050\` (`git worktree add`, built there with the same build.cmd and clang), and copied
  to `work\speed\demo-0.5.0.exe`. So S0's own counters are part of what is measured, not of the
  baseline. The S0 commit's report also lists S0 against 0.5.0 on the same 9 rounds; the bar for S0
  is "no slower than the noise between rounds" (its counters are a few increments per frame).
- **Idle, counted:** then one 60 s idle-only run (`GY_MOVES=0`, `GY_IDLE_S=60`) per GUICy exe with
  `GY_STATS_FILE` set (the 0.5.0 exe has no such hook and gets the CPU-time figure only, from the
  same idle-only mode). Two checks, both must hold:
  1. **No stats line has a `t` inside `[idle_from, idle_to]`.** This alone proves 0 frames and
     0 presents in the window, because a line follows every `gy_end` and both counts move only
     inside `gy_end` (above).
  2. **The exit line equals the last line before `idle_from`** in `frames`, `drawn` and
     `presents`, less the frames the close itself ran. With `gy_frame` today that is 0:
     `WM_CLOSE` sets `closed`, and `gy_frame` returns 0 before any frame begins, so the exit line
     must equal the pre-idle line exactly. The script computes `exit - pre` and requires 0; it is
     the second witness, and it also catches a `gy_end` whose line failed to be written. A run with
     `closed_clean: false` (no exit line) fails this check and says "no exit line: the app did not
     close within 10 s".
  Any line in the window is printed with its time and counts, and fails the idle check (the script
  exits non-zero for the idle check only; times never fail it).
- It writes `bench/speed/results.jsonl` and prints median [min-max] of ms per move and cycles per
  move, and beside them, from one `GY_STATS_FILE` move run per GUICy exe (outside the timed runs),
  the frames, UI passes and skip counts for the same 6,000 moves, so the timing and the reason for
  it sit in one table. About 60 minutes.

**The bar:** GUICy's median of both figures under Win32's, in the same 9 rounds. If it isn't, the
report says so plainly, with the numbers. The suite never fails on time. The result goes into
BENCH.md ("speed" section) and as a new row in bench/compare.md with the date and the commit.

**The two apps don't take the same path, and compare.md says how.** GUICy calls `TrackMouseEvent`
on a move when it is not tracking, so on the hidden desktop it may get a `WM_MOUSELEAVE` back after
each posted move (the S0 ratio says whether it does), and each leave is one more message, one more
`TrackMouseEvent` on the next move, and a frame whenever the mouse was over a widget. The Win32
controls app makes no `TrackMouseEvent` call in its own code (themed common controls may track for
hot-lighting inside comctl32; that app is not changed to count them, because adding a hook would
change what is measured). compare.md gets a short paragraph stating GUICy's leaves per 1,000 posted
moves, that the Win32 app's own code asks for none (its controls' internal tracking, if any, is in
its figure but not counted), and
that a real mouse on a real desktop brings no leave while the cursor stays inside the window. If
GUICy loses the bar only through leaves, the report says that with the numbers of both
`speed_demo_path` runs, not a reworded bar.

---

## 5. Size estimate (kB = 1,000 bytes of `guicy.o` code + data, -O2)

| Part | kB |
|---|---|
| S0 counters (`presents`, `leaves`, the stats fields) | 0.05 |
| S1 same list (compare, keep the previous list, arena swap, render's return value and the reset in `gy_end`, `test_norender`) | 0.35 |
| S2 move filter (`gy__at`, raw readers, `gy__move_matters`, `gy__input_move`, `gy__move_msg`, 25 `gy__ask` sites) | 0.9 |
| S3 settle (`gy__carry` with the new fields, take and compare, `gy__st_snap` on three paths, hover signature, `gy__settle`) | 0.9 |
| `WM_SETCURSOR`, `gy__cursor`, `gy__cursor_back` | 0.2 |
| `gy_speed`, `gy_speed_get`, `gy_again`, 7 stats | 0.25 |
| **Total without S4** | **about 2.7** |
| S4 re-hash (only if the gate says so) | +0.7 |

bss grows by about 180 kB (hit lists at 4,096, snapshots, the tile copy), which takes no file space.
Test code, gystress, the demo's stats hook and the tools are outside `guicy.o` (the demo hook adds
about 0.3 kB to demo.exe).

---

## 6. Dependencies on other groups

**Speed needs nothing from any group.** It is best built **first**, so every later group writes its
code against the new rules, and `speed_raw_reads` catches the ones that don't.

What every other group (g1 g2 t1 p1 full t2 t3 t4w5 t5 t6 w1 w2 w3 w4 w6) must do:
1. Compare the mouse with a rect only through `gy__at` (or `gy__mouse_in`). Read it as a number only
   through `gy__mxr` / `gy__myr`.
2. Ask for frames through `gy__ask(n)`, never by writing `gy__c.passes` (`speed_raw_reads` fails
   otherwise).
3. Keep state that a frame writes and a later widget in the same frame reads either in `gy__st`
   (snapshotted by itself) or in `gy__carry` (add the field to the struct in its size group and to
   `gy__carry_take`, and to the member-size sum in `speed_carry_fields`, which catches a hole or a
   forgotten field). Its audit scenes
   must join `speed_move_audit` and `speed_settle_audit`.
4. Anything drawn from the clock asks for its next change with `gy_animate`.
5. Set a cursor only through `gy__cursor`.
6. Anything new on the per-frame path joins the gystress section-5 twin (`GY__SPEED_OUT` is about
   speed's own code; a group measures its own additions the same way).
7. (R1, plans/r1.md 5.4) A change to guicy.h's public part runs `python -I tools\r1gen.py` and commits the
   regenerated Rust bindings (`bindings/rust/src/sys.rs`, `tests/abi.rs`, `tests/abi_table.c`,
   `tests/sigcheck.c`) in the same commit, and either wraps each new function in the safe layer or lists it in
   `bindings/rust/UNWRAPPED.txt` with a reason. `python -I tools\r1gen.py --check` (clang only, no cargo) must
   pass; a group that can run cargo runs `python -I tools\low.py bindings\rust\test.cmd`. A new function that
   keeps a pointer past the call says "keeps the pointer" in its header comment.

Group-specific:
- **g1 (GPU path):** a same-list frame (`dirty_tiles == 0`, `hashed == 0`) skips the upload and the
  Present too. G1 reads the same `tile_dirty` array, which S1 clears. G1's present path counts in
  `presents`, so `w_speed_idle` keeps proving idle for it.
- **t1 (drop zones), p1 (docks), g2 (containers), t5 (floating tiles):** their drags hold a button,
  so frames always run while dragging. Their drop-zone hover before the press must use `gy__at`.
  Any new tile-tree fields read by drawing go in the carry compare.
- **full (user locks, undo ring):** the undo ring and user locks change only on edges. If any of it
  is read by drawing code, it goes in `gy__carry`.
- **w1-w6 (widgets):** any hover animation must use `gy_animate`, not "the next move will redraw".

---

## 7. Risks

1. **A carried field is missed**, so a settle skip leaves a stale frame. Guard: the audit tests over
   every stateful scene at three factors with the forced-frame check at the same clock, the
   `gy_speed(0)` replay, `speed_carry_fields`, and every new group adds its scenes. Escape:
   `gy_speed(GY_SPEED_ALL & ~GY_SPEED_SETTLE)`.
2. **App state GUICy can't see** (the app's own `GetCursorPos`, or state changed mid-frame from
   something other than `gy_hovered`). Covered by `gy_again()` and the README note. bbb_kit's hint is
   covered by itself (`hover_sig`).
3. **App state changed between frames without `gy_wake`** (an app's own timer, worker thread or file
   watcher) used to show on the next mouse move and now shows only on the next edge, animation or
   wake. Guard: the README note, and the bbb_kit and examples check in section 1 before S2 lands.
   Escape for an app that can't be changed: `gy_speed(GY_SPEED_ALL & ~GY_SPEED_MOVES)`.
   **The bbb_kit sites known today** (guicy-port, read 2026-11-28; the S2 walk re-checks them and
   records them in BENCH.md, section 1):
   - timer 4, `live_poll()` then `return 0` in the `WM_TIMER` case: a building card's live note
     changes with no `redraw()`. Hidden today by timer 1's 60 ms redraw while `busy`; shows late
     when `throttle_ok(1)` holds a tick back.
   - `on_line`, a progress line that is not a JSON record: `logw(t); return;` with no `redraw()`.
     With Details shown it appeared on the next mouse move; with S2 only on the next frame from
     something else.
   Both are one-line fixes on guicy-port, given to the bbb session.
4. **Loops that expect two frames per move** block in `gy_frame` until the next input. Only
   `w_open` does this today. The README says it plainly.
5. **The new per-frame code costs time on every frame** (recording, the `gy__state` branch, the
   hover mix, the carry and tile copies, the compare). Measured in gystress against a compiled-out
   twin on three scenes, under 3 % each, gated before S1, S2 and S3 land (4.5).
6. **The hit list fills** on a very busy scene (more than 4,096 tests), so that scene never skips a
   move. Exact either way; gystress logs `hits_max` so it is seen, not guessed.
7. **Windows' own cost may dominate.** A skipped move still pays message dispatch, `WM_NCHITTEST`
   and `WM_SETCURSOR`, as the Win32 app does. If GUICy only ties Win32, that is reported, not hidden.
8. **Noise:** other sessions busy the PC (BENCH.md F1 saw 0.16-0.33 ms). Guard: 9 rotated rounds,
   cycles, 6,000 moves, medians with ranges, and the run time noted.
9. **Posted moves are not real moves.** `PostMessage` skips the hit-test and cursor messages a real
   mouse brings. Both apps are measured the same way, which is fair, but the absolute figure is low
   for both. Said in compare.md.
9a. **Leaves on the hidden desktop.** Posted moves may each bring a `WM_MOUSELEAVE` back (the real
   cursor is never over the hidden window), so the measured GUICy path may be move, leave, move,
   leave, and a leave from inside a widget runs a frame. That would make the measured saving
   smaller than a real desktop's, and smaller than the plain offscreen model. Guard: S0 counts
   leaves and answers the question before S2 is judged; `speed_demo_path`, gystress and every audit
   walk model the leave; `w_speed_idle` counts it; compare.md states it for both apps (4.5).
10. **A second frame arena** doubles the committed frame memory (a few hundred kB). It stays inside
    the 16 MB budget.
11. **The 60 s idle test** makes `gytest --windowed` a minute longer. It runs last and says so; it is
    the only way the idle rule is counted inside the suite.

---

## 8. User decisions

1. **The public claim.** If the 9-round median puts GUICy under Win32 controls per move, should
   README and compare.md say "a mouse move costs less than native Win32 controls" (with the method
   linked)? PLAN-v2 section 1 says claims are made only from numbers measured on this PC, so the
   default is to publish the numbers in BENCH.md and compare.md and leave the README sentence out
   until the user says yes.

---

## Answered review

### Sixth review (2026-11-29)

The P1 is fixed:
- **P1, `speed_raw_reads` (a) fails on `gy__cursor_back`.** Checked against `guicy.h`: today 21
  lines read `gy__c.mx` / `gy__c.my` (1041 to 3918), none a cursor read, so the new
  `gy__cursor_back` client check (2.3) would be the 22nd and outside the allowed list. New:
  `gy__cursor_back` is on the allowed list in 4.1 (a), with why it is safe (after the frame's
  output, sets only the OS cursor, draws nothing); 2.4 names it as a new raw read and says why it
  does not use `gy__mxr` / `gy__myr`; 2.3 now says `gy__at` is the only place a widget or tile rect
  is tested against the mouse. Spec and test text only: size unchanged, about 2.7 kB (5).

### Fifth review (2026-11-29)

The P1 is fixed:
- **P1, the cursor checks fail when a leave comes with each move.** Checked against `guicy.h`:
  the `WM_MOUSEMOVE` case calls TrackMouseEvent whenever `tracking == 0` (4065-4069), and
  `WM_MOUSELEAVE` sets `tracking = 0` (4073) and, with nothing held, moves the mouse to
  (-32768, -32768). `gy__move_msg` (2.3) keeps that tracking rule. On the hidden desktop the real
  cursor is never over the window, so a leave can follow every move and be drained before the
  frame. Then the divider frame never ends hot, and `gy__cursor_back` does nothing at
  `mx == -32768`, so both `GetCursor()` checks could fail. New: the cursor-check rule after the
  4.3 table. `w_speed_cursor` and `w_speed_attach` drain the queue, set `gy__c.tracking = 1`
  before each cursor-check move so no leave is asked for, and fail if `gy_get_stats().leaves`
  moved across the move (both values logged). Test code only: size unchanged, about 2.7 kB (5).

### Fourth review (2026-11-29)

The P1 is fixed:
- **P1, the resize arrows stay after leaving a divider.** Checked against `guicy.h`: the only
  `SetCursor` calls are at 2631 (`gy__split_px`) and 3117 (the tile divider); nothing sets the
  arrow back, so today the arrow comes only from DefWindowProc answering the real move's
  `WM_SETCURSOR`, which comes before the frame. The spec's new case skipped that DefWindowProc
  with the last frame's size-WE cursor, and the next frame set `cur_shape = NULL` but no cursor.
  New: `cur_prev`, and `gy__cursor_back` called from `gy_end` sets the class cursor
  (`GetClassLongPtrW(hwnd, GCLP_HCURSOR)`, the arrow for `gy_open` at 4213; the plain arrow when
  the class has none) when the last frame chose a shape, this one chose none, and the mouse is in
  the client (2.1, 2.3, 2.4). Tested with no `WM_SETCURSOR` after the frame: offscreen in
  `speed_cursor` through the test-only `cur_backs` count, and in `w_speed_cursor` through
  `GetCursor()` (4.1, 4.3). Size: +0.05 kB, total about 2.7 (5).

### Third review (2026-11-28)

The P1 is fixed:
- **P1, the speed_rounds.py idle check could never pass.** Right on all three counts: baseline.py
  ends with `TerminateProcess`, so no exit line was written; the move window follows the idle
  window, so later lines include move frames; and `GY_MOVES=0` would divide by zero. Taken: **both
  of the review's options**, because each covers a gap of the other. (b) baseline.py gets an
  idle-only mode: `GY_MOVES=0` skips the move window and the divide, posts `WM_CLOSE` after
  `idle_to`, waits up to 10 s for the exit, and only then falls back to `TerminateProcess`. (a)
  The primary check is "no stats line has `t` inside `[idle_from, idle_to]`", and the exit line
  equal to the pre-idle line (minus 0 close frames) is the second witness. One more fix was needed
  for (a) to be a proof: demo.c's line was written after `gy_frame` returned, but `gy_frame` runs
  the previous frame's `gy_end` (and its present) at its own top and then sleeps, so the last
  `gy_end` before a quiet spell had no line until the next frame began. demo.c now calls `gy_end()`
  at the end of its loop body and writes the line right after it, so a line truly follows every
  `gy_end` (4.5). The untimed leave/count runs read their counts from the last line before the
  terminate and need no exit line.

P2s taken (all eight; each was right):
- **The cancel on the hidden-desktop leave path** (2.3, 3.1). When the newest move answers every
  recorded test like the last frame and `only_moves` is set, `gy__input_move` sets `passes` and
  `only_moves` back to 0. `moves_skipped` counts the cancelled moves too, through a new internal
  `moves_pending`, so it still means "moves after which no frame ran". Tested in
  `speed_move_filter` (the pair, and the held, edge and `hit_raw` cases that must not cancel) and
  in the `SP_LEAVES` walks of `speed_move_audit`, where each cancel is checked by a forced frame.
- **The forced-frame record** now includes `states[]` (with `seen` masked) and `tn[]` / `tl[]`
  (with `seen` as `seen >= 0`), the same set `gy__carry_same` trusts (4).
- **w_speed_attach's child window** is a test-registered class with `hCursor = IDC_IBEAM`, not a
  `STATIC`; the check is `GetCursor()` == the I-beam after the send, because DefWindowProc sets
  the child's class cursor (4.3).
- **Measured spans** for the idle rate and the move window in both the CPU and the cycles figures,
  with `idle_span_s` and `move_span_s` in the JSON line (4.5).
- **Carry padding:** the memset is named as the real guard; the `sizeof % 8` static check is
  dropped (it proved only the end alignment), and `speed_carry_fields` checks `sizeof` against the
  written-out sum of member sizes (2.2, 4.1).
- **S3 and the re-read clock:** one line says why a different `now` in pass 2 is safe (3.1).
- **speed_cursor** runs the `hw == wp` rule with a fake non-NULL `hw`, and names the windowed tests
  as the real-handle cover (4.1).
- **The bbb_kit walk:** the builder of this group walks it as the first step of S2, before S2 code
  is committed; the result is a "bbb_kit walk" table in BENCH.md's speed section, and the S2 commit
  message only points at it (1). Reading guicy-port today found two sites that change drawn state
  without `redraw()` (timer 4's `live_poll`, and `on_line`'s non-record line while Details is
  shown); both are in section 1 and risk 3.

P2s declined: none.

### Second review (2026-11-28)

All three P1s are fixed:
- **P1, render order and NULL tile tables.** `full = !gy__tiles_ready() || tiles_off || want_full`
  moves above the `ord` push (it uses nothing from `ord`), so the tables exist before the same-list
  check; `gy__same_list` also requires `tile_prev` and `tile_dirty`; `gy__render` returns 1 only
  when it finished with the tile tables in place, and `gy_end` sets `inst_prev = NULL` on every 0,
  including the "no `tile_prev`" return, not only the `ord` failure (2.3, 2.4, 3.1).
- **P1, leaves on the hidden desktop.** S0 adds a `leaves` counter (stats and the `GY_STATS_FILE`
  line) and measures `leaves / moves` on baseline.py's and gytest's desktops (4.5). The driver gets
  `SP_LEAVES`, which feeds the leave after each move the way `gy__handle` does; every audit walk
  runs with and without it, and `speed_demo_path` and gystress section 5 have a "with leaves" run
  (4, 4.1, 4.5). `w_speed_idle` parks the mouse in empty space before the wait, posts its moves
  only into empty space, and checks `moves` and `moves_skipped` both went up by exactly `2 + L`,
  with `L` the counted leaves (4.3). compare.md states the leave behaviour of both apps, and risk 9a
  names it.
- **P1, the audit and the glyph cache.** Glyphs are pre-warmed per scene and factor (plus digits
  and the edit text); a forced frame that raises `glyph_misses` is reported as a mismatch; the
  glyph slot table is saved and restored too, with the shelf and `npages` restored inside `gy__c`;
  forced frames run with a test-only `test_norender`, so `gy_end` doesn't render into `px` or the
  tile arrays; the `gy_speed(0)` replay is compared by pixel hash, not instance hash (4).

P2s taken (all nine; each was right):
- `speed_raw_reads` (b) excludes `gy__at`'s own body by name (4.1).
- The `gy__ask` table rows are relabelled: 4077 is the leave (split by branch, 2.4), 4084 is button
  down and double-click together, 4088 is button up (2.3).
- The `inst_prev` comment now matches 2.4: NULL before the first frame and after a render that
  returned early; a successful full redraw keeps its list (2.1).
- `gy__carry_take` takes `block` and `nblock` as a pair from the same frame, with the note that at
  the settle point both pairs hold the same value (2.3).
- `gy__move_matters` returns 1 while `in_frame` (2.3).
- `WM_SETCURSOR` is taken only when `(HWND)wp == hw`; `speed_cursor` and `w_speed_attach` check a
  child window's `wp` gets 0 and keeps its own cursor (2.4, 4.1, 4.3).
- Per-move cycles are taken the same way as the CPU figure (move-window cycles minus the idle cycle
  rate over the same span), the same code for all three exes (4.5).
- `speed_move_audit` has a tip walk across the 500 ms threshold with skipped moves inside the tipped
  button, checking `tip_id` / `tip_since` against the replay and that the first move after the tip
  draws is not skipped (4.1).
- The README note also says that an app feeding `gy_input_mouse` itself bypasses the filter, and
  that this is unchanged (1).

P2s declined: none. One detail differs from the suggestion: for the Win32 app, the review said it
makes no `TrackMouseEvent` call. Its own code makes none, but themed common controls may track
inside comctl32. The spec doesn't add a hook to that app to count them (that would change what is
measured) and says so in compare.md instead.

### First review

All three P1s are fixed:
- **P1, the test driver and the clock.** `sp_drive` now runs due animations first, the way
  `gy_frame` does (`anim_on && now >= anim_at` -> `anim_on = 0; gy__ask(1)`, passes run), and only
  then feeds the input (section 4, steps 1-3, and 4.4). The clock moves only between steps. The
  audit compares the skip against a frame forced at the same `gy__c.now`, with `gy__c` saved and
  restored around it, and also replays the logged steps under `gy_speed(0)` and compares the hash
  per step. A planted fault scene (`sp_fault`) proves the audit can still see a real stale frame.
- **P1, idle not counted.** New `presents` stat (S0); `w_speed_idle` waits 60 s in one `gy_frame`
  with `WM_SETCURSOR` and two skipped moves sent in the middle and a watchdog wake at the end, and
  checks `frames`, `frames_drawn` and `presents` did not move; `GY_STATS_FILE` in demo.c plus
  `idle_from`/`idle_to` in baseline.py let speed_rounds.py check 0 frames for `build\demo.exe`
  (3.7, 4.3, 4.5).
- **P1, unmeasured per-frame code.** gystress section 5 now builds a `GY__SPEED_OUT` twin with all
  new per-frame code compiled out and gates three scenes (1,000 buttons; 1,000 stateful widgets with
  `gy_hovered`; a tile layout) at 3 %, with the gate before S1, S2 and S3 each, not only S2 (4.5).

P2s taken:
- **Carry padding:** `uint64_t` fields first, `gy__memset` at the top of `gy__carry_take`, a static
  size check, and a 0xAA padding case in `speed_carry_fields` (2.2).
- **Carry fields:** `troot`, `ntl`, `tloaded`, `last_id` and `last` added; `tl` compared up to
  `max(carry_ntl, ntl)`; `seen` compared as `(seen >= 0)` instead of copied over (2.2, 2.3), with
  unit checks in `speed_carry_fields`.
- **"Nothing else changes" was too strong:** section 1 now says the state-without-`gy_wake` change
  plainly, the README note says it, risk 3 says it, and the examples and bbb_kit's guicy-port
  branch are checked before S2 (examples: clean; bbb_kit: the sites still to walk are named).
- **`gy__ask` sites:** listed in full with today's lines (2.3), decrements at 3462 and 4269 kept, and
  `speed_raw_reads` now also fails on any `gy__c.passes` write outside `gy__ask`,
  `gy__input_move` and `gy__settle` (the settle decision moved into its own function so the rule
  can name it).
- **`gy_event` and `WM_SETCURSOR`:** the comment says what 1 means there, `gy__handle` sets
  `*res = TRUE`, and `w_speed_attach` now checks the cursor through a real app procedure (2.4, 4.3).
- **Before-exe:** built from the 0.5.0 release commit in a worktree, before S0, and S0 is reported
  against it (4.5).
- **Render order and the error path:** the same-list check is first in `gy__render`, before the
  sort and the `ord` push; a failed `ord` push sets `want_full` and clears `inst_prev` (2.4, 3.1),
  and `speed_same_list` case (d) tests it.
- **Hit list size:** logged per frame (median and `hits_max`) in gystress and `speed_demo_path`, a
  full list flagged in the log; and `GY__HITS` raised from 1,024 to 4,096 (bss is free under the no
  size cap rule; 4,096 covers the 1,000-button scene with room).
- **Old-theme goldens:** `speed_same_list` gets a line in both `hashes.txt` and
  `hashes-old-theme.txt`, in the same commit; no other new test is a picture (4.2).
- **Skip rate next to timing:** gystress and speed_rounds.py print moves skipped, settles skipped,
  same lists and hashed counts beside the times (4.5).
- **`st_before` bounds and eviction:** one `gy__st_snap` that never writes past `GY__ST_SNAP - 1`
  and counts to `GY__ST_SNAP + 1` at most, called before the memset on the new-slot and evicted
  paths (2.4), with a canary check in `speed_carry_fields`.

P2s declined: none. One was taken further than asked: for the hit list the review asked only for
logging, and the spec also raises the size, because the cost is bss alone and a benchmark scene
that can't skip measures nothing.

## Master Control wave A review (2026-11-29)

From reviews/EVAL-waveA-2026-11-29-0107.md, speed changes 1 and 2:

1. **Tiles compare as whole bytes.** `gy__carry_same` (2.3) now copies each tile to a local, sets
   `seen = (seen >= 0)` on both copies and `memcmp`s the whole `gy__tile`, with no field list. The
   forced-frame record (4) compares tiles the same way. `speed_carry_fields` (4.1) adds the
   member-size-sum check for `gy__tile` and `gy__tnode`, plus a tile-field case. Reason: G2 and
   full add tile fields that a field list would miss.
2. **The audit driver's `gy__c` copy is a static.** The forced-frame step (4) now saves `gy__c` in
   a `static gy__ctx` slot in test code. Reason: with full's ~627 kB undo ring, a stack copy of
   about 0.85 MB overflows the 1 MB main-thread stack in `gytest_full`.
