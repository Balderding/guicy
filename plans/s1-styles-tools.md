# S1: styles, icons and the three tools (plan, 2026-12-03, draft 3)

The user asked for what raygui has around its library: swappable styles, a style editor, an icon set
with an icon editor, and a layout designer. GUICy writes all of its own code. raygui shows *what* to
offer; none of its code is copied. The only thing taken from raygui is its icon data, for testing only
(section 2), under its zlib/libpng licence.

Decisions (MCP for the user 12-03; the user can overrule them):
- The ready styles are light, dark, high contrast, amber terminal and paper.
- No teal and no red text anywhere; accents are green, gold or navy. Buttons are easy to see.
- Each style gets a picture sheet, and the default look stays exactly as it is today.
- gylayout saves its own layout file (`.gyl`, to reopen and edit) and generates C code. An app loading
  `.gyl` at run time is a later step behind a flag, not part of S1.

From the user (12-03): raygui's icons are for testing, not forever, and raygui gets full credit.

Draft 3 applies the review of draft 2 (GO WITH CHANGES; 13 items plus the addendum that replaces
items 9-11).

## 0. What GUICy has today

- **The theme:** `gy_theme` holds 24 named colours and 13 sizes in em. `gy_theme_get` / `gy_theme_set`
  read and change it.
  - There is one built-in theme, `gy__theme_dark` (guicy.h ~2369), plus the old theme for `gytest
    --old-theme`. **There is no light theme today.**
  - Windows high contrast swaps the theme. `gy__contrast_check` saves the app's colours in `app_theme`
    and restores them when high contrast goes off.
- **Colours:** `gy_color` is premultiplied ARGB. `gy_premul` converts straight ARGB to it, and
  `gy_color_parse` reads `#RGB` / `#RRGGBB` / `#RRGGBBAA`. A 0 colour is meaningful in places: a
  button's bg = 0 means "no fill", and the fold-in path uses the same convention.
- **Fonts:** font 0 is hard-coded to "Segoe UI" at `theme.font_px` (guicy.h ~2782). Other faces come in
  through `gy_font_add(face, px, bold)`.
- **Icons:** 9 stroke icons, `GY_ICON_*` (`GY_ICON_COUNT = 9`), baked into the distance-field atlas.
  bbb_kit and 3ddowns use these ids, so they stay fixed.
- **Layout:** code only.

## 1. Styles (library)

### 1.1 Model

A style is today's theme plus per-control overrides.

- **The theme** is today's `gy_theme`, unchanged; widgets keep reading it.
- **The overrides** are a table `val[control][prop]`, a per-control bitmask `set[control]` (bit p: prop
  p is set), and a global "any set" flag.
  - An unset prop always falls back to exactly the theme field the widget reads today.
  - With nothing set, every picture is byte-equal to now.
  - A colour 0 is a real value (transparent, "no fill"); "set" never depends on the value.

**Controls (16), with their public calls:** see 1.1a, filled from the survey of the draw code. Every
public widget call belongs to exactly one control.

**Props per control (20):**
- border, base and text colour in each of the five states normal, hot, down, disabled and focused:
  15 values;
- border width (DIPs, 0-4);
- corner radius (em);
- text padding (em);
- text alignment (left, centre, right);
- the "on" colour (toggles, checks, selected rows).

**Focused:** there is no focused colour state today; focus shows as a ring. The focused props
therefore start unset everywhere and change only the ring's colour and the focused base. 1.1a names
the ring's theme field per control.

**Sizes:** border width, radius and pad change sizes. They are resolved per scale, as `gy__sizes`
does: whole pixels, worked out once per scale or font change and kept beside `GY__S`, never per draw.

**The lookup:** one inline helper, `gy__sc(ctl, prop, fallback)`, checks the "any set" flag first. In the
no-style case that is one load and one predicted branch.

**Windows high contrast:** while it is on, the overrides are suspended. The helper returns the
fallback, so the system's colours win, as they win over the app's theme today. A test checks it.

**`GUICY_NO_STYLES`:** a compile switch that leaves the table, the API's body and the parser out. The
helper becomes the fallback, so the code is today's code exactly. It is also the off switch for this
part.

### 1.1a What each prop replaces (per control and state)

The full table is in [s1-theme-map.md](s1-theme-map.md), from a read-only survey of the draw code. It
lists each control's public calls and, per state, today's theme field for border, base and text, plus
the sizes.

What it decides:
- **Unset props fall back to today's exact fields, quirks included.** For example, the accent button's
  rest border is `border`, the tab strip has no hot look, and table cells ignore disabled. A style may
  give any of these a look of its own.
- **Focused border** is the Tab ring's colour (`accent`, `gy__kfocus_walk`). **Focused base** is the
  field's edit-focus fill (`field_hot`).
- **Tabs** have no public call. The control styles the tile strip.
- **Pickers** are styled as combo (their box) and field (their text parts); S1a checks their internals
  first.

### 1.2 API

