/*
 * seg066 - Stadt: Bewegung, Orte betreten, 3D-Ansicht
 *
 * Inhalt:    do_town()/town_step() sind die Hauptschleife in einer Stadt: Menue (Gruppe
 *            teilen/vereinen/wechseln, Spielstand, Karte, Zauber, Lager, Markt), Drehen und
 *            Schritte, Zufallsereignisse in den vier grossen Staedten, Markttage.
 *            enter_location() prueft, ob die Gruppe auf einem Ort steht oder vor einer
 *            Haustuer (Buerger oder verschlossenes Haus); Daspota hat eine eigene Variante
 *            mit Raeuberhaeusern und Beute. do_special_buildings() verzweigt zu den
 *            Sondergebaeuden von Thorwal und Phexcaer und zum Einsiedler.
 *            town_update_view() und Helfer zeichnen die Strassenansicht aus 29 sichtbaren
 *            Feldern (Verdeckung, Texturwahl, Wasser/Gras, Gebaeude, Palette).
 * Aufrufer:  game_loop (seg002), Ortstabelle (seg025: do_special_buildings), TLK_eremit aus
 *            seg030, town_update_house_count() aus seg028, get_town_tile_type() auch aus seg074.
 * Daten:     g_market_descr_table (Markt je Stadt: Sortiment, Preis, Markttag),
 *            g_hyg_ani_x* (fuer seg065), Texturtabellen je Feldtyp und sichtbarem Feld,
 *            g_tex_descr_table (Lage und Bildnummern der Texturen).
 * Besonders: get_town_tile_type() liest bei Kartenwerten ab 0xf0 ueber das Tabellenende.
 *            load_town_texture(): bei y < 0 wird copy_height vergroessert statt verkleinert
 *            (mit den vorhandenen Daten vermutlich nie erreicht).
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg066.c
 */
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#if FIX_HIMMEL
#if defined(__BORLANDC__) || defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif
#include <fcntl.h>
#endif
#if FIX_DREHEN && defined(__BORLANDC__)
#include <io.h>
#include <fcntl.h>
#endif
#include "common.h"
#include "dsa_lua.h"

#include "seg002.h"
#include "seg003.h"
#include "seg004.h"
#include "seg007.h"
#include "seg008.h"
#include "seg024.h"
#include "seg025.h"
#include "seg026.h"
#include "seg027.h"
#include "seg028.h"
#include "seg029.h"
#include "seg030.h"
#include "seg032.h"
#include "seg049.h"
#include "seg066.h"
#include "seg067.h"
#include "seg068.h"
#include "seg069.h"
#include "seg070.h"
#include "seg071.h"
#include "seg074.h"
#include "seg092.h"
#include "seg096.h"
#include "seg097.h"
#include "seg098.h"

struct market g_market_descr_table[34]; // ds:0x70a8
/* positions for show_hyggelik_ani() (seg065). g_hyg_ani_y9 holds y coordinates. */
const uint8_t g_hyg_ani_x0[5] = { 0x52, 0x58, 0x59, 0x5a, 0x5a }; // ds:0x71b8
const uint8_t g_hyg_ani_x1 = 0x5a; // ds:0x71bd
const uint8_t g_hyg_ani_x2 = 0x5a; // ds:0x71be
const uint8_t g_hyg_ani_x3[3] = { 0x5a, 0x5a, 0x5a }; // ds:0x71bf
const uint8_t g_hyg_ani_x5 = 0xba; // ds:0x71c2
const uint8_t g_hyg_ani_x6 = 0xba; // ds:0x71c3
const uint8_t g_hyg_ani_x7[3] = { 0xb1, 0xa8, 0xa4 }; // ds:0x71c4
const uint8_t g_hyg_ani_y9[3] = { 0x30, 0x26, 0x26 }; // ds:0x71c7

/* The following table is unnecessary, basically.
 * It seems that its only purpose is the retrieval of the message when entering an ordinary house.
 * In this case, this info would also be available from the preceding loop, see the line
 * assert(g_town_num_locations_table[town_id - 1] == (locations_tab_ptr - g_locations_tab)
 * below */
static const uint8_t g_town_num_locations_table[TOWN_ID__END - 1] = {
/* note that the index is "off by 1" compared to TOWN_ID_... */
	54, // TOWN_ID_THORWAL
	 4, // TOWN_ID_SERSKE
	 8, // TOWN_ID_BREIDA
	 7, // TOWN_ID_PEILINEN
	10, // TOWN_ID_ROVAMUND
	 4, // TOWN_ID_NORDVEST
	 2, // TOWN_ID_KRAVIK
	 4, // TOWN_ID_SKELELLEN
	 4, // TOWN_ID_MERSKE
	12, // TOWN_ID_EFFERDUN
	 3, // TOWN_ID_TJOILA
	 4, // TOWN_ID_RUKIAN
	 6, // TOWN_ID_ANGBODIRTAL
	 3, // TOWN_ID_AUPLOG
	12, // TOWN_ID_VILNHEIM
	 2, // TOWN_ID_BODON
	18, // TOWN_ID_OBERORKEN
	24, // TOWN_ID_PHEXCAER
	 3, // TOWN_ID_GROENVELDEN
	 6, // TOWN_ID_FELSTEYN
	 1, // TOWN_ID_EINSIEDLERSEE
	 7, // TOWN_ID_ORKANGER
	10, // TOWN_ID_CLANEGH
	 7, // TOWN_ID_LISKOR
	 6, // TOWN_ID_THOSS
	 8, // TOWN_ID_TJANSET
	 3, // TOWN_ID_ALA
	11, // TOWN_ID_ORVIL
	10, // TOWN_ID_OVERTHORN
	 3, // TOWN_ID_ROVIK
	 8, // TOWN_ID_HJALSINGOR
	 4, // TOWN_ID_GUDDASUNDEN
	12, // TOWN_ID_KORD
	 3, // TOWN_ID_TREBAN
	 5, // TOWN_ID_ARYN
	 4, // TOWN_ID_RUNINSHAVEN
	 8, // TOWN_ID_OTTARJE
	 9, // TOWN_ID_SKJAL
	22, // TOWN_ID_PREM
	19, // TOWN_ID_DASPOTA
	 3, // TOWN_ID_RYBON
	10, // TOWN_ID_LJASDAHL
	10, // TOWN_ID_VARNHEIM
	 7, // TOWN_ID_VAERMHAG
	 6, // TOWN_ID_TYLDON
	10, // TOWN_ID_VIDSAND
	 3, // TOWN_ID_BRENDHIL
	12, // TOWN_ID_MANRIN
	 2, // TOWN_ID_FAEHRSTATION_TJOILA
	 1, // TOWN_ID_FAEHRE_ANGBODIRTAL
	 1, // TOWN_ID_HJALLANDER_HOF
	 3  // TOWN_ID_LEUCHTTURM_RUNIN
}; // ds:0x71ca

static uint8_t* g_daspota_locloot_index[18] = {
	gs_daspota_location01_loot,
	gs_daspota_location02_loot,
	gs_daspota_location03_loot,
	gs_daspota_location04_loot,
	gs_daspota_location05_loot,
	gs_daspota_location06_loot,
	gs_daspota_location07_loot,
	gs_daspota_location08_loot,
	NULL,
	gs_daspota_location10_loot,
	NULL,
	gs_daspota_location12_loot,
	gs_daspota_location13_loot,
	gs_daspota_location14_loot,
	NULL,
	gs_daspota_location16_loot,
	NULL,
	gs_daspota_location18_loot
}; // ds:0x71fe; uint8_t*

/* upper bounds of the map values for each TOWN_TILE_* type, see get_town_tile_type() */
static const unsigned char g_mapval_to_town_tile[12] = { 0x00, 0x0f, 0x1f, 0x3f, 0x5f, 0x7f, 0x9f, 0xaf, 0xbf, 0xcf, 0xdf, 0xef }; // ds:0x7246
/* texture numbers (1-based index into g_tex_descr_table, -1 = none) for each of the 29 visual squares,
 * one table per TOWN_TILE_* type, see town_set_visual_square_tex() */
static const signed char g_visual_square_tex_house1[29] = { 0x01, -0x01, 0x02, -0x01, 0x03, 0x04, 0x05, -0x01, 0x06, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0a, -0x01, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, -0x01, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 }; // ds:0x7252
static const signed char g_visual_square_tex_house2[29] = { 0x2a, -0x01, 0x2b, -0x01, 0x2c, 0x2d, 0x2e, -0x01, 0x2f, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x33, -0x01, 0x34, 0x35, 0x36, 0x37, 0x38, -0x01, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39 }; // ds:0x726f
static const signed char g_visual_square_tex_house3[29] = { 0x3a, -0x01, 0x3b, -0x01, 0x3c, 0x3d, 0x3e, -0x01, 0x3f, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x43, -0x01, 0x44, 0x45, 0x46, 0x47, 0x48, -0x01, 0x49, 0x49, 0x49, 0x49, 0x49, 0x49, 0x49 }; // ds:0x728c
static const signed char g_visual_square_tex_house4[29] = { 0x4e, -0x01, 0x4f, -0x01, 0x50, 0x51, 0x52, -0x01, 0x53, 0x53, 0x54, 0x55, 0x56, 0x57, 0x57, -0x01, 0x58, 0x59, 0x5a, 0x5b, 0x5c, -0x01, 0x5d, 0x5d, 0x5d, 0x5d, 0x5d, 0x5d, 0x5d }; // ds:0x72a9
static const signed char g_visual_square_tex_water_grass[29] = { 0x11, 0x12, 0x13, -0x01, 0x14, 0x15, 0x16, -0x01, -0x01, 0x17, 0x18, 0x19, 0x1a, 0x1b, -0x01, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29 }; // ds:0x72c6
static const signed char g_visual_square_tex_signpost[29] = { -0x01, -0x01, -0x01, -0x01, 0x4a, 0x4a, 0x4a, -0x01, -0x01, -0x01, 0x4b, 0x4b, 0x4b, -0x01, -0x01, -0x01, 0x4c, 0x4c, 0x4c, 0x4c, 0x4c, -0x01, 0x4d, 0x4d, 0x4d, 0x4d, 0x4d, 0x4d, 0x4d }; // ds:0x72e3
static const signed char g_visual_square_tex_inn[29] = { -0x01, -0x01, -0x01, -0x01, 0x5e, 0x5e, 0x5e, -0x01, -0x01, -0x01, 0x5f, 0x5f, 0x5f, -0x01, -0x01, -0x01, 0x60, 0x60, 0x60, 0x60, 0x60, -0x01, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61 }; // ds:0x7300
static const signed char g_visual_square_tex_merchant[29] = { -0x01, -0x01, -0x01, -0x01, 0x62, 0x62, 0x62, -0x01, -0x01, -0x01, 0x63, 0x63, 0x63, -0x01, -0x01, -0x01, 0x64, 0x64, 0x64, 0x64, 0x64, -0x01, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65 }; // ds:0x731d
struct struct_point g_visual_square_offsets_std[29]; // ds:0x733a
struct struct_point g_visual_square_offsets_sign[29]; // ds:0x73ae
struct struct_point g_visual_square_offsets_inn[29]; // ds:0x7422
struct struct_point g_visual_square_offsets_grass[29]; // ds:0x7496

