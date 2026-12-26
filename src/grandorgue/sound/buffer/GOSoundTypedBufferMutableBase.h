/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMUTABLEBASE_H
#define GOSOUNDTYPEDBUFFERMUTABLEBASE_H

#include <cassert>
#include <cstring> // For std::memset, std::memcpy
#include <initializer_list>
#include <span>

/**
 * The operations that modify a whole sound buffer: the common part of the
 * mutable interleaved and planar buffers.
 *
 * @tparam ReadOnlyBufferType the read-only buffer that is made mutable
 */
template <typename ReadOnlyBufferType>
class GOSoundTypedBufferMutableBase : public ReadOnlyBufferType {
public:
  // The read-only counterpart
  using ReadOnlyBuffer = ReadOnlyBufferType;

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferMutableBase() : ReadOnlyBuffer() {}

  /**
   * @param pData Pointer to nChannels * nFrames sound items
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMutableBase(
    typename ReadOnlyBuffer::Item *pData, unsigned nChannels, unsigned nFrames)
    : ReadOnlyBuffer(pData, nChannels, nFrames) {}

public:
  // Un-hide the const overloads for a const mutable buffer
  using ReadOnlyBuffer::GetData;
  using ReadOnlyBuffer::GetItems;

  /** @return Mutable pointer to the first sound item */
  inline typename ReadOnlyBuffer::Item *GetData() {
    return const_cast<typename ReadOnlyBuffer::Item *>(
      ReadOnlyBuffer::GetData());
  }

  /** @return A mutable view of all GetNItems() items */
  inline std::span<typename ReadOnlyBuffer::Item> GetItems() {
    typename ReadOnlyBuffer::Item *pData = GetData();
    const unsigned nItems = ReadOnlyBuffer::GetNItems();

    assert(pData || !nItems);
    return {pData, nItems};
  }

  /**
   * Fill the entire buffer with zeros (silence).
   */
  inline void FillWithSilence() {
    assert(ReadOnlyBuffer::IsValid());
    std::memset(GetData(), 0, ReadOnlyBuffer::GetNBytes());
  }

  /**
   * Copy audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   * @param srcBuffer Source buffer to copy from
   */
  inline void CopyFrom(const ReadOnlyBuffer &srcBuffer) {
    ReadOnlyBuffer::assertBuffersCompatible(*this, srcBuffer);
    std::memcpy(GetData(), srcBuffer.GetData(), ReadOnlyBuffer::GetNBytes());
  }

  /**
   * Fill the buffer with values from an initializer list.
   * The number of values in the list must match the buffer's total items.
   *
   * This method is usually used in tests for more compaction.
   *
   * @param values Initializer list of values, in the order of the items in
   *   memory
   */
  inline void FillWith(
    std::initializer_list<typename ReadOnlyBuffer::Item> values) {
    assert(values.size() == ReadOnlyBuffer::GetNItems());
    CopyFrom(ReadOnlyBuffer(
      values.begin(), ReadOnlyBuffer::m_NChannels, ReadOnlyBuffer::m_NFrames));
  }

  /**
   * Add audio data from another buffer with coefficient.
   * Both buffers must have the same number of channels and frames.
   *
   * For an integer item type the sum of the destination item and the product of
   * the source item and coeff is computed in float and converted back to it
   * with truncation toward zero.
   *
   * @param srcBuffer Source buffer to add from
   * @param coeff Multiply source frames by this coefficient before adding
   */
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer, float coeff) {
    ReadOnlyBuffer::assertBuffersCompatible(*this, srcBuffer);

    // Take the pointers into a register cache for better performance
    const typename ReadOnlyBuffer::Item *__restrict pSrc = srcBuffer.GetData();
    typename ReadOnlyBuffer::Item *__restrict pDst = GetData();

    // The compiler should auto-vectorize this loop
    for (unsigned i = ReadOnlyBuffer::GetNItems(); i; i--)
      *pDst++ += *pSrc++ * coeff;
  }

  /**
   * Add audio data from another buffer.
   * Both buffers must have the same number of channels and frames.
   *
   * @param srcBuffer Source buffer to add from
   */
  inline void AddFrom(const ReadOnlyBuffer &srcBuffer) {
    ReadOnlyBuffer::assertBuffersCompatible(*this, srcBuffer);

    // Take the pointers into a register cache for better performance
    const typename ReadOnlyBuffer::Item *__restrict pSrc = srcBuffer.GetData();
    typename ReadOnlyBuffer::Item *__restrict pDst = GetData();

    // The compiler should auto-vectorize this loop
    for (unsigned i = ReadOnlyBuffer::GetNItems(); i; i--)
      *pDst++ += *pSrc++;
  }
};

#endif /* GOSOUNDTYPEDBUFFERMUTABLEBASE_H */
