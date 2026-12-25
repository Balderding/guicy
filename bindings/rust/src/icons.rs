//! Pixel icons (`GY_PIX_*`, 16 x 16 one-bit pictures, the `.gyi` file) and icon glyphs from Windows' own icon
//! fonts. The ids are typed: [`Pix`], with every icon as a constant in [`pix`](crate::pix).
use crate::{sys, Color, Error, Gui, Label, Ui};
use core::ffi::{c_char, c_int};

/// A pixel icon id (`GY_PIX_*`). The constants are in [`pix`](crate::pix) (`pix::FILE_OPEN`); [`Pix::find`] looks
/// one up by its name. Its `Debug` shows the name.
#[derive(Clone, Copy, PartialEq, Eq, Hash, PartialOrd, Ord)]
pub struct Pix(pub i32);

impl Pix {
    /// the id of a name, with or without `GY_PIX_`, any case (`"file_open"`, `"GY_PIX_FILE_OPEN"`); `None`: no such icon
    pub fn find(name: &str) -> Option<Pix> {
        if name.len() >= 64 || name.contains('\0') {
            return None; // GUICy reads 63 bytes at most
        }
        let c = crate::ui_widgets::cstring(name);
        let id = unsafe { sys::gy_icon_find(c.as_ptr()) };
        (id != 0).then_some(Pix(id))
    }
    /// the name without `GY_PIX_` (`"FILE_OPEN"`); `""` for an id that is no icon
    pub fn name(self) -> &'static str {
        let p = unsafe { sys::gy_icon_name(self.0) };
        if p.is_null() {
            return "";
        }
        // GUICy's name table is a static string list: it lives as long as the program
        unsafe { core::ffi::CStr::from_ptr::<'static>(p) }.to_str().unwrap_or("")
    }
    /// the raw id, for `sys::` and `Ui::button_icon`
    pub fn id(self) -> i32 {
        self.0
    }
}
impl core::fmt::Debug for Pix {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        match self.name() {
            "" => write!(f, "Pix({})", self.0),
            n => write!(f, "Pix::{n}"),
        }
    }
}
impl From<Pix> for i32 {
    fn from(p: Pix) -> i32 {
        p.0
    }
}

/// where an icon's picture came from (`GY_PIX_SRC_*`)
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum PixSrc {
    /// no picture: the icon draws nothing
    None,
    /// raygui's picture, as it came
    Raygui,
    /// raygui's picture, changed (`raygui-changed` in a `.gyi`)
    Changed,
    /// drawn for this app or for GUICy
    Own,
}
impl PixSrc {
    fn from_raw(v: c_int) -> PixSrc {
        match v {
            sys::GY_PIX_SRC_RAYGUI => PixSrc::Raygui,
            sys::GY_PIX_SRC_CHANGED => PixSrc::Changed,
            sys::GY_PIX_SRC_OWN => PixSrc::Own,
            _ => PixSrc::None,
        }
    }
    fn raw(self) -> c_int {
        match self {
            PixSrc::None => sys::GY_PIX_SRC_NONE,
            PixSrc::Raygui => sys::GY_PIX_SRC_RAYGUI,
            PixSrc::Changed => sys::GY_PIX_SRC_CHANGED,
            PixSrc::Own => sys::GY_PIX_SRC_OWN,
        }
    }
}

/// an icon's picture: 16 rows, the top bit of each the left pixel
pub type PixRows = [u16; 16];

/// `cp` as UTF-8, for building a label with an icon glyph (`format!("{} Search", icon_glyph_str(0xE721))`).
/// `""` for a value that is no character.
pub fn icon_glyph_str(cp: u32) -> String {
    let mut b = [0u8; 8];
    let n = unsafe { sys::gy_icon_glyph_utf8(cp, b.as_mut_ptr() as *mut c_char) };
    String::from_utf8_lossy(&b[..(n.clamp(0, 4) as usize)]).into_owned()
}

