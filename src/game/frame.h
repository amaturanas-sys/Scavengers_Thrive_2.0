// El cuadro: la camara, las colisiones con las obras, el paso de los dias, el clima y el estado de la partida que
// comparten main.c y render_hud.c. El estado vive aca (antes eran static de main.c); main.c lo usa con estas
// declaraciones.
#ifndef ESTEPA_FRAME_H
#define ESTEPA_FRAME_H

#include <stdbool.h>

#include "raylib.h"
#include "sim/camview.h"
#include "sim/climate.h"
#include "sim/inventory.h"
#include "sim/memory_map.h"
#include "sim/troop.h"
#include "game/actions_game.h"
#include "game/combat_game.h"
#include "game/death_game.h"
#include "game/hazards_game.h"
#include "game/player.h"
#include "world/camp.h"
#include "world/terrain.h"

// La pantalla virtual (640x360) y el radio del minimapa, en pixeles.
#ifndef VIRTUAL_W
#define VIRTUAL_W 640
#define VIRTUAL_H 360
#define MINIMAP_RADIUS 50
#endif

#ifndef WORLD_SEED
#define WORLD_SEED 1206u // ano de la fundacion del Imperio mongol: el mundo de las pruebas
#endif

// La camara orbita al jugador. N cambia de vista (src/sim/camview.h): cerca, sobre el hombro (la de serie),
// a media distancia y lejos; la rueda acerca y aleja, y el arrastre con el boton derecho la inclina.
typedef struct {
    float yaw, pitch, dist;
    CamView view;
    float want_pitch, want_dist; // adonde llegan, suaves, al cambiar de vista o con la rueda
    float lift;                  // el punto que mira, sobre los ojos (el de la vista)
    float eye;                   // la altura de los ojos, suave (agacharse no salta)
    float ride;                  // 0 a pie, 1 a caballo: mas alto y mas lejos
    float ride_lift;             // m: lo que sube el jinete (player.draw_lift a caballo), suave
    float bump;                  // rad: lo que sube sobre una obra que tiene detras (una yurta, una tienda)
} CameraRig;

#define RIDE_LIFT 1.1f // m: lo que sube el jinete (player.draw_lift a caballo)

// El estado del juego (antes, static de main.c): lo comparten el cuadro, el HUD y main.
extern MemoryMap g_memory;
extern Inventory g_inventory;
extern Props g_props;
extern GameActions g_actions;
extern Hazards g_hazards;
extern Combat g_combat;
extern Disasters g_dz;
extern Climate g_climate;

extern bool g_decor_census; // --censo-decorado
extern bool g_no_decor;     // --sin-decorado: sin el decorado de OpenGameArt (para comparar antes y despues)
extern float g_drone;       // --dron: la camara a tantos metros (pruebas y capturas de una ciudad entera)

void camera_set_view(CameraRig *rig, CamView v, bool snap);
void camera_input(CameraRig *rig, float dt);
void camera_update(CameraRig *rig, Camera3D *cam, const Player *p, const Terrain *t, const Camp *camp, float dt);
void collide_player(const Terrain *t, const Camp *camp, Vector3 from, Player *p, bool mounted);
void debug_camp_actions(Troop *t, Rng *rng, float *world_time, int *last_champion, char *log, size_t log_len);
void advance_days(Troop *t, Rng *rng, int *day, float world_time, const Terrain *terrain, char *log, size_t log_len);
void apply_climate_look(Terrain *terrain, const Climate *c);
void world_reset(Terrain *terrain, Camp *camp, unsigned seed);
bool ashore(const Terrain *t, Player *p);
unsigned fresh_seed(void);
void game_new(GameState *g, Terrain *terrain, Camp *camp, unsigned seed, int start_day, float start_minute, char *log, size_t len);
void go_to(const Terrain *t, Player *p, const char *what);

#endif
