#include "test_fft.h"

#include <math.h>
#include <stddef.h>

namespace {

constexpr uint32_t MaxSamples = 1024;
constexpr uint32_t MaxBins = MaxSamples / 2;
constexpr float TwoPi = 6.28318530717958647692f;
constexpr float SineMagnitude = 8000.0f / 16384.0f;
constexpr float MultisineMagnitude = 3500.0f / 16384.0f;
constexpr float SawtoothFundamentalMagnitude =
    12000.0f / (64.0f * 0.049067674327418015f * 16384.0f);
constexpr float ExpectedMagnitudeTolerance = 0.003f;
constexpr float MaximumLeakageMagnitude = 0.005f;

void fillSine(int16_t* samples, uint32_t count, uint32_t bin, float amplitude)
{
    for (uint32_t index = 0; index < count; ++index) {
        const float phase =
            TwoPi * static_cast<float>(bin * index) / static_cast<float>(count);
        samples[index] = static_cast<int16_t>(amplitude * sinf(phase));
    }
}

void fillMultisine(int16_t* samples, uint32_t count, const uint32_t* bins,
                   uint32_t binCount)
{
    for (uint32_t index = 0; index < count; ++index) {
        float value = 0.0f;
        for (uint32_t binIndex = 0; binIndex < binCount; ++binIndex) {
            const float phase = TwoPi *
                                static_cast<float>(bins[binIndex] * index) /
                                static_cast<float>(count);
            value += 7000.0f * sinf(phase);
        }
        samples[index] = static_cast<int16_t>(value);
    }
}

void fillSawtooth(int16_t* samples, uint32_t count, uint32_t bin)
{
    constexpr int32_t Amplitude = 12000;
    for (uint32_t index = 0; index < count; ++index) {
        const uint32_t phase = (bin * index) % count;
        samples[index] =
            static_cast<int16_t>((2 * Amplitude * static_cast<int32_t>(phase)) /
                                     static_cast<int32_t>(count) -
                                 Amplitude);
    }
}

bool matchesExpectedMagnitude(float actual, float expected)
{
    const float difference =
        actual > expected ? actual - expected : expected - actual;
    return difference <= ExpectedMagnitudeTolerance;
}

bool isExpectedBin(uint32_t bin, const uint32_t* expected,
                   uint32_t expectedCount)
{
    for (uint32_t index = 0; index < expectedCount; ++index) {
        if (bin == expected[index]) {
            return true;
        }
    }
    return false;
}

float strongestUnexpectedBin(const float* bins, uint32_t count,
                             const uint32_t* expected, uint32_t expectedCount)
{
    float strongest = 0.0f;
    for (uint32_t bin = 1; bin < count; ++bin) {
        if (!isExpectedBin(bin, expected, expectedCount) &&
            bins[bin] > strongest) {
            strongest = bins[bin];
        }
    }
    return strongest;
}

}  // namespace

FftTestDriver::~FftTestDriver() = default;

const char* runFftSineTest(FftTestDriver& driver, CpuStatistics& statistics)
{
    // Fixed mathematical magnitudes and leakage bounds keep the production FFT
    // out of its own oracle while sharing one contract across transform sizes.
    const uint32_t sampleCount = driver.sampleCount();
    const uint32_t binCount = driver.binCount();
    if (sampleCount > MaxSamples || binCount != sampleCount / 2)
        return "DIMENSIONS";

    int16_t samples[MaxSamples];
    float bins[MaxBins];

    const uint32_t sineBin = sampleCount / 32;
    fillSine(samples, sampleCount, sineBin, 16000.0f);
    if (!driver.transform(samples, bins, statistics)) return "SINE_TRANSFORM";
    if (statistics.peakCycles == 0) return "SINE_CYCLES";
    if (!matchesExpectedMagnitude(bins[sineBin], SineMagnitude)) {
        return "SINE_MAGNITUDE";
    }
    if (strongestUnexpectedBin(bins, binCount, &sineBin, 1) >
        MaximumLeakageMagnitude) {
        return "SINE_LEAKAGE";
    }

    return nullptr;
}

