/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERBASE_H
#define GOSOUNDBUFFERBASE_H

#include <cassert>

#include "go_compiler.h"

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
   * Asserts that a range of frames lies within this buffer.
   * @param firstFrameIndex Index of the first frame of the range
   * @param nFrames Number of frames in the range
   */
  inline void AssertFrameRange(
    unsigned firstFrameIndex, unsigned nFrames) const {
    assert(firstFrameIndex <= m_NFrames);
    assert(nFrames <= m_NFrames - firstFrameIndex);
  }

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
   * Applies fApply(srcItem, ioDstItem) to all the pairs of items of two
   * buffers of the same number of channels and frames. fApply modifies
   * ioDstItem.
   *
   * It is not std::ranges::transform: the iterators of a span do not carry
   * __restrict, so the compiler would check the overlap at run time.
   * If fApply is not inlined before vectorisation, the loop is not vectorised.
   *
   * @param srcBuffer the source buffer
   * @param fApply the operation on one pair of items
   * @param ioDstBuffer the destination; must not overlap srcBuffer
   */
  template <typename SrcBufferType, typename FApply, typename DstBufferType>
  static GO_FORCE_INLINE void applyToItems(
    const SrcBufferType &srcBuffer, FApply fApply, DstBufferType &ioDstBuffer) {
    assertBuffersCompatible(ioDstBuffer, srcBuffer);
    assertBuffersDisjoint(ioDstBuffer, srcBuffer);

    const auto *__restrict pSrc = srcBuffer.GetItems().data();

    // The constness of a span is shallow: the items of a const std::span<Item>
    // can be modified
    const auto dstItems = ioDstBuffer.GetItems();
    auto *__restrict pDst = dstItems.data();

    for (unsigned i = dstItems.size(); i; i--)
      fApply(*pSrc++, *pDst++);
  }

  /**
   * The same as applyToItems() for one channel of each of two buffers of the
   * same number of frames. Each stride is GetNChannels() of the buffer type,
   * so it is a constant where the buffer type has N_CHANNELS.
   *
   * @param srcBuffer the source buffer
   * @param srcChannelI the channel index in srcBuffer
   * @param fApply the operation on one pair of items
   * @param dstChannelI the channel index in ioDstBuffer
   * @param ioDstBuffer the destination
   */
  template <typename SrcBufferType, typename FApply, typename DstBufferType>
  static GO_FORCE_INLINE void applyToChannel(
    const SrcBufferType &srcBuffer,
    unsigned srcChannelI,
    FApply fApply,
    unsigned dstChannelI,
    DstBufferType &ioDstBuffer) {
    assertChannelsCompatible(ioDstBuffer, dstChannelI, srcBuffer, srcChannelI);

    const unsigned nFrames = ioDstBuffer.GetNFrames();
    const unsigned srcStride = srcBuffer.GetNChannels();
    const unsigned dstStride = ioDstBuffer.GetNChannels();

    // The buffers may share memory, but the items of different channels do not
    const auto *__restrict pSrc = srcBuffer.GetItems().data() + srcChannelI;
    auto *__restrict pDst = ioDstBuffer.GetItems().data() + dstChannelI;

    // C++23 std::views::stride can express this loop, but its iterators do not
    // carry __restrict either
    for (unsigned i = nFrames; i; i--) {
      fApply(*pSrc, *pDst);
      pSrc += srcStride;
      pDst += dstStride;
    }
  }
};

#endif /* GOSOUNDBUFFERBASE_H */
