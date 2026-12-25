// =============================================================================
//  NyCivicThings.h - what the public buildings are furnished with.
//
//  Everything stands on a Face: x to the right of who looks at it, d out toward
//  him, y up from the floor under it. Things against a wall take the wall itself
//  (Works::wallOf); things that stand free take Works::stand. Each brings its own
//  solid when a body should not pass through it.
// =============================================================================
#pragma once
#include "NyCivicKit.h"

namespace pm { namespace nyciv {

// ------------------------------------------------------------ what F does ---
// Sitting at x, d of a face and looking the way it looks.
void sit(Works& w, const Face& f, float x, float d, const char* name);
// Standing d before a thing and looking at it.
void look(Works& w, const Face& f, float x, float d, const char* name);
void serve(Works& w, const Face& f, float x, float d, NyUse use, int id, const char* name);
inline Face shifted(const Face& f, float x, float d = 0, float y = 0) { Face g = f; g.o = f.at(x, y, d); return g; }
inline Face turnedBack(const Face& f) { return { f.o, f.r * -1.0f, f.n * -1.0f, f.len }; }

// ------------------------------------------------------------------ office ---
enum class Desk { Clerk, Boss, Steel };
void desk(Works& w, const Face& f, float wide, Desk kind, bool screen);        // its front (the visitor's side) at d = 0
void deskChair(Works& w, const Face& f, const Vec3& col);
void cabinets(Works& w, const Face& f, float x0, int n, const Vec3& col);
void lockers(Works& w, const Face& f, float x0, int n, const Vec3& col, float high = 1.9f);
void board(Works& w, const Face& f, float cx, float y, float wide, float high, bool strings);
void papers(Mesh& m, const Face& f, float x, float y, float d, int n, uint32_t seed);
void bench(Works& w, const Face& f, float x0, float x1, const Vec3& wood, bool back);
void sofa(Works& w, const Face& f, float wide, const Vec3& col);
void rug(Works& w, float u0, float u1, float v0, float v1, float y, const Vec3& field, const Vec3& border);
void ropeLine(Works& w, const std::vector<Vec3>& posts, const Vec3& rope);
void extinguisher(Works& w, const Face& f, float x);
void clockOn(Works& w, const Face& f, float x, float y, float r);
void signOver(Works& w, const Face& f, float cx, float y, float size, const char* t, const Vec3& plate, const Vec3& ink, bool lit = false);
void monitorOn(Works& w, const Face& f, float cx, float y, float wide, float d, int picture);   // a screen showing something
// A bill on a wall, its foot at y.
void bill(Works& w, const Face& f, float cx, float y, float wide, float high, uint32_t seed);
void bin(Works& w, const Face& f, const Vec3& col);
// A counter with its front at d = 0, going back: a plinth, panels, a top that oversails.
void buffet(Works& w, const Face& f, float x0, float x1, float high, float deep, K skin, const Vec3& body, const Vec3& top, int panels);
// A counter with panels, and glass or bars over it.
void guichet(Works& w, const Face& f, float x0, float x1, int places, const Vec3& wood, const Vec3& metal, const Vec3& top, float high = 2.35f);

// ------------------------------------------------------------------- water ---
void basin(Works& w, const Face& f, float x, bool mirror);
void toilet(Works& w, const Face& f, float x);
void stall(Works& w, const Face& f, float x0, int n, float wide, const Vec3& col);              // toilets with partitions
void bathtub(Works& w, const Face& f, float x0, float x1);
void shower(Works& w, const Face& f, float x);

// -------------------------------------------------------------------- beds ---
enum class Bed { Ward, Bunk, Hotel, Cot };
void bed(Works& w, const Face& f, Bed kind, const Vec3& blanket);              // its head on the wall at d = 0

// ------------------------------------------------------------------- cloth ---
// A curtain in folds from x0 to x1: seen from both sides when it says so.
void curtain(Mesh& m, const Face& f, float x0, float x1, float y0, float y1, float d, float fold, float pitch, const Vec3& col, bool both = false);
void swag(Mesh& m, const Face& f, float x0, float x1, float y, float drop, int loops, float d, const Vec3& col, const Vec3& fringe);
void rail(Works& w, const Face& f, float x0, float x1, int hung, uint32_t seed);                // clothes on a rail

// ----------------------------------------------------------------- hospital ---
void drip(Works& w, const Face& f, float x, float d);
void vitals(Works& w, const Face& f, float x, float d);                        // the screen on its pole
void trolley(Works& w, const Face& f, const Vec3& col, int load);
void wheelchair(Works& w, const Face& f);
void theatreLamp(Works& w, const Vec3& from, float drop);
void operatingTable(Works& w, const Face& f);

// ------------------------------------------------------------- an audience ---
void tipSeats(Works& w, const Face& f, float x0, float x1, const Vec3& cloth, const Vec3& wood, bool up);   // one row, facing d
void pewRow(Works& w, const Face& f, float x0, float x1, const Vec3& wood);
void spotlight(Works& w, const Vec3& at, const Vec3& to, const Vec3& light, float size = 1.0f);
void piano(Works& w, const Face& f, bool grand);
void drums(Works& w, const Face& f, const Vec3& shell);
void doubleBass(Works& w, const Face& f);
void saxophone(Works& w, const Face& f);
void microphone(Works& w, const Face& f, float high);
void cloche(Works& w, const Face& f, float r, const Vec3& cloth, int chairs, const Vec3& wood, bool candle);  // a laid round table and its chairs

// ------------------------------------------------------------------- school ---
void pupilDesk(Works& w, const Face& f, uint32_t seed);
void blackboard(Works& w, const Face& f, float cx, float wide, int lesson);
void terrestrial(Works& w, const Face& f, float y, float r);                   // a globe
void hoop(Works& w, const Face& f, float cx);
void wallBars(Works& w, const Face& f, float x0, float x1);

// ------------------------------------------------------------------ on wheels ---
enum class Wheels { Patrol, Ambulance, Engine };
void vehicle(Works& w, const Face& f, Wheels kind);                            // its nose at d = 0, going back

// A crate, a sack, a stack of parcels.
void parcels(Works& w, const Face& f, float x0, float x1, float deep, float high, uint32_t seed);
void sack(Works& w, const Face& f, float x, float d, float r, const Vec3& col, const char* mark = nullptr);

} } // namespace pm::nyciv
