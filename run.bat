@echo off
REM Starts the server and opens the app in the default browser.
cd /d "%~dp0"
if not exist rental.exe (
  echo rental.exe not found. Run build.bat first.
  pause
  exit /b 1
)
start "" cmd /c "timeout /t 2 /nobreak >nul & start http://localhost:8080"
rental.exe
pause
