#include "DevPanel.h"
#include "../world/Weather.h"
#include "../world/Water.h"
#include "../render/Renderer.h"
#include "../render/Lighting.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {

static const wchar_t* const kTabs[] = {
    L"Погода", L"Время", L"Мир", L"Рендер", L"Отладка"
};

// The eight presets, in the order WeatherKind declares them.
static const wchar_t* const kWeatherNames[] = {
    L"Ясно", L"Облачно", L"Пасмурно", L"Туман",
    L"Дождь", L"Гроза", L"Снег", L"Метель",
};
static const wchar_t* const kQuickWeather[] = { L"Ясно", L"Дождь", L"Гроза", L"Снег" };
static const WeatherKind kQuickKind[] = {
    WeatherKind::Clear, WeatherKind::Rain, WeatherKind::Storm, WeatherKind::Snow
};

static const wchar_t* const kTonemapNames[] = { L"ACES", L"Hable", L"Reinhard", L"без кривой" };

static const wchar_t* const kQuickTime[] = { L"Рассвет", L"Полдень", L"Закат", L"Ночь" };
static const float kQuickHour[] = { 6.2f, 12.5f, 19.4f, 23.0f };

// ---------------------------------------------------------------------------
void DevPanel::build(DevUI& ui, DevBindings& b) {
    // The graph is fed whether or not anyone is looking: a hitch that only
    // gets recorded after the panel is open is a hitch you cannot go back for.
    if (b.dt > 0.0f) {
        m_frameMs[m_frameHead] = b.dt * 1000.0f;
        m_frameHead = (m_frameHead + 1) % kHistory;
    }
    if (!m_visible) return;

    // The panel is measured in characters, so it is the same shape whatever
    // the display's DPI made the font.
    const float w = ui.charWidth() * 50.0f;
    if (m_x < 0.0f) { m_x = ui.charWidth() * 1.6f; m_y = ui.charWidth() * 1.6f; }

    ui.beginPanel(L"DEV  (` закрыть, заголовок тянется)", &m_x, &m_y, w);
    ui.tabs(kTabs, 5, &m_tab);

    switch (m_tab) {
    case 0: pageWeather(ui, b); break;
    case 1: pageTime(ui, b);    break;
    case 2: pageWorld(ui, b);   break;
    case 3: pageRender(ui, b);  break;
    default: pageDebug(ui, b);  break;
    }

    ui.separator();
    ui.label(L"стрелки - выбор и значение, Enter - нажать", true);
    ui.endPanel();
}

