@echo off
echo ============================================================
echo   SRMS Build Script — Compiling with MinGW g++
echo ============================================================
echo.

:: Check if g++ is installed
where g++ >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] g++ not found in PATH!
    echo.
    echo  Please install MinGW-w64:
    echo   1. Go to: https://winlibs.com/
    echo   2. Download the latest MinGW-w64 (Win64, MSVCRT)
    echo   3. Extract to C:\mingw64
    echo   4. Add C:\mingw64\bin to your system PATH
    echo.
    pause
    exit /b 1
)

:: Check if SQLite3 files exist
if not exist "sqlite3\sqlite3.h" (
    echo [ERROR] sqlite3\sqlite3.h not found!
    echo Please run setup.bat first to download SQLite3.
    echo.
    pause
    exit /b 1
)

if not exist "sqlite3\sqlite3.c" (
    echo [ERROR] sqlite3\sqlite3.c not found!
    echo Please run setup.bat first to download SQLite3.
    echo.
    pause
    exit /b 1
)

:: Remove old files
if exist srms.exe del srms.exe

echo Compiling SRMS...
echo   Files: main.cpp + sqlite3/sqlite3.c
echo   Flags: -std=c++17 -O2 -lws2_32
echo.
echo (First compile may take 20-40 seconds for SQLite3)
echo.

:: Step 1: Compile sqlite3.c using GCC (C compiler)
::   SQLite3 is written in C — compiling with g++ causes type errors
echo Step 1/2: Compiling SQLite3 with gcc (C compiler)...
gcc -c -O2 -o sqlite3\sqlite3.o sqlite3\sqlite3.c
if %errorlevel% neq 0 (
    echo [FAILED] SQLite3 compilation failed.
    pause
    exit /b 1
)

:: Step 2: Compile our C++ code and link with sqlite3.o
::   -std=c++17  = use C++17 standard features
::   -lws2_32    = link Windows Sockets (needed for HTTP server)
echo Step 2/2: Compiling SRMS with g++ (C++ compiler)...
g++ -std=c++17 -O2 -o srms.exe main.cpp sqlite3\sqlite3.o -lws2_32
if %errorlevel% neq 0 (
    echo.
    echo ============================================================
    echo   [FAILED] Build failed. Check the error messages above.
    echo ============================================================
    pause
    exit /b 1
)

echo.
echo ============================================================
echo   [SUCCESS] Build complete!  srms.exe is ready.
echo   Run: srms.exe      OR      Double-click run.bat
echo ============================================================
echo.
pause
