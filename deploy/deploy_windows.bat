@echo off
setlocal EnableExtensions

rem Find project root: script may be in root or in deploy\
set "ROOT=%~dp0"
if exist "%ROOT%\CMakeLists.txt" goto :root_ok
if exist "%ROOT%\..\CMakeLists.txt" goto :root_parent
if exist "C:\QtProjects\cocktail-collection\CMakeLists.txt" goto :root_fixed
goto :no_root

:root_parent
set "ROOT=%~dp0.."
goto :root_ok

:root_fixed
set "ROOT=C:\QtProjects\cocktail-collection"

:root_ok
for %%I in ("%ROOT%") do set "ROOT=%%~fI"
cd /d "%ROOT%"

if not exist "%ROOT%\CMakeLists.txt" goto :no_root

if not defined QT_ROOT set "QT_ROOT=C:\Qt"
set "QT_PREFIX=%QT_ROOT%\6.11.2\mingw_64"
set "MINGW_BIN=%QT_ROOT%\Tools\mingw1310_64\bin"
set "CMAKE_BIN=%QT_ROOT%\Tools\CMake_64\bin"
set "NINJA_BIN=%QT_ROOT%\Tools\Ninja"
set "PATH=%QT_PREFIX%\bin;%MINGW_BIN%;%CMAKE_BIN%;%NINJA_BIN%;%PATH%"

if not exist "%QT_PREFIX%\bin\windeployqt.exe" goto :no_qt

if exist "%ROOT%\dist" rmdir /s /q "%ROOT%\dist"
if exist "%ROOT%\build-cmake" rmdir /s /q "%ROOT%\build-cmake"

echo.
echo [1/3] CMake configure...
cmake -S "%ROOT%" -B "%ROOT%\build-cmake" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_PREFIX%" -DCMAKE_C_COMPILER="%MINGW_BIN%\gcc.exe" -DCMAKE_CXX_COMPILER="%MINGW_BIN%\g++.exe"
if errorlevel 1 goto :qmake

echo.
echo [2/3] CMake build...
cmake --build "%ROOT%\build-cmake" --config Release
if errorlevel 1 goto :qmake

set "BUILD_EXE=%ROOT%\build-cmake\cocktail-collection.exe"
if not exist "%BUILD_EXE%" if exist "%ROOT%\build-cmake\Release\cocktail-collection.exe" set "BUILD_EXE=%ROOT%\build-cmake\Release\cocktail-collection.exe"
if not exist "%BUILD_EXE%" goto :qmake
goto :deploy

:qmake
echo.
echo qmake fallback build...
if exist "%ROOT%\build-qmake" rmdir /s /q "%ROOT%\build-qmake"
mkdir "%ROOT%\build-qmake"
cd /d "%ROOT%\build-qmake"
qmake ..\cocktail-collection.pro
if errorlevel 1 goto :error
mingw32-make -j4
if errorlevel 1 goto :error

set "BUILD_EXE=%ROOT%\build-qmake\release\cocktail-collection.exe"
if not exist "%BUILD_EXE%" goto :error

:deploy
echo.
echo [3/3] windeployqt...
if not exist "%ROOT%\dist" mkdir "%ROOT%\dist"
copy /Y "%BUILD_EXE%" "%ROOT%\dist\cocktail-collection.exe" >nul
if errorlevel 1 goto :error

windeployqt --release --compiler-runtime --no-translations --dir "%ROOT%\dist" "%ROOT%\dist\cocktail-collection.exe"
if errorlevel 1 goto :error

if not exist "%ROOT%\dist\Qt6Core.dll" goto :error
if not exist "%ROOT%\dist\platforms\qwindows.dll" goto :error

echo.
echo DONE: %ROOT%\dist\cocktail-collection.exe
echo Run: run_windows.bat
pause
exit /b 0

:no_root
echo.
echo ERROR: CMakeLists.txt not found.
echo Tried: %~dp0
echo Fallback: C:\QtProjects\cocktail-collection
pause
exit /b 1

:no_qt
echo.
echo ERROR: windeployqt not found:
echo %QT_PREFIX%\bin\windeployqt.exe
pause
exit /b 1

:error
echo.
echo Build or deploy failed. Check messages above.
pause
exit /b 1