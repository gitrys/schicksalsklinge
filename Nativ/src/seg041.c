/*
 * seg041 - Kampf: Munition, Schaden, Kampfmeldungen
 *
 * Inhalt:    range_attack_check_ammo() prueft Munition und Wurfwaffen und verbraucht sie
 *            beim Angriff. FIG_get_hero_weapon_attack_damage() und
 *            FIG_get_enemy_attack_damage() berechnen den Trefferschaden (Fernkampfprobe
 *            nach Entfernung und Zielgroesse, KK-Zuschlag, Sonderwaffen, Waffengift,
 *            Ecliptifactus, Ruestung). FIG_damage_enemy() zieht LE ab und behandelt
 *            Sonderfaelle (Kultist F126_08, Orkchampion F144, Gorah F064). Dazu der Puffer
 *            fuer Kampfmeldungen und FIG_weapon_gfx_id_melee().
 * Aufrufer:  seg033, seg036, seg042, seg043; FIG_damage_enemy() und FIG_add_msg() auch aus
 *            seg098 und seg102 (Zauber), FIG_add_msg() aus seg002.
 * Daten:     Listen der stumpfen Waffen und Messer fuer die Waffengrafik.
 * Besonders: Angstgift auf der Waffe beim Angriff auf einen Helden schreibt ueber einen
 *            nicht gesetzten Zeiger (enemy_p). Bekannt (Bright-Eyes): Schleuder ohne
 *            Munition unbenutzbar, Speer als Wurfwaffe (Original-Bug 60). Beschreibungen
 *            der Parameter von range_attack_check_ammo() und FIG_damage_enemy() waren
 *            vertauscht.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg041.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "common.h"
#include "dsa_lua.h"

#include "seg002.h"
#include "seg007.h"
#include "seg038.h"
#include "seg039.h"
#include "seg041.h"
#include "seg097.h"
#include "seg103.h"
#include "seg105.h"
#include "seg106.h"

static const signed int g_FIG_weapon_gfx_id_melee_blunt_list[9] = {
	ITEM_ID_KNUEPPEL,
	ITEM_ID_MORGENSTERN,
	ITEM_ID_STREITKOLBEN,
	ITEM_ID_KAMPFSTAB,
	ITEM_ID_PEITSCHE,
	ITEM_ID_KRIEGSHAMMER,
	ITEM_ID_HEXENBESEN,
	ITEM_ID_ZAUBERSTAB,
	-1
}; // ds:0x615c, terminated with -1
 
static const signed int g_FIG_weapon_gfx_id_melee_knife_list[5] = {
	ITEM_ID_MESSER,
	ITEM_ID_DOLCH,
	ITEM_ID_VULKANGLASDOLCH,
	ITEM_ID_WOLFSMESSER,
	-1
}; // ds:0x616e, terminated with -1


/**
 * \brief   check if a range attack can be done
 *
 * \param   hero        the hero who attacks
 * \param   mode        0 = use up one unit of ammunition (or drop the thrown weapon),
 *                      1 = check only, show a message if there is no ammunition,
 *                      2 = check only, silently (former text had 1 and 2 swapped)
 * \return              0 = no ammo / 1 = have ammo
 */
