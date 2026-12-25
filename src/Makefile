# slock - simple screen locker
# See LICENSE file for copyright and license details.

include config.mk

SRC = slock.c ${COMPATSRC}
OBJ = ${SRC:.c=.o}

all: slock

.c.o:
	${CC} -c ${CFLAGS} $<

${OBJ}: config.h config.mk util.h

config.h: config.def.h
	cp config.def.h $@

slock: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

clean:
	rm -f config.h slock ${OBJ} slock-${VERSION}.tar.gz

dist: clean
	mkdir -p slock-${VERSION}
	cp -R LICENSE Makefile README slock.1 config.mk \
		${SRC} config.def.h util.h slock-${VERSION}
	tar -cf slock-${VERSION}.tar slock-${VERSION}
	gzip slock-${VERSION}.tar
	rm -rf slock-${VERSION}

install: all
	mkdir -p ${DESTDIR}${PREFIX}/bin
	cp -f slock ${DESTDIR}${PREFIX}/bin
	chmod 755 ${DESTDIR}${PREFIX}/bin/slock
	chmod u+s ${DESTDIR}${PREFIX}/bin/slock
	mkdir -p ${DESTDIR}${MANPREFIX}/man1
	sed "s/VERSION/${VERSION}/g" <slock.1 >${DESTDIR}${MANPREFIX}/man1/slock.1
	chmod 644 ${DESTDIR}${MANPREFIX}/man1/slock.1
	mkdir -p ${DESTDIR}${ICONPREFIX}/hicolor/scalable/apps
	cp -f ../slock.svg ${DESTDIR}${ICONPREFIX}/hicolor/scalable/apps/slock.svg
	mkdir -p ${DESTDIR}${ICONPREFIX}/hicolor/256x256/apps
	cp -f slock.png ${DESTDIR}${ICONPREFIX}/hicolor/256x256/apps/slock.png

uninstall:
	rm -f ${DESTDIR}${PREFIX}/bin/slock
	rm -f ${DESTDIR}${MANPREFIX}/man1/slock.1
	rm -f ${DESTDIR}${ICONPREFIX}/hicolor/scalable/apps/slock.svg
	rm -f ${DESTDIR}${ICONPREFIX}/hicolor/256x256/apps/slock.png

.PHONY: all clean dist install uninstall
