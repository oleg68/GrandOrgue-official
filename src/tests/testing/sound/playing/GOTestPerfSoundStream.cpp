/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundStream.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

#include "sound/buffer/GOSoundBufferMutable.h"
#include "sound/dsp-kernels/GOSoundResample.h"
#include "sound/playing/GOSoundAudioSection.h"
#include "sound/playing/GOSoundStream.h"

#include "GOInt.h"
#include "GOMemoryPool.h"
#include "GOWave.h"
#include "GOWaveLoop.h"

#include "GOTestScope.h"

const std::string GOTestPerfSoundStream::TEST_NAME = "GOTestPerfSoundStream";

static constexpr unsigned TEST_SAMPLE_RATE = 96000;
static constexpr unsigned N_SECTION_FRAMES = 10007;
static constexpr unsigned N_OUT_CHANNELS = 2;
static constexpr unsigned FRACTION_INCREMENT
  = GOSoundResample::rateToFractionIncrement(1.0f);
static constexpr unsigned BANDLIMITED_INCREMENT = FRACTION_INCREMENT * 5 / 4;
static constexpr unsigned N_BUFFER_SIZES = 4;

namespace {

/** One ReadBlock test variant: source section parameters and its baseline. */
struct ReadBlockCase {
  const char *pName;
  GOSoundResample::InterpolationType interpolationType;
  unsigned nChannels;
  GOWave::SAMPLE_FORMAT format;
  bool isCompressed;
  const GOTestPerfSoundBufferBaseline *pBaselines;
};

} // namespace

// Format: {buffer_size, min_MItems_per_second}
static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_RAW_MONO16[]
  = {
#ifdef NDEBUG
    {32, 2100}, {128, 3100}, {512, 3400}, {2048, 3500}
#else
    {32, 390}, {128, 440}, {512, 470}, {2048, 470}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_RAW_MONO24[]
  = {
#ifdef NDEBUG
    {32, 1600}, {128, 2000}, {512, 2200}, {2048, 2300}
#else
    {32, 430}, {128, 510}, {512, 500}, {2048, 500}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_RAW_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 1900}, {128, 2800}, {512, 2800}, {2048, 3400}
#else
    {32, 430}, {128, 500}, {512, 510}, {2048, 520}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_RAW_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 1000}, {128, 1200}, {512, 1400}, {2048, 1400}
#else
    {32, 400}, {128, 480}, {512, 490}, {2048, 500}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO16[]
  = {
#ifdef NDEBUG
    {32, 2200}, {128, 3100}, {512, 3400}, {2048, 3500}
#else
    {32, 390}, {128, 420}, {512, 470}, {2048, 480}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO24[]
  = {
#ifdef NDEBUG
    {32, 400}, {128, 440}, {512, 440}, {2048, 450}
#else
    {32, 170}, {128, 170}, {512, 180}, {2048, 180}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 2000}, {128, 3100}, {512, 3200}, {2048, 3500}
#else
    {32, 440}, {128, 500}, {512, 520}, {2048, 530}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 310}, {128, 340}, {512, 340}, {2048, 350}
#else
    {32, 120}, {128, 120}, {512, 120}, {2048, 120}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO16[]
  = {
#ifdef NDEBUG
    {32, 2300}, {128, 3200}, {512, 3400}, {2048, 3500}
#else
    {32, 370}, {128, 410}, {512, 430}, {2048, 440}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO24[]
  = {
#ifdef NDEBUG
    {32, 1600}, {128, 2200}, {512, 2300}, {2048, 2300}
#else
    {32, 360}, {128, 380}, {512, 420}, {2048, 430}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 2200}, {128, 3400}, {512, 3700}, {2048, 4000}
#else
    {32, 250}, {128, 270}, {512, 270}, {2048, 280}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 1100}, {128, 1300}, {512, 1400}, {2048, 1400}
