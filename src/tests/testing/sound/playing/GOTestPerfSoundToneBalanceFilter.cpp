/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundToneBalanceFilter.h"

#include <cstdint>
#include <iostream>
#include <vector>

#include "sound/buffer/GOSoundBufferMutable.h"
#include "sound/playing/GOSoundToneBalanceFilter.h"

#include "GOTestScope.h"

const std::string GOTestPerfSoundToneBalanceFilter::TEST_NAME
  = "GOTestPerfSoundToneBalanceFilter";

static constexpr unsigned TEST_SAMPLE_RATE = 96000;
static constexpr unsigned N_CHANNELS = 2;
static constexpr int8_t TONE_BALANCE_VALUE = -50;

// Format: {buffer_size, min_MItems_per_second}
static constexpr GOTestPerfSoundBufferBaseline BASELINE_PROCESS_BUFFER[] = {
#ifdef NDEBUG
  {32, 200}, {128, 200}, {512, 200}, {2048, 200}
#else
  {32, 200}, {128, 200}, {512, 200}, {2048, 200}
#endif
};

void GOTestPerfSoundToneBalanceFilter::TestPerfProcessBuffer() {
  std::cout << "\nPerformance test: GOSoundToneBalanceFilter::ProcessBuffer\n";

  GOSoundToneBalanceFilter filter;

  filter.SetSamplerate(TEST_SAMPLE_RATE);
  filter.Init(TONE_BALANCE_VALUE);

  for (const GOTestPerfSoundBufferBaseline &baseline :
       BASELINE_PROCESS_BUFFER) {
    const unsigned nFrames = getOpaqueSize(baseline.m_BufferSize);
    std::vector<float> data(nFrames * N_CHANNELS, 1.0f);
    GOSoundBufferMutable buffer(data.data(), N_CHANNELS, nFrames);
    GOSoundToneBalanceFilter::State state;

    state.EnsureCoeffs(filter.GetCoeffs());
    RunAndEvaluateTest(
      "ProcessBuffer", baseline, N_CHANNELS, [&state, &buffer]() {
        state.ProcessBuffer(buffer);
      });
  }
}

bool GOTestPerfSoundToneBalanceFilter::setUp() {
  m_failedTests.clear();

  std::cout << "\n========== Performance Tests for GOSoundToneBalanceFilter "
               "==========\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  std::cout << "Testing with " << GetNFrames() << " frames per measurement\n";
  return true;
}

void GOTestPerfSoundToneBalanceFilter::run() {
  GO_RUN_TEST(TestPerfProcessBuffer())
  // It must stay here and not in tearDown(), because an exception thrown from
  // tearDown() is not counted as a test failure. Does nothing if no test was
  // run
  ReportFailedTests();
}

bool GOTestPerfSoundToneBalanceFilter::tearDown() {
  std::cout << "\n========== Performance Tests Completed ==========\n";
  return true;
}
