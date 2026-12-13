# Instalación de herramientas de compilación para Spectral Synth Engine
# Ejecutar como Administrador

Write-Host "=== Instalando herramientas de compilación ===" -ForegroundColor Cyan

# 1. MinGW-w64 (GCC 16.2) via WinGet
Write-Host "Instalando MinGW-w64..." -ForegroundColor Yellow
winget install --id=BrechtSanders.WinLibs.POSIX.UCRT --source=winget --accept-source-agreements --accept-package-agreements

# 2. CMake via WinGet
Write-Host "Instalando CMake..." -ForegroundColor Yellow
winget install --id=Kitware.CMake --source=winget --accept-source-agreements --accept-package-agreements

# 3. Ninja via WinGet
Write-Host "Instalando Ninja..." -ForegroundColor Yellow
winget install --id=Ninja-build.Ninja --source=winget --accept-source-agreements --accept-package-agreements

# 4. Actualizar PATH en la sesión actual
$env:PATH += ";C:\mingw64\bin;C:\Program Files\CMake\bin;C:\Program Files\Ninja"

Write-Host "=== Verificando instalaciones ===" -ForegroundColor Cyan
gcc --version
cmake --version
ninja --version

Write-Host "¡Listo! Reinicia la terminal para que el PATH se actualice." -ForegroundColor Green