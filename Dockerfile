# dependencies for building, debugging and testing, use with: docker build --target toolchain .
FROM ubuntu:jammy AS toolchain

RUN apt-get update && apt-get install -y \
    g++ \
    gdb \
    python3 \
    cmake \
    flex \
    bison \
    && apt-get install --no-install-recommends -y \
    libxml2-utils \
    texlive-base \
    && rm -rf /var/lib/apt/lists/*


FROM toolchain AS builder

WORKDIR /build
# LTO is set explicitly, as otherwise it gets enabled when cmake is rerun in the cached directory
RUN --mount=type=bind,target=/doxygen \
    --mount=type=cache,id=doxygen-build,target=/build,sharing=locked \
    cmake -G "Unix Makefiles" -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF /doxygen \
    && make -j"$(nproc)" \
    && make install


FROM ubuntu:jammy
RUN apt-get update && apt-get install --no-install-recommends -y \
    graphviz \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /usr/local/bin/doxygen /usr/local/bin/
WORKDIR /doxygen
ENTRYPOINT ["doxygen"]
