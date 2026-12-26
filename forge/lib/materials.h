// Every material the texture baker knows, family by family.
#pragma once
#include "materials/walls.h"
#include "materials/ground.h"
#include "materials/organic.h"
#include "materials/floors.h"

inline std::vector<TileRecipe> materialRecipes() {
    std::vector<TileRecipe> all;
    materials::addWalls(all);
    materials::addGround(all);
    materials::addOrganic(all);
    materials::addFloors(all);
    return all;
}