signed int range_attack_check_ammo(struct struct_hero *hero, const signed int mode)
{
	dsa_trace_enter(380, "seg041:range_attack_check_ammo");
	signed int right_hand_item_id;
	signed int left_hand_item_id;
	signed int retval = 0;

	/* read the item ids from the hands */
	right_hand_item_id = hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;
	left_hand_item_id = hero->inventory[HERO_INVENTORY_SLOT_LEFT_HAND].item_id;

	switch (right_hand_item_id) {
#ifndef M302de_ORIGINAL_BUGFIX
	/* Original-Bug 60:
	 * Speer is a melee weapon. */
		case ITEM_ID_SPEER:
#endif
		case ITEM_ID_WURFBEIL:
		case ITEM_ID_WURFSTERN:
		case ITEM_ID_WURFAXT:
		case ITEM_ID_WURFMESSER:
		case ITEM_ID_SCHNEIDZAHN:
		case ITEM_ID_WURFDOLCH__MAGIC:
			{
				if (!mode) {

					if (g_fig_dropped_counter < 30) {
						/* potential Original-Bug: Only the item IDs are stored, but not the other item stats. Is this a problem?
						 * For example, magic_revealed for the ITEM_ID_WURFDOLCH__MAGIC might get lost.
						 * Moreover, it would be nice to store the owner, to give it back the hero who used the ranged weapon. */
						g_fig_dropped_weapons[g_fig_dropped_counter] = right_hand_item_id;
						g_fig_dropped_counter++;
					}

					drop_item(hero, HERO_INVENTORY_SLOT_RIGHT_HAND, 1);

					if (left_hand_item_id == right_hand_item_id) {
						move_item(HERO_INVENTORY_SLOT_RIGHT_HAND, HERO_INVENTORY_SLOT_LEFT_HAND, hero);
					}

				}
				retval = 1;
				break;
			}
		case ITEM_ID_KURZBOGEN:
		case ITEM_ID_LANGBOGEN:
			{
				if (left_hand_item_id != ITEM_ID_PFEIL) {
					if (mode != 2) {

						sprintf(g_dtp2, get_tx(8), hero->alias); /* "%s HAT KEINE PFEILE IN DER LINKEN HAND." */
						GUI_output(g_dtp2);
					}

				} else {
					if (!mode) {
						drop_item(hero, HERO_INVENTORY_SLOT_LEFT_HAND, 1);
					}
					retval = 1;
				}
				break;
			}
		case ITEM_ID_ARMBRUST:
			{
				if (left_hand_item_id != ITEM_ID_BOLZEN) {
					if (mode != 2) {

						sprintf(g_dtp2, get_tx(9), hero->alias); /* "%s HAT KEINE BOLZEN IN DER LINKEN HAND." */
						GUI_output(g_dtp2);
					}
				} else {
					if (!mode) {
						drop_item(hero, HERO_INVENTORY_SLOT_LEFT_HAND, 1);
					}
					retval = 1;
				}
				break;
			}
		case ITEM_ID_SCHLEUDER:
			{
#ifndef M302de_FEATURE_MOD
				/* sling does not work in the original game.
				 * there is no object with the id 999 */
				/* REMARK: That's true for technical reasons!
				 * The maximum value of an unsigned char is 255/0xff */
				if (left_hand_item_id != 999) {
					if (mode != 2) {

						sprintf(g_dtp2, get_tx(10), hero->alias); /* "%s HAT KEINE STEINE IN DER LINKEN HAND." */
						GUI_output(g_dtp2);
					}
				} else {
					if (!mode) {
						drop_item(hero, HERO_INVENTORY_SLOT_LEFT_HAND, 1);
					}
					retval = 1;
				}
#else
				/* Feature mod 3:
				 * Make the sling item usable, based on the following decisions:
				 * * No ammunition is needed (rationale: stones don't exist in the original game and are ubiquitos)
				 * * left hand may hold an item (like a shield) (rationale: https://de.wikipedia.org/wiki/Datei:Liber.jpg)
				 */
				retval = 1;
#endif
				break;
			}
	}
	return retval;
}

/**
 * \brief   shows a message box if the string is not empty
 */
void FIG_output(char *str)
{
	dsa_trace_enter(381, "seg041:FIG_output");
	if (*str != 0) {
		GUI_output(str);
	}
}

/**
 * \brief   clears the fight messages buffer
 */
void FIG_clear_msgs(void)
{
	dsa_trace_enter(382, "seg041:FIG_clear_msgs");
	memset(g_fig_msg_data, 0 , 20);
	g_fig_msg_counter = 0;
}

/**
 * \brief   adds a fight message (at most 5, the last one gets overwritten)
 *
 * \param   f_action    type of the message (e.g. 8 = hero loses LE, 11 = enemy loses LE)
 * \param   damage      damage points
 */
void FIG_add_msg(const signed int f_action, const signed int damage)
{
	dsa_trace_enter(383, "seg041:FIG_add_msg");
	g_fig_msg_data[g_fig_msg_counter].f_action = f_action;
	g_fig_msg_data[g_fig_msg_counter].damage = damage;
	if (g_fig_msg_counter < 4) {
		g_fig_msg_counter++;
	}
}

/**
 * \brief   damages an enemy
 *
 *          This function has some tweaks, dependent on the fight number.
 *
 * \param   enemy       pointer to the enemy
 * \param   damage      the damage
 * \param   preserve_renegade  impact on 'renegade' flag. 0: reset 'renegade' to 0 (enemy will be hostile again).
 *                             != 0: not affected (former text had it the wrong way round)
 */
