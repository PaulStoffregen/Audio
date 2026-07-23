#include "test_registry.h"
#include "test_effect_fade.h"
#include "test_fft_analyzers.h"
#include "test_fft1024_golden.h"
#include "test_smoke.h"

namespace {

const FirmwareTest Tests[] = {
    {"smoke", runSmokeTest, FirmwareTestNone},
    {"effect_fade", runEffectFadeTest, FirmwareTestNone},
    {"fft256", runFft256Test, FirmwareTestNone},
    {"fft256_stress", runFft256StressTest, FirmwareTestPhysicalHardware},
    {"fft1024", runFft1024Test, FirmwareTestNone},
    {"fft1024_stress", runFft1024StressTest, FirmwareTestPhysicalHardware},
    {"fft1024_deferred", runFft1024DeferredTest, FirmwareTestNone},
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