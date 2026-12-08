#include <xrt/xrt_device.h>
#include <xrt/xrt_kernel.h>
#include <xrt/xrt_bo.h>

#include <iostream>
#include <chrono>
#include <vector>
#include <stdexcept>
#include <cstdint>

using FPGAClock = std::chrono::steady_clock;

static double h2d_ms = 0;
static double execution_ms = 0;
static double d2h_ms = 0;
static double cpu_ms = 0;
static double validation_ms = 0;
static uint64_t mismatches = 0;
static uint64_t tested_points = 0;

extern "C" void ground_classify(
    const float*, const float*, const float*,
    int, float, float, unsigned char*);

class FPGAClassifier {
    xrt::device device;
    xrt::uuid uuid;
    xrt::kernel kernel;
    xrt::bo bx, by, bz, bl;

public:
    FPGAClassifier(const char* binary)
        : device(0),
          uuid(device.load_xclbin(binary)),
          kernel(device, uuid, "ground_classify"),
          bx(device, 4096 * sizeof(float), kernel.group_id(0)),
          by(device, 4096 * sizeof(float), kernel.group_id(1)),
          bz(device, 4096 * sizeof(float), kernel.group_id(2)),
          bl(device, 4096, kernel.group_id(6)) {}

    void classify(
        const float* x, const float* y, const float* z,
        int n, float cell, float threshold,
        unsigned char* out
    ) {
        auto t0 = FPGAClock::now();
        size_t bytes = n * sizeof(float);

        bx.write(x, bytes, 0);
        by.write(y, bytes, 0);
        bz.write(z, bytes, 0);

        bx.sync(XCL_BO_SYNC_BO_TO_DEVICE, bytes, 0);
        by.sync(XCL_BO_SYNC_BO_TO_DEVICE, bytes, 0);
        bz.sync(XCL_BO_SYNC_BO_TO_DEVICE, bytes, 0);

        auto t1 = FPGAClock::now();

        auto run = kernel(bx, by, bz, n,
                          cell, threshold, bl);

        if (run.wait() != ERT_CMD_STATE_COMPLETED)
            throw std::runtime_error("FPGA execution failed");

        auto t2 = FPGAClock::now();

        bl.sync(XCL_BO_SYNC_BO_FROM_DEVICE, n, 0);
        bl.read(out, n, 0);

        auto t3 = FPGAClock::now();

        h2d_ms += elapsed(t0, t1);
        execution_ms += elapsed(t1, t2);
        d2h_ms += elapsed(t2, t3);

        auto v0 = FPGAClock::now();
        std::vector<unsigned char> reference(n);

        auto c0 = FPGAClock::now();

        ground_classify(x, y, z, n, cell,
                        threshold, reference.data());

        cpu_ms += elapsed(c0, FPGAClock::now());

        for (int i = 0; i < n; ++i) {
            if (out[i] > 1)
                throw std::runtime_error("Invalid FPGA label");
            if (out[i] != reference[i])
                ++mismatches;
        }

        tested_points += n;
        validation_ms += elapsed(v0, FPGAClock::now());
    }

    static double elapsed(FPGAClock::time_point a,
                          FPGAClock::time_point b) {
        return std::chrono::duration<double, std::milli>(
            b - a).count();
    }
};

static FPGAClassifier* fpga = nullptr;

extern "C" void fpga_ground_classify(
    const float* x, const float* y, const float* z,
    int n, float cell, float threshold,
    unsigned char* out
) {
    fpga->classify(x, y, z, n, cell, threshold, out);
}

#define ground_classify fpga_ground_classify
#define main evaluation_main
#define FPGA_EVALUATION
#include "../test/testbench/ground_classify_real.cpp"
#undef FPGA_EVALUATION
#undef main
#undef ground_classify

int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "Usage: " << argv[0]
                  << " <xclbin> <sequence_path>"
                  << " <cell_size> <height_threshold>\n";
        return 1;
    }

    try {
        FPGAClassifier accelerator(argv[1]);
        fpga = &accelerator;

        char* eval_args[] = {
            argv[0], argv[2], argv[3], argv[4], nullptr
        };

        int rc = evaluation_main(4, eval_args);

        std::cout << "\nFPGA evaluation summary:\n";
        std::cout << "Tested points: " << tested_points << '\n';
        std::cout << "CPU/FPGA mismatches: " << mismatches << '\n';
        std::cout << "CPU kernel (ms): " << cpu_ms << '\n';
        std::cout << "Host-to-device (ms): " << h2d_ms << '\n';
        std::cout << "FPGA launch + execution (ms): "
                  << execution_ms << '\n';
        std::cout << "Device-to-host (ms): " << d2h_ms << '\n';
        std::cout << "Total FPGA offload (ms): "
                  << h2d_ms + execution_ms + d2h_ms << '\n';

        const double offload_ms =
            h2d_ms + execution_ms + d2h_ms;

        std::cout << "Validation overhead (ms): "
                  << validation_ms << '\n';

        if (execution_ms > 0)
            std::cout << "CPU / FPGA launch+execution speedup: "
                      << cpu_ms / execution_ms << "x\n";

        if (offload_ms > 0) {
            std::cout << "CPU / FPGA offload speedup: "
                      << cpu_ms / offload_ms << "x\n";
            std::cout << "FPGA offload throughput (points/s): "
                      << tested_points * 1000.0 / offload_ms
                      << '\n';
        }

        if (cpu_ms > 0)
            std::cout << "CPU kernel throughput (points/s): "
                      << tested_points * 1000.0 / cpu_ms
                      << '\n';

        if (rc != 0)
            return rc;

        if (mismatches != 0) {
            std::cerr << "FAIL: CPU/FPGA predictions differ\n";
            return 1;
        }

        std::cout << "PASS: All CPU/FPGA predictions match\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
}