/* REMARK: this is int16_t: 3 parts of a texture, each { x offset, y offset, nvf_no (-1 = none, bit 15 = mirrored) } */
unsigned char g_tex_descr_table[101][18]; // ds:0x750a
static const signed char g_visual_square_draw_order[29] = {
	22, 23, 24, 25, 26, 27, 28, 15, 16, 21, 20, 17, 19, 18, 8, 9, 14, 13, 10, 12, 11, 3, 4, 7, 6, 5, 0, 2, 1
}; // ds:0x7c24
signed char g_can_merge_group = -1; // ds:0x7c41, {-1,1}


HugePt g_buffer9_ptr4;				// ds:0xe3fc, copy of BUFFER9_PTR
unsigned char g_town_house_count[4];		// ds:0xe400, counts of the four different kinds of houses on the current map
unsigned char *g_buffer11_ptr;			// ds:0xe404, to buffer of size 192, used for palettes
signed int g_town_refresh_direction;	// ds:0xe408
signed int g_town_refresh_y_target;	// ds:0xe40a
signed int g_town_refresh_x_target;	// ds:0xe40c
signed int g_always_zero1;		// ds:0xe40e, writeonly (0)
signed int g_always_zero2;		// ds:0xe410, writeonly (0)
signed int g_entrance_angle;		// ds:0xe412, side of the entrance relative to the view direction, 2 = facing the party
unsigned char *g_town_tex[6];			// ds:0xe414


/**
 * \brief   check if the party stands on a location or in front of a house door
 *
 * \param   town_id     the current town
 * \return              1 = location found (gs_town_loc_type etc. are set), 0 = nothing
 */
signed int enter_location(const signed int town_id)
{
	dsa_trace_enter(511, "seg066:enter_location");
	signed int map_pos;
	signed int tile_type;
	struct location *locations_tab_ptr;

	if (town_id == TOWN_ID_DASPOTA) {
		return enter_location_daspota();
	}

	map_pos = 256 * gs_x + gs_y;
	locations_tab_ptr = &g_locations_tab[0];
	g_location_market_flag = 0;

	do {
		if (locations_tab_ptr->pos == map_pos) {

			/* found the location */
			gs_town_loc_type_bak = LOCTYPE_NONE;
			gs_town_loc_type = locations_tab_ptr->loctype;
			gs_town_typeindex = locations_tab_ptr->typeindex;
			gs_town_locdata = locations_tab_ptr->locdata;

			if (gs_town_loc_type == LOCTYPE_MARKET) {
				gs_town_loc_type = LOCTYPE_NONE;
				g_location_market_flag = 1;
			}

			return 1;
		}

		locations_tab_ptr++;

	} while (locations_tab_ptr->pos != -1);

	update_visual_squares();

	/* get_town_tile_type() hat hier noch keinen Prototyp (er steht erst vor town_set_visual_square_vals),
	 * deshalb wird das Argument auf int erweitert (mov ah,0), wie im Original. */
	if (((tile_type = get_town_tile_type(g_visual_square_vals[1])) >= 2) && (tile_type <= 5)) {

		gs_town_loc_type_bak = LOCTYPE_NONE;
		// assert(g_town_num_locations_table[town_id - 1] == (locations_tab_ptr - g_locations_tab)
		gs_town_locdata = g_town_num_locations_table[town_id - 1];

		if (!((gs_viewdir + gs_x + gs_y) & 1)) {
			gs_town_loc_type = LOCTYPE_CITIZEN;
		} else {
			gs_town_loc_type = LOCTYPE_HOUSE;

			gs_town_locdata++;
			// gs_town_locdata is now number_of_locations + 1.
			// It will be used in do_house() as index for the text retrieval for the status line from <TOWN>.LTX,
			// In this file, the first entries are the names of the locations, followed by the message entering a house.
			// Example for Thorwal: <TAGCHEN! IHR WOLLT SICHER NICHT ZU MIR. ALSO RAUS!>
		}

		return 1;
	}

	return 0;
}

/**
 * \brief   enter_location() for Daspota: talks with the robbers, fights and loot in their houses
 *
 * \return              1 = location handled, 0 = nothing
 */
signed int enter_location_daspota(void)
{
	dsa_trace_enter(512, "seg066:enter_location_daspota");
	signed int map_pos;
	signed int tile_type;
	struct location *locations_tab_ptr;

	if (g_game_state == GAME_STATE_FIGQUIT) {
		return 1;
	}

	map_pos = 256 * gs_x + gs_y;
	locations_tab_ptr = &g_locations_tab[0];
	g_location_market_flag = 0;

	do {

		if (locations_tab_ptr->pos == map_pos) {

			gs_town_typeindex = locations_tab_ptr->typeindex;

			if (locations_tab_ptr->loctype != LOCTYPE_SIGNPOST) {

				GUI_print_loc_line(get_tx(locations_tab_ptr->locdata));

				if (!gs_daspota_fightflags[locations_tab_ptr->locdata]) {

					do_talk(locations_tab_ptr->loctype, locations_tab_ptr->typeindex - 1);

					if (!gs_daspota_fightflags[locations_tab_ptr->locdata]) {

						leave_location();
						return 1;
					}
				}

				draw_main_screen();
				disable_ani();

				load_ani(10);
				GUI_print_loc_line(get_tx(locations_tab_ptr->locdata));
				init_ani(0);

				if (g_daspota_locloot_index[locations_tab_ptr->locdata - 1]) {

					loot_multi_chest(g_daspota_locloot_index[locations_tab_ptr->locdata - 1], get_tx(21)); /* "IN DIESEM HAUS FINDET IHR:" */

				} else {

					do {
						handle_gui_input();

					} while (g_action_id == 0 && g_mouse1_event2 == 0);

					g_mouse1_event2 = 0;
				}

				disable_ani();

				if (locations_tab_ptr->locdata == 6) {
					do_fight(FIGHT_ID_DASP6B);
				} else if (locations_tab_ptr->locdata == 12) {
					do_fight(FIGHT_ID_DASP12B);
				}

				leave_location();

			} else {
				gs_town_loc_type_bak = LOCTYPE_NONE;
				gs_town_loc_type = locations_tab_ptr->loctype;
				gs_town_locdata = locations_tab_ptr->locdata;
			}

			return 1;
		}

		locations_tab_ptr++;

	} while (locations_tab_ptr->pos != -1);

	update_visual_squares();

	/* unprototyped call, see enter_location() */
	if ((tile_type = get_town_tile_type(g_visual_square_vals[1])) >= 2 && tile_type <= 5) {

		gs_town_loc_type_bak = LOCTYPE_NONE;
		gs_town_loc_type = LOCTYPE_CITIZEN;
		gs_town_locdata = 19;
		return 1;
	}

	return 0;
}

/**
 * \brief   location handler of special buildings in Thorwal, Phexcaer and at the Einsiedlersee
 */
void do_special_buildings(void)
{
	dsa_trace_enter(513, "seg066:do_special_buildings");
	signed int typeindex;
	const signed int tw_bak = g_textbox_width;

	typeindex = gs_town_typeindex;

	if (gs_town_id == TOWN_ID_THORWAL) {

		load_tx2(typeindex < 41 ? ARCHIVE_FILE_THORWAL1_LTX : ARCHIVE_FILE_THORWAL2_LTX);
		g_textbox_width = 9;

		if (typeindex == 28) {
			THO_hetmann();
		} else if (typeindex == 29) {
			THO_windriders();
		} else if (typeindex == 30) {
			THO_stormchildren();
		} else if (typeindex == 31) {
			THO_garaldsson();
		} else if (typeindex == 32) {
			THO_eisenhof();
		} else if (typeindex == 33) {
			THO_imman();
		} else if (typeindex == 34) {
			THO_botschaft();
		} else if (typeindex == 35) {
			GUI_output(get_tx2(70)); /* "UM ZUM HJALDINGARD-TURM ZU GELANGEN, MÜSSTET IHR EINE NATÜRLICHE BR..." */
		} else if (typeindex == 36) {
			GUI_output(get_tx2(71)); /* "IHR STEHT VOR DER BOTSCHAFT DES ALTEN REICHES, EINEM PRUNKVOLLEN BA..." */
		} else if (typeindex == 37) {
			THO_bank();
		} else if (typeindex == 38) {
			GUI_output(get_tx2(82)); /* "DIES IST DIE STATION DER BEILUNKER REITER. VON HIER AUS KÖNNTET IHR..." */
		} else if (typeindex == 39) {
			GUI_output(get_tx2(83)); /* "IHR STEHT VOR EINEM ETWA DREI STOCKWERKE HOHEN TURM, DER GANZ AUS@D..." */
		} else if (typeindex == 40) {
			GUI_output(get_tx2(84)); /* "DIES IST DER EINGANG ZUR WERFT VON ANSIR ARILSSON, DEM GRÖSSTEN THO..." */
		} else if (typeindex == 41) {
			THO_arsenal();
		} else if (typeindex == 42) {
			THO_magistracy();
		} else if (typeindex == 43) {
			THO_mueller();
		} else if (typeindex == 44) {
			THO_black_finger();
		} else if (typeindex == 45) {
			THO_ugdalf();
		} else if (typeindex == 46) {
			THO_academy();
		} else if (typeindex == 11 || typeindex == 14 || typeindex == 17 || typeindex == 21) {
			THO_tav_inn_combi();
		}

	} else if (gs_town_id == TOWN_ID_PHEXCAER) {

		load_tx2(typeindex <= 3 ? ARCHIVE_FILE_PHEX2_LTX : ARCHIVE_FILE_PHEX1_LTX);
		g_textbox_width = 9;

		if (typeindex == 1) {
			PHX_phextempel();
		} else if (typeindex == 3) {
			PHX_drogentempel();
		} else if (typeindex == 18) {
			PHX_apotheke();
		} else if (typeindex == 20) {
			PHX_healer();
		} else if (typeindex == 23) {
			PHX_bordell();
		} else if (typeindex == 24) {
			PHX_villa_gremob();
		} else if (typeindex == 25) {
			PHX_spielhaus();
		} else if (typeindex == 26) {
			PHX_fuhrhaus();
		} else if (typeindex == 27) {
			PHX_stadthaus();
		}


	} else if (gs_town_id == TOWN_ID_EINSIEDLERSEE) {
		/*  HERMITS LAKE / EINSIEDLERSEE */

		if (typeindex == 1) {
			load_ani(8);
			init_ani(1);
			do_talk(18, 0);
			disable_ani();
		}
	}

	g_textbox_width = tw_bak;
	leave_location();
}

