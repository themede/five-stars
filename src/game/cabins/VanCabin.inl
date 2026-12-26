// Van: the cabin, after Mercedes-Benz Sprinter. Model assets/cars/cargo.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Van> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
