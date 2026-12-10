@echo off
setlocal

:: Ir a la carpeta donde esta este .bat (sirve incluso al arrastrar un .liac encima)
cd /d "%~dp0"

set PATH=C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\mingw1310_64\bin;%PATH%

:: Si se paso un archivo por argumento o drag & drop, usarlo; si no, usar programa.liac
if "%~1"=="" (
    set "ARCHIVO=%~dp0programa.liac"
) else (
    set "ARCHIVO=%~1"
)

if not exist "%ARCHIVO%" (
    echo [ERROR] No se encontro el archivo: "%ARCHIVO%"
    echo.
    echo Uso:
    echo   - Doble clic para ejecutar "programa.liac"
    echo   - O arrastra cualquier archivo .liac sobre este .bat
    echo   - O desde consola: ejecutar_liac.bat ruta\archivo.liac
    echo.
    pause
    exit /b 1
)

:: Compilar lia_vm.exe automaticamente si aun no existe
if not exist "build\lia_vm.exe" (
    echo Compilando Maquina Virtual lia_vm.exe...
    if not exist "build" mkdir build
    g++ -std=c++17 -Isrc vm/main_vm.cpp src/BytecodeVM.cpp -o build\lia_vm.exe
    if errorlevel 1 (
        echo [ERROR] No se pudo compilar build\lia_vm.exe
        pause
        exit /b 1
    )
    echo.
)

echo ============================================
echo  Ejecutando en LIA VM: %ARCHIVO%
echo ============================================
echo.

"build\lia_vm.exe" "%ARCHIVO%"

echo.
pause
