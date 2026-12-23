/**
 * \file z-rand.h
 * \brief A Random Number Generator for Angband
 *
 * Copyright (c) 1997 Ben Harrison, Randy Hutson
 * Copyright (c) 2010 Erik Osheim
 * 
 * See below for copyright on the WELL random number generator.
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

#ifndef INCLUDED_Z_RAND_H
#define INCLUDED_Z_RAND_H

#include "h-basic.h"

/**
 * Assumed maximum dungeon level.  This value is used for various 
 * calculations involving object and monster creation.  It must be at least 
 * 100. Setting it below 128 may prevent the creation of some objects.
 */
#define MAX_RAND_DEPTH	128

/**
 * A struct representing a strategy for making a dice roll.
 *
 * The result will be base + XdY + BONUS, where m_bonus is used in a
 * tricky way to determine BONUS.
 */
typedef struct random {
	int base;
	int dice;
	int sides;
	int m_bonus;
} random_value;

/**
 * A struct representing a random chance of success, such as 8 in 125 (6.4%).
 */
typedef struct random_chance_s {
	int32_t numerator;
	int32_t denominator;
} random_chance;

/**
 * The number of 32-bit integers worth of seed state.
 */
#define RAND_DEG 32

/**
 * Random aspects used by damcalc, m_bonus_calc, and ranvals
 */
typedef enum {
	MINIMISE,
	AVERAGE,
	MAXIMISE,
	EXTREMIFY,
	RANDOMISE
} aspect;


/**
 * Generates a random signed long integer X where "0 <= X < M" holds.
 *
 * The integer X falls along a uniform distribution.
 */
#define randint0(M) ((int32_t) Rand_div(M))


/**
 * Generates a random signed long integer X where "1 <= X <= M" holds.
 *
 * The integer X falls along a uniform distribution.
 */
#define randint1(M) ((int32_t) Rand_div(M) + 1)

/**
 * Generate a random signed long integer X where "A - D <= X <= A + D" holds.
 * Note that "rand_spread(A, D)" == "rand_range(A - D, A + D)"
 *
 * The integer X falls along a uniform distribution.
 */
#define rand_spread(A, D) ((A) + (randint0(1 + (D) + (D))) - (D))

/**
 * Return true one time in `x`.
 */
#define one_in_(x) (!randint0(x))

extern bool Rand_quick;
extern uint32_t Rand_value;

extern uint32_t state_i;
extern uint32_t STATE[RAND_DEG];

void Rand_state_init(uint32_t seed);
void Rand_init(void);
uint32_t Rand_div(uint32_t m);
int16_t Rand_normal(int mean, int stand);
int Rand_sample(int mean, int upper, int lower, int stand_u, int stand_l);

uint32_t Rand_simple(uint32_t m);

int damroll(int num, int sides);
int damcalc(int num, int sides, aspect dam_aspect);

int rand_range(int A, int B);

int16_t m_bonus(int max, int level);
int16_t m_bonus_calc(int max, int level, aspect bonus_aspect);

int randcalc(random_value v, int level, aspect rand_aspect);
bool randcalc_valid(random_value v, int test);
bool randcalc_varies(random_value v);

bool random_chance_check(random_chance c);

int random_chance_scaled(random_chance c, int scale);

extern void rand_fix(uint32_t val);

#endif /* INCLUDED_Z_RAND_H */
