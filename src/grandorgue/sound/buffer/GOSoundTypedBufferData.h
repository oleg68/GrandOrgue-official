/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERDATA_H
#define GOSOUNDTYPEDBUFFERDATA_H

#include <cassert>
#include <span>
#include <type_traits>

#include "GOSoundBufferBase.h"

/**
 * The data of a sound buffer that does not depend on the layout of channels
 * in memory: the common part of the interleaved and the planar buffers. It
 * does not own the memory.
 *
 * @tparam T the type of one value (item)
 */
template <typename T> class GOSoundTypedBufferData : public GOSoundBufferBase {
  static_assert(std::is_trivially_copyable_v<T>);

public:
  // The type of one sound value
  using Item = T;

  // The type of an element of the array where the buffer keeps the data
  using StorageElement = T;

  /**
   * @param shapeNChannels Number of channels
   * @param shapeNFrames Number of frames
   * @return The number of StorageElement that hold a buffer of this shape
   */
  static inline unsigned getNElements(
    unsigned shapeNChannels, unsigned shapeNFrames) {
    return getNItems(shapeNChannels, shapeNFrames);
  }

private:
  // Points to the memory buffer of nChannels * nFrames sound items
  const T *p_data;

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferData() : p_data(nullptr) {}

  /**
   * @param pData Pointer to nChannels * nFrames sound items
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferData(
    const T *pData, unsigned nChannels, unsigned nFrames)
    : GOSoundBufferBase(nChannels, nFrames), p_data(pData) {}

  // Some subclasses may switch to another memory buffer
  inline void Assign(const T *pData, unsigned nChannels, unsigned nFrames) {
    p_data = pData;
    m_NChannels = nChannels;
    m_NFrames = nFrames;
  }

public:
  /** @return Pointer to the first sound item */
  inline const T *GetData() const { return p_data; }

  /** @return true if the buffer has a non-empty shape and non-null data */
  inline bool IsValid() const {
    return m_NChannels > 0 && m_NFrames > 0 && p_data;
  }

  /**
   * All sound items of the buffer, for range-for and standard algorithms.
   * Note that std::accumulate over float is not vectorised because it keeps
   * the order; where the order does not matter, use std::reduce.
   * @return A read-only view of GetNItems() items
   */
  inline std::span<const T> GetItems() const {
    const unsigned nItems = GetNItems();

    assert(p_data || !nItems);
    return std::span<const T>(p_data, nItems);
  }

  /** @return Size of the buffer in bytes (sizeof(T) * GetNItems()) */
  inline unsigned GetNBytes() const { return sizeof(T) * GetNItems(); }
};

#endif /* GOSOUNDTYPEDBUFFERDATA_H */
