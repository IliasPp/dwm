# dwm - dynamic window manager
# See LICENSE file for copyright and license details.

include config.mk

SRC = drw.c dwm.c util.c
OBJ = ${SRC:.c=.o}
SCRIPTS = dwm-session dwm-status dwm-exit dwm-rebuild

all: dwm

.c.o:
	${CC} -c ${CFLAGS} $<

${OBJ}: config.h config.mk i3like.h i3like.c

config.h:
	cp config.def.h $@

dwm: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

clean:
	rm -f dwm ${OBJ} dwm-${VERSION}.tar.gz

dist: clean
	mkdir -p dwm-${VERSION}
	cp -R LICENSE Makefile README config.def.h config.mk\
		config.h i3like.h i3like.c autostart.sh dwm.desktop bin README.md\
		dwm.1 drw.h util.h ${SRC} dwm.png transient.c dwm-${VERSION}
	tar -cf dwm-${VERSION}.tar dwm-${VERSION}
	gzip dwm-${VERSION}.tar
	rm -rf dwm-${VERSION}

install: all
	mkdir -p ${DESTDIR}${PREFIX}/bin
	cp -f dwm ${DESTDIR}${PREFIX}/bin
	chmod 755 ${DESTDIR}${PREFIX}/bin/dwm
	for s in ${SCRIPTS}; do \
		cp -f bin/$$s ${DESTDIR}${PREFIX}/bin/$$s && \
		chmod 755 ${DESTDIR}${PREFIX}/bin/$$s || exit 1; done
	mkdir -p ${DESTDIR}${XSESSIONS}
	sed "s|PREFIX|${PREFIX}|g" < dwm.desktop > ${DESTDIR}${XSESSIONS}/dwm.desktop
	chmod 644 ${DESTDIR}${XSESSIONS}/dwm.desktop
	mkdir -p ${DESTDIR}${MANPREFIX}/man1
	sed "s/VERSION/${VERSION}/g" < dwm.1 > ${DESTDIR}${MANPREFIX}/man1/dwm.1
	chmod 644 ${DESTDIR}${MANPREFIX}/man1/dwm.1

uninstall:
	for s in ${SCRIPTS}; do rm -f ${DESTDIR}${PREFIX}/bin/$$s; done
	rm -f ${DESTDIR}${XSESSIONS}/dwm.desktop
	rm -f ${DESTDIR}${PREFIX}/bin/dwm\
		${DESTDIR}${MANPREFIX}/man1/dwm.1

.PHONY: all clean dist install uninstall
