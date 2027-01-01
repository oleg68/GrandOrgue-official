/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundBufferFixedMutable.h"

#include <algorithm>

#include "sound/buffer/GOSoundBufferFixed.h"
#include "sound/buffer/GOSoundBufferFixedManaged.h"
#include "sound/buffer/GOSoundBufferFixedMutable.h"
#include "sound/buffer/GOSoundFrame.h"

#include "GOTestScope.h"

const std::string GOTestSoundBufferFixedMutable::TEST_NAME
  = "GOTestSoundBufferFixedMutable";

void GOTestSoundBufferFixedMutable::TestThreeChannels() {
  constexpr unsigned nChannels = 3;
  constexpr unsigned nFrames = 4;
  const GOSoundFrame<nChannels> frame = {1.0f, 2.0f, 3.0f};
  GO_DECLARE_LOCAL_SOUND_BUFFER_FIXED(nChannels, buffer, nFrames)

  buffer.FillWithSilence();
  buffer[1] = frame;

  const GOSoundBufferFixed<nChannels> view = buffer;
  const GOSoundBufferFixedManaged<nChannels> managed(view);

  GOAssert(buffer.GetNChannels() == nChannels, "three channels");
  GOAssert(buffer.GetItems()[nChannels + 2] == 3.0f, "interleaved items");
  GOAssert(view[1] == frame, "the read-only view shares the data");
  GOAssert(
    std::ranges::equal(managed.GetItems(), buffer.GetItems()), "managed copy");
}

void GOTestSoundBufferFixedMutable::run() { GO_RUN_TEST(TestThreeChannels()) }
