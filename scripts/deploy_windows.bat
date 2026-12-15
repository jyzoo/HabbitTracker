@echo off
setlocal
if "%QT_DIR%"=="" (
  echo Set QT_DIR to your Qt kit, for example C:\Qt\6.12.0\mingw_64
  exit /b 2
)
if "%CMAKE_COMMAND%"=="" set "CMAKE_COMMAND=cmake"
if "%MINGW_MAKE%"=="" set "MINGW_MAKE=mingw32-make"
if "%MINGW_BIN%"=="" set "MINGW_BIN=%QT_DIR%\..\..\Tools\mingw1310_64\bin"
set "PATH=%MINGW_BIN%;%QT_DIR%\bin;%PATH%"
set "BUILD_DIR=build\deploy-windows"
set "OUT_DIR=dist\windows"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
"%CMAKE_COMMAND%" -S . -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_MAKE_PROGRAM="%MINGW_MAKE%"
if errorlevel 1 exit /b %errorlevel%
"%CMAKE_COMMAND%" --build "%BUILD_DIR%" --parallel
if errorlevel 1 exit /b %errorlevel%
copy "%BUILD_DIR%\HabitTracker.exe" "%OUT_DIR%\"
if errorlevel 1 exit /b %errorlevel%
"%QT_DIR%\bin\windeployqt.exe" --release --compiler-runtime --sql "%OUT_DIR%\HabitTracker.exe"
if errorlevel 1 exit /b %errorlevel%
echo Windows deploy prepared at %OUT_DIR%
