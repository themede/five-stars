// Arco: the cabin, after Lamborghini Countach LPI 800-4. Model assets/cars/arco.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Arco> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
