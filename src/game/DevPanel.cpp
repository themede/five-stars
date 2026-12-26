#include "DevPanel.h"
#include "FitLife.h"
#include "../world/Weather.h"
#include "../world/Water.h"
#include "../render/Renderer.h"
#include "../render/Quality.h"
#include "../render/Lighting.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {

static const DevUI::NavItem kPages[DevPanel::kPageCount] = {
    { L"Погода",  uiicon::Weather },
    { L"Время",   uiicon::Clock   },
    { L"Мир",     uiicon::Globe   },
    { L"Графика", uiicon::Palette },
    { L"Отладка", uiicon::Pulse   },
};

// The eight presets, in the order WeatherKind declares them.
static const wchar_t* const kWeatherNames[] = {
    L"Ясно", L"Облачно", L"Пасмурно", L"Туман",
    L"Дождь", L"Гроза", L"Снег", L"Метель",
};
static const wchar_t* const kTonemapNames[] = { L"ACES", L"Hable", L"Reinhard", L"Без кривой" };
static const wchar_t* const kQualityNames[kQualityCount] = { L"Низкое", L"Среднее", L"Высокое", L"Ультра" };

static const wchar_t* const kQuickTime[] = { L"Рассвет", L"Полдень", L"Закат", L"Ночь" };
static const float kQuickHour[] = { 6.2f, 12.5f, 19.4f, 23.0f };

static void clockText(wchar_t (&out)[16], float hours) {
    const int minutes = (int)(hours * 60.0f + 0.5f) % (24 * 60);
    _snwprintf_s(out, _TRUNCATE, L"%02d:%02d", minutes / 60, minutes % 60);
}

// ---------------------------------------------------------------------------
void DevPanel::build(DevUI& ui, DevBindings& b) {
    // The graph is fed whether or not anyone is looking: a hitch that only
    // gets recorded after the panel is open is a hitch you cannot go back for.
    if (b.dt > 0.0f) {
        m_frameMs[m_frameHead] = b.dt * 1000.0f;
        m_frameHead = (m_frameHead + 1) % kHistory;
    }
    // What "reset" goes back to is the picture this run started with, flags
    // and all, not the numbers compiled into the header.
    if (!m_haveLook && b.gfx) { m_look = readLook(*b.gfx); m_haveLook = true; }
    if (!m_visible) return;

    const float s = ui.scale();
    if (m_x < 0.0f) m_x = m_y = 16.0f * s;

    // The three things worth knowing on every page.
    wchar_t status[96], clock[16];
    clockText(clock, b.timeOfDay ? *b.timeOfDay : 0.0f);
    _snwprintf_s(status, _TRUNCATE, L"%.0f fps  ·  %s  ·  %s", b.fps, clock,
                 b.weather ? kWeatherNames[(int)b.weather->kind()] : L"");

    if (!ui.beginWindow(L"", status, kPages, kPageCount, &m_tab, &m_x, &m_y, 500.0f * s, &m_scroll[m_tab]))
        b.closePanel = true;
    switch (m_tab) {
    case 0: pageWeather(ui, b); break;
    case 1: pageTime(ui, b);    break;
    case 2: pageWorld(ui, b);   break;
    case 3: pageRender(ui, b);  break;
    default: pageDebug(ui, b);  break;
    }
    ui.endWindow();
}

