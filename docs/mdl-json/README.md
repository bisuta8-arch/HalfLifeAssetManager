# Unified .mdl.json material sidecar

HalfLifeAssetManager writes an optional `.mdl.json` file beside each GoldSrc Studio Model. The binary `.mdl` is not modified.

## Naming and migration

For `models/player/foo.mdl`, the canonical sidecar is `models/player/foo.mdl.json`.
The editor first reads `.mdl.json`, then `.mdl.pbr.json` when the canonical file is absent. The `.mdl.pbr.json` reader accepts both the current versioned v1 document and the historical flat layout. The editor can explicitly save either filename; both versioned files use the same Full PBR material contract.

## Version 1

```json
{
  "format": "xash3d_mdl",
  "version": 1,
  "model": "foo.mdl",
  "materials": [{
    "name": "default",
    "shader": "pbr",
    "textures": {
      "albedo": "materials/foo_albedo.png",
      "normal": "materials/foo_normal.png",
      "roughness": "materials/foo_roughness.png",
      "metallic": "materials/foo_metallic.png",
      "ao": "materials/foo_ao.png",
      "emissive": "materials/foo_emissive.png"
    },
    "values": { "roughness": 0.5, "metallic": 0.0 },
    "flags": {
      "useAlbedoMap": true,
      "useNormalMap": true,
      "useRoughnessMap": true,
      "useMetallicMap": true,
      "useAOMap": true,
      "useEmissiveMap": true,
      "doubleSided": false,
      "alphaTest": false
    }
  }]
}
```

Texture paths are stored as entered by the user. Runtime consumers should resolve them relative to the game filesystem, not the process working directory. Unknown fields should be ignored. Missing or invalid sidecars must never prevent the original MDL from loading.
