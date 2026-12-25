// TalesScript.cpp - reads the tales. The script is plain lines:
//
//   @tale key | Title | picture | what the notebook says before it has begun
//   @cast id | Name | trade | look | r g b | how they stand | about
//   @later id need | what is added to `about`
//   @paper key kind picture | title | text, '/' for a new line | foot
//   @page key | title | text                        a page of the notebook
//   @msg id need | text                             comes to the handset once `need` holds
//   @trace need | id or thing | place | hours | what is said or read | more
//   @talk need | id | place | hours                 small talk between the errands: lines `id: text` follow
//   @end need | title | text                        the first that holds is how it ended
//   @mission key | Title | id place | hours | pay | need
//   = text                                          the errand, for the notebook
//   + text      +[need] text                        what is known once it is done
//   > act [id] place [name=value ...] | goal        a step. `_` in a value is a space
//   id: text    id [need]: text                     said when the step is done
//   ~id: text                                       said over it; for `listen`, what is heard
//   ? flag | answer                                 a question; `-` for an answer that is wrong
//   & place [id or thing] | what the use key does | a riddle       a stop of a round
//   ! id: text                                      a round of a quarrel, then its answers:
//   * text      . text      x text                  one that calms, one that does little, one that does harm
//
// What is said after an answer or a stop belongs to it. `#` begins a remark. A need
// is words with "," for and, "/" for or, "!" for not; a word is an answer's flag or a
// mission's key, of this tale, or of another with that tale's key and a dot before it.
#include "Tales.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace pm {
namespace {
using Words = std::vector<std::string>;

std::string trim(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
Words split(const std::string& s, char by) {
    Words out;
    for (size_t at = 0; at <= s.size();) {
        const size_t end = std::min(s.find(by, at), s.size());
        out.push_back(trim(s.substr(at, end - at)));
        at = end + 1;
    }
    return out;
}
Words words(const std::string& s) {
    Words out;
    for (std::string& w : split(s, ' ')) if (!w.empty()) out.push_back(w);
    return out;
}
std::string spaced(std::string s) { std::replace(s.begin(), s.end(), '_', ' '); return s; }
std::string broken(std::string s) {
    for (size_t at; (at = s.find(" / ")) != std::string::npos;) s.replace(at, 3, "\n");
    return s;
}
void hours(const std::string& s, float& a, float& b) {
    const size_t cut = s.find('-');
    if (cut == std::string::npos) return;
    a = (float)std::atof(s.c_str());
    b = (float)std::atof(s.c_str() + cut + 1);
}
template <size_t N> int nameIn(const char* const (&names)[N], const std::string& s) {
    for (size_t i = 0; i < N; ++i) if (s == names[i]) return (int)i;
    return -1;
}
const char* const kActs[kTaleActs] = { "go", "talk", "follow", "escape", "carry", "find", "photo", "wait", "reach", "protect", "chase", "choose", "buy", "listen",
                                       "call", "round", "calm", "hand", "play", "watch", "hide", "sail", "cab" };
const char* const kThings[kTaleThings] = { "none", "case", "horn", "sheet", "letter", "parcel", "bundle", "crate", "tin", "lamp", "tile", "pot", "basket", "sack", "seeds", "hive", "jar", "pizza", "box",
                                           "bicycle", "bell", "hat", "dress", "notebook", "key", "radio", "plaque", "poster", "board", "planter", "table", "stand", "chairs", "flowers", "marker" };
const char* const kKinds[(int)TalePaperKind::Count] = { "letter", "news", "poster", "ledger", "score", "photo" };
const char* const kPictures[(int)TalePicture::Count] = { "none", "horn", "house", "chess", "tunnel", "pot", "cab", "garden", "night", "oven", "boat", "stage", "press" };
const char* const kHands[(int)TaleHandKind::Count] = { "echo", "valves", "lock", "needle", "steady" };
const char* const kGames[kTaleGames] = { "chess", "draughts", "darts", "pool", "hoops", "fishing" };
const char* const kRides[(int)Travel::Count] = { "foot", "swim", "car", "train", "bus", "cab" };

constexpr size_t kBreath = 215;                  // letters of one line, at the largest letters in the smallest window

struct Reader {
    Tale t;
    std::vector<std::string>& errors;
    TaleMission* mission = nullptr;
    TaleStep*  step = nullptr;
    TaleLines* to = nullptr;                     // where what is said next belongs
    TaleRound* round = nullptr;
    std::string at;

    void wrong(const std::string& why) { if (errors.size() < 60) errors.push_back(t.key + ": " + why + ": " + at.substr(0, 90)); }
    int who(const std::string& id) {
        for (size_t i = 0; i < t.people.size(); ++i) if (t.people[i].id == id) return (int)i;
        return -1;
    }
    template <size_t N> int one(const char* const (&names)[N], const std::string& s, const char* what) {
        const int i = nameIn(names, s);
        if (i < 0) wrong(std::string("no such ") + what + " '" + s + "'");
        return std::max(i, 0);
    }

    void at_(const std::string& line) {
        Words f = split(line, '|');
        Words head = words(f[0]);
        const std::string kind = head[0];
        head.erase(head.begin());
        auto need = [&](size_t n) { if (f.size() < n) { wrong("too short"); f.resize(n); } };
        auto first = [&]() { return head.empty() ? std::string() : head[0]; };
        step = nullptr; to = nullptr; round = nullptr;
        if (kind == "@tale") {
            need(4);
            t.key = first(); t.title = f[1]; t.picture = (TalePicture)one(kPictures, f[2], "picture"); t.blurb = f[3];
            TalePerson you;
            you.id = "you"; you.name = "You"; you.colour = Vec3(0.80f, 0.86f, 0.94f);
            t.people.push_back(you);
        } else if (kind == "@cast") {
            need(7);
            TalePerson p;
            p.id = first(); p.name = f[1]; p.trade = f[2]; p.look = std::atoi(f[3].c_str()); p.act = f[5]; p.about = f[6];
            const Words c = words(f[4]);
            if (c.size() == 3) p.colour = Vec3((float)std::atof(c[0].c_str()), (float)std::atof(c[1].c_str()), (float)std::atof(c[2].c_str())); else wrong("a colour is three numbers");
            t.people.push_back(p);
        } else if (kind == "@later") {
            need(2);
            const int w = who(first());
            if (w < 1 || head.size() < 2) return wrong("later than who and what");
            t.people[(size_t)w].later.push_back({ w, f[1], head[1] });
        } else if (kind == "@paper") {
            need(4);
            TalePaper p;
            p.key = first(); p.title = f[1]; p.text = broken(f[2]); p.foot = broken(f[3]);
            if (head.size() > 1) p.kind = (TalePaperKind)one(kKinds, head[1], "kind of paper");
            if (head.size() > 2) p.picture = (TalePicture)one(kPictures, head[2], "picture");
            t.papers.push_back(p);
        } else if (kind == "@page") {
            need(3);
            t.pages.push_back({ first(), f[1], f[2] });
        } else if (kind == "@msg") {
            need(2);
            TaleMessage g;
            g.who = who(first());
            if (g.who < 1 || head.size() < 2) return wrong("a message from nobody");
            g.need = head[1]; g.text = f[1];
            g.key = t.key + "." + std::to_string(t.messages.size());
            t.messages.push_back(g);
        } else if (kind == "@trace") {
            need(5);
            TaleTrace r;
            r.need = first(); r.who = who(f[1]); r.place = f[2];
            if (r.who < 0) r.thing = (TaleThing)one(kThings, f[1], "thing");
            hours(f[3], r.hour0, r.hour1);
            for (size_t i = 4; i < f.size(); ++i) { TaleLine l; l.who = std::max(r.who, 0); l.text = f[i]; breathe(l, r.says); }
            t.traces.push_back(r);
        } else if (kind == "@talk") {
            need(4);
            TaleTrace r;
            r.need = first(); r.who = who(f[1]); r.place = f[2];
            if (r.who < 1) { wrong("a talk with nobody"); r.who = 1; }
            hours(f[3], r.hour0, r.hour1);
            t.traces.push_back(r);
            to = &t.traces.back().says;
        } else if (kind == "@end") {
            need(3);
            t.endings.push_back({ first(), f[1], f[2] });
        } else if (kind == "@mission") {
            need(6);
            TaleMission m;
            m.key = first(); m.title = f[1]; m.need = f[5];
            const Words g = words(f[2]);
            if (g.size() == 2) { m.giver = who(g[0]); m.place = g[1]; }
            if (m.giver < 1 || m.place.empty()) { wrong("nobody gives it"); m.giver = 1; }
            hours(f[3], m.hour0, m.hour1);
            m.reward = std::atoi(f[4].c_str());
            // One after another, unless it says otherwise.
            if (m.need.empty() && !t.missions.empty()) m.need = t.missions.back().key;
            t.missions.push_back(m);
            mission = &t.missions.back();
        } else wrong("what is this");
    }

    void step_(const std::string& line) {
        const Words f = split(line, '|'), w = words(f[0]);
        if (!mission || w.empty() || f.size() < 2) return wrong("a step of nothing");
        mission->steps.emplace_back();
        step = &mission->steps.back();
        to = &step->lines;
        round = nullptr;
        TaleStep& s = *step;
        s.act = (TaleAct)one(kActs, w[0], "act");
        s.goal = f[1];
        for (size_t i = 1; i < w.size(); ++i) {
            const size_t eq = w[i].find('=');
            if (eq == std::string::npos) {
                if (const int p = who(w[i]); p >= 0) s.who = p;
                else if (w[i] == "drive") s.wheels = true;
                else if (w[i] == "blind") s.blind = true;
                else if (w[i] == "win") s.win = true;
                else if (s.place.empty()) s.place = w[i];
                else wrong("one place too many");
                continue;
            }
            const std::string k = w[i].substr(0, eq), v = w[i].substr(eq + 1);
            const float n = (float)std::atof(v.c_str());
            if (k == "need") s.need = v;
            else if (k == "from") s.from = v;
            else if (k == "with") { s.with = who(v); if (s.with < 0) wrong("with nobody"); }
            else if (k == "thing") s.thing = spaced(v);
            else if (k == "shape") s.shape = (TaleThing)one(kThings, v, "thing");
            else if (k == "hours") hours(v, s.hour0, s.hour1);
            else if (k == "slack") s.slack = n;
            else if (k == "size") s.size = n;
            else if (k == "purse") s.purse = (int)n;
            else if (k == "shop") s.shop = (int)n;
            else if (k == "item") s.item = (int)n;
            else if (k == "times") s.times = (int)n;
            else if (k == "code") s.code = v;
            else if (k == "ride") s.ride = (Travel)one(kRides, v, "way to ride");
            else if (k == "hand") s.hand = (TaleHandKind)one(kHands, v, "work for the hands");
            else if (k == "game") s.game = (TaleGame)one(kGames, v, "game");
            else if (k == "paper") s.paper = v;
            else if (k == "page") s.page = v;
            else wrong("no such word '" + k + "'");
        }
        // Whoever rings, or quarrels, has no need of a place; a map does.
        if (s.place.empty()) s.place = mission->place;
        if (s.item >= 0) s.item += 100 * s.shop;
    }

    // More than the strip holds is said in two breaths, cut where a sentence ends.
    void breathe(TaleLine l, TaleLines& into) {
        while (l.text.size() > kBreath) {
            size_t cut = 0;
            for (size_t i = 40; i + 40 < l.text.size() && i < kBreath; ++i)
                if (l.text[i] == ' ' && std::strchr(".!?", l.text[i - 1]) && (!cut || std::max(i, l.text.size() - i) < std::max(cut, l.text.size() - cut))) cut = i;
            if (!cut) { wrong("too long, and nowhere to breathe"); break; }
            TaleLine half = l;
            half.text = l.text.substr(0, cut);
            l.text = l.text.substr(cut + 1);
            into.push_back(half);
        }
        into.push_back(l);
    }

    void said(const std::string& line) {
        const bool way = line[0] == '~';
        const size_t colon = line.find(':');
        if (colon == std::string::npos) return wrong("neither said nor done");
        std::string name = trim(line.substr(way ? 1 : 0, colon - (way ? 1 : 0)));
        TaleLine l;
        const size_t open = name.find('[');
        if (open != std::string::npos) {
            l.need = name.substr(open + 1, name.find(']') - open - 1);
            name = trim(name.substr(0, open));
        }
        l.who = who(name);
        l.text = trim(line.substr(colon + 1));
        if (l.who < 0) { l.who = 0; wrong("nobody of that name"); }
        if ((way && !step) || (!way && !to)) return wrong("said by the way");
        breathe(l, way ? step->onWay : *to);
    }

    void line(const std::string& raw) {
        const std::string l = trim(raw);
        at = l;
        if (l.empty() || l[0] == '#') return;
        const std::string rest = trim(l.substr(1));
        switch (l[0]) {
        case '@': at_(l); return;
        case '>': step_(rest); return;
        case '=': if (mission) mission->brief = rest; else wrong("an errand of nobody"); return;
        case '+': {
            if (!mission) return wrong("known of nothing");
            TaleLine k;
            k.text = rest;
            if (!rest.empty() && rest[0] == '[') { const size_t e = rest.find(']'); k.need = rest.substr(1, e - 1); k.text = trim(rest.substr(e + 1)); }
            mission->known.push_back(k);
            return;
        }
        case '?': {
            const Words f = split(rest, '|');
            if (!step || f.size() < 2) return wrong("no question");
            step->options.push_back({ f[1], f[0] == "-" ? "" : f[0], {}, 0 });
            to = &step->options.back().reply;
            return;
        }
        case '&': {
            const Words f = split(rest, '|'), w = words(f[0]);
            if (!step || w.empty() || f.size() < 2) return wrong("no stop");
            TaleStop s;
            s.place = w[0];
            s.prompt = f[1];
            if (f.size() > 2) s.hint = f[2];
            if (w.size() > 1 && (s.who = who(w[1])) < 0) s.thing = (TaleThing)one(kThings, w[1], "thing");
            step->stops.push_back(s);
            to = &step->stops.back().lines;
            return;
        }
        case '!': {
            const size_t colon = rest.find(':');
            if (!step || colon == std::string::npos) return wrong("nobody shouts");
            TaleRound r;
            r.who = who(trim(rest.substr(0, colon)));
            r.text = trim(rest.substr(colon + 1));
            if (r.who < 0) { r.who = 0; wrong("nobody of that name"); }
            step->rounds.push_back(r);
            round = &step->rounds.back();
            to = nullptr;
            return;
        }
        case '*': case '.': case 'x':
            if (l.size() > 1 && l[1] == ' ' && round) {
                round->options.push_back({ rest, "", {}, l[0] == '*' ? 1 : l[0] == '.' ? 0 : -1 });
                to = &round->options.back().reply;
                return;
            }
            break;
        default: break;
        }
        said(l);
    }
};
}

const TalePaper* Tale::paper(const std::string& k) const {
    for (const TalePaper& p : papers) if (p.key == k) return &p;
    return nullptr;
}
const TalePage* Tale::page(const std::string& k) const {
    for (const TalePage& p : pages) if (p.key == k) return &p;
    return nullptr;
}

void TaleScript::read(const char* const* pieces, int count) {
    Reader r{ {}, errors };
    for (int i = 0; i < count; ++i)
        for (const char* p = pieces[i]; *p;) {
            const char* end = std::strchr(p, '\n');
            r.line(end ? std::string(p, end) : std::string(p));
            if (!end) break;
            p = end + 1;
        }
    tales.push_back(std::move(r.t));
}

void TaleScript::more(const char* const* pieces, int count) {
    for (int i = 0; i < count; ++i) {
        const std::string all = pieces[i];
        const size_t on = all.find("@on "), end = all.find('\n', on);
        const std::string key = on == std::string::npos ? "" : trim(all.substr(on + 4, end - on - 4));
        Tale* t = nullptr;
        for (Tale& a : tales) if (a.key == key) t = &a;
        if (!t) { errors.push_back("talk of no tale: " + key); continue; }
        Reader r{ std::move(*t), errors };
        for (size_t at = end + 1; at < all.size();) {
            const size_t e = std::min(all.find('\n', at), all.size());
            r.line(all.substr(at, e - at));
            at = e + 1;
        }
        *t = std::move(r.t);
    }
}

bool TaleScript::find(const std::string& key, int& tale, int& mission) const {
    for (tale = 0; tale < (int)tales.size(); ++tale)
        for (mission = 0; mission < (int)tales[(size_t)tale].missions.size(); ++mission)
            if (key == tales[(size_t)tale].key + "." + tales[(size_t)tale].missions[(size_t)mission].key) return true;
    tale = mission = -1;
    return false;
}

const TaleScript& TaleScript::get() {
    static const TaleScript all = [] {
        TaleScript s;
        int n = 0;
        const char* const* p = nullptr;
#define PM_TALE_READ(name) p = tale##name(n); s.read(p, n);
        PM_TALES(PM_TALE_READ)
#undef PM_TALE_READ
        p = taleTalkA(n); s.more(p, n);
        p = taleTalkB(n); s.more(p, n);
        p = taleTalkC(n); s.more(p, n);
        p = taleTalkD(n); s.more(p, n);
        return s;
    }();
    return all;
}

} // namespace pm
