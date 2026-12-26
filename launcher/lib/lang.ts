import { useEffect } from "react";

// The launcher in English and in Russian. The Russian text is the key: a string
// without a line here does not compile, and {} takes the arguments in order.
const en = {
  "Игра закрылась с ошибкой (код {}).": "The game closed with an error (code {}).",
  "Игра установлена.": "The game is installed.",
  "Повреждено файлов: {}. Нажмите «Переустановить», сохранения останутся.": "Damaged files: {}. Press “Reinstall”; your saves will stay.",
  "Все файлы на месте.": "All files are in place.",
  "Разделы": "Sections", "Играть": "Play", "Настройки": "Settings", "Файлы": "Files",
  "Свернуть": "Minimize", "Закрыть": "Close", "Скрыть": "Dismiss",
  "Город ждёт": "The city is waiting",
  "Район, персонажа и сохранение вы выберете в самой игре.": "You choose the district, the character and the save in the game itself.",
  "Играть вместе": "Play together", "Открыто серверов рядом: {}": "Servers open nearby: {}",
  "Создайте сервер или найдите чужой в своей сети": "Open a server, or find one on your network",
  "Серверы": "Servers", "Серверы в вашей сети": "Servers on your network", "Ищем серверы": "Looking for servers",
  "Пока никого. Список обновляется сам.": "Nobody yet. The list refreshes by itself.",
  "Город игрока {}": "{}'s city", "Нью-Йорк": "New York", "Таймс-сквер": "Times Square", "Вашингтон-сквер": "Washington Square",
  "{} из {} игроков": "{} of {} players", "Войти": "Join", "Входим": "Joining", "Мест нет": "Full",
  "у хозяина версия {}": "the host has version {}", "хозяин {}": "host: {}",
  "Недавние": "Recent", "сейчас не отвечает": "not answering now", "Убрать": "Remove",
  "Войти по адресу": "Join by address", "Адрес": "Address", "Его видит хозяин в своём лаунчере": "The host sees it in their launcher",
  "Свой сервер": "Your own server", "Название": "Title", "Мой город": "My city",
  "Район": "District", "Создать сервер": "Open a server",
  "Сервер работает, пока у вас открыта игра. До {} игроков, в одной сети с вами.": "The server runs while your game is open. Up to {} players, on the same network as you.",
  "Сервер открыт": "The server is open", "Сервер запускается": "The server is starting",
  "Он появится в сети, когда вы войдёте в город": "It shows up on the network once you are in the city",
  "Друзья в вашей сети видят его в списке. Если нет, пусть войдут по адресу {}": "Friends on your network see it in their list. If not, they can join by address: {}",
  "Скопировать адрес": "Copy the address", "Скопировано": "Copied", "Не получилось скопировать: {}": "Could not copy: {}",
  "Если Windows спросит про доступ к сети, разрешите: иначе к вам не войти.": "If Windows asks about network access, allow it: nobody can join otherwise.",
  "Сначала установите игру": "Install the game first", "К установке": "Go to install",
  "Сервер не отвечает. Проверьте адрес и что игра у хозяина открыта. Ещё его брандмауэр Windows мог не пустить игру в сеть.": "The server does not answer. Check the address and that the host's game is open. Their Windows firewall may also be blocking the game.",
  "На сервере нет свободных мест.": "The server has no free places.",
  "Пока игра запущена, меняйте это в её меню": "While the game is running, change this in its menu",
  "Настроено по частям в меню игры": "Set piece by piece in the game's menu", "Своё": "Custom",
  "{} из {}": "{} of {}", "Остановить": "Stop", "Игра запущена": "Game is running",
  "Ищем сборку": "Looking for the game", "Установить": "Install", "Обновить до {}": "Update to {}",
  "Все изменения": "All changes", "Для разработчика": "For developers",
  "Своя сборка": "Your own build", "Файл не найден. Выберите его заново: «Файлы», «Для разработчика».": "File not found. Choose it again under “Files”, “For developers”.",
  "Версия {}": "Version {}", "Обновление весит {}": "The update is {}", "Обновлений нет": "Up to date",
  "Не удалось проверить обновления": "Could not check for updates",
  "Скачать {}, на диске займёт {}": "{} to download, {} on disk",
  "Игра не установлена": "The game is not installed", "Нет связи с сервером. Проверьте интернет.": "No connection to the server. Check your internet.",
  "Указать сборку": "Choose a build",
  "Язык": "Language",
  "Экран": "Display", "Режим": "Mode", "Во весь экран": "Full screen", "В окне": "Window", "Размер окна": "Window size",
  "Вертикальная синхронизация": "Vertical sync", "Убирает разрывы кадра и держит частоту монитора": "Removes tearing and keeps to the monitor's rate",
  "Графика": "Graphics", "Качество": "Quality",
  "Без отражений и мягких теней: для слабых видеокарт": "No reflections or soft shadows: for weaker cards",
  "Мягкие тени в углах и глубина резкости": "Soft shadows in corners, and depth of field",
  "Отражения на мокром асфальте и тени от ламп": "Reflections on wet asphalt, and shadows from lamps",
  "Всё сразу, с самыми дальними тенями и гладкими краями": "Everything, with the farthest shadows and the smoothest edges",
  "Низкое": "Low", "Среднее": "Medium", "Высокое": "High", "Ультра": "Ultra",
  "Трассировка лучей RTX": "RTX ray tracing",
  "Недоступно: видеокарта или драйвер не умеют лучи": "Not available: the graphics card or its driver cannot trace rays",
  "Тени и отражения рисуются обычным способом": "Shadows and reflections are drawn the usual way",
  "Настоящие тени и отражения, видно и то, что за кадром": "Real shadows and reflections, off-screen things included",
  "Ещё затенение углов и отражённый свет: для мощных видеокарт": "Also shaded corners and bounced light: for powerful graphics cards",
  "Низкая": "Low",
  "Высокая": "High",
  "Выкл.": "Off",
  "Звук и игрок": "Sound and player", "Громкость": "Volume", "Имя в сети": "Online name",
  "До 15 латинских букв, цифр и _": "Up to 15 Latin letters, digits and _", "Имя Windows": "Windows name",
  "Сворачивать лаунчер во время игры": "Minimize the launcher while playing",
  "Игра удалена. Сохранения и снимки остались.": "The game is removed. Saves and screenshots stayed.",
  "Установленная игра": "Installed game", "Не установлена": "Not installed", "{} на диске": "{} on disk",
  "Проверить файлы": "Check files", "Переустановить": "Reinstall", "Да, удалить": "Yes, remove", "Оставить": "Keep", "Удалить": "Remove",
  "Папка игры": "Game folder", "Открыть": "Open", "Выбрать другую": "Choose another",
  "Сохранения и снимки экрана": "Saves and screenshots", "Что нового в {}": "What's new in {}",
  "Запускается своя сборка": "Your own build is started", "Запускается установленная игра": "The installed game is started",
  "Для разработки: укажите person.exe, и «Играть» запустит его": "For development: point to a person.exe and “Play” will start it",
  "Выбрать файл": "Choose a file", "Не использовать": "Do not use",
  "Откуда брать сборки": "Where builds come from", "Адрес manifest.json": "Address of manifest.json", "С диска": "From disk",
  "Сохранить": "Save", "Проверяем": "Checking", "Проверить": "Check",
  "Доступна версия {}. ": "Version {} is available. ", "По этому адресу сборка не найдена. ": "No build was found at this address. ", "Лаунчер {}": "Launcher {}",
  "{} ГБ": "{} GB", "{} МБ": "{} MB", "ещё {} мин": "{} min left", "ещё {} с": "{} s left",
  "Скачиваем игру": "Downloading the game", "Проверяем архив": "Checking the archive", "Распаковываем": "Unpacking", "Проверяем файлы": "Checking files",
  "Готовой сборки пока нет. Она появится здесь, когда выйдет.": "There is no build yet. It will show up here once it is out.",
  "Связь прервалась. Нажмите ещё раз: загрузка продолжится с того же места.": "The connection dropped. Press again: the download goes on from the same place.",
  "Файл пришёл повреждённым, поэтому ничего не менялось. Попробуйте ещё раз.": "The file arrived damaged, so nothing was changed. Try again.",
  "На диске не хватает места. Освободите его или выберите другую папку.": "Not enough disk space. Free some or choose another folder.",
  "Файл занят другой программой. Закройте игру и попробуйте ещё раз.": "Another program is using the file. Close the game and try again.",
  "Дождитесь, пока закончится текущая операция.": "Wait for the current operation to finish.",
  "Сначала закройте игру.": "Close the game first.", "Игра не установлена.": "The game is not installed.",
  "Не получилось запустить игру. Проверьте файлы или путь к своей сборке.": "Could not start the game. Check the files or the path to your build.",
  "В этой папке лежат чужие файлы. Выберите другую.": "This folder has other files in it. Choose another.",
  "Чтобы сменить папку, сначала удалите установленную игру.": "To change the folder, remove the installed game first.",
  "Адрес сборки записан с ошибкой.": "The build address is not valid.",
  "Адрес сборки должен начинаться с https://": "The build address must start with https://",
  "Описание сборки не читается. Проверьте её адрес.": "The build description cannot be read. Check its address.",
  "Эта сборка требует более нового лаунчера.": "This build needs a newer launcher.",
  "Проверьте адрес города: нужен вид 192.168.1.5 или 192.168.1.5:27015.": "Check the city address: it looks like 192.168.1.5 or 192.168.1.5:27015.",
  "Не получилось записать или прочитать файлы.": "Could not write or read the files.",
  "Что-то пошло не так: {}": "Something went wrong: {}",
} as const;

export type Text = keyof typeof en;
export type Language = "en" | "ru";

let now: Language = "en";
/** "" is "nobody has chosen": the language of Windows then. */
export function useLanguage(chosen: string): Language {
  now = chosen === "ru" || chosen === "en" ? chosen : navigator.language.toLowerCase().startsWith("ru") ? "ru" : "en";
  // The page is also built ahead of time, where there is no document.
  useEffect(() => { document.documentElement.lang = now; });
  return now;
}
export function t(text: Text, ...args: (string | number)[]) {
  let i = 0;
  return (now === "ru" ? text : en[text]).replace(/\{\}/g, () => String(args[i++]));
}
/** A release note may be written twice, "English | Русский". */
export function note(text: string) {
  const [english, russian] = text.split(" | ");
  return now === "ru" && russian ? russian : english;
}
export const locale = () => (now === "ru" ? "ru-RU" : "en-US");
/** 1.5 or 1,5 */
export const decimal = (s: string) => (now === "ru" ? s.replace(".", ",") : s);
