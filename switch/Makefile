ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(ROOT)/..)
DOCKER_IMAGE ?= hamoopi-switch
CMAKE_BUILD_TYPE ?= Release
JOBS ?=

.PHONY: compile image nro

compile: image
	docker run --rm -v "$(REPO):/src" \
		-e CMAKE_BUILD_TYPE="$(CMAKE_BUILD_TYPE)" -e JOBS="$(JOBS)" "$(DOCKER_IMAGE)"

image:
	docker build -t "$(DOCKER_IMAGE)" - < "$(ROOT)/Dockerfile.switch"

nro:
	cd "$(REPO)" && cmake -B build-switch -G "Unix Makefiles" \
		-DCMAKE_BUILD_TYPE="$(CMAKE_BUILD_TYPE)" -DNINTENDO_SWITCH=ON \
		-DCMAKE_TOOLCHAIN_FILE=cmake/DevkitA64Libnx.cmake
	cd "$(REPO)" && cmake --build build-switch --parallel $(JOBS)
	test -s "$(REPO)/build-switch/HAMOOPI.nro"