// ------------------------------------------------------------- weather ------
void DevPanel::pageWeather(DevUI& ui, DevBindings& b) {
    if (!b.weather) return;
    Weather& wx = *b.weather;

    ui.beginCard(L"Погода", uiicon::Weather);
    ui.keyHint(L"K");
    int kind = (int)wx.kind();
    if (ui.choice(&kind, kWeatherNames, (int)WeatherKind::Count, 4)) {
        // Choosing by hand is a statement that the cycle is not wanted:
        // otherwise the pick gets overwritten a minute later and looks like
        // the panel dropped it.
        wx.setAutoCycle(false);
        wx.setKind((WeatherKind)kind, 4.0f);
    }
    const float t = wx.transition();
    if (t < 1.0f) ui.meter(L"Переход", t, L"%d%%", (int)(t * 100.0f));
    else          ui.value(L"Переход", L"завершён");
    bool autoCycle = wx.autoCycle();
    if (ui.checkbox(L"Менять погоду самой", &autoCycle)) wx.setAutoCycle(autoCycle, 45.0f, 120.0f);
    ui.keyHint(L"L");
    if (ui.button(L"Ударить молнией")) wx.strike(420.0f);
    ui.endCard();

    ui.beginCard(L"Настройка", uiicon::Sliders);
    float bias = wx.temperatureBias();
    if (ui.slider(L"Сдвиг температуры", &bias, -30.0f, 30.0f, L"%+.0f°", 1.0f))
        wx.setTemperatureBias(bias);
    float dir = wx.windDirection();
    if (ui.slider(L"Откуда ветер", &dir, 0.0f, 360.0f, L"%.0f°", 5.0f))
        wx.setWindDirection(dir);
    float ws = wx.windScale();
    if (ui.slider(L"Сила ветра", &ws, 0.0f, 3.0f, L"%.2f×", 0.05f))
        wx.setWindScale(ws);
    // Puddles and drifts are an hours-long process in reality and a minutes-
    // long one here; this is the knob that decides which, and without it the
    // only way to see a wet street is to stand in the rain and wait.
    ui.slider(L"Скорость накопления", &wx.settings.accumulationSpeed,
              0.2f, 20.0f, L"%.1f×", 0.1f);
    ui.endCard();

    ui.beginCard(L"Сейчас", uiicon::Drop);
    ui.stat(L"Воздух", L"%+.1f °C", wx.temperature());
    ui.stat(L"Ветер", L"%.1f м/с", length(wx.out().wind));
    ui.meter(L"Осадки", wx.precipitation(), L"%.1f мм/ч", wx.rainRate());
    ui.meter(L"Влага", wx.wetness(), L"%.0f%%, %.2f мм",
             wx.wetness() * 100.0f, wx.waterFilm());
    ui.meter(L"Лужи", saturate(wx.puddleDepth() / 4.0f), L"%.2f мм",
             wx.puddleDepth());
    ui.meter(L"Снег", wx.snowCover(), L"%.0f%%, %.0f мм",
             wx.snowCover() * 100.0f, wx.snowDepth());
    ui.meter(L"Сцепление", wx.traction(), L"%.2f", wx.traction());
    ui.stat(L"Свежесть снега", L"%.0f%%", wx.snowFreshness() * 100.0f);
    ui.stat(L"Плотность снега", L"%.0f кг/м³", wx.snowDensity());
    ui.stat(L"Частиц", L"%d", wx.particleCount());
    ui.endCard();

    ui.beginCard(L"Тело и огонь", uiicon::Pulse);
    ui.stat(L"Ядро тела", L"%.1f °C", b.bodyCoreC);
    ui.stat(L"Кожа", L"%.1f °C", b.bodySkinC);
    ui.stat(L"Горит клеток", L"%d", b.fireBurning);
    ui.stat(L"Жар у тела", L"%.2f", b.fireHeat);
    ui.endCard();
    if (!b.fit) return;

    FitLife& f = *b.fit;
    ui.beginCard(L"Телосложение", uiicon::People);
    ui.stat(L"Вес", L"%.1f кг, жира %.0f%%", massOf(f.body), 100.0 * fatShare(f.body));
    ui.stat(L"Мышцы", L"%.1f кг", muscleOf(f.body));
    ui.meter(L"Голод", hungerOf(f.body), L"%.0f%%", 100.0f * hungerOf(f.body));
    ui.meter(L"Усталость", tiredOf(f.body), L"%.0f%%", 100.0f * tiredOf(f.body));
    ui.meter(L"Дыхание", 0.5f * f.breath(), L"%.2f", f.breath());
    FigureShape s = shapeOf(f.body);
    float muscle = 0.0f;
    for (float m : s.muscle) muscle += m / (float)kMuscleGroups;
    const float before = muscle;
    if (ui.slider(L"Жир", &s.fat, 0.0f, kMaxFat, L"%.2f", 0.05f)) f.become(s);
    if (ui.slider(L"Мышцы, шкала", &muscle, 0.0f, kMaxMuscle, L"%.2f", 0.05f)) {
        for (float& m : s.muscle) m = clampf(m + muscle - before, 0.0f, kMaxMuscle);
        f.become(s);
    }
    ui.slider(L"Темп изменений", &f.rules.pace, 1.0f, 100.0f, L"%.0f×", 1.0f);
    ui.checkbox(L"Ест и спит сам", &f.selfKept);
    if (f.body.course > 0) ui.stat(L"Курс", L"ещё %.0f дн. тела", f.body.course);
    else ui.stat(L"Откат", L"%.0f%%", 100.0f * crashOf(f.body));
    static const wchar_t* const kCourse[] = { L"Принять курс" };
    if (ui.buttons(kCourse, 1) == 0) f.takeCourse();
    static const wchar_t* const kFood[] = { L"Обед", L"Бургер", L"Белок" };
    static const Food kEaten[] = { Food::Dinner, Food::Burger, Food::ProteinShake };
    if (const int i = ui.buttons(kFood, 3); i >= 0) eat(f.body, foodOf(kEaten[i]));
    static const wchar_t* const kSkip[] = { L"Ночь сна", L"Месяц в зале", L"Месяц лежать" };
    const int k = ui.buttons(kSkip, 3);
    if (k == 0) f.skip(8.0, doing(Act::Sleep));
    if (k > 0) {
        Routine r;
        if (k == 1) { r.sets = 14.0f; r.protein = 1.8f; r.surplus = 200.0f; } else { r.day = 0.1f; r.surplus = 300.0f; }
        live(f.body, 30 * kDay, routine(f.body, r));       // a month of life, whatever the pace
        f.changed();
    }
    ui.endCard();
}

