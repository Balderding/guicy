//! Tiling (each part of a tool in its own tile), and the scale, fonts and theme.
use crate::sys;
use crate::text::{self, Label};
use crate::{Gui, Rect, Theme, Ui};
use core::ffi::c_int;

/// A tile's developer rule (`gy_rule`, with a Rust string for `tab_of`: no raw pointer in safe code)
#[derive(Debug, Clone, Copy, Default)]
pub struct Rule<'a> {
    /// `GY_SIDE_*`: the whole window's side it opens on
    pub side: i32,
    /// its width (left/right) or height (top/bottom) in DIPs; 0: a quarter
    pub w: f32,
    pub h: f32,
    /// or: a tab in this tile's stack
    pub tab_of: Option<&'a str>,
    /// `GY_LOCK_*`
    pub lock: i32,
    /// `GY_PLACE_*` (where it opens the first time; ignored with `no_overlay`)
    pub place: i32,
}

impl Gui {
    /// a tile's rule (make the rules before `tiles_load`); GUICy copies `tab_of`
    pub fn tile_rule(&mut self, name: &str, r: &Rule) {
        let n = self.s.p(0, name);
        let t = self.s.opt(1, r.tab_of);
        let raw = sys::gy_rule { side: r.side, w: r.w, h: r.h, tab_of: t, lock: r.lock, place: r.place };
        unsafe { sys::gy_tile_rule(n, raw) }
    }
    /// the layout as one line for the app's ini ("" for no layout); `None` when it would not fit even the
    /// header's biggest line
    pub fn tiles_save(&mut self) -> Option<String> {
        #[cfg(feature = "tiling_full")]
        let max = sys::GY_TILES_LINE as usize;
        #[cfg(not(feature = "tiling_full"))]
        let max = 1 << 16;
        text::read_line(256, max.max(256), |b, cap| unsafe { sys::gy_tiles_save(b, cap) })
    }
    /// `true` loaded; `false` refused (the layout as it was)
    pub fn tiles_load(&mut self, line: &str) -> bool {
        let l = crate::ui_widgets::cstring(line);
        unsafe { sys::gy_tiles_load(l.as_ptr()) != 0 }
    }
    /// the tile keys as one line
    pub fn tile_keys_save(&mut self) -> Option<String> {
        text::read_line(1024, 1 << 16, |b, cap| unsafe { sys::gy_tile_keys_save(b, cap) })
    }
    pub fn tile_keys_load(&mut self, line: &str) -> bool {
        let l = crate::ui_widgets::cstring(line);
        unsafe { sys::gy_tile_keys_load(l.as_ptr()) != 0 }
    }
    /// the app's own keys (`key::code(mods, key)`): tile keys never take them (GUICy copies the list)
    pub fn keys_owned(&mut self, keys: &[i32]) {
        unsafe { sys::gy_keys_owned(keys.as_ptr(), keys.len() as c_int) }
    }
    /// the user can change nothing in the layout
    pub fn layout_lock(&mut self, on: bool) {
        unsafe { sys::gy_layout_lock(on as c_int) }
    }
    /// back to the code layout
    pub fn tiles_reset(&mut self) {
        unsafe { sys::gy_tiles_reset() }
    }
    /// which arrangements the layout keys visit (bits `1 << GY_ARR_*`)
    pub fn tile_layouts(&mut self, mask: u32) {
        unsafe { sys::gy_tile_layouts(mask) }
    }
    /// the app's layout version, 1..999999
    pub fn tiles_version(&mut self, v: i32) {
        unsafe { sys::gy_tiles_version(v) }
    }
    /// (GUICY_TILING_FULL) the user may lock tiles
    #[cfg(feature = "tiling_full")]
    pub fn allow_user_lock(&mut self, on: bool) {
        unsafe { sys::gy_allow_user_lock(on as c_int) }
    }
    /// how the monitor factor is chosen (`GY_SCALE_*`)
    pub fn scale_mode(&mut self, mode: i32) {
        unsafe { sys::gy_scale_mode(mode) }
    }
    /// GY_SCALE_FIXED: the app's own factor (also the off-screen one)
    pub fn scale_set(&mut self, f: f32) {
        unsafe { sys::gy_scale_set(f) }
    }
    pub fn scale(&self) -> f32 {
        unsafe { sys::gy_scale() }
    }
    /// the theme font's size, px at 100 %
    pub fn font_size(&mut self, px: i32) {
        unsafe { sys::gy_font_size(px) }
    }
    /// 0.75 .. 3.0
    pub fn zoom_set(&mut self, z: f32) {
        unsafe { sys::gy_zoom_set(z) }
    }
    pub fn zoom(&self) -> f32 {
        unsafe { sys::gy_zoom() }
    }
    /// the zoom and font size as one ini line
    pub fn view_save(&mut self) -> Option<String> {
        text::read_line(256, 4096, |b, cap| unsafe { sys::gy_view_save(b, cap) })
    }
    pub fn view_load(&mut self, line: &str) -> bool {
        let l = crate::ui_widgets::cstring(line);
        unsafe { sys::gy_view_load(l.as_ptr()) != 0 }
    }
    /// a font slot (face, px, bold); its index for `Ui::font`
    pub fn font_add(&mut self, face: &str, px: i32, bold: bool) -> i32 {
        let f = self.s.p(0, face);
        unsafe { sys::gy_font_add(f, px, bold as c_int) }
    }
    /// the theme (a copy)
    pub fn theme(&self) -> Theme {
        let p = unsafe { sys::gy_theme_get() };
        if p.is_null() {
            Theme::default()
        } else {
            unsafe { *p }
        }
    }
    /// GUICy copies it
    pub fn theme_set(&mut self, t: &Theme) {
        unsafe { sys::gy_theme_set(t) }
    }
}

