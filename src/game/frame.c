// El cuadro del juego: la camara, las colisiones con las obras, el paso de los dias, el clima y el estado de la
// partida. Antes era la primera mitad de src/main.c; main.c queda con los argumentos, el arranque y el bucle.
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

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

MemoryMap g_memory;
Inventory g_inventory; // assets/inventario.tsv: lo usan las acciones y los objetos del mundo
Props g_props;
GameActions g_actions;
Hazards g_hazards;   // frio, barro, hielo, socavones y rescates
Combat g_combat;     // salud, heridas, enemigos y combate
Disasters g_dz; // fuego, rayos y lluvia torrencial
Climate g_climate;   // clima del cuadro anterior (lo usan los peligros)


bool g_decor_census; // --censo-decorado
bool g_no_decor; // --sin-decorado: sin el decorado de OpenGameArt (para comparar antes y despues)
float g_drone; // --dron: la camara a tantos metros (pruebas y capturas de una ciudad entera)

// La vista v: la camara va hacia sus medidas (snap: llega ya, al empezar).
void camera_set_view(CameraRig *rig, CamView v, bool snap) {
    const CamPreset *c = camview_preset(v);
    rig->view = v, rig->want_pitch = c->pitch, rig->want_dist = c->dist;
    if (snap) rig->pitch = c->pitch, rig->dist = c->dist, rig->lift = c->lift;
}

void camera_input(CameraRig *rig, float dt) {
    // Orbita: Q/E o arrastre con boton derecho (sin arrastrar, el derecho cubre); rueda para el zoom.
    // Con Ctrl, Q/E cambian de objetivo en combate (KA_TARGET_LEFT/RIGHT): la camara no gira.
    if (IsKeyDown(KEY_Q) && !input_ctrl()) rig->yaw += 1.8f * dt;
    if (IsKeyDown(KEY_E) && !input_ctrl()) rig->yaw -= 1.8f * dt;
    float dx, dy;
    if (input_right_drag(&dx, &dy)) {
        rig->yaw -= dx * 0.006f;
        rig->pitch = rig->want_pitch = Clamp(rig->pitch + dy * 0.004f, 0.05f, 1.25f);
    }
    rig->want_dist = Clamp(rig->want_dist - GetMouseWheelMove() * 0.8f, CAMVIEW_DIST_MIN, CAMVIEW_DIST_MAX);
    if (g_drone > 0.0f) rig->want_dist = g_drone;
    float k = 1.0f - expf(-10.0f * dt); // en un cuarto de segundo
    rig->pitch += (rig->want_pitch - rig->pitch) * k;
    rig->dist += (rig->want_dist - rig->dist) * k;
    rig->lift += (camview_preset(rig->view)->lift - rig->lift) * k;
    if (g_drone > 0.0f) rig->dist = g_drone;
}

// ¿q esta adentro de la yurta del campamento inicial en y (de 2,25 m de radio: la pared de 1,5 m y el techo hasta
// 2,6 m en el centro), o de la estructura pr del inventario (una caja de sus medidas, con su yaw)? Sin mirar el alto
// (flat), solo la planta.
static bool in_yurt(Vector3 y, Vector3 q, bool flat) {
    float r = sqrtf((q.x - y.x) * (q.x - y.x) + (q.z - y.z) * (q.z - y.z));
    return r < 2.25f && (flat || (q.y > y.y - 0.5f && q.y < y.y + 2.6f - 1.1f * r / 2.25f));
}
static bool in_prop(const Prop *pr, Vector3 q, bool flat) {
    const InvItem *it = pr->item;
    float dx = q.x - pr->pos.x, dz = q.z - pr->pos.z;
    float c = cosf(pr->yaw), s = sinf(pr->yaw);
    float lx = dx * c - dz * s, lz = dx * s + dz * c; // al espacio del modelo (el largo en x, el ancho en z)
    return fabsf(lx) < it->l * 0.5f && fabsf(lz) < it->w * 0.5f && (flat || (q.y > pr->pos.y - 0.5f && q.y < pr->pos.y + it->h));
}

// Empuja q afuera del circulo (cx, cz, r), en la planta.
static void push_circle(Vector3 *q, float cx, float cz, float r) {
    float dx = q->x - cx, dz = q->z - cz, d2 = dx * dx + dz * dz;
    if (d2 >= r * r) return;
    float d = sqrtf(d2);
    if (d < 1e-4f) dx = 1.0f, dz = 0.0f, d = 1.0f;
    q->x = cx + dx / d * r, q->z = cz + dz / d * r;
}
// Empuja q afuera de la caja de pr (sus medidas, con su giro) mas radius, por el lado mas cercano.
static void push_box(Vector3 *q, const Prop *pr, float radius) {
    float dx = q->x - pr->pos.x, dz = q->z - pr->pos.z;
    if (fabsf(dx) > 8.0f || fabsf(dz) > 8.0f) return;
    float c = cosf(pr->yaw), s = sinf(pr->yaw);
    float lx = dx * c - dz * s, lz = dx * s + dz * c; // como in_prop
    float px = pr->item->l * 0.5f + radius - fabsf(lx), pz = pr->item->w * 0.5f + radius - fabsf(lz);
    if (px <= 0.0f || pz <= 0.0f) return;
    if (px < pz) lx += copysignf(px, lx);
    else lz += copysignf(pz, lz);
    q->x = pr->pos.x + lx * c + lz * s, q->z = pr->pos.z - lx * s + lz * c;
}

// Lo que puede tapar la camara en este cuadro: las yurtas del campamento inicial, las estructuras del inventario
// puestas en el mundo a menos de 25 m del jugador (salvo la que lo tiene adentro: se puede entrar en una yurta, y la
// camara no la puede esquivar; lo bajo, de menos de 1 m, no tapa) y los edificios, las ruinas y las formaciones de
// voxeles dibujados cerca (src/world/voxstruct.h: las ciudades, las aldeas, los campamentos de las tribus).
#define BLOCKERS_MAX 24
typedef struct {
    Vector3 yurt[CAMP_MAX_YURTS];
    const Prop *prop[BLOCKERS_MAX];
    int ny, np;
    Vector3 who;
    bool vox;
} Blockers;

