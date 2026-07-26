/* Audio Library FFT 1024 Analysis with deferred processing
 * Copyright (c) 2026, Edgar Lubicz, edgarlubicz@gmail.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 */

#ifndef analyze_fft1024_deferred_h_
#define analyze_fft1024_deferred_h_

#include <Arduino.h>
#include <AudioStream.h>
#include <arm_math.h>

#include "analyze_fft1024.h"

#ifndef AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT
#define AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT 2
#endif

#ifndef AUDIO_FFT1024_DEFERRED_BINS_PER_COMBINE_STEP
#define AUDIO_FFT1024_DEFERRED_BINS_PER_COMBINE_STEP 64
#endif

constexpr uint8_t audioFftPowerOfTwoShift(uint16_t value)
{
    return value <= 1 ? 0 : audioFftPowerOfTwoShift(value >> 1) + 1;
}

class FFT1024GoldenTestAccess;

class AudioAnalyzeFFT1024Deferred : public AudioStream {
   public:
    static const uint16_t FFT_LENGTH = AudioAnalyzeFFT1024::FFTLength;
    static const uint16_t FFT_LENGTH_MASK = FFT_LENGTH - 1;
    static const uint8_t AUDIO_BLOCK_SHIFT =
        audioFftPowerOfTwoShift(AUDIO_BLOCK_SAMPLES);
    static const uint8_t FFT_LENGTH_SHIFT = audioFftPowerOfTwoShift(FFT_LENGTH);
    static const uint16_t OUTPUT_BIN_COUNT = FFT_LENGTH >> 1;
    static const uint8_t FRAME_BLOCK_COUNT = FFT_LENGTH / AUDIO_BLOCK_SAMPLES;
    static const uint8_t BLOCKS_PER_SUB_FFT =
        AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT;
    static const uint8_t BLOCKS_PER_SUB_FFT_SHIFT =
        audioFftPowerOfTwoShift(BLOCKS_PER_SUB_FFT);
    static const uint16_t SUB_FFT_LENGTH =
        AUDIO_BLOCK_SAMPLES * BLOCKS_PER_SUB_FFT;
    static const uint16_t SUB_FFT_LENGTH_MASK = SUB_FFT_LENGTH - 1;
    static const uint8_t SUB_FFT_LENGTH_SHIFT =
        audioFftPowerOfTwoShift(SUB_FFT_LENGTH);
    static const uint8_t SUB_FFT_COUNT = FFT_LENGTH / SUB_FFT_LENGTH;
    static const uint8_t SUB_FFT_COUNT_MASK = SUB_FFT_COUNT - 1;
    static const uint8_t SUB_FFT_COUNT_SHIFT =
        audioFftPowerOfTwoShift(SUB_FFT_COUNT);
    static const uint16_t BINS_PER_COMBINE_STEP =
        AUDIO_FFT1024_DEFERRED_BINS_PER_COMBINE_STEP;
    static const uint8_t OUTPUT_AVAILABLE_MASK = 1;
    static const uint8_t OUTPUT_BANK_SHIFT = 1;

    static_assert(
        AUDIO_BLOCK_SAMPLES == 128,
        "Deferred FFT1024 currently requires 128-sample audio blocks");
    static_assert(AUDIO_BLOCK_SAMPLES == (1U << AUDIO_BLOCK_SHIFT),
                  "AUDIO_BLOCK_SAMPLES must be a power of two");
    static_assert(BLOCKS_PER_SUB_FFT == 1 || BLOCKS_PER_SUB_FFT == 2 ||
                      BLOCKS_PER_SUB_FFT == 4,
                  "BLOCKS_PER_SUB_FFT must be 1, 2, or 4");
    static_assert(BINS_PER_COMBINE_STEP > 0 &&
                      BINS_PER_COMBINE_STEP * FRAME_BLOCK_COUNT >=
                          OUTPUT_BIN_COUNT,
                  "Final spectrum combination must complete within one frame");

    AudioAnalyzeFFT1024Deferred();
    bool available();
    float read(unsigned int binNumber);
    float read(unsigned int binFirst, unsigned int binLast);
    void windowFunction(const int16_t* newWindow);
    virtual void update(void);

    uint16_t output[OUTPUT_BIN_COUNT] __attribute__((aligned(4)));

   private:
    void capture(const audio_block_t* block);
    void processSubFFT(void);
    inline __attribute__((always_inline)) uint32_t
    combineComplexBin(uint8_t spectrumBank, uint16_t bin) const;
    uint32_t outputComplexBinForTest(uint16_t bin) const;
    void combineSpectra(void);
    void finishCaptureFrame(void);
    inline __attribute__((always_inline)) void twiddle(uint16_t index,
                                                       int16_t& cosine,
                                                       int16_t& sine) const;

    const int16_t* window;
    const int16_t* captureWindow;
    int16_t samples[2][FFT_LENGTH] __attribute__((aligned(4)));
    int16_t spectra[2][SUB_FFT_COUNT][SUB_FFT_LENGTH * 2]
        __attribute__((aligned(4)));
    uint8_t captureBank;
    uint8_t processBank;
    uint8_t spectrumWriteBank;
    uint8_t spectrumCombineBank;
    uint8_t captureBlock;
    uint8_t processedSubFFTs;
    uint16_t combinedBins;
    bool processing;
    bool combining;
    volatile uint8_t outputState;
    audio_block_t* inputQueueArray[1];
    arm_rfft_instance_q15 subFftInstance;
    friend class FFT1024GoldenTestAccess;
};

#endif