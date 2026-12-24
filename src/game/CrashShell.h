// =============================================================================
//  CrashShell.h - a vehicle's shell (VehicleShell.h) on a car that crashes
//  (phys/CarHybrid.h) with its parts (phys/CarParts.h).
//
//  Once a frame, after the physics, follow() looks at both and has the shell
//  look like it: every part where its nodes are, on the car or lying in the
//  road; the wheels where the chassis or the world has them; a laminated pane
//  cracked, a tempered one gone and its crumbs falling; a broken lamp dark.
//  It reads and never writes, and needs no events: what it shows is the state
//  the parts are in, so a car loaded from a save is drawn as it was left.
//
//      CrashShell view;
//      view.build(car, parts, usualPaint(car.def));
//      skins.dress(view.shell);
//      each frame:  view.lights(on, braking); view.follow(dt); view.upload(gfx);
//      each pass:   view.draw(gfx, tint, shadow);
//
//  While nothing on the car has moved against the car, follow() costs a look
//  at its nodes and the shell keeps the vertices it has.
// =============================================================================
#pragma once
#include <vector>
#include "../phys/CarHybrid.h"
#include "../phys/CarParts.h"
#include "VehicleShell.h"

namespace pm {

class CrashShell {
public:
    VehicleShell shell;

    // Both must outlive this, or build() be called again.
    void build(const CarHybrid& car, const CarParts& parts, const Vec3& paint);
    // Reads the car's events too, for what has been scraped: whoever clears
    // them does so after this.
    void follow(float dt);
    // Something the car had to tell, if it is not among its events. A Scrape
    // leaves its mark; the rest is seen without being told.
    void tell(const CrashEvent& e);
    // The car has been repaired, or loaded: it has not been through what it is
    // now in, so nothing falls and nothing is left on the road.
    void restored();
    // Head and tail lamps lit; the tail brighter still for the brakes.
    void lights(bool on, bool brake) { m_on = on; m_brake = brake; }

    void upload(Renderer& gfx);
    void draw(Renderer& gfx, const Vec3& tint, bool shadow) const;
    void release();

    // ---- asking ----
    Mat4 carToWorld() const { return m_toWorld; }
    // How far above its nodes a part that came off is drawn, m (layOut).
    float lift(int part) const;
    // A crumb of tempered glass: world.
    struct Crumb {
        Vec3 x, v, w;                     // where, how fast, how fast it turns
        Quat q = Quat::identity();
        float size = 0.01f;
        bool still = false;
    };
    const std::vector<Crumb>& crumbs() const { return m_crumbs; }
    float lastMs() const { return m_ms; }
    int   poses() const { return m_poses; }      // times the shell was posed

private:
    struct Off { const SoftBody* body; float lift; };     // what came off, and how far up it is drawn
    void layOut(Off& o);
    void look(bool lived);                // glass and lamps, as the parts say
    void spill(int slot);
    void fall(float dt);

    const CarHybrid* m_car = nullptr;
    const CarParts* m_parts = nullptr;
    std::vector<Vec3> m_x, m_posed;       // nodes in car space: now, and as last posed
    std::vector<Off>  m_off;
    std::vector<int>  m_home;             // which body each is in: 0 the car, 1.. m_off, below 0 a wheel
    std::vector<GlassState> m_glass;      // by part, as shown
    int   m_torn = -1, m_left = -1;       // beams torn and bodies off, as the shell knows them
    bool  m_unrested = false;             // posed since the shell was last put to rest
    int   m_still = 0;                    // frames nothing has moved
    int   m_settle = 0;                   // more poses to come: a node's turn lags its place
    bool  m_fresh = true;
    size_t m_heard = 0;                   // of the car's events
    CrashEvent m_last;                    // the last of those, to know the list by
    bool  m_on = false, m_brake = false;
    Mat4  m_toWorld = Mat4::identity();
    std::vector<Crumb> m_crumbs;
    size_t m_oldest = 0;                  // the next to make room
    bool   m_crumbsMoved = false;
    Vec3   m_crumbsAt;                    // the mesh's origin
    SimpleMeshData m_crumbMesh;
    GpuMesh m_crumbGpu;
    float m_ms = 0.0f;
    int   m_poses = 0;
};

} // namespace pm
