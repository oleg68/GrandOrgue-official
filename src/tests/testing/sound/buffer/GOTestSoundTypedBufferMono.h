/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDTYPEDBUFFERMONO_H
#define GOTESTSOUNDTYPEDBUFFERMONO_H

#include "GOTest.h"

/** Tests of the read-only mono buffer with int16_t items. */
class GOTestSoundTypedBufferMono : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestIndexing();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDTYPEDBUFFERMONO_H */
