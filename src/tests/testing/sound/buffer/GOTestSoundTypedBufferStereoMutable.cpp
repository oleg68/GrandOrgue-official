/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBufferStereoMutable.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>

#include "sound/buffer/GOSoundTypedBufferStereoMutable.h"

#include "GOTestScope.h"

// Instantiate all members for an integer item type
template class GOSoundTypedBufferFixedMutable<int16_t, N_STEREO_CHANNELS>;
template class GOSoundTypedBufferIndexedBase<
  GOSoundTypedBufferStereoMutable<int16_t>,
  GOSoundTypedFrameStereo<int16_t>>;
template class GOSoundTypedBufferIndexedMutableBase<
  GOSoundTypedBufferStereoMutable<int16_t>,
  GOSoundTypedFrameStereo<int16_t>>;

const std::string GOTestSoundTypedBufferStereoMutable::TEST_NAME
  = "GOTestSoundTypedBufferStereoMutable";

// Explicit instantiation does not instantiate the member templates, so the
// channel operations are checked by calling them
void GOTestSoundTypedBufferStereoMutable::TestChannelOperations() {
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(int16_t, stereo, 2)
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(int16_t, src, 2)

  src.FillWith({11, 21, 31, 41});
  stereo.FillWithSilence();

  stereo.CopyChannelFrom(src, 0, 1);
  GOAssert(
    std::ranges::equal(stereo.GetItems(), std::initializer_list{0, 11, 0, 31}),
    "CopyChannelFrom()");

  stereo.AddChannelFrom(src, 1, 0);
  stereo.AddChannelFrom(src, 1, 0, 0.5f);
  GOAssert(
    std::ranges::equal(
      stereo.GetItems(), std::initializer_list{31, 11, 61, 31}),
    "AddChannelFrom() truncates the sum toward zero");
}

void GOTestSoundTypedBufferStereoMutable::run() {
  GO_RUN_TEST(TestChannelOperations())
}
