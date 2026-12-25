// =============================================================================
//  SaveSlots.h - more than one day to come back to.
//
//  A slot is a file written by Save.h with a few lines after it. saveWorld() knows
//  nothing of slots and loadWorld() skips lines it does not know, so a slot opens
//  as an ordinary save and an ordinary save opens as a slot: the old person.sav
//  stays in the list, with only what it can tell about itself.
//
//  The lines after it are for the list (where, how much money, how long played,
//  when) and for whoever else wants something kept with the day: a named text, the
//  journal's or a career's, carried word for word.
//
//  A slot is written beside itself, read back, and only then put in place.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "Save.h"

namespace pm {

struct SlotNote { std::string name, text; };      // the name is one word

struct SlotExtra {
    std::string place;                   // "Hamilton Green"
    int     money = 0;
    double  played = 0.0;                // seconds
    int64_t when = 0;                    // time() of the save; 0: the file does not say
    std::vector<SlotNote> notes;

    void keep(const std::string& name, const std::string& text);
    const std::string* find(const std::string& name) const;
};

enum class SaveKind : int { Auto = 0, Own, Old };

struct SlotInfo {
    int       id = 0;
    SaveKind  kind = SaveKind::Own;
    std::string path;
    bool      used = false;              // there is a file
    bool      sound = false;             // ... and it can be loaded
    std::string trouble;                 // why not
    WorldSave world;
    SlotExtra extra;                     // without the notes: see read()
};

class SaveSlots {
public:
    static constexpr int kOwn = 10;                       // the player's, ids 1..kOwn
    static constexpr int kAuto = 0, kOld = kOwn + 1;
    static constexpr int kSlots = kOwn + 2;

    // `folder` is made when the first slot is written. `old` is the single save.
    void open(const std::string& folder = "saves", const std::string& old = defaultSaveName());
    void refresh();                                       // looks at the disk again
    const SlotInfo& slot(int id) const { return m_slot[(size_t)id]; }
    bool valid(int id) const { return id >= 0 && id < kSlots; }
    int  newest() const;                                  // the latest sound one, or -1
    int  firstFree() const;                               // of the player's own, or -1
    bool any() const { return newest() >= 0; }

    bool write(int id, const WorldSave& w, const SlotExtra& x, std::string& error);
    bool read(int id, WorldSave& w, SlotExtra& x, std::string& error) const;
    bool erase(int id, std::string& error);

    // True when the game should save itself now: `minutes` of play since the last
    // save of any kind (0: never) and nothing going on. Asks again in a moment
    // while something is.
    bool autosaveDue(float dt, float minutes, bool calm);

private:
    void look(SlotInfo& s) const;
    std::string m_folder;
    std::vector<SlotInfo> m_slot;
    double m_since = 0.0;
};

const wchar_t* saveDistrict(const WorldSave& w);          // "New York"
std::wstring   slotTitle(const SlotInfo& s);              // "Slot 3", "Saved by itself"
std::wstring   dateText(int64_t when);                    // "24 Dec 2026, 21:15"; empty for 0

} // namespace pm
