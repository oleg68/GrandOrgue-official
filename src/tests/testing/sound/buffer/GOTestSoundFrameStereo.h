/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDFRAMESTEREO_H
#define GOTESTSOUNDFRAMESTEREO_H

#include "GOTest.h"

/** Tests of the float stereo frame. */
class GOTestSoundFrameStereo : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestConversionAndFilling();
  void TestArithmetic();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDFRAMESTEREO_H */
