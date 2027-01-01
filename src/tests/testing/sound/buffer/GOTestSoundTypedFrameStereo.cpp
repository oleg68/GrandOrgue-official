/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedFrameStereo.h"

#include <cstdint>

#include "sound/buffer/GOSoundFrameStereo.h"

#include "GOTestScope.h"

const std::string GOTestSoundTypedFrameStereo::TEST_NAME
  = "GOTestSoundTypedFrameStereo";

using Int16Frame = GOSoundTypedFrameStereo<int16_t>;

void GOTestSoundTypedFrameStereo::TestConversionAndFilling() {
  const GOSoundFrameStereo fractionalFrame = {2.75f, -2.75f};
  const Int16Frame truncated = Int16Frame::convertFrom(fractionalFrame);

  GOAssert(
    truncated[0] == 2 && truncated[1] == -2,
    "convertFrom float to int16_t truncates toward zero");

  const Int16Frame filled = Int16Frame::createFilledWith(7);

  GOAssert(filled[0] == 7 && filled[1] == 7, "createFilledWith");
}

void GOTestSoundTypedFrameStereo::TestArithmetic() {
  Int16Frame frame = {11, -11};

  frame *= 0.5f;
  GOAssert(frame[0] == 5 && frame[1] == -5, "*= truncates toward zero");

  frame += frame;
  GOAssert(frame[0] == 10 && frame[1] == -10, "+=");
}

void GOTestSoundTypedFrameStereo::run() {
  GO_RUN_TEST(TestConversionAndFilling())
  GO_RUN_TEST(TestArithmetic())
}
