# S1 1.1a: what each style prop replaces (survey of guicy.h on 3309721, 2026-12-03, read-only)

All colours come from `GY__T` (= `gy__c.theme`) and all sizes from `GY__S` (= `gy__c.rs`).

## Drawing rules that apply to every control

- **Boxes:** `gy__box(r, fill, border, radius, border_w)` (~2994) draws nothing for a 0 fill, and a 0
  border means width 0. So 0 is a real style value ("none"), and "set" is a bitmask, never a value test.
- **Hot never happens while disabled** (`gy__button_logic`, ~3972). Disabled is the rest geometry with
  `text_off`, where the code checks for it.
- **The focus ring:** the Tab ring is `gy__kfocus_walk` (~4006): `accent`, width `line`, grown by
  2*`line`, shown only after a Tab, and not in popups. No "focused" colour state exists. The style's
  focused border is therefore the ring's colour (default `accent`).
- **Edit focus** (a field has the keys) is separate from the ring: a field gets an `accent` border and a
  `field_hot` fill, the same look as hot. A field's focused base and border map here.

## Per control: the theme field used today (unset props fall back to exactly these)

| control | public calls | normal (border / base / text) | hot | down | disabled | on / chosen | sizes |
|---|---|---|---|---|---|---|---|
| default | gy_text, gy_text_col, gy_text_wrap, gy_section, gy_section_sticky | - / - / text; heading text `heading`, underline `border` | - | - | text_off (headings: none) | - | gap, line |
| button | gy_button, _key, _icon, _image, _repeat, _split, gy_link | border / button / text (icon: text_dim) | accent / button_hot / text | accent / button_down / text | border / button / text_off | - | radius, line, gap |
| accent button | gy_button_accent | border / accent / accent_text | accent / accent_hot / accent_text | accent / accent / accent_text | border / button / text_off | - | radius, line, gap |
| toggle | gy_button_toggle, gy_switch, gy_select, gy_chips | border / button / text (switch track: field) | accent / button_hot (switch: field_hot) | button_down | border / button / text_off | base accent (hot accent_hot), text accent_text; select-on border `text` at 2*line; switch-on no border | radius, line, check |
| check / radio | gy_check, gy_check3, gy_radio, gy_radios | border / field / text | accent / field_hot | (no look) | border / field / text_off; on: button | base accent (hot accent_hot), glyph accent_text, no border; radio dot accent | check, line, gap |
| slider | gy_slider, _i, _ex, gy_vslider, gy_range, _i, gy_knob | knob border `border`, track `field`, fill `accent`, knob `text`; label text_dim, value text | knob accent_hot (range: only while held) | knob accent_hot | fill text_off, knob button | - | track, knob, line |
| progress | gy_progress | - / track field, fill accent | - | - | fill text_off | - | scroll |
| combo | gy_combo, gy_combo_find, _n | border / button / text, arrow text_dim | accent / button_hot | (no look) | border / button / text_off | open: border accent | radius, line, gap, check |
| field | gy_edit, gy_field, gy_field_float, _int, gy_number, _i, gy_spin, _i, gy_textbox | border / field / text; hint text_dim | accent / field_hot | - | border / field / text_off | edit focus: accent / field_hot; read-only base panel; refused value border `bad` | radius, line, inset, button_w |
| list / table | gy_table_*, gy_list, gy_tree, gy_tree_end | frame border / panel; header card, text_dim | row button_hot | - | (not handled today) | selected row select; cursor ring accent | row_h, inset, split |
| tabs | (no public call: the tile strip and the » list) | inactive: - / - / text_off; active: button, text (text_dim unfocused) | (no look) | (no look) | - | padlock pill accent | pad, line |
| scrollbar | gy_scroll_begin, _end, gy_scroll_rows | thumb divider (in menus: border); no track | accent | accent | - | - | scroll, line |
| menu | gy_menubar_*, gy_menu_*, gy_context_* | bar card, rule border; rows 0 / text, shortcut text_dim | button_hot, text (high contrast: accent_text) | button_down | text_off, no fill | open title: select; marks accent | title, pad, gap, radius |
| tooltip / popup | gy_tip, gy_popup_* | border / tip / text; shadow `shadow` | - | - | - | - | inset, radius, line |
| tile title | gy_tile*, gy_tiles*, gy_window_begin, gy_modal_begin | body border / panel; title bar card; window title text, modal title heading | close icon text | - | - | focused tile/window: accent border (window 2*line) | title, radius, line, pad |
| status / dock | gy_dock_begin, gy_dock_end, gy_error | border / card; handle divider | handle divider_hot | - | - | error banner warn on card | radius, line, pad |

Pickers (colour, date, time, key, font, combo-find) follow the combo and field patterns and are styled
as **combo** (their box) and **field** (their text parts). The pickers' internals are not surveyed yet;
S1a checks them before they are mapped.

## Survey notes that change the plan

1. **Tabs have no public call.** The control stays, for the tile strip; it is styled, not called.
2. **Today's quirks are kept as the fallbacks, unchanged.** The no-style pictures must stay byte-equal.
   - The accent button's rest border is `border`, and its down state has the same fill as normal.
   - The tab strip has no hot or down look.
   - Table cells and section headings ignore disabled.
   - The scrollbar thumb is `border` inside menus.
   
   A style can give any of these a look of its own.
3. **High contrast** switches the text on filled rows to `accent_text` (menus, tables). Overrides are
   suspended while it is on (plan 1.1), so this stays as it is.
4. **`GY__S.att_ring` is a colour stored in the sizes struct** (~1764). It is left alone and is not a
   style prop in S1.
