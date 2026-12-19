@echo off
REM Builds and runs the unit tests (report Section 7.7).
g++ -std=c++17 -Iinclude tests/test_main.cpp src/Trip.cpp src/Vehicle.cpp src/User.cpp src/Storable.cpp src/Date.cpp -o run_tests.exe && run_tests.exe
pause
