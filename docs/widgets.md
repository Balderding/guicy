# Widgets (new in 1.0)

Every widget is one call. Its label is also its id: `"Save##top"` and `"Save##bottom"` show the same text
and are two widgets. In a table, `gy_table_row` makes each row's ids its own.

## Families

| Family | Calls |
|---|---|
| Text | `gy_text`, `gy_text_col`, `gy_text_wrap`, `gy_section`, `gy_link` |
| Buttons | `gy_button`, `gy_button_accent`, `gy_button_key`, `gy_button_toggle`, `gy_button_icon`, `gy_button_split`, `gy_button_repeat` |
| Choices | `gy_check`, `gy_check3`, `gy_switch`, `gy_radio`, `gy_radios`, `gy_chips`, `gy_select`, `gy_combo`, `gy_combo_find` |
| Numbers | `gy_slider`, `gy_slider_ex`, `gy_vslider`, `gy_range`, `gy_number`, `gy_spin`, `gy_knob` |
| Text input | `gy_edit`, `gy_field`, `gy_field_float`, `gy_field_int`, `gy_textbox` (multi-line, undo) |
| Pickers | `gy_color_pick`, `gy_date_pick`, `gy_time_pick`, `gy_key_pick`, `gy_font_pick` |
| Feedback (0.10) | `gy_progress`, `gy_progress_busy`, `gy_spinner`, `gy_skeleton`, `gy_count`, `gy_shake`, `gy_toast` |
| Data | `gy_table_*` (sort, resize, multi-select, copy, 50 million rows), `gy_list`, `gy_tree` / `gy_tree_end`, `gy_header`, `gy_list_key` |
| Menus | `gy_menubar_begin`, `gy_menu_begin`, `gy_menu_item`, `gy_menu_check`, `gy_menu_radio`, `gy_popup_*` |

## What they return

- A button returns 1 on the frame it was clicked.
- A value widget takes a pointer to your variable, changes it, and returns 1 on the frame it changed.
- Text fields return `GY_EDIT_*` flags (`GY_EDIT_ENTER` when Enter was pressed).
- A table returns `GY_TABLE_SORT` / `SEL` / `ACTIVATE` / `COLS`; you sort your own data (see
  [table.c](../examples/table.c)).

## Keys

Tab and Shift+Tab walk every widget; Space and Enter press; arrows change values and move in lists;
Esc closes popups and modals. Every widget can be used without a mouse.

More: README "What is in it", "Sizes for a few widgets", "Accessibility basics"; every call is on the
[cheat sheet](cheatsheet.html). Examples: [form.c](../examples/form.c), [table.c](../examples/table.c).
