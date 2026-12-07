SRCS = tinyasm.c parser.c ins.c dlist.c asm.c regmap.c dir.c
OBJS = $(SRCS:.c=.o)
CC = gcc

CFLAGS ?= -O2 -Wall -foptimize-sibling-calls

PREFIX ?= /usr/local

all: tinyasm
tinyasm: $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) -c -o $@ $^ $(CFLAGS)

.PHONY: clean install uninstall
clean:
	rm -f tinyasm $(OBJS)

install: tinyasm
	install tinyasm $(DESTDIR)$(PREFIX)/bin

uninstall: tinyasm
	rm -f tinyasm $(DESTDIR)$(PREFIX)/bin/tinyasm
