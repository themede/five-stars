// Muscle: the cabin, after Dodge Challenger. Model assets/cars/v8.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Muscle> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
