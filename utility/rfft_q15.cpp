#include <arm_common_tables.h>

#include "../data_rfft.h"
#include "rfft_q15.h"

namespace {

constexpr uint16_t RFFT1024Length = 1024;
constexpr uint16_t RFFT512Length = 512;
constexpr uint16_t RFFT256Length = 256;
constexpr uint16_t RFFT128Length = 128;
constexpr uint16_t RFFT1024CoefficientModifier = 1;

const arm_cfft_instance_q15 CFFT256 = {
	RFFT512Length / 2,
	twiddleCoef_256_q15,
	armBitRevIndexTable_fixed_256,
	ARMBITREVINDEXTABLE_FIXED_256_TABLE_LENGTH
};

const arm_cfft_instance_q15 CFFT512 = {
	RFFT1024Length / 2,
	twiddleCoef_512_q15,
	armBitRevIndexTable_fixed_512,
	ARMBITREVINDEXTABLE_FIXED_512_TABLE_LENGTH
};

const arm_cfft_instance_q15 CFFT128 = {
	RFFT256Length / 2,
	twiddleCoef_128_q15,
	armBitRevIndexTable_fixed_128,
	ARMBITREVINDEXTABLE_FIXED_128_TABLE_LENGTH
};

const arm_cfft_instance_q15 CFFT64 = {
	RFFT128Length / 2,
	twiddleCoef_64_q15,
	armBitRevIndexTable_fixed_64,
	ARMBITREVINDEXTABLE_FIXED_64_TABLE_LENGTH
};

}

const AudioRFFTQ15Config AudioRFFTQ15Config1024 = {
	RFFT1024Length,
	RFFT1024CoefficientModifier,
	&CFFT512
};

const AudioRFFTQ15Config AudioRFFTQ15Config512 = {
	RFFT512Length,
	RFFT1024Length / RFFT512Length,
	&CFFT256
};

const AudioRFFTQ15Config AudioRFFTQ15Config256 = {
	RFFT256Length,
	RFFT1024Length / RFFT256Length,
	&CFFT128
};

const AudioRFFTQ15Config AudioRFFTQ15Config128 = {
	RFFT128Length,
	RFFT1024Length / RFFT128Length,
	&CFFT64
};

void AudioRFFTQ15Init(arm_rfft_instance_q15 &instance,
	const AudioRFFTQ15Config &config)
{
	instance.fftLenReal = config.fftLength;
	instance.ifftFlagR = 0;
	instance.bitReverseFlagR = 1;
	instance.twidCoefRModifier = config.coefficientModifier;
	instance.pTwiddleAReal = const_cast<q15_t *>(AudioRFFTRealCoefA1024);
	instance.pTwiddleBReal = const_cast<q15_t *>(AudioRFFTRealCoefB1024);
	instance.pCfft = config.cfft;
}