#include "test_fft1024_golden.h"

#include "../../../analyze_fft1024.h"
#include "../../../analyze_fft1024_deferred.h"
#include "fft1024_golden_data.h"
#include "test_fft_support.h"

class FFT1024GoldenTestAccess
{
public:
    static uint32_t complex(const AudioAnalyzeFFT1024 &analyzer, uint16_t bin)
    {
        return reinterpret_cast<const uint32_t *>(analyzer.buffer)[bin];
    }

    static uint32_t complex(
        const AudioAnalyzeFFT1024Deferred &analyzer,
        uint16_t bin)
    {
        return analyzer.outputComplexBinForTest(bin);
    }
};

namespace {

constexpr uint16_t MaximumNormalPythonError = 3;
constexpr uint16_t MaximumDeferredPythonError = 6;
constexpr uint16_t MaximumAnalyzerError = 4;
constexpr uint32_t ComponentCount =
    FFT1024GoldenFrameCount * FFT1024GoldenBinCount * 2;
constexpr uint8_t DrainFrameCount = 2;

struct ErrorMetrics
{
    uint32_t maximum = 0;

    void add(int16_t actual, int16_t expected)
    {
        const int32_t difference = static_cast<int32_t>(actual) - expected;
        const uint32_t absolute = difference < 0 ? -difference : difference;
        if (absolute > maximum) maximum = absolute;
    }

    bool acceptable(uint16_t maximumError) const
    {
        return maximum <= maximumError;
    }
};

int16_t component(uint32_t complex, uint8_t componentIndex)
{
    return componentIndex == 0
        ? static_cast<int16_t>(complex)
        : static_cast<int16_t>(complex >> 16);
}

void compareNormalFrame(
    const AudioAnalyzeFFT1024 &analyzer,
    uint16_t frame,
    int16_t *savedSpectrum,
    ErrorMetrics &pythonError)
{
    for (uint16_t bin = 0; bin < FFT1024GoldenBinCount; ++bin) {
        const uint32_t actual = FFT1024GoldenTestAccess::complex(analyzer, bin);
        const uint32_t offset =
            (frame * FFT1024GoldenBinCount + bin) * 2;
        for (uint8_t part = 0; part < 2; ++part) {
            const int16_t value = component(actual, part);
            savedSpectrum[offset + part] = value;
            pythonError.add(value, FFT1024GoldenSpectrum[offset + part]);
        }
    }
}

void compareDeferredFrame(
    const AudioAnalyzeFFT1024Deferred &analyzer,
    uint16_t frame,
    const int16_t *normalSpectrum,
    ErrorMetrics &pythonError,
    ErrorMetrics &normalError)
{
    for (uint16_t bin = 0; bin < FFT1024GoldenBinCount; ++bin) {
        const uint32_t actual = FFT1024GoldenTestAccess::complex(analyzer, bin);
        const uint32_t offset =
            (frame * FFT1024GoldenBinCount + bin) * 2;
        for (uint8_t part = 0; part < 2; ++part) {
            const int16_t value = component(actual, part);
            pythonError.add(value, FFT1024GoldenSpectrum[offset + part]);
            normalError.add(value, normalSpectrum[offset + part]);
        }
    }
}

bool goldenSpectrumStressesEveryBin()
{
    const uint32_t minimumPower =
        FFT1024GoldenMinimumBinMagnitude * FFT1024GoldenMinimumBinMagnitude;
    for (uint16_t frame = 0; frame < FFT1024GoldenFrameCount; ++frame) {
        for (uint16_t bin = 0; bin < FFT1024GoldenBinCount; ++bin) {
            const uint32_t offset =
                (frame * FFT1024GoldenBinCount + bin) * 2;
            const int32_t real = FFT1024GoldenSpectrum[offset];
            const int32_t imaginary = FFT1024GoldenSpectrum[offset + 1];
            if (static_cast<uint32_t>(real * real + imaginary * imaginary) <
                    minimumPower) {
                return false;
            }
            if (bin != 0 &&
                    (real == 0 || imaginary == 0)) {
                return false;
            }
        }
    }
    return true;
}

class Fft1024GoldenFixture
{
public:
    Fft1024GoldenFixture()
        : connected(normalConnection.connect(source, normal) == 0 &&
              deferredConnection.connect(source, deferred) == 0)
    {
        FftBlockSource::initializePool(pool, 16);
        normal.windowFunction(nullptr);
        deferred.windowFunction(nullptr);
    }

    audio_block_t pool[16];
    int16_t normalSpectrum[ComponentCount];
    FftBlockSource source;
    AudioAnalyzeFFT1024 normal;
    AudioAnalyzeFFT1024Deferred deferred;
    AudioConnection normalConnection;
    AudioConnection deferredConnection;
    bool connected;
};

Fft1024GoldenFixture &fixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft1024GoldenFixture instance;
    return instance;
}

}

FirmwareTestResult runFft1024GoldenTest()
{
    if (!goldenSpectrumStressesEveryBin()) {
        return {"GOLDEN_BIN_COVERAGE", nullptr, 0};
    }
    Fft1024GoldenFixture &test = fixture();
    if (!test.connected) return {"CONNECTION", nullptr, 0};
    const int16_t zeroBlock[AUDIO_BLOCK_SAMPLES] = {};

    ErrorMetrics normalPython;
    ErrorMetrics deferredPython;
    ErrorMetrics normalDeferred;
    uint16_t normalFrame = 0;
    uint16_t deferredFrame = 0;
    const uint16_t totalBlocks =
        (FFT1024GoldenFrameCount + DrainFrameCount) *
        (FFT1024GoldenLength / AUDIO_BLOCK_SAMPLES);

    for (uint16_t block = 0; block < totalBlocks; ++block) {
        const uint32_t sampleOffset = block * AUDIO_BLOCK_SAMPLES;
        const int16_t *samples = sampleOffset <
                FFT1024GoldenFrameCount * FFT1024GoldenLength
            ? FFT1024GoldenInput + sampleOffset
            : zeroBlock;
        if (!test.source.emit(samples)) return {"ALLOCATE", nullptr, 0};
        test.normal.update();
        test.deferred.update();

        if (test.normal.available()) {
            if (((block + 1) & 7) == 0 &&
                    normalFrame < FFT1024GoldenFrameCount) {
                compareNormalFrame(
                    test.normal,
                    normalFrame++,
                    test.normalSpectrum,
                    normalPython);
            }
        }
        if (test.deferred.available() &&
                deferredFrame < FFT1024GoldenFrameCount) {
            compareDeferredFrame(
                test.deferred,
                deferredFrame++,
                test.normalSpectrum,
                deferredPython,
                normalDeferred);
        }
    }

    if (normalFrame != FFT1024GoldenFrameCount) {
        return {"NORMAL_FRAME_COUNT", nullptr, 0};
    }
    if (deferredFrame != FFT1024GoldenFrameCount) {
        return {"DEFERRED_FRAME_COUNT", nullptr, 0};
    }
    if (!normalPython.acceptable(MaximumNormalPythonError)) {
        return {"NORMAL_PYTHON_COMPLEX", nullptr, 0};
    }
    if (!deferredPython.acceptable(MaximumDeferredPythonError)) {
        return {"DEFERRED_PYTHON_COMPLEX", nullptr, 0};
    }
    if (!normalDeferred.acceptable(MaximumAnalyzerError)) {
        return {"ANALYZER_COMPLEX", nullptr, 0};
    }
    return {nullptr, nullptr, 0};
}
