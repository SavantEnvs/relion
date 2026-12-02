# syntax=docker/dockerfile:1.7
# Commit image for relion (cryo-EM suite): builds relion_lib with ASan+UBSan and links the
# libFuzzer harnesses in mayhem/harnesses against it; also builds the upstream catch2 test and a
# known-answer oracle (mayhem/tests) against a normal-flags relion_lib for mayhem/test.sh.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# relion's CMake requires MPI (and compiles everything through mpicxx), OpenMP, FFTW and libtiff.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        libfftw3-dev libtiff-dev libpng-dev libjpeg-dev zlib1g-dev \
        libopenmpi-dev openmpi-bin libomp-19-dev \
 && rm -rf /var/lib/apt/lists/*

# CMake FetchContent downloads Random123 v1.14.0 (CMakeLists.txt); pre-fetch it, pinned by sha256,
# so build.sh points FETCHCONTENT_SOURCE_DIR_RANDOM123 at it and configures offline.
ARG R123_VER=1.14.0
ARG R123_SHA256=65583398d24067bf8c3d9541d625866540cc94a6cf1a4c8ef8fe31b7cf0e04a4
RUN d=/opt/toolchains/deps/random123-${R123_VER} && mkdir -p "$d" \
 && curl -fsSL -o /tmp/r123.zip https://github.com/DEShawResearch/random123/archive/refs/tags/v${R123_VER}.zip \
 && echo "${R123_SHA256}  /tmp/r123.zip" | sha256sum -c - \
 && unzip -q /tmp/r123.zip -d /tmp/r123 && mv /tmp/r123/random123-${R123_VER} "$d/src" \
 && rm -rf /tmp/r123 /tmp/r123.zip && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
