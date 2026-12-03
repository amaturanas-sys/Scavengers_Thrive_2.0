---
name: animaciones
description: Las animaciones de personas y animales de SCAVENGERS THRIVE (clips hechos a mano o de un banco con licencia → esqueleto del juego → clips en el GLB). Usar cuando el usuario quiera animar un cuerpo, pase videos o clips de movimiento, o pregunte qué grabar.
---

# Animaciones

El juego elige el clip por su nombre (`src/sim/anim_index.c`) dentro del GLB del modelo; la lista de clips,
obligatorios y opcionales, por esqueleto, está en `docs/ANIMACIONES.md` (sale de `assets/animaciones.tsv`). No
hace falta tocar C para un clip nuevo del índice.

## Qué pedirle al usuario

- **Antes, los cuerpos:** los clips se pegan a un cuerpo riggeado (`personaje.base.*`, los animales con
  `rig:`). Sin él no hay dónde verlos: primero el modelo (skill `modelos`).
- **Videos de referencia** (si se anima a mano o con un retarget): una persona, de cuerpo entero, cámara fija de
  lado o en tres cuartos a la altura de la cadera, fondo liso, buena luz, ropa ajustada, 30 fps o más, de 3 a
  10 s, empezando y terminando en posición neutra; los ciclos (caminar, correr) con 3 o 4 pasos. Los videos no
  se versionan en el repo.
- **Primero lo que más se ve:** `idle`, `caminar`, `correr`, los golpes y `recibir_golpe`; después, montar y la
  vida diaria. Antes de grabar, mirar si el clip ya existe en un banco con licencia: es menos trabajo.

## La licencia

Si el juego puede venderse, cada pieza tiene que permitir el uso comercial. La decisión es del usuario; antes de
publicar, leer la licencia vigente de cada banco o modelo que se use. Los clips de un banco se pueden incluir en
un juego que se vende, pero no revender los datos de animación sueltos.

## La tubería (en una máquina con GPU o en Blender)

1. **Conseguir el movimiento** en el esqueleto de origen: a mano en Blender, o retargeteado desde un banco con
   licencia o desde un video.
2. **Llevarlo al esqueleto del juego** (Blender; los clips de un banco entran acá, desde su propio esqueleto):
   retarget al esqueleto compartido del cuerpo, corregir el pie que patina, recortar y cerrar los ciclos, 30 fps,
   la raíz en el sitio (el juego mueve al personaje). Para revisarlo con datos (ejes, pies que patinan o
   atraviesan el piso), la skill `blender-motion-state-inspection`.
3. **Exportar** un GLB del cuerpo con todos sus clips, cada uno con el nombre exacto de `docs/ANIMACIONES.md`.
4. **Traerlo:** `python3 tools/modelos/modelos.py traer <id> --archivo cuerpo.glb --fuente otro --riggeado`.
   Avisa los clips obligatorios que falten; el CI (`animaciones.py check`) falla si un modelo importado no los
   trae.
5. **Mirarlo:** `./estepa --ver <id> --screenshot ver.png` (desde `build/`), y en la partida.

## Lo que no se hace acá

Esta sesión no tiene GPU ni corre servicios de generación externos: la animación se hace del lado del usuario
(Blender, o un banco con licencia); acá se integra, se valida y se revisa.