impl<'g> Ui<'g> {
    /// `true` when the tile shows: then put its widgets
    pub fn tile<L: Label + ?Sized>(&mut self, name: &L) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile(p) != 0 }
    }
    pub fn tile_open<L: Label + ?Sized>(&mut self, name: &L) {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_open(p) }
    }
    pub fn tile_close<L: Label + ?Sized>(&mut self, name: &L) {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_close(p) }
    }
    pub fn tile_focus<L: Label + ?Sized>(&mut self, name: &L) {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_focus(p) }
    }
    /// the container around the tile's stack takes `arr` (`GY_ARR_*`)
    pub fn tile_arrange<L: Label + ?Sized>(&mut self, name: &L, arr: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_arrange(p, arr) != 0 }
    }
    /// the tile's content rect when shown this frame
    pub fn tile_rect<L: Label + ?Sized>(&mut self, name: &L) -> Option<Rect> {
        let p = self.gui.s.p(0, name);
        let mut r = Rect::default();
        (unsafe { sys::gy_tile_rect(p, &mut r) } != 0).then_some(r)
    }
    /// move a tile to `GY_PLACE_*` by code
    #[cfg(not(feature = "no_overlay"))]
    pub fn tile_place<L: Label + ?Sized>(&mut self, name: &L, place: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_place(p, place) != 0 }
    }
    /// `GY_PLACE_*`, or -1 when closed or unknown
    #[cfg(not(feature = "no_overlay"))]
    pub fn tile_place_get<L: Label + ?Sized>(&mut self, name: &L) -> i32 {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_place_get(p) }
    }
    /// a floating or scratchpad tile's outer rect
    #[cfg(not(feature = "no_overlay"))]
    pub fn tile_float_rect<L: Label + ?Sized>(&mut self, name: &L) -> Option<Rect> {
        let p = self.gui.s.p(0, name);
        let mut r = Rect::default();
        (unsafe { sys::gy_tile_float_rect(p, &mut r) } != 0).then_some(r)
    }
    #[cfg(not(feature = "no_overlay"))]
    pub fn tile_float_set<L: Label + ?Sized>(&mut self, name: &L, r: Rect) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_float_set(p, r) != 0 }
    }
    /// (full) the user's lock on a tile, as from your own menu
    #[cfg(feature = "tiling_full")]
    pub fn tile_user_lock<L: Label + ?Sized>(&mut self, name: &L, on: bool) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_user_lock(p, on as c_int) != 0 }
    }
    /// (full) (code lock, user bits); code -1 for a tile GUICy has never seen
    #[cfg(feature = "tiling_full")]
    pub fn tile_locks<L: Label + ?Sized>(&mut self, name: &L) -> (i32, i32) {
        let p = self.gui.s.p(0, name);
        let mut u = 0;
        let c = unsafe { sys::gy_tile_locks(p, &mut u) };
        (c, u)
    }
    /// (full) one step back
    #[cfg(feature = "tiling_full")]
    pub fn layout_undo(&mut self) -> bool {
        unsafe { sys::gy_layout_undo() != 0 }
    }
    #[cfg(feature = "tiling_full")]
    pub fn layout_undo_count(&self) -> i32 {
        unsafe { sys::gy_layout_undo_count() }
    }
    /// (full) preselect where the next tile goes
    #[cfg(feature = "tiling_full")]
    pub fn tile_presel<L: Label + ?Sized>(&mut self, name: &L, side: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_presel(p, side) != 0 }
    }
    /// (full) the master settings of the container around the tile's stack
    #[cfg(feature = "tiling_full")]
    pub fn tile_master<L: Label + ?Sized>(&mut self, name: &L, nmaster: i32, mfact: f32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_master(p, nmaster, mfact) != 0 }
    }
    /// (full) count rules for the container around the tile's stack (GUICy copies them)
    #[cfg(feature = "tiling_full")]
    pub fn tile_count_rules<L: Label + ?Sized>(&mut self, name: &L, r: &[crate::CountRule]) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_count_rules(p, r.as_ptr(), r.len() as c_int) != 0 }
    }
    /// font slot i for the next widgets (0: the theme font)
    pub fn font(&mut self, i: i32) {
        unsafe { sys::gy_font(i) }
    }
    pub fn scale(&self) -> f32 {
        unsafe { sys::gy_scale() }
    }
    /// the theme (a copy)
    pub fn theme(&self) -> Theme {
        self.gui.theme()
    }
}
