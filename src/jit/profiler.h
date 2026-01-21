#ifndef PROFILER_H
#define PROFILER_H
#include <chrono>
#include <cstdint>
#include <map>


namespace elder {


class JITProfiler {
  private:

    std::map<int32_t, size_t> callCounts;
    std::map<int32_t, uint64_t> executionTimes;
    size_t hotThreshold;
    bool enabled;

  public:

    JITProfiler(size_t threshold = 100);
    ~JITProfiler() = default;
    void setEnabled(bool enable) {
        enabled = enable;
    }

    bool isEnabled() const {
        return enabled;
    }
    void recordCall(int32_t functionAddress);
    void recordExecutionTime(int32_t functionAddress, uint64_t microseconds);
    bool isHot(int32_t functionAddress) const;
    size_t getCallCount(int32_t functionAddress) const;
    uint64_t getExecutionTime(int32_t functionAddress) const;
    void setHotThreshold(size_t threshold) {
        hotThreshold = threshold;
    }

    size_t getHotThreshold() const {
        return hotThreshold;
    }
    void reset();
    void printStats() const;
};
} // namespace elder

#endif
