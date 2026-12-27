// guicy build.rs: no crates (plans/r1.md 4). clang (or MinGW gcc) compiles guicy.h through guicy_impl.c for
// x86_64-w64-windows-gnu, llvm-ar (or ar) archives it, and rustc links it with gdi32 and user32.
// With GUICY_R1_TESTS=1 (test.cmd only) it also builds the test-only C (tests/abi_table.c, tests/c/twin.c) into
// libguicy_r1test.a, sets cfg(guicy_r1tests), adds -Werror, and writes the object's undefined symbols for the
// CRT test.
use std::env;
use std::path::{Path, PathBuf};
use std::process::{exit, Command};

fn stop(msg: &str) -> ! {
    println!("cargo:warning={msg}");
    eprintln!("{msg}");
    exit(1);
}

fn newest_clang(llvm: &Path) -> Option<PathBuf> {
    let mut best: Option<(Vec<u32>, PathBuf)> = None;
    for e in std::fs::read_dir(llvm).ok()?.flatten() {
        let name = e.file_name().to_string_lossy().into_owned();
        let exe = e.path().join("bin").join("clang.exe");
        if !exe.exists() {
            continue;
        }
        let v: Vec<u32> = name.split('.').map(|x| x.parse().unwrap_or(0)).collect();
        if best.as_ref().map_or(true, |(bv, _)| v > *bv) {
            best = Some((v, exe));
        }
    }
    best.map(|b| b.1)
}

fn on_path(exe: &str) -> Option<PathBuf> {
    env::var_os("PATH").and_then(|p| env::split_paths(&p).map(|d| d.join(exe)).find(|f| f.exists()))
}

fn run(c: &mut Command, what: &str) {
    match c.status() {
        Ok(s) if s.success() => {}
        Ok(_) => stop(&format!("guicy build.rs: {what} failed: {c:?}")),
        Err(e) => stop(&format!("guicy build.rs: {what} did not start ({e}): {c:?}")),
    }
}

fn main() {
    let os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    let tenv = env::var("CARGO_CFG_TARGET_ENV").unwrap_or_default();
    let arch = env::var("CARGO_CFG_TARGET_ARCH").unwrap_or_default();
    if os != "windows" || tenv != "gnu" || arch != "x86_64" {
        stop(&format!(
            "guicy build.rs: only x86_64-pc-windows-gnu is supported (this is {arch}-{os}-{tenv}); the MSVC target is a follow-up"
        ));
    }
    for v in ["GUICY_CC", "LLVM_HOME", "GUICY_SYSROOT", "SYSROOT", "GUICY_R1_TESTS"] {
        println!("cargo:rerun-if-env-changed={v}");
    }
    let man = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap());
    let out = PathBuf::from(env::var("OUT_DIR").unwrap());
    let header = man.join("../../guicy.h");
    for f in [header.clone(), man.join("guicy_impl.c"), man.join("build.rs"), man.join("tests/abi_table.c"), man.join("tests/c/twin.c")] {
        println!("cargo:rerun-if-changed={}", f.display());
    }
    println!("cargo::rustc-check-cfg=cfg(guicy_r1tests)");
    if !header.exists() {
        stop(&format!("guicy build.rs: no guicy.h at {} (the crate lives in bindings/rust of the GUICy repo)", header.display()));
    }
    let tests = env::var("GUICY_R1_TESTS").as_deref() == Ok("1");

    // 1. the compiler: GUICY_CC, LLVM_HOME's newest clang, a clang on PATH
    let cc = env::var_os("GUICY_CC")
        .map(PathBuf::from)
        .or_else(|| env::var_os("LLVM_HOME").and_then(|l| newest_clang(Path::new(&l))))
        .or_else(|| on_path("clang.exe"))
        .unwrap_or_else(|| stop("guicy build.rs: no C compiler. Run your LLVM env.cmd first, or set GUICY_CC to clang.exe"));
    let is_gcc = cc.file_name().map_or(false, |n| n.to_string_lossy().to_lowercase().contains("gcc"));
    let dir = cc.parent().map(Path::to_path_buf).unwrap_or_default();
    let ar = if is_gcc { dir.join("ar.exe") } else { dir.join("llvm-ar.exe") };
    let nm = if is_gcc { dir.join("nm.exe") } else { dir.join("llvm-nm.exe") };

    // 2. the flags: exactly build.cmd's library flags (always -O2, whatever the cargo profile)
    let mut flags: Vec<String> = Vec::new();
    if !is_gcc {
        // GUICY_SYSROOT first: a SYSROOT in the environment is also read by clippy-driver as the Rust sysroot
        let sysroot = env::var("GUICY_SYSROOT")
            .or_else(|_| env::var("SYSROOT"))
            .unwrap_or_else(|_| stop("guicy build.rs: clang needs GUICY_SYSROOT or SYSROOT (the MinGW headers). Run your LLVM env.cmd first, or set GUICY_SYSROOT"))
            .replace('\\', "/");
        flags.push("--target=x86_64-w64-windows-gnu".into());
        flags.push(format!("--sysroot={sysroot}"));
    }
    flags.extend(["-std=c11", "-O2", "-Wall", "-Wextra"].map(String::from));
    if !is_gcc {
        flags.extend(["-Wshadow", "-Wstrict-prototypes"].map(String::from));
    }
    if tests {
        flags.push("-Werror".into()); // our matrix only: a newer compiler's new warning never breaks a user's build
    }
    for (feat, def) in [("TILING_FULL", "GUICY_TILING_FULL"), ("GPU", "GUICY_GPU"), ("NO_OVERLAY", "GUICY_NO_OVERLAY"), ("NO_ASM", "GUICY_NO_ASM"), ("USE_CRT", "GUICY_USE_CRT"), ("PLOT", "GUICY_PLOT")] {
        if env::var_os(format!("CARGO_FEATURE_{feat}")).is_some() {
            flags.push(format!("-D{def}"));
        }
    }
    let version = Command::new(&cc).arg("--version").output().ok().map(|o| String::from_utf8_lossy(&o.stdout).lines().next().unwrap_or("").to_string()).unwrap_or_default();
    println!("cargo:rustc-env=GUICY_R1_CC={} ({}) {}", cc.display(), version, flags.join(" "));

    // 3. compile and archive
    let compile = |src: &Path, obj: &Path| {
        let mut c = Command::new(&cc);
        c.args(&flags).arg("-c").arg("-o").arg(obj).arg(src);
        run(&mut c, &format!("compiling {}", src.display()));
    };
    let archive = |lib: &Path, objs: &[PathBuf]| {
        let _ = std::fs::remove_file(lib);
        let mut c = Command::new(&ar);
        c.arg("rcs").arg(lib).args(objs);
        run(&mut c, "the archiver");
    };
    let obj = out.join("guicy_impl.o");
    compile(&man.join("guicy_impl.c"), &obj);
    archive(&out.join("libguicy.a"), &[obj.clone()]);
    println!("cargo:rustc-link-search=native={}", out.display());
    println!("cargo:rustc-link-lib=static=guicy");
    println!("cargo:rustc-link-lib=dylib=gdi32");
    println!("cargo:rustc-link-lib=dylib=user32");

    // 4. the test-only C, and the object's undefined symbols for the CRT test
    if tests {
        let a = out.join("abi_table.o");
        let t = out.join("twin.o");
        compile(&man.join("tests/abi_table.c"), &a);
        compile(&man.join("tests/c/twin.c"), &t);
        archive(&out.join("libguicy_r1test.a"), &[a, t]);
        println!("cargo:rustc-cfg=guicy_r1tests");
        let undef = out.join("guicy_impl.undef.txt");
        match Command::new(&nm).arg("-u").arg(&obj).output() {
            Ok(o) if o.status.success() => std::fs::write(&undef, &o.stdout).unwrap_or_else(|e| stop(&format!("guicy build.rs: {e}"))),
            _ => stop(&format!("guicy build.rs: {} -u failed", nm.display())),
        }
        println!("cargo:rustc-env=GUICY_R1_UNDEF={}", undef.display());
        println!("cargo:rustc-env=GUICY_R1_OBJ={}", obj.display());
    }
}
