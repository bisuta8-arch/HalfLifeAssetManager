# Cross-platform material authoring

The `.mdl.json` sidecar is platform-neutral. HalfLifeAssetManager must write one shared material description for desktop and mobile game builds; do not create separate Windows and Android material files.

## Target runtime compatibility

- Windows desktop OpenGL: full PBR feature path when supported by the runtime.
- Android GLESv2: same material semantics using a GLSL ES 1.00 shader variant. The runtime may expose a lower feature tier depending on texture-unit count, precision and memory.
- Android GLESv1, Software and other legacy renderers: retain GoldSrc texture rendering and ignore unsupported PBR flags safely.

The editor should expose all six material maps (Albedo, Normal, Roughness, Metallic, AO and Emissive) and preserve all values/flags even if a particular target renderer cannot use every feature. This avoids losing material authoring data when assets are shared between PC and Android.

## Packaging guidance

Use game-filesystem-relative texture paths with forward slashes in exported material data. Ensure referenced maps are included in both desktop and Android asset packages. Avoid absolute paths from the workstation; if a selected file is outside the game asset root, the export workflow should copy it into the asset root or report that it cannot be packaged.

The original GoldSrc `.mdl` remains unchanged. Missing or unsupported sidecar data must not make the model unusable.
