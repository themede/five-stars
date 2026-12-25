#include "PauseMenu.h"
#include "../core/Lang.h"
#include <algorithm>
#include <cmath>

namespace pm {

static const DevUI::NavItem kPages[PauseMenu::kPageCount] = {
    { L"Пауза",      uiicon::Play },
    { L"Управление", uiicon::Keyboard },
    { L"Настройки",  uiicon::Sliders },
};
static const wchar_t* const kQualityNames[] = { L"Низкое", L"Среднее", L"Высокое", L"Ультра" };

void PauseMenu::store(const KeyMap& map, const char* path, const std::wstring& done) {
    m_note = map.save(path) ? done : L"Не удалось сохранить: нет доступа к папке игры";
}

void PauseMenu::takeKey(int vk, KeyMap& map, const char* path) {
    if (m_wait < 0 || vk <= 0) return;
    const int action = m_wait;
    if (vk == VK_ESCAPE) { m_wait = -1; m_note = L"Клавиша осталась прежней"; return; }
    const int other = map.assign(action, vk);
    if (other < 0) { m_note = L"Эта клавиша занята игрой, выберите другую"; return; }   // still waiting
    m_wait = -1;
    if (other == action) store(map, path, L"Сохранено");
    else store(map, path, std::wstring(L"Сохранено  ·  ") + kKeyActions[other].label + L"  →  " +
                          KeyMap::keyName(map.keyOf(other)));
}

void PauseMenu::build(DevUI& ui, int screenW, int screenH, KeyMap& map, const char* path,
                      bool online, PauseRequest& req) {
    if (!m_open) return;
    const float s = ui.scale();
    const float width = std::min(620.0f * s, (float)screenW - 16.0f * s);
    if (m_x < 0.0f) {
        m_x = std::floor(((float)screenW - width) * 0.5f);
        m_y = std::floor(std::max(12.0f * s, (float)screenH * 0.10f));
    }
    ui.fillRect(0.0f, 0.0f, (float)screenW, (float)screenH, UiColor(0.0f, 0.0f, 0.0f, 0.45f));

    const int before = m_page;
    const wchar_t* status = online ? L"Игра по сети: мир не останавливается" : L"Мир на паузе";
    if (m_wait >= 0) status = L"Нажмите клавишу или кнопку мыши. Esc — отмена";
    else if (!m_note.empty()) status = m_note.c_str();
    if (!ui.beginWindow(L"", status, kPages, kPageCount, &m_page, &m_x, &m_y, width, &m_scroll[m_page]))
        req.resume = true;
    if (m_page != before) m_note.clear();
    switch (m_page) {
    case 0:  pageGame(ui, online, req);       break;
    case 1:  pageControls(ui, map, path);     break;
    default: pageSettings(ui, map, path, req); break;
    }
    ui.endWindow();
}

void PauseMenu::pageGame(DevUI& ui, bool online, PauseRequest& req) {
    ui.beginCard();
    if (ui.button(L"Продолжить"))   req.resume = true;
    if (ui.button(L"Управление"))   { m_page = 1; m_note.clear(); }
    if (ui.button(L"Настройки"))    { m_page = 2; m_note.clear(); }
    if (ui.button(L"Сохранить игру")) { req.save = true; m_note = L"Игра сохранена"; }
    ui.endCard();
    ui.beginCard();
    if (ui.button(online ? L"Выйти из игры и из сети" : L"Выйти из игры")) req.quit = true;
    ui.endCard();
}

void PauseMenu::pageControls(DevUI& ui, KeyMap& map, const char* path) {
    ui.beginCard(L"Мышь", uiicon::Sliders);
    // The file is written when the slider is let go of, not on every pixel.
    if (ui.slider(L"Скорость", &map.mouseSpeed, KeyMap::kSlowest, KeyMap::kFastest, L"%.2f×", 0.05f)) m_unsaved = true;
    if (ui.checkbox(L"Перевернуть вверх-вниз", &map.invertY)) m_unsaved = true;
    ui.endCard();
    ui.beginCard(L"Руль", uiicon::Sliders);
    if (ui.checkbox(L"Помогать рулём в заносе", &map.steerHelp)) m_unsaved = true;
    if (ui.checkbox(L"Вибрация геймпада", &map.rumble)) m_unsaved = true;
    if (m_unsaved && !ui.dragging()) { m_unsaved = false; store(map, path, L"Сохранено"); }
    ui.endCard();

    for (int g = 0; g < kKeyGroupCount; ++g) {
        ui.beginCard(kKeyGroups[g], uiicon::Keyboard);
        for (int i = 0; i < kKeyActionCount; ++i) {
            if (kKeyActions[i].group != g) continue;
            const std::wstring name = m_wait == i ? L"нажмите…" : KeyMap::keyName(map.keyOf(i));
            if (ui.keyRow(kKeyActions[i].label, name.c_str(), m_wait == i, map.keyOf(i) != kKeyActions[i].key)) {
                m_wait = i;
                m_note.clear();
            }
        }
        ui.endCard();
    }

    ui.beginCard();
    if (map.isDefault()) ui.label(L"Сейчас стоят обычные клавиши", true);
    else if (ui.button(L"Вернуть обычные клавиши")) { map.reset(); store(map, path, L"Обычные клавиши возвращены"); }
    ui.endCard();
}

void PauseMenu::pageSettings(DevUI& ui, KeyMap& map, const char* path, PauseRequest& req) {
    ui.beginCard(L"Язык", uiicon::Globe);
    static const wchar_t* const kLanguages[] = { L"English", L"Русский" };   // each in its own words
    int chosen = (int)language();
    if (ui.choice(&chosen, kLanguages, 2, 2)) {
        language() = (Lang)chosen;
        map.language = chosen;
        store(map, path, L"Сохранено");
    }
    ui.endCard();
    ui.beginCard(L"Картинка", uiicon::Palette);
    if (ui.choice(&req.quality, kQualityNames, 4, 4)) req.qualityChanged = true;
    ui.endCard();
    ui.beginCard(L"Звук", uiicon::Volume);
    float percent = req.volume * 100.0f;
    if (ui.slider(L"Громкость", &percent, 0.0f, 100.0f, L"%.0f%%", 5.0f)) { req.volume = percent / 100.0f; req.volumeChanged = true; }
    ui.endCard();
    ui.beginCard();
    ui.label(L"Картинка и звук: до выхода. Насовсем их меняют в лаунчере.", true);
    ui.endCard();
}

} // namespace pm
