// =============================================================================
//  CityRides.h - the player aboard what moves by itself in New York: the ferry,
//  the excursion boat, the helicopter, the carousel, the swings.
//
//  Where each of them is at a moment is a function of the time (NyPlayWays.h), so
//  a ride is only which one, and where in it. On the two boats one walks about:
//  the place is kept in the boat's own space, on one of its decks, and the rails
//  and deckhouses are walls there. See TrainRide.h for the same idea on rails.
//
//      find()    something to get on within reach of the feet
//      where()   the feet this moment; seat() the hips, for those who sit
//      walk()    a step along the deck, given as a velocity in the world
//      climb()   the companionway: to the deck above, or down again
//      leave()   off, when there is something to step off to
// =============================================================================
#pragma once
#include "../world/NyPlayWays.h"

namespace pm {

struct CityRide {
    enum class Kind : int { None = 0, Ferry, Tour, Copter, Carousel, Swing };

    Kind  kind = Kind::None;
    int   index = 0;                             // which ferry, which horse, which swing
    int   deck = 0;
    Vec3  local;                                 // in the craft's space, x and z; the height is the deck's
    float face = 0.0f;                           // the way the walker looks, against the craft's bow

    bool aboard() const { return kind != Kind::None; }
    bool walks() const { return kind == Kind::Ferry || kind == Kind::Tour; }

    static bool find(double t, const Vec3& feet, CityRide& r);
    // What F would do there: "F  board the ferry". False: nothing here.
    static bool offer(double t, const Vec3& feet, char* out, int n);

    Vec3  where(double t) const;
    Vec3  seat(double t) const;
    float yaw(double t) const;                   // of the body
    float carrier(double t) const;               // of what carries it: the view turns with this
    void  walk(double t, float dt, const Vec3& velocity);
    bool  climb(double t);
    bool  leave(double t, Vec3& feet);           // `feet` where one stands then; false: not here, not now
    void  other(double t);                       // the next horse, or the next swing, while it stands
    void  line(double t, char* out, int n) const;

    // The deck under a place, for a test and for a shadow: false over the side or in a wall.
    static bool stands(Kind k, int deck, float x, float z, float& y);
    static int  decks(Kind k);

private:
    nyplay::Craft craft(double t) const;
    Vec3 spot() const;
};

} // namespace pm
