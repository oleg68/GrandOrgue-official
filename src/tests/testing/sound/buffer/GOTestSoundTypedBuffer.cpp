/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2024-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOTestSoundTypedBuffer.h"

#include <cstdint>
#include <type_traits>
#include <utility>

#include "sound/buffer/GOSoundBuffer.h"
#include "sound/buffer/GOSoundBufferMono.h"
#include "sound/buffer/GOSoundBufferMutableMono.h"
#include "sound/buffer/GOSoundTypedBufferManaged.h"
#include "sound/buffer/GOSoundTypedBufferMutable.h"
#include "sound/buffer/GOSoundTypedBufferMutableMono.h"
#include "sound/buffer/GOSoundTypedBufferPlanarManaged.h"
#include "sound/buffer/GOSoundTypedBufferPlanarMutable.h"

#include "GOTestScope.h"

using SampleType = int16_t;

// Instantiate all members of every template for an integer item type
template class GOSoundTypedBuffer<SampleType>;
template class GOSoundTypedBufferMutable<SampleType>;
template class GOSoundTypedBufferMono<SampleType>;
template class GOSoundTypedBufferMutableMono<SampleType>;
template class GOSoundTypedBufferPlanar<SampleType>;
template class GOSoundTypedBufferPlanarMutable<SampleType>;
template class GOSoundTypedBufferManaged<SampleType>;
template class GOSoundTypedBufferPlanarManaged<SampleType>;

const std::string GOTestSoundTypedBuffer::TEST_NAME = "GOTestSoundTypedBuffer";

void GOTestSoundTypedBuffer::TestFromBytes() {
  // An array of the item type guarantees alignment
  SampleType items[6] = {10, 11, 20, 21, 30, 31};
  void *pBytes = items;

  const auto view = GOSoundTypedBuffer<SampleType>::fromBytes(pBytes, 2, 3);

  GOAssert(view.GetData() == items, "fromBytes: data pointer");
  GOAssert(
    view.GetNChannels() == 2 && view.GetNFrames() == 3, "fromBytes: shape");
  GOAssert(view.GetData()[3] == 21, "fromBytes: item value");

  auto mutableView
    = GOSoundTypedBufferMutable<SampleType>::fromBytes(pBytes, 2, 3);

  mutableView.GetData()[0] = 99;
  GOAssert(items[0] == 99, "mutable fromBytes writes to the memory");

  const auto mono = GOSoundTypedBufferMono<SampleType>::fromBytes(pBytes, 6);

  GOAssert(mono.GetNChannels() == 1 && mono.GetNFrames() == 6, "mono shape");

  auto mutableMono
    = GOSoundTypedBufferMutableMono<SampleType>::fromBytes(pBytes, 6);

  mutableMono.GetData()[5] = 77;
  GOAssert(items[5] == 77, "mutable mono fromBytes writes to the memory");

  const auto planar
    = GOSoundTypedBufferPlanar<SampleType>::fromBytes(pBytes, 2, 3);

  GOAssert(
    planar.GetChannelBuffer(1).GetData() == items + 3,
    "planar fromBytes: channel 1 starts after channel 0");

  auto mutablePlanar
    = GOSoundTypedBufferPlanarMutable<SampleType>::fromBytes(pBytes, 3, 2);

  mutablePlanar.GetChannelBuffer(2).GetData()[1] = 55;
  GOAssert(items[5] == 55, "mutable planar fromBytes writes to the memory");

  // The same for float
  alignas(float) unsigned char floatBytes[4 * sizeof(float)] = {};
  const auto floatView = GOSoundBuffer::fromBytes(floatBytes, 2, 2);

  GOAssert(
    floatView.GetData() == reinterpret_cast<const float *>(floatBytes),
    "float fromBytes: data pointer");
}

void GOTestSoundTypedBuffer::TestMutableOperations() {
  SampleType dstItems[6] = {};
  SampleType srcItems[6] = {1, 2, 3, 4, 5, 6};
  GOSoundTypedBufferMutable<SampleType> dst(dstItems, 2, 3);
  GOSoundTypedBufferMutable<SampleType> src(srcItems, 2, 3);

  dst.CopyFrom(src);
  GOAssert(dstItems[4] == 5, "CopyFrom");

  dst.AddFrom(src);
  GOAssert(dstItems[4] == 10, "AddFrom");

  dst.FillWithSilence();
  GOAssert(dstItems[0] == 0 && dstItems[5] == 0, "FillWithSilence");

  dst.AddFrom(src, 2.0f);
  GOAssert(dstItems[4] == 10 && dstItems[5] == 12, "AddFrom with coefficient");

  dst.FillWith({6, 5, 4, 3, 2, 1});
  GOAssert(dstItems[0] == 6 && dstItems[5] == 1, "FillWith");

  const auto sub = dst.GetSubBuffer(1, 2);

  GOAssert(
    sub.GetData() == dstItems + 2 && sub.GetNFrames() == 2, "GetSubBuffer");
}

