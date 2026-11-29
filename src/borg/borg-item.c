/**
 * \file borg-item.c
 * \brief definitions of the lists of items the borg is tracking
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

#include "borg-item.h"

#ifdef ALLOW_BORG

#include "../obj-slays.h"
#include "../ui-menu.h"

#include "borg-init.h"
#include "borg-inventory.h"
#include "borg-io.h"
#include "borg-item-val.h"
#include "borg-store.h"


/*
 * Current "inventory"
 */
borg_item *borg_items;

/*
 * Safety arrays for simulating possible worlds
 */

borg_item *safe_items; /* Safety "inventory" */

/*
 * get the items inscription (note)
 */
const char *borg_get_note(const borg_item *item)
{
    if (item->note)
        return item->note;
    return "";
}

/*
 * Send a command to de-inscribe item number "i" .
 */
void borg_deinscribe(int i)
{
    /* Ok to inscribe Slime Molds */
    if (borg_items[i].tval == TV_FOOD
        && borg_items[i].sval == sv_food_slime_mold)
        return;

    /* Label it */
    borg_keypress('}');

    /* Choose from inventory */
    if (i < INVEN_WIELD) {
        /* Choose the item */
        borg_keypress(all_letters_nohjkl[i]);
    }

    /* Choose from equipment */
    else {
        if (i < INVEN_FEET) {
            for (int j = 0; j < INVEN_WIELD; j++) {
                /* Go to equipment (if necessary) */
                if (borg_items[j].iqty && borg_items[j].note[0] == '{') {
                    borg_keypress('/');
                    break;
                }
            }
            /* Choose the item */
            borg_keypress(all_letters_nohjkl[i - INVEN_WIELD]);

        }
        else {
            for (int j = 0; j <= INVEN_FEET; j++) {
                /* Go to quiver (if necessary) */
                if (borg_items[j].iqty && borg_items[j].note[0] == '{') {
                    borg_keypress('|');
                    break;
                }
            }
            /* Choose the item */
            borg_keypress('0' + (i - QUIVER_START));
        }
    }

    /* May ask for a confirmation */
    borg_keypress('y');
    borg_keypress('y');
}

/*
 * helper to give the item weight
 */
int16_t borg_item_weight(borg_item * item)
{
    return item->iqty * item->weight;
}

/*
 * Find all items
 *   Fill out the borg_items array with the current inventory, equipment,
 *  and store items.  Store a backup in safe_items.
 */
void borg_find_all_items(void) {

    /* Find currently worn items */
    borg_equipment();

    /* Find currently carried items */
    borg_inventory();

    /* See what is in the stores */
    borg_notice_store();

    /* save the items.  safe_items, from here on, should never be changed, */
    /* just copied from */
    memcpy(safe_items, borg_items, QUIVER_END * sizeof(borg_item));
}

/*
 * allocate the item arrays
 */
void borg_init_item(void)
{
    if (BORG_BRAND_MAX != z_info->brand_max) {
        borg_note(format(
            "borg init failure BORG_BRAND_MAX (%d) != z_info->brand_max (%d)",
            BORG_BRAND_MAX, z_info->brand_max));
        borg_init_failure = true;
    }
    for (int i = 1; i < BORG_BRAND_MAX; i++) {
        if (brands[i].multiplier == 2) {
            if (brands[i].resist_flag == RF_IM_ACID) {
                if (i != BORG_BRAND_ACID2) {
                    borg_note(
                        format("borg init failure BORG_BRAND_ACID2 (%d) != %d",
                            BORG_BRAND_ACID2, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_ELEC) {
                if (i != BORG_BRAND_ELEC2) {
                    borg_note(
                        format("borg init failure BORG_BRAND_ELEC2 (%d) != %d",
                            BORG_BRAND_ELEC2, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_FIRE) {
                if (i != BORG_BRAND_FIRE2) {
                    borg_note(
                        format("borg init failure BORG_BRAND_FIRE2 (%d) != %d",
                            BORG_BRAND_FIRE2, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_POIS) {
                if (i != BORG_BRAND_POIS2) {
                    borg_note(
                        format("borg init failure BORG_BRAND_POIS2 (%d) != %d",
                            BORG_BRAND_POIS2, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_COLD)
            {
                if (i != BORG_BRAND_COLD2) {
                    borg_note(
                        format("borg init failure BORG_BRAND_COLD2 (%d) != %d",
                            BORG_BRAND_COLD2, i));
                    borg_init_failure = true;
                }
            }
            else
            {
                borg_note(format("borg init failure unknown brand %d", i));
                borg_init_failure = true;
            }
        } else if (brands[i].multiplier == 3) {
            if (brands[i].resist_flag == RF_IM_ACID) {
                if (i != BORG_BRAND_ACID3) {
                    borg_note(
                        format("borg init failure BORG_BRAND_ACID3 (%d) != %d",
                            BORG_BRAND_ACID3, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_ELEC) {
                if (i != BORG_BRAND_ELEC3) {
                    borg_note(
                        format("borg init failure BORG_BRAND_ELEC3 (%d) != %d",
                            BORG_BRAND_ELEC3, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_FIRE) {
                if (i != BORG_BRAND_FIRE3) {
                    borg_note(
                        format("borg init failure BORG_BRAND_FIRE3 (%d) != %d",
                            BORG_BRAND_FIRE3, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_POIS) {
                if (i != BORG_BRAND_POIS3) {
                    borg_note(
                        format("borg init failure BORG_BRAND_POIS3 (%d) != %d",
                            BORG_BRAND_POIS3, i));
                    borg_init_failure = true;
                }
            } else if (brands[i].resist_flag == RF_IM_COLD) {
                if (i != BORG_BRAND_COLD3) {
                    borg_note(
                        format("borg init failure BORG_BRAND_COLD3 (%d) != %d",
                            BORG_BRAND_COLD3, i));
                    borg_init_failure = true;
                }
            } else {
                borg_note(format("borg init failure unknown brand %d", i));
                borg_init_failure = true;
            }
        } else {
            borg_note(format("borg init failure unknown brand %s multiplier %d",
                brands[i].name, brands[i].multiplier));
            borg_init_failure = true;
        }
    }

    /*** Item/Ware arrays ***/

    /* Make the inventory array */
    borg_items = mem_zalloc(QUIVER_END * sizeof(borg_item));

    /* Make the "safe" inventory array */
    safe_items = mem_zalloc(QUIVER_END * sizeof(borg_item));
}

/*
 * free the item arrays
 */
void borg_free_item(void)
{
    /*** Item/Ware arrays ***/

    if (safe_items) {
        mem_free(safe_items);
        safe_items = NULL;
    }
    if (borg_items) {
        mem_free(borg_items);
        borg_items = NULL;
    }
}

#endif