// ---------------------------------------------------------------- time ------
void DevPanel::pageTime(DevUI& ui, DevBindings& b) {
    if (!b.timeOfDay) return;

    ui.beginCard(L"Время суток", uiicon::Clock);
    ui.keyHint(L", .");
    float hours = *b.timeOfDay;
    wchar_t clock[16];
    clockText(clock, hours);
    // One minute a step: half an hour is what the comma key already does, and
    // the whole point of a slider is to land between its stops.
    if (ui.slider(L"Час", &hours, 0.0f, 24.0f, L"%.2f", 1.0f / 60.0f, clock))
        *b.timeOfDay = std::fmod(hours + 24.0f, 24.0f);
    const int quick = ui.buttons(kQuickTime, 4);
    if (quick >= 0) *b.timeOfDay = kQuickHour[quick];
    ui.endCard();

    ui.beginCard(L"Ход часов", uiicon::Speed);
    if (b.runClock) { ui.checkbox(L"Часы идут", b.runClock); ui.keyHint(L"N"); }
    if (b.clockSpeed) {
        float perSec = *b.clockSpeed;
        wchar_t rate[32];
        // Hours per second is the number the code runs on and the wrong one to
        // show: what a user wants to know is how long a day takes.
        _snwprintf_s(rate, _TRUNCATE, L"сутки за %.0f с", 24.0f / std::max(perSec, 1e-4f));
        if (ui.slider(L"Скорость", &perSec, 0.005f, 2.0f, L"%.3f", 0.005f, rate))
            *b.clockSpeed = perSec;
    }
    ui.endCard();

    const LightingState lit = evaluateLighting(*b.timeOfDay);
    ui.beginCard(L"Небо", uiicon::Sun);
    ui.stat(L"Солнце", L"%+.0f° над горизонтом", lit.sunAltitudeDeg);
    if (lit.moon) ui.stat(L"Луна", L"%+.0f°", lit.moonAltitudeDeg);
    // The same ramp the lighting uses, so the row says which of the three
    // regimes the frame is actually in rather than what the clock reads.
    ui.meter(L"Дневной свет", lit.daylight,
             lit.daylight > 0.98f ? L"день"
             : (lit.daylight < 0.02f ? L"ночь, горят лампы" : L"сумерки"));
    ui.endCard();
}

