/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDTYPEDBUFFERSTEREOMUTABLE_H
#define GOTESTSOUNDTYPEDBUFFERSTEREOMUTABLE_H

#include "GOTest.h"

/** Tests of the mutable stereo buffer with int16_t items. */
class GOTestSoundTypedBufferStereoMutable : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestChannelOperations();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDTYPEDBUFFERSTEREOMUTABLE_H */
