# See LICENSE file for copyright and license details.

TOP = .

include config.mak

SRC := $(wildcard $(TOPSRC)/src/*.c)
OBJ := $(patsubst $(TOPSRC)/src/%.c,obj/%.o,$(SRC))

CFLAGS += -I$(TOPSRC)/include

all: libmcp2515.a

libmcp2515.a: $(OBJ)
	@mkdir -p $(@D)
	$(AR) rcs $@ $^

obj/%.o: $(TOPSRC)/src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	@rm -frv libmcp2515.a obj

dist: clean
	@rm -fv config.mak

install: all
	@mkdir -p $(DESTDIR)$(INCDIR) $(DESTDIR)$(LIBDIR)
	@cp -rv $(TOPSRC)/include/mcp2515 $(DESTDIR)$(INCDIR)
	@cp -v $(TOPSRC)/libmcp2515.a $(DESTDIR)$(LIBDIR)

uninstall:
	@rm -frv $(DESTDIR)$(INCDIR)/mcp2515
	@rm -fv $(DESTDIR)$(LIBDIR)/libmcp2515.a

.PHONY: all clean dist install uninstall
