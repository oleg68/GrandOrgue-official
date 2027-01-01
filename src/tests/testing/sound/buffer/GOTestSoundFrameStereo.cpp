/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundFrameStereo.h"

#include <cstdint>

#include "sound/buffer/GOSoundFrameStereo.h"

#include "GOTestScope.h"

const std::string GOTestSoundFrameStereo::TEST_NAME = "GOTestSoundFrameStereo";

// The arithmetic of a frame works in constant expressions
static constexpr GOSoundFrameStereo compute_frame() {
  GOSoundFrameStereo frame = GOSoundFrameStereo::createFilledWith(2.0f);

  frame += frame;
  frame *= 0.5f;
  return frame;
}

static_assert(compute_frame()[0] == 2.0f && compute_frame()[1] == 2.0f);

void GOTestSoundFrameStereo::TestConversionAndFilling() {
  const GOSoundTypedFrameStereo<int16_t> intFrame = {100, -200};
  const GOSoundFrameStereo converted
    = GOSoundFrameStereo::convertFrom(intFrame);

  GOAssert(
    converted[0] == 100.0f && converted[1] == -200.0f,
    "convertFrom int16_t to float");

  const GOSoundFrameStereo filled = GOSoundFrameStereo::createFilledWith(7.5f);

  GOAssert(filled[0] == 7.5f && filled[1] == 7.5f, "createFilledWith");
}

void GOTestSoundFrameStereo::TestArithmetic() {
  GOSoundFrameStereo frame = {1.0f, 2.0f};

  frame += GOSoundFrameStereo{10.0f, 20.0f};
  GOAssert(frame[0] == 11.0f && frame[1] == 22.0f, "+=");

  frame += frame;
  GOAssert(frame[0] == 22.0f && frame[1] == 44.0f, "frame += frame");

  frame *= 0.25f;
  GOAssert(frame[0] == 5.5f && frame[1] == 11.0f, "*=");
}

void GOTestSoundFrameStereo::run() {
  GO_RUN_TEST(TestConversionAndFilling())
  GO_RUN_TEST(TestArithmetic())
}
