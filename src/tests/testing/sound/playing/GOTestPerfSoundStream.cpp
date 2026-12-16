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

// Baselines were measured on 2026-12-17..18 per case with this suite's 0.1 s
// measurement window, in six consecutive runs on local (Intel i7-8700K),
// verification runs (including full mixed Release runs), and GitHub Actions
// CI runs (49996288810, 50031963065, 50035556167, 50040220397, 50237825379,
// 50241265986, 50253651092, 50297175084, 50312636143), for Release and Debug
// separately. Each baseline is 90% (-10% margin) of the worst valid
// observation in its series, rounded down to two significant figures
// (buffers-refactoring.md, section 6.0). Fragile rows (margin < 1.10 in the
// matrix or final CI) were
// recalibrated from the worst observation across the x86 park (osamarin3,
// organ, oleg-note3-wifi), verification and post-reduction CI runs; CI run
// 49886164018 predates the reduced measurement window and is excluded.
// Format: {buffer_size, min_MItems_per_second}.
static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 1600},   // 1600 MItems/s (lowered: min observed 1805.9, -10%)
  {128, 2900},  // 2900 MItems/s (lowered: min observed 3316.0, -10%)
  {512, 3100},  // 3100 MItems/s (lowered: min observed 3523.1, -10%)
  {2048, 3000}, // 3000 MItems/s (lowered: min observed 3435.2, -10%)
#else

  {32, 390},   // 390 MItems/s (debug, lowered: min observed 438.1, -10%)
  {128, 470},  // 470 MItems/s (debug, lowered: min observed 527.3, -10%)
  {512, 470},  // 470 MItems/s (debug, lowered: min observed 524.2, -10%)
  {2048, 470}, // 470 MItems/s (debug, lowered: min observed 532.6, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 1700},   // 1700 MItems/s (lowered: min observed 1901.1, -10%)
  {128, 2100},  // 2100 MItems/s (lowered: min observed 2359.5, -10%)
  {512, 2200},  // 2200 MItems/s (lowered: min observed 2542.5, -10%)
  {2048, 2300}, // 2300 MItems/s (lowered: min observed 2584.9, -10%)
#else

  {32, 460},   // 460 MItems/s (debug, lowered: min observed 516.1, -10%)
  {128, 510},  // 510 MItems/s (debug, lowered: min observed 573.5, -10%)
  {512, 520},  // 520 MItems/s (debug, lowered: min observed 586.2, -10%)
  {2048, 520}, // 520 MItems/s (debug, lowered: min observed 580.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 2100},   // 2100 MItems/s (lowered: min observed 2416.1, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3508.5, -10%)
  {512, 3600},  // 3600 MItems/s (lowered: min observed 4016.1, -10%)
  {2048, 3500}, // 3500 MItems/s (lowered: min observed 3943.3, -10%)
#else

  {32, 450},   // 450 MItems/s (debug, lowered: min observed 505.7, -10%)
  {128, 500},  // 500 MItems/s (debug, lowered: min observed 556.6, -10%)
  {512, 510},  // 510 MItems/s (debug, lowered: min observed 568.6, -10%)
  {2048, 520}, // 520 MItems/s (debug, lowered: min observed 581.7, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 1100},   // 1100 MItems/s (lowered: min observed 1277.3, -10%)
  {128, 1200},  // 1200 MItems/s (lowered: min observed 1440.9, -10%)
  {512, 1300},  // 1300 MItems/s (lowered: min observed 1499.7, -10%)
  {2048, 1200}, // 1200 MItems/s (lowered: min observed 1427.5, -10%)
#else

  {32, 420},   // 420 MItems/s (debug, lowered: min observed 473.9, -10%)
  {128, 470},  // 470 MItems/s (debug, lowered: min observed 528.3, -10%)
  {512, 480},  // 480 MItems/s (debug, lowered: min observed 543.4, -10%)
  {2048, 490}, // 490 MItems/s (debug, lowered: min observed 549.0, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO16[] = {
