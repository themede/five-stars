// Cuneo: the cabin, after Lamborghini Countach LP500 S. Model assets/cars/cuneo.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Cuneo> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