static void blockers_near(Blockers *b, const Camp *camp, const Props *props, Vector3 who) {
    b->ny = b->np = 0;
    b->who = who;
    b->vox = voxs_near_count() > 0;
    for (int i = 0; i < camp->yurt_count; i++)
        if (!in_yurt(camp->yurts[i], who, true)) b->yurt[b->ny++] = camp->yurts[i];
    for (int i = 0; i < props->count && b->np < BLOCKERS_MAX; i++) {
        const Prop *pr = &props->items[i];
        float dx = pr->pos.x - who.x, dz = pr->pos.z - who.z;
        if (pr->flying || pr->item->h < 1.0f || dx * dx + dz * dz > 25.0f * 25.0f || strncmp(pr->item->id, "estructura.", 11) != 0) continue;
        if (!in_prop(pr, who, true)) b->prop[b->np++] = pr;
    }
}

static bool structure_at(const Blockers *b, Vector3 q) {
    for (int i = 0; i < b->ny; i++)
        if (in_yurt(b->yurt[i], q, false)) return true;
    for (int i = 0; i < b->np; i++)
        if (in_prop(b->prop[i], q, false)) return true;
    return b->vox && voxs_solid_at(q, b->who);
}

// Las colisiones del jugador (y su montura), lo mas sencillo posible: lo que esta en el suelo (los troncos, las rocas,
// el decorado: terrain_collide) lo empuja afuera; las obras (los edificios, las ruinas y las formaciones de voxeles
// dibujadas cerca, y las estructuras del campamento) lo frenan a la altura de las rodillas y del pecho, un radio por
// delante: se desliza a lo largo de ellas (el paso, girado) o se queda donde estaba. El campamento inicial (sus pinos,
// sus yurtas, el fogon y sus cosas) lo empuja afuera: a una yurta no se entra desde afuera (v0.15.2).
static bool obra_ahead(const Blockers *b, Vector3 from, Vector3 to, float ux, float uz, float radius) {
    Vector3 q = { to.x + ux * radius, to.y, to.z + uz * radius };
    for (int i = 0; i < b->np; i++)
        if (in_prop(b->prop[i], q, true) && !in_prop(b->prop[i], from, true)) return true;
    for (int k = 0; b->vox && k < 2; k++) {
        float lift = k ? 1.3f : 0.5f;
        if (voxs_solid_at((Vector3){ q.x, q.y + lift, q.z }, (Vector3){ from.x, from.y + lift, from.z })) return true;
    }
    return false;
}

void collide_player(const Terrain *t, const Camp *camp, Vector3 from, Player *p, bool mounted) {
    float radius = mounted ? 0.55f : 0.35f;
    terrain_collide(t, &p->pos.x, &p->pos.z, p->pos.y, radius, p->grounded ? 0.5f : 1.9f); // saltando, se trepa una roca
    // El campamento inicial (v0.15.2): el tronco de sus pinos, sus yurtas (de afuera no se entra), el fogon y sus cosas
    // de 50 cm o mas (cajas, carros, bancos: la caja de sus medidas, con su giro) lo empujan afuera; las hierbas, los
    // pastos y las matas no (v0.15.3).
    for (int i = 0; i < camp->tree_count; i++) push_circle(&p->pos, camp->trees[i].x, camp->trees[i].z, 0.3f + 0.05f * camp->tree_h[i] + radius);
    for (int i = 0; i < camp->yurt_count; i++)
        if (!in_yurt(camp->yurts[i], from, true)) push_circle(&p->pos, camp->yurts[i].x, camp->yurts[i].z, 2.25f + radius);
    push_circle(&p->pos, camp->fire.x, camp->fire.z, 0.5f + radius);
    for (int i = 0; i < g_props.count; i++) {
        const Prop *pr = &g_props.items[i];
        if (!pr->flying && pr->item->h >= 0.5f && strncmp(pr->item->id, "estructura.", 11) != 0 &&
            strncmp(pr->item->id, "mapa.vegetacion.", 16) != 0) // la hierba alta y las matas se atraviesan (v0.15.3)
            push_box(&p->pos, pr, radius);
    }
    float dx = p->pos.x - from.x, dz = p->pos.z - from.z, len = sqrtf(dx * dx + dz * dz);
    if (len > 1e-4f) {
        Blockers b;
        blockers_near(&b, camp, &g_props, from);
        Vector3 to = p->pos;
        if ((b.np || b.vox) && obra_ahead(&b, from, to, dx / len, dz / len, radius)) {
            // Se desliza: el paso, girado a uno y otro lado (cada vez mas) y mas corto, lo que avanzaria a lo largo de
            // la pared; si nada pasa, se queda.
            static const float TURN[] = { 0.5f, -0.5f, 1.0f, -1.0f, 1.4f, -1.4f };
            p->pos.x = from.x, p->pos.z = from.z;
            for (int k = 0; k < 6; k++) {
                float c = cosf(TURN[k]), sn = sinf(TURN[k]), ux = (dx * c - dz * sn) / len, uz = (dx * sn + dz * c) / len, step = len * c;
                Vector3 q = { from.x + ux * step, to.y, from.z + uz * step };
                if (!obra_ahead(&b, from, q, ux, uz, radius)) {
                    p->pos.x = q.x, p->pos.z = q.z;
                    break;
                }
            }
        }
    }
    if (p->grounded) p->pos.y = terrain_ground(t, p->pos.x, p->pos.z, p->pos.y, 0.5f);
}

// ¿El brazo de la camara (del jugador a ella) cruza una obra?
static bool arm_blocked(const Blockers *b, Vector3 target, Vector3 cam) {
    if (!b->ny && !b->np && !b->vox) return false;
    for (int k = 1; k <= 16; k++)
        if (structure_at(b, Vector3Lerp(target, cam, (float)k / 16.0f))) return true;
    return false;
}

static Vector3 camera_at(Vector3 target, float yaw, float pitch, float dist) {
    Vector3 back = { -sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch) };
    return Vector3Add(target, Vector3Scale(back, dist));
}

