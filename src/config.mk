# slock version
VERSION = 1.7

# Customize below to fit your system

# paths
PREFIX = /usr/local
MANPREFIX = $(PREFIX)/share/man
ICONPREFIX = $(PREFIX)/share/icons
ICONPATH = $(ICONPREFIX)/hicolor/256x256/apps/slock.png

PKG_CONFIG = pkg-config

# includes and libs
INCS = `$(PKG_CONFIG) --cflags x11 xext xrandr libxcrypt`

LIBS = -lm `$(PKG_CONFIG) --libs x11 xext xrandr libxcrypt`

# flags
CPPFLAGS = -DVERSION=\"$(VERSION)\" \
           -DICONPATH=\"$(ICONPATH)\" \
           -D_DEFAULT_SOURCE -DHAVE_SHADOW_H

CFLAGS = -std=c99 -pedantic -Wall -Os $(INCS) $(CPPFLAGS)

LDFLAGS = -s $(LIBS)
COMPATSRC = explicit_bzero.c

# On OpenBSD and Darwin remove libxcrypt from INCS and LIBS:
#INCS = `$(PKG_CONFIG) --cflags x11 xext xrandr`
#LIBS = -lm `$(PKG_CONFIG) --libs x11 xext xrandr`
# On *BSD remove -DHAVE_SHADOW_H from CPPFLAGS
# On NetBSD add -D_NETBSD_SOURCE to CPPFLAGS
# On OpenBSD set COMPATSRC to empty
#COMPATSRC =

# compiler and linker
CC = cc
