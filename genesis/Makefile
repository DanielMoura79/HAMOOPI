SGDK_VERSION := 2.11
UID := $(shell id -u)
GID := $(shell id -g)
DOCKER_IMAGE := registry.gitlab.com/doragasu/docker-sgdk:v$(SGDK_VERSION)
ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))

.PHONY: compile pack clean

pack:
	python3 "$(ROOT)/tools/pack_state.py" RyuSSF2T 100 101 300 310 320 410 420 603 604 605 606

compile: pack
	docker run --rm --user $(UID):$(GID) -v "$(ROOT)":/workdir -w /workdir $(DOCKER_IMAGE)

clean:
	rm -rf "$(ROOT)/out" "$(ROOT)/src/boot"