#else
    {32, 230}, {128, 250}, {512, 260}, {2048, 260}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO16[]
  = {
#ifdef NDEBUG
    {32, 2300}, {128, 3100}, {512, 3500}, {2048, 3400}
#else
    {32, 370}, {128, 420}, {512, 430}, {2048, 430}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO24[]
  = {
#ifdef NDEBUG
    {32, 330}, {128, 380}, {512, 390}, {2048, 390}
#else
    {32, 130}, {128, 130}, {512, 130}, {2048, 130}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 2200}, {128, 3400}, {512, 3900}, {2048, 4200}
#else
    {32, 250}, {128, 270}, {512, 270}, {2048, 270}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 200}, {128, 210}, {512, 210}, {2048, 220}
#else
    {32, 94}, {128, 96}, {512, 96}, {2048, 97}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO16[]
  = {
#ifdef NDEBUG
    {32, 130}, {128, 130}, {512, 130}, {2048, 130}
#else
    {32, 9}, {128, 9}, {512, 9}, {2048, 9}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO24[]
  = {
#ifdef NDEBUG
    {32, 20}, {128, 20}, {512, 20}, {2048, 20}
#else
    {32, 8}, {128, 8}, {512, 8}, {2048, 8}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 49}, {128, 49}, {512, 50}, {2048, 49}
#else
    {32, 5}, {128, 5}, {512, 5}, {2048, 5}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 12}, {128, 12}, {512, 13}, {2048, 13}
#else
    {32, 5}, {128, 5}, {512, 5}, {2048, 5}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO16[]
  = {
#ifdef NDEBUG
    {32, 130}, {128, 130}, {512, 130}, {2048, 130}
#else
    {32, 9}, {128, 9}, {512, 9}, {2048, 9}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO24[]
  = {
#ifdef NDEBUG
    {32, 81}, {128, 83}, {512, 83}, {2048, 84}
#else
    {32, 8}, {128, 9}, {512, 9}, {2048, 8}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 49}, {128, 49}, {512, 50}, {2048, 50}
#else
    {32, 5}, {128, 5}, {512, 5}, {2048, 5}
#endif
};

static constexpr GOTestPerfSoundBufferBaseline
  BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 48}, {128, 46}, {512, 49}, {2048, 49}
#else
    {32, 5}, {128, 5}, {512, 5}, {2048, 5}
#endif
};

static constexpr ReadBlockCase READ_BLOCK_CASES[] = {
  {"ReadBlockLinearRawMono16",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_LINEAR_RAW_MONO16},
  {"ReadBlockLinearRawMono24",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_LINEAR_RAW_MONO24},
  {"ReadBlockLinearRawStereo16",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_LINEAR_RAW_STEREO16},
  {"ReadBlockLinearRawStereo24",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_LINEAR_RAW_STEREO24},
  {"ReadBlockLinearCompressedMono16",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO16},
  {"ReadBlockLinearCompressedMono24",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO24},
  {"ReadBlockLinearCompressedStereo16",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO16},
  {"ReadBlockLinearCompressedStereo24",
   GOSoundResample::GO_LINEAR_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO24},
  {"ReadBlockPolyphaseRawMono16",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO16},
  {"ReadBlockPolyphaseRawMono24",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO24},
  {"ReadBlockPolyphaseRawStereo16",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO16},
  {"ReadBlockPolyphaseRawStereo24",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO24},
  {"ReadBlockPolyphaseCompressedMono16",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO16},
  {"ReadBlockPolyphaseCompressedMono24",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO24},
  {"ReadBlockPolyphaseCompressedStereo16",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO16},
  {"ReadBlockPolyphaseCompressedStereo24",
   GOSoundResample::GO_POLYPHASE_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO24},
  {"ReadBlockBandlimitedRawMono16",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO16},
  {"ReadBlockBandlimitedRawMono24",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO24},
  {"ReadBlockBandlimitedRawStereo16",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   false,
   BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO16},
  {"ReadBlockBandlimitedRawStereo24",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   false,
   BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO24},
  {"ReadBlockBandlimitedCompressedMono16",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO16},
  {"ReadBlockBandlimitedCompressedMono24",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   1,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO24},
  {"ReadBlockBandlimitedCompressedStereo16",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDSHORT_16,
   true,
   BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO16},
  {"ReadBlockBandlimitedCompressedStereo24",
   GOSoundResample::GO_BANDLIMITED_INTERPOLATION,
   2,
   GOWave::SF_SIGNEDINT24_24,
   true,
   BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO24}};

