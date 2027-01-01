/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundBufferStereoMutable.h"

#include <algorithm>

#include "sound/buffer/GOSoundBuffer.h"
#include "sound/buffer/GOSoundBufferMonoMutable.h"
#include "sound/buffer/GOSoundBufferMutable.h"
#include "sound/buffer/GOSoundBufferStereo.h"
#include "sound/buffer/GOSoundBufferStereoMutable.h"
#include "sound/buffer/GOSoundFrameStereo.h"

#include "GOTestScope.h"

const std::string GOTestSoundBufferStereoMutable::TEST_NAME
  = "GOTestSoundBufferStereoMutable";

static constexpr unsigned N_FRAMES = 3;
static constexpr unsigned N_ITEMS = N_FRAMES * N_STEREO_CHANNELS;

// Returns true if the items of the buffer are equal to the expected ones
static bool has_items(
  const GOSoundBuffer &buffer, std::initializer_list<float> items) {
  return std::ranges::equal(buffer.GetItems(), items);
}

void GOTestSoundBufferStereoMutable::TestFrames() {
  GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(buffer, N_FRAMES)

  const GOSoundBufferBase &base = buffer;

  GOAssert(
    buffer.GetNChannels() == N_STEREO_CHANNELS
      && base.GetNChannels() == N_STEREO_CHANNELS
      && buffer.GetNFrames() == N_FRAMES,
    "shape, also through the root");

  buffer.FillWithSilence();
  buffer[0] = {1.0f, 2.0f};
  buffer[2] = {5.0f, 6.0f};

  GOAssert(
    has_items(buffer, {1.0f, 2.0f, 0.0f, 0.0f, 5.0f, 6.0f}),
    "operator[] writes frames in the item order");

  const GOSoundBufferStereoMutable &constBuffer = buffer;

  GOAssert(constBuffer[2][1] == 6.0f, "const operator[]");

  std::ranges::fill(
    buffer.GetFrames(), GOSoundFrameStereo::createFilledWith(3.0f));
  GOAssert(
    has_items(buffer, {3.0f, 3.0f, 3.0f, 3.0f, 3.0f, 3.0f}),
    "GetFrames() with an algorithm");
}

void GOTestSoundBufferStereoMutable::TestViews() {
  float items[N_ITEMS] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
  auto buffer = GOSoundBufferStereoMutable::fromBytes(items, N_FRAMES);
  const GOSoundBufferStereo readOnly = buffer;
  const unsigned firstFrameI = 2;
  const unsigned nSubFrames = N_FRAMES - firstFrameI;
  GOSoundBufferStereoMutable sub = buffer.GetSubBuffer(firstFrameI, nSubFrames);

  GOAssert(
    buffer.GetData() == items && buffer.GetNFrames() == N_FRAMES,
    "fromBytes()");
  GOAssert(
    readOnly.GetData() == items && readOnly.GetNFrames() == N_FRAMES,
    "conversion to the read-only buffer shares the data");
  GOAssert(
    sub.GetData() == items + firstFrameI * N_STEREO_CHANNELS
      && sub.GetNFrames() == nSubFrames,
    "GetSubBuffer()");
}

void GOTestSoundBufferStereoMutable::TestWholeBufferOperations() {
  GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(src, 2)
  GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(dst, 2)

  GOSoundBufferMutable &dynamicDst = dst;

  src.FillWith({1.0f, 2.0f, 3.0f, 4.0f});
  dynamicDst.FillWithSilence();
  GOAssert(has_items(dst, {0.0f, 0.0f, 0.0f, 0.0f}), "FillWithSilence()");

  dynamicDst.CopyFrom(src);
  GOAssert(has_items(dst, {1.0f, 2.0f, 3.0f, 4.0f}), "CopyFrom()");

  dynamicDst.AddFrom(src);
  GOAssert(has_items(dst, {2.0f, 4.0f, 6.0f, 8.0f}), "AddFrom()");

  dynamicDst.AddFrom(src, 0.5f);
  GOAssert(has_items(dst, {2.5f, 5.0f, 7.5f, 10.0f}), "AddFrom() with coeff");
}

void GOTestSoundBufferStereoMutable::TestChannelOperations() {
  // A run-time buffer with a number of channels other than the stereo one
  const unsigned nDynamicChannels = N_STEREO_CHANNELS + 1;

  GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(stereo, 2)
  GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(src, 2)
  GO_DECLARE_LOCAL_SOUND_BUFFER_MONO(mono, 2)
  GO_DECLARE_LOCAL_SOUND_BUFFER(dynamic, nDynamicChannels, 2)

  stereo.FillWithSilence();
  mono.FillWith({1.0f, 2.0f});
  stereo.CopyChannelFromMono(mono, 1);
  GOAssert(
    has_items(stereo, {0.0f, 1.0f, 0.0f, 2.0f}), "CopyChannelFromMono()");

  src.FillWith({10.0f, 20.0f, 30.0f, 40.0f});
  mono.CopyChannelFrom(src, 1);
  GOAssert(has_items(mono, {20.0f, 40.0f}), "mono CopyChannelFrom() stereo");

  mono.AddChannelFrom(src, 0);
  GOAssert(has_items(mono, {30.0f, 70.0f}), "mono AddChannelFrom() stereo");

  dynamic.FillWith({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f});
  stereo.CopyChannelFrom(dynamic, 2, 0);
  GOAssert(
    has_items(stereo, {3.0f, 1.0f, 6.0f, 2.0f}),
    "CopyChannelFrom() a buffer with a run-time number of channels");

  stereo.AddChannelFrom(src, 0, 1);
  GOAssert(has_items(stereo, {3.0f, 11.0f, 6.0f, 32.0f}), "AddChannelFrom()");

  stereo.AddChannelFrom(src, 1, 0, 0.5f);
  GOAssert(
    has_items(stereo, {13.0f, 11.0f, 26.0f, 32.0f}),
    "AddChannelFrom() with coeff");
}

void GOTestSoundBufferStereoMutable::run() {
  GO_RUN_TEST(TestFrames())
  GO_RUN_TEST(TestViews())
  GO_RUN_TEST(TestWholeBufferOperations())
  GO_RUN_TEST(TestChannelOperations())
}
