// OwnCabin.inl - which cars have a cabin of their own (docs/vehicles/CABINS.md).
//
// Included inside pm::cityCar by CarDesign.inl. One file per car, and nothing about
// a car outside its file: a car whose file says Own::No keeps the shared dashboard.
// PM_ONE_CABIN=<CarKind id> compiles a single car's file and leaves the others out,
// so that several people can work in one folder at a time (tools/cabins/cabin.mjs).
enum class Own {
    No,         // not made yet: the shared seats and dashboard
    OnFloor,    // the shared floor, toe board and bulkhead, everything else is build()'s
    Whole       // nothing shared: a complete cabin, floor and bulkhead included
};
template<CarKind> struct OwnCabin {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}   // the near model: seats, dash, doors' inside, rim, dials
    static void body(Design&) {}    // after the outside is fitted, near and traffic model alike
};
#ifndef PM_ONE_CABIN
#define PM_ONE_CABIN -1
#endif
#define PM_CABIN_ALL (PM_ONE_CABIN < 0)
#if PM_CABIN_ALL || PM_ONE_CABIN == 0
#include "HatchbackCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 1
#include "HotHatchCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 2
#include "SportsCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 3
#include "MuscleCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 4
#include "RallyCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 5
#include "VanCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 6
#include "EVCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 7
#include "SedanCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 8
#include "WagonCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 9
#include "SUVCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 10
#include "BoxTruckCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 11
#include "CityBusCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 13
#include "ArcoCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 14
#include "CuneoCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 15
#include "SaettaCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 27
#include "SoraCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 28
#include "RegentCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 30
#include "VectorCabin.inl"
#endif
#if PM_CABIN_ALL || PM_ONE_CABIN == 31
#include "SummitCabin.inl"
#endif

template<class F,size_t... K> void withCabin(CarKind kind,const F& f,std::index_sequence<K...>) {
    ((int(kind)==int(K) ? f(OwnCabin<CarKind(K)>()) : void()), ...);
}
template<class F> void withCabin(CarKind kind,const F& f) {
    withCabin(kind,f,std::make_index_sequence<size_t(CarKind::Count)>());
}
inline Own ownCabin(CarKind kind) {
    Own own=Own::No;
    withCabin(kind,[&](auto car){own=decltype(car)::kind;});
    return own;
}
inline void buildOwnCabin(Design& d) {
    d.m.live.on=true;
    withCabin(d.kind,[&](auto car){decltype(car)::build(d);});
}
inline void fitOwnBody(Design& d) { withCabin(d.kind,[&](auto car){decltype(car)::body(d);}); }
