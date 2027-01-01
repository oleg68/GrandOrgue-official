/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundBufferFixedManaged.h"

#include <algorithm>
#include <utility>

#include "sound/buffer/GOSoundBufferMonoManaged.h"
#include "sound/buffer/GOSoundBufferStereoManaged.h"

#include "GOTestScope.h"

const std::string GOTestSoundBufferFixedManaged::TEST_NAME
  = "GOTestSoundBufferFixedManaged";

// The number of channels seen through the root of the buffers
static unsigned get_root_n_channels(const GOSoundBufferBase &buffer) {
  return buffer.GetNChannels();
}

// Fills the buffer with different values
static void fill_with_numbers(GOSoundBufferMutable &buffer) {
  float value = 1.0f;

  for (float &item : buffer.GetItems())
    item = value++;
}

template <typename ManagedType>
void GOTestSoundBufferFixedManaged::TestAllocationAndResize() {
  constexpr unsigned nChannels = ManagedType::N_CHANNELS;
  ManagedType buffer;

  GOAssert(
    !buffer.IsValid() && get_root_n_channels(buffer) == nChannels,
    "a default buffer is invalid and has N_CHANNELS");

  buffer.Resize(4);
  GOAssert(
    buffer.IsValid() && buffer.GetNFrames() == 4
      && buffer.GetNItems() == 4 * nChannels,
    "Resize() allocates");

  const float *pData = buffer.GetData();

  buffer.Resize(4);
  GOAssert(buffer.GetData() == pData, "Resize() to the same size keeps data");

  buffer.Resize(8);
  fill_with_numbers(buffer);
  GOAssert(buffer.GetNFrames() == 8, "Resize() to a larger size");

  buffer.Resize(0);
  GOAssert(
    !buffer.IsValid() && get_root_n_channels(buffer) == nChannels,
    "Resize(0) keeps N_CHANNELS");

  const ManagedType sized(2);

  GOAssert(sized.IsValid() && sized.GetNFrames() == 2, "construction by size");
}

template <typename ManagedType>
void GOTestSoundBufferFixedManaged::TestCopyMoveAndSwap() {
  constexpr unsigned nChannels = ManagedType::N_CHANNELS;
  ManagedType src(3);

  fill_with_numbers(src);

  const auto isSameAsSrc = [&src](const ManagedType &buffer) {
    return std::ranges::equal(buffer.GetItems(), src.GetItems());
  };

  const ManagedType copy(src);

  GOAssert(isSameAsSrc(copy) && copy.GetData() != src.GetData(), "copying");

  const typename ManagedType::ReadOnlyBuffer view = src;
  const ManagedType copyOfView(view);

  GOAssert(isSameAsSrc(copyOfView), "copying a read-only view");

  // A mutable buffer that does not own the memory
  const auto mutableView = src.GetSubBuffer(0, src.GetNFrames());
  const ManagedType copyOfMutable(mutableView);

  GOAssert(
    isSameAsSrc(copyOfMutable) && copyOfMutable.GetData() != src.GetData(),
    "copying a mutable view");

  ManagedType assigned;

  assigned = src;
  GOAssert(isSameAsSrc(assigned), "copy assignment");

  ManagedType assignedFromMutable;
  ManagedType assignedFromView;

  assignedFromMutable = mutableView;
  assignedFromView = view;
  GOAssert(isSameAsSrc(assignedFromMutable), "assignment from a mutable view");
  GOAssert(isSameAsSrc(assignedFromView), "assignment from a read-only view");

  const ManagedType &assignedRef = assigned;

  assigned = assignedRef;
  GOAssert(isSameAsSrc(assigned), "self assignment");

  ManagedType moved(std::move(assigned));

  GOAssert(isSameAsSrc(moved), "move construction");
  GOAssert(
    !assigned.IsValid() && get_root_n_channels(assigned) == nChannels,
    "a moved-from buffer keeps N_CHANNELS");

  assigned = std::move(moved);
  GOAssert(isSameAsSrc(assigned), "move assignment");
  GOAssert(
    !moved.IsValid() && get_root_n_channels(moved) == nChannels,
    "a move-assigned-from buffer keeps N_CHANNELS");

  swap(assigned, moved);
  GOAssert(isSameAsSrc(moved), "swap moves the data");
  GOAssert(
    !assigned.IsValid() && get_root_n_channels(assigned) == nChannels,
    "swap with an empty buffer keeps N_CHANNELS");

  assigned.Resize(2);
  GOAssert(assigned.IsValid(), "an emptied buffer can be resized");
}

void GOTestSoundBufferFixedManaged::run() {
  GO_RUN_TEST(TestAllocationAndResize<GOSoundBufferStereoManaged>())
  GO_RUN_TEST(TestAllocationAndResize<GOSoundBufferMonoManaged>())
  GO_RUN_TEST(TestCopyMoveAndSwap<GOSoundBufferStereoManaged>())
  GO_RUN_TEST(TestCopyMoveAndSwap<GOSoundBufferMonoManaged>())
}
