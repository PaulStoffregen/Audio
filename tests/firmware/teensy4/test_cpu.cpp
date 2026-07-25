#include "test_cpu.h"

#include <Arduino.h>

extern "C" {
volatile uint32_t renode_cycle_count_start = 0;
volatile uint32_t renode_cycle_count_override = 0;
volatile uint32_t renode_cycle_measurement_enabled = 0;
}

extern "C" __attribute__((noinline)) uint32_t begin_cycle_measurement()
{
    (void)renode_cycle_count_start;
    if (renode_cycle_measurement_enabled) return 0;
    ARM_DEMCR |= ARM_DEMCR_TRCENA;
    ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;
    return ARM_DWT_CYCCNT;
}

extern "C" __attribute__((noinline)) uint32_t end_cycle_measurement(uint32_t start)
{
    if (renode_cycle_measurement_enabled) {
        const uint32_t cycles = renode_cycle_count_override;
        renode_cycle_count_override = 0;
        return cycles;
    }
    return ARM_DWT_CYCCNT - start;
}

uint32_t beginCpuMeasurement()
{
    return begin_cycle_measurement();
}

uint32_t endCpuMeasurement(uint32_t start)
{
    return end_cycle_measurement(start);
}