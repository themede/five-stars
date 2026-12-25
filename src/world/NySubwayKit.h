// NySubwayKit.h - what the files of the subway share: the shape of the lines,
// the plan of each station's ticket hall, and the few things tiled walls, stairs
// and enamel signs are made of. Nobody else includes it.
#pragma once
#include <vector>
#include "NySubway.h"

namespace pm { namespace nysub {
using S = NySkin;

// ================================ the lines ==================================
constexpr float kSpread = 2.2f;            // a track's centre from the middle of the line
constexpr float kShuttleTrack = 2.3f;      // the shuttle's one track
constexpr float kReach = 2.1f;             // from a track's centre to the tunnel's wall
constexpr float kClear = 4.45f;            // from the rails to a tunnel's ceiling
constexpr float kBed = 0.18f;              // the floor between the rails, below their tops
constexpr float kEdge = kCarWide + 0.10f;  // platform edge from a track's centre
constexpr float kSlabLow = -4.35f;         // underside of a ticket hall's floor
constexpr float kHallTop = -0.95f;         // its ceiling
constexpr float kBoxEnd = 3.4f;            // a station's walls go on this far past its platforms
constexpr float kLineEnd = 945.4f;
constexpr float kInner = 1.6f;             // the two middle tracks of four
constexpr float kInnerEnd = 704.6f;        // ... which stop at a bumper this far out
constexpr float kShaft = 22.6f;            // from a deep platform's end wall to the wall of the hall above
constexpr float kDeepWall = 6.7f;

struct Way {                               // a line's own axes in the world
    Vec3 o;
    bool ns;
    Vec3 p(float a, float y, float s) const { return ns ? Vec3(o.x + a, y, o.z + s) : Vec3(o.x + s, y, o.z + a); }
    Vec3 across() const { return ns ? Vec3(1, 0, 0) : Vec3(0, 0, 1); }
    Vec3 along() const { return ns ? Vec3(0, 0, 1) : Vec3(1, 0, 0); }
    NyRect rect(float a0, float s0, float a1, float s1) const {
        return ns ? NyRect{ o.x + a0, o.z + s0, o.x + a1, o.z + s1 } : NyRect{ o.x + s0, o.z + a0, o.x + s1, o.z + a1 };
    }
};
inline Way wayOf(int line) { const LineLook& l = lineOf(line); return { l.o, l.ns }; }
Way   hallWay(int station);                // a hall lies along its avenue, whatever runs below
float middle(int line, float s);           // the tunnel's centre, across
float spread(int line, float s);           // each track's centre from it; 0 for one track. Of four tracks, the outer
float railY(int line, float s);
inline float reach(int line, float s) { return spread(line, s) + kReach; }
struct Points { float s0, s1; bool inner; };
const std::vector<Points>& pointsOf(int line);
bool  innerTracks(int line, float s);
bool  atPoints(int line, float s, float margin, bool inner = false);
bool  inStation(int line, float s, float margin);
std::vector<int> onLine(int line);         // its stations, in order along it

struct Signal { int line; float s; int way; };
const std::vector<Signal>& signals();
Vec3 lens(const Signal& g, int aspect);    // 0 red, 1 yellow, 2 green
int  aspectOf(const Signal& g, double seconds);
float trackAt(int line, float s, int way, bool crossLeaving, bool inner = false);     // which side of the middle, -1 west to 1 east

// ============================= a station's plan ==============================
struct Rect2 { float a0, s0, a1, s1; };
// A stair from the hall to a platform. The hole in the hall's floor is `hole` long.
struct Flight {
    float a0, a1, top, yTop, yBot, run, hole;
    int   dir, rises;
    float foot() const { return top + (float)dir * run * (float)(rises - 1); }
    float s0() const { return std::fmin(top, foot()); }
    float s1() const { return std::fmax(top, foot()); }
};
struct Hall {
    bool  any = false;
    float s0 = 0, s1 = 0, half = 0;        // inner faces of its walls
    float gate0 = -1e9f, gate1 = 1e9f;     // the turnstiles south and north of the paid part
    std::vector<Flight> flights;
};
Hall hallOf(int station);
// A platform: its floor, and the edges trains stand at (bit 1 the a0 side, 2 the a1 side).
struct Platform { Rect2 r; int edges; };
std::vector<Platform> platformsOf(int station);
Rect2 boxOf(int station);                  // the inside of a station, wall to wall
// A passage through a station's end wall, to a stair behind it.
struct Behind { bool any = false; int end = 0; float a0 = 0, a1 = 0; bool both = false; };
Behind behindOf(int station);
Vec3 vaultAt(int station, float t, float s);   // on the deep station's vault, t from 0 west to 1 east
struct Look { Vec3 tile, band, accent, base, steel, floor, ceiling; };
const Look& lookOf(int station);

// ================================= the kit ===================================
// Shell: walls and vaults, so that no gap of daylight stands at the end of a
// tunnel. Base: what reads along a platform. Fine: across one. Close: at arm's length.
enum Layer : int { Shell = 0, Base, Fine, Close };
enum Face : int { A0 = 1, A1 = 2, S0 = 4, S1 = 8, Top = 16, Low = 32, Round = 15, Stands = 31, Hangs = 47, Whole = 63 };
struct Gap { float u0, u1, y0, y1; };

struct Wall {
    bool  along;                           // runs along s, at `at`..`at + thick` across; or the other way
    float at, thick, u0, u1, y0, y1;
    Vec3  low, high;                       // colour of the face at `at`, and of the other
    int   faces = 3;                       // 1 the low one, 2 the high one
    S     skin = S::Plaster;
    std::vector<Gap> gaps;
    bool  solid = true;
    bool  shell = true;                     // part of the shell
    Layer layer() const { return shell ? Shell : Base; }
};

class Kit {
public:
    explicit Kit(NyDetail& d) : out(d), m_layer{ NyPatches(88.0f, 240.0f), NyPatches(60.0f, 110.0f), NyPatches(20.0f, 35.0f), NyPatches(9.0f, 14.0f) } {}
    void finish() { for (NyPatches& p : m_layer) p.into(out); }
    SimpleMeshData& mesh(Layer l, S s, const Vec3& at) { return m_layer[l].at(at).of(s); }
    SimpleMeshData& glow(Layer l, const Vec3& at) { return m_layer[l].at(at).glow; }

