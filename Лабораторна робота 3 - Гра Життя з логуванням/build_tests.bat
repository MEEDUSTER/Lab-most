@echo off
chcp 65001 >nul
rem ================================================================
rem  Збирання і запуск модульних тестів (tests.cpp -> tests.exe).
rem ================================================================
cd /d "%~dp0"
g++ -std=c++17 -O2 tests.cpp -o tests.exe -static
if errorlevel 1 (
    echo Помилка компіляції тестів!
    pause
    exit /b 1
)
tests.exe
pause