const char* runFftMultisineTest(FftTestDriver& driver,
                                CpuStatistics& statistics)
{
    const uint32_t sampleCount = driver.sampleCount();
    const uint32_t binCount = driver.binCount();
    if (sampleCount > MaxSamples || binCount != sampleCount / 2)
        return "DIMENSIONS";

    int16_t samples[MaxSamples];
    float bins[MaxBins];

    const uint32_t multisineBins[] = {
        sampleCount / 64,
        sampleCount / 16,
        (sampleCount * 3) / 32,
    };
    fillMultisine(samples, sampleCount, multisineBins, 3);
    if (!driver.transform(samples, bins, statistics))
        return "MULTISINE_TRANSFORM";
    if (statistics.peakCycles == 0) return "MULTISINE_CYCLES";
    for (uint32_t index = 0; index < 3; ++index) {
        if (!matchesExpectedMagnitude(bins[multisineBins[index]],
                                      MultisineMagnitude)) {
            return "MULTISINE_MAGNITUDE";
        }
    }
    if (strongestUnexpectedBin(bins, binCount, multisineBins, 3) >
        MaximumLeakageMagnitude) {
        return "MULTISINE_LEAKAGE";
    }

    return nullptr;
}

const char* runFftSawtoothTest(FftTestDriver& driver, CpuStatistics& statistics)
{
    const uint32_t sampleCount = driver.sampleCount();
    const uint32_t binCount = driver.binCount();
    if (sampleCount > MaxSamples || binCount != sampleCount / 2)
        return "DIMENSIONS";

    int16_t samples[MaxSamples];
    float bins[MaxBins];

    const uint32_t sawtoothBin = sampleCount / 64;
    fillSawtooth(samples, sampleCount, sawtoothBin);
    if (!driver.transform(samples, bins, statistics))
        return "SAWTOOTH_TRANSFORM";
    if (statistics.peakCycles == 0) return "SAWTOOTH_CYCLES";
    if (!matchesExpectedMagnitude(bins[sawtoothBin],
                                  SawtoothFundamentalMagnitude)) {
        return "SAWTOOTH_FUNDAMENTAL";
    }
    if (!matchesExpectedMagnitude(bins[sawtoothBin * 2],
                                  SawtoothFundamentalMagnitude * 0.5f)) {
        return "SAWTOOTH_HARMONIC_2";
    }
    if (!matchesExpectedMagnitude(bins[sawtoothBin * 3],
                                  SawtoothFundamentalMagnitude / 3.0f)) {
        return "SAWTOOTH_HARMONIC_3";
    }

    return nullptr;
}

const char* runFftTest(FftTestDriver& driver, FftCpuMetrics& metrics)
{
    const char* failure = runFftSineTest(driver, metrics.sine);
    if (failure) return failure;
    failure = runFftMultisineTest(driver, metrics.multisine);
    if (failure) return failure;
    return runFftSawtoothTest(driver, metrics.sawtooth);
}

const char* runFftStressTest(FftTestDriver& driver, CpuStatistics& statistics)
{
    // Warm-up frames are excluded; the reported average weights every analyzer
    // update across 1,000 frames so FFT256 and FFT1024 are directly comparable.
    constexpr uint32_t WarmupFrameCount = 4;
    constexpr uint32_t MeasuredFrameCount = 1000;
    const uint32_t sampleCount = driver.sampleCount();
    const uint32_t binCount = driver.binCount();
    if (sampleCount > MaxSamples || binCount != sampleCount / 2)
        return "DIMENSIONS";

    int16_t samples[MaxSamples];
    float bins[MaxBins];
    const uint32_t sineBin = sampleCount / 32;
    fillSine(samples, sampleCount, sineBin, 16000.0f);

    CpuStatistics frameStatistics{};
    for (uint32_t frame = 0; frame < WarmupFrameCount; ++frame) {
        if (!driver.transform(samples, bins, frameStatistics))
            return "WARMUP_TRANSFORM";
    }

    CpuStatisticsAccumulator accumulator;
    const uint32_t updatesPerFrame = driver.updatesPerTransform();
    if (updatesPerFrame == 0) return "UPDATE_COUNT";
    for (uint32_t frame = 0; frame < MeasuredFrameCount; ++frame) {
        if (!driver.transform(samples, bins, frameStatistics))
            return "STRESS_TRANSFORM";
        accumulator.add(frameStatistics, updatesPerFrame);
    }
    statistics = accumulator.statistics();
    if (statistics.peakCycles == 0) return "STRESS_CYCLES";
    return nullptr;
}