# Modelos del juego

Cada objeto de [`assets/inventario.tsv`](../inventario.tsv) tiene una ruta fija, derivada de su id:

| Id | Archivo |
|---|---|
| `estructura.vivienda.yurta_comun` | `assets/models/estructura/vivienda/yurta_comun.glb` |
| `accesorio.tatuaje.lobo` (etiqueta `formato:textura`) | `assets/textures/accesorio/tatuaje/lobo.png` |

Mientras el archivo no existe, el juego dibuja un **marcador**: una caja del color de la categoría, con las medidas del inventario y una línea roja hacia el frente. Al dejar el modelo en su ruta, el juego lo usa solo; no hace falta tocar código.

Lista completa y avance: [docs/INVENTARIO.md](../../docs/INVENTARIO.md).

## La tubería (v2): Canva AI + Hunyuan 3D (Higgsfield)

Los modelos se hacen a mano; no hay raspado ni descarga de terceros:

1. **Concepto y vistas ortográficas** en **Canva AI** (frente, perfil y planta, con fondo plano).
2. **Malla `.glb`** generada con **Hunyuan 3D (Higgsfield)** a partir de la vista principal.
3. **Geometría**, según `AGENTS.md` §3: origen en la base `(0, 0, 0)`, frente a `+X`, escala métrica real,
   normales duras conservadas (35°–45°, nunca decimación a ciegas) y ningún archivo de 0 bytes.
4. **Colocación directa** en la ruta canónica de su id:
   `assets/models/<categoria>/<subcategoria>/<nombre>.glb`.
5. **Registro** en `assets/inventario.tsv` (`estado` → `importado`; después, `refinado`) y
   `python3 tools/assets/inventario.py doc` para regenerar `docs/INVENTARIO.md`.

Si el GLB llega descentrado, con el frente en otro eje o por encima de `tris_max`, `modelos.py traer --archivo` lo
normaliza en local, sin bajar nada:

```bash
python3 tools/modelos/modelos.py traer <id> --archivo <local.glb> --girar 90
python3 tools/assets/inventario.py doc
./build/estepa --ver <id> --screenshot ver.png   # desde build/: el modelo de cerca, con el jugador al lado
```

`traer` deja el resultado en la ruta de su id, marca el objeto como `importado`, anota el sha256 del archivo y los
parámetros de la conversión en el manifiesto de procedencia (carpeta de trabajo local, fuera de git) y corre los
chequeos. Lo que necesita esqueleto y clips queda guardado aparte, sin entrar al juego, hasta tenerlos: se trae
después con `--riggeado`. `python3 tools/modelos/modelos.py check` (también en el CI) revisa triángulos, medidas,
base y texturas.

## Cómo importar un modelo

1. Exporta el modelo como **GLB** (glTF binario), con las texturas embebidas.
2. Guárdalo en la ruta de su id: `assets/models/<categoria>/<subcategoria>/<nombre>.glb`.
3. En `assets/inventario.tsv`, cambia su `estado` a `importado`. Cuando esté refinado, cámbialo a `refinado`.
4. Valida y regenera la documentación:
   ```bash
   python3 tools/assets/inventario.py check   # errores: nombres que no coinciden, estados incoherentes
   python3 tools/assets/inventario.py doc     # actualiza docs/INVENTARIO.md
   ```
5. Revísalo en el juego a escala real, junto a los demás:
   ```bash
   ./build/estepa --galeria
   ```
   La galería pone todos los objetos en filas por categoría. Arriba muestra el id, el nombre, las medidas y el estado del objeto más cercano; las etiquetas en turquesa son modelos ya cargados.

El CI valida el inventario y falla si un archivo no corresponde a ningún id o si `docs/INVENTARIO.md` está desactualizado.

## Convenciones

| Aspecto | Regla |
|---|---|
| Unidades | **Metros**. Las medidas del inventario son la referencia (`ancho x alto x largo`). |
| Ejes | **+Y arriba**, **+X adelante** (el frente del objeto, el rostro de un personaje, la proa de un barco). |
| Origen | En el **suelo** (Y=0), en el centro de la base. Las armas y piezas equipables tienen el origen en el punto de agarre o de anclaje. |
| Polígonos | Sin pasar de `tris_max` del inventario, y sin decimar a ciegas. El estilo es low-poly: menos es mejor (Android). |
| Materiales | Mate (metalness 0), colores planos o texturas pequeñas (≤ 256 px) con filtro de punto. Paleta: [docs/ESTILO_VISUAL.md](../../docs/ESTILO_VISUAL.md). |
| Personajes y animales | Deben estar riggeados (`rig:humanoide`, `rig:cuadrupedo` o `rig:ave`). La ropa y la armadura se ajustan a los cuerpos base (`personaje.base.*`). |
| Nombres | Solo minúsculas, dígitos y `_`. El nombre del archivo es la última parte del id. |

## El equipo de los humanoides

El equipo (cascos, corazas, botas, armas, escudos, la aljaba, la antorcha) se modela a mano sobre el cuerpo base en
Canva AI + Hunyuan 3D, y cada pieza entra por su ruta canónica con las mismas reglas de `AGENTS.md` §3. El juego lo
lleva en los anclajes de `src/world/anclajes.inc` (generado: el hueso y la matriz de cada anclaje en cada cuerpo),
que siguen a su hueso (`props_draw_socket`), sin corrimientos sueltos en el código.