// ------------------------------------------------------------- weather ------
void DevPanel::pageWeather(DevUI& ui, DevBindings& b) {
    if (!b.weather) return;
    Weather& wx = *b.weather;

    int kind = (int)wx.kind();
    if (ui.option(L"Пресет", &kind, kWeatherNames, (int)WeatherKind::Count)) {
        // Choosing by hand is a statement that the cycle is not wanted:
        // otherwise the pick gets overwritten a minute later and looks like
        // the panel dropped it.
        wx.setAutoCycle(false);
        wx.setKind((WeatherKind)kind, 5.0f);
    }
    ui.keyHint(L"K");
    const int quick = ui.buttons(kQuickWeather, 4);
    if (quick >= 0) {
        wx.setAutoCycle(false);
        wx.setKind(kQuickKind[quick], 3.0f);
    }

    bool autoCycle = wx.autoCycle();
    if (ui.checkbox(L"Авто-цикл", &autoCycle)) wx.setAutoCycle(autoCycle, 45.0f, 120.0f);
    ui.keyHint(L"L");
    bool cells = wx.stormCells();
    if (ui.checkbox(L"Локальные грозы", &cells)) wx.setStormCells(cells);

    const float t = wx.transition();
    if (t < 1.0f)
        ui.meter(L"Переход", t, L"%ls %d%%", kWeatherNames[(int)wx.kind()], (int)(t * 100.0f));
    else
        ui.value(L"Переход", L"устоялась");

    float bias = wx.temperatureBias();
    if (ui.slider(L"Сдвиг температуры", &bias, -30.0f, 30.0f, L"%+.0f°", 1.0f))
        wx.setTemperatureBias(bias);

    float dir = wx.windDirection();
    if (ui.slider(L"Ветер, направление", &dir, 0.0f, 360.0f, L"%.0f°", 5.0f))
        wx.setWindDirection(dir);

    float ws = wx.windScale();
    if (ui.slider(L"Ветер, множитель", &ws, 0.0f, 3.0f, L"%.2fx", 0.05f))
        wx.setWindScale(ws);

    // Puddles and drifts are an hours-long process in reality and a minutes-
    // long one here; this is the knob that decides which, and without it the
    // only way to see a wet street is to stand in the rain and wait.
    ui.slider(L"Скорость накопления", &wx.settings.accumulationSpeed,
              0.2f, 20.0f, L"%.1fx", 0.1f);

    if (ui.button(L"Молния перед камерой")) wx.strikeAhead();

    ui.separator();
    ui.valuef(L"температура", L"%+.1f °C", wx.temperature());
    ui.valuef(L"ядро тела", L"%.1f °C", b.bodyCoreC);
    ui.valuef(L"кожа", L"%.1f °C", b.bodySkinC);
    ui.valuef(L"горит клеток", L"%.0f", (float)b.fireBurning);
    ui.valuef(L"жар у тела", L"%.2f", b.fireHeat);
    ui.valuef(L"ветер", L"%.1f м/с", length(wx.out().wind));
    ui.meter(L"осадки", wx.precipitation(), L"%.1f мм/ч", wx.rainRate());
    ui.meter(L"влага", wx.wetness(), L"%.0f%%  %.2f мм",
             wx.wetness() * 100.0f, wx.waterFilm());
    ui.meter(L"лужи", saturate(wx.puddleDepth() / 4.0f), L"%.2f мм",
             wx.puddleDepth());
    ui.meter(L"снег", wx.snowCover(), L"%.0f%%  %.0f мм",
             wx.snowCover() * 100.0f, wx.snowDepth());
    ui.valuef(L"снег, свежесть", L"%.0f%%  %.0f кг/м³",
             wx.snowFreshness() * 100.0f, wx.snowDensity());
    ui.meter(L"сцепление", wx.traction(), L"%.2f", wx.traction());
    ui.valuef(L"частиц", L"%d", wx.particleCount());
}

// ---------------------------------------------------------------- time ------
void DevPanel::pageTime(DevUI& ui, DevBindings& b) {
    if (!b.timeOfDay) return;

    float hours = *b.timeOfDay;
    wchar_t clock[16];
    const int hh = (int)hours;
    const int mm = (int)((hours - (float)hh) * 60.0f);
    _snwprintf_s(clock, _TRUNCATE, L"%02d:%02d", hh, mm);
    // One minute a step: half an hour is what the comma key already does, and
    // the whole point of a slider is to land between its stops.
    if (ui.slider(L"Час", &hours, 0.0f, 24.0f, L"%.2f", 1.0f / 60.0f, clock))
        *b.timeOfDay = std::fmod(hours + 24.0f, 24.0f);
    ui.keyHint(L", .");

    const int quick = ui.buttons(kQuickTime, 4);
    if (quick >= 0) *b.timeOfDay = kQuickHour[quick];

    if (b.runClock) { ui.checkbox(L"Часы идут", b.runClock); ui.keyHint(L"N"); }
    if (b.clockSpeed) {
        float perSec = *b.clockSpeed;
        wchar_t rate[32];
        // Hours per second is the number the code runs on and the wrong one to
        // show: what a user wants to know is how long a day takes.
        _snwprintf_s(rate, _TRUNCATE, L"сутки за %.0f с", 24.0f / std::max(perSec, 1e-4f));
        if (ui.slider(L"Скорость часов", &perSec, 0.005f, 2.0f, L"%.3f", 0.005f, rate))
            *b.clockSpeed = perSec;
    }

    ui.separator();
    const LightingState lit = evaluateLighting(*b.timeOfDay);
    ui.valuef(L"солнце", L"%+.0f° над горизонтом", lit.sunAltitudeDeg);
    if (lit.moon)
        ui.valuef(L"луна", L"%+.0f°", lit.moonAltitudeDeg);
    // The same ramp the lighting uses, so the row says which of the three
    // regimes the frame is actually in rather than what the clock reads.
    ui.meter(L"день", lit.daylight,
             lit.daylight > 0.98f ? L"полный свет"
             : (lit.daylight < 0.02f ? L"ночь, лампы" : L"сумерки"));
}

