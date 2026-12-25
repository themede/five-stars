// JobBoard.cpp - the board: work of the day, the journal, the records. See JobBoard.h.
#include "JobBoardPen.h"
#include "../world/Roads.h"
#include "CityMap.h"

namespace pm {
using namespace jobink;

std::string jobClock(float t) {
    const int n = (int)std::ceil(std::max(t, 0.0f) - 0.001f);
    return n >= 3600 ? jobText("%d:%02d:%02d", n / 3600, n / 60 % 60, n % 60) : jobText("%d:%02d", n / 60, n % 60);
}
std::string jobHour(float hour) {
    const int m = (int)std::lround(std::fmod(hour + 24.0f, 24.0f) * 60.0f) % 1440;
    return jobText("%02d:%02d", m / 60, m % 60);
}
std::string jobMoney(int d) {
    std::string n = std::to_string(std::abs(d));
    for (int i = (int)n.size() - 3; i > 0; i -= 3) n.insert((size_t)i, ",");
    return (d < 0 ? "-$" : "$") + n;
}
std::string jobLength(float m) { return m >= 995.0f ? jobText("%.1f km", (double)(m * 0.001f)) : jobText("%d m", 10 * (int)std::lround(m * 0.1f)); }

std::string JobBoard::keys(std::string s) const {
    static const std::string from = "next key";
    const size_t at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), "[" + keyNext + "]");
    return s;
}

void JobBoard::open(Page p) {
    m_open = true;
    m_page = p;
    m_sure = m_told = 0.0f;
}

JobBoardAct JobBoard::frame(DevUI& ui, JobCenter& c, const JobBoardInput& in, float w, float h, float dt) {
    JobBoardAct act = JobBoardAct::None;
    if (!m_open) return act;
    m_sure = std::max(m_sure - dt, 0.0f);
    m_told = std::max(m_told - dt, 0.0f);
    if (in.back) { m_open = false; return JobBoardAct::Closed; }
    if (in.nextPage) { m_page = (Page)(((int)m_page + 1) % (int)Page::Count); m_told = 0.0f; }

    JobPen p(ui, w, h, trace);
    const float pad = 24.0f * p.s, top = 1.9f * p.line, low = 1.9f * p.line, ty = 0.45f * p.line;
    p.fill(0, 0, w, h, kBack);
    p.fill(0, 0, w, top, kBar);
    p.fill(0, h - low, w, low, kBar);
    // Pages across the top, the purse and the name at the right.
    static const char* const kPages[(int)Page::Count] = { "WORK", "JOURNAL", "RECORDS" };
    float x = pad;
    for (int i = 0; i < (int)Page::Count; ++i) {
        const float ww = p.width(kPages[i]) + 2.0f * p.cell;
        const bool here = i == (int)m_page, over = jobInside(in.ui, x, 0, ww, top);
        if (here) p.fill(x, top - 3.0f * p.s, ww, 3.0f * p.s, kGold);
        p.text(x + p.cell, ty, kPages[i], here ? kInk : over ? kGold : kDim);
        if (over && in.ui.mouseClicked) { m_page = (Page)i; m_told = 0.0f; }
        x += ww + p.cell;
    }
    std::string who = jobMoney(c.money());
    const std::string full = std::string(c.career.rankName()) + "   reputation " + std::to_string(c.career.reputation) + "   " + who;
    p.right(w - pad, ty, p.width(full) < w - pad - x - p.cell ? full : who, kGold);

    switch (m_page) {
    case Page::Journal: journal(p, c); break;
    case Page::Records: records(p, c, in); break;
    default:            offers(p, c, in, act);
    }
    const char* const hint = m_page == Page::Offers ? "Arrows: choose   Enter: take it   Tab: next page   Esc: close" : "Tab: next page   Esc: close";
    p.text(pad, h - low + ty, hint, kDim, w - 2.0f * pad - 12.0f * p.cell);
    p.right(w - pad, h - low + ty, "Day " + std::to_string(c.career.day) + ", " + jobHour(c.hour()), kDim);
    m_mx = in.ui.mouseX;
    m_my = in.ui.mouseY;
    if (act == JobBoardAct::Took) m_open = false;
    return act;
}

