// Who stands by what. One line is one person: by which thing, how often, at which hours,
// where, what they do and what they hold. The place is in the thing's own axes: x along
// it, z the way it looks; a yaw of PI looks at it from before it.
//
// Two rules keep it honest. A share is a chance, taken once a day for each thing, so not
// every stall has the same three buyers. And whoever does not fit where the line puts them
// - a wall, a tree, a stoop - is not there at all.
#include "NySeasonsLifeStage.h"

namespace pm {
namespace seasonlife {
namespace {
using I = SeasonItem;
using P = SeasonPose;
using A = FolkAct;
using T = SeasonThing;
constexpr T  no = T::Count;
constexpr float H = HALF_PI, O = PI;                         // looking along +x; looking at the thing

const std::vector<Row> kRows = {
    // ---- winter holidays ----------------------------------------------------------------------------
    // thing            share  from  to     x      z     yaw    pose         act               holds             wears         bits
    { I::MarketHut,     1.0f, 11.0f, 22.0f, .30f, -.35f, .0f,   P::None,     A::Counter,       no,               T::RedCap,    Shelf },
    { I::MarketHut,     .80f, 12.0f, 21.5f, -.50f, 1.75f, O,    P::Hold,     A::Stand,         T::Mug,           T::BobbleHat, 0 },
    { I::MarketHut,     .55f, 13.0f, 21.0f, .55f, 1.95f, O,     P::HoldLow,  A::Stand,         T::GiftBag,       no,           0 },
    { I::MarketHut,     .30f, 13.0f, 20.0f, 1.10f, 2.30f, -2.4f, P::None,    A::Talk,          no,               no,           0 },
    { I::MarketHut,     .30f, 13.0f, 20.0f, .30f, 2.75f, .74f,  P::None,     A::Talk,          no,               T::Earmuffs,  0 },
    { I::MarketHut,     .25f, 14.0f, 19.5f, -1.05f, 1.70f, O,   P::Point,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::SkateHut,      1.0f, 9.5f,  23.0f, .55f, -.10f, .0f,   P::None,     A::Counter,       no,               T::BobbleHat, Shelf },
    { I::SkateHut,      .80f, 10.0f, 22.5f, -1.65f, 2.30f, .0f, P::Lace,     A::Sit,           no,               no,           Shelf },
    { I::SkateHut,      .70f, 10.5f, 22.0f, -.80f, 2.30f, .0f,  P::Lace,     A::Sit,           no,               T::BobbleHat, Shelf | Kid },
    { I::SkateHut,      .60f, 11.0f, 22.0f, .90f, 1.95f, O,     P::HoldLow,  A::Stand,         T::GiftBag,       no,           0 },
    { I::FirLot,        1.0f, 9.0f,  21.0f, .60f, 1.35f, .3f,   P::None,     A::OnHips,        no,               T::BobbleHat, 0 },
    { I::FirLot,        .75f, 10.0f, 20.5f, -.80f, 1.45f, O,    P::Point,    A::Stand,         no,               no,           0 },
    { I::FirLot,        .75f, 10.0f, 20.5f, -1.55f, 1.55f, 2.7f, P::None,    A::ArmsFolded,    no,               T::Earmuffs,  0 },
    { I::FirLot,        .50f, 11.0f, 19.5f, -2.35f, 1.50f, 1.0f, P::Shoulder, A::Stand,        T::FirNetted,     no,           0 },
    { I::WindowScene,   .42f, 10.0f, 21.0f, -.35f, 1.55f, O,    P::None,     A::Gaze,          no,               T::BobbleHat, 0 },
    { I::WindowScene,   .42f, 10.0f, 20.0f, .30f, 1.20f, O,     P::Point,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::WindowScene,   .20f, 11.0f, 21.0f, .95f, 1.75f, 3.5f,  P::HoldLow,  A::Stand,         T::GiftBag,       T::Earmuffs,  0 },
    { I::ShopSwag,      .10f, 11.0f, 20.0f, .30f, 2.20f, 1.2f,  P::HoldLow,  A::Stand,         T::GiftBag,       no,           0 },
    { I::GiftHeap,      .80f, 11.0f, 20.0f, 1.10f, 1.50f, 3.6f, P::None,     A::Photo,         no,               no,           0 },
    { I::GiftHeap,      .80f, 11.0f, 20.0f, -.20f, 1.25f, .4f,  P::Splash,   A::Stand,         no,               T::Antlers,   Kid },
    { I::Menorah,       .90f, 17.0f, 21.0f, -.90f, 1.35f, 2.7f, P::Hold,     A::Stand,         T::Candle,        no,           0 },
    { I::Menorah,       .90f, 17.0f, 21.0f, .20f, 1.55f, O,     P::None,     A::Gaze,          no,               no,           0 },
    { I::Menorah,       .70f, 17.0f, 20.5f, .85f, 1.30f, 3.5f,  P::Point,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::Kinara,        .90f, 17.0f, 21.5f, -.70f, 1.20f, 2.7f, P::Hold,     A::Stand,         T::Candle,        no,           0 },
    { I::Kinara,        .90f, 17.0f, 21.5f, .10f, 1.45f, O,     P::HoldLow,  A::Stand,         T::Corn,          no,           0 },
    { I::Kinara,        .70f, 17.0f, 21.0f, .85f, 1.15f, 3.6f,  P::None,     A::Clap,          no,               no,           Kid },
    { I::YardFigure,    .10f, 16.0f, 20.0f, .80f, 1.60f, 3.5f,  P::None,     A::Photo,         no,               no,           0 },
    { I::TrunkLights,   .06f, 16.0f, 22.0f, 1.20f, .90f, -2.2f, P::None,     A::Photo,         no,               no,           0 },
    { I::PostGarland,   .02f, 8.0f,  16.0f, .75f, .10f, -1.5f,  P::Ring,     A::Stand,         T::Bell,          T::RedCap,    0 },
    // ---- snow ------------------------------------------------------------------------------------------
    { I::KerbRidge,     .035f, 6.5f, 11.5f, .30f, 1.75f, O,     P::Shovel,   A::Stand,         no,               T::BobbleHat, 0 },
    { I::KerbRidge,     .012f, 13.0f, 17.5f, -1.2f, 1.60f, H,   P::Shovel,   A::Stand,         no,               no,           0 },
    { I::KerbRidge,     .012f, 14.0f, 18.0f, 1.0f, 1.50f, O,    P::Scoop,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::StepSnow,      .06f, 6.5f,  11.0f, .20f, 2.95f, O,     P::Sweep,    A::Stand,         no,               T::BobbleHat, 0 },
    { I::CarSnow,       .10f, 6.5f,  11.0f, 1.55f, .30f, -H,    P::BrushCar, A::Stand,         no,               T::BobbleHat, 0 },
    { I::CarSnow,       .10f, 6.5f,  11.0f, -1.55f, -.30f, H,   P::BrushCar, A::Stand,         no,               T::Earmuffs,  0 },
    { I::Snowman,       .75f, 9.5f,  17.5f, -.30f, .85f, 2.8f,  P::Pat,      A::Stand,         no,               T::BobbleHat, Kid },
    { I::Snowman,       .60f, 9.5f,  17.5f, .95f, .20f, -1.7f,  P::Pat,      A::Stand,         no,               T::Earmuffs,  Kid },
    { I::Snowman,       .55f, 10.0f, 17.0f, .50f, 2.90f, 3.3f,  P::None,     A::Photo,         no,               no,           0 },
    { I::Snowman,       .45f, 10.0f, 17.0f, 2.3f, 2.30f, .0f,   P::None,     A::Stand,         no,               T::BobbleHat, Kid | Runs },
    { I::SnowFort,      .85f, 9.5f,  17.5f, -.55f, -.35f, .0f,  P::Throw,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::SnowFort,      .70f, 9.5f,  17.5f, .60f, -.50f, .1f,   P::Scoop,    A::Stand,         no,               T::Earmuffs,  Kid },
    { I::SnowFort,      .80f, 9.5f,  17.5f, -1.0f, 6.20f, O,    P::Throw,    A::Stand,         no,               T::BobbleHat, Kid },
    { I::SnowFort,      .60f, 9.5f,  17.5f, .90f, 6.60f, 3.0f,  P::Throw,    A::Stand,         no,               no,           0 },
    { I::WallDrift,     .010f, 9.0f, 17.0f, .60f, 1.70f, 2.6f,  P::PushCart, A::Stand,         T::SaltCart,      T::BobbleHat, 0 },
    // ---- the lunar new year ------------------------------------------------------------------------------
    { I::SweetStall,    1.0f, 9.5f,  22.5f, .10f, -.75f, .0f,   P::None,     A::Counter,       no,               no,           Shelf },
    { I::SweetStall,    .80f, 10.0f, 22.0f, -.50f, 1.10f, O,    P::None,     A::Gaze,          no,               no,           0 },
    { I::SweetStall,    .60f, 11.0f, 22.0f, .55f, 1.20f, 3.4f,  P::Hold,     A::Stand,         T::RedEnvelope,   no,           0 },
    { I::SweetStall,    .45f, 11.0f, 21.0f, 1.25f, 1.45f, 2.2f, P::HoldUp,   A::Stand,         T::HandLantern,   no,           Kid },
    { I::DrumStand,     1.0f, 13.0f, 21.5f, .0f, -.78f, .0f,    P::Drum,     A::Stand,         no,               no,           Shelf },
    { I::DrumStand,     .90f, 13.0f, 21.5f, 1.05f, .25f, -.3f,  P::Cymbals,  A::Stand,         no,               no,           0 },
    { I::DrumStand,     .70f, 13.0f, 21.5f, -1.05f, .30f, .3f,  P::Cymbals,  A::Stand,         no,               no,           0 },
    { I::OrangeTubs,    .30f, 9.0f,  20.0f, .20f, 1.35f, .5f,   P::None,     A::Bow,           no,               no,           0 },
    { I::OrangeTubs,    .25f, 9.0f,  20.0f, 1.00f, 1.90f, 3.7f, P::Hold,     A::Stand,         T::PaperFan,      no,           0 },
    { I::KnotBanner,    .10f, 9.0f,  17.0f, .20f, 1.60f, O,     P::None,     A::Photo,         no,               no,           0 },
    { I::PaperDrift,    .16f, 7.0f,  12.0f, .10f, .60f, O,      P::Sweep,    A::Stand,         no,               no,           0 },
    { I::PaperDrift,    .08f, 14.0f, 21.0f, -.40f, .50f, .6f,   P::HoldUp,   A::Stand,         T::HandLantern,   no,           Kid },
    { I::LanternPair,   .06f, 17.0f, 22.0f, .30f, 2.60f, 2.7f,  P::None,     A::Talk,          no,               no,           0 },
    { I::LanternPair,   .06f, 17.0f, 22.0f, .90f, 1.95f, -.44f, P::None,     A::Talk,          no,               no,           0 },
    // ---- blossom --------------------------------------------------------------------------------------------
    { I::CrownBlossom,  .12f, 9.0f,  19.0f, 1.60f, 1.10f, -2.2f, P::None,    A::Photo,         no,               no,           0 },
    { I::CrownBlossom,  .06f, 9.0f,  18.5f, -1.4f, .90f, 2.1f,  P::None,     A::Gaze,          no,               T::StrawHat,  0 },
    { I::CrownBlossom,  .04f, 10.0f, 18.0f, 1.10f, -1.3f, -.8f, P::Hold,     A::Stand,         T::Bouquet,       no,           0 },
    { I::PitTulips,     .06f, 8.0f,  17.0f, 1.10f, .10f, -H,    P::HoldLow,  A::Stand,         T::WaterCan,      T::StrawHat,  0 },
    { I::PitTulips,     .05f, 8.0f,  17.0f, .20f, 1.15f, O,     P::None,     A::Kneel,         no,               T::StrawHat,  0 },
    { I::TulipTub,      .10f, 8.0f,  18.0f, .10f, .95f, O,      P::HoldLow,  A::Stand,         T::WaterCan,      no,           0 },
    { I::RowDaffodils,  .16f, 9.0f,  17.5f, .40f, 1.45f, O,     P::None,     A::Kneel,         no,               T::StrawHat,  0 },
    { I::RowDaffodils,  .12f, 9.0f,  17.5f, -.90f, 1.75f, 2.7f, P::Point,    A::Stand,         no,               no,           Kid },
    { I::CleaningCart,  1.0f, 6.0f,  14.0f, 1.15f, .95f, .4f,   P::Sweep,    A::Stand,         no,               T::TeamCap,   0 },
    { I::CleaningCart,  .50f, 7.0f,  14.0f, -1.25f, .90f, 2.4f, P::HoldLow,  A::Stand,         T::WaterCan,      no,           0 },
    { I::NestBox,       .06f, 8.0f,  18.0f, .30f, 2.10f, O,     P::None,     A::Gaze,          no,               no,           0 },
    // ---- the hot months -------------------------------------------------------------------------------------
    // The jet goes out over the gutter; they stay this side of the kerb.
    { I::HydrantOpen_,  .95f, 11.0f, 20.0f, .95f, -.35f, .6f,   P::Splash,   A::Stand,         no,               no,           Kid },
    { I::HydrantOpen_,  .90f, 11.0f, 20.0f, -.95f, -.30f, -.5f, P::Splash,   A::Stand,         no,               no,           Kid },
    { I::HydrantOpen_,  .80f, 11.0f, 19.5f, 1.75f, -.55f, -.3f, P::Leap,     A::Stand,         no,               no,           Kid },
    { I::HydrantOpen_,  .70f, 12.0f, 19.0f, -1.85f, -.60f, 1.2f, P::Squirt,  A::Stand,         T::WaterGun,      no,           Kid },
    { I::HydrantOpen_,  .70f, 11.0f, 20.0f, -.20f, -1.45f, .1f, P::Hold,     A::Stand,         T::Lemonade,      T::StrawHat,  0 },
    { I::HydrantOpen_,  .50f, 11.0f, 20.0f, .85f, -1.55f, -.2f, P::None,     A::ArmsFolded,    no,               no,           0 },
    { I::CafeParasol,   .75f, 9.0f,  23.0f, -.80f, .0f, H,      P::None,     A::SitDrink,      no,               no,           Shelf },
    { I::CafeParasol,   .55f, 10.0f, 22.5f, .80f, .0f, -H,      P::None,     A::SitTalk,       no,               no,           Shelf },
    { I::IceVan,        1.0f, 11.0f, 21.0f, -.55f, .35f, .0f,   P::None,     A::Counter,       no,               no,           Shelf },
    { I::IceVan,        .90f, 11.5f, 20.5f, -.55f, 1.85f, O,    P::None,     A::Stand,         no,               no,           Kid },
    { I::IceVan,        .80f, 11.5f, 20.5f, -.10f, 2.45f, O,    P::None,     A::Wait,          no,               T::StrawHat,  0 },
    { I::IceVan,        .60f, 12.0f, 20.0f, .35f, 3.00f, 3.3f,  P::None,     A::Pockets,       no,               no,           0 },
    { I::IceVan,        .80f, 11.5f, 20.5f, -1.75f, 2.10f, .5f, P::Hold,     A::Stand,         T::IceCream,      no,           Kid },
    { I::IceVan,        .60f, 11.5f, 20.5f, -2.35f, 1.80f, 1.0f, P::Hold,    A::Stand,         T::IceCream,      no,           0 },
    { I::LemonTable,    1.0f, 11.0f, 18.5f, -.25f, -.62f, .0f,  P::None,     A::Stand,         no,               T::StrawHat,  Kid | Shelf },
    { I::LemonTable,    .60f, 11.0f, 18.5f, .35f, -.62f, .0f,   P::HoldUp,   A::Stand,         T::Lemonade,      no,           Kid | Shelf },
    { I::LemonTable,    .55f, 11.5f, 18.0f, .10f, 1.05f, O,     P::Hold,     A::Stand,         T::Lemonade,      no,           0 },
    { I::PaddlePool,    .90f, 11.0f, 18.5f, .05f, .10f, .5f,    P::SitGround, A::Stand,        no,               T::StrawHat,  Kid | Shelf },
    { I::PaddlePool,    .70f, 11.0f, 18.5f, -.30f, -.25f, 2.8f, P::Splash,   A::Stand,         no,               no,           Kid | Shelf },
    { I::PaddlePool,    .70f, 11.0f, 18.5f, 1.75f, .50f, -1.7f, P::Hold,     A::Stand,         T::Lemonade,      T::StrawHat,  0 },
    { I::DeckChairs,    .75f, 10.0f, 19.5f, -.92f, .05f, .0f,   P::None,     A::SitDoze,       no,               T::StrawHat,  Shelf },
    { I::DeckChairs,    .50f, 10.0f, 19.5f, .03f, .05f, .0f,    P::None,     A::SitBook,       no,               no,           Shelf },
    { I::RoofLounge,    .50f, 15.0f, 23.0f, 1.70f, 1.75f, -2.4f, P::Toast,   A::Stand,         T::Cup,           no,           0 },
    { I::RoofLounge,    .50f, 15.0f, 23.0f, .70f, 1.85f, 1.9f,  P::Hold,     A::Stand,         T::Lemonade,      T::StrawHat,  0 },
    { I::RoofGrill,     .60f, 16.0f, 22.5f, 1.00f, 1.95f, O,    P::Hold,     A::Stand,         T::Tongs,         no,           0 },
    { I::RoofGrill,     .50f, 16.0f, 22.5f, -.40f, 2.10f, 1.2f, P::Toast,    A::Stand,         T::Cup,           no,           0 },
    // ---- Founding Day ---------------------------------------------------------------------------------------
    // The chairs, as the table has them.
    { I::LongTable,     .55f, 12.0f, 22.0f, -.828f, .68f, O, P::None, A::SitDrink, no, no, ByWidth | Shelf },
    { I::LongTable,     .75f, 12.0f, 22.0f, -.505f, .68f, O, P::None, A::SitTalk, no, T::StrawHat, ByWidth | Shelf },
    { I::LongTable,     .60f, 12.0f, 22.0f, -.162f, .68f, O, P::None, A::SitEat, no, no, ByWidth | Shelf },
    { I::LongTable,     .85f, 12.0f, 22.0f, .162f, .68f, O, P::None, A::SitDrink, no, T::PaperCrown, ByWidth | Shelf },
    { I::LongTable,     .70f, 12.0f, 22.0f, .505f, .68f, O, P::None, A::SitTalk, no, no, ByWidth | Shelf | Kid },
    { I::LongTable,     .80f, 12.0f, 22.0f, .828f, .68f, O, P::None, A::SitEat, no, T::StrawHat, ByWidth | Shelf },
    { I::LongTable,     .55f, 12.0f, 22.0f, -.828f, -.68f, .0f, P::None, A::SitEat, no, no, ByWidth | Shelf },
    { I::LongTable,     .75f, 12.0f, 22.0f, -.505f, -.68f, .0f, P::None, A::SitDrink, no, T::PaperCrown, ByWidth | Shelf },
    { I::LongTable,     .60f, 12.0f, 22.0f, -.162f, -.68f, .0f, P::None, A::SitTalk, no, no, ByWidth | Shelf },
    { I::LongTable,     .85f, 12.0f, 22.0f, .162f, -.68f, .0f, P::None, A::SitEat, no, T::StrawHat, ByWidth | Shelf | Kid },
    { I::LongTable,     .70f, 12.0f, 22.0f, .505f, -.68f, .0f, P::None, A::SitDrink, no, no, ByWidth | Shelf },
    { I::LongTable,     .80f, 12.0f, 22.0f, .828f, -.68f, .0f, P::None, A::SitTalk, no, T::PaperCrown, ByWidth | Shelf },
    { I::LongTable,     .50f, 13.0f, 21.0f, 1.22f, .10f, -H,    P::HoldBoth, A::Stand,         T::RoastTray,     no,           ByWidth },
    { I::GrillDrum,     1.0f, 12.0f, 21.5f, .0f, .80f, O,       P::Hold,     A::Stand,         T::Tongs,         no,           0 },
    { I::GrillDrum,     .60f, 12.0f, 21.5f, -.90f, 1.10f, 1.9f, P::Hold,     A::Stand,         T::PlateFull,     T::PaperCrown, 0 },
    { I::StoopFlags,    .06f, 12.0f, 22.0f, 1.90f, 2.60f, -.9f, P::WaveUp,   A::Stand,         T::SmallFlag,     no,           Kid },
    { I::BuntingAcross, .20f, 20.5f, 23.5f, .72f, .70f, .0f,    P::WaveUp,   A::Stand,         T::Sparkler,      no,           Kid | ByWidth },
    // ---- six colours -------------------------------------------------------------------------------------------
    { I::BalloonArch,   .80f, 10.0f, 21.0f, -.35f, .75f, .1f,   P::WaveUp,   A::Stand,         T::ColourFlag,    no,           0 },
    { I::BalloonArch,   .80f, 10.0f, 21.0f, .45f, .80f, -.1f,   P::Hold,     A::Stand,         T::Balloon,       T::StarGlasses, 0 },
    { I::BalloonArch,   .60f, 10.0f, 21.0f, .10f, 3.10f, O,     P::None,     A::Photo,         no,               no,           0 },
    { I::ColourPost,    .05f, 10.0f, 21.0f, .80f, .50f, .4f,    P::WaveUp,   A::Stand,         T::ColourFlag,    no,           0 },
    { I::ColourSwag,    .10f, 11.0f, 22.0f, .40f, 1.80f, .8f,   P::HoldLow,  A::Stand,         T::BalloonBunch,  no,           0 },
    // ---- the leaves ------------------------------------------------------------------------------------------------
    { I::LeafDrift,     .020f, 8.0f, 17.0f, .40f, 1.90f, O,     P::Rake,     A::Stand,         no,               no,           0 },
    { I::LeafHeap,      .70f, 9.0f,  17.5f, 1.55f, .30f, -H,    P::Rake,     A::Stand,         no,               T::TeamCap,   0 },
    { I::LeafHeap,      .70f, 9.0f,  17.5f, .05f, .05f, .7f,    P::Leap,     A::Stand,         T::LeafArmful,    T::BobbleHat, Kid },
    { I::LeafHeap,      .50f, 9.0f,  17.5f, -.90f, 1.30f, 2.5f, P::HoldBoth, A::Stand,         T::LeafArmful,    no,           Kid },
    { I::LeafHeap,      .35f, 9.0f,  17.0f, 2.4f, 2.0f, .0f,    P::None,     A::Stand,         no,               no,           Kid | Runs },
    { I::HayBales,      .50f, 9.0f,  18.0f, .10f, 1.40f, .2f,   P::Hold,     A::Stand,         T::Mug,           no,           0 },
    { I::HayBales,      .40f, 9.0f,  18.0f, -.60f, 2.80f, 2.8f, P::None,     A::Photo,         no,               no,           0 },
    { I::CornSheaf,     .10f, 9.0f,  18.0f, .70f, .75f, -2.3f,  P::Hold,     A::Stand,         T::Corn,          no,           0 },
    // ---- pumpkin nights ----------------------------------------------------------------------------------------------
    { I::PumpkinPile,   .90f, 9.0f,  20.0f, .90f, -.90f, .0f,   P::None,     A::OnHips,        no,               no,           ByWidth },
    { I::PumpkinPile,   .80f, 9.0f,  20.0f, -.30f, 1.75f, O,    P::HoldBoth, A::Stand,         T::PumpkinHeld,   no,           0 },
    { I::PumpkinPile,   .60f, 9.0f,  19.0f, .50f, 1.80f, O,     P::Point,    A::Stand,         no,               T::CatEars,   Kid },
    { I::PumpkinPile,   .40f, 9.0f,  19.0f, 1.20f, 1.95f, -2.6f, P::HoldBoth, A::Stand,        T::PumpkinHeld,   no,           Kid },
    { I::Cauldron,      .90f, 15.0f, 22.5f, .85f, -.30f, -1.4f, P::Hold,     A::Stand,         T::Ladle,         T::WitchHat,  0 },
    { I::Cauldron,      .60f, 16.0f, 22.0f, .10f, 1.50f, O,     P::HoldLow,  A::Stand,         T::PumpkinPail,   T::SkullFace, Kid },
    { I::StrawMan,      .25f, 9.0f,  19.0f, .60f, 1.70f, 3.4f,  P::None,     A::Photo,         no,               no,           0 },
    { I::StoopPumpkins, .035f, 9.0f, 18.0f, 1.10f, 2.70f, -2.6f, P::None,    A::Kneel,         no,               no,           0 },
    { I::YardStones,    .10f, 15.0f, 21.0f, .70f, 1.30f, 3.4f,  P::Splash,   A::Stand,         no,               T::PumpkinHead, Kid },
    { I::Bones,         .15f, 12.0f, 21.0f, .90f, 1.20f, -2.5f, P::None,     A::Photo,         no,               no,           0 },
    // ---- the week of the turkey ----------------------------------------------------------------------------------------
    { I::PieTable,      1.0f, 10.5f, 19.0f, -.45f, -.72f, .0f,  P::Hold,     A::Stand,         T::Ladle,         T::TurkeyHat, ByWidth | Shelf },
    { I::PieTable,      1.0f, 10.5f, 19.0f, .35f, -.72f, .0f,   P::Hold,     A::Stand,         T::Tongs,         no,           ByWidth | Shelf },
    { I::PieTable,      .95f, 11.0f, 18.5f, -.50f, .90f, O,     P::Hold,     A::Stand,         T::PlateFull,     no,           ByWidth },
    { I::PieTable,      .90f, 11.0f, 18.5f, .10f, .95f, O,      P::Hold,     A::Stand,         T::PlateFull,     no,           ByWidth },
    { I::PieTable,      .80f, 11.0f, 18.0f, 1.25f, .95f, -1.9f, P::None,     A::Wait,          no,               no,           ByWidth },
    { I::PieTable,      .70f, 11.0f, 18.0f, 1.60f, .90f, -1.6f, P::None,     A::ArmsFolded,    no,               no,           ByWidth },
    { I::PieTable,      .60f, 11.0f, 18.0f, 1.95f, 1.00f, -1.6f, P::None,    A::Pockets,       no,               T::BobbleHat, ByWidth },
    { I::HarvestBoard,  .30f, 10.0f, 18.0f, -1.70f, .60f, 1.1f, P::HoldBoth, A::Stand,         T::RoastTray,     T::TurkeyHat, 0 },
    { I::HarvestBoard,  .30f, 10.0f, 18.0f, .10f, 2.40f, O,     P::None,     A::Photo,         no,               no,           0 },
    // ---- the election ------------------------------------------------------------------------------------------------------
    { I::VoteTable,     1.0f, 9.0f,  19.5f, .05f, -.70f, .0f,   P::None,     A::Stand,         no,               no,           Shelf },
    { I::VoteTable,     .90f, 9.0f,  19.5f, -1.45f, .60f, .5f,  P::Hold,     A::Stand,         T::Leaflet,       no,           0 },
    { I::VoteTable,     .60f, 9.5f,  19.0f, .30f, 1.10f, O,     P::Hold,     A::Stand,         T::Leaflet,       no,           0 },
    { I::VoteTable,     .45f, 10.0f, 19.0f, -.80f, 1.45f, 2.5f, P::None,     A::Talk,          no,               no,           0 },
    { I::VoteSign,      .90f, 7.0f,  20.0f, .90f, .40f, -1.6f,  P::None,     A::Wait,          no,               no,           0 },
    { I::VoteSign,      .90f, 7.0f,  20.0f, 1.75f, .45f, -1.6f, P::None,     A::Paper,         no,               no,           0 },
    { I::VoteSign,      .80f, 7.0f,  20.0f, 2.60f, .35f, -1.6f, P::None,     A::Phone,         no,               no,           0 },
    { I::VoteSign,      .60f, 7.0f,  20.0f, 3.45f, .45f, -1.6f, P::None,     A::ArmsFolded,    no,               no,           0 },
    { I::PosterRow,     .05f, 8.0f,  18.0f, .30f, .85f, O,      P::Paint,    A::Stand,         T::PaintBrush,    no,           0 },
    { I::YardSigns,     .05f, 9.0f,  18.0f, .40f, .90f, 2.9f,   P::Hold,     A::Stand,         T::Leaflet,       no,           0 },
    // ---- the pennant ---------------------------------------------------------------------------------------------------------
    { I::ScarfStall,    1.0f, 10.0f, 23.0f, .10f, -.72f, .0f,   P::Hold,     A::Stand,         T::ScarfHeld,     T::TeamCap,   Shelf },
    { I::ScarfStall,    .80f, 10.5f, 22.5f, -.40f, .95f, O,     P::None,     A::Gaze,          no,               T::TeamCap,   0 },
    { I::ScarfStall,    .60f, 10.5f, 22.5f, .60f, 1.05f, 3.4f,  P::Hold,     A::Stand,         T::FoamHand,      no,           Kid },
    { I::GiantCap,      1.0f, 10.0f, 23.0f, -1.90f, 1.20f, .5f, P::WaveUp,   A::Stand,         T::FoamHand,      T::TeamCap,   0 },
    { I::GiantCap,      1.0f, 10.0f, 23.0f, -.70f, 4.30f, O,    P::None,     A::Photo,         no,               no,           0 },
    { I::GiantCap,      .80f, 10.0f, 23.0f, 2.50f, 1.30f, -.6f, P::Splash,   A::Stand,         no,               T::TeamCap,   Kid },
    { I::TeamSheet,     .06f, 12.0f, 23.0f, .30f, 2.40f, .5f,   P::WaveUp,   A::Stand,         T::FoamHand,      T::TeamCap,   0 },
    { I::TeamPost,      .04f, 12.0f, 23.0f, .80f, .50f, .5f,    P::Blow,     A::Stand,         T::Horn,          T::TeamCap,   0 },
    { I::KerbPaint,     .10f, 9.0f,  17.0f, .50f, 2.10f, O,     P::None,     A::Kneel,         no,               T::TeamCap,   Kid },
    // ---- the last night --------------------------------------------------------------------------------------------------------
    { I::PartyStall,    1.0f, 17.0f, 24.0f, .10f, -.75f, .0f,   P::Hold,     A::Stand,         T::Horn,          T::PartyHat,  Shelf },
    { I::PartyStall,    .90f, 18.0f, 24.0f, -.35f, 1.00f, O,    P::None,     A::Gaze,          no,               T::StarGlasses, 0 },
    { I::PartyStall,    .70f, 18.0f, 24.0f, .55f, 1.10f, 3.4f,  P::Blow,     A::Stand,         T::Horn,          T::PartyHat,  0 },
};
}

const std::vector<Row>& rows() { return kRows; }
const std::vector<int>& rowsOf(SeasonItem i) {
    static const std::vector<std::vector<int>> by = [] {
        std::vector<std::vector<int>> v((size_t)kSeasonItems);
        for (size_t r = 0; r < kRows.size(); ++r) v[(size_t)kRows[r].at].push_back((int)r);
        return v;
    }();
    return by[(size_t)i];
}

} // namespace seasonlife
} // namespace pm
