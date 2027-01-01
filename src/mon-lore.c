/**
 * \file mon-lore.c
 * \brief Monster memory code.
 *
 * Copyright (c) 1997-2007 Ben Harrison, James E. Wilson, Robert A. Koeneke
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband licence":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#include "angband.h"
#include "effects.h"
#include "game-world.h"
#include "init.h"
#include "mon-attack.h"
#include "mon-blows.h"
#include "mon-init.h"
#include "mon-lore.h"
#include "mon-make.h"
#include "mon-predicate.h"
#include "mon-spell.h"
#include "mon-util.h"
#include "obj-gear.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "player-attack.h"
#include "player-calcs.h"
#include "player-timed.h"
#include "project.h"
#include "z-textblock.h"

/**
 * Monster genders
 */
enum monster_sex {
	MON_SEX_NEUTER = 0,
	MON_SEX_MALE,
	MON_SEX_FEMALE,
	MON_SEX_MAX,
};

typedef enum monster_sex monster_sex_t;

/**
 * Determine the color to code a monster spell
 *
 * This function assigns a color to each monster spell, depending on how
 * dangerous the attack is to the player given current state. Spells may be
 * colored green (least dangerous), yellow, orange, or red (most dangerous).
 */
static int spell_color(struct player *p, const struct monster_race *race,
					   int spell_index)
{
	const struct monster_spell *spell = monster_spell_by_index(spell_index);
	struct monster_spell_level *level = spell->level;
	struct effect *eff = spell ? spell->effect : NULL;

	/* No spell */
	if (!spell) return COLOUR_DARK;

	/* Get the right level */
	while (level->next && race->spell_power >= level->next->power) {
		level = level->next;
	}

	/* Unresistable spells just use the default color */
	if (!level->lore_attr_resist && !level->lore_attr_immune) {
		return level->lore_attr;
	}

	/* Spells with a save */
	if (level->save_message) {
		/* Mixed results if the save may fail, perfect result if it can't */
		if (p->known_state.skills[SKILL_SAVE] < 100) {
			if (eff->index == EF_TELEPORT_LEVEL) {
				/* Special case - teleport level */
				if (p->known_state.el_info[ELEM_NEXUS].res_level > 0) {
					return level->lore_attr_resist;
				} else {
					return level->lore_attr;
				}
			} else if (eff->index == EF_TIMED_INC) {
				/* Simple timed effects */
				if (player_inc_check(p, eff->subtype, true)) {
					return level->lore_attr;
				} else {
					return level->lore_attr_resist;
				}
			} else if (level->lore_attr_immune) {
				/* Multiple timed effects plus damage */
				for (; eff; eff = eff->next) {
					if (eff->index != EF_TIMED_INC) continue;
					if (player_inc_check(p, eff->subtype, true)) {
						return level->lore_attr;
					}
				}
				return level->lore_attr_resist;
			} else {
				/* Straight damage */
				return level->lore_attr;
			}
		} else if (level->lore_attr_immune) {
			return level->lore_attr_immune;
		} else {
			return level->lore_attr_resist;
		}
	}

	/* Bolts, balls and breaths */
	if ((eff->index == EF_BOLT) || (eff->index == EF_BALL) ||
		(eff->index == EF_BREATH)) {
		/* Treat by element */
		switch (eff->subtype) {
			/* Special case - sound */
			case ELEM_SOUND:
				if (p->known_state.el_info[ELEM_SOUND].res_level > 0) {
					return level->lore_attr_immune;
				} else if (of_has(p->known_state.flags, OF_PROT_STUN)) {
					return level->lore_attr_resist;
				} else {
					return level->lore_attr;
				}
				break;
			/* Special case - nexus */
			case ELEM_NEXUS:
				if (p->known_state.el_info[ELEM_NEXUS].res_level > 0) {
					return level->lore_attr_immune;
				} else if (p->known_state.skills[SKILL_SAVE] >= 100) {
					return level->lore_attr_resist;
				} else {
					return level->lore_attr;
				}
				break;
			/* Elements that stun or confuse */
			case ELEM_FORCE:
			case ELEM_ICE:
			case ELEM_PLASMA:
			case ELEM_WATER:
				if (!of_has(p->known_state.flags, OF_PROT_STUN)) {
					return level->lore_attr;
				} else if (!of_has(p->known_state.flags, OF_PROT_CONF) &&
						   (eff->subtype == ELEM_WATER)){
					return level->lore_attr;
				} else {
					return level->lore_attr_resist;
				}
				break;
			/* All other elements */
			default:
				if (p->known_state.el_info[eff->subtype].res_level == 3) {
					return level->lore_attr_immune;
				} else if (p->known_state.el_info[eff->subtype].res_level > 0) {
					return level->lore_attr_resist;
				} else {
					return level->lore_attr;
				}
		}
	}

	return level->lore_attr;
}

/**
 * Determine the color to code a monster melee blow effect
 *
 * This function assigns a color to each monster blow effect, depending on how
 * dangerous the attack is to the player given current state. Blows may be
 * colored green (least dangerous), yellow, orange, or red (most dangerous).
 */
static int blow_color(struct player *p, int blow_idx)
{
	const struct blow_effect *blow = &blow_effects[blow_idx];

	/* Some blows just use the default color */
	if (!blow->lore_attr_resist && !blow->lore_attr_immune) {
		return blow->lore_attr;
	}

	/* Effects with immunities are straightforward */
	if (blow->lore_attr_immune) {
		int i;

		for (i = ELEM_ACID; i < ELEM_POIS; i++) {
			if (proj_name_to_idx(blow->name) == i) {
				break;
			}
		}

		if (p->known_state.el_info[i].res_level == 3) {
			return blow->lore_attr_immune;
		} else if (p->known_state.el_info[i].res_level > 0) {
			return blow->lore_attr_resist;
		} else {
			return blow->lore_attr;
		}
	}

	/* Now look at what player attributes can protect from the effects */
	if (streq(blow->effect_type, "theft")) {
		if (p->lev + adj_dex_safe[p->known_state.stat_ind[STAT_DEX]] >= 100) {
			return blow->lore_attr_resist;
		} else {
			return blow->lore_attr;
		}
	} else if (streq(blow->effect_type, "drain")) {
		int i;
		bool found = false;
		for (i = 0; i < z_info->pack_size; i++) {
			struct object *obj = p->upkeep->inven[i];
			if (obj && tval_can_have_charges(obj) && obj->pval) {
				found = true;
				break;
			}
		}
		if (found) {
			return blow->lore_attr;
		} else {
			return blow->lore_attr_resist;
		}
	} else if (streq(blow->effect_type, "eat-food")) {
		int i;
		bool found = false;
		for (i = 0; i < z_info->pack_size; i++) {
			struct object *obj = p->upkeep->inven[i];
			if (obj && tval_is_edible(obj)) {
				found = true;
				break;
			}
		}
		if (found) {
			return blow->lore_attr;
		} else {
			return blow->lore_attr_resist;
		}
	} else if (streq(blow->effect_type, "eat-light")) {
		int light_slot = slot_by_name(p, "light");
		struct object *obj = slot_object(p, light_slot);
		if (obj && obj->timeout && !of_has(obj->flags, OF_NO_FUEL)) {
			return blow->lore_attr;
		} else {
			return blow->lore_attr_resist;
		}
	} else if (streq(blow->effect_type, "element")) {
		if (p->known_state.el_info[blow->resist].res_level > 0) {
			return blow->lore_attr_resist;
		} else {
			return blow->lore_attr;
		}
	} else if (streq(blow->effect_type, "flag")) {
		if (of_has(p->known_state.flags, blow->resist)) {
			return blow->lore_attr_resist;
		} else {
			return blow->lore_attr;
		}
	} else if (streq(blow->effect_type, "all_sustains")) {
		if (of_has(p->known_state.flags, OF_SUST_STR) &&
			of_has(p->known_state.flags, OF_SUST_INT) &&
			of_has(p->known_state.flags, OF_SUST_WIS) &&
			of_has(p->known_state.flags, OF_SUST_DEX) &&
			of_has(p->known_state.flags, OF_SUST_CON)) {
			return blow->lore_attr_resist;
		} else {
			return blow->lore_attr;
		}
	}

	return blow->lore_attr;
}

