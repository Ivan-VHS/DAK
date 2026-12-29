@echo off
setlocal
cd /d "%~dp0"
echo ================================================================
echo  NOI 1.5.2 - SIGNAL CINEMA / WINDOWS x64 BUILD + INSTALLER
echo ================================================================
where py >nul 2>nul
if errorlevel 1 (
  echo Python 3.10+ with Tcl/Tk is required. Install Python from python.org.
  goto :failed
)
if "%NOI_FFMPEG_DIR%"=="" (
  echo.
  echo Enter the FFmpeg bin folder containing ffplay.exe, ffmpeg.exe, ffprobe.exe and DLLs.
  set /p NOI_FFMPEG_DIR="FFmpeg bin path: "
)
if "%NOI_FFMPEG_DIR%"=="" (
  echo FFmpeg folder was not supplied.
  goto :failed
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0packaging\windows\build_windows.ps1"
if errorlevel 1 goto :failed
if not exist "%~dp0dist\Noi\Noi.exe" (
  echo Build script completed without dist\Noi\Noi.exe.
  goto :failed
)
echo.
echo App folder: dist\Noi\Noi.exe
if exist "%~dp0dist\installer\Noi-Setup-1.5.2-x64.exe" echo Installer: dist\installer\Noi-Setup-1.5.2-x64.exe
exit /b 0
:failed
echo.
echo Build failed. Read packaging\windows\BUILD_WINDOWS_RU.md.
exit /b 1
