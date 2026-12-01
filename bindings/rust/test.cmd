@echo off
rem bindings\rust\test.cmd - every R1 check in one run (plans/r1.md 9.4). Run it hidden, below normal:
rem     python -I tools\low.py bindings\rust\test.cmd
rem Steps: r1gen --selftest / --check / --doccheck; cargo test for default, tiling_full, no_overlay, tiling_full no_overlay,
rem gpu, gpu tiling_full, no_asm, use_crt (debug), the default set --release, the default set with MinGW gcc; the CRT
rem gate on every object built; Cargo.lock lists guicy only; the examples' --shot runs (hello's hash = r1_hello), the
rem release panic edge; the release hello's size. Prints one line per step and "R1: all passed" or the first FAIL.
rem Every path is on X: (nothing on C:): RUSTUP_HOME, CARGO_HOME, CARGO_TARGET_DIR, TMP, TEMP, TMPDIR.
setlocal enabledelayedexpansion
set "HERE=%~dp0"
for %%I in ("%HERE%..\..") do set "ROOT=%%~fI"
if not defined GUICY_LLVM_ENV set "GUICY_LLVM_ENV=X:\tools\llvm\env.cmd"
if not exist "%GUICY_LLVM_ENV%" (echo FAIL R1: no compiler env at %GUICY_LLVM_ENV% & exit /b 1)
call "%GUICY_LLVM_ENV%"
set "RUSTUP_HOME=X:\tools\rust\rustup"
set "CARGO_HOME=X:\tools\rust\cargo"
set "PATH=X:\tools\rust\cargo\bin;%PATH%"
set "CARGO_TARGET_DIR=%ROOT%\work\rust-target"
set "TMP=%ROOT%\work\tmp"
set "TEMP=%ROOT%\work\tmp"
set "TMPDIR=%ROOT%\work\tmp"
set "CARGO_NET_OFFLINE=true"
set "GUICY_R1_TESTS=1"
set "GUICY_ISA="
set "GUICY_RENDER="
set "GUICY_CC="
set "RUST_BACKTRACE="
set "LOGS=%ROOT%\work\r1\logs"
if not exist "%TMP%" mkdir "%TMP%"
if not exist "%LOGS%" mkdir "%LOGS%"
if not exist "%ROOT%\work\out\rust" mkdir "%ROOT%\work\out\rust"
cd /d "%HERE%"
for /f "delims=" %%V in ('rustc --version') do echo R1: %%V, RUSTUP_HOME %RUSTUP_HOME%, CARGO_HOME %CARGO_HOME%, CARGO_TARGET_DIR %CARGO_TARGET_DIR%

python -I "%ROOT%\tools\r1gen.py" --selftest || (echo FAIL R1 step r1gen --selftest & exit /b 1)
python -I "%ROOT%\tools\r1gen.py" --check || (echo FAIL R1 step r1gen --check & exit /b 1)
python -I "%ROOT%\tools\r1gen.py" --doccheck || (echo FAIL R1 step r1gen --doccheck & exit /b 1)

