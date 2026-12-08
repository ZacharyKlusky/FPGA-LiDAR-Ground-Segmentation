#include <iostream>
#include <vector>
#include <random>
#include <algorithm>

extern "C" void ground_classify_v2(
    const float*, const int*,
    int, int, float, unsigned char*
);

extern "C" void ground_classify_v3(
    const float*, const int*,
    int, int, float, unsigned char*
);

bool compare(
    const char* name,
    const std::vector<float>& z,
    const std::vector<int>& ids,
    int cells,
    float threshold,
    const std::vector<unsigned char>& golden = {}
) {
    int n = static_cast<int>(z.size());

    std::vector<unsigned char> v2(n, 255);
    std::vector<unsigned char> v3(n, 255);

    ground_classify_v2(
        z.data(), ids.data(), n, cells,
        threshold, v2.data()
    );

    ground_classify_v3(
        z.data(), ids.data(), n, cells,
        threshold, v3.data()
    );

    int mismatches = 0;

    for (int i = 0; i < n; ++i) {
        if (v2[i] != v3[i] || v3[i] > 1 ||
            (!golden.empty() && v3[i] != golden[i]))
            ++mismatches;
    }

    std::cout << name
              << ": points=" << n
              << ", cells=" << cells
              << ", mismatches=" << mismatches
              << " - "
              << (mismatches == 0 ? "PASS" : "FAIL")
              << '\n';

    return mismatches == 0;
}

int main() {
    bool passed = true;

    passed &= compare(
        "Original synthetic",
        {0.0f, 0.1f, 1.5f, 0.2f, 1.2f,
         -0.1f, 0.8f, 0.0f, 0.2f},
        {0, 0, 0, 1, 1, 2, 2, 3, 3},
        4, 0.3f,
        {1, 1, 0, 1, 0, 1, 0, 1, 1}
    );

    passed &= compare(
        "Single point",
        {-2.0f}, {0}, 1, 0.2f, {1}
    );

    passed &= compare(
        "Threshold boundary",
        {0.0f, 0.125f, 0.25f, 0.251f, 1.0f},
        {0, 0, 0, 0, 0},
        1, 0.25f,
        {1, 1, 1, 0, 0}
    );

    std::vector<float> z(4096);
    std::vector<int> ids(4096, 0);

    for (int i = 0; i < 4096; ++i)
        z[i] = 4096.0f - i;

    passed &= compare(
        "Single full-capacity cell",
        z, ids, 1, 0.2f
    );

    for (int i = 0; i < 4096; ++i)
        ids[i] = i;

    passed &= compare(
        "4096 unique cells",
        z, ids, 4096, 0.2f
    );

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> height(-2.0f, 3.0f);
    std::uniform_int_distribution<int> group_size(1, 32);

    for (int n : {100, 1000, 4096}) {
        z.resize(n);
        ids.resize(n);

        int pos = 0;
        int cells = 0;

        while (pos < n) {
            int count = std::min(group_size(rng), n - pos);

            for (int j = 0; j < count; ++j) {
                z[pos] = height(rng);
                ids[pos] = cells;
                ++pos;
            }

            ++cells;
        }

        passed &= compare(
            "Random contiguous cells",
            z, ids, cells, 0.2f
        );
    }

    std::cout << (passed ? "ALL TESTS PASSED" : "TEST FAILED")
              << '\n';

    return passed ? 0 : 1;
}
