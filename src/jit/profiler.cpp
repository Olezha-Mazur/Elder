#include "profiler.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>


namespace elder {

JITProfiler::JITProfiler(size_t threshold)
    : hotThreshold(threshold), enabled(true) {
}

void JITProfiler::recordCall(int32_t functionAddress) {
    if (!enabled)
        return;
    callCounts[functionAddress]++;
}

void JITProfiler::recordExecutionTime(int32_t functionAddress,
                                      uint64_t microseconds) {
    if (!enabled)
        return;
    executionTimes[functionAddress] += microseconds;
}

bool JITProfiler::isHot(int32_t functionAddress) const {
    auto it = callCounts.find(functionAddress);
    if (it == callCounts.end()) {
        return false;
    }
    return it->second >= hotThreshold;
}

size_t JITProfiler::getCallCount(int32_t functionAddress) const {
    auto it = callCounts.find(functionAddress);
    return (it != callCounts.end()) ? it->second : 0;
}

uint64_t JITProfiler::getExecutionTime(int32_t functionAddress) const {
    auto it = executionTimes.find(functionAddress);
    return (it != executionTimes.end()) ? it->second : 0;
}

void JITProfiler::reset() {
    callCounts.clear();
    executionTimes.clear();
}

void JITProfiler::printStats() const {
    if (callCounts.empty()) {
        std::cout << "No profiling data available." << std::endl;
        return;
    }

    std::cout << "=== JIT Profiler Statistics ===" << std::endl;
    std::cout << "Hot threshold: " << hotThreshold << " calls" << std::endl;
    std::cout << std::endl;
    std::vector<std::pair<int32_t, size_t>> sortedCalls(callCounts.begin(),
                                                        callCounts.end());
    std::sort(sortedCalls.begin(), sortedCalls.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    std::cout << std::setw(12) << "Address" << std::setw(12) << "Calls"
              << std::setw(15) << "Time (μs)" << std::setw(10) << "Hot?"
              << std::endl;
    std::cout << std::string(49, '-') << std::endl;
    for (const auto& [address, calls] : sortedCalls) {
        uint64_t time = getExecutionTime(address);
        bool hot = calls >= hotThreshold;
        std::cout << std::setw(12) << address << std::setw(12) << calls
                  << std::setw(15) << time << std::setw(10)
                  << (hot ? "YES" : "no") << std::endl;
    }

    std::cout << "===============================" << std::endl;
}

} // namespace elder
