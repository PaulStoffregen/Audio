#include <Arduino.h>
#include <AudioStream.h>

#include "../../../effect_fade.h"
#include "../../common/test_effect_fade.h"
#include "test_effect_fade.h"

namespace {

class BlockSource : public AudioStream
{
public:
    BlockSource() : AudioStream(0, nullptr) {}

    static void initializePool(audio_block_t *pool, unsigned int count)
    {
        update_setup();
        initialize_memory(pool, count);
        update_stop();
    }

    bool emit(int16_t value)
    {
        audio_block_t *block = allocate();
        if (!block) {
            return false;
        }
        for (int16_t &sample : block->data) {
            sample = value;
        }
        transmit(block);
        release(block);
        return true;
    }

    void update() override {}
};

class BlockSink : public AudioStream
{
public:
    BlockSink() : AudioStream(1, inputQueue), received(false) {}

    void update() override
    {
        received = false;
        audio_block_t *block = receiveReadOnly();
        if (!block) {
            return;
        }
        for (uint32_t index = 0; index < AUDIO_BLOCK_SAMPLES; ++index) {
            samples[index] = block->data[index];
        }
        received = true;
        release(block);
    }

    bool received;
    int16_t samples[AUDIO_BLOCK_SAMPLES];

private:
    audio_block_t *inputQueue[1];
};

class TeensyFadeDriver : public FadeTestDriver
{
public:
    TeensyFadeDriver()
    {
        BlockSource::initializePool(pool, 4);
        connectionsReady = sourceToFade.connect(source, fade) == 0;
        connectionsReady = connectionsReady && fadeToSink.connect(fade, sink) == 0;
    }

    bool ready() const override { return connectionsReady; }
    uint32_t sampleCount() const override { return AUDIO_BLOCK_SAMPLES; }

    bool processBlock(int16_t value) override
    {
        if (!source.emit(value)) {
            return false;
        }
        fade.update();
        sink.update();
        return true;
    }

    void fadeIn(uint32_t milliseconds) override { fade.fadeIn(milliseconds); }
    void fadeOut(uint32_t milliseconds) override { fade.fadeOut(milliseconds); }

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

    void updateWithoutInput() override { fade.update(); }
    bool received() const override { return sink.received; }
    int16_t sample(uint32_t index) const override { return sink.samples[index]; }
    bool memoryBalanced() const override { return AudioMemoryUsage() == 0; }

private:
    audio_block_t pool[4];
    BlockSource source;
    AudioEffectFade fade;
    BlockSink sink;
    AudioConnection sourceToFade;
    AudioConnection fadeToSink;
    bool connectionsReady = false;
};

}

FirmwareTestResult runEffectFadeTest()
{
    static TeensyFadeDriver driver;
    return {runEffectFadeTest(driver), nullptr, 0};
}