@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "CXX=g++"
if exist "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" (
    set "CXX=C:\Program Files\CodeBlocks\MinGW\bin\g++.exe"
)

set "SOURCES=src\main.cpp src\AudioSystem.cpp src\LevelData.cpp src\GameRenderer.cpp src\raylib_compat.cpp"

echo [1/1] Mengompilasi PCB Circuit Runner (Raylib)...
"%CXX%" -std=c++17 -O2 -Wall -Wextra -static -mwindows -static-libgcc -static-libstdc++ -Iinclude %SOURCES% -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -o PCB_Circuit_Runner_Raylib.exe
if errorlevel 1 (
    echo Kompilasi gagal!
    exit /b 1
)

echo Kompilasi berhasil: PCB_Circuit_Runner_Raylib.exe
endlocal
