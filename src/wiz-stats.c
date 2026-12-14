/**
 * \file wiz-stats.c
 * \brief Statistics collection on dungeon generation
 *
 * Copyright (c) 2008 Andi Sidwell
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *  * Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 *  * Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL
 * THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "angband.h"
#include "cave.h"
#include "cmds.h"
#include "effects.h"
#include "game-input.h"
#include "generate.h"
#include "init.h"
#include "mon-make.h"
#include "mon-predicate.h"
#include "monster.h"
#include "obj-init.h"
#include "obj-pile.h"
#include "obj-randart.h"
#include "obj-slays.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "object.h"
#include "player-quest.h"
#include "ui-command.h"
#include "wizard.h"
#include <math.h>

/**
 * The stats programs here will provide information on the dungeon, the monsters
 * in it, and the items that they drop.  Statistics are gotten from a given
 * level by generating a new level, collecting all the items (noting if they
 * were generated in a vault).  Then all non-unique monsters are killed and
 * their stats are tracked.
 * The items from these monster drops are then collected and analyzed.  Lastly,
 * all unique monsters are killed, and their drops are analyzed.  In this way,
 * it is possible to separate unique drops and normal monster drops.
 *
 * There are two options for simulating the entirety of the dungeon.  There is
 * a "diving" option that begins each level with all artifacts and uniques
 * available; and there is a "level-clearing" option that simulates all 100
 * levels of the dungeon, removing artifacts and uniques as they are
 * discovered/killed.  "diving" option only catalogues every 5 levels.
 *
 * At the end of the "level-clearing" log file, extra post-processing is done
 * to find the mean and standard deviation for the level you are likely to
 * first gain an item with a key resistance or item.
 *
 * In addition to these sims there is a shorter sim that tests for dungeon
 * connectivity.
*/

#ifdef USE_STATS

/*** Statsgen ***/

/**
 * This is the maximum size of arrays used to track results from each trial:
 * keep at most TRIES_LIMIT or the number of trials, whichever is smaller.
 */
#define TRIES_LIMIT 500

/** Store the information about a tval that represents books. */
struct book_tval {
	uint32_t *ids;	/**< the kind indices for the books with this tval in
				ascending order */
	int tval;	/**< the tval */
	int ind;	/**< mapping of the first book with this tval to
				[0, total number of book kinds - 1] */
	int kind_count;	/**< number of kinds of books with this tval */
};

/** Store how kinds of books are tracked in the statistics arrays. */
struct book_lookup {
	struct book_tval *tvals;	/**< tvals for which tval_is_book_k()
						is true; in monotonically
						increasing order in both tval
						and ind */
	const struct object_kind **rev;	/**< reverse lookup:  rev[i], where i
						is in [0, total number of book
						kinds - 1], points to the kind
						for the ith book in the
						statistics arrays */
	int tval_count;			/**< total number of tvals that are
						books */
	int book_count;			/**< total number of kinds of books */
};

/**
 * Groups of item classes that have separate storage in struct collect_results
 */
typedef enum stgrp_code {
	STGRP_GENERAL,	/**< item class index is in [0, ST_END - 1] or [0,
				ST_FF_END - 1] and storage is in
				collect_result's stat_all or stat_ff_all */
	STGRP_BOOK,	/**< item class index is in [0, total number of book
				kinds - 1] and storage is in collect_result's
				stat_book or stat_ff_book */
} stgrp_code;

/**
 * Classes of items to count
 */
typedef enum stat_code {
	ST_EQUIPMENT = 0,
	ST_FA_EQUIPMENT,
	ST_SI_EQUIPMENT,
	ST_RESIST_EQUIPMENT,
	ST_RBASE_EQUIPMENT,
	ST_RPOIS_EQUIPMENT,
	ST_RNEXUS_EQUIPMENT,
	ST_RBLIND_EQUIPMENT,
	ST_RCONF_EQUIPMENT,
	ST_SPEED_EQUIPMENT,
	ST_TELEP_EQUIPMENT,
	ST_ARMORS,
	ST_BAD_ARMOR,
	ST_AVERAGE_ARMOR,
	ST_GOOD_ARMOR,
	ST_STR_ARMOR,
	ST_INT_ARMOR,
	ST_WIS_ARMOR,
	ST_DEX_ARMOR,
	ST_CON_ARMOR,
	ST_CURSED_ARMOR,
	ST_WEAPONS,
	ST_BAD_WEAPONS,
	ST_AVERAGE_WEAPONS,
	ST_GOOD_WEAPONS,
	ST_SLAY_WEAPONS,
	ST_SLAYEVIL_WEAPONS,
	ST_KILL_WEAPONS,
	ST_BRAND_WEAPONS,
	ST_WESTERNESSE_WEAPONS,
	ST_DEFENDER_WEAPONS,
	ST_GONDOLIN_WEAPONS,
	ST_HOLY_WEAPONS,
	ST_XTRABLOWS_WEAPONS,
	ST_TELEP_WEAPONS,
	ST_HUGE_WEAPONS,
	ST_ENDGAME_WEAPONS,
	ST_MORGUL_WEAPONS,
	ST_BOWS,
	ST_BAD_BOWS,
	ST_AVERAGE_BOWS,
	ST_GOOD_BOWS,
	ST_VERYGOOD_BOWS,
	ST_XTRAMIGHT_BOWS,
	ST_XTRASHOTS_BOWS,
	ST_BUCKLAND_BOWS,
	ST_TELEP_BOWS,
	ST_CURSED_BOWS,
	ST_POTIONS,
	ST_GAINSTAT_POTIONS,
	ST_HEALING_POTIONS,
	ST_BIGHEAL_POTIONS,
	ST_RESTOREMANA_POTIONS,
	ST_SCROLLS,
	ST_ENDGAME_SCROLLS,
	ST_ACQUIRE_SCROLLS,
	ST_RODS,
	ST_UTILITY_RODS,
	ST_TELEPOTHER_RODS,
	ST_DETECTALL_RODS,
	ST_ENDGAME_RODS,
	ST_STAVES,
	ST_SPEED_STAVES,
	ST_DESTRUCTION_STAVES,
	ST_KILL_STAVES,
	ST_ENDGAME_STAVES,
	ST_WANDS,
	ST_TELEPOTHER_WANDS,
	ST_RINGS,
	ST_SPEEDS_RINGS,
	ST_STAT_RINGS,
	ST_RPOIS_RINGS,
	ST_FA_RINGS,
	ST_SI_RINGS,
	ST_BRAND_RINGS,
	ST_ELVEN_RINGS,
	ST_ONE_RINGS,
	ST_CURSED_RINGS,
	ST_AMULETS,
	ST_WIS_AMULETS,
	ST_TELEP_AMULETS,
	ST_ENDGAME_AMULETS,
	ST_CURSED_AMULETS,
	ST_AMMO,
	ST_BAD_AMMO,
	ST_AVERAGE_AMMO,
	ST_GOOD_AMMO,
	ST_BRANDSLAY_AMMO,
	ST_VERYGOOD_AMMO,
	ST_AWESOME_AMMO,
	ST_SLAYEVIL_AMMO,
	ST_HOLY_AMMO,
	ST_BOOKS,
	ST_END
} stat_code;

struct stat_data {
	stat_code st;
	const char *name;
};

/**
 * Classes of items for which we want to find the level where it is most likely
 * to be first found
 */
typedef enum stat_first_find {
	ST_FF_FA = 0,
	ST_FF_SI,
	ST_FF_RPOIS,
	ST_FF_RNEXUS,
	ST_FF_RCONF,
	ST_FF_RBLIND,
	ST_FF_TELEP,
	ST_FF_END
} stat_first_find;

struct stat_ff_data {
	stat_first_find st_ff;
	const char *name;
};

/**
 * Hold results for first find tracking.
 */
struct first_find_arrays {
	int *level;	/**< level[i] is the first level where the item class,
				i / tries_lim, (that will either be in
				[0, ST_FF_END - 1] or [0, total number of book
				kinds - 1]) for trial i % tries_lim */
	int *count;	/**< count[i] is the number of iterations where the item
				class, i / max_lvl, (that will either be in
				[0, ST_FF_END - 1] or [0, total number of book
				kinds - 1]) was found on level i % max_lvl */
	bool *yet;	/**< yet[i] is whether the ith item class (i is
				either in [0, ST_FF_END - 1] or [0, total
				number of book kinds - 1] has been found yet
				at the current level in the current trial */
};

/**
 * Hold the results while stats_collect() runs.
 *
 * Note that for the per-level array members, a reference to level index is for
 * the clearing case.  In the diving case, the level index will be zero and that
 * represents the current level, i.e. player->depth.
 */
struct collect_results {
	ang_file *log;	/**< where results are logged */
	int *art_it;	/**< art_it[i] is the total number of artifacts found in
				trial i, i in [0, tries_lim - 1] */
	double *gold_total;	/**< gold_total[i] is the average amount of
					gold, across all trials, found on
					level i */
	double *gold_floor;	/**< gold_floor[i] is the average amount of
					gold, across all trials, found on the
					floor on level i */
	double *gold_mon;	/**< gold_mon[i] is the average amount of gold,
					across all trials, dropped by monsters
					on level i */
	double *stat_all;	/**< stat_all[i] is the average number found,
					across all trials, for the group of
					items, (i / 3) % ST_END, on level
					i / (3 * ST_END); the sources of items
					included in that average are all
					sources if i % 3 is 0, monster drops
					if i % 3 is 1, or items on vault floors
					if i % 3 is 2 */
	struct first_find_arrays stat_ff_all;
				/**< first find tracking for item classes in
					[0, ST_FF_END - 1] */
	double *stat_book;	/**< stat_book[i] is the average number found,
					across all trials, for the kind of book
					with index, (i / 3) % total number of
					book kinds, on level i / (3 * total
					number of book kinds); the source of
					books included in that average are all
					sources if i % 3 is 0, monster drops
					if i % 3 is 1, or books on vault floors
					if i % 3 is 2 */
	struct first_find_arrays stat_ff_book;
				/**< first find tracking for book kinds */
	double *art_total;	/**< art_total[i] is the average number, across
					all trials, of artifacts found on
					level i */
	double *art_spec;	/**< art_spec[i] is the average number, across
					all trials, of artifacts found on level
					i that are lights, amulets, or rings */
	double *art_norm;	/**< art_norm[i] is the average number, across
					all trials, of artifacts found on level
					i that are neither lights, amulets,
					nor rings */
	double *art_shal;	/**< art_shal[i] is the average number, across
					all trials, of artifacts found on level
					i whose alloc_min is less than i - 20 */
	double *art_ave;	/**< art_ave[i] is the average number, across
					all trials, of artifacts found on level
					i whose alloc_min is between i - 20 and
					i, inclusive */
	double *art_ood;	/**< art_ood[i] is the average number, across
					all trials, of artifacts found on level
					i whose alloc_min is greater than i */
	double *art_mon;	/**< art_mon[i] is the average number, across
					all trials, of artifacts found on level
					i which are neither lights, amulets, nor
					rings and were dropped by a monster
					(either unique or not) */
	double *art_uniq;	/**< art_uniq[i] is the average number, across
					all trials, of artifacts found on level
					i which are neither lights, amulets, nor
					rings and were dropped by a unique
					monster */
	double *art_floor;	/**< art_floor[i] is the average number, across
					all trials, of artifacts found on level
					i which are neither lights, amulets,
					nor rings and were on the floor and
					not within a vault */
	double *art_vault;	/**< art_vault[i] is the average number, across
					all trials, of artifacts found on level
					i which are neither lights, amulets,
					nor rings and were on the floor in a
					vault */
	double *art_mon_vault;	/**< art_mon_vault[i] is the average number,
					across all trials, of artifacts found
					on level i which were dropped by
					a monster (either unique or not) from
					a vault */
	double *mon_total;	/**< mon_total[i] is the average number, across
					all trials, of monsters (either unique
					or not) found on level i */
	double *mon_ood;	/**< mon_ood[i] is the average number, across
					all trials, of monsters (either unique
					or not) found on level i whose
					native depth is greater than i and
					less than or equal to i + 10 */
	double *mon_deadly;	/**< mon_deadly[i] is the average number, across
					all trials, of monsters (either unique
					or not) found on level i whose native
					depth is greater than i + 10 */
	double *uniq_total;	/**< uniq_total[i] is the average number, across
					all trials, of unique monsters found
					on level i */
	double *uniq_ood;	/**< uniq_ood[i] is the average number, across
					all trials, of unique monsters found
					on level i whose native depth is greater
					than i and less than or equal to
					i + 10 */
	double *uniq_deadly;	/**< uniq_deadly[i] is the average number,
					across all trials, of unique monsters
					found on level i whose native depth is
					greater than i + 10 */
	struct book_lookup books;	/**< track how books are included in the
						statistics */
	double addval;	/**< 1.0 / number of trials */
	int* slay_evil_inds;	/**< remember which slays are slay evil */
	int max_lvl;	/**< collect statistics for levels 0 to max_lvl - 1 */
	int tries;	/**< number of trials */
	int tries_lim;	/**< MIN(TRIES_LIMIT, tries) */
	int iter;	/**< index, [0, tries - 1], of the current trial */
	bool clearing;	/**< are the trials done in clearing mode */
	bool regen;	/**< are random artifacts regnerated between trials */
};

static const struct stat_data stat_message[] = {
	{ST_EQUIPMENT, "\n ***EQUIPMENT***\n All         "},
	{ST_FA_EQUIPMENT, " Free Action "},
	{ST_SI_EQUIPMENT, " See Invis   "},
	{ST_RESIST_EQUIPMENT, " Low Resist  "},
	{ST_RBASE_EQUIPMENT, " Resist Base "},
	{ST_RPOIS_EQUIPMENT, " Resist Pois "},
	{ST_RNEXUS_EQUIPMENT, " Res. Nexus  "},
	{ST_RBLIND_EQUIPMENT, " Res. Blind  "},
	{ST_RCONF_EQUIPMENT, " Res. Conf.  "},
	{ST_SPEED_EQUIPMENT, " Speed       "},
	{ST_TELEP_EQUIPMENT, " Telepathy   "},
	{ST_ARMORS,  "\n ***ARMOR***\n All         "},
	{ST_BAD_ARMOR, " Bad         "},
	{ST_AVERAGE_ARMOR, " Average     "},
	{ST_GOOD_ARMOR, " Good        "},
	{ST_STR_ARMOR, " +Strength   "},
	{ST_INT_ARMOR, " +Intel.     "},
	{ST_WIS_ARMOR, " +Wisdom     "},
	{ST_DEX_ARMOR, " +Dexterity  "},
	{ST_CON_ARMOR, " +Const.     "},
	{ST_CURSED_ARMOR, " Cursed      "},
	{ST_WEAPONS, "\n ***WEAPONS***\n All         "},
	{ST_BAD_WEAPONS, " Bad         "},
	{ST_AVERAGE_WEAPONS, " Average     "},
	{ST_GOOD_WEAPONS, " Good        "},
	{ST_SLAY_WEAPONS, " Weak Slay   "},
	{ST_SLAYEVIL_WEAPONS, " Slay evil   "},
	{ST_KILL_WEAPONS, " *Slay*      "},
	{ST_BRAND_WEAPONS, " Brand       "},
	{ST_WESTERNESSE_WEAPONS, " Westernesse "},
	{ST_DEFENDER_WEAPONS, " Defender    "},
	{ST_GONDOLIN_WEAPONS, " Gondolin    "},
	{ST_HOLY_WEAPONS, " Holy Avengr "},
	{ST_XTRABLOWS_WEAPONS, " Extra Blows "},
	{ST_TELEP_WEAPONS, " Telepathy   "},
	{ST_HUGE_WEAPONS, " Huge        "},//MoD, SoS and BoC
	{ST_ENDGAME_WEAPONS, " Endgame     "},//MoD, SoS and BoC with slay evil or x2B
	{ST_MORGUL_WEAPONS, " Morgul      "},
	{ST_BOWS, "\n ***LAUNCHERS***\n All         "},
	{ST_BAD_BOWS, " Bad         "},
	{ST_AVERAGE_BOWS, " Average     "},
	{ST_GOOD_BOWS, " Good        "},
	{ST_VERYGOOD_BOWS, " Very Good   "},//Power > 15
	{ST_XTRAMIGHT_BOWS, " Extra might "},
	{ST_XTRASHOTS_BOWS, " Extra shots "},
	{ST_BUCKLAND_BOWS, " Buckland    "},
	{ST_TELEP_BOWS, " Telepathy   "},
	{ST_CURSED_BOWS, " Cursed      "},
	{ST_POTIONS, "\n ***POTIONS***\n All         "},
	{ST_GAINSTAT_POTIONS, " Gain stat   "},//includes *enlight*
	{ST_HEALING_POTIONS, " Healing     "},
	{ST_BIGHEAL_POTIONS, " Big heal    "},//*heal* and life
	{ST_RESTOREMANA_POTIONS, " Rest. Mana  "},
	{ST_SCROLLS, "\n ***SCROLLS***\n All         "},
	{ST_ENDGAME_SCROLLS, " Endgame     "},// destruction, banish, mass banish, rune
	{ST_ACQUIRE_SCROLLS, " Acquire.    "},
	{ST_RODS, "\n ***RODS***\n All         "},
	{ST_UTILITY_RODS, " Utility     "},//treasure location, magic mapping, light, illum
	{ST_TELEPOTHER_RODS, " Tele Other  "},
	{ST_DETECTALL_RODS, " Detect all  "},
	{ST_ENDGAME_RODS, " Endgame     "},//speed, healing
	{ST_STAVES, "\n ***STAVES***\n All         "},
	{ST_SPEED_STAVES, " Speed       "},
	{ST_DESTRUCTION_STAVES, " Destruction "},
	{ST_KILL_STAVES, " Kill        "},//dispel evil, power, holiness
	{ST_ENDGAME_STAVES, " Endgame     "},//healing, magi, banishment
	{ST_WANDS, "\n ***WANDS***\n All         "},
	{ST_TELEPOTHER_WANDS, " Tele Other  "},
	{ST_RINGS, "\n ***RINGS***\n All         "},
	{ST_SPEEDS_RINGS, " Speed       "},
	{ST_STAT_RINGS, " Stat        "},//str, dex, con, int
	{ST_RPOIS_RINGS, " Res. Pois.  "},
	{ST_FA_RINGS, " Free Action "},
	{ST_SI_RINGS, " See Invis.  "},
	{ST_BRAND_RINGS, " Brand       "},
	{ST_ELVEN_RINGS, " Elven       "},
	{ST_ONE_RINGS, " The One     "},
	{ST_CURSED_RINGS, " Cursed      "},
	{ST_RINGS, "\n ***AMULETS***\n All         "},
	{ST_WIS_AMULETS, " Wisdom      "},
	{ST_TELEP_AMULETS, " Telepathy   "},
	{ST_ENDGAME_AMULETS, " Endgame     "},//Trickery, weaponmastery, magi
	{ST_CURSED_AMULETS, " Cursed      "},
	{ST_AMMO, "\n ***AMMO***\n All         "},
	{ST_BAD_AMMO, " Bad         "},
	{ST_AVERAGE_AMMO, " Average     "},
	{ST_GOOD_AMMO, " Good        "},
	{ST_BAD_AMMO, " Brand       "},
	{ST_VERYGOOD_AMMO, " Very Good   "},//seeker or mithril
	{ST_AWESOME_AMMO, " Awesome     "},//seeker, mithril + brand
	{ST_SLAYEVIL_AMMO, " Slay evil   "},
	{ST_HOLY_AMMO, " Holy might  "},
	{ST_BOOKS, "\n ***BOOKS***\n All         "},
	{ST_END, ""}
};

static const struct stat_ff_data stat_ff_message[] = {
	{ST_FF_FA,	"FA     \t"},
	{ST_FF_SI,	"SI     \t"},
	{ST_FF_RPOIS,	"Rpois  \t"},
	{ST_FF_RNEXUS,	"Rnexus \t"},
	{ST_FF_RCONF,	"Rconf  \t"},
	{ST_FF_RBLIND,	"Rblind \t"},
	{ST_FF_TELEP,	"Telep  \t"},
	{ST_FF_END,	""}
};


/**
 * Record the first level we find something.
 *
 * \param st is the index, in [0, ST_FF_END - 1] if gp is STGRP_GENERAL or
 * [0, total number of book kinds - 1] if gp is STGRP_BOOK, for the class of
 * items of interest.
 * \param gp is STGRP_GENERAL if the class of items of interest is stored in
 * stat_ff_all or STGRP_BOOK if the class of items of interest is stored in
 * stat_ff_book.
 * \param lvl is the depth where an item in the class referenced by st was
 * found.  It must be in [0, cr->max_lvl - 1].
 * \param cr points to the storage for the accumulated statistics.
 */
static bool first_find(int st, stgrp_code gp, int lvl,
		struct collect_results *cr)
{
	struct first_find_arrays *a;
	size_t offset;

	assert(lvl >= 0 && lvl < cr->max_lvl);

	/*
	 * Do nothing in the diving case as first find results are unused and,
	 * to save space, the associated storage has not been allocated.
	 */
	if (!cr->clearing) {
		return false;
	}

	switch (gp) {
	case STGRP_GENERAL:
		assert(st >= 0 && st < ST_FF_END);
		a = &cr->stat_ff_all;
		break;

	case STGRP_BOOK:
		assert(st >= 0 && st < cr->books.book_count);
		a = &cr->stat_ff_book;
		break;

	default:
		assert(0);
		return false;
	}

	/*
	 * Mark that an item of this class has been found on this level in
	 * this iteration.
	 */
	if (!a->yet[st]) {
		++a->count[lvl + st * (size_t)cr->max_lvl];
		a->yet[st] = true;
	}

	/* Make sure we are not on an iteration above our array limit. */
	if (cr->iter >= cr->tries_lim) return false;

	/* Make sure we have not already found it earlier in this iteration. */
	offset = cr->iter + st * (size_t)cr->tries_lim;
	if (a->level[offset] < cr->max_lvl) return false;

	/* It is a first find.  Record the depth. */
	a->level[offset] = lvl;
	return true;
}

/**
 * Add the number of drops for a specific class of items.
 *
 * \param st is the index, in [0, ST_END - 1] if gp is STGRP_GENERAL or
 * [0, total number of book kinds - 1] if gp is STGRP_BOOK, for the class of
 * items of interest.
 * \param gp is STGRP_GENERAL if the class of items of interest is stored in
 * st_all or STGRP_BOOK if the class of items of interest is stored in st_book.
 * \param vault is true if the item was found on the floor in a vault or in
 * the possession of a monster from a vault.
 * \param mon is true if the item was dropped by a monster (either unique or
 * not).
 * \param number is the number of items in the drop.
 * \param lvl is the depth where an item in the class referenced by st was
 * found.  It must be in [0, cr->max_lvl - 1].
 * \param cr points to the storage for the accumulated statistics.
 */
static void add_stats(int st, stgrp_code gp, bool vault, bool mon, int number,
		int lvl, struct collect_results *cr)
{
	double *a;
	size_t offset;
	int n;

	switch (gp) {
	case STGRP_GENERAL:
		a = cr->stat_all;
		n = ST_END;
		break;

	case STGRP_BOOK:
		a = cr->stat_book;
		n = cr->books.book_count;
		break;

	default:
		assert(0);
		return;
	}

	assert(st >= 0 && st < n);
	assert(lvl >= 0 && lvl < cr->max_lvl);
	offset = 3 * ((size_t)st
		+ ((cr->clearing) ? n * (size_t)lvl : (size_t)0));

	/* add to the total */
	a[offset] += cr->addval * number;

	if (mon) {
		/* add to the total from monsters */
		a[offset + 1] += cr->addval * number;
	} else if (vault) {
		/* add to the total from vaults */
		a[offset + 2] += cr->addval * number;
	}
}

/**
 * Determine the statistic index for a kind of book.
 *
 * \param k is the kind of interest.
 * \param b points to the data set up by initialize_books().
 * \return -1 if k does not correspond to a kind of book.  Otherwise, return
 * the index, in [0, b->book_count - 1], corresponding to k.
 *
 * Since the number of different tvals and kinds in a tval are generally small,
 * use simpler O(N) searches here rather than O(log(N)) binary searches.
 */
static int get_book_index(const struct object_kind *k,
		const struct book_lookup *b)
{
	int i, j;

	for (i = 0; i < b->tval_count; ++i) {
		if (k->tval == b->tvals[i].tval) {
			for (j = 0; j < b->tvals[i].kind_count; ++j) {
				if (k->kidx == b->tvals[i].ids[j]) {
					return b->tvals[i].ind + j;
				}
			}
			return -1;
		}
	}
	return -1;
}

/**
 * Remember which slays are slay evil.
 */
static void remember_slay_evil(int **inds)
{
	int alloc = 4, count = 0, i;
	int *indices;

	indices = mem_alloc(alloc * sizeof(*indices));
	for (i = 1; i < z_info->slay_max; ++i) {
		if (slays[i].name && slays[i].race_flag == RF_EVIL) {
			if (count == alloc - 1) {
				if (count > INT_MAX - 4 || (size_t)count
						> SIZE_MAX / sizeof(*indices)
						- 4) {
					break;
				}
				alloc += 4;
				indices = mem_realloc(indices, alloc
					* sizeof(&*indices));
			}
			indices[count] = i;
			++count;
		}
	}
	indices[count] = -1;
	*inds = indices;
}

static bool has_slay_evil(const struct object *obj, const int *slay_inds)
{
	int i = 0;

	while (1) {
		if (slay_inds[i] < 0) {
			return false;
		}
		assert(slay_inds[i] < z_info->slay_max);
		if (obj->slays[slay_inds[i]]) {
			return true;
		}
		++i;
	}
}

/**
 * This will get data on an object
 * It gets a lot of stuff, pretty much everything that I
 * thought was reasonable to get.  However, you might have
 * a much different opinion.  Luckily, I tried to make it
 * trivial to add new items to log.
 */
