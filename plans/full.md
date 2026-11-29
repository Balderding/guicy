# Build spec: group "full" (GUICY_TILING_FULL: user locks and layout undo)

Status: spec only, no code changed. Source: PLAN-v2.md L1 (last deliverable bullet), research/tiling-locks-gpu.md
(ranks 3, 5 and the "no way back" pain point 2), guicy.h 0.5.0 as read on 2026-11-28.
Revision 9 (2026-11-29): the eighth review's P1 is answered at the end of this file (the seventh,
sixth, fifth, fourth, third, second and first reviews' answers are kept there).

## 0. What gets built, in one paragraph

Under the compile switch `GUICY_TILING_FULL` (off by default) two things arrive. (a) **User locks:**
when the app calls `gy_allow_user_lock(1)`, Alt+L on the focused tile pins it for the user: it can't
be moved, resized, closed or stacked onto by the user until Alt+L again, or until the user's reset key
(Alt+Shift+Backspace), which puts back the code layout and with it clears every user lock (one undo
step brings both back). A user lock only adds bits the code lock left free; it never touches a
developer (code) lock, and wherever a user size and a code size compete, the code size wins. User
locks are saved in the layout line; code locks never are. (b) **Layout undo:** every user layout
change pushes the line from before it, together with the set of tiles the user had closed, into a
ring of 16; Alt+Backspace loads the newest one back. Both go through the L1 gate: `gy_layout_lock(1)`
refuses both, and an undone line is loaded by the same loader that puts every code-locked tile back
on its rule place. The default build is the same program as today (`guicy.o` byte-equal is the
target; 2.6 says what counts if the compiler breaks byte equality).

## 1. Public API (guicy.h, after `gy_tiles_reset`, inside `#ifdef GUICY_TILING_FULL`)

```c
#ifdef GUICY_TILING_FULL
/* the bits a user lock sets: the user can't move, resize, close or float the tile, and no tab joins
   its stack. A user lock only adds what the tile's code lock leaves free, no user action ever clears
   a code lock, and a code size always wins over a user size. */
#define GY_LOCK_USER (GY_LOCK_MOVE | GY_LOCK_SIZE | GY_LOCK_CLOSE | GY_LOCK_FLOAT | GY_LOCK_TABS)

/* a buffer this big always holds gy_tiles_save's line once user locks are in it (a line with
   user locks can be up to 63 bytes longer per locked tile than one without; 36864 once G2's
   64 tiles and escaped names are in, see 2.1) */
#define GY_TILES_LINE 4096       /* with G2 in, G2's 36864 stands here instead (2.1, g2.md 2.1
                                    "The public define"); this block is its only home */

/* 1: the user may lock and unlock tiles (Alt+L on the focused tile; your own menu through
   gy_tile_user_lock). 0 (the default): Alt+L is not a tile key (the app gets it), every user lock
   is cleared, and lines load without their user locks. Call gy_allow_user_lock(1) before
   gy_tiles_load, or the line's user locks are dropped. It may be the very first GUICy call (it
   sets GUICy up itself); gy_shutdown forgets it. */
void gy_allow_user_lock(int on);

/* the user's lock on a tile, as from your own menu: on 1 locks, 0 unlocks. Works like Alt+L and
   through the same gate. Returns 1 when it changed something, 0 when refused or not allowed
   (gy_allow_user_lock(0), gy_layout_lock(1), no such open tile, nothing left to lock, a drag held).
   The lock is on the tile, but the gate works per stack: while one tab of a stack is locked, every
   tab in that stack stays where it is, no tab joins it and the stack's dividers hold. Only the
   locked tab shows the padlock. The reset key and gy_tiles_reset clear every user lock. */
int  gy_tile_user_lock(const char *name, int on);

/* the locks in force on a tile: returns its code lock (GY_LOCK_*); *user, when not NULL, gets
   the user's own bits (never a bit the code lock already holds). -1 for a tile GUICy has never seen. */
int  gy_tile_locks(const char *name, int *user);

/* one step back (Alt+Backspace): the layout before the last change the user made. Returns 1 when a
   step was undone, 0 when there is none, the layout is locked, or a drag is held. */
int  gy_layout_undo(void);
int  gy_layout_undo_count(void);              /* the steps that can be undone, 0..16 */
#endif
```

Notes for the doc block above `GY_LOCK_MOVE`: add one sentence, "With GUICY_TILING_FULL the user may
add locks of their own (gy_allow_user_lock); they never weaken yours." README gets the same line, the
two keys in the key table (with "default" beside each, since both can be rebound), and one sentence
beside `gy_tiles_save`: "With GUICY_TILING_FULL save into a buffer of GY_TILES_LINE bytes; a smaller
one can return 0 once the user has locked tiles." And beside `gy_tiles_load`: "Call
gy_allow_user_lock(1) before gy_tiles_load, or the line's user locks are dropped." `GY_LOCK_FLOAT` in the user set does nothing until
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
  axis; 0 = that axis free).
- tile actions enum (line ~511): `GY__TA_LOCK, GY__TA_UNDO` go after `GY__TA_RESET`, before
  `GY__TA_COUNT`, under the switch. `gy__tkey_names` gets `"lock", "undo"` under the switch;
  `gy__tile_keys_default` gets `A | 'L', A | GY_KEY_BACK`. The clash check
  (`gy__tile_clash_check`, ~2675) loops to `GY__TA_COUNT` already, so an app that owns Alt+L or
  Alt+Backspace turns them off with today's banner, with one change inside the FULL switch: the
  action loop skips `GY__TA_LOCK` while `!user_lock_ok` (`#ifdef GUICY_TILING_FULL if (a ==
  GY__TA_LOCK && !gy__c.user_lock_ok) continue; #endif`), because Alt+L is then the app's key and
  no banner is due. `gy_allow_user_lock(1)` runs `gy__tile_clash_check()` itself, so an app that
  owns Alt+L and then allows user locks gets the banner at that moment, and the lock key is off.
- the context, tiling block (line ~654), under the switch:
  `int user_lock_ok;` (gy_allow_user_lock);
  `char uring[16][GY__ULINE]; uint32_t uclosed[16]; int uring_at, uring_n;` (`#define GY__ULINE
  GY_TILES_LINE`);
  `char ubefore[GY__ULINE]; uint32_t ubefore_closed; int ubefore_ok;` (the line and the user-closed
  set at the start of the current user action);
  `int udiv;` (the divider node whose drag is open as an undo step, -1 none; `udiv = -1` set in
  `gy__init` beside `tdrag = -1`). Revision 3's `uratio0` is gone: the end of a divider drag now
  compares the saved lines (2.5), not the ratio.
  BSS: 16 x 4096 + 4096 + 16 x 4 + about 20 bytes = about 69,716 bytes (zeroed static data, not exe
  bytes). Not counted there: the 4,096-byte stack buffer in `gy__uend` and `gy__uundo` (2.3) and the
  512-byte entry list in the loader (2.4), both on the stack only while they run. With G2 in
  (`GY_TILES_LINE` 36864, below): 17 x 36864 = about 627 KB of BSS (plus the 16 masks of 8 bytes),
  36 KB on the stack in each of `gy__uend` and `gy__uundo`, and a 1,024-byte entry list.
- `lock_msg[48]` stays `[48]` in the default build and becomes `[64]` only under the switch
  ("Locked by you: " + a 39-byte name; "Code layout (Ctrl+Alt+Shift+Backspace to undo)" is 47), with
  one `#ifdef` on the field. So the default `gy__c` layout and every field offset stay as today.
