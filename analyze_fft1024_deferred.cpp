/* Audio Library FFT 1024 Analysis with deferred processing
 * Copyright (c) 2026, Edgar Lubicz, edgarlubicz@gmail.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 */

#include "analyze_fft1024_deferred.h"
#include "data_rfft.h"
#include "sqrt_integer.h"
#include "utility/rfft_q15.h"
#include "utility/dspinst.h"

namespace {

constexpr float OUTPUT_SCALE = 0x1p-14f;

}

AudioAnalyzeFFT1024Deferred::AudioAnalyzeFFT1024Deferred()
    : AudioStream(1, inputQueueArray),
      window(AudioWindowHanning1024),
      captureWindow(AudioWindowHanning1024),
      captureBank(0),
      processBank(1),
      spectrumWriteBank(0),
      spectrumCombineBank(1),
      captureBlock(0),
      processedSubFFTs(0),
      combinedBins(0),
      processing(false),
      combining(false),
      outputState(0)
{
#if AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT == 1
    AudioRFFTQ15Init(subFftInstance, AudioRFFTQ15Config128);
#elif AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT == 2
    AudioRFFTQ15Init(subFftInstance, AudioRFFTQ15Config256);
#elif AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT == 4
    AudioRFFTQ15Init(subFftInstance, AudioRFFTQ15Config512);
#endif
}

bool AudioAnalyzeFFT1024Deferred::available()
{
    const uint8_t state = outputState;
    if (state & OUTPUT_AVAILABLE_MASK) {
        outputState = state & ~OUTPUT_AVAILABLE_MASK;
        return true;
    }
    return false;
}

float AudioAnalyzeFFT1024Deferred::read(unsigned int binNumber)
{
    if (binNumber >= OUTPUT_BIN_COUNT) return 0.0;
    return (float)output[binNumber] * OUTPUT_SCALE;
}

float AudioAnalyzeFFT1024Deferred::read(unsigned int binFirst,
                                        unsigned int binLast)
{
    if (binFirst > binLast) {
        const unsigned int temporary = binFirst;
        binFirst = binLast;
        binLast = temporary;
    }
    if (binFirst >= OUTPUT_BIN_COUNT) return 0.0;
    if (binLast >= OUTPUT_BIN_COUNT) binLast = OUTPUT_BIN_COUNT - 1;
    uint32_t sum = 0;
    do {
        sum += output[binFirst++];
    } while (binFirst <= binLast);
    return (float)sum * OUTPUT_SCALE;
}

void AudioAnalyzeFFT1024Deferred::windowFunction(const int16_t* newWindow)
{
    window = newWindow;
    if (captureBlock == 0) captureWindow = newWindow;
}

void AudioAnalyzeFFT1024Deferred::capture(const audio_block_t* block)
{
    const uint16_t frameOffset = captureBlock * AUDIO_BLOCK_SAMPLES;
    for (uint16_t i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
        const uint16_t frameIndex = frameOffset + i;
        const uint8_t lane = frameIndex & SUB_FFT_COUNT_MASK;
        const uint16_t laneIndex = frameIndex >> SUB_FFT_COUNT_SHIFT;
        int16_t sample = block->data[i];
        if (captureWindow) {
            sample = ((int32_t)sample * captureWindow[frameIndex]) >> 15;
        }
        samples[captureBank][lane * SUB_FFT_LENGTH + laneIndex] = sample;
    }
}

void AudioAnalyzeFFT1024Deferred::processSubFFT(void)
{
    int16_t* source = samples[processBank] + processedSubFFTs * SUB_FFT_LENGTH;
    arm_rfft_q15(&subFftInstance, source,
                 spectra[spectrumWriteBank][processedSubFFTs]);
    processedSubFFTs++;
    if (processedSubFFTs == SUB_FFT_COUNT) {
        processing = false;
        spectrumCombineBank = spectrumWriteBank;
        spectrumWriteBank ^= 1;
        combinedBins = 0;
        combining = true;
    }
}

