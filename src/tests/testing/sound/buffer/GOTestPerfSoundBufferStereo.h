/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOTESTPERFSOUNDBUFFERSTEREO_H
#define GOTESTPERFSOUNDBUFFERSTEREO_H

#include "GOTestPerfSoundBufferBase.h"

/**
 * Performance of the stereo buffers with float and int16_t items. The channel
 * operations are measured on the buffers whose number of channels is known at
 * compile time.
 */
class GOTestPerfSoundBufferStereo : public GOTestPerfSoundBufferBase {
private:
  static const std::string TEST_NAME;

  /** Measures the operations on a whole stereo buffer. */
  template <typename ItemType> void TestPerfWholeBuffer();

  /** Measures the channel operations. */
  template <typename ItemType> void TestPerfChannels();

public:
  std::string GetName() override { return TEST_NAME; }
  bool setUp() override;
  void run() override;
};

#endif /* GOTESTPERFSOUNDBUFFERSTEREO_H */
