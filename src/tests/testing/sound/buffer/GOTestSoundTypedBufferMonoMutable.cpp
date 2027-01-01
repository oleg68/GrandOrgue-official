/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBufferMonoMutable.h"

#include <cstdint>

#include "sound/buffer/GOSoundTypedBufferMonoMutable.h"

#include "GOTestScope.h"

// Instantiate all members of the mixins; the buffer itself is instantiated in
// GOTestSoundTypedBuffer
template class GOSoundTypedBufferIndexedBase<
  GOSoundTypedBufferMonoMutable<int16_t>,
  int16_t>;
template class GOSoundTypedBufferIndexedMutableBase<
  GOSoundTypedBufferMonoMutable<int16_t>,
  int16_t>;

const std::string GOTestSoundTypedBufferMonoMutable::TEST_NAME
  = "GOTestSoundTypedBufferMonoMutable";

void GOTestSoundTypedBufferMonoMutable::TestIndexingAndConversion() {
  int16_t items[3] = {11, 21, 31};
  GOSoundTypedBufferMonoMutable<int16_t> buffer(items, 3);

  buffer[1] = 99;
  GOAssert(items[1] == 99, "operator[] writes to the memory");

  const GOSoundTypedBufferMono<int16_t> readOnly = buffer;

  GOAssert(
    readOnly.GetData() == items && readOnly.GetNFrames() == 3,
    "conversion to the read-only buffer shares the data");
}

void GOTestSoundTypedBufferMonoMutable::run() {
  GO_RUN_TEST(TestIndexingAndConversion())
}
