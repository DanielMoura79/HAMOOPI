SGDK_VERSION := 2.11
UID := $(shell id -u)
GID := $(shell id -g)
DOCKER_IMAGE := registry.gitlab.com/doragasu/docker-sgdk:v$(SGDK_VERSION)
ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
REPO := $(patsubst %/,%,$(dir $(ROOT)))
UNAME_S := $(shell uname -s)
RETROARCH ?= $(shell which retroarch 2>/dev/null)
CORE := blastem

ifeq ($(UNAME_S),Darwin)
    RETROARCH := /Applications/RetroArch.app/Contents/MacOS/RetroArch
	CORE := genesis_plus_gx
endif

.PHONY: compile pack clean

pack:
	python3 "$(ROOT)/tools/pack_state.py" RyuSSF2T 100 101 200 201 300 310 320 410 420 501 504 507 550 551 552 570 601 602 603 604 605 606 607 608
	python3 "$(ROOT)/tools/pack_stage.py"

compile: pack
	docker run --rm --user $(UID):$(GID) -v "$(REPO)":/workdir -w /workdir/genesis $(DOCKER_IMAGE)

clean:
	rm -rf "$(ROOT)/out" "$(ROOT)/src/boot"

run:
	"${RETROARCH}" -L "${CORE}" out/rom.bin