void FIG_damage_enemy(struct enemy_sheet *enemy, signed int damage, const signed int preserve_renegade)
{
	dsa_trace_enter(384, "seg041:FIG_damage_enemy");
	signed int i;

#if DSA_LUA
	if (damage > 0) {
		damage = dsa_lua_gegner_schaden(enemy->monster_id, damage);
	}
#endif

	/* subtract the damage from the enemies LE */
	enemy->le -= damage;

	/* are the enemies LE lower than 0 */
	if (enemy->le <= 0) {

		enemy->flags.dead = 1;
		enemy->le = 0;

		if ((g_current_fight_id == FIGHT_ID_F126_08) && (enemy->monster_id == MONSTER_ID_KULTIST__LVL_4)) {

			/* slaying a special cultist */
			/* set a flag in the status area */
			gs_dng09_cultist_flag = 0;

		} else if ((g_current_fight_id == FIGHT_ID_F144) && (enemy->monster_id == MONSTER_ID_ORKCHAMPION) && !g_finalfight_tumult) {

			/* slaying the orc champion, ends the fight */
			g_in_fight = 0;

		} else if ((g_current_fight_id == FIGHT_ID_F064) && (enemy->monster_id == MONSTER_ID_GORAH)) {

			/* slaying Gorah makes everyone flee except Heshthot */
			for (i = 0; i < 20; i++) {
				if (g_enemy_sheets[i].actor_sprite_id != ACTOR_SPRITE_ID_HESHTHOT) {
					g_enemy_sheets[i].flags.scared = 1;
				}
			}
		}
	}

	if (!preserve_renegade)
		enemy->flags.renegade = 0;
}

/**
 * \brief   calculates the damage of a hit by a hero (melee or ranged; for ranged weapons
 *          the talent test is done here, on failure the damage is 0)
 *
 * \param   hero        the attacking hero
 * \param   target      the attacked hero, or the attacked enemy (cast to struct struct_hero*)
 * \param	attack_hero	0 = the attacked one is a foe; 1 = the attacked one is a hero
 * \return              damage points (at most LE + 1 of the target)
 */
#if FIX_PROBENLOG
/* Probenlog: Gegner-Schadensformel (dice_template, seg007) zerlegen: Anzahl, Seiten, Konstante, Wurf ohne Konstante */
static void fix_plog_dice(signed int *w, const unsigned int val, const signed int sum)
{
	dsa_trace_enter(385, "seg041:fix_plog_dice");
	signed int i;

	w[0] = (val >> 12) & 0x0f;
	i = (val >> 8) & 0x0f;
	w[1] = (i == 1) ? 6 : ((i == 2) ? 20 : ((i == 3) ? 3 : 4));
	w[2] = (signed char)val;
	w[3] = sum - w[2];
}
#endif

#if FIX_0463
/**
 * \brief   puts the replacement of a used up kukris weapon into the empty right hand
 *
 * \param   hero        pointer to the hero
 * \param   item_id     ITEM_ID_DOLCH or ITEM_ID_MENGBILAR
 */
static void fix_equip_replacement(struct struct_hero *hero, const signed int item_id)
{
	dsa_trace_enter(1206, "seg041:fix_equip_replacement");
	if (hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id == ITEM_ID_NONE) {

		/* Fix 463: Direkt in die leere Hand, auch wenn bereits ein zweites Exemplar im Gepaeck liegt. */
		hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id = item_id;
		hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].bf = g_weapon_stats_table[g_itemsdat[item_id].item_type_stats_id].bf;
		hero->num_filled_inv_slots++;
		hero->load += g_itemsdat[item_id].weight;
		add_equip_boni(hero, hero, item_id, HERO_INVENTORY_SLOT_RIGHT_HAND, HERO_INVENTORY_SLOT_RIGHT_HAND);
	}
}
#endif

#if FIX_PROBENLOG
/* Probenlog: Zwischenwert merken, ohne die Reihenfolge der Wuerfe zu aendern */
#define PLOG_SET(v, e) ((v) = (e))
#else
#define PLOG_SET(v, e) (e)
#endif

