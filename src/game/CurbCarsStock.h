// =============================================================================
//  CurbCarsStock.h - the models of NyCars on the graphics card, once for everybody:
//  the cars at the kerb (CurbCarsRender), the traffic, whatever the player drives.
//
//  A thread of its own makes the meshes, so that neither the start of the game nor
//  the first step into a street waits for them; the renderer takes over a few a
//  frame. Until a model is there its next coarser one is drawn.
// =============================================================================
#pragma once
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "CarRoom.h"
#include "CurbCarsPlan.h"

namespace pm {

class CurbCarStock {
public:
    CurbCarStock() = default;
    ~CurbCarStock() { release(); }
    CurbCarStock(const CurbCarStock&) = delete;
    CurbCarStock& operator=(const CurbCarStock&) = delete;

    void create();                       // starts the thread
    void release();                      // before the device goes
    void pump(Renderer& gfx);            // once a frame, outside the passes: at most `perFrame` models go to the card
    int  perFrame = 2;
    int  ready() const { return m_there; }                       // of kNyCars * kNyCarLods * kNyCarLooks

    // One car by itself. `lod` as CurbCarsPlan has it, or from the distance. Returns the draws it took.
    int  draw(Renderer& gfx, const CurbPose& p, int lod, float away, CurbPass pass, float damage = 0) const;
    static int lodAt(float away) { return away < 18 ? 0 : away < 72 ? 1 : 2; }
    // Who sits where in it. Null until its finest model is there: before that its windows are dark.
    const CarRoom* room(NyCarId id, int look) const { const Gpu* g = m_gpu.empty() ? nullptr : &m_gpu[(size_t)key(id, 0, look)]; return g && g->there && !g->room.seats.empty() ? &g->room : nullptr; }

    // Many cars in one mesh, made on the thread. `coarse`: one mesh of the coarsest, in `paint`; else three of the middle one.
    struct Merged { uint64_t ticket = 0; Vec3 origin; SimpleMeshData paint, trim, gloss; };
    uint64_t merge(const std::vector<CurbPose>& cars, const Vec3& origin, bool coarse);
    bool     fetch(Merged& out);                                 // one that is done, if there is one

    static Material paintwork(float damage = 0), plastics(), chrome(), farOff();

private:
    struct Gpu { GpuMesh paint, trim, still, gloss, wheel, glass, pane[kNyCarPanes], shard[kNyCarPanes], lit[kNyCarLamps]; Vec3 wheelAt[4], ticketAt, ticketUp; bool there = false; CarRoom room; };
    struct Made { int key = 0; std::shared_ptr<const NyCarModel> model; SimpleMeshData still, glass; CarRoom room; };
    struct Job { uint64_t ticket; Vec3 origin; bool coarse; std::vector<CurbPose> cars; };
    static int key(NyCarId id, int lod, int look) { return ((int)id * kNyCarLods + lod) * kNyCarLooks + look; }
    const Gpu* at(NyCarId id, int lod, int look) const;
    void work();
    std::shared_ptr<const NyCarModel> model(int key);            // the thread's own

    std::vector<Gpu> m_gpu;
    GpuMesh m_clamp, m_ticket, m_crumbs;
    int m_there = 0;
    std::vector<std::shared_ptr<const NyCarModel>> m_models;     // of the two coarser levels, touched by the thread alone
    std::thread m_thread;
    std::mutex m_lock;
    std::condition_variable m_wake;
    std::deque<Job> m_jobs;
    std::deque<Made> m_made;
    std::deque<Merged> m_done;
    uint64_t m_ticketNo = 0;
    bool m_stop = false;
};

} // namespace pm
