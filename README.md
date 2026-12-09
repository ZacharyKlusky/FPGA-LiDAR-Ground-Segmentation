# FPGA-Based LiDAR Ground Segmentation

**Course:** EECE 5698 - FPGA in the Cloud
**Team:** Zachary Klusky and Kevin Kuzmeski
**Platform:** AMD Alveo U280
**Toolchain:** Vitis, Vivado and Vitis HLS 2023.2
**Last updated:** December 9, 2026

## Project Overview

This project investigates FPGA acceleration of LiDAR ground segmentation
using a minimum-height XY-grid classification algorithm.

The project progresses from an initial 3D voxel-grouping implementation
to three ground-classification architectures. Each classifier has been
evaluated through software testing, HLS synthesis, RTL co-simulation
and physical FPGA execution.

The classifier is a custom simplified implementation, not a complete
implementation of GSeg3D, LineFit or RANSAC.

## Project Status

All three classifier architectures have successfully completed:

- C++ correctness testing
- HLS synthesis
- RTL co-simulation
- Hardware compilation and linking
- Routed timing closure at 200 MHz
- Physical FPGA validation
- Repeated CPU and FPGA benchmarking

## Architecture Evolution

| Version | Architecture |
|---|---|
| V1 | Sequential XY-grid cell lookup and minimum-height classification |
| V2 | Host-generated dense cell IDs and direct-index minimum-height storage |
| V3 | Contiguous-cell processing, local buffering and II=1 loop pipelining |

All three architectures implement the same classification rule and
support up to 4,096 points per invocation.

The host groups complete spatial cells into batches to preserve
minimum-height calculations across kernel invocations.

## Classification Results

The evaluation uses ten consecutive SemanticKITTI scans containing
1,235,429 points, processed in 345 batches.

The selected parameters are a 2.0 m cell size and a 0.2 m height threshold.

| Metric | Result |
|---|---:|
| Accuracy | 93.677% |
| Ground precision | 90.797% |
| Ground recall | 97.615% |
| Ground F1 score | 94.082% |
| Ground IoU | 88.826% |
| CPU/FPGA mismatches | 0 |

All architectures produced identical aggregate classification metrics.
Every measured FPGA run matched its CPU reference.

## Visual Results

![LiDAR ground removal](docs/figures/frame_000004_ground_removal.png)

Representative V3 CPU segmentation of SemanticKITTI frame 000004.
Physical FPGA validation produced zero mismatches against the CPU references.

See [visualization results and reproduction instructions](docs/VISUALIZATION.md)
for classification comparisons, spatial error analysis and additional frames.

## Performance Results

Times are milliseconds for all ten scans, reported as the median
of five measured runs per architecture.

| Metric | V1 | V2 | V3 |
|---|---:|---:|---:|
| CPU classification | 18.702 | 3.596 | 2.273 |
| CPU application | 61.848 | 43.756 | 41.807 |
| FPGA launch + execution | 466.379 | 35.876 | 23.192 |
| FPGA offload | 491.889 | 53.382 | 40.148 |
| FPGA application | 613.418 | 159.382 | 141.025 |

Relative to V1, V3 achieves:

- 20.11x FPGA launch and execution speedup.
- 12.25x FPGA offload speedup.
- 4.35x FPGA application speedup.
- 8.23x CPU classification speedup.
- No degradation in measured classification accuracy.

The optimized CPU remains faster than the FPGA implementation
for the evaluated workload.

Launch and execution timing includes XRT runtime overhead.
Application processing excludes dataset loading and initial FPGA
programming. CPU-reference validation overhead is excluded from
reported FPGA processing times.

## Live Demonstration

On a configured physical U280 host with the dataset, executables
and existing bitstreams available, run:

    ./scripts/demo.sh

The demonstration runs synthetic correctness tests, CPU evaluation,
physical FPGA evaluation, classification validation and a performance
summary for all three architectures.

Alternative modes:

    ./scripts/demo.sh --quick
    ./scripts/demo.sh --cpu-only
    ./scripts/demo.sh --quick --cpu-only

The complete demonstration was execution-tested on December 9, 2026,
and completed in 13.903 seconds on pc155. The quick physical V3
demonstration completed in 4.509 seconds.

See [demonstration instructions](docs/DEMO.md) for prerequisites
and interpretation of the output.

## Documentation

- [Architecture and implementation](docs/ARCHITECTURE.md)
- [Experimental results and analysis](docs/RESULTS.md)
- [Visualization results and workflow](docs/VISUALIZATION.md)
- [Build and execution instructions](docs/REPRODUCIBILITY.md)
- [Presentation and report guide](docs/PRESENTATION_GUIDE.md)
- [References and attribution](docs/REFERENCES.md)
- [Historical Project Update 2](docs/archive/PROJECT_UPDATE_2.md)
- [Raw experimental evidence](benchmark_results/)

## Repository Layout

| Path | Purpose |
|---|---|
| ground_segmentation/ | External DFKI-RIC reference implementation |
| test/src/ground_accel.cpp | Original voxel-grouping kernel |
| test/src/ground_classify.cpp | V1 classifier |
| test/src/ground_classify_v2.cpp | V2 classifier |
| test/src/ground_classify_v3.cpp | V3 classifier |
| test/testbench/ | Correctness tests and evaluation programs |
| host/ | XRT host implementations |
| scripts/ | Build, co-simulation and benchmarking scripts |
| docs/ | Technical documentation |
| benchmark_results/ | Recorded experimental evidence |

Generated bitstreams, datasets and large build artifacts are excluded
from Git. See the reproducibility guide for regeneration instructions.

## Limitations

- Minimum-height classification assumes a representative ground return
  exists within each cell.
- Obstacle-only cells can produce false ground predictions.
- Parameters were selected and evaluated using the same ten scans.
- Independent dataset validation remains outstanding.
- Host processing and communication remain significant bottlenecks.
- FPGA execution did not outperform the optimized CPU.
- Power consumption was not measured.

## AI-Assisted Development

ChatGPT was used to assist with algorithm development, C++ and HLS
implementation, debugging, evaluation code, build scripts, toolchain
troubleshooting, experimental analysis and documentation.

Experiments were executed in the OCT environment. Reported measurements
are based on observed experimental outputs.
