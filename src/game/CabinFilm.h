// CabinFilm.h - `-carfilm [views]`: the pictures a car's cabin is judged by.
//
//   person.exe -village -vehicle 13 -carfilm -hour 14 -nohud -nodof -notraffic -nowild -shot 2
//
// One shotNNN.bmp per view, in the order asked for (all of them by default), then the
// game closes. tools/cabins/cabin.mjs runs it and names the files.
//
// `-carfilmall 0,1,2`: these cars one after another in the same game, all the views of
// each: starting the game takes longer than all the pictures. tools/cabins/filmall.mjs.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include "../vehicle/Chassis.h"
#include "../vehicle/Locators.h"

namespace pm {

class CabinFilm {
public:
    enum View { Driver, Dash, Console, Door, Seats, Rear, Front, Tail, Side, Count };
    static const char* name(int v) {
        static const char* n[] = { "driver", "dash", "console", "door", "seats", "rear", "front", "tail", "side" };
        return n[v];
    }

    explicit CabinFilm(bool on, const std::string& views, const std::string& cars = std::string()) {
        if (!on) return;
        for (size_t a = 0; a < cars.size() && cars[0] >= '0' && cars[0] <= '9';) {
            m_cars.push_back(std::atoi(cars.c_str() + a));
            a = std::min(cars.find(',', a), cars.size()) + 1;
        }
        for (size_t a = 0; a < views.size() && views[0] != '-';) {
            const size_t b = std::min(views.find(',', a), views.size());
            for (int v = 0; v < Count; ++v) if (views.substr(a, b - a) == name(v)) m_views.push_back((View)v);
            a = b + 1;
        }
        if (m_views.empty()) for (int v = 0; v < Count; ++v) m_views.push_back((View)v);
    }
    bool on() const { return !m_views.empty(); }
    bool next() { return ++m_at < m_views.size(); }
    // The car to go on with once the views are done, -1: none. The first is the game's own.
    int nextCar() {
        if (m_car + 1 >= m_cars.size()) return -1;
        m_at = 0;
        return m_cars[++m_car];
    }
    int firstCar() const { return m_cars.empty() ? -1 : m_cars[0]; }
    View view() const { return m_views[std::min(m_at, m_views.size() - 1)]; }
    bool inside() const { return on() && view() < Front; }
    // Only the view from behind the wheel has the driver in it.
    bool hidesDriver() const { return on() && view() != Driver; }

    // World eye, target and vertical field of view. `hip` is the driver's, body space.
    void look(const Vehicle& car, const Vec3& hip, Vec3& eye, Vec3& at, float& fov) const {
        const ChassisSpec& s = car.spec;
        const Quat q = car.rotation();
        auto world = [&](const Vec3& p) { return car.position() + rotate(q, p); };
        Vec3 e, t;
        fov = 1.155f;
        const float h = hip.y, z = hip.z;
        switch (view()) {
        case Driver:  e = hip + Vec3(0, .65f, .05f);      t = e + Vec3(0, -.1257f, 1.f); break;
        case Dash:    e = Vec3(0, h + .71f, z - .28f);    t = e + Vec3(0, -.40f, 1.f); break;
        case Console: e = Vec3(.05f, h + .72f, z + .02f); t = Vec3(0, h + .02f, z + .52f); fov = 1.0f; break;
        case Door:    e = Vec3(.42f, h + .62f, z + .16f); t = Vec3(-.62f, h + .10f, z + .10f); break;
        // The off-roader's screen stands upright, right before the wheel.
        case Seats:   e = Vec3(.04f, h + .66f, z + (s.kind == CarKind::SUV ? .50f : .72f)); t = Vec3(-.02f, h + .12f, z - .40f); break;
        case Rear:    e = Vec3(.0f, h + .66f, z + .02f);  t = Vec3(0, h + .16f, z - 1.2f); break;
        default: {
            // From outside: three quarters from the front, from the back, and square on.
            const Vec3 focus(0, .51f * s.bodyHeight - s.cgHeight, 0);
            const float turn = view() == Front ? -.72f : view() == Tail ? -2.42f : -HALF_PI;
            const Vec3 away = rotate(Quat::rotY(turn), Vec3(0, .20f, 1));
            fov = .49f;
            t = focus;
            e = focus + away * (std::max(s.bodyLength, 2.2f * s.bodyHeight) * 1.5f);
            break;
        }
        }
        eye = world(e);
        at = world(t);
    }

private:
    std::vector<View> m_views;
    std::vector<int> m_cars;
    size_t m_at = 0, m_car = 0;
};

} // namespace pm
