//! Layout and containers. Begin/end pairs take a closure, so an end can never be forgotten. A panic inside such
//! a closure unwinds through Rust only (no C frame is on the stack inside it); the pair then stays open, the
//! `Gui` is poisoned (no more frames) and its `Drop` still shuts GUICy down.
use crate::sys;
use crate::text::Label;
use crate::{Color, Item, Rect, Ui};
use core::ffi::c_int;

impl<'g> Ui<'g> {
    /// the next widgets go into columns: a width > 1 is DIPs, 0 < w <= 1 a share, w <= 0 an equal part of the
    /// rest; an empty slice: one full-width column again
    pub fn row(&mut self, widths: &[f32]) {
        if widths.is_empty() {
            unsafe { sys::gy_row(0, core::ptr::null()) }
        } else {
            unsafe { sys::gy_row(widths.len() as c_int, widths.as_ptr()) }
        }
    }
    /// the height of the rows from here (0: the theme's)
    pub fn row_h(&mut self, h: i32) {
        unsafe { sys::gy_row_h(h) }
    }
    /// as many columns of about cell_w as the width holds
    pub fn grid(&mut self, cell_w: i32) {
        unsafe { sys::gy_grid(cell_w) }
    }
    /// skip one cell
    pub fn spacer(&mut self) {
        unsafe { sys::gy_spacer() }
    }
    /// where the last widget went (DIPs)
    pub fn last_rect(&self) -> Rect {
        unsafe { sys::gy_last_rect() }
    }
    /// what is left of the area below the current row
    pub fn avail(&self) -> Rect {
        unsafe { sys::gy_avail() }
    }
    /// a scrolled region h px high (h <= 0: the rest)
    pub fn scroll<L: Label + ?Sized, R>(&mut self, id: &L, h: i32, f: impl FnOnce(&mut Ui) -> R) -> R {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_scroll_begin(p, h) };
        let r = f(self);
        unsafe { sys::gy_scroll_end() };
        r
    }
    /// in a scroll region: of n one-line rows, the range on screen (draw those)
    pub fn scroll_rows(&mut self, n: i32) -> core::ops::Range<i32> {
        let (mut a, mut b) = (0, -1);
        unsafe { sys::gy_scroll_rows(n, &mut a, &mut b) };
        a..(b + 1).max(a)
    }
    /// in a scroll region: its offset from the top, DIPs
    pub fn scroll_get(&self) -> i32 {
        unsafe { sys::gy_scroll_get() }
    }
    /// in a scroll region: scroll to y DIPs from the top (it shows from the next frame)
    pub fn scroll_set(&mut self, y: i32) {
        unsafe { sys::gy_scroll_set(y) }
    }
    /// in a scroll region: bring the last widget into view; `at` 0 its top at the top, 0.5 centred,
    /// 1 its bottom at the bottom; below 0 (`GY_SCROLL_SHOW as f32`): only as far as needed to show it whole
    pub fn scroll_here(&mut self, at: f32) {
        unsafe { sys::gy_scroll_here(at) }
    }
    /// a fold-out row; the closure runs only while it is open. `true` when open
    pub fn tree<L: Label + ?Sized>(&mut self, label: &L, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, label);
        if unsafe { sys::gy_tree(p) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_tree_end() };
        true
    }
    /// (new in 0.10) a full-width collapsing heading; the closure runs while it is open (and while it folds
    /// shut). `true` then
    pub fn header<L: Label + ?Sized>(&mut self, label: &L, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, label);
        if unsafe { sys::gy_header(p) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_header_end() };
        true
    }
    /// (new in 0.10) keyed rows: the closure runs once per key, as that row. New keys grow in, gone keys'
    /// space closes, moved rows slide
    pub fn list_keys(&mut self, keys: &[i32], mut f: impl FnMut(&mut Ui, usize)) {
        for (i, k) in keys.iter().enumerate() {
            unsafe { sys::gy_list_key(*k) };
            f(self, i);
        }
        unsafe { sys::gy_list_key_end() };
    }
    /// a card around the closure's widgets
    pub fn panel<R>(&mut self, f: impl FnOnce(&mut Ui) -> R) -> R {
        unsafe { sys::gy_panel_begin() };
        let r = f(self);
        unsafe { sys::gy_panel_end() };
        r
    }
    /// two panes (dir `sys::GY_H` / `GY_V`, or-ed with `GY_SPLIT_LOCK`); `pos` the first one's px
    pub fn split<L: Label + ?Sized>(&mut self, id: &L, dir: i32, pos: &mut f32, def: f32, first: impl FnOnce(&mut Ui), second: impl FnOnce(&mut Ui)) {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_split(p, dir, pos, def) };
        first(self);
        unsafe { sys::gy_pane() };
        second(self);
        unsafe { sys::gy_split_end() };
    }
    /// n panes (2..16; `sizes.len() == panes.len()`); the closure gets each pane's index in turn
    pub fn splitn<L: Label + ?Sized>(&mut self, id: &L, dir: i32, sizes: &mut [f32], panes: &[Item], mut pane: impl FnMut(&mut Ui, usize)) {
        let n = sizes.len().min(panes.len());
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_split_n(p, dir, n as c_int, sizes.as_mut_ptr(), panes.as_ptr()) };
        for k in 0..n {
            if k > 0 {
                unsafe { sys::gy_pane_next() };
            }
            pane(self, k);
        }
        unsafe { sys::gy_split_end() };
    }
    /// a strip cut off a side of the area (`GY_SIDE_*`, or-ed with `GY_DOCK_LOCK` / `GY_DOCK_FIXED`)
    pub fn dock<L: Label + ?Sized, R>(&mut self, id: &L, side: i32, size: &mut f32, def: f32, f: impl FnOnce(&mut Ui) -> R) -> R {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_dock_begin(p, side, size, def) };
        let r = f(self);
        unsafe { sys::gy_dock_end() };
        r
    }
    /// one row of cells sized by unit; one widget per cell inside the closure
    pub fn items<L: Label + ?Sized, R>(&mut self, id: &L, items: &[Item], flags: i32, f: impl FnOnce(&mut Ui) -> R) -> R {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_items_begin(p, items.len() as c_int, items.as_ptr(), flags) };
        let r = f(self);
        unsafe { sys::gy_items_end() };
        r
    }
    /// the last widget's cell is folded
    pub fn item_folded(&self) -> bool {
        unsafe { sys::gy_item_folded() != 0 }
    }
    /// after an items row: DIPs it was too narrow by
    pub fn items_over(&self) -> i32 {
        unsafe { sys::gy_items_over() }
    }
    /// the closure's widgets greyed and deaf
    pub fn disabled<R>(&mut self, f: impl FnOnce(&mut Ui) -> R) -> R {
        unsafe { sys::gy_disable_begin() };
        let r = f(self);
        unsafe { sys::gy_disable_end() };
        r
    }
    /// labels repeat in loops: an index for the closure's ids
    pub fn id<R>(&mut self, i: i32, f: impl FnOnce(&mut Ui) -> R) -> R {
        unsafe { sys::gy_id_push(i) };
        let r = f(self);
        unsafe { sys::gy_id_pop() };
        r
    }
    /// one theme colour (`col::*`) changed for the closure
    pub fn color<R>(&mut self, which: i32, c: Color, f: impl FnOnce(&mut Ui) -> R) -> R {
        unsafe { sys::gy_col_push(which, c) };
        let r = f(self);
        unsafe { sys::gy_col_pop() };
        r
    }
    /// after a widget: its right-click menu; the closure runs while it is open
    pub fn context(&mut self, f: impl FnOnce(&mut Ui)) -> bool {
        if unsafe { sys::gy_context_begin() } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_context_end() };
        true
    }
    /// a menu row; `true` on the frame it is picked (the mouse, Enter or Space, or its `&` letter; every menu
    /// closes). W2: `&` before a letter or digit is the menu letter, the text after `	` the shortcut
    pub fn menu_item<L: Label + ?Sized>(&mut self, label: &L) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_menu_item(p) != 0 }
    }
    /// W2: the menu bar (at the root before any tile: the window's top strip); the closure puts its menus.
    /// `false` (the closure not run) outside a frame or for a second bar in one frame
    pub fn menubar(&mut self, f: impl FnOnce(&mut Ui)) -> bool {
        if unsafe { sys::gy_menu_bar_begin() } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_menu_bar_end() };
        true
    }
    /// W2: a top menu in the bar, or a row that opens a submenu inside a menu; the closure runs while it is open
    pub fn menu<L: Label + ?Sized>(&mut self, label: &L, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, label);
        if unsafe { sys::gy_menu_begin(p) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_menu_end() };
        true
    }
    /// W2: a row with a check mark; picking it flips `on` and returns `true`
    pub fn menu_check<L: Label + ?Sized>(&mut self, label: &L, on: &mut bool) -> bool {
        let p = self.gui.s.p(0, label);
        let mut i = *on as c_int;
        let r = unsafe { sys::gy_menu_check(p, &mut i) };
        *on = i != 0;
        r != 0
    }
    /// W2: a row with a dot when `*v == value`; picking it sets `*v = value` and returns `true`
    pub fn menu_radio<L: Label + ?Sized>(&mut self, label: &L, v: &mut i32, value: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_menu_radio(p, v, value) != 0 }
    }
    /// W2: a thin line between rows (never highlighted or picked)
    pub fn menu_divider(&mut self) {
        unsafe { sys::gy_menu_divider() }
    }
    /// W2: a menu holds the keys (the bar after F10 or an Alt tap, an open bar menu or right-click menu)
    pub fn menu_active(&mut self) -> bool {
        unsafe { sys::gy_menu_active() != 0 }
    }
    /// a layer of your own at r, open from `popup_open` until `popup_close`
    pub fn popup<L: Label + ?Sized>(&mut self, id: &L, r: Rect, f: impl FnOnce(&mut Ui)) -> bool {
        let p = self.gui.s.p(0, id);
        if unsafe { sys::gy_popup_begin(p, r) } == 0 {
            return false;
        }
        f(self);
        unsafe { sys::gy_popup_end() };
        true
    }
    pub fn popup_open<L: Label + ?Sized>(&mut self, id: &L) {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_popup_open(p) }
    }
    pub fn popup_close(&mut self) {
        unsafe { sys::gy_popup_close() }
    }
    /// (new in 0.10) a short note at the bottom right for ms (0 or less: 4000); never takes the focus
    pub fn toast<L: Label + ?Sized>(&mut self, text: &L, ms: i32) {
        let p = self.gui.s.p(0, text);
        unsafe { sys::gy_toast(p, ms) }
    }
    /// (new in 0.10) the toasts shown or fading now
    pub fn toast_count(&mut self) -> i32 {
        unsafe { sys::gy_toast_count() }
    }
    /// (new in 1.0) register a command and its key (0 none); true on the frame it runs
    pub fn command<L: Label + ?Sized>(&mut self, name: &L, key: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_command(p, key) != 0 }
    }
    /// (new in 1.0) run it: the next `command(name)` returns true
    pub fn command_run<L: Label + ?Sized>(&mut self, name: &L) {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_command_run(p) }
    }
    /// (new in 1.0) the palette (opt-in, Ctrl+Shift+P): call once a frame, first; true while open
    pub fn command_palette(&mut self) -> bool {
        unsafe { sys::gy_command_palette() != 0 }
    }
    /// (new in 1.0) open the palette by code
    pub fn command_palette_open(&mut self) {
        unsafe { sys::gy_command_palette_open() }
    }
    /// (new in 1.0) the commands known
    pub fn command_count(&mut self) -> i32 {
        unsafe { sys::gy_command_count() }
    }
    /// (new in 1.0) an inline bar (`kind`: GY_INFO_*) with a close button; slides open and shut; true when closed
    pub fn infobar<L: Label + ?Sized>(&mut self, label: &L, kind: i32, open: &mut bool) -> bool {
        let p = self.gui.s.p(0, label);
        let mut i: c_int = *open as c_int;
        let r = unsafe { sys::gy_info_bar(p, kind, &mut i) };
        *open = i != 0;
        r != 0
    }
    /// (GUICY_TILING_FULL) a heading that stays pinned at a scroll region's top
    #[cfg(feature = "tiling_full")]
    pub fn section_sticky<L: Label + ?Sized>(&mut self, title: &L) {
        let p = self.gui.s.p(0, title);
        unsafe { sys::gy_section_sticky(p) }
    }
}
