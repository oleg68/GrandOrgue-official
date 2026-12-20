/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMUTABLE_H
#define GOSOUNDTYPEDBUFFERMUTABLE_H

#include <cassert>
#include <cstdint>
#include <initializer_list>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferMono.h"

/**
 * Mutable version of GOSoundTypedBuffer that allows modification of the
 * buffer.
 *
 * It also has some methods for manipulating sound in the buffer
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferMutable : public GOSoundTypedBuffer<T> {
public:
  // The read-only counterpart
  using ReadOnlyBufferType = GOSoundTypedBuffer<T>;

  /**
   * Constructor for a mutable buffer.
   * @param pData Pointer to nChannels * nFrames sound items, interleaved
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMutable(
    T *pData, unsigned nChannels, unsigned nFrames)
    : ReadOnlyBufferType(pData, nChannels, nFrames) {}

  inline GOSoundTypedBufferMutable(const GOSoundTypedBufferMutable &srcBuffer)
    = default;

  /**
   * Views raw bytes as a mutable buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   * @return A mutable buffer over the bytes
   */
  static inline GOSoundTypedBufferMutable fromBytes(
    void *pBytes, unsigned nChannels, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferMutable(
      reinterpret_cast<T *>(pBytes), nChannels, nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferMutable() : ReadOnlyBufferType() {}

public:
  // Un-hide the const overload of GetData() inherited from
  // GOSoundTypedBuffer, so calling GetData() on a const
  // GOSoundTypedBufferMutable (or subclass) reference resolves to it instead
  // of failing to find an accessible overload.
  using ReadOnlyBufferType::GetData;

  /** @return Mutable pointer to the first sound item */
  inline T *GetData() { return const_cast<T *>(ReadOnlyBufferType::GetData()); }

  /**
   * Creates a mutable sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable buffer over a subset of the data
   */
  inline GOSoundTypedBufferMutable GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    assert(firstFrameIndex + nFrames <= ReadOnlyBufferType::m_NFrames);
    return GOSoundTypedBufferMutable(
      GetData() + ReadOnlyBufferType::GetItemIndex(firstFrameIndex),
      ReadOnlyBufferType::m_NChannels,
      nFrames);
  }

  /**
   * Fill the buffer with values from an initializer list.
   * The number of values in the list must match the buffer's total items.
   *
   * This method is usually used in tests for more compaction.
   *
   * @param values Initializer list of values
   */
  inline void FillWith(std::initializer_list<T> values) {
    assert(values.size() == ReadOnlyBufferType::GetNItems());
    CopyFrom(ReadOnlyBufferType(
      values.begin(),
      ReadOnlyBufferType::m_NChannels,
      ReadOnlyBufferType::m_NFrames));
  }

  /**
   * Fill the entire buffer with zeros (silence).
   */
  inline void FillWithSilence() { ReadOnlyBufferType::fillWithSilence(*this); }

  /**
   * Copy audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   * @param srcBuffer Source buffer to copy from
   */
  inline void CopyFrom(const ReadOnlyBufferType &srcBuffer) {
    ReadOnlyBufferType::copyFrom(*this, srcBuffer);
  }

  /**
   * Add audio data from another buffer with coefficient.
   * Both buffers must have the same number of channels and frames.
   *
   * For an integer T the sum of the destination item and the product of the
   * source item and coeff is computed in float and converted back to T with
   * truncation toward zero.
   *
   * @param srcBuffer Source buffer to add from
   * @param coeff Multiply source frames by this coefficient before adding
   */
  inline void AddFrom(const ReadOnlyBufferType &srcBuffer, float coeff) {
    ReadOnlyBufferType::addFrom(*this, srcBuffer, coeff);
  }

  /**
   * Add audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   *
   * @param srcBuffer Source buffer to add from
   */
  inline void AddFrom(const ReadOnlyBufferType &srcBuffer) {
    ReadOnlyBufferType::addFrom(*this, srcBuffer);
  }

private:
  /**
   * Asserts that a per-channel copy/add from srcBuffer into this buffer is
   * valid.
   * @param srcBuffer Source buffer
   * @param srcChannel Source channel index (0-based)
   * @param dstChannel Destination channel index (0-based) in this buffer
   */
  inline void AssertChannelCompatibilityWith(
    const ReadOnlyBufferType &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel) const {
    ReadOnlyBufferType::assertChannelsCompatible(
      *this, srcBuffer, srcChannel, dstChannel);
  }

public:
  /**
   * Copy audio data from one channel of another buffer to one channel of this
   * buffer. Both buffers must have the same number of frames.
   *
   * It is not implemented as a wrapper around the similar function with coeff=1
   * for better optimisation.
   *
   * @param srcBuffer Source buffer to copy from
   * @param srcChannel Source channel index (0-based)
   * @param dstChannel Destination channel index (0-based)
   */
  inline void CopyChannelFrom(
    const ReadOnlyBufferType &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBufferType::m_NChannels;

    for (unsigned i = ReadOnlyBufferType::m_NFrames; i; i--) {
      *pDst = *pSrc;
      pDst += dstNChannels;
      pSrc += srcNChannels;
    }
  }

  /**
   * Copy audio data from a read-only mono buffer into one channel of this
   * buffer. Both buffers must have the same number of frames. A convenience
   * wrapper around the 3-argument CopyChannelFrom() above for a source that
   * is statically known to have exactly one channel, so srcChannel is
   * always 0.
   *
   * Deliberately named differently from CopyChannelFrom(): naming it
   * CopyChannelFrom(mono, dstChannel) would collide with
   * GOSoundTypedBufferMutableMono::CopyChannelFrom(buffer, srcChannel), whose
   * same-shaped 2-argument overload gives its second argument the opposite
   * meaning. Because that method hides this class's overloads by name on a
   * GOSoundTypedBufferMutableMono receiver, the identical call text would
   * silently resolve to different behaviour depending only on whether the
   * receiver's *static* type is GOSoundTypedBufferMutable or
   * GOSoundTypedBufferMutableMono.
   *
   * @param srcBuffer Mono buffer to copy from
   * @param dstChannel Destination channel index (0-based)
   */
  inline void CopyChannelFromMono(
    const GOSoundTypedBufferMono<T> &srcBuffer, unsigned dstChannel) {
    CopyChannelFrom(srcBuffer, 0, dstChannel);
  }

  /**
   * Add audio data from one channel of another buffer to one channel of this
   * buffer with coefficient. Both buffers must have the same number of frames.
   *
   * For an integer T the sum of the destination item and the product of the
   * source item and coeff is computed in float and converted back to T with
   * truncation toward zero.
   *
   * @param srcBuffer Source buffer to add from
   * @param srcChannel Source channel index (0-based)
   * @param dstChannel Destination channel index (0-based)
   * @param coeff Multiply source frames by this coefficient before adding
   */
  inline void AddChannelFrom(
    const ReadOnlyBufferType &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel,
    float coeff) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBufferType::m_NChannels;

    for (unsigned i = ReadOnlyBufferType::m_NFrames; i; --i) {
      *pDst += *pSrc * coeff;
      pSrc += srcNChannels;
      pDst += dstNChannels;
    }
  }

  /**
   * Add audio data from one channel of another buffer to one channel of this
   * buffer. Both buffers must have the same number of frames.
   *
   * It is not implemented as a wrapper around the similar function with coeff=1
   * for better optimisation.
   *
   * @param srcBuffer Source buffer to add from
   * @param srcChannel Source channel index (0-based)
   * @param dstChannel Destination channel index (0-based)
   */
  inline void AddChannelFrom(
    const ReadOnlyBufferType &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBufferType::m_NChannels;

    for (unsigned i = ReadOnlyBufferType::m_NFrames; i; i--) {
      *pDst += *pSrc;
      pDst += dstNChannels;
      pSrc += srcNChannels;
    }
  }
};

/**
 * Declares a local sound buffer on the stack.
 *
 * Creates an array named <varName>Memory with enough space for nChannels *
 * nFrames sound items, and a GOSoundTypedBufferMutable<T> object named
 * <varName> that wraps this array.
 *
 * ATTENTION: Don't create too large buffers on the stack to avoid stack
 * overflows
 *
 * @param T The type of one sound item
 * @param varName The name of the GOSoundTypedBufferMutable variable to declare
 * @param nChannels Number of audio channels
 * @param nFrames Number of frames per channel
 *
 * Example:
 *   GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER(float, myBuffer, 2, 480);
 *   // Creates:
 *   // - float myBufferMemory[960];
 *   // - GOSoundTypedBufferMutable<float> myBuffer(myBufferMemory, 2, 480);
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER(T, varName, nChannels, nFrames)    \
  T varName##Memory[GOSoundBufferBase::getNItems(nChannels, nFrames)];         \
  GOSoundTypedBufferMutable<T> varName(varName##Memory, nChannels, nFrames);

#endif /* GOSOUNDTYPEDBUFFERMUTABLE_H */
