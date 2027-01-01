/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDBUFFERFIXEDMUTABLE_H
#define GOTESTSOUNDBUFFERFIXEDMUTABLE_H

#include "GOTest.h"

/**
 * Tests of the fixed buffers of float items with a number of channels other
 * than that of the mono and stereo buffers.
 */
class GOTestSoundBufferFixedMutable : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestThreeChannels();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDBUFFERFIXEDMUTABLE_H */
