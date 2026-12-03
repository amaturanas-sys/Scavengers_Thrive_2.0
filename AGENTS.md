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

## 5. Consolidated Legacy Engineering Rules

Migrated from the retired `.clinerules` / `.github/copilot-instructions.md` (two byte-identical copies of the same
block, now folded here). They describe how the code was kept working through v0.18.0 and they still hold.

- **No parallel systems.** Extend the module that already does the job (`src/sim/`, `src/game/`, `src/world/`,
  `src/ui/`); never write a second implementation of the same rule. A new `.c` is declared in `CMakeLists.txt`
  (`tools/ci/guardas.py` fails the build otherwise).
- **Tests only grow.** `tests/test_main.c` never loses a test or a check: a test is retired only through
  `tests/retiradas.txt` with its reason. Every new simulation rule ships with its checks, and `sim_tests` stays at
  0 failures (2,342,820 checks at the time of this migration).
- **Generated files are never hand-edited.** `docs/INVENTARIO.md`, `docs/ANIMACIONES.md`,
  `src/game/save_schema.inc` and the icon atlas are produced by `tools/` (`inventario.py doc`,
  `animaciones.py doc`, `tools/save/esquema.py`, `iconos.py`). Change the tool or the source of truth
  (`assets/inventario.tsv`, `assets/animaciones.tsv`) and regenerate.
- **Enums are append-only.** A new value goes at the end of its enum (or just before the `_COUNT`). Saved games
  store the numbers, so reordering or removing a value breaks old `.sav` files; `guardas.py` enforces it against the
  base commit.
- **C11 portability.** No VLAs, no GNU extensions, no `<unistd.h>`, no `<dirent.h>`, no `M_PI`. The same sources
  build on Linux, Windows (MSVC) and Android (NDK), and the build is `-Wall -Wextra -Wpedantic` with **zero
  warnings**.
- **Raylib contracts.** `LoadMaterialDefault()` is called once and its material reused.
  `LoadShaderFromMemory(vs, fs)` takes the vertex source first and the fragment source second. Assets load through
  `platform_asset_path()` / `platform_asset_exists()` so they also resolve inside the APK, and shaders prefer the
  files in `assets/shaders/` with the in-memory copy as fallback.
- **World layering.** The relief belongs to the simulation (`src/sim/world.c`, `src/sim/hydro.c`): vegetation,
  decoration and props follow it and can never change it. `src/sim/` stays free of raylib.
- **`src/entities/` (VAT) is upcoming work, not legacy code.** The old `character.c` / `equipment.c` scaffold was
  deliberately excluded from this migration; Kaelen's bone rig and the VAT + `DrawMeshInstanced` path described in
  §2 are a future milestone and will be written from scratch.
- **3D assets are authored by hand.** Meshes and textures come from Canva AI and Hunyuan 3D (Higgsfield) and are
  dropped straight into the canonical `assets/<categoria>/<sub>/<id>.glb` path. No external scraping or fetching
  pipeline was migrated (`fetch_pipeline_asset.py`, `fetch_perchance_ref.py`, TRELLIS/Perchance/GRAIL skills).
- **Verification without CMake/Ninja.** Where `cmake`/`ninja` are absent (a plain sandbox), verify with direct
  `gcc`: compile `src/sim/*.c` + `tests/test_main.c` with `-DESTEPA_SOURCE_DIR='"<repo>"'` and run `./sim_tests`
  (0 failures); `gcc -fsyntax-only` the game/world/ui units against the raylib 5.5 headers (0 warnings); and run the
  Python validators (`inventario.py check`, `animaciones.py check`, `iconos.py check`, `i18n.py check`,
  `guardas.py`, `modelos.py check`). CMake/Ninja plus the Xvfb screenshot remain the reference Definition of Done in
  CI.

## 6. References

- Architecture and module map: [docs/ARQUITECTURA.md](docs/ARQUITECTURA.md)
- Model pipeline and canonical asset paths: [assets/models/README.md](assets/models/README.md)
- Water, world and gameplay design: [docs/AGUA.md](docs/AGUA.md), [docs/MUNDO.md](docs/MUNDO.md),
  [docs/GDD.md](docs/GDD.md), [docs/PLAN_TACTICO_Y_CUEVAS.md](docs/PLAN_TACTICO_Y_CUEVAS.md)
- Save format: [docs/PARTIDAS.md](docs/PARTIDAS.md)