// La camara no se mete adentro de una obra: del jugador hacia la camara, si el brazo cruza una, la camara queda
// antes (si subir por encima no alcanzo: camera_update).
static void camera_clear_structures(const Blockers *b, Vector3 target, Vector3 *cam) {
    Vector3 from = target, to = *cam;
    for (int k = 1; k <= 24 && (b->ny || b->np || b->vox); k++)
        if (structure_at(b, Vector3Lerp(from, to, (float)k / 24.0f))) {
            *cam = Vector3Lerp(from, to, fmaxf((float)(k - 1) / 24.0f - 0.04f, 0.08f)); // un poco antes de la pared
            return;
        }
}

void camera_update(CameraRig *rig, Camera3D *cam, const Player *p, const Terrain *t, const Camp *camp, float dt) {
    camera_input(rig, dt);
    float k = 1.0f - expf(-8.0f * dt);
    rig->eye += (player_eye_height(p) - rig->eye) * k;
    rig->ride += ((p->draw_lift > 0.0f ? 1.0f : 0.0f) - rig->ride) * k;
    if (p->draw_lift > 0.0f) rig->ride_lift += (p->draw_lift - rig->ride_lift) * k; // en el elefante, mas arriba
    float dist = rig->dist + rig->ride * CAMVIEW_MOUNTED;

    Vector3 target = { p->pos.x, p->pos.y + rig->eye + rig->lift + rig->ride * rig->ride_lift, p->pos.z };
    // Con una obra detras (una yurta, una tienda), la camara sube por encima antes que meterse adentro o pegarse a la
    // nuca: la menor inclinacion de mas que deja libre el brazo; sube rapido y baja suave.
    Blockers blk;
    blockers_near(&blk, camp, &g_props, target);
    float need = 0.0f;
    while (need < 1.2f && arm_blocked(&blk, target, camera_at(target, rig->yaw, rig->pitch + need, dist))) need += 0.15f;
    rig->bump += (need - rig->bump) * (need > rig->bump ? 1.0f - expf(-14.0f * dt) : 1.0f - expf(-3.0f * dt));
    float pitch = fminf(rig->pitch + rig->bump, 1.35f);
    Vector3 back = { -sinf(rig->yaw) * cosf(pitch), sinf(pitch), -cosf(rig->yaw) * cosf(pitch) };
    cam->position = Vector3Add(target, Vector3Scale(back, dist));
    // Nunca bajo el suelo (las laderas, los muros): la camara sube sobre el terreno que tenga
    // detras y en el brazo que la une al jugador.
    float floor_y = -1e9f;
    for (int k = 1; k <= 4; k++) {
        Vector3 q = Vector3Add(target, Vector3Scale(back, dist * k / 4.0f));
        floor_y = fmaxf(floor_y, terrain_height(t, q.x, q.z) + 1.2f * k / 4.0f);
    }
    if (cam->position.y < floor_y) cam->position.y = floor_y;
    wd_camera_clear(t, target, &cam->position); // ni adentro del peñasco de una cueva
    camera_clear_structures(&blk, target, &cam->position); // ni de una yurta
    cam->target = target;
}

// Integrantes de ejemplo para la tropa inicial.
static void seed_troop(Troop *t) {
    int lt = troop_recruit(t, "Subotai", TRAIT_LOYALIST);
    troop_assign_role(t, lt, ROLE_LIEUTENANT);
    troop_assign_role(t, troop_recruit(t, "Borte", TRAIT_MERCIFUL | TRAIT_DEVOUT), ROLE_HEALER);
    troop_assign_role(t, troop_recruit(t, "Jebe", TRAIT_BLOODTHIRSTY), ROLE_HUNTER);
    troop_assign_role(t, troop_recruit(t, "Khasar", TRAIT_AMBITIOUS), ROLE_SCOUT);
    troop_assign_role(t, troop_recruit(t, "Temulun", 0), ROLE_COOK);
    troop_assign_role(t, troop_recruit(t, "Ulagan", TRAIT_DEVOUT), ROLE_DRUID);   // tatua y encanta
    troop_assign_role(t, troop_recruit(t, "Altani", 0), ROLE_GOLDSMITH);          // hace joyas
    troop_take_prisoner(t, T("Explorador enemigo"), 0);
    for (int i = 0; i < t->count; i++) { // cada uno con su mochila; el lugarteniente y el cazador, una mediana
        Member *m = &t->members[i];
        if (m->status != STATUS_ACTIVE) continue;
        m->pack = m->role == ROLE_LIEUTENANT || m->role == ROLE_HUNTER ? PACK_MEDIUM : PACK_SMALL;
        bag_init_pack(&m->bag, (PackSize)m->pack);
    }
}

static int first_with_status(const Troop *t, MemberStatus s, int skip_lieutenant) {
    for (int i = t->count - 1; i >= 0; i--) {
        const Member *m = &t->members[i];
        if (m->status == s && !(skip_lieutenant && m->role == ROLE_LIEUTENANT)) return m->id;
    }
    return -1;
}

// Un encuentro con un gran guerrero: se une a la tropa o llega como prisionero.
static int meet_champion(Troop *t, Rng *rng, MemberStatus status, char *log, size_t log_len) {
    Champion c;
    champion_generate(&c, rng);
    int id = troop_add_champion(t, &c, status);
    if (id >= 0) {
        snprintf(log, log_len, status == STATUS_ACTIVE ? T("Un gran guerrero se une: %s, %s.")
                                                       : T("Capturaste a un gran guerrero: %s, %s."),
                 c.name, T(c.epithet));
    }
    return id;
}

// Teclas de prueba para la politica del campamento (solo Fase 0).
void debug_camp_actions(Troop *t, Rng *rng, float *world_time, int *last_champion, char *log,
                               size_t log_len) {
    static const char *names[] = { "Arslan", "Toregene", "Chilaun", "Mukhali", "Sorghaghtani", "Bo'orchu" };
    int champ = -1;
    if (input_ctrl()) return; // Ctrl+1..3: las habilidades activas
    if (IsKeyPressed(KEY_ONE)) {
        // Por azar, quien se acerca puede ser un gran guerrero.
        if (champion_appears(rng, CHAMPION_DEFAULT_CHANCE)) {
            champ = meet_champion(t, rng, STATUS_ACTIVE, log, log_len);
        } else {
            unsigned traits = 1u << rng_range(rng, 5);
            troop_recruit(t, names[rng_range(rng, 6)], traits);
            snprintf(log, log_len, "%s", T("Reclutaste un nuevo guerrero."));
        }
    } else if (IsKeyPressed(KEY_TWO)) {
        if (champion_appears(rng, CHAMPION_DEFAULT_CHANCE)) {
            champ = meet_champion(t, rng, STATUS_PRISONER, log, log_len);
        } else {
            troop_take_prisoner(t, T("Cautivo"), 0);
            snprintf(log, log_len, "%s", T("Tomaste un prisionero."));
        }
    } else if (IsKeyPressed(KEY_EIGHT)) {
        champ = meet_champion(t, rng, STATUS_ACTIVE, log, log_len); // prueba: fuerza el encuentro
    } else if (IsKeyPressed(KEY_THREE)) {
        int id = first_with_status(t, STATUS_PRISONER, 0);
        if (id >= 0 && troop_execute(t, id)) snprintf(log, log_len, "%s", T("Ejecutaste a un prisionero."));
    } else if (IsKeyPressed(KEY_FOUR)) {
        int id = first_with_status(t, STATUS_ACTIVE, 1);
        if (id >= 0 && troop_execute(t, id)) snprintf(log, log_len, "%s", T("Ejecutaste a uno de los tuyos."));
    } else if (IsKeyPressed(KEY_FIVE)) {
        int id = first_with_status(t, STATUS_ACTIVE, 1);
        if (id >= 0 && troop_banish(t, id)) snprintf(log, log_len, "%s", T("Desterraste a un integrante."));
    } else if (IsKeyPressed(KEY_SIX)) {
        troop_share_loot(t);
        snprintf(log, log_len, "%s", T("Repartiste el botin."));
    } else if (IsKeyPressed(KEY_SEVEN)) {
        int id = first_with_status(t, STATUS_PRISONER, 0);
        if (id >= 0 && troop_release_prisoner(t, id)) snprintf(log, log_len, "%s", T("Liberaste a un prisionero."));
    } else if (IsKeyPressed(KEY_ENTER)) {
        *world_time = (float)clock_day(*world_time) * GAME_SECONDS_PER_DAY; // salta al amanecer siguiente
    } else if (IsKeyPressed(KEY_N) && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))) {
        *world_time += 120.0f; // adelanta dos minutos (para ver el ocaso y la noche)
    }
    if (champ >= 0) *last_champion = champ;
}

// Avanza los dias que correspondan al reloj de juego.
void advance_days(Troop *t, Rng *rng, int *day, float world_time, const Terrain *terrain, char *log,
                         size_t log_len) {
    while (*day < clock_day(world_time)) {
        DayReport r = troop_process_day(t, rng);
        (*day)++;
        // Comida, recoleccion, efectos del campamento y trabajos de los NPCs.
        ga_new_day(&g_actions, &g_props, terrain, t, &g_memory, world_time, *day, climate_at(world_time, terrain->seed).temp_mean, log, log_len);
        hz_new_day(&g_hazards, &g_climate, &g_actions, &g_props, t, log, log_len); // las noches heladas gastan lena
        cb_new_day(&g_combat, t); // el jugador tambien descansa y sana
        fg_new_day(&g_actions, log, log_len); // el ganado se vuelve a ordeñar y se cria
        ct_new_day(&g_actions, terrain, t, *day, log, log_len); // la economia de las ciudades y el tributo
        dz_new_day(&g_dz, &g_props, &g_actions, t, g_climate.wetness > 0.4f, log, log_len); // desgaste y reparaciones
        if (r.rebellion) {
            const Member *m = troop_find(t, r.rebellion_leader);
            snprintf(log, log_len, T("Dia %d: REBELION encabezada por %s!"), *day, m ? m->name : "?");
        } else if (r.champions_deserted) {
            snprintf(log, log_len, T("Dia %d: %d desertores, %d grandes guerreros."), *day, r.deserted,
                     r.champions_deserted);
        } else if (r.deserted) {
            snprintf(log, log_len, T("Dia %d: %d desertores."), *day, r.deserted);
        }
    }
}

// El aspecto del suelo, el agua y los glaciares sigue al clima.
void apply_climate_look(Terrain *terrain, const Climate *c) {
    TerrainLook look = {
        .greenness = c->greenness, .autumn = c->autumn, .snow_cover = c->snow_cover, .wetness = c->wetness,
        .snowline = terrain->plain + c->snowline, .glacier = c->glacier, .flood = c->water_level, .temp = c->temp_mean,
        .temp_late = c->temp_late, .melt = c->melt, .sea_ice = c->sea_ice, .floes = c->floes,
    };
    terrain_set_look(terrain, &look);
}

// Cambia de mundo (otra semilla): el terreno y el campamento se rehacen.
void world_reset(Terrain *terrain, Camp *camp, unsigned seed) {
    if (terrain->seed == seed) return;
    terrain_unload(terrain);
    TerrainLook look = terrain->look;
    terrain_init(terrain, seed);
    terrain_set_look(terrain, &look);
    camp_unload(camp);
    camp_init(camp, terrain, platform_asset_path("assets/models/estructura/vivienda/yurta_comun.glb"));
}

// Una partida de antes de la v0.11.0 (el agua cambio de lugar: docs/AGUA.md) puede dejar al jugador adentro de
// un lago o de un rio hondo: aparece en la orilla mas cercana. true si lo movio.
bool ashore(const Terrain *t, Player *p) {
    if (!terrain_deep_water(t, p->pos.x, p->pos.z, 1.0f)) return false;
    for (float r = 4.0f; r <= 300.0f; r += 4.0f)
        for (int k = 0; k < 24; k++) {
            float a = (float)k / 24.0f * 2.0f * PI, x = p->pos.x + cosf(a) * r, z = p->pos.z + sinf(a) * r;
            if (terrain_deep_water(t, x, z, 0.2f)) continue;
            p->pos.x = x, p->pos.z = z, p->pos.y = terrain_height(t, x, z);
            return true;
        }
    return false;
}

// Una semilla nueva para cada partida: el mismo mapa de regiones, otros rios, lagos y montañas.
unsigned fresh_seed(void) {
    unsigned s = (unsigned)time(NULL) * 2654435761u ^ (unsigned)(GetTime() * 1000003.0);
    return s ? s : WORLD_SEED;
}

