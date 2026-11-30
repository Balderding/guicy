# Build spec: group "w5core" (W5 core: layer bands, blocks with owners, inner windows, modal dialogs)

Split out of plans/t4w5.md on 2026-11-30 and rebased on main d6b879a (speed, G2, full, P1 and W3
are in). Master Control's wave B evaluation (reviews/EVAL-waveB-2026-11-30-1158.md, "the EVAL")
asked for the split: this group is **lane C**, built beside lane A (T1 > T2 > T4 tiles > T5 > T3),
cut from main after W3 merged (it has). It holds every part of t4w5.md that does not touch the tile
tree: the layer bands, the overlay record's shared part, ranks, blocks with owners, the hit gate,
`gy__mouse_in`, the wheel walk, the cover rule, inner windows, modals, and the `w3_modal` test that
W3 left unbuilt. The tile kinds (floating, scratchpad, auto-hide) are plans/t4.md, built in lane A
after T2 on top of this group's API.

`guicy.h:N` means guicy.h on main at d6b879a. t4w5.md keeps the history: its five answered reviews
are not repeated here; every rule they fixed that lives in this group is carried over below.

## 0. What gets built, in plain words

A new **overlay band**: draw layers between the window's own content (layer 0) and the popups.
This group puts two kinds of thing on it, and T4 adds three more on the same machinery:

1. **Inner windows.** `gy_window_begin` / `gy_window_end`: an app's own window inside the GUICy
   window, with a title bar, move, resize, close, and z order. The app owns its rect.
2. **In-app modal dialogs.** `gy_modal_open` / `gy_modal_begin` / `gy_modal_end`: a dialog centred
   over a dimmed window. Nothing under it takes the mouse or a key, from the moment it is opened
   (the same frame). Tab stays inside it. Esc closes it, Enter presses its accent button. Modals
   can stack (a confirm over a dialog).

Both share one record, one hit gate, one title bar with drag and resize, and one rank order. The
band also reserves the layer T4's shown auto-hide panel uses (`GY__LAY_AUTO`), so T4 adds no layer
and no golden moves twice.

**Locks.** Windows and modals take `GY_LOCK_MOVE`, `GY_LOCK_SIZE` and `GY_LOCK_CLOSE` from the
app's own flags on every begin; nothing the user does writes them, so they are final (L1's rule).
`gy_layout_lock(1)` does not touch them (Q17, decided: tiles only).

**Switch.** `GUICY_NO_OVERLAY` compiles out this group and T4 and leaves today's three layers, the
8-entry block list and today's `gy__mouse_in`. There is no `GUICY_NO_TILING` (t4w5.md 0 explains);
this group never depends on tiles, so it needs none.

**What this group needs, and from whom.**
- **From main (all in at d6b879a):** speed (`gy__at`, `gy__mxr`/`gy__myr`, `gy__ask`, `gy__cursor`,
  `gy__carry`, `gy__carry_same`, the move and settle skips, `t_speed_raw_reads`,
  `t_speed_carry_fields`); P1 (`prev_layer` in `gy__lay`, the 8-entry block list, the » menu's
  `fold_kf`/`fold_in` walk trap, `gy__dip`); G2 (`gy__id3`, `gy__hash`, the » list as a popup);
  full (`gy__upop`, the title menu, `GY__TLK`); W3 (the popups `gy__ctx_open`, `gy__edit_menu`,
  `gy_button_split`'s list, `gy__field_core`, the text box, `gy__repeat`, the `--windowed` halves).
- **From lane A: nothing.** No tile drag code, no `td`, no `tgen`, no `gy__drop_sim`. Where this
  group meets T1's code (the capture-loss case, the drop-zone hit tests, a drag the modal cancels),
  section 6 says what each side writes when it lands second.
- **What T4 needs from this group:** the band and its layers, `gy__ovl` and its rank rules, the
  block owners and `gy__hit_ok`, `gy__ovl_may`, `gy__refuse_txt`, the overlay drag (`odrag`),
  `gy__ovl_keys` and the `window_focus` cycle, `gy__ovl_check` (codes 20 and 21), and the carry
  fields. t4.md lists what it appends to each.

---

## 1. Public API

All sizes and rects are DIPs. The window block goes in the public header after "popups and menus".

### 1.1 Inner windows

```c
enum { GY_WIN_AUTO_H = 0x1000 };   /* the window's height follows its contents (measured last frame) */

/* an inner window: a card with a title bar, above the layout, in a z order shared with T4's floating
   tiles. title is its id too ("Find##2" for a second one). open: NULL for no close button; else
   the window shows only while *open is 1, and a click on its close button (or the close key while it
   has the focus) sets *open = 0. r: the window's outer rect in DIPs, owned by the app; a user move or
   resize writes it; r->w <= 0 means "pick one": 320 x 240 DIPs centred. flags: GY_LOCK_MOVE,
   GY_LOCK_SIZE, GY_LOCK_CLOSE (the user can't move, size or close it: final, as tile locks are)
   and GY_WIN_AUTO_H. Returns 1 when it is shown: put its widgets next, then call gy_window_end.
   Returns 0 when *open is 0, and the window then holds no slot, no rank and no Tab stop; do not
   call gy_window_end. A window that is not begun in a frame is gone (as a popup nobody draws);
   begun again (or *open set to 1 again), it opens at the front. */
int  gy_window_begin(const char *title, int *open, gy_rect *r, int flags);
void gy_window_end(void);
void gy_window_raise(const char *title);   /* bring it to the front by code (takes effect next frame) */
```

The body is a layout area like a tile's body: rows, columns, scroll regions, panels, `gy_split`,
P1's docks and item rows, everything works inside it. Calls may come anywhere in the frame, inside a
tile's code too: the window is never clipped by the tile it was begun in, and no lay under it counts
inside it (a slider in a window begun inside a tile's scroll region takes the wheel as in a window
of its own: `gy__wheel_ok` stops its walk at the window's lay, 2.3).

### 1.2 Modal dialogs

```c
/* in-app modal dialogs. gy_modal_open(id) opens one (on top of any open modal: they stack, 4 deep).
   From that call on, in the same frame too, nothing under it takes the mouse or a key.
   gy_modal_begin returns 1 while it is open: put its widgets next, then gy_modal_end. It is centred,
   w DIPs wide (0: 360), as high as its contents; the window under it is dimmed and Tab stays inside
   the top modal. The first widget gets the keyboard focus when it opens, as if Tabbed to. Esc, or
   its close button, closes it; Enter that no widget took presses its gy_button_accent. A text field
   in the top modal lets Enter and Esc through (it still reports GY_EDIT_ENTER), so Enter in the
   field presses the accent button and Esc closes; a focused button keeps Enter, a number box being
   typed in keeps Enter and Esc, and a multi-line text box keeps Enter (a new line). flags:
   GY_LOCK_CLOSE (no Esc, no close button: only your code closes it), GY_LOCK_MOVE (its title can't
   be dragged). Closed by the user, gy_modal_begin returns 0 from the next frame on: treat that as
   Cancel. A modal not begun in a frame is closed (as a popup); gy_modal_open counts as a begin for
   the frame it is called in, so gy_modal_begin may come before gy_modal_open in a frame (it starts
   returning 1 on the next frame) and the modal still lives. */
void gy_modal_open(const char *id);
int  gy_modal_begin(const char *id, const char *title, float w, int flags);
void gy_modal_end(void);
void gy_modal_close(void);                 /* close the top modal (your OK / Cancel buttons) */
```

While a modal is open, `gy_key_pressed` returns 0 unless it is called between that modal's
`gy_modal_begin` and `gy_modal_end`, so an app's Ctrl+S does not fire under a dialog. This goes in
its doc comment.

### 1.3 Keys

One new tile key (names for `gy_tile_keys_save` / `_load`), and the existing ones get a meaning
while a window has the focus:

| name | default | what it does |
|---|---|---|
| `window_focus` | Alt+F3 | the focus steps: the layout, then every shown window from the top down (with T4: and every shown float and panel), then the layout again; the one it reaches comes to the front and its first widget gets the key focus |

While a window has the focus (`ofocus`, 2.2): the `swap_*` keys (Alt+Shift+arrows) move it
16 DIPs, `grow` / `shrink` (Alt+= / Alt+-) size it 16 DIPs on both axes, `close` (Alt+W today,
Alt+Shift+X once W2a.0 is in: W2 3.4a) closes it; the `focus_*` keys (Alt+arrows) give the focus
back to the layout and then act there as usual; `zoom`, `flip`, `next_tab` and `tab_menu` are eaten
with no effect. Every key is named by its action, never by its letter, so this text and the tests
hold before and after W2a.0 (Q25, decided: (c)).

Alt+F3 is no Alt+letter, so it can never meet a menu letter (W2 3.4a's rule; `w2_default_keys`'
loop over the defaults stays green). To name F keys in key lines, `gy__key_names` /
`gy__key_codes` (guicy.h:8009) get "F1".."F12" (0x70..0x7B) appended; the public key enum, which
already has `GY_KEY_F1 = 0x70` (guicy.h:157, used as `GY_KEY_F1 + 4` by p1_tests.inc:333, 379),
gets `GY_KEY_F2 = 0x71 .. GY_KEY_F12 = 0x7B` beside it (not F1 again: a second enumerator of that
name does not compile). Old key lines load as before; lines without the new
name keep its default (today's loader does that). If W2a.0's file-scope `gy__tkey_def` table is in
when this group lands, the default goes there instead of `gy__tile_keys_default`'s local array.

---

## 2. Data structures and code

### 2.1 Layers (replaces guicy.h:716)

The layers are in fixed bands, so a modal's layer never depends on how many windows there are, and
a new window never shifts anyone's layer (2.2 "Ranks"):

```c
#ifndef GUICY_NO_OVERLAY
#define GY__OVL 32                       /* overlay slots for windows (T4: floats, scratchpad, auto-hide) */
#define GY__MODALS 4                     /* modal slots, kept apart: the pool is GY__OVL + GY__MODALS (2.2) */
#define GY__BLOCKS (GY__OVL + 8)         /* block list entries (2.3); here, before gy__carry (799) uses it */
enum { GY__LAY_WIN   = 0,                /* the window, the tiles (T4: the auto-hide strips) */
                                         /* 1 .. GY__OVL: windows (T4: and floats), one layer per rank (1 + z) */
       GY__LAY_AUTO  = GY__OVL + 1,      /* T4's one shown auto-hide panel (unused until T4) */
       GY__LAY_MODAL = GY__OVL + 2,      /* modal i of the stack (0 = bottom) draws on GY__LAY_MODAL + i */
       GY__LAY_POP   = GY__OVL + 2 + GY__MODALS,   /* popups and menus (was 1) */
       GY__LAY_TIP   = GY__LAY_POP + 1,  /* tooltips, banners, lock notes, drop tints (was 2) */
       GY__LAYERS    = GY__LAY_POP + 2 };   /* 40 */
#else
#define GY__OVL 0
#define GY__BLOCKS 8
enum { GY__LAY_WIN = 0, GY__LAY_POP = 1, GY__LAY_TIP = 2, GY__LAYERS = 3 };
#endif
```

The layer rides in the top byte of `inst.c` (guicy.h:1716, read by `gy__inst_layer`, 8639); 40
layers fit. `gy__render`'s counting sort (8667-8687) already loops `GY__LAYERS + 1` counters, so it
needs no change beyond the bigger `cnt[]` stack array (41 ints). **G1:** its GPU path must size its
layer handling by `GY__LAYERS`, never a fixed 3 (the EVAL's G1 item); this enum keeps that name, so
whichever of G1 and this group lands second has nothing to change. G1's test scene draws "popups on
layers 1 and 2" (g1.md `g1_classes`): written as `GY__LAY_POP` and `GY__LAY_TIP`, it means the same
in both builds.

**Every literal layer becomes a name.** Today's sites on main, found with the grep
`layer *[=!<>]=* *[0-9]` plus a read of every `gy__c.layer` use:

| guicy.h (main) | function | today | after |
|---|---|---|---|
| 2460 | `gy__mouse_in` | `layer == 0` block loop | `gy__unblocked()` (2.3): `layer < GY__LAY_POP` on the fast branch |
| 2484 | `gy__kfocus` | `fold_kf ? !fold_in : layer != 0` | `fold_kf ? !fold_in : layer >= GY__LAY_POP`, then the modal gate and the cover rule (2.3, 2.6) |
| 2632 | `gy_select`'s flat test | `layer > 0` | `layer >= GY__LAY_POP` (a row of a popup list, not a select in a window) |
| 3233, 3237 | `gy__tip_draw` | `= 2`, back to the saved local | `= GY__LAY_TIP`; the saved local stays |
| 3252 | `gy__popup_lay` | `= 1` | `= GY__LAY_POP` (`prev_layer = from` stays: P1's rule) |
| 3265 | `gy__popup_lay_end`'s else | `= 0` | `= GY__LAY_WIN` (the no-popup-lay error path) |
| 5251 | `gy__fold_enter`, a later visit | `= 1` | `= GY__LAY_POP` |
| 5307 | the » row's open | `if (!gy__c.layer)` | `if (gy__c.layer < GY__LAY_POP)` (a row in a window is not inside a popup) |
| 7398, 7403 | `gy__tile_chrome`, the drop tint | `= 2`, `= 0` | `= GY__LAY_TIP`, back to a saved local (T1 replaces this block; if T1 is in first, its tint sites get the same two names) |
| 8291 | `gy_begin` | `layer = 0` | `layer = GY__LAY_WIN` |
| 8819, 8822, 8826, 8829 | `gy_end`, the note and the banner | `= 2`, `= 0` | `= GY__LAY_TIP`, back to a saved local |
| new: `gy_tile`'s first statement after `gy__init()` | (none) | | `gy__c.layer = GY__LAY_WIN;` (2.5: a window left open in tile code never puts the next tile on its layer) |

**W3's popups.** W3 added three popups: the context menu `gy__ctx_open` (3332, its lay at 3343),
the edit menu `gy__edit_menu` (3364, through `gy__ctx_open`, and from the text box at 4740), and
`gy_button_split`'s list (3643, its lay at 3688). All three, the combo list (3314), `gy_popup`
(3392), G2's » list (6717) and P1's » menu (`gy__fold_enter`, 5246) open through `gy__popup_lay`, so
the 3252 row renames every one of them, and none has a literal layer of its own (the grep finds
none outside the table). The done-report repeats the grep on the built file: it must find **none**.

**The tests read layers by number too.** tests/p1_tests.inc compares popup layers with the literal
1: 487 (`(inst.c >> 24) == 1`), 631 (`items_layer == 1`, `layer_after == 0`), 673
(`sel_layer == 1`, `next_layer == 0`) and 677 (`p_layer == 1 && q_layer == 1`, `v_layer == 0`,
`after_layer == 0`). With popups on 38 these fail in the default build. This group's first commit
writes them `GY__LAY_POP` and `GY__LAY_WIN` (the test file sees guicy.h's internals, as it already
does for `gy__c.inst`), and the done-report runs the same grep over tests/*.inc, which must find no
literal layer either. Built with `GUICY_NO_OVERLAY` the names are 1 and 0, so those same P1 tests are
the proof that the switch leaves today's layers (`w5_layers_neutral`'s second half, 4).

With no overlay open, the order of instances in `ord` is exactly today's (layer 0, then popups,
then tips), so every pixel is today's. The instance bytes differ in the layer byte of popups and
tips, which only feeds the dirty-tile hash; hashes compare frame to frame, never to a golden.
`w5_layers_neutral` proves it.

### 2.2 The overlay record (shared part)

The record, its enum and the context fields go in a new block `/* --- overlays (W5 core; T4 adds
the tile kinds) */` right after the popup fields of `gy__c` (the type before `gy__c`, after
`gy__lay`), under `#ifndef GUICY_NO_OVERLAY`, outside the tiling block.

```c
enum { GY__O_FREE, GY__O_WIN, GY__O_MODAL };   /* T4 appends GY__O_FLOAT, GY__O_AUTO */
typedef struct gy__ovl {
    int kind;                    /* GY__O_* */
    int z;                       /* WIN (T4: FLOAT): rank in the band, 0 = bottom, -1 pending; layer = 1 + z.
                                    MODAL: its stack index (layer GY__LAY_MODAL + z) */
    uint32_t id;                 /* gy__hash(title or id, 0x0E1Au) */
    char title[64];              /* the shown part of this frame's title (gy__label_end), cut to 63 bytes
                                    on a UTF-8 boundary, for refusal notes (2.4) */
    float x, y, w, h;            /* the outer rect in DIPs as stored (never clamped) */
    int shown;                   /* drawn now: 1 for WIN and MODAL (T4's hidden kinds use 0) */
    int lock, flags;             /* the GY_LOCK_* and GY_WIN_* of this frame's begin */
    int seen;                    /* the frame it was last begun (MODAL: or opened, 2.6) */
    int kq;                      /* WIN: a key's request waiting for the next begin: 1 close (2.7) */
    float kdx, kdy, kdw, kdh;    /* WIN: key moves and sizes waiting for the next begin, DIPs (2.7) */
    int content_h;               /* AUTO_H windows and modals: the content height measured last frame, px */
    gy__ir r, body;              /* this frame, px: the clamped outer rect, and the area under the title */
    /* T4 appends its tile-kind fields here (t4.md 2.2); everything above stays as it is */
} gy__ovl;
```

Why `kq` and the deltas: a window's rect belongs to the app (`*r`), and the key handler (2.7) runs
in `gy_begin`, before the app's begin hands over the pointer. So a key writes the request into the
slot, and the next `gy_window_begin` applies it to `*r` (through the same clamp and gate as a drag)
and clears it. t4w5.md's `close_q` is `kq & 1`.

**The pool** is `GY__OVL + GY__MODALS` slots: windows (and T4's kinds) take only the first
`GY__OVL`, modals only the last `GY__MODALS`. So 32 shown windows can never leave `gy_modal_open`
without a slot (it would set `kgate` over a dialog that cannot show, and the whole window would be
dead), and a modal never takes a window's place.

**Freeing a slot** (every path: a window not begun or closed, a modal closed or not begun; T4: a
lower, an emptied float, a reset, a load) runs one helper, `gy__ovl_free(o)`, which besides clearing
the slot: sets `ofocus = -1` when it was o (T4 adds `tfocus = tfocus_tree`); ends a drag of it
(`if (odrag == o) { odrag = -1; odrag_on = 0; if (active == gy__id3(GY__K_ODRAG, o, 0)) active = 0; }`,
so no freed or reused slot ever inherits a drag); clears `ofirst` when it named o; and sets the
owner of every `block_prev` entry of o to a free marker that `gy__blk_layer` reads as 0, so a freed
slot's last rect blocks nothing in the rest of the frame. A rank hole is left as 2.2 says.

Context (`gy__c`, the overlay block), under `#ifndef GUICY_NO_OVERLAY`:

```c
    gy__ovl ovl[GY__OVL + GY__MODALS];
    int novl;                    /* used slots (per-frame tests only, never per widget) */
    int nblk_ovl_prev, nblk_ovl_cur;   /* overlay-owned entries of block_prev / block_cur: the per-widget
                                    fast path's test (2.3); _cur counted by gy__block_own, copied with the lists */
    int nband;                   /* band slots (WIN; T4: FLOAT), shown or not: ranks 0..nband-1 after gy_end */
    int ztop;                    /* 1 + the highest rank in use now (holes below it allowed mid-frame) */
    int ofocus;                  /* the overlay with the focus, -1: the layout has it */
    int ofirst;                  /* o + 1: the first widget drawn on slot o's layer takes the key focus (2.7) */
    int raise_q[4], nraise;      /* raises asked for after gy_begin, applied in gy_end ("Ranks") */
    int rank_holes;              /* a band slot was freed after gy_begin: gy_end closes the gap */
    int odrag, odrag_edge;       /* the overlay being moved or sized (-1), and how: 0 move, else bits
                                    1 left 2 right 4 top 8 bottom */
    int odrag_x0, odrag_y0, odrag_on;     /* the press point, px (read with gy__mxr/gy__myr); 1 once past 4 DIPs */
    float odrag_r0[4];           /* its rect when the drag started (DIPs), for Esc and capture loss */
    uint32_t modal[GY__MODALS]; int nmodal;   /* the open modals, bottom to top */
    uint32_t modal_kf[GY__MODALS];        /* the keyboard focus before each opened, given back when it closes */
    unsigned char modal_kvis[GY__MODALS]; /* kvis then */
    int modal_first, kgate;      /* the top modal's first widget takes the focus; the lowest layer that
                                    may take keys and the mouse (0, or GY__LAY_MODAL + nmodal - 1) */
    uint32_t modal_enter;        /* the accent button that Enter presses on the next pass (0: none) */
    uint32_t modal_accent;       /* the top modal's accent button seen this frame */
```

**Id kinds.** `GY__K_*` (guicy.h:953) is 0x6201..0x6207, 0x6208.. is T1's, and full's `GY__K_TMENU`
is 0x6220 (955). This group takes its own block, so it can land before or after T1 with no clash:
`enum { GY__K_ODRAG = 0x6230, GY__K_WCLOSE, GY__K_WGRIP };` with the comment "0x6230..0x623F:
overlays (W5 core 0x6230-0x6232, T4 from 0x6238)". T1's compile-time duplicate check (EVAL change
36) covers this block: whichever of T1 and this group lands second adds it to the check.

**Static memory.** A slot is about 164 B (`title` 64, 17 ints and floats 68, `r` and `body` 32),
so 36 slots are about 5.9 kB; the block lists grow from 8 to 40 entries (2.3, about 1.1 kB with the
owners); with the context ints about **7.2 kB of bss**. T4's tile fields add about 13.7 kB more
(t4.md 2.2). The build prints `sizeof gy__ovl` and `sizeof gy__c` before and
after; the done-report gives the real numbers.

**Ranks.** Only band slots (WIN here, T4 adds FLOAT) have ranks (`z`); modal i sits on
`GY__LAY_MODAL + i`, fixed. So a modal is above every window, by layer and with no rank
bookkeeping. Within the band:

- `gy__ovl_raise(o)` gives o the top rank and moves the ones above it down by one.
- **When ranks may change.** Instances drawn earlier in a frame keep the layer byte they were drawn
  with, so ranks only change where nothing has been drawn yet this frame: in `gy_begin` (the raise
  on press, 2.3, and the queue below), and at the very end of `gy_end`. Every other caller (a key in
  `gy__ovl_keys` or `gy__tile_keys`, `gy_window_raise`, `window_focus`, a T1 drop) calls
  `gy__ovl_raise_later(o)`, which puts o in `raise_q` (a 5th raise in one frame replaces the 4th)
  and `gy__ask(1)`; `gy_end` applies the queue in order. So the raise shows on the next frame, which
  the ask makes at once.
- **A new band slot** (a window's first begin; T4: a lift) takes rank `ztop` (1 + the highest rank
  in use now, holes not counted down), and `ztop++`. That moves no other slot's rank, so nothing
  already drawn changes layer, and no two slots share a layer even after a free in the same frame (a
  free never lowers `ztop`). It is drawn at the top in the frame it appears.
- **When the band is full mid-frame.** If `ztop == GY__OVL` (so 1 + z would reach `GY__LAY_AUTO`),
  which happens only after frees and new slots in one frame, the new slot is made with **z = -1,
  pending**: it draws nothing, adds no block and has no layer this frame (`gy_window_begin` returns
  0 for it, with no error; T4's `gy_tile` the same), and `gy__ask(1)`. `gy_end` closes the holes
  first and then gives pending slots the top ranks in the order they were made, so it shows on the
  next frame. Since the pool holds 32 slots and closing the holes leaves at most 32 ranks, a pending
  slot always gets a rank in that `gy_end`.
- **A freed band slot** (a window not begun, `*open` set to 0; T4: a lower, an emptied float) leaves
  its rank empty until `gy_end` closes the gap (`rank_holes`, then `gy__ask(1)`), and `gy_end` sets
  `ztop = nband`. An empty rank draws nothing, so the frame's order is still right.
- Modal open and close change only the top of the modal stack, so no other modal's layer moves.

So no two overlays share a layer in any frame, and a modal's layer never drops below `kgate`.

**The overlay check** (`GY__SMALL GY__FN static int gy__ovl_check(void)`, tests and fuzz only, run
outside a frame). It returns codes in the one `gy__tn_check` number space the EVAL fixed (change 32:
main 10-17, T4 18-21, T5 30-38, T3 40-49), so no number means two things: **20**: band ranks are
0..nband-1 with no repeat and no hole, no slot is pending, `ztop == nband`; modal i's slot has
z = i, and `kgate` is `GY__LAY_MODAL + nmodal - 1` (0 with none); `odrag` is -1 or a used slot.
**21**: `ofocus` is -1 or a used shown slot (T4 adds its tile parts to 21). It is not called from
`gy__tn_check`, because the loader calls that one inside a frame (guicy.h:7996), where ranks may
legally have holes; T4's tree codes 18 and 19 are in `gy__tn_check` itself.

### 2.3 Hit tests: blocks with owners, and the modal gate

Today `block_prev[8]` / `block_cur[8]` (guicy.h:1068) hold popup rects and only layer-0 hit tests
read them (P1 made them 8). After:

```c
gy__ir block_prev[GY__BLOCKS], block_cur[GY__BLOCKS];   /* GY__BLOCKS: 2.1's block (40, or 8 with NO_OVERLAY) */
signed char block_own_prev[GY__BLOCKS], block_own_cur[GY__BLOCKS];   /* overlay slot, or -1: a popup (both builds) */
```

The owner arrays and `gy__block_own` exist **in both builds** (with `GUICY_NO_OVERLAY` every owner is
-1; 16 bytes), so `gy__upop` and `gy_end`'s popup test below compile in every build line, full
included. `gy__block(r)` (3247) keeps its one argument and means "a popup's block" (owner -1), so its
callers (`gy__popup_lay` and the rest) do not change; it becomes `gy__block_own(r, -1)`.
`gy__block_own(r, o)` stores the entry with its owner while `nblock_cur < GY__BLOCKS`, and counts
`nblk_ovl_cur` for o >= 0 (that count only under `#ifndef GUICY_NO_OVERLAY`). `gy_end`'s copy
(8840-8841) copies the owners and the count with the lists.

**What is under the switch, and what is not.** Under `#ifndef GUICY_NO_OVERLAY`: the record, the
pool, the band and modal fields, `gy__hit_slow`, `gy__blk_layer`, the window and modal functions,
`gy__ovl_keys`, the cover rule, the raise pass. In both builds: the owner arrays and
`gy__block_own`, `gy__take_key_raw` (`gy_begin` calls it either way), `gy__refuse_txt` (2.4; the
tile code's `gy__refuse` calls it), and the gate terms, written through one macro,
`#define GY__KGATE gy__c.kgate` (`0` with `GUICY_NO_OVERLAY`), so `gy__take_key`, `gy_key_pressed`
and `gy__kfocus` read the same text in both builds.

**The hit test, renamed.** t4w5.md's `static int gy__hit(gy__ir r)` cannot exist on main: speed's
`typedef struct gy__hit { gy__ir r; } gy__hit;` (guicy.h:823, used by `hits[2][GY__HITS]`, `hit_w`,
`hit_end`, `gy__move_matters`) has that name in the same scope. It is **`gy__hit_ok`** everywhere:
code, tests (`w5_cover_hit`'s slow-branch counter) and greps. `gy__mouse_in` stays `GY__HOT`
(always inline), with today's tests in today's order on the fast branch, because BENCH's speed
follow-ups record that S3's gate needed that inlining:

```c
#ifndef GUICY_NO_OVERLAY
GY__SMALL static int gy__hit_slow(void);       /* the gate and the owner layers: only with an overlay block or a modal */
#endif
/* nothing on a higher layer covers the mouse (the caller tested r, and the clip if it has one) */
GY__HOT int gy__unblocked(void) {
    int i;
#ifndef GUICY_NO_OVERLAY
    if (gy__c.nblk_ovl_prev | gy__c.kgate) return gy__hit_slow();
#endif
    if (gy__c.layer < GY__LAY_POP)               /* every block is a popup's: today's rule */
        for (i = 0; i < gy__c.nblock_prev; i++) if (gy__at(gy__c.block_prev[i])) return 0;
    return 1;
}
/* the mouse is over r and nothing above covers it; no clip test (the tile chrome, the window title) */
GY__HOT int gy__hit_ok(gy__ir r) { return gy__at(r) && gy__unblocked(); }
/* the mouse is over r, inside the current clip, and nothing above covers it (guicy.h:2457, same order) */
GY__HOT int gy__mouse_in(gy__ir r) { return gy__at(r) && gy__at(gy__c.clips[GY__L.clip]) && gy__unblocked(); }

#ifndef GUICY_NO_OVERLAY
GY__SMALL static int gy__hit_slow(void) {
    int i;
    if (gy__c.layer < gy__c.kgate) return 0;     /* the modal gate */
    for (i = 0; i < gy__c.nblock_prev; i++)
        if (gy__blk_layer(gy__c.block_own_prev[i]) > gy__c.layer && gy__at(gy__c.block_prev[i])) return 0;
    return 1;
}
#endif
```

`gy__blk_layer(o)` is `GY__LAY_POP` for -1; for a used, shown, ranked slot, its layer now (`1 + z`,
or `GY__LAY_MODAL + z`; T4 adds `GY__LAY_AUTO`); else 0 (a freed, hidden or pending slot, or the
free marker `gy__ovl_free` writes, blocks nothing). `gy__mouse_in`'s forward declaration at 2127
stays; `gy__hit_slow` and `gy__blk_layer` are declared beside it, and the overlay function block
(record helpers, ranks, windows, modals, `gy__ovl_keys`) goes after the popups' section (after
`gy_popup_end`, 3395), with a forward declaration of `gy__id3` (defined at 6099) at its top.

With `GUICY_NO_OVERLAY`, `GY__LAY_POP` is 1, so `layer < GY__LAY_POP` is today's `layer == 0` and
`gy__mouse_in` is today's tests in today's order, inlined. With overlays and no overlay block and no
modal, the only added work is the `nblk_ovl_prev | kgate` test. The fast branch is exact whenever it
is taken: every entry of `block_prev` is then a popup's, on `GY__LAY_POP`, so "a block on a higher
layer" is "any block, when the current layer is under `GY__LAY_POP`". A window shown for the first
time this frame (no block of it in last frame's list) also takes the fast branch and is right: its
widgets are under only popups' blocks. **The fast test is `nblk_ovl_prev | kgate`, not `novl`**: T4's
hidden scratchpad and folded auto-hide tiles count in `novl` and draw no block, so a test on `novl`
would put every hit test on the slow branch for good. BENCH times the hover frame against main
(section 3).

Every hit test still goes through `gy__at`, so `t_speed_raw_reads` (a) and (b) stay green: this
group has no `gy__inside(..., gy__c.mx, ...)` and no raw `gy__c.mx`/`my` read (the drag reads the
mouse as numbers through `gy__mxr`/`gy__myr`, 2.4). Under the gate the slow branch returns after
`gy__at(r)` was recorded, which only makes a move frame more likely, never less (the move skip stays
exact).

**The modal gate.** `gy__hit_slow` returns 0 when `gy__c.layer < kgate`. `kgate` is written by
`gy_modal_open` and `gy_modal_close` at once (2.6), so a modal opened mid-frame by a button stops
every later widget's mouse in that frame, and a press in the next frame is stopped by the gate, not
by a scrim block that last frame did not have yet. Popups opened inside the modal are on
`GY__LAY_POP`, above `kgate`, and work.

**The wheel under a modal.** Every wheel site takes the wheel only when its `hot` (from
`gy__button_logic`, so from `gy__mouse_in`) or its own `gy__mouse_in` is set: the slider (2734), the
number (2865), W3's vertical slider (3745), range slider (3794) and knob (3877), W3's text box
(4678), the scroll region (4902) and G2's » list (6712). All are stopped by the gate. `gy__wheel_ok`
(2496) is not a hit test. Ctrl+wheel zoom (`gy__zoom_keys`, 8112, in `gy_begin`) still works under a
modal, as the Ctrl+zoom keys do (2.6).

**`gy__wheel_ok` and windows.** It walks every lay from the top down looking for a `GY__L_SCROLL`
that can scroll (2499-2500). A window begun inside a tile's scroll region (1.1 allows it) sits on
that stack above the region, so a slider in the window would refuse the wheel because of a region it
is not in. The walk now stops at the first `GY__L_WIN` lay and at the first `GY__L_POPUP` lay (a
popup opened inside a scroll region is not in it either):

```c
for (i = gy__c.nlay - 1; i > 0; i--) {
    int k = gy__c.lay[i].kind;
    if (k == GY__L_WIN || k == GY__L_POPUP) break;      /* a scroll region under it is not ours */
    if (k == GY__L_SCROLL) { gy__st *st = gy__state(gy__c.lay[i].id); if (st->f1 > st->f2 + 0.5f) return 0; }
}
```

`GY__L_WIN` is a new lay kind appended to the enum at guicy.h:846-847 (after P1's `GY__L_PANE_N`),
under no switch (an unused enum value costs nothing). The popup stop is in both builds: a slider in a
popup opened inside a scroll region now takes the wheel, as the same widget in a popup outside one
does. No test and no golden draws that case today (the done-report confirms with the old goldens
byte-equal); `w5_window_basic` tests both stops.

**`gy__upop` (full, guicy.h:7052-7056).** It treats every `block_prev` entry as a popup. With
window-owned blocks a press on a window would count as "on a popup", and full's press focus (7381)
would not move. It counts only owner -1 entries:
`if (gy__c.block_own_prev[i] < 0 && gy__at(gy__c.block_prev[i])) return 1;`.

**The tile chrome's press focus** (7381-7385): both forms become `gy__hit_ok(r)`
(`pressed[0] && gy__hit_ok(r) && !gy__upop()` under full, `pressed[0] && gy__hit_ok(r)` without), so
a press on a window lying over a tree leaf no longer sets `tfocus` to that leaf. The tab-drag target
loop (7393-7398) tests `gy__at(t->r)`: it becomes `gy__hit_ok(t->r)`, so a tree tab released over a
window finds no target, no drop, no tint. **If T1 is in first,** that block is gone and T1's zone
tests (`gy__at` on guide squares, middle box and strips) become `gy__hit_ok` at the chrome's layer
instead; if this group is in first, T1 writes them so (section 6).

**Click outside a popup** (`gy_end`, 8831-8836) counts only popup-owned entries of `block_cur` as
"inside", so a press on a window never keeps a combo's list open by itself being a block, and a
click on a window outside the list still closes it, as today.

**Raise on press.** In `gy_begin`, after `gy__zoom_keys()` (8249), when `pressed[0]` or
`pressed[1]` and no modal is open: if a popup-owned block of last frame holds the mouse, nothing is
raised and the focus does not move (the press belongs to the popup, which may lie over a lower
window). Else the band slot whose last-frame block holds the mouse and has the highest current layer
is raised and gets the focus (`ofocus`); a press on no overlay sets `ofocus = -1`. This runs before
anything is drawn, so ranks may change here, and the raised slot's widgets see no block above them
in this same frame: one click both raises a window and presses the button under the mouse. Under a
modal nothing is raised. T4 adds its parts (the shown auto-hide panel, `tfocus` for tile overlays,
the hide-on-press rule) to the same pass.

**Covered widgets leave the Tab walk** (the cover rule). When an overlay drew a block last frame
(`nblk_ovl_prev > 0`), `gy__kfocus` does not register a widget whose rect lies wholly inside an
overlay-owned block of last frame on a higher layer than the widget's (current layers), so Tab never
lands on a tree widget hidden under a window. A widget only partly covered stays in the walk (its
outline shows on the visible part). Popup-owned blocks are not counted, so with no overlay the walk
is today's. Cost: one loop over at most 32 rects per focusable widget, only while an overlay drew a
block last frame. A widget that had the focus and becomes covered keeps `kfocus` until the next Tab.

### 2.4 Geometry: clamps, grips, drags

**Clamp for drawing** (`gy__ovl_rect(o)`, px): `w' = clamp(w, tile_w_dip, area_w_dip)`, the same
for h; `x' = clamp(x, keep - w', area_w_dip - keep)`, `y' = clamp(y, 0, area_h_dip - title_dip)`,
where area is the client area in DIPs (`gy__c.w / scale`), `title_dip = GY__S.title / scale`, and
**`keep = 3 * GY__S.row_h / scale`**: three rows of the card always stay inside on the left and
right (an em size, the EVAL's "sizes in font units"; it is 48 DIPs at today's 16-DIP row), and the
title bar always inside at the top and bottom. Then `r` = each edge rounded with `gy__rnd(v *
scale)` (x and x + w rounded, w the difference, so neighbours never gap). The stored DIP rect is
never changed by the clamp, so a window that shrinks and grows back shows the same rect (`w5_clamp`).
`body` = `r` minus the title bar (`GY__S.title`), inset by `GY__S.pad` on the sides and `pad / 2`
top and bottom, as a tile's body is (`gy_tile`, 7462-7464).

**Grips.** A band `GY__S.split` px deep (the divider's grab size, a theme size) inside each edge of
`r`; corners where two bands meet. Hover sets the cursor through speed's `gy__cursor` (4986:
IDC_SIZEWE, IDC_SIZENS, IDC_SIZENWSE, IDC_SIZENESW). The grips and the title test the mouse with
`gy__hit_ok` at the overlay's layer. A press on a grip or on the title bar outside its close button
starts `odrag` (T4 adds its tab rules, t4.md 2.6). Moving starts after `gy__dip(4)` px (an input
distance, not a chrome size: guicy.h:1293), so a click on the title only raises. The press point
and every later position are read with `gy__mxr()` / `gy__myr()` (they set `hit_raw`, so the settle
skip stays off during the drag). While `odrag_on`, `gy__c.active` holds the drag's id
`gy__id3(GY__K_ODRAG, o, 0)`, so no widget turns hot. Each frame the rect is `odrag_r0` plus the
mouse delta in DIPs, on the gripped edges only, then: w and h at least the tile minimum (the far
edge stops, the gripped edge does not push the card), and for a move the clamp's limits. Esc
restores `odrag_r0` and ends the drag. Release ends it. **Capture loss and focus loss**
(`WM_CAPTURECHANGED`, section 6, and `WM_KILLFOCUS`: the shared `WM_SETFOCUS`/`WM_KILLFOCUS` case
at 9089 is split so only KILLFOCUS cancels) arrive in the window procedure, outside any frame,
where a window's rect is out of reach: it is the app's `*r`, which the drag has already written. So
the handler only asks: `ovl[odrag].kq |= 2` ("put back `odrag_r0`"), ends the drag (`odrag = -1`,
`odrag_on = 0`, `active = 0` when it holds the drag's id) and `gy__ask(1)`; the next
`gy_window_begin` writes `odrag_r0` into `*r` and clears the bit (2.5 step 3). Esc, which runs in a
frame, does the same through the same bit, so there is one restore path. (T4's floats keep their
rect in the slot, so for them the handler writes `odrag_r0` back directly.) **The gate:** a move asks
`gy__ovl_may(o, GY_LOCK_MOVE)` at the start, a resize `gy__ovl_may(o, GY_LOCK_SIZE)`; a refusal
shows the note and starts nothing; a locked edge shows no resize cursor (as locked dividers today).
The gate is asked again **every frame of the drag**, with the flags of this frame's begin: if the
app has since locked MOVE (or SIZE for a resize), the drag ends as Esc ends it (the rect put back),
with the note, so a developer lock added mid-drag holds at once.
`gy__move_matters` (9007) returns 1 while `odrag >= 0`, beside today's `tdrag >= 0` (T1 renames that
term; the odrag term is independent of it).

```c
/* a refusal by name: nothing changes; "Locked: <name>" for 2 s. s..end is the shown text (end
   NULL: to the 0). gy__refuse(n) (guicy.h:6195) becomes gy__refuse_txt(<n's first leaf's active tile
   name>, NULL) or "the layout", the same text as today, so its notes and tests are unchanged */
GY__SMALL static int gy__refuse_txt(const char *s, const char *end);
/* the gate for an overlay: windows and modals test their own lock flags and refuse with
   gy__refuse_txt(ovl[o].title, NULL), so the note reads "Locked: Find" for "Find##2".
   T4 adds: tile kinds ask gy__may(root, flags) (the tiles' locks and the layout lock) */
static int gy__ovl_may(int o, int flags);
```

Main already has a `gy__refuse_name(const char *idl)` (guicy.h:4999, P1's divider and dock refusal,
called at 5012 and 5047), so the new helper is named **`gy__refuse_txt`** and the old one is left as
it is. `gy__refuse_txt` is in both builds, right before `gy__refuse` (6195), which calls it (it
writes `lock_msg`, 48 or 96 bytes, and cuts the name to fit).

### 2.5 Inner windows

`gy_window_begin`:
0. **not inside a modal.** When it is called while `gy__c.kgate && gy__c.layer >= GY__LAY_MODAL`
   (inside a modal's body, or a popup opened there; a popup opened outside every modal is refused by
   the same test only when a modal is open, and with no modal a window begun inside a popup is the
   app's error, reported as "gy_window_begin inside a popup"), it is refused: `gy__set_error("GUICy: gy_window_begin
   inside a modal: open a nested gy_modal_open instead", title)`, any slot it had is freed, and it
   returns 0. A window drawn there would sit on a band layer under `kgate`, under the scrim, and take
   no input, so it is never made. A window begun outside every modal while modals are open (an
   app's always-on Find window, begun in its tile code) is drawn as ever, under the scrim, and the
   gate stops its input: that is the modal's meaning;
1. **this begin's flags first:** when the slot for `gy__hash(title, 0x0E1Au)` exists, it stores
   `lock` and `flags` before anything reads them, so every request below is judged by the flags the
   app gives now, never last frame's (a lock the app adds this frame holds this frame). Then, if
   `kq & 1` (the close key, 2.7), `open` is given and `GY_LOCK_CLOSE` is not in the new `lock`:
   `*open = 0`. `kq & 1` is cleared whatever happens (a close the new lock forbids is dropped
   silently: the key already showed no note, since it was allowed when read);
   if `open && !*open`: when the slot exists, free it now (`gy__ovl_free`: its rank a hole until
   `gy_end`, `ofocus` and any drag of it ended); return 0. So a closed window keeps no slot, no rank,
   no layer and no Tab stop however long the app keeps calling begin;
2. finds or makes the slot (a new one takes rank `ztop`, or is pending and returns 0 this frame when
   the band is full mid-frame, 2.2; full pool: `gy__set_error("GUICy: 32 overlays at most", title)`
   and return 0); stores `lock`, `flags` (a new slot), `title`, `seen = frames`; if `r->w <= 0`,
   writes the default rect;
3. applies the slot's requests to `*r`: `kq & 2` (put back `odrag_r0`, 2.4) first; then the key
   moves and sizes (`kdx`, `kdy`, `kdw`, `kdh`), each only when this begin's `lock` still allows it
   (MOVE for the moves, SIZE for the sizes; a refused one is dropped silently), through the drag's
   rules (minimum, clamp limits); clears them all, then reads the rect from
   `*r` (the app may have changed it), clamps it for drawing (2.4), draws the shadow, the card
   (`GY__T.panel`, `GY__T.border`), the title bar (`GY__T.card`, the title in `GY__T.text`, a focus
   outline in `GY__T.accent` when `ofocus` is this slot, a padlock when a lock is set), and the close
   button at the right end of the title (an `GY__I_CLOSE` icon in `text_dim`, `text` when hot, id
   `gy__id3(GY__K_WCLOSE, o, 0)`) when `open` is given and CLOSE is not locked;
4. runs the title drag and the grips (2.4), writing `*r` on a move or resize the gate allowed;
5. pushes a `GY__L_WIN` lay over `body` with a clip pushed against clip 0, saves the caller's layer
   in the lay's `prev_layer` (P1's field, guicy.h:841, written for this kind too), sets
   `gy__c.layer` to the slot's layer, adds the block (`gy__block_own(r, o)`), `gy_id_push`es the
   slot's id, and returns 1.

`gy_window_end`, for `GY_WIN_AUTO_H`, first measures the window's own lay (the top `GY__L_WIN`,
before anything is popped): `content_h = gy__lay_bottom(&gy__c.lay[w]) - body.y + pad`, with `w`
its index, and calls `gy__ask(2)` when it changed (the two-pass rule, as the context menu does at
3354); then it pops lays down to and including that `GY__L_WIN` (a `gy__set_error` when there is
none), restores `prev_layer` and pops the id. The ids of a window's widgets are hashed under
the window's id, so "OK" in two windows are two widgets.

**Open lays.** `gy_end` (8785): before its pop loop (`while (gy__c.nlay > 1) gy__c.nlay--`), any
open `GY__L_WIN` lay is closed with `gy__set_error("GUICy: gy_window_begin without gy_window_end",
...)`. `gy_tile` (7436): its first statements after `gy__init()` are `gy__c.layer = GY__LAY_WIN;`
and, **outside the `in_tile` guard** of P1's skip (7443, which runs only after a tile; a window left
open before the first `gy_tile` would slip past it), a close of every open `GY__L_WIN` lay with the
same error, so a window left open anywhere never swallows the next tile.

**The end-of-frame pass,** one function `gy__ovl_end()`, called in `gy_end` after the popup rules
(8831-8841) and **before `gy__settle` (8854) and before `frames++` (8863)**, so its `seen != frames`
test compares with this frame's number and its asks reach the settle decision: every WIN and MODAL
slot with `seen != frames` is freed (`gy__ovl_free`). For a MODAL slot that also removes its entry
from the modal stack, at any depth, by the compaction rule of 2.6 ("Not begun"); `gy_modal_open`
sets `seen = frames`, so a modal is never freed in the frame it was opened. Last, the rank queue and
holes are applied (2.2).

### 2.6 Modals: input, focus, keys

Modals are windows of kind MODAL with a few more rules. `gy_modal_begin(id, title, w, flags)`
returns 0 unless `gy__hash(id, 0x0E1Au)` is in `modal[]`. Its slot is the one `gy_modal_open`
made, on `GY__LAY_MODAL + i`. Its rect: w DIPs (0: 360) wide, `title + content_h` high (first frame:
`title + 3 * row_h`, then measured), centred in the window, unless the user has dragged it (the slot
keeps x, y once moved). Before its card it draws the **scrim**: one box over the whole window on its
own layer, in the scrim colour of section 3. It adds no block: the modal gate stops everything under
it, from the moment it is opened.

`gy_modal_end`, in this order: (1) the Esc and Enter rules below, while `gy__c.layer` is still the
modal's layer, so `gy__take_key`'s gate lets them through; (2) then what `gy_window_end` does.

- **Opening** (`gy_modal_open`): push the id (5th: `gy__set_error("GUICy: 4 modals at most",
  id)`, and nothing below is done: no gate is set over a dialog that has no slot); make its slot
  (from the modal part of the pool, 2.2, so there is always one; kind MODAL, z = its stack index, layer `GY__LAY_MODAL + i`: no other layer moves)
  and set its **`seen = frames`**, so `gy_end`'s not-begun rule does not close it in the frame it was
  opened, whatever the order of the calls: an app that calls `gy_modal_begin("del")` early in the
  frame and `gy_modal_open("del")` from a button later gets begin = 0 this frame, the modal survives
  this `gy_end`, and begin returns 1 from the next frame on. A modal opened and never begun lives to
  the end of the next frame and is closed there. An id already in the stack is not pushed again (the
  call only sets `seen`). Then: save `kfocus` and `kvis` in `modal_kf` / `modal_kvis`; close every
  popup (`popup_id = 0`: the combo list, the context and edit menus, the split list, `gy_popup`, G2's
  » list; full: `umenu = umact = 0`), and P1's » menu (`gy__fold_close` on the open row, `fold_kf =
  fold_first = 0`); **end every drag**: `active = 0` (a divider, a slider, a W3 knob or range
  slider, a held repeat button: `gy__repeat`'s `held` comes from `active`, so it fires no more, and
  the text box's drag-select), an overlay drag by its Esc rule, and the title drag (with T1:
  `gy__drop_cancel()`; without T1: `tdrag = -1`, and under full `gy__ucancel()`, since the title
  press opened an undo step); clear `focus` (the field lets the keys go; W3's IME follows
  `focus_kind` at `gy_end`, 8842); **set `kgate` to the new modal's layer now**; set `nkf = 0`, so
  the Tab list the next `gy_begin` walks holds no widget drawn before the open; set
  `modal_first = 1`; `gy__ask(2)`.
- **The key gate.** `kgate` is 0 with no modal, else the top modal's layer. `gy__take_key` (1649)
  returns 0 when `gy__c.layer < kgate`; `gy_key_pressed` (1655) likewise. `gy__take_key_raw` is
  today's body without the gate. `gy_begin`'s own reads use `gy__take_key_raw`: the Tab read
  (8256-8257, which runs before `gy_begin` sets `layer`), `gy__zoom_keys` (8112) and
  `gy__ovl_keys` (2.7). So Tab and Ctrl+zoom still work under a modal.
- **The mouse gate.** `gy__hit_slow` returns 0 for every layer under `kgate` (2.3), from the open on.
- **The Tab walk.** `gy__kfocus` registers a widget only when `gy__c.layer >= kgate` (and below
  `GY__LAY_POP`, 2.1). So under a modal the walk holds the top modal's widgets only, and Tab wraps
  inside it. When `modal_first` is set, the first widget that registers at the top modal's layer gets
  `kfocus = ktabbed = id; kvis = 1;` (exactly what a Tab does, so a field takes the typing focus the
  way it does after a Tab, 3107-3108), and `modal_first = 0`, `gy__ask(1)`.
- **Esc**, in `gy_modal_end` step (1): when the Esc key is still unused (a combo inside took its own)
  and the modal does not lock CLOSE: close it. With CLOSE locked, an unused Esc is eaten
  (`gy__take_key`, which passes the gate there) and shows the note (`gy__refuse_txt`).
- **Enter.** `gy__button_impl` (2575) with `accent` inside the top modal records its id in
  `modal_accent`. In `gy_modal_end` step (1) an unused Enter is taken, sets
  `modal_enter = modal_accent` and `gy__ask(1)`; on the next pass the accent button with that id
  returns 1 once and clears it. So the default button works without stealing Enter from a focused
  widget drawn later.
- **Text fields in a modal.** Since W3 every one-line field runs through `gy__field_core` (3082),
  whose key loop (3130-3136) hands each key to `gy__field_key` (3008): Enter sets `GY_EDIT_ENTER`
  and is used (3025), Esc empties a search field with text, else clears `gy__c.focus`, sets
  `GY__EDIT_ESC` and is used (3026-3031). A modal's first widget gets the focus (above), so in the
  usual rename or find dialog Enter would never press the accent button and the first Esc would only
  leave the field. So, under `#ifndef GUICY_NO_OVERLAY`, a field drawn inside the top modal
  (`gy__c.kgate && gy__c.layer == gy__c.kgate`) that is not a number box's typing field
  (`!(flags & GY__FIELD_NUMBOX)`, 3000) changes two keys right after `gy__field_key` returns: Enter
  keeps `GY_EDIT_ENTER` but sets `kev[i].used = 0` again; Esc that did not empty a search field
  (`fs.out & GY__EDIT_ESC`) sets `kev[i].used = 0`, gives the field its focus back
  (`gy__c.focus = id`) and clears `GY__EDIT_ESC` from `fs.out`. Both keys then reach
  `gy_modal_end`'s rules as unused, so Enter presses the accent button and Esc closes the modal (or
  shows the CLOSE note). An app should use the accent button, not `GY_EDIT_ENTER`, for a modal's
  default action. A third change, in the same place and under the same test: just before its
  `gy__kfocus` call (3107), such a field takes the typing focus back when it holds the key focus,
  `if (gy__c.kfocus == id && gy__c.kvis) gy__c.focus = id;`. Without it, a field that has `kfocus`
  and `kvis` but not `gy__c.focus` (cleared by code, or by a click on empty modal space, `gy_end`
  8837, which leaves `kfocus` and `kvis` as they are) would let `gy__kfocus` take Enter and Space
  (2492) and the field throws that result away (`(void)`, 3107); Enter would never reach the accent
  button. W3's number fields without `GY__FIELD_NUMBOX` (`gy_field_float` / `gy_field_int`) follow
  the field rule: Enter still reports `GY_EDIT_ENTER`, so they take the typed value, and the accent
  button is pressed too. A number box's typing field (`GY__FIELD_NUMBOX`) keeps both keys as today:
  Enter takes the typed value, Esc leaves the typing. **W3's multi-line text box** (its key loop,
  4605-4655) keeps Enter (a new line) and Ctrl+Enter (`GY_EDIT_ENTER`); its Esc (4649) in the top
  modal sets `used = 0` and keeps the focus, so Esc closes the modal; it gets the same take-back
  line before its own `gy__kfocus` call. A focused button still takes Enter (2492). Fields outside a
  modal are unchanged, and a modal under the top one gets no keys at all.
- **Closing** (`gy_modal_close`, Esc, the close button): pop the top id, free its slot, set `kgate`
  to the next modal's layer or 0 at once, `kfocus = modal_kf[n]`, `kvis = modal_kvis[n]`,
  **`gy__c.focus = 0`**, `modal_enter = 0` (an Enter meant for the closed modal never presses the
  next one's accent button), `gy__ask(2)`. **Called inside the modal's own body** (the app's OK
  button calls `gy_modal_close` before `gy_modal_end`): `gy_modal_end` then finds its modal no longer
  in the stack and skips step (1) (no Esc or Enter rule runs, so it can never close the modal under
  it), and does only step (2), the lay and id pop. The focus clear is needed: a field in the modal keeps
  `gy__c.focus` after Esc and Enter (above), and once the modal is gone nothing else clears it but a
  press outside it (8837) or a Tab (8262). Left set, it kills every key in the app:
  `gy_key_pressed` returns 0 (1657), `gy__tile_keys` returns early (7115), `gy__kfocus` gives no
  Enter or Space (2491). Open clears it too, so 0 is the state from before the open.
- **Not begun** (in `gy_end` only: a MODAL slot with `seen != frames`), at any depth i of the
  stack, bottom to top so that several go in one pass:
  - **the top one** (i = nmodal - 1): exactly as Closing above, `gy__c.focus = 0` included.
  - **one under the top** (i < nmodal - 1): its focus record moves up to the modal that was opened
    over it (`modal_kf[i + 1] = modal_kf[i]`, `modal_kvis[i + 1] = modal_kvis[i]`); then `modal[]`,
    `modal_kf[]` and `modal_kvis[]` are compacted down over entry i, `nmodal--`, the slot is freed,
    and every modal slot above it is re-indexed (`z =` its new index, so its layer is
    `GY__LAY_MODAL + z` from the next frame). `kfocus` and `kvis` are not touched.
  After the pass `kgate` is recomputed from the stack, and `gy__ask(2)` when anything was removed.
  The re-indexing changes layers only at the end of `gy_end`, where nothing more is drawn this frame
  (the rank rule of 2.2), so no two modals share a layer in any frame and check 20 holds after it.
- **Mouse outside.** A press outside the modal does nothing (no close: dialogs close only by their
  buttons, Esc or ×).

**What this makes buildable: `w3_modal`.** plans/w3.md (703, 764) left the row "`w3_modal` (only
once t4w5 is in): under a modal nothing acts" unbuilt, and its 3.1 (505-507) relies on two things:
every W3 widget gets the mouse through `gy__mouse_in` and the keys through `gy__kfocus` /
`gy__take_key`, which this group gates; and "a repeat button stops firing the frame its `held` goes
0 (a modal opening clears `active`)", which the open's "end every drag" step does. So this group
adds `w3_modal` to tests/w3_tests.inc in its own commit (it lands after W3), under
`#ifndef GUICY_NO_OVERLAY`, listed in gytest's table beside W3's rows (section 4).

### 2.7 Keys and focus: `gy__ovl_keys`

Window keys must work in an app with no tiles at all, and `gy__tile_keys` (7108) runs only inside
`gy__tile_chrome` (7258), which runs at the first `gy_tile` and returns at once on an empty tree.
So the overlay keys are a function of their own, `GY__SMALL static void gy__ovl_keys(void)`, called
in `gy_begin` right after `gy__zoom_keys()` (8249) and the raise on press (2.3), before the Tab read.
It reads the tile key bindings (`gy__c.tkeys[]`, the same table, so `gy_tile_keys_load` rebinds
these too) with `gy__take_key_raw`, in this order:
1. **under a modal, and while an overlay drag is on,** it eats every event that matches a bound tile
   key (so the key marks used and reaches nobody, the modal's own code included; these keys are
   owned by the tile system through `gy_keys_owned`, so no app widget wanted them) and returns. It
   never eats Esc, Enter or Tab (none is a tile key by default; a user who binds one gets it eaten
   only by the tile keys, as today). During an overlay drag Esc is the drag's.
   **While a field has the keys** (`gy__c.focus`, last frame's owner), it does nothing at all, as
   `gy__tile_keys` does nothing then (7115): Alt+Shift+arrows in a window's edit box do not move the
   window (the box leaves Alt keys unused, so `gy_key_pressed` rules stay as today).
2. **`window_focus`:** the cycle is the layout (`ofocus = -1`), then the shown band slots from the
   top layer down; each step raises the one it reaches (`gy__ovl_raise_later`), sets `ofocus` and
   `ofirst = o + 1` (the first widget that registers at that slot's layer in `gy__kfocus` gets
   `kfocus = ktabbed = id, kvis = 1`, as `modal_first` does). T4 adds its tile overlays and the tree
   leaf to the cycle.
3. **when `ofocus` is a WIN:** `swap_*` asks `gy__ovl_may(o, GY_LOCK_MOVE)` and adds ±16 DIPs to
   `kdx`/`kdy`; `grow` / `shrink` ask `GY_LOCK_SIZE` and add ±16 to `kdw`/`kdh`; `close` asks
   `GY_LOCK_CLOSE` and sets `kq |= 1` (a window last begun with `open == NULL` has no close: the key
   is eaten with no effect); the next begin applies them (2.5 steps 1 and 3). `focus_*`: `ofocus = -1`
   and the key is **not** taken, so `gy__tile_keys` acts on the tree with it in the chrome, as if the
   tree had had the focus. `zoom`, `flip`, `next_tab`, `tab_menu` (and full's `lock`) are eaten with
   no effect. `reset` and full's `undo` are left to the tile keys (they are layout actions); so are
   T4's keys (`float`, `scratch`, `scratch_send`, `autohide`, `autohide_show`), which act on the
   tree's focused tile (`tfocus_tree`) while a window has the focus, as the `focus_*` keys do.
   T4 handles `ofocus` of its own kinds in `gy__tile_keys` (t4.md 2.8), so this step skips them.

`gy__tile_keys` gets one first line, before the » list's eat (7110) and before today's
`gy__c.focus` return (7115): `if (gy__c.kgate || gy__c.odrag_on) { eat as step 1; return; }`, for
a modal opened mid-frame before the chrome runs (`gy_begin` already ate the keys of a modal that
was open at the frame's start). With no modal and no drag the function goes on unchanged, so an edit
box in a tile still keeps every tile key from acting, as today.

`GY__TA_WINDOW_FOCUS` is appended to the default build's `GY__TA_*` list (943-948) after the
entries present when this group lands (G2's `GY__TA_TABMENU` today; T1's `GY__TA_MOVE` and T2's keys
if they landed first), keeping T1 2.2's rule that the default actions are a prefix of the full
build's: full's `GY__TA_LOCK, GY__TA_UNDO` stay below it under `GUICY_TILING_FULL`. `gy__tkey_names`
(5838) gets `"window_focus"`, the defaults (5826) `A | GY_KEY_F3`. FULL's mid-drag refusal and
`gy__ubegin` index ranges (7124, 7128) do not list it: it changes no layout.

When a window that had the focus is freed, `ofocus = -1` (T4 adds: `tfocus = tfocus_tree`).

---

## 3. How it fits with the rest

**Locks and the gate.** Every user path on a window or modal goes through `gy__ovl_may`, which reads
only the flags of the app's latest begin: drags and grips, the key moves and sizes, the close button
and the close key, a modal's Esc and its title drag. A refusal changes nothing and shows the 2 s
note ("Locked: Find"). Developer flags are final: nothing the user does writes `lock` or `flags`.
`gy_layout_lock` does not touch windows or modals (Q17, decided). No tile lock changes.

**Scaling (D1).** Rects are stored in DIPs and turned into px each frame (2.4); a zoom, a font
change or a monitor change keeps every DIP rect and moves its pixels. The drag threshold
(`gy__dip(4)`), the 16-DIP key step and the default sizes are DIPs (input distances and app sizes);
every drawn size is from `GY__S` (title, pad, line, radius, inset, split for the grips, `row_h` for
the keep-inside band).

**Keyboard.** Everything is one key away: Alt+F3 reaches every window, and its first widget then
has the key focus; the move, size and close keys act on it; every window widget is in the Tab walk
in the app's call order; a modal narrows the walk to itself; the cover rule keeps hidden widgets out.

**Theme.** No new theme field. Cards `panel`, title bars `card`, borders `border`, shadows `shadow`,
focus outlines `accent` (green), the modal title in `heading` (gold), the close icon `text_dim` /
`text`. No red, no teal. **The scrim** is `GY__T.shadow`, except in high contrast, where `gy__theme`
sets `shadow = 0`: there the scrim is `gy__sys(COLOR_GRAYTEXT)` at alpha 128, premultiplied at draw
time (no new field; read from the `high_contrast` flag), so the dim shows in every HC scheme and
keeps the modal's own system colours readable. Window shadows are not drawn in HC; their `border`
(`COLOR_WINDOWTEXT` there) outlines them, as HC popups are outlined today. An app theme with
`shadow = 0` outside HC gets no dim, as its popups get no shadow (README note).

**Dirty tiles.** Everything is ordinary instances; a moved window changes the instances over its
old and new rects, so exactly those 64 x 64 tiles redraw, and a dirty-tile frame equals a full
redraw (`w5_dirty`). Opening a modal draws the scrim over the whole window, so that frame is a full
redraw (the half-dirty rule picks the plain path); closing it is one too. The layer byte feeds the
hash, so a raise redraws the tiles of both windows and nothing else.

**Speed (the carry and the skips).** New frame-written state that drawing reads goes into
`gy__carry` (799-822), each in its size group, the overlay ones under `#ifndef GUICY_NO_OVERLAY`:
- 8-byte group: `uint64_t ovl`, a hash of `ovl[]` (every byte of every slot, **with `seen`
  zeroed** in the copy that is hashed, as `gy__carry_same` zeroes `st.seen` (8756) and normalises
  `tl[].seen` (8761); a slot that was not begun is already freed by `gy__ovl_end` when the end-of-frame
  carry is taken, so `seen` adds nothing the rest of the slot does not show; every begin rewrites
  `seen`, so hashed raw it would differ
  between a move frame's start and end whenever a window is shown and the settle skip would never
  fire; T4's fields once appended are hashed raw, since none is rewritten per frame), `novl`,
  `nband`, `ztop`, `raise_q`, `nraise`, `rank_holes`, `modal[]`, `modal_kf[]`, `modal_kvis[]`,
  `modal_enter`, `odrag_r0`;
- 4-byte group: `ofocus`, `ofirst`, `kgate`, `nmodal`, `modal_first`, `odrag`, `odrag_edge`,
  `odrag_on`, `nblk_ovl`, `modal_spare[3]`: twelve ints, an even count, because the struct's 4-byte
  run is even in both builds today (36 default, 42 with full's six) and an odd addition would leave a
  4-byte tail hole before the 8-aligned end. `modal_accent` is not in the carry: it is written and
  read inside one frame (an accent button records it before `gy_modal_end` reads it) and reset at
  each `gy_modal_begin`, so nothing a later frame draws reads it;
- `block[8]` (814) becomes `block[GY__BLOCKS]`, and `signed char block_own[GY__BLOCKS]` joins the
  char arrays at the end (`lock_msg` and `more_keys`: 48 + 16 + 40 = 104 bytes default, 96 + 16 + 40
  = 152 full, both multiples of 8, so no tail hole; with `GUICY_NO_OVERLAY` 48 + 16 + 8 = 72 and
  96 + 16 + 8 = 120). `gy__carry_take` (8188) fills them from the `_cur` or `_prev` lists as it does
  the rects (8220-8221).
`t_speed_carry_fields` (speed_tests.inc:927) gets the terms `8 * sizeof(gy__ir)` ->
`GY__BLOCKS * sizeof(gy__ir) + GY__BLOCKS` (both builds), and under `#ifndef GUICY_NO_OVERLAY`
`+ sizeof(uint64_t) + 12 * sizeof(int)`; the done-report gives `sizeof(gy__carry)` in all four build
lines (default, full, and each with `GUICY_NO_OVERLAY`). Its `CF(...)` list gains `ofocus`, `kgate`,
`odrag` and one `ovl[0].x` change, and a check that changing only `ovl[0].seen` gives "same". `gy__move_matters` returns 1 while
`odrag >= 0` (2.4). The move and settle audits (`speed_move_audit`, `speed_settle_audit`) gain three
scenes: a shown window with widgets, a window being dragged, and an open modal over the tile scene;
and `speed_settle_audit` **requires at least one skipped settle** over its moves in the shown-window
scene (`settles_skipped` grows), so a carry field that changes every frame cannot hide.

**Idle and the hot path.** No timer, no animation, no hover delay. Nothing new runs per pixel. Per
frame: `gy__ovl_keys` (a few compares with no overlay), the raise-on-press pass (only on a press),
and the rank pass in `gy_end` (only with band slots). Idle stays 0 frames and 0 presents
(`w_w5_idle`).

**Per-widget costs, named for BENCH.** BENCH's hover and full-redraw runs at 1540x950 with **0
overlays**, with **4 shown windows** (over the four-tile scene with its widgets) and with **an open
modal** list each one explicitly:
1. **the cover rule in `gy__kfocus`**: per focusable widget, a loop over the overlay-owned blocks of
   last frame (at most 32), only when `nblk_ovl_prev > 0`; with 0 overlays it is one compare;
2. **the owner lookup in `gy__hit_slow`** (`gy__blk_layer` per block entry): per hit test, a loop
   over at most `GY__BLOCKS` entries, only when `nblk_ovl_prev > 0` or `kgate > 0`.
BENCH gives the hover frame time and the full-redraw time for all three runs, and the 0-overlay
numbers next to main's from the same machine and build flags; a 0-overlay change beyond the
run-to-run noise BENCH already records is a finding to fix, not to report (the S3 gate's inlining).

**Outside dependencies.** None. Cursors come from USER32 as today.

---

## 4. Tests

New tests go in `tests/w5_tests.inc`, listed in gytest's table after the newest group's;
`w3_modal` goes in `tests/w3_tests.inc` beside W3's rows.

**The golden table's cap.** gytest holds at most 256 golden names (tests/gytest.c:412-421,
`g_names[256]`, `g_nh < 256`, and 567 appends with no bound), and names past it are dropped without
a word. hashes.txt has 117 today and wave B adds many. **This group raises it, in its first commit,
unless another group already has**: one `#define GT_MAXGOLD 1024` used by both arrays and every
loop, and `load_hashes` prints ` FAIL golden table full at <name>` and sets the exit code when a line
is left unread, and the append at 567 checks the cap the same way. The same for
`hashes-old-theme.txt`. Every test draws with the 3 kernels, which must agree byte for byte, and
checks its hash (and, for the look checks, the old-theme hash under `--old-theme`). All run off
screen except the `w_` ones, which run on gytest's own desktop with `--windowed`. "check" means
`gy__ovl_check() == 0` (and `gy__tn_check() == 0` in tile scenes). The scene is a 1540x950
off-screen frame with G2's four-tile scene (Picker, Preview, Log, Settings) unless named.

| test | proves | how |
|---|---|---|
| `w5_layers_neutral` | the layer renumbering is look-neutral | every existing golden byte-equal in the same run (the suite itself); here: a frame with a combo open, a context menu, W3's edit menu, W3's split list and a tip: the `ord` list's layer sequence is non-decreasing, every popup instance has layer `GY__LAY_POP`, tips `GY__LAY_TIP`; `--old-theme` hashes unchanged; P1's layer tests (p1_tests.inc 487, 631, 673, 677, now written with the names) pass in both builds and are the `GUICY_NO_OVERLAY` half of this proof (there the names are 1 and 2), since `w5_*` is compiled out there |
| `w5_window_basic` | inner windows | a window "Find" with an edit and two buttons over the tiles: `gy_window_begin` returns 1; a title drag writes `*r` (+100, +50 exact at scale 1); a 3 px drag moves nothing (the `gy__dip(4)` rule); a corner drag by (-2000, -2000) sizes it to the minimum; a move past the left edge stops with `3 * row_h` px inside; Esc mid-drag restores `*r` byte-equal; × sets `*open = 0`, the next begin returns 0 and the slot is freed in that call (`novl` down by one, no Tab stop, no rank after `gy_end`) while the app keeps calling begin; not begun for a frame: slot freed; **the close key** with the window focused: `kq` set, the next begin writes `*open = 0` and returns 0, the slot is freed in that call, `kq` clear; the same when the app's begin comes before `gy_begin`'s key read in the frame order (the close lands in the next frame's begin); a window begun with `open == NULL`: the close key eaten, nothing changes; **the wheel inside a window begun inside a tile's scroll region** (a region that can scroll): a slider and a number in the window take the wheel (values change by one step) and the region's offset is unchanged; the same slider in the region outside the window refuses it as today; a slider in a `gy_popup` opened inside the region takes the wheel (the popup stop); `GY_WIN_AUTO_H`: h = title + content after the second pass; **no tiles at all:** the same window in an app that never calls `gy_tile`: drag, keys and close work; **freed mid-drag:** the window not begun (and, separately, `*open = 0` by code) while its title drag is on: `odrag` -1, `active` 0, check 20 holds, and a new window that takes the same slot next frame is not dragged; `gy_modal_close` called in the body before `gy_modal_end` with a modal under it: the one under stays open; golden `w5_window` |
| `w5_window_locks` | window flags are final | MOVE, SIZE, CLOSE each: drags, grips, × and the move, size and close keys refused, `*r` and `*open` byte-equal, the note shows "Locked: Find" for a window titled "Find##2" (`gy__refuse_txt`); no resize cursor on locked edges (speed's cursor record); `gy_layout_lock(1)` does not stop a window move (Q17); **a lock added late:** the close key pressed, then the app's next begin adds `GY_LOCK_CLOSE`: `*open` stays 1; the move key pressed, then MOVE added in the next begin: `*r` unchanged; a title drag under way when the app adds MOVE: the drag ends that frame with `*r` back at the press rect and the note |
| `w5_window_z` | windows share z | two windows overlapping by 100 px, a button in each: a click in the overlap counts on the top one only; a click on the lower one's free part raises it (ranks swap) and counts on it in the same frame; every instance of the top window has a layer above every instance of the other; a combo opened in the lower window draws above both (`GY__LAY_POP`) and picks; a press on the combo's list where it lies over the upper window raises nothing (ranks unchanged) and picks; `gy_window_raise` (applied next frame); a window begun inside a tile's code is not clipped by the tile (its instances' clips equal the window's own) |
| `w5_rank_frame` | ranks never change mid-frame | in one frame: a window begun for the first time after another was drawn, `gy_window_raise` of a lower window, and a window not begun: after each call the layers of the instances already in `ord` are unchanged and no two used slots share a layer; after `gy_end`: ranks dense, the raise applied, and `passes` > 0 (the ask); the next frame's `ord` is non-decreasing by layer; **free then create:** with five windows, stop beginning rank 1 and begin a new window in the same frame: it takes rank 5 (`ztop`), not 4; with 32 windows, close one below the top **by `*open = 0` before its begin** (so its slot is freed in that begin and the pool has room; a window merely not begun is freed only at `gy_end`, and the new begin would then meet "32 overlays at most") and begin a new one later in the same frame: it is pending (begin returns 0, no error, no instances, no block), and after `gy_end` it has rank 31, the ranks are dense, and the next frame draws it; check after each `gy_end` |
| `w5_cover_hit` | layer-0 code is blocked by windows | a window over part of Preview: a press on the window sets `ofocus` to it and leaves `tfocus` as it was (no press focus through the window); a tree tab (Log) dragged and released over the window: no swap, no stack, the line byte-equal, no TIP-layer tint instance in that frame; dragged on to a free part of Preview it drops as today; a tree widget wholly under the window is not in `kf[]` (counts), one partly under is; a press on the window while full's title menu is open counts as "not on a popup" (`gy__upop` 0) and moves the press focus as today's rule does elsewhere (gytest_full); with no window, a counter of `gy__hit_slow` calls stays 0 over a hover frame and the cover rule's loop never runs (counts) |
| `w5_keys` | keyboard reach | two windows and the tile scene, no mouse: Alt+F3 focuses the top window (`ofocus`, and its first widget has `kfocus` with `kvis`), again the other, again the layout (`ofocus` -1), every raise shown on the next frame; with a window focused: the `swap_right` key x3 = +48 DIPs on `*r`, `grow` = +16 on w and h, the `zoom` key eaten (tzoom unchanged, `gy_key_pressed` 0), `focus_right` gives the focus back and moves the tree focus right in the same frame; the keys are read from `tkeys[]`, so the test passes before and after W2a.0's moved defaults; `gy_tile_keys_load("window_focus=Ctrl+F3")` rebinds it, Ctrl+F3 then steps the focus and Alt+F3 reaches `gy_key_pressed`; `gy_tile_keys_save` writes `window_focus=Ctrl+F3;` |
| `w5_modal` | modal input | a modal "Delete?" with an edit, Cancel and an accent OK over the tile scene with a background button: clicks on the background button and on tiles count 0; the wheel under it moves nothing at each wheel site of 2.3 (a scroll region's f0, a slider, a number, W3's knob and text box: values unchanged); Ctrl+wheel still zooms; with the modal's edit holding the focus (`gy__c.focus` set, as after its open), Alt+Left and Alt+F3 do nothing (line byte-equal, `ofocus` unchanged) and are eaten (`gy_key_pressed` of them inside the modal is 0); the same with no widget focused; `gy_key_pressed('D')` is 0 outside the modal, and 1 inside it once Tab has moved the key focus to Cancel (with the edit holding the typing focus `gy_key_pressed` is 0 everywhere, guicy.h:1657, and 'D' types into the edit); the Tab walk count equals the modal's 3 widgets and wraps; the edit has the focus on open and takes "abc"; **with the edit focused:** Enter presses OK once (counts), the edit's return has `GY_EDIT_ENTER`, and the edit keeps the focus; opened again, one Esc closes it; a `GY_FIELD_SEARCH` field with text: the first Esc empties it and the modal stays, the second closes it; **with a button focused** (Tab moved to Cancel): Enter presses Cancel and OK counts 0; **with the typing focus cleared** (`gy__c.focus = 0` by code after the open, `kfocus` and `kvis` left on the edit): the edit takes the typing focus back on its next draw, Enter presses OK once, Esc closes it; the same after a click on empty modal space (`gy_end` 8837 clears `gy__c.focus`); **with nothing focused** (`kfocus = kvis = focus = 0` by code): Enter presses OK once, Esc closes it; **a number box in the modal**, typing a value: Enter takes the value and OK counts 0 in that frame, Esc leaves the typing and the modal stays open; **W3's text box in the modal:** Enter types a new line and OK counts 0, Esc closes the modal; the same edit outside any modal: Enter is used by it and Esc clears its focus, as today; afterwards `kfocus` and `kvis` are as before it opened; **after Esc from the focused edit, and after Enter -> OK -> `gy_modal_close`:** `gy__c.focus` is 0, `gy_key_pressed('D')` outside returns 1 and Alt+Right acts on the tiles; golden `w5_modal` (scrim) |
| `w5_modal_midframe` | the gate holds from the open | a background button whose handler calls `gy_modal_open`, then three more background widgets in the same frame: none of them takes a key or the mouse in that frame (an Enter queued for the last one is not used by it; a hover on one is not hot); the next frame: a press on a background button counts 0, Tab walks the modal's widgets only, the modal's first widget has the focus; `kgate` equals the modal's layer right after the open call; **begin before open:** the app calls `gy_modal_begin("del", ...)` first (returns 0) and `gy_modal_open("del")` from a button later in the same frame: after that frame's `gy_end` the modal is still open (`nmodal` 1, `seen` = that frame), the next frame's begin returns 1 and the checks above pass in that order too; a modal opened and never begun: still open after the opening frame's `gy_end`, closed by the next frame's `gy_end` (`nmodal` 0, slot freed, `kgate` 0, `kfocus` back) |
| `w5_modal_nested` | modals stack | a confirm opened from inside the first: the first's buttons take no click, Esc closes only the confirm, then the first again; **a non-top modal not begun:** three modals A, B, C stacked, the app stops beginning B for a frame: after `gy_end`, `modal[]` is A, C, C's `z` is 1 and its instances are on `GY__LAY_MODAL + 1` from the next frame, `kgate` = that layer, check 20 holds, no two modals share a layer in either frame; closing C then gives back the focus from before B opened, closing A the one from before A; the same with A and B both not begun in one frame; a combo inside the top modal opens above it and picks; `GY_LOCK_CLOSE`: Esc and × refused with the note, `gy_modal_close` closes it; a modal opened while a window was raised mid-frame stays above it; **a window inside a modal:** `gy_window_begin` called inside the top modal's body returns 0, `gy_last_error` names it, no slot and no instances; a window begun outside, in tile code, while the modal is open is drawn under the scrim and a click on it counts 0 |
| `w5_modal_cancels` | a modal stops drags and popups | in progress when the modal opens: a divider drag, a title drag (without T1: `tdrag` -1 after, and in gytest_full the undo ring unchanged; with T1: T1's cancel), a window drag, a slider drag, a W3 knob drag, a held W3 repeat button and a text box drag-select: `active` 0, the line, the window rect and every value byte-equal to before the drag, the repeat fires 0 more; open when the modal opens: a combo list, W3's edit menu, W3's split list, G2's » list, P1's » menu and (full) the title menu: all closed in that frame |
| `w5_hc` | high contrast | the window and modal scene with high contrast on: the scrim instance exists, its colour is GRAYTEXT at alpha 128 premultiplied, no shadow instances, borders are WINDOWTEXT; golden `w5_hc`; off again: the normal goldens |
| `w5_dirty` | dirty tiles stay exact | the `run_tiles` check on four scenes: a window moved 1 px a frame for 20 frames, a raise (two frames: the ask and the raised one), a modal opened and closed, a window freed mid-frame: every frame with tiles on equals tiles off; dirty counts printed |
| `w5_scale` | DIPs everywhere | the window and modal scene at factors 1, 1.25, 2 with the synthetic font: rects in DIPs equal at every factor, px = the 2.4 rounding; `w5_clamp`'s case at each factor; goldens `w5_125`, `w5_200` |
| `w5_clamp` | DIP rects survive the window | a window at x 1200 DIPs; the frame shrinks to 800 x 600: drawn rect inside (`3 * row_h` px on screen, title inside), stored `*r` unchanged; grows back: drawn rect equals the first one; the same with zoom 2.0 then 1.0 |
| `w5_speed` | the speed rules hold | `speed_raw_reads` green with this group's code (named here so a failure points at it); `speed_carry_fields` with the new sum; the three new audit scenes in `speed_move_audit` and `speed_settle_audit` (a skipped move or settle with a window shown, dragged, or under a modal gives the same frame as a run one); the same under `--speed-off` |
| `w5_lock_fuzz` | windows and modals under random input | 10,000 events (moves, presses, releases, wheel, the window keys, Tab, Esc, Enter, opens and closes of modals and windows by code, raises) over two windows (one MOVE+CLOSE-locked) and a modal button: after each frame check (20, 21), no locked window's `*r` or `*open` changed by a user event, `kgate` equals the top modal's layer; over the run each unlocked window was moved, sized and closed at least once (counts) |
| `w3_modal` | under a modal nothing W3 has acts (w3.md 703) | a modal over W3's scene (every W3 widget: switch, tri-state, radio, toggle, split button, repeat button, link; step, log, vertical and range sliders, knob, spinner; password, number and search fields, the edit menu field, the text box): clicks, drags, keys (typed text, arrows, Enter, Space, the IME commit by `gy_input_char`) and the wheel change no value and open no popup; a repeat held when the modal opens fires 0 more; a field focused before the open has lost the keys (`gy__c.focus` 0) and the typed characters go to the modal's own edit |
| `w_w5_idle` | 0 CPU at idle | windowed, on gytest's desktop: the scene with two windows and an open modal; after it settles, 0 frames and 0 presents over **5 s** (the relaunch budget: w_full_idle and w_p1_idle rest 5 s too) |
| `w_w5_capture` | real messages | windowed: a window title drag by posted `WM_LBUTTONDOWN` / `WM_MOUSEMOVE`; `ReleaseCapture` mid-drag (a real `WM_CAPTURECHANGED`) restores the start rect (through `kq & 2` at the next begin: `*r` equals the rect before the press); a real `WM_KILLFOCUS` does the same and a `WM_SETFOCUS` does not; our own button-up's `ReleaseCapture` does **not** cancel (the drag ends at its place); Alt+F3 by posted `WM_SYSKEYDOWN` focuses a window and the window gets no system menu |

**The windowed budget.** `--windowed` runs in two relaunched halves (`--half1`, `--half2`,
gytest.c:446-534), each with its own 300 s; BENCH's W3 section gives about 235 s default and 265 s
full in all. This group adds two rows, about 6 s each with the 5 s rest. The done-report gives both
halves' times; a half over 270 s is a finding (move a row, or split further).

Builds: clang and MinGW gcc build `guicy.o` and the examples at `-Wall -Wextra -Werror`; also with
`GUICY_NO_OVERLAY` (gytest too, every pre-existing test passing with its old golden, `w5_*` and
`w3_modal` compiled out). Every helper a build does not call is `GY__FN`. The full matrix after the
merge (EVAL change 30) runs through `python -I tools/low.py`: `gytest`, `--old-theme`,
`--speed-off`, `--no-more`, `gytest_full`, `--windowed` on its own desktop; the whole output is
grepped for " FAIL" and the exit code checked. The done-report lists the measured kB,
`sizeof gy__ovl` and `sizeof gy__c` before and after, the BENCH runs of section 3, the layer grep's
empty result (2.1), and both windowed halves' times.

**Demo page.** examples/demo.c gets a **"Windows"** page in its chips (`pages[]`, demo.c:171, today
four entries; if T1's page table is in first, one row appended to it): a check "Show the Find
window" (an inner window with an edit and two buttons, movable and closable), a "Note" window locked
with `GY_LOCK_MOVE | GY_LOCK_CLOSE` (its padlock shows), a button "Delete the picture..." that opens
a modal with an edit for the name, Cancel and an accent "Delete", and hint lines in `text_dim`:
"Alt+F3: step through the windows", "Alt+Shift+arrows move the focused window, Alt+= / Alt+- size
it", "Esc closes the dialog, Enter presses its green button" (key names read from the bindings, so
they follow W2a.0). `--shot +w5` maps to the page with the Find window and the modal open
(demo.c:796's chooser gets the name). demo.exe is the default build (build.cmd:27), which has all of
this group.

---

## 5. Size estimate (kB = 1,000 bytes, `guicy.o`, `GUICY_NO_GPU`)

| part | kB |
|---|---|
| layers by name, `gy__unblocked` / `gy__hit_ok` / `gy__hit_slow`, block owners, the modal key and mouse gate, `gy__take_key_raw`, the chrome sites, `gy__upop`'s owner test | 1.0 |
| the overlay record, band ranks, the raise queue, `gy__ovl_check`, clamp, grips, drags, `gy__ovl_may`, `gy__refuse_txt` | 2.6 |
| inner windows (key requests included) | 1.8 |
| modals: scrim (HC colour), stack, focus, Esc / Enter, the field and text box branches | 1.7 |
| `gy__ovl_keys`, `window_focus`, F-key names | 0.5 |
| the cover rule in `gy__kfocus`, the wheel walk's stops, raise on press | 0.4 |
| **total** | **about 8.0** |

Past steps came in 1.2 to 2.4 times their estimates, so 8-19 kB is the honest range. Static data:
about +7.2 kB bss (2.2). `GUICY_NO_OVERLAY` takes it all out.

---

## 6. Dependencies on other groups

- **speed, P1, G2, full, W3 (main):** rules and code this group builds on; nothing they must
  change. Their tests stay green: `speed_raw_reads`, `speed_carry_fields` (new sum), P1's fold
  tests (the » menu closes on a modal open), W3's rows plus `w3_modal`.
- **T1 (lane A, either order).** No dependency. Where both touch code, whichever lands second
  writes the join:
  - **Capture loss.** T1 adds `case WM_CAPTURECHANGED` with `own_release` set around our own
    `ReleaseCapture` (9064) (t1.md 666, 1431). If this group lands first, it adds exactly that case
    and flag (T1's text), with only the `odrag` cancel in it; T1 then adds `gy__drop_cancel()` beside
    it. If T1 is in, this group adds its `odrag` cancel to T1's case.
  - **Drop-zone hit tests.** T1's zone tests are `gy__at` on main's terms; with windows they must be
    `gy__hit_ok` (a zone under a window is not offered). The one that lands second converts them.
  - **A modal cancels the title drag:** T1's `gy__drop_cancel()` when T1 is in, else `tdrag = -1`
    plus full's `gy__ucancel()` (2.6).
  - **Id kinds and the `GY__TA_*` list:** this group's kinds are 0x6230-0x6232 (no clash with T1's
    0x6208/0x6209); `GY__TA_WINDOW_FOCUS` is appended after whatever entries are in (2.7).
  - **`pages[]`:** appended to T1's table if it is in, else to today's array.
- **T2:** text overlap only (`GY__TA_*`, `gy__tile_keys`' first lines).
- **T4 (lane A, after T2 and after this group).** Builds on everything here; t4.md lists what it
  appends: `GY__O_FLOAT`, `GY__O_AUTO`, its fields at the end of `gy__ovl`, its kinds from 0x6238,
  its parts of the raise-on-press pass and of `window_focus`, codes 18 and 19 in `gy__tn_check`,
  its part of 21, `GY__LAY_AUTO`'s use.
- **T5, T3:** no contact with this group (they meet T4).
- **G1 (wave A):** sizes its layer handling by `GY__LAYERS` (2.1); nothing else.
- **W2:** menus inside windows and modals work through the popup layer; the moved defaults (3.4a)
  do not touch Alt+F3; `w2_default_keys`' no-Alt-letter loop covers `window_focus`.
- **W1:** text overlap (`gy__c` members, `gy_end`); its widgets get the gate through `gy__mouse_in`
  and `gy__kfocus` like every widget. W1's `WM_MOUSEHWHEEL` (EVAL change 23) is a wheel site
  through `hot`, so the gate covers it.
- **W4, W6:** pickers open as popups (above windows); W6's pop-out of a window starts from its slot.

---

## 7. Risks

1. **The layer move.** Popups move from layer 1 to 38. Any code that tests `layer == 1` or
   `layer > 0` by number is wrong after; the build-time grep `layer *[=!<>]=* *[0-9]` finds the
   sites of 2.1's table today and must find none after. `w5_layers_neutral` and the whole golden
   set guard the look; a group that lands later with a literal layer fails the grep in the
   done-report.
2. **The hover frame.** `gy__mouse_in` runs for every widget; the split into `gy__unblocked` must
   stay inlined (`GY__HOT`), and BENCH compares the 0-overlay hover time with main's.
3. **Widgets after the last `gy_tile` or inside a window left open.** Today they land in the last
   tile's lay; `gy_tile` and `gy_end` now close an open `GY__L_WIN` lay with an error, so a missing
   `gy_window_end` is reported, never silent.
4. **A raise from a key or code shows one frame later** (2.2, deferred ranks). The frame is asked for
   at once, so the delay is one present, never an idle wait; `w5_rank_frame` checks it.
5. **The block list was in speed's carry**; growing it changes `gy__carry` and its size test, named in
   section 3 so the sum and `gy__carry_take` move together.
6. **Alt+F keys** reach `DefWindowProc` as `WM_SYSKEYDOWN`; `gy__handle` already takes them
   (9068-9070) and lets only Alt+F4 through. `w_w5_capture` checks Alt+F3.

---

## 8. User decisions

1. **Does `gy_layout_lock(1)` lock inner windows too?** (Q17.) Decided by default: tiles only, so a
   kiosk layout can still have a movable Find window.

No other open question: Q15, Q16 and Q18 are T4's (t4.md 8).

---

## Master Control wave B review (2026-11-30)

Every EVAL point that names T4, W5 or T4W5, and where this group answers it. Points that live in
the tile kinds are answered in t4.md's section of the same name.

| EVAL point | the fix | where |
|---|---|---|
| t4w5 item 1 / change 9: `gy__hit()` collides with speed's `typedef struct gy__hit` (guicy.h:823 on main) | renamed `gy__hit_ok` in code, tests and greps | 2.3 |
| item 2 / change 10: `gy__mouse_in` must stay `GY__HOT`, today's order, BENCH timing | `gy__unblocked` (inline) + `gy__hit_slow` (cold); fast branch is main's tests in main's order; BENCH 0-overlay hover vs main | 2.3, 3 |
| item 4 / change 12: blocks are 8, not 4; the carry and its sum | `GY__BLOCKS = GY__OVL + 8`; carry `block[GY__BLOCKS]` + `block_own`; the `t_speed_carry_fields` terms | 2.3, 3 |
| item 5 / change 12: the layer table was 0.5.0's; W3's popups | redone on main: 14 grep sites plus 5307's `!layer`; W3's three popups go through `gy__popup_lay` and are covered by its row | 2.1 |
| item 6 / change 12: no `gy__inside(..., mx, my)` local | none in this group; the tab-drag target uses `gy__hit_ok`; every number through `gy__mxr`/`gy__myr` | 2.3, 2.4 |
| item 7 / change 12: `gy__upop()` counts every block | only owner -1 entries | 2.3 |
| item 11 / change 32: check numbers | the band's invariants are codes 20 and 21 in `gy__ovl_check` (T4: 18, 19 in `gy__tn_check`); nothing in main's 10-17 or T1/T2/T5/T3's ranges | 2.2 |
| item 13: `WM_CAPTURECHANGED` | one case, T1's text and `own_release`; whichever lands second joins it | 2.4, 6 |
| item 14 / change 35: idle tests rest 60 s | `w_w5_idle` rests 5 s; `--windowed` halves' times in the done-report | 4 |
| "48 DIPs of the card stay inside" is a chrome size in DIPs | `3 * GY__S.row_h` (em); the grip band is `GY__S.split` | 2.4 |
| change 16: one critic round on the delta; a demo page | the critic round below; the "Windows" page with `--shot +w5` | 4, Critic round |
| Rules and QUESTIONS: Q17 as decided; developer flags final; no teal | unchanged and restated | 0, 3, 8 |
| Goldens: the layer byte, timing risk | `w5_layers_neutral`; BENCH runs | 2.1, 3 |
| G1 must use `GY__LAYERS` | the enum keeps the name; G1's popup layers by name | 2.1, 6 |
| W3's `w3_modal` left unbuilt | built here, and why it works (gate + `active = 0` on open) | 2.6, 4 |
| lane C split (section 3 of the EVAL) | this file: no tile drag code, cut after W3 | header, 0, 6 |
| change 30: the matrix after the merge | named in section 4 | 4 |
| change 33 / Q25: keys follow W2 3.4a | every key named by action; Alt+F3 has no letter; `gy__tkey_def` if W2a.0 is first | 1.3, 2.7 |
| change 34: demo pages for every group | "Windows" page; demo.exe is the default build, so no demo_full is needed | 4 |
| change 36: id kinds | 0x6230-0x6232, in T1's duplicate check | 2.2 |
| the brief's speed rules (raw mouse, `gy__ask`, carry) | all reads through `gy__at` / `gy__mxr`; frames through `gy__ask`; carry fields and sums | 2.3, 2.4, 3 |

**Found in the rebase beyond the EVAL.**
- Window keys could not live in `gy__tile_keys` alone: it runs only in the tile chrome, which an app
  without tiles never reaches. They are `gy__ovl_keys` in `gy_begin` (2.7), and a window's key
  moves are queued into the slot because the rect is the app's (`kq`, `kdx`.. replace `close_q`).
- W3 moved the edit box into `gy__field_core` / `gy__field_key` and added the search field and the
  text box, so the modal's Enter/Esc rule is restated on those functions (2.6).
- The modal open now closes every popup kind on main (W3's edit menu and split list, G2's » list,
  P1's » menu, full's title menu) and ends every `active` drag W3 added (2.6).
- gytest's golden cap is 256 on main (not 128), with an unbounded append at 567; the FAIL rule
  covers both (4).

## Critic round (2026-11-30)

One critic (Opus), given only the paths of the two specs, the EVAL and guicy.h. It checked most line
citations against main and found 12 P1s; 1-11 are this file's, 12 is t4.md's. All are fixed.

**P1, all fixed.**

1. **`GY_KEY_F1` already exists** (guicy.h:157; p1_tests.inc 333, 379 use it), so "the enum gets
   F1..F5" would not compile. 1.3 now adds `GY_KEY_F2..GY_KEY_F12` only; the key-name table still
   gets "F1".
2. **`gy__refuse_name` already exists** with another signature (guicy.h:4999, P1's divider and dock
   refusal, called at 5012 and 5047). The new helper is `gy__refuse_txt` in both files, every test
   and grep; the old one is untouched (2.4).
3. **`GY__BLOCKS` was defined after `gy__carry` used it** (799 vs 1068). It is now defined in 2.1's
   block, which replaces line 716, in both builds.
4. **P1's tests compare popup layers with 1** (p1_tests.inc 487, 631, 673, 677). The first commit
   writes them with `GY__LAY_POP` / `GY__LAY_WIN`, and the layer grep runs over tests/*.inc too
   (2.1).
5. **`w5_layers_neutral`'s `GUICY_NO_OVERLAY` half could not run** (the `w5_*` rows are compiled
   out there). P1's renamed layer tests are that half: they pass in both builds (4).
6. **`seen` in the overlay hash defeated the settle skip** (every begin rewrites it; main zeroes
   `st.seen` and normalises `tl[].seen`, 8756, 8761). It is zeroed in the hashed copy;
   `modal_accent` left the carry; `speed_settle_audit` must see a skip with a window shown, and
   `speed_carry_fields` checks that `seen` alone gives "same" (3).
7. **Capture or focus loss could not restore an app-owned rect** (the handler runs outside a frame
   and has no `*r`). It sets `kq |= 2`, ends the drag and asks a frame; the next begin writes
   `odrag_r0` into `*r` (2.4, 2.5 step 3); only `WM_KILLFOCUS` cancels, not `WM_SETFOCUS` (the shared
   case at 9089 is split). `w_w5_capture` checks `*r` (4).
8. **A slot could be freed mid-drag.** One `gy__ovl_free` now ends a drag of the slot (`odrag`,
   `odrag_on`, `active`), clears `ofocus` and `ofirst`, and marks its block entries free (2.2);
   `w5_window_basic` frees a window mid-drag.
9. **Lock flags were read one frame late** (key requests gated by last frame's flags; the drag gate
   asked only at its start). Begin now stores this frame's `lock` and `flags` first and applies the
   close, move and size requests only if they still allow them; the drag re-asks the gate every
   frame and ends as Esc does when the app locked it (2.4, 2.5). `w5_window_locks` has the three
   late-lock cases (4).
10. **The `GUICY_NO_OVERLAY` build did not compile** (`block_own_*` read by `gy__upop` and `gy_end`;
    the refusal helper and `gy__take_key_raw` inside the switch; `kgate` in the key gate). The owner
    arrays, `gy__block_own`, `gy__take_key_raw` and `gy__refuse_txt` are in both builds, and the gate
    reads `GY__KGATE` (0 without overlays); 2.3 lists what is under the switch.
11. **`gy_key_pressed('D')` inside the modal could not be 1** while the edit holds the typing focus
    (guicy.h:1657). `w5_modal` checks it after Tab moves the key focus to Cancel (4).

**P2, taken.** The end-of-frame pass is named (`gy__ovl_end`) and placed before `gy__settle` (8854)
and `frames++` (8863) (2.5); `GY_WIN_AUTO_H` measures before the pop (2.5); `gy_tile` closes an open
window lay outside P1's `in_tile` guard (2.5); the carry gets 12 ints (an even count) with the
overlay terms under the switch and the size in all four build lines (3); the slot and bss numbers
were recounted (2.2: 164 B, 36 slots, 7.2 kB); `gy__set_error` gets its second argument (2.6);
where the overlay block goes and the `gy__id3` forward declaration (2.3); modals have their own 4
slots, so a full window pool cannot leave a modal without one (2.2, 2.6); `gy_modal_close` inside
the body makes `gy_modal_end` skip its Esc/Enter step, and every close clears `modal_enter` (2.6);
the window-in-modal refusal tests `kgate` too (2.5 step 0); `gy__ovl_keys` does nothing while a
field has the keys (2.7); T4's keys act on the tree while a window has the focus (2.7);
`gy__blk_layer` returns 0 for a hidden or freed slot and a freed slot's block entries are marked
(2.2, 2.3); `w5_rank_frame`'s pending case says the close is by `*open = 0` (4).

**P2, declined.** None.