// --------------------------------------------------------------- world ------
void DevPanel::pageWorld(DevUI& ui, DevBindings& b) {
    static const wchar_t* const carActs[] = { L"Починить (G)", L"Другая (V)" };
    switch (ui.buttons(carActs, 2)) {
    case 0: b.repairWorld = true; break;
    case 1: b.nextCar     = true; break;
    default: break;
    }

    if (b.demo) { ui.checkbox(L"Демо-автопилот", b.demo); ui.keyHint(L"T"); }
    if (b.showIK) { ui.checkbox(L"Граф дорог", b.showIK); ui.keyHint(L"F3"); }

    ui.separator();
    ui.meter(L"скорость", saturate(b.carSpeedKmh / 180.0f), L"%.0f км/ч", b.carSpeedKmh);
    ui.meter(L"обороты", saturate(b.carRpm / std::max(b.carRpmMax, 1.0f)),
             L"%.0f", b.carRpm);
    if (b.carGear < 0)      ui.value(L"передача", L"R");
    else if (b.carGear == 0) ui.value(L"передача", L"N");
    else                     ui.valuef(L"передача", L"%d", b.carGear);
    ui.valuef(L"точки", L"%d касаний  %d ударов  %d скольж.",
              b.carContacts, b.carImpacts, b.carScrapes);
    if (b.carAbs || b.carTcs || b.carEsc) {
        wchar_t lamps[40];
        _snwprintf_s(lamps, _TRUNCATE, L"%s%s%s",
                     b.carAbs ? L"ABS " : L"",
                     b.carTcs ? L"TCS " : L"",
                     b.carEsc ? L"ESC"  : L"");
        ui.value(L"лампы", lamps);
    } else if (b.carDriving) {
        ui.value(L"лампы", L"—");
    }

    ui.separator();
    if (b.trafficCars > 0) {
        ui.valuef(L"трафик", L"%d машин  %.0f км/ч", b.trafficCars, b.trafficSpeed * 3.6f);
        ui.valuef(L"из них", L"%d стоят, %d битых", b.trafficStopped, b.trafficWrecks);
    } else {
        ui.value(L"трафик", L"выключен");
    }
    ui.valuef(L"людей", L"%d", b.npcCount);
    ui.valuef(L"обломков", L"%d", b.debris);

    ui.separator();
    if (b.onlineOn || (b.onlineStatus && b.onlineStatus[0] &&
                       std::strcmp(b.onlineStatus, "offline") != 0)) {
        wchar_t st[80];
        int n = 0;
        if (b.onlineStatus) {
            for (; b.onlineStatus[n] && n < 79; ++n)
                st[n] = (wchar_t)(unsigned char)b.onlineStatus[n];
        }
        st[n] = 0;
        ui.value(L"онлайн", st);
        ui.valuef(L"в городе", L"%d  %s",
                  b.onlinePeers > 0 ? b.onlinePeers : (b.onlineOn ? 1 : 0),
                  b.onlineHost ? L"хост" : L"");
        for (int i = 0; i < b.onlineNameCount && i < 8; ++i) {
            wchar_t nm[24];
            int k = 0;
            for (; b.onlineNames[i][k] && k < 15; ++k)
                nm[k] = (wchar_t)(unsigned char)b.onlineNames[i][k];
            nm[k] = 0;
            ui.value(i == 0 ? L"игроки" : L"", nm);
        }
    } else {
        ui.value(L"онлайн", L"выкл");
    }
    if (b.onlineCanStart) {
        static const wchar_t* const netActs[] = { L"Хост", L"LAN" };
        switch (ui.buttons(netActs, 2)) {
        case 0: b.onlineWantHost = true; break;
        case 1: b.onlineWantLan  = true; break;
        default: break;
        }
    } else if (b.onlineCanLeave) {
        if (ui.button(L"Выйти")) b.onlineWantLeave = true;
    }

    if (b.water) {
        ui.separator();
        // The sea is the weather's downstream: it is shown here, and changed
        // on the weather page, because the wind is what builds it.
        ui.valuef(L"море, Hs", L"%.2f м", b.water->significantHeight());
        ui.valuef(L"состояние", L"%.0f м/с ветра", b.water->seaState());
        ui.valuef(L"уровень", L"%.2f м", b.water->level());
        ui.valuef(L"брызг", L"%d", b.water->particleCount());
    }
}

