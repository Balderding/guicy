@echo off
rem build.cmd - builds GUICy's test programs into build\ with clang (MinGW target).
rem   build.cmd          gytest.exe, gytest_full.exe and probe_dwrite.exe, plus build\guicy.o and guicy_full.o (the library alone)
rem   build.cmd crt      the same with GUICY_USE_CRT (GUICy uses the C library's memset/memcpy)
rem   build.cmd examples examples\hello.c, fifteen.c and docks.c from a bare folder, with clang and with MinGW gcc
rem The compiler comes from ..\tools\llvm\env.cmd beside this repo, or set GUICY_LLVM_ENV to another env.cmd.
setlocal
if not defined GUICY_LLVM_ENV set "GUICY_LLVM_ENV=%~dp0..\tools\llvm\env.cmd"
if not exist "%GUICY_LLVM_ENV%" (echo build.cmd: no compiler env at %GUICY_LLVM_ENV% & exit /b 1)
call "%GUICY_LLVM_ENV%"
cd /d "%~dp0"
if not exist build mkdir build
set "TMP=%~dp0work\tmp" & set "TEMP=%~dp0work\tmp"
if not exist work\tmp mkdir work\tmp
set W=-std=c11 -O2 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes
set D=
if /i "%1"=="crt" set D=-DGUICY_USE_CRT
if /i "%1"=="examples" goto examples
rem the library alone, so its imports and size can be read
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -c -o build\guicy.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -static -o build\gytest.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
rem the GUICY_TILING_FULL build (plans/full.md 4): user locks, layout undo, the title menu
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_TILING_FULL -c -o build\guicy_full.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -DGUICY_TILING_FULL -static -o build\gytest_full.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\probe_dwrite.exe tests\probe_dwrite.c || exit /b 1
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\benchscene.exe examples\benchscene.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -static -mwindows -o build\demo.exe examples\demo.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gybench.exe bench\gybench.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gystress.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
rem the twin with speed's per-frame code compiled out (plans/speed.md 4.5): tools\speed_gate.py compares the two
clang %CLANG_FLAGS% %W% -DGY__SPEED_OUT -static -o build\gystress_out.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gyspike.exe bench\gyspike.c -ld3d11 -ldxgi -ldxguid -lgdi32 -luser32 || exit /b 1
rem G1 (plans/g1.md): the shader tool and its check, the GPU objects (with and without the full build, and the
rem drop GUICY_NO_GPU), the GPU test host, the demo with the GPU, the race bench; then tools\g1check.py (no D3D
rem in a build without GUICY_GPU or with the drop, the imports)
clang %CLANG_FLAGS% %W% -static -o build\gyshader.exe tools\gyshader.c || exit /b 1
build\gyshader.exe --check || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -c -o build\guicy_gpu.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGUICY_TILING_FULL -c -o build\guicy_gpu_full.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -x c -DGUICY_IMPLEMENTATION -DGUICY_GPU -DGUICY_NO_GPU -c -o build\guicy_nogpu.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_TESTS -DGUICY_GPU -static -o build\gytest_gpu.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% %D% -DGUICY_GPU -static -mwindows -o build\demo_gpu.exe examples\demo.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -static -o build\gyrace.exe bench\gyrace.c -lgdi32 -luser32 || exit /b 1
python -I tools\g1check.py || exit /b 1
echo built build\gytest.exe build\gytest_full.exe build\probe_dwrite.exe build\benchscene.exe build\demo.exe build\gybench.exe build\gystress.exe build\gystress_out.exe build\gyspike.exe build\guicy.o build\guicy_full.o
echo built (G1) build\gyshader.exe build\guicy_gpu.o build\guicy_gpu_full.o build\guicy_nogpu.o build\gytest_gpu.exe build\demo_gpu.exe build\gyrace.exe
exit /b 0

:examples
rem each example in a folder with nothing but guicy.h and the .c, so nothing else of this repo can help it build
for %%C in (clang gcc) do (
  if exist work\exbuild\%%C rmdir /s /q work\exbuild\%%C
  mkdir work\exbuild\%%C
  copy /y guicy.h work\exbuild\%%C\ >nul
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
