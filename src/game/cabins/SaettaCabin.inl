// Saetta: the cabin, after Lamborghini Gallardo, 2004. Model assets/cars/saetta.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Saetta> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
