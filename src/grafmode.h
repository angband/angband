/**
 * \file grafmode.h
 * \brief Load a list of possible graphics modes.
 *
 * Copyright (c) 2011 Brett Reid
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
#ifndef INCLUDED_GRAFMODE_H
#define INCLUDED_GRAFMODE_H

#include "h-basic.h"

/** No graphics; always available */
#define GRAPHICS_NONE           0


/**
 * A graphics mode configured from lib/tiles/list.txt.
 */
typedef struct _graphics_mode {
	struct _graphics_mode *pNext;
	/** The non-zero identifier for this mode */
	uint8_t grafID;
	/** If non-zero, this mode needs alpha blending */
	uint8_t alphablend;
	/**
	 * If overdrawRow is not zero, the rows, overdrawRow, overdrawRow + 2,
	 * ..., overdrawMax correspond to the lower halves of tiles that are
	 * double the standard height.  The corresponding upper half of such a
	 * tile is in same column within the tileset as the lower half but in
	 * the previous row.
	 */
	uint8_t overdrawRow;
	/**
	 * If overdrawRow is not zero, the rows, overdrawRow, overdrawRow + 2,
	 * ..., overdrawMax correspond to the lower halves of tiles that are
	 * double the standard height.  The corresponding upper half of such a
	 * tile is in same column within the tileset as the lower half but in
	 * the previous row.
	 */
	uint8_t overdrawMax;
	/** Width, in pixels, of each individual tile */
	uint16_t cell_width;
	/** Height, in pixels, of each individual tile */
	uint16_t cell_height;
	/** The full directory name with the files for this mode */
	char path[256];
	/**
	 * "none" or the leaf file name for the preference file to use with
	 * this mode
	 */
	char pref[32];
	/**
	 * "" or the leaf file name, if any, for the image file with the tile
	 * set for this mode
	 */
	char file[32];
	/**
	 * The name to use for this mode when prompting the player to choose a
	 * mode
	 */
	char menuname[32];
} graphics_mode;

/**
 * An array (also traversible as a linked list) of the graphics modes
 * configured by lib/tiles/list.txt and a final element corresponding to the
 * mode for GRAPHICS_NONE
 */
extern graphics_mode *graphics_modes;
/**
 * If not NULL, points to the structure describing the current graphics mode
 */
extern graphics_mode *current_graphics_mode;
/** The largest identifier value from the configured graphics modes */
extern int graphics_mode_high_id;

bool init_graphics_modes(void);
void close_graphics_modes(void);
graphics_mode* get_graphics_mode(uint8_t id);

int is_dh_tile(int a, wchar_t c);

#endif /* INCLUDED_GRAFMODE_H */
