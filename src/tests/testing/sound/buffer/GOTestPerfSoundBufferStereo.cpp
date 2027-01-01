/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestPerfSoundBufferStereo.h"

#include <cstdint>
#include <format>
#include <iostream>
#include <iterator>

#include "sound/buffer/GOSoundTypedBufferMono.h"
#include "sound/buffer/GOSoundTypedBufferMonoMutable.h"
#include "sound/buffer/GOSoundTypedBufferStereoMutable.h"

#include "GOTestScope.h"

// The buffer sizes in frames, the columns of the baseline tables
static constexpr unsigned BUFFER_SIZES[] = {32, 128, 512, 2048};
static constexpr unsigned N_SIZES = std::size(BUFFER_SIZES);

namespace {
// The rows of the tables of the operations on a whole buffer
enum WholeBufferCase {
  WHOLE_FILL,
  WHOLE_COPY,
  WHOLE_ADD,
  WHOLE_ADD_COEFF,
  N_WHOLE_CASES
};

// The rows of the tables of the channel operations
enum ChannelCase {
  CHANNEL_COPY,
  CHANNEL_ADD,
  CHANNEL_ADD_COEFF,
  CHANNEL_ADD_TO_MONO,
  CHANNEL_COPY_TO_MONO,
  CHANNEL_COPY_FROM_MONO,
  N_CHANNEL_CASES
};

/**
 * The minimum throughput in MItems/s of each case (row) and buffer size
 * (column) for one item type. Specialised for float and int16_t.
 */
template <typename ItemType> struct StereoBaselines;

template <> struct StereoBaselines<float> {
  static constexpr const char *TYPE_NAME = "float";

  // The operations that GOTestPerfSoundBufferMutable also measures take its
  // baselines, which account for the CI runners. The others are initial values:
  // 90% of the lowest observation, rounded down to two significant figures. The
  // observations are six runs on i7-8700K (2027-01-01), later verification runs
  // and CI runs (Xeon 6975P-C in Debug; AMD EPYC 7763, Xeon 6973P-C and
  // Xeon 6975P-C in Release). Their comments give the lowest ones for the four
  // sizes
#ifdef NDEBUG
  static constexpr double WHOLE[N_WHOLE_CASES][N_SIZES]
    = {// FillWithSilence
       {4740, 10800, 9680, 17200},
       // CopyFrom
       {3480, 8960, 11340, 17060},
       // AddFrom
       {4200, 8000, 8480, 8020},
       // AddFrom+coeff
       { 3200,
         7800,
         8440,
         8600 }};
  static constexpr double CHANNEL[N_CHANNEL_CASES][N_SIZES]
    = {// CopyChannelFrom
       {2000, 2060, 2400, 2500},
       // AddChannelFrom
       {1550, 2100, 1700, 1400},
       // AddChannelFrom+coeff
       {1500, 1900, 1900, 1500},
       // AddChannelFromMono
       {1100, 2050, 2110, 2150},
       // CopyChannelFromToMono: 4383, 6320, 6422, 6282
       {3900, 5600, 5700, 5600},
       // CopyChannelFromMono: 3197, 3215, 3210, 3211
       { 2800,
         2800,
         2800,
         2800 }};
#else
  static constexpr double WHOLE[N_WHOLE_CASES][N_SIZES]
    = {// FillWithSilence
       {2940, 8100, 7560, 16160},
       // CopyFrom
       {3100, 7240, 10820, 14800},
       // AddFrom
       {960, 1160, 1240, 1240},
       // AddFrom+coeff
       {860, 900, 960, 940}};
  static constexpr double CHANNEL[N_CHANNEL_CASES][N_SIZES]
    = {// CopyChannelFrom
       {710, 1080, 1100, 1100},
       // AddChannelFrom
       {810, 1020, 1100, 1200},
       // AddChannelFrom+coeff
       {850, 930, 1200, 1200},
       // AddChannelFromMono
       {640, 940, 1080, 1120},
       // CopyChannelFromToMono: 1972, 2267, 2823, 3021
       {1700, 2000, 2500, 2700},
       // CopyChannelFromMono: 1876, 2331, 2829, 2908
       {1600, 2000, 2500, 2600}};
#endif
};

template <> struct StereoBaselines<int16_t> {
  static constexpr const char *TYPE_NAME = "int16_t";

  // Initial values, computed as the values of float that are not taken from
  // GOTestPerfSoundBufferMutable
#ifdef NDEBUG
  static constexpr double WHOLE[N_WHOLE_CASES][N_SIZES]
    = {// FillWithSilence: 8832, 48375, 50511, 51238
       {7900, 43000, 45000, 46000},
       // CopyFrom: 8759, 34770, 49749, 50775
       {7800, 31000, 44000, 45000},
       // AddFrom: 14493, 30319, 43040, 47800
       {13000, 27000, 38000, 43000},
       // AddFrom+coeff: 4597, 5211, 5275, 5263
       { 4100,
         4600,
         4700,
         4700 }};
  static constexpr double CHANNEL[N_CHANNEL_CASES][N_SIZES]
    = {// CopyChannelFrom: 3075, 3428, 3256, 3218
       {2700, 3000, 2900, 2800},
       // AddChannelFrom: 1777, 2748, 2811, 2747
       {1500, 2400, 2500, 2400},
       // AddChannelFrom+coeff: 1049, 1563, 1592, 1599
       {940, 1400, 1400, 1400},
       // AddChannelFromMono: 3613, 11863, 18100, 18341
       {3200, 10000, 16000, 16000},
       // CopyChannelFromToMono: 4943, 10956, 18573, 18535
       {4400, 9800, 16000, 16000},
       // CopyChannelFromMono: 2148, 2582, 2688, 2715
       { 1900,
         2300,
         2400,
         2400 }};
#else
  static constexpr double WHOLE[N_WHOLE_CASES][N_SIZES]
    = {// FillWithSilence: 12984, 23403, 50012, 40293
       {11000, 21000, 45000, 36000},
       // CopyFrom: 10225, 29845, 59781, 67217
       {9200, 26000, 53000, 60000},
       // AddFrom: 1755, 2084, 2231, 2281
       {1500, 1800, 2000, 2000},
       // AddFrom+coeff: 1043, 1097, 1127, 1154
       {930, 980, 1000, 1000}};
  static constexpr double CHANNEL[N_CHANNEL_CASES][N_SIZES]
    = {// CopyChannelFrom: 1300, 2309, 2807, 2952
       {1100, 2000, 2500, 2600},
       // AddChannelFrom: 1398, 1834, 2158, 2223
       {1200, 1600, 1900, 2000},
       // AddChannelFrom+coeff: 895, 1014, 1101, 1120
       {800, 910, 990, 1000},
       // AddChannelFromMono: 1524, 1884, 2136, 2262
       {1300, 1600, 1900, 2000},
       // CopyChannelFromToMono: 1516, 2374, 2819, 2950
       {1300, 2100, 2500, 2600},
       // CopyChannelFromMono: 1576, 2306, 2779, 2981
       {1400, 2000, 2500, 2600}};
#endif
};
} // namespace

