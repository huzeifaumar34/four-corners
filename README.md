# Four Corners: Street Kings

A fixed-camera 2.5D action prototype for **PSP**, written in C99 with PSPSDK. The simulation is platform-independent and can be tested with a regular host C compiler; PSP input and rendering are kept in thin platform adapters.

## Milestones in this branch

| Milestone | Status | Implemented systems |
|---|---|---|
| M0 — Foundation | Implemented | PSPSDK entry point, exit callback, GU renderer, fixed-step loop, CI and EBOOT artifact |
| M1 — World and player | Implemented | 128×128 procedural tile city, isometric camera projection, camera smoothing, analog/D-pad movement and tile collision |
| M2 — Vehicles | Implemented | Vehicle pool, enter/exit interaction, acceleration, reverse, steering, braking and world collision |
| M3 — NPCs and combat | Implemented | Fixed NPC/projectile pools, patrol/chase AI, hostile detection, projectile hit logic, health and hit feedback |

M4 and later are intentionally not part of this implementation: mission scripting, dialogue, territory control, wanted level, economy, save/load and campaign missions remain future work.

## Controls

| Control | On foot | In vehicle |
|---|---|---|
| Analog stick / D-pad | Move | Steer and accelerate/reverse |
| Triangle | Enter nearest vehicle | Exit vehicle |
| Cross | Fire | — |
| Square | — | Brake |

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
Four Corners host tests: 4/4 passed
```

The host target deliberately excludes PSP-specific entry-point and GU-renderer files.

## Repository layout

```text
four-corners/
├── .github/workflows/build.yml
├── include/
│   ├── fc_game.h
│   └── fc_renderer.h
├── src/
│   ├── main.c
│   ├── core/       # game loop state and camera
│   ├── gfx/        # PSP GU renderer
│   ├── world/      # procedural tilemap and collision
│   └── entities/   # player, vehicles, NPCs and projectiles
├── tests/
│   └── test_game.c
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
