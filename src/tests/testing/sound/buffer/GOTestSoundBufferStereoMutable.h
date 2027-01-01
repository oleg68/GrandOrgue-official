/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDBUFFERSTEREOMUTABLE_H
#define GOTESTSOUNDBUFFERSTEREOMUTABLE_H

#include "GOTest.h"

/** Tests of the mutable stereo buffer. */
class GOTestSoundBufferStereoMutable : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestFrames();
  void TestViews();
  void TestWholeBufferOperations();
  void TestChannelOperations();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDBUFFERSTEREOMUTABLE_H */
