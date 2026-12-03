/* AurelWM - config.h
 *
 * Edit, then `bmake && doas bmake install`. Colors, gilds and gaps live in
 * theme.h; this file holds what to run, what to bind and which windows get
 * special treatment. It is included by aurelwm.c only.
 */
#include <linux/input-event-codes.h>
#include <xkbcommon/xkbcommon-keysyms.h>

#include "theme.h"

/* ---- modifiers ---- */
#define SUPER SWC_MOD_LOGO
#define SHIFT SWC_MOD_SHIFT
#define CTRL  SWC_MOD_CTRL

/* ---- programs ---- */
static const char *const termcmd[] = { "foot", NULL };

/* bemenu wearing the gilded palette */
static const char *const menucmd[] = {
	"bemenu-run",
	"--tb", HEXSTR(ANTIQUE_GOLD), "--tf", HEXSTR(UMBER),
	"--fb", HEXSTR(UMBER),        "--ff", HEXSTR(PALE_GOLD),
	"--nb", HEXSTR(UMBER),        "--nf", HEXSTR(PARCHMENT),
	"--hb", HEXSTR(BURNISHED_GOLD), "--hf", HEXSTR(UMBER),
	NULL
};

/* run once when AurelWM starts: add `static const char *const x[]` and list &x */
static const char *const *const autostart[] = {
	NULL
};

/* ---- layouts: the first one is the default ---- */
static const struct layout layouts[] = {
	{ "tile",    tile    },
	{ "monocle", monocle },
	{ "grid",    grid    },
	{ "float",   NULL    },
};

/* ---- window rules, matched on app_id ---- */
static const struct rule rules[] = {
	/* app_id        tags  floating */
	{ "xmessage",    0,    true },
	{ "pinentry",    0,    true },
	{ "gcr-prompter", 0,   true },
};

/* ---- keys ----
 * TAGKEYS binds Super+N to view tag N and Super+Shift+N to send the focused
 * window there. The shifted keysym is listed too, since a layout reports
 * "!" rather than "1" while Shift is held. */
#define TAGKEYS(KEY, SHIFTED, N) \
	{ SUPER,         KEY,     view,      { .ui = 1u << (N) } }, \
	{ SUPER | SHIFT, KEY,     tagclient, { .ui = 1u << (N) } }, \
	{ SUPER | SHIFT, SHIFTED, tagclient, { .ui = 1u << (N) } }

static const struct key keys[] = {
	/* launch */
	{ SUPER,         XKB_KEY_Return, spawncmd,         { .v = termcmd } },
	{ SUPER,         XKB_KEY_p,      spawncmd,         { .v = menucmd } },

	/* windows */
	{ SUPER,         XKB_KEY_j,      focusstack,       { .i = +1 } },
	{ SUPER,         XKB_KEY_k,      focusstack,       { .i = -1 } },
	{ SUPER | SHIFT, XKB_KEY_j,      movestack,        { .i = +1 } },
	{ SUPER | SHIFT, XKB_KEY_k,      movestack,        { .i = -1 } },
	{ SUPER | SHIFT, XKB_KEY_Return, zoom,             { 0 } },
	{ SUPER | SHIFT, XKB_KEY_c,      killclient,       { 0 } },
	{ SUPER | SHIFT, XKB_KEY_space,  togglefloat,      { 0 } },
	{ SUPER | SHIFT, XKB_KEY_f,      togglefullscreen, { 0 } },

	/* layout */
	{ SUPER,         XKB_KEY_h,      setmfact,         { .f = -0.05f } },
	{ SUPER,         XKB_KEY_l,      setmfact,         { .f = +0.05f } },
	{ SUPER,         XKB_KEY_i,      incnmaster,       { .i = +1 } },
	{ SUPER,         XKB_KEY_o,      incnmaster,       { .i = -1 } },
	{ SUPER,         XKB_KEY_t,      setlayout,        { .i = 0 } },
	{ SUPER,         XKB_KEY_m,      setlayout,        { .i = 1 } },
	{ SUPER,         XKB_KEY_g,      setlayout,        { .i = 2 } },
	{ SUPER,         XKB_KEY_f,      setlayout,        { .i = 3 } },
	{ SUPER,         XKB_KEY_space,  cyclelayout,      { 0 } },

	/* monitors */
	{ SUPER,         XKB_KEY_comma,  focusmon,         { .i = -1 } },
	{ SUPER,         XKB_KEY_period, focusmon,         { .i = +1 } },
	{ SUPER | SHIFT, XKB_KEY_comma,  sendmon,          { .i = -1 } },
	{ SUPER | SHIFT, XKB_KEY_period, sendmon,          { .i = +1 } },

	/* tags */
	{ SUPER,         XKB_KEY_0,      view,             { .ui = TAGMASK } },
	TAGKEYS(XKB_KEY_1, XKB_KEY_exclam,      0),
	TAGKEYS(XKB_KEY_2, XKB_KEY_at,          1),
	TAGKEYS(XKB_KEY_3, XKB_KEY_numbersign,  2),
	TAGKEYS(XKB_KEY_4, XKB_KEY_dollar,      3),
	TAGKEYS(XKB_KEY_5, XKB_KEY_percent,     4),
	TAGKEYS(XKB_KEY_6, XKB_KEY_asciicircum, 5),
	TAGKEYS(XKB_KEY_7, XKB_KEY_ampersand,   6),
	TAGKEYS(XKB_KEY_8, XKB_KEY_asterisk,    7),
	TAGKEYS(XKB_KEY_9, XKB_KEY_parenleft,   8),

	/* leave */
	{ SUPER | SHIFT, XKB_KEY_q,      quit,             { 0 } },
};

/* ---- mouse ---- */
static const struct button buttons[] = {
	{ SUPER, BTN_LEFT,   grabmove,   grabend, { 0 } },
	{ SUPER, BTN_RIGHT,  grabresize, grabend, { 0 } },
	{ SUPER, BTN_MIDDLE, grabfloat,  NULL,    { 0 } },
};
