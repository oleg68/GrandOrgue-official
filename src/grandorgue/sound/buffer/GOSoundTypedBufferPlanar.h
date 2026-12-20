/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERPLANAR_H
#define GOSOUNDTYPEDBUFFERPLANAR_H

#include <cassert>
#include <cstdint>
#include <type_traits>

#include "GOSoundBufferBase.h"
#include "GOSoundTypedBufferMono.h"
#include "GOSoundTypedBufferMutable.h"

/**
 * Basic read-only class for manipulation with a memory buffer of planar
 * (channel-major, non-interleaved) sound data.
 *
 * We assume that the buffer consists of nChannels consecutive contiguous
 * channels, each nFrames items long: channel c starts at pData + c *
 * nFrames. This is the counterpart of GOSoundTypedBuffer, which assumes
 * interleaved data. The two are intentionally not related by inheritance:
 * GOSoundTypedBuffer's GetItemIndex(), GetSubBuffer(), CopyChannelFrom() and
 * AddChannelFrom() all assume interleaved stride and would be silently
 * wrong on a planar block.
 *
 * The class is a non-owning wrapper around existing memory. Multiple
 * GOSoundTypedBufferPlanar objects can point to the same memory region
 * (shared data). Copying creates a shallow copy that shares the underlying
 * data.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferPlanar : public GOSoundBufferBase {
  static_assert(std::is_trivially_copyable_v<T>);

public:
  // The type of one sound value
  using Item = T;

  // The type of an element of the array where the buffer keeps the data
  using StorageElement = T;

private:
  // Points to the memory buffer of nChannels * nFrames sound items,
  // channel-major
  const T *p_data;

public:
  /**
   * Constructor for a read-only planar buffer.
   * @param pData Pointer to nChannels * nFrames sound items, channel-major
   * @param nChannels Number of channels
   * @param nFrames Number of frames per channel
   */
  inline GOSoundTypedBufferPlanar(
    const T *pData, unsigned nChannels, unsigned nFrames)
    : GOSoundBufferBase(nChannels, nFrames), p_data(pData) {}

  inline GOSoundTypedBufferPlanar(const GOSoundTypedBufferPlanar &srcBuffer)
    = default;

  /**
   * Views raw bytes as a planar buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nChannels Number of channels
   * @param nFrames Number of frames per channel
   * @return A planar buffer over the bytes
   */
  static inline GOSoundTypedBufferPlanar fromBytes(
    const void *pBytes, unsigned nChannels, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferPlanar(
      reinterpret_cast<const T *>(pBytes), nChannels, nFrames);
  }

  /** @return Pointer to the underlying channel-major data */
  inline const T *GetData() const { return p_data; }

  /** @return true if the buffer has a non-empty shape and non-null data */
  inline bool IsValid() const {
    return m_NChannels > 0 && m_NFrames > 0 && p_data;
  }

  /**
   * Get size of the buffer in bytes.
   * @return Size in bytes (sizeof(T) * GetNItems())
   */
  inline unsigned GetNBytes() const { return sizeof(T) * GetNItems(); }

  /**
   * A contiguous read-only view of one channel.
   * @param channelI Channel index (0-based)
   * @return A read-only view of the frames of the given channel
   */
  inline GOSoundTypedBufferMono<T> GetChannelBuffer(unsigned channelI) const {
    assert(channelI < m_NChannels);
    return GOSoundTypedBufferMono<T>(p_data + channelI * m_NFrames, m_NFrames);
  }

  /**
   * Gathers this buffer into an interleaved buffer of the same shape.
   * @param dstBuffer Interleaved destination buffer, same nChannels and
   *   nFrames as this buffer
   * @note srcBuffer (this) and dstBuffer must not overlap in memory;
   *   in-place planar/interleaved conversion is not supported.
   */
  inline void InterleaveTo(GOSoundTypedBufferMutable<T> &dstBuffer) const {
    GOSoundTypedBufferMutable<T>::assertBuffersCompatible(*this, dstBuffer);
    GOSoundTypedBufferMutable<T>::assertBuffersDisjoint(*this, dstBuffer);

    for (unsigned channelI = 0; channelI < m_NChannels; ++channelI)
      dstBuffer.CopyChannelFrom(GetChannelBuffer(channelI), 0, channelI);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBufferPlanar() : p_data(nullptr) {}

  // Some subclasses may switch to another memory buffer
  inline void Assign(const T *pData, unsigned nChannels, unsigned nFrames) {
    p_data = pData;
    m_NChannels = nChannels;
    m_NFrames = nFrames;
  }
};

#endif /* GOSOUNDTYPEDBUFFERPLANAR_H */