/**
 * Learn about a monster's spell flag.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param race points to the struct monster_race describing the monster doing
 * the casting.
 * \param flag is the spell flag, from list-mon-spells.h, for the spell.
 * \param incr will, if true, cause the casting count to be incremented.
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_spell(struct monster_lore *lore, struct player *p,
		const struct monster_race *race, int flag, bool incr)
{
	static bitflag ball_or_breath_mask[RSF_SIZE];
	static bool initialize_masks = true;
	bool learned_something = rsf_on(lore->spell_flags, flag);

	if (rsf_has(race->spell_flags, flag)) {
		if (incr) {
			if (mon_spell_is_innate(flag)) {
				if (lore->cast_innate < 255) {
					if (lore->cast_innate == z_info->lore_cast_threshold) {
						lore->innate_freq_known = true;
						learned_something = true;
					}
					++lore->cast_innate;
				}
			} else {
				if (lore->cast_spell < 255) {
					if (lore->cast_spell == z_info->lore_cast_threshold) {
						lore->spell_freq_known = true;
						learned_something = true;
					}
					++lore->cast_spell;
				}
			}

			/*
			 * Ball spells have an altered radius if the monster
			 * race has RF_POWERFUL flag and breath spells have a
			 * greater diameter of source, so learn about that flag
			 * if such a spell was observed.
			 */
			if (initialize_masks) {
				create_mon_spell_mask(ball_or_breath_mask,
					RST_BREATH, RST_ONLY_BALL, RST_NONE);
				initialize_masks = false;
			}
			if (rsf_has(ball_or_breath_mask, flag)) {
				if (rf_on(lore->flags, RF_POWERFUL)
						&& rf_has(race->flags,
						RF_POWERFUL)) {
					learned_something = true;
				}
			}
		}
		/*
		 * Gained something and it was applicable to this race.
		 * See if everything is now known or if the user interface
		 * needs to be redrawn.
		 */
		if (learned_something) {
			if (rsf_is_equal(lore->spell_flags, race->spell_flags)
					&& lore_is_fully_known(lore, race)) {
				lore->all_known = true;
				lore_update(lore, p, race);
			} else if (p->upkeep->monster_race == race) {
				p->upkeep->redraw |= (PR_MONSTER);
			}
		}
	}
}

/*
 * Learn about a monster's spell flag if the monster is visible.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param mon points to the monster casting the spell.
 * \param flag is the spell flag, from list-mon-spells.h, for the spell.
 * \param incr will, if true, cause the casting count to be incremented.
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_spell_if_visible(struct monster_lore *lore,
		struct player *p, const struct monster* mon, int flag,
		bool incr)
{
	if (monster_is_visible(mon)) {
		lore_learn_spell(lore, p, mon->race, flag, incr);
	}
}

/*
 * Learn about a monster's flag.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param race points to the struct monster_race describing the monster the
 * player is learning about.
 * \param flag is the race flag, from list-mon-race-flags.h, that the player
 * is learning.
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_flag(struct monster_lore *lore, struct player *p,
		const struct monster_race *race, int flag)
{
	if (rf_on(lore->flags, flag) && rf_has(race->flags, flag)) {
		/*
		 * Gained something and it was applicable to this race.
		 * See if everything is now known or if the user interface
		 * needs to be redrawn.
		 */
		if (rf_is_subset(lore->flags, race->flags)
				&& lore_is_fully_known(lore, race)) {
			lore->all_known = true;
			lore_update(lore, p, race);
		} else if (p->upkeep->monster_race == race) {
			p->upkeep->redraw |= (PR_MONSTER);
		}
	}
}

/*
 * Learn about flags for a monster.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param race points to the struct monster_race describing the monster the
 * player is learning about.
 *
 * The flags, from list-mon-race-flags.h, to be learned appear after race,
 * separated by commas and terminated with RF_MAX.  This can be a bit more
 * efficient than separate calls to lore_learn_flag().
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_flags(struct monster_lore *lore, struct player *p,
		const struct monster_race *race, ...)
{
	va_list args;
	int f;
	bool learned = false;

	va_start(args, race);
	for (f = va_arg(args, int); f != RF_MAX; f = va_arg(args, int)) {
		if (rf_on(lore->flags, f) && rf_has(race->flags, f)) {
			learned = true;
		}
	}
	va_end(args);

	if (learned) {
		if (rf_is_subset(lore->flags, race->flags)
				&& lore_is_fully_known(lore, race)) {
			lore->all_known = true;
			lore_update(lore, p, race);
		} else if (p->upkeep->monster_race == race) {
			p->upkeep->redraw |= (PR_MONSTER);
		}
	}
}

/*
 * Learn about a monster's flag if the monster is visible.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param mon points to the monster the player is learning about.
 * \param flag is the race flag, from list-mon-race-flags.h, that the player
 * is learning.
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_flag_if_visible(struct monster_lore *lore, struct player *p,
		const struct monster *mon, int flag)
{
	if (monster_is_visible(mon)) {
		lore_learn_flag(lore, p, mon->race, flag);
	}
}

/*
 * Learn about flags for a monster if the monster is visible.
 *
 * \param lore points to the lore record to be updated for what is learned.
 * \param p points to the player doing the learning.
 * \param mon points to the monster the player is learning about.
 *
 * The flags, from list-mon-race-flags.h, to be learned appear after race,
 * separated by commas and terminated with RF_MAX.  This can be a bit more
 * efficient than separate calls to lore_learn_flag_if_visible().
 *
 * Handles any side effects on the derived known fields in lore and marks
 * what needs to be redrawn in the user interface.
 */
void lore_learn_flags_if_visible(struct monster_lore *lore, struct player *p,
		const struct monster *mon, ...)
{
	va_list args;
	int f;
	bool learned;

	if (!monster_is_visible(mon)) return;

	learned = false;
	va_start(args, mon);
	for (f = va_arg(args, int); f != RF_MAX; f = va_arg(args, int)) {
		if (rf_on(lore->flags, f) && rf_has(mon->race->flags, f)) {
			learned = true;
		}
	}
	va_end(args);

	if (learned) {
		if (rf_is_subset(lore->flags, mon->race->flags)
				&& lore_is_fully_known(lore, mon->race)) {
			lore->all_known = true;
			lore_update(lore, p, mon->race);
		} else if (p->upkeep->monster_race == mon->race) {
			p->upkeep->redraw |= (PR_MONSTER);
		}
	}
}


/**
 * Record in the lore that a player observed a monster's melee attack.
 *
 * \param lore is the lore record for the type of monster that attacked.
 * \param blow_index is the index for the blow.  It must be greater than
 * or equal to zero and less than z_info->mon_blows_max.
 * \return true if something was learned and lore_update() should be called
 * on the lore record.  Otherwise, return false.
 */
bool lore_record_blow(struct monster_lore *lore, int blow_index)
{
	assert(blow_index >= 0 && blow_index < z_info->mon_blows_max);
	if (!lore->blows[blow_index].times_seen) {
		/* The first time a blow is seen is significant for learning. */
		lore->blows[blow_index].times_seen = 1;
		return true;
	}
	if (lore->blows[blow_index].times_seen < INT_MAX) {
		++lore->blows[blow_index].times_seen;
	}
	return false;
}


/**
 * Record in the lore that a player observed a monster waking up.
 *
 * \param lore is the lore record for the type of monster observed.
 * \param p is the player that observed the monster.
 * \param race points to the race record for the monster that was observed.
 */
void lore_record_awakening(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	if (lore->wake < 255) {
		lore->wake++;
		if (!lore->sleep_known && (int)lore->wake * (int)lore->wake
				> race->sleep) {
			lore_update(lore, p, race);
		}
	}
}


/**
 * Record in the lore that a player observed a monster ignoring the player.
 *
 * \param lore is the lore record for the type of monster observed.
 * \param p is the player that observed the monster.
 * \param race points to the race record for the monster that was observed.
 */
void lore_record_ignore(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	if (lore->ignore < 255) {
		lore->ignore++;
		if (!lore->sleep_known && lore->ignore == 255) {
			lore_update(lore, p, race);
		}
	}
}


/**
 * Record in the lore that a player died due to a monster.
 *
 * \param lore is the lore record for the type of monster that killed the
 * player.
 * \param p is the player that was killed.
 * \param race points to the race record for the monster that was killed.
 */
void lore_record_player_death(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	if (lore->deaths < 65535) {
		lore->deaths++;
		if (p->upkeep->monster_race == race) {
			p->upkeep->redraw |= (PR_MONSTER);
		}
	}
}


/**
 * Record in the lore that a player stole an item from a monster.
 *
 * \param lore is the lore record for the type of monster the player stole
 * from.
 * \param p is the player that stole the item.
 * \param race points to the race record for the victim of the theft.
 * \param obj points to the object stolen.
 *
 * Currently, theft tracking only serves the purpose of preventing a player
 * from double dipping (or more) into a unique's drop.  However, use a similar
 * prototype to most of the other lore_record...() functions in case that
 * changes and a theft has an impact on what is shown for monster recall.
 */
void lore_record_player_theft(struct monster_lore *lore, struct player *p,
		const struct monster_race *race, const struct object *obj)
{
	(void)p;
	/*
	 * Only want to track thefts from the monster's own drop.  This is
	 * sloppy if the monster can pick up or steal and is not a unique:
	 * cannot distinguish this monster's drop from items picked up or
	 * stolen that are from another monster of the same race.
	 */
	if (obj->origin_race == race && lore->thefts < 65535) {
		lore->thefts++;
	}
}


/**
 * Record in the lore that a player killed a monster.
 *
 * \param lore is the lore record for the type of monster that was killed
 * by the player.
 * \param p is the player that killed the monster.
 * \param race points to the race record for the monster that was killed.
 */
void lore_record_player_victory(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	bool check_redraw = false;

	/* Count kills this life */
	if (lore->pkills < 65535) {
		++lore->pkills;
		check_redraw = true;
	}

	/* Count kills in all lives */
	if (!lore->tkills) {
		/*
		 * The first kill is significant for adding information.
		 * Since lore_update() handles whether anything needs to
		 * be redrawn, do not set check_redraw.
		 */
		lore->tkills = 1;
		lore_update(lore, p, race);
	} else if (lore->tkills < 65535) {
		++lore->tkills;
		check_redraw = true;
	}

	if (check_redraw && p->upkeep->monster_race == race) {
		p->upkeep->redraw |= (PR_MONSTER);
	}
}


