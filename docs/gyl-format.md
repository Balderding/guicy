# The .gyl layout file (version 1)

GUICy 0.9 added the `theme` line, the `icon` and `image` kinds, the `glyph` key and the theme size keys.
A file that uses none of them is the same file as before, byte for byte; a 0.8 gylayout refuses a file
that uses one (all or nothing, as always).

gylayout saves a layout as a `.gyl` file: plain UTF-8 text, one line per thing. The same layout always
gives the same bytes, so a `.gyl` file diffs well under version control. gylayout reads it back to
edit it, and generates C from it (`<name>.h`, `<name>.c`). An app does not read `.gyl` at run time
(yet): it uses the generated C.

## An example

```
gyl 1
name settings
size 520 460
section general label="General"
row form widths="140 -1"
  text name_label label="Name"
  field name label="##name" hint="Your name" text="Lantern"
check autosave label="Save every five minutes" on=1
items buttons align=right
  button cancel label="Cancel" cell=auto size=0
  accent ok label="OK" cell=auto size=0
```

## Lines

1. `gyl 1`: always the first line. Another version number is refused.
2. `name <id>`: the prefix of the generated names (`settings_state`, `settings_setup`, `settings_frame`)
   and of the generated files. A C name: 1..23 letters, digits and `_`, not starting with a digit or `_`,
   and not a C keyword. Because the generated code is compiled after `guicy.h`'s implementation (which
   includes `windows.h`, the C library and `cpuid.h`), names that a macro could replace are refused too:
   - a name must start with a lower-case letter `a`..`z`. `windows.h` makes thousands of macros that
     start with a capital (`NULL`, `TRUE`, `ERROR`, `CreateFile`, `LCS_sRGB`, `ExceptionContinueSearch`,
     ...), so every such name is refused, whatever follows;
   - names starting with `gy_` or `GY_` (GUICy's), and `s` (the generated functions' parameter);
   - the object-like macros that start with a lower-case letter: `near`, `far`, `small`, `hyper`,
     `interface`, `pascal`, `cdecl`, `errno`, `stdin`, `stdout`, `stderr`, `assert`, `offsetof`, `unix`,
     `linux`, `i386`, `environ`, `sys_nerr`, `sys_errlist`, `abnormal_termination`, `exception_code`,
     `isascii`, `iscsym`, `iscsymf`, `toascii`, `onexit_t`, `popen`, `pclose`, `wpopen`, `wcswcs`,
     `lstrcat`, `lstrcmp`, `lstrcmpi`, `lstrcpy`, `lstrcpyn`, `lstrlen`, `wsprintf`, `wvsprintf`,
     `wglUseFontBitmaps`, `wglUseFontOutlines`, and every name starting with `bit_`, `signature_`
     (`cpuid.h`) or `ua_` (`windows.h`).

   The same list is applied to every name the layout generates (an id with `_clicked`, `_changed`,
   `_flags`, ..., a radio group, and `<name>_state`, `_setup`, `_frame`). The reader and gylayout's
   status line say which rule a name broke.

   What this covers, exactly: the gate (`tools/gylayout_check.py`) lists every object-like macro of the
   two translation units an app has (a file that includes `guicy.h` with `GUICY_IMPLEMENTATION` and the
   generated header, and the generated `.c`) with `clang -E -dM`, using the toolchain `build.cmd` uses
   (clang with the MinGW-w64 headers), and fails if any of them could be a generated name. Function-like
   macros don't matter (no generated name is followed by `(`). What an app must watch for itself: macros
   of other headers it includes before the generated header in the same file (its own, a library's, or
   another C library such as MSVC's), and a `-D` on its compile line. Such a macro named like a generated
   name breaks the build (or, if it only renames, can make two fields one); change the id in the `.gyl`.
3. `size <w> <h>`: the app's size in whole DIPs, 64..4096 each way.
   Then, optionally, `theme light` or `theme system`: `<name>_setup` calls `gy_theme_mode(GY_THEME_LIGHT)`
   (or `_SYSTEM`). With no theme line (or `theme dark`, which is never written) the app keeps GUICy's dark
   colours and setup makes no call. The canvas draws the layout in its theme.
4. Then one line per node, in the order the generated code calls them:
   `<indent><kind> <id> <key>=<value> ...`
   - The indent is two spaces per level. A node one level deeper than the line above it is inside
     that node. Nesting is at most 12 levels deep.
   - `<id>` is a C name as above, unique in the file. A radio's group is a C name by the same rules. It names the node's fields in the generated
     state and its GUICy id (for docks, splits, item rows, scroll regions and tables).
   - Keys are written in a fixed order, and only when their value is not the default.

Empty lines and lines starting with `#` are skipped (gylayout never writes them).

Values:

| type | written as | notes |
|---|---|---|
| string | `"text"` | 0..127 bytes of UTF-8 (a tile's label 1..63); `\"` and `\\` are the only escapes; no control characters |
| number | `120`, `-1`, `0.62` | at most 5 digits before the point and 3 after; -16000..16000. Sizes in DIPs are whole numbers |
| choice | `left` | one name from the key's list |
| flags | `lock\|fixed` | names from the key's list, joined by `\|`, each at most once |

## Kinds and their keys

Containers (each holds the nodes indented under it):

| kind | GUICy call | keys (default) |
|---|---|---|
| `row` | `gy_row(n, widths)` ... `gy_row(0, NULL)` | `widths` "1..16 numbers one space apart" (as gy_row: > 1 DIPs, 0..1 a share, <= 0 the rest); holds widgets |
| `items` | `gy_items_begin` ... `gy_items_end` | `align` left\|centre\|right (left); holds 1..32 one-cell widgets |
| `split` | `gy_split` ... `gy_pane` ... `gy_split_end` | `dir` h\|v (h), `def` (200), `flags` lock; holds exactly 2 `pane`s |
| `splitn` | `gy_splitn` ... `gy_pane_next` ... `gy_split_end` | `dir` (h), `flags` lock; holds 2..16 `pane`s |
| `pane` | one pane of a split | in a `splitn`: its cell keys (below), with `lock` |
| `dock` | `gy_dock_begin` ... `gy_dock_end` | `side` left\|right\|top\|bottom (top), `def` (0: GUICy's default), `flags` lock\|fixed |
| `panel` | `gy_panel_begin` ... `gy_panel_end` | none |
| `scroll` | `gy_scroll_begin` ... `gy_scroll_end` | `h` whole DIPs (0: the rest) |
| `tree` | `if (gy_tree(label)) { ... gy_tree_end(); }` | `label` |
| `tile` | `if (gy_tile(label)) { ... }` | `label` (its name), `side` none\|left\|right\|top\|bottom, `w`, `h`, `tab_of` (another tile's label), `flags` move\|size\|close\|float\|tabs\|split (its rule's locks) |
| `table` | `gy_table_begin` ... rows ... `gy_table_end` | `h` (0: the rest), `rows` (20), `frozen` (0), `flags` multi\|stripes\|lock\|noheader; holds 1..64 `col`s |
| `col` | one `gy_column` | `label`, `w` (120), `min` (0), `flags` sort\|lock\|right\|stretch; holds nothing |

Widgets (they hold nothing):

| kind | GUICy call | keys (default) |
|---|---|---|
| `text`, `wrap`, `section` | `gy_text`, `gy_text_wrap`, `gy_section` | `label` |
| `button`, `accent`, `link` | `gy_button`, `gy_button_accent`, `gy_link` | `label`, `glyph` |
| `toggle` | `gy_button_toggle` | `label`, `on` 0\|1 (0), `glyph` |
| `switch`, `check` | `gy_switch`, `gy_check` | `label`, `on` 0\|1 (0) |
| `radio` | `gy_radio(label, &group, value)` | `label`, `group` (a C name: the field holding the choice), `value` (0), `chosen` 0\|1: the first chosen radio of a group sets its start value |
| `chips` | `gy_chips` | `items` "a\|b\|c" (1..16), `sel` (0) |
| `slider` | `gy_slider` | `label`, `value` (0.5), `lo` (0), `hi` (1) |
| `number` | `gy_number` | `label`, `value` (10), `step` (1), `lo` (0), `hi` (100) |
| `progress` | `gy_progress` | `value` 0..1 (0.5) |
| `combo` | `gy_combo` | `label`, `items` "a\|b\|c", `sel` (0) |
| `field` | `gy_field` | `label`, `hint`, `text` (the start text), `cap` 2..1024 (64), `flags` password\|number\|integer\|search\|readonly |
| `spacer` | `gy_spacer` | none |
| `icon` | `gy_icon_glyph(cp)` | `glyph` ("E721", Search) |
| `image` | `gy_image(s-><id>_img, w, h)` | `path` (a picture file; "" loads nothing), `w`, `h` whole DIPs 1..4096 (64) |

`glyph` is a code point as 1..6 hex digits (`E8E5`), U+0020..U+10FFFF and not a surrogate; the private-use
ones come from Windows' icon fonts (Segoe Fluent Icons, then Segoe MDL2 Assets: guicy.h, `gy_icon_glyph`).
On a button, toggle or link the glyph goes before the label as UTF-8, then a space (no space when the
label is only a `##id`): `glyph="E8E5" label="Open"` is `gy_button("\xEE\xA3\xA5 Open")`.

An `image` loads its file once, in `<name>_setup`: `s-><id>_img = gy_image_load("path")` (PNG, JPEG, BMP,
GIF, ...). The app frees it with `gy_image_free` when it is done. The path is the app's to choose: it is
relative to the app's working folder in the app, and to the `.gyl` file's folder on gylayout's canvas
(`--canvas` works from there too). A picture that does not load leaves an empty cell.

Every widget also takes `disabled` 0\|1 (wrapped in `gy_disable_begin` / `gy_disable_end`) and `tip` (a
`gy_tip` after it).

Every node but a `col` and a `pane` takes the theme size keys `pad`, `gap`, `row_h` and `radius`, in em of
the theme font (-1, the default: the theme's own; else 0..64, at most 3 decimals). Each one set becomes a
`gy_push_size(GY_SIZE_PAD, ...)` (`_GAP`, `_ROW_H`, `_RADIUS`) before the node and a `gy_pop_size()` after
it, so it holds for the node and everything it holds: `panel big row_h=2.4 radius=0.6` gives every
widget in the panel taller rows and rounder corners. They are pushed in that order, outside the
`disabled` wrapping.

A child of an `items` row, or a `pane` of a `splitn`, takes the keys of its cell: `cell`
px\|pct\|stretch\|auto (stretch), `size` (1), `min` (0), `max` (0), and in an items row `fold` 0..255 (0),
in a split `lock` 0\|1. They become a `GY_ITEM(...)` in the generated code.

## Rules the reader checks

The reader takes the whole file or nothing: on the first problem it stops, names the line and the
reason, and the layout being edited stays as it was. Besides the limits above:

- at most 512 nodes, lines of at most 2048 bytes, files of at most 1 MB, no NUL bytes;
- a key appears once per line, and only keys of that kind (and of its cell, or a widget's) are allowed;
- a `pane` sits in a split and a split holds only panes; a `col` sits in a table and a table holds only
  columns; tiles sit at the root; a dock sits at the root or in a tile, pane or dock, and at the root
  docks come before everything else; with tiles at the root, everything else at the root is a dock;
- an `items` row holds one-cell widgets (not `section`, not `chips`); a `row` holds widgets;
- slider and number `lo` below `hi`; `sel` names an item; a field's text is shorter than its `cap`;
  a tile's `tab_of` names another tile and is at most 39 bytes (GUICy keeps 39 bytes of it; a longer
  one is refused, not cut), and tile labels are unique;
- the generated field names (for example `<id>_clicked`, `<id>_changed`, `<id>_size`, `<id>_img`, a
  radio group) never clash;
- one `theme` line at most, after `size` and before the nodes; a `glyph` is a valid code point (an
  `icon` needs one); no size keys on a `col` or a `pane`.

## The generated C

`gylayout --gen file.gyl DIR` (or the C code button, Ctrl+G) writes `DIR/<name>.h` and `DIR/<name>.c`:

```c
typedef struct settings_state {
    char name[64]; int name_flags;   /* field "##name": the text; GY_EDIT_* this frame */
    int autosave, autosave_changed;  /* check "Save every five minutes" */
    int cancel_clicked;              /* 1 on the frame "Cancel" was clicked */
    ...
} settings_state;
void settings_setup(settings_state *s);   /* the start values and the tile rules: once, after gy_open */
void settings_frame(settings_state *s);   /* the layout: once a frame, inside the gy_frame() loop */
```

`settings_frame` makes the calls an app would write by hand, with the ids and labels from the file:

```c
    gy_row(2, form_widths);
        gy_text("Name");
        s->name_flags = gy_field("##name", s->name, (int)sizeof s->name, 0, "Your name");
    gy_row(0, NULL);
    s->autosave_changed = gy_check("Save every five minutes", &s->autosave);
    gy_items_begin("buttons", 2, buttons_cells, GY_ALIGN_RIGHT);
        s->cancel_clicked = gy_button("Cancel");
        s->ok_clicked = gy_button_accent("OK");
    gy_items_end();
```

The fields: buttons and links `<id>_clicked`; toggles, switches, checks, chips, combos, sliders and
numbers `<id>` (the value) and `<id>_changed`; a radio `<id>_changed` and its group's `<group>`; a
progress bar `<id>`; an image `<id>_img`; a field `char <id>[cap]` and `<id>_flags`; a dock `<id>_size`; a split `<id>_pos`;
an N-way split `<id>_sizes[n]`; a tile `<id>_shown`; a tree `<id>_open`; a table `<id>` (its
`gy_table`), `<id>_cols`, `<id>_flags`, and `<id>_text` / `<id>_user`, a callback for the cells' text
(NULL: "<column> <row>"). A table with the `multi` flag also gets `unsigned char <id>_sel[rows + 1]`
(1 = that data row is selected), and `<name>_setup` points `<id>.sel` at it, as `GY_TABLE_MULTI`
needs. An app that raises the table's row count above the layout's `rows` must point `<id>.sel` at a
buffer of its own that is large enough. A layout with no fields at all still compiles warning-free (its
frame function starts with `(void)s;`).

An app uses it like this:

```c
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "settings.h"
int main(void) {
    static settings_state s;
    if (!gy_open(&(gy_desc){ .title = "Settings", .w = 520, .h = 460 })) return 1;
    settings_setup(&s);
    while (gy_frame()) {
        settings_frame(&s);
        if (s.ok_clicked) save(s.name, s.autosave);
    }
    gy_shutdown();
    return 0;
}
```

## Tests

gylayout's `--selftest` (the gylayout gate step) feeds the reader 5,000 deterministic mutations of the
starter layout. Each parse must return 0 or 1, and a text that parses must save and parse back to the
same bytes. The samples in tools/gylayout/samples are the 0.9 fixtures.
