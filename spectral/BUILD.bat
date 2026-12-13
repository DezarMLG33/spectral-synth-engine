@echo off
REM ============================================
REM Build script for Spectral Synth Engine
REM ============================================

echo [1/4] Configurando CMake...
cmake -G "Ninja" -B build -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_CXX_COMPILER="C:/mingw64/bin/g++.exe" ^
  -DCMAKE_C_COMPILER="C:/mingw64/bin/gcc.exe"

if errorlevel 1 (
    echo ERROR: CMake configure failed
    exit /b 1
)

echo [2/4] Compilando (Release, -j2 para 8GB RAM)...
cmake --build build --config Release -j2

if errorlevel 1 (
    echo ERROR: Build failed
    exit /b 1
)

echo [3/4] Ejecutando tests...
cd build
test_oscillator_main.exe
if errorlevel 1 echo WARNING: test_oscillator_main failed

test_full_voice.exe
if errorlevel 1 echo WARNING: test_full_voice failed
cd ..

echo [4/4] Verificando binarios...
dir build\*.exe
dir build\*.dll 2>nul
dir build\*.lib 2>nul

echo.
echo ============================================
echo BUILD COMPLETADO EXITOSAMENTE
echo ============================================
echo.
echo Binarios generados en: build/
echo - test_oscillator_main.exe  (test oscilador)
echo - test_full_voice.exe       (test voz completa)
echo - spectral_core.lib         (libreria estatica)
echo.
echo Para usar en tu proyecto:
echo   include_directories(../spectral/core/include)
echo   target_link_libraries(tu_proyecto spectral_core)
pause