- The user-closed set is a 32-bit mask over tile indices (`GY__TILEMAX` is 32; tile indices never
  move, `gy__tile_add` only appends): bit t is set when `tl[t].hidden && !tl[t].app_closed`. G2
  (64 tiles) must make it `uint64_t`.

Line bound (worst case, the format's own numbers): 32 single-tab leaves with 39-byte names are
32 x 41 (`[name]`) = 1,312 bytes, plus 31 splits x 9 (`H0.300(` `,` `)`) = 279, so about 1.6 kB of
tree. The tail is `;u=` plus per tile `1f,16384.000,16384.000,<39-byte name>|` = 63 bytes, so
3 + 32 x 63 - 1 = 2,018 bytes. Worst line about 3.6 kB; stacks only make it shorter (fewer splits
and brackets, the same tail). 4096 holds it with about 470 bytes to spare; test 9 builds it. If a
line ever does not fit, the ring is cleared (2.3, both in `gy__ubegin` and `gy__upush`), so undo
never skips over a gap. **With G2 the number is G2's.** g2.md owns the line bound (g2.md 2.4, "With
full's tail", and its section 6): 64 tiles with 63-byte names written escaped give a worst full-build
gy2 line of 34,690 bytes. So once G2 is in, `GY_TILES_LINE` is 36864 and the loader's limit is the
same number: `#define GY__LINE_MAX GY_TILES_LINE` under `GUICY_TILING_FULL` (g2.md 2.1). **One rule
for where it lives:** `GY_TILES_LINE` is defined only in section 1's public block (inside
`#ifndef GUICY_H`, guicy.h:31-312, right after `gy_tiles_reset` at guicy.h:240), never in the
implementation half (`#ifdef GUICY_IMPLEMENTATION`, guicy.h:315), because apps size their save
buffer with it. Without G2 it is 4096. With G2 it is 36864, written by g2.md 2.1 "The public
define" (`#ifndef GY_TILES_LINE` / `#define GY_TILES_LINE 36864` in this same block). If full
lands first, G2 replaces full's 4096 there. If G2 lands first, full keeps G2's define in that block
and adds no second one. G2's `#if GY_TILES_LINE < 36864` / `#error` in its internal limits block
is only a guard; `GY__LINE_MAX` stays G2's internal line. At 8192 (this spec's old text) the saver would
return 0 on a line the loader accepts, and the ring would be cleared on every action.

### 2.2 The gate: every read of a tile's lock goes through `GY__TLK`; code sizes rank first

Change these existing sites from `.lock` to `GY__TLK(p)` (the default build compiles them as today):
- `gy__sub_lock` (the leaf loop), so `gy__may`, `gy__tiles_fit`, `gy__tile_can_split` and the
  padlock all see user locks. Because it ORs every tab, a user lock on one tab holds the whole stack
  (stated in the API comment).
- `gy__tile_insert` (the two `GY_LOCK_TABS` reads in the fallbacks at guicy.h:2887, the focused
  leaf, and 2892, any stack with room, both through `gy__sub_lock`, plus the new tile's own
  `.lock & GY_LOCK_TABS` at 2887), `gy__tile_keys` close (`GY__TA_CLOSE`, ~3071), the tab
  drag start in `gy__tile_chrome` (`tl->lock & GY_LOCK_MOVE`, ~3151), the tab drop
  (`gy__c.tl[gy__c.tdrag].lock`, ~3174).
- The padlock test in the title loop (~3147): `lk = GY__TLK(tl) || layout_lock`.

**Sizes: a code size always beats a user size.** `gy__fix` stays exactly as today (it reads
`tl->lock & GY_LOCK_SIZE` and `rw`/`rh`: code sizes only). The FULL build adds, after it:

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
    return t->dir == dir ? 0 : gy__maxf(gy__fixu(t->a, dir), gy__fixu(t->b, dir));
}
/* any locked size, code or user: for the gate, the px need and the capture */
static float gy__fixa(int n, int dir) { return gy__maxf(gy__fix(n, dir), gy__fixu(n, dir)); }
#define GY__FIXA gy__fixa
#else
#define GY__FIXA gy__fix
#endif
```

`uw`/`uh` are named only inside the switch, so the default build never sees them. Sites:
- `gy__tlayout` (~2795) gets one block under the switch after today's line:
  ```c
  fa = gy__fix(t->a, t->dir); fb = fa > 0 ? 0 : gy__fix(t->b, t->dir);   /* today: code sizes */
  #ifdef GUICY_TILING_FULL
  if (fa <= 0 && fb <= 0) { fa = gy__fixu(t->a, t->dir); fb = fa > 0 ? 0 : gy__fixu(t->b, t->dir); }
  #endif
  ```
  So on every split the code sizes are ranked first: if either side holds a code size, that one is
  used (today's "first side wins" between two code sizes), and a user size is used only when neither
  side holds a code size (then "first side wins" between two user sizes). A user size that loses is
  kept in `uw`/`uh` (and in the line) but not held; it holds again as soon as the code size leaves
  (the app drops the rule's SIZE, or the tree changes). On one tile the two never compete: when the
  code lock holds SIZE, `GY__ULK` masks the user SIZE bit away.
- `gy__may_ratio` (~2759), the divider lock check (~3097), `gy__tneed` (~2766) and `gy__ucapture`
  use `GY__FIXA` (any locked size refuses a divider move, counts in the px need, and is a competitor
  for a capture). `gy__tneed` therefore counts a losing user size like today's losing code size
  (both sides of a split are summed): the too-small zoom may come one 5 % step early in that rare
  case, never late. Stated in section 8.

Do NOT change: `gy_tile_rule` (writes the code lock), `gy__fix` itself, and the re-place loop's
condition in the loader (~3316, it re-places only code-locked tiles: user-locked tiles stay where
the line puts them, because the line is the user's own).

**Placement next to a user lock** comes from `GY_LOCK_TABS` in the user set. Today's fallbacks
already skip such a leaf through `gy__sub_lock`: the focused-leaf tab (guicy.h:2887) and "any stack
with room" (2892) both test `GY_LOCK_TABS | GY_LOCK_SPLIT`, and `gy__tile_can_split` (2833) refuses a
MOVE leaf. The `tab_of` branch does not. It is guicy.h:2872-2874,
`if (T->tab_of[0]) { int o = ..., ol = ...; if (ol >= 0 && gy__c.tn[ol].ntabs < GY__TABS) { ...
tabs[ntabs++] = t; return; } }`. It runs before the side rule and the fallbacks and reads no lock at
all. So the FULL build adds one line inside that block, between the `int o, ol` line and the `if`:
```c
#ifdef GUICY_TILING_FULL
            if (ol >= 0) { int k, u = 0; for (k = 0; k < gy__c.tn[ol].ntabs; k++) u |= GY__ULK(&gy__c.tl[gy__c.tn[ol].tabs[k]]); if (u & GY_LOCK_TABS) ol = -1; }
