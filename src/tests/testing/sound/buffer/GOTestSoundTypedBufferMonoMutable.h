/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDTYPEDBUFFERMONOMUTABLE_H
#define GOTESTSOUNDTYPEDBUFFERMONOMUTABLE_H

#include "GOTest.h"

/** Tests of the mutable mono buffer with int16_t items. */
class GOTestSoundTypedBufferMonoMutable : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestIndexingAndConversion();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDTYPEDBUFFERMONOMUTABLE_H */