/**
 * \brief   dialog logic of the hermit at the Einsiedlersee (EREMIT.TLK)
 *
 * \param   state       the current dialog state
 */
void TLK_eremit(const signed int state)
{
	dsa_trace_enter(514, "seg066:TLK_eremit");
	if (!state) {

		g_dialog_next_state = (gs_hermit_visited ? 1 : 2);

	} else if (state == 6) {

		signed int i;
		struct struct_hero *hero = get_hero(0);

		/* REMARK: all hero slots, without checking type or group */
		for (i = 0 ; i <= 6; i++, hero++) {

			/* remove hunger and thirst */
			hero->hunger = hero->thirst = 0;

			/* heal all wounds */
			add_hero_le(hero, hero->le_max);
		}

	} else if (state == 10) {

		/* group learns about two places to rest */
		gs_tevent137_flag = gs_tevent134_flag = 1;

	} else if (state == 13) {

		gs_hermit_visited = 1;

	} else if (state == 14) {

		timewarp(MINUTES(30));
	}
}

#if FIX_HIMMEL
/* Einschalter (ab 1.4a Opt-in): nur wenn HIMMEL.AN im Spielordner liegt, gibt es den lebendigen Himmel, sonst den
 * Original-Himmel. Geprueft beim Betreten einer Stadt, Merker im sonst ungenutzten g_always_zero2 (1 = an).
 * Dateiname Zeichen fuer Zeichen, kein neuer Text im Datensegment. */
static void himmel_schalter(void)
{
	dsa_trace_enter(515, "seg066:himmel_schalter");
	char name[12];
	signed int fd;

	name[0] = 'H'; name[1] = 'I'; name[2] = 'M'; name[3] = 'M'; name[4] = 'E'; name[5] = 'L';
	name[6] = '.'; name[7] = 'A'; name[8] = 'N'; name[9] = '\0';
	g_always_zero2 = 0;
	if ((fd = open(name, O_BINARY | O_RDONLY)) != -1) {
		close(fd);
		g_always_zero2 = 1;
	}
}
#endif

/**
 * \brief   one step of the town loop: prepare the town if needed, then town_step()
 */
void do_town(void)
{
	dsa_trace_enter(516, "seg066:do_town");
	if ((g_town_loaded_town_id != gs_town_id) || (g_area_prepared != AREA_TYPE_TOWN))
	{
#if FIX_HIMMEL
		himmel_schalter();
#endif
		prepare_area(1);

		set_audio_track(ARCHIVE_FILE_THORWAL_XMI);

		g_request_refresh = 1;

		diary_new_entry();
	}

	g_current_ani = -1;

	gs_town_id_bak = gs_town_id;

	town_step();
}

#if FIX_HIMMEL
/* Zusatzfunktion FIX_HIMMEL: lebendiger Stadthimmel. Statt des festen Bilds aus TDIVERSE.NVF wird der Himmel erzeugt:
 * Verlauf (oben dunkler) aus den Himmelsfarben 0xa5..0xae, Wolken aus zwei Lagen Rauschen (0xbc..0xbf, Rand 0xa5),
 * nachts Sterne. Die Tageszeit-Farben kommen wie im Original von der Himmelspalette (Morgen- und Abendblende).
 * Der Himmel ist ein Rundbild aus 4 x 208 = 832 Punkten (das Rauschen wiederholt sich nach 832 Punkten), die
 * Blickrichtung waehlt den Ausschnitt, die Sterne stehen fest. Die Wolken ziehen mit der echten Zeit (Timer-Zaehler
 * g_timer_tick_counter, nicht die Spieluhr, die bei jedem Schritt 2 Minuten vorspringt), schneller bei starkem Tageswind,
 * die kleinen anderthalbmal so schnell. town_step() zeichnet alle 36 Ticks neu. Tag/Nacht, Sonne, Mond und Sterne
 * richten sich nach der Spielzeit, Wolkenmenge und Sturmwolken nach dem Tageswind (gs_weather1/2).
 * Keine neuen Daten: Rauschen per Rechenformel, Merker fuer das Neuzeichnen ist das bisher ungenutzte g_always_zero1. */
static unsigned int himmel_hash(const unsigned int x, const unsigned int y)
{
	dsa_trace_enter(517, "seg066:himmel_hash");
	unsigned int h = x * 0x9e3bU + y * 0x6f4dU;

	h ^= h >> 7;
	h *= 0x2c9bU;
	h ^= h >> 9;
	return h & 0xff;
}

/* weicher Uebergang 0..256 fuer f = 0..l */
static unsigned int himmel_glatt(const signed int f, const signed int l)
{
	dsa_trace_enter(518, "seg066:himmel_glatt");
	return (unsigned int)(((long)f * f * (3 * l - 2 * f) * 256L) / ((long)l * l * l));
}

/* eine Lage Rauschen fuer Zeile y addieren (Wert 0..255, um sh nach links geschoben): Zellen 2^cwlog breit und ch hoch,
 * waagerecht nach 832 Punkten wiederholt (off = 0..831). Senkrecht weicher Uebergang, waagerecht linear und nur mit
 * Additionen (7 Bit Nachkomma), damit das Neuzeichnen auch bei wenig DOSBox-Zyklen schnell bleibt. */
static void himmel_lage(signed int *n, const signed int off, const signed int y, const signed int cwlog,
		const signed int ch, const signed int seed, const signed int sh)
{
	dsa_trace_enter(519, "seg066:himmel_lage");
	signed int nz = 832 >> cwlog;
	signed int cw = 1 << cwlog;
	signed int cy = y / ch;
	signed int cx = off >> cwlog;
	signed int fx = off & (cw - 1);
	signed int cx1;
	signed int a;
	signed int b;
	signed int d = 0;
	signed int v = 0;
	signed int x;
	unsigned int fy;

	fy = himmel_glatt(y % ch, ch);

	for (x = 0; x < 208; x++) {
		if (x == 0 || fx == 0) {
			cx1 = (cx + 1 == nz) ? 0 : cx + 1;
			a = (signed int)((himmel_hash(cx, cy + seed) * (256 - fy) + himmel_hash(cx, cy + 1 + seed) * fy) >> 8);
			b = (signed int)((himmel_hash(cx1, cy + seed) * (256 - fy) + himmel_hash(cx1, cy + 1 + seed) * fy) >> 8);
			d = ((b - a) << 7) >> cwlog;
			v = (a << 7) + d * fx;
		}
		n[x] += (v >> 7) << sh;
		v += d;
		if (++fx == cw) {
			fx = 0;
			if (++cx == nz) cx = 0;
		}
	}
}

/* Abstand^2 eines Himmelspunkts (Rundbild-x sx, Zeile y) zur Scheibe bei (sx0, y0), Punkte sind 1,2-mal so hoch wie breit */
static signed int himmel_kreis(const signed int sx, const signed int y, const signed int sx0, const signed int y0)
{
	dsa_trace_enter(520, "seg066:himmel_kreis");
	signed int dx = sx - sx0;
	signed int dy = y - y0;

	if (dx > 416) dx -= 832;
	if (dx < -416) dx += 832;
	return dx * dx + (dy * dy * 36) / 25;
}

/* Tageswind: gs_weather1 (W6) und gs_weather2 (W7) wuerfelt das Spiel um Mitternacht fuer die Schiffsgeschwindigkeit
 * (seg064: 80,5 % .. 247 %). Daraus Wolkenmenge, Wolkentempo und Sturmwolken; Sonne und Mond wandern mit der Uhrzeit
 * durch das Rundbild (aufgehend im Osten, x = 312, untergehend im Westen, x = 728).
 * dst/stride: Ziel (Bildpuffer mit 208 oder Bildschirm mit 320 Punkten je Zeile). nur_himmel: nur Punkte ueberschreiben,
 * die gerade Himmel zeigen (Himmelsfarben 0xa1..0xbf und die festen Farben 0x2f/0x38/0x3f); Haeuser, Rahmen und
 * Mauszeiger haben andere Farben und bleiben stehen. */
