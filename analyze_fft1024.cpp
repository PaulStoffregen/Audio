/* Audio Library for Teensy 3.X
 * Copyright (c) 2014, Paul Stoffregen, paul@pjrc.com
 *
 * Development of this audio library was funded by PJRC.COM, LLC by sales of
 * Teensy and Audio Adaptor boards.  Please support PJRC's efforts to develop
 * open source software by purchasing Teensy or other PJRC products.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice, development funding notice, and this permission
 * notice shall be included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <Arduino.h>
#include "analyze_fft1024.h"
#include "sqrt_integer.h"
#include "utility/dspinst.h"
#include "utility/rfft_q15.h"

void AudioAnalyzeFFT1024::init(void)
{
	AudioRFFTQ15Init(fft_inst, AudioRFFTQ15Config1024);
}

void AudioAnalyzeFFT1024::update(void)
{
	audio_block_t *block;

	block = receiveReadOnly();
	if (!block) return;

#if defined(__ARM_ARCH_7EM__)
	blocklist[state] = block;
	if (state >= HopBlockCount) {
		const uint8_t overlap = state - HopBlockCount;
		AudioRFFTQ15CopyAudioBlock(input + overlap * AUDIO_BLOCK_SAMPLES,
			blocklist[overlap]->data,
			window ? window + overlap * AUDIO_BLOCK_SAMPLES : NULL);
	}
	AudioRFFTQ15CopyAudioBlock(input + state * AUDIO_BLOCK_SAMPLES, block->data,
		window ? window + state * AUDIO_BLOCK_SAMPLES : NULL);

	if (++state == BlockCount) {
		if (windowChanged) {
			for (uint8_t i=0; i < BlockCount; i++) {
				AudioRFFTQ15CopyAudioBlock(input + i * AUDIO_BLOCK_SAMPLES,
					blocklist[i]->data,
					window ? window + i * AUDIO_BLOCK_SAMPLES : NULL);
			}
			windowChanged = false;
		}
		arm_rfft_q15(&fft_inst, input, buffer);
		// TODO: support averaging multiple copies
		for (int i=0; i < OutputBinCount; i++) {
			uint32_t tmp = *((uint32_t *)buffer + i); // real & imag
			uint32_t magsq = multiply_16tx16t_add_16bx16b(tmp, tmp);
			output[i] = sqrt_uint32_approx(magsq);
		}
		outputflag = true;
		for (uint8_t i=0; i < HopBlockCount; i++) {
			release(blocklist[i]);
			blocklist[i] = blocklist[i + HopBlockCount];
		}
		state = HopBlockCount;
	}
#else
	release(block);
#endif
}


