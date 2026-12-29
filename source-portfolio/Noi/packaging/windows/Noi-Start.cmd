@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
  echo Python 3.10+ is required. Install Python with Tcl/Tk support.
  pause
  exit /b 1
)
py -3 -m noi %*
