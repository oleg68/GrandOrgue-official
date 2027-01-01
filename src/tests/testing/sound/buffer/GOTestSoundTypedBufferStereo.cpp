/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBufferStereo.h"

#include <cstdint>

#include "sound/buffer/GOSoundTypedBufferStereo.h"

#include "GOTestScope.h"

// Instantiate all members for an integer item type
template class GOSoundTypedBufferFixed<int16_t, N_STEREO_CHANNELS>;
template class GOSoundTypedBufferIndexedBase<
  GOSoundTypedBufferStereo<int16_t>,
  GOSoundTypedFrameStereo<int16_t>>;

const std::string GOTestSoundTypedBufferStereo::TEST_NAME
  = "GOTestSoundTypedBufferStereo";

void GOTestSoundTypedBufferStereo::TestFrames() {
  const GOSoundTypedFrameStereo<int16_t> frames[2] = {{11, 12}, {21, 22}};
  const GOSoundTypedBufferStereo<int16_t> buffer(frames, 2);

  GOAssert(buffer.GetNBytes() == sizeof(frames), "GetNBytes()");
  GOAssert(buffer[1][0] == 21 && buffer[1][1] == 22, "operator[]");
  GOAssert(
    buffer.GetFrames().data() == frames && buffer.GetFrames().size() == 2,
    "GetFrames()");
}

void GOTestSoundTypedBufferStereo::run() { GO_RUN_TEST(TestFrames()) }
