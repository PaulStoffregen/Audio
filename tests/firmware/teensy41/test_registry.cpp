#include "test_registry.h"
#include "test_effect_fade.h"
#include "test_fft1024.h"
//#include "test_fft1024_deferred.h"
#include "test_fft1024_golden.h"
#include "test_fft256.h"
#include "test_smoke.h"

namespace {

const FirmwareTest Tests[] = {
    {"smoke", runSmokeTest},
    {"effect_fade", runEffectFadeTest},
    {"fft256", runFft256Test},
    {"fft256_stress", runFft256StressTest},
    {"fft1024", runFft1024Test},
    {"fft1024_stress", runFft1024StressTest},
    //{"fft1024_deferred", runFft1024DeferredTest},
    //{"fft1024_golden", runFft1024GoldenTest},
};

}

const FirmwareTest *firmwareTests(size_t &count)
{
    count = sizeof(Tests) / sizeof(Tests[0]);
    return Tests;
}