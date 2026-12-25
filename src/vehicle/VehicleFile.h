// =============================================================================
//  VehicleFile.h - a VehicleDef as text, so a vehicle can be made without code.
//
//  One thing a line, the first word says what. Lengths in metres, masses in
//  kg, forces in N, angles in radians, axes as in VehicleDef.h (+X right, +Y
//  up, +Z forward, y = 0 the road, z = 0 halfway between the first and last
//  axle). `#` starts a comment; indents and blank lines are for the reader.
//  What is left out is what VehicleDef.h says by default.
//
//    vehicle 1                      the format's number, first
//    name box_truck
//    class truck                    car suv pickup van truck tractor bus trailer motorcycle
//    frame ladder                   unibody ladder
//    powertrain van                 a car's: hatch hot_hatch sports muscle rally van ev;
//                                   none: a trailer. A truck has a diesel instead, below
//    mass 4700                      kerb, wheels and all
//    cg 0 1.08 0.20553              centre of mass
//    size 7.6 2.3 3.25              length width height
//    clearance 0.32
//    front 3.25                     z of the front face
//    cargo 0                        kg on board
//    steer_lock 0.87                the inner front wheel at full lock
//    brake_delay 0.25               s from the pedal to three quarters of the force: air
//
//    diesel 4.6                     litres. Then, about it:
//        torque 700 1200 1700       Nm, from this rpm to that
//        power 140 2400             kW, at the governor's rpm
//        engine_brake 75            kW, at 1.25 of that
//        gears 6 6.37 0.78          how many, the first and the top ratio
//        final 3.9
//        converter                  an automatic; without it an automated clutch
//
//    motor 0.6                      a motorcycle's engine, litres. Then, about it:
//        cylinders 4 inline         how many; inline v cross_v8 v_twin
//        torque 64 9500             Nm, at this rpm
//        power_at 11500             rpm of the most power
//        limiter 13000              rpm
//        gears 6 2.75 1             how many, the first and the top ratio
//        final 5.8                  primary drive and chain together
//        variator 6500 0.8          a scooter's belt: rpm it holds at full throttle; how low the ratio goes
//
//    ride                           a motorcycle's only. Then, about it:
//        head 0.42 0.1              rake in radians, trail
//        drag 0.33                  Cd * A with the rider
//        lean 0.85                  as far as the pegs let it, radians
//        grip 1.2 1.2               the tyres' friction, front and rear
//        camber 0.95 0.95           side force of a leaning tyre, of grip x load a radian
//        brakes 1.2                 of what would stop it at 1 g
//        no_abs
//        springs 2.1 2.2            Hz, front and rear
//        travel 0.12 0.12           m, front and rear
//        rider 78                   kg
//        hip 0 0.84 -0.25           where the person sits; hand, foot and knee: the right one's
//        hand 0.3 0.92 0.4
//        foot 0.24 0.36 -0.25
//        knee 0.17 0.76 0.1
//
//    axle 2.1                       z; front to back. Then, about this axle:
//        track 1.9                  between the wheel stations' centres
//        tyre 0.4 0.225             radius and width of one tyre
//        dual                       two tyres a side
//        single                     one wheel in the middle; no track then
//        steer 1                    share of the wheel's angle
//        drive
//        brake 0.5                  share of all the braking
//        handbrake
//        load 2580                  kg it carries standing empty
//        rated 3200                 kg it is built for
//        spring solid_leaf          strut wishbone twist_beam solid_leaf solid_air bogie fork swing_arm
//        wheel 62                   kg of one station
//
//    part door_fl                   a parent before its children, the root first. Then:
//        kind door                  the names of PartKind, small letters
//        on cab                     its parent; the root has none
//        at -1 1.3 2.47             centre of its box
//        half 0.05 0.42 0.5         and half its size
//        turn 0.06 0 0 0.998        the box's turn, x y z w; or  lean -0.12  about X
//        kg 42
//        of steel                   steel high_steel aluminium plastic fibreglass
//                                   laminated tempered rubber wood iron
//        strong 1                   against a plain part of its kind
//        side left                  left right
//        held hinged 18000          welded bolted hinged sliding mounted glued; N a point
//        point -1 1.05 2.97         where: one line each
//        axis 0 1 0                 what it turns about, or the way it slides
//        open 1.2                   how far
//        latch -1 1.3 1.97          where it shuts: one line each
//        latched 18000              N a latch
//
//  Reading checks the text (a word it does not know, a number missing, a
//  parent that is not there) and says which line. Whether the vehicle makes
//  sense is checkVehicleDef's to say.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "VehicleDef.h"

namespace pm {

// Every number is written as short as it reads back to the same float: a def
// written and read is the same def, and a written file is the same file.
std::string writeVehicleDef(const VehicleDef& d);
// False, and `err` = "line 12: ..." on the first mistake; `d` is then not to be used.
bool readVehicleDef(const std::string& text, VehicleDef& d, std::string& err);

bool saveVehicleFile(const std::string& path, const VehicleDef& d);
// Reads and checks: `err` is the reader's word or all of checkVehicleDef's.
bool loadVehicleFile(const std::string& path, VehicleDef& d, std::string& err);

// A vehicle by its name, the way the game and the tools ask for one. A file
// <root>/<name>.txt is that vehicle, so a new file is a new vehicle and no
// code knows of it; without a file it is the catalogue's (vehicleDef).
// Nothing by that name, or a file with a mistake: no axles, and `err` says why.
VehicleDef vehicleNamed(const std::string& name, std::string& err, const std::string& root = "assets/vehicles");
// Every name it knows: the catalogue's first, then the files', by the alphabet.
std::vector<std::string> allVehicleNames(const std::string& root = "assets/vehicles");

} // namespace pm
