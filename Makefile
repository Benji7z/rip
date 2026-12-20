CC      ?= cc
CFLAGS  ?= -Wall -Wextra -O2 -std=c11 -Iinclude -Ithird_party
LDFLAGS ?= -lcurl -lm

PREFIX ?= /usr/local

SRCS = src/rip.c src/http.c src/extract.c src/download.c third_party/cJSON.c
OBJS = $(SRCS:.c=.o)
DEPS = $(OBJS:.o=.d)

rip: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# -MMD -MP: track header dependencies so editing a .h rebuilds what uses it
%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# vendored code: don't spam warnings we can't fix
third_party/cJSON.o: CFLAGS += -w

clean:
	rm -f $(OBJS) $(DEPS) rip

install: rip
	install -m 0755 rip $(DESTDIR)$(PREFIX)/bin/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/rip

-include $(DEPS)

.PHONY: clean install uninstall
