// El HUD: el reloj, el clima, el registro, la ficha del gran guerrero, el aviso de teclado, los botones tactiles y
// el diagnostico. Antes eran static de src/main.c.
#include <math.h>
#include <stdio.h>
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
#include "game/render_hud.h"
#include "ui/theme.h"

bool g_force_touch; // --tactil: los botones de Android tambien en escritorio (pruebas)

void draw_champion_card(const Troop *t, int id) {
    const Champion *c = troop_champion(t, id);
    const Member *m = troop_find((Troop *)t, id);
    if (!c || !m) return;
    const int w = 380, pad = UI_PANEL_INSET + 4, x0 = (VIRTUAL_W - w) / 2, y0 = 92;
    const int x = x0 + pad, iw = w - 2 * pad;
    char story[256];
    champion_story(c, story, sizeof(story));
    // Alto segun el contenido: titulo, historia, dones, arma (si hay) y dos lineas de atributos.
    int h = 2 * pad + 30 + ui_text_wrapped_height(story, iw, 10) + 10 + 12 * (c->weapon >= 0 ? 4 : 3);
    ui_panel((Rectangle){ x0, y0, w, h }, UI_METAL_GOLD);
    int y = y0 + pad;
    ui_text(TextFormat("%s, %s", c->name, T(c->epithet)), x, y, 20, UI_GOLD_LIGHT);
    const char *st = T(status_name(m->status));
    ui_text(st, x + iw - MeasureText(st, 10), y + 6, 10, UI_BONE_DIM);
    y += 24;
    ui_divider(x, y, iw, UI_METAL_GOLD);
    y += 6;
    y += ui_text_wrapped(story, x, y, iw, 10, UI_BONE) + 4;
    ui_divider(x, y, iw, UI_METAL_GOLD);
    y += 6;
    char gifts[160] = "";
    for (int g = 0; g < GIFT_COUNT; g++) {
        if (!(c->gifts & (1u << g))) continue;
        size_t n = strlen(gifts);
        snprintf(gifts + n, sizeof(gifts) - n, "%s%s", n ? ", " : T("Dones: "), gift_name((ChampionGift)(1u << g)));
    }
    ui_text(gifts, x, y, 10, UI_TURQUOISE);
    y += 12;
    if (c->weapon >= 0) {
        ui_text(TextFormat(T("Arma: %s"), champion_weapon_name(c->weapon)), x, y, 10, UI_GOLD);
        y += 12;
    }
    const CombatStats *s = &c->stats;
    ui_text(TextFormat(T("Talla x%.2f  Rapidez x%.2f  Fuerza x%.2f  Aguante x%.2f"), s->size, s->speed, s->strength,
                       s->endurance), x, y, 10, UI_BONE_DIM);
    y += 12;
    ui_text(s->healing > 0.0f ? TextFormat(T("Puntería x%.2f  Monta x%.2f  Sanación %.0f%%"), s->aim, s->riding,
                                           s->healing * 100.0f)
                              : TextFormat(T("Puntería x%.2f  Monta x%.2f"), s->aim, s->riding),
            x, y, 10, UI_BONE_DIM);
}

// "Dia 3 · primavera · noche (8 min)": los minutos que faltan para el cambio de luz.
static const char *clock_text(float world_time) {
    int day = clock_day(world_time);
    float x = clock_seconds_into_day(world_time), light = clock_daylight_seconds(day);
    float left = x < light ? light - x : GAME_SECONDS_PER_DAY - x;
    return TextFormat(T("Día %d · %s · %s (%d min)"), day, season_name(clock_season(day)),
                      phase_name(clock_phase(world_time)), (int)ceilf(left / 60.0f));
}

// Barra del ciclo bajo el minimapa: oro la luz, lapislazuli la noche; la marca es la hora.
void draw_clock_bar(int cx, int y, int w, float world_time) {
    int day = clock_day(world_time), x0 = cx - w / 2;
    int lw = (int)(w * clock_daylight_fraction(day) + 0.5f);
    DrawRectangle(x0 - 1, y - 1, w + 2, 6, UI_LEATHER_CRACK);
    DrawRectangle(x0, y, lw, 4, UI_GOLD);
    DrawRectangle(x0 + lw, y, w - lw, 4, UI_LAPIS);
    int mx = x0 + (int)(w * clock_seconds_into_day(world_time) / GAME_SECONDS_PER_DAY);
    DrawRectangle(mx - 1, y - 2, 3, 8, clock_is_night(world_time) ? UI_BONE : UI_CARNELIAN);
}