signed int FIG_get_hero_weapon_attack_damage(struct struct_hero* hero, struct struct_hero* target, const signed int attack_hero)
{
	dsa_trace_enter(386, "seg041:FIG_get_hero_weapon_attack_damage");
#if FIX_PROBENLOG
	/* Probenlog (Art 9, Typ 17): Schaden eines Helden-Treffers (Nah- und Fernkampf). Werte: Typ, Waffe
	 * (Gegenstand, 0 = keine), Art (0 Nahkampf, 1 Fernkampf, 2 ohne Waffe 1W6), Anzahl W6, TP-Konstante, Wurf
	 * (Summe der W6), KK-Zuschlag bzw. Entfernungszuschlag, Fernkampf-Talentprobe (Ergebnis; Nahkampf 0),
	 * Zuschlag gegen die Gegnerart (Saebel, Silberstreitkolben, Grimring, Orkstatue), Saft Kraft Monstermacht,
	 * Gift/Elixier auf der Waffe, Ecliptifactus (1 = verdoppelt), RS des Ziels, Sonderfall (0 -, 1 versteinert,
	 * 2 nur magische Waffen, 3 auf LE + 1 begrenzt, 4 Kukris), Zielart (1 Held, 2 Gegner), Ziel (Platz bzw.
	 * Gegnertyp), Schaden am Ziel (<= 0: kein Schaden). Name: der angreifende Held. Nur Lesen. */
	signed int plog_w[17];
	signed int plog_d;
#endif
	signed int damage;
	signed int damage_mod = 0;
	struct item_stats *item_p_rh;
	struct weapon_stats *weapon;
	const struct ranged_weapon_stats *p_rangedtab;
	signed int target_size;
	signed int right_hand_item_id;
	signed int distance;
	signed int ranged_distance_type;
	signed int x_hero;
	signed int y_hero;
	signed int x_target;
	signed int y_target;
	signed int hero_pos;
	signed char enemy_actor_sprite_id;
	struct enemy_sheet* enemy_p;
	signed int weapon_gfx_id;

	if (attack_hero == 0) {
		enemy_p = (struct enemy_sheet*)target; /* TODO: to attack an enemy enemy_p should be used instead of target */
	}

	right_hand_item_id = hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;

	item_p_rh = &g_itemsdat[right_hand_item_id];

	weapon_gfx_id = FIG_weapon_gfx_id_melee(hero);

	if (weapon_gfx_id == WEAPON_GFX_ID_NONE) {
		/* not a weapon or a ranged weapon */
		weapon_gfx_id = FIG_weapon_gfx_id_ranged(hero);
	}

	/* now depending on the item in the right hand, <weapon_gfx_id> is
	 * -1: not a weapon or broken melee weapon (inluding broken WEAPON_TYPE_WAFFENLOS (i.e. ammunition), broken ITEM_ID_ZAUBERSTAB and broken ITEM_ID_KAMPFSTAB, but no other WEAPON_TYPE_SPEER)
	 *  0: non-broken knive weapon
	 *  1: non-broken force weapon (including ITEM_ID_ZAUBERSTAB and ITEM_ID_KAMPFSTAB)
	 *  2: other non-broken meelee weapon, including WEAPON_TYPE_WAFFENLOS (i.e. ammunition), but not WEAPON_TYPE_SPEER
	 *  3: any WEAPON_TYPE_SCHUSSWAFFE, broken or not
	 *  4: any WEAPON_TYPE_WURFWAFFE, broken or not
	 *  5: any weapon of type WEAPON_TYPE_SPEER with the exception of ITEM_ID_KAMPFSTAB and ITEM_ID_ZAUBERSTAB, broken or not
	 */

	if (weapon_gfx_id != WEAPON_GFX_ID_NONE) {

		weapon = &g_weapon_stats_table[item_p_rh->item_type_stats_id];

		damage = dice_roll(weapon->damage_d6, 6, weapon->damage_const);
#if FIX_PROBENLOG
		plog_w[2] = 0;
		plog_w[3] = weapon->damage_d6;
		plog_w[4] = weapon->damage_const;
		plog_w[5] = damage - weapon->damage_const;
		plog_w[7] = 0;
		plog_d = damage;
#endif

#if FIX_0034
		if (weapon->ranged_index != -1 || right_hand_item_id == ITEM_ID_SCHNEIDZAHN) {
#else
		if (weapon->ranged_index != -1) {
#endif

			/* weapon does ranged damage */

			hero_pos = get_hero_pos(hero);

			FIG_search_obj_on_cb(hero_pos + 1, &x_hero, &y_hero);
			FIG_search_obj_on_cb(hero->target_object_id, &x_target, &y_target);

			distance = manhattan_distance(x_hero, y_hero, x_target, y_target);

			if (distance <= 2) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_EXTREM_NAH;
			} else if (distance <= 4) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_SEHR_NAH;
			} else if (distance <= 6) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_NAH;
			} else if (distance <= 9) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_MITTEL;
			} else if (distance <= 15) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_WEIT;
			} else if (distance <= 20) {
				ranged_distance_type = RANGED_DISTANCE_TYPE_SEHR_WEIT;
			} else {
				ranged_distance_type = RANGED_DISTANCE_TYPE_EXTREM_WEIT;
			}

