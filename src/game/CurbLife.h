// =============================================================================
//  CurbLife.h - what is seen and heard round the parked cars: somebody at a door,
//  a van's driver carrying parcels in, the warden with the pad, an alarm that will
//  not stop. Turns CurbCars::events() into people for CityEventsDraw and into noise.
// =============================================================================
#pragma once
#include <vector>
#include "CityEvents.h"
#include "CurbCars.h"
#include "../world/LandHeight.h"

namespace pm {

class CurbLife {
public:
    void update(const std::vector<CurbEvent>& news, float dt) {
        for (const CurbEvent& e : news) {
            switch (e.kind) {
            case CurbEventKind::AlarmOff:
                for (Act& a : m_acts) if (a.e.kind == CurbEventKind::AlarmOn && a.e.car == e.car) a.left = 0.0f;
                break;
            case CurbEventKind::AlarmOn: add(e, 40.0f); break;
            case CurbEventKind::GetIn: case CurbEventKind::GetOut: case CurbEventKind::Unload:
            case CurbEventKind::Ticket: case CurbEventKind::Clamp: add(e, e.seconds); break;
            case CurbEventKind::Door: case CurbEventKind::Glass: case CurbEventKind::Metal: case CurbEventKind::Horn: add(e, 0.7f); break;
            default: break;
            }
        }
        people.clear();
        noise.clear();
        size_t kept = 0;
        for (size_t i = 0; i < m_acts.size(); ++i) {
            Act a = m_acts[i];
            a.t += dt; a.left -= dt;
            if (a.left <= 0.0f) continue;
            const size_t had = people.size();
            show(a);
            // relief: the places are level with the car's middle, whoever stands or walks there is on his own ground.
            for (size_t k = had; k < people.size(); ++k)
                if (const float land = Land::streetAt(people[k].pos.x, people[k].pos.z); land > 0.0f) people[k].pos.y = land;
            m_acts[kept++] = a;
        }
        m_acts.resize(kept);
    }

    std::vector<EventPerson> people;
    std::vector<EventNoise>  noise;

private:
    struct Act { CurbEvent e; float t = 0.0f, left = 0.0f; uint32_t id = 0; };
    std::vector<Act> m_acts;
    uint32_t m_next = 1;

    void add(const CurbEvent& e, float seconds) {
        if (m_acts.size() > 40) return;
        Act a;
        a.e = e; a.left = seconds; a.id = m_next++;
        m_acts.push_back(a);
    }
    void sound(const Act& a, CityVoiceKind k, float gain, uint32_t beat = 0) {
        EventNoise n;
        n.kind = k; n.pos = a.e.pos + Vec3(0, 0.8f, 0); n.gain = gain; n.id = 0x10000000u ^ (a.id * 256u + (beat & 255u));
        noise.push_back(n);
    }
    void show(const Act& a) {
        EventPerson p;
        p.pos = a.e.pos; p.yaw = a.e.yaw; p.seed = (uint32_t)a.e.car * 2654435761u + 13u;
        switch (a.e.kind) {
        case CurbEventKind::AlarmOn:                                           // half a second on, half a second off
            if (std::fmod(a.t, 1.0f) < 0.5f) sound(a, CityVoiceKind::Horn, 0.55f, (uint32_t)a.t);
            break;
        case CurbEventKind::Horn:  sound(a, CityVoiceKind::Horn, 0.9f); break;
        case CurbEventKind::Door:  sound(a, CityVoiceKind::ShopDoor, 0.6f); break;
        case CurbEventKind::Glass: case CurbEventKind::Metal: sound(a, CityVoiceKind::Clatter, 0.9f); break;
        case CurbEventKind::Ticket: case CurbEventKind::Clamp:
            p.act = a.e.kind == CurbEventKind::Ticket ? FolkAct::Paper : FolkAct::OnHips;
            people.push_back(p);
            break;
        case CurbEventKind::Unload: {
            // To the door with something, back without, until it is time to drive on.
            const Vec3 way(a.e.to.x - a.e.pos.x, 0, a.e.to.z - a.e.pos.z);
            const float far_ = std::max(length(way), 0.5f), pace = 1.15f, rest = 2.2f, lap = 2.0f * (far_ / pace + rest);
            const float u = std::fmod(a.t, lap);
            const bool back = u > 0.5f * lap;
            const float v = back ? u - 0.5f * lap : u, gone = std::min(v * pace, far_);
            const Vec3 d = way * (1.0f / far_);
            p.pos = back ? a.e.to - d * gone : a.e.pos + d * gone;
            p.pos.y = lerpf(a.e.pos.y, a.e.to.y, back ? 1.0f - gone / far_ : gone / far_);
            p.yaw = std::atan2(back ? -d.x : d.x, back ? -d.z : d.z);
            if (gone < far_) { p.pose = EventPose::Walk; p.travel = a.t * pace; p.speed = pace; p.carry = back ? FolkCarry::Free : FolkCarry::Case; }
            else p.act = back ? FolkAct::Bags : FolkAct::OnHips;
            people.push_back(p);
            break;
        }
        default: people.push_back(p); break;                                    // at the door, with the key
        }
    }
};

} // namespace pm