// Una partida nueva: la tribu inicial en el campamento, a media mañana del dia pedido.
void game_new(GameState *g, Terrain *terrain, Camp *camp, unsigned seed, int start_day, float start_minute, char *log, size_t len) {
    world_reset(terrain, camp, seed);
    dg_reset(); // sin restos y con el campamento como lugar de descanso
    hud_reset(); // la barra rapida de serie
    player_init(g->player, terrain);
    kingdom_init_iron_khanate(g->overlord);
    troop_init(g->troop, g->overlord);
    seed_troop(g->troop);
    rng_seed(g->rng, seed);
    *g->world_time = (float)(start_day > 1 ? start_day - 1 : 0) * GAME_SECONDS_PER_DAY +
                     fmaxf(0.0f, fminf(start_minute * 60.0f, GAME_SECONDS_PER_DAY - 1.0f));
    *g->day = clock_day(*g->world_time);
    *g->last_champion = -1;
    *g->cam_yaw = PI;
    memmap_free(g->mem);
    memmap_init(g->mem);
    g->props->count = 0; // los modelos cargados se conservan
    // El clima primero: los animales iniciales miran donde hay agua.
    g_climate = climate_at(*g->world_time, seed);
    apply_climate_look(terrain, &g_climate);
    ga_init(g->ga, g->inv, g->props, terrain, seed);
    hz_init(g->hz, seed); // la semilla del mundo viaja en la partida guardada (Hazards.seed)
    cb_init(g->cb, seed);
    dz_init(g->dz, seed);
    g->hz->body = &g->cb->player; // caidas y congelacion hieren
    snprintf(log, len, T("Tu tropa acampa en la estepa (mundo %u)."), seed);
}