#if FIX_0034
			/* Fix 34 (Teil 2): Schneidzahn hat in g_weapon_stats_table ranged_index == -1 (Original-Bug 61) ->
			 * ohne Eintrag wuerde keine Wurfwaffen-Probe gewuerfelt; Entfernungstabelle von Wurfbeil/Wurfaxt nutzen */
			p_rangedtab = &g_ranged_weapon_stats_table[
				weapon->ranged_index != -1 ? weapon->ranged_index : RANGED_WEAPON_STATS_ID_WURFBEIL_WURFAXT];
#else
			p_rangedtab = &g_ranged_weapon_stats_table[weapon->ranged_index];
#endif

			if (attack_hero) {
				if (target->typus == HERO_TYPE_ZWERG) {
					/* ZWERG / DWARF */
					target_size = TARGET_SIZE_KLEIN;
				} else {
					target_size = TARGET_SIZE_MITTEL;
				}
			} else {
				/* size of the enemy */
				/* TODO: use enemy_p instead of a casted target */
				target_size = ((struct enemy_sheet*)target)->target_size;
			}

			/* Fix 466: Nur die Talentwahl fuer die beiden Speere aendern. */
#if FIX_0466
#define FIX_WURFPROBE (item_p_rh->item_subtype_id == WEAPON_TYPE_WURFWAFFE || right_hand_item_id == ITEM_ID_SPEER || right_hand_item_id == ITEM_ID_SPEER__MAGIC)
#else
#define FIX_WURFPROBE item_p_rh->item_subtype_id == WEAPON_TYPE_WURFWAFFE
#endif
			damage_mod = (
				PLOG_SET(plog_w[7], test_talent(
					hero,
					(FIX_WURFPROBE ? TA_WURFWAFFEN : TA_SCHUSSWAFFEN),
					p_rangedtab->base_handicap + 2 * ranged_distance_type - 2 * target_size))
				> 0) ?
#undef FIX_WURFPROBE
#if FIX_0034
					p_rangedtab->damage_modifier[ranged_distance_type] :
#else
					g_ranged_weapon_stats_table[weapon->ranged_index].damage_modifier[ranged_distance_type] :
#endif
					-damage;

			if (damage_mod != 0) { /* test is redundant */
				damage += damage_mod;
			}
			/* If the talent test was not successful, damage == 0 by now. */
#if FIX_PROBENLOG
			plog_w[2] = 1;
#endif

		} else {
			/* weapon does melee damage */

			damage_mod = hero->attrib[ATTRIB_KK].current + hero->attrib[ATTRIB_KK].mod - weapon->damage_kk_bonus;
			if (damage_mod > 0) {
				damage += damage_mod;
			}
		}
#if FIX_PROBENLOG
		plog_w[6] = damage - plog_d;
#endif
	} else {
		damage = random_schick(6);
#if FIX_PROBENLOG
		plog_w[2] = 2;
		plog_w[3] = 1;
		plog_w[4] = 0;
		plog_w[5] = damage;
		plog_w[6] = 0;
		plog_w[7] = 0;
#endif
	}
#if FIX_PROBENLOG
	plog_w[0] = 17;
	plog_w[1] = right_hand_item_id;
	plog_w[13] = 0;
	plog_d = damage;