template <typename ItemType>
void GOTestPerfSoundBufferStereo::TestPerfWholeBuffer() {
  using Stereo = GOSoundTypedBufferStereoMutable<ItemType>;
  using Baselines = StereoBaselines<ItemType>;

  for (unsigned sizeI = 0; sizeI < N_SIZES; ++sizeI) {
    const unsigned size = BUFFER_SIZES[sizeI];
    GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(ItemType, srcBuffer, size)
    GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(ItemType, dstBuffer, size)

    fillWithSineWave(srcBuffer);
    fillWithSineWave(dstBuffer);

    // Views with an opaque size: see getOpaqueSize()
    const unsigned nFrames = getOpaqueSize(size);
    const Stereo src(srcBuffer.GetFrames().data(), nFrames);
    Stereo dst(dstBuffer.GetFrames().data(), nFrames);
    const auto fRun = [&](
                        const char *pName,
                        WholeBufferCase caseI,
                        std::function<void()> fOperate) {
      RunAndEvaluateTest(
        std::format("{} {}", pName, Baselines::TYPE_NAME),
        {size, Baselines::WHOLE[caseI][sizeI]},
        N_STEREO_CHANNELS,
        fOperate);
    };

    // CopyFrom and FillWithSilence go last: they replace the sine wave in dst
    fRun("AddFrom", WHOLE_ADD, [&dst, &src]() { dst.AddFrom(src); });
    fRun("AddFrom+coeff", WHOLE_ADD_COEFF, [&dst, &src]() {
      dst.AddFrom(src, 0.5f);
    });
    fRun("CopyFrom", WHOLE_COPY, [&dst, &src]() { dst.CopyFrom(src); });
    fRun("FillWithSilence", WHOLE_FILL, [&dst]() { dst.FillWithSilence(); });
  }
}

