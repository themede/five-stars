// =============================================================================
//  VehicleSkin.h - what somebody has made for a vehicle, read from its folder.
//
//  Nothing here asks for code. A vehicle's name is a folder in assets/vehicles,
//  beside its text file, and what is in it replaces the plain panels:
//
//    assets/vehicles/hatch/
//        door_fl/  any one .glb or .gltf     the model for that slot
//        wheel/    the same                  for every wheel (wheel_2/ for one)
//        hatch.glb                           or all of it in one file: a node
//                                            named as a slot is that slot
//        door_fl/paint/  *.png               maps for what is paint there
//        paint/          *.png               ... on the whole vehicle
//    assets/vehicles/rubber/  *.png          ... on every vehicle
//
//  The nearest folder wins. The looks are paint, trim, metal, glass, rubber,
//  lens and cloth: what the panels are made of, and what a model's material is
//  if it is called that. "paint" is in the vehicle's own colour, "paint_2" or
//  "metal_dark" in the file's. Any other name is a material of the model's own,
//  on the model's own unwrap: the colour and normal maps the glTF names, or
//  the maps in door_fl/<material>/.
//
//  A folder of maps is what the scan libraries ship (render/Surface.h finds
//  them by name) and may hold a material.txt, one thing a line:
//
//    metres 0.6         one picture is this wide on the panel; 1 if not said
//    own                shows its own colours; otherwise it shades the part's
//    roughness 0.5      in place of the look's, where there is no map of it
//    metallic 0
//    relief 1           how deep the normal map goes
//
//  A model is made in the slot's axes about its origin, as the template has
//  it: writeSlotTemplate() writes a .glb with the plain panel, the room there
//  is and the axes, or the whole vehicle with every slot a node in its place.
//  In the file the vehicle looks along -Z (Blender: +Y), metres, Y up.
//
//  Models read once are put into any number of shells. All but upload() and
//  release() is CPU only.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../render/Surface.h"
#include "VehicleShell.h"

namespace pm {

class VehicleSkins {
public:
    // Reads `root`/<name>/ and the looks all vehicles share. False if there
    // was nothing for it: it keeps its panels. Reading it again starts over.
    bool load(const VehicleDef& d, const std::string& root);
    // The pictures. A vehicle dressed before this shows its plain colours until then.
    bool upload(Renderer& gfx);
    void release();
    // After build(): `s` keeps pointers into this for as long as it is drawn.
    void dress(VehicleShell& s) const;

    // For whoever made it: what will not look right, and why. Empty is good.
    const std::vector<std::string>& notes(const std::string& vehicle) const;
    int modelsOf(const std::string& vehicle) const;     // slots with a model
    int coatsOf(const std::string& vehicle) const;      // looks with maps, the shared ones too
    int pictureCount() const { return (int)m_scans.size(); }

private:
    // One set of maps, whoever wears it.
    struct Scan {
        std::string folder;
        SurfaceMaps maps;
        SurfaceTexture tex;
        ShellCoat coat;                   // its surface is `tex`
        bool has = false;                 // any maps at all, not only a material.txt
    };
    struct Model { std::string slot; std::vector<ShellModel> meshes; };
    struct Coat { ShellLook look = ShellLook::Count; std::string slot; const Scan* scan = nullptr; };   // no slot: all of it
    struct Skin {
        std::string vehicle;
        std::vector<Model> models;
        std::vector<Coat> coats;
        std::vector<std::string> notes;
    };
    const Skin* find(const std::string& vehicle) const;
    const Scan* scan(const std::string& folder, ShellLook look, std::vector<std::string>& notes);
    const Scan* pictures(const SurfaceMaps& maps, const Material& m);
    void readModel(const VehicleDef& d, const std::string& path, const std::string& slot, Skin& out);

    std::vector<Skin> m_skins;
    std::vector<std::unique_ptr<Scan>> m_scans;       // pieces point into them
};

// What is wrong with a model for a slot, in words: past the room there is, or
// open where the plain panel is shut (seen from the slot's `shut` sides).
std::vector<std::string> checkSlotModel(const VehicleDef& d, const VehicleSlot& s, const std::vector<ShellModel>& model);

// The template for one slot, or with an empty name for the whole vehicle.
// VehicleSkins passes over files called template.*.
bool writeSlotTemplate(const VehicleDef& d, const std::string& slot, const std::string& path, std::string& error);

const char* shellLookName(ShellLook look);
// Off a material's name: "Paint.001" is paint; Count if it is no look's.
ShellLook shellLookOf(const std::string& material);

} // namespace pm
