// DriversWords.cpp - which line it is, and whether this is the moment for one.
#include "DriversWords.h"
#include <algorithm>

namespace pm {

const std::vector<DriversWords::Line>& DriversWords::lines() {
    static const std::vector<Line> all = [] {
        std::vector<Line> l;
        for (const auto* sheets : { &driverSheetsRoad(), &driverSheetsPlayer(), &driverSheetsKinds() })
            for (const DriverSheet& s : *sheets) for (const char* t : s.lines) l.push_back({ t, s.on, s.who });
        return l;
    }();
    return all;
}

int DriversWords::pick(DriverOn on, DriverKind who, float random, const std::map<uint32_t, double>& said, double now, double rest) {
    const std::vector<Line>& all = lines();
    // By occasion, so that a word costs a look at twenty lines and not at all of them.
    static const std::vector<std::vector<int>> by = [&] {
        std::vector<std::vector<int>> b((size_t)kDriverOns);
        for (int i = 0; i < (int)all.size(); ++i) b[(size_t)all[(size_t)i].on].push_back(i);
        return b;
    }();
    float sum = 0.0f;
    std::vector<std::pair<int, float>> may;
    for (int i : by[(size_t)on]) {
        const Line& l = all[(size_t)i];
        if (!(l.who & driverwho::bit(who))) continue;
        const auto heard = said.find((uint32_t)i);
        if (heard != said.end() && now - heard->second < rest) continue;
        const float w = l.who == driverwho::any ? 1.0f : 9.0f;             // their own before anybody's
        may.push_back({ i, w }); sum += w;
    }
    float u = random * sum;
    for (const auto& m : may) { if (u < m.second) return m.first; u -= m.second; }
    return may.empty() ? -1 : may.back().first;
}

bool Drivers::say(Driver& d, int on, DriverTone tone, float rest, float carry, const Vec3* at) {
    if (!talkative || !d.close) return false;
    // The windows are up when it pours, and nobody talks over himself.
    const double now = m_f.seconds;
    if (now - d.spoke < (double)rest || (rest > 0.0f && (now - m_spoken < 1.1 || m_speech.size() >= 3))) return false;
    if (m_f.rain > 0.5f && tone == DriverTone::Mutter) carry *= 0.6f;
    const Vec3 head = at ? *at : d.pos + Vec3(0, 1.05f, 0);
    const float away = lengthXZ(head - m_f.player);
    if (away > carry) return false;
    const int line = DriversWords::pick((DriverOn)on, d.kind, d.roll(), m_said, now);
    if (line < 0) return false;
    m_said[(uint32_t)line] = now; d.spoke = now; m_spoken = now;
    for (DriverSpeech& s : m_speech) if (s.id == d.id) s.age = s.lasts;    // the new sentence takes the place of the old one
    DriverSpeech s;
    s.id = d.id; s.text = DriversWords::lines()[(size_t)line].text; s.tone = tone; s.head = head; s.carry = carry; s.away = away;
    s.lasts = clampf(1.3f + 0.055f * (float)s.text.size(), 1.8f, 5.5f);
    m_speech.push_back(s);
    ++counts.words;
    return true;
}

} // namespace pm