static void himmel_malen(uint8_t *dst, const signed int height, const signed int stride, const signed int nur_himmel)
{
	dsa_trace_enter(521, "seg066:himmel_malen");
	signed int n[208];
	signed int x;
	signed int y;
	signed int l;
	signed int c;
	signed int r;
	signed int zeile;
	signed int night;
	signed int off;
	signed int off2;
	signed int dir;
	signed int sx;
	signed int k;
	signed int lim;
	signed int storm;
	signed int sun;
	signed int moon;
	signed int nah;
	signed int sx0 = 0;
	signed int y0 = 0;
	signed int xs = 0;
	signed int w1;
	signed int w2;
	int32_t f;
	int32_t e;
	uint8_t col;
	uint8_t col0;
	uint8_t alt;

	w1 = gs_weather1; if (w1 < 1) w1 = 1; if (w1 > 6) w1 = 6;
	w2 = gs_weather2; if (w2 < 1) w2 = 1; if (w2 > 7) w2 = 7;
	k = ((w2 + 6) * (w1 * 15 + 100) - 805) / 111;		/* 0 (Flaute) .. 15 (Sturm) */
	lim = 560 - k * 12;
	storm = (k >= 10);

	dir = (gs_viewdir & 3) * 208;
	off = (signed int)((g_timer_tick_counter * (8 + k) / 270) % 832);
	off2 = (signed int)((g_timer_tick_counter * (8 + k) / 180) % 832);
	night = (gs_day_timer < HOURS(5)) || (gs_day_timer >= HOURS(21));
	sun = (gs_day_timer >= HOURS(7)) && (gs_day_timer < HOURS(20));
	moon = night;

	if (sun) {
		f = gs_day_timer - HOURS(7);
		sx0 = 312 + (signed int)(f * 416L / HOURS(13));
		e = f * (HOURS(13) - f) / ((HOURS(13) / 32) * (HOURS(13) / 32));	/* 0..256, ohne 32-Bit-Ueberlauf */
		y0 = (height - 8) - (signed int)((e * (height - 22)) / 256);
	} else if (moon) {
		f = (gs_day_timer >= HOURS(21)) ? gs_day_timer - HOURS(21) : gs_day_timer + HOURS(3);
		sx0 = 312 + (signed int)(f * 416L / HOURS(8));
		e = f * (HOURS(8) - f) / ((HOURS(8) / 32) * (HOURS(8) / 32));
		y0 = (height - 8) - (signed int)((e * (height - 22)) / 256);
	}
	/* Bildschirm-x der Scheibe in dieser Blickrichtung */
	xs = sx0 - dir;
	if (xs > 416) xs -= 832;
	if (xs < -416) xs += 832;

	for (y = 0; y < height; y++) {

		for (x = 0; x < 208; x++) {
			n[x] = 0;
		}
		himmel_lage(n, (dir + off) % 832, y, 6, 22, 0, 1);
		himmel_lage(n, (dir + off2) % 832, y, 4, 7, 37, 0);

		l = (y * 19) / height;
		col0 = 0xae - (l >> 1);
		zeile = (y * 30) / height - lim;
		nah = (sun || moon) && (y >= y0 - 9) && (y <= y0 + 9);
		sx = dir;

		for (x = 0; x < 208; x++) {

			col = col0;
			if ((l & 1) && ((x ^ y) & 1)) {
				col--;
			}

			c = n[x] + zeile;

			if (c < 0) {
				if (night && (y < height - 16) && !((sx ^ (y * 5)) & 15) && (himmel_hash(sx * 7 + 3, y * 13 + 5) < 16)
					&& (himmel_hash(y, sx) < 200))
				{
					/* Weiss 0x3f / Grau 0x2f: feste Farben unter 0xc8 (ab 0xc8 haelt do_pic_copy(1) Punkte fuer
					 * Oberflaeche und ueberschreibt sie nie wieder) */
					col = ((((signed int)(g_timer_tick_counter >> 4)) + sx) & 3) ? 0x3f : 0x2f;
				}
			} else if (c < 10) {
				if (!night) col = storm ? 0xbc : 0xa5;
			} else if (c < 25) {
				col = storm ? 0xa5 : 0xbc;
			} else if (c < 45) {
				col = storm ? 0xa7 : 0xbd;
			} else if (c < 70) {
				col = storm ? 0xa9 : 0xbe;
			} else {
				col = storm ? 0xab : 0xbf;
			}

			if (nah && (c < 10) && (x - xs >= -10) && (x - xs <= 10)) {
				r = himmel_kreis(sx, y, sx0, y0);
				if (sun) {
					/* Gelb 0x38 (243,227,0): feste Farbe unter 0xc8, am Tag wie in der Nacht gleich */
					if (r <= 16) col = 0x38;
					else if (r <= 30) col = ((x ^ y) & 1) ? 0x38 : 0xbe;
					else if ((r <= 56) && (c < 0) && ((x ^ y) & 1)) col = 0xbd;
				} else if ((r <= 6) && (c < 0)) {
					col = 0x3f;
				}
			}

			if (nur_himmel) {
				alt = *dst;
				if ((alt >= 0xa1 && alt <= 0xbf) || alt == 0x2f || alt == 0x38 || alt == 0x3f) {
					*dst = col;
				}
			} else {
				*dst = col;
			}
			dst++;
			if (++sx == 832) sx = 0;
		}
		dst += stride - 208;
	}
}
#endif

static void refresh_floor_and_sky(void)
{
	dsa_trace_enter(522, "seg066:refresh_floor_and_sky");
	signed int width;
	signed int height;
	struct nvf_extract_desc nvf;

	nvf.dst = g_renderbuf_ptr;
	nvf.src = g_town_tex[1]; // tex_sky
	nvf.image_num = 0;
	nvf.compression_type = 3;
	nvf.width = &width;
	nvf.height = &height;

	process_nvf_extraction(&nvf);
#if FIX_HIMMEL
	if (g_always_zero2) {
		himmel_malen((uint8_t*)g_renderbuf_ptr, height, 208, 0);
	}
#endif

	nvf.dst = ((uint8_t*)g_renderbuf_ptr) + 208 * height;
	nvf.src = g_town_tex[0];
	nvf.image_num = 0;
	nvf.compression_type = 3;
	nvf.width = &width;
	nvf.height = &height;

	process_nvf_extraction(&nvf);
}

/**
 * \brief   redraw the street view
 */
void town_update_view(void)
{
	dsa_trace_enter(523, "seg066:town_update_view");
	refresh_floor_and_sky();
	update_visual_squares();
	town_set_visual_square_vals();
	town_set_visual_square_tex();

#if FIX_HIMMEL
	/* g_always_zero1 merkt sich, fuer welchen Zeitabschnitt der Himmel gezeichnet ist, g_always_zero2 den Einschalter
	 * (beide sonst ungenutzt) */
	g_always_zero1 = (signed int)(g_timer_tick_counter / 36);
#else
	/* TODO: these are write only variables */
	g_always_zero2 = g_always_zero1 = 0;
#endif

	town_water_and_grass();
	town_building_textures();
	town_fade_and_colors();
}

#if FIX_HIMMEL
/* Neuzeichnen nur fuer die ziehenden Wolken (aus town_step): kein neues Zusammensetzen der Ansicht, der Himmel wird direkt
 * auf dem Bildschirm aufgefrischt, nur an Punkten, die gerade Himmel zeigen (67 Zeilen wie das Himmelsbild in TDIVERSE.NVF).
 * Der Mauszeiger (Farbe 0xff) bleibt stehen und muss nicht ausgeblendet werden. */
static void himmel_auffrischen(void)
{
	dsa_trace_enter(524, "seg066:himmel_auffrischen");
	g_always_zero1 = (signed int)(g_timer_tick_counter / 36);
	himmel_malen(g_vga_memstart + 320 * g_ani_posy + g_ani_posx, 67, 320, 1);
}
#endif

signed int get_town_tile_type(const unsigned char);

/**
 * \brief   clear the visual squares that are hidden behind houses (TOWN_TILE_HOUSE_1..4)
 */
void town_set_visual_square_vals(void)
{
	dsa_trace_enter(525, "seg066:town_set_visual_square_vals");
	signed int bi;

	if ((bi = get_town_tile_type(g_visual_square_vals[3])) >= 2 && bi <= 5) {
		g_visual_square_vals[3] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[7])) >= 2 && bi <= 5) {
		g_visual_square_vals[7] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[8])) >= 2 && bi <= 5) {
		g_visual_square_vals[8] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[14])) >= 2 && bi <= 5) {
		g_visual_square_vals[14] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[15])) >= 2 && bi <= 5) {
		g_visual_square_vals[15] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[21])) >= 2 && bi <= 5) {
		g_visual_square_vals[21] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[0])) >= 2 && bi <= 5) {

		g_visual_square_vals[9] = g_visual_square_vals[15] = g_visual_square_vals[22] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[5])) >= 2 && bi <= 5) {
			g_visual_square_vals[4] = g_visual_square_vals[10] = g_visual_square_vals[16] = g_visual_square_vals[23] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[2])) >= 2 && bi <= 5) {

		g_visual_square_vals[13] = g_visual_square_vals[21] = g_visual_square_vals[28] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[5])) >= 2 && bi <= 5) {
			g_visual_square_vals[6] = g_visual_square_vals[12] = g_visual_square_vals[20] = g_visual_square_vals[27] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[4])) >= 2 && bi <= 5) {

		g_visual_square_vals[9] = g_visual_square_vals[16] = g_visual_square_vals[22] = g_visual_square_vals[23] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[5])) >= 2 && bi <= 5) {
			g_visual_square_vals[10] = 0;
		}

		if ((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) {
			g_visual_square_vals[10] = g_visual_square_vals[17] = g_visual_square_vals[18] = 0;
			g_visual_square_vals[24] = g_visual_square_vals[25] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[5])) >= 2 && bi <= 5) {

		g_visual_square_vals[11] = g_visual_square_vals[17] = g_visual_square_vals[18] = 0;

		g_visual_square_vals[19] = g_visual_square_vals[24] = g_visual_square_vals[25] = 0;

		g_visual_square_vals[26] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[6])) >= 2 && bi <= 5) {

		g_visual_square_vals[13] = g_visual_square_vals[20] = g_visual_square_vals[27] = g_visual_square_vals[28] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[5])) >= 2 && bi <= 5) {

			g_visual_square_vals[11] = g_visual_square_vals[12] = g_visual_square_vals[17] = 0;

			g_visual_square_vals[18] = g_visual_square_vals[19] = g_visual_square_vals[24] = 0;

			g_visual_square_vals[25] = g_visual_square_vals[26] = 0;
		}

		if ((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) {

			g_visual_square_vals[12] = g_visual_square_vals[18] = g_visual_square_vals[19] = 0;

			g_visual_square_vals[25] = g_visual_square_vals[26] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[9])) >= 2 && bi <= 5) {

		g_visual_square_vals[22] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[17])) >= 2 && bi <= 5) {
			g_visual_square_vals[16] = g_visual_square_vals[23] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[13])) >= 2 && bi <= 5) {

		g_visual_square_vals[28] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[19])) >= 2 && bi <= 5) {
			g_visual_square_vals[20] = g_visual_square_vals[27] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[10])) >= 2 && bi <= 5) {

		g_visual_square_vals[9] = g_visual_square_vals[16] = g_visual_square_vals[22] = g_visual_square_vals[23] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) {
			g_visual_square_vals[18] = 0;
		}

		if (((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) ||
			((bi = get_town_tile_type(g_visual_square_vals[18])) >= 2 && bi <= 5)) {

			g_visual_square_vals[17] = g_visual_square_vals[24] = g_visual_square_vals[25] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[12])) >= 2 && bi <= 5) {

		g_visual_square_vals[13] = g_visual_square_vals[20] = g_visual_square_vals[27] = g_visual_square_vals[28] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) {
			g_visual_square_vals[18] = 0;
		}

		if (((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) ||
			((bi = get_town_tile_type(g_visual_square_vals[18])) >= 2 && bi <= 5)) {

			g_visual_square_vals[19] = g_visual_square_vals[25] = g_visual_square_vals[26] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[11])) >= 2 && bi <= 5) {
		g_visual_square_vals[18] = g_visual_square_vals[25] = 0;
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[16])) >= 2 && bi <= 5) {

		g_visual_square_vals[22] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[24])) >= 2 && bi <= 5) {
			g_visual_square_vals[23] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[20])) >= 2 && bi <= 5) {

		g_visual_square_vals[28] = 0;

		if ((bi = get_town_tile_type(g_visual_square_vals[26])) >= 2 && bi <= 5) {
			g_visual_square_vals[27] = 0;
		}
	}

	if ((bi = get_town_tile_type(g_visual_square_vals[18])) >= 2 && bi <= 5) {
		g_visual_square_vals[25] = 0;
	}

	if (((bi = get_town_tile_type(g_visual_square_vals[18])) >= 2 && bi <= 5) ||
		((bi = get_town_tile_type(g_visual_square_vals[25])) >= 2 && bi <= 5)) {

		if ((bi = get_town_tile_type(g_visual_square_vals[17])) >= 2 && bi <= 5) {
			g_visual_square_vals[24] = 0;
		}

		if ((bi = get_town_tile_type(g_visual_square_vals[19])) >= 2 && bi <= 5) {
			g_visual_square_vals[26] = 0;
		}
	}
}

