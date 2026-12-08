static constexpr int MAX_POINTS = 4096;

extern "C" void ground_classify_v2(
    const float* z,
    const int* cell_id,
    int num_points,
    int num_cells,
    float height_threshold,
    unsigned char* labels
) {
#pragma HLS INTERFACE m_axi port=z offset=slave bundle=gmem0 depth=4096
#pragma HLS INTERFACE m_axi port=cell_id offset=slave bundle=gmem1 depth=4096
#pragma HLS INTERFACE m_axi port=labels offset=slave bundle=gmem2 depth=4096
#pragma HLS INTERFACE s_axilite port=num_points
#pragma HLS INTERFACE s_axilite port=num_cells
#pragma HLS INTERFACE s_axilite port=height_threshold
#pragma HLS INTERFACE s_axilite port=return

    if (num_points <= 0 || num_points > MAX_POINTS ||
        num_cells <= 0 || num_cells > num_points ||
        height_threshold < 0.0f)
        return;

    float cell_min_z[MAX_POINTS];

    // Initialize minimum heights.
    INIT_CELLS:
    for (int c = 0; c < num_cells; ++c) {
        cell_min_z[c] = 3.402823466e+38F;
    }

    // Pass 1: Directly update each cell's minimum height.
    FIND_MIN:
    for (int i = 0; i < num_points; ++i) {
        int c = cell_id[i];
        float height = z[i];

        if (height < cell_min_z[c])
            cell_min_z[c] = height;
    }

    // Pass 2: Classify relative to the local minimum.
    CLASSIFY:
    for (int i = 0; i < num_points; ++i) {
        float min_height = cell_min_z[cell_id[i]];

        labels[i] =
            (z[i] - min_height <= height_threshold) ? 1 : 0;
    }
}