#endif

	if (!attack_hero) {

		enemy_actor_sprite_id = enemy_p->actor_sprite_id;

		if ((right_hand_item_id == ITEM_ID_SAEBEL__MAGIC) && (enemy_actor_sprite_id == ACTOR_SPRITE_ID_SKELETT || enemy_actor_sprite_id == ACTOR_SPRITE_ID_ZOMBIE)) {

			/* magic SABRE gives Damage + 1 to SKELETONS and ZOMBIES */
			damage++;

		} else if (right_hand_item_id == ITEM_ID_KUKRISDOLCH) {

			/* KUKRIS DAGGER / KUKRISDOLCH */
			/* Interesting */
			damage = 1000;

			/* drop the KUKRISDOLCH and equip a normal DOLCH / DAGGER */
			drop_item(hero, HERO_INVENTORY_SLOT_RIGHT_HAND, 1);
#if FIX_0463
			fix_equip_replacement(hero, ITEM_ID_DOLCH);
#else
			give_new_item_to_hero(hero, ITEM_ID_DOLCH, 1, 1); /* TODO: what if no free knapsack slot? */
			move_item(HERO_INVENTORY_SLOT_RIGHT_HAND, inv_slot_of_item(hero, ITEM_ID_DOLCH), hero);
#endif

		} else if (right_hand_item_id == ITEM_ID_KUKRIS_MENGBILAR) {

			/* KUKRISMENGBILAR */
			/* Interesting */
			damage = 1000;

			/* drop the KUKRISMENGBILAR and equip a normal MENGBILAR  */
			drop_item(hero, HERO_INVENTORY_SLOT_RIGHT_HAND, 1);
#if FIX_0463
			fix_equip_replacement(hero, ITEM_ID_MENGBILAR);
#else
			give_new_item_to_hero(hero, ITEM_ID_MENGBILAR, 1, 1); /* TODO: what if no free knapsack slot? */
			move_item(HERO_INVENTORY_SLOT_RIGHT_HAND, inv_slot_of_item(hero, ITEM_ID_MENGBILAR), hero);
#endif

		} else if ((right_hand_item_id == ITEM_ID_SILBERSTREITKOLBEN) && (enemy_actor_sprite_id == ACTOR_SPRITE_ID_SKELETT)) {

			/* SILVER MACE / SILBERSTREITKOLBEN gives Damage + 4 to SKELETONS */
			damage += 4;

		} else if ((right_hand_item_id == ITEM_ID_DAS_SCHWERT_GRIMRING) && (enemy_actor_sprite_id == ACTOR_SPRITE_ID_ORK)) {

			/* DAS SCHWERT GRIMRING gives Damage + 5 to ORCS */
			damage += 5;
		}
	}

#if FIX_PROBENLOG
	plog_w[8] = damage - plog_d;
	if (damage == 1000) {
		/* Kukris: kein Zuschlag, sondern Sonderfall */
		plog_w[8] = 0;
		plog_w[13] = 4;
	}
	plog_w[9] = hero->saftkraft;
#endif
	damage += hero->saftkraft;
#if FIX_PROBENLOG
	plog_d = damage;
#endif

	if (damage > 0) {

		if (hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.poison_expurgicum) {

			damage += dice_roll(1, 6, 2); /* D6 + 2 damage */
			hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.poison_expurgicum = 0;
		}

		if (hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.poison_vomicum) {

			damage += dice_roll(1, 20, 5); /* D20 + 5 damage */
			hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.poison_vomicum = 0;
		}

		if (hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].poison_id != POISON_ID_NONE) {

			if (hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].poison_id == POISON_ID_ANGSTGIFT) {

				/* REMARK: enemy_p is only set if attack_hero == 0. If a (renegade) hero hits another
				 * hero with a weapon poisoned with Angstgift, an uninitialized pointer is written here.
				 * Original-Bug? */
#if FIX_0030
				/* Fix 30: Angstgift wirkt nur auf Gegner, beim Helden ist enemy_p nicht gesetzt */
				if (!attack_hero) {
					enemy_p->flags.scared = 1;
					enemy_p->flags.renegade = 0;
				}
#else
				enemy_p->flags.scared = 1;
				enemy_p->flags.renegade = 0;
#endif

			} else {
				/* the following line is the source for the totally excessive and unbalanced poison damage */
				damage += 10 * g_poison_strength[hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].poison_id];
			}

			hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].num_poison_charges--;

			if (!hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].num_poison_charges) {
				hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].poison_id = POISON_ID_NONE;
			}
		}
	}

#if FIX_PROBENLOG
	plog_w[10] = damage - plog_d;
	plog_w[11] = (hero->ecliptifactus_timer != 0) ? 1 : 0;
#endif
	if (hero->ecliptifactus_timer != 0) {
		damage *= 2;
	}

	if (gs_tevent071_orcstatue && (hero->typus == HERO_TYPE_ZWERG) && (attack_hero == 0) && (enemy_p->actor_sprite_id == ACTOR_SPRITE_ID_ORK))
	{
		damage++;
#if FIX_PROBENLOG
		plog_w[8]++;
#endif
	}

	if (!attack_hero) {

		damage -= enemy_p->rs;

		if (enemy_p->flags.petrified) {
			damage = 0;
#if FIX_PROBENLOG
			plog_w[13] = 1;
#endif
		}

		if (enemy_p->magic && !hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.magic) {
			damage = 0;
#if FIX_PROBENLOG
			plog_w[13] = 2;
#endif
		}

		if (enemy_p->le < damage) {
			damage = enemy_p->le + 1;
#if FIX_PROBENLOG
			if (plog_w[13] == 0) plog_w[13] = 3;
#endif
		}
#if FIX_PROBENLOG
		plog_w[12] = enemy_p->rs;
		plog_w[14] = 2;
		plog_w[15] = enemy_p->monster_id;
#endif
	} else {
		damage -= target->rs_bonus;

		if (target->flags.petrified) {
			damage = 0;
#if FIX_PROBENLOG
			plog_w[13] = 1;
#endif
		}

		if (target->le < damage) {
			damage = target->le + 1;
#if FIX_PROBENLOG
			if (plog_w[13] == 0) plog_w[13] = 3;
#endif
		}
#if FIX_PROBENLOG
		plog_w[12] = target->rs_bonus;
		plog_w[14] = 1;
		plog_w[15] = get_hero_pos(target) + 1;
#endif
	}

