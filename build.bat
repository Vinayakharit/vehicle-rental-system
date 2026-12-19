@echo off
REM Builds rental.exe with the MinGW-w64 g++ compiler (C++17).
echo Building Vehicle Rental Management System...
g++ -std=c++17 -O2 -Iinclude -Ithird_party src/*.cpp main.cpp -o rental.exe -lws2_32
if errorlevel 1 (
  echo.
  echo Build failed. Check that g++ is installed and added to PATH ^(run: g++ --version^).
  pause
  exit /b 1
)
echo Build complete: rental.exe
