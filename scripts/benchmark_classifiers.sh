#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

MODE="${1:-}"
RUNS="${2:-5}"

DATASET=datasets/semantickitti/dataset/sequences/00
CELL_SIZE=2.0
THRESHOLD=0.2

if [[ "$MODE" != "cpu" && "$MODE" != "fpga" ]]; then
    echo "Usage: $0 {cpu|fpga} [runs]"
    exit 1
fi

if [[ ! "$RUNS" =~ ^[1-9][0-9]*$ ]]; then
    echo "ERROR: Runs must be a positive integer."
    exit 1
fi

OUT="results/benchmarks/${MODE}_$(date +%Y%m%d_%H%M%S)"
mkdir -p "$OUT"

run_version() {
    local version="$1"
    local run="$2"
    local dir kernel

    case "$version" in
        v1)
            dir=build_u280
            kernel=ground_classify
            ;;
        v2)
            dir=build_u280/v2
            kernel=ground_classify_v2
            ;;
        v3)
            dir=build_u280/v3
            kernel=ground_classify_v3
            ;;
    esac

    echo "===== $MODE | $version | Run $run ====="

    if [[ "$MODE" == "cpu" ]]; then
        "$dir/ground_classify_real" \
            "$DATASET" "$CELL_SIZE" "$THRESHOLD" \
            2>&1 | tee "$OUT/${version}_${run}.txt"
    else
        "$dir/hw/ground_classify_real_host" \
            "$dir/hw/$kernel.xclbin" \
            "$DATASET" "$CELL_SIZE" "$THRESHOLD" \
            2>&1 | tee "$OUT/${version}_${run}.txt"
    fi
}

echo "Host: $(hostname)" | tee "$OUT/environment.txt"
date | tee -a "$OUT/environment.txt"
uname -a >> "$OUT/environment.txt"
lscpu >> "$OUT/environment.txt"

versions=(v1 v2 v3)

echo "===== Warm-up runs ====="

for version in "${versions[@]}"; do
    run_version "$version" warmup
done

for ((r=1; r<=RUNS; r++)); do
    for ((i=0; i<3; i++)); do
        index=$(( (i+r-1)%3 ))
        run_version "${versions[$index]}" "$r"
    done
done

echo "Benchmarking completed."
echo "Results: $OUT"
