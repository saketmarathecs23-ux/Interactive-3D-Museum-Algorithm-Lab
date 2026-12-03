@echo off
rem Builds (only what changed) and starts the museum. Needs Visual Studio 2022
rem with the "Desktop development with C++" workload.
cd /d "%~dp0"
set "CMAKE=cmake"
for /f "usebackq delims=" %%i in (`call "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -find "**\CMake\bin\cmake.exe"`) do set "CMAKE=%%i"
if not exist build\CMakeCache.txt "%CMAKE%" -S . -B build
"%CMAKE%" --build build --config Release
if errorlevel 1 (
    echo.
    echo Build failed. If the museum is already open, close it and try again.
    pause
    exit /b 1
)
start "" /D "%CD%" "%CD%\build\Release\Interactive3DMuseum.exe"
