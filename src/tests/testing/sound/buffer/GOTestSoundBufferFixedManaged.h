/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDBUFFERFIXEDMANAGED_H
#define GOTESTSOUNDBUFFERFIXEDMANAGED_H

#include "GOTest.h"

/**
 * Tests of the managed buffers with a compile-time number of channels, stereo
 * and mono.
 */
class GOTestSoundBufferFixedManaged : public GOTest {
private:
  static const std::string TEST_NAME;

  /** Tests one managed buffer type. */
  template <typename ManagedType> void TestAllocationAndResize();
  template <typename ManagedType> void TestCopyMoveAndSwap();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDBUFFERFIXEDMANAGED_H */
