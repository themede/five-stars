#include "CityPages.h"
#include "../core/Window.h"
#include "CityGames.h"
#include "Jobs.h"
#include "Journal.h"
#include "Radio.h"
#include "SaveSlots.h"
#include "Shops.h"
#include "Story.h"
#include "Traffic.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

void CityPages::init(const World& w) {
    m_w = w;
    if (w.city)
        for (const NyLabel& l : w.city->labels()) if (l.rank <= 2) m_places.push_back({ l.text, l.pos });
    photo.save = [this](const std::string& name) { m_picture = name; return true; };      // written once the frame is up
    radio.init();
}

std::unique_ptr<NyMover> CityPages::makeFurniture() {
    std::unique_ptr<HomeFurniture> m = makeNyHomes();
    m_furniture = m.get();
    return m;
}

void CityPages::keep(SlotExtra& x) const {
    x.keep("handset", handset.save());
    x.keep("photos", photo.album.save());
    x.keep("homes", homes.save());
}
void CityPages::load(const SlotExtra& x) {
    std::string error;
    if (const std::string* t = x.find("handset")) handset.load(*t, error);
    if (const std::string* t = x.find("photos")) photo.album.load(*t, error);
    if (const std::string* t = x.find("homes")) homes.load(*t);
    m_moved = true;
}

// ---- what each is told ------------------------------------------------------------
HomesFeed CityPages::homesFeed(const CityPagesFeed& f) const {
    HomesFeed h;
    h.hour = f.hour; h.cash = f.cash; h.health = f.health; h.feet = f.feet; h.stars = f.stars; h.fighting = f.fighting;
    h.outfit = m_w.shops->outfit();
    for (int k = 0; k < (int)ShopKind::Count; ++k)
        for (int i = 0; i < (int)shopGoods((ShopKind)k).size(); ++i) {
            const int id = k * 100 + i;
            const ShopItem* s = shopItem(id);
            if (s && s->outfit >= 0 && m_w.shops->have(id)) h.clothes |= 1u << s->outfit;
        }
    auto won = [&](HomeAward a, bool yes) { if (yes) h.awards |= 1u << (int)a; };
    const int* v = m_w.records->value;
    const JobCareer& c = m_w.jobs->career;
    using R = GameRecords;
    won(HomeAward::Pool, v[R::PoolWon] > 0);
    won(HomeAward::Chess, v[R::ChessWon2] > 0);
    won(HomeAward::Darts, v[R::DartsWon] > 0);
    won(HomeAward::Hoop, v[R::HoopStreak] >= 10);
    won(HomeAward::Fish, v[R::FishHeaviest] >= 4536);
    won(HomeAward::Cab, c.record[(int)JobKind::Cab].done >= 30);
    won(HomeAward::Parcels, c.record[(int)JobKind::Parcels].done >= 30);
    won(HomeAward::Race, c.record[(int)JobKind::Race].done >= 5);
    won(HomeAward::Finds, c.foundCount() >= 30);
    won(HomeAward::Story, m_w.story->over());
    return h;
}

PhotoFeed CityPages::photoFeed(const CityPagesFeed& f) const {
    PhotoFeed p;
    p.hour = f.hour; p.sky = f.sky; p.snow = f.snow; p.player = f.feet;
    p.eye = f.eye; p.fov = f.fov;
    p.yaw = std::atan2(f.eyeForward.x, f.eyeForward.z);
    p.pitch = std::asin(clampf(f.eyeForward.y, -1.0f, 1.0f));
    p.trace = f.trace; p.floor = f.floor; p.things = f.things;
    return p;
}

PhoneFeed CityPages::phoneFeed(const CityPagesFeed& f) {
    PhoneFeed p;
    p.dt = f.dt; p.clock = f.clock; p.day = m_w.shops->day() + 1; p.hour = f.hour; p.cash = f.cash; p.stars = f.stars;
    p.line = m_w.phone; p.pos = f.feet;
    p.marker = f.marker; p.markerPos = f.markerPos; p.markerName = "the marker";
    p.places = &m_places; p.shops = &m_shops;
    p.sky = f.sky; p.degrees = f.degrees; p.rain = f.rain; p.wind = f.wind;
    p.album = &photo.album; p.photoStars = photo.album.total(); p.photoFound = photo.album.found();
    p.cabNear = f.afoot && f.feet.y > -1.0f;
    p.away = f.away;
    m_factsIn -= f.dt;
    if (m_factsIn <= 0.0f) { m_factsIn = 1.0f; m_facts.clear(); phoneFacts(m_facts, &m_w.jobs->career, m_w.journal, &m_w.story->book()); }
    p.facts = m_facts;
    // The shops that bring things: one of each kind that sells what a bag can hold.
    m_shopsIn -= f.dt;
    if (m_shopsIn <= 0.0f && handset.isOpen() && m_w.detail) {
        m_shopsIn = 20.0f;
        m_shops.clear();
        for (ShopKind k : { ShopKind::Deli, ShopKind::Pizza, ShopKind::Pharmacy, ShopKind::Electronics, ShopKind::Clothes, ShopKind::Hardware, ShopKind::Books }) {
            const NyPlace* best = nullptr;
            for (const NyPlace& q : m_w.detail->places)
                if (q.use == NyUse::Shop && q.id == (int)k && (!best || lengthSq(q.pos - f.feet) < lengthSq(best->pos - f.feet))) best = &q;
            if (!best) continue;
            const ShopAt at = shopAt(k, best->name);
            const ShopHours h = shopHours(at);
            PhoneShop s;
            s.name = best->name; s.open = h.open(f.hour);
            char t[32]; std::snprintf(t, sizeof(t), "%02d:00 - %02d:00", (int)h.from % 24, (int)h.to % 24);
            s.hours = t;
            for (const ShopOffer& o : m_w.shops->offers(at, f.hour, f.cash))
                if (o.item().stock > 0) s.goods.push_back({ o.id, o.item().name, o.item().line, o.price, o.left == 0 });
            m_shops.push_back(std::move(s));
        }
    }
    return p;
}

// ---- what comes back ------------------------------------------------------------------
void CityPages::apply(const HomesOut& o, CityPagesOut& out, bool tell) {
    out.cash += o.cash; out.health += o.health; out.breath += o.breath; out.hours += o.hours; out.stars += o.stars;
    if (o.outfit != -2) out.outfit = o.outfit;
    m_moved |= o.moved;
    if (tell && !o.say.empty()) out.say.push_back(o.say);
}

void CityPages::phoneEvents(const CityPagesFeed& f, CityPagesOut& out) {
    for (const PhoneEvent& e : handset.take()) switch (e.what) {
    case PhoneEvent::HailCab:    out.hailCab = true; break;
    case PhoneEvent::SetMarker:  out.setMarker = true; out.marker = e.pos; break;
    case PhoneEvent::OpenMap:    handset.close(); out.openMap = true; break;
    case PhoneEvent::OpenCamera: handset.close(); openPhoto(f); break;
    case PhoneEvent::Alarm:      out.say.push_back("The alarm: it is time."); break;
    case PhoneEvent::Deliver: {
        // Paid at the door; the shop has already said yes, whatever hour it is now.
        out.cash -= e.money;
        const ShopResult r = m_w.shops->buy(shopAt((ShopKind)(e.id / 100), e.shop.c_str()), e.id, 12.0f, 1 << 20);
        if (r.ok) { out.health += r.health; out.breath += r.breath; if (r.outfit >= 0) out.outfit = r.outfit; }
        out.say.push_back(e.shop + " has brought: " + e.name);
        break;
    }
    default: break;
    }
}

bool CityPages::use(const CityPagesFeed& f, CityPagesOut& out) {
    if (!f.newYork || reach.page == HomePage::None) return false;
    if (reach.page == HomePage::Play) apply(homes.play(reach.item), out, true);
    else homePage.open(reach, homes, homesFeed(f));
    return true;
}

void CityPages::update(const CityPagesFeed& f, CityPagesOut& out) {
    if (!f.newYork) return;
    handset.update(phoneFeed(f));
    phoneEvents(f, out);
    HomesFeed h = homesFeed(f);
    apply(homes.update(f.dt, h), out, true);
    reach = f.afoot ? homes.reach(h) : HomeReach();
    mending = homes.mending(h);
    if (m_moved) {
        homes.standing(m_stands);
        m_solids.clear();
        for (const HomePlaced& p : m_stands) homePlacedSolids(p, m_solids);
        out.furnitureMoved = true;
        m_moved = false;
    }
    if (m_furniture) {
        std::vector<HomePlaced> tried;
        const bool trying = homePage.furniture(homes, h, tried);
        m_furniture->set(trying ? tried : m_stands);
        m_furniture->playing = trying ? -1 : homes.playingAt();
    }
}

