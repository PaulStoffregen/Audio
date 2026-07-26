#ifndef TESTS_COMMON_TEST_EFFECT_FADE_H
#define TESTS_COMMON_TEST_EFFECT_FADE_H

#include <stdint.h>

class FadeTestDriver {
   public:
    virtual ~FadeTestDriver();

    virtual bool ready() const = 0;
    virtual uint32_t sampleCount() const = 0;
    virtual bool processBlock(int16_t value) = 0;
    virtual void fadeIn(uint32_t milliseconds) = 0;
    virtual void fadeOut(uint32_t milliseconds) = 0;
    virtual void resetToFull() = 0;
    virtual void moveToSilence() = 0;
    virtual void updateWithoutInput() = 0;
    virtual bool received() const = 0;
    virtual int16_t sample(uint32_t index) const = 0;
    virtual bool memoryBalanced() const = 0;
};

const char* runEffectFadeTest(FadeTestDriver& driver);

#endif