/**
 * Record in the lore that a player sighted a monster.
 *
 * \param lore is the lore record for the type of monster seen by the player.
 * \param p is the player of interest.
 * \param race points to the race record for the monster seen.
 */
void lore_record_sighting(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	if (lore->sights < 65535) {
		++lore->sights;
		/* Ensure obvious flags are learned on first sighting. */
		if (lore->sights == 1) {
			lore_update(lore, p, race);
		}
	}
}


/**
 * Update which bits of lore are known after the caller has fiddled with the
 * lore structure.
 *
 * \param lore points to the lore record to update.
 * \param p points to the player for which the lore applies.  May be NULL
 * to skip marking what needs to be redrawn.
 * \param race points to the monster race corresponding to that lore.
 */
void lore_update(struct monster_lore *lore, struct player *p,
		const struct monster_race *race)
{
	static bitflag obv_mask[RF_SIZE], obv_at_death_mask[RF_SIZE];
	static bool initialize_masks = true;
	int i;
	bool fully_known = true;

	if (!race || !lore) return;

	/*
	 * These masks are fixed once the code is compiled.  Without the
	 * infrastructure to compile in the result, settle for computing them
	 * once at runtime and memorizing the result for later calls.
	 */
	if (initialize_masks) {
		/*
		 * Treat the obvious and display flags as obvious.  The display
		 * flags are otherwise not learned (except by probing or
		 * cheating).  Making them obvious means they do not count
		 * against all_known / lore_is_fully_known().  Other than that,
		 * they do not affect lore display.
		 */
		create_mon_flag_mask(obv_mask, RFT_OBV, RFT_DISP, RFT_MAX);

		/*
		 * Treat the adjective, noun, drop and generation flags as
		 * obvious at death.  Outside of the effect on all_known /
		 * lore_is_fully_known(), the only generation flag affecting
		 * lore display is FORCE_DEPTH.
		 */
		create_mon_flag_mask(obv_at_death_mask, RFT_RACE_A, RFT_RACE_N,
			RFT_DROP, RFT_GEN, RFT_MAX);

		initialize_masks = false;
	}

	/* Assume some "obvious" flags */
	rf_union(lore->flags, obv_mask);

	/* Blows */
	for (i = 0; i < z_info->mon_blows_max; i++) {
		if (!race->blow) break;
		if (lore->blow_known[i] || lore->blows[i].times_seen
				|| lore->all_known) {
			lore->blow_known[i] = true;
			lore->blows[i].method = race->blow[i].method;
			lore->blows[i].effect = race->blow[i].effect;
			lore->blows[i].dice = race->blow[i].dice;
		} else {
			fully_known = false;
		}
	}

	/* Killing a monster reveals some properties */
	if (lore->tkills > 0 || lore->all_known) {
		lore->armour_known = true;
		lore->drop_known = true;
		rf_union(lore->flags, obv_at_death_mask);
	} else {
		fully_known = false;
	}

	/* Awareness */
	if (lore->all_known || lore->ignore == 255
			|| (int)lore->wake * (int)lore->wake > race->sleep
			|| (race->sleep == 0 && lore->tkills >= 10)) {
		lore->sleep_known = true;
	} else {
		fully_known = false;
	}

	/* Spellcasting frequency */
	if (lore->cast_innate > z_info->lore_cast_threshold
			|| lore->all_known) {
		lore->innate_freq_known = true;
	} else if (race->freq_innate) {
		fully_known = false;
	}
	if (lore->cast_spell > z_info->lore_cast_threshold || lore->all_known) {
		lore->spell_freq_known = true;
	} else if (race->freq_spell) {
		fully_known = false;
	}

	/* Flags for probing and cheating */
	if (lore->all_known) {
		rf_setall(lore->flags);
		rsf_copy(lore->spell_flags, race->spell_flags);
	} else if (fully_known && rf_is_subset(lore->flags, race->flags)
			&& rsf_is_equal(lore->spell_flags, race->spell_flags)) {
		lore->all_known = true;
		lore->armour_known = true;
		lore->drop_known = true;
		lore->sleep_known = true;
		lore->innate_freq_known = true;
		lore->spell_freq_known = true;
	}

	if (p && p->upkeep->monster_race == race) {
		p->upkeep->redraw |= (PR_MONSTER);
	}
}

/**
 * Learn everything about a monster.
 *
 * Sets the all_known variable, all flags and all relevant spell flags.  Does
 * not mark what needs to be redrawn in the user interface.
 */
void cheat_monster_lore(struct monster_lore *lore,
		const struct monster_race *race)
{
	assert(race);
	assert(lore);

	/* Full knowledge */
	lore->all_known = true;
	lore_update(lore, NULL, race);
}

/**
 * Forget everything about a monster.
 *
 * Does not mark what needs to be redrawn in the user interface.
 */
void wipe_monster_lore(struct monster_lore *lore,
		const struct monster_race *race)
{
	struct monster_blow *blows;
	bool *blow_known;
	struct monster_drop *d;
	struct monster_friends *f;
	struct monster_friends_base *fb;
	struct monster_mimic *mk;

	assert(race);
	assert(lore);

	d = lore->drops;
	while (d) {
		struct monster_drop *dn = d->next;
		mem_free(d);
		d = dn;
	}
	f = lore->friends;
	while (f) {
		struct monster_friends *fn = f->next;
		mem_free(f);
		f = fn;
	}
	fb = lore->friends_base;
	while (fb) {
		struct monster_friends_base *fbn = fb->next;
		mem_free(fb);
		fb = fbn;
	}
	mk = lore->mimic_kinds;
	while (mk) {
		struct monster_mimic *mkn = mk->next;
		mem_free(mk);
		mk = mkn;
	}
	/*
	 * Keep the blows and blow_known pointers - other code assumes they
	 * are not NULL.  Wipe the pointed to memory.
	 */
	blows = lore->blows;
	memset(blows, 0, z_info->mon_blows_max * sizeof(*blows));
	blow_known = lore->blow_known;
	memset(blow_known, 0, z_info->mon_blows_max * sizeof(*blow_known));
	memset(lore, 0, sizeof(*lore));
	lore->blows = blows;
	lore->blow_known = blow_known;
}

/**
 * Learn about a monster (by "probing" it).
 *
 * \param mon points to the monster being probed.
 * \param p is the player doing the probing.
 */
void lore_do_probe(struct player *p, const struct monster *mon)
{
	struct monster_lore *lore = get_lore(mon->race);
	
	lore->all_known = true;
	lore_update(lore, p, mon->race);
}

/**
 * Determine whether the monster is fully known
 *
 * \param lore points to the lore record to inspect for the monster.
 * \param race points to the race of the monster.
 */
bool lore_is_fully_known(const struct monster_lore *lore,
		const struct monster_race *race)
{
	unsigned i;

	/* Check if already known */
	if (lore->all_known)
		return true;

	if (!lore->armour_known)
		return false;
	/* Only check spells if the monster can cast them */
	if (!lore->spell_freq_known && race->freq_spell)
		return false;
	if (!lore->innate_freq_known && race->freq_innate)
		return false;
	if (!lore->drop_known)
		return false;
	if (!lore->sleep_known)
		return false;

	/* Check if blows are known */
	for (i = 0; i < z_info->mon_blows_max; i++){
		/* Only check if the blow exists */
		if (!race->blow[i].method)
			break;
		if (!lore->blow_known[i])
			return false;
	}

	/* Check all the flags */
	if (!rf_is_subset(lore->flags, race->flags)) {
		return false;
	}

	/* Check spell flags */
	if (!rsf_is_equal(lore->spell_flags, race->spell_flags)) {
		return false;
	}

	/* The player knows everything */
	return true;
}
	
	
/**
 * Take note that the given monster just dropped some treasure
 *
 * Note that learning the "GOOD"/"GREAT" flags gives information
 * about the treasure (even when the monster is killed for the first
 * time, such as uniques, and the treasure has not been examined yet).
 *
 * This "indirect" method was used to prevent the player from learning
 * exactly how much treasure a monster can drop from observing only
 * a single example of a drop.  This method actually observes how much
 * gold and items are dropped, and remembers that information to be
 * described later by the monster recall code.  It gives the player a chance
 * to learn if a monster drops only objects or only gold.
 */
void lore_treasure(struct player *p, const struct monster *mon,
		int num_item, int num_gold)
{
	struct monster_lore *lore = get_lore(mon->race);
	bool learned = false;

	assert(num_item >= 0);
	assert(num_gold >= 0);

	/* Note the number of things dropped */
	if (num_item > lore->drop_item) {
		lore->drop_item = num_item;
	}
	if (num_gold > lore->drop_gold) {
		lore->drop_gold = num_gold;
	}

	/* Learn about drop quality */
	if (rf_on(lore->flags, RF_DROP_GOOD)) {
		learned = true;
	}
	if (rf_on(lore->flags, RF_DROP_GREAT)) {
		learned = true;
	}

	/* Have a chance to learn ONLY_ITEM and ONLY_GOLD */
	if (num_item && (lore->drop_gold == 0) && one_in_(4)) {
		if (rf_on(lore->flags, RF_ONLY_ITEM)) {
			learned = true;
		}
	}
	if (num_gold && (lore->drop_item == 0) && one_in_(4)) {
		if (rf_on(lore->flags, RF_ONLY_GOLD)) {
			learned = true;
		}
	}

	/* Update monster recall window */
	if (learned && p->upkeep->monster_race == mon->race) {
		p->upkeep->redraw |= (PR_MONSTER);
	}
}