set N=0
for %%S in ("default=" "tiling_full=tiling_full" "no_overlay=no_overlay" "full_noovl=tiling_full no_overlay" "gpu=gpu" "gpu_full=gpu tiling_full" "no_asm=no_asm" "use_crt=use_crt") do (
  for /f "tokens=1,* delims==" %%A in (%%S) do (
    call :cargo_test "%%A" "%%B" "" || exit /b 1
  )
)
call :cargo_test "release" "" "--release" || exit /b 1
rem MinGW gcc: the scalar and SSE2 kernels only. gcc 16 spills AVX2 registers with an aligned vmovdqa to a Win64
rem stack that is aligned to 16 only, so gy__row_avx2 crashes in a gcc build (a GUICy finding, not the crate's)
set "GUICY_CC=%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe"
set "GUICY_ISA=sse2"
set "GUICY_R1_GCC=1"
set "SAVE_TARGET=%CARGO_TARGET_DIR%"
set "CARGO_TARGET_DIR=%ROOT%\work\rust-target-gcc"
call :cargo_test "gcc" "" "" || exit /b 1
set "GUICY_CC="
set "GUICY_ISA="
set "GUICY_R1_GCC="
set "CARGO_TARGET_DIR=%SAVE_TARGET%"

python -I "%ROOT%\tools\r1gen.py" --nm "%ROOT%\work\rust-target" "%ROOT%\work\rust-target-gcc" || (echo FAIL R1 step the CRT gate on the built objects & exit /b 1)
python -I "%ROOT%\tools\r1gen.py" --lock "%HERE%Cargo.lock" || (echo FAIL R1 step Cargo.lock & exit /b 1)

rem the examples, release profile (panic = unwind, lto, opt-level z, strip): built, then run hidden off screen
cargo build --release --examples > "%LOGS%\examples.txt" 2>&1
set RC=!errorlevel!
type "%LOGS%\examples.txt"
if not "!RC!"=="0" (echo FAIL R1 step cargo build --release --examples: exit !RC! & exit /b 1)
set "EX=%CARGO_TARGET_DIR%\release\examples"
"%EX%\hello.exe" --shot "%ROOT%\work\out\rust\hello.bmp" > "%LOGS%\hello.txt" 2>&1
set RC=!errorlevel!
type "%LOGS%\hello.txt"
if not "!RC!"=="0" (echo FAIL R1 step hello --shot: exit !RC! & exit /b 1)
set WANT=
for /f "tokens=2" %%H in ('findstr /b /c:"r1_hello " "%ROOT%\tests\golden\hashes.txt"') do set "WANT=%%H"
findstr /c:"r1_hello !WANT!," "%LOGS%\hello.txt" >nul || (echo FAIL R1 step hello --shot: the frame is not the r1_hello golden !WANT! & exit /b 1)
echo R1 step hello --shot: r1_hello !WANT! ok
"%EX%\orbit.exe" --shot "%ROOT%\work\out\rust\orbit.bmp" > "%LOGS%\orbit.txt" 2>&1
set RC=!errorlevel!
type "%LOGS%\orbit.txt"
if not "!RC!"=="0" (echo FAIL R1 step orbit --shot: exit !RC! & exit /b 1)
"%EX%\panic_edge.exe" > "%LOGS%\panic_edge.txt" 2>&1
set RC=!errorlevel!
type "%LOGS%\panic_edge.txt"
if not "!RC!"=="0" (echo FAIL R1 step panic_edge release: exit !RC! & exit /b 1)
for %%F in ("%EX%\hello.exe") do echo R1 size: release hello.exe %%~zF bytes (opt-level z, lto, strip, panic = unwind, codegen-units 1)

echo R1: all passed
exit /b 0

rem --- one cargo test run: %1 its name, %2 the features, %3 extra flags; fails on an exit code, a FAIL or a SKIP line
:cargo_test
set "NAME=%~1"
set "FEAT=%~2"
set "EXTRA=%~3"
if "%FEAT%"=="" (set "FARG=") else (set FARG=--features "%FEAT%")
cargo test %EXTRA% %FARG% -- --test-threads=1 --nocapture > "%LOGS%\test-%NAME%.txt" 2>&1
set RC=%errorlevel%
type "%LOGS%\test-%NAME%.txt"
if not "%RC%"=="0" (echo FAIL R1 step cargo test %NAME% [%FEAT%]: exit %RC% & exit /b 1)
findstr /r /c:"^SKIP" /c:" SKIP " "%LOGS%\test-%NAME%.txt" >nul && (echo FAIL R1 step cargo test %NAME%: a SKIP line ^(GUICY_R1_TESTS is set here^) & exit /b 1)
findstr /r /c:"^FAIL" /c:" FAIL" "%LOGS%\test-%NAME%.txt" >nul && (echo FAIL R1 step cargo test %NAME%: a FAIL line & exit /b 1)
set P=0
for /f "tokens=4" %%P in ('findstr /c:"test result: ok." "%LOGS%\test-%NAME%.txt"') do set /a P+=%%P
echo R1 step cargo test %NAME% [%FEAT%] %EXTRA%: !P! tests passed
exit /b 0
