//! The safe methods of the 0.9 wave: pixel icons, icon glyphs, images from files, clipboard pictures, dropped
//! files, the theme mode, accessibility, size overrides and the easing helper. Everything off screen; one `Gui`
//! at a time (one Mutex). The file dialogs block on the user, so only their types are checked here.
use guicy::{icon_glyph_str, pix, A11y, Error, Fmt, Gui, Pix, PixSrc, Size, ThemeMode, Ui};
use std::sync::Mutex;

static ONE: Mutex<()> = Mutex::new(());
fn lock() -> std::sync::MutexGuard<'static, ()> {
    ONE.lock().unwrap_or_else(|e| e.into_inner())
}
fn off(w: i32, h: i32) -> Gui {
    let mut g = Gui::offscreen(w, h).expect("off screen");
    g.scale_set(1.0);
    g.input_time(1000);
    g.input_mouse(-100, -100);
    g
}
fn fnv(gui: &Gui) -> u64 {
    let mut x: u64 = 1469598103934665603;
    for p in gui.pixels().unwrap() {
        for b in p.to_le_bytes() {
            x = (x ^ b as u64).wrapping_mul(1099511628211);
        }
    }
    x
}
fn shot<R>(g: &mut Gui, mut f: impl FnMut(&mut Ui) -> R) -> u64 {
    for _ in 0..2 {
        g.draw(|ui| f(ui));
    }
    fnv(g)
}

/// a w x h 32-bit BMP (BITMAPINFOHEADER, bottom-up), from RGBA rows top to bottom
fn bmp(w: u32, h: u32, rgba: &[u8]) -> Vec<u8> {
    let size = 54 + w * h * 4;
    let mut b = Vec::new();
    b.extend_from_slice(b"BM");
    for v in [size, 0, 54, 40] {
        b.extend_from_slice(&v.to_le_bytes());
    }
    b.extend_from_slice(&(w as i32).to_le_bytes());
    b.extend_from_slice(&(h as i32).to_le_bytes());
    b.extend_from_slice(&1u16.to_le_bytes());
    b.extend_from_slice(&32u16.to_le_bytes());
    for v in [0u32, w * h * 4, 2835, 2835, 0, 0] {
        b.extend_from_slice(&v.to_le_bytes());
    }
    for y in (0..h).rev() {
        for x in 0..w {
            let i = ((y * w + x) * 4) as usize;
            b.extend_from_slice(&[rgba[i + 2], rgba[i + 1], rgba[i], 255]);
        }
    }
    b
}

/// Windows' "animation effects" setting (SPI_GETCLIENTAREAANIMATION), which `anim` follows
fn animation_effects() -> bool {
    #[link(name = "user32")]
    extern "system" {
        fn SystemParametersInfoW(action: u32, param: u32, out: *mut core::ffi::c_void, flags: u32) -> i32;
    }
    let mut on: i32 = 1;
    let ok = unsafe { SystemParametersInfoW(0x1042, 0, &mut on as *mut i32 as *mut _, 0) };
    ok == 0 || on != 0
}

#[test]
fn pix_names() {
    assert_eq!(Pix::find("file_open"), Some(pix::FILE_OPEN));
    assert_eq!(Pix::find("GY_PIX_FILE_OPEN"), Some(pix::FILE_OPEN));
    assert_eq!(Pix::find("no such icon"), None);
    assert_eq!(Pix::find(&"A".repeat(100)), None);
    assert_eq!(pix::FILE_OPEN.name(), "FILE_OPEN");
    assert_eq!(Pix(7).name(), "");
    assert_eq!(format!("{:?} {:?}", pix::FILE_SAVE, Pix(7)), "Pix::FILE_SAVE Pix(7)");
    assert_eq!(pix::all().count(), guicy::sys::GY_PIX_COUNT as usize);
    assert!(pix::all().all(|p| Pix::find(p.name()) == Some(p)), "every icon's name finds it again");
    assert_eq!(icon_glyph_str(0xE721), "\u{E721}");
    assert_eq!(icon_glyph_str(0x41), "A");
    println!("Pix::find / name / Debug, pix::all ({}), icon_glyph_str", pix::all().count());
}

#[test]
fn icons() {
    let _l = lock();
    let mut g = off(160, 48);
    let builtin = g.icons_builtin();
    let blank = shot(&mut g, |ui| ui.icon(pix::FILE_OPEN));
    let rows = [0xFFFFu16; 16];
    assert!(g.icon_set(pix::FILE_OPEN, Some((&rows, PixSrc::Own))));
    assert!(!g.icon_set(Pix(7), Some((&rows, PixSrc::Own))), "7 is no icon id");
    assert_eq!(g.icon_get(pix::FILE_OPEN), (PixSrc::Own, rows));
    let full = shot(&mut g, |ui| ui.icon(pix::FILE_OPEN));
    assert_ne!(blank, full, "the set picture draws");
    // the .gyi text round trip
    let gyi = g.icons_save();
    assert!(gyi.contains("FILE_OPEN"), "{gyi}");
    assert!(g.icon_set(pix::FILE_OPEN, None));
    assert_ne!(g.icon_get(pix::FILE_OPEN).1, rows, "taken out");
    assert!(g.icons_load_mem(&gyi).unwrap() >= 1);
    assert_eq!(g.icon_get(pix::FILE_OPEN), (PixSrc::Own, rows), "loaded back");
    match g.icons_load_mem("this is no gyi file\n") {
        Err(Error::OpenFailed(e)) => assert!(!e.is_empty()),
        r => panic!("a bad .gyi: {r:?}"),
    }
    assert!(g.icons_load("X:/no/such/file.gyi").is_err());
    // the widgets
    let mut clicked = true;
    let a = shot(&mut g, |ui| {
        ui.label_icon(pix::FILE_OPEN, "Open");
        clicked = ui.button_pix("Open##b", pix::FILE_OPEN);
        ui.canvas_icon(pix::FILE_OPEN, 2.0, 30.0, 0, guicy::rgb(250, 250, 250));
    });
    assert!(!clicked);
    let b = shot(&mut g, |ui| ui.label_icon(pix::FILE_OPEN, "Open"));
    assert_ne!(a, b);
    // an icon glyph: drawn when a font has it, else nothing, never an error
    g.draw(|ui| {
        let has = ui.icon_glyph_has(0xE721);
        assert_eq!(ui.icon_glyph(0xE721), has);
        assert!(!ui.icon_glyph_has(0x41) || ui.icon_glyph(0x41));
    });
    println!("icon_set / icon_get / icons_save / icons_load_mem / icons_load, icon, label_icon, button_pix, canvas_icon, icon_glyph (built in: {builtin})");
}

