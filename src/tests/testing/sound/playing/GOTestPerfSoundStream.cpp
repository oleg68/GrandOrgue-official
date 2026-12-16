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

using Baseline = GOTestPerfSoundBufferBaseline;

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

// Baselines were measured on 2026-12-16 per case in six consecutive runs on
// local (Intel i7-8700K), one verification run, and one GitHub Actions CI
// run (run 49886164018), for Release and Debug separately. Each baseline is
// 90% (-10% margin) of the worst valid observation in its series, rounded
// down to two significant figures (buffers-refactoring.md, section 6.0).
// Format: {buffer_size, min_MItems_per_second}.
static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 2300},   // 2300 MItems/s (lowered: min observed 2562.8, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3517.4, -10%)
  {512, 3400},  // 3400 MItems/s (lowered: min observed 3877.0, -10%)
  {2048, 3600}, // 3600 MItems/s (lowered: min observed 4000.6, -10%)
#else

  {32, 410},   // 410 MItems/s (debug, lowered: min observed 463.3, -10%)
  {128, 440},  // 440 MItems/s (debug, lowered: min observed 492.7, -10%)
  {512, 470},  // 470 MItems/s (debug, lowered: min observed 531.3, -10%)
  {2048, 480}, // 480 MItems/s (debug, lowered: min observed 540.1, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 1600},   // 1600 MItems/s (lowered: min observed 1858.7, -10%)
  {128, 2100},  // 2100 MItems/s (lowered: min observed 2432.1, -10%)
  {512, 2400},  // 2400 MItems/s (lowered: min observed 2720.7, -10%)
  {2048, 2400}, // 2400 MItems/s (lowered: min observed 2721.1, -10%)
#else

  {32, 420},   // 420 MItems/s (debug, lowered: min observed 472.4, -10%)
  {128, 530},  // 530 MItems/s (debug, lowered: min observed 592.5, -10%)
  {512, 530},  // 530 MItems/s (debug, lowered: min observed 595.9, -10%)
  {2048, 540}, // 540 MItems/s (debug, lowered: min observed 609.5, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 2100},   // 2100 MItems/s (lowered: min observed 2430.5, -10%)
  {128, 3200},  // 3200 MItems/s (lowered: min observed 3606.1, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3975.5, -10%)
  {2048, 3800}, // 3800 MItems/s (lowered: min observed 4252.1, -10%)
#else

  {32, 470},   // 470 MItems/s (debug, lowered: min observed 529.8, -10%)
  {128, 540},  // 540 MItems/s (debug, lowered: min observed 609.9, -10%)
  {512, 570},  // 570 MItems/s (debug, lowered: min observed 637.6, -10%)
  {2048, 580}, // 580 MItems/s (debug, lowered: min observed 648.4, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 1100},   // 1100 MItems/s (lowered: min observed 1293.7, -10%)
  {128, 1300},  // 1300 MItems/s (lowered: min observed 1470.5, -10%)
  {512, 1300},  // 1300 MItems/s (lowered: min observed 1517.6, -10%)
  {2048, 1300}, // 1300 MItems/s (lowered: min observed 1538.5, -10%)
#else

  {32, 420},   // 420 MItems/s (debug, lowered: min observed 467.4, -10%)
  {128, 480},  // 480 MItems/s (debug, lowered: min observed 542.0, -10%)
  {512, 540},  // 540 MItems/s (debug, lowered: min observed 606.7, -10%)
  {2048, 520}, // 520 MItems/s (debug, lowered: min observed 584.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO16[] = {
#ifdef NDEBUG
  {32, 2400},   // 2400 MItems/s (lowered: min observed 2679.7, -10%)
  {128, 3200},  // 3200 MItems/s (lowered: min observed 3562.5, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3915.5, -10%)
  {2048, 3600}, // 3600 MItems/s (lowered: min observed 4045.8, -10%)
#else

  {32, 400},   // 400 MItems/s (debug, lowered: min observed 451.8, -10%)
  {128, 440},  // 440 MItems/s (debug, lowered: min observed 496.3, -10%)
  {512, 490},  // 490 MItems/s (debug, lowered: min observed 552.2, -10%)
  {2048, 490}, // 490 MItems/s (debug, lowered: min observed 546.4, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO24[] = {
#ifdef NDEBUG
  {32, 420},   // 420 MItems/s (lowered: min observed 474.9, -10%)
  {128, 470},  // 470 MItems/s (lowered: min observed 522.8, -10%)
  {512, 420},  // 420 MItems/s (lowered: min observed 475.1, -10%)
  {2048, 470}, // 470 MItems/s (lowered: min observed 525.3, -10%)
