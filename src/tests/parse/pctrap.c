/* parse/pctrap */
/* Exercise parsing used for chest_trap.txt. */

#include "unit-test.h"

#include "datafile.h"
#include "effects.h"
#include "obj-chest.h"
#include "player-timed.h"
#include "project.h"

int setup_tests(void **state) {
	*state = chest_trap_parser.init();
	return !*state;
}

int teardown_tests(void *state) {
	struct parser *p = (struct parser*)state;
	int r = 0;

	if (chest_trap_parser.finish(p)) {
		r = 1;
	}
	chest_trap_parser.cleanup();
	return r;
}

static int test_missing_header_record0(void *state) {
	struct parser *p = (struct parser*)state;
	enum parser_error r;

	null(parser_priv(p));
	r = parser_parse(p, "level:1");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "effect:TIMED_INC:POISONED");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "dice:10+d20");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "expr:L:PLAYER_LEVEL:+ 0");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "destroy:1");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "magic:1");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "msg:A puff of green gas surrounds you!");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	r = parser_parse(p, "msg-death:a poison needle");
	eq(r, PARSE_ERROR_MISSING_RECORD_HEADER);
	ok;
}

static int test_name0(void *state) {
	struct parser *p = (struct parser*)state;
	enum parser_error r = parser_parse(p, "name:gas trap");
	struct chest_trap *t;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->name);
	require(streq(t->name, "gas trap"));
	eq(t->level, 0);
	null(t->effect);
	/* The first trap defined gets a pval of 1. */
	eq(t->pval, 1);
	require(!t->destroy);
	require(!t->magic);
	null(t->msg);
	null(t->msg_death);
	ok;
}

static int test_level0(void *state) {
	struct parser *p = (struct parser*)state;
	enum parser_error r = parser_parse(p, "level:4");
	struct chest_trap *t;

	r = parser_parse(p, "level:4");
	eq(r, PARSE_ERROR_NONE);
	t  = (struct chest_trap*)parser_priv(p);
	notnull(t);
	eq(t->level, 4);
	ok;
}

static int test_missing_effect0(void *state) {
	struct parser *p = (struct parser*)state;
	/*
	 * Specifying effect details without an effect should not signal an
	 * error and leave the chest trap unmodified.
	 */
	enum parser_error r = parser_parse(p, "dice:10+d20");

	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "expr:L:PLAYER_LEVEL:+ 0");
	eq(r, PARSE_ERROR_NONE);
	ok;
}

static int test_effect0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Try with an effect that has no subtype, radius or other. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");
	struct chest_trap *t;
	struct effect *e;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	eq(e->index, EF_DAMAGE);
	null(e->dice);
	eq(e->y, 0);
	eq(e->x, 0);
	eq(e->subtype, 0);
	eq(e->radius, 0);
	eq(e->other, 0);
	null(e->msg);
	/* Try with an effect that has a subtype but no radius or other. */
	r = parser_parse(p, "effect:TIMED_INC:SLOW");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	eq(e->index, EF_TIMED_INC);
	null(e->dice);
	eq(e->y, 0);
	eq(e->x, 0);
	eq(e->subtype, TMD_SLOW);
	eq(e->radius, 0);
	eq(e->other, 0);
	/* Try with an effect that has a subtype and radius but no other. */
	r = parser_parse(p, "effect:SPOT:FIRE:1");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	eq(e->index, EF_SPOT);
	null(e->dice);
	eq(e->y, 0);
	eq(e->x, 0);
	eq(e->subtype, PROJ_FIRE);
	eq(e->radius, 1);
	eq(e->other, 0);
	/* Try with an effect that has a subtype, radius, and other. */
	r = parser_parse(p, "effect:SPOT:LIGHT_WEAK:2:10");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	eq(e->index, EF_SPOT);
	null(e->dice);
	eq(e->y, 0);
	eq(e->x, 0);
	eq(e->subtype, PROJ_LIGHT_WEAK);
	eq(e->radius, 2);
	eq(e->other, 10);
	ok;
}

static int test_effect_bad0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Try with an unrecognized effect. */
	enum parser_error r = parser_parse(p, "effect:XYZZY");

	eq(r, PARSE_ERROR_INVALID_EFFECT);
	/* Try with a recognized effect but an unrecognized subtype. */
	r = parser_parse(p, "effect:STAR:XYZZY");
	eq(r, PARSE_ERROR_INVALID_VALUE);
	ok;
}

static int test_dice0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Set up a new effect. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");
	struct chest_trap *t;
	struct effect *e;

	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "dice:7+3d4M10");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	notnull(e->dice);
	require(dice_test_values(e->dice, 7, 3, 4, 10));
	ok;
}

static int test_dice_bad0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Set up a new effect. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");

	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "dice:d4+1");
	eq(r, PARSE_ERROR_INVALID_DICE);
	ok;
}

static int test_missing_dice0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Set up a new effect. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");
	struct chest_trap *t;
	struct effect *e;

	eq(r, PARSE_ERROR_NONE);
	/*
	 * Specifying an expression without dice should not flag an error
	 * and not modify the trap.
	 */
	r = parser_parse(p, "expr:L:PLAYER_LEVEL:+ 0");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	e = t->effect;
	notnull(e);
	while (e->next) e = e->next;
	null(e->dice);
	ok;
}

static int test_expr0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Set up a new effect with dice. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");

	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "dice:10+5d$K");
	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "expr:K:PLAYER_LEVEL:/ 8 + 4");
	eq(r, PARSE_ERROR_NONE);
	ok;
}

