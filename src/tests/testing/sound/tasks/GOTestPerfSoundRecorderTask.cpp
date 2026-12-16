/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundRecorderTask.h"

#include <iostream>
#include <string>

#include "sound/tasks/GOSoundRecorderTask.h"

#include "GOInt.h"
#include "GOSoundBufferTaskTestImpl.h"
#include "GOTestScope.h"

const std::string GOTestPerfSoundRecorderTask::TEST_NAME
  = "GOTestPerfSoundRecorderTask";

static constexpr unsigned TEST_SAMPLE_RATE = 96000;
static constexpr unsigned N_CHANNELS = 2;
static constexpr unsigned N_BUFFER_SIZES = 4;

// Baselines were measured on 2026-12-16 per case in six consecutive runs on
// local (Intel i7-8700K), one verification run, and one GitHub Actions CI
// run (run 49886164018), for Release and Debug separately. Each baseline is
// 90% (-10% margin) of the worst valid observation in its series, rounded
// down to two significant figures (buffers-refactoring.md, section 6.0).
// Format: {buffer_size, min_MItems_per_second}.
static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_8BIT[] = {
#ifdef NDEBUG
  {32, 560},   // 560 MItems/s (lowered: min observed 626.3, -10%)
  {128, 780},  // 780 MItems/s (lowered: min observed 876.2, -10%)
  {512, 970},  // 970 MItems/s (lowered: min observed 1081.9, -10%)
  {2048, 990}, // 990 MItems/s (lowered: min observed 1100.7, -10%)
#else

  {32, 890},    // 890 MItems/s (debug, lowered: min observed 991.3, -10%)
  {128, 1000},  // 1000 MItems/s (debug, lowered: min observed 1159.4, -10%)
  {512, 1100},  // 1100 MItems/s (debug, lowered: min observed 1276.7, -10%)
  {2048, 1100}, // 1100 MItems/s (debug, lowered: min observed 1290.5, -10%)
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_16BIT[] = {
#ifdef NDEBUG
  {32, 1600},   // 1600 MItems/s (lowered: min observed 1809.5, -10%)
  {128, 1900},  // 1900 MItems/s (lowered: min observed 2145.8, -10%)
  {512, 2000},  // 2000 MItems/s (lowered: min observed 2300.5, -10%)
  {2048, 1800}, // 1800 MItems/s (lowered: min observed 2092.3, -10%)
#else

  {32, 1000},   // 1000 MItems/s (debug, lowered: min observed 1152.7, -10%)
  {128, 1000},  // 1000 MItems/s (debug, lowered: min observed 1216.2, -10%)
  {512, 1200},  // 1200 MItems/s (debug, lowered: min observed 1360.0, -10%)
  {2048, 1200}, // 1200 MItems/s (debug, lowered: min observed 1337.7, -10%)
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_24BIT[] = {
#ifdef NDEBUG
  {32, 760},   // 760 MItems/s (lowered: min observed 852.0, -10%)
  {128, 830},  // 830 MItems/s (lowered: min observed 930.2, -10%)
  {512, 790},  // 790 MItems/s (lowered: min observed 888.1, -10%)
  {2048, 850}, // 850 MItems/s (lowered: min observed 954.1, -10%)
#else

  {32, 300},   // 300 MItems/s (debug, lowered: min observed 344.4, -10%)
  {128, 320},  // 320 MItems/s (debug, lowered: min observed 360.9, -10%)
  {512, 320},  // 320 MItems/s (debug, lowered: min observed 362.8, -10%)
  {2048, 320}, // 320 MItems/s (debug, lowered: min observed 365.6, -10%)
#endif
};

static constexpr GOTestPerfSoundBufferBaseline BASELINE_CONVERT_DATA_FLOAT[] = {
#ifdef NDEBUG
  {32, 2700},   // 2700 MItems/s (lowered: min observed 3052.8, -10%)
  {128, 2800},  // 2800 MItems/s (lowered: min observed 3215.1, -10%)
  {512, 2800},  // 2800 MItems/s (lowered: min observed 3214.6, -10%)
  {2048, 2800}, // 2800 MItems/s (lowered: min observed 3186.6, -10%)
#else

  {32, 1500},   // 1500 MItems/s (debug, lowered: min observed 1692.5, -10%)
  {128, 1600},  // 1600 MItems/s (debug, lowered: min observed 1833.4, -10%)
  {512, 1700},  // 1700 MItems/s (debug, lowered: min observed 1993.9, -10%)
  {2048, 1900}, // 1900 MItems/s (debug, lowered: min observed 2141.0, -10%)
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
    GOSoundBufferTaskTestImpl stub(N_CHANNELS, nFrames);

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
