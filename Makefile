CC      ?= cc
CFLAGS  ?= -Wall -Wextra -O2 -std=c11
LDFLAGS ?= -lcurl

PREFIX ?= /usr/local

SRCS = rip.c http.c extract.c download.c
OBJS = $(SRCS:.c=.o)

rip: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) rip

install: rip
	install -m 0755 rip $(DESTDIR)$(PREFIX)/bin/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/rip

.PHONY: clean install uninstall
