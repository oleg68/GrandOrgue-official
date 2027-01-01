/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMUTABLE_H
#define GOSOUNDTYPEDBUFFERMUTABLE_H

#include <cassert>
#include <concepts>
#include <cstdint>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferMono.h"
#include "GOSoundTypedBufferMutableBase.h"
#include "go_compiler.h"

/**
 * Mutable version of GOSoundTypedBuffer that allows modification of the
 * buffer.
 *
 * It also has some methods for manipulating sound in the buffer
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferMutable
  : public GOSoundTypedBufferMutableBase<GOSoundTypedBuffer<T>> {
  using Base = GOSoundTypedBufferMutableBase<GOSoundTypedBuffer<T>>;

public:
  // The read-only counterpart
  using ReadOnlyBuffer = typename Base::ReadOnlyBuffer;

  /**
   * Constructor for a mutable buffer.
   * @param pData Pointer to nChannels * nFrames sound items, interleaved
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMutable(
    T *pData, unsigned nChannels, unsigned nFrames)
    : Base(pData, nChannels, nFrames) {}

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
  inline GOSoundTypedBufferMutable() : Base() {}

public:
  /**
   * Creates a mutable sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mutable buffer over a subset of the data
   */
  inline GOSoundTypedBufferMutable GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) {
    Base::AssertFrameRange(firstFrameIndex, nFrames);
    return GOSoundTypedBufferMutable(
      Base::GetData() + Base::GetItemIndex(firstFrameIndex),
      Base::m_NChannels,
      nFrames);
  }

protected:
  /**
   * Copies one channel of srcBuffer into one channel of ioDstBuffer. Both
   * buffers keep their static types, so each stride may be a constant.
   *
   * @param srcBuffer the source buffer
   * @param srcChannelI the channel index in srcBuffer
   * @param dstChannelI the channel index in ioDstBuffer
   * @param ioDstBuffer the destination with the same number of frames
   */
  template <typename SrcBufferType, typename DstBufferType>
  static GO_FORCE_INLINE void copyChannel(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI,
    DstBufferType &ioDstBuffer) {
    Base::applyToChannel(
      srcBuffer,
      srcChannelI,
      [](T src, T &outDst) GO_FORCE_INLINE_LAMBDA { outDst = src; },
      dstChannelI,
      ioDstBuffer);
  }

  /**
   * The same as copyChannel(), but adds the source multiplied by coeff. For an
   * integer T the sum is computed in float and converted back with truncation
   * toward zero.
   *
   * @param coeff the multiplier of the source items
   */
  template <typename SrcBufferType, typename DstBufferType>
  static GO_FORCE_INLINE void addChannel(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    float coeff,
    unsigned dstChannelI,
    DstBufferType &ioDstBuffer) {
    Base::applyToChannel(
      srcBuffer,
      srcChannelI,
      [coeff](T src, T &ioDst) GO_FORCE_INLINE_LAMBDA { ioDst += src * coeff; },
      dstChannelI,
      ioDstBuffer);
  }

  /** The same as addChannel() with coeff, but without the multiplication. */
  template <typename SrcBufferType, typename DstBufferType>
  static GO_FORCE_INLINE void addChannel(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI,
    DstBufferType &ioDstBuffer) {
    Base::applyToChannel(
      srcBuffer,
      srcChannelI,
      [](T src, T &ioDst) GO_FORCE_INLINE_LAMBDA { ioDst += src; },
      dstChannelI,
      ioDstBuffer);
  }

public:
  /**
   * Copy audio data from one channel of another buffer to one channel of this
   * buffer. Both buffers must have the same number of frames.
   *
   * It is not implemented as a wrapper around the similar function with coeff=1
   * for better optimisation.
   *
   * @tparam SrcBufferType the type of the source buffer
   * @param srcBuffer Source buffer to copy from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based)
   */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<T>>
  inline void CopyChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    copyChannel(srcBuffer, srcChannelI, dstChannelI, *this);
  }

  /**
   * Copy audio data from a read-only mono buffer into one channel of this
   * buffer. Both buffers must have the same number of frames. A convenience
   * wrapper around the 3-argument CopyChannelFrom() above for a source that
   * is statically known to have exactly one channel, so srcChannelI is
   * always 0.
   *
   * Deliberately named differently from CopyChannelFrom(): naming it
   * CopyChannelFrom(mono, dstChannelI) would collide with
   * GOSoundTypedBufferMonoMutable::CopyChannelFrom(buffer, srcChannelI), whose
   * same-shaped 2-argument overload gives its second argument the opposite
   * meaning. Because that method hides this class's overloads by name on a
   * GOSoundTypedBufferMonoMutable receiver, the identical call text would
   * silently resolve to different behaviour depending only on whether the
   * receiver's *static* type is GOSoundTypedBufferMutable or
   * GOSoundTypedBufferMonoMutable.
   *
   * @param srcBuffer Mono buffer to copy from
   * @param dstChannelI Destination channel index (0-based)
   */
  inline void CopyChannelFromMono(
    const GOSoundTypedBufferMono<T> &srcBuffer, unsigned dstChannelI) {
    CopyChannelFrom(srcBuffer, 0, dstChannelI);
  }

  /**
   * Add audio data from one channel of another buffer to one channel of this
   * buffer with coefficient. Both buffers must have the same number of frames.
   *
   * For an integer T the sum of the destination item and the product of the
   * source item and coeff is computed in float and converted back to T with
   * truncation toward zero.
   *
   * @tparam SrcBufferType the type of the source buffer
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based)
   * @param coeff Multiply source frames by this coefficient before adding
   */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<T>>
  inline void AddChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI,
    float coeff) {
    addChannel(srcBuffer, srcChannelI, coeff, dstChannelI, *this);
  }

  /**
   * Add audio data from one channel of another buffer to one channel of this
   * buffer. Both buffers must have the same number of frames.
   *
   * It is not implemented as a wrapper around the similar function with coeff=1
   * for better optimisation.
   *
   * @tparam SrcBufferType the type of the source buffer
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based)
   */
  template <typename SrcBufferType>
  requires std::derived_from<SrcBufferType, GOSoundTypedBuffer<T>>
  inline void AddChannelFrom(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    addChannel(srcBuffer, srcChannelI, dstChannelI, *this);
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
