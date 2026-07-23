#ifndef TESTS_FIRMWARE_TEENSY41_TEST_CPU_H
#define TESTS_FIRMWARE_TEENSY41_TEST_CPU_H

#include <stdint.h>

uint32_t beginCpuMeasurement();
uint32_t endCpuMeasurement(uint32_t start);

#endif