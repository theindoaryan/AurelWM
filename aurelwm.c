/* AurelWM - aurelwm.c: an elegant, antique-gilded Wayland compositor.
 *
 * Built on neuswc. This file owns the window and screen lifecycle, focus,
 * the gilds and the event loop. Layout math lives in layout.c, user actions
 * in commands.c, and everything you are meant to edit in config.h/theme.h.
 *
 * Deliberately absent: D-Bus, PipeWire, status bars, volume or brightness
 * handling, IPC, config parsing. Bind a key to a program instead.
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <wayland-server-core.h>
#include <wayland-server-protocol.h>

#include "aurelwm.h"
#include "theme.h"
#include "util.h"
#include "config.h"

struct client *clients;
struct client *stack;
struct client *sel;
struct monitor *monitors;
struct monitor *selmon;
struct wl_display *display;

/* ---- layouts, exported for commands.c ---- */

const struct layout *
layout_at(int i)
{
	int n = (int)LEN(layouts);

	return &layouts[((i % n) + n) % n];
}

int
layout_count(void)
{
	return (int)LEN(layouts);
}

/* ---- client queries ---- */

bool
visible(const struct client *c)
{
	return c->mon && (c->tags & c->mon->tagset);
}

static bool
tiledlike(const struct client *c)
{
	return !c->floating && !c->fullscreen;
}

/* Next client at or after c that the layout of m is responsible for. */
struct client *
nexttiled(struct client *c, const struct monitor *m)
{
	for (; c && (c->mon != m || !visible(c) || !tiledlike(c) ||
	             !m->layout->arrange); c = c->next)
		;
	return c;
}

struct client **
clientlink(struct client *c)
{
	struct client **pp;

	for (pp = &clients; *pp && *pp != c; pp = &(*pp)->next)
		;
	return pp;
}

static void
attachstack(struct client *c)
{
	c->snext = stack;
	stack = c;
}

static void
detachstack(struct client *c)
{
	struct client **pp;

	for (pp = &stack; *pp && *pp != c; pp = &(*pp)->snext)
		;
	if (*pp)
		*pp = c->snext;
}

/* ---- the gilds ---- */

void
applygilds(struct client *c)
{
	bool lit = (c == sel);

	if (c->fullscreen) {
		swc_window_set_border(c->win, 0, 0, 0, 0);
		return;
	}
	swc_window_set_border(c->win,
	    lit ? HEXNUM(GILD_INNER_FOCUSED) : HEXNUM(GILD_INNER_RESTING),
	    GILD_INNER_WIDTH,
	    lit ? HEXNUM(GILD_OUTER_FOCUSED) : HEXNUM(GILD_OUTER_RESTING),
	    GILD_OUTER_WIDTH);
}

/* ---- placement ---- */

/* Put the outer cell (x, y, w, h) on screen; the gilds sit inside the cell. */
void
place(struct client *c, int x, int y, int w, int h)
{
	int bw = c->fullscreen ? 0 : GILD_BORDER_TOTAL;
	struct swc_rectangle r;

	r.x = x + bw;
	r.y = y + bw;
	r.width = (uint32_t)clampi(w - 2 * bw, 1, 1 << 16);
	r.height = (uint32_t)clampi(h - 2 * bw, 1, 1 << 16);
	swc_window_set_geometry(c->win, &r);
}

static void
placefloat(struct client *c)
{
	struct swc_rectangle u = c->mon->scr->usable_geometry;
	int w = (int)u.width * FLOAT_FRACTION_NUM / FLOAT_FRACTION_DEN;
	int h = (int)u.height * FLOAT_FRACTION_NUM / FLOAT_FRACTION_DEN;

	place(c, u.x + ((int)u.width - w) / 2, u.y + ((int)u.height - h) / 2, w, h);
	c->placed = true;
}

static void
setmode(struct client *c)
{
	enum clientmode want;

	want = (tiledlike(c) && c->mon && c->mon->layout->arrange)
	    ? MODE_TILED : MODE_STACKED;
	if (c->mode == want)
		return;
	if (want == MODE_TILED)
		swc_window_set_tiled(c->win);
	else
		swc_window_set_stacked(c->win);
	c->mode = want;
}

static void
setshown(struct client *c, bool show)
{
	if (show && c->hidden) {
		swc_window_show(c->win);
		c->hidden = false;
	} else if (!show && !c->hidden) {
		swc_window_hide(c->win);
		c->hidden = true;
	}
}

