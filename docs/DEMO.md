# Live Project Demonstration

## Purpose

The unified demonstration executes the existing LiDAR ground
classification implementations and verifies their results.

No hardware synthesis, compilation or linking is performed.

## Prerequisites

Follow REPRODUCIBILITY.md to obtain the dataset and build the
standalone synthetic tests, CPU evaluators, XRT hosts and bitstreams.

Physical FPGA modes require a ready Alveo U280 and compatible XRT.

Python 3 is required for the results summary. No external Python
packages are required by the demonstration script.

## Execution

From the repository root:

    ./scripts/demo.sh

Alternative modes:

    ./scripts/demo.sh --quick
    ./scripts/demo.sh --cpu-only
    ./scripts/demo.sh --quick --cpu-only
    ./scripts/demo.sh --help

Quick mode selects V3 only. CPU-only mode skips FPGA execution.

To measure complete wall-clock duration:

    time ./scripts/demo.sh

## Demonstration Sequence

1. Check required files and hardware availability.
2. Execute synthetic correctness tests.
3. Evaluate CPU classifiers on ten SemanticKITTI scans.
4. Evaluate physical FPGA classifiers.
5. Verify classification totals and CPU-reference agreement.
6. Summarize live performance and recorded benchmark speedups.
7. Identify representative visualization figures.

## Expected Classification Results

Each real-world evaluation processes 1,235,429 points
across 345 batches.

- Accuracy: 93.677%
- Ground F1 score: 94.082%
- CPU-reference / FPGA mismatches: 0

V1 and V2 FPGA hosts use their corresponding CPU implementations
as references. The V3 FPGA host uses the V2 CPU implementation
as its reference.

## Recorded Demonstration Tests

Executed December 9, 2026, on OCT physical U280 host pc155,
using XRT 2.16.204.

| Test | Result | Wall-clock duration |
|---|---|---:|
| Bash syntax validation | PASS | - |
| Help interface | PASS | - |
| Quick CPU-only mode | PASS | - |
| Quick physical FPGA mode | PASS | 4.509 s |
| Complete demonstration | PASS | 13.903 s |

The complete demonstration performed six real-world evaluations
and processed 7,412,574 point classifications across CPU and FPGA.

All three physical FPGA evaluations matched their CPU references.

Recorded complete demonstration logs are available in:

    benchmark_results/demo/

New demonstration logs are written to unique directories under:

    build_u280/demo_*/

## Timing Interpretation

Live demonstration measurements are single-run observations
without dedicated warm-up runs.

The recorded five-run benchmark medians in RESULTS.md remain
the primary performance results.

FPGA launch and execution measurements include XRT overhead.
Application processing excludes initial device programming,
dataset loading and measured CPU-reference validation overhead.

The complete demonstration wall-clock duration includes setup,
programming, evaluation, validation and output generation.

## Visualization

Open the selected figures before the presentation:

- figures/frame_000004_ground_removal.png
- figures/frame_000004_comparison.png
- figures/frame_000004_perspective.png

These figures show V3 CPU predictions. See VISUALIZATION.md
for the prediction export and plotting workflow.

The demonstration references existing figures rather than
regenerating them or opening a graphical viewer.

## Hardware Safety

The demonstration loads existing bitstreams onto the FPGA.
It does not rebuild, delete or overwrite bitstream files.

If a prerequisite or validation check fails, the demonstration
terminates rather than reporting successful completion.
