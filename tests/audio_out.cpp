// =============================================================================
//  audio_out.cpp - do the voices actually sound like different things?
//
//  The mix test already checks levels. This one renders PCM and asks whether
//  metal is brighter than sand, a gun starts with a crack, an engine at
//  3000 rpm has a firing period, and a source on the right is louder right.
//  That is the difference between a saw-plus-hiss and a mix you can play.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\audio_out.cpp
//        src\audio\Output.cpp src\audio\Mix.cpp src\audio\Hearing.cpp
//        /Fobuild\tobj\ /Fe:build\audio_out.exe
//        ole32.lib xaudio2.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/audio/Output.h"
#include "../src/vehicle/Engine.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static float monoAt(const short* pcm, int i) {
    return 0.5f * ((float)pcm[i * 2] + (float)pcm[i * 2 + 1]) / 32768.0f;
}

static void energySplit(const short* pcm, int i0, int i1, float* low, float* high) {
    float lp = 0.0f, eL = 0.0f, eH = 0.0f;
    for (int i = i0; i < i1; ++i) {
        const float x = monoAt(pcm, i);
        lp += (x - lp) * 0.06f;          // ~400 Hz at 44.1 k
        const float hp = x - lp;
        eL += lp * lp;
        eH += hp * hp;
    }
    *low = eL;
    *high = eH;
}

static float rmsCh(const short* pcm, int frames, int ch) {
    double acc = 0.0;
    for (int i = 0; i < frames; ++i) {
        const double x = (double)pcm[i * 2 + ch] / 32768.0;
        acc += x * x;
    }
    return (float)std::sqrt(acc / std::max(frames, 1));
}

static float peakAbs(const short* pcm, int frames) {
    int p = 0;
    for (int i = 0; i < frames * 2; ++i) {
        const int a = pcm[i] < 0 ? -pcm[i] : pcm[i];
        if (a > p) p = a;
    }
    return (float)p / 32768.0f;
}

static std::vector<short> renderSec(AudioOut& out, const AudioMix& mix, float sec) {
    const int n = (int)(sec * (float)AudioOut::sampleRate());
    std::vector<short> pcm((size_t)n * 2, 0);
    out.render(pcm.data(), n, mix);
    return pcm;
}

