# PS4 world shaders

- `world_solid.vert`: position-only 3D vertex shader; applies view and projection matrices.
- `world_solid.frag`: uniform solid-color fragment shader.

These are GLSL ES 1.00 sources for the experimental `sleirsgoevy/piglet-shaders` compiler PoC. They are not precompiled PS4 PSSL binaries and are not automatically included in a PKG.

To attempt compilation, build the PoC's dependencies (Mesa3D and CLRX) and set `PIGLET_SHADER_COMPILER_DIR` to its `compiler/` directory, then run:

```sh
PIGLET_SHADER_COMPILER_DIR=/path/to/piglet-shaders/compiler bash scripts/compile-ps4-world-shaders.sh
```

The PoC is experimental and hardware-specific. Successful output still needs to be registered as entries in the OpenOrbis `scePrecompiledShaderEntries` table and validated on a real PS4. Do not treat generated binaries as compatible until the Piglet loader accepts them.
