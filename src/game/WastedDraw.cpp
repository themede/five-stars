#include "Wasted.h"
#include "Look.h"

namespace pm {

// Money is the HUD's: see HudFeed::money.
void Wasted::draw(DevUI& ui, float screenW, float screenH) const {
    if (screenW < 8.0f || screenH < 8.0f) return;
    using namespace look;
    const Pen p(ui);
    const float cx = 0.5f * screenW, y = 0.40f * screenH;
    if (m_fade > 0.01f) p.fill({ 0.0f, 0.0f, screenW, screenH }, UiColor(0.02f, 0.02f, 0.03f, m_fade * (wasting() ? 0.80f : 0.62f)));
    if (m_phase == WastedPhase::Banner || m_phase == WastedPhase::Warp) {
        const std::wstring word = say(L"Out cold");
        p.middle(UiFont::Display, cx, y, word, kInk, kOnStreet);
        const float w = p.u(46.0f);
        p.fill({ cx - 0.5f * w, y + p.line(UiFont::Display) + p.u(8.0f), w, p.u(3.0f) }, kBad, p.u(1.5f));
    }
    if (m_phase == WastedPhase::Recover) {
        p.middle(UiFont::Display, cx, y, say(L"City hospital"), kInk, kOnStreet);
        if (m_lastBill > 0) p.middle(UiFont::Head, cx, y + p.line(UiFont::Display) + p.u(4.0f), say(L"bill  $" + std::to_wstring(m_lastBill)), kBad, kOnStreet);
    }
    if (m_phase == WastedPhase::Alive && m_prompt[0]) p.offer(promptOf(widen(m_prompt).c_str()));
}

} // namespace pm