// ================================= work of the day =================================
void JobBoard::offers(JobPen& p, JobCenter& c, const JobBoardInput& in, JobBoardAct& act) {
    const float pad = 24.0f * p.s, y0 = 1.9f * p.line + 0.8f * p.line, y1 = p.h - 1.9f * p.line - 0.8f * p.line;
    const bool moved = in.ui.mouseX != m_mx || in.ui.mouseY != m_my;

    // ---- the kinds, down the left ----
    const float lw = std::min(std::max(25.0f * p.cell, 0.19f * p.w), 0.30f * p.w);
    const float pitch = std::min(2.0f * p.line, (y1 - y0) / (float)kJobKinds), rowH = pitch - 3.0f * p.s, in0 = 0.5f * (rowH - p.line);
    if (in.ui.navDown) { m_kind = (m_kind + 1) % kJobKinds; m_pick = 0; }
    if (in.ui.navUp) { m_kind = (m_kind + kJobKinds - 1) % kJobKinds; m_pick = 0; }
    for (int k = 0; k < kJobKinds; ++k) {
        const float y = y0 + pitch * (float)k;
        const bool over = jobInside(in.ui, pad, y, lw, rowH), open = c.career.unlocked((JobKind)k);
        if (over && in.ui.mouseClicked && k != m_kind) { m_kind = k; m_pick = 0; }
        const bool here = k == m_kind;
        p.fill(pad, y, lw, rowH, here ? kPicked : kRow);
        if (here) p.fill(pad, y, 4.0f * p.s, rowH, kGold);
        const std::string tail = open ? "L" + std::to_string(c.career.record[k].level()) : "rep " + std::to_string(jobtune::kUnlock[k]);
        const float tx = pad + 4.0f * p.s + p.cell, r = pad + lw - p.cell;
        p.text(tx, y + in0, jobName((JobKind)k), !open ? kFaint : here || over ? kInk : kDim, r - tx - p.width(tail) - p.cell);
        p.right(r, y + in0, tail, open ? kDim : kFaint);
    }

    // ---- the chosen kind ----
    const JobKind kind = (JobKind)m_kind;
    const JobRecord& rec = c.career.record[m_kind];
    const float x = pad + lw + 1.2f * pad, r = p.w - pad, ww = r - x;
    float y = y0;
    p.text(x, y, jobName(kind), kGold, 0.5f * ww);
    const bool top = rec.level() >= jobtune::kLevels;
    const std::string lv = top ? "Level 10, as good as it gets" : "Level " + std::to_string(rec.level());
    const float bw = top ? 0.0f : std::min(0.22f * ww, 180.0f * p.s);
    if (!top) p.bar(r - bw, y + 0.35f * p.line, bw, 0.35f * p.line, rec.toNext(), kGold);
    p.right(r - bw - (top ? 0.0f : p.cell), y, lv, kDim);
    y += 1.25f * p.line;
    p.text(x, y, jobAbout(kind), kDim, ww);
    y += 1.7f * p.line;

    std::vector<int> mine;
    for (int i = 0; i < (int)c.offers().size(); ++i) if (c.offers()[(size_t)i].kind == kind) mine.push_back(i);
    const int n = (int)mine.size();
    if (in.ui.navRight && n) m_pick = (m_pick + 1) % n;
    if (in.ui.navLeft && n) m_pick = (m_pick + n - 1) % n;
    m_pick = std::min(std::max(m_pick, 0), std::max(n - 1, 0));
    const float ch = 2.7f * p.line;
    // Read which one first, so the click that picks one does not take another.
    for (int i = 0; i < n; ++i)
        if (jobInside(in.ui, x, y + (float)i * (ch + 4.0f * p.s), ww, ch) && (in.ui.mouseClicked || (moved && in.ui.mouseDown))) m_pick = i;
    for (int i = 0; i < n; ++i, y += ch + 4.0f * p.s) {
        const JobOffer& o = c.offers()[(size_t)mine[(size_t)i]];
        const bool here = i == m_pick, over = jobInside(in.ui, x, y, ww, ch);
        p.fill(x, y, ww, ch, here ? kPicked : kRow);
        if (here) p.fill(x, y, 4.0f * p.s, ch, kGold);
        const float tx = x + 4.0f * p.s + p.cell, tr = r - p.cell;
        const std::string pay = o.kind == JobKind::Cards ? std::string("fair odds") : o.payMost > o.pay ? jobMoney(o.pay) + " to " + jobMoney(o.payMost) : jobMoney(o.pay);
        p.right(tr, y + 0.25f * p.line, pay, o.taken ? kFaint : kGood);
        p.text(tx, y + 0.25f * p.line, o.title, o.taken ? kFaint : here || over ? kInk : kDim, tr - tx - p.width(pay) - 2.0f * p.cell);
        std::string about;
        if (o.metres > 0.0f) about = jobLength(o.metres) + "   about " + std::to_string(std::max(1, (int)std::lround(o.expect / 60.0f))) + " min";
        if (o.limit > 0.0f) about += "   given " + jobClock(o.limit);
        if (o.stake) about += (about.empty() ? "stake " : "   stake ") + jobMoney(o.stake);
        if (!o.anyHour()) about += "   from " + jobHour(o.hour0) + " to " + jobHour(o.hour1);
        if (o.best > 0.0f) about += "   your best " + jobClock(o.best);
        if (about.empty()) about = "in your own time";
        const std::string lvl = "level " + std::to_string(o.level);
        p.right(tr, y + 1.4f * p.line, lvl, kFaint);
        p.text(tx, y + 1.4f * p.line, about, kDim, tr - tx - p.width(lvl) - 2.0f * p.cell);
    }
    if (!n) { p.text(x, y, kind == JobKind::Finds ? "Every tile has been found." : "Nothing today. Come back tomorrow.", kDim, ww); y += 1.6f * p.line; }

    // ---- one offer in full: the map, the words, the button ----
    y += 0.5f * p.line;
    const float foot = 2.0f * p.line, fy = y1 - foot, room = fy - 0.6f * p.line - y;
    const JobOffer* o = n ? &c.offers()[(size_t)mine[(size_t)m_pick]] : nullptr;
    if (o && room > 4.0f * p.line) {
        const float mw = std::min(0.52f * ww, 1.7f * room), tx = x + mw + p.cell * 2.0f, tw = r - tx;
        route(p, c, *o, x, y, mw, room);
        float ty = y;
        const int lines = std::max(1, (int)(room / (1.15f * p.line)));
        ty += p.block(tx, ty, tw, std::min(5, std::max(1, lines - 3)), o->brief, kInk) + 0.5f * p.line;
        // Where it goes, as many as there is space for.
        const int fits = (int)((y + room - ty) / (1.15f * p.line)), all = o->kind == JobKind::Finds ? 0 : (int)o->stops.size();
        const int show = all <= fits ? all : std::max(fits - 1, 0);
        for (int i = 0; i < show; ++i, ty += 1.15f * p.line) {
            const JobSpot& s = o->stops[(size_t)i];
            const std::string far_ = s.metres > 0.0f ? jobLength(s.metres) : "";
            p.text(tx, ty, jobText("%-4d", i + 1) + s.name, i ? kDim : kInk, tw - p.width(far_) - p.cell);
            if (!far_.empty()) p.right(r, ty, far_, kFaint);
        }
        if (show < all && fits > 0) p.text(tx, ty, jobText("and %d more", all - show), kFaint, tw);
    }

    // ---- take it, or give up what one has ----
    auto button = [&](float bx, const std::string& t, const UiColor& col) {
        const float b = p.width(t) + 3.0f * p.cell;
        const bool over = jobInside(in.ui, bx, fy, b, foot);
        p.fill(bx, fy, b, foot, over ? kPicked : kRow);
        p.edge(bx, fy, b, foot, col);
        p.text(bx + 1.5f * p.cell, fy + 0.5f * (foot - p.line), t, over ? kInk : col);
        return std::make_pair(over && in.ui.mouseClicked, bx + b + 2.0f * p.cell);
    };
    if (c.working()) {
        const auto b = button(x, m_sure > 0.0f ? "X: yes, give it up" : "X: give up the job in hand", kBad);
        const JobOffer* now = c.offer();
        p.text(b.second, fy + 0.5f * (foot - p.line), now ? std::string("In hand: ") + now->title : "", kDim, r - b.second);
        if (in.giveUp || b.first) {
            if (m_sure > 0.0f) { c.abandon(); m_sure = 0.0f; act = JobBoardAct::GaveUp; }
            else m_sure = 4.0f;
        }
        return;
    }
    if (!o) return;
    const JobRefusal no = c.canTake(*o);
    const auto b = button(x, "Enter: take it", no == JobRefusal::None ? kGood : kFaint);
    std::string why = no == JobRefusal::None ? "Starts at " + o->stops[0].name : jobRefusalText(no);
    if (no == JobRefusal::Locked) why += jobText(": reputation %d of %d", c.career.reputation, jobtune::kUnlock[m_kind]);
    if (o->kind == JobKind::Finds && no == JobRefusal::None) why = "Somewhere in the circle";
    p.text(b.second, fy + 0.5f * (foot - p.line), why, no == JobRefusal::None ? kDim : m_told > 0.0f ? kBad : kGold, r - b.second);
    if (in.ui.navActivate || b.first) {
        // A copy: taking a job can turn the list over.
        const JobOffer mineNow = *o;
        if (c.take(mineNow) == JobRefusal::None) { act = JobBoardAct::Took; m_summary = 0.0f; }
        else { m_told = 1.5f; act = JobBoardAct::Refused; }
    }
}

