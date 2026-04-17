@echo off
echo ============================================================
echo   SRMS Setup — Downloading SQLite3
echo ============================================================
echo.

:: Check if already downloaded
if exist "sqlite3\sqlite3.h" (
    if exist "sqlite3\sqlite3.c" (
        echo [OK] SQLite3 files already present.
        goto :done
    )
)

:: Create the sqlite3 folder
if not exist "sqlite3" mkdir sqlite3

echo Downloading SQLite3 amalgamation from sqlite.org...
echo This may take a few seconds...
echo.

:: Try the 2024 version first using PowerShell (built into all modern Windows)
powershell -NoProfile -Command ^
  "try { " ^
  "  $url = 'https://www.sqlite.org/2024/sqlite-amalgamation-3450300.zip';" ^
  "  Invoke-WebRequest -Uri $url -OutFile 'sqlite3\sqlite3.zip' -UseBasicParsing;" ^
  "} catch { exit 1 }"

if %errorlevel% neq 0 (
    echo First URL failed, trying alternative version...
    powershell -NoProfile -Command ^
      "try { " ^
      "  $url = 'https://www.sqlite.org/2023/sqlite-amalgamation-3440200.zip';" ^
      "  Invoke-WebRequest -Uri $url -OutFile 'sqlite3\sqlite3.zip' -UseBasicParsing;" ^
      "} catch { exit 1 }"
)

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Could not download SQLite3 automatically.
    echo.
    echo Please download manually:
    echo  1. Go to: https://www.sqlite.org/download.html
    echo  2. Download "sqlite-amalgamation-*.zip" under Source Code
    echo  3. Extract sqlite3.h and sqlite3.c into the sqlite3\ folder
    echo.
    pause
    exit /b 1
)

echo Extracting files...

:: Extract the zip and copy sqlite3.h and sqlite3.c to sqlite3\ folder
powershell -NoProfile -Command ^
  "Expand-Archive -Path 'sqlite3\sqlite3.zip' -DestinationPath 'sqlite3\tmp_extract' -Force;" ^
  "$files = Get-ChildItem -Path 'sqlite3\tmp_extract' -Recurse;" ^
  "$h = $files | Where-Object { $_.Name -eq 'sqlite3.h' } | Select-Object -First 1;" ^
  "$c = $files | Where-Object { $_.Name -eq 'sqlite3.c' } | Select-Object -First 1;" ^
  "if ($h) { Copy-Item $h.FullName -Destination 'sqlite3\sqlite3.h' -Force };" ^
  "if ($c) { Copy-Item $c.FullName -Destination 'sqlite3\sqlite3.c' -Force };" ^
  "Remove-Item -Path 'sqlite3\tmp_extract' -Recurse -Force;" ^
  "Remove-Item -Path 'sqlite3\sqlite3.zip' -Force"

:: Verify
if not exist "sqlite3\sqlite3.h" (
    echo [ERROR] Extraction failed!
    echo Please manually copy sqlite3.h and sqlite3.c to the sqlite3\ folder.
    pause
    exit /b 1
)

echo.
echo [OK] SQLite3 downloaded and extracted successfully!

:done
echo.
pause
