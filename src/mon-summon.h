/**
 * \file mon-summon.h
 * \brief Monster summoning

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

#ifndef MONSTER_SUMMON_H
#define MONSTER_SUMMON_H

#include "monster.h"

/** Linked list entry for a list of monster bases */
struct monster_base_list {
	struct monster_base *base;
	struct monster_base_list *next;
};

/**
 * A type of summon effect
 */
struct summon {
	struct summon *next;
	char *name;			/**< The subtype name an effect of type
						EF_SUMMON will use to access
						this type of summons */
	int message_type;		/**< The MSG_x code from message.h to
						use for messages or sounds
						from this summons */
	bool unique_allowed;		/**< If true, uniques can be summoned */
	struct monster_base_list *bases;/**< Linked list of monster bases that
						can be summoned; if NULL, any
						base may be summoned */
	int race_flag;			/**< If not RF_NONE, a type of monster,
						r, can only be summoned if
						rf_has(r->flags, race_flag) is
						true */
	char *fallback_name;		/**< NULL or the name of the type of
						summons to use if this one
						summons zero monsters */
	int fallback;			/**< -1 or the subtype index for the
						summons to use if this one
						summons zero monsters */
	char *desc;			/**< Brief description of the type
						of monsters summoned; used when
						describing an effect that uses
						this summons */
};

extern struct monster_base *kin_base;
extern struct file_parser summon_parser;

int summon_name_to_idx(const char *name);
int summon_fallback_type(int summon_type);
int summon_message_type(int summon_type);
const char *summon_desc(int type);
int summon_specific(struct loc grid, int lev, int type, bool delay, bool call);
struct monster_race *select_shape(struct monster *mon, int type);

#endif /* MONSTER_SUMMON_H */