static int test_expr_bad0(void *state) {
	struct parser *p = (struct parser*)state;
	/* Set up a new effect with dice. */
	enum parser_error r = parser_parse(p, "effect:DAMAGE");

	eq(r, PARSE_ERROR_NONE);
	r = parser_parse(p, "dice:10+5d$K");
	/* Try an expression with invalid operations. */
	r = parser_parse(p, "expr:K:PLAYER_LEVEL:^ 2");
	eq(r, PARSE_ERROR_BAD_EXPRESSION_STRING);
	/* Try to bind the expression to a variable that is not in the dice. */
	r = parser_parse(p, "expr:L:PLAYER_LEVEL:/ 3");
	eq(r, PARSE_ERROR_UNBOUND_EXPRESSION);
	ok;
}

static int test_destroy0(void *state) {
	struct parser *p = (struct parser*)state;
	/*
	 * Any non-zero value should lead the to trap's destroy field being
	 * true.
	 */
	enum parser_error r = parser_parse(p, "destroy:1");
	struct chest_trap *t;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(t->destroy);
	r = parser_parse(p, "destroy:5");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(t->destroy);
	/* A value of zero should leave the destroy field set to false. */
	r = parser_parse(p, "destroy:0");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(!t->destroy);
	ok;
}

static int test_magic0(void *state) {
	struct parser *p = (struct parser*)state;
	/*
	 * Any non-zero value should lead the to trap's magic field being
	 * true.
	 */
	enum parser_error r = parser_parse(p, "magic:1");
	struct chest_trap *t;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(t->magic);
	r = parser_parse(p, "magic:5");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(t->magic);
	/* A value of zero should leave the magic field set to false. */
	r = parser_parse(p, "magic:0");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	require(!t->magic);
	ok;
}

static int test_msg0(void *state) {
	struct parser *p = (struct parser*)state;
	enum parser_error r = parser_parse(p, "msg:The chest opens.");
	struct chest_trap *t;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->msg);
	require(streq(t->msg, "The chest opens."));
	/* Check that a second directive is appended to the first. */
	r = parser_parse(p, "msg:  It then tries to eat your hand!");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->msg);
	require(streq(t->msg, "The chest opens.  It then tries to eat "
		"your hand!"));
	ok;
}

static int test_msg_death0(void *state) {
	struct parser *p = (struct parser*)state;
	enum parser_error r = parser_parse(p, "msg-death:a grue");
	struct chest_trap *t;

	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->msg_death);
	require(streq(t->msg_death, "a grue"));
	/* Check that a second directive is appended to the first. */
	r = parser_parse(p, "msg-death:!");
	eq(r, PARSE_ERROR_NONE);
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->msg_death);
	require(streq(t->msg_death, "a grue!"));
	ok;
}

static int test_complete0(void *state)
{
	const char *lines[] = {
		"name:explosion device",
		"level:25",
		"effect:DAMAGE",
		"dice:5d8",
		"destroy:1",
		"msg:There is a sudden explosion!",
		"msg:  Everything inside the chest is destroyed!",
		"msg-death:an exploding chest"
	};
	struct parser *p = (struct parser*)state;
	struct chest_trap *t;
	struct effect *e;
	int i;

	for (i = 0; i < (int)N_ELEMENTS(lines); ++i) {
		enum parser_error r = parser_parse(p, lines[i]);

		eq(r, PARSE_ERROR_NONE);
	}
	t = (struct chest_trap*)parser_priv(p);
	notnull(t);
	notnull(t->name);
	require(streq(t->name, "explosion device"));
	/*
	 * This assumes the trap was the second one defined.  The ith trap
	 * defined has a pval of 2^(i - 1).
	 */
	eq(t->pval, 2);
	eq(t->level, 25);
	e = t->effect;
	notnull(e);
	eq(e->index, EF_DAMAGE);
	notnull(e->dice);
	require(dice_test_values(e->dice, 0, 5, 8, 0));
	eq(e->y, 0);
	eq(e->x, 0);
	eq(e->subtype, 0);
	eq(e->radius, 0);
	eq(e->other, 0);
	null(e->msg);
	null(e->next);
	require(t->destroy);
	require(!t->magic);
	notnull(t->msg);
	require(streq(t->msg, "There is a sudden explosion!  "
		"Everything inside the chest is destroyed!"));
	notnull(t->msg_death);
	require(streq(t->msg_death, "an exploding chest"));
	ok;
}

const char *suite_name = "parse/pctrap";
/*
 * test_missing_header_record0() has to be before test_name0() and
 * test_complete0().
 * test_missing_effect0() has to be after test_name0() and before
 * test_effect0(), test_effect_bad0(), test_dice0(), test_dice_bad0(),
 * test_missing_dice0(), text_expr0(), test_expr_bad0(), and test_complete0().
 * Unless otherwise indicated, all other functions have to be after
 * test_name0().
 */
struct test tests[] = {
	{ "missing_header_record0", test_missing_header_record0 },
	{ "name0", test_name0 },
	{ "level0", test_level0 },
	{ "missing_effect0", test_missing_effect0 },
	{ "effect0", test_effect0 },
	{ "effect_bad0", test_effect_bad0 },
	{ "dice0", test_dice0 },
	{ "dice_bad0", test_dice_bad0 },
	{ "missing_dice0", test_missing_dice0 },
	{ "expr0", test_expr0 },
	{ "expr_bad0", test_expr_bad0 },
	{ "destroy0", test_destroy0 },
	{ "magic0", test_magic0 },
	{ "msg0", test_msg0 },
	{ "msg_death0", test_msg_death0 },
	{ "complete0", test_complete0 },
	{ NULL, NULL }
};
