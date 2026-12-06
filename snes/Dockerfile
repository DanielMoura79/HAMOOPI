FROM debian:bookworm-slim AS sdk

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake git \
    && rm -rf /var/lib/apt/lists/*

ENV PVSNESLIB_HOME=/opt/pvsneslib
WORKDIR /opt/pvsneslib
RUN git init . \
    && git remote add origin https://github.com/alekmaul/pvsneslib.git \
    && git fetch --depth 1 origin 55a2ca825de361cbbc2c949c38329da7053fcba9 \
    && git checkout --detach FETCH_HEAD \
    && git submodule update --init --depth 1 \
    && make compiler tools \
    && make -C pvsneslib lib include/snes/libversion.h \
    && make -C pvsneslib HIROM=0 FASTROM=1 build

FROM debian:trixie-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    make python3 python3-pil \
    && rm -rf /var/lib/apt/lists/*

ENV PVSNESLIB_HOME=/opt/pvsneslib
COPY --from=sdk /opt/pvsneslib/devkitsnes/ /opt/pvsneslib/devkitsnes/
COPY --from=sdk /opt/pvsneslib/pvsneslib/include/ /opt/pvsneslib/pvsneslib/include/
COPY --from=sdk /opt/pvsneslib/pvsneslib/lib/LoROM_FastROM/ /opt/pvsneslib/pvsneslib/lib/LoROM_FastROM/
