@echo off
chcp 65001 >nul
rem ================================================================
rem  Збирання програми під Windows компілятором MinGW-w64 (g++).
rem  Потрібен g++ з підтримкою потоків (MSYS2 UCRT64 або WinLibs).
rem ================================================================
cd /d "%~dp0"
g++ -std=c++17 -O2 -D_WIN32_WINNT=0x0A00 main.cpp -o GameOfLifeClientServer.exe -static -lws2_32 -lwsock32 -lshell32
if errorlevel 1 (
    echo Помилка компіляції!
    pause
    exit /b 1
)
echo Готово: GameOfLifeClientServer.exe
pause
