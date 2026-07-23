#ifndef data_rfft_h_
#define data_rfft_h_

#include <stdint.h>

#define AUDIO_RFFT_COEFFICIENT_COUNT_1024 1024

#ifdef __cplusplus
extern "C" {
#endif

extern const int16_t AudioRFFTRealCoefA1024[AUDIO_RFFT_COEFFICIENT_COUNT_1024];
extern const int16_t AudioRFFTRealCoefB1024[AUDIO_RFFT_COEFFICIENT_COUNT_1024];

#ifdef __cplusplus
}
#endif

#endif