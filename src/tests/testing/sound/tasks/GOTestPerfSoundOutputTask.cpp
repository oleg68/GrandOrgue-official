/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundOutputTask.h"

#include <iostream>
#include <vector>

#include "sound/tasks/GOSoundBufferTaskBase.h"
#include "sound/tasks/GOSoundOutputTask.h"

#include "GOTestScope.h"

namespace {

/** A stub GOSoundBufferTaskBase input with a fixed channel count and
 * caller-chosen frame count. */
class StubBufferTask : public GOSoundBufferTaskBase {
public:
  StubBufferTask(unsigned nChannels, unsigned nFrames)
    : GOSoundBufferTaskBase(PRIORITY_AUDIOGROUP, false, nChannels, nFrames) {}

  bool DoRun(GOSchedulerThread *) override { return true; }
  void EnsureBufferReady(bool, GOSchedulerThread * = nullptr) override {}
};

} // namespace

const std::string GOTestPerfSoundOutputTask::TEST_NAME
  = "GOTestPerfSoundOutputTask";

static constexpr unsigned N_CHANNELS = 2;

// Format: {buffer_size, min_MItems_per_second}
static constexpr GOTestPerfSoundBufferBaseline BASELINE_RUN[] = {
#ifdef NDEBUG
  {32, 570}, {128, 1400}, {512, 2200}, {2048, 2500}
#else
  {32, 180}, {128, 270}, {512, 320}, {2048, 340}
#endif
};

void GOTestPerfSoundOutputTask::TestPerfRun() {
  std::cout << "\nPerformance test: GOSoundOutputTask::Run\n";

  for (const GOTestPerfSoundBufferBaseline &baseline : BASELINE_RUN) {
    const unsigned nFrames = getOpaqueSize(baseline.m_BufferSize);
    StubBufferTask input(N_CHANNELS, nFrames);

    for (unsigned channelI = 0; channelI < N_CHANNELS; channelI++) {
      float *pData = input.GetChannelBuffer(channelI).GetData();

      for (unsigned frameI = 0; frameI < nFrames; frameI++)
        pData[frameI] = channelI == 0 ? 2.0f : -2.0f;
    }

    GOSoundOutputTask output(N_CHANNELS, {1.0f, 0.0f, 0.0f, 1.0f}, nFrames);

    output.SetOutputs({&input});

    RunAndEvaluateTest("Run", baseline, N_CHANNELS, [&output]() {
      output.NewRound();
      output.Run();
    });
  }
}

bool GOTestPerfSoundOutputTask::setUp() {
  m_failedTests.clear();

  std::cout
    << "\n========== Performance Tests for GOSoundOutputTask ==========\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  std::cout << "Testing with " << GetNFrames() << " frames per measurement\n";
  return true;
}

void GOTestPerfSoundOutputTask::run() {
  GO_RUN_TEST(TestPerfRun())
  // It must stay here and not in tearDown(), because an exception thrown from
  // tearDown() is not counted as a test failure. Does nothing if no test was
  // run
  ReportFailedTests();
}

bool GOTestPerfSoundOutputTask::tearDown() {
  std::cout << "\n========== Performance Tests Completed ==========\n";
  return true;
}