template <typename ItemType>
void GOTestPerfSoundBufferStereo::TestPerfChannels() {
  using Stereo = GOSoundTypedBufferStereoMutable<ItemType>;
  using Mono = GOSoundTypedBufferMonoMutable<ItemType>;
  using Baselines = StereoBaselines<ItemType>;

  for (unsigned sizeI = 0; sizeI < N_SIZES; ++sizeI) {
    const unsigned size = BUFFER_SIZES[sizeI];
    GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(ItemType, srcBuffer, size)
    GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(ItemType, dstBuffer, size)
    GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO(ItemType, monoBuffer, size)

    fillWithSineWave(srcBuffer);
    fillWithSineWave(dstBuffer);
    fillWithSineWave(monoBuffer);

    // Views with an opaque size: see getOpaqueSize()
    const unsigned nFrames = getOpaqueSize(size);
    const Stereo src(srcBuffer.GetFrames().data(), nFrames);
    Stereo dst(dstBuffer.GetFrames().data(), nFrames);
    Mono dstMono(monoBuffer.GetData(), nFrames);
    const auto fRun =
      [&](
        const char *pName, ChannelCase caseI, std::function<void()> fOperate) {
        RunAndEvaluateTest(
          std::format("{} {}", pName, Baselines::TYPE_NAME),
          {size, Baselines::CHANNEL[caseI][sizeI]},
          1,
          fOperate);
      };

    fRun("CopyChannelFrom", CHANNEL_COPY, [&]() {
      dst.CopyChannelFrom(src, 0, 1);
    });
    fRun(
      "AddChannelFrom", CHANNEL_ADD, [&]() { dst.AddChannelFrom(src, 0, 1); });
    fRun("AddChannelFrom+coeff", CHANNEL_ADD_COEFF, [&]() {
      dst.AddChannelFrom(src, 0, 1, 0.5f);
    });

    const GOSoundTypedBufferMono<ItemType> srcMono(
      monoBuffer.GetData(), nFrames);

    // The name of the row of GOTestPerfSoundBufferMutable: a mono destination
    fRun("AddChannelFromMono", CHANNEL_ADD_TO_MONO, [&]() {
      dstMono.AddChannelFrom(src, 0);
    });
    fRun("CopyChannelFromToMono", CHANNEL_COPY_TO_MONO, [&]() {
      dstMono.CopyChannelFrom(src, 0);
    });
    fRun("CopyChannelFromMono", CHANNEL_COPY_FROM_MONO, [&]() {
      dst.CopyChannelFromMono(srcMono, 1);
    });
  }
}

const std::string GOTestPerfSoundBufferStereo::TEST_NAME
  = "GOTestPerfSoundBufferStereo";

bool GOTestPerfSoundBufferStereo::setUp() {
  m_failedTests.clear();
  std::cout << "\n===== Performance Tests for stereo sound buffers =====\n";
#ifdef NDEBUG
  std::cout << "Build mode: Release\n";
#else
  std::cout << "Build mode: Debug\n";
#endif
  return true;
}

void GOTestPerfSoundBufferStereo::run() {
  GO_RUN_TEST(TestPerfWholeBuffer<float>())
  GO_RUN_TEST(TestPerfWholeBuffer<int16_t>())
  GO_RUN_TEST(TestPerfChannels<float>())
  GO_RUN_TEST(TestPerfChannels<int16_t>())
  // Here and not in tearDown(): an exception thrown from tearDown() is not
  // counted as a test failure
  ReportFailedTests();
}
