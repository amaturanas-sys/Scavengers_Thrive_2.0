// SCAVENGERS THRIVE - THEY COME FROM THE STEPPES (nombre interno: estepa).
//
// El mundo se dibuja en una textura de baja resolucion (640x360) que luego
// se escala sin suavizado: es el look pixel/low-res y, a la vez, la mayor
// optimizacion de rendimiento en moviles (9 veces menos pixeles que 1080p).
//
// Uso de escritorio:  estepa [--screenshot salida.png] [--frames N] [--sin-teclado] [--galeria]
//                     [--dia N] [--minuto M] [--pos X Z] [--trampa hielo|nieve|arena|rescate|hundido|nado|agujero|tiburon|mordida]
// --galeria muestra todos los objetos del inventario de assets (modelos o marcadores).
// --ver <id> muestra de cerca un objeto del inventario, en la galeria, con el jugador al lado (la
// tuberia de modelos, tools/modelos: revisar uno recien importado). Un casco (armadura.casco.*), puesto en la
// cabeza del maniqui (el cuerpo comun, u otro con --cuerpo <id>), en su anclaje GEAR_HEAD y con la pose idle.
// --desde frente|tres_cuartos|lado|atras: de donde mira la camara de --ver (el modelo mira a +X).
// --edificios tipo[:region] muestra las variantes del kit de edificios (src/sim/buildkit.h): casa,
// palacio, fundicion, cuartel, carpinteria, granero, templo, carreta, muralla, torre, puerta, las
// ruinas (fortaleza, enterrada) o las obras de la tribu (refugio, empalizada, muro, horno,
// horno_fundicion, atalaya, corral, taller, tienda, escombros, cenizas); de cada region o de una.
// --formaciones desierto|hielo|costa muestra las cuatro variantes de las formaciones de voxeles del paisaje
// (src/world/voxstruct.c): farallones, hongos y arcos de arenisca y la creta; los bloques de hielo del glaciar y los
// tempanos; los basaltos, los farallones del mar y los cantos rodados.
// --dia y --minuto ponen el reloj (minutos desde el amanecer), p. ej. para ver la noche.
// --pos lleva al jugador a otro lugar del mundo (p. ej. a la cordillera).
// --trampa arranca en un peligro con su minijuego (prueba).
// --enemigos bandidos|culto|lobos|arqueros los pone delante; --heridas hiere al jugador y a la tribu;
// --apuntar empuña el arco tenso (pruebas).
// --manos escudo|espada|nada: la espada enfundada con el escudo en el brazo, el escudo a la espalda
// con la espada en la mano, o todo guardado (como pulsar 1, 2 o enfundar todo; prueba de los botones).
// --cubierto: junto al obstaculo mas cercano (un tronco, una roca, una peña), a cubierto (C).
// --sin-teclado simula un dispositivo Android sin teclado (prueba del aviso).
// --sin-shader dibuja el agua sin su shader, como si no compilara (prueba del respaldo).
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#include "game/actions_game.h"
#include "game/audio_game.h"
#include "game/combat_game.h"
#include "game/cave_game.h"
#include "game/cave_props.h"
#include "game/cave_scene.h"
#include "game/disasters_game.h"
#include "game/fauna_game.h"
#include "game/inventory_game.h"
#include "game/save_game.h"
#include "game/settings.h"
#include "game/camp_game.h"
#include "game/place_game.h"
#include "game/talents_game.h"
#include "game/travel_game.h"
#include "game/trade_game.h"
#include "game/forge_game.h"
#include "game/city_game.h"
#include "game/apparel_game.h"
#include "game/water_game.h"
#include "game/world_game.h"
#include "game/title_menu.h"
#include "game/hazards_game.h"
#include "game/player.h"
#include "platform.h"
#include "raylib.h"
#include "raymath.h"
#include "sim/anim_index.h"
#include "sim/champion.h"
#include "sim/climate.h"
#include "sim/camview.h"
#include "sim/clock.h"
#include "sim/flora.h"
#include "sim/inventory.h"
#include "sim/loadout.h"
#include "sim/memory_map.h"
#include "sim/troop.h"
#include "ui/minimap.h"
#include "ui/icons.h"
#include "ui/theme.h"
#include "world/camp.h"
#include "world/hearth.h"
#include "world/model_light.h"
#include "game/death_game.h"
#include "game/hud_game.h"
#include "world/gallery.h"
#include "world/sky.h"
#include "world/clouds.h"
#include "world/voxstruct.h"
#include "game/input.h"
#include "rlgl.h"
#include "world/weather.h"
#include "sim/decor.h"
#include "world/decor_draw.h"
#include "world/terrain.h"
#include "world/trees.h"
#include "world/vegetation.h"
#include "world/worldview.h"
#include "sim/lang.h"

#include "game/frame.h"
#include "game/render_hud.h"

#ifndef ESTEPA_VERSION
#define ESTEPA_VERSION "dev"
#endif
#ifndef ESTEPA_BUILD_CODE
#define ESTEPA_BUILD_CODE 0
#endif


// La vista del kit de edificios (--edificios tipo[:region]).
static const char *KIT_TYPES[BK_KINDS] = { "casa",       "palacio",    "fundicion", "cuartel", "carpinteria",     "granero", "templo",  "carreta",
                                           "muralla",    "torre",      "puerta",    "fortaleza", "enterrada",      "refugio", "empalizada", "muro",
                                           "horno",      "horno_fundicion", "atalaya", "corral", "taller",        "tienda",  "escombros", "cenizas",
                                           "asentamiento" };
static const char *KIT_NAMES[BK_KINDS] = { N_("las casas"),         N_("los palacios"),       N_("las fundiciones"),       N_("los cuarteles"),
                                           N_("las carpinterías"), N_("los graneros"),       N_("los templos del fuego"), N_("las carretas-casa"),
                                           N_("las murallas"),      N_("las torres"),         N_("las puertas acodadas"),  N_("las fortalezas derruidas"),
                                           N_("las ciudades enterradas"), N_("los refugios"), N_("las empalizadas"),       N_("los muros de piedra seca"),
                                           N_("los hornos de cocina"), N_("los hornos de fundición"), N_("las atalayas"),  N_("los corrales"),
                                           N_("los talleres del herrero"), N_("las tiendas y las chozas de fieltro"), N_("los escombros y los muros en ruinas"),
                                           N_("las cenizas y las yurtas quemadas"), N_("los asentamientos antiguos") };
static const char *KIT_REGIONS[REGION_COUNT] = { "estepa", "bosque", "altiplano", "fiordos", "desierto" };

static void kit_parse(const char *arg, int *type, int *region) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%s", arg);
    char *colon = strchr(buf, ':');
    if (colon) *colon = 0;
    for (int i = 0; i < BK_KINDS; i++)
        if (!strcmp(buf, KIT_TYPES[i])) *type = i;
    for (int r = 0; colon && r < REGION_COUNT; r++)
        if (!strcmp(colon + 1, KIT_REGIONS[r])) *region = r;
    if (*type < 0) {
        printf("--edificios:");
        for (int i = 0; i < BK_KINDS; i++) printf(" %s%s", KIT_TYPES[i], i + 1 < BK_KINDS ? "," : " (y :region)\n");
        return;
    }
    int only = -1, n = 0; // lo que hay en una sola region (la ciudad enterrada, las obras de la tribu): esa fila
    for (int r = 0; r < REGION_COUNT; r++)
        if (bk_available((BkType)*type, (Region)r)) only = r, n++;
    if (*region < 0 && n == 1) *region = only;
}

// Donde va cada uno: las variantes a lo largo de x, las regiones (filas) a lo largo de z.
static Vector3 kit_spot(const Terrain *t, int type, int row, int variant) {
    float sp = type == BK_RUIN_TOWN                         ? 52.0f // la planta, de 44 m
             : type == BK_RUIN_FORT || type == BK_RUIN_CITY ? 34.0f
             : type == BK_PALACE || type == BK_GATE         ? 24.0f
             : type == BK_BARRACKS                          ? 18.0f
             : type == BK_CORRAL                            ? 14.0f
             : type == BK_WATCHTOWER || type == BK_SMITHY   ? 8.0f
             : type >= BK_SHELTER                           ? 6.0f
                                                            : 15.0f;
    float x = 34.0f + (float)variant * sp, z = 30.0f + (float)row * sp;
    return (Vector3){ x, terrain_height(t, x, z), z };
}

// La vista de las formaciones del paisaje (--formaciones desierto|hielo|costa): las cuatro variantes de cada una, en
// filas, como el kit de edificios.
static const struct {
    const char *arg;
    int n;
    VoxFeature kind[4];
    const char *name[4];
} FEAT_GROUPS[] = {
    { "desierto", 4, { VF_MESA, VF_HOODOO, VF_ARCH, VF_CHALK }, { N_("los farallones de arenisca"), N_("los hongos de arenisca"), N_("los arcos de arenisca"), N_("la creta blanca") } },
    { "hielo", 3, { VF_SERAC, VF_ICEBERG, VF_FLOE }, { N_("los bloques de hielo del glaciar"), N_("los témpanos de los lagos"), N_("los témpanos del mar") } },
    { "costa", 3, { VF_BASALT, VF_SEA_STACK, VF_BOULDER }, { N_("los basaltos"), N_("los farallones del mar"), N_("los cantos rodados") } },
};

static Vector3 feat_spot(const Terrain *t, int row, int variant) {
    float x = 34.0f + (float)variant * 26.0f, z = 30.0f + (float)row * 26.0f;
    return (Vector3){ x, terrain_height(t, x, z), z };
}

// --desde: hacia donde queda la camara de --ver (el modelo mira a +X): de frente, de tres cuartos (adelante, a un
// costado y un poco arriba), de lado (de canto, a la altura del objeto) o de atras; sin --desde, la de siempre.
static Vector3 view_from_dir(const char *from, Vector3 fallback) {
    if (!from) return fallback;
    if (!strcmp(from, "frente")) return (Vector3){ 1.0f, 0.0f, 0.0f };
    if (!strcmp(from, "tres_cuartos")) return (Vector3){ 1.0f, 0.25f, 0.8f };
    if (!strcmp(from, "lado")) return (Vector3){ 0.0f, 0.0f, 1.0f };
    if (!strcmp(from, "atras")) return (Vector3){ -1.0f, 0.0f, 0.0f };
    return fallback;
}

