#ifndef rfft_q15_h_
#define rfft_q15_h_

#include <Arduino.h>
#include <AudioStream.h>
#include <arm_math.h>
#include <stdint.h>

struct AudioRFFTQ15Config
{
	uint16_t fftLength;
	uint16_t coefficientModifier;
	const arm_cfft_instance_q15 *cfft;
};

extern const AudioRFFTQ15Config AudioRFFTQ15Config1024;
extern const AudioRFFTQ15Config AudioRFFTQ15Config512;
extern const AudioRFFTQ15Config AudioRFFTQ15Config256;
extern const AudioRFFTQ15Config AudioRFFTQ15Config128;

void AudioRFFTQ15Init(arm_rfft_instance_q15 &instance,
	const AudioRFFTQ15Config &config);

__attribute__((unused))
static void AudioRFFTQ15CopyAudioBlock(int16_t *destination,
	const int16_t *source, const int16_t *window)
{
	if (window) {
		for (int i=0; i < AUDIO_BLOCK_SAMPLES; i++) {
			destination[i] = ((int32_t)source[i] * window[i]) >> 15;
		}
	} else {
		for (int i=0; i < AUDIO_BLOCK_SAMPLES; i++) {
			destination[i] = source[i];
		}
	}
}

#endif