@echo off
if not exist "build\msvc\voxpopuli.sln" (
    echo Configuring...
    cmake -B .\build
)
start "" "build\voxpopuli.sln"