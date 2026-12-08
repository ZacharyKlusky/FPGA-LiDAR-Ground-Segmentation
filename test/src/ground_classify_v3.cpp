static constexpr int MAX_POINTS = 4096;

extern "C" void ground_classify_v3(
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

    float local_z[MAX_POINTS];
    int local_cell[MAX_POINTS];
    float cell_min_z[MAX_POINTS];

    int current_cell = 0;
    float current_min = 3.402823466e+38F;

    // Buffer inputs and calculate contiguous cell minima.
    FIND_MIN:
    for (int i = 0; i < num_points; ++i) {
#pragma HLS PIPELINE II=1

        float height = z[i];
        int c = cell_id[i];

        local_z[i] = height;
        local_cell[i] = c;

        if (c != current_cell) {
            cell_min_z[current_cell] = current_min;

            current_cell = c;
            current_min = height;
        } else {
            if (height < current_min)
                current_min = height;
        }
    }

    // Store the final cell's minimum.
    cell_min_z[current_cell] = current_min;

    // Classify using locally buffered inputs.
    CLASSIFY:
    for (int i = 0; i < num_points; ++i) {
#pragma HLS PIPELINE II=1

        float min_height = cell_min_z[local_cell[i]];

        labels[i] =
            (local_z[i] - min_height <= height_threshold)
            ? 1 : 0;
    }
}
