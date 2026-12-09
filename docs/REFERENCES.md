# References and Attribution

The following is a working reference list for the final report.
Complete and verify IEEE bibliographic details and web access dates
before submission.

[1] J. Behley et al., "SemanticKITTI: A Dataset for Semantic Scene
Understanding of LiDAR Sequences," in Proceedings of the IEEE/CVF
International Conference on Computer Vision (ICCV), 2019.

[2] A. Geiger, P. Lenz, and R. Urtasun, "Are We Ready for Autonomous
Driving? The KITTI Vision Benchmark Suite," in Proceedings of the
IEEE Conference on Computer Vision and Pattern Recognition (CVPR),
2012.

[3] DFKI-RIC, "ground_segmentation," GitHub repository.
https://github.com/dfki-ric/ground_segmentation

[4] Supervisely, annotated SemanticKITTI sample, GitHub repository.
https://github.com/supervisely-ecosystem/demo-semantic-kitti-pointcloud-episodes-annotated

[5] AMD, Vitis High-Level Synthesis User Guide, UG1399.
https://docs.amd.com/r/en-US/ug1399-vitis-hls

[6] SemanticKITTI dataset website.
https://semantic-kitti.org/

## External Software

The ground_segmentation/ directory contains the external DFKI-RIC
reference implementation and retains its original license and
citation information.

The custom kernels in test/src/ are separate implementations.
They do not reproduce the complete external ground-segmentation
algorithm.

Review ground_segmentation/CITATION.cff and LICENSE.txt when
preparing the final report.

## Dataset Attribution

The evaluated sample is distributed by Supervisely under the
Creative Commons Attribution-NonCommercial-ShareAlike 4.0 license,
as stated by the sample distributor.

The original SemanticKITTI and KITTI publications should also
be cited.

Raw dataset files are not redistributed in this repository.

## AI-Assisted Development

ChatGPT assisted with algorithm development, C++ and HLS
implementation, debugging, evaluation code, build scripts,
toolchain troubleshooting, experimental analysis and documentation.

Experiments were executed in the OCT environment, and reported
measurements are based on observed experimental outputs.

## Final Report Review

Verify publication metadata, web access dates, original software
citations and attribution for any additional external material.

IEEE referencing guidance:

https://www.york.ac.uk/students/studying/skills/integrity/referencing-styles/ieee/
