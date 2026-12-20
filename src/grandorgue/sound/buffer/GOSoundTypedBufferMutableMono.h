/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMUTABLEMONO_H
#define GOSOUNDTYPEDBUFFERMUTABLEMONO_H

#include <cassert>
#include <cstdint>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferMutable.h"

/**
 * Specialized mutable buffer for mono operations.
 * Provides methods for working with single channel data.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferMutableMono : public GOSoundTypedBufferMutable<T> {
  using Base = GOSoundTypedBufferMutable<T>;
  using SrcBuffer = typename Base::ReadOnlyBuffer;

private:
  /**
   * Check if this buffer is compatible with another buffer.
   * For mono operations, we require same number of frames.
   * @param otherBuffer The buffer to check against; must be valid and have
   *   the same number of frames
   */
  inline void AssertCompatibleWith(const SrcBuffer &otherBuffer) const {
    assert(Base::IsValid());
    assert(otherBuffer.IsValid());
    assert(otherBuffer.GetNFrames() == Base::GetNFrames());
    // Mono buffer should have exactly 1 channel
    assert(Base::GetNChannels() == 1);
  }

public:
  /**
   * Constructor for a mono mutable buffer.
   * @param pData Pointer to nFrames sound items
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMutableMono(T *pData, unsigned nFrames)
    : Base(pData, 1, nFrames) {}

  inline GOSoundTypedBufferMutableMono(
    const GOSoundTypedBufferMutableMono &srcBuffer)
    = default;

  /**
   * Views raw bytes as a mutable mono buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nFrames Number of frames
   * @return A mutable mono buffer over the bytes
   */
  static inline GOSoundTypedBufferMutableMono fromBytes(
    void *pBytes, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferMutableMono(
      reinterpret_cast<T *>(pBytes), nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferMutableMono() : Base() {}

public:
  /**
   * Creates a mutable mono sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable mono buffer over a subset of the data
   */
  inline GOSoundTypedBufferMutableMono GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    assert(firstFrameIndex + nFrames <= Base::GetNFrames());
    return GOSoundTypedBufferMutableMono(
      Base::GetData()
        + firstFrameIndex, // Mono buffer: frame index = item index
      nFrames);
  }

  /**
   * Copy data from a specific channel of a multi-channel source buffer.
   * This mono buffer must have the same number of frames as the source buffer.
   * @param srcBuffer Source buffer to copy from
   * @param srcChannel Channel number in source buffer to copy from (0-based)
   */
  inline void CopyChannelFrom(const SrcBuffer &srcBuffer, unsigned srcChannel) {
    AssertCompatibleWith(srcBuffer);
    assert(srcChannel < srcBuffer.GetNChannels());

    Base::CopyChannelFrom(srcBuffer, srcChannel, 0);
  }

  /**
   * Add data from a specific channel of a multi-channel source buffer.
   * This mono buffer must have the same number of frames as the source
   * buffer.
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Channel index in source buffer to add from (0-based)
   */
  inline void AddChannelFrom(const SrcBuffer &srcBuffer, unsigned srcChannelI) {
    Base::assertChannelsCompatible(*this, 0, srcBuffer, srcChannelI);

    Base::AddChannelFrom(srcBuffer, srcChannelI, 0);
  }
};

/**
 * Declares a local mono sound buffer on the stack.
 *
 * Creates an array named <varName>Memory with nFrames sound items, and a
 * GOSoundTypedBufferMutableMono<T> object named <varName> that wraps it.
 *
 * ATTENTION: Don't create too large buffers on the stack to avoid stack
 * overflows
 *
 * @param T The type of one sound item
 * @param varName The name of the GOSoundTypedBufferMutableMono variable
 * @param nFrames Number of frames
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO(T, varName, nFrames)          \
  T varName##Memory[nFrames];                                                  \
  GOSoundTypedBufferMutableMono<T> varName(varName##Memory, nFrames);

#endif /* GOSOUNDTYPEDBUFFERMUTABLEMONO_H */
