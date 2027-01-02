# CGX07 — native PICA shader skips exactly black specular contribution

Built on CGX06 normal deferral. The actual PSP GE lighting decoder converts
specular colors from three unsigned 8-bit components divided by 255; the
renderer uploads alpha zero and uploads the entire zero vector for light
types without specular components. In that bounded domain a dot product of
the color with itself is exactly zero iff the color is black: nonzero
components are at least 1/255, well above PICA float24 underflow. The original
shader still executes its complete specular computation for black lights,
then multiplies by zero. The software PICA model's multiplication rule
explicitly gives zero when either factor is zero. The opt-in variant checks
the actual uploaded uniform at the existing light index; for black color,
it performs the original accumulator's equivalent add-zero, including its
rounding/sign effect, instead of the specular sequence. All nonzero colors
execute the original specular sequence unchanged. No material, effect,
light enable, texture, geometry, resolution or gameplay adjustment.

Pinned CGX06 shader SHA c45a9751e8375e9a6e87c9a3cca25ba31a49742ffba2c22840801d6d99016faf.
Candidate source SHA52e560e95d0f9ff5edd329a55c483cb8dffdf028bf01d21a7f513396f93624ef.
Actual picasso assembled 1592-byte SHBIN SHA e758819193ed36f7723c2f7cc308d44c640e6c21a3906d5539d556b7e1ce05fd;
uniform header identical to CGX06. Source CMake opt-in PSP_CGX07 OFF requires CGX06.

Host model 10,240 byte-exact actual assembled-shader outputs, 6,896 zero specular
and 3,344 nonzero *active synthetic* light contributions. All 512 original bool
combinations: unlit rigid and unlit skin instruction counts unchanged;
lit rigid 410,880→387,648; lit skin 518,400→496,288. These are software PICA
interpreter instruction counts, not physical GPU execution time or game FPS.
Actual ARM11 shader-only link passed; original real replay and clean relative test still required. No user game data,
original audio or generated game code included.

Azahar's optional GPU completion timing emulation is useful for sensitivity
tests but its author explicitly warns 3D draw timing is the least accurate
part of the model (https://github.com/azahar-emu/azahar/pull/2095). Keep actual
physical New3DS GPU timing distinct from emulated measurements.