// Tiempo y temperatura bajo el minimapa, alineados a la derecha.
void draw_weather_text(int right, int y, const Climate *c, Region rg) {
    const char *txt = TextFormat("%s · %s · %d °C", region_name(rg), weather_name(c->weather), (int)lroundf(c->temperature));
    Color col = c->snow > 0.3f || c->rain > 0.3f ? UI_TURQUOISE : UI_BONE;
    ui_text(txt, right - MeasureText(txt, 10), y, 10, col);
}

// HUD limpio: arriba a la izquierda, lo esencial (hora, tribu, animo, manos); el registro
// abajo, solo mientras es reciente; los controles, con F1.
void draw_hud(const Troop *t, float world_time, const char *hands, const char *log, float log_age, bool menu, Rectangle dialog) {
    const int x = 4 + 8, w = 236;
    DrawRectangle(4, 4, w, 46, (Color){ 20, 14, 10, 170 });
    DrawRectangleLines(4, 4, w, 46, Fade(UI_GOLD_DARK, 0.9f));
    ui_text(clock_text(world_time), x, 8, 10, clock_is_night(world_time) ? UI_BONE_DIM : UI_GOLD_LIGHT);
    ui_text(TextFormat(T("Tropa %d"), troop_count_with_status(t, STATUS_ACTIVE)), x, 22, 10, UI_BONE);
    int prisoners = troop_count_with_status(t, STATUS_PRISONER);
    if (prisoners) ui_text(TextFormat(T("· %d cautivo%s"), prisoners, prisoners == 1 ? "" : "s"), x + 46, 22, 10, UI_BONE_DIM);
    // Animo (turquesa) y lealtad (lapislazuli), dos barras cortas.
    ui_bar(x + 128, 23, 46, troop_avg_morale(t) / 100.0f, UI_TURQUOISE, UI_METAL_GOLD);
    ui_bar(x + 178, 23, 46, troop_avg_loyalty(t) / 100.0f, UI_LAPIS, UI_METAL_GOLD);
    ui_text(hands, x, 36, 10, UI_TURQUOISE);
    float rebellion = troop_rebellion_chance(t);
    if (rebellion > 0.0f) ui_text(TextFormat(T("Riesgo de rebelión %d%%"), (int)(rebellion * 100)), x, 54, 10, UI_CARNELIAN);
    // Registro: abajo a la izquierda, se desvanece a los 8 s.
    const char *hint = T("F1 o Ctrl+H: controles · Esc o Ctrl+P: menú");
    int hx = VIRTUAL_W - 8 - MeasureText(hint, 10);
    bool hint_free = true;
    if (log[0] && log_age < 8.0f) {
        float a = log_age < 6.0f ? 1.0f : (8.0f - log_age) / 2.0f;
        int lw = MeasureText(log, 10);
        if (lw > VIRTUAL_W - 180) lw = VIRTUAL_W - 180;
        // Con un menu abierto, la leyenda ocupa la base: el registro sube encima de ella. Con un dialogo,
        // encima de su panel (lo que se compra o se vende se sigue leyendo), desde su borde y sin llegar
        // a la placa de las constantes, que empieza 126 px antes del borde derecho.
        if (dialog.height > 0 && lw > VIRTUAL_W - 136 - (int)dialog.x - 14) lw = VIRTUAL_W - 136 - (int)dialog.x - 14;
        int ly = menu ? VIRTUAL_H - 40 : VIRTUAL_H - 22, lx = menu ? (VIRTUAL_W - lw - 14) / 2 : 4;
        if (dialog.height > 0) ly = (int)dialog.y - 20, lx = (int)dialog.x;
        DrawRectangle(lx, ly, lw + 14, 18, Fade((Color){ 20, 14, 10, 255 }, 0.7f * a));
        DrawRectangle(lx, ly, 2, 18, Fade(UI_GOLD, a));
        BeginScissorMode(lx, ly, lw + 14, 18);
        ui_text(log, lx + 7, ly + 4, 10, Fade(UI_BONE, a));
        EndScissorMode();
        hint_free = lx + lw + 14 + 6 <= hx; // un registro largo tapa la leyenda mientras dura
    }
    if (menu || dialog.height > 0 || !hint_free) return;
    ui_text(hint, hx, VIRTUAL_H - 16, 10, Fade(UI_BONE_DIM, 0.8f));
}

