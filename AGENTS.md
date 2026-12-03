# SCAVENGERS THRIVE (`estepa`) — Master Engineering & Architecture Rules

## 1. Core Tech Stack & Build Targets
- **Language & Engine:** Strict C11 (`-Wall -Wextra -Wpedantic`) + Raylib 5.5 + CMake + Ninja.
- **Target Platforms:** Desktop (Linux/Windows) and Android NDK (`libestepa.so`).
- **Localization (i18n):** Wrap all user-facing strings in `T("...")` or `N_("...")` backed by `assets/i18n/en.tsv`.

## 2. Strict Directory Architecture
- `src/sim/`: Pure deterministic C11 simulation (world, hydrology, climate, combat, stealth, inventory, tribes, caves, save serialization). **STRICTLY FORBIDDEN** to `#include "raylib.h"` or any rendering header here.
- `src/world/`: 3D world rendering (chunked terrain, dual GLSL shaders, instanced vegetation, procedural nomad camps, voxel caves).
- `src/entities/`: Hybrid character/creature rendering:
  - **Bone Rig (Skeletal):** Exclusively for the protagonist (**Kaelen**) with modular equipment sockets.
  - **Vertex Animation Textures (VAT) + `DrawMeshInstanced`:** For all NPCs, mounts, and fauna (encoding vertex ID in `UV.x` and decoding RGB8 via `vatPositionMin` + `rgb * vatPositionExtent`).
- `src/game/`: Integration layer connecting `src/sim/` state to user input, camera, audio, and rendering.
- `src/ui/`: HUD, 10-slot quickbar, minimap, and menus using a strict 3-color palette: Charcoal Black, Aged Gold, and Cinnabar Red.
- `tests/`: Deterministic unit & save-compatibility tests (`sim_tests`) registered in `ctest`.
- `tools/`: Python 3 automation scripts for procedural generation, asset manifest validation (`assets/inventario.tsv`), and headless screenshot verification (`xvfb-run`).

## 3. Non-Negotiable Performance & Memory Rules
- **ZERO MALLOC IN LOOPS:** Never call `malloc`, `calloc`, or `realloc` inside simulation update or render loops. Use static fixed-capacity arrays with explicit `*_MAX` constants.
- **DUAL SHADER PARITY:** Every shader must exist in both `assets/shaders/glsl330/` (Desktop) and `assets/shaders/glsl100/` (Android/GLES2). Always declare `precision highp float;` for world-space vertex positions in `glsl100` to prevent precision jitter on mobile GPUs (Mali/PowerVR).
- **3D ASSET STANDARDS (`.glb`):**
  - Origin strictly at the base `(0, 0, 0)`, forward axis facing `+X`, real-world metric scale.
  - Preserve hard normals (`35°–45°`) to maintain the sculpted low-poly Eurasian Steppe "Animal Style" aesthetic; never apply blind mesh decimation.
  - Never commit or reference 0-byte placeholder files. Every asset must be registered in `assets/inventario.tsv` and pass `python3 tools/assets/inventario.py check`.

## 4. Git, CI/CD & Verification Workflow
- **Branching:** Never push directly to `main`. Create a dedicated feature branch (`feat/<milestone-name>`) for each task and open a Pull Request.
- **Definition of Done:** Before completing any task, compile cleanly with CMake/Ninja, run `./build/sim_tests` (0 failures), and verify visual output via headless screenshot (`xvfb-run -a ./build/estepa --frames 60 --screenshot shot.png`).