#else

  {32, 180},   // 180 MItems/s (debug, lowered: min observed 208.8, -10%)
  {128, 190},  // 190 MItems/s (debug, lowered: min observed 216.4, -10%)
  {512, 190},  // 190 MItems/s (debug, lowered: min observed 219.5, -10%)
  {2048, 190}, // 190 MItems/s (debug, lowered: min observed 217.5, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO16[] = {
#ifdef NDEBUG
  {32, 2000},   // 2000 MItems/s (lowered: min observed 2270.0, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3527.5, -10%)
  {512, 3000},  // 3000 MItems/s (lowered: min observed 3376.3, -10%)
  {2048, 3500}, // 3500 MItems/s (lowered: min observed 3906.1, -10%)
#else

  {32, 480},   // 480 MItems/s (debug, lowered: min observed 538.9, -10%)
  {128, 550},  // 550 MItems/s (debug, lowered: min observed 619.3, -10%)
  {512, 570},  // 570 MItems/s (debug, lowered: min observed 642.0, -10%)
  {2048, 570}, // 570 MItems/s (debug, lowered: min observed 640.0, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO24[] = {
#ifdef NDEBUG
  {32, 300},   // 300 MItems/s (lowered: min observed 342.9, -10%)
  {128, 340},  // 340 MItems/s (lowered: min observed 382.3, -10%)
  {512, 350},  // 350 MItems/s (lowered: min observed 391.9, -10%)
  {2048, 350}, // 350 MItems/s (lowered: min observed 399.5, -10%)
#else

  {32, 130},   // 130 MItems/s (debug, lowered: min observed 148.4, -10%)
  {128, 130},  // 130 MItems/s (debug, lowered: min observed 155.3, -10%)
  {512, 130},  // 130 MItems/s (debug, lowered: min observed 149.2, -10%)
  {2048, 130}, // 130 MItems/s (debug, lowered: min observed 154.7, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 2400},   // 2400 MItems/s (lowered: min observed 2773.1, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3548.4, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3924.8, -10%)
  {2048, 3600}, // 3600 MItems/s (lowered: min observed 4040.2, -10%)
#else

  {32, 390},   // 390 MItems/s (debug, lowered: min observed 443.6, -10%)
  {128, 440},  // 440 MItems/s (debug, lowered: min observed 497.7, -10%)
  {512, 440},  // 440 MItems/s (debug, lowered: min observed 491.4, -10%)
  {2048, 460}, // 460 MItems/s (debug, lowered: min observed 521.1, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 1700},   // 1700 MItems/s (lowered: min observed 1899.4, -10%)
  {128, 2200},  // 2200 MItems/s (lowered: min observed 2511.3, -10%)
  {512, 2400},  // 2400 MItems/s (lowered: min observed 2699.3, -10%)
  {2048, 2600}, // 2600 MItems/s (lowered: min observed 2944.4, -10%)
#else

  {32, 380},   // 380 MItems/s (debug, lowered: min observed 429.6, -10%)
  {128, 440},  // 440 MItems/s (debug, lowered: min observed 490.1, -10%)
  {512, 440},  // 440 MItems/s (debug, lowered: min observed 494.1, -10%)
  {2048, 440}, // 440 MItems/s (debug, lowered: min observed 497.4, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 2200},   // 2200 MItems/s (lowered: min observed 2519.1, -10%)
  {128, 3400},  // 3400 MItems/s (lowered: min observed 3807.2, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3979.4, -10%)
  {2048, 3700}, // 3700 MItems/s (lowered: min observed 4164.0, -10%)
#else

  {32, 260},   // 260 MItems/s (debug, lowered: min observed 290.8, -10%)
  {128, 280},  // 280 MItems/s (debug, lowered: min observed 320.1, -10%)
  {512, 290},  // 290 MItems/s (debug, lowered: min observed 326.8, -10%)
  {2048, 290}, // 290 MItems/s (debug, lowered: min observed 327.1, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 1100},   // 1100 MItems/s (lowered: min observed 1299.3, -10%)
  {128, 1300},  // 1300 MItems/s (lowered: min observed 1469.9, -10%)
  {512, 1300},  // 1300 MItems/s (lowered: min observed 1519.1, -10%)
  {2048, 1300}, // 1300 MItems/s (lowered: min observed 1513.5, -10%)
