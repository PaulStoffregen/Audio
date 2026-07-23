#ifndef TESTS_COMMON_TEST_FFT_H
#define TESTS_COMMON_TEST_FFT_H

#include <stdint.h>

struct FftCycleCounts
{
    uint32_t sine;
    uint32_t multisine;
    uint32_t sawtooth;
};

class FftTestDriver
{
public:
    virtual ~FftTestDriver();

    virtual uint32_t sampleCount() const = 0;
    virtual uint32_t binCount() const = 0;
    virtual bool transform(
        const int16_t *samples,
        float *bins,
        uint32_t &cycles) = 0;
};

const char *runFftTest(FftTestDriver &driver, FftCycleCounts &cycles);

#endif