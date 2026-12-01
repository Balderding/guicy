//! examples/hello.c in Rust through the safe layer.
//!     hello                   a window (double-click it: no console)
//!     hello --shot out.bmp    three frames off screen at 320 x 120 into out.bmp, and the frame's hash (no window)
#![windows_subsystem = "windows"]

fn scene(ui: &mut guicy::Ui, clicks: &mut i32) {
    ui.text(&format!("Clicked {clicks} times"));
    if ui.button("Click me") {
        *clicks += 1;
    }
}

fn fnv64(px: &[u32], w: i32, h: i32) -> u64 {
    let mut x: u64 = 1469598103934665603;
    for v in [w as u64, h as u64] {
        x = (x ^ v).wrapping_mul(1099511628211);
    }
    for p in px {
        for b in p.to_le_bytes() {
            x = (x ^ b as u64).wrapping_mul(1099511628211);
        }
    }
    x
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let mut clicks = 0;
    if let Some(i) = args.iter().position(|a| a == "--shot") {
        let path = args.get(i + 1).cloned().unwrap_or_else(|| "hello.bmp".into());
        let mut gui = guicy::Gui::offscreen(320, 120).expect("off screen");
        gui.scale_set(1.0);
        gui.input_mouse(-100, -100);
        gui.input_time(1000);
        for _ in 0..3 {
            gui.draw(|ui| scene(ui, &mut clicks));
        }
        let h = fnv64(gui.pixels().unwrap_or(&[]), gui.width(), gui.height());
        let ok = gui.shot(&path);
        println!("hello: r1_hello {h:016x}, {} ({})", if ok { "written" } else { "NOT written" }, path);
        std::process::exit(if ok { 0 } else { 1 });
    }
    let mut gui = match guicy::Gui::open(&guicy::Desc { title: "Hello", w: 320, h: 120, ..Default::default() }) {
        Ok(g) => g,
        Err(_) => return,
    };
    while let Some(mut ui) = gui.frame() {
        scene(&mut ui, &mut clicks);
    }
}
