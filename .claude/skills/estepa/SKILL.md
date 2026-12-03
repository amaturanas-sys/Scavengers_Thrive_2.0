---
name: estepa
description: Convenciones de SCAVENGERS THRIVE (C11 + raylib 5.5, Linux, Windows y Android). Usar antes de tocar código del juego, al diseñar sistemas y al elegir entre las skills del repo. El reglamento completo está en AGENTS.md, en la raíz.
---

# SCAVENGERS THRIVE - THEY COME FROM THE STEPPES

`AGENTS.md` (raíz) es el **único** reglamento del proyecto. Esta skill lo resume para el trabajo diario; si
algo no coincide, manda `AGENTS.md`.

## Arquitectura
- `src/sim/`: C11 puro, determinista y **sin raylib**; todo lo que tiene reglas va aquí (mundo, hidrología,
  clima, combate, sigilo, inventario, tribus, cuevas, serialización de partidas) y se prueba en
  `tests/test_main.c`.
- `src/world/`: el mundo que se ve (terreno por chunks, shaders GLSL 330 + ES 100, vegetación instanciada,
  campamentos, cuevas de voxeles).
- `src/game/`: une la simulación con raylib (entrada, cámara, audio, dibujo).
- `src/ui/`: HUD, barra rápida de 10 casillas, minimapa y menús, con la paleta de tres colores (negro carbón,
  oro viejo, rojo cinabrio).
- `src/entities/`: trabajo futuro. El rig de huesos de Kaelen y el VAT + `DrawMeshInstanced` para NPCs, monturas
  y fauna se escriben desde cero; no hay código heredado ahí.
- **Sin asignaciones por cuadro:** arreglos fijos (`*_MAX`), estructuras planas, nada de ECS genérico.
- **C11 portable:** sin VLA, sin extensiones GNU, sin `<unistd.h>` ni `<dirent.h>`, sin `M_PI`. El build es
  `-Wall -Wextra -Wpedantic` con **cero avisos** en Linux, Windows (MSVC) y Android (NDK).

## Reglas del juego
- El jugador nunca muere. Los compañeros sí.
- Toda la interfaz pasa por `T("...")` / `N_("...")`; traducciones en `assets/i18n/en.tsv`.
- Objetos nuevos: `assets/inventario.tsv`. Iconos: `tools/assets/iconos.py generar`.
- **Modelos 3D a mano:** se modelan con Canva AI + Hunyuan 3D (Higgsfield), se exportan a GLB y se dejan en su
  ruta canónica de `assets/` (skill `modelos`); se ven con `--ver <id>`.
- Partidas guardadas: al cambiar un struct que se guarda, `python3 tools/save/esquema.py`; si un campo nuevo no
  debe empezar en cero (o cambia de significado), subir la versión de su bloque y migrar en `migrate()`
  (docs/PARTIDAS.md). Los enums crecen al final.
- Ghidra solo sobre nuestros propios builds.

## Antes de subir
Rama desde `main`, pruebas, captura, docs, PR. Las reglas y el flujo están en `AGENTS.md` (§4 y §5); el
criterio de terminado es compilar con CMake/Ninja, `./build/sim_tests` con 0 fallos y una captura headless.
```sh
cmake --build build && ./build/sim_tests
python3 tools/assets/i18n.py extraer && python3 tools/assets/i18n.py check
python3 tools/assets/inventario.py check && python3 tools/assets/inventario.py doc --verificar
python3 tools/assets/animaciones.py check && python3 tools/assets/animaciones.py doc --verificar
python3 tools/assets/iconos.py check
python3 tools/save/esquema.py check
python3 tools/modelos/modelos.py check && python3 tools/modelos/test_modelos.py
python3 tools/ci/guardas.py --base origin/main
cmake -E copy_directory assets build/assets && (cd build && xvfb-run -a ./estepa --probar-partidas ../tests/partidas)
```
En un sandbox sin CMake/Ninja: compilar `src/sim/*.c` + `tests/test_main.c` con
`gcc -std=c11 -Wall -Wextra -Wpedantic -DESTEPA_SOURCE_DIR='"/ruta/al/repo"'` y correr el binario (0 fallos);
la receta completa está en `AGENTS.md` §5.

## Qué skill usar
- Diseño de un sistema o mecánica: `game-design`, `game-mechanics-designer`, `gd-design-game-loop`.
- Implementación: `engine-patterns`, `gamedev-conventions`.
- El mundo (relieve, agua, regiones, vegetación, lugares y estaciones): `mundo`.
- Lo que se ve (modelos, texturas, iconos, interfaz): `estetica`, con `modelos` y `animaciones`.
- Documentación: los documentos del proyecto van en español, en `docs/`.
