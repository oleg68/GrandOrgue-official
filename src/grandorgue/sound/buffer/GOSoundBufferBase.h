/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERBASE_H
#define GOSOUNDBUFFERBASE_H

#include <cassert>
#include <cstring> // For std::memset, std::memcpy

/**
 * The non-template root of all sound buffers, interleaved and planar. It knows
 * only the shape: the number of channels and frames. An item is a single value;
 * a frame contains an item for each channel.
 */
class GOSoundBufferBase {
protected:
  // Number of frames in the buffer
  unsigned m_NFrames;

  // Number of channels in the buffer
  unsigned m_NChannels;

  /**
   * Creates an invalid empty shape (0 channels, 0 frames). Subclasses may
   * create an invalid instance and then they may call Assign.
   */
  inline GOSoundBufferBase() : m_NFrames(0), m_NChannels(0) {}

  /**
   * Creates the shape of a buffer.
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundBufferBase(unsigned nChannels, unsigned nFrames)
    : m_NFrames(nFrames), m_NChannels(nChannels) {}

public:
  /**
   * Calculate total number of sound items for given number of channels and
   * frames.
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   * @return Total number of sound items (nChannels * nFrames)
   */
  static inline unsigned getNItems(unsigned nChannels, unsigned nFrames) {
    return nChannels * nFrames;
  }

  /** @return Number of channels in this buffer */
  inline unsigned GetNChannels() const { return m_NChannels; }

  /** @return Number of frames in this buffer */
  inline unsigned GetNFrames() const { return m_NFrames; }

  /**
   * Get total number of sound items in this buffer.
   * @return Total number of sound items (GetNChannels() * GetNFrames())
   */
  inline unsigned GetNItems() const {
    return getNItems(m_NChannels, m_NFrames);
  }

protected:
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
   * @param dstBuffer Destination buffer
   * @param srcBuffer Source buffer
   * @param srcChannelI Source channel index (0-based)
   * @param dstChannelI Destination channel index (0-based)
   */
  template <typename BufferAType, typename BufferBType>
  static inline void assertChannelsCompatible(
    const BufferAType &dstBuffer,
    const BufferBType &srcBuffer,
    unsigned srcChannelI,
    unsigned dstChannelI) {
    assert(dstBuffer.IsValid());
    assert(srcBuffer.IsValid());
    assert(srcBuffer.GetNFrames() == dstBuffer.GetNFrames());
    assert(srcChannelI < srcBuffer.GetNChannels());
    assert(dstChannelI < dstBuffer.GetNChannels());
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
};

#endif /* GOSOUNDBUFFERBASE_H */
