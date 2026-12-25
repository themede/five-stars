#pragma once

namespace pm {

// The positive values also identify the bark and leaf finishes in the shaders.
enum class TreeSpecies { Auto = 0, Linden, Maple, Birch, Willow, Plane, Elm, Ginkgo, HoneyLocust };
constexpr int treeSpeciesCount = int(TreeSpecies::HoneyLocust);
constexpr int treeShapesPerSpecies = 2;

} // namespace pm
