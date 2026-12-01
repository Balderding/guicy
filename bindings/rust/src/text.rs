//! Strings across the boundary (plans/r1.md 7.4): labels copied with a NUL into a scratch owned by the `Gui`,
//! text never used as a C format, the `char *buf, int cap` buffers only through an owned [`TextBuf`].
use core::ffi::{c_char, CStr};
use std::ffi::CString;

/// Anything that can be a label: `&str` and `String` are copied (cut at an inner NUL) into a scratch buffer
/// the `Gui` reuses, so no allocation per widget after the first frames; `&CStr` and `CString` go as they are.
pub trait Label {
    #[doc(hidden)]
    fn put(&self, buf: &mut Vec<u8>) -> *const c_char;
}
impl Label for str {
    fn put(&self, buf: &mut Vec<u8>) -> *const c_char {
        fill(buf, self);
        buf.as_ptr() as *const c_char
    }
}
impl Label for String {
    fn put(&self, buf: &mut Vec<u8>) -> *const c_char {
        self.as_str().put(buf)
    }
}
impl Label for CStr {
    fn put(&self, _: &mut Vec<u8>) -> *const c_char {
        self.as_ptr()
    }
}
impl Label for CString {
    fn put(&self, _: &mut Vec<u8>) -> *const c_char {
        self.as_c_str().as_ptr()
    }
}
impl<T: Label + ?Sized> Label for &T {
    fn put(&self, buf: &mut Vec<u8>) -> *const c_char {
        (**self).put(buf)
    }
}

/// `s` with a trailing NUL into `buf`, cut at an inner NUL (silently: a C string ends there anyway)
pub(crate) fn fill(buf: &mut Vec<u8>, s: &str) {
    let b = s.as_bytes();
    let n = b.iter().position(|&c| c == 0).unwrap_or(b.len());
    buf.clear();
    buf.extend_from_slice(&b[..n]);
    buf.push(0);
}

/// items as C's `"a\0b\0c\0"` list (an empty item would end the list there, as in C)
pub(crate) fn fill_list(buf: &mut Vec<u8>, items: &[&str]) {
    buf.clear();
    for it in items {
        let b = it.as_bytes();
        let n = b.iter().position(|&c| c == 0).unwrap_or(b.len());
        buf.extend_from_slice(&b[..n]);
        buf.push(0);
    }
    buf.push(0);
}

/// the per-`Gui` label scratch: four slots, one per string argument of a call
pub(crate) struct Scratch {
    s: [Vec<u8>; 4],
}
impl Scratch {
    pub(crate) fn new() -> Self {
        Scratch { s: [Vec::with_capacity(256), Vec::with_capacity(64), Vec::with_capacity(64), Vec::with_capacity(64)] }
    }
    /// slot i for one label; the pointer lives until slot i is used again
    pub(crate) fn p<L: Label + ?Sized>(&mut self, i: usize, l: &L) -> *const c_char {
        l.put(&mut self.s[i])
    }
    pub(crate) fn opt<L: Label + ?Sized>(&mut self, i: usize, l: Option<&L>) -> *const c_char {
        match l {
            Some(l) => self.p(i, l),
            None => core::ptr::null(),
        }
    }
    pub(crate) fn list(&mut self, i: usize, items: &[&str]) -> *const c_char {
        fill_list(&mut self.s[i], items);
        self.s[i].as_ptr() as *const c_char
    }
    /// a value format for gy_slider_ex / knob / spin / field_float, checked here as GUICy checks it: literal
    /// text, `%%`, and exactly one of `%f`, `%.Nf`, `%d`, `%i`. Anything else gives NULL (GUICy's default)
    pub(crate) fn value_fmt(&mut self, i: usize, f: Option<&str>) -> *const c_char {
        match f {
            Some(f) if value_fmt_ok(f) => self.p(i, f),
            _ => core::ptr::null(),
        }
    }
}

