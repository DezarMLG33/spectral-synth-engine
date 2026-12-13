@echo off
set MINGW_PATH=C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin
set CMAKE_PATH=C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\cmake-4.4.4-windows-x86_64\bin
set NINJA_PATH=C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe

set PATH=%MINGW_PATH%;%CMAKE_PATH%;%NINJA_PATH%;%PATH%

echo Configuring with CMake...
%CMAKE_PATH%\cmake.exe -G "Ninja" -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="%MINGW_PATH%\g++.exe" -DCMAKE_C_COMPILER="%MINGW_PATH%\gcc.exe"

if errorlevel 1 (
    echo ERROR: CMake configure failed
    exit /b 1
)

echo Configure successful!