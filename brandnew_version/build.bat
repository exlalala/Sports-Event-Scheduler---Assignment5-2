@echo off
chcp 65001 >nul
setlocal

set VCVARS="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% (
    echo [ERROR] MSVC not found. Please check VS install path.
    pause
    exit /b 1
)

call %VCVARS% >nul 2>&1

echo Compiling...
cl /EHsc /utf-8 /std:c++17 /O2 /W3 ^
   /Fe:"bin\scheduler.exe" ^
   "src\main.cpp" "src\scheduler.cpp" >nul

if errorlevel 1 (
    echo [ERROR] Compile failed.
    for %%f in (main.obj scheduler.obj) do del %%f 2>nul
    pause
    exit /b 1
)

del main.obj scheduler.obj 2>nul
echo [OK] bin\scheduler.exe built successfully.
echo.
echo Run example:
echo   bin\scheduler.exe data\sports.txt
echo   run_demo.bat
pause