/**
 * \brief   TOWN_TILE_* type (0..10) of a town map value; also sets g_entrance_angle
 *
 * \param   val         map value (bits 0..1: direction of the entrance)
 * \return              TOWN_TILE_* (0 = street, 1 = temple, 2..5 = houses, 6 = water, 7 = grass,
 *                      8 = signpost, 9 = inn/tavern, 10 = merchant)
 *
 * REMARK: for val >= 0xf0 the loop reads beyond g_mapval_to_loctype[] (into the next table).
 */
signed int get_town_tile_type(const unsigned char val)
{
	dsa_trace_enter(526, "seg066:get_town_tile_type");
	signed int i;

	i = 0;
#if FIX_0299 || !defined(__BORLANDC__)
	/* Fix 299 / nativ: nicht hinter die Tabelle lesen (Ergebnis bleibt 12) */
	while ((i < 12) && (g_mapval_to_town_tile[i] < val)) {
#else
	while (g_mapval_to_town_tile[i] < val) {
#endif
		i++;
	}
#if FIX_0299 || !defined(__BORLANDC__)
	/* wie das Original (dort stand hinter der Tabelle 0x01, 0xff): Ergebnis 12 */
	if (i == 12) {
		i = 13;
	}
#endif

	g_entrance_angle = ((((val & 3) + 4) - gs_viewdir) & 3);

	if (i == 0)
		i = 1;

	i--;

	return i;
}

/**
 * \brief   choose the texture of each visual square by its TOWN_TILE_* type
 *
 * REMARK: get_town_tile_type() never returns -1, so the first branch is never taken.
 * Temples use the textures of house 3.
 */
void town_set_visual_square_tex(void)
{
	dsa_trace_enter(527, "seg066:town_set_visual_square_tex");
	signed int i;
	signed int bi;

	for (i = 28; i >= 0; i--) {

		bi = get_town_tile_type(g_visual_square_vals[i]);

		if (bi == -1) {
			g_visual_squares_tex[i] = -1;
		} else {
			g_visual_squares_tex[i] = (
						bi == 2 ? g_visual_square_tex_house1[i] : (
						bi == 3 ? g_visual_square_tex_house2[i] : (
						bi == 4 ? g_visual_square_tex_house3[i] : (
						bi == 5 ? g_visual_square_tex_house4[i] : (
						bi == 6 ? g_visual_square_tex_water_grass[i] : (
						bi == 7 ? g_visual_square_tex_water_grass[i] : (
						bi == 8 ? g_visual_square_tex_signpost[i] : (
						bi == 9 ? g_visual_square_tex_inn[i] : (
						bi == 10 ? g_visual_square_tex_merchant[i] : (
						bi == 1 ? g_visual_square_tex_house3[i] : -1))))))))));
		}
	}
}

/**
 * \brief   draws water and grass textures
 */
void town_water_and_grass(void)
{
	dsa_trace_enter(528, "seg066:town_water_and_grass");
	signed int i;
	signed int nvf_no;
	signed int x;
	signed int y;
	signed char c1;
	signed char bi;
	unsigned char c2;
	int16_t *ptr;

	for (i = 0; i < 29; i++) {

		c1 = g_visual_square_draw_order[i];
		c2 = g_visual_square_vals[c1];

		if (c2 != 0) {

			bi = get_town_tile_type(c2);

			if (bi == 6 || bi == 7) {

				/* water or grass */
				ptr = (int16_t*)&g_visual_square_offsets_grass[c1];

				x = ptr[0];
				y = ptr[1];

				c1 = g_visual_squares_tex[c1];

				if (c1 != -1) {

					ptr = (int16_t*)&g_tex_descr_table[c1 - 1][0];

					if ((nvf_no = ptr[2]) != -1) {

						if (bi == 7) {
							nvf_no += 15;
						}

						load_town_texture(x + ptr[0], y + ptr[1], nvf_no, 184);
					}
				}
			}
		}
	}
}

/**
 * \brief   draws building textures
 */
void town_building_textures(void)
{
	dsa_trace_enter(529, "seg066:town_building_textures");
	signed int nvf_no;
	signed int i;
	signed int x;
	signed int y;
	signed int tex_set;
#if FIX_0439
	signed int tex_mark;
#endif
	signed char c1;
	signed char bi;
	unsigned char c2;
	int16_t *ptr;

	for (i = 0; i < 29; i++) {

		c1 = g_visual_square_draw_order[i];
		c2 = g_visual_square_vals[c1];

		if (c2 != 0) {

			bi = get_town_tile_type(c2);

			if (bi != TOWN_TILE_GRASS && bi != TOWN_TILE_WATER) {

				ptr = (int16_t*)&g_visual_square_offsets_std[c1];

				if (bi == TOWN_TILE_SIGNPOST) {
					ptr = (int16_t*)&g_visual_square_offsets_sign[c1];
				} else if (bi == TOWN_TILE_INN_OR_TAVERN || bi == TOWN_TILE_MERCHANT) {
					ptr = (int16_t*)&g_visual_square_offsets_inn[c1];
				}

				x = ptr[0];
				y = ptr[1];

				c1 = g_visual_squares_tex[c1];

				if (c1 != -1) {

					ptr = (int16_t*)&g_tex_descr_table[c1 - 1][0];

					tex_set =	bi == TOWN_TILE_HOUSE_1 ? 186 : (
						bi == TOWN_TILE_HOUSE_2 ? 187 : (
						bi == TOWN_TILE_HOUSE_3 ? 188 : (
						bi == TOWN_TILE_HOUSE_4 ? 189 : (
						bi == TOWN_TILE_TEMPLE ? 188 : (
						bi == TOWN_TILE_INN_OR_TAVERN ? 232 : (
						bi == TOWN_TILE_MERCHANT ? 233 : 185))))));

					if ((nvf_no = ptr[2]) != -1) {

						if (g_entrance_angle == 2 && bi >= TOWN_TILE_TEMPLE && bi <= TOWN_TILE_HOUSE_4) {

							if (bi == TOWN_TILE_TEMPLE) {
								nvf_no -= 5;
								tex_set = 185;
							} else {
								nvf_no -= 10;
							}
						}

						if (bi == TOWN_TILE_INN_OR_TAVERN || bi == TOWN_TILE_MERCHANT) {
							load_special_textures(bi);
						}

						load_town_texture(x + ptr[0], y + ptr[1], nvf_no, tex_set);

						if (bi == TOWN_TILE_INN_OR_TAVERN || bi == TOWN_TILE_MERCHANT) {
							call_load_buffer();
						}
					}

					if ((nvf_no = ptr[5]) != -1) {

						if (bi == TOWN_TILE_TEMPLE) {
							tex_set = 188;
						}

#if FIX_0439
						tex_mark = tex_set;
#endif
						if (g_entrance_angle == 1 && !(nvf_no & 0x8000) &&
							bi >= TOWN_TILE_TEMPLE && bi <= TOWN_TILE_HOUSE_4)
						{
							nvf_no -= 10;
#if FIX_0439
							/* Fix 439: Eingangsseite eines Tempels von der Seite: aus der Tempelfront erzeugen */
							if (bi == TOWN_TILE_TEMPLE) {
								tex_mark = 252;
							}
#endif

						} else if (g_entrance_angle == 3 && (nvf_no & 0x8000))
						{
							nvf_no = ((uint16_t)(nvf_no & 0x7fff) - 10) | 0x8000;
#if FIX_0439
							if (bi == TOWN_TILE_TEMPLE) {
								tex_mark = 252;
							}
#endif
						}

#if FIX_0439
						load_town_texture(x + ptr[3], y + ptr[4], nvf_no, tex_mark);
#else
						load_town_texture(x + ptr[3], y + ptr[4], nvf_no, tex_set);
#endif
					}

					if ((nvf_no = ptr[8]) != -1) {
						load_town_texture(x + ptr[6], y + ptr[7], nvf_no, tex_set);
					}
				}
			}
		}
	}
}

#if FIX_0438
/* Fix 438: eine Spalte einer Hauswand (Farbe 128 = durchsichtig) holen und ihren sichtbaren Bereich bestimmen */
static void fix_spalte(const uint8_t *p, const signed int w, const signed int h, const signed int x,
			uint8_t *c, signed int *t, signed int *b)
{
	dsa_trace_enter(530, "seg066:fix_spalte");
	signed int y;

	*t = -1;
	*b = -1;
	for (y = 0; y < h; y++) {
		c[y] = p[y * w + x];
		if (c[y] != 128) {
			if (*t == -1) {
				*t = y;
			}
			*b = y;
		}
	}
}

/* Fix 438: Spalte x neu fuellen: der sichtbare Bereich [t, b] bekommt den Inhalt der Quellspalte c ([ct, cb])
 * hoch- bzw. heruntergerechnet */
static void fix_spalte_setzen(uint8_t *p, const signed int w, const signed int h, const signed int x,
			const signed int t, const signed int b, const uint8_t *c, const signed int ct, const signed int cb)
{
	dsa_trace_enter(531, "seg066:fix_spalte_setzen");
	signed int y;

	for (y = 0; y < h; y++) {
		if ((t == -1) || (ct == -1) || (y < t) || (y > b)) {
			p[y * w + x] = 128;
		} else if (b == t) {
			p[y * w + x] = c[ct];
		} else {
			p[y * w + x] = c[ct + ((y - t) * (cb - ct) + (b - t) / 2) / (b - t)];
		}
	}
}

/* Fix 438: Seitenwand in richtiger Reihenfolge. Attic hat jede Seitenwand nur einmal gezeichnet, und zwar mit
 * Blickrichtung fuer die rechte Strassenseite; fuer die linke wird dasselbe Bild verwendet. Dort steht die Fassade
 * dadurch verkehrt herum (vor dem Haus: Fenster, Schornstein, Bootsrumpf; im Vorbeigehen links: Bootsrumpf,
 * Schornstein, Fenster). Abhilfe: die Spalten tauschen und jede auf die Hoehe des Trapezes an ihrer neuen Stelle
 * bringen. Die Wand behaelt ihre Perspektive (nah gross, fern klein), der Inhalt laeuft in der richtigen Richtung. */
static void fix_seite_umkehren(uint8_t *p, const signed int w, const signed int h)
{
	dsa_trace_enter(532, "seg066:fix_seite_umkehren");
	signed int d;
	signed int ta, ba, tb, bb;
	uint8_t a[136];
	uint8_t b[136];

	if (h > 136) {
		return;
	}
	for (d = 0; d < w / 2; d++) {
		fix_spalte(p, w, h, d, a, &ta, &ba);
		fix_spalte(p, w, h, w - 1 - d, b, &tb, &bb);
		fix_spalte_setzen(p, w, h, d, ta, ba, b, tb, bb);
		fix_spalte_setzen(p, w, h, w - 1 - d, tb, bb, a, ta, ba);
	}
}
#endif

#if FIX_0439
/* Fix 439: Seitenansicht der Tempelfront. Attic hat fuer Tempel nur die Frontansicht gezeichnet (TDIVERSE.NVF Bild 5,
 * Torbogen und Schild); von der Seite zeigte das Spiel stattdessen die Fachwerkwand von Haustyp 3. Jetzt wird die
 * Seitenwand aus der Tempelfront erzeugt: die Umrisse (Trapez) liefert die Fachwerkwand, die Pixel kommen spaltenweise
 * aus der Tempelfront. Links nach rechts laeuft die Fassade wie vor dem Tempel. Bild 4 und 8 sind die Wand direkt
 * neben der Gruppe, sie zeigen nur eine Haelfte der Fassade (links die hintere, rechts gespiegelt die vordere). */
static void fix_tempelseite(uint8_t *p, const signed int w, const signed int h, const signed int nvf_no,
				const signed int direction)
{
	dsa_trace_enter(533, "seg066:fix_tempelseite");
	struct nvf_extract_desc nvf;
	signed int fw, fh;
	signed int x, y, fx, fy, t, b, ft, fb;
	uint8_t *q;

	q = g_renderbuf_ptr + 36000;
	nvf.dst = q;
	nvf.src = g_town_tex[1];
	nvf.image_num = 5;
	nvf.compression_type = 3;
	nvf.width = &fw;
	nvf.height = &fh;
	process_nvf_extraction(&nvf);

	if ((w < 2) || (fw < 2)) {
		return;
	}
	for (x = 0; x < w; x++) {
		if ((nvf_no % 10 == 4) || (nvf_no % 10 == 8)) {
			fx = (direction ? 0 : fw / 2) + x * (fw / 2) / (w - 1);
		} else {
			fx = x * (fw - 1) / (w - 1);
		}
		if (fx > fw - 1) {
			fx = fw - 1;
		}
		/* Umriss der Fachwerkwand in dieser Spalte und Hoehe der Tempelfront in der Quellspalte */
		for (t = 0; (t < h) && (p[t * w + x] == 128); t++);
		for (b = h - 1; (b >= 0) && (p[b * w + x] == 128); b--);
		for (ft = 0; (ft < fh) && (q[ft * fw + fx] == 128); ft++);
		for (fb = fh - 1; (fb >= 0) && (q[fb * fw + fx] == 128); fb--);
		for (y = 0; y < h; y++) {
			if ((t > b) || (ft > fb) || (y < t) || (y > b)) {
				p[y * w + x] = 128;
			} else {
				fy = (b == t) ? ft : ft + ((y - t) * (fb - ft) + (b - t) / 2) / (b - t);
				p[y * w + x] = q[fy * fw + fx];
			}
		}
	}
}
#endif

/**
 * \brief   extract a town texture and copy it into the street view (208 x 135)
 *
 * \param   x, y        position in the view
 * \param   nvf_no      image number, bit 15 = mirrored
 * \param   tex_set     texture set: 184 + index into g_town_tex (185 = TDIVERSE, 186..189 = houses),
 *                      232/233 = special textures of inn/merchant in g_buffer7_ptr
 */
void load_town_texture(signed int x, signed int y, signed int nvf_no, signed int tex_set)
{
	dsa_trace_enter(534, "seg066:load_town_texture");
	signed int width;
	signed int height;
	signed int copy_width;
	signed int copy_height;
	signed int direction;
	uint8_t *src;
	uint8_t *dst;
	struct nvf_extract_desc nvf;
#if FIX_0439
	signed int tempel = 0;

	/* Fix 439: 252 = Seitenwand an der Eingangsseite eines Tempels (Umriss aus Haustyp 3, siehe fix_tempelseite) */
	if (tex_set == 252) {
		tempel = 1;
		tex_set = 188;
	}
#endif

	direction = (nvf_no & 0x8000 ? 1: 0);
	nvf_no &= 0x3fff;

	tex_set -= 184;

	nvf.dst = src = g_renderbuf_ptr + 30000;

	/*
	 * the following line accesses memory outside of the
	 * texture array if tex_set is 48 or 49!?
	 * Yes, but only reads a pointer, which is replaced in the next line (harmless).
	 */
#if defined(__BORLANDC__)
	nvf.src = g_town_tex[tex_set];

	if (tex_set == 48 || tex_set == 49) {
		nvf.src = (uint8_t*)g_buffer7_ptr;
	}
#else
	if (tex_set == 48 || tex_set == 49) {
		nvf.src = (uint8_t*)g_buffer7_ptr;
	} else if ((0 <= tex_set) && (tex_set <= 5)) {
		nvf.src = g_town_tex[tex_set];
	} else {
		nvf.src = g_town_tex[0];
	}
#endif

	nvf.image_num = nvf_no;
	nvf.compression_type = (direction == 0 ? 3 : 5);
	nvf.width = &width;
	nvf.height = &height;
	process_nvf_extraction(&nvf);

	/* Original-Bug 438: die Seitenwaende der Haeuser (Bilder 4..9 und 14..19) stehen auf der linken Strassenseite
	 * verkehrt herum (siehe fix_seite_umkehren). Gemeldet von MooMoo (Crystals-Forum). */
#if FIX_0439
	/* Kein "else" vor dem Block von Fix 438: ist Fix 438 abgeschaltet (1.5l), haengte sich das else sonst an
	 * "copy_width = width;", bei Tempelseiten blieb die Breite ungesetzt (mehrere Tempelbilder nebeneinander,
	 * gemeldet von Andrean, Crystals-Forum; behoben in 1.5m). */
	if (tempel) {
		fix_tempelseite(src, width, height, nvf_no, direction);
	}
#endif
#if FIX_0438
	/* betroffen sind die weiter entfernten Seitenwaende 5, 6, 7 und 9 (bzw. 15, 16, 17, 19) */
	if (
#if FIX_0439
		!tempel &&
#endif
		!direction && (tex_set >= 2) && (tex_set <= 5) &&
		((nvf_no % 10 == 5) || (nvf_no % 10 == 6) || (nvf_no % 10 == 7) || (nvf_no % 10 == 9)
#if FIX_0443
		/* Fix 443: auch die Wand direkt neben der Gruppe (4 und 8 bzw. 14 und 18) steht links verkehrt herum.
		 * Haus 1: vorbeigehend kommt erst das Bootsgeruest, dann der Schornstein; das Spiel zeigte links den
		 * Schornstein vorn und das Geruest dahinter (gemeldet von MooMoo, Crystals-Forum). */
		|| (nvf_no % 10 == 4) || (nvf_no % 10 == 8)
#endif
		)) {
		fix_seite_umkehren(src, width, height);
	}
#endif

	copy_width = width;
	copy_height = height;

	if (x < 0) {
		if (x + copy_width > 0) {
			copy_width += x;
			src += __abs__(x);
			x = 0;
		}
	}

	if (y < 0) {
		if (y + copy_height > 0) {
			/* Original-Bug? should be copy_height += y (like copy_width += x); with y < 0
			 * this copies |y| rows too many. Probably never reached with the given tables. */
#if FIX_0281
			/* Fix 281: Anschnitt oben verkleinert die Hoehe */
			copy_height += y;
#else
			copy_height -= y;
#endif
			src += __abs__(y) * width;
			y = 0;
		}
	}

	if ((x < 208) && (y < 135) && (x >= 0) && (y >= 0)) {

		if (x + copy_width > 208) {
			copy_width = 208 - x;
		}

		if (y + copy_height > 135) {
			copy_height = 135 - y;
		}

		dst = ((uint8_t*)g_renderbuf_ptr) + y * 208 + x;

		copy_solid(dst, src, copy_width, copy_height, 208, width, tex_set == 0 ? 0 : 128);
	}
}

/**
 * \brief   redraw the view and remember position and direction
 */
void town_direction_change(void)
{
	dsa_trace_enter(535, "seg066:town_direction_change");
	disable_ani();
	town_update_view();
	g_town_refresh_x_target = gs_x;
	g_town_refresh_y_target = gs_y;
	g_town_refresh_direction = gs_viewdir;
}

/**
 * \brief   menu, movement and events in a town
 *
 * \return              always 0
 */
signed int town_step(void)
{
	dsa_trace_enter(536, "seg066:town_step");
	signed int i;
	signed int bi;
	signed int options;
	signed int icon1_bak;

	g_new_menu_icons[0] = MENU_ICON_SPLIT_GROUP;
	icon1_bak = g_new_menu_icons[1];
#if FIX_0451
	/* Fix 451: nach einem Ortswechsel (Seereise, Landreise, Gebaeude verlassen) steht die Gruppe auf demselben
	 * Feld wie gs_x_bak, das Symbol "Gruppen vereinen" wuerde den alten Stand behalten: hier neu bestimmen */
	if (g_request_refresh != 0) {
		g_can_merge_group = (signed char)can_merge_group();
	}
#endif
	g_new_menu_icons[1] = (g_can_merge_group == -1 ? MENU_ICON_MERGE_GROUP_GRAYED : MENU_ICON_MERGE_GROUP);

	if (g_new_menu_icons[1] != icon1_bak) {
		g_redraw_menuicons = 1;
	}

	g_new_menu_icons[2] = MENU_ICON_SWITCH_GROUP;
	g_new_menu_icons[3] = MENU_ICON_INFO;
	g_new_menu_icons[4] = MENU_ICON_MAP;
	g_new_menu_icons[5] = MENU_ICON_MAGIC;
	g_new_menu_icons[6] = MENU_ICON_CAMP;

	if (g_request_refresh != 0) {

		draw_main_screen();
		GUI_print_loc_line(get_tx(0)); /* Stadt-LTX[0]: Ortsname */

		g_request_refresh = g_redraw_menuicons = 0;
		g_town_refresh_x_target = -1;
	}

	if (g_redraw_menuicons && (g_pp20_index == ARCHIVE_FILE_PLAYM_UK)) {
		draw_icons();
		g_redraw_menuicons = 0;
	}

	/* check if position or direction has changed */
	if (gs_viewdir != g_town_refresh_direction ||
		gs_x != g_town_refresh_x_target ||
		gs_y != g_town_refresh_y_target)
	{
		town_direction_change();
	}
#if FIX_HIMMEL
	/* lebendiger Himmel: alle 36 Ticks neu zeichnen, wenn die Strassenansicht frei zu sehen ist */
	else if (g_always_zero2 && (g_always_zero1 != (signed int)(g_timer_tick_counter / 36)) && !gs_town_loc_type && !gs_show_travel_map &&
		!g_event_ani_busy && !g_special_screen && (g_pp20_index == ARCHIVE_FILE_PLAYM_UK))
	{
		himmel_auffrischen();
	}
#endif

	if ((gs_x != gs_x_bak) || (gs_y != gs_y_bak))
	{
		g_can_merge_group = can_merge_group();
		set_automap_tiles(gs_x, gs_y);
	}

	gs_x_bak = gs_x;
	gs_y_bak = gs_y;

	handle_movement_input();

	if (g_mouse_rightclick_event || g_action_id == KEY_SCAN_CODE_PAGE_UP) {

		for (i = options = 0; i < 9; i++) {
			if (g_new_menu_icons[i] != MENU_ICON_NONE) {
				options++;
			}
		}

		i = GUI_radio(get_ttx(570), (signed char)options, /* "STADT OPTIONEN" */
				get_ttx(535), get_ttx(536), get_ttx(537), /* "GRUPPE TEILEN" / "GRUPPEN VEREINEN" / "NÄCHSTE GRUPPE" */
				get_ttx(538), get_ttx(539), get_ttx(213), /* "SPIELSTAND" / "KARTE" / "ZAUBER SPRECHEN" */
				get_ttx(306), get_ttx(569)) - 1; /* "LAGER" / "MARKT BESUCHEN" */

		if (i != -2) {
			g_action_id = i + ACTION_ID_ICON_1;
		}
	}

	i = 0;

	if (g_action_id == ACTION_ID_ICON_1) {

		GRP_split();
		g_can_merge_group = can_merge_group();

	} else if (g_action_id == ACTION_ID_ICON_2) {

		GRP_merge();
		g_can_merge_group = -1;

	} else if (g_action_id == ACTION_ID_ICON_3) {

		GRP_switch_to_next(0);
		i = 1;

	} else if (g_action_id == ACTION_ID_ICON_4) {

		game_options();

	} else if (g_action_id == ACTION_ID_ICON_5) {

		show_automap();

	} else if (g_action_id == ACTION_ID_ICON_6) {

		select_magic_user();

	} else if (g_action_id == ACTION_ID_ICON_7) {

		gs_town_loc_type = LOCTYPE_AREA_CAMP;
		g_area_camp_area_type = AREA_TYPE_TOWN; /* AREA_CAMP takes place in a town */
		i = 1;

	} else if (g_action_id == ACTION_ID_ICON_8 && g_new_menu_icons[7] != MENU_ICON_NONE) {

		gs_town_loc_type = LOCTYPE_MARKET;
		i = 1;

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_LEFT) {

		update_direction(3);

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_RIGHT) {

		update_direction(1);

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_UP) {

		bi = get_town_tile_type(g_steptarget_front);

		if (!bi || bi == 7 || bi == 8) {
			town_do_step(1);
		} else if (bi >= 1 && bi <= 5 && g_entrance_angle == 2) {
			town_do_step(1);
		} else {
			no_way();
		}

	} else if (g_action_id == KEY_SCAN_CODE_ARROW_DOWN) {

		bi = get_town_tile_type(g_steptarget_back);

		if (!bi || bi == 7 || bi == 8) {
			town_do_step(-1);
		} else {
			no_way();
		}
	}

	if ((gs_town_id != TOWN_ID_NONE) && (g_town_loaded_town_id != -1)) {

		if (!i) {
			options = enter_location(gs_town_id);
		}

#if DSA_LUA
		if (((gs_y != gs_y_bak) || (gs_x != gs_x_bak)) && (gs_town_loc_type == LOCTYPE_NONE)) {
			dsa_lua_stadt_schritt();
		}
#endif

		/* random city event? */
		/* check if the party has moved to another square */
		if (((gs_y != gs_y_bak) || (gs_x != gs_x_bak)) &&

			/* only in big town */
			(gs_town_id == TOWN_ID_THORWAL || gs_town_id == TOWN_ID_PREM ||
			gs_town_id == TOWN_ID_PHEXCAER || gs_town_id == TOWN_ID_OBERORKEN))
		{

#if FIX_TESTCHANCEN
			/* TESTFASSUNG: je Schritt etwa 1:9 Strassenhaendler (Stadtereignis 6, Nr. 65/332) und 1:9 Taschendieb
			 * (Stadtereignis 1, Nr. 64), danach wie im Spiel. Ablauf ueber city_event_switch() (laedt STRASSE.LTX;
			 * bis 1.5p rief die Testfassung city_event_6() direkt auf, ohne STRASSE.LTX -> falsche Texte). */
			if (((bi = random_schick(9)) <= 2) && (gs_day_timer > HOURS(8)) && (gs_day_timer < HOURS(20)))
			{
				city_event_switch(bi == 1 ? 6 : 1);
			} else
#endif
		       	/* 1% chance only between 8:00 and 20:00 o'clock */
			if ((random_schick(100) <= 1) && (gs_day_timer > HOURS(8)) && (gs_day_timer < HOURS(20)))
			{
#if FIX_TESTCHANCEN
				city_event_switch(0);
#else
				city_event_switch();
#endif
			}
		}

		if (g_location_market_flag && g_new_menu_icons[7] != MENU_ICON_MARKET) {

			if (((i = g_market_descr_table[gs_town_typeindex].market_day) == -1 || gs_day_of_week == i) &&
				gs_day_timer >= HOURS(6) && gs_day_timer <= HOURS(16))
			{
				g_new_menu_icons[7] = MENU_ICON_MARKET;
				draw_icons();
			}

		} else if (!g_location_market_flag && (g_new_menu_icons[7] == MENU_ICON_MARKET)) {

			g_new_menu_icons[7] = MENU_ICON_NONE;
			draw_icons();
		}
	}

	return 0;
}

/*
 * \brief execute a step if possible
 * \param[in] forward {1 = forward, -1 = backward}
 */
void town_do_step(const signed int forward)
{
	dsa_trace_enter(537, "seg066:town_do_step");
	signed int viewdir;

	timewarp(MINUTES(2));

	viewdir = gs_viewdir;

	if (forward == 1) {

		if (!viewdir) { // viewdir == NORTH
			gs_y--;
		} else if (viewdir == EAST) {
			gs_x++;
		} else if (viewdir == SOUTH) {
			gs_y++;
		} else { // viewdir == WEST
			gs_x--;
		}

	} else {

		if (!viewdir) { // viewdir == NORTH
			gs_y++;
		} else if (viewdir == EAST) {
			gs_x--;
		} else if (viewdir == SOUTH) {
			gs_y--;
		} else { // viewdir == WEST
			gs_x++;
		}
	}

	if (gs_x < 0) {

		gs_x = 0;
		no_way();

	} else if ((g_map_size_x - 1) < gs_x) {

		gs_x = g_map_size_x - 1;
		no_way();
	}

	if (gs_y < 0) {

		gs_y = 0;
		no_way();

	} else if (gs_y > 15) {

		gs_y = 15;
		no_way();
	}
}

#if FIX_DREHEN && defined(__BORLANDC__)
/* Zusatzfunktion FIX_DREHEN: fluessiger Schwenk bei 90-Grad-Drehung in der Stadt.
 * Alte Ansicht (aus dem VGA-Speicher, ohne Verzierung >= 0xc8) in g_renderbuf_ptr + 30000 und neue Ansicht in
 * g_renderbuf_ptr schieben sich weich anfahrend und abbremsend durch das Ansichtsfenster; Rahmen, Verzierung und
 * Kompass (>= 0xc8) bleiben fest stehen. Vorgabe an, abschaltbar ueber DREHEN.AUS im Spielordner. */
static void drehen_stadt(void)
{
	signed int mod;
	signed int fd;
	signed int r;
	signed int c;
	signed int last;
	signed int first;
	signed int k;
	signed int s;
	uint8_t *alt;
	uint8_t *row;
	struct struct_rect rect_bak;
	char name[12];

	if (!g_viewdir_flag_bogus) {
		return;
	}
	g_viewdir_flag_bogus = 0;

	if (g_fading_state || (gs_x != g_town_refresh_x_target) || (gs_y != g_town_refresh_y_target)) {
		return;
	}
	mod = (gs_viewdir - g_town_refresh_direction) & 3;
	if ((mod != 1) && (mod != 3)) {
		return;
	}

	name[0] = 'D'; name[1] = 'R'; name[2] = 'E'; name[3] = 'H'; name[4] = 'E'; name[5] = 'N';
	name[6] = '.'; name[7] = 'A'; name[8] = 'U'; name[9] = 'S'; name[10] = '\0';
	if ((fd = open(name, O_BINARY | O_RDONLY)) != -1) {
		close(fd);
		return;
	}

	alt = (uint8_t*)g_renderbuf_ptr + 30000;
	g_pic_copy.src = alt;
	do_save_rect();
#if FIX_ZEIGER && defined(__BORLANDC__)
	if (!g_mouse_locked && !g_mouse_refresh_flag) {
		r = g_mouse_posx_bak - g_mouse_pointer_offsetx_bak;
		c = g_mouse_posy_bak - g_mouse_pointer_offsety_bak;
		for (first = 0; first < 16; first++) {
			s = c + first - g_ani_posy;
			if ((s >= 0) && (s < 135)) {
				for (last = 0; last < 16; last++) {
					k = r + last - g_ani_posx;
					if ((k >= 0) && (k < 208)) {
						alt[s * 208 + k] = g_mouse_bg_bak[first * 16 + last];
					}
				}
			}
		}
	}
#endif

	row = alt;
	for (r = 0; r < 135; r++, row += 208) {
		last = -1;
		first = -1;
		for (c = 0; c < 208; c++) {
			if (row[c] < 0xc8) {
				last = row[c];
				if (first < 0) {
					first = c;
				}
			} else if (last >= 0) {
				row[c] = (uint8_t)last;
			}
		}
		if (first > 0) {
			last = row[first];
			for (c = 0; c < first; c++) {
				row[c] = (uint8_t)last;
			}
		}
	}

	rect_bak = g_pic_copy_rect;
	g_pic_copy_rect.y1 = g_ani_posy;
	g_pic_copy_rect.x1 = g_ani_posx;
	g_pic_copy_rect.y2 = g_ani_posy + 134;
	g_pic_copy_rect.x2 = g_ani_posx + 207;

	for (k = 1; k < 10; k++) {
		s = (signed int)(((int32_t)(k * k * (15 - k)) * 52 + 62) / 125);

		if (mod == 1) {
			g_pic_copy.x1 = g_ani_posx - s;
			g_pic_copy.x2 = g_ani_posx + 207 - s;
			g_pic_copy.src = alt;
			do_pic_copy(1);

			g_pic_copy.x1 = g_ani_posx + 208 - s;
			g_pic_copy.x2 = g_ani_posx + 415 - s;
			g_pic_copy.src = g_renderbuf_ptr;
			do_pic_copy(1);
		} else {
			g_pic_copy.x1 = g_ani_posx - 208 + s;
			g_pic_copy.x2 = g_ani_posx - 1 + s;
			g_pic_copy.src = g_renderbuf_ptr;
			do_pic_copy(1);

			g_pic_copy.x1 = g_ani_posx + s;
			g_pic_copy.x2 = g_ani_posx + 207 + s;
			g_pic_copy.src = alt;
			do_pic_copy(1);
		}

		wait_for_vsync();
	}

	g_pic_copy_rect = rect_bak;
	g_pic_copy.x1 = g_ani_posx;
	g_pic_copy.x2 = g_ani_posx + 207;
	g_pic_copy.src = g_renderbuf_ptr;
}
#endif

/**
 * \brief   show the street view, fade in if requested and set the palettes
 */
void town_fade_and_colors(void)
{
	dsa_trace_enter(538, "seg066:town_fade_and_colors");
	signed int i;
	uint8_t *dst;
	uint8_t *pal_ptr;

	if (g_fading_state == 2) {

		fade_into();
		g_fading_state = 1;

	}

	if (g_fading_state == 3) {

		set_palette(g_palette_allblack2, 0x00, 0x20);
		set_palette(g_palette_allblack2, 0x80, 0x20);
		set_palette(g_palette_allblack2, 0xa0, 0x20);

		g_fading_state = 1;
	}

	draw_compass();

	g_pic_copy.x1 = g_ani_posx;
	g_pic_copy.y1 = g_ani_posy;
	g_pic_copy.x2 = g_ani_posx + 207;
	g_pic_copy.y2 = g_ani_posy + 134;
	g_pic_copy.src = g_renderbuf_ptr;

	g_special_screen = 0;

#if FIX_ZEIGER && defined(__BORLANDC__)
	wait_for_vsync();
#if FIX_DREHEN && defined(__BORLANDC__)
	drehen_stadt();
#endif
	do_pic_copy(1);
#elif FIX_HIMMEL
	/* weniger Flackern des Mauszeigers bei Schritten und Drehungen: erst auf den Bildstrahl warten, dann ausblenden,
	 * und nur, wenn der Zeiger ueber der Ansicht steht */
	wait_for_vsync();
	i = (g_mouse_posx >= g_ani_posx - 16) && (g_mouse_posx <= g_ani_posx + 207 + 16) &&
		(g_mouse_posy >= g_ani_posy - 16) && (g_mouse_posy <= g_ani_posy + 134 + 16);
	if (i) call_mouse_bg();

#if FIX_DREHEN && defined(__BORLANDC__)
	drehen_stadt();
#endif
	do_pic_copy(1);

	if (i) call_mouse();
#else
	call_mouse_bg();
	wait_for_vsync();

#if FIX_DREHEN && defined(__BORLANDC__)
	drehen_stadt();
#endif
	do_pic_copy(1);

	call_mouse();
#endif

	if (g_fading_state != 0) {

		dst = ((uint8_t*)g_renderbuf_ptr) + 500;
		pal_ptr = g_renderbuf_ptr;

#if defined(__BORLANDC__)
		/* 0x120 = gs_palette_floor, gs_palette_buildings and gs_palette_sky, which lie one after another */
		memset(g_renderbuf_ptr, 0, 0x120);
		memcpy(dst, gs_palette_floor, 0x120);
#else
		memset(g_renderbuf_ptr, 0, 3 * 0x60);
		memcpy(dst, gs_palette_floor, 3 * 0x20);
		memcpy(dst + 3 * 0x20, gs_palette_buildings, 3 * 0x20);
		memcpy(dst + 3 * 0x40, gs_palette_sky, 3 * 0x20);
#endif

		for (i = 0; i < 64; i += 2) {

			pal_fade_in((int8_t*)pal_ptr, (int8_t*)dst, i, 0x60);
			pal_fade_in((int8_t*)pal_ptr, (int8_t*)dst, i + 1, 0x60);

			wait_for_vsync();

			set_palette(pal_ptr, 0x00, 0x20);
			set_palette(pal_ptr + 0x60, 0x80, 0x40);
		}

		g_fading_state = 0;

	} else {

		wait_for_vsync();

		set_palette(gs_palette_floor, 0x00, 0x20);
#if defined(__BORLANDC__)
		set_palette(gs_palette_buildings, 0x80, 0x40);
#else
		set_palette(gs_palette_buildings, 0x80, 0x20);
		set_palette(gs_palette_sky, 0x80 + 0x20, 0x20);
#endif
	}
}

/**
 * \brief   count the four kinds of houses on the town map; the rarest kind is set to 0
 *          and its textures are not loaded (seg028)
 */
void town_update_house_count(void)
{
	dsa_trace_enter(539, "seg066:town_update_house_count");
	signed int l_si;
	signed int i;
	uint8_t *map_ptr = g_dng_map;

	g_town_house_count[0] = g_town_house_count[1]
				= g_town_house_count[2] = g_town_house_count[3] = 0;

	for (i = 0; g_map_size_x * 16 > i; i++) {

		l_si = get_town_tile_type(map_ptr[i]);

		/* count number of houses of certain kind */
		if (l_si == 2) {
			g_town_house_count[0]++;
		} else if (l_si == 3) {
			g_town_house_count[1]++;
		} else if ((l_si == 4) || (l_si == 1)) {
			g_town_house_count[2]++;
		} else if (l_si == 5) {
			g_town_house_count[3]++;
		}
	}

	i = 5;
	l_si = 2000;

	/* find house with lowest count on current map */
	if (g_town_house_count[0] < l_si) {
		l_si = g_town_house_count[(i = 0)];
	}

	if (g_town_house_count[1] < l_si) {
		l_si = g_town_house_count[(i = 1)];
	}

	if (g_town_house_count[2] < l_si) {
		l_si = g_town_house_count[(i = 2)];
	}

	if (g_town_house_count[3] < l_si) {
		l_si = g_town_house_count[(i = 3)];
	}

	/* the kind of house with lowest count is deactivated, i.e. it's texture is
	 * not loaded and replaced by another texture in prepare_town_area */
	g_town_house_count[i] = 0;
}