/**
 * Copies into `flags` the flags of the given monster race that are known
 * to the given lore structure (usually the player's knowledge).
 *
 * Known flags will be 1 for present, or 0 for not present. Unknown flags
 * will always be 0.
 */
void monster_flags_known(const struct monster_lore *lore,
		const struct monster_race *race, bitflag flags[RF_SIZE])
{
	rf_copy(flags, race->flags);
	rf_inter(flags, lore->flags);
}

/**
 * Return a description for the given monster race awareness value.
 *
 * Descriptions are in a table within the function. Returns a sensible string
 * for values not in the table.
 *
 * \param awareness is the inactivity counter of the race (monster_race.sleep).
 */
static const char *lore_describe_awareness(int16_t awareness)
{
	/* Value table ordered descending, for priority. Terminator is
	 * {SHRT_MAX, NULL}. */
	static const struct lore_awareness {
		int16_t threshold;
		const char *description;
	} lore_awareness_description[] = {
		{200,	"prefers to ignore"},
		{95,	"pays very little attention to"},
		{75,	"pays little attention to"},
		{45,	"tends to overlook"},
		{25,	"takes quite a while to see"},
		{10,	"takes a while to see"},
		{5,		"is fairly observant of"},
		{3,		"is observant of"},
		{1,		"is very observant of"},
		{0,		"is vigilant for"},
		{SHRT_MAX,	NULL},
	};
	const struct lore_awareness *current = lore_awareness_description;

	while (current->threshold != SHRT_MAX && current->description != NULL) {
		if (awareness > current->threshold)
			return current->description;

		current++;
	}

	/* Values zero and less are the most vigilant */
	return "is ever vigilant for";
}

/**
 * Return a description for the given monster race speed value.
 *
 * Descriptions are in a table within the function. Returns a sensible string
 * for values not in the table.
 *
 * \param speed is the speed rating of the race (monster_race.speed).
 */
static const char *lore_describe_speed(uint8_t speed)
{
	/* Value table ordered descending, for priority. Terminator is
	 * {UCHAR_MAX, NULL}. */
	static const struct lore_speed {
		uint8_t threshold;
		const char *description;
	} lore_speed_description[] = {
		{130,	"incredibly quickly"},
		{120,	"very quickly"},
		{115,	"quickly"},
		{110,	"fairly quickly"},
		{109,	"normal speed"}, /* 110 is normal speed */
		{99,	"slowly"},
		{89,	"very slowly"},
		{0,		"incredibly slowly"},
		{UCHAR_MAX,	NULL},
	};
	const struct lore_speed *current = lore_speed_description;

	while (current->threshold != UCHAR_MAX && current->description != NULL) {
		if (speed > current->threshold)
			return current->description;

		current++;
	}

	/* Return a weird description, since the value wasn't found in the table */
	return "erroneously";
}

/**
 * Append the monster speed, in words, to a textblock.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 */
static void lore_adjective_speed(textblock *tb, const struct monster_race *race)
{
	/* "at" is separate from the normal speed description in order to use the
	 * normal text colour */
	if (race->speed == 110)
		textblock_append(tb, "at ");

	textblock_append_c(tb, COLOUR_GREEN, "%s", lore_describe_speed(race->speed));
}

/**
 * Append the monster speed, in multipliers, to a textblock.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 */
static void lore_multiplier_speed(textblock *tb, const struct monster_race *race)
{
	// moves at 2.3x normal speed (0.9x your current speed)
	textblock_append(tb, "at ");

	char buf[8] = "";
	int multiplier = 10 * extract_energy[race->speed] / extract_energy[110];
	uint8_t int_mul = multiplier / 10;
	uint8_t dec_mul = multiplier % 10;
	uint8_t attr = COLOUR_ORANGE;

	strnfmt(buf, sizeof(buf), "%d.%dx", int_mul, dec_mul);
	textblock_append_c(tb, COLOUR_L_BLUE, "%s", buf);

	textblock_append(tb, " normal speed, which is ");
	multiplier = 100 * extract_energy[race->speed]
		/ extract_energy[player->state.speed];
	int_mul = multiplier / 100;
	dec_mul = multiplier % 100;
	if (!dec_mul) {
		strnfmt(buf, sizeof(buf), "%dx", int_mul);
	} else if (!(dec_mul % 10)) {
		strnfmt(buf, sizeof(buf), "%d.%dx", int_mul, dec_mul / 10);
	} else {
		strnfmt(buf, sizeof(buf), "%d.%02dx", int_mul, dec_mul);
	}

	if (player->state.speed > race->speed) {
		attr = COLOUR_L_GREEN;
	} else if (player->state.speed < race->speed) {
		attr = COLOUR_RED;
	}
	if (player->state.speed == race->speed) {
		textblock_append(tb, "the same as you");
	} else {
		textblock_append_c(tb, attr, "%s", buf);
		textblock_append(tb, " your speed");
	}
}

/**
 * Return a value describing the sex of the provided monster race.
 */
static monster_sex_t lore_monster_sex(const struct monster_race *race)
{
	if (rf_has(race->flags, RF_FEMALE))
		return MON_SEX_FEMALE;
	else if (rf_has(race->flags, RF_MALE))
		return MON_SEX_MALE;

	return MON_SEX_NEUTER;
}

/**
 * Return a pronoun for a monster; used as the subject of a sentence.
 *
 * Descriptions are in a table within the function. Table must match
 * monster_sex_t values.
 *
 * \param sex is the gender value (as provided by `lore_monster_sex()`.
 * \param title_case indicates whether the initial letter should be
 * capitalized; `true` is capitalized, `false` is not.
 */
static const char *lore_pronoun_nominative(monster_sex_t sex, bool title_case)
{
	static const char *lore_pronouns[MON_SEX_MAX][2] = {
		{"it", "It"},
		{"he", "He"},
		{"she", "She"},
	};

	int pronoun_index = MON_SEX_NEUTER, case_index = 0;

	if (sex < MON_SEX_MAX)
		pronoun_index = sex;

	if (title_case)
		case_index = 1;

	return lore_pronouns[pronoun_index][case_index];
}

/**
 * Return a possessive pronoun for a monster.
 *
 * Descriptions are in a table within the function. Table must match
 * monster_sex_t values.
 *
 * \param sex is the gender value (as provided by `lore_monster_sex()`.
 * \param title_case indicates whether the initial letter should be
 * capitalized; `true` is capitalized, `false` is not.
 */
static const char *lore_pronoun_possessive(monster_sex_t sex, bool title_case)
{
	static const char *lore_pronouns[MON_SEX_MAX][2] = {
		{"its", "Its"},
		{"his", "His"},
		{"her", "Her"},
	};

	int pronoun_index = MON_SEX_NEUTER, case_index = 0;

	if (sex < MON_SEX_MAX)
		pronoun_index = sex;

	if (title_case)
		case_index = 1;

	return lore_pronouns[pronoun_index][case_index];
}

/**
 * Append a clause containing a list of descriptions of monster flags from
 * list-mon-race-flags.h to a textblock.
 *
 * The text that joins the list is drawn using the default attributes. The list
 * uses a serial comma ("a, b, c, and d").
 *
 * \param tb is the textblock we are adding to.
 * \param f is the set of flags to be described.
 * \param attr is the attribute each list item will be drawn with.
 * \param start is a string to start the clause.
 * \param conjunction is a string that is added before the last item.
 * \param end is a string that is added after the last item.
 */
static void lore_append_clause(textblock *tb, bitflag *f, uint8_t attr,
							   const char *start, const char *conjunction,
							   const char *end)
{
	int count = rf_count(f);
	bool comma = count > 2;

	if (count) {
		int start_flag = rf_next(f, FLAG_START), flag, next_flag;

		textblock_append(tb, "%s", start);
		for (flag = start_flag; flag; flag = next_flag) {
			next_flag = rf_next(f, flag + 1);
			/* First entry starts immediately */
			if (flag != start_flag) {
				if (comma) {
					textblock_append(tb, ",");
				}
				/* Last entry */
				if (next_flag == FLAG_END) {
					textblock_append(tb, " %s",
						conjunction);
				}
				textblock_append(tb, " ");
			}
			textblock_append_c(tb, attr, "%s", describe_race_flag(flag));
		}
		textblock_append(tb, "%s", end);
	}
}


/**
 * Append a list of spell descriptions.
 *
 * This is a modified version of `lore_append_clause()` to format spells.
 *
 * \param tb is the textblock we are adding to.
 * \param f is the set of flags to be described.
 * \param know_hp is whether the player knows the monster's AC.
 * \param race is the monster race.
 * \param conjunction is a string that is added before the last item.
 * \param end is a string that is added after the last item.
 */