int main(int argc, char **argv) {
    const char *shot_path = NULL;
    int shot_frames = 90;
    int shot_seq = 0, shot_step = 1; // --secuencia K [cada]: K fotos antes de la final, una cada `cada` cuadros (<foto>_00.png...)
    bool simulate_no_keyboard = false;
    bool gallery_mode = false;
    const char *view_id = NULL; // --ver: el id a mirar de cerca
    int patron_demo = 0;        // --patron guardado|empunado (con --ver <cuerpo>): el equipo del patron puesto, de cerca
    bool patron_back = false;   // --patron-atras: de espaldas
    const char *view_from = NULL; // --desde: la camara de --ver de frente, de tres cuartos, de lado o de atras
    const char *view_body = "personaje.base.cuerpo_comun"; // --cuerpo: el maniqui que lleva el casco de --ver
    int kit_type = -1, kit_region = -1; // --edificios: el tipo del kit y la region (-1: todas)
    int feat_group = -1;                // --formaciones: el grupo (FEAT_GROUPS)
    int start_day = 1;
    float start_minute = 4.0f; // la partida empieza a media manana
    bool start_pos = false;
    const char *start_trap = NULL, *start_enemies = NULL;
    bool start_wounds = false, start_aim = false, start_lake = false, start_fire = false, start_menu = false;
    bool start_crouch = false, start_target = false;
    int start_back = 0; // prueba: 1 a la espalda del primer enemigo, 2 ademas con el de rehen
    const char *start_breath = NULL; // prueba: --ultimo-aliento rodillas|en_pie|muerte (al cuadro 20)
    float start_stamina = -1.0f;     // prueba: --aguante 0..1 (al cuadro 20): la guardia que se cansa (K)
    const char *start_hands = NULL; // prueba: "escudo" (la espada enfundada), "espada" (el escudo a la espalda) o "nada"
    bool start_cover = false; // prueba: junto al obstaculo mas cercano, a cubierto (C, A4)
    const char *start_cave = NULL; // prueba: --cueva tipo[:lugar] (src/game/cave_game.h, cv_test_enter)
    bool start_torch = false;      // prueba: --antorcha, encendida en la mano izquierda
    bool start_cave_f = false;     // prueba: --cueva-f, como pulsar F adentro (al cuadro 20)
    bool start_explore = false;    // prueba: --explorar, F en la boca de la cueva mas cercana (al cuadro 8)
    float start_walk = 0.0f;       // prueba: --caminar adelante|atras (desde el cuadro 7)
    int start_escort = -1; // prueba: con la escolta fuera y esa orden (SquadOrder)
    bool start_raid = false, start_guards = false; // prueba: un asalto al campamento; dos soldados de guardia
    MenuScreen start_menu_screen = MENU_TITLE;
    int start_help_page = 0; // prueba: --pagina N del instructivo
    unsigned start_seed = WORLD_SEED; // --semilla N: el mundo (sin ella, cada partida nueva del menu sortea uno)
    const char *map_path = NULL;      // --mapa-mundo archivo.png: el mapa general del mundo, y sale
    const char *start_goto = NULL;    // --ir lugar: a un sitio del mundo (ver go_to)
    const char *start_trade = NULL;   // --comerciar: raiz, vender, comprar, ciudad, caravana, asaltar, saquear o campos (src/game/trade_game.h)
    const char *start_siege = NULL;   // --asedio: puerta, trepa, escala, fuego, quemada, salida, rendicion, tomada, expedicion o ejercito (src/game/city_game.h)
    const char *start_ride = NULL;    // --montado: lanza, pesada, parto, agotado (sin correr), trote (con sigilo), galope o quieto (src/game/combat_game.h); sigue derecho
    float start_cam_turn = 0.0f;      // --giro-camara grados: la camara girada respecto del jinete (--montado) o del jugador (90: de lado)
    bool start_breed = false;         // --cria: en el campamento inicial, una yegua por parir, un semental y un potro por crecer
    const char *start_hare = NULL;    // --liebre paso|galope: una liebre que cruza de lado delante de la camara (fg_test_hare)
    bool start_forge = false;         // --forja: la forja movil, hierro, carbon y un sable fragil empuñado; pica la veta y hace puntas
    const char *start_migrate = NULL; // --migrar: marcha (levanta el campamento inicial y camina) o plantar (y lo planta a 170 m)
    bool start_diag = false;          // --diagnostico: el panel de Ctrl+D abierto
    int start_picker = -1;
    int start_slot = -1;              // --usar-casilla N: pulsa la casilla N de la barra rapida (1..9, 0 la decima) en el cuadro 30
    int start_slot_frame = 30;
    struct { KeyAction a; int frame, hold; } start_keys[6]; // --tecla h|j|k|l|f|t cuadro [cuadros abajo]
    int start_key_n = 0;
    float start_heading = -1.0f;      // --rumbo grados: hacia donde mira la camara (0 sur, 90 este, 180 norte, 270 oeste)
    float start_pitch = -1.0f;        // --camara inclinacion: 0.05 casi de canto (se ve el cielo), 1.25 desde arriba
    int start_view = -1;              // --vista cerca|media|lejos (src/sim/camview.h); si no, la guardada
    int map_size = 1024;
    bool start_orbital = false;       // --orbital [grados] [inclinacion]: la vista orbital
    float start_orbit_deg = 30.0f, start_orbit_tilt = 0.55f;
    bool seed_given = false;
    int start_save = -1, start_load = -1;
    const char *selftest_dir = NULL; // --probar-partidas dir: las partidas de referencia (tests/partidas), y sale
    bool selftest_rewrite = false;   // --rehacer-resumenes: reescribe los resumenes esperados
    const char *convert_from = NULL, *convert_to = NULL; // --convertir-partida a b: la reescribe en el formato de hoy, y sale
    int start_pause = 0;  // prueba: 1 pausa, 2 guardar, 3 controles (F1), sobre la partida
    int start_tab = -1;
    bool start_tasks = false; // prueba: la tribu sale a cazar, explorar, pastorear y hacer guardia
    const char *start_place = NULL; // prueba: ubicar una obra en el campamento inicial (la vista aerea)
    int start_talk = 0;      // prueba: 1 hablar con el druida, 2 con el orfebre
    int start_equip_tab = -1; // prueba: pestaña del equipo (1 ropa, 2 joyas, 3 tatuajes)   // prueba: menu de acciones (L) abierto en esa pestaña
    bool start_loot = false; // prueba: bolsas de botin delante
    bool start_inv = false, start_equip = false; // pruebas: guardar al final en ese hueco / cargar al empezar
    float start_x = 0.0f, start_z = 0.0f;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--screenshot") && i + 1 < argc) shot_path = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) shot_frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--secuencia") && i + 1 < argc) {
            shot_seq = atoi(argv[++i]);
            if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '9') shot_step = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "--sin-teclado")) simulate_no_keyboard = true;
        else if (!strcmp(argv[i], "--galeria")) gallery_mode = true;
        else if (!strcmp(argv[i], "--ver") && i + 1 < argc) gallery_mode = true, view_id = argv[++i];
        else if (!strcmp(argv[i], "--patron") && i + 1 < argc) patron_demo = !strcmp(argv[++i], "empunado") ? 2 : 1;
        else if (!strcmp(argv[i], "--patron-atras")) patron_back = true;
        else if (!strcmp(argv[i], "--desde") && i + 1 < argc) {
            view_from = argv[++i];
            if (strcmp(view_from, "frente") && strcmp(view_from, "tres_cuartos") && strcmp(view_from, "lado") && strcmp(view_from, "atras")) {
                printf("--desde: frente, tres_cuartos, lado o atras\n");
                view_from = NULL;
            }
        }
        else if (!strcmp(argv[i], "--cuerpo") && i + 1 < argc) view_body = argv[++i];
        else if (!strcmp(argv[i], "--edificios") && i + 1 < argc) {
            gallery_mode = true;
            kit_parse(argv[++i], &kit_type, &kit_region);
        }
        else if (!strcmp(argv[i], "--formaciones") && i + 1 < argc) {
            gallery_mode = true, i++;
            for (int k = 0; k < (int)(sizeof(FEAT_GROUPS) / sizeof(FEAT_GROUPS[0])); k++)
                if (!strcmp(argv[i], FEAT_GROUPS[k].arg)) feat_group = k;
            if (feat_group < 0) printf("--formaciones: desierto, hielo o costa\n");
        }
        else if (!strcmp(argv[i], "--dia") && i + 1 < argc) start_day = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--minuto") && i + 1 < argc) start_minute = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--trampa") && i + 1 < argc) start_trap = argv[++i];
        else if (!strcmp(argv[i], "--enemigos") && i + 1 < argc) start_enemies = argv[++i];
        else if (!strcmp(argv[i], "--heridas")) start_wounds = true;
        else if (!strcmp(argv[i], "--apuntar")) start_aim = true;
        else if (!strcmp(argv[i], "--agachado")) start_crouch = true;
        else if (!strcmp(argv[i], "--objetivo")) start_target = true;
        else if (!strcmp(argv[i], "--espalda")) start_back = 1;
        else if (!strcmp(argv[i], "--rehen")) start_back = 2;
        else if (!strcmp(argv[i], "--ultimo-aliento") && i + 1 < argc) start_breath = argv[++i];
        else if (!strcmp(argv[i], "--aguante") && i + 1 < argc) start_stamina = fminf(1.0f, fmaxf(0.0f, (float)atof(argv[++i])));
        else if (!strcmp(argv[i], "--manos") && i + 1 < argc) start_hands = argv[++i];
        else if (!strcmp(argv[i], "--cueva") && i + 1 < argc) start_cave = argv[++i];
        else if (!strcmp(argv[i], "--antorcha")) start_torch = true;
        else if (!strcmp(argv[i], "--cueva-f")) start_cave_f = true;
        else if (!strcmp(argv[i], "--explorar")) start_explore = true;
        else if (!strcmp(argv[i], "--caminar") && i + 1 < argc) start_walk = !strcmp(argv[++i], "atras") ? -1.0f : 1.0f;
        else if (!strcmp(argv[i], "--cubierto")) start_cover = true;
        else if (!strcmp(argv[i], "--asalto")) start_raid = true;
        else if (!strcmp(argv[i], "--guardias")) start_guards = true;
        else if (!strcmp(argv[i], "--escolta")) { // [atacar|defender|seguir]
            start_escort = ORDER_ATTACK;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                const char *o = argv[++i];
                start_escort = !strcmp(o, "defender") ? ORDER_DEFEND : !strcmp(o, "seguir") ? ORDER_FOLLOW : ORDER_ATTACK;
            }
        }
        else if (!strcmp(argv[i], "--lago")) start_lake = true;
        else if (!strcmp(argv[i], "--mapa-mundo") && i + 1 < argc) map_path = argv[++i];
        else if (!strcmp(argv[i], "--ir") && i + 1 < argc) start_goto = argv[++i];
        else if (!strcmp(argv[i], "--diagnostico")) start_diag = true;
        else if (!strcmp(argv[i], "--tactil")) g_force_touch = true;
        else if (!strcmp(argv[i], "--sin-shader")) terrain_water_shader_off(); // el agua de antes (prueba del respaldo)
        else if (!strcmp(argv[i], "--sin-decorado")) g_no_decor = true; // sin el decorado de OpenGameArt (src/sim/decor.h)
        else if (!strcmp(argv[i], "--censo-decorado")) g_decor_census = true; // cuantos de cada modelo en el mundo entero, y sale
        else if (!strcmp(argv[i], "--selector") && i + 1 < argc) start_picker = atoi(argv[++i]) - 1; // prueba: el selector de una casilla
        else if (!strcmp(argv[i], "--tecla") && i + 2 < argc && start_key_n < 6) { // prueba: una accion de combate o F/T en un cuadro
            const char *k = argv[++i];
            int at = atoi(argv[++i]), hold = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') hold = atoi(argv[++i]);
            KeyAction a = !strcmp(k, "h") ? KA_ATTACK : !strcmp(k, "j") ? KA_PARRY : !strcmp(k, "k") ? KA_BLOCK : !strcmp(k, "l") ? KA_CHARGE
                        : !strcmp(k, "t") ? KA_THROW : KA_INTERACT;
            start_keys[start_key_n].a = a, start_keys[start_key_n].frame = at, start_keys[start_key_n].hold = hold;
            start_key_n++;
        }
        else if (!strcmp(argv[i], "--usar-casilla") && i + 1 < argc) { // prueba: la tecla de una casilla (el odre, 3); [cuadro]
            int n = atoi(argv[++i]);
            start_slot = n == 0 ? 9 : n - 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') start_slot_frame = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "--rumbo") && i + 1 < argc) start_heading = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--camara") && i + 1 < argc) start_pitch = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--vista") && i + 1 < argc) {
            start_view = camview_parse(argv[++i]);
            if (start_view < 0) printf("--vista: cerca, media o lejos\n");
        }
        else if (!strcmp(argv[i], "--dron") && i + 1 < argc) g_drone = (float)atof(argv[++i]); // la camara lejos, para ver una ciudad entera
        else if (!strcmp(argv[i], "--mapa-tam") && i + 1 < argc) map_size = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--orbital")) {
            start_orbital = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') start_orbit_deg = (float)atof(argv[++i]);
            if (i + 1 < argc && argv[i + 1][0] != '-') start_orbit_tilt = (float)atof(argv[++i]);
        }
        else if (!strcmp(argv[i], "--incendio")) start_fire = true;
        else if (!strcmp(argv[i], "--menu")) start_menu = true;
        else if (!strcmp(argv[i], "--inventario")) start_inv = true;
        else if (!strcmp(argv[i], "--pestana") && i + 1 < argc) start_tab = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--botin")) start_loot = true;
        else if (!strcmp(argv[i], "--comerciar") && i + 1 < argc) start_trade = argv[++i];
        else if (!strcmp(argv[i], "--asedio") && i + 1 < argc) start_siege = argv[++i];
        else if (!strcmp(argv[i], "--montado") && i + 1 < argc) start_ride = argv[++i];
        else if (!strcmp(argv[i], "--giro-camara") && i + 1 < argc) start_cam_turn = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--cria")) start_breed = true;
        else if (!strcmp(argv[i], "--liebre") && i + 1 < argc) start_hare = argv[++i];
        else if (!strcmp(argv[i], "--forja")) start_forge = true; // con --ir veta, la pica
        else if (!strcmp(argv[i], "--migrar") && i + 1 < argc) start_migrate = argv[++i];
        else if (!strcmp(argv[i], "--hablar") && i + 1 < argc) {
            i++;
            start_talk = !strcmp(argv[i], "orfebre") ? 2 : !strcmp(argv[i], "guardian") ? 3 : 1;
        } else if (!strcmp(argv[i], "--fundar")) start_talk = 4;
        else if (!strcmp(argv[i], "--ordenes")) start_talk = 5;
        else if (!strcmp(argv[i], "--despachar")) start_talk = 6;
        else if (!strcmp(argv[i], "--pobladores")) start_talk = 7;
        else if (!strcmp(argv[i], "--tareas")) start_tasks = true;
        else if (!strcmp(argv[i], "--ubicar") && i + 1 < argc) start_place = argv[++i]; // refugio, empalizada, muro, torre...
        else if (!strcmp(argv[i], "--ropa")) start_equip = true, start_equip_tab = 1;
        else if (!strcmp(argv[i], "--joyas")) start_equip = true, start_equip_tab = 2;
        else if (!strcmp(argv[i], "--tatuajes")) start_equip = true, start_equip_tab = 3;
        else if (!strcmp(argv[i], "--pausa")) start_pause = 1;
        else if (!strcmp(argv[i], "--guardar")) start_pause = 2;
        else if (!strcmp(argv[i], "--controles")) start_pause = 3;
        else if (!strcmp(argv[i], "--equipo")) start_equip = true;
        else if (!strcmp(argv[i], "--autoguardar") && i + 1 < argc) start_save = atoi(argv[++i]) - 1;
        else if (!strcmp(argv[i], "--cargar") && i + 1 < argc) start_load = atoi(argv[++i]) - 1;
        else if (!strcmp(argv[i], "--probar-partidas") && i + 1 < argc) selftest_dir = argv[++i];
        else if (!strcmp(argv[i], "--rehacer-resumenes")) selftest_rewrite = true;
        else if (!strcmp(argv[i], "--convertir-partida") && i + 2 < argc) convert_from = argv[++i], convert_to = argv[++i];
        else if (!strcmp(argv[i], "--instructivo")) start_menu = true, start_menu_screen = MENU_HELP;
        else if (!strcmp(argv[i], "--semilla") && i + 1 < argc) start_seed = (unsigned)strtoul(argv[++i], NULL, 10), seed_given = true;
        else if (!strcmp(argv[i], "--pagina") && i + 1 < argc) start_menu = true, start_menu_screen = MENU_HELP, start_help_page = atoi(argv[++i]) - 1;
        else if (!strcmp(argv[i], "--huecos")) start_menu = true, start_menu_screen = MENU_LOAD;
        else if (!strcmp(argv[i], "--pos") && i + 2 < argc) {
            start_pos = true;
            start_x = (float)atof(argv[++i]);
            start_z = (float)atof(argv[++i]);
        }
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
#if defined(__ANDROID__)
    InitWindow(0, 0, GAME_TITLE " - " GAME_SUBTITLE); // pantalla completa del dispositivo
#else
    InitWindow(VIRTUAL_W * 2, VIRTUAL_H * 2, GAME_TITLE " - " GAME_SUBTITLE);
    { // el logo en la barra de la ventana (en Android, el icono va en el APK)
        Image icon = LoadImage(platform_asset_path("assets/ui/icono.png"));
        if (icon.data) SetWindowIcon(icon), UnloadImage(icon);
    }
#endif
    SetTargetFPS(60);

    // Contexto nuevo: lo que los modulos guardaban de una corrida anterior (Android) ya no vale.
    terrain_forget_gpu();
    trees_forget_gpu();
    clouds_forget_gpu();
    model_light_init(); // la luz de los cuerpos, los animales y el equipo: antes de cargar sus modelos
    voxs_forget_gpu();
    cs_forget_gpu(); // la escena de una cueva (y sus modelos de voxeles)
    cp_forget_gpu();
    hearth_forget_gpu();
    RenderTexture2D lowres = LoadRenderTexture(VIRTUAL_W, VIRTUAL_H);
    SetTextureFilter(lowres.texture, TEXTURE_FILTER_POINT); // pixeles nitidos al escalar

    Terrain terrain;
    terrain_init(&terrain, start_seed);
    if (g_decor_census) { // el decorado natural en todo el mundo (src/sim/decor.h), sin abrir la ventana del juego
        int per_kind[DECOR_KINDS], why[DECOR_CLASSES][5];
        terrain_decor_census(&terrain, per_kind, why);
        static const char *CLS[3] = { "crestas", "grandes", "medianos" };
        for (int c = 0; c < 3; c++)
            printf("Censo %s: %d van; descartadas por la zona %d, ceden %d, sin suelo %d, pisan un arbol %d\n", CLS[c], why[c][4], why[c][0], why[c][1],
                   why[c][2], why[c][3]);
        for (int k = 0; k < DECOR_KINDS; k++)
            if (decor_norm((DecorKind)k)->cls <= DECOR_CLASS_MEDIUM) printf("  %-58s %d\n", decor_norm((DecorKind)k)->id, per_kind[k]);
        return 0;
    }
    if (map_path) { // el mapa general del mundo (con la nieve de verano) y nada mas
        bool ok = worldmap_export(terrain.world, map_path, map_size > 64 ? map_size : 1024, terrain.plain + 40.0f);
        printf("%s %s\n", ok ? "Mapa escrito:" : "No se pudo escribir", map_path);
        CloseWindow();
        return ok ? 0 : 1;
    }
    Camp camp;
    camp_init(&camp, &terrain, platform_asset_path("assets/models/estructura/vivienda/yurta_comun.glb"));
    WorldView view = { 0 };
    bool orbital = start_orbital;
    float orbit_angle = start_orbit_deg * DEG2RAD, orbit_tilt = start_orbit_tilt;
    Player player;
    player_init(&player, &terrain);

    Kingdom overlord;
    Troop troop;
    Rng rng;
    float world_time = 0.0f;
    int day = 1;
    Sky sky;
    sky_init(&sky, WORLD_SEED);
    hearth_init();
    WeatherFx weather;
    weather_init(&weather, WORLD_SEED);
    int last_champion = -1;  // id del ultimo gran guerrero encontrado
    bool show_card = false;
    memmap_init(&g_memory);
    Minimap minimap;
    minimap_init(&minimap, MINIMAP_RADIUS, 3.0f); // 3 m por pixel: 150 m de radio
    char log[128] = "";
    char *inv_text = LoadFileText(platform_asset_path("assets/inventario.tsv"));
    if (inv_text) {
        inventory_parse(&g_inventory, inv_text);
        UnloadFileText(inv_text);
    }
    props_init(&g_props, &g_inventory);
    ga_set_player_armor(&g_combat.armor); // lo que lleva puesto el protagonista (sobre su modelo)
    trees_init(&g_inventory); // los arboles del mundo: su .vox y su alto, del inventario
    CameraRig rig = { .yaw = PI, .eye = 1.6f };
    settings_init(); // idioma (y sus traducciones), antes del primer texto de la partida
    au_init(); // el sonido: el ambiente natural y lo que pasa (src/game/audio_game.c)
    au_set_volume(settings_volume());
    camera_set_view(&rig, (CamView)(start_view >= 0 ? start_view : settings_camera()), true); // --vista, o la guardada
    GameState gs = { &world_time, &day, &last_champion, &rig.yaw, &rng, &player, &overlord, &troop, &g_actions,
                     &g_props, &g_combat, &g_hazards, &g_dz, &g_memory, &g_inventory };
    game_new(&gs, &terrain, &camp, start_seed, start_day, start_minute, log, sizeof(log));
    if (selftest_dir) { // prueba: las partidas de referencia cargan igual que siempre
        int fails = save_selftest(selftest_dir, &gs, selftest_rewrite);
        CloseWindow();
        return fails ? 1 : 0;
    }
    if (convert_from) { // una partida (de cualquier version que este build lea) al formato de hoy
        SaveInfo info;
        char err[256] = "";
        bool ok = save_peek(convert_from, &info) && save_read_file(convert_from, &gs, err, sizeof(err)) &&
                  save_write_file(convert_to, &gs, info.saved_at, err, sizeof(err));
        printf("%s %s -> %s %s\n", ok ? "Convertida:" : "No se pudo convertir:", convert_from, convert_to, err);
        CloseWindow();
        return ok ? 0 : 1;
    }
    if (gallery_mode) world_time = 4.0f * 60.0f;
    if (start_pos) {
        player.pos = (Vector3){ start_x, terrain_height(&terrain, start_x, start_z), start_z };
    }
    if (start_lake && !gallery_mode) { // prueba: en la orilla del lago mas cercano, mirando al agua
        for (float r = 20.0f; r < 400.0f; r += 6.0f) {
            bool found = false;
            for (int k = 0; k < 24 && !found; k++) {
                float a = (float)k * PI / 12.0f, x = cosf(a) * r, z = sinf(a) * r;
                if (terrain_water(&terrain, x, z) < terrain_height(&terrain, x, z) + 2.0f) continue;
                for (float back = 0.0f; back < r; back += 1.0f) { // hacia el campamento, hasta la orilla
                    float bx = cosf(a) * (r - back), bz = sinf(a) * (r - back);
                    if (terrain_water(&terrain, bx, bz) < terrain_height(&terrain, bx, bz) - 0.1f) {
                        player.pos = (Vector3){ bx, terrain_height(&terrain, bx, bz), bz };
                        player.yaw = atan2f(cosf(a), sinf(a));
                        found = true;
                        break;
                    }
                }
            }
            if (found) break;
        }
    }

    if (start_goto && !gallery_mode) go_to(&terrain, &player, start_goto);
    if (start_goto && !gallery_mode && !strcmp(start_goto, "hoguera"))
        props_add(&g_props, "estructura.campamento.hoguera", (Vector3){ 3.0f, terrain_height(&terrain, 3.0f, -2.0f), -2.0f }, 0.0f);

    Gallery gallery = { 0 };
    const GalleryEntry *seen = NULL; // --ver
    const InvItem *helmet_body = NULL; // --ver <casco>: el maniqui que lo lleva puesto
    const float helmet_time = 1.0f;    // el instante de su pose idle (el dibujo y la camara, el mismo)
    if (gallery_mode && gallery_init(&gallery, &terrain, (Vector3){ 100.0f, 0.0f, 60.0f })) {
        player.pos = gallery.start;
        player.pos.y = terrain_height(&terrain, player.pos.x, player.pos.z);
        player.yaw = PI; // mirando a -Z, hacia las filas
        snprintf(log, sizeof(log), T("Galeria: %d objetos (%d con modelo)."), gallery.count, gallery.loaded);
        seen = view_id ? gallery_find(&gallery, view_id) : NULL;
        if (kit_type >= 0 || feat_group >= 0) { // fuera de cuadro, y el suelo de verano
            player.pos = (Vector3){ 10.0f, terrain_height(&terrain, 10.0f, 12.0f), 12.0f };
            Climate summer = climate_at(10.0f * GAME_SECONDS_PER_DAY + 400.0f, terrain.seed);
            apply_climate_look(&terrain, &summer);
        }
        if (seen) { // solo ese, y el jugador al costado (-Z), para comparar el tamaño
            const InvItem *it = seen->item;
            gallery.solo = seen;
            player.pos = (Vector3){ seen->pos.x, seen->pos.y, seen->pos.z - fmaxf(it->w, 0.4f) * 0.5f - 1.2f };
            player.yaw = PI * 0.5f; // mirando a +X, como el modelo
            printf("Ver: %s (%s)\n", it->id, seen->loaded ? "modelo" : "marcador: sin modelo");
            if (!strncmp(it->id, "armadura.casco.", 15)) { // un casco: en la cabeza del maniqui, no en el suelo
                helmet_body = inventory_find(&g_inventory, view_body);
                if (!helmet_body || !props_has_model(&g_props, helmet_body)) {
                    printf("Ver: el cuerpo %s no tiene modelo; el casco va solo\n", view_body);
                    helmet_body = NULL;
                }
            }
        } else if (view_id) {
            printf("Ver: %s no esta en el inventario\n", view_id);
        }
    } else {
        gallery_mode = false;
    }

    Camera3D cam = { .up = { 0, 1, 0 }, .fovy = 55.0f, .projection = CAMERA_PERSPECTIVE };
    if (start_lake || start_goto) rig.yaw = player.yaw; // mirando al agua (o a lo que interesa)
    if (start_pitch >= 0.0f) rig.pitch = rig.want_pitch = start_pitch;
    if (start_heading >= 0.0f) rig.yaw = player.yaw = start_heading * DEG2RAD;

    // Menu de entrada: al arrancar normalmente; las pruebas (--screenshot, --galeria...) van
    // directo a la partida salvo que pidan el menu (--menu, --instructivo, --huecos).
    TitleMenu menu;
    menu_init(&menu);
    icons_load();
    bool in_game = gallery_mode || (shot_path && !start_menu);
    if (!in_game) menu_open(&menu, MENU_TITLE);
    if (start_menu && start_menu_screen != MENU_TITLE) menu_open(&menu, start_menu_screen);
    if (start_help_page > 0) menu.page = start_help_page;
    bool show_controls = false, quit = false;
    char last_log[128] = "";
    float log_age = 99.0f;
    Image pause_shot = { 0 }; // la partida al pausar (minifoto de la partida guardada)
    char err[120];

    int frame = 0;
    bool has_keyboard = platform_has_keyboard() && !simulate_no_keyboard;
    bool keyboard_override = false; // «jugar igual»: un toque sobre el aviso, o cualquier tecla que llegue
    bool show_diag = start_diag;
    SetExitKey(KEY_NULL); // Esc abre el menu
    while (!WindowShouldClose() && !quit) {
        float dt = fminf(GetFrameTime(), 0.05f);
        input_update();
        if (input_last_key() && !simulate_no_keyboard) {
            keyboard_override = true;
            has_keyboard = true;
        } // llego una tecla: hay teclado; no bloquear esta misma entrada
        if (!has_keyboard && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) keyboard_override = true;
        if (input_pressed(IN_DIAG)) show_diag = !show_diag;
        input_set_debug(show_diag);
        { // el puntero (raton o dedo) en la pantalla virtual de 640x360
            float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
            float k = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
            Vector2 m = GetMousePosition();
            Vector2 v = { (m.x - (sw - VIRTUAL_W * k) * 0.5f) / k, (m.y - (sh - VIRTUAL_H * k) * 0.5f) / k };
            // Se movio si cambio de sitio desde el cuadro anterior (al menos medio pixel). No sirve
            // GetMouseDelta: en Android raylib solo la renueva con cada evento tactil y queda fija
            // en lo ultimo, asi que los menus creian que el puntero se movia siempre y le
            // devolvian el cursor a lo que tenia debajo (las flechas parecian enloquecidas).
            static Vector2 last_v = { -1000.0f, -1000.0f };
            bool moved = fabsf(v.x - last_v.x) + fabsf(v.y - last_v.y) >= 0.5f && last_v.x > -999.0f;
            last_v = v;
            ui_pointer_frame(v, moved, IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
        }
        if (frame % 30 == 0) has_keyboard = (platform_has_keyboard() && !simulate_no_keyboard) || keyboard_override; // conexion en caliente
        frame++;
        hud_frame_begin();
        if (start_picker >= 0 && frame == 10) hud_open_picker(start_picker), start_picker = -1;
        if (start_slot >= 0 && frame == start_slot_frame) hud_test_press(start_slot), start_slot = -1;
        for (int k = 0; k < start_key_n; k++)
            if (frame == start_keys[k].frame) input_test_hold(start_keys[k].a, start_keys[k].hold);
        if (start_pause && frame == 10 && in_game) { // prueba: la pausa (o guardar) sobre la partida
            if (start_pause == 3) {
                show_controls = true;
            } else {
                pause_shot = LoadImageFromTexture(lowres.texture);
                ImageFlipVertical(&pause_shot);
                menu_open(&menu, MENU_PAUSE);
                if (start_pause == 2) menu_open(&menu, MENU_SAVE);
            }
            start_pause = 0;
        }
        // Esc en la partida: pausa (antes, una foto para la partida guardada).
        if (in_game && !gallery_mode && !orbital && !menu_visible(&menu) && !ig_blocks_input(&g_actions) && input_pressed(IN_PAUSE)) {
            if (ga_menu_open(&g_actions)) {
                g_actions.menu_open = false;
            } else {
                if (pause_shot.data) UnloadImage(pause_shot);
                pause_shot = LoadImageFromTexture(lowres.texture);
                ImageFlipVertical(&pause_shot);
                menu_open(&menu, MENU_PAUSE);
            }
        } else if (menu_visible(&menu) && has_keyboard) {
            switch (menu_update(&menu, dt)) {
            case MENU_NEW_GAME:
                game_new(&gs, &terrain, &camp, seed_given ? start_seed : fresh_seed(), 1, 4.0f, log, sizeof(log));
                cv_reset(); // afuera de toda cueva
                in_game = true;
                menu.screen = MENU_HIDDEN;
                break;
            case MENU_CONTINUE: menu.screen = MENU_HIDDEN; break;
            case MENU_LOAD_SLOT:
                if (save_read(menu.slot, &gs, err, sizeof(err))) {
                    world_reset(&terrain, &camp, g_hazards.seed); // el mundo de esa partida
                    cv_reset(); // se guardo en la boca: aparece afuera
                    in_game = true;
                    menu.screen = MENU_HIDDEN;
                    snprintf(log, sizeof(log), T("Partida cargada (hueco %d)."), menu.slot + 1);
                    if (ashore(&terrain, &player))
                        snprintf(log, sizeof(log), T("Partida cargada (hueco %d): donde estabas ahora hay agua y apareces en la orilla."), menu.slot + 1);
                } else {
                    menu_message(&menu, err);
                }
                break;
            case MENU_SAVE_SLOT:
                if (save_write(menu.slot, &gs, pause_shot, err, sizeof(err))) {
                    menu_open(&menu, MENU_SAVE);
                    menu_message(&menu, TextFormat(T("Partida guardada en el hueco %d."), menu.cursor + 1));
                } else {
                    menu_message(&menu, err);
                }
                break;
            case MENU_TO_TITLE:
                in_game = false;
                menu_open(&menu, MENU_TITLE);
                break;
            case MENU_QUIT: quit = true; break;
            case MENU_LANG: settings_next_lang(); break;
            case MENU_SOUND: settings_next_volume(), au_set_volume(settings_volume()); break;
            default: break;
            }
        }
        if (in_game && input_pressed(IN_HELP)) show_controls = !show_controls;
        if ((start_inv || start_equip) && frame == 3) { // prueba: menus de inventario y equipo
            g_actions.inv_open = start_inv;
            g_actions.inv_cont[1] = 99; // a la derecha, el ultimo a mano (el acopio, en el campamento)
            g_actions.equip_open = start_equip;
            start_inv = start_equip = false;
        }
        if (start_equip_tab >= 0 && frame == 4) {
            g_actions.equip_tab = start_equip_tab;
            start_equip_tab = -1;
        }
        if (start_talk == 4 && frame == 6) { // prueba: con dos de escolta, lejos, y una tienda: fundar un campamento
            for (int k = 1; k <= 2 && k < troop.count; k++) g_actions.npcs[k].escort = true;
            player.pos = (Vector3){ 120.0f, terrain_height(&terrain, 120.0f, 40.0f), 40.0f };
            cg_basic_structure(&g_actions, 122.0f, 40.0f);
            start_talk = 0;
        }
        if ((start_talk == 5 || start_talk == 6) && frame == 6) { // prueba: ordenes a la escolta (o elegir destino)
            for (int k = 1; k <= 3 && k < troop.count; k++) g_actions.npcs[k].escort = true;
            g_actions.travel_npick = 0;
            for (int k = 1; k <= 2 && k < troop.count; k++) g_actions.travel_pick[g_actions.travel_npick++] = troop.members[k].id;
            memmap_toggle_marker(&g_memory, 140.0f, -60.0f, MARKER_INTEREST, 5.0f); // un sitio marcado que nadie conoce
            g_actions.talk_mode = start_talk == 5 ? 200 : 202;
            g_actions.talk_member = -1;
            g_actions.dlg.cursor = 0;
            g_actions.dlg.open = true;
            start_talk = 0;
        }
        if (start_place && frame == 6) { // prueba: la vista aerea, ubicando una obra en el campamento inicial
            static const char *NAMES[BUILD_COUNT] = { "refugio", "empalizada", "muro",   "hoguera", "totem", "horno", "bronce",
                                                      "acero",   "torre",      "corral", "adobe",   "cabana", "choza", "taller" };
            for (int b = 0; b < BUILD_COUNT; b++)
                if (!strcmp(start_place, NAMES[b])) pg_begin(&g_actions, (BuildId)b, 0, player.pos.x, player.pos.z);
            start_place = NULL;
        }
        if (start_tasks && frame == 6) { // prueba: dos a cazar, uno a explorar, uno a pastorear y uno de guardia
            int free[5], nf = 0;
            for (int k = 0; k < troop.count && k < TROOP_MAX && nf < 5; k++)
                if (troop.members[k].status == STATUS_ACTIVE && troop.members[k].camp == 0 && troop.members[k].id != g_actions.camps[0].guardian &&
                    !camp_member_busy(&g_actions.camps[0], troop.members[k].id))
                    free[nf++] = troop.members[k].id;
            static const CampTaskKind KINDS[] = { TASK_HUNT, TASK_SCOUT_RESOURCES, TASK_HERD, TASK_GUARD };
            stock_add(&g_actions.camps[0].stock, "utileria.consumible.carne_seca", 6); // provisiones
            for (int j = 0, f = 0; j < 4 && f < nf; j++) {
                int a = free[f++], b = j == 0 && f < nf ? free[f++] : 0;
                cg_start_task(&g_actions, &troop, &terrain, 0, KINDS[j], a, b, log, sizeof(log));
            }
            start_tasks = false;
        }
        if (start_migrate && frame == 6) { // prueba: levantar el campamento inicial
            rig.yaw = player.yaw;
            cg_test_migrate(&g_actions, &troop, &g_props, &terrain, &player, 1, log, sizeof(log));
        }
        if (start_migrate && !strcmp(start_migrate, "plantar") && frame == 10) { // la tribu (y el rebaño) a 170 m, al este
            float dx = 170.0f;
            player.pos.x += dx, player.pos.y = terrain_height(&terrain, player.pos.x, player.pos.z);
            for (int k = 0; k < troop.count && k < TROOP_MAX; k++)
                if (g_actions.npcs[k].escort) g_actions.npcs[k].pos.x += dx;
            for (int k = 0; k < g_actions.animal_count; k++)
                if (g_actions.animals[k].used && animal_domestic(&g_actions.animals[k])) g_actions.animals[k].x += dx;
        }
        if (start_migrate && !strcmp(start_migrate, "plantar") && frame == 40) {
            cg_test_migrate(&g_actions, &troop, &g_props, &terrain, &player, 2, log, sizeof(log));
            rig.yaw = player.yaw = PI;
        }
        if (start_forge && frame == 8) { // prueba: la forja (src/game/forge_game.h); con --enemigos, el sable fragil se quiebra
            bag_init_pack(&g_actions.backpack, PACK_LARGE), g_actions.pack_size = PACK_LARGE; // que entre todo
            ig_store(&g_actions, &g_props, &player, FORGE_MOBILE_ID, 1, 1.0f);
            ig_store(&g_actions, &g_props, &player, "utileria.material.hierro", 1, 1.0f);
            ig_store(&g_actions, &g_props, &player, "utileria.material.carbon", 1, 1.0f);
            ig_store(&g_actions, &g_props, &player, "arma.corta.sable_acero_fragil", 1, 1.0f);
            ga_quick_request_wield("arma.corta.sable_acero_fragil");
            ga_quick_request_craft(CRAFT_IRON_POINTS);
            if (forge_site_near(&terrain, player.pos.x, player.pos.z)) ga_quick_request_action(ACTION_MINE);
            start_forge = false;
        }
        if (start_breed && frame == 4) { // prueba: la cria (con --minuto 29.9, el dia cambia enseguida)
            static const float AT[3][2] = { { 14.0f, -16.0f }, { 17.0f, -14.0f }, { 12.0f, -12.0f } };
            for (int k = 0; k < 3; k++) {
                int i = fg_spawn_one(&g_actions, SPECIES_HORSE, AT[k][0], AT[k][1], 0.6f * (float)k);
                if (i < 0) continue;
                Animal *a = &g_actions.animals[i];
                a->state = ANIMAL_TAMED, a->hunger = 0.1f;
                a->sex = k == 1 ? SEX_MALE : SEX_FEMALE;
                a->pace = 0.12f, a->grit = 0.06f;
                if (k == 0) a->pregnant = 1.0f; // pare al amanecer
                if (k == 2) a->foal = 1.0f;     // y este crece
            }
            start_breed = false;
        }
        if (start_ride && frame == 6) { // prueba: a caballo (la lanza en ristre, el disparo parto o la montura agotada)
            rig.yaw = player.yaw + start_cam_turn * DEG2RAD; // --giro-camara: de lado, para ver la silla y el jinete
            cb_test_ride(&g_combat, &g_actions, &player, &terrain, start_ride, log, sizeof(log));
        }
        if (start_trade && frame == 6) { // prueba: el comercio, una caravana, su asalto o el saqueo de un campamento rival
            td_test(&g_actions, &g_combat, &troop, &g_props, &terrain, &player, start_trade, clock_day(world_time), log, sizeof(log));
            rig.yaw = player.yaw;
        }
        if (start_siege && frame == 6) { // prueba: el ejercito y el asedio (la capital del kanato en guerra)
            ct_test(&g_actions, &g_combat, &troop, &g_props, &terrain, &player, start_siege, clock_day(world_time), log, sizeof(log));
            rig.yaw = player.yaw;
        }
        if (start_siege && !strcmp(start_siege, "trepa") && frame == 60) // la trepa, ya cargada la ciudad (un cuadro lento no la salta)
            ct_test(&g_actions, &g_combat, &troop, &g_props, &terrain, &player, "trepar", clock_day(world_time), log, sizeof(log));
        if (start_trade && !strcmp(start_trade, "asaltar") && frame == 200) // prueba: la escolta de la caravana, vencida
            for (int k = 0; k < CB_MAX_ENEMIES; k++)
                if (g_combat.enemies[k].used) g_combat.enemies[k].h.down = g_combat.enemies[k].h.dead = true;
        if (start_talk == 7 && frame == 6) { // prueba: la ventana de pobladores, con dos elegidos
            int pick[2] = { 0, 0 }, np = 0;
            for (int k = 0; k < troop.count && k < TROOP_MAX; k++) {
                const Member *m = &troop.members[k];
                if (m->id == g_actions.camps[0].guardian) {
                    Vector3 at = g_actions.npcs[k].pos;
                    player.pos = (Vector3){ at.x + 1.5f, terrain_height(&terrain, at.x + 1.5f, at.z), at.z };
                } else if (np < 2 && m->status == STATUS_ACTIVE && m->camp == 0 && !camp_member_busy(&g_actions.camps[0], m->id)) {
                    pick[np++] = m->id;
                }
            }
            if (cg_try_talk(&g_actions, &troop, &player)) cg_show_people(&g_actions, pick[0], pick[1]);
            start_talk = 0;
        }
        if (start_talk == 3 && frame == 6) { // prueba: hablando con el guardian del campamento inicial
            for (int k = 0; k < troop.count && k < TROOP_MAX; k++)
                if (troop.members[k].id == g_actions.camps[0].guardian) {
                    Vector3 at = g_actions.npcs[k].pos;
                    player.pos = (Vector3){ at.x + 1.5f, terrain_height(&terrain, at.x + 1.5f, at.z), at.z };
                }
            cg_try_talk(&g_actions, &troop, &player);
            start_talk = 0;
        }
        if (start_talk && frame == 6) { // prueba: al lado del druida (u orfebre), hablando
            Role want = start_talk == 2 ? ROLE_GOLDSMITH : ROLE_DRUID;
            for (int k = 0; k < troop.count && k < TROOP_MAX; k++)
                if (troop.members[k].role == want) {
                    Vector3 at = g_actions.npcs[k].pos;
                    player.pos = (Vector3){ at.x + 1.5f, terrain_height(&terrain, at.x + 1.5f, at.z), at.z };
                }
            tg_try_talk(&g_actions, &troop, &player, log, sizeof(log));
            start_talk = 0;
        }
        if (start_tab >= 0 && frame == 3) { // prueba: menu de acciones, Tab (0 acciones, 1 obras, 2 fabricar, 3 reparar)
            g_actions.menu_open = true;
            g_actions.menu_tab = start_tab;
            start_tab = -1;
        }
        if (start_loot && frame == 3) { // prueba: un par de bolsas de botin delante del jugador
            LootItem a[] = { { "arma.corta.sable", 1, 0.6f }, { "proyectil.flecha.comun", 6, 1.0f }, { "armadura.casco.laminar_cuero", 1, 0.4f } };
            LootItem b[] = { { "utileria.consumible.carne_seca", 2, 1.0f }, { "accesorio.amuleto.caballo", 1, 1.0f } };
            float fx = sinf(player.yaw), fz = cosf(player.yaw);
            ig_drop_loot(&g_actions, (Vector3){ player.pos.x + fx * 3.0f, player.pos.y, player.pos.z + fz * 3.0f }, a, 3);
            ig_drop_loot(&g_actions, (Vector3){ player.pos.x + fx * 4.5f + fz * 1.5f, player.pos.y, player.pos.z + fz * 4.5f - fx * 1.5f }, b, 2);
            start_loot = false;
        }
        if (start_load >= 0 && frame == 2) { // prueba: cargar un hueco al empezar
            if (save_read(start_load, &gs, err, sizeof(err))) {
                world_reset(&terrain, &camp, g_hazards.seed);
                cv_reset();
                snprintf(log, sizeof(log), T("Partida cargada (hueco %d)."), start_load + 1);
                if (ashore(&terrain, &player))
                    snprintf(log, sizeof(log), T("Partida cargada (hueco %d): donde estabas ahora hay agua y apareces en la orilla."), start_load + 1);
            }
            else snprintf(log, sizeof(log), "%s", err);
            start_load = -1;
        }
        if (strcmp(log, last_log) != 0) snprintf(last_log, sizeof(last_log), "%s", log), log_age = 0.0f;
        log_age += dt;
        // Sin teclado el juego queda en pausa (Android: tablets sin teclado conectado); con el menu, tambien.
        // F5: la vista orbital del mundo (las flechas la giran y la inclinan).
        if (in_game && !menu_visible(&menu) && input_pressed(IN_ORBITAL)) orbital = !orbital;
        if (orbital) {
            orbit_angle += (IsKeyDown(KEY_RIGHT) ? 1.0f : IsKeyDown(KEY_LEFT) ? -1.0f : 0.06f) * dt;
            if (IsKeyDown(KEY_UP)) orbit_tilt = fminf(1.0f, orbit_tilt + 0.5f * dt);
            if (IsKeyDown(KEY_DOWN)) orbit_tilt = fmaxf(0.0f, orbit_tilt - 0.5f * dt);
            if (input_pressed(IN_BACK)) orbital = false;
        }
        if (has_keyboard && in_game && !menu_visible(&menu)) {
            // Con el menu de acciones abierto el jugador no se mueve (las flechas eligen).
            bool menu = ga_menu_open(&g_actions) || hud_picker_open();
            bool blocked = hud_picker_open() || ga_blocks_input(&g_actions) || hz_blocks_input(&g_hazards) || cb_blocks_input(&g_combat) || orbital;
            PlayerInput in = blocked ? (PlayerInput){ 0 } : player_read_input();
            if (start_ride && strcmp(start_ride, "quieto") && frame > 6 && g_actions.mounted >= 0) { // prueba: al galope, por su rumbo
                bool pace = !strcmp(start_ride, "trote");                                             // (trote: con sigilo, a 4 m/s)
                in.move_x = sinf(start_cam_turn * DEG2RAD), in.move_z = cosf(start_cam_turn * DEG2RAD), in.run = !pace;
                if (pace) player.sneaking = true; // --giro-camara 90: la camara de lado y el jinete sigue derecho
            }
            if (start_migrate && !strcmp(start_migrate, "marcha") && frame > 8) in.move_z = 1.0f; // prueba: en marcha, al paso
            if (start_walk != 0.0f && frame > 6) in.move_z = start_walk; // prueba: caminar (por la boca de una cueva, adentro)
            if (g_actions.mounted >= 0 && fg_mount_winded()) in.run = false; // la montura agotada no galopa
            player.speed_scale = ga_speed_scale(&g_actions) * hz_speed_scale(&g_hazards) * cb_speed_scale(&g_combat);
            // Las secuelas (el tiburon) y el ultimo aliento (src/sim/health.h) cansan mas.
            player_set_endurance(health_endurance_scale(&g_combat.player) * last_breath_endurance_scale(&g_combat.breath));
            // Montado, lo que el asiento de la montura subio al jinete en el ultimo cuadro (sin asiento, RIDE_LIFT).
            player.draw_lift = g_actions.mounted < 0 ? 0.0f : ga_seat_lift() > 0.0f ? ga_seat_lift() : RIDE_LIFT;
            // N: la vista de la camara siguiente (Mayus+N: la anterior); queda para la proxima partida.
            if (!menu && !ig_blocks_input(&g_actions) && !g_actions.dlg.open && !orbital && !pg_active() &&
                input_action_pressed(KA_CAMERA)) {
                camera_set_view(&rig, (input_mods() & KM_SHIFT) ? camview_prev(rig.view) : camview_next(rig.view), false);
                settings_set_camera((int)rig.view);
                snprintf(log, sizeof(log), T("Cámara: %s (N cambia)."), T(camview_name(rig.view)));
            }
            // Adentro de una cueva se mueve alli (src/game/cave_game.c) y el mundo de afuera espera: el combate, la
            // fauna, los peligros y los desastres; el reloj, la sed, el inventario, la barra rapida y la antorcha siguen.
            bool cave = cv_inside();
            Vector3 before_move = player.pos;
            if (!g_actions.climbing && !cave) player_update(&player, &terrain, in, rig.yaw, dt);
            if (!g_actions.climbing && !cave) collide_player(&terrain, &camp, before_move, &player, g_actions.mounted >= 0); // troncos, rocas, decorado y obras
            if (!cave) wd_keep_out_of_rock(&terrain, &player.pos); // el peñasco de la boca de una cueva no se atraviesa
            if (in.toggle_sneak && !cave) ga_toggle_cover(&g_actions, &g_props, &terrain, &player); // C: junto a un obstaculo, cobertura
            cv_update(&g_actions, &g_combat, &troop, &g_props, &player, &terrain, in, &rig.yaw, world_time,
                      !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), dt, log, sizeof(log)); // la boca: entrar y salir
            cave = cv_inside();
            if (!cave && world_clamp(terrain.world, &player.pos.x, &player.pos.z)) { // la frontera invisible del gran circulo
                static float told = -100.0f;
                if (world_time - told > 30.0f) {
                    told = world_time;
                    Region rg = terrain_region(&terrain, player.pos.x, player.pos.z);
                    snprintf(log, sizeof(log), "%s",
                             rg == REGION_FJORD    ? T("Más allá solo hay mar abierto: la tropa no se aventura.")
                             : rg == REGION_DESERT ? T("El gran muro del cañón cierra el desierto: no hay paso.")
                             : rg == REGION_HIGHLAND ? T("El muro de hielo del glaciar cierra el altiplano: no hay paso.")
                                                   : T("Del otro lado del gran canal se alza un muro de roca: no hay vado."));
                }
            }
            world_time += dt;
            int prev_champion = last_champion;
            if (!menu && show_diag) debug_camp_actions(&troop, &rng, &world_time, &last_champion, log, sizeof(log)); // teclas de prueba: con Ctrl+D
            g_actions.player_armor = &g_combat.armor; // para reparar lo que llevas puesto
            g_actions.player_health = &g_combat.player; // el druida cura sus secuelas
            if (!gallery_mode) // la barra rapida (1..9) y su selector, antes que las acciones
                hud_update(&g_actions, &g_props, &player, !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), log, sizeof(log));
            if (!gallery_mode) ga_update(&g_actions, &g_props, &terrain, &player, &troop, dt, log, sizeof(log));
            if (!gallery_mode && !cave) ga_after_player(&g_actions, &g_props, &terrain, &player, dt);
            if (start_trap && frame == 3 && !gallery_mode) { // prueba: la tribu ya esta ubicada
                hz_force(&g_hazards, start_trap, &player, &g_actions, &troop, &terrain);
                start_trap = NULL;
            }
            if (start_enemies && frame == 3 && !gallery_mode) {
                cb_spawn_group(&g_combat, &g_actions, start_enemies, &player, &terrain, 7.0f, log, sizeof(log));
                start_enemies = NULL;
            }
            if (start_fire && frame == 3 && !gallery_mode) { // prueba: fuego en el pasto, 12 m delante
                float fx = player.pos.x + sinf(player.yaw) * 12.0f, fz = player.pos.z + cosf(player.yaw) * 12.0f;
                fire_ignite_hot(&g_dz.fire, fx, fz, FUEL_GRASS, -1, 1.0f);
                start_fire = false;
            }
            if (start_wounds && frame == 3 && !gallery_mode) { // prueba: heridas a la vista
                health_hit(&g_combat.player, &rng, 28.0f, WOUND_CUT, PART_THIGH_L);
                health_hit(&g_combat.player, &rng, 14.0f, WOUND_BRUISE, PART_FOREARM_R);
                for (int i = 0; i < 2 && i < troop.count; i++)
                    health_hit(&troop.members[i].health, &rng, i ? 110.0f : 30.0f, WOUND_BITE, PART_ABDOMEN);
                g_actions.equip_open = true;
                start_wounds = false;
            }
            // El fuego de la tribu (calor, abrigo, adonde te lleva la tribu, descanso): el del campamento
            // inicial; si migro, el fogon que arman en su sitio nuevo (src/game/camp_game.c).
            Vector3 tribe_fire = camp.fire;
            if (g_actions.camps[0].used && g_actions.camps[0].moved) {
                float fx = g_actions.camps[0].x + 2.0f, fz = g_actions.camps[0].z;
                tribe_fire = (Vector3){ fx, terrain_height(&terrain, fx, fz), fz };
            }
            if (!gallery_mode && !cave)
                hz_update(&g_hazards, &g_climate, &terrain, &player, &g_actions, &g_props, &troop, tribe_fire, world_time,
                          dt, log, sizeof(log));
            if (!gallery_mode)
                ig_update(&g_actions, &g_combat, &g_props, &player, !menu && !hz_blocks_input(&g_hazards) && !g_actions.dlg.open, log,
                          sizeof(log));
            // El campamento inicial levantado (migro) o ya quemado: sus yurtas ya no estan alli (van cargadas,
            // en el sitio nuevo o en cenizas).
            if (g_actions.camps[0].moved && camp.yurt_count) camp.yurt_count = 0;
            g_actions.start_yurts = camp.yurt_count; // para cargarlas al levantar el campamento (src/game/camp_game.c)
            if (!gallery_mode) cg_update(&g_actions, &troop, &g_props, &player, &terrain, &g_memory, world_time, dt, log, sizeof(log));
            if (!gallery_mode)
                trv_update(&g_actions, &troop, &g_memory, &player, &terrain, clock_is_night(world_time),
                           !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), dt, log, sizeof(log));
            if (!gallery_mode && !cave) td_update(&g_actions, &g_combat, &troop, &g_props, &terrain, &player, world_time, dt, log, sizeof(log));
            if (!gallery_mode) ag_update(&g_actions, &troop, &g_climate, g_hazards.seed, world_time, dt, log, sizeof(log));
            if (!gallery_mode && !cave) forge_update(&terrain, &player, &g_memory, world_time, log, sizeof(log)); // las vetas de hierro que pasas
            if (!gallery_mode && !cave) wd_update(&g_actions, &g_combat, &terrain, &player, &g_memory, log, sizeof(log));
            if (!gallery_mode)
                wg_update(&g_actions, &troop, &player, &g_props, &g_hazards, &g_climate, tribe_fire, &terrain,
                          !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), dt, log, sizeof(log));
            if (!g_actions.camps[0].used && camp.yurt_count) { // el campamento inicial se disolvio: sus yurtas arden
                for (int i = 0; i < camp.yurt_count; i++) {
                    bool ruin = false;
                    for (int k = 0; k < g_props.count; k++)
                        if (!strcmp(g_props.items[k].item->id, "estructura.ruina.yurta_quemada") &&
                            Vector3Distance(g_props.items[k].pos, camp.yurts[i]) < 1.0f)
                            ruin = true;
                    if (!ruin) props_add(&g_props, "estructura.ruina.yurta_quemada", camp.yurts[i], camp.yurt_rot[i] * DEG2RAD);
                    if (g_actions.ignite_n < 8) g_actions.ignite_at[g_actions.ignite_n++] = camp.yurts[i];
                }
                camp.yurt_count = 0;
                g_actions.camps[0].moved = true; // ya no estan: al cargar la partida no vuelven a arder
            }
            if (!gallery_mode)
                tg_update(&g_actions, &g_combat, &troop, &g_props, &player,
                          !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), dt, log, sizeof(log));
            cb_set_shelters(camp.yurts, camp.yurt_count); // en un asalto, los pobladores corren a las yurtas
            if (!gallery_mode && !cave)
                cb_update(&g_combat, &player, &g_actions, &troop, &g_props, &terrain, tribe_fire,
                          !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), clock_is_night(world_time),
                          g_climate.temp_mean < 0.0f,
                          rig.yaw, camview_aim_pitch(rig.view, rig.pitch), dt, log, sizeof(log)); // la mira, como en la vista lejana
            if (!gallery_mode && !cave) // las ciudades: armarlas, sus bajas, la expedicion de castigo, la guarnicion que sale, la muralla y el fuego
                ct_update(&g_actions, &g_combat, &troop, &g_props, &terrain, &player, clock_day(world_time), dt, log, sizeof(log));
            g_actions.grass = g_climate.snow_cover < 0.3f; // con nieve no hay pasto
            if (!gallery_mode && !cave)
                fg_update(&g_actions, &g_combat, &player, &troop, &terrain, &g_memory, world_time, g_climate.temperature,
                          !menu && !hz_blocks_input(&g_hazards) && !ig_blocks_input(&g_actions), dt, log, sizeof(log));
            if (start_hare && !gallery_mode && !cave && frame >= 4) // prueba: la liebre que salta (o huye), de lado
                fg_test_hare(&g_actions, player.pos.x, player.pos.z, rig.yaw, start_hare, dt);
            if (!gallery_mode && !cave)
                dz_update(&g_dz, &g_climate, &camp, &g_actions, &g_props, &troop, &g_combat, &player, &terrain, world_time,
                          dt, log, sizeof(log));
            if (start_aim && !gallery_mode) { // prueba: arco tenso, para ver la curva de la mira
                snprintf(g_actions.hands.right.id, sizeof(g_actions.hands.right.id), "arma.distancia.arco_compuesto");
                g_actions.hands.right.kind = INV_HANDS_TWO;
                g_actions.hands.left.id[0] = '\0';
                g_actions.hands.sheathed = g_actions.hands.right_away = g_actions.hands.left_away = false;
                g_combat.aiming = true;
                g_combat.draw = 0.8f;
                g_combat.aim_pitch = 0.12f;
                player.yaw = rig.yaw;
            }
            if (start_target && frame == 30 && !gallery_mode) // prueba: como pulsar O con enemigos cerca
                cb_cycle_target(&g_combat, &g_actions, &terrain, &player, 1, log, sizeof(log));
            if (start_guards && frame == 3 && !gallery_mode) // prueba: dos integrantes sin oficio clave pasan a soldados
                for (int i = 0, k = 0; i < troop.count && k < 2; i++)
                    if (troop.members[i].role == ROLE_COOK || troop.members[i].role == ROLE_SCOUT || troop.members[i].role == ROLE_NONE)
                        troop_assign_role(&troop, troop.members[i].id, ROLE_SOLDIER), k++;
            if (start_raid && frame == 30 && !gallery_mode) cb_test_raid(&g_combat, &g_actions, &player, &terrain, log, sizeof(log));
            if (start_escort >= 0 && frame == 5 && !gallery_mode) { // prueba: la escolta fuera, con su orden
                hz_force(&g_hazards, "escolta", &player, &g_actions, &troop, &terrain);
                g_actions.escort_order = start_escort;
            }
            if (start_back && frame == 30 && !gallery_mode) // prueba: la espalda ganada (y el rehen)
                cb_test_back(&g_combat, &player, start_back == 2, log, sizeof(log));
            if (start_breath && frame == 20 && !gallery_mode) // prueba: el ultimo aliento (de rodillas, en pie o la muerte)
                cb_test_breath(&g_combat, start_breath);
            if (start_stamina >= 0.0f && frame == 20 && !gallery_mode) // prueba: el aguante que queda (sano, rinde 1)
                player_stamina_spend(player_stamina() - start_stamina);
            if (start_cover && frame == 25 && !gallery_mode) { // prueba: el obstaculo mas cercano (un tronco, una roca, una peña), y C
                Vector3 cc;
                float cr;
                for (float d = 2.0f; d < 90.0f && !player.covered; d += 2.0f)
                    for (int k = 0; k < 12 && !player.covered; k++) {
                        float a = (float)k * PI / 6.0f, x = player.pos.x + sinf(a) * d, z = player.pos.z + cosf(a) * d;
                        if (!terrain_cover_near(&terrain, x, z, 1.0f, &cc, &cr)) continue;
                        player.pos.x = x, player.pos.z = z, player.pos.y = terrain_height(&terrain, x, z);
                        ga_toggle_cover(&g_actions, &g_props, &terrain, &player);
                    }
            }
            if (start_torch && frame == 3 && !gallery_mode) { // prueba: la antorcha encendida en la mano izquierda
                const InvItem *torch = inventory_find(&g_inventory, "utileria.objeto.antorcha");
                if (torch) hands_equip(&g_actions.hands, torch, HAND_LEFT), g_actions.hands.sheathed = g_actions.hands.left_away = false, g_actions.torch_lit = true;
            }
            if (start_cave && frame == 4 && !gallery_mode) { // prueba: adentro de una cueva de ese tipo, en una sala o ante un objeto
                if (!cv_test_enter(&g_actions, &player, &terrain, start_cave, &rig.yaw)) snprintf(log, sizeof(log), "--cueva %s: no hay", start_cave);
                start_cave = NULL;
            }
            if (start_explore && frame == 8 && !gallery_mode && !cv_test_explore(&player, &terrain)) // prueba: explorar la cueva mas cercana
                snprintf(log, sizeof(log), "%s", "--explorar: no hay una cueva a menos de 30 m");
            if (start_cave_f && frame == 20 && !gallery_mode) // prueba: F en la cueva (tomar, encender, liberar)
                cv_test_press(&g_actions, &g_combat, &troop, &g_props, &player, &terrain, log, sizeof(log));
            if (start_hands && frame == 30 && !gallery_mode) { // prueba: como pulsar 1 (la espada) o 2 (el escudo)
                if (!strcmp(start_hands, "escudo")) hands_toggle_hand(&g_actions.hands, HAND_RIGHT);
                else if (!strcmp(start_hands, "espada")) hands_toggle_hand(&g_actions.hands, HAND_LEFT);
                else if (!strcmp(start_hands, "nada")) hands_toggle_sheathe(&g_actions.hands);
            }
            if (start_crouch && !gallery_mode) { // prueba: agachado (X), de perfil para ver la postura
                player.crouching = true;
                if (frame == 3) player.yaw = rig.yaw + PI / 2;
            }
            if (start_cam_turn != 0.0f && !start_ride && frame == 6 && !gallery_mode) // --giro-camara a pie: gira el jugador
                player.yaw = rig.yaw - start_cam_turn * DEG2RAD;                      // (de lado: la guardia o la estocada)
            if (last_champion != prev_champion) show_card = true; // ficha al conocerlo
            advance_days(&troop, &rng, &day, world_time, &terrain, log, sizeof(log));
            if (input_action_pressed(KA_CARD) && !ig_blocks_input(&g_actions)) // U: la ficha del gran guerrero (en el inventario, U cambia la mochila)
                show_card = !show_card && last_champion >= 0;
            if (!cave) memmap_visit(&g_memory, player.pos.x, player.pos.z, dt, world_time);
            if (!cave) { // la vista (tatuajes del grifo, lapislazuli): el mapa se descubre mas lejos
                static float reveal_t = 0.0f;
                float per = ig_stat(&g_actions, STAT_PERCEPTION);
                if (per > 0.0f && (reveal_t += dt) > 1.0f) {
                    reveal_t = 0.0f;
                    memmap_reveal(&g_memory, player.pos.x, player.pos.z, 30.0f * per, 30.0f, world_time);
                }
            }
            if (!cave && input_action_pressed(KA_MARK)) { // M: marcar el lugar (Ctrl+M es la vista orbital)
                MarkerKind kind = IsKeyDown(KEY_LEFT_SHIFT) ? MARKER_DANGER : MARKER_INTEREST;
                bool placed = memmap_toggle_marker(&g_memory, player.pos.x, player.pos.z, kind, 6.0f);
                snprintf(log, sizeof(log), "%s", placed ? T("Marcaste este lugar en el mapa.") : T("Quitaste la marca."));
            }
        }
        if (pg_active() && (g_combat.player.down || g_combat.player.dead)) pg_cancel(); // abatido: se acabo el ubicar
        if (pg_active()) { // ubicando una obra: la vista aerea del campamento (src/game/place_game.c)
            pg_camera(&cam);
            pg_set_world(camp.yurts, camp.yurt_count, camp.fire, g_actions.camps[0].used, camp.trees, camp.tree_count);
            pg_update(&g_actions, &g_props, &terrain, cam, VIRTUAL_W, VIRTUAL_H, dt, log, sizeof(log));
            pg_camera(&cam);
        } else if (cv_inside()) { // la camara de la cueva: la misma orbita, sin salir de la roca
            camera_input(&rig, dt);
            cv_camera(&terrain, &cam, rig.yaw, rig.pitch, rig.dist, rig.lift);
        } else {
            camera_update(&rig, &cam, &player, &terrain, &camp, dt);
            if (kit_type >= 0) { // --edificios: todas las variantes de un tipo, desde el frente y arriba
                int rows = kit_region >= 0 ? 1 : REGION_COUNT;
                Vector3 a = kit_spot(&terrain, kit_type, 0, 0), b = kit_spot(&terrain, kit_type, rows - 1, BK_VARIANTS - 1);
                Vector3 c = { (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f + 2.0f, (a.z + b.z) * 0.5f };
                float span = fmaxf(b.x - a.x, b.z - a.z) + fminf(12.0f, kit_spot(&terrain, kit_type, 0, 1).x - a.x); // las obras chicas, mas cerca
                cam.target = c;
                Vector3 dir = rows > 1 ? (Vector3){ 1.0f, 0.75f, 0.55f } : (Vector3){ 0.5f, 0.62f, 1.0f }; // una sola fila: de costado
                cam.position = Vector3Add(c, Vector3Scale(Vector3Normalize(dir), g_drone > 0.0f ? g_drone : span * (rows > 1 ? 0.95f : 0.8f))); // --dron: mas cerca
            }
            if (feat_group >= 0) { // --formaciones: las filas, de tres cuartos
                Vector3 a = feat_spot(&terrain, 0, 0), b = feat_spot(&terrain, FEAT_GROUPS[feat_group].n - 1, VF_VARIANTS - 1);
                Vector3 c = { (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f + 4.0f, (a.z + b.z) * 0.5f };
                cam.target = c;
                cam.position = Vector3Add(c, Vector3Scale(Vector3Normalize((Vector3){ 1.0f, 0.42f, 0.5f }), fmaxf(b.x - a.x, b.z - a.z) * 0.72f + 10.0f));
            }
            if (seen) { // --ver: la camara de tres cuartos, desde el frente (+X), arriba y a la derecha (o la de --desde)
                const InvItem *it = seen->item;
                float size = fmaxf(fmaxf(it->w, it->h), it->l), hgt = fmaxf(it->h, 0.05f);
                Vector3 from_dir = Vector3Normalize(view_from_dir(view_from, (Vector3){ 1.0f, 0.55f, 0.75f }));
                cam.target = (Vector3){ seen->pos.x, seen->pos.y + hgt * 0.5f, seen->pos.z };
                cam.position = Vector3Add(cam.target, Vector3Scale(from_dir, fmaxf(0.45f, size * 2.2f)));
                if (helmet_body) { // un casco puesto: la cabeza de cerca, con su pose (el origen del casco es el centro del craneo)
                    Matrix hm = ga_helmet_demo_matrix(&g_props, helmet_body, seen->pos, helmet_time);
                    float head = sqrtf(hm.m0 * hm.m0 + hm.m1 * hm.m1 + hm.m2 * hm.m2); // la escala de la cabeza (1: el comun)
                    cam.target = (Vector3){ hm.m12, hm.m13, hm.m14 };
                    cam.position = Vector3Add(cam.target, Vector3Scale(from_dir, 0.62f * head));
                } else if (patron_demo && strcmp(it->category, "personaje") != 0) { // un animal: los dos en fila, de costado
                    float span = 2.0f * fmaxf(it->l, 0.3f) + 0.6f;
                    cam.target.x += (span - fmaxf(it->l, 0.3f)) * 0.5f;
                    cam.position = Vector3Add(cam.target, Vector3Scale(Vector3Normalize((Vector3){ 0.25f, 0.3f, 1.0f }), span * 1.05f));
                } else if (patron_demo) { // --patron: de cerca, el guardado o el empunado (ga_draw_patron_demo), de frente o de espaldas
                    cam.target.z += patron_demo == 2 ? 0.95f : -0.95f;
                    Vector3 dir = patron_back ? (Vector3){ -1.0f, 0.3f, -0.55f } : (Vector3){ 1.0f, 0.3f, 0.55f };
                    cam.position = Vector3Add(cam.target, Vector3Scale(Vector3Normalize(dir), hgt * 1.25f));
                }
            }
        }
        terrain_update(&terrain, player.pos);
        if (!gallery_mode) vegetation_update(&terrain, player.pos); // las matas de las celdas nuevas
        // Clima: estacion, tiempo, nieve, lagos y glaciares (la galeria se ve siempre igual).
        Climate climate = climate_at(world_time, terrain.seed);
        if (gallery_mode) climate = (Climate){ .clouds = 0.1f, .temperature = 20.0f };
        if (!gallery_mode) {
            apply_climate_look(&terrain, &climate);
            props_set_season(&g_props, clock_season(clock_day(world_time)));
            weather_update(&weather, &climate, dt);
        }
        g_climate = climate;
        terrain_set_haze(&terrain, sky_clear_color(climate.clouds)); // la bruma del horizonte, del color del cielo
        { // lo que se oye: el ambiente de donde esta (o el de la cueva) y sus pasos
            const Player *ear = cv_inside() ? cv_player() : &player;
            AuFrame af = { .terrain = &terrain, .climate = &climate, .world_time = world_time, .pos = ear->pos, .cam = cam,
                           .playing = in_game && !orbital && !gallery_mode, .paused = in_game && (menu_visible(&menu) || !has_keyboard),
                           .cave = cv_inside(), .moving = ear->moving && ear->grounded, .running = ear->stance == STANCE_RUN,
                           .noise = ear->noise, .mounted = g_actions.mounted >= 0, .wading = g_hazards.wading && !cv_inside(),
                           .swimming = g_hazards.swimming && !cv_inside() };
            au_update(&af, dt);
        }

        BeginTextureMode(lowres);
        ClearBackground(sky_clear_color(climate.clouds));
        if (in_game && orbital) { // el mundo entero desde lo alto
            ClearBackground((Color){ 14, 18, 28, 255 });
            worldview_build(&view, terrain.world, terrain.plain + 40.0f);
            worldview_draw(&view, terrain.world, orbit_angle, orbit_tilt, player.pos, (float)GetTime());
            char rg[48];
            snprintf(rg, sizeof(rg), "%s", region_name(terrain_region(&terrain, player.pos.x, player.pos.z)));
            ui_text(TextFormat(T("Vista orbital · mundo %u · estás en: %s"), terrain.seed, rg), 10, 10, 10, UI_GOLD_LIGHT);
            ui_text(T("Rojo: guaridas y cuevas · pardo: ruinas · gris: estructuras · torres: pueblos"), 10, VIRTUAL_H - 30, 10, UI_BONE_DIM);
            ui_text(T("Flechas: girar e inclinar · F5 o Esc: volver"), 10, VIRTUAL_H - 18, 10, UI_BONE_DIM);
        } else if (in_game) {
        if (cv_inside()) { // adentro de una cueva: su roca, su oscuridad y su luz (src/game/cave_game.c)
            ClearBackground(cs_loaded() ? cs_fog() : BLACK); // detras de todo, la bruma de la cueva
            rlSetClipPlanes(0.05, 600.0);
            BeginMode3D(cam);
            cv_draw(&g_actions, &g_combat, &g_props, &terrain, world_time, (float)GetTime());
            EndMode3D();
        } else {
        // El firmamento: degradado, resplandor y sol (la galeria, siempre a media mañana).
        float sky_time = gallery_mode ? 400.0f : world_time;
        sky_draw_background(cam, sky_time, climate.clouds, VIRTUAL_W, VIRTUAL_H);
        rlSetClipPlanes(0.1, 3300.0); // el horizonte lejano y el cielo, a ~3 km
        hearth_frame_begin();
        voxs_set_lod(cam.position, gallery_mode ? 1e9f : VOXS_KIT_NEAR); // la galeria y el kit, todo de cerca
        BeginMode3D(cam);
        terrain_draw(&terrain);
        terrain_draw_trees(&terrain, cam); // el pino, el sauce y el arce de voxeles (src/world/trees.h)
        if (!gallery_mode && !g_no_decor) decor_draw(&terrain, &g_props, &g_inventory, cam); // el decorado de OpenGameArt (src/sim/decor.h)
        camp_draw(&camp, (float)GetTime(), climate.snow_cover, !g_actions.fires_out && g_actions.camps[0].used && !g_actions.camps[0].moved,
                  g_dz.tree_burn); // migrado, su fogata queda apagada
        if (!gallery_mode) { // el pasto, la stipa, las flores, los helechos y los juncos cercanos
            VegClearing clear[CAMPS_MAX];
            int nclear = 0;
            for (int i = 0; i < CAMPS_MAX; i++) // los campamentos de la tribu: el pasto pisoteado
                if (g_actions.camps[i].used && !g_actions.camps[i].migrating)
                    clear[nclear++] = (VegClearing){ g_actions.camps[i].x, g_actions.camps[i].z, 16.0f };
            vegetation_draw(&terrain, cam, &climate, (float)GetTime(), &g_dz.fire, clear, nclear, &player.pos, 1);
        } else {
            vegetation_look(cam, &climate, (float)GetTime()); // las matas del inventario en la galeria (props)
        }
        if (gallery_mode && kit_type < 0 && feat_group < 0 && !helmet_body) gallery_draw(&gallery);
        if (patron_demo && seen) ga_draw_patron_demo(&g_props, &g_inventory, seen->item->id, seen->pos, 1.0f);
        if (helmet_body) ga_draw_helmet_demo(&g_props, helmet_body, seen->item, seen->pos, helmet_time); // --ver <casco>: puesto
        if (feat_group >= 0)
            for (int row = 0; row < FEAT_GROUPS[feat_group].n; row++)
                for (int v = 0; v < VF_VARIANTS; v++) {
                    VoxFeature f = FEAT_GROUPS[feat_group].kind[row];
                    Vector3 at = feat_spot(&terrain, row, v);
                    if (f == VF_ICEBERG || f == VF_FLOE) at.y += 1.0f; // a flote (aca, sobre el suelo)
                    voxs_draw_feature(f, v, at, 0.0f, 1.0f, WHITE);
                }
        if (kit_type >= 0)
            for (int row = 0; row < (kit_region >= 0 ? 1 : REGION_COUNT); row++)
                for (int v = 0; v < BK_VARIANTS; v++)
                    voxs_draw_kit((BkType)kit_type, (Region)(kit_region >= 0 ? kit_region : row), v, kit_spot(&terrain, kit_type, row, v), 0.0f, 1.0f, WHITE);
        Vector3 seat; // montado: la pelvis del jinete, en el asiento de la montura (con su clip, antes de dibujarla)
        bool seated = !gallery_mode && fg_mount_seat(&g_actions, &g_props, &terrain, (float)GetTime(), &seat);
        bool player_model = !gallery_mode && ga_draw_player(&g_actions, &g_props, &player, seated ? &seat : NULL, (float)GetTime());
        if (gallery_mode && !patron_demo && !helmet_body) player_draw(&player); // con --patron o un casco puesto, sin el jugador (tapaba la prueba)
        else if (!gallery_mode) cb_draw_world(&g_combat, &g_props, &g_actions, &terrain, &player, player_model, (float)GetTime());
        if (!gallery_mode) forge_draw_world(&terrain, player.pos); // las vetas de hierro cercanas
        if (!gallery_mode) ga_draw_world(&g_actions, &g_props, &terrain, &troop, &player, (float)GetTime(), clock_is_night(world_time));
        if (!gallery_mode) wd_draw_world(&g_actions, &g_props, &terrain, &player, (float)GetTime());
        if (!gallery_mode) ct_draw_world(&g_actions, &terrain, &player, (float)GetTime(), world_time); // las ciudades y aldeas
        if (!gallery_mode) dg_draw_world(&terrain); // calaveras y huesos donde murio el jugador
        if (!gallery_mode) fg_draw_world(&g_actions, &g_props, &terrain, (float)GetTime());
        if (!gallery_mode) ig_draw_world(&g_actions, &terrain, (float)GetTime());
        if (!gallery_mode) trv_draw_world(&g_actions, &troop, (float)GetTime());
        if (!gallery_mode) td_draw_world(&g_actions, &g_props, &terrain, &player, (float)GetTime()); // las caravanas
        if (!gallery_mode) dz_draw_world(&g_dz, &terrain, (float)GetTime());
        if (!gallery_mode) { // translucida: despues de lo opaco; con la espuma de quien esta en el agua
            Vector4 ripples[TERRAIN_RIPPLES];
            terrain_set_ripples(ripples, wg_ripples(&g_actions, &troop, &g_combat, &player, &terrain, ripples, TERRAIN_RIPPLES));
            terrain_draw_water(&terrain, (float)GetTime());
        }
        if (!gallery_mode) terrain_draw_falls(&terrain, (float)GetTime());
        if (!gallery_mode) pg_draw_world(&g_actions, &g_props, &terrain, (float)GetTime()); // la obra por ubicar, translucida
        hearth_draw_smoke(cam, (float)GetTime(), climate.wind, gallery_mode ? 1.0f : clock_light(world_time)); // el humo, oscurecido de noche como todo
        if (gallery_mode) hearth_draw_flames((float)GetTime(), climate.wind);
        if (!gallery_mode) hz_draw_world(&g_hazards, &terrain, &g_actions, &troop, (float)GetTime());
        if (!gallery_mode) clouds_draw(&terrain, cam, world_time, climate.clouds, climate.wind, sky_clear_color(climate.clouds));
        EndMode3D();
        if (!gallery_mode) { // la galeria se ve siempre de dia
            // Dentro de una nube (en una cumbre alta): niebla.
            clouds_draw_mist(clouds_mist(&terrain, cam.position, world_time, climate.clouds), VIRTUAL_W, VIRTUAL_H);
            // Noche: se oscurece todo y se suman las estrellas, las llamas y el brillo de los fuegos.
            // Desde arriba, para ubicar una obra, se ve como de dia.
            sky_apply_tint(pg_active() ? (float)(clock_day(world_time) - 1) * GAME_SECONDS_PER_DAY + 400.0f : world_time, climate.clouds,
                           VIRTUAL_W, VIRTUAL_H);
            BeginMode3D(cam);
            sky_draw_stars(&sky, cam, world_time, climate.clouds);
            sky_draw_moon(cam, world_time, climate.clouds);
            hearth_draw_flames((float)GetTime(), climate.wind); // los fuegos encendidos de este cuadro
            weather_draw(&weather, &climate, cam, (float)GetTime(), clock_light(world_time));
            EndMode3D();
            Vector3 light_pos[SKY_MAX_LIGHTS];
            float light_radius[SKY_MAX_LIGHTS];
            light_pos[0] = (Vector3){ camp.fire.x, camp.fire.y + 0.4f, camp.fire.z };
            // Como se dibuja: la lluvia apaga la fogata; disuelto o migrado, quedo apagada.
            light_radius[0] = !g_actions.fires_out && g_actions.camps[0].used && !g_actions.camps[0].moved ? 9.0f : 0.0f;
            int lights = 1 + ga_lights(&g_actions, &g_props, &troop, &player, clock_is_night(world_time), light_pos + 1, light_radius + 1,
                                       SKY_MAX_LIGHTS - 1);
            lights += wd_cave_lights(&terrain, &player, light_pos + lights, light_radius + lights, SKY_MAX_LIGHTS - lights); // las bocas habitadas
            sky_draw_lights(cam, light_pos, light_radius, lights, world_time, (float)GetTime(), VIRTUAL_W, VIRTUAL_H);
            weather_draw_screen(&weather, &climate, VIRTUAL_W, VIRTUAL_H);
            cb_draw_overlay(&g_combat, &g_actions, &troop, cam, VIRTUAL_W, VIRTUAL_H);
            fg_draw_overlay(&g_actions, &terrain, cam, VIRTUAL_W, VIRTUAL_H);
            ag_draw_overlay(&g_actions, &troop, cam, VIRTUAL_W, VIRTUAL_H);
        }
        } // afuera
        rlSetClipPlanes(RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR);
        if (kit_type >= 0) { // el nombre de cada fila (region) y lo que se ve
            ui_strip((Rectangle){ 0, 0, (float)VIRTUAL_W, 30 }, UI_METAL_GOLD);
            bool ruins = kit_type == BK_RUIN_FORT || kit_type == BK_RUIN_CITY || kit_type == BK_RUIN_TOWN;
            const char *what = kit_type >= BK_SHELTER && !ruins ? T("Kit de edificios: %s · las obras de la tribu sin modelo: 0 y 1, las chicas; 2 y 3, las grandes")
                             : ruins ? T("Kit de edificios: %s · cuatro ruinas, una por sitio")
                                                                                     : T("Kit de edificios: %s · variantes 0 y 1, chicas (aldeas y tribus); 2 y 3, grandes (capitales)");
            ui_text(TextFormat(what, kit_region >= 0 ? T(bk_name((BkType)kit_type, (Region)kit_region)) : T(KIT_NAMES[kit_type])), 6, 7, 10, UI_GOLD_LIGHT);
            for (int row = 0; row < (kit_region >= 0 ? 1 : REGION_COUNT); row++) {
                Region rg = kit_region >= 0 ? (Region)kit_region : (Region)row;
                Vector3 p = kit_spot(&terrain, kit_type, row, 0);
                p.x -= 9.0f, p.y += 1.0f;
                Vector2 sc = GetWorldToScreenEx(p, cam, VIRTUAL_W, VIRTUAL_H);
                const char *name = bk_available((BkType)kit_type, rg) ? TextFormat("%s: %s", T(region_name(rg)), T(bk_name((BkType)kit_type, rg)))
                                                                    : TextFormat(T("%s: no tiene"), T(region_name(rg)));
                ui_text(name, (int)sc.x, (int)sc.y, 10, UI_BONE);
            }
        } else if (feat_group >= 0) { // el nombre de cada fila
            ui_strip((Rectangle){ 0, 0, (float)VIRTUAL_W, 30 }, UI_METAL_GOLD);
            ui_text(T("Formaciones del paisaje · cuatro variantes de cada una"), 6, 7, 10, UI_GOLD_LIGHT);
            for (int row = 0; row < FEAT_GROUPS[feat_group].n; row++) {
                Vector3 p = feat_spot(&terrain, row, 0);
                p.x -= 12.0f, p.y += 1.0f;
                Vector2 sc = GetWorldToScreenEx(p, cam, VIRTUAL_W, VIRTUAL_H);
                ui_text(T(FEAT_GROUPS[feat_group].name[row]), (int)sc.x, (int)sc.y, 10, UI_BONE);
            }
        } else if (gallery_mode) {
            gallery_draw_labels(&gallery, cam, player.pos, VIRTUAL_W, VIRTUAL_H);
        } else if (!menu_visible(&menu) && pg_active()) {
            pg_draw_hud(&g_actions, VIRTUAL_W, VIRTUAL_H); // la vista aerea: solo lo de la obra
        } else if (!menu_visible(&menu)) {
            cb_draw_tunnel(&g_combat, VIRTUAL_W, VIRTUAL_H); // el ultimo aliento: el halo, debajo de todo el HUD
            draw_hud(&troop, world_time, ga_hands_text(&g_actions), log, log_age,
                     g_actions.menu_open || g_actions.inv_open || g_actions.equip_open, dlg_panel(&g_actions.dlg, VIRTUAL_H));
            if (cv_inside()) cv_draw_plan(&terrain, VIRTUAL_W - MINIMAP_RADIUS - 10, MINIMAP_RADIUS + 13, MINIMAP_RADIUS); // el plano de la cueva
            else {
                minimap_set_world(&minimap, terrain.world, terrain.plain);
                minimap_draw(&minimap, &g_memory, (Vector2){ VIRTUAL_W - MINIMAP_RADIUS - 10, MINIMAP_RADIUS + 13 },
                             player.pos, rig.yaw, player.yaw, world_time);
            }
            draw_clock_bar(VIRTUAL_W - MINIMAP_RADIUS - 10, 2 * MINIMAP_RADIUS + 19, 2 * MINIMAP_RADIUS - 8, world_time);
            draw_weather_text(VIRTUAL_W - 14, 2 * MINIMAP_RADIUS + 27, &climate, terrain_region(&terrain, player.pos.x, player.pos.z));
            ga_draw_hud(&g_actions, &g_props, &troop, &player, VIRTUAL_W, VIRTUAL_H);
            // La placa de las constantes bajo el minimapa: vida, calor del cuerpo, sed y aguante.
            const int vy = 2 * MINIMAP_RADIUS + 40;
            hud_vitals_frame(VIRTUAL_W - 10, vy - 3, 4);
            cb_draw_hud(&g_combat, &g_actions, &troop, VIRTUAL_W - 14, vy, VIRTUAL_W, VIRTUAL_H);
            hz_draw_hud(&g_hazards, &troop, VIRTUAL_W - 14, vy + 22, VIRTUAL_W, VIRTUAL_H);
            wg_draw_hud(&g_actions, VIRTUAL_W - 14, vy + 44);
            if (g_actions.mounted >= 0) hud_mount(&g_actions, VIRTUAL_W - 14, vy + 66); // a caballo corre la montura
            else hud_stamina(VIRTUAL_W - 14, vy + 66);
            // La barra rapida (1..9) abajo a la izquierda. Las acciones, las obras y fabricar van en Tab.
            if (!ig_blocks_input(&g_actions) && !ga_menu_open(&g_actions) && !g_actions.dlg.open) {
                hud_quickbar(&g_actions, &g_props, &player, 6, VIRTUAL_H - 54);
                hud_escort_orders(&g_actions, &troop, 42, VIRTUAL_H - 84); // atacar, defender, seguir (con la escolta fuera)
                if (!cv_inside()) cb_draw_buttons(&g_combat, &g_actions, VIRTUAL_W, VIRTUAL_H); // H J K L, abajo a la derecha
            }
            cg_draw_hud(&g_actions, &troop, VIRTUAL_W); // la tribu en marcha
            cv_draw_hud(&g_actions, VIRTUAL_W, VIRTUAL_H); // F en la cueva, o en su boca: explorar
            if (!cv_inside()) { // lo que hace F afuera
                fg_draw_hud(&g_actions, VIRTUAL_W, VIRTUAL_H);
                td_draw_hud(VIRTUAL_W, VIRTUAL_H);
                ct_draw_hud(VIRTUAL_W, VIRTUAL_H); // F junto a la muralla: la escala, la puerta
                forge_draw_hud(&terrain, &player, VIRTUAL_W, VIRTUAL_H); // F junto a una veta
            }
            ig_draw(&g_actions, &g_combat, &g_props, &player, VIRTUAL_W, VIRTUAL_H);
            if (!ig_blocks_input(&g_actions) && !ga_menu_open(&g_actions)) tg_draw_hud(&g_actions, VIRTUAL_W, VIRTUAL_H);
            hud_draw_picker(&g_actions, &g_props, &player, VIRTUAL_W, VIRTUAL_H); // elegir que va en una casilla
            tg_draw(&g_actions, VIRTUAL_W, VIRTUAL_H);
            if (show_card) draw_champion_card(&troop, last_champion);
            if (show_controls) menu_draw_controls(VIRTUAL_W / 2 - 200, 90, 400, 140);
            hz_draw_fade(&g_hazards, VIRTUAL_W, VIRTUAL_H); // al despertar en la playa (el tiburon), sobre todo
            if (cv_loading()) cv_draw_loading(&terrain, VIRTUAL_W, VIRTUAL_H); // explorar: la cueva se carga aparte
        }
        }
        menu_draw(&menu, in_game,
                  TextFormat("v%s (build %d) · %d fps%s", ESTEPA_VERSION, ESTEPA_BUILD_CODE, GetFPS(),
                             in_game ? TextFormat(" · %s: %+d", T(overlord.name), (int)overlord.relation) : ""),
                  VIRTUAL_W, VIRTUAL_H);
        ui_legend_draw(VIRTUAL_W, VIRTUAL_H); // la leyenda de lo que esta bajo el puntero
        if (in_game && !menu_visible(&menu) && (platform_touch_ui() || g_force_touch)) draw_touch_buttons();
        if (show_diag) draw_diagnostics(has_keyboard);
        if (!has_keyboard) draw_keyboard_notice();
        // Lo translucido (humo, agua, nubes) baja el alfa del cuadro: se deja opaco para que la
        // captura y la minifoto de la partida se vean como en pantalla.
        rlDrawRenderBatchActive();
        rlColorMask(false, false, false, true);
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, WHITE);
        rlDrawRenderBatchActive();
        rlColorMask(true, true, true, true);
        EndTextureMode();

        // Escala a la ventana conservando la proporcion (con bandas si hace falta).
        float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
        float scale = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
        Rectangle src = { 0, 0, (float)VIRTUAL_W, -(float)VIRTUAL_H };
        Rectangle dst = { (sw - VIRTUAL_W * scale) * 0.5f, (sh - VIRTUAL_H * scale) * 0.5f, VIRTUAL_W * scale, VIRTUAL_H * scale };
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(lowres.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndDrawing();

        if (start_save >= 0 && frame >= shot_frames) { // prueba: guardar con la foto del ultimo cuadro
            Image shot = LoadImageFromTexture(lowres.texture);
            ImageFlipVertical(&shot);
            if (!save_write(start_save, &gs, shot, err, sizeof(err))) TraceLog(LOG_WARNING, "%s", err);
            UnloadImage(shot);
            start_save = -1;
        }
        int seq_k = shot_frames - frame; // --secuencia: las fotos de antes de la final, <foto>_00.png, _01...
        if (shot_path && shot_seq > 0 && seq_k > 0 && seq_k % shot_step == 0 && seq_k / shot_step <= shot_seq) {
            char seq[512];
            size_t n = strlen(shot_path);
            int cut = n > 4 && !strcmp(shot_path + n - 4, ".png") ? (int)n - 4 : (int)n;
            snprintf(seq, sizeof(seq), "%.*s_%02d.png", cut, shot_path, shot_seq - seq_k / shot_step);
            Image img = LoadImageFromTexture(lowres.texture);
            ImageFlipVertical(&img);
            ExportImage(img, seq);
            UnloadImage(img);
        }
        if (shot_path && frame >= shot_frames) {
            Image img = LoadImageFromTexture(lowres.texture);
            ImageFlipVertical(&img);
            ExportImage(img, shot_path);
            UnloadImage(img);
            int planted, drawn;
            vegetation_stats(&planted, &drawn);
            printf("Vegetacion: %d matas sembradas, %d dibujadas (en %.0f, %.0f)\n", planted, drawn, player.pos.x, player.pos.z);
            int lods[3];
            int trees = trees_drawn(lods);
            printf("Arboles: %d dibujados (%d de cerca, %d a media distancia, %d de lejos)\n", trees, lods[0], lods[1], lods[2]);
            int dc[DECOR_CLASSES];
            int decor = terrain_decor_count(&terrain, dc);
            printf("Decorado: %d en los trozos cargados (%d crestas, %d grandes, %d medianos, %d al pie de los arboles, %d hechos por el hombre)%s\n",
                   decor, dc[DECOR_CLASS_RIDGE], dc[DECOR_CLASS_BIG], dc[DECOR_CLASS_MEDIUM], dc[DECOR_CLASS_FOOT], dc[DECOR_CLASS_HUMAN],
                   g_no_decor ? ", sin dibujar (--sin-decorado)" : "");
            {
                float lv[AMB_COUNT];
                au_levels(lv);
                char sl[256] = "";
                for (int i = 0, n = 0; i < AMB_COUNT; i++)
                    if (lv[i] >= 0.01f) n += snprintf(sl + n, sizeof(sl) - (size_t)n, "%s%s %.2f", n ? ", " : "", au_layer_name(i), lv[i]);
                float dr, dc, dm;
                au_near(&dr, &dc, &dm);
                printf("Sonido: %s (el rio a %.0f m, la cascada a %.0f, el mar a %.0f)\n", sl[0] ? sl : "nada", fminf(dr, 9999.0f),
                       fminf(dc, 9999.0f), fminf(dm, 9999.0f));
                sl[0] = 0;
                for (int i = 0, n = 0; i < SND_COUNT; i++)
                    if (au_played(i) && n < (int)sizeof(sl) - 40) n += snprintf(sl + n, sizeof(sl) - (size_t)n, "%s%s x%d", n ? ", " : "", au_sound_name(i), au_played(i));
                printf("Sonidos sueltos: %s\n", sl[0] ? sl : "ninguno");
            }
            printf("Jugador: (%.2f, %.2f, %.2f)%s\n", player.pos.x, player.pos.y, player.pos.z,
                   g_hazards.swimming ? ", nadando" : g_hazards.wading ? ", vadeando" : ""); // (las colisiones, al caminar)
            if (g_actions.mounted >= 0) { // --montado: la marcha de la montura (mount_follow y anim_quadruped)
                const Animal *m = &g_actions.animals[g_actions.mounted];
                printf("Montura: %s a %.2f m/s\n", anim_quadruped(m), m->speed);
            }
            break;
        }
    }

    if (pause_shot.data) UnloadImage(pause_shot);
    icons_unload();
    settings_free();
    menu_unload(&menu);
    if (gallery_mode) gallery_unload(&gallery);
    props_unload(&g_props);
    inventory_free(&g_inventory);
    minimap_unload(&minimap);
    memmap_free(&g_memory);
    camp_unload(&camp);
    terrain_unload(&terrain);
    clouds_unload();
    hearth_unload();
    terrain_unload_gpu();
    cp_unload(), cs_unload();
    voxs_unload();
    trees_unload();
    au_unload();
    model_light_unload();
    UnloadRenderTexture(lowres);
    CloseWindow();
    return 0;
}
