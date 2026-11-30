@echo off
rem ==== Обновить моды и запустить сервер DayZ ====
rem -mod= и -servermod= собираются из mods.txt сами (в том же порядке).
rem Обновления модов, пока сервер работает, отслеживает серверный мод Server Update:
rem он предупреждает игроков и выключает сервер, а этот батник скачивает новые версии
rem и запускает сервер снова.
setlocal enabledelayedexpansion
chcp 65001 >nul

if not exist "%~dp0config.bat" (
  copy "%~dp0config.example.bat" "%~dp0config.bat" >nul
  echo Создан config.bat. Откройте его, впишите свои настройки и запустите снова.
  pause
  exit /b 1
)
call "%~dp0config.bat"

rem папка профиля сервера (PROFILES может быть и полным путём)
set "PROFDIR=%SERVER%\%PROFILES%"
if "%PROFILES:~1,1%"==":" set "PROFDIR=%PROFILES%"

:start
call "%~dp0update_mods.bat"

rem третье слово "server" в строке mods.txt = серверный мод (-servermod, игрокам качать не нужно)
set "MODS="
set "SMODS="
for /f "usebackq eol=# tokens=1,2,3" %%A in ("%~dp0mods.txt") do (
  if /i "%%C"=="server" (
    if defined SMODS (set "SMODS=!SMODS!;%%B") else (set "SMODS=%%B")
  ) else (
    if defined MODS (set "MODS=!MODS!;%%B") else (set "MODS=%%B")
  )
)

rem список модов для Server Update: какие моды проверять на обновления
if not exist "%PROFDIR%\ServerUpdate" mkdir "%PROFDIR%\ServerUpdate"
copy /y "%~dp0mods.txt" "%PROFDIR%\ServerUpdate\mods.txt" >nul

set "SMODARG="
if defined SMODS set "SMODARG="-servermod=!SMODS!""

echo === Запуск сервера: -mod=!MODS! -servermod=!SMODS! ===
cd /d "%SERVER%"
start /wait "" DayZServer_x64.exe -config=%CONFIG% -port=%PORT% -profiles=%PROFILES% "-mod=!MODS!" !SMODARG! -dologs -adminlog -netlog -freezecheck

if "%AUTO_RESTART%"=="1" (
  echo Сервер остановлен, перезапуск через 10 секунд... ^(Ctrl+C — отмена^)
  timeout /t 10
  goto start
)
endlocal
