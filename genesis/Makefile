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
	python3 "$(ROOT)/tools/pack_state.py" RyuSSF2T 100 101 102 103 104 105 106 151 152 154 155 156 200 201 202 203 204 205 206 300 301 302 303 304 305 306 310 320 321 322 323 324 325 326 410 420 501 502 503 504 505 506 507 511 512 513 550 551 552 570 601 602 603 604 605 606 607 608 611 616 700 710 720 own:701
	python3 "$(ROOT)/tools/pack_stage.py"
	python3 "$(ROOT)/tools/pack_spark.py"
	python3 "$(ROOT)/tools/pack_shadow.py" RyuSSF2T 100 101 102 103 104 105 106 151 152 154 155 156 200 201 202 203 204 205 206 300 301 302 303 304 305 306 310 320 321 322 323 324 325 326 410 420 501 502 503 504 505 506 507 511 512 513 550 551 552 570 601 602 603 604 605 606 607 608 611 616 700 710 720 701
	python3 "$(ROOT)/tools/pack_portrait.py"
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
	python3 "$(ROOT)/tools/pack_select.py"
	python3 "$(ROOT)/tools/pack_state.py" --stem tpl CharTemplate 100 101 102 103 104 105 106 151 152 154 155 156 200 201 202 203 204 205 206 300 301 302 303 304 305 306 310 320 321 322 323 324 325 326 410 420 501 502 503 504 505 506 507 511 512 513 550 551 552 570 601 602 603 604 605 606 607 608 611 616 700 710 720
	python3 "$(ROOT)/tools/pack_shadow.py" --stem tpl CharTemplate 100 101 102 103 104 105 106 151 152 154 155 156 200 201 202 203 204 205 206 300 301 302 303 304 305 306 310 320 321 322 323 324 325 326 410 420 501 502 503 504 505 506 507 511 512 513 550 551 552 570 601 602 603 604 605 606 607 608 611 616 700 710 720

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
