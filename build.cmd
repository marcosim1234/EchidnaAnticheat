@echo off
setlocal enabledelayedexpansion

title Compilando Echidna Anticheat C++

echo ===================================================
echo        COMPILADOR ECHIDNA CLIENT ANTICHEAT         
echo ===================================================
echo.

set "ROOT_DIR=%~dp0"
cd /d "%ROOT_DIR%"

where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake no se encuentra instalado o no esta en el PATH.
    echo Por favor instala CMake o anadelo a las variables de entorno.
    goto :error
)

echo [1/3] Configurando proyecto con CMake...
cmake -B build -S .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Fallo al configurar CMake.
    goto :error
)

echo.
echo [2/3] Compilando ejecutable en modo Release...
cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Fallo en la compilacion de C++.
    goto :error
)

echo.
echo [3/3] Actualizando ejecutable en la raiz...
if exist "build\Release\EchidnaAnticheat.exe" (
    copy /y "build\Release\EchidnaAnticheat.exe" "EchidnaAnticheat.exe" >nul
) else if exist "build\EchidnaAnticheat.exe" (
    copy /y "build\EchidnaAnticheat.exe" "EchidnaAnticheat.exe" >nul
) else (
    echo [ADVERTENCIA] No se encontro el ejecutable en build\Release\ o build\.
)

echo.
echo ===================================================
echo  [EXITO] Compilacion completada: EchidnaAnticheat.exe
echo ===================================================
echo.
pause
exit /b 0

:error
echo.
echo ===================================================
echo  [ERROR] La compilacion ha fallado. Revisa los errores.
echo ===================================================
echo.
pause
exit /b 1
