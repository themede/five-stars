// =============================================================================
//  person - a small Vulkan engine with a fully procedural third person
//  character. No animation assets: the skeleton, the body mesh and every pose
//  are generated in code.
//
//  The weapon and weather engines plug in here: weather drives the sky, the fog,
//  the shadow strength, the ground grip and the wind that bends long shots; the
//  weapon rides on the animated right hand and traces against the same boxes the
//  renderer draws.
//
//  The crowd runs the same Character + Locomotion as the player - only the
//  source of the movement direction differs. Bodies push each other and the
//  world apart before anything is animated.
//
//  The car is a fourth engine again: src/vehicle is the physics and
//  src/game/CarPlay is everything that makes it part of this world - it drinks
//  the same grip and wind the character does, shoves the same crowd, and is a
//  box in the same trace world the rounds are fired into.
//
//  The water is the fifth: src/world/Water owns the waves, the sea bed and
//  buoyancy, src/game/Swimmer puts a body in it and src/anim/Swim is what that
//  body looks like. It joins the rest at three seams - the wind builds the sea,
//  the sea bed IS the ground mesh, and the same Character keeps steering
//  whether it is running, wading or swimming.
//
//  The damage engine is the sixth: src/damage owns the deformation of a body,
//  the panels that come off it, the glass that bursts, the tyres that go down
//  and the barriers that do not survive being hit. Loose crates live in the
//  same pool (src/game/Objects): they start as solids, take an impulse from
//  a body or a bumper, and leave those lists in the same instant. It joins
//  the rest where the energy already was - the chassis reports what the
//  bodywork ran into, the weapon system already says how many joules a
//  round had left, and a barrier that gives way is unhooked from the crowd,
//  the car and the trace world in the same instant, from inside the physics
//  step.
//
//  The traffic is the seventh: src/world/Roads is the road graph - lanes, the
//  curves through a junction and the light cycle - and src/game/Traffic is the
//  drivers on it. It joins the rest where the car already did: it is handed
//  circles with ids for everything it has to brake for (the player's car, the
//  player, the crowd) and hands back what it ran into in joules, so a traffic
//  car shunting the player goes through the same door a round does.
//
//  Controls
//    WASD ............ move (camera relative)
//    Hold C .......... crouch and walk low on foot (Ctrl remains walk)
//    Shift ........... sprint (the legs empty; a winded body jogs)
//    Mouse ........... look        Wheel .. zoom
//    RMB ............. aim (body turns to the camera, strafing unlocks)
//    LMB ............. fire
//    R / B ........... reload / cycle fire mode
//    1..6 ............ pistol, SMG, rifle, shotgun, sniper, grenade launcher
//    K / L ........... next weather preset / back to the auto cycle
//    F ............... get in / out of the car (stand next to it)
//    E ............... talk / continue (Q = second reply). On the hospital
//                      pad, E pays for a patch-up.
//    V ............... swap the parked car for the next kind
//    G ............... repair the car, stand the barriers back up, put the crates back
//    I ............... car radio seek (Shift+I previous; Off is a station)
//    WASD (driving) .. throttle / brake, and reverse once stopped; A D steer
//    Space (on foot) . vault over a lip in front, otherwise jump. At a wall up to
//                      1.35 of his height: catch the edge and hang; Space or the
//                      way to the wall climbs up, along it goes hand after hand,
//                      C or back lets go. C at the edge of a top: down into a hang
//    X (on foot) ..... dive over the shoulder and up again, the way he is going
//    Space (driving) . handbrake
//    Ctrl (swimming) . dive     Space (swimming) ... kick for the surface
//    F1 .............. skeleton overlay (gold bones, cyan sockets, magenta locators)
//    F2 .............. wireframe
//    F3 .............. IK, footsteps, spread cone, weather volume, nav path to the car
//    P ............... walk to the parked car (A* around the crates; WASD cancels)
//    F4 .............. ambient occlusion and contact shadows on / off
//    F5 .............. reload shaders
//    F6 .............. bloom on / off
//    F7 .............. auto exposure on / off (off hands over at the same stop)
//    F8 .............. cycle tone mapper: ACES, Hable, Reinhard, none
//    [ / ] ........... exposure down / up, a quarter stop at a time
//    , / . ........... time of day back / forward half an hour
//    N ............... run or stop the clock
//    V ............... the map: drag, right button turns, wheel, click for a marker (Shift+V: minimap on / off)
//    U ............... write person.sav (load with -load); -save <seconds> does it by itself
//    F10 ............. screen space reflections on / off
//    F9 .............. reset the character
//    F12 ............. save the frame to shot<n>.bmp
//    T ............... autopilot demo (walks a varying arc through every gait)
//    J ............... hail a cab / get in / pay the meter (O cycles dest)
//    H ............... skip-journey (warp to the dest, surcharge)
//    I ............... dial the selected contact (phone open)
//    Z ............... phone (answer / hang up / open). Shift+Z declines a ring
//                      or cycles contacts while the phone is open
//    8 ............... safehouse garage west of the yard (store in a car / take on foot)
//    Stars come from shots, punches and hitting people. Hide indoors or
//    leave the search (and the cops' sight) to cool them. A catch is BUSTED.
//    C / X ........... next / previous radio station (the dash keeps playing)
//    Street events .... a mugging / crash / race / brawl nearby; walk in and
//                      punch to collect. -street pins a mugging at spawn.
//    Hideout ......... walk under the low roof west of the yard (door toward spawn)
//    ` ............... dev panel: weather, clock, renderer, debug overlays.
//                      It takes the mouse while it is up; Esc closes it first.
//    Tab ............. preview residents, arrows switch, Enter accepts, Esc cancels
//    Esc ............. pause menu: go on, controls, settings, save, quit
//                      The keys above are the usual ones: the menu moves them,
//                      and controls.txt in the working folder remembers.
//
//  Command line: -demo -skel -ik -wire -car -sea -wreck -spray
//                -newyork (default) -times (Times Square) -village or -town (Washington Square)
//                -menu (the start screen; also shown when there are no options at all)
//                -autodrive (the player's car drives itself to the marker)
//                -at x,z[,yaw] or x,y,z,yaw (start there) -map (big map open) -marker x,z
//                -notraffic -front -load (person.sav) -vault -wasted -taxi
//                -radio -street
//                -newcar [name] (the player's car from the crash engine;
//                 a name is a file in assets/vehicles, docs/vehicle/SKELETON.md)
//                -tune <e>,<g>,<b>,<t>,<s>,<w> (parts in the car, 0..3 each)  -tunepage <s> (their page, that many seconds in)
//                -cockpit (from the driver's eyes)  -cockpitlook <yaw>,<nod>[,<x>,<y>,<z>] (where they look, degrees, and from
//                 where, m from the driver's hip: with -car -keys "d1,a2" the hands at work)
//                -carat <x,z,yaw[,km/h[,steer[,throttle]]]> (start driving there)
//                -radio -phone -garage
//                -host [port]  -join host[:port]  -lan  -name <nick>
//                -server "<title>" -build <version> (what the list of servers shows)
//                -launched (started by the launcher: it does the starting again)
//                -shot <seconds> (save one frame that far in, then quit)
//                -ultra (1920 x 1080, full effects, 4x MSAA where supported)
//                -res <w>x<h>  -fullscreen (borderless, the whole monitor)
//                -quality low|medium|high|ultra  -volume <0..100>  -novsync
//                -rt off|low|high   ray traced light, on a card that can
//                -walkdemo (unarmed start, walk, turn, jog and stop)
//                -touchdemo <1..5> (shoulder, head on, punches, somebody lying down, getting up;
//                 -wallgait 0..2 is how fast)
//                -touchdemo 6 -bump <gait>[,<face deg>[,<his m/s>[,<aside m>[,<people>]]]] (run into somebody
//                -herocam (with -touchdemo: from behind the player, as he is played)
//                 seen from the street, who does not look (-bumpsees: he does); 0 he faces the player, 180 his back; touchdemo.txt is the trace)
//                -walldemo [deg off square] -wallkind 0..4 (building, post, bench end, low and broad, planter)
//                 -wallgait 0..2 -wallview <deg> -walltrip (run into it, stand, back away; a fall)
//                -falldemo <1..17,...> (every kind of fall, game/FallDemo.h)  -shotas <prefix> -shotfrom <s> -shotfast
//                -entrydemo <from>[,<view>[,<kind>[,<height>]]] (into the car and out, game/EntryDemo.h)
//                -risedemo <degrees>[,<m/s>] (knocked down that way, and up again) -oldrise (the old way up)
//                -tripdemo <gait>[,<1 = the stick stays held>[,<1 = ice>[,<deg>]]] (his feet held back at 1.8 s, and caught)
//                -crouchdemo (lower, walk low, stop, rise)
//                -knockdemo <kind>[,<km/h>[,<aside m>[,<view>]]][;...] -knockfor <s> (a car against the street, game/StreetGame.h) -nostreetphys
//                -keys <w2,fwa1.5,l0.5,s2> (a timetable for the keys, input/FootInput.h)
//                -chase (with -shot and a car: the camera the player has, not the 3/4 front)
//                -carcam <deg>,<m>[,<height>[,<deg down>]] (a car from there: 0 from behind, 180 from the front)
//                -chill <degrees> (that much warmer or colder than the weather would have it)
//                -route <ow3,w2,fwd1> (with -rundemo: a timetable along the path, letters as in -keys)
//                -bones <file.csv> (every bone of the player and the people near him, each frame)
//                -at <x,z,yawDeg> (start on foot there)
//                -jumpdemo [degrees] (jumps from a stand, a walk, a jog and a sprint)
//                -jumppeople <1|2|3> (with -jumpdemo: somebody standing in the way, lying where he lands,
//                 lying under the sprint jump only; jumpdemo.txt says who went down)
//                -wallyard <height>[,<deep>[,<wide>[,<ahead>[,<bottom>]]]] (a wall to climb, game/WallYard.h)
//                -tall <m> (how tall the player is)
//                -wallhit <m/s> (a blow from the side two seconds in, while he is on a wall)
//                -hz <n> (with -shot: the fixed step, 60 by default)
//                -bikedemo <sport|cruiser|scooter|all>[,<stand|ride|low|high|hit|wheelie|stoppie>[,<view 0..3>]] (a motorcycle, game/BikeDemo.h)
//                 -bikeat <x,z,yawDeg> -bikepoints
//                -dropdemo <height>[,<pace -1..2>[,<jump 0..1>]] (off a ledge, game/AirDemo.h); -tall <m>
//                -stairdemo (up the red steps of Times Square at a jog, down at a walk)
//                -man (default) -woman -select -portrait
//                -night -model <file.gltf> -dev (open the dev panel at startup)
//                -pause <s> -page <n> (the pause menu that far in)  -lang en|ru
//                -noscan (flat materials, skip the ambientCG folders)
//                -clear -cloudy -overcast -fog -rain -storm -snow -blizzard
//                -puddles <0..1> (how full the hollows are at the start; 0 = watch them fill)
//                -splashdemo [2] (made-up wheels and a shoe through the nearest puddle, with -puddles 1;
//                 2 = the shoe alone, from close by)
//                -nowild -noveg -radio
//                -gather vigil|protest|watch|feast (five seconds in, those about come together before the player)
//                -nosouls (strangers only) -meet <s>[,1] (that far in: before a resident, or before two who talk)
// =============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <array>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <chrono>

#include "core/Window.h"
#include "core/Lang.h"
#include "input/FootInput.h"
#include "core/CrashNote.h"
#include "core/Math.h"
#include "render/Renderer.h"
#include "render/Quality.h"
#include "render/DevUI.h"
#include "game/DevPanel.h"
#include "game/HeadHair.h"
#include "game/Hud.h"
#include "game/Save.h"
#include "game/Talk.h"
#include "game/Wasted.h"
#include "render/MeshBuilder.h"
#include "render/Gltf.h"
#include "render/Surface.h"
#include "render/MaterialTiles.h"
#include "render/Camera.h"
#include "render/Lighting.h"
#include "anim/Skeleton.h"
#include "anim/Attach.h"
#include "anim/Locator.h"
#include "anim/Retarget.h"
#include "anim/Alive.h"
#include "anim/Locomotion.h"
#include "anim/HairMotion.h"
#include "anim/FaceMotion.h"
#include "anim/Knockdown.h"
#include "game/StandOn.h"
#include "game/WallMeet.h"
#include "game/WallDemo.h"
#include "game/FallDemo.h"
#include "game/BikeDemo.h"
#include "anim/Melee.h"
#include "game/Character.h"
#include "game/BodyHeat.h"
#include "game/SkinState.h"
#include "game/FitLife.h"
#include "game/Soldier.h"
#include "game/Crowd.h"
#include "game/Wildlife.h"
#include "game/Spawner.h"
#include "audio/EngineVoice.h"
#include "audio/Footfall.h"
#include "audio/Mix.h"
#include "audio/Output.h"
#include "render/AnimalMesh.h"
#include "game/CarPlay.h"
#include "game/CurbKnocks.h"
#include "game/CabinFilm.h"
#include "game/DriveCamera.h"
#include "input/Gamepad.h"
#include "game/EntryDemo.h"
#include "game/SeatUse.h"
#include "anim/Carriage.h"
#include "vehicle/VehicleFile.h"
#include "game/Traffic.h"
#include "game/Minimap.h"
#include "game/CityMap.h"
#include "game/CityMapView.h"
#include "game/StartMenu.h"
#include "game/CitySoundFeed.h"
#include "game/JobBoard.h"
#include "game/JobProps.h"
#include "game/PauseMenu.h"
#include "game/ShopMenu.h"
#include "game/TuneMenu.h"
#include "game/DeckContact.h"
#include "game/Nav.h"
#include "world/Roads.h"
#include "world/Sidewalks.h"
#include "world/Weather.h"
#include "world/StreetWater.h"
#include "world/SplashFx.h"                 // rain: sky
#include "game/CarWater.h"      // rain: cars
#include "game/CarRain.h"       // rain: cars
#include "game/WetGear.h"               // rain: people
#include "world/Water.h"
#include "world/Fire.h"
#include "world/Ground.h"
#include "world/Vegetation.h"
#include "world/City.h"
#include "world/NewYork.h"
#include "world/NewYorkRender.h"
#include "world/NyParts.h"
#include "world/NyRelief.h"
#include "world/LandHeight.h"
#include "world/NyFleetRender.h"
#include "game/CityFleet.h"
#include "game/TrainRide.h"
#include "game/UnderGame.h"         // under:
#include "world/NyUnder.h"          // under:
#include "world/NyUnderRender.h"    // under:
#include "game/CityGames.h"
#include "game/CityPages.h"
#include "game/ChatterBody.h"
#include "game/ChatterScreen.h"
#include "game/StreetScenesDraw.h"
#include "game/CurbCarsRender.h"
#include "game/CurbCarsRoad.h"
#include "game/StreetFleet.h"
#include "game/CurbLife.h"
#include "game/ShoreRides.h"
#include "game/SpotCrowd.h"
#include "game/MindsBids.h"
#include "game/MindsStage.h"
#include "game/CityPoliceGround.h"
#include "game/SoulCity.h"
#include "game/SoulTalk.h"
#include "game/SoulCrowd.h"
#include "game/SoulJudge.h"
#include "game/CityPolice.h"
#include "game/CityPoliceDraw.h"
#include "game/Incidents.h"
#include "game/TradeDesk.h"                  // trade:
#include "game/TradeTour.h"
#include "game/StreetHud.h"
#include "game/NySeasonsLifeDraw.h"
#include "game/NySeasonsLifeCars.h"
#include "world/NySeasonsRender.h"
#include "game/Towers.h"  // towers:
#include "game/Psyche.h"
#include "game/PsycheBody.h"
#include "game/PsycheFolk.h"
#include "game/DriversTraffic.h"
#include "game/Flow.h"                 // flow:
#include "render/CityScreens.h"
#include "world/NySigns.h"
#include "world/NyShore.h"
#include "game/CityEvents.h"
#include "game/CityEventsDraw.h"
#include "game/CityAnimals.h"
#include "world/NyEventThingsWind.h"
#include "game/CityService.h"
#include "game/Folk.h"
#include "game/Townsfolk.h"
#include "game/StoryProps.h"
#include "game/StoryScreen.h"
#include "game/TalesFeed.h"
#include "game/TalesProps.h"
#include "game/TalesScreen.h"
#include "game/CityRides.h"
#include "game/CityRidesBoat.h"
#include "world/NyHarbourMove.h"
#include "world/NyPlay.h"
#include "world/NyWagonRender.h"
#include "game/WagonRiders.h"
#include "game/CarFolk.h"
#include "game/FolkSpeech.h"
#include "world/CityRender.h"
#include "world/StreetProps.h"
#include "world/RoadsVisual.h"
#include "world/Facades.h"
#include "world/CityTrees.h"
#include "world/Terrain.h"
#include "world/Grass.h"
#include "world/NyGreen.h"
#include "world/TimesScreens.h"
#include "game/Swimmer.h"
#include "game/StateGuard.h"
#include "game/Wanted.h"
#include "game/FistCrime.h"
#include "game/Interior.h"
#include "game/Taxi.h"
#include "game/Radio.h"
#include "game/Phone.h"
#include "game/Garage.h"
#include "game/StreetEvent.h"
#include "game/StreetGame.h"
#include "net/Session.h"
#include "net/Remotes.h"
#include "game/Jumper.h"
#include "game/Dresser.h"
#include "body/AirBody.h"
#include "game/AirDemo.h"
#include "anim/Swim.h"
#include "anim/Hands.h"
#include "anim/HeroMotion.h"
#include "body/Recover.h"
#include "anim/Vault.h"
#include "body/BodyPerson.h"
#include "body/BodyWorld.h"
#include "game/CrowdFall.h"
#include "game/WallClimb.h"
#include "game/WallYard.h"
#include "weapon/Ballistics.h"
#include "weapon/Weapon.h"
#include "weapon/WeaponSystem.h"
#include "weapon/WeaponDebug.h"
#include "damage/Breakable.h"
#include "damage/Wound.h"
#include "game/Objects.h"
#include "game/WorldLocatorDraw.h"

using namespace pm;



// A block of world geometry. The same definition feeds three systems: the
// renderer draws it, the weapon world traces against it, and the weather
// treats it as a roof that precipitation cannot fall through.
struct Prop {
    Vec3 center;
    Vec3 half;
    Mat4 world;
    Vec3 tint = Vec3(1, 1, 1);
    Surface surface = Surface::Concrete;   // what a round finds when it lands
    // -1 for the concrete blocks that are part of the scenery. Anything else is
    // an index into the BreakableWorld, and `gone` is what is left of it.
    int  breakable = -1;
    bool gone = false;
    bool batched = false;          // CityRender supplies the visible geometry
    bool tread = false;
    // Authored loose mass in kilograms. 0 = scenery (or derived later for
    // the yard crates). A cone is 4, a dumpster is nearer 100.
    float mass = 0.0f;
};

// The one place a destroyed barrier is unhooked from the world. It is in four
// lists at once - the renderer's, the crowd's, the car's and the trace world's
// - and every one of them has to let go in the same instant, which is why the
// break arrives as a callback from inside the physics step rather than as
// something the frame gets round to afterwards.
struct BarrierLinks {
    std::vector<Prop>*     props;
    std::vector<Obstacle>* obstacles;
    std::vector<SolidBox>* carBlocks;
    TestWorld*             world;
    std::vector<int>*      propOf;      // breakable index -> prop index
};

// Water::buoyancyAccel already includes gravity. Debris applies gravity
// itself, so this returns only the extra: Archimedes and the current.
static Vec3 debrisBuoyancy(void* user, const Vec3& pos, const Vec3& vel,
                           float mass, const Vec3& half) {
    Water* w = (Water*)user;
    if (!w) return Vec3();
    if (w->submergedFraction(pos, std::max(half.y, 0.05f)) <= 0.0f) return Vec3();
    const float vol = std::max(8.0f * half.x * half.y * half.z, 0.001f);
    const float area = 4.0f * half.x * half.z * 0.85f;
    Vec3 a = w->buoyancyAccel(pos, vel, mass, vol, half.y, area);
    a.y += 9.81f;
    return a;
}

static void debrisSplash(void* user, const Vec3& pos, float energy) {
    Water* w = (Water*)user;
    if (!w || energy < 0.05f) return;
    w->splash(Vec3(pos.x, w->heightAt(pos.x, pos.z), pos.z), energy);
}

static void dropBarrier(void* user, int breakableIndex) {
    BarrierLinks& L = *(BarrierLinks*)user;
    if (breakableIndex < 0 || breakableIndex >= (int)L.propOf->size()) return;
    const int pi = (*L.propOf)[(size_t)breakableIndex];
    if (pi < 0 || pi >= (int)L.props->size()) return;

    (*L.props)[(size_t)pi].gone = true;
    // Buried rather than erased: every one of these lists is indexed by prop,
    // and removing an element would shuffle the three others out from under it.
    const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
    (*L.obstacles)[(size_t)pi] = Obstacle{ nowhere, Vec3() };
    (*L.carBlocks)[(size_t)pi] = SolidBox{ nowhere, Vec3() };
    if (pi < (int)L.world->boxes.size()) {
        L.world->boxes[(size_t)pi].mn = nowhere;
        L.world->boxes[(size_t)pi].mx = nowhere;
    }
}

static void drawSkeletonOverlay(Renderer& r, const HumanRig& rig, const Pose& pose) {
    const Skeleton& s = rig.skel;
    for (int i = 1; i < s.count(); ++i) {
        int p = s.bones[i].parent;
        if (p < 0) continue;
        Vec3 a = pose.worldPos[p], b = pose.worldPos[i];
        const Vec3 col = s.bones[i].locator ? Vec3(1.00f, 0.35f, 0.85f)
                       : s.bones[i].socket  ? Vec3(0.35f, 0.85f, 1.00f)
                                            : Vec3(1.00f, 0.85f, 0.25f);
        r.line(a, b, col, 0.95f);
    }
    for (int i = 0; i < s.count(); ++i) {
        const Vec3& p = pose.worldPos[i];
        Quat q = pose.worldRot[i];
        float k = s.bones[i].locator ? 0.055f
                : s.bones[i].socket  ? 0.050f
                                     : 0.035f;
        r.line(p, p + rotate(q, Vec3(k, 0, 0)), Vec3(1.0f, 0.25f, 0.25f), 0.9f);
        r.line(p, p + rotate(q, Vec3(0, k, 0)), Vec3(0.25f, 1.0f, 0.35f), 0.9f);
        r.line(p, p + rotate(q, Vec3(0, 0, k)), Vec3(0.35f, 0.55f, 1.0f), 0.9f);
    }
}

static void drawOrientedWireBox(Renderer& r, const Vec3& c, const Quat& q,
                                const Vec3& h, const Vec3& col) {
    Vec3 p[8];
    int n = 0;
    for (int x = -1; x <= 1; x += 2)
        for (int y = -1; y <= 1; y += 2)
            for (int z = -1; z <= 1; z += 2)
                p[n++] = c + rotate(q, Vec3(h.x * (float)x, h.y * (float)y, h.z * (float)z));
    auto edge = [&](int a, int b) { r.line(p[a], p[b], col, 0.75f); };
    edge(0, 1); edge(2, 3); edge(4, 5); edge(6, 7);
    edge(0, 2); edge(1, 3); edge(4, 6); edge(5, 7);
    edge(0, 4); edge(1, 5); edge(2, 6); edge(3, 7);
}

static void drawLocatorOverlay(Renderer& r, const LocatorSet& set) {
    for (size_t i = 0; i < set.locs.size(); ++i) {
        if (i >= set.world.size() || !set.world[i].valid) continue;
        const LocatorDef& d = set.locs[i];
        // Sockets already have the cyan attach boxes. Locators get their own
        // colour so a plant is not mistaken for a hair socket.
        if (d.kind == LocatorKind::Socket) continue;
        const LocatorXform& x = set.world[i];
        const Vec3 col = LocatorSet::kindColor(d.kind);
        const float s = (d.kind == LocatorKind::Plant) ? 0.070f : 0.045f;
        r.lineCross(x.pos, s, col);
        if (d.kind == LocatorKind::Plant)
            r.lineCircle(Vec3(x.pos.x, x.pos.y + 0.004f, x.pos.z), 0.080f, col);
        if (d.kind == LocatorKind::Look) {
            const Vec3 fwd = rotate(x.rot, Vec3(0, 0, 0.14f));
            r.line(x.pos, x.pos + fwd, col, 0.9f);
        }
        const float ax = 0.038f;
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(ax, 0, 0)), Vec3(1.0f, 0.25f, 0.25f), 0.7f);
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(0, ax, 0)), Vec3(0.25f, 1.0f, 0.35f), 0.7f);
        r.line(x.pos, x.pos + rotate(x.rot, Vec3(0, 0, ax)), col, 0.7f);
    }
}

static void drawAttachOverlay(Renderer& r, const AssetKit& kit) {
    for (const AssetBinding& b : kit.slots) {
        if (!b.socket || !b.socket[0]) continue;
        const SocketXform* x = kit.socketWorld(b.socket);
        if (!x || !x->valid) continue;
        const Vec3 col = (b.asset == AssetKind::Empty)
                       ? Vec3(0.40f, 0.90f, 1.00f)
                       : Vec3(0.30f, 1.00f, 0.45f);
        drawOrientedWireBox(r, x->pos, x->rot, AssetKit::placeholderHalf(b.kind), col);
    }
}

static void drawLocomotionDebug(Renderer& r, const Locomotion& loco, const CharacterState& cs) {
    for (int i = 0; i < 2; ++i) {
        const Locomotion::LegDebug& d = loco.legDebug(i);
        Vec3 col = d.swinging ? Vec3(1.0f, 0.45f, 0.15f) : Vec3(0.20f, 1.0f, 0.40f);
        // Plant colour says what the foot is on, not just whether it is in the air.
        if (!d.swinging) {
            switch (loco.feel().surface) {
            case Surface::Concrete: col = Vec3(0.75f, 0.75f, 0.78f); break;
            case Surface::Stone:    col = Vec3(0.70f, 0.62f, 0.50f); break;
            case Surface::Sand:     col = Vec3(0.92f, 0.78f, 0.38f); break;
            case Surface::Water:    col = Vec3(0.25f, 0.65f, 1.00f); break;
            case Surface::Dirt:     col = Vec3(0.55f, 0.38f, 0.18f); break;
            default: break;
            }
        }
        const float gy = d.contact.y + 0.006f;

        r.lineCircle(Vec3(d.contact.x, gy, d.contact.z), 0.085f, col);
        r.lineCross(d.ankleTarget, 0.045f, col);
        r.line(Vec3(d.contact.x, gy, d.contact.z), d.ankleTarget, col, 0.5f);
        r.lineCross(d.knee, 0.03f, Vec3(0.6f, 0.4f, 1.0f));

        if (d.swinging) {
            r.lineCircle(Vec3(d.predicted.x, gy, d.predicted.z), 0.11f, Vec3(1.0f, 0.95f, 0.2f));
            r.line(d.contact, Vec3(d.predicted.x, gy, d.predicted.z), Vec3(1.0f, 0.95f, 0.2f), 0.5f);
        }
    }

    // velocity and input heading
    Vec3 o = cs.pos + Vec3(0, 0.02f, 0);
    r.line(o, o + cs.velocity * 0.30f, Vec3(0.2f, 0.9f, 1.0f));
    Vec3 fwd(std::sin(cs.yaw), 0, std::cos(cs.yaw));
    r.line(o, o + fwd * 0.8f, Vec3(1.0f, 1.0f, 1.0f), 0.6f);
    if (cs.hasInput) {
        Vec3 want(std::sin(cs.inputYaw), 0, std::cos(cs.inputYaw));
        r.line(o, o + want * 0.8f, Vec3(1.0f, 0.4f, 0.8f), 0.8f);
    }
}

// Where `flag` stands on the command line, or null. A whole word, and never
// inside the path of the program itself: the game is installed wherever the
// player likes, and a folder called "my-car" must not start it at the wheel.
static const wchar_t* findFlag(const wchar_t* flag) {
    const wchar_t* cl = GetCommandLineW();
    if (!cl) return nullptr;
    if (*cl == L'"') { ++cl; while (*cl && *cl != L'"') ++cl; if (*cl) ++cl; }
    else             { while (*cl && *cl != L' ' && *cl != L'\t') ++cl; }
    const size_t n = wcslen(flag);
    for (const wchar_t* at = wcsstr(cl, flag); at; at = wcsstr(at + 1, flag)) {
        const bool starts = at == cl || at[-1] == L' ' || at[-1] == L'\t' || at[-1] == L'"';
        const wchar_t e = at[n];
        if (starts && (e == 0 || flag[n - 1] == L' ' || e == L' ' || e == L'\t' || e == L'"')) return at;
    }
    return nullptr;
}

static bool hasFlag(const wchar_t* flag) { return findFlag(flag) != nullptr; }

// `-shot 3.5` - save the frame at that many seconds in and quit. The picture
// comes off the swap chain, so it is the frame the renderer produced whatever
// is on top of the window, which is what makes it usable from a script.
static float flagValue(const wchar_t* flag, float fallback) {
    const wchar_t* at = findFlag(flag);
    if (!at) return fallback;
    at += wcslen(flag);
    while (*at == L' ') ++at;
    wchar_t* end = nullptr;
    const float v = (float)wcstod(at, &end);
    return (end && end != at) ? v : fallback;
}

// `-join 192.168.1.5:27015` and `-name Anton`. A flag with no argument
// still returns true so `-lan` and `-host` share the same reader.
static bool flagText(const wchar_t* flag, wchar_t* out, int cap) {
    const wchar_t* at = findFlag(flag);
    if (!at) return false;
    at += wcslen(flag);
    while (*at == L' ') ++at;
    if (cap <= 0) return true;
    if (!*at || *at == L'-') { out[0] = 0; return true; }
    int n = 0;
    while (*at && *at != L' ' && n < cap - 1) out[n++] = *at++;
    out[n] = 0;
    return true;
}

// `-server "The old yard"`: the one text that may have spaces, so it comes in
// quotes. UTF-8, cut between letters.
static void serverTitle(char* out, int cap) {
    out[0] = 0;
    const wchar_t* at = findFlag(L"-server");
    if (!at) return;
    at += wcslen(L"-server");
    while (*at == L' ') ++at;
    const wchar_t stop = *at == L'"' ? L'"' : L' ';
    if (stop == L'"') ++at;
    int n = 0;
    while (*at && *at != stop) {
        const int units = IS_HIGH_SURROGATE(at[0]) && IS_LOW_SURROGATE(at[1]) ? 2 : 1;
        char b[4];
        const int len = WideCharToMultiByte(CP_UTF8, 0, at, units, b, 4, nullptr, nullptr);
        if (len <= 0 || n + len >= cap) break;
        for (int i = 0; i < len; ++i) out[n++] = b[i];
        at += units;
    }
    out[n] = 0;
}

static void wideToAscii(const wchar_t* w, char* out, int cap) {
    int i = 0;
    if (w) {
        for (; w[i] && i < cap - 1; ++i) {
            const wchar_t c = w[i];
            out[i] = (c >= 32 && c < 127) ? (char)c : '?';
        }
    }
    if (cap > 0) out[i] = 0;
}

// Civil sun, 6..20. Night is no radiant load on the skin. Cloud is applied
// by the caller from the rain, not invented here.
static float solarFromClock(float hours) {
    const float t = (hours - 6.0f) / 14.0f;
    if (t <= 0.0f || t >= 1.0f) return 0.0f;
    return std::sin(t * PI);
}

static FuelKind fuelFromFeel(Surface s, float& load) {
    load = 0.0f;
    switch (s) {
    case Surface::Grass:
    case Surface::Foliage: load = 1.00f; return FuelKind::Grass;
    case Surface::Dirt:    load = 0.85f; return FuelKind::Brush;
    case Surface::Wood:    load = 1.00f; return FuelKind::Wood;
    case Surface::Sand:    load = 0.28f; return FuelKind::Grass;
    default:               return FuelKind::None;
    }
}

static void seedFire(FireField& f, const Ground& g) {
    for (int z = 0; z < f.nz(); ++z) {
        for (int x = 0; x < f.nx(); ++x) {
            const FireCell& c = f.cell(x, z);
            if (c.kind != FuelKind::None &&
                (c.lit || c.heat > 0.05f || c.kind == FuelKind::Petrol))
                continue;
            float load = 0.0f;
            const FuelKind k = fuelFromFeel(g.sample(f.cellCenter(x, z)).feel.surface, load);
            f.setFuel(x, z, k, load, 0.0f);
        }
    }
}

static const int   kFireN    = 64;
static const float kFireCell = 1.50f;

static Vec3 fireOriginAt(const Vec3& center) {
    const float half = 0.5f * (float)kFireN * kFireCell;
    return Vec3(center.x - half, 0.0f, center.z - half);
}

static void trackFireWindow(FireField& f, const Ground& g, const Vec3& center) {
    if (f.nx() <= 0) {
        f.init(kFireN, kFireN, kFireCell, fireOriginAt(center));
        seedFire(f, g);
        return;
    }
    const Vec3 mid = f.origin() + Vec3(0.5f * (float)f.nx() * f.cellSize(), 0.0f,
                                       0.5f * (float)f.nz() * f.cellSize());
    if (lengthXZ(center - mid) < 18.0f) return;
    f.reseat(fireOriginAt(center));
    seedFire(f, g);
}

// The token after a flag, for `-model path	o	hing.gltf`. Stops at a space, so a
// path with spaces has to be given without them - which is the usual price of
// parsing a command line by hand.
static std::string flagText(const wchar_t* flag) {
    const wchar_t* at = findFlag(flag);
    if (!at) return std::string();
    at += wcslen(flag);
    while (*at == L' ') ++at;
    std::string out;
    while (*at && *at != L' ') out.push_back((char)*at++);
    return out;
}

// `-at x,z,yawDeg`: where he starts on foot, if it is said.
static Vec3 startPoint(const Vec3& usual) {
    float a[3] = {};
    return sscanf_s(flagText(L"-at").c_str(), "%f,%f,%f", &a[0], &a[1], &a[2]) == 3 ? Vec3(a[0], 0.0f, a[1]) : usual;
}
static float startYaw(float usual) {
    float a[3] = {};
    return sscanf_s(flagText(L"-at").c_str(), "%f,%f,%f", &a[0], &a[1], &a[2]) == 3 ? a[2] * DEG2RAD : usual;
}

static bool isDir(const std::string& p) {
    const DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

// The exe lives in build/, the scans live in assets/ next to the sources.
// Try the working directory first (run.bat starts there), then next to the
// exe, then one folder up from the exe.
static std::string findAssetRoot() {
    std::vector<std::string> cand;
    cand.emplace_back("assets");
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string path(exe);
    const auto slash = path.find_last_of("\\/");
    const std::string exeDir = (slash == std::string::npos) ? std::string(".") : path.substr(0, slash);
    cand.push_back(exeDir + "\\assets");
    cand.push_back(exeDir + "\\..\\assets");
    for (const std::string& c : cand) {
        if (!isDir(c)) continue;
        char full[MAX_PATH] = {};
        if (GetFullPathNameA(c.c_str(), MAX_PATH, full, nullptr))
            return std::string(full);
        return c;
    }
    return "assets";
}

static bool loadScan(Renderer& gfx, SurfaceTexture& tex, const std::string& dir,
                     float tiles, bool modulate, std::string& err,
                     bool dropAlbedo = false, bool dropMetal = false) {
    SurfaceMaps maps;
    if (!findSurfaceMaps(dir, maps, err)) return false;
    maps.tilesPerMetre = tiles;
    maps.modulate = modulate;
    if (dropAlbedo) maps.albedo.clear();
    if (dropMetal)  maps.metallic.clear();
    return tex.load(gfx.device(), gfx.context(), maps, err);
}

// Autopilot: sweeps through every gait while continuously changing heading, so
// starts, stops, wide arcs and hard pivots can all be watched without input.
static void autopilot(float t, const Vec3& pos, Vec3& moveDir, int& gait, bool& aim, bool& fire) {
    float seg = std::fmod(t, 26.0f);
    aim = false;
    fire = false;

    if (seg < 2.0f) { moveDir = Vec3(0, 0, 0); gait = 1; return; }   // idle

    // Chase a point on a slowly breathing circle: that keeps the run inside the
    // crowd instead of wandering off, and still produces every turn radius.
    float ang = t * 0.34f + std::sin(t * 0.19f) * 1.3f;
    float rad = 8.0f + 5.5f * std::sin(t * 0.11f);
    Vec3 target(std::cos(ang) * rad, 0.0f, std::sin(ang) * rad);
    moveDir = normalizeSafe(target - pos, Vec3(0, 0, 1));

    if      (seg < 8.0f)  gait = 0;   // walk
    else if (seg < 15.0f) gait = 1;   // jog
    else if (seg < 21.0f) gait = 2;   // sprint
    else if (seg < 23.0f) { moveDir = Vec3(0, 0, 0); gait = 1; }     // skid to a stop
    else                  gait = 1;

    // aim and squeeze off a few bursts while jogging
    if (seg > 10.0f && seg < 15.0f) {
        aim = true;
        gait = 0;
        fire = std::fmod(seg, 1.6f) < 0.35f;
    }
}

// The same idea for the water: walk in off the sand, swim out past where the
// waves break, duck under, come back up for air and swim home. One minute, and
// it passes through every state the swimmer has.
static void seaAutopilot(float t, Vec3& moveDir, int& gait, bool& dive, bool& ascend) {
    const float seg = std::fmod(t, 62.0f);
    gait = 1;
    dive = false;
    ascend = false;

    if (seg < 20.0f) {                      // wade out and start swimming
        moveDir = Vec3(0, 0, 1);
    } else if (seg < 26.0f) {               // out over the deep water
        moveDir = Vec3(0, 0, 1);
        gait = 2;
    } else if (seg < 38.0f) {               // duck under and swim down
        moveDir = Vec3(0.0f, 0.0f, 0.55f);
        dive = true;
    } else if (seg < 44.0f) {               // kick for the surface
        moveDir = Vec3();
        ascend = true;
    } else {                                // and swim home, onto the sand
        moveDir = Vec3(0, 0, -1);
        gait = (seg > 52.0f) ? 2 : 1;
    }
}

// The same idea for the car: full throttle through a weaving line, then a stop
// and a handbrake turn, so acceleration, weight transfer, grip and a slide can
// all be watched without touching the keyboard.
struct CarDemoState { float stuck = 0.0f, backing = 0.0f, resume = 0.0f; };

static void carAutopilot(float t, float along, float dt, CarDemoState& st, CarInput& in) {
    const float seg = std::fmod(t, 30.0f);
    in.throttle = 0.75f;
    in.steer = 0.55f * std::sin(t * 0.55f);
    if (seg > 23.0f && seg < 26.0f) { in.throttle = 0.0f; in.brake = 1.0f; }
    if (seg > 26.5f && seg < 28.5f) { in.throttle = 0.5f; in.handbrake = 1.0f; in.steer = 0.9f; }

    // Pinned against a prop with the wheels spinning: back off and try the
    // other way, or the demo spends the rest of its life pushing a crate.
    if (in.throttle > 0.3f && std::fabs(along) < 0.6f) st.stuck += dt;
    else                                               st.stuck = std::max(st.stuck - dt * 2.0f, 0.0f);
    if (st.stuck > 1.2f) { st.backing = 2.4f; st.stuck = 0.0f; }

    if (st.backing > 0.0f) {
        st.backing -= dt;
        if (st.backing <= 0.0f) st.resume = 0.4f;
        in.gearRequest = -1;
        in.throttle = 0.7f;
        in.brake = 0.0f;
        in.handbrake = 0.0f;
        in.steer = -in.steer;
    } else if (st.resume > 0.0f) {
        // Back into a forward gear once, and then hands off: asking for a gear
        // every frame tells CarPlay::autoGear that the driver is shifting, and
        // it leaves the box alone - which pins the car in first on the limiter.
        st.resume -= dt;
        in.gearRequest = 1;
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetUnhandledExceptionFilter(&writeCrashNote);
    Window win;
    const bool ultra = hasFlag(L"-ultra");
    // What the player chose holds for a game started by hand. A script gets the
    // defaults, or two pictures of the same place would depend on last night's play.
    Settings settings;
    const bool byHand = __argc <= 1 || hasFlag(L"-menu") || hasFlag(L"-slot") || hasFlag(L"-settings");
    if (byHand) {
        std::string ignored;
        settings.load("settings.txt", ignored);
    }
    int winW = ultra ? 1920 : 1440, winH = ultra ? 1080 : 810;
    if (byHand && !ultra) settings.windowSize(winW, winH);
    // `-res 1920x1080`, from the launcher. Anything unreadable or absurd keeps
    // the default: a bad settings file must not cost the player the window.
    wchar_t res[32] = {};
    if (flagText(L"-res", res, 32)) {
        int rw = 0, rh = 0;
        if (swscanf_s(res, L"%dx%d", &rw, &rh) == 2 && rw >= 640 && rh >= 360 && rw <= 16384 && rh <= 16384) {
            winW = rw; winH = rh;
        }
    }
    if (!win.create(L"person - procedural locomotion (Vulkan)", winW, winH, hasFlag(L"-fullscreen"))) {
        MessageBoxW(nullptr, L"Failed to create the window", L"person", MB_ICONERROR);
        return 1;
    }

    Renderer gfx;
    // `-msaa <n>` caps multisampling; 1 turns it off and leaves the edges to
    // TAA alone, which is the cheap configuration.
    const int maxMsaa = hasFlag(L"-msaa") ? (int)flagValue(L"-msaa", 4.0f) : settings.msaaSamples();
    if (!gfx.init(win.hwnd(), win.width(), win.height(), maxMsaa)) {
        std::string err = gfx.lastError();
        MessageBoxA(win.hwnd(), err.empty() ? "Renderer init failed" : err.c_str(),
                    "person", MB_ICONERROR);
        return 1;
    }

    // ---- the dev panel -----------------------------------------------------
    // Drawn on the finished image, from inside present(): see Renderer's
    // overlay hook. A failed init is not fatal - the panel is a tool, and the
    // engine it inspects has to start without it.
    DevUI    devui;
    DevPanel devpanel;
    Hud      hud;
    TalkWorld talk;
    Wanted    wanted;
    InteriorWorld interiors;
    Wasted    fate;
    Taxi      taxi;
    TaxiCab   taxiCab;
    StreetDirector beats;
    const auto uiScale = [&] {
        return settings.overlayScale((float)GetDpiForWindow(win.hwnd()) / 96.0f, win.width(), win.height());
    };
    float uiScaleNow = uiScale();
    if (!devui.init(gfx.device(), gfx.context(), gfx.shaderDir(), uiScaleNow))
        MessageBoxA(win.hwnd(), devui.lastError().c_str(), "Dev UI", MB_ICONWARNING);
    // The map of the city lies under its own names and signs, both on the finished frame.
    struct Overlay { DevUI* ui; CityMapView view; const CityMap* map = nullptr; } overlay{ &devui };
    gfx.setOverlay([](void* user, int w, int h) {
        Overlay& o = *static_cast<Overlay*>(user);
        if (o.map && o.map->isOpen() && o.map->model()) o.view.render(*o.map, w, h);
        o.ui->render(w, h);
    }, &overlay);

    // What the launcher runs in, else Windows. Before the start screen says a word.
    {
        wchar_t want[8] = {};
        if (flagText(L"-lang", want, 8) && want[0]) language() = _wcsicmp(want, L"ru") == 0 ? Lang::Russian : Lang::English;
        else language() = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN ? Lang::Russian : Lang::English;
    }
    const Lang given = language();
    const auto ownLanguage = [&settings, given] { const int l = settings.pick(Opt::Language); language() = l == 1 ? Lang::English : l == 2 ? Lang::Russian : given; };
    ownLanguage();
    // What a setting changes about the window and the words on it: at once, on the
    // start screen as in the city. The launcher's own size holds until another is picked here.
    int windowOpt = settings.pick(Opt::WindowSize);
    const auto applyWindow = [&] {
        win.setKeyMap(settings.keyMap());
        keyMap().follow(settings.keyMap());      // the prompts name the keys as they are now
        ownLanguage();
        devui.setRecolor(&settingsColor, settings.pick(Opt::Palette), settings.on(Opt::HighContrast));
        int w = 0, h = 0;
        settings.windowSize(w, h);
        const bool launcherSize = hasFlag(L"-res") && settings.pick(Opt::WindowSize) == windowOpt;
        if (!launcherSize) windowOpt = -1;
        if (!ultra && !hasFlag(L"-fullscreen") && !launcherSize && (w != win.width() || h != win.height())) {
            RECT r{ 0, 0, w, h };
            AdjustWindowRect(&r, (DWORD)GetWindowLongPtrW(win.hwnd(), GWL_STYLE), FALSE);
            SetWindowPos(win.hwnd(), nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    };
    // Between frames: letters of another size are another atlas.
    const auto applyLetters = [&] {
        const float want = uiScale();
        if (!byHand || std::fabs(want - uiScaleNow) <= 0.01f) return;
        uiScaleNow = want;
        devui.shutdown();
        devui.style() = DevUIStyle();
        if (!devui.init(gfx.device(), gfx.context(), gfx.shaderDir(), want))
            MessageBoxA(win.hwnd(), devui.lastError().c_str(), "Dev UI", MB_ICONWARNING);
    };
    // ---- content -----------------------------------------------------------
    HumanRig rig;
    rig.build();

    // Procedural bodies for remote peers and as a fallback for missing maps.
    const int kBodyVariants = Soldier::kPedestrianLooks;
    GpuMesh bodyMesh[kBodyVariants];
    for (int i = 0; i < kBodyVariants; ++i) {
        SkinMeshData body;
        BodyPalette clothing = bodyPalette(i%6);
        if (i >= 6) {
            const Vec3 jacket[] = { Vec3(.48f,.19f,.12f), Vec3(.10f,.24f,.37f), Vec3(.67f,.47f,.16f),
                                    Vec3(.24f,.32f,.28f), Vec3(.16f,.13f,.19f), Vec3(.58f,.48f,.41f) };
            clothing.shirt = jacket[i%6];
            clothing.shirtDark = clothing.shirt*.72f;
            clothing.pants = (i%2) ? Vec3(.16f,.16f,.18f) : Vec3(.21f,.26f,.36f);
            clothing.pantsDark = clothing.pants*.72f;
        }
        MeshBuilder::buildCharacter(rig, body, clothing);
        bodyMesh[i] = gfx.createSkinMesh(body.verts, body.idx);
    }

    // Old snapshots were all taken in the Village. Pick the district before
    // creating the ground, shore or any graph-dependent traffic. Started by hand,
    // with nothing on the command line, the player picks; a script never waits.
    WorldSave savedGame;
    SlotExtra savedExtra;
    std::string loadError;
    SaveSlots slots;
    slots.open();
    int slotAsked = hasFlag(L"-slot") ? (int)flagValue(L"-slot", -1.0f) : -1;
    enum { PickNone, PickNewYork, PickTimes, PickVillage, PickSaved } pick = PickNone;
    // What the start screen says about the player and the day; -1: it was not asked.
    int startWoman = -1, startWeather = -1;
    float startHour = -1.0f;
    const bool hosting = hasFlag(L"-host"), visiting = !hosting && (hasFlag(L"-join") || hasFlag(L"-lan"));
    if (__argc <= 1 || hasFlag(L"-menu")) {
        StartMenu menu;
        menu.settings = &settings;
        menu.slots = &slots;
        // Over the network the launcher has chosen the district: the host's own, or
        // the one the host is in. The hour and the weather are the host's to say.
        menu.mode = hosting ? StartMode::Host : visiting ? StartMode::Visit : StartMode::Alone;
        menu.district = hasFlag(L"-village") || hasFlag(L"-town") ? 2 : hasFlag(L"-times") ? 1 : 0;
        std::string kept, ignored;
        const bool wasWoman = readTextFile("start.txt", kept, ignored) && kept.find("woman 1") != std::string::npos;
        menu.who = hasFlag(L"-woman") || (wasWoman && !hasFlag(L"-man")) ? 1 : 0;
        menu.hour = hasFlag(L"-night") ? 3 : 0;
        applyWindow();
        menu.open();
        // `-menu 1`: a picture of it, and out. With -page 1..4 a page is open: a new game, the saves, the settings, the loading.
        const float menuShot = flagValue(L"-menu", 0.0f);
        const int menuPage = (int)flagValue(L"-page", 0.0f);
        if (menuShot > 0.0f && menuPage >= 1 && menuPage <= 3) menu.show(menuPage == 1 ? StartItem::New : menuPage == 2 ? StartItem::Load : StartItem::Settings);
        LARGE_INTEGER f0, t0, t1;
        QueryPerformanceFrequency(&f0);
        QueryPerformanceCounter(&t0);
        float before = 0.0f;
        while (pick == PickNone) {
            win.beginFrame();
            if (!win.pumpMessages()) return 0;
            if (win.resized()) gfx.resize(win.width(), win.height());
            applyLetters();
            QueryPerformanceCounter(&t1);
            const float t = (float)((double)(t1.QuadPart - t0.QuadPart) / (double)f0.QuadPart);
            const StartDo got = menu.update(pauseInput(win, settings, t - before), devui);
            before = t;
            if (got == StartDo::Quit) return 0;
            if (got == StartDo::Settings) applyWindow();
            if (got == StartDo::Load) { slotAsked = menu.slot; pick = PickSaved; }
            if (got == StartDo::New) {
                startWoman = menu.who;
                if (!visiting) {
                    startHour = StartMenu::hourOf(menu.hour);
                    startWeather = menu.sky - 1;         // the kinds in their own order
                }
                writeTextFile("start.txt", startWoman ? "woman 1\n" : "woman 0\n", ignored);
                pick = menu.district == 0 ? PickNewYork : menu.district == 1 ? PickTimes : PickVillage;
            }
            devui.begin(win.width(), win.height(), DevUIInput());
            if (menuShot > 0.0f && menuPage == 4) drawLoading(devui, (float)win.width(), (float)win.height(), settings, menu.district, L"Raising the blocks", 0.52f, 2);
            else menu.draw(devui, (float)win.width(), (float)win.height());
            devui.end();
            gfx.presentOverlay(true);
            if (menuShot > 0.0f && t > menuShot) { gfx.saveScreenshot(L"shot000.bmp"); return 0; }
        }
    }
    int loadingDistrict = 0;
    const int loadingTip = byHand ? (int)(GetTickCount64() / 1000 % 997) : -1;
    auto progress = [&](const wchar_t* what, float done) {
        win.pumpMessages();
        devui.begin(win.width(), win.height(), DevUIInput());
        drawLoading(devui, (float)win.width(), (float)win.height(), settings, loadingDistrict, what, done, loadingTip);
        devui.end();
        gfx.presentOverlay(false);
    };
    const bool fromSlot = slotAsked >= 0 && slots.valid(slotAsked) && slots.read(slotAsked, savedGame, savedExtra, loadError);
    const bool loaded = fromSlot || (hasFlag(L"-load") && loadWorld(defaultSaveName(), savedGame, loadError));
    const bool villageDemo = hasFlag(L"-sea") || hasFlag(L"-vault") || hasFlag(L"-wreck");
    const bool wantVillage = hasFlag(L"-village") || hasFlag(L"-town") || pick == PickVillage;
    const bool wantTimes = hasFlag(L"-times") || pick == PickTimes;
    const bool newYork = !villageDemo && !wantVillage && !wantTimes &&
                         (hasFlag(L"-newyork") || pick == PickNewYork || !loaded || savedGame.newYork);
    const bool timesSquare = !newYork && !villageDemo && !wantVillage &&
                             (wantTimes || !loaded || savedGame.timesSquare);
    loadingDistrict = newYork ? 0 : timesSquare ? 1 : 2;
    progress(L"Laying out the streets", 0.04f);
    // Both big districts are streets from edge to edge: no yard, no beach.
    const bool bigCity = timesSquare || newYork;

    // ---- the sea -----------------------------------------------------------
    // The water engine owns the shore line and the sea bed, so it has to exist
    // before the ground is built: the ground IS its bed, above and below the
    // water line. One function, so the beach the character walks down, the
    // shallows the waves break in and the sand the surf runs up cannot drift
    // apart.
    Water water;
    water.init(0x5EA0FFu);
    {
        Shore sh;
        sh.normal = Vec3(0, 0, 1);      // the coast runs across +Z
        sh.distance = timesSquare ? 292.0f : 26.0f;
        if (newYork) {
            NewYork::setShore(sh);
            // A river between two cities: silt and algae, green-grey, and the eye
            // stops a metre down. The sheet has to reach the other bank.
            const float tint[3] = { 0.021f, 0.031f, 0.031f }, eats[3] = { 1.10f, 0.72f, 0.85f };
            for (int i = 0; i < 3; ++i) { water.settings.tint[i] = tint[i]; water.settings.absorb[i] = eats[i]; }
            water.settings.gridGrowth = 0.45f;
        }
        water.setShore(sh);
    }
    if (!water.createMeshes(gfx)) {
        MessageBoxA(win.hwnd(), "Failed to build the water grid", "person", MB_ICONERROR);
        return 1;
    }

    // Both layouts feed the same road graph, population and physical props.
    City village;
    if (newYork) village.buildNewYork();
    else if (timesSquare) village.buildTimesSquare();
    else village.buildGreenwichVillage();
    if (timesSquare) {
        taxiCab.pos = Vec3(-8.45f,0,-38.9f);
        taxiCab.yaw = PI;
        // By the west kerb of 7th Avenue, the side a southbound cab lets out on.
        taxi.addStop("W 44th St", Vec3(-4.4f, 0, -80.0f));
        taxi.addStop("W 43rd St", Vec3(-4.4f, 0, -116.0f));
        taxi.addStop("W 41st St", Vec3(-4.4f, 0, -188.0f));
        taxi.addStop("W 47th St", Vec3(-4.4f, 0, 28.0f));
    }
    const ChassisSpec cabSpec=carChassis(CarKind::Hatchback);
    float cabSpin=0;

    SimpleMeshData groundData;
    if (newYork) {
        // A bulkhead is a step, not a slope, so this ground is two flat sheets: the
        // land, a hand below the pavements laid on it, and the bed of the river.
        bakeNyGround({}, groundData);
    } else
    MeshBuilder::buildGround(timesSquare ? 320.0f : 190.0f, 360, Vec3(0.38f, 0.42f, 0.33f), groundData,
                             &Water::groundHeight, &water);
    if (!newYork) {
        const Vec3 grassCol(0.34f, 0.52f, 0.22f);
        const Vec3 grassDeep(0.24f, 0.40f, 0.16f);
        const Vec3 pathCol(0.34f, 0.32f, 0.28f);
        const Vec3 plazaCol(0.40f, 0.36f, 0.30f);
        for (SimpleVertex& v : groundData.verts) {
            if (village.onPath(v.pos)) {
                const float dx = v.pos.x - village.fountain().x;
                const float dz = v.pos.z - village.fountain().z;
                v.col = (dx * dx + dz * dz < 49.0f) ? plazaCol : pathCol;
            } else if (village.inPark(v.pos)) {
                const float edge = std::min(std::min(v.pos.x + 26.0f, 26.0f - v.pos.x),
                                            std::min(v.pos.z + 92.0f, -36.0f - v.pos.z));
                v.col = (edge < 3.5f) ? grassDeep : grassCol;
            }
        }
    }
    // Three floors, one scan each. The full plane used to wear dirt, then the
    // walks were drawn on top; the park stayed a green-tinted soil photo.
    // Split by centroid: dirt lots, lawn, paving. No overlay, no z-fight.
    GpuMesh groundMesh, lawnMesh, pathMesh;
    {
        auto uploadSlice = [&](auto keep) -> GpuMesh {
            SimpleMeshData slice;
            slice.verts = groundData.verts;
            for (size_t i = 0; i + 2 < groundData.idx.size(); i += 3) {
                const Vec3 mid = (groundData.verts[groundData.idx[i]].pos +
                                  groundData.verts[groundData.idx[i + 1]].pos +
                                  groundData.verts[groundData.idx[i + 2]].pos) * (1.0f / 3.0f);
                if (!keep(mid)) continue;
                slice.idx.push_back(groundData.idx[i]);
                slice.idx.push_back(groundData.idx[i + 1]);
                slice.idx.push_back(groundData.idx[i + 2]);
            }
            GpuMesh mesh;
            if (!slice.idx.empty())
                mesh = gfx.createSimpleMesh(slice.verts, slice.idx);
            return mesh;
        };
        groundMesh = uploadSlice([&](const Vec3& mid) {
            return !village.onPath(mid) && !village.inPark(mid);
        });
        lawnMesh = uploadSlice([&](const Vec3& mid) {
            return village.inPark(mid) && !village.onPath(mid);
        });
        pathMesh = uploadSlice([&](const Vec3& mid) {
            return village.onPath(mid);
        });
    }
    // Blades standing on the lawn, by the square they stand in, so only the
    // squares near the eye are drawn. A picture of grass lies flat; it is the
    // edge against the paving and the light through the tips that say "grass".
    struct Turf { Vec3 centre; GpuMesh mesh; };
    std::vector<Turf> turf;
    if (!hasFlag(L"-noveg") && !newYork) {
        std::vector<Vec3> spots;                    // centres of lawn triangles
        float area = 0.0f;
        for (size_t i = 0; i + 2 < groundData.idx.size(); i += 3) {
            const Vec3 &a = groundData.verts[groundData.idx[i]].pos,
                       &b = groundData.verts[groundData.idx[i + 1]].pos,
                       &c = groundData.verts[groundData.idx[i + 2]].pos;
            const Vec3 mid = (a + b + c) * (1.0f / 3.0f);
            if (village.inPark(mid) && !village.onPath(mid)) area += 0.5f * length(cross(b - a, c - a));
        }
        const float density = area > 1.0f ? std::min(330.0f, 260000.0f / area) : 0.0f;
        const float side = 7.0f;
        std::map<std::pair<int, int>, SimpleMeshData> squares;
        uint32_t seed = 90817u;
        auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / 16777216.f; };
        for (size_t i = 0; density > 0.0f && i + 2 < groundData.idx.size(); i += 3) {
            const Vec3 &a = groundData.verts[groundData.idx[i]].pos,
                       &b = groundData.verts[groundData.idx[i + 1]].pos,
                       &c = groundData.verts[groundData.idx[i + 2]].pos;
            const Vec3 mid = (a + b + c) * (1.0f / 3.0f);
            if (!village.inPark(mid) || village.onPath(mid)) continue;
            const float want = density * 0.5f * length(cross(b - a, c - a));
            const int n = (int)want + (rnd() < want - std::floor(want) ? 1 : 0);
            SimpleMeshData& m = squares[{ (int)std::floor(mid.x / side), (int)std::floor(mid.z / side) }];
            for (int k = 0; k < n; ++k) {
                float u = rnd(), v = rnd();
                if (u + v > 1.0f) { u = 1.0f - u; v = 1.0f - v; }
                const Vec3 root = a + (b - a) * u + (c - a) * v;
                const float yaw = rnd() * TWO_PI, lean = rnd() * TWO_PI;
                // Mown, but not since last week, and thicker in some places.
                const float clump = 0.5f + 0.5f * std::sin(root.x * 1.9f + 2.0f * std::sin(root.z * 1.3f));
                const float h = 0.030f + 0.032f * rnd() + 0.018f * clump;
                const Vec3 across(std::cos(yaw) * 0.0065f, 0.0f, std::sin(yaw) * 0.0065f);
                const Vec3 tip = root + Vec3(std::cos(lean) * h * 0.55f, h, std::sin(lean) * h * 0.55f);
                const float dry = rnd();
                const Vec3 col = lerp(Vec3(0.030f, 0.066f, 0.013f), Vec3(0.105f, 0.125f, 0.036f),
                                      dry * dry) * (0.80f + 0.45f * rnd());
                const Vec3 nrm = normalize(Vec3(std::cos(lean) * 0.35f, 1.0f, std::sin(lean) * 0.35f));
                for (int f = 0; f < 2; ++f) {
                    const uint32_t j = (uint32_t)m.verts.size();
                    SimpleVertex q;
                    q.nrm = nrm;
                    q.pos = root - across - Vec3(0, 0.004f, 0); q.col = col * 0.45f; m.verts.push_back(q);
                    q.pos = root + across - Vec3(0, 0.004f, 0); m.verts.push_back(q);
                    q.pos = tip; q.col = col * 1.25f; m.verts.push_back(q);
                    if (f == 0) m.idx.insert(m.idx.end(), { j, j + 1, j + 2 });
                    else        m.idx.insert(m.idx.end(), { j + 1, j, j + 2 });
                }
            }
        }
        for (auto& s : squares) {
            if (s.second.idx.empty()) continue;
            Turf t;
            t.centre = Vec3((s.first.first + 0.5f) * side, 0.0f, (s.first.second + 0.5f) * side);
            t.mesh = gfx.createSimpleMesh(s.second.verts, s.second.idx);
            if (t.mesh.indexCount) turf.push_back(t);
        }
    }

    SimpleMeshData boxData;
    MeshBuilder::buildBox(Vec3(0.5f, 0.5f, 0.5f), Vec3(0.62f, 0.58f, 0.52f), boxData);
    GpuMesh boxMesh = gfx.createSimpleMesh(boxData.verts, boxData.idx);

    std::vector<Prop> props;
    int yardN = 0;
    {
        // x, y(centre), z, halfXZ, halfY
        const float layout[][5] = {
            {  6.0f, 1.20f,  9.0f, 0.6f, 1.20f },
            { -8.0f, 0.60f,  4.0f, 1.2f, 0.60f },
            { 12.0f, 1.80f, -6.0f, 0.5f, 1.80f },
            { -5.0f, 1.90f, -9.0f, 1.5f, 0.15f },   // a low roof to shelter under
            { 18.0f, 2.40f, 14.0f, 0.8f, 2.40f },
            {-16.0f, 1.00f,-14.0f, 1.0f, 1.00f },
            {  2.0f, 0.25f,-16.0f, 2.0f, 0.25f },
            {-12.0f, 1.60f, 12.0f, 0.6f, 1.60f },
            { -5.0f, 0.90f,-10.4f, 0.2f, 0.90f },   // its two posts
            { -5.0f, 0.90f, -7.6f, 0.2f, 0.90f },
        };
        if (!bigCity) for (const auto& L : layout) {
            Prop p;
            p.center = Vec3(L[0], L[1], L[2]);
            p.half   = Vec3(L[3], L[4], L[3]);
            p.world  = matScale(p.half * 2.0f) * matTranslate(p.center);
            props.push_back(p);
        }
        yardN = (int)props.size();
        if (Prop p; wallYard(flagText(L"-wallyard"), startPoint(village.spawn()), startYaw(village.spawnYaw()), p.center, p.half)) {
            p.world = matScale(p.half * 2.0f) * matTranslate(p.center);
            props.push_back(p);
        }
        for (const CityBox& b : village.boxes()) {
            Prop p;
            p.center  = b.center;
            p.half    = b.half;
            p.world   = matScale(p.half * 2.0f) *
                        matFromQuatPos(Quat::rotY(b.yaw), p.center);
            p.tint    = b.tint;
            p.surface = b.surface;
            p.batched = b.batched;
            p.tread   = b.tread;
            props.push_back(p);
        }

        // Things you can shove, on the plaza in front of spawn. The
        // brownstones stay put; these are the crates and bins that make a
        // street feel like it has mass.
        struct LooseDef { float x, y, z, hx, hy, hz, mass; Vec3 tint; };
        const LooseDef extras[] = {
            {  2.40f, 0.38f, -70.5f, 0.38f, 0.38f, 0.38f, 28.0f, Vec3(0.55f, 0.38f, 0.24f) },
            {  3.28f, 0.28f, -70.2f, 0.28f, 0.28f, 0.28f, 16.0f, Vec3(0.48f, 0.34f, 0.22f) },
            {  2.82f, 0.46f, -69.4f, 0.22f, 0.46f, 0.22f, 44.0f, Vec3(0.42f, 0.28f, 0.16f) },
            { -3.10f, 0.52f, -71.0f, 0.32f, 0.52f, 0.32f, 55.0f, Vec3(0.38f, 0.40f, 0.28f) },
            { -2.20f, 0.22f, -70.4f, 0.22f, 0.22f, 0.22f, 12.0f, Vec3(0.62f, 0.22f, 0.16f) },
            {  4.55f, 0.42f, -68.8f, 0.55f, 0.42f, 0.40f, 95.0f, Vec3(0.32f, 0.34f, 0.30f) },
            {  1.55f, 0.18f, -72.2f, 0.12f, 0.18f, 0.12f,  4.0f, Vec3(0.90f, 0.48f, 0.12f) },
            {  1.90f, 0.18f, -72.0f, 0.12f, 0.18f, 0.12f,  4.0f, Vec3(0.90f, 0.48f, 0.12f) },
        };
        if (!bigCity) for (const LooseDef& e : extras) {
            Prop p;
            p.center = Vec3(e.x, e.y, e.z);
            p.half   = Vec3(e.hx, e.hy, e.hz);
            p.world  = matScale(p.half * 2.0f) * matTranslate(p.center);
            p.tint   = e.tint;
            p.surface = Surface::Wood;
            p.mass    = e.mass;
            props.push_back(p);
        }
    }

    // For pictures: `-box x,z,width,height,depth[,kg][;...]` puts things to climb on.
    for (std::string left = flagText(L"-box "); !left.empty(); ) {
        float v[6] = {};
        if (sscanf_s(left.c_str(), "%f,%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) >= 5) {
            Prop p;
            p.half = Vec3(v[2], v[3], v[4]) * 0.5f;
            p.center = Vec3(v[0], p.half.y, v[1]);
            p.world = matScale(p.half * 2.0f) * matTranslate(p.center);
            p.tint = v[5] > 0.0f ? Vec3(0.55f, 0.38f, 0.24f) : Vec3(0.62f, 0.62f, 0.60f);
            p.surface = v[5] > 0.0f ? Surface::Wood : Surface::Concrete;
            p.mass = v[5];
            props.push_back(p);
        }
        const size_t cut = left.find(';');
        left = cut == std::string::npos ? std::string() : left.substr(cut + 1);
    }

    // ---- the things that do not survive being hit --------------------------
    // A timber fence to drive through, a guard rail to fold, brick pillars that
    // take a proper run up, and concrete blocks that simply win. They are
    // ordinary props: the same box the renderer draws, the crowd walks around
    // and rounds hit - until the moment they are not there any more.
    std::vector<BreakableSpec> barrierSpecs;
    if (!bigCity) {
        struct BarrierDef { float x, y, z, hx, hy, hz; BreakMaterial mat; float health; };
        std::vector<BarrierDef> defs;
        for (int i = 0; i < 6; ++i)
            defs.push_back({ -5.25f + (float)i * 2.10f, 0.62f, 15.0f,
                             1.00f, 0.62f, 0.06f, BreakMaterial::Plank, 0.0f });
        for (int i = 0; i < 5; ++i)
            defs.push_back({ -6.30f + (float)i * 2.10f, 0.80f, 15.0f,
                             0.07f, 0.80f, 0.07f, BreakMaterial::Wood, 0.0f });
        for (int i = 0; i < 3; ++i)
            defs.push_back({ -3.20f + (float)i * 3.20f, 0.55f, -14.0f,
                             1.55f, 0.22f, 0.07f, BreakMaterial::Metal, 55000.0f });
        defs.push_back({ -4.90f, 0.95f, -14.0f, 0.22f, 0.95f, 0.22f, BreakMaterial::Brick, 90000.0f });
        defs.push_back({  4.90f, 0.95f, -14.0f, 0.22f, 0.95f, 0.22f, BreakMaterial::Brick, 90000.0f });
        defs.push_back({ -2.00f, 0.55f,  9.0f, 0.55f, 0.55f, 0.55f, BreakMaterial::Concrete, 0.0f });
        defs.push_back({  2.00f, 0.55f,  9.0f, 0.55f, 0.55f, 0.55f, BreakMaterial::Concrete, 0.0f });

        for (const BarrierDef& b : defs) {
            Prop p;
            p.center = Vec3(b.x, b.y, b.z);
            p.half   = Vec3(b.hx, b.hy, b.hz);
            p.world  = matScale(p.half * 2.0f) * matTranslate(p.center);
            p.tint   = breakMaterial(b.mat).tint;
            p.breakable = (int)barrierSpecs.size();
            switch (b.mat) {
            case BreakMaterial::Wood:
            case BreakMaterial::Plank:    p.surface = Surface::Wood; break;
            case BreakMaterial::Metal:    p.surface = Surface::ThinMetal; break;
            case BreakMaterial::Glass:    p.surface = Surface::Glass; break;
            default:                      p.surface = Surface::Stone; break;
            }

            BreakableSpec s;
            s.center = p.center;
            s.half = p.half;
            s.material = b.mat;
            s.health = b.health;
            s.tint = Vec3(1, 1, 1);
            s.block = (int)props.size();       // it IS this prop, in every list
            barrierSpecs.push_back(s);
            props.push_back(p);
        }
    }

    // `-dropdemo`: the ledge he goes off. Last, so that no other prop moves.
    AirDemo airDemo(flagText(L"-dropdemo"));
    const Vec3 airDemoFrom(village.spawn().x, 0.0f, village.spawn().z + 1.0f - airDemo.runUp());
    if (airDemo.on()) {
        Prop p;
        p.center = airDemo.centre(airDemoFrom);
        p.half   = airDemo.half();
        p.world  = matScale(p.half * 2.0f) * matTranslate(p.center);
        p.tint   = Vec3(0.55f, 0.30f, 0.26f);
        p.tread  = true;
        props.push_back(p);
    }

    // ---- lamps -------------------------------------------------------------
    // A ring of downward spots plus a few low colour washes. They only matter
    // once the sun is down, which is the point: the whole HDR chain exists so
    // that a scene lit by lamps a hundred times brighter than the night sky
    // still resolves into an image.
    using Lamp = CityLamp;
    std::vector<Lamp> lamps;
    if (!bigCity) {
        const Vec3 warm(1.00f, 0.78f, 0.52f);
        const Vec3 cool(0.62f, 0.76f, 1.00f);
        for (int i = 0; i < 6; ++i) {
            float a = TWO_PI * (float)i / 6.0f;
            lamps.push_back({ Vec3(std::cos(a) * 9.5f, 4.6f, std::sin(a) * 9.5f),
                              (i & 1) ? cool : warm, 220.0f, 22.0f, 58.0f, 26.0f });
        }
        // Colour washes low to the ground, the club end of the reference.
        const Vec3 wash[4] = { Vec3(1.0f, 0.15f, 0.55f), Vec3(0.20f, 0.95f, 1.0f),
                               Vec3(0.55f, 0.25f, 1.0f), Vec3(0.30f, 1.00f, 0.45f) };
        for (int i = 0; i < 4; ++i) {
            float a = TWO_PI * (float)i / 4.0f + 0.7f;
            lamps.push_back({ Vec3(std::cos(a) * 4.2f, 0.7f, std::sin(a) * 4.2f),
                              wash[i], 26.0f, 11.0f, 0.0f, 9.0f });
        }
    }
    lamps.insert(lamps.end(), village.lamps().begin(), village.lamps().end());

    SimpleMeshData lampData;
    MeshBuilder::buildBox(Vec3(0.16f, 0.10f, 0.16f), Vec3(1, 1, 1), lampData);
    GpuMesh lampMesh = gfx.createSimpleMesh(lampData.verts, lampData.idx);

    // The same blocks the renderer draws are what bodies collide against. The
    // car wants the same list in its own module's shape, so it is built here
    // rather than making the vehicle module depend on the game.
    std::vector<Obstacle> obstacles;
    std::vector<SolidBox> carBlocks;
    for (const Prop& p : props) {
        // Treads belong to the ground height field for walkers. Preserve
        // every prop index for vehicles, bullets and loose-object links.
        obstacles.push_back(p.tread ? Obstacle{Vec3(0,-1000,0), Vec3()} : Obstacle{p.center, p.half});
        carBlocks.push_back(SolidBox{ p.center, p.half });
    }


    // ---- weather -----------------------------------------------------------
    Weather weather;
    weather.init(0x5EED1234u, WeatherKind::Clear);
    weather.setAutoCycle(true, 45.0f, 120.0f);
    {
        struct { const wchar_t* flag; WeatherKind kind; } forced[] = {
            { L"-clear",    WeatherKind::Clear    }, { L"-cloudy", WeatherKind::Cloudy },
            { L"-overcast", WeatherKind::Overcast }, { L"-fog",    WeatherKind::Fog    },
            { L"-rain",     WeatherKind::Rain     }, { L"-storm",  WeatherKind::Storm  },
            { L"-snow",     WeatherKind::Snow     }, { L"-blizzard", WeatherKind::Blizzard },
        };
        for (const auto& f : forced) {
            if (hasFlag(f.flag)) { weather.setAutoCycle(false); weather.forceKind(f.kind); break; }
        }
        if (startWeather >= 0) { weather.setAutoCycle(false); weather.forceKind((WeatherKind)startWeather); }
    }
    // Roofs after the loose list exists: a crate is not scenery, so rain
    // must not keep landing on the mark it left. Breakables are never roofs.
    // Wind measures the boundary layer from the walkable bed. Rain and hail
    // land on the water surface above that bed, not on the sea floor.
    weather.setGroundHeightFn(&Water::groundHeight, &water);
    weather.setLandingHeightFn(&Water::precipitationHeight, &water);

    // ---- weapons -----------------------------------------------------------
    // Weapon keeps a pointer to its spec, so the catalogue has to outlive it.
    std::vector<WeaponSpec> catalogue = {
        makePistol(), makeSMG(), makeAssaultRifle(),
        makeShotgun(), makeSniperRifle(), makeGrenadeLauncher()
    };

    TestWorld world;
    world.groundY = 0.0f;
    world.groundSurface = Surface::Dirt;
    for (const Prop& p : props)
        world.addBox(p.center, p.half, p.surface);

    // ---- wreckage ----------------------------------------------------------
    // One pool for everything that has come off something: torn off bodywork, a
    // windscreen's worth of glass and the remains of a fence are the same
    // problem, so they are the same system. It settles on the sea bed function
    // like everything else does, which means debris lands on the beach rather
    // than on a plane at zero.
    DebrisSystem debris;
    debris.init(0xDEB215u, 384);
    debris.setGroundFn(&Water::groundHeight, &water);
    debris.setBuoyancyFn(&debrisBuoyancy, &water);
    debris.setSplashFn(&debrisSplash, &water);
    debris.setBlocks(&carBlocks);

    BreakableWorld barriers;
    barriers.init(&debris, 0xBA881E5u);
    std::vector<int> barrierProp;
    for (const BreakableSpec& s : barrierSpecs) {
        barrierProp.push_back(s.block);
        barriers.add(s);
    }
    BarrierLinks links{ &props, &obstacles, &carBlocks, &world, &barrierProp };
    barriers.setSink(&dropBarrier, &links);

    // Crates, barrels, benches. The same debris pool the fence already
    // throws into; they just start there, asleep, and take an impulse
    // instead of waiting to be born from a collapse.
    LooseWorld loose;
    loose.init(&debris, LooseLinks{ &obstacles, &carBlocks, &world });
    for (int i = 0; i < (int)props.size(); ++i) {
        const Prop& p = props[(size_t)i];
        if (p.breakable >= 0) continue;
        if (p.mass > 0.0f) {
            loose.add(i, p.center, p.half, p.tint, p.mass);
            continue;
        }
        const bool yardCrate = i < yardN && looksMovable(p.half);
        const bool bench = p.surface == Surface::Wood && looksMovable(p.half)
                           && p.half.y <= 0.40f;
        if (yardCrate || bench)
            loose.add(i, p.center, p.half, p.tint, 0.0f);
    }
    // Sleeping wreckage sits in reserved slots of the same lists, so a
    // door on the pavement is a wall and a bumper, not a ghost.
    const int wreckBase = (int)obstacles.size();
    const int wreckSlots = 48;
    {
        const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
        for (int i = 0; i < wreckSlots; ++i) {
            obstacles.push_back(Obstacle{ nowhere, Vec3() });
            carBlocks.push_back(SolidBox{ nowhere, Vec3() });
            world.addBox(nowhere, Vec3(), Surface::Wood);
        }
    }
    loose.setWreckage(wreckBase, wreckSlots);
    // The large district holds tens of thousands of boxes. Only the ones around
    // the player are in the lists above, in slots of their own at the end.
    NewYork nyc;
    NyDetail nycDetail;
    std::vector<Room> nycRooms;           // their names point into nycDetail.rooms
    const int poolBase = (int)obstacles.size();
    constexpr int kEventSlots = 64;
    const int poolSlots = newYork ? nyc.cfg.solidSlots : 0;
    for (int i = 0; i < poolSlots; ++i) {
        const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
        obstacles.push_back(Obstacle{ nowhere, Vec3() });
        carBlocks.push_back(SolidBox{ nowhere, Vec3() });
        world.addBox(nowhere, Vec3(), Surface::Stone);
    }
    for (int i = 0; i < (int)props.size(); ++i) {
        const Prop& p = props[(size_t)i];
        if (p.breakable >= 0) continue;
        if (loose.ownsProp(i)) continue;
        weather.addShelter(p.center - p.half, p.center + p.half);
    }
    BarrierFork worldHit;
    worldHit.first = &loose;
    worldHit.second = &barriers;

    WeaponSystem wsys;
    wsys.init(&world, 0xB0115u);

    const int kPlayerEntity = 0;
    int curWeapon = 2;                       // assault rifle
    Weapon gun;
    gun.init(&catalogue[curWeapon], kPlayerEntity, 0xA11CEu);
    gun.equip();

    SimpleMeshData gunBodyData, gunBarrelData;
    MeshBuilder::buildBox(Vec3(0.035f, 0.075f, 0.16f), Vec3(0.16f, 0.16f, 0.18f), gunBodyData);
    MeshBuilder::buildBox(Vec3(0.018f, 0.018f, 0.24f), Vec3(0.10f, 0.10f, 0.11f), gunBarrelData);
    GpuMesh gunBodyMesh = gfx.createSimpleMesh(gunBodyData.verts, gunBodyData.idx);
    GpuMesh gunBarrelMesh = gfx.createSimpleMesh(gunBarrelData.verts, gunBarrelData.idx);

    // The shore and vault demos have their own starting points.
    const bool seaDemo = hasFlag(L"-sea");
    const bool vaultDemo = hasFlag(L"-vault");
    const bool stairDemo = hasFlag(L"-stairdemo");
    const bool wasteDemo = hasFlag(L"-wasted");
    const bool taxiDemo = hasFlag(L"-taxi");
    const float saveAt = (float)std::atof(flagText(L"-save").c_str());     // what U does, that many seconds in
    const bool streetDemo = hasFlag(L"-street");
    // `-at x,z[,yawDegrees]` or `-at x,y,z,yawDegrees`: start somewhere else.
    NyRelief::on(newYork && !hasFlag(L"-flat"));                           // relief: before anything asks how high the ground is
    float atWhere[4] = {};
    const int atCount = std::sscanf(flagText(L"-at").c_str(), "%f,%f,%f,%f", &atWhere[0], &atWhere[1], &atWhere[2], &atWhere[3]);
    const Vec3 spawnPos = atCount >= 4 ? Vec3(atWhere[0], atWhere[1] < -0.6f ? atWhere[1] : std::max(atWhere[1], Land::streetAt(atWhere[0], atWhere[2])), atWhere[2])   // relief:
                        : atCount >= 2 ? Vec3(atWhere[0], Land::streetAt(atWhere[0], atWhere[1]), atWhere[1])
                        : seaDemo   ? Vec3(0.0f, 0.0f, 21.0f)
                        : vaultDemo ? Vec3(1.05f, 0.0f, 14.20f)
                        : stairDemo ? Vec3(-15.0f, 0.0f, -3.0f)
                        : airDemo.on() ? airDemoFrom
                                    : village.spawn();
    const float spawnYaw = atCount >= 3 ? (atCount == 4 ? atWhere[3] : atWhere[2]) * PI / 180.0f
                         : seaDemo || vaultDemo || stairDemo || airDemo.on() ? 0.0f : village.spawnYaw();

    // The player is a person with a height and a weight like anybody else, and
    // like anybody else they get a skeleton built at that height. `rig` above
    // is only the rig the body MESH was authored around: it is the thing every
    // body in the world is skinned ONTO, and it is nobody in particular.
    // `-entrydemo` may ask for a short or a tall player, and so does `-tall <m>`.
    float demoFrom[4] = {};
    const bool demoTall = sscanf_s(flagText(L"-entrydemo").c_str(), "%f,%f,%f,%f", &demoFrom[0], &demoFrom[1], &demoFrom[2], &demoFrom[3]) >= 4;
    // Eats, sleeps, trains and changes by it: docs/anatomy/fitness.md. A man and a
    // woman to choose from are two people, each with a life of their own.
    // `-figure 0..7` starts as one of the figures, `-lived 180` after so many days
    // at the gym, `-fitpace` how much faster than life a body changes.
    const int heroFigure = hasFlag(L"-figure") ? std::min(std::max((int)flagValue(L"-figure", 0.0f), 0), (int)Figure::Count - 1) : -1;
    bool woman = startWoman >= 0 ? startWoman == 1 : hasFlag(L"-woman") && !hasFlag(L"-man");
    FitLife heroFits[2];
    for (int i = 0; i < 2; ++i) {
        BodySpec s;
        s.height = demoTall && demoFrom[3] > 1.0f ? demoFrom[3] : flagValue(L"-tall", 1.82f);
        s.build = 0.15f;            // s.female stays 0: the woman to play is as strong and fast as before; whether she should not be is for the user
        if (heroFigure >= 0) heroFits[i].start(s, figureShape((Figure)heroFigure)); else heroFits[i].start(s);
        heroFits[i].rules.pace = flagValue(L"-fitpace", kGamePace);
        if (const float days = flagValue(L"-lived", 0.0f); days > 0.0f) {
            Routine gym; gym.sets = 14.0f; gym.protein = 1.8f; gym.surplus = 200.0f;
            live(heroFits[i].body, days * kDay, routine(heroFits[i].body, gym));
            heroFits[i].remake();
        }
    }
    int fitWorn = woman;                 // whose body everybody below has been told of
    Physique heroBody = heroFits[woman].worn();
    HumanRig heroRig;
    heroRig.build(heroBody.height);
    AssetKit heroAttach;
    heroAttach.bindHuman(heroRig);
    LocatorSet heroLocators;
    heroLocators.bindHuman(heroRig);

    Character hero;
    hero.init(spawnPos, spawnYaw);
    hero.applyPhysique(heroBody);
    float kPlayerRadius = heroBody.radius();

    Locomotion loco;
    loco.init(&heroRig);
    Underfoot heroUnder;                 // their feet over whoever lies in the way
    heroUnder.init(&heroRig);
    Brush heroBrush;                     // shoulders and arms against other people
    heroBrush.init(&heroRig);
    loco.reset(hero.state());

    // Fists. Unarmed only - you do not punch with a rifle in your hands, and
    // pressing 0 is what puts it away.
    Melee fists;
    fists.init(&heroRig, 0xF157u);
    fists.setBody(heroBody);
    fists.cfg.clench = true;
    FistState heroAim;
    const bool crouchDemo = hasFlag(L"-crouchdemo");
    // `-touchdemo <1..5>` puts somebody in the player's way, for pictures of how
    // two people meet: 1 a shoulder at a walk, 2 straight on at a jog, 3 punches,
    // 4 somebody lying down after a blow from the side, 5 the same getting up next to them.
    const int  touchDemo = hasFlag(L"-touchdemo") ? (int)flagValue(L"-touchdemo", 1.0f) : 0;
    // 6 is the player walked, run or sprinted into somebody, by `-bump`: how fast, which
    // way that one is turned, how fast he walks himself, how far off the line he
    // stands, how many people there are. The lens stands still, so that two builds
    // can be compared frame by frame.
    float bumpIs[5] = { 1, 0, 0, 0, 1 };
    sscanf_s(flagText(L"-bump").c_str(), "%f,%f,%f,%f,%f", &bumpIs[0], &bumpIs[1], &bumpIs[2], &bumpIs[3], &bumpIs[4]);
    // `-rundemo [degrees]` runs the player through what a stick does: a jog with a
    // corner each way and back, the same at a sprint, and a stop. The degrees turn
    // the whole of it, to where the ground is clear. With `-sides [s]` it is left and
    // right instead, every s seconds: walked, jogged, sprinted.
    const bool runDemo = hasFlag(L"-rundemo");
    // `-alivedemo` is a script for the pauses (docs/body/alive.md): he stands, looks
    // left and right, runs and stops, fidgets. `-alivedemo <s>` starts it s seconds in.
    const bool aliveDemo = hasFlag(L"-alivedemo");
    // `-noalive` leaves out the layer that breathes, looks and stands at ease.
    Alive heroAlive;
    heroAlive.init(&heroRig, 0xA11E5u);
    const bool noAlive = hasFlag(L"-noalive");
    // `-walldemo [degrees off square]` runs the player into the nearest building and
    // away again after two seconds; `-wallkind 1` a bollard, `2` the end of a bench,
    // `3` the broad side of a bench or a table, `4` a planter;
    // `-wallgait <0..2>` how fast.
    const bool wallDemo = hasFlag(L"-walldemo");
    const bool heroCam = hasFlag(L"-herocam");      // -touchdemo seen from behind the player
    // `-jumpdemo [degrees]`: a jump standing, at a walk, at a jog back and at a sprint.
    const int  jumpPeople = hasFlag(L"-jumppeople") ? (int)flagValue(L"-jumppeople", 1.0f) : 0;
    const float kJumpMeet[3] = { 1.6f, 0.4f, 6.2f }, kJumpLand[3] = { 2.2f, -1.0f, 8.8f };
    const bool jumpDemo = hasFlag(L"-jumpdemo") || stairDemo || airDemo.on();
    FallDemo fallDemo;
    if (hasFlag(L"-falldemo")) fallDemo.read(flagText(L"-falldemo"));
    if (hasFlag(L"-fallpush")) fallDemo.push = flagValue(L"-fallpush", 3.4f);
    fallDemo.lasts = flagValue(L"-falllong", 5.0f);
    fallDemo.late = 0.01f * flagValue(L"-fallseed", 0.0f);
    // `-risedemo <degrees>[,<m/s>]`: he is knocked down that way and gets up:
    // 0 on his face, 180 on his back, 90 and -90 to the sides.
    const bool riseDemo = hasFlag(L"-risedemo");
    const bool tripDemo = hasFlag(L"-tripdemo");
    const bool walkDemo = fallDemo.kind > 0 || tripDemo || riseDemo || crouchDemo || touchDemo > 0 || runDemo || wallDemo || jumpDemo || aliveDemo || hasFlag(L"-walkdemo");
    // For pictures: `-aim` holds the aim without a mouse, `-weapon <1..6>`
    // starts with that gun in the hands.
    const bool aimPose = hasFlag(L"-aim");
    // `-aimyaw <degrees>` points the aim and the fists that far off the start
    // direction instead of down the lens, so that they can be seen from the side.
    const bool aimAside = hasFlag(L"-aimyaw");
    const float aimAsideYaw = aimAside ? flagValue(L"-aimyaw", 0.0f) * PI / 180.0f : 0.0f;
    // `-fire` clicks the trigger from the hip every second and a half.
    const bool firePose = hasFlag(L"-fire");
    bool weaponDrawn = (!walkDemo || runDemo || ((wallDemo || jumpDemo) && hasFlag(L"-weapon"))) && !hasFlag(L"-fists") &&
                       (aimPose || hasFlag(L"-weapon") || hasFlag(L"-demo"));
    if (hasFlag(L"-weapon")) {
        const int k = (int)flagValue(L"-weapon", 3.0f) - 1;
        if (k >= 0 && k < (int)catalogue.size()) {
            curWeapon = k;
            gun.init(&catalogue[curWeapon], kPlayerEntity, 0xA11CEu + k);
            gun.equip();
        }
    }
    // Both residents use the same rig and two-hand grip.
    WeaponHold heroHold;
    heroHold.init(&heroRig);
    float shotAge = 99.0f;          // seconds since the trigger was last down
    float fireWait = 0.0f;          // how long the first round has waited for the barrel
    bool  fireOpen = false, fireClick = false;
    float punchAsked = 99.0f;       // seconds since the punch button, kept until the hands are free
    bool  punchHeavy = false;
    float heroHealth = 100.0f;
    BodyWounds heroWounds;
    heroWounds.init(heroBody);
    BodyHeat heroHeat;
    heroHeat.init(heroBody);

    // The body in the water: buoyancy, breath and the wade / swim / dive state,
    // and the pose solver that goes with it. Same split as everywhere else -
    // Swimmer is the simulation, SwimPose is what it looks like.
    Swimmer swimmer;
    swimmer.init(&water);
    swimmer.setBody(heroBody);
    swimmer.setEffects(&water);
    SwimPose swimPose;
    swimPose.init(&heroRig);

    // The hop. Same split as the swim: Jumper owns the vertical, HeroMotion is
    // what the body looks like in the air and how the gait hands it over and
    // takes it back. It also owns what the gait knows of the ground.
    Jumper jumper;
    jumper.init();
    jumper.setBody(heroBody);
    AirBody heroAir;                     // the crouch, the flight, what the feet cannot hold
    heroAir.init(&heroRig, heroBody);
    jumper.cfg.windup = heroAir.cfg.windup;
    float heroSure = 0.0f;               // s in which nothing trips him: a jump and just after it
    HeroMotion heroMotion;
    heroMotion.init(&heroRig, &loco);
    // A toe on a kerb is a stumble nobody asked for: the player steps up.
    loco.cfg.snagSpeed = 1.0e3f;
    // How he carries himself: by figure, muscle, age (docs/anatomy/carriage.md). Ordinary = as always.
    Carriage heroCarriage;
    heroCarriage.init(&heroRig);
    const LocoConfig heroGait = loco.cfg;            // his own numbers: always start from these
    const MoveConfig heroMove = hero.config;

    // Over a lip, Space is a climb, not a hop. Same split as the jump: the
    // probe is geometry, the pose is a path of feet and hands.
    Vault heroVault;
    heroVault.init(&heroRig);
    heroVault.setBody(heroBody);
    StandOn standOn;                        // the tops he can be on: boxes, cars, crates
    int heroCar = -1;                       // the car he is on, as streetCars counts them
    // Too high for that: jump, hang, pull up (docs/body/wall.md).
    WallClimb heroWall;
    heroWall.init(&heroRig, heroBody);
    heroWall.setWorld(&obstacles);
    heroWall.climb().cfg.steady = !hasFlag(L"-hold");       // the player lets go when he wants to, not when he tires
    heroWall.climb().cfg.hold = flagValue(L"-hold", 28.0f);  // s, for a picture of the hands giving out
    const auto climbs = [&] { return heroVault.active() || heroWall.active(); };
    const auto pathOwns = [&] { return climbs() || heroAir.owns(); };

    talk.loadDemo(spawnPos);
    {
        // A disc off to the side of spawn, not a building. Dying walks you
        // there; walking there yourself is the same desk without the cut.
        const Vec3 hospitalPos = seaDemo ? Vec3(-14.0f, 0.0f, 18.0f)
                                         : village.hospital();
        const float hospitalYaw = seaDemo ? 3.20f : 0.40f;
        fate.init(hospitalPos, hospitalYaw);
        wanted.setStations(hospitalPos, hospitalPos + Vec3(-16.0f, 0.0f, 10.0f));
        beats.reset(0x57EE7u);
        if (streetDemo)
            beats.force(StreetBeat::Mugging, spawnPos + Vec3(5.0f, 0.0f, 3.0f));
    }

    // The player goes down like anybody else: the same solver, and their own
    // body - how long the fall takes is their height, whether there is one at
    // all is their weight.
    Knockdown heroFall;
    heroFall.init(&heroRig, 0xFA11u);
    heroFall.setBody(heroBody);
    heroFall.cfg.peopleProof = true;     // people slow the player, they never floor him
    // What carries him from "the feet are gone" to "he stands again": sixteen
    // parts in a physics world of the falling. `-nobody` leaves the pendulum.
    const bool bodyFalls = !hasFlag(L"-nobody");
    BodyWorld bodyWorld;
    bodyWorld.init();
    for (const Prop& p : props) if (p.tread) bodyWorld.addSolid(p.center, p.half);
    BodyPerson heroParts;
    heroParts.init(&heroRig, 0xFA11u);
    heroParts.setBody(heroBody);
    if (bodyFalls) heroParts.setWorld(&bodyWorld.phys(), &bodyWorld.company());
    heroParts.setAlways(true);
    if (bodyFalls) heroFall.setFallBody(std::shared_ptr<FallBody>(&heroParts, [](FallBody*) {}));
    WallMeet heroWalls;                  // walls, poles and corners in the player's way
    heroWalls.init(&heroRig);
    heroWalls.setBody(heroBody);

    Pose pose;
    pose.init(heroRig.skel);
    HairMotion hair;
    FaceMotion face;
    FaceInput faceIn;
    float facedHealth = 100.0f, faceHurt = 0.0f;
    HandMotion heroHands;
    // Soft flesh and living skin, docs/anatomy/living.md. For pictures: `-figure 0..7` (Figure in
    // anim/BodyShape.h) hangs his flesh like that body's, `-living spent|cold|afraid|sweat=1,tan=.9`
    // holds his skin in a state, `-noliving` turns both off for everybody.
    LivingBody heroLivings[2];                        // the man and the woman, each with a tan of their own
    std::vector<LivingBody> crowdLiving, remoteLiving;
    const bool livingOn = !hasFlag(L"-noliving");
    if (const std::string held = flagText(L"-living"); !held.empty()) for (LivingBody& l : heroLivings) l.skin.stage(held.c_str());
    const uint32_t heroWho = (uint32_t)flagValue(L"-skinwho", 1.0f);          // whose blush, sweat and veins, for pictures
    const float heroYears = flagValue(L"-skinage", 0.0f);                    // his age for skin and flesh alone, for pictures

    // ---- other people ------------------------------------------------------
    const int kCrowdSize = newYork ? nyc.cfg.people : timesSquare ? 44 : 16;
    Crowd crowd;
    crowd.setObstacles(&obstacles);
    crowd.init(&rig, kCrowdSize, 0xC0FFEEu, 18.0f);

    Session online;
    Remotes remotes;
    remotes.init(&rig);
    char playerName[kOnlineName] = "Player";

    // Off-pavement routing. WalkNet is the town; this is the yard: the same
    // boxes the crowd walks around, stamped onto a grid so a body can go to
    // the car without hoping the straight line is clear.
    NavGrid nav;
    if (newYork) nav.init(spawnPos - Vec3(180, 0, 180), 2.0f, 180, 180);
    else if (timesSquare) nav.init(Vec3(-180, 0, -270), 2.0f, 180, 270);
    else nav.init(Vec3(-80.0f, 0.0f, -100.0f), 2.0f, 80, 90);
    for (const Obstacle& o : obstacles)
        nav.stampSolid(o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0), o.half, 0.40f);
    NavFollow navFollow;
    bool navToCar = false;
    bool boardKeysFree = false;     // the movement keys were let go after the door key
    float navRepath = 0.0f;

    // Register them with the weapon world so rounds actually hit them.
    for (int i = 0; i < crowd.count(); ++i)
        world.addCharacter(crowd.actor(i).pos(), crowd.actor(i).entity, 0.0f);

    // ---- everything else that is alive -------------------------------------
    // src/game/Wildlife: dogs, cats and rats on the street, pigeons, gulls and
    // crows over it, goats and deer past the houses. They are wired into the
    // world through exactly the lists the crowd already uses - the people as
    // circles, the traffic as the same VehicleSense the pedestrians read - so
    // a dog dodges the same car a person does without either module hearing
    // about the other.
    Wildlife wildlife;
    wildlife.init(0xA17A15u);
    wildlife.setBlocks(&obstacles);
    wildlife.setGroundFn(&Water::groundHeight, &water);
    wildlife.setWaterLevel(0.0f);
    // What an animal sees of the people: the player first, then the crowd.
    std::vector<PersonSense> peopleSense;
    wildlife.setPeople(&peopleSense);

    // One mesh per species, built once over the reference rig; every animal is
    // skinned onto it at its own size.
    GpuMesh animalMesh[(int)Species::Count];
    for (int i = 0; i < (int)Species::Count; ++i) {
        const AnimalSpec& asp = animalSpec((Species)i);
        AnimalLook look;
        look.coatA = asp.coatA;
        look.coatB = asp.coatB;
        look.belly = asp.belly;
        look.hornLength = asp.hornLength;
        look.fluff = asp.furFluff;
        look.feathered = asp.flies;
        SkinMeshData md;
        buildAnimalMesh(wildlife.referenceRig((Species)i), look, md);
        animalMesh[i] = gfx.createSkinMesh(md.verts, md.idx);
    }

    // ---- the car -----------------------------------------------------------
    // Physics in src/vehicle, everything that makes it part of the game in
    // src/game/CarPlay: the body mesh, the seat, and the wiring to the crowd,
    // the weather and the weapon world.
    const std::string assetRoot = findAssetRoot();
    // -newcar: the player's car is the crash engine's (game/CrashCar.h).
    // Its value is a vehicle's name, a file in assets/vehicles or the catalogue's.
    wchar_t newCarW[64] = {};
    char newCarName[64] = {};
    if (flagText(L"-newcar", newCarW, 64)) wideToAscii(newCarW, newCarName, 64);
    CarPlay carplay(hasFlag(L"-newcar"), newCarName);
    carplay.setAssetRoot(assetRoot);
    // -vehicle N: which car stands on the pad, by its CarKind.
    const int firstKind = (int)clampf(flagValue(L"-vehicle", (float)CarKind::Sports), 0.0f, (float)CarKind::Count - 1.0f);
    if (!carplay.init(gfx, (CarKind)firstKind, atCount >= 2 && !hasFlag(L"-afoot") ? spawnPos : village.carPad().pos,
                      atCount >= 2 && !hasFlag(L"-afoot") ? spawnYaw : village.carPad().yaw)) {
        std::string why = "Failed to build the car meshes";
        if (!carplay.error().empty()) {
            why = "-newcar: " + carplay.error() + "\n\nThere are:";
            for (const std::string& n : allVehicleNames(assetRoot + "/vehicles")) why += " " + n;
        }
        MessageBoxA(win.hwnd(), why.c_str(), "person", MB_ICONERROR);
        return 1;
    }
    carplay.setBlocks(&carBlocks);
    carplay.attachToWorld(world);
    // Where the bodywork goes when it comes off, and what the car is allowed to
    // demolish rather than bounce off.
    carplay.setDebris(&debris);
    carplay.setBarriers(&worldHit);
    carplay.setDriverRig(&heroRig, &rig);   // their own body, the shared mesh

    // The dash tuner. Stations run on a world clock whether you are in the
    // seat or not, so sitting down mid-chorus is not a restart. C / X seek.
    CarRadio dash;
    dash.reset();

    // The brick in the pocket. Talk is a volume; this is a call. Z answers
    // or hangs up. Shift+Z declines a ring. -phone starts Marina ringing.
    Phone phone;
    phone.reset();
    {
        PhoneContact c;
        c.name = "Marina";
        c.talkFor = 5.0f;
        c.pin = newYork ? Vec3(-195.0f, 0.0f, 405.0f) : Vec3(6.0f, 0.0f, 9.0f);
        c.dropsPin = true;
        phone.addContact(c);
        c.name = "Reuben";
        c.dropsPin = false;
        c.maxStars = 3;
        phone.addContact(c);
        c.name = "Counsel";
        c.maxStars = 5;
        phone.addContact(c);
    }
    const bool phoneDemo = hasFlag(L"-phone");
    Vec3 phonePin;
    bool havePhonePin = false;

    // Safehouse cupboard west of the yard. 8 stores the car you drove in;
    // 8 on foot pulls the last one back onto the pad.
    SafeGarage garage;
    garage.cfg.slots = 3;
    garage.reset();
    {
        GarageBooth bay;
        bay.center = Vec3(-28.0f, 1.3f, 2.0f);
        bay.half   = Vec3(3.2f, 1.5f, 5.2f);
        bay.yaw    = HALF_PI;
        if (newYork) bay.center = Vec3(-95.0f, 1.3f, 225.0f);    // under the expressway
        garage.setBooth(bay);
    }

    AudioMix earMix;
    EngineVoice engineVoice;                                                               // the engine under the player, cylinder by cylinder
    const float mixLevel = earMix.master();
    float volume = 1.0f;
    // `-volume 0..100`, where 100 is the level the game is mixed at.
    if (hasFlag(L"-volume")) volume = saturate(flagValue(L"-volume", 100.0f) / 100.0f);
    earMix.setMaster(mixLevel * volume);
    AudioOut earOut;
    earOut.init();
    const std::unique_ptr<CitySoundFeed> cityEar = newYork ? std::make_unique<CitySoundFeed>() : nullptr;
    // The handset, the camera, the homes and the radio.
    const std::unique_ptr<CityPages> pages = newYork ? std::make_unique<CityPages>() : nullptr;
    CityPagesOut pagesOut;
    std::vector<PhotoThing> photoThings;
    // trade: the economy, what the player owns in it, and the page of figures. See docs/city/trade.md.
    const std::unique_ptr<Trade> trade = newYork ? std::make_unique<Trade>() : nullptr;
    TradeDesk      tradeDesk;
    NyTradeThings* tradeThings = nullptr;
    PhoneMoney     tradePhone;
    float          tradePhoneIn = 0.0f;
    bool           tradePress = false;
    int            tradeKey = 0;
    std::vector<IncidentPiece> tradeCars;
    TuneMenu tuneMenu;                      // the parts of the car one sits in
    auto pagesOpen = [&] { return (pages && pages->isOpen()) || tradeDesk.isOpen() || tuneMenu.isOpen(); };          // trade:
    struct { CitySound* city; CityRadio* radio; } earExtra{ cityEar ? &cityEar->sound : nullptr, pages ? &pages->radio : nullptr };

    int carKind = firstKind;
    CarDemoState carDemo;
    // `-tune 3,3,3,3,3,3`: these parts in the car from the start. `-tunepage 1.5`: the page of them, then.
    if (CarTune t; hasFlag(L"-tune") && t.read(flagText(L"-tune").c_str())) {
        carplay.parts[firstKind].on = carplay.parts[firstKind].owned = t;
        carplay.fitParts();
    }
    float tunePage = flagValue(L"-tunepage", 0.0f);

    // ---- the town, and the traffic in it -----------------------------------
    // Traffic is the seventh engine. src/world/Roads is the graph - lanes,
    // junction curves and the light cycle; src/game/Traffic is the drivers. It
    // joins the rest exactly where the car already did: it brakes for the
    // player's car and for anybody standing in the road, hands back what it ran
    // into as an impact in joules, and its cars are lofted from the same
    // ChassisSpec the player's car is built from.
    progress(L"Paving the roads", 0.45f);
    RoadNet roads;
    village.installRoads(roads);
    if (!roads.createMeshes(gfx)) {
        MessageBoxA(win.hwnd(), "Failed to build the road meshes", "person", MB_ICONERROR);
        return 1;
    }

    if (newYork) {
        progress(L"Raising the blocks", 0.52f);
        nyc.build(roads);
        buildNyParts(nyc, roads, nycDetail);
        NyRelief::settle(nyc, nycDetail);            // relief: the houses find their level
        nyc.addSolids(nycDetail.solids);
        nyc.addLabels(nycDetail.labels);
        nyc.addUnder(nycDetail.cuts, nycDetail.vaults);
        if (!nycDetail.cuts.empty()) {               // the ground sheet, with the holes in it
            SimpleMeshData sheet;
            bakeNyGround(nycDetail.cuts, sheet);
            groundMesh.release();
            groundMesh = gfx.createSimpleMesh(sheet.verts, sheet.idx);
        }
        for (const NyRoom& r : nycDetail.rooms) {
            Room m;
            m.kind = RoomKind::Hideout;
            const Vec3 up(0, NyRelief::datum(Vec3(0.5f * (r.lo.x + r.hi.x), 1.0f, 0.5f * (r.lo.z + r.hi.z))), 0);       // relief:
            m.minp = r.lo + up; m.maxp = r.hi + up;
            m.ambient = r.ambient; m.muffle = r.muffle;
            m.weatherSeal = true;
            m.name = r.name;
            nycRooms.push_back(m);
        }
        roads.setSignalView(spawnPos, 260.0f);
        lamps = nyc.lamps();
        for (CityLamp& l : nycDetail.lamps) l.always = nyIndoors(nycDetail.rooms, l.pos);
        lamps.insert(lamps.end(), nycDetail.lamps.begin(), nycDetail.lamps.end());
        const size_t posts = nyc.lamps().size();                                                 // relief: posts stand in the street, the rest where it is fixed
        for (size_t i = 0; i < lamps.size(); ++i) lamps[i].pos.y += i < posts ? Land::streetAt(lamps[i].pos.x, lamps[i].pos.z) : NyRelief::datum(lamps[i].pos);
        cityEar->init(nyc, nycDetail);
        if (NyRelief::on()) {                                                                    // relief: rooms sound where they are
            std::vector<NyRoom> up = nycDetail.rooms;
            for (NyRoom& r : up) {
                const float y = NyRelief::datum(Vec3(0.5f * (r.lo.x + r.hi.x), 1.0f, 0.5f * (r.lo.z + r.hi.z)));
                r.lo.y += y; r.hi.y += y;
            }
            cityEar->sound.setRooms(up);
        }

    }

    const int kTrafficCars = hasFlag(L"-notraffic") ? 0 : newYork ? nyc.cfg.traffic : 22;
    Traffic traffic;
    traffic.cfg.maxCars = kTrafficCars;
    if (newYork) {
        traffic.cfg.spawnMin = nyc.cfg.trafficMin;
        traffic.cfg.spawnMax = nyc.cfg.trafficMax;
        traffic.cfg.despawn = nyc.cfg.trafficDrop;
        traffic.cfg.behind = nyc.cfg.trafficMax + 20.0f;
        traffic.cfg.popDist = 220.0f;
        traffic.cfg.room = nyc.cfg.trafficRoom;
        traffic.drawFar = 420.0f;
    }
    // The city's own cars: those that stand at its kerbs, and those of its traffic.
    CurbCars        curb;
    // The year: what hangs, stands and is sold in the streets by the calendar, and who is about it.
    NySeasons         seasons;
    NySeasonsRender   seasonsRender;
    Towers            towersIn;           // towers:
    bool              towerPress = false; // towers:
    uint32_t          towerSolids = 0;    // towers:
    bool              towerBad = !flagText(L"-towerbad").empty(), towerView = false, towerCab = false, towerCabBlur = true;  // towers: fire, cut, stuck, bell
    NySeasonsLife     seasonsLife;
    NySeasonsLifeDraw seasonsDraw;
    SeasonCarSnow     carSnow;
    bool              seasonPress = false;
    int               seasonDay = -1, dayWant = hasFlag(L"-day") ? (int)flagValue(L"-day", 0.0f) : -1;
    uint32_t          seasonSolids = 0;
    Vec3              seasonWish;
    static constexpr int kYearStart = 290;                             // a new game begins in the middle of October: the best of the year is ahead
    struct SeasonTree { int at; uint32_t seed; Vec3 own; };
    std::vector<SeasonTree> seasonTrees;
    std::vector<Mat4>       riderBones;
    CurbCarStock    carStock;
    CurbCarsRender  curbRender;
    CurbFeed        curbFeed;
    CarFolk         carFolk;             // who sits in the traffic, the buses and the hired cab
    const CarRoom   cabRoom = CarFolk::cabRoom();
    carFolk.on = !hasFlag(L"-nodrivers");
    CurbLife        curbLife;
    std::vector<CurbSight>      curbRoad;
    std::vector<NewYork::Solid> curbSolids;
    std::vector<EventPerson>    alsoThere;
    std::array<float, 16>       copWent{};
    float   theftIn = -1.0f;
    Witness theftSeen;
    Vec3    theftAt;
    if (newYork) {
        if (!hasFlag(L"-oldcars")) streetFleet(assetRoot);                             // the game's own cars in the street, before anybody asks how long they are
        curb.survey(nyc, roads);
        carStock.create();
        curbRender.create(carStock);
        traffic.dress = [&](uint32_t seed, TrafficCar& c) {
            const CurbRoadCar b = curbRoadCar(seed, curbFeed.hour);
            c.model = (int)b.model; c.modelLook = b.look; c.paint = b.paint;
            c.kind = curbKind(b.model);
            return curbChassis(b.model);
        };
        traffic.drawOwn = [&](Renderer& r, const TrafficCar& c, float away, bool depth) {
            CurbRoadCar b;
            b.model = (NyCarId)c.model; b.look = c.modelLook; b.paint = c.paint;
            CurbRoadState s;
            s.pos = c.pos; s.yaw = c.yaw; s.pitch = c.pitch; s.steer = c.steer; s.wheelSpin = c.wheelSpin;
            s.brakeLight = c.brakeLight; s.damage = c.damage; s.clock = c.clock; s.blinker = c.blinker; s.night = std::max(curbFeed.night, c.will.flash ? 1.0f : 0.0f);
            carStock.draw(r, curbRoadPose(b, s), carFolk.shows() && away < CarFolk::kCars ? 0 : CurbCarStock::lodAt(away), away,      // clear windows as far as there is somebody behind them
                          !depth ? CurbPass::Scene : r.inDepthPrepass() ? CurbPass::Prepass : CurbPass::Shadow, c.damage);
        };
    }
    traffic.init(&roads, 0x7A4F1Cu);
    traffic.setAssetRoot(assetRoot);
    if (!traffic.createMeshes(gfx)) {
        MessageBoxA(win.hwnd(), "Failed to build the traffic meshes", "person", MB_ICONERROR);
        return 1;
    }
    // Ids the traffic hands back on an impact: the crowd's entity numbers stand
    // for themselves, and the player's car gets one of its own.
    const int kCarObstacleId = 9000;
    const int kLooseObstacleId = 20000;   // + slot in the obstacle list
    std::vector<TrafficObstacle> trafficObstacles;
    traffic.setObstacles(&trafficObstacles);

    Minimap minimap;
    minimap.setRoads(&roads);
    // The spawn is in the park hole. A first visit that only lights 22 m
    // leaves Waverly dark; stamp the square so the map shows the walk and
    // the streets around it from the first frame.
    minimap.reveal(village.spawn(), 58.0f);
    minimap.reveal(village.fountain(), 36.0f);
    // The big map: M. It prints the whole district, so the small one next to it
    // has nothing left to hide.
    minimap.settings.fog = false;
    minimap.settings.classes = true;
    // `-autodrive`: the player's own car takes itself to the marker.
    const bool autoDrive = hasFlag(L"-autodrive");
    RouteDriver autoWheel;
    Vec3 autoFor(1e9f, 0, 1e9f);
    CityMap bigMap;
    // The cab and the buses. The cab knows the named places of the district, and
    // whatever the player has marked on the map.
    CityFleet fleet;
    Drivers     drivers;                  // who sits in the traffic: DriversTraffic.h
    DriverFeed  driverFeed;
    if (newYork) drivers.init(&roads, 0xD21Eu);
    CityService service;                  // fire, ambulance, refuse, lorries, riders; stays where it was built
    std::vector<PunctualLight> serviceLamps;
    int  busAboard = newYork && hasFlag(L"-bus") ? 1 : -1;     // the bus the player is riding
    int  cabFor = -1;                     // the fare's stop the cab was sent to
    TrainRide train;
    UnderGame underGame;                  // under: the people, the staff and the trouble of the subway
    CityRide  ride;                       // the ferry, the carousel, the helicopter...
    int   boatAboard = -1;                // which of the two the player steers
    PlayerBoat boats[2]{ PlayerBoat(PlayerBoat::Kind::Motor), PlayerBoat(PlayerBoat::Kind::Rowing) };
    BoatHelm  helm;
    BoatSea   sea;
    CityGames games;
    NyPlayMover* playThings = nullptr;    // one of the movers, like the next
    nyharbour::HarbourMover* harbour = nullptr;
    float carrierYaw = 0.0f;
    bool  wasCarried = false;
    CityScreens   nyScreens;              // the lit screens over the streets and in the windows
    int           screenDay = 0;
    float         screenHour = 0.0f;
    ShoreRides    shore;                  // the pleasure ground at the sea
    ShoreAnswer   shoreAns;
    NyShoreMover* shoreThings = nullptr;
    SpotCrowd     spotCrowd;
    bool  shorePress = false;
    float shoreCents = 0.0f;              // what is left over of a dollar
    std::vector<EventNoise> shoreNoise;
    float shoreNoiseFor = 0.0f;
    auto carried = [&] { return train.aboard() || ride.aboard() || boatAboard >= 0 || shore.busy(); };
    bool wasOnTrain = false;
    int  underTour = (int)flagValue(L"-undertour", 0.0f), underFrom = (int)flagValue(L"-underfrom", 0.0f), underFrame = 0;     // under:
    double underSpent = 0.0;              // under: for -bench
    std::vector<float> ownCycles, cardMs, streetMs;      // for -bench: M cycles of this thread a frame (nobody else's work is in it), the card's ms, the street's
    ULONG64 ownBefore = 0;
    int streetPushes = 0;
    std::vector<float> streetOwn[2], streetWall[2];      // [0] the fallen not drawn, [1] drawn: twelve frames of each in turn
    bool streetDrawn = true;
    std::vector<float> underMs;
    bool underBlur = false;               // under: the blur is off for the ride
    double nycSeconds = 0.0;              // the railway's and the boats' clock
    if (newYork && hasFlag(L"-train")) { train.train = 0; train.index = 2; }
    if (newYork && hasFlag(L"-subway")) { train.under = true; train.train = 0; train.index = 2; }
    int  wasRiding = -1;
    float ridingYaw = 0.0f;
    auto cabStops = [&]() {
        taxi.clearStops();
        Vec3 at;
        float yaw;
        if (bigMap.hasMarker() && LaneRider::kerb(roads, bigMap.marker(), at, yaw)) taxi.addStop("the marker", at, 1.6f);
        for (const NyLabel& l : nyc.labels())
            if (l.rank == 1 && taxi.stopCount() < 12 && LaneRider::kerb(roads, l.pos, at, yaw) && lengthXZ(at - l.pos) < 260.0f)
                taxi.addStop(l.text, at, 1.6f);
    };
    JobCenter jobs;
    JobBoard  board;
    Shops     shops;
    ShopMenu  shopMenu;
    Story       story;
    StoryScreen storyPage;
    Tales       tales;                    // the twelve side stories: their own notebook, on the minus key
    TaleScreen  talesPage;
    int   talesBought = -1;
    Vec3  talesTarget;
    bool  talesLed = false;
    auto  storyOpen = [&] { return storyPage.isOpen() || talesPage.isOpen(); };
    int   storyBought = -1;               // what was paid for since the story last looked
    std::vector<CityLamp> seasonLamps;
    std::vector<CityLamp> homeLamps;      // bought ones
    Vec3  storyTarget;
    bool  storyLed = false;               // the marker on the map is the story's
    bigMap.setRoads(&roads);
    bigMap.ground = Land::street;                                            // relief: the marker, the clicks and the camera follow the hill
    {
        float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f;
        for (int i = 0; i < roads.nodeCount(); ++i) {
            const Vec3 p = roads.node(i).pos;
            x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
            z0 = std::min(z0, p.z); z1 = std::max(z1, p.z);
        }
        const float rim = newYork ? 110.0f : 60.0f;
        bigMap.setBounds(x0 - rim, z0 - rim, x1 + rim, z1 + rim);
        if (newYork) for (const NyRect& r : NewYork::land()) bigMap.addArea({ r.x0, r.z0, r.x1, r.z1, MapAreaKind::Land });
        else bigMap.addArea({ x0 - 900, z0 - 900, x1 + 900, z1 + 900, MapAreaKind::Land });
        auto footprints = [&](const std::vector<CityFacade>& all) {
            for (const CityFacade& f : all) {
                if (f.upper) continue;
                const bool ew = std::fabs(f.out.x) > 0.5f;
                (void)ew;
                bigMap.addArea({ f.center.x - f.half.x, f.center.z - f.half.z, f.center.x + f.half.x, f.center.z + f.half.z,
                                 f.half.y > 17.0f ? MapAreaKind::Tall : MapAreaKind::Block });
            }
        };
        if (newYork) {
            for (const NyBlock* b : nyc.allBlocks())
                bigMap.addArea({ b->x0, b->z0, b->x1, b->z1, b->zone == NyZone::Park ? MapAreaKind::Park : MapAreaKind::Yard });
            for (const NyBlock* b : nyc.allBlocks()) footprints(b->facades);
            // A house is named over its roof, and the higher it is the sooner. What has no
            // roof - a park, the river - comes before the houses.
            std::vector<NewYork::Solid> under;
            for (const NyLabel& l : nyc.labels()) {
                float top = l.pos.y;
                nyc.solidsNear(l.pos, 3.0f, under);
                for (const NewYork::Solid& s : under) top = std::max(top, s.center.y + s.half.y);
                const bool house = l.rank > 0 && top > 6.0f;
                bigMap.addName({ l.text, Vec3(l.pos.x, house ? top : l.pos.y, l.pos.z), l.rank, house ? top : 1000.0f });
            }
        } else footprints(village.facades());
        minimap.setGround(&bigMap.areas());
    }
    if (newYork) {
        fleet.build(roads, bigMap, 3);
        service.build(roads, bigMap, &nyc.decks(), &fleet);
        fleet.parkCab(nyc.spawn() + Vec3(8, 0, 55));
        taxi.cfg.hailRadius = 1e6f;       // it comes from wherever it is
        cabStops();
        jobs.build(roads, bigMap, nyc, &fleet);
        jobs.world.setOffices(nycDetail.places);
    }

    // ---- the town on foot --------------------------------------------------
    // The second graph over the same ground (src/world/Sidewalks): a pavement
    // down each side of every road, a corner round every junction and a
    // crossing over every leg, all of it derived from the road network rather
    // than authored. It is what turns the crowd from sixteen people wandering a
    // field into sixteen pedestrians - and the crossings in it are the single
    // channel through which the traffic and the crowd know about each other.
    WalkNet walk;
    walk.build(roads);
    if (newYork) story.build(jobs.world, walk, nyc, nycDetail);
    if (newYork) tales.build(story.world, nyc, nycDetail);
    if (timesSquare) village.connectPlazas(walk);
    if (newYork && !walk.valid()) OutputDebugStringA("no pavements\n");
    traffic.setCrossings(&walk.crossings());
    Flow flow;                                               // flow: where the drivers go and what comes of it
    if (newYork) flow.init(roads, walk, 0xF10Fu, &fleet);

    // What the feet and the tyres stand on. Weather ice is still a global
    // multiplier; this is sand vs tarmac vs stone, derived from the same
    // sea / roads / pavements the rest of the world already uses.
    Ground ground;
    ground.setWater(&water);
    // The bed of the sea without the stairs: those are boxes, with edges.
    bodyWorld.onWake([&] { bodyWorld.sync(obstacles); });
    if (bodyFalls) crowd.setFallBodies(CrowdFall::make, &bodyWorld);
    bodyWorld.setGround([](void* g, float x, float z) {
        const Water* w = static_cast<const Ground*>(g)->water();
        return w ? w->bedHeight(x, z) : 0.0f;
    }, &ground);
    ground.setWalk(&walk);
    ground.setRoads(&roads);
    village.installLawns(ground);
    village.installPaths(ground);
    if (airDemo.on()) ground.addTread(airDemo.centre(airDemoFrom), airDemo.half());
    world.setGroundSurfaceFn(&Ground::surfaceCb, &ground);
    carplay.setGround(&ground);
    carplay.setWater(&water);
    // On a crate the lid is the floor, all the way to its edge.
    struct HeroFloor { Ground* g; StandOn* on; bool onLid; } heroFloor{ &ground, &standOn, false };
    const auto heroFloorCb = [](void* user, float x, float z) -> float {
        const HeroFloor* f = static_cast<const HeroFloor*>(user);
        const float h = Ground::heightCb(f->g, x, z);
        StandOn::Support s;
        // What is no higher than a stair the feet know from beside it too: the
        // last one is still up there when he has come down.
        return f->on->lidAt(x, z, s) && (f->onLid || s.y < h + 0.36f) ? std::max(h, s.y) : h;
    };
    heroMotion.setHeightQuery(heroFloorCb, &heroFloor);
    heroCarriage.setHeightQuery(&Ground::heightCb, &ground);
    heroFall.setHeightQuery(&Ground::heightCb, &ground);
    heroAir.setHeightQuery(heroFloorCb, &heroFloor);
    crowd.setHeightQuery(&Ground::heightCb, &ground);
    remotes.setHeightQuery(&Ground::heightCb, &ground);
    // On foot and at the wheel the ground may be a bridge. Each has a probe that
    // knows how high it is itself, so the road overhead is never the floor.
    StandTops nycTops;                    // of the plan, all of it flat; the street life reads it
    StandTops liftedTops;                 // relief: ... and where they are, for the player
    GroundProbe heroProbe, carProbe;
    heroProbe.ground = carProbe.ground = &ground;
    heroProbe.refY = spawnPos.y;
    if (train.aboard()) {                                    // -train, -subway: already in the car, not falling into it
        hero.setGroundHeight(train.where(0.0).y);
        hero.teleport(train.where(0.0));
        heroProbe.refY = train.where(0.0).y;
    }
    if (newYork) {
        heroProbe.decks = carProbe.decks = &nyc.decks();
        nyc.standTops(nycTops);
        if (NyRelief::on()) nyc.standTops(liftedTops, true);                                     // relief:
        heroProbe.tops = NyRelief::on() ? &liftedTops : &nycTops;
        crowd.setStep(StandTops::kStep);
        beats.cfg.cooldown = 75.0f;     // a city of its own size: less at every corner
        loco.setHeightQuery(&GroundProbe::cb, &heroProbe);
        heroCarriage.setHeightQuery(&GroundProbe::cb, &heroProbe);
        heroFall.setHeightQuery(&GroundProbe::fallen, &heroProbe);
        bodyWorld.setGround([](void* user, float x, float z) {        // under: below the street the street is not what a body lies on
            const GroundProbe& g = *static_cast<const GroundProbe*>(user);
            if (g.refY < -2.0f && g.decks) return std::min(g.height(x, z), g.refY + 0.6f);
            const Water* w = g.ground->water();
            return w ? w->bedHeight(x, z) : 0.0f;
        }, &heroProbe);
        carplay.setDecks(&carProbe);
    }
    auto looseLidY = [](void* user, float x, float z) -> float {
        LooseWorld::Support s;
        if (!static_cast<LooseWorld*>(user)->lidAt(x, z, s) || !s.ok)
            return -1.0e9f;
        return s.y;
    };
    heroFall.setLidQuery([](void* user, float x, float z) -> float {
        const HeroFloor* f = static_cast<const HeroFloor*>(user);
        StandOn::Support s;         // a car meets a falling body by itself
        return f->on->lidAt(x, z, s) && s.car < 0 ? s.y : -1.0e9f;
    }, &heroFloor);
    crowd.setLidQuery(looseLidY, &loose);
    // Getting up over hands, knees and feet (docs/body/getup.md). `-oldrise`: as it was.
    RiseWorld riseWorld;
    riseWorld.height = &Ground::heightCb;  riseWorld.heightUser = &ground;
    riseWorld.lid = looseLidY;             riseWorld.lidUser = &loose;
    riseWorld.solids = [](void* user, const Vec3& at, float r, StaticWorld& into) {
        for (const Obstacle& o : *static_cast<const std::vector<Obstacle>*>(user)) {
            const Vec3 d = o.center - at;
            if (o.half.x > 0.05f && std::fabs(d.x) < o.half.x + r && std::fabs(d.z) < o.half.z + r && std::fabs(d.y) < o.half.y + r)
                into.addBox(o.center, o.half);
        }
    };
    riseWorld.solidsUser = &obstacles;
    RiseWorld heroRiseWorld = riseWorld;        // under: he gets up where he lies, not in the street above it
    if (newYork) {
        heroRiseWorld.heightUser = &heroProbe;
        heroRiseWorld.height = [](void* user, float x, float z) {
            const GroundProbe& g = *static_cast<const GroundProbe*>(user);
            return g.refY < -2.0f ? g.height(x, z) : Ground::heightCb(const_cast<Ground*>(g.ground), x, z);
        };
    }
    const std::shared_ptr<Rise> heroRise = makeRise(heroRig, heroBody, 0x6E7u, &heroRiseWorld);
    heroRise->setQuick(true);
    const Crowd::RiseMaker riseOf = [](void* user, const Actor& a) -> std::shared_ptr<RiseHook> {
        return makeRise(a.rig, a.phys, (uint32_t)a.entity * 3571u + 11u, static_cast<const RiseWorld*>(user));
    };
    const Crowd::StepMaker stepsOf = [](void* user, const Actor& a) -> std::shared_ptr<StepHook> {
        return makeRecover(a.rig, a.phys, (uint32_t)a.entity * 2917u + 5u, static_cast<const RiseWorld*>(user));
    };
    const std::shared_ptr<Recover> heroSteps = makeRecover(heroRig, heroBody, 0x5A1u, &heroRiseWorld);
    if (!hasFlag(L"-oldrise")) { heroFall.setRise(heroRise); heroFall.setSteps(heroSteps); crowd.setRise(riseOf, &riseWorld); crowd.setSteps(stepsOf, &riseWorld); }
    carplay.car().setLidQuery(looseLidY, &loose);
    crowd.setGround(&ground);
    remotes.setGround(&ground);
    wildlife.setGround(&ground);
    traffic.setGroundFn(&Ground::heightCb, &ground);
    traffic.setGround(&ground);

    // A local fire field. Grass and dirt are fuel; asphalt is not, until a
    // tank or a grenade pours petrol on it. The window follows the body.
    FireField fires;
    trackFireWindow(fires, ground, spawnPos);

    // What the people see coming, refilled every frame: the traffic, and the
    // player's car. Exactly the mirror of the circles the traffic is handed -
    // neither module ever learns whose they are.
    std::vector<VehicleSense> streetCars;
    crowd.setCity(&walk, &roads, &streetCars);
    heroWalls.setWorld(&obstacles, &streetCars, &loose);
    crowd.populate(spawnPos, 58.0f);
    for (int i=0; i<crowd.count(); ++i) crowd.actor(i).meshVariant = i%kBodyVariants;
    for (int i = 0; i < crowd.count() && i < (int)world.capsules.size(); ++i)
        world.capsules[i].base = crowd.actor(i).pos();
    // Fill the roads before the first frame rather than letting the town populate
    // itself while the player watches.
    if (kTrafficCars > 0) traffic.prime(spawnPos);

    // A hideout under the existing low roof. The door faces the yard. Walking
    // through it is the only way in; that is what makes it an interior and
    // not just another shelter box the weather already knew about.
    if (!bigCity) installYardHideout(interiors);

    // The animals get the same two lists and the shore line, which is what
    // tells them where the gulls live and where the deer will not go.
    wildlife.setCars(&streetCars);
    wildlife.setWaterLevel(water.level());
    if (!hasFlag(L"-nowild") && !bigCity) wildlife.populate(spawnPos, 70.0f, 26.0f);

    // populate() paints once. These nests put the next bird back after a
    // car has wiped the square, without the wildlife module knowing why.
    SpawnWorld nests;
    nests.init(0x5E57u);
    if (!hasFlag(L"-nowild")) {
        SpawnSpec pigeons;
        pigeons.pos = spawnPos + Vec3(8.0f, 0.0f, 6.0f);
        pigeons.radius = 7.0f;
        pigeons.kind = (int)Species::Pigeon;
        pigeons.maxLive = 5;
        pigeons.burst = 2;
        pigeons.cooldown = 8.0f;
        pigeons.delay = 4.0f;
        pigeons.minView = 10.0f;
        pigeons.maxView = 62.0f;
        nests.add(pigeons);

        SpawnSpec gulls;
        gulls.pos = Vec3(spawnPos.x, 0.0f, 28.0f);
        gulls.radius = 10.0f;
        gulls.kind = (int)Species::Seagull;
        gulls.maxLive = 4;
        gulls.burst = 1;
        gulls.cooldown = 11.0f;
        gulls.delay = 6.0f;
        gulls.minView = 12.0f;
        gulls.maxView = 75.0f;
        if (!bigCity) nests.add(gulls);

        SpawnSpec rats;
        rats.pos = spawnPos + Vec3(-6.0f, 0.0f, -4.0f);
        rats.radius = 5.0f;
        rats.kind = (int)Species::Rat;
        rats.maxLive = 3;
        rats.burst = 1;
        rats.cooldown = 14.0f;
        rats.delay = 9.0f;
        rats.minView = 8.0f;
        rats.maxView = 45.0f;
        rats.behind = 0.35f;
        nests.add(rats);
    }

    // The player is a body in the same world the crowd already is. Entity 0
    // is ignored by the player's own gun, so this is for everybody else -
    // and for a round that has no business treating the shooter as air.
    const int kPlayerCapsule = (int)world.capsules.size();
    world.addCharacter(hero.state().pos, kPlayerEntity, 0.0f);
    {
        TestWorld::Capsule& c = world.capsules.back();
        c.height = heroBody.height;
        c.radius = std::max(kPlayerRadius, 0.22f);
        c.headFrom = 0.86f;
    }
    const int kOnlineCapsule0 = (int)world.capsules.size();
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        world.addCharacter(Vec3(0.0f, -80.0f, 0.0f), kOnlineEntity0 + i, 0.0f);
        TestWorld::Capsule& c = world.capsules.back();
        c.height = 1.80f;
        c.radius = 0.30f;
    }

    // Animals join the same trace world the crowd already lives in, so a
    // round that finds a deer is a hit rather than a hole in the air. The
    // capsules stay at the back of the list and get their feet rewritten
    // every frame, the way the crowd's already do.
    const int kAnimalCapsule0 = (int)world.capsules.size();
    for (int i = 0; i < wildlife.count(); ++i) {
        const WildAnimal& a = wildlife.at(i);
        world.addCharacter(a.body.pos(), a.body.entity, 0.0f);
        TestWorld::Capsule& c = world.capsules.back();
        c.height = std::max(a.body.bodyHeight(), 0.12f);
        c.radius = std::max(a.body.radius, 0.08f);
        c.headFrom = 0.88f;
    }

    // Asphalt with a history, kerbs with a fall to them and flags on the walks,
    // all from the same graph the drivers read. Without assets/city/roads the
    // plain street that roads.createMeshes made is drawn instead. Midtown keeps
    // that one: its drains, bollards and paving were laid out for it.
    RoadsVisual streetFloor;
    if (!bigCity && !hasFlag(L"-oldground")) {
        std::string err;
        const std::vector<RoadPaving> paving = { RoadPaving{ village.fountain(), 2 } };
        if (!streetFloor.init(gfx, roads, paving, assetRoot, err)) OutputDebugStringA((err + "\n").c_str());
    }

    // The puddles, laid out on the finished ground: gutters, pans, lawns.
    StreetWater streetWater;
    streetWater.init(&roads, &ground);
    if (!streetWater.createTexture(gfx.device())) OutputDebugStringA("street water: no texture\n");
    CarRain carRain;                        // rain: cars
    if (!carRain.init(gfx)) OutputDebugStringA(("car rain: " + gfx.lastError() + "\n").c_str());
    bool  streetWaterSettle = true;         // start as the weather has left it
    // rain: people. The street's water and the rain as people have them.
    RainLinks rainLinks{ &streetWater, &weather };
    RainWorld rainWorld;
    bindRainWorld(rainWorld, rainLinks);
    findShelterSpots(obstacles, &walk, rainWorld.spots);
    crowd.setRainWorld(&rainWorld);
    WetBody heroWet;
    float heroSlid = 0.0f, heroRoofT = 0.0f;
    bool heroRoof = false;
    WetGear wetGear;
    const bool wetRow = hasFlag(L"-wetpeople");
    if (!wetGear.create(gfx)) OutputDebugStringA("rain: no umbrellas\n");
    float streetWaterFill = hasFlag(L"-puddles") ? saturate(flagValue(L"-puddles", 1.0f)) : -1.0f;

    // The plants hang on the same wind field the rain already uses. Asphalt,
    // pavement, sheds and the parked car stay empty; reeds only take the
    // shallows. Hedges go back into the wind as leaky obstacles afterwards.
    Vegetation plants;
    plants.init(0x51A71u);
    plants.setWater(&water);
    plants.setWalk(&walk);
    for (const Prop& p : props)
        plants.addKeepOut(p.center, p.half);
    {
        const Vehicle& cv = carplay.car();
        plants.addKeepOut(cv.position(),
            Vec3(cv.spec.bodyWidth * 0.55f + 0.45f, cv.spec.bodyHeight,
                 cv.spec.bodyLength * 0.55f + 0.45f));
        plants.addKeepOut(garage.booth().center, garage.booth().half);
    }
    if (!bigCity && !hasFlag(L"-noveg")) plants.populate(spawnPos, 85.0f);
    if (!hasFlag(L"-noveg")) {
        plants.settings.maxPlants = std::max(plants.settings.maxPlants,
                                             plants.count() + (int)village.plants().size() + 8);
        for (const CityPlant& p : village.plants()) {
            PlantKind k = PlantKind::Grass;
            if (p.kind == CityPlantKind::Hedge) k = PlantKind::Hedge;
            else if (p.kind == CityPlantKind::Sapling) k = PlantKind::Sapling;
            const int i = plants.plant(k, p.pos, p.yaw, p.plantedBed);
            if (i < 0) continue;
            if (p.height > 0.0f) plants.at(i).height = p.height;
            if (p.radius > 0.0f) plants.at(i).radius = p.radius;
        }
        // A street tree in every pit the walks were laid with, where nothing
        // else already stands.
        int nth = 0;
        for (const RoadTreePit& pit : streetFloor.layout().pits) {
            ++nth;
            const auto close = [&](const Vec3& c, float r) { return lengthSq(Vec3(c.x - pit.pos.x, 0, c.z - pit.pos.z)) < sq(r); };
            bool taken = false;
            for (const PropDecor& d : StreetProps::streetDecor()) taken = taken || close(d.pos, 1.3f);
            for (const CityLamp& l : village.lamps()) taken = taken || close(l.pos, 2.2f);
            if (taken) continue;
            plants.settings.maxPlants = std::max(plants.settings.maxPlants, plants.count() + 8);
            const int i = plants.plant(PlantKind::Sapling, pit.pos, 1.7f * (float)nth, true);
            if (i < 0) continue;
            // Every fifth one was planted last year: stakes, a grille, two metres.
            plants.at(i).height = nth % 5 == 0 ? 2.2f : 4.3f + 0.35f * (float)(nth % 4);
            plants.at(i).radius = 1.05f + 0.10f * (float)(nth % 3);
        }
    }
    if (newYork && !hasFlag(L"-noveg")) {
        size_t n = 0;
        for (const NyBlock* b : nyc.allBlocks()) n += b->trees.size();
        n += nycDetail.trees.size();
        plants.settings.maxPlants = plants.count() + (int)n + 8;
        plants.settings.drawRange = 340.0f;
        auto plantAll = [&](const std::vector<NyTree>& trees) {
            for (const NyTree& t : trees) {
                const int i = plants.plant(PlantKind::Sapling, t.pos + Vec3(0, Land::streetAt(t.pos.x, t.pos.z), 0), (float)t.seed * 0.7f, true);      // relief:
                if (i < 0) continue;
                plants.at(i).height = t.height;
                plants.at(i).radius = t.radius;
                seasonTrees.push_back({ i, (uint32_t)t.seed, plants.at(i).color });
            }
        };
        for (const NyBlock* b : nyc.allBlocks()) plantAll(b->trees);
        plantAll(nycDetail.trees);
    } else
    plants.installObstacles(weather.windField());

    // rain: sky - drops ask how deep the water is, trees drip, splashes fly.
    weather.setWaterDepthFn([](void* w, float x, float z) { return ((const StreetWater*)w)->depthMM(x, z); }, &streetWater);
    for (int i = 0; i < plants.count(); ++i) {
        const Plant& t = plants.at(i);
        if (t.kind == PlantKind::Sapling && t.height > 2.5f)
            weather.addDripCrown(t.base + Vec3(0, t.height * 0.48f, 0), std::max(t.radius, t.height * 0.22f));
    }
    SplashFx splashFx;
    splashFx.init();
    splashFx.setGround(&Water::precipitationHeight, &water);
    splashFx.setWind([](void* w, const Vec3& q) { return ((const Weather*)w)->windField().velocityFast(q); }, &weather);
    const bool splashDemo = hasFlag(L"-splashdemo");
    const bool splashShoe = splashDemo && flagValue(L"-splashdemo", 1.0f) > 1.5f;
    bool splashDemoSet = false;
    Vec3 splashAt, splashDir(0, 0, 1), splashFoot;
    RainHeard rainHeard;
    if (!plants.createMeshes(gfx)) {
        MessageBoxA(win.hwnd(), "Failed to build the plant meshes", "person", MB_ICONERROR);
        return 1;
    }

    // The park, the lots and the beach as painted soil, turf, blocks and sand,
    // with grass and leaves growing out of the same masks. Midtown has paving
    // of its own from kerb to wall and keeps it. Without assets/city/ground the
    // plain meshes above stay.
    CityTerrain terrain;
    GrassField grass;
    if (!bigCity && !hasFlag(L"-oldground")) {
        terrain.setWater(&water);
        terrain.setGround(&ground);
        terrain.setPlaza(village.fountain());
        for (const Prop& p : props)
            if (p.mass <= 0.0f && !p.tread) terrain.addSolid(p.center, p.half);
        for (int i = 0; i < plants.count(); ++i) {
            const Plant& p = plants.at(i);
            if (p.kind == PlantKind::Sapling) terrain.addTree(p.base, std::max(p.radius, 0.8f), 0.16f);
        }
        std::string err;
        if (!terrain.createGpu(gfx, assetRoot + "\\city\\ground", err))
            OutputDebugStringA((err + "\n").c_str());
        else if (!hasFlag(L"-noveg")) {
            if (grass.create(gfx, terrain, err)) plants.settings.drawGrass = false;
            else OutputDebugStringA((err + "\n").c_str());
        }
    }

    NyGreen green;                                         // New York's park has its own, made with the city

    // Trees that were grown rather than built out of quads, beds of flowers and
    // reeds, where the plants above stand. Without assets/city/trees they keep
    // the look they have.
    CityTrees trees;
    if ((!bigCity || newYork) && !hasFlag(L"-oldtrees") && !hasFlag(L"-noveg")) {
        std::string err;
        trees.setWater(&water);
        trees.setTrueSize(newYork);
        if (!newYork) for (const Prop& p : props) if (p.mass <= 0.0f) trees.addWall(p.center, p.half);   // New York plants with room
        for (const RoadTreePit& pit : streetFloor.layout().pits) trees.addPit(pit.pos);
        // The trees with a number on every leaf, where the folder has them; else the older ones.
        const bool firstPack = hasFlag(L"-firsttrees");                                                     // to compare
        if ((firstPack || !trees.load(gfx, assetRoot + "\\city\\trees2", err)) && !trees.load(gfx, assetRoot + "\\city\\trees", err)) OutputDebugStringA((err + "\n").c_str());
        if (trees.ready()) seasonsRender.setTrees(&trees);
        for (const SeasonTree& k : seasonTrees) trees.setKind(k.at, treeKindOf(seasonPaint(k.seed), plants.at(k.at).height, plants.at(k.at).radius, k.seed));
    }

    ThirdPersonCamera cam;
    cam.init(hero.state());
    // The boom traces the same static boxes the rounds do. Characters are
    // ignored: clipping a shoulder is cheaper than the camera leaping off
    // every passer-by.
    // ... and `over` is the box he has just gone over: the boom does not close on
    // his back because of it until it is well behind him.
    struct CamWorld { TestWorld* w; int ignore; int over; const TrainRide* car; const double* now; } camWorld{ &world, kPlayerEntity, -1, &train, &nycSeconds };      // under: the car he rides in is a wall too
    struct VaultFloor { GroundProbe* g; StandOn* on; } vaultFloor{ &heroProbe, &standOn };
    auto vaultFloorCb = [](void* user, float x, float z) -> float {
        const VaultFloor* f = static_cast<const VaultFloor*>(user);
        float h = f->g->height(x, z);
        StandOn::Support s;
        if (f->on->lidAt(x, z, s) && s.y > h + 0.02f)
            h = s.y;
        return h;
    };
    cam.setCollider([](void* user, const Vec3& a, const Vec3& b, float& t) {
        const CamWorld* cw = static_cast<const CamWorld*>(user);
        TraceHit hit;
        const bool world_ = cw->w->trace(a, b, cw->ignore, hit) && hit.entity < 0;
        float in = world_ ? hit.t : length(b - a);
        const bool car = cw->car->walls(*cw->now, a, b, 0.0f, in);        // under:
        if (!world_ && !car) return false;
        t = in;
        return true;
    }, &camWorld);
    // On foot the boom is a ball, and people and thrown things are not walls.
    cam.setSweep([](void* user, const Vec3& a, const Vec3& b, float radius, float& t) {
        bool hit = false;
        const CamWorld* cw = static_cast<const CamWorld*>(user);
        for (const TestWorld::Box& x : cw->w->boxes)
            if (x.entity < 0 && (cw->over < 0 || &x != &cw->w->boxes[(size_t)cw->over])) hit |= ThirdPersonCamera::sweepBox(a, b, x.mn, x.mx, radius, false, t);
        hit |= cw->car->walls(*cw->now, a, b, radius, t);        // under:
        return hit;
    }, &camWorld);
    FootInput footInput;
    FootScript footScript(flagText(L"-keys"));
    const bool keyScript = footScript.on();
    float carCam[4] = { 0, 0, 0.6f, 5 };
    { std::string t = flagText(L"-carcam"); std::replace(t.begin(), t.end(), ',', ' '); std::sscanf(t.c_str(), "%f %f %f %f", &carCam[0], &carCam[1], &carCam[2], &carCam[3]); }
    const float chill = flagValue(L"-chill", 0.0f);
    if (chill != 0.0f) weather.setTemperatureBias(chill);
    const bool chaseShot = hasFlag(L"-chase");      // a scripted picture of a car through the player's own camera
    FootScript routeScript(flagText(L"-route"));

    // A car is four metres long and does sixty: it wants a longer arm and more
    // room to zoom than a person does.
    auto cameraFollowsCar = [&cam](bool inCar) {
        cam.onFoot = !inCar;
        cam.minDistance = inCar ? 3.2f : 1.4f;
        cam.maxDistance = inCar ? 14.0f : 8.0f;
        cam.focusHeight = inCar ? 1.55f : 1.34f;
        cam.bobScale    = inCar ? 0.0f  : 1.0f;
        cam.setArmLength(inCar ? 7.5f : 3.4f);
    };
    // -wreck starts the car already crashed. It goes through the same public
    // entry points a round or a grenade uses, so what it shows is what the game
    // does - it is a shortcut to the state, not a second way of reaching it.
    if (hasFlag(L"-wreck")) {
        const Vehicle& v = carplay.car();
        const Quat vq = v.rotation();
        const ChassisSpec& vs = v.spec;
        const Vec3 nose = v.position() + rotate(vq, Vec3(-0.2f * vs.bodyWidth,
                                                         -vs.cgHeight + 0.35f * vs.bodyHeight,
                                                         0.46f * vs.bodyLength));
        carplay.takeBlast(nose, 46000.0f, 1.15f);
        const VehicleDamage& dm = carplay.damage();
        for (int i = 0; i < 3; ++i) {
            const PaneGeom& pane = dm.paneGeom(GlassSideL);
            const Vec3 at = v.position() + rotate(vq, pane.center + pane.u * (0.4f * (float)(i - 1)));
            carplay.takeBullet(at, rotate(vq, pane.normal * -1.0f), 1800.0f);
        }
        carplay.takeBullet(v.position() + rotate(vq, v.wheelRestLocal(WheelRR)),
                           rotate(vq, Vec3(-1, 0, 0)), 1900.0f);
        // ... and one headlight, so that at night it drives on one beam.
        carplay.takeBullet(v.position() + rotate(vq, dm.lampGeom(LampHeadR).pos),
                           rotate(vq, Vec3(0, 0, -1)), 900.0f);
    }

    PlayerDrive driveInput;                 // the player's hands and feet at a wheel
    bool cockpitView = hasFlag(L"-cockpit");
    bool cockpitActive = false;
    CabinFilm cabinFilm(hasFlag(L"-carfilm"), flagText(L"-carfilm"), flagText(L"-carfilmall"));     // the pictures of a cabin
    if (const int k = cabinFilm.firstCar(); k >= 0 && k < (int)CarKind::Count) carplay.setKind((CarKind)(carKind = k));
    float cabinYaw = 0.f, cabinPitch = -.125f;
    // -cockpitlook <yaw>,<nod>[,<x>,<y>,<z>]: where the eyes in the cabin look, degrees, and
    // from where, metres from the driver's hip: somebody beside the driver, who sees the hands.
    Vec3 cabinFrom(0, .65f, .05f);
    bool cabinGuest = false;
    {
        float v[5] = {};
        const int n = sscanf_s(flagText(L"-cockpitlook").c_str(), "%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4]);
        if (n >= 2) { cabinYaw = v[0] * DEG2RAD; cabinPitch = v[1] * DEG2RAD; }
        if (n >= 5) { cabinFrom = Vec3(v[2], v[3], v[4]); cabinGuest = true; }
    }
    DriveCamera driveCam;                   // what the car does to the lens, the head and the pad
    Gamepad pad;                            // at the wheel; on foot only its Y, for the door
    if (cabinFilm.on() || cockpitView || hasFlag(L"-car") || hasFlag(L"-radio") || (hasFlag(L"-autodrive") && !hasFlag(L"-afoot"))) carplay.enter();
    // `-carat x,z,yawDeg[,kmh[,steer[,throttle]]]` puts the car there with
    // the driver in it, already rolling, and holds the controls so: the same
    // crash every time, for -shot and -sequence.
    float carAt[6] = { 0, 0, 0, 0, 0, 0 };
    const bool carScript = sscanf_s(flagText(L"-carat").c_str(), "%f,%f,%f,%f,%f,%f", &carAt[0], &carAt[1],
                                    &carAt[2], &carAt[3], &carAt[4], &carAt[5]) >= 3;
    if (carScript) {
        carplay.enter();
        carplay.place(Vec3(carAt[0], ground.heightAt(carAt[0], carAt[1]), carAt[1]), carAt[2] * PI / 180.0f);
        Vehicle& v = carplay.car();
        const float speed = carAt[3] / 3.6f;
        carplay.push(v.forward() * (v.spec.mass * speed), v.position());
        for (int i = 0; i < WheelCount; ++i) v.setWheelMotion(i, speed / v.tyreRadius(i), v.wheel(i).compression, 0.0f);
    }
    // Seats that are not behind the player's own wheel: benches, chairs, the cab.
    Rest rest;
    CabRide cabRide;
    rest.init(&heroRig);
    cabRide.init(&heroRig, CarKind::Hatchback, &ground);
    float cabYaw = taxiCab.yaw;
    bool seatKeysFree = false;
    auto seatUse = [&]() -> SeatUse& { return cabRide.on() ? (SeatUse&)cabRide : (SeatUse&)rest; };
    auto aboard = [&]() { return carplay.entryActive() || seatUse().holds(); };
    EntryDemo entryDemo;
    if (sscanf_s(flagText(L"-entrydemo").c_str(), "%d,%d,%d,%f,%f", &entryDemo.from, &entryDemo.view,
                 &entryDemo.kind, &entryDemo.height, &entryDemo.drive) >= 1) {
        if (entryDemo.kind >= 0 && entryDemo.kind < (int)CarKind::Count) carplay.setKind((CarKind)(carKind = entryDemo.kind));
        const Vehicle& v = carplay.car();
        const Quat q = Quat::rotY(quatYawOf(v.rotation()));
        Vec3 car = v.position(), at = entryDemo.start(car, q, v.spec.bodyWidth, v.spec.bodyLength);
        if (entryDemo.from == 5) {
            // The cab has parked too close to the driver's door.
            const Vec3 by = car - rotate(q, Vec3(0.5f * (cabSpec.bodyWidth + v.spec.bodyWidth) + 0.30f, 0.0f, 0.0f));
            taxiCab.pos = Vec3(by.x, Land::streetAt(by.x, by.z), by.z);
            taxiCab.yaw = cabYaw = quatYawOf(q);
        }
        if (entryDemo.cab()) { car = taxiCab.pos; at = car + Vec3(1.5f, 0, newYork ? -6.4f : -13.0f); }
        if (entryDemo.seat()) {
            float best = 1.0e9f;
            const Vec3 near_ = hero.state().pos;
            for (const CityFixture& f : village.fixtures()) {
                if (f.kind != (entryDemo.from == 7 ? FixtureKind::Bench : FixtureKind::Cafe) || lengthXZ(f.base - near_) > best) continue;
                best = lengthXZ(f.base - near_);
                car = f.base;
                at = f.base + f.out * (entryDemo.from == 7 ? 2.4f : -2.4f) + cross(Vec3(0, 1, 0), f.out) * (entryDemo.from == 7 ? 1.3f : 1.6f);
                entryDemo.out = f.out * (entryDemo.from == 7 ? 1.0f : -1.0f);
            }
            entryDemo.base = car;
        }
        hero.setGroundHeight(ground.heightAt(at.x, at.z));
        hero.teleport(at);
        hero.setYaw(std::atan2(car.x - at.x, car.z - at.z));
        loco.reset(hero.state());
    }
    cameraFollowsCar(carplay.driving());
    if (hasFlag(L"-radio")) dash.setStation(1);

    std::vector<Mat4> bones;

    // ---- loop --------------------------------------------------------------
    LARGE_INTEGER freq, prev;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    bool showSkeleton = hasFlag(L"-skel");
    bool showIK = hasFlag(L"-ik");
    const bool cleanView = hasFlag(L"-nohud");
    bool showMinimap = !cleanView && !hasFlag(L"-nomap");
    bool demo = walkDemo || hasFlag(L"-demo");
    std::vector<Vec3> walkTo;                     // -walkto x,z;x,z;...
    size_t walkNext = 0;
    {
        const std::string way = flagText(L"-walkto");
        for (const char* p = way.c_str(); p && *p;) {
            Vec3 at;
            if (std::sscanf(p, "%f,%f", &at.x, &at.z) != 2) break;
            walkTo.push_back(at);
            p = std::strchr(p, ';');
            if (p) ++p;
        }
    }
    float walkTime = 0;
    std::vector<float> fallCam;          // -fallcam, metres from him, along his way
    if (hasFlag(L"-fallcam")) {
        float c[6];
        if (sscanf_s(flagText(L"-fallcam").c_str(), "%f,%f,%f,%f,%f,%f", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5]) == 6) fallCam.assign(c, c + 6);
    }
    Vec3 fallEye;
    if (hasFlag(L"-wire")) gfx.setWireframe(true);
    float fpsAcc = 0.0f, fpsTimer = 0.0f;
    int   fpsFrames = 0;
    float fpsShown = 0.0f;              // last averaged rate, for the panel
    float totalTime = 0.0f;
    // `-press F@4;F@9.5`: keys that go down by themselves at those seconds.
    struct Press { int key; float at; };
    std::vector<Press> presses;
    {
        const std::string keys = flagText(L"-press");
        for (const char* p = keys.c_str(); p && *p; p = std::strchr(p, ';') ? std::strchr(p, ';') + 1 : nullptr) {
            Press k{ *p, 0.0f };
            if (std::sscanf(p + 1, "@%f", &k.at) == 1) presses.push_back(k);
        }
    }
    const float shotAt = hasFlag(L"-shot") ? flagValue(L"-shot", 2.5f) : 0.0f;
    // With -shot, optionally record every other 60 Hz tick for motion review,
    // or every n-th with `-sequence n`.
    const bool sequence = shotAt > 0 && hasFlag(L"-sequence");
    // `-bones <file>`: where every bone of the player and of the people near him is, each frame.
    FILE* poseFile = nullptr;
    if (const std::string f = flagText(L"-bones"); !f.empty()) {
        if (fopen_s(&poseFile, f.c_str(), "w") != 0) poseFile = nullptr;
        if (poseFile) {
            std::fprintf(poseFile, "t,id,x,ground,z,yaw,vx,vz,scale,airL,airR");
            for (int b = 0; b < kHumanSkinBoneCount; ++b)
                for (const char* c : { "x", "y", "z", "fx", "fy", "fz", "ux", "uy", "uz" })
                    std::fprintf(poseFile, ",%s.%s", heroRig.skel.bones[b].name.c_str(), c);
            std::fputc('\n', poseFile);
        }
    }
    const bool rtCycle = hasFlag(L"-rtcycle");
    bool signLightOff = hasFlag(L"-nosignlight");      // for pictures: signs that light nothing, as before
    int rtCycleFrame = 0;
    int shotFrame = 0;
    const int sequenceEvery = std::max(1, (int)flagValue(L"-sequence", 2.0f));
    // `-bench <frames>` times that many frames after a 120-frame warm-up,
    // writes bench.txt (avg / p95 / max ms, present to present) and quits.
    // Same fixed step and dead mouse as -shot, so every run draws the same
    // frames; pair it with -novsync and -cam. tools/parity/parity.ps1 reads it.
    const int benchFrames = hasFlag(L"-bench") ? (int)flagValue(L"-bench", 600.0f) : 0;
    int benchSeen = 0;
    // `-greencost` with it: twelve frames without the park's ground, twelve with the
    // ground alone, with grass, with everything, and round again, so what else runs on
    // the machine weighs on all alike. A little too high: without it nothing at all is
    // drawn in its place.
    const bool greenCost = hasFlag(L"-greencost");
    const int greenParts[4] = { 0, NyGreen::Ground, NyGreen::Ground | NyGreen::Grass, NyGreen::All };
    std::vector<float> greenMs[4][2];                  // card, frame
    // `-bench <n> -lightcost`: five kinds of light in turn within one run, 40 frames each, the first
    // 16 of them left out: other programs on the card weigh on all of them alike.
    const bool lightCost = benchFrames > 0 && hasFlag(L"-lightcost");
    std::vector<float> treeMs[2];                      // without, with
    std::vector<float> lightMs[5][2];                  // before, signs alone, now, rays low, rays high; card, frame
    uint64_t peakDriverUsage = 0;
    LARGE_INTEGER benchPrev = {};
    std::vector<float> benchMs;
    // Wall clock off, 60 Hz on. Automatic for -shot, since a screenshot that
    // cannot be reproduced is not evidence of anything.
    const float fixedStep = hasFlag(L"-realtime") ? 0.0f
                          : ((shotAt > 0.0f || benchFrames > 0) ? 1.0f / clampf(flagValue(L"-hz", 60.0f), 15.0f, 240.0f) : 0.0f);
    // `-front` swings the boom round to look the character in the face and
    // keeps it there. Without the flag the window still opens on that face:
    // the chase camera sits far enough back that the head is a tan block.
    const bool  faceCam = hasFlag(L"-front");

    // ---- an imported character ----------------------------------------------
    // `-person <file.glb>` loads somebody else's rigged human and stands it in
    // the scene. Scaled to this engine's metres BY HEIGHT: a model can be
    // authored at any size at all, and the one thing we can be sure of about a
    // person is how tall one is.
    GpuMesh personMesh;
    Material personMat;
    int personJoints = 0;
    ForeignSkeleton personSkel;
    BoneRemap personMap;
    std::vector<Mat4> personBones;
    bool personRetargeted = false;
    {
        const std::string personPath = flagText(L"-person");
        if (!personPath.empty()) {
            GltfSkinnedModel gm;
            std::string perr;
            if (loadGltfSkinned(personPath, gm, perr)) {
                const float want = hasFlag(L"-personheight") ? flagValue(L"-personheight", 1.82f) : 1.82f;
                const float have = gm.height();
                const float k = (have > 1e-3f) ? want / have : 1.0f;
                const Vec3 mid((gm.boundsMin.x + gm.boundsMax.x) * 0.5f, gm.boundsMin.y,
                               (gm.boundsMin.z + gm.boundsMax.z) * 0.5f);
                const Vec3 place(hasFlag(L"-personat") ? flagValue(L"-personat", 1.6f) : 1.6f, 0.0f, 0.6f);
                for (SkinVertex& v : gm.verts)
                    v.pos = Vec3((v.pos.x - mid.x) * k + place.x,
                                 (v.pos.y - mid.y) * k + place.y,
                                 (v.pos.z - mid.z) * k + place.z);
                // The joints have to take the same move the vertices did, or a
                // later retarget skins a mesh that no longer lives where the
                // inverse-bind matrices think it does.
                personSkel.joints.resize(gm.joints.size());
                for (size_t i = 0; i < gm.joints.size(); ++i) {
                    const GltfJoint& src = gm.joints[i];
                    ForeignJoint& j = personSkel.joints[i];
                    j.name = src.name;
                    j.parent = src.parent;
                    j.bindWorld = src.bindWorld;
                    j.bindLocal = src.bindLocal;
                    j.inverseBind = src.inverseBind;
                }
                Mat4 placeX;
                placeX.m[0][0] = k; placeX.m[1][1] = k; placeX.m[2][2] = k;
                placeX.m[3][0] = place.x - mid.x * k;
                placeX.m[3][1] = place.y - mid.y * k;
                placeX.m[3][2] = place.z - mid.z * k;
                transformForeignSkeleton(personSkel, placeX);
                personRetargeted = retargetToRig(personSkel, heroRig, personMap);
                personMesh = gfx.createSkinMesh(gm.verts, gm.idx);
                personMat = gm.material;
                personJoints = (int)gm.joints.size();
            } else {
                MessageBoxA(win.hwnd(), perr.c_str(), "Person", MB_ICONWARNING);
            }
        }
    }

    // ---- the player's look ----------------------------------------------------
    const bool noscan = hasFlag(L"-noscan");
    const bool useTiles = !noscan && !hasFlag(L"-classic");
    const std::string library = assetRoot + "\\materials\\";
    // `-materials <dir>` wears another bake of the tiles, to compare two of them.
    std::string tileLibrary = flagText(L"-materials");
    tileLibrary = tileLibrary.empty() ? library : tileLibrary + "\\";
    // Forge exports both residents on the same skeleton. Keep them resident
    // so a preview switches the whole mesh, including its head, in one frame.
    // `-people <dir>` wears another export of the four people, to compare two.
    std::string peopleDir = flagText(L"-people");
    if (peopleDir.empty()) peopleDir = assetRoot + "\\character";
    // `-newpeople` wears the anatomical people instead of the portrait ones on their body of ovals (docs/anatomy/game.md).
    const bool newPeople = hasFlag(L"-newpeople") && !hasFlag(L"-oldpeople");
    std::string residentDir[2];
    Soldier residents[2];
    for (int i = 0; i < 2; ++i) {
        residentDir[i] = peopleDir + (newPeople ? i ? "\\new_woman" : "\\new_man" : i ? "\\woman" : "\\man");
        const std::string& dir = residentDir[i];
        std::string err;
        ForgeLook look;
        look.mesh = "resident.mesh";
        look.bodyMaps = "body";
        look.headMaps = "head";
        if (!residents[i].load(gfx, dir, err, look))
            OutputDebugStringA((err + "\n").c_str());
    }
    // The clothes they put on. Without assets/character/wardrobe the residents
    // keep the ones baked into their mesh. `-wear cap:1,tee_crew` dresses the
    // player, `-nowardrobe` leaves the baked ones, `-wardrobe <dir>` is another export.
    Wardrobe wardrobes[2];
    Soldier streetBodies[2]; Wardrobe streetWardrobes[2];          // of the pedestrians, when the player is not on the same bodies
    Outfit outfits[2] = { defaultOutfit(false), defaultOutfit(true) };
    std::string wardrobeDir = flagText(L"-wardrobe");
    if (wardrobeDir.empty()) wardrobeDir = assetRoot + (newPeople ? "\\character\\wardrobe_new" : "\\character\\wardrobe");
    for (int i = 0; i < 2 && !hasFlag(L"-nowardrobe"); ++i) {
        const char* who = i ? "woman" : "man";
        std::string err;
        if (residents[i].valid() && !wardrobes[i].load(gfx, wardrobeDir, who, residentDir[i], err))
            OutputDebugStringA((err + "\n").c_str());
    }
    auto dress = [&](int i) {
        std::string err;
        if (wardrobes[i].valid() && wardrobes[i].worn() != outfits[i] && !wardrobes[i].wear(gfx, outfits[i], err))
            OutputDebugStringA((err + "\n").c_str());
    };
    // Hair made of strands, read when its head is first seen. `-nostrands` keeps the
    // cards; `-hairstyle`, `-haircolour` and `-beard` (none: shaved) say what is worn,
    // the clothes page (Tab) changes it. docs/anatomy/HAIR.md.
    // `-skintone <melanin>`: .1 very fair, .3 fair, .7 olive, 1.3 deep brown (Tone in forge/lib/anatomy/maps.h); the maps are .52 and .34.
    if (newPeople && hasFlag(L"-skintone")) for (int i = 0; i < 2; ++i) {
        const float more = flagValue(L"-skintone", 0.3f) - (i ? 0.34f : 0.52f); const Vec3 k(.86f, 1.13f, 1.44f);
        residents[i].tone = wardrobes[i].tone = Vec3(std::exp(-k.x * more), std::exp(-k.y * more), std::exp(-k.z * more));
    }
    HeadHair heroHair[2];
    HeadLook heroLook[2] = { HeadLook::standard(false), HeadLook::standard(true) };
    for (HeadLook& l : heroLook) {
        if (const std::string s = flagText(L"-hairstyle"); !s.empty()) l.style = s == "none" ? "" : s;
        if (const std::string s = flagText(L"-haircolour"); !s.empty()) l.colour = s;
        if (const std::string s = flagText(L"-beard"); !s.empty()) l.beard = s == "none" ? "" : s;
    }
    bool strands = !hasFlag(L"-nostrands"), hairAsked[2] = { false, false };
    auto combed = [&](int i) -> HeadHair& {
        std::string err;
        if (!hairAsked[i]) {
            hairAsked[i] = true;
            if (strands && !heroHair[i].load(gfx, residentDir[i], err)) OutputDebugStringA((err + "\n").c_str());
        }
        if (strands && !heroHair[i].styles().empty() && heroHair[i].worn() != heroLook[i] && !heroHair[i].wear(gfx, heroLook[i], err))
            OutputDebugStringA((err + "\n").c_str());
        return heroHair[i];
    };
    // Two shared pedestrians, independent of the player's current preview.
    Soldier pedestrians[2];
    for (int i = 0; i < 2; ++i) {
        ForgeLook look;
        look.crowd = true;
        const std::string dir = peopleDir + (i ? "\\ped_woman" : "\\ped_man");
        std::string err;
        if (!pedestrians[i].load(gfx, dir, err, look))
            OutputDebugStringA((err + "\n").c_str());
    }

    carplay.setFingers(residents[0].hasFingers());
    crowd.fingers = pedestrians[0].hasFingers() && pedestrians[1].hasFingers();

    // Explicit overrides keep their original scale. Baked tiles have a
    // physical period shared with Forge and preserve a character's skin tone.

    SurfaceArray wear;
    {
        struct Wear { const wchar_t* flag; Detail slice; float rate; const char* fallback; tiles::Tile tile; };
        const Wear kWear[] = {
            { L"-skin",    Detail::Skin,     6.0f, "character\\skin", tiles::skin },
            { L"-shirt",   Detail::Cloth,    2.0f, "fabric062", tiles::cloth },
            { L"-jeans",   Detail::Denim,    2.2f, "fabric077", tiles::denim },
            { L"-shoes",   Detail::Leather,  3.5f, "leather011", tiles::leather },
            { L"-hair",    Detail::Hair,     5.0f, "fabric062", tiles::hair },
        };
        const float wearScale = hasFlag(L"-weartiles") ? flagValue(L"-weartiles", 1.0f) : 1.0f;

        std::string dirs[std::size(kWear)];
        bool baked[std::size(kWear)] = {};
        bool wanted = false;
        for (int i = 0; i < (int)(sizeof(kWear) / sizeof(kWear[0])); ++i) {
            dirs[i] = flagText(kWear[i].flag);
            if (dirs[i].empty() && useTiles && isDir(tileLibrary + kWear[i].tile.name)) {
                dirs[i] = tileLibrary + kWear[i].tile.name;
                baked[i] = true;
            }
            if (dirs[i].empty() && !noscan && kWear[i].fallback[0])
                dirs[i] = assetRoot + "\\" + kWear[i].fallback;
            if (!dirs[i].empty() && isDir(dirs[i])) wanted = true;
            else dirs[i].clear();
        }

        if (wanted) {
            std::string werr;
            if (!wear.init(gfx.device(), gfx.context(), werr)) {
                MessageBoxA(win.hwnd(), werr.c_str(), "Wear", MB_ICONWARNING);
            } else {
                for (int i = 0; i < (int)(sizeof(kWear) / sizeof(kWear[0])); ++i) {
                    if (dirs[i].empty()) continue;
                    SurfaceMaps maps;
                    if (!findSurfaceMaps(dirs[i], maps, werr)) {
                        MessageBoxA(win.hwnd(), werr.c_str(), "Wear", MB_ICONWARNING);
                        continue;
                    }
                    maps.tilesPerMetre = (baked[i] ? 1.f / kWear[i].tile.metres : kWear[i].rate) * wearScale;
                    maps.modulate = baked[i];
                    maps.normalStrength = (kWear[i].slice == Detail::Skin) ? 0.55f : 1.0f;
                    if (!wear.setSlice((int)kWear[i].slice, maps, werr))
                        MessageBoxA(win.hwnd(), werr.c_str(), "Wear", MB_ICONWARNING);
                }
                wear.finish();
            }
        }
    }

    if (!noscan) {
        std::string ierr;
        const std::string irisPath = assetRoot + "\\character\\eye\\iris.png";
        if (!gfx.loadIris(irisPath, ierr))
            MessageBoxA(win.hwnd(), ierr.c_str(), "Iris", MB_ICONWARNING);
    }

    // World scans. Ground modulates so the park stays green and the walks stay
    // stone; a `-ground` flag is a replace, because that is what the flag was
    // written for (point it at asphalt and the plane IS asphalt).
    SurfaceTexture groundSurface, grassSurface, asphaltSurface, brickSurface, concreteSurface;
    SurfaceTexture woodSurface, metalSurface, paintSurface, rubberSurface;
    SurfaceTexture plasterSurface, pavingSurface, leafSurface;
    // What else a street is built of. No fallback: without the tile the wall
    // stays brick, as it was.
    SurfaceTexture brownstoneSurface, paintedSurface, castSurface, terracottaSurface;
    // New York's own, see NySkin; without the tile an older one stands in.
    SurfaceTexture terrazzoSurface, carpetSurface, linoSurface, roofingSurface, facebrickSurface, hexSurface, sandSurface, bedSurface;
    SurfaceTexture wallSurface[(int)NySkin::Count - (int)NySkin::BrickBurnt];      // the kinds of brick, stone, pavement, boards, metal and the rest, in the order of NySkin
    SurfaceTexture barkSurface, stoneSurface, windowSurface, doorSurface;
    SurfaceTexture shopSigns, wayfinding, awningSurface;
    {
        std::string serr;
        auto warn = [&](const std::string& e) {
            if (!e.empty()) MessageBoxA(win.hwnd(), e.c_str(), "Surface", MB_ICONWARNING);
        };
        // New York and its hundred tiles at full size do not fit into a card of six gigabytes.
        const bool smallCard = newYork && (hasFlag(L"-smallcard") || gfx.device()->memoryStats().localCapacity < (7ull << 30));
        auto loadTile = [&](SurfaceTexture& tex, tiles::Tile spec, bool modulate, bool panel = false, bool pale = false, bool soft = false) {
            if (!useTiles) return false;
            const std::string dir = tileLibrary + spec.name;
            if (!isDir(dir)) return false;
            SurfaceMaps m;
            if (findSurfaceMaps(dir, m, serr)) {
                m.tilesPerMetre = 1.f / spec.metres;
                m.modulate = modulate;
                m.fitBox = panel;
                m.weathering = !panel;
                m.pale = pale;
                m.soft = soft || smallCard;
                m.packed = !hasFlag(L"-rawtiles");
                m.deep = spec.deep; m.across = spec.across; m.rows = spec.rows;
                if (tex.load(gfx.device(), gfx.context(), m, serr)) return true;
            }
            OutputDebugStringA((serr + "\n").c_str());
            return false;
        };
        auto fallback = [&](SurfaceTexture& tex, const char* folder, float rate, bool modulate = true, bool paint = false) {
            const std::string dir = assetRoot + "\\" + folder;
            if (!noscan && isDir(dir) && !loadScan(gfx, tex, dir, rate, modulate, serr, paint, paint))
                warn(serr);
        };

        const std::string groundFlag = flagText(L"-ground");
        if (!groundFlag.empty()) {
            SurfaceMaps maps;
            if (findSurfaceMaps(groundFlag, maps, serr)) {
                maps.tilesPerMetre = hasFlag(L"-groundtiles") ? flagValue(L"-groundtiles", 1.0f) : 1.0f;
                if (!groundSurface.load(gfx.device(), gfx.context(), maps, serr))
                    warn(serr);
            } else {
                warn(serr);
            }
        } else {
            if (!loadTile(groundSurface, tiles::soil, false)) fallback(groundSurface, "ground037", .18f);
        }
        if (!loadTile(grassSurface, tiles::lawn, false)) fallback(grassSurface, "grass001", .22f);
        if (!loadTile(asphaltSurface, tiles::asphalt, false)) fallback(asphaltSurface, "asphalt031", .50f, false);
        if (!loadTile(brickSurface, tiles::brick, true)) fallback(brickSurface, "bricks092", .70f);
        if (!loadTile(concreteSurface, tiles::pavement, true)) fallback(concreteSurface, "concrete034", .90f);
        if (!loadTile(woodSurface, tiles::wood, true)) fallback(woodSurface, "wood048", .55f);
        if (!loadTile(metalSurface, tiles::iron, true)) fallback(metalSurface, "metal032", 2.f);
        if (bigCity) {
            loadTile(brownstoneSurface, tiles::brownstone, true, false, newYork);
            loadTile(paintedSurface, tiles::brickpaint, true);
            loadTile(castSurface, tiles::concrete, true);
            loadTile(terracottaSurface, tiles::glazedtile, true, false, newYork);
        }
        if (newYork) {
            loadTile(terrazzoSurface, tiles::terrazzo, true, false, true);
            loadTile(carpetSurface, tiles::carpet, true, false, true);
            loadTile(linoSurface, tiles::linoleum, true, false, true);
            loadTile(roofingSurface, tiles::roofing, true);
            loadTile(facebrickSurface, tiles::facebrick, true);
            loadTile(hexSurface, tiles::hexes, true);
            loadTile(sandSurface, tiles::sand, true, false, true);
            loadTile(bedSurface, tiles::soil, true, false, true);        // dug over: as dark as the bed says
            const tiles::Tile kinds[] = { tiles::brickburnt, tiles::brickorange, tiles::brickwhite, tiles::brickiron, tiles::brickroman,
                                          tiles::flamed, tiles::redgranite, tiles::rockface, tiles::marble, tiles::travertine,
                                          tiles::terracotta, tiles::boardmarked, tiles::pebbled,
                                          tiles::walkold, tiles::walkdark, tiles::bluestone,
                                          tiles::clapboard, tiles::shingles, tiles::vinyl, tiles::planks, tiles::staves,
                                          tiles::ironwork, tiles::patina, tiles::bronze, tiles::spangled, tiles::zincsheet, tiles::treadplate,
                                          tiles::kerbstone, tiles::silverroof, tiles::ballast, tiles::stucco, tiles::cinderblock, tiles::hoarding,
                                          tiles::awningcloth, tiles::enamel, tiles::signboard, tiles::sheetlino, tiles::herringbone,
                                          tiles::pressedtin, tiles::dropceiling, tiles::hexmosaic,
                                          tiles::varnished, tiles::softwood, tiles::brushedsteel, tiles::chrome, tiles::goldleaf, tiles::paper, tiles::linen, tiles::hide,
                                          tiles::roofshingle, tiles::brickpave, tiles::moulded,
                                          tiles::steelpaint, tiles::wallpaint, tiles::stripepaper, tiles::damask, tiles::rustplate, tiles::velvet,
                                          tiles::slateroof, tiles::piertimber, tiles::roadslab, tiles::wetsand,
                                          tiles::setts, tiles::rollgate,
                                          tiles::screed, tiles::blackmarble, tiles::greenmarble, tiles::quarrytile, tiles::figurecarpet,
                                          tiles::brightcopper, tiles::blackrubber, tiles::wicker, tiles::wainscot, tiles::dressedstone, tiles::brushpaint,
                                          tiles::floorstrip, tiles::rugfield, tiles::baize, tiles::slateboard, tiles::burlap,
                                          tiles::sienamarble, tiles::rosemarble, tiles::plysheet, tiles::tarpaulin,
                                          tiles::woods, tiles::rivetplate, tiles::quiltsteel, tiles::blackbag, tiles::plaza, tiles::gravel, tiles::corrugated };
            static_assert(sizeof(kinds) / sizeof(kinds[0]) == sizeof(wallSurface) / sizeof(wallSurface[0]), "one tile for each kind from BrickBurnt on");
            // A tile is divided by its brightness, not by its hue: brown boards under brown paint come out orange.
            // These are painted in their own colour by the city, so the tile keeps the hue of pale stone only.
            auto paintedTrue = [](NySkin s) {
                switch (s) {
                case NySkin::Varnished: case NySkin::Softwood: case NySkin::Herringbone: case NySkin::FloorStrip: case NySkin::PlySheet:
                case NySkin::Burlap: case NySkin::Wicker: case NySkin::GoldLeaf: case NySkin::BrightCopper: case NySkin::Rust: case NySkin::QuarryTile:
                case NySkin::GreenMarble: case NySkin::SienaMarble: case NySkin::RoseMarble: case NySkin::Woods: case NySkin::Bronze:
                case NySkin::WallPaint: return true;           // a white wall in a room is a warm white
                default: return false;
                }
            };
            // What has no fine detail to lose.
            auto smooth = [](NySkin s) {
                switch (s) {
                case NySkin::WallPaint: case NySkin::Screed: case NySkin::RoadSlab: case NySkin::WetSand: case NySkin::SilverRoof: case NySkin::Marble:
                case NySkin::BlackMarble: case NySkin::GreenMarble: case NySkin::SienaMarble: case NySkin::RoseMarble: case NySkin::BoardConcrete: return true;
                default: return false;
                }
            };
            for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i) {
                const NySkin s = (NySkin)((size_t)NySkin::BrickBurnt + i);
                loadTile(wallSurface[i], kinds[i], true, false, paintedTrue(s), smooth(s));
            }
        }
        if (!loadTile(plasterSurface, tiles::plaster, true)) fallback(plasterSurface, "plaster001", .18f);
        if (!loadTile(pavingSurface, tiles::plaza, false)) fallback(pavingSurface, "pavingstones070", .85f);
        if (!loadTile(leafSurface, tiles::foliage, true)) fallback(leafSurface, "leaf001", 1.85f);
        if (!loadTile(barkSurface, tiles::bark, true)) fallback(barkSurface, "bark001", 2.20f);
        if (!loadTile(stoneSurface, tiles::stone, true)) fallback(stoneSurface, "rock023", .28f);
        if (!bigCity || !loadTile(windowSurface, tiles::storefront, false, true))
            loadTile(windowSurface, tiles::window, false, true);
        if (bigCity) {
            auto loadSigns = [&](SurfaceTexture& tex, const char* file) {
                SurfaceMaps maps;
                maps.albedo = library + "screens\\" + file;
                maps.tilesPerMetre = -1;
                if (!tex.load(gfx.device(),gfx.context(),maps,serr))
                    OutputDebugStringA((serr+"\n").c_str());
            };
            loadSigns(shopSigns, "storefronts.png");
            loadSigns(wayfinding, "wayfinding.png");
        }
        loadTile(doorSurface, tiles::door, false, true);
        loadTile(awningSurface, newYork ? tiles::awningcloth : tiles::awning, true);
        fallback(paintSurface, "paintedmetal012", .70f, false, true);
        fallback(rubberSurface, "rubber004", 2.2f);
        if (paintSurface.valid()) paintSurface.setNormalStrength(1.80f);
    }

    carplay.setSurfaces(paintSurface.valid()  ? &paintSurface  : nullptr,
                        rubberSurface.valid() ? &rubberSurface : nullptr,
                        metalSurface.valid()  ? &metalSurface  : nullptr);
    traffic.setSurfaces(paintSurface.valid()  ? &paintSurface  : nullptr,
                        rubberSurface.valid() ? &rubberSurface : nullptr);
    roads.setAsphaltSurface(asphaltSurface.valid() ? &asphaltSurface : nullptr);
    roads.setSidewalkSurface(concreteSurface.valid() ? &concreteSurface : nullptr);
    leafSurface.setFoliage(true);
    plants.setLeafSurface(leafSurface.valid() ? &leafSurface : nullptr);
    plants.setBarkSurface(barkSurface.valid() ? &barkSurface : nullptr);

    TimesScreens screens;
    std::string screenError;
    if (!screens.create(gfx, village, assetRoot, screenError))
        OutputDebugStringA((screenError+"\n").c_str());
    // Houses with real windows in place of the Village's boxes; the boxes stay
    // what a car and a bullet hit. Without assets/city/facades CityRender goes
    // on drawing its own, and Midtown's towers are its business either way.
    Facades houses;
    if (!bigCity && !hasFlag(L"-oldhouses")) {
        houses.build(village);
        if (!houses.createGpu(gfx, assetRoot)) OutputDebugStringA((houses.lastError() + "\n").c_str());
    }
    CityRender cityRender;
    if (!cityRender.create(gfx, village, newYork ? nyc.posts() : lamps, stoneSurface, windowSurface, doorSurface,
                           woodSurface, metalSurface, shopSigns, wayfinding,
                           houses.valid() ? &houses : nullptr, &awningSurface)) {
        // Keep the original geometry visible if the static buffers failed to upload.
        for (Prop& p : props) p.batched = false;
    }
    for (size_t i = 0; i < village.boxes().size(); ++i)
        if (houses.replaces((int)i)) props[(size_t)yardN + i].batched = true;
    // Painted models for the boxes that are street furniture (tools/city_props
    // makes the set). Without it every one of them stays the box it was.
    StreetProps streetProps;
    {
        std::string err;
        if (streetProps.load(gfx, assetRoot + "\\city\\props", err)) {
            streetProps.classify(props);
            if (!bigCity)
                for (const PropDecor& d : StreetProps::streetDecor())
                    streetProps.addDecor(d.model, d.pos, d.yaw, d.scale);
        } else OutputDebugStringA((err + "\n").c_str());
    }
    // A barrier that has been hit but is still standing leans the way it was
    // pushed - a fence post at fifteen degrees reads as damaged from across the
    // street where a health bar reads as nothing.
    auto propWorld = [&](const Prop& p) {
        if (p.breakable < 0) return p.world;
        const Breakable& b = barriers.at(p.breakable);
        if (b.lean <= 0.001f) return p.world;
        // Lift it so its base is on the origin, tip it over, then put the base
        // back where it was: it leans, it does not sink into the ground or
        // hover above it.
        return matScale(p.half * 2.0f) * matTranslate(Vec3(0.0f, p.half.y, 0.0f)) *
               matFromQuatPos(Quat::axisAngle(b.leanAxis, b.lean), p.center - Vec3(0.0f, p.half.y, 0.0f));
    };
    NewYorkRender nycRender;
    NyUnderRender underRender;           // under: the subway, only the piece one is in
    NyFleetRender fleetRender;
    NyWagonRender wagonRender;
    std::vector<std::unique_ptr<NyMover>> nycMovers;
    size_t planMovers = 0;                // relief:
    JobProps* jobProps = nullptr;         // one of them
    TaleProps*  talesProps = nullptr;
    StoryProps* storyProps = nullptr;     // and another
    Folk      folk;                       // everybody indoors, on platforms and in the park
    Folk      street;                     // and on the pavements
    CityEvents       events;              // fairs, parades, fires, whatever today brings
    CityEventsDraw   eventsDraw;
    Minds            minds;               // what the walkers are about
    MindsStage       mindStage;
    SoulCity         soulCity;            // minds: who they are, all day and every day
    SoulTalk         soulTalk;            // minds: ... and what they say
    SoulCrowd        soulCrowd;           // minds: ... together
    SoulJudge        soulJudge;           // minds: ... and about him
    const std::string gatherWant = flagText(L"-gather");
    bool             gatherDone = gatherWant.empty();
    float            meetAt = hasFlag(L"-meet") ? flagValue(L"-meet", 5.0f) : 0.0f;
    int              meetPick = 0;
    if (const std::string m = flagText(L"-meet"); m.find(',') != std::string::npos) meetPick = std::atoi(m.c_str() + m.find(',') + 1);
    std::vector<MindCar>   mindCarList;
    std::vector<MindBus>   mindBusList;
    std::vector<MindSight> mindSights;
    std::vector<MindKeep>  mindKeepList;
    std::vector<MindBid>   mindBidList;
    CityPolice       police;
    CityPoliceDraw   policeDraw;
    WagonRiders      wagonRiders;          // people on motorcycles, bicycles, carriages
    std::vector<FolkFace>  mouths;         // whose mouth moves: FolkSpeech.h
    std::vector<FolkVoice> voices;
    Incidents        incidents;
    IncidentsThings* incidentThings = nullptr;
    std::vector<int> shutNow;
    EventScene       townScene;           // the events, the police and the incidents in one, as drawn
    StreetHud        streetHud;
    bool             streetPress = false, stolenCar = false;
    int              streetChoice = -1;
    uint32_t         plate = 1;
    std::vector<PolicePasser>  policePeople;
    std::vector<PolicePatrol>  policeCars;
    std::vector<PoliceTraffic> policeRoad;
    // What the player has done. In New York the town's police find out who knows of it.
    auto crime = [&](Crime c, const Vec3& where, const Witness* ears, int n, float severity = 1.0f) {
        if (!newYork) { wanted.report(c, where, ears, n, severity); return; }
        auto act = [&](PoliceAct a, float hard) { soulCity.did(a, where, hard); police.act(a, where, hard); };      // minds: first who saw it, then who rings
        switch (c) {
        case Crime::Discharge: act(PoliceAct::Shot, severity); break;
        case Crime::Assault:   act(PoliceAct::Assault, severity); break;
        case Crime::Murder:    act(PoliceAct::Murder, severity); break;
        case Crime::Property:  act(severity > 1.0f ? PoliceAct::Blast : PoliceAct::Damage, 1.0f); break;
        case Crime::Reckless:  act(std::fabs(carplay.car().speedKmh()) > 29.0f ? PoliceAct::HitAndRun : PoliceAct::Bump, severity); break;
        default: break;                                      // an officer: hurt() has said so
        }
    };
    CityAnimals      animals;
    NyAnimals*       animalThings = nullptr;
    WindBlown*       blown = nullptr;
    std::vector<AnimalThreat>   animalNear;
    std::vector<ParticleVertex> eventPuffs, scenePuffs;
    // The small things of every day at the walls and kerbs: stalls, workmen, players, quarrels.
    StreetScenes     scenes;
    StreetScenesDraw scenesDraw;
    SceneFeed        sceneFeed;
    std::vector<EventSolid> solidNow;
    std::vector<EventSpot>      animalSpots;
    bool eventPress = false, animalPress = false, snowDay = false;
    StandIns  standIns;
    Townsfolk     town;
    // What the people on the pavements say and how they take what happens round them.
    Chatter       chat;
    ChatterWay    chatWay;
    ChatterBody   chatBody;
    ChatterScreen chatScreen;
    // Who they are: a character, a mood, a memory of him (Psyche), over what Chatter wants said.
    Psyche                 psyche;
    PsycheBody             psycheHands;
    std::vector<PsyPerson> psycheWho;
    std::vector<ChatOrder> streetOrders;
    std::string            psycheSaved, driversSaved;
    auto streetHeard = [&](ChatWhat w, const Vec3& pos, float size, bool player) {
        chat.happened(w, pos, size, player);
        psyche.happened((PsyWhat)(int)w, pos, size, player);
        if (w == ChatWhat::Shot) drivers.bang(pos, size, player);
        if (w == ChatWhat::Crash && !player) soulCity.seen(SoulTale::Crash, pos, 0.2f + 0.6f * size);        // minds:
    };
    std::vector<ChatPerson> chatFolk;
    PhoneFacts    chatFacts;
    std::string   chatSaved;
    auto onPavement = [&](const Vec3& p) {
        for (const NyBlock& b : nyc.blocks()) if (p.x > b.px0 && p.x < b.px1 && p.z > b.pz0 && p.z < b.pz1) return true;
        return false;
    };
    bool          talkKey = false;
    float         chatFactsIn = 0.0f;
    bool          aimingNow = false;
    uint32_t      bangHeard = 0;
    float         scareAt = hasFlag(L"-scare") ? flagValue(L"-scare", 3.0f) : -1.0f;       // a shot beside the player, for a picture

    std::vector<std::vector<int>> nycMoverIds;
    if (newYork) {
        NyTiles t;
        auto use = [](const SurfaceTexture& s) { return s.valid() ? &s : nullptr; };
        t.skin[(int)NySkin::Brick]    = use(brickSurface);
        t.skin[(int)NySkin::Stone]    = use(stoneSurface);
        t.skin[(int)NySkin::Plaster]  = use(plasterSurface);
        t.skin[(int)NySkin::Metal]    = use(metalSurface);
        t.skin[(int)NySkin::Wood]     = use(woodSurface);
        t.skin[(int)NySkin::Pavement] = use(concreteSurface);
        t.skin[(int)NySkin::Asphalt]  = use(asphaltSurface);
        t.skin[(int)NySkin::Grass]    = use(grassSurface);
        t.skin[(int)NySkin::Terrazzo]   = use(terrazzoSurface);
        t.skin[(int)NySkin::Carpet]     = use(carpetSurface);
        t.skin[(int)NySkin::Lino]       = use(linoSurface);
        t.skin[(int)NySkin::WallTile]   = use(terracottaSurface);
        t.skin[(int)NySkin::Roofing]    = use(roofingSurface);
        t.skin[(int)NySkin::Brownstone] = use(brownstoneSurface);
        t.skin[(int)NySkin::FaceBrick]  = facebrickSurface.valid() ? &facebrickSurface : use(paintedSurface);
        t.skin[(int)NySkin::Hexes]      = use(hexSurface);
        t.skin[(int)NySkin::Sand]       = use(sandSurface);
        t.skin[(int)NySkin::Soil]       = use(bedSurface);
        for (int s = (int)NySkin::BrickBurnt; s < (int)NySkin::Count; ++s) t.skin[s] = use(wallSurface[s - (int)NySkin::BrickBurnt]);
        for (int s = 0; s < (int)NySkin::Count; ++s) if (!t.skin[s]) t.skin[s] = t.skin[(int)nyBase((NySkin)s)];
        t.skin[(int)NySkin::Metal] = t.skin[(int)NySkin::SteelPaint];      // plain metal in New York is steel under paint
        t.city = CityTiles{ &stoneSurface, &windowSurface, &doorSurface, &woodSurface,
                            &metalSurface, &shopSigns, &wayfinding };
        folk.survey(nyc, nycDetail, nycTops);              // while the parts still have their geometry
        street.surveyStreets(nyc, nycTops, walk, roads);
        if (!hasFlag(L"-aimless")) {
            minds.init(nyc, roads, walk, nycTops, nycDetail, &fleet);
            mindStage.init(&minds, &nycTops);
            street.stage = &mindStage;
        }
        events.init(nyc, roads, nycTops, &nycDetail);
        seasons.park(SeasonCarSnow::kerbs(curb));
        seasons.init(nyc, roads, nycDetail, nycTops);
        seasonsLife.cars = &carSnow;
        seasonsLife.init(seasons, nyc, roads, nycTops, &nycDetail);
        seasonsRender.create(t);
        towersIn.init(t);  // towers:
        police.init(nyc, roads, nycTops, &nycDetail, walk);
        incidents.init(nyc, roads, nycTops, &nycDetail, walk);
        trade->init(&incidents.ground(), &nycDetail);              // trade:
        shops.quotes = &trade->town.shelves;
        scenes.init(nyc, roads, &nycDetail);
        animals.init(nyc, roads, nycTops, &nycDetail);
        street.reach = 125.0f; street.farOff = 85.0f;
        underGame.init(nyc, nycDetail);                    // under:
        folk.noSubway = true;                              // under: its riders are people now
        underRender.setTiles(t);                           // under:
        underRender.take(nycDetail);                       // under: the subway draws itself
        for (NyPlace& p : nycDetail.places) {              // relief: counters and seats, once all who plan on the flat have read them
            p.pos = NyRelief::lifted(p.pos);
            p.to = NyRelief::lifted(p.to);
        }
        if (hasFlag(L"-nodirt")) nycRender.dirt = 0.0f;
        else if (hasFlag(L"-dirt")) nycRender.dirt = flagValue(L"-dirt", 1.0f);
        if (!nycDetail.greens.empty() && !hasFlag(L"-oldground")) {      // the park's ground, grown
            std::string why;
            green.patient = hasFlag(L"-shot");
            if (green.create(gfx, nyc, nycDetail, assetRoot + "\\city\\ground", !hasFlag(L"-noveg"), why)) nyc.hideLawn(green.lawn());
            if (!why.empty()) OutputDebugStringA((why + "\n").c_str());
        }
        if (!nycRender.create(gfx, nyc, roads, t, nycDetail)) {
            MessageBoxA(win.hwnd(), "Failed to build the New York meshes", "person", MB_ICONERROR);
            return 1;
        }
        if (!hasFlag(L"-flatmap")) {
            if (overlay.view.create(gfx, nycRender, nyc, roads, nycDetail.trees)) { overlay.map = &bigMap; bigMap.setModel(true); }
            else std::fprintf(stderr, "city map: %s\n", overlay.view.lastError().c_str());
        }
        if (std::string why; !nyScreens.init(gfx, nySignScreens(), why)) std::fprintf(stderr, "city screens: %s\n", why.c_str());
        fleetRender.create(gfx, nycRender, fleet);
        if (!wagonRender.create(gfx, nycRender)) std::fprintf(stderr, "service vehicles have no meshes\n");
        nycMovers = makeNyMovers();
        planMovers = nycMovers.size();                                                        // relief: they stand where the plan has them
        for (NyModel& m : nycMovers[1]->models) m.part.lit = true;       // the subway
        {
            auto things = makeNyShore();
            shoreThings = things.get();
            nycMovers.push_back(std::move(things));
        }
        nycMovers.push_back(nysub::makeNyUnderWorks());    // under: the moving stairs
        nycMovers.push_back(nysub::makeNyUnderBoards());   // under: what comes next
        nycMovers.push_back(nysub::makeNyUnderToday());    // under: water, a shut stair
        nycMovers.push_back(nysub::makeNyUnderBehind());   // under: the signal room's lamps, the shed
        for (int i = 0; i < nysub::stationCount(); ++i) {  // under: every station on the map, by its stairs
            const nysub::Station& t = nysub::stationAt(i);
            if (!t.stops() || UnderWays::root(i) != i) continue;
            Vec3 at; int n = 0;
            for (const nysub::Stair& q : nysub::allStairs()) if (UnderWays::root(q.station) == i) { at += q.mouth; ++n; }
            if (n) bigMap.addPlace({ t.name, at * (1.0f / (float)n), 'S' });
        }
        nycMovers.push_back(std::make_unique<JobProps>());
        jobProps = static_cast<JobProps*>(nycMovers.back().get());
        {
            auto things = makeNyPlay();
            playThings = things.get();
            nycMovers.push_back(std::move(things));
        }
        for (auto& m : nycMovers)
            if (auto* h = dynamic_cast<nyharbour::HarbourMover*>(m.get())) harbour = h;
        if (harbour) sea.measure(*harbour);          // while it still has its meshes
        sea.init(nyc, nycTops, water);
        games.init(nycDetail.solids, &water, &nycTops);
        nycMovers.push_back(std::make_unique<StoryProps>());
        storyProps = static_cast<StoryProps*>(nycMovers.back().get());
        nycMovers.push_back(std::make_unique<TaleProps>());
        talesProps = static_cast<TaleProps*>(nycMovers.back().get());
        // Everybody but the player and the old crowd is dressed from here.
        if (!hasFlag(L"-plainfolk")) {
            town.build(rig);
            if (town.init(gfx)) folk.town = street.town = standIns.town = eventsDraw.town = scenesDraw.town = seasonsDraw.town = policeDraw.town = wagonRiders.town = carFolk.town = &town;
            // `-oldfolk`: the tailor's figures, as they were before there were people (docs/forge/STREET_PEOPLE.md).
            if (!hasFlag(L"-oldfolk")) {
                StreetPeople::Lent lent; std::string err;
                // The street stands on the anatomical bodies whatever the player wears; their own copy only when the player has not got them on.
                lent.wardrobeDir = newPeople ? wardrobeDir : assetRoot + "\\character\\wardrobe_new";
                for (int i = 0; i < 2; ++i) {
                    lent.resident[i] = newPeople ? residentDir[i] : peopleDir + (i ? "\\new_woman" : "\\new_man");
                    if (!newPeople) {
                        ForgeLook look; look.bodyMaps.clear(); look.packed = true;      // the skin of the body comes with the wardrobe
                        if (!streetBodies[i].load(gfx, lent.resident[i], err, look) || !streetWardrobes[i].load(gfx, lent.wardrobeDir, i ? "woman" : "man", lent.resident[i], err, i ? &streetWardrobes[0] : wardrobes[0].valid() ? &wardrobes[0] : nullptr, true)) OutputDebugStringA((err + "\n").c_str());
                    }
                    lent.head[i] = newPeople ? &residents[i] : &streetBodies[i]; lent.wardrobe[i] = newPeople ? &wardrobes[i] : &streetWardrobes[i];
                }
                if (!town.dress(gfx, rig, lent, err)) OutputDebugStringA((err + "\n").c_str());
            }
        }
        standIns.init(rig);
        folk.init(rig);
        nycMovers.push_back(folk.makeProps());
        street.init(rig);
        chatWay.init(nyc, roads, bigMap);
        chat.init(0xC4A7u, &chatWay);
        chatBody.init(rig, nycTops);
        chatBody.findDoors(nyc);
        psyche.init(0x5E1Fu);
        psycheHands.init(rig);
        nycMovers.push_back(street.makeProps());
        if (street.stage) nycMovers.push_back(mindStage.makeThings());
        nycMovers.push_back(pages->makeFurniture());
        eventsDraw.init(rig);
        eventsDraw.makeMovers(nycMovers);
        seasonsDraw.init(rig);
        seasonsDraw.makeMovers(nycMovers);
        scenesDraw.init(rig);
        scenesDraw.makeMovers(nycMovers);
        policeDraw.init(rig);
        wagonRiders.init(rig);
        carFolk.init(rig);
        eventsDraw.someone = wagonRiders.someone();
        policeDraw.makeMovers(nycMovers);
        nycMovers.push_back(std::make_unique<IncidentsThings>());
        incidentThings = static_cast<IncidentsThings*>(nycMovers.back().get());
        nycMovers.push_back(std::make_unique<NyTradeThings>());      // trade:
        tradeThings = static_cast<NyTradeThings*>(nycMovers.back().get());
        nycMovers.push_back(std::make_unique<NyAnimals>());
        animalThings = static_cast<NyAnimals*>(nycMovers.back().get());
        nycMovers.push_back(std::make_unique<WindBlown>());
        blown = static_cast<WindBlown*>(nycMovers.back().get());
        blown->init(nyc, nycTops);
        for (auto& m : nycMovers) {
            std::vector<int> ids;
            for (NyModel& part : m->models) ids.push_back(nycRender.addModel(gfx, std::move(part.part)));
            nycMoverIds.push_back(std::move(ids));
        }
    }
    auto startleAll = [&](const Vec3& p, float radius, float strength) {
        wildlife.startle(p, radius, strength);
        if (newYork) animals.alarm(p, radius);
        if (strength > sceneFeed.alarm) { sceneFeed.danger = p; sceneFeed.alarm = strength; }
    };
    // `-event kind[,which]` holds one here and now, and puts the player beside it.
    if (int k = 0, which = 0; newYork && std::sscanf(flagText(L"-event").c_str(), "%d,%d", &k, &which) >= 1 && k >= 0 && k < kCityEventKinds) {
        const float hour = hasFlag(L"-hour") ? flagValue(L"-hour", 12.0f) : 12.0f;
        if (events.force((CityEventKind)k, hour - 0.4f, which)) {        // well under way: `-hour` stops the clock
            const EventSite& s = events.site(events.today().front());
            const Vec3 at = s.crowd.empty() ? s.at : s.crowd.front().at;
            std::fprintf(stderr, "event %s at %s %.1f %.1f yaw %.2f, player %.1f %.1f\n", cityEventInfo(s.kind).name, s.name, s.at.x, s.at.z, s.yaw, at.x, at.z);
            hero.setGroundHeight(at.y);
            hero.teleport(at);
        }
    }
    // `-incident key` and `-policescene name` begin one beside the player.
    TradeTour tradeTour; tradeTour.start(flagText(L"-tradetour"));            // trade: see TradeTour.h
    std::string tradeWant = flagText(L"-tradedemo");                 // trade: -tradedemo 1,21,1003: these are his
    std::string incidentWant = flagText(L"-incident"), policeWant = flagText(L"-policescene");
    // The solid boxes around a point, moved into the pool when it has gone far
    // enough for the last lot to be running out.
    Vec3 poolAt(1e9f, 0, 1e9f);
    std::vector<NewYork::Solid> poolNear;
    // street things: what a car knocks down (docs/physics/STREET.md). `slotThing` is
    // which of them a slot of the pool holds: the car meets those through StreetHit.
    StreetGame streetGame;
    GroundProbe streetProbe = carProbe;
    std::vector<int> slotThing((size_t)poolSlots, -1);
    const bool streetFalls = newYork && !carplay.crash() && !hasFlag(L"-nostreetphys");
    if (streetFalls) {
        streetGame.init(nyc, roads, nycDetail, nycRender, cityRender, metalSurface.valid() ? &metalSurface : nullptr, &GroundProbe::cb, &streetProbe);
        streetGame.onChange = [&](int thing, bool down) {
            if (!down) { poolAt = Vec3(1e9f, 0, 1e9f); return; }
            const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
            for (size_t i = 0; i < slotThing.size(); ++i) {
                if (slotThing[i] != thing) continue;
                const size_t k = (size_t)poolBase + i;
                obstacles[k] = Obstacle{ nowhere, Vec3() };
                world.boxes[k].mn = world.boxes[k].mx = nowhere;
            }
        };
    }
    std::vector<StreetHit::Wall> streetWalls;
    auto refreshPool = [&](const Vec3& at) {
        if (!newYork || lengthXZ(at - poolAt) < 14.0f) return;
        poolAt = at;
        nyc.solidsNear(at - Vec3(0, Land::streetAt(at.x, at.z), 0), nyc.cfg.solidLoad, poolNear);
        NyRelief::lift(poolNear);                                                                // relief:
        // The player's furniture before all else: it is what they stand among.
        if (pages)
            for (const NewYork::Solid& s : pages->solids())
                if (length(s.center - at) < nyc.cfg.solidLoad) poolNear.insert(poolNear.begin(), s);
        curb.solidsNear(at, 45.0f, curbSolids);
        towersIn.solids(at, poolNear);  // towers:
        poolNear.insert(poolNear.begin(), curbSolids.begin(), curbSolids.end());
        for (const NewYork::Solid& s : seasons.solids()) if (lengthXZ(s.center - at) < 45.0f) poolNear.insert(poolNear.begin(), s);
        const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
        if (streetFalls) {
            poolNear.erase(std::remove_if(poolNear.begin(), poolNear.end(), [&](const NewYork::Solid& s) { return s.thing && streetGame.hit().down(s.center); }), poolNear.end());
            streetWalls.clear();
            for (const NewYork::Solid& s : poolNear)
                if (!s.thing && !s.rail && (int)streetWalls.size() < StreetHit::kWalls) streetWalls.push_back({ s.center, s.half });
            streetGame.hit().setWalls(streetWalls);
        }
        for (int i = 0; i < poolSlots - kEventSlots; ++i) {          // the last are the events'
            const size_t k = (size_t)(poolBase + i);
            const bool have = i < (int)poolNear.size();
            const NewYork::Solid s = have ? poolNear[(size_t)i]
                                          : NewYork::Solid{ nowhere, Vec3(), Surface::Stone, false };
            obstacles[k] = Obstacle{ s.center, s.half, s.deck };
            // The car rides decks and is held by rails; Decks knows both exactly.
            slotThing[(size_t)i] = streetFalls && have && s.thing ? streetGame.hit().find(s.center) : -1;
            carBlocks[k] = s.deck || s.rail || slotThing[(size_t)i] >= 0 ? SolidBox{ nowhere, Vec3() } : SolidBox{ s.center, s.half };
            world.boxes[k].mn = s.center - s.half;
            world.boxes[k].mx = s.center + s.half;
            world.boxes[k].surface = s.surface;
        }
        nav.init(at - Vec3(180, 0, 180), 2.0f, 180, 180);
        for (const Obstacle& o : obstacles) {
            const Vec3 c = o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0);          // relief: over the street it stands on
            if (c.y - o.half.y < 1.8f) nav.stampSolid(c, o.half, 0.40f);
        }
    };
    // towers: -tower which,storey[,room] begins inside one.
    if (int tw = 0, ts = 0, tr = -1; newYork && std::sscanf(flagText(L"-tower").c_str(), "%d,%d,%d", &tw, &ts, &tr) >= 2) {
        Vec3 at; float yaw = 0.0f;
        if (towersIn.visit(tw, ts, tr, at, yaw)) {
            hero.setGroundHeight(at.y); hero.teleport(at); hero.setYaw(yaw); heroProbe.refY = at.y;
            cam.setOrbit(yaw, 0.12f); cam.snap(hero.state());
        }
    }
    // `-knockdemo <kind>[,<km/h>[,<aside m>[,<view>[,<which place>]]]][;<another>...]`: the car runs at the nearest
    // one with a clear way, then at the next, `-knockfor` seconds each. Kinds: world/StreetKinds.cpp.
    // View 0 from the side, 1 from behind the car.
    // `away` and `back` in the list: off 250 m and home again. What each cost goes to stderr.
    std::vector<std::string> knocks;
    if (streetFalls)
        for (std::string all = flagText(L"-knockdemo"); !all.empty();) {
            const size_t end = std::min(all.find(';'), all.size());
            knocks.push_back(all.substr(0, end));
            all.erase(0, std::min(end + 1, all.size()));
        }
    size_t knockAt = 0;
    float knockLeft = 0.0f, knockMs = 0.0f, knockWorst = 0.0f, knockTook = 0.0f, knockV0 = 0.0f, knockLow = 0.0f;
    int knockFrames = 0;
    Vec3 knockSpot, knockWay, knockEye, knockLook;
    auto knockTold = [&] {
        if (knockFrames)
            std::fprintf(stderr, "knock %s: %.1f km/h, the street took %.1f, lowest %.1f, now %.1f; down %d, lying parts %d, physics %.2f ms a frame, worst %.2f\n", knocks[knockAt - 1].c_str(),
                         knockV0 * 3.6f, knockTook * 3.6f, knockLow * 3.6f, lengthXZ(carplay.car().velocity()) * 3.6f, streetGame.hit().stats().down, (int)streetGame.hit().pieces().size(), knockMs / (float)knockFrames, knockWorst);
    };
    auto nextKnock = [&] {
        knockTold();
        if (knockAt >= knocks.size()) { knockLeft = 1e9f; return; }
        knockLeft = flagValue(L"-knockfor", 2.6f);
        knockMs = knockWorst = knockTook = 0.0f; knockFrames = 0;
        char kind[24] = "hydrant";
        float kmh = 50.0f, aside = 0.0f; int view = 0, pick = 0;
        sscanf_s(knocks[knockAt++].c_str(), "%23[^,],%f,%f,%d,%d", kind, (unsigned)sizeof kind, &kmh, &aside, &view, &pick);
        // `away` and `back`: off to the far end of the district and home again, with all that lies left lying.
        if (!std::strcmp(kind, "away") || !std::strcmp(kind, "back")) {
            const bool off = kind[0] == 'a' && kind[1] == 'w';
            const Vec3 to = off ? knockSpot + Vec3(0, 0, knockSpot.z > 0 ? -250.0f : 250.0f) : knockSpot + knockWay * 30.0f;
            carplay.place(Vec3(to.x, ground.heightAt(to.x, to.z), to.z), 0.0f);
            cam.setFixedView(off ? to + Vec3(6, 3, 0) : knockEye, off ? to : knockLook, 0.0f);
            hero.teleport(to);
            gfx.postfx().resetHistory();
            poolAt = Vec3(1e9f, 0, 1e9f);
            refreshPool(to);
            std::fprintf(stderr, "knock %s: down %d, lying parts %d\n", kind, streetGame.hit().stats().down, (int)streetGame.hit().pieces().size());
            return;
        }
        streetGame.reset();
        Vec3 foot, way, out;
        std::vector<Vec3> kerb;
        for (size_t i = 0; i < curb.places().size(); ++i) if (curb.planned((int)i, 0, flagValue(L"-hour", 14.0f)).here) kerb.push_back(curb.places()[i].at);
        if (!streetGame.stage(streetKindOf(kind), spawnPos, nyc, kerb, pick, foot, way, out)) { std::fprintf(stderr, "knock %s: none with a clear way\n", kind); return; }
        const float speed = kmh / 3.6f, run = std::min(9.0f, 4.0f + 0.4f * speed);
        knockV0 = knockLow = speed;
        const Vec3 r(way.z, 0, -way.x), at = foot - way * (run + 2.4f) + r * aside;
        carplay.enter();
        carplay.repair();
        carplay.place(Vec3(at.x, ground.heightAt(at.x, at.z), at.z), std::atan2(way.x, way.z));
        Vehicle& v = carplay.car();
        carplay.push(v.forward() * (v.spec.mass * speed), v.position());
        for (int i = 0; i < WheelCount; ++i) v.setWheelMotion(i, speed / v.tyreRadius(i), v.wheel(i).compression, 0.0f);
        knockSpot = foot; knockWay = way;
        knockEye = view == 0 ? foot + out * 8.5f + way * 5.0f + Vec3(0, 2.3f, 0) : at - way * 5.5f + r * 1.2f + Vec3(0, 2.6f, 0);
        knockLook = view == 0 ? foot + way * 3.0f + Vec3(0, 1.3f, 0) : foot + way * 6.0f + Vec3(0, 0.8f, 0);
        cam.setFixedView(knockEye, knockLook, 0.0f);
        hero.teleport(at);
        gfx.postfx().resetHistory();
        poolAt = Vec3(1e9f, 0, 1e9f);
        refreshPool(foot);
        std::fprintf(stderr, "knock %s: at %.1f, %.1f\n", kind, foot.x, foot.z);
    };
    if (!knocks.empty()) nextKnock(); else refreshPool(spawnPos);
    // The stalls, stages and lorries of an event come and go, so theirs are set every frame.
    auto placeEventSolids = [&] {
        solidNow.clear();
        for (const auto* some : { &std::as_const(townScene).solids, &scenes.solids(), &underGame.solids() })
            for (const EventSolid& s : *some) if (lengthXZ(s.centre - hero.state().pos) < 60.0f) solidNow.push_back(s);
        std::sort(solidNow.begin(), solidNow.end(), [&](const EventSolid& a, const EventSolid& b) {
            return lengthXZ(a.centre - hero.state().pos) - length(a.half) < lengthXZ(b.centre - hero.state().pos) - length(b.half); });
        const auto& all = solidNow;
        size_t next = 0;
        for (int i = 0; i < kEventSlots; ++i) {

            const bool have = next < all.size();
            const Vec3 c = have ? all[next].centre : Vec3(0, -1000, 0), h = have ? all[next].half : Vec3();
            next += have;
            const size_t k = (size_t)(poolBase + poolSlots - kEventSlots + i);
            obstacles[k] = Obstacle{ c, h, false };
            carBlocks[k] = SolidBox{ c, h };
            world.boxes[k].mn = c - h; world.boxes[k].mx = c + h; world.boxes[k].surface = Surface::Wood;
        }
    };
    bool nycFirst = true;
    if (newYork) {
        police.tuning = PoliceTuning();
        cam.farPlane = nyc.cfg.farPlane;
        cam.nearMax = 0.20f;
    }

    // ---- optional imported model -------------------------------------------
    // `-model thing.gltf` drops a glTF into the scene at the origin. Static
    // geometry only - see Gltf.h for why a skinned character is a separate job.
    struct ImportedPart { GpuMesh mesh; Material mat; Vec3 tint; };
    std::vector<ImportedPart> imported;
    Vec3  modelCentre(0, 0, 0);
    float modelReach = 3.0f;      // how far back the camera has to stand
    {
        const std::string modelPath = flagText(L"-model");
        if (!modelPath.empty()) {
            GltfModel gm;
            std::string gerr;
            if (loadGltf(modelPath, gm, gerr)) {
                for (GltfPart& gp : gm.parts) {
                    ImportedPart ip;
                    ip.mesh = gfx.createSimpleMesh(gp.verts, gp.idx);
                    ip.mat  = gp.material;
                    ip.tint = Vec3(1, 1, 1);
                    if (ip.mesh.indexCount) imported.push_back(ip);
                }
                modelCentre = (gm.boundsMin + gm.boundsMax) * 0.5f;
                const Vec3 ext = gm.size();
                // Far enough back that the widest axis fits across the frame,
                // with a margin. Fitting it exactly puts the outermost sphere
                // half in the lens distortion at the edge.
                const float wide = std::max(ext.x, std::max(ext.y, ext.z));
                modelReach = clampf(wide * 0.95f + 0.6f, 1.4f, 8.0f);
            } else {
                MessageBoxA(win.hwnd(), gerr.c_str(), "glTF", MB_ICONWARNING);
            }
        }
    }
    // `-front <metres>` pulls the boom in and lifts the focus to the head, which
    // is the only way to judge millimetre features like a lid or a lash line:
    // at the normal arm length a whole face is ninety pixels.
    float faceDist = faceCam ? flagValue(L"-front", 0.0f) : 0.0f;
    // `-turn <degrees>` swings that shot round the head. A feature placed on a
    // curved surface - a brow on the ridge, a lid on the eyeball - looks right
    // head on whether or not it is actually ON the surface; only an oblique
    // view shows it floating.
    float faceTurn = hasFlag(L"-turn") ? flagValue(L"-turn", 0.0f) * PI / 180.0f : 0.0f;
    // `-turns 0,90,180:3,30:.6:22`: with -front and -shot, one picture after another in a
    // single run, each "degrees[:metres[:hour]]"; what is left out stays as it was.
    std::vector<std::array<float, 3>> faceTurns;
    { std::stringstream all(flagText(L"-turns")); std::string one; while (std::getline(all, one, ',')) { std::array<float, 3> t = { 0, -1, -1 }; sscanf_s(one.c_str(), "%f:%f:%f", &t[0], &t[1], &t[2]); faceTurns.push_back(t); } }
    size_t faceTurnAt = 0;
    // `-inspect` points the camera at whatever `-model` loaded, instead of at
    // the character. A reference chart is no use if the thing standing in front
    // of it is the thing in focus.
    const bool inspect = hasFlag(L"-inspect");
    // `-cam ex,ey,ez,tx,ty,tz[,fovDeg]` puts the lens at a fixed eye looking at
    // a fixed target, whatever the player does. With -shot it is how the same
    // house corner or fountain is photographed before and after a change.
    // Several views, split by ';', are photographed one after another by a
    // single -shot run: loading is most of what a photograph costs. A view may
    // end in @H for its own hour, which holds until the next one says otherwise.
    const bool serviceCam = hasFlag(L"-servicecam");
    // `-folkcam`: a view is "ahead,aside,eye,look,which,0[,fov]" metres before a walker on the pavement, the
    // which-th from the player, and goes along with them. With 1 in place of the 0: before somebody who has the floor.
    const bool folkCam = hasFlag(L"-folkcam");
    size_t folkCamView = (size_t)-1; uint32_t folkCamKey = 0;
    // `-ridercam`: "ahead,aside,eye,look,which,kind[,fov]" metres from a car of the traffic, and along with it:
    // kind 0 any, 1 a cab, 2 a van or a lorry, 3 a bus, 4 anything but these,
    // 10 and up a working vehicle, 10 + WagonKind, one at its work if there is one. The same one for every view of that kind.
    const bool riderCam = hasFlag(L"-ridercam");
    std::map<int, uint32_t> riderCamOf;
    std::vector<float> riderMs;                    // for `-ridercost`: finding and posing them, one a frame
    size_t riderMost = 0;
    std::vector<std::string> camViews;
    {
        std::string all = flagText(L"-cam");
        for (size_t at = 0; at <= all.size() && !all.empty();) {
            const size_t end = std::min(all.find(';', at), all.size());
            camViews.push_back(all.substr(at, end - at));
            at = end + 1;
        }
    }
    size_t camViewAt = 0;
    const Vec3  cam0Feet = spawnPos;
    const float cam0Yaw  = spawnYaw;
    float  nextShot = 0.0f, viewHour = -1.0f;
    auto applyCamView = [&](std::string camText) {
        const bool heroView = !camText.empty() && camText[0] == '~';
        if (heroView) camText.erase(0, 1);
        // "...#high": this view with that ray tracing preset, so one run shows them side by side.
        if (const size_t h = camText.find('#'); h != std::string::npos) {
            const std::string name = camText.substr(h + 1);
            const int p = rtPresetFromName(std::wstring(name.begin(), name.end()).c_str());
            if (p >= 0) applyRtPreset((RtPreset)p, gfx.rays());
            camText.erase(h);
        }
        if (const size_t h = camText.find('@'); h != std::string::npos)
            viewHour = clampf((float)std::atof(camText.c_str() + h + 1), 0.0f, 23.99f);
        float c[7] = { 0, 0, 0, 0, 0, 0, 0 };
        const int got = camText.empty() ? 0
            : sscanf_s(camText.c_str(), "%f,%f,%f,%f,%f,%f,%f",
                          &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6]);
        if (got < 6) return;
        Vec3 eye(c[0], c[1], c[2]), at(c[3], c[4], c[5]);
        // "~x,y,z,tx,ty,tz": metres from the hero's feet, z out of the chest, so
        // a face is photographed from the same side wherever the city put them.
        if (heroView) {
            const Quat q = Quat::rotY(cam0Yaw);
            eye = cam0Feet + rotate(q, eye);
            at  = cam0Feet + rotate(q, at);
        }
        cam.setFixedView(eye, at, got >= 7 ? c[6] * PI / 180.0f : 0.0f);
    };
    if (!camViews.empty()) applyCamView(camViews[0]);
    // `-bikedemo`: a motorcycle by itself, game/BikeDemo.h. Its world, its
    // camera, and further down one line each for the update, the draw and the light.
    Vec3 bikeFrom = spawnPos;
    float bikeYaw = spawnYaw;
    if (float x = 0, z = 0, deg = 0; sscanf_s(flagText(L"-bikeat").c_str(), "%f,%f,%f", &x, &z, &deg) == 3) { bikeFrom = Vec3(x, 0, z); bikeYaw = deg * DEG2RAD; }
    BikeDemo bikeDemo(flagText(L"-bikedemo"), bikeFrom, bikeYaw);
    bikeDemo.setWorld(&Ground::heightCb, &ground, &carBlocks);
    bikeDemo.showPoints(hasFlag(L"-bikepoints"));
    auto bikeStep = [&](float dt) {
        if (!bikeDemo.on()) return;
        bikeDemo.update(dt);
        Vec3 eye, at; float fov;
        bikeDemo.view(eye, at, fov);
        if (camViews.empty()) cam.setFixedView(eye, at, fov);
    };
    auto drawBikes = [&](bool depth) {
        if (!bikeDemo.on()) return;
        bikeDemo.draw(gfx, depth);
        Vec3 p; float yaw, spin;
        if (bikeDemo.car(p, yaw, spin))
            traffic.drawCar(gfx, depth, cam.position(), CarKind::Hatchback, p + Vec3(0, cabSpec.cgHeight, 0), yaw, 0, spin, Vec3(.32f, .34f, .36f));
    };
    auto applyTurn = [&](const std::array<float, 3>& t) { faceTurn = t[0] * PI / 180.0f; if (t[1] > 0) faceDist = t[1]; if (t[2] >= 0) viewHour = t[2]; };
    if (!faceTurns.empty()) applyTurn(faceTurns[0]);
    bool showPortrait = (hasFlag(L"-portrait") || hasFlag(L"-expressions")) && !walkDemo && !faceCam && !inspect && !cam.fixedView();
    const bool expressionDemo = hasFlag(L"-expressions");
    bool portraitSnapped = false;
    float savedDofRange = 9.0f;
    float savedDofCoc = 0.009f;
    bool  savedDof = true;
    int shotIndex = 0;
    // Several runs side by side, each with names of its own.
    const std::string shotAs = hasFlag(L"-shotas") ? flagText(L"-shotas") : "shot";
    const float shotFrom = flagValue(L"-shotfrom", 0.0f);
    const bool  shotFast = sequence && hasFlag(L"-shotfast");

    // Hours. Fixed by default so a screenshot is reproducible; N runs the clock.
    float timeOfDay = startHour >= 0.0f ? startHour : hasFlag(L"-night") ? 21.5f : 15.0f;
    // `-hour H` photographs any other time of day.
    if (const std::string h = flagText(L"-hour"); !h.empty())
        timeOfDay = clampf((float)std::atof(h.c_str()), 0.0f, 23.99f);
    if (viewHour >= 0.0f) timeOfDay = viewHour;
    // towers: -towertour file: a line for each picture: name tower storey room hour seconds turn [fire|cut|stuck|bell|page].
    struct TowerStop { char name[40] = "", bad[12] = "", where[32] = "-1"; int tower = 0, storey = 0; float hour = 12, wait = 3, turn = 0; };
    std::vector<TowerStop> towerTour;
    size_t towerStop = 0;
    float towerLeft = 4.0f;
    if (FILE* tour = nullptr; newYork && fopen_s(&tour, flagText(L"-towertour").c_str(), "r") == 0 && tour) {
        char row[200];
        while (std::fgets(row, 200, tour)) {
            TowerStop q;
            if (sscanf_s(row, "%39s %d %d %31s %f %f %f %11s", q.name, 40u, &q.tower, &q.storey, q.where, 32u, &q.hour, &q.wait, &q.turn, q.bad, 12u) >= 6) towerTour.push_back(q);
        }
        std::fclose(tour);
    }
    auto towerGoTo = [&](const TowerStop& q) {
        Vec3 at; float yaw = 0.0f;
        timeOfDay = q.hour;
        towersIn.alarm().quiet(); towersIn.folk().clear(); towersIn.access().calm();
        int storey = q.storey, room = std::atoi(q.where);
        std::string name = q.where;                              // a name has _ for its spaces
        std::replace(name.begin(), name.end(), '_', ' ');
        if (!std::isdigit((unsigned char)name[0]) && name[0] != '-' && !towersIn.named(q.tower, storey, name, room)) return;
        if (!towersIn.visit(q.tower, storey, room, at, yaw)) return;
        yaw += q.turn * DEG2RAD;
        hero.setGroundHeight(at.y); hero.teleport(at); hero.setYaw(yaw); heroProbe.refY = at.y;
        poolAt = Vec3(1e9f, 0, 1e9f);
        cam.setOrbit(yaw, 0.12f); cam.snap(hero.state()); gfx.postfx().resetHistory();
        towerLeft = q.wait;
    };
    // The preset first, so that a single switch can still be taken off it.
    wchar_t quality[16] = {};
    if (flagText(L"-quality", quality, 16)) applyQuality(gfx, qualityFromName(quality));
    // Ray tracing: -rt off|low|high. -rtfx picks effects one by one, for
    // measuring: any of sun,lamps,ao,gi,refl. -rtview 1..5 shows what rays see.
    {
        wchar_t text[64] = {};
        if (flagText(L"-rt", text, 64)) {
            const int p = rtPresetFromName(text);
            if (p >= 0) applyRtPreset((RtPreset)p, gfx.rays());
        }
        if (flagText(L"-rtfx", text, 64)) {
            RtSettings& s = gfx.rays();
            s = RtSettings();
            s.sun = wcsstr(text, L"sun") != nullptr; s.lamps = wcsstr(text, L"lamps") != nullptr;
            s.bounce = wcsstr(text, L"gi") != nullptr; s.ambient = s.bounce || wcsstr(text, L"ao") != nullptr;
            s.reflections = wcsstr(text, L"refl") != nullptr;
        }
        if (hasFlag(L"-rtview")) gfx.rays().view = (int)flagValue(L"-rtview", 1.0f);
        if (gfx.rays().any() && !gfx.raysAvailable())
            printf("ray tracing: this graphics card has no ray queries, drawing without\n");
    }
    if (hasFlag(L"-nodof")) gfx.post().dof = false;
    if (hasFlag(L"-nolamphaze")) gfx.lampHaze = false;
    // Keep the next block in focus during play. Leave close-up modes alone.
    if (!villageDemo && !showPortrait && !faceCam && !inspect) {
        gfx.post().focusRange = 54.f;
        gfx.post().maxCoc = .0010f;
    }
    if (loaded) {
        WorldSave sav = savedGame;
        for (int i = 0; i < 2; ++i) heroLivings[i].skin.setTan(sav.tan[i]);
        for (int i = 0; i < 2 && !sav.wear.empty(); ++i) {
            const std::string who = i ? "woman " : "man ";
            Outfit o = defaultOutfit(i == 1); bool any = false;
            for (const std::string& w : sav.wear)
                if (w.compare(0, who.size(), who) == 0) any |= readOutfitLine(w.c_str() + who.size(), o);
            if (any) outfits[i] = o;
            for (const std::string& w : sav.wear) if (w.compare(0, who.size() + 5, who + "hair ") == 0) heroLook[i].read(w.substr(who.size() + 5));
        }
        if (sav.timesSquare == timesSquare && sav.newYork == newYork) {
            // relief: saved before there was a hill, or in the flat city: up onto it.
            if (newYork && sav.feet.y > -0.6f && Land::floorAt(sav.feet.x, sav.feet.z) - sav.feet.y > 0.3f) sav.feet.y += Land::floorAt(sav.feet.x, sav.feet.z);
            refreshPool(sav.feet);
            heroProbe.refY = sav.feet.y;
            carProbe.refY = sav.carPos.y;
            if (!hasFlag(L"-woman") && !hasFlag(L"-man")) woman = sav.woman;
            for (int i = 0; i < 2; ++i) if (!sav.body[i].empty()) heroFits[i].read(sav.body[i]);
            fitWorn = -1;                // told of below, on the first frame
            hero.init(sav.feet, sav.yaw);
            hero.applyPhysique(heroBody);
            interiors.snap(sav.feet);
            heroFall.reset();
            heroParts.mend();
            swimmer.reset();
            jumper.reset();
            heroVault.reset();
            heroWall.reset();
            heroMotion.reset();
            heroAir.reset();
            fists.reset();
            loco.reset(hero.state());
            talk.loadDemo(sav.feet);
            timeOfDay = sav.clockHours;
            if (sav.weather >= 0 && sav.weather < (int)WeatherKind::Count)
                { weather.forceKind((WeatherKind)sav.weather); streetWaterSettle = true; }
            weather.setWindDirection(sav.windDirDeg);
            for (TuneSet& p : carplay.parts) p = TuneSet();
            for (const std::string& p : sav.parts) {
                char* rest = nullptr;
                const long k = std::strtol(p.c_str(), &rest, 10);
                if (k >= 0 && k < (long)CarKind::Count) carplay.parts[k].read(rest);
            }
            if (sav.carKind >= 0 && sav.carKind < (int)CarKind::Count)
                carplay.setKind((CarKind)sav.carKind);
            carplay.place(Vec3(sav.carPos.x, newYork ? carProbe.height(sav.carPos.x, sav.carPos.z) : 0.0f, sav.carPos.z), sav.carYaw);
            rest.reset();
            cabRide.reset();
            if (carplay.driving() && !sav.driving)
                hero.teleport(carplay.putOut());
            else if (!carplay.driving() && sav.driving)
                carplay.enter();
            cameraFollowsCar(carplay.driving());
            weaponDrawn = sav.weapon > 0;
            if (weaponDrawn) {
                const int idx = sav.weapon - 1;
                if (idx >= 0 && idx < (int)catalogue.size()) {
                    curWeapon = idx;
                    gun.init(&catalogue[curWeapon], kPlayerEntity, 0xA11CEu + idx);
                    gun.equip();
                    if (sav.reserve > gun.reserve())
                        gun.giveAmmo(sav.reserve - gun.reserve());
                }
            }
            heroHealth = sav.health;
            heroWounds.reset();
            cam.init(hero.state());
            gfx.postfx().resetHistory();
        }
    }
    // Hours per real second while the clock runs. A whole day in sixteen
    // minutes by default; the dev panel drags it from a crawl to a blur.
    float clockSpeed = 1.0f / 40.0f;
    // Only so a screenshot can be taken twice and subtracted. There is no
    // reason to run without them otherwise.
    if (hasFlag(L"-nopoint")) gfx.setPointShadows(false);
    if (hasFlag(L"-notaa")) gfx.post().taa = false;
    // Off only for measuring: with vsync on, every configuration reads 60 fps
    // and the cost of a change is invisible.
    bool vsync = !hasFlag(L"-novsync");
    bool  runClock  = false;

    // What the dev panel is allowed to reach. The pointers are set once; the
    // panel writes through them, so a value changed on screen and the same
    // value changed with its old hotkey are the same value.
    DevBindings devBind;
    devBind.dirt = newYork ? &nycRender.dirt : nullptr;
    devBind.weather      = &weather;
    devBind.water        = &water;
    devBind.gfx          = &gfx;
    devBind.timeOfDay    = &timeOfDay;
    devBind.runClock     = &runClock;
    devBind.clockSpeed   = &clockSpeed;
    devBind.showSkeleton = &showSkeleton;
    devBind.showIK       = &showIK;
    devBind.demo         = &demo;

    bool wasAiming = false;          // the mouse is slower down the sights
    bool resumeCapture = false;      // take the mouse back once its buttons are up

    // Opening the panel hands it the mouse; closing it gives the mouse back to
    // the camera. Both have to happen together, so neither key path does it
    // by hand.
    auto showDevPanel = [&](bool on) {
        devpanel.setVisible(on);
        win.setClickToCapture(!on);
        win.setMouseCaptured(!on);
    };

    // Preview changes the displayed skin only. Cancel returns to the same
    // character, camera angle, zoom and mouse mode the player had on entry.
    if (!flagText(L"-wear").empty()) outfits[woman] = outfitFromList(flagText(L"-wear").c_str());
    bool selecting = false, previewWoman = woman;
    Dresser dresser;
    Outfit outfitsBefore[2];
    dresser.row = clampf(flagValue(L"-wearslot", 0.0f), 0.0f, (float)WS_COUNT);
    ThirdPersonCamera gameCamera;
    auto showSelection = [&](bool on) {
        if (on) {
            if (devpanel.visible() || carplay.driving() || aboard()) return;
            previewWoman = woman;
            outfitsBefore[0] = outfits[0]; outfitsBefore[1] = outfits[1];
            dresser.open();
            gameCamera = cam;
            cam.clearFixedView();
            cam.minDistance = 0.45f;
            cam.focusHeight = 0.99f;
            cam.focusLift = cam.frameShift = cam.bobScale = 0.0f;
            cam.fovOverride = 0.88f;
            cam.setArmLength(2.65f);
            cam.init(hero.state());
            cam.lockOrbit(hero.state().yaw + PI - 0.42f, 0.06f);
            cam.snap(hero.state());
            resumeCapture = win.mouseCaptured();
            win.setMouseCaptured(false);
            fists.reset();
        } else {
            cam = gameCamera;
            cam.snap(hero.state());
        }
        selecting = on;
        win.setClickToCapture(!on);
        gfx.postfx().resetHistory();
    };

    // The map takes the mouse the way the panel does.
    auto showBigMap = [&](bool on) {
        if (on) bigMap.open(carplay.driving() ? carplay.car().position() : hero.state().pos);
        else { bigMap.close(); gfx.postfx().resetHistory(); }
        win.setClickToCapture(!on);
        win.setMouseCaptured(!on);
    };
    if (hasFlag(L"-map")) showBigMap(true);
    // -mapview x,z,pixels a metre,yaw,pitch;...: the map from there, a picture each with -shot
    std::string mapViews = flagText(L"-mapview");
    auto nextMapView = [&] {
        float x, z, zoom, yaw, pitch;
        const bool good = std::sscanf(mapViews.c_str(), "%f,%f,%f,%f,%f", &x, &z, &zoom, &yaw, &pitch) == 5;
        const size_t end = mapViews.find(';');
        mapViews = end == std::string::npos ? std::string() : mapViews.substr(end + 1);
        if (!good) return false;
        if (!bigMap.isOpen()) showBigMap(true);
        bigMap.look(Vec3(x, 0, z), zoom, yaw * DEG2RAD, pitch * DEG2RAD);
        return true;
    };
    nextMapView();

    // ---- the menu, the slots, the journal ----------------------------------
    PauseMenu menu;
    Journal   journal;
    Hints     hints;
    const char* districtName = newYork ? "New York" : timesSquare ? "Times Square" : "Washington Square";
    menu.settings = &settings;
    menu.slots = &slots;
    menu.journal = &journal;
    {
        std::vector<JournalPlace> places;
        if (newYork)
            for (const NyLabel& l : nyc.labels())
                places.push_back({ l.text, l.pos, l.rank, std::strcmp(l.text, "East River") == 0 ? 260.0f : 0.0f });
        journal.setDistrict(districtName, places);
        // A second name on one spot would be found twice.
        if (const std::string* t = savedExtra.find("journal")) journal.fromText(*t);
        if (const std::string* t = savedExtra.find("hints")) hints.fromText(*t);
        std::string error;
        if (const std::string* t = savedExtra.find("jobs"); t && newYork) jobs.load(*t, error);
        if (fromSlot && slots.slot(slotAsked).kind != SaveKind::Old) fate.setCash(savedExtra.money);
    }
    menu.snapshot = [&](WorldSave& sav, SlotExtra& x) {
        sav.feet = hero.state().pos;
        sav.yaw = hero.state().yaw;
        sav.clockHours = timeOfDay;
        sav.weather = (int)weather.kind();
        sav.windDirDeg = weather.windDirection();
        sav.carKind = (int)carplay.kind();
        sav.carPos = carplay.car().position();
        sav.carYaw = quatYawOf(carplay.car().rotation());
        sav.driving = carplay.driving();
        for (int i = 0; i < (int)CarKind::Count; ++i)
            if (!carplay.parts[i].owned.stock()) sav.parts.push_back(std::to_string(i) + "  " + carplay.parts[i].text());
        sav.woman = woman;
        for (int i = 0; i < 2; ++i) sav.body[i] = heroFits[i].text();
        for (int i = 0; i < 2; ++i)
            for (int r = 0; r < kSkinRegions && (heroLivings[i].born || heroLivings[i].skin.tanKnown()); ++r) sav.tan[i][r] = heroLivings[i].skin.tan(r);
        for (int i = 0; i < 2; ++i)
            for (const std::string& l : outfitLines(outfits[i])) sav.wear.push_back((i ? "woman " : "man ") + l);
        for (int i = 0; i < 2; ++i) sav.wear.push_back((i ? "woman hair " : "man hair ") + heroLook[i].line());
        sav.timesSquare = timesSquare;
        sav.newYork = newYork;
        sav.weapon = weaponDrawn ? (curWeapon + 1) : 0;
        sav.mag = gun.ammoInMag();
        sav.reserve = gun.reserve();
        sav.health = heroHealth;
        x.place = village.placeName(sav.feet);
        x.money = fate.cash();
        x.played = journal.stat(Stat::Played);
        x.keep("journal", journal.toText());
        x.keep("hints", hints.toText());
        if (newYork) x.keep("jobs", jobs.save());
        if (newYork) x.keep("shops", shops.save());
        if (newYork && street.stage) x.keep("souls", soulCity.save());          // minds:
        if (newYork) x.keep("games", games.records.save());
        if (newYork) { x.keep("story", story.save()); x.keep("tales", tales.save()); }
        if (newYork) { x.keep("events", events.save()); x.keep("animals", animals.save()); x.keep("chatter", chat.save()); x.keep("psyche", psyche.save()); x.keep("drivers", drivers.save()); x.keep("seasons", seasonsLife.save()); x.keep("shore", shore.save()); x.keep("police", police.save()); x.keep("incidents", incidents.save()); }
        if (trade) x.keep("trade", trade->save());                  // trade:
        if (pages) pages->keep(x);
    };
    auto mapShops = [&] {
        for (const NyPlace& p : nycDetail.places)
            if (p.use == NyUse::Shop) bigMap.addPlace({ p.name, p.pos, '$' });
    };
    if (const std::string* t = savedExtra.find("shops"); t && newYork) {
        shops.load(*t);
        if (shops.mapped()) mapShops();
    }
    if (const std::string* t = savedExtra.find("games"); t && newYork) games.records.load(*t);
    if (const std::string* t = savedExtra.find("events"); t && newYork) events.load(*t);
    if (const std::string* t = savedExtra.find("animals"); t && newYork) animals.load(*t);
    if (const std::string* t = savedExtra.find("shore"); t && newYork) shore.load(*t);
    if (const std::string* t = savedExtra.find("police"); t && newYork) police.load(*t);
    if (const std::string* t = savedExtra.find("incidents"); t && newYork) incidents.load(*t);
    if (const std::string* t = savedExtra.find("trade"); t && trade) trade->load(*t);          // trade:
    if (const std::string* t = savedExtra.find("chatter"); t && newYork) chatSaved = *t;
    if (const std::string* t = savedExtra.find("seasons"); t && newYork) seasonsLife.load(*t);
    if (const std::string* t = savedExtra.find("psyche"); t && newYork) psycheSaved = *t;
    if (const std::string* t = savedExtra.find("drivers"); t && newYork) driversSaved = *t;
    // minds: made on a thread of its own while the rest loads
    if (newYork && street.stage && !hasFlag(L"-nosouls")) {
        soulCity.init(minds, events.day(), timeOfDay);
        soulCity.clear = [&](const Vec3& eye, const Vec3& at) { return police.ground().shown(landDown(eye), landDown(at)) > 0.0f; };      // relief: that ground is asked on the plan
        police.testify = [&](int soul, PoliceAct a, PoliceLook& look, Vec3& where) { return soulCity.testify(soul, a, look, where); };
        if (const std::string* t = savedExtra.find("souls")) soulCity.load(*t);
        soulTalk.init(soulCity);
        soulCrowd.init(soulCity, soulTalk, minds.net());
        soulJudge.init(soulCity, soulTalk);
        chat.elsewhere = [&](uint32_t key) { return soulCity.ready() && soulCity.legs.soulOf(key) >= 0; };
        chatScreen.other = &soulTalk;
    }
    if (pages) {
        pages->init({ &shops, &jobs, &journal, &story, &games.records, &phone, &dash, &nyc, &nycDetail });
        pages->load(savedExtra);
        earOut.setExtra([](void* u, short* pcm, int n) {
            auto* e = static_cast<decltype(earExtra)*>(u);
            e->city->mixInto(pcm, n);
            e->radio->mixInto(pcm, n);
        }, &earExtra);
    }
    if (newYork) {
        std::string storyError;
        if (const std::string* t = savedExtra.find("story")) story.load(*t, storyError);
        if (const std::string* t = savedExtra.find("tales")) tales.load(*t, storyError);
        // Somebody new to the city is led to whoever opens it.
        if (byHand && story.book().done.empty() && !story.open().empty()) story.track(story.open().front());
    }
    // Started again with other words on the command line: a district is chosen once,
    // before anything is built.
    std::wstring startAgain;
    uint32_t settingsSeen = settings.revision();
    float quarrel = 0.0f, healthWas = heroHealth;         // seconds since blows or shots, counting down
    int raysOpt = hasFlag(L"-rt") || hasFlag(L"-rtfx") ? settings.pick(Opt::Rays) : (int)RtPreset::Off;
    const auto applySettings = [&] {
        settingsSeen = settings.revision();
        settings.applyImage(gfx.post(), gfx.ao());
        gfx.setPointShadows(settings.on(Opt::LampShadows));
        gfx.lampHaze = settings.on(Opt::LampHaze) && !hasFlag(L"-nolamphaze");
        // The launcher or the command line may have chosen the rays: that holds until the player does.
        if (settings.pick(Opt::Rays) != raysOpt) {
            if (settings.pick(Opt::Rays) > 0 && !gfx.raysAvailable()) {      // the switch goes back by itself, with a word why
                settings.set(Opt::Rays, 0);
                settingsSeen = settings.revision();
                journal.say(ToastKind::Info, L"", L"This graphics card cannot trace rays");
            }
            raysOpt = settings.pick(Opt::Rays);
            applyRtPreset((RtPreset)raysOpt, gfx.rays());
        }
        settings.applyDifficulty(wanted.cfg, fate.cfg);
        settings.applyMinimap(minimap.settings);
        traffic.cfg.maxCars = settings.share(Opt::Traffic, kTrafficCars);
        runClock = settings.on(Opt::ClockRuns);
        clockSpeed = settings.clockSpeed();
        vsync = settings.on(Opt::VSync) && !hasFlag(L"-novsync");
        applyWindow();
        auto word = [&](int vk) {
            const wchar_t* n = keyName(settings.physical(vk));
            std::string s;
            for (; n && *n; ++n) s += (char)*n;
            return s;
        };
        board.keyUse = word('E'); board.keyNext = word('Q'); board.keyBoard = word('9');
        storyPage.keyUse = word('E'); storyPage.keySkip = word('Q'); storyPage.keyGiveUp = word('X'); storyPage.keyBook = word(VK_OEM_2);
    };
    devui.dropPictures();                 // the city is built: the photographs have done their work
    if (byHand) applySettings();
    else { board.keyUse = "E"; board.keyNext = "Q"; board.keyBoard = "9"; }
    // The board and the menu take the mouse the way the map does.
    auto takeMouse = [&](bool on) {
        win.setClickToCapture(!on);
        if (on) win.setMouseCaptured(false);
        else resumeCapture = true;
    };
    float shopBreath = 0.0f;              // a second wind bought over a counter, or its price
    // What the handset, the camera and the homes are told, and what they have done.
    auto pagesFeed = [&](float step) {
        CityPagesFeed f;
        f.dt = step; f.clock = nycSeconds; f.hour = timeOfDay; f.newYork = newYork;
        f.cash = fate.cash(); f.stars = wanted.stars(); f.health = heroHealth; f.fighting = quarrel > 0.0f || heroFall.active();
        f.feet = hero.state().pos;
        f.afoot = !carplay.driving() && !taxi.seated() && busAboard < 0 && !carried() && fate.phase() == WastedPhase::Alive;
        f.away = selecting || menu.owns() || bigMap.isOpen() || board.isOpen() || shopMenu.isOpen() || towersIn.page().isOpen() || games.screen() || storyOpen() || tradeDesk.isOpen() || tuneMenu.isOpen();   // towers: trade:
        f.marker = bigMap.hasMarker(); if (f.marker) f.markerPos = bigMap.marker();
        f.sky = (int)weather.kind(); f.rain = saturate(weather.rainRate() / 8.0f); f.snow = weather.snowCover();
        f.degrees = weather.temperature(); f.wind = length(weather.windAt(cam.position()));
        f.eye = cam.position(); f.eyeForward = cam.forward(); f.eyeRight = normalizeSafe(cross(Vec3(0, 1, 0), cam.forward()), Vec3(1, 0, 0));
        f.fov = cam.fov();
        f.floor = [&](const Vec3& p) {                                          // relief:
            const float land = std::max(Land::floorAt(p.x, p.z), 0.0f);
            float y;
            return (NyRelief::on() ? liftedTops : nycTops).below(p.x, p.z, p.y, y) ? std::max(y, land) : land;
        };
        // A ball, near enough: rays through its middle and its edges, stopped a radius short.
        f.trace = [&](const Vec3& a, const Vec3& b, float r) {
            const float l = length(b - a);
            if (l < 1e-5f) return 1.0f;
            const Vec3 d = (b - a) / l, s = normalizeSafe(cross(std::fabs(d.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0), d), Vec3(1, 0, 0)), u = cross(d, s);
            float free_ = l;
            for (const Vec3& o : { Vec3(), s * r, s * -r, u * r, u * -r }) {
                TraceHit h;
                if (world.trace(a + o, b + o + d * r, 0, h)) free_ = std::min(free_, std::max(0.0f, h.t - r));
            }
            return free_ / l;
        };
        f.things = &photoThings;
        return f;
    };
    auto pagesDone = [&] {
        CityPagesOut& o = pagesOut;
        if (o.cash) fate.setCash(std::max(0, fate.cash() + o.cash));
        if (o.health != 0.0f) heroHealth = clampf(heroHealth + o.health, 1.0f, 100.0f);
        shopBreath = clampf(shopBreath + o.breath, -1.0f, 1.0f);
        if (o.hours > 0.0f) { timeOfDay = std::fmod(timeOfDay + o.hours, 24.0f); cam.snap(hero.state()); }
        if (o.stars && o.stars >= wanted.stars() && !wanted.seen()) wanted.reset();
        if (o.outfit != -2) shops.wear(o.outfit);
        if (o.setMarker) bigMap.setMarker(o.marker);
        if (o.openMap) showBigMap(true);
        for (const std::string& s : o.say) journal.say(ToastKind::Info, L"", std::wstring(s.begin(), s.end()));
        if (o.furnitureMoved) {
            poolAt = Vec3(1e9f, 0, 1e9f);
            refreshPool(hero.state().pos);
            homeLamps.clear();
            pages->lights(homeLamps);
        }
        if (o.mouseBack && !bigMap.isOpen()) takeMouse(false);
        o.cash = o.stars = 0; o.health = o.breath = o.hours = 0.0f; o.outfit = -2;
        o.setMarker = o.openMap = o.furnitureMoved = o.mouseBack = false;
        o.say.clear();
    };
    PostSettings postBefore;
    bool photoWas = false, pageView = false;
    std::string pagesNote, radioNote;                       // the HUD keeps only the address
    // `-marker x,z` drops one at startup, for the same reason.
    {
        float mx = 0, mz = 0;
        if (std::sscanf(flagText(L"-marker").c_str(), "%f,%f", &mx, &mz) == 2) bigMap.setMarker(Vec3(mx, 0, mz));
    }

    // `-dev` brings the panel up at startup, which is also the only way a
    // screenshot run can contain it; `-dev 3` opens it on the fourth page.
    win.setMouseCaptured(true);
    if (hasFlag(L"-dev")) {
        showDevPanel(true);
        devpanel.setTab((int)flagValue(L"-dev", 0.0f));
    } else if (hasFlag(L"-select")) showSelection(true);

    // `-wasted` drops the bar once so a shot run can catch the banner
    // without having to win a fight against the crowd.
    bool wasteOnce = false;

    // Same city on every machine. The session is who else is walking it.
    {
        wchar_t wnick[64];
        if (flagText(L"-name", wnick, 64) && wnick[0])
            wideToAscii(wnick, playerName, kOnlineName);
        else {
            char user[kOnlineName] = {};
            if (GetEnvironmentVariableA("USERNAME", user, kOnlineName) > 0)
                onlineCopyName(playerName, user);
        }
        online.setName(playerName);
        online.setAnchor(village.spawn(), village.spawnYaw());
        online.setClock(timeOfDay);
        online.setWeather((uint8_t)weather.kind());
        ServerCard card;
        card.district = newYork ? 2 : timesSquare ? 1 : 0;
        wchar_t build[kOnlineName] = {};
        if (flagText(L"-build", build, kOnlineName)) wideToAscii(build, card.build, kOnlineName);
        serverTitle(card.title, kOnlineTitle);
        online.setCard(card);
        wchar_t wjoin[128];
        if (hasFlag(L"-host")) {
            const uint16_t port = (uint16_t)flagValue(L"-host", (float)kOnlinePort);
            online.host(port ? port : kOnlinePort, playerName);
        } else if (hasFlag(L"-lan") ||
                   (flagText(L"-join", wjoin, 128) &&
                    (wjoin[0] == 0 || _wcsicmp(wjoin, L"lan") == 0))) {
            online.browseLan(playerName);
        } else if (flagText(L"-join", wjoin, 128) && wjoin[0]) {
            char spec[128];
            wideToAscii(wjoin, spec, 128);
            uint16_t port = kOnlinePort;
            char* colon = spec;
            while (*colon && *colon != ':') ++colon;
            if (*colon == ':') {
                *colon = 0;
                const int pr = std::atoi(colon + 1);
                if (pr > 0 && pr < 65536) port = (uint16_t)pr;
            }
            const uint32_t ip = UdpSocket::parseIPv4(spec);
            if (ip) online.join(ip, port, playerName);
        }
    }

    // One value that is not a number used to end a session: from the player it
    // is in the camera, the weather and the exposure within two frames. After
    // each stage below the guard puts back whatever broke and logs the stage.
    // `-job <kind>[,<offer>]`: takes work at once and stands the player where it begins.
    int taleBegin = hasFlag(L"-tale") ? (int)flagValue(L"-tale", 0.0f) : -1;
    int storyBegin = hasFlag(L"-story") ? (int)flagValue(L"-story", 0.0f) : -1;      // begins a mission by its number
    int jobKindAsked = -1, jobOfferAsked = 0;
    (void)std::sscanf(flagText(L"-job").c_str(), "%d,%d", &jobKindAsked, &jobOfferAsked);
    float pauseAt = hasFlag(L"-pause") ? std::max(flagValue(L"-pause", 1.0f), 0.01f) : -1.0f;   // with `-page n`
    bool  boardAt = hasFlag(L"-board");
    const NyPlace* placeHere = nullptr;
    bool  jobUse = false, jobNext = false;
    int   jobChoice = -1;
    float jobSpeedWas = 0.0f;
    Vec3  jobTarget;
    StateGuard stateGuard({ hero, loco, heroFall, fists, pose, heroHealth, heroWounds, heroHeat },
                          crowd, weather, cam);
    const auto guardAfter = [&](const char* stage) {
        if (!stateGuard.after(stage)) return;
        jumper.reset();
        heroMotion.reset();
        heroAir.reset();
        heroCarriage.reset();
    };

    while (true) {
        win.beginFrame();
        if (!win.pumpMessages()) break;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        float dt = (float)(now.QuadPart - prev.QuadPart) / (float)freq.QuadPart;
        prev = now;
        dt = clampf(dt, 0.0f, 0.1f);

        GroundSample feetGround;
        // A screenshot run advances the world by a FIXED step instead. With a
        // real clock, 'the frame at 3.0 seconds' is a different frame on every
        // run - a different camera, a different stride phase, different traffic
        // - and two such frames cannot be subtracted to show what a change did.
        // That is the whole reason this exists: it makes -shot repeatable.
        if (fixedStep > 0.0f) dt = fixedStep;
        totalTime += dt;
        win.endTap();
        for (Press& k : presses)
            if (k.at > 0.0f && totalTime >= k.at) { if (k.key == ';') talkKey = true; else win.tapKey(k.key); k.at = 0.0f; }
        if (tradeKey) { win.tapKey(tradeKey); tradeKey = 0; }      // trade: the tour's
        // The menu stops the day, unless others are living it too. Not quite to
        // nothing: speeds are worked out by dividing by this.
        const bool paused = menu.isOpen() && !online.active();
        const float menuDt = dt;
        if (paused || (pages && pages->photo.isOpen() && !online.active())) dt = 1e-4f;
        stateGuard.begin(dt);
        quarrel = std::max(0.0f, quarrel - dt);
        healthWas = heroHealth;

        online.setClock(timeOfDay);
        online.setWeather((uint8_t)weather.kind());
        if (devBind.onlineWantLeave) {
            devBind.onlineWantLeave = false;
            online.leave();
        }
        if (devBind.onlineWantHost) {
            devBind.onlineWantHost = false;
            if (!online.active() && online.phase() != OnlinePhase::Joining &&
                online.phase() != OnlinePhase::Browsing)
                online.host(kOnlinePort, playerName);
        }
        if (devBind.onlineWantLan) {
            devBind.onlineWantLan = false;
            if (!online.active() && online.phase() != OnlinePhase::Joining &&
                online.phase() != OnlinePhase::Browsing)
                online.browseLan(playerName);
        }
        online.pump(dt);
        {
            Vec3 onSpawn;
            float onYaw = 0.0f;
            if (online.consumeSpawn(onSpawn, onYaw)) {
                hero.init(onSpawn, onYaw);
                hero.applyPhysique(heroBody);
                heroFall.reset();
                loco.reset(hero.state());
                cam.init(hero.state());
            }
            float onHours = 0.0f;
            if (online.consumeTime(onHours) && !online.hosting())
                timeOfDay = onHours;
            float worldH = 0.0f;
            uint8_t worldW = 0;
            if (online.consumeWorld(worldH, worldW) && !online.hosting()) {
                timeOfDay = worldH;
                if (worldW < (uint8_t)WeatherKind::Count &&
                    (int)weather.kind() != (int)worldW)
                    weather.setKind((WeatherKind)worldW, 4.0f);
            }
            OnlineHit onHit;
            while (online.consumeHit(onHit)) {
                heroHealth = clampf(heroHealth - onHit.damage, 0.0f, 100.0f);
                if (!carplay.driving() && !heroFall.active() && onHit.damage > 8.0f) {
                    const Vec3 from = onHit.at - hero.state().pos;
                    const Vec3 dir = normalizeSafe(Vec3(from.x, 0.0f, from.z),
                        Vec3(std::sin(hero.state().yaw), 0.0f, std::cos(hero.state().yaw)));
                    heroFall.hit(hero, dir * (onHit.damage * 0.35f),
                                 heroBody.height * 0.72f);
                }
            }
        }

        if (win.resized()) gfx.resize(win.width(), win.height());

        // ---- input ---------------------------------------------------------
        // The tilde key opens the dev panel, and Escape closes it before it
        // means anything else: the panel has the mouse, so without this the
        // reflex to back out of it would quit the game.
        win.setMuted(false);
        const bool mapWasOpen = bigMap.isOpen();
        const bool boardWasOpen = board.isOpen() || shopMenu.isOpen() || towersIn.page().isOpen() || games.screen() || storyOpen() || pagesOpen();
        const bool menuOwned = menu.owns();
        if (menuOwned) {
            menu.moment.pos = carplay.driving() ? carplay.car().position() : hero.state().pos;
            menu.moment.hour = timeOfDay;
            menu.moment.money = fate.cash();
            menu.update(pauseInput(win, settings, menuDt), devui);
            bool quit = false;
            for (PauseEvent ev; menu.next(ev);) {
                if (ev.what == PauseDo::Resume) takeMouse(false);
                else if (ev.what == PauseDo::Map) { resumeCapture = false; showBigMap(true); }
                else if (ev.what == PauseDo::Marker) bigMap.setMarker(ev.at);
                else if (ev.what == PauseDo::Settings) applySettings();
                else if (ev.what == PauseDo::Quit) quit = true;
                else if (ev.what == PauseDo::StartScreen) { startAgain = L"-menu"; quit = true; }
                else if (ev.what == PauseDo::Load) { startAgain = L"-slot " + std::to_wstring(ev.slot); quit = true; }
            }
            if (quit) break;
        } else if (boardWasOpen) {
            // Its own keys, read where it is drawn.
        } else if (mapWasOpen) {
            if (win.keyPressed(VK_ESCAPE) || win.keyPressed('V') || win.keyPressed(VK_TAB)) showBigMap(false);
        } else if (selecting) {
            if (win.rawPressed(VK_ESCAPE) || win.keyPressed(VK_TAB)) {
                outfits[0] = outfitsBefore[0]; outfits[1] = outfitsBefore[1];
                showSelection(false);
            } else {
                DresserInput di;
                di.up = win.rawPressed(VK_UP); di.down = win.rawPressed(VK_DOWN);
                di.left = win.rawPressed(VK_LEFT); di.right = win.rawPressed(VK_RIGHT);
                di.colourBack = win.rawPressed('Q'); di.colourOn = win.rawPressed('E');
                di.mouseDown = win.rawDown(VK_LBUTTON); di.mouseClicked = win.rawPressed(VK_LBUTTON);
                di.mouseX = win.mouseX(); di.mouseY = win.mouseY(); di.wheel = win.wheel();
                if (dresser.update(di, dt, previewWoman, outfits[previewWoman])) gfx.postfx().resetHistory();
                if (strands) {
                    const int k = win.rawPressed('H') ? 1 : win.rawPressed('J') ? 2 : win.rawPressed('K') ? 3 : 0;
                    if (k && heroLook[previewWoman].next(k, combed(previewWoman).styles())) gfx.postfx().resetHistory();
                    dresser.hair = heroLook[previewWoman].words();
                }
                if (win.rawPressed(VK_RETURN) && residents[previewWoman].valid()) {
                    woman = previewWoman;
                    showSelection(false);
                }
            }
        } else if (games.playing() != CityGame::None) {
            // Tab and Escape are the game's.
        } else if (win.keyPressed(VK_TAB)) {
            showSelection(true);
        } else if (win.keyPressed(VK_OEM_3)) {
            showDevPanel(!devpanel.visible());
        } else if (win.keyPressed(VK_ESCAPE) && !chatScreen.asking()) {
            if (devpanel.visible()) showDevPanel(false);
            else {
                menu.moment.place = printable(std::string(village.placeName(hero.state().pos)));
                menu.moment.district = printable(std::string(districtName));
                menu.moment.online = online.active();
                menu.moment.noSave = fate.phase() != WastedPhase::Alive ? L"Not now: you are down."
                    : wanted.stars() > 0 ? L"Not while the police are looking for you."
                    : taxi.seated() || busAboard >= 0 || carried() ? L"Not while you are being driven."
                    : heroFall.active() ? L"Not while you are falling." : nullptr;
                menu.open();
                takeMouse(true);
            }
        }
        if (pauseAt > 0.0f && totalTime >= pauseAt) {
            menu.moment.district = printable(std::string(districtName));
            menu.moment.place = printable(std::string(village.placeName(hero.state().pos)));
            menu.open((PauseItem)(int)flagValue(L"-page", 0.0f));
            takeMouse(true);
            pauseAt = -1.0f;
        }
        if (!menuOwned && !boardWasOpen && !mapWasOpen && !selecting && !devpanel.visible() && newYork &&
            (win.keyPressed('9') || boardAt) && fate.phase() == WastedPhase::Alive) {
            board.open();
            takeMouse(true);
            boardAt = false;
        }
        if (!menuOwned && !boardWasOpen && !mapWasOpen && !selecting && !devpanel.visible() && newYork && !board.isOpen() &&
            win.keyPressed(VK_OEM_2) && fate.phase() == WastedPhase::Alive) {
            storyPage.open();
            takeMouse(true);
        }
        if (!menuOwned && !boardWasOpen && !mapWasOpen && !selecting && !devpanel.visible() && newYork && !board.isOpen() &&
            win.keyPressed(VK_OEM_MINUS) && fate.phase() == WastedPhase::Alive) {
            talesPage.open(tales);
            takeMouse(true);
        }
        // A held button in the selector must never fire on the way back.
        if (!selecting && resumeCapture && !menu.owns() && !board.isOpen() && !shopMenu.isOpen() && !towersIn.page().isOpen() && !games.screen() && !storyOpen() && !pagesOpen() && !bigMap.isOpen() && !win.keyDown(VK_LBUTTON) && !win.keyDown(VK_RBUTTON)) {
            if (!devpanel.visible() && GetForegroundWindow() == win.hwnd())
                win.setMouseCaptured(true);
            resumeCapture = false;
        }
        const int shown = selecting ? previewWoman : woman;
        const Soldier& resident = residents[shown];
        dress(shown);
        if (win.keyPressed(VK_F1)) showSkeleton = !showSkeleton;
        if (win.keyPressed(VK_F2)) gfx.setWireframe(!gfx.wireframe());
        if (win.keyPressed(VK_F3)) showIK = !showIK;
        if (!menuOwned && !boardWasOpen && !mapWasOpen && win.keyPressed('V') && !selecting && !devpanel.visible() && fate.phase() == WastedPhase::Alive) {
            if (win.keyDown(VK_SHIFT)) showMinimap = !showMinimap;
            else showBigMap(true);
        }
        // The page owns the input from here to where the overlay is laid out.
        const bool pageOpen = bigMap.isOpen() || menu.owns() || board.isOpen() || shopMenu.isOpen() || towersIn.page().isOpen() || games.screen() || storyOpen() || pagesOpen() || menuOwned || boardWasOpen;
        win.setMuted(pageOpen);
        if (win.keyPressed(VK_F5) || devBind.reloadShaders) {
            devBind.reloadShaders = false;
            if (!gfx.reloadShaders())
                MessageBoxA(win.hwnd(), gfx.lastError().c_str(), "Shader error", MB_ICONWARNING);
            // The overlay compiles its own, and a panel that vanished on F5
            // would look like the reload had crashed something.
            if (!devui.reloadShaders())
                MessageBoxA(win.hwnd(), devui.lastError().c_str(), "Shader error", MB_ICONWARNING);
        }
        if (win.keyPressed(VK_F9) || devBind.resetCharacter) {
            wanted.reset();
            fate.reset();
            interiors.snap(spawnPos);
            busAboard = -1;
            train.train = -1;
            ride = CityRide{};
            boatAboard = -1;
            games.stop();
            devBind.resetCharacter = false;
            hero.init(spawnPos, spawnYaw);
            hero.applyPhysique(heroBody);
            heroFall.reset();
            heroParts.mend();
            swimmer.reset();
            jumper.reset();
            heroMotion.reset();
            heroAir.reset();
            heroVault.reset();
            heroWall.reset();
            talk.loadDemo(spawnPos);
            fists.reset();
            heroHealth = 100.0f;
            heroWounds.reset();
            heroHeat.reset();
            loco.reset(hero.state());
            cam.init(hero.state());
            // The camera has teleported, so last frame's image is of somewhere
            // else. Reprojection would find neighbours for it anyway and smear
            // them across the new view for a second.
            gfx.postfx().resetHistory();
        }
        if (!selecting && (win.keyPressed('U') || (saveAt > 0.0f && totalTime >= saveAt && totalTime - dt < saveAt))) {
            WorldSave sav;
            SlotExtra extra;
            menu.snapshot(sav, extra);
            std::string savErr;
            if (saveWorld(defaultSaveName(), sav, savErr)) {
                win.setTitle(L"person — saved");
                slots.refresh();
            }
        }
        if (byHand && slots.autosaveDue(dt, settings.autosaveMinutes(),
                                        quarrel <= 0.0f && wanted.stars() == 0 && fate.phase() == WastedPhase::Alive &&
                                        !taxi.seated() && busAboard < 0 && !carried() && !heroFall.active())) {
            WorldSave sav;
            SlotExtra extra;
            menu.snapshot(sav, extra);
            std::string savErr;
            if (!slots.write(SaveSlots::kAuto, sav, extra, savErr))
                journal.say(ToastKind::Info, L"The game could not save itself", printable(savErr));
        }

        // ---- HDR back end --------------------------------------------------
        {
            PostSettings& post = gfx.post();
            if (win.keyPressed(VK_F6)) post.bloom = !post.bloom;
            if (win.keyPressed(VK_F4)) gfx.ao().enabled = !gfx.ao().enabled;
            if (win.keyPressed(VK_F10)) post.ssr = !post.ssr;
            if (win.keyPressed(VK_F11)) gfx.setPointShadows(!gfx.pointShadows());
            if (win.keyPressed('Y')) post.taa = !post.taa;

            // Time of day: , and . scrub, N runs the clock at 90x.
            if (win.keyPressed('N')) runClock = !runClock;
            if (win.keyPressed(VK_OEM_COMMA))  timeOfDay -= 0.5f;
            if (win.keyPressed(VK_OEM_PERIOD)) timeOfDay += 0.5f;
            if (runClock) timeOfDay += dt * clockSpeed;
            timeOfDay = std::fmod(timeOfDay + 24.0f, 24.0f);
            if (win.keyPressed(VK_F7)) {
                post.autoExposure = !post.autoExposure;
                if (!post.autoExposure) {
                    // Hand over at whatever the meter had settled on, so the
                    // image does not jump the moment metering is switched off.
                    float e = std::max(gfx.postfx().exposure(), 1e-6f);
                    post.manualEV = post.exposureComp - std::log2(e);
                }
            }
            if (win.keyPressed(VK_F8))
                post.tonemap = (Tonemapper)(((int)post.tonemap + 1) % (int)Tonemapper::Count);

            float step = 0.0f;
            if (win.keyPressed(VK_OEM_4)) step -= 0.25f;   // [  darker
            if (win.keyPressed(VK_OEM_6)) step += 0.25f;   // ]  brighter
            if (step != 0.0f) {
                if (post.autoExposure) post.exposureComp = clampf(post.exposureComp + step, -8.0f, 8.0f);
                else                   post.manualEV     = clampf(post.manualEV - step, -8.0f, 16.0f);
            }
        }

        // ---- weapon input --------------------------------------------------
        // 0 puts the weapon away. There is no "melee with a rifle": either the
        // hands are on the gun or they are free, and which one it is decides
        // what both mouse buttons do.
        if (!selecting && win.keyPressed('0')) weaponDrawn = !weaponDrawn;
        if (!selecting && games.playing() == CityGame::None && win.keyPressed('R')) gun.requestReload();
        if (!selecting && win.keyPressed('B')) gun.cycleFireMode();
        // ; speaks to whoever is beside him; digits choose what to say.
        const bool chatAsks = chatScreen.asking();
        if (newYork && !selecting && !pageOpen) {
            ChatKeys ck;
            ck.talk = win.keyPressed(VK_OEM_1) || talkKey;
            ck.back = chatAsks && win.keyPressed(VK_ESCAPE);
            if (chatAsks) for (int k = 0; k < 9; ++k) if (win.keyPressed('1' + k)) ck.digit = k + 1;
            chatWay.setMarker(bigMap.hasMarker(), bigMap.hasMarker() ? bigMap.marker() : Vec3());
            chatScreen.bubbles = settings.on(Opt::StreetTalk);
            chatScreen.input(chat, chatWay, hero.state().pos, ck);
            Vec3 to;
            std::string name;
            if (chat.takeWay(to, name)) bigMap.setMarker(to);
        }
        if (!(meetAt > 0.0f && talkKey && !chat.speaking() && !chat.offered())) talkKey = false;           // minds: -meet asks until there is somebody
        // Digits answer the job's questions while it has any.
        const bool jobAsks = (jobs.state().running() && (!jobs.state().question.empty() || jobs.state().table.live)) ||
                             !story.state().options.empty() || !tales.state().s.options.empty();
        // The street's own questions: an officer's, or somebody's in trouble.
        const bool streetAsks = newYork && !chatAsks && (!police.choices().empty() || !incidents.choices().empty() || drivers.offer() || !trade->choices().empty());   // trade:
        streetChoice = -1;
        if (streetAsks && !selecting && !pageOpen) for (int k = 0; k < 4; ++k) if (win.keyPressed('1' + k)) streetChoice = k;
        for (int k = 0; !selecting && !chatAsks && !streetAsks && !shore.busy() && k < (int)catalogue.size(); ++k) {
            if (win.keyPressed('1' + k) && !(jobAsks && k < 3)) {
                weaponDrawn = true;
                if (k == curWeapon) continue;
                curWeapon = k;
                gun.init(&catalogue[curWeapon], kPlayerEntity, 0xA11CEu + k);
                gun.equip();
            }
        }

        const bool unarmed = selecting || !weaponDrawn || shore.busy() || police.holding();

        // ---- weather input -------------------------------------------------
        if (win.keyPressed('K')) {
            int next = ((int)weather.kind() + 1) % (int)WeatherKind::Count;
            weather.setAutoCycle(false);
            weather.setKind((WeatherKind)next, 5.0f);
        }
        if (win.keyPressed('L')) weather.setAutoCycle(true, 45.0f, 120.0f);

        // The view turns before anybody is told where to go by it.
        const bool lookedEarly = cam.onFoot && !carplay.driving() && fixedStep <= 0.0f &&
                                 !devpanel.visible() && !selecting && !menu.owns();
        float lookX = settings.mouseX(win.mouseDX(), wasAiming);
        float lookY = settings.mouseY(win.mouseDY(), wasAiming);
        // A pad drives. Away from the window, or in a menu, it is let go of.
        pad.poll();
        const bool padOn = pad.connected() && win.mouseCaptured() && !selecting && !menu.owns() && !devpanel.visible();
        if (padOn && carplay.driving()) {
            float turn = 0.0f, tilt = 0.0f;
            pad.lookRates(turn, tilt, false);
            lookX += turn * dt / cam.sensitivity;
            lookY += (settings.on(Opt::InvertY) ? -tilt : tilt) * dt / cam.sensitivity;
        }
        if (lookedEarly) cam.look(lookX, lookY);
        footScript.step(dt);
        if (footScript.holds('l') || footScript.holds('r'))
            cam.look((footScript.holds('r') ? HALF_PI : -HALF_PI) * dt / cam.sensitivity, 0.0f);

        Vec3 camF = normalizeSafe(Vec3(cam.forward().x, 0.0f, cam.forward().z), Vec3(0, 0, 1));
        const auto footKey = [&](int vk, char scripted) {
            return (win.mouseCaptured() && win.keyDown(vk)) || footScript.holds(scripted);
        };
        const FootKeys footKeys{ footKey('W', 'w'), footKey('S', 's'), footKey('A', 'a'), footKey('D', 'd') };
        if (carplay.driving() || carplay.entryActive() || selecting) footInput.reset();
        const Vec3 ordered = footInput.update(footKeys, hero.state().speed, dt);
        cam.setSteer(demo ? Vec3() : ordered);
        Vec3 moveDir = footToWorld(ordered, std::atan2(camF.x, camF.z));
        int gait = 1;
        if (win.keyDown(VK_SHIFT) || footScript.holds('f'))   gait = 2;
        if (win.keyDown(VK_CONTROL) || footScript.holds('o')) gait = 0;

        if (!selecting && win.keyPressed('T')) { demo = !demo; walkTime = 0; }
        bool demoAim = false, demoFire = false, demoPunch = false, demoGuard = false;
        bool demoDive = false, demoAscend = false, demoJump = false, demoRoll = false;
        bool requestCrouch = !demo && footKey('C', 'c');
        static bool wallCrouch = false;          // the same a frame ago
        if (demo && crouchDemo && !selecting) {
            walkTime += dt;
            gait = 0;
            requestCrouch = walkTime >= .85f && walkTime < 5.15f;
            moveDir = (walkTime >= 2.05f && walkTime < 4.45f)
                      ? Vec3(std::sin(spawnYaw),0,std::cos(spawnYaw)) : Vec3();
            if (walkTime >= 7.f) demo = false;
        } else if (demo && touchDemo == 6 && !selecting && crowd.count() > 0) {
            const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw)), side(fwd.z, 0, -fwd.x);
            const float meet = bumpIs[0] >= 1.5f ? 6.5f : bumpIs[0] >= 0.5f ? 4.0f : 2.4f, setBy = 1.2f;
            const float pace[3] = { 1.45f, 3.30f, 6.20f };
            const float yaw = spawnYaw + PI + bumpIs[1] * DEG2RAD;
            const Vec3 own(std::sin(yaw), 0, std::cos(yaw));
            const int n = std::min(crowd.count(), std::max(1, (int)bumpIs[4]));
            for (int i = 0; i < crowd.count(); ++i) {
                Actor& o = crowd.actor(i);
                o.held = walkTime < 9.0f;
                o.unaware = o.held && !hasFlag(L"-bumpsees");
                o.heldGo = (walkTime > setBy + 0.1f && i < n) ? own * bumpIs[2] : Vec3();
                if (walkTime >= setBy) continue;
                // Rows of three, the first of them on the line; whoever is not needed is out of the picture.
                const float row = (float)(i / 3), col = (float)((i % 3 + 1) % 3 - 1);
                Vec3 at = spawnPos + fwd * (meet + row * 0.95f) + side * (bumpIs[3] + col * 0.62f)
                        - own * (bumpIs[2] * meet / pace[std::min(2, std::max(0, (int)bumpIs[0]))]);
                if (i >= n) at = spawnPos - fwd * (9.0f + 1.2f * (float)(i / 6)) + side * (float)(i % 6);
                o.ctrl.teleport(Vec3(at.x, o.pos().y, at.z));
                o.ctrl.setVelocity(Vec3());
                o.ctrl.setYaw(yaw);
                o.loco.reset(o.ctrl.state());
            }
            walkTime += dt;
            gait = (int)bumpIs[0];
            moveDir = walkTime >= 1.6f && walkTime < 5.0f ? fwd : Vec3();
            const Vec3 at = spawnPos + fwd * (meet + 0.9f) + Vec3(0, 0.95f, 0);
            if (!heroCam) cam.setFixedView(at + side * 5.0f + Vec3(0, 0.45f, 0), at, 40.0f * DEG2RAD);
        } else if (demo && touchDemo > 0 && !selecting && crowd.count() > 0) {
            Actor& other = crowd.actor(0);
            const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw)), side(fwd.z, 0, -fwd.x);
            const Vec3 spot = spawnPos + (touchDemo == 3 ? fwd * 0.70f : touchDemo == 5 ? fwd * 0.45f - side * 0.9f
                              : fwd * 3.2f + side * (touchDemo == 2 ? 0.0f : 0.28f));
            const float setBy = touchDemo >= 4 ? 0.3f : 1.2f;
            other.held = walkTime < 7.0f;
            if (walkTime < setBy) {
                other.ctrl.teleport(Vec3(spot.x, other.pos().y, spot.z));
                other.ctrl.setVelocity(Vec3());
                other.ctrl.setYaw(spawnYaw + PI);
                other.loco.reset(other.ctrl.state());
            }
            walkTime += dt;
            moveDir = Vec3();
            if (touchDemo >= 4 && walkTime > setBy && walkTime < 7.0f) {
                if (!other.fall.active() && walkTime < setBy + 0.2f)
                    other.fall.knock(other.ctrl, side * 3.0f, 1.2f);
                if (touchDemo == 4 || walkTime < 1.8f) other.fall.holdDown();
            }
            gait = hasFlag(L"-wallgait") ? (int)flagValue(L"-wallgait", 1.0f) : touchDemo == 2 ? 1 : 0;
            if (touchDemo != 3 && touchDemo != 5 && walkTime >= 1.6f && walkTime < 5.5f) moveDir = fwd;
            if (touchDemo == 3) {
                const float beat = std::fmod(walkTime, 1.2f);
                demoPunch = walkTime > 1.5f && beat < dt * 1.5f;
            }
        } else if (demo && riseDemo && !selecting) {
            float way[2] = { 0.0f, 3.0f };
            sscanf_s(flagText(L"-risedemo").c_str(), "%f,%f", &way[0], &way[1]);
            const float to = spawnYaw + way[0] * DEG2RAD;
            if (walkTime < 1.0f && walkTime + dt >= 1.0f) heroFall.knock(hero, Vec3(std::sin(to), 0, std::cos(to)) * way[1], 1.2f);
            walkTime += dt;
            moveDir = Vec3();
        } else if (demo && tripDemo && !selecting) {
            float how[4] = { 0.0f, 0.0f, 0.0f, 0.0f };      // deg from where he stood facing
            sscanf_s(flagText(L"-tripdemo").c_str(), "%f,%f,%f,%f", &how[0], &how[1], &how[2], &how[3]);
            const float way = spawnYaw + how[3] * DEG2RAD;
            if (walkTime < 1.8f && walkTime + dt >= 1.8f) {
                if (how[2] > 0.0f) heroFall.slip(hero, 0.5f); else heroFall.trip(hero, 0.7f);
            }
            walkTime += dt;
            gait = (int)how[0];
            moveDir = walkTime > 0.3f && (walkTime < 1.85f || (how[1] > 0.0f && walkTime < 4.0f)) ? Vec3(std::sin(way), 0, std::cos(way)) : Vec3();
        } else if (demo && runDemo && !selecting) {
            const float to = spawnYaw + flagValue(L"-rundemo", 0.0f) * DEG2RAD;
            const Vec3 fwd(std::sin(to), 0, std::cos(to)), side(fwd.z, 0, -fwd.x);
            walkTime += dt;
            const float leg = walkTime < 7.0f ? walkTime - 0.5f : walkTime - 7.0f;
            gait = walkTime < 7.0f ? 1 : 2;
            // Ends about where it began, short of the benches and the bollards.
            moveDir = leg < 0.0f ? Vec3() : leg < 1.3f ? fwd : leg < 2.0f ? side * -1.0f : leg < 2.6f ? fwd
                    : leg < 3.3f ? side : leg < 5.1f ? fwd * -1.0f : Vec3();
            // `-sides [s]`: left and right instead, changing every s seconds -
            // walked, jogged, sprinted, five seconds each with a stop between.
            // With `-aim` or a raised gun that is a side step.
            if (hasFlag(L"-sides")) {
                const float every = std::max(0.1f, flagValue(L"-sides", 0.6f));
                const float into = walkTime - 0.5f, part = std::fmod(std::max(0.0f, into), 5.0f);
                gait = std::min(2, (int)(std::max(0.0f, into) / 5.0f));
                moveDir = into < 0.0f || part > 4.2f ? Vec3()
                        : side * (((int)(part / every) & 1) ? 1.0f : -1.0f);
            }
            // `-route <timetable>`: the letters of `-keys`, along the path and not the view.
            if (routeScript.on()) {
                routeScript.step(dt);
                const auto held = [&](char k) { return routeScript.holds(k) ? 1.0f : 0.0f; };
                gait = routeScript.holds('o') ? 0 : routeScript.holds('f') ? 2 : 1;
                moveDir = normalizeSafe(fwd * (held('w') - held('s')) + side * (held('d') - held('a')), Vec3());
                requestCrouch = routeScript.holds('c');
                demoJump = routeScript.holds('j');
                if (!routeScript.on()) demo = false;
            } else if (walkTime >= 15.0f) demo = false;
        } else if (demo && aliveDemo && !selecting) {
            if (walkTime <= 0.0f) walkTime = flagValue(L"-alivedemo", 0.0f);
            const float was = walkTime;
            walkTime += dt;
            const auto at = [&](float s) { return was < s && walkTime >= s; };
            const float leg = walkTime - 14.0f;
            const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw)), side(fwd.z, 0, -fwd.x);
            // A short sprint to and fro that ends where it began, facing the same way.
            gait = 2;
            moveDir = leg < 0.0f || leg > 5.0f ? Vec3() : leg < 1.5f ? side : leg < 3.7f ? side * -1.0f
                    : leg < 4.6f ? side : fwd;
            if (at(26.0f)) heroAlive.play(Alive::Idle::Shoulders);
            if (at(30.0f)) heroAlive.play(Alive::Idle::Sleeve);
            if (at(35.0f)) heroAlive.play(Alive::Idle::Neck);
            if (at(39.5f)) heroAlive.play(Alive::Idle::LookRound);
        } else if (demo && fallDemo.kind > 0 && !selecting) {
            const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw));
            if (walkTime >= fallDemo.lasts && fallDemo.next()) {
                walkTime = 0.0f;
                heroFall.reset();
                hero.setDown(false);
                hero.setVelocity(Vec3());
                heroHealth = 100.0f;
            }
            if (walkTime <= 0.0f) {
                if (fallDemo.byWall()) {
                    Vec3 s;
                    fallDemo.wall = wallDemoSpot(obstacles, spawnPos, (int)flagValue(L"-wallkind", 0.0f), 0.0f, 5.0f, s, fallDemo.wallWay);
                    fallDemo.wallFoot = s + fallDemo.wallWay * 5.0f;
                }
                const Vec3 from = fallDemo.start(spawnPos, fwd), way = fallDemo.way(fwd);
                hero.setGroundHeight(ground.heightAt(from.x, from.z));
                hero.teleport(Vec3(from.x, ground.heightAt(from.x, from.z), from.z));
                hero.setYaw(std::atan2(way.x, way.z));
                loco.reset(hero.state());
            }
            if (walkTime < FallDemo::kAt && walkTime + dt >= FallDemo::kAt) fallDemo.strike(heroFall, hero, fwd);
            const auto at = [&](float t) { return walkTime < t && walkTime + dt >= t; };
            const Vec3 aside(fwd.z, 0, -fwd.x);
            if (fallDemo.kind == 19 && at(FallDemo::kAgain)) heroFall.knock(hero, aside * fallDemo.push, 0.3f);
            if (fallDemo.kind == 20 && at(FallDemo::kAt)) heroHealth = 0.0f;
            const int asked = std::min(fallDemo.people(), crowd.count());
            for (int i = 0; i < asked; ++i) {
                Actor& a = crowd.actor(i);
                a.held = true;
                if (walkTime < 1.0f) {
                    const Vec3 p = fallDemo.place(i, spawnPos, fwd);
                    a.ctrl.teleport(Vec3(p.x, ground.heightAt(p.x, p.z), p.z));
                    a.ctrl.setVelocity(Vec3());
                    a.ctrl.setYaw(spawnYaw + 1.3f * (float)i);
                    a.loco.reset(a.ctrl.state());
                }
                const float to = spawnYaw + 2.4f * (float)i;
                if (at(FallDemo::kAt)) a.fall.knock(a.ctrl, Vec3(std::sin(to), 0, std::cos(to)) * fallDemo.push, 0.72f * a.phys.height);
                if (fallDemo.kind == 22 && at(FallDemo::kAgain)) a.fall.knock(a.ctrl, aside * fallDemo.push, 0.3f);
            }
            if (asked > 0) {
                static FILE* log = nullptr;
                if (!log && fopen_s(&log, "falldemo.txt", "w") == 0) std::fprintf(log, "kind t | off their feet, by the parts, awake | world ms | phase of the first, his speed\n");
                int down = 0, parts = 0;
                for (int i = 0; i < asked; ++i) { down += crowd.actor(i).fall.active() ? 1 : 0; parts += crowd.actor(i).fall.carried() ? 1 : 0; }
                if (log) { std::fprintf(log, "%d %.3f | %d %d %d | %.2f | %d %.2f\n", fallDemo.kind, walkTime, down, parts, bodyWorld.company().awake, bodyWorld.ms(), (int)crowd.actor(0).fall.phase(), crowd.actor(0).ctrl.state().speed); std::fflush(log); }
            }
            walkTime += dt;
            gait = fallDemo.gait();
            for (int i = asked; i < crowd.count(); ++i) {
                Actor& a = crowd.actor(i);
                if (lengthXZ(a.pos() - hero.state().pos) < FallDemo::kAlone) a.ctrl.teleport(a.pos() + Vec3(0, 0, 60.0f));
            }
            if (fallCam.size() == 6) {
                const Vec3 way = fallDemo.way(fwd), at = fallDemo.kind == 22 && asked > 0 ? crowd.actor(0).pos() : hero.state().pos;
                const Quat q = Quat::rotY(std::atan2(way.x, way.z));
                fallEye = walkTime < 0.1f ? at : dampV(fallEye, at, 7.0f, dt);
                cam.setFixedView(fallEye + rotate(q, Vec3(fallCam[0], fallCam[1], fallCam[2])), fallEye + rotate(q, Vec3(fallCam[3], fallCam[4], fallCam[5])), 50.0f * DEG2RAD);
            }
            moveDir = fallDemo.move(walkTime, fwd);
        } else if (demo && wallDemo && !selecting) {
            static Vec3 start, into;
            if (walkTime <= 0.0f && wallDemoSpot(obstacles, spawnPos, (int)flagValue(L"-wallkind", 0.0f),
                                                 flagValue(L"-walldemo", 0.0f), 5.0f, start, into)) {
                hero.teleport(start);
                hero.setYaw(std::atan2(into.x, into.z));
                loco.reset(hero.state());
            }
            // `-walltrip`: his feet are taken from under him on the way there.
            if (hasFlag(L"-walltrip") && walkTime < 1.6f && walkTime + dt >= 1.6f) heroFall.collapse(hero);
            walkTime += dt;
            gait = (int)flagValue(L"-wallgait", 1.0f);
            moveDir = walkTime < 0.8f ? Vec3() : walkTime < 4.0f ? into : walkTime < 5.0f ? -into : Vec3();
        } else if (demo && jumpDemo && !selecting) {
            const float to = spawnYaw + flagValue(L"-jumpdemo", 0.0f) * DEG2RAD;
            const Vec3 fwd(std::sin(to), 0, std::cos(to));
            const float was = walkTime;
            walkTime += dt;
            gait = walkTime < 4.2f ? 0 : walkTime < 6.4f ? 1 : 2;
            moveDir = walkTime < 2.2f || walkTime > 9.0f ? Vec3() : gait == 1 ? fwd * -1.0f : fwd;
            // Metres along the way, off jumpdemo.txt: where each of the three jumps on
            // the move is half way, or comes down. They are put there just before it.
            for (int k = jumpPeople == 3 ? 2 : 0; k < 3 && jumpPeople > 0 && k < crowd.count(); ++k) {
                Actor& other = crowd.actor(k);
                const float set = (k == 0 ? 3.2f : k == 1 ? 5.4f : 7.9f) - (jumpPeople == 1 ? 0.6f : 1.3f);
                const float at = jumpPeople == 1 ? kJumpMeet[k] : kJumpLand[k];
                if (walkTime < set) continue;
                other.held = true;
                if (was < set) {
                    // A body knocked over sideways lies a step or two from where it stood.
                    const Vec3 spot = spawnPos + fwd * at - Vec3(fwd.z, 0, -fwd.x) * (jumpPeople >= 2 ? (k == 2 ? 2.1f : 1.4f) : 0.0f);
                    other.ctrl.teleport(Vec3(spot.x, other.pos().y, spot.z));
                    other.ctrl.setVelocity(Vec3());
                    other.ctrl.setYaw(to + (jumpPeople == 1 ? 0.0f : PI * 0.5f));
                    other.loco.reset(other.ctrl.state());
                } else if (jumpPeople >= 2) {
                    if (!other.fall.active() && walkTime < set + 0.1f) other.fall.knock(other.ctrl, Vec3(fwd.z, 0, -fwd.x) * 3.0f, 1.2f);
                    other.fall.holdDown();
                }
            }
            if (airDemo.on()) {
                gait = std::max(airDemo.pace, 0);
                moveDir = airDemo.stick(walkTime, hero.state().pos.z - spawnPos.z);
                (airDemo.leave == 2 ? demoRoll : demoJump) |= airDemo.press(hero.state().pos.z - spawnPos.z);
            } else if (stairDemo) {
                gait = walkTime < 4.0f ? 1 : 0;
                moveDir = walkTime < 1.0f || walkTime > 9.5f ? Vec3() : gait == 1 ? fwd : fwd * -1.0f;
            } else for (float at : { 1.0f, 3.2f, 5.4f, 7.9f }) demoJump |= was < at && walkTime >= at;
            if (walkTime >= 10.5f) demo = false;
        } else if (demo && walkDemo && !selecting) {
            // Exercise normal controller inputs, including coasting into a stop.
            // The path stays on the plaza, south of the fountain.
            moveDir = Vec3();
            walkTime += dt;
            if (walkTime >= 1.6f && walkTime < 4.1f) {
                gait = 0;
                moveDir = Vec3(0, 0, 1);
            } else if (walkTime >= 4.1f && walkTime < 6.8f) {
                gait = 1;
                moveDir = normalize(Vec3(1.0f, 0, -0.28f));
            } else if (walkTime >= 9.0f) {
                demo = false;
            }
        } else if (demo && !selecting) {
            // -sea sends the demo swimming instead of running laps.
            if (seaDemo) seaAutopilot(totalTime, moveDir, gait, demoDive, demoAscend);
            else         autopilot(totalTime, hero.state().pos, moveDir, gait, demoAim, demoFire);
            // With the hands free the demo shows the fists instead of the gun:
            // a rhythm of jabs with the odd heavy one, and the guard up between.
            if (unarmed) {
                const float beat = std::fmod(totalTime, 2.4f);
                demoPunch = (beat < 0.06f) || (beat > 0.75f && beat < 0.81f) ||
                            (beat > 1.50f && beat < 1.56f);
                demoGuard = !demoPunch && beat > 1.9f;
                demoAim = demoFire = false;
            }
        }
        if (walkNext < walkTo.size() && !selecting) {
            // -walkto: the controller's own input, held towards one point after another.
            const Vec3 to = walkTo[walkNext] - hero.state().pos;
            gait = 0;
            moveDir = normalizeSafe(Vec3(to.x, 0, to.z), Vec3(0, 0, 1));
            if (hasFlag(L"-trace")) {
                if (FILE* f = std::fopen("trace.log", "a")) {
                    std::fprintf(f, "%.2f  %.2f %.2f %.2f  ground %.2f fall %d air %d\n", totalTime, hero.state().pos.x, hero.state().pos.y,
                                 hero.state().pos.z, hero.groundHeight(), (int)heroFall.active(), (int)jumper.airborne());
                    std::fclose(f);
                }
            }
            if (lengthXZ(to) < 0.25f) {
                char line[96];
                std::snprintf(line, sizeof line, "walkto %zu at %.2f %.2f %.2f, %.1f s\n", walkNext, hero.state().pos.x,
                              hero.state().pos.y, hero.state().pos.z, totalTime);
                if (FILE* f = std::fopen("walkto.log", walkNext ? "a" : "w")) { std::fputs(line, f); std::fclose(f); }
                if (++walkNext == walkTo.size()) moveDir = Vec3();
            }
        }
        if (fate.locked()) {
            moveDir = Vec3();
            demoFire = demoPunch = demoAim = demoGuard = false;
        }

        // ---- talk ----------------------------------------------------------
        // E continues or uses a volume; Q is the second reply on a choice line.
        // Off a talk volume, the same key is the hospital desk.

        // What F would do here: a counter, a lift, the foreman's desk.
        placeHere = nullptr;
        if (newYork && !carplay.driving() && !carried() && busAboard < 0 && !taxi.seated()) {
            const Vec3 at = hero.state().pos;
            float best = 1e9f;
            for (const NyPlace& p : nycDetail.places) {
                if (p.use == NyUse::Seat || std::fabs(p.pos.y - at.y) > 1.5f) continue;
                const float d = lengthXZ(p.pos - at);
                if (d < p.radius && d < best) { best = d; placeHere = &p; }
            }
        }
        jobUse = win.keyPressed('E');
        jobNext = win.keyPressed('Q') && !ride.aboard();
        if (ride.aboard() && win.keyPressed('Q')) {
            if (ride.walks()) ride.climb(nycSeconds);
            else ride.other(nycSeconds);
        }
        jobChoice = -1;
        for (int k = 0; k < 3; ++k) if (win.keyPressed('1' + k)) jobChoice = k;

        if (!selecting && win.keyPressed('E')) {
            if (!story.state().prompt.empty() || story.state().talking() || !tales.state().s.prompt.empty() || tales.state().s.talking()) {}       // the story's
            else if (talk.nearUse() || talk.talking())
                talk.use();
            else if (fate.treat(heroHealth))
                heroWounds.reset();
        }
        if (!selecting && win.keyPressed('Q') && !story.state().talking() && !tales.state().s.talking()) talk.pick(1);
        if (!selecting && win.keyPressed('P')) navToCar = !navToCar;

        // ---- car -----------------------------------------------------------
        static bool scriptDoor = false;
        const bool scriptF = keyScript && footScript.holds('g'), pressedF = scriptF && !scriptDoor;      // -keys g: F, for a film
        scriptDoor = scriptF;
        const bool doorKey = pressedF || (entryDemo.car() && entryDemo.press(dt, carplay.driving(), carplay.entryActive())) ||
                             (entryDemo.seat() && entryDemo.pressSeat(dt, rest.seated())) || win.keyPressed('F') || (padOn && pad.pressed(PadButton::Y));
        if (!selecting && doorKey) {
            const bool busy = aboard() || seatUse().on() || carplay.approaching();
            const int bus = newYork && busAboard < 0 && !carplay.driving() && !fate.locked() && !busy &&
                                    !heroFall.active() ? fleet.boardable(hero.state().pos) : -1;
            TrainRide board_;
            const bool onFoot = newYork && busAboard < 0 && !carplay.driving() && !fate.locked() && !busy && !heroFall.active();
            const auto& shoreHas = shore.offers(nycSeconds, timeOfDay, hero.state().pos);
            const ShoreOffer* shoreHere = ShoreRides::within(shoreHas, hero.state().pos);
            char streetLine[160];
            if (newYork && (police.holding() || (!carried() && busAboard < 0 && !fate.locked() && !busy &&
                                                 (incidents.offer(streetLine, 160) || police.offer(streetLine, 160))))) {
                streetPress = true;
                fists.reset();
            } else if (char season_[128]; onFoot && seasonsLife.offer(season_, 128)) {          // first while he skates, or he could not leave the ice
                seasonPress = true;
                fists.reset();
            } else if (rest.on()) {
                rest.leave();
            } else if (cabRide.on()) {
                // The cab is left by paying for it.
            } else if (carplay.approaching() || carplay.entryActive()) {
                carplay.cancelBoard();
            } else if (shore.busy() || (onFoot && !carried() && shoreHere && shoreHere->open)) {
                shorePress = true;
                fists.reset();
            } else if (train.aboard()) {
                Vec3 off;
                if (train.leave(nycSeconds, off)) { hero.setGroundHeight(off.y); hero.teleport(off); }
                else underGame.sit(train);                                          // under:
            } else if (Vec3 off; ride.aboard()) {
                if (ride.leave(nycSeconds, off)) { ride = CityRide{}; hero.setGroundHeight(off.y); hero.teleport(off); heroProbe.refY = off.y; }
            } else if (boatAboard >= 0) {
                if (boats[boatAboard].land(sea, off)) { boatAboard = -1; hero.setGroundHeight(off.y); hero.teleport(off); heroProbe.refY = off.y; }
            } else if (onFoot && underGame.press()) {                              // under: a dollar for the music
                fists.reset();
            } else if (onFoot && TrainRide::find(nycSeconds, hero.state().pos, board_)) {
                train = board_;
                fists.reset();
            } else if (onFoot && CityRide::find(nycSeconds, hero.state().pos, ride)) {
                games.stop();
                fists.reset();
            } else if (onFoot && (boats[0].reach(hero.state().pos) || boats[1].reach(hero.state().pos))) {
                boatAboard = boats[0].reach(hero.state().pos) ? 0 : 1;
                games.stop();
                fists.reset();
            } else if (char tradeLine[128]; onFoot && !carried() && trade->offer(tradeLine, 128)) {      // trade:
                tradePress = true;
                fists.reset();
            } else if (char line_[128]; onFoot && events.offer(line_, 128)) {
                eventPress = true;
                fists.reset();
            } else if (onFoot && animals.offer(line_, 128)) {
                animalPress = true;
                fists.reset();
            } else if (const SceneOffer* deal = onFoot ? scenes.offerAt(hero.state().pos) : nullptr; deal && fate.cash() + deal->cash >= 0) {
                const SceneGive g = scenes.use(deal->id);
                fate.setCash(fate.cash() + g.cash);
                heroHealth = clampf(heroHealth + (float)g.health, 0.0f, 100.0f);
                if (g.say[0]) { const std::string s = g.say; journal.say(ToastKind::Info, L"", std::wstring(s.begin(), s.end())); }
                fists.reset();
            } else if (onFoot && games.playing() == CityGame::None &&
                       games.start(hero.state().pos, cam.forward(), (uint32_t)(nycSeconds * 60.0) + 1u)) {
                if (games.screen()) takeMouse(true);
                fists.reset();
            } else if (onFoot && pages && (!placeHere || pages->reach.page == HomePage::Caller) && pages->use(pagesFeed(dt), pagesOut)) {
                if (pages->isOpen()) takeMouse(true);
                fists.reset();
            } else if (char tower_[128]; onFoot && towersIn.offer(tower_, 128)) {  // towers:
                towerPress = true; fists.reset();  // towers:
            } else if (onFoot && placeHere) {
                if (placeHere->use == NyUse::Shop) {
                    shopMenu.open(shopAt((ShopKind)placeHere->id, placeHere->name));
                    if (const TradeSpot* s = trade->counter(placeHere->name)) shopMenu.owner = trade->town.owns(s->id()) ? "Your books" : "The owner";     // trade:
                    takeMouse(true);
                } else if (placeHere->use == NyUse::Work) {
                    board.open();
                    takeMouse(true);
                } else if (placeHere->use == NyUse::Lift) {
                    hero.setGroundHeight(placeHere->to.y);        // teleport keeps the old floor
                    hero.teleport(placeHere->to);
                    // Out of the car the way one goes: as that floor's own lift place looks.
                    float out = placeHere->yaw;
                    for (const NyPlace& p : nycDetail.places)
                        if (p.use == NyUse::Lift && length(p.pos - placeHere->to) < 2.5f) out = p.yaw;
                    hero.setYaw(out);
                    heroProbe.refY = placeHere->to.y;
                    refreshPool(placeHere->to);
                    interiors.snap(placeHere->to);
                    cam.setOrbit(hero.state().yaw, 0.12f);
                    cam.snap(hero.state());
                    gfx.postfx().resetHistory();
                }
            } else if (busAboard >= 0) {
                if (fleet.poses()[(size_t)busAboard + 1].doors) {
                    hero.teleport(fleet.stepOff(busAboard));
                    busAboard = -1;
                }
            } else if (bus >= 0) {
                busAboard = bus;
                fists.reset();
            } else if (carplay.driving()) {
                carplay.leave();            // out once it stands; the camera follows the body then
            } else if (CurbFound found; onFoot && !swimmer.swimming() && !jumper.airborne() && !pathOwns() &&
                       !carplay.nearDoor(hero.state().pos) && curb.find(hero.state().pos, 1.2f, found) && !found.clamped) {
                // Somebody's car at the kerb: his now. Whoever sees it may telephone.
                curb.take(found.place);
                CurbRoadCar b;
                b.model = found.model; b.look = found.look; b.paint = found.paint;
                const uint8_t broken = found.broken;
                if (streetFleetOn()) {
                    // One of the game's own: the whole of it, with its cabin. It is placed by its centre of mass.
                    const Vec3 ahead(std::sin(found.yaw), 0, std::cos(found.yaw));
                    carplay.setOwn(curbKind(b.model), curbSetup(b.model), found.pos - ahead * curbOrigin(b.model).z, found.yaw, b.paint, nullptr);
                    carplay.breakGlass(broken);
                } else carplay.setOwn(curbKind(b.model), curbSetup(b.model), found.pos, found.yaw, b.paint,
                    [&carStock, &cam, b, broken](Renderer& r, const CarPlay& c, bool depth) {
                        const Vehicle& v = c.car();
                        const Vec3 f = rotate(v.rotation(), Vec3(0, 0, 1)), side = rotate(v.rotation(), Vec3(1, 0, 0));
                        CurbPose p;
                        p.model = b.model; p.look = b.look; p.paint = c.paint();
                        p.pos = v.position() + rotate(v.rotation(), curbOrigin(b.model));
                        p.yaw = std::atan2(f.x, f.z);
                        p.pitch = std::asin(clampf(f.y, -1.0f, 1.0f)); p.roll = std::asin(clampf(side.y, -1.0f, 1.0f));
                        p.steer = v.wheel(0).steer; p.spin = v.wheel(0).spin;
                        p.moving = true; p.broken = broken;
                        const NyCarPane pane[4] = { NyCarPane::Screen, NyCarPane::Rear, NyCarPane::Left, NyCarPane::Right };
                        for (int i = 0; i < GlassCount; ++i) if (c.damage().glass(i).shattered) p.broken |= (uint8_t)(1 << (int)pane[i]);
                        for (int i = 0; i < 4; ++i) if (c.damage().tyre(i).inflation < 0.4f) p.flat |= (uint8_t)(1 << i);
                        if (c.headlights()) p.lit |= (uint8_t)(1 << (int)NyCarLamp::Head | 1 << (int)NyCarLamp::Tail);
                        if (c.braking() > 0.1f) p.lit |= (uint8_t)(1 << (int)NyCarLamp::Stop);
                        const float away = length(v.position() - cam.position());
                        carStock.draw(r, p, CurbCarStock::lodAt(away), away, !depth ? CurbPass::Scene : r.inDepthPrepass() ? CurbPass::Prepass : CurbPass::Shadow);
                    });
                poolAt = Vec3(1e9f, 0, 1e9f);
                refreshPool(hero.state().pos);        // the car is no longer a box in its own way
                stolenCar = true;
                plate = plate * 2654435761u + 11u;
                Witness seen[24];
                int nSeen = 0;
                for (const auto& w : street.people())
                    if (nSeen < 24 && lengthXZ(w->pos - found.pos) < 14.0f && (w->life * 2654435761u >> 29) == 0) seen[nSeen++].pos = w->pos + Vec3(0, 1.55f, 0);
                if (nSeen) { theftIn = 15.0f; theftSeen = seen[0]; theftAt = found.pos; }        // it takes a while to find a telephone
                if (carplay.beginBoard(hero.state().pos)) {
                    heroFall.reset();
                    hero.setDown(false);
                    swimmer.reset();
                    jumper.cancel(&hero);
                    heroVault.reset();
                    fists.reset();
                }
            } else if (!fate.locked() && !heroFall.active() &&
                       !swimmer.swimming() && !jumper.airborne() &&
                       !pathOwns() &&
                       carplay.nearDoor(hero.state().pos) &&
                       carplay.beginBoard(hero.state().pos)) {
                // A body on the floor or in the water is not getting in. And
                // once it is in, those two machines have to let go or the
                // seated pose loses to a swim or a knockdown.
                heroFall.reset();
                hero.setDown(false);
                swimmer.reset();
                jumper.cancel(&hero);
                heroVault.reset();
                heroWall.reset();
                fists.reset();
                // The camera stays on the body until it is actually in the
                // seat - cutting to the car while they are still opening the
                // door is the same teleport the climb is here to replace.
            } else if (!fate.locked() && !heroFall.active() && !swimmer.swimming() &&
                       !jumper.airborne() && !pathOwns() && !taxi.seated() &&
                       rest.begin(village.fixtures(), hero.state().pos, carplay.around())) {
                fists.reset();
                seatKeysFree = false;
            }
        }
        if (carplay.driving() && win.keyPressed('M') && !devpanel.visible()) {
            cockpitView = !cockpitView;
            cabinYaw = 0; cabinPitch = -.125f;
        }
        // 7: the parts of the car, once it stands.
        if (carplay.driving() && !carplay.entryActive() && carplay.canTune() && !pagesOpen() && !devpanel.visible() && !jobs.working() &&
            std::fabs(carplay.car().speed()) < 1.0f && (win.keyPressed('7') || (tunePage > 0.0f && totalTime >= tunePage))) {
            tunePage = 0.0f;
            tuneMenu.open(carplay.own() ? "A car from the kerb" : carName(carplay.kind()), carplay.stock(), !carplay.own());
            takeMouse(true);
        }
        if (win.keyPressed('M') || devBind.nextCar) {
            devBind.nextCar = false;
            if (!carplay.driving() && !carplay.entryActive()) {
                carKind = (carKind + 1) % (int)CarKind::Count;
                carplay.setKind((CarKind)carKind);
            }
        }
        // Straighten the panels, re-glaze it, put four good tyres on it - and
        // stand the fences back up, because otherwise the second run through
        // the same fence is over a gap. The crates go back on their marks
        // for the same reason.
        if (win.keyPressed('G') || devBind.repairWorld) {
            devBind.repairWorld = false;
            carplay.repair();
            barriers.reset();
            debris.clear();
            if (streetFalls) streetGame.reset();
            for (size_t i = 0; i < props.size(); ++i) {
                if (loose.ownsProp((int)i)) continue;
                if (!props[i].gone) continue;
                props[i].gone = false;
                obstacles[i] = Obstacle{ props[i].center, props[i].half };
                carBlocks[i] = SolidBox{ props[i].center, props[i].half };
                if (i < world.boxes.size()) {
                    world.boxes[i].mn = props[i].center - props[i].half;
                    world.boxes[i].mx = props[i].center + props[i].half;
                }
            }
            loose.reset();
            nav.resetWalkable(true);
            for (const Obstacle& o : obstacles)
                nav.stampSolid(o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0), o.half, 0.40f);
            for (int i = 0; i < loose.count(); ++i) {
                const DebrisPiece* d = loose.pieceOf(i);
                const int pi = loose.propOf(i);
                if (!d || pi < 0 || pi >= (int)props.size()) continue;
                props[(size_t)pi].center = d->pos;
                props[(size_t)pi].world = matScale(d->half * 2.0f) * d->matrix();
                if (pi < (int)world.boxes.size()) {
                    const Vec3 h = d->half;
                    world.boxes[(size_t)pi].mn = d->pos - h;
                    world.boxes[(size_t)pi].mx = d->pos + h;
                }
            }
        }

        const bool driving = carplay.driving();

        // ---- taxi ----------------------------------------------------------
        // J is hail / sit / pay. H is skip-journey. O turns the directory.
        // The yellow cab's fare lives in src/game/Taxi. Cash
        // is the same pocket Wasted already holds, so a hospital bill and a
        // ride come out of one wallet.
        auto hailCab = [&](float cash) {
            if (newYork) cabStops();
            taxi.hail(hero.state().pos, &taxiCab, 1, newYork && bigMap.hasMarker() ? 0 : -1, wanted.stars(), cash);
            if (!newYork || taxi.phase() != TaxiPhase::Hailing) return;
            // It turns up from round the corner the player has their back to.
            Vec3 stand;
            if (fleet.callCab(hero.state().pos, hero.state().pos - cam.forward() * 95.0f, stand)) taxi.setHailPoint(stand);
            else taxi.cancel();
            cabFor = -1;
        };
        if (pagesOut.hailCab) {
            pagesOut.hailCab = false;
            if (!driving && !fate.locked() && (taxi.phase() == TaxiPhase::Idle || taxi.phase() == TaxiPhase::Refused)) hailCab((float)fate.cash());
        }
        // One that stands behind a wreck out of sight is not waited for: another takes the call.
        if (newYork && taxi.phase() == TaxiPhase::Hailing && fleet.cabStill() > 40.0f) {
            const Vec3 off = fleet.cab().pos() - hero.state().pos;
            if (lengthXZ(off) > 90.0f || (lengthXZ(off) > 45.0f && dot(off, cam.forward()) < 0.0f)) {
                Vec3 stand;
                fleet.loseCab();
                if (fleet.callCab(hero.state().pos, hero.state().pos - cam.forward() * 95.0f, stand)) taxi.setHailPoint(stand);
                else taxi.cancel();
            }
        }
        taxiCab.free = !taxi.hired();
        if (!driving && !fate.locked() && !carplay.entryActive()) {
            float pocket = (float)fate.cash();
            const bool cabKey = entryDemo.cab() && !cabRide.on() && totalTime > 0.4f &&
                                taxi.phase() != TaxiPhase::Riding && taxi.phase() != TaxiPhase::Hailing && !entryDemo.rode;
            const bool cabPay = entryDemo.cab() && cabRide.seated() && taxi.phase() == TaxiPhase::Arrived;
            if (win.keyPressed('J') || cabKey || cabPay) {
                if (taxi.phase() == TaxiPhase::Idle || taxi.phase() == TaxiPhase::Refused)
                    hailCab(pocket);
                else if (taxi.phase() == TaxiPhase::Boarding) {
                    // Round to the door beside the driver, and in. Straight into
                    // the seat only if that door has no room to open.
                    seatKeysFree = false;
                    if (cabRide.on()) cabRide.leave();
                    else if (lengthXZ(hero.state().pos - taxiCab.pos) <= taxi.cfg.boardRadius && !rest.on() &&
                             !heroFall.active() && !cabRide.begin(hero.state().pos, carplay.around()))
                        cabRide.sitIn();
                }
                else if (taxi.phase() == TaxiPhase::Arrived) {
                    if (const float had = pocket, asks = taxi.meter(); taxi.pay(pocket)) {
                        flow.cabby.paid(asks, (float)(had - pocket));                                      // flow:
                        fate.setCash((int)pocket);
                        cabRide.leave();
                        entryDemo.rode = true;
                    }
                }
            }
            if (win.keyPressed('H')) {
                Vec3 drop;
                if (taxi.skip(pocket, drop)) {
                    fate.setCash((int)pocket);
                    if (newYork) { cabRide.reset(); hero.setGroundHeight(drop.y); hero.teleport(drop); }     // the fleet has the cab
                    else if (cabRide.seated()) cabRide.leave();      // by the door, there
                    else { cabRide.reset(); hero.teleport(drop); }
                    taxiCab.pos = drop;
                }
            }
            if (win.keyPressed('O'))
                taxi.cycleDest(1, hero.state().pos);
        }
        if (taxiDemo && taxi.phase() == TaxiPhase::Idle && totalTime < 0.25f &&
            !driving && fate.cash() >= 4) {
            hailCab((float)fate.cash());
        }
        if (taxiDemo && newYork && taxi.phase() == TaxiPhase::Boarding) taxi.board(fleet.poses()[0].pos);

        CarInput drv;
        if (!driving) { driveInput.reset(); driveCam.reset(); }
        if (driving) {
            // On foot the same keys mean walking, so the whole mapping swaps
            // over rather than being shared (game/DriveInput.h).
            DriveKeys held;
            if (win.mouseCaptured()) {
                held.ahead = win.keyDown('W');
                held.back  = win.keyDown('S');
                held.left  = win.keyDown('A');
                held.right = win.keyDown('D');
                held.hand  = win.keyDown(VK_SPACE);
            }
            // `-keys` drives as well: w a s d, and j for Space.
            held.ahead = held.ahead || footScript.holds('w');
            held.back  = held.back  || footScript.holds('s');
            held.left  = held.left  || footScript.holds('a');
            held.right = held.right || footScript.holds('d');
            held.hand  = held.hand  || footScript.holds('j');
            DriveSticks sticks;
            if (padOn) {
                const PadDrive p = pad.asDrive();
                sticks.ahead = p.throttle; sticks.back = p.brake; sticks.steer = p.steer; sticks.hand = p.handbrake;
            }
            driveInput.tune.counterSteer = settings.on(Opt::SteerHelp);
            drv = driveInput.update(dt, held, sticks, DriveSense::of(carplay.car()));
            if (demo || entryDemo.throttle()) drv = CarInput();     // somebody else drives
            if (demo) carAutopilot(totalTime, carplay.car().speed(), dt, carDemo, drv);
            if (entryDemo.throttle()) drv.throttle = 0.6f;
            if (carScript && !keyScript) { drv = CarInput(); drv.steer = carAt[4]; drv.throttle = carAt[5]; }
            if (autoDrive && bigMap.hasMarker()) {
                if (autoFor.x != bigMap.marker().x || autoFor.z != bigMap.marker().z) {
                    autoFor = bigMap.marker();
                    std::vector<int> ways;
                    float s0 = 0, s1 = 0;
                    std::vector<RoutePoint> line;
                    if (bigMap.findPath(carplay.car().position(), carplay.cameraState().yaw, true, autoFor, ways, s0, s1))
                        line = bigMap.driveLine(ways, s0, s1);
                    autoWheel.set(line);
                }
                for (int i = 0; i < crowd.count(); ++i) autoWheel.watch(carplay.car(), crowd.actor(i).pos(), 0.4f);
                for (int i = 0; i < traffic.count(); ++i) autoWheel.watch(carplay.car(), traffic.car(i).pos, 1.6f);
                autoWheel.drive(carplay.car(), drv);
            }
            carplay.autoGear(drv);
            if (win.keyPressed('C')) dash.next();
            if (win.keyPressed('X')) dash.prev();

            moveDir = Vec3(0, 0, 0);          // the body is a passenger now
            gait = 1;
        } else if (carplay.approaching() || carplay.entryActive()) {
            // The way to the door and the climb have the legs. The movement
            // keys take them back, if they went down after the door key did;
            // on the way out a held key will do.
            const bool keys = lengthXZ(moveDir) > 0.05f && !demo;
            if (!keys) boardKeysFree = true;
            if (keys && (boardKeysFree || !carplay.boarding()) &&
                (carplay.approaching() || carplay.walkOff()))
                carplay.cancelBoard();
            else if (carplay.approaching() && !heroFall.active() && !swimmer.swimming())
                moveDir = carplay.approach(dt, hero.state(), pose, gait);
            else {
                if (carplay.approaching()) carplay.cancelBoard();
                moveDir = Vec3(0, 0, 0);
                gait = 1;
            }
        } else {
            boardKeysFree = false;
        }
        helm = BoatHelm{};
        if (boatAboard >= 0) {
            helm.ahead = (win.keyDown('W') ? 1.0f : 0.0f) - (win.keyDown('S') ? 1.0f : 0.0f);
            helm.turn = (win.keyDown('D') ? 1.0f : 0.0f) - (win.keyDown('A') ? 1.0f : 0.0f);
        }
        if (ride.walks()) ride.walk(nycSeconds, dt, moveDir * 1.5f);
        if (train.aboard()) train.walk(nycSeconds, dt, moveDir * 1.4f);             // under:
        if (seatUse().on()) {
            // The same bargain as with the car: the way there has the legs, and
            // the movement keys take them back once they have been let go of.
            SeatUse& seat = seatUse();
            const bool keys = lengthXZ(moveDir) > 0.05f && !demo;
            if (!keys) seatKeysFree = true;
            if (police.holding() || heroFall.active() || swimmer.swimming()) seat.reset();
            else if (keys && seatKeysFree) {
                if (!seat.walkOff()) { moveDir = Vec3(0, 0, 0); gait = 1; }
            } else {
                moveDir = Vec3(0, 0, 0);
                if (seat.walking()) moveDir = seat.approach(dt, hero.state(), pose, gait);
            }
        } else if (taxi.seated() || busAboard >= 0 || carried() || police.holding()) {
            moveDir = Vec3(0, 0, 0);
            gait = 1;
        }

        if (!devpanel.visible() && fate.phase() == WastedPhase::Alive) {
            if (win.keyPressed('Z')) {
                if (phone.phase() == PhonePhase::Ringing) {
                    if (win.keyDown(VK_SHIFT)) phone.decline();
                    else phone.answer();
                } else if (phone.phase() == PhonePhase::Call ||
                           phone.phase() == PhonePhase::Dialing) {
                    phone.hangup();
                } else if (pages) {
                    if (win.keyDown(VK_SHIFT)) {
                        if (!carplay.driving()) pages->openPhoto(pagesFeed(dt));
                    } else pages->handset.open();
                    if (pages->isOpen()) takeMouse(true);
                } else if (phone.phase() == PhonePhase::Idle && win.keyDown(VK_SHIFT)) {
                    phone.cycle(1);
                } else {
                    phone.toggle();
                }
            }
            if (win.keyPressed('I') && phone.phase() == PhonePhase::Idle)
                phone.callSelected();
        }
        if (phoneDemo && totalTime >= 0.45f && totalTime < 0.45f + dt &&
            phone.phase() != PhonePhase::Ringing &&
            phone.phase() != PhonePhase::Call)
            phone.ring(0);
        phone.update(dt, wanted.stars());
        if (pages) { pages->update(pagesFeed(dt), pagesOut); pagesDone(); }
        {
            Vec3 pin;
            if (phone.consumePin(pin)) {
                havePhonePin = true;
                phonePin = pin;
            }
        }

        {
            GarageCar gc;
            const Vehicle& v = carplay.car();
            gc.pos   = v.position();
            gc.yaw   = quatYawOf(v.rotation());
            gc.speed = std::fabs(v.speed());
            gc.halfL = v.spec.bodyLength * 0.5f;
            gc.halfW = v.spec.bodyWidth * 0.5f;
            gc.kind  = (int)carplay.kind();
            gc.wreck = carplay.severity();
            garage.sense(dt, &gc, hero.state().pos, !driving && !carplay.entryActive());
            if (!devpanel.visible() && fate.phase() == WastedPhase::Alive &&
                win.keyPressed('8')) {
                if (driving && garage.canStore()) {
                    garage.store(gc);
                } else if (!driving && !carplay.entryActive() && garage.canTake()) {
                    GarageCar out;
                    if (garage.takeLast(out)) {
                        const int k = out.kind;
                        if (k >= 0 && k < (int)CarKind::Count) {
                            carKind = k;
                            carplay.setKind((CarKind)k);
                            const GarageBooth& bay = garage.booth();
                            carplay.place(Vec3(bay.center.x, 0.0f, bay.center.z), bay.yaw);
                        }
                    }
                }
            }
        }

        // P: follow an A* path to the parked car. WASD, a demo lap, or a seat
        // takes the legs back. The grid is restamped so a demolished crate
        // opens the hole it left.
        if (navToCar && !selecting && !demo && !driving && !carplay.entryActive()) {
            if (lengthXZ(moveDir) > 0.05f) {
                navToCar = false;
                navFollow.clear();
            } else {
                navRepath -= dt;
                if (navFollow.path().empty() || navFollow.arrived() || navRepath <= 0.0f) {
                    nav.resetWalkable(true);
                    for (const Obstacle& o : obstacles)
                        nav.stampSolid(o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0), o.half, 0.40f);
                    NavPath path;
                    if (nav.findPath(hero.state().pos, carplay.car().position(), path)) {
                        navFollow.setPath(path);
                        navRepath = 0.45f;
                    } else {
                        navToCar = false;
                        navFollow.clear();
                    }
                }
                moveDir = navFollow.steer(hero.state().pos);
                if (navFollow.arrived()) {
                    navToCar = false;
                    navFollow.clear();
                }
                if (lengthXZ(moveDir) > 0.05f && gait < 1) gait = 1;
            }
        }

        // ---- simulate ------------------------------------------------------
        // Weather first: it decides how much grip the character has this frame
        // and which way the wind is pushing the bullets.
        weather.update(dt, cam.position(), cam.forward());
        // The water in the street, right after the rain that feeds it. Whoever
        // moves through it later in the frame calls streetWater.push().
        {
            const float len = length(weather.out().wind);
            if (streetWaterSettle) { streetWater.settle(weather.rainRate()); streetWaterSettle = false; }
            if (streetWaterFill >= 0.0f) { streetWater.setFill(streetWaterFill); streetWaterFill = -1.0f; }
            streetWater.update(dt, cam.position(), weather.rainRate(), weather.temperature(), len);
        }
        refreshRainWorld(rainWorld, rainLinks, cam.position());     // rain: people
        guardAfter("weather");
        feetGround = ground.sample(hero.state().pos);
        // Whether the player is on a road in the air. Everything below reads the
        // same sample, so this is the one place that has to know.
        heroProbe.refY = hero.state().pos.y;
        heroProbe.refX = hero.state().pos.x;
        heroProbe.refZ = hero.state().pos.z;
        bool heroOnDeck = false;
        if (newYork) {
            if (towersIn.version() != towerSolids) { towerSolids = towersIn.version(); poolAt = Vec3(1e9f, 0, 1e9f); }  // towers:
            heroProbe.tops = towersIn.tops() ? towersIn.tops() : NyRelief::on() ? &liftedTops : &nycTops;  // towers:
            // A parked car in the way of one that moves is a body before it is reached, not a wall.
            if (curbKnocks(curb, traffic, carplay.bodyHull())) poolAt = Vec3(1e9f, 0, 1e9f);
            if (!knocks.empty() && (knockLeft -= dt) <= 0.0f) nextKnock();
            refreshPool(driving ? carplay.car().position() : hero.state().pos);
            if (NyRelief::on()) for (Obstacle& o : obstacles) o.land = Land::streetAt(o.center.x, o.center.z);       // relief: what stands on a hill is a wall there
            float up;
            const Vec3 at = hero.state().pos;
            heroProbe.onFloor = false;
            const Room* inside = nullptr;
            for (const Room& r : nycRooms)
                if (r.contains(at + Vec3(0, 1, 0)) && (!inside || r.volume() < inside->volume())) inside = &r;
            if (towersIn.inside()) inside = towersIn.room();  // towers:
            interiors.setOpenRoom(inside);
            if (nycTops.noGround(at.x, at.z, at.y)) feetGround.height = GroundProbe::kDeep;
            if (heroProbe.raised(at.x, at.z, up) && up > feetGround.height + 0.01f) {
                feetGround.feel = groundFeel(Surface::Concrete);
                feetGround.height = up;
                feetGround.normal = Vec3(0, 1, 0);
                heroOnDeck = true;
                hero.setGroundHeight(up);
            }
            heroProbe.onFloor = busAboard >= 0 || carried();
            if (heroProbe.onFloor) {
                feetGround.height = heroProbe.floor = train.aboard() ? train.where(nycSeconds).y : ride.aboard() ? ride.where(nycSeconds).y
                                                    : shore.busy() ? hero.state().pos.y
                                                    : boatAboard >= 0 ? boats[boatAboard].feet().y - (boats[boatAboard].sits() ? 0.92f : 0.0f)
                                                    : fleet.aboard(busAboard).y;
                feetGround.normal = Vec3(0, 1, 0);
                heroOnDeck = true;
                hero.setGroundHeight(feetGround.height);
            } else if (float lift; towersIn.rides(at, lift)) {  // towers:
                heroProbe.onFloor = true; feetGround.height = heroProbe.floor = lift; feetGround.normal = Vec3(0, 1, 0);  // towers:
                heroOnDeck = true; hero.setGroundHeight(lift);  // towers:
            }
        }
        // rain: people. The puddle under him, not the average one; soles that come
        // in wet slide on a floor that is not (on a wet one it is counted already).
        const bool heroInside = driving || interiors.indoors();
        const float heroMM = swimmer.swimming() || heroInside || heroOnDeck ? 0.0f : rainWorld.depthMM(hero.state().pos.x, hero.state().pos.z);
        const float streetGrip = shoeGrip(weather.traction(), &rainWorld, heroMM, feetGround.feel.surface, heroRoof);
        hero.setWade(jumper.airborne() ? 0.0f : heroMM);
        hero.setTraction(combinedTraction(streetGrip, feetGround.feel));
        if ((heroRoofT -= dt) <= 0.0f) { heroRoofT = 0.2f; heroRoof = heroInside || carried() || busAboard >= 0 || shops.umbrella() || weather.sheltered(hero.state().pos + Vec3(0, 1.2f, 0)); }
        if (heroRoof && !driving) hero.soak(0.30f * heroWet.at(WetZone::Shoes) * (1.0f - weather.wetness()));
        {
            WetAir air;
            air.rainMMH = weather.rainRate(); air.airC = weather.temperature();
            air.wind = length(weather.out().wind); air.speed = driving ? 0.0f : hero.state().speed;
            air.roof = heroRoof;
            if (swimmer.swimming()) heroWet.sink(1.0f);
            heroWet.update(dt, air);
        }
        hero.setGroundNormal(feetGround.normal);
        hero.setWind(weather.windAt(hero.state().pos + Vec3(0.0f, heroBody.comHeight(), 0.0f)));
        loco.setFeel(feetGround.feel);
        wsys.setWind(weather.out().wind);
        if (weather.thunder().fired) {
            const ThunderEvent& th = weather.thunder();
            Vec3 strike = cam.position() + th.direction * th.distance;
            strike.y = 0.0f;
            startleAll(strike, 80.0f + 160.0f * th.loudness,
                             0.50f + 0.50f * th.loudness);
            earMix.clap(strike, th.loudness * settings.volume(Opt::VolumeWeather));
        }

        // The sea state is the weather's: the wind builds the waves, and the
        // water engine follows it with the lag a real sea has. Rain stipples
        // the surface on top of whatever the swell is doing.
        water.setWind(weather.out().wind);
        water.setRain(1.0f - std::exp(-weather.rainRate() / 7.0f));
        water.update(dt, cam.position());
        plants.update(dt, weather.windField(), cam.position());

        // Fire after the weather: rain and wind are this frame's, and a
        // leaking tank pours before the spark is asked whether it takes.
        trackFireWindow(fires, ground, hero.state().pos);
        fires.setWetness(weather.wetness());
        fires.setRain(saturate(weather.rainRate() / 12.0f));
        fires.setWind(weather.out().wind);
        if (carplay.damage().onFire()) {
            const Vec3 tank = carplay.car().position();
            fires.setFuelDisk(tank, 2.2f, FuelKind::Petrol, 0.70f, weather.wetness());
            fires.igniteAt(tank, 2.4f, 0.85f);
        }
        fires.update(dt);

        // The car drinks the same two numbers as the character: in a blizzard
        // it slides for the same reason he does, and the storm blows it about.
        // rain: cars - the wheels feel the puddles themselves, so the number for
        // the whole map comes without them.
        const float roadRain = saturate(weather.rainRate() / 25.0f);
        carplay.setStreetWater(&streetWater, kCarObstacleId);
        carplay.setRain(weather.wetness(), roadRain);
        carProbe.refY = carplay.car().position().y - carplay.car().spec.cgHeight;
        {
            ExhaustAir air;
            air.wind = weather.out().wind; air.degrees = weather.temperature(); air.rain = roadRain;
            carplay.exhaust.begin(cam.position(), air);
        }
        carplay.update(dt, drv, gripWithoutPuddles(weather), weather.out().wind);
        bikeStep(dt);
        if (newYork) {
            // The parapets. Decks says how far out of line the body is and which way
            // the edge runs here; the car gives up the speed into it and a little of
            // the speed along it.
            Vehicle& v = carplay.car();
            holdOnDeck(v, nyc.decks(), v.position().y - v.spec.cgHeight + 0.15f);
            if (streetFalls) {                                      // street things:
                const MovingHull h = carplay.bodyHull();
                const StreetCar sc{ h.center, h.half, h.rot, h.vel, h.angVel, h.mass };
                streetProbe.refY = v.position().y - v.spec.cgHeight;
                ULONG64 cyc0 = 0, cyc1 = 0;
                if (!knocks.empty()) QueryThreadCycleTime(GetCurrentThread(), &cyc0);
                const StreetPush p = streetGame.update(dt, &sc, cam.position(), cam.forward(), weather.out().wind);
                if (p.any) ++streetPushes;
                if (p.any) v.setBodyState(v.position() + p.dx, normalize(Quat::rotY(p.dyaw) * v.rotation()), v.velocity() + p.dv, v.angularVel() + Vec3(0, p.dw, 0));
                if (!knocks.empty()) {
                    QueryThreadCycleTime(GetCurrentThread(), &cyc1);        // our own work, whoever else wants the processor
                    knockTook += lengthXZ(p.dv);
                    const auto& st = streetGame.hit().stats();
                    if (lengthXZ(p.dv) > 0.8f || st.ms > 4.0f) {
                        std::fprintf(stderr, "knock   %.2f s: car %.1f %.1f at %.1f km/h, took %.1f; %.1f ms (planting %.1f, %.1f M cycles), planted %d, awake %d;", totalTime, v.position().x, v.position().z,
                                     lengthXZ(v.velocity()) * 3.6f, lengthXZ(p.dv) * 3.6f, st.ms, st.plantMs, (double)(cyc1 - cyc0) * 1e-6, st.planted, st.awake);
                        for (const StreetPiece& q : streetGame.hit().pieces())
                            if (lengthXZ(q.pos - v.position()) < 6.0f) std::fprintf(stderr, " %s%d %.1f %.1f %.1f", streetName(streetGame.hit().thing(q.thing).kind), q.piece, q.pos.x, q.pos.y, q.pos.z);
                        std::fprintf(stderr, "\n");
                    }
                    const float ms = streetGame.hit().stats().ms;
                    knockMs += ms; ++knockFrames; knockWorst = std::max(knockWorst, ms); knockLow = std::min(knockLow, lengthXZ(v.velocity()));
                }
                if (p.energy > 450.0f) carplay.takeBlast(p.at, p.energy * 0.22f, 0.50f);
                int heard = 0;
                for (const StreetNews& n : streetGame.hit().news) {
                    if (n.kind == StreetNews::Down) startleAll(n.at, 14.0f + std::min(p.energy * 0.0015f, 24.0f), 0.6f);
                    if (heard < 5) { earMix.impact(n.at, n.kind == StreetNews::Down ? std::max(p.energy, 250.0f) : n.energy * 3.0f); ++heard; }
                }
                streetGame.hit().news.clear();
            }

            // The city's own vehicles: they brake for what is in front of them, and
            // what still runs into one is held off.
            fleet.watch(v.position() - Vec3(0, v.spec.cgHeight, 0), v.velocity(), 0.5f * v.spec.bodyLength, 0.5f * v.spec.bodyWidth);
            if (!driving && busAboard < 0 && !taxi.seated()) fleet.watch(hero.state().pos, hero.state().velocity, 0.4f, 0.4f);
            for (int i = 0; i < crowd.count(); ++i) fleet.watch(crowd.actor(i).pos(), Vec3(), 0.4f, 0.3f);
            for (int i = 0; i < traffic.count(); ++i) {
                const TrafficCar& tc = traffic.car(i);
                fleet.watch(tc.pos - Vec3(0, tc.cgHeight, 0), tc.wrecked() ? tc.vel : tc.forward() * tc.speed, tc.halfLength, tc.halfWidth);
            }
            service.seenBy(fleet);
            for (const EventGate& g : events.gates())
                if (lengthXZ(g.pos - cam.position()) < 400.0f) fleet.watch(g.pos, Vec3(), 0.6f, g.halfWidth);
            fleet.update(dt);
            for (const FleetPose& p : fleet.poses())
                if (lengthXZ(p.pos - v.position()) < 14.0f) holdOffFleet(v, p);
            service.seeTraffic(traffic);
            service.seeFleet(fleet);
            service.seeCar(v.position() - Vec3(0, v.spec.cgHeight, 0), v.velocity(), rotate(v.rotation(), Vec3(0, 0, 1)),
                           0.5f * v.spec.bodyLength, 0.5f * v.spec.bodyWidth);
            if (!driving && busAboard < 0 && !taxi.seated()) service.seePerson(hero.state().pos, hero.state().velocity);
            for (int i = 0; i < crowd.count(); ++i) service.seePerson(crowd.actor(i).pos(), Vec3());
            service.update(dt, timeOfDay, cam.position());
            service.holdOff(v);
            // `-servicecam`: view n of `-cam` stands by a working vehicle of kind n instead.
            if (serviceCam) {
                const ServiceUnit* best = nullptr;
                for (const ServiceUnit& u : service.units())
                    if (u.out() && (int)u.kind == (int)camViewAt % kWagonKinds &&
                        (!best || lengthSq(u.state.pos - hero.state().pos) < lengthSq(best->state.pos - hero.state().pos))) best = &u;
                if (best) {
                    const float away = 5.0f + 1.7f * wagonSize(best->kind).half;
                    const Vec3 f(std::sin(best->state.yaw), 0, std::cos(best->state.yaw)), r(f.z, 0, -f.x);
                    cam.setFixedView(best->state.pos + f * (0.8f * away) - r * (0.55f * away) + Vec3(0, 2.9f, 0), best->state.pos + Vec3(0, 1.1f, 0), 0.0f);
                }
            }
        }
        dash.update(dt, carplay.driving() || shops.radio(), wanted.stars());
        if (carplay.driving() != driving) cameraFollowsCar(carplay.driving());
        if (carplay.consumeEntryFinished() && !carplay.driving()) {
            hero.setGroundHeight(carplay.entryFeet().y);
            hero.teleport(carplay.entryFeet());
            hero.setYaw(carplay.entryYaw());
            loco.reset(hero.state());
            Vec3 torn;
            if (carplay.consumeThrown(torn)) heroFall.knock(hero, torn * 0.8f, 0.9f);
            // The sill is a step down onto whatever the weather left.
            // Dry tarmac is a step; ice or a bad leg is not.
            if (!heroFall.active() &&
                (hero.traction() < 0.50f || heroWounds.limp() > 0.42f)) {
                heroFall.trip(hero, clampf(0.30f
                    + 0.42f * (1.0f - hero.traction())
                    + 0.28f * heroWounds.limp(), 0.28f, 1.05f));
            }
        }
        rest.update(dt);
        for (SeatUse* s : { (SeatUse*)&rest, (SeatUse*)&cabRide }) {
            if (!s->consumeFinished()) continue;
            hero.teleport(s->feet());
            hero.setYaw(s->yaw());
            loco.reset(hero.state());
        }
        for (const BodyImpact& im : carplay.impacts()) {
            if (im.energy > 450.0f)
                startleAll(im.point, 16.0f + std::min(im.energy * 0.0035f, 36.0f), 0.65f);
            if (im.energy > 280.0f)
                earMix.impact(im.point, im.energy);
        }

        // ---- the traffic ---------------------------------------------------
        // What the traffic has to brake for, rebuilt every frame: the player's
        // car, the player on foot, and everybody in the crowd. The module never
        // hears the words "crowd" or "player" - it is handed circles with ids,
        // and it hands the ids back when it hits one of them.
        // The same list the other way round: what somebody on foot has coming at
        // them. The player's car is in it whether or not there is any traffic -
        // it is the one car that is always on the street.
        streetCars.clear();
        {
            const Vehicle& pv = carplay.car();
            VehicleSense s;
            s.pos = Vec3(pv.position().x, newYork ? pv.position().y - pv.spec.cgHeight : 0.0f, pv.position().z);
            s.vel = pv.velocity();
            s.fwd = normalizeSafe(Vec3(pv.forward().x, 0.0f, pv.forward().z), Vec3(0, 0, 1));
            s.pred1 = s.pos + s.vel;
            s.pred2 = s.pos + s.vel * 2.0f;
            s.halfLength = pv.spec.bodyLength * 0.5f;
            s.halfWidth  = pv.spec.bodyWidth * 0.5f;
            // As a solid: the whole body is the bodywork, not the circle the
            // traffic used to be told about. Its driver (or the body climbing
            // in) is the one person it never shoves.
            s.bodyVel = Vec3(pv.velocity().x, 0.0f, pv.velocity().z);
            s.yawRate = pv.angularVel().y;
            s.bumper = pv.spec.groundClearance + 0.35f;
            if (driving || carplay.entryActive()) s.rider = 0;
            streetCars.push_back(s);
        }
        for (int i = 0; i < remotes.count(); ++i) {
            const RemoteBody* rb = remotes.at(i);
            if (!rb || !rb->driving) continue;
            const ChassisSpec spec = carChassis(rb->carKind);
            const Vec3 p = rb->ctrl.state().pos;
            const Vec3 v = rb->ctrl.state().velocity;
            const float yaw = rb->ctrl.state().yaw;
            VehicleSense s;
            s.pos = Vec3(p.x, Land::streetAt(p.x, p.z), p.z);                                   // relief:
            s.vel = v;
            s.fwd = Vec3(std::sin(yaw), 0.0f, std::cos(yaw));
            s.pred1 = s.pos + s.vel;
            s.pred2 = s.pos + s.vel * 2.0f;
            s.halfLength = spec.bodyLength * 0.5f;
            s.halfWidth  = spec.bodyWidth * 0.5f;
            s.bodyVel = Vec3(v.x, 0.0f, v.z);
            s.bumper = spec.groundClearance + 0.35f;
            streetCars.push_back(s);
        }

        if (newYork)
            for (size_t i = 0; i < fleet.poses().size(); ++i) {
                const FleetPose& p = fleet.poses()[i];
                VehicleSense s;
                s.pos = p.pos;
                s.fwd = p.forward();
                s.vel = s.bodyVel = s.fwd * p.speed;
                s.pred1 = p.pos + s.vel;
                s.pred2 = p.pos + s.vel * 2.0f;
                s.halfLength = p.halfLength;
                s.halfWidth = p.halfWidth;
                s.bumper = 0.55f;
                s.blinker = (float)p.blinker;
                if ((i == 0 && taxi.seated()) || (int)i == busAboard + 1) s.rider = 0;
                streetCars.push_back(s);
            }

        if (newYork) service.senses(streetCars);

        trafficObstacles.clear();
        if (newYork) {
            service.obstacles(trafficObstacles);
            flow.obstacles(trafficObstacles);                // flow:
            for (const CurbBlock& b : curb.blocks()) {
                TrafficObstacle o;
                o.pos = b.pos; o.vel = b.vel; o.fwd = b.fwd; o.vehicle = true;
                o.halfLength = b.halfLength; o.halfWidth = b.halfWidth; o.radius = b.halfLength; o.mass = 1400.0f;
                trafficObstacles.push_back(o);
            }
            for (const EventGate& g : events.gates()) {
                if (lengthXZ(g.pos - cam.position()) > 260.0f) continue;
                TrafficObstacle o;
                o.pos = g.pos; o.radius = g.halfWidth; o.vehicle = true;
                o.fwd = Vec3(g.fwd.z, 0, -g.fwd.x);
                o.halfLength = g.halfWidth; o.halfWidth = 0.3f;
                trafficObstacles.push_back(o);
            }
            animalSpots.clear();
            animals.bodies(animalSpots);
            for (const EventSpot& a : animalSpots) {
                TrafficObstacle o;
                o.pos = a.pos; o.radius = a.radius;
                trafficObstacles.push_back(o);
            }
        }
        for (size_t i = 0; newYork && i < fleet.poses().size(); ++i) {
            const FleetPose& p = fleet.poses()[i];
            TrafficObstacle o;
            o.pos = p.pos;
            o.vel = p.forward() * p.speed;
            o.radius = 0.5f * std::max(2.0f * p.halfWidth, p.halfLength * 1.44f);
            o.vehicle = true;
            o.fwd = p.forward();
            o.halfLength = p.halfLength;
            o.halfWidth = p.halfWidth;
            o.mass = p.mass;
            trafficObstacles.push_back(o);
        }
        if (kTrafficCars > 0) {
            const Vehicle& pv = carplay.car();
            TrafficObstacle car;
            car.pos = Vec3(pv.position().x, newYork ? pv.position().y - pv.spec.cgHeight : 0.0f, pv.position().z);
            car.vel = pv.velocity();
            car.radius = 0.5f * std::max(pv.spec.bodyWidth, pv.spec.bodyLength * 0.72f);
            car.id = kCarObstacleId;
            car.vehicle = true;
            // The box it is, for the contact itself; the circle above stays
            // what the drivers brake for.
            car.fwd = normalizeSafe(Vec3(pv.forward().x, 0.0f, pv.forward().z), Vec3(0, 0, 1));
            car.halfLength = pv.spec.bodyLength * 0.5f;
            car.halfWidth = pv.spec.bodyWidth * 0.5f;
            car.mass = pv.spec.mass;
            trafficObstacles.push_back(car);

            if (!driving) {
                TrafficObstacle me;
                me.pos = hero.state().pos;
                me.vel = hero.state().velocity;
                me.radius = kPlayerRadius;
                me.id = kPlayerEntity;
                trafficObstacles.push_back(me);
            }
            for (int i = 0; i < crowd.count(); ++i) {
                const Actor& a = crowd.actor(i);
                TrafficObstacle p;
                p.pos = a.pos();
                p.vel = a.ctrl.state().velocity;
                p.radius = a.radius;
                p.id = a.entity;
                trafficObstacles.push_back(p);
            }
            for (int i = 0; i < remotes.count(); ++i) {
                const RemoteBody* rb = remotes.at(i);
                if (!rb) continue;
                TrafficObstacle o;
                o.pos = rb->ctrl.state().pos;
                o.vel = rb->ctrl.state().velocity;
                o.id = rb->entity;
                if (rb->driving) {
                    const ChassisSpec spec = carChassis(rb->carKind);
                    o.radius = 0.5f * std::max(spec.bodyWidth, spec.bodyLength * 0.72f);
                    o.vehicle = true;
                    const float yaw = rb->ctrl.state().yaw;
                    o.fwd = Vec3(std::sin(yaw), 0.0f, std::cos(yaw));
                    o.halfLength = spec.bodyLength * 0.5f;
                    o.halfWidth = spec.bodyWidth * 0.5f;
                    o.mass = spec.mass;
                } else {
                    o.radius = rb->radius;
                }
                trafficObstacles.push_back(o);
            }
            if (newYork) {
                auto step = [&](const Vec3& pos, const Vec3& vel, float half, float wide) {
                    TrafficObstacle o;
                    o.pos = pos; o.vel = vel; o.radius = std::max(half, wide);
                    trafficObstacles.push_back(o);
                };
                for (const PoliceRoadUser& r : police.inRoad()) step(r.pos, r.vel, r.half, r.wide);
                for (const IncidentRoadUser& r : incidents.inRoad()) step(r.pos, r.vel, r.half, r.wide);
                for (const auto& r : minds.inRoad()) step(r.pos, r.vel, 0.35f, 0.35f);
            }
            // A deer in the road is the same kind of circle a person is: the
            // traffic already brakes for those, it has never needed to know
            // they had four legs.
            for (int i = 0; i < wildlife.count(); ++i) {
                const WildAnimal& a = wildlife.at(i);
                if (!a.alive) continue;
                TrafficObstacle o;
                o.pos = a.body.pos();
                o.vel = a.body.st.vel;
                o.radius = a.body.radius + 0.15f;
                o.id = a.body.entity;
                trafficObstacles.push_back(o);
            }
            // A crate in the lane is the same circle a deer is. Traffic already
            // brakes for those; the impact hands the joules to LooseWorld.
            for (int i = 0; i < (int)obstacles.size(); ++i) {
                if (!loose.isMovableSlot(i)) continue;
                const Obstacle& box = obstacles[(size_t)i];
                if (!box.blocksBody()) continue;
                TrafficObstacle t;
                t.pos = box.center;
                t.vel = loose.slotVelocity(i);
                t.radius = std::max(box.half.x, box.half.z);
                t.id = kLooseObstacleId + i;
                t.mass = loose.slotMass(i);
                t.movable = true;
                trafficObstacles.push_back(t);
            }

            // Wet asphalt is not the character's problem alone: the drivers
            // take the same number off their speed and add it to their gaps.
            // rain: cars
            traffic.setGrip(gripWithoutPuddles(weather));
            traffic.setRain(weather.wetness(), roadRain);
            if (newYork) {
                DriverFeed& df = driverFeed;
                const Vehicle& mine = carplay.car();
                df.seconds = nycSeconds; df.day = events.day(); df.hour = timeOfDay;
                df.rain = saturate(weather.rainRate() / 8.0f); df.snow = weather.snowCover();
                df.eye = cam.position(); df.driving = driving;
                df.afoot = !driving && !taxi.seated() && busAboard < 0 && !carried() && !aboard();
                df.player = driving ? mine.position() : hero.state().pos;
                df.playerVel = driving ? mine.velocity() : hero.state().velocity;
                df.playerFwd = driving ? mine.forward() : Vec3(std::sin(hero.state().yaw), 0, std::cos(hero.state().yaw));
                df.playerHalf = 0.5f * mine.spec.bodyLength; df.playerWide = 0.5f * mine.spec.bodyWidth;
                df.armed = weaponDrawn; df.playerId = kPlayerEntity; df.carId = kCarObstacleId;
                df.sirens.clear();
                for (const ServiceUnit& u : service.units())
                    if (u.siren && u.doing == ServiceDoing::Call) df.sirens.push_back({ u.state.pos, Vec3(std::sin(u.state.yaw), 0, std::cos(u.state.yaw)) * u.ride.speed() });
                drivers.talkative = settings.on(Opt::StreetTalk);
                drivers.obstacles(trafficObstacles);
                driversSee(traffic, roads, df.cars);
                drivers.update(df, dt);
                if (!driversSaved.empty()) { drivers.load(driversSaved); driversSaved.clear(); }
                driversTell(drivers, traffic);
                driversFeet(drivers, traffic, trafficObstacles);
                {                                            // flow:
                    FlowFeed wf;
                    wf.seconds = nycSeconds; wf.day = events.day(); wf.hour = timeOfDay; wf.eye = cam.position(); wf.rain = df.rain;
                    wf.traffic = &traffic; wf.fleet = &fleet; wf.service = &service; wf.drivers = &drivers; wf.curb = &curb; wf.obstacles = &trafficObstacles;
                    wf.hired = taxi.hired(); wf.aboard = taxi.seated() || cabRide.seated(); wf.arrived = taxi.phase() == TaxiPhase::Arrived;
                    wf.progress = taxi.progress(); wf.meter = taxi.meter(); wf.where = taxi.destName();
                    for (const auto& s : df.sirens) wf.siren = wf.siren || lengthXZ(s.pos - fleet.cab().pos()) < 60.0f;
                    traffic.cfg.maxCars = (int)((float)settings.share(Opt::Traffic, kTrafficCars) * Flow::volume(timeOfDay));
                    flow.update(wf, dt);
                }
                service.yield(traffic, dt);
            }
            traffic.update(dt, cam.position(), cam.forward());
            traffic.wade(streetWater, dt);
            if (newYork) driversAfter(drivers, traffic, trafficObstacles, kCarObstacleId, kPlayerEntity, length(carplay.car().velocity()));

            for (int i = 0; i < traffic.count(); ++i) {
                const TrafficCar& tc = traffic.car(i);
                VehicleSense s;
                s.pos = tc.pos;
                // The people read cars on the flat. One on another level is not there.
                if (newYork && std::fabs(Land::over(tc.pos) - tc.cgHeight - Land::over(hero.state().pos)) > 3.0f && Land::over(tc.pos) > 3.5f)      // relief:
                    s.pos.y -= 1000.0f, s.pos.x += 4000.0f;
                // Where it will be in a second, not where its nose points: the
                // car coming round the corner is aimed at the kerb and headed
                // for the crossing, and a person who reads the nose steps out
                // in front of it.
                s.pred1 = traffic.predict(i, 1.0f);
                s.pred2 = traffic.predict(i, 2.0f);
                s.vel = s.pred1 - tc.pos;
                s.fwd = tc.forward();
                s.halfLength = tc.halfLength;
                s.halfWidth  = tc.halfWidth;
                s.horn = tc.horn > 0.0f;
                s.blinker = tc.blinker;
                // And what the bodywork is doing this instant, for whoever is
                // standing where it is about to be.
                s.bodyVel = tc.wrecked() ? Vec3(tc.vel.x, 0.0f, tc.vel.z)
                                         : tc.forward() * tc.speed;
                s.yawRate = tc.yawRate;
                s.bumper = tc.cgHeight * 0.55f + 0.20f;
                streetCars.push_back(s);
            }

            // What it ran into. The energy is already in joules, so a traffic car
            // that hits the player's car goes through the same door a round does.
            for (const TrafficImpact& im : traffic.impacts()) {
                if (im.energy > 700.0f)
                    startleAll(im.point, 14.0f + std::min(im.energy * 0.0025f, 28.0f), 0.55f);
                if (im.obstacleId == kCarObstacleId && carplay.crash()) {
                    // The new car meets traffic in its own physics, as solid
                    // boxes (setMovers below), and has had this already.
                } else if (im.obstacleId == kCarObstacleId && im.soft) {
                    // A lean, not a crash: take the overlap the traffic car's
                    // rail could not, and stop the approach. The traffic car
                    // does not give way sideways, so this car takes all of
                    // the closing speed, at the point it is touching.
                    Vehicle& mine = carplay.car();
                    mine.nudge(im.normal * -im.depth);
                    if (im.speed > 0.0f)
                        mine.addImpulse(im.normal * (-(im.shared ? im.mass : mine.spec.mass) * im.speed), im.point);
                    mine.noteContact(im.point, im.normal * -1.0f, im.dir,
                                     im.energy, im.speed, 0.95f);
                } else if (im.obstacleId == kCarObstacleId) {
                    if (im.depth > 0.0f) carplay.car().nudge(im.normal * -im.depth);
                    // Newton's third law, from the traffic's side of the contact:
                    // the player's car takes the same impulse back the other way.
                    carplay.car().addImpulse(im.normal * (-im.mass * im.speed), im.point);
                    // The solver never saw this contact: traffic owns the other
                    // half. Note the point so F3 and the speed panel can show it,
                    // without inventing a second BodyImpact (takeBlast already
                    // dents from this energy).
                    carplay.car().noteContact(im.point, im.normal * -1.0f, im.dir,
                                              im.energy, im.speed, 0.95f);
                    if (im.energy > 280.0f)
                        earMix.impact(im.point, im.energy);
                    // A shunt is a broad dent, not a hole: the blast entry point
                    // is the one that spreads the energy over a panel.
                    carplay.takeBlast(im.point, im.energy * 0.30f, 0.95f);
                } else if (im.obstacleId >= 0 && im.obstacleId < wildlife.entityBase &&
                           im.obstacleId < kCarObstacleId) {
                    // A person - the player or anybody in the crowd. The body
                    // side of this contact belongs to Crowd::resolve, which
                    // meets every car as a solid once positions are final and
                    // hands a real hit to the knockdown solver once. Answering
                    // it here as well struck the same body every frame the two
                    // overlapped: a crawling queue took thirty hits a second
                    // off whoever stood in front of it.
                } else if (im.obstacleId >= kLooseObstacleId) {
                    const int block = im.obstacleId - kLooseObstacleId;
                    if (im.energy > 1.0f)
                        loose.barrierHit(block, im.point, im.normal, im.dir,
                                         im.energy, im.mass);
                    if (im.energy > 80.0f)
                        earMix.impact(im.point, im.energy);
                } else if (im.obstacleId >= wildlife.entityBase) {
                    if (im.speed > 1.6f) {
                        const int ai = wildlife.indexOfEntity(im.obstacleId);
                        if (ai >= 0)
                            wildlife.knockDown(ai, im.normal * -1.0f * im.speed,
                                               wildlife.at(ai).body.bodyHeight());
                    }
                }
            }
        } else {
            // No traffic, but the town still has lights: they are the road
            // network's own clock, and the traffic is only its busiest reader.
            roads.updateSignals(dt);
        }

        // The wreckage, after the car that made it. Debris drifts in the same
        // wind everything else does, so a windscreen's worth of glass blows
        // down the road in a storm. Loose crates come out of the car list
        // first so a piece cannot collide with its own AABB, then go back
        // in once they have settled.
        debris.setWind(weather.out().wind * 0.25f);
        MovingHull hulls[40];
        int hullCar[40] = {};
        int nHull = 0;
        hulls[nHull++] = carplay.bodyHull();
        if (kTrafficCars > 0) {
            for (int i = 0; i < traffic.count() && nHull < 40; ++i) {
                const TrafficCar& tc = traffic.car(i);
                // With more cars than places, the ones near the player.
                if (traffic.count() >= 40 && lengthXZ(tc.pos - cam.position()) > 90.0f) continue;
                hullCar[nHull] = i;
                hulls[nHull].center = tc.pos;
                hulls[nHull].half = Vec3(tc.halfWidth, 0.70f, tc.halfLength);
                hulls[nHull].rot = Quat::rotY(tc.yaw);
                hulls[nHull].vel = tc.wrecked() ? tc.vel : tc.forward() * tc.speed;
                hulls[nHull].angVel = Vec3(0.0f, tc.yawRate, 0.0f);
                hulls[nHull].mass = tc.mass;
                ++nHull;
            }
        }
        if (nHull < 40 && timesSquare) {
            // The yellow cab is no part of the traffic.
            hulls[nHull].center = taxiCab.pos + Vec3(0, 0.75f, 0);
            hulls[nHull].half = Vec3(0.5f * cabSpec.bodyWidth, 0.70f, 0.5f * cabSpec.bodyLength);
            hulls[nHull].rot = Quat::rotY(taxiCab.yaw);
            ++nHull;
        }
        debris.setHulls(hulls, nHull);
        if (bodyFalls && bodyWorld.busy()) bodyWorld.movers(hulls, nHull);
        carplay.setMovers(hulls + 1, nHull - 1);
        loose.buryCarSolids();
        debris.update(dt);
        {
            const Vec3 j = debris.hullImpulse(0);
            if (lengthSq(j) > 4.0f)
                carplay.push(j, debris.hullPoint(0));
            const float he = debris.hullEnergy(0);
            if (he > 450.0f) {
                carplay.takeBlast(debris.hullPoint(0), he * 0.22f, 0.50f);
                earMix.impact(debris.hullPoint(0), he);
            }
            if (kTrafficCars > 0) {
                for (int h = 1; h < nHull; ++h) {
                    const int i = hullCar[h];
                    TrafficCar& tc = traffic.car(i);
                    const Vec3 tj = debris.hullImpulse(h);
                    if (lengthSq(tj) <= 4.0f) continue;
                    const float invm = 1.0f / std::max(tc.mass, 1.0f);
                    if (tc.wrecked()) {
                        tc.vel += tj * invm;
                    } else {
                        const Vec3 dv = tj * invm;
                        tc.speed = std::max(0.0f, tc.speed + dot(dv, tc.forward()));
                        tc.lateralRate += dot(dv, tc.right());
                        const float te = debris.hullEnergy(h);
                        if (te > 80.0f)
                            tc.scare = std::max(tc.scare, 2.5f);
                        if (te > 280.0f)
                            earMix.impact(debris.hullPoint(h), te);
                        if (te > 9000.0f)
                            traffic.applyHit(i, debris.hullPoint(h), tj, te);
                    }
                }
            }
        }
        barriers.update(dt);
        loose.sync();
        for (int i = 0; i < loose.count(); ++i) {
            const DebrisPiece* d = loose.pieceOf(i);
            const int pi = loose.propOf(i);
            if (!d || pi < 0 || pi >= (int)props.size()) continue;
            props[(size_t)pi].center = d->pos;
            props[(size_t)pi].world = matScale(d->half * 2.0f) * d->matrix();
            if (pi < (int)world.boxes.size()) {
                const Vec3 x = rotate(d->rot, Vec3(d->half.x, 0, 0));
                const Vec3 y = rotate(d->rot, Vec3(0, d->half.y, 0));
                const Vec3 z = rotate(d->rot, Vec3(0, 0, d->half.z));
                const Vec3 ah(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                              std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                              std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
                world.boxes[(size_t)pi].mn = d->pos - ah;
                world.boxes[(size_t)pi].mx = d->pos + ah;
            }
        }
        {
            const Vehicle& v = carplay.car();
            const float corner = v.spec.mass * 0.25f;
            for (int w = 0; w < WheelCount; ++w) {
                const WheelState& ws = v.wheel(w);
                if (!ws.contact) continue;
                LooseWorld::Support stand;
                if (!loose.supportAt(ws.contactPoint, 0.14f, stand) || !stand.ok)
                    continue;
                loose.load(stand.slot, ws.contactPoint, corner, v.velocity(), dt, 0.0f);
            }
        }
        if (kTrafficCars > 0) {
            for (int i = 0; i < traffic.count(); ++i) {
                TrafficCar& tc = traffic.car(i);
                const Vec3 f = tc.forward(), rt = tc.right();
                const Vec3 v = tc.wrecked() ? tc.vel : f * tc.speed;
                const float corner = tc.mass * 0.25f;
                const float y0 = tc.pos.y - tc.cgHeight;
                const float xs[4] = { -tc.halfWidth * 0.72f,  tc.halfWidth * 0.72f,
                                      -tc.halfWidth * 0.72f,  tc.halfWidth * 0.72f };
                const float zs[4] = {  tc.halfLength * 0.72f, tc.halfLength * 0.72f,
                                      -tc.halfLength * 0.72f, -tc.halfLength * 0.72f };
                float bestY = y0;
                for (int k = 0; k < 4; ++k) {
                    const float x = tc.pos.x + rt.x * xs[k] + f.x * zs[k];
                    const float z = tc.pos.z + rt.z * xs[k] + f.z * zs[k];
                    LooseWorld::Support stand;
                    if (!loose.lidAt(x, z, stand) || !stand.ok) continue;
                    loose.load(stand.slot, Vec3(x, stand.y, z), corner, v, dt, 0.0f);
                    if (stand.y > bestY) bestY = stand.y;
                }
                // A wreck is a box on the ground. The lid is the ground.
                if (tc.wrecked() && bestY > y0 + 0.02f)
                    tc.pos.y = bestY + tc.cgHeight;
            }
        }
        {
            Shelter roof[64];
            int nRoof = 0;
            for (int i = 0; i < loose.count() && nRoof < 64; ++i) {
                const DebrisPiece* d = loose.pieceOf(i);
                if (!d || !d->active) continue;
                const Vec3 x = rotate(d->rot, Vec3(d->half.x, 0, 0));
                const Vec3 y = rotate(d->rot, Vec3(0, d->half.y, 0));
                const Vec3 z = rotate(d->rot, Vec3(0, 0, d->half.z));
                const Vec3 ah(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                              std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                              std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
                roof[nRoof].mn = d->pos - ah;
                roof[nRoof].mx = d->pos + ah;
                ++nRoof;
            }
            for (int s = 0; s < wreckSlots && nRoof < 64; ++s) {
                const Obstacle& o = obstacles[(size_t)(wreckBase + s)];
                if (o.half.x <= 0.0f) continue;
                roof[nRoof].mn = o.center - o.half;
                roof[nRoof].mx = o.center + o.half;
                ++nRoof;
            }
            if (newYork && cam.position().y < -2.0f) {                  // under: the street is the roof of all that is below it
                const Vec3 e = cam.position();
                if (nRoof == 64) --nRoof;
                roof[nRoof].mn = Vec3(e.x - 90.0f, -60.0f, e.z - 90.0f);
                roof[nRoof].mx = Vec3(e.x + 90.0f, -0.4f, e.z + 90.0f);
                ++nRoof;
            }
            weather.setLooseShelters(roof, nRoof);
            // rain: sky - and on the cars, where it makes a mist and no ring.
            {
                static std::vector<WetRoof> wet;
                wet.clear();
                const Vehicle& own = carplay.car();
                WetRoof c;
                c.fwd = normalizeSafe(rotate(own.rotation(), Vec3(0, 0, 1)), Vec3(0, 0, 1));
                c.pos = own.position() - Vec3(0, own.spec.cgHeight, 0);
                c.halfWidth = own.spec.bodyWidth * 0.46f; c.halfLength = own.spec.bodyLength * 0.48f;
                c.roof = own.spec.bodyHeight; c.deck = c.roof * 0.66f;
                wet.push_back(c);
                for (int i = 0; kTrafficCars > 0 && i < traffic.count(); ++i) {
                    const TrafficCar& tc = traffic.car(i);
                    if (lengthXZ(tc.pos - cam.position()) > 30.0f) continue;
                    c.fwd = tc.forward();
                    c.pos = tc.pos - Vec3(0, tc.cgHeight, 0);
                    c.halfWidth = tc.halfWidth * 0.92f; c.halfLength = tc.halfLength * 0.96f;
                    c.roof = 1.42f; c.deck = 0.94f;
                    wet.push_back(c);
                }
                weather.setWetRoofs(wet.data(), (int)wet.size());
            }
            // Stamp while they move, and once more the frame they settle,
            // so a bin that just landed is a wall and not a hole in the mesh.
            static int looseWereAwake = 0;
            const int looseNow = loose.awake();
            if (looseNow > 0 || looseWereAwake > 0) {
                nav.resetWalkable(true);
                for (const Obstacle& o : obstacles)
                    nav.stampSolid(o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0), o.half, 0.40f);
            }
            looseWereAwake = looseNow;
        }

        // The water before the controller: it decides what the body is moving
        // through this frame, where the bottom is, and - once the feet leave it
        // - how high the body floats. Exactly the seam the weather uses for
        // grip, one level deeper. A crate lid has to be the floor first, or
        // the swimmer writes the sea bed and a raft is a swim.
        standOn.begin(&obstacles, &loose, hero.state().pos);
        for (int i = 0; i < (int)streetCars.size(); ++i) {
            // The player's own, then the others' on the net, then the traffic.
            const VehicleSense& c = streetCars[(size_t)i];
            const int t = i - ((int)streetCars.size() - traffic.count());
            const bool own = i == 0;
            if ((own && (driving || carplay.entryActive())) || (!own && (kTrafficCars <= 0 || t < 0))) continue;
            standOn.car(i, own ? carplay.kind() : traffic.car(t).kind,
                        Vec3(c.pos.x, Ground::heightCb(&ground, c.pos.x, c.pos.z), c.pos.z), c.fwd, c.bodyVel, c.yawRate);
        }
        StandOn::Support heroStand;
        if (!driving) {
            if (standOn.groundAt(hero.state().pos, heroStand) &&
                heroStand.ok) {
                hero.setGroundHeight(heroStand.y);
                hero.setSink(0.0f);
                hero.setGroundNormal(heroStand.normal);
            } else {
                heroStand.ok = false;
            }
            SwimInput si;
            si.moveDir = moveDir;
            si.sprint  = (gait == 2);
            si.dive    = demoDive || (win.mouseCaptured() && win.keyDown(VK_CONTROL));
            si.ascend  = demoAscend || (win.mouseCaptured() && win.keyDown(VK_SPACE));
            if (heroOnDeck) {
                // A bridge over deep water is dry land, however far down the bed is.
                if (swimmer.inWater()) swimmer.reset();
                hero.setMedium(1.0f, 1.0f, 1.0f);
            } else
                swimmer.update(dt, hero, si);
        } else {
            hero.setMedium(1.0f, 1.0f, 1.0f);
            hero.setFloating(false, 0.0f);
            hero.setGroundHeight(newYork ? carProbe.height(hero.state().pos.x, hero.state().pos.z) : 0.0f);
        }
        const bool swimming = swimmer.swimming();
        // On dry land the controller and the jumper read this height. The
        // swimmer already wrote the sea bed; a crate lid stays if the feet
        // are on it. Ground::sample is the rest.
        if (!driving && !swimming) {
            float gy = feetGround.height;
            Vec3 gn = feetGround.normal;
            float sink = feetGround.feel.sink;
            if (heroStand.ok && heroStand.y > gy + 0.02f) {
                gy = heroStand.y;
                gn = heroStand.normal;
                sink = 0.0f;
            } else if (standOn.groundAt(hero.state().pos, heroStand) &&
                       heroStand.y > gy + 0.02f) {
                gy = heroStand.y;
                gn = heroStand.normal;
                sink = 0.0f;
            } else if (!jumper.airborne() && !climbs() &&
                       standOn.overEdge(hero.state().pos, kPlayerRadius, gy, heroStand)) {
                gy = heroStand.y;
                sink = 0.0f;
                // Whoever stops there comes down beside it.
                hero.teleport(hero.state().pos + clampLength(standOn.offEdge(hero.state().pos, kPlayerRadius + 0.005f), 0.9f * dt));
            } else {
                heroStand.ok = false;
            }
            hero.setGroundHeight(gy);
            hero.setSink(sink);
            hero.setGroundNormal(gn);
            // The lid is the contact. Sand or surf under the crate is not,
            // or a box on the beach is as slippery as the beach.
            if (gy > feetGround.height + 0.02f)
                hero.setTraction(streetGrip);      // rain: people
        }
        // Deep water owns the body. A knockdown left active under a swim pose
        // never advances, so the controller stays down forever.
        if (swimming && heroFall.active()) {
            heroFall.reset();
            hero.setDown(false);
        }
        // Standing up out of a swim is finding the bed with leftover
        // speed and a body that is still flat. A crawl onto the beach
        // is a trip; treading out of still water is just a step.
        Swimmer::Exit leftWater;
        if (!driving && !swimming && swimmer.consumeStoodUp(&leftWater) &&
            !heroFall.active()) {
            const float wet = leftWater.prone * leftWater.speed;
            if (wet > 1.10f ||
                (leftWater.prone > 0.45f && hero.traction() < 0.60f)) {
                heroFall.trip(hero, clampf(0.28f + 0.40f * leftWater.prone
                                           + 0.16f * leftWater.speed, 0.30f, 1.15f));
            }
        }

        // A lip in front turns Space into a climb. The hop is what is left
        // when there is nothing to go over - same key, two machines, the
        // geometry decides which one fires.
        VaultOffer vaultOffer;
        if (!heroVault.active()) {
            vaultOffer = heroVault.probe(hero.state().pos, hero.state().yaw,
                                         hero.groundHeight(),
                                         standOn.boxes().data(), (int)standOn.boxes().size(),
                                         vaultFloorCb, &vaultFloor, hero.state().speed);
        } else {
            vaultOffer = heroVault.offer();
        }
        const bool spaceTap = demoJump || (win.mouseCaptured() && win.keyPressed(VK_SPACE)) || footScript.holds('j');
        const bool autoVault = vaultDemo && !climbs() && vaultOffer.ok &&
                               totalTime > 0.35f && totalTime < 0.55f;
        if ((spaceTap || autoVault) && vaultOffer.ok && !pathOwns() &&
            !driving && !aboard() && !swimming &&
            !heroFall.active() && !jumper.airborne() && !fate.locked()) {
            heroVault.begin(vaultOffer, hero.state().pos, hero.state().yaw, hero.state().speed, &pose);
        }
        // Too high to go over: up it, or from the top down over the edge.
        {
            heroWall.setShape(std::max(hero.effort(), hero.strain()), heroWounds.fineMul(), heroWounds.speedMul());
            const bool can = !pathOwns() && !driving && !aboard() && !swimming && !heroFall.active() &&
                             !jumper.airborne() && !fate.locked();
            if (can && spaceTap && !vaultOffer.ok) heroWall.up(hero, pose);
            else if (can && requestCrouch && !wallCrouch && hero.state().speed < 1.6f && !(win.mouseCaptured() && win.keyDown(VK_RBUTTON)))
                heroWall.down(hero, pose);
            wallCrouch = requestCrouch;
        }
        if (heroFall.active() && heroVault.active())
            heroVault.reset();
        if (heroVault.active()) camWorld.over = heroVault.onto() ? -1 : heroVault.offer().id;
        if (camWorld.over >= 0 && !heroVault.active()) {
            const Obstacle& o = obstacles[(size_t)camWorld.over];
            const Vec3 d = hero.state().pos - o.center;
            if (std::max(std::fabs(d.x) - o.half.x, std::fabs(d.z) - o.half.z) > 4.5f) camWorld.over = -1;
        }
        if (static float wallHit = flagValue(L"-wallhit", 0.0f); wallHit > 0.0f && heroWall.active() && totalTime > 2.0f) {
            heroFall.hit(hero, Vec3(std::cos(hero.state().yaw), 0, -std::sin(hero.state().yaw)) * (hero.mass() * wallHit), 0.75f * heroBody.height);
            wallHit = 0.0f;
        }
        if (heroFall.active() && heroWall.active()) {
            // What he would have staggered from on his feet shakes him and no more.
            // A hard blow knocks him off it: through the air first.
            // Every blow begins as a stagger; the race it would lose is the hard one.
            const Vec3 shove = hero.state().velocity;
            BalanceRace race;
            race.setBody(heroFall.cfg);
            const bool held = heroFall.staggering() && heroHealth > 0.0f && lengthXZ(shove) < race.losingSpeed();
            heroFall.reset();
            hero.setDown(false);
            if (held) heroWall.jolt(shove);
            else      heroWall.knockedOff();
        }
        if (heroWall.active() && heroHealth <= 0.0f) heroWall.knockedOff();
        if (heroFall.active() || swimming || driving || aboard()) heroAir.cancel();
        // X: down over a shoulder and up again, the way the stick points.
        heroAir.setBoxes(standOn.boxes().data(), standOn.square());
        const bool diveKey = demoRoll || footScript.holds('v') ||
                             (win.mouseCaptured() && win.keyPressed('X') && !selecting);
        if (diveKey && !driving && !aboard() && !swimming && !heroFall.active() && !pathOwns() &&
            !jumper.airborne() && !fate.locked() && !seatUse().on() && !taxi.seated() && !carplay.approaching())
            heroAir.dive(hero.state(), moveDir, pose);

        // The hop after the water: the swimmer writes the bed and, in the
        // drink, the float height. On land Space is a jump; in the water it
        // is already a kick. A knockdown or a climb owns the body the same
        // way, so the jumper lets go rather than fight them for Y.
        if (swimming || driving || aboard() || pathOwns()) {
            // Those owners already wrote Y this frame. Releasing floating
            // here would snap a dive (or a climb) back to the bed.
            jumper.cancel(nullptr);
        } else if (heroFall.active()) {
            jumper.cancel(&hero);
        } else {
            JumpInput ji;
            ji.pressed = spaceTap && !diveKey && !vaultOffer.ok && !fate.locked() && !heroWall.slipped();
            jumper.update(dt, hero, ji);
            // Catch the hop this frame, before the controller shoves
            // a sprint into legs that have just taken the plane.
            if (jumper.state().landed && !jumper.airborne())
                hero.absorbLand(jumper.landingEffort(-jumper.state().landVy));
            // Down beside what he stepped off: out from its side before it is a wall.
            if (jumper.airborne() && jumper.state().vy <= 0.0f && !heroStand.ok) {
                const Vec3 out = standOn.offEdge(hero.state().pos, kPlayerRadius);
                hero.teleport(hero.state().pos + clampLength(out, 2.4f * dt));
            }
        }
        // His feet are on that car: it is not a thing that runs into him.
        if (heroVault.active() && StandOn::carOf(heroVault.offer().id) >= 0) heroCar = StandOn::carOf(heroVault.offer().id);
        else if (heroStand.ok && heroStand.car >= 0) heroCar = heroStand.car;
        else if (driving || !jumper.airborne()) heroCar = -1;
        if (heroCar >= 0 && heroCar < (int)streetCars.size()) {
            streetCars[(size_t)heroCar].rider = 0;
            // It drives off with him: at a walk he keeps his feet, no faster.
            if (heroStand.car == heroCar && lengthXZ(heroStand.vel) > 5.0f && !heroFall.active()) {
                hero.setVelocity(heroStand.vel);
                heroFall.slip(hero, 0.9f);
            }
        }

        guardAfter("cars, impacts, swim and jump");
        const bool downed = heroFall.active();
        // Hands are either on a weapon or free. Unarmed, the mouse buttons mean
        // something else entirely: left throws a punch, right puts the guard up.
        const bool brawling = unarmed && !selecting && !police.holding() && !driving && !aboard() &&
                              !downed && !swimming && !pathOwns() &&
                              !fate.locked();
        bool guard = false;
        const float aimYaw = aimAside ? spawnYaw + aimAsideYaw
                           : touchDemo > 0 && demo ? spawnYaw : cam.yaw();
        const Vec3 aimDir = aimAside ? Vec3(std::sin(aimYaw), 0, std::cos(aimYaw)) : cam.forward();
        {
            CrowdPlayer me;
            me.rig = &heroRig; me.pose = &pose; me.fists = &fists;
            me.aim = &heroAim; me.phys = &heroBody;
            me.yaw = hero.state().yaw; me.hands = brawling;
            me.present = !driving && !carplay.entryActive() && !cabRide.holds();
            crowd.setPlayerBody(me);
        }
        if (brawling) {
            const bool held = win.mouseCaptured();
            const Vec3 punchAt = touchDemo > 0 && demo
                ? Vec3(std::sin(spawnYaw), 0, std::cos(spawnYaw)) : aimDir;
            guard = demoGuard || (held && win.keyDown(VK_RBUTTON));
            fists.setGuard(guard);
            // A punch thrown from behind the guard is a jab; drop the hands and
            // step into it and it is a cross or a hook. You cannot have both.
            // Pressed while the last one is still out, it waits for the hands: asking
            // the crowd at once would change the target of the punch in flight.
            if (demoPunch || (held && games.playing() == CityGame::None && win.keyPressed(VK_LBUTTON))) {
                punchAsked = 0.0f;
                punchHeavy = !guard;
            }
            if (punchAsked < 0.25f && fists.ready()) {
                crowd.playerPunch(punchHeavy, punchAt);
                punchAsked = 99.0f;
            }
            punchAsked += dt;
            fists.setTarget(true, punchAt);
        } else {
            punchAsked = 99.0f;
            fists.setGuard(false);
            fists.setTarget(false, Vec3(0, 0, 1));
        }

        // NPCs already lock facing onto whoever they are fighting. The player
        // was throwing punches toward the camera while the body followed WASD,
        // so a hook walked one way and landed another.
        const bool fistsUp = brawling && (guard || fists.busy());
        bool aiming = !driving && !aboard() && !downed && !swimming &&
                      !pathOwns() && !unarmed &&
                      (demoAim || aimPose || footScript.holds('x') || (win.mouseCaptured() && win.keyDown(VK_RBUTTON)));
        // Fired from the hip the body turns to the shot as well: the arms alone
        // cannot reach behind it. The camera stays where it is.
        const bool trigger = gun.valid() && !unarmed && !driving && !aboard() &&
            !downed && !swimming && !talk.talking() && !pathOwns() && !fate.locked() &&
            (demoFire || (firePose && std::fmod(totalTime, 1.5f) < 0.05f) ||
             (games.playing() == CityGame::None && win.mouseCaptured() && win.keyDown(VK_LBUTTON)));
        const bool aimed = aiming || trigger ||
            (shotAge < 0.70f && !unarmed && !driving && !aboard() &&
             !downed && !swimming && !pathOwns());
        aimingNow = aiming;
        hero.setAimLock(aimed || fistsUp, aimYaw);
        if (aimed) gait = std::min(gait, 1);
        hero.setGaitCap(fistsUp ? 0 : 2);
        hero.setCrouch(requestCrouch && !selecting && !driving && !aboard() &&
                       !downed && !swimming && !pathOwns() && !jumper.airborne() &&
                       !fate.locked() && !talk.talking());
        const Vec3 stickDir = moveDir;                   // what he asks for, whoever has the body
        if (pathOwns()) {
            moveDir = Vec3();
            gait = 0;
        }
        shops.update(dt, timeOfDay);
        if (heroHealth > 0.0f) heroHealth = std::min(100.0f, heroHealth + (shops.mending() + (pages ? pages->mending : 0.0f)) * dt);
        shopBreath *= std::exp(-dt / 8.0f);
        {
            ThermalClothing worn;
            worn.clo += shops.clo();
            heroHeat.setClothing(worn);
        }
        const float heroStrain = saturate((1.0f - saturate(heroHealth * 0.01f)) * shops.strainScale() * (pages ? pages->homes.strainScale() : 1.0f) - shopBreath);
        heroWounds.update(dt);
        {
            const Vec3 airP = hero.state().pos + Vec3(0.0f, heroBody.comHeight(), 0.0f);
            float windMs = length(weather.windAt(airP));
            if (interiors.indoors()) windMs = std::min(windMs, 0.25f);
            const float sun = solarFromClock(timeOfDay)
                            * (1.0f - 0.75f * saturate(weather.rainRate() / 10.0f));
            ThermalEnv tenv = thermalStreet(weather.temperature(), windMs,
                                            weather.wetness(), sun,
                                            interiors.indoors() ? 1.0f : 0.0f);
            tenv.wetness = std::max(heroWet.overall(), hero.wet());     // rain: people: his clothes, not the street
            tenv.waterC  = weather.temperature();
            if (swimmer.phase() == SwimPhase::Under)
                tenv.immersed = 1.0f;
            else if (swimmer.phase() == SwimPhase::Surface)
                tenv.immersed = 0.72f + 0.28f * swimmer.state().prone;
            else if (swimmer.phase() == SwimPhase::Wading)
                tenv.immersed = saturate(swimmer.state().waterDepth / 1.35f);

            const FireSample atBody = fires.sample(
                hero.state().pos + Vec3(0.0f, heroBody.comHeight() * 0.45f, 0.0f));
            tenv.fire = swimming ? 0.0f : std::max(atBody.heat, atBody.flame);
            if (tenv.fire > 0.12f && !swimming)
                heroHealth = std::max(0.0f, heroHealth - tenv.fire * 14.0f * dt);

            ThermalWork tw;
            if (driving) {
                tw.gait = -1;
            } else if (swimming) {
                tw.gait = (swimmer.state().effort > 0.55f) ? 1 : 0;
                tw.effort = swimmer.state().effort;
                tw.extraW = 80.0f * saturate(swimmer.state().effort);
            } else if (hero.state().speed < 0.15f && lengthXZ(moveDir) < 0.10f) {
                tw.gait = -1;
                tw.effort = hero.effort();
            } else {
                tw.gait = hero.gaitUsed();
                tw.effort = hero.effort();
            }
            if (fists.striking())      tw.extraW += 200.0f;
            else if (fists.busy())     tw.extraW += 80.0f;
            if (fists.guarding())      tw.extraW += 45.0f;
            heroHeat.setWork(tw);
            heroHeat.update(dt, tenv);

            // The same work feeds or wears the body. A new one is put on with both feet on the ground.
            FitLife& fit = heroFits[woman];
            fit.frame(dt, FitLife::now(hero.state().speed, driving, swimming, fists.striking() ? 1.0f : swimming ? swimmer.state().effort : 0.3f,
                                       heroVault.active(), fists.striking() || fists.busy()));
            heroHealth = std::max(0.0f, heroHealth - fit.starving() * dt);
            if ((fit.fresh || fitWorn != (int)woman) && !pathOwns() && !jumper.airborne() && !downed) {
                fit.fresh = false;
                fitWorn = woman;
                heroBody = fit.worn();
                kPlayerRadius = heroBody.radius();
                hero.applyPhysique(heroBody);    fists.setBody(heroBody);     swimmer.setBody(heroBody);
                jumper.setBody(heroBody);        heroVault.setBody(heroBody); heroFall.setBody(heroBody);
                heroWalls.setBody(heroBody);     heroHeat.applyPhysique(heroBody);
                heroAir.init(&heroRig, heroBody);
            }

            // What the same weather and work do to his skin, and how his clothes hold him.
            const Outfit& o = outfits[woman];
            const auto id = [&](int slot) { return o.item[slot] >= 0 ? wearItem(o.item[slot]).id : ""; };
            SkinDrive sd;
            skinCover(id(WS_TOP), o.item[WS_OUTER] >= 0, id(WS_LEGS), sd.cover);
            sd.effort = hero.effort();
            sd.coreC = heroHeat.coreC(); sd.skinC = heroHeat.skinC();
            sd.sweat = heroHeat.sweat(); sd.shiver = heroHeat.shiver();
            sd.bloodLoss = heroWounds.shock();
            sd.rinse = std::max(tenv.immersed, saturate(weather.rainRate() / 6.0f) * (1.0f - tenv.shade));
            sd.sun = tenv.sun * (1.0f - tenv.shade);
            sd.days = dt / 1440.0f;                                    // a day of the game is 24 minutes
            LivingBody& me = heroLivings[woman];
            me.be(heroFits[woman].shape, woman ? 1.0f : 0.0f, o.item[WS_OUTER] >= 0 ? .5f : .2f, heroWho, heroYears > 0 ? heroYears : heroBody.age);
            me.skin.update(dt, sd, me.shape);
        }
        if (fires.burningCount() > 0) {
            for (int i = 0; i < crowd.count(); ++i) {
                Actor& a = crowd.actor(i);
                const float fl = fires.flameAt(a.pos() + Vec3(0.0f, 0.40f, 0.0f));
                if (fl > 0.12f)
                    a.health = std::max(0.0f, a.health - fl * 14.0f * dt);
            }
        }
        hero.setHeatScale(heroHeat.staminaMul());
        hero.setStamina(heroFits[woman].breath());
        hero.setStrain(std::max(heroStrain, heroWounds.shock()));
        hero.setHurtScale(heroWounds.speedMul());
        fists.setStrain(std::max({heroStrain,
                                  1.0f - heroWounds.fineMul(),
                                  1.0f - heroHeat.dexterity()}));
        gun.setDexterity(heroHeat.dexterity());
        if (heroHeat.sweat() > 0.18f && !swimming)
            hero.soak(heroHeat.sweat() * 0.10f * dt);
        loco.setLimp(heroWounds.limp(), heroWounds.limpSide());
        heroSteps->setHurry(moveDir);
        heroSteps->setSteady(heroWounds.conscious() && !heroHeat.collapsing());
        heroFall.setWantsUp(lengthXZ(moveDir) > 0.1f);
        heroSteps->setLimp(heroWounds.limpSide() == 0 ? heroWounds.limp() : 0.0f, heroWounds.limpSide() == 1 ? heroWounds.limp() : 0.0f);
        heroRise->setLimp(heroWounds.limpSide() == 0 ? heroWounds.limp() : 0.0f, heroWounds.limpSide() == 1 ? heroWounds.limp() : 0.0f);
        if ((!heroWounds.conscious() || heroHeat.collapsing()) &&
            !driving && !aboard() && !swimming) {
            heroFall.collapse(hero);
        }

        // A jump of his own, or a climb, ends on the feet: from the key until a
        // moment after the landing nothing trips him. Blows still count.
        if (jumper.airborne() || jumper.state().landed || pathOwns()) heroSure = jumper.cfg.sureTime;
        else heroSure = std::max(0.0f, heroSure - dt);
        heroFall.setSure(heroSure > 0.0f && !heroFall.active() && !swimming && !driving);

        // They go round a trunk by themselves, at a sprint too: nobody falls over it.
        if (!driving && !swimming)
            moveDir = crowd.floor().bend(0, hero.state().pos, moveDir);
        moveDir = heroWalls.steer(dt, hero, driving || swimming || heroFall.active() || pathOwns() ||
                                            jumper.airborne() || aboard() || carplay.approaching() ||
                                            seatUse().on() || taxi.seated(),
                                  moveDir, gait);
        seasonWish = moveDir;
        if (seasonsLife.ride().on) moveDir = Vec3();
        heroCarriage.setBody(heroFits[woman].shape, heroBody);
        loco.cfg = heroCarriage.gait(heroGait);
        hero.config = heroCarriage.tune(heroMove);
        hero.update(moveDir * heroCarriage.stairPace(), gait, dt);
        if (bodyFalls) {
            if (bodyWorld.busy()) bodyWorld.sync(obstacles);
            bodyWorld.step(dt, cam.position());
        }
        heroWalls.soften(dt, hero);
        const bool brushOff = heroFall.active() || pathOwns() || swimming || brawling ||
                              driving || aboard() || taxi.seated();
        if (!brushOff) hero.addImpulse(heroBrush.push(dt, hero.state().velocity));
        guardAfter("hero.update");
        if (heroStand.ok && !driving && !swimming &&
            !jumper.airborne() && !pathOwns()) {
            const Vec3 p = hero.state().pos;
            hero.teleport(Vec3(p.x + heroStand.vel.x * dt,
                               heroStand.y,
                               p.z + heroStand.vel.z * dt));
            const float stomp = jumper.state().landed ? -jumper.state().landVy : 0.0f;
            loose.load(heroStand.slot, hero.state().pos, hero.mass(),
                       hero.state().velocity, dt, stomp);
        }
        if (!swimming && !driving && !heroFall.active() &&
            hero.slideExcess() > 3.60f && hero.traction() < 0.62f)
            heroFall.slip(hero, saturate((hero.slideExcess() - 3.20f) / 2.40f));
        {
            const Vec3 feet = (carplay.driving() || carplay.entryActive())
                ? carplay.car().position() : hero.state().pos;
            interiors.update(dt, feet);
        }

        // The feet have to catch the hop. His own jump on dry ground, at any
        // gait, is under what they can hold; the same hop on ice or a drop of
        // two metres is not. Hard is also a bruise.
        if (jumper.state().landed) {
            const float vy = -jumper.state().landVy;
            const float grip = hero.traction();
            const float limp = heroWounds.limp();
            const float hold = jumper.giveWay(grip, limp, hero.state().speed, jumper.jumped());
            AirLanding how = heroAir.choose(vy, hero.state().speed, limp);
            if (heroWall.slipped() && how != AirLanding::Fall) how = AirLanding::Knees;      // knocked off a wall: see below
            if (!heroFall.active() && how != AirLanding::Knees && !heroAir.begin(how, hero.state(), vy, pose) &&
                how == AirLanding::Roll && heroAir.begin(AirLanding::Hands, hero.state(), vy, pose)) how = AirLanding::Hands;
            const float hurt = AirBody::hurt(how);
            if (jumper.hardLand()) {
                const float excess = saturate((vy - jumper.cfg.landHard) / 4.0f);
                heroHealth = std::max(0.0f, heroHealth - hurt * (8.0f + 18.0f * excess));
                heroWounds.hit(HitZone::Foot, WoundKind::Blunt,
                               hurt * (90.0f + 220.0f * excess), 0);
            } else if (vy > jumper.cfg.landHurt) {
                const float excess = saturate((vy - jumper.cfg.landHurt) / 3.0f);
                heroHealth = std::max(0.0f, heroHealth - hurt * (3.0f + 8.0f * excess));
                heroWounds.hit(HitZone::Foot, WoundKind::Blunt,
                               hurt * (40.0f + 100.0f * excess), 0);
            }
            if (!heroFall.active() && how == AirLanding::Fall) {
                heroSure = 0.0f;                // from high up nothing is lost first: he goes down at once
                heroFall.setSure(false);
                heroFall.knock(hero, AirBody::fallPush(hero.state(), vy), 0.8f * heroBody.height);
            } else if (!heroFall.active() && !heroAir.owns() && !heroWall.slipped() && vy > hold) {
                heroAir.slip(0.5f + (vy - hold) / 3.0f);      // ice, or a bad leg: he catches it
                hero.absorbLand(2.60f);
            }
        }
        // Knocked off a wall he comes down on his back, from a hang so low that
        // it is no fall for the jumper as well.
        if (heroWall.slipped() && !climbs() && !jumper.airborne()) {
            if (!heroFall.active()) {
                heroSure = 0.0f;
                heroFall.setSure(false);
                // The feet come down against the wall and stop there, the rest goes back.
                const float push = 1.2f + 0.25f * saturate(-jumper.state().landVy / 5.0f);
                heroFall.hit(hero, Vec3(std::sin(hero.state().yaw), 0, std::cos(hero.state().yaw)) * (hero.mass() * push), 0.12f * heroBody.height);
            }
            heroWall.landed();
        }

        if (online.active() || online.phase() == OnlinePhase::Joining ||
            online.phase() == OnlinePhase::Browsing) {
            OnlinePose me;
            if (carplay.driving() || carplay.entryActive()) {
                me.pos = carplay.car().position();
                me.vel = carplay.car().velocity();
                me.yaw = quatYawOf(carplay.car().rotation());
                me.flags = (uint8_t)(me.flags | OnlineDriving);
                me.carKind = (uint8_t)carplay.kind();
                const float lock = carplay.car().spec.steerMax;
                me.steer = onlineSteerU8(lock > 1e-4f
                    ? carplay.car().steerAngle() / lock : 0.0f);
            } else {
                me.pos = hero.state().pos;
                me.vel = hero.state().velocity;
                me.yaw = hero.state().yaw;
                me.carKind = kOnlineOnFoot;
            }
            me.health = heroHealth;
            me.gait = (uint8_t)hero.gaitUsed();
            me.weapon = (uint8_t)curWeapon;
            if (aiming) me.flags = (uint8_t)(me.flags | OnlineAim);
            if (heroFall.active()) me.flags = (uint8_t)(me.flags | OnlineDown);
            if (unarmed) me.flags = (uint8_t)(me.flags | OnlineUnarmed);
            if (unarmed && fists.strike().live)
                me.flags = (uint8_t)(me.flags | OnlinePunch);
            online.publish(me);
            remotes.sync(online, dt);
        }

        // Steer the crowd, then settle every body against every other body and
        // against the world before anything is animated - so the feet are
        // planted on the position that actually survived the collision pass.
        crowd.setWeatherTraction(weather.traction());
        crowd.setWind(weather.out().wind);
        crowd.setRain(interiors.indoors() ? 0.0f
                      : saturate(weather.rainRate() / 12.0f));
        // The crossings are timers, not flags: ageing them once a frame is what
        // lets the people write and the drivers read without either caring which
        // of them ran first. Then whoever has been left behind comes back round
        // in front of the player, out of sight, the way the traffic does.
        walk.decay(dt);
        crowd.stream(cam.position(), cam.forward());
        crowd.think(dt, hero.state().pos, kPlayerRadius,
                    heroFall.grounded() || heroFall.phase() == FallPhase::Falling,
                    driving ? Vec3() : hero.state().velocity);
        // The same lid the player stands on: a crate under somebody's
        // feet is ground, and a moving one carries them.
        for (int i = 0; i < crowd.count(); ++i) {
            Actor& a = crowd.actor(i);
            LooseWorld::Support stand;
            LooseWorld::Support floor;
            if (a.fall.active()) {
                if (loose.supportAt(a.pos(), a.radius, stand) && stand.ok)
                    loose.load(stand.slot, a.pos(), a.mass(),
                               a.ctrl.state().velocity, dt, 0.0f);
                continue;
            }
            if (loose.groundAt(a.pos(), a.radius, floor) && floor.ok) {
                a.ctrl.setGroundHeight(floor.y);
                a.loco.setGroundY(floor.y);
                if (lengthXZ(floor.vel) > 0.05f)
                    a.ctrl.teleport(Vec3(a.pos().x + floor.vel.x * dt, floor.y,
                                         a.pos().z + floor.vel.z * dt));
            }
            if (!loose.supportAt(a.pos(), a.radius, stand) || !stand.ok)
                continue;
            loose.load(stand.slot, a.pos(), a.mass(),
                       a.ctrl.state().velocity, dt, 0.0f);
        }
        // Shove first, while the body is still overlapping the crate. Resolve
        // afterwards so whatever is left is a wall, not a box that already
        // gave way.
        float heroYield = 0.0f;
        const Vec3 heroVel = hero.state().velocity;
        Vec3  heroHit;
        float npcYield[64];
        Vec3  npcVel[64];
        Vec3  npcHit[64];
        const int nShove = crowd.count() < 64 ? crowd.count() : 64;
        for (int i = 0; i < nShove; ++i) {
            npcYield[i] = 0.0f;
            npcHit[i] = Vec3();
        }
        // Hands and feet on a crate hold it: only a walk pushes it along.
        if (!driving && !aboard() && !heroVault.active()) {
            heroYield = loose.shoveBody(hero.state().pos, kPlayerRadius,
                                        hero.state().velocity, hero.mass());
            heroHit = loose.lastShoveOnBody();
            if (loose.lastShoveJ() > 40.0f)
                earMix.impact(hero.state().pos, loose.lastShoveJ() * 6.0f);
            for (int i = 0; i < crowd.count(); ++i) {
                Actor& a = crowd.actor(i);
                if (i < nShove) npcVel[i] = a.ctrl.state().velocity;
                const float y = loose.shoveBody(a.pos(), a.radius,
                                                a.ctrl.state().velocity, a.mass());
                if (i < nShove) {
                    npcYield[i] = y;
                    npcHit[i] = loose.lastShoveOnBody();
                }
            }
        }
        if (!carplay.driving() && !aboard())
            remotes.shoveLocal(hero, kPlayerRadius, hero.mass());
        remotes.shoveCrowd(crowd);
        // Every car on the street is met as a solid inside resolve() - the
        // player's included, which used to have a pass of its own after this
        // one. Whatever it costs a pedestrian is read against this.
        float pedHp[48];
        const int pedN = crowd.count() < 48 ? crowd.count() : 48;
        for (int i = 0; i < pedN; ++i) pedHp[i] = crowd.actor(i).health;
        crowd.setPlayerAboard(driving || aboard() || taxi.seated() || busAboard >= 0 || carried());
        {
            const bool away = driving || aboard() || taxi.seated() || busAboard >= 0 || carried() || swimming ||
                              jumper.airborne() || pathOwns();
            crowd.setPlayerGround(away ? nullptr : &heroRig, &pose, heroUnder.raised());
        }
        crowd.resolve(hero, kPlayerRadius, dt, &heroFall);
        guardAfter("crowd.resolve");
        // The crate already took its share. Give that fraction of the
        // cancelled inward speed back so a walk-push is still a walk.
        auto giveBack = [](Character& c, const Vec3& before, float y) {
            if (y <= 0.02f) return;
            const Vec3 now = c.state().velocity;
            c.setVelocity(now + (before - now) * y);
        };
        giveBack(hero, heroVel, heroYield);
        heroWalls.shoved(hero, heroFall, heroVel, heroHit);
        heroWalls.met(crowd.playerInto(), crowd.playerWall());
        loco.absorbLand(heroWalls.blow());
        for (int i = 0; i < nShove; ++i) {
            giveBack(crowd.actor(i).ctrl, npcVel[i], npcYield[i]);
            if (lengthXZ(npcHit[i]) > 0.05f)
                crowd.actor(i).ctrl.addImpulse(npcHit[i]);
            if (lengthXZ(npcHit[i]) > 2.55f)
                crowd.knockDown(crowd.actor(i).entity, npcHit[i],
                                crowd.actor(i).phys.height * 0.64f);
        }

        // Somebody the player just drove into is a crime; somebody a taxi
        // clipped is not the player's problem, and resolve() says which.
        if (driving) {
            Witness ears[48];
            int nEar = 0;
            for (int i = 0; i < crowd.count() && nEar < 48; ++i) {
                if (crowd.actor(i).health <= 0.0f) continue;
                ears[nEar++].pos = crowd.actor(i).pos() + Vec3(0, 1.55f, 0);
            }
            for (int i = 0; i < pedN; ++i) {
                if (crowd.actor(i).hitByRider != kPlayerEntity) continue;
                if (crowd.actor(i).health >= pedHp[i] - 0.5f) continue;
                const Crime hit = (crowd.actor(i).health <= 0.0f)
                    ? Crime::Murder : Crime::Reckless;
                crime(hit, crowd.actor(i).pos(), ears, nEar);
            }
        }

        // The animals run the same three passes, on the same frame boundary,
        // and see the town as circles: the player and the crowd as people, the
        // traffic as cars. A person who is running counts as a worse thing to
        // be near than one who is strolling, which is the whole of why a flock
        // lifts when you sprint through it.
        if (wildlife.count() > 0) {
            peopleSense.clear();
            peopleSense.reserve((size_t)crowd.count() + 1);
            {
                PersonSense ps;
                ps.pos = hero.state().pos;
                ps.vel = hero.state().velocity;
                ps.radius = kPlayerRadius;
                ps.menace = saturate(hero.state().speed / 6.0f) * 0.8f +
                            (aiming ? 0.3f : 0.0f) + (fistsUp ? 0.35f : 0.0f);
                peopleSense.push_back(ps);
            }
            for (int i = 0; i < crowd.count(); ++i) {
                const Actor& a = crowd.actor(i);
                PersonSense ps;
                ps.pos = a.pos();
                ps.vel = a.ctrl.state().velocity;
                ps.radius = a.radius;
                ps.menace = saturate(a.ctrl.state().speed / 6.0f) * 0.6f;
                peopleSense.push_back(ps);
            }
            // Restock from the census, not from hope: an animal still counts
            // against its nest if that nest is home, even after it flew off.
            for (int i = 0; i < nests.count(); ++i) {
                int live = 0;
                const SpawnSpec& sp = nests.spec(i);
                for (int a = 0; a < wildlife.count(); ++a) {
                    const WildAnimal& w = wildlife.at(a);
                    if (!w.alive) continue;
                    if ((int)w.body.species != sp.kind) continue;
                    if (lengthXZ(w.spawnHome - sp.pos) < sp.radius + 10.0f) ++live;
                }
                nests.setLive(i, live);
            }
            nests.update(dt, cam.position(), cam.forward());
            {
                SpawnEvent nev;
                while (nests.consume(nev)) {
                    const int idx = wildlife.spawn((Species)nev.kind, nev.pos, 22.0f);
                    if (idx < 0) continue;
                    WildAnimal& born = wildlife.at(idx);
                    born.spawnHome = nests.spec(nev.point).pos;
                    born.mind.home = born.spawnHome;
                    world.addCharacter(born.body.pos(), born.body.entity, 0.0f);
                    TestWorld::Capsule& cap = world.capsules.back();
                    cap.height = std::max(born.body.bodyHeight(), 0.12f);
                    cap.radius = std::max(born.body.radius, 0.08f);
                    cap.headFrom = 0.88f;
                }
            }
            wildlife.stream(cam.position(), cam.forward());
            wildlife.setGrip(weather.traction());
            wildlife.setWind(weather.out().wind);
            wildlife.think(dt);
            // Same shove the crowd already does: a goat walks a cone aside
            // instead of treating it as a house. Birds and rats are too light.
            for (int i = 0; i < wildlife.count(); ++i) {
                WildAnimal& a = wildlife.at(i);
                if (!a.alive || a.body.st.airborne) continue;
                if (a.body.mass < 8.0f) continue;
                loose.shoveBody(a.body.pos(), a.body.radius, a.body.st.vel,
                                a.body.mass);
                const Vec3 dv = loose.lastShoveOnBody();
                a.body.st.vel.x += dv.x;
                a.body.st.vel.z += dv.z;
            }
            wildlife.resolve(dt);
            for (int i = 0; i < wildlife.count(); ++i) {
                WildAnimal& a = wildlife.at(i);
                if (!a.alive || a.body.st.airborne) continue;
                if (a.body.mass < 8.0f) continue;
                LooseWorld::Support stand;
                if (!loose.supportAt(a.body.pos(), a.body.radius, stand) || !stand.ok)
                    continue;
                loose.load(stand.slot, a.body.pos(), a.body.mass,
                           a.body.st.vel, dt, 0.0f);
            }

            // Hit capsules follow the bodies that survived the push-apart,
            // so a shot this frame lands where the animal actually is.
            for (int i = 0; i < wildlife.count(); ++i) {
                const int ci = kAnimalCapsule0 + i;
                if (ci >= (int)world.capsules.size()) break;
                const WildAnimal& a = wildlife.at(i);
                TestWorld::Capsule& c = world.capsules[(size_t)ci];
                c.entity = a.body.entity;
                c.base = a.body.pos();
                if (!a.alive) {
                    c.height = 0.10f;
                    c.radius = a.body.radius;
                } else {
                    c.height = std::max(a.body.bodyHeight(), 0.12f);
                    c.radius = std::max(a.body.radius, 0.08f);
                }
            }

            // The player's car is not in the traffic obstacle list as far as
            // its OWN bumper is concerned. A dog under the wheels has to be
            // found here, with the same energy-over-mass rule knockDown uses.
            const Vehicle& pv = carplay.car();
            const float spd = lengthXZ(pv.velocity());
            if (spd > 2.0f) {
                const Vec3 fwd = normalizeSafe(Vec3(pv.forward().x, 0, pv.forward().z),
                                               Vec3(0, 0, 1));
                const Vec3 right = Vec3(fwd.z, 0, -fwd.x);
                const float hz = pv.spec.bodyLength * 0.5f + 0.12f;
                const float hx = pv.spec.bodyWidth * 0.5f + 0.08f;
                for (int i = 0; i < wildlife.count(); ++i) {
                    if (!wildlife.at(i).alive) continue;
                    const AnimalBody& b = wildlife.at(i).body;
                    const Vec3 d = b.pos() - pv.position();
                    if (std::fabs(d.y) > 1.7f) continue;
                    if (std::fabs(dot(d, fwd)) > hz + b.radius) continue;
                    if (std::fabs(dot(d, right)) > hx + b.radius) continue;
                    wildlife.knockDown(i, pv.velocity(), b.bodyHeight());
                    startleAll(b.pos(), 14.0f, 0.85f);
                }
            }
        }

        // Wreckage hurts. A fence post going past at head height takes somebody
        // down on exactly the terms the car does - the same knockdown solver,
        // from the height it caught them - which is what stops destruction from
        // being scenery that happens to be moving.
        for (int i = 0; i < debris.count(); ++i) {
            DebrisPiece& d = debris.piece(i);
            if (!d.active || d.resting) continue;
            const float ke = 0.5f * d.mass * lengthSq(d.vel);
            if (ke < 80.0f) continue;                 // a shard is not a problem
            const float reach = length(d.half) + 0.34f;

            auto caught = [&](const Vec3& feet) {
                const float h = d.pos.y - feet.y;
                return h > -0.2f && h < 1.95f && lengthXZ(d.pos - feet) < reach;
            };
            const Vec3 blow = normalizeSafe(d.vel, Vec3(0, 0, 1)) *
                              std::min(length(d.vel) * 0.55f, 8.0f);

            bool struck = false;
            if (!driving && !heroFall.active() && caught(hero.state().pos)) {
                heroFall.strike(hero, blow, clampf(d.pos.y - hero.state().pos.y, 0.2f, 1.7f));
                struck = true;
            }
            for (int a = 0; a < crowd.count() && !struck; ++a) {
                Actor& act = crowd.actor(a);
                if (!caught(act.pos())) continue;
                if (!crowd.knockDown(act.entity, blow,
                                     clampf(d.pos.y - act.pos().y, 0.2f, 1.7f)))
                    act.ctrl.addImpulse(blow);
                crowd.applyHit(act.entity, d.pos, ke * 0.02f);
                struck = true;
            }
            for (int a = 0; a < wildlife.count() && !struck; ++a) {
                if (!wildlife.at(a).alive || !caught(wildlife.at(a).body.pos())) continue;
                wildlife.knockDown(a, blow, wildlife.at(a).body.bodyHeight());
                struck = true;
            }
            // It bounced off a body: most of its energy went into them, and it
            // must not be able to bowl the whole street over on one throw.
            if (struck) d.vel = d.vel * -0.22f;
        }

        const bool airOwned = heroAir.owns(), airRolls = heroAir.rolling();
        const bool vaultOwned = heroVault.active(), wallOwned = heroWall.active();
        if (carplay.entryActive()) {
            hero.setGroundHeight(carplay.entryFeet().y);
            hero.teleport(carplay.entryFeet());
            hero.setYaw(carplay.entryYaw());
            hero.setVelocity(Vec3());
        } else if (seatUse().holds()) {
            hero.setGroundHeight(seatUse().feet().y);
            hero.teleport(seatUse().feet());
            hero.setYaw(seatUse().yaw());
            hero.setVelocity(Vec3());
        } else if (carplay.driving()) {
            hero.teleport(carplay.car().seatPoint(true));
        } else if (airOwned) {
            heroAir.update(dt, pose, lengthSq(stickDir) > 0.01f);
            hero.setGroundHeight(heroAir.feet().y);
            hero.teleport(heroAir.feet());
            hero.setYaw(heroAir.yaw());
            hero.setVelocity(heroAir.velocity());
            Vec3 wallN;
            float wallInto = 0.0f;
            if (heroAir.consumeFinished() && heroAir.hitWall(wallN, wallInto)) heroFall.slam(hero, wallInto, wallN);
        } else if (vaultOwned) {
            heroVault.carry(standOn.velocityOf(heroVault.offer().id, heroVault.offer().lip) * dt);
            heroVault.update(dt, pose);
            // The path already chose the far-side height. Write it before
            // teleport so bodyY() is the landing, not last frame's approach.
            hero.setGroundHeight(heroVault.feet().y);
            hero.teleport(heroVault.feet());
            hero.setYaw(heroVault.yaw());
            if (heroVault.consumeFinished()) {
                hero.setVelocity(heroVault.leftoverVel());
                const Vault::Landing& L = heroVault.landing();
                LooseWorld::Support vaultLand;
                if (loose.supportAt(heroVault.feet(), kPlayerRadius, vaultLand) &&
                    vaultLand.ok)
                    loose.load(vaultLand.slot, heroVault.feet(), hero.mass(),
                               heroVault.leftoverVel(), dt, -L.landVy);
                hero.absorbLand(jumper.landingEffort(-L.landVy));
                if (-L.landVy > jumper.cfg.landHurt) {
                    heroHealth = std::max(0.0f,
                        heroHealth - Knockdown::landHurt(-L.landVy) * 0.85f);
                    const float excess = saturate((-L.landVy - jumper.cfg.landHurt) / 4.0f);
                    heroWounds.hit(HitZone::Foot, WoundKind::Blunt,
                                   55.0f + 180.0f * excess, 0);
                }
                if (!heroFall.active() &&
                    -L.landVy > jumper.giveWay(hero.traction(), heroWounds.limp(), hero.state().speed)) {
                    // The player catches it: arms, a dip and short strides, the stick stays his.
                    heroAir.slip(heroVault.tripStrength(hero.traction(), heroWounds.limp()));
                    hero.absorbLand(2.60f);
                }
            } else
                hero.setVelocity(Vec3());
        } else if (wallOwned) {
            heroWall.update(dt, stickDir, spaceTap, requestCrouch, hero, pose);
        }

        const CharacterState& cs = hero.state();
        talk.update(cs.pos, cs.yaw, dt);
        const bool speaking = talk.talking() || (expressionDemo && totalTime > 1.25f && totalTime < 5.4f);
        faceIn.speech = speaking ? 1.0f : 0.0f;

        Vec3 heroLook;
        bool heroLookAt = false, heroWalks = false;     // ... walks: the gait has the pose
        heroMotion.setAim(aimed, aimDir);
        {
            const float rainOn = heroRoof ? 0.0f          // rain: people
                                : saturate(weather.rainRate() / 12.0f);
            const float spent = saturate(hero.effort() + 0.55f * hero.strain());
            float armed = 0.0f;
            if (!unarmed && gun.valid()) armed = aimed ? 0.45f : 1.0f;
            if (fistsUp) armed = std::max(armed, 0.55f);
            heroMotion.setBurden(rainOn, heroHeat.comfort(), spent, armed);
        }
        {
            Vec3 look = cam.forward();
            Vec3 att;
            heroLookAt = !aimed && crowd.attention(cs.pos, cs.yaw, 5.20f, att);
            if (heroLookAt) look = att;
            // The portrait camera looks back at the face. Feeding that
            // direction in here yaws the head away from the lens.
            if ((selecting || showPortrait || faceCam || cam.fixedView() || (walkDemo && demo)) && !driving && !aiming)
                look = Vec3(std::sin(cs.yaw), -0.04f, std::cos(cs.yaw));
            if (expressionDemo && showPortrait) {
                // A glance off axis and back exercises both the lids and the
                // inertia of the longer locks without steering the player.
                auto transition = [](float t) { return smoothstep01(saturate(t)); };
                const float t = totalTime;
                const float glance = -.57f * (transition((t-.63f)*3.5f)-transition((t-1.56f)*2.7f))
                    + .49f * (transition((t-3.16f)*2.9f)-transition((t-4.62f)*3.f));
                look = Vec3(std::sin(cs.yaw+glance), -.075f+.063f*std::sin(t*3.65f),std::cos(cs.yaw+glance));
            }
            if (aliveDemo && demo && walkTime > 7.0f && walkTime < 13.0f) {
                const float y = cs.yaw + (walkTime < 9.0f ? 0.9f : walkTime < 11.5f ? -1.2f : 0.0f);
                look = Vec3(std::sin(y), -0.04f, std::cos(y));
            }
            heroMotion.setLook(look);
            heroLook = look;
            // The eyes go to a person ahead before the head does; otherwise they roam.
            faceIn.looking = heroLookAt && !showPortrait ? 0.85f : (aimed ? 1.0f : 0.0f);
            faceIn.lookAt  = cs.pos + Vec3(0, 1.6f, 0) + look * (aimed ? 20.0f : 3.0f);
        }
        {
            faceHurt = std::max(faceHurt * std::exp(-dt * 1.1f), saturate((facedHealth - heroHealth) * 0.06f));
            facedHealth = heroHealth;
            const FallPhase fell = heroFall.phase();
            faceIn.mood.pain     = std::max({ faceHurt, 0.7f * heroWounds.pain(), fell == FallPhase::Down ? 0.45f : 0.0f });
            faceIn.mood.surprise = fell == FallPhase::Stagger || fell == FallPhase::Falling ? 0.8f : 0.0f;
            faceIn.mood.effort   = std::max(0.8f * saturate(hero.effort() * 1.3f - 0.3f), fell == FallPhase::Rising ? 0.6f : 0.0f);
            faceIn.mood.smile    = talk.talking() ? 0.25f : 0.0f;
            faceIn.shut          = heroHealth <= 0.0f ? 1.0f : 0.0f;
            if (expressionDemo && totalTime > 5.6f) {       // smile, effort, pain, surprise, two seconds each
                const int k = (int)((totalTime - 5.6f) / 2.0f) % 4;
                faceIn.mood = FaceMood();
                (k == 0 ? faceIn.mood.smile : k == 1 ? faceIn.mood.effort : k == 2 ? faceIn.mood.pain : faceIn.mood.surprise) = 1.0f;
            }
        }
        AliveInput live;
        live.allow = 0.0f;
        live.arms = !unarmed && gun.valid() ? 0.0f : 1.0f;
        live.effort = std::max(hero.effort(), 0.8f * cs.speedNorm * cs.speedNorm);
        live.look = heroLook;
        live.lookAt = heroLookAt;
        live.calm = !talk.talking() && !expressionDemo && !(aliveDemo && demo && walkTime < 26.0f);
        // Whatever the feet are standing on, the gait is planted on it: on the
        // beach that is a slope, not the plane the engine used to assume.
        // A crate lid is that surface too. The controller already stood the
        // body on it; planting the gait on the ground underneath sinks the
        // feet through the box.
        {
            float plantY = feetGround.height;
            GroundFeel stepFeel = ground.sample(cs.pos).feel;
            if (!driving && !swimming &&
                hero.groundHeight() > feetGround.height + 0.02f) {
                plantY = hero.groundHeight();
                stepFeel.sink = 0.0f;
                stepFeel.slip = 0.0f;
                stepFeel.stepMul = 1.0f;
                stepFeel.traction = std::max(stepFeel.traction, 1.0f);
            }
            heroFloor.onLid = plantY > feetGround.height + 0.02f;
            loco.setGroundY(heroMotion.floorUnder(cs, heroVault.active() ? heroVault.floorY() : plantY, !driving && !swimming && !vaultOwned && !wallOwned && !airOwned &&
                                                  !heroFall.active() && !jumper.airborne(), dt));
            loco.setFeel(stepFeel);
        }
        if (swimming) {
            // Nothing is in contact with anything: the swim solver owns the
            // whole body, and the gait is reset so that standing back up in the
            // shallows starts from where the feet actually are.
            swimPose.update(swimmer.state(), dt, pose);
            heroMotion.forget();
            loco.reset(cs);
            fists.reset();
        } else if (heroFall.active()) {
            // Off its feet the gait has nothing to say, and once the body is
            // back up the gait has to be restarted from where it now stands.
            if (heroFall.phase() == FallPhase::Falling && !heroFall.carried()) bodyWorld.wake();
            // A new life is told before the next fall takes him, or he falls dead.
            if (heroFall.carried() || (heroHealth > 0.0f && heroWounds.conscious())) {
                const float limp[2] = { heroWounds.limpSide() < 0 ? heroWounds.limp() : 0.0f, heroWounds.limpSide() > 0 ? heroWounds.limp() : 0.0f };
                heroParts.setPerson(heroHealth, hero.strain(), limp, heroWounds.conscious(), heroHealth > 0.0f);
            }
            heroFall.update(dt, hero, pose);
            heroMotion.forget();
            heroUnder.fall(dt, crowd.floor(), 0, heroFall, pose);
            const bool heroHitGround = heroFall.consumeLanded();
            if (heroFall.grounded()) heroSlid += hero.state().speed * dt;
            if (heroHitGround || heroSlid > 0.6f) {     // rain: people: down in a puddle, or sliding through one
                heroSlid = 0.0f;
                bodyInWater(&rainWorld, pose.worldPos[heroRig.pelvis], pose.worldPos[heroRig.head], hero.state().velocity,
                            heroHitGround ? heroFall.landingSpeed() : 0.0f, 0, &heroWet);
            }
            if (heroHitGround) {
                heroHealth = std::max(0.0f, heroHealth -
                    Knockdown::landHurt(heroFall.landingSpeed()));
                LooseWorld::Support lid;
                if (loose.supportAt(hero.state().pos, kPlayerRadius, lid) && lid.ok)
                    loose.load(lid.slot, hero.state().pos, hero.mass(),
                               hero.state().velocity, dt, heroFall.landingSpeed());
            }
            fists.reset();
            if (!heroFall.active()) {
                loco.reset(hero.state());
                loco.absorbLand(hero.recover());
            }
        } else if (carplay.driving() || carplay.entryActive()) {
            pose = carplay.driverPose();
            heroMotion.forget();
            fists.reset();
        } else if (seatUse().holds()) {
            pose = seatUse().pose();
            heroCarriage.seat(dt, pose);
            heroMotion.forget();
            fists.reset();
        } else if (airOwned) {
            fists.reset();
            heroMotion.finish(airRolls ? MoveMode::Air : MoveMode::Vault, cs, 0.0f, dt, pose);
            if (!heroAir.owns()) heroMotion.land(cs, heroAir.lead(), 0.0f);
            heroCarriage.update(CarriageInput{ 0.0f, 0.0f }, cs, loco, dt, pose);      // his manner leaves softly
        } else if (vaultOwned) {
            fists.reset();
            heroMotion.finish(MoveMode::Vault, cs, 0.0f, dt, pose);
            heroCarriage.update(CarriageInput{ 0.0f, 0.0f }, cs, loco, dt, pose);      // his manner leaves softly
            if (!heroVault.active()) {
                heroMotion.land(cs, heroVault.lead(), 0.0f);
                loco.absorbLand(hero.recover());
            }
        } else if (wallOwned) {
            fists.reset();
            heroMotion.finish(MoveMode::Vault, cs, 0.0f, dt, pose);
            if (heroWall.consumeFinished() && heroWall.end() == ClimbEnd::Top)
                heroMotion.land(cs, heroWall.lead(), 0.0f);
        } else if (jumper.airborne()) {
            heroMotion.air(jumper.state(), cs, dt, pose);
            heroAir.air(jumper.state(), cs, heroMotion.lead(), unarmed ? 1.0f : 0.0f, dt, pose);
            heroMotion.finish(MoveMode::Air, cs, 0.0f, dt, pose);
            heroCarriage.update(CarriageInput{ 0.0f, 0.0f }, cs, loco, dt, pose);      // his manner leaves softly
            fists.reset();
        } else {
            if (jumper.state().landed) {
                heroMotion.land(cs, heroMotion.lead(), dt);
                for (int i = 0; i < 2; ++i)              // rain: people: both feet, and all the drop behind them
                    footInWater(&rainWorld, pose.worldPos[heroRig.foot[i]], cs.yaw, cs.velocity, 0, &heroWet, std::max(0.0f, jumper.state().landVy));
                loco.absorbLand(hero.recover());
            }
            loco.update(cs, dt, pose);
            heroWalks = true;
            heroFall.handOver(dt, hero, pose);
            carplay.handOver(dt, pose);
            rest.handOver(dt, pose);
            cabRide.handOver(dt, pose);
            heroAir.ground(jumper.state(), cs, dt, pose);
            heroMotion.finish(MoveMode::Gait, cs, AirBody::dip(jumper.state()), dt, pose);
            heroUnder.walk(dt, crowd.floor(), 0, cs, loco, pose);
            {
                float met = 0.0f;
                if (heroUnder.consumeTrip(met) && !heroFall.active()) heroFall.overSomebody(hero, met);
            }
            {
                Locomotion::Snag sn;
                while (loco.consumeSnag(sn)) {
                    if (!heroFall.active() && heroFall.stumble(hero, sn.rise) == HitResult::Stagger)
                        loco.absorbLand(hero.recover());
                }
            }
            {
                // A plant is a bang. Thunder and shots already startle; a sprint
                // on concrete used to be silent to every pigeon in the square.
                Locomotion::Footstep st;
                while (loco.consumeFootstep(st)) {
                    footInWater(&rainWorld, st.pos, cs.yaw, cs.velocity, 0, &heroWet);      // rain: people
                    const Footfall ff = makeFootfall(st.pos, st.surface,
                                                     st.strength, st.loudness);
                    if (footfallHeard(ff))
                        startleAll(ff.pos, ff.radius, ff.strength);
                    MixStep ms;
                    ms.pos = st.pos; ms.surface = st.surface;
                    ms.strength = st.strength; ms.loudness = st.loudness * settings.volume(Opt::VolumeSteps);
                    earMix.foot(ms);
                }
            }
            // Breath, gaze and standing at ease, under the fists and the weapon.
            // Carried, at a game or on the ice the pose is somebody else's.
            const bool lent = newYork && (carried() || taxi.seated() || busAboard >= 0 || seasonsLife.ride().on || games.playing() != CityGame::None);
            live.allow = !lent && !aiming && !fistsUp && !fists.guarding() && !heroFall.active() ? 1.0f : 0.0f;
            if (!noAlive) heroAlive.update(live, cs, loco, dt, pose);
            CarriageInput carry;
            carry.allow = live.allow > 0.5f && loco.aimWeight() <= 0.0f ? 1.0f : 0.0f;
            carry.arms = live.arms;
            heroCarriage.update(carry, cs, loco, dt, pose);
            // The punch layer goes on last, over a finished pose, exactly like
            // the aim layer: it wants the shoulder where the gait put it.
            if (brawling) { crowd.playerAim(dt); fists.update(dt, cs, pose); }
            else {
                // A gun drawn with the fists up: they come down on the way to it.
                if (!unarmed && fists.raised() && !driving && !aboard() &&
                    !downed && !swimming && !pathOwns() && !fate.locked()) {
                    fists.drop();
                    fists.update(dt, cs, pose);
                } else fists.reset();
                heroAim.reset();
            }
            crowd.playerReact(dt);
            heroFall.watch(dt, hero, pose);
        }
        if (!noAlive && !heroWalks) heroAlive.update(live, cs, loco, dt, pose);
        guardAfter("hero pose and fall");
        if (jumpDemo && demo) {
            // jumpdemo.txt: where each jump began and ended, and whether he went down.
            static bool wasDown = false;
            FILE* jf = nullptr;
            const JumpState& js = jumper.state();
            const bool down = heroFall.active() && !heroFall.staggering();
            if ((js.tookOff || js.landed || down != wasDown) &&
                _wfopen_s(&jf, L"jumpdemo.txt", L"a") == 0 && jf) {
                std::fprintf(jf, "%.2f %s at %.2f m, %.2f m/s\n", walkTime, down != wasDown ? (down ? "DOWN" : "up") : js.tookOff ? "off" : "landed",
                             dot(hero.state().pos - spawnPos, Vec3(std::sin(spawnYaw), 0, std::cos(spawnYaw))), hero.state().speed);
                // Who lies within reach of his feet: a landing beside them proves nothing.
                for (int k = 0; k < 3 && k < crowd.count() && js.landed && jumpPeople >= 2; ++k) {
                    const Actor& o = crowd.actor(k);
                    float near = 9.0f;
                    for (const Vec3& p : o.pose.worldPos) near = std::min(near, lengthXZ(p - hero.state().pos));
                    if (near < 1.5f) std::fprintf(jf, "     %.2f m from the bones of somebody lying\n", near);
                }
                std::fclose(jf);
            }
            wasDown = down;
        }
        crowd.animate(dt);
        if (touchDemo == 6 && demo && crowd.count() > 0) {
            static FILE* tf = nullptr;
            if (!tf && fopen_s(&tf, "touchdemo.txt", "w") == 0)
                std::fprintf(tf, "     t   his ahead side speed | phase tilt | me ahead speed | apart\n");
            if (tf) {
                const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw)), side(fwd.z, 0, -fwd.x);
                const Actor& o = crowd.actor(0);
                const Vec3 a = o.pos() - spawnPos, b = hero.state().pos - spawnPos;
                std::fprintf(tf, "%6.3f %7.3f %6.3f %6.3f | %d %5.2f | %7.3f %6.3f | %5.3f | hero %d\n", walkTime, dot(a, fwd), dot(a, side),
                             o.ctrl.state().speed, (int)o.fall.phase(), o.fall.tilt(), dot(b, fwd), hero.state().speed,
                             lengthXZ(a - b), (int)heroFall.phase());
                std::fflush(tf);
            }
        }
        {
            heroBrush.setHandsBusy(!unarmed, !unarmed);
            const float heroPace = gait <= 0 ? hero.config.walkSpeed : hero.config.jogSpeed;
            const BrushBody heroTouch{ &heroBrush, &heroRig, &pose, hero.state().velocity,
                                       moveDir * heroPace, hero.mass(), brushOff,
                                       heroFall.staggering(), false, true };
            crowd.touch(dt, &heroTouch);
            // Last: a hand kept out of the stone stays out of it.
            const bool full = !unarmed || fistsUp || fists.busy();
            heroWalls.layer(dt, hero.state(), pose, (brushOff && !brawling) || jumper.airborne(), full, full);
        }
        guardAfter("crowd.animate");
        if (poseFile) {
            const auto put = [&](int id, const CharacterState& s, const Locomotion& l, const HumanRig& r, const Pose& p) {
                std::fprintf(poseFile, "%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%d", totalTime, id, s.pos.x, l.groundY(), s.pos.z,
                             s.yaw, s.velocity.x, s.velocity.z, r.scale, (int)l.legDebug(0).swinging, (int)l.legDebug(1).swinging);
                for (int b = 0; b < kHumanSkinBoneCount; ++b) {
                    const Vec3 at = p.worldPos[b], f = rotate(p.worldRot[b], Vec3(0, 0, 1)), u = rotate(p.worldRot[b], Vec3(0, 1, 0));
                    std::fprintf(poseFile, ",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f", at.x, at.y, at.z, f.x, f.y, f.z, u.x, u.y, u.z);
                }
                std::fputc('\n', poseFile);
            };
            put(-1, hero.state(), loco, heroRig, pose);
            for (int k = 0; k < crowd.count(); ++k) {
                Actor& a = crowd.actor(k);
                if (lengthXZ(a.pos() - hero.state().pos) < 14.0f && !a.fall.active()) put(k, a.ctrl.state(), a.loco, a.rig, a.pose);
            }
        }
        remotes.animate(dt);
        for (int i = 0; i < crowd.count(); ++i) {
            Locomotion::Footstep st;
            while (crowd.actor(i).loco.consumeFootstep(st)) {
                Actor& walker = crowd.actor(i);                                                // rain: people
                footInWater(&rainWorld, st.pos, walker.ctrl.state().yaw, walker.ctrl.state().velocity, walker.entity, &walker.rain.body);
                const Footfall ff = makeFootfall(st.pos, st.surface,
                                                 st.strength, st.loudness);
                // A stroll does not empty a square of pigeons. A run does.
                if (footfallHeard(ff, 0.32f))
                    startleAll(ff.pos, ff.radius * 0.65f, ff.strength * 0.70f);
                if (lengthXZ(st.pos - hero.state().pos) < 18.0f) {
                    MixStep ms;
                    ms.pos = st.pos; ms.surface = st.surface;
                    ms.strength = st.strength; ms.loudness = st.loudness * 0.65f * settings.volume(Opt::VolumeSteps);
                    earMix.foot(ms);
                }
            }
        }
        // rain: people. -wetpeople stands six of them in a row before the camera, soaked and
        // dry by turns, with nothing, an umbrella and a newspaper: for pictures.
        if (wetRow) for (int i = 0; i < 6 && crowd.count() > 7; ++i) {
            static const int who[6] = { 0, 2, 1, 3, 4, 7 };        // pairs of the same build
            Actor& a = crowd.actor(who[i]);
            const Vec3 fwd(std::sin(spawnYaw), 0, std::cos(spawnYaw)), across(fwd.z, 0, -fwd.x);
            const Vec3 spot = spawnPos + fwd * 3.0f + across * (((float)i - 2.5f) * 0.95f);
            a.held = true;
            a.ctrl.teleport(Vec3(spot.x, a.pos().y, spot.z));
            a.ctrl.setVelocity(Vec3());
            a.ctrl.setYaw(spawnYaw + PI);
            a.meshVariant = i / 2 * 2;                     // each pair dressed alike
            a.rain.roll(a.entity);
            a.rain.gear = i / 2 == 0 ? RainGear::None : i / 2 == 1 ? RainGear::Umbrella : RainGear::Paper;
            if (i & 1) a.rain.body.reset(); else a.rain.body.sink(1.0f);
        }
        // rain: people. Everybody's wheels and shoes have been through it by now.
        crowd.meetSpray(dt);
        if (!driving && !aboard()) heroWet.splash(sprayOnto(&rainWorld, hero.state().pos, 0));
        wetGear.beginFrame(crowd, rainWorld, cam.position(), dt);
        if (!driving) wetGear.drip(heroRig, pose, heroWet, hero.state().velocity, hero.state().pos.y, dt);
        // ... and the animals, on the positions that survived the push apart.
        wildlife.animate(dt);

        // Every fist that is out this frame against every body in its way -
        // after the poses, because a punch is thrown BY the pose. Whatever the
        // crowd lands on the player comes off heroHealth in there, once.
        if (heroHealth > 0.0f && fate.canHeal())
            heroHealth = std::min(100.0f, heroHealth + dt * 4.0f);
        crowd.resolveFight(hero, heroFall, fists, heroBody, heroHealth, &heroWounds);
        guardAfter("crowd.resolveFight");
        if (unarmed && fists.strike().live) {
            uint8_t hitId = 0;
            float hitDmg = 0.0f;
            if (remotes.hitByStrike(fists.strike(), hitId, hitDmg)) {
                online.sendHit(hitId, hitDmg, fists.strike().pos);
                fists.reportContact();
                fists.consumeStrike();
            }
        }
        if (heroHealth < healthWas) {
            if (healthWas - heroHealth > 1.0f) quarrel = 6.0f;
            heroHealth = healthWas - (healthWas - heroHealth) * settings.harm();
        }
        heroHealth = clampf(heroHealth, 0.0f, 100.0f);
        if (unarmed && fists.strike().live) {
            const Melee::Strike& s = fists.strike();
            if (loose.hitImpulse(s.pos, s.dir * s.impulse)) {
                fists.reportContact();
                fists.consumeStrike();
                earMix.impact(s.pos, s.impulse * 18.0f);
            }
        }
        if (newYork && unarmed && fists.strike().live) {
            const Melee::Strike& s = fists.strike();
            float at = 0.0f;
            if (const int man = police.ray(s.pos - s.dir * 0.35f, s.dir, 0.7f, at); man >= 0) {
                police.hurt(man, 9.0f, s.dir * s.impulse, true);
                fists.reportContact();
                fists.consumeStrike();
                earMix.impact(s.pos, s.impulse * 18.0f);
            }
        }
        if (unarmed && !newYork) reportFists(wanted, crowd, kPlayerEntity);
        else if (unarmed)
            for (const PunchHit& p : crowd.punches()) {
                if (p.by != kPlayerEntity || p.took <= 0.5f) continue;
                for (int i = 0; i < crowd.count(); ++i) {
                    if (crowd.actor(i).entity != p.entity) continue;
                    streetHeard(ChatWhat::Fist, crowd.actor(i).pos(), 0.8f, true);
                    crime(p.fatal ? Crime::Murder : Crime::Assault, crowd.actor(i).pos(), nullptr, 0);
                }
            }
        if (wasteDemo && !wasteOnce && fate.alive() && totalTime > 0.40f) {
            heroHealth = 0.0f;
            wasteOnce = true;
        }
        // The bar climbs four points a second. Blood does not. Cap the bar
        // by the volume still in the body, and a volume that can no longer
        // keep them awake is the same zero the hospital already watches -
        // otherwise a bleed-out is a body held on the ground while the bar
        // climbs back to full.
        if (!heroWounds.conscious() && heroWounds.blood01() <= 0.58f)
            heroHealth = 0.0f;
        else
            heroHealth = std::min(heroHealth, heroWounds.blood01() * 100.0f);
        fate.setDriving(carplay.driving());
        fate.update(dt, heroHealth, hero.state().pos);
        {
            WastedWarp warp;
            if (fate.consumeWarp(warp)) {
                rest.reset();
                cabRide.reset();
                if (warp.eject) {
                    carplay.putOut();
                    fists.reset();
                    cameraFollowsCar(false);
                }
                hero.init(warp.pos, warp.yaw);
                hero.applyPhysique(heroBody);
                heroFall.reset();
                heroParts.mend();
                swimmer.reset();
                jumper.reset();
                heroMotion.reset();
                heroAir.reset();
                heroVault.reset();
                heroWall.reset();
                fists.reset();
                heroHealth = 100.0f;
                heroWounds.reset();
                heroHeat.reset();
                loco.reset(hero.state());
                cam.init(hero.state());
                gfx.postfx().resetHistory();
            }
        }
        beats.setClock(timeOfDay);
        beats.update(dt, hero.state().pos, wanted.stars());
        if (beats.scene().witnessed && fists.busy())
            beats.intervene();
        if (const int pay = beats.consumeReward())
            fate.give(pay);
        // Being beaten is not a number going down, it is the legs going - and
        // the legs are what win the balance race. Same rule the crowd lives by.
        heroFall.cfg.stepSpeed = 2.60f * (0.40f + 0.60f * saturate(heroHealth * 0.01f))
                               * (1.0f - 0.35f * hero.effort())
                               * (0.45f + 0.55f * heroWounds.speedMul());
        // Sound, he is up sooner than the crowd is, and sooner still with the stick held.
        heroFall.cfg.restMin  = 0.30f * (1.0f + 3.40f * heroWounds.shock());
        heroFall.cfg.restMax  = 0.70f * (1.0f + 5.40f * heroWounds.shock());
        heroFall.cfg.riseTime = (lengthXZ(moveDir) > 0.1f ? 1.20f : 1.50f)
                              * (1.0f + 1.10f * (1.0f - heroWounds.speedMul()));

        // Keep the weapon world's hit capsules on the bodies.
        for (int i = 0; i < crowd.count() && i < (int)world.capsules.size(); ++i)
            world.capsules[i].base = crowd.actor(i).pos();
        if (kOnlineCapsule0 >= 0) {
            for (int i = 0; i < kOnlineMaxPeers; ++i) {
                const int ci = kOnlineCapsule0 + i;
                if (ci >= (int)world.capsules.size()) break;
                TestWorld::Capsule& c = world.capsules[(size_t)ci];
                const RemoteBody& b = remotes.slot(i);
                if (!b.live || b.driving) {
                    c.base = Vec3(0.0f, -80.0f, 0.0f);
                    c.height = 0.08f;
                    continue;
                }
                c.entity = b.entity;
                c.base = b.ctrl.state().pos;
                c.radius = std::max(b.radius, 0.22f);
                c.height = b.ctrl.down() ? 0.42f : b.phys.height;
            }
        }
        if (kPlayerCapsule >= 0 && kPlayerCapsule < (int)world.capsules.size()) {
            TestWorld::Capsule& c = world.capsules[(size_t)kPlayerCapsule];
            c.entity = kPlayerEntity;
            c.base = hero.state().pos;
            c.radius = std::max(kPlayerRadius, 0.22f);
            if (driving || carplay.entryActive())
                c.height = 0.08f;
            else if (heroFall.grounded())
                c.height = 0.42f;
            else if (cs.crouch > .001f && !jumper.airborne() && !swimming && !vaultOwned && !wallOwned && !airOwned && !downed)
                c.height = clampf(pose.worldPos[heroRig.headEnd].y - c.base.y,
                                  heroBody.height*.56f, heroBody.height);
            else
                c.height = heroBody.height;
        }

        // The weapon rides on the animated right hand, so breathing, footfall
        // and lean all show up in the muzzle without any extra code.
        Vec3 gripPos = loco.gripPos();
        Quat gripRot = loco.gripRot();
        if (resident.valid()) {
            const bool inCar = driving || aboard();
            shotAge = trigger ? 0.0f : shotAge + dt;
            WeaponHoldInput hi;
            hi.armed  = !unarmed && gun.valid() && !inCar;
            hi.slung  = swimming || pathOwns();
            hi.hands  = !inCar && !swimming && !pathOwns() &&
                        !heroFall.active() && !talk.talking();
            // From the hip is still at something: the gun comes up to fire and
            // stays up for a moment, the way the aimed one would.
            hi.aim    = aimed ? 1.0f : 0.0f;
            hi.aimDir = aimDir;
            hi.sprint = (hero.gaitUsed() == 2 && !aimed)
                      ? saturate((cs.speed - 3.4f) / 1.6f) : 0.0f;
            WeaponGrip hg;
            if (gun.valid()) {
                hg.right = Vec3(0.0f, -0.030f, -0.015f);
                hg.left  = gun.spec().leftGripOffset;
                hg.longGun = gun.spec().cls != WeaponClass::Pistol;
            }
            heroHold.update(dt, hi, hg, pose);
            if (hi.armed) {
                gripPos = heroHold.gripPos();
                gripRot = heroHold.gripRot();
            }
        }
        Vec3 muzzlePos = gripPos + rotate(gripRot, gun.spec().muzzleOffset);
        gun.setMuzzleTransform(muzzlePos, gripRot);
        // Slots follow the pose; the aimed grip is written over socket_weapon_r
        // so a future weapon mesh rides the same point the muzzle already uses.
        heroAttach.evaluate(pose);
        if (!unarmed)
            heroAttach.overrideSocket("socket_weapon_r", gripPos, gripRot);
        heroLocators.evaluate(pose, &heroAttach);

        ShooterState sh;
        sh.entity    = kPlayerEntity;
        sh.eyePos    = cam.position();          // third person: the camera aims
        sh.aimDir    = cam.forward();
        sh.aimUp     = cam.up();
        sh.velocity  = cs.velocity;
        sh.lookRate  = cam.lookRate();
        sh.sprinting = (hero.gaitUsed() == 2 && cs.speed > 4.0f);
        sh.wantsAds  = aiming;
        sh.airborne  = jumper.airborne();
        sh.crouched  = cs.crouch > .75f && !sh.airborne && !swimming && !vaultOwned && !wallOwned && !airOwned;
        sh.velocity.y = jumper.state().vy;

        // The first round waits until the gun has come up to where it is going, a
        // tenth of a second from the hip and never over 0.35; a click is remembered.
        if (!aimed || unarmed) { fireOpen = fireClick = false; fireWait = 0.0f; }
        else if (!fireOpen) {
            fireClick = fireClick || trigger;
            if (fireClick) fireWait += dt;
            fireOpen = fireClick && (fireWait > 0.35f ||
                       dot(rotate(gripRot, Vec3(0, 0, 1)), aimDir) > 0.978f);
        }
        gun.setTrigger(fireOpen && (trigger || fireClick));
        if (fireOpen) fireClick = false;
        gun.update(dt, sh, wsys);
        wsys.update(dt);

        // What every round did, to whoever it was. `Impact::value` is the energy
        // the round still had when it arrived, in joules - which is the same
        // currency the damage engine deals in, so nothing has to be converted
        // or invented on the way across.
        int   hudHits = 0;
        float hudDmg  = 0.0f;
        bool  hudHead = false;
        {
            HearWall wwalls[48];
            int nw = 0;
            for (const Obstacle& o : obstacles) {
                if (nw >= 48) break;
                if (o.half.x <= 0.05f || o.half.y < 0.45f) continue;
                if (o.center.y < -10.0f) continue;
                if (looksMovable(o.half)) continue;
                wwalls[nw].center = o.center;
                wwalls[nw].half = o.half;
                wwalls[nw].absorb = 0.86f;
                ++nw;
            }
            wanted.setWalls(wwalls, nw);
        }
        for (const WeaponEvent& e : wsys.events()) {
            switch (e.type) {
            case WeaponEventType::ShotResult:
                hudHits = e.count;
                hudDmg  = e.value;
                hudHead = (e.zone == HitZone::Head);
                break;
            case WeaponEventType::Fire:
                // `value` is metres the shot carries. A suppressed pistol is
                // a clap; a rifle empties a square of pigeons.
                startleAll(e.pos, std::max(e.value, 10.0f), 1.0f);
                crowd.alarm(e.pos, std::max(e.value, 10.0f));
                earMix.gun(e.pos, std::max(e.value, 10.0f), settings.volume(Opt::VolumeGuns));
                quarrel = 6.0f;
                if (newYork) streetHeard(ChatWhat::Shot, e.pos, 1.0f, true);
                if (newYork && e.shooter == kPlayerEntity) {
                    // As far as the first thing the same shot has met.
                    float reach_ = 120.0f, at = 0.0f;
                    for (const WeaponEvent& hit : wsys.events())
                        if (hit.type == WeaponEventType::Impact || hit.type == WeaponEventType::Damage) reach_ = std::min(reach_, length(hit.pos - e.pos));
                    if (const int man = police.ray(e.pos, e.dir, reach_, at); man >= 0) police.hurt(man, 34.0f, e.dir * 6.0f, true);
                }
                // `impulse` is the free recoil in joules. A share of that
                // reaches the feet: the shoulder takes the rest. On ice
                // a magnum is a stagger, not just a camera kick.
                if (e.shooter == kPlayerEntity && e.impulse > 2.0f &&
                    !driving && !heroFall.active() && !swimming) {
                    const float dv = std::sqrt(2.0f * e.impulse /
                                               std::max(hero.mass(), 1.0f)) * 0.50f;
                    const Vec3 back = normalizeSafe(Vec3(-e.dir.x, 0.0f, -e.dir.z),
                        Vec3(-std::sin(hero.state().yaw), 0.0f,
                             -std::cos(hero.state().yaw)));
                    if (dv > 0.10f)
                        hero.addImpulse(back * dv);
                    if (dv > 1.05f && hero.traction() < 0.58f)
                        heroFall.hit(hero, back * (dv * hero.mass() * 0.40f),
                                     heroBody.height * 0.72f);
                }
                {
                    Witness ears[48];
                    int nEar = 0;
                    for (int i = 0; i < crowd.count() && nEar < 48; ++i) {
                        if (crowd.actor(i).health <= 0.0f) continue;
                        ears[nEar++].pos = crowd.actor(i).pos() + Vec3(0, 1.55f, 0);
                    }
                    crime(Crime::Discharge, e.pos, ears, nEar);
                }
                break;
            case WeaponEventType::Damage:
                if (e.entity >= wildlife.entityBase)
                    wildlife.applyHitEntity(e.entity, e.pos, e.value);
                else if (e.entity == kPlayerEntity) {
                    heroHealth = std::max(0.0f, heroHealth - e.value * settings.harm());
                    quarrel = 6.0f;
                    {
                        const Vec3 d = e.pos - hero.state().pos;
                        const Vec3 right(std::cos(hero.state().yaw), 0.0f,
                                         -std::sin(hero.state().yaw));
                        const float lat = dot(d, right);
                        const int side = (lat < -0.04f) ? -1 : (lat > 0.04f) ? 1 : 0;
                        heroWounds.hit(e.zone, WoundKind::Bullet,
                                       std::max(e.value * 28.0f, e.impulse * 50.0f),
                                       side);
                    }
                    if (!driving && !heroFall.active()) {
                        const Vec3 shove = Vec3(e.dir.x, 0.0f, e.dir.z) *
                                           std::max(e.impulse, 1.0f);
                        if (lengthXZ(shove) >= 2.5f)
                            heroFall.hit(hero, shove * 3.2f, heroBody.height * 0.72f);
                    }
                } else if (e.entity >= kOnlineEntity0 &&
                           e.entity < kOnlineEntity0 + kOnlineMaxPeers) {
                    const RemoteBody* rb = remotes.findEntity(e.entity);
                    if (rb)
                        online.sendHit(rb->id, e.value, e.pos);
                } else if (e.entity >= 1) {
                    crowd.applyHit(e.entity, sh.eyePos, e.value,
                                   Vec3(e.dir.x, 0.0f, e.dir.z) * e.impulse);
                    Witness ears[48];
                    int nEar = 0;
                    Crime hit = Crime::Assault;
                    for (int i = 0; i < crowd.count() && nEar < 48; ++i) {
                        const Actor& a = crowd.actor(i);
                        if (a.entity == e.entity && a.health <= 0.0f) hit = Crime::Murder;
                        if (a.health <= 0.0f) continue;
                        ears[nEar++].pos = a.pos() + Vec3(0, 1.55f, 0);
                    }
                    for (int c = 0; c < wanted.copCount(); ++c) {
                        if (lengthXZ(wanted.cop(c).pos - e.pos) < 1.65f)
                            hit = (hit == Crime::Murder) ? Crime::CopKill : Crime::CopHit;
                    }
                    crime(hit, e.pos, ears, nEar);
                }
                break;
            case WeaponEventType::Impact:
            case WeaponEventType::Penetrate:
                if (e.entity >= 0) break;                 // it hit somebody, not a thing
                // `dir` on an impact is the surface normal, so the round was
                // travelling into it.
                if (CurbTrace at; newYork && curb.trace(e.pos + e.dir * 0.6f, e.dir * -1.0f, 1.4f, at)) { curb.shoot(at); break; }
                if (!carplay.takeBullet(e.pos, e.dir * -1.0f, e.value)) {
                    if (loose.hitPoint(e.pos, e.dir * -1.0f, e.value))
                        earMix.impact(e.pos, e.value);
                    else
                        barriers.hitPoint(e.pos, e.dir * -1.0f, e.value);
                }
                break;
            case WeaponEventType::Explosion: {
                if (newYork) curb.blast(e.pos, std::max(e.value, 3.0f));
                // The event carries the radius and the damage; the blast is
                // worth roughly a kilojoule of structure per point of it.
                const float energy = (float)e.count * 1100.0f;
                carplay.takeBlast(e.pos, energy, e.value);
                loose.blast(e.pos, e.value, energy);
                barriers.blast(e.pos, e.value, energy);
                startleAll(e.pos, std::max(e.value * 2.4f, 20.0f), 1.0f);
                crime(Crime::Property, e.pos, nullptr, 0, 1.4f);
                // Asphalt is not fuel. The blast pours a puddle, then asks
                // whether that puddle (or the grass it landed on) takes.
                fires.setFuelDisk(e.pos, std::max(e.value * 0.28f, 1.6f),
                                  FuelKind::Petrol, 0.80f, weather.wetness());
                fires.igniteAt(e.pos, std::max(e.value * 0.40f, 2.4f), 1.0f);
                break;
            }
            default:
                break;
            }
        }

        float punchPitch = 0.0f, punchYaw = 0.0f;
        if (!newYork) {
            wanted.setPursuit(cs.pos, cs.velocity, cs.yaw, driving);
            const bool hidden = !wanted.inSearch(cs.pos) || interiors.indoors()
                || (wanted.copCount() > 0 && !wanted.seen());
            wanted.update(dt, hidden);
        }
        for (int i = 0; i < wanted.copCount(); ++i) {
            Cop& cop = wanted.cop(i);
            LooseWorld::Support copLid;
            if (loose.groundAt(cop.pos, 0.32f, copLid) && copLid.ok &&
                copLid.y > cop.pos.y - 0.05f) {
                cop.pos.y = copLid.y;
                if (lengthXZ(copLid.vel) > 0.05f) {
                    cop.pos.x += copLid.vel.x * dt;
                    cop.pos.z += copLid.vel.z * dt;
                }
            }
            if (loose.supportAt(cop.pos, 0.32f, copLid) && copLid.ok)
                loose.load(copLid.slot, cop.pos, 82.0f, cop.vel, dt, 0.0f);
            const float y = loose.shoveBody(cop.pos, 0.32f, cop.vel, 82.0f);
            const Vec3 dv = loose.lastShoveOnBody();
            cop.vel.x += dv.x;
            cop.vel.z += dv.z;
            if (y > 0.02f && lengthXZ(dv) > 0.05f) {
                cop.pos.x += dv.x * dt;
                cop.pos.z += dv.z * dt;
            }
        }
        if (wanted.endingReady()) {
            const Vec3 pad = wanted.respawnPoint();
            rest.reset();
            cabRide.reset();
            if (carplay.driving() || carplay.entryActive()) {
                carplay.putOut();
                fists.reset();
                cameraFollowsCar(false);
            }
            heroFall.reset();
            hero.setDown(false);
            hero.teleport(pad);
            hero.setYaw(spawnYaw);
            hero.setVelocity(Vec3());
            loco.reset(hero.state());
            cam.init(hero.state());
            gfx.postfx().resetHistory();
            wanted.finishEnding();
        }
        const Vec3 cabStart=taxiCab.pos;
        if (newYork) {
            // The fleet has driven it already, with the rest of the traffic.
            if (taxi.seated() && taxi.destIndex() != cabFor) {
                cabFor = taxi.destIndex();
                fleet.sendCab(taxi.destPos());
            }
            const FleetPose& p = fleet.poses()[0];
            taxiCab.pos = p.pos;
            taxiCab.yaw = p.yaw;
            taxi.setRouteLeft(fleet.cab().left());
            taxi.update(dt, p.pos, p.speed > 0.1f);
        } else
            taxi.drive(dt, taxiCab.pos, taxiCab.yaw);
        cabSpin += lengthXZ(taxiCab.pos-cabStart)/cabSpec.tyre.radius;
        // A passenger looks where they like, but the view turns with the vehicle.
        const int riding = busAboard >= 0 ? busAboard + 1 : newYork && taxi.seated() ? 0 : -1;
        if (riding >= 0 && riding == wasRiding)
            cam.addAimPunch(0.0f, std::remainder(fleet.poses()[(size_t)riding].yaw - ridingYaw, TWO_PI));
        else if (riding >= 0) cam.setOrbit(fleet.poses()[(size_t)riding].yaw, 0.12f);
        if (riding != wasRiding && (riding == 0 || wasRiding == 0) && !carplay.driving()) cameraFollowsCar(riding == 0);
        wasRiding = riding;
        if (riding >= 0) ridingYaw = fleet.poses()[(size_t)riding].yaw;
        if (train.aboard()) {
            const Vec3 in = train.where(nycSeconds + dt);
            hero.teleport(in);
            hero.setYaw(train.yaw(nycSeconds + dt));
            if (!wasOnTrain) cam.setOrbit(hero.state().yaw, 0.12f);
        }
        wasOnTrain = train.aboard();
        if (newYork && !carried() && hero.state().pos.y < -2.0f) {                  // under: a moving stair takes him along; a train does not stop for him
            const Vec3 by = underGame.carried(hero.state().pos, nycSeconds, dt);
            if (lengthSq(by) > 0.0f) hero.teleport(hero.state().pos + Vec3(by.x, 0, by.z));
            if (UnderBlow blow; underGame.struck(blow)) {
                heroHealth = std::max(0.0f, heroHealth - blow.damage);
                heroFall.knock(hero, blow.push, 0.8f * heroBody.height);
            }
        }
        if (newYork && underTour > 0 && totalTime >= flagValue(L"-shotfrom", 0.0f)) {     // under: -undertour n: another view of the subway every n frames
            Vec3 at; float look;
            const int k = std::max(underFrame - 2, 0), view = k / underTour + underFrom;
            gfx.post().motionBlur = false;
            if (UnderGame::tour(view, at, look)) {
                if (k % underTour < 6) { hero.setGroundHeight(at.y); hero.teleport(at); hero.setYaw(look); cam.setOrbit(look, 0.10f); heroProbe.refY = at.y; }
                ++underFrame;
            }
        }
        if (newYork) {
            sea.sail(harbour, nycSeconds, dt);
            for (int i = 0; i < 2; ++i) {
                boats[i].step(dt, i == boatAboard ? helm : BoatHelm{}, sea, weather.out().wind);
                boats[i].foam(water, dt);
            }
            if (ride.aboard()) {
                hero.teleport(ride.where(nycSeconds + dt));
                hero.setYaw(ride.yaw(nycSeconds + dt));
            } else if (boatAboard >= 0) {
                hero.teleport(boats[boatAboard].feet());
                hero.setYaw(boats[boatAboard].yaw());
            }
            const bool turns = ride.aboard() || boatAboard >= 0;
            const float now = ride.aboard() ? ride.carrier(nycSeconds + dt) : boatAboard >= 0 ? boats[boatAboard].yaw() : 0.0f;
            if (turns && wasCarried) cam.addAimPunch(0.0f, std::remainder(now - carrierYaw, TWO_PI));
            else if (turns) cam.setOrbit(hero.state().yaw, 0.14f);
            carrierYaw = now;
            wasCarried = turns;
            GamesFeed gf;
            gf.dt = dt; gf.feet = hero.state().pos; gf.aim = cam.forward();
            gf.button = win.mouseCaptured() && win.keyDown(VK_LBUTTON);
            gf.hour = timeOfDay;
            gf.rain = saturate(weather.rainRate() / 5.0f);
            games.update(gf);
        }
        if (busAboard >= 0) {
            hero.teleport(fleet.aboard(busAboard));
            hero.setYaw(fleet.poses()[(size_t)busAboard + 1].yaw);
        }
        // It turns like a car, not like the arrow it is steered by.
        if (newYork) cabYaw = taxiCab.yaw;        // the fleet steers it
        else cabYaw = wrapPi(cabYaw + clampf(wrapPi(taxiCab.yaw - cabYaw), -2.2f * dt, 2.2f * dt));
        cabRide.place(taxiCab.pos + Vec3(0, newYork ? cabSpec.cgHeight : ground.heightAt(taxiCab.pos.x, taxiCab.pos.z) - taxiCab.pos.y + cabSpec.cgHeight, 0), cabYaw);
        cabRide.update(dt);
        if (cabRide.seated() && taxi.phase() == TaxiPhase::Boarding && taxi.board(taxiCab.pos) && timesSquare) {
            // Into the lane first, then along it.
            const Vec3 lane(-4.0f, 0, taxiCab.pos.z + (taxi.destPos().z < taxiCab.pos.z ? -6.0f : 6.0f));
            taxi.setWaypoints(&lane, 1);
        }
        if (cabRide.holds()) {
            pose = cabRide.pose();
            hero.setGroundHeight(cabRide.feet().y);
            hero.teleport(cabRide.feet());
            hero.setYaw(cabRide.yaw());
        } else if (taxi.seated()) {
            const Vec3 fwd(std::sin(taxiCab.yaw), 0.0f, std::cos(taxiCab.yaw));
            const Vec3 right = cross(Vec3(0, 1, 0), fwd);
            hero.teleport(taxiCab.pos + fwd * -0.25f + right * 0.42f);
            hero.setYaw(taxiCab.yaw);
        }
        gun.consumeAimPunch(punchPitch, punchYaw);
        cam.addAimPunch(punchPitch, punchYaw);
        cam.setAim(aimAside ? 0.0f : gun.adsFrac(), aimAside ? 1.0f : gun.zoom());

        // The camera does not know what it is following: a car hands it the
        // same CharacterState a person does, only with a car's speeds in it.
        if (carplay.driving()) driveCam.update(dt, carplay.car());
        const CharacterState camState = carplay.driving() ? carplay.cameraState() : cs;
        if (pad.connected()) {
            if (padOn && carplay.driving() && settings.on(Opt::Rumble)) pad.pulse(driveCam.rumbleLow(), driveCam.rumbleHigh(), 0.10f);
            pad.update(dt);
        }
        if (entryDemo.on()) {
            wanted.reset();             // no arrest in the middle of a picture
            Vec3 eye, at;
            if (entryDemo.seat()) entryDemo.seatCamera(eye, at);
            else if (entryDemo.cab()) entryDemo.camera(taxiCab.pos, Quat::rotY(cabYaw), cabSpec.bodyWidth, 0.0f, eye, at);
            else entryDemo.camera(carplay.car().position() - Vec3(0, carplay.car().spec.cgHeight, 0),
                             Quat::rotY(quatYawOf(carplay.car().rotation())),
                             carplay.car().spec.bodyWidth, carplay.cockpit().hip.z, eye, at);
            cam.setFixedView(eye, at, 0.80f);
        }
        // The camera must be allowed to follow the body under the surface, so
        // its floor is the sea bed rather than the old flat plane.
        cam.floorHeight = water.bedHeight(cs.pos.x, cs.pos.z) + 0.30f;
        if (heroOnDeck) cam.floorHeight = feetGround.height + 0.30f;
        if (newYork && carplay.driving()) {
            const Vec3 lens = cam.position();
            cam.floorHeight = std::max(carProbe.height(lens.x, lens.z), -0.1f) + 0.45f;
        }
        cam.focusHeight = driving ? 1.55f : 1.34f - .355f*heroRig.scale*cs.crouch;
        // The mouse is captured, so on a scripted screenshot run the camera
        // would be pointed by wherever the real cursor happened to drift while
        // the window had focus. That, not the simulation, was why two -shot
        // runs of the same second came back looking at different things.
        const bool scripted = fixedStep > 0.0f;
        const bool onModel = !selecting && inspect && !imported.empty();
        CharacterState camFollow = camState;
        if (onModel) { camFollow.pos = modelCentre; camFollow.yaw = 0.0f; }
        // Orbit locks have to be set BEFORE update: setOrbit after it left
        // the face shot a frame late and let the mouse walk the boom off
        // -front on the same tick.
        if (selecting) {
            cam.focusHeight = dresser.height;
            cam.setArmLength(dresser.reach);
            cam.frameShift = -0.17f * dresser.reach;      // beside the panel, not under it
            cam.setAim(0.0f, 1.0f);
            cam.lockOrbit(camState.yaw + PI - 0.42f + dresser.turn, 0.06f);
        } else if (onModel) {
            // Slightly above the horizontal and turned a few degrees off axis:
            // a sphere lit and viewed from the same direction shows its
            // highlight dead centre, which is the one angle at which roughness
            // is hardest to read.
            cam.minDistance = 0.3f;
            cam.focusLift = 0.0f;
            cam.bobScale = 0.0f;
            cam.setArmLength(modelReach);
            cam.lockOrbit(faceTurn - 0.22f, 0.30f);
        } else if (shotAt > 0.0f && driving && !chaseShot && !autoDrive) {
            // A 3/4 front at eye height, so a screenshot of the car is the car
            // and not a roof plan of the village.
            cam.bobScale = 0.0f;
            cam.minDistance = 2.8f;
            cam.focusHeight = 0.85f;
            cam.focusLift = 0.0f;
            cam.setArmLength(4.8f);
            cam.lockOrbit(camState.yaw + PI + 0.85f, 0.06f);
        } else if (runDemo && demo && faceCam && !driving) {
            // From one side of the street, whichever way he turns.
            cam.setAim(0.0f, 1.0f);             // with -aim the legs stay in the picture
            cam.bobScale = 0.0f;
            cam.focusHeight = 0.95f;
            cam.focusLift = 0.0f;
            cam.setArmLength(faceDist > 0.0f ? faceDist : 4.0f);
            cam.lockOrbit(spawnYaw + PI + faceTurn, 0.08f);
        } else if (faceCam) {
            cam.bobScale = 0.0f;
            if (faceDist > 0.0f) {
                cam.minDistance = 0.30f;
                cam.focusLift  = 0.37f;          // chest focus -> eye line
                cam.setArmLength(faceDist);
            }
            cam.lockOrbit(camState.yaw + PI + faceTurn, driving ? 0.14f : 0.05f);
        } else if (crouchDemo && demo && !driving && !cam.fixedView()) {
            cam.focusHeight = .965f - .155f*cs.crouch;
            cam.lockOrbit(spawnYaw + PI + 1.11f, .074f);
            cam.setArmLength(2.60f);
        } else if (touchDemo > 0 && demo && !driving && !cam.fixedView()) {
            cam.focusHeight = 1.0f;
            cam.lockOrbit(spawnYaw + (heroCam ? 0.35f : PI * 0.5f), heroCam ? .16f : .10f);
            cam.setArmLength(3.0f);
        } else if (wallDemo && demo && !driving && !cam.fixedView()) {
            cam.focusHeight = 1.0f;
            cam.lockOrbit(flagValue(L"-wallview", 90.0f) * DEG2RAD + quatYawOf(Quat::rotY(cs.yaw)), .12f);
            cam.setArmLength(3.2f);
        } else if (jumpDemo && demo && !driving && !cam.fixedView()) {
            cam.bobScale = 0.0f;
            cam.focusHeight = 1.0f;
            cam.lockOrbit(spawnYaw + flagValue(L"-jumpdemo", 0.0f) * DEG2RAD + PI * 0.5f + faceTurn, .06f);
            cam.setArmLength(faceDist > 0.0f ? faceDist : 3.6f);
        } else if (walkDemo && demo && !driving && !cam.fixedView()) {
            // Hold the camera on the same side of the path through the turn.
            cam.focusHeight = 1.02f;
            cam.lockOrbit(PI + .66f, .14f);
            cam.setArmLength(2.75f);
        } else if (showPortrait && !driving) {
            // Head and shoulders from the character's front-left, so the
            // rifle on the right hand stays out of the face. The first frames
            // ignore the mouse: capture recentres it, and a one-pixel drift
            // would throw the portrait away before anyone has looked.
            const float dx = scripted ? 0.0f : win.mouseDX();
            const float dy = scripted ? 0.0f : win.mouseDY();
            const bool steer = !scripted && totalTime > 3.0f &&
                (std::fabs(dx) > 28.0f || std::fabs(dy) > 28.0f ||
                 std::fabs(win.wheel()) > 0.05f ||
                 win.keyDown('W') || win.keyDown('A') ||
                 win.keyDown('S') || win.keyDown('D'));
            if (steer) {
                showPortrait = false;
                cam.unlockOrbit();
                cam.focusLift = 0.0f;
                cam.fovOverride = 0.0f;
                cam.frameShift = 0.0f;
                cam.minDistance = 1.4f;
                cam.bobScale = 1.0f;
                cam.setArmLength(3.4f);
                cam.setOrbit(camState.yaw, 0.16f);
                gfx.post().focusRange = savedDofRange;
                gfx.post().maxCoc = savedDofCoc;
                gfx.post().dof = savedDof;
            } else {
                cam.bobScale = 0.0f;
                cam.minDistance = 0.22f;
                cam.focusLift = 0.34f;           // chest focus up to the eyes
                cam.fovOverride = 0.55f;
                cam.frameShift = -0.03f;         // face clear of the minimap
                cam.setArmLength(0.84f);
                const float viewAngle = expressionDemo ? -.58f * std::cos(totalTime*.78f) : -.36f;
                cam.lockOrbit(camState.yaw + PI + viewAngle, 0.025f);
                if (!portraitSnapped) {
                    savedDofRange = gfx.post().focusRange;
                    savedDofCoc = gfx.post().maxCoc;
                    savedDof = gfx.post().dof;
                    cam.snap(camFollow);
                    portraitSnapped = true;
                }
                // A very short focus range replaced the face with the street.
                // This one keeps the skin sharp and only softens the block behind.
                gfx.post().dof = savedDof;
                gfx.post().focusRange = 5.0f;
                gfx.post().maxCoc = 0.005f;
            }
        } else {
            if (showPortrait && driving) {
                showPortrait = false;
                gfx.post().focusRange = savedDofRange;
                gfx.post().maxCoc = savedDofCoc;
                gfx.post().dof = savedDof;
            }
            cam.unlockOrbit();
            cam.focusLift = 0.0f;
            cam.fovOverride = settings.fovOverride(cs.speedNorm);
            cam.frameShift = 0.0f;
            cam.bobScale = settings.sway(!driving);
            if (carplay.driving() && !onModel) camFollow = driveCam.follow(camState);
        }
        // While the panel is up the wheel is its: it is how a slider is nudged
        // without aiming at it, and a zoom on top of that would be a surprise.
        const bool camFrozen = scripted || devpanel.visible() || selecting || menu.owns();
        const bool inCabin = (cockpitView || cabinFilm.inside()) && carplay.driving() && !selecting;
        if (cabinFilm.on()) {
            Vec3 eye, at; float fov;
            cabinFilm.look(carplay.car(), carplay.cockpit().hip, eye, at, fov);
            cam.setFixedView(eye, at, fov);
        } else if (carCam[1] > 0.0f && carplay.driving()) {
            const Vehicle& v = carplay.car();
            const float turn = quatYawOf(v.rotation()) + PI + carCam[0] * DEG2RAD, down = carCam[3] * DEG2RAD;
            const Vec3 at = v.position() + Vec3(0, carCam[2] - v.spec.cgHeight, 0);
            cam.setFixedView(at + Vec3(std::sin(turn) * std::cos(down), std::sin(down), std::cos(turn) * std::cos(down)) * carCam[1], at, 0.85f);
        } else if (inCabin) {
            if (!camFrozen && win.mouseCaptured()) {
                cabinYaw = clampf(cabinYaw + lookX * .0024f, -1.5f, 1.5f);
                cabinPitch = clampf(cabinPitch - lookY * .0024f, -.75f, .48f);
            }
            const Vehicle& vehicle = carplay.car();
            const Quat q = vehicle.rotation();
            const Vec3 eye = vehicle.position() + rotate(q, carplay.cockpit().hip + cabinFrom + driveCam.head().by);
            const Vec3 look = rotate(q * Quat::rotY(cabinYaw) * Quat::rotX(-cabinPitch), Vec3(0,0,1));
            cam.setFixedView(eye,eye + look,1.155f);
        } else if (cockpitActive) {
            cam.clearFixedView();
            cam.snap(camFollow);
        }
        cockpitActive = inCabin;
        // A page that looks somewhere of its own: a home being furnished, the camera.
        if (newYork) {
            ShoreFeed sf;
            sf.t = nycSeconds; sf.dt = dt; sf.hour = timeOfDay; sf.feet = hero.state().pos;
            if (!camFrozen && win.mouseCaptured()) {
                sf.turn = settings.mouseX(win.mouseDX(), false) * .0024f;
                sf.nod = -settings.mouseY(win.mouseDY(), false) * .0024f;
                sf.fire = win.keyDown(VK_LBUTTON);
            }
            sf.cash = fate.cash() * 100;
            sf.use = shorePress && !shore.busy(); sf.leave = shorePress && shore.busy();
            sf.steer = (win.keyDown('D') ? 1.0f : 0.0f) - (win.keyDown('A') ? 1.0f : 0.0f);
            sf.gas = (win.keyDown('W') ? 1.0f : 0.0f) - (win.keyDown('S') ? 1.0f : 0.0f);
            if (shore.busy()) for (int k = 0; k < 9; ++k) if (win.keyPressed('1' + k)) sf.pick = k;
            if (shore.busy() && fate.phase() != WastedPhase::Alive) shore.drop();
            shorePress = false;
            const bool sat = shoreAns.holds;
            shoreAns = shore.update(sf);
            if (shoreThings) shoreThings->show(shore.scene());
            if (shoreAns.cash) {
                shoreCents += (float)shoreAns.cash;
                const int whole = (int)std::floor(shoreCents / 100.0f);
                shoreCents -= 100.0f * (float)whole;
                fate.setCash(std::max(0, fate.cash() + whole));
            }
            if (shoreAns.put) { hero.setGroundHeight(shoreAns.feet.y); hero.teleport(shoreAns.feet); hero.setYaw(shoreAns.yaw); }
            if (!shoreAns.say.empty()) journal.say(ToastKind::Info, L"", std::wstring(shoreAns.say.begin(), shoreAns.say.end()));
            if (shoreAns.cue != ShoreCue::None) {
                EventNoise n;
                const ShoreCue c = shoreAns.cue;
                n.kind = c == ShoreCue::Bell || c == ShoreCue::Win || c == ShoreCue::Ring ? CityVoiceKind::BuoyBell : c == ShoreCue::Splash ? CityVoiceKind::Lapping
                       : c == ShoreCue::Start || c == ShoreCue::Stop ? CityVoiceKind::AirBrake : c == ShoreCue::Shot || c == ShoreCue::Bump ? CityVoiceKind::Hammer : CityVoiceKind::Clatter;
                n.pos = shoreAns.cueAt; n.gain = 0.7f; n.id = 0x08000000u ^ (uint32_t)(nycSeconds * 60.0);
                shoreNoise.assign(1, n);
                shoreNoiseFor = 0.6f;
            }
            if (shoreNoiseFor > 0.0f && (shoreNoiseFor -= dt) <= 0.0f) shoreNoise.clear();
            if (shoreAns.holds) {
                cam.setFixedView(shoreAns.eye, shoreAns.target, shoreAns.fov * PI / 180.0f);
                const Vec3 f = normalizeSafe(shoreAns.target - shoreAns.eye, Vec3(0, 0, 1)), r = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0)), u = cross(f, r);
                cam.setRoll(std::atan2(dot(shoreAns.up, r), dot(shoreAns.up, u)));
            } else if (sat) {
                cam.clearFixedView();
                cam.snap(hero.state());
            }
        }
        if (Vec3 te, tt; newYork) {                            // towers: through the telescope
            float tv = 0.0f;
            if (towersIn.view(te, tt, tv)) { cam.setFixedView(te, tt, tv); towerView = true; }
            else if (towersIn.cabView(cam.yaw(), cam.pitch(), te, tt, tv)) {
                // The walls travel with the lens: what the blur and the history make of the way it goes is a smear.
                if (!towerCab) { towerCab = true; towerCabBlur = gfx.post().motionBlur; }
                cam.setFixedView(te, tt, tv); towerView = true;
                gfx.post().motionBlur = false; gfx.postfx().resetHistory();
            }
            else if (towerView) { towerView = false; cam.clearFixedView(); cam.snap(hero.state()); }
            if (towerCab && (!towersIn.inside() || !towersIn.rides(hero.state().pos, tv))) { towerCab = false; gfx.post().motionBlur = towerCabBlur; }
        }
        if (pagesOut.view && pagesOpen()) {
            cam.setFixedView(pagesOut.eye, pagesOut.target, pagesOut.fovY);
            cam.setRoll(pagesOut.roll);
            pageView = true;
        } else if (pageView) {
            pageView = false;
            cam.clearFixedView();
            cam.snap(hero.state());
        }
        cam.update(camFollow, camFrozen || lookedEarly ? 0.0f : lookX,
                   camFrozen || lookedEarly ? 0.0f : lookY,
                   camFrozen ? 0.0f : win.wheel(), dt);
        if (carplay.driving() && !cam.orbitLocked() && (inCabin || !cam.fixedView())) {
            const DriveCamera::Shake s = inCabin ? driveCam.head() : driveCam.chase();
            cam.nudge(inCabin ? Vec3() : s.by, s.yaw, s.pitch, s.roll);
        }
        guardAfter("camera");

        // rain: sky - everybody has pushed by now: what they threw flies, and is heard.
        {
            if (splashDemo) {
                if (!splashDemoSet) {
                    // The wettest six metres near by, and a puddle beside them.
                    splashDemoSet = true;
                    float best = -1.0f;
                    for (int k = 0; k < 6000; ++k) {
                        const float a = (float)(k % 16) * (PI / 16.0f);
                        const Vec3 d(std::sin(a), 0, std::cos(a));
                        const Vec3 c = hero.state().pos + Vec3((float)((k / 16) % 19 - 9) * 1.5f, 0, (float)(k / 304 - 9) * 1.5f);
                        float least = 1.0e9f, sum = 0.0f;
                        for (int j = -3; j <= 3; ++j) {
                            const float mm = streetWater.depthMM(c.x + d.x * (float)j, c.z + d.z * (float)j);
                            least = std::min(least, mm); sum += std::min(mm, 14.0f);
                        }
                        if (least + sum * 0.2f > best) { best = least + sum * 0.2f; splashAt = c; splashDir = d; }
                    }
                    const Vec3 across(splashDir.z, 0, -splashDir.x);
                    float deep = -1.0f;
                    for (int k = 0; k < 49; ++k) {
                        const Vec3 c = splashAt + across * (1.7f + 0.2f * (float)(k / 7)) + splashDir * (0.3f * (float)(k % 7 - 3));
                        const float mm = streetWater.depthMM(c.x, c.z);
                        if (mm > deep) { deep = mm; splashFoot = c; }
                    }
                    if (camViews.empty())
                        cam.setFixedView(splashAt + across * 5.2f - splashDir * 1.6f + Vec3(0, 1.15f, 0), splashAt + across * 0.8f + Vec3(0, 0.25f, 0), 0.0f);
                    if (camViews.empty() && splashShoe)
                        cam.setFixedView(splashFoot + across * 1.5f + Vec3(0, 0.55f, 0), splashFoot + Vec3(0, 0.12f, 0), 0.0f);
                }
                // Front and rear wheel of one side, 14 m/s, every second and a half.
                const float run = std::fmod(totalTime, 1.5f) * 14.0f - 7.0f, step = 14.0f * dt;
                for (int w = 0; w < 2 && !splashShoe; ++w) {
                    const float at = run - 2.6f * (float)w;
                    if (at < -7.0f || at > 7.0f) continue;
                    streetWater.push(splashAt + splashDir * (at - step), splashAt + splashDir * at,
                                     splashDir * 14.0f, 0.21f, WaterHitKind::Tyre);
                }
                if (std::fmod(totalTime + 0.4f, 0.8f) < dt)
                    streetWater.push(splashFoot, splashFoot + splashDir * 0.12f,
                                     splashDir * 2.6f + Vec3(0, -4.2f, 0), 0.13f, WaterHitKind::Foot);
            }
            splashFx.update(dt, streetWater.hits(), cam.position());
            for (size_t i = 0; i < splashFx.landings().size(); i += 2) {
                const SplashLanding& l = splashFx.landings()[i];
                weather.landDrop(l.pos, 0.0016f, l.speed);
            }
            earMix.beginHiss();
            for (const WaterHit& h : streetWater.hits()) {
                const float speed = length(h.vel);
                if (h.kind == WaterHitKind::Tyre) earMix.hiss(h.pos, h.litres, speed);
                else earMix.splash(h.pos, h.litres, speed);
            }
            earMix.endHiss(dt);
            const Vec3 ear = cam.position();
            float mm = 0.0f;
            for (int k = 0; k < 5; ++k)
                mm += 0.2f * streetWater.depthMM(ear.x + (k == 1 ? 2.0f : k == 2 ? -2.0f : 0.0f), ear.z + (k == 3 ? 2.0f : k == 4 ? -2.0f : 0.0f));
            const float slow = 1.0f - std::exp(-dt / 0.35f);
            const bool inCar = inCabin;
            auto ease = [&](float& v, float want) { v += (want - v) * slow; };
            ease(rainHeard.car, inCar ? 1.0f : 0.0f);
            ease(rainHeard.roof, !inCar && (interiors.indoors() || weather.sheltered(ear)) ? 1.0f : 0.0f);
            ease(rainHeard.puddle, saturate(mm / 3.0f));
            ease(rainHeard.drip, 1.0f - saturate(weather.current().rain * 5.0f));
        }

        // The ear sits at the camera. Walls are the same boxes the crowd
        // walks around, so a bang behind the shed is the Hearing number.
        {
            earMix.setEar(cam.position(), cam.forward());
            HearWall walls[48];
            int nw = 0;
            for (size_t i = 0; i < obstacles.size() && nw < 48; ++i) {
                const Obstacle& o = obstacles[i];
                if (o.half.x <= 0.05f || o.half.y <= 0.05f) continue;
                if (o.center.y < -10.0f) continue;
                if (looksMovable(o.half)) continue;
                HearWall& w = walls[nw];
                w.center = o.center;
                w.half = o.half;
                w.absorb = 0.84f;
                ++nw;
            }
            earMix.setWalls(walls, nw);
            earMix.setWind(weather.out().windLoudness * settings.volume(Opt::VolumeWeather));
            earMix.setRain(weather.out().rainLoudness * settings.volume(Opt::VolumeWeather), rainHeard);
            const Engine& eng = carplay.car().pt().engine();
            engineVoice.fit((int)carplay.kind(), eng.spec());
            earMix.setEngine(eng.audio(), carplay.car().position(), &engineVoice, rainHeard.car, 0.0f);
            earMix.setSkid(carplay.car().skid(), carplay.car().position());
            earMix.setRoad(carplay.car().airborne() ? 0.0f : length(carplay.car().velocity()), carplay.car().position(), rainHeard.car);
            earMix.update(dt);
            const float loud = settings.outputGain(GetForegroundWindow() == win.hwnd()) * (paused ? 0.25f : 1.0f);
            earOut.setGain(loud);
            if (cityEar) {
                CitySoundFeed::Moment m;
                m.seconds = nycSeconds; m.hour = timeOfDay;
                m.ear = cam.position(); m.forward = cam.forward();
                m.inCabin = inCabin; m.volume = loud * 1.15f;
                cityEar->update(m, traffic, fleet, service, crowd, weather, nycMovers, dt);
            }
            if (pages) {
                CityPagesFeed f = pagesFeed(dt);
                f.musicVolume = loud;
                pages->sound(f, traffic, carplay.driving());
            }
            earOut.update(earMix);
        }

        // The player's pose belongs to the player's rig; the mesh is the
        // shared one, scaled onto it. Same call the crowd makes.
        pose.skinningMatrices(rig.skel, heroRig.scale / rig.scale, bones);
        if (!resident.hasFingers()) fistClench(rig, fists, bones);
        const bool seated = carplay.driving() || carplay.entryActive();
        const bool skates = newYork && !seated && seasonsLife.ride().on;
        if (skates) seasonsDraw.rider(seasonsLife.ride(), nycSeconds, rig, riderBones);
        const bool trainSeat = train.aboard() && train.seat >= 0;                   // under: he sits like everybody else there
        if (trainSeat) { riderBones.resize(bones.size()); underGame.seated(train, rig, heroRig.scale / rig.scale, cs.pos, cs.yaw, riderBones); }
        const std::vector<Mat4>& playerBones = seated ? carplay.driverBones() : skates || trainSeat ? riderBones : bones;
        if ((int)playerBones.size() > rig.hand[1]) {
            HandCue cue;
            cue.speed = cs.speed;
            cue.seated = seated;
            cue.wheel = carplay.driving() && !carplay.entryActive();
            for (int i = 0; i < 2 && cue.wheel; ++i) cue.loose[i] = carplay.rimLoose(i);
            cue.swimming = swimming;
            cue.climbing = climbs();
            cue.falling = heroFall.active() || jumper.airborne();
            cue.armed = !seated && !unarmed && gun.valid() && !swimming && !pathOwns();
            cue.weapon = cue.armed ? heroHold.weight() : 0.0f;
            cue.firing = shotAge < 0.10f;
            cue.talking = talk.talking();
            for (int i = 0; i < 2; ++i) {
                cue.fist[i] = fists.clenched(i);
                cue.push[i] = heroBrush.palm(i) > 0.35f;
            }
            HandGoal fingers[2];
            handGoals(cue, fingers);
            heroWall.fingers(fingers);
            heroHands.update(dt, fingers, playerBones[rig.hand[0]], playerBones[rig.hand[1]]);
        }
        if ((int)playerBones.size() > rig.head) {
            const Mat4& head = playerBones[rig.head];
            const Vec3 air = (seated || interiors.sealed()) ? Vec3() : weather.windAt(HairMotion::centre(head));
            hair.update(head, air, dt, seated);
            face.update(head, faceIn, dt);
        }
        if (livingOn) {
            LivingBody& me = heroLivings[woman];
            me.load = MuscleLoad();
            me.load.mass = heroBody.mass;
            me.load.water = swimming ? 1.0f : 0.0f;
            me.load.carried = seated || seatUse().on() || taxi.seated() ? 1.0f : swimming ? .95f : 0.0f;
            const bool armed = !seated && !unarmed && gun.valid() && !swimming && !pathOwns();
            // Stepping onto a bench goes through the same stages, but there the leg does the lifting.
            const bool hangs = heroVault.kind() != VaultKind::Step && (heroVault.stage() == VaultStage::Hang || heroVault.stage() == VaultStage::Plant);
            for (int i = 0; i < 2; ++i) {
                me.load.held[i] = armed ? 1.7f : 0.0f;                          // a rifle, in two hands
                me.load.grip[i] = hangs ? 1.0f : armed ? .4f : fists.clenched(i);
                if (hangs) me.load.push[i] = Vec3(0, heroBody.mass * 9.81f * .4f, 0);
            }
            if (hangs) me.load.carried = .8f;
            me.move(playerBones.data(), (int)playerBones.size(), dt);
            // The people near the lens; the rest have none and cost nothing.
            crowdLiving.resize((size_t)crowd.count());
            for (int i = 0; i < crowd.count(); ++i) {
                const Actor& a = crowd.actor(i);
                LivingBody& l = crowdLiving[i];
                const float sex = (float)((i + i / kBodyVariants) & 1);     // the mesh drawCrowd gives them
                if (!l.born) l.be(shapeOfBody(a.phys, sex), sex, .35f, (uint32_t)i + 2u, a.phys.age);
                l.skin.update(dt, skinInAir(weather.temperature(), a.ctrl.effort(), a.fleeTimer > 0.0f ? 1.0f : 0.0f), l.shape);
                if (a.bones.empty() || lengthSq(a.pos() - cam.position()) > sq(18.0f)) { l.rest(); continue; }
                l.load.mass = a.phys.mass;
                for (int h = 0; h < 2; ++h) l.load.grip[h] = a.fists.clenched(h);
                l.move(a.bones.data(), (int)a.bones.size(), dt);
            }
            remoteLiving.resize((size_t)std::max(remotes.count(), 0));
            for (int i = 0; i < remotes.count(); ++i) {
                const RemoteBody* r = remotes.at(i);
                LivingBody& l = remoteLiving[i];
                if (!r) { l = LivingBody(); continue; }
                const float sex = 0.0f;                                     // bodyMesh, the only one others are drawn with
                if (!l.born) l.be(shapeOfBody(r->phys, sex), sex, .35f, (uint32_t)i + 1000u, r->phys.age);
                l.skin.update(dt, skinInAir(weather.temperature(), r->ctrl.effort(), 0.0f), l.shape);
                if (r->bones.empty() || lengthSq(r->ctrl.state().pos - cam.position()) > sq(18.0f)) { l.rest(); continue; }
                l.load.mass = r->phys.mass;
                l.move(r->bones.data(), (int)r->bones.size(), dt);
            }
        }

        // `-shotfast`: only the frames that are kept are drawn, for long films
        // on a busy card. A few before the first of them settle the exposure.
        const float filmTime = fallDemo.kind > 0 ? walkTime : totalTime;
        if (shotFast && totalTime < shotAt && filmTime > shotFrom - 0.1f) {
            if (filmTime >= shotFrom && (shotFrame + 1) % sequenceEvery != 0) { ++shotFrame; nycSeconds += dt; continue; }        // under: the trains go on
            gfx.postfx().resetHistory();
        } else if (shotFast && totalTime < shotAt && totalTime > 0.3f) { nycSeconds += dt; continue; }        // under: here too

        // ---- frame constants ----------------------------------------------
        float aspect = (float)win.width() / (float)std::max(1, win.height());
        Mat4 viewProj = cam.view() * cam.proj(aspect);

        // ---- time of day ----------------------------------------------------
        // Weather owns the colour of the sky and the sun; the clock owns the
        // direction. evaluateLighting folds them so a stormy sunset stays
        // stormy and a night no longer lights the ground from underneath.
        const WeatherOutput& wo = weather.out();
        AtmosphereIn atmos;
        atmos.skyColor       = wo.skyColor;
        atmos.sunColor       = wo.sunColor;
        atmos.ambient        = wo.ambient * interiors.ambient();
        atmos.shadowStrength = wo.shadowStrength;
        atmos.fogStart       = wo.fogStart;
        atmos.fogEnd         = wo.fogEnd;
        atmos.wetness        = interiors.sealed() ? wo.wetness * 0.12f : newYork && cam.position().y < -2.0f ? 0.0f : wo.wetness;       // under: dry floors below
        atmos.snowCover      = wo.snowCover;
        atmos.lightningFlash = wo.lightningFlash;
        atmos.cloudiness     = wo.cloudiness;
        LightingState lit = evaluateLighting(timeOfDay, atmos);
        if (newYork) underGame.ambient(cam.position(), train, interiors.ambient(), lit.ambient);      // under: no sky down there
        faceIn.dark = 1.0f - lit.daylight;

        // Cascades are fitted from the camera, not from the character: the split
        // that matters is how far a shadow is from the eye, not from the player.
        // Far clip follows the fog - shadows past the haze buy nothing - and
        // the FOV floor lives inside fit(), so a zoomed optic cannot shrink
        // every cascade and make the shadow crawl.
        {
            CascadeView cv;
            cv.camPos    = cam.position();
            cv.camFwd    = cam.forward();
            cv.camRight  = cam.right();
            cv.camUp     = cam.up();
            cv.tanHalfFovY = std::tan(cam.fov() * 0.5f);
            cv.aspect    = aspect;
            cv.nearZ     = 0.25f;
            cv.farZ      = settings.shadowFar(lit.shadowFar);
            cv.lightDir  = lit.lightDir;
            gfx.fitShadowCascades(cv);
        }
        // Behind the model of the city nobody sees the street: it lives on undrawn.
        const bool mapOnly = bigMap.isOpen() && bigMap.model();
        gfx.device()->setMuted(mapOnly);

        FrameConstants fc;
        fc.viewProj = viewProj;
        Vec3 cp = cam.position();
        fc.camPos[0] = cp.x; fc.camPos[1] = cp.y; fc.camPos[2] = cp.z; fc.camPos[3] = totalTime;

        float tanHalf = std::tan(cam.fov() * 0.5f);
        Vec3 cr = cam.right(), cu = cam.up(), cfw = cam.forward();
        fc.camRight[0] = cr.x; fc.camRight[1] = cr.y; fc.camRight[2] = cr.z;
        fc.camRight[3] = tanHalf * aspect;
        fc.camUp[0] = cu.x; fc.camUp[1] = cu.y; fc.camUp[2] = cu.z; fc.camUp[3] = tanHalf;
        fc.camFwd[0] = cfw.x; fc.camFwd[1] = cfw.y; fc.camFwd[2] = cfw.z;
        fc.camFwd[3] = seaDemo ? 0.0f : bigCity ? 1.0f : 0.22f;   // how built up it is

        // Weather still patches flash / wet into the constants the shaders
        // read; the clock then wins direction, composed colour, fog and fill.
        weather.applyTo(fc);
        applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, lit);

        const float lampDim = lit.lampDim;
        gfx.post().sceneEV = lit.exposureHint;

        // Focus on whatever the camera is following. The boom reports the
        // distance it actually settled at, so a collision pull-in tightens
        // the DOF with it instead of focusing on a wall the lens no longer sees.
        gfx.post().focusDist = cam.focusDistance();

        gfx.clearLights();
        if (newYork) {
            if (timeOfDay < screenHour - 12.0f) ++screenDay;
            screenHour = timeOfDay;
            CityScreensFeed sf;
            sf.seconds = nycSeconds; sf.hour = timeOfDay; sf.day = screenDay;
            sf.celsius = weather.temperature(); sf.rain = saturate(weather.rainRate() / 8.0f);
            sf.wind = length(weather.windAt(cam.position())); sf.snow = weather.snowCover() > 0.1f;
            for (const EventPlan& e : events.today()) {
                const EventPhase ph = e.phase(timeOfDay);
                if (ph == EventPhase::Over) continue;
                sf.news.push_back(cityEventInfo(e.kind).name);
            }
            nyScreens.update(gfx, sf, cam.position());
            nyScreens.lights(gfx, cam.position(), lampDim, 4);
        }
        if (newYork && towersIn.lights(gfx, cam.position())) {}  // towers:
        else if (lampDim > 0.001f || newYork) {
            // Only the nearest fixtures need real lights. Reserve slots for
            // car headlights and screen spill even at a busy intersection.
            const size_t count = bigCity ? std::min<size_t>(16, lamps.size()) : lamps.size();
            // Another floor counts as further off, and a lamp that is out as out of reach.
            const Vec3 lampEye = cam.position();
            const auto cutOff = [&](const Vec3& p) {                     // the current is off in this street
                for (const NyRect& r : events.scene().dark) if (p.x > r.x0 && p.x < r.x1 && p.z > r.z0 && p.z < r.z1) return true;
                return streetFalls && streetGame.dark(p);
            };
            const auto lampRank = [&](const Lamp& l) {
                Vec3 d = l.pos - lampEye;
                if (std::fabs(d.y) > 5.0f) d.y *= 3.0f;
                return lengthSq(d) + ((lampDim > 0.001f || l.always) && !cutOff(l.pos) ? 0.0f : 1e9f);
            };
            if (bigCity)
                std::partial_sort(lamps.begin(), lamps.begin() + count, lamps.end(),
                    [&](const Lamp& a, const Lamp& b) { return lampRank(a) < lampRank(b); });
            for (size_t li = 0; li < count; ++li) {
                const Lamp& L = lamps[li];
                if (cutOff(L.pos)) continue;
                const float burns = L.always ? 1.0f : lampDim;
                if (burns < 0.001f || (lampDim < 0.001f && lampRank(L) > (interiors.indoors() ? 2500.0f : 500.0f))) break;
                PunctualLight p;
                p.position  = L.pos;
                p.color     = L.color;
                p.intensity = L.intensity * burns;
                p.range     = L.range;
                if (L.outerDeg > 0.0f) {
                    p.direction = Vec3(0, -1, 0);
                    p.outerDeg  = L.outerDeg;
                    p.innerDeg  = L.outerDeg * 0.45f;
                }
                // The colour washes are the point lights, and they are the ones
                // that most need a shadow: they sit at knee height, so anything
                // standing in one is lit from below and throws a shadow the
                // length of the floor. Without it the colour simply passes
                // through the body and the person stops standing on anything.
                p.castsShadow = true;
                gfx.addLight(p);
            }
        }

        bikeDemo.lights(gfx, lampDim);
        // Spill from the nearest large LED walls lights the paving and pedestrians.
        if (timesSquare && lampDim > .001f) {
            int active = 0;
            // Mean linear colour of each poster, measured off the sheets. A wall
            // throws the average of its picture, which is far paler than the
            // colour one remembers the picture by.
            const Vec3 colors[] = {Vec3(.466f,.190f,.076f),Vec3(.110f,.186f,.610f),
                                   Vec3(.411f,.100f,.108f),Vec3(.091f,.077f,.249f),
                                   Vec3(.630f,.332f,.221f),Vec3(.250f,.354f,.363f),
                                   Vec3(.069f,.095f,.081f),Vec3(.609f,.337f,.097f),
                                   Vec3(.290f,.091f,.045f),Vec3(.217f,.405f,.429f),
                                   Vec3(.168f,.102f,.030f),Vec3(.499f,.077f,.109f)};
            for (const CityScreen& led : village.screens()) {
                if (led.center.y > 12 || led.width < 7) continue;
                float d = length(led.center - cam.position());
                if (d > 65 || dot(led.normal,cam.position()-led.center)<-3) continue;
                PunctualLight spill;
                // The same panel split TimesScreens::create makes.
                const int nx = std::max(1, int(led.width / led.height + .35f));
                const int ny = std::max(1, int(led.height / led.width + .35f));
                Vec3 mean(0, 0, 0);
                for (int x = 0; x < nx; ++x) for (int y = 0; y < ny; ++y)
                    mean = mean + colors[CityScreen::activePoster(
                        (led.variant + 3*x + 5*y) % CityScreen::posters, totalTime)];
                // It faces one way and it is as big as it is: nothing behind it
                // is lit, and standing under it is not standing in a searchlight.
                spill.position = led.center + led.normal * .3f;
                spill.direction = led.normal;
                spill.outerDeg = 89.f;
                spill.innerDeg = 25.f;
                spill.sourceRadius = .5f * std::sqrt(led.width * led.height);
                spill.intensity = 2.6f*led.width*led.height*lampDim*saturate((65.f-d)/13.f);
                spill.color = mean * (1.f / float(nx*ny));
                spill.range = 46.f;
                spill.castsShadow = false;
                gfx.addLight(spill);
                if (++active==8) break;
            }
        }

        // The car's own lamps. The game decides it is dark enough for them; the
        // car decides which of them still work, so a headlight that has been
        // shot out simply never turns up in this list and that side of the road
        // stays dark. Brake lights come on by themselves.
        {
            carplay.setHeadlights(lampDim > 0.25f);
            feedStreet(carplay.exhaust, traffic, newYork ? &curb : nullptr, newYork ? &fleet : nullptr);
            carplay.exhaust.end(dt);
            PunctualLight carLights[LampCount + 3];                                        // and what comes out of the pipes
            const int n = carplay.collectLights(carLights, LampCount + 3);
            for (int i = 0; i < n; ++i) gfx.addLight(carLights[i]);
        }

        cityRender.addShopLight(gfx, cam.position(), lampDim);
        if (newYork) {
            nycRender.update(gfx, cam.position(), fixedStep > 0.0f || nycFirst);
            { NyUnderCost cost; underRender.update(gfx, cam.position(), fixedStep > 0.0f || nycFirst); }        // under:
            fleetRender.update(dt, nycRender, fleet);
            {
                const Vec3 f = cam.forward(), r = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0));
                wagonRiders.moment = standIns.moment;
                wagonRiders.begin(nycSeconds, FolkFrustum{ cam.position(), f, r, cross(f, r), std::tan(0.5f * cam.fov()), (float)win.width() / (float)std::max(1, win.height()) });
                wagonRender.update(nycRender, service, cam.position(), wagonRiders.someone());
            }
            nycSeconds += dt;
            jobProps->show(jobs.state());
            storyProps->show(story.state());
            talesProps->show(tales.state(), dt);
            {
                FolkFeed ff;
                const float th = std::tan(0.5f * cam.fov()), as = (float)win.width() / (float)std::max(1, win.height());
                ff.eye = cam.position(); ff.fwd = cam.forward();
                ff.cosView = 1.0f / std::sqrt(1.0f + th * th * (1.0f + as * as));
                ff.player = hero.state().pos;
                ff.afoot = !carplay.driving() && !taxi.seated() && busAboard < 0 && !carried();
                ff.hour = timeOfDay; ff.seconds = nycSeconds;
                ff.rain = saturate(weather.rainRate() / 8.0f);
                ff.degrees = weather.temperature();
                town.tend(gfx);
                standIns.moment.degrees = ff.degrees; standIns.moment.rain = ff.rain; standIns.moment.hour = timeOfDay;
                eventsDraw.moment = scenesDraw.moment = seasonsDraw.moment = policeDraw.moment = standIns.moment;
                folk.closed.clear();
                if (games.playing() != CityGame::None) folk.closed.push_back({ hero.state().pos, 1.6f });
                folk.update(ff, dt);
                if (folkCam && camViewAt < camViews.size()) {
                    float c[7] = {};
                    const int got = sscanf_s(camViews[camViewAt].c_str(), "%f,%f,%f,%f,%f,%f,%f", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6]);
                    const Folk::Person* who = nullptr;
                    if (folkCamView == camViewAt) for (const Folk* some : { &street, &folk }) for (const auto& q : some->people()) if (!who && q->key == folkCamKey) who = q.get();
                    if (!who) {
                        std::vector<const Folk::Person*> near_;
                        if (c[5] < 1.0f) { for (const auto& q : street.people()) if (q->walks && q->town >= 0 && q->speed > 0.3f) near_.push_back(q.get()); }
                        else for (const Folk* some : { &folk, &street }) for (const auto& q : some->people())
                            if (!q->walks && q->town >= 0 && folkSays(q->act, (float)std::fmod(nycSeconds, 36000.0), q->who) > 0.3f) near_.push_back(q.get());
                        const Vec3 me = hero.state().pos;
                        std::sort(near_.begin(), near_.end(), [&](const Folk::Person* a, const Folk::Person* b) { return lengthSq(a->pos - me) < lengthSq(b->pos - me); });
                        if (!near_.empty()) { who = near_[(size_t)c[4] % near_.size()]; folkCamKey = who->key; folkCamView = camViewAt; }
                    }
                    if (who && got >= 6) {
                        const Vec3 f(std::sin(who->yaw), 0, std::cos(who->yaw)), r(f.z, 0, -f.x);
                        cam.setFixedView(who->pos + f * c[0] + r * c[1] + Vec3(0, c[2], 0), who->pos + Vec3(0, c[3], 0), got >= 7 ? c[6] * PI / 180.0f : 0.0f);
                    }
                }
                if (riderCam && camViewAt < camViews.size()) {
                    float c[7] = {};
                    const int got = sscanf_s(camViews[camViewAt].c_str(), "%f,%f,%f,%f,%f,%f,%f", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6]);
                    const int kind = (int)c[5], slot = kind * 100 + (int)c[4];
                    struct Seen { uint32_t id; Vec3 pos; float yaw; };
                    std::vector<Seen> all;
                    if (kind == 3) for (size_t i = 1; i < fleet.poses().size(); ++i) all.push_back({ (uint32_t)i, fleet.poses()[i].pos, fleet.poses()[i].yaw });
                    else if (kind >= 10) { for (int busy = 1; busy >= 0 && all.empty(); --busy) for (const ServiceUnit& u : service.units()) if (u.out() && (int)u.kind == kind - 10 && (u.working || !busy)) all.push_back({ (uint32_t)(&u - service.units().data()), u.state.pos, u.state.yaw }); }
                    else for (int i = 0; i < traffic.count(); ++i) {
                        const TrafficCar& tc = traffic.car(i);
                        if (tc.model < 0 || tc.wrecked()) continue;
                        const NyCarSort s = nyCarInfo((NyCarId)tc.model).sort;
                        const int is = s == NyCarSort::Cab ? 1 : s == NyCarSort::Van || s == NyCarSort::Lorry ? 2 : 4;
                        if (kind == 0 || kind == is) all.push_back({ tc.id, tc.pos - Vec3(0, tc.cgHeight, 0), tc.yaw });
                    }
                    const Seen* who = nullptr;
                    if (riderCamOf.count(slot)) for (const Seen& s : all) if (s.id == riderCamOf[slot]) who = &s;
                    if (!who && !all.empty()) {
                        const Vec3 me = hero.state().pos;
                        std::sort(all.begin(), all.end(), [&](const Seen& a, const Seen& b) { return lengthSq(a.pos - me) < lengthSq(b.pos - me); });
                        who = &all[(size_t)c[4] % all.size()];
                        riderCamOf[slot] = who->id;
                    }
                    if (who && got >= 6) {
                        const Vec3 f(std::sin(who->yaw), 0, std::cos(who->yaw)), r(f.z, 0, -f.x);
                        cam.setFixedView(who->pos + f * c[0] + r * c[1] + Vec3(0, c[2], 0), who->pos + Vec3(0, c[3], 0), got >= 7 ? c[6] * PI / 180.0f : 0.0f);
                    }
                }
                {
                    const Vec3 f = cam.forward(), r = normalizeSafe(cross(Vec3(0, 1, 0), f), Vec3(1, 0, 0));
                    const auto began = std::chrono::steady_clock::now();
                    carFolk.moment = standIns.moment;
                    carFolk.begin(nycSeconds, FolkFrustum{ cam.position(), f, r, cross(f, r), th, as });
                    carFolk.traffic(traffic, drivers, carStock, timeOfDay);
                    carFolk.buses(fleet, timeOfDay);
                    if (fleet.cabOut()) carFolk.hired(matFromQuatPos(Quat::rotY(cabYaw), taxiCab.pos + Vec3(0, cabSpec.cgHeight, 0)), cabRoom, 0.0f);
                    if (carFolk.on && benchFrames > 0) { riderMs.push_back(std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - began).count()); riderMost = std::max(riderMost, carFolk.shown()); }
                }
                street.cap = settings.share(Opt::People, nyc.cfg.streetFolk);
                street.closed.clear();
                for (const EventPerson& p : events.scene().people) street.closed.push_back({ p.pos, 0.6f });
                for (const EventPerson& p : incidents.scene().people) street.closed.push_back({ p.pos, 0.6f });
                for (const PoliceFigure& p : police.figures()) street.closed.push_back({ p.body.pos, 0.6f });
                for (const SeasonPerson& p : seasonsLife.scene().people) street.closed.push_back({ p.body.pos, 0.6f });
                for (const SceneKeep& k : scenes.keeps()) street.closed.push_back({ k.at, k.radius });
                if (street.stage) {
                    minds.cap = street.cap; minds.reach = street.reach; minds.farOff = street.farOff;
                    MindFeed mf;
                    mf.eye = ff.eye; mf.fwd = ff.fwd; mf.cosView = ff.cosView; mf.player = ff.player; mf.afoot = ff.afoot;
                    mf.playerVel = Vec3(hero.state().velocity.x, 0, hero.state().velocity.z);
                    mf.hour = ff.hour; mf.day = events.day(); mf.seconds = ff.seconds; mf.rain = ff.rain; mf.degrees = ff.degrees;
                    mindCars(streetCars, ff.eye, 170.0f, mindCarList);
                    mindBuses(fleet, mindBusList);
                    mindBids(streetOrders, mindBidList);
                    mindKeepList.clear();
                    mindKeeps(street.closed, mindKeepList);
                    mindSights.clear();
                    for (size_t i = 0; i < folk.plan().buskers.size(); ++i) {
                        const FolkBusker& b = folk.plan().buskers[i];
                        if (std::fabs(Land::over(b.at)) < 1.5f && lengthXZ(b.at - ff.eye) < 140.0f)       // relief: over his own ground
                            mindSights.push_back({ b.at, 1.8f, 16.0f, 0.4f, MindLure::Music, 0x1000u + (uint32_t)i });
                    }
                    for (size_t i = 0; i < events.today().size(); ++i) {
                        const EventPhase ph = events.today()[i].phase(timeOfDay);
                        const EventSite& s = events.site(events.today()[i]);
                        if (ph != EventPhase::Before && ph != EventPhase::Over && lengthXZ(s.at - ff.eye) < 200.0f)
                            mindSights.push_back({ s.at, 3.0f, 40.0f, 0.5f, MindLure::Event, 0x2000u + (uint32_t)i });
                    }
                    mf.cars = &mindCarList; mf.buses = &mindBusList; mf.sights = &mindSights; mf.keeps = &mindKeepList; mf.bids = &mindBidList;
                    // minds: where their lives have got to, before their bodies are moved
                    SoulCityFeed sf;
                    sf.mind = &mf; sf.clock = runClock ? clockSpeed : 0.0f; sf.year = kYearStart; sf.snow = weather.snowCover();
                    sf.him.coat = shops.outfit(); sf.him.driving = carplay.driving(); sf.him.paint = sf.him.driving ? (int)(plate % 8u) : -1; sf.plate = plate;
                    sf.him.armed = weaponDrawn && ff.afoot; sf.him.stars = wanted.stars(); sf.aiming = aimingNow; sf.quiet = pageOpen;
                    for (const PoliceFigure& p : police.figures()) if (p.wear >= PoliceWear::Officer && p.wear <= PoliceWear::Rider) sf.officers.push_back(p.body.pos);
                    soulCity.update(sf, dt);
                    // -meet <s>[,<pick>]: that far in he stands before one of them, for a picture. pick 1: two who talk
                    if (meetAt > 0.0f && totalTime > meetAt && !chat.speaking()) {
                        const SoulNear* who = nullptr;
                        for (const SoulNear& n : soulCity.near_())
                            if (n.speed < 0.2f && !n.phone && (meetPick != 1 || n.pair) && (!who || n.away < who->away)) who = &n;
                        if (who) {
                            meetAt = meetPick == 1 ? 0.0f : totalTime + 1.0f;                    // until one of them stays
                            if (meetPick != 1) talkKey = true;
                            const Vec3 to = who->pos + Vec3(std::sin(who->yaw + (meetPick == 1 ? 1.2f : 0.0f)), 0, std::cos(who->yaw + (meetPick == 1 ? 1.2f : 0.0f))) * (meetPick == 1 ? 2.6f : 1.7f);
                            const float yaw = std::atan2(who->pos.x - to.x, who->pos.z - to.z);
                            hero.setGroundHeight(who->pos.y); hero.teleport(to); hero.setYaw(yaw); hero.setVelocity(Vec3());
                            heroProbe.refY = who->pos.y; loco.reset(hero.state()); cam.init(hero.state()); gfx.postfx().resetHistory();
                            std::printf("%s", soulCity.page(who->soul).c_str());
                        }
                    }
                    for (SoulCity::Statement s; soulCity.take(s);) { police.told(s.act, s.look, s.where); soulTalk.officer(s); }
                    minds.update(mf, dt);
                }
                street.update(ff, dt);

                // ---- what they make of it
                chatFactsIn -= dt;
                if (chatFactsIn <= 0.0f) {
                    chatFactsIn = 1.0f;
                    chatFacts.clear();
                    phoneFacts(chatFacts, &jobs.career, &journal, &story.book());
                    chatFacts["fish"] = games.records.value[GameRecords::FishCaught];
                    for (size_t i = 0; i < events.today().size(); ++i) {
                        const EventPhase ph = events.today()[i].phase(timeOfDay);
                        if (ph != EventPhase::Before && ph != EventPhase::Over) chatFacts["event." + std::to_string((int)events.today()[i].kind)] = 1;
                    }
                }
                chatFolk.clear();
                chatPeople(street, 0, chatFolk);
                ChatFeed cf;
                cf.seconds = nycSeconds; cf.hour = timeOfDay; cf.rain = ff.rain; cf.snow = weather.snowCover();
                cf.degrees = weather.temperature(); cf.wind = length(weather.windAt(cam.position()));
                cf.player = hero.state().pos; cf.velocity = hero.state().velocity; cf.look = cam.forward(); cf.afoot = ff.afoot;
                cf.armed = weaponDrawn && ff.afoot; cf.aiming = aimingNow;
                cf.quiet = story.state().talking() || tales.state().s.talking() || pageOpen; cf.stars = wanted.stars();
                cf.known = saturate((float)jobs.career.reputation / 100.0f);
                cf.people = &chatFolk; cf.facts = &chatFacts;
                if (scareAt >= 0.0f && totalTime >= scareAt) { scareAt = -1.0f; streetHeard(ChatWhat::Shot, cf.player, 1.0f, true); }
                if (carplay.driving()) {
                    const Vec3 at = carplay.car().position();
                    if (length(carplay.car().velocity()) > 3.0f && onPavement(at)) streetHeard(ChatWhat::PavementCar, at, 1.0f, true);
                    if (carplay.car().impacts().size() > 0 && std::fabs(jobSpeedWas) > 4.0f)
                        streetHeard(ChatWhat::Crash, at, saturate(std::fabs(jobSpeedWas) / 15.0f), true);
                }
                for (const TrafficImpact& im : traffic.impacts())
                    if (im.energy > 3000.0f) streetHeard(ChatWhat::Crash, im.point, saturate(im.energy / 60000.0f), false);
                for (const EventBang& b : events.scene().bangs)
                    if (b.id != bangHeard && b.age < 0.1f) { bangHeard = b.id; streetHeard(ChatWhat::Music, b.pos, 0.5f, false); }      // a rocket frightens nobody
                chat.update(cf, dt);
                if (!chatSaved.empty()) { chat.load(chatSaved); chatSaved.clear(); }       // its rests are counted from this clock
                psycheWho.clear();
                psychePeople(street, 0, &chat, psycheWho);
                soulCity.toPsyche(psycheWho);                  // minds:
                PsyFeed yf;
                yf.seconds = nycSeconds; yf.day = events.day(); yf.hour = timeOfDay; yf.rain = ff.rain; yf.snow = cf.snow; yf.degrees = cf.degrees;
                yf.eye = cam.position(); yf.player = cf.player; yf.velocity = cf.velocity; yf.look = cf.look;
                yf.afoot = cf.afoot; yf.armed = cf.armed; yf.aiming = cf.aiming; yf.quiet = cf.quiet; yf.stars = cf.stars; yf.known = cf.known;
                yf.people = &psycheWho; yf.tops = &nycTops;
                psyche.talkative = settings.on(Opt::StreetTalk);
                psyche.update(yf, dt);
                if (!psycheSaved.empty()) { psyche.load(psycheSaved); psycheSaved.clear(); }
                soulCity.fromPsyche(psyche);                   // minds:
                SoulTalkFeed tkf;
                tkf.seconds = nycSeconds; tkf.player = cf.player; tkf.look = cf.look; tkf.afoot = cf.afoot; tkf.quiet = cf.quiet; tkf.talkative = settings.on(Opt::StreetTalk);
                tkf.hour = timeOfDay; tkf.rain = cf.rain; tkf.snow = cf.snow; tkf.degrees = cf.degrees; tkf.cash = fate.cash();
                soulTalk.update(tkf, dt);
                if (const int given = soulTalk.takeCash()) fate.setCash(std::max(0, fate.cash() - given));
                psycheOrders(psyche, &chat, streetOrders);
                // minds: those who stand together, and those who have something to settle with him. What frightens them goes before it.
                {
                    SoulCrowdFeed cwf;
                    cwf.seconds = nycSeconds; cwf.player = cf.player; cwf.rain = cf.rain; cwf.quiet = cf.quiet;
                    for (const PoliceFigure& p : police.figures())
                        if (p.wear == PoliceWear::Medic && p.body.speed > 0.4f) { cwf.movers.push_back(p.body.pos); cwf.movesTo.push_back(p.body.pos + Vec3(std::sin(p.body.yaw), 0, std::cos(p.body.yaw)) * 8.0f); }
                    if (!gatherDone && soulCity.ready() && totalTime > 5.0f) {
                        const int k = gatherWant == "vigil" ? 0 : gatherWant == "protest" ? 1 : gatherWant == "watch" ? 2 : 3;
                        const SoulTale about[] = { SoulTale::Killed, SoulTale::Hurt, SoulTale::Shot, SoulTale::Wed };
                        gatherDone = soulCity.near_().size() > 40 && soulCrowd.call((SoulCause)k, about[k], cf.player + normalizeSafe(Vec3(cf.look.x, 0, cf.look.z), Vec3(0, 0, 1)) * 7.0f) >= 0;
                        if (gatherDone) printf("gather: %zu mean to come\n", soulCrowd.gatherings().back().members.size());
                    }
                    soulCrowd.update(cwf, dt);
                    if (gatherDone && !gatherWant.empty() && std::fmod(totalTime, 5.0f) < dt && !soulCrowd.gatherings().empty()) {
                        const SoulGathering& g = soulCrowd.gatherings()[0];
                        printf("gather: %.0f s, %zu places at %.0f %.0f, most there %d\n", totalTime, g.slots.size(), g.at.x, g.at.z, g.came);
                    }
                    SoulJudgeFeed jf;
                    jf.seconds = nycSeconds; jf.player = cf.player; jf.velocity = cf.velocity; jf.afoot = cf.afoot; jf.armed = cf.armed; jf.quiet = cf.quiet; jf.stars = wanted.stars();
                    soulJudge.update(jf, dt);
                    for (const std::vector<ChatOrder>* l : { &soulJudge.orders(), &soulCrowd.orders() })
                        for (const ChatOrder& o : *l) {
                            bool scared = false;
                            for (const ChatOrder& s : streetOrders) scared |= s.key == o.key && s.what >= ChatDo::Flee && s.what <= ChatDo::HandsUp;
                            if (scared) continue;
                            streetOrders.erase(std::remove_if(streetOrders.begin(), streetOrders.end(), [&](const ChatOrder& s) { return s.key == o.key; }), streetOrders.end());
                            streetOrders.push_back(o);
                        }
                    for (SoulJudge::Tip t; soulJudge.takeTip(t);) police.told(PoliceAct::Nuisance, t.look, t.where);
                    if (const int got = soulJudge.takeCash()) fate.setCash(fate.cash() + got);
                }
                ChatBodyFeed cb;
                cb.seconds = nycSeconds; cb.eye = cam.position(); cb.player = cf.player; cb.afoot = cf.afoot;
                if (!street.stage) chatBody.update(street, streetOrders, cb, dt);      // else Minds carries them out
                psycheHands.update(street, psyche, nycSeconds, dt);
                for (Psyche::Report r; psyche.take(r);)
                    if (r.act == PsyAct::CallLaw && r.player) {
                        Witness w;
                        w.pos = r.by + Vec3(0, 1.55f, 0);
                        crime(r.what == PsyWhat::Fist ? Crime::Assault : r.what == PsyWhat::Crash || r.what == PsyWhat::PavementCar ? Crime::Property : Crime::Discharge, r.pos, &w, 1);
                    }
                for (ChatReport r; chat.takeReport(r);)
                    if (r.player) {
                        Witness w;
                        w.pos = r.caller + Vec3(0, 1.55f, 0);
                        crime(r.what == ChatWhat::Fist ? Crime::Assault : r.what == ChatWhat::Crash || r.what == ChatWhat::PavementCar ? Crime::Property : Crime::Discharge, r.where, &w, 1);
                    }

                // ---- what is on today, the animals, the wind
                EventFeed ef;
                ef.hour = timeOfDay; ef.seconds = nycSeconds; ef.eye = cam.position();
                ef.player = hero.state().pos; ef.aim = cam.forward(); ef.afoot = ff.afoot;
                ef.press = eventPress; ef.held = win.keyDown('F') && !carplay.driving();
                ef.wind = weather.windAt(cam.position()); ef.rain = ff.rain;
                if (dayWant >= 0) { ef.day = (dayWant - kYearStart + 365) % 365; dayWant = -1; }
                events.update(ef, dt);
                // ---- the services on foot
                PoliceFeed lf;
                lf.seconds = nycSeconds; lf.day = events.day(); lf.hour = timeOfDay; lf.rain = ff.rain; lf.snow = weather.snowCover(); lf.wind = ef.wind;
                lf.eye = ef.eye; lf.look = ef.aim; lf.cosView = ff.cosView;
                lf.driving = carplay.driving();
                lf.player = lf.driving ? carplay.car().position() : ef.player;
                lf.playerVel = lf.driving ? carplay.car().velocity() : hero.state().velocity;
                lf.yaw = lf.driving ? std::atan2(rotate(carplay.car().rotation(), Vec3(0, 0, 1)).x, rotate(carplay.car().rotation(), Vec3(0, 0, 1)).z) : hero.state().yaw;
                lf.coat = shops.outfit();
                lf.carSpeed = length(carplay.car().velocity()); lf.carPaint = (int)(plate % 8u); lf.carPlate = plate; lf.stolen = stolenCar && lf.driving;
                lf.armed = weaponDrawn && !police.holding() && ff.afoot;
                lf.down = heroFall.active() || fate.phase() != WastedPhase::Alive;
                lf.press = streetPress; lf.held = win.keyDown('F'); lf.choice = streetChoice;
                lf.away = pageOpen;
                lf.busy = story.state().running() || tales.busy() || jobs.state().running() || interiors.indoors() || carried() || busAboard >= 0 || taxi.seated() || games.playing() != CityGame::None;
                lf.cash = fate.cash();
                policePeople.clear(); policeCars.clear(); policeRoad.clear();
                for (int i = 0; i < crowd.count(); ++i)
                    if (lengthXZ(crowd.actor(i).pos() - lf.player) < 60.0f) policePeople.push_back({ crowd.actor(i).pos(), crowd.actor(i).health <= 0.0f });
                for (const auto& p : street.people()) if (p->away < 60.0f) policePeople.push_back({ p->pos, false, soulCity.ready() ? soulCity.legs.soulOf(p->key) : -1 });        // minds: the third
                for (size_t i = 0; i < service.units().size(); ++i) {
                    const ServiceUnit& u = service.units()[i];
                    if (!u.out() || (u.kind != WagonKind::PoliceCar && u.kind != WagonKind::PoliceVan && u.kind != WagonKind::Ambulance && u.kind != WagonKind::FireEngine)) continue;
                    policeCars.push_back({ u.kind, (int)i, u.state.pos, u.state.yaw, u.ride.speed(), u.doing == ServiceDoing::Scene });
                }
                for (const VehicleSense& s : streetCars)
                    if (lengthSq(s.vel) > 1.0f && lengthXZ(s.pos - lf.player) < 60.0f) policeRoad.push_back({ s.pos, s.vel, s.halfLength });
                if (lf.driving) policeRoad.push_back({ lf.player, lf.playerVel, 2.3f });
                lf.people = policePeople.data(); lf.peopleCount = (int)policePeople.size();
                lf.cars = policeCars.data(); lf.carCount = (int)policeCars.size();
                lf.traffic = policeRoad.data(); lf.trafficCount = (int)policeRoad.size();
                police.update(lf, dt);
                for (PoliceOrder o; police.take(o);) switch (o.kind) {
                    case PoliceOrder::Pay: fate.setCash(std::max(0, fate.cash() - (int)o.amount)); break;
                    case PoliceOrder::Stun: if (!carplay.driving() && !heroFall.active()) heroFall.hit(hero, o.push, heroBody.height * 0.72f); break;
                    case PoliceOrder::Hold: weaponDrawn = false; fists.reset(); games.stop(); break;
                    case PoliceOrder::Free: break;
                    case PoliceOrder::Move:
                        if (carplay.driving() || carplay.entryActive()) { carplay.putOut(); cameraFollowsCar(false); }
                        rest.reset(); cabRide.reset();
                        fists.reset(); heroFall.reset(); hero.setDown(false);
                        hero.setGroundHeight(o.pos.y); hero.teleport(o.pos); hero.setYaw(o.yaw); hero.setVelocity(Vec3());
                        heroProbe.refY = o.pos.y;
                        loco.reset(hero.state()); cam.init(hero.state()); refreshPool(o.pos); interiors.snap(o.pos);
                        gfx.postfx().resetHistory();
                        break;
                    case PoliceOrder::Hours: timeOfDay = std::fmod(timeOfDay + o.amount, 24.0f); break;
                    case PoliceOrder::Disarm: weaponDrawn = false; break;
                }
                for (PoliceRide r; police.takeRide(r);) service.call(r.kind, r.at);
                for (Vec3 up; police.takeHelped(up);) {}                  // the crowd gets its people up itself
                wanted.follow(police.stars(), police.seen(), police.stance() == PoliceStance::Search, police.lastKnown());

                // ---- somebody in trouble, somebody who makes it
                IncidentFeed nf;
                nf.seconds = nycSeconds; nf.day = events.day(); nf.hour = timeOfDay; nf.eye = ef.eye; nf.aim = ef.aim;
                nf.player = lf.player; nf.velocity = lf.playerVel; nf.driving = lf.driving; nf.carYaw = lf.yaw;
                nf.press = streetPress; nf.held = lf.held; nf.choice = police.choices().empty() ? streetChoice : -1;
                nf.away = pageOpen; nf.busy = lf.busy || police.stance() >= PoliceStance::Word;
                nf.danger = quarrel > 0.0f || wanted.stars() > 0;
                for (const PoliceFigure& p : police.figures()) nf.police = nf.police || lengthXZ(p.body.pos - nf.player) < 25.0f;
                nf.stars = wanted.stars(); nf.money = fate.cash(); nf.rain = ff.rain; nf.snow = lf.snow; nf.wind = ef.wind;
                incidents.update(nf, dt);
                if (const int got = incidents.takeCash()) fate.setCash(std::max(0, fate.cash() + got));
                if (incidents.takeStars() > 0) police.act(PoliceAct::Nuisance, nf.player);
                for (IncidentCall c; incidents.takeCall(c);) service.call(c.kind, c.at);
                // trade: ---- money: the market, the bank, what he owns
                {
                    TradeFeed tf;
                    tf.dt = dt; tf.seconds = nycSeconds; tf.day = events.day(); tf.hour = timeOfDay; tf.eye = ef.eye; tf.player = lf.player;
                    tf.cash = fate.cash(); tf.press = tradePress; tf.driving = lf.driving; tf.away = pageOpen;
                    tf.choice = police.choices().empty() && incidents.choices().empty() && !drivers.offer() ? streetChoice : -1;
                    // the bank, the bars and the delis are indoors: that alone is not being busy
                    tf.busy = story.state().running() || tales.busy() || jobs.state().running() || carried() || busAboard >= 0 || taxi.seated() || games.playing() != CityGame::None || police.stance() >= PoliceStance::Word || quarrel > 0.0f || lf.down || jobs.working();
                    tf.degrees = ff.degrees; tf.rain = ff.rain; tf.snow = lf.snow;
                    for (const EventPlan& e : events.today()) if (const EventPhase ph = e.phase(timeOfDay); ph != EventPhase::Before && ph != EventPhase::Over) tf.events |= 1u << (int)e.kind;
                    for (int k = 0; k < (int)ShopKind::Count; ++k) trade->town.shelves.favour[k] = incidents.discount(k);
                    tradePress = false;
                    trade->update(tf);
                    if (nycSeconds > 1.0 && !tradeWant.empty()) { trade->demo(tradeWant); tradeWant.clear(); }
                    if (nycSeconds > 2.0 && tradeTour.on()) {
                        const TradeTour::Act a = tradeTour.step(dt, *trade);
                        if (a.go) {
                            hero.setGroundHeight(a.at.y); hero.teleport(a.at); hero.setYaw(a.yaw); heroProbe.refY = a.at.y;
                            refreshPool(a.at); interiors.snap(a.at); cam.setOrbit(a.yaw, 0.12f); cam.snap(hero.state()); gfx.postfx().resetHistory();
                        }
                        tradeKey = a.key;
                        if (a.work) if (const char* no = trade->startWork(std::atoi(tradeTour.stop().c_str()))) trade->note(true, no);
                        if (a.shot) devBind.screenshot = true;
                    }
                    if (const int got = trade->takeCash()) fate.setCash(std::max(0, fate.cash() + got));
                    for (const TradeNotice& n : trade->takeNotices()) journal.say(ToastKind::Info, L"", std::wstring(n.text.begin(), n.text.end()));
                    for (const TradeNews& n : trade->takeNews()) if (pages) pages->handset.report(n.head, n.body);
                    TradePlace what; int site;
                    if (trade->wants(what, site)) { tradeDesk.open(what, site, *trade); takeMouse(true); }
                    if ((tradePhoneIn -= dt) <= 0.0f) { tradePhoneIn = 1.0f; tradePhone = trade->phone(); if (pages) pages->handset.branch = &tradePhone; }
                }
                if (nycSeconds > 1.0 && !incidentWant.empty()) { incidents.begin(incidentKind(incidentWant.c_str()), nf.player, 4.0f); incidentWant.clear(); }
                if (nycSeconds > 1.0 && !policeWant.empty()) {
                    for (int k = 0; k < police.sceneKinds(); ++k) if (policeWant == police.sceneName(k)) police.begin(k, lf.player, 4.0f);
                    policeWant.clear();
                }
                streetPress = false;
                if (hasFlag(L"-incident") || hasFlag(L"-policescene")) {       // the camera finds them, for a picture
                    Vec3 at; bool have = false;
                    if (hasFlag(L"-incident")) { if (!incidents.scene().people.empty()) { at = incidents.scene().people[0].pos; have = true; } }
                    else for (const PoliceFigure& p : police.figures())
                        if (!have || lengthXZ(p.body.pos - lf.player) < lengthXZ(at - lf.player)) { at = p.body.pos; have = true; }
                    // `-policenear 2.2`: from so near before the face of the first, the second.. of them, one for every view.
                    if (const float close = flagValue(L"-policenear", 0.0f); close > 0.0f && !police.figures().empty()) {
                        const auto& men = police.figures();
                        std::vector<const PoliceFigure*> near_;
                        for (const PoliceFigure& p : men) if (p.mounted) near_.push_back(&p);            // the horse first, if there is one
                        if (near_.empty()) for (const PoliceFigure& p : men) near_.push_back(&p);
                        std::sort(near_.begin(), near_.end(), [&](const PoliceFigure* a, const PoliceFigure* b) { return lengthXZ(a->body.pos - lf.player) < lengthXZ(b->body.pos - lf.player); });
                        const PoliceFigure& p = *near_[camViewAt % near_.size()];
                        const float a = p.body.yaw + .35f;
                        const Vec3 up(0, p.mounted ? 2.1f : 1.15f, 0);
                        cam.setFixedView(p.body.pos + up + Vec3(std::sin(a), .12f, std::cos(a)) * (close * (p.mounted ? 1.8f : 1.0f)), p.body.pos + up, 0.0f);
                    } else if (have) {
                        const Vec3 off = normalizeSafe(Vec3(lf.player.x - at.x, 0, lf.player.z - at.z), Vec3(0, 0, -1));
                        cam.setFixedView(at + off * 5.0f + Vec3(0, 2.1f, 0), at + Vec3(0, 1.0f, 0), 0.0f);
                    }
                }
                townScene = events.scene();
                police.addTo(townScene);
                incidents.addTo(townScene);
                trade->scene.addTo(townScene);                         // trade:
                tradeCars = incidents.things();
                tradeCars.insert(tradeCars.end(), trade->scene.cars().begin(), trade->scene.cars().end());
                incidentThings->show(tradeCars);
                tradeThings->show(trade->scene.things());
                flow.scene(townScene, lampDim);              // flow:

                shutNow = events.closed();
                shutNow.insert(shutNow.end(), police.blocked().begin(), police.blocked().end());
                std::sort(shutNow.begin(), shutNow.end());
                shutNow.erase(std::unique(shutNow.begin(), shutNow.end()), shutNow.end());
                roads.setShut(shutNow);
                if (nycSeconds < 1.0) traffic.clearShut();
                // The day of the first snow has its snow.
                if (const bool white = events.scene().snow > 0.05f; white != snowDay) {
                    snowDay = white;
                    if (!online.active()) {
                        weather.setAutoCycle(!white, 45.0f, 120.0f);
                        if (white) weather.setKind(WeatherKind::Snow, 10.0f);
                    }
                }
                if (const int day = events.day() + kYearStart; day != seasonDay) {
                    seasonDay = day;
                    if (!online.active()) {
                        weather.setTemperatureBias(seasonChill(day) + chill);
                        if ((float)((uint32_t)day * 2654435761u >> 8) / 16777216.0f < seasonSnowWish(day) && !hasFlag(L"-weather")) weather.setKind(WeatherKind::Snow, 20.0f);
                    }
                    green.setDay(day);
                    for (const SeasonTree& k : seasonTrees) {
                        const SeasonCrown c = seasonCrown(day, k.seed);
                        plants.at(k.at).color = c.full < 0.12f ? Vec3(-1, 0, 0) : k.own * c.tint;
                        trees.setSeason(k.at, c.green, c.turned, c.full, c.tint);
                    }
                }
                // ---- the cars at the kerbs
                curbRoad.clear();
                for (const VehicleSense& s : streetCars) curbRoad.push_back({ s.pos, s.vel, s.halfLength });
                curbFeed.day = events.day(); curbFeed.hour = timeOfDay; curbFeed.eye = ef.eye; curbFeed.look = ef.aim;
                curbFeed.player = ef.player; curbFeed.night = lampDim; curbFeed.road = &curbRoad;
                if (carplay.driving())
                    for (const BodyImpact& im : carplay.car().impacts()) if (im.energy > 450.0f) curb.bump(im.point, 0.8f, std::fabs(jobSpeedWas));
                curb.update(curbFeed, dt);
                curbRender.update(gfx, curb, ef.eye, dt);
                police.kerbs(curb, ef.player, dt);
                curbLife.update(curb.events(), dt);
                if (theftIn > 0.0f && (theftIn -= dt) <= 0.0f) police.act(PoliceAct::CarTheft, theftAt);
                for (const CurbEvent& e : curb.events())
                    if (e.kind == CurbEventKind::PullOut || e.kind == CurbEventKind::Arrive) poolAt = Vec3(1e9f, 0, 1e9f);     // the kerb has changed

                // ---- the time of the year
                {
                    SeasonFeed yf;
                    yf.day = events.day() + kYearStart; yf.hour = timeOfDay; yf.eye = ff.eye; yf.fwd = ff.fwd; yf.cosView = ff.cosView;
                    yf.snow = weather.snowCover(); yf.warm = 20.0f + seasonChill(yf.day);
                    seasons.update(yf, dt);
                    carSnow.update(curb, yf.eye, seasons.cap(), yf.day);
                    seasonsRender.update(gfx, seasons, fixedStep > 0.0f || nycSeconds < 1.0, &carSnow.patches());
                    SeasonLifeFeed wf;
                    wf.day = yf.day; wf.hour = timeOfDay; wf.hourSeconds = 1.0f / std::max(clockSpeed, 1e-4f); wf.seconds = nycSeconds;
                    wf.eye = yf.eye; wf.fwd = yf.fwd; wf.cosView = yf.cosView;
                    wf.player = ef.player; wf.aim = ef.aim; wf.yaw = hero.state().yaw; wf.move = seasonWish; wf.afoot = ef.afoot;
                    wf.press = seasonPress; wf.held = ef.held; wf.cash = fate.cash(); wf.rain = ef.rain;
                    seasonPress = false;
                    seasonsLife.update(seasons, wf, dt);
                    const SeasonScene& e = seasonsLife.scene();
                    townScene.lights.insert(townScene.lights.end(), e.lights.begin(), e.lights.end());
                    townScene.solids.insert(townScene.solids.end(), e.solids.begin(), e.solids.end());
                    for (EventNoise n : e.noise) { n.id ^= 0x10000000u; townScene.noise.push_back(n); }
                    if (seasons.solidsVersion() != seasonSolids) { seasonSolids = seasons.solidsVersion(); poolAt = Vec3(1e9f, 0, 1e9f); }
                    if (const SeasonRide& r = seasonsLife.ride(); r.on && !r.holds) { hero.setGroundHeight(r.pos.y); hero.teleport(r.pos); hero.setYaw(r.yaw); }
                }

                sceneFeed.seconds = nycSeconds; sceneFeed.day = events.day(); sceneFeed.hour = timeOfDay; sceneFeed.rain = ff.rain;
                sceneFeed.wind = ef.wind; sceneFeed.eye = ff.eye; sceneFeed.fwd = ff.fwd; sceneFeed.cosView = ff.cosView;
                sceneFeed.player = ef.player; sceneFeed.afoot = ff.afoot;
                sceneFeed.playerVel = Vec3(std::sin(hero.state().yaw), 0, std::cos(hero.state().yaw)) * hero.state().speed;
                sceneFeed.taken.clear();
                for (const EventPlan& e : events.today()) {
                    const EventPhase ph = e.phase(timeOfDay);
                    if (ph == EventPhase::Before || ph == EventPhase::Over) continue;
                    const EventSite& s = events.site(e);
                    sceneFeed.taken.push_back({ s.at, std::max(s.length, s.wide) });
                }
                scenes.update(sceneFeed, dt);
                sceneFeed.alarm = 0.0f;
                {                                          // towers: its storeys, lifts and people
                    TowerFeed tf;
                    tf.dt = dt; tf.hour = timeOfDay; tf.seconds = nycSeconds; tf.day = events.day(); tf.cash = fate.cash();
                    tf.player = hero.state().pos; tf.eye = cam.position(); tf.fwd = cam.forward(); tf.yaw = hero.state().yaw; tf.speed = hero.state().speed;
                    tf.afoot = ef.afoot && !fate.locked(); tf.press = towerPress; tf.held = win.keyDown('F'); tf.wait = fixedStep > 0.0f || nycSeconds < 1.0 || !towerTour.empty();
                    tf.health = heroHealth;
                    if (towersIn.inside()) for (const EventPlan& e : events.today()) tf.news.push_back(cityEventInfo(e.kind).name);
                    towerPress = false;
                    const bool towerPage = towersIn.page().isOpen();
                    towersIn.update(gfx, tf);
                    if (towersIn.page().isOpen() && !towerPage) takeMouse(true);
                    const TowerGive got = towersIn.take();
                    if (got.cash) fate.setCash(std::max(0, fate.cash() + got.cash));
                    if (got.health != 0.0f) heroHealth = clampf(heroHealth + got.health, 1.0f, 100.0f);
                    if (got.hours > 0.0f) { timeOfDay = std::fmod(timeOfDay + got.hours, 24.0f); gfx.postfx().resetHistory(); }
                    for (const std::string& n : got.notes) journal.say(ToastKind::Info, L"", std::wstring(n.begin(), n.end()));
                    if (got.trespass) police.act(PoliceAct::Trespass, tf.player, 1.0f);
                    if (got.theft) police.act(PoliceAct::Robbery, tf.player, 0.6f);
                    if (got.moved) {
                        hero.setGroundHeight(got.to.y); hero.teleport(got.to); hero.setYaw(got.yaw); heroProbe.refY = got.to.y;
                        poolAt = Vec3(1e9f, 0, 1e9f); refreshPool(got.to); interiors.snap(got.to);
                        cam.setOrbit(got.yaw, 0.12f); cam.snap(hero.state()); gfx.postfx().resetHistory();
                    }
                    towersIn.movers(townScene.solids);
                    towersIn.scene(townScene);
                    if (towerBad && nycSeconds > 2.0 && towersIn.inside()) { towersIn.bad(towerStop > 0 ? towerTour[towerStop - 1].bad : flagText(L"-towerbad")); towerBad = false; }
                }
                placeEventSolids();
                animalNear.clear();
                for (const auto& p : street.people())
                    if (p->away < 60.0f) animalNear.push_back({ p->pos, p->walks ? Vec3(std::sin(p->yaw), 0, std::cos(p->yaw)) * p->speed : Vec3(), 0.35f, false });
                for (const VehicleSense& s : streetCars)
                    if (lengthSq(s.pos - ef.eye) < sq(60.0f)) {
                        animalNear.push_back({ s.pos, s.vel, s.halfLength, true });
                        if (lengthSq(s.vel) > 4.0f && lengthSq(s.pos - ef.eye) < sq(40.0f)) blown->wake(s.pos, s.vel, s.halfWidth + 0.4f);
                    }
                AnimalFeed af;
                af.seconds = nycSeconds; af.hour = timeOfDay; af.rain = ff.rain; af.eye = ef.eye;
                af.player = ef.player;
                af.playerVel = Vec3(std::sin(hero.state().yaw), 0, std::cos(hero.state().yaw)) * hero.state().speed;
                af.afoot = ef.afoot; af.press = animalPress;
                af.about = animalNear.data(); af.count = (int)animalNear.size();
                animals.update(af, dt);
                animals.show(*animalThings, af.eye);
                for (const AnimalPose& a : incidents.animals()) animalThings->add(a);
                for (const AnimalPose& a : mindStage.dogs()) animalThings->add(a);
                eventPress = animalPress = false;
                const Vec3 fwd = cam.forward(), right = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
                {                                                                  // under: before they are drawn, or they would slide in their seats
                    NyUnderCost cost;
                    UnderFeed uf;
                    uf.seconds = nycSeconds; uf.dt = dt; uf.hour = timeOfDay; uf.day = events.day(); uf.rain = saturate(weather.rainRate() / 5.0f);
                    uf.eye = cam.position(); uf.fwd = cam.forward(); uf.player = hero.state().pos; uf.speed = hero.state().speed; uf.cash = fate.cash();
                    uf.afoot = !carplay.driving() && !taxi.seated() && busAboard < 0 && !carried();
                    uf.weekend = events.day() % 7 >= 5;
                    uf.marked = bigMap.hasMarker(); if (uf.marked) uf.mark = bigMap.marker();
                    underGame.update(uf, train);
                    if (const int won = underGame.takeMoney()) fate.setCash(std::max(0, fate.cash() + won));
                }
                alsoThere = animals.people();
                underGame.show(alsoThere);                                         // under:
                alsoThere.insert(alsoThere.end(), curbLife.people.begin(), curbLife.people.end());
                spotCrowd.shore(cam.position(), timeOfDay, ff.rain, (float)std::fmod(nycSeconds, 3600.0), alsoThere);
                spotCrowd.venues(cam.position(), timeOfDay, (float)std::fmod(nycSeconds, 3600.0), alsoThere);
                spotCrowd.kings(cam.position(), timeOfDay, (float)std::fmod(nycSeconds, 3600.0), alsoThere);
                alsoThere.insert(alsoThere.end(), talesProps->people().begin(), talesProps->people().end());
                towersIn.people(cam.position(), alsoThere);  // towers:
                // Whoever comes for the player.
                for (int i = 0; i < wanted.copCount(); ++i) {
                    const Cop& c = wanted.cop(i);
                    float& went = copWent[(size_t)i % copWent.size()];
                    EventPerson p;
                    p.pos = c.pos; p.yaw = c.yaw; p.speed = lengthXZ(c.vel); p.seed = 977u + (uint32_t)i;
                    p.member = i & 1 ? "the other guard" : "the guard";
                    went += p.speed * dt;
                    p.travel = went;
                    p.pose = p.speed > 2.4f ? EventPose::Run : p.speed > 0.15f ? EventPose::Walk : EventPose::Folk;
                    if (p.pose == EventPose::Folk) p.act = FolkAct::OnHips;
                    alsoThere.push_back(p);
                }
                for (const DriverFigure& f : drivers.figures()) alsoThere.push_back(driverPerson(f));
                if (EventPerson p; flow.cabby.person(p, cabSpec.cgHeight)) alsoThere.push_back(p);         // flow: somebody drives the cab
                if (streetFalls) streetGame.dress(townScene);
                eventsDraw.update(townScene, nycSeconds, FolkFrustum{ cam.position(), fwd, right, cross(fwd, right), th, as }, &alsoThere);
                seasonsDraw.update(seasonsLife.scene(), nycSeconds, FolkFrustum{ cam.position(), fwd, right, cross(fwd, right), th, as });
                policeDraw.update(police, nycSeconds, FolkFrustum{ cam.position(), fwd, right, cross(fwd, right), th, as });
                scenesDraw.update(scenes, nycSeconds, FolkFrustum{ cam.position(), fwd, right, cross(fwd, right), th, as });
                chatScreen.also.clear();
                psycheSpeech(psyche, chatScreen.also);
                for (const ChatSpeech& t : soulTalk.speech()) if (t.away < t.carry) chatScreen.also.push_back(t);      // minds:
                for (const DriverSpeech& l : drivers.speech())
                    if (l.away < l.carry) {
                        ChatSpeech t;
                        t.key = 0x2D000000u + l.id; t.life = 0xD21Eu; t.text = l.text; t.head = l.head; t.age = l.age; t.lasts = l.lasts; t.carry = l.carry; t.away = l.away;
                        chatScreen.also.push_back(t);
                    }
                for (const SceneWord& w : scenes.words()) {
                    ChatSpeech t;
                    t.key = w.id; t.life = 0x5CE4Eu; t.text = w.text; t.head = w.pos; t.age = w.since; t.lasts = 3.2f;
                    t.away = length(w.pos - ef.player);
                    if (t.away < t.carry) chatScreen.also.push_back(t);
                }
                for (const UnderSpeech& l : underGame.speech()) {                  // under:
                    ChatSpeech t;
                    t.key = l.id; t.life = 0x5B5Bu; t.text = l.text; t.head = l.head; t.age = l.age; t.lasts = l.lasts; t.carry = l.carry; t.away = length(l.head - ef.player);
                    if (t.away < t.carry) chatScreen.also.push_back(t);
                }
                uint32_t spoken = 0;
                auto say = [&](const std::string& text, const Vec3& head, float left) {
                    ChatSpeech t;
                    t.key = 0x70110000u + spoken++; t.life = 0x9011CEu; t.text = text; t.head = head; t.age = 0.6f; t.lasts = 0.6f + std::max(left, 0.4f);
                    t.away = length(head - ef.player);
                    if (t.away < 22.0f) chatScreen.also.push_back(t);
                };
                for (const PoliceSpeech& l : police.lines()) if (!l.yours) say(l.text, l.pos, l.left);
                for (const IncidentLine& l : incidents.lines()) if (!l.yours) say(l.text, l.pos, l.left);
                for (const SeasonSpeech& l : seasonsLife.speech()) say(l.text, l.pos, l.left);
                for (const TowerWord& l : towersIn.words(ef.player)) say(l.text, l.head, l.left);  // towers:
                for (const TradeLine& l : trade->scene.lines()) say(l.text, l.pos, l.left);          // trade:
                if (const CabWords& w = flow.cabby.words(); !w.text.empty()) say(w.text, taxiCab.pos + Vec3(0, 1.35f, 0), w.lasts - w.age);         // flow:
                // Mouths: whoever has the floor, and whoever has one of these lines over the head.
                if (folkReal(&town)) {
                    mouths.clear(); voices.clear();
                    for (const Folk* some : { &folk, &street }) for (const auto& p : some->people()) if (p->seen && p->town >= 0 && p->away < 14.0f)
                        mouths.push_back({ p->pos + Vec3(0, (folkSits(p->act) ? 1.2f : 1.6f) * p->who.scale, 0), p->town, p->walks ? 0.0f : folkSays(p->act, (float)std::fmod(nycSeconds, 36000.0), p->who) });
                    eventsDraw.faces(mouths); scenesDraw.faces(mouths); seasonsDraw.faces(mouths); policeDraw.faces(mouths);
                    for (const std::vector<ChatSpeech>* all : { &chat.speech(), (const std::vector<ChatSpeech>*)&chatScreen.also }) for (const ChatSpeech& t : *all)
                        if (t.age < t.lasts && t.away < 14.0f) voices.push_back({ t.head, t.tone == ChatTone::Loud || t.tone == ChatTone::Cry ? 1.0f : t.tone == ChatTone::Quiet ? .45f : .7f });
                    folkMouths(&town, mouths, voices);
                }
                streetHud.task = police.stance() >= PoliceStance::Word ? "" : incidents.objective();
                streetHud.left = incidents.timeLeft(); streetHud.share = incidents.share(); streetHud.grab = police.grab(); streetHud.fade = police.fade();
                streetHud.choices = police.choices().empty() ? incidents.choices() : police.choices();
                // The other driver wants something: papers, money, an answer. The police and an incident come first.
                if (const DriverOffer* o = drivers.offer(); o && streetHud.choices.empty()) {
                    streetHud.task = o->prompt; streetHud.left = -1.0f; streetHud.choices = o->choices;
                    if (streetChoice >= 0 && streetChoice < (int)o->choices.size()) drivers.choose(streetChoice);
                }
                if (streetHud.task.empty() && streetHud.choices.empty() && !trade->task().empty()) {      // trade: a shift behind a counter
                    streetHud.task = trade->task(); streetHud.left = trade->taskLeft(); streetHud.choices = trade->choices();
                }
                for (DriverEnding e; drivers.take(e);) {
                    if (e.dollars) fate.setCash(std::max(0, fate.cash() - e.dollars));
                    if (e.deed == DriverDeed::CalledPolice) { Witness w; w.pos = e.where + Vec3(0, 1.55f, 0); crime(Crime::Property, e.where, &w, 1); }
                }
                streetHud.radio.clear();
                for (const PoliceRadioLine& l : police.radio()) if (wanted.stars() > 0 || l.near_ > 0.6f) streetHud.radio.push_back({ l.who + ": " + l.text, l.near_ * saturate(l.left) });
                blown->weather(ef.wind, ef.rain);
                if (hero.state().speed > 3.0f) blown->wake(af.player, af.playerVel, 0.5f);
                if (const int won = events.takeReward() + animals.takeReward() + seasonsLife.takeMoney()) fate.setCash(fate.cash() + won);
                char told[160];
                if (underGame.notice(told, 160) || events.notice(told, 160) || animals.notice(told, 160) || police.notice(told, 160) || seasonsLife.notice(told, 160) || incidents.notice(told, 160)) {
                    const std::string s = told;
                    journal.say(ToastKind::Info, L"", std::wstring(s.begin(), s.end()));
                }
                cityEar->noise.clear();
                for (const EventNoise& n : townScene.noise) cityEar->noise.push_back({ n.kind, n.variant, n.pos, n.gain, n.id });
                for (const auto& n : underGame.sounds()) cityEar->noise.push_back({ n.kind, 0, n.pos, n.gain, n.id });      // under:
                for (const EventNoise& n : shoreNoise) cityEar->noise.push_back({ n.kind, n.variant, n.pos, n.gain, n.id });
                for (const EventNoise& n : curbLife.noise) cityEar->noise.push_back({ n.kind, n.variant, n.pos, n.gain, n.id });
                for (const EventNoise& n : scenes.noise()) cityEar->noise.push_back({ n.kind, n.variant, n.pos, n.gain, n.id ^ 0x20000000u });
                for (const EventNoise& n : animals.noise()) cityEar->noise.push_back({ n.kind, n.variant, n.pos, n.gain, n.id ^ 0x40000000u });
                cityEar->also.clear();
                for (const Folk* some : { &folk, &street })
                    for (const auto& p : some->people()) if (p->away < 22.0f) cityEar->also.push_back(p->pos);
            }
            {
                PlayScene scene;
                for (const PlayerBoat& b : boats) b.show(scene);
                games.show(scene);
                playThings->show(scene);
            }
            standIns.update(dt);
            {                                                                      // under:
                underGame.lights(gfx, nycSeconds, cam.position(), train);
                if (train.aboard() && train.under) { if (gfx.post().motionBlur) gfx.post().motionBlur = false, underBlur = true; }    // the car goes with the eye, the blur does not know
                else if (underBlur) gfx.post().motionBlur = true, underBlur = false;
            }
            for (size_t i = 0; i < nycMovers.size(); ++i) {
                nycMovers[i]->update(nycSeconds, timeOfDay, cam.position());
                for (size_t k = 0; k < nycMoverIds[i].size(); ++k) nycRender.place(nycMoverIds[i][k], nycMovers[i]->models[k].at, i < planMovers);      // relief:
            }
            nycFirst = false;
            // The signs come last (below, after the traffic): they take what room is left.
            if (signLightOff) nycRender.addShopLight(gfx, cam.position(), lampDim);
            roads.setSignalView(cam.position(), 260.0f);
        }

        // The traffic's lamps, on the same cue. Only the few nearest cars get a
        // real light - the rest are emissive lenses, which at a hundred metres is
        // all a pair of headlights is anyway.
        if (kTrafficCars > 0) {
            traffic.setNight(lampDim);
            traffic.addLights(gfx, lampDim, cam.position());
        }
        if (newYork) {
            serviceLamps.clear();
            service.lights(cam.position(), lampDim, 6, serviceLamps);
            for (const PunctualLight& l : serviceLamps) gfx.addLight(l);
            // An event's own: the eight nearest.
            std::vector<const EventLight*> show;
            for (const auto* some : { &std::as_const(townScene).lights, &scenes.lights() })
                for (const EventLight& l : *some) if (lengthSq(l.pos - cam.position()) < sq(std::max(120.0f, l.range))) show.push_back(&l);
            const size_t n = std::min<size_t>(show.size(), 8);
            std::partial_sort(show.begin(), show.begin() + (ptrdiff_t)n, show.end(), [&](const EventLight* a, const EventLight* b) {
                return lengthSq(a->pos - cam.position()) < lengthSq(b->pos - cam.position()); });
            for (size_t i = 0; i < n; ++i) {
                const EventLight& l = *show[i];
                PunctualLight p;
                p.position = l.pos; p.color = l.color; p.intensity = l.power; p.range = l.range;
                if (l.outerDeg > 0.0f) { p.direction = l.dir; p.outerDeg = l.outerDeg; p.innerDeg = 0.5f * l.outerDeg; }
                p.castsShadow = false;
                gfx.addLight(p);
            }
            seasonLamps.clear();
            for (const CityLamp& l : seasons.lamps()) if (lampDim > 0.05f && lengthSq(l.pos - cam.position()) < sq(30.0f)) seasonLamps.push_back(l);
            std::sort(seasonLamps.begin(), seasonLamps.end(), [&](const CityLamp& a, const CityLamp& b) { return lengthSq(a.pos - cam.position()) < lengthSq(b.pos - cam.position()); });
            if (seasonLamps.size() > 6) seasonLamps.resize(6);
            for (const CityLamp& l : seasonLamps) {
                PunctualLight p;
                p.position = l.pos; p.direction = Vec3(0, -1, 0); p.color = l.color;
                p.intensity = l.intensity; p.range = l.range; p.outerDeg = l.outerDeg; p.innerDeg = 0.4f * l.outerDeg;
                p.castsShadow = false;
                gfx.addLight(p);
            }
            for (const CityLamp& l : homeLamps) {
                if (lengthSq(l.pos - cam.position()) > sq(16.0f)) continue;
                PunctualLight p;
                p.position = l.pos; p.direction = Vec3(0, -1, 0); p.color = l.color;
                p.intensity = l.intensity; p.range = l.range; p.outerDeg = l.outerDeg; p.innerDeg = 0.4f * l.outerDeg;
                p.castsShadow = false;
                gfx.addLight(p);
            }
        }

        if (newYork && !signLightOff && !interiors.indoors())
            nycRender.addSignLights(gfx, cam.position(), cam.forward(), lampDim, std::min(28, kMaxLights - gfx.lightCount()));

        // ---- render --------------------------------------------------------
        gfx.setSurfaceArray(wear.any() ? &wear : nullptr);
        {   // The player's car goes with the eye: the street is smeared by the speed, it is not.
            const Vehicle& v = carplay.car();
            const float top = v.spec.bodyHeight - v.spec.cgHeight + 0.20f, foot = 0.05f - v.spec.cgHeight;
            const bool near = lengthSq(v.position() - cam.position()) < 60.0f * 60.0f;
            gfx.postfx().ride(near ? (int)carplay.kind() : -1, v.position() + rotate(v.rotation(), Vec3(0, 0.5f * (top + foot), 0)), v.rotation(),
                              Vec3(0.5f * v.spec.bodyWidth + 0.24f, 0.5f * (top - foot), 0.5f * v.spec.bodyLength + 0.18f));
        }
        gfx.setFrameConstants(fc);
        {
            WeatherConstants wc = weather.constants();
            streetWater.upload();
            streetWater.constants(wc.puddle);
            gfx.setStreetWater(streetWater.texture());
            gfx.setWeatherConstants(wc);
        }
        if (strands && resident.valid() && (int)playerBones.size() > rig.head) {
            HeadSeen hs; hs.head = playerBones[rig.head]; hs.chest = playerBones[rig.chest];
            hs.wind = seated || interiors.sealed() ? Vec3() : weather.windAt(HairMotion::centre(hs.head)); hs.gust = saturate(length(hs.wind) * 0.12f);
            hs.wet = heroWet.gpu().v[0]; hs.sun = Vec3(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]);
            hs.eye = cam.position(); hs.pixel = 2.0f * tanHalf / (float)std::max(1, win.height()); hs.dt = dt; hs.clock = totalTime;
            hs.face = &face.pose(); hs.hat = wardrobes[shown].hatField(); hs.cloth = wardrobes[shown].shoulders(); hs.hidden = (inCabin && !cabinGuest) || cabinFilm.hidesDriver();
            combed(shown).update(gfx, hs);
        }
        // The wave set, the shore and how far under the surface the camera is.
        // Every shader reads it: the sea surface displaces vertices with it, the
        // sea bed gets its caustics from it, and the fog turns into water.
        gfx.setWaterConstants(water.constants());

        // The gun body sits at the grip, bore along +Z of the grip rotation.
        Mat4 gunWorld = matFromQuatPos(gripRot, gripPos);
        Mat4 barrelWorld = matFromQuatPos(gripRot, gripPos + rotate(gripRot, Vec3(0, 0.03f, 0.30f)));
        Vec3 gunTint(1, 1, 1);

        // No weapon in the hands means no weapon in the world.
        auto drawGun = [&](bool shadowPass) {
            if (driving || unarmed) return;
            gfx.setMaterial(Materials::polymer());
            gfx.drawStatic(gunBodyMesh, gunWorld, gunTint, shadowPass);
            gfx.setMaterial(Materials::gunmetal());
            gfx.drawStatic(gunBarrelMesh, barrelWorld, gunTint, shadowPass);
        };

        // Cull before uploading a skeleton, using the same bounds in the
        // camera's depth and colour passes. Nearby offscreen bodies may still
        // cast visible shadows. The radius includes falls and outstretched arms.
        const float pedRadius = 2.15f;
        const float padX = pedRadius * std::sqrt(1.0f + sq(tanHalf * aspect));
        const float padY = pedRadius * std::sqrt(1.0f + sq(tanHalf));
        auto drawCrowd = [&](bool shadowPass) {
            const bool shadow = shadowPass && !gfx.inDepthPrepass();
            for (int i = 0; i < crowd.count(); ++i) {
                const Actor& a = crowd.actor(i);
                if (a.bones.empty()) continue;
                const Vec3 delta = a.pos() + Vec3(0, a.phys.height * 0.5f, 0) - cp;
                const float d2 = lengthSq(delta);
                const bool rays = gfx.pass() == RenderPass::Rays;      // in a mirror there is no behind
                if (d2 > sq(rays ? 45.0f : shadow ? 23.0f : 70.0f)) continue;
                if (!shadow && !rays) {
                    const float z = dot(delta, cfw);
                    if (z < -pedRadius ||
                        std::fabs(dot(delta, cr)) > z * tanHalf * aspect + padX ||
                        std::fabs(dot(delta, cu)) > z * tanHalf + padY) continue;
                }
                // Fingers of whoever is near enough to see them: closed at a run
                // and in a fight. Everybody else's hang as they were modelled.
                static HandPalette crowdHands;
                const bool nearHands = crowd.fingers && !shadow && d2 < sq(14.0f);
                if (nearHands) {
                    HandCue cue;
                    cue.speed = a.ctrl.state().speed;
                    cue.falling = a.fall.active();
                    for (int h = 0; h < 2; ++h) { cue.fist[h] = a.fists.clenched(h); cue.push[h] = a.brush.palm(h) > 0.35f; }
                    if (a.rain.gear == RainGear::Umbrella && a.rain.up + a.rain.carried > 0.0f) cue.fist[1] = 1.0f;     // rain: people
                    if (a.rain.shake > 0.4f) cue.fist[a.rain.gear == RainGear::None ? 1 : 0] = 1.0f;
                    HandGoal g[2];
                    handGoals(cue, g);
                    handPalette(g[0].pose, g[1].pose, crowdHands);
                }
                gfx.setRayOwner(100 + (uint64_t)i);
                const FacePose look = FaceMotion::idle(totalTime, (uint32_t)i);
                const bool lived = livingOn && i < (int)crowdLiving.size() && crowdLiving[i].born;
                const SkinLook seen = lived ? crowdLiving[i].seen(length(a.pos() - cam.position())) : SkinLook();
                gfx.setBones(a.bones.data(), (int)a.bones.size(), nullptr, nearHands ? &crowdHands : nullptr, &look, a.rain.body.gpu().v,      // rain: people
                             lived ? &crowdLiving[i].flesh.pose() : nullptr, lived ? &seen : nullptr,
                             lived ? &crowdLiving[i].work.pose() : nullptr);
                // Cycle outfit, model and complexion at different periods so
                // a repeat of the same clothing does not create a twin.
                const int group = i / kBodyVariants;
                const int outfit = a.meshVariant;
                const int complexion = (i * 5 + group * 7) % kBodyVariants;
                const Soldier& person = pedestrians[(i + group) & 1];
                if (standIns.town) {
                    const int who = town.grown((uint32_t)i * 2654435761u + 5u, standIns.moment, (i + group) & 1);
                    town.draw(gfx, who, std::sqrt(d2), shadowPass);
                } else if (person.valid()) {
                    person.drawPedestrian(gfx, std::sqrt(d2), shadowPass, outfit, complexion);
                } else {
                    gfx.setSurface(nullptr);
                    gfx.drawSkinned(bodyMesh[outfit], Vec3(1), shadowPass);
                }
                wetGear.draw(gfx, a, shadowPass);       // rain: people
            }
            if (jobProps) {
                standIns.draw(gfx, jobProps->people(), pedestrians, cp, shadowPass, shadow);
                standIns.draw(gfx, storyProps->people(), pedestrians, cp, shadowPass, shadow);
                folk.draw(gfx, pedestrians, FolkFrustum{ cp, cfw, cr, cu, tanHalf, aspect }, shadowPass, shadow);
                street.draw(gfx, pedestrians, FolkFrustum{ cp, cfw, cr, cu, tanHalf, aspect }, shadowPass, shadow);
                eventsDraw.draw(gfx, pedestrians, shadowPass, shadow);
                seasonsDraw.draw(gfx, pedestrians, shadowPass, shadow);
                scenesDraw.draw(gfx, pedestrians, shadowPass, shadow);
                policeDraw.draw(gfx, pedestrians, shadowPass, shadow);
                wagonRiders.draw(gfx, shadowPass, shadow);
                carFolk.draw(gfx, shadowPass);
            }
            for (int i = 0; i < remotes.count(); ++i) {
                const RemoteBody* r = remotes.at(i);
                if (!r || r->bones.empty()) continue;
                if (!shadowPass && lengthXZ(r->ctrl.state().pos - cs.pos) > 70.0f) continue;
                gfx.setRayOwner(100000 + (uint64_t)i);
                const LivingBody* l = livingOn && i < (int)remoteLiving.size() && remoteLiving[i].born ? &remoteLiving[i] : nullptr;
                const SkinLook seen = l ? l->seen(length(r->ctrl.state().pos - cam.position())) : SkinLook();
                gfx.setBones(r->bones.data(), (int)r->bones.size(), nullptr, nullptr, nullptr, nullptr,
                             l ? &l->flesh.pose() : nullptr, l ? &seen : nullptr, l ? &l->work.pose() : nullptr);
                if (newYork && folkReal(&town)) {           // somebody else at another machine: always the same one, whatever the weather
                    TownsfolkMoment fine;
                    town.draw(gfx, town.grown((uint32_t)i * 2654435761u + 0x9E7u, fine, 0), length(r->ctrl.state().pos - cp), shadowPass);
                    continue;
                }
                const Vec3 tint(0.75f, 0.92f, 1.15f);      // whose side, never how hurt
                const int var = r->meshVariant < kBodyVariants ? r->meshVariant : 1;
                gfx.drawSkinned(bodyMesh[var], tint, shadowPass);
            }
        };

        // Standing or sitting, the player is the same body mesh - only the bone
        // palette under it changes, and behind the wheel that palette comes
        // from the car's seated solver instead of the gait.
        auto drawPlayer = [&](bool shadowPass) {
            if (playerBones.empty() || cabinFilm.hidesDriver()) return;
            if (shoreAns.holds) return;                   // the eye is his own
            if (newYork && taxi.seated() && !cabRide.holds()) return;         // sitting in the back, out of sight
            gfx.setRayOwner(1);
            gfx.setBones(playerBones.data(), (int)playerBones.size(), &hair.pose(), &heroHands.palette(), &face.pose(), heroWet.gpu().v,      // rain: people
                         livingOn ? &heroLivings[woman].flesh.pose() : nullptr, livingOn ? &heroLivings[woman].skin.look() : nullptr,
                         livingOn ? &heroLivings[woman].work.pose() : nullptr);
            if (resident.valid() && wardrobes[shown].valid()) {
                const float far_ = inCabin ? 0.f : length(cam.position() - (cs.pos + Vec3(0, 1.1f, 0)));
                const bool noHead = inCabin && !cabinGuest && gfx.pass() != RenderPass::Rays && (!shadowPass || gfx.inDepthPrepass());
                const Wardrobe& w = wardrobes[shown];
                const GpuMesh* hairUnderHat[3] = { w.hair(0), w.hair(1), w.hair(2) };
                w.draw(gfx, far_, shadowPass, noHead);
                if (!noHead) resident.drawHead(gfx, far_, shadowPass, heroHair[shown].heads(hairUnderHat));
                heroHair[shown].draw(gfx);
            } else if (resident.valid())
                resident.drawBody(gfx, inCabin ? 0.f : length(cam.position() - (cs.pos + Vec3(0, 1.1f, 0))),
                                  shadowPass, inCabin && !cabinGuest && gfx.pass() != RenderPass::Rays && (!shadowPass || gfx.inDepthPrepass()));
            else
                gfx.drawSkinned(bodyMesh[0], Vec3(1, 1, 1), shadowPass);

            // Imported character: retargeted onto this frame's hero pose when
            // the joints could be named, otherwise the bind pose it arrived in.
            if (personMesh.indexCount && personJoints > 0) {
                if (personRetargeted) {
                    foreignSkinningMatrices(heroRig, pose, personSkel, personMap, personBones);
                    gfx.setBones(personBones.data(), (int)personBones.size());
                } else {
                    Mat4 rest[kMaxBones];
                    gfx.setBones(rest, personJoints);
                }
                gfx.setMaterial(personMat);
                gfx.drawSkinned(personMesh, Vec3(1, 1, 1), shadowPass);
            }
        };

        // Everything that writes depth, drawn once per depth-only pass. The
        // ground is in the prepass but not in the shadow pass: a flat plane
        // casts nothing, but screen space occlusion needs a floor to land on.
        // Wreckage. Every piece is a box, whatever it used to be - a fence, a
        // kerbstone, a windscreen. The bodywork is the exception: CarPlay draws
        // a lost door with the door's own mesh, and marks the piece with a
        // meshId so nobody draws a box over the top of it.
        auto drawDebris = [&](bool shadowPass) {
            for (int i = 0; i < debris.count(); ++i) {
                const DebrisPiece& d = debris.piece(i);
                if (!d.active || d.meshId >= 0 || d.pinned) continue;
                if (!shadowPass) {
                    Material m;
                    if (d.kind == DebrisKind::Shard) {
                        m.roughness = 0.13f;
                        m.reflectance = 0.62f;
                    } else {
                        m.roughness = 0.84f;
                        m.detail = Detail::Concrete;
                        m.detailStrength = 0.7f;
                    }
                    gfx.setMaterial(m);
                }
                gfx.drawStatic(boxMesh, matScale(d.half * 2.0f) * d.matrix(),
                               d.tint * d.fade(), shadowPass);
            }
        };

        auto drawCab = [&](bool depth) {
            if (lengthXZ(taxiCab.pos-cam.position())>(newYork ? 170.f : 55.f)) return;
            const Vec3 tint(.99f,.53f,.012f);
            const Vec3 p=newYork ? taxiCab.pos : taxiCab.pos+Vec3(0,ground.heightAt(taxiCab.pos.x,taxiCab.pos.z),0);
            traffic.drawCar(gfx,depth,cam.position(),CarKind::Hatchback,p+Vec3(0,cabSpec.cgHeight,0),
                            cabYaw,0,cabSpin,tint,0,0,0,0,0,cabRide.door());
            // The availability light rides on the crown of the roof.
            if (!depth) {
                Material lamp=Materials::polymer();
                lamp.emissive=taxi.hired()?0.f:1.65f;
                gfx.setSurface(nullptr);
                gfx.setMaterial(lamp);
            }
            const Mat4 roof=matScale(Vec3(.68f,.175f,.235f)) *
                matFromQuatPos(Quat::rotY(cabYaw),p+Vec3(0,cabSpec.bodyHeight+.074f,0));
            gfx.drawStatic(boxMesh,roof,taxi.hired()?Vec3(.09f):Vec3(1,.78f,.32f),depth);
        };
        auto drawDepthOnly = [&](bool withGround) {
            if (withGround) {
                terrain.draw(gfx);
                if (!terrain.ready()) {
                    gfx.drawGround(groundMesh);
                    if (lawnMesh.indexCount)
                        gfx.drawStatic(lawnMesh, Mat4::identity(), Vec3(1, 1, 1), true);
                    if (pathMesh.indexCount)
                        gfx.drawStatic(pathMesh, Mat4::identity(), Vec3(1, 1, 1), true);
                }
            }
            grass.draw(gfx);
            green.draw(gfx, withGround);
            for (const ImportedPart& ip : imported)
                gfx.drawStatic(ip.mesh, Mat4::identity(), ip.tint, true);
            // The roads travel with the ground for the same reason: a flat surface
            // casts nothing into a cascade, but occlusion needs a floor to land on.
            if (withGround) { if (streetFloor.ready()) streetFloor.draw(gfx); else roads.draw(gfx, true); }
            roads.drawSignals(gfx, true);
            if (streetFalls && streetDrawn) streetGame.draw(gfx, true, cam.position());
            drawPlayer(true);
            drawCrowd(true);
            for (size_t i = 0; i < props.size(); ++i) {
                const Prop& p = props[i];
                if (p.gone || p.batched || streetProps.owns((int)i)) continue;
                gfx.drawStatic(boxMesh, p.world, Vec3(1, 1, 1), true);
            }
            streetProps.draw(gfx);
            cityRender.draw(gfx, true);
            houses.draw(gfx);
            if (newYork) { NyUnderCost cost; underRender.draw(gfx, true, cam.position()); }          // under:
            if (newYork) { nycRender.draw(gfx, true, cam.position(), 0.0f); seasonsRender.draw(gfx, true, cam.position(), 0.0f); }
            if (newYork) towersIn.draw(gfx, true, cam.position());  // towers:
            if (newYork) nyScreens.draw(gfx, true, lampDim);
            screens.draw(gfx, true, lampDim,totalTime);
            if (trees.ready()) trees.draw(gfx, plants, cam.position()); else plants.draw(gfx, true, cam.position());
            drawDebris(true);
            carplay.draw(gfx, true);
            drawCab(true);
            drawBikes(true);
            if (kTrafficCars > 0) traffic.draw(gfx, true, cam.position());
            if (newYork) curbRender.draw(gfx, curb, true);
            if (jobProps) { jobProps->drawCars(gfx, traffic, cam.position(), true); storyProps->drawCars(gfx, traffic, cam.position(), true); talesProps->drawCars(gfx, traffic, cam.position(), true); }
            for (int i = 0; i < remotes.count(); ++i) {
                const RemoteBody* r = remotes.at(i);
                if (!r || !r->driving) continue;
                const ChassisSpec spec = carChassis(r->carKind);
                traffic.drawCar(gfx, true, cam.position(), r->carKind,
                                r->ctrl.state().pos, r->ctrl.state().yaw,
                                r->steer * spec.steerMax, r->wheelSpin, r->paint);
            }
            drawGun(true);
        };

        if (greenCost) green.show(greenParts[(benchSeen / 12) % 4]);
        const bool inGreen = green.ready() && green.within(cam.position());
        if (grass.ready() || inGreen) {
            GrassPusher push[GrassField::kMaxPushers];
            int n = 0;
            auto tread = [&](const Vec3& p, float radius) {
                if (n < GrassField::kMaxPushers && lengthSq(p - cam.position()) < sq(16.0f)) push[n++] = GrassPusher{ p, radius };
            };
            tread(hero.state().pos, 0.24f);
            const Vehicle& car = carplay.car();
            for (int i = 0; i < 4; ++i)
                tread(Vec3(0, -car.position().y, 0) + car.position() + rotate(car.rotation(), Vec3((i & 1 ? 0.42f : -0.42f) * car.spec.bodyWidth, 0.0f,
                                                                         (i & 2 ? 0.30f : -0.30f) * car.spec.bodyLength)), 0.22f);
            for (int i = 0; i < crowd.count(); ++i) tread(crowd.actor(i).pos(), 0.22f);
            grass.setPushers(push, n);
            grass.update(gfx, dt, weather.windField(), cam.position(), cam.forward(), cam.fov(),
                         (float)win.width() / (float)std::max(1, win.height()));
            green.setPushers(push, n);
        }
        green.update(gfx, dt, weather.windField(), cam.position(), cam.forward(), cam.fov(), (float)win.width() / (float)std::max(1, win.height()));
        streetProps.beginFrame(cam.position(), lampDim, totalTime);
        houses.beginFrame(cam.position());
        houses.setNight(lampDim);
        for (size_t i = 0; i < props.size(); ++i)
            if (streetProps.owns((int)i)) streetProps.place((int)i, propWorld(props[i]), props[i].gone);

        for (int c = gfx.firstCascade(); c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawDepthOnly(false);
        }

        // One depth pass per shadowed lamp, into its tile of the atlas.
        const int spotShadows = gfx.prepareSpotShadows(cam.position());
        for (int s = 0; s < spotShadows; ++s) {
            gfx.beginSpotShadowPass(s);
            drawDepthOnly(false);
        }

        // And six per shadowed point light, one per cube face. This is the most
        // expensive thing in the frame by draw count, which is why the renderer
        // hands out only a few slots and gives them to the nearest lamps.
        const int pointShadows = gfx.preparePointShadows(cam.position());
        for (int s = 0; s < pointShadows; ++s) {
            for (int f = 0; f < 6; ++f) {
                gfx.beginPointShadowPass(s, f);
                drawDepthOnly(false);
            }
        }

        // Everything solid, with its materials: once for the picture, and once
        // before it for the rays when there are any (Renderer::beginRays).
        auto drawSolids = [&]() {
        terrain.draw(gfx);
        grass.draw(gfx);
        green.draw(gfx, true);
        // Materials are per draw for everything except the character, whose
        // skin, cloth, hair and leather travel in the vertices.
        gfx.setMaterial(Materials::dirt());
        gfx.setSurface(groundSurface.valid() ? &groundSurface : nullptr);
        if (!terrain.ready()) gfx.drawGround(groundMesh);
        if (lawnMesh.indexCount && !terrain.ready()) {
            gfx.setSurface(grassSurface.valid() ? &grassSurface
                           : (groundSurface.valid() ? &groundSurface : nullptr));
            gfx.drawStatic(lawnMesh, Mat4::identity(), Vec3(0.60f, 0.80f, 0.55f), false);
        }
        if (!turf.empty() && !grass.ready()) {
            Material blade;
            blade.roughness = 0.72f;
            gfx.setMaterial(blade);
            gfx.setSurface(nullptr);
            for (const Turf& t : turf)
                if (lengthSq(t.centre - Vec3(cam.position().x, 0.0f, cam.position().z)) < sq(34.0f))
                    gfx.drawStatic(t.mesh, Mat4::identity(), Vec3(1, 1, 1), false);
        }
        if (pathMesh.indexCount && !terrain.ready()) {
            gfx.setMaterial(Materials::stone());
            gfx.setSurface(pavingSurface.valid() ? &pavingSurface
                           : (asphaltSurface.valid() ? &asphaltSurface : nullptr));
            gfx.drawStatic(pathMesh, Mat4::identity(), Vec3(1, 1, 1), false);
        }
        gfx.setSurface(nullptr);
        // The town: asphalt, paint and the light heads. Straight after the ground
        // because that is what it is - a surface laid on top of it.
        if (streetFloor.ready()) streetFloor.draw(gfx); else roads.draw(gfx, false);
        roads.drawSignals(gfx, false);
        if (streetFalls && streetDrawn) streetGame.draw(gfx, false, cam.position());
        gfx.setMaterial(Materials::concrete());
        for (size_t pi = 0; pi < props.size(); ++pi) {
            const Prop& p = props[pi];
            if (p.gone || p.batched || streetProps.owns((int)pi)) continue;
            const Mat4 world = propWorld(p);
            const SurfaceTexture* scan = nullptr;
            if (p.surface == Surface::Wood) {
                gfx.setMaterial(Materials::wood());
                const bool door = p.half.y >= 1.f && std::min(p.half.x, p.half.z) < .20f;
                if (door && doorSurface.valid()) scan = &doorSurface;
                else if (woodSurface.valid()) scan = &woodSurface;
            } else if (p.surface == Surface::Glass) {
                Material glass;
                glass.roughness = 0.08f;
                glass.reflectance = 0.78f;
                gfx.setMaterial(glass);
                if (windowSurface.valid() && p.breakable < 0 && p.half.y >= .3f)
                    scan = &windowSurface;
            } else if (p.surface == Surface::Metal || p.surface == Surface::ThinMetal) {
                gfx.setMaterial(Materials::gunmetal());
                scan = metalSurface.valid() ? &metalSurface : nullptr;
            } else if (p.surface == Surface::Stone) {
                gfx.setMaterial(Materials::stone());
                // The mesh already has window boxes. A photographed facade
                // paints a second set, then the mips average both to mud.
                // Dark walls keep brick at a coarse scale; light walls keep
                // plaster. Everything else (arch, fountain, stoop, cornice)
                // is carved stone.
                const bool wall = p.half.y >= 3.4f &&
                                  std::min(p.half.x, p.half.z) >= 2.8f;
                const float luma = 0.2126f * p.tint.x + 0.7152f * p.tint.y +
                                   0.0722f * p.tint.z;
                if (wall) {
                    if (luma > 0.52f && plasterSurface.valid())
                        scan = &plasterSurface;
                    else if (brickSurface.valid())
                        scan = &brickSurface;
                } else if (stoneSurface.valid()) {
                    scan = &stoneSurface;
                } else if (luma > 0.52f && plasterSurface.valid()) {
                    scan = &plasterSurface;
                } else if (brickSurface.valid()) {
                    scan = &brickSurface;
                }
            } else {
                gfx.setMaterial(Materials::concrete());
                scan = concreteSurface.valid() ? &concreteSurface : nullptr;
            }
            // No two neighbours were built by the same man in the same year.
            // The tile brings its own hue; the tint here is only how light.
            Vec3 wallTint(0, 0, 0);
            if (scan == &brickSurface && timesSquare && p.half.y >= 3.4f) {
                const uint32_t h = (uint32_t)(int)std::lround(p.center.x * 0.5f) * 73856093u ^
                                   (uint32_t)(int)std::lround(p.center.z * 0.5f) * 19349663u;
                const float pick = float((h * 2654435761u) >> 20) / 4096.0f;
                const float shade = 0.88f + 0.24f * float((h * 40503u >> 4) & 255u) / 255.0f;
                auto wear = [&](const SurfaceTexture& t, const Vec3& c) {
                    if (t.valid()) { scan = &t; wallTint = c * shade; }
                };
                if      (pick < 0.17f) wear(brownstoneSurface, Vec3(0.150f, 0.176f, 0.200f));
                else if (pick < 0.33f) wear(terracottaSurface, Vec3(0.480f, 0.465f, 0.440f));
                else if (pick < 0.52f) wear(castSurface,       Vec3(0.400f, 0.395f, 0.385f));
                else if (pick < 0.62f) wear(paintedSurface,    Vec3(0.560f, 0.550f, 0.530f));
            }
            gfx.setSurface(scan);
            // The wall already carries a warm tint. Keep most of the
            // hue variation in the mortar and fired clay, not a red gain.
            Vec3 drawTint = p.tint;
            if (scan == &brickSurface)
                drawTint = lerp(p.tint, Vec3(.30f,.305f,.31f), .66f);
            else if (scan == &plasterSurface)
                drawTint = p.tint * .92f;
            else if (scan == &woodSurface)
                drawTint = lerp(p.tint, Vec3(.28f,.24f,.20f), .45f);
            else if (scan == &metalSurface && p.tint.x + p.tint.y + p.tint.z < .55f)
                drawTint = Vec3(.25f,.28f,.31f);
            if (wallTint.x > 0.0f) drawTint = wallTint;
            gfx.drawStatic(boxMesh, world, drawTint, false);
        }
        gfx.setSurface(nullptr);
        streetProps.draw(gfx);
        cityRender.draw(gfx, false, lampDim);
        houses.draw(gfx);
        if (newYork) { NyUnderCost cost; underRender.draw(gfx, false, cam.position()); }         // under:
        if (newYork) { nycRender.draw(gfx, false, cam.position(), lampDim); seasonsRender.draw(gfx, false, cam.position(), lampDim); }
        if (newYork) towersIn.draw(gfx, false, cam.position());  // towers:
        if (newYork) nyScreens.draw(gfx, false, lampDim);
        screens.draw(gfx, false, lampDim,totalTime);
        if (trees.ready()) trees.draw(gfx, plants, cam.position()); else plants.draw(gfx, false, cam.position());
        drawCab(false);
        drawDebris(false);

        // Anything brought in with `-model`, with the material the file asked for.
        for (const ImportedPart& ip : imported) {
            gfx.setMaterial(ip.mat);
            gfx.drawStatic(ip.mesh, Mat4::identity(), ip.tint, false);
        }

        // The fittings themselves. Drawn emissive so the lamp is visibly the
        // source rather than light appearing out of empty air, and so the bloom
        // has something to bleed from.
        if (!newYork) for (const Lamp& L : lamps) {
            Material m;
            m.roughness = 0.35f;
            m.emissive  = L.fixture * lampDim;
            gfx.setMaterial(m);
            gfx.drawStatic(lampMesh, matTranslate(L.pos), L.color, false);
        }
        // The car sets its own materials: paint, glass and rubber are three
        // different surfaces on one object.
        carplay.draw(gfx, false, timeOfDay);
        drawBikes(false);
        // The traffic, after the player's car: same meshes, same materials, one
        // body and four wheels each.
        if (kTrafficCars > 0) traffic.draw(gfx, false, cam.position());
        if (newYork) curbRender.draw(gfx, curb, false);
        if (jobProps) { jobProps->drawCars(gfx, traffic, cam.position(), false); storyProps->drawCars(gfx, traffic, cam.position(), false); talesProps->drawCars(gfx, traffic, cam.position(), false); }
        for (int i = 0; i < remotes.count(); ++i) {
            const RemoteBody* r = remotes.at(i);
            if (!r || !r->driving) continue;
            const ChassisSpec spec = carChassis(r->carKind);
            traffic.drawCar(gfx, false, cam.position(), r->carKind,
                            r->ctrl.state().pos, r->ctrl.state().yaw,
                            r->steer * spec.steerMax, r->wheelSpin, r->paint);
        }
        drawGun(false);
        gfx.setMaterial(Material());
        drawPlayer(false);
        drawCrowd(false);
        gfx.setRayOwner(0);
        };

        if (!mapOnly && gfx.beginRays(cam.position())) {
            drawSolids();
            gfx.endRays();
        }

        gfx.beginDepthPrepass();
        drawDepthOnly(true);
        gfx.endDepthPrepass();

        gfx.beginScenePass();
        gfx.drawSky();
        drawSolids();
        carplay.drawEffects(gfx);        // rubber and smoke, after everything solid: they leave no depth behind; owns its own line flush

        // The sea, after everything opaque: it is transparent, and it needs the
        // depth of what is behind it to know how much water the light came
        // through. Its own spray and foam go on top of it.
        gfx.flushGlass(cam.position());
        // rain: cars - what the rain has left on them, over the paint and the glass
        if (weather.wetness() > 0.02f) {
            carplay.queueRain(carRain, cam.position(), gfx);
            if (kTrafficCars > 0) traffic.queueRain(carRain, cam.position(), gfx);
            carRain.draw(gfx, weather.wetness(), saturate(weather.rainRate() / 25.0f));
        }
        water.renderSurface(gfx, cam.position());
        water.render(gfx);
        gfx.drawLampHaze();

        // Rain / snow / hail / dust / splashes, simulated around the camera.
        weather.render(gfx, cam.position());
        if (newYork) {
            eventPuffs.clear();
            eventsDraw.particles(townScene, eventPuffs);
            seasonsDraw.particles(seasonsLife.scene(), eventPuffs);
            for (const auto& p : blown->steam()) {
                ParticleVertex v;
                v.pos = p.pos; v.vel = p.vel * 0.03f; v.size = p.size; v.alpha = p.alpha; v.kind = 3.0f; v.rnd = p.rnd;
                eventPuffs.push_back(v);
            }
            scenePuffs.clear();
            scenesDraw.particles(scenes, scenePuffs);
            eventPuffs.insert(eventPuffs.end(), scenePuffs.begin(), scenePuffs.end());
            if (!eventPuffs.empty()) gfx.drawParticles(eventPuffs);
        }
        splashFx.render(gfx, cam.position());       // rain: sky
        wetGear.drawDrops(gfx);     // rain: people

        // Tracers and impact marks are lines, so they share the debug renderer.
        gfx.lineClear();
        WeaponDebug::drawShots(gfx, wsys);
        WeaponDebug::drawEvents(gfx, wsys);
        if (showSkeleton) {
            drawSkeletonOverlay(gfx, heroRig, pose);
            drawAttachOverlay(gfx, heroAttach);
            drawLocatorOverlay(gfx, heroLocators);
            {
                const WeaponPose gunPose = gun.poseFromHand(gripPos, gripRot);
                drawWorldLocators(gfx, wildlife, crowd,
                                  (!unarmed && gun.valid()) ? &gun : nullptr,
                                  (!unarmed && gun.valid()) ? &gunPose : nullptr,
                                  &barriers);
            }
        }
        for (int i = 0; i < wanted.copCount() && !newYork; ++i) {
            const Cop& c = wanted.cop(i);
            const Vec3 col = c.seeing ? Vec3(1.00f, 0.22f, 0.16f)
                                      : Vec3(0.22f, 0.42f, 0.95f);
            const Vec3 feet = c.pos + Vec3(0, 0.04f, 0);
            const Vec3 head = c.pos + Vec3(0, 1.72f, 0);
            const Vec3 fwd(std::sin(c.yaw), 0.0f, std::cos(c.yaw));
            gfx.line(feet, head, col);
            gfx.line(head, head + fwd * 0.38f, col);
            gfx.lineCross(head, 0.14f, col);
        }
        if (showIK) {
            drawLocomotionDebug(gfx, loco, cs);
            WeaponDebug::drawSpread(gfx, gun, sh, 25.0f);
            weather.debugDraw(gfx);
            if (fires.burningCount() > 0) {
                for (int z = 0; z < fires.nz(); ++z) {
                    for (int x = 0; x < fires.nx(); ++x) {
                        const FireCell& fc = fires.cell(x, z);
                        if (!fc.lit && fc.flame < 0.08f) continue;
                        const float u = std::max(fc.flame, fc.heat);
                        gfx.lineCross(fires.cellCenter(x, z) + Vec3(0.0f, 0.45f, 0.0f),
                                      0.28f + 0.22f * u,
                                      Vec3(1.0f, 0.35f + 0.45f * u, 0.08f));
                    }
                }
            }
            water.debugDraw(gfx);
            carplay.debugDraw(gfx);
            if (beats.live()) {
                const StreetScene& sc = beats.scene();
                const Vec3 col = sc.resolved ? Vec3(0.35f, 0.90f, 0.40f)
                               : sc.witnessed ? Vec3(0.95f, 0.72f, 0.20f)
                                              : Vec3(0.90f, 0.30f, 0.18f);
                gfx.lineCross(sc.a + Vec3(0, 0.20f, 0), 0.55f, col);
                gfx.lineCross(sc.b + Vec3(0, 0.20f, 0), 0.55f, col);
                gfx.line(sc.a + Vec3(0, 0.20f, 0), sc.b + Vec3(0, 0.20f, 0), col);
            }
            // The graph the traffic is driving on, and every car on it: lane
            // centres with the way of travel, the junction curve a car is
            // committed to, and the footprint the collisions actually use.
            roads.debugDraw(gfx);
            if (kTrafficCars > 0) traffic.debugDraw(gfx);
            // ... and the other graph, the one on foot: pavements, corners and
            // the crossings, coloured by what the drivers are being told about
            // them - green empty, amber somebody waiting, red somebody in it.
            walk.debugDraw(gfx);
            plants.debugDraw(gfx);
            if (vaultOffer.ok || vaultOwned) {
                const VaultOffer& vo = vaultOwned ? heroVault.offer() : vaultOffer;
                gfx.line(vo.approach + Vec3(0, 0.05f, 0), vo.lip, Vec3(0.25f, 0.95f, 0.40f), 1.0f);
                gfx.line(vo.lip, vo.land + Vec3(0, 0.05f, 0), Vec3(0.95f, 0.82f, 0.20f), 1.0f);
            }
            {
                NavPath vis = navFollow.path();
                if (vis.empty()) {
                    nav.resetWalkable(true);
                    for (const Obstacle& o : obstacles)
                        nav.stampSolid(o.center - Vec3(0, Land::streetAt(o.center.x, o.center.z), 0), o.half, 0.40f);
                    nav.findPath(cs.pos, carplay.car().position(), vis);
                }
                const Vec3 lift(0.0f, 0.14f, 0.0f);
                const Vec3 col(0.25f, 0.85f, 1.0f);
                for (int i = 1; i < vis.count(); ++i)
                    gfx.line(vis.pts[(size_t)i - 1] + lift, vis.pts[(size_t)i] + lift, col);
                if (!vis.empty())
                    gfx.lineCross(vis.pts.back() + lift, 0.38f, col);
            }
        }
        gfx.lineFlush(false);

        // Events are the module's outbox: read them once, then drop them or the
        // queue grows without bound.
        wsys.clearEvents();

        // ---- dev panel ------------------------------------------------------
        // Laid out here and drawn inside present(), by the overlay hook: the
        // panel has to land on the tone mapped image, not in the scene.
        {
            DevUIInput uin;
            uin.mouseX       = win.mouseX();
            uin.mouseY       = win.mouseY();
            uin.mouseDown    = win.rawDown(VK_LBUTTON);
            uin.mouseClicked = win.rawPressed(VK_LBUTTON);
            uin.dt           = dt;
            if (devpanel.visible()) {
                uin.wheel       = win.wheel();
                uin.navUp       = win.rawPressed(VK_UP);
                uin.navDown     = win.rawPressed(VK_DOWN);
                uin.navLeft     = win.rawPressed(VK_LEFT);
                uin.navRight    = win.rawPressed(VK_RIGHT);
                uin.navActivate = win.rawPressed(VK_RETURN) || win.rawPressed(VK_SPACE);
                uin.navFast     = win.rawDown(VK_SHIFT);
            }
            devui.begin(win.width(), win.height(), uin);
            const bool riding = carplay.driving() || carplay.entryActive();
            const Vec3 mapPos = riding ? carplay.car().position() : cs.pos;
            const float mapYaw = carplay.driving() ? carplay.cameraState().yaw : cs.yaw;
            bigMap.updateRoute(mapPos, mapYaw, carplay.driving());
            if (bigMap.isOpen()) {
                win.setMuted(false);
                MapInput mi;
                mi.screenW = (float)win.width(); mi.screenH = (float)win.height();
                mi.mouseX = win.mouseX(); mi.mouseY = win.mouseY();
                mi.mouseDown = win.keyDown(VK_LBUTTON); mi.mouseClicked = win.keyPressed(VK_LBUTTON);
                mi.wheel = win.wheel();
                mi.turnDown = win.rawDown(VK_RBUTTON);
                mi.north = win.rawPressed('R');
                mi.panX = (float)((win.keyDown('D') || win.keyDown(VK_RIGHT)) - (win.keyDown('A') || win.keyDown(VK_LEFT)));
                mi.panY = (float)((win.keyDown('W') || win.keyDown(VK_UP)) - (win.keyDown('S') || win.keyDown(VK_DOWN)));
                mi.zoomKeys = (float)(win.keyDown('E') - win.keyDown('Q'));
                mi.centre = win.keyPressed(VK_SPACE);
                mi.clearMarker = win.keyPressed('X');
                mi.dt = dt;
                bigMap.update(mi, mapPos);
                if (newYork) {
                    std::vector<EventMark> on;
                    events.marks(on);
                    std::vector<MapPlace> today;
                    for (const EventMark& m : on) today.push_back({ m.name, m.pos, '!' });
                    std::vector<IncidentMark> about;
                    incidents.marks(about);
                    for (const IncidentMark& m : about) today.push_back({ m.name, m.pos, '!' });
                    for (const TradeSpot& s : trade->town.sites.all()) if (s.placed) today.push_back({ (trade->town.owns(s.id()) ? s.name() : s.name() + ", to be had").c_str(), s.at, '$' });      // trade:
                    std::vector<SeasonMark> year;
                    seasonsLife.marks(year);
                    for (const SeasonMark& m : year) today.push_back({ m.name, m.pos, '!' });
                    bigMap.setToday(std::move(today));
                }
                bigMap.draw(devui, mi.screenW, mi.screenH, mapPos, mapYaw, carplay.car().position(), carplay.driving());
                win.setMuted(true);
            } else if (selecting) {
                dresser.draw(devui, (float)win.width(), (float)win.height(),
                             previewWoman, outfits[previewWoman], resident.valid());
            } else if (!cleanView) {
                float doorDist = 99.0f;
                const bool atDoor = carplay.nearDoor(hero.state().pos, &doorDist);
                HudFeed hf;
                hf.screenW = win.width();
                hf.screenH = win.height();
                hf.fovY    = cam.fov();
                hf.dt      = dt;
                hf.armed     = !unarmed && gun.valid();
                hf.aiming    = aiming;
                hf.reloading = gun.valid() && gun.isReloading();
                hf.empty     = gun.valid() && gun.roundsReady() <= 0;
                hf.spreadRad = gun.valid() ? gun.spreadAngle() : 0.0f;
                hf.ads       = gun.valid() ? gun.adsFrac() : 0.0f;
                hf.ammo      = gun.valid() ? gun.roundsReady() : 0;
                hf.reserve   = gun.valid() ? gun.reserve() : 0;
                hf.weaponName = gun.valid() ? gun.spec().name.c_str() : "";
                hf.modeName   = gun.valid() ? fireModeName(gun.fireMode()) : "";
                hf.health    = heroHealth;
                hf.moneyOn = true; hf.money = fate.cash();
                hf.driving   = carplay.driving();
                hf.boarding  = carplay.entryActive();
                hf.nearDoor  = atDoor;
                hf.doorDist  = doorDist;
                hf.speedKmh  = carplay.car().speedKmh();
                hf.gear      = carplay.car().out().gear;
                hf.rpm       = carplay.car().out().engineRpm;
                hf.rpmMax    = carplay.car().pt().engine().spec().redlineRpm;
                hf.wreck     = carplay.severity();
                hf.absLit    = carplay.car().absWorking();
                hf.tcsLit    = carplay.car().tcsWorking();
                hf.escLit    = carplay.car().escWorking();
                hf.shotHits   = hudHits;
                hf.shotDamage = hudDmg;
                hf.shotHead   = hudHead;
                hf.wantedStars     = wanted.stars();
                hf.wantedLose      = newYork ? police.lose() : wanted.loseProgress();
                hf.wantedSeen      = wanted.seen();
                hf.wantedSearching = wanted.searching();
                hf.wantedBusted    = wanted.busted();
                hf.wantedWasted    = fate.wasting();
                hf.placeName       = village.placeName(cs.pos);
                hf.onlineLive      = online.active();
                hf.onlineHost      = online.hosting();
                hf.onlinePeers     = online.active() ? online.remoteCount() + 1 : 0;
                hf.onlineStatus    = online.status();
                hf.hideReticle     = showPortrait && !driving;
                hf.district   = newYork ? "New York" : timesSquare ? "Times Square" : "Washington Square";
                hf.clockHours = timeOfDay;
                hf.mapSide    = showMinimap ? settings.minimapSide(devui.scale()) : 0.0f;
                if (bigMap.hasMarker()) {
                    const CityMap::Turn& t = bigMap.nextTurn();
                    hf.navOn = true;
                    hf.navLeft = bigMap.routeLength();
                    hf.turnSide = t.valid ? t.side : 0;
                    hf.turnDistance = t.distance;
                    hf.turnOnto = t.valid ? t.onto : "";
                }
                char fleetLine[128];
                TrainRide door;
                const auto& shoreHas = shore.offers(nycSeconds, timeOfDay, cs.pos);
                if (newYork && !carried() && busAboard < 0 && (incidents.offer(fleetLine, 128) || police.offer(fleetLine, 128))) hf.note(fleetLine);
                else if (shore.busy()) {}                  // its own lines say it
                else if (newYork && !carplay.driving() && !carried() && !shoreHas.empty()) {
                    const ShoreOffer* here = ShoreRides::within(shoreHas, cs.pos);
                    std::snprintf(fleetLine, sizeof fleetLine, "%s%s", here && here->open ? "F  " : "", (here ? *here : shoreHas.front()).text.c_str());
                    hf.note(fleetLine);
                } else if (train.aboard()) {
                    train.line(nycSeconds, fleetLine, 128);
                    if (underGame.canSit(train) && std::strstr(fleetLine, "next stop")) std::strcat(fleetLine, "  F  sit down");      // under:
                    hf.note(fleetLine);
                } else if (ride.aboard()) {
                    ride.line(nycSeconds, fleetLine, 128);
                    hf.note(fleetLine);
                } else if (boatAboard >= 0) {
                    Vec3 bank;
                    hf.note(boats[boatAboard].land(sea, bank) ? "W S  ahead, astern   A D  turn   F  step off" : "W S  ahead, astern   A D  turn");
                } else if (newYork && !carplay.driving() && underGame.offer(fleetLine, 128)) hf.note(fleetLine);      // under:
                else if (newYork && !carplay.driving() && TrainRide::find(nycSeconds, cs.pos, door)) hf.note("F  board the train");
                else if (newYork && !carplay.driving() && games.playing() == CityGame::None &&
                         CityRide::offer(nycSeconds, cs.pos, fleetLine, 128)) hf.note(fleetLine);
                else if (newYork && !carplay.driving() && (boats[0].reach(cs.pos) || boats[1].reach(cs.pos))) hf.note("F  take the boat");
                else if (newYork && !carplay.driving() && trade->offer(fleetLine, 128)) hf.note(fleetLine);      // trade:
                else if (newYork && !carplay.driving() && (seasonsLife.offer(fleetLine, 128) || events.offer(fleetLine, 128) || animals.offer(fleetLine, 128))) hf.note(fleetLine);
                else if (CurbFound f; newYork && !carplay.driving() && !atDoor && curb.find(cs.pos, 1.2f, f))
                    hf.note(f.clamped ? "This one has a clamp on its wheel" : f.alarmed ? "F  take this car  (its alarm is on)" : "F  take this car");
                else if (const SceneOffer* deal = newYork && !carplay.driving() ? scenes.offerAt(cs.pos) : nullptr) {
                    std::snprintf(fleetLine, sizeof fleetLine, "F  %s%s", deal->text, fate.cash() + deal->cash < 0 ? "  (not enough money)" : "");
                    hf.note(fleetLine);
                }
                else if (newYork && !carplay.driving() && games.playing() == CityGame::None &&
                         games.offer(cs.pos, cam.forward(), fleetLine, 128)) hf.note(fleetLine);
                else if (pages && !carplay.driving() && pages->reach.page != HomePage::None && (!placeHere || pages->reach.page == HomePage::Caller))
                    hf.note((pagesNote = "F  " + pages->reach.text).c_str());
                else if (newYork && !carplay.driving() && towersIn.offer(fleetLine, 128)) hf.note(fleetLine);  // towers:
                else if (placeHere) {
                    const char* what = placeHere->use == NyUse::Shop ? "F  %s: buy" : placeHere->use == NyUse::Work ? "F  %s: work"
                                     : placeHere->use == NyUse::Lift ? "F  lift: %s" : "%s";
                    std::snprintf(fleetLine, sizeof(fleetLine), what, placeHere->name);
                    hf.note(fleetLine);
                }
                else if (newYork && busAboard >= 0) {
                    const bool open = fleet.poses()[(size_t)busAboard + 1].doors;
                    sprintf_s(fleetLine, open ? "%s  F  get off" : "next stop  %s", fleet.nextStop(busAboard).name.c_str());
                    hf.note(fleetLine);
                } else if (const int bus = newYork && !carplay.driving() ? fleet.boardable(cs.pos) : -1; bus >= 0) {
                    sprintf_s(fleetLine, "F  board the %s", fleet.lines()[(size_t)fleet.buses()[(size_t)bus].line].name.c_str());
                    hf.note(fleetLine);
                }
                if (newYork && !carplay.driving() && !underGame.way().empty()) hf.note(underGame.way().c_str());        // under: the way to the mark
                if (newYork && (taxi.hired() || taxi.phase() == TaxiPhase::Refused)) hf.note(taxi.prompt());
                if (beats.live() && !towersIn.inside() && (!newYork || beats.scene().resolved || beats.scene().witnessed ||
                                     lengthXZ(beats.scene().a - cs.pos) < 16.0f)) hf.note(beats.prompt());  // towers: not through the walls of one
                if (carplay.driving() && dash.cabin() > 0.15f) {
                    if (pages && dash.station() >= 0) {
                        const CityRadioNow& on = pages->radio.now();
                        std::string line = std::string(CityRadio::name(dash.station())) + "   ";
                        line += on.kind == CityRadioTalk::Music ? on.title + (on.by.empty() ? "" : " - " + on.by) : on.line.empty() ? on.title : on.line;
                        radioNote = line;
                        hf.note(radioNote.c_str());
                    } else hf.note(dash.prompt());
                }
                if (phone.phase() != PhonePhase::Closed) hf.note(phone.prompt());
                char bayLine[96];
                if (garage.near() || garage.phase() != GaragePhase::Idle) {
                    sprintf_s(bayLine, "garage %d/%d  %s", garage.filled(), garage.capacity(),
                              garage.canStore() ? "8  store" : garage.canTake() ? "8  take" : garageDenyName(garage.deny()));
                    hf.note(bayLine);
                }
                settings.applyHud(hf);
                hud.update(hf);
                if (!cleanView && !board.isOpen() && !shopMenu.isOpen() && !towersIn.page().isOpen() && !games.screen() && !storyOpen() && !pagesOpen() && !menu.visible()) hud.paint(devui);
                if (online.active()) {
                    const float aspectHud =
                        (float)win.width() / (float)std::max(1, win.height());
                    remotes.paintNames(devui, cam.view(), cam.proj(aspectHud),
                                       (float)win.width(), (float)win.height(),
                                       cam.position());
                }
                talk.draw(devui, (float)win.width(), (float)win.height());
                fate.draw(devui, (float)win.width(), (float)win.height());
            }
            devBind.dt       = dt;
            devBind.fps      = fpsShown;
            devBind.bodyCoreC = heroHeat.coreC();
            devBind.bodySkinC = heroHeat.skinC();
            devBind.fit = &heroFits[woman];
            devBind.fireBurning = fires.burningCount();
            devBind.fireHeat    = fires.heatAt(hero.state().pos);
            devBind.npcCount = crowd.count();
            devBind.debris   = debris.moving();
            devBind.onlineOn     = online.active();
            devBind.onlineHost   = online.hosting();
            devBind.onlinePeers  = online.active() ? online.remoteCount() + 1 : 0;
            devBind.onlineStatus = online.status();
            devBind.onlineCanStart =
                online.phase() == OnlinePhase::Off ||
                online.phase() == OnlinePhase::Failed;
            devBind.onlineCanLeave =
                online.active() ||
                online.phase() == OnlinePhase::Joining ||
                online.phase() == OnlinePhase::Browsing;
            devBind.onlineNameCount = 0;
            if (online.active()) {
                onlineCopyName(devBind.onlineNames[devBind.onlineNameCount++],
                               online.selfName());
                for (int i = 0; i < online.remoteCount() &&
                                devBind.onlineNameCount < 8; ++i) {
                    const OnlinePeer* p = online.remote(i);
                    if (p)
                        onlineCopyName(devBind.onlineNames[devBind.onlineNameCount++],
                                       p->name);
                }
            }
            {
                const Vehicle& pv = carplay.car();
                int scrapes = 0;
                for (const BodyContact& c : pv.contacts())
                    if (c.kind == BodyContactKind::Scrape) ++scrapes;
                devBind.carDriving   = carplay.driving();
                devBind.carSpeedKmh  = pv.speedKmh();
                devBind.carGear      = pv.out().gear;
                devBind.carRpm       = pv.out().engineRpm;
                devBind.carRpmMax    = pv.pt().engine().spec().redlineRpm;
                devBind.carAbs       = pv.absWorking();
                devBind.carTcs       = pv.tcsWorking();
                devBind.carEsc       = pv.escWorking();
                devBind.carContacts  = (int)pv.contacts().size();
                devBind.carImpacts   = (int)pv.impacts().size();
                devBind.carScrapes   = scrapes;
            }
            if (kTrafficCars > 0) {
                devBind.trafficCars    = traffic.count();
                devBind.trafficSpeed   = traffic.averageSpeed();
                devBind.trafficStopped = traffic.stopped();
                devBind.trafficWrecks  = traffic.wrecks();
            }
            devpanel.build(devui, devBind);
            if (devBind.closePanel) { devBind.closePanel = false; showDevPanel(false); }
            if (showMinimap && settings.on(Opt::Minimap) && !selecting && !bigMap.isOpen() && !board.isOpen() && !shopMenu.isOpen() && !towersIn.page().isOpen() && !games.screen() && !storyOpen() && !pagesOpen() && !menu.visible()) {
                // Faster means looking further ahead.
                const float wantRange = !newYork ? 90.0f : carplay.driving()
                    ? clampf(120.0f + 1.6f * carplay.car().speedKmh(), 120.0f, 280.0f) : 105.0f;
                minimap.settings.range = damp(minimap.settings.range, settings.minimapRange(wantRange), 1.5f, dt);
                minimap.setRoute(bigMap.hasMarker() ? &bigMap.route() : nullptr, bigMap.hasMarker() ? &bigMap.marker() : nullptr);
                minimap.setView(mapPos, cam.yaw());
                minimap.reveal(mapPos, minimap.settings.revealR);
                minimap.clearMarks();
                minimap.addMark(MapMarkKind::You, mapPos,
                                carplay.driving() ? carplay.cameraState().yaw : cs.yaw);
                minimap.addMark(MapMarkKind::Car, carplay.car().position(),
                                quatYawOf(carplay.car().rotation()));
                if (kTrafficCars > 0) minimap.addTraffic(traffic);
                for (int i = 0; i < crowd.count(); ++i)
                    minimap.addMark(MapMarkKind::Person, crowd.actor(i).pos());
                for (int i = 0; i < remotes.count(); ++i) {
                    const RemoteBody* r = remotes.at(i);
                    if (!r) continue;
                    minimap.addMark(MapMarkKind::Player,
                                    r->ctrl.state().pos, r->ctrl.state().yaw);
                }
                for (int i = 0; i < wanted.copCount(); ++i)
                    minimap.addMark(MapMarkKind::Cop, wanted.cop(i).pos, wanted.cop(i).yaw);
                if (newYork) {
                    std::vector<PoliceMark> on;
                    police.marks(on);
                    for (const PoliceMark& m : on)
                        if (m.kind == PoliceMark::Chaser || m.kind == PoliceMark::Car || m.kind == PoliceMark::Copter) minimap.addMark(MapMarkKind::Cop, m.pos, m.yaw);
                }
                // Bottom left, over the health bar: see HudDraw for the grid.
                const float ds = devui.scale(), side = settings.minimapSide(ds);
                minimap.draw(devui, 18.0f * ds, (float)win.height() - (18.0f + 7.0f + 8.0f) * ds - side, side);
            }
            // ---- work, the journal, the menu ----
            const bool afoot = !carplay.driving() && !taxi.seated() && busAboard < 0 && !carried();
            PlayFeed pf;
            pf.dt = dt;
            pf.pos = mapPos;
            pf.travel = train.aboard() ? Travel::Train : busAboard >= 0 ? Travel::Bus : taxi.seated() ? Travel::Cab
                      : carplay.driving() ? Travel::Car : swimmer.swimming() ? Travel::Swim : Travel::Foot;
            pf.speedKmh = carplay.driving() ? carplay.car().speedKmh() : cs.speed * 3.6f;
            pf.hour = timeOfDay; pf.money = fate.cash(); pf.stars = wanted.stars(); pf.health = heroHealth;
            pf.busted = wanted.busted(); pf.wasted = fate.wasting();
            pf.fighting = quarrel > 0.0f || heroFall.active();
            pf.talking = talk.talking();
            pf.away = selecting || pageOpen || menu.owns() || bigMap.isOpen() || board.isOpen() || shopMenu.isOpen() || towersIn.page().isOpen() || games.screen() || storyOpen() || pagesOpen() || camViews.size() > 0;
            pf.armed = !unarmed && gun.valid();
            pf.emptyGun = pf.armed && gun.roundsReady() <= 0;
            pf.indoors = interiors.indoors();
            pf.rain = weather.rainRate() > 0.4f;
            pf.marker = bigMap.hasMarker();
            pf.carHurt = carplay.driving() && carplay.damage().severity() > 0.5f;
            pf.phoneRings = phone.phase() == PhonePhase::Ringing;
            pf.nearCar = afoot && carplay.nearDoor(hero.state().pos);
            pf.nearGarage = garage.near();
            pf.nearTalk = talk.nearUse();
            pf.nearLedge = afoot && vaultOffer.ok;
            pf.nearTrouble = beats.live() && beats.scene().witnessed && !beats.scene().resolved;
            if (newYork) {
                pf.nearShop = placeHere && placeHere->use == NyUse::Shop;
                for (const nysub::Station& s : nysub::kStation)
                    pf.nearStation |= afoot && s.stops() && mapPos.y < -2.0f && lengthXZ(mapPos - (s.shuttle ? Vec3(s.mid, 0, nysub::kShuttleZ) : Vec3(nysub::kX, 0, s.mid))) < 70.0f;
                pf.nearBusStop = afoot && nearBusStop(fleet, mapPos);
                for (const nyel::Station& s : nyel::kStation)
                    pf.nearStation |= afoot && std::fabs(mapPos.z - s.z) < 60.0f && std::fabs(mapPos.x - nyel::kX) < 22.0f;
                pf.nearWater = afoot && std::fabs(mapPos.x - NewYork::kShore) < 14.0f;
            }
            journal.update(pf);
            const float readFor = settings.get(Opt::ReadTime);
            journal.updateToasts(dt, readFor, pf.fighting || pf.away || !settings.on(Opt::Notices));
            hints.update(pf, settings.on(Opt::Hints), readFor);

            // The parts of the car: in the village too, where the city's pages below are not.
            auto tuneFrame = [&] {
                const float W = (float)win.width(), H = (float)win.height();
                win.setMuted(false);
                DevUIInput in = uin;
                in.mouseX = win.mouseX(); in.mouseY = win.mouseY();
                in.mouseDown = win.keyDown(VK_LBUTTON); in.mouseClicked = win.keyPressed(VK_LBUTTON);
                in.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                in.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                in.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                in.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                in.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                if (win.keyPressed(VK_ESCAPE) || win.keyPressed('7') || !carplay.driving() || fate.phase() != WastedPhase::Alive) tuneMenu.close();
                const TuneMenu::Act r = tuneMenu.update(in, dt, carplay.partsHere(), fate.cash(), W, H, devui);
                if (r.changed) {
                    carplay.fitParts();
                    fate.setCash(std::max(0, fate.cash() + r.cash));
                }
                if (tuneMenu.isOpen()) tuneMenu.draw(devui, carplay.partsHere(), fate.cash(), W, H);
                else takeMouse(false);
                win.setMuted(true);
            };
            if (!newYork && tuneMenu.isOpen()) tuneFrame();
            if (newYork) {
                JobFeed jf;
                jf.dt = dt;
                jf.pos = carplay.driving() ? carplay.car().position() - Vec3(0, carplay.car().spec.cgHeight, 0) : cs.pos;
                jf.speed = carplay.driving() ? std::fabs(carplay.car().speed()) : cs.speed;
                jf.yaw = mapYaw;
                jf.look = std::atan2(cam.forward().x, cam.forward().z);
                jf.pitch = std::asin(clampf(cam.forward().y, -1.0f, 1.0f));
                jf.vehicle = carplay.driving() ? JobVehicle::Car : afoot ? JobVehicle::Foot : JobVehicle::Passenger;
                jf.health = heroHealth;
                jf.arrested = wanted.busted();
                if (carplay.driving()) {
                    const float lost = std::fabs(jobSpeedWas) - jf.speed;
                    if (lost > 2.5f && dt < 0.05f && carplay.car().impacts().size() > 0) { jf.crashes = 1; jf.crashHard = lost; }
                }
                jobSpeedWas = jf.speed;
                jf.hour = timeOfDay; jf.clockRate = runClock ? clockSpeed : 0.0f;
                jf.rain = saturate(weather.rainRate() / 8.0f);
                jf.money = fate.cash();
                if (!pageOpen) { jf.use = jobUse; jf.next = jobNext; jf.choice = jobChoice; }
                if (jobKindAsked >= 0) {
                    jobs.refreshAll();
                    int seen = 0;
                    for (const JobOffer& o : jobs.offers()) {
                        if ((int)o.kind != jobKindAsked || seen++ != jobOfferAsked) continue;
                        jobs.career.reputation = std::max(jobs.career.reputation, 100);
                        jobs.take(o);
                        hero.teleport(o.stops[0].walk);
                        carplay.car().place(o.stops[0].at, o.stops[0].yaw);
                        break;
                    }
                    jobKindAsked = -1;
                }
                const bool wasWorking = jobs.working();
                jobs.update(jf);
                if (const int pay = jobs.takeMoney()) fate.setCash(std::max(0, fate.cash() + pay));
                if (jobs.working() && jobs.state().hasTarget) {
                    if (!wasWorking || !bigMap.hasMarker() || lengthXZ(jobs.state().target - jobTarget) > 1.0f) {
                        jobTarget = jobs.state().target;
                        bigMap.setMarker(jobTarget);
                    }
                } else if (wasWorking && !jobs.working()) {
                    bigMap.dropMarker();
                    if (jobs.state().phase == JobPhase::Done) journal.add(Stat::Jobs);
                }
                {
                    StoryFeed sf;
                    sf.dt = dt; sf.pos = jf.pos; sf.speed = jf.speed; sf.look = jf.look; sf.pitch = jf.pitch;
                    sf.travel = pf.travel; sf.health = jf.health; sf.arrested = jf.arrested;
                    sf.crashes = jf.crashes; sf.crashHard = jf.crashHard;
                    sf.hour = jf.hour; sf.clockRate = jf.clockRate; sf.money = fate.cash();
                    sf.away = pf.away || jobs.working() || tales.busy();
                    sf.bought = storyBought;
                    storyBought = -1;
                    if (!pageOpen) {
                        sf.use = jobUse; sf.skip = jobNext; sf.choice = jobChoice;
                        sf.next = win.keyPressed(VK_RETURN);
                        sf.giveUp = win.keyPressed('X') && !carplay.driving();       // at the wheel it is the radio's
                    }
                    if (storyBegin >= 0) { story.begin(storyBegin); storyBegin = -1; }
                    story.update(sf);
                    if (const int pay = story.takeMoney()) fate.setCash(std::max(0, fate.cash() + pay));
                    if (const float to = story.takeHour(); to >= 0.0f) timeOfDay = to;
                    const StoryState& ss = story.state();
                    if (!jobs.working() && !tales.busy() && ss.hasTarget && (ss.running() || story.tracked() >= 0)) {
                        if (!storyLed || lengthXZ(ss.target - storyTarget) > 1.0f) {
                            storyTarget = ss.target;
                            bigMap.setMarker(storyTarget);
                        }
                        storyLed = true;
                    } else if (storyLed) {
                        if (!jobs.working()) bigMap.dropMarker();
                        storyLed = false;
                    }
                    TaleFeed tf;
                    static_cast<StoryFeed&>(tf) = sf;
                    tf.away = sf.away || story.state().running();          // one story at a time: the main one comes first
                    tf.bought = talesBought; talesBought = -1;
                    taleGames(tf, games.records);
                    taleRide(tf, ride);
                    if (taleBegin >= 0) { tales.begin(taleBegin); taleBegin = -1; }
                    tales.update(tf);
                    if (const int pay = tales.takeMoney()) fate.setCash(std::max(0, fate.cash() + pay));
                    if (const float to = tales.takeHour(); to >= 0.0f) timeOfDay = to;
                    const StoryState& ts = tales.state().s;
                    if (!jobs.working() && !storyLed && ts.hasTarget && (ts.running() || tales.tracked() >= 0)) {
                        if (!talesLed || lengthXZ(ts.target - talesTarget) > 1.0f) {
                            talesTarget = ts.target;
                            bigMap.setMarker(talesTarget);
                        }
                        talesLed = true;
                    } else if (talesLed) {
                        if (!jobs.working() && !storyLed) bigMap.dropMarker();
                        talesLed = false;
                    }
                }
                const float W = (float)win.width(), H = (float)win.height();
                if (pages && pages->isOpen()) {                    // trade: not pagesOpen(), its own page is drawn below
                    win.setMuted(false);
                    const bool photoOpen = pages->photo.isOpen();
                    if (photoOpen && !photoWas) postBefore = gfx.post();
                    if (photoOpen) {
                        photoThings.clear();
                        for (const NyLabel& l : nyc.labels()) photoThings.push_back(photoLandmark(l.text, l.pos));
                        photoThings.push_back({ PhotoKind::Person, "you", cs.pos + Vec3(0, 0.9f, 0), Vec3(0.3f, 0.9f, 0.3f), "you" });
                        for (const Folk* some : { &folk, &street })
                            for (const auto& p : some->people())
                                if (p->away < 60.0f) photoThings.push_back({ PhotoKind::Person, "somebody", p->pos + Vec3(0, 0.9f, 0), Vec3(0.3f, 0.9f, 0.3f), p->walks ? "walking" : folkActName(p->act) });
                        for (int i = 0; i < traffic.count(); ++i)
                            if (lengthSq(traffic.car(i).pos - cam.position()) < sq(90.0f)) photoThings.push_back({ PhotoKind::Vehicle, "car", traffic.car(i).pos + Vec3(0, 0.7f, 0), Vec3(1.2f, 0.7f, 1.2f), "" });
                    }
                    pages->frame(devui, win, uin, pagesFeed(photoOpen ? menuDt : dt), pagesOut, W, H);
                    if (pages->photo.isOpen()) {
                        pages->photo.look().apply(gfx.post());
                        if (pages->photo.hour() >= 0.0f) timeOfDay = pages->photo.hour();
                    } else if (photoOpen) gfx.post() = postBefore;
                    photoWas = pages->photo.isOpen();
                    pagesDone();
                    win.setMuted(true);
                } else if (storyPage.isOpen()) {
                    win.setMuted(false);
                    StoryScreenInput si;
                    si.ui = uin;
                    si.ui.mouseX = win.mouseX(); si.ui.mouseY = win.mouseY();
                    si.ui.mouseDown = win.keyDown(VK_LBUTTON); si.ui.mouseClicked = win.keyPressed(VK_LBUTTON);
                    si.ui.wheel = win.wheel();
                    si.ui.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    si.ui.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    si.ui.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    si.ui.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    si.ui.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    si.nextPage = win.keyPressed(VK_TAB);
                    si.back = win.keyPressed(VK_ESCAPE) || (boardWasOpen && win.keyPressed(VK_OEM_2));
                    storyPage.frame(devui, story, si, W, H, dt);
                    if (!storyPage.isOpen()) takeMouse(false);
                    win.setMuted(true);
                } else if (talesPage.isOpen()) {
                    win.setMuted(false);
                    StoryScreenInput si;
                    si.ui = uin;
                    si.ui.mouseX = win.mouseX(); si.ui.mouseY = win.mouseY();
                    si.ui.mouseDown = win.keyDown(VK_LBUTTON); si.ui.mouseClicked = win.keyPressed(VK_LBUTTON);
                    si.ui.wheel = win.wheel();
                    si.ui.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    si.ui.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    si.ui.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    si.ui.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    si.ui.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    si.nextPage = win.keyPressed(VK_TAB);
                    si.back = win.keyPressed(VK_ESCAPE) || (boardWasOpen && win.keyPressed(VK_OEM_MINUS));
                    talesPage.frame(devui, tales, si, W, H, dt);
                    if (!talesPage.isOpen()) takeMouse(false);
                    win.setMuted(true);
                } else if (board.isOpen()) {
                    win.setMuted(false);
                    JobBoardInput bi;
                    bi.ui = uin;
                    bi.ui.mouseX = win.mouseX(); bi.ui.mouseY = win.mouseY();
                    bi.ui.mouseDown = win.keyDown(VK_LBUTTON); bi.ui.mouseClicked = win.keyPressed(VK_LBUTTON);
                    bi.ui.wheel = win.wheel();
                    bi.ui.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    bi.ui.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    bi.ui.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    bi.ui.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    bi.ui.navActivate = win.keyPressed(VK_RETURN);
                    bi.nextPage = win.keyPressed(VK_TAB);
                    bi.back = win.keyPressed(VK_ESCAPE) || (boardWasOpen && win.keyPressed('9'));
                    bi.giveUp = win.keyPressed('X');
                    const JobBoardAct did = board.frame(devui, jobs, bi, W, H, dt);
                    if (did == JobBoardAct::Took) board.close();
                    if (!board.isOpen()) takeMouse(false);
                    win.setMuted(true);
                } else if (towersIn.page().isOpen()) {  // towers: the page of a lift, a desk, a machine
                    win.setMuted(false);
                    DevUIInput in = uin;
                    in.mouseX = win.mouseX(); in.mouseY = win.mouseY();
                    in.mouseDown = win.keyDown(VK_LBUTTON); in.mouseClicked = win.keyPressed(VK_LBUTTON);
                    in.wheel = win.wheel();
                    in.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    in.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    in.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    in.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    in.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    if (win.keyPressed(VK_ESCAPE)) towersIn.page().close();
                    towersIn.answer(towersIn.page().update(in, W, H, devui));
                    if (towersIn.page().isOpen()) towersIn.page().draw(devui, W, H);
                    else takeMouse(false);
                    win.setMuted(true);
                } else if (tradeDesk.isOpen()) {                               // trade:
                    win.setMuted(false);
                    DevUIInput in = uin;
                    in.mouseX = win.mouseX(); in.mouseY = win.mouseY();
                    in.mouseDown = win.keyDown(VK_LBUTTON); in.mouseClicked = win.keyPressed(VK_LBUTTON);
                    in.wheel = win.wheel();
                    in.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    in.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    in.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    in.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    in.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    if (win.keyPressed(VK_TAB)) tradeDesk.tab((tradeDesk.tab() + 1) % tradeDesk.tabs(*trade));
                    tradeDesk.frame(devui, *trade, in, W, H, dt);
                    if (win.keyPressed(VK_ESCAPE) || tradeDesk.leaves()) tradeDesk.close(*trade);
                    if (!tradeDesk.isOpen()) takeMouse(false);
                    win.setMuted(true);
                } else if (tuneMenu.isOpen()) {
                    tuneFrame();
                } else if (shopMenu.isOpen()) {
                    win.setMuted(false);
                    DevUIInput in = uin;
                    in.mouseX = win.mouseX(); in.mouseY = win.mouseY();
                    in.mouseDown = win.keyDown(VK_LBUTTON); in.mouseClicked = win.keyPressed(VK_LBUTTON);
                    in.wheel = win.wheel();
                    in.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    in.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    in.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    in.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    in.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    if (win.keyPressed(VK_ESCAPE)) shopMenu.close();
                    const ShopResult r = shopMenu.update(in, dt, shops, timeOfDay, fate.cash(), W, H, devui);
                    if (r.ok) {
                        storyBought = talesBought = r.id;
                        fate.setCash(std::max(0, fate.cash() + r.cash));
                        heroHealth = clampf(heroHealth + r.health, 1.0f, 100.0f);
                        shopBreath = clampf(shopBreath + r.breath, -1.0f, 1.0f);
                        if (r.core != 0.0f) heroHeat.setCoreC(heroHeat.coreC() + r.core);
                        if (r.ammo) gun.giveAmmo(r.ammo);
                        if (r.stars && r.stars >= wanted.stars() && !wanted.seen()) wanted.reset();
                        if (r.song >= 0) dash.setStation(r.song % std::max(1, CarRadio::stationCount()));
                        if (r.map) mapShops();
                        if (r.cash < 0) journal.add(Stat::Bought);
                    }
                    if (shopMenu.takeOwner()) if (const TradeSpot* s = trade->counter(shopMenu.at().name)) {       // trade: from the counter to the books
                        shopMenu.close();
                        tradeDesk.open(TradePlace::Site, s->id(), *trade);
                    }
                    if (shopMenu.isOpen()) shopMenu.draw(devui, shops, timeOfDay, fate.cash(), W, H);
                    else if (!tradeDesk.isOpen()) takeMouse(false);
                    win.setMuted(true);
                } else if (games.playing() != CityGame::None && !cleanView && !selecting && !bigMap.isOpen() && !menu.visible()) {
                    const bool screen = games.screen();
                    if (screen) win.setMuted(false);
                    GamesInput in;
                    in.ui = uin;
                    in.ui.mouseX = win.mouseX(); in.ui.mouseY = win.mouseY();
                    in.ui.mouseDown = win.keyDown(VK_LBUTTON); in.ui.mouseClicked = win.keyPressed(VK_LBUTTON);
                    in.ui.wheel = win.wheel();
                    in.ui.navUp = win.keyPressed(VK_UP) || win.keyPressed('W');
                    in.ui.navDown = win.keyPressed(VK_DOWN) || win.keyPressed('S');
                    in.ui.navLeft = win.keyPressed(VK_LEFT) || win.keyPressed('A');
                    in.ui.navRight = win.keyPressed(VK_RIGHT) || win.keyPressed('D');
                    in.ui.navActivate = win.keyPressed(VK_RETURN) || win.keyPressed(VK_SPACE);
                    in.ui.navFast = win.keyDown(VK_SHIFT);
                    in.back = win.keyPressed(VK_ESCAPE);
                    in.rules = win.keyPressed(VK_TAB);
                    in.again = win.keyPressed('R');
                    games.frame(devui, in, W, H, 18.0f * devui.scale() + 2.6f * devui.lineHeight(), dt);
                    if (screen && !games.screen()) takeMouse(false);
                    if (screen) win.setMuted(true);
                } else if (!cleanView && !selecting && !bigMap.isOpen() && !menu.visible()) {
                    if (pages) { pages->frame(devui, win, uin, pagesFeed(dt), pagesOut, W, H); pagesDone(); }
                    const float top = 18.0f * devui.scale() + devui.dock(DevUI::Dock::TopRight);       // under the money
                    board.play(devui, jobs, W, H, top, dt, !pageOpen && win.keyPressed(VK_RETURN));
                    StoryScreenInput si;
                    si.ui = uin;
                    si.ui.mouseX = si.ui.mouseY = -1.0f;                    // the mouse is the view's: answers go by 1 to 3
                    si.ui.mouseClicked = si.ui.mouseDown = false;
                    storyPage.play(devui, story, si, W, H, top, dt, !jobs.working() && !tales.busy());
                    if (storyPage.isOpen()) takeMouse(true);                // a paper is held up
                    talesPage.play(devui, tales, si, W, H, top, dt, !jobs.working() && !story.state().running());
                    if (talesPage.isOpen()) takeMouse(true);
                }
            }
            if (!cleanView && !selecting && !bigMap.isOpen() && !board.isOpen() && !shopMenu.isOpen() && !towersIn.page().isOpen() && !games.screen() && !storyOpen() && !pagesOpen() && !menu.visible())
            {
                if (newYork) streetHud.draw(devui, (float)win.width(), (float)win.height());
                if (shore.busy()) shore.hud(devui, (float)win.width(), (float)win.height());
                if (newYork) {
                    const Vec3 fwd = cam.forward(), right = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
                    chatScreen.draw(devui, (float)win.width(), (float)win.height(), ChatView{ cam.position(), fwd, right, cross(fwd, right), std::tan(0.5f * cam.fov()) }, chat, chatWay);
                }
                drawNotices(devui, (float)win.width(), (float)win.height(), settings, journal, hints);
            }
            if (newYork) towersIn.overlay(devui, (float)win.width(), (float)win.height());  // towers:
            if (menu.visible()) menu.draw(devui, (float)win.width(), (float)win.height());
            devui.end();
        }

        gfx.device()->setMuted(false);
        if (mapOnly && bigMap.isOpen()) gfx.presentOverlay(vsync);
        else gfx.present(vsync, menuDt);
        if (!pagesOut.picture.empty()) {
            const std::string& name = pagesOut.picture;
            gfx.saveScreenshot(std::wstring(name.begin(), name.end()).c_str());
            pagesOut.picture.clear();
        }
        applyLetters();

        // -rtcycle: every mixture of the ray effects in turn, switched while
        // the game runs, as a player at the graphics page does. For -vkvalidate.
        if (rtCycle && ++rtCycleFrame % 12 == 0) {
            const int mix = (rtCycleFrame / 12) * 11 % 32;
            RtSettings& s = gfx.rays();
            s.sun = mix & 1; s.lamps = mix & 2; s.reflections = mix & 4;
            s.bounce = mix & 8; s.ambient = s.bounce || (mix & 16);
        }

        // F12 any time, or `-shot <seconds>` for a picture a script can wait
        // for: the frame is read back off the swap chain, so nothing on top of
        // the window ends up in it.
        if ((sequence && filmTime >= shotFrom && (++shotFrame % sequenceEvery == 0)) || win.rawPressed(VK_F12) || devBind.screenshot ||
            (shotAt > 0.0f && totalTime >= std::max(shotAt, nextShot))) {
            devBind.screenshot = false;
            wchar_t shotPath[260];
            swprintf_s(shotPath, L"%hs%hs%03d.bmp", shotAs.c_str(), fallDemo.kind > 0 ? ("k" + std::to_string(fallDemo.kind) + "_").c_str() : "", shotIndex++);
            gfx.saveScreenshot(shotPath);
            if (shotAt > 0.0f && totalTime >= std::max(shotAt, nextShot)) {
                if (cabinFilm.on()) {
                    const bool same = cabinFilm.next();
                    if (!same) {
                        const int k = cabinFilm.nextCar();
                        if (k < 0 || k >= (int)CarKind::Count) break;
                        carplay.setKind((CarKind)(carKind = k));
                    }
                    gfx.postfx().resetHistory();
                    nextShot = totalTime + (same ? 1.0f : 2.0f);      // it comes to rest on its springs first
                } else if (nextMapView()) nextShot = totalTime + 0.1f; else {
                if (++faceTurnAt < faceTurns.size()) applyTurn(faceTurns[faceTurnAt]);
                else if (++camViewAt >= camViews.size()) break;
                else applyCamView(camViews[camViewAt]);
                if (viewHour >= 0.0f) timeOfDay = viewHour;
                gfx.postfx().resetHistory();
                nextShot = totalTime + 1.2f;        // let the exposure settle
                }
            }
        }

        // towers: the tour: a picture, then on to the next.
        if (!towerTour.empty() && (towerLeft -= dt) <= 0.0f) {
            if (towerStop > 0) {
                const TowerStop& q = towerTour[towerStop - 1];
                gfx.saveScreenshot((std::wstring(q.name, q.name + std::strlen(q.name)) + L".bmp").c_str());
                char offers[128] = "";
                towersIn.offer(offers, 128);
                const TowerRender::Stats& r = towersIn.render().stats();
                if (FILE* told = nullptr; fopen_s(&told, "tour.log", towerStop == 1 ? "w" : "a") == 0 && told) {
                    fprintf(told, "%s  in %d,%d  at %.1f %.1f %.1f  room %s  draws %d  tris %zu  MB %.1f  F: %s\n", q.name, towersIn.tower(), towersIn.storey(), hero.state().pos.x, hero.state().pos.y, hero.state().pos.z,
                            towersIn.room() ? towersIn.roomName() : "-", r.draws, r.tris, (double)r.bytes / 1048576.0, offers);
                    std::fclose(told);
                }
            }
            if (towerStop >= towerTour.size()) break;
            towerGoTo(towerTour[towerStop]);
            towerBad = towerTour[towerStop].bad[0] != 0;
            ++towerStop;
        }

        // `-bench`: wall time from this present to the next, warm-up skipped.
        if (benchFrames > 0) {
            const auto memory = gfx.device()->memoryStats(benchSeen + 1 >= benchFrames);
            peakDriverUsage = std::max(peakDriverUsage, memory.localUsage);
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            if (benchSeen >= 120) underMs.push_back((float)(NyUnderCost::spent - underSpent));      // under: frame by frame, for a busy machine makes the mean a lottery
            underSpent = NyUnderCost::spent;
            if (greenCost && benchSeen >= 120 && benchSeen % 12 >= 5) {
                std::vector<float> (&g)[2] = greenMs[(benchSeen / 12) % 4];
                g[0].push_back((float)gfx.device()->lastGpuMs());
                g[1].push_back(1000.0f * (float)(t.QuadPart - benchPrev.QuadPart) / (float)freq.QuadPart);
            }
            ULONG64 own = 0;
            QueryThreadCycleTime(GetCurrentThread(), &own);
            if (benchSeen >= 120) {
                ownCycles.push_back((float)((double)(own - ownBefore) * 1e-6));
                cardMs.push_back((float)gfx.device()->lastGpuMs());
                streetMs.push_back(streetGame.hit().stats().ms);
                if (benchSeen % 12 >= 4) {
                    streetOwn[streetDrawn].push_back(ownCycles.back());
                    streetWall[streetDrawn].push_back(1000.0f * (float)(t.QuadPart - benchPrev.QuadPart) / (float)freq.QuadPart);
                }
                streetDrawn = knocks.empty() || (benchSeen + 1) / 12 % 2 == 1;
            }
            ownBefore = own;
            static std::vector<float> folkMs[2][2];
            if (lightCost) {
                if (benchSeen >= 120 && benchSeen % 40 >= 16) {
                    std::vector<float> (&g)[2] = lightMs[(benchSeen / 40) % 5];
                    g[0].push_back((float)gfx.device()->lastGpuMs());
                    g[1].push_back(1000.0f * (float)(t.QuadPart - benchPrev.QuadPart) / (float)freq.QuadPart);
                }
                const int next = ((benchSeen + 1) / 40) % 5;
                signLightOff = next == 0; gfx.lampHaze = next > 1;
                if ((benchSeen + 1) % 40 == 0) applyRtPreset(next == 3 ? RtPreset::Low : next == 4 ? RtPreset::High : RtPreset::Off, gfx.rays());
            }
            // `-dirtcost` with PM_GFX_PROFILE=1: the dirt of New York off and on by turns, on the card.
            static const bool dirtCost = hasFlag(L"-dirtcost");
            static std::vector<float> dirtMs[2];
            if (dirtCost) {
                if (benchSeen >= 120 && benchSeen % 12 >= 5) dirtMs[(benchSeen / 12) % 2].push_back((float)gfx.device()->lastGpuMs());
                nycRender.dirt = (float)(((benchSeen + 1) / 12) % 2);
            }
            // `-folkcost` with PM_GFX_PROFILE=1: the old figures and the people of the street by turns; whatever else runs on the machine slows both.
            // `-ridercost`: the same with the people in the cars and buses, there and not.
            static const bool riderCost = hasFlag(L"-ridercost"), folkCost = riderCost || hasFlag(L"-folkcost");
            if (folkCost) {
                if (benchSeen >= 480 && benchSeen % 12 >= 5) {          // by then everybody has been cooked
                    std::vector<float> (&g)[2] = folkMs[(benchSeen / 12) % 2];
                    g[0].push_back((float)gfx.device()->lastGpuMs());
                    g[1].push_back(1000.0f * (float)(t.QuadPart - benchPrev.QuadPart) / (float)freq.QuadPart);
                }
                (riderCost ? carFolk.on : town.oldLook) = (((benchSeen + 1) / 12) % 2 == 0) != riderCost;
            }
            static std::vector<float> cityMs;
            if (benchSeen >= 120) cityMs.push_back((float)nycRender.stats().cpuMs);
            // `-tilecost`: every kind of surface in its own tile, and all in the first eight, by turns.
            static const bool tileCost = hasFlag(L"-tilecost");
            static std::vector<float> tileMs[2];
            if (tileCost) {
                if (benchSeen >= 120 && benchSeen % 12 >= 5) tileMs[(benchSeen / 12) % 2].push_back((float)gfx.device()->lastGpuMs());
                nycRender.plainTiles = ((benchSeen + 1) / 12) % 2 == 0;
            }
            // `-treecost`: with the trees and the fallen leaves, and without, by turns.
            static const bool treeCost = hasFlag(L"-treecost");
            if (treeCost) {
                if (benchSeen >= 120 && benchSeen % 12 >= 5) treeMs[(benchSeen / 12) % 2].push_back((float)gfx.device()->lastGpuMs());
                trees.hidden = ((benchSeen + 1) / 12) % 2 == 0;
            }
            if (++benchSeen > 120)
                benchMs.push_back(1000.0f * (float)(t.QuadPart - benchPrev.QuadPart) /
                                  (float)freq.QuadPart);
            benchPrev = t;
            if ((int)benchMs.size() >= benchFrames) {
                std::vector<float> s = benchMs;
                std::sort(s.begin(), s.end());
                double sum = 0.0;
                for (float v : s) sum += v;
                const size_t p95 = (size_t)(0.95 * (double)s.size() + 0.999) - 1;
                FILE* bf = nullptr;
                if (_wfopen_s(&bf, L"bench.txt", L"w") == 0 && bf) {
                    fprintf(bf, "frames %d\navg_ms %.3f\nmedian_ms %.3f\np95_ms %.3f\nmax_ms %.3f\n",
                            (int)s.size(), sum / (double)s.size(), s[s.size() / 2], s[p95], s.back());
                    constexpr double MiB = 1024.0 * 1024.0;
                    fprintf(bf, "gpu %s\nresolution %dx%d\nmsaa %d\ntaa %d\nssr %d\n",
                            gfx.device()->vk().props().deviceName, win.width(), win.height(),
                            gfx.postfx().sampleCount(), gfx.post().taa, gfx.post().ssr);
                    if (dirtMs[0].size() > 8 && dirtMs[1].size() > 8) {
                        for (auto& v : dirtMs) std::sort(v.begin(), v.end());
                        auto at = [&](int on, float q) { return dirtMs[on][(size_t)(q * (float)(dirtMs[on].size() - 1))]; };
                        fprintf(bf, "dirt_card_ms without %.3f, dirt +%.3f; lower quarter %.3f, +%.3f\n", at(0, .5f), at(1, .5f) - at(0, .5f), at(0, .25f), at(1, .25f) - at(0, .25f));
                    }
                    if (riderCost && riderMs.size() > 8) {
                        std::sort(riderMs.begin(), riderMs.end());
                        fprintf(bf, "riders_ms %.3f, slowest twentieth %.3f; at most %d at once\n", riderMs[riderMs.size() / 2], riderMs[riderMs.size() * 19 / 20], (int)riderMost);
                    }
                    if (folkMs[0][0].size() > 8 && folkMs[1][0].size() > 8) for (int k = 0; k < 2; ++k) {
                        for (auto& v : folkMs) std::sort(v[k].begin(), v[k].end());
                        auto at = [&](int now, float q) { return folkMs[now][k][(size_t)(q * (float)(folkMs[now][k].size() - 1))]; };
                        fprintf(bf, "folk_%s_ms old %.3f, new %+.3f; lower quarter %.3f, %+.3f; least tenth %.3f, %+.3f\n", k ? "frame" : "card", at(0, .5f), at(1, .5f) - at(0, .5f),
                                at(0, .25f), at(1, .25f) - at(0, .25f), at(0, .1f), at(1, .1f) - at(0, .1f));
                    }
                    if (tileMs[0].size() > 8 && tileMs[1].size() > 8) {
                        for (auto& v : tileMs) std::sort(v.begin(), v.end());
                        auto at = [&](int own, float q) { return tileMs[own][(size_t)(q * (float)(tileMs[own].size() - 1))]; };
                        fprintf(bf, "tile_card_ms plain %.3f, own tiles +%.3f; lower quarter %.3f, +%.3f; calmest tenth %.3f, +%.3f\n", at(0, .5f), at(1, .5f) - at(0, .5f), at(0, .25f), at(1, .25f) - at(0, .25f), at(0, .1f), at(1, .1f) - at(0, .1f));
                    }
                    if (treeMs[0].size() > 8 && treeMs[1].size() > 8) {
                        for (auto& v : treeMs) std::sort(v.begin(), v.end());
                        auto at = [&](int with, float q) { return treeMs[with][(size_t)(q * (float)(treeMs[with].size() - 1))]; };
                        fprintf(bf, "tree_card_ms without %.3f, trees +%.3f; lower quarter %.3f, +%.3f; calmest tenth %.3f, +%.3f; %d trees, %d draws\n", at(0, .5f), at(1, .5f) - at(0, .5f), at(0, .25f), at(1, .25f) - at(0, .25f), at(0, .1f), at(1, .1f) - at(0, .1f),
                                (int)trees.stats().instances, (int)trees.stats().draws);
                    }
                    std::sort(cityMs.begin(), cityMs.end());
                    fprintf(bf, "city_draws %d, of them for having many kinds %d; all passes %d, on the processor %.3f ms, lower quarter %.3f\n", nycRender.stats().draws, nycRender.stats().asBases,
                            nycRender.stats().passDraws, cityMs.empty() ? 0.0f : cityMs[cityMs.size() / 2], cityMs.empty() ? 0.0f : cityMs[cityMs.size() / 4]);
                    if (green.ready()) fprintf(bf, "%s\n", green.report().c_str());
                    for (int i = 0; lightCost && i < 5; ++i) for (int k = 0; k < 2; ++k) {
                        std::vector<float>& v = lightMs[i][k];
                        if (v.empty()) continue;
                        std::sort(v.begin(), v.end());
                        static const char* const kinds[5] = { "before", "signs", "now", "rays_low", "rays_high" };
                        fprintf(bf, "light_%s_%s_ms %.3f (quarter %.3f, tenth %.3f, %d frames)\n", kinds[i], k ? "frame" : "card", v[v.size() / 2], v[v.size() / 4], v[v.size() / 10], (int)v.size());
                    }
                    if (greenCost && !greenMs[0][0].empty() && !greenMs[3][0].empty()) {
                        auto mid = [](std::vector<float>& v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
                        for (int k = 0; k < 2; ++k) {
                            const float m[4] = { mid(greenMs[0][k]), mid(greenMs[1][k]), mid(greenMs[2][k]), mid(greenMs[3][k]) };
                            fprintf(bf, "green_%s_ms without %.3f, ground +%.3f, grass +%.3f, hedges +%.3f, all +%.3f (x%.3f)\n", k ? "frame" : "card",
                                    m[0], m[1] - m[0], m[2] - m[1], m[3] - m[2], m[3] - m[0], m[3] / m[0]);
                            // The calm frames: what else runs on the card is in the middle, hardly in the quickest tenth.
                            auto calm = [](const std::vector<float>& v) { return v[v.size() / 10]; };
                            const float q[4] = { calm(greenMs[0][k]), calm(greenMs[1][k]), calm(greenMs[2][k]), calm(greenMs[3][k]) };
                            fprintf(bf, "green_%s_calm_ms without %.3f, ground +%.3f, grass +%.3f, hedges +%.3f, all +%.3f\n", k ? "frame" : "card",
                                    q[0], q[1] - q[0], q[2] - q[1], q[3] - q[2], q[3] - q[0]);
                        }
                    }
                    auto middle = [](std::vector<float>& v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
                    if (!streetOwn[0].empty() && !streetOwn[1].empty())
                        fprintf(bf, "street_draw mcycles %.2f without, %.2f with; ms %.3f without, %.3f with\n", middle(streetOwn[0]), middle(streetOwn[1]), middle(streetWall[0]), middle(streetWall[1]));
                    fprintf(bf, "own_mcycles %.2f\ncard_ms %.3f\nstreet_ms %.3f\nstreet_planted %d\nstreet_down %d\nstreet_awake %d\nstreet_pushes %d\n", middle(ownCycles), middle(cardMs), middle(streetMs),
                            streetGame.hit().stats().planted, streetGame.hit().stats().down, streetGame.hit().stats().awake, streetPushes);
                    fprintf(bf, "local_capacity_mib %.1f\nlocal_blocks_peak_mib %.1f\n",
                            memory.localCapacity / MiB, memory.localPeak / MiB);
                    if (memory.hasBudget)
                        fprintf(bf, "driver_usage_peak_mib %.1f\ndriver_budget_mib %.1f\n",
                                peakDriverUsage / MiB, memory.localBudget / MiB);
                    else
                        fprintf(bf, "driver_usage_peak_mib unavailable\n");
                    fprintf(bf, "local_blocks_now_mib %.1f\n", memory.localAllocated / MiB);
                    std::sort(underMs.begin(), underMs.end());        // under:
                    fprintf(bf, "under_ms %.3f\nunder_least_ms %.3f\nunder_people %d\nunder_mib %.1f\nunder_most_mib %.1f\n", underMs[underMs.size() / 2], underMs[underMs.size() / 20], // under:
                            (int)underGame.riders().people().size(), underRender.stats().onCard / MiB, underRender.stats().onCardMost / MiB);
                    fprintf(bf, "vertices_mib %.1f\nindices_mib %.1f\nray_structures_mib %.1f\npictures_mib %.1f\ntargets_mib %.1f\nrings_mib %.1f\n",
                            memory.vertices / MiB, memory.indices / MiB, memory.accels / MiB, memory.pictures / MiB, memory.targets / MiB, memory.rings / MiB);
                    // Driver usage includes the blocks. Adding them counts most allocations twice.
                    fprintf(bf, "vram_target_mib 8192\nvram_over_target %d\n",
                            std::max(peakDriverUsage, memory.localPeak) > (8ull << 30));
                    fclose(bf);
                }
                break;
            }
        }

        // ---- hud in the title bar -----------------------------------------
        // Sanity readout: this must never drop below the summed body radii.
        float nearestNpc = 99.0f;
        for (int i = 0; i < crowd.count(); ++i)
            nearestNpc = std::min(nearestNpc, lengthXZ(crowd.actor(i).pos() - cs.pos));

        fpsAcc += dt; fpsFrames++; fpsTimer += dt;
        if (fpsTimer > 0.25f) {
            float fps = fpsFrames / std::max(fpsAcc, 1e-5f);
            fpsShown = fps;
            // Four of the blocks below are 192 wide on their own, so this has to
            // be comfortably bigger than their sum: swprintf_s does not
            // truncate, it kills the process.
            wchar_t buf[2560];
            const int shownGait = hero.gaitUsed();
            const wchar_t* gaitName = (shownGait == 2) ? L"sprint"
                                    : (shownGait == 0 ? L"walk" : L"jog");
            wchar_t wname[64], wthr[64], carInfo[192];
            const Vehicle& veh = carplay.car();
            if (driving)
                swprintf_s(carInfo,
                    L"%hs %.0f km/h gear %d %.0f rpm %.1f bar drift %.0f deg skid %.2f",
                    carName(carplay.kind()), veh.speedKmh(), veh.out().gear,
                    veh.out().engineRpm, veh.out().boostBar,
                    veh.driftAngle() * RAD2DEG, veh.skid());
            else
                swprintf_s(carInfo, L"%hs parked (F to drive, V to swap)",
                           carName(carplay.kind()));

            // What is wrong with the car, in the order a driver would notice.
            wchar_t dmgInfo[256];
            {
                const VehicleDamage& dm = carplay.damage();
                int lost = 0, hanging = 0, glassOut = 0;
                int flats = 0, bent = 0, gone = 0, lamps = 0;
                for (int i = 0; i < PanelCount; ++i) {
                    if (dm.panel(i).state == PanelState::Detached) ++lost;
                    else if (dm.panel(i).state == PanelState::Hanging) ++hanging;
                }
                for (int i = 0; i < GlassCount; ++i) if (dm.glass(i).shattered) ++glassOut;
                for (int i = 0; i < WheelCount; ++i) {
                    if (dm.tyre(i).lost) { ++gone; continue; }
                    if (dm.tyre(i).inflation < 0.9f) ++flats;
                    if (std::fabs(dm.tyre(i).camber) > 0.02f) ++bent;
                }
                for (int i = 0; i < LampCount; ++i) if (!dm.lamp(i).broken) ++lamps;
                swprintf_s(dmgInfo,
                    L"damage %.0f%% (%.0f kJ) parts %d off %d loose  glass %d/%d"
                    L"  wheels %df %db %dx  lamps %d/%d  engine %.0f%%%s | %d debris %d loose (G repairs)",
                    dm.severity() * 100.0f, dm.totalEnergy() / 1000.0f, lost, hanging,
                    glassOut, (int)GlassCount, flats, bent, gone, lamps, (int)LampCount,
                    dm.engineHealth() * 100.0f,
                    dm.onFire() ? L" ON FIRE" : (dm.smokeRate() > 0.05f ? L" STEAM" : L""),
                    debris.moving(), loose.awake());
            }
            // The town: how many cars are on the network, how fast they are
            // actually moving, and how much of it is a pile up.
            wchar_t trafficInfo[192];
            if (kTrafficCars > 0)
                swprintf_s(trafficInfo,
                    L"traffic %d cars  %.0f km/h avg  %d stopped  %d wrecked",
                    traffic.count(), traffic.averageSpeed() * 3.6f,
                    traffic.stopped(), traffic.wrecks());
            else
                swprintf_s(trafficInfo, L"traffic off");
            wchar_t wildInfo[96];
            swprintf_s(wildInfo, L"wildlife %d  %d fleeing  %d flying  wanted %d",
                       wildlife.count(), wildlife.fleeing(), wildlife.flying(),
                       wanted.stars());
            wchar_t plantsInfo[80];
            swprintf_s(plantsInfo, L"plants %d  bend %.2f",
                       plants.count(), plants.maxBend());
            wchar_t taxiInfo[128];
            swprintf_s(taxiInfo, L"taxi %hs  $%.2f  $%d  %hs",
                       taxiPhaseName(taxi.phase()), taxi.meter(), fate.cash(),
                       taxi.prompt());
            wchar_t radioInfo[128];
            if (driving)
                swprintf_s(radioInfo, L"radio %hs  gain %.2f",
                           dash.prompt(), dash.musicGain());
            else
                swprintf_s(radioInfo, L"radio %hs (C/X in car)", dash.callsign());
            wchar_t streetInfo[96];
            if (beats.live())
                swprintf_s(streetInfo, L"street %hs", beats.prompt());
            else if (village.inPark(cs.pos))
                swprintf_s(streetInfo, L"%hs", village.parkName());
            else
                swprintf_s(streetInfo, L"%hs", village.districtName());
            wchar_t onlineInfo[96];
            swprintf_s(onlineInfo, L"%hs", online.status());
            wchar_t seaInfo[192], wswim[32];
            size_t n = 0;
            mbstowcs_s(&n, wswim, swimPhaseName(swimmer.phase()), _TRUNCATE);
            {
                const SwimState& sws = swimmer.state();
                swprintf_s(seaInfo,
                    L"sea Hs %.2f m (%.0f m/s) | %s depth %.2f m  air %.0f%%%s",
                    water.significantHeight(), water.seaState(), wswim,
                    swimmer.inWater() ? sws.waterDepth : 0.0f,
                    sws.breath * 100.0f, sws.panicking ? L"  OUT OF AIR" : L"");
            }
            mbstowcs_s(&n, wname, gun.spec().name.c_str(), _TRUNCATE);
            mbstowcs_s(&n, wthr, weatherName(weather.kind()), _TRUNCATE);

            // The body, and what is currently happening to it. Height and
            // weight are on the HUD because they are inputs to everything
            // above - not decoration.
            wchar_t vaultInfo[32] = L"";
            if (heroVault.active())
                swprintf_s(vaultInfo, L"  %hs", vaultKindName(heroVault.kind()));
            else if (vaultOffer.ok)
                swprintf_s(vaultInfo, L"  [%hs]", vaultKindName(vaultOffer.kind));
            else if (interiors.indoors())
                swprintf_s(vaultInfo, L"  %hs", interiors.name());
            wchar_t heatWord[40] = L"";
            {
                const char* tn = thermalStateName(heroHeat);
                if (tn[0] && std::strcmp(tn, "neutral") != 0)
                    swprintf_s(heatWord, L"  %hs", tn);
                if (fires.flameAt(hero.state().pos) > 0.15f)
                    wcscat_s(heatWord, L"  BURN");
            }
            wchar_t bodyInfo[256];
            swprintf_s(bodyInfo,
                L"%.2f m %.0f kg  %.1f C  hp %.0f%%  %s%s%s%s%s%s",
                heroBody.height, heroBody.mass, heroHeat.coreC(), heroHealth,
                unarmed ? L"FISTS (LMB punch, RMB guard, 0 = draw)" : L"armed (0 = fists)",
                hero.winded() ? L"  WINDED" : L"",
                jumper.airborne() ? (jumper.state().falling ? L"  FALL" : L"  JUMP") : L"",
                heroFall.staggering() ? L"  STAGGER"
                                      : (heroFall.active() ? L"  DOWN" : L""),
                vaultInfo, heatWord);
            swprintf_s(buf,
                L"person  %.0f fps | %.2f m/s %s  cad %.2f Hz  stride %.2f  contact %.2f | "
                L"%s %d/%d %s | %s  wet %.2f  snow %.2f  wind %.1f m/s  grip %.2f %hs | %d particles"
                L" | %d npc (%d down, %d reeling, %d fighting), nearest %.2f m, contacts %d"
                L" | %hs exp %.2fx (lum %+.2f EV)  %hs%hs  %dx msaa%hs  env %d"
                L" | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s",
                fps, cs.speed, gaitName, loco.cadence(), loco.stride(), loco.contactTravel(),
                wname, gun.roundsReady(), gun.reserve(),
                gun.isReloading() ? L"RELOAD" : L"",
                wthr, weather.wetness(), weather.snowCover(),
                length(weather.out().wind), hero.traction(),
                surfaceName(feetGround.feel.surface),
                weather.particleCount(),
                crowd.count(), crowd.down() + (heroFall.grounded() ? 1 : 0),
                crowd.staggering() + (heroFall.staggering() ? 1 : 0), crowd.fighting(),
                nearestNpc, crowd.contacts(),
                gfx.post().autoExposure ? "auto" : "manual", gfx.postfx().exposure(),
                gfx.postfx().meteredLogLum(),
                tonemapperName(gfx.post().tonemap), gfx.post().bloom ? " +bloom" : "",
                gfx.postfx().sampleCount(), gfx.post().taa ? " +taa" : "",
                gfx.ibl().rebuildCount(),
                bodyInfo, carInfo, dmgInfo, seaInfo, trafficInfo, plantsInfo, taxiInfo,
                radioInfo, streetInfo, onlineInfo);
            win.setTitle(buf);
            fpsAcc = 0.0f; fpsFrames = 0; fpsTimer = 0.0f;
        }
    }

    for (int i = 0; i < kBodyVariants; ++i) bodyMesh[i].release();
    for (ImportedPart& ip : imported) ip.mesh.release();
    wear.release();
    groundSurface.release();
    grassSurface.release();
    asphaltSurface.release();
    for (SurfaceTexture& s : wallSurface) s.release();
    brickSurface.release();
    brownstoneSurface.release(); paintedSurface.release(); awningSurface.release();
    castSurface.release(); terracottaSurface.release();
    for (SurfaceTexture* t : { &terrazzoSurface, &carpetSurface, &linoSurface, &roofingSurface, &facebrickSurface, &hexSurface, &sandSurface, &bedSurface }) t->release();
    screens.release();
    cityRender.release();
    houses.releaseGpu();
    streetProps.release();
    grass.release();
    green.release();
    terrain.releaseGpu();
    shopSigns.release();
    wayfinding.release();
    stoneSurface.release();
    pavingSurface.release();
    plasterSurface.release();
    leafSurface.release();
    barkSurface.release();
    windowSurface.release();
    doorSurface.release();
    concreteSurface.release();
    woodSurface.release();
    metalSurface.release();
    paintSurface.release();
    rubberSurface.release();
    groundMesh.release();
    lawnMesh.release();
    for (Turf& t : turf) t.mesh.release();
    pathMesh.release();
    water.releaseMeshes();
    plants.releaseMeshes();
    trees.release();
    boxMesh.release();
    for (Soldier& person : pedestrians) person.release();
    town.release();                         // first: its threads still cut clothes from these
    for (Wardrobe& w : streetWardrobes) w.release();
    for (Soldier& s : streetBodies) s.release();
    for (Wardrobe& w : wardrobes) w.release();
    for (Soldier& resident : residents) resident.release();
    for (HeadHair& h : heroHair) h.release();
    HeadHair::shutdownKit();
    gunBodyMesh.release();
    gunBarrelMesh.release();
    carplay.release();
    earOut.release();
    traffic.releaseMeshes();
    roads.releaseMeshes();
    streetFloor.release();
    wetGear.release();          // rain: people
    streetWater.release();
    carRain.release();                      // rain: cars
    gfx.setOverlay(nullptr, nullptr);
    overlay.view.release();
    devui.shutdown();
    nyScreens.release();
    curbRender.release();
    carStock.release();
    gfx.shutdown();
    win.destroy();
    // Under the launcher it is the launcher that starts the game again: it keeps
    // watching, and says what it said the first time (launcher/src-tauri/src/main.rs).
    if (!startAgain.empty() && hasFlag(L"-launched")) {
        std::string words, error;
        for (const wchar_t c : startAgain) words += (char)c;
        if (writeTextFile("restart.txt", words, error)) return 75;
    }
    if (!startAgain.empty()) {
        wchar_t self[MAX_PATH];
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        std::wstring line = L"\"" + std::wstring(self) + L"\" " + startAgain;
        STARTUPINFOW si{ sizeof(si) };
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(self, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }
    return 0;
}