static void lore_append_spell_clause(textblock *tb, bitflag *f, bool know_hp,
									 const struct monster_race *race,
									 const char *conjunction,
									 const char *end)
{
	int count = rsf_count(f);
	bool comma = count > 2;

	if (count) {
		int start_spell = rsf_next(f, FLAG_START), spell, next_spell;

		for (spell = start_spell; spell; spell = next_spell) {
			int color = spell_color(player, race, spell);
			int damage = mon_spell_lore_damage(spell, race, know_hp);

			next_spell = rsf_next(f, spell + 1);
			/* First entry starts immediately */
			if (spell != start_spell) {
				if (comma) {
					textblock_append(tb, ",");
				}
				/* Last entry */
				if (next_spell == FLAG_END) {
					textblock_append(tb, " %s",
						conjunction);
				}
				textblock_append(tb, " ");
			}
			textblock_append_c(tb, color, "%s",
							   mon_spell_lore_description(spell, race));
			if (damage > 0) {
				textblock_append_c(tb, color, " (%d)", damage);
			}
		}
		textblock_append(tb, "%s", end);
	}
}

/**
 * Append the kill history to a texblock for a given monster race.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_kills(textblock *tb, const struct monster_race *race,
					   const struct monster_lore *lore,
					   const bitflag known_flags[RF_SIZE])
{
	monster_sex_t msex;
	bool out = true;

	assert(tb && race && lore);

	/* Extract a gender (if applicable) */
	msex = lore_monster_sex(race);

	/* Treat by whether unique, then by whether they have any player kills */
	if (rf_has(known_flags, RF_UNIQUE)) {
		/* Determine if the unique is "dead" */
		bool dead = (race->max_num == 0) ? true : false;

		/* We've been killed... */
		if (lore->deaths) {
			/* Killed ancestors */
			textblock_append(tb, "%s has slain %d of your ancestors",
							 lore_pronoun_nominative(msex, true), lore->deaths);

			/* But we've also killed it */
			if (dead)
				textblock_append(tb, ", but you have taken revenge!  ");

			/* Unavenged (ever) */
			else
				textblock_append(tb, ", who %s unavenged.  ",
								 VERB_AGREEMENT(lore->deaths, "remains",
												"remain"));
		} else if (dead) { /* Dead unique who never hurt us */
			textblock_append(tb, "You have slain this foe.  ");
		} else {
			/* Alive and never killed us */
			out = false;
		}
	} else if (lore->deaths) {
		/* Dead ancestors */
		textblock_append(tb, "%d of your ancestors %s been killed by this creature, ", lore->deaths, VERB_AGREEMENT(lore->deaths, "has", "have"));

		if (lore->pkills) {
			/* Some kills this life */
			textblock_append(tb, "and you have exterminated at least %d of the creatures.  ", lore->pkills);
		} else if (lore->tkills) {
			/* Some kills past lives */
			textblock_append(tb, "and your ancestors have exterminated at least %d of the creatures.  ", lore->tkills);
		} else {
			/* No kills */
			textblock_append_c(tb, COLOUR_RED, "and %s is not ever known to have been defeated.  ", lore_pronoun_nominative(msex, false));
		}
	} else {
		if (lore->pkills) {
			/* Killed some this life */
			textblock_append(tb, "You have killed at least %d of these creatures.  ", lore->pkills);
		} else if (lore->tkills) {
			/* Killed some last life */
			textblock_append(tb, "Your ancestors have killed at least %d of these creatures.  ", lore->tkills);
		} else {
			/* Killed none */
			textblock_append(tb, "No battles to the death are recalled.  ");
		}
	}

	/* Separate */
	if (out)
		textblock_append(tb, "\n");
}

/**
 * Append the monster race description to a textblock.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 */
void lore_append_flavor(textblock *tb, const struct monster_race *race)
{
	assert(tb && race);

	textblock_append(tb, "%s\n", race->text);
}

/**
 * Append the monster type, location, and movement patterns to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_movement(textblock *tb, const struct monster_race *race,
						  const struct monster_lore *lore,
						  bitflag known_flags[RF_SIZE])
{
	static bitflag adj_mask[RF_SIZE], noun_mask[RF_SIZE];
	static bool initialize_masks = true;
	int f;
	bitflag flags[RF_SIZE];

	assert(tb && race && lore);

	/*
	 * These masks are fixed once the code is compiled.  Without the
	 * infrastructure to compile in the result, settle for computing them
	 * once at runtime and memorizing the result for later calls.
	 */
	if (initialize_masks) {
		create_mon_flag_mask(adj_mask, RFT_RACE_A, RFT_MAX);
		create_mon_flag_mask(noun_mask, RFT_RACE_N, RFT_MAX);
		initialize_masks = false;
	}

	textblock_append(tb, "This");

	/* Get adjectives */
	rf_copy(flags, race->flags);
	rf_inter(flags, adj_mask);
	for (f = rf_next(flags, FLAG_START); f; f = rf_next(flags, f + 1)) {
		textblock_append_c(tb, COLOUR_L_BLUE, " %s", describe_race_flag(f));
	}

	/* Get noun */
	rf_copy(flags, race->flags);
	rf_inter(flags, noun_mask);
	f = rf_next(flags, FLAG_START);
	if (f) {
		textblock_append_c(tb, COLOUR_L_BLUE, " %s", describe_race_flag(f));
	} else {
		textblock_append_c(tb, COLOUR_L_BLUE, " creature");
	}

	/* Describe location */
	if (race->level == 0) {
		textblock_append(tb, " lives in the town");
	} else {
		uint8_t colour = (race->level > player->max_depth) ?
			COLOUR_RED : COLOUR_L_BLUE;

		if (rf_has(known_flags, RF_FORCE_DEPTH))
			textblock_append(tb, " is found ");
		else
			textblock_append(tb, " is normally found ");

		textblock_append(tb, "at depths of ");
		textblock_append_c(tb, colour, "%d", race->level * 50);
		textblock_append(tb, " feet (level ");
		textblock_append_c(tb, colour, "%d", race->level);
		textblock_append(tb, ")");
	}

	textblock_append(tb, ", and moves");

	/* Random-ness */
	if (flags_test(known_flags, RF_SIZE, RF_RAND_50, RF_RAND_25, FLAG_END)) {
		/* Adverb */
		if (rf_has(known_flags, RF_RAND_50) && rf_has(known_flags, RF_RAND_25))
			textblock_append(tb, " extremely");
		else if (rf_has(known_flags, RF_RAND_50))
			textblock_append(tb, " somewhat");
		else if (rf_has(known_flags, RF_RAND_25))
			textblock_append(tb, " a bit");

		/* Adjective */
		textblock_append(tb, " erratically");

		/* Occasional conjunction */
		if (race->speed != 110) textblock_append(tb, ", and");
	}

	/* Speed */
	textblock_append(tb, " ");

	if (OPT(player, effective_speed))
		lore_multiplier_speed(tb, race);
	else
		lore_adjective_speed(tb, race);

	/* The speed description also describes "attack speed" */
	if (rf_has(known_flags, RF_NEVER_MOVE)) {
		textblock_append(tb, ", but ");
		textblock_append_c(tb, COLOUR_L_GREEN,
						   "does not deign to chase intruders");
	}

	/* End this sentence */
	textblock_append(tb, ".  ");

	if (rf_has(known_flags, RF_FRIGHTENED)) {
		textblock_append(tb, "%s will always attempt to flee.  ",
			lore_pronoun_nominative(lore_monster_sex(race), true));
	}
}

/**
 * Append the monster AC, HP, and hit chance to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_toughness(textblock *tb, const struct monster_race *race,
						   const struct monster_lore *lore,
						   bitflag known_flags[RF_SIZE])
{
	assert(tb && race && lore);

	/* Describe monster "toughness" */
	if (lore->armour_known) {
		struct object *weapon =
			equipped_item_by_slot_name(player, "weapon");
		/* Extract a gender (if applicable) */
		monster_sex_t msex = lore_monster_sex(race);

		/* Hitpoints */
		textblock_append(tb, "%s has a", lore_pronoun_nominative(msex, true));

		if (!rf_has(known_flags, RF_UNIQUE))
			textblock_append(tb, "n average");

		textblock_append(tb, " life rating of ");
		textblock_append_c(tb, COLOUR_L_BLUE, "%d", race->avg_hp);

		/* Armor */
		textblock_append(tb, ", and an armor rating of ");
		textblock_append_c(tb, COLOUR_L_BLUE, "%d", race->ac);

		/* Player's base chance to hit */
		random_chance c;
		hit_chance(&c, chance_of_melee_hit_base(player, weapon), race->ac);
		int percent = random_chance_scaled(c, 100);

		textblock_append(tb, ".  You have a");
		if (percent == 8 || percent / 10 == 8)
			textblock_append(tb, "n");
		textblock_append_c(tb, COLOUR_L_BLUE, " %d", percent);
		textblock_append(tb, "%% chance to hit such a creature in melee (if you can see it).  ");
	}
}