#else

  {32, 250},   // 250 MItems/s (debug, lowered: min observed 281.2, -10%)
  {128, 260},  // 260 MItems/s (debug, lowered: min observed 293.0, -10%)
  {512, 260},  // 260 MItems/s (debug, lowered: min observed 294.4, -10%)
  {2048, 280}, // 280 MItems/s (debug, lowered: min observed 311.8, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO16[] = {
#ifdef NDEBUG
  {32, 2500},   // 2500 MItems/s (lowered: min observed 2778.3, -10%)
  {128, 3200},  // 3200 MItems/s (lowered: min observed 3620.3, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3905.3, -10%)
  {2048, 3600}, // 3600 MItems/s (lowered: min observed 4042.3, -10%)
#else

  {32, 210},   // 210 MItems/s (debug, lowered: min observed 239.1, -10%)
  {128, 450},  // 450 MItems/s (debug, lowered: min observed 503.5, -10%)
  {512, 460},  // 460 MItems/s (debug, lowered: min observed 519.8, -10%)
  {2048, 470}, // 470 MItems/s (debug, lowered: min observed 528.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO24[] = {
#ifdef NDEBUG
  {32, 360},   // 360 MItems/s (lowered: min observed 405.0, -10%)
  {128, 400},  // 400 MItems/s (lowered: min observed 447.9, -10%)
  {512, 420},  // 420 MItems/s (lowered: min observed 475.5, -10%)
  {2048, 420}, // 420 MItems/s (lowered: min observed 468.9, -10%)
#else

  {32, 130},   // 130 MItems/s (debug, lowered: min observed 151.3, -10%)
  {128, 140},  // 140 MItems/s (debug, lowered: min observed 159.5, -10%)
  {512, 140},  // 140 MItems/s (debug, lowered: min observed 161.5, -10%)
  {2048, 140}, // 140 MItems/s (debug, lowered: min observed 165.4, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 2300},   // 2300 MItems/s (lowered: min observed 2627.9, -10%)
    {128, 3400},  // 3400 MItems/s (lowered: min observed 3808.9, -10%)
    {512, 3600},  // 3600 MItems/s (lowered: min observed 4012.9, -10%)
    {2048, 3700}, // 3700 MItems/s (lowered: min observed 4169.0, -10%)
#else

    {32, 250},   // 250 MItems/s (debug, lowered: min observed 279.9, -10%)
    {128, 290},  // 290 MItems/s (debug, lowered: min observed 322.9, -10%)
    {512, 290},  // 290 MItems/s (debug, lowered: min observed 329.4, -10%)
    {2048, 290}, // 290 MItems/s (debug, lowered: min observed 323.0, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 210},   // 210 MItems/s (lowered: min observed 244.0, -10%)
    {128, 210},  // 210 MItems/s (lowered: min observed 236.8, -10%)
    {512, 230},  // 230 MItems/s (lowered: min observed 264.0, -10%)
    {2048, 230}, // 230 MItems/s (lowered: min observed 261.7, -10%)
#else

    {32, 98},    // 98 MItems/s (debug, lowered: min observed 109.3, -10%)
    {128, 100},  // 100 MItems/s (debug, lowered: min observed 116.4, -10%)
    {512, 100},  // 100 MItems/s (debug, lowered: min observed 113.4, -10%)
    {2048, 100}, // 100 MItems/s (debug, lowered: min observed 115.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 110},   // 110 MItems/s (lowered: min observed 130.7, -10%)
  {128, 110},  // 110 MItems/s (lowered: min observed 132.6, -10%)
  {512, 110},  // 110 MItems/s (lowered: min observed 133.3, -10%)
  {2048, 120}, // 120 MItems/s (lowered: min observed 133.7, -10%)
#else

  {32, 10},   // 10 MItems/s (debug, lowered: min observed 11.2, -10%)
  {128, 9.8}, // 9.8 MItems/s (debug, lowered: min observed 10.9, -10%)
  {512, 10},  // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
  {2048, 10}, // 10 MItems/s (debug, lowered: min observed 11.2, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 20},   // 20 MItems/s (lowered: min observed 22.9, -10%)
  {128, 20},  // 20 MItems/s (lowered: min observed 23.1, -10%)
  {512, 20},  // 20 MItems/s (lowered: min observed 23.2, -10%)
  {2048, 20}, // 20 MItems/s (lowered: min observed 23.1, -10%)
