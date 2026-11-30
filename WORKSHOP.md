# Публикация Server Update в Мастерской Steam

Картинка для превью: `workshop/preview.jpg` (1024×1024, ~170 КБ; лимит Steam — 1 МБ).
Перегенерировать её: `python3 workshop/make_preview.py serverupdate workshop` (нужен Pillow).

## 1. Сборка PBO

DayZ Tools → **Addon Builder**:
- **Addon source directory**: папка `ServerUpdate` из репозитория;
- **Destination directory**: например `C:\DayZMods\Upload\@ServerUpdate\Addons`;
- **Binarize** выключить, ключ не нужен. Префикс берётся из файла `$PBOPREFIX$`;
- в **Options → List of files to copy directly** дописать `;*.cpp`.

На выходе получится `ServerUpdate.pbo`.

## 2. Папка для загрузки

```
C:\DayZMods\Upload\@ServerUpdate\
    Addons\ServerUpdate.pbo   ← собранный Addon Builder'ом
    mod.cpp                   ← скопировать из ServerUpdate\mod.cpp
```
Больше в этой папке ничего быть не должно: всё, что в ней лежит, уйдёт в Мастерскую.
Мод серверный, клиенты его не загружают, поэтому подписывать его ключом **не нужно**.

## 3. Publisher

1. Steam → Библиотека → Инструменты → **DayZ Tools** → **Publisher**.
2. Заполните поля:
   - **Title**: `Server Update — auto restart on Workshop mod updates`;
   - **Description**: см. шаблон ниже;
   - **Preview image**: `workshop\preview.jpg`;
   - **Content folder**: `C:\DayZMods\Upload\@ServerUpdate`;
   - **Tags**: `Server`, `Scripts`;
   - **Visibility**: сначала **Private**: проверить, что всё скачивается, потом **Public**;
   - **Change note**: `Первая версия`.
3. Нажмите **Publish**. Steam выдаст ID предмета.
4. Впишите этот ID в `mods.txt` вместо `ID_SERVER_UPDATE` и уберите `#` в начале строки:
   ```
   3xxxxxxxxx  @ServerUpdate  server
   ```
   Тогда `update_mods.bat` будет скачивать и обновлять сам мод, а `start_server.bat` подключит его через `-servermod`.

## 4. Обновление мода

1. Пересоберите PBO и замените `Addons\ServerUpdate.pbo` в папке загрузки.
2. Publisher → выберите опубликованный предмет → **Change note** → **Publish/Update**.

## 5. Как проверить на сервере

- В `profiles\script_*.log` должна быть строка
  `[ServerUpdate] started: N mod(s) watched, check every 15 min, ...`,
  а через полминуты `[ServerUpdate] versions remembered for N mod(s)`.
- Если там `no Workshop IDs`, значит мод не нашёл список: проверьте, что сервер запущен через `start_server.bat`
  (он копирует `mods.txt` в `profiles\ServerUpdate\`), или впишите ID в `WorkshopIds` в `profiles\ServerUpdate\settings.json`.
- Быстрый тест рестарта без обновления: поставьте в `settings.json` `"RestartTimes": "ЧЧ:ММ"` на время через 15–20 минут
  (по часам сервера), перезапустите сервер и дождитесь предупреждений в чате.

## Короткое описание (Steam BBCode)

```
[b]Server Update[/b] — серверный мод: следит за обновлениями модов сервера в Мастерской и сам делает рестарт.

Раз в 15 минут спрашивает Steam, не вышла ли новая версия модов сервера. Если вышла — пишет в Discord, какой мод обновился, предупреждает игроков в чате (за 60/30/15/10/5/3/1 мин) и выключает сервер. Плановые рестарты по часам или раз в N часов.

Скачивать моды скрипты DayZ не умеют, поэтому сервер должен запускаться батником с SteamCMD (готовый — по ссылке на GitHub) или хостингом с автообновлением модов.

Установка: только на сервер, [b]-servermod=@ServerUpdate[/b]. Других модов не требует.

[hr][/hr]
[b]Server Update[/b] — server-side mod: checks the server's Workshop mods for updates every 15 min, posts the updated mods to Discord, warns players and restarts the server. Scheduled restarts too. The server must be started by a script that updates the mods (SteamCMD .bat on GitHub) or a host with Workshop auto-update. Server only: -servermod=@ServerUpdate. No dependencies.

GitHub: https://github.com/zloydeddll/server.update
Автор / Author: ZloyDed.dll
```

## Подробное описание (Steam BBCode)

```
[h1]Server Update — рестарт сервера при обновлении модов[/h1]

Серверный мод для DayZ. Вышла новая версия мода в Мастерской — игроков не пускает на сервер, пока сервер не обновится. Server Update замечает это сам и перезапускает сервер.

[h2]Что делает[/h2]
[list]
[*] раз в 15 минут сверяет моды сервера с Мастерской Steam (ключ API не нужен)
[*] если мод обновился — сообщение в Discord со списком модов и временем рестарта
[*] рестарт через 60 минут (настраивается), предупреждения в чат и всплывающие уведомления за 60/30/15/10/5/3/1 мин
[*] если плановый рестарт и так раньше — лишнего рестарта нет, мод обновится на плановом
[*] плановые рестарты: по часам сервера ("00:00, 06:00, 12:00, 18:00") и/или раз в N часов
[*] все тексты сообщений меняются в настройках
[/list]

[h2]Важно[/h2]
Скрипты DayZ не умеют скачивать файлы. Мод только выключает сервер в нужный момент, а скачивает новые версии то, что сервер запускает:
[list]
[*] батник с SteamCMD: готовый [url=https://github.com/zloydeddll/server.update]на GitHub[/url] (скачивает моды, копирует ключи, передаёт моду список модов)
[*] или хостинг с автообновлением модов Мастерской
[/list]

[h2]Установка[/h2]
[list]
[*] только на сервер: [b]-servermod=@ServerUpdate[/b], клиентам ставить не нужно
[*] настройки: profiles/ServerUpdate/settings.json (создаётся при первом запуске)
[*] список модов: WorkshopIds в settings.json ("1559212036, 1828439124") или mods.txt, который кладёт туда батник
[/list]

[h2]Settings (EN)[/h2]
WorkshopIds, CheckMinutes, UpdateRestartDelayMinutes, RestartEveryHours, RestartTimes, ScheduledRestartsByMod, WarnMinutes, ChatMessages, Notifications, MsgWarning / MsgNow / ReasonUpdate / ReasonScheduled (texts, {min} {reason} {time}), DiscordWebhook, DiscordUsername and Discord texts.

Автор: ZloyDed.dll
```
