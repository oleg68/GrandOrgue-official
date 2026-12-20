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
#include <cstring> // For std::memset, std::memcpy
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
  using ReadOnlyBuffer = GOSoundTypedBuffer<T>;

  /**
   * Asserts that two buffers (interleaved or planar, any mix) are valid and
   * have the same number of channels and frames. Shared by the interleaved and
   * planar buffers so the whole-buffer compatibility check is not duplicated
   * between the two hierarchies.
   * @param bufferA First buffer to check
   * @param bufferB Second buffer to check
   */
  template <typename BufferAType, typename BufferBType>
  static inline void assertBuffersCompatible(
    const BufferAType &bufferA, const BufferBType &bufferB) {
    assert(bufferA.IsValid());
    assert(bufferB.IsValid());
    assert(bufferA.GetNChannels() == bufferB.GetNChannels());
    assert(bufferA.GetNFrames() == bufferB.GetNFrames());
  }

  /**
   * Asserts that a per-channel copy/add between two buffers (interleaved or
   * planar, any mix) is valid: both buffers are valid, they have the same
   * number of frames, and the channel indices are in range. Shared by the
   * interleaved and planar buffers.
   * @param bufferA First buffer to check
   * @param channelAI Channel index (0-based) in bufferA
   * @param bufferB Second buffer to check
   * @param channelBI Channel index (0-based) in bufferB
   */
  template <typename BufferAType, typename BufferBType>
  static inline void assertChannelsCompatible(
    const BufferAType &bufferA,
    unsigned channelAI,
    const BufferBType &bufferB,
    unsigned channelBI) {
    assert(bufferA.IsValid());
    assert(bufferB.IsValid());
    assert(bufferA.GetNFrames() == bufferB.GetNFrames());
    assert(channelAI < bufferA.GetNChannels());
    assert(channelBI < bufferB.GetNChannels());
  }

  /**
   * Asserts that two buffers (interleaved or planar, any mix) do not
   * overlap in memory. Shared by the interleaved and planar buffers to guard
   * cross-layout conversions (InterleaveTo(), DeinterleaveFrom(),
   * AddDeinterleavedFrom()), which cannot be done correctly in place.
   * @param bufferA First buffer to check
   * @param bufferB Second buffer to check
   */
  template <typename BufferAType, typename BufferBType>
  static inline void assertBuffersDisjoint(
    const BufferAType &bufferA, const BufferBType &bufferB) {
    const auto *pA = reinterpret_cast<const char *>(bufferA.GetData());
    const auto *pB = reinterpret_cast<const char *>(bufferB.GetData());

    assert(pA + bufferA.GetNBytes() <= pB || pB + bufferB.GetNBytes() <= pA);
  }

  /**
   * Fills the entire buffer (all channels) with zeros (silence). Shared by the
   * interleaved and planar buffers.
   * @param buffer Buffer to fill with silence
   */
  template <typename BufferType>
  static inline void fillWithSilence(BufferType &buffer) {
    assert(buffer.IsValid());
    std::memset(buffer.GetData(), 0, buffer.GetNBytes());
  }

  /**
   * Copies audio data from one buffer into another of the same shape (both
   * interleaved or both planar). Shared by the interleaved and planar buffers.
   * @param dstBuffer Destination buffer
   * @param srcBuffer Source buffer, same shape as dstBuffer
   */
  template <typename BufferAType, typename BufferBType>
  static inline void copyFrom(
    BufferAType &dstBuffer, const BufferBType &srcBuffer) {
    assertBuffersCompatible(dstBuffer, srcBuffer);
    std::memcpy(
      dstBuffer.GetData(), srcBuffer.GetData(), dstBuffer.GetNBytes());
  }

  /**
   * Adds audio data from one buffer into another of the same shape,
   * scaled by coeff. Shared by the interleaved and planar buffers.
   * @param dstBuffer Destination buffer
   * @param srcBuffer Source buffer, same shape as dstBuffer
   * @param coeff Multiply source items by this coefficient before adding
   */
  template <typename BufferAType, typename BufferBType>
  static inline void addFrom(
    BufferAType &dstBuffer, const BufferBType &srcBuffer, float coeff) {
    assertBuffersCompatible(dstBuffer, srcBuffer);

    // Take the pointers into a register cache for better performance
    const typename BufferAType::Item *__restrict pSrc = srcBuffer.GetData();
    typename BufferAType::Item *__restrict pDst = dstBuffer.GetData();

    // The compiler should auto-vectorize this loop
    for (unsigned i = dstBuffer.GetNItems(); i; i--)
      *pDst++ += *pSrc++ * coeff;
  }

  /**
   * Adds audio data from one buffer into another of the same shape. Shared by
   * the interleaved and planar buffers.
   * @param dstBuffer Destination buffer
   * @param srcBuffer Source buffer, same shape as dstBuffer
   */
  template <typename BufferAType, typename BufferBType>
  static inline void addFrom(
    BufferAType &dstBuffer, const BufferBType &srcBuffer) {
    assertBuffersCompatible(dstBuffer, srcBuffer);

    // Take the pointers into a register cache for better performance
    const typename BufferAType::Item *__restrict pSrc = srcBuffer.GetData();
    typename BufferAType::Item *__restrict pDst = dstBuffer.GetData();

    // The compiler should auto-vectorize this loop
    for (unsigned i = dstBuffer.GetNItems(); i; i--)
      *pDst++ += *pSrc++;
  }

  /**
   * Constructor for a mutable buffer.
   * @param pData Pointer to nChannels * nFrames sound items, interleaved
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMutable(
    T *pData, unsigned nChannels, unsigned nFrames)
    : ReadOnlyBuffer(pData, nChannels, nFrames) {}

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
  inline GOSoundTypedBufferMutable() : ReadOnlyBuffer() {}

public:
  // Un-hide the const overload of GetData() inherited from
  // GOSoundTypedBuffer, so calling GetData() on a const
  // GOSoundTypedBufferMutable (or subclass) reference resolves to it instead
  // of failing to find an accessible overload.
  using ReadOnlyBuffer::GetData;

  /** @return Mutable pointer to the first sound item */
  inline T *GetData() { return const_cast<T *>(ReadOnlyBuffer::GetData()); }

  /**
   * Creates a mutable sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable buffer over a subset of the data
   */
  inline GOSoundTypedBufferMutable GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    assert(firstFrameIndex + nFrames <= ReadOnlyBuffer::m_NFrames);
    return GOSoundTypedBufferMutable(
      GetData() + ReadOnlyBuffer::GetItemIndex(firstFrameIndex),
      ReadOnlyBuffer::m_NChannels,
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
    assert(values.size() == ReadOnlyBuffer::GetNItems());
    CopyFrom(ReadOnlyBuffer(
      values.begin(), ReadOnlyBuffer::m_NChannels, ReadOnlyBuffer::m_NFrames));
  }

  /**
   * Fill the entire buffer with zeros (silence).
   */
  inline void FillWithSilence() { fillWithSilence(*this); }

  /**
   * Copy audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   * @param srcBuffer Source buffer to copy from
   */
  inline void CopyFrom(const ReadOnlyBuffer &srcBuffer) {
    copyFrom(*this, srcBuffer);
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
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer, float coeff) {
    addFrom(*this, srcBuffer, coeff);
  }

  /**
   * Add audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   *
   * @param srcBuffer Source buffer to add from
   */
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer) {
    addFrom(*this, srcBuffer);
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
    const ReadOnlyBuffer &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel) const {
    assertChannelsCompatible(*this, dstChannel, srcBuffer, srcChannel);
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
    const ReadOnlyBuffer &srcBuffer, unsigned srcChannel, unsigned dstChannel) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBuffer::m_NChannels;

    for (unsigned i = ReadOnlyBuffer::m_NFrames; i; i--) {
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
    const ReadOnlyBuffer &srcBuffer,
    unsigned srcChannel,
    unsigned dstChannel,
    float coeff) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBuffer::m_NChannels;

    for (unsigned i = ReadOnlyBuffer::m_NFrames; i; --i) {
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
    const ReadOnlyBuffer &srcBuffer, unsigned srcChannel, unsigned dstChannel) {
    AssertChannelCompatibilityWith(srcBuffer, srcChannel, dstChannel);

    // Take the number and the pointers into a register cache for better
    // performance
    const T *__restrict pSrc = srcBuffer.GetData() + srcChannel;
    T *__restrict pDst = GetData() + dstChannel;
    const unsigned srcNChannels = srcBuffer.GetNChannels();
    const unsigned dstNChannels = ReadOnlyBuffer::m_NChannels;

    for (unsigned i = ReadOnlyBuffer::m_NFrames; i; i--) {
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
