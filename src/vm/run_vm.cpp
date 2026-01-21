#include "vm.h"
#include <chrono>
#include <iomanip>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <bytecode_file> [--no-jit]"
                  << std::endl;
        return 1;
    }

    elder::ElderVM vm;
    if (argc == 3 && std::string(argv[2]) == "--no-jit") {
        vm.enableJIT(false);
        std::cout << "JIT disabled" << std::endl;
    }

    std::cout << "Loading bytecode from: " << argv[1] << std::endl;
    if (!vm.loadBytecode(argv[1])) {
        std::cerr << "Failed to load bytecode" << std::endl;
        return 1;
    }

    std::cout << "Executing program..." << std::endl;
    std::cout << std::endl;
    auto start = std::chrono::high_resolution_clock::now();
    int result = vm.execute();
    auto end = std::chrono::high_resolution_clock::now();
    auto duration_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
    auto duration_us =
        std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    auto duration_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    auto duration_s =
        std::chrono::duration_cast<std::chrono::seconds>(end - start);
    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Program finished with exit code: " << result << std::endl;
    std::cout << std::endl;
    std::cout << "=== Execution Time ===" << std::endl;
    if (duration_s.count() > 0) {
        std::cout << "Time: " << std::fixed << std::setprecision(3)
                  << duration_ms.count() / 1000.0 << " seconds" << std::endl;
    } else if (duration_ms.count() > 0) {
        std::cout << "Time: " << duration_ms.count() << " ms" << std::endl;
    } else if (duration_us.count() > 0) {
        std::cout << "Time: " << duration_us.count() << " μs" << std::endl;
    } else {
        std::cout << "Time: " << duration_ns.count() << " ns" << std::endl;
    }

    std::cout << std::endl;
    auto gcStats = vm.getHeap().getGCStats();
    std::cout << "=== GC Statistics ===" << std::endl;
    std::cout << "Collections: " << gcStats.collections << std::endl;
    std::cout << "Objects Allocated: " << gcStats.objectsAllocated << std::endl;
    std::cout << "Objects Freed: " << gcStats.objectsFreed << std::endl;
    std::cout << "Total Allocated: " << gcStats.totalAllocated << " bytes ("
              << std::fixed << std::setprecision(2)
              << gcStats.totalAllocated / 1024.0 << " KB)" << std::endl;
    std::cout << "Live Objects: " << gcStats.liveObjects << std::endl;
    std::cout << std::endl;
    vm.printJITStats();
    return 0;
}
