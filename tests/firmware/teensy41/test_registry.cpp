#include "test_registry.h"
#include "test_effect_fade.h"
#include "test_fft_analyzers.h"
#include "test_fft1024_golden.h"
#include "test_smoke.h"

namespace {

const FirmwareTest Tests[] = {
    {"smoke", runSmokeTest, FirmwareTestNone},
    {"effect_fade", runEffectFadeTest, FirmwareTestNone},
    {"fft256.sine", runFft256SineTest, FirmwareTestNone},
    {"fft256.multisine", runFft256MultisineTest, FirmwareTestNone},
    {"fft256.sawtooth", runFft256SawtoothTest, FirmwareTestNone},
    {"fft256_stress", runFft256StressTest, FirmwareTestPhysicalHardware},
    {"fft1024.sine", runFft1024SineTest, FirmwareTestNone},
    {"fft1024.multisine", runFft1024MultisineTest, FirmwareTestNone},
    {"fft1024.sawtooth", runFft1024SawtoothTest, FirmwareTestNone},
    {"fft1024_stress", runFft1024StressTest, FirmwareTestPhysicalHardware},
    {"fft1024_deferred.sine", runFft1024DeferredSineTest,
        FirmwareTestNone},
    {"fft1024_deferred.multisine", runFft1024DeferredMultisineTest,
        FirmwareTestNone},
    {"fft1024_deferred.sawtooth", runFft1024DeferredSawtoothTest,
        FirmwareTestNone},
    {"fft1024_deferred_stress", runFft1024DeferredStressTest,
        FirmwareTestPhysicalHardware},
    {"fft1024_golden", runFft1024GoldenTest, FirmwareTestPhysicalHardware},
};

}

const FirmwareTest *firmwareTests(size_t &count)
{
    count = sizeof(Tests) / sizeof(Tests[0]);
    return Tests;
}