#ifdef NDEBUG
  {32, 2000},   // 2000 MItems/s (lowered: min observed 2310.8, -10%)
  {128, 3000},  // 3000 MItems/s (lowered: min observed 3345.6, -10%)
  {512, 3100},  // 3100 MItems/s (lowered: min observed 3520.4, -10%)
  {2048, 3100}, // 3100 MItems/s (lowered: min observed 3451.4, -10%)
#else

  {32, 400},   // 400 MItems/s (debug, lowered: min observed 445.4, -10%)
  {128, 460},  // 460 MItems/s (debug, lowered: min observed 512.3, -10%)
  {512, 470},  // 470 MItems/s (debug, lowered: min observed 533.1, -10%)
  {2048, 490}, // 490 MItems/s (debug, lowered: min observed 550.2, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_MONO24[] = {
#ifdef NDEBUG
  {32, 420},   // 420 MItems/s (lowered: min observed 468.1, -10%)
  {128, 470},  // 470 MItems/s (lowered: min observed 527.2, -10%)
  {512, 390},  // 390 MItems/s (lowered: min observed 433.5, -10%)
  {2048, 330}, // 330 MItems/s (lowered: min observed 368.8, -10%)
#else

  {32, 180},   // 180 MItems/s (debug, lowered: min observed 202.9, -10%)
  {128, 130},  // 130 MItems/s (debug, lowered: min observed 149.5, -10%)
  {512, 180},  // 180 MItems/s (debug, lowered: min observed 202.8, -10%)
  {2048, 180}, // 180 MItems/s (debug, lowered: min observed 201.5, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO16[] = {
#ifdef NDEBUG
  {32, 2100},   // 2100 MItems/s (lowered: min observed 2337.0, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3500.0, -10%)
  {512, 3000},  // 3000 MItems/s (lowered: min observed 3437.6, -10%)
  {2048, 3600}, // 3600 MItems/s (lowered: min observed 4010.5, -10%)
#else

  {32, 440},   // 440 MItems/s (debug, lowered: min observed 497.6, -10%)
  {128, 480},  // 480 MItems/s (debug, lowered: min observed 537.0, -10%)
  {512, 470},  // 470 MItems/s (debug, lowered: min observed 530.9, -10%)
  {2048, 540}, // 540 MItems/s (debug, lowered: min observed 607.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_LINEAR_COMPRESSED_STEREO24[] = {
#ifdef NDEBUG
  {32, 270},   // 270 MItems/s (lowered: min observed 300.2, -10%)
  {128, 320},  // 320 MItems/s (lowered: min observed 359.8, -10%)
  {512, 350},  // 350 MItems/s (lowered: min observed 394.4, -10%)
  {2048, 320}, // 320 MItems/s (lowered: min observed 366.4, -10%)
#else

  {32, 96},    // 96 MItems/s (debug, lowered: min observed 107.2, -10%)
  {128, 120},  // 120 MItems/s (debug, lowered: min observed 138.9, -10%)
  {512, 120},  // 120 MItems/s (debug, lowered: min observed 139.5, -10%)
  {2048, 120}, // 120 MItems/s (debug, lowered: min observed 142.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 2400},   // 2400 MItems/s (lowered: min observed 2691.6, -10%)
  {128, 3000},  // 3000 MItems/s (lowered: min observed 3435.9, -10%)
  {512, 3200},  // 3200 MItems/s (lowered: min observed 3624.2, -10%)
  {2048, 3200}, // 3200 MItems/s (lowered: min observed 3581.9, -10%)
#else

  {32, 330},   // 330 MItems/s (debug, lowered: min observed 367.3, -10%)
  {128, 390},  // 390 MItems/s (debug, lowered: min observed 440.3, -10%)
  {512, 400},  // 400 MItems/s (debug, lowered: min observed 451.5, -10%)
  {2048, 370}, // 370 MItems/s (debug, lowered: min observed 417.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 1300},   // 1300 MItems/s (lowered: min observed 1536.3, -10%)
  {128, 2200},  // 2200 MItems/s (lowered: min observed 2529.9, -10%)
  {512, 2300},  // 2300 MItems/s (lowered: min observed 2561.2, -10%)
  {2048, 2300}, // 2300 MItems/s (lowered: min observed 2639.6, -10%)
