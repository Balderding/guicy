//! Tiling (each part of a tool in its own tile), and the scale, fonts and theme.
use crate::sys;
use crate::text::{self, Label};
use crate::{Gui, Rect, Theme, Ui};
use core::ffi::c_int;

/// A tile's developer rule (`gy_rule`, with Rust strings for `tab_of`, `slot` and `region`: no raw pointer in
/// safe code)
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
    /// the template slot it opens in, first of all (`tiles_template`)
    pub slot: Option<&'a str>,
    /// the template region it must stay inside (a lock)
    pub region: Option<&'a str>,
}

impl Gui {
    /// a tile's rule (make the rules before `tiles_load`); GUICy copies `tab_of`, `slot` and `region`
    pub fn tile_rule(&mut self, name: &str, r: &Rule) {
        let n = self.s.p(0, name);
        let t = self.s.opt(1, r.tab_of);
        let sl = self.s.opt(2, r.slot);
        let rg = self.s.opt(3, r.region);
        let raw = sys::gy_rule { side: r.side, w: r.w, h: r.h, tab_of: t, lock: r.lock, place: r.place, slot: sl, region: rg };
        unsafe { sys::gy_tile_rule(n, raw) }
    }
    /// a layout of named empty places (`{slot}`, `<region>` in the gy2 grammar); call it before `tile_rule`
    /// and `tiles_load`. `None` or "": no template. `false`: refused (the old template stays; `last_error`
    /// says why)
    pub fn tiles_template(&mut self, body: Option<&str>) -> bool {
        let b = self.s.opt(0, body);
        unsafe { sys::gy_tiles_template(b) != 0 }
    }
    /// which of `GY_TILES_CLOSED_STRIP`, `GY_TILES_FOCUS_MOUSE`, `GY_TILES_FOCUS_BORDER` are on
    pub fn tiles_options(&mut self, flags: i32) {
        unsafe { sys::gy_tiles_options(flags) }
    }
    pub fn tiles_options_get(&self) -> i32 {
        unsafe { sys::gy_tiles_options_get() }
    }
    /// gaps in DIPs between neighbouring tiles and around the tile area (each 0..32)
    pub fn tiles_gaps(&mut self, inner: f32, outer: f32) {
        unsafe { sys::gy_tiles_gaps(inner, outer) }
    }
    /// the tiles the user closed (never the ones the app closed), newest first, as their whole labels
    pub fn tiles_closed(&self) -> Vec<String> {
        let n = unsafe { sys::gy_tiles_closed(core::ptr::null_mut(), 0) };
        if n <= 0 {
            return Vec::new();
        }
        let mut p: Vec<*const core::ffi::c_char> = vec![core::ptr::null(); n as usize];
        let got = unsafe { sys::gy_tiles_closed(p.as_mut_ptr(), n) }.clamp(0, n) as usize;
        p[..got].iter().map(|&q| text::from_c(q)).collect()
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
        unsafe { sys::gy_keys_own(keys.as_ptr(), keys.len() as c_int) }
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
        unsafe { sys::gy_tiles_layouts(mask) }
    }
    /// the app's layout version, 1..999999
    pub fn tiles_version(&mut self, v: i32) {
        unsafe { sys::gy_tiles_version(v) }
    }
    /// (GUICY_TILING_FULL) the user may lock tiles
    #[cfg(feature = "tiling_full")]
    pub fn allow_user_lock(&mut self, on: bool) {
        unsafe { sys::gy_tile_user_lock_allow(on as c_int) }
    }
    /// (full) T3: how many workspaces the user may use, 1..9 (1: none, and Alt+digits stay the app's); call it
    /// before `tiles_load`
    #[cfg(feature = "tiling_full")]
    pub fn workspaces(&mut self, n: i32) {
        unsafe { sys::gy_workspaces(n) }
    }
    /// (full) your pin: the tile goes into the pinned band (on every workspace) and the user can't take it out;
    /// `false` lifts your pin
    #[cfg(feature = "tiling_full")]
    pub fn tile_pin(&mut self, name: &str, on: bool) {
        let p = self.s.p(0, name);
        unsafe { sys::gy_tile_pin(p, on as c_int) }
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
        unsafe { sys::gy_font_size_set(px) }
    }
    /// 0.75 .. 3.0
    pub fn zoom_set(&mut self, z: f32) {
        unsafe { sys::gy_zoom_set(z) }
    }
    pub fn zoom(&self) -> f32 {
        unsafe { sys::gy_zoom() }
    }
    /// the library's version as MAJOR*10000 + MINOR*100 + PATCH (`gy_version`)
    pub fn version(&self) -> i32 {
        unsafe { sys::gy_version() }
    }
    /// everything the user changes as one text (`gy_state_save`, docs/state-format.md): the view, the tiles, the
    /// tile keys, these tables (in a fixed order) and the style
    pub fn state_save(&mut self, tables: &mut [&mut crate::Table]) -> Option<String> {
        let ptrs: Vec<*mut sys::gy_table> = tables.iter_mut().map(|t| t.fix()).collect();
        let tp = if ptrs.is_empty() { core::ptr::null() } else { ptrs.as_ptr() };
        let n = unsafe { sys::gy_state_save(core::ptr::null_mut(), 0, tp, ptrs.len() as c_int) };
        if n <= 0 {
            return None;
        }
        let mut buf = vec![0u8; n as usize + 1];
        let r = unsafe { sys::gy_state_save(buf.as_mut_ptr().cast(), n + 1, tp, ptrs.len() as c_int) };
        if r != n {
            return None;
        }
        buf.truncate(n as usize);
        Some(String::from_utf8_lossy(&buf).into_owned())
    }
    /// reads a `state_save` text back: `true` every part loaded
    pub fn state_load(&mut self, text: &str, tables: &mut [&mut crate::Table]) -> bool {
        let ptrs: Vec<*mut sys::gy_table> = tables.iter_mut().map(|t| t.fix()).collect();
        let tp = if ptrs.is_empty() { core::ptr::null() } else { ptrs.as_ptr() };
        let l = crate::ui_widgets::cstring(text);
        unsafe { sys::gy_state_load(l.as_ptr(), tp, ptrs.len() as c_int) != 0 }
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
    /// the theme back to the built-in one; style overrides are left alone
    pub fn theme_default(&mut self) {
        unsafe { sys::gy_theme_default() }
    }
    /// font 0's face (31 bytes at most; "" is Segoe UI). `false`: not installed (Segoe UI is used and
    /// `last_error` says so), or the name has a NUL in it (nothing changes)
    pub fn font_face(&mut self, face: &str) -> bool {
        if face.contains('\0') {
            return false;
        }
        let f = crate::ui_widgets::cstring(face);
        unsafe { sys::gy_font_face(f.as_ptr()) != 0 }
    }
    /// one style override: `GY_CTL_*`, `GY_PROP_*`; colours straight 0xAARRGGBB
    pub fn style_set(&mut self, control: i32, prop: i32, value: u32) {
        unsafe { sys::gy_style_set(control, prop, value) }
    }
    pub fn style_unset(&mut self, control: i32, prop: i32) {
        unsafe { sys::gy_style_unset(control, prop) }
    }
    /// the override as it was set, or `None` when it is not set
    pub fn style_get(&self, control: i32, prop: i32) -> Option<u32> {
        let mut v = 0u32;
        (unsafe { sys::gy_style_get(control, prop, &mut v) } != 0).then_some(v)
    }
    /// every override unset; the theme is left alone
    pub fn style_clear(&mut self) {
        unsafe { sys::gy_style_clear() }
    }
    /// a `.gys` style file (all or nothing; `last_error` says why it was refused; a path with a NUL: `false`)
    pub fn style_load(&mut self, path: &str) -> bool {
        if path.contains('\0') {
            return false;
        }
        let p = crate::ui_widgets::cstring(path);
        unsafe { sys::gy_style_load(p.as_ptr()) != 0 }
    }
    /// `.gys` text (64 KB at most)
    pub fn style_load_mem(&mut self, text: &str) -> bool {
        let n = c_int::try_from(text.len()).unwrap_or(c_int::MAX);
        unsafe { sys::gy_style_load_mem(text.as_ptr().cast(), n) != 0 }
    }
    /// the style as a `.gys` file
    pub fn style_save(&mut self, path: &str) -> bool {
        if path.contains('\0') {
            return false;
        }
        let p = crate::ui_widgets::cstring(path);
        unsafe { sys::gy_style_save(p.as_ptr()) != 0 }
    }
    /// the style as `.gys` text (what `style_save` would write); `None` when styles are compiled out
    pub fn style_save_mem(&mut self) -> Option<String> {
        let mut cap: c_int = 4096;
        while cap <= 1 << 20 {
            let mut buf = vec![0u8; cap as usize];
            let r = unsafe { sys::gy_style_save_mem(buf.as_mut_ptr().cast(), cap) };
            if r >= 0 {
                buf.truncate(r as usize);
                return Some(String::from_utf8_lossy(&buf).into_owned());
            }
            cap *= 2;
        }
        None
    }
    /// one of the ready styles (`GY_STYLE_*`): it replaces the theme and the overrides; `false` out of range
    pub fn style_ready(&mut self, which: i32) -> bool {
        unsafe { sys::gy_style_ready(which) != 0 }
    }
    /// a ready style's name ("" out of range)
    pub fn style_ready_name(&self, which: i32) -> String {
        text::from_c(unsafe { sys::gy_style_ready_name(which) })
    }
    /// a ready style's `.gys` text ("" out of range)
    pub fn style_ready_text(&self, which: i32) -> String {
        text::from_c(unsafe { sys::gy_style_ready_text(which) })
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
    /// `true`: the tile has news (a gold dot on its tab until the user focuses it); `false`: the dot goes.
    /// Returns whether a dot is now set
    pub fn tile_attention<L: Label + ?Sized>(&mut self, name: &L, on: bool) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_attention(p, on as c_int) != 0 }
    }
    /// `true` while its dot is set
    pub fn tile_attention_get<L: Label + ?Sized>(&mut self, name: &L) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_attention_get(p) != 0 }
    }
    /// bring back a tile the user closed, as a click on its button in the closed strip
    pub fn tile_reopen<L: Label + ?Sized>(&mut self, name: &L) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_reopen(p) != 0 }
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
    /// (full) T3: the shown workspace, 1..9 (1 when there are none)
    #[cfg(feature = "tiling_full")]
    pub fn workspace(&self) -> i32 {
        unsafe { sys::gy_workspace() }
    }
    /// (full) show workspace `ws` (1..n), as Alt+<ws> does; `false`: outside 1..n, or a drag is held
    #[cfg(feature = "tiling_full")]
    pub fn workspace_set(&mut self, ws: i32) -> bool {
        unsafe { sys::gy_workspace_set(ws) != 0 }
    }
    /// (full) move a tile to workspace `ws` (1..n); `false`: not moved (no such open tile, your pin, no room)
    #[cfg(feature = "tiling_full")]
    pub fn tile_send<L: Label + ?Sized>(&mut self, name: &L, ws: i32) -> bool {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_send(p, ws) != 0 }
    }
    /// (full) where a tile is: 1..9 its workspace, 0 pinned (on every workspace), -1 closed or unknown
    #[cfg(feature = "tiling_full")]
    pub fn tile_workspace<L: Label + ?Sized>(&mut self, name: &L) -> i32 {
        let p = self.gui.s.p(0, name);
        unsafe { sys::gy_tile_workspace(p) }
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
