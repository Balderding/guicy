//! A picture viewer: the 0.9 wave through the safe layer. Open a picture with the dialog, drop one from Explorer
//! or paste one; copy it back; switch the theme; the zoom eases with `Ui::anim`.
//!     viewer                  a window (double-click it: no console)
//!     viewer --shot out.bmp   the window off screen at 360 x 240 with a made picture, into out.bmp (no window)
#![windows_subsystem = "windows"]
use guicy::{pix, Fmt, Image, Size, ThemeMode, Ui};

struct App {
    img: Option<Image>,
    name: String,
    note: String,
    light: bool,
    zoom: f32,
}

fn show(app: &mut App, img: Result<Image, guicy::Error>, name: &str) {
    match img {
        Ok(i) => {
            app.img = Some(i);
            app.name = name.to_string();
            app.note.clear();
        }
        Err(e) => app.note = e.to_string(),
    }
}

fn scene(app: &mut App, ui: &mut Ui) {
    for path in ui.dropped_files() {
        let img = ui.image_load(&path);
        show(app, img, &path);
    }
    ui.size(Size::Gap, 0.25, |ui| {
        if ui.button_pix("Open...", pix::FILE_OPEN) {
            match ui.file_open(Some("Pictures|*.png;*.jpg;*.jpeg;*.bmp;*.gif|All files|*.*"), "") {
                Ok(Some(path)) => {
                    let img = ui.image_load(&path);
                    show(app, img, &path);
                }
                Ok(None) => {}
                Err(e) => app.note = e.to_string(),
            }
        }
        if ui.button_pix("Paste", pix::FILE_ADD) {
            match ui.clipboard_image_get() {
                Ok(Some(img)) => show(app, Ok(img), "the clipboard"),
                Ok(None) => app.note = "The clipboard holds no picture.".into(),
                Err(e) => app.note = e.to_string(),
            }
        }
        if let Some(img) = &app.img {
            if ui.button_pix("Copy", pix::FILE_SAVE) {
                if let Err(e) = ui.clipboard_image_set(img) {
                    app.note = e.to_string();
                }
            }
        }
        if ui.check("Light theme", &mut app.light) {
            app.note = format!("Theme: {}", if app.light { "light" } else { "dark" });
        }
    });
    match &app.img {
        Some(img) => {
            ui.label_icon(pix::FILE_OPEN, &format!("{} ({} x {})", app.name, img.width(), img.height()));
            if ui.button("Zoom") {
                app.zoom = if app.zoom < 2.0 { app.zoom * 2.0 } else { 0.5 };
            }
            // the zoom eases to its new value over 250 ms (GUICy asks for frames only while it moves)
            let k = ui.anim("zoom", app.zoom, 250);
            ui.image(img, Some(((img.width() as f32 * k) as i32, (img.height() as f32 * k) as i32)));
        }
        None => ui.text("Open, drop or paste a picture."),
    }
    if !app.note.is_empty() {
        ui.text(&app.note);
    }
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let mut app = App { img: None, name: String::new(), note: String::new(), light: false, zoom: 1.0 };
    if let Some(i) = args.iter().position(|a| a == "--shot") {
        let path = args.get(i + 1).cloned().unwrap_or_else(|| "viewer.bmp".into());
        let mut gui = guicy::Gui::offscreen(360, 240).expect("off screen");
        gui.scale_set(1.0);
        gui.input_mouse(-100, -100);
        gui.input_time(1000);
        let px: Vec<u8> = (0..64 * 32).flat_map(|i| [(i % 64 * 4) as u8, (i / 64 * 8) as u8, 160, 255]).collect();
        app.img = Some(gui.image(64, 32, &px, Fmt::Rgba).expect("an image"));
        app.name = "made".into();
        let back = app.img.as_ref().unwrap().pixels(Fmt::Rgba).expect("its pixels");
        for _ in 0..3 {
            gui.theme_mode(if app.light { ThemeMode::Light } else { ThemeMode::Dark });
            gui.draw(|ui| scene(&mut app, ui));
        }
        let ok = back == px && gui.shot(&path);
        println!("viewer: {} ({})", if ok { "written" } else { "NOT written" }, path);
        std::process::exit(if ok { 0 } else { 1 });
    }
    let mut gui = match guicy::Gui::open(&guicy::Desc { title: "Viewer", w: 360, h: 240, ..Default::default() }) {
        Ok(g) => g,
        Err(_) => return,
    };
    gui.theme_mode(ThemeMode::System);
    app.light = gui.theme_light();
    let mut was = app.light;
    loop {
        let Some(mut ui) = gui.frame() else { break };
        scene(&mut app, &mut ui);
        drop(ui);
        if app.light != was {
            was = app.light;
            gui.theme_mode(if app.light { ThemeMode::Light } else { ThemeMode::Dark });
        }
    }
}