// --------------------------------------------------------------- world ------
void DevPanel::pageWorld(DevUI& ui, DevBindings& b) {
    ui.beginCard(L"Машина", uiicon::Car);
    static const wchar_t* const carActs[] = { L"Починить  G", L"Сменить  V" };
    switch (ui.buttons(carActs, 2)) {
    case 0: b.repairWorld = true; break;
    case 1: b.nextCar     = true; break;
    default: break;
    }
    ui.meter(L"Скорость", saturate(b.carSpeedKmh / 180.0f), L"%.0f км/ч", b.carSpeedKmh);
    ui.meter(L"Обороты", saturate(b.carRpm / std::max(b.carRpmMax, 1.0f)),
             L"%.0f", b.carRpm);
    if (b.carGear < 0)       ui.stat(L"Передача", L"R");
    else if (b.carGear == 0) ui.stat(L"Передача", L"N");
    else                     ui.stat(L"Передача", L"%d", b.carGear);
    if (b.carAbs || b.carTcs || b.carEsc)
        ui.stat(L"Помощники", L"%s%s%s", b.carAbs ? L"ABS " : L"",
                b.carTcs ? L"TCS " : L"", b.carEsc ? L"ESC" : L"");
    else
        ui.stat(L"Помощники", L"не вмешиваются");
    ui.stat(L"Касаний", L"%d, скользит %d", b.carContacts, b.carScrapes);
    ui.stat(L"Ударов", L"%d", b.carImpacts);
    ui.endCard();

    ui.beginCard(L"Город", uiicon::People);
    ui.stat(L"Людей", L"%d", b.npcCount);
    if (b.trafficCars > 0) ui.stat(L"Машин", L"%d, %.0f км/ч", b.trafficCars, b.trafficSpeed * 3.6f);
    else                   ui.stat(L"Машин", L"трафик выключен");
    ui.stat(L"Стоят / разбиты", L"%d / %d", b.trafficStopped, b.trafficWrecks);
    ui.stat(L"Обломков", L"%d", b.debris);
    if (b.demo) { ui.checkbox(L"Демо-автопилот", b.demo); ui.keyHint(L"T"); }
    ui.endCard();

    ui.beginCard(L"Онлайн", uiicon::Link);
    if (b.onlineOn || (b.onlineStatus && b.onlineStatus[0] &&
                       std::strcmp(b.onlineStatus, "offline") != 0)) {
        wchar_t st[80];
        int n = 0;
        if (b.onlineStatus) {
            for (; b.onlineStatus[n] && n < 79; ++n)
                st[n] = (wchar_t)(unsigned char)b.onlineStatus[n];
        }
        st[n] = 0;
        ui.value(L"Состояние", st);
        ui.valuef(L"В городе", L"%d%s",
                  b.onlinePeers > 0 ? b.onlinePeers : (b.onlineOn ? 1 : 0),
                  b.onlineHost ? L", вы хост" : L"");
        for (int i = 0; i < b.onlineNameCount && i < 8; ++i) {
            wchar_t nm[24];
            int k = 0;
            for (; b.onlineNames[i][k] && k < 15; ++k)
                nm[k] = (wchar_t)(unsigned char)b.onlineNames[i][k];
            nm[k] = 0;
            ui.value(i == 0 ? L"Игроки" : L"", nm);
        }
    } else {
        ui.value(L"Состояние", L"вы играете один");
    }
    if (b.onlineCanStart) {
        static const wchar_t* const netActs[] = { L"Открыть город", L"Найти в сети" };
        switch (ui.buttons(netActs, 2)) {
        case 0: b.onlineWantHost = true; break;
        case 1: b.onlineWantLan  = true; break;
        default: break;
        }
    } else if (b.onlineCanLeave) {
        if (ui.button(L"Выйти из города")) b.onlineWantLeave = true;
    }
    ui.endCard();

    if (b.water) {
        // The sea is the weather's downstream: it is shown here, and changed
        // on the weather page, because the wind is what builds it.
        ui.beginCard(L"Море", uiicon::Drop);
        ui.stat(L"Высота волн", L"%.2f м", b.water->significantHeight());
        ui.stat(L"Разогнано ветром", L"%.0f м/с", b.water->seaState());
        ui.stat(L"Уровень", L"%.2f м", b.water->level());
        ui.stat(L"Брызг", L"%d", b.water->particleCount());
        ui.endCard();
    }
}

// -------------------------------------------------------------- render ------
DevPanel::Look DevPanel::readLook(Renderer& g) {
    Look k;
    k.post = g.post();
    k.ao = g.ao().enabled;
    k.pointShadows = g.pointShadows();
    k.rays = g.rays();
    return k;
}