// A picture of the way: the streets around it, the way itself, the stops.
void JobBoard::route(JobPen& p, const JobCenter& c, const JobOffer& o, float x, float y, float w, float h) {
    const JobWorld& W = c.world;
    const bool find = o.kind == JobKind::Finds;
    if (m_routeOf != o.seed || m_routeKind != (int)o.kind) {
        m_routeOf = o.seed;
        m_routeKind = (int)o.kind;
        m_legs.clear();
        const bool wheels = o.kind == JobKind::Cab || o.kind == JobKind::Parcels || o.kind == JobKind::Bus || o.kind == JobKind::Tow || o.kind == JobKind::Race ||
                            o.kind == JobKind::TimeTrial || (o.kind == JobKind::Photo && o.variant == 0);
        for (size_t i = 1; i < o.stops.size() && !find; ++i) {
            std::vector<Vec3> leg;
            if (wheels) {
                const JobWorld::Trip t = W.drive(o.stops[i - 1], o.stops[i]);
                if (t.ok) for (const RoutePoint& q : W.map().driveLine(t.ways, t.s0, t.s1)) if (leg.empty() || lengthXZ(q.p - leg.back()) > 12.0f) leg.push_back(q.p);
            }
            if (leg.empty()) leg.push_back(o.stops[i - 1].walk);
            leg.push_back(wheels ? o.stops[i].at : o.stops[i].walk);
            m_legs.push_back(std::move(leg));
        }
    }
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    auto grow = [&](const Vec3& q) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); };
    if (find) grow(o.stops[0].look); else for (const JobSpot& s : o.stops) grow(s.walk);
    for (const auto& l : m_legs) for (const Vec3& q : l) grow(q);
    const float cx = 0.5f * (x0 + x1), cz = 0.5f * (z0 + z1);
    const float span = std::max(std::max((x1 - x0) / w, (z1 - z0) / h) * 1.18f, 320.0f / std::min(w, h));     // metres a pixel
    auto X = [&](const Vec3& q) { return x + 0.5f * w + (q.x - cx) / span; };
    auto Y = [&](const Vec3& q) { return y + 0.5f * h - (q.z - cz) / span; };
    p.fill(x, y, w, h, kRow);
    // Cut to the frame: a street goes on, the picture does not.
    auto cut = [&](float ax, float ay, float bx, float by, const UiColor& col, float t) {
        float t0 = 0.0f, t1 = 1.0f;
        const float dx = bx - ax, dy = by - ay, m = 0.5f * t + 1.0f;
        const float pp[4] = { -dx, dx, -dy, dy }, q[4] = { ax - x - m, x + w - m - ax, ay - y - m, y + h - m - ay };
        for (int i = 0; i < 4; ++i) {
            if (std::fabs(pp[i]) < 1e-6f) { if (q[i] < 0.0f) return; continue; }
            const float u = q[i] / pp[i];
            if (pp[i] < 0.0f) t0 = std::max(t0, u); else t1 = std::min(t1, u);
        }
        if (t0 < t1) p.stroke(ax + dx * t0, ay + dy * t0, ax + dx * t1, ay + dy * t1, col, t);
    };
    const RoadNet& net = W.roads();
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < net.linkCount(); ++i) {
            const RoadLink& L = net.link(i);
            if (L.fast() != (pass == 1)) continue;
            const int bits = L.shape < 0 ? 1 : std::max(1, (int)(L.length / 30.0f));
            Vec3 was = net.node(L.a).pos;
            for (int k = 1; k <= bits; ++k) {
                const Vec3 q = k == bits ? net.node(L.b).pos : net.shape(L.shape).at(L.length * (float)k / (float)bits, 0.0f);
                cut(X(was), Y(was), X(q), Y(q), pass ? UiColor(0.40f, 0.31f, 0.17f) : L.cls == RoadClass::Avenue ? UiColor(0.28f, 0.31f, 0.35f) : UiColor(0.19f, 0.21f, 0.24f),
                    (L.cls == RoadClass::Street ? 1.5f : 2.5f) * p.s);
                was = q;
            }
        }
    for (const auto& l : m_legs) for (size_t i = 1; i < l.size(); ++i) cut(X(l[i - 1]), Y(l[i - 1]), X(l[i]), Y(l[i]), kWay, 3.0f * p.s);
    if (find) {
        const float r = jobtune::kFindLead / span;
        for (int i = 0; i < 28; ++i) {
            const float a = TWO_PI * (float)i / 28.0f, b = TWO_PI * (float)(i + 1) / 28.0f;
            const float mx = X(o.stops[0].look), my = Y(o.stops[0].look);
            cut(mx + r * std::cos(a), my + r * std::sin(a), mx + r * std::cos(b), my + r * std::sin(b), kGold, 2.0f * p.s);
        }
    } else {
        // Numbers only where they do not lie on one another.
        std::vector<std::pair<float, float>> put;
        const float d = 4.0f * p.s;
        for (size_t i = o.stops.size(); i-- > 0;) {
            const float sx = X(o.stops[i].walk), sy = Y(o.stops[i].walk);
            p.fill(sx - d, sy - d, 2.0f * d, 2.0f * d, i ? kWay : kGold);
        }
        for (size_t i = 0; i < o.stops.size(); ++i) {
            const std::string t = std::to_string(i + 1);
            float tx = X(o.stops[i].walk) + d + 3.0f, ty = Y(o.stops[i].walk) - 0.5f * p.line;
            if (tx + p.width(t) > x + w) tx = X(o.stops[i].walk) - d - 3.0f - p.width(t);
            ty = std::min(std::max(ty, y), y + h - p.line);
            bool free = true;
            for (const auto& q : put) free = free && (std::fabs(q.first - tx) > 2.5f * p.cell || std::fabs(q.second - ty) > 1.02f * p.line);
            if (!free) continue;
            put.push_back({ tx, ty });
            p.text(tx, ty, t, kInk);
        }
    }
    p.edge(x, y, w, h, UiColor(0.24f, 0.28f, 0.34f));
}

