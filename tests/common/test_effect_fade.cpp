#include "test_effect_fade.h"

FadeTestDriver::~FadeTestDriver() = default;

const char* runEffectFadeTest(FadeTestDriver& driver)
{
    if (!driver.ready()) return "SETUP";

    const uint32_t sampleCount = driver.sampleCount();
    if (sampleCount == 0) return "SAMPLE_COUNT";

    if (!driver.processBlock(12345)) return "PASS_THROUGH_INPUT";
    if (!driver.received()) return "PASS_THROUGH_MISSING";
    for (uint32_t index = 0; index < sampleCount; ++index) {
        if (driver.sample(index) != 12345) return "PASS_THROUGH_VALUE";
    }

    driver.fadeOut(1);
    if (!driver.processBlock(16000)) return "FADE_OUT_INPUT";
    if (!driver.received()) return "FADE_OUT_MISSING";
    if (driver.sample(0) <= driver.sample(sampleCount - 1))
        return "FADE_OUT_RANGE";
    if (driver.sample(sampleCount - 1) != 0) return "FADE_OUT_END";
    for (uint32_t index = 1; index < sampleCount; ++index) {
        if (driver.sample(index) > driver.sample(index - 1))
            return "FADE_OUT_ORDER";
    }

    driver.resetToFull();
    driver.moveToSilence();
    driver.fadeIn(1);
    if (!driver.processBlock(12000)) return "FADE_IN_INPUT";
    if (!driver.received()) return "FADE_IN_MISSING";
    if (driver.sample(0) >= driver.sample(sampleCount - 1))
        return "FADE_IN_RANGE";
    if (driver.sample(sampleCount - 1) < 11999) return "FADE_IN_END";
    for (uint32_t index = 1; index < sampleCount; ++index) {
        if (driver.sample(index) < driver.sample(index - 1))
            return "FADE_IN_ORDER";
    }

    driver.fadeOut(0);
    if (!driver.processBlock(8000)) return "ZERO_DURATION_INPUT";
    if (!driver.received()) return "ZERO_DURATION_MISSING";
    if (driver.sample(sampleCount - 1) != 0) return "ZERO_DURATION_END";
    if (!driver.processBlock(8000)) return "ZERO_DURATION_SECOND_INPUT";
    if (driver.received()) return "ZERO_DURATION_SILENCE";

    driver.resetToFull();
    driver.fadeOut(1);
    driver.updateWithoutInput();
    if (!driver.processBlock(10000)) return "NO_INPUT_BLOCK";
    if (driver.received()) return "NO_INPUT_PROGRESS";
    if (!driver.memoryBalanced()) return "BLOCK_LEAK";

    return nullptr;
}