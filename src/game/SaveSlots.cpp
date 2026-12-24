#include "SaveSlots.h"
#include "Settings.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <ctime>
#include <filesystem>

namespace pm {
namespace {
// Save.cpp reads lines of 255 letters and would take the rest of a longer one for a
// line of its own, so nothing written here comes near that.
constexpr size_t kChunk = 180;

std::string oneLine(const std::string& s, size_t most) {
    std::string out;
    for (char c : s) if ((unsigned char)c >= 32 && out.size() < most) out += c;
    return out;
}

std::string extraText(const SlotExtra& x) {
    std::string s = "slot-place " + oneLine(x.place, 60) + "\nslot-money " + std::to_string(x.money) +
                    "\nslot-played " + std::to_string(x.played) + "\nslot-when " + std::to_string(x.when) + "\n";
    for (const SlotNote& n : x.notes)
        for (const std::string& line : textLines(n.text))
            for (size_t at = 0; at < line.size(); at += kChunk)
                s += (at ? "more " : "note ") + n.name + " |" + line.substr(at, kChunk) + "\n";
    return s;
}

SlotExtra parseExtra(const std::string& text) {
    SlotExtra x;
    std::string last;
    for (const std::string& line : textLines(text)) {
        std::string rest;
        const std::string what = firstWord(line, rest);
        double v = 0;
        if (what == "slot-place") x.place = oneLine(rest, 60);
        else if (what == "slot-money" && readNumber(rest, v)) x.money = (int)std::min(std::max(v, -2.0e9), 2.0e9);
        else if (what == "slot-played" && readNumber(rest, v)) x.played = std::min(std::max(v, 0.0), 1.0e10);
        // The year 3000 is as far as localtime goes.
        else if (what == "slot-when" && readNumber(rest, v)) x.when = v > 0 && v < 3.2e10 ? (int64_t)v : 0;
        else if (what == "note" || what == "more") {
            // The bar keeps the blanks a line begins with.
            std::string body;
            const std::string name = firstWord(rest, body);
            const size_t bar = line.find('|');
            if (name.empty() || bar == std::string::npos) continue;
            const std::string piece = line.substr(bar + 1);
            SlotNote* n = nullptr;
            for (SlotNote& k : x.notes) if (k.name == name) n = &k;
            if (!n) { x.notes.push_back({ name, {} }); n = &x.notes.back(); }
            if (what == "more" && !n->text.empty() && last == name) n->text.pop_back();
            n->text += piece + "\n";
            last = name;
        }
    }
    return x;
}
} // namespace

void SlotExtra::keep(const std::string& name, const std::string& text) {
    for (SlotNote& n : notes) if (n.name == name) { n.text = text; return; }
    notes.push_back({ name, text });
}
const std::string* SlotExtra::find(const std::string& name) const {
    for (const SlotNote& n : notes) if (n.name == name) return &n.text;
    return nullptr;
}

void SaveSlots::open(const std::string& folder, const std::string& old) {
    m_folder = folder;
    m_slot.assign((size_t)kSlots, SlotInfo());
    for (int i = 0; i < kSlots; ++i) {
        SlotInfo& s = m_slot[(size_t)i];
        s.id = i;
        s.kind = i == kAuto ? SaveKind::Auto : i == kOld ? SaveKind::Old : SaveKind::Own;
        s.path = i == kOld ? old : folder + (i == kAuto ? "/auto.sav" : "/slot" + std::to_string(i) + ".sav");
    }
    refresh();
}

void SaveSlots::refresh() { for (SlotInfo& s : m_slot) look(s); }

void SaveSlots::look(SlotInfo& s) const {
    s.world = WorldSave();
    s.extra = SlotExtra();
    s.trouble.clear();
    s.sound = false;
    std::error_code ec;
    s.used = std::filesystem::is_regular_file(s.path, ec);
    if (!s.used) return;
    std::string text, why;
    if (readTextFile(s.path.c_str(), text, why)) {
        s.extra = parseExtra(text);
        s.extra.notes.clear();
        s.sound = loadWorld(s.path.c_str(), s.world, why);
    }
    s.trouble = why;
    if (s.extra.when == 0) {
        // The old kind does not say when; the disk does.
        const auto t = std::filesystem::last_write_time(s.path, ec);
        if (!ec) {
            const auto age = std::filesystem::file_time_type::clock::now() - t;
            s.extra.when = (int64_t)std::time(nullptr) - std::chrono::duration_cast<std::chrono::seconds>(age).count();
        }
    }
}

int SaveSlots::newest() const {
    int best = -1;
    for (const SlotInfo& s : m_slot)
        if (s.sound && (best < 0 || s.extra.when > m_slot[(size_t)best].extra.when)) best = s.id;
    return best;
}
int SaveSlots::firstFree() const {
    for (const SlotInfo& s : m_slot) if (s.kind == SaveKind::Own && !s.used) return s.id;
    return -1;
}

bool SaveSlots::write(int id, const WorldSave& w, const SlotExtra& x, std::string& error) {
    if (!valid(id) || m_slot.empty()) { error = "no such slot"; return false; }
    SlotInfo& s = m_slot[(size_t)id];
    std::error_code ec;
    if (s.kind != SaveKind::Old) std::filesystem::create_directories(m_folder, ec);
    // The day first, by the one who knows how; then the lines after it. A day that
    // cannot be read back (a position that is not a number) must not cost the old one.
    const std::string trial = s.path + ".try";
    std::string text;
    WorldSave back;
    const bool good = saveWorld(trial.c_str(), w, error) && loadWorld(trial.c_str(), back, error) &&
                      readTextFile(trial.c_str(), text, error);
    std::filesystem::remove(trial, ec);
    if (!good || !writeTextFile(s.path.c_str(), text + extraText(x), error)) return false;
    look(s);
    m_since = 0.0;
    return s.sound;
}

bool SaveSlots::read(int id, WorldSave& w, SlotExtra& x, std::string& error) const {
    if (!valid(id) || m_slot.empty()) { error = "no such slot"; return false; }
    const std::string& path = m_slot[(size_t)id].path;
    std::string text;
    WorldSave got;
    if (!loadWorld(path.c_str(), got, error) || !readTextFile(path.c_str(), text, error)) return false;
    w = got;
    x = parseExtra(text);
    return true;
}

bool SaveSlots::erase(int id, std::string& error) {
    if (!valid(id) || m_slot.empty()) { error = "no such slot"; return false; }
    std::error_code ec;
    std::filesystem::remove(m_slot[(size_t)id].path, ec);
    look(m_slot[(size_t)id]);
    if (!m_slot[(size_t)id].used) return true;
    error = "cannot remove " + m_slot[(size_t)id].path;
    return false;
}

bool SaveSlots::autosaveDue(float dt, float minutes, bool calm) {
    m_since += std::max(dt, 0.0f);
    if (minutes <= 0.0f || m_since < 60.0 * minutes || !calm) return false;
    m_since = 0.0;           // also when the save fails: not again every frame
    return true;
}

const wchar_t* saveDistrict(const WorldSave& w) {
    return w.newYork ? L"New York" : w.timesSquare ? L"Times Square" : L"Washington Square";
}
std::wstring slotTitle(const SlotInfo& s) {
    if (s.kind == SaveKind::Auto) return L"Saved by itself";
    if (s.kind == SaveKind::Old) return L"Quick save";
    return L"Slot " + std::to_wstring(s.id);
}
std::wstring dateText(int64_t when) {
    if (when <= 0) return {};
    const std::time_t t = (std::time_t)when;
    std::tm tm = {};
    if (localtime_s(&tm, &t) != 0) return {};
    const wchar_t* month[] = { L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun", L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec" };
    wchar_t b[48];
    std::swprintf(b, 48, L"%d %ls %d, %02d:%02d", tm.tm_mday, month[tm.tm_mon], tm.tm_year + 1900, tm.tm_hour, tm.tm_min);
    return b;
}

} // namespace pm
