# syntax=docker/dockerfile:1

########################################
# Stage 1: build D++ and the bot
########################################
FROM debian:bookworm-slim AS builder

ARG DPP_VERSION=v10.1.5

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        git \
        ca-certificates \
        pkg-config \
        libssl-dev \
        zlib1g-dev \
        libopus-dev \
        libsodium-dev \
    && rm -rf /var/lib/apt/lists/*

# Build and install D++ from source.
RUN git clone --depth 1 --branch "${DPP_VERSION}" https://github.com/brainboxdotcc/DPP.git /tmp/DPP \
    && cmake -S /tmp/DPP -B /tmp/DPP/build \
        -DCMAKE_BUILD_TYPE=Release \
        -DDPP_BUILD_TEST=OFF \
        -DCMAKE_INSTALL_PREFIX=/usr \
        -DCMAKE_INSTALL_LIBDIR=lib \
    && cmake --build /tmp/DPP/build -j"$(nproc)" \
    && cmake --install /tmp/DPP/build \
    && ldconfig \
    && rm -rf /tmp/DPP

# Build DraculaBot.
WORKDIR /app
COPY CMakeLists.txt ./
COPY cmake ./cmake
COPY src ./src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

########################################
# Stage 2: runtime
########################################
FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        libssl3 \
        zlib1g \
        libopus0 \
        libsodium23 \
    && rm -rf /var/lib/apt/lists/*

# D++ shared library and the compiled bot.
COPY --from=builder /usr/lib/libdpp.so* /usr/lib/
COPY --from=builder /app/build/Dracula /usr/local/bin/Dracula
RUN ldconfig

# Run as a non-root user.
RUN useradd --system --no-create-home dracula
USER dracula

ENTRYPOINT ["Dracula"]