void GOTestSoundTypedBuffer::TestMutableChannelOperations() {
  SampleType dstItems[6] = {};
  SampleType srcItems[6] = {1, 2, 3, 4, 5, 6};
  GOSoundTypedBufferMutable<SampleType> dst(dstItems, 2, 3);
  GOSoundTypedBufferMutable<SampleType> src(srcItems, 2, 3);

  dst.CopyChannelFrom(src, 1, 0);
  GOAssert(
    dstItems[0] == 2 && dstItems[2] == 4 && dstItems[4] == 6
      && dstItems[1] == 0,
    "CopyChannelFrom");

  dst.AddChannelFrom(src, 0, 1);
  GOAssert(dstItems[1] == 1 && dstItems[5] == 5, "AddChannelFrom");

  dst.AddChannelFrom(src, 0, 1, 2.0f);
  GOAssert(
    dstItems[1] == 3 && dstItems[5] == 15, "AddChannelFrom with coefficient");

  SampleType monoItems[3] = {};
  GOSoundTypedBufferMutableMono<SampleType> mono(monoItems, 3);

  mono.CopyChannelFrom(src, 1);
  GOAssert(monoItems[0] == 2 && monoItems[2] == 6, "Mono CopyChannelFrom");
  mono.AddChannelFrom(src, 0);
  GOAssert(monoItems[0] == 3 && monoItems[2] == 11, "Mono AddChannelFrom");

  dst.CopyChannelFromMono(mono, 0);
  GOAssert(dstItems[0] == 3 && dstItems[4] == 11, "CopyChannelFromMono");
}

void GOTestSoundTypedBuffer::TestPlanarConversions() {
  SampleType interleavedItems[6] = {1, 10, 2, 20, 3, 30};
  SampleType planarItems[6] = {};
  GOSoundTypedBufferMutable<SampleType> interleaved(interleavedItems, 2, 3);
  GOSoundTypedBufferPlanarMutable<SampleType> planar(planarItems, 2, 3);

  planar.DeinterleaveFrom(interleaved);
  GOAssert(
    planarItems[0] == 1 && planarItems[2] == 3 && planarItems[3] == 10
      && planarItems[5] == 30,
    "DeinterleaveFrom");

  planar.AddDeinterleavedFrom(interleaved);
  GOAssert(planarItems[0] == 2 && planarItems[5] == 60, "AddDeinterleavedFrom");

  SampleType backItems[6] = {};
  GOSoundTypedBufferMutable<SampleType> back(backItems, 2, 3);

  planar.InterleaveTo(back);
  GOAssert(
    backItems[0] == 2 && backItems[1] == 20 && backItems[5] == 60,
    "InterleaveTo");

  planar.AddChannelFrom(planar, 0, 1, 0.5f);
  GOAssert(
    planarItems[3] == 21 && planarItems[5] == 63,
    "Planar AddChannelFrom with coefficient");
}

void GOTestSoundTypedBuffer::TestManaged() {
  GOSoundTypedBufferManaged<SampleType> managed(2, 3);

  managed.FillWith({1, 2, 3, 4, 5, 6});

  GOSoundTypedBufferManaged<SampleType> copy(managed);

  GOAssert(copy.GetData() != managed.GetData(), "copy has own memory");
  GOAssert(copy.GetData()[4] == 5, "copy has the data");

  GOSoundTypedBufferManaged<SampleType> moved(std::move(copy));

  GOAssert(moved.GetData()[5] == 6 && !copy.IsValid(), "move");

  managed.Resize(1, 2);
  GOAssert(managed.GetNItems() == 2, "Resize");

  const SampleType *movedData = moved.GetData();
  const SampleType *managedData = managed.GetData();

  swap(managed, moved);
  GOAssert(
    managed.GetNChannels() == 2 && moved.GetNChannels() == 1, "swap shapes");
  GOAssert(
    managed.GetData() == movedData && moved.GetData() == managedData
      && managed.GetData()[5] == 6,
    "swap exchanges the memory");

  GOSoundTypedBufferPlanarManaged<SampleType> planar(2, 2);

  planar.FillWithSilence();
  GOAssert(planar.IsValid() && planar.GetData()[3] == 0, "planar managed");
}

