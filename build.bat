@echo off
rem =============================================================================
rem  VCM local build (MSVC) - modelled after ColorBalance_VS_AVS_Plus\build.bat.
rem
rem  Pipeline:
rem    1. Extract the bundled fftw-*.tar.gz and build a static single-precision
rem       FFTW3f with MSVC (/MT static runtime, full SIMD), matching CI.
rem    2. Build vcm.dll with Meson + MSVC (--vsenv, b_vscrt=mt) statically
rem       linked against that FFTW3f, so the plugin needs no external DLLs.
rem    3. Run the kernel test (scalar vs every SIMD level, bit-exact).
rem
rem  Requires: Visual Studio 2022 with the "Desktop development with C++"
rem  workload, CMake and Ninja on PATH, Meson (pip install meson), and tar.
rem
rem  Re-running is incremental: FFTW3f is rebuilt only if missing, and Meson
rem  reuses build-msvc. Delete build-msvc / build-fftw3f for a clean build.
rem =============================================================================
setlocal enabledelayedexpansion
cd /d "%~dp0"

rem ---- Locate Visual Studio's vcvars64.bat via vswhere ----
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo ERROR: vswhere.exe not found. Install Visual Studio 2022 with the C++ workload.
  exit /b 1
)
set "VSINSTALL="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if defined VSINSTALL if exist "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS (
  echo ERROR: vcvars64.bat not found. Install the "Desktop development with C++" workload.
  exit /b 1
)

rem ---- Locate the FFTW source tarball in the project root ----
set "FFTW_TGZ="
for %%f in (fftw-*.tar.gz) do if not defined FFTW_TGZ set "FFTW_TGZ=%%f"
if not defined FFTW_TGZ (
  echo ERROR: no fftw-*.tar.gz found in the project root.
  exit /b 1
)

rem ---- Load the MSVC environment (used by both CMake/FFTW and Meson/VCM) ----
call "%VCVARS%" >nul || ( echo ERROR: failed to load the MSVC environment. & exit /b 1 )

rem ---- FFTW paths: prefix MUST live outside the source tree (Meson rejects
rem ---- in-tree absolute include dirs); scratch build dirs also in TEMP.
set "FFTW_PREFIX=%TEMP%\vcm-fftw3f"
set "FFTW_SRC=%TEMP%\vcm-fftw-src"
set "FFTW_BLD=%TEMP%\vcm-fftw-build"

rem ---- Step 1: static FFTW3f (MSVC, /MT) unless already built ----
if exist "%FFTW_PREFIX%\lib\fftw3f.lib" (
  echo [1/3] Reusing FFTW3f already built at "%FFTW_PREFIX%"
) else (
  echo [1/3] Building static FFTW3f from !FFTW_TGZ! ...
  if exist "!FFTW_SRC!" rmdir /s /q "!FFTW_SRC!"
  if exist "!FFTW_BLD!" rmdir /s /q "!FFTW_BLD!"
  mkdir "!FFTW_SRC!" || ( echo ERROR: cannot create "!FFTW_SRC!". & exit /b 1 )
  tar -xzf "!FFTW_TGZ!" -C "!FFTW_SRC!" || ( echo ERROR: tar extraction failed. & exit /b 1 )
  set "FFTW_SRCDIR="
  for /d %%d in ("!FFTW_SRC!\fftw-*") do set "FFTW_SRCDIR=%%d"
  if not defined FFTW_SRCDIR ( echo ERROR: extracted FFTW source dir not found. & exit /b 1 )
  cmake -S "!FFTW_SRCDIR!" -B "!FFTW_BLD!" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="%FFTW_PREFIX%" -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTS=OFF -DENABLE_FLOAT=ON -DDISABLE_FORTRAN=ON -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DENABLE_SSE=ON -DENABLE_SSE2=ON -DENABLE_AVX=ON -DENABLE_AVX2=ON || ( echo ERROR: FFTW configure failed. & exit /b 1 )
  cmake --build "!FFTW_BLD!" || ( echo ERROR: FFTW build failed. & exit /b 1 )
  cmake --install "!FFTW_BLD!" || ( echo ERROR: FFTW install failed. & exit /b 1 )
)

rem ---- Step 2: configure + build vcm.dll with Meson (MSVC, static FFTW) ----
echo [2/3] Building VCM with Meson + MSVC ...
if not exist "build-msvc\build.ninja" (
  meson setup build-msvc --vsenv -Db_vscrt=mt -Dstatic_fftw=true "-Dfftw_dir=%FFTW_PREFIX%" || ( echo ERROR: meson setup failed. & exit /b 1 )
)
meson compile -C build-msvc || ( echo ERROR: meson compile failed. & exit /b 1 )

rem ---- Step 3: run the kernel test ----
echo [3/3] Running tests ...
meson test -C build-msvc --print-errorlogs || ( echo ERROR: tests failed. & exit /b 1 )

echo.
echo OK: build-msvc\vcm.dll
endlocal