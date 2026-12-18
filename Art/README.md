# Rifle source

The playable pawn loads `/ArcAim/Rifle/SM_ArcRifle`. The compiled content is included. You need no art tools to play.

[Stein Games](https://stein-indie.itch.io/classic-weapons-pack) released the AK-47 mesh and textures in Classic Weapons Pack 1.5 under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The fitted GLB retains the frame, magazine, slide and trigger as separate objects, with embedded 2048 × 2048 maps. The fit adjusts scale, the charging handle and the lower magazine. The static Unreal mesh adds the ArcAim support glove and a darker material. Its muzzle lies at local X = 88.2 cm.

## Rebuilding in a scratch copy

1. Use a separate project copy with the plugin enabled. Keep existing assets backed up. The importer preserves existing packages, so start with an empty `Content/Rifle` in the scratch plugin.
2. Run Blender 5.2 in background mode with `--factory-startup --disable-autoexec --python-exit-code 1 --python /absolute/path/to/Art/export.py`. It uses the GLB, Blender's NumPy and `gauntlet.py` to write the FBX and three maps into the plugin's `Intermediate/Rifle`.
3. Enable Python Editor Script Plugin in the scratch project. Run UnrealEditor-Cmd with the project path and `-run=pythonscript -script=/absolute/path/to/Art/import_rifle.py -DPCVars="Interchange.FeatureFlags.Import.FBX=0,Interchange.FeatureFlags.Import.PNG=0" -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. The legacy importers keep source paths relative. The blue normal map uses the glTF convention and the importer flips green for Unreal.
4. Reopen the editor and run `ArcAim.Integration.DefaultRifle`. The test checks the mesh, materials, muzzle, collision settings and replacement behavior. Keep the generated packages under the same mount point.

All scripts in this folder run offline. They are separate from the runtime module.
