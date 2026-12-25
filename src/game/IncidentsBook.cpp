// What is remembered of the small things, and its text for the save file. Kinds and
// endings are written by their keys, so a later game with more of them reads it still.
#include "Incidents.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace pm {

IncidentBook::IncidentBook() : last(incidentKinds().size(), -1000), times(incidentKinds().size(), 0) {}

const IncidentEnding& IncidentBook::of(const IncidentDebt& d) const { return incidentKinds()[(size_t)d.kind].endings[(size_t)d.ending]; }

void IncidentBook::add(int kind, int ending, const Vec3& at, uint32_t seed) {
    last[(size_t)kind] = day; ++times[(size_t)kind];
    notes.push_back({ kind, ending, day, at.x, at.z });
    if ((int)notes.size() > kNotes) notes.erase(notes.begin());
    const IncidentEnding& e = incidentKinds()[(size_t)kind].endings[(size_t)ending];
    if (e.after == IncidentAfter::None) return;
    // A price kept low begins at once; whoever has something to say takes a day or three over it.
    const bool now = e.after == IncidentAfter::Discount;
    const int due = now ? day : day + 1 + (int)(seed % 3u);
    debts.push_back({ kind, ending, due, due + (now ? 7 : 9), at.x, at.z });
    if (debts.size() > 24) debts.erase(debts.begin());
}
int IncidentBook::discount(int shop) const {
    int best = 0;
    for (const IncidentDebt& d : debts) {
        const IncidentEnding& e = of(d);
        if (e.after == IncidentAfter::Discount && e.shop == shop && day >= d.due && day <= d.until) best = std::max(best, e.worth);
    }
    return best;
}

std::string IncidentBook::save() const {
    const std::vector<IncidentInfo>& all = incidentKinds();
    char b[160];
    std::snprintf(b, sizeof b, "incidents1 %d %.1f", day, std::max(0.0f, quiet));
    std::string out = b;
    for (size_t i = 0; i < all.size(); ++i) if (times[i] > 0) { std::snprintf(b, sizeof b, " L %s %d %d", all[i].key, last[i], times[i]); out += b; }
    for (const IncidentNote& n : notes) { std::snprintf(b, sizeof b, " N %s %s %d %.0f %.0f", all[(size_t)n.kind].key, all[(size_t)n.kind].endings[(size_t)n.ending].key, n.day, n.x, n.z); out += b; }
    for (const IncidentDebt& d : debts) { std::snprintf(b, sizeof b, " D %s %s %d %d %.0f %.0f", all[(size_t)d.kind].key, all[(size_t)d.kind].endings[(size_t)d.ending].key, d.due, d.until, d.x, d.z); out += b; }
    return out + " .";
}

bool IncidentBook::load(const std::string& text) {
    std::istringstream in(text);
    std::string word;
    IncidentBook b;
    if (!(in >> word >> b.day >> b.quiet) || word != "incidents1" || b.day < 0 || b.day > 1000000 || !(b.quiet >= 0 && b.quiet < 10000.0f)) return false;
    auto place = [](float x, float z) { return std::fabs(x) < 20000.0f && std::fabs(z) < 20000.0f; };
    for (;;) {
        // The full stop is the last thing written: without it the text was cut.
        if (!(in >> word)) return false;
        if (word == ".") break;
        std::string kind, end;
        if (!(in >> kind)) return false;
        const int k = incidentKind(kind);
        if (word == "L") {
            int d = 0, n = 0;
            if (!(in >> d >> n) || n < 1 || n > 100000 || d > b.day) return false;
            if (k >= 0) { b.last[(size_t)k] = d; b.times[(size_t)k] = n; }
        } else if (word == "N") {
            IncidentNote n;
            if (!(in >> end >> n.day >> n.x >> n.z) || !place(n.x, n.z)) return false;
            n.kind = k; n.ending = k < 0 ? -1 : incidentKinds()[(size_t)k].ending(end);
            if (n.ending >= 0 && (int)b.notes.size() < kNotes) b.notes.push_back(n);
        } else if (word == "D") {
            IncidentDebt d;
            if (!(in >> end >> d.due >> d.until >> d.x >> d.z) || !place(d.x, d.z) || d.until < d.due || d.until > b.day + 40) return false;
            d.kind = k; d.ending = k < 0 ? -1 : incidentKinds()[(size_t)k].ending(end);
            if (d.ending >= 0 && b.of(d).after != IncidentAfter::None && b.debts.size() < 24) b.debts.push_back(d);
        } else return false;
    }
    *this = b;
    return true;
}

} // namespace pm