    // A box between two corners, only the faces asked for.
    void box(Layer l, S s, const Way& w, float a0, float y0, float s0, float a1, float y1, float s1, const Vec3& col, int faces = Whole);
    void solid(const Way& w, float a0, float y0, float s0, float a1, float y1, float s1, Surface k = Surface::Stone);
    void wall(const Way& w, const Wall& q);
    // A floor or a roof with holes; `faces` of Top and Low.
    void deck(const Way& w, const Rect2& r, float y0, float y1, const std::vector<Rect2>& holes, const Vec3& top, const Vec3& low, int faces, S skin = S::Pavement, bool solid = true);
    void lamp(const Vec3& p, const Vec3& col, float power, float range) { out.lamps.push_back({ p, col, power, range, 82.0f, 12.0f }); }
    void room(const Way& w, const Rect2& r, float y0, float y1, float ambient, float muffle, const char* name);
    void place(NyUse use, const Vec3& p, float yaw, const char* name, float radius = 1.2f, int id = 0);
    NyDetail& out;
private:
    NyPatches m_layer[4];
};

// An enclosed room by its inside: floor, ceiling and four walls 0.3 m thick, the
// openings of each in the order A0, A1, S0, S1. `bare`: walls somebody else stops people at.
struct Chamber { Rect2 r; float y0, y1; Vec3 wall, floor, ceiling; std::vector<Gap> gaps[4]; int walls = Round, bare = 0; bool lid = true, base = true; S skin = S::Plaster; };
void chamber(Kit& k, const Way& w, const Chamber& c);

// A flat place to draw on: x to the reader's right, y up, z towards the reader.
struct Panel {
    Vec3 o, r, n;
    Vec3 at(float x, float y, float z = 0.0f) const { return o + r * x + Vec3(0, y, 0) + n * z; }
    static Panel facing(const Vec3& o, const Vec3& n) { return { o, cross(Vec3(0, 1, 0), -n), n }; }
    Panel moved(float x, float y, float z = 0.0f) const { return { at(x, y, z), r, n }; }
    Panel back(float thick) const { return { o - n * thick, -r, -n }; }
};
// On the face of a wall: `along` as in Wall, `side` the way the face looks.
Panel panelOn(const Way& w, bool along, float at, int side, float u, float y);
void plate(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float z, const Vec3& col);
void board(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float z0, float z1, const Vec3& col);   // with its edges
void frame(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float wide, float z, const Vec3& col);
void disc(SimpleMeshData& m, const Panel& p, float x, float y, float r, float z, const Vec3& col, int sides = 14);
void line(SimpleMeshData& m, const Panel& p, float x0, float y0, float x1, float y1, float half, float z, const Vec3& col);
// Lettering centred on (x, y): strokes of paint, or a mosaic of little tiles.
float wordWide(const char* text, float high);
void  paintWord(SimpleMeshData& m, const Panel& p, const char* text, float x, float y, float high, float z, const Vec3& col, float weight = 0.62f);
void  tileWord(SimpleMeshData& m, const Panel& p, const char* text, float x, float y, float high, float z, const Vec3& col);
void  bullet(SimpleMeshData& m, const Panel& p, int service, float x, float y, float r, float z);
void  arrow(SimpleMeshData& m, const Panel& p, float x, float y, float size, int dir, float z, const Vec3& col);     // 0 right, 1 up, 2 left, 3 down

// A bar with a square section, a to b, open ended.
void bar(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col);
// The steps of a stair as solids and as treads; the sides are somebody else's.
// Above `bridge` a step is one with that of the stair on the other side of the line.
struct Steps { Vec3 tread, riser, nose; S skin; bool moving; };
void stepsDown(Kit& k, const Way& w, const Flight& f, const Steps& look, float solidLow, float bridge = 1e9f);
void handrail(Kit& k, const Way& w, const Flight& f, float a, const Vec3& col);
// Uprights and two rails, a to b at the foot; stops people too when `solid`.
void railing(Kit& k, const Vec3& a, const Vec3& b, float high, float every, const Vec3& col, bool solid);

// ================================ things =====================================
void nameTablet(Kit& k, const Panel& p, const char* name, const Look& l);          // mosaic, centred
void nameBoard(Kit& k, const Panel& p, const char* name, int service, float wide); // enamel, centred
void hangingSign(Kit& k, const Panel& p, const char* text, int way, int marks, float ceiling);      // marks: a bit for each service
int  marksOf(const Station& t);            // the services that stop there, of its own line
void poster(Kit& k, const Panel& p, int kind);                                    // 1.0 x 1.5 m, foot at y = 0
void systemMap(Kit& k, const Panel& p, int here);                                 // 1.5 x 1.7 m, foot at y = 0
void bench(Kit& k, const Vec3& at, const Vec3& out, const Vec3& col, bool seat);
void litterBin(Kit& k, const Vec3& at, const Vec3& col);
void tubeLight(Kit& k, const Vec3& at, const Vec3& along, float half, const Vec3& col);
void lantern(Kit& k, const Vec3& at, const Vec3& col, float r);                    // a globe on a short arm from above
void rubble(Kit& k, const Vec3& at, float r, uint32_t seed);
void phone(Kit& k, const Panel& p);
void machine(Kit& k, const Panel& p, const char* text, const Vec3& col);           // 0.9 x 1.9 m, stands out 0.7

void layLine(Kit& k, int line);                    // track, tunnels, signals and the rooms off them
void layStation(Kit& k, int station);
void layVault(Kit& k, int station);                // the shell of the deep one, in place of a flat ceiling
void layHall(Kit& k, int station);
void layStair(Kit& k, const Stair& q);
std::vector<Gap> hallDoors(int station, int side); // openings in a hall's side walls: to other lines
void layDeep(Kit& k, int station);                 // NyUnderDeep.cpp: a platform far down, and the way to it
void layBehind(Kit& k);                            // NyUnderBehind.cpp: the shed and the signal room
struct SignalRoom { bool any = false; int station = 0; Rect2 r{}; float door0 = 0, door1 = 0; };        // west of its hall, in the hall's own axes
SignalRoom signalRoom();
struct Parked { Vec3 pos; float yaw; int line; };  // cars that go nowhere
const std::vector<Parked>& parked();
const std::vector<NyRect>& behindGround();
bool shedOpening(int line, float s);               // is the tunnel's +a wall the shed's here?
void layTransfer(Kit& k);                          // from the hall under 20th Street to the shuttle

namespace ink {
const Vec3 white(.72f, .72f, .69f), black(.022f, .022f, .025f), steel(.36f, .37f, .38f), dark(.06f, .06f, .062f), rust(.20f, .10f, .055f);
const Vec3 rail(.44f, .43f, .42f), concrete(.34f, .335f, .32f), soot(.13f, .125f, .118f), grime(.20f, .19f, .175f);
const Vec3 yellow(.72f, .50f, .04f), red(.50f, .05f, .035f), green(.04f, .26f, .11f), wood(.33f, .20f, .10f), brass(.55f, .40f, .15f);
const Vec3 lineCol(.03f, .30f, .20f), shuttleCol(.26f, .27f, .29f);
const Vec3 tube(.90f, .95f, .92f), warm(1.0f, .78f, .50f), amber(1.0f, .60f, .25f), blue(.12f, .28f, 1.0f);
}
inline float hash01(uint32_t n) { n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; n *= 0x45D9F3Bu; n ^= n >> 16; return (float)(n & 0xFFFFu) / 65536.0f; }

}} // namespace pm::nysub
