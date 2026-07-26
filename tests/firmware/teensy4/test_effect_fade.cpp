#include "../../common/test_effect_fade.h"

#include <Arduino.h>
#include <AudioStream.h>

#include "../../../effect_fade.h"
#include "test_cpu.h"
#include "test_effect_fade.h"


namespace {

class BlockSource : public AudioStream {
   public:
    BlockSource() : AudioStream(0, nullptr) {}

    static void initializePool(audio_block_t* pool, unsigned int count)
    {
        update_setup();
        initialize_memory(pool, count);
        update_stop();
    }

    bool emit(int16_t value)
    {
        audio_block_t* block = allocate();
        if (!block) {
            return false;
        }
        for (int16_t& sample : block->data) {
            sample = value;
        }
        transmit(block);
        release(block);
        return true;
    }

    void update() override {}
};

class BlockSink : public AudioStream {
   public:
    BlockSink() : AudioStream(1, inputQueue), received(false) {}

    void update() override
    {
        received = false;
        audio_block_t* block = receiveReadOnly();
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
    audio_block_t* inputQueue[1];
};

class TeensyFadeDriver : public FadeTestDriver {
   public:
    TeensyFadeDriver()
    {
        BlockSource::initializePool(pool, 4);
        connectionsReady = sourceToFade.connect(source, fade) == 0;
        connectionsReady =
            connectionsReady && fadeToSink.connect(fade, sink) == 0;
    }

    bool ready() const override { return connectionsReady; }
    uint32_t sampleCount() const override { return AUDIO_BLOCK_SAMPLES; }

    bool processBlock(int16_t value) override
    {
        if (!source.emit(value)) {
            return false;
        }
        updateFade();
        sink.update();
        return true;
    }

    void fadeIn(uint32_t milliseconds) override { fade.fadeIn(milliseconds); }
    void fadeOut(uint32_t milliseconds) override { fade.fadeOut(milliseconds); }

    void resetToFull() override
    {
        fade.fadeIn(0);
        updateFade();
    }

    void moveToSilence() override
    {
        fade.fadeOut(0);
        updateFade();
    }

    void updateWithoutInput() override { updateFade(); }
    bool received() const override { return sink.received; }
    int16_t sample(uint32_t index) const override
    {
        return sink.samples[index];
    }
    bool memoryBalanced() const override { return AudioMemoryUsage() == 0; }
    CpuStatistics cpuStatistics() const { return cpuCycles.statistics(); }

   private:
    void updateFade()
    {
        const uint32_t cycleStart = beginCpuMeasurement();
        fade.update();
        cpuCycles.add(endCpuMeasurement(cycleStart));
    }

    audio_block_t pool[4];
    BlockSource source;
    AudioEffectFade fade;
    BlockSink sink;
    AudioConnection sourceToFade;
    AudioConnection fadeToSink;
    bool connectionsReady = false;
    CpuStatisticsAccumulator cpuCycles;
};

}  // namespace

FirmwareTestResult runEffectFadeTest()
{
    static TeensyFadeDriver driver;
    static FirmwareCpuMetric metric;
    const char* failure = runEffectFadeTest(driver);
    metric = {"update", driver.cpuStatistics()};
    return {failure, &metric, 1};
}