/* Bring one monitor up to date with the state of its clients. */
void
arrange(struct monitor *m)
{
	struct swc_rectangle g;
	struct client *c;

	if (!m)
		return;

	for (c = clients; c; c = c->next)
		if (c->mon == m) {
			c->occluded = false;
			setmode(c);
		}

	if (m->layout->arrange)
		m->layout->arrange(m);

	for (c = clients; c; c = c->next) {
		if (c->mon != m)
			continue;
		if (c->fullscreen) {
			g = m->scr->geometry;
			place(c, g.x, g.y, g.width, g.height);
		} else if (!tiledlike(c) || !m->layout->arrange) {
			if (!c->placed)
				placefloat(c);
		}
		setshown(c, visible(c) && !c->occluded);
	}
}

/* ---- focus ---- */

void
focus(struct client *c)
{
	struct client *old = sel;

	if (!c || !visible(c))
		for (c = stack; c && !(c->mon == selmon && visible(c)); c = c->snext)
			;
	if (c) {
		detachstack(c);
		attachstack(c);
		selmon = c->mon;
	}
	sel = c;

	if (old && old != c)
		applygilds(old);
	if (c)
		applygilds(c);
	swc_window_focus(c ? c->win : NULL);

	/* monocle shows whichever window has focus */
	if (selmon && selmon->layout->arrange == monocle)
		arrange(selmon);
}

/* ---- window events ---- */

static void
applyrules(struct client *c)
{
	const char *id = c->win->app_id;
	size_t i;

	if (!id || c->ruled)
		return;
	c->ruled = true;

	for (i = 0; i < LEN(rules); i++) {
		if (strcmp(id, rules[i].app_id) != 0)
			continue;
		if (rules[i].tags)
			c->tags = rules[i].tags & TAGMASK;
		if (rules[i].floating) {
			c->floating = true;
			c->placed = false;
		}
	}
	arrange(c->mon);
	if (c == sel && !visible(c))
		focus(NULL);
}

static void
window_destroy(void *data)
{
	struct client *c = data;
	struct monitor *m = c->mon;

	grabdrop(c);
	*clientlink(c) = c->next;
	detachstack(c);
	if (sel == c)
		sel = NULL;
	free(c);

	focus(NULL);
	arrange(m);
}

static void
window_entered(void *data)
{
	struct client *c = data;

	if (c != sel && visible(c))
		focus(c);
}

static void
window_app_id_changed(void *data)
{
	applyrules(data);
}

/* A client asked for a drag (e.g. grabbed its own titlebar). swc runs it. */
static void
window_move(void *data)
{
	struct client *c = data;

	if (c->fullscreen)
		return;
	makefloating(c);
	swc_window_begin_move(c->win);
}

static void
window_resize(void *data)
{
	struct client *c = data;

	if (c->fullscreen)
		return;
	makefloating(c);
	swc_window_begin_resize(c->win, SWC_WINDOW_EDGE_BOTTOM | SWC_WINDOW_EDGE_RIGHT);
}

static const struct swc_window_handler window_handler = {
	.destroy        = window_destroy,
	.app_id_changed = window_app_id_changed,
	.entered        = window_entered,
	.move           = window_move,
	.resize         = window_resize,
};

static void
new_window(struct swc_window *w)
{
	struct client *c = calloc(1, sizeof(*c));

	if (!c) {
		warn("calloc:");
		return;
	}
	c->win = w;
	c->mon = selmon;
	c->tags = selmon ? selmon->tagset : 1;
	c->mode = MODE_NONE;
	c->hidden = true;               /* the first arrange() shows it */
	c->floating = (w->parent != NULL);   /* dialogs float */

	swc_window_set_handler(w, &window_handler, c);
	c->next = clients;              /* newest window becomes master */
	clients = c;
	attachstack(c);

	applyrules(c);
	applygilds(c);
	arrange(c->mon);
	focus(c);
}

/* ---- screen events ---- */

static void
screen_destroy(void *data)
{
	struct monitor *m = data, **pp;
	struct client *c;

	for (pp = &monitors; *pp && *pp != m; pp = &(*pp)->next)
		;
	if (*pp)
		*pp = m->next;
	if (selmon == m)
		selmon = monitors;

	/* rehome the windows; with no screen left they wait for the next one */
	for (c = clients; c; c = c->next) {
		if (c->mon != m)
			continue;
		c->mon = selmon;
		c->tags = selmon ? selmon->tagset : c->tags;
		c->placed = false;
		c->mode = MODE_NONE;
	}
	free(m);
	arrange(selmon);
	focus(NULL);
}

