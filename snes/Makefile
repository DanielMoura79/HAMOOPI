ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(ROOT)/..)
DOCKER_IMAGE ?= hamoopi-pvsneslib:4.8.0
BACKEND_SOURCES := platform_snes.c platform_snes_audio.c fight_view.c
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
		-v "$(REPO):/workdir" "$(DOCKER_IMAGE)"

image:
	docker build -t "$(DOCKER_IMAGE)" - < "$(ROOT)/Dockerfile.snes"

# A local ROM build requires PVSnesLib 4.8.0, Lua 5.4 and Pillow 10.1+.
rom:
	test -x "$(PVSNESLIB_HOME)/devkitsnes/bin/816-tcc"
	mkdir -p out
	@set -eu; \
		work=out/.build; \
		mkdir "$$work" || { echo "SNES build directory is already in use: $$work" >&2; exit 1; }; \
		trap 'rm -rf "$$work"' EXIT; \
		trap 'exit 1' HUP INT TERM; \
		mkdir -p "$$work/src"; \
		python3 ../tools/catalog/pack.py snes "$$work"; \
		SNES_BUILD_DIR="$$work" python3 tools/pack.py; \
		cp src/*.c ../src/core/combat/*.c ../src/game_data/combat/*.c ../src/game_data/presentation/*.c ../src/presentation/*.c $(addprefix ../src/backend/snes/,$(BACKEND_SOURCES)) "$$work/src/"; \
		cp "$$work"/catalog/src/game_data/combat/*.c "$$work"/catalog/src/game_data/presentation/*.c "$$work/src/"; \
		$(MAKE) -C "$$work" -f ../../rom.mk; \
		mv "$$work/HAMOOPI.sym" "$$work/HAMOOPI.symfull" out/; \
		mv "$$work/HAMOOPI.sfc" out/

clean:
	rm -rf "$(ROOT)/out"

run:
	"$(RETROARCH)" -L "$(CORE)" "$(ROOT)/out/HAMOOPI.sfc"