#else

  {32, 9.7},   // 9.7 MItems/s (debug, lowered: min observed 10.8, -10%)
  {128, 9.4},  // 9.4 MItems/s (debug, lowered: min observed 10.5, -10%)
  {512, 9.6},  // 9.6 MItems/s (debug, lowered: min observed 10.7, -10%)
  {2048, 9.7}, // 9.7 MItems/s (debug, lowered: min observed 10.8, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 44},   // 44 MItems/s (lowered: min observed 49.3, -10%)
  {128, 44},  // 44 MItems/s (lowered: min observed 49.0, -10%)
  {512, 45},  // 45 MItems/s (lowered: min observed 50.0, -10%)
  {2048, 45}, // 45 MItems/s (lowered: min observed 50.0, -10%)
#else

  {32, 6.3},   // 6.3 MItems/s (debug, lowered: min observed 7.0, -10%)
  {128, 6.1},  // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
  {512, 6.1},  // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
  {2048, 6.1}, // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 13},   // 13 MItems/s (lowered: min observed 15.2, -10%)
  {128, 13},  // 13 MItems/s (lowered: min observed 15.3, -10%)
  {512, 13},  // 13 MItems/s (lowered: min observed 15.5, -10%)
  {2048, 14}, // 14 MItems/s (lowered: min observed 15.7, -10%)
#else

  {32, 5.6},   // 5.6 MItems/s (debug, lowered: min observed 6.3, -10%)
  {128, 5.6},  // 5.6 MItems/s (debug, lowered: min observed 6.3, -10%)
  {512, 5.5},  // 5.5 MItems/s (debug, lowered: min observed 6.2, -10%)
  {2048, 5.6}, // 5.6 MItems/s (debug, lowered: min observed 6.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO16[]
  = {
#ifdef NDEBUG
    {32, 110},   // 110 MItems/s (lowered: min observed 130.7, -10%)
    {128, 110},  // 110 MItems/s (lowered: min observed 132.5, -10%)
    {512, 110},  // 110 MItems/s (lowered: min observed 133.0, -10%)
    {2048, 120}, // 120 MItems/s (lowered: min observed 133.4, -10%)
#else

    {32, 10},   // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
    {128, 10},  // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
    {512, 10},  // 10 MItems/s (debug, lowered: min observed 11.2, -10%)
    {2048, 10}, // 10 MItems/s (debug, lowered: min observed 11.4, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO24[]
  = {
#ifdef NDEBUG
    {32, 77},   // 77 MItems/s (lowered: min observed 86.2, -10%)
    {128, 78},  // 78 MItems/s (lowered: min observed 86.7, -10%)
    {512, 78},  // 78 MItems/s (lowered: min observed 86.9, -10%)
    {2048, 78}, // 78 MItems/s (lowered: min observed 87.0, -10%)
#else

    {32, 9.8},   // 9.8 MItems/s (debug, lowered: min observed 10.9, -10%)
    {128, 9.6},  // 9.6 MItems/s (debug, lowered: min observed 10.7, -10%)
    {512, 9.9},  // 9.9 MItems/s (debug, lowered: min observed 11.0, -10%)
    {2048, 9.9}, // 9.9 MItems/s (debug, lowered: min observed 11.0, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 44},   // 44 MItems/s (lowered: min observed 49.2, -10%)
    {128, 44},  // 44 MItems/s (lowered: min observed 49.9, -10%)
    {512, 45},  // 45 MItems/s (lowered: min observed 50.1, -10%)
    {2048, 44}, // 44 MItems/s (lowered: min observed 49.8, -10%)
#else

    {32, 6.3},   // 6.3 MItems/s (debug, lowered: min observed 7.0, -10%)
    {128, 6.3},  // 6.3 MItems/s (debug, lowered: min observed 7.0, -10%)
    {512, 6.2},  // 6.2 MItems/s (debug, lowered: min observed 6.9, -10%)
    {2048, 6.2}, // 6.2 MItems/s (debug, lowered: min observed 6.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 38},   // 38 MItems/s (lowered: min observed 42.4, -10%)
    {128, 38},  // 38 MItems/s (lowered: min observed 42.6, -10%)
    {512, 38},  // 38 MItems/s (lowered: min observed 42.7, -10%)
    {2048, 38}, // 38 MItems/s (lowered: min observed 42.6, -10%)
#else

    {32, 6.0},   // 6.0 MItems/s (debug, lowered: min observed 6.7, -10%)
    {128, 6.1},  // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
    {512, 6.0},  // 6.0 MItems/s (debug, lowered: min observed 6.7, -10%)
    {2048, 6.1}, // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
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
