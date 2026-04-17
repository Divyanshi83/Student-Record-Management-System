@echo off
echo ============================================================
echo   SRMS — All-in-One: Setup + Build + Run
echo ============================================================
echo.

:: Step 1: Download SQLite3 if needed
echo [Step 1/3] Checking SQLite3...
call setup.bat
if %errorlevel% neq 0 (
    echo Setup failed. Exiting.
    pause
    exit /b 1
)

:: Step 2: Compile the project
echo.
echo [Step 2/3] Building SRMS...
call build.bat
if %errorlevel% neq 0 (
    echo Build failed. Exiting.
    pause
    exit /b 1
)

:: Step 3: Run the server
echo.
echo [Step 3/3] Starting SRMS server...
echo   Browser will open at http://localhost:8080
echo   Press Ctrl+C in this window to stop the server.
echo.
srms.exe
