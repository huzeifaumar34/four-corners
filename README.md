# Four Corners: Street Kings

**PSP 2.5D action game prototype** built in C99 with PSPSDK, following `STORY.md` and `PROJECT.md`.

## Implemented milestones

| Milestone | Status | Included |
|---|---|---|
| M0 — Foundation | Implemented | PSP entry point, exit callback, GU renderer, GitHub Actions EBOOT build |
| M1 — World and player | Implemented | 128×128 tile world, smooth top-down camera, collision, analog/D-pad movement |
| M2 — Vehicles | Implemented | Enter/exit, arcade acceleration, reverse, steering, braking and world collision |
| M3 — NPCs and combat | Implemented | Patrol/chase AI, hostile detection, fixed projectile pool, health and hit feedback |

M4+ systems (mission runner, dialogue, territory, wanted level, economy, saves and campaign content) remain pending.

## Controls

| Input | On foot | In vehicle |
|---|---|---|
| Analog stick / D-pad | Move | Steer and accelerate/reverse |
| Triangle | Enter / exit nearest car | Exit car |
| Cross | Fire | — |
| Square | — | Brake |

The current scene is a playable systems prototype, not the first campaign mission. It starts in a Skid Row test district with one vehicle and a small group of ambient/hostile NPCs.

## Build

Every push to `main` builds the PSP executable in the official `ghcr.io/pspdev/pspdev` container. Download the `four-corners-eboot` artifact and open `EBOOT.PBP` in PPSSPP Gold.

With PSPSDK installed locally:

```sh
make clean
make
```

Run portable simulation tests with a regular C compiler:

```sh
make host-test
```

Expected output: `Four Corners host tests: 4/4 passed`.

## Layout

```text
four-corners/
├── .github/workflows/build.yml
├── Makefile
├── PROJECT.md
├── STORY.md
├── README.md
├── assets/                 # PSP XMB icon and splash image
├── include/fc_game.h
├── src/
│   ├── main.c
│   ├── core/               # simulation and PSP input adapter
│   ├── gfx/                # GU renderer
│   ├── world/              # procedural tile world and collision
│   └── entities/           # player, vehicle, NPC and projectile systems
└── tests/                  # host-side simulation tests
```

## Technical notes

- Fixed 1/60 s simulation step.
- 128×128 grid with 32 px tiles (16 KiB tile storage).
- Fixed-size entity pools; no dynamic allocation in gameplay updates.
- Visible tile region is rendered around the camera; no streaming/chunk allocator yet.
- Untextured GU geometry keeps the prototype independent of external art assets.
- PSP-specific input/rendering are isolated from the host-testable simulation.

## Next

M4 should add the data-driven mission runner, dialogue events, shared story state and Act 1 missions.