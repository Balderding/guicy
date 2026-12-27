@echo off
rem build.cmd - builds GUICy's test programs into build\ with clang (MinGW target).
rem   build.cmd          gytest.exe, gytest_full.exe and probe_dwrite.exe, plus build\guicy.o and guicy_full.o (the library alone)
rem                      (and the rest below: demo, benches, the GPU objects, gytest_rgi.exe with raygui's icons, gyicons.exe)
rem   build.cmd crt      the same with GUICY_USE_CRT (GUICy uses the C library's memset/memcpy)
rem   build.cmd examples examples\hello.c, fifteen.c and docks.c from a bare folder, with clang and with MinGW gcc
rem   build.cmd native   G1's contraction-pin proofs (plans/g1.md 2.1, 4.3): -march=native builds with clang and gcc,
rem                      the FMA scan, the closure of the set S, the gcc pin's disassembly diff; then run the
rem                      gytest_native*.exe it lists (tools\fmascan.py does the object checks here)
rem   build.cmd nooverlay the GUICY_NO_OVERLAY builds (w5core 0): guicy_noovl.o, guicy_full_noovl.o (clang and gcc),
rem                      gytest_noovl.exe and gytest_full_noovl.exe
rem   build.cmd gcc      the gccavx gate: tools\avxscan.py compiles guicy.h with MinGW gcc at -O1/-O2/-O3/-Os for the
rem                      default, FULL and GPU builds and fails on any aligned ymm move against the stack (a crash on
rem                      Win64); then gytest_gcc.exe, a plain gcc -O2 test host (no -march, no assembler workaround) that
rem                      runs the AVX2 kernels for real: run it like gytest.exe
rem   build.cmd t3cmp REV the default build (and NO_OVERLAY, GPU) is byte-equal to commit REV's (T3: t3.md 4.4, against
rem                      S0's commit): clang (no object timestamp) and MinGW gcc, each from a copy of each header
rem   build.cmd gylayout the layout designer build\gylayout.exe, then its gate (tools\gylayout_check.py): for every
rem                      sample layout the generated C builds at these flags and its picture equals the designer's
rem                      canvas, the reader refuses bad files, and the designer's own page is drawn off screen
rem   build.cmd gystyler the style editor build\gystyler.exe, then its --selftest (each ready style round-trips byte for
rem                      byte, undo all the way, set / unset, no contrast miss in light, high contrast, amber, paper,
rem                      light variants, contrast fixes, dropped files, the gallery) and its main page drawn off
rem                      screen, dark and with a light variant
rem   build.cmd plot     (1.0 p5) the charts: GUICY_PLOT objects (clang, MinGW gcc, with FULL and GPU), gytest_plot.exe
rem                      (every test plus the p5_* charts, against the same goldens) and examples\charts.c alone
rem                      (clang, gcc, C99, GPU)
rem   build.cmd nocrt    the no-CRT gate: tools\crtscan.py compiles guicy.h with clang and MinGW gcc at -O1/-O2/-O3/-Os
rem                      for every switch set (default, FULL, NO_OVERLAY, both, GPU, GPU + FULL), each plain, GUICY_NO_CRT
rem                      and GUICY_USE_CRT, and fails on any undefined symbol that is not a Win32 import, memcpy / memset /
rem                      memmove (guicy.h's GUICY_NO_CRT note) or the stack probe (an optimiser's strlen, memcmp, ...)
rem The compiler comes from ..\tools\llvm\env.cmd beside this repo, or set GUICY_LLVM_ENV to another env.cmd.
setlocal
if not defined GUICY_LLVM_ENV set "GUICY_LLVM_ENV=%~dp0..\tools\llvm\env.cmd"
if not exist "%GUICY_LLVM_ENV%" (echo build.cmd: no compiler env at %GUICY_LLVM_ENV% & exit /b 1)
call "%GUICY_LLVM_ENV%"
cd /d "%~dp0"
if not exist build mkdir build
set "TMP=%~dp0work\tmp" & set "TEMP=%~dp0work\tmp"
if not exist work\tmp mkdir work\tmp
set W=-std=c11 -O2 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes -DGUICY_FORMAT_CHECK
set D=
if /i "%1"=="crt" set D=-DGUICY_USE_CRT
if /i "%1"=="examples" goto examples
if /i "%1"=="native" goto native
if /i "%1"=="nooverlay" goto nooverlay
if /i "%1"=="gcc" goto gcc
if /i "%1"=="nocrt" goto nocrt
if /i "%1"=="t3cmp" goto t3cmp
if /i "%1"=="gylayout" goto gylayout
if /i "%1"=="gystyler" goto gystyler
if /i "%1"=="plot" goto plot
rem the library alone, so its imports and size can be read
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -c -o build\guicy.o guicy.h || exit /b 1
rem L2 (1.0): the library with GUICY_DEBUG (the inspector and the duplicate-id check) must build too
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_DEBUG -c -o build\guicy_debug.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -static -o build\gytest.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
rem the GUICY_TILING_FULL build (plans/full.md 4): user locks, layout undo, the title menu
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_TILING_FULL -c -o build\guicy_full.o guicy.h || exit /b 1
rem 1.0: the library and the header without the old names (GUICY_NO_COMPAT): nothing inside uses them
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_COMPAT -DGUICY_TILING_FULL -c -o build\guicy_nocompat.o guicy.h || exit /b 1
rem 1.0: the smallest build, without styles and without the overlay
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_STYLES -DGUICY_NO_OVERLAY -c -o build\guicy_nostyles_noovl.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -DGUICY_TILING_FULL -static -o build\gytest_full.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\probe_dwrite.exe tests\probe_dwrite.c || exit /b 1
rem pixel icons: raygui's notice stands above its icon data (the gate); a library and a test host with that data built
rem in (GUICY_RAYGUI_ICONS); the default library holds none of it; gyicons (the icon editor, built with the data) and
rem its hidden smoke test, the main page drawn off screen (no window) into a PNG
python -I tools\rayicons.py gate || exit /b 1
rem the cheat sheet's gate: every public gy_ function is on docs\cheatsheet.html with a note, and the page is up to date
python -I tools\cheatsheet.py --check || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_RAYGUI_ICONS -c -o build\guicy_rgi.o guicy.h || exit /b 1
python -I tools\rayicons.py nm build\guicy.o build\guicy_rgi.o || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -DGUICY_RAYGUI_ICONS -static -o build\gytest_rgi.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\gyicons.exe tools\gyicons.c -lgdi32 -luser32 -lshell32 || exit /b 1
build\gyicons.exe --shot work\tmp\gyicons_smoke.png 1000 760 || exit /b 1
rem the same under a name that is not ASCII: it must land under that very name (argv as UTF-8, _wfopen)
python -I -c "import os, subprocess, sys; p = os.path.join('work', 'tmp', 'gyicons_t\u00ebst_\u0436.png'); os.path.exists(p) and os.remove(p); r = subprocess.run([os.path.join('build', 'gyicons.exe'), '--shot', p, '300', '300']).returncode; ok = r == 0 and os.path.exists(p); print(('PASS' if ok else 'FAIL') + ' gyicons --shot wrote a picture whose name is not ASCII under that name'); sys.exit(0 if ok else 1)" || exit /b 1
rem its C export without a window (the whole set: it once overflowed its buffer); the table must compile
build\gyicons.exe --export work\tmp\gyicons_export.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -Wno-unused -fsyntax-only -x c -include guicy.h work\tmp\gyicons_export.h || exit /b 1
rem its self test off screen (the tools, undo, a picture made into an icon by memory, file and GUICy's own
rem off-screen clipboard, the glyph browser, the export and the sheet; no window, no system clipboard)
build\gyicons.exe --selftest > work\tmp\gyicons_selftest.txt || (type work\tmp\gyicons_selftest.txt & exit /b 1)
findstr /b /c:"PASS gyicons self test" work\tmp\gyicons_selftest.txt || exit /b 1
build\gyicons.exe --sheet work\tmp\gyicons_sheet.png || exit /b 1
rem (1.0) the 16 / 20 / 24 px tables compile, and --used reads this repo's sources
build\gyicons.exe --export-sizes work\tmp\gyicons_sizes.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -Wno-unused -fsyntax-only -x c work\tmp\gyicons_sizes.h || exit /b 1
build\gyicons.exe --used tools > work\tmp\gyicons_used.txt || exit /b 1
rem the style editor (README "gystyler") and its hidden smoke test, the main page drawn off screen into a PNG
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\gystyler.exe tools\gystyler\gystyler.c -lgdi32 -luser32 -lshell32 || exit /b 1
build\gystyler.exe --shot work\tmp\gystyler_smoke.png 1200 800 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\benchscene.exe examples\benchscene.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -I. -static -mwindows -o build\demo.exe examples\demo.c -lgdi32 -luser32 || exit /b 1
rem the demo with GUICY_TILING_FULL on the command line (T2's Auto layouts page; demo.c sets it itself too)
clang %CLANG_FLAGS% %W% %D% -I. -DGUICY_TILING_FULL -static -mwindows -o build\demo_full.exe examples\demo.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gybench.exe bench\gybench.c -lgdi32 -luser32 || exit /b 1
rem W1: the table's figures for BENCH.md
clang %CLANG_FLAGS% %W% -static -o build\w1bench.exe bench\w1bench.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gystress.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
rem the twin with speed's per-frame code compiled out (plans/speed.md 4.5): tools\speed_gate.py compares the two
clang %CLANG_FLAGS% %W% -DGY__SPEED_OUT -static -o build\gystress_out.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gyspike.exe bench\gyspike.c -ld3d11 -ldxgi -ldxguid -lgdi32 -luser32 || exit /b 1
rem G1 (plans/g1.md): the shader tool and its check, the GPU objects (with and without the full build, and the
rem drop GUICY_NO_GPU), the GPU test host, the demo with the GPU, the race bench; then tools\g1check.py (no D3D
rem in a build without GUICY_GPU or with the drop, the imports)
clang %CLANG_FLAGS% %W% -static -o build\gyshader.exe tools\gyshader.c || exit /b 1
build\gyshader.exe --self-test || exit /b 1
build\gyshader.exe --check || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_gpu.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGUICY_TILING_FULL -c -o build\guicy_gpu_full.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGUICY_NO_GPU -c -o build\guicy_nogpu.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -DGUICY_GPU -static -o build\gytest_gpu.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -I. -DGUICY_GPU -static -mwindows -o build\demo_gpu.exe examples\demo.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gyrace.exe bench\gyrace.c -lgdi32 -luser32 || exit /b 1
rem the layout designer (README "gylayout"); build.cmd gylayout also runs its gate
clang %CLANG_FLAGS% %W% -static -mwindows -o build\gylayout.exe tools\gylayout\gylayout.c -lgdi32 -luser32 -lcomdlg32 || exit /b 1
python -I tools\g1check.py || exit /b 1
echo built (pixel icons) build\guicy_rgi.o build\gytest_rgi.exe build\gyicons.exe, and work\tmp\gyicons_smoke.png
echo built build\gytest.exe build\gytest_full.exe build\probe_dwrite.exe build\benchscene.exe build\demo.exe build\demo_full.exe build\gybench.exe build\w1bench.exe build\gystress.exe build\gystress_out.exe build\gyspike.exe build\guicy.o build\guicy_full.o
echo built build\gylayout.exe
echo built build\gystyler.exe and work\tmp\gystyler_smoke.png
echo built (G1) build\gyshader.exe build\guicy_gpu.o build\guicy_gpu_full.o build\guicy_nogpu.o build\gytest_gpu.exe build\demo_gpu.exe build\gyrace.exe
exit /b 0

:nooverlay
rem today's three layers and 8 blocks, no windows and no modals: every older test with its old golden
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_OVERLAY -c -o build\guicy_noovl.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_OVERLAY -DGUICY_TILING_FULL -c -o build\guicy_full_noovl.o guicy.h || exit /b 1
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_OVERLAY -c -o work\tmp\guicy_noovl_gcc.o guicy.h || exit /b 1
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_OVERLAY -DGUICY_TILING_FULL -c -o work\tmp\guicy_full_noovl_gcc.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TESTS -DGUICY_NO_OVERLAY -static -o build\gytest_noovl.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TESTS -DGUICY_NO_OVERLAY -DGUICY_TILING_FULL -static -o build\gytest_full_noovl.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
echo built build\guicy_noovl.o build\guicy_full_noovl.o build\gytest_noovl.exe build\gytest_full_noovl.exe (and gcc's two .o in work\tmp)
exit /b 0

:plot
rem 1.0 p5: the charts are in only with GUICY_PLOT; without it the library is byte for byte as before (t3cmp)
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_PLOT -c -o build\guicy_plot.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_PLOT -DGUICY_TILING_FULL -c -o build\guicy_plot_full.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_PLOT -DGUICY_GPU -c -o build\guicy_plot_gpu.o guicy.h || exit /b 1
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -x c -DGUICY_IMPLEMENTATION -DGUICY_PLOT -c -o work\tmp\guicy_plot_gcc.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TESTS -DGUICY_PLOT -static -o build\gytest_plot.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
if exist work\exbuild\plot rmdir /s /q work\exbuild\plot
mkdir work\exbuild\plot
copy /y guicy.h work\exbuild\plot\ >nul
copy /y examples\charts.c work\exbuild\plot\ >nul
pushd work\exbuild\plot
clang %CLANG_FLAGS% %W% -static -mwindows -o charts.exe charts.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -std=c99 -static -mwindows -o charts_c99.exe charts.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -DGUICY_GPU -static -mwindows -o charts_gpu.exe charts.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -static -mwindows -o charts_gcc.exe charts.c -lgdi32 -luser32 || (popd & exit /b 1)
popd
echo built build\guicy_plot.o build\guicy_plot_full.o build\guicy_plot_gpu.o build\gytest_plot.exe, work\exbuild\plot\charts*.exe (and gcc's .o in work\tmp)
exit /b 0

:gcc
rem gccavx (BENCH.md): no __m256i may cross a call in a gcc build; the scan proves it on 12 objects
python -I tools\avxscan.py gate || exit /b 1
rem without -Werror: gytest.c has format-truncation warnings under gcc (the library objects above keep it)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wno-format-truncation -DGUICY_FORMAT_CHECK -DGUICY_TESTS -static -o build\gytest_gcc.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
python -I tools\avxscan.py scan build\gytest_gcc.exe || exit /b 1
echo built (gcc) build\gytest_gcc.exe; the avxscan gate passed
exit /b 0

:t3cmp
if "%2"=="" (echo build.cmd t3cmp: name the base commit & exit /b 1)
if not exist work\t3cmp\base mkdir work\t3cmp\base
if not exist work\t3cmp\head mkdir work\t3cmp\head
del /q work\t3cmp\base\*.o work\t3cmp\head\*.o 2>nul
git show %2:guicy.h > work\t3cmp\base\guicy.h || exit /b 1
copy /y guicy.h work\t3cmp\head\guicy.h >nul
for %%D in (base head) do (
  pushd work\t3cmp\%%D
  clang %CLANG_FLAGS% %W% -mno-incremental-linker-compatible -x c -DGUICY_IMPLEMENTATION -c -o clang_default.o guicy.h || (popd & exit /b 1)
  clang %CLANG_FLAGS% %W% -mno-incremental-linker-compatible -x c -DGUICY_IMPLEMENTATION -DGUICY_NO_OVERLAY -c -o clang_noovl.o guicy.h || (popd & exit /b 1)
  clang %CLANG_FLAGS% %W% -mno-incremental-linker-compatible -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o clang_gpu.o guicy.h || (popd & exit /b 1)
  "%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -x c -DGUICY_IMPLEMENTATION -c -o gcc_default.o guicy.h || (popd & exit /b 1)
  popd
)
for %%O in (clang_default clang_noovl clang_gpu gcc_default) do fc /b work\t3cmp\base\%%O.o work\t3cmp\head\%%O.o >nul || (echo t3cmp: %%O.o differs from %2's & exit /b 1)
echo t3cmp: the default, NO_OVERLAY and GPU objects (clang) and the default object (gcc) equal %2's
exit /b 0

:gylayout
clang %CLANG_FLAGS% %W% -static -mwindows -o build\gylayout.exe tools\gylayout\gylayout.c -lgdi32 -luser32 -lcomdlg32 || exit /b 1
python -I tools\gylayout_check.py || exit /b 1
echo the gylayout gate passed
exit /b 0

:gystyler
rem a -mwindows exe has no console: the self test's lines go to a file, shown after (the exit code is the gate)
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\gystyler.exe tools\gystyler\gystyler.c -lgdi32 -luser32 -lshell32 || exit /b 1
build\gystyler.exe --selftest > work\tmp\gystyler_selftest.txt
if errorlevel 1 (type work\tmp\gystyler_selftest.txt & echo the gystyler selftest failed & exit /b 1)
type work\tmp\gystyler_selftest.txt
build\gystyler.exe --shot work\tmp\gystyler_smoke.png 1200 800 || exit /b 1
rem a style with a light variant, shown light (the tool bar on Light)
build\gystyler.exe --shot work\tmp\gystyler_light.png 1200 800 paper light || exit /b 1
rem the build modes: light, high contrast, amber and paper pass the contrast test; amber's exported header compiles
build\gystyler.exe --check light contrast amber paper > work\tmp\gystyler_check.txt || (type work\tmp\gystyler_check.txt & exit /b 1)
build\gystyler.exe --header amber work\tmp\gystyler_amber.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -Wno-unused -fsyntax-only -x c -include guicy.h work\tmp\gystyler_amber.h || exit /b 1
echo the gystyler gate passed
exit /b 0

:nocrt
rem no compiler may turn a GUICy loop into a C library call (clang -O1..-O3 once made strlen of the tile line's count)
python -I tools\crtscan.py gate || exit /b 1
echo the nocrt gate passed
exit /b 0

:examples
rem each example in a folder with nothing but guicy.h and the .c, so nothing else of this repo can help it build
for %%C in (clang gcc) do (
  if exist work\exbuild\%%C rmdir /s /q work\exbuild\%%C
  mkdir work\exbuild\%%C
  copy /y guicy.h work\exbuild\%%C\ >nul
  copy /y examples\example_shot.h work\exbuild\%%C\ >nul
  copy /y examples\hello.c work\exbuild\%%C\ >nul
  copy /y examples\fifteen.c work\exbuild\%%C\ >nul
  copy /y examples\docks.c work\exbuild\%%C\ >nul
)
pushd work\exbuild\clang
for %%F in (hello fifteen docks) do clang %CLANG_FLAGS% %W% -static -mwindows -o %%F.exe %%F.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -static -mwindows -o hello_full.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
rem G1: every example with GUICY_GPU too, the full build with it, C99, and the drop GUICY_NO_GPU
for %%F in (hello fifteen docks) do clang %CLANG_FLAGS% %W% -DGUICY_GPU -static -mwindows -o %%F_gpu.exe %%F.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -DGUICY_GPU -DGUICY_TILING_FULL -static -mwindows -o hello_gpu_full.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -std=c99 -static -mwindows -o hello_c99.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -std=c99 -DGUICY_GPU -static -mwindows -o hello_gpu_c99.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
clang %CLANG_FLAGS% %W% -DGUICY_GPU -DGUICY_NO_GPU -static -mwindows -o hello_nogpu.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
popd
pushd work\exbuild\gcc
for %%F in (hello fifteen docks) do "%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -static -mwindows -o %%F.exe %%F.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -DGUICY_TILING_FULL -static -mwindows -o hello_full.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
for %%F in (hello fifteen docks) do "%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -DGUICY_GPU -static -mwindows -o %%F_gpu.exe %%F.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -DGUICY_GPU -DGUICY_TILING_FULL -static -mwindows -o hello_gpu_full.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c99 -O2 -Wall -Wextra -Werror -static -mwindows -o hello_c99.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c99 -O2 -Wall -Wextra -Werror -DGUICY_GPU -static -mwindows -o hello_gpu_c99.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
"%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe" -std=c11 -O2 -Wall -Wextra -Werror -DGUICY_GPU -DGUICY_NO_GPU -static -mwindows -o hello_nogpu.exe hello.c -lgdi32 -luser32 || (popd & exit /b 1)
popd
echo built work\exbuild\clang and work\exbuild\gcc: hello.exe fifteen.exe docks.exe hello_full.exe
echo built (G1) the same with GUICY_GPU (_gpu, hello_gpu_full), C99 (hello_c99, hello_gpu_c99), the drop (hello_nogpu)
exit /b 0

:native
rem G1's contraction-pin proofs. clang: the pragma covers the whole implementation, so no function may hold an FMA and
rem every golden holds; clang with -ffp-contract=fast ignores the pragma (reported only); gcc: GY__NOFMA on the set S
set GCC="%TOOLS_HOME%\gcc\mingw64\bin\gcc.exe"
set GW=-std=c11 -O2 -Wall -Wextra -Werror
rem (the gcc test hosts below are built without -Werror: gytest.c has format-truncation warnings under gcc; the library objects keep it;
rem and with -Wa,-muse-unaligned-vector-move, which these two -march=native hosts must keep: with AVX on for the whole
rem program gcc vectorises the TEST code's own stack locals (27 t_*/t1_/t4_ functions, none of GUICy's) with aligned ymm
rem moves, and MinGW gcc does not align the stack to 32 bytes on Win64 (GCC bug 54412). The library objects are scanned
rem below without it (gccavx); the plain -O2 gcc host without it is build.cmd gcc's gytest_gcc.exe)
clang %CLANG_FLAGS% %W% -march=native -ffp-contract=on -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_native.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -march=native -ffp-contract=on -DGUICY_TESTS -static -o build\gytest_native.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -march=native -ffp-contract=fast -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_native_fast.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -march=native -ffp-contract=fast -DGUICY_TESTS -DGUICY_GPU -static -o build\gytest_gpu_native_fast.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
%GCC% %GW% -march=native -ffp-contract=fast -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_gcc_native.o guicy.h || exit /b 1
%GCC% %GW% -march=native -ffp-contract=fast -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGY__NOFMA_OFF -c -o build\guicy_gcc_native_nopin.o guicy.h || exit /b 1
%GCC% %GW% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_gcc.o guicy.h || exit /b 1
%GCC% %GW% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGY__NOFMA_OFF -c -o build\guicy_gcc_nopin.o guicy.h || exit /b 1
%GCC% -std=c11 -O2 -Wall -Wno-format-truncation -march=native -ffp-contract=fast -Wa,-muse-unaligned-vector-move -DGUICY_TESTS -static -o build\gytest_gcc_native.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
%GCC% -std=c11 -O2 -Wall -Wno-format-truncation -march=native -ffp-contract=fast -Wa,-muse-unaligned-vector-move -DGUICY_TESTS -DGUICY_GPU -static -o build\gytest_gpu_gcc_native.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
python -I tools\fmascan.py scan build\guicy_native.o --all || exit /b 1
python -I tools\fmascan.py scan build\guicy_native_fast.o
python -I tools\fmascan.py scan build\guicy_gcc_native.o || exit /b 1
python -I tools\fmascan.py closed || exit /b 1
python -I tools\fmascan.py diff build\guicy_gcc.o build\guicy_gcc_nopin.o || exit /b 1
python -I tools\fmascan.py diff build\guicy_gcc_native.o build\guicy_gcc_native_nopin.o || exit /b 1
rem gccavx: GUICy itself holds no aligned ymm stack move under gcc -march=native either
python -I tools\avxscan.py scan build\guicy_gcc_native.o build\guicy_gcc_native_nopin.o build\guicy_gcc.o build\guicy_gcc_nopin.o || exit /b 1
echo built (native) build\gytest_native.exe build\gytest_gpu_native_fast.exe build\gytest_gcc_native.exe build\gytest_gpu_gcc_native.exe
exit /b 0
