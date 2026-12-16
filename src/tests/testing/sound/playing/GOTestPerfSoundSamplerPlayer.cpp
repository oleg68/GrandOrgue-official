/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundSamplerPlayer.h"

#include <iostream>
#include <vector>

#include "sound/buffer/GOSoundBufferMutable.h"
#include "sound/dsp-kernels/GOSoundResample.h"
#include "sound/playing/GOSoundAudioSection.h"
#include "sound/playing/GOSoundSampler.h"
#include "sound/playing/GOSoundSamplerPlayer.h"

#include "GOMemoryPool.h"

#include "../providers/GOSoundSineProviderTestImpl.h"
#include "../tasks/GOSoundWindchestGroupTestFixture.h"
#include "GOTestScope.h"

const std::string GOTestPerfSoundSamplerPlayer::TEST_NAME
  = "GOTestPerfSoundSamplerPlayer";

static constexpr unsigned TEST_SAMPLE_RATE = 96000;
static constexpr unsigned N_OUT_CHANNELS = 2;
static constexpr unsigned N_VELOCITY = 80;
static constexpr float TEST_AMPLITUDE = 1.0f;

// Format: {buffer_size, min_MItems_per_second}
static constexpr GOTestPerfSoundBufferBaseline BASELINE_PROCESS_SAMPLER[] = {
#ifdef NDEBUG
  {32, 710}, {128, 1000}, {512, 950}, {2048, 970}
#else
  {32, 230}, {128, 240}, {512, 200}, {2048, 280}
#endif
};

void GOTestPerfSoundSamplerPlayer::TestPerfProcessSampler() {
  std::cout << "\nPerformance test: GOSoundSamplerPlayer::ProcessSampler\n";

  GOMemoryPool pool;
  GOSoundSineProviderTestImpl provider;

  provider.Create(pool, 50);

  GOSoundWindchestGroupTestFixture fixture;
  const GOSoundAudioSection *pSection = provider.GetAttack(N_VELOCITY, 0);
  GOSoundResample resample;
  GOSoundSampler sampler{};

  sampler.p_SoundProvider = &provider;
  sampler.stream.InitStream(
    &resample, pSection, GOSoundResample::GO_LINEAR_INTERPOLATION);
  sampler.InitResamplerIncrement(
    provider.GetTuning(),
    GOSoundResample::rateToFractionIncrement(
      provider.GetTuning() * pSection->GetSampleRate() / TEST_SAMPLE_RATE));
  sampler.fader.Setup(
    provider.GetGain() * pSection->GetNormGain(),
    provider.GetVelocityVolume(N_VELOCITY));
  sampler.InitVolumeFactor(provider.GetGain());
  sampler.velocity = N_VELOCITY;
  sampler.time = fixture.player.GetTime();

  for (const GOTestPerfSoundBufferBaseline &baseline :
       BASELINE_PROCESS_SAMPLER) {
    const unsigned nFrames = getOpaqueSize(baseline.m_BufferSize);
    std::vector<float> data(nFrames * N_OUT_CHANNELS);
    GOSoundBufferMutable buffer(data.data(), N_OUT_CHANNELS, nFrames);

    RunAndEvaluateTest(
      "ProcessSampler",
      baseline,
      N_OUT_CHANNELS,
      [&fixture, &sampler, &buffer]() {
        // ProcessSampler() mixes into the buffer, so clear it before every
        // call, as the windchest task does with its local buffer; the clear
        // is part of the measured time, like the refill in the fader tests.
        buffer.FillWithSilence();
        fixture.player.ProcessSampler(sampler, TEST_AMPLITUDE, buffer);
      });
  }
}

bool GOTestPerfSoundSamplerPlayer::setUp() {
  m_failedTests.clear();

  std::cout
    << "\n========== Performance Tests for GOSoundSamplerPlayer ==========\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  std::cout << "Testing with " << GetNFrames() << " frames per measurement\n";
  return true;
}

void GOTestPerfSoundSamplerPlayer::run() {
  GO_RUN_TEST(TestPerfProcessSampler())
  // It must stay here and not in tearDown(), because an exception thrown from
  // tearDown() is not counted as a test failure. Does nothing if no test was
  // run
  ReportFailedTests();
}

bool GOTestPerfSoundSamplerPlayer::tearDown() {
  std::cout << "\n========== Performance Tests Completed ==========\n";
  return true;
}
