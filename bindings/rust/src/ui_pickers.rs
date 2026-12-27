//! Pickers (W4): colour, date, time, a searchable combo, key, font. They return `GY_PICK_*` flags.
use crate::sys;
use crate::text::{self, Label};
use crate::{callback, Color, Date, FontChoice, Time, Ui};
use core::ffi::{c_char, c_int, c_void};

/// straight ARGB to a premultiplied `Color`
pub fn premul(argb: u32) -> Color {
    unsafe { sys::gy_color_premul(argb) }
}
/// "#68C470" or "#68C470FF"
pub fn color_hex(argb: u32, alpha: bool) -> String {
    text::read_line(16, 64, |b, cap| unsafe { sys::gy_color_hex(argb, alpha as c_int, b, cap) }).unwrap_or_default()
}
/// "#RGB", "#RRGGBB", "#RRGGBBAA" ('#' optional)
pub fn color_parse(s: &str) -> Option<u32> {
    let c = crate::ui_widgets::cstring(s);
    let mut v = 0u32;
    (unsafe { sys::gy_color_parse(c.as_ptr(), &mut v) } != 0).then_some(v)
}
/// the local date
pub fn today() -> Date {
    unsafe { sys::gy_date_today() }
}
/// "Ctrl+Shift+K", "none"
pub fn key_name(key: i32) -> String {
    text::read_line(64, 1024, |b, cap| unsafe { sys::gy_key_name(key, b, cap) }).unwrap_or_default()
}
/// the reverse of `key_name`; 0 when not a key
pub fn key_parse(s: &str) -> i32 {
    let c = crate::ui_widgets::cstring(s);
    unsafe { sys::gy_key_parse(c.as_ptr()) }
}
/// the GUICy key it is too ("zoom_in", "tile focus_left"), if any
pub fn key_clash(key: i32) -> Option<String> {
    let p = unsafe { sys::gy_key_clash(key) };
    (!p.is_null()).then(|| text::from_c(p))
}
/// the installed font faces
pub fn font_count() -> i32 {
    unsafe { sys::gy_font_count() }
}
pub fn font_name(i: i32) -> Option<String> {
    let p = unsafe { sys::gy_font_name(i) };
    (!p.is_null()).then(|| text::from_c(p))
}

impl<'g> Ui<'g> {
    /// `argb` straight 0xAARRGGBB; `swatches` (at most 16) are this picker's presets (GUICy reads them during
    /// this call only: `gy_color_swatches` is called right before it)
    pub fn color_pick<L: Label + ?Sized>(&mut self, label: &L, argb: &mut u32, flags: i32, swatches: &[u32]) -> i32 {
        let p = self.gui.s.p(0, label);
        let sw: Vec<u32> = swatches.iter().take(16).copied().collect();
        unsafe {
            sys::gy_color_swatches(if sw.is_empty() { core::ptr::null() } else { sw.as_ptr() }, sw.len() as c_int);
            sys::gy_color_pick(p, argb, flags)
        }
    }
    /// a date; `range` limits this picker only
    pub fn date_pick<L: Label + ?Sized>(&mut self, label: &L, d: &mut Date, flags: i32, range: Option<(Date, Date)>) -> i32 {
        if let Some((lo, hi)) = range {
            unsafe { sys::gy_date_range(lo, hi) };
        }
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_date_pick(p, d, flags) }
    }
    pub fn time_pick<L: Label + ?Sized>(&mut self, label: &L, t: &mut Time, flags: i32) -> i32 {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_time_pick(p, t, flags) }
    }
    /// a searchable combo over items
    pub fn combo_find<L: Label + ?Sized>(&mut self, label: &L, sel: &mut i32, items: &[&str]) -> i32 {
        let p = self.gui.s.p(0, label);
        let it = self.gui.s.list(1, items);
        unsafe { sys::gy_combo_find(p, sel, it) }
    }
    /// a searchable combo over n items from a closure (a panic in it is caught at the C edge, re-raised after)
    pub fn combo_find_n<L: Label + ?Sized>(&mut self, label: &L, sel: &mut i32, n: i32, mut item: impl FnMut(i32) -> String) -> i32 {
        let p = self.gui.s.p(0, label);
        let mut ctx = callback::TextCtx { f: &mut item, buf: Vec::with_capacity(64) };
        let r = unsafe { sys::gy_combo_find_n(p, sel, n, Some(callback::text_tramp), &mut ctx as *mut callback::TextCtx as *mut c_void) };
        drop(ctx);
        callback::rethrow();
        r
    }
    /// `key`: `key::code(mods, key)` or 0
    pub fn key_pick<L: Label + ?Sized>(&mut self, label: &L, key: &mut i32) -> i32 {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_key_pick(p, key) }
    }
    pub fn font_pick<L: Label + ?Sized>(&mut self, label: &L, f: &mut FontChoice, flags: i32) -> i32 {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_font_pick(p, f, flags) }
    }
}

impl FontChoice {
    /// the face as a string
    pub fn face_str(&self) -> String {
        let b: Vec<u8> = self.face.iter().take_while(|&&c| c != 0).map(|&c| c as u8).collect();
        String::from_utf8_lossy(&b).into_owned()
    }
    /// a font by name (cut to 63 bytes at a character boundary)
    pub fn new(face: &str, px: i32, bold: bool) -> FontChoice {
        let mut f = FontChoice::default();
        let mut n = face.len().min(63);
        while !face.is_char_boundary(n) {
            n -= 1;
        }
        for (i, b) in face.as_bytes()[..n].iter().enumerate() {
            f.face[i] = *b as c_char;
        }
        f.px = px;
        f.bold = bold as c_int;
        f
    }
}
