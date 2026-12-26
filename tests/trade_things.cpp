// The news stand, the hut, the boards and all that goes with them: no face inside out, no
// model empty, none too heavy. `trade_things out.bmp` draws them all on one pavement.
//   bash tools/city/quick.sh 'src/world/NyTradeThings.cpp' trade_things
#include "ny_view.h"
#include "../src/world/NyTradeThings.h"
#include "../src/world/NyHarbourKit.h"
using namespace pm;
using namespace pm::nymesh;
int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what, int n) { std::printf("  %s  %s (%d)\n", ok ? "ok  " : "FAIL", what, n); failed += !ok; };
    NyTradeThings t;
    std::vector<NyPart> parts; int empty = 0, heavy = 0, bad = 0, tris = 0;
    for (int i = 0; i < kTradeThings; ++i) {
        std::vector<NyPart> one{ t.models[(size_t)i].part };
        const NyFaults f = nyCheck(one, false);
        empty += f.tris == 0; heavy += f.tris > 6000; bad += f.all(); tris += (int)f.tris;
        if (f.all() || f.tris == 0) std::printf("    model %d: nan %d tint %d inside out %d wide %d, %zu triangles\n", i, f.nan, f.tint, f.twisted, f.wide, f.tris);
        parts.push_back(one[0]);
    }
    check(empty == 0, "every model has something in it", empty);
    check(bad == 0, "no face is inside out, no colour impossible", bad);
    check(heavy == 0 && tris < 40000, "none is heavy", tris);
    if (argc > 1) {
        NyPart all;
        box(all.of(NySkin::Pavement), Vec3(9, -.05f, 1), Vec3(14, .05f, 6), Vec3(.42f, .41f, .39f));
        float x = 0; int row = 0;
        auto put = [&](TradeThing a, const Vec3& p, float yaw = 0) { nykit::append(all, parts[(size_t)a], nykit::pose(p, yaw)); };
        put(TradeThing::NewsKiosk, Vec3(0, 0, 0)); put(TradeThing::KioskPapers, Vec3(0, 0, 0)); put(TradeThing::NewsLamp, Vec3(0, 0, 0)); put(TradeThing::SlipMachine, Vec3(0, 0, 0)); put(TradeThing::Heater, Vec3(0, 0, 0)); put(TradeThing::MagazineRack, Vec3(1.8f, 0, .9f));
        put(TradeThing::NewsKiosk, Vec3(4, 0, 0)); put(TradeThing::KioskShutter, Vec3(4, 0, 0));
        put(TradeThing::CabHut, Vec3(7.2f, 0, 0)); put(TradeThing::CabCard, Vec3(8.9f, 0, -.6f));
        put(TradeThing::BellPanel, Vec3(10.6f, 0, -.6f)); put(TradeThing::DoorCard, Vec3(10.6f, 0, -.6f)); put(TradeThing::BellPanel, Vec3(12.6f, 0, -.6f)); put(TradeThing::TapeCross, Vec3(12.6f, 0, -.6f));
        put(TradeThing::CartCanopy, Vec3(15.4f, 0, 0)); put(TradeThing::LampString, Vec3(15.4f, 0, 0));
        for (TradeThing k : { TradeThing::LetBoard, TradeThing::SaleBoard, TradeThing::ChalkMenu, TradeThing::CoffeeUrn, TradeThing::Griddle, TradeThing::RiceBurner, TradeThing::ChestnutDrum, TradeThing::IceChest, TradeThing::OpenNeon, TradeThing::FruitCrates, TradeThing::FlowerBuckets,
                              TradeThing::CrateStack, TradeThing::SackStack, TradeThing::KegStack, TradeThing::TyreStack, TradeThing::HandTruck, TradeThing::CashTin, TradeThing::RopeQueue }) { put(k, Vec3(x - 1.5f, 0, 2.6f)); x += 1.25f + (k == TradeThing::FruitCrates || k == TradeThing::OpenNeon ? .7f : 0); ++row; }
        std::vector<NyPart> pic{ all };
        if (argc > 3) nyPicture(pic, Vec3((float)atof(argv[2]), 1.8f, (float)atof(argv[3])), Vec3((float)atof(argv[2]), 1.1f, 0), 55.0f, argv[1]);
        else nyPicture(pic, Vec3(8, 4.5f, 13.5f), Vec3(8.6f, 1.0f, .8f), 62.0f, argv[1]);
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