// -------------------------------------------------------------- render ------
void DevPanel::pageRender(DevUI& ui, DevBindings& b) {
    if (!b.gfx) return;
    Renderer& g = *b.gfx;
    PostSettings& post = g.post();

    ui.checkbox(L"Bloom", &post.bloom);                 ui.keyHint(L"F6");
    if (post.bloom)
        ui.slider(L"  сила", &post.bloomStrength, 0.0f, 0.30f, L"%.3f", 0.005f);
    ui.checkbox(L"TAA", &post.taa);                     ui.keyHint(L"Y");
    ui.checkbox(L"Отражения (SSR)", &post.ssr);         ui.keyHint(L"F10");
    ui.checkbox(L"Затенение (AO)", &g.ao().enabled);    ui.keyHint(L"F4");
    ui.checkbox(L"Глубина резкости", &post.dof);
    ui.checkbox(L"Смаз движения", &post.motionBlur);
    if (post.motionBlur)
        ui.slider(L"  сила", &post.motionStrength, 0.0f, 1.0f, L"%.2f", 0.05f);

    bool pointShadows = g.pointShadows();
    if (ui.checkbox(L"Тени точечных ламп", &pointShadows)) g.setPointShadows(pointShadows);
    ui.keyHint(L"F11");
    bool wire = g.wireframe();
    if (ui.checkbox(L"Сетка (wireframe)", &wire)) g.setWireframe(wire);
    ui.keyHint(L"F2");

    ui.separator();
    int tm = (int)post.tonemap;
    if (ui.option(L"Тонмаппер", &tm, kTonemapNames, (int)Tonemapper::Count))
        post.tonemap = (Tonemapper)tm;
    ui.keyHint(L"F8");

    if (ui.checkbox(L"Авто-экспозиция", &post.autoExposure) && !post.autoExposure) {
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

    ui.separator();
    ui.valuef(L"экспозиция", L"%.3fx", g.postfx().exposure());
    ui.valuef(L"сцена", L"%+.2f EV", post.sceneEV);
    ui.valuef(L"замер", L"%+.2f EV", g.postfx().meteredLogLum());
    ui.valuef(L"MSAA / env", L"%dx / %d", g.postfx().sampleCount(), g.ibl().rebuildCount());
    const auto memory = g.device()->memoryStats();
    constexpr double MiB = 1024.0 * 1024.0;
    ui.valuef(L"Пик блоков Vulkan", L"%.0f / 8192 МиБ", memory.localPeak / MiB);
    if (memory.hasBudget)
        ui.valuef(L"VRAM / бюджет драйвера", L"%.0f / %.0f МиБ",
                  memory.localUsage / MiB, memory.localBudget / MiB);
}

// --------------------------------------------------------------- debug ------
void DevPanel::pageDebug(DevUI& ui, DevBindings& b) {
    wchar_t now[48];
    const float ms = m_frameMs[(m_frameHead + kHistory - 1) % kHistory];
    _snwprintf_s(now, _TRUNCATE, L"%.1f мс  %.0f fps", ms, b.fps);
    // Thirty three milliseconds of scale with the 60 Hz budget drawn across
    // it: the question a frame graph answers is not "how long" but "over or
    // under", and that needs the line.
    ui.plot(L"кадр", now, m_frameMs, kHistory, m_frameHead, 0.0f, 33.3f, 16.7f);

    if (b.showSkeleton) { ui.checkbox(L"Скелет", b.showSkeleton); ui.keyHint(L"F1"); }
    if (b.showIK)       { ui.checkbox(L"IK, следы, объёмы", b.showIK); ui.keyHint(L"F3"); }
    if (b.demo)         { ui.checkbox(L"Демо-автопилот", b.demo); ui.keyHint(L"T"); }

    static const wchar_t* const acts[] = { L"Сброс (F9)", L"Кадр (F12)", L"Шейдеры (F5)" };
    switch (ui.buttons(acts, 3)) {
    case 0: b.resetCharacter = true; break;
    case 1: b.screenshot     = true; break;
    case 2: b.reloadShaders  = true; break;
    default: break;
    }

    ui.separator();
    // The worst frame in the ring, which is the number a hitch leaves behind
    // after the graph has scrolled it away.
    float worst = 0.0f;
    for (int i = 0; i < kHistory; ++i) worst = std::max(worst, m_frameMs[i]);
    ui.valuef(L"худший кадр", L"%.1f мс", worst);
    ui.valuef(L"кадров/с", L"%.0f", b.fps);
    ui.valuef(L"людей / машин", L"%d / %d", b.npcCount, b.trafficCars);
}

} // namespace pm