pub(crate) fn value_fmt_ok(f: &str) -> bool {
    let b = f.as_bytes();
    let (mut i, mut convs) = (0, 0);
    while i < b.len() {
        if b[i] == 0 {
            return false;
        }
        if b[i] != b'%' {
            i += 1;
            continue;
        }
        if i + 1 < b.len() && b[i + 1] == b'%' {
            i += 2;
            continue;
        }
        let mut j = i + 1;
        if j < b.len() && b[j] == b'.' {
            j += 1;
            let d0 = j;
            while j < b.len() && b[j].is_ascii_digit() {
                j += 1;
            }
            if j == d0 || j - d0 > 1 || j >= b.len() || b[j] != b'f' {
                return false;
            }
        } else if j >= b.len() || !matches!(b[j], b'f' | b'd' | b'i') {
            return false;
        }
        convs += 1;
        i = j + 1;
    }
    convs == 1
}

/// a C string GUICy owns (NULL: "")
pub(crate) fn from_c(p: *const c_char) -> String {
    if p.is_null() {
        String::new()
    } else {
        unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned()
    }
}

/// an owned in/out text buffer for `gy_edit`, `gy_field` and friends: `cap` bytes that always hold a NUL, and the
/// `cap` passed to GUICy is exactly its length, so GUICy can never read or write past it (plans/r1.md 20 P1-6)
#[derive(Clone, Debug)]
pub struct TextBuf {
    buf: Vec<u8>,
}
impl TextBuf {
    /// an empty buffer of `cap` bytes, the NUL included (at least 1)
    pub fn new(cap: usize) -> TextBuf {
        TextBuf { buf: vec![0; cap.clamp(1, i32::MAX as usize)] }
    }
    /// `s` in a buffer of `cap` bytes (cut to fit at a character boundary)
    pub fn from_str(s: &str, cap: usize) -> TextBuf {
        let mut t = TextBuf::new(cap);
        t.set(s);
        t
    }
    /// the text up to the NUL; invalid UTF-8 (never written by GUICy) gives its valid start
    pub fn as_str(&self) -> &str {
        let n = self.buf.iter().position(|&c| c == 0).unwrap_or(self.buf.len());
        match core::str::from_utf8(&self.buf[..n]) {
            Ok(s) => s,
            Err(e) => core::str::from_utf8(&self.buf[..e.valid_up_to()]).unwrap_or(""),
        }
    }
    /// copy `s` in, cut at an inner NUL and then at the last whole character that leaves room for the NUL
    pub fn set(&mut self, s: &str) {
        let s = &s[..s.find('\0').unwrap_or(s.len())];
        let mut n = s.len().min(self.buf.len() - 1);
        while !s.is_char_boundary(n) {
            n -= 1;
        }
        self.buf[..n].copy_from_slice(&s.as_bytes()[..n]);
        for b in &mut self.buf[n..] {
            *b = 0;
        }
    }
    /// bytes, the NUL included
    pub fn cap(&self) -> usize {
        self.buf.len()
    }
    pub(crate) fn raw(&mut self) -> (*mut c_char, core::ffi::c_int) {
        let last = self.buf.len() - 1;
        self.buf[last] = 0; // the NUL GUICy relies on, whatever was written in between
        (self.buf.as_mut_ptr() as *mut c_char, self.buf.len() as core::ffi::c_int)
    }
}
impl core::fmt::Display for TextBuf {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        f.write_str(self.as_str())
    }
}

/// call a `char *buf, int cap` writer with a buffer of `cap`, growing it (up to `max`) while the call returns 0
pub(crate) fn read_line(mut cap: usize, max: usize, mut f: impl FnMut(*mut c_char, core::ffi::c_int) -> core::ffi::c_int) -> Option<String> {
    loop {
        let mut b = vec![0u8; cap];
        let r = f(b.as_mut_ptr() as *mut c_char, cap as core::ffi::c_int);
        if r != 0 {
            let n = b.iter().position(|&c| c == 0).unwrap_or(b.len());
            b.truncate(n);
            return Some(String::from_utf8_lossy(&b).into_owned());
        }
        if cap >= max {
            return None;
        }
        cap = (cap * 2).min(max);
    }
}
