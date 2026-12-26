// =============================================================================
//  Camera.h - third person camera on a spring arm.
//  The focus point leads the character, the arm lengthens and the FOV widens
//  with speed, and the camera slowly settles behind the character while running.
//  A world trace, if one is provided, shortens the arm before it goes through
//  a wall; orbit locks and look-at are applied inside the update so a scripted
//  face shot is not a frame late.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "../game/Character.h"

namespace pm {

class ThirdPersonCamera {
public:
    // Segment trace used to keep the boom out of walls. `tHit` is metres from
    // `from` along the segment - the same convention IWorld::trace uses. Return
    // false when the segment is clear. Characters are the caller's problem:
    // ignore the player and anyone else the boom should be allowed to clip.
    using TraceFn = bool (*)(void* user, const Vec3& from, const Vec3& to, float& tHit);

    // The same question for a ball: how far can one of `radius` go from `from`
    // toward `to`. sweepBox() below is the answer for one box.
    using SweepFn = bool (*)(void* user, const Vec3& from, const Vec3& to, float radius, float& tHit);

    void init(const CharacterState& cs);

    // Turn the view by the mouse now, ahead of the body. Whoever steers by the
    // view calls this first and hands update() no mouse: otherwise the legs
    // are told where the view was looking a frame ago.
    void look(float mouseDX, float mouseDY);

    // Which way the keys send the person, in the view's frame (x right, z
    // ahead), zero when it is not keys. An order that is relative to the view
    // must not turn the view after itself: that is a circle.
    void setSteer(const Vec3& local) { m_steer = local; }

    void update(const CharacterState& cs, float mouseDX, float mouseDY, float wheel, float dt);

    // Recoil handed over by the weapon. Positive pitch kicks the view upwards;
    // the weapon's own recovery arrives later as a negative delta.
    void addAimPunch(float pitchRad, float yawRad) { m_pitch -= pitchRad; m_yaw = wrapPi(m_yaw + yawRad); }

    // Snap the boom to an orbit. A scripted face shot calls lockOrbit so the
    // mouse and the auto-align cannot walk it off that angle the same frame.
    void setOrbit(float yawRad, float pitchRad);
    void lockOrbit(float yawRad, float pitchRad);
    void unlockOrbit() { m_orbitLocked = false; }
    bool orbitLocked() const { return m_orbitLocked; }

    // Point the boom so the camera looks from the follow target toward `world`.
    void lookAt(const Vec3& world);

    // 0 = free third person, 1 = fully shouldered. Pulls the arm in, moves the
    // shoulder offset across and narrows the FOV by the optic magnification.
    void setAim(float adsFrac, float zoom) { m_ads = saturate(adsFrac); m_zoom = std::max(zoom, 0.05f); }
    float aimFrac() const { return m_ads; }

    // Rate of view rotation, rad/s - the weapon uses it to drive sway.
    float lookRate() const { return m_lookRate; }

    // Snap the arm to a length. The zoom wheel owns this the rest of the time,
    // but a person and a car do not want the same arm, so swapping what the
    // camera follows has to be able to say so. The visible length still damps.
    void setArmLength(float d) { m_distBase = clampf(d, minDistance, maxDistance); }

    // Drop the springs so the next frame is already this arm, focus and lens.
    // A portrait that eases in from the chase distance is a different picture
    // for the first second, which is the second a person looking at the
    // window actually sees.
    void snap(const CharacterState& cs);

    void setCollider(TraceFn fn, void* user) { m_trace = fn; m_traceUser = user; }
    void setSweep(SweepFn fn, void* user) { m_sweep = fn; m_sweepUser = user; }
    // Cuts `t` (metres along from-to) where the ball meets the box. A box the
    // ball already touches at the start is met by a smaller ball. With
    // `skipSlim` a post is no obstacle at all; without it, only to a lens that
    // would end up against it: a post in front of the picture is a post.
    static bool sweepBox(const Vec3& from, const Vec3& to, const Vec3& mn, const Vec3& mx,
                         float radius, bool skipSlim, float& t);

    // A fixed lens for reproducible pictures (`-cam` on the command line):
    // update() still runs the springs, then puts the camera exactly here.
    // fovRad <= 0 keeps the gameplay lens.
    void setFixedView(const Vec3& eye, const Vec3& target, float fovRad) {
        m_fixedOn = true; m_fixedEye = eye; m_fixedTarget = target; m_fixedFov = fovRad;
    }
    void clearFixedView() { m_fixedOn = false; m_roll = 0.0f; }
    void setRoll(float rad) { m_roll = rad; }        // of a fixed view: a camera held askew
    // The last word on this frame's lens, after update(): metres in its own axes
    // (right, up, ahead), radians to the right, down and clockwise. The next
    // update() starts without it. Nothing else here rolls.
    void nudge(const Vec3& by, float yaw, float pitch, float roll);
    bool fixedView() const { return m_fixedOn; }