#endif
```
`ol` is a leaf (`gy__tile_leaf`), so the loop is the leaf part of `gy__sub_lock` with user bits
only. With `ol = -1` the tile goes on to its side rule and the fallbacks, as a `tab_of` naming a
closed tile does today. **Code TABS locks are not changed.** Today a leaf whose code lock holds TABS
still takes a `tab_of` tile (the branch reads no lock). It still does in the FULL build, because
the line reads `GY__ULK`, never `.lock`. So the FULL build changes placement only when a user lock
is in force, and `full_neutral` (no user locks) runs today's branch. This holds only without T4:
plans/t4w5.md (default build) makes the same branch honour code TABS too
(`gy__sub_lock(ol) & GY_LOCK_TABS`, to match guicy.h 227 'no tab joins its stack'). With T4 in,
a code-TABS leaf takes no `tab_of` tile in any build; full's user-bit line then stays as written
and is harmless (T4's check through `gy__sub_lock` already covers code bits). No existing test uses `tab_of`
(no `tab_of` in `tests/gytest.c` or `tests/*.inc`), so nothing depends on it either way.
So a new app tile never lands in the user's pinned stack, by rule or fallback:
it splits another leaf, stacks in another stack, or wraps the root as today, and as today reports
"no room" when nothing is left. A tile with a `side` rule wraps the root as today (that never enters
the locked leaf). The user likewise can't drop another tile's title onto the middle of a pinned
leaf: the drop calls `gy__may(n, GY_LOCK_TABS | GY_LOCK_SPLIT)`, refused with "Locked: <name>". And
a tab can't be dragged out of a pinned stack (the drag start asks `gy__may(n, GY_LOCK_TABS)` for a
multi-tab leaf).

### 2.3 New internal functions (all `GY__SMALL`, under the switch)

- `static uint32_t gy__uclosed_now(void)`: the user-closed mask (2.1).
- `static int gy__udrag(void)`: a drag is held: `tdrag >= 0 || udiv >= 0 || (gy__c.down[0] &&
  gy__c.active - 0x7D1Du < GY__TNODES)`. The last term is only a safety net for an app call made
  while a divider holds `active` but `udiv` is not yet set. It does not cover tile keys on the
  press frame: `gy__tile_chrome` calls `gy__tile_keys()` (guicy.h:3090) before the divider loop,
  and `active` is set only inside that loop by `gy__button_logic` (guicy.h:1828). So on the very
  press frame of a divider or title drag the keys run with no drag yet: `udiv == -1`, `tdrag == -1`
  and `active == 0` (cleared on the last release, guicy.h:3935). **A key on the press frame is
  therefore not refused.** It is applied as its own step, begun and pushed in full, before the
  drag's `gy__ubegin` runs later in the same frame, so the drag's before-line is never
  overwritten. From the next frame on, `udiv` or `tdrag` is set and keys are refused.
- `static void gy__ubegin(void)`: `ubefore_ok = gy_tiles_save(ubefore, GY__ULINE); ubefore_closed =
  gy__uclosed_now()`. If the save fails (a line too long, 2.1), clear the ring (`uring_n = 0`)
  there: the action that follows can't become a step, so nothing older may be undone over it.
- `static void gy__uend(void)`: if `ubefore_ok`, save the line now into `char now[GY__ULINE]` on the
  stack (4,096 bytes, not in the BSS figure); if it differs from `ubefore` or the closed mask
  differs from `ubefore_closed`, `gy__upush(ubefore, ubefore_closed)`. Clears `ubefore_ok`, so a
  second call for the same action is a no-op. Called only where an action was actually applied
  (see 2.5). Costs two saves of about 2 kB, only on frames with a tile action; never on an idle or
  plain frame. A frame over 4 kB makes the MinGW target emit a `___chkstk_ms` probe, which both
  clang's and gcc's runtime libraries provide; if a build ever fails to link it, the buffer moves
  into the context instead (BSS +4,096, stated in BENCH.md).
- `static void gy__ucancel(void)`: `ubefore_ok = 0`. Called on every way a user action ends without
  being applied, and at the start of `gy__tiles_apply` and `gy__uundo`, so a stale before-line can
  never be pushed over a different layout.
- `static void gy__upush(const char *line, uint32_t closed)`: copy into `uring[uring_at]` and
  `uclosed[uring_at]`, `uring_at = (uring_at + 1) & 15`, `uring_n = min(uring_n + 1, 16)`. A line of
  `GY__ULINE` or more bytes: clear the ring instead.
- `static int gy__ucapture(gy__tile *tl, int leaf)`: the user SIZE axes for the tile. For each axis d
  (H, V) walk up from the leaf to the nearest ancestor p with `p.dir == d`. The axis is taken only if
  `GY__FIXA(p.a, d) == 0 && GY__FIXA(p.b, d) == 0` before the lock (no other locked size, code or
  user, competes on that split); then `uw` (or `uh`) = the leaf's px size on d / `(gy__c.scale *
  giveway)`, the same factor `gy__tlayout` uses. `gy__c.scale` already includes the fit zoom `fitz`
  (GUICy's own 75 % zoom when the window is too small), so a size captured while that zoom is active
  is divided by the zoomed factor and comes out as the 100 % DIP size; nothing divides by `fitz` a
  second time. No ancestor on d, or a competitor: that axis stays 0. SIZE goes into `ulock` only if
  `uw > 0 || uh > 0`.
- `static int gy__ulock_set(int t, int on)`: the one place that changes `ulock`. Returns 0 with no
  change when `!user_lock_ok` (no message: the key is then the app's, 2.5), or the tile has no leaf
  (closed or never opened: no message, the API caller sees 0; Alt+L always acts on an open tile).
  Refuses through `gy__refuse` when `layout_lock` ("Locked: the layout"), or (on) the free bits
  `GY_LOCK_USER & ~lock` are 0 ("Locked: <name>"). Refuses with "Let go of the drag first" when
  `gy__udrag()`. On: `ulock = free bits` (SIZE only if `gy__ucapture` took an axis), message
  "Locked by you: <name>". Off: runs whenever the stored `ulock != 0` (not only when `GY__ULK != 0`):
  `ulock = 0, uw = uh = 0`, message "Unlocked: <name>". So stored bits that a later code lock now
  hides completely can still be taken down by the user (Alt+L toggles on the stored value, below),
  and they do not come back by surprise when the app drops that code lock. Such an "off" changes no
  saved line (hidden bits are never written to the tail), so `gy__uend` pushes nothing for it; it is
  not an undo step. Code bits are never read for writing here. Wrapped in `gy__ubegin` / `gy__uend`,
  so a lock is one undo step. **`gy__ubegin` runs only after every refusal check** (allow flag, no
  leaf, layout lock, no free bits, `gy__udrag()`), right before `ulock` is written; `gy__uend`
  follows the write. A refused call never calls `gy__ubegin`, so a `gy_tile_user_lock` from the
  app during a held title drag can't overwrite or cancel the drag's before-line, and the drop stays
  one step.
- `static void gy__uclear_all(void)`: `ulock = uw = uh = 0` on every tile. Used by the reset key,
  `gy_tiles_reset`, `gy_allow_user_lock(0)` and the start of `gy__tiles_apply`.
- `static int gy__tkey_text(int a, char *out, int cap)`: the binding of tile action a as the keys
  line writes it (`Alt+Backspace`), the same lookup as `gy_tile_keys_save` (`gy__key_codes` /
  `gy__key_names`, modifiers in the same order); returns 0 for an unbound action. Under the switch
  only; `gy_tile_keys_save` is not changed (default build untouched).
- `static int gy__uundo(void)`: refuse when `layout_lock` (`gy__refuse(-1)`, "Locked: the layout").
  Refuse while `gy__udrag()`: message "Let go of the drag first", return 0; the drag goes on
  unchanged. Ring empty (`uring_n == 0`): message "Nothing to undo", return 0. Otherwise
  `gy__ucancel()`, then pop the newest entry: `i = (uring_at - 1) & 15`, copy `uring[i]` into a
  4,096-byte stack buffer and take `m = uclosed[i]`, then `uring_at = i` and `uring_n--` (so the
  next push overwrites slot i, and the slot before it is the next pop). When `tfocus >= 0`, remember the
  focused tile's name (`tn[tfocus].tabs[active]`). When `tfocus < 0` (an empty tree: the last
  Alt+W emptied it, guicy.h ~2936, and a `tn[-1]` read has no guard) remember none. Then call
  `gy__tiles_apply(buffer)` (below), then the closed-set step with `m`, then focus the remembered
  tile again if there is one and it is still in the tree; otherwise focus stays where the apply put
  it, `gy__first_leaf(troot)` (guicy.h:3310). Then `gy__tlayout(troot, ...)` only when `troot >= 0`, and
  `passes >= 1`. The guard is needed: part 1 below can remove every tile (the app closed all the
  tiles of the popped line after the snapshot), which leaves `troot == -1` and `tfocus == -1`
  (`gy__tile_remove`, guicy.h ~2939), and `gy__tlayout(n)` starts `gy__tnode *t = &gy__c.tn[n];
  t->r = r;` with no `n < 0` check (guicy.h ~2789). Does not push (no redo in this
  group). The copy keeps the line safe even if a later change lets the apply touch the ring.
  The closed-set step has two parts, in this order:
  1. For every tile t below `ntl` that IS in the tree after the apply and has `app_closed` set:
     `gy__tile_remove(t); hidden = 1`. (`gy__tload` sets `hidden = 0` on every tile it places, so a
     tile the app closed after the snapshot but that the line holds would otherwise come back; an
     undo never reopens a tile the app closed.)
  2. For every tile t below `ntl` that is NOT in the tree after the apply: `app_closed` set: stays
     hidden; bit t set in the popped mask: `hidden = 1` (the user had it closed then, so it stays
     closed); otherwise `hidden = 0` (a tile the app opened after the snapshot, or one the user
     closed after it that the line does not hold: it comes back by its rule through
     `gy__tile_ensure` at its next `gy_tile`, as today).
  This is what fixes the case "Alt+W on Log, reset, undo": the step before the reset holds the line
  without Log and a mask with Log's bit, so Log stays closed and the line is that step's line.
- `static int gy__tiles_apply(const char *line)`: today's `gy_tiles_load` body, shared by undo and
  the app (2.6 gives the exact form that keeps the default build's code as today). Its first line
  stays today's `if (!gy__init() || !line || !*line) return 0;`. Only after that line, under the
  switch, comes the FULL prologue: `gy__ucancel()`, `udiv = -1` (the node it named is gone) and
  `gy__uclear_all()` (2.4). So `gy_tiles_load("")` or `gy_tiles_load(NULL)` (an empty ini value)
  changes nothing at all: no user lock is cleared, the tree and the ring stay. A broken line (the
  tree read fails) runs the prologue, then today's "start empty" branch: the user locks go with the
  tree, which is right, because nothing is left for them to sit on.
  `gy_tiles_load` = the wrapper in 2.6: an empty or NULL line returns 0 and clears nothing; any other
  line is applied and then clears the ring, also when it was broken (the layout was replaced by an
  empty one: an app load, good or broken, is a new start). A title drag held across an app load
  keeps going as today; its drop then has no before-line and is not an undo step (rare, and the
  app's load has just cleared the ring anyway).

### 2.4 The saved line: a tail for user locks

Today's format is unchanged. Only when at least one tile has user bits (`GY__ULK != 0`),
`gy_tiles_save` appends:

```
;u=<flags hex>,<uw>,<uh>,<name>|<flags hex>,<uw>,<uh>,<name>...
H0.300([Side],[Main|Log]);u=1f,512.000,0.000,Main
```

The flags written are `GY__ULK(t)` (never a code bit). `uw`/`uh` with `%.3f` as the ratios are. The
name is last, so a name with commas reads right; names can't hold `|` already (the tree uses it).
With no user locks the line is byte-equal to today, so every existing golden and test line stays
equal. Today's loader stops after the tree and ignores the rest, so a new line also loads in an old
build (without its user locks). With the tail a line can be up to 63 bytes per locked tile longer,
so an app's save buffer must be `GY_TILES_LINE` bytes (section 1); a smaller buffer gets
`gy_tiles_save() == 0` as today when a line doesn't fit. Every new test saves into
`char[GY_TILES_LINE]`.

Loader order (`gy__tiles_apply`), so the same line always gives the same tree whatever came before,
and the line's own user locks are in force while the code-locked tiles are put back:
1. Today's `if (!gy__init() || !line || !*line) return 0;`, then the FULL prologue (2.3):
   `gy__ucancel()`, `udiv = -1`, `gy__uclear_all()`. No user lock left over from before the load
   is seen by anything below.
2. Today's tree read (`gy__tload`), unchanged. It leaves `s` just after the tree.
3. The tail, read into a list on the stack before the re-place (one `#ifdef` block between
   `gy__c.tloaded = 1;` and today's re-place block): if `s` starts with `;u=` and `user_lock_ok`,
   read entries up to `GY__TILEMAX` into `struct { int t, flags; float uw, uh; } e[GY__TILEMAX]`
   (32 entries, 512 bytes today; 64 entries, 1,024 bytes once G2 raises `GY__TILEMAX`). Each name
   is looked up with `gy__tile_find(gy__hash(name, 0x711E))`, never `gy__tile_add` (the tree
   reader's call): a name GUICy has no tile for is skipped, so a hostile tail can never create tile
   slots (`ntl` is unchanged by the tail; test 10 checks it). A tile found but not in the tree after
   step 2 (`gy__tile_leaf(t) < 0`, a closed tile) is skipped too; a tile named twice keeps the
   first. Flags `& GY_LOCK_USER & ~code lock`; `uw`, `uh` through `gy__atof`, a non-number or a
   value outside [0, 16384] DIPs makes that axis 0, and SIZE is dropped when both axes are 0. Then
   the list is applied: `ulock`, `uw`, `uh` are written on those tiles now.
4. Today's code-lock re-place loop (guicy.h:3315-3317), unchanged. Because step 3 ran first, the
   line's user locks are in force when it calls `gy__tile_insert`. The `tab_of` branch's FULL-only
   user-TABS line (2.2) and the fallbacks' `gy__sub_lock` (through `GY__TLK`) skip a leaf the user
   pinned with TABS, and `gy__tile_can_split` refuses one pinned with MOVE.
   A code-locked tile whose `tab_of` names a pinned tile therefore lands elsewhere, exactly as it
   does for an app open (2.2); no tab joins a pinned stack through a load or an undo (test 18).
5. Commit: for each list entry whose tile is no longer in the tree (its own re-place found no room;
   a user-locked tile is only re-placed when it also holds a code lock), `ulock = uw = uh = 0`.
   Then the competitor rule of `gy__ucapture`, on the final tree, in tree order: on each split the
   first locked size found keeps the axis, a code size on the split always counts as found first,
   so a hand-edited line can't make two locked sizes fight; an entry that loses both axes loses
   SIZE. This step only takes user bits away, so it can't change where step 4 put anything; the
   tree is still a function of the line alone (the SIZE bits step 5 drops were already the line's).
Any other tail is ignored as today. A broken tail never fails the load. Tiles not named keep
`ulock = 0` from step 1 (a loaded line is the whole user state).
After the G2 line format (`gy2:v<n>:`) lands, the same `;u=` tail goes at the end of that line.

### 2.5 Hooks in the existing input code

- `gy__tile_keys`: before `gy__take_key`, skip `GY__TA_LOCK` when `!user_lock_ok` (the key is then
  the app's). **While `gy__udrag()`, every layout-changing tile key is refused**: swap, grow,
  shrink, flip, close, reset, lock and undo are eaten with "Let go of the drag first" and change
  nothing (no `gy__ubegin`, so the drag's own before-line is never overwritten). Focus moves, zoom
  and next tab still work as today (not undo steps, and they never touch `ubefore`). A key on the
  very frame the button goes up is still refused (the drag closes after the keys run); the user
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
- `gy__tile_chrome`, dividers. **A press can nudge the divider (today's behaviour, kept).** On the
  press frame `held` is already true (`gy__button_logic` sets `active` on `pressed[0]`), so today's
  code (guicy.h ~3105) sets the ratio from the pointer on that frame: `(mx - t->r.x) / t->r.w`. It
  divides by the whole node width, while `gy__tlayout` lays out `aw = avail * ratio` with `avail =
  r.w - split`; a press in the middle of the divider gives `(aw + split/2) / r.w`, which equals the
  old ratio only in lucky cases (ratio 0.5 with an even `avail`). So a press with no movement can
  move the divider by up to `split/2` px and change the `%.3f` text. The FULL build does not change
  this (keeping a grab offset would move every existing divider-drag test's end position by up to
  `split/2` px and break `full_neutral`); instead the step rule follows the saved line: **a press
  is an undo step exactly when the saved line changed**, like every other action.
  A drag opens as an undo step on its first held frame (the press frame):
  `if (held && udiv != n) { gy__ubegin(); udiv = n; }`, placed before the ratio is changed.
  **End of a divider drag**, after the divider loop: `if (udiv >= 0 && !gy__c.down[0])` (the button
  is up: a release, or a lost button with no release message; `held` is not used, because
  `gy__c.active` is cleared only on `released[0]`, guicy.h:3935, and stays set after a lost button):
  `tn[udiv].used` -> `gy__uend()` (it compares the saved lines and the closed mask, so it pushes
  exactly when the drag, or the press alone, changed the line), else -> `gy__ucancel()`; then
  `if (gy__c.active == 0x7D1Du + udiv) gy__c.active = 0;` and `udiv = -1`. If `tn[udiv]` is gone
  mid-drag (only an app load can do that, and it sets `udiv = -1` itself) nothing is pushed. So one
  drag is one step, a press that leaves the saved line equal pushes nothing, a drag cut off by a
  lost button that did change the line is one step like a released one (the layout did change, by
  the user), and no stale before-line or stuck `active` is left. A locked divider never starts a
  step (it is refused before `held` is set).
  **Double-click to the middle**, in this order on the second press's frame: `held` is true there
  too (the second press sets `active` like the first), so the drag-begin line above runs first and
  opens the step (`gy__ubegin`, `udiv = n`); the double-click branch does not call `gy__ubegin`
  again. It sets `ratio = 0.5f` and `active = 0` as today, then calls `gy__uend()`, which pushes if
  the line changed and clears `ubefore_ok`. `udiv` stays `n` until the button goes up; the end of
  the drag then calls `gy__uend()`, a no-op because `ubefore_ok` is already 0, and clears `udiv`.
  Until the button goes up `gy__udrag()` is true (`udiv >= 0`), so layout keys are refused ("Let go
  of the drag first") for those frames. A double-click is two presses: the first one is an ordinary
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
  `passes >= 1`; the ring stays (its lines will load without their user locks).
  Order for apps (section 1 and README): call `gy_allow_user_lock(1)` before `gy_tiles_load`, or the
  line's user locks are dropped; test 9 checks both orders. `gy_shutdown` zeroes the context and
  with it the flag, so an app that shuts down and starts again calls it again.

### 2.6 Keeping the default build's code as today

- `gy__fix`, `gy_tile_keys_save`, `gy_tile_keys_load` and the re-place loop are not touched.
- `GY__TLK(p)` is `((p)->lock | 0)` without the switch, the same expression as today's `p->lock`.
  Sites that index (`gy__c.tl[gy__c.tdrag].lock`) take `GY__TLK(&gy__c.tl[gy__c.tdrag])`.
- `GY__FIXA` is `gy__fix` without the switch, so the four sites call what they call today.
- `gy_tiles_load` keeps its body in place under one name macro:
  ```c
  #ifdef GUICY_TILING_FULL
  static int gy__tiles_apply(const char *line);
  int gy_tiles_load(const char *line) {
      int r;
      if (!gy__init() || !line || !*line) return 0;          /* an empty ini value: nothing changes */
      r = gy__tiles_apply(line);
      gy__c.uring_n = gy__c.uring_at = 0;                    /* good or broken, an app load is a new start */
      return r;
  }
  #define GY__TLOAD_FN static int gy__tiles_apply
  #else
  #define GY__TLOAD_FN int gy_tiles_load
  #endif
  GY__SMALL GY__TLOAD_FN(const char *line) { /* today's body; the FULL blocks inside #ifdef */ }
  ```
  so the default build compiles the same function under the same name, not a split one.
- `gy__tile_clash_check` gains one line inside `#ifdef GUICY_TILING_FULL` in its action loop
  (2.1); the default build compiles the loop as today.
