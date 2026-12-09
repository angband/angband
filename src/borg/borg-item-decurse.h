/**
 * \file borg-item-decurse.h
 * \brief Declarations for the borg using Remove Curse
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 * Copyright (c) 2007-9 Andi Sidwell, Chris Carr, Ed Graham, Erik Osheim
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband License":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#ifndef INCLUDED_BORG_DECURSE_H
#define INCLUDED_BORG_DECURSE_H

/*
 * must be included before ALLOW_BORG to avoid empty compilation unit
 */
#include "../angband.h"

#ifdef ALLOW_BORG

/*
 * Remove Curse swap armour
 */
extern bool borg_decurse_armour(void);

/*
 * Remove Curse swap weapon
 */
extern bool borg_decurse_weapon(void);

/*
 * Remove Curse any
 */
extern bool borg_decurse_any(void);

#endif
#endif
