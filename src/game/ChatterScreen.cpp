#include "ChatterScreen.h"
#include "JobBoardPen.h"
#include "Look.h"

namespace pm {
namespace {

bool over(const ChatBox& a, const ChatBox& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1; }
UiColor paler(UiColor c, float a) { c.a *= a; return c; }

struct Tone { UiColor ink, bar; };
Tone toneOf(ChatTone t) {
    using namespace look;
    switch (t) {
    case ChatTone::Loud:   return { UiColor(1.0f, 0.93f, 0.78f), kLamp };
    case ChatTone::Cry:    return { kInk, kGood };
    case ChatTone::Quiet:  return { kSoft, kFaint };
    case ChatTone::Phone:  return { UiColor(0.82f, 0.90f, 0.97f), kWay };
    case ChatTone::Answer: return { kInk, kInk };
    default:               return { kInk, kSoft };
    }
}
// Where a plate may go when its own place is taken, in widths and heights of itself.
const float kSlots[][2] = { { 0, 0 }, { 0, -1.1f }, { 0.62f, -0.35f }, { -0.62f, -0.35f }, { 0.75f, 0.7f }, { -0.75f, 0.7f }, { 0, -2.2f }, {
    1.1f, -1.1f }, { -1.1f, -1.1f }, { 0, 1.5f } };
constexpr int kSlotCount = (int)(sizeof kSlots / sizeof kSlots[0]);
} // namespace

void ChatterScreen::hud(float w, float h, float s, std::vector<ChatBox>& out) {
    out.push_back({ 0, 0, std::min(330.0f * s, 0.34f * w), 118.0f * s });                    // the place, the clock, notices
    out.push_back({ 0, h - 262.0f, 232.0f, h });                                             // the map and the health
    out.push_back({ w - 262.0f, h - 132.0f, w, h });                                         // the speed
    out.push_back({ w - 0.26f * w, 0, w, 118.0f * s });                                      // money, stars, the task in hand
    out.push_back({ 0.34f * w, 0, 0.66f * w, 72.0f * s });                                   // the way to go
    out.push_back({ 0.20f * w, h - 118.0f * s, 0.80f * w, h });                              // the story's talk, "press E"
}

void ChatterScreen::input(Chatter& chat, const ChatterWay& way, const Vec3& player, const ChatKeys& k) {
    if (m_page != None && !chat.speaking()) m_page = None;       // they have gone, or have had enough
    if (other && other->on()) {
        if (!chat.speaking()) other->close(false);
        else {
            if (other->busy()) chat.hold();
            if (m_page == Places) {
                if (k.back || k.talk) { m_page = Root; return; }
                if (k.digit >= 1 && k.digit <= (int)m_offer.size()) { chat.ask(ChatAsk::Way, m_offer[(size_t)k.digit - 1]); m_page = Root; }
                return;
            }
            if (k.talk || (k.back && !other->back())) { other->close(true); chat.leave(); m_page = None; return; }
            if (k.digit < 1) return;
            chat.hold();
            switch (other->choose(k.digit - 1)) {
            case ChatOtherDoes::Way: m_offer = way.suggest(player, 6); m_page = Places; break;
            case ChatOtherDoes::Leave: other->close(false); chat.leave(); m_page = None; break;
            default: break;
            }
            return;
        }
    }
    if (k.talk) {
        if (m_page == None && !chat.speaking() && chat.offered()) {
            chat.speakTo(chat.offered());
            if (other && chat.speaking() && other->has(chat.speakingTo())) other->open(chat.speakingTo());
        }
        else if (chat.speaking()) { chat.ask(ChatAsk::Bye); m_page = None; return; }
        if (chat.speaking()) m_page = Root;
        return;
    }
    if (m_page == None) return;
    if (k.back) {
        if (m_page == Places) m_page = Root;
        else { chat.ask(ChatAsk::Bye); m_page = None; }
        return;
    }
    if (k.digit < 1) return;
    if (m_page == Root) {
        if (k.digit == 1) { m_offer = way.suggest(player, 6); m_page = Places; }
        else if (k.digit == 2) chat.ask(ChatAsk::Greet);
        else if (k.digit == 3) chat.ask(ChatAsk::Compliment);
        else if (k.digit == 4) chat.ask(ChatAsk::Insult);
    } else if (k.digit <= (int)m_offer.size()) {
        chat.ask(ChatAsk::Way, m_offer[(size_t)k.digit - 1]);
        m_page = Root;
    }
    if (!chat.speaking()) m_page = None;
}

void ChatterScreen::draw(DevUI& ui, float w, float h, const ChatView& v, const Chatter& chat, const ChatterWay& way, std::vector<JobMark>* trace) {
    m_left = m_drawn = 0;
    if (!(w > 200.0f && h > 150.0f)) { m_extra.clear(); return; }
    look::Pen pen(ui);
    pen.trace = trace;
    const float s = pen.s, gap = 6.0f * s;
    auto said = [](const std::string& t) { return look::say(look::widen(t)); };
    m_taken.clear();
    hud(w, h, s, m_taken);
    m_taken.insert(m_taken.end(), m_extra.begin(), m_extra.end());
    m_extra.clear();
    auto onScreen = [&](const Vec3& p, float& x, float& y) {
        const Vec3 e = p - v.eye;
        const float z = dot(e, v.fwd);
        if (!(z > 0.15f) || !(v.tanHalf > 0.01f)) return false;
        const float k = 0.5f * h / (v.tanHalf * z);
        x = 0.5f * w + dot(e, v.right) * k; y = 0.5f * h - dot(e, v.up) * k;
        return std::isfinite(x + y);
    };

    // ---- the menu: at the right of the middle, whatever the size of the letters ----
    if (m_page != None && !chat.speaking()) m_page = None;
    if (m_page != None) {
        std::vector<std::string> rows;
        std::string title;
        if (m_page == Root && other && other->on()) {
            title = other->title();
            rows = other->rows();
        } else if (m_page == Root) {
            const Chatter::Mind* m = chat.mind(chat.speakingTo());
            title = m ? Chatter::typeName(m->type) : "";
            if (!title.empty()) title[0] = (char)(title[0] - 'a' + 'A');
            rows = { "Ask the way", "Greet", "Pay a compliment", "Insult" };
        } else {
            title = "Where to?";
            for (int i : m_offer) if (i >= 0 && i < (int)way.places().size()) rows.push_back(way.places()[(size_t)i].name);
            if (rows.empty()) title = "Nothing near here to ask for";
        }
        const float key_ = pen.capHeight() + 10.0f * s, row = pen.capHeight() + 7.0f * s, pad = 14.0f * s, head = pen.line(UiFont::TextStrong) + 9.0f * s;
        float most = pen.width(UiFont::TextStrong, said(title));
        for (const std::string& r : rows) most = std::max(most, key_ + pen.width(UiFont::Text, said(r)));
        const float wide = std::min(std::max(most, 150.0f * s) + 2.0f * pad, 0.40f * w), room = wide - 2.0f * pad;
        const float top = 122.0f * s, bottom = h - 138.0f;
        // The way out is told below, if there is room for that line.
        const float need = head + row * (float)rows.size() + 2.0f * pad - 7.0f * s;
        const bool foot = need + row + 7.0f * s < bottom - top;
        const float high = need + (foot ? row + 7.0f * s : 0.0f);
        const float x = std::min(0.62f * w, w - wide - 2.0f * gap), y = std::max(std::min(0.46f * h - 0.5f * high, bottom - high), std::min(top,
            std::max(h - 138.0f - high, 0.0f)));
        pen.glass({ x, y, wide, high });
        pen.text(UiFont::TextStrong, x + pad, y + pad, pen.fit(UiFont::TextStrong, said(title), room), look::kLamp);
        const float mid = 0.5f * (pen.capHeight() - pen.line());
        for (size_t i = 0; i < rows.size(); ++i) {
            const float at = y + pad + head + row * (float)i;
            pen.cap(x + pad, at, std::to_wstring(i + 1));
            pen.text(UiFont::Text, x + pad + key_, at + mid, pen.fit(UiFont::Text, said(rows[i]), room - key_), look::kInk);
        }
        if (foot) {
            const float at = y + pad + head + row * (float)rows.size() + 7.0f * s;
            const float kw = pen.cap(x + pad, at, m_page == Root ? look::widen(key) : L"Esc");
            pen.text(UiFont::Text, x + pad + kw + 10.0f * s, at + mid, look::say(m_page == Root ? L"Goodbye" : L"Back"), look::kSoft);
        }
        m_taken.push_back({ x, y, x + wide, y + high });
    }

    // ---- the plates: the answer first, then the loud ones, then the nearest ----
    std::vector<const ChatSpeech*> all;
    for (const ChatSpeech& t : chat.speech()) if (bubbles || t.tone == ChatTone::Answer) all.push_back(&t);
    for (const ChatSpeech& t : also) if (bubbles || t.tone == ChatTone::Answer) all.push_back(&t);
    auto weight = [](const ChatSpeech& t) { return (t.tone == ChatTone::Answer ? -1000.0f : t.tone == ChatTone::Loud ? -40.0f : 0.0f) + t.away; };
    std::sort(all.begin(), all.end(), [&](const ChatSpeech* a, const ChatSpeech* b) { return weight(*a) < weight(*b); });
    std::unordered_map<uint64_t, int> slots;
    for (const ChatSpeech* t : all) {
        const bool answer = t->tone == ChatTone::Answer;
        float x = 0.5f * w, y = 0.45f * h;
        const bool seen = onScreen(t->head, x, y);
        // Who is out of the picture is not read; but an answer was asked for.
        if (!answer && (!seen || x < -0.02f * w || x > 1.02f * w || y < -0.10f * h || y > h)) continue;
        if (!seen) { x = 0.5f * w; y = 0.40f * h; }
        const float in = saturate(t->age / 0.15f), out = saturate((t->lasts - t->age) / 0.35f);
        const float pale = answer ? 1.0f : 1.0f - 0.80f * smoothstep01((t->away - 0.35f * t->carry) / (0.65f * t->carry + 6.0f));
        const float a = std::min(in, out) * pale;
        if (a < 0.02f) continue;
        const look::Flow words = pen.flow(UiFont::Text, said(t->text), std::min((answer ? 340.0f : 260.0f) * s, 0.36f * w), 6);
        float most = 0.0f;
        for (const auto& l : words.lines) if (!l.empty()) most = std::max(most, l.back().x + pen.width(UiFont::Text, l.back().text));
        const float wide = most + 22.0f * s, high = words.high() + 12.0f * s, tail = 9.0f * s;
        const uint64_t id = ((uint64_t)t->key << 32) ^ t->life;
        const auto was = m_slot.find(id);
        int found = -1;
        ChatBox b{};
        for (int n = was == m_slot.end() ? 0 : -1; n < kSlotCount && found < 0; ++n) {
            const int k = n < 0 ? was->second : n;
            b.x0 = std::min(std::max(x - 0.5f * wide + kSlots[k][0] * wide, gap), w - wide - gap);
            b.y0 = std::min(std::max(y - tail - high + kSlots[k][1] * high, gap), h - high - gap);
            b.x1 = b.x0 + wide; b.y1 = b.y0 + high;
            const ChatBox room{ b.x0 - 3.0f, b.y0 - 3.0f, b.x1 + 3.0f, b.y1 + 3.0f };
            if (std::none_of(m_taken.begin(), m_taken.end(), [&](const ChatBox& o) { return over(room, o); })) found = k;
        }
        if (found < 0 && answer)                                 // it was asked for: anywhere at all
            for (float ty = 0.20f; ty < 0.80f && found < 0; ty += 0.05f)
                for (float tx : { 0.30f, 0.45f, 0.15f, 0.60f, 0.03f }) {
                    b.x0 = std::min(tx * w, w - wide - gap); b.y0 = ty * h; b.x1 = b.x0 + wide; b.y1 = b.y0 + high;
                    if (b.y1 < h && std::none_of(m_taken.begin(), m_taken.end(), [&](const ChatBox& o) { return over(b, o); })) { found = 0; break; }
                }
        if (found < 0) { ++m_left; continue; }
        slots[id] = found;
        m_taken.push_back(b);
        ++m_drawn;
        const Tone tone = toneOf(t->tone);
        pen.fill({ b.x0, b.y0, wide, high }, paler(UiColor(0.03f, 0.04f, 0.055f, answer ? 0.84f : 0.68f), a), 9.0f * s);
        // A stroke to the mouth it came from, when that is not just below.
        if (seen && y > b.y1 + 1.0f && y < b.y1 + 160.0f * s && x > 0.0f && x < w && y < h) {
            const float from = std::min(std::max(x, b.x0 + 6.0f * s), b.x1 - 6.0f * s);
            if (std::none_of(m_taken.begin(), m_taken.end() - 1, [&](const ChatBox& o) { return over({
                std::min(from, x) - 2.0f, b.y1, std::max(from, x) + 2.0f, y }, o); }))
                ui.line2(from, b.y1, x, std::min(y, b.y1 + 60.0f * s), paler(tone.bar, 0.65f * a), 1.5f * s);
        }
        pen.draw(words, b.x0 + 11.0f * s, b.y0 + 6.0f * s, paler(tone.ink, a));
    }
    m_slot.swap(slots);

    // ---- the hint, beside whoever would answer ----
    if (m_page == None && chat.offered() && bubbles) {
        const Chatter::Mind* m = chat.mind(chat.offered());
        float x, y;
        if (m && onScreen(m->pos + Vec3(0, 1.15f * m->high / 1.75f, 0), x, y)) {
            const std::vector<look::PromptPart> t = { { { look::widen(key) }, look::say(L"Talk") } };
            const float wide = pen.prompt(0, 0, t, look::kInk, true), high = pen.capHeight();
            const ChatBox b{ x + 26.0f * s, y - 0.5f * high, x + 26.0f * s + wide, y + 0.5f * high };
            if (b.x0 > 0 && b.x1 < w && b.y0 > 0 && b.y1 < h && std::none_of(m_taken.begin(), m_taken.end(), [&](const ChatBox& o) {
                return over(b, o); })) {
                pen.prompt(b.x0, b.y0, t, look::kInk);
            }
        }
    }
}

} // namespace pm
