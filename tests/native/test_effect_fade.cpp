#include "test_effect_fade.h"

#include <stdint.h>

#include "../../effect_fade.h"
#include "../common/test_effect_fade.h"

class NativeFadeDriver : public FadeTestDriver
{
public:
    bool ready() const override
    {
        return true;
    }

    uint32_t sampleCount() const override
    {
        return AUDIO_BLOCK_SAMPLES;
    }

    bool processBlock(int16_t value) override
    {
        for (int16_t &sampleValue : block.data) {
            sampleValue = value;
        }
        fade.testClearTransmission();
        fade.testQueueInput(&block);
        ++processedBlocks;
        fade.update();
        blockReceived = fade.testTransmittedBlock() == &block;
        return true;
    }

    void fadeIn(uint32_t milliseconds) override
    {
        fade.fadeIn(milliseconds);
    }

    void fadeOut(uint32_t milliseconds) override
    {
        fade.fadeOut(milliseconds);
    }

    void resetToFull() override
    {
        fade.fadeIn(0);
        fade.update();
    }

    void moveToSilence() override
    {
        fade.fadeOut(0);
        fade.update();
    }

    void updateWithoutInput() override
    {
        fade.update();
    }

    bool received() const override
    {
        return blockReceived;
    }

    int16_t sample(uint32_t index) const override
    {
        return block.data[index];
    }

    bool memoryBalanced() const override
    {
        return fade.testReleaseCount() == processedBlocks;
    }

private:
    AudioEffectFade fade;
    audio_block_t block{};
    unsigned int processedBlocks = 0;
    bool blockReceived = false;
};

const char *runEffectFadeTest()
{
    NativeFadeDriver driver;
    return runEffectFadeTest(driver);
}