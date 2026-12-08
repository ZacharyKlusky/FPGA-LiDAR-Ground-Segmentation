#include <iostream>
#include <vector>
#include <map>
#include <cmath>
#include <random>
#include <utility>
#include <string>

extern "C" void ground_classify(
    const float*, const float*, const float*,
    int, float, float, unsigned char*);

extern "C" void ground_classify_v2(
    const float*, const int*, int, int,
    float, unsigned char*);

static int passed = 0;
static int failed = 0;

void compare(
    const std::string& name,
    const std::vector<float>& x,
    const std::vector<float>& y,
    const std::vector<float>& z,
    float cell_size,
    float threshold,
    const std::vector<unsigned char>& golden = {}
) {
    int n = static_cast<int>(z.size());

    std::map<std::pair<int, int>, int> cells;
    std::vector<int> ids(n);

    for (int i = 0; i < n; ++i) {
        int cx = static_cast<int>(
            std::floor(x[i] / cell_size));
        int cy = static_cast<int>(
            std::floor(y[i] / cell_size));

        auto key = std::make_pair(cx, cy);

        if (cells.find(key) == cells.end()) {
            int id = static_cast<int>(cells.size());
            cells[key] = id;
        }

        ids[i] = cells.at(key);
    }

    std::vector<unsigned char> v1(n, 255);
    std::vector<unsigned char> v2(n, 255);

    ground_classify(
        x.data(), y.data(), z.data(),
        n, cell_size, threshold, v1.data());

    ground_classify_v2(
        z.data(), ids.data(), n,
        static_cast<int>(cells.size()),
        threshold, v2.data());

    int mismatches = 0;

    for (int i = 0; i < n; ++i) {
        if (v1[i] != v2[i] || v2[i] > 1 ||
            (!golden.empty() && v2[i] != golden[i]))
            ++mismatches;
    }

    std::cout << name
              << " | Points: " << n
              << " | Cells: " << cells.size()
              << " | Mismatches: " << mismatches;

    if (mismatches == 0) {
        std::cout << " | PASS\n";
        ++passed;
    } else {
        std::cout << " | FAIL\n";
        ++failed;
    }
}

int main() {
    compare(
        "Original synthetic",
        {0.1f,0.2f,0.3f,1.1f,1.2f,
         -0.1f,-0.2f,0.1f,0.2f},
        {0.1f,0.2f,0.3f,0.1f,0.2f,
         0.1f,0.2f,1.1f,1.2f},
        {0.0f,0.1f,1.5f,0.2f,1.2f,
         -0.1f,0.8f,0.0f,0.2f},
        1.0f, 0.3f,
        {1,1,0,1,0,1,0,1,1});

    compare("Single point",
        {0.0f}, {0.0f}, {-2.0f},
        1.0f, 0.2f, {1});

    std::vector<float> x(4096);
    std::vector<float> y(4096);
    std::vector<float> z(4096);

    for (int i = 0; i < 4096; ++i) {
        x[i] = 0.1f;
        y[i] = 0.1f;
        z[i] = (4095 - i) * 0.001f;
    }

    compare("Single cell", x, y, z, 1.0f, 0.2f);

    for (int i = 0; i < 4096; ++i) {
        x[i] = static_cast<float>(i) + 0.1f;
        y[i] = 0.1f;
    }

    compare("Unique cells", x, y, z, 1.0f, 0.2f);

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> xy(-20.0f, 20.0f);
    std::uniform_real_distribution<float> height(-2.0f, 3.0f);

    for (int n : {100, 1000, 4096}) {
        x.resize(n);
        y.resize(n);
        z.resize(n);

        for (int i = 0; i < n; ++i) {
            x[i] = xy(rng);
            y[i] = xy(rng);
            z[i] = height(rng);
        }

        compare("Randomized", x, y, z, 2.0f, 0.2f);
    }

    compare(
        "Threshold boundary",
        {0,0,0,0,0},
        {0,0,0,0,0},
        {0.0f,0.125f,0.25f,0.251f,1.0f},
        1.0f, 0.25f,
        {1,1,1,0,0});

    std::cout << "\nTests passed: " << passed
              << "\nTests failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
