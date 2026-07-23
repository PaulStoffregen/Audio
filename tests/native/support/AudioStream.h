#ifndef TEST_SUPPORT_AUDIO_STREAM_H
#define TEST_SUPPORT_AUDIO_STREAM_H

#include <stddef.h>
#include <stdint.h>

#define AUDIO_BLOCK_SAMPLES 128
#define AUDIO_SAMPLE_RATE_EXACT 44117.64706f

typedef struct audio_block_struct {
    int16_t data[AUDIO_BLOCK_SAMPLES];
} audio_block_t;

class AudioStream
{
public:
    AudioStream(uint8_t inputCount, audio_block_t **inputQueue)
        : inputCount_(inputCount), inputQueue_(inputQueue)
    {
        for (uint8_t index = 0; index < inputCount_; ++index) {
            inputQueue_[index] = nullptr;
        }
    }

    virtual ~AudioStream() = default;
    virtual void update() = 0;

    void testQueueInput(audio_block_t *block)
    {
        inputQueue_[0] = block;
    }

    void testClearTransmission()
    {
        transmittedBlock_ = nullptr;
    }

    audio_block_t *testTransmittedBlock() const
    {
        return transmittedBlock_;
    }

    unsigned int testReleaseCount() const
    {
        return releaseCount_;
    }

protected:
    audio_block_t *receiveReadOnly()
    {
        return takeInput();
    }

    audio_block_t *receiveWritable()
    {
        return takeInput();
    }

    void transmit(audio_block_t *block, uint8_t = 0)
    {
        transmittedBlock_ = block;
    }

    void release(audio_block_t *)
    {
        ++releaseCount_;
    }

private:
    audio_block_t *takeInput()
    {
        audio_block_t *block = inputQueue_[0];
        inputQueue_[0] = nullptr;
        return block;
    }

    uint8_t inputCount_;
    audio_block_t **inputQueue_;
    audio_block_t *transmittedBlock_ = nullptr;
    unsigned int releaseCount_ = 0;
};

#endif