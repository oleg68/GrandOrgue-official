/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMONOMUTABLE_H
#define GOSOUNDTYPEDBUFFERMONOMUTABLE_H

#include <cassert>
#include <concepts>
#include <cstdint>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferIndexedMutableBase.h"
#include "GOSoundTypedBufferMono.h"
#include "GOSoundTypedBufferMutable.h"

/**
 * Specialized mutable buffer for mono operations.
 * Provides methods for working with single channel data.
 *
 * In a mono buffer a frame is one item; operator[] gives it by the frame index.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferMonoMutable
  : public GOSoundTypedBufferMutable<T>,
    public GOSoundTypedBufferIndexedMutableBase<
      GOSoundTypedBufferMonoMutable<T>,
      T> {
  using Base = GOSoundTypedBufferMutable<T>;

public:
  // The read-only counterpart is mono too, so a managed mono buffer cannot be
  // copied from a multi-channel one
  using ReadOnlyBuffer = GOSoundTypedBufferMono<T>;

  // The number of channels known at compile time
  static constexpr unsigned N_CHANNELS = 1;

  /** @return N_CHANNELS; see GOSoundTypedBufferMono::GetNChannels() */
  constexpr unsigned GetNChannels() const { return N_CHANNELS; }

  /**
   * Constructor for a mono mutable buffer.
   * @param pData Pointer to nFrames sound items
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMonoMutable(T *pData, unsigned nFrames)
    : Base(pData, 1, nFrames) {}

  inline GOSoundTypedBufferMonoMutable(
    const GOSoundTypedBufferMonoMutable &srcBuffer)
    = default;

  /**
   * Views raw bytes as a mutable mono buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nFrames Number of frames
   * @return A mutable mono buffer over the bytes
   */
  static inline GOSoundTypedBufferMonoMutable fromBytes(
    void *pBytes, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferMonoMutable(
      reinterpret_cast<T *>(pBytes), nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferMonoMutable() : Base(nullptr, N_CHANNELS, 0) {}

public:
  /**
   * Creates a mutable mono sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable mono buffer over a subset of the data
   */
  inline GOSoundTypedBufferMonoMutable GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    Base::AssertFrameRange(firstFrameIndex, nFrames);
    return GOSoundTypedBufferMonoMutable(
      Base::GetData()
        + firstFrameIndex, // Mono buffer: frame index = item index
      nFrames);
  }

  /** A mutable mono buffer is also a read-only one; shares its data. */
  inline operator ReadOnlyBuffer() const {
    return ReadOnlyBuffer(Base::GetData(), Base::GetNFrames());
  }

  /**
   * Copies one channel of a source buffer with the same number of frames.
   * @param srcBuffer Source buffer to copy from
   * @param srcChannelI Channel index in srcBuffer (0-based)
   */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<T>>
  inline void CopyChannelFrom(
    const SrcBufferType &srcBuffer, unsigned srcChannelI) {
    Base::copyChannel(srcBuffer, srcChannelI, 0, *this);
  }

  /**
   * Adds one channel of a source buffer with the same number of frames.
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Channel index in srcBuffer (0-based)
   */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<T>>
  inline void AddChannelFrom(
    const SrcBufferType &srcBuffer, unsigned srcChannelI) {
    Base::addChannel(srcBuffer, srcChannelI, 0, *this);
  }
};

/**
 * Declares a local mono sound buffer on the stack.
 *
 * Creates an array named <varName>Memory with nFrames sound items, and a
 * GOSoundTypedBufferMonoMutable<T> object named <varName> that wraps it.
 *
 * ATTENTION: Don't create too large buffers on the stack to avoid stack
 * overflows
 *
 * @param T The type of one sound item
 * @param varName The name of the GOSoundTypedBufferMonoMutable variable
 * @param nFrames Number of frames
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO(T, varName, nFrames)          \
  T varName##Memory[nFrames];                                                  \
  GOSoundTypedBufferMonoMutable<T> varName(varName##Memory, nFrames);

#endif /* GOSOUNDTYPEDBUFFERMONOMUTABLE_H */