| Qué | Cómo va |
|---|---|
| Corazas y botas | Con piel: los 56 huesos del cuerpo (su pose de reposo) y los pesos de la piel de abajo, sin clips. Un archivo por cuerpo: `nombre.glb` (el común), `nombre@mujer.glb`, `nombre@gigante.glb` y `nombre@protagonista.glb`. El juego las mueve con el clip y el cuadro del cuerpo (`props_draw_worn`). A 5 mm de la piel como mínimo, sin aletas ni caras al revés, con los agujeros y las rajas tapados y sin tocar la boca de la bota, el cuello, las sisas ni la cintura. |
| Cascos, armas, escudos, aljaba, antorcha | Rígidos, en su marco: las armas con la empuñadura en el origen, la hoja hacia +Y y el filo hacia +Z; los escudos mirando a +X; los cascos con el origen en el centro del cráneo del cuerpo común (a la altura de las cejas, entre la frente y la nuca y de oreja a oreja), de frente a +X. |
| Medidas | Las del inventario para las armas y los objetos; para lo que se viste, la de su caja puesta en el cuerpo común (el inventario se actualiza solo). |
| Polígonos y normales | `tris_max` del inventario, sin decimar a ciegas. Normales suaves entre caras de menos de 40° y cortadas en las aristas más duras. Lo plano y fino (la lanza, la alabarda, el arco con su cuerda) conserva su silueta. |
| Textura | Mate, ≤ 256 px con filtro de punto, sin la luz grande del render: la luz la pone el juego. |
| Guardado y empuñado | El casco en la cabeza; el escudo, la aljaba y lo largo a la espalda; lo de la mano derecha enfundado al costado izquierdo y lo de la izquierda al derecho. Empuñado en la mano derecha (la izquierda: el arco, la antorcha) y el escudo embrazado en el antebrazo izquierdo; lo guardado deja de dibujarse. |

Para revisarlo: `./estepa --ver personaje.base.cuerpo_comun --patron guardado|empunado [--patron-atras]`, y
`python3 tools/assets/cad.py foto <id>` para sacar vistas del GLB.

La luz de los cuerpos, los animales y el equipo la pone un shader (`src/world/model_light.c`, GLSL 330 y ES 100):
la del cielo y la del suelo (hemisférica) y la del sol (direccional), con la pose de cada cuadro. Sin el shader
(OpenGL 1.1 o 2.1), se ven como antes, con la luz horneada en el color.

## Variantes por estación

Un modelo puede traer variantes estacionales junto al base, con el sufijo `@estacion`:

| Archivo | Cuándo se usa |
|---|---|
| `yurta_comun.glb` | Siempre que no haya variante para la estación |
| `yurta_comun@invierno.glb` | En invierno (p. ej. techo nevado) |
| `arbusto@otono.glb` | En otoño (hojas ocres) |

Estaciones válidas: `primavera`, `verano`, `otono`, `invierno` (sin tilde en el nombre del archivo). Las variantes no van en el inventario; el validador comprueba que el modelo base exista. El suelo, el agua, la nieve y los glaciares ya cambian solos con la estación.

## Animaciones

Los personajes, los animales y los objetos con mecanismo (vehículos, máquinas de asedio, puertas) traen sus animaciones dentro del mismo GLB. El índice [docs/ANIMACIONES.md](../../docs/ANIMACIONES.md), que sale de [`assets/animaciones.tsv`](../animaciones.tsv), dice qué clips necesita cada modelo.

| Aspecto | Regla |
|---|---|
| Nombre de cada clip | **Exactamente** el de la columna `clip` (p. ej. `caminar`, `galopar`, `construir`). El juego los busca por nombre. |
| Velocidad | **30 fps**. Los clips con `bucle: si` deben cerrar el ciclo: el último fotograma enlaza con el primero. |
| Esqueleto compartido | Todos los cuerpos humanos usan el mismo esqueleto, y todos los cuadrúpedos el suyo. La ropa, la armadura y las bardas se pesan (skinning) a ese esqueleto y no llevan clips propios. |
| Raíz | Los clips no desplazan la raíz: el juego mueve al personaje. El clip anima en el sitio. |
| Sin un clip | El juego usa `idle`. Un modelo `importado` o `refinado` sin sus clips obligatorios falla en CI. |

Para ver qué clips necesita un modelo:
```bash
python3 tools/assets/animaciones.py modelo animal.montura.caballo_estepario
python3 tools/assets/animaciones.py check   # comprueba los GLB importados
```

## Refinado

- **Canva AI + Hunyuan 3D (Higgsfield):** se rehace el concepto y se vuelve a generar la malla con más detalle hasta
  que la silueta y el volumen cierren; después se reimporta con
  `python3 tools/modelos/modelos.py traer <id> --archivo <local.glb> --reemplazar`.
- **Revisión:** `python3 tools/assets/cad.py foto <id>` saca fotos del GLB (iso, frente, costado, arriba) en
  `build/cad/` y `python3 tools/assets/cad.py visor` abre el **CAD Viewer** para revisar y medir contra las medidas
  del inventario. `cadgen` sirve para las piezas de superficie dura (ballestas, cañones, maquinaria de asedio,
  placas de armadura); exporta GLB con `cadgen glb build`.
- **Kiln** ([matthew-kissinger/kiln](https://github.com/matthew-kissinger/kiln)): para las piezas de superficie dura
  se ajusta el modelo como programa low-poly (`tools/assets/*.kiln.js`), y su informe de QA verifica la exportación,
  el conteo de triángulos y el costo de render. Ver [tools/assets/README.md](../../tools/assets/README.md).
