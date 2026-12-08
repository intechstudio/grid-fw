FROM debian:trixie

RUN apt-get update

# Dependencies of esp-idf
RUN apt -y install git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0

# Clone esp-idf
RUN git clone -b v6.0-rc1 --recursive https://github.com/espressif/esp-idf.git

# Install tools used by esp-idf for esp32s3
WORKDIR /esp-idf
RUN ./install.sh esp32s3 > install-sh.log 2>&1
WORKDIR /

ENV IDF_PATH=/esp-idf
ENTRYPOINT ["/esp-idf/tools/docker/entrypoint.sh"]

# Install pico sdk and build dependencies
RUN apt-get update && \
    apt-get install -y git python3 python3-pip cmake gcc-arm-none-eabi libnewlib-arm-none-eabi gdb-multiarch build-essential xxd

# Clone pico sdk
RUN mkdir -p pico && \
    cd pico && \
    git clone https://github.com/raspberrypi/pico-sdk.git --branch 2.3.1 && \
    cd pico-sdk/ && \
    git submodule update --init

WORKDIR /

ENV PICO_SDK_PATH=/pico/pico-sdk

# Install picotool
RUN apt-get install -y libusb-1.0-0-dev
RUN git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/picotool.git
RUN mkdir -p picotool/build
WORKDIR /picotool
RUN cmake . -B build
WORKDIR /picotool/build
RUN make && cmake --install .

WORKDIR /

# Install the Raspberry Pi OpenOCD fork for RP2350 SWD flash/debug.
# Built into its own prefix (/opt/openocd-rp2350) so it does NOT shadow the
# Espressif OpenOCD that esp-idf puts on PATH as `openocd` for ESP32 targets.
# The two installs are independent. Exposed as `openocd-rp2350`; the rp2350_*.sh
# scripts clear OPENOCD_SCRIPTS so the fork uses its own bundled scripts.
# `--disable-werror` is required (newer GCC errors on a warning in the angie driver).
RUN apt-get update && \
    apt-get install -y autoconf automake libtool pkg-config texinfo libhidapi-dev libusb-1.0-0-dev
RUN git clone https://github.com/raspberrypi/openocd.git --branch sdk-2.0.0 --depth 1 /openocd-rp2350 && \
    cd /openocd-rp2350 && \
    ./bootstrap && \
    ./configure --prefix=/opt/openocd-rp2350 --enable-cmsis-dap --enable-picoprobe --disable-werror && \
    make -j"$(nproc)" && \
    make install
RUN ln -sf /opt/openocd-rp2350/bin/openocd /usr/local/bin/openocd-rp2350

RUN apt-get update && \
    apt-get install -y socat

# Install pre-commit from pip
RUN python3 -m pip install --break-system-packages pre-commit
RUN pre-commit --version

# Install Pillow, used by image_build.sh to generate the embedded test images
RUN python3 -m pip install --break-system-packages Pillow

# Copy pre-commit hooks and create a git directory,
# to allow missing environments of hooks to be installed
COPY ./.pre-commit-config.yaml /
RUN git init
RUN pre-commit install-hooks

# Add /project as a safe git repository
RUN git config --global --add safe.directory /project

# Patch FreeRTOSConfig.h
COPY ./patch_esp_trace_include.sh /
RUN ./patch_esp_trace_include.sh

# Patch spi_flash_hpm_enable.c
COPY ./patch_esp_spi_flash_hpm.sh /
RUN ./patch_esp_spi_flash_hpm.sh

# Install emscripten sdk
RUN git clone --depth 1 https://github.com/emscripten-core/emsdk.git
RUN cd emsdk && ./emsdk install latest && ./emsdk activate latest

ENV EMSDK=/emsdk EM_CONFIG=/emsdk/.emscripten EMSDK_NODE=/emsdk/node/14.18.2_64bit/bin/node
ENV PATH=/emsdk:/emsdk/upstream/emscripten:/emsdk/upstream/bin:/emsdk/node/14.18.2_64bit/bin:$PATH

CMD ["bash"]
