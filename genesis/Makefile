SGDK_VERSION := 2.11
UID := $(shell id -u)
GID := $(shell id -g)
DOCKER_IMAGE := registry.gitlab.com/doragasu/docker-sgdk:v$(SGDK_VERSION)
ROOT := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))

.PHONY: compile clean

compile:
	docker run --rm --user $(UID):$(GID) -v "$(ROOT)":/workdir -w /workdir $(DOCKER_IMAGE)

clean:
	rm -rf "$(ROOT)/out" "$(ROOT)/src/boot"
