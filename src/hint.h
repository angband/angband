/**
 * \file hint.h
 * \brief Hints for the player
 */

#ifndef HINT_H
#define HINT_H

/** Linked list entry for a single hint */
struct hint {
	char *hint;
	struct hint *next;
};

/**
 * Linked list of possible hints for the player; configured from hints.txt;
 * if there are any hints, storekeepers occassionally display random hints:
 * see ui-store.c
 */
extern struct hint *hints;

#endif /* HINT_H */
