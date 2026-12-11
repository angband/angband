/**
 * \file mon-timed.h
 * \brief Structures and functions for monster timed effects.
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

#ifndef MONSTER_TIMED_H
#define MONSTER_TIMED_H

/**
 * Constant related to a monster timed effect:  1 in STUN_MISS_CHANGE of
 * missing turn when stunned
 */
#define STUN_MISS_CHANCE	10
/**
 * Constant related to a monster timed effect:  percentage reduction in
 * accuracy for combat when stunned
 */
#define STUN_HIT_REDUCTION	25
/**
 * Constant related to a monster timed effect:  percentage reduction in
 * melee damage when stunned
 */
#define STUN_DAM_REDUCTION	25
/**
 * Constant related to a monster timed effect:  percentage chance of erratic
 * movement for each "level" in the confusion meter; the number of "levels"
 * is the confusion meter value divided by MAX(maximum confusion meter value
 * / 5, 1) with the result rounded up if there is any remainder; the reduction
 * compounds so, if the monster had no chance of staggering without confusion
 * and CONF_ERRATIC_CHANGE is 30,  one "level" of confusion would give a 30%
 * chance of stagger, two "levels" of confusion would give a 51% chance of
 * stagger, and three "levels" of confustion would give a 66% chance of stagger
 */
#define CONF_ERRATIC_CHANCE	30
/**
 * Constant related to a monster timed effect: percentage reduction in
 * accuracy for spells
 */
#define CONF_HIT_REDUCTION	20
/**
 * Constant related to a monster timed effect:  percent chance of aimed spell
 * going in random direction for each "level" in the confusion meter; the
 * number of "levels" is the confusion meter value divided by MAX(maximum
 * confusion meter value / 5, 1) with the result rounded up if there is any
 * remainder; the chance compounds so, if CONF_RANDOM_CHANGE is 40, one "level"
 * of confusion would give a 40% chance of firing the spell in a random
 * direction, two "levels" of confusion would give a 64% chance of firing the
 * spell in a random direction, and three "levels" of confusion would give a
 * 79% of firing the the spell in a random direction.
 */
#define CONF_RANDOM_CHANCE	40

/**
 * Monster timed effect indices
 */
enum {
	#define MON_TMD(a, b, c, d, e, f, g, h) MON_TMD_##a,
	#include "list-mon-timed.h"
	#undef MON_TMD
};

/**
 * Bit flag for flag argument to mon_inc_timed(), mon_dec_timed(), and
 * mon_clear_timed():  give notification
 */
#define MON_TMD_FLG_NOTIFY	0x01
/* 0x02 */
/**
 * Bit flag for flag argument to mon_inc_timed(), mon_dec_timed(), and
 * mon_clear_timed():  never show message
 */
#define MON_TMD_FLG_NOMESSAGE	0x04
/**
 * Bit flag for flag argument to mon_inc_timed(), mon_dec_timed(), and
 * mon_clear_timed():  never fail
 */
#define MON_TMD_FLG_NOFAIL	0x08

int mon_timed_name_to_idx(const char *name);
bool mon_inc_timed(struct monster *mon, int effect_type, int timer, int flag);
bool mon_dec_timed(struct monster *mon, int effect_type, int timer, int flag);
bool mon_clear_timed(struct monster *mon, int effect_type, int flag);
int monster_effect_level(const struct monster *mon, int effect_type);

#endif /* MONSTER_TIMED_H */
