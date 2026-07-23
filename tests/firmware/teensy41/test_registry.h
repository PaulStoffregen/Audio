#ifndef TESTS_FIRMWARE_TEENSY41_TEST_REGISTRY_H
#define TESTS_FIRMWARE_TEENSY41_TEST_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

struct FirmwareCycleCount
{
    const char *stage;
    uint32_t cycles;
};

struct FirmwareTestResult
{
    const char *failure;
    const FirmwareCycleCount *cycleCounts;
    size_t cycleCount;
};

struct FirmwareTest
{
    const char *name;
    FirmwareTestResult (*run)();
};

const FirmwareTest *firmwareTests(size_t &count);

#endif