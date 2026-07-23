#ifndef TESTS_FIRMWARE_TEENSY41_TEST_SMOKE_H
#define TESTS_FIRMWARE_TEENSY41_TEST_SMOKE_H

#include "test_registry.h"

void initializeSmokeTest(bool useUsbSerial);
FirmwareTestResult runSmokeTest();

#endif