```c
enum { GY_CTL_DEFAULT, GY_CTL_BUTTON, ..., GY_CTL_COUNT };    /* 16 */
enum { GY_STATE_NORMAL, GY_STATE_HOT, GY_STATE_DOWN, GY_STATE_OFF, GY_STATE_FOCUS };
#define GY_PROP_BORDER(state) (0 + (state))
#define GY_PROP_BASE(state)   (5 + (state))
#define GY_PROP_TEXT(state)   (10 + (state))
enum { GY_PROP_BORDER_W = 15, GY_PROP_RADIUS, GY_PROP_PAD, GY_PROP_ALIGN, GY_PROP_ON, GY_PROP_COUNT };
void     gy_style_set(int control, int prop, uint32_t value);
void     gy_style_unset(int control, int prop);
int      gy_style_get(int control, int prop, uint32_t *value);   /* 1 when set */
void     gy_style_clear(void);                     /* every override unset; the theme is left alone */
void     gy_theme_default(void);                   /* the theme back to the built-in one; overrides left alone */
int      gy_style_load(const char *path);          /* 1 on success; on failure nothing changes, gy_last_error says why */
int      gy_style_load_mem(const char *text, int len);
int      gy_style_save(const char *path);
int      gy_style_ready(int which);                /* GY_STYLE_LIGHT, _DARK, _CONTRAST, _AMBER, _PAPER */
int      gy_font_face(const char *face);           /* font 0's face (<= 31 chars, LF_FACESIZE); a missing face
                                                      falls back to Segoe UI and gy_last_error says so */
```

- **Colour values:** `gy_style_set` takes straight ARGB (`0xAARRGGBB`, as written in a file) and stores
  `gy_premul` of it. `gy_style_get` returns the straight value it was given.
- **Sizes:** border width is in DIPs times 1; radius and pad are em times 1000. Alignment is 0, 1 or 2.
- **Reset is split in two** (review item 8):
  - `gy_style_clear` drops only the overrides;
  - `gy_theme_default` drops only an app's `gy_theme_set`.
  
  `gy_style_load` replaces both: it starts from the built-in theme and no overrides, then applies the
  file.

### 1.3 The `.gys` file (plain text, UTF-8)

```
gys 1
name = Amber terminal
font = Cascadia Mono, 15           # face (<= 31 chars), size in DIPs
theme.bg = #1a1408
theme.accent = #e0a030
theme.radius = 0.15
button.base.normal = #2a2010
button.border.hot = #f0c060
button.border_w = 1
field.text.off = #6a5a3a
```

**The parser** (review item 7):
- It allows at most 64 KB per file and 256 bytes per line.
- A UTF-8 BOM is skipped, CR is dropped, and a NUL ends the text.
- `#` starts a comment.
- Duplicate keys: the last one wins.
- Every number is clamped to its range: border width 0-4, radius 0-1 em, pad 0-2 em, font size 6-72,
  and the theme's own sizes to the ranges `gy_theme_set` accepts.
- Unknown keys are skipped and the first one is named in `gy_last_error`, so a newer style still loads.
- **No C library** (crtscan): colours go through `gy_color_parse`, and numbers through a small decimal
  reader of GUICy's own.
- **All or nothing:** the file is parsed into a temporary `{theme, table, font}`, and only a file with
  no hard error is committed. A failed load leaves the theme, the overrides and the font as they were.
- **Save** writes the `gys 1` line, the font if it is not the default, the theme fields that differ from
  the built-in theme, and the overrides that are set, in a fixed order, so the same style always gives
  the same bytes.
- **Export:** gystyler can export a style as a C header (`static const char gy_style_<name>[]`) for
  `gy_style_load_mem`.

### 1.4 Ready styles

- **Dark:** today's `gy__theme_dark`, unchanged.
- **Light:** a new design (there is none today). It gets its own contrast check and goldens.
- **High contrast:** black and white, a gold focus ring, 2-DIP borders, and text at 7:1 or better.
- **Amber terminal:** dark brown-black, amber text and borders, square corners, Cascadia Mono (it ships
  with Windows 11; it falls back to Consolas, then Segoe UI).
- **Paper:** warm off-white, ink-navy text, a navy accent and 1-DIP borders.

None uses teal, and no text is red. The contrast gate (S1b) checks every text-on-base pair at 4.5:1 or
better (7:1 for high contrast), and every button edge or fill against its background at 3:1 or better.
Each style is stored as `.gys` text in guicy.h, about 1-2 KB each.

### 1.5 Gates

1. **S1a, goldens:** with no style loaded, every existing golden is byte-equal (CPU, the old theme, and
   GPU `--gpu`). The same holds in a `GUICY_NO_STYLES` build.
2. **S1b, new goldens:** each ready style gets the widget sheet and the demo page, on CPU and GPU.
3. **S1a, speed:** the W6 cells with no style loaded stay within 3 % (by the A/A rule). With a full style
   loaded (every prop of every control set), they stay within about 5 %.
4. **S1a, round trip:** save then load gives the same table and bytes, and the pictures are unchanged.
5. **S1a, fuzz:** a fixed-seed run of mutated `.gys` texts, hidden. The run never crashes, a failed load
   changes nothing, and it stays inside the size limits.
