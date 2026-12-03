// Lo que dibuja el HUD (reloj, clima, registro, ficha del campeon, aviso de teclado, botones tactiles y
// diagnostico). Las medidas son de la pantalla virtual de frame.h.
#ifndef ESTEPA_RENDER_HUD_H
#define ESTEPA_RENDER_HUD_H

#include <stdbool.h>

#include "raylib.h"
#include "sim/climate.h"
#include "sim/troop.h"
#include "world/terrain.h"

extern bool g_force_touch; // --tactil: los botones de Android tambien en escritorio (pruebas)

void draw_champion_card(const Troop *t, int id);
void draw_clock_bar(int cx, int y, int w, float world_time);
void draw_weather_text(int right, int y, const Climate *c, Region rg);
void draw_hud(const Troop *t, float world_time, const char *hands, const char *log, float log_age, bool menu, Rectangle dialog);
void draw_keyboard_notice(void);
void draw_touch_buttons(void);
void draw_diagnostics(bool has_keyboard);

#endif
