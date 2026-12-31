/**
 * \file ui-event.h
 * \brief Utility functions relating to UI events
 *
 * Copyright (c) 2011 Andi Sidwell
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
#ifndef INCLUDED_UI_EVENT_H
#define INCLUDED_UI_EVENT_H

/**
 * The various UI events that can occur.
 */
typedef enum
{
	EVT_NONE	= 0x0000,

	/* Basic events */
	EVT_KBRD	= 0x0001,	/* Keypress */
	EVT_MOUSE	= 0x0002,	/* Mousepress */
	EVT_RESIZE	= 0x0004,	/* Display resize */

	EVT_BUTTON	= 0x0008,	/* Button press */

	/* 'Abstract' events */
	EVT_ESCAPE	= 0x0010,	/* Get out of this menu */
	EVT_MOVE	= 0x0020,	/* Menu movement */
	EVT_SELECT	= 0x0040,	/* Menu selection */
	EVT_SWITCH	= 0x0080,	/* Menu switch */

	EVT_DISCONNECT	= 0x0100,	/* UI is disconnecting */
} ui_event_type;


/** Bit flag for key modifier state:  CONTROL present */
#define KC_MOD_CONTROL  0x01
/** Bit flag for key modifier state:  SHIFT present */
#define KC_MOD_SHIFT    0x02
/** Bit flag for key modifier state:  ALT present */
#define KC_MOD_ALT      0x04
/** Bit flag for key modifier state:  META present */
#define KC_MOD_META     0x08
/** Bit flag for key modifier state:  key is from the numeric keypad */
#define KC_MOD_KEYPAD   0x10

/**
 * Test if v falls in the range where CONTROL should be included in the
 * modifiers; see the description of struct keypress and its mods field
 * for more details.
 */
#define MODS_INCLUDE_CONTROL(v) \
	(((v) >= 0x01 && (v) <= 0x1F) ? false : true)

/**
 * Test if v falls in a range where SHIFT should be included in the modifiers;
 * see the description of struct keypress and its mods field for more details.
 */
#define MODS_INCLUDE_SHIFT(v) \
	((((v) >= 0x21 && (v) <= 0x2F) || \
			((v) >= 0x3A && (v) <= 0x60) || \
			((v) >= 0x7B && (v) <= 0x7E)) ? false : true)

/**
 * If the keycode you're trying to apply control to is between 0x40-0x5F
 * inclusive or 0x61-0x7A inclusive, then you should bitwise-and the keycode
 * with 0x1f and leave KC_MOD_CONTROL unset.  Otherwise, leave the keycode
 * alone and set KC_MOD_CONTROL in mods.
 *
 * This macro returns true in the former case and false in the latter.
 */
#define ENCODE_KTRL(v) \
	((((v) >= 0x40 && (v) <= 0x5F) || ((v) >= 0x61 && (v) <= 0x7A)) ? true : false)

/**
 * Given a character X, turn it into a control character.
 */
#define KTRL(X) \
	((X) & 0x1F)

/**
 * Given a control character X, turn it into its lowercase ASCII equivalent
 * unless it is 0x00 or 0x1B to 0x1F, then use the punctuation characters
 * that flank the uppercase ASCII letters.  The lowercase representation is
 * preferred because:
 *   1) Some front ends can distinguish between ctrl-lowercase_letter and
 *      ctrl-uppercase_letter, but others do not (GCU, for instance).
 *   2) The current command lookup only looks at the keycode and not whether
 *      any modifiers are set.  So, ctrl-lowercase_letter and
 *      ctrl-uppercase_letter to invoke a builtin command have the same effect
 *      in most cases because the same keycode is passed to the core and, with
 *      the front ends that set the shift modifier for ctrl-uppercase_letter,
 *      that modifier is ignored.
 *   3) A handful of platforms don't respond to at least some instances of
 *      ctrl-uppercase_letter.  The known ones are the GCU front end running
 *      on Cygwin and the GCU front end running in Apple's Terminal for macOS.
 *      In the latter case, the keystroke for ctrl-O never makes it the front
 *      end.  On Cygwin, I don't know what the cause of the problem is.
 * The punctuation characters flanking the uppercase letters are preferred
 * because that's what was used in the past and, on many keyboards, it's not
 * true that shift + a key giving the keycode for 0x60 or 0x7B to 0x7F results
 * in a keycode that is 0x40 or 0x5B to 0x5F.
 */
#define UN_KTRL(X) \
	(((X) < 0x01 || (X) > 0x1B) ? (X) + 64 : (X) + 96)


/**
 * Given a control character X, turn it into its uppercase ASCII equivalent.
 * Prefer using UN_KTRL() over this except for inscription testing and menu
 * shortcuts where there are clashes for the rogue-like keyset (UN_KTRL()
 * for the rogue-like ignore command, '^d', gives 'd' which clashes with the
 * drop command).
 */
#define UN_KTRL_CAP(X) \
	((X) + 64)

/*
 * Codes for specific keys to use as a keycode_t value.  We have between 0x80
 * and 0x9F before edging into displayable Unicode.  Beyond that, we use the
 * private use area in the basic multilingual plane, 0xE000 - 0xF8FF.
 */
/** Key code value for cursor down */
#define ARROW_DOWN    0x80
/** Key code value for cursor left */
#define ARROW_LEFT    0x81
/** Key code value for cursor right */
#define ARROW_RIGHT   0x82
/** Key code value for cursor up */
#define ARROW_UP      0x83

