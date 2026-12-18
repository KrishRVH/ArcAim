# Arc Aim reference notes

The target is the feel of VALORANT-style tactical gunplay. The numerical reference is an AimPro trainer profile with start-of-shot sampling. These are independent measurements of the trainer. They make no claim to exact parity with any live game patch.

## Reproducing the checks

- In the editor's Automation window, run all tests under `ArcAim.`. They include standalone movement, shot and recoil checks as well as a generated collision world and a possessed pawn.
- Golden values in the movement, input and recoil tests were sampled from the reference calculations independently of the C++ implementation. The flat-floor fixture starts at rest, facing forward, with explicit shot seed 19. Multiply metres by 100 and map the trainer's forward, right and up to Unreal +X, +Y and +Z. Tick 1 is the first simulated step. A pulse records the state immediately before its own impulse.
- Compare numerical samples at the specified ticks. The tests permit floating-point rounding, typically 0.0001 in the reported units and 0.000001 on unit rays. Deadlines and state transitions are exact integer checks. No trainer code, assets or running service are needed for the tests.

## Changes from Arc Aim 1.1 and the original host

| Area | Earlier behavior | Current behavior |
| --- | --- | --- |
| Time | A partial final movement step per frame and a separate continuous trigger clock | One 128 Hz accumulator with eight catch-up steps per rendered frame. Carry fractional fire deadlines. |
| Controls | Host-side key polling, toggle and per-frame look | Press edges survive short frames. A click retains its own count sample. The view previews undrained motion. Hold and toggle both work. |
| Ground travel | Ground helper in the plugin, movement loop and terrain in the host | A single motion state covers acceleration, coasting, reversing, speed limits, gravity, tags, collision and the eye. |
| Crouch and jump | Host eye descended to 111 cm. Crouching blocked jumps. Air steering used a sign test. | Eye descends to 135 cm. Crouch reduces takeoff by up to 2.5%. Air steering depends on heading, input axes and speed. |
| Landing | A flat 0.7° error and no landing speed curve | A temporary 70% of the 10° air term adds to live movement error. Landing speed uses actual fall and ascent. |
| Tags | No player movement response | Three response curves with strength priority, air drag, paused airborne timers and a distinct error override. |
| Accuracy | Instantaneous thresholds and crouch error normalized to run speed | Delayed run exit, crouch-speed normalization, stability-dependent decay and separate pitch and yaw gains. |
| Trigger | Rate and load size were already close. Manual reload and a host override of 975 spare rounds | Tick deadlines, 25 loaded, 50 spare, automatic empty reload, late ADS buffering and an optional constant training reserve. |
| Spray | Simplified curve points, a different random stream and additive yaw/pitch offsets | Cubic keys, protected switch draws, eased direction changes, independent tap penalty and tangent-plane cone sampling. |
| Camera | Partial follow and approximate pose | Separate view pop, model punch, sight rotation, two fixed-step springs and a separate model recovery clock. |
| Projectile | Project-specific eye trace and a 110 ms HUD streak whose front travelled forward | Immediate eye query, opt-in cover, one tick of tracer delay, fixed impact and a closing tail. The first-person muzzle is projected with its own lens. |
| Statistics | A host tally and tracer pool | Per-round samples, bounded tracer pool, hit and headshot rates and actual damage on the component. |

## Motion and input

The ground response starts with the current speed limit divided by 675. Multiply acceleration 3,675 cm/s², minimum friction 900 cm/s² and release braking 3,000 cm/s² by that ratio. The proportional friction coefficient is 4.75. Apply the larger of proportional and minimum friction, add braking only with no input, then accelerate along a normalized wish direction. Excess speed decays by up to 1,300 cm/s². Focus multiplies ground speed by 0.76.

| Stance | Speed in cm/s | Acceleration | Friction | Minimum friction | Braking |
| --- | ---: | ---: | ---: | ---: | ---: |
| Run | 540 | 1 | 1 | 1 | 1 |
| Walk | 324 | 0.55 | 0.9 | 1.45 | 0.55 |
| Crouch | 189 | 0.5 | 1.55 | 1.55 | 1 |

