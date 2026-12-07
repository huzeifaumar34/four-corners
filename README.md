# Four Corners: Street Kings

A fixed-camera 2.5D action prototype for **PSP**, written in C99 with PSPSDK. The simulation is platform-independent and can be tested with a regular host C compiler; PSP input and rendering are kept in thin platform adapters.

## Milestones in this branch

| Milestone | Status | Implemented systems |
|---|---|---|
| M0 — Foundation | Implemented | PSPSDK entry point, exit callback, GU renderer, fixed-step loop, CI and EBOOT artifact |
| M1 — World and player | Implemented | 128×128 procedural tile city, isometric camera projection, camera smoothing, analog/D-pad movement and tile collision |
| M2 — Vehicles | Implemented | Vehicle pool, enter/exit interaction, acceleration, reverse, steering, braking and world collision |
| M3 — NPCs and combat | Implemented | Fixed NPC/projectile pools, patrol/chase AI, hostile detection, projectile hit logic, health and hit feedback |
| M3.5 — Visual and polish pass | Implemented | Batched renderer (one GPU draw call per frame), animated characters per faction, 3D cars, apartment blocks and gabled houses with windows/doors/roofs, trees, road markings, translucent buildings when they hide the player, HUD, defeat screen with restart, screen-aligned controls, roadkill, NPC sidestepping around walls |

M4 and later are intentionally not part of this implementation: mission scripting, dialogue, territory control, wanted level, economy, save/load and campaign missions remain future work.

## Controls

| Control | On foot | In vehicle |
|---|---|---|
| Analog stick / D-pad | Move (screen-aligned: up is up the screen) | Steer (left/right) |
| Triangle | Enter nearest vehicle | Exit vehicle |
| Circle | Fire | — |
| Cross | — | Accelerate |
| Square | — | Brake, then reverse while held |
| L / R | Previous / next weapon (pistol, SMG, shotgun) | — |
| Start | Pause / resume (restart after the defeat screen) | Pause / resume |

Defeated gang members fall and fade away; civilians run from gunfire (yellow `!`). A minimap in the top-right shows the whole district. Buildings turn translucent only when they really cover the player.

Driving over hostile gang members at speed takes them out. NPCs can shoot you in a vehicle too.

The current scene is a systems test district, not a campaign mission. It starts with a player, one vehicle, several ambient NPCs and a small hostile group. Combat uses simple non-graphic arcade projectiles and hit feedback.

## Build and test

### PSP build (PSPSDK)

With PSPSDK installed and `psp-config` available on `PATH`:

```sh
make clean
make
```

The output is `EBOOT.PBP`. GitHub Actions builds it inside `ghcr.io/pspdev/pspdev:latest` and publishes it as the `four-corners-eboot` workflow artifact.

### Host simulation tests

A standard C99 compiler is enough to compile and run the engine tests:

```sh
make host-test
```

Expected output:

```text
Four Corners host tests: 11/11 passed
```

The host target deliberately excludes the PSP entry point and the GU submission file (`render_psp.c`). The frame geometry itself (`src/gfx/draw_*.c`) is portable C and is covered by the tests, including a vertex-budget sweep over the whole map.

### Look without a PSP

`make preview` software-rasterises the exact triangle list the PSP submits and writes `build/preview_N.ppm`; `python3 tools/ppm2png.py build/preview_*.ppm` turns them into PNGs.

## Repository layout

```text
four-corners/
├── .github/workflows/build.yml
├── include/
│   ├── fc_game.h
│   ├── fc_draw.h
│   └── fc_renderer.h
├── src/
│   ├── main.c
│   ├── core/       # game loop state and camera
│   ├── gfx/        # portable draw-list builder + PSP GU submission
│   ├── world/      # procedural tilemap and collision
│   └── entities/   # player, vehicles, NPCs and projectiles
├── tests/
│   └── test_game.c
├── tools/          # host preview rasteriser and PPM-to-PNG converter
├── Makefile
├── PROJECT.md
└── STORY.md
```

## Technical constraints

- Fixed 1/60-second simulation step.
- Fixed-size pools; no dynamic allocation in gameplay updates.
- 128×128 tile world with 32-pixel logical tiles.
- PSP-specific rendering and input are isolated from host-testable simulation code.
- No mission runner, dialogue, economy, territory or save system is claimed as implemented.

See [PROJECT.md](PROJECT.md) for the engineering plan and [STORY.md](STORY.md) for the campaign narrative.
