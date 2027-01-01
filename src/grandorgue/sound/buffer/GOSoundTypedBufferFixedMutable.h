/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERFIXEDMUTABLE_H
#define GOSOUNDTYPEDBUFFERFIXEDMUTABLE_H

#include <cassert>
#include <concepts>
#include <cstdint>
#include <span>

#include "GOSoundTypedBufferFixed.h"
#include "GOSoundTypedBufferIndexedMutableBase.h"
#include "GOSoundTypedBufferMutable.h"

/**
 * Mutable version of GOSoundTypedBufferFixed. It is not derived from it, but
 * converts to it. operator[] gives a Frame by its index.
 *
 * @tparam ItemType the type of one value (item)
 * @tparam nChannels the number of channels
 */
template <typename ItemType, unsigned nChannels>
class GOSoundTypedBufferFixedMutable
  : public GOSoundTypedBufferMutable<ItemType>,
    public GOSoundTypedBufferIndexedMutableBase<
      GOSoundTypedBufferFixedMutable<ItemType, nChannels>,
      GOSoundTypedFrame<ItemType, nChannels>> {
  using Base = GOSoundTypedBufferMutable<ItemType>;

public:
  using ReadOnlyBuffer = GOSoundTypedBufferFixed<ItemType, nChannels>;
  using Frame = typename ReadOnlyBuffer::Frame;
  using StorageElement = Frame;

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
  inline GOSoundTypedBufferFixedMutable(Frame *pFrames, unsigned nFrames)
    : Base(reinterpret_cast<ItemType *>(pFrames), nChannels, nFrames) {}

  inline GOSoundTypedBufferFixedMutable(
    const GOSoundTypedBufferFixedMutable &srcBuffer)
    = default;

  /** @return N_CHANNELS; see GOSoundTypedBufferMono::GetNChannels() */
  constexpr unsigned GetNChannels() const { return N_CHANNELS; }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferFixedMutable() : Base(nullptr, N_CHANNELS, 0) {}

public:
  /** A mutable fixed buffer is also a read-only one; shares its data. */
  inline operator ReadOnlyBuffer() const {
    return ReadOnlyBuffer(
      reinterpret_cast<const Frame *>(Base::GetData()), Base::GetNFrames());
  }

  /** @return All frames, for range-for and standard algorithms */
  inline std::span<Frame> GetFrames() {
    ItemType *pItems = Base::GetData();
    Frame *pFrames = reinterpret_cast<Frame *>(pItems);

    return {pFrames, Base::GetNFrames()};
  }

  /** The same for a const buffer. */
  inline std::span<const Frame> GetFrames() const {
    const ItemType *pItems = Base::GetData();
    const Frame *pFrames = reinterpret_cast<const Frame *>(pItems);

    return {pFrames, Base::GetNFrames()};
  }

  /**
   * See GOSoundTypedBuffer::fromBytes().
   * @param pBytes the first byte; must be aligned to alignof(ItemType)
   * @param nFrames Number of frames
   * @return A mutable buffer over the bytes
   */
  static inline GOSoundTypedBufferFixedMutable fromBytes(
    void *pBytes, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(Frame) == 0);
    return GOSoundTypedBufferFixedMutable(
      reinterpret_cast<Frame *>(pBytes), nFrames);
  }

  /**
   * Creates a mutable sub-buffer sharing the same memory.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable buffer over a subset of the data
   */
  inline GOSoundTypedBufferFixedMutable GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    Base::AssertFrameRange(firstFrameIndex, nFrames);
    return GOSoundTypedBufferFixedMutable(
      GetFrames().data() + firstFrameIndex, nFrames);
  }

  /*
  The channel operations are overridden only to keep the type of the
  destination: the base methods pass *this as Mutable<ItemType>, whose number of
  channels is read at run time. Here it is a constant, so the compiler knows the
  destination stride and may vectorise the loop. With C++23 deducing this, the
  base methods would see this type, and these overrides would not be needed.

  The gain of AddChannelFrom() depends on the processor. Measured on stereo
  float buffers, the vectorised loop is up to 1.6 times faster than the run-time
  stride on Arrow Lake, but up to 11% slower on Coffee Lake and Cascade Lake,
  and with coeff up to 16% slower on Cortex-A72. It is kept deliberately.
  */

  /** The same as in the base, but the destination stride is a constant. */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<ItemType>>
  inline void CopyChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    Base::copyChannel(srcBuffer, srcChannelI, dstChannelI, *this);
  }

  /** The same as in the base, but the destination stride is a constant. */
  inline void CopyChannelFromMono(
    const GOSoundTypedBufferMono<ItemType> &srcBuffer, unsigned dstChannelI) {
    // With C++23 std::views::zip, writing a mono channel into the frames would
    // be a loop over pairs of a source item and a destination frame
    Base::copyChannel(srcBuffer, 0, dstChannelI, *this);
  }

  /** The same as in the base, but the destination stride is a constant. */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<ItemType>>
  inline void AddChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI,
    float coeff) {
    Base::addChannel(srcBuffer, srcChannelI, coeff, dstChannelI, *this);
  }

  /** The same as in the base, but the destination stride is a constant. */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<ItemType>>
  inline void AddChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    Base::addChannel(srcBuffer, srcChannelI, dstChannelI, *this);
  }
};

/**
 * Declares a local fixed sound buffer on the stack, over an array of nFrames
 * frames. See GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER.
 *
 * @param ItemType The type of one sound item
 * @param nChannels Number of channels, a constant
 * @param varName The name of the GOSoundTypedBufferFixedMutable variable
 * @param nFrames Number of frames
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_FIXED(                             \
  ItemType, nChannels, varName, nFrames)                                       \
  GOSoundTypedFrame<ItemType, nChannels> varName##Memory[nFrames];             \
  GOSoundTypedBufferFixedMutable<ItemType, nChannels> varName(                 \
    varName##Memory, nFrames);

#endif /* GOSOUNDTYPEDBUFFERFIXEDMUTABLE_H */
