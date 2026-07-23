#include "test_fft.h"

#include <math.h>
#include <stddef.h>

namespace {

constexpr uint32_t MaxSamples = 1024;
constexpr uint32_t MaxBins = MaxSamples / 2;
constexpr float TwoPi = 6.28318530717958647692f;

void fillSine(int16_t *samples, uint32_t count, uint32_t bin, float amplitude)
{
    for (uint32_t index = 0; index < count; ++index) {
        const float phase = TwoPi * static_cast<float>(bin * index) /
            static_cast<float>(count);
        samples[index] = static_cast<int16_t>(amplitude * sinf(phase));
    }
}

void fillMultisine(
    int16_t *samples,
    uint32_t count,
    const uint32_t *bins,
    uint32_t binCount)
{
    for (uint32_t index = 0; index < count; ++index) {
        float value = 0.0f;
        for (uint32_t binIndex = 0; binIndex < binCount; ++binIndex) {
            const float phase = TwoPi * static_cast<float>(bins[binIndex] * index) /
                static_cast<float>(count);
            value += 7000.0f * sinf(phase);
        }
        samples[index] = static_cast<int16_t>(value);
    }
}

void fillSawtooth(int16_t *samples, uint32_t count, uint32_t bin)
{
    constexpr int32_t Amplitude = 12000;
    for (uint32_t index = 0; index < count; ++index) {
        const uint32_t phase = (bin * index) % count;
        samples[index] = static_cast<int16_t>(
            (2 * Amplitude * static_cast<int32_t>(phase)) /
                static_cast<int32_t>(count) -
            Amplitude);
    }
}

uint32_t strongestBin(const float *bins, uint32_t count)
{
    uint32_t strongest = 1;
    for (uint32_t bin = 2; bin < count; ++bin) {
        if (bins[bin] > bins[strongest]) {
            strongest = bin;
        }
    }
    return strongest;
}

bool isExpectedBin(uint32_t bin, const uint32_t *expected, uint32_t expectedCount)
{
    for (uint32_t index = 0; index < expectedCount; ++index) {
        if (bin == expected[index]) {
            return true;
        }
    }
    return false;
}

float strongestUnexpectedBin(
    const float *bins,
    uint32_t count,
    const uint32_t *expected,
    uint32_t expectedCount)
{
    float strongest = 0.0f;
    for (uint32_t bin = 1; bin < count; ++bin) {
        if (!isExpectedBin(bin, expected, expectedCount) && bins[bin] > strongest) {
            strongest = bins[bin];
        }
    }
    return strongest;
}

}

FftTestDriver::~FftTestDriver() = default;

const char *runFftTest(FftTestDriver &driver, FftCycleCounts &cycles)
{
    const uint32_t sampleCount = driver.sampleCount();
    const uint32_t binCount = driver.binCount();
    if (sampleCount > MaxSamples || binCount != sampleCount / 2) return "DIMENSIONS";

    int16_t samples[MaxSamples];
    float bins[MaxBins];

    const uint32_t sineBin = sampleCount / 32;
    fillSine(samples, sampleCount, sineBin, 16000.0f);
    if (!driver.transform(samples, bins, cycles.sine)) return "SINE_TRANSFORM";
    if (cycles.sine == 0) return "SINE_CYCLES";
    if (strongestBin(bins, binCount) != sineBin) return "SINE_BIN";
    if (bins[sineBin] < 0.1f) return "SINE_LEVEL";
    if (strongestUnexpectedBin(bins, binCount, &sineBin, 1) > bins[sineBin] * 0.05f) {
        return "SINE_LEAKAGE";
    }

    const uint32_t multisineBins[] = {
        sampleCount / 64,
        sampleCount / 16,
        (sampleCount * 3) / 32,
    };
    fillMultisine(samples, sampleCount, multisineBins, 3);
    if (!driver.transform(samples, bins, cycles.multisine)) return "MULTISINE_TRANSFORM";
    if (cycles.multisine == 0) return "MULTISINE_CYCLES";
    float weakestExpected = bins[multisineBins[0]];
    for (uint32_t index = 0; index < 3; ++index) {
        if (bins[multisineBins[index]] < 0.04f) return "MULTISINE_LEVEL";
        if (bins[multisineBins[index]] < weakestExpected) {
            weakestExpected = bins[multisineBins[index]];
        }
    }
    if (strongestUnexpectedBin(bins, binCount, multisineBins, 3) > weakestExpected * 0.08f) {
        return "MULTISINE_BINS";
    }

    const uint32_t sawtoothBin = sampleCount / 64;
    fillSawtooth(samples, sampleCount, sawtoothBin);
    if (!driver.transform(samples, bins, cycles.sawtooth)) return "SAWTOOTH_TRANSFORM";
    if (cycles.sawtooth == 0) return "SAWTOOTH_CYCLES";
    if (strongestBin(bins, binCount) != sawtoothBin) return "SAWTOOTH_BIN";
    if (bins[sawtoothBin] < 0.08f) return "SAWTOOTH_LEVEL";
    if (bins[sawtoothBin * 2] < bins[sawtoothBin] * 0.35f) return "SAWTOOTH_HARMONIC_2";
    if (bins[sawtoothBin * 3] < bins[sawtoothBin] * 0.20f) return "SAWTOOTH_HARMONIC_3";
    if (bins[sawtoothBin * 2] >= bins[sawtoothBin]) return "SAWTOOTH_ORDER_2";
    if (bins[sawtoothBin * 3] >= bins[sawtoothBin * 2]) return "SAWTOOTH_ORDER_3";

    return nullptr;
}