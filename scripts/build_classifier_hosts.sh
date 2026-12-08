#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

case "${1:-}" in
    v1)
        KERNEL=ground_classify
        REFERENCE=ground_classify
        DIR=build_u280
        ;;
    v2)
        KERNEL=ground_classify_v2
        REFERENCE=ground_classify_v2
        DIR=build_u280/v2
        ;;
    v3)
        KERNEL=ground_classify_v3
        REFERENCE=ground_classify_v2
        DIR=build_u280/v3
        ;;
    *)
        echo "Usage: $0 {v1|v2|v3}"
        exit 1
        ;;
esac

mkdir -p "$DIR/hw"

FLAGS=(
    -std=c++17
    -O2
    -Wall
    -Wextra
    -Wno-unknown-pragmas
    -Wno-unused-label
)

XRT_FLAGS=(
    -I/opt/xilinx/xrt/include
    -L/opt/xilinx/xrt/lib
    -Wl,-rpath,/opt/xilinx/xrt/lib
    -lxrt_coreutil
    -pthread
)

echo "Building standalone CPU evaluator..."

g++ "${FLAGS[@]}" \
    "test/src/$KERNEL.cpp" \
    "test/testbench/${KERNEL}_real.cpp" \
    -o "$DIR/ground_classify_real"

echo "Building XRT host..."

g++ "${FLAGS[@]}" \
    "host/${KERNEL}_real_host.cpp" \
    "test/src/$REFERENCE.cpp" \
    "${XRT_FLAGS[@]}" \
    -o "$DIR/hw/ground_classify_real_host"

if [[ "$1" == "v1" ]]; then
    echo "Building V1 synthetic XRT host..."

    g++ "${FLAGS[@]}" \
        host/ground_classify_host.cpp \
        "${XRT_FLAGS[@]}" \
        -o "$DIR/hw/ground_classify_host"
fi

echo "Host compilation completed."