#else

  {32, 330},   // 330 MItems/s (debug, lowered: min observed 367.5, -10%)
  {128, 360},  // 360 MItems/s (debug, lowered: min observed 400.2, -10%)
  {512, 370},  // 370 MItems/s (debug, lowered: min observed 420.8, -10%)
  {2048, 390}, // 390 MItems/s (debug, lowered: min observed 437.1, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 2200},   // 2200 MItems/s (lowered: min observed 2508.9, -10%)
  {128, 3100},  // 3100 MItems/s (lowered: min observed 3528.5, -10%)
  {512, 3500},  // 3500 MItems/s (lowered: min observed 3986.4, -10%)
  {2048, 3700}, // 3700 MItems/s (lowered: min observed 4191.7, -10%)
#else

  {32, 230},   // 230 MItems/s (debug, lowered: min observed 264.7, -10%)
  {128, 250},  // 250 MItems/s (debug, lowered: min observed 281.9, -10%)
  {512, 250},  // 250 MItems/s (debug, lowered: min observed 286.2, -10%)
  {2048, 250}, // 250 MItems/s (debug, lowered: min observed 285.9, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 1100},   // 1100 MItems/s (lowered: min observed 1264.0, -10%)
  {128, 1300},  // 1300 MItems/s (lowered: min observed 1450.3, -10%)
  {512, 1300},  // 1300 MItems/s (lowered: min observed 1498.6, -10%)
  {2048, 1200}, // 1200 MItems/s (lowered: min observed 1427.8, -10%)
#else

  {32, 210},   // 210 MItems/s (debug, lowered: min observed 242.6, -10%)
  {128, 240},  // 240 MItems/s (debug, lowered: min observed 266.9, -10%)
  {512, 230},  // 230 MItems/s (debug, lowered: min observed 266.3, -10%)
  {2048, 230}, // 230 MItems/s (debug, lowered: min observed 264.6, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO16[] = {
#ifdef NDEBUG
  {32, 2500},   // 2500 MItems/s (lowered: min observed 2852.9, -10%)
  {128, 3000},  // 3000 MItems/s (lowered: min observed 3390.8, -10%)
  {512, 3200},  // 3200 MItems/s (lowered: min observed 3613.6, -10%)
  {2048, 3100}, // 3100 MItems/s (lowered: min observed 3540.9, -10%)
#else

  {32, 330},   // 330 MItems/s (debug, lowered: min observed 374.4, -10%)
  {128, 390},  // 390 MItems/s (debug, lowered: min observed 440.2, -10%)
  {512, 400},  // 400 MItems/s (debug, lowered: min observed 449.7, -10%)
  {2048, 390}, // 390 MItems/s (debug, lowered: min observed 442.0, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_MONO24[] = {
#ifdef NDEBUG
  {32, 350},   // 350 MItems/s (lowered: min observed 391.1, -10%)
  {128, 360},  // 360 MItems/s (lowered: min observed 408.8, -10%)
  {512, 380},  // 380 MItems/s (lowered: min observed 429.8, -10%)
  {2048, 400}, // 400 MItems/s (lowered: min observed 448.2, -10%)
#else

  {32, 130},   // 130 MItems/s (debug, lowered: min observed 145.3, -10%)
  {128, 130},  // 130 MItems/s (debug, lowered: min observed 150.4, -10%)
  {512, 130},  // 130 MItems/s (debug, lowered: min observed 149.2, -10%)
  {2048, 130}, // 130 MItems/s (debug, lowered: min observed 154.7, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 2200},   // 2200 MItems/s (lowered: min observed 2513.0, -10%)
    {128, 3400},  // 3400 MItems/s (lowered: min observed 3782.0, -10%)
    {512, 3500},  // 3500 MItems/s (lowered: min observed 3919.6, -10%)
    {2048, 3600}, // 3600 MItems/s (lowered: min observed 4089.8, -10%)
