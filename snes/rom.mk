SRC := src
ROMNAME := HAMOOPI
FASTROM := 1
ROMBANKS := 64
ROMSIZE := 0B

include $(PVSNESLIB_HOME)/devkitsnes/snes_rules

CFLAGS += -I../../inc -I../../../genesis/inc -I../../../genesis/src -I../../../src/modules
all: $(ROMNAME).sfc
