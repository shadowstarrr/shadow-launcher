APP=shadow-launcher
CC=gcc
CFLAGS=-Wall -Wextra -O2
LDLIBS=-lX11 -lImlib2
PKG_LIBS=$(shell pkg-config --cflags --libs librsvg-2.0 cairo gobject-2.0 glib-2.0)

PREFIX=/usr
BIN=$(PREFIX)/bin
DATADIR=$(PREFIX)/share/shadow-launcher

.PHONY: all clean install uninstall remove

all: $(APP)

$(APP): main.c
	$(CC) $(CFLAGS) -o $(APP) main.c $(LDLIBS) $(PKG_LIBS)

install: $(APP)
	mkdir -p $(BIN)
	mkdir -p $(DATADIR)
	cp $(APP) $(BIN)/$(APP)
	cp notfounded.png $(DATADIR)/notfounded.png

clean:
	rm -f $(APP)

uninstall:
	rm -f $(BIN)/$(APP)
	rm -f $(DATADIR)/notfounded.png
	rmdir --ignore-fail-on-non-empty $(DATADIR) 2>/dev/null || true

remove: uninstall
