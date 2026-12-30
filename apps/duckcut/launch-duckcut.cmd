@echo off
setlocal
set "APP_DIR=%~dp0"
python "%APP_DIR%app.py" %*
exit /b %ERRORLEVEL%
