# Build spec: group "full" (GUICY_TILING_FULL: user locks and layout undo)

Status: spec only, no code changed. Source: PLAN-v2.md L1 (last deliverable bullet), research/tiling-locks-gpu.md
(ranks 3, 5 and the "no way back" pain point 2), guicy.h 0.5.0 as read on 2026-11-28.
Revision 10 (2026-11-29): rebased on G2's N-ary tree (plans/g2.md), because G2 lands before full.
Every code block and rule that walked the old two-child tree now uses G2's node struct, child
lists, 64 tiles, gy2 lines and `gy__tn_*` API. The changes are listed in "Master Control wave A
review (2026-11-29)" at the end. The eighth review's P1 and the older answers are kept there too.
Revision 11 (2026-11-29): wave A's four P1 fixes (need ranking and user give-way, code placement
ignores user pins, the commit's scope, check 12 in g2.md), listed in "P1 round" at the end.
Revision 12 (2026-11-29): the user's answer to question 10 (QUESTIONS.md): a right-click menu on
a tile's title (2.7, tests 24 and 25), listed in "Question 10 round" at the end.
Revision 13 (2026-11-29): two menu P1s (a pick never moves the focus; Unlock is live only for
bits the user can see), listed in "Menu P1 round" at the end.

**Build order.** Full is built on the merged head after speed and G2 (speed, then g2, then full).
Where this spec cites a guicy.h line, it is today's 0.5.0 line; G2 moves most tiling code, so the
builder finds each site by the function name given beside it.

## 0. What gets built, in one paragraph

Under the compile switch `GUICY_TILING_FULL` (off by default) two things arrive. (a) **User locks:**
when the app calls `gy_allow_user_lock(1)`, Alt+L on the focused tile pins it for the user: it can't
be moved, resized, closed or stacked onto by the user until Alt+L again, or until the user's reset key
(Alt+Shift+Backspace), which puts back the code layout and with it clears every user lock (one undo
step brings both back). A user lock only adds bits the code lock left free; it never touches a
developer (code) lock, wherever a user size and a code size compete the code size wins, a user
size gives way before any code size does, and a code-locked tile is placed by its rule as if no
user lock existed. User
locks are saved in the layout line; code locks never are. (b) **Layout undo:** every user layout
change pushes the line from before it, together with the set of tiles the user had closed, into a
ring of 16; Alt+Backspace loads the newest one back. Both go through the L1 gate: `gy_layout_lock(1)`
refuses both, and an undone line is loaded by the same loader that puts every code-locked tile back
on its rule place. The default build is the same program as the merged head before full (speed
and G2 in; `guicy.o` byte-equal is the target; 2.6 says what counts if the compiler breaks byte
equality). Everything works on G2's tree: containers with any number of children, tabbed and
stacked containers, 64 tiles, gy2 lines. (c) **The title menu** (2.7): a right-click on a tile's
title opens a small menu with Lock or Unlock, Close and Undo layout (and Float, once T4 adds it).
Each row does exactly what its key does, through the same gate. A row a code lock forbids is
shown greyed with the hint "Locked by the app"; the menu never offers to unlock or undo a code
lock. The keys stay as they are.

## 1. Public API (guicy.h, after `gy_tiles_reset`, inside `#ifdef GUICY_TILING_FULL`)

```c
#ifdef GUICY_TILING_FULL
/* the bits a user lock sets: the user can't move, resize, close or float the tile, and no tab joins
   its stack. A user lock only adds what the tile's code lock leaves free, no user action ever clears
   a code lock, and a code size always wins over a user size. */
#define GY_LOCK_USER (GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE | GY_LOCK_FLOAT | GY_LOCK_TABS)

/* a buffer this big always holds gy_tiles_save's line once user locks are in it (a line with
   user locks can be up to 276 bytes longer per locked tile than one without, see 2.1).
   G2 already wrote this define here (g2.md 2.1 "The public define"); full keeps it as it is
   and adds no second one. This block is its only home. */
#ifndef GY_TILES_LINE
#define GY_TILES_LINE 36864
#endif

/* 1: the user may lock and unlock tiles (Alt+L on the focused tile; your own menu through
   gy_tile_user_lock). 0 (the default): Alt+L is not a tile key (the app gets it), every user lock
   is cleared, and lines load without their user locks. Call gy_allow_user_lock(1) before
   gy_tiles_load, or the line's user locks are dropped. It may be the very first GUICy call (it
   sets GUICy up itself); gy_shutdown forgets it. */
void gy_allow_user_lock(int on);

/* the user's lock on a tile, as from your own menu: on 1 locks, 0 unlocks. Works like Alt+L and
   through the same gate. Returns 1 when it changed something, 0 when refused or not allowed
   (gy_allow_user_lock(0), gy_layout_lock(1), no such open tile, nothing left to lock, a drag held,
   or the tile is inside a tabbed or stacked container, which can't hold a pinned tile).
   The lock is on the tile, but the gate works per stack: while one tab of a stack is locked, every
   tab in that stack stays where it is, no tab joins it and the stack's dividers hold. Only the
   locked tab shows the padlock. A user lock never moves a tile you locked: your code-locked
   tiles are placed by your rules as if no user lock existed, and a user size gives way before
   any of your sizes does. The reset key and gy_tiles_reset clear every user lock. */
int  gy_tile_user_lock(const char *name, int on);

/* the locks in force on a tile: returns its code lock (GY_LOCK_*); *user, when not NULL, gets
   the user's own bits (never a bit the code lock already holds). -1 for a tile GUICy has never seen. */
int  gy_tile_locks(const char *name, int *user);

/* one step back (Alt+Backspace): the layout before the last change the user made. Returns 1 when a
   step was undone, 0 when there is none, the layout is locked, a drag is held, or the saved step
   can no longer be read (say the app changed gy_tiles_version since; the history is then
   cleared). Uses about 79 KB of stack (2.3). */
int  gy_layout_undo(void);
int  gy_layout_undo_count(void);              /* the steps that can be undone, 0..16 */
#endif
```

Notes for the doc block above `GY_LOCK_MOVE`: add one sentence, "With GUICY_TILING_FULL the user may
add locks of their own (gy_allow_user_lock); they never weaken yours." README gets the same line, the
two keys in the key table (with "default" beside each, since both can be rebound), and one sentence
beside `gy_tiles_save`: "With GUICY_TILING_FULL save into a buffer of GY_TILES_LINE bytes; a smaller
one can return 0 once the user has locked tiles." And beside `gy_tiles_load`: "Call
gy_allow_user_lock(1) before gy_tiles_load, or the line's user locks are dropped." README, in the
tiling part: "With GUICY_TILING_FULL a right-click on a tile's title opens a menu: Lock or Unlock,
Close, Undo layout. Rows your locks forbid are greyed and say Locked by the app." No new public
function: the menu is GUICy's own chrome (2.7). `GY_LOCK_FLOAT` in the user set does nothing until
T4 builds floating; it is there so a user lock taken today still means "pinned" after T4.

Tile key names (gy_tile_keys_save/load): `lock` (default Alt+L) and `undo` (default Alt+Backspace).
README, beside `gy_tile_keys_load`: "A keys line saved by a GUICY_TILING_FULL build holds `lock=` and
`undo=`; a build without the switch applies every other key in it and returns 0 for those two
names." (That is today's loader: an unknown name sets `ok = 0` and `continue`s, guicy.h ~3360, so
the known keys still apply. The default loader is not changed, see the review answers.)

## 2. Data and where it goes in guicy.h

All new state and code sit inside `#ifdef GUICY_TILING_FULL`. Two macros on a `gy__tile *` keep call
sites one form; in the default build they are today's expression, so the sites compile as today:

```c
#ifdef GUICY_TILING_FULL
#define GY__ULK(p) ((p)->ulock & ~(p)->lock)   /* the user's bits, never a code bit */
#else
#define GY__ULK(p) 0
#endif
#define GY__TLK(p) ((p)->lock | GY__ULK(p))    /* the locks in force */
```

The mask sits in the read, not only in the writes: `gy_tile_rule` (not changed) can give a tile new
code bits while it already holds a user lock, so stored `ulock` may overlap `lock`. Every read of the
user's bits (`GY__ULK`, `gy_tile_locks`, the padlock, `gy__fixu`, the save tail) goes through
`GY__ULK`, so the code lock always wins and nothing ever reports a user bit the code also holds.

### 2.1 Structures

- `gy__tile` (line ~503) gains, under the switch: `int ulock;` (user bits, written `& GY_LOCK_USER &
  ~lock`, read through `GY__ULK`) and `float uw, uh;` (the DIP size a user SIZE lock holds on each
  axis; 0 = that axis free). They go in the 4-byte group, before G2's `name[64]` and its one-byte
  `nshow`, so speed's member-size-sum check on `gy__tile` (speed.md 4.1 `speed_carry_fields`)
  still finds no hole; that check's written-out sum gains the three members in the FULL build.
  G2's loader copy of `tl[]` (g2.md 2.5) carries them with the rest of the tile, so a refused load
  puts the user locks back too.
- tile actions enum (line ~511): `GY__TA_LOCK, GY__TA_UNDO` go after G2's `GY__TA_TABMENU` (the
  last action once G2 is in, g2.md 1), before `GY__TA_COUNT`, under the switch. So the default
  build's key order and keys line stay G2's. `gy__tkey_names` gets `"lock", "undo"` under the switch;
  `gy__tile_keys_default` gets `A | 'L', A | GY_KEY_BACK`. The clash check
  (`gy__tile_clash_check`, ~2675) loops to `GY__TA_COUNT` already, so an app that owns Alt+L or
  Alt+Backspace turns them off with today's banner, with one change inside the FULL switch: the
  action loop skips `GY__TA_LOCK` while `!user_lock_ok` (`#ifdef GUICY_TILING_FULL if (a ==
  GY__TA_LOCK && !gy__c.user_lock_ok) continue; #endif`), because Alt+L is then the app's key and
  no banner is due. `gy_allow_user_lock(1)` runs `gy__tile_clash_check()` itself, so an app that
  owns Alt+L and then allows user locks gets the banner at that moment, and the lock key is off.
- the context, tiling block (line ~654), under the switch:
  `int user_lock_ok;` (gy_allow_user_lock);
  `char uring[16][GY__ULINE]; uint64_t uclosed[16]; int uring_at, uring_n;` (`#define GY__ULINE
  GY_TILES_LINE`);
  `user_lock_ok` and `uring_n` are read while drawing: the title menu (2.7) shows the Lock and
  Unlock rows only when `user_lock_ok`, and greys Undo layout with "Nothing to undo" when
  `uring_n == 0`. So both go in speed's `gy__carry` (4-byte group, one `#ifdef`, like `udrop`), in
  `gy__carry_take` and in `speed_carry_fields`' member sum in the FULL build. 8 bytes. The ring's
  lines, `uclosed[]` and `uring_at` stay out: no drawing code reads them;
  `char ubefore[GY__ULINE]; uint64_t ubefore_closed; int ubefore_ok;` (the line and the user-closed
  set at the start of the current user action);
  `uint32_t udiv; int udiv_n;` (the divider whose drag is open as an undo step: `udiv` is its
  widget id and `udiv_n` its container; `udiv_n == -1` means none, and `udiv_n = -1` is set in
  `gy__init` beside `tdrag = -1`). G2 names a divider by its container n and its index i, and its
  id is today's `0x7D1Du + n` for i == 0 and `gy__id3(GY__K_DIV, n, i)` for i >= 1 (g2.md 2.3
  "Ids", 2.7 "Dividers"). So the open drag is "container `udiv_n`, the divider whose id is
  `udiv`". `udiv_n` and not `udiv` marks "none", because a hashed id can be 0. Revision 3's
  `uratio0` is gone: the end of a divider drag compares the saved lines (2.5), not the ratio.
  `int udrop;` (1 while the window is too small for the user sizes even at the 75 % zoom: every
  user size then acts as unfixed, 2.2 "User sizes give way first"; written only by
  `gy__tiles_fit`, beside `giveway`). It is drawing state, so it goes in speed's `gy__carry`
  (4-byte group, one `#ifdef`, like `lock_msg[96]`), in `gy__carry_take` and in
  `speed_carry_fields`' member sum in the FULL build.
  `int uplace;` (the tile `gy__tile_insert` is placing, -1 when none; set to -1 in `gy__init`;
  2.2 "Placement next to a user lock"). Read by no drawing code.
  BSS: 16 x 36864 + 36864 + 16 x 8 + 8 + about 32 bytes = about 626,856 bytes (about 627 kB of
  zeroed static data, not exe bytes). Not counted there: the 36,864-byte stack buffer in each of
  `gy__uend` and `gy__uundo` (2.3) and the 1,024-byte entry list in the loader (2.4), all on the
  stack only while they run.
- `lock_msg[48]` stays `[48]` in the default build and becomes `[96]` only under the switch,
  with one `#ifdef` on the field. The longest message sets it: "Can't pin a tile inside tabs: "
  is 30 bytes, plus G2's shown name of up to 63 bytes, plus the NUL, is 94. The others are
  shorter ("Locked by you: " 15 + 63 + 1 = 79, "Unlocked: " 10 + 63 + 1 = 74, "Code layout
  (Ctrl+Alt+Shift+Backspace to undo)" 47, "Undo lost: the saved layout could not be read" 46,
  each with its NUL). 96 is a multiple of 8, so the field still ends speed's char-array group
  with no tail pad. It adds 48 bytes to `gy__c` and 48 to the carry in the FULL build only. So the
  default `gy__c` layout and every field offset stay as the merged head has them. Speed's
  `gy__carry` holds `char lock_msg[48]` (speed.md 2.2); in the FULL build it is declared with the
  same `#ifdef` as `[96]` (`char lock_msg[96];`), so the carry copies and compares the whole
  message, and `speed_carry_fields`' member sum uses 96 in the FULL build.