static void get_obj_data(const struct object *obj, int y, int x, bool mon,
		bool uniq, struct collect_results *cr)
{
	bool vault = square_isvault(cave, loc(x, y));
	int number = obj->number;
	int lvl, lvl_ind;
	double gold_temp;

	assert(obj->kind);

	/* get player depth */
	lvl = player->depth;
	assert(lvl >= 0 && lvl < cr->max_lvl);
	lvl_ind = (cr->clearing) ? lvl : 0;

	/* check for some stuff that we will use regardless of type */
	/* originally this was armor, but I decided to generalize it */

	/* wearable */
	if (tval_is_wearable(obj)) {
		add_stats(ST_EQUIPMENT, STGRP_GENERAL, vault, mon, number,
			lvl, cr);
	}
	/* has free action (hack: don't include Inertia)*/
	if (of_has(obj->flags, OF_FREE_ACT) &&
			!(obj->tval == TV_AMULET &&
			strstr(obj->kind->name, "Inertia"))) {
		add_stats(ST_FA_EQUIPMENT, STGRP_GENERAL, vault, mon, number,
			lvl, cr);
		first_find(ST_FF_FA, STGRP_GENERAL, lvl, cr);
	}
	/* has see invis */
	if (of_has(obj->flags, OF_SEE_INVIS)){
		add_stats(ST_SI_EQUIPMENT, STGRP_GENERAL, vault, mon, number,
			lvl, cr);
		first_find(ST_FF_SI, STGRP_GENERAL, lvl, cr);
	}
	/* has at least one basic resist */
	if ((obj->el_info[ELEM_ACID].res_level == 1) ||
			(obj->el_info[ELEM_ELEC].res_level == 1) ||
			(obj->el_info[ELEM_COLD].res_level == 1) ||
			(obj->el_info[ELEM_FIRE].res_level == 1)) {
		add_stats(ST_RESIST_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
	}
	/* has rbase */
	if ((obj->el_info[ELEM_ACID].res_level == 1) &&
			(obj->el_info[ELEM_ELEC].res_level == 1) &&
			(obj->el_info[ELEM_COLD].res_level == 1) &&
			(obj->el_info[ELEM_FIRE].res_level == 1)) {
		add_stats(ST_RBASE_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
	}
	/* has resist poison */
	if (obj->el_info[ELEM_POIS].res_level == 1) {
		add_stats(ST_RPOIS_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
		first_find(ST_FF_RPOIS, STGRP_GENERAL, lvl, cr);
	}
	/* has resist nexus */
	if (obj->el_info[ELEM_NEXUS].res_level == 1) {
		add_stats(ST_RNEXUS_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
		first_find(ST_FF_RNEXUS, STGRP_GENERAL, lvl, cr);
	}
	/* has resist blind */
	if (of_has(obj->flags, OF_PROT_BLIND)) {
		add_stats(ST_RBLIND_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
		first_find(ST_FF_RBLIND, STGRP_GENERAL, lvl, cr);
	}
	/* has resist conf */
	if (of_has(obj->flags, OF_PROT_CONF)) {
		add_stats(ST_RCONF_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
		first_find(ST_FF_RCONF, STGRP_GENERAL, lvl, cr);
	}
	/* has speed */
	if (obj->modifiers[OBJ_MOD_SPEED] != 0) {
		add_stats(ST_SPEED_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
	}
	/* has telepathy */
	if (of_has(obj->flags, OF_TELEPATHY)) {
		add_stats(ST_TELEP_EQUIPMENT, STGRP_GENERAL, vault, mon,
			number, lvl, cr);
		first_find(ST_FF_TELEP, STGRP_GENERAL, lvl, cr);
	}

	switch(obj->tval) {
	case TV_GOLD:
		gold_temp = obj->pval * cr->addval;
		cr->gold_total[lvl_ind] += gold_temp;
		/* From a monster? */
		if (mon || uniq) {
			cr->gold_mon[lvl_ind] += gold_temp;
		} else {
			cr->gold_floor[lvl_ind] += gold_temp;
		}
		break;

	/* armor */
	case TV_BOOTS:
	case TV_GLOVES:
	case TV_HELM:
	case TV_CROWN:
	case TV_SHIELD:
	case TV_CLOAK:
	case TV_SOFT_ARMOR:
	case TV_HARD_ARMOR:
	case TV_DRAG_ARMOR:
		/* do not include artifacts */
		if (obj->artifact) break;

		/* add to armor total */
		add_stats(ST_ARMORS, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		/* check if bad, good, or average */
		if (obj->to_a < 0) {
			add_stats(ST_BAD_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (obj->to_a == 0) {
			add_stats(ST_AVERAGE_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else {
			add_stats(ST_GOOD_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		if (obj->modifiers[OBJ_MOD_STR] != 0) {
			add_stats(ST_STR_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->modifiers[OBJ_MOD_DEX] != 0) {
			add_stats(ST_DEX_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->modifiers[OBJ_MOD_INT] != 0) {
			add_stats(ST_INT_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->modifiers[OBJ_MOD_WIS] != 0) {
			add_stats(ST_WIS_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->modifiers[OBJ_MOD_CON] != 0) {
			add_stats(ST_CON_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		if (obj->curses) {
			add_stats(ST_CURSED_ARMOR, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	/* weapons */
	case TV_DIGGING:
	case TV_HAFTED:
	case TV_POLEARM:
	case TV_SWORD:
		/* do not include artifacts */
		if (obj->artifact) break;

		/* add to weapon total */
		add_stats(ST_WEAPONS, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		/* check if bad, good, or average */
		if (obj->to_h < 0 && obj->to_d < 0) {
			add_stats(ST_BAD_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h == 0 && obj->to_d == 0) {
			add_stats(ST_AVERAGE_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h > 0 && obj->to_d > 0) {
			add_stats(ST_GOOD_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* Egos by name - changes results a little */
		if (obj->ego) {
			if (strstr(obj->ego->name, "of Slay Evil")) {
				add_stats(ST_SLAYEVIL_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			} else if (strstr(obj->ego->name, "of Slay")) {
				add_stats(ST_SLAY_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			} else if (strstr(obj->ego->name, "of *Slay")) {
				add_stats(ST_KILL_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}

			if (strstr(obj->ego->name, "Westernesse")) {
				add_stats(ST_WESTERNESSE_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
			if (strstr(obj->ego->name, "Defender")) {
				add_stats(ST_DEFENDER_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
			if (strstr(obj->ego->name, "Gondolin")) {
				add_stats(ST_GONDOLIN_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
			if (strstr(obj->ego->name, "Avenger")) {
				add_stats(ST_HOLY_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
			if (strstr(obj->ego->name, "Morgul")) {
				add_stats(ST_MORGUL_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
		}

		/* branded weapons */
		if (obj->brands) {
			add_stats(ST_BRAND_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* extra blows */
		if (obj->modifiers[OBJ_MOD_BLOWS] > 0) {
			add_stats(ST_XTRABLOWS_WEAPONS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		}

		/* telepathy */
		if (of_has(obj->flags, OF_TELEPATHY)) {
			add_stats(ST_TELEP_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* is a top of the line weapon */
		if ((obj->tval == TV_HAFTED
				&& strstr(obj->kind->name, "Disruption"))
				|| (obj->tval == TV_POLEARM
				&& strstr(obj->kind->name, "Slicing"))
				|| (obj->tval == TV_SWORD
				&& strstr(obj->kind->name, "Chaos"))) {
			add_stats(ST_HUGE_WEAPONS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);

			if (obj->modifiers[OBJ_MOD_BLOWS] > 0
					|| (obj->slays && has_slay_evil(obj,
					cr->slay_evil_inds))) {
				add_stats(ST_ENDGAME_WEAPONS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
		}
		break;

	/* launchers */
	case TV_BOW:
		/* do not include artifacts */
		if (obj->artifact) break;

		/* add to launcher total */
		add_stats(ST_BOWS, STGRP_GENERAL, vault, mon, number, lvl, cr);

		/* check if bad, average, good, or very good */
		if (obj->to_h < 0 && obj->to_d < 0) {
			add_stats(ST_BAD_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h == 0 && obj->to_d == 0) {
			add_stats(ST_AVERAGE_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h > 0 && obj->to_d > 0) {
			add_stats(ST_GOOD_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h > 15 || obj->to_d > 15) {
			add_stats(ST_VERYGOOD_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* check long bows and xbows for xtra might and/or shots */
		if (obj->pval > 2) {
			if (obj->modifiers[OBJ_MOD_SHOTS] > 0) {
				add_stats(ST_XTRASHOTS_BOWS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
			if (obj->modifiers[OBJ_MOD_MIGHT] > 0) {
				add_stats(ST_XTRAMIGHT_BOWS, STGRP_GENERAL,
					vault, mon, number, lvl, cr);
			}
		}

		/* check for buckland */
		if (obj->pval == 2
				&& kf_has(obj->kind->kind_flags, KF_SHOOTS_SHOTS)
				&& obj->modifiers[OBJ_MOD_MIGHT] > 0
				&& obj->modifiers[OBJ_MOD_SHOTS] > 0) {
			add_stats(ST_BUCKLAND_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* has telep */
		if (of_has(obj->flags, OF_TELEPATHY)) {
			add_stats(ST_TELEP_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		/* is cursed */
		if (obj->curses) {
			add_stats(ST_CURSED_BOWS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	/* potion */
	case TV_POTION:
		/* Add total amounts */
		add_stats(ST_POTIONS, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		/* Stat gain */
		if (strstr(obj->kind->name, "Strength")
				|| strstr(obj->kind->name, "Intelligence")
				|| strstr(obj->kind->name, "Wisdom")
				|| strstr(obj->kind->name, "Dexterity")
				|| strstr(obj->kind->name, "Constitution")) {
			add_stats(ST_GAINSTAT_POTIONS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		} else if (strstr(obj->kind->name, "Augmentation")) {
			/* Augmentation counts as 5 stat gain pots */
			add_stats(ST_GAINSTAT_POTIONS, STGRP_GENERAL, vault,
				mon, number * 5, lvl, cr);
		} else if (strstr(obj->kind->name, "*Enlightenment*")) {
			/* *Enlight* counts as 2 stat pots */
			add_stats(ST_GAINSTAT_POTIONS, STGRP_GENERAL, vault,
				mon, number * 2, lvl, cr);
		} else if (strstr(obj->kind->name, "Restore Mana")) {
			add_stats(ST_RESTOREMANA_POTIONS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		} else if (strstr(obj->kind->name, "Life")
				|| strstr(obj->kind->name, "*Healing*")) {
			add_stats(ST_BIGHEAL_POTIONS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		} else if (strstr(obj->kind->name, "Healing")) {
			add_stats(ST_HEALING_POTIONS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		}
		break;

	/* scrolls */
	case TV_SCROLL:
		/* add total amounts */
		add_stats(ST_SCROLLS, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		if (strstr(obj->kind->name, "Banishment")
				|| strstr(obj->kind->name, "Mass Banishment")
				|| strstr(obj->kind->name, "Rune of Protection")
				|| strstr(obj->kind->name, "*Destruction*")) {
			add_stats(ST_ENDGAME_SCROLLS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Acquirement")) {
			add_stats(ST_ACQUIRE_SCROLLS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "*Acquirement*")) {
			/* do the effect of 2 acquires */
			add_stats(ST_ACQUIRE_SCROLLS, STGRP_GENERAL, vault, mon,
				number * 2, lvl, cr);
		}
		break;

	/* rods */
	case TV_ROD:
		/* add to total */
		add_stats(ST_RODS, STGRP_GENERAL, vault, mon, number, lvl, cr);

		if (strstr(obj->kind->name, "Treasure Location")
				|| strstr(obj->kind->name, "Magic Mapping")
				|| strstr(obj->kind->name, "Illumination")
				|| strstr(obj->kind->name, "Light")) {
			add_stats(ST_UTILITY_RODS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Teleport Other")) {
			add_stats(ST_TELEPOTHER_RODS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Detection")) {
			add_stats(ST_DETECTALL_RODS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Speed")
				|| strstr(obj->kind->name, "Healing")) {
			add_stats(ST_ENDGAME_RODS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	/* staves */
	case TV_STAFF:
		add_stats(ST_STAVES, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		if (strstr(obj->kind->name, "Speed")) {
			add_stats(ST_SPEED_STAVES, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "*Destruction*")) {
			add_stats(ST_DESTRUCTION_STAVES, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		} else if (strstr(obj->kind->name, "Dispel Evil")
				|| strstr(obj->kind->name, "Power")
				|| strstr(obj->kind->name, "Holiness")) {
			add_stats(ST_KILL_STAVES, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Healing")
				|| strstr(obj->kind->name, "Banishment")
				|| strstr(obj->kind->name, "the Magi")) {
			add_stats(ST_ENDGAME_STAVES, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	case TV_WAND:
		add_stats(ST_WANDS, STGRP_GENERAL, vault, mon, number, lvl, cr);
		if (strstr(obj->kind->name, "Teleport Other")) {
			add_stats(ST_TELEPOTHER_WANDS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		}
		break;

	case TV_RING:
		add_stats(ST_RINGS, STGRP_GENERAL, vault, mon, number, lvl, cr);

		/* is it cursed */
		if (obj->curses) {
			add_stats(ST_CURSED_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (strstr(obj->kind->name, "Speed")) {
			add_stats(ST_SPEEDS_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Strength")
				|| strstr(obj->kind->name, "Intelligence")
				|| strstr(obj->kind->name, "Dexterity")
				|| strstr(obj->kind->name, "Constitution")) {
			add_stats(ST_STAT_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Resist Poison")) {
			add_stats(ST_RPOIS_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Free Action")) {
			add_stats(ST_FA_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "See invisible")) {
			add_stats(ST_SI_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Flames")
				|| strstr(obj->kind->name, "Ice")
				|| strstr(obj->kind->name, "Acid")
				|| strstr(obj->kind->name, "Lightning")) {
			add_stats(ST_BRAND_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Fire")
				|| strstr(obj->kind->name, "Adamant")
				|| strstr(obj->kind->name, "Firmament")) {
			add_stats(ST_ELVEN_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Power")) {
			add_stats(ST_ONE_RINGS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	case TV_AMULET:
		add_stats(ST_AMULETS, STGRP_GENERAL, vault, mon, number,
			lvl, cr);

		if (strstr(obj->kind->name, "Wisdom")) {
			add_stats(ST_WIS_AMULETS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		} else if (strstr(obj->kind->name, "Magi")
				|| strstr(obj->kind->name, "Trickery")
				|| strstr(obj->kind->name, "Weaponmastery")) {
			add_stats(ST_ENDGAME_AMULETS, STGRP_GENERAL, vault,
				mon, number, lvl, cr);
		} else if (strstr(obj->kind->name, "ESP")) {
			add_stats(ST_TELEP_AMULETS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		/* is cursed */
		if (obj->curses) {
			add_stats(ST_CURSED_AMULETS, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		break;

	case TV_SHOT:
	case TV_ARROW:
	case TV_BOLT:
		add_stats(ST_AMMO, STGRP_GENERAL, vault, mon, number, lvl, cr);

		/* check if bad, average, good */
		if (obj->to_h < 0 && obj->to_d < 0) {
			add_stats(ST_BAD_AMMO, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h == 0 && obj->to_d == 0) {
			add_stats(ST_AVERAGE_AMMO, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}
		if (obj->to_h > 0 && obj->to_d > 0) {
			add_stats(ST_GOOD_AMMO, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		if (obj->ego) {
			add_stats(ST_BRANDSLAY_AMMO, STGRP_GENERAL, vault, mon,
				number, lvl, cr);
		}

		if (strstr(obj->kind->name, "Seeker")
				|| strstr(obj->kind->name, "Mithril")) {
			/* Mithril and seeker ammo */
			add_stats(ST_VERYGOOD_AMMO, STGRP_GENERAL, vault, mon,
				number, lvl, cr);

			/* Ego mithril and seeker ammo */
			if (obj->ego) {
				add_stats(ST_AWESOME_AMMO, STGRP_GENERAL, vault,
					mon, number, lvl, cr);

				if (strstr(obj->ego->name, "of Slay Evil")) {
					add_stats(ST_SLAYEVIL_AMMO,
						STGRP_GENERAL, vault, mon,
						number, lvl, cr);
				}

				if (strstr(obj->ego->name, "of Holy Might")) {
					add_stats(ST_HOLY_AMMO, STGRP_GENERAL,
						vault, mon, number, lvl, cr);
				}
			}
		}
		break;

	default:
		if (tval_is_book_k(obj->kind)) {
			int stind = get_book_index(obj->kind, &cr->books);

			if (stind >= 0) {
				add_stats(ST_BOOKS, STGRP_GENERAL, vault, mon,
					number, lvl, cr);
				add_stats(stind, STGRP_BOOK, vault, mon,
					number, lvl, cr);
				first_find(stind, STGRP_BOOK, lvl, cr);
			} else {
				msg("Unrecognized book: %s", obj->kind->name);
			}
		}
		break;
	}

	/* check to see if we have an artifact */
	if (obj->artifact) {
		const struct artifact *art = obj->artifact;

		/* add to artifact level total */
		cr->art_total[lvl_ind] += cr->addval;

		/* add to the artifact iteration total */
		if (cr->iter < cr->tries_lim) {
			cr->art_it[cr->iter]++;
		}

		//debugging, print out that we found the artifact
		//msg("Found artifact %s", art->name);

		/* artifact is shallow */
		if (art->alloc_min < lvl - 20) {
			cr->art_shal[lvl_ind] += cr->addval;
		}

		/* artifact is close to the player depth */
		if (art->alloc_min >= lvl - 20 && art->alloc_min <= lvl) {
			cr->art_ave[lvl_ind] += cr->addval;
		}

		/* artifact is out of depth */
		if (art->alloc_min > lvl) {
			cr->art_ood[lvl_ind] += cr->addval;
		}

		/* check to see if it's a special artifact */
		if (obj->tval == TV_LIGHT || obj->tval == TV_AMULET
				|| obj->tval == TV_RING) {
			/* increment special artifact counter */
			cr->art_spec[lvl_ind] += cr->addval;
		} else {
			/* increment normal artifacts */
			cr->art_norm[lvl_ind] += cr->addval;

			/* did it come from a monster? */
			if (mon) cr->art_mon[lvl_ind] += cr->addval;

			/* did it come from a unique? */
			if (uniq) cr->art_uniq[lvl_ind] += cr->addval;

			/* was it in a vault? */
			if (vault) {
				/* did a monster drop it ?*/
				if (mon || uniq) {
					cr->art_mon_vault[lvl_ind] +=
						cr->addval;
				} else {
					cr->art_vault[lvl_ind] += cr->addval;
				}
			} else {
				/* was it just lyin' on the floor? */
				if (!uniq && !mon) {
					cr->art_floor[lvl_ind] += cr->addval;
				}
			}
		}
		/* preserve the artifact */
		if (!cr->clearing) {
			mark_artifact_created(art, false);
		}
	}
}



/*
 * A rewrite of monster death that gets rid of some features
 * that we don't want to deal with:  namely, no notifying the
 * player.
 *
 * It also replaces drop near with a new function that drops all
 * the items on the exact square that the monster was on.
 */
static void monster_death_stats(int m_idx, struct collect_results *cr)
{
	struct object *obj;
	struct monster *mon;
	bool uniq;

	assert(m_idx > 0);
	mon = cave_monster(cave, m_idx);

	uniq = monster_is_unique(mon);

	/* Mimicked objects will have already been counted as floor objects */
	mon->mimicked_obj = NULL;

	/* Drop objects being carried */
	obj = mon->held_obj;
	while (obj) {
		struct object *next = obj->next;

		/* Object no longer held */
		obj->held_m_idx = 0;

		/* Get data */
		get_obj_data(obj, mon->grid.y, mon->grid.x, true, uniq, cr);

		/* Delete the object */
		delist_object(cave, obj);
		object_delete(cave, player->cave, &obj);

		/* Next */
		obj = next;
	}

	/* Forget objects */
	mon->held_obj = NULL;
}



/**
 * This will collect stats on a monster avoiding all unique monsters.
 * Afterwards it will kill the monsters.
 */
static bool stats_monster(struct monster *mon, int i,
		struct collect_results *cr)
{
	/* get player depth */
	int lvl = player->depth, lvl_ind;

	assert(lvl >= 0 && lvl < cr->max_lvl);
	lvl_ind = (cr->clearing) ? lvl : 0;

	/* Increment monster count */
	cr->mon_total[lvl_ind] += cr->addval;

	/* Increment unique count if appropriate */
	if (monster_is_unique(mon)) {
		/* add to total */
		cr->uniq_total[lvl_ind] += cr->addval;

		/* kill the unique if we're in clearing mode */
		if (cr->clearing) mon->race->max_num = 0;

		/* debugging print that we killed it
		msg("Killed %s", mon->race->name); */
	}

	/* Is it mostly dangerous (10 levels ood or less)? */
	if (mon->race->level > lvl && mon->race->level <= lvl + 10) {
		cr->mon_ood[lvl_ind] += cr->addval;

		if (monster_is_unique(mon)) {
			cr->uniq_ood[lvl_ind] += cr->addval;
		}
	}

	/* Is it deadly? */
	if (mon->race->level > lvl + 10) {
		cr->mon_deadly[lvl_ind] += cr->addval;

		if (monster_is_unique(mon)) {
			cr->uniq_deadly[lvl_ind] += cr->addval;
		}
	}

	/* Generate treasure */
	monster_death_stats(i, cr);

	/* remove the monster */
	delete_monster_idx(cave, i);

	/* success */
	return true;
}


/**
 * Print heading info for the file
 */
static void print_heading(struct collect_results *cr)
{
	/* PRINT INFO STUFF */
	file_putf(cr->log, " This is a Monte Carlo simulation, results are "
		"arranged by level\n");
	file_putf(cr->log, " Monsters:  OOD means between 1 and 10 levels "
		"deep, deadly is more than\n");
	file_putf(cr->log, "            10 levels deep\n");
	file_putf(cr->log, " Artifacts: info on artifact location (vault, "
		"floor, etc)\n");
	file_putf(cr->log, "            do not include special artifacts, "
		"only weapons and armor\n");
	file_putf(cr->log, " Weapons  : Big dice weapons are either BoC, "
		"SoS, or Mod.  Endgame\n");
	file_putf(cr->log, "            weapons, are one of the above with "
		"xblows or slay evil\n");
	file_putf(cr->log, " Launchers: xtra shots and xtra might are only "
		"logged for x3 or\n");
	file_putf(cr->log, "            better.  Very good has +to hit or "
		"+to dam > 15\n");
	file_putf(cr->log, " Amulets:   Endgame amulets are trickery, "
		"weaponmaster and magi\n");
	file_putf(cr->log, " Armor:     Low resist armor may have more than "
		"one basic resist (acid,\n");
	file_putf(cr->log, "            elec, fire, cold) but not all.\n");
	file_putf(cr->log, " Potions:   Aug counts as 5 potions, *enlight* "
		"as 2.  Healing potions are\n");
	file_putf(cr->log, "            only *Healing* and Life\n");
	file_putf(cr->log, " Scrolls:   Endgame scrolls include *Dest*, "
		"Rune, MBan and Ban\n");
	file_putf(cr->log, "            *Acq* counts as two Acq "
		"scrolls\n");
	file_putf(cr->log, " Rods:      Utility rods: treasure location, "
		"magic mapping, light, illum\n");
	file_putf(cr->log, "            Endgame rods: Speed, Healing\n");
	file_putf(cr->log, " Staves:    Kill staves: dispel evil, power, "
		"holiness.\n");
	file_putf(cr->log, "            Power staves: healing, magi, "
		"banishment\n");
}

/**
 * Print all the stats for each level
 */
static void print_stats(int lvl, struct collect_results *cr)
{
	int i, lvl_ind;

	assert(lvl >= 0 && lvl < cr->max_lvl);
	lvl_ind = (cr->clearing) ? lvl : 0;

	/* print level heading */
	file_putf(cr->log, "\n");
	file_putf(cr->log, "******** LEVEL %d , %d tries*********\n", lvl,
		cr->tries);
	file_putf(cr->log, "\n");

	/* print gold info */
	file_putf(cr->log, " GOLD INFO\n");
	file_putf(cr->log, " Gold total: %f\n", cr->gold_total[lvl_ind]);
	file_putf(cr->log, " Gold monster: %f\n", cr->gold_mon[lvl_ind]);
	file_putf(cr->log, " Gold floor: %f\n", cr->gold_floor[lvl_ind]);

	/* print monster heading */
	file_putf(cr->log, " MONSTER INFO\n");
	file_putf(cr->log, " Total monsters: %f OOD: %f Deadly: %f\n",
		cr->mon_total[lvl_ind], cr->mon_ood[lvl_ind],
		cr->mon_deadly[lvl_ind]);
	file_putf(cr->log, " Unique monsters: %f OOD: %f Deadly: %f\n",
		cr->uniq_total[lvl_ind], cr->uniq_ood[lvl_ind],
		cr->uniq_deadly[lvl_ind]);

	/* print artifact heading */
	file_putf(cr->log, "\n ARTIFACT INFO\n");

	/* basic artifact info */
	file_putf(cr->log, " Total artifacts: %f  Special artifacts: %f  "
		"Weapons/armor: %f\n", cr->art_total[lvl_ind],
		cr->art_spec[lvl_ind], cr->art_norm[lvl_ind]);

	/* artifact depth info */
	file_putf(cr->log, " Shallow: %f  Average: %f  Ood: %f\n",
		cr->art_shal[lvl_ind], cr->art_ave[lvl_ind],
		cr->art_ood[lvl_ind]);

	/* more advanced info */
	file_putf(cr->log, " From vaults: %f  From floor (no vault): %f\n",
		cr->art_vault[lvl_ind], cr->art_floor[lvl_ind]);
	file_putf(cr->log, " Uniques: %f  Monsters: %f  Vault denizens: %f\n",
		cr->art_uniq[lvl_ind], cr->art_mon[lvl_ind],
		cr->art_mon_vault[lvl_ind]);

	for (i = 0; i < ST_END; i++) {
		size_t offset = 3 * ((size_t)i + ST_END * (size_t)lvl_ind);

		file_putf(cr->log, "%s%f From Monsters: %f In Vaults: %f\n",
			stat_message[i].name, cr->stat_all[offset],
			cr->stat_all[offset + 1], cr->stat_all[offset + 2]);
	}
	for (i = 0; i < cr->books.book_count; i++) {
		size_t offset = 3 * ((size_t)i + cr->books.book_count
			* (size_t)lvl_ind);

		if (i == 0 || cr->books.rev[i]->tval
				!= cr->books.rev[i - 1]->tval) {
			file_putf(cr->log, " %s\n",
				tval_find_name(cr->books.rev[i]->tval));
		}
		file_putf(cr->log, " %11.11s %f From Monsters: %f In "
			"Vaults: %f\n", cr->books.rev[i]->name,
			cr->stat_book[offset], cr->stat_book[offset + 1],
			cr->stat_book[offset + 2]);
	}
}

/**
 * Compute and print the mean and standard deviation for an array of known size
 */
static void mean_and_stdv(const int *array, int n, ang_file *log)
{
	int iavg, ivar;
	struct my_rational favg, fvar;
	double avg, stdev;

	/* Get the statistics. */
	iavg = mean(array, n, &favg);
	avg = (double)iavg + (double)favg.n / (double)favg.d;
	ivar = variance(array, n, false, false, &fvar);
	stdev = sqrt((double)ivar + (double)fvar.n / (double)fvar.d);

	/* Print to file */
	file_putf(log, "        mean: %f  std-dev: %f\n", avg, stdev);
}

/**
 * Calculated the probability of finding an item by a specific level,
 * and print it to the output file
 *
 * This can only generate useful results in the clearing case.  For the
 * diving case, we do not retain the per-level counts necessary.
 */
static void prob_of_find(int st, stgrp_code gp,
		const struct collect_results *cr)
{
	int lvl, tmpcount;
	const int *counts;
	double pnot = 1.0;
	const char *prefix = "";

	assert(cr->clearing);

	switch (gp) {
	case STGRP_GENERAL:
		assert(st >= 0 && st < ST_FF_END);
		counts = cr->stat_ff_all.count;
		break;

	case STGRP_BOOK:
		assert(st >= 0 && st < cr->books.book_count);
		counts = cr->stat_ff_book.count;
		break;

	default:
		assert(0);
		return;
	}
	counts += st * (size_t)cr->max_lvl;

	/* Skip town level */
	for (lvl = 1, tmpcount = 0; lvl < cr->max_lvl; lvl++) {
		double pnot_lvl;

		assert(counts[lvl] >= 0 && counts[lvl] <= cr->tries
			&& cr->tries > 0);
		pnot_lvl = (cr->tries - counts[lvl]) / (double)cr->tries;
		pnot *= pnot_lvl;

		/* Increase count to 5 */
		tmpcount++;

		/* Print output every 5 levels */
		if (tmpcount == 5) {
			/* print it */
			file_putf(cr->log, "%s%f", prefix, 1.0 - pnot);
			prefix = " \t";

			/* reset temp counter */
			tmpcount = 0;
		}
	}

	/* Put a new line in prep of next entry */
	file_putf(cr->log, "\n");
 }

/**
 * Post process select items.
 *
 * This can only generate useful results in the clearing case.  For the
 * diving case, we do not retain the per-level counts necessary.
 *
 * The mean and standard deviation for the level of the first find treat cases
 * where an item of the class was never found as if it was found on the level,
 * cr->max_lvl.  A better implementation would be to exclude those cases from
 * the mean and standard deviation and report the number of exclusions if there
 * were any.
 */
static void post_process_stats(struct collect_results *cr)
{
	double arttot;
	int i,k;

	assert(cr->clearing);

	/* Output a title */
	file_putf(cr->log, "\n");
	file_putf(cr->log, "***** POST PROCESSING *****\n");
	file_putf(cr->log, "\n");
	file_putf(cr->log, "Item ");
	for (k = 5; k < cr->max_lvl; k += 5) {
		file_putf(cr->log, "%s%d", (k == 5) ? "\t" : "\t\t", k);
	}
	file_putf(cr->log, "\n");
	for (i = 0; i < ST_FF_END; i++) {
		file_putf(cr->log, "%s", stat_ff_message[i].name);
		prob_of_find(i, STGRP_GENERAL, cr);
		mean_and_stdv(cr->stat_ff_all.level + i * (size_t)cr->tries_lim,
			cr->tries_lim, cr->log);
	}
	for (i = 0; i < cr->books.book_count; ++i) {
		if (i == 0 || cr->books.rev[i]->tval
				!= cr->books.rev[i - 1]->tval) {
			file_putf(cr->log, "%s\n",
				tval_find_name(cr->books.rev[i]->tval));
		}
		file_putf(cr->log, "%6.6s \t", cr->books.rev[i]->name);
		prob_of_find(i, STGRP_BOOK, cr);
		mean_and_stdv(cr->stat_ff_book.level + i
			* (size_t)cr->tries_lim, cr->tries_lim, cr->log);
	}

	/* Print artifact total */
	arttot = 0.0;
	for (k = 0; k < cr->max_lvl; k++) {
		arttot += cr->art_total[k];
	}
	file_putf(cr->log, "\n");
	file_putf(cr->log, "Total number of artifacts found %f\n", arttot);
	mean_and_stdv(cr->art_it, cr->tries_lim, cr->log);
}



/**
 * Scans the dungeon for objects
 */
static void scan_for_objects(struct collect_results *cr)
{
	int y, x;

	for (y = 1; y < cave->height - 1; y++) {
		for (x = 1; x < cave->width - 1; x++) {
			struct loc grid = loc(x, y);
			struct object *obj;

			while ((obj = square_object(cave, grid))) {
				/* Get data on the object */
				get_obj_data(obj, y, x, false, false, cr);

				/* Delete the object */
				square_delete_object(cave, grid, obj, false, false);
			}
		}
	}
}

/**
 * This will scan the dungeon for monsters and then kill each
 * and every last one.
 */
static void scan_for_monsters(struct collect_results *cr)
{
	int i;

	/* Go through the monster list */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Skip dead monsters */
		if (!mon->race) continue;

		stats_monster(mon, i, cr);
	}
}

/**
 * This is the entry point for generation statistics.
 */
static void stats_collect_level(struct collect_results *cr)
{
	/* Make a dungeon */
	prepare_next_level(player);

	/* Scan for objects, these are floor objects */
	scan_for_objects(cr);

	/* Get stats (and kill) all non-unique monsters */
	scan_for_monsters(cr);
}

/**
 * This code will go through the artifact list and make each artifact
 * uncreated so that our sim player can find them again!
 */
static void uncreate_all_artifacts(void)
{
	int i;

	/* Loop through artifacts */
	for (i = 0; z_info && i < z_info->a_max; i++) {
		mark_artifact_created(&a_info[i], false);
	}
}

/**
 * This will revive all the uniques so the sim player
 * can kill them again.
 */
static void revive_uniques(void)
{
	int i;

	for (i = 1; i < z_info->r_max - 1; i++) {
		/* Get the monster info */
		struct monster_race *race = &r_info[i];

		/* Revive the unique monster */
		if (rf_has(race->flags, RF_UNIQUE)) race->max_num = 1;
	}
}

/**
 * Set each element of an array of ints with n elements to v.
 */
static void stats_iinit(int *a, size_t n, int v)
{
	size_t i;

	for (i = 0; i < n; ++i) {
		a[i] = v;
	}
}

/**
 * Set each element of an array of doubles with n elements to zero.
 */
static void stats_dzero(double *a, size_t n)
{
	size_t i;

	for (i = 0; i < n; ++i) {
		a[i] = 0.0;
	}
}

/**
 * Set per-level counters for stats_collect() to zero.
 */
static void stats_reset_level_counters(struct collect_results *cr)
{
	int level_alloc = (cr->clearing) ? cr->max_lvl : 1;

	stats_dzero(cr->gold_total, level_alloc);
	stats_dzero(cr->gold_floor, level_alloc);
	stats_dzero(cr->gold_mon, level_alloc);
	stats_dzero(cr->stat_all, 3 * (size_t)ST_END * (size_t)level_alloc);
	stats_dzero(cr->stat_book, 3 * (size_t)cr->books.book_count
		* (size_t)level_alloc);
	stats_dzero(cr->art_total, level_alloc);
	stats_dzero(cr->art_spec, level_alloc);
	stats_dzero(cr->art_norm, level_alloc);
	stats_dzero(cr->art_shal, level_alloc);
	stats_dzero(cr->art_ave, level_alloc);
	stats_dzero(cr->art_ood, level_alloc);
	stats_dzero(cr->art_mon, level_alloc);
	stats_dzero(cr->art_uniq, level_alloc);
	stats_dzero(cr->art_floor, level_alloc);
	stats_dzero(cr->art_vault, level_alloc);
	stats_dzero(cr->art_mon_vault, level_alloc);
	stats_dzero(cr->mon_total, level_alloc);
	stats_dzero(cr->mon_ood, level_alloc);
	stats_dzero(cr->mon_deadly, level_alloc);
	stats_dzero(cr->uniq_total, level_alloc);
	stats_dzero(cr->uniq_ood, level_alloc);
	stats_dzero(cr->uniq_deadly, level_alloc);
}

/**
 * This function loops through the level and does N iterations of
 * the stat calling function, assuming diving style.
 */
static void diving_stats(struct collect_results *cr)
{
	int depth;
	bool running;

	/* Iterate through levels */
	event_signal(EVENT_MESSAGE_FLUSH);
	running = !check_break(true, 1);
	for (depth = 0; depth < cr->max_lvl && running; depth += 5) {
		player->depth = (depth == 0) ? 1 : depth;

		/* Do many iterations of each level */
		for (cr->iter = 0; cr->iter < cr->tries; cr->iter++) {
			if (check_break(true, 0)) {
				running = false;
				break;
			}
			stats_collect_level(cr);
		}

		if (running) {
			/* Print the output to the file */
			print_stats(player->depth, cr);

			stats_reset_level_counters(cr);
		}

		/* Show the level to check on status */
		do_cmd_redraw();
	}

	(void)check_break(true, 2);
}

/**
 * This function loops through the level and does N iterations of
 * the stat calling function, assuming clearing style.
 */
static void clearing_stats(struct collect_results *cr)
{
	int depth;
	bool running;

	/* Do many iterations of the game */
	event_signal(EVENT_MESSAGE_FLUSH);
	running = !check_break(true, 1);
	for (cr->iter = 0; cr->iter < cr->tries && running; cr->iter++) {
		/* Move all artifacts to uncreated */
		uncreate_all_artifacts();

		/* Move all uniques to alive */
		revive_uniques();

		/* Do randart regen */
		if (cr->regen) {
			/* Get seed */
			int seed_randart = randint0(0x10000000);

			/* Restore the standard artifacts */
			cleanup_parser(&randart_parser);
			deactivate_randart_file();
			if (run_parser(&artifact_parser)) {
				quit("Could not parse artifact.txt.");
			}

			/* regen randarts */
			do_randart(seed_randart, false);
		}

		/* Do game iterations */
		for (depth = 1; depth < cr->max_lvl; depth++) {
			if (check_break(true, 0)) {
				running = false;
				break;
			}

			/* Move player to that depth */
			player->depth = depth;

			/*
			 * Forget whether the items being tracked for first find
			 * have been found yet on this level and iteration.
			 */
			(void)memset(cr->stat_ff_all.yet, 0, ST_FF_END
				* sizeof(*cr->stat_ff_all.yet));
			if (cr->books.book_count > 0) {
				(void)memset(cr->stat_ff_book.yet, 0,
					cr->books.book_count
					* sizeof(*cr->stat_ff_book.yet));
			}

			/* Get stats */
			stats_collect_level(cr);
		}

		if (running) {
			if (cr->iter == 0) {
				(void)check_break(true, 2);
			}
			msg("Iteration %d complete", cr->iter);
		}
	}

	if (!running && cr->iter == 0) {
		(void)check_break(true, 2);
	}

	/* Restore original artifacts */
	if (cr->regen) {
		cleanup_parser(&randart_parser);
		if (OPT(player, birth_randarts)) {
			activate_randart_file();
			if (run_parser(&randart_parser)) {
				quit("Could not parse random artifacts.");
			}
			deactivate_randart_file();
		} else {
			if (run_parser(&artifact_parser)) {
				quit("Could not parse artifact.txt.");
			}
		}
	}

	/* Print to file */
	for (depth = 0; depth < cr->max_lvl; depth++) {
		print_stats(depth, cr);
	}

	/* Post processing */
	post_process_stats(cr);

	/* Display the current level */
	do_cmd_redraw();
}

/**
 * Clean up what was allocated in initialize_books().
 */
static void cleanup_books(struct book_lookup *b)
{
	int i;

	for (i = 0; i < b->tval_count; ++i) {
		mem_free(b->tvals[i].ids);
	}
	if (b->tvals) {
		mem_free(b->tvals);
	}
	if (b->rev) {
		mem_free(b->rev);
	}
}


/**
 * Determine the books that need to be tracked and set up the bookkeeping for
 * how to store them in the statistics results.
 *
 * \return false if the initialization was okay.  Otherwise, return true:
 * there were too many books to represent in memory.
 */
static bool initialize_books(struct book_lookup *b)
{
	size_t tval_alloc = 0;
	size_t *kind_allocs = NULL;
	uint32_t kidx;

	b->tval_count = 0;
	b->book_count = 0;
	b->tvals = NULL;
	b->rev = NULL;

	for (kidx = 0; kidx < z_info->k_max; ++kidx) {
		int i;

		if (!tval_is_book_k(&k_info[kidx])) {
			continue;
		}
		if (b->book_count == INT_MAX) {
			cleanup_books(b);
			if (kind_allocs) {
				mem_free(kind_allocs);
			}
			return true;
		}
		++b->book_count;
		/* Has this tval been seen before? */
		i = b->tval_count - 1;
		while (1) {
			if (i < 0 || k_info[kidx].tval > b->tvals[i].tval
					|| (i == 0 && k_info[kidx].tval
					< b->tvals[i].tval)) {
				/*
				 * It has not been seen.  Its position in the
				 * list of tvals is jstart.  Shift the lists as
				 * necessary and set up a record for it.
				 */
				int j, jstart = (i == 0 && k_info[kidx].tval
					< b->tvals[i].tval) ? 0 : i + 1;

				if (b->tval_count == INT_MAX) {
					cleanup_books(b);
					if (kind_allocs) {
						mem_free(kind_allocs);
					}
					return true;
				}
				if ((size_t)b->tval_count == tval_alloc) {
					if (tval_alloc > SIZE_MAX
							/ sizeof(*b->tvals) - 4) {
						cleanup_books(b);
						if (kind_allocs) {
							mem_free(kind_allocs);
						}
						return true;
					}
					tval_alloc += 4;
					kind_allocs = mem_realloc(kind_allocs,
						tval_alloc
						* sizeof(*kind_allocs));
					b->tvals = mem_realloc(b->tvals,
						tval_alloc * sizeof(*b->tvals));
				}
				for (j = b->tval_count; j > jstart; --j) {
					kind_allocs[j] = kind_allocs[j - 1];
					b->tvals[j] = b->tvals[j - 1];
				}
				kind_allocs[jstart] = 4;
				b->tvals[jstart].ids = mem_alloc(
					kind_allocs[jstart]
					* sizeof(*b->tvals[jstart].ids));
				b->tvals[jstart].ids[0] = kidx;
				b->tvals[jstart].tval = k_info[kidx].tval;
				b->tvals[jstart].kind_count = 1;
				++b->tval_count;
				break;
			}
			if (k_info[kidx].tval == b->tvals[i].tval) {
				/*
				 * It has been seen.  Add to the list of kinds.
				 */
				if ((size_t)b->tvals[i].kind_count
						== kind_allocs[i]) {
					if (kind_allocs[i] > SIZE_MAX
							/ sizeof(*b->tvals[i].ids) - 4) {
						cleanup_books(b);
						if (kind_allocs) {
							mem_free(kind_allocs);
						}
						return true;
					}
					kind_allocs[i] += 4;
					b->tvals[i].ids = mem_realloc(
						b->tvals[i].ids, kind_allocs[i]
						* sizeof(*b->tvals[i].ids));
				}
				b->tvals[i].ids[b->tvals[i].kind_count] = kidx;
				++b->tvals[i].kind_count;
				break;
			}
			--i;
		}
	}

	if (kind_allocs) {
		mem_free(kind_allocs);
	}

	/*
	 * Set up the statistics index for the first kind in each tval and the
	 * reverse lookup array to get from a statistics index to a kind of
	 * book.
	 */
	if ((size_t)b->book_count > SIZE_MAX / sizeof(*b->rev)) {
		cleanup_books(b);
		return true;
	}
	if (b->book_count) {
		int i, j, k;

		b->tvals[0].ind = 0;
		for (i = 1; i < b->tval_count; ++i) {
			b->tvals[i].ind = b->tvals[i - 1].ind
				+ b->tvals[i - 1].kind_count;
		}
		b->rev = mem_alloc(b->book_count * sizeof(*b->rev));
		for (i = 0, j = 0, k = 0; i < b->book_count; ++i) {
			b->rev[i] = &k_info[b->tvals[k].ids[j]];
			++j;
			if (j == b->tvals[k].kind_count) {
				j = 0;
				++k;
			}
		}
	}

	return false;
}

/**
 * Determine the maximum depth of interest for stats_collect().
 */
static int stats_get_maximum_level(void)
{
	/* Find the deepest quest monster. */
	int deepest_quest = -1, i;

	for (i = 0; i < z_info->quest_max; ++i) {
		if (deepest_quest < quests[i].level) {
			deepest_quest = quests[i].level;
		}
	}

	return (deepest_quest >= 0 && deepest_quest < (int)z_info->max_depth)
		? deepest_quest + 1 : (int)z_info->max_depth;
}

static bool check_first_find_sizes(int nclass, int tries_lim, size_t nlevel)
{
	size_t m = MAX(sizeof(int), sizeof(bool));

	if (nclass <= 0) {
		return false;
	}
	/* Check size of the count and yet arrays. */
	if ((size_t)nclass > SIZE_MAX / m || nlevel > SIZE_MAX
			/ (nclass * sizeof(int))) {
		return true;
	}
	/* Check size of the level array. */
	if ((size_t)tries_lim > SIZE_MAX / ((size_t)nclass * sizeof(int))) {
		return true;
	}
	return false;
}

static void allocate_first_find(struct first_find_arrays *a, int nclass,
		int tries_lim, size_t nlevel)
{
	if (nclass <= 0) {
		a->level = NULL;
		a->count = NULL;
		a->yet = NULL;
		return;
	}
	a->level = mem_alloc(nclass * (size_t)tries_lim * sizeof(*a->level));
	a->count = mem_zalloc(nclass * nlevel * sizeof(*a->count));
	a->yet = mem_alloc(nclass * sizeof(*a->yet));
}

static void deallocate_first_find(struct first_find_arrays *a)
{
	if (a->yet) {
		mem_free(a->yet);
	}
	if (a->count) {
		mem_free(a->count);
	}
	if (a->level) {
		mem_free(a->level);
	}
}

/**
 * Allocate storage for stats_collect().
 *
 * \return false if successful.  Otherwise, return true when it is not possible
 * to meet the storage needed for stats_collect().
 */
static bool stats_allocate(struct collect_results *cr)
{
	/*
	 * If diving, only need to track the most recent level for many things
	 * so can use less storage.
	 */
	size_t level_alloc = (cr->clearing) ? cr->max_lvl : 1;
	int m;

	/* Can the space needed for a single per-level array be represented? */
	if (level_alloc > SIZE_MAX / sizeof(double)) {
		return true;
	}

	/* Can the space needed for cr->art_it be represented? */
	if ((size_t)cr->tries_lim > SIZE_MAX / sizeof(*cr->art_it)) {
		return true;
	}

	/*
	 * Can the indexing and space needed for cr->stat_all and cr->stat_book
	 * be represented?
	 */
	m = MAX(ST_END, cr->books.book_count);
	if (m > 0 && ((size_t)m > SIZE_MAX / 3 || level_alloc > SIZE_MAX
			/ (3 * (size_t)m) || sizeof(*cr->stat_all) > SIZE_MAX
			/ (3 * (size_t)m * level_alloc))) {
		return true;
	}

	/*
	 * Can the indexing and space needed for cr->stat_ff_all and
	 * cr->stat_ff_book be represented?
	 */
	if (cr->clearing && check_first_find_sizes(MAX(ST_FF_END,
			cr->books.book_count), cr->tries_lim, level_alloc)) {
		return true;
	}

	cr->art_it = mem_zalloc(cr->tries_lim * sizeof(*cr->art_it));
	cr->gold_total = mem_alloc(level_alloc * sizeof(*cr->gold_total));
	cr->gold_floor = mem_alloc(level_alloc * sizeof(*cr->gold_floor));
	cr->gold_mon = mem_alloc(level_alloc * sizeof(*cr->gold_mon));
	cr->stat_all = mem_alloc(ST_END * (size_t)3 * level_alloc
		* sizeof(*cr->stat_all));
	allocate_first_find(&cr->stat_ff_all, (cr->clearing) ? ST_FF_END : 0,
		cr->tries_lim, level_alloc);
	if (cr->books.book_count > 0) {
		cr->stat_book = mem_alloc(cr->books.book_count * (size_t)3
			* level_alloc * sizeof(*cr->stat_book));
	} else {
		cr->stat_book = NULL;
	}
	allocate_first_find(&cr->stat_ff_book, (cr->clearing)
		? cr->books.book_count : 0, cr->tries_lim, level_alloc);
	cr->art_total = mem_alloc(level_alloc * sizeof(*cr->art_total));
	cr->art_spec = mem_alloc(level_alloc * sizeof(*cr->art_spec));
	cr->art_norm = mem_alloc(level_alloc * sizeof(*cr->art_norm));
	cr->art_shal = mem_alloc(level_alloc * sizeof(*cr->art_shal));
	cr->art_ave = mem_alloc(level_alloc * sizeof(*cr->art_ave));
	cr->art_ood = mem_alloc(level_alloc * sizeof(*cr->art_ood));
	cr->art_mon = mem_alloc(level_alloc * sizeof(*cr->art_mon));
	cr->art_uniq = mem_alloc(level_alloc * sizeof(*cr->art_uniq));
	cr->art_floor = mem_alloc(level_alloc * sizeof(*cr->art_floor));
	cr->art_vault = mem_alloc(level_alloc * sizeof(*cr->art_vault));
	cr->art_mon_vault = mem_alloc(level_alloc * sizeof(*cr->art_mon_vault));
	cr->mon_total = mem_alloc(level_alloc * sizeof(*cr->mon_total));
	cr->mon_ood = mem_alloc(level_alloc * sizeof(*cr->mon_ood));
	cr->mon_deadly = mem_alloc(level_alloc * sizeof(*cr->mon_deadly));
	cr->uniq_total = mem_alloc(level_alloc * sizeof(*cr->uniq_total));
	cr->uniq_ood = mem_alloc(level_alloc * sizeof(*cr->uniq_ood));
	cr->uniq_deadly = mem_alloc(level_alloc * sizeof(*cr->uniq_deadly));

	if (cr->clearing) {
		stats_iinit(cr->stat_ff_all.level, ST_FF_END
			* (size_t)cr->tries_lim, cr->max_lvl);
		stats_iinit(cr->stat_ff_book.level, cr->books.book_count
			* (size_t)cr->tries_lim, cr->max_lvl);
	}
	stats_reset_level_counters(cr);

	return false;
}

static void stats_deallocate(struct collect_results *cr)
{
	mem_free(cr->uniq_deadly);
	mem_free(cr->uniq_ood);
	mem_free(cr->uniq_total);
	mem_free(cr->mon_deadly);
	mem_free(cr->mon_ood);
	mem_free(cr->mon_total);
	mem_free(cr->art_mon_vault);
	mem_free(cr->art_vault);
	mem_free(cr->art_floor);
	mem_free(cr->art_uniq);
	mem_free(cr->art_mon);
	mem_free(cr->art_ood);
	mem_free(cr->art_ave);
	mem_free(cr->art_shal);
	mem_free(cr->art_norm);
	mem_free(cr->art_spec);
	mem_free(cr->art_total);
	deallocate_first_find(&cr->stat_ff_book);
	if (cr->stat_book) {
		mem_free(cr->stat_book);
	}
	deallocate_first_find(&cr->stat_ff_all);
	mem_free(cr->stat_all);
	mem_free(cr->gold_mon);
	mem_free(cr->gold_floor);
	mem_free(cr->gold_total);
	mem_free(cr->art_it);
}

/**
 * Check whether statistic collection is enabled.  Prints a message if it is
 * not.
 *
 * \return true if statistics were enabled at compile time; otherwise, return
 * false.
 */
bool stats_are_enabled(void)
{
	return true;
}

/**
 * Generate levels and collect statistics about the objects and monsters
 * in those levels.
 *
 * \param nsim Is the number of simulations to perform.
 * \param simtype Must be either 1 for a diving simulation, 2 for a clearing
 * simulation, or 3 for a clearing simulation with a regeneration of the
 * random artifacts between each simulation.
 */
void stats_collect(int nsim, int simtype)
{
	bool auto_flag;
	char buf[1024];
	struct collect_results cr;

	/* Make sure the inputs are good! */
	if (nsim < 1 || simtype < 1 || simtype > 3) return;

	cr.tries = nsim;
	cr.addval = 1.0 / nsim;

	/* Determine the maximum depth of interest. */
	cr.max_lvl = stats_get_maximum_level();

	remember_slay_evil(&cr.slay_evil_inds);

	/* Are we in diving or clearing mode */
	if (simtype == 1) {
		cr.clearing = false;
		cr.regen = false;
	} else {
		cr.clearing = true;
		cr.regen = (simtype == 3);
	}

	/* Set up to track books. */
	if (initialize_books(&cr.books)) {
		msg("Error - too many book kinds to track.");
		mem_free(cr.slay_evil_inds);
		return;
	}

	/* Allocate storage. */
	cr.tries_lim = (cr.tries < TRIES_LIMIT) ? cr.tries : TRIES_LIMIT;
	if (stats_allocate(&cr)) {
		msg("Error - machine's limits do not allow the calculation.");
		cleanup_books(&cr.books);
		mem_free(cr.slay_evil_inds);
		return;
	}

	/* Open log file */
	path_build(buf, sizeof(buf), ANGBAND_DIR_USER, "stats.log");
	cr.log = file_open(buf, MODE_WRITE, FTYPE_TEXT);

	/* Logging didn't work */
	if (!cr.log) {
		msg("Error - can't open stats.log for writing.");
		stats_deallocate(&cr);
		cleanup_books(&cr.books);
		return;
	}

	/* Turn on auto-more.  This will clear prompts for items
	 * that drop under the player, or that can't fit on the
	 * floor due to too many items.  This is a very small amount
	 * of items, even on deeper levels, so it's not worth worrying
	 * too much about.
	 */
	auto_flag = false;

	if (!OPT(player, auto_more)) {
		/* Remember that we turned off auto_more */
		auto_flag = true;

		/* Turn on auto-more */
		option_set(option_name(OPT_auto_more),true);
	}

	/* Print heading for the file */
	print_heading(&cr);

	/* Select diving option */
	if (!cr.clearing) diving_stats(&cr);

	/* Select clearing option */
	if (cr.clearing) clearing_stats(&cr);

	/* Turn auto-more back off */
	if (auto_flag) option_set(option_name(OPT_auto_more), false);

	/* Close log file */
	if (!file_close(cr.log)) {
		msg("Error - can't close stats.log file.");
	}

	stats_deallocate(&cr);
	cleanup_books(&cr.books);
	mem_free(cr.slay_evil_inds);
}

#define DIST_MAX 10000

static void calc_cave_distances(int **cave_dist)
{
	int dist;

	/* Squares with distance from player of n - 1 */
	struct loc *ogrids;
	int n_old, cap_old;

	/* Squares with distance from player of n */
	struct loc *ngrids;
	int n_new, cap_new;

	/*
	 * The perimeter of the cave should overestimate the space needed so
	 * there's fewer reallocations within the loop.
	 */
	cap_old = 2 * (cave->width + cave->height - 1);
	ogrids = mem_alloc(cap_old * sizeof(*ogrids));
	cap_new = cap_old;
	ngrids = mem_alloc(cap_new * sizeof(*ngrids));

	/* The player's location is the first one to test. */
	ogrids[0] = player->grid;
	n_old = 1;

	/* Distance from player starts at 0 */
	dist = 0;

	/* Assign the distance value to the first square (player) */
	cave_dist[ogrids[0].y][ogrids[0].x] = dist;

	do {
		int i, n_tmp;
		struct loc *gtmp;

		n_new = 0;
		dist++;

		/* Loop over all visited squares of the previous iteration */
		for (i = 0; i < n_old; i++){
			int d;
			/* Get the square we want to look at */
			int oy = ogrids[i].y;
			int ox = ogrids[i].x;

			/* debug
			msg("x: %d y: %d dist: %d %d ",ox,oy,dist-1,i); */

			/* Get all adjacent squares */
			for (d = 0; d < 8; d++) {
				/* Adjacent square location */
				int ty = oy + ddy_ddd[d];
				int tx = ox + ddx_ddd[d];

				if (!(square_in_bounds_fully(cave, loc(tx, ty)))) continue;

				/* Have we been here before? */
				if (cave_dist[ty][tx] >= 0) continue;

				/*
				 * Impassable terrain which isn't a door or
				 * rubble blocks progress.
				 */
				if (!square_ispassable(cave, loc(tx, ty)) &&
					!square_isdoor(cave, loc(tx, ty)) &&
					!square_isrubble(cave, loc(tx, ty))) continue;

				/* Add the new location */
				if (n_new == cap_new) {
					cap_new *= 2;
					ngrids = mem_realloc(ngrids,
						cap_new * sizeof(*ngrids));
				}
				ngrids[n_new].y = ty;
				ngrids[n_new].x = tx;
				++n_new;

				/* Assign the distance to that spot */
				cave_dist[ty][tx] = dist;

				/* debug
				msg("x: %d y: %d dist: %d ",tx,ty,dist); */
			}
		}

		/* Swap the lists; do not need to preserve n_old. */
		gtmp = ogrids;
		ogrids = ngrids;
		ngrids = gtmp;
		n_tmp = cap_old;
		cap_old = cap_new;
		cap_new = n_tmp;
		n_old = n_new;
	} while (n_old > 0 && dist < DIST_MAX);

	mem_free(ngrids);
	mem_free(ogrids);
}

/**
 * Generate several pits and collect statistics about the type of inhabitants.
 *
 * \param nsim Is the number of pits to generate at each depth.
 * \param pittype Is the type of entries to select.  Values used elsewhere
 * are 0 (any), 1 (pit), or 2 (nest).  Allow others to facilitate testing out
 * modifications to pit.txt.
 * \param depth_min Is the minimum depth to use for the simulations.
 * \param depth_max Is the maximum depth to use for the simulations.
 *
 * Does not account for failures that can occur in build_pit() or build_nest()
 * when selecting the specific types of monsters to populate the room.
 */
void pit_stats(int nsim, int pittype, int depth_min, int depth_max)
{
	unsigned long *hist;
	unsigned long *sum_hist;
	const char *file_part;
	char path[1024];
	ang_file *pitfile;
	int depth, p;
	bool running;

	/* Initialize hist */
	hist = mem_alloc(z_info->pit_max * sizeof(*hist));
	if (depth_min < depth_max) {
		sum_hist = mem_zalloc(z_info->pit_max * sizeof(*sum_hist));
	} else {
		sum_hist = NULL;
	}

	switch (pittype) {
	case 0:
		file_part = "pit_any_stat.txt";
		break;

	case 1:
		file_part = "pit_pit_stat.txt";
		break;

	case 2:
		file_part = "pit_nest_stat.txt";
		break;

	default:
		file_part = "pit_other_stat.txt";
		break;
	}

	if (file_part) {
		path_build(path, sizeof(path), ANGBAND_DIR_USER, file_part);
		pitfile = file_open(path, MODE_WRITE, FTYPE_TEXT);
		if (pitfile) {
			(void)file_putf(pitfile,
				"%d simulations at each depth\n", nsim);
			(void)file_putf(pitfile, "depth");
			for (p = 0; p < z_info->pit_max; ++p) {
				const struct pit_profile *pit = &pit_info[p];

				if (pit->name) {
					/*
					 * Replace spaces or tabs in the name
					 * with underscores so columns in the
					 * output can be extracted by splitting
					 * on whitespace.
					 */
					char *name_copy =
						string_make(pit->name);
					char *c = name_copy;

					while (*c) {
						if (*c == ' ' || *c == '\t') {
							*c = '_';
						}
						++c;
					}

					(void)file_putf(pitfile,
						"\t%s", name_copy);
					string_free(name_copy);
				}
			}
			(void)file_putf(pitfile, "\n");
		}
	} else {
		pitfile = NULL;
	}

	event_signal(EVENT_MESSAGE_FLUSH);
	running = !check_break(true, 1);
	for (depth = depth_min; depth <= depth_max && running; ++depth) {
		int j;

		for (p = 0; p < z_info->pit_max; ++p) {
			hist[p] = 0;
		}

		for (j = 0; j < nsim; j++) {
			int i;
			int pit_idx = 0;
			int pit_dist = 999;

			if (check_break(true, 0)) {
				running = false;
				break;
			}
			for (i = 0; i < z_info->pit_max; i++) {
				int offset, dist;
				const struct pit_profile *pit = &pit_info[i];

				/*
				 * Use the equivalent of the test that
				 * set_pit_type() uses.
				 */
				if (pittype && (!pit->name
						|| pit->room_type != pittype)) {
					continue;
				}

				offset = Rand_normal(pit->ave, 10);
				dist = ABS(offset - depth);

				if (dist < pit_dist && one_in_(pit->rarity)) {
					pit_idx = i;
					pit_dist = dist;
				}
			}

			hist[pit_idx]++;
		}

		if (pitfile && running) {
			(void)file_putf(pitfile, "%d", depth);
			for (p = 0; p < z_info->pit_max; ++p) {
				const struct pit_profile *pit = &pit_info[p];

				if (pit->name) {
					(void)file_putf(pitfile, "\t%lu",
						hist[p]);
				}
			}
			(void)file_putf(pitfile, "\n");
		}

		if (sum_hist && running) {
			for (p = 0; p < z_info->pit_max; ++p) {
				sum_hist[p] += hist[p];
			}
		}
	}

	(void)check_break(true, 2);
	for (p = 0; p < z_info->pit_max; ++p) {
		const struct pit_profile *pit = &pit_info[p];

		if (pit->name) {
			msg("Type %s: %lu.", pit->name, (sum_hist) ?
				sum_hist[p] : hist[p]);
		}
	}

	if (pitfile) {
		if (sum_hist) {
			(void)file_putf(pitfile, "\nsum");
			for (p = 0; p < z_info->pit_max; ++p) {
				const struct pit_profile *pit = &pit_info[p];

				if (pit->name) {
					(void)file_putf(pitfile, "\t%lu",
						sum_hist[p]);
				}
			}
			(void)file_putf(pitfile, "\n");
		}
		if (file_close(pitfile)) {
			msg("Results are also recorded in %s.", file_part);
		}
	}

	if (sum_hist) {
		mem_free(sum_hist);
	}
	mem_free(hist);

	return;
}

struct tunnel_instance {
	int nstep, npierce, ndug, dstart, dend;
	bool early;
};

struct covar_n {
	/* Is an n element array with the sum of each component. */
	double *s;
	/*
	 * Is a (n * (n + 1)) / 2 element array.  c[(i * (i + 1)) / 2 + j]]
	 * for 0 <= i < n and 0 <= j <= i is the sum of the product of the
	 * ith and jth components.
	 */
	double *c;
	/* Is the number of terms added to the sums. */
	uint32_t count;
	/* Is the number of components. */
	int n;
};

static void initialize_covar(struct covar_n *cv, int n)
{
	int i;

	assert(n >= 1);
	cv->count = 0;
	cv->n = n;
	cv->s = mem_alloc(n * sizeof(*cv->s));
	for (i = 0; i < n; ++i) {
		cv->s[i] = 0.0;
	}
	cv->c = mem_alloc(((n * (n + 1)) / 2) * sizeof(*cv->c));
	for (i = 0; i < (n * (n + 1)) / 2; ++i) {
		cv->c[i] = 0.0;
	}
}

static void cleanup_covar(struct covar_n *cv)
{
	mem_free(cv->c);
	mem_free(cv->s);
}

static void add_to_covar(struct covar_n *cv, ...)
{
	/*
	 * This is temporary space to hold the values so the cross terms can
	 * be computed.
	 */
	double *hs;
	va_list vp;
	int i, ij;

	assert(cv->n >= 1);
	hs = mem_alloc(cv->n * sizeof(*hs));

	/*
	 * Get the component values from the variable arguments.  Add to
	 * to the single component sums.
	 */
	va_start(vp, cv);
	for (i = 0; i < cv->n; ++i) {
		hs[i] = va_arg(vp, double);
		cv->s[i] += hs[i];
	}
	va_end(vp);

	/* Compute the cross terms. */
	for (i = 0, ij = 0; i < cv->n; ++i) {
		int j;

		for (j = 0; j <= i; ++j, ++ij) {
			cv->c[ij] += hs[i] * hs[j];
		}
	}

	++cv->count;

	mem_free(hs);
}

static double compute_covar(const struct covar_n *cv, int i, int j)
{
	double result;

	if (j > i) {
		int t = j;

		j = i;
		i = t;
	}
	assert(i >= 0 && i < cv->n && j >= 0);
	if (cv->count <= 1) return 0.0;
	result = cv->c[(i * (i + 1)) / 2 + j] - cv->s[i] * cv->s[i] / cv->count;
	return (i != j || result > 0.0) ? result / (cv->count - 1) : 0.0;
}

static void dump_covar_averages(const struct covar_n *cv, ang_file* fo)
{
	int i;

	for (i = 0; i < cv->n; ++i) {
		if (i != 0) file_put(fo, "\t");
		file_putf(fo, "%.4f", (cv->count > 0) ?
			cv->s[i] / cv->count : 0.0);
	}
}

static void dump_covar_var(const struct covar_n *cv, ang_file* fo)
{
	int i;

	for (i = 0; i < cv->n; ++i) {
		int j;

		for (j = 0; j <= i; ++j) {
			if (j != 0) file_put(fo, "\t");
			file_putf(fo, "%+.6f", compute_covar(cv, i, j));
		}
		file_put(fo, "\n");
	}
}

/* Assumes the count of terms in the sum is maintained elsewhere. */
struct i_sum_sum2 {
	uint32_t sum, sum2_lo, sum2_hi;
};

static void add_to_i_sum_sum2(struct i_sum_sum2 *s, int v)
{
	uint32_t v2 = v * v;

	s->sum += v;
	if (v2 > 4294967295UL - s->sum2_lo) {
		++s->sum2_hi;
	}
	s->sum2_lo += v2;
}

static double stddev_i_sum_sum2(struct i_sum_sum2 s, int count)
{
	double var;

	if (count <= 1) return 0.0;
	var = s.sum2_hi * 4294967296.0 + s.sum2_lo -
		s.sum * ((double) s.sum / count);
	return (var > 0.0) ? sqrt(var / (count - 1)) : 0.0;
}

/* Assumes the count of terms in the sum is maintained elsewhere. */
struct d_sum_sum2 {
	double sum, sum2;
};

static void initialize_d_sum_sum2(struct d_sum_sum2 *s)
{
	s->sum = 0.0;
	s->sum2 = 0.0;
}

static void add_to_d_sum_sum2(struct d_sum_sum2 *s, double v)
{
	s->sum += v;
	s->sum2 += v * v;
}

static double stddev_d_sum_sum2(struct d_sum_sum2 s, int count)
{
	double var;

	if (count <= 1) return 0.0;
	var = s.sum2 - s.sum * s.sum / count;
	return (var > 0.0) ? sqrt(var / (count - 1)) : 0.0;
}

struct tunnel_aggregate {
	/*
	 * Hold the sums for the normalized number of steps, number of
	 * wall piercings, normalized number of grids excavated, normalized
	 * starting distance, and normalized final distance.  The first
	 * includes all tunnels, the second only those that had early
	 * terminations, the third only those without early termination, and
	 * the fourth only those that did not reach their destination.
	 */
	struct covar_n cv_all, cv_early, cv_noearly, cv_fail;
	/*
	 * As above but drops the normalized final distance since that is
	 * always zero for tunnels that reach their destinations.
	 */
	struct covar_n cv_success;
	/*
	 * Hold the sums for the fraction of tunnels with early termination
	 * and successful termination.
	 */
	struct d_sum_sum2 early_frac, success_frac;
};

static void initialize_tunnel_aggregate(struct tunnel_aggregate *ta)
{
	initialize_covar(&ta->cv_all, 5);
	initialize_covar(&ta->cv_early, 5);
	initialize_covar(&ta->cv_noearly, 5);
	initialize_covar(&ta->cv_fail, 5);
	initialize_covar(&ta->cv_success, 4);
	initialize_d_sum_sum2(&ta->early_frac);
	initialize_d_sum_sum2(&ta->success_frac);
}

static void cleanup_tunnel_aggregate(struct tunnel_aggregate *ta)
{
	cleanup_covar(&ta->cv_success);
	cleanup_covar(&ta->cv_fail);
	cleanup_covar(&ta->cv_noearly);
	cleanup_covar(&ta->cv_early);
	cleanup_covar(&ta->cv_all);
}

static void add_to_tunnel_aggregate(struct tunnel_aggregate *ta,
		const struct tunnel_instance *ti, int ntunnel,
		const struct chunk *c)
{
	/*
	 * Normalize the number of steps taken, number of grids excavated,
	 * starting distance, and final distance by the sum of the dimensions
	 * of the cave - that has the correct units (grids) and should allow
	 * reasonable aggregation of tunneling results from caves with
	 * different sizes.
	 */
	double length_norm = c->width + c->height;
	int early_count = 0, success_count = 0, i;

	assert(c->width > 0 && c->height > 0);

	for (i = 0; i < ntunnel; ++i) {
		double normed[5] = {
			ti[i].nstep / length_norm,
			ti[i].npierce,
			ti[i].ndug / length_norm,
			ti[i].dstart / length_norm,
			ti[i].dend / length_norm
		};

		add_to_covar(&ta->cv_all, normed[0], normed[1], normed[2],
			normed[3], normed[4]);

		if (ti[i].early) {
			add_to_covar(&ta->cv_early, normed[0], normed[1],
				normed[2], normed[3], normed[4]);
			++early_count;
		} else {
			add_to_covar(&ta->cv_noearly, normed[0], normed[1],
				normed[2], normed[3], normed[4]);
		}

		if (ti[i].dend == 0) {
			add_to_covar(&ta->cv_success, normed[0], normed[1],
				normed[2], normed[3]);
			++success_count;
		} else {
			add_to_covar(&ta->cv_fail, normed[0], normed[1],
				normed[2], normed[3], normed[4]);
		}
	}

	if (ntunnel > 0) {
		add_to_d_sum_sum2(&ta->early_frac,
			early_count / (double) ntunnel);
		add_to_d_sum_sum2(&ta->success_frac,
			success_count / (double) ntunnel);
	}
}

struct grid_count_aggregate {
	/*
	 * For everything but the stairs, accumulate the counts normalized by
	 * the area (in grids) for the cave.  For the stairs, accumulate the
	 * unnormalized counts since the number of stairs is typically
	 * independent of the size of the cave.
	 */
	struct d_sum_sum2 floor;
	struct i_sum_sum2 upstair;
	struct i_sum_sum2 downstair;
	struct d_sum_sum2 trap;
	struct d_sum_sum2 lava;
	struct d_sum_sum2 impass_rubble;
	struct d_sum_sum2 pass_rubble;
	struct d_sum_sum2 magma_treasure;
	struct d_sum_sum2 quartz_treasure;
	struct d_sum_sum2 open_door;
	struct d_sum_sum2 closed_door;
	struct d_sum_sum2 broken_door;
	struct d_sum_sum2 secret_door;
	struct d_sum_sum2 traversable_neighbor_histogram[9];
};

static void initialize_grid_count_aggregate(struct grid_count_aggregate *ga)
{
	int i;

	ga->floor.sum = 0.0;
	ga->floor.sum2 = 0.0;
	ga->upstair.sum = 0;
	ga->upstair.sum2_lo = 0;
	ga->upstair.sum2_hi = 0;
	ga->downstair.sum = 0;
	ga->downstair.sum2_lo = 0;
	ga->downstair.sum2_hi = 0;
	ga->trap.sum = 0.0;
	ga->trap.sum2 = 0.0;
	ga->lava.sum = 0.0;
	ga->lava.sum2 = 0.0;
	ga->impass_rubble.sum = 0.0;
	ga->impass_rubble.sum2 = 0.0;
	ga->pass_rubble.sum = 0.0;
	ga->pass_rubble.sum2 = 0.0;
	ga->magma_treasure.sum = 0.0;
	ga->magma_treasure.sum2 = 0.0;
	ga->quartz_treasure.sum = 0.0;
	ga->quartz_treasure.sum2 = 0.0;
	ga->open_door.sum = 0.0;
	ga->open_door.sum2 = 0.0;
	ga->closed_door.sum = 0.0;
	ga->closed_door.sum2 = 0.0;
	ga->broken_door.sum = 0.0;
	ga->broken_door.sum2 = 0.0;
	ga->secret_door.sum = 0.0;
	ga->secret_door.sum2 = 0.0;
	for (i = 0; i < 9; ++i) {
		ga->traversable_neighbor_histogram[i].sum = 0.0;
		ga->traversable_neighbor_histogram[i].sum2 = 0.0;
	}
}

static void add_to_grid_count_aggregate(struct grid_count_aggregate *ga,
		const struct grid_counts *gi, const struct chunk *c)
{
	double area = c->width * c->height;
	int i;

	assert(c->width > 0 && c->height > 0);
	add_to_d_sum_sum2(&ga->floor, gi->floor / area);
	add_to_i_sum_sum2(&ga->upstair, gi->upstair);
	add_to_i_sum_sum2(&ga->downstair, gi->downstair);
	add_to_d_sum_sum2(&ga->trap, gi->trap / area);
	add_to_d_sum_sum2(&ga->lava, gi->lava / area);
	add_to_d_sum_sum2(&ga->impass_rubble, gi->impass_rubble / area);
	add_to_d_sum_sum2(&ga->pass_rubble, gi->pass_rubble / area);
	add_to_d_sum_sum2(&ga->magma_treasure, gi->magma_treasure / area);
	add_to_d_sum_sum2(&ga->quartz_treasure, gi->quartz_treasure / area);
	add_to_d_sum_sum2(&ga->open_door, gi->open_door / area);
	add_to_d_sum_sum2(&ga->closed_door, gi->closed_door / area);
	add_to_d_sum_sum2(&ga->broken_door, gi->broken_door / area);
	add_to_d_sum_sum2(&ga->secret_door, gi->secret_door / area);
	for (i = 0; i < 9; ++i) {
		add_to_d_sum_sum2(&ga->traversable_neighbor_histogram[i],
			gi->traversable_neighbor_histogram[i] / area);
	}
}

struct cgen_stats {
	/*
	 * This is effectively a 2 x z_info->profile_max array where
	 * level_counts[0][i] element is the number of successful builds of
	 * the ith level type and level_counts[1][i] is the number of
	 * unsuccessful builds of the ith level type.
	 */
	uint32_t *level_counts[2];
	/*
	 * This is a z_info->profile_max element array where total_rooms[i] has
	 * the results for the total number of rooms per successful level in
	 * the ith level type.
	 */
	struct i_sum_sum2* total_rooms;
	/*
	 * This is effectively a z_info->profile_max x 2 x room_type_count array
	 * where room_counts[i][0][j] has the results for the number of
	 * successful rooms of the jth type in the ith level type and
	 * room_counts[i][1][j] has the results for number of unsuccessful
	 * rooms of the jth type in the ith level type.
	 */
	struct i_sum_sum2*** room_counts;
	/*
	 * This is a z_info_profile_max element array of the aggregate results,
	 * by level profile, for tunneling.
	 */
	struct tunnel_aggregate *ta;
	/*
	 * This is a z_info_profile_max x 3 element array of the aggregate
	 * results, by level profile, for grid types.
	 */
	struct grid_count_aggregate **ga;
	/*
	 * This is a 2 x room_type_count array for the room counts of the
	 * current level so they can be reverted upon a level failure.
	 */
	uint32_t *curr_room_counts[2];
	/*
	 * This is a flat array of the tunneling results for the current level.
	 */
	struct tunnel_instance *curr_tunn;
	int n_curr_tunn, alloc_curr_tunn;
	/*
	 * badst_counts[i] is the number of levels of type i where the
	 * player's starting location was invalid (not a staircase if playing
	 * with connected stairs and used a staircase to enter; otherwise,
	 * not passable).
	 */
	uint32_t *badst_counts;
	/*
	 * disarea_counts[i] is the number of levels of type i that had at
	 * least one disconnected area that wasn't in a vault.
	 */
	uint32_t *disarea_counts;
	/*
	 * disdstair_counts[i] is the number of levels of type i where the
	 * player is disconnected from all down staircases.
	 */
	uint32_t *disdstair_counts;
	/* Is the number of successfully generated levels. */
	int nsuccess;
	/* Is the number of failed levels. */
	int nfail;
	/*
	 * Are the type indices for the most recently initiated level and room.
	 */
	int level_type, room_type;
	/*
	 * Is the number of possible room types; caches the result of
	 * get_room_builder_count().
	 */
	int room_type_count;
};

static void cgenstat_handle_new_level(game_event_type et, game_event_data *ed,
		void *ud)
{
	struct cgen_stats *gs;
	int i;

	assert(et == EVENT_GEN_LEVEL_START && ud);
	gs = (struct cgen_stats*) ud;
	gs->level_type = (ed->string) ?
		get_level_profile_index_from_name(ed->string) : -1;
	assert(gs->level_type >= 0 && gs->level_type < z_info->profile_max);

	/* Reset counters for the current level. */
	for (i = 0; i < gs->room_type_count; ++i) {
		gs->curr_room_counts[0][i] = 0;
		gs->curr_room_counts[1][i] = 0;
	}
	gs->n_curr_tunn = 0;
}

static void cgenstat_handle_level_end(game_event_type et, game_event_data *ed,
		void *ud)
{
	struct cgen_stats *gs;

	assert(et == EVENT_GEN_LEVEL_END && ud);
	gs = (struct cgen_stats*) ud;
	assert(gs->level_type >= 0 && gs->level_type < z_info->profile_max);
	if (ed->flag) {
		int room_count = 0;
		struct grid_counts gcounts[3];
		int i;

		/* Successfully created.  Transfer room counts. */
		for (i = 0; i < gs->room_type_count; ++i) {
			add_to_i_sum_sum2(
				&gs->room_counts[gs->level_type][0][i],
				gs->curr_room_counts[0][i]);
			room_count += gs->curr_room_counts[0][i];
			add_to_i_sum_sum2(
				&gs->room_counts[gs->level_type][1][i],
				gs->curr_room_counts[1][i]);
		}
		add_to_i_sum_sum2(&gs->total_rooms[gs->level_type], room_count);

		/* Aggregate tunneling results. */
		add_to_tunnel_aggregate(&gs->ta[gs->level_type],
			gs->curr_tunn, gs->n_curr_tunn, cave);

		/*
		 * Summarize what's in the cave and add it to the running
		 * totals.
		 */
		stat_grid_counter_simple(cave, gcounts);
		for (i = 0; i < 3; ++i) {
			add_to_grid_count_aggregate(&gs->ga[gs->level_type][i],
				&gcounts[i], cave);
		}

		/* Update level success count. */
		++gs->level_counts[0][gs->level_type];
		++gs->nsuccess;
	} else {
		/* Creation failed.  Update level failure count. */
		++gs->level_counts[1][gs->level_type];
		++gs->nfail;
	}
}

static void cgenstat_handle_new_room(game_event_type et, game_event_data *ed,
		void *ud)
{
	struct cgen_stats *gs;

	assert(et == EVENT_GEN_ROOM_START && ud);
	gs = (struct cgen_stats*) ud;
	assert(gs->level_type >= 0 && gs->level_type < z_info->profile_max);
	gs->room_type = (ed->string) ?
		get_room_builder_index_from_name(ed->string) : -1;
	assert(gs->room_type >= 0 && gs->room_type < gs->room_type_count);
}

static void cgenstat_handle_room_end(game_event_type et, game_event_data *ed,
		void *ud)
{
	struct cgen_stats *gs;

	assert(et == EVENT_GEN_ROOM_END && ud);
	gs = (struct cgen_stats*) ud;
	assert(gs->level_type >= 0 && gs->level_type < z_info->profile_max);
	assert(gs->room_type >= 0 && gs->room_type < gs->room_type_count);

	/* Update room count for the current level. */
	++gs->curr_room_counts[(ed->flag) ? 0 : 1][gs->room_type];
}

static void cgenstat_handle_tunnel(game_event_type et, game_event_data *ed,
		void *ud)
{
	struct cgen_stats *gs;

	assert(et == EVENT_GEN_TUNNEL_FINISHED && ud);
	gs = (struct cgen_stats*) ud;
	assert(gs->level_type >= 0 && gs->level_type < z_info->profile_max);

	/* Add to the tunneling records. */
	assert(gs->n_curr_tunn >= 0 && gs->n_curr_tunn <= gs->alloc_curr_tunn);
	if (gs->n_curr_tunn == gs->alloc_curr_tunn) {
		gs->alloc_curr_tunn = (gs->alloc_curr_tunn) ?
			gs->alloc_curr_tunn + gs->alloc_curr_tunn : 8;
		gs->curr_tunn = mem_realloc(gs->curr_tunn,
			gs->alloc_curr_tunn * sizeof(*gs->curr_tunn));
	}
	gs->curr_tunn[gs->n_curr_tunn].nstep = ed->tunnel.nstep;
	gs->curr_tunn[gs->n_curr_tunn].npierce = ed->tunnel.npierce;
	gs->curr_tunn[gs->n_curr_tunn].ndug = ed->tunnel.ndug;
	gs->curr_tunn[gs->n_curr_tunn].dstart = ed->tunnel.dstart;
	gs->curr_tunn[gs->n_curr_tunn].dend = ed->tunnel.dend;
	gs->curr_tunn[gs->n_curr_tunn].early = ed->tunnel.early;
	++gs->n_curr_tunn;
}

static void initialize_generation_stats(struct cgen_stats *gs)
{
	int i;

	gs->nsuccess = 0;
	gs->nfail = 0;
	gs->level_type = -1;
	gs->room_type = -1;
	gs->room_type_count = get_room_builder_count();

	gs->level_counts[0] = mem_zalloc(z_info->profile_max *
		sizeof(*gs->level_counts[0]));
	gs->level_counts[1] = mem_zalloc(z_info->profile_max *
		sizeof(*gs->level_counts[1]));

	gs->total_rooms = mem_zalloc(z_info->profile_max *
		sizeof(*gs->total_rooms));

	gs->room_counts = mem_alloc(z_info->profile_max *
		sizeof(*gs->room_counts));
	for (i = 0; i < z_info->profile_max; ++i) {
		gs->room_counts[i] = mem_alloc(2 * sizeof(*gs->room_counts[i]));
		gs->room_counts[i][0] = mem_zalloc(gs->room_type_count *
			sizeof(*gs->room_counts[i][0]));
		gs->room_counts[i][1] = mem_zalloc(gs->room_type_count *
			sizeof(*gs->room_counts[i][1]));
	}

	gs->ta = mem_alloc(z_info->profile_max * sizeof(*gs->ta));
	for (i = 0; i < z_info->profile_max; ++i) {
		initialize_tunnel_aggregate(&gs->ta[i]);
	}

	gs->ga = mem_alloc(z_info->profile_max * sizeof(*gs->ga));
	for (i = 0; i < z_info->profile_max; ++i) {
		gs->ga[i] = mem_alloc(3 * sizeof(*gs->ga[i]));
		initialize_grid_count_aggregate(&gs->ga[i][0]);
		initialize_grid_count_aggregate(&gs->ga[i][1]);
		initialize_grid_count_aggregate(&gs->ga[i][2]);
	}

	gs->curr_room_counts[0] = mem_alloc(gs->room_type_count *
		sizeof(*gs->curr_room_counts[0]));
	gs->curr_room_counts[1] = mem_alloc(gs->room_type_count *
		sizeof(*gs->curr_room_counts[1]));

	gs->curr_tunn = NULL;
	gs->n_curr_tunn = 0;
	gs->alloc_curr_tunn = 0;

	gs->badst_counts = mem_zalloc(z_info->profile_max *
		sizeof(*gs->badst_counts));
	gs->disarea_counts = mem_zalloc(z_info->profile_max *
		sizeof(*gs->disarea_counts));
	gs->disdstair_counts = mem_zalloc(z_info->profile_max *
		sizeof(*gs->disdstair_counts));

	event_add_handler(EVENT_GEN_LEVEL_START, cgenstat_handle_new_level, gs);
	event_add_handler(EVENT_GEN_LEVEL_END, cgenstat_handle_level_end, gs);
	event_add_handler(EVENT_GEN_ROOM_START, cgenstat_handle_new_room, gs);
	event_add_handler(EVENT_GEN_ROOM_END, cgenstat_handle_room_end, gs);
	event_add_handler(EVENT_GEN_TUNNEL_FINISHED, cgenstat_handle_tunnel, gs);
}

static void cleanup_generation_stats(struct cgen_stats *gs)
{
	int i;

	event_remove_handler(EVENT_GEN_LEVEL_START,
		cgenstat_handle_new_level, gs);
	event_remove_handler(EVENT_GEN_LEVEL_END,
		cgenstat_handle_level_end, gs);
	event_remove_handler(EVENT_GEN_ROOM_START,
		cgenstat_handle_new_room, gs);
	event_remove_handler(EVENT_GEN_ROOM_END,
		cgenstat_handle_room_end, gs);
	event_remove_handler(EVENT_GEN_TUNNEL_FINISHED,
		cgenstat_handle_tunnel, gs);

	mem_free(gs->disdstair_counts);
	mem_free(gs->disarea_counts);
	mem_free(gs->badst_counts);

	mem_free(gs->curr_tunn);

	mem_free(gs->curr_room_counts[1]);
	mem_free(gs->curr_room_counts[0]);

	for (i = 0; i < z_info->profile_max; ++i) {
		mem_free(gs->ga[i]);
	}
	mem_free(gs->ga);

	for (i = 0; i < z_info->profile_max; ++i) {
		cleanup_tunnel_aggregate(&gs->ta[i]);
	}
	mem_free(gs->ta);

	for (i = 0; i < z_info->profile_max; ++i) {
		mem_free(gs->room_counts[i][1]);
		mem_free(gs->room_counts[i][0]);
		mem_free(gs->room_counts[i]);
	}
	mem_free(gs->room_counts);

	mem_free(gs->total_rooms);

	mem_free(gs->level_counts[1]);
	mem_free(gs->level_counts[0]);
}

static void dump_generation_stats(ang_file *fo, const struct cgen_stats *gs)
{
	int i;

	file_put(fo, "Number of Successful Levels::\n");
	file_putf(fo, "%d\n\n", gs->nsuccess);

	file_put(fo, "Level Builder Success Count, Probability, and Failure Rate Per Successful Level::\n");
	for (i = 0; i < z_info->profile_max; ++i) {
		file_putf(fo, "\"%s\"\t%lu\t%.6f\t%.6f\n",
			get_level_profile_name_from_index(i),
			(unsigned long) gs->level_counts[0][i],
			(double) gs->level_counts[0][i] / gs->nsuccess,
			(double) gs->level_counts[1][i] / gs->nsuccess);
	}
	file_put(fo, "\n");

	file_put(fo, "Average and Std. Deviation of Room Counts by Level Type::\n");
	for (i = 0; i < z_info->profile_max; ++i) {
		file_putf(fo, "\"%s\"\t%.4f\t%.4f\n",
			get_level_profile_name_from_index(i),
			(gs->level_counts[0][i] > 0) ?
				(double) gs->total_rooms[i].sum /
				gs->level_counts[0][i] : 0.0,
			stddev_i_sum_sum2(gs->total_rooms[i],
				gs->level_counts[0][i]));
	}
	file_put(fo, "\n");

	for (i = 0; i < z_info->profile_max; ++i) {
		int j;
		const char *name;

		/* Skip profiles that were not used. */
		if (!gs->level_counts[0][i]) continue;

		name = get_level_profile_name_from_index(i);

		file_putf(fo, "\"%s\" Mean and Std. Deviation For Room Counts::\n", name);
		for (j = 0; j < gs->room_type_count; ++j) {
			file_putf(fo, "\"%s\"\t%.4f\t%.4f\n",
				get_room_builder_name_from_index(j),
				(double) gs->room_counts[i][0][j].sum /
					gs->level_counts[0][i],
				stddev_i_sum_sum2(gs->room_counts[i][0][j],
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Mean and Std. Deviation for Room Failure Rates::\n", name);
		for (j = 0; j < gs->room_type_count; ++j) {
			file_putf(fo, "\"%s\"\t%.6f\t%.6f\n",
				get_room_builder_name_from_index(j),
				(double) gs->room_counts[i][1][j].sum /
					gs->level_counts[0][i],
				stddev_i_sum_sum2(gs->room_counts[i][1][j],
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Grid Fractions (Vault, Room, Other)::\n", name);
		file_put(fo, "floor");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].floor.sum / gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].floor,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "trap");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].trap.sum / gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].trap,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "lava");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].lava.sum / gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].lava,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "imrubb");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].impass_rubble.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].impass_rubble,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "parubb");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].pass_rubble.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].pass_rubble,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "mgmvein");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].magma_treasure.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].magma_treasure,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "qtzvein");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].quartz_treasure.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].quartz_treasure,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "opdoor");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].open_door.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].open_door,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "cldoor");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].closed_door.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].closed_door,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "brdoor");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].broken_door.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].broken_door,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "scdoor");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].secret_door.sum /
					gs->level_counts[0][i],
				stddev_d_sum_sum2(gs->ga[i][j].secret_door,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Stair Average Counts (Vault, Room, Other)::\n", name);
		file_put(fo, "up");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].upstair.sum /
					(double) gs->level_counts[0][i],
				stddev_i_sum_sum2(gs->ga[i][j].upstair,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n");
		file_put(fo, "down");
		for (j = 0; j < 3; ++j) {
			file_putf(fo, "\t%.6f\t%.6f",
				gs->ga[i][j].downstair.sum /
					(double) gs->level_counts[0][i],
				stddev_i_sum_sum2(gs->ga[i][j].downstair,
					gs->level_counts[0][i]));
		}
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Traversable Neighbor Histogram (Vault, Room, Other)::\n", name);
		for (j = 0; j < 9; ++j) {
			int k;

			file_putf(fo, "%d", j);
			for (k = 0; k < 3; ++k) {
				file_putf(fo, "\t%.6f\t%.6f",
					gs->ga[i][k].traversable_neighbor_histogram[j].sum /
						gs->level_counts[0][i],
					stddev_d_sum_sum2(gs->ga[i][k].traversable_neighbor_histogram[j],
						gs->level_counts[0][i]));
			}
			file_put(fo, "\n");
		}
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Tunneling Total Number, Success Rate, Early Termination Rate::\n", name);
		file_putf(fo, "%lu\t%.6f\t%.6f\t%.6f\t%.6f\n\n",
			(unsigned long) gs->ta[i].cv_all.count,
			gs->ta[i].success_frac.sum /
			gs->level_counts[0][i], stddev_d_sum_sum2(
			gs->ta[i].success_frac, gs->level_counts[0][i]),
			gs->ta[i].early_frac.sum /
			gs->level_counts[0][i], stddev_d_sum_sum2(
			gs->ta[i].early_frac, gs->level_counts[0][i]));

		file_putf(fo, "\"%s\" Tunneling Scaled Averages (all tunnels; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_averages(&gs->ta[i].cv_all, fo);
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Covariances (all tunnels; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_var(&gs->ta[i].cv_all, fo);
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Averages (tunnels terminated early; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_averages(&gs->ta[i].cv_early, fo);
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Covariances (tunnels terminated early; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_var(&gs->ta[i].cv_early, fo);
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Averages (tunnels not terminated early; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_averages(&gs->ta[i].cv_noearly, fo);
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Covariances (tunnels not terminated early; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_var(&gs->ta[i].cv_noearly, fo);
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Averages (tunnels that reached their destinations; steps, wall piercings, excavated, start distance)::\n", name);
		dump_covar_averages(&gs->ta[i].cv_success, fo);
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Covariances (tunnels that reached their destinations; steps, wall piercings, excavated, start distance)::\n", name);
		dump_covar_var(&gs->ta[i].cv_success, fo);
		file_put(fo, "\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Averages (tunnels that did not reach their destinations; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_averages(&gs->ta[i].cv_fail, fo);
		file_put(fo, "\n\n");

		file_putf(fo, "\"%s\" Tunneling Scaled Covariances (tunnels that did not reach their destinations; steps, wall piercings, excavated, start distance, final distance)::\n", name);
		dump_covar_var(&gs->ta[i].cv_fail, fo);
		file_put(fo, "\n");
	}

	file_put(fo, "Counts of Levels with Invalid Starting Locations::\n");
	for (i = 0; i < z_info->profile_max; ++i) {
		file_putf(fo, "\"%s\"\t%lu\n",
			get_level_profile_name_from_index(i),
			(unsigned long) gs->badst_counts[i]);
	}
	file_put(fo, "\n");

	file_put(fo, "Counts of Levels with Disconnected Non-vault Areas::\n");
	for (i = 0; i < z_info->profile_max; ++i) {
		file_putf(fo, "\"%s\"\t%lu\n",
			get_level_profile_name_from_index(i),
			(unsigned long) gs->disarea_counts[i]);
	}
	file_put(fo, "\n");

	file_put(fo, "Counts of Levels with Player Disconnected from Down Stairs::\n");
	for (i = 0; i < z_info->profile_max; ++i) {
		file_putf(fo, "\"%s\"\t%lu\n",
			get_level_profile_name_from_index(i),
			(unsigned long) gs->disdstair_counts[i]);
	}
}

/**
 * Gather whether the dungeon has disconnects in it and whether the player
 * is disconnected from the stairs
 */
void disconnect_stats(int nsim, bool stop_on_disconnect)
{
	int i, y, x;
	int **cave_dist;
	long bad_starts = 0, dsc_area = 0, dsc_from_stairs = 0;
	char path[1024];
	ang_file *disfile;
	struct cgen_stats gs;
	ang_file *gstfile;
	bool running;

	path_build(path, sizeof(path), ANGBAND_DIR_USER, "disconnect.html");
	disfile = file_open(path, MODE_WRITE, FTYPE_TEXT);
	if (disfile) {
		dump_level_header(disfile, "Disconnected Levels");
	}

	path_build(path, sizeof(path), ANGBAND_DIR_USER,
		"disconnect_gstat.txt");
	gstfile = file_open(path, MODE_WRITE, FTYPE_TEXT);

	/*
	 * Set up to collect some statistics about level types, room types,
	 * and tunneling as well.
	 */
	initialize_generation_stats(&gs);

	event_signal(EVENT_MESSAGE_FLUSH);
	running = !check_break(true, 1);
	for (i = 1; i <= nsim && running; i++) {
		/* Assume no disconnected areas */
		bool has_dsc = false;
		/* Assume you can't get to the down staircase */
		bool has_dsc_from_stairs = true;
		bool has_bad_start, use_stairs;

		/*
		 * 50% of the time act as if came in via a down staircase;
		 * otherwise come in as if by word of recall/trap door/teleport
		 * level.
		 */
		if (one_in_(2)) {
			player->upkeep->create_up_stair = true;
			player->upkeep->create_down_stair = false;
			use_stairs = OPT(player, birth_connect_stairs);
		} else {
			use_stairs = false;
		}

		/* Make a new cave */
		prepare_next_level(player);

		/* Allocate the distance array */
		cave_dist = mem_zalloc(cave->height * sizeof(int*));
		for (y = 0; y < cave->height; y++)
			cave_dist[y] = mem_zalloc(cave->width * sizeof(int));

		/* Set all cave spots to inaccessible */
		for (y = 0; y < cave->height; y++)
			for (x = 1; x < cave->width; x++)
				cave_dist[y][x] = -1;

		/* Fill the distance array with the correct distances */
		calc_cave_distances(cave_dist);

		/* Cycle through the dungeon */
		for (y = 1; y < cave->height - 1; y++) {
			for (x = 1; x < cave->width - 1; x++) {
				struct loc grid = loc(x, y);

				/*
				 * Don't care about impassable terrain that's
				 * not a closed or secret door or impassable
				 * rubble.
				 */
				if (!square_ispassable(cave, grid) &&
					!square_isdoor(cave, grid) &&
					!square_isrubble(cave, grid)) continue;

				/* Can we get there? */
				if (cave_dist[y][x] >= 0) {

					/* Is it a  down stairs? */
					if (square_isdownstairs(cave, grid)) {

						has_dsc_from_stairs = false;

						/* debug
						msg("dist to stairs: %d",cave_dist[y][x]); */
					}
					continue;
				}

				/* Ignore vaults as they are often disconnected */
				if (square_isvault(cave, grid)) continue;

				/* We have a disconnected area */
				has_dsc = true;
			}
		}

		if ((use_stairs && !square_isupstairs(cave, player->grid)
				&& !OPT(player, birth_force_descend))
				|| ((!use_stairs
				|| OPT(player, birth_force_descend))
				&& !square_ispassable(cave, player->grid))) {
			has_bad_start = true;
			bad_starts++;
			if (gs.level_type >= 0) {
				++gs.badst_counts[gs.level_type];
			}
		} else {
			has_bad_start = false;
		}

		if (has_dsc_from_stairs) {
			dsc_from_stairs++;
			if (gs.level_type >= 0) {
				++gs.disdstair_counts[gs.level_type];
			}
		}

		if (has_dsc) {
			dsc_area++;
			if (gs.level_type >= 0) {
				++gs.disarea_counts[gs.level_type];
			}
		}

		if (has_bad_start || has_dsc || has_dsc_from_stairs) {
			if (disfile) {
				char label[100] = "Level with";

				if (has_bad_start) {
					(void) my_strcat(label,
						" Bad Player Start",
						sizeof(label));
					if (has_dsc || has_dsc_from_stairs) {
						my_strcat(label,
							(has_dsc && has_dsc_from_stairs) ?
							"," : " and",
							sizeof(label));
					}
				}
				if (has_dsc) {
					(void) my_strcat(label,
						" Disconnected Non-Vault",
						sizeof(label));
					if (has_dsc_from_stairs) {
						my_strcat(label,
							(has_bad_start) ?
							", and" : " and",
							sizeof(label));
					}
				}
				if (has_dsc_from_stairs) {
					(void) my_strcat(label,
						" All Downstairs Inaccessible",
						sizeof(label));
				}
				dump_level_body(disfile, label, cave,
					cave_dist);
			}
			if (stop_on_disconnect) running = false;
		}

		/* Free arrays */
		for (y = 0; y < cave->height; y++)
			mem_free(cave_dist[y]);
		mem_free(cave_dist);

		if (check_break(true, 0)) {
			running = false;
		}
	}

	(void)check_break(true, 2);
	msg("Total levels with bad starts: %ld", bad_starts);
	msg("Total levels with disconnected areas: %ld",dsc_area);
	msg("Total levels isolated from stairs: %ld",dsc_from_stairs);
	if (disfile) {
		dump_level_footer(disfile);
		if (file_close(disfile)) {
			msg("Map is in disconnect.html.");
		}
	}
	if (gstfile) {
		dump_generation_stats(gstfile, &gs);
		if (file_close(gstfile)) {
			msg("Level generation statistics are in disconnect_gstat.txt");
		}
	}

	cleanup_generation_stats(&gs);

	/* Redraw the level */
	do_cmd_redraw();
}


#else /* USE_STATS */

bool stats_are_enabled(void)
{
	msg("Statistics generation not turned on in this build.");
	return false;
}

void stats_collect(int nsim, int simtype)
{
}

void disconnect_stats(int nsim, bool stop_on_disconnect)
{
}

void pit_stats(int nsim, int pittype, int depth_min, int depth_max)
{
}
#endif /* USE_STATS */

/**
 * Visit all grids in a chunk and report requested counts.
 * \param c Is the chunk to use.
 * \param gpreds Is a n_gpred element array.  For each element in the array,
 * the in_vault_count, in_room_count, and in_other_count fields are set to
 * zero at the start of this function.  Then for each grid in the chunk where
 * the pred field evaluates to be true, the following is done: if
 * square_isvault() is also true for that grid, in_vault_count is incremented;
 * if square_isvault() is not true but square_isroom() is true for that grid,
 * in_room_count is incremented; if both square_isvault() and square_isroom()
 * ar false for that grid, in_other_count is incremented.
 * \param n_gpred Is the number of elements in gpreds.
 * \param npreds Is a n_npred element array.  For each element in the array,
 * all elmeents of vault_histogram, room_histogram, and other_histogram are
 * set to zero as the start of this function.  Then for each grid in the chunk
 * where the pred field evaluates to be true, count the number of immediate
 * neighbors where the neigh field evaluates to be true.  If square_isvault()
 * is true for the grid, increment the vault_histogram element corresponding to
 * that count; if square_isvault() is not true but square_isroom() is true for
 * the grid, increment the room_histogram element correspoding to that count;
 * if both square_isvault() and square_isroom() are false for the grid,
 * increment the other_histogram element corresponding to that count.
 * \param n_npred Is the number of elements in npreds.
 */
void stat_grid_counter(struct chunk *c, struct grid_counter_pred *gpreds,
		int n_gpred, struct neighbor_counter_pred *npreds, int n_npred)
{
	int i;
	struct loc grid;

	/* Initialize counts. */
	for (i = 0; i < n_gpred; ++i) {
		gpreds[i].in_vault_count = 0;
		gpreds[i].in_room_count = 0;
		gpreds[i].in_other_count = 0;
	}
	for (i = 0; i < n_npred; ++i) {
		int j;

		for (j = 0; j < 9; ++j) {
			npreds[i].vault_histogram[j] = 0;
			npreds[i].room_histogram[j] = 0;
			npreds[i].other_histogram[j] = 0;
		}
	}

	/* Visit every grid. */
	for (grid.y = 0; grid.y < c->height; ++grid.y) {
		for (grid.x = 0; grid.x < c->width; ++grid.x) {
			if (square_isvault(c, grid)) {
				for (i = 0; i < n_gpred; ++i) {
					if ((*gpreds[i].pred)(c, grid)) {
						++gpreds[i].in_vault_count;
					}
				}
				for (i = 0; i < n_npred; ++i) {
					if ((npreds[i].pred)(c, grid)) {
						int count = count_neighbors(
							NULL, c, grid,
							npreds[i].neigh, false);

						assert(count >= 0 &&
							count <= 8);
						++npreds[i].vault_histogram[count];
					}
				}
			} else if (square_isroom(c, grid)) {
				for (i = 0; i < n_gpred; ++i) {
					if ((*gpreds[i].pred)(c, grid)) {
						++gpreds[i].in_room_count;
					}
				}
				for (i = 0; i < n_npred; ++i) {
					if ((npreds[i].pred)(c, grid)) {
						int count = count_neighbors(
							NULL, c, grid,
							npreds[i].neigh, false);

						assert(count >= 0 &&
							count <= 8);
						++npreds[i].room_histogram[count];
					}
				}
			} else {
				for (i = 0; i < n_gpred; ++i) {
					if ((*gpreds[i].pred)(c, grid)) {
						++gpreds[i].in_other_count;
					}
				}
				for (i = 0; i < n_npred; ++i) {
					if ((npreds[i].pred)(c, grid)) {
						int count = count_neighbors(
							NULL, c, grid,
							npreds[i].neigh, false);

						assert(count >= 0 &&
							count <= 8);
						++npreds[i].other_histogram[count];
					}
				}
			}
		}
	}
}

static bool is_easily_traversed(struct chunk *c, struct loc grid)
{
	return square_ispassable(c, grid) || square_isdoor(c, grid) ||
		square_isrubble(c, grid);
}

static bool is_floor_trap(struct chunk *c, struct loc grid)
{
	/* Using square_istrap by itself will include locked doors. */
	return square_istrap(c, grid) && !square_iscloseddoor(c, grid);
}

static bool is_impassable_rubble(struct chunk *c, struct loc grid)
{
	return !square_ispassable(c, grid) && square_isrubble(c, grid);
}

static bool is_passable_rubble(struct chunk *c, struct loc grid)
{
	return square_ispassable(c, grid) && square_isrubble(c, grid);
}

static bool is_magma_treasure(struct chunk *c, struct loc grid)
{
	return square_ismagma(c, grid) && square_hasgoldvein(c, grid);
}

static bool is_quartz_treasure(struct chunk *c, struct loc grid)
{
	return square_isquartz(c, grid) && square_hasgoldvein(c, grid);
}

/**
 * Use stat_grid_counter() to get the grid counts and immediate neighborhood
 * characteristics most likely to be useful for assessing map quality and
 * balance.
 * \param c Is the chunk to use.
 * \param counts Is a three element array of the count structures.  The first
 * element will hold the count of the features in vaults.  The second element
 * will hold the count of the features in rooms that are not also vaults.  The
 * third element will hold the count of features that are neither in vaults nor
 * rooms.  For all three, the traversable_neighbor_histogram field has the
 * histogram of the number of immediate neighbors that are fairly easily
 * traversed by the player (square_ispassable(), square_isdoor(), or
 * square_isrubble()) for all easily traversable grids in the respective
 * category (vault, room, other).  For the other category, that's a measure of
 * how often corridors bend, intersect, or bunch up into wide corridors.
 */
void stat_grid_counter_simple(struct chunk *c, struct grid_counts counts[3])
{
	struct grid_counter_pred gpreds[] = {
		{ square_isfloor, 0, 0, 0 },
		{ square_isupstairs, 0, 0, 0 },
		{ square_isdownstairs, 0, 0, 0 },
		{ is_floor_trap, 0, 0, 0 },
		{ square_isfiery, 0, 0, 0 },
		{ is_impassable_rubble, 0, 0, 0 },
		{ is_passable_rubble, 0, 0, 0 },
		{ is_magma_treasure, 0, 0, 0 },
		{ is_quartz_treasure, 0, 0, 0 },
		{ square_isopendoor, 0, 0, 0 },
		{ square_iscloseddoor, 0, 0, 0 },
		{ square_isbrokendoor, 0, 0, 0 },
		{ square_issecretdoor, 0, 0, 0 },
	};
	struct neighbor_counter_pred npreds[] = {
		{ is_easily_traversed, is_easily_traversed,
			{ 0, 0, 0, 0, 0, 0, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 0, 0 },
			{ 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	};
	int i;

	stat_grid_counter(c, gpreds, (int) N_ELEMENTS(gpreds),
		npreds, (int) N_ELEMENTS(npreds));
	counts[0].floor = gpreds[0].in_vault_count;
	counts[0].upstair = gpreds[1].in_vault_count;
	counts[0].downstair = gpreds[2].in_vault_count;
	counts[0].trap = gpreds[3].in_vault_count;
	counts[0].lava = gpreds[4].in_vault_count;
	counts[0].impass_rubble = gpreds[5].in_vault_count;
	counts[0].pass_rubble = gpreds[6].in_vault_count;
	counts[0].magma_treasure = gpreds[7].in_vault_count;
	counts[0].quartz_treasure = gpreds[8].in_vault_count;
	counts[0].open_door = gpreds[9].in_vault_count;
	counts[0].closed_door = gpreds[10].in_vault_count;
	counts[0].broken_door = gpreds[11].in_vault_count;
	counts[0].secret_door = gpreds[12].in_vault_count;
	for (i = 0; i < 9; ++i) {
		counts[0].traversable_neighbor_histogram[i] =
			npreds[0].vault_histogram[i];
	}
	counts[1].floor = gpreds[0].in_room_count;
	counts[1].upstair = gpreds[1].in_room_count;
	counts[1].downstair = gpreds[2].in_room_count;
	counts[1].trap = gpreds[3].in_room_count;
	counts[1].lava = gpreds[4].in_room_count;
	counts[1].impass_rubble = gpreds[5].in_room_count;
	counts[1].pass_rubble = gpreds[6].in_room_count;
	counts[1].magma_treasure = gpreds[7].in_room_count;
	counts[1].quartz_treasure = gpreds[8].in_room_count;
	counts[1].open_door = gpreds[9].in_room_count;
	counts[1].closed_door = gpreds[10].in_room_count;
	counts[1].broken_door = gpreds[11].in_room_count;
	counts[1].secret_door = gpreds[12].in_room_count;
	for (i = 0; i < 9; ++i) {
		counts[1].traversable_neighbor_histogram[i] =
			npreds[0].room_histogram[i];
	}
	counts[2].floor = gpreds[0].in_other_count;
	counts[2].upstair = gpreds[1].in_other_count;
	counts[2].downstair = gpreds[2].in_other_count;
	counts[2].trap = gpreds[3].in_other_count;
	counts[2].lava = gpreds[4].in_other_count;
	counts[2].impass_rubble = gpreds[5].in_other_count;
	counts[2].pass_rubble = gpreds[6].in_other_count;
	counts[2].magma_treasure = gpreds[7].in_other_count;
	counts[2].quartz_treasure = gpreds[8].in_other_count;
	counts[2].open_door = gpreds[9].in_other_count;
	counts[2].closed_door = gpreds[10].in_other_count;
	counts[2].broken_door = gpreds[11].in_other_count;
	counts[2].secret_door = gpreds[12].in_other_count;
	for (i = 0; i < 9; ++i) {
		counts[2].traversable_neighbor_histogram[i] =
			npreds[0].other_histogram[i];
	}
}
