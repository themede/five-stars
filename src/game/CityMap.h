// =============================================================================
//  CityMap.h - the map that fills the screen.
//
//  The minimap answers "what is about to arrive from the left". This one answers
//  "where is the bridge, and how do I get there": the whole district, dragged and
//  zoomed, with the roads drawn by what they are and a marker the player drops.
//  From the marker comes a route, along the same lanes the traffic drives - the
//  right way up a one-way ramp, never across the median - and the minimap draws
//  the same route, so the big map can be put away again.
//
//  The state and the route are here and know nothing about pixels on a card;
//  CityMapDraw.cpp paints them through DevUI.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"
#include "RouteDriver.h"

namespace pm {

class RoadNet;
class DevUI;

enum class MapAreaKind : int { Land = 0, Block, Tall, Park, Water, Rock, Yard, Path };
struct MapArea { float x0, z0, x1, z1; MapAreaKind kind; };
// rank 0: a neighbourhood, always there. 1: a landmark. 2: only close up.
// `weight` settles who is named first where there is no room for all: the higher the
// house, as a rule.
struct MapName { std::string text; Vec3 pos; int rank = 0; float weight = 0; };
struct MapPlace { std::string text; Vec3 pos; char glyph = '*'; };

struct MapInput {
    float screenW = 1280, screenH = 720;
    float mouseX = -1, mouseY = -1;
    bool  mouseDown = false, mouseClicked = false;
    bool  turnDown = false;              // held: the mouse turns and tilts the model
    bool  north = false;                 // north up again
    float wheel = 0.0f;
    float panX = 0.0f, panY = 0.0f;      // keys, -1..1, + right and up
    float zoomKeys = 0.0f;               // -1..1
    bool  centre = false;                // back to the player
    bool  clearMarker = false;
    float dt = 1.0f / 60.0f;
};

// Where the model of the city is seen from. `centre` is the ground in the middle of
// the screen.
struct MapCamera { Vec3 eye, centre, fwd, right, up; float fov = 0.6f, distance = 500.0f; };

class CityMap {
public:
    // The model instead of the drawing: CityMapView paints it and draw() adds the
    // names and signs. Everything below works the same in both.
    void setModel(bool on) { m_model = on; }
    bool model() const { return m_model; }
    MapCamera camera() const;
    // The height of the street at a point. 0 until the city has hills.
    float (*ground)(float x, float z) = nullptr;
    void setRoads(const RoadNet* net);
    void setBounds(float x0, float z0, float x1, float z1);
    void addArea(const MapArea& a) { m_areas.push_back(a); }
    void addName(const MapName& n);              // kept by rank, then by weight
    void addPlace(const MapPlace& p) { m_places.push_back(p); }
    void setToday(std::vector<MapPlace> all) { m_today = std::move(all); }        // what is on in the streets now
    void clear();

    bool isOpen() const { return m_open; }
    void open(const Vec3& at);
    void close() { m_open = false; m_drag = false; }
    // Straight to a view of the model, for pictures.
    void look(const Vec3& at, float zoom, float yaw, float pitch);

    // Drag to pan, wheel to zoom about the cursor, a click that did not drag sets
    // the marker. True when the marker changed.
    bool update(const MapInput& in, const Vec3& player);

    // Pixels from the top left. North is up on the drawing; the model turns. What is
    // behind the eye lands far off the screen.
    void  toScreen(const Vec3& w, float& x, float& y) const;
    Vec3  toWorld(float x, float y) const;
    float pixelsPerMetre() const { return m_zoom; }
    const Vec3& centre() const { return m_centre; }

    bool hasMarker() const { return m_marked; }
    const Vec3& marker() const { return m_marker; }
    void setMarker(const Vec3& p);
    void dropMarker();

    // The way there, following lanes. `heading` is which way the traveller faces;
    // `driving` false walks: any road both ways, but not a highway. Rebuilt only
    // when the traveller has left it or the marker moved.
    void updateRoute(const Vec3& from, float heading, bool driving);
    const std::vector<Vec3>& route() const { return m_route; }
    float routeLength() const { return m_routeLen; }      // metres left
    // The next turn: metres to it, -1 left / +1 right / 0 straight on, and onto what.
    struct Turn { float distance = 0; int side = 0; const char* onto = nullptr; bool valid = false; };
    const Turn& nextTurn() const { return m_turn; }
    // Every turn still ahead: where, onto what, and a point a little way along it.
    struct Corner { Vec3 pos, after; int side; const char* onto; };
    const std::vector<Corner>& corners() const { return m_corners; }

    // The search itself: links as link*2+dir, in order. `turnBack` is what turning
    // round in the road counts for, in seconds; `endDir` 0 or 1 asks to arrive that
    // way along the last link, on that side of the road.
    bool findPath(const Vec3& from, float heading, bool driving, const Vec3& to,
                  std::vector<int>& ways, float& startS, float& endS, float turnBack = 12.0f, int endDir = -1) const;

    void draw(DevUI& ui, float w, float h, const Vec3& player, float yaw, const Vec3& car, bool driving) const;

    const RoadNet* roads() const { return m_roads; }
    const std::vector<MapArea>& areas() const { return m_areas; }   // the minimap draws the same ground

    // The same way as a driver takes it: down the middle of the kerb side lane,
    // cut off where the junctions begin, with the limit at each point.
    std::vector<RoutePoint> driveLine(const std::vector<int>& ways, float startS, float endS) const;

private:
    void clampView();
    float groundAt(float x, float z) const { return ground ? ground(x, z) : 0.0f; }
    float groundAt(const Vec3& p) const { return groundAt(p.x, p.z); }
    float nearest() const { return m_model ? 9.0f : 6.0f; }      // pixels a metre, closest
    void build(const Vec3& from, float heading, bool driving);

    const RoadNet* m_roads = nullptr;
    std::vector<MapArea>  m_areas;
    std::vector<MapName>  m_names;
    std::vector<MapPlace> m_places, m_today;
    std::vector<std::vector<int>> m_leaving;       // node -> ways that start there
    float m_x0 = -200, m_z0 = -200, m_x1 = 200, m_z1 = 200;
    float m_w = 1280, m_h = 720;
    Vec3  m_centre;
    float m_zoom = 0.6f, m_zoomTo = 0.6f;
    bool  m_model = false, m_flying = false, m_turning = false;
    float m_yaw = 0.0f, m_yawTo = 0.0f, m_pitch = 0.95f, m_pitchTo = 0.95f;
    float m_turnX = 0, m_turnY = 0;
    float m_anchorX = 0, m_anchorY = 0;
    Vec3  m_anchor;
    bool  m_anchored = false;
    bool  m_open = false, m_drag = false;
    float m_lastX = 0, m_lastY = 0, m_dragged = 0;

    bool m_marked = false;
    Vec3 m_marker;
    std::vector<Vec3> m_route;
    struct Bend { float at; int side; int link; Vec3 pos, after; };  // metres from the start of m_full
    std::vector<Vec3> m_full;
    std::vector<Bend> m_bends;
    std::vector<Corner> m_corners;
    float m_fullLen = 0, m_routeLen = 0;
    bool  m_stale = true, m_builtDriving = false;
    float m_cooldown = 0;
    Turn  m_turn;
};

} // namespace pm
