ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(ROOT)/..)
DOCKER_IMAGE ?= hamoopi-pvsneslib:4.8.0
FIGHT_SOURCES := fighter.c hit.c hit_spark.c ryu_moves.c tpl_moves.c ryu_boxes.c tpl_boxes.c
ifeq ($(shell uname -s),Darwin)
RETROARCH ?= /Applications/RetroArch.app/Contents/MacOS/RetroArch
CORE ?= $(HOME)/Library/Application Support/RetroArch/cores/snes9x2010_libretro.dylib
else
RETROARCH ?= retroarch
CORE ?= snes9x
endif

.PHONY: compile image rom clean run

compile: image
	docker run --rm --user "$$(id -u):$$(id -g)" \
		-v "$(REPO):/workdir" -w /workdir/snes "$(DOCKER_IMAGE)" make rom

image:
	docker build -t "$(DOCKER_IMAGE)" "$(ROOT)"

# The ROM build also works with a local PVSnesLib 4.8.0 installation and Pillow 10.1+.
rom:
	test -x "$(PVSNESLIB_HOME)/devkitsnes/bin/816-tcc"
	mkdir -p out
	@set -eu; \
		work=out/.build; \
		mkdir "$$work" || { echo "SNES build directory is already in use: $$work" >&2; exit 1; }; \
		trap 'rm -rf "$$work"' EXIT; \
		trap 'exit 1' HUP INT TERM; \
		mkdir -p "$$work/src/modules"; \
		SNES_BUILD_DIR="$$work" python3 tools/pack.py; \
		cp src/*.c $(addprefix ../genesis/src/,$(FIGHT_SOURCES)) "$$work/src/"; \
		cp ../src/modules/round.c ../src/modules/special_input.c "$$work/src/"; \
		cp ../src/modules/chbox.c ../genesis/src/modules/collision.h "$$work/src/modules/"; \
		$(MAKE) -C "$$work" -f ../../rom.mk; \
		mv "$$work/HAMOOPI.sym" "$$work/HAMOOPI.symfull" out/; \
		mv "$$work/HAMOOPI.sfc" out/

clean:
	rm -rf "$(ROOT)/out"

run:
	"$(RETROARCH)" -L "$(CORE)" "$(ROOT)/out/HAMOOPI.sfc"
