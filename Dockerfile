# build dependencies only, use with: docker build --target toolchain .
FROM ubuntu:jammy AS toolchain

RUN apt-get update && apt-get install -y \
    g++ \
    gdb \
    python3 \
    cmake \
    flex \
    bison \
    && rm -rf /var/lib/apt/lists/*


FROM toolchain AS builder

WORKDIR /doxygen
COPY . .

RUN mkdir build \
    && cd build \
    && cmake -G "Unix Makefiles" .. \
    && make -j"$(nproc)" \
    && make install


FROM ubuntu:jammy
RUN apt-get update && apt-get install --no-install-recommends -y \
    graphviz \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /doxygen/build/bin/doxygen /usr/local/bin/
WORKDIR /doxygen
ENTRYPOINT ["doxygen"]