- The reset branch's layout-lock refusal (2.5) is one line inside `#ifdef GUICY_TILING_FULL`; the
  default build's reset branch is today's.
- The `tab_of` branch's user-TABS line (2.2) is one line inside `#ifdef GUICY_TILING_FULL`; the
  default build's `gy__tile_insert` is today's.
- All other additions are whole blocks inside `#ifdef GUICY_TILING_FULL`.

Gate (test 1): `guicy.o` byte-equal (`cmp` of the default build's object against today's). If clang
-O2 still gives a different object for a change that is code-free in the default build (a
different symbol order, an alignment pad), the gate falls back to all of: `.text` size equal to
today's (`size`), `objdump -d` of each function equal except for addresses, every default golden and
`--old-theme` hash equal, 69 + 5 tests passing. BENCH.md says which form passed.

## 3. Interactions

- **Locks / L1 finality.** No path writes `.lock` except `gy_tile_rule`. `ulock` is masked with
  `~lock` on every write (key, API, loader) and again on every read (`GY__ULK`), because
  `gy_tile_rule` may add code bits later. Sizes: a code size beats a user size on every split
  (`gy__tlayout`, 2.2), so a code size set after the user's lock, or reached by a later tree change,
  always holds. `gy_layout_lock(1)` refuses Alt+L, the API, the reset key and undo (the reset-key
  refusal is new and FULL-only: today's reset key is not refused, see 2.5). Undo loads
  through the loader, which clears user locks, then re-places every code-locked tile by its rule, so
  an old ring line can't move a code-locked tile (even one locked after the line was saved). Code
  locks are never written to the line.
- **The user's own lock vs the gate.** A user-locked tile refuses user moves, sizes, closes and
  stacking with the usual "Locked: <name>", exactly as a code lock, until Alt+L on it again or the
  reset key (which clears every user lock, one undo step; see 2.5). A lock on one tab holds its whole
  stack (the gate is per leaf); only that tab shows the padlock. The app's own calls still work on
  it (the app has the power; only the user is held), with one placement rule: a new app tile never
  stacks into a user-locked leaf, by fallback or by `tab_of` (TABS in the user set, 2.2). Undo may
  change a user lock, because each lock or unlock is its own step on the history (undo steps back
  over the lock first).
- **Scaling (D1).** `uw`/`uh` are DIPs, captured with the layout's own factor (scale x giveway, where
  scale already includes the fit zoom) and applied through `gy__fixu` x `gy__c.scale`, like rule
  sizes. The too-small-screen zoom and the give-way rule treat user SIZE locks like code ones (they
  enter `gy__tiles_fit` via `gy__sub_lock` and `gy__tneed` via `GY__FIXA`). Nothing new in px.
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
- **Idle.** No timer, no per-frame work. The only animation is the existing 2 s message
  (`gy_animate(2000)`), then frames stop. The ring is touched only inside input frames.
