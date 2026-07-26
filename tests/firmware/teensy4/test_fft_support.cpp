#include "test_fft_support.h"

#include "test_cpu.h"

FftBlockSource::FftBlockSource() : AudioStream(0, nullptr) {}

void FftBlockSource::initializePool(audio_block_t* pool, unsigned int count)
{
    update_setup();
    initialize_memory(pool, count);
    update_stop();
}

bool FftBlockSource::emit(const int16_t* samples)
{
    audio_block_t* block = allocate();
    if (!block) {
        return false;
    }
    for (uint32_t index = 0; index < AUDIO_BLOCK_SAMPLES; ++index) {
        block->data[index] = samples[index];
    }
    transmit(block);
    release(block);
    return true;
}

void FftBlockSource::update() {}

FftAnalyzerAdapter::~FftAnalyzerAdapter() = default;

TeensyFftDriver::TeensyFftDriver(FftBlockSource& source,
                                 FftAnalyzerAdapter& analyzer, uint32_t samples,
                                 uint32_t bins, uint8_t frameRepeats)
    : source(source),
      analyzer(analyzer),
      samples(samples),
      bins(bins),
      frameRepeats(frameRepeats),
      connected(connection.connect(source, analyzer.stream()) == 0)
{
}

uint32_t TeensyFftDriver::sampleCount() const { return samples; }

uint32_t TeensyFftDriver::binCount() const { return bins; }

uint32_t TeensyFftDriver::updatesPerTransform() const
{
    return (samples / AUDIO_BLOCK_SAMPLES) * frameRepeats;
}

bool TeensyFftDriver::transform(const int16_t* input, float* output,
                                CpuStatistics& statistics)
{
    if (!connected) {
        return false;
    }

    bool outputReady = false;
    CpuStatisticsAccumulator accumulator;
    for (uint8_t repeat = 0; repeat < frameRepeats; ++repeat) {
        for (uint32_t offset = 0; offset < samples;
             offset += AUDIO_BLOCK_SAMPLES) {
            if (!source.emit(input + offset)) {
                return false;
            }
            const uint32_t cycleStart = beginCpuMeasurement();
            analyzer.update();
            accumulator.add(endCpuMeasurement(cycleStart));
            if (analyzer.available()) {
                outputReady = true;
            }
        }
    }
    if (!outputReady) {
        return false;
    }
    statistics = accumulator.statistics();
    for (uint32_t bin = 0; bin < bins; ++bin) {
        output[bin] = analyzer.read(bin);
    }
    return true;
}

FirmwareTestResult runFirmwareFftSineTest(FftTestDriver& driver,
                                          FirmwareCpuMetric& metric)
{
    CpuStatistics statistics{};
    const char* failure = runFftSineTest(driver, statistics);
    metric = {"transform", statistics};
    return {failure, &metric, 1};
}

FirmwareTestResult runFirmwareFftMultisineTest(FftTestDriver& driver,
                                               FirmwareCpuMetric& metric)
{
    CpuStatistics statistics{};
    const char* failure = runFftMultisineTest(driver, statistics);
    metric = {"transform", statistics};
    return {failure, &metric, 1};
}

FirmwareTestResult runFirmwareFftSawtoothTest(FftTestDriver& driver,
                                              FirmwareCpuMetric& metric)
{
    CpuStatistics statistics{};
    const char* failure = runFftSawtoothTest(driver, statistics);
    metric = {"transform", statistics};
    return {failure, &metric, 1};
}

FirmwareTestResult runFirmwareFftStressTest(FftTestDriver& driver,
                                            FirmwareCpuMetric& metric)
{
    CpuStatistics statistics{};
    const char* failure = runFftStressTest(driver, statistics);
    metric = {"stress", statistics};
    return {failure, &metric, 1};
}