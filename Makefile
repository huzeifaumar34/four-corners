.DEFAULT_GOAL := all

TARGET = FourCorners

C_SOURCES = \
	src/main.c \
	src/core/game.c \
	src/core/camera.c \
	src/world/world.c \
	src/entities/player.c \
	src/entities/vehicle.c \
	src/entities/npc.c \
	src/entities/combat.c \
	src/gfx/render_psp.c

OBJS = $(C_SOURCES:.c=.o)

INCDIR = include
CFLAGS = -O2 -G0 -Wall -Wextra -std=c99 -Iinclude
ASFLAGS = $(CFLAGS)
LIBDIR =
LIBS = -lpspgu -lpspge -lpspdisplay -lpspctrl -lpsprtc -lm
LDFLAGS =

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Four Corners: Street Kings

PSPSDK ?= $(shell psp-config --pspsdk-path 2>/dev/null)

HOST_CC ?= cc
HOST_CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Werror -pedantic -Iinclude
HOST_SOURCES = \
	src/core/game.c \
	src/core/camera.c \
	src/world/world.c \
	src/entities/player.c \
	src/entities/vehicle.c \
	src/entities/npc.c \
	src/entities/combat.c
HOST_TEST = build/host-tests

.PHONY: all host-test test host-clean

host-test: $(HOST_TEST)
	./$(HOST_TEST)

test: host-test

$(HOST_TEST): $(HOST_SOURCES) tests/test_game.c include/fc_game.h
	mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(HOST_SOURCES) tests/test_game.c -lm -o $@

host-clean:
	rm -rf build

ifneq ($(strip $(PSPSDK)),)
include $(PSPSDK)/lib/build.mak
clean: host-clean
else
.PHONY: clean
all: host-test
clean: host-clean
endif
