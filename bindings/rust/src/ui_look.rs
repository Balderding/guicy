//! The look: the light / dark / system theme mode, accessibility settings, per-widget size overrides and the
//! easing helper.
use crate::{sys, Gui, Label, Ui};
use core::ffi::c_int;

/// which colours the theme uses (`GY_THEME_*`)
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, Default)]
pub enum ThemeMode {
    /// the dark colours (GUICy's default)
    #[default]
    Dark,
    /// the light colours
    Light,
    /// follow Windows' app mode, also when the user changes it (dark where Windows has none to read)
    System,
}
impl ThemeMode {
    fn raw(self) -> c_int {
        match self {
            ThemeMode::Dark => sys::GY_THEME_DARK,
            ThemeMode::Light => sys::GY_THEME_LIGHT,
            ThemeMode::System => sys::GY_THEME_SYSTEM,
        }
    }
}

/// which accessibility parts are on (`GY_A11Y_*`); combine with `|`
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct A11y(pub i32);
impl A11y {
    /// none
    pub const NONE: A11y = A11y(0);
    /// Windows' Text size setting scales the text
    pub const TEXT_SIZE: A11y = A11y(sys::GY_A11Y_TEXT_SIZE);
    /// a hidden system caret at the edit box's caret, for Magnifier, the text cursor indicator and IMEs
    pub const SYSTEM_CARET: A11y = A11y(sys::GY_A11Y_SYSTEM_CARET);
    /// the caret blinks at Windows' rate and is as wide as Windows' caret
    pub const CARET_LOOK: A11y = A11y(sys::GY_A11Y_CARET_LOOK);
    /// all of them (GUICy's default)
    pub const ALL: A11y = A11y(sys::GY_A11Y_ALL);
    pub fn contains(self, o: A11y) -> bool {
        self.0 & o.0 == o.0
    }
}
impl core::ops::BitOr for A11y {
    type Output = A11y;
    fn bitor(self, o: A11y) -> A11y {
        A11y(self.0 | o.0)
    }
}
impl Default for A11y {
    fn default() -> A11y {
        A11y::ALL
    }
}

/// a theme size the closure of [`Ui::size`] changes (`GY_SIZE_*`)
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Size {
    /// theme.pad: the space inside a frame or panel edge
    Pad,
    /// theme.gap: the space between widgets
    Gap,
    /// theme.row_h: the height of one row of widgets
    RowH,
    /// theme.radius: the corner radius of buttons and fields
    Radius,
}
impl Size {
    fn raw(self) -> c_int {
        match self {
            Size::Pad => sys::GY_SIZE_PAD,
            Size::Gap => sys::GY_SIZE_GAP,
            Size::RowH => sys::GY_SIZE_ROW_H,
            Size::Radius => sys::GY_SIZE_RADIUS,
        }
    }
}

impl Gui {
    /// the theme's colours: dark, light or Windows' own mode. `true` when the light colours are in use now
    pub fn theme_mode(&mut self, mode: ThemeMode) -> bool {
        unsafe { sys::gy_theme_mode(mode.raw()) != 0 }
    }
    /// `true` when the light colours are in use (nothing changes)
    pub fn theme_light(&self) -> bool {
        unsafe { sys::gy_theme_light() != 0 }
    }
    /// which accessibility parts are on (default `A11y::ALL`)
    pub fn a11y(&mut self, flags: A11y) {
        unsafe { sys::gy_a11y(flags.0) }
    }
    /// Windows' Text size in effect, percent: 100 ..= 225 (100 when `A11y::TEXT_SIZE` is off)
    pub fn text_size(&self) -> i32 {
        unsafe { sys::gy_text_size() }
    }
}

impl<'g> Ui<'g> {
    /// one theme size for the closure's widgets, `em` in em of the theme font (0 ..= 64), as `color` does for a
    /// colour (32 deep at most)
    pub fn size<R>(&mut self, which: Size, em: f32, f: impl FnOnce(&mut Ui) -> R) -> R {
        unsafe { sys::gy_push_size(which.raw(), em) };
        let r = f(self);
        unsafe { sys::gy_pop_size() };
        r
    }
    /// a value that follows `target`: the first call for an id gives `target`; when `target` changes, the value
    /// eases to it over `ms` (fast first, then slower) and asks for frames only while it moves
    pub fn anim<L: Label + ?Sized>(&mut self, id: &L, target: f32, ms: i32) -> f32 {
        let p = self.gui.s.p(0, id);
        unsafe { sys::gy_anim(p, target, ms) }
    }
}
