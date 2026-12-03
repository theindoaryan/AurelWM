/* AurelWM - theme.h
 *
 * The gilded look. Everything visual lives here: the palette, the gilds
 * (AurelWM's double borders) and the gaps. Colors are written as plain six
 * digit hex and given human readable names, so the rest of the code never
 * mentions a raw number.
 */
#ifndef AURELWM_THEME_H
#define AURELWM_THEME_H

/* ---- palette: muted antique gold, no neon anywhere ---- */
#define ANTIQUE_GOLD    b39342  /* the signature tone */
#define BURNISHED_GOLD  9c8140
#define PALE_GOLD       d9c58f
#define PARCHMENT       e8dcb5
#define BRONZE          6b5a30
#define DARK_BRONZE     4a3e22
#define UMBER           2b2418
#define IVORY           f1e9d0

/* ---- gilds: the double border around every window ----
 * The inner gild hugs the window, the outer gild frames it. */
#define GILD_INNER_WIDTH        1
#define GILD_OUTER_WIDTH        3

#define GILD_INNER_FOCUSED      PALE_GOLD
#define GILD_OUTER_FOCUSED      ANTIQUE_GOLD
#define GILD_INNER_RESTING      BRONZE
#define GILD_OUTER_RESTING      DARK_BRONZE

/* ---- spacing ---- */
#define GAP_PX                  8   /* between windows and screen edge */
#define MASTER_FACTOR           0.55f
#define MASTER_COUNT            1
#define FLOAT_FRACTION_NUM      3   /* new floating windows open at 3/5 */
#define FLOAT_FRACTION_DEN      5

/* ---- colors for helper programs (launcher etc.), as "#rrggbb" ---- */
#define HEXNUM_(h) 0x##h
#define HEXNUM(h)  HEXNUM_(h)
#define HEXSTR_(h) "#" #h
#define HEXSTR(h)  HEXSTR_(h)

#define GILD_BORDER_TOTAL (GILD_INNER_WIDTH + GILD_OUTER_WIDTH)

#endif
