/**
 * \file alloc.h
 * \brief Allocation
 *
 * Copyright (c) 2013 Andi Sidwell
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

#ifndef INCLUDED_ALLOC_H
#define INCLUDED_ALLOC_H

/**
 * An entry for the object/monster allocation functions
 *
 * Pass 1 is determined from allocation information (values configured in
 * the data files without adjustment for situational factors)
 * Pass 2 is determined from allocation restriction
 * Pass 3 is determined from allocation calculation
 */
typedef struct alloc_entry
{
	int index;		/**< The index for the type corresponding to
					this entry; for monster allocation, it
					is the monster race's index */

	int level;		/**< Base dungeon level where this type
					occurs; for monster allocation, it
					is the monster race's level */
	int prob1;		/**< Allocation weight from pass 1 */
	int prob2;		/**< Allocation weight from pass 2 */
	int prob3;		/**< Allocation weight from pass 3 */
} alloc_entry;

#endif
