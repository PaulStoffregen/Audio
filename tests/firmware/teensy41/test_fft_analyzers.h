#ifndef TESTS_FIRMWARE_TEENSY41_TEST_FFT_ANALYZERS_H
#define TESTS_FIRMWARE_TEENSY41_TEST_FFT_ANALYZERS_H

#include "test_registry.h"

FirmwareTestResult runFft256Test();
FirmwareTestResult runFft256StressTest();
FirmwareTestResult runFft1024Test();
FirmwareTestResult runFft1024StressTest();
FirmwareTestResult runFft1024DeferredTest();
FirmwareTestResult runFft1024DeferredStressTest();

#endif