#include "test_fft_analyzers.h"

#include "../../../analyze_fft1024.h"
#include "../../../analyze_fft1024_deferred.h"
#include "../../../analyze_fft256.h"
#include "test_fft_support.h"


namespace {

template <class Analyzer>
class AnalyzerAdapter : public FftAnalyzerAdapter {
   public:
    AudioStream& stream() override { return analyzer; }
    void update() override { analyzer.update(); }
    bool available() override { return analyzer.available(); }
    float read(uint32_t bin) override { return analyzer.read(bin); }

   protected:
    Analyzer analyzer;
};

class Fft256Adapter : public AnalyzerAdapter<AudioAnalyzeFFT256> {
   public:
    Fft256Adapter()
    {
        analyzer.windowFunction(nullptr);
        analyzer.averageTogether(1);
    }
};

class Fft1024Adapter : public AnalyzerAdapter<AudioAnalyzeFFT1024> {
   public:
    Fft1024Adapter() { analyzer.windowFunction(nullptr); }
};

class Fft1024DeferredAdapter
    : public AnalyzerAdapter<AudioAnalyzeFFT1024Deferred> {
   public:
    Fft1024DeferredAdapter() { analyzer.windowFunction(nullptr); }
};

using Fft256Fixture = TeensyFftFixture<Fft256Adapter, 256, 128>;
using Fft1024Fixture = TeensyFftFixture<Fft1024Adapter, 1024, 512>;
using Fft1024DeferredFixture =
    TeensyFftFixture<Fft1024DeferredAdapter, 1024, 512, 3>;

Fft256Fixture& fft256Fixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft256Fixture fixture;
    return fixture;
}

Fft1024Fixture& fft1024Fixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft1024Fixture fixture;
    return fixture;
}

Fft1024DeferredFixture& fft1024DeferredFixture()
{
    // AudioStream instances remain globally registered for firmware lifetime.
    static Fft1024DeferredFixture fixture;
    return fixture;
}

FirmwareCpuMetric Fft256Metric;
FirmwareCpuMetric Fft1024Metric;
FirmwareCpuMetric Fft1024DeferredMetric;

}  // namespace

FirmwareTestResult runFft256SineTest()
{
    return runFirmwareFftSineTest(fft256Fixture().testDriver(), Fft256Metric);
}

FirmwareTestResult runFft256MultisineTest()
{
    return runFirmwareFftMultisineTest(fft256Fixture().testDriver(),
                                       Fft256Metric);
}

FirmwareTestResult runFft256SawtoothTest()
{
    return runFirmwareFftSawtoothTest(fft256Fixture().testDriver(),
                                      Fft256Metric);
}

FirmwareTestResult runFft256StressTest()
{
    return runFirmwareFftStressTest(fft256Fixture().testDriver(), Fft256Metric);
}

FirmwareTestResult runFft1024SineTest()
{
    return runFirmwareFftSineTest(fft1024Fixture().testDriver(), Fft1024Metric);
}

FirmwareTestResult runFft1024MultisineTest()
{
    return runFirmwareFftMultisineTest(fft1024Fixture().testDriver(),
                                       Fft1024Metric);
}

FirmwareTestResult runFft1024SawtoothTest()
{
    return runFirmwareFftSawtoothTest(fft1024Fixture().testDriver(),
                                      Fft1024Metric);
}

FirmwareTestResult runFft1024StressTest()
{
    return runFirmwareFftStressTest(fft1024Fixture().testDriver(),
                                    Fft1024Metric);
}

FirmwareTestResult runFft1024DeferredSineTest()
{
    return runFirmwareFftSineTest(fft1024DeferredFixture().testDriver(),
                                  Fft1024DeferredMetric);
}

FirmwareTestResult runFft1024DeferredMultisineTest()
{
    return runFirmwareFftMultisineTest(fft1024DeferredFixture().testDriver(),
                                       Fft1024DeferredMetric);
}

FirmwareTestResult runFft1024DeferredSawtoothTest()
{
    return runFirmwareFftSawtoothTest(fft1024DeferredFixture().testDriver(),
                                      Fft1024DeferredMetric);
}

FirmwareTestResult runFft1024DeferredStressTest()
{
    return runFirmwareFftStressTest(fft1024DeferredFixture().testDriver(),
                                    Fft1024DeferredMetric);
}