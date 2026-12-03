@echo off
rem Launch vid_flip.elf in the Flycast emulator (C:\flycast\flycast.exe).
setlocal
set FLYCAST=C:\flycast\flycast.exe
if not exist "%~dp0vid_flip.elf" (
    echo vid_flip.elf not found. Run build.bat first.
    exit /b 1
)
start "" "%FLYCAST%" "%~dp0vid_flip.elf"