/**
 * Append the experience value description to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_exp(textblock *tb, const struct monster_race *race,
					 const struct monster_lore *lore,
					 bitflag known_flags[RF_SIZE])
{
	const char *ordinal, *article;
	char buf[20] = "";
	long exp_integer, exp_fraction;
	int16_t level;

	/* Check legality and that this is a placeable monster */
	assert(tb && race && lore);
	if (!race->rarity) return;

	/* Introduction */
	if (rf_has(known_flags, RF_UNIQUE))
		textblock_append(tb, "Killing");
	else
		textblock_append(tb, "A kill of");

	textblock_append(tb, " this creature");

	/* calculate the integer exp part */
	exp_integer = (long)race->mexp * race->level / player->lev;

	/* calculate the fractional exp part scaled by 100, must use long
	 * arithmetic to avoid overflow */
	exp_fraction = ((((long)race->mexp * race->level % player->lev) *
					 (long)1000 / player->lev + 5) / 10);

	/* Calculate textual representation */
	if (exp_fraction) {
		strnfmt(buf, sizeof(buf), "%ld.%02ld", exp_integer,
			exp_fraction);
	} else {
		strnfmt(buf, sizeof(buf), "%ld", exp_integer);
	}

	/* Mention the experience */
	textblock_append(tb, " is worth ");
	textblock_append_c(tb, COLOUR_BLUE, "%s point%s", buf,
		PLURAL((exp_integer == 1) && (exp_fraction == 0)));

	/* Take account of annoying English */
	ordinal = "th";
	level = player->lev % 10;
	if ((player->lev / 10) == 1) /* nothing */;
	else if (level == 1) ordinal = "st";
	else if (level == 2) ordinal = "nd";
	else if (level == 3) ordinal = "rd";

	/* Take account of "leading vowels" in numbers */
	article = "a";
	level = player->lev;
	if ((level == 8) || (level == 11) || (level == 18)) article = "an";

	/* Mention the dependance on the player's level */
	textblock_append(tb, " for %s %u%s level character.  ", article,
					 level, ordinal);
}

/**
 * Append the monster drop description to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_drop(textblock *tb, const struct monster_race *race,
					  const struct monster_lore *lore,
					  bitflag known_flags[RF_SIZE])
{
	int n, nspec = 0;
	monster_sex_t msex;

	assert(tb && race && lore);
	if (!lore->drop_known) return;

	/* Extract a gender (if applicable) */
	msex = lore_monster_sex(race);

	/* Count maximum drop */
	n = mon_create_drop_count(race, true, false, &nspec);

	/* Drops gold and/or items */
	if (n > 0 || nspec > 0) {
		textblock_append(tb, "%s may carry",
			lore_pronoun_nominative(msex, true));

		/* Report general drops */
		if (n > 0) {
			bool only_item = rf_has(known_flags, RF_ONLY_ITEM);
			bool only_gold = rf_has(known_flags, RF_ONLY_GOLD);

			if (n == 1) {
				textblock_append_c(tb, COLOUR_BLUE,
					" a single ");
			} else if (n == 2) {
				textblock_append_c(tb, COLOUR_BLUE,
					" one or two ");
			} else {
				textblock_append(tb, " up to ");
				textblock_append_c(tb, COLOUR_BLUE, "%d ", n);
			}

			/* Quality */
			if (rf_has(known_flags, RF_DROP_GREAT)) {
				textblock_append_c(tb, COLOUR_BLUE,
					"exceptional ");
			} else if (rf_has(known_flags, RF_DROP_GOOD)) {
				textblock_append_c(tb, COLOUR_BLUE, "good ");
			}

			/* Objects or treasures */
			if (only_item && only_gold) {
				textblock_append_c(tb, COLOUR_BLUE,
					"error%s", PLURAL(n));
			} else if (only_item && !only_gold) {
				textblock_append_c(tb, COLOUR_BLUE,
					"object%s", PLURAL(n));
			} else if (!only_item && only_gold) {
				textblock_append_c(tb, COLOUR_BLUE,
					"treasure%s", PLURAL(n));
			} else if (!only_item && !only_gold) {
				textblock_append_c(tb, COLOUR_BLUE,
					"object%s or treasure%s",
					PLURAL(n), PLURAL(n));
			}
		}

		/*
		 * Report specific drops (just maximum number, no types,
		 * does not include quest artifacts).
		 */
		if (nspec > 0) {
			if (n > 0) {
				textblock_append(tb, " and");
			}
			if (nspec == 1) {
				textblock_append(tb, " a single");
			} else if (nspec == 2) {
				textblock_append(tb, " one or two");
			} else {
				textblock_append(tb, " up to");
				textblock_append_c(tb, COLOUR_BLUE, " %d",
					nspec);
			}
			textblock_append(tb, " specific items");
		}

		textblock_append(tb, ".  ");
	}
}

/**
 * Append the monster abilities (resists, weaknesses, other traits) to a
 * textblock.
 *
 * Known race flags are passed in for simplicity/efficiency. Note the macros
 * that are used to simplify the code.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_abilities(textblock *tb, const struct monster_race *race,
						   const struct monster_lore *lore,
						   bitflag known_flags[RF_SIZE])
{
	static bitflag alter_mask[RF_SIZE], det_mask[RF_SIZE];
	static bitflag vuln_mask[RF_SIZE], vuln_i_mask[RF_SIZE];
	static bitflag res_mask[RF_SIZE], prot_mask[RF_SIZE];
	static bool initialize_masks = true;
	int flag;
	char start[40];
	const char *initial_pronoun;
	bool prev = false;
	bitflag current_flags[RF_SIZE], test_flags[RF_SIZE];
	monster_sex_t msex;

	assert(tb && race && lore);

	/*
	 * These masks are fixed once the code is compiled.  Without the
	 * infrastructure to compile in the result, settle for computing them
	 * once at runtime and memorizing the result for later calls.
	 */
	if (initialize_masks) {
		create_mon_flag_mask(alter_mask, RFT_ALTER, RFT_MAX);
		create_mon_flag_mask(det_mask, RFT_DET, RFT_MAX);
		create_mon_flag_mask(vuln_mask, RFT_VULN, RFT_MAX);
		create_mon_flag_mask(vuln_i_mask, RFT_VULN_I, RFT_MAX);
		create_mon_flag_mask(res_mask, RFT_RES, RFT_MAX);
		create_mon_flag_mask(prot_mask, RFT_PROT, RFT_MAX);
		initialize_masks = false;
	}

	/* Extract a gender (if applicable) and get a pronoun for the start of
	 * sentences */
	msex = lore_monster_sex(race);
	initial_pronoun = lore_pronoun_nominative(msex, true);

	/* Describe environment-shaping abilities. */
	rf_copy(current_flags, known_flags);
	rf_inter(current_flags, alter_mask);
	strnfmt(start, sizeof(start), "%s can ", initial_pronoun);
	lore_append_clause(tb, current_flags, COLOUR_WHITE, start, "and", ".  ");

	/* Describe detection traits */
	rf_copy(current_flags, known_flags);
	rf_inter(current_flags, det_mask);
	strnfmt(start, sizeof(start), "%s is ", initial_pronoun);
	lore_append_clause(tb, current_flags, COLOUR_WHITE, start, "and", ".  ");

	/* Describe special things */
	if (rf_has(known_flags, RF_UNAWARE))
		textblock_append(tb, "%s disguises itself as something else.  ",
						 initial_pronoun);
	if (rf_has(known_flags, RF_MULTIPLY))
		textblock_append_c(tb, COLOUR_ORANGE, "%s breeds explosively.  ",
						   initial_pronoun);
	if (rf_has(known_flags, RF_REGENERATE))
		textblock_append(tb, "%s regenerates quickly.  ", initial_pronoun);
	if (rf_has(known_flags, RF_SPIRIT))
		textblock_append(tb, "%s has a spirit.  ", initial_pronoun);

	/* Describe light */
	if (race->light > 1) {
		textblock_append(tb, "%s illuminates %s surroundings.  ",
						 initial_pronoun, lore_pronoun_possessive(msex, false));
	} else if (race->light == 1) {
		textblock_append(tb, "%s is illuminated.  ", initial_pronoun);
	} else if (race->light == -1) {
		textblock_append(tb, "%s is darkened.  ", initial_pronoun);
	} else if (race->light < -1) {
		textblock_append(tb, "%s shrouds %s surroundings in darkness.  ",
						 initial_pronoun, lore_pronoun_possessive(msex, false));
	}

	/* Collect susceptibilities */
	rf_copy(current_flags, vuln_mask);
	rf_union(current_flags, vuln_i_mask);
	rf_inter(current_flags, known_flags);
	strnfmt(start, sizeof(start), "%s is hurt by ", initial_pronoun);
	lore_append_clause(tb, current_flags, COLOUR_VIOLET, start, "and", "");
	if (!rf_is_empty(current_flags)) {
		prev = true;
	}

	/* Collect immunities and resistances */
	rf_copy(current_flags, known_flags);
	rf_inter(current_flags, res_mask);

	/* Note lack of vulnerability as a resistance */
	for (flag = rf_next(vuln_mask, FLAG_START); flag;
			flag = rf_next(vuln_mask, flag + 1)) {
		if (rf_has(lore->flags, flag) && !rf_has(known_flags, flag)) {
			rf_on(current_flags, flag);
		}
	}
	if (prev) {
		my_strcpy(start, ", but resists ", sizeof(start));
	} else {
		strnfmt(start, sizeof(start), "%s resists ", initial_pronoun);
	}
	lore_append_clause(tb, current_flags, COLOUR_L_UMBER, start, "and", "");
	if (!rf_is_empty(current_flags)) {
		prev = true;
	}

	/* Collect known but average susceptibilities */
	rf_wipe(current_flags);
	for (flag = rf_next(res_mask, FLAG_START); flag;
			flag = rf_next(res_mask, flag + 1)) {
		if (rf_has(lore->flags, flag) && !rf_has(known_flags, flag)) {
			rf_on(current_flags, flag);
		}
	}

	/* Vulnerabilities need to be specifically removed */
	rf_copy(test_flags, known_flags);
	rf_inter(test_flags, vuln_i_mask);
	for (flag = rf_next(test_flags, FLAG_START); flag;
		 flag = rf_next(test_flags, flag + 1)) {
		int susc_flag;
		for (susc_flag = rf_next(current_flags, FLAG_START); susc_flag;
			 susc_flag = rf_next(current_flags, susc_flag + 1)) {
			if (streq(describe_race_flag(flag), describe_race_flag(susc_flag)))
				rf_off(current_flags, susc_flag);
		}
	}
	if (prev) {
		my_strcpy(start, ", and does not resist ", sizeof(start));
	} else {
		strnfmt(start, sizeof(start), "%s does not resist ",
			initial_pronoun);
	}

	/* Special case for undead */
	if (rf_has(known_flags, RF_UNDEAD)) {
		rf_off(current_flags, RF_IM_NETHER);
	}

	lore_append_clause(tb, current_flags, COLOUR_L_UMBER, start, "or", "");
	if (!rf_is_empty(current_flags)) {
		prev = true;
	}

	/* Collect non-effects */
	rf_copy(current_flags, known_flags);
	rf_inter(current_flags, prot_mask);
	if (prev) {
		my_strcpy(start, ", and cannot be ", sizeof(start));
	} else {
		strnfmt(start, sizeof(start), "%s cannot be ", initial_pronoun);
	}
	lore_append_clause(tb, current_flags, COLOUR_L_UMBER, start, "or", "");
	if (!rf_is_empty(current_flags)) {
		prev = true;
	}

	if (prev)
		textblock_append(tb, ".  ");
}

