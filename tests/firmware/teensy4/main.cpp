#include <Arduino.h>
#include <AudioStream.h>

#include "test_registry.h"
#include "test_smoke.h"


namespace {

enum class TestTransport {
    Lpuart6,
    Usb,
};

TestTransport transport = TestTransport::Lpuart6;

void writeLine(const char* text);

void writePolled(const char* text)
{
    if (transport == TestTransport::Usb) {
        Serial.write(text);
        return;
    }
    while (*text != '\0') {
        while (!(IMXRT_LPUART6.STAT & LPUART_STAT_TDRE)) {
        }
        IMXRT_LPUART6.DATA = static_cast<uint8_t>(*text++);
    }
}

bool waitForHostRunCommand()
{
    constexpr uint32_t TimeoutMilliseconds = 30000;
    constexpr uint32_t ReadyIntervalMilliseconds = 250;
    const uint32_t startedAt = millis();
    uint32_t lastReadyAt = startedAt - ReadyIntervalMilliseconds;
    char command[4] = {};
    uint8_t commandLength = 0;
    while (millis() - startedAt < TimeoutMilliseconds) {
        const uint32_t now = millis();
        if (now - lastReadyAt >= ReadyIntervalMilliseconds) {
            writeLine("TEENSY_TESTS_READY");
            lastReadyAt = now;
        }
        while (Serial.available()) {
            const char value = static_cast<char>(Serial.read());
            if (value == '\n' || value == '\r') {
                if (commandLength == 3 && command[0] == 'R' &&
                    command[1] == 'U' && command[2] == 'N') {
                    return true;
                }
                commandLength = 0;
            }
            else if (commandLength < sizeof(command) - 1) {
                command[commandLength++] = value;
            }
            else {
                commandLength = 0;
            }
        }
    }
    return false;
}

void writeLine(const char* text)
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

uint32_t blockLoadBasisPoints(uint32_t cycles)
{
    const float load = static_cast<float>(cycles) *
                       (AUDIO_SAMPLE_RATE_EXACT * 10000.0f) /
                       (static_cast<float>(F_CPU) * AUDIO_BLOCK_SAMPLES);
    return static_cast<uint32_t>(load + 0.5f);
}

void writeLoad(uint32_t cycles)
{
    const uint32_t basisPoints = blockLoadBasisPoints(cycles);
    writeUnsigned(basisPoints / 100);
    writePolled(".");
    const uint32_t fractional = basisPoints % 100;
    if (fractional < 10) writePolled("0");
    writeUnsigned(fractional);
}

void writeCpuMetrics(const char* testName, const FirmwareTestResult& result)
{
    for (size_t index = 0; index < result.cpuMetricCount; ++index) {
        const FirmwareCpuMetric& metric = result.cpuMetrics[index];
        writePolled("TEST_CPU:");
        writePolled(testName);
        writePolled(":");
        writePolled(metric.stage);
        writePolled(":avg=");
        writeUnsigned(metric.statistics.averageCycles);
        writePolled(" [");
        writeLoad(metric.statistics.averageCycles);
        writePolled("%]:peak=");
        writeUnsigned(metric.statistics.peakCycles);
        writePolled(" [");
        writeLoad(metric.statistics.peakCycles);
        writePolled("%]");
        writePolled("\r\n");
    }
}

[[noreturn]] void stop()
{
    while (true) {
        __asm__ volatile("wfi");
    }
}

[[noreturn]] void runTests(uint8_t capabilities)
{
    size_t count = 0;
    const FirmwareTest* tests = firmwareTests(count);
    for (size_t index = 0; index < count; ++index) {
        writePolled("TEST_RUN:");
        writeLine(tests[index].name);
        if ((tests[index].requirements & capabilities) !=
            tests[index].requirements) {
            writePolled("TEST_SKIP:");
            writePolled(tests[index].name);
            writeLine(":PHYSICAL_HARDWARE");
            continue;
        }
        const FirmwareTestResult result = tests[index].run();
        writeCpuMetrics(tests[index].name, result);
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

}  // namespace

extern "C" FASTRUN __attribute__((used, noreturn)) void renode_test_main()
{
    __disable_irq();
    initializeSmokeTest(false);
    runTests(FirmwareTestNone);
}

void setup()
{
    transport = TestTransport::Usb;
    initializeSmokeTest(true);
    if (!waitForHostRunCommand()) {
        writeLine("TEST_FAIL:transport:RUN_TIMEOUT");
        stop();
    }
    runTests(FirmwareTestPhysicalHardware);
}

void loop() {}