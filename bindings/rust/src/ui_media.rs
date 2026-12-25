//! Files and pictures from outside: images decoded by Windows Imaging Component, pictures on the clipboard,
//! Windows' Open / Save / folder dialogs and files dropped from Explorer.
use crate::{last_error, sys, Error, Fmt, Gui, Image, Ui};
use core::ffi::{c_char, c_int, c_void};

/// the longest path a dialog can give (32767 UTF-16 units, 3 UTF-8 bytes each at most) and the NUL
const PATH_CAP: usize = 32767 * 3 + 1;

/// what a file dialog gave
fn dialog(start: &str, f: impl FnOnce(*mut c_char, c_int) -> c_int) -> Result<Option<String>, Error> {
    let mut b = vec![0u8; PATH_CAP];
    let s = &start.as_bytes()[..start.find('\0').unwrap_or(start.len())];
    let n = s.len().min(PATH_CAP - 1);
    b[..n].copy_from_slice(&s[..n]);
    match f(b.as_mut_ptr() as *mut c_char, PATH_CAP as c_int) {
        1 => {
            let n = b.iter().position(|&c| c == 0).unwrap_or(b.len());
            b.truncate(n);
            Ok(Some(String::from_utf8_lossy(&b).into_owned()))
        }
        0 => Ok(None),
        _ => Err(Error::OpenFailed(last_error())),
    }
}

impl Gui {
    /// decode a picture file (PNG, JPEG, BMP, GIF, ICO, TIFF and whatever else Windows Imaging Component reads;
    /// UTF-8 path) into an image
    pub fn image_load(&mut self, path: &str) -> Result<Image, Error> {
        let p = self.s.p(0, path);
        Image::from_id(self.gen, unsafe { sys::gy_image_load(p) })
    }
    /// [`Gui::image_load`] from the file's bytes in memory
    pub fn image_load_mem(&mut self, bytes: &[u8]) -> Result<Image, Error> {
        let n = c_int::try_from(bytes.len()).map_err(|_| Error::BadSize)?;
        Image::from_id(self.gen, unsafe { sys::gy_image_load_mem(bytes.as_ptr() as *const c_void, n) })
    }
}

impl Image {
    /// the image's pixels, w x h x 4 bytes, rows top to bottom: `Fmt::Rgba` / `Fmt::Bgra` straight alpha
    /// (rounded so `update` gives the same image back), `Fmt::BgraPremul` as GUICy keeps them
    pub fn pixels(&self, fmt: Fmt) -> Result<Vec<u8>, Error> {
        if !crate::image_live(self.gen) {
            return Err(Error::BadSize);
        }
        let mut v = vec![0u8; self.width() as usize * self.height() as usize * 4];
        if unsafe { sys::gy_image_pixels(self.id(), v.as_mut_ptr() as *mut c_void, fmt.raw()) } == 0 {
            return Err(Error::OpenFailed(last_error()));
        }
        Ok(v)
    }
}

impl<'g> Ui<'g> {
    /// [`Gui::image_load`], mid-frame
    pub fn image_load(&mut self, path: &str) -> Result<Image, Error> {
        self.gui.image_load(path)
    }
    /// [`Gui::image_load_mem`], mid-frame
    pub fn image_load_mem(&mut self, bytes: &[u8]) -> Result<Image, Error> {
        self.gui.image_load_mem(bytes)
    }
    /// copy the image, with its alpha, to the clipboard (off screen: GUICy's own clipboard)
    pub fn clipboard_image_set(&mut self, img: &Image) -> Result<(), Error> {
        if !self.live(img) {
            return Err(Error::BadSize);
        }
        if unsafe { sys::gy_clipboard_image_set(img.id()) } == 0 {
            return Err(Error::OpenFailed(last_error()));
        }
        Ok(())
    }
    /// paste: the clipboard's picture as a new image. `Ok(None)`: it holds none; an error: it holds one GUICy
    /// can't read (RLE, a JPEG or PNG inside the DIB, over 16384 a side)
    pub fn clipboard_image_get(&mut self) -> Result<Option<Image>, Error> {
        let e0 = last_error();
        let id = unsafe { sys::gy_clipboard_image_get() };
        if id > 0 {
            return Image::from_id(self.gui.gen, id).map(Some);
        }
        let e = last_error();
        if e.is_empty() || e == e0 {
            Ok(None)
        } else {
            Err(Error::OpenFailed(e))
        }
    }
    /// the files dropped on the window in this frame (UTF-8 paths; empty in every other frame). The first call
    /// turns dropping on for the window; the mouse position is the drop point in that frame
    pub fn dropped_files(&mut self) -> Vec<String> {
        let n = unsafe { sys::gy_dropped_files() };
        (0..n).map(|i| crate::text::from_c(unsafe { sys::gy_dropped_file(i) })).collect()
    }
    /// Windows' Open dialog; it blocks until it closes. `filter` pairs names and patterns,
    /// `"Pictures|*.png;*.jpg|All files|*.*"` (`None`: every file); `start` the name it offers (`""`: none).
    /// `Ok(Some(path))` picked, `Ok(None)` cancelled, an error with `gy_last_error`'s line
    pub fn file_open(&mut self, filter: Option<&str>, start: &str) -> Result<Option<String>, Error> {
        let f = self.gui.s.opt(0, filter);
        dialog(start, |b, cap| unsafe { sys::gy_file_open(f, b, cap) })
    }
    /// Windows' Save dialog, as [`Ui::file_open`]; it adds the first pattern's extension to a name typed without
    /// one, and asks before it replaces a file
    pub fn file_save(&mut self, filter: Option<&str>, start: &str) -> Result<Option<String>, Error> {
        let f = self.gui.s.opt(0, filter);
        dialog(start, |b, cap| unsafe { sys::gy_file_save(f, b, cap) })
    }
    /// Windows' folder dialog, as [`Ui::file_open`]
    pub fn file_folder(&mut self, start: &str) -> Result<Option<String>, Error> {
        dialog(start, |b, cap| unsafe { sys::gy_file_folder(b, cap) })
    }
}
