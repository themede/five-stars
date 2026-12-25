// Inspection recipe for the same parametric head used by citizen.
#include "../../lib/portrait/head.h"
#include <unordered_map>
#include "resident_surface.h"

static bool female;
static Recipe portraitStudy() {
    Recipe r;
    r.name = "portrait";
    r.setup = [] {
        RIG.build();
        female = iparam("female",0,0,1,"0 мужчина, 1 женщина") != 0;
        portrait::load(female);
    };
    r.build = [] { portrait::build(female,RIG,0); finishResidentSurface(); };
    r.atlases = {{4096,2048,"portrait","head"}};
    r.meshFile = "portrait.mesh";
    r.partNames = {"head"};
    r.view.title = "Portrait";
    r.view.shots = {{"front",0,0,.01f,1.f,1.678f,18},
        {"quarter",0,-.72f,.04f,1.f,1.678f,18}, {"side",0,1.51f,.04f,1.f,1.678f,18},
        {"back",0,2.93f,.13f,1.f,1.678f,18}};
    return r;
}
FORGE_MAIN(portraitStudy)
