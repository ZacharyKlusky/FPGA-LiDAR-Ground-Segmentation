#include <iostream>
#include <algorithm>

constexpr int CAPACITY = 4096;

void ground_classify_v3(
    const float* z, const int* cell_id,
    int num_points, int num_cells,
    float threshold, unsigned char* labels
);

static float z[CAPACITY];
static int cell_id[CAPACITY];
static unsigned char labels[CAPACITY];

bool check(
    const char* name,
    int n, int cells, float threshold,
    const unsigned char* expected
) {
    std::fill(labels, labels + CAPACITY, 255);

    ground_classify_v3(
        z, cell_id, n, cells, threshold, labels
    );

    int mismatches = 0;

    for (int i = 0; i < n; ++i) {
        if (labels[i] != expected[i])
            ++mismatches;
    }

    std::cout << name
              << ": " << n << " points, "
              << mismatches << " mismatches - "
              << (mismatches == 0 ? "PASS" : "FAIL")
              << '\n';

    return mismatches == 0;
}

int main() {
    bool passed = true;

    // Test 1: Original nine-point synthetic case.
    const float heights[] = {
        0.0f, 0.1f, 1.5f, 0.2f, 1.2f,
        -0.1f, 0.8f, 0.0f, 0.2f
    };

    const int ids[] = {
        0, 0, 0, 1, 1, 2, 2, 3, 3
    };

    const unsigned char expected1[] = {
        1, 1, 0, 1, 0, 1, 0, 1, 1
    };

    std::copy(heights, heights + 9, z);
    std::copy(ids, ids + 9, cell_id);

    passed &= check(
        "Original synthetic", 9, 4, 0.3f, expected1
    );

    // Test 2: Threshold boundary and repeated cell.
    z[0] = 0.0f;
    z[1] = 0.125f;
    z[2] = 0.25f;
    z[3] = 0.251f;
    z[4] = 1.0f;

    std::fill(cell_id, cell_id + 5, 0);

    const unsigned char expected2[] = {
        1, 1, 1, 0, 0
    };

    passed &= check(
        "Threshold boundary", 5, 1, 0.25f, expected2
    );

    // Test 3: Full-capacity batch, 1024 cells.
    static unsigned char expected3[CAPACITY];

    for (int i = 0; i < CAPACITY; ++i) {
        int pos = i % 4;

        cell_id[i] = i / 4;
        z[i] = pos == 3 ? 1.5f : 0.05f * pos;
        expected3[i] = pos == 3 ? 0 : 1;
    }

    passed &= check(
        "Full capacity", CAPACITY, 1024, 0.3f, expected3
    );

    std::cout << (passed ? "ALL TESTS PASSED" : "TEST FAILED")
              << '\n';

    return passed ? 0 : 1;
}