- **Hot path.** Nothing added to pixel kernels or to plain frames; `gy__sub_lock` gains one AND/OR per
  tab, only in tiling code; `gy__tlayout` gains one `gy__fixu` walk per split only when neither side
  has a code size (tiling code, layout frames only); the divider loop gains one compare per frame
  while tiles exist.

## 4. Build changes

- `build.cmd`: one more line after gytest: `clang ... -DGUICY_TESTS -DGUICY_TILING_FULL -o
  build\gytest_full.exe tests\gytest.c ...`, and `build\guicy_full.o` beside `build\guicy.o` (for the kB
  number). `build.cmd examples` adds one gcc `-Werror` build of `hello.c` with `-DGUICY_TILING_FULL`.
- `tests/full_tests.inc`, included from gytest.c under `#ifdef GUICY_TILING_FULL`; the TESTS rows
  likewise (gytest_full has 69 + 22 off-screen rows and 5 + 1 windowed). New golden lines append to
  `tests/golden/hashes.txt` (the default gytest never looks them up). The tile-keys check in
  `v1_tests.inc` reads with `strstr`, so the longer keys line passes.
- New helpers in `full_tests.inc` (the l1 helpers `a_swap ... a_drag_out` are hard-coded to Side and
  stay usable for the Side actions): `m_swap` (focus Main, Alt+Shift+Right), `m_grow` (focus Main,
  Alt+=), `m_divider` (drag the Main/Log divider 90 px), `m_flip` (focus Main, Alt+F), `m_close`
  (focus Main, Alt+W), `m_stack` (Main's title dropped on the middle of Log), `m_stack_into` (Log's
  title dropped on the middle of Main), `m_drag_out` (Main's title dropped on Log's lower edge, a
  swap); `m_tabclick` (press and release on a tab title, no movement); `m_lost_drag` (press on Main's
  title, move onto Log, then `gy__c.down[0] = 0` with no release message, a frame: the lost-button
  end); `m_lost_div` (press on the Main/Log divider, move 60 px, then the same lost-button end);
  `m_divclick` (press and release in the middle of the Main/Log divider, the `a_divider` spot
  `x = a.x + a.w + split/2`, no movement); `m_dblclick` (two `m_divclick`s inside the double-click
  time on the test clock, as the existing divider double-click test drives it, with a save after
  each press's release; test 14d holds the second press one extra frame, with no movement, before
  its release).
  `full_open(lock)` = `l1_open(lock)` then `gy_allow_user_lock(1)` and one `l1_scene` frame
  (`l1_open` calls `gy_shutdown`, which clears the allow flag with the context). It honours
  `l1_tall` (900 x 800 instead of 900 x 500) through `l1_open`, as `t_l1_flags` uses it for the
  flip.

