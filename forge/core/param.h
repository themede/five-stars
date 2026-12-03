// param.h - the knobs of a recipe.
//
// A recipe asks for a value instead of writing a number in:
//     float len   = param("length", 1.86f, 1.2f, 3.0f, "длина");
//     int   slats = iparam("slats", 5, 3, 9, "реек в сиденье");
// It gets the default unless the run was given `-set length=2.4`, which is how
// `forge look --set`, `forge vary` and (later) the editor's sliders change it.
// A value set outside [lo,hi] is clamped. The key is ASCII for the command
// line; the label is what the editor will show.
//
// The first call with a key fixes it for the run, so a recipe that builds every
// level of detail with the same build function sees the same value each time.
#pragma once
#include "base.h"

struct Param { std::string key, label; float value = 0, def = 0, lo = 0, hi = 0; bool integer = false; bool set = false; };

float param(const char* key, float def, float lo, float hi, const char* label = nullptr);
int iparam(const char* key, int def, int lo, int hi, const char* label = nullptr);
// Reads every `-set key=value` from a run's arguments. Returns the keys it could
// not read (bad number); unknown keys are reported by unusedParams after the build.
std::vector<std::string> setParams(const std::string& args);
// Keys given with -set that the recipe never asked for (a typo, usually).
std::vector<std::string> unusedParams();
// Every knob the recipe asked for this run, in the order it asked.
const std::vector<Param>& params();
void resetParams();     // forget declarations and overrides (tests)