6. **S1a, high contrast:** with high contrast on (as the test sets it today), the overrides are
   suspended, and they come back when it goes off.

## 2. Icons (library)

### 2.1 For testing, with credit

raygui's icons are a stand-in, so the icon API, the pixel drawing path and gyicons can be built and
tried. Our own set replaces them later, icon by icon or all at once. The swap is a data change only.

**Off by default:** the raygui data is built in only with `#define GUICY_RAYGUI_ICONS`. bbb_kit, 3ddowns
and every other app built without it ship none of raygui's data.

**Credit and licence (zlib/libpng):**
- The comment above the icon array in guicy.h carries raygui's copyright line and the full zlib/libpng
  notice, verbatim. This meets clause 3, because guicy.h is often copied on its own.
- `LICENSE-raygui-icons.txt` holds the same text, and the README's licence section has a line for it.
- The data is pinned to the raygui version and commit it came from, named in the comment.
- Credit goes to Ramon Santamaria (raysan5), with a link to https://github.com/raysan5/raygui, in:
  - the README, the cheat sheet and the release notes;
  - gyicons' About box;
  - the comment above the data.
  
  The name is written as "raysan5", without an @, so no release pings him. It is an allowed exception
  to the no-names scan.
- **Optional gate:** a build with `GUICY_RAYGUI_ICONS` fails if the notice is missing from guicy.h.

### 2.2 Ids that survive the swap

- The 9 stroke ids `GY_ICON_*` (`GY_ICON_COUNT = 9`) stay exactly as they are.
- The pixel icons get their own enum, `GY_PIX_*` (`GY_PIX_FILE_OPEN`, ...). The names are GUICy's own,
  and a table maps each one to its data.
- raygui's numbers are never part of the API.
- No `"#12#Open"` label prefix: it would clash with the label grammar (`##` ids, `&` letters, labels
  that start with `#`). Instead:
  - `gy_button_icon(GY_PIX_FILE_OPEN, "Open")`;
  - `gy_icon(GY_PIX_...)`;
  - `gy_label_icon`.
- The `.gyi` file and the exported `.h` mark each icon `raygui`, `raygui-changed` or `own`.
- gyicons shows how many icons still come from raygui. The notice and the licence file go only when
  that count is 0.

### 2.3 Drawing

- **Scale:** the pixel multiple is `max(1, floor(scale))`, so 125 % draws at 1x and 175 % at 1x; 200 %
  draws at 2x. The layout box stays 16 DIPs, and the picture is centred in it.
- **Their own path:** pixel icons get their own nearest-sampled path, not the distance-field atlas. On
  the CPU they are a one-bit blit; on the GPU they use a point-sampled texture.
- **Goldens:** on both CPU and GPU, at 100, 125, 150 and 200 %.
- **API with no data:** `gy_icons_load(path)` / `gy_icons_load_mem` load a set at run time. With no
  data built in and none loaded, an icon call draws nothing and the layout box stays the same.

## 3. The tools

Each tool:
- is one exe made with GUICy itself and runs from an empty folder;
- embeds every ready style and the data it needs;
- has no default drive paths;
- has every action one click or one key away.

Its source sits in `tools/` (not in guicy.h), its key list is written in its own README section, and
the matrix builds it and runs a hidden smoke test (`--shot` of its main page).

| tool | what it does |
|---|---|
| **gystyler** | Every control kind on one page, in every state, updated live. Click a control to show its props, each with a colour picker and the theme field it falls back to. Start from any ready style. Undo. Load / save `.gys`, export `.h`. A contrast warning appears under the gate's limits. |
| **gyicons** | A 16x16 grid editor with a preview at 100-300 % and beside a text label. Name and search icons. A counter shows how many still come from raygui. Load / save `.gyi` (text: one hex row per line, plus the origin mark), export the `.h`. An About box credits raygui. |
| **gylayout** | A canvas at the app's size. Place rows, splits, docks, item rows, panes and tiles, and widgets in them; set ids, labels and sizes; snap to DIPs. Save / open `.gyl` (text) and generate C: a `layout_frame()` making the same calls an app would write. **Gate:** the generated C compiles, and its `--shot` is byte-equal to the canvas's own picture. |

## 4. Order

Every step:
- runs on its own branch with the full matrix;
- regenerates the Rust `sys.rs` (r1gen) and runs the bindings test;
- updates the cheat sheet;
- makes every commit with `TZ=UTC`;
- passes the drive-path scan and MCP's count before a push.

1. **S1a:** the table, the API, `gy_font_face`, the `.gys` parser and saver, and `GUICY_NO_STYLES`, with
   gates 1.5.1 and 1.5.3-6. No look changes.
2. **S1b:**
   - gystyler;
   - the light, high contrast, amber and paper styles made with it (dark is today's);
   - the contrast gate;
   - goldens (1.5.2);
   - picture sheets for the user.
3. **S1c:** the pixel icon path and API (`GY_PIX_*`), the raygui data behind `GUICY_RAYGUI_ICONS` with
   the notice, and gyicons.
4. **S1d:** gylayout, with the generated code gate.
