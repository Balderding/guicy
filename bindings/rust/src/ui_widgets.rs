//! Widgets: one method per public function, named without `gy_`. Text is never a C format: `text`,
//! `text_col` and `table_text` pass `"%s"` and the caller's string (format with `format!` in Rust).
use crate::sys;
use crate::text::Label;
use crate::{callback, Color, Drag, Rect, TextBuf, Ui};
use core::ffi::c_int;

static PCT_S: &[u8; 3] = b"%s\0";
fn ps() -> *const core::ffi::c_char {
    PCT_S.as_ptr() as *const core::ffi::c_char
}
fn io(v: &mut bool, f: impl FnOnce(*mut c_int) -> c_int) -> c_int {
    let mut i = *v as c_int;
    let r = f(&mut i);
    *v = i != 0;
    r
}

impl<'g> Ui<'g> {
    /// one line of text (drawn as it is: `"%d"` shows as `%d`)
    pub fn text<L: Label + ?Sized>(&mut self, s: &L) {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_text(ps(), p) }
    }
    /// one line in colour c
    pub fn text_col<L: Label + ?Sized>(&mut self, c: Color, s: &L) {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_text_col(c, ps(), p) }
    }
    /// wrapped to the cell's width; the row grows to fit
    pub fn text_wrap<L: Label + ?Sized>(&mut self, s: &L) {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_text_wrap(p) }
    }
    /// a heading row
    pub fn section<L: Label + ?Sized>(&mut self, title: &L) {
        let p = self.gui.s.p(0, title);
        unsafe { sys::gy_section(p) }
    }
    /// `true` on the frame it was clicked
    pub fn button<L: Label + ?Sized>(&mut self, label: &L) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button(p) != 0 }
    }
    /// also when `key` is pressed (outside edit boxes)
    pub fn button_key<L: Label + ?Sized>(&mut self, label: &L, key: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_key(p, key) != 0 }
    }
    /// the primary-action look
    pub fn button_accent<L: Label + ?Sized>(&mut self, label: &L) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_accent(p) != 0 }
    }
    pub fn button_toggle<L: Label + ?Sized>(&mut self, label: &L, on: &mut bool) -> bool {
        let p = self.gui.s.p(0, label);
        io(on, |i| unsafe { sys::gy_button_toggle(p, i) }) != 0
    }
    /// `icon`: GY_ICON_*
    pub fn button_icon<L: Label + ?Sized>(&mut self, label: &L, icon: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_icon(p, icon) != 0 }
    }
    /// a button showing an image, w x h DIPs
    pub fn button_image<L: Label + ?Sized>(&mut self, label: &L, img: &crate::Image, w: f32, h: f32) -> bool {
        let id = if self.live(img) { img.id() } else { 0 };
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_image(p, id, w, h) != 0 }
    }
    /// a button with a menu of choices beside it; `true` when the button (or a choice) was pressed
    pub fn button_split<L: Label + ?Sized>(&mut self, label: &L, choice: &mut i32, items: &[&str]) -> bool {
        let p = self.gui.s.p(0, label);
        let it = self.gui.s.list(1, items);
        unsafe { sys::gy_button_split(p, choice, it) != 0 }
    }
    /// `true` on the press and then repeatedly while held
    pub fn button_repeat<L: Label + ?Sized>(&mut self, label: &L) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_repeat(p) != 0 }
    }
    pub fn link<L: Label + ?Sized>(&mut self, label: &L) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_link(p) != 0 }
    }
    /// `true` when it changed `on`
    pub fn check<L: Label + ?Sized>(&mut self, label: &L, on: &mut bool) -> bool {
        let p = self.gui.s.p(0, label);
        io(on, |i| unsafe { sys::gy_check(p, i) }) != 0
    }
    /// a three-state check (0 off, 1 on, 2 mixed)
    pub fn check3<L: Label + ?Sized>(&mut self, label: &L, state: &mut i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_check_tri(p, state) != 0 }
    }
    pub fn switch<L: Label + ?Sized>(&mut self, label: &L, on: &mut bool) -> bool {
        let p = self.gui.s.p(0, label);
        io(on, |i| unsafe { sys::gy_switch(p, i) }) != 0
    }
    /// `true` when clicked (draw it selected when `on`)
    pub fn select<L: Label + ?Sized>(&mut self, label: &L, on: bool) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_select(p, on as c_int) != 0 }
    }
    /// one select per item; `true` when `sel` changed
    pub fn chips(&mut self, items: &[&str], sel: &mut i32) -> bool {
        let v: Vec<std::ffi::CString> = items.iter().map(|s| cstring(s)).collect();
        let p: Vec<*const core::ffi::c_char> = v.iter().map(|c| c.as_ptr()).collect();
        unsafe { sys::gy_chips(p.as_ptr(), p.len() as c_int, sel) != 0 }
    }
    pub fn radio<L: Label + ?Sized>(&mut self, label: &L, sel: &mut i32, value: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_radio(p, sel, value) != 0 }
    }
    pub fn radios(&mut self, items: &[&str], sel: &mut i32) -> bool {
        let v: Vec<std::ffi::CString> = items.iter().map(|s| cstring(s)).collect();
        let p: Vec<*const core::ffi::c_char> = v.iter().map(|c| c.as_ptr()).collect();
        unsafe { sys::gy_radios(p.as_ptr(), p.len() as c_int, sel) != 0 }
    }
    /// drag, wheel; `true` when changed
    pub fn slider<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, lo: f32, hi: f32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_slider(p, v, lo, hi) != 0 }
    }
    pub fn slider_i<L: Label + ?Sized>(&mut self, label: &L, v: &mut i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_slider_i(p, v, lo, hi) != 0 }
    }
    /// `fmt`: literal text, `%%`, and exactly one of `%f`, `%.Nf`, `%d`, `%i` (anything else: GUICy's "%.2f")
    pub fn slider_ex<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, lo: f32, hi: f32, step: f32, fmt: Option<&str>, flags: i32) -> bool {
        let p = self.gui.s.p(0, label);
        let f = self.gui.s.value_fmt(1, fmt);
        unsafe { sys::gy_slider_ex(p, v, lo, hi, step, f, flags) != 0 }
    }
    pub fn vslider<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, lo: f32, hi: f32, step: f32, h: f32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_vslider(p, v, lo, hi, step, h) != 0 }
    }
    pub fn number<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, step: f32, lo: f32, hi: f32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_number(p, v, step, lo, hi) != 0 }
    }
    pub fn number_i<L: Label + ?Sized>(&mut self, label: &L, v: &mut i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_number_i(p, v, lo, hi) != 0 }
    }
    /// two knobs, lo <= a <= b <= hi
    pub fn range<L: Label + ?Sized>(&mut self, label: &L, a: &mut f32, b: &mut f32, lo: f32, hi: f32, step: f32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_range(p, a, b, lo, hi, step) != 0 }
    }
    pub fn range_i<L: Label + ?Sized>(&mut self, label: &L, a: &mut i32, b: &mut i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_range_i(p, a, b, lo, hi) != 0 }
    }
    /// a rotary knob; `fmt` as in `slider_ex`
    pub fn knob<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, lo: f32, hi: f32, def: f32, fmt: Option<&str>) -> bool {
        let p = self.gui.s.p(0, label);
        let f = self.gui.s.value_fmt(1, fmt);
        unsafe { sys::gy_knob(p, v, lo, hi, def, f) != 0 }
    }
    /// a typed number with arrows; `fmt` as in `slider_ex`
    pub fn spin<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, step: f32, lo: f32, hi: f32, fmt: Option<&str>) -> bool {
        let p = self.gui.s.p(0, label);
        let f = self.gui.s.value_fmt(1, fmt);
        unsafe { sys::gy_spin(p, v, step, lo, hi, f) != 0 }
    }
    pub fn spin_i<L: Label + ?Sized>(&mut self, label: &L, v: &mut i32, step: i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_spin_i(p, v, step, lo, hi) != 0 }
    }
    /// a drop-down list; `true` when `sel` changed
    pub fn combo<L: Label + ?Sized>(&mut self, label: &L, sel: &mut i32, items: &[&str]) -> bool {
        let p = self.gui.s.p(0, label);
        let it = self.gui.s.list(1, items);
        unsafe { sys::gy_combo(p, sel, it) != 0 }
    }
    /// one line of editable text; `GY_EDIT_*` flags
    pub fn edit<L: Label + ?Sized>(&mut self, label: &L, buf: &mut TextBuf) -> i32 {
        let p = self.gui.s.p(0, label);
        let (b, cap) = buf.raw();
        unsafe { sys::gy_edit(p, b, cap) }
    }
    /// a one-line field with flags (`GY_FIELD_*`) and a hint shown while it is empty
    pub fn field<L: Label + ?Sized>(&mut self, label: &L, buf: &mut TextBuf, flags: i32, hint: Option<&str>) -> i32 {
        let p = self.gui.s.p(0, label);
        let h = self.gui.s.opt(1, hint);
        let (b, cap) = buf.raw();
        unsafe { sys::gy_field(p, b, cap, flags, h) }
    }
    /// a number typed in a field; `fmt` as in `slider_ex` (None: "%.3f")
    pub fn field_float<L: Label + ?Sized>(&mut self, label: &L, v: &mut f32, lo: f32, hi: f32, fmt: Option<&str>) -> bool {
        let p = self.gui.s.p(0, label);
        let f = self.gui.s.value_fmt(1, fmt);
        unsafe { sys::gy_field_f(p, v, lo, hi, f) != 0 }
    }
    pub fn field_int<L: Label + ?Sized>(&mut self, label: &L, v: &mut i32, lo: i32, hi: i32) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_field_i(p, v, lo, hi) != 0 }
    }
    /// let the focused edit box go
    pub fn unfocus(&mut self) {
        unsafe { sys::gy_unfocus() }
    }
    /// 0..1
    pub fn progress(&mut self, done: f32) {
        unsafe { sys::gy_progress(done) }
    }
    /// a bar for work of unknown length (new in 0.10)
    pub fn progress_busy(&mut self) {
        unsafe { sys::gy_progress_busy() }
    }
    /// a busy spinner, then the label (new in 0.10)
    pub fn spinner<L: Label + ?Sized>(&mut self, label: &L) {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_spinner(p) }
    }
    /// a loading placeholder w x h DIPs, 0: the cell's width or the row's height (new in 0.10)
    pub fn skeleton(&mut self, w: f32, h: f32) {
        unsafe { sys::gy_skeleton(w, h) }
    }
    /// a number counting from the one shown toward target over ms (new in 0.10)
    pub fn count<L: Label + ?Sized>(&mut self, id: &L, target: i32, ms: i32) -> i32 {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_anim_count(p, target, ms) }
    }
    /// start a shake of the widgets between shake_begin and shake_end with this label (new in 0.10)
    pub fn shake<L: Label + ?Sized>(&mut self, label: &L) {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_shake(p) }
    }
    /// the widgets drawn until shake_end move with label's shake (new in 0.10)
    pub fn shake_begin<L: Label + ?Sized>(&mut self, label: &L) {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_shake_begin(p) }
    }
    /// the end of shake_begin's widgets (new in 0.10)
    pub fn shake_end(&mut self) {
        unsafe { sys::gy_shake_end() }
    }
    /// a tooltip for the last widget
    pub fn tip<L: Label + ?Sized>(&mut self, text: &L) {
        let p = self.gui.s.p(0, text);
        unsafe { sys::gy_tip(p) }
    }
    /// a banner at the bottom of the window ("" clears it)
    pub fn error<L: Label + ?Sized>(&mut self, text: &L) {
        let p = self.gui.s.p(0, text);
        unsafe { sys::gy_error_show(p) }
    }
    /// the mouse is over the last widget
    pub fn hovered(&self) -> bool {
        unsafe { sys::gy_hovered() != 0 }
    }
    /// the last widget was clicked with that button
    pub fn clicked(&self, button: i32) -> bool {
        unsafe { sys::gy_clicked(button) != 0 }
    }
    /// the last widget has the keyboard focus
    pub fn item_focused(&self) -> bool {
        unsafe { sys::gy_item_focused() != 0 }
    }
    /// the last widget is held with the mouse, or is an edit box with the keys
    pub fn item_active(&self) -> bool {
        unsafe { sys::gy_item_active() != 0 }
    }
    /// the last widget changed its value in this frame
    pub fn item_edited(&self) -> bool {
        unsafe { sys::gy_item_edited() != 0 }
    }
    /// the last widget was let go after a change (once): the time to keep an undo step
    pub fn item_done(&self) -> bool {
        unsafe { sys::gy_item_done() != 0 }
    }
    /// the next widget that takes the keyboard focus gets it (an edit box: the keys, its text selected)
    pub fn focus_next(&mut self) {
        unsafe { sys::gy_focus_next() }
    }
    /// put text on the system clipboard
    pub fn clipboard_set<L: Label + ?Sized>(&mut self, text: &L) {
        let p = self.gui.s.p(0, text);
        unsafe { sys::gy_clipboard_set(p) }
    }
    /// the clipboard's text ("" when it holds none)
    pub fn clipboard_get(&self) -> String {
        crate::text::from_c(unsafe { sys::gy_clipboard_get() })
    }
    /// DIPs
    pub fn text_width<L: Label + ?Sized>(&mut self, s: &L) -> f32 {
        let p = self.gui.s.p(0, s);
        unsafe { sys::gy_text_width(p) }
    }
    pub fn line_height(&self) -> f32 {
        unsafe { sys::gy_line_height() }
    }
    /// the app's own keys: pressed this frame and not used by GUICy
    pub fn key_pressed(&self, key: i32) -> bool {
        unsafe { sys::gy_key_pressed(key) != 0 }
    }
    /// held now, whoever uses it
    pub fn key_down(&self, key: i32) -> bool {
        unsafe { sys::gy_key_down(key) != 0 }
    }
    /// `key::MOD_*` held now
    pub fn mods(&self) -> i32 {
        unsafe { sys::gy_mods() }
    }
    /// a mouse-drag area w x h DIPs (<= 0: the rest); draws nothing (draw into `last_rect()`)
    pub fn drag_area<L: Label + ?Sized>(&mut self, id: &L, w: f32, h: f32) -> Drag {
        let p = self.gui.s.p(0, id);
        let mut d = Drag::default();
        unsafe { sys::gy_drag_area(p, w, h, &mut d) };
        d
    }
    /// ask for a frame in ms even with no input
    pub fn animate(&mut self, ms: i32) {
        unsafe { sys::gy_animate(ms) }
    }
    /// all motion on (the default) or off: the drag card, the drop and swap slides, the tweens (`gy_motion`)
    pub fn motion(&mut self, on: bool) {
        unsafe { sys::gy_motion(on as i32) }
    }
    /// the motion level in force (`GY_MOTION_*`): gy_motion's, or off when Windows' animation effects are off
    pub fn motion_level(&mut self) -> i32 {
        unsafe { sys::gy_motion_level() }
    }
    /// an easing curve (`GY_EASE_*`) at t in 0..1, exact at the ends
    pub fn ease(&mut self, ease: i32, t: f32) -> f32 {
        unsafe { sys::gy_ease(ease, t) }
    }
    /// a number easing to target over ms on a curve; also true when it rests on target
    pub fn tween<L: Label + ?Sized>(&mut self, id: &L, target: f32, ms: i32, ease: i32) -> (f32, bool) {
        let p = self.gui.s.p(0, id);
        let mut d = 0;
        let v = unsafe { sys::gy_tween(p, target, ms, ease, &mut d) };
        (v, d != 0)
    }
    /// a rect easing to target (its four edges); also true when it rests on target
    pub fn tween_rect<L: Label + ?Sized>(&mut self, id: &L, target: Rect, ms: i32, ease: i32) -> (Rect, bool) {
        let p = self.gui.s.p(0, id);
        let mut d = 0;
        let v = unsafe { sys::gy_tween_rect(p, target, ms, ease, &mut d) };
        (v, d != 0)
    }
    /// a colour moving to target, channel by channel; also true when it rests on target
    pub fn tween_color<L: Label + ?Sized>(&mut self, id: &L, target: Color, ms: i32) -> (Color, bool) {
        let p = self.gui.s.p(0, id);
        let mut d = 0;
        let v = unsafe { sys::gy_tween_color(p, target, ms, &mut d) };
        (v, d != 0)
    }
    /// a number on a damped spring (period in ms, zeta 1 = no overshoot); also true when it rests on target
    pub fn spring<L: Label + ?Sized>(&mut self, id: &L, target: f32, period_ms: i32, zeta: f32) -> (f32, bool) {
        let p = self.gui.s.p(0, id);
        let mut d = 0;
        let v = unsafe { sys::gy_spring(p, target, period_ms, zeta, &mut d) };
        (v, d != 0)
    }
    /// true when anything moved in the last frame (for tests)
    pub fn anim_busy(&mut self) -> bool {
        unsafe { sys::gy_anim_busy() != 0 }
    }
    /// a shared-element move: the rect to draw at; when key was last drawn elsewhere it flies from there to r
    pub fn connect<L: Label + ?Sized>(&mut self, key: &L, r: Rect) -> Rect {
        let p = self.gui.s.p(0, key);
        unsafe { sys::gy_connect(p, r) }
    }
    /// let an edit box's caret glide along its line (off by default)
    pub fn caret_glide(&mut self, on: bool) {
        unsafe { sys::gy_caret_glide(on as i32) }
    }
    /// run this frame's UI once more before sleeping
    pub fn again(&mut self) {
        unsafe { sys::gy_again() }
    }
    /// a list of row texts from a closure, called only for the rows on screen (`table` must have no columns:
    /// `Table::list`). A panic in the closure is caught at the C edge and goes on after `gy_list` returns.
    pub fn list<L: Label + ?Sized>(&mut self, id: &L, table: &mut crate::Table, h: f32, mut text: impl FnMut(i32) -> String) -> i32 {
        let p = self.gui.s.p(0, id);
        let mut ctx = callback::TextCtx { f: &mut text, buf: Vec::with_capacity(64) };
        let r = unsafe { sys::gy_list(p, table.fix(), h, Some(callback::text_tramp), &mut ctx as *mut callback::TextCtx as *mut core::ffi::c_void) };
        drop(ctx);
        callback::rethrow();
        r
    }
}

pub(crate) fn cstring(s: &str) -> std::ffi::CString {
    let n = s.find('\0').unwrap_or(s.len());
    std::ffi::CString::new(&s[..n]).unwrap_or_default()
}
