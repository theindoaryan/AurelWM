/* AurelWM - util.h */
#ifndef AURELWM_UTIL_H
#define AURELWM_UTIL_H

#define LEN(a) (sizeof(a) / sizeof((a)[0]))

void die(const char *fmt, ...);
void warn(const char *fmt, ...);
void spawn(const char *const *argv);
int clampi(int v, int lo, int hi);

#endif