/**
 * Append how the monster reacts to intruders and at what distance it does so.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_awareness(textblock *tb, const struct monster_race *race,
						   const struct monster_lore *lore,
						   bitflag known_flags[RF_SIZE])
{
	assert(tb && race && lore);

	/* Do we know how aware it is? */
	if (lore->sleep_known) {
		const char *aware = lore_describe_awareness(race->sleep);
		/* Extract a gender (if applicable) */
		monster_sex_t msex = lore_monster_sex(race);

		textblock_append(tb, "%s %s intruders, which %s may notice from ",
						 lore_pronoun_nominative(msex, true), aware,
						 lore_pronoun_nominative(msex, false));
		textblock_append_c(tb, COLOUR_L_BLUE, "%d", 10 * race->hearing);
		textblock_append(tb, " feet.  ");
	}
}

/**
 * Append information about what other races the monster appears with and if
 * they work together.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_friends(textblock *tb, const struct monster_race *race,
						 const struct monster_lore *lore,
						 bitflag known_flags[RF_SIZE])
{
	assert(tb && race && lore);

	/* Describe friends */
	if (race->friends || race->friends_base) {
		/* Extract a gender (if applicable) */
		monster_sex_t msex = lore_monster_sex(race);

		textblock_append(tb, "%s may appear with other monsters",
						 lore_pronoun_nominative(msex, true));
		if (rf_has(known_flags, RF_GROUP_AI))
			textblock_append(tb, " and hunts in packs");
		textblock_append(tb, ".  ");
	}
}

/**
 * Append the monster's attack spells to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency. Note the macros
 * that are used to simplify the code.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_spells(textblock *tb, const struct monster_race *race,
						const struct monster_lore *lore,
						bitflag known_flags[RF_SIZE])
{
	static bitflag innate_mask[RSF_SIZE], breath_mask[RSF_SIZE];
	static bool initialize_masks = true;
	monster_sex_t msex;
	bool innate = false;
	bool breath = false;
	const char *initial_pronoun;
	bool know_hp;
	bitflag current_flags[RSF_SIZE];
	const struct monster_race *old_ref;

	assert(tb && race && lore);

	/*
	 * These masks are fixed once the code is compiled.  Without the
	 * infrastructure to compile in the result, settle for computing them
	 * once at runtime and memorizing the result for later calls.
	 */
	if (initialize_masks) {
		create_mon_spell_mask(innate_mask, RST_INNATE, RST_NONE);
		create_mon_spell_mask(breath_mask, RST_BREATH, RST_NONE);
		initialize_masks = false;
	}

	/* Set the race for expressions in the spells. */
	old_ref = ref_race;
	ref_race = race;

	know_hp = lore->armour_known;

	/* Extract a gender (if applicable) and get a pronoun for the start of
	 * sentences */
	msex = lore_monster_sex(race);
	initial_pronoun = lore_pronoun_nominative(msex, true);

	/* Collect innate (non-breath) attacks */
	rsf_copy(current_flags, lore->spell_flags);
	rsf_inter(current_flags, innate_mask);
	rsf_diff(current_flags, breath_mask);
	if (!rsf_is_empty(current_flags)) {
		textblock_append(tb, "%s may ", initial_pronoun);
		lore_append_spell_clause(tb, current_flags, know_hp, race, "or", "");
		innate = true;
	}

	/* Collect breaths */
	rsf_copy(current_flags, lore->spell_flags);
	rsf_inter(current_flags, breath_mask);
	if (!rsf_is_empty(current_flags)) {
		if (innate) {
			textblock_append(tb, ", and may ");
		} else {
			textblock_append(tb, "%s may ", initial_pronoun);
		}
		textblock_append_c(tb, COLOUR_L_RED, "breathe ");
		lore_append_spell_clause(tb, current_flags, know_hp, race, "or", "");
		breath = true;
	}

	/* End the sentence about innate spells and breaths */
	if ((innate || breath) && race->freq_innate) {
		if (lore->innate_freq_known) {
			/* Describe the spell frequency */
			textblock_append(tb, "; ");
			textblock_append_c(tb, COLOUR_L_GREEN, "1");
			textblock_append(tb, " time in ");
			textblock_append_c(tb, COLOUR_L_GREEN, "%d",
							   100 / race->freq_innate);
		} else if (lore->cast_innate) {
			/* Guess at the frequency */
			int approx_frequency = MAX(((race->freq_innate + 9) / 10) * 10, 1);
			textblock_append(tb, "; about ");
			textblock_append_c(tb, COLOUR_L_GREEN, "1");
			textblock_append(tb, " time in ");
			textblock_append_c(tb, COLOUR_L_GREEN, "%d",
							   100 / approx_frequency);
		}

		textblock_append(tb, ".  ");
	}

	/* Collect other spell information */
	rsf_copy(current_flags, lore->spell_flags);
	rsf_diff(current_flags, innate_mask);
	rsf_diff(current_flags, breath_mask);
	if (!rsf_is_empty(current_flags)) {
		/* Intro */
		textblock_append(tb, "%s may ", initial_pronoun);

		/* Verb Phrase */
		textblock_append_c(tb, COLOUR_L_RED, "cast spells");

		/* Adverb */
		if (rf_has(known_flags, RF_SMART)) {
			textblock_append(tb, " intelligently");
		} else if (rf_has(known_flags, RF_STUPID)) {
			textblock_append(tb, " unintelligently");
		}

		/* List */
		textblock_append(tb, " which ");
		lore_append_spell_clause(tb, current_flags, know_hp, race, "or", "");

		/* End the sentence about innate/other spells */
		if (race->freq_spell) {
			if (lore->spell_freq_known) {
				/* Describe the spell frequency */
				textblock_append(tb, "; ");
				textblock_append_c(tb, COLOUR_L_GREEN, "1");
				textblock_append(tb, " time in ");
				textblock_append_c(tb, COLOUR_L_GREEN, "%d",
								   100 / race->freq_spell);
			} else if (lore->cast_spell) {
				/* Guess at the frequency */
				int approx_frequency = MAX(((race->freq_spell + 9) / 10) * 10,
										   1);
				textblock_append(tb, "; about ");
				textblock_append_c(tb, COLOUR_L_GREEN, "1");
				textblock_append(tb, " time in ");
				textblock_append_c(tb, COLOUR_L_GREEN, "%d",
								   100 / approx_frequency);
			}
		}

		textblock_append(tb, ".  ");
	}

	if (rf_has(known_flags, RF_POWERFUL)) {
		textblock_append(tb, "%s elemental attacks are powerful.  ",
			lore_pronoun_possessive(msex, true));
	}

	/* Restore the previous reference. */
	ref_race = old_ref;
}

/**
 * Append the monster's melee attacks to a textblock.
 *
 * Known race flags are passed in for simplicity/efficiency.
 *
 * \param tb is the textblock we are adding to.
 * \param race is the monster race we are describing.
 * \param lore is the known information about the monster race.
 * \param known_flags is the preprocessed bitfield of race flags known to the
 *        player.
 */
