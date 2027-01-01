/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBufferFixedManaged.h"

#include <algorithm>
#include <cstdint>

#include "sound/buffer/GOSoundTypedBufferMonoManaged.h"
#include "sound/buffer/GOSoundTypedBufferStereoManaged.h"
#include "sound/buffer/GOSoundTypedBufferStereoMutable.h"

#include "GOTestScope.h"

// Instantiate all members for an integer item type
template class GOSoundTypedBufferFixedManagedBase<
  GOSoundTypedBufferStereoMutable<int16_t>>;
template class GOSoundTypedBufferFixedManagedBase<
  GOSoundTypedBufferMonoMutable<int16_t>>;

const std::string GOTestSoundTypedBufferFixedManaged::TEST_NAME
  = "GOTestSoundTypedBufferFixedManaged";

void GOTestSoundTypedBufferFixedManaged::TestResizeAndCopy() {
  GOSoundTypedBufferStereoManaged<int16_t> stereo(3);
  GOSoundTypedBufferMonoManaged<int16_t> mono(3);

  GOAssert(
    stereo.GetNItems() == 3 * N_STEREO_CHANNELS && mono.GetNItems() == 3,
    "construction by the number of frames");

  stereo.FillWith({11, 12, 21, 22, 31, 32});

  const GOSoundTypedBufferStereoManaged<int16_t> copy(stereo);

  GOAssert(
    std::ranges::equal(copy.GetItems(), stereo.GetItems())
      && copy.GetData() != stereo.GetData(),
    "copying");

  mono.Resize(5);
  GOAssert(mono.IsValid() && mono.GetNFrames() == 5, "Resize()");
}

void GOTestSoundTypedBufferFixedManaged::run() {
  GO_RUN_TEST(TestResizeAndCopy())
}