// Prueba: lleva al jugador a un sitio del mundo, mirando hacia lo que interesa. Lugares:
// estepa, bosque, altiplano, fiordos, desierto (en su region); canal, muro, mar, hielo (el
// borde); muro-canal (en la orilla del canal, mirando el muro de roca de enfrente); lengua (el pie del glaciar, donde avanza y retrocede); meandro, trenzado, arroyo, rapidos (los rios);
// cascada (la mas alta), cascada-helada (la de un rio que en invierno se hiela), cascada-pie (la mas alta, de
// cerca: la cortina, la espuma y la bruma); lago, desborde (el lago mas
// grande y su punto de desborde); capital, aldea, guarida. De la v0.17.0: arrecife (en la playa, mirando el arrecife y el
// mar hondo), linde-bosque y linde-desierto (la mitad de la transicion de la estepa, mirando afuera) y bosque-seco (adentro
// de lo seco de la frontera del bosque con el desierto, mirando a lo largo).
void go_to(const Terrain *t, Player *p, const char *what) {
    const World *w = t->world;
    static const char *REG[REGION_COUNT] = { "estepa", "bosque", "altiplano", "fiordos", "desierto" };
    float x = 0, z = 0, lx = 0, lz = 0; // donde y hacia donde mira
    bool ok = false;
    for (int r = 1; r < REGION_COUNT; r++)
        if (!strcmp(what, REG[r])) world_region_point(w, (Region)r, 0.62f * WORLD_RADIUS, &x, &z), lx = x * 1.1f, lz = z * 1.1f, ok = true;
    if (!strcmp(what, "estepa")) x = 260.0f, z = -180.0f, lx = 600.0f, lz = -400.0f, ok = true;
    if (!strcmp(what, "puente") || !strcmp(what, "muelle")) { // el decorado del agua cerca de un pueblo (src/world/terrain.c)
        float bx, bz, ux, uz;
        if (terrain_find_water_decor(t, !strcmp(what, "muelle"), &bx, &bz, &ux, &uz)) {
            bool pier = !strcmp(what, "muelle");
            x = bx + (pier ? -ux * 9.0f : 0.0f) - uz * 11.0f, z = bz + (pier ? -uz * 9.0f : 0.0f) + ux * 11.0f; // de costado
            lx = bx + (pier ? ux * 4.0f : 0.0f), lz = bz + (pier ? uz * 4.0f : 0.0f), ok = true;
        }
    }
    if (!strcmp(what, "canal") || !strcmp(what, "muro-canal")) { // muro-canal: en la orilla, mirando el muro de enfrente
        float x0, z0;
        world_edge_point(w, REGION_FOREST, 0.0f, &x0, &z0);
        float a = atan2f(z0, x0), r = world_edge_radius(w, a) - world_canal_offset(w, a) - (!strcmp(what, "canal") ? 62.0f : 40.0f);
        x = cosf(a) * r, z = sinf(a) * r, lx = x * 1.2f, lz = z * 1.2f, ok = true;
    }
    if (!strcmp(what, "muro")) world_edge_point(w, REGION_DESERT, 210.0f, &x, &z), lx = x * 1.2f, lz = z * 1.2f, ok = true;
    if (!strcmp(what, "mar")) { // en la orilla, mirando al mar abierto
        for (float in = 200.0f; in < 1200.0f; in += 20.0f) {
            world_edge_point(w, REGION_FJORD, in, &x, &z);
            if (world_height(w, x, z) > SEA_LEVEL + 1.5f && world_water(w, x, z, 0.0f, NULL) < -1e8f) break;
        }
        lx = x * 1.2f, lz = z * 1.2f, ok = true;
    }
    if (!strcmp(what, "arrecife")) { // en el agua, sobre la pradera de pasto marino mas tupida frente a la playa
        float x0, z0, best = 0.0f;
        world_edge_point(w, REGION_FJORD, 0.0f, &x0, &z0);
        for (float da = -0.4f; da <= 0.4f; da += 0.02f) {
            float a = atan2f(z0, x0) + da, r0 = world_edge_radius(w, a), beach = -1.0f;
            for (float in = 120.0f; in < 600.0f && beach < 0.0f; in += 2.0f) // la playa: lo primero seco desde el mar
                if (world_height(w, cosf(a) * (r0 - in), sinf(a) * (r0 - in)) > SEA_LEVEL + 1.0f) beach = in;
            for (float in = beach - 40.0f; beach > 0.0f && in < beach; in += 4.0f) {
                float px = cosf(a) * (r0 - in), pz = sinf(a) * (r0 - in), d = SEA_LEVEL - world_height(w, px, pz), reef = 0.0f;
                if (d < 0.8f || d > 1.5f) continue;
                for (int j = -2; j <= 2; j++) // lo que crece alrededor (10 x 10 m)
                    for (int i = -2; i <= 2; i++) {
                        FloraTuft tf[FLORA_PER_CELL];
                        reef += (float)flora_cell(w, w->seed, (int)floorf(px / FLORA_CELL) + i, (int)floorf(pz / FLORA_CELL) + j, tf);
                    }
                bool shoal = true; // alrededor (12 m), sin hondo de mas de 1,5 m: ahi no salen farallones que tapen
                for (float oz = -12.0f; oz <= 12.0f && shoal; oz += 3.0f)
                    for (float ox = -12.0f; ox <= 12.0f && shoal; ox += 3.0f)
                        shoal = world_height(w, px + ox, pz + oz) > SEA_LEVEL - 1.5f;
                if (shoal) reef *= 4.0f; // si no hay ninguno asi, el de mas pasto igual
                if (reef > best) best = reef, x = px, z = pz, lx = cosf(a) * r0, lz = sinf(a) * r0, ok = true;
            }
        }
    }
    if (!strcmp(what, "linde-bosque") || !strcmp(what, "linde-desierto")) {
        float x0, z0;
        world_edge_point(w, what[6] == 'b' ? REGION_FOREST : REGION_DESERT, 0.0f, &x0, &z0);
        float a = atan2f(z0, x0);
        for (float r = 600.0f; r < WORLD_RADIUS && !ok; r += 10.0f) {
            float k[REGION_COUNT];
            world_region_weights_soft(w, cosf(a) * r, sinf(a) * r, k);
            if (k[REGION_STEPPE] < 0.5f) x = cosf(a) * (r - 60.0f), z = sinf(a) * (r - 60.0f), lx = cosf(a) * (r + 200.0f), lz = sinf(a) * (r + 200.0f), ok = true;
        }
    }
    if (!strcmp(what, "bosque-seco")) { // del bosque hacia el desierto, a 0,58 radios: donde ya nada es fresco
        float fx, fz, dx, dz;
        world_edge_point(w, REGION_FOREST, 0.0f, &fx, &fz);
        world_edge_point(w, REGION_DESERT, 0.0f, &dx, &dz);
        float a0 = atan2f(fz, fx), a1 = atan2f(dz, dx), r = 0.58f * WORLD_RADIUS;
        if (a1 - a0 > PI) a1 -= 2.0f * PI;
        if (a0 - a1 > PI) a1 += 2.0f * PI;
        float s = a1 > a0 ? 1.0f : -1.0f;
        for (int i = 0; i <= 400 && !ok; i++) {
            float a = a0 + (a1 - a0) * (float)i / 400.0f, k[REGION_COUNT];
            world_region_weights_soft(w, cosf(a) * r, sinf(a) * r, k);
            if (flora_arid(k, 0.0f) > 0.99f) // adentro de lo seco, mirando a lo largo de la frontera
                x = cosf(a + s * 0.015f) * r, z = sinf(a + s * 0.015f) * r, lx = cosf(a + s * 0.08f) * r, lz = sinf(a + s * 0.08f) * r, ok = true;
        }
    }
    if (!strcmp(what, "fogata")) x = 1.8f, z = 0.0f, lx = 1.8f, lz = 10.0f, ok = true; // la del campamento, de cerca
    if (!strcmp(what, "hoguera")) x = 6.5f, z = -2.0f, lx = 6.5f, lz = 10.0f, ok = true; // una hoguera junto a la fogata
    if (!strcmp(what, "hielo")) world_edge_point(w, REGION_HIGHLAND, 230.0f, &x, &z), lx = x * 1.2f, lz = z * 1.2f, ok = true;
    // Los muros enteros, de lejos (la silueta: macizos, cumbres, agujas y carcavas; src/sim/world.c): a 520 m del borde,
    // donde lo que hay hasta el pie del muro tapa menos (en el altiplano, las crestas tapan casi todo).
    if (!strcmp(what, "panorama-hielo") || !strcmp(what, "panorama-muro")) {
        Region rg = what[9] == 'h' ? REGION_HIGHLAND : REGION_DESERT;
        float x0, z0, best = 1e9f;
        world_edge_point(w, rg, 0.0f, &x0, &z0);
        for (float da = -0.3f; da <= 0.3f; da += 0.01f) {
            float a = atan2f(z0, x0) + da, r = world_edge_radius(w, a), px = cosf(a) * (r - 520.0f), pz = sinf(a) * (r - 520.0f);
            if (world_region(w, px, pz) != rg) continue;
            float eye = world_height(w, px, pz) + 6.0f, block = -1e9f; // lo que sobresale de la linea hasta el pie del muro
            for (float in = 500.0f; in > 150.0f; in -= 10.0f) {
                float k = (520.0f - in) / 370.0f;
                block = fmaxf(block, world_height(w, cosf(a) * (r - in), sinf(a) * (r - in)) - eye - k * 20.0f);
            }
            if (block < best) best = block, x = px, z = pz, lx = px * 1.2f, lz = pz * 1.2f, ok = true;
        }
    }
    if (!strcmp(what, "lengua")) { // lo mas bajo junto al muro de hielo, mirandolo: ahi se ve avanzar y retroceder el glaciar
        float best = 1e9f, x0, z0;
        world_edge_point(w, REGION_HIGHLAND, 0.0f, &x0, &z0);
        for (float da = -0.5f; da <= 0.5f; da += 0.01f) {
            float a = atan2f(z0, x0) + da, r = world_edge_radius(w, a) - 330.0f, px = cosf(a) * r, pz = sinf(a) * r;
            float h = world_height(w, px, pz);
            if (world_region(w, px, pz) == REGION_HIGHLAND && world_glacier_reach(w, px, pz) < 0.8f && h < best)
                best = h, x = px, z = pz, lx = px * 1.2f, lz = pz * 1.2f, ok = true;
        }
    }
    if (!strcmp(what, "veta") || !strcmp(what, "pantano")) { // el hierro (src/sim/forge.h): la mas cercana de esa clase, a dos pasos
        int n;
        const IronSite *s = forge_sites(t, &n);
        float best = 1e30f;
        for (int i = 0; i < n; i++) {
            float d = s[i].x * s[i].x + s[i].z * s[i].z;
            if ((s[i].kind == IRON_VEIN) == !strcmp(what, "veta") && d < best)
                best = d, x = s[i].x - 4.0f, z = s[i].z - 2.0f, lx = s[i].x, lz = s[i].z, ok = true;
        }
    }
    static const struct { const char *name; SiteKind kind; } SITE_PLACES[] = {
        { "kurgan", SITE_KURGAN },       { "balbales", SITE_BALBALS },        { "piedra", SITE_DEER_STONE }, { "fortaleza", SITE_RUINED_FORT },
        { "ciudad", SITE_BURIED_CITY },  { "petroglifos", SITE_PETROGLYPHS }, { "caravasar", SITE_CARAVANSERAI },
        { "torre", SITE_WATCHTOWER },    { "ovoo", SITE_OVOO },               { "pozo", SITE_WELL },         { "embarcadero", SITE_HARBOR },
        { "asentamiento", SITE_ANCIENT_TOWN },
    };
    for (size_t k = 0; k < sizeof(SITE_PLACES) / sizeof(SITE_PLACES[0]) && !ok; k++) // una estructura: a unos pasos, mirandola
        for (int i = 0; i < w->site_count && !ok; i++)
            if (!strcmp(what, SITE_PLACES[k].name) && w->sites[i].kind == SITE_PLACES[k].kind)
                x = w->sites[i].x + 30.0f, z = w->sites[i].z + 12.0f, lx = w->sites[i].x, lz = w->sites[i].z, ok = true;
    for (int i = 0; i < w->tribe_count && !ok; i++) { // una tribu (tribu: amiga; rival; neutral), desde fuera de su alcance
        TribeAttitude want = !strcmp(what, "rival") ? TRIBE_RIVAL : !strcmp(what, "neutral") ? TRIBE_NEUTRAL : TRIBE_FRIENDLY;
        if ((!strcmp(what, "tribu") || !strcmp(what, "rival") || !strcmp(what, "neutral")) && w->tribes[i].attitude == want)
            x = w->tribes[i].x + 30.0f, z = w->tribes[i].z + 12.0f, lx = w->tribes[i].x, lz = w->tribes[i].z, ok = true;
    }
    if (!strcmp(what, "cumbre")) { // la cumbre mas alta (suele tocar las nubes)
        float best = -1e9f;
        for (int i = 0; i < w->peak_count; i++) {
            float h = world_height(w, w->peaks[i].x, w->peaks[i].z);
            if (h > best) best = h, x = w->peaks[i].x + 6.0f, z = w->peaks[i].z, lx = 0.0f, lz = 0.0f, ok = true;
        }
    }
    if (!strcmp(what, "cascada") || !strcmp(what, "cascada-helada") || !strcmp(what, "cascada-pie")) { // la cascada mas grande tierra
        // adentro (de alto por ancho): abajo, mirandola caer; cascada-helada: la mas grande de un rio que en invierno no se
        // seca (se hiela); cascada-pie: la misma que cascada, de cerca (la cortina, la espuma y la bruma)
        int best = -1;
        bool frozen = !strcmp(what, "cascada-helada");
        for (int i = 0; i < w->fall_count; i++) {
            const Waterfall *a = &w->falls[i], *b = best >= 0 ? &w->falls[best] : NULL;
            if (a->bottom < SEA_LEVEL + 1.0f || world_region(w, a->bx, a->bz) == REGION_DESERT) continue; // ni al mar ni al cañon
            if (frozen && (a->river < 0 || w->rivers[a->river].melt > 1.0f - WORLD_DRY_SHARE - 0.02f)) continue;
            if (!b || (a->top - a->bottom) * fminf(a->width, 12.0f) > (b->top - b->bottom) * fminf(b->width, 12.0f)) best = i;
        }
        if (best >= 0) {
            const Waterfall *f = &w->falls[best];
            bool close = !strcmp(what, "cascada-pie");
            float dx = sinf(f->yaw), dz = cosf(f->yaw), side = 0.5f * f->width + (close ? 6.0f : 12.0f), back = close ? 15.0f : 35.0f;
            x = f->bx + dx * back - dz * side, z = f->bz + dz * back + dx * side;
            lx = 0.5f * (f->x + f->bx), lz = 0.5f * (f->z + f->bz), ok = true;
        }
    }
    if (!strcmp(what, "lago") || !strcmp(what, "desborde")) { // el lago mas grande (no el del campamento): en su orilla o en su desborde
        int best = -1;
        for (int i = 1; i < w->lake_count; i++) // sin el bosque delante
            if (!w->lakes[i].oasis && world_region(w, w->lakes[i].x, w->lakes[i].z) != REGION_FOREST && (best < 0 || w->lakes[i].r > w->lakes[best].r))
                best = i;
        if (best >= 0) {
            const Lake *l = &w->lakes[best];
            float dx = l->spill_x - l->x, dz = l->spill_z - l->z, d = sqrtf(dx * dx + dz * dz) + 1e-3f;
            if (!strcmp(what, "lago")) x = l->x - dx / d * l->r * 1.3f, z = l->z - dz / d * l->r * 1.3f; // del otro lado del desborde
            else x = l->spill_x + dx / d * 25.0f, z = l->spill_z + dz / d * 25.0f;                    // pasando el desborde, mirando el lago
            lx = l->x, lz = l->z, ok = true;
        }
    }
    for (int i = 0; i < w->river_count && !ok; i++) { // rapidos: en la orilla de un arroyo, mirando aguas abajo
        const River *rv = &w->rivers[i];
        if (strcmp(what, "rapidos") || rv->kind != RIVER_CREEK || rv->n < 12) continue;
        int k = rv->n / 3;
        float dx = rv->x[k + 4] - rv->x[k], dz = rv->z[k + 4] - rv->z[k], l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        x = rv->x[k] - dz / l * (rv->width + 5.0f), z = rv->z[k] + dx / l * (rv->width + 5.0f);
        lx = rv->x[k + 6], lz = rv->z[k + 6], ok = true;
    }
    for (int i = 0; i < w->river_count && !ok; i++) { // un rio: a su orilla, mirandolo
        const River *rv = &w->rivers[i];
        bool want = (!strcmp(what, "meandro") && rv->kind == RIVER_MEANDER) || (!strcmp(what, "trenzado") && rv->kind == RIVER_BRAIDED) ||
                    (!strcmp(what, "arroyo") && rv->kind == RIVER_CREEK);
        if (!want || rv->n < 8) continue; // un tramo largo
        if (rv->kind == RIVER_MEANDER && world_region(w, rv->x[rv->n / 2], rv->z[rv->n / 2]) != REGION_STEPPE) continue; // el de la estepa
        int k = rv->n / 2;
        float dx = rv->x[k + 1] - rv->x[k], dz = rv->z[k + 1] - rv->z[k], l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        float off = rv->width + 25.0f;
        x = rv->x[k] - dz / l * off, z = rv->z[k] + dx / l * off, lx = rv->x[k], lz = rv->z[k], ok = true;
    }
    for (int i = 0; i < w->settlement_count && !ok; i++) { // el kanato (la capital de la estepa) y sus campos (src/sim/city.h)
        const Settlement *s = &w->settlements[i];
        bool plaza = !strncmp(what, "plaza-", 6) && (unsigned)s->region < REGION_COUNT && !strcmp(what + 6, REG[s->region]); // plaza-region
        if (s->kind != SETTLE_CAPITAL || (s->region != REGION_STEPPE && !plaza)) continue;
        CityLot lots[CITY_LOTS_MAX];
        int n = city_layout(w, i, NULL, lots, CITY_LOTS_MAX), f = 0;
        if ((!strcmp(what, "kanato") || plaza) && n > 0) { // en la plaza, mirando al palacio (lots[0]: su puerta mira a la puerta principal)
            x = s->x + cosf(lots[0].yaw) * 24.0f, z = s->z + sinf(lots[0].yaw) * 24.0f, lx = s->x, lz = s->z, ok = true;
        }
        if (!strcmp(what, "campos")) { // en el primer campo, mirando a la ciudad
            while (f < n && lots[f].kind != LOT_FIELD) f++;
            if (f < n) x = lots[f].x + cosf(lots[f].yaw) * 3.0f, z = lots[f].z + sinf(lots[f].yaw) * 3.0f, lx = s->x, lz = s->z, ok = true;
        }
    }
    for (int i = 0; i < w->settlement_count && !ok; i++) { // capital y aldea; capital-region y aldea-region (p. ej. aldea-fiordos)
        const Settlement *s = &w->settlements[i];
        bool want = (!strcmp(what, "capital") && s->kind == SETTLE_CAPITAL && s->region == REGION_FOREST) ||
                    (!strcmp(what, "aldea") && s->kind == SETTLE_VILLAGE && s->region == REGION_DESERT);
        const char *dash = strchr(what, '-');
        if (dash && !strncmp(what, s->kind == SETTLE_CAPITAL ? "capital" : "aldea", (size_t)(dash - what)) &&
            strlen(s->kind == SETTLE_CAPITAL ? "capital" : "aldea") == (size_t)(dash - what) && (unsigned)s->region < REGION_COUNT)
            want = !strcmp(dash + 1, REG[s->region]);
        if (want) x = s->x + 58.0f, z = s->z + 20.0f, lx = s->x, lz = s->z, ok = true;
    }
    if (!strncmp(what, "boca-", 5)) { // la boca de la cueva de ese tipo mas cercana al campamento, de frente, a 6 m
        static const char *KINDS[CAVE_KINDS] = { "animal", "abandonada", "forajidos", "tribu", "imperio" };
        char kind[24];
        snprintf(kind, sizeof(kind), "%s", what + 5);
        char *side = strstr(kind, "-lado"); // boca-<tipo>-lado: a un costado del peñasco, mirandolo
        if (side) *side = '\0';
        char *slope = strstr(kind, "-ladera"); // boca-<tipo>-ladera: la de ese tipo con mas desnivel en la boca
        if (slope) *slope = '\0';
        float best = 1e30f;
        for (int i = 0; i < w->cave_count; i++) {
            const Cave *c = &w->caves[i];
            float d = slope ? -wd_cave_drop(t, c) : c->x * c->x + c->z * c->z;
            if (strcmp(kind, KINDS[c->kind]) != 0 || d > best) continue;
            best = d, ok = true;
            cave_to_world(c, side ? 8.0f : 0.0f, side ? 3.0f : -6.0f, &x, &z);
            if (side) cave_to_world(c, 0.0f, 3.0f, &lx, &lz);
            else lx = c->x, lz = c->z;
        }
    }
    for (int i = 0; i < w->den_count && !ok; i++)
        if (!strcmp(what, "guarida") && w->dens[i].region == REGION_FOREST)
            x = w->dens[i].x + 16.0f, z = w->dens[i].z + 6.0f, lx = w->dens[i].x, lz = w->dens[i].z, ok = true;
    if (!ok) return;
    // En seco: si cayo en el agua, el punto seco mas cercano (en espiral). Sobre el arrecife, no: ahi se nada.
    bool swim = !strcmp(what, "arrecife");
    for (float r = 0.0f; !swim && r < 400.0f && terrain_water(t, x, z) > terrain_height(t, x, z) - 0.2f; r += 6.0f) {
        bool found = false;
        for (int k = 0; k < 12 && !found; k++) {
            float a = (float)k / 12.0f * 2.0f * PI, nx = x + cosf(a) * r, nz = z + sinf(a) * r;
            if (terrain_water(t, nx, nz) <= terrain_height(t, nx, nz) - 0.2f) lx += nx - x, lz += nz - z, x = nx, z = nz, found = true;
        }
    }
    p->pos = (Vector3){ x, terrain_height(t, x, z), z };
    float water = terrain_water(t, x, z);
    if (water > p->pos.y) p->pos.y = water;
    p->yaw = atan2f(lx - x, lz - z);
}

