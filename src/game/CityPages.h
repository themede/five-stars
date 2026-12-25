// =============================================================================
//  CityPages.h - the handset, the camera, the player's homes and the radio, as the
//  game has them: what each is told every frame, which keys open them, and what
//  comes back to be done to the player and the world.
//
//  They are kept together because each needs nearly the same facts, and so that the
//  frame loop has one thing to call and one answer to carry out.
// =============================================================================
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../audio/CityRadio.h"
#include "../world/NyHomes.h"
#include "HomesScreen.h"
#include "PhoneApps.h"
#include "PhotoMode.h"

namespace pm {
class Radio;
class JobCenter;
class Shops;
class Story;
class Traffic;
class Window;
struct GameRecords;
struct SlotExtra;

struct CityPagesFeed {
    float  dt = 1.0f / 60.0f;
    double clock = 0.0;               // the railway's
    float  hour = 12.0f;
    int    cash = 0, stars = 0;
    float  health = 100.0f;
    Vec3   feet;
    bool   afoot = true, fighting = false;
    bool   newYork = false;
    bool   away = false;              // a menu or another page has the screen
    bool   marker = false; Vec3 markerPos;
    int    sky = 0; float degrees = 15.0f, rain = 0.0f, wind = 1.0f, snow = 0.0f;
    Vec3   eye, eyeForward = Vec3(0, 0, 1), eyeRight = Vec3(1, 0, 0);
    float  fov = 1.0f;
    float  musicVolume = 1.0f;
    const std::vector<PhotoThing>* things = nullptr;      // asked for only while the camera is out
    std::function<float(const Vec3&, const Vec3&, float)> trace;
    std::function<float(const Vec3&)> floor;
};

// What the frame loop does about it. Differences, but for what is -1 or -2 for "leave it".
struct CityPagesOut {
    int    cash = 0, stars = 0, outfit = -2;
    float  health = 0.0f, breath = 0.0f, hours = 0.0f;
    bool   hailCab = false, openMap = false, clearMarker = false;
    bool   setMarker = false; Vec3 marker;
    std::vector<std::string> say;     // lines for the notices
    bool   furnitureMoved = false;
    // The view while a page has it.
    bool   fixedView = false, view = false; Vec3 eye, target; float fovY = 0.0f, roll = 0.0f;
    bool   mouseBack = false;         // the last page has just closed
    std::string picture;              // write what is on the screen under this name
};

class CityPages {
public:
    PhoneApps    handset;
    PhotoMode    photo;
    Homes        homes;
    HomesScreen  homePage;
    HomeReach    reach;               // what the use key would do in a home, now
    float        mending = 0.0f;      // health a second, from resting at home
    CityRadio    radio;

    // The parts of the game they read. All outlive this.
    struct World {
        Shops* shops = nullptr; JobCenter* jobs = nullptr; Journal* journal = nullptr; Story* story = nullptr;
        GameRecords* records = nullptr; Phone* phone = nullptr; Radio* dash = nullptr;
        const NewYork* city = nullptr; const NyDetail* detail = nullptr;
    };
    void init(const World& w);
    // The furniture's mover, to be handed to the renderer with the rest.
    std::unique_ptr<NyMover> makeFurniture();

    void keep(SlotExtra& x) const;
    void load(const SlotExtra& x);

    bool isOpen() const { return handset.isOpen() || photo.isOpen() || homePage.isOpen(); }
    // The use key. False: nothing of ours is here.
    bool use(const CityPagesFeed& f, CityPagesOut& out);
    void openPhoto(const CityPagesFeed& f) { photo.open(photoFeed(f)); }

    // Every frame, before the movers: time passes in the homes and on the handset.
    void update(const CityPagesFeed& f, CityPagesOut& out);
    // The page that is open, or the strip that slides in when a message comes.
    void frame(DevUI& ui, const Window& win, const DevUIInput& base, const CityPagesFeed& f, CityPagesOut& out, float w, float h);
    // Music: in the car, from passing cars and open shops, or from a set on the shoulder.
    void sound(const CityPagesFeed& f, const Traffic& traffic, bool driving);

    // To walk into, and what the lamps give.
    const std::vector<NewYork::Solid>& solids() const { return m_solids; }
    void lights(std::vector<CityLamp>& out) const { if (m_furniture) m_furniture->lights(out); }

private:
    HomesFeed homesFeed(const CityPagesFeed& f) const;
    PhotoFeed photoFeed(const CityPagesFeed& f) const;
    PhoneFeed phoneFeed(const CityPagesFeed& f);
    void apply(const HomesOut& o, CityPagesOut& out, bool tell);
    void phoneEvents(const CityPagesFeed& f, CityPagesOut& out);

    World m_w;
    HomeFurniture* m_furniture = nullptr;
    std::vector<HomePlaced> m_stands;
    std::vector<NewYork::Solid> m_solids;
    bool  m_moved = true;
    std::vector<PhonePlace> m_places;
    std::vector<PhoneShop>  m_shops;
    PhoneFacts m_facts;
    float m_factsIn = 0.0f, m_shopsIn = 0.0f;
    std::string m_picture;
    std::vector<CityRadioSource> m_sources;
};

} // namespace pm
