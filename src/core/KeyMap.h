// =============================================================================
//  KeyMap.h - which physical key does what, and the file that remembers it.
//
//  The game asks for keys by their DEFAULT name: keyDown('W') means "forward",
//  wherever the player has put it. The translation happens in Window, so the
//  code that reads input has nothing to know, and a new key works by itself;
//  it only needs a line in kKeyActions to be offered in the pause menu.
//
//  No action ever shares a key: putting one on a key that is taken hands the
//  old key to whoever was there. A key that belongs to a debug shortcut stops
//  being that shortcut for as long as an action sits on it.
//
//  Header only: the module tests are single hand-written compile lines, and a
//  new .cpp under Window would break every one of them.
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Lang.h"
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace pm {

struct KeyAction {
    const char*    id;         // what the file calls it: never rename
    int            key;        // the default, and the name the game uses
    const wchar_t* label;
    int            group;
};

inline constexpr const wchar_t* kKeyGroups[] = { L"Движение", L"Действия", L"Бой", L"Телефон и город" };
inline constexpr int kKeyGroupCount = 4;

inline constexpr KeyAction kKeyActions[] = {
    { "forward",  'W',         L"Вперёд, газ",                     0 },
    { "back",     'S',         L"Назад, тормоз",                   0 },
    { "left",     'A',         L"Влево",                           0 },
    { "right",    'D',         L"Вправо",                          0 },
    { "run",      VK_SHIFT,    L"Бежать",                          0 },
    { "walk",     VK_CONTROL,  L"Идти шагом, нырнуть",             0 },
    { "jump",     VK_SPACE,    L"Прыжок, ручной тормоз",           0 },
    { "crouch",   'C',         L"Присесть, следующее радио",       0 },
    { "car",      'F',         L"Сесть в машину, выйти",           1 },
    { "view",     'V',         L"Вид из салона, сменить машину",   1 },
    { "repair",   'G',         L"Починить машину",                 1 },
    { "radio",    'X',         L"Предыдущее радио",                1 },
    { "use",      'E',         L"Говорить, действие",              1 },
    { "reply",    'Q',         L"Второй ответ в разговоре",        1 },
    { "resident", VK_TAB,      L"Выбор персонажа",                 1 },
    { "save",     'U',         L"Сохранить игру",                  1 },
    { "fire",     VK_LBUTTON,  L"Стрелять, ударить",               2 },
    { "aim",      VK_RBUTTON,  L"Целиться, блок",                  2 },
    { "reload",   'R',         L"Перезарядить",                    2 },
    { "mode",     'B',         L"Режим огня",                      2 },
    { "holster",  '0',         L"Убрать или достать оружие",       2 },
    { "gun1",     '1',         L"Пистолет",                        2 },
    { "gun2",     '2',         L"Пистолет-пулемёт",                2 },
    { "gun3",     '3',         L"Автомат",                         2 },
    { "gun4",     '4',         L"Дробовик",                        2 },
    { "gun5",     '5',         L"Снайперская винтовка",            2 },
    { "gun6",     '6',         L"Гранатомёт",                      2 },
    { "phone",    'Z',         L"Телефон",                         3 },
    { "dial",     'I',         L"Позвонить",                       3 },
    { "taxi",     'J',         L"Такси: позвать, сесть, оплатить", 3 },
    { "taxiskip", 'H',         L"Такси: сразу на место",           3 },
    { "taxidest", 'O',         L"Такси: куда ехать",               3 },
    { "garage",   '8',         L"Гараж",                           3 },
    { "map",      'M',         L"Мини-карта",                      3 },
    { "tocar",    'P',         L"Дойти до машины",                 3 },
};
inline constexpr int kKeyActionCount = (int)(sizeof(kKeyActions) / sizeof(kKeyActions[0]));

class KeyMap {
public:
    // The mouse, kept in the same file because it is the same page.
    float mouseSpeed = 1.0f;       // times the camera's own sensitivity
    bool  invertY = false;
    // At the wheel: counter-steer for the player as the tail comes round
    // (game/DriveInput.h), and shake the pad.
    bool  steerHelp = true, rumble = true;
    // 0 English, 1 Russian, -1 never chosen: the launcher or Windows decides.
    // Not a key either, and "default keys" leaves it alone.
    int   language = -1;

    KeyMap() { reset(); }

    void reset() {
        for (int i = 0; i < kKeyActionCount; ++i) m_key[i] = (uint8_t)kKeyActions[i].key;
        mouseSpeed = 1.0f; invertY = false;
        steerHelp = rumble = true;
        rebuild();
    }
    bool isDefault() const {
        for (int i = 0; i < kKeyActionCount; ++i) if (m_key[i] != kKeyActions[i].key) return false;
        return mouseSpeed == 1.0f && !invertY && steerHelp && rumble;
    }

    // The key to look at when the game asks for `name`. 0 is never held.
    int physical(int name) const { return m_table[name & 0xFF]; }
    int keyOf(int action) const { return m_key[action]; }

    // Escape has to lead out of the menu and F1..F12 and ` are the tools'.
    static bool allowed(int vk) {
        return vk > 0 && vk < 256 && vk != VK_ESCAPE && vk != VK_OEM_3 && vk != VK_CANCEL &&
               vk != VK_LWIN && vk != VK_RWIN && vk != VK_SNAPSHOT && !(vk >= VK_F1 && vk <= VK_F24);
    }

    // Returns the action that had the key and now has the old one, `action`
    // itself when nobody had it, or -1 when the key cannot be used.
    int assign(int action, int vk) {
        if (action < 0 || action >= kKeyActionCount || !allowed(vk)) return -1;
        int other = action;
        for (int i = 0; i < kKeyActionCount; ++i) if (i != action && m_key[i] == vk) other = i;
        if (other != action) m_key[other] = m_key[action];
        m_key[action] = (uint8_t)vk;
        rebuild();
        return other;
    }

    // ---- the file: "name number" a line, beside person.sav ----
    bool save(const char* path) const {
        // Written aside and swapped in: a full disk must not eat the old one.
        const std::string tmp = std::string(path) + ".tmp";
        FILE* f = nullptr;
        if (fopen_s(&f, tmp.c_str(), "wb") != 0 || !f) return false;
        bool ok = std::fprintf(f, "person-controls 1\nmouse %.3f\ninvert %d\n", mouseSpeed, invertY ? 1 : 0) > 0;
        ok = std::fprintf(f, "steerhelp %d\nrumble %d\n", steerHelp ? 1 : 0, rumble ? 1 : 0) > 0 && ok;
        if (language >= 0) ok = std::fprintf(f, "language %d\n", language) > 0 && ok;
        for (int i = 0; i < kKeyActionCount; ++i)
            ok = std::fprintf(f, "%s %d\n", kKeyActions[i].id, m_key[i]) > 0 && ok;
        ok = std::fclose(f) == 0 && ok;
        return ok && MoveFileExA(tmp.c_str(), path, MOVEFILE_REPLACE_EXISTING) != 0;
    }
    // Anything it does not understand is left at its default.
    bool load(const char* path) {
        FILE* f = nullptr;
        if (fopen_s(&f, path, "rb") != 0 || !f) return false;
        reset();
        language = -1;
        char line[128];
        int version = 0;
        const bool ours = std::fgets(line, sizeof(line), f) &&
                          sscanf_s(line, "person-controls %d", &version) == 1 && version == 1;
        while (ours && std::fgets(line, sizeof(line), f)) {
            char name[32] = {};
            float v = 0.0f;
            if (sscanf_s(line, "%31s %f", name, (unsigned)sizeof(name), &v) != 2) continue;
            if (!(v >= 0.0f && v < 256.0f)) continue;
            if (!std::strcmp(name, "mouse"))  { mouseSpeed = v < kSlowest ? kSlowest : v > kFastest ? kFastest : v; continue; }
            if (!std::strcmp(name, "invert")) { invertY = v != 0.0f; continue; }
            if (!std::strcmp(name, "steerhelp")) { steerHelp = v != 0.0f; continue; }
            if (!std::strcmp(name, "rumble")) { rumble = v != 0.0f; continue; }
            if (!std::strcmp(name, "language")) { language = v != 0.0f ? 1 : 0; continue; }
            for (int i = 0; i < kKeyActionCount; ++i)
                if (!std::strcmp(name, kKeyActions[i].id)) assign(i, (int)v);
        }
        std::fclose(f);
        return ours;
    }
    static constexpr float kSlowest = 0.2f, kFastest = 3.0f;
    static const char* fileName() { return "controls.txt"; }

    static std::wstring keyName(int vk) {
        struct Named { int vk; const wchar_t* name; };
        static const Named kNamed[] = {
            { VK_LBUTTON, L"Левая кнопка" }, { VK_RBUTTON, L"Правая кнопка" }, { VK_MBUTTON, L"Колёсико" },
            { VK_XBUTTON1, L"Мышь 4" }, { VK_XBUTTON2, L"Мышь 5" },
            { VK_SHIFT, L"Shift" }, { VK_CONTROL, L"Ctrl" }, { VK_MENU, L"Alt" }, { VK_SPACE, L"Пробел" },
            { VK_TAB, L"Tab" }, { VK_RETURN, L"Enter" }, { VK_BACK, L"Backspace" }, { VK_CAPITAL, L"Caps Lock" },
            { VK_UP, L"Вверх" }, { VK_DOWN, L"Вниз" }, { VK_LEFT, L"Влево" }, { VK_RIGHT, L"Вправо" },
            { VK_INSERT, L"Insert" }, { VK_DELETE, L"Delete" }, { VK_HOME, L"Home" }, { VK_END, L"End" },
            { VK_PRIOR, L"Page Up" }, { VK_NEXT, L"Page Down" },
            { VK_OEM_COMMA, L"," }, { VK_OEM_PERIOD, L"." }, { VK_OEM_MINUS, L"-" }, { VK_OEM_PLUS, L"=" },
            { VK_OEM_1, L";" }, { VK_OEM_2, L"/" }, { VK_OEM_4, L"[" }, { VK_OEM_5, L"\\" },
            { VK_OEM_6, L"]" }, { VK_OEM_7, L"'" },
            { VK_ADD, L"Num +" }, { VK_SUBTRACT, L"Num -" }, { VK_MULTIPLY, L"Num *" },
            { VK_DIVIDE, L"Num /" }, { VK_DECIMAL, L"Num ." },
        };
        for (const Named& n : kNamed) if (n.vk == vk) return n.name;
        if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::wstring(1, (wchar_t)vk);
        if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return L"Num " + std::to_wstring(vk - VK_NUMPAD0);
        return L"Клавиша " + std::to_wstring(vk);
    }

    // The prompts on screen are written with the default keys: "F  get in",
    // "E / Q  reply", "$4  Pier  H  skip $9". This puts the player's own in.
    std::wstring prompt(const wchar_t* text) const {
        std::wstring s = text ? text : L"";
        const size_t skip = s.find(L"  H  skip");
        if (skip != std::wstring::npos) put(s, skip + 2);
        if (s.size() > 5 && s.compare(1, 3, L" / ") == 0 && s[5] == L' ') put(s, 4);
        if (s.size() > 1 && s[1] == L' ') put(s, 0);
        return s;
    }

private:
    void put(std::wstring& s, size_t at) const {
        for (int i = 0; i < kKeyActionCount; ++i)
            if ((wchar_t)kKeyActions[i].key == s[at] && s[at] > L' ') { s.replace(at, 1, tr(keyName(m_key[i]))); return; }
    }
    void rebuild() {
        for (int i = 0; i < 256; ++i) m_table[i] = (uint8_t)i;
        for (int i = 0; i < kKeyActionCount; ++i) m_table[m_key[i]] = 0;       // taken: no longer a shortcut
        for (int i = 0; i < kKeyActionCount; ++i) m_table[kKeyActions[i].key] = m_key[i];
    }

    uint8_t m_key[kKeyActionCount] = {};
    uint8_t m_table[256] = {};
};

// One player, one keyboard.
inline KeyMap& keyMap() { static KeyMap map; return map; }

} // namespace pm
