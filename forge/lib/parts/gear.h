// gear.h - load-bearing gear parts: pouches, magazines, straps, buckles.
// All of these work in "surface space" of the warp they get: x along the
// surface, y up, z out of it. Wrap a warp round a body with Loft::wrap.
#pragma once
#include "../../core/paint.h"

static const Vec3 kGear(.112f,.112f,.114f);      // black-grey of moulded hardware

// A rounded box of half size h, corner r, centred at c and turned by rx,ry,rz,
// painted with p. faces as addBox; the default leaves out the back (-z).
void placed(const Warp& w, const Paint& p, const Vec3& c, const Vec3& h, float r, int faces = 63-32, float puff = 0, float rx = 0, float ry = 0, float rz = 0);
// Stuffed cloth pouch with an optional flap of height `flap` and a pull tab.
void pouch(const Warp& w, Vec3 col, const Vec3& c, const Vec3& h, float flap, bool tab);
// Magazine body with three ribs at the top; len long from c upward.
void magBody(const Warp& w, const Vec3& c, float hx, float hz, float len, Paint p);
// A strap round a loft at height y, `off` out from the surface; tiltF tips it
// front to back. hw x ht is the webbing section.
void ringStrap(const Loft& L, float y, float off, float hw, float ht, Paint p, float tiltF = 0, float step = .012f);
// Side-release buckle, hx x hy half size.
void buckle(const Warp& w, const Vec3& c, float hx, float hy);