inline __attribute__((always_inline)) void AudioAnalyzeFFT1024Deferred::twiddle(
    uint16_t index, int16_t& cosine, int16_t& sine) const
{
    const bool negate = (index & OUTPUT_BIN_COUNT) != 0;
    const uint16_t coefficientIndex = (index & (OUTPUT_BIN_COUNT - 1u)) << 1u;

    // We ONLY read from A. This halves the memory lookups.
    const int32_t a_real = AudioRFFTRealCoefA1024[coefficientIndex];
    const int32_t a_imag = AudioRFFTRealCoefA1024[coefficientIndex + 1];

    // Apply the mathematical symmetry:
    // sine   = 32768 - 2(A_real)
    // cosine = -2(A_imag)
    int32_t sineValue = 32768 - 2 * a_real;
    int32_t cosineValue = -2 * a_imag;

    if (negate) {
        cosineValue = -cosineValue;
        sineValue = -sineValue;
    }

    // 1-cycle hardware saturation
    cosine = __SSAT(cosineValue, 16);
    sine = __SSAT(sineValue, 16);
}

inline __attribute__((always_inline)) uint32_t
AudioAnalyzeFFT1024Deferred::combineComplexBin(uint8_t spectrumBank,
                                               uint16_t bin) const
{
    const uint16_t subBin = bin & SUB_FFT_LENGTH_MASK;

    // 1. Unroll Lane 0: Load the data directly into accumulators since twiddle
    // is 1.0
    const uint32_t lane0Value =
        reinterpret_cast<const uint32_t*>(spectra[spectrumBank][0])[subBin];

    int32_t real = (int16_t)(lane0Value & 0xFFFF);
    int32_t imaginary = (int16_t)(lane0Value >> 16);

    // 2. Start the loop at lane 1
    for (uint8_t lane = 1; lane < SUB_FFT_COUNT; lane++) {
        const uint32_t laneValue = reinterpret_cast<const uint32_t*>(
            spectra[spectrumBank][lane])[subBin];
        int16_t cosine;
        int16_t sine;

        twiddle((bin * lane) & FFT_LENGTH_MASK, cosine, sine);
        const uint32_t twiddleValue =
            (uint16_t)cosine | ((uint32_t)(uint16_t)sine << 16);

        real += multiply_16tx16t_add_16bx16b(laneValue, twiddleValue) >> 15;
        imaginary +=
            multiply_16bx16t_subtract_16tx16b(twiddleValue, laneValue) >> 15;
    }
    real = (real + ((real >> 31) & SUB_FFT_COUNT_MASK)) >> SUB_FFT_COUNT_SHIFT;
    imaginary = (imaginary + ((imaginary >> 31) & SUB_FFT_COUNT_MASK)) >>
                SUB_FFT_COUNT_SHIFT;
    return (uint16_t)real | ((uint32_t)(uint16_t)imaginary << 16);
}

uint32_t AudioAnalyzeFFT1024Deferred::outputComplexBinForTest(
    uint16_t bin) const
{
    return combineComplexBin(outputState >> OUTPUT_BANK_SHIFT, bin);
}

void AudioAnalyzeFFT1024Deferred::combineSpectra(void)
{
    uint16_t endBin = combinedBins + BINS_PER_COMBINE_STEP;
    if (endBin > OUTPUT_BIN_COUNT) endBin = OUTPUT_BIN_COUNT;
    for (uint16_t bin = combinedBins; bin < endBin; bin++) {
        const uint32_t complex = combineComplexBin(spectrumCombineBank, bin);
        const int16_t real = complex;
        const int16_t imaginary = complex >> 16;
        const uint32_t magnitudeSquared =
            (uint32_t)((int64_t)real * real + (int64_t)imaginary * imaginary);
        output[bin] = sqrt_uint32_approx(magnitudeSquared);
    }
    combinedBins = endBin;
    if (combinedBins == OUTPUT_BIN_COUNT) {
        combining = false;
        outputState =
            OUTPUT_AVAILABLE_MASK | (spectrumCombineBank << OUTPUT_BANK_SHIFT);
    }
}

void AudioAnalyzeFFT1024Deferred::finishCaptureFrame(void)
{
    processBank = captureBank;
    captureBank ^= 1;
    captureBlock = 0;
    processedSubFFTs = 0;
    processing = true;
    captureWindow = window;
}

void AudioAnalyzeFFT1024Deferred::update(void)
{
    audio_block_t* block = receiveReadOnly();
    if (!block) return;

#if defined(__ARM_ARCH_7EM__)
    capture(block);
    release(block);
    captureBlock++;

    if (combining) combineSpectra();
    if (processing && (captureBlock & (BLOCKS_PER_SUB_FFT - 1)) == 0) {
        processSubFFT();
    }
    if (captureBlock == FRAME_BLOCK_COUNT) finishCaptureFrame();
#else
    release(block);
#endif
}