impl Gui {
    /// load a `.gyi` file (UTF-8 path): the number of icons it set. On any error nothing changed, and the error
    /// is `gy_last_error`'s line (which names the bad line of the file)
    pub fn icons_load(&mut self, path: &str) -> Result<i32, Error> {
        let p = self.s.p(0, path);
        match unsafe { sys::gy_icons_load(p) } {
            n if n >= 0 => Ok(n),
            _ => Err(Error::OpenFailed(self.last_error())),
        }
    }
    /// [`Gui::icons_load`] from `.gyi` text in memory
    pub fn icons_load_mem(&mut self, gyi: &str) -> Result<i32, Error> {
        let len = c_int::try_from(gyi.len()).map_err(|_| Error::BadSize)?;
        match unsafe { sys::gy_icons_load_mem(gyi.as_ptr() as *const c_char, len) } {
            n if n >= 0 => Ok(n),
            _ => Err(Error::OpenFailed(self.last_error())),
        }
    }
    /// every icon that has a picture, as `.gyi` text (what `icons_load_mem` reads back)
    pub fn icons_save(&mut self) -> String {
        let mut cap = unsafe { sys::gy_icons_save(core::ptr::null_mut(), 0) }.max(0) as usize + 1;
        loop {
            let mut b = vec![0u8; cap];
            let n = unsafe { sys::gy_icons_save(b.as_mut_ptr() as *mut c_char, cap as c_int) }.max(0) as usize;
            if n < cap {
                b.truncate(n);
                return String::from_utf8_lossy(&b).into_owned();
            }
            cap = n + 1; // cut: the icons changed in between (a log callback); once more with the room it said
        }
    }
    /// an icon's picture and where it came from (`PixSrc::None`: no picture, the rows all 0)
    pub fn icon_get(&self, pix: Pix) -> (PixSrc, PixRows) {
        let mut rows = [0u16; 16];
        let src = unsafe { sys::gy_icon_get(pix.0, rows.as_mut_ptr()) };
        (PixSrc::from_raw(src), rows)
    }
    /// set one icon's picture (`Some`), or take the set one out (`None`: the built-in picture shows again).
    /// `false` when `pix` is no icon id
    pub fn icon_set(&mut self, pix: Pix, rows: Option<(&PixRows, PixSrc)>) -> bool {
        let r = match rows {
            Some((r, src)) => unsafe { sys::gy_icon_set(pix.0, r.as_ptr(), src.raw()) },
            None => unsafe { sys::gy_icon_set(pix.0, core::ptr::null(), 0) },
        };
        r != 0
    }
    /// how many icons are built in: all of them with `GUICY_RAYGUI_ICONS`, else 0 (load a `.gyi` then)
    pub fn icons_builtin(&self) -> i32 {
        unsafe { sys::gy_icons_builtin() }
    }
}

impl<'g> Ui<'g> {
    /// a pixel icon in a 16-DIP box, in the text colour
    pub fn icon(&mut self, pix: Pix) {
        unsafe { sys::gy_icon(pix.0) }
    }
    /// a pixel icon, then the text (shown whole: no `##` part)
    pub fn label_icon<L: Label + ?Sized>(&mut self, pix: Pix, text: &L) {
        let p = self.gui.s.p(0, text);
        unsafe { sys::gy_label_icon(pix.0, p) }
    }
    /// a button with the icon, then the label's text before `##` (none: just the icon); `true` when clicked
    pub fn button_pix<L: Label + ?Sized>(&mut self, label: &L, pix: Pix) -> bool {
        let p = self.gui.s.p(0, label);
        unsafe { sys::gy_button_pix(p, pix.0) != 0 }
    }
    /// on a canvas: the icon with its top-left at x, y (DIPs), `mult` device pixels a bit (0: the scale's
    /// multiple), in colour `c`
    pub fn canvas_icon(&mut self, pix: Pix, x: f32, y: f32, mult: i32, c: Color) {
        unsafe { sys::gy_canvas_icon(pix.0, x, y, mult, c) }
    }
    /// an icon-font glyph alone (code point `cp`, mostly U+E000..U+F8FF from Segoe Fluent Icons or Segoe MDL2
    /// Assets), in a box the size of the current font. `false`: no installed font has it; nothing is drawn, the
    /// box keeps its size (draw a [`Pix`] instead)
    pub fn icon_glyph(&mut self, cp: u32) -> bool {
        unsafe { sys::gy_icon_glyph(cp) != 0 }
    }
    /// `true` when [`Ui::icon_glyph`] would draw `cp` (ask before a label uses it)
    pub fn icon_glyph_has(&self, cp: u32) -> bool {
        unsafe { sys::gy_icon_glyph_has(cp) != 0 }
    }
}