#else

    {32, 230},   // 230 MItems/s (debug, lowered: min observed 259.1, -10%)
    {128, 240},  // 240 MItems/s (debug, lowered: min observed 270.8, -10%)
    {512, 250},  // 250 MItems/s (debug, lowered: min observed 286.6, -10%)
    {2048, 250}, // 250 MItems/s (debug, lowered: min observed 279.6, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_POLYPHASE_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 210},   // 210 MItems/s (lowered: min observed 243.2, -10%)
    {128, 230},  // 230 MItems/s (lowered: min observed 262.0, -10%)
    {512, 220},  // 220 MItems/s (lowered: min observed 248.6, -10%)
    {2048, 220}, // 220 MItems/s (lowered: min observed 253.4, -10%)
#else

    {32, 84},   // 84 MItems/s (debug, lowered: min observed 94.4, -10%)
    {128, 81},  // 81 MItems/s (debug, lowered: min observed 90.2, -10%)
    {512, 86},  // 86 MItems/s (debug, lowered: min observed 96.5, -10%)
    {2048, 86}, // 86 MItems/s (debug, lowered: min observed 96.6, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO16[] = {
#ifdef NDEBUG
  {32, 110},   // 110 MItems/s (lowered: min observed 130.7, -10%)
  {128, 110},  // 110 MItems/s (lowered: min observed 132.6, -10%)
  {512, 110},  // 110 MItems/s (lowered: min observed 133.1, -10%)
  {2048, 110}, // 110 MItems/s (lowered: min observed 133.0, -10%)
#else

  {32, 9.2},  // 9.2 MItems/s (debug, lowered: min observed 10.3, -10%)
  {128, 9.3}, // 9.3 MItems/s (debug, lowered: min observed 10.4, -10%)
  {512, 10},  // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
  {2048, 10}, // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_MONO24[] = {
#ifdef NDEBUG
  {32, 20},   // 20 MItems/s (lowered: min observed 22.9, -10%)
  {128, 19},  // 19 MItems/s (lowered: min observed 21.4, -10%)
  {512, 20},  // 20 MItems/s (lowered: min observed 22.8, -10%)
  {2048, 20}, // 20 MItems/s (lowered: min observed 22.9, -10%)
#else

  {32, 9.7},   // 9.7 MItems/s (debug, lowered: min observed 10.8, -10%)
  {128, 9.4},  // 9.4 MItems/s (debug, lowered: min observed 10.5, -10%)
  {512, 9.6},  // 9.6 MItems/s (debug, lowered: min observed 10.7, -10%)
  {2048, 9.2}, // 9.2 MItems/s (debug, lowered: min observed 10.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO16[] = {
#ifdef NDEBUG
  {32, 44},   // 44 MItems/s (lowered: min observed 49.3, -10%)
  {128, 44},  // 44 MItems/s (lowered: min observed 49.8, -10%)
  {512, 44},  // 44 MItems/s (lowered: min observed 49.6, -10%)
  {2048, 44}, // 44 MItems/s (lowered: min observed 49.8, -10%)
#else

  {32, 6.2},   // 6.2 MItems/s (debug, lowered: min observed 6.9, -10%)
  {128, 5.8},  // 5.8 MItems/s (debug, lowered: min observed 6.5, -10%)
  {512, 6.0},  // 6.0 MItems/s (debug, lowered: min observed 6.7, -10%)
  {2048, 6.1}, // 6.1 MItems/s (debug, lowered: min observed 6.8, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_RAW_STEREO24[] = {
#ifdef NDEBUG
  {32, 13},   // 13 MItems/s (lowered: min observed 15.5, -10%)
  {128, 14},  // 14 MItems/s (lowered: min observed 16.2, -10%)
  {512, 13},  // 13 MItems/s (lowered: min observed 15.5, -10%)
  {2048, 12}, // 12 MItems/s (lowered: min observed 14.2, -10%)
