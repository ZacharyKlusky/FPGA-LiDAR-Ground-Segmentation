# LiDAR Segmentation Visualizations

## Overview

The visualization workflow exports individual point classifications
from the V3 CPU evaluator and generates figures using Python,
NumPy and Matplotlib.

The exporter preserves the existing spatial grouping, batching,
classification algorithm and SemanticKITTI ground-truth mapping.

These figures show CPU-generated V3 predictions. Physical V3
FPGA evaluation produced zero pointwise mismatches against the
V2 CPU reference. V2 and V3 CPU implementations also passed
synthetic equivalence tests and produced identical aggregate
classification metrics on the evaluated dataset.

## Selected Figures

### Representative Ground Removal

![Ground removal](figures/frame_000004_ground_removal.png)

The original point cloud is separated into predicted ground and
remaining non-ground points.

### Representative Classification Results

![Classification comparison](figures/frame_000004_comparison.png)

### Three-Dimensional Classification Comparison

![Perspective comparison](figures/frame_000004_perspective.png)

### Additional Evaluation Frames

- [Frame 000000: highest measured accuracy](figures/frame_000000_comparison.png)
- [Frame 000008: lowest measured accuracy](figures/frame_000008_comparison.png)

| Frame | Points | Accuracy | False positives | False negatives |
|---|---:|---:|---:|---:|
| 000000 | 124,668 | 94.414% | 4,812 | 2,030 |
| 000004 | 123,969 | 93.959% | 6,269 | 1,105 |
| 000008 | 122,123 | 91.828% | 7,204 | 2,617 |

## Reproduce Prediction Exports

Obtain the dataset using REPRODUCIBILITY.md.

From the repository root, generate the standalone C++ exporter:

    python3 scripts/create_prediction_exporter.py

Compile the exporter:

    g++ -std=c++17 -O2 -Wno-unknown-pragmas \
        test/src/ground_classify_v3.cpp \
        build_u280/visualization/export_predictions.cpp \
        -o build_u280/visualization/export_predictions

Execute the exporter:

    ./build_u280/visualization/export_predictions \
        datasets/semantickitti/dataset/sequences/00 2.0 0.2

The exporter writes ten CSV files to:

    build_u280/visualization/data/

Each CSV contains:

    index,x,y,z,intensity,semantic_class,truth,prediction

Ground-truth labels use 1 for ground, 0 for non-ground,
and -1 for points excluded from accuracy scoring.

Predictions use 1 for ground and 0 for non-ground.

The exporter does not modify the original evaluator or kernel.
No FPGA hardware or hardware compilation is required.

Do not use exporter execution times for performance comparisons.
CSV generation introduces additional application overhead.

## Generate Figures

The plotting environment was verified using:

- Python 3.11.9
- NumPy 2.4.4
- Matplotlib 3.10.8

Install plotting dependencies in a suitable Python environment:

    python -m pip install numpy matplotlib

From the repository root:

    python scripts/visualize_segmentation_final.py \
        --data-dir build_u280/visualization/data \
        --output-dir build_u280/visualization/figures_final

To generate only selected frames, append:

    --frames 000000 000004 000008

Alternatively, transfer the exported data directory and the
visualization script to a local computer. Place the data directory
beside the script and execute:

    python visualize_segmentation_final.py

The default output directory is figures_final beside the script.

Each frame produces:

- segmentation_comparison.png
- segmentation_perspective.png
- ground_removal.png

Ten frames produce thirty final figures.

## Visualization Conventions

- Green: ground.
- Blue-gray: non-ground.
- Red: false positive, or non-ground predicted as ground.
- Orange: false negative, or ground predicted as non-ground.
- Light gray: ignored points or correctly classified background,
  as indicated by the corresponding legend.

Bird's-eye figures display an XY crop of plus or minus 50 meters.

Perspective and ground removal figures display an XY crop of
plus or minus 30 meters and a Z range of -5 to 15 meters.
The vertical display scale is exaggerated by 1.5 times.

Reported accuracy is calculated over the entire scan, excluding
unscored points, rather than only the displayed region.

Ground removal figures include predictions for unscored points.

## Export Validation

All ten exported frames were independently checked for:

- Unique and complete original point indices.
- Valid ground-truth and prediction labels.
- Exact agreement with the original V3 benchmark confusion counts.

The validated exports contain 1,235,429 points.

| Metric | Count |
|---|---:|
| True positives | 610,875 |
| True negatives | 527,716 |
| False positives | 61,920 |
| False negatives | 14,928 |
| Ignored points | 19,990 |

## Interpretation and Limitations

False positives dominate the observed classification errors.

The minimum-height algorithm assumes that a representative ground
return exists within each spatial cell. Obstacle-only cells can
therefore produce incorrect ground predictions.

Changes in terrain elevation within a cell can also cause ground
points to exceed the selected height threshold.

These are known algorithmic limitations. The figures illustrate
spatial error distributions but do not independently establish
the cause of every misclassified point.

## Data Attribution

The figures are derived from the SemanticKITTI sample dataset
described in REFERENCES.md and REPRODUCIBILITY.md.

The prediction exporter and visualization scripts were developed
with ChatGPT assistance and executed using actual project data.

Large CSV exports and complete generated figure collections are
excluded from the repository. Selected figures are retained here
for the report, presentation and demonstration.