void GOTestSoundTypedBuffer::TestManagedResizeAndMove() {
  GOSoundTypedBufferManaged<SampleType> managed(2, 3);

  managed.FillWith({1, 2, 3, 4, 5, 6});

  // Copy assignment from a read-only view
  GOSoundTypedBufferManaged<SampleType> assigned;
  const GOSoundTypedBuffer<SampleType> view(managed.GetData(), 2, 3);

  assigned = view;
  GOAssert(
    assigned.GetData() != managed.GetData() && assigned.GetData()[5] == 6,
    "copy assignment from a read-only buffer copies the data");

  // Move assignment
  GOSoundTypedBufferManaged<SampleType> movedTo;
  const SampleType *assignedData = assigned.GetData();

  movedTo = std::move(assigned);
  GOAssert(
    movedTo.GetData() == assignedData && !assigned.IsValid(),
    "move assignment takes the memory");

  // Resize to an empty shape frees the memory
  movedTo.Resize(0, 0);
  GOAssert(
    !movedTo.IsValid() && !movedTo.GetData(),
    "Resize(0, 0) releases the memory");

  // The same for the planar one
  GOSoundTypedBufferPlanarManaged<SampleType> planar(2, 2);
  GOSoundTypedBufferPlanarManaged<SampleType> planarMoved(std::move(planar));

  GOAssert(planarMoved.IsValid() && !planar.IsValid(), "planar move");
  planarMoved.Resize(0, 0);
  GOAssert(!planarMoved.IsValid(), "planar Resize(0, 0)");
}

void GOTestSoundTypedBuffer::TestNBytesAndMacros() {
  const GOSoundTypedBuffer<SampleType> interleaved(nullptr, 2, 3);
  const GOSoundTypedBufferPlanar<SampleType> planar(nullptr, 3, 4);

  GOAssert(
    interleaved.GetNBytes() == 6 * sizeof(SampleType), "GetNBytes of 16 bit");
  GOAssert(
    planar.GetNBytes() == 12 * sizeof(SampleType),
    "planar GetNBytes of 16 bit");

  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER(SampleType, local, 2, 3)
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO(SampleType, localMono, 4)
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_PLANAR(SampleType, localPlanar, 3, 2)

  GOAssert(
    local.GetNChannels() == 2 && local.GetNFrames() == 3
      && local.GetData() == localMemory,
    "typed local macro");
  GOAssert(
    localMono.GetNChannels() == 1 && localMono.GetNFrames() == 4
      && localMono.GetData() == localMonoMemory,
    "typed local mono macro");
  GOAssert(
    localPlanar.GetNChannels() == 3 && localPlanar.GetNFrames() == 2
      && localPlanar.GetData() == localPlanarMemory,
    "typed local planar macro");
}

void GOTestSoundTypedBuffer::TestMonoSubBuffers() {
  SampleType items[5] = {1, 2, 3, 4, 5};
  GOSoundTypedBufferMutableMono<SampleType> mutableMono(items, 5);
  const auto mutableSub = mutableMono.GetSubBuffer(2, 3);

  GOAssert(
    mutableSub.GetData() == items + 2 && mutableSub.GetNFrames() == 3
      && mutableSub.GetNChannels() == 1,
    "MutableMono GetSubBuffer");

  const GOSoundTypedBufferMono<SampleType> mono(mutableMono);
  const auto sub = mono.GetSubBuffer(1, 2);

  GOAssert(
    sub.GetData() == items + 1 && sub.GetNFrames() == 2
      && sub.GetNChannels() == 1,
    "Mono GetSubBuffer");
}

void GOTestSoundTypedBuffer::TestTypeTraits() {
  // There is deliberately no conversion from an arbitrary GOSoundBuffer
  static_assert(
    !std::is_constructible_v<GOSoundBufferMono, const GOSoundBuffer &>);
  // A mutable mono buffer converts to the read-only one implicitly
  static_assert(
    std::is_convertible_v<GOSoundBufferMutableMono, GOSoundBufferMono>);
  // Buffers are value-like wrappers
  static_assert(std::is_trivially_copyable_v<GOSoundBuffer>);
}

void GOTestSoundTypedBuffer::run() {
  GO_RUN_TEST(TestFromBytes())
  GO_RUN_TEST(TestMutableOperations())
  GO_RUN_TEST(TestMutableChannelOperations())
  GO_RUN_TEST(TestPlanarConversions())
  GO_RUN_TEST(TestManaged())
  GO_RUN_TEST(TestManagedResizeAndMove())
  GO_RUN_TEST(TestNBytesAndMacros())
  GO_RUN_TEST(TestMonoSubBuffers())
  GO_RUN_TEST(TestTypeTraits())
}
