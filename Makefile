# AurelWM - an antique-gilded Wayland compositor on neuswc
# Builds with bmake or any make: bmake && doas bmake install
# See LICENSE file for copyright and license details.

VERSION = 0.1.0

PREFIX    = /usr/local
MANPREFIX = ${PREFIX}/share/man
SESSIONS  = ${PREFIX}/share/wayland-sessions

CC = clang

# pkg-config name of the neuswc library; change if your install names it
# differently (check: pkg-config --list-all | grep swc)
SWC_PC = swc
PKGS   = ${SWC_PC} wayland-server xkbcommon

CPPFLAGS = -D_POSIX_C_SOURCE=200809L -DVERSION=\"${VERSION}\"
CFLAGS   = -std=c99 -pedantic -Wall -Wextra -Os `pkg-config --cflags ${PKGS}`
LDFLAGS  = `pkg-config --libs ${PKGS}`

SRC = aurelwm.c commands.c layout.c util.c
OBJ = ${SRC:.c=.o}

all: aurelwm

.c.o:
	${CC} ${CPPFLAGS} ${CFLAGS} -c $<

${OBJ}: aurelwm.h theme.h util.h
aurelwm.o: config.h

aurelwm: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

clean:
	rm -f aurelwm ${OBJ}

install: aurelwm
	mkdir -p ${DESTDIR}${PREFIX}/bin
	cp -f aurelwm ${DESTDIR}${PREFIX}/bin
	chmod 755 ${DESTDIR}${PREFIX}/bin/aurelwm
	mkdir -p ${DESTDIR}${MANPREFIX}/man1
	sed "s/VERSION/${VERSION}/g" < aurelwm.1 > ${DESTDIR}${MANPREFIX}/man1/aurelwm.1
	chmod 644 ${DESTDIR}${MANPREFIX}/man1/aurelwm.1
	mkdir -p ${DESTDIR}${SESSIONS}
	cp -f aurelwm.desktop ${DESTDIR}${SESSIONS}
	chmod 644 ${DESTDIR}${SESSIONS}/aurelwm.desktop

uninstall:
	rm -f ${DESTDIR}${PREFIX}/bin/aurelwm
	rm -f ${DESTDIR}${MANPREFIX}/man1/aurelwm.1
	rm -f ${DESTDIR}${SESSIONS}/aurelwm.desktop

.PHONY: all clean install uninstall
