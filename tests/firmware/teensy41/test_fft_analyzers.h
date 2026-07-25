#ifndef TESTS_FIRMWARE_TEENSY41_TEST_FFT_ANALYZERS_H
#define TESTS_FIRMWARE_TEENSY41_TEST_FFT_ANALYZERS_H

#include "test_registry.h"

FirmwareTestResult runFft256SineTest();
FirmwareTestResult runFft256MultisineTest();
FirmwareTestResult runFft256SawtoothTest();
FirmwareTestResult runFft256StressTest();
FirmwareTestResult runFft1024SineTest();
FirmwareTestResult runFft1024MultisineTest();
FirmwareTestResult runFft1024SawtoothTest();
FirmwareTestResult runFft1024StressTest();
FirmwareTestResult runFft1024DeferredSineTest();
FirmwareTestResult runFft1024DeferredMultisineTest();
FirmwareTestResult runFft1024DeferredSawtoothTest();
FirmwareTestResult runFft1024DeferredStressTest();

#endif