void DevPanel::pageRender(DevUI& ui, DevBindings& b) {
    if (!b.gfx) return;
    Renderer& g = *b.gfx;
    PostSettings& post = g.post();

    ui.beginCard(L"Качество", uiicon::Sliders);
    int quality = currentQuality(g);
    if (ui.choice(&quality, kQualityNames, kQualityCount, 4)) applyQuality(g, quality);
    ui.endCard();

    ui.beginCard(L"Эффекты", uiicon::Eye);
    ui.checkbox(L"Свечение", &post.bloom);              ui.keyHint(L"F6");
    if (post.bloom)
        ui.slider(L"Сила свечения", &post.bloomStrength, 0.0f, 0.30f, L"%.3f", 0.005f);
    ui.checkbox(L"Сглаживание TAA", &post.taa);         ui.keyHint(L"Y");
    ui.checkbox(L"Отражения SSR", &post.ssr);           ui.keyHint(L"F10");
    ui.checkbox(L"Затенение AO", &g.ao().enabled);      ui.keyHint(L"F4");
    bool pointShadows = g.pointShadows();
    if (ui.checkbox(L"Тени от ламп", &pointShadows)) g.setPointShadows(pointShadows);
    ui.keyHint(L"F11");
    if (b.dirt) ui.slider(L"Грязь в городе", b.dirt, 0.0f, 2.0f, L"%.2f×", 0.05f);
    ui.checkbox(L"Глубина резкости", &post.dof);
    ui.checkbox(L"Смаз движения", &post.motionBlur);
    if (post.motionBlur)
        ui.slider(L"Сила смаза", &post.motionStrength, 0.0f, 1.0f, L"%.2f", 0.05f);
    ui.endCard();

    ui.beginCard(L"Трассировка лучей RTX", uiicon::Sun);
    if (!g.raysAvailable()) {
        static const wchar_t* const kNames[] = { L"Тени от солнца", L"Тени от ламп", L"Отражения",
                                                 L"Затенение углов", L"Отражённый свет" };
        for (const wchar_t* n : kNames) ui.value(n, L"недоступно");
        ui.label(L"Видеокарта или драйвер не умеют лучи", true);
    } else {
        RtSettings& rt = g.rays();
        static const wchar_t* const kPresets[] = { L"Выкл.", L"Низкая", L"Высокая" };
        int preset = rtPresetOf(rt);
        if (ui.choice(&preset, kPresets, 3, 3)) applyRtPreset((RtPreset)preset, rt);
        // The captions differ from the ones above: a row is known by its name.
        ui.checkbox(L"Лучи: тени от солнца", &rt.sun);
        ui.checkbox(L"Лучи: тени от ламп", &rt.lamps);
        ui.checkbox(L"Лучи: отражения", &rt.reflections);
        if (ui.checkbox(L"Лучи: затенение углов", &rt.ambient) && !rt.ambient) rt.bounce = false;
        if (ui.checkbox(L"Лучи: отражённый свет", &rt.bounce) && rt.bounce) rt.ambient = true;
        if (rt.any()) {
            const auto& st = g.rayStats();
            constexpr double MiB = 1024.0 * 1024.0;
            ui.stat(L"Объектов в лучах", L"%d", (int)st.instances);
            ui.stat(L"Память лучей", L"%.0f МиБ", (st.bytes + g.rayTargetBytes()) / MiB);
        }
    }
    ui.endCard();

    ui.beginCard(L"Камера и цвет", uiicon::Camera);
    ui.keyHint(L"F8");
    int tm = (int)post.tonemap;
    if (ui.choice(&tm, kTonemapNames, (int)Tonemapper::Count, 4)) post.tonemap = (Tonemapper)tm;
    if (ui.checkbox(L"Автоэкспозиция", &post.autoExposure) && !post.autoExposure) {
        // Hand over at whatever the meter had settled on, exactly as F7 does,
        // so switching here does not jump the image either.
        const float e = std::max(g.postfx().exposure(), 1e-6f);
        post.manualEV = post.exposureComp - std::log2(e);
    }
    ui.keyHint(L"F7");
    if (post.autoExposure)
        ui.slider(L"Поправка", &post.exposureComp, -8.0f, 8.0f, L"%+.2f EV", 0.25f);
    else
        ui.slider(L"Экспозиция", &post.manualEV, -8.0f, 16.0f, L"%.2f EV", 0.25f);
    ui.keyHint(L"[ ]");
    ui.slider(L"Контраст", &post.contrast, 0.80f, 1.40f, L"%.2f", 0.01f);
    ui.slider(L"Насыщенность", &post.saturation, 0.0f, 2.0f, L"%.2f", 0.02f);
    ui.slider(L"Зерно", &post.grain, 0.0f, 0.08f, L"%.3f", 0.002f);
    if (ui.button(L"Вернуть картинку как при запуске")) {
        // Field by field: the focus and the scene's own exposure hint belong
        // to the game, which is moving them while the panel is open.
        const PostSettings& d = m_look.post;
        post.bloom = d.bloom;               post.bloomStrength = d.bloomStrength;
        post.taa = d.taa;                   post.ssr = d.ssr;
        post.dof = d.dof;                   post.motionBlur = d.motionBlur;
        post.motionStrength = d.motionStrength;
        post.tonemap = d.tonemap;           post.autoExposure = d.autoExposure;
        post.manualEV = d.manualEV;         post.exposureComp = d.exposureComp;
        post.contrast = d.contrast;         post.saturation = d.saturation;
        post.grain = d.grain;
        g.ao().enabled = m_look.ao;
        g.setPointShadows(m_look.pointShadows);
        g.rays() = m_look.rays;
    }
    ui.endCard();

    ui.beginCard(L"Измерено", uiicon::Pulse);
    ui.stat(L"Экспозиция", L"%.3f×", g.postfx().exposure());
    ui.stat(L"Сцена", L"%+.2f EV", post.sceneEV);
    ui.stat(L"Замер", L"%+.2f EV", g.postfx().meteredLogLum());
    ui.stat(L"MSAA", L"%d×", g.postfx().sampleCount());
    ui.stat(L"Пересборок окружения", L"%d", g.ibl().rebuildCount());
    const auto memory = g.device()->memoryStats();
    constexpr double MiB = 1024.0 * 1024.0;
    ui.stat(L"Пик блоков Vulkan", L"%.0f МиБ", memory.localPeak / MiB);
    if (memory.hasBudget)
        ui.meter(L"Видеопамять", (float)(memory.localUsage / std::max((double)memory.localBudget, 1.0)),
                 L"%.0f из %.0f МиБ", memory.localUsage / MiB, memory.localBudget / MiB);
    ui.endCard();
}

