// Every material the texture baker knows, family by family.
#pragma once
#include "materials/walls.h"
#include "materials/ground.h"
#include "materials/organic.h"
#include "materials/floors.h"
#include "materials/bricks.h"
#include "materials/stones.h"
#include "materials/walks.h"
#include "materials/timber.h"
#include "materials/metals.h"
#include "materials/works.h"
#include "materials/rooms.h"

inline std::vector<TileRecipe> materialRecipes() {
    std::vector<TileRecipe> all;
    materials::addWalls(all);
    materials::addGround(all);
    materials::addOrganic(all);
    materials::addFloors(all);
    materials::addBricks(all);
    materials::addStones(all);
    materials::addWalks(all);
    materials::addTimber(all);
    materials::addMetals(all);
    materials::addWorks(all);
    materials::addRooms(all);
    return all;
}
