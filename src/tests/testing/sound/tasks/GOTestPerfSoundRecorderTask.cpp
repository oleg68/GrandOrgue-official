/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundRecorderTask.h"

#include <iostream>
#include <string>
#include <vector>

#include "sound/tasks/GOSoundBufferTaskBase.h"
#include "sound/tasks/GOSoundRecorderTask.h"

#include "GOInt.h"
#include "GOTestScope.h"

namespace {

/** A stub GOSoundBufferTaskBase output with a fixed channel count and
 * caller-chosen frame count. */
class StubBufferTask : public GOSoundBufferTaskBase {
public:
  StubBufferTask(unsigned nChannels, unsigned nFrames)
    : GOSoundBufferTaskBase(PRIORITY_AUDIOGROUP, false, nChannels, nFrames) {}

  bool DoRun(GOSchedulerThread *) override { return true; }
  void EnsureBufferReady(bool, GOSchedulerThread * = nullptr) override {}
};

} // namespace

const std::string GOTestPerfSoundRecorderTask::TEST_NAME
  = "GOTestPerfSoundRecorderTask";

static constexpr unsigned TEST_SAMPLE_RATE = 96000;
static constexpr unsigned N_CHANNELS = 2;
static constexpr unsigned N_BUFFER_SIZES = 4;

// Format: {buffer_size, min_MItems_per_second}
static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_8BIT[] = {
#ifdef NDEBUG
  {32, 880}, {128, 940}, {512, 960}, {2048, 980}
#else
  {32, 900}, {128, 960}, {512, 1000}, {2048, 1100}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_16BIT[] = {
#ifdef NDEBUG
  {32, 1600}, {128, 2400}, {512, 2600}, {2048, 2600}
#else
  {32, 990}, {128, 1000}, {512, 1100}, {2048, 1100}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_24BIT[] = {
#ifdef NDEBUG
  {32, 760}, {128, 830}, {512, 820}, {2048, 840}
#else
  {32, 320}, {128, 370}, {512, 380}, {2048, 380}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_FLOAT[] = {
#ifdef NDEBUG
  {32, 2800}, {128, 3500}, {512, 3500}, {2048, 3400}
#else
  {32, 1400}, {128, 1500}, {512, 1700}, {2048, 1700}
#endif
};

template <class SampleT>
void GOTestPerfSoundRecorderTask::TestPerfConvertDataFormat(
  const std::string &functionName,
  const GOTestPerfSoundBufferBaseline *pBaselines) {
  std::cout << "\nPerformance test: " << functionName << "\n";

  for (unsigned baselineI = 0; baselineI < N_BUFFER_SIZES; baselineI++) {
    const GOTestPerfSoundBufferBaseline &baseline = pBaselines[baselineI];
    const unsigned nFrames = getOpaqueSize(baseline.m_BufferSize);
    StubBufferTask stub(N_CHANNELS, nFrames);

    for (unsigned channelI = 0; channelI < N_CHANNELS; channelI++) {
      float *pData = stub.GetChannelBuffer(channelI).GetData();

      for (unsigned frameI = 0; frameI < nFrames; frameI++)
        pData[frameI] = (frameI % 2) ? -0.5f : 0.5f;
    }

    GOSoundRecorderTask recorder;

    recorder.SetSampleRate(TEST_SAMPLE_RATE);
    recorder.SetOutputs({&stub}, nFrames);

    RunAndEvaluateTest(functionName, baseline, N_CHANNELS, [&recorder]() {
      recorder.ConvertData<SampleT>();
    });
  }
}

void GOTestPerfSoundRecorderTask::TestPerfConvertData() {
  TestPerfConvertDataFormat<GOInt8>(
    "ConvertData8Bit", BASELINE_CONVERT_DATA_8BIT);
  TestPerfConvertDataFormat<GOInt16LE>(
    "ConvertData16Bit", BASELINE_CONVERT_DATA_16BIT);
  TestPerfConvertDataFormat<GOInt24LE>(
    "ConvertData24Bit", BASELINE_CONVERT_DATA_24BIT);
  TestPerfConvertDataFormat<float>(
    "ConvertDataFloat", BASELINE_CONVERT_DATA_FLOAT);
}

bool GOTestPerfSoundRecorderTask::setUp() {
  m_failedTests.clear();

  std::cout
    << "\n========== Performance Tests for GOSoundRecorderTask ==========\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  std::cout << "Testing with " << GetNFrames() << " frames per measurement\n";
  return true;
}

void GOTestPerfSoundRecorderTask::run() {
  GO_RUN_TEST(TestPerfConvertData())
  // It must stay here and not in tearDown(), because an exception thrown from
  // tearDown() is not counted as a test failure. Does nothing if no test was
  // run
  ReportFailedTests();
}

bool GOTestPerfSoundRecorderTask::tearDown() {
  std::cout << "\n========== Performance Tests Completed ==========\n";
  return true;
}
