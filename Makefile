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
	src/gfx/draw_list.c \
	src/gfx/draw_world.c \
	src/gfx/draw_actors.c \
	src/gfx/draw_hud.c \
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
ifneq ($(wildcard assets/ICON0.PNG),)
PSP_EBOOT_ICON = assets/ICON0.PNG
endif
ifneq ($(wildcard assets/PIC1.PNG),)
PSP_EBOOT_PIC1 = assets/PIC1.PNG
endif

PSPSDK ?= $(shell psp-config --pspsdk-path 2>/dev/null)

HOST_CC ?= cc
HOST_CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Werror -pedantic -Iinclude -Isrc/gfx
HOST_SOURCES = \
	src/core/game.c \
	src/core/camera.c \
	src/world/world.c \
	src/entities/player.c \
	src/entities/vehicle.c \
	src/entities/npc.c \
	src/entities/combat.c \
	src/gfx/draw_list.c \
	src/gfx/draw_world.c \
	src/gfx/draw_actors.c \
	src/gfx/draw_hud.c
HOST_HEADERS = include/fc_game.h include/fc_draw.h src/gfx/draw_internal.h
HOST_TEST = build/host-tests
HOST_PREVIEW = build/preview

.PHONY: all host-test test host-clean preview

host-test: $(HOST_TEST)
	./$(HOST_TEST)

test: host-test

$(HOST_TEST): $(HOST_SOURCES) tests/test_game.c $(HOST_HEADERS)
	mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(HOST_SOURCES) tests/test_game.c -lm -o $@

# Software-rasterises the real draw list to build/preview_N.ppm so the look
# can be checked without a PSP or emulator (see tools/ppm2png.py).
preview: $(HOST_PREVIEW)
	./$(HOST_PREVIEW) build/preview

$(HOST_PREVIEW): $(HOST_SOURCES) tools/preview.c $(HOST_HEADERS)
	mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(HOST_SOURCES) tools/preview.c -lm -o $@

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