#[test]
fn images_from_files_and_the_clipboard() {
    let _l = lock();
    let mut g = off(64, 64);
    let px: Vec<u8> = (0..3 * 2).flat_map(|i| [i as u8 * 40, 255 - i as u8 * 40, 7, 255]).collect();
    let img = g.image_load_mem(&bmp(3, 2, &px)).expect("a BMP decodes");
    assert_eq!((img.width(), img.height()), (3, 2));
    assert_eq!(img.pixels(Fmt::Rgba).unwrap(), px, "rows top to bottom, RGBA");
    let bgra = img.pixels(Fmt::Bgra).unwrap();
    assert_eq!(&bgra[..4], &[px[2], px[1], px[0], 255]);
    assert!(g.image_load_mem(b"not a picture").is_err());
    assert!(g.image_load("X:/no/such/picture.png").is_err());
    let path = std::env::temp_dir().join("guicy_wave09.bmp");
    std::fs::write(&path, bmp(3, 2, &px)).unwrap();
    let from_file = g.image_load(path.to_str().unwrap()).unwrap();
    assert_eq!(from_file.pixels(Fmt::Rgba).unwrap(), px);
    let _ = std::fs::remove_file(&path);
    g.draw(|ui| {
        assert!(ui.clipboard_image_get().unwrap().is_none(), "nothing copied yet");
        ui.clipboard_image_set(&img).unwrap();
        let back = ui.clipboard_image_get().unwrap().expect("the copied picture");
        assert_eq!(back.pixels(Fmt::Rgba).unwrap(), px, "the clipboard keeps the pixels");
        ui.clipboard_set("text");
        assert!(ui.clipboard_image_get().unwrap().is_none(), "a copied text replaces a copied picture");
        assert!(ui.dropped_files().is_empty());
        if std::hint::black_box(false) {
            // compiled, never run: a dialog waits for the user
            let _: Result<Option<String>, Error> = ui.file_open(Some("Text|*.txt"), "");
            let _: Result<Option<String>, Error> = ui.file_save(None, "name.txt");
            let _: Result<Option<String>, Error> = ui.file_folder("");
        }
    });
    println!("image_load / image_load_mem / Image::pixels, clipboard_image_set / get, dropped_files");
}

#[test]
fn look() {
    let _l = lock();
    let mut g = off(200, 80);
    assert!(g.theme_mode(ThemeMode::Light));
    assert!(g.theme_light());
    let light = shot(&mut g, |ui| ui.button("OK"));
    assert!(!g.theme_mode(ThemeMode::Dark));
    assert!(!g.theme_light());
    let dark = shot(&mut g, |ui| ui.button("OK"));
    assert_ne!(light, dark);
    g.a11y(A11y::NONE);
    assert_eq!(g.text_size(), 100, "text size off: 100 %");
    g.a11y(A11y::TEXT_SIZE | A11y::CARET_LOOK);
    assert!((100..=225).contains(&g.text_size()));
    assert!(A11y::ALL.contains(A11y::SYSTEM_CARET));
    g.a11y(A11y::default());
    let plain = shot(&mut g, |ui| ui.button("OK"));
    let tall = shot(&mut g, |ui| ui.size(Size::RowH, 3.0, |ui| ui.button("OK")));
    assert_ne!(plain, tall, "a pushed row height");
    assert_eq!(plain, shot(&mut g, |ui| ui.button("OK")), "popped again");
    // the easing helper, on GUICy's own clock
    let mut v = 0.0;
    g.draw(|ui| v = ui.anim("a", 0.0, 200));
    assert_eq!(v, 0.0, "the first call gives the target");
    g.draw(|ui| v = ui.anim("a", 100.0, 200));
    g.input_time(1100);
    g.draw(|ui| v = ui.anim("a", 100.0, 200));
    if animation_effects() {
        assert!(v > 0.0 && v < 100.0, "half way: {v}");
    } else {
        assert_eq!(v, 100.0, "Windows' animation effects are off: the value jumps");
    }
    g.input_time(2000);
    g.draw(|ui| v = ui.anim("a", 100.0, 200));
    assert_eq!(v, 100.0, "there");
    println!("theme_mode / theme_light, a11y / text_size, size, anim");
}
