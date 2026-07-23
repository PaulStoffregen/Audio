#include "test_fft_support.h"

extern "C" {
volatile uint32_t renode_cycle_count_start = 0;
volatile uint32_t renode_cycle_count_override = 0;
}

FftBlockSource::FftBlockSource() : AudioStream(0, nullptr) {}

void FftBlockSource::initializePool(audio_block_t *pool, unsigned int count)
{
    update_setup();
    initialize_memory(pool, count);
    update_stop();
}

bool FftBlockSource::emit(const int16_t *samples)
{
    audio_block_t *block = allocate();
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

TeensyFftDriver::TeensyFftDriver(
    FftBlockSource &source,
    FftAnalyzerAdapter &analyzer,
    uint32_t samples,
    uint32_t bins,
    uint8_t frameRepeats)
    : source(source),
      analyzer(analyzer),
      samples(samples),
      bins(bins),
            frameRepeats(frameRepeats),
      connected(connection.connect(source, analyzer.stream()) == 0)
{
}

uint32_t TeensyFftDriver::sampleCount() const
{
    return samples;
}

uint32_t TeensyFftDriver::binCount() const
{
    return bins;
}

bool TeensyFftDriver::transform(
    const int16_t *input,
    float *output,
    uint32_t &cycles)
{
    if (!connected) {
        return false;
    }

    bool outputReady = false;
    cycles = 0;
    for (uint8_t repeat = 0; repeat < frameRepeats; ++repeat) {
        for (uint32_t offset = 0; offset < samples; offset += AUDIO_BLOCK_SAMPLES) {
            if (!source.emit(input + offset)) {
                return false;
            }
            const uint32_t cycleStart = begin_cycle_measurement();
            analyzer.update();
            const uint32_t updateCycles = end_cycle_measurement(cycleStart);
            if (updateCycles > cycles) {
                cycles = updateCycles;
            }
            if (analyzer.available()) {
                outputReady = true;
            }
        }
    }
    if (!outputReady) {
        return false;
    }
    for (uint32_t bin = 0; bin < bins; ++bin) {
        output[bin] = analyzer.read(bin);
    }
    return analyzer.validate(input, output, bins);
}

extern "C" uint32_t begin_cycle_measurement()
{
    (void)renode_cycle_count_start;
    ARM_DEMCR |= ARM_DEMCR_TRCENA;
    ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;
    return ARM_DWT_CYCCNT;
}

extern "C" uint32_t end_cycle_measurement(uint32_t start)
{
    const uint32_t cycles = ARM_DWT_CYCCNT - start;
    if (cycles != 0) {
        return cycles;
    }
    const uint32_t fallback = renode_cycle_count_override;
    renode_cycle_count_override = 0;
    return fallback;
}