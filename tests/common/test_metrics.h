#ifndef TESTS_COMMON_TEST_METRICS_H
#define TESTS_COMMON_TEST_METRICS_H

#include <stdint.h>

struct CpuStatistics {
    uint32_t averageCycles;
    uint32_t peakCycles;
};

class CpuStatisticsAccumulator {
   public:
    void add(uint32_t cycles)
    {
        totalCycles += cycles;
        ++sampleCount;
        if (cycles > peakCycles) peakCycles = cycles;
    }

    void add(const CpuStatistics& statistics, uint32_t samples)
    {
        totalCycles +=
            static_cast<uint64_t>(statistics.averageCycles) * samples;
        sampleCount += samples;
        if (statistics.peakCycles > peakCycles)
            peakCycles = statistics.peakCycles;
    }

    CpuStatistics statistics() const
    {
        return {
            sampleCount == 0 ? 0
                             : static_cast<uint32_t>(totalCycles / sampleCount),
            peakCycles,
        };
    }

   private:
    uint64_t totalCycles = 0;
    uint32_t sampleCount = 0;
    uint32_t peakCycles = 0;
};

#endif