## 5. Tests (all off screen unless named `w_`; each draws with the 3 kernels and they agree)

Scene: the l1 scene (`l1_open`): Side (code rule, left, 200 DIPs), Main, Log; 900 x 500. Every test
first asserts the tree it expects (`H0.<r>([Side],H0.<r>([Main],[Log]))`: Log beside Main), so the
Main/Log divider is an H divider. All new saves use `char[GY_TILES_LINE]`.

1. **Default build unchanged** (not a test, a gate step, 2.6): `gytest.exe` all 69 + 5 pass with
   today's goldens and `--old-theme`; `guicy.o` byte-equal to today's, or the 2.6 fallback.
2. **`full_neutral`**: run inside gytest_full, every existing test row passes against the existing
   golden lines and `--old-theme` hashes (the FULL build with nothing turned on looks the same).
   Plus: `gy_tiles_save` of the l1 scene equals the default build's string (a literal in the test).
3. **`full_allow_off`**: `gy_allow_user_lock(0)`, Alt+L on Main: `gy_key_pressed('L')` with Alt
   is 1 for the app, `gy_tile_locks("Main", &u)` gives u == 0, line byte-equal.
   `gy_tile_user_lock("Main", 1)` returns 0, `lock_msg` empty. `gy_tile_user_lock("Nope", 1)` with
   allow on returns 0, `lock_msg` empty.
4. **`full_user_lock`**: one case per action, each like `l1_case`: `full_open(GY_LOCK_MOVE)`, focus
   Main, Alt+L (u == `GY_LOCK_USER`, SIZE taken on H, on the Main/Log split), save a, the action,
   save b: a == b and `lock_msg` == "Locked: Main" (for `m_stack_into` "Locked: Main" as the drop
   target). Then a fresh `full_open(GY_LOCK_MOVE)`, Alt+L twice (u == 0, "Unlocked: Main"), save a,
   the same action, save b: a != b. Actions: `m_swap, m_grow, m_divider, m_flip, m_close, m_stack,
   m_stack_into, m_drag_out`. The `m_flip` case (both halves) runs with `l1_tall = 1` (900 x 800),
   exactly as `t_l1_flags` runs `a_flip`: flipped to a V split, Main and Log share 500 px of height
   minus the title bars, and `gy__tiles_short` can refuse the flip there for a reason that is not a
   lock, so the unlocked half's `a != b` could fail as a refused flip; at 800 px the unlocked flip
   always fits. The unlocked half also asserts `lock_msg` does not start with "Locked". `l1_tall`
   goes back to 0 after the case. The divider refused is the Main/Log one, which `gy__may_ratio`
   refuses because `GY__FIXA(Main, H) > 0`. Golden `full_user_padlock`: the frame with Main user-locked (the
   accent pill padlock) beside Side code-locked (the dim padlock).