// =================================== the journal ===================================
void JobBoard::journal(JobPen& p, const JobCenter& c) {
    const float pad = 24.0f * p.s, y0 = 2.7f * p.line, y1 = p.h - 2.7f * p.line, r = p.w - pad, ww = r - pad;
    // Columns by share of the width; the ends of the numbers line up.
    static const char* const kHead[] = { "Done", "Failed", "Quit", "In a row", "Best pay", "Earned", "Time" };
    static const float kEnd[] = { 0.47f, 0.545f, 0.61f, 0.70f, 0.80f, 0.90f, 0.995f };
    p.text(pad + p.cell, y0, "Work", kDim);
    p.text(pad + 0.21f * ww, y0, "Level", kDim);
    for (int i = 0; i < 7; ++i) p.right(pad + kEnd[i] * ww, y0, kHead[i], kDim);
    const float t0 = y0 + 1.5f * p.line, pitch = std::min(2.0f * p.line, (y1 - 1.8f * p.line - t0) / (float)(kJobKinds + 1)), rowH = pitch - 3.0f * p.s;
    JobRecord sum;
    for (int k = 0; k <= kJobKinds; ++k) {
        const float y = t0 + pitch * (float)k, ty = y + 0.5f * (rowH - p.line);
        const bool all = k == kJobKinds;
        const JobRecord& e = all ? sum : c.career.record[k];
        const bool open = all || c.career.unlocked((JobKind)k);
        p.fill(pad, y, ww, rowH, all ? kPicked : kRow);
        p.text(pad + p.cell, ty, all ? "All of it" : jobName((JobKind)k), !open ? kFaint : all ? kGold : kInk, 0.20f * ww - p.cell);
        if (!all && !open) {
            p.text(pad + 0.21f * ww, ty, jobText("opens at reputation %d", jobtune::kUnlock[k]), kFaint, 0.18f * ww);
        } else if (!all) {
            p.text(pad + 0.21f * ww, ty, std::to_string(e.level()), kInk);
            p.bar(pad + 0.21f * ww + 3.0f * p.cell, ty + 0.35f * p.line, 0.18f * ww - 3.0f * p.cell, 0.3f * p.line, e.toNext(), kGold);
        }
        const std::string v[7] = { std::to_string(e.done), std::to_string(e.failed), std::to_string(e.abandoned), std::to_string(e.bestStreak),
                                   jobMoney(e.bestPay), jobMoney(e.earned), jobClock(e.seconds) };
        for (int i = 0; i < 7; ++i) p.right(pad + kEnd[i] * ww, ty, p.fit(v[i], (kEnd[i] - (i ? kEnd[i - 1] : 0.40f)) * ww - p.cell), e.done + e.failed + e.abandoned ? kInk : kFaint);
        if (all) break;
        sum.done += e.done; sum.failed += e.failed; sum.abandoned += e.abandoned; sum.earned += e.earned; sum.seconds += e.seconds; sum.metres += e.metres;
        sum.bestStreak = std::max(sum.bestStreak, e.bestStreak);
        sum.bestPay = std::max(sum.bestPay, e.bestPay);
    }
    p.text(pad + p.cell, y1 - p.line, jobText("%s in the city.   %.1f km covered at work.", c.career.rankName(), (double)(sum.metres * 0.001f)), kDim, ww - 2.0f * p.cell);
}

