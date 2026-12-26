#include "Talk.h"
#include <cstring>
#include "../core/KeyMap.h"
#include "Look.h"

namespace pm {

void TalkPlayer::draw(DevUI& ui, float screenW, float screenH) const {
    if (!m_active || screenW < 8.0f || screenH < 8.0f) return;
    look::Pen p(ui);
    look::Speech t;
    t.who = look::say(look::widen(speaker()));
    t.line = look::say(look::widen(text()));
    // The other language is as long as it is: the same share of it is out.
    char vis[256];
    revealed(vis, 256);
    const size_t all = std::strlen(text());
    t.share = all ? (float)std::strlen(vis) / (float)all : 1.0f;
    if (hasChoices() && canAdvance()) {
        for (int i = 0; i < choiceCount(); ++i)
            if (const TalkChoice* c = choice(i)) {
                t.answers.push_back(look::say(look::widen(c->label)));
                t.keys.push_back(KeyMap::keyName(keyMap().physical(i == 0 ? 'E' : 'Q')));
            }
    } else t.foot = look::promptOf(lineOpen() ? L"E  continue" : L"E  skip");
    p.speech(t, look::noMouse());
}

void TalkWorld::draw(DevUI& ui, float screenW, float screenH) const {
    if (m_talk.active()) {
        m_talk.draw(ui, screenW, screenH);
        return;
    }
    if (const char* s = prompt(); s && s[0]) look::Pen(ui).offer(look::promptOf(look::widen(s).c_str()));
}

} // namespace pm
