// PhotoModeJudge.cpp - what is in a picture, and whether it is any good. See PhotoMode.h.
//
// Nothing looks at pixels: the feed says where things are, the lens says where they fall,
// and the trace says whether a wall stands before them.
#include "PhotoMode.h"
#include <algorithm>
#include <cctype>

namespace pm {
namespace {
std::string lower(std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; }
bool holds(const std::string& text, const char* part) { return lower(text).find(lower(part)) != std::string::npos; }
bool golden(float h) { return (h >= 5.2f && h < 7.8f) || (h >= 17.0f && h < 19.8f); }
bool night(float h) { return h >= 20.5f || h < 5.0f; }
bool wetSky(int s) { return s == 4 || s == 5; }
bool snowSky(const PhotoFeed& f) { return f.sky == 6 || f.sky == 7 || f.snow > 0.35f; }

struct Size { const char* label; float half, tall; };
const Size kSizes[] = {
    { "Vandermeer Building", 28, 290 }, { "Castellane Tower", 26, 240 }, { "Thorne Plaza", 26, 160 }, { "St Aldric's", 24, 90 }, { "Halloran", 14, 86 },
    { "Harlan Terminal", 45, 32 }, { "Aldersey Library", 45, 24 }, { "Court House", 40, 32 }, { "Ashgrove Museum", 50, 24 }, { "Tannery Market", 45, 16 },
    { "Kings Bridge", 60, 84 }, { "Kings Ferry", 16, 16 }, { "Barque Meridian", 14, 30 }, { "Kings Light", 5, 22 }, { "Carousel", 9, 9 }, { "Glasshouse", 12, 10 }, { "Bandstand", 6, 7 },
    { "Boathouse", 9, 7 }, { "Menagerie", 14, 6 }, { "Rock Island", 60, 14 }, { "Long Pier", 20, 7 }, { "Slip Tavern", 7, 9 }, { "Folly", 6, 12 } };
}

PhotoThing photoLandmark(const std::string& label, const Vec3& pos, float top) {
    PhotoThing t;
    t.label = label;
    float half = 10.0f, tall = 10.0f;
    for (const Size& s : kSizes) if (holds(label, s.label)) { half = s.half; tall = s.tall; }
    if (top > 1.0f) tall = top;
    t.half = Vec3(half, 0.5f * tall, half);
    t.pos = Vec3(pos.x, pos.y + 0.5f * tall, pos.z);
    return t;
}

PhotoVerdict judgePhoto(const PhotoFeed& f, const PhotoCamera& c, float aspect) {
    PhotoVerdict v;
    int people = 0, animals = 0;
    if (f.things)
        for (size_t i = 0; i < f.things->size(); ++i) {
            const PhotoThing& t = (*f.things)[i];
            const Vec3 d = t.pos - c.eye;
            const float far_ = length(d);
            if (!std::isfinite(far_) || far_ > (t.kind == PhotoKind::Landmark || t.kind == PhotoKind::Boat ? 2500.0f : 140.0f)) continue;
            // From inside it nobody can say what it is.
            if (std::fabs(d.x) < t.half.x && std::fabs(d.y) < t.half.y && std::fabs(d.z) < t.half.z) continue;
            float x0 = 9, x1 = -9, y0 = 9, y1 = -9, x, y, z;
            int ahead = 0;
            for (int k = 0; k < 8; ++k) {
                const Vec3 p = t.pos + Vec3(k & 1 ? t.half.x : -t.half.x, k & 2 ? t.half.y : -t.half.y, k & 4 ? t.half.z : -t.half.z);
                if (!c.project(p, aspect, x, y, z)) continue;
                ++ahead;
                x0 = std::fmin(x0, x); x1 = std::fmax(x1, x); y0 = std::fmin(y0, y); y1 = std::fmax(y1, y);
            }
            if (ahead < 5) continue;
            const float cx0 = std::fmax(x0, -1.0f), cx1 = std::fmin(x1, 1.0f), cy0 = std::fmax(y0, -1.0f), cy1 = std::fmin(y1, 1.0f);
            if (cx0 >= cx1 || cy0 >= cy1) continue;
            PhotoSeen s;
            s.thing = (int)i; s.kind = t.kind; s.label = t.label; s.doing = t.doing;
            s.x = 0.5f * (cx0 + cx1); s.y = 0.5f * (cy0 + cy1);
            s.wide = 0.5f * (cx1 - cx0); s.high = 0.5f * (cy1 - cy0);
            s.whole = (cx1 - cx0) * (cy1 - cy0) / std::fmax((x1 - x0) * (y1 - y0), 1e-6f) * ((float)ahead / 8.0f);
            s.metres = far_;
            if (std::fmax(s.wide, s.high) < 0.012f) continue;
            // Nine points on it, those that are in the frame: how many can be seen?
            Vec3 r, u;
            c.basis(r, u);
            const float side = std::fmin(t.half.x, t.half.z), thick = std::sqrt(t.half.x * t.half.x + t.half.z * t.half.z) + 0.4f;
            int in = 0, seen = 0;
            for (int k = 0; k < 9; ++k) {
                const Vec3 p = t.pos + Vec3(r.x, 0, r.z) * (0.75f * side * (float)(k % 3 - 1)) + Vec3(0, 0.8f * t.half.y * (float)(k / 3 - 1), 0);
                if (!c.project(p, aspect, x, y, z) || std::fabs(x) > 1.0f || std::fabs(y) > 1.0f) continue;
                ++in;
                const float free = f.trace ? f.trace(c.eye, p, 0.02f) : 1.0f;
                seen += free * length(p - c.eye) >= length(p - c.eye) - thick;
            }
            s.clear = in ? (float)seen / (float)in : 0.0f;
            if (s.clear < 0.2f) continue;
            v.seen.push_back(s);
            people += t.kind == PhotoKind::Person; animals += t.kind == PhotoKind::Animal;
        }
    std::stable_sort(v.seen.begin(), v.seen.end(), [](const PhotoSeen& a, const PhotoSeen& b) { return a.wide * a.high > b.wide * b.high; });

    // What it is of: large, clear, whole, near the middle; and a living thing before a wall.
    float best = 0;
    for (size_t i = 0; i < v.seen.size(); ++i) {
        const PhotoSeen& s = v.seen[i];
        const float size = std::fmin(std::fmax(s.high, s.wide) * 1.6f, 1.0f), mid = 1.0f - 0.35f * std::fmin(std::sqrt(s.x * s.x + s.y * s.y), 1.0f);
        const float w = size * mid * (0.4f + 0.6f * s.clear) * (0.5f + 0.5f * s.whole) * (s.kind == PhotoKind::Landmark ? 0.75f : 1.0f);
        if (w > best) { best = w; v.subject = (int)i; }
    }
    v.level = saturate(1.0f - std::fabs(c.roll) / 0.10f);
    if (std::fabs(c.roll) > 0.30f) v.level = 0.75f;        // that much is on purpose
    const float sky = f.sky >= 2 ? 0.62f : 0.5f;
    v.light = golden(f.hour) ? 1.0f : night(f.hour) ? 0.70f : f.hour > 10.5f && f.hour < 14.5f ? sky - 0.05f : sky + 0.15f;
    if (wetSky(f.sky) || f.sky == 3 || snowSky(f)) v.light = std::fmin(v.light + 0.15f, 1.0f);
    float size = 0, clear = 0, whole = 0;
    if (v.subject >= 0) {
        const PhotoSeen& s = v.seen[(size_t)v.subject];
        auto by = [&](float x, float y) { const float d = std::sqrt((s.x - x) * (s.x - x) + (s.y - y) * (s.y - y)); return saturate(1.0f - (d - 0.10f) / 0.55f); };
        // On a third, or square in the middle if it is wide or symmetrical enough to carry it.
        for (float x : { -0.333f, 0.333f }) for (float y : { -0.333f, 0.0f, 0.333f }) v.place = std::fmax(v.place, by(x, y));
        v.place = std::fmax(v.place, (s.kind == PhotoKind::Landmark ? 0.95f : 0.75f) * by(0, 0));
        const float big = std::fmax(s.wide, s.high);
        size = big < 0.10f ? big * 4.0f : big < 0.30f ? 0.4f + (big - 0.10f) * 3.0f : big < 0.85f ? 1.0f : 1.0f - (big - 0.85f) * 2.0f;
        clear = s.clear; whole = s.whole;
        const float edge = 1.0f - std::fmax(std::fabs(s.x) + s.wide, std::fabs(s.y) + s.high);
        v.space = saturate(0.55f + 4.0f * edge);
    }
    v.points = v.subject < 0 ? (int)(12.0f * v.light + 8.0f * v.level)
                             : (int)std::lround(26.0f * size + 16.0f * clear + 10.0f * whole + 18.0f * v.place + 8.0f * v.level + 12.0f * v.light + 6.0f * v.space + 4.0f * saturate((float)(v.seen.size() - 1) * 0.34f));
    v.points = std::min(std::max(v.points, 0), 100);

    static const char* const kCount[] = { "no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine" };
    auto count = [&](int n) { return n < 10 ? std::string(kCount[n]) : std::string("a crowd of"); };
    if (v.subject >= 0) {
        const PhotoSeen& s = v.seen[(size_t)v.subject];
        std::string name = s.doing == "you" ? "You" : s.kind == PhotoKind::Person ? "Somebody" : s.kind == PhotoKind::Landmark ? s.label : (std::string("aeiou").find(s.label.empty() ? 'x' : s.label[0]) != std::string::npos ? "An " : "A ") + s.label;
        const int moreP = people - (s.kind == PhotoKind::Person), moreA = animals - (s.kind == PhotoKind::Animal);
        std::string and_;
        for (const PhotoSeen& q : v.seen) if (&q != &s && q.kind == PhotoKind::Landmark && and_.empty() && q.high > 0.08f) and_ = q.label;
        v.title = name;
        if (!and_.empty() && s.kind != PhotoKind::Landmark) v.title += " before " + and_;
        if (moreP > 0) v.title += ", " + (moreP == 1 ? std::string("one person") : count(moreP) + " people");
        if (moreA > 0) v.title += moreP > 0 ? " and " + count(moreA) + (moreA == 1 ? " animal" : " animals") : ", " + count(moreA) + (moreA == 1 ? " animal" : " animals");
    } else v.title = night(f.hour) ? "Nothing in particular, at night" : "Nothing in particular";
    v.word = v.subject < 0 ? "There is nobody in it, and nothing. Some people like that."
           : size < 0.5f ? "Go closer. Then go closer again."
           : clear < 0.6f ? "Something stands before it. Take one step to the side."
           : v.level < 0.4f ? "The street does not lean. Straighten it."
           : whole < 0.6f ? "Half of it is somewhere outside the frame."
           : v.place < 0.4f ? "It is neither in the middle nor on a third. It looks lost."
           : v.light < 0.55f ? "The light is flat. Come back an hour before sunset."
           : v.points >= 88 ? "Print it. Do not touch it." : v.points >= 75 ? "Good. You waited for it, and it shows." : "It will do. Look at the edges before you press.";
    return v;
}

// ---- the quest --------------------------------------------------------------------------------
namespace {
enum class More : int { Golden = 0, Night, Rain, Snow, Fog, Third, Middle, Whole, Close, Company, Fine, NoOne };
struct Rule {
    PhotoSubject s;
    int  kind;                        // a PhotoKind; -1 any
    const char* label; const char* doing;       // "" any; words with | between
    float size;                       // the least it takes of the frame, the larger way
    int  many;                        // how many of them
    More more;                        // the third star
    int  need;                        // without this not even one: 0 nothing, 1 night, 2 rain, 3 snow, 4 golden, 5 from above, 6 from below, 7 a long lens, 8 fog, 9 a landmark in it too, 10 an animal too
};
const int Land = (int)PhotoKind::Landmark, Who = (int)PhotoKind::Person, Beast = (int)PhotoKind::Animal, Car = (int)PhotoKind::Vehicle, Rail = (int)PhotoKind::Train, Ship = (int)PhotoKind::Boat;

const std::vector<Rule>& rules() {
    static const std::vector<Rule> all = {
        { { "terminal", "Four Hundred an Hour", "Harlan Terminal, all of its front.", "with people before it" }, Land, "Harlan Terminal", "", .30f, 1, More::Company, 0 },
        { { "vandermeer", "The Tall One", "The Vandermeer Building. You will have to step back.", "from toe to tip" }, Land, "Vandermeer Building", "", .45f, 1, More::Whole, 0 },
        { { "castellane", "A Crown, Slightly Bent", "The Castellane Tower.", "after dark" }, Land, "Castellane", "", .40f, 1, More::Night, 0 },
        { { "thorne", "Somebody Else's Sky", "Thorne Plaza, and what is in its glass.", "with the low sun on it" }, Land, "Thorne Plaza", "", .40f, 1, More::Golden, 0 },
        { { "library", "Quiet, Please", "The Aldersey Library.", "square in the middle" }, Land, "Aldersey", "", .35f, 1, More::Middle, 0 },
        { { "cathedral", "Sixty Saints and One Cat", "St Aldric's Cathedral, from the street.", "in the snow" }, Land, "St Aldric", "", .40f, 1, More::Snow, 0 },
        { { "wedge", "A Slice of Pie", "The Halloran Building, thin end first.", "on a third of the frame" }, Land, "Halloran", "", .40f, 1, More::Third, 0 },
        { { "museum", "Room for a Picture", "The Ashgrove Museum of Art.", "with visitors" }, Land, "Ashgrove", "", .35f, 1, More::Company, 0 },
        { { "court", "All Is a Short Word", "The Vandermeer Court House.", "square in the middle" }, Land, "Court House", "", .35f, 1, More::Middle, 0 },
        { { "market", "Before the Fish", "Tannery Market.", "in the first light or the last" }, Land, "Tannery Market", "", .30f, 1, More::Golden, 0 },
        { { "bridge", "Do Not Look Down", "Kings Bridge, with a tower of it.", "in fog" }, Land, "Kings Bridge|Bridge", "", .30f, 1, More::Fog, 0 },
        { { "ferryhouse", "We Will Probably Sink", "The house of the Kings Ferry.", "in the rain" }, Land, "Kings Ferry", "", .25f, 1, More::Rain, 0 },
        { { "barque", "She Is Not for Sale", "The barque Meridian at her pier.", "with every mast in it" }, Land, "Barque Meridian|Meridian", "", .35f, 1, More::Whole, 0 },
        { { "light", "Kings Light", "The lighthouse at the marina.", "when it is lit" }, Land, "Kings Light", "", .20f, 1, More::Night, 0 },
        { { "carousel", "The Horse With One Ear", "The carousel in Hamilton Green.", "with somebody by it" }, Land, "Carousel", "", .30f, 1, More::Company, 0 },
        { { "glasshouse", "Always Summer", "The glasshouse.", "in the snow" }, Land, "Glasshouse", "", .30f, 1, More::Snow, 0 },
        { { "bandstand", "No Concert Today", "The bandstand in the park.", "with nobody at all" }, Land, "Bandstand", "", .25f, 1, More::NoOne, 0 },
        { { "island", "The Rock", "Rock Island, from the shore.", "in the first light or the last" }, Land, "Rock Island", "", .15f, 1, More::Golden, 0 },
        { { "longpier", "As Far as It Goes", "The Long Pier over in Breakwater.", "in fog" }, Land, "Long Pier", "", .15f, 1, More::Fog, 0 },
        { { "tavern", "Last Orders", "The Slip Tavern.", "after dark" }, Land, "Slip Tavern", "", .25f, 1, More::Night, 0 },
        { { "pigeon", "Everybody Photographs the Pigeon", "A pigeon. Go on.", "close enough to see what it thinks" }, Beast, "pigeon", "", .08f, 1, More::Close, 0 },
        { { "flock", "A Meeting", "Four pigeons or more, in one frame.", "a picture worth 75 points" }, Beast, "pigeon", "", .02f, 4, More::Fine, 0 },
        { { "gull", "That Was My Sandwich", "A seagull.", "in the rain" }, Beast, "seagull", "", .07f, 1, More::Rain, 0 },
        { { "crow", "He Knows Something", "A crow.", "on a third of the frame" }, Beast, "crow", "", .07f, 1, More::Third, 0 },
        { { "dog", "Six Leads, Five Dogs", "A dog.", "with whoever holds the other end" }, Beast, "dog", "", .15f, 1, More::Company, 0 },
        { { "cat", "Not Interested", "A cat.", "close" }, Beast, "cat", "", .10f, 1, More::Close, 0 },
        { { "rat", "A Local", "A rat. It lives here. You are visiting.", "after dark" }, Beast, "rat", "", .04f, 1, More::Night, 0 },
        { { "sax", "Something Slow", "Somebody who plays the saxophone.", "after dark" }, Who, "", "sax", .25f, 1, More::Night, 0 },
        { { "violin", "Coins in the Case", "A violin, in use.", "on a third of the frame" }, Who, "", "violin", .25f, 1, More::Third, 0 },
        { { "buckets", "Percussion, Hardware", "The one who drums on buckets.", "with an audience" }, Who, "", "buckets", .25f, 1, More::Company, 0 },
        { { "newspaper", "Page Two", "Somebody with a newspaper.", "a picture worth 75 points" }, Who, "", "paper|sit paper", .25f, 1, More::Fine, 0 },
        { { "asleep", "The 5:42 Has Gone", "Somebody asleep, sitting up.", "close, and quietly" }, Who, "", "sit doze", .25f, 1, More::Close, 0 },
        { { "cook", "Two Hundred Eggs", "A cook at work.", "on a third of the frame" }, Who, "", "cook", .25f, 1, More::Third, 0 },
        { { "barber", "He Is Over It", "A barber, scissors in the air.", "from head to foot" }, Who, "", "barber", .25f, 1, More::Whole, 0 },
        { { "chess", "White to Move", "Two who sit at one table.", "a picture worth 75 points" }, Who, "", "sit table|sit talk", .15f, 2, More::Fine, 0 },
        { { "dance", "The Management Has Clearly Never Tried", "Somebody dancing.", "from head to foot" }, Who, "", "dance", .30f, 1, More::Whole, 0 },
        { { "ball", "Next Basket Wins", "Somebody with a ball.", "in the first light or the last" }, Who, "", "dribble", .25f, 1, More::Golden, 0 },
        { { "rival", "Another Photographer", "Somebody taking a picture. Of you, perhaps.", "square in the middle" }, Who, "", "photo", .25f, 1, More::Middle, 0 },
        { { "crowd", "Rush Hour", "Eight people in one frame.", "a picture worth 75 points" }, Who, "", "", .03f, 8, More::Fine, 0 },
        { { "rain", "Weather for Ducks", "Somebody in the rain.", "a picture worth 75 points" }, Who, "", "", .25f, 1, More::Fine, 2 },
        { { "self", "You Were Here", "Yourself, with something from the map behind you.", "a picture worth 75 points" }, Who, "", "you", .20f, 1, More::Fine, 9 },
        { { "friend", "A Good Boy, and You", "Yourself, and any animal that will stand for it.", "close" }, Who, "", "you", .20f, 1, More::Close, 10 },
        { { "cab", "Off Duty", "A cab.", "after dark" }, Car, "cab|taxi", "", .25f, 1, More::Night, 0 },
        { { "elevated", "Mind the Doors", "A train of the elevated line, from below or from beside.", "in the first light or the last" }, Rail, "elevated", "", .20f, 1, More::Golden, 0 },
        { { "subway", "Leaves on the Line", "A train under the ground.", "with somebody waiting" }, Rail, "subway", "", .20f, 1, More::Company, 0 },
        { { "boat", "Regards Good Weather as a Trick", "Anything afloat.", "in fog" }, Ship, "", "", .10f, 1, More::Fog, 0 },
        { { "above", "Six Dark Dials", "Anything on the map, from higher than a hundred metres.", "after dark" }, Land, "", "", .08f, 1, More::Night, 5 },
        { { "below", "A Stiff Neck", "A tower from its foot, looking up.", "square in the middle" }, Land, "Building|Tower|Plaza|Cathedral", "", .50f, 1, More::Middle, 6 },
        { { "far", "Eleven Blocks Off", "Anything on the map through a long lens, from more than 400 metres.", "in the first light or the last" }, Land, "", "", .15f, 1, More::Golden, 7 } };
    return all;
}
bool any(const std::string& text, const char* words, bool exact) {
    if (!*words) return true;
    const std::string w = words;
    for (size_t at = 0; at <= w.size();) {
        const size_t end = std::min(w.find('|', at), w.size());
        const std::string one = w.substr(at, end - at);
        if (exact ? text == one : holds(text, one.c_str())) return true;
        at = end + 1;
    }
    return false;
}
}

const std::vector<PhotoSubject>& photoSubjects() {
    static const std::vector<PhotoSubject> all = [] { std::vector<PhotoSubject> v; for (const Rule& r : rules()) v.push_back(r.s); return v; }();
    return all;
}

int photoStars(int subject, const PhotoFeed& f, const PhotoCamera& c, const PhotoVerdict& v) {
    const Rule& r = rules()[(size_t)subject];
    const PhotoSeen* best = nullptr;
    int many = 0, people = 0, others = 0;
    bool land = false, beast = false;
    for (const PhotoSeen& s : v.seen) {
        people += s.kind == PhotoKind::Person; land = land || (s.kind == PhotoKind::Landmark && s.high > 0.06f); beast = beast || s.kind == PhotoKind::Animal;
        const bool fits = (r.kind < 0 || (int)s.kind == r.kind) && any(s.label, r.label, false) && any(s.doing, r.doing, true) && std::fmax(s.wide, s.high) >= r.size && s.clear >= 0.45f;
        if (r.need == 7 && s.metres < 400.0f) continue;
        if (!fits) continue;
        ++many;
        if (!best || s.wide * s.high > best->wide * best->high) best = &s;
    }
    if (!best || many < r.many) return 0;
    others = people - (r.kind == Who ? many : 0);
    switch (r.need) {
    case 2: if (!wetSky(f.sky)) return 0; break;
    case 5: if (c.eye.y < 100.0f) return 0; break;
    case 6: if (c.pitch < 0.52f) return 0; break;
    case 7: if (c.mm < 84.0f) return 0; break;
    case 9: if (!land) return 0; break;
    case 10: if (!beast) return 0; break;
    default: break;
    }
    int n = 1;
    // The second for a clean picture, the third for the special wish; neither waits for the other.
    if (best->clear > 0.7f && v.level > 0.5f && v.points >= 58) ++n;
    const float big = std::fmax(best->wide, best->high);
    const bool third = std::fabs(std::fabs(best->x) - 0.333f) < 0.15f, middle = std::fabs(best->x) < 0.09f && v.level > 0.6f;
    bool wish = false;
    switch (r.more) {
    case More::Golden:  wish = golden(f.hour); break;
    case More::Night:   wish = night(f.hour); break;
    case More::Rain:    wish = wetSky(f.sky); break;
    case More::Snow:    wish = snowSky(f); break;
    case More::Fog:     wish = f.sky == 3; break;
    case More::Third:   wish = third; break;
    case More::Middle:  wish = middle; break;
    case More::Whole:   wish = best->whole > 0.97f; break;
    case More::Close:   wish = big > (r.kind == Who ? 0.55f : 0.30f); break;
    case More::Company: wish = others > 0; break;
    case More::Fine:    wish = v.points >= 75; break;
    case More::NoOne:   wish = people == 0; break;
    }
    return n + wish;
}

} // namespace pm
