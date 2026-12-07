#include <iostream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <stdexcept>

#include <xrt/xrt_device.h>
#include <xrt/xrt_kernel.h>
#include <xrt/xrt_bo.h>

using Clock = std::chrono::steady_clock;

double elapsed_ms(Clock::time_point start,
                  Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(
        end - start).count();
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0]
                  << " <xclbin>\n";
        return 1;
    }

    try {
        constexpr int MAX_POINTS = 4096;
        constexpr int N = 9;

        const std::vector<float> x = {
            0.1f, 0.2f, 0.3f,
            1.1f, 1.2f,
            -0.1f, -0.2f,
            0.1f, 0.2f
        };

        const std::vector<float> y = {
            0.1f, 0.2f, 0.3f,
            0.1f, 0.2f,
            0.1f, 0.2f,
            1.1f, 1.2f
        };

        const std::vector<float> z = {
            0.0f, 0.1f, 1.5f,
            0.2f, 1.2f,
            -0.1f, 0.8f,
            0.0f, 0.2f
        };

        const std::vector<unsigned char> expected = {
            1, 1, 0,
            1, 0,
            1, 0,
            1, 1
        };

        std::cout << "Opening FPGA device...\n";
        auto device = xrt::device(0);

        std::cout << "Loading xclbin...\n";
        auto uuid = device.load_xclbin(argv[1]);

        auto kernel = xrt::kernel(
            device, uuid, "ground_classify");

        const size_t input_bytes =
            MAX_POINTS * sizeof(float);

        const size_t output_bytes =
            MAX_POINTS * sizeof(unsigned char);

        auto bo_x = xrt::bo(
            device, input_bytes, kernel.group_id(0));

        auto bo_y = xrt::bo(
            device, input_bytes, kernel.group_id(1));

        auto bo_z = xrt::bo(
            device, input_bytes, kernel.group_id(2));

        auto bo_labels = xrt::bo(
            device, output_bytes, kernel.group_id(6));

        auto px = bo_x.map<float*>();
        auto py = bo_y.map<float*>();
        auto pz = bo_z.map<float*>();
        auto labels = bo_labels.map<unsigned char*>();

        std::fill_n(px, MAX_POINTS, 0.0f);
        std::fill_n(py, MAX_POINTS, 0.0f);
        std::fill_n(pz, MAX_POINTS, 0.0f);

        std::copy(x.begin(), x.end(), px);
        std::copy(y.begin(), y.end(), py);
        std::copy(z.begin(), z.end(), pz);

        auto t0 = Clock::now();

        bo_x.sync(XCL_BO_SYNC_BO_TO_DEVICE,
                  N * sizeof(float), 0);
        bo_y.sync(XCL_BO_SYNC_BO_TO_DEVICE,
                  N * sizeof(float), 0);
        bo_z.sync(XCL_BO_SYNC_BO_TO_DEVICE,
                  N * sizeof(float), 0);

        auto t1 = Clock::now();

        auto run = kernel(
            bo_x, bo_y, bo_z,
            N, 1.0f, 0.3f, bo_labels);

        auto state = run.wait();

        if (state != ERT_CMD_STATE_COMPLETED) {
            throw std::runtime_error(
                "Kernel execution did not complete");
        }

        auto t2 = Clock::now();

        bo_labels.sync(XCL_BO_SYNC_BO_FROM_DEVICE,
                       N * sizeof(unsigned char), 0);

        auto t3 = Clock::now();

        int failures = 0;

        for (int i = 0; i < N; ++i) {
            std::cout << "Point " << i
                      << " expected="
                      << static_cast<int>(expected[i])
                      << " actual="
                      << static_cast<int>(labels[i])
                      << '\n';

            if (labels[i] != expected[i])
                ++failures;
        }

        std::cout << "\nTiming results:\n";
        std::cout << "Host-to-device: "
                  << elapsed_ms(t0, t1) << " ms\n";
        std::cout << "Kernel launch + execution: "
                  << elapsed_ms(t1, t2) << " ms\n";
        std::cout << "Device-to-host: "
                  << elapsed_ms(t2, t3) << " ms\n";
        std::cout << "Total transfer + execution: "
                  << elapsed_ms(t0, t3) << " ms\n";

        if (failures == 0) {
            std::cout << "\nPASS: All FPGA ground "
                         "classification tests passed\n";
            return 0;
        }

        std::cerr << "\nFAIL: " << failures
                  << " incorrect classifications\n";
        return 1;

    } catch (const std::exception& e) {
        std::cerr << "XRT error: " << e.what() << '\n';
        return 1;
    }
}
