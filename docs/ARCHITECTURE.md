# Architecture and Implementation

## 1. Project Objective

Investigate how a LiDAR ground-classification algorithm can be
restructured for FPGA execution and quantify the effects of algorithmic
optimization, hardware pipelining, memory organization and host-device
communication.

## 2. Original Spatial Grouping Implementation

Source: test/src/ground_accel.cpp

The initial implementation assigns 3D points to voxels, counts points
per occupied voxel, calculates offsets and organizes grouped indices.

This is a spatial grouping kernel, not a ground classifier. It remains
a separate implementation from the subsequent classification kernels.

The original DFKI-RIC ground segmentation software was explored as
a reference implementation.

## 3. Ground-Classification Algorithm

The classifier divides the XY plane into square cells.

For each point:

    cell_x = floor(x / cell_size)
    cell_y = floor(y / cell_size)

For each occupied cell, determine the minimum Z coordinate.

Classify each point using:

    ground = (z - cell_min_z <= height_threshold)

Output labels:

- 1: ground
- 0: non-ground

The maximum supported batch size is 4,096 points.

The algorithm assumes that the lowest return within each occupied cell
is representative of the ground. This assumption is not always valid.

## 4. Host-Side Processing

The CPU performs:

1. Read point-cloud coordinates and semantic annotations.
2. Group points by XY grid-cell coordinates.
3. Construct batches containing complete spatial cells.
4. Prepare contiguous input arrays.
5. Transfer inputs to the FPGA.
6. Launch the classification kernel.
7. Retrieve predicted labels.
8. Compare predictions against a CPU reference.
9. Calculate classification metrics.

Cells are not split across batches because doing so could change
the minimum-height calculation.

An individual cell containing more than 4,096 points is rejected.

For V2 and V3, the host assigns dense sequential cell IDs within
each batch. Points belonging to the same cell are contiguous.

## 5. V1: Baseline Classifier

Source: test/src/ground_classify.cpp

Inputs:

- X, Y and Z coordinate arrays
- Number of points
- Cell size
- Height threshold

The kernel computes grid coordinates and searches previously discovered
cells sequentially.

For each point, it either creates a new cell or updates the minimum
height of an existing cell.

A second pass classifies each point using its associated cell minimum.

Worst-case kernel complexity is O(n^2), because the number of occupied
cells searched for each point can increase with the input size.

The implementation uses fixed-size arrays and AXI memory interfaces.

The sequential cell search is the primary architectural bottleneck.

## 6. V2: Direct-Index Classifier

Source: test/src/ground_classify_v2.cpp

Inputs:

- Z coordinate array
- Dense integer cell-ID array
- Number of points
- Number of occupied cells
- Height threshold

The host already performs spatial grouping for batching. V2 reuses
that information rather than repeating spatial lookup on the FPGA.

The kernel performs three stages:

1. Initialize the minimum-height array.
2. Find the minimum height for each cell using direct indexing.
3. Classify each point.

This removes coordinate division, floor operations and sequential
cell searches from the FPGA kernel.

Kernel complexity becomes O(n + c), where c is the number of occupied
cells and c <= n.

Input data decreases from 12 bytes per point in V1 to 8 bytes per
point in V2, excluding output labels and control arguments.

The minimum-height update introduces a loop-carried memory dependency.
HLS achieves an initiation interval of 3 for the FIND_MIN loop.

## 7. V3: Pipelined Contiguous-Cell Classifier

Source: test/src/ground_classify_v3.cpp

V3 uses the same external interface as V2.

The architecture exploits the fact that the host supplies points
grouped by contiguous, sequential cell IDs.

During the first pass:

- Read Z and cell ID from external memory.
- Buffer both values in local FPGA memory.
- Track the current cell and its running minimum.
- Write the completed minimum when the cell ID changes.

After the first pass, write the final cell minimum.

During the second pass:

- Read the buffered Z and cell ID.
- Retrieve the corresponding cell minimum.
- Generate the binary classification label.

This removes the separate minimum-array initialization stage and
the repeated read-modify-write dependency of V2.

Both FIND_MIN and CLASSIFY are explicitly pipelined with II=1.

Local buffering reduces logical external input reads from two passes
to one. It does not reduce host-device input transfer volume relative
to V2 because the external kernel interface remains unchanged.

The trade-off is increased on-chip memory consumption.

V3 requires contiguous, sequential cell IDs and valid finite input
heights. These conditions are provided by the host evaluation pipeline.

## 8. Hardware/Software Partitioning

| Operation | V1 | V2 | V3 |
|---|---|---|---|
| Dataset loading | CPU | CPU | CPU |
| Spatial batching | CPU | CPU | CPU |
| Dense cell-ID assignment | Not used | CPU | CPU |
| Kernel spatial lookup | FPGA | Removed | Removed |
| Minimum-height calculation | FPGA | FPGA | FPGA |
| Binary classification | FPGA | FPGA | FPGA |
| Validation and scoring | CPU | CPU | CPU |

The partitioning deliberately moves spatial lookup to the host in
V2 and V3 because the host already performs the required grouping.

This is an algorithmic and hardware/software co-design optimization,
not solely an FPGA clock-frequency improvement.

## 9. XRT Integration

The XRT host implementations are located in host/.

The hosts allocate device buffers, transfer input arrays, launch
kernels, wait for completion and retrieve output labels.

The V1 host transfers X, Y and Z arrays.
V2 and V3 transfer Z and cell-ID arrays.

All versions retrieve one unsigned-byte label per point.

The V3 host uses the V2 CPU implementation as its correctness
reference. Separate standalone CPU executables provide the CPU
performance measurements for each architecture.

## 10. Validation Strategy

- Deterministic synthetic tests with known golden labels.
- Tests containing negative coordinates and threshold boundaries.
- Single-cell and maximum-capacity tests.
- Randomized comparative tests for V2 and V3.
- RTL co-simulation.
- Physical U280 execution.
- Real-world SemanticKITTI evaluation.
- Repeated CPU and FPGA benchmarks.

V2 and V3 comparative C++ test suites each cover 13,403 points.

V2 and V3 RTL co-simulation use the same three transactions containing
9, 5 and 4,096 points, allowing direct latency comparison.

## 11. Known Limitations

The classifier does not model terrain slope or use neighboring cells
to distinguish elevated surfaces from genuine ground.

An obstacle-only cell may therefore be classified as ground.

V3 relies on the ordering contract established by the host.

The implementation uses bounded batches and synchronous FPGA launches.
It does not implement continuous streaming, overlapping transfers,
multiple compute units or explicit HBM bank optimization.
