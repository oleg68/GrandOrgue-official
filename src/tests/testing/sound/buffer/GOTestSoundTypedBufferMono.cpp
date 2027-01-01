/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBufferMono.h"

#include <cstdint>

#include "sound/buffer/GOSoundTypedBufferMono.h"

#include "GOTestScope.h"

// Instantiate all members of the mixin; the buffer itself is instantiated in
// GOTestSoundTypedBuffer
template class GOSoundTypedBufferIndexedBase<
  GOSoundTypedBufferMono<int16_t>,
  int16_t>;

const std::string GOTestSoundTypedBufferMono::TEST_NAME
  = "GOTestSoundTypedBufferMono";

void GOTestSoundTypedBufferMono::TestIndexing() {
  const int16_t items[3] = {11, 21, 31};
  const GOSoundTypedBufferMono<int16_t> buffer(items, 3);

  GOAssert(&buffer[2] == items + 2 && buffer[2] == 31, "operator[]");
}

void GOTestSoundTypedBufferMono::run() { GO_RUN_TEST(TestIndexing()) }