- Crouch interpolates over 275 ms from 175 to 135 cm. The full crouch accuracy state starts at tick 36. A release changes stance immediately while the eye rises. The reference movement capsule has radius 42, half-height 98, step height 45 cm and a walkable slope limit of 44.765°.
- A standing jump reaches 115 cm in 337.5 ms. Use 230 / 0.3375 cm/s at launch and 230 / 0.3375² cm/s² downward, integrating average vertical speed. A flat-floor jump peaks at tick 43 and touches down at tick 87. A fully crouched jump lasts 85 ticks.
- Air acceleration uses four times the ground acceleration with 0.45 control, doubled below 25 cm/s. Counter-steering at 150° or more halves it. A diagonal between 45° and 90° can add perpendicular speed. New speed along the wish direction caps at 75 cm/s. Retained momentum has a 594 cm/s soft limit.
- Falls over 5 cm scale the landing response by the fall in metres capped at one, and by fall over ascent capped at one when ascending. A full landing holds normal speed for about 15 ms, reaches 50% by 50 ms, stays there until 250 ms and recovers by 500 ms.
- Heavy, distant and through-cover tags begin at 27.5%, 70% and 75% speed and expire after 750, 500 and 350 ms of grounded time. The drag coefficients on a tagged jump are 0.85, 0.85 and 0.15. The initial speed fraction must reach 0.25 and the current fraction 0.15 to override run or walk error with 5°.
- Raw counts turn by 0.07° times sensitivity. Pitch clamps at ±89.9°. At sensitivity 0.35, a thousand counts turn 24.5°, or 19.6° focused with default zoom sensitivity. The world lens holds 103° for the first 60% of a 150 ms zoom, reaches 82.4° at 16:9 and returns over 100 ms. Model FOV travels from 70° to 55.2°. Sight alpha has independent 150.251 and 100.251 ms travel times.

## Firing, error and feedback

- Fire at 9.75 rounds/s from the hip and 8.775 focused. A held burst starts on tick 1 and empties at tick 317 or 352. Reload takes 320 ticks. Toggle requests during the final 32 ticks resume focus after the lock. The magazine clock keeps running while the trigger is held.
- Walking error starts at 27.5% of run speed, rises to 5° at 60.1%, then gives way to the 6° run state above 325 cm/s. A sustained run delays the return to walk for 40 ms. Crouch error ramps to 0.8° between 29% and 30% of crouch speed. Air adds 10°. The landing term lasts 225 ms. On a stationary landing the total movement error falls from 9.15625° to 7° before clearing.
- Base spread grows from 0.25° to 1°, or 0.1575° to 1.02° focused. Crouch scales the weapon term by 0.85. The cone radius uses a random fraction raised to 0.52 for run or air and 0.75 otherwise. The random draw order matters even before the first possible yaw reversal.
- The vertical anchors after the first seven impulses are 0.4°, 0.9°, 2.24°, 3.58°, 4.92°, 6.26° and 7.6°. The subsequent nonuniform cubic keys and horizontal curve are in `ArcAimRecoil.cpp`. At stability six the reversal chance starts accumulating 0.1 per impulse, scaled by 1.5 for run or air and 0.67 for crouch. A switch lasts 600 ms. ADS multiplies recoil gains by 0.7.
- The impulse interpolates over the interval to the next scheduled tick. Recovery grows from 25 ms to 375 ms by stability six. A tap during recovery adds the squared recovery fraction divided by six to the next impulse. The bank resets after 375 ms without a shot.
- The view follows half of aiming recoil plus transient pop. The projected sight uses 80% of the pop. Model springs use stiffness 600 and 220, damping ratios 0.75 and 0.68, and target gain 0.75. Hip kick reaches 4 cm and ADS punch reaches 5 cm. The model uses a rounded shadow interval independently of the shot scheduler.
- Vandal hits resolve immediately. Body, head and leg values are 40, 160 and 34. The material budget is 100. Successive wall intervals include the gap charged at the previous density. Damage multipliers at 1, 25, 50 and 99 spent are 0.9, 0.6, 0.5 and 0.3.
- A tracer begins 10 cm forward of the visible muzzle after one simulation tick. It ends on the resolved impact or extends 100 m on a miss. Its tail moves at the greater of 200 m/s and span divided by 25 ms. Its half-width is 2 cm. The stability-indexed brightness cycle is 1, 0.1, 0.02, 0.02 with per-tick alpha between 0.8 and 1.

## Integration boundaries

Unreal capsule sweeps and the optional terrain probe replace the trainer's triangle solver. Individual levels define navigable geometry and hit regions. The standard resolver uses one final target, a configurable 1 km query limit and explicitly tagged convex cover. Custom resolvers can handle additional gameplay objects on the ray. A game decides how to apply armor and limit overkill. The default finite reserve is a gameplay choice. The training reserve option reproduces the trainer's repeated magazine refills.

The view model uses the measured springs and kick timing with a procedural transform for the supplied static mesh. The included rifle, support glove and Unreal materials are independent of the simulation. No trainer meshes, textures, animations or scripts are distributed.
