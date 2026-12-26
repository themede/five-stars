// Rally: the cabin, after Subaru Impreza WRX STI. Model assets/cars/stage.glb.
// Not made yet: the car has the shared dashboard until `kind` says otherwise.
template<> struct OwnCabin<CarKind::Rally> {
    static constexpr Own kind = Own::No;
    static void build(Design&) {}
    static void body(Design&) {}
};
