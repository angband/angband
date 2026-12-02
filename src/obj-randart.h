/**
 * \file obj-randart.h
 * \brief Random artifact generation
 *
 * Copyright (c) 1998 Greg Wooledge, Ben Harrison, Robert Ruhlmann
 * Copyright (c) 2001 Chris Carr, Chris Robertson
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
 *
 * Original random artifact generator (randart) by Greg Wooledge.
 * Updated by Chris Carr / Chris Robertson 2001-2010.
 */

#ifndef OBJECT_RANDART_H
#define OBJECT_RANDART_H

#include "object.h"

#define MAX_TRIES 200
#define BUFLEN 1024

#define MIN_NAME_LEN 5
#define MAX_NAME_LEN 9

/** Inhibiting factor if value already above VERYHIGH_ threshold */
#define INHIBIT_STRONG  (one_in_(6))
/** Inhibiting factor if value already above HIGH_ threshold */
#define INHIBIT_WEAK    (one_in_(2))

/**
 * Power rating below which uncursed randarts cannot aggravate
 * (so that aggravate is found only on endgame-quality items or
 * cursed items)
 */
#define AGGR_POWER 300

/**
 * Numerical index values for the different learned probabilities
 * These are to make the code more readable.
 */
enum {
	#define ART_IDX(a, b) ART_IDX_##a,
	#include "list-randart-properties.h"
	#undef ART_IDX
};

struct artifact_set_data {
	int hit_increment;	/**< per attempt amount to increase to_hit */
	int dam_increment;	/**< per attempt amount to increase to_dam */
	int hit_startval;	/**< starting value for to_hit */
	int dam_startval;	/**< starting value for to_dam */
	int ac_startval;	/**< starting value for to_a */
	int ac_increment;	/**< per attempt amount to increase to_a */

	int *art_probs;		/**< array of ART_IDX_TOTAL elements;
					art_probs[i] is the obversed count
					from the artifact set for the ART_IDX_
					attribute equal to i */
	int *tv_probs;		/**< array of TV_MAX elements; tv_probs[i]
					is the number of artifacts in the
					artifact set with a tval equal to i */
	int *tv_num;		/**< array of TV_MAX elements; tv_num[i]
					is the number of artifacts in the
					artifact set whose tval is equal to i
					and whose power is greater than zero
					and less than INHIBIT_POWER */
	int bow_total;		/**< total number of bows seen in the artifact
					set */
	int melee_total;	/**< total number of melee weapons (TV_SWORD,
					TV_POLEARM, and TV_HAFTED) in the
					artifact set */
	int boot_total;		/**< total number of pairs of boots in the
					artifact set */
	int glove_total;	/**< total number of pairs of gloves in the
					artifact set */
	int headgear_total;	/**< total number of headgear (TV_CROWN and
					TV_HELMET) in the artifact set */
	int shield_total;	/**< total number of shields in the artifact
					set */
	int cloak_total;	/**< total number of cloaks in the artifact
					set */
	int armor_total;	/**< total number of pieces of body armor
					(TV_SOFT_ARMOR, TV_HARD_ARMOR,
					TV_DRAG_ARMOR) in the artifact set */
	int other_total;	/**< total number of artifacts in the artifact
					set not included in any of bow_total,
					melee_total, boot_total, glove_total,
					headgear_total, shield_total,
					cloak_total, or armor_total */
	int total;		/**< total number of artifacts in the artifact
					set */
	int neg_power_total;	/**< total number of artifacts in the artifact
					set whose power is less than zero */

	int *tv_freq;		/**< array of TV_MAX elements; tv_freq[i]
					is the number of artifacts in the
					artifact set whose tval is i or less */

	/* Artifact power ratings */
	int *base_power;	/**< array of z_info->a_max elements;
					base_power[i] is the power of the ith
					artifact */
	int max_power;		/**< MAX(0, maximum value in base_power that
					is less than INHIBIT_POWER) */
	int min_power;		/**< MIN(INHIBIT_POWER + 1, minimum value in
					base_power that is greater than zero */
	int avg_power;		/**< average (dropping any fraction) power for
					the artifacts whose power is greater
					than zero and less than INHIBIT_POWER */
	int var_power;		/**< variance (dropping any fraction) of the
					power for the artifacts whose power is
					greater than zero and less than
					INHIBIT_POWER */
	int *avg_tv_power;	/**< array of TV_MAX values; avg_tv_power[i] is
					the average (dropping any fraction)
					power for artifacts whose tval is i and
					whose power is greater than zero and
					less than INHIBIT_POWER */
	int *min_tv_power;	/**< array of TV_MAX values; min_tv_power[i] is
					MIN(INHIBIT_POWER + 1, minimum of the
					power for those artifacts whose tval
					is i and whose power is greater than
					zero and less than INHIBIT_POWER) */
	int *max_tv_power;	/**< array of TV_MAX values; max_tv_power[i] is
					MAX(0, maximum of the power for those
					artifacts whose tval is i and whose
					power is greater than zero and less
					than INHIBIT_POWER */

	int *base_item_level;	/**< array of z_info->a_max values;
					base_item_level[i] is kind->level for
					the ith artifact */

	int *base_item_prob;	/**< array of z_info->a_max values;
					base_item_prob[i] is kind->alloc_prob
					for the ith artifact */

	int *base_art_alloc;	/**< array of z_info->a_max values;
					base_art_alloc[i] is alloc_prob
					for the ith artifact */
};


char *artifact_gen_name(struct artifact *a, const char ***wordlist);
void do_randart(uint32_t randart_seed, bool create_file);

#endif /* OBJECT_RANDART_H */