template <typename SampleT>
static std::unique_ptr<GOSoundAudioSection> create_section(
  GOMemoryPool &pool, const ReadBlockCase &readCase, int scale) {
  std::vector<SampleT> pcm(readCase.nChannels * N_SECTION_FRAMES);
  const GOWaveLoop loop = {0, N_SECTION_FRAMES - 1};
  const std::vector<GOWaveLoop> loops{loop};
  auto pSection = std::make_unique<GOSoundAudioSection>(pool);

  for (unsigned nItems = pcm.size(), itemI = 0; itemI < nItems; itemI++)
    pcm[itemI] = static_cast<SampleT>(
      (int(itemI % 100) * scale - 50 * scale) / int(readCase.nChannels));

  pSection->Setup(
    nullptr,
    nullptr,
    pcm.data(),
    readCase.format,
    readCase.nChannels,
    TEST_SAMPLE_RATE,
    N_SECTION_FRAMES,
    &loops,
    BOOL3_DEFAULT,
    readCase.isCompressed,
    0,
    0);
  return pSection;
}

void GOTestPerfSoundStream::TestPerfReadBlock() {
  std::cout << "\nPerformance test: GOSoundStream::ReadBlock\n";

  for (const ReadBlockCase &readCase : READ_BLOCK_CASES) {
    GOMemoryPool pool;
    const auto pSection = readCase.format == GOWave::SF_SIGNEDSHORT_16
      ? create_section<int16_t>(pool, readCase, 300)
      : create_section<GOInt24>(pool, readCase, 30000);
    GOSoundResample resample;
    GOSoundStream stream;
    const unsigned nIncrement = readCase.interpolationType
        == GOSoundResample::GO_BANDLIMITED_INTERPOLATION
      ? BANDLIMITED_INCREMENT
      : FRACTION_INCREMENT;

    stream.InitStream(&resample, pSection.get(), readCase.interpolationType);

    for (unsigned baselineI = 0; baselineI < N_BUFFER_SIZES; baselineI++) {
      const GOTestPerfSoundBufferBaseline &baseline
        = readCase.pBaselines[baselineI];
      const unsigned nFrames = getOpaqueSize(baseline.m_BufferSize);

      GO_DECLARE_LOCAL_SOUND_BUFFER(
        buffer, N_OUT_CHANNELS, baseline.m_BufferSize)
      GOSoundBufferMutable view(buffer.GetData(), N_OUT_CHANNELS, nFrames);

      RunAndEvaluateTest(
        readCase.pName,
        baseline,
        N_OUT_CHANNELS,
        [&stream, nIncrement, &view]() { stream.ReadBlock(nIncrement, view); });
    }
  }
}

bool GOTestPerfSoundStream::setUp() {
  m_failedTests.clear();

  std::cout << "\n========== Performance Tests for GOSoundStream ==========\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  std::cout << "Testing with " << GetNFrames() << " frames per measurement\n";
  return true;
}

void GOTestPerfSoundStream::run() {
  GO_RUN_TEST(TestPerfReadBlock())
  // It must stay here and not in tearDown(), because an exception thrown from
  // tearDown() is not counted as a test failure. Does nothing if no test was
  // run
  ReportFailedTests();
}

bool GOTestPerfSoundStream::tearDown() {
  std::cout << "\n========== Performance Tests Completed ==========\n";
  return true;
}
