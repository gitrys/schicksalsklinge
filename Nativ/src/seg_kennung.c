/*
 * seg_kennung - Kennzeichen der Custom-Fassung: was kann diese EXE?
 *
 * Inhalt:    ein Text "DSA-KENNUNG:{...}" mit Nullbyte am Ende. Ein Starter (Hetmann) liest ihn aus der Datei, ohne sie
 *            zu starten. Fehlt er, kann die EXE weder Extras noch Mods.
 * Aufrufer:  keiner, der Text muss nur in der EXE stehen.
 * Besonders: "extras" nennt die Schalter aus extras.json, "mods" und "lua" sind Versionen der Schnittstelle (0 = kann sie nicht).
 *            Neue Extras hier eintragen, bei einer neuen Fassung von MiauKuh BASIS, BASIS_FANPATCH und
 *            BASIS_COMMIT anpassen.
 *            Pruefen und anzeigen: tools/kennung_lesen.py
 */
#include "dsa_lua.h"

#define BASIS        "1.5"
#define BASIS_FANPATCH "1.5t"
#define BASIS_COMMIT "7dd60f9"

#if !defined(FIX_BUGS) || (FIX_BUGS == 0)
#define STUFE "original"
#elif FIX_BUGS == 1
#define STUFE "wichtig"
#else
#define STUFE "alles"
#endif

#if DSA_LUA
#pragma pack(push, 16)
#include "../third_party/lua/lua.h"
#pragma pack(pop)
#define LUA_TEIL "\"lua\":1,\"lua_version\":\"" LUA_VERSION_MAJOR "." LUA_VERSION_MINOR "." LUA_VERSION_RELEASE "\""
#else
#define LUA_TEIL "\"lua\":0"
#endif

#if defined(DSA_KLANG)
#define KLANG "\"windows\",\"soundfont\",\"mt32\""
#define KLANG_EXTRAS ",\"DSA_EXTRA_KLANG\",\"DSA_EXTRA_SOUNDFONT\",\"DSA_EXTRA_MT32_ROMS\""
#else
#define KLANG "\"windows\""
#define KLANG_EXTRAS ""
#endif

#if defined(_WIN32)
#define FENSTER ",\"DSA_EXTRA_MINIMAP\",\"DSA_EXTRA_JOURNAL\""
#else
#define FENSTER ""
#endif

__attribute__((used)) const char g_dsa_kennung[] =
	"DSA-KENNUNG:{\"format\":1,\"spiel\":\"schicksalsklinge\",\"fassung\":\"custom\",\"stufe\":\"" STUFE "\","
	"\"basis\":\"" BASIS "\",\"fanpatch\":\"" BASIS_FANPATCH "\",\"basis_commit\":\"" BASIS_COMMIT "\",\"mods\":1," LUA_TEIL ",\"klang\":[" KLANG "],"
	"\"extras\":[\"DSA_EXTRA_KLICK_SOFORT\",\"DSA_EXTRA_KLICKTON_AUS\",\"DSA_EXTRA_HELDENBILDER\","
	"\"DSA_EXTRA_SPEICHERN_OHNE_AP\",\"DSA_EXTRA_MEHR_SPIELSTAENDE\",\"DSA_EXTRA_EFFEKTE_LAUTSTAERKE\",\"DSA_EXTRA_MENUE_AN_MAUS\",\"DSA_EXTRA_RECHTSKLICK_ZEIGER\",\"DSA_EXTRA_MENUE_AUFRAEUMEN\",\"DSA_EXTRA_PORTRAET_MENUE\",\"DSA_EXTRA_SHIP_VOYAGE\",\"DSA_EXTRA_SHIP_VOYAGE_DATEI\"" FENSTER KLANG_EXTRAS "]}";
