// =============================================================================
//  audio_mix.cpp - does a bang behind a wall arrive quieter?
//
//  The mix is the first thing that knows both how loud a source is AND whether
//  a shed sits between it and the ear. A footstep on metal and a footstep on
//  sand also have to come out different, or the surface table is decoration.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\audio_mix.cpp
//        src\audio\Mix.cpp src\audio\Hearing.cpp
//        /Fobuild\tobj\ /Fe:build\audio_mix.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/audio/Mix.h"
#include "../src/vehicle/Engine.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.4f\n", what, got);
}

int main() {
    AudioMix mix;
    mix.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));

    // ------------------------------------------------------------- distance --
    MixStep nearStep;
    nearStep.pos = Vec3(0, 0, 0.4f);
    nearStep.surface = Surface::Concrete;
    nearStep.strength = 1.0f;
    nearStep.loudness = 1.0f;
    mix.foot(nearStep);
    mix.update(1.0f / 60.0f);
    const float nearFoot = mix.bus(MixBus::Foot);
    check(nearFoot > 0.25f, "a step at your own feet is loud", nearFoot);

    AudioMix farMix;
    farMix.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    MixStep farStep = nearStep;
    farStep.pos = Vec3(0, 0, 40.0f);
    farMix.foot(farStep);
    farMix.update(1.0f / 60.0f);
    const float farFoot = farMix.bus(MixBus::Foot);
    check(farFoot < nearFoot * 0.15f, "the same step 40 m away is quiet", farFoot);

    // ------------------------------------------------------------- occlusion --
    HearWall shed;
    shed.center = Vec3(0, 1.2f, 6.0f);
    shed.half   = Vec3(2.0f, 1.2f, 0.25f);
    shed.absorb = 0.88f;

    AudioMix openMix, shutMix;
    openMix.setEar(Vec3(0, 1.6f, 0));
    shutMix.setEar(Vec3(0, 1.6f, 0));
    shutMix.setWalls(&shed, 1);
    openMix.gun(Vec3(0, 1.2f, 12.0f), 80.0f, 1.0f);
    shutMix.gun(Vec3(0, 1.2f, 12.0f), 80.0f, 1.0f);
    openMix.update(1.0f / 60.0f);
    shutMix.update(1.0f / 60.0f);
    const float openGun = openMix.bus(MixBus::Gun);
    const float shutGun = shutMix.bus(MixBus::Gun);
    check(openGun > 0.04f, "a rifle in the open arrives", openGun);
    check(shutGun < openGun * 0.25f, "the same rifle behind a shed is muffled", shutGun);

    // Same room: source and ear inside the box must not mute themselves.
    HearWall room;
    room.center = Vec3(0, 1.5f, 0);
    room.half   = Vec3(4.0f, 1.5f, 4.0f);
    room.absorb = 0.90f;
    AudioMix roomMix;
    roomMix.setEar(Vec3(0, 1.6f, 0));
    roomMix.setWalls(&room, 1);
    MixStep indoor = nearStep;
    indoor.pos = Vec3(1.0f, 0, 1.0f);
    roomMix.foot(indoor);
    roomMix.update(1.0f / 60.0f);
    check(roomMix.bus(MixBus::Foot) > 0.20f, "an indoor step is not eaten by its own room",
          roomMix.bus(MixBus::Foot));

    // ------------------------------------------------------------- surface --
    const MixTimbre metal = mixTimbre(Surface::Metal);
    const MixTimbre sand  = mixTimbre(Surface::Sand);
    check(metal.tone > sand.tone * 4.0f, "metal rings higher than sand", metal.tone);
    check(sand.noise > metal.noise, "sand is grit, metal is a hit", sand.noise);
    check(sand.decay > metal.decay * 0.6f, "sand hangs on longer than a click", sand.decay);

    AudioMix metMix, sanMix;
    metMix.setEar(Vec3(0, 1.6f, 0));
    sanMix.setEar(Vec3(0, 1.6f, 0));
    MixStep ms = nearStep; ms.surface = Surface::Metal; ms.loudness = 1.15f;
    MixStep ss = nearStep; ss.surface = Surface::Sand;  ss.loudness = 0.38f;
    metMix.foot(ms);
    sanMix.foot(ss);
    metMix.update(1.0f / 60.0f);
    sanMix.update(1.0f / 60.0f);
    check(metMix.bus(MixBus::Foot) > sanMix.bus(MixBus::Foot),
          "metal step is louder than sand at the same strength",
          metMix.bus(MixBus::Foot) - sanMix.bus(MixBus::Foot));

    MixVoice voices[8];
    const int nv = metMix.voices(voices, 8);
    check(nv >= 1, "a step becomes a voice the output can play", (double)nv);
    if (nv >= 1) {
        check(voices[0].tone > 1000.0f, "the metal voice kept its ring", voices[0].tone);
    }

    // ------------------------------------------------------------- decay ----
    AudioMix decay;
    decay.setEar(Vec3(0, 1.6f, 0));
    decay.foot(nearStep);
    decay.update(1.0f / 120.0f);
    const float t0 = decay.bus(MixBus::Foot);
    for (int i = 0; i < 30; ++i) decay.update(1.0f / 60.0f);
    check(decay.bus(MixBus::Foot) < t0 * 0.15f, "a step dies instead of sticking",
          decay.bus(MixBus::Foot));

    // ------------------------------------------------------------- engine ---
    EngineAudio ea;
    ea.rpmNorm = 0.2f;
    ea.load = 0.1f;
    AudioMix idle, wot;
    idle.setEar(Vec3(0, 1.6f, 0));
    wot.setEar(Vec3(0, 1.6f, 0));
    idle.setEngine(ea, Vec3(0, 0.5f, 4.0f));
    ea.rpmNorm = 0.9f;
    ea.load = 1.0f;
    wot.setEngine(ea, Vec3(0, 0.5f, 4.0f));
    idle.update(1.0f / 60.0f);
    wot.update(1.0f / 60.0f);
    check(wot.bus(MixBus::Engine) > idle.bus(MixBus::Engine) * 1.4f,
          "a loaded engine is louder than an idle",
          wot.bus(MixBus::Engine) / std::max(idle.bus(MixBus::Engine), 1.0e-4f));

    // ------------------------------------------------------------- weather --
    AudioMix wx;
    wx.setEar(Vec3(0, 1.6f, 0));
    wx.setWind(0.8f);
    wx.setRain(0.6f);
    wx.clap(Vec3(0, 40, 80), 0.7f);
    wx.update(1.0f / 60.0f);
    check(wx.bus(MixBus::Wind) > 0.2f, "wind is a loop, not a one-shot", wx.bus(MixBus::Wind));
    check(wx.bus(MixBus::Rain) > 0.15f, "rain is a loop", wx.bus(MixBus::Rain));
    check(wx.bus(MixBus::Thunder) > 0.3f, "a clap arrives at the ear", wx.bus(MixBus::Thunder));

    wx.impact(Vec3(0, 0.4f, 3.0f), 12000.0f);
    wx.update(1.0f / 60.0f);
    check(wx.bus(MixBus::Impact) > 0.05f, "a crash is a bus of its own", wx.bus(MixBus::Impact));

    if (g_fail) {
        std::printf("\n%d failed\n", g_fail);
        return 1;
    }
    std::printf("\nall ok\n");
    return 0;
}
