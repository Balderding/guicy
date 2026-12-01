//! The 3ddowns pattern (plans/r1.md 10): a picture the app renders itself, updated every frame inside a drag
//! area. Left drag orbits, right drag pans, the wheel zooms; a worker thread's progress comes in through a
//! `Waker` (the context itself never leaves the UI thread).
//!     orbit                   a window
//!     orbit --shot out.bmp    off screen, a scripted left drag, right drag and wheel; the picture and its numbers
#![windows_subsystem = "windows"]
use std::sync::atomic::{AtomicU32, Ordering};
use std::sync::Arc;

const W: usize = 256;
const H: usize = 256;

struct View {
    yaw: f32,
    pitch: f32,
    pan: (f32, f32),
    zoom: f32,
}

/// a wire cube drawn into RGBA pixels (the app's own renderer; GUICy only shows the picture)
fn render(v: &View, px: &mut [u8]) {
    for p in px.chunks_exact_mut(4) {
        p.copy_from_slice(&[24, 26, 30, 255]);
    }
    let (sy, cy, sp, cp) = (v.yaw.sin(), v.yaw.cos(), v.pitch.sin(), v.pitch.cos());
    let proj = |x: f32, y: f32, z: f32| {
        let (x1, z1) = (x * cy - z * sy, x * sy + z * cy);
        let (y1, z2) = (y * cp - z1 * sp, y * sp + z1 * cp);
        let d = 3.0 / (z2 + 4.0) * v.zoom;
        (W as f32 / 2.0 + (x1 * d) * 90.0 + v.pan.0, H as f32 / 2.0 + (y1 * d) * 90.0 + v.pan.1)
    };
    let c: Vec<(f32, f32)> = (0..8).map(|i| proj(if i & 1 != 0 { 1.0 } else { -1.0 }, if i & 2 != 0 { 1.0 } else { -1.0 }, if i & 4 != 0 { 1.0 } else { -1.0 })).collect();
    for (a, b) in [(0, 1), (2, 3), (4, 5), (6, 7), (0, 2), (1, 3), (4, 6), (5, 7), (0, 4), (1, 5), (2, 6), (3, 7)] {
        let (x0, y0, x1, y1) = (c[a].0, c[a].1, c[b].0, c[b].1);
        let n = ((x1 - x0).abs().max((y1 - y0).abs()) as usize).max(1);
        for k in 0..=n {
            let t = k as f32 / n as f32;
            let (x, y) = ((x0 + (x1 - x0) * t) as isize, (y0 + (y1 - y0) * t) as isize);
            if x >= 0 && y >= 0 && (x as usize) < W && (y as usize) < H {
                let o = (y as usize * W + x as usize) * 4;
                px[o..o + 4].copy_from_slice(&[104, 196, 112, 255]);
            }
        }
    }
}

fn ui_frame(ui: &mut guicy::Ui, v: &mut View, img: &mut guicy::Image, px: &mut Vec<u8>, progress: &AtomicU32) {
    ui.text(&format!("yaw {:.2}  pitch {:.2}  pan {:.0},{:.0}  zoom {:.2}", v.yaw, v.pitch, v.pan.0, v.pan.1, v.zoom));
    let d = ui.drag_area("view", W as f32, H as f32);
    v.yaw += d.dx[0] * 0.01;
    v.pitch = (v.pitch + d.dy[0] * 0.01).clamp(-1.5, 1.5);
    v.pan.0 += d.dx[1];
    v.pan.1 += d.dy[1];
    v.zoom = (v.zoom * 1.1f32.powf(d.wheel)).clamp(0.2, 5.0);
    render(v, px);
    let _ = ui.image_update(img, px, guicy::Fmt::Rgba);
    let r = ui.last_rect();
    ui.canvas_image(img, r, false);
    ui.progress(progress.load(Ordering::Relaxed) as f32 / 100.0);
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
    let mut v = View { yaw: 0.5, pitch: 0.3, pan: (0.0, 0.0), zoom: 1.0 };
    let mut px = vec![0u8; W * H * 4];
    let progress = Arc::new(AtomicU32::new(0));
    if let Some(i) = args.iter().position(|a| a == "--shot") {
        let path = args.get(i + 1).cloned().unwrap_or_else(|| "orbit.bmp".into());
        let mut gui = guicy::Gui::offscreen(340, 320).expect("off screen");
        gui.scale_set(1.0);
        gui.input_time(1000);
        render(&v, &mut px);
        let mut img = gui.image(W as i32, H as i32, &px, guicy::Fmt::Rgba).expect("image");
        let waker = gui.waker();
        let p2 = progress.clone();
        let worker = std::thread::spawn(move || {
            for k in 0..=60 {
                p2.store(k, Ordering::Relaxed);
                waker.wake(); // off screen: does nothing, never crashes
            }
        });
        let mut step = |gui: &mut guicy::Gui, v: &mut View| {
            gui.draw(|ui| ui_frame(ui, v, &mut img, &mut px, &progress));
            gui.draw(|ui| ui_frame(ui, v, &mut img, &mut px, &progress));
        };
        step(&mut gui, &mut v);
        let (cx, cy) = (140, 160);
        for (b, dx, dy) in [(0, 60, 25), (1, -20, 15)] {
            gui.input_mouse(cx, cy);
            step(&mut gui, &mut v);
            gui.input_button(b, true);
            step(&mut gui, &mut v);
            for k in 1..=4 {
                gui.input_mouse(cx + dx * k / 4, cy + dy * k / 4);
                step(&mut gui, &mut v);
            }
            gui.input_button(b, false);
            step(&mut gui, &mut v);
        }
        gui.input_wheel(2.0);
        step(&mut gui, &mut v);
        worker.join().ok();
        step(&mut gui, &mut v);
        let h = fnv64(gui.pixels().unwrap_or(&[]), gui.width(), gui.height());
        let ok = gui.shot(&path);
        println!("orbit: yaw {:.2} pitch {:.2} pan {:.0},{:.0} zoom {:.3}; frame {h:016x}; {}", v.yaw, v.pitch, v.pan.0, v.pan.1, v.zoom, if ok { "written" } else { "NOT written" });
        let moved = (v.yaw - 1.1).abs() < 1e-3 && (v.pitch - 0.55).abs() < 1e-3 && v.pan == (-20.0, 15.0) && (v.zoom - 1.21).abs() < 1e-3;
        if !moved {
            println!("FAIL orbit: the scripted drags did not move the view as expected (yaw 1.10, pitch 0.55, pan -20,15, zoom 1.21)");
        }
        std::process::exit(if ok && moved { 0 } else { 1 });
    }
    let mut gui = match guicy::Gui::open(&guicy::Desc { title: "Orbit", w: 340, h: 320, ..Default::default() }) {
        Ok(g) => g,
        Err(_) => return,
    };
    render(&v, &mut px);
    let mut img = match gui.image(W as i32, H as i32, &px, guicy::Fmt::Rgba) {
        Ok(i) => i,
        Err(_) => return,
    };
    let waker = gui.waker();
    let p2 = progress.clone();
    std::thread::spawn(move || {
        for k in 0..=100 {
            std::thread::sleep(std::time::Duration::from_millis(50));
            p2.store(k, Ordering::Relaxed);
            waker.wake();
        }
    });
    while let Some(mut ui) = gui.frame() {
        ui_frame(&mut ui, &mut v, &mut img, &mut px, &progress);
    }
}
