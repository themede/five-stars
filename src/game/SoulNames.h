// =============================================================================
//  SoulNames.h - what the people of the city are called.
//
//  A city of comers: a family name goes with first names that parents of that name give,
//  more so for the old than for the young, who are called what everybody is called. The
//  names are ordinary ones; whoever is called so in the world is not meant.
// =============================================================================
#pragma once
#include <cstdint>

namespace pm {

constexpr int kSoulFolks = 18;             // where a family once came from
struct SoulFolkInfo { const char* name; float often; };
const SoulFolkInfo& soulFolk(int folk);
int         soulFolkOf(uint32_t n);        // by how many of them there are
const char* soulLast(int folk, uint32_t n);
const char* soulFirst(int folk, bool woman, int age, uint32_t n);
int         soulNameCount();               // how many different first and last names there are

} // namespace pm
