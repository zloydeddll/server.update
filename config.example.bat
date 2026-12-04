rem ==== Настройки сервера ====
rem Скопируйте этот файл в config.bat (start_server.bat сделает это сам) и поправьте под себя.
rem config.bat не загружается на GitHub (.gitignore), поэтому логин и вебхук пишите только в него.

rem ---- SteamCMD и сервер ----
set "STEAMCMD=C:\steamcmd\steamcmd.exe"
rem аккаунт, на котором есть DayZ (без него моды мастерской не скачать)
set "STEAM_USER=ваш_логин_steam"
set "SERVER=C:\Program Files (x86)\Steam\steamapps\common\DayZServer"
rem 1 = при каждом рестарте обновлять и сам сервер DayZ
set "UPDATE_SERVER=0"

rem папка игры DayZ (для play_local.bat: зайти на свой сервер с модами из папки сервера)
set "DAYZ=C:\Program Files (x86)\Steam\steamapps\common\DayZ"

rem ---- Запуск ----
set "PROFILES=profiles"
set "CONFIG=serverDZ.cfg"
set "PORT=2302"
rem 1 = перезапускать сервер, если он упал или выключился по рестарту
set "AUTO_RESTART=1"

rem ---- Проверка обновлений и рестарты ----
rem Этим занимается серверный мод Server Update (папка ServerUpdate, ставится через -servermod).
rem Его настройки: <сервер>\<PROFILES>\ServerUpdate\settings.json (создаётся при первом запуске).
rem Список модов для проверки он берёт из mods.txt: start_server.bat копирует его туда сам.

rem ---- Discord ----
rem URL вебхука канала (пусто = без уведомлений): сообщение «моды обновлены» после установки.
rem Сообщение «вышло обновление, рестарт в ...» шлёт мод, его вебхук — в settings.json мода.
set "DISCORD_WEBHOOK="
set "SERVER_NAME=DayZ сервер"