void CityPages::frame(DevUI& ui, const Window& win, const DevUIInput& base, const CityPagesFeed& f, CityPagesOut& out, float w, float h) {
    if (!f.newYork) return;
    const bool was = isOpen();
    DevUIInput in = base;
    in.mouseX = win.mouseX(); in.mouseY = win.mouseY();
    in.mouseDown = win.keyDown(VK_LBUTTON); in.mouseClicked = win.keyPressed(VK_LBUTTON);
    in.wheel = win.wheel();
    in.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
    in.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
    in.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
    in.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
    in.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
    in.navFast = win.keyDown(VK_SHIFT);
    if (homePage.isOpen()) {
        if (win.keyPressed(VK_ESCAPE) && !homePage.back(homesFeed(f), homes)) homePage.close();
        if (homePage.isOpen()) apply(homePage.update(in, f.dt, homes, homesFeed(f), w, h, ui), out, false);
        if (homePage.eye(out.eye, out.target)) { out.view = true; out.fovY = 72.0f * PI / 180.0f; }
        if (homePage.isOpen()) homePage.draw(ui, homes, homesFeed(f), w, h);
        out.fixedView = true;
    } else if (photo.isOpen()) {
        PhotoInput p;
        p.ui = in;
        // The letters fly the camera here, so only the arrows pick a line.
        p.ui.navUp = win.keyPressed(VK_UP); p.ui.navDown = win.keyPressed(VK_DOWN);
        p.ui.navLeft = win.keyPressed(VK_LEFT); p.ui.navRight = win.keyPressed(VK_RIGHT);
        p.ui.navActivate = win.keyPressed(VK_RETURN);
        auto axis = [&](int plus, int minus) { return (win.keyDown(plus) ? 1.0f : 0.0f) - (win.keyDown(minus) ? 1.0f : 0.0f); };
        p.moveRight = axis('D', 'A'); p.moveAhead = axis('W', 'S'); p.moveUp = axis('E', 'Q');
        p.turn = axis('X', 'Z');
        p.fast = win.keyDown(VK_SHIFT);
        if (win.keyDown(VK_RBUTTON)) { p.lookX = win.mouseDX() * 0.0022f; p.lookY = win.mouseDY() * 0.0022f; }
        p.snap = win.keyPressed(VK_SPACE); p.hide = win.keyPressed('H'); p.nextPage = win.keyPressed(VK_TAB);
        p.reset = win.keyPressed('R'); p.focusHere = win.keyPressed('F'); p.back = win.keyPressed(VK_ESCAPE);
        photo.day = m_w.shops->day() + 1;
        photo.frame(ui, photoFeed(f), p, w, h, f.dt);
        const PhotoCamera& c = photo.camera();
        out.fixedView = true;
        if (photo.isOpen()) { out.view = true; out.eye = c.eye; out.target = c.eye + c.forward(); out.fovY = c.fovY(); out.roll = c.roll; }
    } else if (handset.isOpen()) {
        PhoneInput p;
        p.ui = in;
        p.back = win.keyPressed(VK_ESCAPE) || win.keyPressed(VK_RBUTTON);
        p.erase = win.keyPressed(VK_BACK);
        handset.frame(ui, phoneFeed(f), p, w, h, f.dt);
        phoneEvents(f, out);
    } else if (!f.away) {
        const float s = ui.scale();
        handset.banner(ui, w - 340.0f * s, 0.30f * h, 320.0f * s);
    }
    out.picture.swap(m_picture);
    out.mouseBack = was && !isOpen();
}

void CityPages::sound(const CityPagesFeed& f, const Traffic& traffic, bool driving) {
    CityRadioFeed r;
    r.clock = f.clock;
    r.station = m_w.dash->station();
    r.gain = m_w.dash->musicGain() * f.musicVolume;
    r.where = driving ? RadioWhere::Cabin : RadioWhere::Pocket;
    r.ear = f.eye; r.right = f.eyeRight; r.shut = driving ? 1.0f : 0.0f;
    m_sources.clear();
    for (int i = 0; i < traffic.count(); ++i) {
        const TrafficCar& c = traffic.car(i);
        const int id = (int)(c.aggression * 1.0e6f);       // stays with a driver, whatever place they have in the list
        if (lengthSq(c.pos - f.eye) > sq(32.0f)) continue;
        const int s = CityRadio::stationOfCar(id);
        if (s >= 0) m_sources.push_back({ id, RadioWhere::Passing, s, c.pos, f.musicVolume });
    }
    if (m_w.detail)
        for (size_t i = 0; i < m_w.detail->places.size(); ++i) {
            const NyPlace& p = m_w.detail->places[i];
            if (p.use != NyUse::Shop || lengthSq(p.pos - f.eye) > sq(22.0f) || !shopHours(shopAt((ShopKind)p.id, p.name)).open(f.hour)) continue;
            m_sources.push_back({ 1000000 + (int)i, RadioWhere::Shop, CityRadio::stationOfShop(p.name), p.pos + Vec3(0, 2, 0), f.musicVolume });
        }
    r.others = m_sources.data(); r.otherCount = (int)m_sources.size();
    radio.update(r);
}

} // namespace pm
