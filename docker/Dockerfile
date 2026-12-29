# Helm & Ito's build environment: fm1-base at a pinned commit, plus the tools its own toolchain.lock pins by hash.
# Nothing here touches the Windows installation; "docker rmi fm1-dev" removes it all.
FROM python:3.12-bookworm
RUN pip install --no-cache-dir --only-binary=:all: pillow==13.0.0
WORKDIR /work
RUN git clone -q https://github.com/charlesvestal/fm1-base \
 && cd fm1-base && git -c advice.detachedHead=false checkout -q 7bc43d485ee4bc3e2735f05beab88d5e897e4940 \
 && git submodule update -q --init
WORKDIR /work/fm1-base
RUN sh tools/setup_toolchain.sh --only jieli,ac79-sdk
RUN sh tools/setup_toolchain.sh --only zig,fm1-reader
