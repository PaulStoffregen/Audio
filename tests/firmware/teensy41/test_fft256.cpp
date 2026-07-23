#include "test_fft256.h"

#include "../../../analyze_fft256.h"
#include "../../common/test_fft.h"
#include "test_fft_support.h"
#include "../../../utility/dspinst.h"
#include "../../../utility/sqrt_integer.h"

namespace {

class Fft256AnalyzerAdapter : public FftAnalyzerAdapter
{
public:
    Fft256AnalyzerAdapter()
    {
        analyzer.windowFunction(nullptr);
        analyzer.averageTogether(1);
    }

    AudioStream &stream() override { return analyzer; }
    void update() override { analyzer.update(); }
    bool available() override { return analyzer.available(); }
    float read(uint32_t bin) override { return analyzer.read(bin); }
    bool validate(const int16_t *samples, const float *, uint32_t count) override
    {
        int16_t legacyBuffer[512] __attribute__((aligned(4)));
        for (uint32_t index = 0; index < 256; ++index) {
            legacyBuffer[index * 2] = samples[index];
            legacyBuffer[index * 2 + 1] = 0;
        }

        arm_cfft_radix4_instance_q15 legacyFft;
        arm_cfft_radix4_init_q15(&legacyFft, 256, 0, 1);
        arm_cfft_radix4_q15(&legacyFft, legacyBuffer);
        uint32_t maximumDifference = 0;
        for (uint32_t bin = 0; bin < count; ++bin) {
            const uint32_t complex = reinterpret_cast<uint32_t *>(legacyBuffer)[bin];
            const uint32_t magnitudeSquared =
                multiply_16tx16t_add_16bx16b(complex, complex);
            const uint16_t legacyMagnitude = sqrt_uint32_approx(magnitudeSquared);
            const uint16_t magnitude = analyzer.output[bin];
            const uint16_t difference = magnitude > legacyMagnitude
                ? magnitude - legacyMagnitude
                : legacyMagnitude - magnitude;
            if (difference > maximumDifference) {
                maximumDifference = difference;
            }
        }
        return maximumDifference <= 4;
    }

private:
    AudioAnalyzeFFT256 analyzer;
};

FirmwareCycleCount CycleCounts[] = {
    {"sine", 0},
    {"multisine", 0},
    {"sawtooth", 0},
};

}

FirmwareTestResult runFft256Test()
{
    audio_block_t pool[12];
    FftBlockSource::initializePool(pool, 12);
    FftBlockSource source;
    Fft256AnalyzerAdapter analyzer;
    TeensyFftDriver driver(source, analyzer, 256, 128);
    FftCycleCounts cycles{};
    const char *failure = runFftTest(driver, cycles);
    CycleCounts[0].cycles = cycles.sine;
    CycleCounts[1].cycles = cycles.multisine;
    CycleCounts[2].cycles = cycles.sawtooth;
    return {failure, CycleCounts, 3};
}