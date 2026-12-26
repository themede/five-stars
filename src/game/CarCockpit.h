#pragma once
#include "../vehicle/Drivetrain.h"

namespace pm {
// Coordinates relative to the driver's hip. Share the geometry of the
// instrument faces with the moving needles and the live readout in CarPlay.
enum class Cluster { Pair, Pods, Five, Central, Hex, Wide, Tablet, Work, Rally };
enum class Vent { Round, Blade, Box, Hex, Turbine, Ribbon };
enum class Rim { Wood, Road, D, Race, Square, Truck };
struct CockpitStyle {
    Cluster layout;
    Vent vent;
    Rim rim;
    float speedRadius, tachRadius, display, height;
    Vec3 hide, light;
    bool digital() const {return layout==Cluster::Wide || layout==Cluster::Tablet;}
    bool retro() const {return rim==Rim::Wood || layout==Cluster::Five;}
    bool angular() const {return layout==Cluster::Hex || layout==Cluster::Rally;}
};
inline const CockpitStyle& cockpitStyle(CarKind kind) {
    using C=Cluster; using V=Vent; using R=Rim;
    const Vec3 black(.045f,.051f,.059f), ash(.133f,.141f,.153f), ivory(.65f,.53f,.36f),
        cocoa(.274f,.105f,.038f), tan(.50f,.231f,.086f), oxblood(.282f,.028f,.019f),
        gold(1.f,.49f,.043f), scarlet(1.f,.06f,.019f), ice(.27f,.67f,1.f),
        pearl(.87f,.90f,.94f), mint(.077f,.81f,.56f);
    // Speed and tach radii, display scale and instrument height (metres).
    static const CockpitStyle styles[] = {
        {C::Pods,   V::Round,  R::Wood, .092f,.060f,.44f,.405f,cocoa,gold}, // Hatchback
        {C::Hex,    V::Blade,  R::D,    .074f,.088f,.78f,.393f,ash,scarlet},
        {C::Central,V::Turbine,R::Race, .059f,.101f,.60f,.408f,black,gold}, // original GT
        {C::Pods,   V::Turbine,R::Road, .091f,.091f,.73f,.402f,oxblood,scarlet},
        {C::Rally,  V::Box,    R::Race, .066f,.093f,.69f,.415f,black,gold},
        {C::Work,   V::Box,    R::Truck,.087f,.067f,.82f,.401f,ash,ice},
        {C::Tablet, V::Ribbon, R::Road, .067f,.067f,1.06f,.397f,ivory,mint},
        {C::Pair,   V::Blade,  R::Road, .082f,.082f,.84f,.387f,cocoa,pearl},
        {C::Wide,   V::Blade,  R::D,    .071f,.071f,.92f,.402f,tan,ice},
        {C::Pods,   V::Box,    R::Truck,.081f,.073f,.52f,.397f,tan,gold},
        {C::Work,   V::Round,  R::Truck,.097f,.077f,.86f,.415f,black,gold},
        {C::Work,   V::Blade,  R::Truck,.079f,.079f,.94f,.432f,ash,mint},
        {C::Hex,    V::Hex,    R::D,    .060f,.093f,.63f,.414f,black,gold}, // Vortice
        {C::Wide,   V::Hex,    R::Square,.071f,.071f,.83f,.420f,oxblood,scarlet},
        {C::Five,   V::Box,    R::Wood, .077f,.077f,.41f,.416f,tan,pearl},
        {C::Pair,   V::Round,  R::D,    .084f,.087f,.6f,.406f,black,gold},
        {C::Hex,    V::Turbine,R::Race, .068f,.094f,.74f,.405f,ash,mint},
        {C::Pods,   V::Blade,  R::Wood, .082f,.082f,.42f,.418f,tan,gold}, // Riviera
        {C::Central,V::Round,  R::Square,.058f,.103f,.50f,.416f,oxblood,scarlet},
        {C::Rally,  V::Ribbon, R::Race, .059f,.097f,.57f,.425f,black,gold},
        {C::Central,V::Turbine,R::Road, .098f,.062f,.54f,.409f,ivory,ice},
        {C::Five,   V::Blade,  R::Road, .071f,.092f,.40f,.414f,oxblood,pearl}, // Luft75
        {C::Wide,   V::Turbine,R::D,    .068f,.068f,.91f,.412f,black,ice},
        {C::Pods,   V::Turbine,R::D,    .090f,.090f,.72f,.412f,ash,ice},
        {C::Five,   V::Round,  R::Wood, .085f,.077f,.38f,.407f,cocoa,gold},
        {C::Central,V::Round,  R::Road, .064f,.087f,.56f,.398f,black,scarlet},
        {C::Pair,   V::Blade,  R::Race, .074f,.092f,.64f,.410f,ash,gold},
        {C::Rally,  V::Box,    R::Road, .078f,.081f,.49f,.399f,oxblood,pearl},
        {C::Pods,   V::Round,  R::Road, .080f,.067f,.71f,.41f,ivory,pearl}, // Regent
        {C::Wide,   V::Ribbon, R::D,    .066f,.066f,.87f,.418f,cocoa,mint},
        {C::Tablet, V::Ribbon, R::Square,.067f,.067f,1.23f,.430f,ash,ice},
        {C::Pair,   V::Box,    R::Truck,.08f,.075f,.97f,.407f,black,ice}
    };
    static_assert(sizeof(styles)/sizeof(styles[0])==int(CarKind::Count));
    return styles[unsigned(kind)<unsigned(CarKind::Count)?int(kind):0];
}
} // namespace pm
