@echo off
rem ==== Зайти на свой сервер с модами из папки сервера (без лаунчера и Мастерской) ====
rem Игра берёт моды прямо из папки сервера, те же файлы, что и сервер, поэтому версии всегда совпадают.
rem Собрали мод в папку сервера -> перезапустили сервер -> запустили этот батник.
rem Серверные моды (слово server в mods.txt) игре не нужны и не грузятся.
setlocal enabledelayedexpansion
chcp 65001 >nul

if not exist "%~dp0config.bat" (
  echo [!] Нет config.bat: скопируйте config.example.bat в config.bat и впишите настройки
  pause
  exit /b 1
)
call "%~dp0config.bat"
if not defined DAYZ set "DAYZ=C:\Program Files (x86)\Steam\steamapps\common\DayZ"

if not exist "%DAYZ%\DayZ_BE.exe" (
  echo [!] Не найдена игра: %DAYZ%\DayZ_BE.exe
  echo     Впишите в config.bat строку:  set "DAYZ=папка, где лежит DayZ_BE.exe"
  pause & exit /b 1
)

set "MODS="
for /f "usebackq eol=# tokens=1,2,3" %%A in ("%~dp0mods.txt") do (
  if /i not "%%C"=="server" (
    if not exist "%SERVER%\%%B\" echo [!] нет папки %SERVER%\%%B
    if defined MODS (set "MODS=!MODS!;%SERVER%\%%B") else (set "MODS=%SERVER%\%%B")
  )
)

echo === Запуск игры: сервер 127.0.0.1:%PORT% ===
echo -mod=!MODS!
cd /d "%DAYZ%"
start "" DayZ_BE.exe -exe DayZ_x64.exe -connect=127.0.0.1 -port=%PORT% "-mod=!MODS!" -nolauncher -world=empty
endlocal