- The user-closed set is a `uint64_t` mask over tile indices (G2's `GY__TILEMAX` is 64): bit t
  (`1ull << t`) is set when `tl[t].hidden && !tl[t].app_closed`. G2 can reuse a tile slot, but only
  a slot in its reclaimable set (g2.md 2.5: a tile from a line, never asked for by the app, in no
  leaf and not `app_closed`). Such a slot can still have its bit set in an old ring entry. Undo
  then reads the bit for the new tile in that slot: if the line does not hold it, it stays hidden
  until the app's next `gy_tile` asks for it (closed-set part 2, 2.3), which is what the app wants
  for a tile it asks for. So reuse needs no extra rule.

Line bound: **the number is G2's.** g2.md owns the line bound (g2.md 2.4, "With full's tail", and
its section 6). The worst gy2 tree is 17,024 bytes (64 leaves, each a 63-byte name of control
bytes written escaped as 252 bytes, 63 containers). The tail is `;u=` plus per tile
`1f,16384.000,16384.000,<name>|`, that is 23 + 252 + 1 = 276 bytes with such a name, so
3 + 64 x 276 - 1 = 17,666 bytes. The worst full-build line is 34,690 bytes. `GY_TILES_LINE` is
36864 and the loader's limit is the same number: `#define GY__LINE_MAX GY_TILES_LINE` under
`GUICY_TILING_FULL` (g2.md 2.1). The tail's names are written with G2's escape (2.4), which is why
a name can take 4 bytes a byte there too. Test 9 builds this worst line. If a line ever does not
fit (G2's saver returns 0 for a line past `GY__LINE_MAX`, g2.md 2.4), the ring is cleared (2.3,
both in `gy__ubegin` and `gy__upush`), so undo never skips over a gap. **One rule for where it
lives:** `GY_TILES_LINE` is defined only in section 1's public block (inside `#ifndef GUICY_H`,
right after `gy_tiles_reset`, today's guicy.h:240), never in the implementation half
(`#ifdef GUICY_IMPLEMENTATION`, today's guicy.h:315), because apps size their save buffer with it.
G2 has already written it there as 36864 (g2.md 2.1 "The public define"); full keeps that define
and adds no second one. G2's `#if GY_TILES_LINE < 36864` / `#error` in its internal limits block
is only a guard; `GY__LINE_MAX` stays G2's internal line. A 4096 or 8192 left anywhere (this
spec's older text) would make the saver return 0 on a line the loader accepts, and the ring would
be cleared on every action.

### 2.2 The gate: every read of a tile's lock goes through `GY__TLK`; code sizes rank first

Change these sites, as G2 has written them, from `.lock` to `GY__TLK(p)` (the default build
compiles them as G2 has them). This is what g2.md 2.8 "In a full build" asks for:
- `gy__sub_lock` (the leaf loop; G2 walks all children with first/next above it, g2.md 2.7), so
  `gy__may`, `gy__tiles_fit`, `gy__tile_can_split`, the padlock and every G2 check that goes
  through `gy__sub_lock` see user locks. Because it ORs every tab, a user lock on one tab holds the
  whole stack (stated in the API comment).
- `gy__tile_insert`: the new tile's own `GY_LOCK_TABS` reads (the focused-leaf stack, the "any
  stack with room" loop and the `tab_of` rule, g2.md 2.7) and its `GY__NO_HIDER` test (g2.md 2.8).
  The target-stack reads already go through `gy__sub_lock`; full routes them through
  `GY__PLOCK`, so a code-locked tile reads the target's code bits only (below).
- G2's other `GY__NO_HIDER` tests: `gy__may_swap`, the middle drop, `gy__may_insert`,
  `gy_tile_arrange`, and `gy__tn_check` check 11 (no MOVE, SIZE or TABS tile under a hider).
- `gy__tile_keys` close (`GY__TA_CLOSE`, today ~3071), the tab drag start (today `tl->lock &
  GY_LOCK_MOVE` in `gy__tile_chrome`, ~3151; with G2 wherever the leaf chrome starts a drag from
  `gy__strip`'s `drag` out field), the tab drop (`gy__c.tl[gy__c.tdrag].lock`, today ~3174).
- The padlock: today the title loop (~3147, `lk = GY__TLK(tl) || layout_lock`); with G2 the leaf
  strip's `label` callback, which sets `*locked` (g2.md 2.3, `gy__strip_t`). In the FULL build it
  sets `*locked = 2` for a user padlock (`GY__ULK && !lock && !layout_lock`) and 1 for a code one;
  `gy__strip` draws the accent pill for 2 (section 3) and counts the pill in the tab's width
  (`lockw` plus `GY__S.line` each side), in the one `tw[]` measure that both the fit test and the
  drawing use (g2.md 2.6). The » list rows show the plain padlock (`GY__MORE_LOCKED`) for both.

Not changed to `GY__TLK` (they read the code lock on purpose):
- G2's loader lock block (g2.md 2.5: "every tile in the loaded tree with MOVE, SIZE, TABS or
  SPLIT leaves it and is placed again"). It re-places only code-locked tiles, as today; a
  user-locked tile stays where the line puts it, because the line is the user's own (2.4).
- `gy_tile_rule`'s re-place trigger (g2.md 2.7). It reacts to the app's new code lock.
- `gy__tn_check` check 12 ("a tile locked with TABS is alone in its leaf"). In the FULL build it
  reads the code lock only (`.lock & GY_LOCK_TABS`). A user lock is taken on a tile where it
  already is, and full never moves a tile to make a lock fit, so a user may pin one tab of a
  stack of two. The stack then holds as a whole through `gy__sub_lock` (no tab joins, no tab
  leaves by drag, the dividers hold). g2.md 2.8's last bullet now says the same ("check 11 counts
  user locks; check 12 reads the code TABS lock only"), so a builder who follows g2.md ships the
  check full needs. Without this every load or undo of a line with a pinned tab in a shared stack
  would fail check 12, and G2's loader would refuse it.
- The target reads in `gy__tile_insert` while it places a tile that holds a code lock (2.2
  "Placement next to a user lock"): they read the target's code bits only, through
  `gy__sub_lockc`.

**Sizes: a code size always beats a user size.** `gy__fix` stays exactly as G2 writes it (g2.md
2.7: a leaf reads `tl->lock & GY_LOCK_SIZE` and `rw`/`rh`, code sizes only; an H/V container on
its own axis gives 0; across its axis, and for a hider on both axes, the biggest of its
children's). The FULL build adds, after it, the same walk for user sizes and the per-container
ranking:

```c
#ifdef GUICY_TILING_FULL
/* the DIP size a user SIZE lock under n holds on axis dir (0: none); the same walk as gy__fix */
static float gy__fixu(int n, int dir) {
    gy__tnode *t = &gy__c.tn[n];
    float f = 0;
    int k;
    if (t->leaf) {
        for (k = 0; k < t->ntabs; k++) {
            gy__tile *tl = &gy__c.tl[t->tabs[k]];
            if (GY__ULK(tl) & GY_LOCK_SIZE) f = gy__maxf(f, dir == GY_H ? tl->uw : tl->uh);
        }
        return f;
    }
    if (t->arr == dir) return 0;   /* side by side on dir: no one size (GY_ARR_H/V == GY_H/V) */
    for (k = t->first; k >= 0; k = gy__c.tn[k].next) f = gy__maxf(f, gy__fixu(k, dir));
    return f;                      /* across dir, and any hider: the biggest child */
}
/* any locked size, code or user: for the divider gate and the capture only */
static float gy__fixa(int n, int dir) { return gy__maxf(gy__fix(n, dir), gy__fixu(n, dir)); }
/* the DIP size child c holds in the layout of H/V container p, on p's axis d (0: none). Code
   sizes rank first over all children: a user size counts only when no child of p holds a code
   size on d, and not at all while udrop is set (the window is too small for user sizes). */
static float gy__kfix(int p, int c, int d) {
    int k;
    for (k = gy__c.tn[p].first; k >= 0; k = gy__c.tn[k].next)
        if (gy__fix(k, d) > 0) return gy__fix(c, d);
    return gy__c.udrop ? 0 : gy__fixu(c, d);
}
/* the px child c of H/V container p needs on p's axis d: its own need, or the size the layout
   holds for it in p, whichever is bigger. The same ranking as the layout, so a size the layout
   does not hold never counts in the need. */
static int gy__kneed(int p, int c, int d) {
    return gy__maxi(gy__tneed(c, d), (int)(gy__kfix(p, c, d) * gy__c.scale + 0.5f));
}
#define GY__FIXA(n, d) gy__fixa(n, d)
#define GY__KFIX(p, c, d) gy__kfix(p, c, d)
#define GY__KNEED(p, c, d) gy__kneed(p, c, d)
#else
#define GY__FIXA(n, d) gy__fix(n, d)
#define GY__KFIX(p, c, d) gy__fix(c, d)
#define GY__KNEED(p, c, d) gy__tneed(c, d)
#endif
```

`t->arr == dir` is G2's own test: `GY_ARR_H = GY_H` and `GY_ARR_V = GY_V` (g2.md 1), and a hider's
`arr` (2 or 3) never equals an axis. `uw`/`uh` are named only inside the switch, so the default
build never sees them. Without the switch the three macros expand to the `gy__fix` or
`gy__tneed` call G2 writes at each site, so the default build compiles G2's code unchanged. Sites:
- **The layout fixed set: `GY__KFIX`.** Every place in G2's tiling code that asks "is child c of
  container p fixed on p's axis, and by how much" in the layout's sense:
  - `gy__tlayout`, m == 2 (G2 keeps today's arithmetic verbatim): with a = `tn[p].first` and
    b = `tn[a].next`,
    ```c
    fa = GY__KFIX(p, a, dir); fb = fa > 0 ? 0 : GY__KFIX(p, b, dir);   /* a locked size holds its px */
    ```
    When a or b holds a code size this is today's line exactly (code sizes, "first side wins").
    When neither does, it is the user pass of revision 9 ("first side wins" between two user
    sizes).
  - `gy__tlayout`, m >= 3: each child's `F_j` (g2.md 2.7) is `(int)(GY__KFIX(p, c_j, dir) * k +
    0.5f)`, and "every child is fixed" counts `GY__KFIX > 0`. So when any child holds a code size,
    only code sizes hold in that container; when none does, every user size holds, clamped the
    way G2 clamps code sizes.
  - the divider drag's `F_k` and `U`, the grow/shrink keys' `U`, and `gy__tn_unlink`'s fixed
    siblings in rule (a) (g2.md 2.3, 2.7). They must agree with the layout, or a drag beside a
    losing user size would move the divider by the wrong px.
  `gy__tlayout` may work out the "any code size among p's children" flag once per container and
  pass it down; the result is the same. A user size that loses is kept in `uw`/`uh` (and in the
  line) but not held; it holds again as soon as the code size leaves (the app drops the rule's
  SIZE, or the tree changes). On one tile the two never compete: when the code lock holds SIZE,
  `GY__ULK` masks the user SIZE bit away.
- **The gates: `GY__FIXA`.** Three sites: `gy__may_div(p, i)` (G2's divider gate, which replaces
  `gy__may_ratio`: refused when child i or i+1 holds a locked size on p's axis), the divider
  loop's own inline lock test, and `gy__ucapture`. The inline test is the one that stops a drag.
  Today it is guicy.h ~3097, `if ((hot || held) && (layout_lock || gy__fix(t->a, ..) > 0 ||
  gy__fix(t->b, ..) > 0)) { if (pressed[0]) gy__may_ratio(n); hot = held = 0; ... }` ("locked: no
  drag, no cursor"). It runs right after `gy__button_logic`, so `held` is already set, and it
  clears `held`, `hot` and `active` before the shares change. G2 keeps this pattern for children
  i and i+1 (g2.md 2.7, "The lock check is `gy__may_div`"). In the FULL build both of its size
  reads are `GY__FIXA(c_i, dir)` and `GY__FIXA(c_{i+1}, dir)`; the default build expands them to
  G2's `gy__fix`. Without this a divider beside a user SIZE lock gives the message on the press
  but stays draggable on the next frames (tests 4 and 22 catch it). So any locked size, code or
  user, refuses a move of a divider beside it and is a competitor for a capture.
- **The px need: `GY__KNEED`.** `gy__tneed`'s leaf term stays G2's (the minimum tile, or the
  leaf's **code** size through `gy__fix`). In its H/V-on-its-axis sum, each child c counts as
  `GY__KNEED(p, c, dir)` instead of `gy__tneed(c, dir)`: the child's own need, or the size the
  layout holds for it in p (min tile vs KFIX px), whichever is bigger. So a user size counts in
  the need exactly where the layout holds it, at its nearest container on that axis, and a user
  size that loses to a code size there (`GY__KFIX` 0) does not count at all. Across the axis and
  for a hider `gy__tneed` stays G2's (the biggest child). A losing **code** size still counts, as
  today (two code sizes in one container: G2's "first side wins"); that is G2's own rule and not
  changed. Example, test 5b's state, H(Side, H(Main user uw, Log code 300)): the need is Side +
  split + max(MIN_W, Main's need) + split + 300, never uw + 300.
- **User sizes give way first.** In the FULL build `gy__tiles_fit` works in two rounds. Round 1,
  with `udrop = 0`: the need with user sizes, as G2 computes it, and from it `q` and the zoom
  the window would need, `fu = (float)(int)(fz * q * 20.0f + 0.001f) / 20.0f` (G2's own 5 % step,
  not clamped). If `fu >= 0.75f`, or `q >= 1`: `udrop = 0` and G2's rest runs as today (zoom down
  to 75 %; a user size may zoom the window like a code size, which is a uniform scale and keeps
  every code size at its DIPs). Otherwise the user sizes can't fit even at the 75 % floor:
  `udrop = 1`, the need is worked out again (now without any user size, since `GY__KFIX` gives 0
  for them), and G2's rest runs on that need: the zoom from the code sizes alone, and give-way
  only if the code sizes alone still do not fit at 75 %. So give-way never shrinks a code size
  because of a user size. `lmin_w` and `lmin_h` come from the need that is used. While `udrop`
  is 1 the user sizes act as unfixed in the layout (every `GY__KFIX` site) but stay in
  `uw`/`uh`, in `ulock` and in the line; the gold note shows as it does under give-way (the
  condition gains `|| gy__c.udrop` in the FULL build, the same text). `udrop` is worked out fresh
  on every `gy__tiles_fit` from the round-1 need, so it goes back to 0 as soon as the window is
  big enough again; the 5 % rounding of `fu` keeps it from flapping between two frames of the same
  size. The default build has no `udrop` and no second round. Test 5e checks both rounds.

Do NOT change: `gy_tile_rule` (writes the code lock), `gy__fix` itself, and the lock block's
condition in G2's loader (it re-places only code-locked tiles: user-locked tiles stay where the
line puts them, because the line is the user's own).

**Placement next to a user lock** comes from `GY_LOCK_TABS` in the user set, and G2 already
checks it everywhere a tile can stack. Today's fallbacks skip such a leaf through `gy__sub_lock`:
the focused-leaf tab (today's guicy.h:2887) and "any stack with room" (2892) both test
`GY_LOCK_TABS | GY_LOCK_SPLIT`, and `gy__tile_can_split` (2833) refuses a MOVE leaf. Today's
`tab_of` branch (guicy.h:2872-2874) reads no lock at all; revision 9 added a FULL-only line there.
**G2 replaces that branch** (g2.md 2.7, `gy__tile_insert`): tile t stacks into `ol` only when
`ntabs < GY__TABS_AUTO`, t itself holds no TABS, `!(gy__sub_lock(ol) & (GY_LOCK_TABS |
GY_LOCK_SPLIT))`, and the hider rule allows it. Because `gy__sub_lock` reads `GY__TLK` in the
FULL build (above), a user TABS lock on any tab of `ol` already sends t to its side rule and the
fallbacks. So **the FULL-only `tab_of` line is gone**: it would only repeat G2's check. With G2
in, code TABS is honoured by `tab_of` in every build too (G2's check covers code bits; T4 asks for
the same, t4w5.md). So a new **unlocked** app tile never lands in the user's pinned stack, by
rule or fallback: it splits another leaf, stacks in another stack, or wraps the root as G2 places
it, and reports "no room" when nothing is left. A tile with a `side` rule wraps the root (that
never enters the locked leaf). The user likewise can't drop another tile's title onto the middle
of a pinned leaf: the drop calls `gy__may(n, GY_LOCK_TABS | GY_LOCK_SPLIT)`, refused with "Locked:
<name>". And a tab can't be dragged out of a pinned stack (the drag start asks `gy__may(n,
GY_LOCK_TABS)` for a multi-tab leaf).

**A code-locked tile is placed as if no user lock existed.** Developer locks are final and L1 says
locks are never read from a line, so a user pin (and the `;u=` tail of a saved, hand-edited or
ring line) must never decide where a code-locked tile goes. So while `gy__tile_insert` places a
tile t with `gy__c.tl[t].lock != 0` (the loader's lock block, `gy_tile_rule`'s re-place, an app
open of a code-locked tile), every read of a **target's** lock in it reads code bits only: the
`tab_of` check, the focused-leaf stack, the "any stack with room" loop and `gy__tile_can_split`'s
MOVE/SPLIT test. FULL build only:

```c
#ifdef GUICY_TILING_FULL
/* gy__sub_lock with code bits only: the same walk, .lock in place of GY__TLK */
static int gy__sub_lockc(int n);
/* the target lock gy__tile_insert reads: code bits only while it places a code-locked tile */
#define GY__PLOCK(n) (gy__c.uplace >= 0 && gy__c.tl[gy__c.uplace].lock ? gy__sub_lockc(n) : gy__sub_lock(n))
#else
#define GY__PLOCK(n) gy__sub_lock(n)
#endif
```

`gy__tile_insert` sets `gy__c.uplace = t` on entry and `-1` on every return (in the FULL build its
body moves into a static helper and the old name becomes a three-line wrapper, so no return is
missed; the default build keeps G2's function as it is). The wrapper also clears `ulock`, `uw`
and `uh` of t when the helper returns with t in no leaf ("no room"; 2.4 "A tile out of the tree
holds no pin"). Those four target reads use
`GY__PLOCK(n)` in place of `gy__sub_lock(n)`; in the default build it is the same call.
`gy__tile_can_split` is called only from insert (today 2885 and 2889), so `uplace` is always the
tile being placed there. The reads of t's own lock (its TABS, its `GY__NO_HIDER`) are not
changed, and the hider rule for the target (under a hider or not) is tree shape, not a lock.
The user's pin keeps holding against every user action and against unlocked app tiles (their
`lock == 0`, so `GY__PLOCK` reads `GY__TLK`). The result: a code-locked tile with `tab_of =
"Main"` joins Main's stack even while the user has Main pinned, and the loader puts it there with
or without the tail; the tree after the lock block is a function of the line's tree alone, never
of its tail. Check 12 stays code TABS only, so such a shared stack is sound. Test 18 checks it.

**Pinned tiles and hiders.** `GY_LOCK_USER` holds MOVE, SIZE and TABS, all three in G2's
`GY__NO_HIDER` (g2.md 2.8). So no user-locked tile may sit under a tabbed or stacked container,
exactly as no code-locked one may (check 11). Full keeps that rule in three places: Alt+L and
`gy_tile_user_lock` refuse a tile whose leaf is under a hider (`gy__tn_under_hider`, 2.3); the
tail loader skips an entry whose tile is under a hider (2.4 step 6); and G2's `gy_tile_arrange`
refuses to make a container tabbed or stacked over a pinned tile, because its `GY__NO_HIDER` test
reads `GY__TLK` (above).

### 2.3 New internal functions (all `GY__SMALL`, under the switch)

- `static uint64_t gy__uclosed_now(void)`: the user-closed mask (2.1), over `ntl` tiles.
- `static int gy__udrag(void)`: a drag is held: `tdrag >= 0 || udiv_n >= 0`. Revision 9 had a
  third term, `gy__c.down[0] && gy__c.active - 0x7D1Du < GY__TNODES`, as a safety net. It is gone:
  with G2 only divider 0 of a container has an id in that range (the others are hashed,
  `gy__id3(GY__K_DIV, n, i)`), and it never fired anyway, because the drag-begin line (2.5) sets
  `udiv_n` in the same divider-loop step in which `gy__button_logic` sets `active`, so no app call
  and no key can run between the two. Keys on the press frame are not covered either way:
  `gy__tile_chrome` calls `gy__tile_keys()` (today's guicy.h:3090) before the divider loop, and
  `active` is set only inside that loop by `gy__button_logic` (guicy.h:1828). So on the very
  press frame of a divider or title drag the keys run with no drag yet: `udiv_n == -1`, `tdrag ==
  -1` and `active == 0` (cleared on the last release, guicy.h:3935). **A key on the press frame is
  therefore not refused.** It is applied as its own step, begun and pushed in full, before the
  drag's `gy__ubegin` runs later in the same frame, so the drag's before-line is never
  overwritten. From the next frame on, `udiv_n` or `tdrag` is set and keys are refused.
- `static void gy__ubegin(void)`: `ubefore_ok = gy_tiles_save(ubefore, GY__ULINE); ubefore_closed =
  gy__uclosed_now()`. If the save fails (a line too long, 2.1), clear the ring (`uring_n = 0`)
  there: the action that follows can't become a step, so nothing older may be undone over it.
- `static void gy__uend(void)`: if `ubefore_ok`, save the line now into `char now[GY__ULINE]` on the
  stack (36,864 bytes, not in the BSS figure); if it differs from `ubefore` or the closed mask
  differs from `ubefore_closed`, `gy__upush(ubefore, ubefore_closed)`. Clears `ubefore_ok`, so a
  second call for the same action is a no-op. Called only where an action was actually applied
  (see 2.5). Costs two saves (a few kB for a usual layout, up to 34.7 kB at the worst), only on
  frames with a tile action; never on an idle or plain frame. A frame over 4 kB makes the MinGW
  target emit a `___chkstk_ms` probe, which both clang's and gcc's runtime libraries provide; if a
  build ever fails to link it, the buffer moves into the context instead (BSS +36,864, stated in
  BENCH.md).
- `static void gy__ucancel(void)`: `ubefore_ok = 0`. Called on every way a user action ends without
  being applied, and at the start of `gy__tiles_apply` and `gy__uundo`, so a stale before-line can
  never be pushed over a different layout.
- `static void gy__upush(const char *line, uint64_t closed)`: copy into `uring[uring_at]` and
  `uclosed[uring_at]`, `uring_at = (uring_at + 1) & 15`, `uring_n = min(uring_n + 1, 16)`. A line of
  `GY__ULINE` or more bytes: clear the ring instead.
- `static int gy__ucapture(gy__tile *tl, int leaf)`: the user SIZE axes for the tile. For each axis d
  (H, V) walk up from the leaf through `parent` to the nearest ancestor container p with
  `p.arr == d` (an H or V container; the leaf is never under a hider, see `gy__ulock_set`).
  **The competitor rule, per container:** the axis is taken only if, before the lock, no child of
  p holds a locked size on d: `GY__FIXA(c, d) == 0` for every child c of p (walked with
  `first`/`next`), the child whose branch holds the leaf included. So no other locked size, code
  or user, competes in that container, at any index. Only p is judged: a locked size in another
  container on d (an outer one, or one inside a sibling's branch) is not a competitor, because
  the layout holds each size only in its own nearest container. So Side pinned at the root and
  Main pinned in the Main/Log container both hold. The rule is the capture's only: the loader
  (2.4 step 8) keeps whatever the line holds, as a live state does. Then `uw` (or `uh`) = the leaf's px size on d
  / `(gy__c.scale * giveway)`, the same factor `gy__tlayout` uses (g2.md 2.7: `k = scale *
  giveway`). `gy__c.scale` already includes the fit zoom `fitz`
  (GUICy's own 75 % zoom when the window is too small), so a size captured while that zoom is active
  is divided by the zoomed factor and comes out as the 100 % DIP size; nothing divides by `fitz` a
  second time. No ancestor on d, or a competitor: that axis stays 0. SIZE goes into `ulock` only if
  `uw > 0 || uh > 0`.
- `static int gy__ulock_set(int t, int on)`: the one place that changes `ulock`. Returns 0 with no
  change when `!user_lock_ok` (no message: the key is then the app's, 2.5), or the tile has no leaf
  (closed or never opened: no message, the API caller sees 0; Alt+L always acts on an open tile).
  Refuses through `gy__refuse` when `layout_lock` ("Locked: the layout"), or (on) the free bits
  `GY_LOCK_USER & ~lock` are 0 ("Locked: <name>"). (On) refuses with "Can't pin a tile inside
  tabs: <name>" (the shown name, 2 s, the same message box) when the tile's leaf is under a hider
  (`gy__tn_under_hider(leaf)`, a `GY__FN` helper G2 ships, g2.md 2.3), because a pinned tile
  under a hider breaks G2's check 11 (2.2). Refuses with "Let go of the drag first" when
  `gy__udrag()`. On: `ulock = free bits` (SIZE only if `gy__ucapture` took an axis), message
  "Locked by you: <name>". Off: runs whenever the stored `ulock != 0` (not only when `GY__ULK != 0`):
  `ulock = 0, uw = uh = 0`, message "Unlocked: <name>". So stored bits that a later code lock now
  hides completely can still be taken down by the user (Alt+L toggles on the stored value, below),
  and they do not come back by surprise when the app drops that code lock. Such an "off" changes no
  saved line (hidden bits are never written to the tail), so `gy__uend` pushes nothing for it; it is
  not an undo step. Code bits are never read for writing here. Wrapped in `gy__ubegin` / `gy__uend`,
  so a lock is one undo step. **`gy__ubegin` runs only after every refusal check** (allow flag, no
  leaf, layout lock, no free bits, under a hider, `gy__udrag()`), right before `ulock` is
  written; `gy__uend` follows the write. When it changed `ulock` it calls `gy__ask(1)` (speed's
  only way to ask for a frame, speed.md 6 rule 2), so a call from the app's own menu outside a
  frame redraws the padlock. A refused call never calls `gy__ubegin`, so a `gy_tile_user_lock` from the
  app during a held title drag can't overwrite or cancel the drag's before-line, and the drop stays
  one step.
- `static void gy__uclear_all(void)`: `ulock = uw = uh = 0` on every tile; `gy__ask(1)` when it
  cleared a bit. Used by the reset key, `gy_tiles_reset`, `gy_allow_user_lock(0)` and the FULL
  prologue of `gy__tiles_apply`.
- `static int gy__tkey_text(int a, char *out, int cap)`: the binding of tile action a as the keys
  line writes it (`Alt+Backspace`), the same lookup as `gy_tile_keys_save` (`gy__key_codes` /
  `gy__key_names`, modifiers in the same order); returns 0 for an unbound action. Under the switch
  only; `gy_tile_keys_save` is not changed (default build untouched).
- `static int gy__uundo(void)`: refuse when `layout_lock` (`gy__refuse(-1)`, "Locked: the layout").
  Refuse while `gy__udrag()`: message "Let go of the drag first", return 0; the drag goes on
  unchanged. Ring empty (`uring_n == 0`): message "Nothing to undo", return 0. Otherwise
  `gy__ucancel()`, then pop the newest entry: `i = (uring_at - 1) & 15`, copy `uring[i]` into a
  36,864-byte stack buffer and take `m = uclosed[i]`, then `uring_at = i` and `uring_n--` (so the
  next push overwrites slot i, and the slot before it is the next pop). When `tfocus >= 0`, remember the
  focused tile's name (`tn[tfocus].tabs[active]`). When `tfocus < 0` (an empty tree: the last
  Alt+W emptied it, guicy.h ~2936, and a `tn[-1]` read has no guard) remember none. Then call
  `gy__tiles_apply(buffer)` (below). **If the apply refuses the line** (it returns 0; G2's loader
  then changes nothing, g2.md 2.5), the history no longer fits the app: say the app changed
  `gy_tiles_version` since the step was saved, so the ring's `gy2:v<n>:` lines are all refused.
  Then the ring is cleared (`uring_n = uring_at = 0`), the message is "Undo lost: the saved layout
  could not be read", and `gy__uundo` returns 0 with the layout as it was. Otherwise run the
  closed-set step with `m`, then focus the remembered tile again if there is one and it is still in
  the tree, by the same steps as `gy_tile_focus` (G2 runs `gy__tn_show(leaf)` first, g2.md 2.7, so
  `tfocus` is always a shown leaf); otherwise focus stays where the apply put it,
  `gy__first_leaf(troot)` (G2's: the first leaf of the shown branch). Then `gy__tlayout(troot,
  ...)` only when `troot >= 0`, and `gy__ask(1)`. The guard is needed: part 1 below can remove every
  tile (the app closed all the tiles of the popped line after the snapshot), which leaves `troot ==
  -1` and `tfocus == -1` (`gy__tile_remove`, which G2 keeps: an emptied leaf is unlinked, freed and
  `gy__tn_norm` runs, g2.md 2.7), and `gy__tlayout(n)` starts `gy__tnode *t = &gy__c.tn[n]; t->r =
  r;` with no `n < 0` check (today's guicy.h ~2789; G2 keeps that start). Does not push (no redo in
  this group). The copy keeps the line safe even if a later change lets the apply touch the ring.
  **Stack:** about 79 KB while it runs: the 36,864-byte copy, plus the apply, which is G2's loader
  (about 41 KB, g2.md 2.2 "Stack use", plus 768 bytes more because each of the 64 tiles in its
  restore copy holds `ulock`, `uw`, `uh`) and the tail's 1,024-byte entry list (2.4). The doc
  comment of `gy_layout_undo` (section 1) says so. Fine on the 1 MB main-thread stack; an app that
  calls it from a small worker-thread stack must not.
  The closed-set step has two parts, in this order:
  1. For every tile t below `ntl` that IS in the tree after the apply and has `app_closed` set:
     `gy__tile_remove(t); hidden = 1; ulock = uw = uh = 0` (a tile out of the tree holds no pin,
     2.4). (G2's build pass sets `hidden = 0` on every tile it places, so a
     tile the app closed after the snapshot but that the line holds would otherwise come back; an
     undo never reopens a tile the app closed.)
  2. For every tile t below `ntl` that is NOT in the tree after the apply: `app_closed` set: stays
     hidden; bit t set in the popped mask: `hidden = 1` (the user had it closed then, so it stays
     closed); otherwise `hidden = 0` (a tile the app opened after the snapshot, or one the user
     closed after it that the line does not hold: it comes back by its rule through
     `gy__tile_ensure` at its next `gy_tile`, as today).
  This is what fixes the case "Alt+W on Log, reset, undo": the step before the reset holds the line
  without Log and a mask with Log's bit, so Log stays closed and the line is that step's line.
- `static int gy__tiles_apply(const char *line)`: G2's `gy_tiles_load` body (g2.md 2.5), shared by
  undo and the app (2.6 gives the exact form that keeps the default build's code as G2 has it).
  Its first line stays `if (!gy__init() || !line || !*line) return 0;`. G2 reads a line in two
  passes and never half-applies one: a check pass that writes nothing, then a copy of the tree and
  tile state on the stack, then the build. **The FULL prologue** (`gy__ucancel()`, `udiv_n = -1`,
  `gy__uclear_all()`) runs only after the check pass has passed and the copy is taken, right
  before the build (2.4 gives the whole order). So `gy_tiles_load("")` or `gy_tiles_load(NULL)`
  (an empty ini value) changes nothing, and **a line G2 refuses changes nothing either**: no user
  lock is cleared, the tree, the focus and the ring stay. (Revision 9 had a broken line empty the
  tree, which was today's loader; G2 keeps the layout instead.) If G2's final checks fail after the
  build, G2 puts its copy back; the copy holds `tl[]` and so the user locks come back with it, and
  the call returns 0. Only `ubefore_ok` and `udiv_n` stay cleared then, so a drag held across that
  call is not an undo step (the same as for an applied load).
  `gy_tiles_load` = the wrapper in 2.6: an empty or NULL line returns 0 and clears nothing; a line
  the apply loads (return 1) clears the ring (an app load is a new start); a refused line (return 0)
  keeps the ring, because nothing changed. A title drag held across an app load keeps going as
  today; its drop then has no before-line and is not an undo step (rare, and the app's load has
  just cleared the ring anyway).

### 2.4 The saved line: a tail for user locks

G2's gy2 format (g2.md 2.4) is unchanged. A tile **counts for the tail** only when it has user
bits (`GY__ULK != 0`), is in a leaf (`gy__tile_leaf(t) >= 0`) and that leaf is not under a hider.
These are the same tiles the loader keeps (step 6), so nothing is written that a load would
drop. Only when at least one tile counts, `gy_tiles_save` appends, right after the tree, one
entry per counting tile, in the tree's pre-order (leaves from `troot`, tabs in order):

```
;u=<flags hex>,<uw>,<uh>,<name>|<flags hex>,<uw>,<uh>,<name>...
gy2:v1:H0.300([Side],[Main|Log]);u=1f,512.000,0.000,Main
```

The flags written are `GY__ULK(t)` (never a code bit). `uw`/`uh` with `%.3f` as the shares are.
The name is the tile's whole stored label (g2.md 2.4a: the `##` part included), written with G2's
name escape, exactly as the tree writes the same name (g2.md 2.4: `\` before `|` and the other
bytes the grammar escapes, control bytes as `\xHH`), so a name can hold `|` or `,` and the tail
still splits right: an entry ends only at an unescaped `|`,
and the name is last, so the reader takes the first three fields up to the first three commas and
the rest of the entry is the name. With no user locks the line is byte-equal to G2's, so every
G2 golden and test line stays equal. G2's saver checks the whole line, tail included, against
`GY__LINE_MAX` and returns 0 when it would pass it (g2.md 2.4). A tail adds up to 276 bytes per
locked tile (2.1), so an app's save buffer must be `GY_TILES_LINE` bytes (section 1); a smaller
buffer gets `gy_tiles_save() == 0` when a line doesn't fit. Every new test saves into
`char[GY_TILES_LINE]`.

**Where the tree ends.** G2's gy2 grammar refuses "junk after the end" (g2.md 2.5). In the FULL
build the check pass treats exactly `;u=` right after the root node as the end of the tree and the
start of the tail; any other byte there still refuses the line, as G2 says. The whole line, tail
included, counts toward G2's `GY__LINE_MAX` (36864 in a full build). An old line (no `gy2:`) keeps
today's rule (bytes after the tree are ignored), and a `;u=` right after its tree is read as a
tail too. **A default build refuses a gy2 line with a tail** (G2's junk rule, unchanged in the
default build). Revision 9 said a new line also loads in an old build; with G2 that holds only
for lines without user locks. Section 8 names it, and section 7 asks g2 whether its default
build should skip a `;u=` tail instead.

Loader order (`gy__tiles_apply`, on G2's two passes, g2.md 2.5), so the same line always gives the
same tree whatever came before, and the line's own user locks are in force while the code-locked
tiles are put back:
1. `if (!gy__init() || !line || !*line) return 0;` (G2 keeps it).
2. G2's check pass, which writes nothing, with the tree's end as above. A refused line returns 0
   here and nothing changes: no user lock, no ring, no `ubefore_ok`, no `udiv_n`.
3. G2's copy of the tree and tile state on the stack (its `tl[]` copy holds `ulock`, `uw`, `uh`).
4. The FULL prologue (2.3): `gy__ucancel()`, `udiv_n = -1`, `gy__uclear_all()`. No user lock left
   over from before the load is seen by anything below.
5. G2's build pass, unchanged (pre-order nodes, `gy__tile_add` for names, `tleaf_stale = 1`, then
   `troot`, `tfocus = gy__first_leaf(troot)`, `tzoom = -1`, `tloaded = 1`).
6. The tail, read into a list on the stack before the lock block (one `#ifdef` block between
   G2's `tloaded = 1` and its lock block): if the tree ended at `;u=` and `user_lock_ok`, read
   entries up to `GY__TILEMAX` (64) into `struct { int t, flags; float uw, uh; } e[GY__TILEMAX]`
   (1,024 bytes). Each name is unescaped by G2's own unescape; an entry whose name breaks G2's name
   rule (empty, over 63 bytes after unescaping, a bad escape or a raw control byte) is skipped,
   and reading goes on after the next unescaped `|`. Each good name is looked up with
   `gy__tile_find(gy__hash(name, 0x711E))` (the whole label, as G2 finds tiles), never
   `gy__tile_add`: a name GUICy has no tile for is skipped, so a hostile tail can never create
   tile slots (`ntl` is unchanged by the tail; test 10 checks it). A tile found but not in the tree
   after step 5 (`gy__tile_leaf(t) < 0`, a closed tile) is skipped, and so is one whose leaf is
   under a hider (`gy__tn_under_hider`, 2.2 "Pinned tiles and hiders"); a tile named twice keeps
   the first. Flags `& GY_LOCK_USER & ~code lock`; `uw`, `uh` through `gy__atof` (the tail keeps
   that leniency; G2's strict number rule is for the tree), and a value that fails `v >= 0 && v <=
   16384` (a non-number, NaN, out of range) makes that axis 0; SIZE is dropped when both axes are
   0. Then the list is applied: `ulock`, `uw`, `uh` are written on those tiles now.
7. G2's lock block, unchanged: every tile with a **code** MOVE, SIZE, TABS or SPLIT lock leaves the
   tree and is placed again by its rule (its condition reads `.lock`, 2.2). Because step 6 ran
   first, the line's user locks are in force when it calls `gy__tile_insert`, but every tile the
   lock block places holds a code lock, so insert reads its targets' code bits only (`GY__PLOCK`,
   2.2 "A code-locked tile is placed as if no user lock existed"). A code-locked tile whose
   `tab_of` names a pinned tile therefore joins that tile's stack, exactly as it does for an app
   open and exactly as it would with the tail cut off: the tail never decides where a code-locked
   tile goes (test 18). The tail is still read before the lock block, so the hider skip of step 6
   sees the built tree and nothing else changes order.
8. G2's `gy__tn_norm(troot)`, then the commit: for each list entry whose tile is no longer in the
   tree (its own re-place found no room; a user-locked tile is only re-placed when it also holds a
   code lock), `ulock = uw = uh = 0`. That is the whole commit. **The commit runs no competitor
   rule** (the earlier text ran the capture's rule here; it is gone). A live state keeps a user size
   that loses: to a code size in its container (2.2, `GY__KFIX` ranks code first at layout
   time), to a first user size that a tree change brought into the same two-child container
   (section 8, G2's "first side wins"; with three or more children every one holds, clamped), or
   on an axis that no
   longer has a container. So the loader keeps it too: what the line holds for a tile in the
   tree is what the tile holds after the load. A losing size is simply not held by the layout,
   exactly as live, and it holds again when the code size or the other size leaves. Any mix is
   safe for the layout, because `GY__KFIX` and G2's own m == 2 and m >= 3 rules already pick
   one meaning for it. So every line a live state saves loads back the same (save, load, save
   byte-equal; tests 5b, 9, 10, 22), and an undo across such a state brings back every user
   size. Only the capture (2.3) refuses a second size in a container; a hand-edited line may
   hold two, and the layout then follows G2's rule. This step only takes user bits away from
   tiles not in the tree, so it can't change where step 7 put anything; the tree is still a
   function of the line's tree alone.
9. G2's final checks: every re-placed tile in a leaf and `gy__tn_check() == 0` (check 11 counts
   user locks, check 12 only code TABS, 2.2). On a failure G2 puts the copy from step 3 back (user
   locks included) and returns 0.

**A tile out of the tree holds no pin.** The saver writes no entry for it, so a stored pin
there would be lost by the next undo (the FULL prologue clears every user lock) or reload, even
an undo of an unrelated step. So the bits are cleared when the tile leaves the tree by the app:
`gy_tile_close` (the public call, in the FULL build) sets `ulock = uw = uh = 0` after its
`gy__tile_remove`, and so does closed-set part 1 of `gy__uundo` (2.3), which removes app-closed
tiles the same way. The internal `gy__tile_remove` is **not** changed: the code placement's
remove and insert (the loader's lock block, `gy_tile_rule`'s re-place) must keep a pin. If such
a re-place finds no room, the FULL wrapper of `gy__tile_insert` (2.2) clears the bits of t when
it returns with t in no leaf, the same as step 8 does on a load. A user close never meets a pin
(CLOSE is in the user set). So no tile out of the tree ever holds stored user bits, live or
after a load.

Any other tail is ignored as today. A broken tail never fails the load. Tiles not named keep
`ulock = 0` from step 4 (a loaded line is the whole user state). If T1 is in, steps 6 and 8 each
bump `tgen` (section 7).

### 2.5 Hooks in the existing input code

- `gy__tile_keys`: before `gy__take_key`, skip `GY__TA_LOCK` when `!user_lock_ok` (the key is then
  the app's). **While `gy__udrag()`, every layout-changing tile key is refused**: swap, grow,
  shrink, flip, close, reset, lock and undo are eaten with "Let go of the drag first" and change
  nothing (no `gy__ubegin`, so the drag's own before-line is never overwritten). Focus moves, zoom,
  next tab (G2's Alt+T odometer included) and G2's `tab_menu` key still work as today (not undo
  steps, and they never touch `ubefore`). A key on the very frame the button goes up is still refused (the drag closes after the keys run); the user
  presses it again. A key on the very press frame is not refused (the drag starts after the keys
  run, see `gy__udrag` in 2.3); it is its own step. Otherwise wrap the action branch (swap, grow,
  shrink, flip, close, reset) in `gy__ubegin()` / `gy__uend()`: a key is applied or refused inside
  the one call, and `gy__uend` compares the line and the closed mask, so a refused key pushes
  nothing. **Every exit of a wrapped branch ends the step.** Today's close and reset branches
  leave early (guicy.h:3071 `gy__refuse(f); continue;`, 3073 and 3075 `if (f < 0) return;`), which
  would skip a trailing `gy__uend`. So in the FULL build the close refusal becomes `gy__ucancel();
  gy__refuse(f); continue;`, and in close and in reset `gy__uend()` runs right after the action,
  before `f = gy__c.tfocus; if (f < 0) return;`. A refused Alt+W then leaves `ubefore_ok == 0`,
  and Alt+W on the last tile, or a reset that leaves the tree empty, is pushed like any other
  step. The other wrapped branches have no early exit; their `gy__uend` sits at the end of the
  branch. The FULL reset branch's layout-lock refusal and the `gy__udrag()` refusal come before
  `gy__ubegin`, so they need no cancel. New branches:
  `GY__TA_LOCK`: `t` = the active tab of the focused leaf; `gy__ulock_set(t, tl[t].ulock == 0)`
  (the toggle reads the stored bits, so a tile whose stored bits a code lock now hides gets "off",
  2.3).
  `GY__TA_UNDO`: `gy__uundo(); f = gy__c.tfocus; if (f < 0) return;` (the same guard the reset
  branch has). An undo can leave the tree empty (closed-set part 1, 2.3), and the key loop's
  `gy__tlayout(gy__c.troot, ...)` after every taken key must never run on -1 or with a stale `f`.
  `GY__TA_LOCK` needs no guard: `gy__ulock_set` never changes the tree or `tfocus`.
  A refused key is eaten, as every tile key is today.
- **Reset and user locks (decided: option a).** The reset key (`GY__TA_RESET`) runs, inside the one
  wrapped step, `gy__uclear_all()` then `gy_tiles_reset()`. "Back to the code layout" means the code
  layout: no user locks. The user asked for it, so it is not a user move of a locked tile against
  that tile's lock; it is the user taking all their own pins down at once, and one undo brings back
  the layout and every user lock with it (the before-line holds the `;u=` tail). When it cleared at
  least one user lock, the message is "Code layout (<undo key> to undo)", the key text from
  `gy__tkey_text(GY__TA_UNDO)`; with undo unbound, plain "Code layout". The app's own
  `gy_tiles_reset` also calls `gy__uclear_all()` (one meaning for "code layout"), but does not push.
  **Reset under the layout lock (new behaviour, FULL build only).** Today the reset key is NOT
  refused by `gy_layout_lock(1)`: the branch is `else if (a == GY__TA_RESET) { gy_tiles_reset(); f =
  gy__c.tfocus; if (f < 0) return; }` (guicy.h:3075) with no lock check, and `gy_tiles_reset`
  (guicy.h:2993) has none either; `t_l1_layout_lock` never sends the reset key. Without a change the
  FULL branch would clear every user lock and move the layout while the layout is locked. So the
  FULL reset branch starts, before the `gy__udrag()` check and before any `gy__ubegin` or
  `gy__uclear_all`, with `if (gy__c.layout_lock) { gy__refuse(-1); continue; }` ("Locked: the
  layout"): nothing is cleared, nothing moves, nothing is pushed. This line sits inside `#ifdef
  GUICY_TILING_FULL` (form a): the default build keeps today's unrefused reset, so the 2.6
  byte-equal gate and test 1 hold. The gap in the default build is an L1 matter (PLAN-v2 L1 says the
  gate is "used by ... reset"); fixing it there changes default code and is left to an L1 fix, not
  this group. The app's own `gy_tiles_reset` is not refused (the app has the power). Option b
  (refuse reset while any user lock exists) was declined: it would leave the user with no one-key
  way back once anything is pinned.
- `gy__tile_chrome`, dividers. G2's divider pass (g2.md 2.7 "Dividers") draws one divider per
  pair of neighbours i, i+1 in each shown H/V container n. Its id `id` is `0x7D1Du + n` for i == 0
  and `gy__id3(GY__K_DIV, n, i)` for i >= 1, and its gate is `gy__may_div(n, i)`. Full hooks into
  that loop, for every divider, whatever its index. **A press can nudge the divider (today's
  behaviour, kept).** On the press frame `held` is already true (`gy__button_logic` sets `active`
  on `pressed[0]`), so the code sets the shares from the pointer on that frame. For m == 2 with no
  fixed child G2 keeps today's formula to the bit: `w_0 = clamp((mx - r.x) / r.w, 0.1, 0.9)`, with
  `mx` read through speed's `gy__mxr()` (g2.md 6, speed.md 6 rule 1). It divides by the whole node
  width, while `gy__tlayout` lays out `aw = avail * w_0` with `avail = r.w - split`; a press in the
  middle of the divider gives `(aw + split/2) / r.w`, which equals the old share only in lucky
  cases (0.5 with an even `avail`). G2's share-space formula for m >= 3 (or beside a fixed child)
  measures the edge from the pointer too, so a press there can nudge the same way. So a press with
  no movement can move the divider by up to `split/2` px and change the `%.3f` text. The FULL build
  does not change this (keeping a grab offset would move every existing divider-drag test's end
  position by up to `split/2` px and break `full_neutral`); instead the step rule follows the
  saved line: **a press is an undo step exactly when the saved line changed**, like every other
  action.
  A drag opens as an undo step on its first held frame (the press frame):
  `if (held && (udiv_n != n || udiv != id)) { gy__ubegin(); udiv = id; udiv_n = n; }`, placed
  before the shares are changed.
  **End of a divider drag**, after the divider loop: `if (udiv_n >= 0 && !gy__c.down[0])` (the
  button is up: a release, or a lost button with no release message; `held` is not used, because
  `gy__c.active` is cleared only on `released[0]`, guicy.h:3935, and stays set after a lost
  button): `tn[udiv_n].used && !tn[udiv_n].leaf` -> `gy__uend()` (it compares the saved lines and
  the closed mask, so it pushes exactly when the drag, or the press alone, changed the line), else
  -> `gy__ucancel()`; then `if (gy__c.active == udiv) gy__c.active = 0;` and `udiv_n = -1`. The
  compare with `udiv` works for a hashed id too, so a lost button on divider 2 of a row of four
  leaves no stuck `active` (test 22). If the container is gone mid-drag (an app load sets `udiv_n =
  -1` itself; an app `gy_tile_close` can collapse it through `gy__tn_norm`), either the node is
  free (`gy__ucancel`) or `gy__uend` compares the lines and pushes only a real change. So one drag
  is one step, a press that leaves the saved line equal pushes nothing, a drag cut off by a lost
  button that did change the line is one step like a released one (the layout did change, by the
  user), and no stale before-line or stuck `active` is left. A locked divider never starts a step:
  the loop's inline lock test (2.2 "The gates", through `GY__FIXA`) clears `held` on the same
  frame, right after `gy__button_logic` set it and before the drag-begin line runs, and calls
  `gy__may_div` on the press for the message.
  **Double-click to the middle**, in this order on the second press's frame: `held` is true there
  too (the second press sets `active` like the first), so the drag-begin line above runs first and
  opens the step (`gy__ubegin`, `udiv`, `udiv_n`); the double-click branch does not call
  `gy__ubegin` again. It sets G2's middle (`w_i = w_{i+1} = P / 2`, so 0.5 for m == 2, today's
  value) and `active = 0` as today, then calls `gy__uend()`, which pushes if the line changed and
  clears `ubefore_ok`. `udiv_n` stays `n` until the button goes up; the end of the drag then calls
  `gy__uend()`, a no-op because `ubefore_ok` is already 0, and clears `udiv_n`. Until the button
  goes up `gy__udrag()` is true (`udiv_n >= 0`), so layout keys are refused ("Let go of the drag
  first") for those frames. A double-click is two presses: the first one is an ordinary
  press (a step only if it nudged the line), the second is at most one more step.
- `gy__tile_chrome`, title drags: `gy__ubegin()` where `tdrag` is set from -1 (the press). `gy__uend()`
  only in the two branches that applied a change (the stack branch after the tab is added, the swap
  branch after `gy__tile_swap_leaves`). Where `tdrag` is cleared (`released[0] || !down[0]`),
  `gy__ucancel()` (a no-op after an applied drop). So a refused drop, a drop on the same leaf, a plain
  tab click (press and release over the same leaf: the loop `continue`s on `n == from`, the active
  tab changes, nothing is pushed) and a drag whose button was lost (a title drop applies only on a
  release) all push nothing and leave no stale before-line. Because keys can't call `gy__ubegin`
  while `tdrag >= 0`, the before-line from the press is the one the drop pushes.
- Tab clicks (active tab changes) are not undo steps.
- App calls (`gy_tile_open`, `gy_tile_close`, `gy_tile_rule`) never push and never clear the ring.
  `gy_tiles_reset` called by the app does not push; the reset key does (it is inside the wrapped branch).
- `gy_allow_user_lock(on)`: first `if (!gy__init()) return;` (like `gy_keys_owned`, guicy.h ~2698),
  so the flag is set in a context that is already made and the first `gy_begin` / `gy_offscreen` /
  `gy_tiles_load` can't wipe it (`gy__init` zeroes the whole context only while `!ready`). Then
  `user_lock_ok = on != 0`. On 1: `gy__tile_clash_check()` (2.1). On 0: `gy__uclear_all()`;
  `gy__ask(1)`; the ring stays (its lines will load without their user locks).
  Order for apps (section 1 and README): call `gy_allow_user_lock(1)` before `gy_tiles_load`, or the
  line's user locks are dropped; test 9 checks both orders. `gy_shutdown` zeroes the context and
  with it the flag, so an app that shuts down and starts again calls it again.

### 2.6 Keeping the default build's code as today

"Today" in this section means the merged head before full (speed and G2 in).
- `gy__fix`, `gy_tile_keys_save`, `gy_tile_keys_load` and G2's loader lock block are not touched.
- `GY__TLK(p)` is `((p)->lock | 0)` without the switch, the same expression as G2's `p->lock`.
  Sites that index (`gy__c.tl[gy__c.tdrag].lock`) take `GY__TLK(&gy__c.tl[gy__c.tdrag])`.
- `GY__FIXA(n, d)` and `GY__KFIX(p, c, d)` are `gy__fix(n, d)` and `gy__fix(c, d)` without the
  switch, `GY__KNEED(p, c, d)` is `gy__tneed(c, d)` and `GY__PLOCK(n)` is `gy__sub_lock(n)`, so
  every site (2.2) calls what G2 calls there. The `GY__FIXA` sites are `gy__may_div`, the divider
  loop's inline "locked: no drag, no cursor" test (both children i and i+1) and `gy__ucapture`. `gy__tiles_fit`'s second round (`udrop`), the
  gold note's `|| udrop` and `gy__tile_insert`'s `uplace` wrapper are FULL-only `#ifdef` blocks.
- `gy__tn_check`: check 11 reads `GY__TLK` (the same expression as G2's without the switch);
  check 12 keeps `.lock` in both builds (2.2). So the default build's check is G2's.
- The FULL-only `;u=` end of the gy2 tree in G2's check pass (2.4) is one `#ifdef` block; the
  default build's check pass is G2's.
- `gy__strip`'s user pill (`*locked == 2`, 2.2) is one `#ifdef` block; the default build never
  sets 2 and draws G2's strip.
- `gy_tiles_load` keeps its body in place under one name macro:
  ```c
  #ifdef GUICY_TILING_FULL
  static int gy__tiles_apply(const char *line);
  int gy_tiles_load(const char *line) {
      int r;
      if (!gy__init() || !line || !*line) return 0;          /* an empty ini value: nothing changes */
      r = gy__tiles_apply(line);
      if (r) gy__c.uring_n = gy__c.uring_at = 0;             /* an app load is a new start; a refused
                                                                line changed nothing (G2) */
      return r;
  }
  #define GY__TLOAD_FN static int gy__tiles_apply
  #else
  #define GY__TLOAD_FN int gy_tiles_load
  #endif
  GY__SMALL GY__TLOAD_FN(const char *line) { /* G2's body; the FULL blocks inside #ifdef */ }
  ```
  so the default build compiles the same function under the same name, not a split one.
- `gy__tile_clash_check` gains one line inside `#ifdef GUICY_TILING_FULL` in its action loop
  (2.1); the default build compiles the loop as today.
- The reset branch's layout-lock refusal (2.5) is one line inside `#ifdef GUICY_TILING_FULL`; the
  default build's reset branch is today's.
- Revision 9's FULL-only `tab_of` line is gone (2.2): G2's own `tab_of` check covers it.
- The title menu (2.7): the strip's `rtab` / `rtab_r` out fields and the one line in
  `gy__strip` that sets them, the open line in the leaf chrome, the `gy__umenu()` call after the
  leaf loop and the `gy__umenu_run()` call after `gy__tile_keys()` are each one `#ifdef` block.
  So is the leaf chrome's focus-on-press line (2.7 "A pick never moves the focus"): the FULL form
  adds `&& !gy__upop()`, the default form is speed's line as today, and `gy__upop` itself is a
  FULL-only block.
  The default build has no title menu: a right-click on a title does nothing, as today.
- All other additions are whole blocks inside `#ifdef GUICY_TILING_FULL`.

Gate (test 1): `guicy.o` byte-equal (`cmp` of the default build's object against the merged
head's before full). If clang -O2 still gives a different object for a change that is code-free in
the default build (a different symbol order, an alignment pad), the gate falls back to all of:
`.text` size equal to the merged head's (`size`), `objdump -d` of each function equal except for
addresses, every default golden and `--old-theme` hash equal, every default test row of the merged
head passing (speed's and G2's rows included), with and without `--speed-off` and `--no-more`.
BENCH.md says which form passed.

### 2.7 The title menu (question 10, decided 2026-11-29)

The user's rule: every feature one click or one key away. The keys stay as they are (Alt+L,
Alt+Backspace, Alt+W, and T4's Alt+F2 later). This adds the click.

**What the user sees.** A right-click on a tile's name in its title bar opens a small menu at the
pointer. The menu is for that tile (the tab right-clicked, in a stack), not for the focused one.
Rows, top to bottom:

| Row | Shown when | Greyed, with this hint | Does |
|---|---|---|---|
| Lock | `user_lock_ok` and the stored `ulock == 0` | "Locked by the app" when `layout_lock`, or when the code lock leaves no free bit (`(GY_LOCK_USER & ~lock) == 0`); "Can't pin a tile inside tabs" when the leaf is under a hider (`gy__tn_under_hider`) | `gy__ulock_set(t, 1)` |
| Unlock | `user_lock_ok` and the stored `ulock != 0` | "Locked by the app" when `layout_lock`, or when a code lock now hides every stored bit (`GY__ULK(&tl[t]) == 0`) | `gy__ulock_set(t, 0)` |
| Close | always | "Locked by the app" when the code lock holds CLOSE or `layout_lock`; "Locked by you" when only the user's bits hold CLOSE (`GY__ULK`) | `gy__uclose(t)` (below) |
| Float | only once T4 is in (section 7) | T4's gate, with the same two hints | T4's float action |
| Undo layout | always | "Locked by the app" when `layout_lock`; "Nothing to undo" when `uring_n == 0` | `gy__uundo()` |

The rules for code locks:
- **A code lock is never offered to the user.** Unlock shows only for the user's own stored bits
  and clears only `ulock` (2.3), so the tile's code lock is the same after it. Unlock is live only
  when `GY__ULK(&tl[t]) != 0`, so at least one bit the user can see gets freed. When a later code
  lock hides every stored bit, the title shows the code padlock, not the user pill (the pill needs
  `GY__ULK && !lock`), and an "off" leaves the tile just as locked. So the row is greyed there,
  with "Locked by the app": a live "Unlock" would promise to free a tile only the app holds.
  Alt+L still clears those hidden stored bits (2.3, 2.5), so the action stays one key away. A tile with only a
  code lock shows Lock, greyed when the code lock leaves nothing to add. With some bits free,
  Lock is live and adds only the free bits, as Alt+L does.
- **Undo never undoes a code lock.** Code locks are never in a saved line (section 3), and undo
  loads through the loader that puts every code-locked tile back on its rule (2.3). So the row
  can't move or free a code-locked tile.
- **The layout lock is the app's lock**, so under `gy_layout_lock(1)` every row is greyed with
  "Locked by the app".
- With `gy_allow_user_lock(0)` there is no Lock and no Unlock row (the app turned user locks off);
  Close and Undo layout stay, as their keys do.

A greyed row is drawn by today's disabled look (`text_off`) and picks nothing; the menu stays
open. Its hint is a normal tip: it shows after the usual 500 ms while the pointer is on the row
(`gy__tip_draw`, today's tip box: `tip` fill, `border`, `text`). No new colours. Esc closes the
menu, a click outside closes it, and so does a pick (today's context-menu rules).

**Built from the existing popup machinery.** The menu is a plain right-click menu:
`gy_context_begin`, one `gy_menu_item` per row, `gy_context_end` (guicy.h ~2385-2410). Greyed rows
are wrapped in `gy_disable_begin` / `gy_disable_end`, which is also how W2 says to grey a row
(w2.md section 1). The labels are plain ("Lock", no `&`, no `\t`), so they draw the same before
W2 and through W2's plain-row path after it (w2.md 2.7). So the menu works on today's code and is
restyled by W2 with no change here. It uses the one popup slot, so a combo, another context menu,
G2's » list or T1's divider menu can never be open at the same time (g2.md 2.3 "When the » list
is open").

**How it opens.** Under the switch `gy__strip_t` gains two out fields, `int rtab; gy__ir rtab_r;`
(the shown tab a right button was released over this frame, and its rect; `rtab = -1` none). In
`gy__strip`, where each shown tab's rect is known, one line sets them on
`gy__c.released[1] && gy__mouse_in(tab)`. The leaf chrome, after its `gy__strip` call: when
`rtab >= 0`, no drag is held (`!gy__udrag()`) and `!gy__c.disabled`, it sets `umenu = tile + 1`
and `umenu_r = rtab_r`. Only leaf title strips open it. G2's TABBED strips and STACKED title
rows name containers, not tiles, and get no menu in this group.

New context fields (tiling block, under the switch): `int umenu;` (the tile whose menu is open,
plus 1; 0 none, so a zeroed context is right), `int umact;` (a picked row waiting to run, 0
none), `gy__ir umenu_r;` (the rect it opened on). All three are drawing or input state, so they
go in speed's `gy__carry` (4-byte group, one `#ifdef`, like `udrop`), in `gy__carry_take` and in
`speed_carry_fields`' member sum in the FULL build. 24 bytes.

```c
#ifdef GUICY_TILING_FULL
enum { GY__UM_LOCK = 1, GY__UM_UNLOCK, GY__UM_CLOSE, GY__UM_UNDO };   /* T4 adds GY__UM_FLOAT */

/* one row; why != NULL: greyed, never picked, its hint as a tip */
GY__SMALL static int gy__umrow(const char *label, const char *why, int row) {
    int hit;
    if (why) gy_disable_begin();
    hit = gy_menu_item(label);
    if (why) {
        gy_disable_end();
        if (gy__mouse_in(gy__c.last)) gy__tip_draw(gy__id3(GY__K_TMENU, gy__c.umenu - 1, 1 + row), why);
    }
    return hit && !why;
}

/* after the leaf loop in gy__tile_chrome: draws the open menu, keeps the pick for the next frame */
GY__SMALL static void gy__umenu(void) {
    int t = gy__c.umenu - 1, leaf;
    gy__ir last = gy__c.last; uint32_t last_id = gy__c.last_id;
    if (t < 0) return;
    leaf = gy__tile_leaf(t);
    if (leaf < 0) { gy__c.umenu = 0; return; }      /* the tile left the tree: nobody draws the
                                                       menu, so today's code closes it */
    gy__c.last = gy__c.umenu_r; gy__c.last_id = gy__id3(GY__K_TMENU, t, 0);
    if (gy_context_begin()) {
        /* rows as in the table; each gy__umrow that returns 1 sets gy__c.umact */
        gy_context_end();
    } else gy__c.umenu = 0;                         /* closed (Esc, a click outside, a pick) */
    gy__c.last = last; gy__c.last_id = last_id;
}
#endif
```

`GY__K_TMENU` is a new kind constant, the next free value after G2's and T1's (g2.md 2.3 "Ids"),
so the menu's owner id and the tip ids are G2-style hashed ids. `gy__c.last` and `last_id` are put
back, so the app's next `gy_tip` or `gy_context_begin` never sees the title.

**When the pick runs.** `gy_menu_item` returns 1 on the release frame, after `gy__tile_keys` has
already run. The pick is kept in `umact` and `gy__ask(1)` asks for the next frame. There,
`gy__umenu_run()` runs right after `gy__tile_keys()` in `gy__tile_chrome` (the same point the keys
run, before the dividers, the titles and the tile contents are laid out), then `umact = 0`. So a
pick meets exactly the state a key meets, and nothing is drawn from a tree that changed
mid-frame. Each row checks its gate again there (an app call between the two frames may have
locked or closed the tile): `gy__ulock_set` and `gy__uundo` already do; `gy__uclose` does too.
The Unlock case also checks `GY__ULK(&tl[t]) != 0` again before it calls `gy__ulock_set(t, 0)`.
When it is 0 (the app hid every stored bit between the two frames), it refuses through
`gy__refuse(leaf)` ("Locked: <name>") and changes nothing. So the menu never runs an unlock that
the row would now grey.
When the row changed the tree, `gy__tlayout(troot, ...)` runs only when `troot >= 0` (the last
tile closed leaves an empty tree, as Alt+W can). An app `gy_tiles_load` or `gy_tiles_reset`
between the two frames clears `umact` (the FULL prologue of `gy__tiles_apply`, 2.4, and
`gy_tiles_reset`), so a stale pick never runs on a new layout. Refusals give today's messages
("Locked: <name>", "Let go of the drag first", ...), as the keys do.

- `static int gy__uclose(int t)`: the Alt+W branch's FULL body for tile t instead of the focused
  tab: refuse with `gy__refuse(leaf)` when `(GY__TLK(&tl[t]) | (layout_lock ? GY_LOCK_ALL : 0)) &
  GY_LOCK_CLOSE`; refuse with "Let go of the drag first" while `gy__udrag()`; no leaf: return 0.
  Otherwise `gy__ubegin()`, `gy__tile_remove(t)`, `tl[t].hidden = 1`, `gy__uend()`, `gy__ask(1)`.
  So a menu close is one undo step, counts in the user-closed mask (2.1) and is undone like
  Alt+W. A non-active tab of a stack can be closed this way; the stack keeps its shown tab.
- The Alt+W branch itself is not changed (keys stay as they are).

**A pick never moves the focus.** The menu opens at the pointer on the title and runs down over
the tile's body, so the left press on a row lands inside the leaf's rect. Today's leaf chrome sets
the focus on any left press inside that rect with a raw rect test that ignores popups (guicy.h
~3157, `if (gy__c.pressed[0] && gy__inside(r, gy__c.mx, gy__c.my)) gy__c.tfocus = n;`; speed turns
it into `gy__at(r)`, G2 keeps it). Unlike `gy__button_logic`, it is not blocked by `block_prev`.
So in the FULL build that line skips a press inside last frame's popup block, the same rects
`gy__mouse_in` skips on layer 0:
```c
#ifdef GUICY_TILING_FULL
        if (gy__c.pressed[0] && gy__at(r) && !gy__upop()) gy__c.tfocus = n;
#else
        if (gy__c.pressed[0] && gy__at(r)) gy__c.tfocus = n;     /* speed's form, as today */
#endif
```
```c
#ifdef GUICY_TILING_FULL
/* the pointer is on last frame's popup block (this menu, a combo list, G2's » list) */
GY__SMALL static int gy__upop(void) {
    int i;
    for (i = 0; i < gy__c.nblock_prev; i++) if (gy__at(gy__c.block_prev[i])) return 1;
    return 0;
}
#endif
```
Every rect test goes through `gy__at`, so speed's `speed_raw_reads` (b) stays at 0 and S2 sees
the answer. So the menu scene ends with the same `tfocus` as the key scene. The same holds for any
popup over a tile in the FULL build (a combo list from the app's tile, G2's » list): a press on it
no longer focuses the tile under it. The default build keeps today's line.

## 3. Interactions

- **Locks / L1 finality.** No path writes `.lock` except `gy_tile_rule`. `ulock` is masked with
  `~lock` on every write (key, API, loader) and again on every read (`GY__ULK`), because
  `gy_tile_rule` may add code bits later. Sizes: a code size beats a user size in every container,
  at any number of children (`GY__KFIX` in `gy__tlayout`, 2.2), so a code size set after the user's
  lock, or reached by a later tree change, always holds. `gy_layout_lock(1)` refuses Alt+L, the API, the reset key and undo (the reset-key
  refusal is new and FULL-only: today's reset key is not refused, see 2.5). Undo loads
  through the loader, which clears user locks, then re-places every code-locked tile by its rule, so
  an old ring line can't move a code-locked tile (even one locked after the line was saved). Code
  locks are never written to the line.
- **The user's own lock vs the gate.** A user-locked tile refuses user moves, sizes, closes and
  stacking with the usual "Locked: <name>", exactly as a code lock, until Alt+L on it again or the
  reset key (which clears every user lock, one undo step; see 2.5). A lock on one tab holds its whole
  stack (the gate is per leaf); only that tab shows the padlock. The app's own calls still work on
  it (the app has the power; only the user is held). An app `gy_tile_close` takes the pin down
  with the tile (2.4 "A tile out of the tree holds no pin"); one placement rule stays: a new app tile never
  stacks into a user-locked leaf, by fallback or by `tab_of` (TABS in the user set, 2.2). Undo may
  change a user lock, because each lock or unlock is its own step on the history (undo steps back
  over the lock first).
- **G2's containers.** A container may hold any number of children (2.2: the ranking, the gate
  and the capture work per container, over all its children). Tabbed and stacked containers
  ("hiders") never hold a pinned tile: Alt+L refuses one under a hider, the tail loader skips it,
  and G2's `gy_tile_arrange` refuses to hide a pinned tile (2.2 "Pinned tiles and hiders"). So
  G2's check 11 holds for user locks too. A user may pin one tab of a shared stack; check 12 reads
  only code TABS so that stays legal (2.2). Alt+T, the » list and G2's branch switching are not
  layout changes and never push a step (they change only `active`, as a tab click does); a
  `gy_tile_arrange` by the app is an app call and never pushes. Undo restores hiders and their
  shown child with the line (G2 writes `*` for the shown child).
- **Speed's rules (speed.md 6).** Full reads no mouse position of its own: the divider hooks sit
  in G2's divider loop, which reads `mx` through `gy__mxr()`; the title menu (2.7) tests the
  pointer only through `gy__mouse_in`, as every widget does, and opens on a release edge. Every frame request is `gy__ask(1)`
  (in `gy__uundo`, `gy__ulock_set`, `gy__uclear_all`, `gy_allow_user_lock(0)`); full writes
  `gy__c.passes` nowhere, so `speed_raw_reads` (c) holds. Full sets no cursor. State that drawing
  reads: `ulock`, `uw`, `uh` live in `tl[]`, which speed's `gy__carry_same` compares as whole
  bytes (speed.md 2.3, after Master Control's change 1); `lock_msg` is in the carry at the FULL
  size (2.1); `active` (cleared at a lost-button end) is in the carry already. The ring's
  lines, `uclosed[]`, `uring_at`, `ubefore*`, `udiv`, `udiv_n` and `uplace` are read by no drawing
  code; `udrop` changes the layout, so it is in the carry (2.1). The title menu (2.7) reads
  `user_lock_ok` (the Lock and Unlock rows) and `uring_n` (Undo layout greyed with "Nothing to
  undo") while drawing, so both are in the carry too (2.1), with the menu's `umenu`, `umact` and
  `umenu_r`. Every write of them
  and of the user locks happens on an edge (a press, a release, a key, an app call), never on a
  pure move frame, so a settle skip can't hide a change (speed rule 3: stating it is enough). The
  full scenes join `speed_move_audit` and `speed_settle_audit` (section 4).
- **Scaling (D1).** `uw`/`uh` are DIPs, captured with the layout's own factor (scale x giveway, where
  scale already includes the fit zoom) and applied through `gy__fixu` x `gy__c.scale`, like rule
  sizes. A user size that the layout holds counts in the need (`gy__tneed` via `GY__KNEED`, 2.2)
  and may start the 75 % zoom like a code size; one it does not hold never counts. Below the 75 %
  floor the user sizes give way first (`udrop`, 2.2), so give-way only ever shrinks code sizes for
  code sizes. `udrop` changes only inside `gy__tiles_fit`, as `giveway` does, and is in the carry
  (2.1). Nothing new in px.
- **Keyboard focus.** Both keys are tile keys: they act only when no widget has keyboard focus
  (`gy__c.focus == 0`, today's rule), so Alt+Backspace in an edit box is never taken. Alt+L acts on
  the focused tile (Alt+arrows to reach it). Rebindable through `gy_tile_keys_load`; clash-checked;
  messages name the current binding (`gy__tkey_text`), never a hard-coded key.
- **Theme and contrast.** A code padlock stays as today: the glyph in `text_dim` on the title fill
  (`card`). A user padlock (`GY__ULK && !lock && !layout_lock`) is the same glyph in
  `GY__T.accent_text` on a small `GY__T.accent` pill (radius `GY__S.radius`, the glyph's box plus
  `GY__S.line` each side). Why a pill and not a green glyph: green (104,196,112) and `text_dim`
  (168,172,182) have almost the same lightness (1.05 : 1), so a green glyph would differ from the
  code padlock by hue alone. Measured with the WCAG formula: pill against `card` (48,52,60) 5.8 : 1,
  glyph on the pill 8 : 1 (the theme's own accent_text figure), code glyph on `card` 5.5 : 1; all
  above 3 : 1 for a graphic. Under `--old-theme` (the teal theme kept only to prove look-neutral
  changes) the user padlock never draws: `--old-theme` runs only the existing rows, and no full_*
  test has an old-theme line; for the record, old accent (0,150,150) on old card (50,52,57) is
  3.4 : 1. The high-contrast system theme maps accent to COLOR_HIGHLIGHT and accent_text to
  COLOR_HIGHLIGHTTEXT (guicy.h ~1264), a pair Windows keeps readable. The messages use today's box
  (tip fill, accent border, `text`). No new colours, no red, no teal.
- **Dirty tiles.** Every change is drawn as ordinary instances; a padlock or pill appearing widens
  the title and changes its instances, so the hash per 64x64 tile catches it. Nothing bypasses the
  hash. Test 20 checks it with the user padlock on screen.
- **The title menu (2.7).** Each row runs the same function as its key, through the same gate,
  at the same point in the frame, so every rule above holds for a click as for a key: one undo
  step per change, refused during a drag, refused under the layout lock, no code lock ever
  cleared. A code-lock refusal is visible before the click (the greyed row and "Locked by the
  app"), not only after it. The menu opens only from a right-button release, so a left title drag
  never meets it; a right-click while a drag is held opens nothing. T1's move mode clears
  `pressed[1]` and `released[1]` (t1.md 2.7 and 3.1), so no title menu opens there either. Keyboard: the
  keys are unchanged; after W2 the open menu also takes W2's arrow keys and Enter (w2.md 2.7).
  Theme: today's popup box and disabled text, no new colours, no red, no teal.
- **Idle.** No timer, no per-frame work. The only animation is the existing 2 s message
  (`gy_animate(2000)`), then frames stop. The ring is touched only inside input frames.
- **Hot path.** Nothing added to pixel kernels or to plain frames; `gy__sub_lock` gains one AND/OR per
  tab, only in tiling code; `gy__tlayout` gains, per H/V container, one pass over its children for
  the "any code size" flag and a `gy__fixu` walk per child only when no child has a code size
  (tiling code, layout frames only); the divider loop gains one compare per frame while tiles
  exist.

## 4. Build changes

- `build.cmd`: one more line after gytest: `clang ... -DGUICY_TESTS -DGUICY_TILING_FULL -o
  build\gytest_full.exe tests\gytest.c ...`, and `build\guicy_full.o` beside `build\guicy.o` (for the kB
  number). `build.cmd examples` adds one gcc `-Werror` build of `hello.c` with `-DGUICY_TILING_FULL`.
- `tests/full_tests.inc`, included from gytest.c under `#ifdef GUICY_TILING_FULL`; the TESTS rows
  likewise (gytest_full has every off-screen row of the merged head plus 26 rows, and every
  windowed row plus 1). New golden lines append to `tests/golden/hashes.txt` (the default gytest
  never looks them up). The tile-keys check in `v1_tests.inc` reads with `strstr`, so the longer
  keys line passes.
- The run matrix after the merge (Master Control's change 11), all hidden through tools/low.py:
  gytest default, `--old-theme`, `--speed-off`, `--no-more`, and `gytest_full` with each of the
  same four switches. Grep the whole output for " FAIL" and check the exit code of every run.
- **Speed audits.** In its own commit, full adds its scenes to `speed_move_audit` and
  `speed_settle_audit` (speed.md 6 rule 3): the l1 scene with Main user-locked (the pill padlock),
  the lock message showing, a divider drag held as an open undo step (`udiv_n >= 0`), a
  two-tab stack with one tab pinned, and the title menu open on Side with a greyed row and its
  hint showing (2.7).
- New helpers for the menu: `m_rclick(name)` (right press and release on that tile's tab title,
  no movement, then one frame), `m_pick(label)` (left press and release on the menu row with that
  label, then one more frame so the pick runs, 2.7 "When the pick runs").
- New helpers in `full_tests.inc` (the l1 helpers `a_swap ... a_drag_out` are hard-coded to Side and
  stay usable for the Side actions): `m_swap` (focus Main, Alt+Shift+Right), `m_grow` (focus Main,
  Alt+=), `m_divider` (drag the Main/Log divider 90 px), `m_flip` (focus Main, Alt+F), `m_close`
  (focus Main, Alt+W), `m_stack` (Main's title dropped on the middle of Log), `m_stack_into` (Log's
  title dropped on the middle of Main), `m_drag_out` (Main's title dropped on Log's lower edge, a
  swap); `m_tabclick` (press and release on a tab title, no movement); `m_lost_drag` (press on Main's
  title, move onto Log, then `gy__c.down[0] = 0` with no release message, a frame: the lost-button
  end); `m_lost_div` (press on the Main/Log divider, move 60 px, then the same lost-button end);
  `m_divclick` (press and release in the middle of the Main/Log divider, the `a_divider` spot
  `x = a.x + a.w + split/2`, no movement; with G2 that is divider 0 of the Main/Log container);
  `m_dblclick` (two `m_divclick`s inside the double-click time on the test clock, as the existing divider double-click test drives it, with a save after
  each press's release; test 14d holds the second press one extra frame, with no movement, before
  its release).
  `full_open(lock)` = `l1_open(lock)` then `gy_allow_user_lock(1)` and one `l1_scene` frame
  (`l1_open` calls `gy_shutdown`, which clears the allow flag with the context). It honours
  `l1_tall` (900 x 800 instead of 900 x 500) through `l1_open`, as `t_l1_flags` uses it for the
  flip. `full_line(s)` = `gy_tiles_load(s)` plus one `l1_scene` frame, for the gy2 lines that
  tests 22 and 23 load.

## 5. Tests (all off screen unless named `w_`; each draws with the 3 kernels and they agree)

Scene: the l1 scene (`l1_open`): Side (code rule, left, 200 DIPs), Main, Log; 900 x 500. On G2's
tree that is two nested two-child H containers (G2 never folds or merges containers, g2.md 2.3
`gy__tn_norm`). Every test first asserts the tree it expects
(`gy2:v1:H0.<r>([Side],H0.<r>([Main],[Log]))`: Log beside Main), so the Main/Log divider is
divider 0 of an H container with two children. Tests 22 and 23 load their own gy2 lines for rows
of three or four and for hiders. All new saves use `char[GY_TILES_LINE]`. Every test also asserts
`gy__tn_check() == 0` after each step (G2's tree checks, with check 11 counting user locks).

1. **Default build unchanged** (not a test, a gate step, 2.6): `gytest.exe` passes every row of
   the merged head (speed and G2 in) with its goldens, under the default, `--old-theme`,
   `--speed-off` and `--no-more`; `guicy.o` byte-equal to the merged head's, or the 2.6 fallback.
2. **`full_neutral`**: run inside gytest_full, every existing test row passes against the existing
   golden lines and `--old-theme` hashes (the FULL build with nothing turned on looks the same),
   also under `--speed-off` and `--no-more`. Plus: `gy_tiles_save` of the l1 scene equals the
   default build's gy2 string (a literal in the test).
3. **`full_allow_off`**: `gy_allow_user_lock(0)`, Alt+L on Main: `gy_key_pressed('L')` with Alt
   is 1 for the app, `gy_tile_locks("Main", &u)` gives u == 0, line byte-equal.
   `gy_tile_user_lock("Main", 1)` returns 0, `lock_msg` empty. `gy_tile_user_lock("Nope", 1)` with
   allow on returns 0, `lock_msg` empty.
4. **`full_user_lock`**: one case per action, each like `l1_case`: `full_open(GY_LOCK_MOVE)`, focus
   Main, Alt+L (u == `GY_LOCK_USER`, SIZE taken on H, in the Main/Log container), save a, the action,
   save b: a == b and `lock_msg` == "Locked: Main" (for `m_stack_into` "Locked: Main" as the drop
   target). Then a fresh `full_open(GY_LOCK_MOVE)`, Alt+L twice (u == 0, "Unlocked: Main"), save a,
   the same action, save b: a != b. Actions: `m_swap, m_grow, m_divider, m_flip, m_close, m_stack,
   m_stack_into, m_drag_out`. The `m_flip` case (both halves) runs with `l1_tall = 1` (900 x 800),
   exactly as `t_l1_flags` runs `a_flip`: flipped to a V split, Main and Log share 500 px of height
   minus the title bars, and `gy__tiles_short` can refuse the flip there for a reason that is not a
   lock, so the unlocked half's `a != b` could fail as a refused flip; at 800 px the unlocked flip
   always fits. The unlocked half also asserts `lock_msg` does not start with "Locked". `l1_tall`
   goes back to 0 after the case. The divider refused is the Main/Log one, which
   `gy__may_div(p, 0)` refuses because `GY__FIXA(Main, H) > 0` (Main is child 0 of p). Golden `full_user_padlock`: the frame with Main user-locked (the
   accent pill padlock) beside Side code-locked (the dim padlock).
5. **`full_code_final`**: Side with code `GY_LOCK_MOVE | GY_LOCK_CLOSE`. Alt+L on Side: u ==
   `GY_LOCK_SIZE | GY_LOCK_FLOAT | GY_LOCK_TABS` (only the free bits), code lock still
   `MOVE | CLOSE`. Alt+L again: u == 0, code lock unchanged, Alt+W still refused. A Side with
   `GY_LOCK_ALL`: Alt+L refused ("Locked: Side"). A layout where only code locks exist saves with no
   `;u=` (strstr == NULL).
   Size cases, each from `full_open(0)` with the tree asserted as H(Main, Log) inside the root
   container:
   a. Same tile: user-lock Main, then the app calls `gy_tile_rule("Main", {.lock = GY_LOCK_SIZE, .w =
      300})`: `gy_tile_locks("Main", &u)` gives SIZE in the code lock and u without SIZE; Main's
      width is round(300 x scale), not the captured one; the save tail's flags hold no SIZE.
   b. Code size on the sibling, user tile on side a: user-lock Main (side a), then
      `gy_tile_rule("Log", {.lock = GY_LOCK_SIZE, .w = 300})`: Log's width is round(300 x scale),
      Main takes the rest (Main.w + split + Log.w == the container's width); Main keeps its user bits and
      its `uw` (in the tail). The app then drops Log's lock (`gy_tile_rule("Log", {0})`): Main's width
      is its captured `uw` again.
   c. Code size on side a, user tile on side b: user-lock Log (side b; it captures H), then
      `gy_tile_rule("Main", {.lock = GY_LOCK_SIZE, .w = 300})`: Main is round(300 x scale) wide, Log
      takes the rest.
   d. In all three the Main/Log divider is refused (`gy__may_div`), and through a 5-step resize
      sweep (900..1600 px) the code-sized tile keeps its width every step.
   e. User sizes never make code sizes give way (2.2 "The px need" and "User sizes give way
      first"). From `full_open(GY_LOCK_SIZE)` (Side code-sized at 200), at scale 1. **A losing user
      size:** case b's state (Main user-locked with `uw`, then Log given code SIZE 300). Read `uw`,
      `MIN_W = GY__TILE_MIN_W`, `s = GY__S.split`, `pad = GY__S.pad`; assert `uw > MIN_W + 40` (the
      case needs it). Resize to `W = 200 + s + MIN_W + s + 300 + pad + 20` plus whatever the tile
      area takes off the window (read once from `gy__tile_area()` at 900 px), so the code sizes
      plus `MIN_W` fit at 100 % and `200 + uw + 300` does not. Frames until idle. Assert `fitz ==
      1`, `giveway == 1`, `udrop == 0`, Log.w == round(300 x scale), Side.w == 200, Main.w ==
      the inner container's width - s - Log.w and >= MIN_W, `lmin_w <= W`, and Main still holds
      its user bits and `uw` (the tail is unchanged). Under revision 10's rule (`GY__FIXA` in the
      need) this window started the zoom; this assert is the one that catches it. **A held user
      size that is too big:** fresh `full_open(GY_LOCK_SIZE)`, lock Main (it holds H in the
      Main/Log container, no code size there), then set Main's `uw` through the test's internal
      access so that `200 + uw + MIN_W` fits at 85 % of a window W1 but not at 100 %, and a window
      W2 where it does not fit even at 75 % but `200 + MIN_W + MIN_W` fits at 100 %. At W1: `fitz`
      == 0.85 (+-0.05, G2's step), `giveway == 1`, `udrop == 0`, Main.w == round(uw x scale).
      At W2: `udrop == 1`, `fitz == 1`, `giveway == 1`, Side.w == 200, Main's width comes from its
      share (not `uw`), the gold note is on, Main keeps its user bits, and the save equals the one
      at W1. Back to W1: `udrop == 0` and Main.w == round(uw x scale) again. `gy__tn_check() == 0`
      at each step.
6. **`full_layout_lock`**: `gy_layout_lock(1)`: Alt+L, `gy_tile_user_lock`, Alt+Shift+Backspace,
   Alt+Backspace and `gy_layout_undo` all refused, line byte-equal, user locks unchanged,
   `gy_layout_undo_count` unchanged (made 3 before). The reset key is sent with Main user-locked
   and asserts `lock_msg` == "Locked: the layout", Main's user bits still `GY_LOCK_USER` and the
   line (with its tail) byte-equal: this refusal is new in the FULL build (2.5), so this test is
   the one that covers it. No default-build test changes (form a keeps today's reset there).
7. **`full_size_dips`**: `full_open(GY_LOCK_SIZE)` (Side code-sized, so the fit zoom can engage as
   in L1), lock Main at scale 1.0, read its width W and `gy__c.lmin_w` (the window width the locks
   need at 100 %). Assert `lmin_w < 900`. Resize sweep from `max(700, lmin_w + 20)` to 1600 px in 10
   steps: `fitz == 1` and Main.w == W every step. `gy_scale_set(1.25)`: Main.w == round(W x 1.25)
   +-0; the saved `uw` is the same DIP text before and after. Fit zoom: unlock, shrink the window
   below `lmin_w` until GUICy's 75 % zoom is on (assert `fitz < 1`), lock Main there, read `uw`;
   read Main's px width P at the zoomed frame and assert `uw == P / (scale * giveway)` there, to the
   `%.3f` text. Grow the window back until the zoom is off (`fitz == 1`): Main.w ==
   `(int)(uw * scale + 0.5f)` (the rounding gy__tlayout uses, today's guicy.h 2795-2796, which G2
   keeps verbatim for two children, g2.md 2.7), and Main.w holds
   through a second sweep. (Do not compare `uw` with Main.w / scale at 100 %: that is rounded.)
8. **`full_size_conflict`**: `full_open(0)`, H(Main, Log): lock Main, then Log: Log's `uw` == 0 (the
   container already has a locked size), Log still MOVE-locked. Sweep as in 7 (from `max(700, lmin_w +
   20)`): Main.w constant, Log takes the rest, no gap (Main.w + split + Log.w == the container's width
   every step).
9. **`full_line_roundtrip`**: lock Main; save gives exactly
   `gy2:v1:<the l1 tree>;u=1f,<uw>,0.000,Main` (built with sprintf of the read `uw`); keep the leaf
   rects.
   Restart, in the documented order: `gy_shutdown()`; `gy_allow_user_lock(1)` as the very first
   GUICy call (it makes the context itself); then `open_at(900, 500)`, `gy_scale_set(1)`, the same
   Side rule, `gy_tiles_load(line)`, three `l1_scene` frames. Assert `user_lock_ok == 1` after
   `open_at` (the flag survived the setup), Main's user bits == `GY_LOCK_USER`, every leaf rect
   equal, save byte-equal. Wrong order: `gy_shutdown()`, `open_at`, the rule, `gy_tiles_load(line)`
   with allow still off, then `gy_allow_user_lock(1)`: `gy_tile_locks("Main", &u)` gives u == 0 and
   the save has no `;u=` (the documented loss). **Two pins in nested containers** (2.3 capture
   scope, 2.4 step 8): fresh `full_open(0)`, tree asserted as H(Side, H(Main, Log)). Alt+L on Side
   (it captures H in the root container: `GY__FIXA` of the Main/Log container on H is 0), then
   Alt+L on Main (it captures H in the Main/Log container). Assert both have SIZE with `uw > 0`;
   read Side.w and Main.w; save S1 (its tail holds both entries). `gy_tiles_load(S1)`, three
   `l1_scene` frames: return 1, both still have SIZE and the same `uw` text, Side.w and Main.w
   unchanged, save S2 == S1 byte for byte. Once more through an undo: focus Log (unlocked), Alt+W
   (allowed, and it changes the line; a grow on Log would move divider 0 of the Main/Log
   container, which `gy__may_div` refuses beside pinned Main, and the load just before cleared the
   ring). Assert count == 1, then Alt+Backspace: count == 0, Log is back in the tree, the save ==
   S1, both widths unchanged. **A closed pinned tile** (2.4 "A tile out of the tree holds no
   pin"): fresh `full_open(0)`, Alt+L on Main, then `gy_tile_close("Main")` by the app:
   `gy_tile_locks("Main", &u)` gives u == 0 and the save has no `;u=`. Save Sa,
   `gy_tiles_load(Sa)`, save Sb: Sa == Sb byte for byte. **Worst-case buffer** (this is also the full-build
   case of g2_load_bounds, g2.md 4.3, which full adds because G2 lands first): a fresh context with
   no tiles at 4000 x 2400, with `gy_allow_user_lock(1)` called right after `gy_shutdown` and before
   the first load (gy_shutdown clears the allow flag, and 2.4 step 6 reads the `;u=` tail only when
   `user_lock_ok` is set), loads G2's H chain `gy2:v1:H0.500([n0],H0.500([n1],...))` with 64 names,
   each 63 control bytes written escaped as `\xHH` (63 H containers, no hider, 16,830 bytes). Assert
   return 1, 64 single-tab leaves, and the save without tail byte-equal to the loaded line (length
   T == 16,830). Then set every tile's `ulock = GY_LOCK_USER`, `uw = uh = 16384` through the test's
   internal access (no capture, so no competitor rule; the save writes what is stored). Save into
   `char[GY_TILES_LINE]`: return 1, length == T + 17,666 == 34,496 exactly (the tail of 2.1),
   length < `GY_TILES_LINE`. Reload that line: return 1, `gy__tn_check() == 0`, and the save is
   byte-equal to the loaded line (2.4 step 8 drops nothing for a tile in the tree; the layout
   holds only one size per container, but every tile keeps its stored bits). A 36,865-byte line is refused (G2's `GY__LINE_MAX`), with the layout as it
   was. The test logs T and the total for BENCH.md.
10. **`full_hostile_tail`**: 16 hand-made tails on a good gy2 tree: flags `ff` and `-1`, an
    unknown name, an entry on code-locked Side asking for `0`, `uw` of `1e30`, `-5`, `nan`, `abc`,
    200 entries, a tail without commas, `;u=` alone, a name of 64 bytes after unescaping, a name
    with a bad escape (`\q`), a name with a raw control byte, an escaped name that matches a tile
    (`A\|B` for the tile "A|B", which gets its bits), and two locked sizes in one container. Each
    loads with return 1, no crash, user bits always `& GY_LOCK_USER & ~code`, out-of-range axes 0,
    bad names skipped with the entries after them still read, Side on its l1 invariant (x, 200
    DIPs, one tab). The two-sizes line (Main and Log, both with H, in the Main/Log container)
    keeps both entries: both tiles hold SIZE and their `uw`, the layout holds only Main's (G2's
    "first side wins", Log takes the rest), and save, load, save is byte-equal. After every load `gy__c.ntl` equals
    its value before the load (the 200-entry tail has 200 new names and creates no tile slot;
    names are looked up, never added, 2.4; at most 64 entries are read).
    The tree's end: `gy2:v1:[Main];x=1` and `gy2:v1:[Main] ;u=1f,0,0,Main` are refused (G2's junk
    rule; only `;u=` right after the tree is a tail), with the layout as it was.
    Empty loads: `gy_tiles_load("")` and `gy_tiles_load(NULL)` with Main user-locked and 2 undo
    steps made: both return 0, Main's user bits unchanged, the save byte-equal, count still 2. A
    broken line (`"H0.5([Main"`, and `gy2:v1:[]`): returns 0, and with G2 the layout, focus, zoom,
    Main's user bits and the count (2) are all as before (G2 never half-applies a line, 2.3).
    Same line, different past: load line X after a state with Main user-locked, and after a state
    with no user locks: the two trees (save without tail) are byte-equal.
11. **`full_allow_off_load`**: with allow off, load the line from 9: u == 0, save has no tail. Allow
    on, load again: u restored.
12. **`full_undo_steps`**: `l1_tall = 1`, `full_open(0)` (Side has its rule but no code lock, so the
    loader re-places nothing; the window stays 900 x 800, so the flip in step 3 fits for the reason
    given in test 4; `l1_tall = 0` again at the end). From the code layout, seven actions, in this order:
    1 swap (`m_swap`), 2 grow (`m_grow`), 3 flip (`m_flip`), 4 Alt+W on Log (focus Log, Alt+W), which
    leaves H([Side],[Main]); 5 a divider drag on the one divider left, Side/Main (`a_divider`);
    6 a tab-stack drop, Main's title on the middle of Side (`a_stack`), which leaves one leaf
    [Side|Main]; 7 Alt+Shift+Backspace (which reopens Log). Save after each (L0..L7) and read the
    user-closed mask (C0..C7; C4, C5 and C6 hold Log's bit, the others don't). Each action asserts
    its line differs from the one before. Count == 7. Seven Alt+Backspace: after k presses the line
    == L(7-k) byte for byte and the mask == C(7-k); after the first press Log is not in the tree and
    stays out through three `l1_scene` frames. An eighth press: line == L0, "Nothing to undo",
    count 0. Variant with locks (fresh `full_open(0)`): lock Main, then the reset key; the reset
    clears it (u == 0, no tail, message "Code layout (Alt+Backspace to undo)"); one undo brings it
    back (u == `GY_LOCK_USER`, the tail equal). The same after rebinding undo to Ctrl+Z through
    `gy_tile_keys_load("undo=Ctrl+Z;")`: the message says "Ctrl+Z".
13. **`full_undo_ring16`**: 20 grow/shrink actions that each change the line (L0..L20): count 16;
    16 undos end on L4; the 17th changes nothing.
14. **`full_undo_quiet`** (`full_open(0)`), four parts:
    a. Nothing is a step: refused actions, Alt+arrow focus moves, Alt+Z twice, Alt+T, `m_lost_drag`,
       `gy_tile_open`/`gy_tile_close` by the app: count stays 0, and `ubefore_ok == 0` after each.
       Among the refused actions: Alt+W on Log after `gy_tile_rule("Log", (gy_rule){ .lock =
       GY_LOCK_CLOSE })` (a code CLOSE lock; an app call, not a step): "Locked: Log", Log still in
       the tree, count 0, `ubefore_ok == 0` (the close refusal's `gy__ucancel`, 2.5).
       Last-tile close: fresh `full_open(0)`, then Alt+W on the focused tile until the tree is empty
       (three closes, a save before each): count == 3, so the close that emptied the tree and
       returned from the key loop was pushed. Right before the undo, `troot == -1` and `tfocus ==
       -1`. Then `gy_layout_undo()` outside a frame (the key loop does not run on an empty tree): it
       returns 1, no crash, the line == the one saved before the last close, and `tfocus == troot`
       (that line holds one leaf, so the focus is the restored leaf, `gy__first_leaf`).
       A divider press without movement (`m_divclick`) is a step exactly when it changed the saved
       line (2.5). It starts from its own fresh `full_open(0)` (the last-tile close above leaves
       count 2 and no Main/Log divider), with the tree asserted as H(Main, Log) inside the root
       container, as in test 5, and count == 0. From that fresh start: save Lx before, Ly after, assert
       `count == (strcmp(Lx, Ly) != 0)`,
       `ubefore_ok == 0` and `udiv_n == -1`; the test logs which way it went (for the l1 scene at
       900 px it is expected to nudge, since the root and Main/Log ratios are not 0.5 with an even
       avail, but the assert does not depend on it).
    b. Tab click: make a two-tab stack (`m_stack`), then `gy_tiles_load` of the line just saved (an
       app load clears the ring: count 0); `m_tabclick` on the inactive tab: the active tab changes,
       count stays 0.
    c. Drags and keys: fresh `full_open(0)`. Save La; `m_lost_div` (it moved the divider): count 1,
       `gy__c.active == 0`, `udiv_n == -1`. Save Lb; press on Main's title, move onto Log's lower
       edge, Alt+= mid-drag: refused, "Let go of the drag first", count still 1; release: the swap
       applies, count 2. Save Lc; press on the Main/Log divider, move 60 px, Alt+= and Alt+L
       mid-drag: both refused, Main has no user lock; release: count 3. Save Ld; one Alt+= on Main:
       count 4. Four undos give Ld, Lc, Lb, La in that order, byte for byte (each the line from just
       before its own action, never a mid-drag line). `gy_layout_undo()` called after `m_lost_div`
       and before anything else is not refused (the lost-button end closed the drag).
    d. Double-click: fresh `full_open(0)`, `m_divider` on the Main/Log divider (90 px: count 1, the
       ratio is not 0.5). Save L0, then `m_dblclick`: save L1 after the first press's release and L2
       after the second. Assert: the Main/Log ratio text in L2 is `0.500`; `count == 1 + (L0 != L1)
       + (L1 != L2)`; and the double-click itself (the second press) is exactly one step: the count
       after it minus the count before it == 1. That is deterministic: after `m_divider` the ratio
       is about 90 px off the middle, a first press moves it by at most `split/2` px, so L1 is never
       at 0.500 and L1 != L2 always; one push, not two, proves the drag-begin line and the
       double-click branch never both push. The second press's frame sends no key (keys run
       before the divider loop, so a key there would be applied as its own step, 2.3). On the next
       frame, with the button still down and no movement, Alt+= is sent: refused ("Let go of the
       drag first", count unchanged, `udiv_n` == that container and `udiv` == its divider 0 id
       `0x7D1Du + n`, so `gy__udrag()` is true). After the release `udiv_n == -1`, `ubefore_ok == 0`, and one undo gives L1 byte for byte.
15. **`full_undo_gate`**: put a hostile line into the ring through the test's internal access
    (`gy__upush("H0.900([Main],[Side])", 0)`, an old-format line, Side code-locked): undo leaves
    Side back on its rule place (l1 invariant). **A step that can't be read:** two steps made, then
    `gy__upush("gy2:v1:[]", 0)` (a line G2 refuses): Alt+Backspace returns nothing done, the message
    is "Undo lost: the saved layout could not be read", the line is byte-equal to before, and the
    count is 0. The same after two real steps and `gy_tiles_version(2)` (the ring holds `gy2:v1:`
    lines): `gy_layout_undo()` returns 0, the layout is unchanged, the count is 0. Closed-set part 1: save L, the app calls `gy_tile_close("Log")`, push L
    (which holds Log) through internal access, undo: Log is not in the tree, `hidden == 1`, and it
    stays out through three `l1_scene` frames. Part 2: a tile the app opened after the snapshot is
    back after one `l1_scene` frame. Empty tree: save L, the app calls `gy_tile_close` on Side, Main
    and Log and `gy_tile_open("Tool")`, push L through internal access, then Alt+Backspace (the key,
    so the key-loop guard runs) on a frame drawn with `l1_scene` plus a `gy_tile("Tool")` panel: no
    crash, and after that frame Tool is the only tile in the tree. The same setup once more, undone
    by `gy_layout_undo()` outside a frame: it returns 1, right after it `troot == -1` and `tfocus ==
    -1` (an empty tree, no crash), and after one frame of that scene Tool is the only tile in the
    tree. Undo while a drag is held (press on Main's title, move,
    Alt+Backspace before the release): refused with "Let go of the drag first", count unchanged; the
    drop then applies and is one step.
16. **`full_undo_lock`**: Alt+L is one step: undo removes the user lock (u == 0) and nothing else;
    the line == the one before Alt+L. Undo over a code-locked tile never changes its code bits.
17. **`full_undo_load_clears`**: 3 steps, then `gy_tiles_load(good line)`: count 0.
18. **`full_app_place`**: `full_open(0)`, lock Main. The app opens "Tool" (no rule): Tool is not in
    Main's leaf, Main's leaf has one tab, Main's rect is unchanged. The app opens "Notes" with
    `tab_of = "Main"`: Notes does not join Main's leaf (TABS in the user set, seen by G2's `tab_of`
    check through `gy__sub_lock`; it opens by the fallback, in another leaf or wrapping the root),
    Main's leaf still has one tab and Main's rect is unchanged. Unlock Main, close and reopen
    Notes: now it stacks with Main (the rule is honoured again). Code TABS control: fresh
    `full_open(0)`, `gy_tile_rule("Main", {.lock = GY_LOCK_TABS})`, no user lock, the app opens
    Notes with `tab_of = "Main"`: Notes does not join Main's leaf (G2's own code-TABS check, in
    every build).
    A code-locked tile ignores the pin (2.2 "A code-locked tile is placed as if no user lock
    existed", 2.4 step 7): fresh `full_open(0)`, the app adds a rule "Pin" with `tab_of = "Main"`
    and code `GY_LOCK_MOVE` (so the loader re-places it), user-locks Main, then opens Pin: Pin
    joins Main's leaf (two tabs, Main's rect unchanged, Main still holds `GY_LOCK_USER`),
    `gy__tn_check() == 0`. Save L (Main pinned, with its tail). Through the loader:
    `gy_tiles_load(L)`: Pin is in Main's leaf, Main still pinned, the save == L. The line with the
    tail cut off (`;u=` and after removed), loaded: Pin is in Main's leaf too, and the save equals
    L with its tail cut off: the tree part of both saves is byte-equal, so the tail did not change
    where the code-locked tile went. Through an undo: load L again (count == 0), focus Log
    (unlocked), Alt+W (allowed, and it changes the line; a grow on Log would be refused beside
    pinned Main, so no step would be made). Assert count == 1, then Alt+Backspace, which loads
    the ring's copy of L through `gy__tiles_apply` and so runs the lock block with `GY__PLOCK`:
    count == 0, Pin is in Main's leaf and the save == L.
    These asserts pass only when insert reads its targets through
    `GY__PLOCK` (2.2); a build that reads `GY__TLK` there fails the "joins Main's leaf" asserts.
    The 'Tool' and unlocked 'Notes' cases above are unchanged: the pin holds against unlocked app
    tiles.
19. **`full_fuzz`**: the l1 fuzz (10,000 events, same seed scheme, which already sends the reset key
    at `r < 86`) plus Alt+L, Alt+Backspace, keys sent mid-drag, and loads of lines with `;u=` tails.
    It also loads gy2 lines with a row of three and with a TABBED container around Log (Side and
    Main outside it). After each event: Side on its scaled l1 invariant; count <= 16; `udiv_n ==
    -1` whenever `down[0] == 0`; `gy__tn_check() == 0`; no user-locked tile under a hider. **Zoom and give-way (option b).** A user SIZE lock can raise the need above a
    fuzz resize (700..1299 x 400..699). Alt+L can capture Main at 600-980 px. `gy__tneed`
    (guicy.h:2766, through `GY__KNEED` where the layout holds it, 2.2) sums it with Side's 200, Log's minimum, the splits and the pad,
    `gy__tiles_fit` (2774-2786) sets `fit_want < 1` and `gy_begin` (3464) applies it. Side is then
    drawn at round(200 x 0.75..0.95) px, or less under give-way (a user size never causes
    give-way: below the 75 % floor it drops out first, `udrop`, 2.2). A load with a `;u=` tail or an app
    open can do the same without a resize, so clamping the resizes would not be enough. So the fuzz
    does not keep the window above `lmin_w`; it checks the scaled form instead. Let
    `k = gy__c.scale * (gy__c.giveway > 0 ? gy__c.giveway : 1)`, read after the event's frames (the
    factor `gy__tlayout` uses, guicy.h:2791; `scale` already holds `fitz`). Side, when not alone:
    `s.w == (int)(200 * k + 0.5f)`, `s.x == sx0`, one tab. `t_l1_fuzz` itself is not changed: it
    runs in the default build and in `full_neutral`, where no user lock is ever taken and the need
    stays under 700 px, so `k == 1` there.
    For each tile user-locked both before and after an event: its leaf holds the same tabs in the
    same order, and on each taken axis its DIP size (px / k) is equal, unless the event was one of:
    an event before or after which `fitz < 1` or `giveway < 1`, or across which `fitz` or `giveway`
    changed (an unlocked flip or close changes the need, then q, then give-way, so the px size moves
    with no user move; and a px size divided by a zoomed k carries rounding), an undo,
    a load, an unlock, a reset (key or app), a resize (`gy_offscreen`), an app open (an event after
    which a tile is in the tree that was not before it; the l1 fuzz makes no app `gy_tile_open`
    calls, so these are the tiles `gy__tile_ensure` puts back after an undo, load or reset), a
    leaf-out event (an event after which a tile that was in the tree is not: a close, or a title drop
    that stacked a leaf away), or a code size now competes in that container (`gy__fix` of another
    child > 0; the code size then holds, which the invariant checks instead, as round(size x k)
    px). After
    a leaf-out event, or a zoom or give-way event as above, the check is instead: the pinned tile is
    still in the tree with the same user bits. Why: a close or
    stack-away of an unlocked sibling is legal, and `gy__tile_remove` (guicy.h ~2936) puts the
    sibling in the parent's place (G2's `gy__tn_norm` replaces a one-child container by its child),
    so H(Side,H(Main,Log)) with Main pinned becomes H(Side,Main) and
    Main's size and place change; and the close check reads only the closed tile's own bits
    (guicy.h:3071), so an unlocked tab may leave a pinned stack. The tree path and the rect origin
    are not checked at all: a leaf-out changes the path, and a divider in a higher container of the
    same direction can move the pinned leaf without changing its size (`gy__fix` and `gy__fixu`
    return 0 for an H/V container on its own axis, g2.md 2.7), which the gate allows for code sizes
    too.
    Over the run: at least one user lock taken, one undo applied, one reset that cleared a
    user lock, one key refused mid-drag, one unlocked tile moved and one resized. The test LOGs how
    many events ended with `fitz < 1` or `giveway < 1` (a count only, no minimum).
20. **`full_dirty_exact`**: Main user-locked (the accent pill padlock on screen), after Alt+L,
    Alt+Backspace and a refused key, each: keep the dirty-tile frame's pixels, build the same state
    in a fresh context (`gy_offscreen`, allow on, `gy_tiles_load` of the saved line with its tail,
    the same focus, `lock_msg` and `lock_t` copied) and draw it whole, `memcmp` equal (the
    `t_a1_shapes_dirty` pattern, a1_tests.inc).
21. **`w_full_idle`** (windowed, gytest's own desktop, `gytest_full --windowed` only). Scene: the
    l1 scene (`l1_scene`: Side with its left rule at 200 DIPs and no code lock, Main, Log) in a real
    900 x 500 window made the way `t_w_app_msgs` makes one (a1_tests.inc: the test's own window
    class and proc, `gy_attach`, scale 1, `wm_pump`), so the test's proc sees every message GUICy
    does not take; it counts `WM_ENTERMENULOOP` and `WM_SYSCOMMAND` with `SC_KEYMENU`. After the
    window exists and its first frames are drawn: `gy_allow_user_lock(1)`, `gy_tile_focus("Main")`, frames
    until idle. Keys are posted as a real keyboard sends them with Alt held, all to `gy__c.hwnd`:
    `WM_SYSKEYDOWN VK_MENU`, `WM_SYSKEYDOWN 'L'`, `WM_SYSKEYUP 'L'`, `WM_SYSKEYUP VK_MENU` (lParam
    bit 29, the context code, set on each); the test pumps messages and frames until idle. Alt
    reaches the tile keys because `gy_input_key(VK_MENU, 1)` sets `keys_down[GY_KEY_ALT]` (0x12,
    guicy.h ~1056). No menu loop can start: `gy__handle` returns 1 for `WM_SYSKEYDOWN` (all but
    Alt+F4), `WM_SYSKEYUP` and `WM_SYSCHAR` (guicy.h ~4090-4094), and a proc that gets 1 from it
    returns without `DefWindowProc` (GUICy's own proc at ~4169 does; the test's proc follows the
    same pattern, as `t_w_app_msgs`'s does), and the system menu loop (`SC_KEYMENU`) is only ever started by
    `DefWindowProc`. The test asserts it too: both counts in its proc stay 0. Asserts after Alt+L: `gy_tile_locks("Main",
    &u)` gives u == `GY_LOCK_USER`, count == 1. Then the same four messages with `VK_BACK` in place of
    'L': count == 0, u == 0. Then wait out the 2 s message, then 60 s: 0 frames and 0 presents. Read through `gy_get_stats()`:
    `frames` (every `gy_end`), `frames_drawn`, and speed's `presents` (speed.md 2.1, the one
    present counter every group uses since speed). Today `gy__present` has one call site,
    guicy.h:3934, `if (gy__c.dirty_tiles) { gy__c.frames_drawn++; if (gy__c.hwnd) gy__present();
    }`, and speed counts each present in `presents`. All three deltas over the 60 s must be 0. No
    new field.
22. **`full_nary`** (G2's rows). `full_open(0)`, then `full_line` of
    `gy2:v1:H0.250,0.250,0.250([Side],[Main],[Log],[Tool])` (one H container, four children; Side
    keeps its rule and no code lock, so the loader re-places nothing). Lock Main: SIZE taken on H
    (no other child holds a size). Lock Log: Log's `uw` == 0 (Main holds a size in that
    container), Log still MOVE-locked. Dividers 0 and 1 (both touch Main) are refused by
    `gy__may_div` with "Locked: Main"; divider 2 (Log/Tool, id `gy__id3(GY__K_DIV, n, 2)`) moves:
    a +60 px drag moves it by 60 px within 1 px, Main.w is unchanged, and it is one undo step
    (`udiv` held that hashed id; after the release `udiv_n == -1`, `ubefore_ok == 0`; one undo gives
    the line before the drag byte for byte). `m_lost_div` on divider 2: count + 1, `gy__c.active ==
    0`, `udiv_n == -1`. A code size on another child: `gy_tile_rule("Tool", {.lock = GY_LOCK_SIZE,
    .w = 150})`: Tool is round(150 x scale) px, Main's user size is not held (Main's width comes
    from its share) but kept in `uw` and in the tail; the app drops Tool's lock: Main.w is
    round(`uw` x scale) again. Through a 5-step resize sweep (900..1600 px) each held size keeps its
    px and the four widths plus three splits fill the container. Then Alt+W on Tool (unlocked
    now): the row has three children, Main keeps its width, and the step undoes to the four-child
    line byte for byte.
    Golden `full_nary_pinned`: the four-child row with Main pinned.
23. **`full_hiders`** (G2's tabbed and stacked containers). `full_open(0)`, `full_line` of
    `gy2:v1:H0.300([Side],T0.500([Main],[Log]))`. Alt+L on Main (shown in the TABBED container):
    refused, "Can't pin a tile inside tabs: Main", u == 0, line byte-equal, count 0.
    `gy_tile_user_lock("Main", 1)` returns 0. The same with `S` (STACKED). A tail entry for Main on
    that line (`...;u=1f,0.000,0.000,Main`): loads with return 1, Main has no user bits. Arrange:
    `full_line` of the l1 tree, lock Main, then `gy_tile_arrange("Main", GY_ARR_TABBED)`: returns 0
    (G2's hider rule through `GY__TLK`), the line byte-equal. Shared stack: make [Main|Log] (an
    `m_stack`), lock Main (the active tab): u == `GY_LOCK_USER`, `gy__tn_check() == 0` (check 12
    reads code TABS only, 2.2); Side's title dropped on the stack's middle is refused ("Locked:
    Main"); save, load the line again: return 1, Main still pinned, save byte-equal. Undo over a
    hider: from the l1 tree, the app calls `gy_tile_arrange("Main", GY_ARR_TABBED)` (an app call,
    no step), the user grows Side (one step), undo: the line is the tabbed one byte for byte (G2's
    `T...*k` restores the shown child).
24. **`full_menu_rows`** (2.7: which rows, greyed or live, and the hints). Each case starts from
    `full_open(0)` unless named. Rows are read back as the popup's text instances (label and
    colour): a greyed row's text is `text_off`, a live one's `text`.
    a. `m_rclick("Main")`: `popup_id` is the menu's owner, `popup_kind == 2`, `umenu == Main + 1`,
       the box at the pointer. Rows: Lock, Close, Undo layout; Undo layout greyed (count 0). The
       pointer on it, the test clock moved 600 ms: one tip with "Nothing to undo".
    b. **Code lock leaves nothing free:** `gy_tile_rule("Side", .lock = GY_LOCK_USER)`,
       `m_rclick("Side")`: Lock and Close greyed, each tip "Locked by the app"; no Unlock row.
       A click on the greyed Lock: the menu stays open, `umact == 0`, the line byte-equal, count
       unchanged, `gy_tile_locks("Side", &u)` gives the same code lock and u == 0.
    c. **Some bits free:** Side with code `GY_LOCK_MOVE` only: Lock is live. Code CLOSE on Log:
       Log's Close greyed, "Locked by the app".
    d. **The user's own lock:** lock Main by Alt+L, `m_rclick("Main")`: rows Unlock, Close, Undo
       layout; Close greyed with "Locked by you"; no Lock row.
    e. **Never an offer to unlock a code lock:** Main locked by Alt+L, then the app adds code
       `GY_LOCK_USER` to Main (stored bits now hidden, `GY__ULK == 0`, the code padlock on the
       title): the row is Unlock, **greyed**, tip "Locked by the app"; no Lock row. A click on
       it: the menu stays open, `umact == 0`, the stored `ulock` unchanged, count unchanged.
       Then Alt+L on Main: u == 0, the code lock the same as before, no step pushed (2.3 "off"
       on hidden bits); the menu now shows Lock, greyed with "Locked by the app".
       **Some bits hidden:** Main locked by Alt+L, then code `GY_LOCK_MOVE` only: Unlock is live
       (`GY__ULK != 0`). Pick it: u == 0, the code lock still `GY_LOCK_MOVE`.
       **A stale Unlock:** pick a live Unlock on Main, then before the next frame the app adds
       code `GY_LOCK_USER`: refused with "Locked: Main", the stored `ulock` unchanged.
    f. `gy_layout_lock(1)`: every row greyed, each tip "Locked by the app".
    g. `gy_allow_user_lock(0)`: rows Close and Undo layout only.
    h. Under a hider (`full_line` of `gy2:v1:H0.300([Side],T0.500([Main],[Log]))`), on Main's
       own title: Lock greyed, "Can't pin a tile inside tabs".
    i. **Opening and closing:** a right-click while a title drag is held (`m_stack` stopped
       before its release): no menu (`umenu == 0`, `popup_id == 0`). Esc closes it. A left click
       outside closes it. A right-click on Log's title while Main's menu is open: Log's menu
       (one popup slot). The app closes Main while its menu is open: next frame `umenu == 0`,
       `popup_id == 0`. `gy__c.last` and `last_id` after `gy__umenu` equal their values before.
    j. Golden **full_menu** of case b with the tip showing (normal theme). Under `--old-theme`
       no full_* golden runs (section 3).
25. **`full_menu_actions`** (2.7: a pick does what its key does). For each row, two fresh scenes:
    one uses the key on the focused tile, the other `m_rclick` + `m_pick` on the same tile with
    another tile focused. After each: the saved lines byte-equal, the user-closed masks equal,
    `gy_layout_undo_count()` equal, `gy__tn_check() == 0`, the popup closed, `umact == 0`.
    Lock on Main = Alt+L on Main. Unlock = Alt+L again. Close on Log = Alt+W on Log; undo brings
    Log back in both. Undo layout after one grow = Alt+Backspace. The menu acts on the tile it
    was opened on: open on Log with Main focused, pick Lock: Log locked, Main not, `tfocus`
    unchanged (the press on the row lands inside Log's rect; `gy__upop` skips it, 2.7). The
    same with the menu's box over Main's body: `tfocus` unchanged. A left press on Log's body
    with no popup open: `tfocus` becomes Log (today's rule kept). A press on an app combo's open
    list over Log's body (FULL build): `tfocus` unchanged. Close on the non-active tab of [Main|Log]: Log closed, Main still shown. Close on
    the last tile: the tree empty, no `gy__tlayout(-1)` (the run ends with exit code 0 and no
    " FAIL"). **A stale pick:** pick Close on Log, then before the next frame the app calls
    `gy_tile_rule("Log", .lock = GY_LOCK_CLOSE)`: refused with "Locked: Log", line byte-equal; the
    same with `gy_tiles_load` in between: `umact == 0`, nothing runs. **A drag in between:**
    pick Lock, and on the next frame's press start a divider drag: the lock runs first (it runs
    before the divider loop), the drag then opens its own step; count == 2 after the release.
    With T1 in: `tgen` grows by one per applied pick. After W2 lands, tests 24 and 25 run again
    unchanged on W2's head; only the golden is made again, in W2's own commit (the new look).

## 6. Size estimate

FULL build: about +2.89 kB of code in all. Locks and undo are about +2.5 kB of it (keys, the drag refusal and two branches 0.35, the cancel and
end calls on the close and reset early exits 0.02, the reset refusal under the layout lock and the
three empty-tree guards in undo 0.05, ring, 64-bit closed mask and undo with both closed-set parts
and the refused-line case 0.47, cancel and the divider step 0.15, `gy__fixu`, `gy__kfix` and the
ranked layout over N children 0.15, the save tail with G2's name escape 0.3, the tail loader with
its checks, the unescape, the entry list and the per-container commit step 0.6, the `;u=` end of
the gy2 tree 0.03, capture over a container's children and the hider refusal 0.22, the user pill
in `gy__strip` 0.03, the key text for messages 0.05, the allow call with its init and clash check,
and the clash-check skip 0.05, `gy__kneed`, the second fit round with `udrop` and the gold-note
term 0.08, `gy__sub_lockc`, `GY__PLOCK` and insert's `uplace` wrapper 0.04). Revision 9's `tab_of` line (0.03) is gone: G2's check covers it.
Revision 12 adds the title menu (2.7): about +0.35 kB (the strip's out line and the open line
0.04, `gy__umenu` with its five rows, gates and hints 0.2, `gy__umenu_run` 0.05, `gy__uclose`
0.06). Revision 13 adds about +0.04 kB (`gy__upop` and its call 0.03, the Unlock row's
`GY__ULK` grey and its run-time check 0.01). So the FULL build is now **about +2.89 kB** of
code. The 24 bytes of new fields add to the
context and to speed's carry in the FULL build only.
Static data: about 626,856 bytes of zeroed BSS (2.1), not in the exe.
Default build: +0 bytes over the merged head (2.6). PLAN-v2 said +1 kB; the extra is the
hostile-tail checks, the size capture, the review fixes and the N-child rules. BENCH.md gets both numbers for the FULL build: code kB
(`guicy_full.o` text minus `guicy.o` text) and BSS bytes (`gy__c` size from both, via `size` or a
`sizeof(gy__c)` print in gytest_full), and test 9's worst line length. There is no cap.

## 7. Dependencies on other groups

- **Needs speed and G2 first.** The wave order is speed, then g2, then full, each branch cut from
  the merged head of the one before (Master Control's change 11). Full sits on L1 as built (gate,
  loader re-place, `gy__fix`, tile keys) as G2 rewrites it.
- **speed:** full follows speed.md 6's rules (section 3, "Speed's rules"): `gy__ask` for frames,
  no mouse reads of its own, `lock_msg` at the FULL size in `gy__carry`, its scenes in both speed
  audits, and the three new tile fields in speed's member-size sum for `gy__tile`.
- **g2** (containers, `gy2:v<n>:` lines, 64 tiles): full is written on G2's tree. What it takes
  from g2.md: the node struct and child lists (2.2), the `gy__tn_*` API (`gy__tn_under_hider`,
  `gy__tn_check`, `gy__tn_norm`, `gy__tile_leaf`, 2.3), divider ids and `gy__may_div` (2.3, 2.7),
  the two-pass loader with its copy and restore (2.5), the gy2 grammar and name escape (2.4,
  2.4a), the public `GY_TILES_LINE 36864` and `GY__LINE_MAX` (2.1), the hider rule (2.8), and
  `gy__strip`'s `*locked` out field (2.3). Full adds the `;u=` tail on the gy2 line, sizes the
  entry list by `GY__TILEMAX` (64), keeps a `uint64_t` closed mask, and works the capture, the
  ranking and the commit per container over all children (2.2, 2.3, 2.4). Full also adds
  g2_load_bounds' full-build case, because it lands second (test 9). **Two notes for g2's own
  round**: (1) done in wave A's P1 round: g2.md 2.8's last bullet now says "check 11 counts
  user locks; check 12 reads the code TABS lock only, full.md 2.2", so a builder who follows
  g2.md ships the check 12 that full needs. (2) A default build refuses a gy2 line that carries a `;u=` tail (G2's junk rule, 2.4 here);
  if a line from a FULL-built app should load in a default build, g2's default check pass would
  need to end the tree at `;u=` too (a few bytes). Until then section 8 names the loss.
- **t1** (drop zones, Alt+drag, divider menu): every new user drop or menu action must call
  `gy__ubegin`, then `gy__uend` only when applied and `gy__ucancel` on every other end, refuse while
  `gy__udrag()` if it is not the drag itself, and go through the gate via `GY__TLK`. The user set has
  no SPLIT, so the "no zones over SPLIT tiles" rule stays code-only; TABS is in the user set, so no
  stack zone shows over a pinned leaf. T1's divider menu and the title menu (2.7) share the one
  popup slot and open on different rects (a divider, a title), so they never meet.
  **If T1 is in, every lock and undo write bumps `tgen`**
  (t1.md 2.7 owns `tgen` and its writer list; t1.md 7 asks this of full): `gy__ulock_set` when it
  changes `ulock`, `gy__uclear_all` when it clears a bit, the loader's tail apply and its commit
  step (2.4 steps 6 and 8), every undo apply (`gy__uundo`), and the title menu's close
(`gy__uclose`, 2.7) unless T1 already bumps `tgen` inside `gy__tile_remove`. One `tgen++` each, so T1's
  drop-zone verdict cache never shows a stack zone over a just-pinned leaf. Without T1 there is no
  `tgen` and nothing to do.
- **t4** (tab_of): T4 asks the `tab_of` branch to honour code TABS; G2 already does (g2.md 2.7),
  so full has no `tab_of` line of its own any more (2.2) and test 18's control expects G2's rule.
- **t4** (floating): FLOAT in `GY_LOCK_USER` must be honoured by float and scratchpad; float moves are
  undo steps; floating tiles count in the closed mask as today's hidden ones do. **The Float row
  of the title menu (2.7)** is T4's to add, when T4 lands on a head with full in: one enum value
  `GY__UM_FLOAT`, one `gy__umrow("Float", why, row)` between Close and Undo layout (on a floating
  tile the label is "Back into the layout"), and one case in `gy__umenu_run` that calls the same
  function as T4's `float` key (Alt+F2), inside `gy__ubegin` / `gy__uend`. `why` is "Locked by the
  app" when T4's gate refuses on a code bit (FLOAT, MOVE or SIZE in `lock`, or `layout_lock`) and
  "Locked by you" when only the user's bits refuse. If T4's float cards draw their own title
  strip, they set `umenu` on a right-click there too, so a floating tile gets the same menu. T4
  adds a case to tests 24 and 25 (the row's three states, and pick = Alt+F2). Until then there is
  no Float row; nothing in full refers to T4's code.
- **t2, t3, t6** (layout types, workspaces, resize mode, presets): each user change follows the same
  begin / end-when-applied / cancel rule; a preset load is one step; workspaces each need their own
  ring or the ring holds the whole multi-workspace line (t3 decides; the line grows, so
  `GY_TILES_LINE` again).
- **w2** (menubar Alt letters): Alt+L may clash with an app menu letter; the existing clash check
  turns the tile key off with a banner, which is the agreed behaviour. **W2 restyles menus**
  (w2.md 2.7); the title menu (2.7) must work before and after. It uses only what W2 keeps:
  `gy_context_begin` / `gy_menu_item` / `gy_context_end` with their signatures, greyed rows by
  `gy_disable_begin` / `gy_disable_end` (w2.md section 1), plain labels. One thing W2 must keep
  for the hints: after `gy_menu_item` returns, `gy__c.last` is that row's rect (today `gy__next`
  sets it). If W2's row code ever stops setting it, `gy__umrow` takes the row rect from W2's row
  instead; tests 24 and 25 rerun on W2's head catch either way.
- **w5** (inner windows, lockable): if inner windows take user locks, they reuse `gy__ulock_set`.
- **g1, p1, t5, w1, w3, w4, w6**: no dependency. w6 (second window): the ring lives in the
  context, so each context gets its own (another 626,856 bytes of BSS each); nothing to do now.

## 8. Risks

- **A user SIZE lock that is too big** raises the window's minimum and can push GUICy into its 75 %
  zoom, like a code size; the zoom is a uniform scale, so every code size keeps its DIPs. It never
  causes give-way: when the user sizes don't fit even at 75 %, they drop out of the need and the
  layout first (`udrop`, 2.2 "User sizes give way first"), and give-way then runs on the code
  sizes alone. So a user pin never shrinks a developer size. It is visible (the gold note shows
  while `udrop` is set) and growing the window or unlocking undoes it; the pin and its `uw` stay.
  A user size that loses to a code size in its container is not held and does not count in the
  need at all (`GY__KNEED`, 2.2). The capture refuses no size; tests 7 and 8 sweep only widths
  above `lmin_w`, test 5e checks the drop. The fuzz (test 19) does reach the zoom and give-way, so
  its Side check is scaled by `scale x giveway` and its pinned-size check is skipped on any event
  that touches the zoom or give-way.
- **Locked sizes competing.** In one container, code beats user always (2.2), so L1 finality
  holds whatever order the locks came in. Between two user sizes the capture gives an axis only
  to the first in a container. The loader keeps what the line holds (2.4 step 8), as a live state
  does, so a hand-edited line may bring two; it and layouts reached later (a tree change bringing two user
  sizes into one container) follow G2's rule for code sizes: with two children "first side wins",
  with three or more every one holds, clamped to the room (g2.md 2.7). A user size that loses to
  another user size (two children, "first side wins") still counts in the need, as a losing code
  size does today, so the fit zoom may start one step early in that case, never late; one that
  loses to a code size never counts (`GY__KNEED`, 2.2). The fuzz invariant (test 19) skips events after which a
  tile entered or left the tree, and checks the code size instead where one now competes.
- **Undo surprising the user**: undo brings back a tile the user closed only when the step it goes
  back to had it open; it never reopens one the app closed (closed-set part 1). Focus is kept by
  name. A tile the user closed before a step and the app reopened after it is closed again by that
  undo; the app's next `gy_tile_open` reopens it.
- **Reset clears the user's pins.** Intended (2.5), and one undo brings them back; the message after
  the reset key names the current undo key only when it cleared a user lock. Message text only,
  today's box.
- **The title menu takes the right button on tile titles** in FULL builds (2.7). Titles are
  GUICy's own chrome, so no app widget sits there today, and the default build is unchanged. A
  pick runs one frame after the click (2.7 "When the pick runs"); the frame is asked for at once,
  so the user sees no delay, and a stale pick re-checks its gate.
- **Keys during a drag are refused.** A user who presses Alt+= while dragging sees "Let go of the
  drag first" and nothing changes; this keeps "one drag is one step". Focus moves and zoom still
  work.
- **A divider press can nudge the divider** by up to `split/2` px (today's behaviour, 2.5), and it is
  then an undo step like any other change of the saved line. Kept on purpose: a grab offset would
  change every existing divider drag's end position. A double-click is therefore one or two steps
  (the first press only if it nudged).
- **User locks need the allow flag before the load.** An app that loads its ini line before calling
  `gy_allow_user_lock(1)` loses the line's user locks; the API comment and README say so, and test 9
  checks both orders.
- **A divider drag cut off by a lost button** keeps its last position and is one undo step, as a
  released drag is (2.5); `active` is cleared so the divider does not stay stuck. A title drag cut
  off the same way drops nothing and is no step.
- **The 627 kB ring** (626,856 bytes with `ubefore`, 2.1) is static data; harmless for exe size,
  but `gy__c` grows by that much. If someone embeds GUICy where BSS matters, they leave the switch
  off. Any by-value copy of `gy__c` (speed's audit driver, Master Control's change 2) must not sit
  on the stack in `gytest_full`.
- **Stack.** `gy__uend` puts 36 kB on the stack; `gy__uundo` about 79 kB (its 36 kB copy, G2's
  loader at about 42 kB, the 1 kB entry list; 2.3). Fine on the 1 MB main-thread stack; the doc
  comment of `gy_layout_undo` says so, for apps that drive GUICy from a small worker-thread stack.
- **A FULL line with user locks does not load in a default build** (2.4 "Where the tree ends"):
  G2's default check pass refuses the `;u=` tail as junk and keeps the layout as it was. A line
  without user locks has no tail and loads in both. Section 7 asks g2 whether to change that.
- **A changed `gy_tiles_version` drops the undo history** at the next undo (2.3: the ring's lines
  carry the old version, G2 refuses them, the ring is cleared with a message).
- **Key clashes**: Alt+L and Alt+Backspace may already be app keys; the clash check covers apps
  that call `gy_keys_owned`. An app that doesn't loses those keys to GUICy only while the switch is
  compiled in and (for Alt+L) user locks are allowed.
- **Byte equality of the default object** is not promised by the compiler; 2.6 gives the fallback
  gate.

## 9. Real user decisions

1. Should the user also get one key that locks the whole layout for themselves (the research's
   "user's global lock layout toggle", say Alt+Shift+L, saved in the line), or is per-tile Alt+L
   enough?
2. Should locking and undo also be one click away with the mouse (a right-click menu on a tile's
   title with Lock / Unlock / Undo layout), or keys and the app's own menu only?
   **Decided: YES** (QUESTIONS.md question 10). A right-click menu on a tile's title with Lock /
   Unlock / Close / Undo layout, and Float once T4 lands (section 7). A row a code lock forbids is
   greyed with "Locked by the app"; the menu never offers to unlock or undo a code lock. Keys stay
   as they are. Built in 2.7, tested by 24 and 25. Decided by Master Control at the user's word,
   2026-11-29.
   Revision 13: a menu pick never moves the focus (a press on a popup skips the leaf's
   focus-on-press), and Unlock is live only when the user's own bits show (`GY__ULK != 0`).
   With every stored bit hidden by a code lock, it is greyed with "Locked by the app"; Alt+L
   still clears them. Decided by Master Control at the user's word, 2026-11-29.

## Answered review

### Eighth review (revision 9)

1. **Undo read `tn[-1]` on an empty tree.** True: `gy__tile_remove` sets `troot = tfocus = -1`
   when the last leaf goes (guicy.h ~2936), and the key loop then returns (`if (f < 0) return;`,
   guicy.h:3073). Test 14a then calls `gy_layout_undo()`, and 2.3 had it read the focused tile's
   name from `tn[tfocus]` first. Fixed: 2.3 remembers the name only when `tfocus >= 0`; otherwise
   the focus stays where the apply put it (`gy__first_leaf`, guicy.h:3310). Test 14a asserts
   `troot == tfocus == -1` before that undo and `tfocus == troot` (the restored leaf) after it.
   The same guard covers test 15's empty-tree undo by `gy_layout_undo()`.

One compare more; it stays inside the 0.05 kB for the empty-tree guards (section 6).

### Seventh review (revision 8)

1. **Test 14a's divider click ran on the last-tile close's state.** True: that case ends with
   count 2 and a one-leaf tree, so `m_divclick` had no Main/Log divider (the `a_divider` spot
   needs both leaves) and the assert would fail on a correct build. Fixed: the `m_divclick` case
   starts with its own `full_open(0)`, asserts H(Main, Log) and count 0, and measures the count
   from there.
2. **Where `GY_TILES_LINE` lives.** True: 2.1 said "whichever lands second writes both defines",
   which a builder could read as the implementation half (guicy.h:315), where an app without
   `GUICY_IMPLEMENTATION` can't see it. Fixed: 2.1 states one rule, section 1's public block holds
   the only define (4096 without G2, G2's 36864 with it, g2.md 2.1 "The public define"); 7 says
   full keeps G2's define and adds none. g2.md 2.1 already says the same; it was not changed.

No code size change (section 6 stands).

### Sixth review (revision 7)

P1, all four fixed (each checked against guicy.h and the sibling specs):

1. **Test 14d's key on the second press frame could not be refused.** True: `gy__tile_chrome` runs
   `gy__tile_keys()` (guicy.h:3090) before the divider loop, and `active` is set only there by
   `gy__button_logic` (1828), after the last release cleared it (3935). So on a press frame no drag
   is held yet. Fixed: 14d sends Alt+= on the next frame, button still down, no movement (`udiv ==
   n`). 2.3 now says the `active` term is only a safety net and that a key on a press frame is
   not refused; it is its own full step, done before the drag's `gy__ubegin`. 2.5 says the same.
2. **Early exits skipped `gy__uend`.** True: close leaves by `gy__refuse(f); continue;` (3071) and
   `if (f < 0) return;` (3073), reset by `if (f < 0) return;` (3075). Fixed in 2.5: the close
   refusal calls `gy__ucancel()` first, and close and reset call `gy__uend()` before the `f < 0`
   return. `gy__ulock_set` calls `gy__ubegin` only after all its refusal checks (2.3). Test 14a
   gains a refused Alt+W on a code CLOSE-locked Log and a last-tile close that is pushed.
3. **The line size disagreed with g2.md.** True: g2.md 2.4 and 6 work out 34,690 bytes and need
   `GY_TILES_LINE == GY__LINE_MAX == 36864`. g2.md owns the number; 2.1 and 7 now point to it, the
   entry list is sized by `GY__TILEMAX`, and 2.1 states the G2 cost (about 627 KB BSS, 36 KB of
   stack in `gy__uend` and `gy__uundo`). Without G2, 4096 still holds this group's worst line.
4. **`tgen` was missing.** True: t1.md 2.7 lists "the full group's user lock and undo" among the
   `tgen++` writers and t1.md 7 asks full to bump it. Fixed in 7: every lock, clear, tail apply,
   commit and undo apply bumps `tgen` when T1 is in; t1.md owns the field.

The kB estimate gains 0.02 kB for the extra cancel and end calls (section 6).

### Fifth review (revision 6)

P1, both fixed (each checked against guicy.h):

1. **The `tab_of` branch reads no lock.** True: guicy.h:2872-2874 stacks into `ol` whenever it has
   room, before the side rule and the fallbacks; 2887 is the focused-leaf fallback, not that branch.
   So with Main user-locked, Notes (`tab_of = "Main"`) and the loader's and undo's re-place of Pin
   (3317) all stacked into Main. Fixed in 2.2: one FULL-only line in the branch sets `ol = -1` when a
   tab of that leaf holds TABS in its user bits (`GY__ULK`). It reads user bits only, so a code TABS
   lock keeps today's behaviour (it still takes a `tab_of` tile); no existing test uses `tab_of`.
   2.6 lists the line; 2.2 and 2.4 step 4 have the right line numbers; test 18 gains a code TABS
   control and says its asserts need the line. +0.03 kB (section 6).
2. **Test 19's Side check broke under a user SIZE lock.** True: `gy__tneed` (2766) counts a user
   size through `GY__FIXA`, `gy__tiles_fit` (2774-2786) can set `fit_want < 1` for a 700 px resize,
   and `gy_begin` (3464) applies it, so Side is not 200 px. Fixed by option (b). A load or an app
   open can also raise the need without a resize, so clamping only the resizes (option a) would not
   hold. Side is checked as `(int)(200 * k + 0.5f)` with `k = scale * giveway`. The pinned DIP-size
   check is skipped on any event before or after which `fitz < 1` or `giveway < 1`, or across which
   either changed; there it checks "still in the tree, same user bits". `t_l1_fuzz` is unchanged.
   Section 8 says the same.

### Fourth review (revision 5)

P1, all three fixed (each checked against guicy.h):

1. **The reset key is not refused by the layout lock today.** True: guicy.h:3075 runs
   `gy_tiles_reset()` with no `layout_lock` check, and `gy_tiles_reset` (2993) has none. Fixed in
   2.5 by form (a): the FULL reset branch starts with `if (gy__c.layout_lock) { gy__refuse(-1);
   continue; }`, before any `gy__ubegin` or `gy__uclear_all`, inside the switch only. It is stated
   as new behaviour. The default build keeps today's reset, so the byte-equal gate (2.6, test 1)
   holds; the default-build gap is left to an L1 fix. Test 6 now sends the reset key with a user
   lock in place and checks the refusal. Sections 3 and 2.6 say the same.
2. **Undo could call `gy__tlayout(-1)`.** True: `gy__tile_remove` sets `troot = tfocus = -1` when
   the last leaf goes (guicy.h ~2939), and `gy__tlayout` has no `n < 0` guard (~2789). Fixed: in
   `gy__uundo` the layout runs only when `troot >= 0` (2.3); the `GY__TA_UNDO` branch re-reads
   `f = gy__c.tfocus` and returns when it is < 0, as the reset branch does (2.5). `GY__TA_LOCK`
   needs no guard: it never changes the tree. Test 15 gains the empty-tree case, by key and by
   `gy_layout_undo()`.
3. **Test 19's "tree path equal" could not hold.** True: closing or stacking away an unlocked
   sibling is legal and `gy__tile_remove` (~2936) collapses the parent, so the pinned tile's path
   and size change. Fixed: the invariant is now the leaf's tab set and order plus the DIP size on
   each taken axis; leaf-out events are an exception, checked instead by "still in the tree, same
   user bits". The path and the rect origin are no longer compared (reasons in test 19).

The kB estimate gains 0.05 kB for the refusal and the guards (section 6).

### Third review (revision 4)

P1, both fixed:

1. **A divider press with no movement can change the ratio.** True: the press frame already sets
   `(mx - r.x) / r.w` while the layout uses `avail = r.w - split`, so a press in the divider's middle
   moves it by up to `split/2` px except in lucky cases. Taken option (a): 2.5 now says a press can
   nudge the divider (today's behaviour, kept), and the end of a divider drag calls `gy__uend`
   whenever the node still exists, so a press is a step exactly when the saved line changed (the
   ratio compare and `uratio0` are gone). Test 14a asserts `count == (line before != line after)`.
   Option (b) was declined: a press that keeps the ratio depends on exact pixel sums at one window
   width, which the D1 scale and any theme change would break silently. Option (c) was declined: a
   grab offset changes the end position of every existing divider drag in the FULL build, so
   `full_neutral` (every old golden inside gytest_full) would fail.
2. **The allow flag could be wiped by the first `gy__init`.** Fixed: `gy_allow_user_lock` calls
   `gy__init()` first and returns if it fails (2.5), like `gy_keys_owned`. The API comment (section
   1) and the README say "call gy_allow_user_lock(1) before gy_tiles_load, or the line's user locks
   are dropped". Test 9 now restarts with `gy_shutdown`, then `gy_allow_user_lock(1)` as the first
   call, then `open_at` and the load, and asserts the flag survived and the locks are back; a second
   variant loads before allowing and asserts u == 0 and no tail.

P2, taken:

- **Loader order let a re-placed code-locked tile join a pinned stack.** Taken: the tail is read
  into a 32-entry list and applied before today's re-place loop, so `gy__sub_lock` sees the line's
  user locks while code-locked tiles go back on their rules; a commit step afterwards drops entries
  whose tile left the tree and runs the competitor rule on the final tree (2.4 steps 3-5). Test 18
  gains a case through `gy_tiles_load` and one through undo, plus a control with the tail cut off.
- **The FULL prologue on an empty load.** Taken: the prologue runs only after today's `if
  (!gy__init() || !line || !*line) return 0;` (2.3, 2.4 step 1), so an empty or NULL line changes
  nothing. The wrapper (2.6) also returns early on an empty line and so keeps the ring; on any other
  line, good or broken, it clears the ring (stated as wanted: the app replaced the layout, a new
  start). Test 10 checks both empty forms and a broken line.
- **Tail names must not create tiles.** Taken: names go through `gy__tile_find(gy__hash(name,
  0x711E))`, never `gy__tile_add` (2.4 step 3); test 10 asserts `ntl` unchanged after every load.
- **The clash banner for Alt+L when user locks are not allowed.** Taken: the action loop of
  `gy__tile_clash_check` skips `GY__TA_LOCK` while `!user_lock_ok` (one line inside the switch), and
  `gy_allow_user_lock(1)` runs the clash check, so the banner comes exactly when the key becomes a
  tile key (2.1, 2.5, 2.6).
- **Divider double-click order.** Taken: 2.5 states the order (the drag-begin line opens the step,
  the double-click branch only ends it, the release's `gy__uend` is a no-op) and that keys are
  refused until the button goes up. Test 14d makes one double-click after a 90 px drag and asserts
  the second press is exactly one step; it also tests a key on the double-click frame.
- **Test 4's flip at 500 px height.** Taken: the `m_flip` case runs with `l1_tall = 1` (900 x 800),
  as `t_l1_flags` does, and test 12 (which also flips) runs at 900 x 800.
- **Test 21's scene and key path.** Taken: the scene, the moment `gy_allow_user_lock(1)` is called
  (after the window exists), the focused tile (Main), the posted `WM_SYSKEYDOWN` / `WM_SYSKEYUP`
  sequence with `VK_MENU`, why no menu loop starts (`gy__handle` takes the Alt messages, so
  `DefWindowProc` never sees them), an assert that the test's proc sees no `WM_ENTERMENULOOP` or
  `SC_KEYMENU`, and asserts u == `GY_LOCK_USER` after Alt+L and count 0 after Alt+Backspace.
- **The undo pop index and the stack buffer.** Taken: 2.3 spells out `i = (uring_at - 1) & 15`,
  `uring_at = i`, `uring_n--`, the copy into a stack buffer, and that `gy__uend`'s line is a 4 kB
  stack buffer outside the BSS figure (with the `___chkstk_ms` note and a fallback).
- **Alt+L could not clear stored bits hidden by a later code lock.** Taken the second way: "off"
  runs whenever the stored `ulock != 0`, and Alt+L toggles on the stored value (2.3, 2.5). Keeping
  hidden bits was declined: the user could not see or remove them, they are not saved in the line
  anyway (the tail writes `GY__ULK`), so they would survive a code-lock change but not a restart,
  which is two different behaviours for one pin.

P2, declined: none (only the options named inside the items above).

### Second review (revision 3)

P1, all fixed:

1. **A user size could beat a code size on the other side of a split.** Fixed in 2.2: `gy__fix` stays
   code-only as today, a new `gy__fixu` reads user sizes, and `gy__tlayout` ranks them: the user
   pass runs only when neither side has a code size. So a code size set on the sibling after the
   user's lock, or brought next to it by a tree change, always holds; the user's size is kept and
   holds again when the code size goes. Test 5 gained cases b (code size on the sibling, user tile
   on side a, then the code lock dropped) and c (code size on side a, user tile on side b), plus a
   sweep. `GY__FIXA` (code or user) is what the gate, `gy__tneed` and the capture use.
2. **The end of a divider drag never fired after a lost button, and undo was then refused.** Fixed in
   2.5: the drag ends on `!gy__c.down[0]`, not on `active` (which only a release clears), clears
   `active` itself, and sets `udiv = -1`. `gy__udrag()` tests `down[0]` for the divider-id case, so
   undo after a lost button is not refused. A lost-button divider drag that moved is now one step
   (it changed the layout); test 14c checks the count, `active`, `udiv` and the undo.
3. **A tile key in the middle of a drag overwrote the drag's before-line.** Fixed in 2.5: while
   `gy__udrag()`, every layout-changing tile key (swap, grow, shrink, flip, close, reset, lock,
   undo) is refused with "Let go of the drag first" and never calls `gy__ubegin`, so the
   before-line from the press is the one the drag pushes. Test 14c sends Alt+= during a title drag
   and Alt+= and Alt+L during a divider drag, then checks that each undo lands on the line from
   just before its own action. The fuzz sends keys mid-drag too.
4. **Test 12 had no split left for the divider drag.** Fixed: the order is now swap, grow, flip,
   Alt+W on Log, a divider drag on the one divider left (Side/Main), a tab-stack drop (Main onto
   Side), then the reset. C4, C5 and C6 hold Log's bit, and each action asserts its line changed.

P2, taken:

- **Closed-set step contradicted itself.** Taken: it is now two numbered parts (2.3); part 1 removes
  and hides every tile in the tree after the apply that has `app_closed` set. Test 15 checks it.
- **Loader order depended on leftover user locks.** Taken: `gy__tiles_apply` clears every user lock
  first, then reads the tree and re-places, then reads the tail (2.4). Test 10 loads one line after
  two different pasts and compares the trees.
- **A failed save in `gy__ubegin` left a gap in the history.** Taken: `gy__ubegin` clears the ring
  when its save fails (2.3).
- **Test 9's 4,000-byte line was not reachable.** Taken: 2.1 states the real worst case (about
  1.6 kB of tree plus 2,018 bytes of tail, about 3.6 kB), and test 9 builds it with 32 leaves and
  asserts the exact length T + 2,018 < `GY_TILES_LINE`.
- **The user could stack a tile into a pinned stack.** Taken, by adding `GY_LOCK_TABS` to
  `GY_LOCK_USER` rather than a special check: the gate refuses the drop, and today's fallback code
  skips the leaf (the `tab_of` branch did not; it gets one FULL-only line, see the fifth review), so the 4-line `gy__usub` helper and the "stack but don't activate"
  rule are gone. Test 4 has `m_stack_into`; test 18 checks that a `tab_of` tile goes elsewhere and
  stacks again after the unlock. The flags text is now `1f`.
- **`gy__fix` in the default build named `uw`/`uh`.** Taken: `gy__fix` is not changed at all; the
  user walk is a separate function inside the switch, with the exact `#ifdef` forms in 2.2 and 2.6.
  2.6 also keeps `gy_tiles_load`'s body under its own name in the default build and states the
  fallback gate if the object is still not byte-equal.
- **Keys lines from a FULL build in a default build.** Taken as a README note (section 1). Making
  unknown names harmless in the default loader was declined: it changes default code and the
  return value apps may already test; the loader already applies every known key before returning 0.
- **Messages hard-coded Alt+Backspace.** Taken: the message is built from the current binding
  through `gy__tkey_text` (2.3, 2.5), and test 12 checks it after a rebind. The README key table
  marks both keys as defaults.
- **"Locked: the layout" for a tile with no leaf.** Taken: plain `return 0` with no message (2.3);
  test 3 checks it.
- **Test 7's lock argument and the 700 px end.** Taken: `full_open(GY_LOCK_SIZE)`, the sweep starts
  at `max(700, lmin_w + 20)` and asserts `fitz == 1` each step; test 8 likewise.
- **Test 4 actions in sequence.** Taken: each action runs from a fresh `full_open` plus the lock (or
  lock and unlock), as `l1_case` does.
- **Padlock contrast.** Taken, and it changed the design: green and `text_dim` differ by hue alone
  (1.05 : 1), so the user padlock is now the glyph in `accent_text` on an `accent` pill (5.8 : 1 to
  the card, 8 : 1 inside), with the measured numbers in section 3. Test 20 draws it.
- **Test 21's present counter.** Taken: `gy_get_stats().frames_drawn` is the present count for a
  window (one `gy__present` call site, quoted in test 21); no new field.

P2, declined: none other than the default keys-loader change above.

### First review (revision 2), in short

- P1: the closed-tile set rides in the ring beside each line (2.1, 2.3); reset clears user locks as
  one undo step (option a; option b declined, it removes the one-key way back); stale before-lines
  are cancelled on every unapplied end (2.3, 2.5).
- P2 taken: user bits masked in the read (`GY__ULK`); app placement never enters a pinned leaf (now
  by TABS, see above); `lock_msg` [48] kept in the default build; `m_*` helpers for Main; test 12
  Side unlocked; `GY_TILES_LINE`; undo refused while a drag is held (cancelling the drag declined:
  it throws away what the user is still doing); a lock on one tab holds the stack, stated (a leaf
  lock declined: the lock follows the tile through saves and moves); BSS reported; `fitz` divided
  once; a loaded line is the whole user state.

## Master Control wave A review (2026-11-29)

Source: reviews/EVAL-waveA-2026-11-29-0107.md, change 4 (full), plus the review's other notes
that touch full (changes 1, 2 and 11, and "Memory"). Each change, and where it went:

1. **Rebased on G2's N-ary tree.** Status line and build order (top); section 0 says full works on
   G2's tree. Every tree walk now uses G2's node (`arr`, `first`/`next`, `nkids`) and API.
2. **`gy__fixu` over `first`/`next`** (2.2 code block): a leaf as before; an H/V container on its
   own axis 0; across, and for a hider, the biggest child. The same rule as G2's `gy__fix`.
3. **The N-child ranking** (2.2): new `gy__kfix(p, c, d)` and `GY__KFIX`: "code sizes first over
   all children; user sizes only if no child holds a code size". It replaces the `fa`/`fb` user
   pass and is used by every layout-sense read of a fixed child (`gy__tlayout` for m == 2 and
   m >= 3, the divider drag's `F_k` and `U`, grow/shrink, `gy__tn_unlink`). `GY__FIXA` stays for
   the gates, now `gy__may_div` (was `gy__may_ratio`). Both macros expand to G2's `gy__fix` call in
   the default build (2.6).
4. **`gy__ucapture`'s competitor rule per container** (2.3): no child of the container, the leaf's
   own branch included, may hold a locked size on that axis. The loader's commit (2.4 step 8)
   uses the same per-container rule.
5. **`udiv` as G2's divider id** (2.1, 2.3, 2.5): `uint32_t udiv` (0x7D1Du + n for divider 0,
   `gy__id3(GY__K_DIV, n, i)` otherwise) plus `int udiv_n` (its container; -1 = none). Drag
   begin, end, lost-button `active` clear and double-click rewritten for any index. The old
   `active - 0x7D1Du` safety net in `gy__udrag` is dropped, with the reason. Tests 14 and 22 use it.
6. **A `uint64_t` closed mask** (2.1, 2.3): `uclosed[16]`, `ubefore_closed`, `gy__uclosed_now`,
   `gy__upush`; a note on G2's slot reuse.
7. **`GY_TILES_LINE` 36864 everywhere** (section 1 block, 2.1 line bound, 2.3 buffers, 6, 7, 8):
   no 4096 left. G2's define is kept, not added again. Line bound now G2's: 17,024 + 17,666 =
   34,690 bytes.
8. **Stack budget stated** (section 1 doc comment of `gy_layout_undo`, 2.3, 8): `gy__uend` 36 kB,
   `gy__uundo` about 79 kB (36 kB copy + G2's loader about 42 kB + 1 kB entry list).
9. **Speed rule 3 and speed's other rules** (section 3 "Speed's rules", 2.1, 2.3, 2.5, 4): user
   locks change only on edges, which is stated; every `passes` write became `gy__ask(1)`; the
   divider uses `gy__mxr`; `lock_msg` at the FULL size (now `[80]` for G2's 63-byte names) in the
   carry; the new tile fields in speed's member-size sum (review change 1); full's scenes join both
   speed audits (review change 11).
10. **The tail on the gy2 line** (2.4): names written with G2's escape and read with its unescape;
    in the FULL build the gy2 check pass ends the tree at `;u=` (G2 refuses other junk). A default
    build refuses a gy2 line with a tail (section 8, and a note for g2 in section 7).
11. **The loader order on G2's two passes** (2.3, 2.4, 2.6): the FULL prologue runs after G2's
    check pass and copy, so a refused line changes nothing (no user lock cleared, ring kept); the
    wrapper clears the ring only on success; G2's restore brings user locks back with `tl[]`.
12. **Undo of a line G2 refuses** (2.3, section 1, test 15, 8): the ring is cleared with "Undo lost:
    the saved layout could not be read" (say after a `gy_tiles_version` change).
13. **Hiders** (2.2 "Pinned tiles and hiders", 2.3, 2.4, 3, test 23): Alt+L refuses a tile under
    a tabbed or stacked container; the tail skips one; G2's `gy_tile_arrange` refuses to hide a
    pinned tile. Check 11 counts user locks; check 12 reads code TABS only, so one tab of a shared
    stack may stay pinned (2.2). g2.md 2.8 needs "11 only" in g2's round (section 7).
14. **The `tab_of` line is gone** (2.2, 2.6, 6, 7, test 18): G2's own `tab_of` check reads
    `gy__sub_lock`, which sees user TABS through `GY__TLK`, and honours code TABS in every build.
15. **The padlock pill moves into `gy__strip`** (2.2, 2.6): `*locked = 2` for a user lock, the
    pill counted in G2's one width measure.
16. **Tests adjusted to G2's tree** (section 5): gy2 literals; `gy__tn_check() == 0` after every
    step; `gy__may_div`; "container" for "split"; test 9's worst line is G2's 64-tile chain
    (34,496 bytes with the tail; also g2_load_bounds' full-build case, which full adds); test 10's
    broken lines keep the layout, plus escape and junk cases; test 18's control expects G2's rule;
    test 19 loads rows of three and a tabbed container; test 21 also reads speed's `presents`.
    New: test 22 `full_nary` (a four-child row, divider 2's hashed id, a code size on another
    child) and test 23 `full_hiders`. Row count: every merged-head row plus 24 off-screen and 1
    windowed (section 4).
17. **Test matrix** (section 4, tests 1 and 2; review change 11): default, `--old-theme`,
    `--speed-off`, `--no-more`, for gytest and gytest_full, hidden through tools/low.py, every
    FAIL line grepped and every exit code checked.
18. **Memory** (2.1, 6, 7, 8): BSS about 626,848 bytes; the w6 note and the risk updated; a
    pointer to review change 2 (no by-value `gy__c` copy on the stack in `gytest_full`).
19. **Size** (section 6): about +2.4 kB (was +2.30): the N-child rules, the tail escape, the hider
    refusal, the refused undo and the pill in, the `tab_of` line out.

Still to do before coding, as the review asks: one critic pass on just this delta. Behaviour is
unchanged except where G2 forces it (a refused line keeps the layout and the ring; a pinned tile
can't be inside tabs; a FULL line with a tail does not load in a default build).

### P1 round (2026-11-29)

Four P1s from Master Control's wave A review. Each was checked against guicy.h (0.5.0:
`gy__tneed` 2764-2769, `gy__tiles_fit` 2774-2786, `gy__tile_can_split` 2831-2833, insert's stack
reads 2885-2892, the gold note 3900) and g2.md (2.3, 2.7, 2.8, 4.3). All four were real.

1. **The need used a size the layout never holds, so a user size could cause give-way.** True:
   the leaf term of `gy__tneed` read `GY__FIXA`, the layout ranks with `GY__KFIX`. Fixed: new
   `GY__KNEED(p, c, d)` (2.2 code block): each child of an H/V container counts on its axis as
   max(its need, its `GY__KFIX` px); the leaf term is G2's (code sizes only). `GY__FIXA` is kept
   only for the divider gate and the capture. New "User sizes give way first" (2.2): when the user
   sizes don't fit even at 75 %, `udrop = 1` drops them from the need and the layout before
   give-way touches a code size. New field `udrop` (2.1, in speed's carry). Went to: section 0,
   the API comment of `gy_tile_user_lock`, 2.1, 2.2, 2.6, section 3 "Scaling", test 5e (new case:
   test 5b's state at a width where code sizes plus `MIN_W` fit at 100 % but `uw` does not:
   `fitz == 1`, `giveway == 1`, Log == round(300 x scale), Side == 200 px; plus a held user size
   too big for 75 %), test 19's text, section 8 (both size bullets). BSS +8 bytes (626,856; item
   18 of the list above still shows the old figure).
2. **A user pin moved a code-locked tile.** True: insert's `tab_of` and stack checks read
   `gy__sub_lock` through `GY__TLK` for every tile, and test 18 asserted that the tail decided
   Pin's place. This reverses the fifth review's P2 answer ("Loader order let a re-placed
   code-locked tile join a pinned stack"), which picked the other way and so broke section 0 and
   L1. Fixed: while insert places a tile with a code lock, its target reads (the `tab_of` check,
   the focused-leaf stack, the "any stack" loop, `gy__tile_can_split`) read code bits only, through
   `gy__sub_lockc` and `GY__PLOCK` (2.2 "A code-locked tile is placed as if no user lock
   existed"); new field `uplace` (2.1). The user's pin still holds against user actions and
   unlocked app tiles. Went to: section 0, the API comment, 2.1, 2.2, 2.4 step 7, 2.6, test 18
   (the loader, cut-tail and undo cases reversed: Pin joins Main's leaf with or without the tail
   and the tree part of the save is the same; Tool and unlocked Notes unchanged). If the user
   would rather have user pins win over code placement, that is a user decision; this spec now
   follows section 0 and the L1 rule.
3. **The loader's commit judged entries in the wrong scope.** True: "every other entry under that
   container" also hit entries in inner containers, so Side pinned at the root plus Main pinned
   in the Main/Log container did not round-trip. Fixed: 2.4 step 8 now uses the capture's own
   scope (each entry competes only in its nearest container on each axis, against that
   container's children, code sizes first); 2.3's capture says the same in so many words. Test 9
   gains "Two pins in nested containers" (save, load, save byte-equal, both widths unchanged, also
   through an undo).
4. **Check 12 contradicted g2.md.** True: g2.md 2.8 said checks 11 and 12 both count user locks.
   Fixed in g2.md itself: 2.8's last bullet and the `gy__tn_check` comment in 2.3 now say check 11
   counts user locks and check 12 reads code TABS only; g2.md 4.3's pointer is now "full.md 2.4
   step 8" and "per container" (was "step 5", "per split"). g2.md's own wave A section has a line
   for it. Here: 2.2's check 12 bullet and section 7 note (1) say it is done.

No new test rows (cases went into tests 5, 9 and 18), so section 4's row count stands. Size
(section 6): about +0.12 kB, now about +2.5 kB in all. One critic pass on this round is still
due before coding.

### P1 round 2 (2026-11-29)

Five P1s from Master Control's wave A review. Each was checked against guicy.h (the divider
loop's inline lock test at ~3097, `gy_tile_close` at 2975-2980) and g2.md (2.7 "Dividers" and
grow/shrink, 4.3). All five were real.

1. **The divider loop's inline lock test was not a `GY__FIXA` site.** True: `gy__may_div` only
   gives the message; the loop's "locked: no drag, no cursor" test clears `held` after
   `gy__button_logic` set it, and it read `gy__fix`. Fixed: it is a named `GY__FIXA` site for
   children i and i+1 (2.2 "The gates", 2.6). 2.5's "before `held` is set" now says the test
   clears `held` on the same frame, before the drag-begin line.
2. **The loader's commit dropped user sizes a live state keeps.** True: step 8 dropped every
   user size in a container with a code size, and the second of two user sizes, while 2.2 and
   tests 5b, 5e and 22 keep them live; undo and reload lost them for good. Fixed: step 8 only
   clears tiles that left the tree; no competitor rule on load (2.4 step 8). The capture's note
   (2.3), test 9's worst-case reload (now byte-equal), test 10's two-sizes line (both kept, the
   layout holds the first), the "Locked sizes competing" risk (section 8) and g2.md 4.3's
   full-build note were updated to match.
3. **Tail entries for closed pinned tiles.** True: the saver wrote every tile with user bits,
   the loader skipped those not in the tree. Fixed: the saver writes only tiles in a leaf not
   under a hider, in pre-order (2.4). New rule "A tile out of the tree holds no pin" (2.4): the
   app's `gy_tile_close` and undo's closed-set part 1 (2.3) clear the tile's user bits; the
   internal `gy__tile_remove` used by code placement does not; the insert wrapper clears them on
   "no room" (2.2). Section 3 says the app's close takes the pin down. Test 9 gains "A closed
   pinned tile" (pin Main, app closes it, save, load, save byte-equal).
4. **The undo legs of tests 9 and 18 never undid anything.** True: a grow on Log moves divider
   0 beside pinned Main, which `gy__may_div` refuses, and the load just before had cleared the
   ring. Fixed: both now use Alt+W on Log (unlocked), assert count == 1 before Alt+Backspace and
   count == 0 after, then the old asserts.
5. **`lock_msg[80]` was too short.** True: "Can't pin a tile inside tabs: " is 30 bytes, so 30 +
   63 + 1 = 94. Fixed: `[96]` in the FULL build (2.1, with every message's size), the carry's
   declaration and `speed_carry_fields`' sum likewise (2.1), and the `udrop` note's reference.
   Item 9 of the list above still shows the old `[80]`.

No new test rows. Size: no real change (a few clears and a saver test). One critic pass on this
round is still due before coding.

### Question 10 round (2026-11-29)

The user's answer to question 10 (QUESTIONS.md), passed on by Master Control: YES, a right-click
menu on a tile's title. Folded in as revision 12:

1. **The title menu** (new 2.7): rows Lock or Unlock, Close, Undo layout; Float is T4's to add
   (section 7). Each row runs the same function as its key at the same point in the frame
   (`gy__ulock_set`, the new `gy__uclose`, `gy__uundo`). Built only from today's popup machinery
   (`gy_context_begin`, `gy_menu_item`, `gy_context_end`, `gy_disable_begin`/`_end`, `gy__tip_draw`,
   guicy.h ~2304-2418), so it works before W2 and after W2's restyle (section 7 "w2").
2. **Code locks:** a row a code lock forbids (or the app's layout lock) is greyed with the hint
   "Locked by the app". Unlock shows only for the user's stored bits; undo never holds a code
   lock. So the menu never offers to unlock or undo a developer lock (2.7 table, tests 24b, 24e).
3. **Keys unchanged.** The Alt+W branch and every tile key are as before.
4. **Default build:** no menu; every addition is an `#ifdef` block (2.6), so the byte-equal gate
   (test 1) stands.
5. **Fields:** `umenu`, `umact`, `umenu_r` (24 bytes), in speed's carry in the FULL build (2.7).
6. **Tests:** two new rows, 24 `full_menu_rows` and 25 `full_menu_actions`, plus a menu scene in
   both speed audits (section 4). Rows: +26 (was +24). One new golden, `full_menu`.
7. **Size:** about +0.35 kB; the FULL build is now about +2.85 kB of code (section 6).

No sibling spec was edited. One critic pass on this round is still due before coding.

### Menu P1 round (2026-11-29)

Two P1s from Master Control on the title menu. Both were checked against guicy.h and were real.

1. **A pick moved the focus.** True: the leaf chrome's focus-on-press (guicy.h ~3157) is a raw
   rect test. It is not blocked by `block_prev`, as `gy__button_logic` is through `gy__mouse_in`
   (~1817). `gy_context_begin` (~2385) opens the box at the pointer, down over the tile's body.
   So the press on the Lock row set `tfocus` to Log, and test 25 failed on a correct build.
   Fixed the first way: in the FULL build the line skips a press inside last frame's popup
   block, through the new `gy__upop` (tested with `gy__at`, for speed). 2.6 lists it as one more
   `#ifdef` site. Test 25 gains the covered-Main, no-popup and combo cases.
2. **Unlock was live on a tile only a code lock held.** True: with every stored bit hidden,
   `GY__ULK == 0`, the title shows the code padlock (the pill needs `GY__ULK && !lock`), and the
   "off" leaves the tile as locked. Fixed: Unlock is live only when `GY__ULK(&tl[t]) != 0`;
   otherwise it is greyed with "Locked by the app". The run-time check repeats the test. Alt+L
   still clears the hidden stored bits. Test 24e now expects the greyed row, and gains the
   some-bits-hidden and stale-Unlock cases.

No new test rows (24 and 25 grow). Size: about +0.04 kB; the FULL build is about +2.89 kB of
code. No sibling spec was edited. One critic pass on this round is still due before coding.
