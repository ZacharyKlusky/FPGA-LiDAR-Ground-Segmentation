#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

DATASET=datasets/semantickitti/dataset/sequences/00
CELL_SIZE=2.0
THRESHOLD=0.2
EXPECTED_POINTS=1235429
EXPECTED_TOTAL="TOTAL,610875,527716,61920,14928,19990,93.677,90.797,97.615,94.082,88.826,345"

versions=(v1 v2 v3)
cpu_only=false

usage() {
    echo "Usage: $0 [--quick] [--cpu-only]"
    echo
    echo "  Default     Run all three CPU and FPGA architectures"
    echo "  --quick     Run V3 only"
    echo "  --cpu-only  Skip physical FPGA execution"
    echo "  --help      Show usage instructions"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --quick) versions=(v3) ;;
        --cpu-only) cpu_only=true ;;
        --help) usage; exit 0 ;;
        *) usage; exit 1 ;;
    esac
    shift
done

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

section() {
    echo
    echo "============================================================"
    echo "$*"
    echo "============================================================"
}

require_file() {
    [[ -s "$1" ]] || fail "Missing or empty file: $1"
}

require_executable() {
    [[ -x "$1" ]] || fail "Missing executable: $1"
}

version_paths() {
    case "$1" in
        v1)
            DIR=build_u280
            KERNEL=ground_classify
            ;;
        v2)
            DIR=build_u280/v2
            KERNEL=ground_classify_v2
            ;;
        v3)
            DIR=build_u280/v3
            KERNEL=ground_classify_v3
            ;;
    esac
}

OUT=$(mktemp -d "build_u280/demo_$(date +%Y%m%d_%H%M%S)_XXXXXX")

section "FPGA-BASED LIDAR GROUND SEGMENTATION"

echo "EECE 5698 - FPGA in the Cloud"
echo "Zachary Klusky and Kevin Kuzmeski"
echo "Host: $(hostname)"
echo "Date: $(date)"
echo "Architectures: ${versions[*]}"
echo "Cell size: $CELL_SIZE m"
echo "Height threshold: $THRESHOLD m"
echo "Output directory: $OUT"

section "1. Environment and prerequisite checks"

for i in {0..9}; do
    printf -v frame '%06d' "$i"
    require_file "$DATASET/velodyne/$frame.bin"
    require_file "$DATASET/labels/$frame.label"
done

for version in "${versions[@]}"; do
    version_paths "$version"

    require_executable "build_u280/test_$version"
    require_executable "$DIR/ground_classify_real"

    if [[ "$cpu_only" == false ]]; then
        require_executable "$DIR/hw/ground_classify_real_host"
        require_file "$DIR/hw/$KERNEL.xclbin"
    fi

    echo "$version: Required files present"
done

if [[ "$cpu_only" == false ]]; then
    command -v xbutil >/dev/null || fail "xbutil not found"

    xbutil examine 2>&1 | tee "$OUT/environment.txt"

    grep -Eq 'xilinx_u280.*Yes' "$OUT/environment.txt" \
        || fail "No ready U280 device detected"
else
    echo "CPU-only mode: FPGA checks skipped"
fi

echo "PASS: Prerequisite checks"

section "2. Synthetic correctness tests"

for version in "${versions[@]}"; do
    echo
    echo "--- $version synthetic tests ---"

    "build_u280/test_$version" \
        2>&1 | tee "$OUT/${version}_synthetic.txt"
done

echo "PASS: Synthetic test executables completed"

validate_total() {
    local logfile="$1"
    local actual

    actual=$(grep '^TOTAL,' "$logfile" | cut -d, -f1-12)

    [[ "$actual" == "$EXPECTED_TOTAL" ]] \
        || fail "Classification totals differ: $logfile"

    echo "PASS: Classification metrics match recorded benchmark"
}

section "3. CPU evaluation"

for version in "${versions[@]}"; do
    version_paths "$version"

    echo
    echo "--- $version CPU evaluation ---"

    "$DIR/ground_classify_real" \
        "$DATASET" "$CELL_SIZE" "$THRESHOLD" \
        2>&1 | tee "$OUT/${version}_cpu.txt"

    validate_total "$OUT/${version}_cpu.txt"
done

section "4. Physical FPGA evaluation"

