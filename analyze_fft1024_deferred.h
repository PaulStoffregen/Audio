/* Audio Library for Teensy 3.X
 * Copyright (c) 2014, Paul Stoffregen, paul@pjrc.com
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

class FFT1024GoldenTestAccess;

class AudioAnalyzeFFT1024Deferred : public AudioStream
{
public:
	static const uint8_t AudioBlockShift = 7;
	static const uint8_t FFTLengthShift = 10;
	static const uint16_t FFTLength = 1024;
	static const uint16_t FFTLengthMask = FFTLength - 1;
	static const uint16_t OutputBinCount = FFTLength >> 1;
	static const uint8_t FrameBlockCount = FFTLength >> AudioBlockShift;
	static const uint8_t BlocksPerSubFFT =
		AUDIO_FFT1024_DEFERRED_BLOCKS_PER_SUBFFT;
	static const uint8_t BlocksPerSubFFTShift = BlocksPerSubFFT == 4 ? 2 :
		BlocksPerSubFFT == 2 ? 1 : 0;
	static const uint8_t SubFFTLengthShift =
		AudioBlockShift + BlocksPerSubFFTShift;
	static const uint16_t SubFFTLength = 1U << SubFFTLengthShift;
	static const uint16_t SubFFTLengthMask = SubFFTLength - 1;
	static const uint8_t SubFFTCountShift =
		FFTLengthShift - SubFFTLengthShift;
	static const uint8_t SubFFTCount = 1U << SubFFTCountShift;
	static const uint8_t SubFFTCountMask = SubFFTCount - 1;
	static const uint16_t BinsPerCombineStep =
		AUDIO_FFT1024_DEFERRED_BINS_PER_COMBINE_STEP;
	static const uint8_t OutputAvailableMask = 1;
	static const uint8_t OutputBankShift = 1;

	static_assert(AUDIO_BLOCK_SAMPLES == 128,
		"Deferred FFT1024 currently requires 128-sample audio blocks");
	static_assert(AUDIO_BLOCK_SAMPLES == (1U << AudioBlockShift),
		"AudioBlockShift must match AUDIO_BLOCK_SAMPLES");
	static_assert(BlocksPerSubFFT == 1 || BlocksPerSubFFT == 2 ||
		BlocksPerSubFFT == 4,
		"BlocksPerSubFFT must be 1, 2, or 4");
	static_assert(BinsPerCombineStep > 0 &&
		BinsPerCombineStep * FrameBlockCount >= OutputBinCount,
		"Final spectrum combination must complete within one frame");

	AudioAnalyzeFFT1024Deferred();
	bool available();
	float read(unsigned int binNumber);
	float read(unsigned int binFirst, unsigned int binLast);
	void windowFunction(const int16_t *newWindow);
	virtual void update(void);

	uint16_t output[OutputBinCount] __attribute__ ((aligned (4)));

private:
	void capture(const audio_block_t *block);
	void processSubFFT(void);
	inline __attribute__((always_inline)) uint32_t combineComplexBin(
		uint8_t spectrumBank, uint16_t bin) const;
	uint32_t outputComplexBinForTest(uint16_t bin) const;
	void combineSpectra(void);
	void finishCaptureFrame(void);
	inline __attribute__((always_inline)) void twiddle(uint16_t index,
		int16_t &cosine, int16_t &sine) const;

	const int16_t *window;
	const int16_t *captureWindow;
	int16_t samples[2][FFTLength] __attribute__ ((aligned (4)));
	int16_t spectra[2][SubFFTCount][SubFFTLength * 2]
		__attribute__ ((aligned (4)));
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
	audio_block_t *inputQueueArray[1];
	arm_rfft_instance_q15 subFftInstance;
	friend class FFT1024GoldenTestAccess;
};

#endif