int main() {
    const int rate = AudioOut::sampleRate();

    // ------------------------------------------------------------- silence --
    AudioMix empty;
    empty.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    empty.update(1.0f / 60.0f);
    AudioOut out;
    out.reset();
    out.setGain(1.0f);
    auto quiet = renderSec(out, empty, 0.05f);
    check(peakAbs(quiet.data(), (int)quiet.size() / 2) < 0.02f,
          "an empty mix is silent", peakAbs(quiet.data(), (int)quiet.size() / 2));

    // ------------------------------------------------------------- surfaces --
    AudioMix met, san;
    met.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    san.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    MixStep ms;
    ms.pos = Vec3(0, 0, 0.4f);
    ms.strength = 1.0f;
    ms.loudness = 1.0f;
    ms.surface = Surface::Metal;
    MixStep ss = ms;
    ss.surface = Surface::Sand;
    met.foot(ms);
    san.foot(ss);
    met.update(1.0f / 60.0f);
    san.update(1.0f / 60.0f);

    AudioOut oMet, oSan;
    oMet.reset(); oMet.setGain(1.0f);
    oSan.reset(); oSan.setGain(1.0f);
    auto metPcm = renderSec(oMet, met, 0.12f);
    auto sanPcm = renderSec(oSan, san, 0.12f);
    const int nFoot = (int)metPcm.size() / 2;
    float metL, metH, sanL, sanH;
    energySplit(metPcm.data(), 0, nFoot, &metL, &metH);
    energySplit(sanPcm.data(), 0, nFoot, &sanL, &sanH);
    const float metBright = metH / std::max(metL + metH, 1.0e-8f);
    const float sanBright = sanH / std::max(sanL + sanH, 1.0e-8f);
    check(peakAbs(metPcm.data(), nFoot) > 0.02f, "a metal step has a waveform",
          peakAbs(metPcm.data(), nFoot));
    check(peakAbs(sanPcm.data(), nFoot) > 0.004f, "a sand step is not silent",
          peakAbs(sanPcm.data(), nFoot));
    check(metBright > sanBright * 1.15f, "metal is brighter than sand",
          metBright / std::max(sanBright, 1.0e-6f));

    // ------------------------------------------------------------- gun crack --
    AudioMix gun;
    gun.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    gun.gun(Vec3(0.2f, 1.4f, 0.5f), 110.0f, 1.0f);
    gun.update(1.0f / 60.0f);
    AudioOut oGun;
    oGun.reset(); oGun.setGain(1.0f);
    auto gunPcm = renderSec(oGun, gun, 0.20f);
    const int n8  = (int)(0.008f * rate);
    const int n40 = (int)(0.040f * rate);
    const int n80 = (int)(0.080f * rate);
    float cL, cH, bL, bH;
    energySplit(gunPcm.data(), 0, n8, &cL, &cH);
    energySplit(gunPcm.data(), n40, n80, &bL, &bH);
    const float crackHi = cH / std::max(cL + cH, 1.0e-8f);
    const float bodyHi  = bH / std::max(bL + bH, 1.0e-8f);
    check(peakAbs(gunPcm.data(), (int)gunPcm.size() / 2) > 0.05f,
          "a rifle shot has a peak", peakAbs(gunPcm.data(), (int)gunPcm.size() / 2));
    check(crackHi > bodyHi, "the shot starts brighter than its body",
          crackHi / std::max(bodyHi, 1.0e-6f));

    // ------------------------------------------------------------- engine ----
    EngineAudio ea;
    ea.rpm = 3000.0f;
    ea.rpmNorm = (3000.0f - 800.0f) / 6200.0f;
    ea.load = 0.7f;
    AudioMix eng;
    eng.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    eng.setEngine(ea, Vec3(0, 0.5f, 3.0f));
    eng.update(1.0f / 60.0f);
    AudioOut oEng;
    oEng.reset(); oEng.setGain(1.0f);
    const float sec = 0.25f;
    auto engPcm = renderSec(oEng, eng, sec);
    const int nEng = (int)engPcm.size() / 2;
    const int period = (int)std::round((float)rate / (3000.0f / 30.0f)); // I4 fire
    double e0 = 0.0, eLag = 0.0, eHalf = 0.0;
    const int i0 = nEng / 5;
    for (int i = i0; i < nEng; ++i) {
        const float a = monoAt(engPcm.data(), i);
        const float b = monoAt(engPcm.data(), i - period);
        const float c = monoAt(engPcm.data(), i - period / 2);
        e0 += a * a;
        eLag += a * b;
        eHalf += a * c;
    }
    const float corr = (float)(eLag / std::max(e0, 1.0e-8));
    const float half = (float)(eHalf / std::max(e0, 1.0e-8));
    check(peakAbs(engPcm.data(), nEng) > 0.02f, "a loaded engine has a waveform",
          peakAbs(engPcm.data(), nEng));
    check(corr > 0.12f, "3000 rpm is periodic at the firing rate", corr);
    check(corr > half, "the firing period beats the half-period",
          corr - half);

    // ------------------------------------------------------------- weather ---
    AudioMix wx;
    wx.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    wx.setWind(0.85f);
    wx.update(1.0f / 60.0f);
    AudioOut oW;
    oW.reset(); oW.setGain(1.0f);
    auto windPcm = renderSec(oW, wx, 0.15f);

    AudioMix rx;
    rx.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    rx.setRain(0.85f);
    rx.update(1.0f / 60.0f);
    AudioOut oR;
    oR.reset(); oR.setGain(1.0f);
    auto rainPcm = renderSec(oR, rx, 0.15f);

    float wL, wH, rL, rH;
    energySplit(windPcm.data(), 0, (int)windPcm.size() / 2, &wL, &wH);
    energySplit(rainPcm.data(), 0, (int)rainPcm.size() / 2, &rL, &rH);
    const float windBright = wH / std::max(wL + wH, 1.0e-8f);
    const float rainBright = rH / std::max(rL + rH, 1.0e-8f);
    check(peakAbs(windPcm.data(), (int)windPcm.size() / 2) > 0.01f,
          "wind is a loop", peakAbs(windPcm.data(), (int)windPcm.size() / 2));
    check(peakAbs(rainPcm.data(), (int)rainPcm.size() / 2) > 0.01f,
          "rain is a loop", peakAbs(rainPcm.data(), (int)rainPcm.size() / 2));
    check(rainBright > windBright, "rain is brighter than wind",
          rainBright / std::max(windBright, 1.0e-6f));

    // ------------------------------------------------------------- stereo ----
    AudioMix side;
    side.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
    MixStep right = ms;
    right.pos = Vec3(6.0f, 0.0f, 1.0f);
    right.surface = Surface::Concrete;
    side.foot(right);
    side.update(1.0f / 60.0f);
    AudioOut oS;
    oS.reset(); oS.setGain(1.0f);
    auto sidePcm = renderSec(oS, side, 0.10f);
    const float lRms = rmsCh(sidePcm.data(), (int)sidePcm.size() / 2, 0);
    const float rRms = rmsCh(sidePcm.data(), (int)sidePcm.size() / 2, 1);
    check(rRms > lRms * 1.15f, "a step on the right is louder in the right ear",
          rRms / std::max(lRms, 1.0e-6f));

    if (g_fail) {
        std::printf("\n%d failed\n", g_fail);
        return 1;
    }
    std::printf("\nall ok\n");
    return 0;
}
