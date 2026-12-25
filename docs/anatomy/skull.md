# Skull and neck (session anat-skull)

## Marks for the neighbours

All marks are in `landmarks.inl`; the head ruler is `skull_frame.inl` (`HeadFrame`): millimetres, x from the midline,
y above the Frankfurt plane (world y 1.673), z forward. `HeadFrame(female).toWorld(...)` gives metres, for man and woman.

| Mark | What |
| --- | --- |
| `eye` | centre of the eyeball, radius 12 mm (the woman's is new: 1.2 mm nearer the midline, 1.5 mm back) |
| `orbit_top/in/low/out`, `orbit_top_in/top_out/low_in/low_out` | eight points of the socket rim |
| `nasion`, `rhinion` | upper and lower end of the nasal bones on the midline |
| `nose_top/side/low`, `nose_spine` | the nose opening and the spine under it |
| `prosthion`, `infradentale` | edge of the tooth-bearing bone, upper and lower |
| `bite_front/canine/premolar/molar/back` | the line where upper and lower teeth meet; the bone ends about 9 mm above and below |
| `chin_front`, `chin` | most forward and lowest point of the chin |
| `malar`, `zygoma` | front of the cheekbone; widest point of its arch |
| `ear_canal`, `mastoid`, `jaw_angle`, `jaw_condyle`, `jaw_coronoid`, `jaw_canal` | |

Moved against the foundation: `vertex` (1.805 to 1.796, this is bone, the scalp adds 6 mm), `inion`, `mastoid`, `jaw_angle`,
`chin`, `zygoma`, `hyoid`, `larynx`, and the woman's `eye`.
