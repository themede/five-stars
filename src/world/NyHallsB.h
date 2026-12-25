// =============================================================================
//  NyHallsB.h - the rooms inside the five buildings of NyLandmarksB.
//
//  The shells, their open doors and the solids of their outer walls are in
//  NyLandmarksB*.cpp; one NyHallsB<Name>*.cpp each fills them, over a kit of
//  joinery they share, NyHallsBKit.h. All of it is drawn only from near by.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {
namespace nyb {
void cathedralRooms(const NewYork& city, NyDetail& out);
void wedgeRooms(const NewYork& city, NyDetail& out);
void museumRooms(const NewYork& city, NyDetail& out);
void courthouseRooms(const NewYork& city, NyDetail& out);
void marketRooms(const NewYork& city, NyDetail& out);
}
} // namespace pm