// --------------------------------------------------------------- debug ------
void DevPanel::pageDebug(DevUI& ui, DevBindings& b) {
    ui.beginCard(L"Производительность", uiicon::Speed);
    wchar_t now[48];
    const float ms = m_frameMs[(m_frameHead + kHistory - 1) % kHistory];
    _snwprintf_s(now, _TRUNCATE, L"%.1f мс", ms);
    // Thirty three milliseconds of scale with the 60 Hz budget drawn across
    // it: the question a frame graph answers is not "how long" but "over or
    // under", and that needs the line.
    ui.plot(L"Время кадра", now, m_frameMs, kHistory, m_frameHead, 0.0f, 33.3f, 16.7f, 3.0f);
    // The worst frame in the ring, which is the number a hitch leaves behind
    // after the graph has scrolled it away.
    float worst = 0.0f;
    for (int i = 0; i < kHistory; ++i) worst = std::max(worst, m_frameMs[i]);
    ui.stat(L"Кадров в секунду", L"%.0f", b.fps);
    ui.stat(L"Худший кадр", L"%.1f мс", worst);
    ui.stat(L"Людей", L"%d", b.npcCount);
    ui.stat(L"Машин", L"%d", b.trafficCars);
    ui.endCard();

    ui.beginCard(L"Показать поверх", uiicon::Eye);
    if (b.showSkeleton) { ui.checkbox(L"Скелет", b.showSkeleton); ui.keyHint(L"F1"); }
    if (b.showIK)       { ui.checkbox(L"IK, следы, граф дорог", b.showIK); ui.keyHint(L"F3"); }
    if (b.gfx) {
        bool wire = b.gfx->wireframe();
        if (ui.checkbox(L"Сетка моделей", &wire)) b.gfx->setWireframe(wire);
        ui.keyHint(L"F2");
    }
    ui.endCard();

    ui.beginCard(L"Действия", uiicon::Repair);
    static const wchar_t* const acts[] = { L"Сброс  F9", L"Снимок  F12", L"Шейдеры  F5" };
    switch (ui.buttons(acts, 3)) {
    case 0: b.resetCharacter = true; break;
    case 1: b.screenshot     = true; break;
    case 2: b.reloadShaders  = true; break;
    default: break;
    }
    ui.endCard();
}

} // namespace pm