if [[ "$cpu_only" == false ]]; then
    for version in "${versions[@]}"; do
        version_paths "$version"

        echo
        echo "--- $version FPGA evaluation ---"

        "$DIR/hw/ground_classify_real_host" \
            "$DIR/hw/$KERNEL.xclbin" \
            "$DATASET" "$CELL_SIZE" "$THRESHOLD" \
            2>&1 | tee "$OUT/${version}_fpga.txt"

        validate_total "$OUT/${version}_fpga.txt"

        grep -Fxq "Tested points: $EXPECTED_POINTS" \
            "$OUT/${version}_fpga.txt" \
            || fail "Unexpected FPGA point count"

        grep -Fxq "CPU/FPGA mismatches: 0" \
            "$OUT/${version}_fpga.txt" \
            || fail "FPGA prediction mismatch"

        grep -Fxq "PASS: All CPU/FPGA predictions match" \
            "$OUT/${version}_fpga.txt" \
            || fail "FPGA validation did not pass"

        echo "PASS: $version physical FPGA validation"
    done
else
    echo "Skipped in CPU-only mode"
fi

section "5. Live demonstration results"

python3 - "$OUT" "${versions[@]}" <<'PY'
import csv
import sys
from pathlib import Path

root = Path(sys.argv[1])
versions = sys.argv[2:]

def totals(path):
    with path.open() as f:
        for line in f:
            if line.startswith("TOTAL,"):
                return next(csv.reader([line]))
    raise RuntimeError(f"Missing TOTAL row: {path}")

def metric(path, name):
    with path.open() as f:
        for line in f:
            if line.startswith(name + ":"):
                return float(line.split(":", 1)[1].strip())
    raise RuntimeError(f"Missing {name}: {path}")

print("Fresh single-run measurements; times in milliseconds.")
print("These are not the recorded five-run benchmark medians.")
print()

print(f"{'Version':<9}{'Accuracy':>11}{'F1':>10}"
      f"{'CPU kernel':>13}{'CPU app':>12}"
      f"{'FPGA launch':>14}{'FPGA offload':>15}"
      f"{'FPGA app':>12}")

results = {}

for version in versions:
    cpu = totals(root / f"{version}_cpu.txt")
    fpga_path = root / f"{version}_fpga.txt"

    cpu_kernel = float(cpu[12])
    cpu_app = float(cpu[13])

    results[version] = {
        "cpu_kernel": cpu_kernel,
        "cpu_app": cpu_app
    }

    row = (f"{version:<9}{cpu[6]+'%':>11}"
           f"{cpu[9]+'%':>10}"
           f"{cpu_kernel:>13.3f}{cpu_app:>12.3f}")

    if fpga_path.exists():
        fpga = totals(fpga_path)
        launch = metric(fpga_path, "FPGA launch + execution (ms)")
        offload = metric(fpga_path, "Total FPGA offload (ms)")
        app = float(fpga[13])

        results[version].update(
            launch=launch, offload=offload, fpga_app=app
        )

        row += f"{launch:>14.3f}{offload:>15.3f}{app:>12.3f}"
    else:
        row += f"{'N/A':>14}{'N/A':>15}{'N/A':>12}"

    print(row)

if "v1" in results and "v3" in results:
    a, b = results["v1"], results["v3"]

    print()
    print("Live V1-to-V3 architectural speedups:")

    for key, label in [
        ("cpu_kernel", "CPU classification"),
        ("cpu_app", "CPU application"),
        ("launch", "FPGA launch + execution"),
        ("offload", "FPGA offload"),
        ("fpga_app", "FPGA application"),
    ]:
        if key in a and key in b and b[key] > 0:
            print(f"  {label}: {a[key]/b[key]:.2f}x")

print()
print("Recorded five-run median benchmark results:")
print("  V1-to-V3 FPGA launch + execution: 20.11x")
print("  V1-to-V3 FPGA offload: 12.25x")
print("  V1-to-V3 FPGA application: 4.35x")
print("  V1-to-V3 CPU classification: 8.23x")
print("  Optimized CPU remains faster for this workload.")
PY

section "6. Visualization and documentation"

echo "Representative ground removal:"
echo "  docs/figures/frame_000004_ground_removal.png"
echo
echo "Classification and error comparison:"
echo "  docs/figures/frame_000004_comparison.png"
echo
echo "3D perspective:"
echo "  docs/figures/frame_000004_perspective.png"
echo
echo "Figures show V3 CPU predictions."
echo "Prior physical FPGA validation matched the CPU references (V2 reference for V3)."
echo
echo "Additional documentation:"
echo "  docs/VISUALIZATION.md"
echo "  docs/RESULTS.md"
echo "  docs/REPRODUCIBILITY.md"

section "DEMONSTRATION COMPLETED SUCCESSFULLY"

echo "All selected classification evaluations passed."

if [[ "$cpu_only" == false ]]; then
    echo "All selected FPGA evaluations matched their CPU references."
fi

echo "Logs saved to: $OUT"
echo "No hardware bitstreams were rebuilt or overwritten."
