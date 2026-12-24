// PhoneAppsFacts.cpp - the player's life in counted words, for the handset. See PhoneApps.h.
#include "PhoneApps.h"
#include "Jobs.h"
#include "Journal.h"
#include "Story.h"

namespace pm {
void phoneFacts(PhoneFacts& out, const JobCareer* jobs, const Journal* journal, const StoryBook* story) {
    static const char* const kind[] = { "cab", "courier", "parcels", "bus", "papers", "tow", "guide", "photo", "race", "trial", "harbour", "finds", "cards" };
    static_assert(sizeof kind / sizeof kind[0] == (size_t)kJobKinds, "a word for every kind of job");
    out.clear();
    if (jobs) {
        for (int k = 0; k < kJobKinds; ++k) {
            const JobRecord& r = jobs->record[k];
            const std::string w = kind[k];
            if (r.done) out[w + ".done"] = r.done;
            if (r.failed) out[w + ".failed"] = r.failed;
            if (r.level() > 1) out[w + ".level"] = r.level();
            out["jobs.done"] += r.done;
            out["jobs.failed"] += r.failed;
        }
        out["reputation"] = jobs->reputation;
        out["found"] = jobs->foundCount();
    }
    if (journal) {
        const auto put = [&](const char* w, Stat s, double unit) { const int n = (int)(journal->stat(s) / unit); if (n > 0) out[w] = n; };
        put("busted", Stat::Busted, 1); put("wasted", Stat::Wasted, 1); put("bought", Stat::Bought, 1); put("places", Stat::Places, 1); put("districts", Stat::Districts, 1);
        put("cars", Stat::CarsTaken, 1); put("trains", Stat::TrainsBoarded, 1); put("buses", Stat::BusesBoarded, 1); put("cabs", Stat::CabsTaken, 1); put("swims", Stat::Swims, 1);
        put("lost", Stat::StarsLost, 1); put("moststars", Stat::MostStars, 1); put("walked", Stat::Walked, 1000); put("driven", Stat::Driven, 1000); put("night", Stat::Night, 60); put("wet", Stat::InRain, 60);
        put("highest", Stat::Highest, 1); put("fastest", Stat::TopSpeed, 1);
        out["goals"] = journal->goalsDone();
    }
    if (story) {
        for (const std::string& s : story->done) out["story." + s] = 1;
        for (const std::string& s : story->flags) out["flag." + s] = 1;
        if (!story->mission.empty()) out["now." + story->mission] = 1;
    }
}
} // namespace pm
