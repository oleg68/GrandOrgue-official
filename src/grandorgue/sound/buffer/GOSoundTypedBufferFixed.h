/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERFIXED_H
#define GOSOUNDTYPEDBUFFERFIXED_H

#include <cassert>
#include <cstdint>
#include <span>
#include <type_traits>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferIndexedBase.h"
#include "GOSoundTypedFrame.h"

/**
 * A read-only interleaved buffer whose number of channels is known at compile
 * time. It keeps the data as an array of frames. operator[] gives a Frame by
 * its index.
 *
 * It is also a GOSoundTypedBuffer<ItemType>, which sees the array of frames as
 * an array of items. The static_asserts guarantee that the items of the
 * consecutive frames are contiguous.
 *
 * @tparam ItemType the type of one value (item)
 * @tparam nChannels the number of channels
 */
template <typename ItemType, unsigned nChannels>
class GOSoundTypedBufferFixed : public GOSoundTypedBuffer<ItemType>,
                                public GOSoundTypedBufferIndexedBase<
                                  GOSoundTypedBufferFixed<ItemType, nChannels>,
                                  GOSoundTypedFrame<ItemType, nChannels>> {
  using Base = GOSoundTypedBuffer<ItemType>;

public:
  using Frame = GOSoundTypedFrame<ItemType, nChannels>;
  using StorageElement = Frame;

  static_assert(nChannels > 0);
  static_assert(sizeof(Frame) == nChannels * sizeof(ItemType));
  static_assert(alignof(Frame) == alignof(ItemType));
  static_assert(std::is_standard_layout_v<Frame>);

  // The number of channels known at compile time
  static constexpr unsigned N_CHANNELS = nChannels;

  /** The same as in GOSoundTypedBufferData, but an element is a frame. */
  static inline unsigned getNElements(
    unsigned shapeNChannels, unsigned shapeNFrames) {
    assert(shapeNChannels == N_CHANNELS);
    return shapeNFrames;
  }

  /**
   * @param pFrames Pointer to nFrames frames
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferFixed(const Frame *pFrames, unsigned nFrames)
    : Base(reinterpret_cast<const ItemType *>(pFrames), nChannels, nFrames) {}

  inline GOSoundTypedBufferFixed(const GOSoundTypedBufferFixed &srcBuffer)
    = default;

  /** @return N_CHANNELS; see GOSoundTypedBufferMono::GetNChannels() */
  constexpr unsigned GetNChannels() const { return N_CHANNELS; }

protected:
  // Subclasses may create an invalid instance and then call Assign
  inline GOSoundTypedBufferFixed() : Base(nullptr, N_CHANNELS, 0) {}

public:
  /**
   * See GOSoundTypedBuffer::fromBytes().
   * @param pBytes the first byte; must be aligned to alignof(ItemType)
   * @param nFrames Number of frames
   * @return A buffer over the bytes
   */
  static inline GOSoundTypedBufferFixed fromBytes(
    const void *pBytes, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(Frame) == 0);
    return GOSoundTypedBufferFixed(
      reinterpret_cast<const Frame *>(pBytes), nFrames);
  }

  /** @return All frames, for range-for and standard algorithms */
  inline std::span<const Frame> GetFrames() const {
    return {
      reinterpret_cast<const Frame *>(Base::GetData()), Base::GetNFrames()};
  }

  /**
   * Create a sub-buffer that shares the same memory.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A buffer over a subset of the data
   */
  inline GOSoundTypedBufferFixed GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) const {
    Base::AssertFrameRange(firstFrameIndex, nFrames);
    return GOSoundTypedBufferFixed(
      GetFrames().data() + firstFrameIndex, nFrames);
  }
};

#endif /* GOSOUNDTYPEDBUFFERFIXED_H */