/** Key code value for the F1 function key */
#define KC_F1         0x84
/** Key code value for the F2 function key */
#define KC_F2         0x85
/** Key code value for the F3 function key */
#define KC_F3         0x86
/** Key code value for the F4 function key */
#define KC_F4         0x87
/** Key code value for the F5 function key */
#define KC_F5         0x88
/** Key code value for the F6 function key */
#define KC_F6         0x89
/** Key code value for the F7 function key */
#define KC_F7         0x8A
/** Key code value for the F8 function key */
#define KC_F8         0x8B
/** Key code value for the F9 function key */
#define KC_F9         0x8C
/** Key code value for the F10 function key */
#define KC_F10        0x8D
/** Key code value for the F11 function key */
#define KC_F11        0x8E
/** Key code value for the F12 function key */
#define KC_F12        0x8F
/** Key code value for the F13 function key */
#define KC_F13        0x90
/** Key code value for the F14 function key */
#define KC_F14        0x91
/** Key code value for the F15 function key */
#define KC_F15        0x92

/** Key code value for the help key */
#define KC_HELP       0x93
/** Key code value for the home key */
#define KC_HOME       0x94
/** Key code value for the page up key */
#define KC_PGUP       0x95
/** Key code value for the end key */
#define KC_END        0x96
/** Key code value for the page down key */
#define KC_PGDOWN     0x97
/** Key code value for the insert key */
#define KC_INSERT     0x98
/** Key code value for the pause key */
#define KC_PAUSE      0x99
/** Key code value for the break key */
#define KC_BREAK      0x9a
/** Key code value for the begin key */
#define KC_BEGIN      0x9b
/** Key code value for the enter key (carriage return is 0x0d in ASCII) */
#define KC_ENTER      0x9c
/** Key code value for the tab key (horizontal tab is 0x09 in ASCII) */
#define KC_TAB        0x9d
/** Key code value for the delete key */
#define KC_DELETE     0x9e
/** Key code value for the backspace key (backspace is 0x08 in ASCII) */
#define KC_BACKSPACE  0x9f
/** Key code value for the escape key */
#define ESCAPE        0xE000

/**
 * Analogous to isdigit() etc in ctypes
 */
#define isarrow(c)  ((c >= ARROW_DOWN) && (c <= ARROW_UP))

/**
 * Type capable of holding any input key we might want to use.
 */
typedef uint32_t keycode_t;

/**
 * Struct holding all relevant info for keypresses.
 */
struct keypress {
	ui_event_type type;
	keycode_t code;
	/**
	 * Encode what modifiers are in effect; either zero (no modifiers)
	 * or a bitwise-or of one or more of KC_MOD_CONTROL, KC_MOD_SHIFT,
	 * KC_MOD_ALT, KC_MOD_META, and KC_MOD_KEYPAD.
	 *
	 * The game assumes that, in certain cases, the effect of a modifier
	 * key will be encoded in the keycode itself (for example, 0x41 ('A' in
	 * ASCII or UTF-32) in code and zero in mods is used instead of 0x61
	 * ('a' in ASCII or UTF-32) in code and KC_MOD_SHIFT in mods).  In those
	 * cases (specified below), the value of this member should not
	 * include them as well:
	 *
	 *   - If the key is from the numeric keypad, include all the modifiers
	 *     and KC_MOD_KEYPAD in the value of this field.
	 *   - If the character generated is in the range, 0x01 to 0x1F, and the
	 *     keypress was from a key that without modifiers would be in 0x40
	 *     to 0x5F or 0x61 to 0x7A, CONTROL is encoded in the keycode, and
	 *     KC_MOD_CONTROL should not be included in the value of this
	 *     field. The macro, MODS_INCLUDE_CONTROL, can help with the first
	 *     part of that condition.  The macro, ENCODE_CONTROL, can help
	 *     with the second part of that condition.
	 *   - If the character generated is in 0x21 to 0x2F, 0x3A to 0x60,
	 *     or 0x7B to 0x7E, SHIFT is often used to produce those, and
	 *     KC_MOD_SHIFT should not be included in the value of this field.
	 *     The macro, MODS_INCLUDE_SHIFT, can help with that test.
	 *
	 * All those ranges above are inclusive.
	 */
	uint8_t mods;
};

/**
 * Null keypress constant, for safe initializtion.
 */
static struct keypress const KEYPRESS_NULL = {
	.type = EVT_NONE,
	.code = 0,
	.mods = 0
};

/**
 * Struct holding all relevant info for mouse clicks.
 */
struct mouseclick {
	ui_event_type type;
	uint8_t x;
	uint8_t y;
	uint8_t button;
	uint8_t mods;
};

/**
 * Union type to hold information about any given event.
 */
typedef union {
	ui_event_type type;
	struct mouseclick mouse;
	struct keypress key;
} ui_event;

/**
 * Easy way to initialise a ui_event without seeing the gory bits.
 */
static const ui_event EVENT_EMPTY = { .type = EVT_NONE };


/*** Functions ***/

keycode_t keycode_find_code(const char *str, size_t len);
const char *keycode_find_desc(keycode_t kc);
bool keycode_isprint(keycode_t kc);
void keypress_from_text(struct keypress *buf, size_t len, const char *str);
void keypress_to_text(char *buf, size_t len, const struct keypress *src,
		bool expand_backslash);
void keypress_to_readable(char *buf, size_t len, struct keypress src);

extern bool char_matches_key(wchar_t c, keycode_t key);

bool event_is_key(ui_event e, keycode_t key);
bool event_is_mouse(ui_event e, uint8_t button);
bool event_is_mouse_m(ui_event e, uint8_t button, uint8_t mods);

#endif /* INCLUDED_UI_EVENT_H */
