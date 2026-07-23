#include <Arduino.h>

#include "test_smoke.h"
#include "test_registry.h"

namespace {

void writePolled(const char *text)
{
    while (*text != '\0') {
        while (!(IMXRT_LPUART6.STAT & LPUART_STAT_TDRE)) {
        }
        IMXRT_LPUART6.DATA = static_cast<uint8_t>(*text++);
    }
}

void writeLine(const char *text)
{
    writePolled(text);
    writePolled("\r\n");
}

void writeUnsigned(uint32_t value)
{
    char digits[10];
    size_t count = 0;
    do {
        digits[count++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);
    while (count != 0) {
        char digit[] = {digits[--count], '\0'};
        writePolled(digit);
    }
}

void writeCycleCounts(const char *testName, const FirmwareTestResult &result)
{
    for (size_t index = 0; index < result.cycleCount; ++index) {
        writePolled("TEST_CYCLES:");
        writePolled(testName);
        writePolled(":");
        writePolled(result.cycleCounts[index].stage);
        writePolled(":");
        writeUnsigned(result.cycleCounts[index].cycles);
        writePolled("\r\n");
    }
}

[[noreturn]] void stop()
{
    while (true) {
        __asm__ volatile("wfi");
    }
}

[[noreturn]] void runTests()
{
    size_t count = 0;
    const FirmwareTest *tests = firmwareTests(count);
    for (size_t index = 0; index < count; ++index) {
        const FirmwareTestResult result = tests[index].run();
        writeCycleCounts(tests[index].name, result);
        if (result.failure) {
            writePolled("TEST_FAIL:");
            writePolled(tests[index].name);
            writePolled(":");
            writeLine(result.failure);
            stop();
        }
        writePolled("TEST_PASS:");
        writeLine(tests[index].name);
    }

    writeLine("TEENSY_TESTS_OK");
    stop();
}

}

extern "C" FASTRUN __attribute__((used, noreturn)) void renode_test_main()
{
    __disable_irq();
    initializeSmokeTest();
    runTests();
}

void setup()
{
    initializeSmokeTest();
    runTests();
}

void loop() {}