static void
screen_usable_changed(void *data)
{
	arrange(data);
}

static void
screen_entered(void *data)
{
	selmon = data;
}

static const struct swc_screen_handler screen_handler = {
	.destroy                 = screen_destroy,
	.usable_geometry_changed = screen_usable_changed,
	.entered                 = screen_entered,
};

static void
new_screen(struct swc_screen *s)
{
	struct monitor *m = calloc(1, sizeof(*m)), **pp;
	struct client *c;

	if (!m) {
		warn("calloc:");
		return;
	}
	m->scr = s;
	m->layout = &layouts[0];
	m->tagset = 1;
	m->mfact = MASTER_FACTOR;
	m->nmaster = MASTER_COUNT;

	for (pp = &monitors; *pp; pp = &(*pp)->next)
		;
	*pp = m;
	swc_screen_set_handler(s, &screen_handler, m);
	if (!selmon)
		selmon = m;

	for (c = clients; c; c = c->next)
		if (!c->mon) {
			c->mon = m;
			c->tags = m->tagset;
		}
	arrange(m);
	focus(NULL);
}

static const struct swc_manager manager = {
	.new_screen = new_screen,
	.new_window = new_window,
};

/* ---- input bindings ---- */

static void
keypress(void *data, uint32_t time, uint32_t value, uint32_t state)
{
	const struct key *k = data;

	(void)time;
	(void)value;
	if (state == WL_KEYBOARD_KEY_STATE_PRESSED)
		k->func(&k->arg);
}

static void
buttonpress(void *data, uint32_t time, uint32_t value, uint32_t state)
{
	const struct button *b = data;

	(void)time;
	(void)value;
	if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
		if (b->press)
			b->press(&b->arg);
	} else if (b->release) {
		b->release(&b->arg);
	}
}

static void
setupbindings(void)
{
	size_t i;

	for (i = 0; i < LEN(keys); i++)
		if (swc_add_binding(SWC_BINDING_KEY, keys[i].mod, keys[i].sym,
		                    keypress, (void *)&keys[i]) < 0)
			warn("cannot bind key %zu", i);

	for (i = 0; i < LEN(buttons); i++)
		if (swc_add_binding(SWC_BINDING_BUTTON, buttons[i].mod,
		                    buttons[i].button, buttonpress,
		                    (void *)&buttons[i]) < 0)
			warn("cannot bind button %zu", i);
}

/* ---- process plumbing ---- */

static int
onsignal(int sig, void *data)
{
	(void)sig;
	(void)data;
	wl_display_terminate(display);
	return 0;
}

static void
setupsignals(void)
{
	struct sigaction sa;
	struct wl_event_loop *loop = wl_display_get_event_loop(display);

	/* let the kernel reap children we spawn; nobody waits on launchers */
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_NOCLDSTOP | SA_NOCLDWAIT | SA_RESTART;
	sa.sa_handler = SIG_DFL;
	sigaction(SIGCHLD, &sa, NULL);

	wl_event_loop_add_signal(loop, SIGINT, onsignal, NULL);
	wl_event_loop_add_signal(loop, SIGTERM, onsignal, NULL);
	wl_event_loop_add_signal(loop, SIGHUP, onsignal, NULL);
}

static void
runautostart(void)
{
	size_t i;

	for (i = 0; i < LEN(autostart); i++)
		if (autostart[i])
			spawn(autostart[i]);
}

int
main(int argc, char *argv[])
{
	const char *socket;

	if (argc == 2 && !strcmp(argv[1], "-v")) {
		puts("aurelwm " VERSION);
		return 0;
	}
	if (argc != 1)
		die("usage: aurelwm [-v]");
	if (!getenv("XDG_RUNTIME_DIR"))
		die("XDG_RUNTIME_DIR is not set");

	display = wl_display_create();
	if (!display)
		die("cannot create wayland display");
	socket = wl_display_add_socket_auto(display);
	if (!socket)
		die("cannot open a wayland socket");

	setupsignals();
	if (!swc_initialize(display, NULL, &manager))
		die("cannot initialize neuswc (start with: swc-launch aurelwm)");

	setenv("WAYLAND_DISPLAY", socket, 1);
	setupbindings();
	runautostart();

	wl_display_run(display);

	swc_finalize();
	wl_display_destroy(display);
	return 0;
}
