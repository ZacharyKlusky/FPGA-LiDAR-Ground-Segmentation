#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

PLATFORM=xilinx_u280_gen3x16_xdma_1_202211_1

case "${1:-}" in
    v1)
        KERNEL=ground_classify
        DIR=build_u280/hw
        ;;
    v2)
        KERNEL=ground_classify_v2
        DIR=build_u280/v2/hw
        ;;
    v3)
        KERNEL=ground_classify_v3
        DIR=build_u280/v3/hw
        ;;
    *)
        echo "Usage: $0 {v1|v2|v3}"
        exit 1
        ;;
esac

if [[ -d "$DIR" ]] && [[ -n "$(ls -A "$DIR")" ]]; then
    echo "ERROR: Build directory is not empty: $DIR"
    echo "Preserve existing artifacts before rebuilding."
    exit 1
fi

mkdir -p "$DIR"

echo "Compiling $KERNEL..."

v++ -c -t hw \
    --platform "$PLATFORM" \
    -k "$KERNEL" \
    --hls.clock "200000000:$KERNEL" \
    --temp_dir "$DIR/compile_tmp" \
    --report_dir "$DIR/compile_reports" \
    -o "$DIR/$KERNEL.xo" \
    "test/src/$KERNEL.cpp" \
    2>&1 | tee "$DIR/compile.log"

echo "Linking $KERNEL..."

v++ -l -t hw \
    --platform "$PLATFORM" \
    --kernel_frequency 200 \
    --temp_dir "$DIR/link_tmp" \
    --report_dir "$DIR/link_reports" \
    -o "$DIR/$KERNEL.xclbin" \
    "$DIR/$KERNEL.xo" \
    2>&1 | tee "$DIR/link.log"

echo "Hardware build completed."
echo "Bitstream: $DIR/$KERNEL.xclbin"
