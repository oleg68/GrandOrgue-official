/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERPLANARMUTABLE_H
#define GOSOUNDTYPEDBUFFERPLANARMUTABLE_H

#include <cassert>
#include <cstdint>

#include "GOSoundTypedBuffer.h"
#include "GOSoundTypedBufferMutable.h"
#include "GOSoundTypedBufferMutableMono.h"
#include "GOSoundTypedBufferPlanar.h"

/**
 * Mutable version of GOSoundTypedBufferPlanar that allows modification of the
 * buffer, mirroring the relationship between GOSoundTypedBufferMutable and
 * GOSoundTypedBuffer.
 *
 * It also has methods for manipulating sound in the buffer: filling with
 * silence, copying/adding from another planar buffer or one of its
 * channels, and converting to/from an interleaved buffer. The whole-buffer
 * operations reuse the shared static templates of GOSoundTypedBufferMutable
 * (fillWithSilence(), copyFrom(), addFrom()); the per-channel operations
 * reuse them too, indirectly, by delegating to the mono view returned by
 * GetChannelBuffer(), whose CopyFrom()/AddFrom() are the very same
 * GOSoundTypedBufferMutable methods (GOSoundTypedBufferMutableMono adds
 * nothing but the interleaved-conversion helpers).
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferPlanarMutable : public GOSoundTypedBufferPlanar<T> {
public:
  // The read-only counterpart
  using ReadOnlyBuffer = GOSoundTypedBufferPlanar<T>;

  /**
   * Constructor for a mutable planar buffer.
   * @param pData Pointer to nChannels * nFrames sound items, channel-major
   * @param nChannels Number of channels
   * @param nFrames Number of frames per channel
   */
  inline GOSoundTypedBufferPlanarMutable(
    T *pData, unsigned nChannels, unsigned nFrames)
    : ReadOnlyBuffer(pData, nChannels, nFrames) {}

  inline GOSoundTypedBufferPlanarMutable(
    const GOSoundTypedBufferPlanarMutable &srcBuffer)
    = default;

  /**
   * Views raw bytes as a mutable planar buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nChannels Number of channels
   * @param nFrames Number of frames per channel
   * @return A mutable planar buffer over the bytes
   */
  static inline GOSoundTypedBufferPlanarMutable fromBytes(
    void *pBytes, unsigned nChannels, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferPlanarMutable(
      reinterpret_cast<T *>(pBytes), nChannels, nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferPlanarMutable() : ReadOnlyBuffer() {}

public:
  // Un-hide the const overload of GetData() inherited from
  // GOSoundTypedBufferPlanar, so calling GetData() on a const
  // GOSoundTypedBufferPlanarMutable (or subclass) reference resolves to it
  // instead of failing to find an accessible overload.
  using ReadOnlyBuffer::GetData;

  /** @return Mutable pointer to the underlying channel-major data */
  inline T *GetData() { return const_cast<T *>(ReadOnlyBuffer::GetData()); }

  // Un-hide the const overload of GetChannelBuffer() inherited from
  // GOSoundTypedBufferPlanar
  using ReadOnlyBuffer::GetChannelBuffer;

  /**
   * A contiguous mutable view of one channel.
   * @param channelI Channel index (0-based)
   * @return A mutable view of the frames of the given channel
   */
  inline GOSoundTypedBufferMutableMono<T> GetChannelBuffer(unsigned channelI) {
    assert(channelI < ReadOnlyBuffer::m_NChannels);
    return GOSoundTypedBufferMutableMono<T>(
      GetData() + channelI * ReadOnlyBuffer::m_NFrames,
      ReadOnlyBuffer::m_NFrames);
  }

  /** Fill the entire buffer (all channels) with zeros (silence). */
  inline void FillWithSilence() {
    GOSoundTypedBufferMutable<T>::fillWithSilence(*this);
  }

  /**
   * Scatters an interleaved buffer of the same shape into this one.
   * @param srcBuffer Interleaved source buffer, same nChannels and nFrames
   *   as this buffer
   * @note srcBuffer and this buffer must not overlap in memory; in-place
   *   planar/interleaved conversion is not supported.
   */
  inline void DeinterleaveFrom(const GOSoundTypedBuffer<T> &srcBuffer) {
    GOSoundTypedBufferMutable<T>::assertBuffersCompatible(*this, srcBuffer);
    GOSoundTypedBufferMutable<T>::assertBuffersDisjoint(*this, srcBuffer);

    for (unsigned channelI = 0, n = ReadOnlyBuffer::m_NChannels; channelI < n;
         ++channelI)
      GetChannelBuffer(channelI).CopyChannelFrom(srcBuffer, channelI);
  }

  /**
   * Scatters an interleaved buffer of the same shape into this one, adding
   * to what is already there.
   * @param srcBuffer Interleaved source buffer, same nChannels and nFrames
   *   as this buffer
   * @note srcBuffer and this buffer must not overlap in memory; in-place
   *   planar/interleaved conversion is not supported.
   */
  inline void AddDeinterleavedFrom(const GOSoundTypedBuffer<T> &srcBuffer) {
    GOSoundTypedBufferMutable<T>::assertBuffersCompatible(*this, srcBuffer);
    GOSoundTypedBufferMutable<T>::assertBuffersDisjoint(*this, srcBuffer);

    for (unsigned channelI = 0, n = ReadOnlyBuffer::m_NChannels; channelI < n;
         ++channelI)
      GetChannelBuffer(channelI).AddChannelFrom(srcBuffer, channelI);
  }

  /**
   * Copy audio data from another planar buffer.
   * Both buffers must have the same number of channels and frames.
   * @param srcBuffer Source buffer to copy from
   */
  inline void CopyFrom(const ReadOnlyBuffer &srcBuffer) {
    GOSoundTypedBufferMutable<T>::copyFrom(*this, srcBuffer);
  }

  /**
   * Copy audio data from one channel of another planar buffer to one
   * channel of this buffer. Both buffers must have the same number of
   * frames.
   * @param srcBuffer Source buffer to copy from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based) in this buffer
   */
  inline void CopyChannelFrom(
    const ReadOnlyBuffer &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    GetChannelBuffer(dstChannelI)
      .CopyFrom(srcBuffer.GetChannelBuffer(srcChannelI));
  }

  /**
   * Add audio data from another planar buffer.
   * Both buffers must have the same number of channels and frames.
   * @param srcBuffer Source buffer to add from
   */
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer) {
    GOSoundTypedBufferMutable<T>::addFrom(*this, srcBuffer);
  }

  /**
   * Add audio data from another planar buffer with coefficient.
   * Both buffers must have the same number of channels and frames.
   * For an integer T the sum of the destination item and the product of the
   * source item and coeff is computed in float and converted back to T with
   * truncation toward zero.
   * @param srcBuffer Source buffer to add from
   * @param coeff Multiply source frames by this coefficient before adding
   */
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer, float coeff) {
    GOSoundTypedBufferMutable<T>::addFrom(*this, srcBuffer, coeff);
  }

  /**
   * Add audio data from one channel of another planar buffer to one channel
   * of this buffer. Both buffers must have the same number of frames.
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based) in this buffer
   */
  inline void AddChannelFrom(
    const ReadOnlyBuffer &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    GetChannelBuffer(dstChannelI)
      .AddFrom(srcBuffer.GetChannelBuffer(srcChannelI));
  }

  /**
   * Add audio data from one channel of another planar buffer to one channel
   * of this buffer with coefficient. Both buffers must have the same number
   * of frames. For an integer T the sum of the destination item and the
   * product of the source item and coeff is computed in float and converted
   * back to T with truncation toward zero.
   * @param srcBuffer Source buffer to add from
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based) in this buffer
   * @param coeff Multiply source frames by this coefficient before adding
   */
  inline void AddChannelFrom(
    const ReadOnlyBuffer &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI,
    float coeff) {
    GetChannelBuffer(dstChannelI)
      .AddFrom(srcBuffer.GetChannelBuffer(srcChannelI), coeff);
  }
};

/**
 * Declares a local planar sound buffer on the stack.
 *
 * Creates an array named <varName>Memory with enough space for nChannels *
 * nFrames sound items, and a GOSoundTypedBufferPlanarMutable<T> object named
 * <varName> that wraps this array, channel-major.
 *
 * ATTENTION: Don't create too large buffers on the stack to avoid stack
 * overflows
 *
 * @param T The type of one sound item
 * @param varName The name of the GOSoundTypedBufferPlanarMutable variable to
 *   declare
 * @param nChannels Number of audio channels
 * @param nFrames Number of frames per channel
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_PLANAR(                            \
  T, varName, nChannels, nFrames)                                              \
  T varName##Memory[GOSoundBufferBase::getNItems(nChannels, nFrames)];         \
  GOSoundTypedBufferPlanarMutable<T> varName(                                  \
    varName##Memory, nChannels, nFrames);

#endif /* GOSOUNDTYPEDBUFFERPLANARMUTABLE_H */