5. **`full_code_final`**: Side with code `GY_LOCK_MOVE | GY_LOCK_CLOSE`. Alt+L on Side: u ==
   `GY_LOCK_SIZE | GY_LOCK_FLOAT | GY_LOCK_TABS` (only the free bits), code lock still
   `MOVE | CLOSE`. Alt+L again: u == 0, code lock unchanged, Alt+W still refused. A Side with
   `GY_LOCK_ALL`: Alt+L refused ("Locked: Side"). A layout where only code locks exist saves with no
   `;u=` (strstr == NULL).
   Size cases, each from `full_open(0)` with the tree asserted as H(Main, Log) inside the root split:
   a. Same tile: user-lock Main, then the app calls `gy_tile_rule("Main", {.lock = GY_LOCK_SIZE, .w =
      300})`: `gy_tile_locks("Main", &u)` gives SIZE in the code lock and u without SIZE; Main's
      width is round(300 x scale), not the captured one; the save tail's flags hold no SIZE.
   b. Code size on the sibling, user tile on side a: user-lock Main (side a), then
      `gy_tile_rule("Log", {.lock = GY_LOCK_SIZE, .w = 300})`: Log's width is round(300 x scale),
      Main takes the rest (Main.w + split + Log.w == the split's width); Main keeps its user bits and
      its `uw` (in the tail). The app then drops Log's lock (`gy_tile_rule("Log", {0})`): Main's width
      is its captured `uw` again.
   c. Code size on side a, user tile on side b: user-lock Log (side b; it captures H), then
      `gy_tile_rule("Main", {.lock = GY_LOCK_SIZE, .w = 300})`: Main is round(300 x scale) wide, Log
      takes the rest.
   d. In all three the Main/Log divider is refused (`gy__may_ratio`), and through a 5-step resize
      sweep (900..1600 px) the code-sized tile keeps its width every step.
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
   `(int)(uw * scale + 0.5f)` (the rounding gy__tlayout uses, guicy.h 2795-2796), and Main.w holds
   through a second sweep. (Do not compare `uw` with Main.w / scale at 100 %: that is rounded.)
8. **`full_size_conflict`**: `full_open(0)`, H(Main, Log): lock Main, then Log: Log's `uw` == 0 (the
   split already has a locked size), Log still MOVE-locked. Sweep as in 7 (from `max(700, lmin_w +
   20)`): Main.w constant, Log takes the rest, no gap (Main.w + split + Log.w == the split's width
   every step).
