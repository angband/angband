/**
 * \file obj-power.h
 * \brief calculation of object power and value
 *
 * Copyright (c) 2001 Chris Carr, Chris Robertson
 * Revised in 2009-11 by Chris Carr, Peter Denison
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

#ifndef OBJECT_POWER_H
#define OBJECT_POWER_H

/**
 * Scale factor for extra power from extra blows and assumed off-weapon damage
 * modifiers
 */
#define NONWEAP_DAMAGE   		15
/**
 * Scale factor for extra power from off-weapon brands, slays, extra blows,
 * extra shots, or extra might
 */
#define WEAP_DAMAGE			12
/**
 * Extra power because the tval_is_jewelry() is true for the item
 */
#define BASE_JEWELRY_POWER		4
/**
 * Extra power because the item has a non-zero value for the base armour value
 */
#define BASE_ARMOUR_POWER		1
/**
 * Scale factor for extra power per point of damage; also scales the added
 * power from NONWEAP_DAMAGE, WEAP_DAMAGE, and bonuses for multiple slays or
 * brands
 */
#define DAMAGE_POWER			5
/**
 * Scale factor for extra power per point of to_h; always divided by two
 * so the effective multiplier is half of what is shown
 */
#define TO_HIT_POWER			3
/**
 * Scale factor for extra power per point of base armour; always divided by
 * two so the effective multiplier is half of what is shown
 */
#define BASE_AC_POWER			2
/**
 * Scale factor for extra power per point of to_a; divided by two so the
 * effective multiplier is half of what is shown; also scales the amount
 * extra power if to_a exceeds HIGH_TO_AC or VERYHIGH_TO_AC
 */
#define TO_AC_POWER			2
/**
 * Assumed value for the maximum blows per turn for a melee weapons; used
 * to rescale the power of launchers and for rescaling the power of an item
 * with extra blows
 */
#define MAX_BLOWS			5
/**
 * Only used when the item has a value of zero for base armour; is the
 * numerator for the scale factor of extra power per 1/10 pound difference
 * between an item's standard weight and an item's weight once curses are
 * included; assumed to not be zero
 */
#define WGT_POWER_NUM_NOBASEAC		1
/**
 * Only used when the item has a value of zero for base armour; is the
 * denominator for the scale factor of extra power per 1/10 pound difference
 * between an item's standard weight and an item's weight once curses are
 * included; value of 50 means that each decrease in weight of 5 pounds will add
 * WGT_POWER_NUM_NOBASEAC to the power; assumed to not be zero
 */
#define WGT_POWER_DEN_NOBASEAC		50
/**
 * Only used when the item has the THROWING flag; is the numerator for the
 * scale factor of extra power per 1/10 pound difference between the item's
 * weight once curses are included and the item's standard weight; since the
 * non-O damage calculations use a damage multiplier of 2 + weight / 12 and
 * the shooting power multiplier for power calculations is 30, use 15 here
 * as throwing is typically less useful than shooting; assumed to not be zero
 */
#define WGT_POWER_NUM_THROW		15
/**
 * Only used when the item has the THROWING flag; is the denominator for the
 * scale factor of extra power per 1/10 pound difference between the item's
 * weight once curses are included and the item's standard weight; since the
 * non-O damage calculations use a damage multiplier of 2 + weight / 12, use
 * 12 here; assumed to not be zero
 */
#define WGT_POWER_DEN_THROW		12

/**
 * Some constants used in randart generation and power calculation
 * - thresholds for limiting to_hit, to_dam and to_ac
 * - fudge factor for rescaling ammo cost
 * (a stack of this many equals a weapon of the same damage output)
 */
/**
 * Extra power to add when an item provides an elemental immunity, has
 * INHIBIT_BLOWS or more extra blows, has INHIBIT_SHOTS or more extra shots, has
 * INHIBIT_MIGHT or more extra shooting might, has INHIBIT_AC or more for to_a,
 * or has sufficient total modifiers; affects counting of artifacts and
 * whether to add an activation in the randart algorithm
 */
#define INHIBIT_POWER			20000
/**
 * Threshold for the number of extra blows that will trigger adding
 * INHIBIT_POWER to the power; in the randart algorithm, a supercharged amount
 * for extra blows is INHIBIT_BLOWS - 1
 */
#define INHIBIT_BLOWS			3
/**
 * Threshold for the amount of extra shooting might that will trigger adding
 * INHIBIT_POWER to the power; in the randart algorithm, a supercharged amount
 * for extra shooting might is INHIBIT_MIGHT - 1
 */
#define INHIBIT_MIGHT			4
/**
 * Threshold for the amount of of extra shots that will trigger adding
 * INHIBIT_POWER to the power, in the randart algorithm, a supercharged amount
 * for extra shots is INHIBIT_SHOTS - 1
 */
#define INHIBIT_SHOTS			21
/**
 * Threshold for to_a that triggers adding additional power; in the randart
 * algorithm, auxiliary increases to to_a are restricted by INHIBIT_WEAK when
 * to_a is greater than HIGH_TO_AC and less than or equal to VERYHIGH_TO_AC
 */
#define HIGH_TO_AC			26
/**
 * Threshold for to_a that triggers adding additional power; in the randart
 * algorithm, auxiliary increases to to_a are restricted by INHIBIT_STRONG when
 * to_a is greater than VERYHIGH_TO_AC
 */
#define VERYHIGH_TO_AC			36
/**
 * Threshold for to_a that triggers adding INHIBIT_POWER to the power
 */
#define INHIBIT_AC			56
/**
 * In the randart algorithm, auxiliary increases to to_h are restricted by
 * INHIBIT_WEAK when to_h is greater than HIGH_TO_HIT and less than or equal to
 * VERYHIGH_TO_HIT
 */
#define HIGH_TO_HIT			16
/**
 * In the randart algorithm, auxiliary increases to to_h are restricted by
 * INHIBIT_STRING when to_h is greater than VERYHIGH_TO_HIT
 */
#define VERYHIGH_TO_HIT			26
/**
 * In the randart algorithm, auxiliary increases to to_d are restricted by
 * INHIBIT_WEAK when to_d is greater than HIGH_TO_DAM and less than or equal to
 * VERYHIGH_TO_DAM; that is the intended behavior, a bug in add_to_dam() means
 * the condition is to_h is greater then HIGH_TO_DAM and to_d is less than or
 * equal to VERYHIGH_TO_DAM
 */
#define HIGH_TO_DAM			16
/**
 * In the randart algorithm, auxiliary increases to to_d are restricted by
 * INHIBIT_STRONG when to_d is greater than VERYHIGH_TO_DAM
 */
#define VERYHIGH_TO_DAM			26
/**
 * In object_value_real(), the initial estimate of the value for ammunition and
 * non-ego lights that burn out is downscaled by this factor; if the result of
 * that is zero, the value is coerced to one
 */
#define AMMO_RESCALER			20


/*** Functions ***/

int32_t object_power(const struct object *obj, bool verbose, ang_file *log_file);
int object_value_real(const struct object *obj, int qty);
int object_value(const struct object *obj, int qty);


#endif /* OBJECT_POWER_H */
