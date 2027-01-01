/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundBufferStereo.h"

#include "sound/buffer/GOSoundBufferStereo.h"
#include "sound/buffer/GOSoundFrameStereo.h"

#include "GOTestScope.h"

const std::string GOTestSoundBufferStereo::TEST_NAME
  = "GOTestSoundBufferStereo";

static constexpr unsigned N_FRAMES = 3;
static constexpr unsigned N_ITEMS = N_FRAMES * N_STEREO_CHANNELS;

void GOTestSoundBufferStereo::TestShapeAndFrames() {
  const GOSoundFrameStereo frames[N_FRAMES]
    = {{1.0f, 2.0f}, {3.0f, 4.0f}, {5.0f, 6.0f}};
  const GOSoundBufferStereo buffer(frames, N_FRAMES);
  const GOSoundBufferBase &base = buffer;

  GOAssert(
    buffer.GetNChannels() == N_STEREO_CHANNELS
      && base.GetNChannels() == N_STEREO_CHANNELS
      && buffer.GetNFrames() == N_FRAMES,
    "shape, also through the root");
  GOAssert(buffer.GetData()[N_STEREO_CHANNELS + 1] == 4.0f, "the item order");
  GOAssert(buffer[1][0] == 3.0f && buffer[2][1] == 6.0f, "operator[]");
  GOAssert(
    buffer.GetFrames().data() == frames
      && buffer.GetFrames().size() == N_FRAMES,
    "GetFrames()");
}

void GOTestSoundBufferStereo::TestSubBufferAndBytes() {
  const float items[N_ITEMS] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
  const GOSoundBufferStereo buffer
    = GOSoundBufferStereo::fromBytes(items, N_FRAMES);
  const unsigned firstFrameI = 1;
  const unsigned nSubFrames = N_FRAMES - firstFrameI;
  const GOSoundBufferStereo sub = buffer.GetSubBuffer(firstFrameI, nSubFrames);

  GOAssert(
    buffer.GetData() == items && buffer.GetNFrames() == N_FRAMES,
    "fromBytes()");
  GOAssert(
    sub.GetData() == items + firstFrameI * N_STEREO_CHANNELS
      && sub.GetNFrames() == nSubFrames,
    "GetSubBuffer()");
}

void GOTestSoundBufferStereo::run() {
  GO_RUN_TEST(TestShapeAndFrames())
  GO_RUN_TEST(TestSubBufferAndBytes())
}
