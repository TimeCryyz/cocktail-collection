@echo off
rem Сборка и подготовка Windows-дистрибутива.
setlocal
set QT_PREFIX=C:\Qt\6.11.2\mingw_64
set BUILD_DIR=build-cmake
set DIST_DIR=dist

cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles" ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH=%QT_PREFIX%
if errorlevel 1 goto :error

cmake --build %BUILD_DIR% --config Release
if errorlevel 1 goto :error

if not exist %DIST_DIR% mkdir %DIST_DIR%
copy /Y %BUILD_DIR%\cocktail-collection.exe %DIST_DIR%\cocktail-collection.exe >nul
if errorlevel 1 goto :error

windeployqt --release --no-translations --compiler-runtime ^
  %DIST_DIR%\cocktail-collection.exe
if errorlevel 1 goto :error

echo.
echo Готово: %DIST_DIR%\cocktail-collection.exe
pause
exit /b 0

:error
echo.
echo Сборка или deploy завершились с ошибкой.
pause
exit /b 1