void lore_append_attack(textblock *tb, const struct monster_race *race,
						const struct monster_lore *lore,
						bitflag known_flags[RF_SIZE])
{
	int i, known_attacks, total_attacks, described_count, total_centidamage;
	monster_sex_t msex;

	assert(tb && race && lore);

	/* Extract a gender (if applicable) */
	msex = lore_monster_sex(race);

	/* Notice lack of attacks */
	if (rf_has(known_flags, RF_NEVER_BLOW)) {
		textblock_append(tb, "%s has no physical attacks.  ",
						 lore_pronoun_nominative(msex, true));
		return;
	}

	total_attacks = 0;
	known_attacks = 0;

	/* Count the number of defined and known attacks */
	for (i = 0; i < z_info->mon_blows_max; i++) {
		/* Skip non-attacks */
		if (!race->blow[i].method) continue;

		total_attacks++;
		if (lore->blow_known[i])
			known_attacks++;
	}

	/* Describe the lack of knowledge */
	if (known_attacks == 0) {
		textblock_append_c(tb, COLOUR_ORANGE, "Nothing is known about %s attack.  ",
						 lore_pronoun_possessive(msex, false));
		return;
	}

	described_count = 0;
	total_centidamage = 99; // round up the final result to the next higher point

	/* Describe each melee attack */
	for (i = 0; i < z_info->mon_blows_max; i++) {
		random_value dice;
		const char *effect_str = NULL;

		/* Skip unknown and undefined attacks */
		if (!race->blow[i].method || !lore->blow_known[i]) continue;

		/* Extract the attack info */
		dice = race->blow[i].dice;
		effect_str = race->blow[i].effect->desc;

		/* Introduce the attack description */
		if (described_count == 0)
			textblock_append(tb, "%s can ",
							 lore_pronoun_nominative(msex, true));
		else if (described_count < known_attacks - 1)
			textblock_append(tb, ", ");
		else
			textblock_append(tb, ", and ");

		/* Describe the method */
		textblock_append(tb, "%s", race->blow[i].method->desc);

		/* Describe the effect (if any) */
		if (effect_str && strlen(effect_str) > 0) {
			int index = blow_index(race->blow[i].effect->name);
			/* Describe the attack type */
			textblock_append(tb, " to ");
			textblock_append_c(tb, blow_color(player, index), "%s", effect_str);

			textblock_append(tb, " (");
			/* Describe damage (if known) */
			if (dice.base || (dice.dice && dice.sides) || dice.m_bonus) {
				if (dice.base)
					textblock_append_c(tb, COLOUR_L_GREEN, "%d", dice.base);

				if (dice.dice && dice.sides)
					textblock_append_c(tb, COLOUR_L_GREEN, "%dd%d", dice.dice, dice.sides);

				if (dice.m_bonus)
					textblock_append_c(tb, COLOUR_L_GREEN, "M%d", dice.m_bonus);

				textblock_append(tb, ", ");
			}

			/* Describe hit chances */
			random_chance c;
			hit_chance(&c, chance_of_monster_hit_base(race, race->blow[i].effect),
				player->state.ac + player->state.to_a);
			int percent = random_chance_scaled(c, 100);
			textblock_append_c(tb, COLOUR_L_BLUE, "%d", percent);
			textblock_append(tb, "%%)");

			total_centidamage += (percent * randcalc(dice, 0, AVERAGE));
		}

		described_count++;
	}

	textblock_append(tb, ", averaging");
	if (known_attacks < total_attacks) {
		textblock_append_c(tb, COLOUR_ORANGE, " at least");
	}
	textblock_append_c(tb, COLOUR_L_GREEN, " %d", total_centidamage/100);
	textblock_append(tb, " damage on each of %s turns.  ",
					 lore_pronoun_possessive(msex, false));
}

/**
 * Get the lore record for this monster race.
 */
struct monster_lore *get_lore(const struct monster_race *race)
{
	assert(race);
	return &l_list[race->ridx];
}


/**
 * Write the monster lore
 */
static void write_lore_entries(ang_file *fff)
{
	int i, n;

	for (i = 0; i < z_info->r_max; i++) {
		/* Current entry */
		struct monster_race *race = &r_info[i];
		struct monster_lore *lore = &l_list[i];

		/* Ignore non-existent or unseen monsters */
		if (!race->name) continue;
		if (!lore->sights && !lore->all_known) continue;

		/* Output 'name' */
		file_putf(fff, "name:%s\n", race->name);

		/* Output base if we're remembering everything */
		if (lore->all_known)
			file_putf(fff, "base:%s\n", race->base->name);

		/* Output counts */
		file_putf(fff, "counts:%d:%d:%d:%d:%d:%d:%d\n", lore->sights,
				  lore->deaths, lore->tkills, lore->wake, lore->ignore,
				  lore->cast_innate, lore->cast_spell);

		/* Output blow (up to max blows) */
		for (n = 0; n < z_info->mon_blows_max; n++) {
			/* End of blows */
			if (!lore->blow_known[n] && !lore->all_known) continue;
			if (!lore->blows[n].method) continue;

			/* Output blow method */
			file_putf(fff, "blow:%s", lore->blows[n].method->name);

			/* Output blow effect (may be none) */
			file_putf(fff, ":%s", lore->blows[n].effect->name);

			/* Output blow damage (may be 0) */
			file_putf(fff, ":%d+%dd%dM%d", lore->blows[n].dice.base,
					lore->blows[n].dice.dice,
					lore->blows[n].dice.sides,
					lore->blows[n].dice.m_bonus);

			/* Output number of times that blow has been seen */
			file_putf(fff, ":%d", lore->blows[n].times_seen);

			/* Output blow index */
			file_putf(fff, ":%d", n);

			/* End line */
			file_putf(fff, "\n");
		}

		/* Output flags */
		write_flags(fff, "flags:", lore->flags, RF_SIZE, r_info_flags);

		/* Output spell flags (multiple lines) */
		rsf_inter(lore->spell_flags, race->spell_flags);
		write_flags(fff, "spells:", lore->spell_flags, RSF_SIZE,
					r_info_spell_flags);

		/* Output 'drop' */
		if (lore->drops) {
			struct monster_drop *drop = lore->drops;
			char name[120] = "";

			while (drop) {
				struct object_kind *kind = drop->kind;

				if (kind) {
					object_short_name(name, sizeof name, kind->name);
					file_putf(fff, "drop:%s:%s:%d:%d:%d\n",
							  tval_find_name(kind->tval), name,
							  drop->percent_chance, drop->min, drop->max);
					drop = drop->next;
				} else {
					file_putf(fff, "drop-base:%s:%d:%d:%d\n",
							  tval_find_name(drop->tval), drop->percent_chance,
							  drop->min, drop->max);
					drop = drop->next;
				}
			}
		}

		/* Output 'friends' */
		if (lore->friends) {
			struct monster_friends *f = lore->friends;

			while (f) {
				if (f->role == MON_GROUP_MEMBER) {
					file_putf(fff, "friends:%d:%dd%d:%s\n", f->percent_chance,
							  f->number_dice, f->number_side, f->race->name);
				} else {
					char *role_name = NULL;
					if (f->role == MON_GROUP_SERVANT) {
						role_name = string_make("servant");
					} else if (f->role == MON_GROUP_BODYGUARD) {
						role_name = string_make("bodyguard");
					}
					file_putf(fff, "friends:%d:%dd%d:%s:%s\n",
							  f->percent_chance, f->number_dice,
							  f->number_side, f->race->name, role_name);
					string_free(role_name);
				}
				f = f->next;
			}
		}

		/* Output 'friends-base' */
		if (lore->friends_base) {
			struct monster_friends_base *b = lore->friends_base;

			while (b) {
				if (b->role == MON_GROUP_MEMBER) {
					file_putf(fff, "friends-base:%d:%dd%d:%s\n",
							  b->percent_chance, b->number_dice,
							  b->number_side, b->base->name);
				} else {
					char *role_name = NULL;
					if (b->role == MON_GROUP_SERVANT) {
						role_name = string_make("servant");
					} else if (b->role == MON_GROUP_BODYGUARD) {
						role_name = string_make("bodyguard");
					}
					file_putf(fff, "friends-base:%d:%dd%d:%s:%s\n",
							  b->percent_chance, b->number_dice,
							  b->number_side, b->base->name, role_name);
					string_free(role_name);
				}
				b = b->next;
			}
		}

		/* Output 'mimic' */
		if (lore->mimic_kinds) {
			struct monster_mimic *m = lore->mimic_kinds;
			struct object_kind *kind = m->kind;
			char name[120] = "";

			while (m) {
				object_short_name(name, sizeof name, kind->name);
				file_putf(fff, "mimic:%s:%s\n",
						  tval_find_name(kind->tval), name);
				m = m->next;
			}
		}

		file_putf(fff, "\n");
	}
}


/**
 * Save the lore to a file in the user directory.
 *
 * \param name is the filename
 *
 * \returns true on success, false otherwise.
 */
bool lore_save(const char *name)
{
	char path[1024];

	/* Write to the user directory */
	path_build(path, sizeof(path), ANGBAND_DIR_USER, name);

	if (text_lines_to_file(path, write_lore_entries)) {
		msg("Failed to create file %s.new", path);
		return false;
	}

	return true;
}
