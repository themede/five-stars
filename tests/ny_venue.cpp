// The twenty venues (NyVenue). As for the public buildings (ny_civic): a flood of steps
// starts on the pavement and has to get into every room and out again; nothing may stand
// in a neighbour; every room and front has a camera spot; and the people of NyVenueSpots.h
// are where the buildings say, on a floor one can walk to.
//   build_ny/venues/ny_venue.exe                 all of it, no pictures
//   build_ny/venues/ny_venue.exe <0..19> [p]     one venue only, spots listed; p: a picture from each
//   build_ny/venues/ny_venue.exe <0..19> u v y  u v y  fov file.bmp [seconds]    one more picture, in the plan of the venue
//   build_ny/venues/ny_venue.exe spots           writes src/world/NyVenueSpots.h anew from the buildings
// It needs every other part of the district as well: see NyParts.cpp.
#include "ny_walk.h"
#include "../src/world/NyVenue.h"
#include "../src/world/NyVenueParts.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
using namespace pm;

namespace {
const char* const kNames[(int)NyVenue::Count] = { "store", "grocer", "lanes", "club", "comedy", "dimsum", "books", "gallery", "boxing", "wash", "garage", "roofbar", "brewery", "hammam", "auction",
                                               "radio", "press", "flowers", "pets", "rink" };
const size_t kRooms[(int)NyVenue::Count] = { 5, 3, 3, 4, 4, 3, 2, 5, 4, 2, 4, 2, 4, 5, 3, 5, 4, 2, 2, 3 };

// Where to stand for a look at each room: u, v, y of the eye, then of the target.
struct Spot { NyVenue building; const char* tag; Vec3 eye, to; float fov = 78; };
const Spot kSpots[] = {
    { NyVenue::Store, "front", { 12, -17, 1.7f }, { 15.5f, 1, 6.2f }, 74 },
    { NyVenue::Store, "scent", { 11.5f, 2.6f, 1.82f }, { 17, 14, 3.2f }, 84 },
    { NyVenue::Store, "ground_back", { 3.8f, 28.6f, 1.82f }, { 20, 12, 1.6f }, 84 },
    { NyVenue::Store, "escalator", { 12.4f, 7.9f, 1.82f }, { 16.2f, 16, 2.8f }, 84 },
    { NyVenue::Store, "clothes", { 3.0f, 2.2f, 6.42f }, { 20, 18, 5.6f }, 84 },
    { NyVenue::Store, "shoes", { 21.4f, 19.8f, 6.42f }, { 30, 27, 5.6f }, 84 },
    { NyVenue::Store, "fitting", { 18.0f, 32.4f, 6.42f }, { 8, 36.5f, 5.6f }, 84 },
    { NyVenue::Store, "toys", { 9.6f, 13.4f, 11.02f }, { 4, 3, 10.2f }, 84 },
    { NyVenue::Store, "rooms", { 20.8f, 14.6f, 11.02f }, { 30, 20, 10.3f }, 84 },
    { NyVenue::Store, "tea", { 23.6f, 32.0f, 11.02f }, { 8, 36, 10.0f }, 84 },
    { NyVenue::Store, "goods_in", { 27.0f, 32.0f, 1.82f }, { 8, 36, 1.2f }, 84 },
    { NyVenue::Grocer, "front", { 9, -13, 1.7f }, { 13, 1, 3.6f }, 78 },
    { NyVenue::Grocer, "fruit", { 7.2f, 2.0f, 1.82f }, { 2, 11, 1.0f }, 84 },
    { NyVenue::Grocer, "tills", { 14.6f, 9.0f, 1.82f }, { 9, 2, 1.3f }, 84 },
    { NyVenue::Grocer, "aisle", { 10.1f, 9.4f, 1.82f }, { 11, 26, 1.6f }, 80 },
    { NyVenue::Grocer, "butcher", { 5.6f, 24.4f, 1.82f }, { 13, 29, 1.6f }, 84 },
    { NyVenue::Grocer, "bakery", { 5.0f, 23.8f, 1.82f }, { 1, 17, 1.4f }, 84 },
    { NyVenue::Grocer, "cold", { 20.4f, 9.4f, 1.82f }, { 25, 20, 1.4f }, 84 },
    { NyVenue::Grocer, "stores", { 12.6f, 36.0f, 1.82f }, { 3, 33, 1.5f }, 84 },
    { NyVenue::Grocer, "cold_store", { 23.6f, 30.4f, 1.82f }, { 16, 37, 1.6f }, 84 },
    { NyVenue::Lanes, "front", { 3.5f, -13, 1.7f }, { 7, 1, 4.0f }, 70 },
    { NyVenue::Lanes, "foyer", { 6.5f, 1.4f, 1.82f }, { 3, 9, 1.4f }, 88 },
    { NyVenue::Lanes, "bar", { 5.0f, 7.0f, 1.82f }, { 12, 2, 1.4f }, 84 },
    { NyVenue::Lanes, "hall", { 7.0f, 8.6f, 1.82f }, { 7, 34, 1.6f }, 84 },
    { NyVenue::Lanes, "pins", { 7.8f, 24.0f, 1.85f }, { 8.0f, 35, .6f }, 60 },
    { NyVenue::Lanes, "arcade", { 6.6f, 11.6f, 1.82f }, { 1, 8.4f, 1.2f }, 84 },
    { NyVenue::Lanes, "machines", { 11.6f, 38.8f, 1.82f }, { 2, 38, 1.2f }, 84 },
    { NyVenue::NightClub, "front", { 14, -14, 1.7f }, { 14, 1, 4.6f }, 78 },
    { NyVenue::NightClub, "lobby", { 5.2f, 1.6f, 1.82f }, { 2, 8, 1.4f }, 88 },
    { NyVenue::NightClub, "floor", { 24.4f, 6.4f, 1.82f }, { 15, 17, 1.8f }, 84 },
    { NyVenue::NightClub, "gallery", { 11.0f, 4.0f, 5.42f }, { 19, 14, 2.2f }, 84 },
    { NyVenue::NightClub, "bar", { 24.6f, 16.8f, 1.82f }, { 31, 11, 1.8f }, 84 },
    { NyVenue::NightClub, "alcoves", { 21.6f, 6.4f, 1.82f }, { 16, 1, 1.4f }, 84 },
    { NyVenue::NightClub, "booth", { 17.0f, 21.0f, 2.62f }, { 19, 8, 1.6f }, 84 },
    { NyVenue::NightClub, "coats", { 7.2f, 8.3f, 1.82f }, { 1, 11, 1.4f }, 84 },
    { NyVenue::NightClub, "powder", { 6.6f, 14.0f, 1.82f }, { 1.5f, 20, 1.4f }, 84 },
    { NyVenue::Comedy, "front", { 3.0f, -13, 1.7f }, { 6, 1, 4.4f }, 70 },
    { NyVenue::Comedy, "office", { 5.8f, 1.6f, 1.82f }, { 2, 8, 1.5f }, 88 },
    { NyVenue::Comedy, "stair", { 9.4f, 1.6f, 1.82f }, { 9.4f, 12, -2.4f }, 84 },
    { NyVenue::Comedy, "cellar", { 9.8f, 13.0f, -2.43f }, { 5, 27, -2.6f }, 84 },
    { NyVenue::Comedy, "stage", { 6.6f, 21.2f, -2.43f }, { 6, 29, -2.5f }, 74 },
    { NyVenue::Comedy, "from_stage", { 7.4f, 28.6f, -2.07f }, { 4, 14, -2.6f }, 88 },
    { NyVenue::Comedy, "green", { 5.6f, 11.4f, -2.43f }, { 2, 5, -2.8f }, 88 },
    { NyVenue::DimSum, "front", { 6, -13, 1.7f }, { 9, 1, 4.6f }, 74 },
    { NyVenue::DimSum, "hall", { 9.0f, 2.4f, 1.82f }, { 8.6f, 20, 2.2f }, 88 },
    { NyVenue::DimSum, "tanks", { 4.6f, 7.2f, 1.82f }, { .5f, 3.8f, 1.4f }, 80 },
    { NyVenue::DimSum, "table", { 10.6f, 10.8f, 1.82f }, { 8.0f, 13.6f, .6f }, 70 },
    { NyVenue::DimSum, "dragons", { 8.6f, 14.9f, 1.82f }, { 8.6f, 21, 3.0f }, 90 },
    { NyVenue::DimSum, "desk", { 8.6f, 3.6f, 1.82f }, { 4.6f, 2.4f, 1.3f }, 74 },
    { NyVenue::DimSum, "kitchen", { 10.4f, 22.4f, 1.82f }, { 3, 28, 1.2f }, 84 },
    { NyVenue::DimSum, "jade", { 15.8f, 22.2f, 1.82f }, { 13.4f, 28, 1.3f }, 84 },
    { NyVenue::Books, "front", { 1.5f, -12, 1.7f }, { 5, 1, 4.2f }, 66 },
    { NyVenue::Books, "counter", { 6.2f, 2.4f, 1.82f }, { 2, 6.5f, 1.3f }, 84 },
    { NyVenue::Books, "stacks", { 4.5f, 7.0f, 1.82f }, { 4.6f, 20, 1.6f }, 84 },
    { NyVenue::Books, "clock", { 6.6f, 12.6f, 1.82f }, { 9, 10.2f, 1.6f }, 84 },
    { NyVenue::Books, "back", { 7.3f, 23.0f, 1.82f }, { 3, 18, 1.8f }, 84 },
    { NyVenue::Books, "upstairs", { 7.2f, 14.2f, 6.12f }, { 3, 6, 4.6f }, 88 },
    { NyVenue::Books, "chairs", { 2.4f, 6.8f, 6.12f }, { 7, 2, 5.2f }, 84 },
    { NyVenue::Books, "desk", { 6.6f, 24.6f, 6.12f }, { 8.6f, 20, 5.4f }, 84 },
    { NyVenue::Gallery, "front", { 1.5f, -13, 1.7f }, { 4.4f, 1, 4.6f }, 66 },
    { NyVenue::Gallery, "white", { 4.0f, 1.6f, 1.82f }, { 4.2f, 20, 1.9f }, 88 },
    { NyVenue::Gallery, "back", { 6.4f, 22.6f, 1.82f }, { 2, 10, 1.6f }, 84 },
    { NyVenue::Gallery, "store", { 4.2f, 36.0f, 1.82f }, { 6.5f, 27, 1.3f }, 84 },
    { NyVenue::Gallery, "loft", { 4.4f, 1.6f, 7.02f }, { 4.0f, 16, 6.4f }, 88 },
    { NyVenue::Gallery, "clay", { 2.6f, 22.8f, 7.02f }, { 6, 14, 6.3f }, 84 },
    { NyVenue::Gallery, "home", { 4.6f, 25.2f, 7.02f }, { 6.0f, 36, 6.0f }, 84 },
    { NyVenue::Gallery, "stair", { 1.2f, 24.9f, 1.82f }, { 1.8f, 30, 2.6f }, 88 },
    { NyVenue::Boxing, "front", { 3.5f, -13, 1.7f }, { 7.4f, 1, 3.8f }, 66 },
    { NyVenue::Boxing, "lobby", { 12.4f, 1.6f, 1.82f }, { 3, 4.4f, 1.6f }, 88 },
    { NyVenue::Boxing, "hall", { 6.7f, 6.2f, 1.82f }, { 7.4f, 18, 2.2f }, 90 },
    { NyVenue::Boxing, "bags", { 3.6f, 20.8f, 1.82f }, { 2.4f, 10, 1.9f }, 84 },
    { NyVenue::Boxing, "ring", { 6.0f, 15.0f, 2.72f }, { 9, 10, 2.2f }, 88 },
    { NyVenue::Boxing, "iron", { 11.6f, 19.0f, 1.82f }, { 5, 25, 2.2f }, 88 },
    { NyVenue::Boxing, "bench", { 9.2f, 7.4f, 1.82f }, { 13.2f, 10, 1.6f }, 88 },
    { NyVenue::Boxing, "lockers", { 1.8f, 27.2f, 1.82f }, { 6, 33, 1.2f }, 88 },
    { NyVenue::Boxing, "showers", { 9.4f, 30.4f, 1.82f }, { 13, 29.5f, 1.4f }, 88 },
    { NyVenue::Laundromat, "front", { 2.0f, -10, 1.7f }, { 4.6f, 1, 3.2f }, 66 },
    { NyVenue::Laundromat, "main", { 4.4f, 2.0f, 1.82f }, { 3.6f, 12, 1.2f }, 90 },
    { NyVenue::Laundromat, "washers", { 3.3f, 7.7f, 1.62f }, { .8f, 5.4f, .95f }, 78 },
    { NyVenue::Laundromat, "dryers", { 5.6f, 7.8f, 1.72f }, { 8.2f, 5.0f, 1.3f }, 84 },
    { NyVenue::Laundromat, "back", { 5.6f, 13.2f, 1.82f }, { 4.0f, 2, 1.4f }, 88 },
    { NyVenue::Laundromat, "press", { 7.9f, 18.2f, 1.82f }, { 2.6f, 15.6f, 1.5f }, 88 },
    { NyVenue::Garage, "front", { 8.0f, -16, 1.7f }, { 11.8f, 1, 3.8f }, 70 },
    { NyVenue::Garage, "shop", { 12.8f, 3.0f, 1.82f }, { 11, 22, 1.9f }, 90 },
    { NyVenue::Garage, "bench", { 17.6f, 10.2f, 1.82f }, { 22, 14, 1.4f }, 84 },
    { NyVenue::Garage, "hoist", { 16.6f, 22.6f, 1.82f }, { 11, 30, 1.6f }, 88 },
    { NyVenue::Garage, "weld", { 19.4f, 26.6f, 1.82f }, { 21, 30.0f, 1.0f }, 84 },
    { NyVenue::Garage, "dog", { 10.2f, 6.2f, 1.62f }, { 7.0f, 4.0f, .5f }, 70 },
    { NyVenue::Garage, "office", { 5.0f, 1.6f, 1.82f }, { 2, 6, 1.2f }, 88 },
    { NyVenue::Garage, "parts", { 5.0f, 8.2f, 1.82f }, { 2.2f, 17, 1.4f }, 88 },
    { NyVenue::Garage, "paint", { 5.0f, 29.6f, 1.82f }, { 2.6f, 21, 1.0f }, 88 },
    { NyVenue::RoofBar, "front", { 2.5f, -14, 1.7f }, { 5.6f, 1, 7.5f }, 76 },
    { NyVenue::RoofBar, "lobby", { 5.0f, 1.6f, 1.82f }, { 4.4f, 9, 1.8f }, 88 },
    { NyVenue::RoofBar, "lounge", { 9.4f, 15.6f, 25.67f }, { 3, 19, 25.2f }, 90 },
    { NyVenue::RoofBar, "terrace", { 5.2f, 13.4f, 25.67f }, { 5.2f, 2, 25.6f }, 92 },
    { NyVenue::RoofBar, "fire", { 7.6f, 2.8f, 25.67f }, { 3.4f, 8, 24.8f }, 86 },
    { NyVenue::RoofBar, "tank", { 2.8f, 2.6f, 25.67f }, { 6.4f, 15, 29.4f }, 86 },
    { NyVenue::RoofBar, "summer", { 4.4f, 7.6f, 25.67f }, { 9.0f, 10.8f, 25.2f }, 84 },
    { NyVenue::Brewery, "front", { 8.0f, -15, 1.7f }, { 12.6f, 1, 3.8f }, 74 },
    { NyVenue::Brewery, "taproom", { 1.6f, 1.6f, 1.82f }, { 16, 12, 2.2f }, 88 },
    { NyVenue::Brewery, "bar", { 15.4f, 7.6f, 1.82f }, { 18, 12.6f, 2.2f }, 90 },
    { NyVenue::Brewery, "coppers", { 13.6f, 14.4f, 1.82f }, { 5, 19.4f, 2.4f }, 90 },
    { NyVenue::Brewery, "mash", { 6.6f, 20.5f, 3.37f }, { 5.8f, 18, 1.9f }, 88 },
    { NyVenue::Brewery, "tanks", { 15.6f, 23.8f, 1.82f }, { 21, 16, 3.0f }, 86 },
    { NyVenue::Brewery, "line", { 17.0f, 33.8f, 1.82f }, { 8, 30.6f, 1.2f }, 86 },
    { NyVenue::Brewery, "wheel", { 7.2f, 32.6f, 1.72f }, { 9.6f, 30.4f, 1.4f }, 80 },
    { NyVenue::Brewery, "barrels", { 19.2f, 38.6f, 1.82f }, { 22, 30, 1.1f }, 86 },
    { NyVenue::Hammam, "front", { 5.0f, -15, 1.7f }, { 8.4f, 1, 4.8f }, 72 },
    { NyVenue::Hammam, "desk", { 7.6f, 1.6f, 1.82f }, { 2, 5, 1.6f }, 88 },
    { NyVenue::Hammam, "tea", { 10.2f, 5.6f, 1.82f }, { 16, 2, 1.3f }, 88 },
    { NyVenue::Hammam, "court", { 7.2f, 7.5f, 1.82f }, { 11, 13, 1.8f }, 92 },
    { NyVenue::Hammam, "fountain", { 11.2f, 12.6f, 1.82f }, { 3, 8.6f, 1.7f }, 88 },
    { NyVenue::Hammam, "hot", { 7.4f, 15.4f, 1.82f }, { 13, 23, 2.2f }, 92 },
    { NyVenue::Hammam, "dome", { 9.0f, 23.8f, 1.82f }, { 12.4f, 18.6f, 5.0f }, 92 },
    { NyVenue::Hammam, "plunge", { 5.2f, 15.4f, 1.82f }, { 2.4f, 24, 1.2f }, 88 },
    { NyVenue::Auction, "front", { 3.0f, -14, 1.7f }, { 6.0f, 1, 5.2f }, 72 },
    { NyVenue::Auction, "view", { 10.4f, 1.6f, 1.82f }, { 3, 6.6f, 1.4f }, 88 },
    { NyVenue::Auction, "chests", { 3.0f, 7.8f, 1.82f }, { 10, 3.6f, 1.8f }, 88 },
    { NyVenue::Auction, "sale", { 4.2f, 10.0f, 1.82f }, { 6, 19, 1.9f }, 86 },
    { NyVenue::Auction, "bidders", { 5.4f, 19.6f, 2.0f }, { 4.6f, 11, 1.2f }, 88 },
    { NyVenue::Auction, "lot", { 6.6f, 16.9f, 1.82f }, { 8.2f, 19.4f, 1.8f }, 84 },
    { NyVenue::Auction, "stores", { 3.0f, 22.0f, 1.82f }, { 9, 24.6f, 1.1f }, 88 },
    { NyVenue::Radio, "front", { 2.0f, -12, 1.7f }, { 5.6f, 1, 5.2f }, 80 },
    { NyVenue::Radio, "studio", { 4.6f, 5.6f, 1.82f }, { 8, 2, 1.1f }, 88 },
    { NyVenue::Radio, "control", { 3.4f, 10.2f, 1.82f }, { 7, 6.4f, 1.3f }, 88 },
    { NyVenue::Radio, "decks", { 8.0f, 9.0f, 1.82f }, { 4, 11, 1.2f }, 86 },
    { NyVenue::Radio, "live", { 3.4f, 11.8f, 1.82f }, { 8, 17, 1.2f }, 90 },
    { NyVenue::Radio, "tapes", { 3.4f, 19.0f, 1.82f }, { 7.4f, 21.6f, 1.5f }, 88 },
    { NyVenue::Radio, "mast", { 8.8f, 22.2f, 1.82f }, { 4, 25.4f, 1.6f }, 88 },
    { NyVenue::Radio, "passage", { 1.4f, 7.4f, 1.82f }, { 1.4f, 24, 1.7f }, 80 },
    { NyVenue::PressHall, "front", { 10.0f, -16, 1.7f }, { 15, 1, 5.6f }, 84 },
    { NyVenue::PressHall, "news", { 16.2f, 1.6f, 1.82f }, { 4, 10, 1.4f }, 88 },
    { NyVenue::PressHall, "editor", { 19.0f, 10.0f, 1.82f }, { 25, 4, 1.4f }, 86 },
    { NyVenue::PressHall, "press", { 24.0f, 13.0f, 1.82f }, { 8, 19, 2.6f }, 88 },
    { NyVenue::PressHall, "unit", { 10.6f, 14.8f, 1.82f }, { 14, 18.2f, 2.0f }, 88 },
    { NyVenue::PressHall, "gallery", { 9.6f, 20.4f, 4.02f }, { 25, 18.6f, 3.4f }, 84 },
    { NyVenue::PressHall, "chain", { 20.6f, 26.0f, 1.82f }, { 9, 30.6f, 3.0f }, 88 },
    { NyVenue::PressHall, "tables", { 4.0f, 33.6f, 1.82f }, { 12, 28, 2.4f }, 86 },
    { NyVenue::PressHall, "dispatch", { 17.0f, 36.6f, 1.82f }, { 5, 42, 1.2f }, 88 },
    { NyVenue::FlowerMarket, "front", { 8.0f, -15, 1.7f }, { 16, 1, 4.6f }, 80 },
    { NyVenue::FlowerMarket, "aisle", { 15.0f, 1.6f, 1.82f }, { 15, 12, 1.7f }, 90 },
    { NyVenue::FlowerMarket, "stall", { 5.6f, 7.4f, 1.82f }, { 9, 4.4f, 1.0f }, 84 },
    { NyVenue::FlowerMarket, "left", { 6.6f, 1.6f, 1.82f }, { 3, 14, 1.4f }, 88 },
    { NyVenue::FlowerMarket, "fountain", { 12.4f, 13.4f, 1.82f }, { 15.6f, 9, 1.4f }, 86 },
    { NyVenue::FlowerMarket, "desk", { 21.4f, 17.6f, 1.82f }, { 26, 19.4f, 1.2f }, 86 },
    { NyVenue::FlowerMarket, "cold", { 11.6f, 23.0f, 1.82f }, { 5, 28.6f, 1.2f }, 88 },
    { NyVenue::FlowerMarket, "wreaths", { 18.6f, 23.2f, 1.82f }, { 24, 28.0f, 1.2f }, 88 },
    { NyVenue::PetShop, "front", { 2.6f, -12, 1.7f }, { 5.8f, 1, 4.6f }, 76 },
    { NyVenue::PetShop, "shop", { 9.4f, 1.3f, 1.82f }, { 3, 8, 1.2f }, 90 },
    { NyVenue::PetShop, "pen", { 4.6f, 3.4f, 1.62f }, { 2.3f, 1.5f, .7f }, 80 },
    { NyVenue::PetShop, "wheels", { 7.8f, 5.9f, 1.62f }, { 10.4f, 4.2f, 1.0f }, 76 },
    { NyVenue::PetShop, "parrot", { 5.7f, 8.6f, 1.72f }, { 7.2f, 7.3f, 1.65f }, 66 },
    { NyVenue::PetShop, "fish", { 7.8f, 10.4f, 1.82f }, { 2.4f, 14.6f, 1.4f }, 88 },
    { NyVenue::PetShop, "parlour", { 5.6f, 17.0f, 1.82f }, { 2.6f, 20, 1.0f }, 88 },
    { NyVenue::PetShop, "kennels", { 5.0f, 16.4f, 1.82f }, { 10, 18.6f, 1.0f }, 80 },
    { NyVenue::IceRink, "front", { 8.0f, -17, 1.7f }, { 18, 1, 6.4f }, 84 },
    { NyVenue::IceRink, "foyer", { 20.4f, 2.0f, 1.82f }, { 2, 6.0f, 1.4f }, 86 },
    { NyVenue::IceRink, "chocolate", { 22.8f, 2.0f, 1.82f }, { 34, 7.6f, 1.2f }, 88 },
    { NyVenue::IceRink, "ice", { 13.0f, 11.6f, 1.82f }, { 22, 32, 2.6f }, 88 },
    { NyVenue::IceRink, "stands", { 3.2f, 38.0f, 2.6f }, { 20, 22, 1.6f }, 88 },
    { NyVenue::IceRink, "bertha", { 12.0f, 34.0f, 1.82f }, { 9.0f, 28, .9f }, 80 },
    { NyVenue::IceRink, "ball", { 24.0f, 21.0f, 1.82f }, { 19.5f, 29, 5.6f }, 88 },
    { NyVenue::IceRink, "garage", { 24.8f, 44.2f, 1.82f }, { 17, 46.8f, 1.1f }, 88 },
};

struct Walls { Vec3 lo, hi; };
bool inside(const NewYork::Solid& s, const Vec3& p, float grow) {
    return std::fabs(p.x - s.center.x) < s.half.x + grow && std::fabs(p.y - s.center.y) < s.half.y && std::fabs(p.z - s.center.z) < s.half.z + grow;
}
double fingerprint(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    auto add = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z + v.col.x) * (double)(1 + (i++ % 97)); };
    for (const NyPart& p : d.parts) { for (const SimpleMeshData& m : p.skin) add(m); add(p.glow); }
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    for (const NyPlace& p : d.places) sum += p.pos.x + p.yaw;
    return sum;
}

