SRC := src
ROMNAME := HAMOOPI
FASTROM := 1
ROMBANKS := 64
ROMSIZE := 0B
CARTRIDGETYPE := 02
SRAMSIZE := 01

include $(PVSNESLIB_HOME)/devkitsnes/snes_rules

CFLAGS += -I../../../src/core/combat -I../../../src/game_data/combat -I../../../src/game_data/presentation -I../../../src/backend/snes -I../../../src/presentation
all: $(ROMNAME).sfc
