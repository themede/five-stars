// =============================================================================
//  PauseMenu.h - what Escape opens: go on, the controls, the picture, quit.
//
//  Three pages drawn with the studio panel's widgets. It changes the key map
//  itself and saves it on the spot; everything that belongs to the app - the
//  save game, the sound, leaving - it only asks for, in PauseRequest.
//
//  The world does not run under it (see the paused loop in main.cpp), except
//  online, where the others are not waiting.
// =============================================================================
#pragma once
#include "../core/KeyMap.h"
#include "../render/DevUI.h"
#include <string>

namespace pm {

struct PauseRequest {
    bool  resume = false, save = false, quit = false;
    int   quality = -1;            // what is on now, -1 for a mix; written when picked
    bool  qualityChanged = false;
    float volume = 1.0f;           // 0..1 of the level the game is mixed at
    bool  volumeChanged = false;
};

class PauseMenu {
public:
    static constexpr int kPageCount = 3;
    void open(int page = 0) { m_open = true; m_page = page < 0 || page >= kPageCount ? 0 : page; m_wait = -1; m_note.clear(); m_x = -1.0f; }
    void close() { m_open = false; m_wait = -1; }
    bool visible() const { return m_open; }
    // A row is waiting for its new key: the next one pressed belongs to it, and
    // the app must not read it as anything else.
    bool waiting() const { return m_wait >= 0; }
    int  waitingFor() const { return m_wait; }
    void waitFor(int action) { m_wait = action; }
    // Hands over that key. Escape gives up. `path` is the file to save to.
    void takeKey(int vk, KeyMap& map, const char* path);
    const std::wstring& note() const { return m_note; }

    void build(DevUI& ui, int screenW, int screenH, KeyMap& map, const char* path,
               bool online, PauseRequest& req);

private:
    void pageGame(DevUI& ui, bool online, PauseRequest& req);
    void pageControls(DevUI& ui, KeyMap& map, const char* path);
    void pageSettings(DevUI& ui, KeyMap& map, const char* path, PauseRequest& req);
    void store(const KeyMap& map, const char* path, const std::wstring& done);

    bool  m_open = false;
    int   m_page = 0;
    int   m_wait = -1;
    bool  m_unsaved = false;       // the mouse settings, while the slider is held
    float m_x = -1.0f, m_y = 0.0f;
    float m_scroll[kPageCount] = {};
    std::wstring m_note;
};

} // namespace pm
