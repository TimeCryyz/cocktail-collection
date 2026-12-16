@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

if not exist "dist\cocktail-collection.exe" (
    echo.
    echo Не найден dist\cocktail-collection.exe.
    echo Сначала выполните deploy\deploy_windows.bat.
    pause
    exit /b 1
)

start "" "dist\cocktail-collection.exe" %*
exit /b 0