#else

  {32, 4.8},   // 4.8 MItems/s (debug, lowered: min observed 5.4, -10%)
  {128, 5.5},  // 5.5 MItems/s (debug, lowered: min observed 6.2, -10%)
  {512, 5.4},  // 5.4 MItems/s (debug, lowered: min observed 6.1, -10%)
  {2048, 5.4}, // 5.4 MItems/s (debug, lowered: min observed 6.1, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO16[]
  = {
#ifdef NDEBUG
    {32, 110},   // 110 MItems/s (lowered: min observed 129.4, -10%)
    {128, 110},  // 110 MItems/s (lowered: min observed 132.4, -10%)
    {512, 110},  // 110 MItems/s (lowered: min observed 131.5, -10%)
    {2048, 110}, // 110 MItems/s (lowered: min observed 133.2, -10%)
#else

    {32, 10},   // 10 MItems/s (debug, lowered: min observed 11.2, -10%)
    {128, 10},  // 10 MItems/s (debug, lowered: min observed 11.3, -10%)
    {512, 9.3}, // 9.3 MItems/s (debug, lowered: min observed 10.4, -10%)
    {2048, 10}, // 10 MItems/s (debug, lowered: min observed 11.2, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_MONO24[]
  = {
#ifdef NDEBUG
    {32, 76},   // 76 MItems/s (lowered: min observed 85.5, -10%)
    {128, 77},  // 77 MItems/s (lowered: min observed 86.4, -10%)
    {512, 77},  // 77 MItems/s (lowered: min observed 86.5, -10%)
    {2048, 78}, // 78 MItems/s (lowered: min observed 86.7, -10%)
#else

    {32, 9.1},   // 9.1 MItems/s (debug, lowered: min observed 10.2, -10%)
    {128, 9.7},  // 9.7 MItems/s (debug, lowered: min observed 10.8, -10%)
    {512, 9.0},  // 9.0 MItems/s (debug, lowered: min observed 10.0, -10%)
    {2048, 9.2}, // 9.2 MItems/s (debug, lowered: min observed 10.3, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO16[]
  = {
#ifdef NDEBUG
    {32, 44},   // 44 MItems/s (lowered: min observed 49.2, -10%)
    {128, 44},  // 44 MItems/s (lowered: min observed 49.8, -10%)
    {512, 44},  // 44 MItems/s (lowered: min observed 49.4, -10%)
    {2048, 45}, // 45 MItems/s (lowered: min observed 50.2, -10%)
#else

    {32, 5.8},   // 5.8 MItems/s (debug, lowered: min observed 6.5, -10%)
    {128, 6.3},  // 6.3 MItems/s (debug, lowered: min observed 7.0, -10%)
    {512, 6.0},  // 6.0 MItems/s (debug, lowered: min observed 6.7, -10%)
    {2048, 5.8}, // 5.8 MItems/s (debug, lowered: min observed 6.5, -10%)
#endif
};

static constexpr Baseline BASELINE_READ_BLOCK_BANDLIMITED_COMPRESSED_STEREO24[]
  = {
#ifdef NDEBUG
    {32, 37},   // 37 MItems/s (lowered: min observed 42.1, -10%)
    {128, 38},  // 38 MItems/s (lowered: min observed 42.5, -10%)
    {512, 38},  // 38 MItems/s (lowered: min observed 42.6, -10%)
    {2048, 38}, // 38 MItems/s (lowered: min observed 42.7, -10%)
#else

    {32, 5.8},   // 5.8 MItems/s (debug, lowered: min observed 6.5, -10%)
    {128, 5.5},  // 5.5 MItems/s (debug, lowered: min observed 6.2, -10%)
    {512, 5.8},  // 5.8 MItems/s (debug, lowered: min observed 6.5, -10%)
    {2048, 6.0}, // 6.0 MItems/s (debug, lowered: min observed 6.7, -10%)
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
