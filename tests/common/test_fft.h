#ifndef TESTS_COMMON_TEST_FFT_H
#define TESTS_COMMON_TEST_FFT_H

#include <stdint.h>

#include "test_metrics.h"

struct FftCpuMetrics {
    CpuStatistics sine;
    CpuStatistics multisine;
    CpuStatistics sawtooth;
};

class FftTestDriver {
   public:
    virtual ~FftTestDriver();

    virtual uint32_t sampleCount() const = 0;
    virtual uint32_t binCount() const = 0;
    virtual uint32_t updatesPerTransform() const = 0;
    virtual bool transform(const int16_t* samples, float* bins,
                           CpuStatistics& statistics) = 0;
};

const char* runFftSineTest(FftTestDriver& driver, CpuStatistics& statistics);
const char* runFftMultisineTest(FftTestDriver& driver,
                                CpuStatistics& statistics);
const char* runFftSawtoothTest(FftTestDriver& driver,
                               CpuStatistics& statistics);
const char* runFftTest(FftTestDriver& driver, FftCpuMetrics& metrics);
const char* runFftStressTest(FftTestDriver& driver, CpuStatistics& statistics);

#endif