#include "test_smoke.h"

#include <Arduino.h>

namespace {

constexpr unsigned long BaudRate = 115200;

bool usesUsbSerial = false;

}  // namespace

void initializeSmokeTest(bool useUsbSerial)
{
    usesUsbSerial = useUsbSerial;
    if (usesUsbSerial) {
        Serial.begin(BaudRate);
    }
    else {
        Serial1.begin(BaudRate);
    }
}

FirmwareTestResult runSmokeTest()
{
    if (usesUsbSerial) {
        if (!Serial) {
            return {"USB_SERIAL_DISCONNECTED", nullptr, 0};
        }
        return {nullptr, nullptr, 0};
    }
    if (!(IMXRT_LPUART6.CTRL & LPUART_CTRL_TE)) {
        return {"SERIAL_TX_DISABLED", nullptr, 0};
    }
    return {nullptr, nullptr, 0};
}