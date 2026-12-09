# Build and Execution Instructions

## Environment

Use an OCT build machine with Vitis, Vivado and Vitis HLS 2023.2
for hardware compilation.

Use an OCT physical Alveo U280 host for programming and execution.

Required development platform:

    xilinx_u280_gen3x16_xdma_1_202211_1

Target FPGA part:

    xcu280-fsvh2892-2L-e

Physical execution was verified using XRT 2.16.204.

The build and execution machines must have access to the same
project files, or the required artifacts must be transferred.

## Obtain the Repository

    git clone -b project-update-2 https://github.com/ZacharyKlusky/FPGA-LiDAR-Ground-Segmentation.git
    cd FPGA-LiDAR-Ground-Segmentation

All subsequent commands assume the repository root.

## Download the Dataset

    mkdir -p datasets/semantickitti

    curl -fL \
      https://github.com/supervisely-ecosystem/demo-semantic-kitti-pointcloud-episodes-annotated/releases/download/v1.0.0/project-example.zip \
      -o datasets/semantickitti/project-example.zip

    unzip -q datasets/semantickitti/project-example.zip \
      -d datasets/semantickitti/

Expected dataset directory:

    datasets/semantickitti/dataset/sequences/00

Expected contents include velodyne/ and labels/ directories
containing frames 000000 through 000009.

## Standalone Correctness Tests

    mkdir -p build_u280

    g++ -std=c++17 -O2 -Wno-unknown-pragmas \
      test/src/ground_classify.cpp \
      test/testbench/ground_classify_test.cpp \
      -o build_u280/test_v1

    ./build_u280/test_v1

    g++ -std=c++17 -O2 -Wno-unknown-pragmas \
      test/src/ground_classify.cpp \
      test/src/ground_classify_v2.cpp \
      test/testbench/ground_classify_v2_test.cpp \
      -o build_u280/test_v2

    ./build_u280/test_v2

    g++ -std=c++17 -O2 -Wno-unknown-pragmas \
      test/src/ground_classify_v2.cpp \
      test/src/ground_classify_v3.cpp \
      test/testbench/ground_classify_v3_test.cpp \
      -o build_u280/test_v3

    ./build_u280/test_v3

## Hardware Compilation

On a fresh checkout, perform hardware builds before host builds.

The hardware script refuses to overwrite nonempty hardware
directories. Do not delete existing working bitstreams.

On the OCT build machine:

    ./scripts/build_classifier_hw.sh v1
    ./scripts/build_classifier_hw.sh v2
    ./scripts/build_classifier_hw.sh v3

These commands perform hardware compilation and linking.

The requested kernel frequency is 200 MHz.

The unified script reproduces the successful manual build commands.
Its complete execution has not been independently tested because
working hardware artifacts were already available.

Expected bitstreams:

    build_u280/hw/ground_classify.xclbin
    build_u280/v2/hw/ground_classify_v2.xclbin
    build_u280/v3/hw/ground_classify_v3.xclbin

## Build CPU and XRT Host Executables

A compatible XRT installation is required by this script.

    ./scripts/build_classifier_hosts.sh v1
    ./scripts/build_classifier_hosts.sh v2
    ./scripts/build_classifier_hosts.sh v3

All three host build commands have been execution-tested.

## CPU Evaluation

    ./build_u280/ground_classify_real \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

    ./build_u280/v2/ground_classify_real \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

    ./build_u280/v3/ground_classify_real \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

The final arguments are the cell size and height threshold in meters.

## Physical FPGA Evaluation

Run on the physical U280 host.

    xbutil examine

    ./build_u280/hw/ground_classify_real_host \
      build_u280/hw/ground_classify.xclbin \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

    ./build_u280/v2/hw/ground_classify_real_host \
      build_u280/v2/hw/ground_classify_v2.xclbin \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

    ./build_u280/v3/hw/ground_classify_real_host \
      build_u280/v3/hw/ground_classify_v3.xclbin \
      datasets/semantickitti/dataset/sequences/00 2.0 0.2

Expected result for each architecture:

    Tested points: 1235429
    CPU/FPGA mismatches: 0
    PASS: All CPU/FPGA predictions match

## Repeated Benchmarks

Run both modes on the physical FPGA host.

    ./scripts/benchmark_classifiers.sh cpu 5
    ./scripts/benchmark_classifiers.sh fpga 5

Each mode performs three warm-up evaluations and fifteen measured
evaluations, with architecture order rotated between rounds.

Output is written to results/benchmarks/.

## RTL Co-Simulation

On the OCT build machine:

    ./scripts/run_classifier_cosim.sh
    ./scripts/run_classifier_v2_cosim.sh
    ./scripts/run_classifier_v3_cosim.sh

These scripts generate HLS projects, run C simulation and synthesis,
and execute Verilog RTL co-simulation.

The co-simulation scripts reset their generated simulation projects.
They do not rebuild or overwrite the physical hardware bitstreams.

## Reproduce Parameter Exploration

See docs/archive/PROJECT_UPDATE_2.md for the original synthetic
and real-world parameter sweep commands.

The historical README also contains the original voxel-grouping
test and external reference software build instructions.

## Reproduce Visualizations

See [VISUALIZATION.md](VISUALIZATION.md) for prediction export,
CSV validation, plotting dependencies and figure generation.

Visualization requires no additional FPGA hardware builds.

## Unified Demonstration

After completing the standalone correctness test builds, dataset
setup, hardware builds and host builds described above, run:

    ./scripts/demo.sh

The demonstration reuses existing hardware bitstreams and executables.
It does not perform hardware compilation.

See [DEMO.md](DEMO.md) for available modes, expected results and
recorded demonstration evidence.

## Generated Artifacts

The repository excludes datasets, hardware bitstreams, large
generated reports and intermediate build directories.

Recorded benchmark logs and selected summary reports are retained
in benchmark_results/.

The archived experimental logs allow reported results to be
reviewed without rebuilding the FPGA.
