#ifndef TESTS_FIRMWARE_TEENSY4_TEST_FFT_SUPPORT_H
#define TESTS_FIRMWARE_TEENSY4_TEST_FFT_SUPPORT_H

#include <Arduino.h>
#include <AudioStream.h>

#include "../../common/test_fft.h"
#include "test_registry.h"

class FftBlockSource : public AudioStream {
   public:
    FftBlockSource();

    static void initializePool(audio_block_t* pool, unsigned int count);
    bool emit(const int16_t* samples);
    void update() override;
};

class FftAnalyzerAdapter {
   public:
    virtual ~FftAnalyzerAdapter();

    virtual AudioStream& stream() = 0;
    virtual void update() = 0;
    virtual bool available() = 0;
    virtual float read(uint32_t bin) = 0;
};

class TeensyFftDriver : public FftTestDriver {
   public:
    TeensyFftDriver(FftBlockSource& source, FftAnalyzerAdapter& analyzer,
                    uint32_t samples, uint32_t bins, uint8_t frameRepeats = 1);

    uint32_t sampleCount() const override;
    uint32_t binCount() const override;
    uint32_t updatesPerTransform() const override;
    bool transform(const int16_t* samples, float* bins,
                   CpuStatistics& statistics) override;

   private:
    FftBlockSource& source;
    FftAnalyzerAdapter& analyzer;
    AudioConnection connection;
    uint32_t samples;
    uint32_t bins;
    uint8_t frameRepeats;
    bool connected;
};

template <class AnalyzerAdapter, uint32_t SampleCount, uint32_t BinCount,
          uint8_t FrameRepeats = 1>
class TeensyFftFixture {
   public:
    TeensyFftFixture()
        : driver(source, analyzer, SampleCount, BinCount, FrameRepeats)
    {
        FftBlockSource::initializePool(pool, 12);
    }

    TeensyFftDriver& testDriver() { return driver; }

   private:
    audio_block_t pool[12];
    FftBlockSource source;
    AnalyzerAdapter analyzer;
    TeensyFftDriver driver;
};

FirmwareTestResult runFirmwareFftSineTest(FftTestDriver& driver,
                                          FirmwareCpuMetric& metric);
FirmwareTestResult runFirmwareFftMultisineTest(FftTestDriver& driver,
                                               FirmwareCpuMetric& metric);
FirmwareTestResult runFirmwareFftSawtoothTest(FftTestDriver& driver,
                                              FirmwareCpuMetric& metric);
FirmwareTestResult runFirmwareFftStressTest(FftTestDriver& driver,
                                            FirmwareCpuMetric& metric);

#endif