// Sheets lying in one plane, one over the other, in two colours: they would flicker.
struct Sheet { Vec3 p[3]; Vec3 n; float d; Vec3 col; int skin; };
float overlap(const Sheet& a, const Sheet& b) {
    const Vec3 u = normalize(a.p[1] - a.p[0]), v = cross(a.n, u);
    auto flat = [&](const Sheet& s, float (&o)[3][2]) { for (int i = 0; i < 3; ++i) { o[i][0] = dot(s.p[i] - a.p[0], u); o[i][1] = dot(s.p[i] - a.p[0], v); } };
    float A[3][2], B[3][2];
    flat(a, A); flat(b, B);
    auto area = [](const std::vector<std::pair<float, float>>& q) { float t = 0; for (size_t i = 0; i < q.size(); ++i) { const auto &x = q[i], &y = q[(i + 1) % q.size()]; t += x.first * y.second - y.first * x.second; } return .5f * t; };
    std::vector<std::pair<float, float>> poly{ { A[0][0], A[0][1] }, { A[1][0], A[1][1] }, { A[2][0], A[2][1] } };
    const float turn = (B[1][0] - B[0][0]) * (B[2][1] - B[0][1]) - (B[2][0] - B[0][0]) * (B[1][1] - B[0][1]) > 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 3 && !poly.empty(); ++i) {
        const float *p = B[i], *q = B[(i + 1) % 3];
        auto in = [&](const std::pair<float, float>& w) { return turn * ((q[0] - p[0]) * (w.second - p[1]) - (q[1] - p[1]) * (w.first - p[0])); };
        std::vector<std::pair<float, float>> next;
        for (size_t k = 0; k < poly.size(); ++k) {
            const auto &x = poly[k], &y = poly[(k + 1) % poly.size()];
            const float e = in(x), f = in(y);
            if (e >= 0) next.push_back(x);
            if ((e >= 0) != (f >= 0)) { const float t = e / (e - f); next.push_back({ lerpf(x.first, y.first, t), lerpf(x.second, y.second, t) }); }
        }
        poly.swap(next);
    }
    return poly.size() < 3 ? 0.0f : std::fabs(area(poly));
}
int flicker(const NyDetail& d, const nya::Plan& plan) {
    std::unordered_map<long long, std::vector<Sheet>> planes;
    auto add = [&](const SimpleMeshData& m, int skin) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            Sheet s;
            for (int k = 0; k < 3; ++k) s.p[k] = m.verts[m.idx[i + (size_t)k]].pos - plan.o;      // far from the origin the depth of a small sheet is noise
            const Vec3 c = cross(s.p[1] - s.p[0], s.p[2] - s.p[0]);
            if (length(c) < .004f || (c.y < -.99f * length(c) && s.p[0].y < .2f && s.p[0].y > -.1f)) continue;     // nor what lies on the floor
            s.n = normalize(c); s.d = dot(s.n, s.p[0]); s.col = m.verts[m.idx[i]].col; s.skin = skin;
            const long long key = (long long)std::lround(s.n.x * 60 + 100) * 1000000007LL + (long long)std::lround(s.n.y * 60 + 100) * 1000003LL + (long long)std::lround(s.n.z * 60 + 100) * 100003LL + (long long)std::lround(s.d * 250);
            planes[key].push_back(s);
        }
    };
    for (const NyPart& p : d.parts) { for (int s = 0; s < (int)NySkin::Count; ++s) add(p.skin[s], s); add(p.glow, 50); }
    int bad = 0;
    for (auto& [key, list] : planes) {
        auto low = [](const Sheet& s) { return std::min({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        auto high = [](const Sheet& s) { return std::max({ s.p[0].x + s.p[0].z, s.p[1].x + s.p[1].z, s.p[2].x + s.p[2].z }); };
        std::sort(list.begin(), list.end(), [&](const Sheet& a, const Sheet& b) { return low(a) < low(b); });
        for (size_t i = 0; i < list.size(); ++i) for (size_t k = i + 1; k < list.size() && low(list[k]) < high(list[i]); ++k) {
            const Sheet &a = list[i], &b = list[k];
            if (dot(a.n, b.n) < .999f || std::fabs(dot(a.n, b.p[0] - a.p[0])) > .003f || (a.skin == b.skin && length(a.col - b.col) < .08f)) continue;
            if (std::max({ a.p[0].y, a.p[1].y, a.p[2].y }) < std::min({ b.p[0].y, b.p[1].y, b.p[2].y }) || std::max({ b.p[0].y, b.p[1].y, b.p[2].y }) < std::min({ a.p[0].y, a.p[1].y, a.p[2].y })) continue;
            const float o = overlap(a, b);
            if (o < .004f) continue;
            if (bad++ < 8) { const Vec3 c = (a.p[0] + a.p[1] + a.p[2]) * (1.0f / 3.0f); std::printf("  two sheets in one plane, %.3f m2, at u %.2f v %.2f y %.2f, facing %.1f %.1f %.1f, skins %d %d\n", o, dot(c, plan.r), dot(c, plan.in), c.y, dot(a.n, plan.r), a.n.y, dot(a.n, plan.in), a.skin, b.skin); }
        }
    }
    return bad;
}
} // namespace

// NyVenueSpots.h, written from what the buildings noted down.
int writeSpots() {
    static const char* const venue[(int)NyVenue::Count] = { "Store", "Grocer", "Lanes", "NightClub", "Comedy", "DimSum", "Books", "Gallery", "Boxing", "Laundromat", "Garage", "RoofBar", "Brewery", "Hammam",
                                                            "Auction", "Radio", "PressHall", "FlowerMarket", "PetShop", "IceRink" };
    static const char* const act[] = { "Stand", "Sit", "Work", "Dance", "Look" };
    std::vector<NyVenueSpot> all;
    for (int i = 0; i < (int)NyVenue::Count; ++i) {
        NyDetail d;
        nyven::venueLot((NyVenue)i).build(nyven::venuePlan((NyVenue)i), d);
        for (const NyVenueSpot& s : nyven::takeSpots()) all.push_back(s);
    }
    FILE* f = nullptr;
    if (fopen_s(&f, "src/world/NyVenueSpots.h", "wb") || !f) return 1;
    std::fprintf(f, "// =============================================================================\n"
                    "//  NyVenueSpots.h - where people belong in the twenty venues, and what they do there.\n//\n"
                    "//  Feet on the floor (a seat's floor, not its cushion), yaw as everywhere: 0 looks +Z.\n"
                    "//  Sit: on whatever stands there. Work: behind a counter or at a machine. Look: at\n"
                    "//  something before them. Dance: on the floor of the club. Written by\n"
                    "//  'tests/ny_venue.cpp spots' from what the buildings say, and held to it by that test.\n"
                    "// =============================================================================\n#pragma once\n\nnamespace pm {\n\n"
                    "enum class NyVenue : int { Store = 0, Grocer, Lanes, NightClub, Comedy, DimSum, Books, Gallery, Boxing, Laundromat, Garage, RoofBar, Brewery, Hammam,\n"
                    "                           Auction, Radio, PressHall, FlowerMarket, PetShop, IceRink, Count };\n"
                    "enum class NyVenueAct : int { Stand = 0, Sit, Work, Dance, Look };\n"
                    "struct NyVenueSpot { NyVenue venue; NyVenueAct act; float x, y, z, yaw; const char* what; };\n\nconstexpr NyVenueSpot kNyVenueSpots[] = {\n");
    std::string line;
    int last = -1;
    auto flush = [&] { if (!line.empty()) std::fprintf(f, "   %s\n", line.c_str()); line.clear(); };
    for (const NyVenueSpot& s : all) {
        if ((int)s.venue != last) { flush(); last = (int)s.venue; }
        char one[220];
        std::snprintf(one, sizeof one, " { NyVenue::%s, NyVenueAct::%s, %.2ff, %.2ff, %.2ff, %.2ff, \"%s\" },", venue[last], act[(int)s.act], s.x, s.y, s.z, s.yaw, s.what);
        if (line.size() + std::strlen(one) > 146) flush();
        line += one;
    }
    flush();
    std::fprintf(f, "};\n\n} // namespace pm\n");
    std::fclose(f);
    std::printf("%zu people written\n", all.size());
    return 0;
}

int main(int argc, char** argv) {
    const auto began = std::chrono::steady_clock::now();
    if (argc > 1 && !std::strcmp(argv[1], "spots")) return writeSpots();
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const int only = argc > 1 && std::isdigit((unsigned char)argv[1][0]) ? std::atoi(argv[1]) : -1;
    const bool pictures = argc > 1 && argv[argc - 1][0] == 'p';

    if (argc >= 10) {
        const nya::Plan plan = nyven::venuePlan((NyVenue)only);
        NyDetail d;
        nyven::venueLot((NyVenue)only).build(plan, d);
        auto at = [&](int i) { return plan.at((float)std::atof(argv[i]), (float)std::atof(argv[i + 2]), (float)std::atof(argv[i + 1])); };
        const auto mover = makeNyVenue();
        mover->update(argc > 10 ? std::atof(argv[10]) : 20.0, 14, at(2));
        nyAppendMover(d.parts, *mover);
        return nyPicture(d, at(2), at(5), (float)std::atof(argv[8]), argv[9]) ? 0 : 1;
    }

    // Everything else in the district, for whatever might be stood on.
    NyDetail others;
    buildNyParts(city, net, others, NyWithoutVenues | NyWithoutSigns);     // signs come after us and read what stands
    int failed = 0;
    auto check = [&](bool ok, const char* what) { if (!ok || only >= 0) std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    const auto mover = makeNyVenue();
    mover->update(20.0, 14, Vec3());

    for (int n = 0; n < (int)NyVenue::Count; ++n) {
        if (only >= 0 && only != n) continue;
        { const nya::Plan p = nyven::venuePlan((NyVenue)n); mover->update(20.0, 14, p.at(.5f * p.w, 0, .5f * p.deep)); }
        const nyven::VenueLot& lot = nyven::venueLot((NyVenue)n);
        const nya::Plan plan = nyven::venuePlan((NyVenue)n);
        NyDetail d, again;
        nyven::takeSpots();
        lot.build(plan, d);
        const std::vector<NyVenueSpot> people = nyven::takeSpots();
        lot.build(plan, again);
        auto back = [&](const Vec3& p) { const Vec3 q = p - plan.o; return Vec3(dot(q, plan.r), dot(q, plan.in), q.y); };       // u, v, y
        auto spotAt = [&](const Vec3& s) { return plan.at(s.x, s.z, s.y); };
        std::printf("%s: ", kNames[n]);

        // ---- geometry
        const NyFaults f = nyCheck(d);
        int shown = 0;
        for (const NyPart& p : d.parts) {
            auto one = [&](const SimpleMeshData& m) {
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const SimpleVertex &v = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
                    const Vec3 c = cross(q.pos - v.pos, r.pos - v.pos), at = back(v.pos);
                    const float top = std::max(v.col.x, std::max(v.col.y, v.col.z));
                    if ((dot(c, v.nrm) < 0.0f || length(c) < 1e-7f || top > 1.01f || top < .004f) && shown++ < 6) std::printf("  %s at u %.2f v %.2f y %.2f\n", top > 1.01f || top < .004f ? "tint" : length(c) < 1e-7f ? "sliver" : "inside out", at.x, at.y, at.z);
                }
            };
            for (const SimpleMeshData& m : p.skin) one(m);
            one(p.glow);
        }
        check(f.all() == 0 && f.sliver == 0, "geometry is sound, no slivers");
        check(flicker(d, plan) == 0, "no two sheets in one plane");
        check(fingerprint(d) == fingerprint(again) && d.parts.size() == again.parts.size(), "the same twice running");
        auto drawnAt = [&](const Vec3& eye) {                                   // the rooms': the shell is range 0 or 250
            size_t t = 0;
            for (const NyPart& p : d.parts) {
                if (p.range <= 0.0f || p.range > 200.0f) continue;
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p.bounds(lo, hi);
                const Vec3 q(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z));
                if (length(q - eye) < p.range) t += p.tris();
            }
            return t;
        };
        size_t most = 0;
        const char* where = "";
        for (const Spot& s : kSpots) if ((int)s.building == n) {
            const Vec3 e = spotAt(s.eye), l = spotAt(s.to);
            const size_t t = drawnAt(e);
            if (only >= 0 || pictures) std::printf("  %-14s %.1f,%.2f,%.1f looking at %.1f,%.1f,%.1f  (%zu triangles)\n", s.tag, e.x, e.y, e.z, l.x, l.y, l.z, t);
            if (t > most) { most = t; where = s.tag; }
        }
        for (const NyPlace& p : d.places) { const size_t t = drawnAt(p.pos + Vec3(0, 1.67f, 0)); if (t > most) { most = t; where = p.name; } }
        std::printf("  %zu solids, %zu rooms, %zu places, %zu lamps; at most %zu triangles of the rooms in range (%s)\n", d.solids.size(), d.rooms.size(), d.places.size(), d.lamps.size(), most, where);
        check(most <= (n == 0 ? 115000u : 90000u), "at most 90000 (three floors of store: 115000) triangles of rooms in range");
        check(d.solids.size() <= 450, "at most 450 boxes");
        check(d.rooms.size() >= kRooms[n], "all the rooms are there");
        int thin = 0;
        for (const NewYork::Solid& s : d.solids) if (std::min({ s.half.x, s.half.y, s.half.z }) < .029f) { if (thin++ < 4) { const Vec3 q = back(s.center); std::printf("  thin box at u %.2f v %.2f y %.2f: %.3f %.3f %.3f\n", q.x, q.y, q.z, s.half.x, s.half.y, s.half.z); } }
        check(thin == 0, "no box thinner than a hand");

        // ---- nobody else's ground: not a box of the city's or of another part inside ours, no road
        int clash = 0;
        std::vector<NewYork::Solid> close;
        city.solidsNear(plan.at(.5f * plan.w, 0, .5f * plan.deep), 70, close);
        for (const NewYork::Solid& s : others.solids) close.push_back(s);
        for (const NewYork::Solid& a : d.solids) for (const NewYork::Solid& b : close) {
            const Vec3 g = a.center - b.center, h = a.half + b.half;
            const float x = h.x - std::fabs(g.x), y = h.y - std::fabs(g.y), z = h.z - std::fabs(g.z);
            if (x < .005f || y < .02f || z < .005f || b.center.y + b.half.y < .02f) continue;
            if (clash++ < 6) { const Vec3 q = back(b.center), r = back(a.center); std::printf("  our box at u %.1f v %.1f y %.1f stands in another's at u %.1f v %.1f y %.1f (%.2f %.2f %.2f)\n", r.x, r.y, r.z, q.x, q.y, q.z, x, y, z); }
        }
        // Triangles in a neighbour's walls are looked at too: only our own back may touch them.
        int poke = 0;
        for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts) for (const NewYork::Solid& s : close)
            if (s.center.y + s.half.y > .3f && inside(s, v.pos, -.03f) && std::fabs(v.pos.y - s.center.y) < s.half.y - .03f) { if (poke++ < 4) { const Vec3 q = back(v.pos); std::printf("  a corner at u %.2f v %.2f y %.2f is in another's box\n", q.x, q.y, q.z); } break; }
        check(clash == 0 && poke == 0, "clear of the city's houses and of every other part");
        int road = 0;
        for (const NewYork::Solid& s : d.solids) for (float ex : { -1.0f, 1.0f }) for (float ez : { -1.0f, 1.0f }) {
            if (s.center.y - s.half.y > 5.4f || s.center.y + s.half.y < .02f) continue;
            const Vec3 c = s.center + Vec3(ex * s.half.x, 0, ez * s.half.z);
            bool paved = false;
            for (const NyBlock* b : city.allBlocks()) paved = paved || (c.x > b->px0 + .3f && c.x < b->px1 - .3f && c.z > b->pz0 + .3f && c.z < b->pz1 - .3f);
            road += !paved;
        }
        check(road == 0, "no box on a roadway");

        // ---- lamps
        int buried = 0, dark = 0;
        for (const CityLamp& l : d.lamps) for (const NewYork::Solid& s : d.solids) if (inside(s, l.pos, 0.02f)) { if (buried++ < 5) { const Vec3 q = back(l.pos); std::printf("  lamp in a box at u %.1f v %.1f y %.1f\n", q.x, q.y, q.z); } }
        for (const NyRoom& r : d.rooms) {
            bool lit = false;
            for (const CityLamp& l : d.lamps) { const Vec3 q(clampf(l.pos.x, r.lo.x, r.hi.x), clampf(l.pos.y, r.lo.y, r.hi.y), clampf(l.pos.z, r.lo.z, r.hi.z)); lit = lit || length(q - l.pos) < 0.4f; }
            if (!lit) { ++dark; std::printf("  no lamp in %s\n", r.name); }
        }
        check(buried == 0, "no lamp inside a box");
        check(dark == 0, "a lamp in every room");

        // ---- walking, with the pavement as boxes so that holes in it are holes
        Vec3 lo(1e9f, -7, 1e9f), hi(-1e9f, 0, -1e9f);
        for (const NewYork::Solid& s : d.solids) { lo.x = std::min(lo.x, s.center.x - s.half.x); lo.z = std::min(lo.z, s.center.z - s.half.z); hi.x = std::max(hi.x, s.center.x + s.half.x); hi.z = std::max(hi.z, s.center.z + s.half.z); }
        lo = lo - Vec3(8, 0, 8); hi = hi + Vec3(8, 0, 8);
        NyDetail w;
        w.solids = d.solids;
        for (const NewYork::Solid& s : others.solids) if (s.center.x > lo.x - 10 && s.center.x < hi.x + 10 && s.center.z > lo.z - 10 && s.center.z < hi.z + 10) w.solids.push_back(s);
        for (const NyRect& r : nyWithout({ lo.x - 4, lo.z - 4, hi.x + 4, hi.z + 4 }, d.cuts)) {
            NewYork::Solid s;
            s.center = Vec3(.5f * (r.x0 + r.x1), -.25f, .5f * (r.z0 + r.z1));
            s.half = Vec3(.5f * (r.x1 - r.x0), .25f, .5f * (r.z1 - r.z0));
            w.solids.push_back(s);
        }
        const Vec3 start = plan.at(.5f * plan.w, 0, -2.4f);
        std::vector<std::unique_ptr<NyWalker>> walks;
        auto goes = [&](const Vec3& from) {
            auto v = std::make_unique<NyWalker>(city, w, lo, hi);
            v->landX = -1e9f;
            const int cells = v->flood(from);
            walks.push_back(std::move(v));
            return cells;
        };
        auto there = [&](const Vec3& p, float loose) { for (auto& v : walks) if (v->reached(p, loose)) return true; return false; };
        const int out = goes(start);
        if (only >= 0) std::printf("  a walk from the pavement covers %d cells\n", out);
        bool more = true, home = true;
        while (more && walks.size() < 8) {
            more = false;
            for (const NyPlace& p : d.places) {
                if (p.use != NyUse::Lift || !there(p.pos, .4f) || there(p.to, .4f)) continue;
                const size_t at = walks.size();
                const int cells = goes(p.to);
                bool down = false;
                for (const NyPlace& r : d.places) if (r.use == NyUse::Lift && walks[at]->reached(r.pos, .4f)) for (size_t i = 0; i < at; ++i) down = down || walks[i]->reached(r.to, .4f);
                home = home && cells > 20 && down;
                more = true;
            }
        }
        check(home, "what a lift reaches, a lift leaves");
        int lost = 0;
        for (const NyRoom& r : d.rooms) {
            int in = 0, all = 0;
            for (float px = r.lo.x + .6f; px < r.hi.x - .4f; px += .8f) for (float pz = r.lo.z + .6f; pz < r.hi.z - .4f; pz += .8f) { ++all; in += there(Vec3(px, r.lo.y, pz), .2f); }
            if (in * 100 < all * 12) { ++lost; std::printf("  %s: %d of %d spots can be stood on\n", r.name, in, all); }
        }
        check(lost == 0, "every room is walked into, and out by the same steps");
        int far_ = 0, stuck = 0, hang = 0, asked = 0;
        for (const NyPlace& p : d.places) {
            const Vec3 q = back(p.pos);
            bool body = false, floor = false;
            for (const NewYork::Solid& s : w.solids) {
                const float top = s.center.y + s.half.y;
                floor = floor || (std::fabs(p.pos.x - s.center.x) <= s.half.x && std::fabs(p.pos.z - s.center.z) <= s.half.z && std::fabs(top - p.pos.y) < .06f);
                if (top > p.pos.y + .3f && s.center.y - s.half.y < p.pos.y + 1.75f && std::fabs(p.pos.x - s.center.x) < s.half.x + .2f && std::fabs(p.pos.z - s.center.z) < s.half.z + .2f) body = true;
            }
            const bool got = there(p.pos, .3f);
            if (!got) { ++far_; std::printf("  not reached: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (body) { ++stuck; std::printf("  in a box: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (!floor) { ++hang; std::printf("  no floor: \"%s\" u %.1f v %.1f y %.2f\n", p.name, q.x, q.y, q.z); }
            if (p.use == NyUse::Lift && !there(p.to, .4f)) { ++far_; std::printf("  lift \"%s\" ends nowhere\n", p.name); }
            asked += p.id < 0 || p.id >= 20;
        }
        check(far_ == 0, "every place is reached");
        check(stuck == 0 && hang == 0 && asked == 0, "places stand on floors, clear of boxes");
        // ---- the people: the header says what the building says, and each can walk to his place
        size_t written = 0, wrong = 0, idle = 0;
        for (const NyVenueSpot& s : kNyVenueSpots) if ((int)s.venue == n) {
            const size_t i = written++;
            wrong += i >= people.size() || std::fabs(people[i].x - s.x) + std::fabs(people[i].y - s.y) + std::fabs(people[i].z - s.z) > .02f || people[i].act != s.act;
        }
        check(written == people.size() && wrong == 0 && written >= 8, "NyVenueSpots.h is what the building says (else run with: spots)");
        for (const NyVenueSpot& s : people) {
            const Vec3 at(s.x, s.y, s.z), q = back(at);
            bool body = false;
            if (s.act != NyVenueAct::Sit) for (const NewYork::Solid& b : w.solids)
                body = body || (b.center.y + b.half.y > at.y + .3f && b.center.y - b.half.y < at.y + 1.7f && std::fabs(at.x - b.center.x) < b.half.x + .16f && std::fabs(at.z - b.center.z) < b.half.z + .16f);
            if (body || !there(at, s.act == NyVenueAct::Sit ? 1.3f : .45f)) if (idle++ < 8) std::printf("  %s: \"%s\" u %.2f v %.2f y %.2f\n", body ? "in a box" : "nobody gets to", s.what, q.x, q.y, q.z);
        }
        std::printf("  %zu people\n", people.size());
        check(idle == 0, "everybody can walk to where he belongs");
        int off = 0;
        for (const Spot& s : kSpots) {
            if ((int)s.building != n) continue;
            if (s.eye.y < 0) continue;                                          // across the street
            bool on = false;
            for (float e = 1.35f; e < 1.95f; e += .1f) on = on || there(spotAt(s.eye) - Vec3(0, e, 0), .5f);
            if (!on) { ++off; std::printf("  spot %s is not on a floor\n", s.tag); }
        }
        check(off == 0, "every camera spot is somewhere a person can stand");

        if (pictures) {
            static const std::vector<NyPart> street = nyStandIn(city);
            bool wrote = true;
            for (const Spot& s : kSpots) {
                if ((int)s.building != n) continue;
                mover->update(20.0, 14, spotAt(s.eye));
                std::vector<NyPart> all = d.parts;
                nyAppendMover(all, *mover);
                if (s.eye.y < 0) all.insert(all.end(), street.begin(), street.end());
                const std::string file = std::string("build_ny/venues/pic/") + kNames[n] + "_" + s.tag + ".bmp";
                wrote = nyPicture(all, spotAt(s.eye), spotAt(s.to), s.fov, file.c_str()) && wrote;
            }
            check(wrote, "pictures written");
        }
    }

    if (only < 0) {
        // ---- all together: the entry builds the same, and the pool of near boxes holds
        NyDetail all;
        buildNyVenue(city, net, all);
        std::printf("together: %zu solids, %zu rooms, %zu places, %zu lamps, ", all.solids.size(), all.rooms.size(), all.places.size(), all.lamps.size());
        nyCheck(all);
        for (size_t i = 0; i < all.places.size(); ++i) for (const NyPlace& p : others.places)
            if (length(p.pos - all.places[i].pos) < .5f) { ++failed; std::printf("  \"%s\" is where \"%s\" is\n", all.places[i].name, p.name); }
        city.addSolids(others.solids);
        std::vector<NewYork::Solid> close;
        auto pool = [&](const char* what) {
            size_t most = 0; Vec3 at;
            for (float x = -690; x < 860; x += 24) for (float z = -990; z < 1000; z += 24) for (float y : { 0.0f, -8.0f }) { city.solidsNear(Vec3(x, y, z), city.cfg.solidLoad, close); if (close.size() > most) { most = close.size(); at = Vec3(x, y, z); } }
            std::printf("%s: at most %zu of %d boxes within %.0f m, at %.0f %.0f\n", what, most, city.cfg.solidSlots, city.cfg.solidLoad, at.x, at.z);
            return most;
        };
        pool("without them");
        city.addSolids(all.solids);
        check(pool("with them") <= (size_t)city.cfg.solidSlots, "the pool of boxes holds with every part together");
        for (int n = 0; n < (int)NyVenue::Count; ++n) { const nya::Plan p = nyven::venuePlan((NyVenue)n); city.solidsNear(p.at(.5f * p.w, 0, .3f * p.deep), city.cfg.solidLoad, close); std::printf("  %s %zu", kNames[n], close.size()); }
        std::printf("\n");
        // ---- what moves
        size_t moving = 0, unlit = 0, wide = 0;
        for (double t : { 0.0, 7.3, 20.0, 28.5, 36.0, 50.0, 61.0, 74.0, 3000.0 }) for (int n = 0; n < (int)NyVenue::Count; ++n) {
            const nya::Plan p = nyven::venuePlan((NyVenue)n);
            mover->update(t, 21, p.at(.5f * p.w, 0, .5f * p.deep));
            std::vector<NyPart> now;
            nyAppendMover(now, *mover);
            const NyFaults g = nyCheck(now, false);
            moving = std::max(moving, (size_t)g.tris); wide += (size_t)g.all() + (size_t)g.sliver;
            if (g.all() + g.sliver) {
                std::printf("  at %.1f s: faults in what moves in %s, normals %d tints %d twisted %d wide %d slivers %d\n", t, kNames[n], g.nan, g.tint, g.twisted, g.wide, g.sliver);
                for (size_t i = 0; i < mover->models.size(); ++i) { std::vector<NyPart> one(1); one[0] = mover->models[i].part; const NyFaults k = nyCheck(one, false); if (k.nan + k.twisted + k.sliver) std::printf("    model %zu of %zu triangles: %d %d %d\n", i, k.tris, k.nan, k.twisted, k.sliver); }
            }
        }
        for (const NyModel& m : mover->models) unlit += !m.part.glow.idx.empty() && !m.part.lit;
        std::printf("moving: %zu models, at most %zu triangles about one building\n", mover->models.size(), moving);
        {   // what it costs: a walk past every building, sixty steps a second
            const auto t0 = std::chrono::steady_clock::now();
            double worst = 0;
            for (int n = 0; n < (int)NyVenue::Count; ++n) {
                const nya::Plan p = nyven::venuePlan((NyVenue)n);
                const auto a = std::chrono::steady_clock::now();
                for (int i = 0; i < 300; ++i) mover->update(30 + i / 60.0, 21, p.at(.5f * p.w, 0, p.deep * (float)i / 300));
                worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 300);
            }
            std::printf("the mover takes %.4f ms a frame, %.4f in the dearest building\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / (300.0 * (int)NyVenue::Count), worst);
            check(worst < .3, "under .3 ms a frame");
        }
        check(unlit == 0 && wide == 0, "moving things are sound, and lit by day");
    }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
    std::printf("%d failed, %.1f s\n", failed, took);
    return failed != 0;
}
