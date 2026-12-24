/*
 * Extra "Rechtsklick auf ein Heldenportraet" (DSA_EXTRA_PORTRAET_MENUE): oeffnet ein Menue fuer genau diesen Helden.
 * Wird nur von seg002.c eingebunden, nach den Kopfdateien des Spiels.
 */
#ifndef EXTRA_PORTRAET_MENUE_H
#define EXTRA_PORTRAET_MENUE_H

#include "seg098.h"
#include "seg103.h"

/* Held, den select_hero_ok() ohne Rueckfrage liefert, sonst -1. Gilt bis zur naechsten Eingabe oder Auswahl. */
signed int g_portraet_vorwahl = -1;

/* Symbol, unter dem der Ort selbst zaubern (magie = 1) oder ein Talent anwenden laesst (magie = 0), sonst ACTION_ID_NONE.
 * So gelten dort weiter alle Regeln des Ortes, z. B. ein gemietetes Zimmer oder die Wacheneinteilung. */
static signed int portraet_ortssymbol(const signed int bewegung, const signed int magie)
{
	if (bewegung) {
		/* Stadt und Dungeon */
		return magie ? ACTION_ID_ICON_6 : ACTION_ID_NONE;
	}

	switch (gs_town_loc_type) {
	case LOCTYPE_WILDCAMP:  return magie ? ACTION_ID_ICON_4 : ACTION_ID_ICON_3;
	case LOCTYPE_AREA_CAMP: return magie ? ACTION_ID_ICON_3 : ACTION_ID_ICON_2;
	case LOCTYPE_INN:       return magie ? ACTION_ID_ICON_5 : ACTION_ID_ICON_4;
	case LOCTYPE_TAVERN:    return magie ? ACTION_ID_NONE : ACTION_ID_ICON_3;
	}

	return ACTION_ID_NONE;
}

/* Zeigt das Menue, wenn gerade mit rechts auf ein Portraet geklickt wurde. action_id ist die schon
 * erkannte Eingabe, sie hat Vorrang. Liefert die Aktion fuer den Ort oder ACTION_ID_NONE. */
static signed int portraet_menue(const signed int bewegung, const signed int action_id)
{
	enum { ANSEHEN, ZAUBERN, TALENT, UMSETZEN, ZURUECK };
	static signed int klick_bekannt = 0;
	const signed int klick_neu = g_mouse_rightclick_event && !klick_bekannt;
	signed int punkt[5];
	char *text[5];
	signed int anzahl = 0;
	signed int gruppe = 0;
	signed int answer;
	signed int symbol;
	signed int hero_pos;
	signed int i;
	signed int tw_bak;
	struct struct_hero *hero;

	/* Nicht jeder Bildschirm verbraucht den Rechtsklick, dann bleibt er stehen und zaehlt hier nur einmal */
	klick_bekannt = g_mouse_rightclick_event;
	g_portraet_vorwahl = -1;

	if (action_id) {
		return action_id;
	}

	/* Bildschirme mit eigener Maustabelle (Kaufen, Verkaufen) bleiben wie bisher */
	if (!klick_neu || g_action_table_secondary || !g_action_table_primary ||
		!dsa_platform_extra_aktiv("DSA_EXTRA_PORTRAET_MENUE"))
	{
		return ACTION_ID_NONE;
	}

	hero_pos = get_mouse_action(g_mouse_posx, g_mouse_posy, g_action_table_primary) - ACTION_ID_HERO_1;

	if ((hero_pos < 0) || (hero_pos > 6)) {
		return ACTION_ID_NONE;
	}

	hero = get_hero(hero_pos);

	if ((hero->typus == HERO_TYPE_NONE) || (hero->group_id != gs_active_group_id)) {
		return ACTION_ID_NONE;
	}

	/* ab hier ist der Klick verbraucht, das Menue des Ortes oeffnet sich nicht */
	g_mouse_rightclick_event = klick_bekannt = 0;

	for (i = 0; i < 6; i++) {
		if ((get_hero(i)->typus != HERO_TYPE_NONE) && (get_hero(i)->group_id == gs_active_group_id)) {
			gruppe++;
		}
	}

	punkt[anzahl] = ANSEHEN;
	text[anzahl++] = "ANSEHEN";

	/* Auf der Stadtkarte (kein Ort, keine Bewegung) weder zaubern noch Talente */
	if (check_hero(hero) && (bewegung || (gs_town_loc_type != LOCTYPE_NONE))) {

		if (hero->typus >= HERO_TYPE_HEXE) {
			punkt[anzahl] = ZAUBERN;
			text[anzahl++] = (!bewegung && portraet_ortssymbol(bewegung, 1)) ? get_ttx(310) : get_ttx(213); /* "MAGIE ANWENDEN" / "ZAUBER SPRECHEN" */
		}

		punkt[anzahl] = TALENT;
		text[anzahl++] = get_ttx(212); /* "TALENT ANWENDEN" */
	}

	if (g_heroswap_allowed && (hero_pos != 6) && (gruppe > 1)) {
		punkt[anzahl] = UMSETZEN;
		text[anzahl++] = "UMSETZEN";
	}

	punkt[anzahl] = ZURUECK;
	text[anzahl++] = get_ttx(613); /* "ZURUECK" */

	for (i = anzahl; i < 5; i++) {
		text[i] = NULL;
	}

	tw_bak = g_textbox_width;
	g_textbox_width = 3;
	answer = GUI_radio(hero->alias, anzahl, text[0], text[1], text[2], text[3], text[4]);
	g_textbox_width = tw_bak;
	g_mouse1_event2 = g_mouse1_doubleclick = 0;

	if (answer <= 0) {
		return ACTION_ID_NONE;
	}

	switch (punkt[answer - 1]) {
	case ANSEHEN:
		status_menu(hero_pos);
		g_mouse1_event2 = g_mouse1_doubleclick = 0;
		break;

	case ZAUBERN:
	case TALENT:
		symbol = portraet_ortssymbol(bewegung, punkt[answer - 1] == ZAUBERN);

		if (symbol != ACTION_ID_NONE) {
			g_portraet_vorwahl = hero_pos;
			return symbol;
		}

		/* sonst wie aus dem Heldenbogen heraus */
		g_timers_disabled++;
		g_textbox_width = 3;

		if (punkt[answer - 1] == ZAUBERN) {
			use_spell(hero, 1, 0);
		} else {
			g_forbid_ta_falschspiel = 1;
			GUI_use_talent(hero_pos, 0);
			g_forbid_ta_falschspiel = 0;
		}

		g_textbox_width = tw_bak;
		g_timers_disabled--;
		g_request_refresh = 1;
		break;

	case UMSETZEN:
		/* das Portraet haengt am Mauszeiger, ein Linksklick setzt es ab */
		GRP_move_hero(hero_pos);
		break;
	}

	return ACTION_ID_NONE;
}

#endif /* EXTRA_PORTRAET_MENUE_H */
