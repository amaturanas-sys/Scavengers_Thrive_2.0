---
name: modelos
description: Cómo entra un modelo 3D a SCAVENGERS THRIVE (Canva AI + Hunyuan 3D → GLB → ruta canónica de assets/ → inventario.tsv → juego). Usar cuando el usuario quiera agregar o reemplazar un modelo, pase un GLB, pregunte qué medidas o qué ruta le toca, o al revisar un modelo importado.
---

# Los modelos 3D

Lo que el juego necesita de un modelo está en `assets/inventario.tsv` (medidas, `tris_max`, `rig`) y en
`assets/models/README.md` (ejes, origen, estilo). **No hay tubería externa de generación ni de descarga:** los
modelos se hacen a mano y se dejan en su ruta. Las reglas duras están en `AGENTS.md` §3.

## Pasos

1. **Elegir el id.** `python3 tools/modelos/modelos.py estado` lista lo que falta por prioridad (personas,
   animales, armas y armaduras, estructuras, el resto). `estado <id>` dice sus medidas, su presupuesto de
   triángulos y si necesita esqueleto y clips.
2. **Hacer la malla.** El flujo del proyecto es manual:
   - **Canva AI** para la imagen de referencia y para explorar la forma (hoja de tres vistas si la pieza se
     arma por partes, una sola vista si se modela de una vez).
   - **Hunyuan 3D (Higgsfield)** para la malla; se exporta a GLB.
   - Alternativa sin GPU: `tools/modelos/piezas.py` (una hoja de tres vistas → malla de pocas caras, al estilo
     PS2) o los voxeles de `tools/voxeles/`.
   - Nada de scripts de scraping ni de descarga automática de modelos de terceros: no se migraron.
3. **Dejarlo en su ruta canónica.** La ruta sale del id:
   `assets/<categoria>/<sub>/<id>.glb` (por ejemplo `estructura.vivienda.yurta_comun` →
   `assets/models/estructura/vivienda/yurta_comun.glb`; una etiqueta `formato:textura` va a `assets/textures/`).
   - **Ejes:** +Y arriba, frente a **+X**, origen en el centro de la base, en metros.
   - **Estilo:** low-poly y mate, normales duras (35°–45°); nunca decimación a ciegas, nunca un archivo de 0 bytes.
4. **Registrarlo en el inventario** (`assets/inventario.tsv`: medidas, `tris_max`, `rig`) y regenerar la lista:
   `python3 tools/assets/inventario.py doc`. `docs/INVENTARIO.md` no se edita a mano.
5. **Llevarlo al estilo del juego** (opcional, si la malla viene con textura y muchos triángulos):
   ```bash
   python3 tools/modelos/modelos.py traer <id> --archivo malla.glb --fuente otro --girar 90
   python3 tools/modelos/modelos.py bajar <id> malla.glb    # solo la conversión, en build/modelos/
   ```
   `traer` copia la fuente fuera de git, la baja a `tris_max`, aplana los colores desde la textura con una
   paleta corta, hornea la luz del sol, la escala a las medidas del inventario y la escribe en la ruta de su id.
   - `--girar G`: el frente tiene que quedar hacia **+X**.
   - `--rotar z:90`: giros previos (una espada que salió acostada y va de pie).
   - `--origen x,y,z`: el agarre de un arma o el anclaje de una pieza (m, del modelo ya escalado).
   - `--reemplazar`: pisa un modelo que ya estaba.
6. **Mirarlo en el juego**, a escala, con el jugador al lado:
   ```bash
   cmake --build build && cmake -E copy_directory assets build/assets
   cd build && xvfb-run -a ./estepa --ver <id> --frames 40 --screenshot ver.png
   ```
   La cámara lo mira de tres cuartos desde su frente (+X). Si el frente no da a la cámara, repetir con otro
   `--girar`. Mostrarle la captura al usuario.
7. **Commit** del GLB, `assets/inventario.tsv` y `docs/INVENTARIO.md`, con los chequeos:
   ```bash
   python3 tools/modelos/modelos.py check
   python3 tools/assets/inventario.py check && python3 tools/assets/inventario.py doc --verificar
   python3 tools/assets/animaciones.py check
   ```

## Personas, animales y mecanismos

Los que llevan esqueleto (`rig:humanoide`, `rig:cuadrupedo`, `rig:ave`) o clips de mecanismo
(`docs/ANIMACIONES.md`) no entran al juego sin sus clips obligatorios (el CI falla).
1. Riggearlos (Blender, o el rig compartido de `tools/modelos/rigs.py` para los animales) con el esqueleto de
   su tipo.
2. Animarlos con los clips de `docs/ANIMACIONES.md` (skill `animaciones`).
3. Traer el GLB ya riggeado: `traer <id> --archivo riggeado.glb --riggeado` (no se convierte: se valida y se
   copia; tiene que venir ya en metros, +Y arriba, frente +X, origen en los pies).

## Cascos y piezas que se calzan

`tools/modelos/patron.py` aplica la receta de un casco (de frente por su simetría, el fondo estirado hasta que
el hueco de la banda quede parejo, el borde sobre las cejas, la piel entrando unos milímetros sin asomar) y
escribe el GLB con el `tris_max` del inventario más `src/world/anclajes.inc` (`GEAR_HEAD` y
`GEAR_HELMET_FIT`). Se verifica con `python3 tools/modelos/patron.py cascos` (0 asoman) y mirándolo en el juego
de frente, de tres cuartos y de lado, en los cuatro cuerpos.

## Dependencias

`pip install -r tools/modelos/requirements.txt` (numpy, scipy, trimesh, fast-simplification, pillow). El chequeo
(`modelos.py check`) no las necesita. Pruebas: `python3 tools/modelos/test_modelos.py` (también en el CI).
