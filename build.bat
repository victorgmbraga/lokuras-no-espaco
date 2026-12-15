@echo off
rem Build do jogo (SDL 1.2, MinGW i686 + msvcrt)
rem SDL 1.2 (headers e libs) versionado em lib\; nao e preciso instalar o SDL.
rem O compilador MinGW e resolvido em cascata:
rem   1) variavel de ambiente MINGW (pasta bin), se definida
rem      ex.: set "MINGW=C:\caminho\para\o\seu\mingw32\bin"
rem   2) tools\mingw32\bin (MinGW baixado pelo proprio build.bat)
rem   3) g++ no PATH
rem   4) auto-bootstrap via tools\setup-mingw.ps1 (baixa o winlibs i686)
rem Defina NO_PAUSE=1 para nao aguardar tecla ao final (usado pelo run.bat).
rem Saida: exit 0 = build ok | exit 1 = falha.
setlocal EnableExtensions
cd /d "%~dp0"

set "GXX="
if defined MINGW if exist "%MINGW%\g++.exe" set "GXX=%MINGW%\g++.exe"
if not defined GXX if exist "tools\mingw32\bin\g++.exe" set "GXX=%~dp0tools\mingw32\bin\g++.exe"
if not defined GXX for /f "delims=" %%i in ('where g++ 2^>nul') do if not defined GXX set "GXX=%%i"

if not defined GXX goto :bootstrap
goto :compilar

:bootstrap
echo.
echo MinGW (g++) nao encontrado no sistema. Iniciando configuracao automatica...
powershell -NoProfile -ExecutionPolicy Bypass -File "tools\setup-mingw.ps1"
if exist "tools\mingw32\bin\g++.exe" set "GXX=%~dp0tools\mingw32\bin\g++.exe"
if defined GXX goto :compilar
echo.
echo Nao foi possivel configurar o MinGW automaticamente.
echo Baixe manualmente em:
echo   https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.2.0posix-14.0.0-msvcrt-r2
echo   (winlibs-i686-posix-dwarf-gcc-16.2.0-mingw-w64msvcrt-14.0.0-r2.zip)
echo Extraia o zip e coloque a pasta "mingw32" em tools\ (ou defina a variavel de ambiente MINGW).
echo.
if not defined NO_PAUSE pause
exit /b 1

:compilar
if not exist bin mkdir bin

"%GXX%" -std=gnu++11 -O2 -Wall -Wextra -Dmain=SDL_main ^
  -I"lib\include" -I"lib\include\SDL" -I"src" ^
  src\AccObject.cpp src\Animation.cpp src\Audio.cpp src\Camera.cpp src\Earth.cpp src\Expedition.cpp src\Technology.cpp src\StateGamePursuit.cpp src\StateGameCinema.cpp src\Encounters.cpp src\FlightLog.cpp src\PilotPanel.cpp ^
  src\FleetDirector.cpp src\FlightEffects.cpp src\FlightRadio.cpp src\FloatingTextPool.cpp src\FollowerObject.cpp ^
  src\GameObject.cpp src\HUD.cpp src\InputManager.cpp src\main.cpp ^
  src\Moon.cpp src\Planet.cpp src\PlanetRed.cpp src\ProjectileSystem.cpp src\SDLBase.cpp src\SpaceArt.cpp ^
  src\Sprite.cpp src\StateGame.cpp src\StateGameJourney.cpp src\StateGameBeam.cpp src\StateGameMission.cpp src\StateManager.cpp src\StateMenu.cpp src\StateMenuHangar.cpp ^
  src\StateWinLose.cpp src\Text.cpp src\TileMap.cpp src\TileSet.cpp src\Timer.cpp src\Turret.cpp src\WorldGen.cpp ^
  -o bin\game.exe ^
  -mwindows -L"lib\lib" -lmingw32 -lSDLmain -lSDL_gfx -lSDL_image -lSDL_ttf -lSDL_mixer -lSDL ^
  -static-libgcc -static-libstdc++

set "STATUS=%ERRORLEVEL%"
if %STATUS% EQU 0 (
  echo Build OK: bin\game.exe
) else (
  echo Build FALHOU com erro %STATUS%
)
if not defined NO_PAUSE pause
exit /b %STATUS%
