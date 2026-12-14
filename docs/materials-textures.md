# Materials and textures foundation

The scene model now stores reusable material and texture assets.

## Material data

- RGBA base color.
- Optional base-color texture reference.
- Roughness and metallic scalar properties, validated to the normalized range.
- Mesh renderer components can reference a material asset.

## Texture data and import

- CPU-side RGBA8 texture storage with bounded dimensions and byte-count validation.
- Bilinear UV sampling with repeat wrapping.
- P3 (ASCII) and P6 (binary) PPM import, limited to 8192 x 8192 and 16,777,216 pixels.
- A generated checker texture is assigned to the default cube and new mesh primitives.
- The Properties panel exposes base color, roughness, metallic, checker enablement, and a path field for importing PPM textures.

## Viewport integration

The software rasterizer carries UVs through near-plane clipping and uses perspective-correct interpolation before sampling the assigned base-color texture. The material base color modulates the sampled texture. This remains a lightweight preview path; roughness and metallic are stored and editable but do not yet drive physically based lighting.

## Limitations

- PPM is the only imported image format in this foundation.
- No mipmaps, anisotropic filtering, GPU texture cache, normal maps, alpha blending, or PBR lighting yet.
- The software viewport samples textures on the CPU, so texture-heavy scenes need profiling on the Intel HD Graphics 4000 target.
