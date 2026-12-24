# Unified .mdl.json material sidecar

HalfLifeAssetManager writes an optional `.mdl.json` file beside each GoldSrc Studio Model. The binary `.mdl` is not modified.

## Naming and migration

For `models/player/foo.mdl`, the canonical sidecar is `models/player/foo.mdl.json`.
The editor first reads this format. If it is absent, it imports the historical flat `foo.mdl.pbr.json` format. Saving writes the canonical `.mdl.json` format; the old file is left untouched as a backup.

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
