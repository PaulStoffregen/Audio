#ifndef TESTS_FIRMWARE_TEENSY41_TEST_REGISTRY_H
#define TESTS_FIRMWARE_TEENSY41_TEST_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

#include "../../common/test_metrics.h"

struct FirmwareCpuMetric
{
    const char *stage;
    CpuStatistics statistics;
};

struct FirmwareTestResult
{
    const char *failure;
    const FirmwareCpuMetric *cpuMetrics;
    size_t cpuMetricCount;
};

enum FirmwareTestRequirement : uint8_t
{
    FirmwareTestNone = 0,
    FirmwareTestPhysicalHardware = 1,
};

struct FirmwareTest
{
    const char *name;
    FirmwareTestResult (*run)();
    uint8_t requirements;
};

const FirmwareTest *firmwareTests(size_t &count);

#endif