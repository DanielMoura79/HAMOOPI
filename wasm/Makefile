ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(ROOT)/..)
DOCKER_IMAGE ?= hamoopi-wasm
CMAKE_BUILD_TYPE ?= Release
JOBS ?=

.PHONY: compile image wasm

compile: image
	docker run --rm -v "$(REPO):/src" \
		-e CMAKE_BUILD_TYPE="$(CMAKE_BUILD_TYPE)" -e JOBS="$(JOBS)" "$(DOCKER_IMAGE)"

image:
	docker build -t "$(DOCKER_IMAGE)" - < "$(ROOT)/Dockerfile.wasm"

wasm:
	cd "$(REPO)" && emcmake cmake -B build-wasm -G "Unix Makefiles" \
		-DCMAKE_BUILD_TYPE="$(CMAKE_BUILD_TYPE)"
	cd "$(REPO)" && cmake --build build-wasm --parallel $(JOBS)
	test -s "$(REPO)/build-wasm/HAMOOPI.html"
	test -s "$(REPO)/build-wasm/HAMOOPI.js"
	test -s "$(REPO)/build-wasm/HAMOOPI.wasm"
	test -s "$(REPO)/build-wasm/HAMOOPI.data"
