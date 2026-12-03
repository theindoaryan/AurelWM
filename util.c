/* AurelWM - util.c: small helpers shared by every file */
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

static void
vreport(const char *fmt, va_list ap)
{
	fputs("aurelwm: ", stderr);
	vfprintf(stderr, fmt, ap);

	/* a trailing colon asks for the errno text, dwm style */
	if (fmt[0] && fmt[strlen(fmt) - 1] == ':') {
		fputc(' ', stderr);
		perror(NULL);
	} else {
		fputc('\n', stderr);
	}
}

void
die(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vreport(fmt, ap);
	va_end(ap);
	exit(1);
}

void
warn(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vreport(fmt, ap);
	va_end(ap);
}

int
clampi(int v, int lo, int hi)
{
	if (v < lo)
		return lo;
	if (v > hi)
		return hi;
	return v;
}

/* Run a NULL-terminated argv detached from the compositor. */
void
spawn(const char *const *argv)
{
	struct sigaction sa;
	sigset_t none;
	pid_t pid;

	if (!argv || !argv[0])
		return;

	pid = fork();
	if (pid < 0) {
		warn("fork:");
		return;
	}
	if (pid > 0)
		return;

	/* child: undo the compositor's SIGCHLD policy before exec */
	setsid();
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sa.sa_handler = SIG_DFL;
	sigaction(SIGCHLD, &sa, NULL);
	sigemptyset(&none);
	sigprocmask(SIG_SETMASK, &none, NULL);   /* signalfd blocks signals */

	execvp(argv[0], (char *const *)argv);
	fprintf(stderr, "aurelwm: exec %s failed: %s\n", argv[0], strerror(errno));
	_exit(1);
}
