#ifndef TESTS_FIRMWARE_TEENSY41_TEST_FFT_SUPPORT_H
#define TESTS_FIRMWARE_TEENSY41_TEST_FFT_SUPPORT_H

#include <Arduino.h>
#include <AudioStream.h>

#include "../../common/test_fft.h"

class FftBlockSource : public AudioStream
{
public:
    FftBlockSource();

    static void initializePool(audio_block_t *pool, unsigned int count);
    bool emit(const int16_t *samples);
    void update() override;
};

class FftAnalyzerAdapter
{
public:
    virtual ~FftAnalyzerAdapter();

    virtual AudioStream &stream() = 0;
    virtual void update() = 0;
    virtual bool available() = 0;
    virtual float read(uint32_t bin) = 0;
    virtual bool validate(const int16_t *samples, const float *bins, uint32_t count) = 0;
};

class TeensyFftDriver : public FftTestDriver
{
public:
    TeensyFftDriver(
        FftBlockSource &source,
        FftAnalyzerAdapter &analyzer,
        uint32_t samples,
        uint32_t bins,
        uint8_t frameRepeats = 1);

    uint32_t sampleCount() const override;
    uint32_t binCount() const override;
    bool transform(
        const int16_t *samples,
        float *bins,
        uint32_t &cycles) override;

private:
    FftBlockSource &source;
    FftAnalyzerAdapter &analyzer;
    AudioConnection connection;
    uint32_t samples;
    uint32_t bins;
    uint8_t frameRepeats;
    bool connected;
};

extern "C" uint32_t begin_cycle_measurement();
extern "C" uint32_t end_cycle_measurement(uint32_t start);

#endif