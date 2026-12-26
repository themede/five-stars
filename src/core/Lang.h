// =============================================================================
//  Lang.h - the game in English and in Russian.
//
//  The text in the code stays as it was written: the menus in Russian, what is
//  on screen during play in English. DevUI passes every string it draws or
//  measures through tr(), which looks the whole string up in the table that
//  leads to the language in use. A string that is in no table is drawn as is.
//
//  Three things keep the tables short. A number is written #, so "72 мм" and
//  "3 мм" are one line. Parts divided by two or more spaces are looked up one
//  by one, so "F  get in" needs only "get in". And nothing has to be marked in
//  the code: a new string needs a line here, and tests/lang_coverage.js names
//  the ones that have none.
//
//  Header only, for the reason given in KeyMap.h.
// =============================================================================
#pragma once
#include <string>
#include <string_view>
#include <unordered_map>

namespace pm {

enum class Lang { English = 0, Russian = 1 };
inline Lang& language() { static Lang l = Lang::Russian; return l; }

struct LangPair { const wchar_t* from; const wchar_t* to; };

// Russian in the code, for a player who reads English.
inline constexpr LangPair kToEnglish[] = {
    { L"Пауза", L"Pause" },
    { L"Управление", L"Controls" },
    { L"Настройки", L"Settings" },
    { L"Низкое", L"Low" },
    { L"Среднее", L"Medium" },
    { L"Высокое", L"High" },
    { L"Ультра", L"Ultra" },
    { L"Не удалось сохранить: нет доступа к папке игры", L"Could not save: the game folder is not writable" },
    { L"Клавиша осталась прежней", L"The key was left as it was" },
    { L"Эта клавиша занята игрой, выберите другую", L"The game needs that key, pick another" },
    { L"Сохранено", L"Saved" },
    { L"Игра по сети: мир не останавливается", L"Online: the world does not stop" },
    { L"Мир на паузе", L"The world is paused" },
    { L"Нажмите клавишу или кнопку мыши. Esc — отмена", L"Press a key or a mouse button. Esc to cancel" },
    { L"Продолжить", L"Continue" },
    { L"Сохранить игру", L"Save game" },
    { L"Игра сохранена", L"Game saved" },
    { L"Выйти из игры", L"Quit game" },
    { L"Выйти из игры и из сети", L"Leave the city and quit" },
    { L"Мышь", L"Mouse" },
    { L"Скорость", L"Speed" },
    { L"Перевернуть вверх-вниз", L"Invert up and down" },
    { L"нажмите…", L"press…" },
    { L"Сейчас стоят обычные клавиши", L"These are the default keys" },
    { L"Вернуть обычные клавиши", L"Restore the default keys" },
    { L"Обычные клавиши возвращены", L"Default keys restored" },
    { L"Картинка", L"Picture" },
    { L"Звук", L"Sound" },
    { L"Громкость", L"Volume" },
    { L"Язык", L"Language" },
    { L"Картинка и звук: до выхода. Насовсем их меняют в лаунчере.", L"Picture and sound last until you quit. The launcher keeps them." },
    { L"Движение", L"Movement" },
    { L"Действия", L"Actions" },
    { L"Бой", L"Combat" },
    { L"Телефон и город", L"Phone and city" },
    { L"Вперёд, газ", L"Forward, throttle" },
    { L"Назад, тормоз", L"Back, brake" },
    { L"Влево", L"Left" },
    { L"Вправо", L"Right" },
    { L"Бежать", L"Run" },
    { L"Идти шагом, нырнуть", L"Walk slowly, dive" },
    { L"Прыжок, ручной тормоз", L"Jump, handbrake" },
    { L"Присесть, следующее радио", L"Crouch, next station" },
    { L"Сесть в машину, выйти", L"Get in or out of a car" },
    { L"Вид из салона, сменить машину", L"Cabin view, change car" },
    { L"Починить машину", L"Repair the car" },
    { L"Предыдущее радио", L"Previous station" },
    { L"Говорить, действие", L"Talk, use" },
    { L"Второй ответ в разговоре", L"Second reply" },
    { L"Выбор персонажа", L"Choose character" },
    { L"Стрелять, ударить", L"Shoot, punch" },
    { L"Целиться, блок", L"Aim, block" },
    { L"Перезарядить", L"Reload" },
    { L"Режим огня", L"Fire mode" },
    { L"Убрать или достать оружие", L"Holster or draw" },
    { L"Пистолет", L"Pistol" },
    { L"Пистолет-пулемёт", L"Submachine gun" },
    { L"Автомат", L"Assault rifle" },
    { L"Дробовик", L"Shotgun" },
    { L"Снайперская винтовка", L"Sniper rifle" },
    { L"Гранатомёт", L"Grenade launcher" },
    { L"Телефон", L"Phone" },
    { L"Позвонить", L"Dial" },
    { L"Такси: позвать, сесть, оплатить", L"Taxi: hail, get in, pay" },
    { L"Такси: сразу на место", L"Taxi: skip the ride" },
    { L"Такси: куда ехать", L"Taxi: destination" },
    { L"Гараж", L"Garage" },
    { L"Мини-карта", L"Minimap" },
    { L"Дойти до машины", L"Walk to the car" },
    { L"Левая кнопка", L"Left button" },
    { L"Правая кнопка", L"Right button" },
    { L"Колёсико", L"Wheel button" },
    { L"Мышь #", L"Mouse #" },
    { L"Пробел", L"Space" },
    { L"Вверх", L"Up" },
    { L"Вниз", L"Down" },
    { L"Клавиша #", L"Key #" },
    { L"Погода", L"Weather" },
    { L"Время", L"Time" },
    { L"Мир", L"World" },
    { L"Графика", L"Graphics" },
    { L"Отладка", L"Debug" },
    { L"Ясно", L"Clear" },
    { L"Облачно", L"Cloudy" },
    { L"Пасмурно", L"Overcast" },
    { L"Туман", L"Fog" },
    { L"Дождь", L"Rain" },
    { L"Гроза", L"Storm" },
    { L"Снег", L"Snow" },
    { L"Метель", L"Blizzard" },
    { L"Без кривой", L"No curve" },
    { L"Рассвет", L"Dawn" },
    { L"Полдень", L"Noon" },
    { L"Закат", L"Sunset" },
    { L"Ночь", L"Night" },
    { L"Переход", L"Transition" },
    { L"завершён", L"done" },
    { L"Менять погоду самой", L"Change by itself" },
    { L"Ударить молнией", L"Strike lightning" },
    { L"Настройка", L"Tuning" },
    { L"Сдвиг температуры", L"Temperature shift" },
    { L"Откуда ветер", L"Wind from" },
    { L"Сила ветра", L"Wind strength" },
    { L"Скорость накопления", L"Build-up speed" },
    { L"Сейчас", L"Now" },
    { L"Воздух", L"Air" },
    { L"Ветер", L"Wind" },
    { L"# м/с", L"# m/s" },
    { L"Осадки", L"Precipitation" },
    { L"# мм/ч", L"# mm/h" },
    { L"Влага", L"Wetness" },
    { L"#%, # мм", L"#%, # mm" },
    { L"Лужи", L"Puddles" },
    { L"# мм", L"# mm" },
    { L"Сцепление", L"Grip" },
    { L"Свежесть снега", L"Snow freshness" },
    { L"Плотность снега", L"Snow density" },
    { L"# кг/м³", L"# kg/m³" },
    { L"Частиц", L"Particles" },
    { L"Тело и огонь", L"Body and fire" },
    { L"Ядро тела", L"Core" },
    { L"Кожа", L"Skin" },
    { L"Горит клеток", L"Cells burning" },
    { L"Жар у тела", L"Heat nearby" },
    { L"Время суток", L"Time of day" },
    { L"Час", L"Hour" },
    { L"Ход часов", L"Clock" },
    { L"Часы идут", L"Clock runs" },
    { L"сутки за # с", L"a day in # s" },
    { L"Небо", L"Sky" },
    { L"Солнце", L"Sun" },
    { L"+#° над горизонтом", L"+#° above horizon" },
    { L"-#° над горизонтом", L"-#° above horizon" },
    { L"Луна", L"Moon" },
    { L"Дневной свет", L"Daylight" },
    { L"день", L"day" },
    { L"ночь, горят лампы", L"night, lamps on" },
    { L"сумерки", L"twilight" },
    { L"Машина", L"Car" },
    { L"Починить", L"Repair" },
    { L"Сменить", L"Change" },
    { L"# км/ч", L"# km/h" },
    { L"Обороты", L"Revs" },
    { L"Передача", L"Gear" },
    { L"Помощники", L"Assists" },
    { L"не вмешиваются", L"idle" },
    { L"Касаний", L"Contacts" },
    { L"#, скользит #", L"#, sliding #" },
    { L"Ударов", L"Impacts" },
    { L"Город", L"City" },
    { L"Людей", L"People" },
    { L"Машин", L"Cars" },
    { L"#, # км/ч", L"#, # km/h" },
    { L"трафик выключен", L"traffic is off" },
    { L"Стоят / разбиты", L"Stopped / wrecked" },
    { L"Обломков", L"Debris" },
    { L"Демо-автопилот", L"Demo autopilot" },
    { L"Онлайн", L"Online" },
    { L"Состояние", L"Status" },
    { L"В городе", L"In the city" },
    { L"#, вы хост", L"#, you host" },
    { L"Игроки", L"Players" },
    { L"вы играете один", L"playing alone" },
    { L"Открыть город", L"Open a city" },
    { L"Найти в сети", L"Find on LAN" },
    { L"Выйти из города", L"Leave the city" },
    { L"Море", L"Sea" },
    { L"Высота волн", L"Wave height" },
    { L"# м", L"# m" },
    { L"Разогнано ветром", L"Raised by wind" },
    { L"Уровень", L"Level" },
    { L"Брызг", L"Spray" },
    { L"Качество", L"Quality" },
    { L"Эффекты", L"Effects" },
    { L"Свечение", L"Bloom" },
    { L"Сила свечения", L"Bloom strength" },
    { L"Сглаживание TAA", L"TAA smoothing" },
    { L"Отражения SSR", L"SSR reflections" },
    { L"Затенение AO", L"AO shading" },
    { L"Тени от ламп", L"Lamp shadows" },
    { L"Глубина резкости", L"Depth of field" },
    { L"Смаз движения", L"Motion blur" },
    { L"Сила смаза", L"Blur strength" },
    { L"Камера и цвет", L"Camera and colour" },
    { L"Автоэкспозиция", L"Auto exposure" },
    { L"Поправка", L"Compensation" },
    { L"Экспозиция", L"Exposure" },
    { L"Контраст", L"Contrast" },
    { L"Насыщенность", L"Saturation" },
    { L"Зерно", L"Grain" },
    { L"Вернуть картинку как при запуске", L"Restore the picture from the start" },
    { L"Измерено", L"Measured" },
    { L"Сцена", L"Scene" },
    { L"Замер", L"Metered" },
    { L"Пересборок окружения", L"Sky rebuilds" },
    { L"Пик блоков Vulkan", L"Vulkan block peak" },
    { L"# МиБ", L"# MiB" },
    { L"Видеопамять", L"Video memory" },
    { L"# из # МиБ", L"# of # MiB" },
    { L"Производительность", L"Performance" },
    { L"# мс", L"# ms" },
    { L"Время кадра", L"Frame time" },
    { L"Кадров в секунду", L"Frames per second" },
    { L"Худший кадр", L"Worst frame" },
    { L"Показать поверх", L"Show on top" },
    { L"Скелет", L"Skeleton" },
    { L"IK, следы, граф дорог", L"IK, footsteps, road graph" },
    { L"Сетка моделей", L"Wireframe" },
    { L"Сброс", L"Reset" },
    { L"Снимок", L"Photo" },
    { L"Шейдеры", L"Shaders" },
    { L"ПЕРСОНАЖ", L"CHARACTER" },
    { L"Женщина", L"Woman" },
    { L"Мужчина", L"Man" },
    { L"Выбрать", L"Choose" },
    { L"Назад", L"Back" },
    { L"Модель недоступна", L"Model unavailable" },
};

// English in the code, for a player who reads Russian.
inline constexpr LangPair kToRussian[] = {
    { L"get in", L"сесть в машину" },
    { L"talk", L"поговорить" },
    { L"reply", L"ответить" },
    { L"continue", L"дальше" },
    { L"skip", L"пропустить" },
    { L"treatment $#", L"лечение $#" },
    { L"need $#", L"нужно $#" },
    { L"CITY HOSPITAL", L"ГОРОДСКАЯ БОЛЬНИЦА" },
    { L"bill", L"счёт" },
    { L"WASTED", L"ПОГИБ" },
    { L"BUSTED", L"ЗАДЕРЖАН" },
    { L"WANTED", L"РОЗЫСК" },
    { L"LOSING THEM", L"ОТРЫВАЕТЕСЬ" },
    { L"SEARCHING", L"ВАС ИЩУТ" },
    { L"RELOAD", L"ПЕРЕЗАРЯДКА" },
    { L"ONLINE #", L"В СЕТИ #" },
    { L"HOST", L"ХОСТ" },
    { L"hosting", L"город открыт" },
    { L"joining", L"подключение" },
    { L"browsing", L"поиск города" },
    { L"online", L"в сети" },
    { L"failed", L"не удалось" },
    { L"dmg #%", L"урон #%" },
    { L"garage #/#", L"гараж #/#" },
    { L"store", L"поставить" },
    { L"take", L"забрать" },
    { L"away", L"далеко" },
    { L"too fast", L"слишком быстро" },
    { L"not seated", L"вы не в машине" },
    { L"full", L"полон" },
    { L"empty", L"пуст" },
    { L"need car", L"нужна машина" },
    { L"need foot", L"выйдите из машины" },
    { L"phone", L"телефон" },
    { L"calling", L"звоним" },
    { L"incoming", L"звонит" },
    { L"on call", L"на связи" },
    { L"refused", L"не отвечает" },
    { L"Marina", L"Марина" },
    { L"Reuben", L"Рубен" },
    { L"Counsel", L"Адвокат" },
    { L"radio off", L"радио выключено" },
    { L"NEWS", L"НОВОСТИ" },
    { L"police looking for a suspect", L"полиция ищет подозреваемого" },
    { L"armed suspect, avoid the area", L"вооружённый подозреваемый, избегайте района" },
    { L"citywide search underway", L"поиски идут по всему городу" },
    { L"armed and dangerous, all units", L"вооружён и опасен, всем постам" },
    { L"stay indoors, city locked down", L"не выходите из дома, город перекрыт" },
    { L"we interrupt this broadcast", L"мы прерываем передачу" },
    { L"mugging nearby", L"рядом ограбление" },
    { L"crash nearby", L"рядом авария" },
    { L"race nearby", L"рядом гонка" },
    { L"brawl nearby", L"рядом драка" },
    { L"mugging - step in", L"ограбление: вмешайтесь" },
    { L"crash - step in", L"авария: вмешайтесь" },
    { L"race - step in", L"гонка: вмешайтесь" },
    { L"brawl - step in", L"драка: вмешайтесь" },
    { L"mugging - paid $#", L"ограбление: получено $#" },
    { L"crash - paid $#", L"авария: получено $#" },
    { L"race - paid $#", L"гонка: получено $#" },
    { L"brawl - paid $#", L"драка: получено $#" },
    { L"Times Square", L"Таймс-сквер" },
    { L"New York", L"Нью-Йорк" },
    { L"Washington Square", L"Вашингтон-сквер" },
    { L"Choose where to start", L"Выберите, где начать" },
    { L"Your server on the local network", L"Ваш сервер в локальной сети" },
    { L"Joining a server", L"Вход на сервер" },
    { L"The big district: avenues, highways, the river and the bridge", L"Большой район: авеню, шоссе, река и мост" },
    { L"M opens the map", L"M открывает карту" },
    { L"Eight bright blocks around the square", L"Восемь ярких кварталов вокруг площади" },
    { L"The park, brownstones and the beach", L"Парк, старые дома и пляж" },
    { L"Continue", L"Продолжить" },
    { L"No saved game yet", L"Сохранений пока нет" },
    { L"New York, #:#", L"Нью-Йорк, #:#" },
    { L"Times Square, #:#", L"Таймс-сквер, #:#" },
    { L"Washington Square, #:#", L"Вашингтон-сквер, #:#" },
    { L"Character", L"Персонаж" },
    { L"Man", L"Мужчина" },
    { L"Woman", L"Женщина" },
    { L"Time", L"Время" },
    { L"Morning", L"Утро" },
    { L"Day", L"День" },
    { L"Evening", L"Вечер" },
    { L"Night", L"Ночь" },
    { L"Weather", L"Погода" },
    { L"As it comes", L"Как пойдёт" },
    { L"Clear", L"Ясно" },
    { L"Cloudy", L"Облачно" },
    { L"Overcast", L"Пасмурно" },
    { L"Fog", L"Туман" },
    { L"Rain", L"Дождь" },
    { L"Storm", L"Гроза" },
    { L"Snow", L"Снег" },
    { L"Blizzard", L"Метель" },
    { L"Arrows or mouse: choose      Enter: start      Esc: quit", L"Стрелки или мышь: выбор      Enter: начать      Esc: выход" },
    { L"the city is full", L"на сервере нет мест" },
    { L"join timed out", L"сервер не ответил" },
    { L"host left", L"хозяин закрыл сервер" },
    { L"host silent", L"сервер перестал отвечать" },
    { L"could not bind port", L"порт сервера занят" },
    { L"Duffy Square", L"Даффи-сквер" },
    { L"Theatre District", L"Театральный квартал" },
    { L"Washington Square Park", L"Парк Вашингтон-сквер" },
    { L"hail taxi", L"позвать такси" },
    { L"cab approaching", L"такси едет" },
    { L"pay $#", L"оплатить $#" },
    { L"refused: no cab", L"отказ: нет машин" },
    { L"refused: too hot", L"отказ: вас ищет полиция" },
    { L"refused: broke", L"отказ: нет денег" },
    { L"refused: no dest", L"отказ: некуда ехать" },
    { L"refused: busy", L"отказ: занято" },
    { L"single", L"одиночный" },
    { L"burst", L"очередь" },
    { L"auto", L"автомат" },
    { L"Broadway Gardens", L"Бродвей-гарденс" },
    { L"ad: City Air", L"реклама: City Air" },
    { L"ad: Bolt Cola", L"реклама: Bolt Cola" },
    { L"ad: Hardware Row", L"реклама: Hardware Row" },
    { L"ad: Long Haul Co", L"реклама: Long Haul Co" },
    { L"ad: Night Market", L"реклама: Night Market" },
    { L"ad: Fried Bird", L"реклама: Fried Bird" },
    { L"ad: Stacked Sandwich", L"реклама: Stacked Sandwich" },
    { L"Open Line: traffic", L"Открытая линия: пробки" },
    { L"Open Line: the mayor", L"Открытая линия: мэр" },
    { L"Weather on the #s", L"Погода на #-й минуте" },
    { L"Greenwich Village", L"Гринвич-Виллидж" },
    { L"Waverly Place", L"Уэверли-плейс" },
    { L"West #th Street", L"Западная #-я улица" },
    { L"Bleecker Street", L"Бликер-стрит" },
    { L"MacDougal Street", L"Макдугал-стрит" },
    { L"University Place", L"Юниверсити-плейс" },
    { L"#th Avenue", L"#-я авеню" },
    { L"Broadway", L"Бродвей" },
    { L"LaGuardia Place", L"Лагуардия-плейс" },
    { L"Voice", L"Голос" },
    { L"You there. This street is live - cars, weather, the lot.", L"Эй, вы. Улица живая: машины, погода, всё по-настоящему." },
    { L"I can point you at a car, or you can just walk.", L"Могу показать машину, а можно просто пройтись." },
    { L"What do you want?", L"Чего хотите?" },
    { L"I'll walk.", L"Пройдусь." },
    { L"Where is the car?", L"Где машина?" },
    { L"The parked car is beside you. F gets in, V swaps the kind.", L"Машина стоит рядом с вами. Подойдите к двери и садитесь." },
};

namespace langdetail {
using Table = std::unordered_map<std::wstring_view, const wchar_t*>;
template <size_t N> Table table(const LangPair (&pairs)[N]) {
    Table t;
    for (const LangPair& p : pairs) t.emplace(p.from, p.to);
    return t;
}
inline const Table& current() {
    static const Table english = table(kToEnglish), russian = table(kToRussian);
    return language() == Lang::English ? english : russian;
}
inline bool digit(wchar_t c) { return c >= L'0' && c <= L'9'; }

// One part of a string: as it is, or with its numbers taken out and put back.
inline bool part(std::wstring_view s, std::wstring& out) {
    const Table& t = current();
    if (const auto it = t.find(s); it != t.end()) { out += it->second; return true; }
    std::wstring shape;
    std::wstring_view number[4];
    int n = 0;
    for (size_t i = 0; i < s.size();) {
        if (!digit(s[i])) { shape += s[i++]; continue; }
        size_t j = i;
        while (j < s.size() && (digit(s[j]) || (s[j] == L'.' && j + 1 < s.size() && digit(s[j + 1])))) ++j;
        if (n == 4) return false;
        number[n++] = s.substr(i, j - i);
        shape += L'#';
        i = j;
    }
    if (n == 0) return false;
    const auto it = t.find(shape);
    if (it == t.end()) return false;
    int k = 0;
    for (const wchar_t* p = it->second; *p; ++p) {
        if (*p == L'#' && k < n) out += number[k++];
        else out += *p;
    }
    return true;
}
} // namespace langdetail

// `room` holds the answer when it is not `s` itself.
inline const wchar_t* tr(const wchar_t* s, std::wstring& room) {
    if (!s || !*s) return s;
    const std::wstring_view all(s);
    room.clear();
    if (langdetail::part(all, room)) return room.c_str();
    room.clear();
    bool any = false;
    for (size_t i = 0; i < all.size();) {
        size_t gap = all.find(L"  ", i);
        if (gap == i) { while (i < all.size() && all[i] == L' ') room += all[i++]; continue; }
        if (gap == std::wstring_view::npos) { if (i == 0) return s; gap = all.size(); }
        const std::wstring_view one = all.substr(i, gap - i);
        if (langdetail::part(one, room)) any = true;
        else room.append(one);
        i = gap;
    }
    return any ? room.c_str() : s;
}
inline std::wstring tr(const std::wstring& s) { std::wstring room; return tr(s.c_str(), room); }

} // namespace pm
