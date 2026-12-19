@echo off
cd /d "%~dp0.."
if exist tmp\w64devkit\bin\gcc.exe set "PATH=%CD%\tmp\w64devkit\bin;%PATH%"
set "FLAGS=-std=c11 -O2 -Wall -Wextra -Iinclude"
set "CORE=src/simulation.c src/theorie.c src/exponentielle.c"
gcc %FLAGS% src/main.c %CORE% -o simulateur-cli.exe -lm || exit /b 1
windres interface/logo.rc -o interface/logo.o || exit /b 1
gcc %FLAGS% -municode -mwindows interface/filelab.c interface/logo.o %CORE% -o simulateur.exe -lgdi32 -lshell32 -lm || exit /b 1
del interface\logo.o
gcc %FLAGS% tests/tests.c %CORE% -o verification.exe -lm || exit /b 1
.\verification.exe
