@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist "bin\scheduler.exe" (
    echo [ERROR] bin\scheduler.exe not found. Run build.bat first.
    pause
    exit /b 1
)
bin\scheduler.exe data\sports.txt --order=degree
echo.
echo ==================================================
echo  Compare: group by input order
echo ==================================================
echo.
bin\scheduler.exe data\sports.txt --order=input
pause
