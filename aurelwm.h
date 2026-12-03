/* AurelWM - aurelwm.h: shared types and the few globals worth sharing */
#ifndef AURELWM_H
#define AURELWM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <swc.h>

#define NTAGS    9
#define TAGMASK  ((1u << NTAGS) - 1)

#ifndef VERSION
#define VERSION "0.1.0"
#endif

union arg {
	int i;
	unsigned ui;
	float f;
	const char *const *v;
};

enum clientmode { MODE_NONE, MODE_TILED, MODE_STACKED };

struct monitor;

struct client {
	struct swc_window *win;
	struct monitor *mon;
	struct client *next;   /* tiling order */
	struct client *snext;  /* focus history, most recent first */
	unsigned tags;
	enum clientmode mode;
	bool floating;
	bool fullscreen;
	bool placed;           /* floating window already has a position */
	bool hidden;
	bool occluded;         /* a layout asked for this window to stay hidden */
	bool ruled;            /* app_id rules already applied */
};

struct layout {
	const char *name;
	void (*arrange)(struct monitor *);   /* NULL means floating */
};

struct monitor {
	struct swc_screen *scr;
	struct monitor *next;
	const struct layout *layout;
	unsigned tagset;
	float mfact;
	int nmaster;
};

struct key {
	uint32_t mod;
	uint32_t sym;
	void (*func)(const union arg *);
	union arg arg;
};

struct button {
	uint32_t mod;
	uint32_t button;
	void (*press)(const union arg *);
	void (*release)(const union arg *);
	union arg arg;
};

struct rule {
	const char *app_id;
	unsigned tags;      /* 0 keeps the current tags */
	bool floating;
};

/* ---- core state (aurelwm.c) ---- */
extern struct client *clients;
extern struct client *stack;
extern struct client *sel;
extern struct monitor *monitors;
extern struct monitor *selmon;
extern struct wl_display *display;

/* ---- core helpers (aurelwm.c) ---- */
bool visible(const struct client *c);
struct client *nexttiled(struct client *c, const struct monitor *m);
struct client **clientlink(struct client *c);
void place(struct client *c, int x, int y, int w, int h);
void applygilds(struct client *c);
void arrange(struct monitor *m);
void focus(struct client *c);
const struct layout *layout_at(int i);
int layout_count(void);

/* ---- layouts (layout.c) ---- */
void tile(struct monitor *m);
void monocle(struct monitor *m);
void grid(struct monitor *m);

/* ---- commands (commands.c) ---- */
void spawncmd(const union arg *a);
void focusstack(const union arg *a);
void movestack(const union arg *a);
void zoom(const union arg *a);
void setmfact(const union arg *a);
void incnmaster(const union arg *a);
void setlayout(const union arg *a);
void cyclelayout(const union arg *a);
void togglefloat(const union arg *a);
void togglefullscreen(const union arg *a);
void killclient(const union arg *a);
void view(const union arg *a);
void tagclient(const union arg *a);
void focusmon(const union arg *a);
void sendmon(const union arg *a);
void quit(const union arg *a);
void grabmove(const union arg *a);
void grabresize(const union arg *a);
void grabend(const union arg *a);
void grabfloat(const union arg *a);
void grabdrop(const struct client *c);
void makefloating(struct client *c);

#endif