void draw_keyboard_notice(void) {
    DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){ 8, 6, 5, 200 });
    const int w = 480, h = 84;
    ui_panel((Rectangle){ (VIRTUAL_W - w) / 2, (VIRTUAL_H - h) / 2, w, h }, UI_METAL_GOLD);
    ui_text_centered(T("Conecta un teclado para jugar"), VIRTUAL_W / 2, VIRTUAL_H / 2 - 18, 20, UI_GOLD_LIGHT);
    ui_text_centered(T("Scavengers Thrive se juega con teclado físico (ratón o mando opcionales)."), VIRTUAL_W / 2,
                     VIRTUAL_H / 2 + 8, 10, UI_BONE);
    ui_text_centered(T("Si ya tienes uno, pulsa una tecla o toca la pantalla para jugar igual."), VIRTUAL_W / 2,
                     VIRTUAL_H / 2 + 22, 10, UI_BONE_DIM);
}

// El puntero en la pantalla virtual (raton o dedo).
static Vector2 virtual_pointer(void) {
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    float k = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
    Vector2 m = GetMousePosition();
    return (Vector2){ (m.x - (sw - VIRTUAL_W * k) * 0.5f) / k, (m.y - (sh - VIRTUAL_H * k) * 0.5f) / k };
}

// Android: dos botones tactiles arriba, junto al minimapa (pausa y controles), por si el teclado
// de la tablet no trae Esc ni F1. Abajo a la derecha van los botones de combate. Un toque
// inyecta la accion (se lee en el proximo cuadro).
void draw_touch_buttons(void) {
    const int s = 22, y = 6, x = VIRTUAL_W - 2 * MINIMAP_RADIUS - 16 - s;
    const Rectangle pause = { (float)x, (float)y, (float)s, (float)s }, help = { (float)(x - 6 - s), (float)y, (float)s, (float)s };
    Vector2 m = virtual_pointer();
    bool tap = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    for (int i = 0; i < 2; i++) {
        Rectangle r = i ? help : pause;
        hud_hover(r); // un toque aqui no es un golpe
        bool over = CheckCollisionPointRec(m, r);
        DrawRectangleRec(r, Fade((Color){ 20, 16, 12, 255 }, over ? 0.85f : 0.6f));
        DrawRectangleLinesEx(r, 1.0f, UI_GOLD);
        if (i) ui_text_centered("?", (int)(r.x + r.width / 2), (int)r.y + 6, 10, UI_GOLD_LIGHT);
        else DrawRectangle((int)r.x + 7, (int)r.y + 6, 3, 10, UI_GOLD_LIGHT), DrawRectangle((int)r.x + 12, (int)r.y + 6, 3, 10, UI_GOLD_LIGHT);
        if (tap && over) input_inject(i ? IN_HELP : IN_PAUSE);
    }
}

// Diagnostico (Ctrl+D): version de OpenGL, pantalla, teclado y assets que no cargaron.
void draw_diagnostics(bool has_keyboard) {
    static const char *GL[] = { "?", "1.1", "2.1", "3.3", "4.3", "ES 2.0", "ES 3.0" };
    int v = rlGetVersion();
    const char *fails[8];
    int nf = platform_asset_failures(fails, 8);
    int h = 70 + 11 * (nf < 8 ? nf : 8);
    DrawRectangle(8, 60, 300, h, (Color){ 8, 6, 5, 220 });
    DrawRectangleLines(8, 60, 300, h, UI_GOLD);
    int y = 66;
    ui_text(TextFormat(T("Diagnóstico · OpenGL %s · %dx%d · %d fps"), (v >= 0 && v < 7) ? GL[v] : "?", GetScreenWidth(), GetScreenHeight(), GetFPS()), 14, y, 10, UI_GOLD_LIGHT);
    y += 12;
    ui_text(TextFormat(T("Teclado: %s · última tecla: %d"), has_keyboard ? T("sí") : T("no"), input_last_key()), 14, y, 10, UI_BONE);
    y += 12;
    ui_text(TextFormat(T("Assets cargados: %d · fallidos: %d"), platform_asset_loaded(), nf), 14, y, 10, UI_BONE);
    y += 12;
    for (int i = 0; i < nf && i < 8; i++, y += 11) ui_text(fails[i], 20, y, 10, (Color){ 230, 120, 100, 255 });
    ui_text(T("Ctrl+D: cerrar"), 14, y + 2, 10, UI_BONE_DIM);
}