#if FIX_PROBENLOG
	plog_w[16] = damage;
	fix_probenlog(9, hero->alias, 17, plog_w);
#endif
	return damage;
}

/**
 * \brief   calculates attack damage from an enemy
 *
 * \param   attacker    the enemy which attacks
 * \param   target    the enemy/hero which gets attacked
 * \param   is_enemy    1 = if target is an enemy / 0 = target is a hero
 *
 */

signed int FIG_get_enemy_attack_damage(const struct enemy_sheet *attacker, struct enemy_sheet *target, const signed int is_enemy)
{
	dsa_trace_enter(387, "seg041:FIG_get_enemy_attack_damage");
#if FIX_PROBENLOG
	/* Probenlog (Art 9, Typ 18): Schaden eines Gegner-Treffers. Werte: Typ, Gegnertyp, Art (0 Nahkampf,
	 * 1 Schuss, 2 Wurf), Schadensformel (1 = erste, 2 = zweite), Anzahl Wuerfel, Wuerfelseiten, Konstante,
	 * Wurf (Summe der Wuerfel), nach Kuerzung auf 80 % (nur Fernkampf gegen Helden, sonst -1), RS des Ziels,
	 * Sonderabzug (verfluchtes Kettenhemd -3), Sonderfall (0 -, 1 versteinert, 2 nur magische Waffen,
	 * 3 Totenkopfguertel), Saft Kraft Monstermacht, Waffe zerbrochen (1 = halbiert), Zielart (1 Held, 2 Gegner),
	 * Ziel (Platz bzw. Gegnertyp), Schaden am Ziel (<= 0: kein Schaden). Name: der getroffene Held. Nur Lesen. */
	signed int plog_w[17];
#endif
	signed int pos;
	struct struct_hero *hero;

	signed int damage;
	signed int dice;

	dice = attacker->dam1;
#if FIX_PROBENLOG
	plog_w[3] = 1;
#endif

	if ((attacker->dam2 != 0) && (random_schick(100) < 50)) {
		dice = attacker->dam2;
#if FIX_PROBENLOG
		plog_w[3] = 2;
#endif
	}

	damage = dice_template(dice);
#if FIX_PROBENLOG
	plog_w[0] = 18;
	plog_w[1] = attacker->monster_id;
	plog_w[2] = 0;
	fix_plog_dice(plog_w + 4, dice, damage);
	plog_w[8] = -1;
	plog_w[10] = 0;
	plog_w[11] = 0;
#endif

	if (!is_enemy) {

		/* the target is a hero */
		hero = (struct struct_hero*)target;

		/* subtract RS */
		damage -= hero->rs_bonus;
#if FIX_PROBENLOG
		plog_w[9] = hero->rs_bonus;
		plog_w[14] = 1;
		plog_w[15] = get_hero_pos(hero) + 1;
#endif

		/* Cursed chainmail gives an armor bonus against skeletons and zombies. */
		if (
			hero->inventory[HERO_INVENTORY_SLOT_BODY].item_id == ITEM_ID_KETTENHEMD__CURSED
			&& ((attacker->actor_sprite_id == ACTOR_SPRITE_ID_ZOMBIE) || (attacker->actor_sprite_id == ACTOR_SPRITE_ID_SKELETT))
		) {
			damage -= 3;
#if FIX_PROBENLOG
			plog_w[10] = -3;
#endif
		}

		/* Totenkopfguertel (skull belt) nullifies skeleton and zombie attacks. */
		if (
			((pos = inv_slot_of_item(hero, ITEM_ID_TOTENKOPFGUERTEL)) != -1)
			&& ((attacker->actor_sprite_id == ACTOR_SPRITE_ID_ZOMBIE) || (attacker->actor_sprite_id == ACTOR_SPRITE_ID_SKELETT))
		) {
			damage = 0;
#if FIX_PROBENLOG
			plog_w[11] = 3;
#endif

			/* 4% chance to loose the Totenkopfguertel (skull belt) */
			if (random_schick(100) < 5) {
				drop_item(hero, pos, 1);
				GUI_output(get_tx(11)); /* "DER TOTENKOPFGUERTEL VERLIERT SEINE WIRKUNG UND VERSCHWINDET!" */
			}
		}

		/* no damage if the hero is petrified */
		if (hero->flags.petrified)
#if !FIX_PROBENLOG
			damage = 0;
#else
		{
			damage = 0;
			plog_w[11] = 1;
		}
#endif
	} else {
		/* the target is an enemy */

		/* subtract RS */
		damage -= target->rs;
#if FIX_PROBENLOG
		plog_w[9] = target->rs;
		plog_w[14] = 2;
		plog_w[15] = target->monster_id;
#endif

		if (target->flags.petrified)
#if !FIX_PROBENLOG
			damage = 0;
#else
		{
			damage = 0;
			plog_w[11] = 1;
		}
#endif

		/* check if the target is immune
		 * against non-magicial weapons */
		if (target->magic)
#if !FIX_PROBENLOG
			damage = 0;
#else
		{
			damage = 0;
			plog_w[11] = 2;
		}
#endif
	}

	/* damage bonus */
	damage += attacker->saftkraft;

	/* half damage */
	if (attacker->weapon_broken)
		damage /= 2;

#if FIX_PROBENLOG
	plog_w[12] = attacker->saftkraft;
	plog_w[13] = attacker->weapon_broken ? 1 : 0;
	plog_w[16] = damage;
	fix_probenlog(9, (plog_w[14] == 1) ? hero->alias : NULL, 17, plog_w);
#endif
	return damage;
}

