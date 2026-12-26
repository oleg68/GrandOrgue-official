/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTSOUNDTYPEDBUFFER_H
#define GOTESTSOUNDTYPEDBUFFER_H

#include "GOTest.h"

/**
 * Tests that the typed sound buffer templates are not tied to float: they are
 * instantiated with int16_t. All ten templates are explicitly instantiated
 * in the .cpp, so every member compiles for an integer item type. The values
 * are checked where the result depends on the item type or on the ownership:
 * fromBytes(), GetNBytes(), GetItems(), FillWith(), the typed local-buffer
 * macros, GetSubBuffer() of the mono buffers, and Resize()/move of the managed
 * buffers.
 */
class GOTestSoundTypedBuffer : public GOTest {
private:
  static const std::string TEST_NAME;

  void TestFromBytes();
  void TestMutableOperations();
  void TestMutableChannelOperations();
  void TestPlanarConversions();
  void TestManaged();
  void TestManagedResizeAndMove();
  void TestNBytesAndMacros();
  void TestMonoSubBuffers();
  void TestItems();
  void TestTypeTraits();

public:
  std::string GetName() override { return TEST_NAME; }
  void run() override;
};

#endif /* GOTESTSOUNDTYPEDBUFFER_H */
