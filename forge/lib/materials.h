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
#include "materials/goods.h"
#include "materials/street.h"
#include "materials/coats.h"
#include "materials/halls.h"
#include "materials/lofts.h"
#include "materials/outer.h"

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
    materials::addGoods(all);
    materials::addStreet(all);
    materials::addCoats(all);
    materials::addHalls(all);
    materials::addLofts(all);
    materials::addOuter(all);
    return all;
}
