UID := $(shell id -u)
GID := $(shell id -g)
DOCKER_IMAGE ?= hamoopi-sgdk:2.11
ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
REPO := $(patsubst %/,%,$(dir $(ROOT)))
UNAME_S := $(shell uname -s)
RETROARCH ?= $(shell which retroarch 2>/dev/null)
CORE := blastem

ifeq ($(UNAME_S),Darwin)
    RETROARCH := /Applications/RetroArch.app/Contents/MacOS/RetroArch
	CORE := genesis_plus_gx
    RETROARCH_CONFIG ?= $(ROOT)/retroarch-macos.cfg
    ifeq ($(notdir $(CORE)),genesis_plus_gx)
        # Genesis Plus GX libretro device ID for an MD Joypad 6 Button.
        RETROARCH_DEVICE_ARGS ?= --device 1:513 --device 2:513
    endif
endif

.PHONY: compile image rom pack clean run

pack:
	python3 "$(REPO)/tools/catalog/pack.py" genesis
	python3 "$(ROOT)/tools/pack_spark.py"
	python3 "$(ROOT)/tools/pack_pips.py"
	python3 "$(ROOT)/tools/pack_clock.py"
	python3 "$(ROOT)/tools/pack_bar_sp.py"
	python3 "$(ROOT)/tools/pack_hud_bar.py"
	python3 "$(ROOT)/tools/pack_life.py"
	python3 "$(ROOT)/tools/pack_input.py"
	python3 "$(ROOT)/tools/pack_fight.py"
	python3 "$(ROOT)/tools/pack_round.py"
	python3 "$(ROOT)/tools/pack_win.py"
	python3 "$(ROOT)/tools/pack_end.py"

compile: image
	docker run --rm --platform linux/amd64 --user $(UID):$(GID) \
		-v "$(REPO):/workdir" "$(DOCKER_IMAGE)"

image:
	docker build --platform linux/amd64 -t "$(DOCKER_IMAGE)" - < "$(ROOT)/Dockerfile.genesis"

rom: pack
	# SGDK's cached dependency files can still refer to the old source layout.
	@if [ ! -f "$(ROOT)/out/.backend-layout" ]; then rm -rf "$(ROOT)/out/src"; fi
	$(MAKE) -f "$(GDK)/makefile.gen"
	@touch "$(ROOT)/out/.backend-layout"

clean:
	rm -rf "$(ROOT)/out" "$(ROOT)/src/boot"

run:
	"$(RETROARCH)" $(if $(RETROARCH_CONFIG),--appendconfig="$(RETROARCH_CONFIG)") $(RETROARCH_DEVICE_ARGS) -L "$(CORE)" "$(ROOT)/out/rom.bin"