    Mat4 view() const;
    Mat4 proj(float aspect) const;

    Vec3 position() const { return m_pos; }
    Vec3 forward()  const { return m_fwd; }
    Vec3 right()    const { return m_right; }
    Vec3 up()       const { return m_up; }
    float fov()     const { return m_fov; }
    float yaw()     const { return m_yaw; }
    float pitch()   const { return m_pitch; }
    // Metres from the lens to the focus point - what a follow-cam autofocus
    // would report, and what the DOF pass wants instead of a guessed constant.
    float focusDistance() const { return std::max(length(m_pos - m_focus.value), 0.05f); }
    float armLength() const { return m_occlude; }

    float sensitivity = 0.0028f;
    // The lowest the camera may go. Zero plus a margin while the world was one
    // flat plane; over the sea it is the bed, so the boom can follow a diver
    // under the surface.
    float floorHeight = 0.25f;
    // Chest height of the follow target, before aim lift and focusLift.
    float focusHeight = 1.34f;
    // Lifts the focus point off the chest. Zero while playing; a face shot
    // raises it to the head, because the boom otherwise frames a sternum.
    float focusLift = 0.0f;
    // Positive replaces the speed-based lens. Zero keeps the gameplay FOV.
    float fovOverride = 0.0f;
    // Metres along camera right, added to the aim point. A portrait uses it
    // so the face is not pinned under the crosshair or the minimap.
    float frameShift = 0.0f;
    // How far the view reaches, and how far the near plane may move out with the
    // arm. A long view wants the second as large as the scene allows.
    float farPlane = 400.0f;
    float nearMax  = 0.12f;
    float minDistance = 1.4f;
    float maxDistance = 8.0f;
    // How far short of a hit the lens sits, so the near plane is not inside
    // the wall the trace just found.
    float collisionRadius = 0.22f;
    // A person is being followed, not a car. The rules below the arm are other
    // ones: the view does not swing after the keys, the boom is a ball and
    // starts from the body, and a lens with no room behind him goes over the
    // shoulder. False is the car's camera, untouched.
    bool onFoot = false;
    // The ball the lens needs clear on foot, and the one it would like to have.
    float lensRadius = 0.20f;
    float roomRadius = 0.55f;
    // How far ahead it looks for a wall it is being swung or carried into.
    float foresee = 0.16f;      // s
    // Camera-side walk bob. Zero in a car, on a locked orbit, or while aiming.
    float bobScale = 1.0f;

private:
    void applyLook(float mdx, float mdy, const CharacterState& cs, float dt);
    void rebuildBasis();
    void placeArm(float dt);
    void placeArmOnFoot(const CharacterState& cs, float dt);
    Vec3 slide(const Vec3& from, const Vec3& by, float radius) const;
    float reach(const Vec3& focus, const Vec3& ahead, float wanted, float radius) const;
    float aimSlow() const;
    void keepAboveFloor();

    float m_yaw = 0.0f, m_pitch = 0.16f;
    float m_dist = 3.6f, m_distBase = 3.4f, m_occlude = 3.6f;
    float m_fov = 1.05f;
    Vec3  m_pos, m_fwd, m_right, m_up;
    bool  m_rolled = false;                   // m_up is not the world's: nudge()
    Spring3 m_focus;
    Spring1 m_fovSpring;
    float m_idleTime = 0.0f;
    float m_ads = 0.0f, m_zoom = 1.0f;
    float m_lookRate = 0.0f;
    Vec3  m_aimed;                                              // what the arm hangs from
    float m_tight = 0.0f, m_side = 1.0f, m_sideStep = 0.0f;     // past the shoulder in a narrow place
    float m_shoulder = 0.0f;
    float m_lookDX = 0.0f, m_lookDY = 0.0f;   // already turned by look(), for update() to know
    Vec3  m_steer;
    float m_close = 0.0f;                     // how much of the lens is over the shoulder
    float m_lift = 0.0f;
    float m_yawSeen = 0.0f, m_yawRate = 0.0f; // how fast the view is turning, rad/s
    float m_bobPhase = 0.0f;
    bool  m_orbitLocked = false;
    float m_orbitYaw = 0.0f, m_orbitPitch = 0.16f;
    TraceFn m_trace = nullptr;
    void*   m_traceUser = nullptr;
    SweepFn m_sweep = nullptr;
    void*   m_sweepUser = nullptr;
    bool  m_fixedOn = false;
    Vec3  m_fixedEye, m_fixedTarget;
    float m_fixedFov = 0.0f, m_roll = 0.0f;
    void applyFixedView();
};

} // namespace pm
