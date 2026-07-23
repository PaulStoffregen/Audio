#include "test_fft_analyzers.h"

#include "../../../analyze_fft256.h"
#include "../../../analyze_fft1024.h"
#include "test_fft_support.h"

namespace {

template<class Analyzer>
class AnalyzerAdapter : public FftAnalyzerAdapter
{
public:
    AudioStream &stream() override { return analyzer; }
    void update() override { analyzer.update(); }
    bool available() override { return analyzer.available(); }
    float read(uint32_t bin) override { return analyzer.read(bin); }

protected:
    Analyzer analyzer;
};

class Fft256Adapter : public AnalyzerAdapter<AudioAnalyzeFFT256>
{
public:
    Fft256Adapter()
    {
        analyzer.windowFunction(nullptr);
        analyzer.averageTogether(1);
    }
};

class Fft1024Adapter : public AnalyzerAdapter<AudioAnalyzeFFT1024>
{
public:
    Fft1024Adapter()
    {
        analyzer.windowFunction(nullptr);
    }
};

using Fft256Fixture = TeensyFftFixture<Fft256Adapter, 256, 128>;
using Fft1024Fixture = TeensyFftFixture<Fft1024Adapter, 1024, 512>;

Fft256Fixture &fft256Fixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft256Fixture fixture;
    return fixture;
}

Fft1024Fixture &fft1024Fixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft1024Fixture fixture;
    return fixture;
}

FirmwareCpuMetric Fft256Metrics[3];
FirmwareCpuMetric Fft1024Metrics[3];

}

FirmwareTestResult runFft256Test()
{
    return runFirmwareFftTest(fft256Fixture().testDriver(), Fft256Metrics);
}

FirmwareTestResult runFft256StressTest()
{
    return runFirmwareFftStressTest(
        fft256Fixture().testDriver(), Fft256Metrics[0]);
}

FirmwareTestResult runFft1024Test()
{
    return runFirmwareFftTest(fft1024Fixture().testDriver(), Fft1024Metrics);
}

FirmwareTestResult runFft1024StressTest()
{
    return runFirmwareFftStressTest(
        fft1024Fixture().testDriver(), Fft1024Metrics[0]);
}