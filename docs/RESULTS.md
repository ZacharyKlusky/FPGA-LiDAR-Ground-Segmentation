# Experimental Results and Analysis

## 1. Experimental Environment

- Hardware: AMD Alveo U280
- Physical execution node: OCT pc155
- XRT: 2.16.204
- Vitis, Vivado and Vitis HLS: 2023.2
- Requested and achieved classifier frequency: 200 MHz
- CPU compilation: g++ C++17, -O2

Environment records are included in benchmark_results/cpu/
and benchmark_results/fpga/.

## 2. Dataset and Evaluation

Ten consecutive SemanticKITTI scans from sequence 00, frames
000000 through 000009, were evaluated.

| Dataset characteristic | Count |
|---|---:|
| Total points | 1,235,429 |
| Ground points | 625,803 |
| Non-ground points | 589,636 |
| Excluded points | 19,990 |
| Scored points | 1,215,439 |
| Kernel batches at selected parameters | 345 |

Ground classes: 40, 44, 48, 49, 60 and 72.

Classes 0 and 1 are excluded from scoring but remain available
to the classifier. All other observed classes are non-ground.

Ground is treated as the positive class.

## 3. Algorithm Parameter Exploration

Sixteen combinations of cell size and height threshold were tested
on synthetic data and on the real-world sample.

Cell sizes: 0.25, 0.5, 1.0 and 2.0 m.

Height thresholds: 0.1, 0.2, 0.3 and 0.5 m.

The selected real-world configuration achieved the highest accuracy,
F1 score and ground IoU among the tested combinations.

| Metric | Original | Selected |
|---|---:|---:|
| Cell size (m) | 1.0 | 2.0 |
| Threshold (m) | 0.3 | 0.2 |
| Accuracy (%) | 89.608 | 93.677 |
| Precision (%) | 83.279 | 90.797 |
| Recall (%) | 99.869 | 97.615 |
| F1 (%) | 90.823 | 94.082 |
| IoU (%) | 83.188 | 88.826 |
| False positives | 125491 | 61920 |
| False negatives | 817 | 14928 |
| Mean CPU processing per scan (ms) | 9.149 | 6.162 |

Parameter optimization improved accuracy by 4.069 percentage points,
reduced false positives by 50.66% and reduced total classification
errors by 39.16%.

These timing measurements originate from the parameter sweep,
not the subsequent repeated architecture benchmarks.

Complete sweep logs are in benchmark_results/parameter_sweeps/.

## 4. Final Classification Results

All three architectures produced the following aggregate results
at a 2.0 m cell size and 0.2 m height threshold.

| Metric | Result |
|---|---:|
| True positives | 610875 |
| True negatives | 527716 |
| False positives | 61920 |
| False negatives | 14928 |
| Ignored | 19990 |
| Accuracy (%) | 93.677 |
| Precision (%) | 90.797 |
| Recall (%) | 97.615 |
| F1 (%) | 94.082 |
| IoU (%) | 88.826 |

All 15 measured FPGA runs passed CPU-reference comparison with
zero prediction mismatches.

Each run processed 1,235,429 points, giving 18,531,435 measured
CPU/FPGA prediction comparisons across the FPGA benchmark suite.

## 5. HLS Resource Estimates

Standalone HLS synthesis reports, targeting a 5 ns clock period.

| Resource | V1 | V2 | V3 |
|---|---:|---:|---:|
| BRAM18K | 12 | 6 | 10 |
| DSP | 2 | 2 | 2 |
| FF | 4990 | 3491 | 3393 |
| LUT | 8381 | 5336 | 4935 |
| URAM | 3 | 1 | 2 |
| Estimated clock period (ns) | 3.650 | 3.650 | 3.650 |

These are HLS kernel resource estimates, not routed utilization
for the complete FPGA platform.

V2 substantially reduces resources by removing sequential spatial
lookup and coordinate storage.

V3 increases BRAM and URAM usage relative to V2 because of local
input buffering, while reducing estimated LUT and FF usage.

The estimated HLS clock period is not the actual operating period.
Physical execution uses the achieved 200 MHz configuration.

## 6. Loop Pipelining

| Loop | V1 II | V2 II | V3 II |
|---|---:|---:|---:|
| Sequential cell search | 3 | Removed | Removed |
| Minimum-array initialization | N/A | 1 | Removed |
| Direct minimum-height pass | N/A | 3 | 1 |
| Classification | 1 | 1 | 1 |

V2's FIND_MIN loop is limited by a loop-carried memory dependency.

V3 replaces repeated indexed minimum updates with a running
minimum for each contiguous cell.

V3 achieves II=1 in both main processing loops.

## 7. RTL Co-Simulation

All three architectures passed RTL co-simulation.

V1 used a nine-point transaction with measured latency of 603 cycles.

V2 and V3 used the same three transactions of 9, 5 and 4,096 points.

| Latency metric (cycles) | V2 | V3 |
|---|---:|---:|
| Minimum | 319 | 235 |
| Average | 6132 | 2980 |
| Maximum | 17719 | 8431 |
| Total | 18388 | 8932 |

The maximum reported transaction latency decreases by approximately
2.10x between V2 and V3.

At 200 MHz, the maximum reported latency corresponds to:

- V2: 88.595 microseconds
- V3: 42.155 microseconds

V1 co-simulation latency is not directly comparable with the
aggregate V2/V3 results because the test workloads differ.

## 8. Physical Implementation

| Metric | V1 | V2 | V3 |
|---|---:|---:|---:|
| Requested frequency (MHz) | 200 | 200 | 200 |
| Achieved frequency (MHz) | 200 | 200 | 200 |
| WNS (ns) | 0.016 | 0.012 | 0.014 |
| TNS (ns) | 0 | 0 | 0 |
| WHS (ns) | 0.006 | 0.006 | 0.006 |
| THS (ns) | 0 | 0 | 0 |
| Timing closure | PASS | PASS | PASS |
| Hardware linking time | 1h43m06s | 1h13m34s | 1h04m13s |

