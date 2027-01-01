/**
 * \file main-sdl2.c
 * \brief Angband SDL2 port
 *
 * Copyright (c) 1997 Ben Harrison and others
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

#include "angband.h"

#ifdef USE_SDL2

#include "sdl2/pui-ctrl.h"
#include "sdl2/pui-dlg.h"
#include "sdl2/pui-foc.h"
#include "sdl2/pui-misc.h"
#include "sdl2/pui-win.h"
#include "SDL_image.h"
#ifdef SOUND_SDL2
#include "SDL_mixer.h"
#endif
#include "SDL_revision.h"

#include "main.h"
#include "buildid.h"
#include "game-world.h"
#include "grafmode.h"
#include "init.h"
#include "parser.h"
#include "player-calcs.h"
#ifdef SOUND_SDL2
#include "sound.h"
#endif
#include "ui-command.h"
#include "ui-display.h"
#include "ui-game.h"
#include "ui-input.h"
#include "ui-map.h"
#include "ui-output.h"
#include "ui-prefs.h"
#include "ui-signals.h"
#include "ui-term.h"
#include "z-file.h"

#define MAX_SUBWINDOWS \
	ANGBAND_TERM_MAX
/* that should be plenty... */
#define MAX_WINDOWS 4

/*
 * Need the timer subsystem for momentary feedback about initiating an action
 * and for scroll bars
 */
#define INIT_SDL_FLAGS \
	(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER)
#define INIT_IMG_FLAGS \
	(IMG_INIT_PNG)

/* this is the main term screen, where all the action takes place */
#define MAIN_SUBWINDOW 0
/* for symmetry with main subwindow */
#define MAIN_WINDOW 0
/* size of the keypress queue (term->key_queue) */
#define SUBWINDOW_KEYQ_SIZE(subwindow_ptr) \
	((subwindow_ptr)->index == MAIN_SUBWINDOW ? 1024 : 32)

#define DEFAULT_DISPLAY 0

#define DEFAULT_CONFIG_FILE "sdl2init.txt"
#define DEFAULT_CONFIG_FILE_DIR \
	ANGBAND_DIR_USER

#define DEFAULT_ALPHA_FULL 0xFF
#define ALPHA_PERCENT(p) \
	(DEFAULT_ALPHA_FULL * (p) / 100)
#define DEFAULT_ALPHA_LOW \
	ALPHA_PERCENT(80)
/* for "Alpha" button; in percents */
#define DEFAULT_ALPHA_STEP 10
#define DEFAULT_ALPHA_LOWEST 0

#define DEFAULT_WALLPAPER "att-128.png"
#define DEFAULT_WALLPAPER_DIR \
	ANGBAND_DIR_ICONS
#define DEFAULT_WINDOW_ICON "att-32.png"
#define DEFAULT_WINDOW_ICON_DIR \
	ANGBAND_DIR_ICONS
#define DEFAULT_ABOUT_ICON "att-128.png"
#define DEFAULT_ABOUT_ICON_DIR \
	ANGBAND_DIR_ICONS

#define DEFAULT_FONT_HINTING \
	TTF_HINTING_LIGHT
/* border of subwindows, in pixels */
#define DEFAULT_BORDER 8
#define DEFAULT_XTRA_BORDER \
	(DEFAULT_BORDER * 2)
#define DEFAULT_VISIBLE_BORDER 2

/* XXX hack: the widest character present in a font
 * for determining font advance (width) */
#define GLYPH_FOR_ADVANCE 'W'
#define DEFAULT_VECTOR_FONT_SIZE 12

#define DEFAULT_FONT "10x20x.fon"

#define DEFAULT_DIALOG_FONT "8x13x.fon"

#define MAX_VECTOR_FONT_SIZE 64
#define MIN_VECTOR_FONT_SIZE 4

/**
 * Number of characters to show for each directory in the single file
 * selection dialog
 */
#define FILE_SINGLE_DIR_LENGTH (15)

/**
 * Number of characters to show for each file in the single file selection
 * dialog
 */
#define FILE_SINGLE_FILE_LENGTH (25)

/**
 * Horizontal spacing, in pixels, between components in the single file
 * selection dialog
 */
#define FILE_SINGLE_HOR_SPACE (16)

/** Default width, in screen pixels, for the preview part of the font browser */
#define FONT_BROWSER_PREVIEW_WIDTH (200)

/**
 * Default height, in screen pixels, for the preview part of the font browser
 */
#define FONT_BROWSER_PREVIEW_HEIGHT (100)

/**
 * Prepended to font names in the configuration file if the font is not
 * from the lib/fonts directory.
 */
#define CUSTOM_FONT_PREFIX "NOTPRESET,"

/* update period in window delays (160 milliseconds, assuming 60 fps) */
#define DEFAULT_IDLE_UPDATE_PERIOD 10

#define DEFAULT_WINDOW_BG_COLOR \
	COLOUR_L_DARK
#define DEFAULT_SUBWINDOW_BG_COLOR \
	COLOUR_DARK
#define DEFAULT_SUBWINDOW_CURSOR_COLOR \
	COLOUR_YELLOW
#define DEFAULT_SHADE_COLOR \
	COLOUR_SHADE
#define DEFAULT_SUBWINDOW_BORDER_COLOR \
	COLOUR_SHADE

#define DEFAULT_ERROR_COLOR \
	COLOUR_RED

/* shockbolt's tiles are 64x64; dungeon is 198 tiles long;
 * 64 * 198 is 12672 which is bigger than any possible texture! */
#define REASONABLE_MAP_TILE_WIDTH 16
#define REASONABLE_MAP_TILE_HEIGHT 16

/* angband needs at least 80x24 main term, else severe bugs happen */
#define MIN_COLS_MAIN 80
#define MIN_ROWS_MAIN 24
/* some reasonable values - we dont want the player to resize
 * the term into nothing! */
#define MIN_COLS_OTHER 12
#define MIN_ROWS_OTHER 3

#define MIN_TILE_WIDTH 1
#define MAX_TILE_WIDTH 9
#define MIN_TILE_HEIGHT 1
#define MAX_TILE_HEIGHT 9

#define DEFAULT_SNAP_RANGE(window) (window->app->def_font_w)

/**
 * Holds the private data for a sdlpui_dialog, used to represent a file
 * browser with single selection.  This is here, rather than in
 * sdl2/pui-dlg.{c,h}, because it uses directory handling functions from
 * z-file.{c,h}.  The type_code value in sdlpui_dialog for this type of
 * dialog is MY_DIALOG_FILE_SINGLE.
 */
struct my_file_single_dialog {
	char **names;	/**< flat array of names for the files, not directories,
				in the directory being browsed */
	char **dirs;	/**< flat array of names for the directories in the
				directory being browsed */
	char *cur;	/**< full path name, with a trailing path separator,
				for the directory being browsed */
	char *fallback; /**< path to use if the directory to be browsed could
				not be opened; may be NULL */
	SDL_bool (*filter_callback)(const char*, void*);
			/**< passed the full path to a file and returns
				whether that file should be included in names;
				may be NULL to include all files in names */
	void *filter_closure;
			/**< passed as the last argument to filter_callback */
	void (*select_callback)(struct sdlpui_dialog*, struct sdlpui_window*,
		int, void*);
			/**< invoked when changing the selected file; passed a
				pointer to the dialog, a pointer to its
				containing window, the index of the selection
				(-1 for no selection), and select_closure */
	void *select_closure;
			/**< passed as the last argument to select_callback */
	void (*dismiss_callback)(struct sdlpui_dialog*, struct sdlpui_window*,
		int, void*);
			/**< invoked when dismissing the dialog; passed a
				pointer to the dialog, a pointer to its
				containing window, the index of the selection
				(-1 for no selection), and dismiss_closure */
	void *dismiss_closure;
			/**< passed as the last argument to dismiss_callback */
	struct sdlpui_panel* panel;
			/**< optional part, NULL if unused, to allow
				specializing the file dialog to display extra
				information */
	struct sdlpui_control names_list;
			/**< scrolled list that presents names */
	struct sdlpui_control names_scroll;
			/**< the scroll bar attached to names_list */
	struct sdlpui_control names_label;
			/**< label attached to names_list */
	struct sdlpui_control dirs_list;
			/**< scrolled list that presents dirs */
	struct sdlpui_control dirs_scroll;
			/**< the scroll bar attached to dirs_list */
	struct sdlpui_control dirs_label;
			/**< label attached to dirs_list */
	struct sdlpui_control up_button;
			/**< when pressed, changes the directory being browsed
				to the parent of the current directory */
	struct sdlpui_control ok_button;
			/**< when pressed, dismisses the dialog and invokes
				dismiss_func with the current selection, if
				any */
	struct sdlpui_control cancel_button;
			/**< when pressed, dismisses the dialog and invokes
				dismiss_func with a selection of -1 */
	struct sdlpui_control refresh_button;
			/**< when pressed, rescans the directory and redraws
				the dialog; allow that since we do not monitor
				for filesystem changes */
	size_t l_curr;	/**< length of cur */
	size_t l_root;	/**< length of root portion of cur */
	int n_names;	/**< number of entries in use in names */
	int n_dirs;	/**< number of entries in use in dirs */
	int max_names;	/**< number of entries allocated in names */
	int max_dirs;	/**< number of entries allocated in dirs */
};

/**
 * Holds the private data for the panel inserted into the single file selection
 * dialog to make it appropriate for use as a font browser.  The panel allows
 * control of the font's size when the font is not bitmapped and a preview
 * rendering of some glyphs.  The type_code value in sdlpui_panel for this
 * type of panel is MY_FONT_BROWSER_PANEL.
 */
struct my_font_browser_panel {
	struct subwindow *subwindow;
	char *selected_file;
	TTF_Font *selected_font;
	struct sdlpui_control ptsz_bigdec_button;
	struct sdlpui_control ptsz_dec_button;
	struct sdlpui_control ptsz_label;
	struct sdlpui_control ptsz_inc_button;
	struct sdlpui_control ptsz_biginc_button;
	int point_size;
	int min_ptsz;
	int max_ptsz;
};

enum wallpaper_mode {
	/* so that we won't forget to actually set wallpaper */
	WALLPAPER_INVALID = 0,
	WALLPAPER_DONT_SHOW,
	WALLPAPER_TILED,
	WALLPAPER_CENTERED,
	WALLPAPER_SCALED
};

enum font_type {
	FONT_TYPE_INVALID = 0,
	FONT_TYPE_RASTER,
	FONT_TYPE_VECTOR
};

struct font_info {
	char *name;		/**< final component of path if one of the
					preset fonts; full path if not a
					preset font */
	int index;		/**< index of the font in the application's
					list of preset fonts or -1 if the font
					is not a preset font */
	enum font_type type;
};

struct ttf {
	TTF_Font *handle;
	struct { int w; int h; } glyph;
};

/* the array of ascii chars was generated by this perl script:
 * my $ascii = join '', map /\p{Print}/ ? $_ : ' ', map chr, 0 .. 127;
 * for (my $i = 0; $i < length($ascii); $i += 32) {
 *     my $s = substr $ascii, $i, 32;
 *     $s =~ s#\\#\\\\#g;
 *     $s =~ s#"#\\"#g;
 *     print qq(\t"$s"\n);
 * }
 * and then manually hacked to substitute the escape codes for the non-null
 * control characters (0x01 to 0x1f, and 0x7f) so the graphics characters at
 * those indices in Angband's packaged .fon files remain available, if the
 * user wants to access them (those characters are likely the ones specified by
 * code page 437, https://en.wikipedia.org/wiki/Code_page_437 ).
 */
static const char g_ascii_codepoints_for_cache[] =
	" \x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f"
	"\x10\x11\x12\x13\x14\x15\x16\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f"
	" !\"#$%&'()*+,-./0123456789:;<=>?"
	"@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_"
	"`abcdefghijklmnopqrstuvwxyz{|}~\x7f";
/* Simple font cache. Only for ascii (which is like 99.99% (?) of what the game
 * displays, anyway) */
#define ASCII_CACHE_SIZE \
		(N_ELEMENTS(g_ascii_codepoints_for_cache) - 1)
struct font_cache {
	SDL_Texture *texture;
	/* it wastes some space... so what? */
	SDL_Rect rects[ASCII_CACHE_SIZE];
};
/* 0 is also a valid codepoint, of course... that's just for finding bugs */
#define IS_CACHED_ASCII_CODEPOINT(c) \
		((c) > 0 && (c) < ASCII_CACHE_SIZE)

struct font {
	struct ttf ttf;
	struct font_info *info;
	/** size for the font if not a bitmapped font; otherwise 0 */
	int size;

	struct font_cache cache;
};

struct subwindow_border {
	bool visible;
	bool error;
	SDL_Color color;
	int width;
};

struct subwindow_config {
	char *font_name;
	int font_size;
};

struct window_config {
	int renderer_flags;
	int renderer_index;
	int window_flags;

	char *wallpaper_path;
	char *font_name;
	int font_size;
};

/** struct subwindow is representation of angband's term */
struct subwindow {
	bool inited;
	bool loaded;
	bool linked;
	bool visible;

	struct subwindow_config *config;

	/** top in z-order */
	bool top;
	bool always_top;

	unsigned index;

	int rows;
	int cols;

	/** struct ttf also has this information; these members are
	 * just for convenience */
	int font_width;
	int font_height;

	/**
	 * These are transiently used during font selection for the subwindow.
	 * The font size must be >= min_font_size and < max_font_size to
	 * match the constraints of the subwindow's miniumum number of columns
	 * and rows and the size of the window containing the subwindow.
	 */
	int min_font_size, max_font_size;

	/** coordinates of full rect are relative to coordinates of window
	 * (basically, full rect is texture) */
	SDL_Rect full_rect;
	/** coordinates of inner rect are relative to that of full rect */
	SDL_Rect inner_rect;
	/** for use when resizing term */
	SDL_Rect sizing_rect;
	/** version of full_rect for the opposite setting of fullscreen */
	SDL_Rect stored_rect;
	/** a one pixel texture, mostly for displaying something when
	 * the player is resizing term */
	SDL_Texture *aux_texture;

	/** background color */
	SDL_Color color;

	struct subwindow_border borders;

	SDL_Texture *texture;

	struct font *font;
	/**
	 * This is transiently used during font selection to hold a copy
	 * of font's info if it is not a preset font.
	 */
	struct font_info *custom_info;

	struct sdlpui_window *window;
	struct term *term;
	struct my_app *app;
};

struct graphics {
	SDL_Texture *texture;
	int id;
	int tile_pixel_w;
	int tile_pixel_h;

	int overdraw_row;
	int overdraw_max;
};

/* thats for dragging terms */
struct move_state {
	bool active;
	bool moving;

	int originx;
	int originy;

	struct subwindow *subwindow;
};

/* thats for resizing terms */
struct size_state {
	bool active;
	bool sizing;

	int originx;
	int originy;

	bool left;
	bool top;

	struct subwindow *subwindow;
};

struct wallpaper {
	int w;
	int h;
	SDL_Texture *texture;
	enum wallpaper_mode mode;
};

/** struct sdlpui_window is a real window on screen, it has one or more
 * subwindows (terms) in it */
struct sdlpui_window {
	bool inited;
	bool loaded;

	/** id is SDL's id, for use with events */
	Uint32 id;
	/** and this is our id, mostly for debugging */
	unsigned index;
	/** index of transiently outlined subwindow */
	unsigned outlined_subwindow;

	struct window_config *config;

	/** window has changed and must be redrawn */
	SDL_atomic_t dirty;
	/**
	 * when true, window is temporarily not in fullscreen mode because the
	 * application was stopped
	 */
	bool withdrawn_fullscreen;

	/** limiter for frames */
	Uint32 next_redraw;
	/** from display mode */
	int delay;

	/** as reported by SDL_GetWindowFlags() */
	Uint32 flags;

	/** position and size of window as it is on display */
	SDL_Rect full_rect;
	/** size of window without status bar, basically */
	SDL_Rect inner_rect;
	/** version of full_rect for the opposite setting of fullscreen */
	SDL_Rect stored_rect;

	SDL_Color color;
	/** for making terms transparent while moving or sizing them */
	Uint8 alpha;

	SDL_Window *window;
	SDL_Renderer *renderer;
	/** The font to use for this window's dialogs and menus */
	struct font *dialog_font;
	/** The status bar (i.e. menu bar) for the window */
	struct sdlpui_dialog *status_bar;
	/** The button in the status bar for moving the window */
	struct sdlpui_control *move_button;
	/** The button in the status bar for resizing the window */
	struct sdlpui_control *size_button;
	/** The about dialog; NULL if not currently displayed */
	struct sdlpui_dialog *infod;
	/** The keyboard shortcut dialog; NULL if not currently displayed */
	struct sdlpui_dialog *shorte;
	/** The SDL details dialog; NULL if not currently displayed */
	struct sdlpui_dialog *detaild;
	/** The font selection dialog; NULL if not currently displayed */
	struct sdlpui_dialog *fontd;

	int pixelformat;

	struct wallpaper wallpaper;
	struct sdlpui_stipple stipple;
	struct move_state move_state;
	struct size_state size_state;
	struct graphics graphics;

	struct subwindow *subwindows[MAX_SUBWINDOWS];

	/** Point back to the containing application */
	struct my_app *app;

	/**
	 * These are the head and tail of the stack of menus/dialogs for this
	 * window.  Both will be NULL if no menus/dialogs are active.
	 */
	struct sdlpui_dialog *d_head, *d_tail;
};

struct shortcut_editor_data {
	struct sdlpui_control labels[MAX_WINDOWS];
	struct sdlpui_control shortcut_displays[MAX_WINDOWS];
	struct sdlpui_control change_buttons[MAX_WINDOWS];
	struct sdlpui_control clear_buttons[MAX_WINDOWS];
	struct sdlpui_control prompt_label;
	struct sdlpui_control close_button;
	struct sdlpui_control reset_button;
	int changing_shortcut;
};

struct my_app {
	/**
	 * The string ANGBAND_DIR_USER is freed before calling quit_hook(),
	 * so we need to save the path to the config file.
	 */
	char config_file[4096];
	/** the game's color table translated into what SDL expects */
	SDL_Color colors[MAX_COLORS];
	/**
	 * fonts from the game's lib/fonts directory that can be selected
	 * directly from the menus
	 */
	struct font_info *fonts;
	/**
	 * NULL or the most recently visited directory by the font browser
	 */
	char *last_font_dir;
	struct subwindow subwindows[MAX_SUBWINDOWS];
	struct sdlpui_window windows[MAX_WINDOWS];
	struct keypress menu_shortcuts[MAX_WINDOWS];
	/**
	 * point to the window that should receive mouse and key events,
	 * respectively
	 */
	struct sdlpui_window *w_mouse;
	struct sdlpui_window *w_key;
	/** Number of entries stored in fonts */
	int font_count;
	/** Number of entries allocated in fonts */
	int font_alloc;
	/** Width and height on screen for the default font */
	int def_font_w, def_font_h;
	/**
	 * When an input flush is requested, ignore repeats of a key pressed
	 * before the flush.
	 */
	bool ignore_repeated_key;
	/** Was the last SDL_KEYDOWN event triggered by a repeating key */
	bool keydown_repeated;
	/**
	 * true if KC_MOD_KEYPAD will be sent for numeric keypad keys at the
	 * expense of not handling some keyboard layouts properly
	 */
	bool kp_as_mod;
	/** true if details about the SDL environment are to be logged. */
	bool print_sdl_details;

	SDL_GameController *controller;
};

/* Forward declarations */

static void init_globals(struct my_app *a);
static void free_globals(struct my_app *a);
static bool read_config_file(struct my_app *a);
static void dump_config_file(const struct my_app *a);
static void init_colors(struct my_app *a);
static void start_windows(struct my_app *a);
static void start_window(struct sdlpui_window *window);
static bool load_font(struct font *font);
static bool reload_font(struct subwindow *subwindow,
		const struct font_info *info, int size);
static void free_font_info(struct font_info *font_info);
static void free_font(struct font *font);
static const struct font_info *find_font_info(const struct font_info *fonts,
		int nfonts, const char *name);
static struct font *make_font(const struct sdlpui_window *window,
		const struct font_info *info, int size);
static struct sdlpui_window *get_new_window(struct my_app *a, unsigned index);
static void wipe_window(struct sdlpui_window *window, int display);
/* create default config for spawning a window via gui */
static void wipe_window_aux_config(struct sdlpui_window *window);
static void adjust_window_geometry(struct sdlpui_window *window);
static void free_window(struct sdlpui_window *window);
static struct sdlpui_window *get_window_by_id(struct my_app *a, Uint32 id);
static struct sdlpui_window *get_window_direct(struct my_app *a,
		unsigned index);
static void resize_window(struct sdlpui_window *window, int w, int h);
static void resize_subwindow(struct subwindow *subwindow);
static struct subwindow *get_new_subwindow(struct my_app *a, unsigned index);
static void load_subwindow(struct sdlpui_window *window,
		struct subwindow *subwindow);
static bool is_subwindow_loaded(struct my_app *a, unsigned index);
static struct subwindow *transfer_subwindow(struct sdlpui_window *window,
		unsigned index);
static struct subwindow *get_subwindow_by_xy(const struct sdlpui_window *window,
		int x, int y);
static struct subwindow *get_subwindow_by_index(
		const struct sdlpui_window *window, unsigned index,
		bool visible);
static struct subwindow *get_subwindow_direct(struct my_app *a, unsigned index);
/* this function loads new subwindow if it's not already loaded */
static struct subwindow *make_subwindow(struct sdlpui_window *window,
		unsigned index);
static void sort_to_top(struct sdlpui_window *window);
static void bring_to_top(struct sdlpui_window *window,
		struct subwindow *subwindow);
static bool is_font_file(const char *path);
static void render_borders(struct subwindow *subwindow);
static SDL_Texture *load_image(const struct sdlpui_window *window,
		const char *path);
static void reload_all_graphics(struct my_app *a, graphics_mode *mode);
static void free_graphics(struct graphics *graphics);
static void load_terms(struct my_app *a);
static void load_term(struct subwindow *subwindow);
static void clear_pw_flag(struct subwindow *subwindow);
static bool adjust_subwindow_geometry(const struct sdlpui_window *window,
		struct subwindow *subwindow);
static bool is_ok_col_row(const struct subwindow *subwindow,
		const SDL_Rect *rect, int cell_w, int cell_h);
static void resize_rect(SDL_Rect *rect,
		int left, int top, int right, int bottom);
static void crop_rects(SDL_Rect *src, SDL_Rect *dst);
static bool is_point_in_rect(int x, int y, const SDL_Rect *rect);
static bool is_close_to(int a, int b, unsigned range);
static void handle_window_closed(struct my_app *a,
		struct sdlpui_window *window);
static void refresh_angband_terms(struct my_app *a);
static void wait_anykey(struct my_app *a);
static void keyboard_event_to_angband_key(const SDL_KeyboardEvent *key,
		bool kp_as_mod, keycode_t *ch, uint8_t *mods);
static void textinput_event_to_angband_key(const SDL_TextInputEvent *key,
		bool kp_as_mod, keycode_t *ch, uint8_t *mods);
static void recreate_textures(struct my_app *a, bool all);

/* Global variables. */

const char help_sdl2[] = "SDL2 frontend, subopts -v";
static struct my_app g_app;
static Uint32 MY_DIALOG_FILE_SINGLE;
static Uint32 MY_FONT_BROWSER_PANEL;
static Uint32 MY_SHORTCUT_EDITOR;

static void render_file_single(struct sdlpui_dialog *d,
		struct sdlpui_window *w)
{
	struct SDL_Renderer *r = sdlpui_get_renderer(w);
	SDL_Rect dst_r = d->rect;
	struct my_file_single_dialog *psd;
	const SDL_Color *color;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDLPUI_RENDER_TRACER("file single dialog", d, "(not extracted)",
		d->rect, d->rect, d->texture);

	SDL_SetRenderTarget(r, d->texture);
	color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_BG);
	SDL_SetRenderDrawColor(r, color->r, color->g, color->b, color->a);
	if (d->texture) {
		dst_r.x = 0;
		dst_r.y = 0;
		SDL_RenderClear(r);
	} else {
		SDL_RenderFillRect(r, &dst_r);
	}
	if (psd->dirs_label.ftb->render) {
		(*psd->dirs_label.ftb->render)(&psd->dirs_label, d, w, r);
	}
	if (psd->up_button.ftb->render) {
		(*psd->up_button.ftb->render)(&psd->up_button, d, w, r);
	}
	if (psd->dirs_list.ftb->render) {
		(*psd->dirs_list.ftb->render)(&psd->dirs_list, d, w, r);
	}
	if (psd->dirs_scroll.ftb->render) {
		(*psd->dirs_scroll.ftb->render)(&psd->dirs_scroll, d, w, r);
	}
	if (psd->names_label.ftb->render) {
		(*psd->names_label.ftb->render)(&psd->names_label, d, w, r);
	}
	if (psd->names_list.ftb->render) {
		(*psd->names_list.ftb->render)(&psd->names_list, d, w, r);
	}
	if (psd->names_scroll.ftb->render) {
		(*psd->names_scroll.ftb->render)(&psd->names_scroll, d, w, r);
	}
	if (psd->panel && psd->panel->ftb->render) {
		(*psd->panel->ftb->render)(psd->panel, d, w, r);
	}
	if (psd->ok_button.ftb->render) {
		(*psd->ok_button.ftb->render)(&psd->ok_button, d, w, r);
	}
	if (psd->cancel_button.ftb->render) {
		(*psd->cancel_button.ftb->render)(&psd->cancel_button, d, w, r);
	}
	if (psd->refresh_button.ftb->render) {
		(*psd->refresh_button.ftb->render)(&psd->refresh_button, d, w,
			r);
	}
}

static struct sdlpui_control *goto_file_single_first_control(
		struct sdlpui_dialog *d, struct sdlpui_window *w)
{
	struct my_file_single_dialog *psd;
	int comp_ind;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->cancel_button.ftb->get_interactable_component);
	comp_ind = (psd->cancel_button.ftb->get_interactable_component)(
		&psd->cancel_button, SDL_TRUE);
	sdlpui_begin_focus_transaction();
	(void)sdlpui_change_focus(&psd->cancel_button, comp_ind - 1,
		d, w, SDLPUI_ACTION_HINT_KEY, SDL_FALSE, SDL_TRUE);
	sdlpui_end_focus_transaction();
	return &psd->cancel_button;
}

static void step_file_single_control(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *c,
		SDL_bool forward)
{
	struct my_file_single_dialog *psd;
	struct sdlpui_control *controls[9];
	int comp_ind, ncntrl, ipanel, i, ncycle;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

	/*
	 * If the control is a compound control, handle stepping within it
	 * first.  If it is not a compound control or stepping within it fails,
	 * will need to step between controls.
	 */
	comp_ind = (c->ftb->step_within)
		? (*c->ftb->step_within)(c, forward) : 0;
	if (comp_ind) {
		sdlpui_begin_focus_transaction();
		(void)sdlpui_change_focus(c, comp_ind - 1, d, w,
			SDLPUI_ACTION_HINT_KEY, SDL_FALSE, SDL_TRUE);
		sdlpui_end_focus_transaction();
		return;
	}

	ncntrl = (int)(sizeof(controls) / sizeof(controls[0]));
	/* Put in focus order with the one that gets focus by default first. */
	controls[0] = &psd->cancel_button;
	controls[1] = &psd->refresh_button;
	controls[2] = &psd->dirs_list;
	controls[3] = &psd->dirs_scroll;
	controls[4] = &psd->up_button;
	controls[5] = &psd->names_list;
	controls[6] = &psd->names_scroll;
	/* This is a placeholder for the panel if there is one. */
	controls[7] = NULL;
	ipanel = 7;
	controls[8] = &psd->ok_button;

	/* Find the control in the dialog. */
	for (i = 0; i < ncntrl; ++i) {
		if (i != ipanel && c->id == controls[i]->id) {
			break;
		}
	}

	/*
	 * Find the control before or after, depending on forward, that can
	 * accept focus.
	 */
	ncycle = 0;
	while (1) {
		int comp_ind;

		if (ncycle >= ncntrl) {
			/* Tried all of the controls and none accepted focus. */
			break;
		}

		if (i >= ncntrl) {
			/* Did not find the control. */
			if (psd->panel && psd->panel->ftb->step_control) {
				/* Assume the control is in the panel. */
				if (psd->panel->ftb->step_control) {
					c = (*psd->panel->ftb->step_control)(
						psd->panel, d, w, c, forward);
				} else {
					c = NULL;
				}
				if (!c) {
					/*
					 * Could not step within the panel so
					 * try stepping outside.  Since we
					 * were stepping within the panel, that
					 * does not count towards ncycle.
					 */
					i = ipanel;
					continue;
				}
			} else {
				/*
				 * Go to the control that gets focus by default.
				 */
				i = 0;
				c = controls[0];
			}
		} else {
			if (forward) {
				++i;
				if (i == ncntrl) i = 0;
			} else {
				--i;
				if (i < 0) i = ncntrl - 1;
			}
			if (i == ipanel) {
				if (forward) {
					if (psd->panel && psd->panel->ftb->goto_first_control) {
						c = (*psd->panel->ftb->goto_first_control)(
							psd->panel, d, w);
					} else {
						c = NULL;
					}
				} else if (psd->panel) {
					if (psd->panel->ftb->goto_last_control) {
						c = (*psd->panel->ftb->goto_last_control)(
							psd->panel, d, w);
					} else if (psd->panel->ftb->goto_first_control) {
						c = (*psd->panel->ftb->goto_first_control)(
							psd->panel, d, w);
					} else {
						c = NULL;
					}
				} else {
					c = NULL;
				}
				if (!c) {
					++ncycle;
					continue;
				}
			} else {
				c = controls[i];
			}
		}

		comp_ind = (c->ftb->get_interactable_component)
			? (*c->ftb->get_interactable_component)(c, forward) : 0;
		if (comp_ind) {
			sdlpui_begin_focus_transaction();
			(void)sdlpui_change_focus(c, comp_ind - 1, d, w,
				SDLPUI_ACTION_HINT_KEY,  SDL_FALSE, SDL_TRUE);
			sdlpui_end_focus_transaction();
			break;
		}
		if (i < ncntrl) {
			++ncycle;
		}
	}
}

static struct sdlpui_control *find_file_single_control_containing(
		struct sdlpui_dialog *d, struct sdlpui_window *w, Sint32 x,
		Sint32 y, int *comp_ind)
{
	struct my_file_single_dialog *psd;
	struct sdlpui_control *c = NULL;
	int ind;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

	if (psd->panel && psd->panel->ftb->find_control_containing) {
		c = (*psd->panel->ftb->find_control_containing)(
			psd->panel, d, w, x, y, comp_ind);
		if (c) {
			return c;
		}
	}

	/* Make the coordinates relative to the dialog. */
	x -= d->rect.x;
	y -= d->rect.y;

	*comp_ind = 0;
	if (y < psd->ok_button.rect.y) {
		if (y < psd->dirs_list.rect.y) {
			if (y >= psd->up_button.rect.y
					&& y < psd->up_button.rect.y
					+ psd->up_button.rect.h
					&& x >= psd->up_button.rect.x
					&& x < psd->up_button.rect.x
					+ psd->up_button.rect.w) {
				c = &psd->up_button;
			}
		} else if (y <= psd->dirs_list.rect.y + psd->dirs_list.rect.h) {
			if (x >= psd->dirs_list.rect.x && x
					< psd->dirs_list.rect.x
					+ psd->dirs_list.rect.w) {
				if (psd->dirs_list.ftb->get_interactable_component_at) {
					ind = (*psd->dirs_list.ftb->get_interactable_component_at)(
						&psd->dirs_list, x, y);
					if (ind) {
						*comp_ind = ind - 1;
						c = &psd->dirs_list;
					}
				} else if (psd->dirs_list.ftb->get_interactable_component
						&& (*psd->dirs_list.ftb->get_interactable_component)(&psd->dirs_list, 1)) {
					c = &psd->dirs_list;
				}
			} else if (x >= psd->dirs_scroll.rect.x
					&& x < psd->dirs_scroll.rect.x
					+ psd->dirs_scroll.rect.w) {
				if (psd->dirs_scroll.ftb->get_interactable_component_at) {
					ind = (*psd->dirs_scroll.ftb->get_interactable_component_at)(
						&psd->dirs_scroll, x, y);
					if (ind) {
						*comp_ind = ind - 1;
						c = &psd->dirs_scroll;
					}
				} else if (psd->dirs_scroll.ftb->get_interactable_component
						&& (*psd->dirs_scroll.ftb->get_interactable_component)(&psd->dirs_scroll, 1)) {
					c = &psd->dirs_scroll;
				}
			} else if (x >= psd->names_list.rect.x
					&& x < psd->names_list.rect.x
					+ psd->names_list.rect.w) {
				if (psd->names_list.ftb->get_interactable_component_at) {
					ind = (*psd->names_list.ftb->get_interactable_component_at)(
						&psd->names_list, x, y);
					if (ind) {
						*comp_ind = ind - 1;
						c = &psd->names_list;
					}
				} else if (psd->names_list.ftb->get_interactable_component
						&& (*psd->names_list.ftb->get_interactable_component)(&psd->names_list, 1)) {
					c = &psd->names_list;
				}
			} else if (x >= psd->names_scroll.rect.x
					&& x < psd->names_scroll.rect.x
					+ psd->names_scroll.rect.w) {
				if (psd->names_scroll.ftb->get_interactable_component_at) {
					ind = (*psd->names_scroll.ftb->get_interactable_component_at)(
						&psd->names_scroll, x, y);
					if (ind) {
						*comp_ind = ind - 1;
						c = &psd->names_scroll;
					}
				} else if (psd->names_scroll.ftb->get_interactable_component
						&& (*psd->names_scroll.ftb->get_interactable_component)(&psd->names_scroll, 1)) {
					c = &psd->names_scroll;
				}
			}
		}
	} else if (y < psd->ok_button.rect.y + psd->ok_button.rect.h) {
		if (x >= psd->ok_button.rect.x && x < psd->ok_button.rect.x
				+ psd->ok_button.rect.w) {
			c = &psd->ok_button;
		} else if (x >= psd->cancel_button.rect.x
				&& x < psd->cancel_button.rect.x
				+ psd->cancel_button.rect.w) {
			c = &psd->cancel_button;
		} else if (x >= psd->refresh_button.rect.x
				&& x < psd->refresh_button.rect.x
				+ psd->refresh_button.rect.w) {
			c = &psd->refresh_button;
		}
	}
	if (!c || sdlpui_is_disabled(c)) {
		return NULL;
	}
	return c;
}

static void query_file_single_natural_size(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int *width, int *height)
{
	struct my_file_single_dialog *psd;
	int dw = 0, dh = 0, pw1, ph1, pw2, ph2, pw3, ph3, pw4, ph4, pw5, ph5,
		pw6, ph6, pw7, ph7;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

	if (psd->panel) {
		(*psd->panel->ftb->query_natural_size)(psd->panel, d, w,
			&dw, &dh);
	}

	(*psd->dirs_label.ftb->query_natural_size)(&psd->dirs_label, d, w,
		&pw1, &ph1);
	(*psd->up_button.ftb->query_natural_size)(&psd->up_button, d, w,
		&pw2, &ph2);
	(*psd->dirs_list.ftb->query_natural_size)(&psd->dirs_list, d, w,
		&pw3, &ph3);
	(*psd->dirs_scroll.ftb->query_natural_size)(&psd->dirs_scroll, d, w,
		&pw4, &ph4);
	(*psd->names_label.ftb->query_natural_size)(&psd->names_label, d, w,
		&pw5, &ph5);
	(*psd->names_list.ftb->query_natural_size)(&psd->names_list, d, w,
		&pw6, &ph6);
	(*psd->names_scroll.ftb->query_natural_size)(&psd->names_scroll, d, w,
		&pw7, &ph7);
	pw1 = MAX(pw1 + pw2 + FILE_SINGLE_HOR_SPACE, pw3 + pw4)
		+ MAX(pw5, pw6 + pw7) + FILE_SINGLE_HOR_SPACE;
	if (dw < pw1) {
		dw = pw1;
	}
	dh += MAX(ph1, MAX(ph2, ph5)) + MAX(ph3, MAX(ph4, MAX(ph6, ph7)));

	(*psd->ok_button.ftb->query_natural_size)(&psd->ok_button, d, w,
		&pw1, &ph1);
	(*psd->cancel_button.ftb->query_natural_size)(&psd->cancel_button, d, w,
		&pw2, &ph2);
	(*psd->refresh_button.ftb->query_natural_size)(&psd->refresh_button, d,
		w, &pw3, &ph3);
	pw1 += pw2 + pw3 + 2 * FILE_SINGLE_HOR_SPACE;
	if (dw < pw1) {
		dw = pw1;
	}
	/*
	 * Leave space between the buttons at the bottom of the dialog and the
	 * rest.
	 */
	dh += 3 * MAX(ph1, MAX(ph2, ph3));

	*width = dw;
	*height = dh;
}

static void resize_file_single(struct sdlpui_dialog *d, struct sdlpui_window *w,
		int width, int height)
{
	struct my_file_single_dialog *psd;
	int x, y, cw1, ch1, cw2, ch2, cw3, ch3, cw4, ch4, cw5, ch5, cw6, ch6,
		cw7, ch7, rowh;
	int old_iview, old_nvis, nvis;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

#ifndef NDEBUG
	{
		int dw, dh;

		query_file_single_natural_size(d, w, &dw, &dh);
		SDL_assert(width >= dw && height >= dh);
	}
#endif

	(*psd->dirs_label.ftb->query_natural_size)(&psd->dirs_label, d, w,
		&cw1, &ch1);
	(*psd->up_button.ftb->query_natural_size)(&psd->up_button, d, w,
		&cw2, &ch2);
	(*psd->names_label.ftb->query_natural_size)(&psd->names_label, d, w,
		&cw3, &ch3);
	rowh = MAX(ch1, MAX(ch2, ch3));
	(*psd->dirs_list.ftb->query_natural_size)(&psd->dirs_list, d, w,
		&cw4, &ch4);
	(*psd->dirs_scroll.ftb->query_natural_size)(&psd->dirs_scroll, d, w,
		&cw5, &ch5);
	(*psd->names_list.ftb->query_natural_size)(&psd->names_list, d, w,
		&cw6, &ch6);
	(*psd->names_scroll.ftb->query_natural_size)(&psd->names_scroll, d, w,
		&cw7, &ch7);

	y = 0;
	x = 0;

	psd->dirs_label.rect.x = x;
	psd->dirs_label.rect.y = y;
	if (psd->dirs_label.ftb->resize) {
		(*psd->dirs_label.ftb->resize)(&psd->dirs_label, d, w, cw1,
			rowh);
		SDL_assert(psd->dirs_label.rect.x == x);
		SDL_assert(psd->dirs_label.rect.y == y);
	} else {
		psd->dirs_label.rect.w = cw1;
		psd->dirs_label.rect.h = rowh;
	}
	x += cw1 + FILE_SINGLE_HOR_SPACE;
	if (x < cw4 + cw5 - cw2) {
		x = cw4 + cw5 - cw2;
	}
	psd->up_button.rect.x = x;
	psd->up_button.rect.y = y;
	if (psd->up_button.ftb->resize) {
		(*psd->up_button.ftb->resize)(&psd->up_button, d, w, cw2, rowh);
		SDL_assert(psd->up_button.rect.x == x);
		SDL_assert(psd->up_button.rect.y == y);
	} else {
		psd->up_button.rect.w = cw2;
		psd->up_button.rect.h = rowh;
	}
	x += cw2 + FILE_SINGLE_HOR_SPACE;
	psd->names_label.rect.x = x;
	psd->names_label.rect.y = y;
	if (psd->names_label.ftb->resize) {
		(*psd->names_label.ftb->resize)(&psd->names_label, d, w, cw3,
			rowh);
		SDL_assert(psd->names_label.rect.x == x);
		SDL_assert(psd->names_label.rect.y == y);
	} else {
		psd->names_label.rect.w = cw3;
		psd->names_label.rect.h = rowh;
	}

	y += rowh;
	rowh = MAX(ch4, MAX(ch5, MAX(ch6, ch7)));

	psd->dirs_list.rect.x = psd->dirs_label.rect.x;
	psd->dirs_list.rect.y = y;
	/*
	 * Changing the size can affect the number of visible elements.  Update
	 * the matching scroll bar's slider size, and, when necessary, its
	 * value and the list's first element in the viewport.
	 */
	if (sdlpui_get_values(&psd->dirs_list, d, w,
			SDLPUI_VC_VIEW_COUNT, &old_nvis,
			SDLPUI_VC_VIEW_START, &old_iview,
			SDLPUI_VC_NULL) != 2) {
		SDL_assert(0);
	}
	if (psd->dirs_list.ftb->resize) {
		(*psd->dirs_list.ftb->resize)(&psd->dirs_list, d, w,
			MAX(cw4, (psd->up_button.rect.x + psd->up_button.rect.w
			- psd->dirs_label.rect.x) - cw5), rowh);
		SDL_assert(psd->dirs_label.rect.x == psd->dirs_label.rect.x);
		SDL_assert(psd->dirs_label.rect.y == y);
	} else {
		psd->dirs_list.rect.w = MAX(cw4, (psd->up_button.rect.x
			+ psd->up_button.rect.w - psd->dirs_label.rect.x)
			- cw5);
		psd->dirs_list.rect.h = rowh;
	}
	if (sdlpui_get_values(&psd->dirs_list, d, w,
			SDLPUI_VC_VIEW_COUNT, &nvis,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	}
	if (nvis != old_nvis) {
		int slider_size = (psd->n_dirs < nvis)
			? ((psd->n_dirs > 0) ? psd->n_dirs - 1 : 0)
			: ((nvis > 0) ? nvis - 1 : 0);

		if (old_iview && old_iview + nvis >= psd->n_dirs) {
			int new_iview = (psd->n_dirs > nvis) ?
				psd->n_dirs - nvis : 0;

			if (sdlpui_set_values(&psd->dirs_list, d, w, SDL_FALSE,
					SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_VIEW_START, new_iview,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
			if (sdlpui_set_values(&psd->dirs_scroll, d, w,
					SDL_FALSE, SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_SLIDER_SIZE, slider_size,
					SDLPUI_VC_VALUE, new_iview,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
		} else if (sdlpui_set_values(&psd->dirs_scroll, d, w, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_SLIDER_SIZE, slider_size,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}

	psd->dirs_scroll.rect.x = psd->dirs_list.rect.x
		+ psd->dirs_list.rect.w;
	psd->dirs_scroll.rect.y = y;
	if (psd->dirs_scroll.ftb->resize) {
		(*psd->dirs_scroll.ftb->resize)(&psd->dirs_scroll, d, w,
			cw5, rowh);
		SDL_assert(psd->dirs_scroll.rect.x == psd->dirs_label.rect.x
			+ psd->dirs_list.rect.w);
		SDL_assert(psd->dirs_scroll.rect.y == y);
	} else {
		psd->dirs_scroll.rect.w = cw5;
		psd->dirs_scroll.rect.h = rowh;
	}

	psd->names_list.rect.x = psd->names_label.rect.x;
	psd->names_list.rect.y = y;
	/* As above, need to update the matching scroll bar. */
	if (sdlpui_get_values(&psd->names_list, d, w,
			SDLPUI_VC_VIEW_COUNT, &old_nvis,
			SDLPUI_VC_VIEW_START, &old_iview,
			SDLPUI_VC_NULL) != 2) {
		SDL_assert(0);
	}
	if (psd->names_list.ftb->resize) {
		(*psd->names_list.ftb->resize)(&psd->names_list, d, w,
			MAX(cw6, psd->names_label.rect.w - cw7), rowh);
		SDL_assert(psd->names_list.rect.x == psd->names_label.rect.x);
		SDL_assert(psd->names_list.rect.y == y);
	} else {
		psd->names_list.rect.w =
			MAX(cw6, psd->names_label.rect.w - cw7);
		psd->names_list.rect.h = rowh;
	}
	if (sdlpui_get_values(&psd->names_list, d, w,
			SDLPUI_VC_VIEW_COUNT, &nvis,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	}
	if (nvis != old_nvis) {
		int slider_size = (psd->n_names < nvis)
			? ((psd->n_names > 0) ? psd->n_names - 1 : 0)
			: ((nvis > 0) ? nvis - 1 : 0);

		if (old_iview && old_iview + nvis >= psd->n_names) {
			int new_iview = (psd->n_names > nvis) ?
				psd->n_names - nvis : 0;

			if (sdlpui_set_values(&psd->names_list, d, w, SDL_FALSE,
					SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_VIEW_START, new_iview,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
			if (sdlpui_set_values(&psd->names_scroll, d, w,
					SDL_FALSE, SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_SLIDER_SIZE, slider_size,
					SDLPUI_VC_VALUE, new_iview,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
		} else if (sdlpui_set_values(&psd->names_scroll, d, w,
				SDL_FALSE, SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_SLIDER_SIZE, slider_size,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}

	psd->names_scroll.rect.x = psd->names_list.rect.x
		+ psd->names_list.rect.w;
	psd->names_scroll.rect.y = y;
	if (psd->names_scroll.ftb->resize) {
		(*psd->names_scroll.ftb->resize)(&psd->names_scroll, d, w,
			cw7, rowh);
		SDL_assert(psd->names_scroll.rect.x == psd->names_label.rect.x
			+ psd->names_list.rect.w);
		SDL_assert(psd->names_scroll.rect.y == y);
	} else {
		psd->names_scroll.rect.w = cw7;
		psd->names_scroll.rect.h = rowh;
	}

	y += rowh;
	if (psd->panel) {
		int pw, ph;

		(*psd->panel->ftb->query_natural_size)(psd->panel, d, w,
			&pw, &ph);
		psd->panel->rect.x = 0;
		psd->panel->rect.y = y;
		if (psd->panel->ftb->resize) {
			(*psd->panel->ftb->resize)(psd->panel, d, w,
				width, ph);
			SDL_assert(psd->panel->rect.x == 0);
			SDL_assert(psd->panel->rect.y == y);
		} else {
			psd->panel->rect.w = width;
			psd->panel->rect.h = ph;
		}
		y += ph;
	}

	(*psd->ok_button.ftb->query_natural_size)(&psd->ok_button,
		d, w, &cw1, &ch1);
	(*psd->cancel_button.ftb->query_natural_size)(&psd->cancel_button,
		d, w, &cw2, &ch2);
	(*psd->refresh_button.ftb->query_natural_size)(&psd->refresh_button,
		d, w, &cw3, &ch3);
	rowh = MAX(ch1, MAX(ch2, ch3));
	x = (width - (cw1 + cw2 + cw3 + 2 * FILE_SINGLE_HOR_SPACE)) / 2;
	y = height - rowh;
	psd->ok_button.rect.x = x;
	psd->ok_button.rect.y = y;
	if (psd->ok_button.ftb->resize) {
		(*psd->ok_button.ftb->resize)(&psd->ok_button, d, w, cw1, rowh);
		SDL_assert(psd->ok_button.rect.x == x);
		SDL_assert(psd->ok_button.rect.y == y);
	} else {
		psd->ok_button.rect.w = cw1;
		psd->ok_button.rect.h = rowh;
	}
	x += cw1 + FILE_SINGLE_HOR_SPACE;
	psd->cancel_button.rect.x = x;
	psd->cancel_button.rect.y = y;
	if (psd->cancel_button.ftb->resize) {
		(*psd->cancel_button.ftb->resize)(&psd->cancel_button, d, w,
			cw2, rowh);
		SDL_assert(psd->cancel_button.rect.x == x);
		SDL_assert(psd->cancel_button.rect.y == y);
	} else {
		psd->cancel_button.rect.w = cw2;
		psd->cancel_button.rect.h = rowh;
	}
	x += cw2 + FILE_SINGLE_HOR_SPACE;
	psd->refresh_button.rect.x = x;
	psd->refresh_button.rect.y = y;
	if (psd->refresh_button.ftb->resize) {
		(*psd->refresh_button.ftb->resize)(&psd->refresh_button, d, w,
			cw3, rowh);
		SDL_assert(psd->refresh_button.rect.x == x);
		SDL_assert(psd->refresh_button.rect.y == y);
	} else {
		psd->refresh_button.rect.w = cw3;
		psd->refresh_button.rect.h = rowh;
	}

	d->rect.w = width;
	d->rect.h = height;
}

static Uint32 reassign_ids_file_single(struct sdlpui_dialog *d, Uint32 start)
{
	struct my_file_single_dialog *psd;
	Uint32 next = start;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

	if (psd->panel) {
		Uint32 count = (*psd->panel->ftb->reassign_ids)(psd->panel,
			start);

		if (!count) {
			return 0;
		}
		SDL_assert(count <= SDL_MAX_UINT32 - start);
		next += count;
	}
	if (next > SDL_MAX_UINT32 - 11) {
		return 0;
	}
	d->id = next++;
	psd->names_list.id = next++;
	psd->names_scroll.id = next++;
	psd->names_label.id = next++;
	psd->dirs_list.id = next++;
	psd->dirs_scroll.id = next++;
	psd->dirs_label.id = next++;
	psd->up_button.id = next++;
	psd->ok_button.id = next++;
	psd->cancel_button.id = next++;
	psd->refresh_button.id = next++;
	return next - start;
}

static void cleanup_file_single(struct sdlpui_dialog *d)
{
	struct my_file_single_dialog *psd;
	int i;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	d->ftb = NULL;
	d->priv = NULL;
	d->type_code = 0;

	if (psd->panel && psd->panel->ftb->cleanup) {
		(*psd->panel->ftb->cleanup)(psd->panel);
		SDL_free(psd->panel);
	}
	if (psd->names_list.ftb->cleanup) {
		(*psd->names_list.ftb->cleanup)(&psd->names_list);
	}
	if (psd->names_scroll.ftb->cleanup) {
		(*psd->names_scroll.ftb->cleanup)(&psd->names_scroll);
	}
	if (psd->names_label.ftb->cleanup) {
		(*psd->names_label.ftb->cleanup)(&psd->names_label);
	}
	if (psd->dirs_list.ftb->cleanup) {
		(*psd->dirs_list.ftb->cleanup)(&psd->dirs_list);
	}
	if (psd->dirs_scroll.ftb->cleanup) {
		(*psd->dirs_scroll.ftb->cleanup)(&psd->dirs_scroll);
	}
	if (psd->dirs_label.ftb->cleanup) {
		(*psd->dirs_label.ftb->cleanup)(&psd->dirs_label);
	}
	if (psd->up_button.ftb->cleanup) {
		(*psd->up_button.ftb->cleanup)(&psd->up_button);
	}
	if (psd->ok_button.ftb->cleanup) {
		(*psd->ok_button.ftb->cleanup)(&psd->ok_button);
	}
	if (psd->cancel_button.ftb->cleanup) {
		(*psd->cancel_button.ftb->cleanup)(&psd->cancel_button);
	}
	if (psd->refresh_button.ftb->cleanup) {
		(*psd->refresh_button.ftb->cleanup)(&psd->refresh_button);
	}

	if (psd->names) {
		for (i = 0; i < psd->n_names; ++i) {
			SDL_free(psd->names[i]);
		}
		SDL_free(psd->names);
	}
	if (psd->dirs) {
		for (i = 0; i < psd->n_dirs; ++i) {
			SDL_free(psd->dirs[i]);
		}
		SDL_free(psd->dirs);
	}
	if (psd->fallback) {
		SDL_free(psd->fallback);
	}
	if (psd->cur) {
		SDL_free(psd->cur);
	}
	SDL_free(psd);
}

static void render_file_single_name(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r, const SDL_Rect* dst_rect, int ind,
		SDL_bool selected, void *closure)
{
	struct my_file_single_dialog *psd = closure;
	const SDL_Color *color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	TTF_Font *font = sdlpui_get_ttf(w);
	SDL_Rect modified_dst;
	int width, height;

	SDL_assert(psd->n_names >= 0);
	if (!psd->n_names) {
		return;
	}
	SDL_assert(ind >= 0 && ind < psd->n_names);
	SDL_SetRenderDrawColor(r, color->r, color->g, color->b, color->a);
	if (selected) {
		/* Draw in reversed colors. */
		SDL_RenderFillRect(r, dst_rect);
		color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_BG);
		SDL_SetRenderDrawColor(r, color->r, color->g, color->b,
			color->a);
	}
	sdlpui_get_utf8_metrics(font, psd->names[ind], &width, &height);
	/*
	 * Leave blank space to the left and bottom, if the name is smaller
	 * than the space allocated for it in the control.
	 */
	modified_dst.x = dst_rect->x;
	modified_dst.y = dst_rect->y;
	modified_dst.w = (width < dst_rect->w) ? width : dst_rect->w;
	modified_dst.h = (height < dst_rect->h) ? height : dst_rect->h;
	sdlpui_render_utf8_line(r, font, color, &modified_dst, psd->names[ind]);
}

static void select_file_single_name(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind, void *closure)
{
	struct my_file_single_dialog *psd = closure;

	(void)hint;
	SDL_assert(ind == -1 || (ind >= 0 && ind < psd->n_names));
	if (psd->select_callback) {
		(*psd->select_callback)(d, w, ind, psd->select_closure);
	}
}

static void change_view_file_single_name(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind, void *closure)
{
	struct my_file_single_dialog *psd = closure;

	(void)hint;
	if (sdlpui_set_values(&psd->names_scroll, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_VALUE, ind, SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
}


static void scroll_file_single_files(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind)
{
	struct my_file_single_dialog *psd;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	if (sdlpui_set_values(&psd->names_list, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_VIEW_START, ind,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
}

static void render_file_single_dir(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r, const SDL_Rect* dst_rect, int ind,
		SDL_bool selected, void *closure)
{
	struct my_file_single_dialog *psd = closure;
	const SDL_Color *color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	TTF_Font *font = sdlpui_get_ttf(w);
	SDL_Rect modified_dst;
	int width, height;

	SDL_assert(psd->n_dirs >= 0);
	if (!psd->n_dirs) {
		return;
	}
	SDL_assert(ind >= 0 && ind < psd->n_dirs);
	if (selected) {
		/* Draw in reversed colors. */
		SDL_RenderFillRect(r, dst_rect);
		color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_BG);
		SDL_SetRenderDrawColor(r, color->r, color->g, color->b,
			color->a);
	}
	sdlpui_get_utf8_metrics(font, psd->dirs[ind], &width, &height);
	/*
	 * Leave blank space to the left and bottom, if the name is smaller
	 * than the space allocated for it in the control.
	 */
	modified_dst.x = dst_rect->x;
	modified_dst.y = dst_rect->y;
	modified_dst.w = (width < dst_rect->w) ? width : dst_rect->w;
	modified_dst.h = (height < dst_rect->h) ? height : dst_rect->h;
	sdlpui_render_utf8_line(r, font, color, &modified_dst, psd->dirs[ind]);
}

static int cmp_name(const void *f1, const void *f2)
{
	const char *name1 = *(const char**)f1;
	const char *name2 = *(const char**)f2;

	return SDL_strcmp(name1, name2);
}

static void populate_file_single_lists(struct my_file_single_dialog *psd)
{
	char file_part[1024], full_path[1024];
	ang_dir *dir;
	int i;

	/* Clear the old entries in the lists. */
	SDL_assert(psd->n_names <= psd->max_names
		&& (psd->names || psd->n_names == 0));
	for (i = 0; i < psd->n_names; ++i) {
		if (psd->names[i]) {
			SDL_free(psd->names[i]);
			psd->names[i] = NULL;
		}
	}
	psd->n_names = 0;
	SDL_assert(psd->n_dirs <= psd->max_dirs
		&& (psd->dirs || psd->n_dirs == 0));
	for (i = 0; i < psd->n_dirs; ++i) {
		if (psd->dirs[i]) {
			SDL_free(psd->dirs[i]);
			psd->dirs[i] = NULL;
		}
	}
	psd->n_dirs = 0;

	/* Build up the lists of directories and files present. */
	SDL_assert(psd->cur);
	dir = my_dopen(psd->cur);
	if (!dir) {
		/* Try the fallback directory instead. */
		char *normalized;
		size_t sz1;
		int nres;

		if (!psd->fallback) {
			quit_fmt("could not read the directory %s", psd->cur);
		}
		/*
		 * Normalize the path (make it absolute with no relative parts
		 * and no redundant path separators).  That simplifies how the
		 * directory browser works up the directory tree.
		 */
		sz1 = 1024;
		normalized = SDL_malloc(sz1);
		if (!normalized) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in "
				"populate_file_single_lists()");
			sdlpui_force_quit();
		}
		nres = path_normalize(normalized, sz1, psd->fallback, true,
			&psd->l_curr, &psd->l_root);
		if (nres == 1) {
			/* Try again with a buffer that should hold it. */
			SDL_assert(psd->l_curr > sz1);
			normalized = SDL_realloc(normalized, psd->l_curr);
			if (!normalized) {
				SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
					"out of memory in "
					"populate_file_single_lists()");
					sdlpui_force_quit();
				sdlpui_force_quit();
			}
			nres = path_normalize(normalized, psd->l_curr,
				psd->fallback, true, NULL, &psd->l_root);
		}
		if (nres != 0) {
			/* Could not normalize it. */
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not normalize %s", psd->fallback);
			sdlpui_force_quit();
		}
		/* Do not count trailing null. */
		--psd->l_curr;
		if (SDL_strcmp(psd->cur, normalized) == 0) {
			/*
			 * The fallback directory is the same as what failed
			 * so give up.
			 */
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not read the directory %s",
				psd->fallback);
			sdlpui_force_quit();
		}
		dir = my_dopen(psd->fallback);
		if (dir == NULL) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not read the directory %s and %s",
				psd->cur, psd->fallback);
			sdlpui_force_quit();
		}
		SDL_free(psd->cur);
		psd->cur = normalized;
	}
	alter_ang_dir_only_files(dir, false);
	while (my_dread(dir, file_part, sizeof(file_part))) {
		path_build(full_path, sizeof(full_path), psd->cur, file_part);
		if (dir_exists(full_path)) {
			/*
			 * It is a directory.  If it is readable and not "."
			 * nor "..", put it in the directory list.
			 */
			if (!streq(file_part, ".") && !streq(file_part, "..")) {
				ang_dir *dir2 = my_dopen(full_path);

				if (dir2) {
					my_dclose(dir2);
					if (psd->n_dirs == psd->max_dirs) {
						if (psd->max_dirs > INT_MAX / 2
								|| (size_t)psd->max_dirs
								> SIZE_MAX
								/ (2 * sizeof(char*))) {
							/*
							 * There are too many
							 * entries to represent
							 * in memory.
							 */
							continue;
						}
						psd->max_dirs = (psd->max_dirs) ?
							2 * psd->max_dirs : 16;
						psd->dirs =
							SDL_realloc(psd->dirs,
							psd->max_dirs
							* sizeof(char*));
						if (!psd->dirs) {
							SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
								"out of memory in "
								"populate_file_single_lists()");
							sdlpui_force_quit();
						}
					}
					psd->dirs[psd->n_dirs] =
						SDL_strdup(file_part);
					if (!psd->dirs[psd->n_dirs]) {
						SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
							"out of memory in "
							"populate_file_single_lists()");
						sdlpui_force_quit();
					}
					++psd->n_dirs;
				}
			}
		} else if (!psd->filter_callback
				|| (*psd->filter_callback)(full_path,
				psd->filter_closure)) {
			/* Put it in the file list. */
			if (psd->n_names == psd->max_names) {
				if (psd->max_names > INT_MAX / 2
						|| (size_t)psd->max_names
						> SIZE_MAX
						/ (2 * sizeof(char*))) {
					/*
					 * There are to many entries to
					 * represent in memory.
					 */
					continue;
				}
				psd->max_names = (psd->max_names) ?
					2 * psd->max_names : 16;
				psd->names = SDL_realloc(psd->names,
					psd->max_names * sizeof(char*));
				if (!psd->names) {
					SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
						"out of memory in "
						"populate_file_single_lists()");
					sdlpui_force_quit();
				}
			}
			psd->names[psd->n_names] = SDL_strdup(file_part);
			if (!psd->names[psd->n_names]) {
				SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
					"out of memory in "
					"populate_file_single_lists()");
				sdlpui_force_quit();
			}
			++psd->n_names;
		}
	}
	my_dclose(dir);

	/*
	 * Sort the entries.  Use alphabetical sort for both (for the files,
	 * might want to change that and sort like sort_cb_font_info() does).
	 */
	if (psd->n_dirs > 0) {
		sort(psd->dirs, (size_t)psd->n_dirs, sizeof(psd->dirs[0]),
			cmp_name);
	}
	if (psd->n_names > 0) {
		sort(psd->names, (size_t)psd->n_names, sizeof(psd->names[0]),
			cmp_name);
	}

}

static void refresh_helper_file_single(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int directory_changed)
{
	struct my_file_single_dialog *psd;
	char *oldcur = NULL;
	int isel, iview, nvis_file, nvis_dir;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;

	/*
	 * Remember the currently selected file so, if it is still present,
	 * it can be used as the current selection.  Also get the number of
	 * possible visible elements for both the file and directory lists.
	 */
	if (sdlpui_get_values(&psd->names_list, d, w,
			SDLPUI_VC_SELECTION, &isel,
			SDLPUI_VC_VIEW_COUNT, &nvis_file,
			SDLPUI_VC_NULL) != 2) {
		SDL_assert(0);
	}
	if (sdlpui_get_values(&psd->dirs_list, d, w,
			SDLPUI_VC_VIEW_COUNT, &nvis_dir,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	}
	if (isel != -1 && !directory_changed) {
		SDL_assert(psd->names && isel >= 0 && isel < psd->n_names);
		oldcur = psd->names[isel];
		psd->names[isel] = NULL;
	}

	populate_file_single_lists(psd);

	/* Update what's shown. */
	(void)sdlpui_set_disabled(&psd->dirs_scroll, d, w, !psd->n_dirs);
	if (sdlpui_set_values(&psd->dirs_scroll, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_MAXIMUM, (psd->n_dirs) ? psd->n_dirs - 1 : 0,
			SDLPUI_VC_SLIDER_SIZE, (nvis_dir <= psd->n_dirs)
				? ((nvis_dir > 0) ? nvis_dir - 1 : 0)
				: ((psd->n_dirs > 0) ? psd->n_dirs - 1 : 0),
			SDLPUI_VC_VALUE, 0,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
	(void)sdlpui_set_disabled(&psd->dirs_list, d, w, !psd->n_dirs);
	if (sdlpui_set_values(&psd->dirs_list, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_COUNT, psd->n_dirs,
			SDLPUI_VC_VIEW_START, 0,
			SDLPUI_VC_SELECTION, -1,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
	(void)sdlpui_set_disabled(&psd->up_button, d, w,
		psd->l_curr <= psd->l_root);
	isel = -1;
	iview = 0;
	if (oldcur) {
		int i = 0;

		while (1) {
			if (i == psd->n_names) {
				/* Did not find the old selection. */
				break;
			}
			if (streq(psd->names[i], oldcur)) {
				/*
				 * Found the old selection.  Remember it and
				 * make sure it is in the current viewport.
				 */
				isel = i;
				if (i > psd->n_names - nvis_file) {
					iview = (psd->n_names > nvis_file) ?
						psd->n_names - nvis_file : 0;
				} else {
					iview = (nvis_file > 0) ?
						(i / nvis_file) * nvis_file : i;
				}
				break;
			}
			++i;
		}
		SDL_free(oldcur);
	}
	(void)sdlpui_set_disabled(&psd->names_scroll, d, w, !psd->n_names);
	if (sdlpui_set_values(&psd->names_scroll, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_MAXIMUM, (psd->n_names) ? psd->n_names - 1: 0,
			SDLPUI_VC_SLIDER_SIZE, (nvis_file <= psd->n_names)
				? ((nvis_file > 0) ? nvis_file - 1 : 0)
				: ((psd->n_names > 0) ? psd->n_names - 1 : 0),
			SDLPUI_VC_VALUE, iview,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
	(void)sdlpui_set_disabled(&psd->names_list, d, w, !psd->n_names);
	if (sdlpui_set_values(&psd->names_list, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_COUNT, psd->n_names,
			SDLPUI_VC_SELECTION, isel,
			SDLPUI_VC_VIEW_START, iview,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
	sdlpui_dialog_mark_for_redraw(d, w);
}

static void select_file_single_dir(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind, void *closure)
{
	struct my_file_single_dialog *psd = closure;

	(void)hint;
	SDL_assert(ind == -1 || (ind >= 0 && ind < psd->n_dirs));
	if (ind != -1) {
		size_t sz = psd->l_curr + strlen(psd->dirs[ind]) + 1;
		char *new_cur = SDL_malloc(sz + 1);

		if (!new_cur) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in select_file_single_dir()");
			sdlpui_force_quit();
		}
		strnfmt(new_cur, sz + 1, "%s%s%c", psd->cur, psd->dirs[ind],
			PATH_SEPC);
		SDL_free(psd->cur);
		psd->cur = new_cur;
		psd->l_curr = sz;
		refresh_helper_file_single(d, w, 1);
	}
}

static void change_view_file_single_dir(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind, void *closure)
{
	struct my_file_single_dialog *psd = closure;

	(void)hint;
	if (sdlpui_set_values(&psd->dirs_scroll, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_VALUE, ind, SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
}


static void scroll_file_single_dirs(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint, int ind)
{
	struct my_file_single_dialog *psd;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	if (sdlpui_set_values(&psd->dirs_list, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_VIEW_START, ind,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
}

static void up_file_single(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint hint)
{
	struct my_file_single_dialog *psd;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->l_curr >= 1 && psd->cur[psd->l_curr - 1] == PATH_SEPC);
	if (psd->l_curr <= psd->l_root) {
		/* Cannot go up any further. */
		return;
	}

	/* Forget the current selection. */
	if (sdlpui_set_values(&psd->names_list, d, w, SDL_FALSE,
			SDLPUI_ACTION_HINT_NONE,
			SDLPUI_VC_SELECTION, -1,
			SDLPUI_VC_NULL)) {
		SDL_assert(0);
	}
	if (psd->select_callback) {
		(*psd->select_callback)(d, w, -1, psd->select_closure);
	}

	/*
	 * Set up the path to the new directory.  First strip off the trailing
	 * path separator.
	 */
	psd->cur[psd->l_curr - 1] = '\0';
	/*
	 * Then drop the last path component, leaving a trailing path separator.
	 */
	psd->l_curr = path_filename_index(psd->cur);
	assert(psd->l_curr >= psd->l_root);
	psd->cur[psd->l_curr] = '\0';

	/* Refresh the lists of files and directories. */
	refresh_helper_file_single(d, w, 1);
}

static void ok_file_single(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint hint)
{
	struct my_file_single_dialog *psd;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	if (psd->dismiss_callback) {
		int isel;

		if (sdlpui_get_values(&psd->names_list, d, w,
				SDLPUI_VC_SELECTION, &isel,
				SDLPUI_VC_NULL) != 1) {
			SDL_assert(0);
		}
		(*psd->dismiss_callback)(d, w, isel, psd->dismiss_closure);
	}
	sdlpui_popdown_dialog(d, w, SDL_TRUE, SDL_FALSE, SDL_FALSE);
}

static void cancel_file_single(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct my_file_single_dialog *psd;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	if (psd->dismiss_callback) {
		(*psd->dismiss_callback)(d, w, -1, psd->dismiss_closure);
	}
	sdlpui_popdown_dialog(d, w, SDL_TRUE, SDL_FALSE, SDL_FALSE);
}

static void refresh_file_single(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)

{
	(void)c;
	(void)hint;
	refresh_helper_file_single(d, w, 0);
}

static struct sdlpui_dialog *my_create_file_single_dialog(
		struct sdlpui_window *w,
		const char *starting_directory,
		const char *fallback_directory,
		const char *names_label,
		const char *dirs_label,
		struct sdlpui_panel* panel,
		int list_height,
		void (*pop_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, SDL_bool up),
		SDL_bool (*filter_callback)(const char*, void*),
		void *filter_closure,
		void (*select_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, int, void*),
		void *select_closure,
		void (*dismiss_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, int, void*),
		void *dismiss_closure,
		int tag)
{
	static const struct sdlpui_dialog_funcs file_single_funcs = {
		sdlpui_dialog_handle_key,
		sdlpui_dialog_handle_textin,
		sdlpui_dialog_handle_textedit,
		sdlpui_dialog_handle_mouseclick,
		sdlpui_dialog_handle_mousemove,
		sdlpui_dialog_handle_mousewheel,
		sdlpui_dialog_handle_loses_mouse,
		sdlpui_dialog_handle_loses_key,
		sdlpui_dialog_handle_window_loses_mouse,
		sdlpui_dialog_handle_window_loses_key,
		render_file_single,
		NULL,
		goto_file_single_first_control,
		step_file_single_control,
		find_file_single_control_containing,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		resize_file_single,
		query_file_single_natural_size,
		NULL,
		reassign_ids_file_single,
		cleanup_file_single
	};
	struct sdlpui_dialog *result;
	struct my_file_single_dialog *psd;
	TTF_Font *font = sdlpui_get_ttf(w);
	char *dummy;
	size_t sz1 = 1024;
	Uint32 id = sdlpui_reserve_id();
	int nres, swd, swn, sh;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire dialog ID in "
			"my_create_file_single_dialog()");
		sdlpui_force_quit();
	}
	result = SDL_malloc(sizeof(*result));
	psd = SDL_malloc(sizeof(*psd));
	if (!result || !psd) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in my_create_file_single_dialog()");
		sdlpui_force_quit();
	}
	psd->cur = SDL_malloc(sz1);
	if (!psd->cur) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in my_create_file_single_dialog()");
		sdlpui_force_quit();
	}
	nres = path_normalize(psd->cur, sz1, starting_directory, true,
		&psd->l_curr, &psd->l_root);
	if (nres == 1) {
		/* Try again with a buffer that should hold it. */
		SDL_assert(psd->l_curr > sz1);
		psd->cur = SDL_realloc(psd->cur, psd->l_curr);
		if (!psd->cur) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in "
				"my_create_file_single_dialog()");
			sdlpui_force_quit();
		}
		nres = path_normalize(psd->cur, psd->l_curr, starting_directory,
			true, NULL, &psd->l_root);
	}
	if (nres != 0) {
		/* Could not normalize it. */
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not normalize %s", starting_directory);
		sdlpui_force_quit();
	}
	/* Do not count trailing null. */
	--psd->l_curr;
	if (fallback_directory) {
		psd->fallback = SDL_strdup(fallback_directory);
		if (!psd->fallback) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in "
				"my_create_file_single_dialog()");
			sdlpui_force_quit();
		}
	} else {
		psd->fallback = NULL;
	}
	psd->max_names = 0;
	psd->n_names = 0;
	psd->names = NULL;
	psd->max_dirs = 0;
	psd->n_dirs = 0;
	psd->dirs = NULL;
	psd->filter_callback = filter_callback;
	psd->filter_closure = filter_closure;
	psd->select_callback = select_callback;
	psd->select_closure = select_closure;
	psd->dismiss_callback = dismiss_callback;
	psd->dismiss_closure = dismiss_closure;
	psd->panel = panel;
	populate_file_single_lists(psd);
	dummy = SDL_malloc(MAX(FILE_SINGLE_DIR_LENGTH,
		FILE_SINGLE_FILE_LENGTH) + 1);
	if (!dummy) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in my_create_file_single_dialog()");
		sdlpui_force_quit();
	}
	dummy[0] = 'y';
	(void)memset(dummy + 1, GLYPH_FOR_ADVANCE, MAX(FILE_SINGLE_DIR_LENGTH,
		FILE_SINGLE_FILE_LENGTH) - 1);
	dummy[FILE_SINGLE_DIR_LENGTH] = '\0';
	sdlpui_get_utf8_metrics(font, dummy, &swd, &sh);
	dummy[FILE_SINGLE_DIR_LENGTH] = GLYPH_FOR_ADVANCE;
	dummy[FILE_SINGLE_FILE_LENGTH] = '\0';
	sdlpui_get_utf8_metrics(font, dummy, &swn, &sh);
	SDL_free(dummy);
	sdlpui_create_scrolled_list(&psd->names_list, render_file_single_name,
		select_file_single_name, change_view_file_single_name, psd, 0,
		!psd->n_names, SDL_FALSE, psd->n_names, list_height,
		sh, swn, -1);
	sdlpui_create_scroll_bar(&psd->names_scroll, scroll_file_single_files,
		0, SDL_FALSE, SDL_FALSE, SDL_FALSE, 0, 0,
		(psd->n_names) ? psd->n_names - 1 : 0, 0);
	sdlpui_create_label(&psd->names_label, names_label, SDLPUI_HOR_LEFT);
	sdlpui_create_scrolled_list(&psd->dirs_list, render_file_single_dir,
		select_file_single_dir, change_view_file_single_dir, psd, 0,
		!psd->n_dirs, SDL_FALSE, psd->n_dirs, list_height, sh, swd, -1);
	sdlpui_create_scroll_bar(&psd->dirs_scroll, scroll_file_single_dirs,
		0, SDL_FALSE, SDL_FALSE, SDL_FALSE, 0, 0,
		(psd->n_dirs) ? psd->n_dirs - 1 : 0, 0);
	sdlpui_create_label(&psd->dirs_label, dirs_label, SDLPUI_HOR_LEFT);
	sdlpui_create_push_button(&psd->up_button, "Up",
		SDLPUI_HOR_CENTER, up_file_single, 0,
		psd->l_curr <= psd->l_root);
	sdlpui_create_push_button(&psd->ok_button, "  Ok  ",
		SDLPUI_HOR_CENTER, ok_file_single, 0, SDL_FALSE);
	sdlpui_create_push_button(&psd->cancel_button, "Cancel",
		SDLPUI_HOR_CENTER, cancel_file_single, 0, SDL_FALSE);
	sdlpui_create_push_button(&psd->refresh_button, "Refresh",
		SDLPUI_HOR_CENTER, refresh_file_single, 0, SDL_FALSE);

	result->ftb = &file_single_funcs;
	result->pop_callback = pop_callback;
	result->recreate_textures_callback = NULL;
	result->next = NULL;
	result->prev = NULL;
	result->texture = NULL;
	result->priv = psd;
	result->id = id;
	result->type_code = MY_DIALOG_FILE_SINGLE;
	result->tag = tag;
	result->pinned = SDL_FALSE;
	result->dirty.value = SDL_TRUE;

	return result;
}

/*
 * Provide the hooks needed by primitive UI toolkit for SDL2.
 */
SDL_Renderer *sdlpui_get_renderer(struct sdlpui_window *w)
{
	return w->renderer;
}

TTF_Font *sdlpui_get_ttf(struct sdlpui_window *w)
{
	assert(w->dialog_font && w->dialog_font->ttf.handle);
	return w->dialog_font->ttf.handle;
}

struct sdlpui_stipple *sdlpui_get_stipple(struct sdlpui_window *w)
{
	return &w->stipple;
}

const SDL_Color *sdlpui_get_color(struct sdlpui_window *w, int role)
{
	int idx;

	switch (role) {
	case SDLPUI_COLOR_MENU_BG:
	case SDLPUI_COLOR_COUNTERSINK:
		idx = COLOUR_DARK;
		break;

	case SDLPUI_COLOR_MENU_FG:
	case SDLPUI_COLOR_DIALOG_FG:
	case SDLPUI_COLOR_DIALOG_BORDER:
		idx = COLOUR_WHITE;
		break;

	case SDLPUI_COLOR_MENU_BORDER:
	case SDLPUI_COLOR_DIALOG_BG:
		idx = COLOUR_SHADE;
		break;

	case SDLPUI_COLOR_MENU_ACTION_FEEDBACK:
	case SDLPUI_COLOR_ACTION_FEEDBACK:
		idx = COLOUR_BLUE;
		break;

	case SDLPUI_COLOR_MENU_ACTION_UNAVAIL:
	case SDLPUI_COLOR_ACTION_UNAVAIL:
		idx = COLOUR_RED;
		break;

	case SDLPUI_COLOR_MENU_ACTION_DRAG:
	case SDLPUI_COLOR_ACTION_DRAG:
		idx = COLOUR_YELLOW;
		break;

	default:
		/*
		 * Should not happen; assign a safe index in case assertions
		 * are optimized away.
		 */
		SDL_assert(0);
		idx = 0;
		break;
	}

	SDL_assert(idx >= 0 && idx < MAX_COLORS);
	return &w->app->colors[idx];
}

void sdlpui_signal_redraw(struct sdlpui_window *w)
{
	(void)SDL_AtomicSet(&w->dirty, SDL_TRUE);
}

void sdlpui_dialog_push_to_top(struct sdlpui_window *w, struct sdlpui_dialog *d)
{
	bool redraw = true;

	/* Unlink. */
	if (d->next) {
		d->next->prev = d->prev;
	} else if (w->d_tail && w->d_tail->id == d->id) {
		w->d_tail = d->prev;
	}
	if (d->prev) {
		d->prev->next = d->next;
	} else if (w->d_head && w->d_head->id == d->id) {
		redraw = false;
		w->d_head = d->next;
	}

	/* Put at the top. */
	d->prev = NULL;
	d->next = w->d_head;
	if (d->next) {
		d->next->prev = d;
	} else {
		SDL_assert(!w->d_tail);
		w->d_tail = d;
	}
	w->d_head = d;

	if (redraw) {
		sdlpui_signal_redraw(w);
	}
}

void sdlpui_dialog_pop(struct sdlpui_window *w, struct sdlpui_dialog *d)
{
	if (d->next) {
		d->next->prev = d->prev;
	} else {
		SDL_assert(w->d_tail && w->d_tail->id == d->id);
		w->d_tail = d->prev;
	}
	if (d->prev) {
		d->prev->next = d->next;
	} else {
		SDL_assert(w->d_head && w->d_head->id == d->id);
		w->d_head = d->next;
	}
	sdlpui_signal_redraw(w);
}

void sdlpui_force_quit(void)
{
	quit("sdlpui failure");
}

/* Functions */

/**
 * Guess whether a file represents a bitmapped font based on the file name's
 * extension.
 *
 * Only include formats that are handled by FreeType (and therefore SDL_TTF).
 */
static bool is_bitmapped_font(const char *file_name)
{
	/*
	 * Microsoft executable only containing font resources; those can
	 * be stroked fonts, but here assume they are bitmapped as that is
	 * most common; ignore case in the file extension as both .fon and
	 * .FON are found
	 */
	if (suffix_i(file_name, ".fon")) {
		return true;
	}
	/*
	 * Portable Compiled Format (PCF) used by X11; accept either
	 * uncompressed or gzipped compressed versions
	 */
	if (suffix(file_name, ".pcf.gz") || suffix(file_name, ".pcf")) {
		return true;
	}
	/* Glyph Bitmap Distribution Format */
	if (suffix(file_name, ".bdf")) {
		return true;
	}
	return false;
}

static void log_window_details(int my_index, SDL_Window *w, SDL_Renderer *r)
{
	Uint32 flags = SDL_GetWindowFlags(w);
	int wid, hgt, x, y, bt, bl, bb, br;
	SDL_RendererInfo r_info;

	SDL_Log("Window %d:", my_index);
	SDL_Log("    Display index and ID: %d %lu",
		SDL_GetWindowDisplayIndex(w),
		(unsigned long)SDL_GetWindowID(w));
	SDL_GetWindowPosition(w, &x, &y);
	SDL_GetWindowSize(w, &wid, &hgt);
	SDL_Log("    Geometry: (%d, %d) %d x %d", x, y, wid, hgt);
	SDL_GetWindowBordersSize(w, &bt, &bl, &bb, &br);
	SDL_Log("    Border sizes: %d %d %d %d", bt, bl, bb, br);
	/* Skipping the more transient flags about focus and grabs. */
	SDL_Log("    Flags:%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s",
		((flags & SDL_WINDOW_FULLSCREEN)
		&& (flags & SDL_WINDOW_FULLSCREEN_DESKTOP)
		!= SDL_WINDOW_FULLSCREEN_DESKTOP) ? " FULLSCREEN" : "",
		(flags & SDL_WINDOW_OPENGL) ? " OPENGL" : "",
		(flags & SDL_WINDOW_SHOWN) ? " SHOWN" : "",
		(flags & SDL_WINDOW_HIDDEN) ? " HIDDEN" : "",
		(flags & SDL_WINDOW_BORDERLESS) ? " BORDERLESS" : "",
		(flags & SDL_WINDOW_RESIZABLE) ? " RESIZABLE" : "",
		(flags & SDL_WINDOW_MINIMIZED) ? " MINIMIZED" : "",
		(flags & SDL_WINDOW_MAXIMIZED) ? " MAXIMIZED" : "",
		((flags & SDL_WINDOW_FULLSCREEN_DESKTOP)
		== SDL_WINDOW_FULLSCREEN_DESKTOP) ? " FULLSCREEN_DESKTOP" : "",
		(flags & SDL_WINDOW_FOREIGN) ? " FOREIGN" : "",
		(flags & SDL_WINDOW_ALLOW_HIGHDPI) ? " ALLOW_HIGHDPI" : "",
		(flags & SDL_WINDOW_ALWAYS_ON_TOP) ? " ALWAYS_ON_TOP" : "",
		(flags & SDL_WINDOW_SKIP_TASKBAR) ? " SKIP_TASKBAR" : "",
		(flags & SDL_WINDOW_UTILITY) ? " UTILITY" : "",
		(flags & SDL_WINDOW_POPUP_MENU) ? " POPUP_MENU" : "",
		(flags & SDL_WINDOW_VULKAN) ? " VULKAN" : "",
		(flags & SDL_WINDOW_METAL) ? " METAL" : "");

	if (!r) return;
	if (SDL_GetRendererInfo(r, &r_info)) {
		SDL_Log("    Renderer: No details available: %s",
			SDL_GetError());
	} else {
		SDL_Log("    Renderer: %s", r_info.name);
		if (SDL_GetRendererOutputSize(r, &wid, &hgt)) {
			SDL_Log("        Output size: %s", SDL_GetError());
		} else {
			SDL_Log("        Output size: %d x %d", wid, hgt);
		}
		SDL_Log("        Maximum texture size: %d x %d",
			r_info.max_texture_width, r_info.max_texture_height);
		SDL_Log("        Flags:%s%s%s%s",
			(r_info.flags & SDL_RENDERER_SOFTWARE)
			? " SOFTWARE" : "",
			(r_info.flags & SDL_RENDERER_ACCELERATED)
			? " ACCELERATED" : "",
			(r_info.flags & SDL_RENDERER_PRESENTVSYNC)
			? " PRESENTVSYNC" : "",
			(r_info.flags & SDL_RENDERER_TARGETTEXTURE)
			? " TARGETTEXTURE" : "");
	}
}

static void render_clear(const struct sdlpui_window *window,
		SDL_Texture *texture, const SDL_Color *color)
{
	SDL_SetRenderTarget(window->renderer, texture);
	SDL_SetRenderDrawColor(window->renderer,
			color->r, color->g, color->b, color->a);
	SDL_RenderClear(window->renderer);
}

static void render_wallpaper_tiled(const struct sdlpui_window *window)
{
	SDL_SetRenderTarget(window->renderer, NULL);

	SDL_Rect rect = {0, 0, window->wallpaper.w, window->wallpaper.h};
	for (rect.y = window->inner_rect.y;
			rect.y < window->inner_rect.h;
			rect.y += rect.h)
	{
		for (rect.x = window->inner_rect.x;
				rect.x < window->inner_rect.w;
				rect.x += rect.w)
		{
			SDL_RenderCopy(window->renderer, window->wallpaper.texture, NULL, &rect);
		}
	}
}

static void render_wallpaper_scaled(const struct sdlpui_window *window)
{
	SDL_SetRenderTarget(window->renderer, NULL);
	SDL_RenderCopy(window->renderer, window->wallpaper.texture, NULL, NULL);
}

static void render_wallpaper_centered(const struct sdlpui_window *window)
{
	SDL_Rect rect;

	rect.w = window->wallpaper.w;
	rect.h = window->wallpaper.h;
	rect.x = window->inner_rect.x + (window->inner_rect.w - rect.w) / 2;
	rect.y = window->inner_rect.y + (window->inner_rect.h - rect.h) / 2;

	SDL_SetRenderTarget(window->renderer, NULL);
	SDL_RenderCopy(window->renderer, window->wallpaper.texture, NULL, &rect);
}

static void render_background(const struct sdlpui_window *window)
{
	render_clear(window, NULL, &window->color);

	switch (window->wallpaper.mode) {
		case WALLPAPER_DONT_SHOW:
			return;
		case WALLPAPER_TILED:
			render_wallpaper_tiled(window);
			return;
		case WALLPAPER_CENTERED:
			render_wallpaper_centered(window);
			return;
		case WALLPAPER_SCALED:
			render_wallpaper_scaled(window);
			return;
		default:
			quit_fmt("bad wallpaper mode %d in window %u",
					window->wallpaper.mode, window->index);
			break;
	}
}

static void render_outline_rect(const struct sdlpui_window *window,
		SDL_Texture *texture, const SDL_Rect *rect, const SDL_Color *color)
{
	SDL_SetRenderTarget(window->renderer, texture);
	SDL_SetRenderDrawColor(window->renderer,
			color->r, color->g, color->b, color->a);
	SDL_RenderDrawRect(window->renderer, rect);
}

static void render_outline_rect_width(const struct sdlpui_window *window,
		SDL_Texture *texture, const SDL_Rect *rect, const SDL_Color *color, int width)
{
	SDL_Rect dst = *rect;

	for (int i = 0; i < width; i++) {
		render_outline_rect(window, texture, &dst, color);
		resize_rect(&dst, 1, 1, -1, -1);
	}
}

static void render_fill_rect(const struct sdlpui_window *window,
		SDL_Texture *texture, const SDL_Rect *rect, const SDL_Color *color)
{
	SDL_SetRenderTarget(window->renderer, texture);
	SDL_SetRenderDrawColor(window->renderer,
			color->r, color->g, color->b, color->a);
	SDL_RenderFillRect(window->renderer, rect);
}

static void render_all(struct sdlpui_window *window)
{
	size_t i;
	struct sdlpui_dialog *d;

	render_background(window);

	for (d = window->d_tail; d; d = d->prev) {
		if (d->texture) {
			SDL_RenderCopy(window->renderer, d->texture, NULL,
				&d->rect);
		} else if (d->ftb->render) {
			/* Turn off the redraw flag in case it was set. */
			(void)sdlpui_dialog_should_redraw(d);
			(*d->ftb->render)(d, window);
		}
	}

	for (i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];

		if (subwindow != NULL && subwindow->visible) {
			SDL_RenderCopy(window->renderer,
					subwindow->texture,
					NULL, &subwindow->full_rect);
		}
	}
}

static void render_status_bar(struct sdlpui_window *window)
{
	struct sdlpui_dialog *d;

	for (d = window->d_tail; d; d = d->prev) {
		if (sdlpui_dialog_should_redraw(d)) {
			if (d->ftb->render) {
				(*d->ftb->render)(d, window);
			}
			if (d->texture) {
				SDL_RenderCopy(window->renderer, d->texture,
					NULL, &d->rect);
			}
		} else if (d->texture) {
			SDL_RenderCopy(window->renderer, d->texture, NULL,
				&d->rect);
		} else if (d->ftb->render) {
			(*d->ftb->render)(d, window);
		}
	}
}

static void render_window_while_menu_active(struct sdlpui_window *window)
{
	size_t i;
	struct sdlpui_dialog *d;

	render_background(window);

	SDL_SetRenderTarget(window->renderer, NULL);

	for (i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL && subwindow->visible) {
			if (subwindow->sizing_rect.w > 0 && subwindow->sizing_rect.h > 0) {
				SDL_SetRenderTarget(window->renderer, subwindow->aux_texture);
				/* in case subwindow's color changed */
				render_fill_rect(window,
						subwindow->aux_texture, NULL, &subwindow->color);

				SDL_SetRenderTarget(window->renderer, NULL);
				SDL_RenderCopy(window->renderer,
						subwindow->aux_texture, NULL, &subwindow->sizing_rect);
			}

			SDL_RenderCopy(window->renderer,
					subwindow->texture,
					NULL, &subwindow->full_rect);
			if (subwindow->index == window->outlined_subwindow) {
				int outline_width = (subwindow->full_rect.w
					- subwindow->inner_rect.w) / 2
					- subwindow->borders.width;
				SDL_Rect outline_rect = subwindow->full_rect;

				resize_rect(&outline_rect,
					subwindow->borders.width,
					subwindow->borders.width,
					-subwindow->borders.width,
					-subwindow->borders.width);
				render_outline_rect_width(window, NULL,
					&outline_rect,
					&subwindow->app->colors[DEFAULT_SUBWINDOW_BORDER_COLOR],
					outline_width);
			}
		}
	}

	/*
	 * Render any dialogs or menus last, back to front, so they can draw
	 * over subwindows.
	 */
	for (d = window->d_tail; d; d = d->prev) {
		if ((sdlpui_dialog_should_redraw(d) || !d->texture)
				&& d->ftb->render) {
			(*d->ftb->render)(d, window);
		}
		if (d->texture) {
			SDL_SetRenderTarget(window->renderer, NULL);
			SDL_RenderCopy(window->renderer, d->texture, NULL,
				&d->rect);
		}
	}
}

static void set_subwindow_alpha(struct subwindow *subwindow, int alpha)
{
	SDL_SetTextureAlphaMod(subwindow->texture, alpha);
	SDL_SetTextureAlphaMod(subwindow->aux_texture, alpha);
}

static void set_subwindows_alpha(const struct sdlpui_window *window, int alpha)
{
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL) {
			set_subwindow_alpha(subwindow, alpha);
		}
	}
}

/** this function allows to perform special things that are not
 * needed while playing the game, like moving terms */
static void redraw_window_while_menu_active(struct sdlpui_window *window)
{
	set_subwindows_alpha(window, window->alpha);
	render_window_while_menu_active(window);
	SDL_RenderPresent(window->renderer);
	window->next_redraw = SDL_GetTicks() + window->delay;
}

/** this function is mostly used while normally playing the game */
static void redraw_window(struct sdlpui_window *window)
{
	if (window->move_state.moving || window->size_state.sizing) {
		redraw_window_while_menu_active(window);
		return;
	}

	sdlpui_begin_focus_transaction();
	if (sdlpui_any_dialog_with_focus()) {
		sdlpui_end_focus_transaction();
		redraw_window_while_menu_active(window);
		return;
	}
	sdlpui_end_focus_transaction();

	render_all(window);
	SDL_RenderPresent(window->renderer);
	window->next_redraw = SDL_GetTicks() + window->delay;
}

static void try_redraw_window(struct sdlpui_window *window)
{
	if (window->next_redraw < SDL_GetTicks()) {
		redraw_window(window);
	}
}

static void redraw_all_windows(struct my_app *a, bool dirty)
{
	for (unsigned i = 0; i < MAX_WINDOWS; i++) {
		struct sdlpui_window *window = get_window_direct(a, i);
		if (window != NULL && (SDL_AtomicCAS(&window->dirty,
				SDL_TRUE, SDL_FALSE) || !dirty)) {
			render_status_bar(window);
			redraw_window(window);
		}
	}
}

/** this function is typically called in a loop, so for efficiency it doesn't
 * SetRenderTarget; caller must do it (but it does SetTextureColorMod) */
static void render_glyph_mono(const struct sdlpui_window *window,
		const struct font *font, SDL_Texture *dst_texture,
		int x, int y, const SDL_Color *fg, uint32_t codepoint)
{
	if (codepoint == ' ') {
		return;
	}

	SDL_Rect dst = {x, y, font->ttf.glyph.w, font->ttf.glyph.h};

	if (IS_CACHED_ASCII_CODEPOINT(codepoint)) {
		SDL_Rect src = font->cache.rects[codepoint];

		crop_rects(&src, &dst);

		SDL_SetTextureColorMod(font->cache.texture, fg->r, fg->g, fg->b);

		SDL_RenderCopy(window->renderer,
				font->cache.texture, &font->cache.rects[codepoint], &dst);
	} else {
		SDL_Surface *surface = TTF_RenderGlyph_Blended(font->ttf.handle,
				(Uint16) codepoint, *fg);
		if (surface == NULL) {
			return;
		}

		SDL_Texture *texture = SDL_CreateTextureFromSurface(window->renderer, surface);
		assert(texture != NULL);

		SDL_Rect src = {0, 0, surface->w, surface->h};

		crop_rects(&src, &dst);

		SDL_RenderCopy(window->renderer, texture, &src, &dst);

		SDL_FreeSurface(surface);
		SDL_DestroyTexture(texture);
	}
}

static void render_cursor(struct subwindow *subwindow,
		int col, int row, bool big)
{
	SDL_Color color = subwindow->app->colors[DEFAULT_SUBWINDOW_CURSOR_COLOR];
	SDL_Rect rect = {
		subwindow->inner_rect.x + subwindow->font_width * col,
		subwindow->inner_rect.y + subwindow->font_height * row,
		subwindow->font_width * (big ? tile_width : 1),
		subwindow->font_height * (big ? tile_height : 1)
	};

	render_outline_rect(subwindow->window, subwindow->texture,
			&rect, &color);
}

static void render_grid_cell_text(const struct subwindow *subwindow,
		SDL_Texture *texture, int x, int y)
{
	struct grid_data grid_data;
	int a;
	int ta;
	wchar_t c;
	wchar_t tc;

	map_info(loc(x, y), &grid_data);
	grid_data_as_text(&grid_data, &a, &c, &ta, &tc);
	/* apparently either the same as a or obscured by a */
	(void) tc;

	SDL_Color fg = subwindow->app->colors[a % MAX_COLORS];
	SDL_Color bg;

	switch (ta / MULT_BG) {
		case BG_BLACK:
			bg = subwindow->color;
			break;
		case BG_SAME:
			bg = fg;
			break;
		case BG_DARK:
			bg = subwindow->app->colors[DEFAULT_SHADE_COLOR];
			break;
		default:
			/* debugging */
			bg = subwindow->app->colors[DEFAULT_ERROR_COLOR];
	}

	SDL_Rect rect = {
		x * subwindow->font_width,
		y * subwindow->font_height,
		subwindow->font_width,
		subwindow->font_height
	};

	render_fill_rect(subwindow->window, texture, &rect, &bg);
	render_glyph_mono(subwindow->window,
			subwindow->font, texture, rect.x, rect.y, &fg, (uint32_t) c);
}

/** does not SetRenderTarget */
static void render_tile_rect_scaled(const struct subwindow *subwindow,
		int col, int row, SDL_Rect dst, int a, int c)
{
	struct graphics *graphics = &subwindow->window->graphics;

	SDL_Rect src = {0, 0, graphics->tile_pixel_w, graphics->tile_pixel_h};

	int src_row = a & 0x7f;
	int src_col = c & 0x7f;

	src.x = src_col * src.w;
	src.y = src_row * src.h;

	if (graphics->overdraw_row != 0
			&& src_row >= graphics->overdraw_row
			&& src_row <= graphics->overdraw_max)
	{
		src.y -= src.h;
		dst.y -= dst.h;
		dst.h *= 2;
		src.h *= 2;
	}

	SDL_RenderCopy(subwindow->window->renderer,
			graphics->texture, &src, &dst);
}

static void render_tile_font_scaled(const struct subwindow *subwindow,
		int col, int row, int a, int c, bool fill, int dhrclip)
{
	struct graphics *graphics = &subwindow->window->graphics;

	SDL_Rect dst = {
		subwindow->inner_rect.x + col * subwindow->font_width,
		subwindow->inner_rect.y + row * subwindow->font_height,
		subwindow->font_width * tile_width,
		subwindow->font_height * tile_height
	};

	if (fill) {
		render_fill_rect(subwindow->window, subwindow->texture, &dst, &subwindow->color);
	}

	SDL_Rect src = {0, 0, graphics->tile_pixel_w, graphics->tile_pixel_h};

	SDL_SetRenderTarget(subwindow->window->renderer, subwindow->texture);

	int src_row = a & 0x7f;
	int src_col = c & 0x7f;

	src.x = src_col * src.w;
	src.y = src_row * src.h;

	if (graphics->overdraw_row != 0
			&& row > dhrclip
			&& src_row >= graphics->overdraw_row
			&& src_row <= graphics->overdraw_max)
	{
		src.y -= src.h;
		dst.y -= dst.h;
		dst.h *= 2;
		src.h *= 2;

		SDL_RenderCopy(subwindow->window->renderer,
				graphics->texture, &src, &dst);
	} else {
		SDL_RenderCopy(subwindow->window->renderer,
				graphics->texture, &src, &dst);
	}
}

static void render_grid_cell_tile(const struct subwindow *subwindow,
		SDL_Texture *texture, SDL_Rect tile, int x, int y)
{
	struct grid_data grid_data;
	int a;
	int ta;
	wchar_t c;
	wchar_t tc;

	map_info(loc(x, y), &grid_data);
	grid_data_as_text(&grid_data, &a, &c, &ta, &tc);

	SDL_SetRenderTarget(subwindow->window->renderer, texture);

	render_tile_rect_scaled(subwindow, x, y, tile, ta, tc);

	if (a == ta && c == tc) {
		return;
	}

	render_tile_rect_scaled(subwindow, x, y, tile, a, c);
}

static void clear_all_borders(struct sdlpui_window *window)
{
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL) {
			subwindow->borders.error = false;
			render_borders(subwindow);
		}
	}
}

static void render_borders(struct subwindow *subwindow)
{
	SDL_Rect rect = {0};
	SDL_QueryTexture(subwindow->texture, NULL, NULL, &rect.w, &rect.h);

	SDL_Color *color;
	if (!subwindow->borders.error) {
		if (subwindow->borders.visible) {
			color = &subwindow->borders.color;
		} else {
			color = &subwindow->color;
		}
	} else {
		color = &subwindow->app->colors[DEFAULT_ERROR_COLOR];
	}

	render_outline_rect_width(subwindow->window,
			subwindow->texture, &rect, color,
			subwindow->borders.width);
}

static SDL_Texture *make_subwindow_texture(const struct sdlpui_window *window,
		int w, int h)
{
	SDL_Texture *texture = SDL_CreateTexture(window->renderer,
			window->pixelformat, SDL_TEXTUREACCESS_TARGET, w, h);
	if (texture == NULL) {
		quit_fmt("cannot create texture for subwindow in window %u: %s",
				window->index, SDL_GetError());
	}

	if (SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND) != 0) {
		SDL_DestroyTexture(texture);
		quit_fmt("cannot set blend mode for texture in window %u: %s",
				window->index, SDL_GetError());
	}

	return texture;
}

static void get_minimum_subwindow_size(bool is_main, int cell_w, int cell_h,
		int *minw, int *minh)
{
	int min_cols, min_rows;

	if (is_main) {
		min_cols = MIN_COLS_MAIN;
		min_rows = MIN_ROWS_MAIN;
	} else {
		min_cols = MIN_COLS_OTHER;
		min_rows = MIN_ROWS_OTHER;
	}
	*minw = min_cols * cell_w + 2 * DEFAULT_BORDER;
	*minh = min_rows * cell_h + 2 * DEFAULT_BORDER;
}

static void get_minimum_window_size(struct sdlpui_window *window,
		int *minw, int *minh)
{
	int max_sub_w = 0, max_sub_h = 0;
	bool have_sub = false;
	int i;

	if (window->status_bar->ftb->query_minimum_size) {
		(*window->status_bar->ftb->query_minimum_size)(
			window->status_bar, window, minw, minh);
	} else {
		(*window->status_bar->ftb->query_natural_size)(
			window->status_bar, window, minw, minh);
	}

	for (i = 0; i < MAX_SUBWINDOWS; ++i) {
		if (window->subwindows[i]) {
			int this_min_w, this_min_h;

			get_minimum_subwindow_size(
				window->subwindows[i]->index == MAIN_SUBWINDOW,
				window->subwindows[i]->font->ttf.glyph.w,
				window->subwindows[i]->font->ttf.glyph.h,
				&this_min_w, &this_min_h);
			max_sub_w = MAX(max_sub_w, this_min_w);
			max_sub_h = MAX(max_sub_h, this_min_h);
			have_sub = true;
		}
	}

	if (!have_sub) {
		/*
		 * There's no currently configured subwindows; leave room
		 * for one.
		 */
		get_minimum_subwindow_size(false, window->app->def_font_w,
			window->app->def_font_h, &max_sub_w, &max_sub_h);
	}

	*minw = MAX(*minw, max_sub_w);
	*minh += max_sub_h;
}

/**
 * Return true if the given font (face and size) can be used for a subwindow.
 *
 * \param font is the font of interest.
 * \param subwindow is the subwindow of the interest.
 * \param sizing_rect will, if not NULL and the return value is true, be
 * dereferenced and the sizes set to the dimensions of the bounding rectangle
 * for the subwindow when using the given font.
 */
static bool is_usable_font_for_subwindow(const struct font *font,
		const struct subwindow *subwindow, SDL_Rect *sizing_rect)
{
	SDL_Rect bounds = subwindow->full_rect;

	if (!is_ok_col_row(subwindow, &bounds, font->ttf.glyph.w,
			font->ttf.glyph.h)) {
		get_minimum_subwindow_size(subwindow->index == MAIN_SUBWINDOW,
			font->ttf.glyph.w, font->ttf.glyph.h,
			&bounds.w, &bounds.h);
	}

	if (bounds.w > subwindow->window->inner_rect.w
			|| bounds.h > subwindow->window->inner_rect.h)
	{
		return false;
	}

	if (sizing_rect) {
		*sizing_rect = bounds;
	}
	return true;
}

/**
 * Calculate the range of font sizes that can be used for a subwindow.
 *
 * \param subwindow is the subwindow to use.
 * \param font is the font of interest.  If NULL, the current font for the
 * subwindow is used.
 * \param min_size is set to the minimum point size that can be used.  If
 * the font is not a vector font, this will be set to zero.
 * \param max_size is set to one past the maximum point size that can be used.
 * If no size works, *max_size will be the same as *min_size when the function
 * returns.  If the font is not a vector font and the subwindow can use the
 * font, *max_size will be one.
 */
static void calculate_subwindow_font_size_bounds(struct subwindow *subwindow,
		const struct font_info *font, int *min_size, int *max_size)
{
	struct font *trial_font;
	int lo, hi;

	if (!font) {
		assert(subwindow->font);
		font = subwindow->font->info;
	}

	if (font->type != FONT_TYPE_VECTOR) {
		*min_size = 0;
		trial_font = make_font(subwindow->window, font, 0);
		if (trial_font && is_usable_font_for_subwindow(trial_font, subwindow, NULL)) {
			*max_size = 1;
		} else {
			*max_size = 0;
		}
		free_font(trial_font);
		return;
	}

	/* Find the smallest size that works. */
	lo = MIN_VECTOR_FONT_SIZE;
	while (1) {
		if (lo > MAX_VECTOR_FONT_SIZE) {
			/* No size works */
			*min_size = DEFAULT_VECTOR_FONT_SIZE;
			*max_size = DEFAULT_VECTOR_FONT_SIZE;
			return;
		}
		trial_font = make_font(subwindow->window, font, lo);
		if (trial_font && is_usable_font_for_subwindow(trial_font, subwindow, NULL)) {
			free_font(trial_font);
			*min_size = lo;
			break;
		}
		free_font(trial_font);
		++lo;
	}

	/* Find the largest size that works using a binary search. */
	lo = *min_size;
	hi = MAX_VECTOR_FONT_SIZE + 1;
	while (1) {
		int try;

		if (lo == hi - 1) {
			*max_size = hi;
			return;
		}
		try = (lo + hi) / 2;
		trial_font = make_font(subwindow->window, font, try);
		if (trial_font && is_usable_font_for_subwindow(trial_font, subwindow, NULL)) {
			lo = try;
		} else {
			hi = try;
		}
		free_font(trial_font);
	}
}

static SDL_bool handle_shortcut_editor_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_KeyboardEvent *e)
{
	struct shortcut_editor_data *pse;
	keycode_t ch;
	uint8_t mods;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	if (pse->changing_shortcut == -1) {
		return sdlpui_dialog_handle_key(d, w, e);
	}
	if (e->state != SDL_PRESSED) {
		return SDL_FALSE;
	}
	keyboard_event_to_angband_key(e, w->app->kp_as_mod, &ch, &mods);
	if (ch) {
		char keypress_desc[40];
		struct keypress tmp[2];

		SDL_assert(pse->changing_shortcut >= 0
			&& pse->changing_shortcut < MAX_WINDOWS);
		w->app->menu_shortcuts[pse->changing_shortcut].type = EVT_KBRD;
		w->app->menu_shortcuts[pse->changing_shortcut].code = ch;
		w->app->menu_shortcuts[pse->changing_shortcut].mods = mods;
		tmp[0] = w->app->menu_shortcuts[pse->changing_shortcut];
		tmp[1] = KEYPRESS_NULL;
		keypress_to_text(keypress_desc, sizeof(keypress_desc), tmp,
			true);
		sdlpui_change_caption(
			&pse->shortcut_displays[pse->changing_shortcut],
			d, w, keypress_desc);
		pse->changing_shortcut = -1;
		sdlpui_change_caption(&pse->prompt_label, d, w, " ");
		return SDL_TRUE;
	}
	return SDL_FALSE;
}

static SDL_bool handle_shortcut_editor_textin(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_TextInputEvent *e)
{
	struct shortcut_editor_data *pse;
	keycode_t ch;
	uint8_t mods;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	if (pse->changing_shortcut == -1) {
		return sdlpui_dialog_handle_textin(d, w, e);
	}
	textinput_event_to_angband_key(e, w->app->kp_as_mod, &ch, &mods);
	if (ch) {
		char keypress_desc[40];
		struct keypress tmp[2];

		SDL_assert(pse->changing_shortcut >= 0
			&& pse->changing_shortcut < MAX_WINDOWS);
		w->app->menu_shortcuts[pse->changing_shortcut].type = EVT_KBRD;
		w->app->menu_shortcuts[pse->changing_shortcut].code = ch;
		w->app->menu_shortcuts[pse->changing_shortcut].mods = mods;
		tmp[0] = w->app->menu_shortcuts[pse->changing_shortcut];
		tmp[1] = KEYPRESS_NULL;
		keypress_to_text(keypress_desc, sizeof(keypress_desc), tmp,
			true);
		sdlpui_change_caption(
			&pse->shortcut_displays[pse->changing_shortcut],
			d, w, keypress_desc);
		pse->changing_shortcut = -1;
		sdlpui_change_caption(&pse->prompt_label, d, w, " ");
		return SDL_TRUE;
	}
	return SDL_FALSE;
}

static void render_shortcut_editor(struct sdlpui_dialog *d,
		struct sdlpui_window *w)
{
	struct SDL_Renderer *r = sdlpui_get_renderer(w);
	SDL_Rect dst_r = d->rect;
	struct shortcut_editor_data *pse;
	const SDL_Color *color;
	int i;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	SDLPUI_RENDER_TRACER("shortcut editor", d, "(not extracted)", d->rect,
		d->rect, d->texture);

	SDL_SetRenderTarget(r, d->texture);
	color = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_BG);
	SDL_SetRenderDrawColor(r, color->r, color->g, color->b, color->a);
	if (d->texture) {
		dst_r.x = 0;
		dst_r.y = 0;
		SDL_RenderClear(r);
	} else {
		SDL_RenderFillRect(r, &dst_r);
	}
	for (i = 0; i < MAX_WINDOWS; ++i) {
		if (pse->labels[i].ftb->render) {
			(*pse->labels[i].ftb->render)(&pse->labels[i], d, w, r);
		}
		if (pse->shortcut_displays[i].ftb->render) {
			(*pse->shortcut_displays[i].ftb->render)(
				&pse->shortcut_displays[i], d, w, r);
		}
		if (pse->change_buttons[i].ftb->render) {
			(*pse->change_buttons[i].ftb->render)(
				&pse->change_buttons[i], d, w, r);
		}
		if (pse->clear_buttons[i].ftb->render) {
			(*pse->clear_buttons[i].ftb->render)(
				&pse->clear_buttons[i], d, w, r);
		}
	}
	if (pse->prompt_label.ftb->render) {
		(*pse->prompt_label.ftb->render)(&pse->prompt_label, d, w, r);
	}
	if (pse->close_button.ftb->render) {
		(*pse->close_button.ftb->render)(&pse->close_button, d, w, r);
	}
	if (pse->reset_button.ftb->render) {
		(*pse->reset_button.ftb->render)(&pse->reset_button, d, w, r);
	}
}

static struct sdlpui_control* goto_shortcut_editor_first_control(
		struct sdlpui_dialog *d, struct sdlpui_window *w)
{
	struct shortcut_editor_data *pse;
	struct sdlpui_control *result;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	result = &pse->change_buttons[0];
	sdlpui_begin_focus_transaction();
	if (!sdlpui_change_focus(result, 0, d, w, SDLPUI_ACTION_HINT_KEY,
			SDL_FALSE, SDL_TRUE)) {
		result = NULL;
	}
	sdlpui_end_focus_transaction();

	return result;
}

static void step_shortcut_editor_control(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *c,
		SDL_bool forward)
{
	struct shortcut_editor_data *pse;
	int i = 0;
	struct sdlpui_control *new_c = NULL;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	while (1) {
		if (i >= MAX_WINDOWS) {
			if (c->id == pse->close_button.id) {
				new_c = (forward) ?
					&pse->reset_button :
					&pse->clear_buttons[MAX_WINDOWS - 1];
			} else if (c->id == pse->reset_button.id) {
				new_c = (forward) ?
					&pse->change_buttons[0] :
					&pse->close_button;
			} else {
				/*
				 * c is not a button in the dialog.  Just go
				 * to the first button.
				 */
				new_c = &pse->change_buttons[0];
			}
			break;
		}
		if (c->id == pse->change_buttons[i].id) {
			new_c = (forward) ? &pse->clear_buttons[i] :
				((i > 0) ? &pse->clear_buttons[i - 1] :
				&pse->reset_button);
			break;
		} else if (c->id == pse->clear_buttons[i].id) {
			new_c = (forward) ? ((i < MAX_WINDOWS - 1) ?
				&pse->change_buttons[i + 1] :
				&pse->close_button) : &pse->change_buttons[i];
			break;
		}
		++i;
	}
	sdlpui_begin_focus_transaction();
	(void)sdlpui_change_focus(new_c, 0, d, w, SDLPUI_ACTION_HINT_KEY,
		SDL_FALSE, SDL_TRUE);
	sdlpui_end_focus_transaction();
}

static struct sdlpui_control *find_shortcut_editor_control_containing(
		struct sdlpui_dialog* d, struct sdlpui_window *w, Sint32 x,
		Sint32 y, int *comp_ind)
{
	struct shortcut_editor_data *pse;
	struct sdlpui_control *c = NULL;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;

	/* Make the coordinates relative to the dialog. */
	x -= d->rect.x;
	y -= d->rect.y;

	*comp_ind = 0;
	if (y < pse->close_button.rect.y) {
		if (y >= pse->change_buttons[0].rect.y) {
			int i = (y - pse->change_buttons[0].rect.y) /
				(pse->change_buttons[1].rect.y
					- pse->change_buttons[0].rect.y);

			if (i < MAX_WINDOWS && i >= 0
					&& y >= pse->change_buttons[i].rect.y
					&& y < pse->change_buttons[i].rect.y
					+ pse->change_buttons[i].rect.h) {
				if (x >= pse->change_buttons[i].rect.x
						&& x < pse->change_buttons[i].rect.x
						+ pse->change_buttons[i].rect.w) {
					c = &pse->change_buttons[i];
				} else if (x >= pse->clear_buttons[i].rect.x
						&& x < pse->clear_buttons[i].rect.x
						+ pse->clear_buttons[i].rect.w) {
					c = &pse->clear_buttons[i];
				}
			}
		}
	} else if (y < pse->close_button.rect.y + pse->close_button.rect.h) {
		if (x >= pse->close_button.rect.x
				&& x < pse->close_button.rect.x
					+ pse->close_button.rect.w) {
			c = &pse->close_button;
		} else if (x >= pse->reset_button.rect.x
				&& x < pse->reset_button.rect.x
					+ pse->reset_button.rect.w) {
			c = &pse->reset_button;
		}
	}
	return c;
}

static void query_shortcut_editor_natural_size(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int *width, int *height)
{
	struct shortcut_editor_data *pse;
	int dw = 0, dh = 0, cw, ch, roww, rowh;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	(*pse->labels[0].ftb->query_natural_size)(&pse->labels[0],
		d, w, &roww, &rowh);
	/*
	 * The shortcut display will be three times the width of the label that
	 * precedes it.
	 */
	roww *= 3;
	(*pse->change_buttons[0].ftb->query_natural_size)(
		&pse->change_buttons[0], d, w, &cw, &ch);
	/*
	 * Leave 1/8 of the width (rounded up) as space between the change and
	 * clear buttons.
	 */
	roww += (9 * cw + 7) / 8;
	rowh = MAX(rowh, ch);
	(*pse->clear_buttons[0].ftb->query_natural_size)(&pse->clear_buttons[0],
		d, w, &cw, &ch);
	roww += cw;
	rowh = MAX(rowh, ch);
	dw = MAX(dw, roww);
	dh += MAX_WINDOWS * rowh;
	(*pse->close_button.ftb->query_natural_size)(&pse->close_button,
		d, w, &roww, &rowh);
	(*pse->reset_button.ftb->query_natural_size)(&pse->reset_button,
		d, w, &cw, &ch);
	roww = 4 * MAX(roww, cw);
	rowh = MAX(rowh, ch);
	dw = MAX(dw, roww);
	/*
	 * Leave space between the buttons at the bottom of the dialog and the
	 * rest.
	 */
	dh += 3 * rowh;
	*width = dw;
	*height = dh;
}

static void resize_shortcut_editor(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height)
{
	struct shortcut_editor_data *pse;
	int i, x, y, cw, ch, cw1, ch1, rowh;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
#ifndef NDEBUG
	{
		int dw, dh;

		query_shortcut_editor_natural_size(d, w, &dw, &dh);
		SDL_assert(width >= dw && height >= dh);
	}
#endif

	y = 0;
	for (i = 0; i < MAX_WINDOWS; ++i) {
		x = 0;
		rowh = 0;
		(*pse->labels[i].ftb->query_natural_size)(&pse->labels[i], d, w,
			&cw, &ch);
		pse->labels[i].rect.x = x;
		pse->labels[i].rect.y = y;
		if (pse->labels[i].ftb->resize) {
			(*pse->labels[i].ftb->resize)(&pse->labels[i], d, w,
				cw, ch);
			SDL_assert(pse->labels[i].rect.x == x);
			SDL_assert(pse->labels[i].rect.y == y);
		} else {
			pse->labels[i].rect.w = cw;
			pse->labels[i].rect.h = ch;
		}
		x += cw;
		rowh = MAX(rowh, ch);

		pse->shortcut_displays[i].rect.x = x;
		pse->shortcut_displays[i].rect.y = y;
		if (pse->shortcut_displays[i].ftb->resize) {
			(*pse->shortcut_displays[i].ftb->resize)(
				&pse->shortcut_displays[i], d, w, cw * 2, ch);
			SDL_assert(pse->shortcut_displays[i].rect.x == x);
			SDL_assert(pse->shortcut_displays[i].rect.y == y);
		} else {
			pse->shortcut_displays[i].rect.w = cw * 2;
			pse->shortcut_displays[i].rect.h = ch;
		}
		x += cw * 2;

		(*pse->change_buttons[i].ftb->query_natural_size)(
			&pse->change_buttons[i], d, w, &cw, &ch);
		pse->change_buttons[i].rect.x = x;
		pse->change_buttons[i].rect.y = y;
		if (pse->change_buttons[i].ftb->resize) {
			(*pse->change_buttons[i].ftb->resize)(
				&pse->change_buttons[i], d, w, cw, ch);
			SDL_assert(pse->change_buttons[i].rect.x == x);
			SDL_assert(pse->change_buttons[i].rect.y == y);
		} else {
			pse->change_buttons[i].rect.w = cw;
			pse->change_buttons[i].rect.h = ch;
		}
		/*
		 * Leave 1/8 of the width as space between the change and clear
		 * buttons.
		 */
		x += (9 * cw + 7) / 8;
		rowh = MAX(rowh, ch);

		pse->clear_buttons[i].rect.x = x;
		pse->clear_buttons[i].rect.y = y;
		(*pse->clear_buttons[i].ftb->query_natural_size)(
			&pse->clear_buttons[i], d, w, &cw, &ch);
		if (pse->clear_buttons[i].ftb->resize) {
			(*pse->clear_buttons[i].ftb->resize)(
				&pse->clear_buttons[i], d, w, cw, ch);
			SDL_assert(pse->clear_buttons[i].rect.x == x);
			SDL_assert(pse->clear_buttons[i].rect.y == y);
		} else {
			pse->clear_buttons[i].rect.w = cw;
			pse->clear_buttons[i].rect.h = ch;
		}
		x += cw;
		rowh = MAX(rowh, ch);

		y += rowh;
	}

	(*pse->prompt_label.ftb->query_natural_size)(&pse->prompt_label, d, w,
		&cw, &ch);
	SDL_assert(width >= cw);
	pse->prompt_label.rect.x = 0;
	pse->prompt_label.rect.y = y;
	if (pse->prompt_label.ftb->resize) {
		(*pse->prompt_label.ftb->resize)(&pse->prompt_label, d, w,
			width, ch);
		SDL_assert(pse->prompt_label.rect.x == 0);
		SDL_assert(pse->prompt_label.rect.y == y);
	} else {
		pse->prompt_label.rect.w = width;
		pse->prompt_label.rect.h = ch;
	}
	y += ch;

	x = width / 8;
	rowh = 0;
	(*pse->close_button.ftb->query_natural_size)(&pse->close_button, d, w,
		&cw, &ch);
	(*pse->reset_button.ftb->query_natural_size)(&pse->reset_button, d, w,
		&cw1, &ch1);
	SDL_assert(width >= cw * 4);
	cw = MAX(cw, width / 4);
	if (ch >= ch1) {
		rowh = MAX(rowh, ch);
	} else {
		rowh = MAX(rowh, ch1);
	}
	SDL_assert(y + rowh <= height);
	pse->close_button.rect.x = x;
	pse->close_button.rect.y = height - rowh;
	if (pse->close_button.ftb->resize) {
		(*pse->close_button.ftb->resize)(
			&pse->close_button, d, w, cw, ch);
		SDL_assert(pse->close_button.rect.x == x);
		SDL_assert(pse->close_button.rect.y == height - rowh);
	} else {
		pse->close_button.rect.w = cw;
		pse->close_button.rect.h = ch;
	}
	x += cw + width / 4;
	SDL_assert(width >= cw1 * 4);
	cw1 = MAX(cw1, width / 4);
	pse->reset_button.rect.x = x;
	pse->reset_button.rect.y = height - rowh;
	if (pse->reset_button.ftb->resize) {
		(*pse->reset_button.ftb->resize)(
			&pse->reset_button, d, w, cw1, ch1);
		SDL_assert(pse->reset_button.rect.x == x);
		SDL_assert(pse->reset_button.rect.y == height - rowh);
	} else {
		pse->reset_button.rect.w = cw1;
		pse->reset_button.rect.h = ch1;
	}

	d->rect.w = width;
	d->rect.h = height;
}

static Uint32 reassign_shortcut_editor_ids(struct sdlpui_dialog *d,
		Uint32 start)
{
	struct shortcut_editor_data *pse;
	int i;

	if (start > SDL_MAX_UINT32 - 4 * (MAX_WINDOWS + 1)) {
		return 0;
	}
	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	d->id = start;
	for (i = 0; i < MAX_WINDOWS; ++i) {
		pse->labels[i].id = start + 1 + 4 * i;
		pse->shortcut_displays[i].id = start + 2 + 4 * i;
		pse->change_buttons[i].id = start + 3 + 4 * i;
		pse->clear_buttons[i].id = start + 4 + 4 * i;
	}
	pse->prompt_label.id = start + 1 + 4 * MAX_WINDOWS;
	pse->close_button.id = start + 2 + 4 * MAX_WINDOWS;
	pse->reset_button.id = start + 3 + 4 * MAX_WINDOWS;

	return 4 * (MAX_WINDOWS + 1);
}

static void cleanup_shortcut_editor(struct sdlpui_dialog *d)
{
	struct shortcut_editor_data *pse;
	int i;

	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	d->ftb = NULL;
	d->priv = NULL;
	d->type_code = 0;
	for (i = 0; i < MAX_WINDOWS; ++i) {
		if (pse->labels[i].ftb->cleanup) {
			(*pse->labels[i].ftb->cleanup)(&pse->labels[i]);
		}
		if (pse->shortcut_displays[i].ftb->cleanup) {
			(*pse->shortcut_displays[i].ftb->cleanup)(
				&pse->shortcut_displays[i]);
		}
		if (pse->change_buttons[i].ftb->cleanup) {
			(*pse->change_buttons[i].ftb->cleanup)(
				&pse->change_buttons[i]);
		}
		if (pse->clear_buttons[i].ftb->cleanup) {
			(*pse->clear_buttons[i].ftb->cleanup)(
				&pse->clear_buttons[i]);
		}
	}
	if (pse->prompt_label.ftb->cleanup) {
		(*pse->prompt_label.ftb->cleanup)(&pse->prompt_label);
	}
	if (pse->close_button.ftb->cleanup) {
		(*pse->close_button.ftb->cleanup)(&pse->close_button);
	}
	if (pse->reset_button.ftb->cleanup) {
		(*pse->reset_button.ftb->cleanup)(&pse->reset_button);
	}
	SDL_free(pse);
}

static void handle_shortcut_change(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct shortcut_editor_data *pse;
	int tag = sdlpui_get_tag(c);

	(void)hint;
	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	SDL_assert(tag >= 0 && tag < MAX_WINDOWS);
	pse->changing_shortcut = tag;
	sdlpui_change_caption(&pse->prompt_label, d, w,
		format("Press key combination for window %d's new shortcut",
		tag + 1));
}

static void handle_shortcut_clear(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct shortcut_editor_data *pse;
	int tag = sdlpui_get_tag(c);

	(void)hint;
	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	SDL_assert(tag >= 0 && tag < MAX_WINDOWS);
	if (w->app->menu_shortcuts[tag].type != EVT_NONE) {
		w->app->menu_shortcuts[tag].type = EVT_NONE;
		w->app->menu_shortcuts[tag].code = 0;
		w->app->menu_shortcuts[tag].mods = 0;
		sdlpui_change_caption(&pse->shortcut_displays[tag], d, w,
			"None");
	}
	if (pse->changing_shortcut != -1) {
		/* Reset to no prompt for a keystroke. */
		pse->changing_shortcut = -1;
		sdlpui_change_caption(&pse->prompt_label, d, w, " ");
	}
}

static void handle_shortcut_editor_close(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	(void)sdlpui_popdown_dialog(d, w, SDL_TRUE, SDL_FALSE, SDL_FALSE);
}

static void handle_shortcut_editor_reset(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct shortcut_editor_data *pse;
	int i;

	(void)hint;
	SDL_assert(d->type_code == MY_SHORTCUT_EDITOR && d->priv);
	pse = d->priv;
	for (i = 0; i < MAX_WINDOWS; ++i) {
		if (w->app->menu_shortcuts[i].type == EVT_NONE) {
			continue;
		}
		w->app->menu_shortcuts[i].type = EVT_NONE;
		w->app->menu_shortcuts[i].code = 0;
		w->app->menu_shortcuts[i].mods = 0;
		sdlpui_change_caption(&pse->shortcut_displays[i], d, w, "None");
	}
	if (pse->changing_shortcut != -1) {
		/* Reset to no prompt for a keystroke. */
		pse->changing_shortcut = -1;
		sdlpui_change_caption(&pse->prompt_label, d, w, " ");
	}
}

static void hide_shortcut_editor(struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool up)
{
	if (!up) {
		SDL_assert(w->shorte && w->shorte->id == d->id);
		w->shorte = NULL;
	}
}

static void show_shortcut_editor(struct sdlpui_window *w, int x, int y)
{
	static const struct sdlpui_dialog_funcs shortcut_editor_funcs = {
		handle_shortcut_editor_key,
		handle_shortcut_editor_textin,
		sdlpui_dialog_handle_textedit,
		sdlpui_dialog_handle_mouseclick,
		sdlpui_dialog_handle_mousemove,
		sdlpui_dialog_handle_mousewheel,
		sdlpui_dialog_handle_loses_mouse,
		sdlpui_dialog_handle_loses_key,
		sdlpui_dialog_handle_window_loses_mouse,
		sdlpui_dialog_handle_window_loses_key,
		render_shortcut_editor,
		NULL,
		goto_shortcut_editor_first_control,
		step_shortcut_editor_control,
		find_shortcut_editor_control_containing,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		NULL,
		resize_shortcut_editor,
		query_shortcut_editor_natural_size,
		NULL,
		reassign_shortcut_editor_ids,
		cleanup_shortcut_editor
	};
	struct shortcut_editor_data *pse;
	Uint32 id;
	int i;
	int dw, dh;

	if (w->shorte) {
		sdlpui_popup_dialog(w->shorte, w, SDL_TRUE);
		return;
	}
	id = sdlpui_reserve_id();
	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire dialog ID in "
			"show_shortcut_editor()");
		sdlpui_force_quit();
	}
	w->shorte = SDL_malloc(sizeof(*w->shorte));
	pse = SDL_malloc(sizeof(*pse));
	if (!w->shorte || !pse) {
		if (w->shorte) {
			SDL_free(w->shorte);
		}
		if (pse) {
			SDL_free(pse);
		}
		sdlpui_force_quit();
	}

	for (i = 0; i < MAX_WINDOWS; ++i) {
		char keypress_desc[40];

		sdlpui_create_label(&pse->labels[i],
			format("Window %d menu", i + 1),  SDLPUI_HOR_LEFT);
		if (w->app->menu_shortcuts[i].type == EVT_KBRD) {
			struct keypress tmp[2];

			tmp[0] = w->app->menu_shortcuts[i];
			tmp[1] = KEYPRESS_NULL;
			keypress_to_text(keypress_desc, sizeof(keypress_desc),
				tmp, true);
		} else {
			(void)my_strcpy(keypress_desc, "None",
				sizeof(keypress_desc));
		}
		sdlpui_create_label(&pse->shortcut_displays[i], keypress_desc,
			SDLPUI_HOR_LEFT);
		sdlpui_create_push_button(&pse->change_buttons[i],
			"Change", SDLPUI_HOR_CENTER, handle_shortcut_change,
			i, SDL_FALSE);
		sdlpui_create_push_button(&pse->clear_buttons[i],
			"Clear", SDLPUI_HOR_CENTER, handle_shortcut_clear,
			i, SDL_FALSE);
	}
	sdlpui_create_label(&pse->prompt_label, "", SDLPUI_HOR_CENTER);
	sdlpui_create_push_button(&pse->close_button, "Close",
		SDLPUI_HOR_CENTER, handle_shortcut_editor_close, 0, SDL_FALSE);
	sdlpui_create_push_button(&pse->reset_button, "Reset",
		SDLPUI_HOR_CENTER, handle_shortcut_editor_reset, 0,
		SDL_FALSE);
	pse->changing_shortcut = -1;

	w->shorte->ftb = &shortcut_editor_funcs;
	w->shorte->pop_callback = hide_shortcut_editor;
	w->shorte->recreate_textures_callback = NULL;
	w->shorte->next = NULL;
	w->shorte->prev = NULL;
	w->shorte->next_r = NULL;
	w->shorte->prev_r = NULL;
	w->shorte->texture = NULL;
	w->shorte->priv = pse;
	w->shorte->id = id;
	w->shorte->type_code = MY_SHORTCUT_EDITOR;
	w->shorte->tag = 0;
	w->shorte->pinned = SDL_FALSE;
	w->shorte->dirty.value = SDL_TRUE;
	sdlpui_register_dialog(w->shorte);

	(*w->shorte->ftb->query_natural_size)(w->shorte, w, &dw, &dh);
	w->shorte->rect.x = x;
	w->shorte->rect.y = y;
	if (w->shorte->ftb->resize) {
		(*w->shorte->ftb->resize)(w->shorte, w, dw, dh);
		SDL_assert(w->shorte->rect.x == x);
		SDL_assert(w->shorte->rect.y == y);
	} else {
		w->shorte->rect.w = dw;
		w->shorte->rect.h = dh;
	}
	sdlpui_popup_dialog(w->shorte, w, SDL_TRUE);
}

static void hide_font_browser(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool up)
{
	if (!up) {
		SDL_assert(w->fontd == d);
		w->fontd = NULL;
	}
}

static SDL_bool filter_font_file(const char *path, void *closure)
{
	return (is_font_file(path)) ? SDL_TRUE : SDL_FALSE;
}

static void set_font_browser_panel_no_selection(struct my_font_browser_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w)
{
	sdlpui_set_disabled(&p->ptsz_bigdec_button, d, w, SDL_TRUE);
	sdlpui_set_disabled(&p->ptsz_dec_button, d, w, SDL_TRUE);
	sdlpui_change_caption(&p->ptsz_label, d, w, "");
	sdlpui_set_disabled(&p->ptsz_inc_button, d, w, SDL_TRUE);
	sdlpui_set_disabled(&p->ptsz_biginc_button, d, w, SDL_TRUE);
	p->selected_file = NULL;
	p->selected_font = NULL;
	p->point_size = 0;
	p->min_ptsz = 0;
	p->max_ptsz = 0;
	sdlpui_dialog_mark_for_redraw(d, w);
}

static void select_browsed_font_file(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int isel, void *closure)
{
	struct my_file_single_dialog *psd;
	struct my_font_browser_panel *fbp;
	struct font_info s_info;
	size_t l_sel;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->panel && psd->panel->type_code == MY_FONT_BROWSER_PANEL
		&& psd->panel->priv);
	fbp = psd->panel->priv;

	/* Clean up prior selection, if any. */
	if (fbp->selected_file) {
		SDL_free(fbp->selected_file);
		TTF_CloseFont(fbp->selected_font);
	}

	if (isel < 0) {
		if (fbp->selected_file) {
			set_font_browser_panel_no_selection(fbp, d, w);
		}
		return;
	}

	SDL_assert(isel >= 0 && isel < psd->n_names);
	l_sel = strlen(psd->cur) + strlen(psd->names[isel]) + strlen(PATH_SEP)
		+ 1;
	fbp->selected_file = SDL_malloc(l_sel);
	if (!fbp->selected_file) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in select_browsed_font_file()");
		sdlpui_force_quit();
	}
	(void)path_build(fbp->selected_file, l_sel, psd->cur, psd->names[isel]);

	s_info.name = fbp->selected_file;
	s_info.index = -1;
	if (is_bitmapped_font(fbp->selected_file)) {
		s_info.type = FONT_TYPE_RASTER;
		fbp->point_size = 0;
	} else {
		s_info.type = FONT_TYPE_VECTOR;
		/*
		 * If there was a previous selection and it was scalable,
		 * use its size as the starting size.  Otherwise, either
		 * use the size of the currently selected font for the window
		 * or the default size.
		 */
		if (!fbp->point_size) {
			fbp->point_size = (fbp->subwindow->font->info->type
				== FONT_TYPE_VECTOR)
				? fbp->subwindow->font->size
				: DEFAULT_VECTOR_FONT_SIZE;
		}
	}
	calculate_subwindow_font_size_bounds(fbp->subwindow, &s_info,
		&fbp->min_ptsz, &fbp->max_ptsz);
	if (fbp->min_ptsz == fbp->max_ptsz) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
			"Unusable Font", "The selected font can not be used "
			"with the subwindow at its current dimensions.",
			w->window);
		SDL_free(fbp->selected_file);
		set_font_browser_panel_no_selection(fbp, d, w);
		return;
	}
	if (s_info.type == FONT_TYPE_VECTOR) {
		if (fbp->point_size < fbp->min_ptsz) {
			fbp->point_size = fbp->min_ptsz;
		} else if (fbp->point_size >= fbp->max_ptsz) {
			fbp->point_size = fbp->max_ptsz - 1;
		}
	}
	fbp->selected_font = TTF_OpenFont(fbp->selected_file,
		(s_info.type == FONT_TYPE_VECTOR) ? fbp->point_size: 1);
	if (!fbp->selected_font) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
			"Unusable Font", "Could not open the selected font",
			w->window);
		SDL_free(fbp->selected_file);
		set_font_browser_panel_no_selection(fbp, d, w);
		return;
	}
	if (!TTF_FontFaceIsFixedWidth(fbp->selected_font)) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
			"Unusable Font",
			"The selected font is not fixed-width.", w->window);
		TTF_CloseFont(fbp->selected_font);
		SDL_free(fbp->selected_file);
		set_font_browser_panel_no_selection(fbp, d, w);
		return;
	}
	if (s_info.type == FONT_TYPE_VECTOR) {
		char caption[80];

		sdlpui_set_disabled(&fbp->ptsz_bigdec_button, d, w,
			fbp->point_size <= fbp->min_ptsz);
		sdlpui_set_disabled(&fbp->ptsz_dec_button, d, w,
			fbp->point_size <= fbp->min_ptsz);
		(void)strnfmt(caption, sizeof(caption), "%d pt",
			fbp->point_size);
		sdlpui_change_caption(&fbp->ptsz_label, d, w, caption);
		sdlpui_set_disabled(&fbp->ptsz_inc_button, d, w,
			fbp->point_size >= fbp->max_ptsz - 1);
		sdlpui_set_disabled(&fbp->ptsz_biginc_button, d, w,
			fbp->point_size >= fbp->max_ptsz - 1);
	} else {
		sdlpui_set_disabled(&fbp->ptsz_bigdec_button, d, w, SDL_TRUE);
		sdlpui_set_disabled(&fbp->ptsz_dec_button, d, w, SDL_TRUE);
		sdlpui_change_caption(&fbp->ptsz_label, d, w, "");
		sdlpui_set_disabled(&fbp->ptsz_inc_button, d, w, SDL_TRUE);
		sdlpui_set_disabled(&fbp->ptsz_biginc_button, d, w, SDL_TRUE);
	}
	sdlpui_dialog_mark_for_redraw(d, w);
}

static void dismiss_font_browser(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int isel, void *closure)
{
	struct my_file_single_dialog *psd;
	struct my_font_browser_panel *fbp;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->panel && psd->panel->type_code == MY_FONT_BROWSER_PANEL
		&& psd->panel->priv);
	fbp = psd->panel->priv;

	if (isel >= 0) {
		/*
		 * If the font browser was used as a long way to select
		 * one of the preset fonts, use that font.  Otherwise, mark
		 * the selected font as a custom one.
		 */
		struct font_info local_info, *p_info = NULL;
		char *normalized;
		size_t sz1, file_offset;
		int nres;

		SDL_assert(isel < psd->n_names);
		sz1 = 1024;
		normalized = SDL_malloc(sz1);
		if (!normalized) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in dismiss_font_browser()");
			sdlpui_force_quit();
		}
		nres = path_normalize(normalized, sz1, ANGBAND_DIR_FONTS, true,
			&sz1, NULL);
		if (nres == 1) {
			normalized = SDL_realloc(normalized, sz1);
			if (!normalized) {
				SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
					"out of memory in "
					"dismiss_font_browser()");
				sdlpui_force_quit();
			}
			nres = path_normalize(normalized, sz1,
				ANGBAND_DIR_FONTS, true, NULL, NULL);
		}
		if (nres == 0 && prefix(fbp->selected_file, normalized)
				&& ((file_offset
				= path_filename_index(fbp->selected_file))
				== strlen(normalized))) {
			int i;

			for (i = 0; i < w->app->font_count; ++i) {
				if (streq(fbp->selected_file + file_offset,
						w->app->fonts[i].name)) {
					p_info = w->app->fonts + i;
					break;
				}
			}
		}
		SDL_free(normalized);
		if (!p_info) {
			local_info.name = fbp->selected_file;
			local_info.index = -1;
			local_info.type = (fbp->point_size)
				? FONT_TYPE_VECTOR : FONT_TYPE_RASTER;
			p_info = &local_info;
		}
		if (reload_font(fbp->subwindow, p_info, fbp->point_size)) {
			int minw, minh;

			/*
			 * With a font change, the minimum window size can be
			 * different.
			 */
			get_minimum_window_size(w, &minw, &minh);
			SDL_SetWindowMinimumSize(w->window, minw, minh);
		} else {
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
				"Unusable Font", "Could not apply the "
				"selected font to the subwindow.", w->window);
		}
	}
	/*
	 * Remember the last directory browsed so can start the font browser
	 * there the next time it is launched.
	 */
	if (w->app->last_font_dir) {
		SDL_free(w->app->last_font_dir);
	}
	w->app->last_font_dir = SDL_strdup(psd->cur);
	if (!w->app->last_font_dir) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in dismiss_font_browser()");
		sdlpui_force_quit();
	}
}

static void verify_font_browser_selection(struct sdlpui_dialog *d,
		const struct subwindow *changed_subwindow)
{
	struct my_file_single_dialog *psd;
	struct my_font_browser_panel *fbp;
	struct font_info s_info;

	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->panel && psd->panel->type_code == MY_FONT_BROWSER_PANEL
		&& psd->panel->priv);
	fbp = psd->panel->priv;

	if (!fbp->selected_file
			|| (changed_subwindow && changed_subwindow->index
			!= fbp->subwindow->index)) {
		return;
	}
	s_info.name = fbp->selected_file;
	s_info.index = -1;
	s_info.type = (fbp->point_size) ? FONT_TYPE_VECTOR : FONT_TYPE_RASTER;
	calculate_subwindow_font_size_bounds(fbp->subwindow, &s_info,
		&fbp->min_ptsz, &fbp->max_ptsz);
	if (fbp->min_ptsz == fbp->max_ptsz) {
		SDL_free(fbp->selected_file);
		TTF_CloseFont(fbp->selected_font);
		set_font_browser_panel_no_selection(fbp, d,
			fbp->subwindow->window);
	} else if (fbp->point_size) {
		char caption[80];

		if (fbp->point_size < fbp->min_ptsz) {
			fbp->point_size = fbp->min_ptsz;
			sdlpui_set_disabled(&fbp->ptsz_bigdec_button, d,
				fbp->subwindow->window, SDL_TRUE);
			sdlpui_set_disabled(&fbp->ptsz_dec_button, d,
				fbp->subwindow->window, SDL_TRUE);
			(void)strnfmt(caption, sizeof(caption), "%d pt",
				fbp->point_size);
			sdlpui_change_caption(&fbp->ptsz_label, d,
				fbp->subwindow->window, caption);
		} else if (fbp->point_size >= fbp->max_ptsz) {
			fbp->point_size = fbp->max_ptsz - 1;
			sdlpui_set_disabled(&fbp->ptsz_inc_button, d,
				fbp->subwindow->window, SDL_TRUE);
			sdlpui_set_disabled(&fbp->ptsz_biginc_button, d,
				fbp->subwindow->window, SDL_TRUE);
			(void)strnfmt(caption, sizeof(caption), "%d pt",
				fbp->point_size);
			sdlpui_change_caption(&fbp->ptsz_label, d,
				fbp->subwindow->window, caption);
		}
	}
}

static void change_browsed_font_ptsz(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct my_file_single_dialog *psd;
	struct my_font_browser_panel *fbp;
	int new_point_size;

	(void)hint;
	SDL_assert(d->type_code == MY_DIALOG_FILE_SINGLE && d->priv);
	psd = d->priv;
	SDL_assert(psd->panel && psd->panel->type_code == MY_FONT_BROWSER_PANEL
		&& psd->panel->priv);
	fbp = psd->panel->priv;
	SDL_assert(fbp->selected_file && fbp->selected_font
		&& fbp->point_size >= fbp->min_ptsz
		&& fbp->point_size < fbp->max_ptsz);
	new_point_size = fbp->point_size + sdlpui_get_tag(c);
	if (new_point_size < fbp->min_ptsz) {
		new_point_size = fbp->min_ptsz;
	} else if (new_point_size >= fbp->max_ptsz) {
		new_point_size = fbp->max_ptsz - 1;
	}
	if (fbp->point_size != new_point_size) {
		char caption[80];
		TTF_Font *new_font;

		SDL_assert(fbp->selected_file);
		new_font = TTF_OpenFont(fbp->selected_file, new_point_size);
		if (!new_font) {
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
				"Unusable Size",
				"Could not change the size of the selected font",
				w->window);
			return;
		}
		TTF_CloseFont(fbp->selected_font);
		fbp->selected_font = new_font;
		if (new_point_size == fbp->min_ptsz) {
			sdlpui_set_disabled(&fbp->ptsz_bigdec_button, d, w,
				SDL_TRUE);
			sdlpui_set_disabled(&fbp->ptsz_dec_button, d, w,
				SDL_TRUE);
		} else if (new_point_size == fbp->max_ptsz - 1) {
			sdlpui_set_disabled(&fbp->ptsz_inc_button, d, w,
				SDL_TRUE);
			sdlpui_set_disabled(&fbp->ptsz_biginc_button, d, w,
				SDL_TRUE);
		}
		if (fbp->point_size == fbp->min_ptsz) {
			sdlpui_set_disabled(&fbp->ptsz_bigdec_button, d, w,
				SDL_FALSE);
			sdlpui_set_disabled(&fbp->ptsz_dec_button, d, w,
				SDL_FALSE);
		} else if (fbp->point_size == fbp->max_ptsz - 1) {
			sdlpui_set_disabled(&fbp->ptsz_inc_button, d, w,
				SDL_FALSE);
			sdlpui_set_disabled(&fbp->ptsz_biginc_button, d, w,
				SDL_FALSE);
		}
		(void)strnfmt(caption, sizeof(caption), "%d pt",
			new_point_size);
		sdlpui_change_caption(&fbp->ptsz_label, d, w, caption);
		fbp->point_size = new_point_size;
	}
}

static void render_font_browser_panel(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	if (fbp->ptsz_bigdec_button.ftb->render) {
		(*fbp->ptsz_bigdec_button.ftb->render)(&fbp->ptsz_bigdec_button,
			d, w, r);
	}
	if (fbp->ptsz_dec_button.ftb->render) {
		(*fbp->ptsz_dec_button.ftb->render)(&fbp->ptsz_dec_button,
			d, w, r);
	}
	if (fbp->ptsz_label.ftb->render) {
		(*fbp->ptsz_label.ftb->render)(&fbp->ptsz_label, d, w, r);
	}
	if (fbp->ptsz_inc_button.ftb->render) {
		(*fbp->ptsz_inc_button.ftb->render)(&fbp->ptsz_inc_button,
			d, w, r);
	}
	if (fbp->ptsz_biginc_button.ftb->render) {
		(*fbp->ptsz_biginc_button.ftb->render)(&fbp->ptsz_biginc_button,
			d, w, r);
	}
	if (fbp->selected_font) {
		/*
		 * Include 0x07 in the preview to see what glyph is there for
		 * the code page 437 centered dot.  Include the UTF-8 sequence,
		 * xC2 xB7, to see what glyph is there for U+00B7, the Unicode
		 * centered dot.  Include the UTF-8 sequences, xC3 x89
		 * (uppercase e with acute, U+00C9) and xC3 xBB (lowercase u
		 * with circumflex, U+00FB), since those bound the glyphs
		 * from Unicode's Latin-1 Supplement block that Vanilla's data
		 * files use.
		 */
		const char *preview_contents[5] = {
			"abcdefghijklmnopqrst",
			"uvwxyz1234567890-=,.",
			"ABCDEFGHIJKLMNOPQRST",
			"UVWXYZ!@#$%^&*()_+<>",
			"/?;:'\"[{]}\\|`~\x07\xC2\xB7\xC3\x89\xC3\xBB  "
		};
		const SDL_Color *fg =
			sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
		int lw[5], lh[5];
		SDL_Rect rc;
		int max_lw, preview_bottom, i;

		max_lw = 0;
		for (i = 0; i < (int)(sizeof(preview_contents)
				/ sizeof(preview_contents[0])); ++i) {
			sdlpui_get_utf8_metrics(fbp->selected_font,
				preview_contents[i], lw + i, lh + i);
			if (max_lw < lw[i]) {
				max_lw = lw[i];
			}
		}
		if (max_lw > d->rect.w - SDLPUI_DEFAULT_CTRL_BORDER * 2) {
			/* Does not fit horizontally.  Clip. */
			rc.x = SDLPUI_DEFAULT_CTRL_BORDER;
			rc.w = d->rect.w - 2 * SDLPUI_DEFAULT_CTRL_BORDER;
		} else {
			rc.x = (d->rect.w - max_lw) / 2;
			rc.w = max_lw;
		}
		rc.y = fbp->ptsz_bigdec_button.rect.y
			+ fbp->ptsz_bigdec_button.rect.h
			+ SDLPUI_DEFAULT_CTRL_BORDER;
		if (!d->texture) {
			/*
			 * Rendering directly to window's backing buffer.
			 * Use its coordinates.
			 */
			rc.x += d->rect.x;
			rc.y += d->rect.y;
		}
		preview_bottom = rc.y + FONT_BROWSER_PREVIEW_HEIGHT;
		for (i = 0; i < (int)(sizeof(preview_contents)
				/ sizeof(preview_contents[0])); ++i) {
			if (rc.y + lh[i] > preview_bottom) {
				rc.h = preview_bottom - rc.y;
			} else {
				rc.h = lh[i];
			}
			sdlpui_render_utf8_line(r, fbp->selected_font,
				fg, &rc, preview_contents[i]);
			rc.y += lh[i];
			if (rc.y >= preview_bottom) {
				break;
			}
		}
	}
}

static struct sdlpui_control *goto_font_browser_panel_first_control(
		struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	return (fbp->point_size && fbp->min_ptsz < fbp->max_ptsz - 1)
		? ((fbp->point_size > fbp->min_ptsz)
		? &fbp->ptsz_bigdec_button : &fbp->ptsz_inc_button)
		: NULL;
}

static struct sdlpui_control *goto_font_browser_panel_last_control(
		struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	return (fbp->point_size && fbp->min_ptsz < fbp->max_ptsz - 1)
		? ((fbp->point_size < fbp->max_ptsz - 1)
		? &fbp->ptsz_biginc_button : &fbp->ptsz_dec_button)
		: NULL;
}

static struct sdlpui_control *step_font_browser_panel_control(
		struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *c,
		SDL_bool forward)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	if (!fbp->point_size || fbp->min_ptsz == fbp->max_ptsz - 1) {
		return NULL;
	}
	if (c->id == fbp->ptsz_bigdec_button.id) {
		if (forward) {
			return (fbp->point_size > fbp->min_ptsz)
				? &fbp->ptsz_dec_button : &fbp->ptsz_inc_button;
		}
		return NULL;
	} else if (c->id == fbp->ptsz_dec_button.id) {
		if (forward) {
			return (fbp->point_size < fbp->max_ptsz - 1)
				? &fbp->ptsz_inc_button : NULL;
		}
		return (fbp->point_size > fbp->min_ptsz)
			? &fbp->ptsz_bigdec_button : NULL;
	} else if (c->id == fbp->ptsz_inc_button.id) {
		if (forward) {
			return (fbp->point_size < fbp->max_ptsz - 1)
				? &fbp->ptsz_biginc_button : NULL;
		}
		return (fbp->point_size > fbp->min_ptsz)
			? &fbp->ptsz_dec_button : NULL;
	} else {
		SDL_assert(c->id == fbp->ptsz_biginc_button.id);
		if (forward) {
			return NULL;
		}
		return (fbp->point_size < fbp->max_ptsz - 1)
			? &fbp->ptsz_inc_button : &fbp->ptsz_dec_button;
	}
}

static struct sdlpui_control *find_font_browser_panel_control(
		struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w, Sint32 x, Sint32 y, int *comp_ind)
{
	struct my_font_browser_panel *fbp;

	*comp_ind = 0;
	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	if (!fbp->point_size || fbp->min_ptsz == fbp->max_ptsz - 1) {
		return NULL;
	}
	/* Make the coordinates relative to the dialog. */
	x -= d->rect.x;
	y -= d->rect.y;
	if (y < fbp->ptsz_bigdec_button.rect.y
			|| y >= fbp->ptsz_bigdec_button.rect.y
			+ fbp->ptsz_bigdec_button.rect.h
			|| x < fbp->ptsz_bigdec_button.rect.x
			|| x >= fbp->ptsz_biginc_button.rect.x
			+ fbp->ptsz_biginc_button.rect.w) {
		return NULL;
	}
	if (x < fbp->ptsz_dec_button.rect.x
			+ fbp->ptsz_dec_button.rect.w) {
		if (fbp->point_size <= fbp->min_ptsz) {
			return NULL;
		}
		if (x >= fbp->ptsz_dec_button.rect.x) {
			return &fbp->ptsz_dec_button;
		}
		return (x < fbp->ptsz_bigdec_button.rect.x
			+ fbp->ptsz_bigdec_button.rect.w)
			? &fbp->ptsz_bigdec_button : NULL;
	}
	if (x >= fbp->ptsz_inc_button.rect.x) {
		if (fbp->point_size >= fbp->max_ptsz - 1) {
			return NULL;
		}
		if (x >= fbp->ptsz_biginc_button.rect.x) {
			return &fbp->ptsz_biginc_button;
		}
		return (x < fbp->ptsz_inc_button.rect.x
			+ fbp->ptsz_inc_button.rect.w)
			? &fbp->ptsz_inc_button : NULL;
	}
	return NULL;
}

static void resize_font_browser_panel(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int width, int height)
{
	struct my_font_browser_panel *fbp;
	struct sdlpui_label *ptsz_label;
	char *caption;
	char buffer[80];
	int x, y, cw1, ch1, cw2, ch2, cw3, ch3, cw4, ch4, cw5, ch5, rowh;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;

#ifndef NDEBUG
	{
		int pw, ph;

		(*p->ftb->query_natural_size)(p, d, w, &pw, &ph);
		SDL_assert(width >= pw && height >= ph);
	}
#endif

	(*fbp->ptsz_bigdec_button.ftb->query_natural_size)(
		&fbp->ptsz_bigdec_button, d, w, &cw1, &ch1);
	(*fbp->ptsz_dec_button.ftb->query_natural_size)(
		&fbp->ptsz_dec_button, d, w, &cw2, &ch2);
	/*
	 * Hack:  temporarily swap out caption so can get the size with
	 * the longest possible caption without affecting what's displayed
	 */
	(void)strnfmt(buffer, sizeof(buffer), "%d pt", MAX_VECTOR_FONT_SIZE);
	SDL_assert(fbp->ptsz_label.type_code == SDLPUI_CTRL_LABEL);
	ptsz_label = (struct sdlpui_label*)fbp->ptsz_label.priv;
	caption = ptsz_label->caption;
	ptsz_label->caption = buffer;
	(*fbp->ptsz_label.ftb->query_natural_size)(
		&fbp->ptsz_label, d, w, &cw3, &ch3);
	ptsz_label->caption = caption;
	(*fbp->ptsz_inc_button.ftb->query_natural_size)(
		&fbp->ptsz_inc_button, d, w, &cw4, &ch4);
	(*fbp->ptsz_biginc_button.ftb->query_natural_size)(
		&fbp->ptsz_biginc_button, d, w, &cw5, &ch5);

	x = p->rect.x + SDLPUI_DEFAULT_CTRL_BORDER;
	y = p->rect.y + SDLPUI_DEFAULT_CTRL_BORDER;
	rowh = MAX(ch1, MAX(ch2, MAX(ch3, MAX(ch4, ch5))));
	fbp->ptsz_bigdec_button.rect.x = x;
	fbp->ptsz_bigdec_button.rect.y = y;
	if (fbp->ptsz_bigdec_button.ftb->resize) {
		(*fbp->ptsz_bigdec_button.ftb->resize)(
			&fbp->ptsz_bigdec_button, d, w, cw1, rowh);
		SDL_assert(fbp->ptsz_bigdec_button.rect.x == x
			&& fbp->ptsz_bigdec_button.rect.y == y);
	} else {
		fbp->ptsz_bigdec_button.rect.w = cw1;
		fbp->ptsz_bigdec_button.rect.h = rowh;
	}
	x += cw1;
	fbp->ptsz_dec_button.rect.x = x;
	fbp->ptsz_dec_button.rect.y = y;
	if (fbp->ptsz_dec_button.ftb->resize) {
		(*fbp->ptsz_dec_button.ftb->resize)(
			&fbp->ptsz_dec_button, d, w, cw2, rowh);
		SDL_assert(fbp->ptsz_dec_button.rect.x == x
			&& fbp->ptsz_dec_button.rect.y == y);
	} else {
		fbp->ptsz_dec_button.rect.w = cw2;
		fbp->ptsz_dec_button.rect.h = rowh;
	}
	x += cw2;
	fbp->ptsz_label.rect.x = x;
	fbp->ptsz_label.rect.y = y;
	if (fbp->ptsz_label.ftb->resize) {
		(*fbp->ptsz_label.ftb->resize)(
			&fbp->ptsz_label, d, w, cw3, rowh);
		SDL_assert(fbp->ptsz_label.rect.x == x
			&& fbp->ptsz_label.rect.y == y);
	} else {
		fbp->ptsz_label.rect.w = cw3;
		fbp->ptsz_label.rect.h = rowh;
	}
	x += cw3;
	fbp->ptsz_inc_button.rect.x = x;
	fbp->ptsz_inc_button.rect.y = y;
	if (fbp->ptsz_inc_button.ftb->resize) {
		(*fbp->ptsz_inc_button.ftb->resize)(
			&fbp->ptsz_inc_button, d, w, cw4, rowh);
		SDL_assert(fbp->ptsz_inc_button.rect.x == x
			&& fbp->ptsz_inc_button.rect.y == y);
	} else {
		fbp->ptsz_inc_button.rect.w = cw4;
		fbp->ptsz_inc_button.rect.h = rowh;
	}
	x += cw4;
	fbp->ptsz_biginc_button.rect.x = x;
	fbp->ptsz_biginc_button.rect.y = y;
	if (fbp->ptsz_biginc_button.ftb->resize) {
		(*fbp->ptsz_biginc_button.ftb->resize)(
			&fbp->ptsz_biginc_button, d, w, cw5, rowh);
		SDL_assert(fbp->ptsz_biginc_button.rect.x == x
			&& fbp->ptsz_biginc_button.rect.y == y);
	} else {
		fbp->ptsz_biginc_button.rect.w = cw5;
		fbp->ptsz_biginc_button.rect.h = rowh;
	}
}


static void query_font_browser_panel_natural_size(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	struct my_font_browser_panel *fbp;
	struct sdlpui_label *ptsz_label;
	char *caption;
	char buffer[80];
	int cw, ch, lw, lh;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;

	(*fbp->ptsz_bigdec_button.ftb->query_natural_size)(
		&fbp->ptsz_bigdec_button, d, w, &lw, &lh);
	(*fbp->ptsz_dec_button.ftb->query_natural_size)(&fbp->ptsz_dec_button,
		d, w, &cw, &ch);
	lw += cw;
	if (lh < ch) {
		lh = ch;
	}
	(*fbp->ptsz_inc_button.ftb->query_natural_size)(&fbp->ptsz_inc_button,
		d, w, &cw, &ch);
	lw += cw;
	if (lh < ch) {
		lh = ch;
	}
	(*fbp->ptsz_biginc_button.ftb->query_natural_size)(
		&fbp->ptsz_biginc_button, d, w, &cw, &ch);
	lw += cw;
	if (lh < ch) {
		lh = ch;
	}
	/*
	 * Hack:  temporarily swap out caption so can get the size with
	 * the longest possible caption without affecting what's displayed
	 */
	(void)strnfmt(buffer, sizeof(buffer), "%d pt", MAX_VECTOR_FONT_SIZE);
	SDL_assert(fbp->ptsz_label.type_code == SDLPUI_CTRL_LABEL);
	ptsz_label = (struct sdlpui_label*)fbp->ptsz_label.priv;
	caption = ptsz_label->caption;
	ptsz_label->caption = buffer;
	(*fbp->ptsz_label.ftb->query_natural_size)(&fbp->ptsz_label, d, w,
		&cw, &ch);
	ptsz_label->caption = caption;
	lw += cw;
	if (lh < ch) {
		lh = ch;
	}

	*width = FONT_BROWSER_PREVIEW_WIDTH + 2 * SDLPUI_DEFAULT_CTRL_BORDER;
	if (*width < lw) {
		*width = lw;
	}
	*height = lh + FONT_BROWSER_PREVIEW_HEIGHT
		+ 2 * SDLPUI_DEFAULT_CTRL_BORDER;
}

static Uint32 reassign_ids_font_browser_panel(struct sdlpui_panel *p,
		Uint32 start)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;

	if (start > SDL_MAX_UINT32 - 6) {
		return 0;
	}
	p->id = start;
	fbp->ptsz_bigdec_button.id = start + 1;
	fbp->ptsz_dec_button.id = start + 2;
	fbp->ptsz_label.id = start + 3;
	fbp->ptsz_inc_button.id = start + 4;
	fbp->ptsz_biginc_button.id = start + 5;
	return 6;
}

static void cleanup_font_browser_panel(struct sdlpui_panel *p)
{
	struct my_font_browser_panel *fbp;

	SDL_assert(p->type_code == MY_FONT_BROWSER_PANEL && p->priv);
	fbp = p->priv;
	p->ftb = NULL;
	p->priv = NULL;
	p->type_code = 0;

	if (fbp->selected_file) {
		SDL_free(fbp->selected_file);
	}
	if (fbp->selected_font) {
		TTF_CloseFont(fbp->selected_font);
	}
	if (fbp->ptsz_bigdec_button.ftb->cleanup) {
		(*fbp->ptsz_bigdec_button.ftb->cleanup)(
			&fbp->ptsz_bigdec_button);
	}
	if (fbp->ptsz_dec_button.ftb->cleanup) {
		(*fbp->ptsz_dec_button.ftb->cleanup)(&fbp->ptsz_dec_button);
	}
	if (fbp->ptsz_inc_button.ftb->cleanup) {
		(*fbp->ptsz_inc_button.ftb->cleanup)(&fbp->ptsz_inc_button);
	}
	if (fbp->ptsz_biginc_button.ftb->cleanup) {
		(*fbp->ptsz_biginc_button.ftb->cleanup)(
			&fbp->ptsz_biginc_button);
	}
	if (fbp->ptsz_label.ftb->cleanup) {
		(*fbp->ptsz_label.ftb->cleanup)(&fbp->ptsz_label);
	}
	SDL_free(fbp);
}

static void show_font_browser(struct subwindow *sw, struct sdlpui_window *w,
		int x, int y)
{
	static const struct sdlpui_panel_funcs font_browser_panel_funcs = {
		render_font_browser_panel,
		goto_font_browser_panel_first_control,
		goto_font_browser_panel_last_control,
		step_font_browser_panel_control,
		find_font_browser_panel_control,
		resize_font_browser_panel,
		query_font_browser_panel_natural_size,
		reassign_ids_font_browser_panel,
		cleanup_font_browser_panel
	};
	struct sdlpui_panel *font_browser_panel;
	struct my_font_browser_panel *panel_priv;
	Uint32 id;
	int list_height, dw, dh, ww, wh;

	if (w->fontd) {
		sdlpui_popup_dialog(w->fontd, w, 1);
		return;
	}
	id = sdlpui_reserve_id();
	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire panel ID in show_font_browser()");
		sdlpui_force_quit();
	}
	panel_priv = SDL_malloc(sizeof(*panel_priv));
	if (!panel_priv) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in show_font_browser()");
		sdlpui_force_quit();
	}
	panel_priv->subwindow = sw;
	panel_priv->selected_file = NULL;
	panel_priv->selected_font = NULL;
	sdlpui_create_push_button(&panel_priv->ptsz_bigdec_button, "--",
		SDLPUI_HOR_CENTER, change_browsed_font_ptsz, -10, SDL_TRUE);
	sdlpui_create_push_button(&panel_priv->ptsz_dec_button, " -",
		SDLPUI_HOR_CENTER, change_browsed_font_ptsz, -1, SDL_TRUE);
	sdlpui_create_label(&panel_priv->ptsz_label, "", SDLPUI_HOR_CENTER);
	sdlpui_create_push_button(&panel_priv->ptsz_inc_button, "+ ",
		SDLPUI_HOR_CENTER, change_browsed_font_ptsz, 1, SDL_TRUE);
	sdlpui_create_push_button(&panel_priv->ptsz_biginc_button, "++",
		SDLPUI_HOR_CENTER, change_browsed_font_ptsz, 10, SDL_TRUE);
	panel_priv->point_size = 0;
	panel_priv->min_ptsz = 0;
	panel_priv->max_ptsz = 0;
	font_browser_panel = SDL_malloc(sizeof(*font_browser_panel));
	if (!font_browser_panel) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in show_font_browser()");
		sdlpui_force_quit();
	}
	font_browser_panel->ftb = &font_browser_panel_funcs;
	font_browser_panel->recreate_textures_callback = NULL;
	font_browser_panel->priv = panel_priv;
	font_browser_panel->id = id;
	font_browser_panel->type_code = MY_FONT_BROWSER_PANEL;
	font_browser_panel->tag = 0;
	/*
	 * This is a hack and does not accurately account for what extra space,
	 * besides the list controls, is needed for the dialog.
	 */
	list_height = w->inner_rect.h / 3;
	if (list_height > 256) {
		list_height = 256;
	}
	w->fontd = my_create_file_single_dialog(w, (w->app->last_font_dir)
		? w->app->last_font_dir : ANGBAND_DIR_FONTS, ANGBAND_DIR_FONTS,
		"Fixed-width Fonts", "Directories", font_browser_panel,
		list_height, hide_font_browser, filter_font_file, NULL,
		select_browsed_font_file, NULL, dismiss_font_browser, NULL, 0);
	(*w->fontd->ftb->query_natural_size)(w->fontd, w, &dw, &dh);
	SDL_GetWindowSize(w->window, &ww, &wh);
	w->fontd->rect.x = (x + dw <= ww) ? x : MAX(0, ww - dw);
	w->fontd->rect.y = (y + dh <= wh) ? y : MAX(0, wh - dh);
	if (w->fontd->ftb->resize) {
		(*w->fontd->ftb->resize)(w->fontd, w, dw, dh);
	} else {
		w->fontd->rect.w = dw;
		w->fontd->rect.h = dh;
	}
	sdlpui_popup_dialog(w->fontd, w, 1);
}

static void hide_about(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool up)
{
	if (!up) {
		SDL_assert(w->infod && w->infod->id == d->id);
		w->infod = NULL;
	}
}

static void recreate_about_dialog_textures(struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool all)
{
	struct sdlpui_simple_info *psi;
	int i;

	if (!all) {
		return;
	}

	SDL_assert(d->type_code == SDLPUI_DIALOG_SIMPLE_INFO);
	psi = (struct sdlpui_simple_info*)d->priv;

	/* Recreate the static texture for the one image in the dialog. */
	for (i = 0; i < psi->number; ++i) {
		if (psi->labels[i].type_code == SDLPUI_CTRL_IMAGE) {
			char path[4096];
			struct sdlpui_image *pi =
				(struct sdlpui_image*)psi->labels[i].priv;

			if (pi->image) {
				SDL_DestroyTexture(pi->image);
			}
			path_build(path, sizeof(path), DEFAULT_ABOUT_ICON_DIR,
				DEFAULT_ABOUT_ICON);
			pi->image = load_image(w, path);

			sdlpui_dialog_mark_for_redraw(d, w);
			break;
		}
	}
}

static void show_about(struct sdlpui_window *window, int x, int y)
{
	if (!window->infod) {
		char path[4096];
		SDL_Texture *texture;
		const char *copyright_eol;

		window->infod = sdlpui_start_simple_info("Ok", NULL,
			recreate_about_dialog_textures, 0);
		path_build(path, sizeof(path), DEFAULT_ABOUT_ICON_DIR,
			DEFAULT_ABOUT_ICON);
		texture = load_image(window, path);
		sdlpui_simple_info_add_image(window->infod, texture,
			SDLPUI_HOR_CENTER, DEFAULT_XTRA_BORDER, 0,
			DEFAULT_XTRA_BORDER, DEFAULT_XTRA_BORDER);
		sdlpui_simple_info_add_label(window->infod, buildid,
			SDLPUI_HOR_CENTER);
		copyright_eol = SDL_strstr(copyright, "\n");
		if (copyright_eol) {
			char *line = SDL_malloc((size_t)(copyright_eol
				- copyright) + 1);

			if (line) {
				(void)SDL_strlcpy(line, copyright,
					(size_t)(copyright_eol - copyright)
					+ 1);
				sdlpui_simple_info_add_label(window->infod,
					line, SDLPUI_HOR_CENTER);
				SDL_free(line);
			}
		} else {
			sdlpui_simple_info_add_label(window->infod, copyright,
				SDLPUI_HOR_CENTER);
		}
		sdlpui_simple_info_add_label(window->infod,
			"See https://www.rephial.org", SDLPUI_HOR_CENTER);
		sdlpui_simple_info_add_label(window->infod,
			"Visit our forum at https://angband.live/forums/",
			SDLPUI_HOR_CENTER);
		window->infod->pop_callback = hide_about;
		window->infod->rect.x = x;
		window->infod->rect.y = y;
		sdlpui_complete_simple_info(window->infod, window);
	}
	sdlpui_popup_dialog(window->infod, window, SDL_TRUE);
}

static void hide_sdl_details(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool up)
{
	if (!up) {
		SDL_assert(w->detaild && w->detaild->id == d->id);
		w->detaild = NULL;
	}
}

static void show_sdl_details(struct sdlpui_window *window, int x, int y)
{
	if (!window->detaild) {
		char *label;
		int wid, hgt, wx, wy, bt, bl, bb, br;
		Uint32 flags;

		window->detaild = sdlpui_start_simple_info("Ok", NULL, NULL, 0);

		if (window->index == MAIN_WINDOW) {
			const char *driver_name;
			const SDL_version *pvr;
			SDL_version vr, vc;
			int num_displays, i;

			SDL_GetVersion(&vr);
			SDL_VERSION(&vc);
			label = format("SDL runtime: %u.%u.%u (%s)",
				vr.major, vr.minor, vr.patch,
				SDL_GetRevision());
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
			label = format("SDL compiled: %u.%u.%u (%s)",
				vc.major, vc.minor, vc.patch, SDL_REVISION);
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
			pvr = IMG_Linked_Version();
			SDL_IMAGE_VERSION(&vc);
			label = format("SDL_image version; %u.%u.%u (runtime) "
				"%u.%u.%u (compiled)",
				pvr->major, pvr->minor, pvr->patch,
				vc.major, vr.minor, vc.patch);
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
			pvr = TTF_Linked_Version();
			SDL_TTF_VERSION(&vc);
			label = format("SDL_ttf version; %u.%u.%u (runtime) "
				"%u.%u.%u (compiled)",
				pvr->major, pvr->minor, pvr->patch,
				vc.major, vr.minor, vc.patch);
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
#ifdef SOUND_SDL2
			if (is_sound_inited()) {
				pvr = Mix_Linked_Version();
				SDL_MIXER_VERSION(&vc);
				label = format("SDL_mixer version: %u.%u.%u "
					"(runtime) %u.%u.%u (compiled)",
					pvr->major, pvr->minor, pvr->patch,
					vc.major, vc.minor, vc.patch);
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
			}
#endif
			driver_name = SDL_GetCurrentVideoDriver();
			label = format("Platform and video driver: \"%s\" "
				"\"%s\"", SDL_GetPlatform(), (driver_name) ?
				driver_name : "Not initialized");
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
			num_displays = SDL_GetNumVideoDisplays();
			if (num_displays < 0) {
				label = format("No available displays: %s",
					SDL_GetError());
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
			}
			for (i = 0; i < num_displays; ++i) {
				const char *name = SDL_GetDisplayName(i);

				if (name) {
					SDL_DisplayMode mode;

					label = format("Display %d: %s:", i,
						name);
					sdlpui_simple_info_add_label(
						window->detaild, label,
						SDLPUI_HOR_LEFT);
					if (SDL_GetCurrentDisplayMode(i,
							&mode)) {
						label = format("    Mode "
							"unavailable: %s",
							SDL_GetError());
						sdlpui_simple_info_add_label(
							window->detaild, label,
							SDLPUI_HOR_LEFT);
					} else {
						label = format("    Size: %d x "
							"%d", mode.w, mode.h);
						sdlpui_simple_info_add_label(
							window->detaild, label,
							SDLPUI_HOR_LEFT);
						label = format("    Refresh "
							"rate and pixel "
							"format: %d %lu",
							mode.refresh_rate,
							(unsigned long)mode.format);
						sdlpui_simple_info_add_label(
							window->detaild, label,
							SDLPUI_HOR_LEFT);
					}
				} else {
					label = format("Display %d: no name: "
						"%s", i, SDL_GetError());
					sdlpui_simple_info_add_label(
						window->detaild, label,
						SDLPUI_HOR_LEFT);
				}
			}
		}
		label = format("Window %u:", window->index);
		sdlpui_simple_info_add_label(window->detaild, label,
			SDLPUI_HOR_LEFT);
		label = format("    Display index and ID: %d %lu",
			SDL_GetWindowDisplayIndex(window->window),
			(unsigned long)SDL_GetWindowID(window->window));
		sdlpui_simple_info_add_label(window->detaild, label,
			SDLPUI_HOR_LEFT);
		SDL_GetWindowPosition(window->window, &wx, &wy);
		SDL_GetWindowSize(window->window, &wid, &hgt);
		label = format("    Geometry: (%d, %d) %d x %d", wx, wy, wid,
			hgt);
		sdlpui_simple_info_add_label(window->detaild, label,
			SDLPUI_HOR_LEFT);
		SDL_GetWindowBordersSize(window->window, &bt, &bl, &bb, &br);
		label = format("    Border sizes: %d %d %d %d", bt, bl, bb, br);
		sdlpui_simple_info_add_label(window->detaild, label,
			SDLPUI_HOR_LEFT);
		flags = SDL_GetWindowFlags(window->window);
		label = format("    Flags:%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s",
			((flags & SDL_WINDOW_FULLSCREEN)
			&& (flags & SDL_WINDOW_FULLSCREEN_DESKTOP)
			!= SDL_WINDOW_FULLSCREEN_DESKTOP) ? " FULLSCREEN" : "",
			(flags & SDL_WINDOW_OPENGL) ? " OPENGL" : "",
			(flags & SDL_WINDOW_SHOWN) ? " SHOWN" : "",
			(flags & SDL_WINDOW_HIDDEN) ? " HIDDEN" : "",
			(flags & SDL_WINDOW_BORDERLESS) ?  " BORDERLESS" : "",
			(flags & SDL_WINDOW_RESIZABLE) ? " RESIZABLE" : "",
			(flags & SDL_WINDOW_MINIMIZED) ? " MINIMIZED" : "",
			(flags & SDL_WINDOW_MAXIMIZED) ? " MAXIMIZED" : "",
			((flags & SDL_WINDOW_FULLSCREEN_DESKTOP)
			== SDL_WINDOW_FULLSCREEN_DESKTOP)
			? " FULLSCREEN_DESKTOP" : "",
			(flags & SDL_WINDOW_FOREIGN) ? " FOREIGN" : "",
			(flags & SDL_WINDOW_ALLOW_HIGHDPI)
			? " ALLOW_HIGHDPI" : "",
			(flags & SDL_WINDOW_ALWAYS_ON_TOP)
			? "ALWAYS_ON_TOP" : "",
			(flags & SDL_WINDOW_SKIP_TASKBAR)
			? " SKIP_TASKBAR" : "",
			(flags & SDL_WINDOW_UTILITY) ? " UTILITY" : "",
			(flags & SDL_WINDOW_POPUP_MENU) ? " POPUP_MENU" : "",
			(flags & SDL_WINDOW_VULKAN) ? " VULKAN" : "",
			(flags & SDL_WINDOW_METAL) ? " METAL" : "");
		sdlpui_simple_info_add_label(window->detaild, label,
			SDLPUI_HOR_LEFT);
		if (window->renderer) {
			SDL_RendererInfo r_info;

			if (SDL_GetRendererInfo(window->renderer, &r_info)) {
				label = format("    Renderer: No details "
					"available: %s", SDL_GetError());
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
			} else {
				label = format("    Renderer: %s", r_info.name);
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
				if (SDL_GetRendererOutputSize(window->renderer,
						&wid, &hgt)) {
					label = format("        Output size: "
						"%s", SDL_GetError());
				} else {
					label = format("        Output size: "
						"%d x %d", wid, hgt);
				}
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
				label = format("        Maximum texture size: "
					"%d x %d", r_info.max_texture_width,
					r_info.max_texture_height);
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
				label = format("        Flags:%s%s%s%s",
					(r_info.flags & SDL_RENDERER_SOFTWARE)
					? " SOFTWARE" : "",
					(r_info.flags & SDL_RENDERER_ACCELERATED)
					? " ACCELERATED" : "",
					(r_info.flags & SDL_RENDERER_PRESENTVSYNC)
					? " PRESENTVSYNC" : "",
					(r_info.flags & SDL_RENDERER_TARGETTEXTURE)
					? " TARGETTEXTURE" : "");
				sdlpui_simple_info_add_label(window->detaild,
					label, SDLPUI_HOR_LEFT);
			}
		}
#ifdef SOUND_SDL2
		if (window->index == MAIN_WINDOW && is_sound_inited()) {
			const char *driver_name;
			int freq, n_chan;
			Uint16 fmt;

			driver_name = SDL_GetCurrentAudioDriver();
			label = format("Audio driver: %s", (driver_name)
				? driver_name : "Not initialized");
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
			if (Mix_QuerySpec(&freq, &fmt, &n_chan)) {
				label = format("Mixer channels, frequency, and "
					"format: %d %d %lu", n_chan, freq,
					(unsigned long)fmt);
			} else {
				label = format("Mixer channels, frequency, and "
					"format: %s", SDL_GetError());
			}
			sdlpui_simple_info_add_label(window->detaild, label,
				SDLPUI_HOR_LEFT);
		}
#endif
		window->detaild->pop_callback = hide_sdl_details;
		window->detaild->rect.x = x;
		window->detaild->rect.y = y;
		sdlpui_complete_simple_info(window->detaild, window);
	}
	sdlpui_popup_dialog(window->detaild, window, SDL_TRUE);
}

static void signal_move_state(struct sdlpui_window *window)
{
	bool was_active = window->move_state.active;

	SDL_assert(!window->size_state.active);
	window->alpha = was_active ? DEFAULT_ALPHA_FULL : DEFAULT_ALPHA_LOW;
	if (was_active) {
		window->move_state.active = false;
		window->move_state.moving = false;
		window->move_state.subwindow = NULL;
		set_subwindows_alpha(window, window->alpha);
	} else {
		window->move_state.active = true;
	}
	if (window->move_button) {
		if (sdlpui_set_values(window->move_button,
				window->status_bar, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, (window->move_state.active) ? SDL_TRUE : SDL_FALSE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}

	SDL_SetWindowGrab(window->window, was_active ? SDL_FALSE : SDL_TRUE);
}

static void signal_size_state(struct sdlpui_window *window)
{
	bool was_active = window->size_state.active;

	SDL_assert(!window->move_state.active);
	window->alpha = was_active ? DEFAULT_ALPHA_FULL : DEFAULT_ALPHA_LOW;
	if (was_active) {
		window->size_state.active = false;
		window->size_state.sizing = false;
		if (window->size_state.subwindow != NULL) {
			memset(&window->size_state.subwindow->sizing_rect, 0,
				sizeof(window->size_state.subwindow->sizing_rect));
			window->size_state.subwindow = NULL;
		}
		set_subwindows_alpha(window, window->alpha);
	} else {
		window->size_state.active = true;
	}
	if (window->size_button) {
		if (sdlpui_set_values(window->size_button,
				window->status_bar, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, (window->size_state.active) ? SDL_TRUE : SDL_FALSE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}

	SDL_SetWindowGrab(window->window, was_active ? SDL_FALSE : SDL_TRUE);
}

static void handle_button_movesize(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	if (sdlpui_get_tag(ctrl) == 0) {
		if (window->size_state.active) {
			/* toggle size button */
			signal_size_state(window);
		}
		signal_move_state(window);
	} else {
		if (window->move_state.active) {
			/* toggle move button */
			signal_move_state(window);
		}
		signal_size_state(window);
	}
}

static void handle_menu_shortcuts(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int x = dlg->rect.x + ctrl->rect.x, y = dlg->rect.y + ctrl->rect.y;

	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	show_shortcut_editor(window, x, y);
}

static void handle_menu_window(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl);
	struct sdlpui_window *other;

	(void)hint;
	SDL_assert(tag >= 0);
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	other = get_window_direct(window->app, (unsigned int)tag);
	if (other == NULL) {
		other = get_new_window(window->app, (unsigned int)tag);
		SDL_assert(other != NULL);
		wipe_window_aux_config(other);
		start_window(other);
	} else {
		/* Previous versions didn't close.  Is that better? */
		handle_window_closed(window->app, other);
	}
}

static struct sdlpui_dialog *handle_menu_windows(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(
		dlg, ctrl, MAX_WINDOWS, SDL_TRUE, SDL_FALSE, NULL, NULL, 0);
	unsigned int i;

	for (i = 1; i < MAX_WINDOWS; ++i) {
		struct sdlpui_control *c = sdlpui_get_simple_menu_next_unused(
			result, SDLPUI_MFLG_NONE);

		sdlpui_create_menu_toggle(c, format("Window-%u", i),
			SDLPUI_HOR_LEFT, handle_menu_window, i, SDL_FALSE,
			get_window_direct(window->app, i) != NULL);
	}
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static bool toggle_fullscreen(struct sdlpui_window *window)
{
	bool was_fullscreen = (window->flags & SDL_WINDOW_FULLSCREEN_DESKTOP);
	SDL_Rect tmp_rect;
	size_t i;

	SDL_GetWindowSize(window->window, &tmp_rect.w, &tmp_rect.h);
	SDL_GetWindowPosition(window->window, &tmp_rect.x, &tmp_rect.y);

	if (SDL_SetWindowFullscreen(window->window, (was_fullscreen) ?
			0 : SDL_WINDOW_FULLSCREEN_DESKTOP)) {
		return false;
	}

	/* Succeeded.  Swap cached sizes. */
	window->full_rect = window->stored_rect;
	window->stored_rect = tmp_rect;
	for (i = 0; i < N_ELEMENTS(window->subwindows); ++i) {
		struct subwindow *subwindow = window->subwindows[i];

		if (subwindow != NULL) {
			tmp_rect = subwindow->stored_rect;
			subwindow->stored_rect = subwindow->full_rect;
			subwindow->full_rect = tmp_rect;
			if (!subwindow->full_rect.w
					|| !subwindow->full_rect.h) {
				/*
				 * Nothing configured so far for this mode, so
				 * use the configuration from the other mode.
				 */
				subwindow->full_rect = subwindow->stored_rect;
			} else if (subwindow->full_rect.w
					!= subwindow->stored_rect.w
					|| subwindow->full_rect.h
					!= subwindow->stored_rect.h) {
				subwindow->sizing_rect = subwindow->full_rect;
				resize_subwindow(subwindow);
			}
		}
	}
	if (was_fullscreen) {
		int minw, minh;

		get_minimum_window_size(window, &minw, &minh);
		SDL_SetWindowMinimumSize(window->window, minw, minh);
		/*
		 * If there is a previously configured size, use it.
		 * Otherwise, rely on SDL's default behavior.
		 */
		if (window->full_rect.w && window->full_rect.h) {
			SDL_SetWindowSize(window->window, window->full_rect.w,
				window->full_rect.h);
			resize_window(window, window->full_rect.w,
				window->full_rect.h);
			SDL_SetWindowPosition(window->window,
				window->full_rect.x, window->full_rect.y);
		}
	}
	window->flags = SDL_GetWindowFlags(window->window);
	return true;
}

static void handle_menu_fullscreen(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	if (!toggle_fullscreen(window)) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,
			"Fullscreen failure",
			format("Could not change fullscreen setting:\n%s",
			SDL_GetError()), window->window);
	}
}

static void handle_menu_kp_mod(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	window->app->kp_as_mod = !window->app->kp_as_mod;
}

static void handle_menu_about(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int x = dlg->rect.x + ctrl->rect.x, y = dlg->rect.y + ctrl->rect.y;

	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	show_about(window, x, y);
}

static void handle_menu_sdl_details(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int x = dlg->rect.x + ctrl->rect.x, y = dlg->rect.y + ctrl->rect.y;

	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	show_sdl_details(window, x, y);
}

static void handle_menu_quit(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	(void)sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE,
		SDL_FALSE);
	terms_disconnecting = 1;
}

static void handle_menu_tile_set(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int new_id = sdlpui_get_tag(ctrl);

	if (new_id == current_graphics_mode->grafID) {
		/*
		 * There's no change from the current graphics mode.
		 * Leave that button toggled on.
		 */
		if (sdlpui_set_values(ctrl, dlg, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, SDL_TRUE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(hint, SDL_FALSE);
		sdlpui_end_focus_transaction();
	} else {
		/* Change the graphics mode.  Toggle off the old mode. */
		int old_id = current_graphics_mode->grafID;
		graphics_mode *mode = get_graphics_mode(new_id);
		struct sdlpui_simple_menu *sm;
		int i;

		SDL_assert(mode);
		SDL_assert(dlg->type_code == SDLPUI_DIALOG_SIMPLE_MENU);
		sm = (struct sdlpui_simple_menu*)dlg->priv;
		for (i = 0; i < sm->number; ++i) {
			if (sdlpui_get_tag(sm->controls + i) != old_id) {
				continue;
			}
			if (sdlpui_set_values(sm->controls + i,
					dlg, window, SDL_FALSE,
					SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_VALUE, SDL_FALSE,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
			break;
		}
		reload_all_graphics(window->app, mode);
		refresh_angband_terms(window->app);
	}
}

static void handle_menu_tile_size(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int dim;

	(void)hint;
	if (sdlpui_get_values(ctrl, dlg, window,
			SDLPUI_VC_VALUE, &dim,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	}
	if (sdlpui_get_tag(ctrl)) {
		tile_height = dim;
	} else {
		tile_width = dim;
	}
	refresh_angband_terms(window->app);
}

static struct sdlpui_dialog *handle_menu_tile_sizes(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	/*
	 * Disable the menu entries to change the tile multipliers if not
	 * using tiles or if not at a command prompt in game (the latter
	 * avoids multiplier changes causing blank screens in in-game menus
	 * or display artifacts when the in-game menu is dismissed sometime
	 * after the multiplier change).
	 */
	SDL_bool disabled = ((window->graphics.id == GRAPHICS_NONE
		|| !character_generated || !inkey_flag)) ? SDL_TRUE : SDL_FALSE;
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(dlg, ctrl, 2,
		SDL_TRUE, SDL_FALSE, NULL, NULL, 0);
	struct sdlpui_control *c;

	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_ranged_int(c, "- Tile width  %d +",
		SDLPUI_HOR_LEFT, handle_menu_tile_size, 0, disabled,
		tile_width, MIN_TILE_WIDTH, MAX_TILE_WIDTH);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_ranged_int(c, "- Tile height %d +",
		SDLPUI_HOR_LEFT, handle_menu_tile_size, 1, disabled,
		tile_height, MIN_TILE_HEIGHT, MAX_TILE_HEIGHT);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static struct sdlpui_dialog *handle_menu_tile_sets(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	/*
	 * Only allow changes to the graphics mode when at a command prompt
	 * in game.  Could also allow while at the splash screen, but that
	 * isn't possible to test for with character_generated and
	 * character_dungeon.  In other situations, the saved screens for
	 * overlayed menus could have tile references that become outdated
	 * when the graphics mode is changed.
	 */
	SDL_bool disabled = (!character_generated || !inkey_flag)
		? SDL_TRUE : SDL_FALSE;
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(dlg, ctrl,
		0, SDL_TRUE, SDL_FALSE, NULL, NULL, 0);
	graphics_mode *mode = graphics_modes;

	while (mode) {
		struct sdlpui_control *c = sdlpui_get_simple_menu_next_unused(
			result, SDLPUI_MFLG_NONE);

		sdlpui_create_menu_toggle(c, mode->menuname, SDLPUI_HOR_LEFT,
			handle_menu_tile_set, mode->grafID, disabled,
			current_graphics_mode->grafID == mode->grafID);
		mode = mode->pNext;
	}
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static struct sdlpui_dialog *handle_menu_tiles(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(dlg, ctrl, 2,
		SDL_TRUE, SDL_FALSE, NULL, NULL, 0);
	struct sdlpui_control *c;

	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Set", SDLPUI_HOR_LEFT,
		handle_menu_tile_sets, SDLPUI_CHILD_MENU_RIGHT, 0, SDL_FALSE);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Size", SDLPUI_HOR_LEFT,
		handle_menu_tile_sizes, SDLPUI_CHILD_MENU_RIGHT, 0, SDL_FALSE);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static void handle_menu_pw(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl), subw_idx, flag_idx, is_on;
	uint32_t *new_flags;

	(void)hint;
	SDL_assert(tag >= 0);
	subw_idx = tag / (int)N_ELEMENTS(window_flag_desc);
	SDL_assert(subw_idx >= 0 && subw_idx != MAIN_SUBWINDOW
		&& subw_idx < (int)N_ELEMENTS(window_flag));
	flag_idx = tag % (int)N_ELEMENTS(window_flag_desc);
	new_flags = mem_alloc(N_ELEMENTS(window_flag) * sizeof(*new_flags));
	memcpy(new_flags, window_flag, N_ELEMENTS(window_flag)
		* sizeof(*new_flags));
	if (sdlpui_get_values(ctrl, dlg, window,
			SDLPUI_VC_VALUE, &is_on,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	} else if (is_on) {
		new_flags[subw_idx] |= (uint32_t)1 << flag_idx;
	} else {
		new_flags[subw_idx] &= ~((uint32_t)1 << flag_idx);
	}
	subwindows_set_flags(new_flags, N_ELEMENTS(window_flag));
	mem_free(new_flags);
	refresh_angband_terms(window->app);
}

static void handle_menu_font_name(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl), index, old_index, size;
	struct subwindow *subwindow;
	const struct font_info *font_info;
	bool disabled;

	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window,
		(unsigned int)(tag % MAX_SUBWINDOWS), false);
	SDL_assert(subwindow);
	index = tag / MAX_SUBWINDOWS;
	old_index = subwindow->font->info->index;

	if (old_index == index || (index == window->app->font_count
			&& old_index == -1)) {
		/*
		 * Already selected; pushing the button doesn't toggle it off.
		 */
		if (sdlpui_set_values(ctrl, dlg, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, SDL_TRUE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(hint, SDL_FALSE);
		sdlpui_end_focus_transaction();
		return;
	}

	if (index == window->app->font_count) {
		SDL_assert(subwindow->custom_info);
		font_info = subwindow->custom_info;
	} else {
		SDL_assert(index >= 0 && index < window->app->font_count);
		font_info = &window->app->fonts[index];
	}
	if (font_info->type == FONT_TYPE_RASTER) {
		size = 0;
		disabled = false;
	} else {
		/*
		 * If the previous font was a vector font, try to use its size
		 * as the size for the new font; otherwise, try to use the
		 * default size.
		 */
		int min_size, max_size;

		size = (subwindow->font->info->type == FONT_TYPE_VECTOR) ?
			subwindow->font->size : DEFAULT_VECTOR_FONT_SIZE;
		calculate_subwindow_font_size_bounds(subwindow, font_info,
			&min_size, &max_size);
		if (min_size != max_size) {
			size = MIN(MAX(size, min_size), max_size);
			disabled = false;
		} else {
			disabled = true;
		}
	}

	if (!disabled && reload_font(subwindow, font_info, size)) {
		/* Set the previous selected font in the menu to off. */
		int target_tag = (int)subwindow->index + MAX_SUBWINDOWS
			* ((old_index == -1)
			? window->app->font_count : old_index);
		bool searching = true;
		int minw, minh;

		while (searching) {
			struct sdlpui_simple_menu *sm;
			struct sdlpui_control *pc;
			int i;

			SDL_assert(dlg->type_code == SDLPUI_DIALOG_SIMPLE_MENU);
			sm = (struct sdlpui_simple_menu*)dlg->priv;
			for (i = 0; i < sm->number; ++i) {
				if (sdlpui_get_tag(sm->controls + i)
						== target_tag) {
					if (sdlpui_set_values(
							sm->controls + i,
							dlg, window, SDL_FALSE,
							SDLPUI_ACTION_HINT_NONE,
							SDLPUI_VC_VALUE, SDL_FALSE,
							SDLPUI_VC_NULL)) {
						SDL_assert(0);
					}
					searching = false;
					break;
				}
			}

			pc = sdlpui_get_dialog_parent_ctrl(dlg);
			if (pc) {
				struct sdlpui_menu_button *mbp;

				SDL_assert(pc->type_code
					== SDLPUI_CTRL_MENU_BUTTON);
				mbp = pc->priv;
				if (streq(mbp->caption, "More")) {
					dlg = sdlpui_get_dialog_parent(dlg);
					SDL_assert(dlg);
				} else {
					searching = false;
				}
			} else {
				searching = false;
			}
		}

		/*
		 * With a font change, the minimum window size can be different.
		 */
		get_minimum_window_size(window, &minw, &minh);
		SDL_SetWindowMinimumSize(window->window, minw, minh);
	} else {
		/*
		 * Subwindow cannot be resized to accommodate the font so
		 * disable it.
		 */
		sdlpui_set_disabled(ctrl, dlg, window, 1);
		if (sdlpui_set_values(ctrl, dlg, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, SDL_FALSE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}
}

static void handle_menu_font_browser(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int x = dlg->rect.x + ctrl->rect.x, y = dlg->rect.y + ctrl->rect.y;
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;

	(void)hint;
	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	sdlpui_popdown_dialog(dlg, window, SDL_TRUE, SDL_FALSE, SDL_FALSE);
	show_font_browser(subwindow, window, x, y);
}

static void handle_menu_font_size(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl), size;
	struct subwindow *subwindow;

	(void)hint;
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow && subwindow->font);
	if (sdlpui_get_values(ctrl, dlg, window,
			SDLPUI_VC_VALUE, &size,
			SDLPUI_VC_NULL) != 1) {
		SDL_assert(0);
	}
	if (reload_font(subwindow, subwindow->font->info, size)) {
		int minw, minh;

		/* A change to the font can change the minimum window size. */
		get_minimum_window_size(window, &minw, &minh);
		SDL_SetWindowMinimumSize(window->window, minw, minh);
	} else {
		/*
		 * The range of sizes was limited in handle_menu_font_sizes(),
		 * so the call to reload_font() should have worked.
		 */
		quit_fmt("cannot reload font '%s'",
			subwindow->font->info->name);
	}
}

static struct sdlpui_dialog *handle_menu_font_sizes(
		struct sdlpui_control *ctrl, struct sdlpui_dialog *dlg,
		struct sdlpui_window *window, int ul_x_win, int ul_y_win)
{
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;
	bool is_vector_font;
	struct sdlpui_dialog *result;
	struct sdlpui_control *c;

	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow);
	is_vector_font = subwindow->font->info->type == FONT_TYPE_VECTOR;
	calculate_subwindow_font_size_bounds(subwindow, NULL,
		&subwindow->min_font_size, &subwindow->max_font_size);
	SDL_assert(subwindow);
	result = sdlpui_start_simple_menu(dlg, ctrl, 2, SDL_TRUE, SDL_FALSE,
		NULL, NULL, 0);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_ranged_int(c, "- %2d points +", SDLPUI_HOR_LEFT,
		handle_menu_font_size, tag, !is_vector_font
		|| subwindow->min_font_size >= subwindow->max_font_size,
		subwindow->font->size, subwindow->min_font_size,
		(subwindow->min_font_size < subwindow->max_font_size) ?
		subwindow->max_font_size - 1 : subwindow->min_font_size);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static void handle_font_names_pop(struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool up)
{
	if (!up) {
		struct subwindow *subwindow;

		SDL_assert(d->tag >= 0);
		subwindow = get_subwindow_by_index(w,
			(unsigned int)d->tag, false);
		SDL_assert(subwindow && subwindow->custom_info);
		free_font_info(subwindow->custom_info);
		mem_free(subwindow->custom_info);
		subwindow->custom_info = NULL;
	}
}

static struct sdlpui_dialog *handle_menu_font_names(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	int tag = sdlpui_get_tag(ctrl);
	SDL_Renderer *renderer = sdlpui_get_renderer(window);
	struct subwindow *subwindow;
	struct sdlpui_dialog *result;
	struct sdlpui_control *c;
	bool more_nesting = false;
	int win_w, win_h, start, count, extra_count, i;

	SDL_GetRendererOutputSize(renderer, &win_w, &win_h);
	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window,
		(unsigned int)(tag % MAX_SUBWINDOWS), false);
	SDL_assert(subwindow);
	start = tag / MAX_SUBWINDOWS;
	SDL_assert(start <= window->app->font_count);
	/*
	 * Figure out how many entries can fit.  Use the size of the parent
	 * control as a proxy for the size of the individual menu elements.
	 */
	SDL_assert(ctrl->rect.h > 0);
	count = (win_h - ul_y_win) / ctrl->rect.h;
	/* Always add an entry to open a file browser to select a font file. */
	extra_count = 1;
	/*
	 * If currently using a font that is not preset, add an entry for it.
	 * Also need to make a copy of that font's information so it is
	 * possible to toggle back and forth between a preset font and the
	 * current one.
	 */
	if (subwindow->custom_info) {
		if (start) {
			/*
			 * This is a nested call and a font that is not
			 * preset was detected earlier.
			 */
			++extra_count;
		} else {
			free_font_info(subwindow->custom_info);
			mem_free(subwindow->custom_info);
			subwindow->custom_info = NULL;
		}
	} else if (subwindow->font->info->index == -1) {
		SDL_assert(!start);
		++extra_count;
		subwindow->custom_info =
			mem_alloc(sizeof(*subwindow->custom_info));
		subwindow->custom_info->name =
			string_make(subwindow->font->info->name);
		subwindow->custom_info->index = subwindow->font->info->index;
		subwindow->custom_info->type = subwindow->font->info->type;
	}
	if (count < window->app->font_count + extra_count - start
			&& count > 2
			&& win_w - ul_x_win >= (ctrl->rect.w + 1) / 2) {
		--count;
		more_nesting = true;
	} else if (count > window->app->font_count + extra_count - start) {
		count = window->app->font_count + extra_count - start;
	}
	result = sdlpui_start_simple_menu(dlg, ctrl,
		count + ((more_nesting) ? 1 : 0), SDL_TRUE, SDL_FALSE,
		(!start && subwindow->custom_info)
		? handle_font_names_pop : NULL, NULL, (int)subwindow->index);
	if (more_nesting) {
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, "More", SDLPUI_HOR_LEFT,
			handle_menu_font_names, SDLPUI_CHILD_MENU_RIGHT,
			(int)subwindow->index + MAX_SUBWINDOWS
			* (start + count), SDL_FALSE);
	}
	for (i = start; i < start + count; ++i) {
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		if (i < window->app->font_count) {
			/*
			 * Optimistically assume that this font is usable for
			 * this subwindow.
			 */
			sdlpui_create_menu_toggle(c, window->app->fonts[i].name,
				SDLPUI_HOR_LEFT, handle_menu_font_name,
				(int)subwindow->index + MAX_SUBWINDOWS * i,
				SDL_FALSE, subwindow->font->info->index == i);
		} else if (i == window->app->font_count
				&& subwindow->custom_info) {
			char caption[50];

			SDL_assert(extra_count == 2);
			/* Add the entry for the current custom font. */
			my_strcpy(caption, subwindow->font->info->name
				+ path_filename_index(subwindow->font->info->name),
				sizeof(caption));
			sdlpui_create_menu_toggle(c, caption,
				SDLPUI_HOR_LEFT, handle_menu_font_name,
				(int)subwindow->index + MAX_SUBWINDOWS
				* window->app->font_count, SDL_FALSE,
				subwindow->font->info->index == -1);
		} else {
			SDL_assert(extra_count > 0);
			/* Add the entry for selecting a custom font file. */
			sdlpui_create_menu_button(c, "Other ...",
				SDLPUI_HOR_LEFT, handle_menu_font_browser,
				(int)subwindow->index, SDL_FALSE);
		}
	}
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static struct sdlpui_dialog *handle_menu_purpose(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	int i = 0, subw_idx = sdlpui_get_tag(ctrl);
	struct sdlpui_dialog *result;

	SDL_assert(subw_idx >= 0 && subw_idx != MAIN_SUBWINDOW);
	result = sdlpui_start_simple_menu(dlg, ctrl,
		(int)N_ELEMENTS(window_flag_desc), SDL_TRUE, SDL_FALSE, NULL,
		NULL, 0);
	while (i < (int)N_ELEMENTS(window_flag_desc)) {
		if (window_flag_desc[i]) {
			struct sdlpui_control *c =
				sdlpui_get_simple_menu_next_unused(result,
				SDLPUI_MFLG_NONE);

			sdlpui_create_menu_toggle(c, window_flag_desc[i],
				SDLPUI_HOR_LEFT, handle_menu_pw, subw_idx *
				(int)N_ELEMENTS(window_flag_desc) + i,
				SDL_FALSE,
				window_flag[subw_idx] & ((uint32_t)1 << i));
		}
		++i;
	}
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static struct sdlpui_dialog *handle_menu_font(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	int tag = sdlpui_get_tag(ctrl);
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(dlg, ctrl, 2,
		SDL_TRUE, SDL_FALSE, NULL, NULL, 0);
	struct sdlpui_control *c;

	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Name", SDLPUI_HOR_LEFT,
		handle_menu_font_names, SDLPUI_CHILD_MENU_RIGHT, tag,
		SDL_FALSE);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Size", SDLPUI_HOR_LEFT,
		handle_menu_font_sizes, SDLPUI_CHILD_MENU_RIGHT, tag,
		SDL_FALSE);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static void handle_menu_borders(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;

	(void)hint;
	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow);
	subwindow->borders.visible = !subwindow->borders.visible;
	render_borders(subwindow);
}

static void handle_menu_subwindow_alpha(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;
	struct sdlpui_simple_menu *sm;
	int new_alpha, i;

	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag / 101,
		false);
	SDL_assert(subwindow);
	new_alpha = ALPHA_PERCENT((tag % 101));
	if (is_close_to(new_alpha, subwindow->color.a,
			DEFAULT_ALPHA_STEP / 2)) {
		/*
		 * Already selected; pushing the button doesn't toggle it off.
		 */
		if (sdlpui_set_values(ctrl, dlg, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, SDL_TRUE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(hint, SDL_FALSE);
		sdlpui_end_focus_transaction();
		return;
	}
	/* Toggle off the previous setting. */
	SDL_assert(dlg->type_code == SDLPUI_DIALOG_SIMPLE_MENU);
	sm = (struct sdlpui_simple_menu*)dlg->priv;
	for (i = 0; i < sm->number; ++i) {
		int alpha =
			ALPHA_PERCENT((sdlpui_get_tag(sm->controls + i) % 101));

		if (is_close_to(alpha, subwindow->color.a,
				DEFAULT_ALPHA_STEP / 2)) {
			if (sdlpui_set_values(sm->controls + i,
					dlg, window, SDL_FALSE,
					SDLPUI_ACTION_HINT_NONE,
					SDLPUI_VC_VALUE, SDL_FALSE,
					SDLPUI_VC_NULL)) {
				SDL_assert(0);
			}
			break;
		}
	}
	/* Change to the new setting. */
	subwindow->color.a = new_alpha;
	render_clear(subwindow->window, subwindow->texture, &subwindow->color);
	render_borders(subwindow);
	refresh_angband_terms(subwindow->app);
}

static struct sdlpui_dialog *handle_menu_alpha(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	int tag = sdlpui_get_tag(ctrl), nstep, i;
	struct subwindow *subwindow;
	struct sdlpui_dialog *result;

	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow);
	nstep = 1 + ((100 - DEFAULT_ALPHA_LOWEST + (DEFAULT_ALPHA_STEP - 1))
		/ DEFAULT_ALPHA_STEP);
	result = sdlpui_start_simple_menu(dlg, ctrl, nstep, SDL_TRUE, SDL_FALSE,
		NULL, NULL, 0);
	for (i = 0; i < nstep; ++i) {
		int alpha_pct = MIN(100,
			DEFAULT_ALPHA_LOWEST + i * DEFAULT_ALPHA_STEP);
		int alpha = ALPHA_PERCENT(alpha_pct);
		struct sdlpui_control *c = sdlpui_get_simple_menu_next_unused(
			result, SDLPUI_MFLG_NONE);

		sdlpui_create_menu_toggle(c, format(" %3d%% ", alpha_pct),
			SDLPUI_HOR_LEFT, handle_menu_subwindow_alpha,
			101 * tag + alpha_pct, SDL_FALSE,
			(is_close_to(alpha, subwindow->color.a,
			DEFAULT_ALPHA_STEP / 2)) ? SDL_TRUE : SDL_FALSE);
	}
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static void handle_menu_top(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;

	(void)hint;
	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow);
	subwindow->always_top = !subwindow->always_top;
	sort_to_top(subwindow->window);
}

static void handle_menu_term_pop(struct sdlpui_dialog *dlg,
		struct sdlpui_window *window, SDL_bool up)
{
	struct subwindow *subwindow = get_subwindow_by_index(window,
		(unsigned int)dlg->tag, false);

	/*
	 * When the menu is visible, signal that the subwindow should have a
	 * pronounced border so it is easy to see where the changes will be
	 * made.
	 */
	window->outlined_subwindow = (up) ? subwindow->index : (unsigned)-1;
}

static struct sdlpui_dialog *handle_menu_terms(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	int tag = sdlpui_get_tag(ctrl);
	struct subwindow *subwindow;
	struct sdlpui_dialog *result;
	struct sdlpui_control *c;

	SDL_assert(tag >= 0);
	subwindow = get_subwindow_by_index(window, (unsigned int)tag, false);
	SDL_assert(subwindow);
	result = sdlpui_start_simple_menu(dlg, ctrl,
		(subwindow->index == MAIN_SUBWINDOW) ? 4 : 5, SDL_TRUE,
		SDL_FALSE, handle_menu_term_pop, NULL, tag);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Font", SDLPUI_HOR_LEFT,
		handle_menu_font, SDLPUI_CHILD_MENU_RIGHT, tag, SDL_FALSE);
	if (subwindow->index == MAIN_SUBWINDOW) {
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, "Tiles", SDLPUI_HOR_LEFT,
			handle_menu_tiles, SDLPUI_CHILD_MENU_RIGHT, 0,
			SDL_FALSE);
	} else {
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, "Purpose", SDLPUI_HOR_LEFT,
			handle_menu_purpose, SDLPUI_CHILD_MENU_RIGHT, tag,
			SDL_FALSE);
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, "Alpha", SDLPUI_HOR_LEFT,
			handle_menu_alpha, SDLPUI_CHILD_MENU_RIGHT, tag,
			SDL_FALSE);
	}
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_toggle(c, "Borders", SDLPUI_HOR_LEFT,
		handle_menu_borders, tag, SDL_FALSE,
		subwindow->borders.visible);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_toggle(c, "Top", SDLPUI_HOR_LEFT,
		handle_menu_top, tag, SDL_FALSE, subwindow->always_top);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static struct sdlpui_dialog *handle_menu_button(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *parent, struct sdlpui_window *window,
		int ul_x_win, int ul_y_win)
{
	struct sdlpui_dialog *result = sdlpui_start_simple_menu(
		parent, ctrl, 3 + (int)N_ELEMENTS(angband_term_name)
		+ ((window->index == MAIN_WINDOW) ? 2 : 0), SDL_TRUE, SDL_FALSE,
		NULL, NULL, 0);
	unsigned int i;
	struct sdlpui_control *c;

	for (i = 0; i < (unsigned int)N_ELEMENTS(angband_term_name); ++i) {
		struct subwindow *subwindow =
			get_subwindow_by_index(window, i, true);

		if (!subwindow) {
			continue;
		}
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, angband_term_name[i],
			SDLPUI_HOR_LEFT, handle_menu_terms,
			SDLPUI_CHILD_MENU_RIGHT, (int)i, SDL_FALSE);
	}
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_toggle(c, "Fullscreen", SDLPUI_HOR_LEFT,
		handle_menu_fullscreen, 0, SDL_FALSE,
		window->flags & SDL_WINDOW_FULLSCREEN_DESKTOP);
	if (window->index == MAIN_WINDOW) {
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_menu_toggle(c, "Send Keypad Modifier",
			SDLPUI_HOR_LEFT, handle_menu_kp_mod, 0, SDL_FALSE,
			window->app->kp_as_mod);
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_menu_button(c, "Menu Shortcuts...",
			SDLPUI_HOR_LEFT, handle_menu_shortcuts, 0, SDL_FALSE);
		c = sdlpui_get_simple_menu_next_unused(result,
			SDLPUI_MFLG_NONE);
		sdlpui_create_submenu_button(c, "Windows", SDLPUI_HOR_LEFT,
			handle_menu_windows, SDLPUI_CHILD_MENU_RIGHT, 0,
			SDL_FALSE);
	}
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_button(c, "About...", SDLPUI_HOR_LEFT,
		handle_menu_about, 0, SDL_FALSE);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_button(c, "SDL Details...", SDLPUI_HOR_LEFT,
		handle_menu_sdl_details, 0, SDL_FALSE);
	c = sdlpui_get_simple_menu_next_unused(result, SDLPUI_MFLG_NONE);
	sdlpui_create_menu_button(c, "Quit", SDLPUI_HOR_LEFT,
		handle_menu_quit, 0, SDL_FALSE);
	result->rect.x = ul_x_win;
	result->rect.y = ul_y_win;
	sdlpui_complete_simple_menu(result, window);

	return result;
}

static bool is_close_to(int a, int b, unsigned range)
{
	if (a > 0 && b > 0) {
		return (unsigned) ABS(a - b) < range;
	} else if (a < 0 && b < 0) {
		return (unsigned) ABS(ABS(a) - ABS(b)) < range;
	} else {
		return (unsigned) (ABS(a) + ABS(b)) < range;
	}
}

static bool is_point_in_rect(int x, int y, const SDL_Rect *rect)
{
	return x >= rect->x && x < rect->x + rect->w
		&& y >= rect->y && y < rect->y + rect->h;
}

static bool is_rect_in_rect(const SDL_Rect *small, const SDL_Rect *big)
{
	return small->x >= big->x
		&& small->x + small->w <= big->x + big->w
		&& small->y >= big->y
		&& small->y + small->h <= big->y + big->h;
}

static void fit_rect_in_rect_by_hw(SDL_Rect *small, const SDL_Rect *big)
{
	if (small->x < big->x) {
		small->w -= big->x - small->x;
		small->x = big->x;
	}
	if (small->x + small->w > big->x + big->w) {
		small->w = big->x + big->w - small->x;
	}
	if (small->y < big->y) {
		small->h -= big->y - small->y;
		small->y = big->y;
	}
	if (small->y + small->h > big->y + big->h) {
		small->h = big->y + big->h - small->y;
	}
}

static void fit_rect_in_rect_by_xy(SDL_Rect *small, const SDL_Rect *big)
{
	if (small->x < big->x) {
		small->x = big->x;
	}
	if (small->y < big->y) {
		small->y = big->y;
	}
	if (small->x + small->w > big->x + big->w) {
		small->x = MAX(big->x, big->x + big->w - small->w);
	}
	if (small->y + small->h > big->y + big->h) {
		small->y = MAX(big->y, big->y + big->h - small->h);
	}
}

static void fit_rect_in_rect_proportional(SDL_Rect *small, const SDL_Rect *big)
{
	if (small->x < big->x) {
		small->x = big->x;
	}
	if (small->y < big->y) {
		small->y = big->y;
	}
	if (small->w > big->w) {
		small->h = small->h * big->w / small->w;
		small->w = big->w;
	}
	if (small->h > big->h) {
		small->w = small->w * big->h / small->h;
		small->h = big->h;
	}
}

/**
 * Like fit_rect_in_rect_by_xy() but allow changing the size as well as position
 * of small.  If not possible to fit one dimension of small in big while leaving
 * the size at least the minimum size specified, leave the size in that
 * dimension as it is.
 */
static void coerce_rect_in_rect(SDL_Rect *small, const SDL_Rect *big,
		int min_w, int min_h)
{
	if (small->x < big->x) {
		small->x = big->x;
	}
	if (small->y < big->y) {
		small->y = big->y;
	}
	if (small->x + small->w > big->x + big->w) {
		if (small->w <= big->w) {
			small->x = big->x + big->w - small->w;
		} else {
			small->x = big->x;
			if (min_w <= big->w) {
				small->w = big->w;
			}
		}
	}
	if (small->y + small->h > big->y + big->h) {
		if (small->h <= big->h) {
			small->y = big->y + big->h - small->h;
		} else {
			small->y = big->y;
			if (min_h <= big->h) {
				small->h = big->h;
			}
		}
	}
}

static void resize_rect(SDL_Rect *rect,
		int left, int top, int right, int bottom)
{
	if (rect->w - left + right <= 0
			|| rect->h - top + bottom <= 0)
	{
		return;
	}
	rect->x += left;
	rect->w -= left;

	rect->y += top;
	rect->h -= top;

	rect->w += right;
	rect->h += bottom;
}

static void crop_rects(SDL_Rect *src, SDL_Rect *dst)
{
	if (src->w == dst->w) {
		/* most common case - do nothing */
	} else if (src->w > dst->w) {
		/* second most common case - font glyph is too large */
		src->x += (src->w - dst->w) / 2;
		src->w = dst->w;
	} else {
		/* uncommon case - font glyph is too small */
		dst->x += (dst->w - src->w) / 2;
		dst->w = src->w;
	}

	if (src->h == dst->h) {
		;
	} else if (src->h > dst->h) {
		src->y += (src->h - dst->h) / 2;
		src->h = dst->h;
	} else  {
		dst->y += (dst->h - src->h) / 2;
		dst->h = src->h;
	}
}

/** tries to snap to other term in such a way so that their
 * (visible) borders overlap */
static void try_snap(struct sdlpui_window *window,
		struct subwindow *subwindow, SDL_Rect *rect)
{
	for (size_t i = N_ELEMENTS(window->subwindows); i > 0; i--) {
		struct subwindow *other = window->subwindows[i - 1];
		if (other == NULL
				|| !other->visible
				|| other->index == subwindow->index)
		{
			continue;
		}

		int ox = other->full_rect.x;
		int oy = other->full_rect.y;
		int ow = other->full_rect.w;
		int oh = other->full_rect.h;

		if (oy < rect->y + rect->h && rect->y < oy + oh) {
			if (is_close_to(rect->x, ox + ow, DEFAULT_SNAP_RANGE(window))) {
				rect->x = ox + ow - DEFAULT_VISIBLE_BORDER;
			}
			if (is_close_to(rect->x + rect->w, ox, DEFAULT_SNAP_RANGE(window))) {
				rect->x = ox - rect->w + DEFAULT_VISIBLE_BORDER;
			}
		}
		if (ox < rect->x + rect->w && rect->x < ox + ow) {
			if (is_close_to(rect->y, oy + oh, DEFAULT_SNAP_RANGE(window))) {
				rect->y = oy + oh - DEFAULT_VISIBLE_BORDER;
			}
			if (is_close_to(rect->y + rect->h, oy, DEFAULT_SNAP_RANGE(window))) {
				rect->y = oy - rect->h + DEFAULT_VISIBLE_BORDER;
			}
		}
	}
}

static void start_moving(struct sdlpui_window *window,
		struct subwindow *subwindow, const SDL_MouseButtonEvent *mouse)
{
	assert(!window->size_state.active);

	bring_to_top(window, subwindow);

	window->move_state.originx = mouse->x;
	window->move_state.originy = mouse->y;

	window->move_state.subwindow = subwindow;
	window->move_state.moving = true;
}

static void start_sizing(struct sdlpui_window *window,
		struct subwindow *subwindow, const SDL_MouseButtonEvent *mouse)
{
	assert(!window->move_state.active);

	bring_to_top(window, subwindow);

	subwindow->sizing_rect = subwindow->full_rect;

	int x = mouse->x - (subwindow->full_rect.x + subwindow->full_rect.w / 2);
	int y = mouse->y - (subwindow->full_rect.y + subwindow->full_rect.h / 2);

	window->size_state.left = x < 0 ? true : false;
	window->size_state.top  = y < 0 ? true : false;

	window->size_state.originx = mouse->x;
	window->size_state.originy = mouse->y;

	window->size_state.subwindow = subwindow;
	window->size_state.sizing = true;
}

static void handle_window_closed(struct my_app *a, struct sdlpui_window *window)
{
	assert(window != NULL);

	if (window->index == MAIN_WINDOW) {
		terms_disconnecting = 1;
	} else {
		for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
			struct subwindow *subwindow = window->subwindows[i];
			if (subwindow != NULL) {
				clear_pw_flag(subwindow);
			}
		}
		if (a->w_mouse && a->w_mouse->index == window->index) {
			a->w_mouse = NULL;
		}
		if (a->w_key && a->w_key->index == window->index) {
			a->w_key = NULL;
		}
		free_window(window);
	}
}

#ifdef SDLPUI_TRACE_EVENTS
static const char *fill_window_name(const struct sdlpui_window *w, char *name,
		size_t name_sz)
{
	if (w) {
		(void)SDL_snprintf(name, name_sz, "index %d%s", w->index,
			(w->index == MAIN_WINDOW) ? " (main)" : "");
	} else {
		(void)SDL_strlcpy(name, "NULL", name_sz);
	}
	return name;
}
#endif

static void handle_window_focus(struct my_app *a, const SDL_WindowEvent *event)
{
	struct sdlpui_window *new_w;
#ifdef SDLPUI_TRACE_EVENTS
	char name[24];
#endif

	switch (event->event) {
		case SDL_WINDOWEVENT_ENTER:
			new_w = get_window_by_id(a, event->windowID);
			SDLPUI_EVENT_TRACER("window", new_w,
				fill_window_name(new_w, name, sizeof(name)),
				"mouse entered");
			if (a->w_mouse && a->w_mouse->index != new_w->index) {
				sdlpui_begin_focus_transaction();
				sdlpui_window_loses_focus(
					SDLPUI_ACTION_HINT_MOUSE);
				sdlpui_end_focus_transaction();
			}
			a->w_mouse = new_w;
			break;
		case SDL_WINDOWEVENT_LEAVE:
			SDLPUI_EVENT_TRACER("window", a->w_mouse,
				fill_window_name(a->w_mouse, name,
				sizeof(name)), "mouse left");
			if (a->w_mouse) {
				sdlpui_begin_focus_transaction();
				sdlpui_window_loses_focus(
						SDLPUI_ACTION_HINT_MOUSE);
				sdlpui_end_focus_transaction();
				a->w_mouse = NULL;
			}
			break;
		case SDL_WINDOWEVENT_FOCUS_GAINED:
			new_w = get_window_by_id(a, event->windowID);
			SDLPUI_EVENT_TRACER("window", new_w,
				fill_window_name(new_w, name, sizeof(name)),
				"gained key focus");
			if (a->w_key && a->w_key->index != new_w->index) {
				sdlpui_begin_focus_transaction();
				sdlpui_window_loses_focus(
						SDLPUI_ACTION_HINT_KEY);
				sdlpui_end_focus_transaction();
			}
			a->w_key = new_w;
			break;
		case SDL_WINDOWEVENT_FOCUS_LOST:
			SDLPUI_EVENT_TRACER("window", a->w_key,
				fill_window_name(a->w_key, name, sizeof(name)),
				"lost key focus");
			if (a->w_key) {
				sdlpui_begin_focus_transaction();
				sdlpui_window_loses_focus(
					SDLPUI_ACTION_HINT_KEY);
				sdlpui_end_focus_transaction();
				a->w_key = NULL;
			}
			break;
		default:
			assert(0);
	}
}

static void handle_last_resize_event(struct my_app *a, int num_events,
		const SDL_Event *events)
{
	assert(num_events > 0);

	for (int i = num_events - 1; i >= 0; i--) {
		if (events[i].window.event == SDL_WINDOWEVENT_RESIZED) {
			const SDL_WindowEvent event = events[i].window;

			struct sdlpui_window *window =
				get_window_by_id(a, event.windowID);
			assert(window != NULL);
			resize_window(window, event.data1, event.data2);

			return;
		}
	}
}

static void handle_windowevent(struct my_app *a, const SDL_WindowEvent *event)
{
	SDL_Event events[128];
	events[0].window = *event;

	int num_events = 1 + SDL_PeepEvents(events + 1, (int) N_ELEMENTS(events) - 1,
			SDL_GETEVENT, SDL_WINDOWEVENT, SDL_WINDOWEVENT);

	bool resize = false;

	for (int i = 0; i < num_events; i++) {
		struct sdlpui_window *window;

		window = get_window_by_id(a, events[i].window.windowID);
		if (!window) {
			continue;
		}
		/*
		 * For events that change the window's geometry or display
		 * or cause it to lose focus, clear resizing or moving of the
		 * subwindows.
		 */
		switch (events[i].window.event) {
			case SDL_WINDOWEVENT_SHOWN:
			case SDL_WINDOWEVENT_EXPOSED:
			case SDL_WINDOWEVENT_ENTER:
			case SDL_WINDOWEVENT_FOCUS_GAINED:
			case SDL_WINDOWEVENT_TAKE_FOCUS:
			case SDL_WINDOWEVENT_HIT_TEST:
			case SDL_WINDOWEVENT_ICCPROF_CHANGED:
				break;

			default:
				if (window->move_state.active) {
					signal_move_state(window);
				} else if (window->size_state.active) {
					signal_size_state(window);
				}
				break;
		}

		switch (events[i].window.event) {
			case SDL_WINDOWEVENT_RESIZED:
				/* just for efficiency */
				resize = true;
				break;
			case SDL_WINDOWEVENT_CLOSE:
				handle_window_closed(a, window);
				break;
			case SDL_WINDOWEVENT_ENTER: /* fallthrough */
			case SDL_WINDOWEVENT_LEAVE:
			case SDL_WINDOWEVENT_FOCUS_GAINED:
			case SDL_WINDOWEVENT_FOCUS_LOST:
				handle_window_focus(a, &events[i].window);
				break;
		}
	}

	if (resize) {
		handle_last_resize_event(a, num_events, events);
	}

	redraw_all_windows(a, false);
}

static bool handle_user_event(struct my_app *a,
		const struct SDL_UserEvent *event)
{
	if (sdlpui_is_user_redraw_event(event)) {
		redraw_window((struct sdlpui_window*)event->data2);
	}
	return false;
}

static void resize_subwindow(struct subwindow *subwindow)
{
	SDL_DestroyTexture(subwindow->texture);

	subwindow->full_rect = subwindow->sizing_rect;
	if (!adjust_subwindow_geometry(subwindow->window, subwindow)) {
		quit_fmt("bad_geometry of subwindow %u in window %u",
				subwindow->index, subwindow->window->index);
	}

	/*
	 * Resizing while the font browser is active could mean its currently
	 * selected font is no longer applicable to the subwindow.
	 */
	if (subwindow->window->fontd) {
		verify_font_browser_selection(subwindow->window->fontd,
			subwindow);
	}

	subwindow->texture = make_subwindow_texture(subwindow->window,
			subwindow->full_rect.w, subwindow->full_rect.h);

	render_clear(subwindow->window, subwindow->texture, &subwindow->color);
	render_borders(subwindow);

	term *old = Term;
	Term_activate(subwindow->term);
	Term_resize(subwindow->cols, subwindow->rows);
	/* XXX if we don't redraw the term, resizing in birth screen is buggy */
	Term_redraw();
	Term_activate(old);

	refresh_angband_terms(subwindow->app);
}

static void do_sizing(struct sdlpui_window *window, int x, int y)
{
	struct size_state *size_state = &window->size_state;
	int newx = x - size_state->originx;
	int newy = y - size_state->originy;
	int left = size_state->left ? newx : 0;
	int top = size_state->top  ? newy : 0;
	int right = size_state->left ? 0 : newx;
	int bottom = size_state->top  ? 0 : newy;
	SDL_Rect rect;

	assert(size_state->subwindow != NULL);
	rect = size_state->subwindow->sizing_rect;

	resize_rect(&rect, left, top, right, bottom);
	fit_rect_in_rect_by_hw(&rect, &window->inner_rect);

	if (is_ok_col_row(size_state->subwindow,
				&rect,
				size_state->subwindow->font_width,
				size_state->subwindow->font_height)
			&& !SDL_RectEquals(&rect, &size_state->subwindow->sizing_rect)) {
		size_state->subwindow->sizing_rect = rect;
		sdlpui_signal_redraw(window);
	}

	size_state->originx = x;
	size_state->originy = y;
}

static void do_moving(struct sdlpui_window *window, int x, int y)
{
	struct move_state *move_state = &window->move_state;
	SDL_Rect old_rect = move_state->subwindow->full_rect;
	SDL_Rect *rect;

	assert(move_state->subwindow != NULL);
	rect = &move_state->subwindow->full_rect;

	rect->x += x - move_state->originx;
	rect->y += y - move_state->originy;

	try_snap(window, move_state->subwindow, rect);
	fit_rect_in_rect_by_xy(rect, &window->inner_rect);
	if (!SDL_RectEquals(&old_rect, rect)) {
		sdlpui_signal_redraw(window);
	}

	move_state->originx = x;
	move_state->originy = y;
}

static bool handle_mousemotion(struct my_app *a,
		const SDL_MouseMotionEvent *mouse)
{
	struct sdlpui_dialog *d_mouse, *d;
	SDL_Event pendm[4];

	if (!a->w_mouse) {
		return false;
	}

	/*
	 * If more than one consecutive motion event is queued, only process
	 * the last one.
	 */
	while (1) {
		int npend = SDL_PeepEvents(pendm,
			(int)(sizeof(pendm) / sizeof(pendm[0])),
			SDL_GETEVENT, SDL_MOUSEMOTION, SDL_MOUSEMOTION);

		if (npend <= 0) {
			if (npend < 0) {
				SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
					"SDL_PeepEvents() for pending motion "
					"events failed: %s", SDL_GetError());
			}
			break;
		}
		SDL_assert(npend <= (int)(sizeof(pendm) / sizeof(pendm[0]))
			&& pendm[npend - 1].type == SDL_MOUSEMOTION);
		mouse = &pendm[npend - 1].motion;
	}

	if (a->w_mouse->move_state.moving) {
		do_moving(a->w_mouse, mouse->x, mouse->y);
		return true;
	}
	if (a->w_mouse->size_state.sizing) {
		do_sizing(a->w_mouse, mouse->x, mouse->y);
		return true;
	}

	sdlpui_begin_focus_transaction();

	/* Have a menu or dialog handle the event if appropriate. */
	d_mouse = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_MOUSE);
	if (d_mouse && d_mouse->ftb->handle_mousemove
			&& (*d_mouse->ftb->handle_mousemove)(d_mouse,
			a->w_mouse, mouse)) {
		sdlpui_end_focus_transaction();
		return true;
	}

	/*
	 * Ignore motion events if mouse or key focus (since key focus follows
	 * the mouse) is locked.
	 */
	if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_KEY_OR_MOUSE)) {
		sdlpui_end_focus_transaction();
		return true;
	}

	/*
	 * Has the motion entered any of the active dialogs/menus?
	 * Check from front to back.
	 */
	d = a->w_mouse->d_head;
	while (1) {
		struct sdlpui_dialog *tgt = d;

		if (!tgt) {
			break;
		}
		d = tgt->next;
		if (sdlpui_is_in_dialog(tgt, mouse->x, mouse->y)) {
			if (d_mouse && d_mouse->id != tgt->id) {
				struct sdlpui_control *c;
				int comp_ind;

				if (tgt->ftb->find_control_containing) {
					c = (*tgt->ftb->find_control_containing)(
						tgt, a->w_mouse, mouse->x,
						mouse->y, &comp_ind);
				} else {
					c = NULL;
					comp_ind = 0;
				}
				(*d_mouse->ftb->handle_loses_mouse)(
					d_mouse, a->w_mouse, c, comp_ind, tgt);
			}
			/*
			 * Have key focus follow mouse.  Determine if this is
			 * dead code.  If it is not, does it need to call
			 * SDL_RaiseWindow() or SDL_SetWindowInputFocus()?
			 */
			if (!a->w_key || a->w_key->index != a->w_mouse->index) {
				a->w_key = a->w_mouse;
			}

			if (tgt->ftb->handle_mousemove
					&& (*tgt->ftb->handle_mousemove)(
					tgt, a->w_mouse, mouse)) {
				sdlpui_end_focus_transaction();
				return true;
			}
			break;
		}
	}

	sdlpui_end_focus_transaction();

	return false;
}

/** x and y are relative to window */
static bool get_colrow_from_xy(const struct subwindow *subwindow,
		int x, int y, int *col, int *row)
{
	SDL_Rect rect = {
		subwindow->full_rect.x + subwindow->inner_rect.x,
		subwindow->full_rect.y + subwindow->inner_rect.y,
		subwindow->inner_rect.w,
		subwindow->inner_rect.h
	};

	if (!is_point_in_rect(x, y, &rect)) {
		return false;
	}

	*col = (x - rect.x) / subwindow->font_width;
	*row = (y - rect.y) / subwindow->font_height;

	return true;
}

static uint8_t translate_key_mods(Uint16 mods)
{
#define TRANSLATE_K_MOD(m, k) ((m) & mods ? (k) : 0)
	uint8_t angband_mods =
		TRANSLATE_K_MOD(KMOD_SHIFT, KC_MOD_SHIFT)
		| TRANSLATE_K_MOD(KMOD_CTRL, KC_MOD_CONTROL)
		| TRANSLATE_K_MOD(KMOD_ALT, KC_MOD_ALT)
		| TRANSLATE_K_MOD(KMOD_GUI, KC_MOD_META);
#undef TRANSLATE_K_MOD
	return angband_mods;
}

static bool handle_mousebutton(struct my_app *a,
		const SDL_MouseButtonEvent *mouse)
{
	struct subwindow *subwindow;
	struct sdlpui_dialog *d_mouse;
	int button, col, row;
	uint8_t mods;
	term *old;

	if (!a->w_mouse) {
		return false;
	}

	/* Terminate moving/sizing on a mouse release. */
	if (mouse->state == SDL_RELEASED && (a->w_mouse->move_state.moving
			|| a->w_mouse->size_state.sizing)) {
		if (a->w_mouse->move_state.moving) {
			SDL_assert(a->w_mouse->move_state.active);
			a->w_mouse->move_state.moving = false;
		} else {
			SDL_assert(a->w_mouse->size_state.active);
			a->w_mouse->size_state.sizing = false;
			if (a->w_mouse->size_state.subwindow) {
				resize_subwindow(a->w_mouse->size_state.subwindow);
			}
		}
		return true;
	}

	sdlpui_begin_focus_transaction();

	/* Have a menu or dialog handle the event if appropriate. */
	d_mouse = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_MOUSE);
	if (d_mouse) {
		/*
		 * Press events outside of the dialog will act as if the
		 * dialog lost mouse focus to another unknown dialog.
		 */
		if (mouse->state == SDL_PRESSED && !sdlpui_is_in_dialog(
				d_mouse, mouse->x, mouse->y)) {
			if (d_mouse->ftb->handle_loses_mouse) {
				(*d_mouse->ftb->handle_loses_mouse)(
					d_mouse, a->w_mouse, NULL, 0, NULL);
			}
			sdlpui_end_focus_transaction();
			return true;
		} else if (d_mouse->ftb->handle_mouseclick
				&& (*d_mouse->ftb->handle_mouseclick)(
				d_mouse, a->w_mouse, mouse)) {
			sdlpui_end_focus_transaction();
			return true;
		}
	}

	sdlpui_end_focus_transaction();

	/* If requested, start moving/sizing on a press. */
	if (mouse->state != SDL_RELEASED
			&& (a->w_mouse->move_state.active
			|| a->w_mouse->size_state.active)) {
		subwindow = get_subwindow_by_xy(a->w_mouse, mouse->x, mouse->y);
		if (subwindow && is_rect_in_rect(&subwindow->full_rect,
				&a->w_mouse->inner_rect)) {
			if (a->w_mouse->move_state.active
					&& !a->w_mouse->move_state.moving) {
				start_moving(a->w_mouse, subwindow, mouse);
			} else if (a->w_mouse->size_state.active
					&& !a->w_mouse->size_state.sizing) {
				start_sizing(a->w_mouse, subwindow, mouse);
			}
			return true;
		}
	}

	/* Otherwise only react to the button press and not the release. */
	if (mouse->state == SDL_RELEASED) {
		return false;
	}

	subwindow = get_subwindow_by_xy(a->w_mouse, mouse->x, mouse->y);
	if (subwindow == NULL) {
		/* not an error, the user clicked in some random place */
		return false;
	}
	if (!subwindow->top) {
		bring_to_top(a->w_mouse, subwindow);
		redraw_window(a->w_mouse);
		return true;
	}

	/*
	 * Terms that are not main do not react to events, and main term
	 * lives in the main window.
	 */
	if (a->w_mouse->index != MAIN_WINDOW) {
		return false;
	}

	/* all magic numbers are from ui-term.c and ui-context.c :) */
	switch (mouse->button) {
		case SDL_BUTTON_LEFT:
			button = 1;
			break;
		case SDL_BUTTON_RIGHT:
			button = 2;
			break;
		default:
			/* XXX other buttons? */
			return false;
	}

	if (!get_colrow_from_xy(subwindow, mouse->x, mouse->y, &col, &row)) {
		return false;
	}

	mods = translate_key_mods(SDL_GetModState());
	/* apparently mouse buttons dont get this */
	mods &= ~KC_MOD_META;

	button |= mods << 4;

	old = Term;
	Term_activate(subwindow->term);
	Term_mousepress(col, row, button);
	Term_activate(old);

	return true;
}

static bool handle_mousewheel(struct my_app *a,
		const SDL_MouseWheelEvent *wheel)
{
	/* Have a menu or dialog handle the event if appropriate. */
	if (a->w_mouse) {
		struct sdlpui_dialog *d_mouse;

		sdlpui_begin_focus_transaction();

		d_mouse =
			sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_MOUSE);
		if (d_mouse && d_mouse->ftb->handle_mousewheel
				&& (*d_mouse->ftb->handle_mousewheel)(d_mouse,
				a->w_mouse, wheel)) {
			sdlpui_end_focus_transaction();
			return true;
		}

		sdlpui_end_focus_transaction();
	}

	/* Otherwise, nothing is done. */
	return false;
}

static void handle_controller_added(struct my_app *a,
		const SDL_ControllerDeviceEvent *event)
{
	/* Support only one controller */
	if (a->controller) return;
	a->controller = SDL_GameControllerOpen(event->which);
}

static void handle_controller_removed(struct my_app *a,
		const SDL_ControllerDeviceEvent *event)
{
	if (!a->controller) return;

	SDL_Joystick *joystick = SDL_GameControllerGetJoystick(a->controller);
	if (event->which == SDL_JoystickInstanceID(joystick)) {
		SDL_GameControllerClose(a->controller);
		a->controller = NULL;
	}
}

static bool handle_controller_button(struct my_app *a,
		 const SDL_ControllerButtonEvent *event)
{
	keycode_t ch;
	uint8_t mods = 0;

	if (event->state == SDL_RELEASED) {
		return false;
	}

	/* Translate controller buttons into keycodes */
	switch (event->button) {
	case SDL_CONTROLLER_BUTTON_A:
		ch = KC_ENTER;
		break;
	case SDL_CONTROLLER_BUTTON_B:
		ch = ESCAPE;
		break;
	case SDL_CONTROLLER_BUTTON_BACK:
		ch = KC_BACKSPACE;
		break;
	case SDL_CONTROLLER_BUTTON_START:
		ch = '=';
		break;
	case SDL_CONTROLLER_BUTTON_GUIDE:
		ch = '?';
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_UP:
		ch = ARROW_UP;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
		ch = ARROW_DOWN;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
		ch = ARROW_LEFT;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
		ch = ARROW_RIGHT;
		break;
	default:
		return false;
	}

	Term_keypress(ch, mods);
	return true;
}

static bool handle_controller_axis(struct my_app *a,
		 const SDL_ControllerAxisEvent *event)
{
	keycode_t ch;
	uint8_t mods = 0;

	/* Translate controller axes into keycodes */
	if (event->axis == 0) {
		/* left-right */
		if (event->value > 1000) ch = ARROW_RIGHT;
		else if (event->value < -1000) ch = ARROW_LEFT;
		else return false;
	} else if (event->axis == 1) {
		/* up-down */
		if (event->value > 1000) ch = ARROW_UP;
		else if (event->value < -1000) ch = ARROW_DOWN;
		else return false;
	} else {
		return false;
	}

	Term_keypress(ch, mods);
	return true;
}

static bool trigger_menu_shortcut(struct my_app *a, keycode_t ch, uint8_t mods)
{
	/*
	 * Check if it matches a menu shortcut for an active window.  If so,
	 * give that window's menu bar key focus and return true.  Otherwise,
	 * return false.
	 */
	int i = 0;

	while (1) {
		if (i >= MAX_WINDOWS) {
			return false;
		}
		if (a->windows[i].loaded
				&& a->menu_shortcuts[i].type == EVT_KBRD
				&& a->menu_shortcuts[i].code == ch
				&& a->menu_shortcuts[i].mods == mods) {
			struct sdlpui_dialog *d_key;

			sdlpui_begin_focus_transaction();

			d_key = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_KEY);
			if (!a->w_key || a->w_key->index
					!= a->windows[i].index || !d_key
					|| d_key->id
					!= a->windows[i].status_bar->id) {
				/*
				 * Necessary so SDL recognizes that this
				 * window is the one with focus.  Unfortunately,
				 * it does not appear to be sufficient:  on
				 * Debian 13 with xfce as the desktop, need to
				 * press the shortcut twice to fully bring up
				 * the menu in a window that does not currently
				 * have focus (the first press of the shortcut
				 * does bring up the menu, but it is
				 * immediately dismissed because a
				 * SDL_WINDOWEVENT_FOCUS_LOST event directed
				 * at its window causes it to pop down).  Some
				 * quick attempts at resolving that (processing
				 * all pending events in the queue after raising
				 * the window and warping the mouse pointer to
				 * the window after raising it) did not appear
				 * to help.  Process all pending events appears
				 * to be necessary on at least some platforms
				 * (OpenBSD 7.9 with FVWM as the window manager)
				 * to avoid a crash.
				 */
				SDL_Event event;

				SDL_RaiseWindow(a->windows[i].window);
				while (SDL_PollEvent(&event)) {
					switch (event.type) {
					case SDL_MOUSEMOTION:
						(void)handle_mousemotion(a,
							&event.motion);
						break;

					case SDL_CONTROLLERDEVICEADDED:
						handle_controller_added(a,
							&event.cdevice);
						break;

					case SDL_CONTROLLERDEVICEREMOVED:
						handle_controller_removed(a,
							&event.cdevice);
						break;

					case SDL_WINDOWEVENT:
						handle_windowevent(a,
							&event.window);
						break;

					case SDL_RENDER_TARGETS_RESET:
						recreate_textures(a, false);
						break;

					case SDL_RENDER_DEVICE_RESET:
						recreate_textures(a, true);
						break;

					case SDL_QUIT:
						return true;
					}
				}

				SDL_assert(a->windows[i].status_bar->ftb->goto_first_control);
				(void)(a->windows[i].status_bar->ftb->goto_first_control)(
					a->windows[i].status_bar, a->windows + i
				);
			}
			sdlpui_end_focus_transaction();
			return true;
		}
		++i;
	}
}

/**
 * This function handles keys that don't produce text, and, if kp_as_mod
 * the keypad and keypresses that will produce the same characters as keypad
 * keypresses.  Others should be handled in textinput_event_to_angband_key.
 */
static void keyboard_event_to_angband_key(const SDL_KeyboardEvent *key,
		bool kp_as_mod, keycode_t *ch, uint8_t *mods)
{
	*mods = translate_key_mods(key->keysym.mod);
	*ch = 0;
	switch (key->keysym.sym) {
		/* arrow keys */
		case SDLK_UP:          *ch = ARROW_UP; break;
		case SDLK_DOWN:        *ch = ARROW_DOWN; break;
		case SDLK_LEFT:        *ch = ARROW_LEFT; break;
		case SDLK_RIGHT:       *ch = ARROW_RIGHT; break;
		/* text editing keys */
		case SDLK_BACKSPACE:   *ch = KC_BACKSPACE; break;
		case SDLK_PAGEDOWN:    *ch = KC_PGDOWN; break;
		case SDLK_PAGEUP:      *ch = KC_PGUP; break;
		case SDLK_INSERT:      *ch = KC_INSERT; break;
		case SDLK_DELETE:      *ch = KC_DELETE; break;
		case SDLK_RETURN:      *ch = KC_ENTER; break;
		case SDLK_ESCAPE:      *ch = ESCAPE; break;
		case SDLK_HOME:        *ch = KC_HOME; break;
		case SDLK_END:         *ch = KC_END; break;
		case SDLK_TAB:         *ch = KC_TAB; break;
		/* function keys */
		case SDLK_F1:          *ch = KC_F1; break;
		case SDLK_F2:          *ch = KC_F2; break;
		case SDLK_F3:          *ch = KC_F3; break;
		case SDLK_F4:          *ch = KC_F4; break;
		case SDLK_F5:          *ch = KC_F5; break;
		case SDLK_F6:          *ch = KC_F6; break;
		case SDLK_F7:          *ch = KC_F7; break;
		case SDLK_F8:          *ch = KC_F8; break;
		case SDLK_F9:          *ch = KC_F9; break;
		case SDLK_F10:         *ch = KC_F10; break;
		case SDLK_F11:         *ch = KC_F11; break;
		case SDLK_F12:         *ch = KC_F12; break;
		case SDLK_F13:         *ch = KC_F13; break;
		case SDLK_F14:         *ch = KC_F14; break;
		case SDLK_F15:         *ch = KC_F15; break;
	}

	if (kp_as_mod) {
		/* If numlock is set and shift is not pressed, numpad numbers
		 * produce regular numbers and not keypad numbers */
		uint8_t keypad_num_mod = ((key->keysym.mod & KMOD_NUM)
			&& !(key->keysym.mod & KMOD_SHIFT)) ?
			0x00 : KC_MOD_KEYPAD;

		switch (key->keysym.sym) {
			/* Keypad */
			case SDLK_KP_0:
				*ch = '0'; *mods |= keypad_num_mod; break;
			case SDLK_KP_1:
				*ch = '1'; *mods |= keypad_num_mod; break;
			case SDLK_KP_2:
				*ch = '2'; *mods |= keypad_num_mod; break;
			case SDLK_KP_3:
				*ch = '3'; *mods |= keypad_num_mod; break;
			case SDLK_KP_4:
				*ch = '4'; *mods |= keypad_num_mod; break;
			case SDLK_KP_5:
				*ch = '5'; *mods |= keypad_num_mod; break;
			case SDLK_KP_6:
				*ch = '6'; *mods |= keypad_num_mod; break;
			case SDLK_KP_7:
				*ch = '7'; *mods |= keypad_num_mod; break;
			case SDLK_KP_8:
				*ch = '8'; *mods |= keypad_num_mod; break;
			case SDLK_KP_9:
				*ch = '9'; *mods |= keypad_num_mod; break;

			case SDLK_KP_MULTIPLY:
				*ch = '*'; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_PERIOD:
				*ch = '.'; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_DIVIDE:
				*ch = '/'; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_EQUALS:
				*ch = '='; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_MINUS:
				*ch = '-'; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_PLUS:
				*ch = '+'; *mods |= KC_MOD_KEYPAD; break;
			case SDLK_KP_ENTER:
				*ch = KC_ENTER; *mods |= KC_MOD_KEYPAD; break;

			/*
			 * Keys that produce the same character as keypad keys
			 */
			case SDLK_ASTERISK: *ch = '*'; break;
			case SDLK_PLUS: *ch = '+'; break;
		}
		if (*mods & KC_MOD_SHIFT) {
			bool match = true;
			switch(key->keysym.sym) {
				/*
				 * Does not match every keyboard layout,
				 * unfortunately.
				 */
				case SDLK_8: *ch = '*'; break;
				case SDLK_EQUALS: *ch = '+'; break;
				default: match = false;
			}
			if (match) {
				*mods &= ~KC_MOD_SHIFT;
			}
		} else {
			switch(key->keysym.sym) {
				case SDLK_0: *ch = '0'; break;
				case SDLK_1: *ch = '1'; break;
				case SDLK_2: *ch = '2'; break;
				case SDLK_3: *ch = '3'; break;
				case SDLK_4: *ch = '4'; break;
				case SDLK_5: *ch = '5'; break;
				case SDLK_6: *ch = '6'; break;
				case SDLK_7: *ch = '7'; break;
				case SDLK_8: *ch = '8'; break;
				case SDLK_9: *ch = '9'; break;
				case SDLK_SLASH: *ch = '/'; break;
				case SDLK_EQUALS: *ch = '='; break;
				case SDLK_PERIOD: *ch = '.'; break;
				case SDLK_MINUS: *ch = '-'; break;
			}
		}
	} else if (key->keysym.sym == SDLK_KP_ENTER) {
		*ch = KC_ENTER;
	}

	/* encode control */
	if (*mods & KC_MOD_CONTROL) {
		bool match = true;
		switch (key->keysym.sym) {
			case SDLK_LEFTBRACKET:  *ch = KTRL('['); break;
			case SDLK_RIGHTBRACKET: *ch = KTRL(']'); break;
			case SDLK_BACKSLASH:    *ch = KTRL('\\'); break;
			case SDLK_a:            *ch = KTRL('A'); break;
			case SDLK_b:            *ch = KTRL('B'); break;
			case SDLK_c:            *ch = KTRL('C'); break;
			case SDLK_d:            *ch = KTRL('D'); break;
			case SDLK_e:            *ch = KTRL('E'); break;
			case SDLK_f:            *ch = KTRL('F'); break;
			case SDLK_g:            *ch = KTRL('G'); break;
			case SDLK_h:            *ch = KTRL('H'); break;
			case SDLK_i:            *ch = KTRL('I'); break;
			case SDLK_j:            *ch = KTRL('J'); break;
			case SDLK_k:            *ch = KTRL('K'); break;
			case SDLK_l:            *ch = KTRL('L'); break;
			case SDLK_m:            *ch = KTRL('M'); break;
			case SDLK_n:            *ch = KTRL('N'); break;
			case SDLK_o:            *ch = KTRL('O'); break;
			case SDLK_p:            *ch = KTRL('P'); break;
			case SDLK_q:            *ch = KTRL('Q'); break;
			case SDLK_r:            *ch = KTRL('R'); break;
			case SDLK_s:            *ch = KTRL('S'); break;
			case SDLK_t:            *ch = KTRL('T'); break;
			case SDLK_u:            *ch = KTRL('U'); break;
			case SDLK_v:            *ch = KTRL('V'); break;
			case SDLK_w:            *ch = KTRL('W'); break;
			case SDLK_x:            *ch = KTRL('X'); break;
			case SDLK_y:            *ch = KTRL('Y'); break;
			case SDLK_z:            *ch = KTRL('Z'); break;
			default: match = false;
		}
		if (match) {
			*mods &= ~KC_MOD_CONTROL;
		}
	}
}

static bool handle_key(struct my_app *a, const SDL_KeyboardEvent *key)
{
	uint8_t mods;
	keycode_t ch;

	/* Have a menu or dialog handle the event if appropriate. */
	if (a->w_key) {
		struct sdlpui_dialog *d_key;

		sdlpui_begin_focus_transaction();

		d_key = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_KEY);
		if (d_key && d_key->ftb->handle_key
				&& (*d_key->ftb->handle_key)(d_key,
				a->w_key, key)) {
			sdlpui_end_focus_transaction();
			return true;
		}

		sdlpui_end_focus_transaction();
	}

	/*
	 * For passing events to the game's core, react when the button is
	 * pressed and not when it is released.
	 */
	if (key->state == SDL_RELEASED) {
		return false;
	}

	/*
	 * SDL will give us both keydown and text input events in many cases.
	 * Between this function and handle_text_input we need to make sure that
	 * Term_keypress gets called exactly once for a given key press from the
	 * user.
	 */
	a->keydown_repeated = (key->repeat != 0);
	keyboard_event_to_angband_key(key, a->kp_as_mod, &ch, &mods);
	if (ch) {
		if (!trigger_menu_shortcut(a, ch, mods)) {
			if (a->ignore_repeated_key) {
				if (key->repeat) {
					return true;
				}
				a->ignore_repeated_key = false;
			}
			Term_keypress(ch, mods);
		}
		return true;
	}
	return false;
}

static void textinput_event_to_angband_key(const SDL_TextInputEvent *input,
		bool kp_as_mod, keycode_t *ch, uint8_t *mods)
{
	*ch = sdlpui_utf8_to_codepoint(input->text);

	/*
	 * Do not handle any characters that can be produced by the keypad if
	 * they were handled in keyboard_event_to_angband_key.
	 */
	if (kp_as_mod) {
		switch (*ch) {
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
			case '/':
			case '*':
			case '-':
			case '+':
			case '.':
			case '=':
				*ch = '\0';
		}
	}

	*mods = translate_key_mods(SDL_GetModState());
	/* Shift is already encoded in characters we receive here */
	if (!MODS_INCLUDE_SHIFT(*ch)) {
		*mods &= ~KC_MOD_SHIFT;
	}
}

static bool handle_text_input(struct my_app *a, const SDL_TextInputEvent *input)
{
	keycode_t ch;
	uint8_t mods;

	/* Have a menu or dialog handle the event if appropriate. */
	if (a->w_key) {
		struct sdlpui_dialog *d_key;

		sdlpui_begin_focus_transaction();

		d_key = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_KEY);
		if (d_key && d_key->ftb->handle_textin
				&& (*d_key->ftb->handle_textin)(d_key,
				a->w_key, input)) {
			sdlpui_end_focus_transaction();
			return true;
		}

		sdlpui_end_focus_transaction();
	}

	textinput_event_to_angband_key(input, a->kp_as_mod, &ch, &mods);

	if (!ch) {
		return false;
	}
	if (!trigger_menu_shortcut(a, ch, mods)) {
		if (a->ignore_repeated_key) {
			if (a->keydown_repeated) {
				return true;
			}
			a->ignore_repeated_key = false;
		}
		Term_keypress(ch, mods);
	}
	return true;
}

static bool handle_text_editing(struct my_app *a,
		const SDL_TextEditingEvent *edit)
{
	/* Have a menu or dialog handle the event if appropriate. */
	if (a->w_key) {
		struct sdlpui_dialog *d_key;

		sdlpui_begin_focus_transaction();

		d_key = sdlpui_get_dialog_with_focus(SDLPUI_ACTION_HINT_KEY);
		if (d_key && d_key->ftb->handle_textedit
				&& (*d_key->ftb->handle_textedit)(d_key,
				a->w_key, edit)) {
			sdlpui_end_focus_transaction();
			return true;
		}

		sdlpui_end_focus_transaction();
	}

	/* Not passed on to the game's core. */
	return false;
}

static void wait_anykey(struct my_app *a)
{
	SDL_Event event;

	SDL_EventType expected = SDL_USEREVENT;
	while (true) {
		SDL_WaitEvent(&event);
		if (event.type == expected) {
			return;
		}

		switch (event.type) {
			case SDL_KEYDOWN:
				expected = SDL_KEYUP;
				break;
			case SDL_MOUSEBUTTONDOWN:
				expected = SDL_MOUSEBUTTONUP;
				break;
			case SDL_MOUSEMOTION:
				SDL_FlushEvent(SDL_MOUSEMOTION);
				break;
			case SDL_QUIT:
				terms_disconnecting = 1;
				break;
			case SDL_RENDER_TARGETS_RESET:
				recreate_textures(a, false);
				break;
			case SDL_RENDER_DEVICE_RESET:
				recreate_textures(a, true);
				break;
			case SDL_WINDOWEVENT:
				handle_windowevent(a, &event.window);
				return;
			default:
				if (event.type >= SDL_USEREVENT
						&& event.type < SDL_LASTEVENT) {
					(void)handle_user_event(a, &event.user);
				}
				break;
		}
	}
}

static bool get_event(struct my_app *a)
{
	SDL_Event event;
	if (!SDL_PollEvent(&event)) {
		return false;
	}

	switch (event.type) {
		case SDL_KEYDOWN:
		case SDL_KEYUP:
			return handle_key(a, &event.key);
		case SDL_TEXTINPUT:
			return handle_text_input(a, &event.text);
		case SDL_TEXTEDITING:
			return handle_text_editing(a, &event.edit);
		case SDL_MOUSEMOTION:
			return handle_mousemotion(a, &event.motion);
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			return handle_mousebutton(a, &event.button);
		case SDL_MOUSEWHEEL:
			return handle_mousewheel(a, &event.wheel);
		case SDL_CONTROLLERDEVICEADDED:
			handle_controller_added(a, &event.cdevice);
			return false;
		case SDL_CONTROLLERDEVICEREMOVED:
			handle_controller_removed(a, &event.cdevice);
			return false;
		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
			return handle_controller_button(a, &event.cbutton);
		case SDL_CONTROLLERAXISMOTION:
			return handle_controller_axis(a, &event.caxis);
		case SDL_WINDOWEVENT:
			handle_windowevent(a, &event.window);
			return false;
		case SDL_RENDER_TARGETS_RESET:
			recreate_textures(a, false);
			return false;
		case SDL_RENDER_DEVICE_RESET:
			recreate_textures(a, true);
			return false;
		case SDL_QUIT:
			terms_disconnecting = 1;
			return false;
		default:
			if (event.type >= SDL_USEREVENT
					&& event.type < SDL_LASTEVENT) {
				(void)handle_user_event(a, &event.user);
			}
			return false;
	}
}

static void refresh_angband_terms(struct my_app *a)
{
	if (!character_dungeon) {
		return;
	}

	term *old = Term;
	Term_activate(term_screen);

	/* XXX XXX this is basically do_cmd_redraw(), just without EVENT_FLUSH_INPUT */
	{
		/* XXX XXX this works for refreshing monster's attrs */
		event_signal_point(EVENT_MAP, -1, -1);

		Term_flush();
		verify_panel();

		player->upkeep->notice |= (PN_COMBINE);
		player->upkeep->update |= (PU_TORCH | PU_INVEN);
		player->upkeep->update |= (PU_BONUS | PU_HP | PU_SPELLS);
		player->upkeep->update |= (PU_UPDATE_VIEW | PU_MONSTERS);
		player->upkeep->redraw |= (PR_BASIC | PR_EXTRA | PR_MAP | PR_INVEN |
								   PR_EQUIP | PR_MESSAGE | PR_MONSTER |
								   PR_OBJECT | PR_MONLIST | PR_ITEMLIST);

		(void)Term_clear_all();
		handle_stuff(player);
		move_cursor_relative(player->grid.x, player->grid.y);

		(void)Term_redraw_all();
	}

	Term_activate(old);

	redraw_all_windows(a, false);
}

static errr term_xtra_event(int v)
{
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	redraw_all_windows(subwindow->app, true);

	if (v) {
		while (true) {
			for (int i = 0; i < DEFAULT_IDLE_UPDATE_PERIOD; i++) {
				if (terms_suspending) {
					signals_perform_deferred_suspend();
				}
				if (get_event(subwindow->app)) {
					return 0;
				}
				if (terms_disconnecting) {
					return 0;
				}
				SDL_Delay(subwindow->window->delay);
			}
			idle_update();
		}
	} else {
		if (terms_suspending) {
			signals_perform_deferred_suspend();
		}
		(void) get_event(subwindow->app);
	}

	return 0;
}

static errr term_xtra_flush(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event)) {
		switch (event.type) {
			case SDL_WINDOWEVENT:
				handle_windowevent(&g_app, &event.window);
				break;
		}
	}
	g_app.ignore_repeated_key = true;

	return 0;
}

static errr term_xtra_clear(void)
{
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	render_fill_rect(subwindow->window,
			subwindow->texture, &subwindow->inner_rect, &subwindow->color);

	sdlpui_signal_redraw(subwindow->window);

	return 0;
}

static errr term_xtra_fresh(void)
{
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	sdlpui_signal_redraw(subwindow->window);
	sdlpui_begin_focus_transaction();
	if (!sdlpui_any_dialog_with_focus()) {
		sdlpui_end_focus_transaction();
		try_redraw_window(subwindow->window);
	} else {
		sdlpui_end_focus_transaction();
	}

	return 0;
}

static errr term_xtra_delay(int v)
{
	if (v > 0) {
		term_xtra_event(0);
		SDL_Delay(v);
	}

	return 0;
}

static errr term_xtra_react(void)
{
	init_colors(&g_app);

	return 0;
}

static errr term_xtra_alive(int v)
{
	unsigned i;

	if (v) {
		/* Resuming:  if we were fullscreen, go back to that */
		for (i = 0; i < MAX_WINDOWS; ++i) {
			struct sdlpui_window *w = get_window_direct(&g_app, i);

			if (w && w->window && w->withdrawn_fullscreen) {
				if (toggle_fullscreen(w)) {
					w->withdrawn_fullscreen = false;
				}
			}
		}
	} else {
		/* Suspending:  if we are fullscreen, withdraw from that */
		for (i = 0; i < MAX_WINDOWS; ++i) {
			struct sdlpui_window *w = get_window_direct(&g_app, i);

			if (w && w->window && (w->flags
					& SDL_WINDOW_FULLSCREEN_DESKTOP)) {
				if (toggle_fullscreen(w)) {
					w->withdrawn_fullscreen = true;
				}
			}
		}
	}
	return 0;
}

static errr term_xtra_hook(int n, int v)
{
	switch (n) {
		case TERM_XTRA_EVENT:
			return term_xtra_event(v);
		case TERM_XTRA_DELAY:
			return term_xtra_delay(v);
		case TERM_XTRA_FLUSH:
			return term_xtra_flush();
		case TERM_XTRA_CLEAR:
			return term_xtra_clear();
		case TERM_XTRA_FRESH:
			return term_xtra_fresh();
		case TERM_XTRA_REACT:
			return term_xtra_react();
		case TERM_XTRA_ALIVE:
			return term_xtra_alive(v);
		default:
			return 0;
	}
}

static errr term_curs_hook(int col, int row)
{
	/*
	 * Signalling that a redraw is necessary is done in term_xtra_fresh().
	 */
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	render_cursor(subwindow, col, row, false);

	return 0;
}

static errr term_bigcurs_hook(int col, int row)
{
	/*
	 * Signalling that a redraw is necessary is done in term_xtra_fresh().
	 */
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	render_cursor(subwindow, col, row, true);

	return 0;
}

static errr term_wipe_hook(int col, int row, int n)
{
	/*
	 * Signalling that a redraw is necessary is done in term_xtra_fresh().
	 */
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	SDL_Rect rect = {
		subwindow->inner_rect.x + col * subwindow->font_width,
		subwindow->inner_rect.y + row * subwindow->font_height,
		n * subwindow->font_width,
		subwindow->font_height
	};

	render_fill_rect(subwindow->window, subwindow->texture, &rect, &subwindow->color);

	return 0;
}

static errr term_text_hook(int col, int row, int n, int a, const wchar_t *s)
{
	/*
	 * Signalling that a redraw is necessary is done in term_xtra_fresh().
	 */
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	SDL_Color fg = subwindow->app->colors[a % MAX_COLORS];
	SDL_Color bg;

	switch (a / MULT_BG) {
		case BG_BLACK:
			bg = subwindow->color;
			break;
		case BG_SAME:
			bg = fg;
			break;
		case BG_DARK:
			bg = subwindow->app->colors[DEFAULT_SHADE_COLOR];
			break;
		default:
			/* debugging */
			bg = subwindow->app->colors[DEFAULT_ERROR_COLOR];
			break;
	}

	bg.a = subwindow->color.a;

	SDL_Rect rect = {
		subwindow->inner_rect.x + col * subwindow->font_width,
		subwindow->inner_rect.y + row * subwindow->font_height,
		n * subwindow->font_width,
		subwindow->font_height
	};

	render_fill_rect(subwindow->window, subwindow->texture, &rect, &bg);

	rect.w = subwindow->font_width;
	for (int i = 0; i < n; i++) {
		render_glyph_mono(subwindow->window,
				subwindow->font, subwindow->texture,
				rect.x, rect.y, &fg, (uint32_t) s[i]);
		rect.x += subwindow->font_width;
	}

	return 0;
}

static errr term_pict_hook(int col, int row, int n,
		const int *ap, const wchar_t *cp, const int *tap, const wchar_t *tcp)
{
	/*
	 * Signalling that a redraw is necessary is done in term_xtra_fresh().
	 */
	int dhrclip;
	struct subwindow *subwindow = Term->data;
	assert(subwindow != NULL);

	if (!current_graphics_mode || current_graphics_mode->grafID == GRAPHICS_NONE) {
		/*
		 * Do nothing unsuccessfully if asked to draw a tile while
		 * they're not enabled.  Could proceed in this function
		 * with no apparent ill effects, but that just wastes time.
		 */
		return -1;
	}
	assert(subwindow->window->graphics.texture != NULL);

	if (subwindow->window->graphics.overdraw_row) {
		dhrclip = Term_get_first_tile_row(Term) + tile_height - 1;
	} else {
		/*
		 * There's no double-height tiles so the value does not
		 * matter.
		 */
		dhrclip = 0;
	}

	for (int i = 0; i < n; i++) {
		render_tile_font_scaled(subwindow, col + i, row, tap[i], tcp[i], true, dhrclip);

		if (tap[i] == ap[i] && tcp[i] == cp[i]) {
			continue;
		}

		render_tile_font_scaled(subwindow, col + i, row, ap[i], cp[i], false, dhrclip);
	}

	return 0;
}

static void term_view_map_shared(struct subwindow *subwindow,
		SDL_Texture *map, int w, int h)
{
	render_all(subwindow->window);

	SDL_Rect dst = {
		0, 0,
		w + 2 * DEFAULT_VISIBLE_BORDER,
		h + 2 * DEFAULT_VISIBLE_BORDER
	};
	SDL_Rect full = {
		0, 0,
		subwindow->window->full_rect.w,
		subwindow->window->full_rect.h
	};
	fit_rect_in_rect_proportional(&dst, &full);

	dst.x = (subwindow->window->full_rect.w - dst.w) / 2;
	dst.y = (subwindow->window->full_rect.h - dst.h) / 2;
	resize_rect(&dst,
			DEFAULT_VISIBLE_BORDER, DEFAULT_VISIBLE_BORDER,
			-DEFAULT_VISIBLE_BORDER, -DEFAULT_VISIBLE_BORDER);

	render_all(subwindow->window);
	SDL_SetRenderTarget(subwindow->window->renderer, NULL);
	SDL_RenderCopy(subwindow->window->renderer, map, NULL, &dst);

	/* render borders around the whole map */
	resize_rect(&dst,
			-DEFAULT_VISIBLE_BORDER, -DEFAULT_VISIBLE_BORDER,
			DEFAULT_VISIBLE_BORDER, DEFAULT_VISIBLE_BORDER);
	render_outline_rect_width(subwindow->window,
			NULL, &dst, &subwindow->borders.color, DEFAULT_VISIBLE_BORDER);

	SDL_RenderPresent(subwindow->window->renderer);

	wait_anykey(subwindow->app);
}

static void term_view_map_tile(struct subwindow *subwindow)
{
	assert(subwindow->window->graphics.id != GRAPHICS_NONE);

	SDL_Rect tile = {
		0, 0, REASONABLE_MAP_TILE_WIDTH, REASONABLE_MAP_TILE_HEIGHT
	};
	SDL_Rect source = {
		0, 0,
		subwindow->window->graphics.tile_pixel_w,
		subwindow->window->graphics.tile_pixel_h
	};

	fit_rect_in_rect_proportional(&tile, &source);

	int w = tile.w * cave->width;
	int h = tile.h * cave->height;

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

	SDL_Texture *map = make_subwindow_texture(subwindow->window, w, h);
	assert(map != NULL);

	render_clear(subwindow->window, map, &subwindow->color);

	for (int y = 0; y < cave->height; y++) {
		tile.y = y * tile.w;
		for (int x = 0; x < cave->width; x++) {
			tile.x = x * tile.h;
			render_grid_cell_tile(subwindow, map, tile, x, y);
		}
	}

	SDL_Rect cursor = {player->grid.x * tile.w, player->grid.y * tile.h, tile.w,
					   tile.h};

	/* render cursor around player */
	render_outline_rect_width(subwindow->window,
			map, &cursor, &subwindow->app->colors[DEFAULT_SUBWINDOW_CURSOR_COLOR],
			/* XXX some arbitrary values that look ok at the moment */
			MIN(MIN(tile.w / 4, tile.h / 4),
				DEFAULT_VISIBLE_BORDER));

	term_view_map_shared(subwindow, map, w, h);

	SDL_DestroyTexture(map);

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
}

static void term_view_map_text(struct subwindow *subwindow)
{
	int w = subwindow->font_width * cave->width;
	int h = subwindow->font_height * cave->height;

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

	SDL_Texture *map = make_subwindow_texture(subwindow->window, w, h);
	assert(map != NULL);

	render_clear(subwindow->window, map, &subwindow->color);

	for (int y = 0; y < cave->height; y++) {
		for (int x = 0; x < cave->width; x++) {
			render_grid_cell_text(subwindow, map, x, y);
		}
	}

	SDL_Rect cursor = {
		player->grid.x * subwindow->font_width,
		player->grid.y * subwindow->font_height,
		subwindow->font_width,
		subwindow->font_height
	};

	/* render cursor around player */
	render_outline_rect_width(subwindow->window,
			map, &cursor, &subwindow->app->colors[DEFAULT_SUBWINDOW_CURSOR_COLOR],
			/* XXX some arbitrary values that look reasonable at the moment */
			MIN(MIN(subwindow->font_width / 4,
					subwindow->font_height / 4),
				DEFAULT_VISIBLE_BORDER));

	term_view_map_shared(subwindow, map, w, h);

	SDL_DestroyTexture(map);

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
}

static void term_view_map_hook(term *terminal)
{
	struct subwindow *subwindow = terminal->data;
	if (subwindow->window->graphics.id == GRAPHICS_NONE) {
		term_view_map_text(subwindow);
	} else {
		term_view_map_tile(subwindow);
	}
}

#ifdef MSYS2_ENCODING_WORKAROUND
/*
 * Override the default character encoding in MSYS2 for better handling in
 * term_text_hook() of characters that don't fall in the ASCII range.  See
 * init_sdl2() for more details about the default character encoding in MSYS2.
 */

/**
 * Convert UTF-8 to UTF-16 with each UTF-16 in the native byte order and
 * lossily change any code point that requires a surrogate pair to U+FFFD.
 * Return the total number of code points that would be generated by
 * converting the * UTF-8 input.
 *
 * \param dest Points to the buffer in which to store the conversion.  May be
 * NULL.
 * \param src Is a null-terminated UTF-8 sequence.
 * \param n Is the maximum number of code points to store in dest.
 *
 * In case of malformed UTF-8, inserts a U+FFFD in the converted output at the
 * point of the error.
 */
static size_t term_mbcs_sdl2_msys2(wchar_t *dest, const char *src, int n)
{
	size_t nout = (n > 0) ? n : 0;
	size_t count = 0;

	while (1) {
		/*
		 * Default to U+FFFD to indicate an erroneous UTF-8 sequence
		 * that could not be decoded.  Follow "best practice"
		 * recommended by the Unicode 6 standard:  an erroneous
		 * sequence ends as soon as a disallowed byte is encountered.
		 */
		uint32_t decoded = 0xfffd;

		if (((unsigned int) *src & 0x80) == 0) {
			/*
			 * Encoded as a single byte:  U+0000 to U+007F ->
			 * 0xxxxxxx.
			 */
			if (*src == 0) {
				if (dest && count < nout) {
					dest[count] = 0;
				}
				break;
			}
			decoded = *src;
			++src;
		} else if (((unsigned int) *src & 0xe0) == 0xc0) {
			/*
			 * Encoded as two bytes:  U+0080 to U+07FF ->
			 * 110xxxxx 10xxxxxx.
			 */
			uint32_t part = ((uint32_t) *src & 0x1f) << 6;

			++src;
			/*
			 * Check that the first two bits of the continuation
			 * byte are valid and the encoding is not overlong.
			 */
			if (((unsigned int) *src & 0xc0) == 0x80
					&& part > 0x40) {
				decoded = part + ((uint32_t) *src & 0x3f);
				++src;
			}
		} else if (((unsigned int) *src & 0xf0) == 0xe0) {
			/*
			 * Encoded as three bytes:  U+0800 to U+FFFF ->
			 * 1110xxxx 10xxxxxx 10xxxxxx.
			 */
			uint32_t part = ((uint32_t) *src & 0xf) << 12;

			++src;
			if (((unsigned int) *src & 0xc0) == 0x80) {
				part += ((uint32_t) *src & 0x3f) << 6;
				++src;
				/*
				 * The second part of the test rejects
				 * overlong encodings.  The third part
				 * rejects encodings of U+D800 to U+DFFF,
				 * reserved for surrogate pairs.
				 */
				if (((unsigned int) *src & 0xc0) == 0x80
						&& part >= 0x800
						&& (part & 0xf800) != 0xd800) {
					decoded = part
						+ ((uint32_t) *src & 0x3f);
					++src;
				}
			}
		} else if (((unsigned int) *src & 0xf8) == 0xf0) {
			/*
			 * Encoded as four bytes:  U+10000 to U+1FFFFF ->
			 * 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx.
			 */
			uint32_t part = ((uint32_t) *src & 0x7) << 18;

			++src;
			if (((unsigned int) *src & 0xc0) == 0x80) {
				part += ((uint32_t) * src & 0x3f) << 12;
				++src;
				/*
				 * The second part of the test rejects
				 * overlong encodings.  The third part
				 * rejects code points beyond U+10FFFF which
				 * can't be encoded in UTF-16.
				 */
				if (((unsigned int) *src & 0xc0) == 0x80
						&& part >= 0x10000
						&& (part & 0xff0000)
						<= 0x100000) {
					part += ((uint32_t) *src & 0x3f) << 6;
					++src;
					if (((unsigned int) *src & 0xc0)
							== 0x80) {
						decoded = part
							+ ((uint32_t) *src
							& 0x3f);
						++src;
					}
				}
			}
		} else {
			/*
			 * Either an impossible byte or one that signals the
			 * start of a five byte or longer encoding.
			 */
			++src;
		}
		if (dest && count < nout) {
			if (decoded >= 0x10000) {
				/*
				 * Would require a surrogate pair to represent
				 * accurately.  Substitute U+FFFD instead.
				 */
				assert(decoded <= 0x10FFFF);
				dest[count] = (wchar_t) 0xfffd;
			} else {
				/*
				 * By the decoding logic, the decoded value
				 * should not match part of surrogate pair.
				 */
				assert(decoded < 0xd800 || decoded > 0xdfff);
				dest[count] = (wchar_t) decoded;
			}
		}
		++count;
	}
	return count;
}

/**
 * Convert a UTF-16 stored in the native byte order to UTF-8.
 * \param s Points to the buffer where the conversion should be stored.
 * That buffer must have at least term_wcsz_sdl2_msys2() bytes.
 * \param wchar Is the UTF-16 value to convert.
 * \return The returned value is the number of bytes written to s or -1
 * if the UTF-16 value could not be converted.
 *
 * This is a necessary counterpart to term_mbcs_sdl2_msys2():  since we
 * are overriding the default multibyte to wide character conversion, need
 * to override the reverse conversion as well.
 */
static int term_wctomb_sdl2_msys2(char *s, wchar_t wchar)
{
	if ((unsigned int) wchar <= 0x7f) {
		*s = wchar;
		return 1;
	}
	if ((unsigned int) wchar < 0x7ff) {
		*s++ = 0xc0 + (((unsigned int) wchar & 0x7c0) >> 6);
		*s++ = 0x80 + ((unsigned int) wchar & 0x3f);
		return 2;
	}
	/* Refuse to encode a value reserved for surrogate pairs in UTF-16. */
	if ((unsigned int) wchar >= 0xd800 && (unsigned int) wchar <= 0xdfff) {
		return -1;
	}
	*s++ = 0xe0 + (((unsigned int) wchar & 0xf000) >> 12);
	*s++ = 0x80 + (((unsigned int) wchar & 0xfc0) >> 6);
	*s++ = 0x80 + ((unsigned int) wchar & 0x3f);
	return 3;
}

/**
 * Return whether a UTF-16 value is printable.
 *
 * This is a necessary counterpart to term_mbcs_sdl2_msys2() so that
 * screening of wide characters in the core's text_out_to_screen() is
 * consistent with what term_mbcs_sdl2_msys2() does.
 */
static int term_iswprint_sdl2_msys2(wint_t wc)
{
	/*
	 * Upcast the UTF-16 value to UTF-32 since the UTF-16 value is either
	 * equal to the code point's value or is part of a surrogate pair.
	 */
	return utf32_isprint((uint32_t) wc);
}

/**
 * Return the maximum number of bytes needed for a multibyte encoding of a
 * wchar.
 */
static int term_wcsz_sdl2_msys2(void)
{
	/*
	 * UTF-8 takes at most 3 bytes to encode a code point that can be
	 * encoded with a single 16-bit quantity in UTF-16.
	 */
	return 3;
}

#endif /* MSYS2_ENCODING_WORKAROUND */

static SDL_Texture *load_image(const struct sdlpui_window *window,
		const char *path)
{
	SDL_Surface *surface = IMG_Load(path);
	if (surface == NULL) {
		quit_fmt("cannot load image '%s': %s", path, IMG_GetError());
	}
	SDL_Texture *texture = SDL_CreateTextureFromSurface(window->renderer, surface);
	if (texture == NULL) {
		quit_fmt("cannot create texture from image '%s': %s", path, SDL_GetError());
	}
	SDL_FreeSurface(surface);

	return texture;
}

static void load_wallpaper(struct sdlpui_window *window, const char *path)
{
	if (window->wallpaper.mode == WALLPAPER_DONT_SHOW) {
		return;
	}
	if (window->wallpaper.mode == WALLPAPER_INVALID) {
		quit_fmt("invalid wallpaper mode in window %u", window->index);
	}

	SDL_Texture *wallpaper = load_image(window, path);
	assert(wallpaper != NULL);

	if (window->wallpaper.mode == WALLPAPER_TILED) {
		int w;
		int h;
		SDL_QueryTexture(wallpaper, NULL, NULL, &w, &h);

		SDL_Rect dst = {0, 0, w, h};

		/* make wallpaper 1/4 to 1/2 of the window's width and height
		 * that would be 4 to 16 calls to RenderCopy in wallpaper rendering function */
		while (w < window->inner_rect.w / 4) {
			w *= 2;
		}
		while (h < window->inner_rect.h / 4) {
			h *= 2;
		}
		window->wallpaper.texture = make_subwindow_texture(window, w, h);
		window->wallpaper.w = w;
		window->wallpaper.h = h;

		SDL_Color color = {0};
		render_clear(window, window->wallpaper.texture, &color);

		for (dst.y = 0; dst.y < h; dst.y += dst.h) {
			for (dst.x = 0; dst.x < w; dst.x += dst.w) {
				SDL_RenderCopy(window->renderer, wallpaper, NULL, &dst);
			}
		}
		SDL_DestroyTexture(wallpaper);
	} else {
		SDL_QueryTexture(wallpaper, NULL, NULL,
				&window->wallpaper.w, &window->wallpaper.h);
		window->wallpaper.texture = wallpaper;
	}
}

static void load_default_wallpaper(struct sdlpui_window *window)
{
	if (window->wallpaper.mode == WALLPAPER_DONT_SHOW) {
		return;
	}

	char path[4096];
	path_build(path, sizeof(path), DEFAULT_WALLPAPER_DIR, DEFAULT_WALLPAPER);

	load_wallpaper(window, path);
}

static void load_default_window_icon(const struct sdlpui_window *window)
{
	char path[4096];
	path_build(path, sizeof(path), DEFAULT_WINDOW_ICON_DIR, DEFAULT_WINDOW_ICON);

	SDL_Surface *surface = IMG_Load(path);
	assert(surface != NULL);

	SDL_SetWindowIcon(window->window, surface);

	SDL_FreeSurface(surface);
}

static void load_graphics(struct sdlpui_window *window, graphics_mode *mode)
{
	assert(window->graphics.texture == NULL);

	current_graphics_mode = mode;
	use_graphics = mode->grafID;

	if (use_graphics == GRAPHICS_NONE) {
		tile_width = 1;
		tile_height = 1;
	} else {
		size_t i;
		char path[4096];
		path_build(path, sizeof(path), mode->path, mode->file);
		if (!file_exists(path)) {
			quit_fmt("cannot load graphics: file '%s' doesn't exist", path);
		}

		window->graphics.texture = load_image(window, path);
		assert(window->graphics.texture != NULL);

		window->graphics.tile_pixel_w = mode->cell_width;
		window->graphics.tile_pixel_h = mode->cell_height;

		window->graphics.overdraw_row = mode->overdrawRow;
		window->graphics.overdraw_max = mode->overdrawMax;

		for (i = 0; i < N_ELEMENTS(window->subwindows); i++) {
			if (window->subwindows[i] &&
					window->subwindows[i]->term) {
				window->subwindows[i]->term->dblh_hook =
					(window->graphics.overdraw_row) ?
					is_dh_tile : NULL;
			}
		}
	}

	if (character_dungeon) {
		reset_visuals(true);
	}

	window->graphics.id = mode->grafID;
}

static void reload_all_graphics(struct my_app *a, graphics_mode *mode)
{
	if (mode == NULL) {
		return;
	}

	for (size_t i = 0; i < MAX_WINDOWS; i++) {
		struct sdlpui_window *window = get_window_direct(a, i);
		if (window == NULL) {
			continue;
		}

		free_graphics(&window->graphics);
		memset(&window->graphics, 0, sizeof(window->graphics));
		window->graphics.texture = NULL;

		load_graphics(window, mode);
	}
}

static const struct font_info *find_font_info(const struct font_info *fonts,
		int nfonts, const char *name)
{
	int i;

	for (i = 0; i < nfonts; i++) {
		if (streq(fonts[i].name, name)) {
			return &fonts[i];
		}
	}

	return NULL;
}

static void make_font_cache(const struct sdlpui_window *window,
		struct font *font)
{
	const int glyph_w = font->ttf.glyph.w;
	const int glyph_h = font->ttf.glyph.h;
	/*
	 * Limit the horizontal size of the texture for the cached font to
	 * avoid bumping into limits in the renderer.
	 */
	const size_t ncol = 16;

	font->cache.texture = make_subwindow_texture(window,
		(int)ncol * glyph_w,
		(int)((ASCII_CACHE_SIZE + (ncol - 1)) / ncol) * glyph_h);
	assert(font->cache.texture != NULL);

	/* fill texture with white transparent pixels */
	SDL_Color white = {0xFF, 0xFF, 0xFF, 0};
	render_clear(window, font->cache.texture, &white);
	/* restore the alpha; we will render glyphs in white */
	white.a = 0xFF;

	for (size_t i = 0, icol = 0, irow = 0; i < ASCII_CACHE_SIZE; i++) {
		SDL_Surface *surface = TTF_RenderGlyph_Blended(font->ttf.handle,
				(Uint16) g_ascii_codepoints_for_cache[i], white);
		if (surface == NULL) {
			quit_fmt("font cache rendering failed for '%c'"
				" (ASCII %lu) in font '%s': %s",
				g_ascii_codepoints_for_cache[i],
				(unsigned long)g_ascii_codepoints_for_cache[i],
				font->info->name, TTF_GetError());
		}

		SDL_Texture *texture = SDL_CreateTextureFromSurface(window->renderer, surface);
		if (texture == NULL) {
			quit_fmt("cannot create texture for cache in font '%s': %s",
					font->info->name, SDL_GetError());
		}

		SDL_Rect src = {0, 0, surface->w, surface->h};
		SDL_Rect dst = {glyph_w * icol, glyph_h * irow, glyph_w, glyph_h};

		crop_rects(&src, &dst);

		SDL_RenderCopy(window->renderer, texture, &src, &dst);

		font->cache.rects[i] = dst;

		SDL_FreeSurface(surface);
		SDL_DestroyTexture(texture);

		if (icol < ncol - 1) {
			++icol;
		} else {
			icol = 0;
			++irow;
		}
	}
}

static struct font *make_font(const struct sdlpui_window *window,
		const struct font_info *info, int size)
{
	struct font *font;

	if (!info) {
		return NULL;
	}
	font = mem_zalloc(sizeof(*font));
	font->info = mem_alloc(sizeof(*font->info));
	font->info->name = string_make(info->name);
	font->info->index = info->index;
	font->info->type = info->type;
	font->size = size;

	font->cache.texture = NULL;

	if (!load_font(font)) {
		free_font(font);
		return NULL;
	}
	make_font_cache(window, font);

	return font;
}

static bool reload_font(struct subwindow *subwindow,
		const struct font_info *info, int size)
{
	struct font *new_font = make_font(subwindow->window, info, size);
	int min_w, min_h;

	if (!new_font || !is_usable_font_for_subwindow(new_font, subwindow,
			&subwindow->sizing_rect)) {
		free_font(new_font);
		return false;
	}

	get_minimum_subwindow_size(subwindow->index == MAIN_SUBWINDOW,
		new_font->ttf.glyph.w, new_font->ttf.glyph.h, &min_w, &min_h);
	coerce_rect_in_rect(&subwindow->sizing_rect,
		&subwindow->window->inner_rect, min_w, min_h);

	free_font(subwindow->font);
	subwindow->font = new_font;

	resize_subwindow(subwindow);

	return true;
}

static bool load_font(struct font *font)
{
	const char *path;
	char *path_allocated;

	SDL_assert(font);
	SDL_assert(font->info);
	SDL_assert(font->info->name);

	if (font->info->index == -1) {
		path_allocated = NULL;
		path = font->info->name;
	} else {
		size_t allocated_sz = strlen(font->info->name)
			+ strlen(ANGBAND_DIR_FONTS) + 8;

		path_allocated = mem_alloc(allocated_sz);
		path_build(path_allocated, allocated_sz, ANGBAND_DIR_FONTS,
			font->info->name);
		path = path_allocated;
	}

	font->ttf.handle = TTF_OpenFont(path, font->size);
	if (font->ttf.handle == NULL) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
			"TTF_OpenFont() failed for '%s': %s\n", path,
			TTF_GetError());
		if (path_allocated) {
			mem_free(path_allocated);
		}
		return false;
	}

	font->ttf.glyph.h = TTF_FontHeight(font->ttf.handle);

	if (TTF_GlyphMetrics(font->ttf.handle, GLYPH_FOR_ADVANCE, NULL, NULL,
			NULL, NULL, &font->ttf.glyph.w) != 0) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
			"TTF_GlyphMetrics() failed for '%s': %s\n", path,
			TTF_GetError());
		if (path_allocated) {
			mem_free(path_allocated);
		}
		return false;
	}

	if (path_allocated) {
		mem_free(path_allocated);
	}
	TTF_SetFontHinting(font->ttf.handle, DEFAULT_FONT_HINTING);

	return true;
}

static void free_font_info(struct font_info *font_info)
{
	string_free(font_info->name);
}

static void free_font(struct font *font)
{
	if (!font) {
		return;
	}
	free_font_info(font->info);
	mem_free(font->info);
	if (font->ttf.handle != NULL) {
		TTF_CloseFont(font->ttf.handle);
	}
	if (font->cache.texture != NULL) {
		SDL_DestroyTexture(font->cache.texture);
	}
	mem_free(font);
}

static void recreate_textures(struct my_app *a, bool all)
{
	int i;

	reload_all_graphics(a, current_graphics_mode);
	for (i = 0; i < MAX_WINDOWS; ++i) {
		struct sdlpui_window *w = &a->windows[i];
		struct sdlpui_dialog *d;
		int j;

		if (!w->loaded) {
			continue;
		}

		/*
		 * Recreate the dynamic texture used to cache the dialog font.
		 */
		if (w->dialog_font->cache.texture) {
			SDL_DestroyTexture(w->dialog_font->cache.texture);
			w->dialog_font->cache.texture = NULL;
			make_font_cache(w, w->dialog_font);
		}

		/* Recreate the static texture used for the stipple pattern. */
		if (all && w->stipple.texture) {
			SDL_DestroyTexture(w->stipple.texture);
			w->stipple = sdlpui_compute_stipple(w->renderer);
		}

		/*
		 * Recreate the texture used for the wallpaper.  That texture
		 * is dynamic if the wallpapering mode is WALLPAPER_TILED;
		 * otherwise, that texture is static.
		 */
		if (w->wallpaper.mode != WALLPAPER_DONT_SHOW
				&& w->wallpaper.texture && (all
				|| w->wallpaper.mode == WALLPAPER_TILED)) {
			SDL_DestroyTexture(w->wallpaper.texture);
			w->wallpaper.texture = NULL;
			if (w->config) {
				load_wallpaper(w, w->config->wallpaper_path);
			} else {
				load_default_wallpaper(w);
			}
		}

		/*
		 * Recreate the textures for subwindows; those are all
		 * dynamic.
		 */
		for (j = 0; j < MAX_SUBWINDOWS; ++j) {
			struct subwindow *sw = w->subwindows[j];

			if (!sw) {
				continue;
			}
			if (!sw->texture) {
				SDL_DestroyTexture(sw->texture);
				sw->texture = make_subwindow_texture(w,
					sw->full_rect.w, sw->full_rect.h);
				SDL_assert(sw->texture);
			}
			if (!sw->aux_texture) {
				SDL_DestroyTexture(sw->aux_texture);
				sw->aux_texture =
					make_subwindow_texture(w, 1, 1);
				SDL_assert(sw->aux_texture);
			}
			if (sw->font->cache.texture) {
				SDL_DestroyTexture(sw->font->cache.texture);
				sw->font->cache.texture = NULL;
				make_font_cache(w, sw->font);
			}
		}

		/*
		 * Recreate any textures used by dialogs or menus in the window.
		 */
		for (d = w->d_head; d; d = d->next) {
			if (d->recreate_textures_callback) {
				(*d->recreate_textures_callback)(d, w, all);
			}
		}
	}

	refresh_angband_terms(a);
}

static bool is_ok_col_row(const struct subwindow *subwindow,
		const SDL_Rect *rect, int cell_w, int cell_h)
{
	int min_w, min_h;

	get_minimum_subwindow_size(subwindow->index == MAIN_SUBWINDOW,
		cell_w, cell_h, &min_w, &min_h);

	if (rect->w < min_w || rect->h < min_h) {
		return false;
	}

	return true;
}

static bool adjust_subwindow_geometry(const struct sdlpui_window *window,
		struct subwindow *subwindow)
{
	if (!subwindow->loaded && subwindow->config == NULL) {
		/* lets center it then */
		subwindow->full_rect.x = MAX(window->inner_rect.x,
				(window->inner_rect.w - subwindow->full_rect.w) / 2);
		subwindow->full_rect.y = MAX(window->inner_rect.y,
				(window->inner_rect.h - subwindow->full_rect.h) / 2);
	}

	/* coordinates of inner rect are relative to that of outer rect
	 * (really, they are relative to subwindow's texture) */
	subwindow->inner_rect.x = 0;
	subwindow->inner_rect.y = 0;
	subwindow->inner_rect.w = subwindow->full_rect.w;
	subwindow->inner_rect.h = subwindow->full_rect.h;

	memset(&subwindow->sizing_rect, 0, sizeof(subwindow->sizing_rect));

	resize_rect(&subwindow->inner_rect,
			DEFAULT_BORDER, DEFAULT_BORDER,
			-DEFAULT_BORDER, -DEFAULT_BORDER);

	subwindow->borders.width = DEFAULT_VISIBLE_BORDER;

	subwindow->font_width = subwindow->font->ttf.glyph.w;
	subwindow->font_height = subwindow->font->ttf.glyph.h;

	subwindow->cols = subwindow->inner_rect.w / subwindow->font_width;
	subwindow->rows = subwindow->inner_rect.h / subwindow->font_height;

	subwindow->inner_rect.w = subwindow->cols * subwindow->font_width;
	subwindow->inner_rect.h = subwindow->rows * subwindow->font_height;

	subwindow->inner_rect.x =
		(subwindow->full_rect.w - subwindow->inner_rect.w) / 2;
	subwindow->inner_rect.y =
		(subwindow->full_rect.h - subwindow->inner_rect.h) / 2;

	if (!is_ok_col_row(subwindow,
				&subwindow->full_rect, subwindow->font_width, subwindow->font_height))
	{
		return false;
	}

	if (!is_rect_in_rect(&subwindow->full_rect, &window->inner_rect)) {
		subwindow->borders.error = true;
	}

	return true;
}

static void sort_to_top_aux(struct sdlpui_window *window,
		size_t *next_subwindow, struct subwindow **subwindows,
		size_t num_subwindows, bool top, bool always_top)
{
	if (*next_subwindow == num_subwindows) {
		return;
	}

	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		if (window->subwindows[i] != NULL
				&& window->subwindows[i]->top == top
				&& window->subwindows[i]->always_top == always_top)
		{
			subwindows[(*next_subwindow)++] = window->subwindows[i];
		}
	}

	assert(*next_subwindow <= num_subwindows);
}

static void sort_to_top(struct sdlpui_window *window)
{
	struct subwindow *tmp[N_ELEMENTS(window->subwindows)] = {NULL};
	assert(sizeof(window->subwindows) == sizeof(tmp));

	size_t num_subwindows = 0;
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		if (window->subwindows[i] != NULL) {
			num_subwindows++;
		}
	}

	/* and that's how we sort here :) */
	size_t current = 0;
	sort_to_top_aux(window, &current, tmp, num_subwindows, false, false);
	sort_to_top_aux(window, &current, tmp, num_subwindows, true,  false);
	sort_to_top_aux(window, &current, tmp, num_subwindows, false, true);
	sort_to_top_aux(window, &current, tmp, num_subwindows, true,  true);

	memcpy(window->subwindows, tmp, sizeof(window->subwindows));
}

static void bring_to_top(struct sdlpui_window *window,
		struct subwindow *subwindow)
{
#ifndef NDEBUG
	bool found_subwindow_in_window = false;
#endif

	assert(subwindow->window == window);
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		if (window->subwindows[i] != NULL) {
			window->subwindows[i]->top = false;
#ifndef NDEBUG
			if (window->subwindows[i] == subwindow) {
				found_subwindow_in_window = true;
			}
#endif
		}
	}
	assert(found_subwindow_in_window);

	subwindow->top = true;

	sort_to_top(window);
}

static void adjust_status_bar_geometry(struct sdlpui_window *window)
{
	int mw, mh;

	if (window->status_bar->ftb->query_minimum_size) {
		(*window->status_bar->ftb->query_minimum_size)(
			window->status_bar, window, &mw, &mh);
	} else {
		(*window->status_bar->ftb->query_natural_size)(
			window->status_bar, window, &mw, &mh);
	}
	assert(mw <= window->full_rect.w);
	if (window->status_bar->ftb->resize) {
		(*window->status_bar->ftb->resize)(window->status_bar, window,
			window->full_rect.w, mh);
	} else {
		window->status_bar->rect.w = window->full_rect.w;
		window->status_bar->rect.h = mh;
	}
}

static struct subwindow *get_subwindow_by_index(
		const struct sdlpui_window *window, unsigned index,
		bool visible)
{
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];

		if (subwindow != NULL
				&& (visible ? subwindow->visible : true)
				&& subwindow->index == index)
		{
			return subwindow;
		}
	}

	return NULL;
}

static struct subwindow *get_subwindow_by_xy(
		const struct sdlpui_window *window, int x, int y)
{
	/* checking subwindows in z order */
	for (size_t i = N_ELEMENTS(window->subwindows); i > 0; i--) {
		struct subwindow *subwindow = window->subwindows[i - 1];

		if (subwindow != NULL && subwindow->visible) {
			if (is_point_in_rect(x, y, &subwindow->full_rect)) {
				return subwindow;
			}
		}
	}

	return NULL;
}

static void handle_button_open_subwindow(struct sdlpui_control *ctrl,
		struct sdlpui_dialog *dlg, struct sdlpui_window *window,
		enum sdlpui_action_hint hint)
{
	int tag = sdlpui_get_tag(ctrl);
	unsigned int index;
	struct subwindow *subwindow;
	int minw, minh;

	(void)hint;
	assert(tag >= 0);
	index = (unsigned int)tag;
	subwindow = get_subwindow_by_index(window, index, false);
	if (subwindow != NULL) {
		subwindow->visible = !subwindow->visible;
		if (subwindow->visible) {
			bring_to_top(window, subwindow);
		}
	} else if (is_subwindow_loaded(window->app, index)) {
		subwindow = transfer_subwindow(window, index);
		subwindow->visible = true;
		bring_to_top(window, subwindow);
		refresh_angband_terms(subwindow->app);
	} else {
		subwindow = make_subwindow(window, index);
		assert(subwindow != NULL);
		bring_to_top(window, subwindow);
		refresh_angband_terms(subwindow->app);
	}

	/*
	 * Changing which subwindows are displayed can change the minimum size
	 * for the window.
	 */
	get_minimum_window_size(window, &minw, &minh);
	SDL_SetWindowMinimumSize(window->window, minw, minh);

	redraw_all_windows(subwindow->app, false);
}

static void load_status_bar(struct sdlpui_window *window)
{
	struct sdlpui_control *c;
	unsigned int i;
	int w, h;

	window->status_bar = sdlpui_start_simple_menu(NULL, NULL,
		2 + N_ELEMENTS(window->subwindows)
		+ ((window->index == MAIN_WINDOW) ? 1 : 0), SDL_FALSE, SDL_TRUE,
		NULL, NULL, 0);
	c = sdlpui_get_simple_menu_next_unused(window->status_bar,
		SDLPUI_MFLG_NONE);
	sdlpui_create_submenu_button(c, "Menu", SDLPUI_HOR_CENTER,
		handle_menu_button, SDLPUI_CHILD_MENU_BELOW, 0, SDL_FALSE);
	if (window->index == MAIN_WINDOW) {
		/*
		 * For symmetry with the other windows, give the main window
		 * an entry in the menu.  As the main window is always visible
		 * while the application is hidden, that entry does not allow
		 * interaction.
		 */
		c = sdlpui_get_simple_menu_next_unused(window->status_bar,
			SDLPUI_MFLG_CAN_HIDE);
		sdlpui_create_menu_indicator(c, "A", SDLPUI_HOR_CENTER, 0,
			SDL_TRUE);
	}
	for (i = 1; i < (unsigned int)N_ELEMENTS(window->subwindows); ++i) {
		struct subwindow *subw =
			get_subwindow_by_index(window, i, false);

		c = sdlpui_get_simple_menu_next_unused(window->status_bar,
			SDLPUI_MFLG_CAN_HIDE);
		sdlpui_create_menu_toggle(c, format("%u", i),
			SDLPUI_HOR_CENTER, handle_button_open_subwindow,
			(int)i, SDL_FALSE, subw && subw->visible);
	}
	c = sdlpui_get_simple_menu_next_unused(window->status_bar,
		SDLPUI_MFLG_END_GRAVITY);
	window->move_button = c;
	sdlpui_create_menu_toggle(c, "Move", SDLPUI_HOR_CENTER,
		handle_button_movesize, 0, SDL_FALSE,
		window->move_state.active);
	c = sdlpui_get_simple_menu_next_unused(window->status_bar,
		SDLPUI_MFLG_END_GRAVITY);
	window->size_button = c;
	sdlpui_create_menu_toggle(c, "Size", SDLPUI_HOR_CENTER,
		handle_button_movesize, 1, SDL_FALSE,
		window->size_state.active);
	/*
	 * Anchored to the top left corner of the window and not dismissed
	 * when submenus are popped down.
	 */
	window->status_bar->rect.x = 0;
	window->status_bar->rect.y = 0;
	window->status_bar->pinned = SDL_TRUE;
	sdlpui_complete_simple_menu(window->status_bar, window);
	if (window->status_bar->ftb->query_minimum_size) {
		(*window->status_bar->ftb->query_minimum_size)(
			window->status_bar, window, &w, &h);
	} else {
		(*window->status_bar->ftb->query_natural_size)(
			window->status_bar, window, &w, &h);
	}
	if (w > window->full_rect.w) {
		quit("Window is too narrow for menu bar");
	} else if (w < window->full_rect.w) {
		if (window->status_bar->ftb->resize) {
			(*window->status_bar->ftb->resize)(window->status_bar,
				window, window->full_rect.w, h);
		} else {
			window->status_bar->rect.w = window->full_rect.w;
			window->status_bar->rect.h = h;
		}
	}
	sdlpui_popup_dialog(window->status_bar, window, SDL_FALSE);
}

static void fit_subwindow_in_window(const struct sdlpui_window *window,
		struct subwindow *subwindow)
{
	int min_w, min_h;

	get_minimum_subwindow_size(subwindow->index == MAIN_SUBWINDOW,
		subwindow->font->ttf.glyph.w, subwindow->font->ttf.glyph.h,
		&min_w, &min_h);
	coerce_rect_in_rect(&subwindow->full_rect, &window->inner_rect,
		min_w, min_h);
	if (!is_rect_in_rect(&subwindow->full_rect, &window->inner_rect)) {
		subwindow->borders.error = true;
		render_borders(subwindow);
	}
}

static void resize_window(struct sdlpui_window *window, int w, int h)
{
	if (window->full_rect.w == w
			&& window->full_rect.h == h
			&& window->status_bar->rect.w == w)
	{
		return;
	}

	window->full_rect.w = w;
	window->full_rect.h = h;

	adjust_status_bar_geometry(window);
	adjust_window_geometry(window);

	clear_all_borders(window);
	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL) {
			fit_subwindow_in_window(window, subwindow);
		}
	}

	redraw_window(window);
}

static void adjust_window_geometry(struct sdlpui_window *window)
{
	window->inner_rect.x = 0;
	window->inner_rect.y = 0;
	window->inner_rect.w = window->full_rect.w;
	window->inner_rect.h = window->full_rect.h;

	resize_rect(&window->inner_rect,
			0, window->status_bar->rect.h, 0, 0);

	if (window->inner_rect.w <= 0
			|| window->inner_rect.h <= 0) {
		quit_fmt("window %u is too small (%dx%d)",
				window->index, window->inner_rect.w, window->inner_rect.h);
	}
}

static void set_window_delay(struct sdlpui_window *window)
{
	assert(window->window != NULL);

	int display = SDL_GetWindowDisplayIndex(window->window);
	if (display < 0) {
		quit_fmt("cannot get display of window %u: %s",
				window->index, SDL_GetError());
	}

	SDL_DisplayMode mode;
	if (SDL_GetCurrentDisplayMode(display, &mode) != 0 ||
			mode.refresh_rate <= 0) {
		/* lets just guess; 60 fps is standard */
		mode.refresh_rate = 60;
	}
	/* delay in milliseconds; refresh rate in hz */
	window->delay = 1000 / mode.refresh_rate;
}

/** initialize miscellaneous things in window */
static void load_window(struct sdlpui_window *window)
{
	if (window->dialog_font == NULL) {
		const char *try_names[3];
		int try_sizes[3];
		int n_tries = 0, i = 0;

		if (window->config && window->config->font_name) {
			try_names[n_tries] = window->config->font_name;
			try_sizes[n_tries] = window->config->font_size;
			++n_tries;
		}
		try_names[n_tries] = DEFAULT_DIALOG_FONT;
		try_sizes[n_tries] = 0;
		++n_tries;
		if (window->app->font_count > 0 && window->app->fonts[0].name) {
			try_names[n_tries] = window->app->fonts[0].name;
			try_sizes[n_tries] = (window->app->fonts[0].type
				== FONT_TYPE_VECTOR) ?
				DEFAULT_VECTOR_FONT_SIZE : 0;
			++n_tries;
		}

		while (1) {
			const struct font_info *info;
			struct font_info *info_allocated;

			if (i >= n_tries) {
				quit_fmt("No usable status bar font for "
					"window %u; configured to use '%s'",
					window->index,
					try_names[0] + ((prefix(try_names[0], CUSTOM_FONT_PREFIX)) ? strlen(CUSTOM_FONT_PREFIX) : 0));
			}
			if (prefix(try_names[i], CUSTOM_FONT_PREFIX)) {
				info_allocated =
					mem_alloc(sizeof(*info_allocated));
				info_allocated->name = string_make(try_names[i]
					+ strlen(CUSTOM_FONT_PREFIX));
				info_allocated->index = -1;
				info_allocated->type =
					(is_bitmapped_font(try_names[i])) ?
					FONT_TYPE_RASTER : FONT_TYPE_VECTOR;
				info = info_allocated;
			} else {
				info_allocated = NULL;
				info = find_font_info(window->app->fonts,
					window->app->font_count, try_names[i]);
			}
			window->dialog_font = make_font(window, info,
				(info && info->type == FONT_TYPE_VECTOR) ?
				MIN(MAX(try_sizes[i], MIN_VECTOR_FONT_SIZE), MAX_VECTOR_FONT_SIZE) : 0);
			if (info_allocated) {
				free_font_info(info_allocated);
				mem_free(info_allocated);
			}
			if (window->dialog_font) {
				if (i > 0) {
					plog_fmt("Font '%s' unusable; "
						"substituting '%s'",
						try_names[0] + (prefix(try_names[0], CUSTOM_FONT_PREFIX) ? strlen(CUSTOM_FONT_PREFIX) : 0),
						try_names[i] + (prefix(try_names[i], CUSTOM_FONT_PREFIX) ? strlen(CUSTOM_FONT_PREFIX) : 0));
					if (window->config) {
						string_free(window->config->font_name);
						window->config->font_name =
							string_make(try_names[i]);
					}
				}
				break;
			}
			++i;
		}
	}
	window->stipple = sdlpui_compute_stipple(window->renderer);
	load_status_bar(window);
	window->infod = NULL;
	window->shorte = NULL;
	window->detaild = NULL;
	window->fontd = NULL;
	adjust_window_geometry(window);
	set_window_delay(window);
	if (window->wallpaper.mode != WALLPAPER_DONT_SHOW) {
		if (window->config == NULL) {
			load_default_wallpaper(window);
		} else {
			load_wallpaper(window, window->config->wallpaper_path);
		}
	}
	load_default_window_icon(window);
	if (window->graphics.id != GRAPHICS_NONE) {
		load_graphics(window, get_graphics_mode(window->graphics.id));
	}

	render_clear(window, NULL, &window->color);
	render_status_bar(window);

	window->loaded = true;
}

static bool choose_pixelformat(struct sdlpui_window *window,
		const struct SDL_RendererInfo *info)
{
#define TRY_SET_WINDOW_PIXELFORMAT(format) \
	case SDL_PIXELFORMAT_ ##format: window->pixelformat = SDL_PIXELFORMAT_ ##format;

	for (size_t i = 0; i < info->num_texture_formats; i++) {
		switch (info->texture_formats[i]) {
			TRY_SET_WINDOW_PIXELFORMAT(ARGB8888); return true;
			TRY_SET_WINDOW_PIXELFORMAT(RGBA8888); return true;
			TRY_SET_WINDOW_PIXELFORMAT(ABGR8888); return true;
			TRY_SET_WINDOW_PIXELFORMAT(BGRA8888); return true;
		}
	}
#undef TRY_SET_WINDOW_PIXELFORMAT

	return false;
}

static void start_window(struct sdlpui_window *window)
{
	int minw, minh;

	assert(!window->loaded);

	if (window->config == NULL) {
		window->window = SDL_CreateWindow(VERSION_NAME,
				window->full_rect.x, window->full_rect.y,
				window->full_rect.w, window->full_rect.h,
				SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_RESIZABLE);
	} else {
		/*
		 * For newer configuration files, stored_rect will have the
		 * desired size for fullscreen.  Older configuration files
		 * only save the size for whatever mode (fullscreen, not
		 * fullscreen) the game was in so those will already have the
		 * right size in full_rect.
		 */
		if (window->config->window_flags
				& SDL_WINDOW_FULLSCREEN_DESKTOP) {
			if (window->stored_rect.w &&
					window->stored_rect.h) {
				SDL_Rect tmp_rect = window->full_rect;

				window->full_rect = window->stored_rect;
				window->stored_rect = tmp_rect;
			}
		}
		window->window = SDL_CreateWindow(VERSION_NAME,
				window->full_rect.x, window->full_rect.y,
				window->full_rect.w, window->full_rect.h,
				window->config->window_flags);
	}
	assert(window->window != NULL);

	if (window->config == NULL) {
		window->renderer = SDL_CreateRenderer(window->window,
				-1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);
	} else {
		/* this is necessary for subwindows to have their own textures */
		window->config->renderer_flags |= SDL_RENDERER_TARGETTEXTURE;
		window->renderer = SDL_CreateRenderer(window->window,
				-1, window->config->renderer_flags);
	}
	if (window->renderer == NULL) {
		quit_fmt("cannot create renderer for window %u: %s",
				window->index, SDL_GetError());
	}

	SDL_RendererInfo info;
	if (SDL_GetRendererInfo(window->renderer, &info) != 0) {
		quit_fmt("cannot query renderer in window %u", window->index);
	}

	if (!choose_pixelformat(window, &info)) {
		quit_fmt("cannot choose pixelformat for window %u", window->index);
	}

	load_window(window);

	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		if (window->subwindows[i] != NULL) {
			load_subwindow(window, window->subwindows[i]);
		}
	}

	get_minimum_window_size(window, &minw, &minh);
	SDL_SetWindowMinimumSize(window->window, minw, minh);

	window->flags = SDL_GetWindowFlags(window->window);
	window->id = SDL_GetWindowID(window->window);
}

static void wipe_window_aux_config(struct sdlpui_window *window)
{
	window->config = mem_zalloc(sizeof(*window->config));
	assert(window->config != NULL);

	const struct sdlpui_window *main_window =
		get_window_direct(window->app, MAIN_WINDOW);
	assert(main_window != NULL);

	SDL_RendererInfo rinfo;
	if (SDL_GetRendererInfo(main_window->renderer, &rinfo) != 0) {
		quit_fmt("cannot get renderer info for main window: %s", SDL_GetError());
	}
	window->config->renderer_flags = rinfo.flags;
	window->config->renderer_index = -1;

	window->config->window_flags= SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;

	if (main_window->config == NULL) {
		char path[4096];
		path_build(path, sizeof(path), DEFAULT_WALLPAPER_DIR, DEFAULT_WALLPAPER);
		window->config->wallpaper_path = string_make(path);
		window->config->font_name = string_make(DEFAULT_DIALOG_FONT);
	} else {
		window->config->wallpaper_path = string_make(main_window->config->wallpaper_path);
		window->config->font_name = string_make(main_window->config->font_name);
		window->config->font_size = main_window->config->font_size;
	}

	int display = SDL_GetWindowDisplayIndex(main_window->window);
	if (display < 0) {
		quit_fmt("cannot get display from main window: %s", SDL_GetError());
	}

	/* center it on the screen */
	SDL_DisplayMode mode;
	SDL_GetCurrentDisplayMode(display, &mode);
	window->full_rect.w = mode.w / 2;
	window->full_rect.h = mode.h / 2;
	window->full_rect.x = mode.w / 4;
	window->full_rect.y = mode.h / 4;
	window->stored_rect.w = 0;
	window->stored_rect.h = 0;
	window->stored_rect.x = 0;
	window->stored_rect.y = 0;

	if (current_graphics_mode != NULL) {
		window->graphics.id = current_graphics_mode->grafID;
	}
}

/* initialize window with suitable hardcoded defaults */
static void wipe_window(struct sdlpui_window *window, int display)
{
	struct my_app *app = window->app;
	unsigned index = window->index;
	memset(window, 0, sizeof(*window));
	window->app = app;
	window->index = index;
	window->outlined_subwindow = (unsigned)-1;

	for (size_t j = 0; j < N_ELEMENTS(window->subwindows); j++) {
		window->subwindows[j] = NULL;
	}

	SDL_DisplayMode mode;
	if (SDL_GetCurrentDisplayMode(display, &mode) != 0) {
		quit_fmt("cannot get display mode for window %u: %s",
				window->index, SDL_GetError());
	}

	window->pixelformat = SDL_PIXELFORMAT_UNKNOWN;

	window->full_rect.w = mode.w;
	window->full_rect.h = mode.h;
	window->stored_rect.w = 0;
	window->stored_rect.h = 0;
	window->stored_rect.x = 0;
	window->stored_rect.y = 0;

	window->color = window->app->colors[DEFAULT_WINDOW_BG_COLOR];
	window->alpha = DEFAULT_ALPHA_FULL;

	window->wallpaper.texture = NULL;
	window->wallpaper.mode = WALLPAPER_TILED;

	window->stipple.texture = NULL;

	window->graphics.texture = NULL;
	window->graphics.id = GRAPHICS_NONE;

	window->withdrawn_fullscreen = false;

	window->config = NULL;
	window->inited = true;

	sdlpui_signal_redraw(window);
}

static void dump_subwindow(const struct subwindow *subwindow, ang_file *config)
{
#define DUMP_SUBWINDOW(sym, fmt, ...) \
	file_putf(config, "subwindow-" sym ":%u:" fmt "\n", subwindow->index, __VA_ARGS__)
	DUMP_SUBWINDOW("window", "%u:%d", subwindow->window->index,
			(subwindow->visible) ? 1 : 0);
	if (subwindow->window->flags & SDL_WINDOW_FULLSCREEN_DESKTOP) {
		DUMP_SUBWINDOW("full-rect", "%d:%d:%d:%d",
			subwindow->stored_rect.x, subwindow->stored_rect.y,
			subwindow->stored_rect.w, subwindow->stored_rect.h);
		DUMP_SUBWINDOW("full-rect-fs", "%d:%d:%d:%d",
			subwindow->full_rect.x, subwindow->full_rect.y,
			subwindow->full_rect.w, subwindow->full_rect.h);
	} else {
		DUMP_SUBWINDOW("full-rect", "%d:%d:%d:%d",
			subwindow->full_rect.x, subwindow->full_rect.y,
			subwindow->full_rect.w, subwindow->full_rect.h);
		DUMP_SUBWINDOW("full-rect-fs", "%d:%d:%d:%d",
			subwindow->stored_rect.x, subwindow->stored_rect.y,
			subwindow->stored_rect.w, subwindow->stored_rect.h);
	}
	DUMP_SUBWINDOW("font", "%d:%s%s",
			subwindow->font->size,
			(subwindow->font->info->index == -1) ?
				CUSTOM_FONT_PREFIX : "",
			subwindow->font->info->name);
	DUMP_SUBWINDOW("borders", "%s",
			subwindow->borders.visible ? "true" : "false");
	DUMP_SUBWINDOW("top", "%s:%s",
			subwindow->top ? "true" : "false",
			subwindow->always_top ? "true" : "false");
	DUMP_SUBWINDOW("alpha", "%u", subwindow->color.a);
#undef DUMP_SUBWINDOW
	file_put(config, "\n");
}

static void dump_window(const struct sdlpui_window *window, ang_file *config)
{
#define DUMP_WINDOW(sym, fmt, ...) \
	file_putf(config, "window-" sym ":%u:" fmt "\n", window->index, __VA_ARGS__)
	DUMP_WINDOW("display", "%d", SDL_GetWindowDisplayIndex(window->window));

	int x;
	int y;
	SDL_GetWindowPosition(window->window, &x, &y);
	if (window->flags & SDL_WINDOW_FULLSCREEN_DESKTOP) {
		DUMP_WINDOW("full-rect", "%d:%d:%d:%d",
			window->stored_rect.x, window->stored_rect.y,
			window->stored_rect.w, window->stored_rect.h);
		DUMP_WINDOW("full-rect-fs", "%d:%d:%d:%d",
			x, y, window->full_rect.w, window->full_rect.h);
	} else {
		DUMP_WINDOW("full-rect", "%d:%d:%d:%d",
			x, y, window->full_rect.w, window->full_rect.h);
		DUMP_WINDOW("full-rect-fs", "%d:%d:%d:%d",
			window->stored_rect.x, window->stored_rect.y,
			window->stored_rect.w, window->stored_rect.h);
	}

	DUMP_WINDOW("fullscreen", "%s",
			(window->flags & SDL_WINDOW_FULLSCREEN_DESKTOP) ? "true" : "false");

	SDL_RendererInfo rinfo;
	SDL_GetRendererInfo(window->renderer, &rinfo);
	DUMP_WINDOW("renderer", "%s",
			(rinfo.flags & SDL_RENDERER_ACCELERATED) ? "hardware" : "software");

	if (window->config) {
		DUMP_WINDOW("wallpaper-path", "%s", window->config->wallpaper_path);
	} else {
		DUMP_WINDOW("wallpaper-path", "%s", "default");
	}
	DUMP_WINDOW("wallpaper-mode", "%s",
			window->wallpaper.mode == WALLPAPER_DONT_SHOW ? "none"     :
			window->wallpaper.mode == WALLPAPER_TILED     ? "tiled"    :
			window->wallpaper.mode == WALLPAPER_CENTERED  ? "centered" :
			window->wallpaper.mode == WALLPAPER_SCALED    ? "scaled"   :
			"ERROR");
	DUMP_WINDOW("status-bar-font", "%d:%s%s",
			window->dialog_font->size,
			(window->dialog_font->info->index == -1) ?
				CUSTOM_FONT_PREFIX : "",
			window->dialog_font->info->name);

	DUMP_WINDOW("graphics-id", "%d", window->graphics.id);
	DUMP_WINDOW("tile-scale", "width:%d", tile_width);
	DUMP_WINDOW("tile-scale", "height:%d", tile_height);
#undef DUMP_WINDOW
	file_put(config, "\n");

	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL) {
			dump_subwindow(subwindow, config);
		}
	}
}

static void detach_subwindow_from_window(struct sdlpui_window *window,
		struct subwindow *subwindow)
{
	assert(subwindow->window == window);

	size_t i = 0;
	while (i < N_ELEMENTS(window->subwindows) && window->subwindows[i] != subwindow) {
		i++;
	}
	assert(i < N_ELEMENTS(window->subwindows));

	window->subwindows[i] = NULL;
	/* Also update the state of the menu bar. */
	if (window->status_bar) {
		int cidx = subwindow->index
			+ ((window->index == MAIN_WINDOW) ? 1 : 0);
		struct sdlpui_simple_menu *sm;

		assert(window->status_bar->type_code
			== SDLPUI_DIALOG_SIMPLE_MENU);
		sm = (struct sdlpui_simple_menu*)window->status_bar->priv;
		assert(cidx < sm->number);
		if (sdlpui_set_values(sm->controls + cidx,
				window->status_bar, window, SDL_FALSE,
				SDLPUI_ACTION_HINT_NONE,
				SDLPUI_VC_VALUE, SDL_FALSE,
				SDLPUI_VC_NULL)) {
			SDL_assert(0);
		}
	}
}

static void attach_subwindow_to_window(struct sdlpui_window *window,
		struct subwindow *subwindow)
{
	assert(subwindow->window == window);

	size_t i = 0;
	while (i < N_ELEMENTS(window->subwindows) && window->subwindows[i] != NULL) {
		i++;
	}
	assert(i < N_ELEMENTS(window->subwindows));

	window->subwindows[i] = subwindow;
}

static struct subwindow *make_subwindow(struct sdlpui_window *window,
		unsigned index)
{
	struct subwindow *subwindow = get_new_subwindow(window->app, index);
	assert(subwindow != NULL);

	load_subwindow(window, subwindow);
	attach_subwindow_to_window(window, subwindow);
	load_term(subwindow);

	return subwindow;
}

static struct subwindow *transfer_subwindow(struct sdlpui_window *window,
		unsigned index)
{
	struct subwindow *subwindow = get_subwindow_direct(window->app, index);

	assert(subwindow != NULL);
	assert(subwindow->inited);
	assert(subwindow->loaded);

	detach_subwindow_from_window(subwindow->window, subwindow);
	if (subwindow->window != window) {
		int minw, minh;

		/* Removing a subwindow can change the minimum window size. */
		get_minimum_window_size(subwindow->window, &minw, &minh);
		SDL_SetWindowMinimumSize(subwindow->window->window, minw, minh);
	}
	subwindow->window = window;
	attach_subwindow_to_window(window, subwindow);

	SDL_DestroyTexture(subwindow->texture);
	subwindow->texture = make_subwindow_texture(window,
			subwindow->full_rect.w, subwindow->full_rect.h);
	assert(subwindow->texture != NULL);

	SDL_DestroyTexture(subwindow->aux_texture);
	subwindow->aux_texture = make_subwindow_texture(window, 1, 1);
	assert(subwindow->aux_texture != NULL);

	struct font *new_font = make_font(subwindow->window,
			subwindow->font->info, subwindow->font->size);
	if (!new_font) {
		quit_fmt("cannot open font '%s'", subwindow->font->info->name);
	}
	free_font(subwindow->font);
	subwindow->font = new_font;

	render_clear(window, subwindow->texture, &subwindow->color);

	subwindow->borders.error = false;
	render_borders(subwindow);

	fit_subwindow_in_window(window, subwindow);

	return subwindow;
}

static void load_subwindow(struct sdlpui_window *window,
		struct subwindow *subwindow)
{
	assert(window->loaded);
	assert(!subwindow->loaded);

	if (subwindow->font == NULL) {
		const char *try_names[3];
		int try_sizes[3];
		int n_tries = 0, i = 0;

		if (subwindow->config && subwindow->config->font_name) {
			try_names[n_tries] = subwindow->config->font_name;
			try_sizes[n_tries] = subwindow->config->font_size;
			++n_tries;
		}
		try_names[n_tries] = DEFAULT_FONT;
		try_sizes[n_tries] = (is_bitmapped_font(DEFAULT_FONT)) ?
			0 : DEFAULT_VECTOR_FONT_SIZE;
		++n_tries;
		if (window->app->font_count > 0 && window->app->fonts[0].name) {
			try_names[n_tries] = window->app->fonts[0].name;
			try_sizes[n_tries] = (window->app->fonts[0].type
				== FONT_TYPE_VECTOR) ?
				DEFAULT_VECTOR_FONT_SIZE : 0;
			++n_tries;
		}

		while (1) {
			const struct font_info *info;
			struct font_info *info_allocated;

			if (i >= n_tries) {
				quit_fmt("No usable font for subwindow %u;"
					" configured to use '%s'",
					subwindow->index,
					try_names[0] + ((prefix(try_names[0], CUSTOM_FONT_PREFIX)) ? strlen(CUSTOM_FONT_PREFIX) : 0));
			}
			if (prefix(try_names[i], CUSTOM_FONT_PREFIX)) {
				info_allocated =
					mem_alloc(sizeof(*info_allocated));
				info_allocated->name = string_make(try_names[i]
					+ strlen(CUSTOM_FONT_PREFIX));
				info_allocated->index = -1;
				info_allocated->type =
					(is_bitmapped_font(try_names[i])) ?
					FONT_TYPE_RASTER : FONT_TYPE_VECTOR;
				info = info_allocated;
			} else {
				info_allocated = NULL;
				info = find_font_info(window->app->fonts,
					window->app->font_count, try_names[i]);
			}
			subwindow->font = make_font(window, info,
				(info && info->type == FONT_TYPE_VECTOR) ?
				MIN(MAX(try_sizes[i], MIN_VECTOR_FONT_SIZE), MAX_VECTOR_FONT_SIZE) : 0);
			if (info_allocated) {
				free_font_info(info_allocated);
				mem_free(info_allocated);
			}
			if (subwindow->font) {
				if (i > 0) {
					plog_fmt("Font '%s' unusable "
						"substituting '%s'",
						try_names[0] + ((prefix(try_names[0], CUSTOM_FONT_PREFIX)) ? strlen(CUSTOM_FONT_PREFIX) : 0),
						try_names[i] + ((prefix(try_names[i], CUSTOM_FONT_PREFIX)) ? strlen(CUSTOM_FONT_PREFIX) : 0));
					if (subwindow->config) {
						string_free(subwindow->config->font_name);
						subwindow->config->font_name =
							string_make(try_names[i]);
					}
				}
				break;
			}
			++i;
		}
	}

	/*
	 * For newer configuration files, stored_rect will have the desired
	 * size for fullscreen.  Older configuration files only save the
	 * size of whatever mode (fullscreen, not fullscreen) the game was in
	 * so those will already have the right size in full_rect.
	 */
	if (subwindow->config && window->config && (window->config->window_flags
			& SDL_WINDOW_FULLSCREEN_DESKTOP)
			&& subwindow->stored_rect.w
			&& subwindow->stored_rect.h) {
		SDL_Rect tmp_rect = subwindow->full_rect;

		subwindow->full_rect = subwindow->stored_rect;
		subwindow->stored_rect = tmp_rect;
	}

	if (!adjust_subwindow_geometry(window, subwindow)) {
		quit_fmt("cannot adjust geometry of subwindow %u in window %u",
				subwindow->index, window->index);
	}
	subwindow->texture = make_subwindow_texture(window,
			subwindow->full_rect.w, subwindow->full_rect.h);
	assert(subwindow->texture != NULL);

	/* just a pixel for sizing rect */
	subwindow->aux_texture = make_subwindow_texture(window, 1, 1);
	assert(subwindow->aux_texture != NULL);

	/* same testing sequence as for status bar */
	if (SDL_SetRenderDrawColor(window->renderer,
				subwindow->color.r, subwindow->color.g,
				subwindow->color.b, subwindow->color.a) != 0)
	{
		quit_fmt("cannot set draw color for subwindow %u window %u: %s",
				subwindow->index, window->index, SDL_GetError());
	}
	if (SDL_SetRenderTarget(window->renderer, subwindow->texture) != 0) {
		quit_fmt("cannot set subwindow %u as render target in window %u: %s",
				subwindow->index, window->index, SDL_GetError());
	}
	if (SDL_RenderClear(window->renderer) != 0) {
		quit_fmt("cannot clear texture in subwindow %u window %u: %s",
				subwindow->index, window->index, SDL_GetError());
	}

	subwindow->window = window;
	subwindow->loaded = true;

	render_borders(subwindow);
}

static void clear_pw_flag(struct subwindow *subwindow)
{
	assert(subwindow->index < N_ELEMENTS(angband_term));

	uint32_t new_flags[N_ELEMENTS(window_flag)];
	assert(sizeof(new_flags) == sizeof(window_flag));
	memcpy(new_flags, window_flag, sizeof(new_flags));

	assert(subwindow->index < N_ELEMENTS(new_flags));
	new_flags[subwindow->index] = 0;

	subwindows_set_flags(new_flags, N_ELEMENTS(new_flags));
}

static void unload_term(struct subwindow *subwindow)
{
	if (!subwindow->linked) {
		return;
	}

	term_nuke(subwindow->term);
	mem_free(subwindow->term);
	angband_term[subwindow->index] = NULL;

	subwindow->term = NULL;
	subwindow->linked = false;
}

static void link_term(struct subwindow *subwindow)
{
	assert(subwindow->term != NULL);
	assert(subwindow->index < N_ELEMENTS(angband_term));
	assert(angband_term[subwindow->index] == NULL);

	subwindow->term->higher_pict = true;
	subwindow->term->soft_cursor = true;
	subwindow->term->complex_input = true;
	subwindow->term->never_frosh = true;

	subwindow->term->xtra_hook = term_xtra_hook;
	subwindow->term->curs_hook = term_curs_hook;
	subwindow->term->bigcurs_hook = term_bigcurs_hook;
	subwindow->term->wipe_hook = term_wipe_hook;
	subwindow->term->text_hook = term_text_hook;
	subwindow->term->pict_hook = term_pict_hook;
	subwindow->term->view_map_hook = term_view_map_hook;
	if (subwindow->window->graphics.overdraw_row) {
		subwindow->term->dblh_hook = is_dh_tile;
	} else {
		subwindow->term->dblh_hook = NULL;
	}

	subwindow->term->data = subwindow;
	angband_term[subwindow->index] = subwindow->term;
}

static void load_term(struct subwindow *subwindow)
{
	assert(!subwindow->linked);

	subwindow->term = mem_zalloc(sizeof(*subwindow->term));

	term_init(subwindow->term,
			subwindow->cols, subwindow->rows,
			SUBWINDOW_KEYQ_SIZE(subwindow));

	link_term(subwindow);

	term *old = Term;
	Term_activate(subwindow->term);
	Term_redraw();
	Term_activate(old);

	subwindow->linked = true;
}

/* initialize subwindow with suitable hardcoded defaults */
static bool wipe_subwindow(struct subwindow *subwindow)
{
	struct my_app *app = subwindow->app;
	unsigned index = subwindow->index;
	memset(subwindow, 0, sizeof(*subwindow));
	subwindow->app = app;
	subwindow->index = index;

	/* XXX 80x24 is essential for main */
	get_minimum_subwindow_size(true,
		subwindow->app->def_font_w, subwindow->app->def_font_h,
		&subwindow->full_rect.w, &subwindow->full_rect.h);
	if (subwindow->index != MAIN_SUBWINDOW) {
		subwindow->full_rect.w /= 2;
		subwindow->full_rect.h /= 2;
	}
	subwindow->cols = MIN_COLS_MAIN;
	subwindow->rows = MIN_ROWS_MAIN;

	subwindow->color = subwindow->app->colors[DEFAULT_SUBWINDOW_BG_COLOR];
	subwindow->borders.color = subwindow->app->colors[DEFAULT_SUBWINDOW_BORDER_COLOR];
	subwindow->borders.visible = true;

	subwindow->texture = NULL;
	subwindow->aux_texture = NULL;
	subwindow->window = NULL;
	subwindow->font = NULL;

	subwindow->term = NULL;

	subwindow->config = NULL;
	subwindow->inited = true;
	subwindow->visible = true;

	return true;
}

static int sort_cb_font_info(const void *infoa, const void *infob)
{
	int typea = ((struct font_info *) infoa)->type;
	int typeb = ((struct font_info *) infob)->type;

	const char *namea = ((struct font_info *) infoa)->name;
	const char *nameb = ((struct font_info *) infob)->name;

	if (typea != typeb) {
		/* raster (angband's .fon) fonts go last */
		return typea == FONT_TYPE_RASTER ? 1 : -1;
	} else if (typea == FONT_TYPE_VECTOR && typeb == FONT_TYPE_VECTOR) {
		/* vector (.ttf, etc) fonts go in alphabetical order */
		return strcmp(namea, nameb);
	} else {
		/* otherwise, we'll sort them numbers-wise (6x12x.fon before 6x13x.fon) */
		int wa = 0, ha = 0, wb = 0, hb = 0;
		char *facea = NULL, *exta = NULL, *faceb = NULL, *extb = NULL;
		char *ew;
		long lv;

		lv = strtol(namea, &ew, 10);
		if (ew != namea && *ew == 'x' && lv > INT_MIN && lv < INT_MAX) {
			wa = (int)lv;
			lv = strtol(ew + 1, &facea, 10);
			if (facea != ew + 1 && lv > INT_MIN && lv < INT_MAX) {
				ha = (int)lv;
				exta = strchr(facea, '.');
				if (exta == facea) {
					exta = NULL;
				}
			}
		}
		lv = strtol(nameb, &ew, 10);
		if (ew != nameb && *ew == 'x' && lv > INT_MIN && lv < INT_MAX) {
			wb = (int)lv;
			lv = strtol(ew + 1, &faceb, 10);
			if (faceb != ew + 1 && lv > INT_MIN && lv < INT_MAX) {
				hb = (int)lv;
				extb = strchr(faceb, '.');
				if (extb == faceb) {
					extb = NULL;
				}
			}
		}

		if (!exta) {
			if (!extb) {
				/*
				 * Neither match the expected pattern.  Sort
				 * alphabetically.
				 */
				return strcmp(namea, nameb);
			}
			/* Put b last since it matches the expected pattern. */
			return -1;
		}
		if (!extb) {
			/* Put a last since it matches the expected pattern. */
			return 1;
		}
		if (wa < wb) {
			return -1;
		}
		if (wa > wb) {
			return 1;
		}
		if (ha < hb) {
			return -1;
		}
		if (ha > hb) {
			return 1;
		}
		return strncmp(facea, faceb, MAX(exta - facea, extb - faceb));
	}
}

static bool is_font_file(const char *path)
{
	bool is_font = false;

	TTF_Font *font = TTF_OpenFont(path, 1);

	if (font != NULL) {
		if (TTF_FontFaceIsFixedWidth(font)) {
			is_font = true;
		}
		TTF_CloseFont(font);
	}

	return is_font;
}

static void free_window_config(struct window_config *config)
{
	if (config->wallpaper_path != NULL) {
		mem_free(config->wallpaper_path);
	}
	if (config->font_name != NULL) {
		mem_free(config->font_name);
	}
	mem_free(config);
}

static void free_graphics(struct graphics *graphics)
{
	if (graphics->texture != NULL) {
		SDL_DestroyTexture(graphics->texture);
		graphics->texture = NULL;
	}
}

static void free_subwindow_config(struct subwindow_config *config)
{
	if (config->font_name != NULL) {
		mem_free(config->font_name);
	}
	mem_free(config);
}

static void free_subwindow(struct subwindow *subwindow)
{
	free_font(subwindow->font);
	subwindow->font = NULL;
	if (subwindow->custom_info) {
		free_font_info(subwindow->custom_info);
		mem_free(subwindow->custom_info);
		subwindow->custom_info = NULL;
	}
	if (subwindow->texture != NULL) {
		SDL_DestroyTexture(subwindow->texture);
		subwindow->texture = NULL;
	}
	if (subwindow->aux_texture != NULL) {
		SDL_DestroyTexture(subwindow->aux_texture);
		subwindow->aux_texture = NULL;
	}
	if (subwindow->term != NULL) {
		unload_term(subwindow);
	}
	if (subwindow->config != NULL) {
		free_subwindow_config(subwindow->config);
		subwindow->config = NULL;
	}

	subwindow->window = NULL;
	subwindow->loaded = false;
	subwindow->inited = false;
}

static void free_window(struct sdlpui_window *window)
{
	assert(window->loaded);

	while (window->d_head) {
		window->d_head->pinned = SDL_FALSE;
		(void)sdlpui_popdown_dialog(window->d_head, window, SDL_FALSE,
			SDL_FALSE, SDL_FALSE);
	}
	window->d_tail = NULL;
	window->status_bar = NULL;
	window->move_button = NULL;
	window->size_button = NULL;
	window->infod = NULL;
	window->shorte = NULL;
	window->detaild = NULL;
	window->fontd = NULL;

	for (size_t i = 0; i < N_ELEMENTS(window->subwindows); i++) {
		struct subwindow *subwindow = window->subwindows[i];
		if (subwindow != NULL) {
			free_subwindow(subwindow);
			window->subwindows[i] = NULL;
		}
	}

	if (window->wallpaper.texture != NULL) {
		SDL_DestroyTexture(window->wallpaper.texture);
		window->wallpaper.texture = NULL;
	}

	if (window->stipple.texture != NULL) {
		SDL_DestroyTexture(window->stipple.texture);
		window->stipple.texture = NULL;
	}

	free_font(window->dialog_font);
	window->dialog_font = NULL;

	free_graphics(&window->graphics);

	if (window->renderer != NULL) {
		SDL_DestroyRenderer(window->renderer);
		window->renderer = NULL;
	}

	if (window->window != NULL) {
		SDL_DestroyWindow(window->window);
		window->window = NULL;
	}

	if (window->config != NULL) {
		free_window_config(window->config);
		window->config = NULL;
	}

	window->loaded = false;
	window->inited = false;
}

static void init_colors(struct my_app *a)
{
	assert(N_ELEMENTS(a->colors) == N_ELEMENTS(angband_color_table));
	size_t i;

	for (i = 0; i < N_ELEMENTS(a->colors); i++) {
		a->colors[i].r = angband_color_table[i][1];
		a->colors[i].g = angband_color_table[i][2];
		a->colors[i].b = angband_color_table[i][3];
		a->colors[i].a = DEFAULT_ALPHA_FULL;
	}
	for (i = 0; i < N_ELEMENTS(a->windows); i++) {
		a->windows[i].color = a->colors[DEFAULT_WINDOW_BG_COLOR];
	}
	for (i = 0; i < N_ELEMENTS(a->subwindows); i++) {
		/* Retain whatever customized alpha the subwindow has. */
		a->subwindows[i].color.r =
			a->colors[DEFAULT_SUBWINDOW_BG_COLOR].r;
		a->subwindows[i].color.g =
			a->colors[DEFAULT_SUBWINDOW_BG_COLOR].g;
		a->subwindows[i].color.b =
			a->colors[DEFAULT_SUBWINDOW_BG_COLOR].b;
	}
}

static void init_font_info(struct my_app *a, const char *directory)
{
	char name[1024], path[4096];
	ang_dir *dir;
	TTF_Font *hfnt;

	a->font_count = 0;
	a->font_alloc = 0;
	a->fonts = NULL;

	dir = my_dopen(directory);
	if (!dir) {
		quit_fmt("Font directory '%s' is unreadable", directory);
	}

	while (my_dread(dir, name, sizeof(name))) {
		path_build(path, sizeof(path), directory, name);

		if (is_font_file(path)) {
			if (a->font_count >= a->font_alloc) {
				if (a->font_count > 1024) {
					break;
				}
				a->font_alloc = (a->font_alloc)
					? 2 * a->font_alloc : 32;
				a->fonts = mem_realloc(a->fonts,
					a->font_alloc * sizeof(*a->fonts));
			}
			a->fonts[a->font_count].name = string_make(name);
			if (is_bitmapped_font(path)) {
				a->fonts[a->font_count].type = FONT_TYPE_RASTER;
			} else {
				a->fonts[a->font_count].type = FONT_TYPE_VECTOR;
			}
			++a->font_count;
		}
	}
	if (!a->font_count) {
		quit_fmt("No usable fonts found in '%s'", directory);
	}

	sort(a->fonts, a->font_count, sizeof(a->fonts[0]), sort_cb_font_info);

	for (int i = 0; i < a->font_count; ++i) {
		a->fonts[i].index = i;
	}

	my_dclose(dir);

	path_build(path, sizeof(path), directory, DEFAULT_FONT);
	hfnt = TTF_OpenFont(path, (is_bitmapped_font(path)) ?
		0 : DEFAULT_VECTOR_FONT_SIZE);
	if (!hfnt) {
		path_build(path, sizeof(path), directory, a->fonts[0].name);
		hfnt = TTF_OpenFont(path,
			(a->fonts[0].type == FONT_TYPE_VECTOR) ?
			DEFAULT_VECTOR_FONT_SIZE : 0);
	}
	if (hfnt) {
		if (TTF_GlyphMetrics(hfnt, GLYPH_FOR_ADVANCE, NULL, NULL, NULL,
				NULL, &a->def_font_w) != 0) {
			quit_fmt("cannot query glyph metrics for "
				"default font: %s", TTF_GetError());
		}
		a->def_font_h = TTF_FontHeight(hfnt);
		TTF_CloseFont(hfnt);
	} else {
		/* There's no available default; substitute something useful. */
		a->def_font_w = 10;
		a->def_font_h = 20;
	}
}

static void create_defaults(struct my_app *a)
{
	struct sdlpui_window *window = get_new_window(a, MAIN_WINDOW);
	assert(window != NULL);

	struct subwindow *subwindow = get_new_subwindow(a, MAIN_SUBWINDOW);
	assert(subwindow != NULL);

	assert(MAIN_SUBWINDOW < N_ELEMENTS(window->subwindows));
	window->subwindows[MAIN_SUBWINDOW] = subwindow;
}

static void quit_systems(void)
{
	SDL_StopTextInput();
	sdlpui_quit();
	TTF_Quit();
	IMG_Quit();
	SDL_Quit();
}

static void quit_hook(const char *s)
{
	if (s) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Fatal Error",
			s, NULL);
	}

	/*
	 * If at least the main window was successfully set up, remember the
	 * configuration.
	 */
	if (g_app.windows[0].loaded) {
		dump_config_file(&g_app);
	}

	free_globals(&g_app);
	close_graphics_modes();
	quit_systems();
}

static bool sdl2_deny_disconnect(void)
{
	SDL_MessageBoxButtonData buttons[2] = {
		{ 0, 0, "Yes" },
		{
			SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT
			| SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,
			1,
			"No"
		}
	};
	SDL_MessageBoxData dialog;
	int button_pressed = 1;

	dialog.flags = SDL_MESSAGEBOX_ERROR
		| SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
	dialog.window = g_app.windows[0].window;
	dialog.title = "Confirm Quitting";
	dialog.message = "Saving failed.  Really quit?";
	dialog.numbuttons = 2;
	dialog.buttons = buttons;
	dialog.colorScheme = NULL;

	(void)SDL_ShowMessageBox(&dialog, &button_pressed);
	return button_pressed != 0;
}

static void init_systems(void)
{
#if defined(SDLPUI_TRACE_EVENTS) || defined(SDLPUI_TRACE_RENDER)
	SDL_LogSetAllPriority(SDL_LOG_PRIORITY_VERBOSE);
#endif
	if (SDL_Init(INIT_SDL_FLAGS) != 0) {
		quit_fmt("SDL_Init: %s", SDL_GetError());
	}
	if (IMG_Init(INIT_IMG_FLAGS) != INIT_IMG_FLAGS) {
		quit_fmt("IMG_Init: %s", IMG_GetError());
		SDL_Quit();
	}
	if (TTF_Init() != 0) {
		quit_fmt("TTF_Init: %s", TTF_GetError());
	}
	if (sdlpui_init()) {
		quit("sdlpui_init() failed");
	}
	MY_DIALOG_FILE_SINGLE = sdlpui_register_code("MY_DIALOG_FILE_SINGLE");
	SDL_assert(MY_DIALOG_FILE_SINGLE);
	MY_FONT_BROWSER_PANEL = sdlpui_register_code("MY_FONT_BROWSER_PANEL");
	SDL_assert(MY_FONT_BROWSER_PANEL);
	MY_SHORTCUT_EDITOR = sdlpui_register_code("MY_SHORTCUT_EDITOR");
	SDL_assert(MY_SHORTCUT_EDITOR);

	/* On (some?) Macs the touchpad sends both mouse events and touch events;
	 * the latter interfere badly with the working of the status bar */
	SDL_EventState(SDL_FINGERMOTION, SDL_DISABLE);
	SDL_EventState(SDL_FINGERDOWN, SDL_DISABLE);
	SDL_EventState(SDL_FINGERUP, SDL_DISABLE);
	/* Ignore Keymap changed events since they are not handled */
	SDL_EventState(SDL_KEYMAPCHANGED, SDL_DISABLE);

	SDL_StartTextInput();
	SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
#ifdef SDL_HINT_POLL_SENTINEL
	SDL_SetHint(SDL_HINT_POLL_SENTINEL, "0");
#endif
}

errr init_sdl2(int argc, char **argv)
{
	const struct subwindow *msw;
	int i;

	g_app.print_sdl_details = false;
	for (i = 1; i < argc; ++i) {
		if (streq(argv[i], "-v")) {
			g_app.print_sdl_details = true;
			continue;
		}
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Ignoring option: %s",
			argv[i]);
	}

	quit_aux = quit_hook;

	/*
	 * Allow for player intervention is saving the game fails while the UI
	 * is disconnecting from the game.
	 */
	disconnect_denier_hook = sdl2_deny_disconnect;

	/* Dump details about SDL that do not require SDL_Init(). */
	if (g_app.print_sdl_details) {
		SDL_version vr, vc;

		SDL_GetVersion(&vr);
		SDL_VERSION(&vc);
		SDL_Log("SDL library version: %u.%u.%u (runtime) "
			"%u.%u.%u (compiled; %s)", vr.major, vr.minor, vr.patch,
			vc.major, vc.minor, vc.patch, SDL_REVISION);
	}

	init_systems();

	/*
	 * Dump details about SDL that may require that SDL_Init() has been
	 * called.
	 */
	if (g_app.print_sdl_details) {
		const char *driver_name;
		const SDL_version *pv;
		SDL_version lv;
		int num_displays;

		SDL_Log("Runtime SDL library revision: %s", SDL_GetRevision());
		pv = IMG_Linked_Version();
		SDL_IMAGE_VERSION(&lv);
		SDL_Log("SDL_image library version: %u.%u.%u (runtime) "
			"%u.%u.%u (compiled)", pv->major, pv->minor, pv->patch,
			lv.major, lv.minor, lv.patch);
		pv = TTF_Linked_Version();
		SDL_TTF_VERSION(&lv);
		SDL_Log("SDL_ttf library version: %u.%u.%u (runtime) "
			"%u.%u.%u (compiled)", pv->major, pv->minor, pv->patch,
			lv.major, lv.minor, lv.patch);
		driver_name = SDL_GetCurrentVideoDriver();
		SDL_Log("Platform and video driver: \"%s\" \"%s\"",
			SDL_GetPlatform(), (driver_name) ? driver_name :
			"Not initialized");
		num_displays = SDL_GetNumVideoDisplays();
		if (num_displays < 0) {
			SDL_Log("No available displays: %s",
				SDL_GetError());
		}
		for (i = 0; i < num_displays; ++i) {
			const char *name = SDL_GetDisplayName(i);

			if (name) {
				SDL_DisplayMode mode;

				SDL_Log("Display %d: %s:", i, name);
				if (SDL_GetCurrentDisplayMode(i, &mode)) {
					SDL_Log("    Mode unavailable: %s",
						SDL_GetError());
				} else {
					SDL_Log("    Size: %d x %d",
						mode.w, mode.h);
					SDL_Log("    Refresh rate and "
						"pixel format: %d %lu",
						mode.refresh_rate,
						(unsigned long)mode.format);
				}
			} else {
				SDL_Log("Display %d: no name: %s", i,
					SDL_GetError());
			}
		}
	}

	if (!init_graphics_modes()) {
		quit("Graphics list load failed");
	}

	init_globals(&g_app);
	if (!read_config_file(&g_app)) {
		create_defaults(&g_app);
	}

	start_windows(&g_app);
	load_terms(&g_app);

#ifdef MSYS2_ENCODING_WORKAROUND
	/*
	 * Under MSYS2, mbcstowcs() converts UTF-8 by outputting a wchar_t
	 * (a 16-bit quantity) for every byte in the UTF-8 sequence.  For most
	 * bytes in the UTF-8 sequence, the corresponding wchar_t has the same
	 * value as the byte but some are altered.  For instance the UTF-8
	 * sequence 0x24, 0xC2, 0xA2, 0xE2, 0x82, 0xAC, 0xF0, 0x90, 0x8D, 0x88,
	 * 0xF0, 0x90, 0x91, and 0x99 which represents U+0024, U+00A2, U+20AC,
	 * U+10348, and U+10459 becomes 0x0024, 0x00C2, 0x00A2, 0x00E2, 0x201A,
	 * 0x00AC, 0x00F0, 0x0090, 0x008D, 0x02C6, 0x00F0, 0x0090, 0x2018,
	 * and 0x2122.  Override that to use a UTF-16 encoding for the
	 * wchar_t's where any codepoint that would require a surrogate pair
	 * is lossily converted to U+FFFD since ui-term.c only allows storage
	 * for one wchar_t per grid location.
	 */
	text_mbcs_hook = term_mbcs_sdl2_msys2;
	text_wctomb_hook = term_wctomb_sdl2_msys2;
	text_wcsz_hook = term_wcsz_sdl2_msys2;
	text_iswprint_hook = term_iswprint_sdl2_msys2;
#endif /* MSYS2_ENCODING_WORKAROUND */

	/*
	 * If not using a preset font for the main subwindow, use that font's
	 * directory as the starting point when the font browser is first
	 * launched.
	 */
	msw = get_subwindow_direct(&g_app, MAIN_SUBWINDOW);
	if (msw->font->info->index == -1) {
		size_t file_offset;

		if (!g_app.last_font_dir) {
			SDL_free(g_app.last_font_dir);
		}
		g_app.last_font_dir = SDL_strdup(msw->font->info->name);
		if (!g_app.last_font_dir) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"out of memory in init_sdl2()");
			sdlpui_force_quit();
		}
		file_offset = path_filename_index(g_app.last_font_dir);
		if (file_offset != 0) {
			g_app.last_font_dir[file_offset] = '\0';
		} else {
			SDL_free(g_app.last_font_dir);
			g_app.last_font_dir = 0;
		}
	}

	return 0;
}

static void init_globals(struct my_app *a)
{
	int num_joysticks;

	path_build(a->config_file, sizeof(a->config_file),
			DEFAULT_CONFIG_FILE_DIR, DEFAULT_CONFIG_FILE);

	for (size_t i = 0; i < N_ELEMENTS(a->subwindows); i++) {
		a->subwindows[i].index = i;
		a->subwindows[i].app = a;
	}
	for (size_t i = 0; i < N_ELEMENTS(a->windows); i++) {
		a->windows[i].index = i;
		a->windows[i].app = a;
		a->menu_shortcuts[i] = KEYPRESS_NULL;
	}

	init_font_info(a, ANGBAND_DIR_FONTS);
	init_colors(a);

	a->last_font_dir = NULL;
	a->w_mouse = NULL;
	a->w_key = NULL;
	a->ignore_repeated_key = false;
	a->keydown_repeated = false;
	a->kp_as_mod = true;
	a->controller = NULL;
	num_joysticks = SDL_NumJoysticks();
	for (int i = 0; i < num_joysticks; i++) {
		if (!SDL_IsGameController(i)) continue;
		a->controller = SDL_GameControllerOpen(i);
		/* We support one controller only */
		if (a->controller) break;
	}
}

static bool is_subwindow_loaded(struct my_app *a, unsigned index)
{
	const struct subwindow *subwindow = get_subwindow_direct(a, index);
	assert(subwindow != NULL);

	return subwindow->loaded;
}

static struct subwindow *get_subwindow_direct(struct my_app *a, unsigned index)
{
	size_t i;
	if (index < N_ELEMENTS(a->subwindows)
			&& a->subwindows[index].index == index) {
		i = index;
	} else {
		for (i = 0; i < N_ELEMENTS(a->subwindows); i++) {
			if (a->subwindows[i].index == index) {
				break;
			}
		}
		if (i == N_ELEMENTS(a->subwindows)) {
			return NULL;
		}
	}

	return &a->subwindows[i];
}

static struct subwindow *get_new_subwindow(struct my_app *a, unsigned index)
{
	struct subwindow *subwindow = get_subwindow_direct(a, index);
	assert(subwindow != NULL);
	assert(!subwindow->inited);
	assert(!subwindow->loaded);
	assert(!subwindow->linked);

	if (!wipe_subwindow(subwindow)) {
		return NULL;
	}

	return subwindow;
}

static struct sdlpui_window *get_new_window(struct my_app *a, unsigned index)
{
	assert(index < N_ELEMENTS(a->windows));
	assert(a->windows[index].index == index);

	struct sdlpui_window *window = &a->windows[index];
	assert(!window->inited);
	assert(!window->loaded);

	wipe_window(window, DEFAULT_DISPLAY);

	return window;
}

static struct sdlpui_window *get_window_direct(struct my_app *a, unsigned index)
{
	assert(index < N_ELEMENTS(a->windows));

	if (a->windows[index].loaded) {
		assert(a->windows[index].index == index);
		return &a->windows[index];
	}

	return NULL;
}

static struct sdlpui_window *get_window_by_id(struct my_app *a, Uint32 id)
{
	for (size_t i = 0; i < N_ELEMENTS(a->windows); i++) {
		if (a->windows[i].loaded && a->windows[i].id == id) {
			return &a->windows[i];
		}
	}

	return NULL;
}

static void free_globals(struct my_app *a)
{
	for (int i = 0; i < a->font_count; i++) {
		free_font_info(&a->fonts[i]);
	}
	mem_free(a->fonts);
	a->fonts = NULL;
	a->font_count = 0;
	a->font_alloc = 0;
	for (size_t i = 0; i < N_ELEMENTS(a->windows); i++) {
		if (a->windows[i].loaded) {
			free_window(&a->windows[i]);
		}
	}
	for (size_t i = 0; i < N_ELEMENTS(a->subwindows); i++) {
		assert(!a->subwindows[i].inited);
		assert(!a->subwindows[i].loaded);
		assert(!a->subwindows[i].linked);
	}
	if (a->last_font_dir) {
		SDL_free(a->last_font_dir);
		a->last_font_dir = NULL;
	}
	if (a->controller) {
		SDL_GameControllerClose(a->controller);
		a->controller = NULL;
	}
}

static void start_windows(struct my_app *a)
{
	int i;

	for (i = (int)N_ELEMENTS(a->windows); i > 0; i--) {
		if (a->windows[i - 1].inited) {
			start_window(&a->windows[i - 1]);
		}
	}
	if (a->print_sdl_details) {
		for (i = 0; i < (int)N_ELEMENTS(a->windows); ++i) {
			if (!a->windows[i].window) continue;
			log_window_details(i, a->windows[i].window,
				a->windows[i].renderer);
		}
	}
}

static void load_terms(struct my_app *a)
{
	for (size_t i = 0; i < N_ELEMENTS(a->subwindows); i++) {
		if (a->subwindows[i].loaded) {
			load_term(&a->subwindows[i]);
		}
	}

	Term_activate(term_screen);
}

/* Config file stuff */

static void dump_config_file(const struct my_app *a)
{
	ang_file *config = file_open(a->config_file, MODE_WRITE, FTYPE_TEXT);

	assert(config != NULL);

	for (size_t i = 0; i < N_ELEMENTS(a->windows); i++) {
		if (a->windows[i].loaded) {
			dump_window(&a->windows[i], config);
		}
	}
	for (size_t i = 0; i < N_ELEMENTS(a->menu_shortcuts); i++) {
		char keypress[40];

		if (a->menu_shortcuts[i].type == EVT_KBRD
				&& a->menu_shortcuts[i].code) {
			struct keypress tmp[2];

			tmp[0] = a->menu_shortcuts[i];
			tmp[1] = KEYPRESS_NULL;
			keypress_to_text(keypress, sizeof(keypress), tmp,
				false);
		} else {
			my_strcpy(keypress, "None", sizeof(keypress));
		}
		file_putf(config, "menu-shortcut:%u:%s\n", (unsigned int)i,
			keypress);
	}
	file_putf(config, "kp-as-modifier:%d\n", (a->kp_as_mod) ? 1 : 0);

	file_close(config);
}

static struct sdlpui_window *get_window_from_parser(struct parser *parser)
{
	struct my_app *a = parser_priv(parser);
	unsigned int ind = parser_getuint(parser, "index");

	return (ind >= N_ELEMENTS(a->windows)) ? NULL : &a->windows[ind];
}

static struct subwindow *get_subwindow_from_parser(struct parser *parser)
{
	struct my_app *a = parser_priv(parser);
	unsigned int ind = parser_getuint(parser, "index");

	return (ind >= N_ELEMENTS(a->subwindows)) ? NULL : &a->subwindows[ind];
}

static enum parser_error config_window_display(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);
	int display = parser_getint(parser, "display");

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}

	if (display < 0 || display > SDL_GetNumVideoDisplays()) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}

	wipe_window(window, display);

	window->config = mem_zalloc(sizeof(*window->config));

	window->config->window_flags = SDL_WINDOW_RESIZABLE;

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_fullscreen(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	const char *mode = parser_getsym(parser, "fullscreen");
	if (streq(mode, "true")) {
		window->config->window_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	} else if (streq(mode, "false")) {
		;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}
	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_rect(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}
	/*
	 * Assume not in fullscreen mode for now.  If necessary, swap
	 * full_rect and stored_rect later in start_window().
	 */
	window->full_rect.x = parser_getint(parser, "x");
	window->full_rect.y = parser_getint(parser, "y");
	window->full_rect.w = parser_getint(parser, "w");
	window->full_rect.h = parser_getint(parser, "h");

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_rect_fs(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}
	/*
	 * Assume not in fullscreen mode for now.  If necessary, swap
	 * full_rect and stored_rect later in start_window().
	 */
	window->stored_rect.x = parser_getint(parser, "x");
	window->stored_rect.y = parser_getint(parser, "y");
	window->stored_rect.w = parser_getint(parser, "w");
	window->stored_rect.h = parser_getint(parser, "h");

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_renderer(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);
	const char *type = parser_getsym(parser, "type");

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (streq(type, "hardware")) {
		window->config->renderer_flags = SDL_RENDERER_ACCELERATED;
	} else if (streq(type, "software")) {
		window->config->renderer_flags = SDL_RENDERER_SOFTWARE;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_wallpaper_path(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);
	const char *path = parser_getstr(parser, "path");

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}
	if (streq(path, "default")) {
		char buf[4096];
		path_build(buf, sizeof(buf), DEFAULT_WALLPAPER_DIR, DEFAULT_WALLPAPER);

		window->config->wallpaper_path = string_make(buf);
	} else {
		window->config->wallpaper_path = string_make(path);
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_wallpaper_mode(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);
	const char *mode = parser_getstr(parser, "mode");

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (streq(mode, "none")) {
		window->wallpaper.mode = WALLPAPER_DONT_SHOW;
	} else if (streq(mode, "tiled")) {
		window->wallpaper.mode = WALLPAPER_TILED;
	} else if (streq(mode, "centered")) {
		window->wallpaper.mode = WALLPAPER_CENTERED;
	} else if (streq(mode, "scaled")) {
		window->wallpaper.mode = WALLPAPER_SCALED;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_font(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);
	const char *name = parser_getstr(parser, "name");
	int size = parser_getint(parser, "size");

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	/* Checking whether the font is usable will be done in load_window(). */
	window->config->font_name = string_make(name);
	window->config->font_size = size;

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_graphics(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	int id = parser_getint(parser, "id");

	if (get_graphics_mode(id) == NULL) {
		return PARSE_ERROR_INVALID_VALUE;
	}

	window->graphics.id = id;

	return PARSE_ERROR_NONE;
}

static enum parser_error config_window_tile_scale(struct parser *parser)
{
	struct sdlpui_window *window = get_window_from_parser(parser);

	if (!window) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!window->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (window->graphics.id != GRAPHICS_NONE) {
		if (streq(parser_getsym(parser, "which"), "height")) {
			tile_height = parser_getint(parser, "scale");
		} else if (streq(parser_getsym(parser, "which"), "width")) {
			tile_width = parser_getint(parser, "scale");
		} else {
			return PARSE_ERROR_INVALID_OPTION;
		}
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_window(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);
	struct my_app *a = parser_priv(parser);
	struct sdlpui_window *window;
	unsigned windex = parser_getuint(parser, "windex");

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}

	if (windex >= N_ELEMENTS(a->windows)) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	window = &a->windows[windex];
	if (!window->inited) {
		return PARSE_ERROR_NON_SEQUENTIAL_RECORDS;
	}
	if (!wipe_subwindow(subwindow)) {
		return PARSE_ERROR_GENERIC;
	}
	subwindow->config = mem_zalloc(sizeof(*subwindow->config));
	/*
	 * Old versions only wrote visible subwindows to the configuration
	 * file and did not append the visibility status to the subwindow-window
	 * directive.
	 */
	if (parser_hasval(parser, "vis")) {
		subwindow->visible = (parser_getint(parser, "vis") != 0);
	}
	subwindow->window = window;
	attach_subwindow_to_window(window, subwindow);

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_rect(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	/*
	 * Assume not in fullscreen mode for now.  If necessary, swap
	 * full_rect and stored_rect later in load_subwindow().
	 */
	subwindow->full_rect.x = parser_getint(parser, "x");
	subwindow->full_rect.y = parser_getint(parser, "y");
	subwindow->full_rect.w = parser_getint(parser, "w");
	subwindow->full_rect.h = parser_getint(parser, "h");

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_rect_fs(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	/*
	 * Assume not in fullscreen mode for now.  If necessary, swap
	 * full_rect and stored_rect later in load_subwindow().
	 */
	subwindow->stored_rect.x = parser_getint(parser, "x");
	subwindow->stored_rect.y = parser_getint(parser, "y");
	subwindow->stored_rect.w = parser_getint(parser, "w");
	subwindow->stored_rect.h = parser_getint(parser, "h");

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_font(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);
	const char *name = parser_getstr(parser, "name");
	int size = parser_getint(parser, "size");

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	/*
	 * Checking whether the font is usable will be done in load_subwindow().
	 */
	subwindow->config->font_name = string_make(name);
	subwindow->config->font_size = size;

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_borders(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);
	const char *borders = parser_getsym(parser, "borders");

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (streq(borders, "true")) {
		subwindow->borders.visible = true;
	} else if (streq(borders, "false")) {
		subwindow->borders.visible = false;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_top(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);
	const char *top = parser_getsym(parser, "top");
	const char *always = parser_getsym(parser, "always");

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (streq(top, "true")) {
		subwindow->top = true;
	} else if (streq(top, "false")) {
		subwindow->top = false;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}

	if (streq(always, "true")) {
		subwindow->always_top = true;
	} else if (streq(always, "false")) {
		subwindow->always_top = false;
	} else {
		return PARSE_ERROR_INVALID_VALUE;
	}

	return PARSE_ERROR_NONE;
}

static enum parser_error config_subwindow_alpha(struct parser *parser)
{
	struct subwindow *subwindow = get_subwindow_from_parser(parser);
	int alpha = parser_getint(parser, "alpha");

	if (!subwindow) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!subwindow->inited) {
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	}

	if (alpha < 0 || alpha > DEFAULT_ALPHA_FULL) {
		return PARSE_ERROR_INVALID_VALUE;
	}

	subwindow->color.a = alpha;

	return PARSE_ERROR_NONE;
}

static enum parser_error config_menu_shortcut(struct parser *parser)
{
	struct my_app *a = parser_priv(parser);
	unsigned int ind = parser_getuint(parser, "index");
	const char *keypress_str = parser_getstr(parser, "keypress");

	if (ind >= MAX_WINDOWS) {
		return PARSE_ERROR_OUT_OF_BOUNDS;
	}
	if (!*keypress_str || streq(keypress_str, "None")) {
		a->menu_shortcuts[ind] = KEYPRESS_NULL;
	} else {
		struct keypress buf[2];

		buf[0].type = EVT_NONE;
		buf[1].type = EVT_NONE;
		keypress_from_text(buf, N_ELEMENTS(buf), keypress_str);
		if (buf[0].type == EVT_KBRD && buf[1].type == EVT_NONE) {
			/* Got exactly one keystroke. */
			a->menu_shortcuts[ind] = buf[0];
		} else {
			/* Treat anything else as no shortcut. */
			a->menu_shortcuts[ind] = KEYPRESS_NULL;
		}
	}
	return PARSE_ERROR_NONE;
}

static enum parser_error config_kp_as_mod(struct parser *parser)
{
	struct my_app *a = parser_priv(parser);

	a->kp_as_mod = (parser_getint(parser, "enabled") != 0);
	return PARSE_ERROR_NONE;
}

static struct parser *init_parse_config(struct my_app *a)
{
	struct parser *parser = parser_new();

	parser_reg(parser, "window-display uint index int display",
			config_window_display);
	parser_reg(parser, "window-fullscreen uint index sym fullscreen",
			config_window_fullscreen);
	parser_reg(parser, "window-full-rect uint index int x int y int w "
			"int h", config_window_rect);
	parser_reg(parser, "window-full-rect-fs uint index int x int y int w "
			"int h", config_window_rect_fs);
	parser_reg(parser, "window-renderer uint index sym type",
			config_window_renderer);
	parser_reg(parser, "window-wallpaper-path uint index str path",
			config_window_wallpaper_path);
	parser_reg(parser, "window-wallpaper-mode uint index str mode",
			config_window_wallpaper_mode);
	parser_reg(parser, "window-status-bar-font uint index int size str name",
			config_window_font);
	parser_reg(parser, "window-graphics-id uint index int id",
			config_window_graphics);
	parser_reg(parser, "window-tile-scale uint index sym which int scale",
			config_window_tile_scale);

	parser_reg(parser, "subwindow-window uint index uint windex ?int vis",
			config_subwindow_window);
	parser_reg(parser, "subwindow-full-rect uint index int x int y "
			"int w int h", config_subwindow_rect);
	parser_reg(parser, "subwindow-full-rect-fs uint index int x int y "
			"int w int h", config_subwindow_rect_fs);
	parser_reg(parser, "subwindow-font uint index int size str name",
			config_subwindow_font);
	parser_reg(parser, "subwindow-borders uint index sym borders",
			config_subwindow_borders);
	parser_reg(parser, "subwindow-top uint index sym top sym always",
			config_subwindow_top);
	parser_reg(parser, "subwindow-alpha uint index int alpha",
			config_subwindow_alpha);

	parser_reg(parser, "menu-shortcut uint index str keypress",
			config_menu_shortcut);
	parser_reg(parser, "kp-as-modifier int enabled", config_kp_as_mod);

	parser_setpriv(parser, a);

	return parser;
}

static void print_error(const char *name, struct parser *parser)
{
	struct parser_state state;
	parser_getstate(parser, &state);

	fprintf(stderr, "parse error in %s line %d column %d: %s: %s\n",
			name,
			state.line,
			state.col,
			state.msg,
			parser_error_str[state.error]);
}

static bool read_config_file(struct my_app *a)
{
	char line[1024];
	ang_file *config = file_open(a->config_file, MODE_READ, FTYPE_TEXT);
	struct parser *parser;
	int maxe, counte;
	bool result;

	if (config == NULL) {
		/* not an error, its ok for a config file to not exist */
		return false;
	}

	result = true;
	maxe = get_parser_error_limit();
	counte = 0;
	parser = init_parse_config(a);
	while (file_getl(config, line, sizeof(line))) {
		errr error = parser_parse(parser, line);

		if (error != PARSE_ERROR_NONE) {
			result = false;
			print_error(a->config_file, parser);
			if (maxe) {
				if (counte >= maxe - 1) {
					break;
				}
				++counte;
			}
		}
	}

	parser_destroy(parser);
	file_close(config);

	return result;
}

#endif /* USE_SDL2 */