/**
 * \brief   clears all fight animation tracks (fills them with -1)
 */
void FANI_clear_ani_tracks(void)
{
	dsa_trace_enter(388, "seg041:FANI_clear_ani_tracks");
	signed int i;

	for (i = 0; i < FANI_TRACK_ID__MAX; i++)
		memset(&g_fig_ani_tracks[i], -1, 243);

	/* That would be better */
	/* memset(&g_fig_ani_tracks[0], -1, 243 * 8); */
}

/**
 * \brief   returns the weapon_gfx_id of a hero engaged in melee
 *
 * \param   hero        pointer to hero
 *
 * \return
 *	-1 = not a weapon or a broken weapon or a ranged weapon (the latter including WEAPON_TYPE_SPEER, but not ITEM_ID_ZAUBERSTAB or ITEM_ID_KAMPFSTAB),
 *	0 = non-broken knive weapon,
 *	1 = non-broken force weapon (includes ITEM_ID_ZAUBERSTAB and ITEM_ID_KAMPFSTAB),
 *	2 = any other non-broken melee weapon, including WEAPON_TYPE_WAFFENLOS (i.e. ammunition), but no WEAPON_TYPE_SPEER
 */
signed int FIG_weapon_gfx_id_melee(const struct struct_hero *hero)
{
	dsa_trace_enter(389, "seg041:FIG_weapon_gfx_id_melee");
	struct item_stats *item_p;

	signed int item_id;
	signed int retval;

	/* get the ID of the equipped weapon */
	item_id = hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;

	item_p = &g_itemsdat[item_id];

	if (!item_p->flags.weapon || hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken ||
		(item_p->flags.weapon && (
			(item_p->item_subtype_id == WEAPON_TYPE_SCHUSSWAFFE)
			|| (item_p->item_subtype_id == WEAPON_TYPE_WURFWAFFE)
			/* TODO: according to original DSA2/3 rules, weapon type SPEER is a melee discipline. */
			|| (item_p->item_subtype_id == WEAPON_TYPE_SPEER && (item_id != ITEM_ID_ZAUBERSTAB) && (item_id != ITEM_ID_KAMPFSTAB))
		))
	) {
		retval = WEAPON_GFX_ID_NONE;
	} else {
		if (is_in_int_array(item_id, g_FIG_weapon_gfx_id_melee_blunt_list)) {

			retval = WEAPON_GFX_ID_MELEE_BLUNT;

		} else if (is_in_int_array(item_id, g_FIG_weapon_gfx_id_melee_knife_list)) {

			retval = WEAPON_GFX_ID_MELEE_KNIFE;

		} else {

			retval = WEAPON_GFX_ID_MELEE_BLADE;
		}
	}

	return retval;
}
