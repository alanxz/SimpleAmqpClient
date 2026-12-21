# Ubuntu 24.04 LTS (ships CMake >= 3.25 and clang-*-20 packages)
ARG VARIANT=ubuntu24.04
FROM mcr.microsoft.com/devcontainers/cpp:${VARIANT}

RUN apt-get update && export DEBIAN_FRONTEND=noninteractive \
    && apt-get -y install --no-install-recommends \
      clang-format-20 \
      clang-tidy-20 \
      clangd-20 \
      doxygen \
      graphviz \
      libboost-chrono-dev \
      libboost-dev \
      libgtest-dev \
      librabbitmq-dev \
      libssl-dev \
      ninja-build \
      pkg-config \
      rabbitmq-server \
    && rm -rf /var/lib/apt/lists/*