All user-specified timing constraints were met.

Timing summaries and achieved clock metadata are preserved in
benchmark_results/timing/.

## 9. Repeated Benchmark Methodology

CPU and FPGA benchmarks were executed on the same physical host.

Each mode performs:

- One warm-up run per architecture.
- Five measured runs per architecture.
- Rotating architecture order between measured rounds.

Reported values are medians of the five measured runs.

Warm-up runs are excluded from the performance statistics.

All runs use identical dataset files, classification parameters
and batch capacity.

FPGA programming and initial device setup occur outside the
measured processing interval.

## 10. CPU Performance

All times are milliseconds for ten scans.

| Metric | V1 | V2 | V3 |
|---|---:|---:|---:|
| Median classification | 18.702 | 3.596 | 2.273 |
| Minimum classification | 18.435 | 3.594 | 2.268 |
| Maximum classification | 21.410 | 4.360 | 2.836 |
| Median application | 61.848 | 43.756 | 41.807 |
| Minimum application | 61.320 | 42.815 | 41.534 |
| Maximum application | 71.344 | 52.498 | 52.289 |

| Speedup | Classification | Application |
|---|---:|---:|
| V1 to V2 | 5.20x | 1.41x |
| V2 to V3 | 1.58x | 1.05x |
| V1 to V3 | 8.23x | 1.48x |

V3 classification accounts for approximately 5.44% of its CPU
application processing time.

Under Amdahl's law, eliminating the remaining classification time
entirely would yield only about 1.06x additional application speedup,
assuming other processing costs remain unchanged.

## 11. FPGA Performance

Median times in milliseconds for ten scans.

| Metric | V1 | V2 | V3 |
|---|---:|---:|---:|
| Host-to-device | 19.553 | 12.229 | 11.919 |
| Launch + execution | 466.379 | 35.876 | 23.192 |
| Device-to-host | 5.994 | 5.265 | 5.014 |
| Total offload | 491.889 | 53.382 | 40.148 |
| Application processing | 613.418 | 159.382 | 141.025 |

| Speedup | Launch + execution | Offload | Application |
|---|---:|---:|---:|
| V1 to V2 | 13.00x | 9.21x | 3.85x |
| V2 to V3 | 1.55x | 1.33x | 1.13x |
| V1 to V3 | 20.11x | 12.25x | 4.35x |

| Metric | V1 | V2 | V3 |
|---|---:|---:|---:|
| Minimum offload (ms) | 491.481 | 53.155 | 38.508 |
| Maximum offload (ms) | 492.138 | 53.423 | 40.347 |
| Minimum application (ms) | 612.554 | 158.274 | 126.477 |
| Maximum application (ms) | 614.001 | 160.120 | 143.403 |

Speedups are calculated as ratios of median execution times.

Independently calculated component medians need not sum exactly
to the median total.

## 12. CPU Versus FPGA

| Architecture | CPU application (ms) | FPGA application (ms) |
|---|---:|---:|
| V1 | 61.848 | 613.418 |
| V2 | 43.756 | 159.382 |
| V3 | 41.807 | 141.025 |

The V3 FPGA application remains approximately 3.37x slower than
the corresponding standalone CPU application.

The primary demonstrated acceleration is between FPGA architectures,
not an absolute FPGA speedup over the CPU.

V3 substantially reduces hardware execution time, but the CPU
algorithm also benefits from the same restructuring.

Host-device transfers, synchronous launches, spatial grouping
and remaining host processing limit overall acceleration.

Approximately 42% of V3 offload time is attributable to the
measured host-to-device and device-to-host components.

## 13. Timing Definitions

CPU classification: time spent in standalone classifier calls.

CPU application: spatial grouping, batch preparation, classification
and scoring, excluding dataset file loading.

FPGA launch + execution: XRT kernel launch and completion wait.
This includes runtime overhead and is not isolated device-cycle time.

FPGA offload: input writes/transfers, kernel launch and execution,
and output transfers/reads.

FPGA application: measured evaluation processing time with
CPU-reference validation overhead subtracted.

The CSV OffloadFPGA column includes additional wrapper timing
overhead. The FPGA summary's Total FPGA offload value is used
for the offload comparisons in this document.

The CPU reference calls inside FPGA validation are not used as
the primary CPU performance benchmark.

## 14. Limitations and Future Work

- Ten consecutive scans are a limited evaluation dataset.
- Parameter selection and evaluation use the same sample.
- Obstacle-only cells remain a known algorithmic failure case.
- Five repetitions provide basic repeatability evidence, not
  comprehensive statistical characterization.
- CPU-reference validation may affect cache and runtime behavior.
- CPU and FPGA benchmark sessions occurred at different times.
- No power or energy-efficiency measurements were collected.
- Full routed resource utilization is not included in the current
  resource comparison.

Future work could investigate independent sequences, more robust
ground models, overlapping host-device transfers, larger batches,
streaming interfaces, multiple compute units, explicit memory-bank
mapping and host-side spatial grouping optimization.

## 15. Experimental Evidence

- benchmark_results/cpu/: CPU benchmark logs and environment
- benchmark_results/fpga/: FPGA benchmark logs and environment
- benchmark_results/hls/: synthesis and RTL co-simulation reports
- benchmark_results/timing/: routed timing and clock summaries
- benchmark_results/parameter_sweeps/: algorithm parameter studies

CPU benchmark session: cpu_20261208_102533

FPGA benchmark session: fpga_20261208_165411

These repeated measurements supersede earlier single-run timings.
