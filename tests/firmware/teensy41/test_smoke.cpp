#include "test_smoke.h"

#include <Arduino.h>

namespace {

constexpr unsigned long BaudRate = 115200;

}

void initializeSmokeTest()
{
    Serial1.begin(BaudRate);
}

FirmwareTestResult runSmokeTest()
{
    if (!(IMXRT_LPUART6.CTRL & LPUART_CTRL_TE)) {
        return {"SERIAL_TX_DISABLED", nullptr, 0};
    }
    return {nullptr, nullptr, 0};
}