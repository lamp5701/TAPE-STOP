@echo off
echo ============================================
echo  Compilando Tape Stop (VST3)
echo  By: M32 Producciones
echo ============================================

cmake -B build -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo Error configurando CMake. Asegurate de tener Visual Studio 2022 y CMake instalados.
    pause
    exit /b 1
)

cmake --build build --config Release --target TapeStop_VST3
if %errorlevel% neq 0 (
    echo Error al compilar el plugin VST3.
    pause
    exit /b 1
)

echo.
echo Listo! El archivo VST3 se genero en:
echo build\TapeStop_artefacts\Release\VST3\Tape Stop.vst3
echo Copia esa carpeta a: C:\Program Files\Common Files\VST3\
pause