9. **`full_line_roundtrip`**: lock Main; save gives exactly
   `<today's tree>;u=1f,<uw>,0.000,Main` (built with sprintf of the read `uw`); keep the leaf rects.
   Restart, in the documented order: `gy_shutdown()`; `gy_allow_user_lock(1)` as the very first
   GUICy call (it makes the context itself); then `open_at(900, 500)`, `gy_scale_set(1)`, the same
   Side rule, `gy_tiles_load(line)`, three `l1_scene` frames. Assert `user_lock_ok == 1` after
   `open_at` (the flag survived the setup), Main's user bits == `GY_LOCK_USER`, every leaf rect
   equal, save byte-equal. Wrong order: `gy_shutdown()`, `open_at`, the rule, `gy_tiles_load(line)`
   with allow still off, then `gy_allow_user_lock(1)`: `gy_tile_locks("Main", &u)` gives u == 0 and
   the save has no `;u=` (the documented loss). Worst-case buffer: open at 4000 x 2400 a scene of 32 tiles with 39-byte names, assert
   32 single-tab leaves, save the line without tail (length T), then set every tile's `ulock =
   GY_LOCK_USER`, `uw = uh = 16384` through the test's internal access (no capture, so no competitor
   rule; the save writes what is stored). Save into `char[GY_TILES_LINE]`: return 1, length ==
   T + 2,018 exactly (the tail of 2.1), length < `GY_TILES_LINE`; the test logs T and the total
   (expected about 3.6 kB) for BENCH.md.
10. **`full_hostile_tail`**: 12 hand-made tails on a good tree: flags `ff` and `-1`, an unknown name,
    an entry on code-locked Side asking for `0`, `uw` of `1e30`, `-5`, `nan`, `abc`, 200 entries, a
    tail without commas, `;u=` alone, a name of 60 bytes, two locked sizes on one split. Each loads
    with return 1, no crash, user bits always `& GY_LOCK_USER & ~code`, out-of-range axes 0, Side on
    its l1 invariant (x, 200 DIPs, one tab), the two-sizes line keeps only the first. After every
    load `gy__c.ntl` equals its value before the load (the 200-entry tail has 200 new names and
    creates no tile slot; names are looked up, never added, 2.4).
    Empty loads: `gy_tiles_load("")` and `gy_tiles_load(NULL)` with Main user-locked and 2 undo
    steps made: both return 0, Main's user bits unchanged, the save byte-equal, count still 2. A
    broken line (`"H0.5([Main"`): returns 0, the tree is empty as today, count 0.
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
       split, as in test 5, and count == 0. From that fresh start: save Lx before, Ly after, assert
       `count == (strcmp(Lx, Ly) != 0)`,
       `ubefore_ok == 0` and `udiv == -1`; the test logs which way it went (for the l1 scene at
       900 px it is expected to nudge, since the root and Main/Log ratios are not 0.5 with an even
       avail, but the assert does not depend on it).
    b. Tab click: make a two-tab stack (`m_stack`), then `gy_tiles_load` of the line just saved (an
       app load clears the ring: count 0); `m_tabclick` on the inactive tab: the active tab changes,
       count stays 0.
    c. Drags and keys: fresh `full_open(0)`. Save La; `m_lost_div` (it moved the divider): count 1,
       `gy__c.active == 0`, `udiv == -1`. Save Lb; press on Main's title, move onto Log's lower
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
       drag first", count unchanged, `udiv` == that node, so `gy__udrag()` is true). After the
       release `udiv == -1`, `ubefore_ok == 0`, and one undo gives L1 byte for byte.
15. **`full_undo_gate`**: put a hostile line into the ring through the test's internal access
    (`gy__upush("H0.900([Main],[Side])", 0)`, Side code-locked): undo leaves Side back on its rule
    place (l1 invariant). Closed-set part 1: save L, the app calls `gy_tile_close("Log")`, push L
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
    `tab_of = "Main"`: Notes does not join Main's leaf (TABS in the user set; it opens by the
    fallback, in another leaf or wrapping the root), Main's leaf still has one tab and Main's rect
    is unchanged. Unlock Main, close and reopen Notes: now it stacks with Main (the rule is honoured
    again). Code TABS control: fresh `full_open(0)`, `gy_tile_rule("Main", {.lock = GY_LOCK_TABS})`,
    no user lock, the app opens Notes with `tab_of = "Main"`: without T4, Notes joins Main's leaf, as
    today (the FULL line reads only user bits, 2.2); with T4 landed, Notes does not join it (T4's
    code-TABS check). Whichever of full and T4 lands second writes the with-T4 form.
    Through the loader (2.4 step 4): fresh `full_open(0)`, the app adds a rule "Pin" with `tab_of =
    "Main"` and code `GY_LOCK_MOVE` (so the loader re-places it), user-locks Main, then opens Pin:
    Pin is not in Main's leaf. Save L (Main pinned, Pin elsewhere). `gy_tiles_load(L)`: Main's leaf
    has one tab, Pin is in the tree but not in Main's leaf, the save == L. The same through an undo:
    make one grow step on Log, then Alt+Backspace (which loads the ring's copy of L): Main's leaf
    still has one tab. And the line with the tail cut off (`;u=` and after removed), loaded: Pin now
    joins Main's leaf (no user lock, the rule is honoured), which shows the tail's bits were in force
    during the re-place and not only after it. The "not in Main's leaf" asserts pass only with the
    2.2 line in the `tab_of` branch (guicy.h:2872-2874 alone stacks Notes and Pin into Main), so this
    test is the one that proves the line is there.
19. **`full_fuzz`**: the l1 fuzz (10,000 events, same seed scheme, which already sends the reset key
    at `r < 86`) plus Alt+L, Alt+Backspace, keys sent mid-drag, and loads of lines with `;u=` tails.
    After each event: Side on its scaled l1 invariant; count <= 16; `udiv == -1` whenever
    `down[0] == 0`. **Zoom and give-way (option b).** A user SIZE lock can raise the need above a
    fuzz resize (700..1299 x 400..699). Alt+L can capture Main at 600-980 px. `gy__tneed`
    (guicy.h:2766, through `GY__FIXA`) sums it with Side's 200, Log's minimum, the splits and the pad,
    `gy__tiles_fit` (2774-2786) sets `fit_want < 1` and `gy_begin` (3464) applies it. Side is then
    drawn at round(200 x 0.75..0.95) px, or less under give-way. A load with a `;u=` tail or an app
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
    that stacked a leaf away), or a code size now competes on that split (`gy__fix` of the sibling
    > 0; the code size then holds, which the invariant checks instead, as round(size x k) px). After
    a leaf-out event, or a zoom or give-way event as above, the check is instead: the pinned tile is
    still in the tree with the same user bits. Why: a close or
    stack-away of an unlocked sibling is legal, and `gy__tile_remove` (guicy.h ~2936) puts the
    sibling in the parent's place, so H(Side,H(Main,Log)) with Main pinned becomes H(Side,Main) and
    Main's size and place change; and the close check reads only the closed tile's own bits
    (guicy.h:3071), so an unlocked tab may leave a pinned stack. The tree path and the rect origin
    are not checked at all: a leaf-out changes the path, and a divider on a higher split of the same
    direction can move the pinned leaf without changing its size (`gy__fix` and `gy__fixu` return 0
    across a same-direction split, guicy.h ~2741), which the gate allows for code sizes today too.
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
    `frames` (every `gy_end`) and `frames_drawn`, which is the present count for a window:
    `gy__present` has one call site, guicy.h:3934, `if (gy__c.dirty_tiles) { gy__c.frames_drawn++;
    if (gy__c.hwnd) gy__present(); }`. Both deltas over the 60 s must be 0. No new field.

## 6. Size estimate

FULL build: about +2.30 kB of code (keys, the drag refusal and two branches 0.35, the cancel and
end calls on the close and reset early exits 0.02, the reset
refusal under the layout lock and the three empty-tree guards in undo 0.05, the `tab_of` user-TABS
line 0.03, ring, closed mask
and undo with both closed-set parts 0.45, cancel and the divider step 0.15, `gy__fixu` and the
ranked layout 0.1, the save tail 0.3, the tail loader with its checks, the entry list and the
commit step 0.55, capture 0.2, the key text for messages 0.05, the allow call with its init and
clash check, and the clash-check skip 0.05) plus about 69,716 bytes of zeroed static data (BSS, not
in the exe).
Default build: +0 bytes (2.6). PLAN-v2 said +1 kB; the extra is the hostile-tail checks, the size
capture and the review fixes. BENCH.md gets both numbers for the FULL build: code kB
(`guicy_full.o` text minus `guicy.o` text) and BSS bytes (`gy__c` size from both, via `size` or a
`sizeof(gy__c)` print in gytest_full), and test 9's worst line length. There is no cap.

## 7. Dependencies on other groups

- **Needs nothing first.** It sits on L1 as built (gate, loader re-place, `gy__fix`, tile keys).
- **g2** (containers, `gy2:v<n>:` lines, 64 tiles): if g2 lands first, put the `;u=` tail on the new
  line, keep G2's public `#define GY_TILES_LINE 36864` (g2.md 2.1 "The public define") as section
  1's define in place of 4096, with G2's `#define GY__LINE_MAX GY_TILES_LINE` (g2.md owns that
  number; see 2.1), size the loader's entry list by `GY__TILEMAX` (64) and make the closed mask
  `uint64_t`; `gy__ucapture` walks
  n-child containers (the "competitor" check becomes "no other child of that container holds a size
  on its axis"), and the ranking in `gy__tlayout` becomes "code sizes first over all children, user
  sizes only if no child holds a code size". If full lands first, g2 keeps the tail, the mask, the
  ranking and the ring working; `old_layouts` and `full_line_roundtrip` must pass on g2's tree.
- **t1** (drop zones, Alt+drag, divider menu): every new user drop or menu action must call
  `gy__ubegin`, then `gy__uend` only when applied and `gy__ucancel` on every other end, refuse while
  `gy__udrag()` if it is not the drag itself, and go through the gate via `GY__TLK`. The user set has
  no SPLIT, so the "no zones over SPLIT tiles" rule stays code-only; TABS is in the user set, so no
  stack zone shows over a pinned leaf. **If T1 is in, every lock and undo write bumps `tgen`**
  (t1.md 2.7 owns `tgen` and its writer list; t1.md 7 asks this of full): `gy__ulock_set` when it
  changes `ulock`, `gy__uclear_all` when it clears a bit, the loader's tail apply and its commit
  step (2.4 steps 3 and 5), and every undo apply (`gy__uundo`). One `tgen++` each, so T1's
  drop-zone verdict cache never shows a stack zone over a just-pinned leaf. Without T1 there is no
  `tgen` and nothing to do.
- **t4** (tab_of): T4 makes the tab_of branch honour code TABS; 2.2 and test 18's control follow it
  once T4 is in.
- **t4** (floating): FLOAT in `GY_LOCK_USER` must be honoured by float and scratchpad; float moves are
  undo steps; floating tiles count in the closed mask as today's hidden ones do.
- **t2, t3, t6** (layout types, workspaces, resize mode, presets): each user change follows the same
  begin / end-when-applied / cancel rule; a preset load is one step; workspaces each need their own
  ring or the ring holds the whole multi-workspace line (t3 decides; the line grows, so
  `GY_TILES_LINE` again).
- **w2** (menubar Alt letters): Alt+L may clash with an app menu letter; the existing clash check
  turns the tile key off with a banner, which is the agreed behaviour.
- **w5** (inner windows, lockable): if inner windows take user locks, they reuse `gy__ulock_set`.
- **speed, g1, p1, t5, w1, w3, w4, w6**: no dependency. w6 (second window): the ring lives in the
  context, so each context gets its own (another 69,716 bytes of BSS each); nothing to do now.

## 8. Risks

- **A user SIZE lock that is too big** raises the window's minimum and can push GUICy into its 75 %
  zoom, then give-way. That is the same rule as code locks and it is visible (gold note); unlocking
  undoes it. The capture refuses no size; tests 7 and 8 sweep only widths above `lmin_w`. The fuzz
  (test 19) does reach the zoom and give-way, so its Side check is scaled by `scale x giveway` and
  its pinned-size check is skipped on any event that touches the zoom or give-way.
- **Locked sizes competing.** Two locked sizes on one split can't both hold. Code beats user always
  (2.2), so L1 finality holds whatever order the locks came in. Between two user sizes the capture
  and the loader give an axis only to the first; layouts reached later (a tree change bringing two
  user sizes under one split) fall back to "first side wins", as for two code sizes today. A losing
  size still counts in `gy__tneed` (as a losing code size does today), so the fit zoom may start
  one step early in that case, never late. The fuzz invariant (test 19) skips events after which a
  tile entered or left the tree, and checks the code size instead where one now competes.
- **Undo surprising the user**: undo brings back a tile the user closed only when the step it goes
  back to had it open; it never reopens one the app closed (closed-set part 1). Focus is kept by
  name. A tile the user closed before a step and the app reopened after it is closed again by that
  undo; the app's next `gy_tile_open` reopens it.
- **Reset clears the user's pins.** Intended (2.5), and one undo brings them back; the message after
  the reset key names the current undo key only when it cleared a user lock. Message text only,
  today's box.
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
- **The 69,716-byte ring** is static data; harmless for exe size, but `gy__c` grows. If someone embeds
  GUICy where BSS matters, they leave the switch off.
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
