/**
 * \file z-form.h
 * \brief Low-level text formatting (snprintf() replacement)
 *
 * Copyright (c) 1997 Ben Harrison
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
 *
 * This file provides functions very similar to "sprintf()", but which
 * not only parse some additional "format sequences", but also enforce
 * bounds checking, and allow repeated "appends" to the same buffer.
 *
 * See "z-form.c" for more detailed information about the routines,
 * including a list of the legal "format sequences".
 *
 * This file makes use of both "z-util.c" and "z-virt.c"
 */
#ifndef INCLUDED_Z_FORM_H
#define INCLUDED_Z_FORM_H

#include "h-basic.h"

/* Available Functions */

extern size_t vstrnfmt(char *buf, size_t max, const char *fmt, va_list vp);
extern size_t strnfmt(char *buf, size_t max, const char *fmt, ...)
	ATTRIBUTE ((format (printf, 3, 4)));

extern char *vformat(const char *fmt, va_list vp);
extern void vformat_kill(void);

extern void strnfcat(char *str, size_t max, size_t *end, const char *fmt, ...)
	ATTRIBUTE ((format (printf, 4, 5)));

extern char *format(const char *fmt, ...)
	ATTRIBUTE ((format (printf, 1, 2)));

extern void plog_fmt(const char *fmt, ...)
	ATTRIBUTE ((format (printf, 1, 2)));

extern void quit_fmt(const char *fmt, ...)
	ATTRIBUTE ((format (printf, 1, 2)));

#endif /* INCLUDED_Z_FORM_H */