// =================================== the records ===================================
void JobBoard::records(JobPen& p, const JobCenter& c, const JobBoardInput& in) {
    const float pad = 24.0f * p.s, y0 = 2.7f * p.line, y1 = p.h - 2.7f * p.line, lw = 0.42f * (p.w - 2.0f * pad);
    p.text(pad, y0, "Best times", kGold, lw);
    const float t0 = y0 + 1.6f * p.line, pitch = std::min(2.0f * p.line, (y1 - t0) / 12.0f), rowH = pitch - 3.0f * p.s;
    for (int i = 0; i < 12; ++i) {
        const int id = i < 8 ? i : 92 + i;
        const float y = t0 + pitch * (float)i, ty = y + 0.5f * (rowH - p.line), best = c.career.best(id);
        p.fill(pad, y, lw, rowH, kRow);
        const std::string t = best > 0.0f ? jobText("%d:%05.2f", (int)best / 60, (double)std::fmod(best, 60.0f)) : "-";
        p.text(pad + p.cell, ty, jobRouteName(id), best > 0.0f ? kInk : kFaint, lw - 3.0f * p.cell - p.width(t));
        p.right(pad + lw - p.cell, ty, t, best > 0.0f ? kGold : kFaint);
    }
    // The hidden tiles: a wall of them, filling up.
    const std::vector<JobSpot>& all = c.world.finds();
    const float x = pad + lw + 1.5f * pad, w = p.w - pad - x;
    p.text(x, y0, jobText("Lost tiles   %d of %d", c.career.foundCount(), (int)all.size()), kGold, w);
    const int cols = 8, rows = std::max(1, ((int)all.size() + cols - 1) / cols);
    const float side = std::min(w / (float)cols, (y1 - 4.0f * p.line - t0) / (float)rows), gap = 4.0f * p.s;
    int over = -1;
    for (int i = 0; i < (int)all.size(); ++i) {
        const float tx = x + side * (float)(i % cols), ty = t0 + side * (float)(i / cols), d = side - gap;
        const bool have = c.career.found >> i & 1u;
        if (jobInside(in.ui, tx, ty, d, d)) over = i;
        if (!have) { p.fill(tx, ty, d, d, kRow); p.edge(tx, ty, d, d, kTrough); continue; }
        // Each has a pattern of its own, four quarters turned about the middle.
        JobRand r((uint32_t)i + 11u);
        const UiColor ground(r.in(0.75f, 0.95f), r.in(0.72f, 0.88f), r.in(0.60f, 0.78f)), paint(r.in(0.08f, 0.30f), r.in(0.20f, 0.45f), r.in(0.40f, 0.75f));
        p.fill(tx, ty, d, d, ground);
        const float q = d / 8.0f;
        for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b) {
            if (r.dice(5) < 3) continue;
            p.fill(tx + q * (float)a, ty + q * (float)b, q, q, paint);
            p.fill(tx + d - q * (float)(b + 1), ty + q * (float)a, q, q, paint);
            p.fill(tx + d - q * (float)(a + 1), ty + d - q * (float)(b + 1), q, q, paint);
            p.fill(tx + q * (float)b, ty + d - q * (float)(a + 1), q, q, paint);
        }
        if (over == i) p.edge(tx, ty, d, d, kGold, 2.0f * p.s);
    }
    const float ty = t0 + side * (float)rows + 0.6f * p.line;
    const std::string say = over < 0 ? "Forty of them, from an old tile works. Every ten bring " + jobMoney(jobtune::kFindSetPay) + "."
                          : c.career.found >> over & 1u ? all[(size_t)over].name : "Not found yet.";
    p.block(x, ty, w, 2, say, kDim);
}

} // namespace pm
