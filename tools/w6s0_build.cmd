@echo off
rem STATUS: one-off (the W6 S0 spike, with w6s0.py). Not run by tools/gate.py; kept for the record.
rem spike/w6-s0 only: builds the S0 bench (bench\w6s0.c), gystress base and P (default, full, aligned control)
rem and the size objects into work\s0; then run tools\w6s0.py (plans/w6.md section 12)
if defined GUICY_LLVM_ENV (call "%GUICY_LLVM_ENV%") else call "%~dp0..\..\tools\llvm\env.cmd"
cd /d "%~dp0.."
set W=-std=c11 -O2 -Wall -Wextra -Werror -Wshadow -Wstrict-prototypes
set O=work\s0
if not exist %O% mkdir %O%
rem the S0 bench: S (today's static) and P (the pointer), default and full
clang %CLANG_FLAGS% %W% -static -o %O%\w6s0_S.exe bench\w6s0.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGY__S0_P -static -o %O%\w6s0_P.exe bench\w6s0.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -static -o %O%\w6s0_S_full.exe bench\w6s0.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -DGY__S0_P -static -o %O%\w6s0_P_full.exe bench\w6s0.c -lgdi32 -luser32 || exit /b 1
rem the per-frame judges: gystress base (UNMODIFIED main: work\s0base\guicy.h is git show main:guicy.h) and P, default and full
clang %CLANG_FLAGS% %W% -static -o %O%\gystress_base.exe work\s0base\bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -DGY__S0_P -static -o %O%\gystress_P.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -static -o %O%\gystress_base_full.exe work\s0base\bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -DGY__S0_P -static -o %O%\gystress_P_full.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
rem W6 gate: this tree without P (the pointer's own cost)
clang %CLANG_FLAGS% %W% -static -o %O%\gystress_same.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% -DGUICY_TILING_FULL -static -o %O%\gystress_same_full.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
rem the library objects, for the size table
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -c -o %O%\guicy_base.o work\s0base\guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGY__S0_P -c -o %O%\guicy_P.o guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_TILING_FULL -c -o %O%\guicy_base_full.o work\s0base\guicy.h || exit /b 1
clang %CLANG_FLAGS% %W% -x c -DGUICY_IMPLEMENTATION -DGUICY_TILING_FULL -DGY__S0_P -c -o %O%\guicy_P_full.o guicy.h || exit /b 1
llvm-size %O%\guicy_base.o %O%\guicy_P.o %O%\guicy_base_full.o %O%\guicy_P_full.o
rem the layout control: the same four gystress builds with functions and loops aligned, so a code-layout
rem accident cannot pass for the cost of the pointer
set A=-falign-functions=64 -falign-loops=32
clang %CLANG_FLAGS% %W% %A% -static -o %O%\gystress_base_a.exe work\s0base\bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% %A% -DGY__S0_P -static -o %O%\gystress_P_a.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% %A% -DGUICY_TILING_FULL -static -o %O%\gystress_base_full_a.exe work\s0base\bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
clang %CLANG_FLAGS% %W% %A% -DGUICY_TILING_FULL -DGY__S0_P -static -o %O%\gystress_P_full_a.exe bench\gystress.c -lgdi32 -luser32 -lpsapi || exit /b 1
rem the sizeof table (plans/w6.md 10.1): default, full, test, test + full, GPU (-w: only prints sizes)
clang %CLANG_FLAGS% -std=c11 -O2 -w -static -o %O%\size.exe bench\w6s0_size.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% -std=c11 -O2 -w -DGUICY_TILING_FULL -static -o %O%\size_full.exe bench\w6s0_size.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% -std=c11 -O2 -w -DGUICY_TESTS -static -o %O%\size_t.exe bench\w6s0_size.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% -std=c11 -O2 -w -DGUICY_TESTS -DGUICY_TILING_FULL -static -o %O%\size_tf.exe bench\w6s0_size.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% -std=c11 -O2 -w -DGUICY_GPU -static -o %O%\size_g.exe bench\w6s0_size.c -lgdi32 -luser32 || exit /b 1
rem P keeps the test hosts and the GPU object compiling unchanged (built only, never run here)
clang %CLANG_FLAGS% %W% -DGY__S0_P -DGUICY_TESTS -static -o %O%\gytest_P.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGY__S0_P -DGUICY_TESTS -DGUICY_TILING_FULL -static -o %O%\gytest_P_full.exe tests\gytest.c -lgdi32 -luser32 || exit /b 1
clang %CLANG_FLAGS% %W% -DGY__S0_P -DGUICY_GPU -x c -DGUICY_IMPLEMENTATION -c -o %O%\guicy_P_gpu.o guicy.h || exit /b 1
echo built %O%
