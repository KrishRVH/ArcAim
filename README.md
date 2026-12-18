# ArcAim for Unreal Engine

**Drop VALORANT-style movement and gunplay into your own Unreal game.** ArcAim is an independent C++ plugin built to emulate the feel of counter-strafing, jump peeks, tap firing and committing to a spray. Run sideways, tap the opposite key and fire as you slow down. Your speed at the instant you shoot affects where the shot lands.

![The included rifle in the Unreal test range](Docs/Hip.png)

*The screenshot shows the rifle in a test project. The range, sound, target stats and ammo panels belong to that project. The plugin provides the rifle, crosshair, tracers and data to build your own HUD.*

Use the playable pawn for a quick start or keep your own character and add the component. Both use a 128 Hz simulation, seeded recoil and spread, a separate first-person lens and per-shot telemetry. The included AK-style rifle is cosmetic. The Vandal-style profile controls timing and handling.

**Tested on Unreal Engine 5.9, Windows x64, local play.** You need a C++ build toolchain. For a Blueprint-only project, add a C++ class first so Unreal can compile the plugin. Other engine versions and platforms are unverified. There are no external services, trainer installs or input mapping assets to configure.

## Start with the included pawn

1. Close the editor. Unzip the [plugin kit](https://github.com/KrishRVH/ArcAim/releases/latest) into your project's `Plugins` directory or clone the repository into `Plugins/ArcAim`. Check that `ArcAim.uplugin`, `Source` and `Content` sit together inside `Plugins/ArcAim`. Compile the project's editor target, reopen the editor and enable **Arc Aim** under Plugins if needed. C++ consumers add `"ArcAim"` to their module dependencies.
2. Set **Default Pawn Class** to **Arc Aim Pawn** in your game mode. Use a Player Start above a floor blocking **Pawn**, with the standard player controller, game input and HUD enabled. The root is a unit-scale capsule. The pawn reads keys directly, so avoid also applying look or movement from another controller.
3. Play with WASD, Shift to walk, Ctrl to crouch, Space to jump, left click to fire, right click to toggle focus and R to reload. The component exposes hold mode, default walking, inverted Y, sensitivity and the profile. Its default sensitivity is 0.35.
4. The pawn starts with a textured rifle and glove. For a replacement, disable **Use Default Rifle**, attach your model to `ModelRoot` facing +X, mark its visible primitives **First Person**, disable collision and place `Muzzle` at the barrel tip. A separate mesh under `ModelRoot` at BeginPlay also takes priority. Use `OnShot` for your own audio and effects.

[See the focused view](Docs/Focus.png). The rifle uses procedural sway, recoil and reload motion with a static mesh. It has no separate hand or magazine animation. The HUD exposes ammunition through `GetAmmoReadout` for your own UI.

The stock pawn registers with the local HUD's actor overlays while possessed. A custom C++ HUD overriding `DrawHUD()` should call `Super::DrawHUD()` to render these overlays. The pawn moves with swept capsule queries, slides against walls, steps over low obstructions and checks floors and ceilings. It applies a heavy movement tag on incoming damage and the lighter through-cover tag on `UArcAimCoverDamage`. Disable `bTagOnDamage` to choose your own tag in the receiving game. The pawn is for local play. A multiplayer project supplies replication, prediction and server validation.

## Use a custom pawn

The component leaves your existing art and input setup alone. To use the bundled viewmodel, add `UArcAimRifleComponent` under the camera, set the muzzle to local X = 88.2 cm and pass `UArcAimRifleComponent::FitRifle(View, Aim->Focus)` to `PresentView` in place of `View`. Skip the fit step for your own mesh. Units are centimetres, seconds and degrees.

Call `ResetAim(Seed)` at round start and `ResetMovement(Feet, bGrounded)` at spawn or teleport. `Feet` is the bottom of the capsule. Keep a separate input rotation, initialized from the spawn direction. The C++ calls below also have Blueprint equivalents.

```cpp
TArray<FArcAimPulse> Pulses;
const auto Input = UArcAimComponent::ReadInput(PC);
BaseAim = Aim->AdvancePlayer(DeltaSeconds, BaseAim, Input, Pulses);
PC->SetControlRotation(BaseAim);
SetActorLocation(Aim->Motion.Feet + FVector::UpVector * Aim->Profile.HalfHeight);
Camera->SetWorldLocation(Aim->EyeLocation());
const FArcAimView View = Aim->BuildView(BaseAim, AspectRatio);
UArcAimComponent::PresentView(View, Camera, ModelRoot);
for (const auto& Pulse : Pulses)
{
    Aim->ResolveShot(Pulse, FArcTracerPool::ProjectMuzzle(Camera, Muzzle));
}
```

- Run this once per frame, including idle frames. Disable camera pawn-control rotation. Draw `Aim->DrawTracers(Canvas, Camera, Muzzle)` from the HUD and center the crosshair at `View.ReticleUV` times the viewport size. The included pawn already does both.
- For remapped controls, fill `FArcPlayerInput`. Move is local forward/right. Mouse counts are raw right/up with no time multiplier. Supply pressed edges and held states separately. Keep the returned base rotation between calls. Camera feedback and pending mouse preview belong only to the rendered view.
- Bind the optional C++ `SurfaceProbe` for a custom height field. Return world floor and ceiling heights and footprint clearance at the proposed feet. `MuzzleBlocked` can test the small cosmetic muzzle offset against custom geometry. A component without a world or a probe uses a flat floor at Z = 0.
- Existing movement systems can call `ApplyLook` and `AdvanceAim` instead. Supply post-collision speeds, airborne state, full crouch and the resolved focus state. Use `Pulse.DirectionFor(BaseAim)` and your eye origin on this path. `TracePulse` performs a query without applying damage or recording a shot.

## Hits, tracers and telemetry

The default shot is instantaneous. Its cosmetic streak closes toward the impact. `ResolveShot` traces **Visibility**, ignores the owner, applies point damage when enabled and records the result. Pawns and actors tagged `ArcAim.Target` receive body hits. The bone `head` and primitive component tags `ArcAim.Head`, `ArcAim.Legs` and `ArcAim.Shield` select other hit regions. A shield registers a hit for zero damage. Untagged world geometry stops the ray. Single, convex components can opt into penetration with `ArcAim.Glass`, `ArcAim.Light`, `ArcAim.Medium`, `ArcAim.Dense` or `ArcAim.Heavy`.

For a custom resolver, consume each pulse's world `Origin` and `Direction` and call `RecordShot` once with the final `FArcImpact` and projected muzzle. Pass damage accepted after shields, armor and remaining health. `DamageFor` and `FArcShotPath` support custom hit regions and ordered cover intervals. Use one resolver per pulse.

`OnShot` and `RecentShots` expose the firing tick, chain index, spread, movement error, recoil, random cone, direction and impact. History holds one magazine, capped at 128 samples. `Tally` accumulates all shots, hits, headshots and damage until reset. Accuracy is hits per shot. Headshot rate is heads per hit.

The default load is 25 rounds plus 50 in reserve. Enable `bTrainingReserve` for the trainer's repeated full refills with unchanged reserve display. Set `bAutoReload` off for manual reloads. A fixed seed reproduces a sequence. Pass a session seed to `ResetAim` when variation across rounds is desired.

Use `GetAmmoReadout` for the HUD. It shows the incoming magazine and remaining reserve at `ReloadDisplaySeconds` (1.5 s, tick 192). As in AimPro, the actual refill and firing unlock wait for `ReloadSeconds` (2.5 s, tick 320). Use `ReloadLeft` to track readiness. A display cue beyond a custom reload duration is clamped to completion.

Run the `ArcAim.` automation group in Unreal to verify the integration. See [reference notes](Reference.md) for the measured settings, test cases and limits.

## License and credits

The plugin code, scripts and documentation use the [MIT license](LICENSE). Commercial use is welcome. Keep the copyright and license notice with copies or substantial portions of the software.

The AK-47 and its textures come from [Stein Games' Classic Weapons Pack](https://stein-indie.itch.io/classic-weapons-pack) under [CC0 1.0](Art/Stein-Games-CC0.txt). The rifle was fitted for first-person use. The original glove and material setup are included under MIT. [Editable art and import instructions](Art/README.md) are included for contributors.

ArcAim has no affiliation with Riot Games or Epic Games. VALORANT is a trademark of Riot Games. No Riot assets, trainer scripts, Unreal Engine source or engine binaries are included. Unreal Engine use is subject to [Epic’s license](https://www.unrealengine.com/eula/unreal).
