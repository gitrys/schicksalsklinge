/* dsa_lua.h - Lua-Skripte aus dem Mod-Ordner (mods/<id>/skript.lua), Umsetzung in src/seg_lua.c.
 * Nur in den Stufen Wichtig und Alle. In der Stufe Original ist nichts davon enthalten.
 * Ohne aktive Mod mit Skript geben alle Haken ihren Wert unveraendert zurueck. */
#ifndef DSA_LUA_H
#define DSA_LUA_H

#if defined(FIX_BUGS) && (FIX_BUGS > 0)
#define DSA_LUA 1
#else
#define DSA_LUA 0
#endif

#if DSA_LUA
#include <stdint.h>
struct struct_hero;

int     dsa_lua_talentprobe(const struct struct_hero *hero, int talent, int zuschlag); /* neuer Zuschlag */
int     dsa_lua_eigenschaftsprobe(const struct struct_hero *hero, int eigenschaft, int zuschlag);
int     dsa_lua_zauberprobe(const struct struct_hero *hero, int zauber, int zuschlag);
int     dsa_lua_gegner_schaden(int monster, int le);                                   /* neuer Schaden, 0 = keiner */
int     dsa_lua_schaden(struct struct_hero *hero, int le);                             /* neuer Schaden, 0 = keiner */
int32_t dsa_lua_ap(struct struct_hero *hero, int32_t ap);                              /* neue Abenteuerpunkte */
void    dsa_lua_stadt_schritt(void);
void    dsa_lua_gespeichert(const char *gam_datei);  /* schreibt NAME.MOD neben NAME.GAM */
void    dsa_lua_geladen(const char *gam_datei);
#endif

#endif
