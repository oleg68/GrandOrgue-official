/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFER_H
#define GOSOUNDTYPEDBUFFER_H

#include <cassert>
#include <cstdint>
#include <type_traits>

#include "GOSoundBufferBase.h"

/**
 * Basic read-only class for manipulation with a memory buffer of sound data.
 *
 * An item is a single value of the data type used; ie a float for GrandOrgue
 * audio output. A frame contains an item for each channel.
 *
 * We assume that the buffer has interleaved format: it consists of nFrames
 * consecutive multichannel frames. One multichannel frame consists of
 * nChannels consecutive sound items.
 *
 * The class is a non-owning wrapper around existing memory. Multiple
 * GOSoundTypedBuffer objects can point to the same memory region (shared
 * data). Copying creates a shallow copy that shares the underlying data.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T> class GOSoundTypedBuffer : public GOSoundBufferBase {
  static_assert(std::is_trivially_copyable_v<T>);

public:
  // The type of one sound value
  using Item = T;

  // The type of an element of the array where the buffer keeps the data
  using StorageElement = T;

private:
  // Points to the memory buffer of nChannels * nFrames sound items
  const T *p_data;

public:
  /**
   * Constructor for a read-only buffer.
   * @param pData Pointer to nChannels * nFrames sound items, interleaved
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBuffer(
    const T *pData, unsigned nChannels, unsigned nFrames)
    : GOSoundBufferBase(nChannels, nFrames), p_data(pData) {}

  inline GOSoundTypedBuffer(const GOSoundTypedBuffer &srcBuffer) = default;

  /**
   * Views raw bytes as a buffer of T items, for example the bytes of an audio
   * section or a recorder block.
   *
   * It is a named factory, not a constructor, deliberately: a constructor
   * taking const void * next to the one taking const T * would accept a
   * pointer to any other type through the implicit conversion to void * (and
   * a plain nullptr would be ambiguous between the two), so a buffer of one
   * item type could silently be created over memory of another one. The
   * explicit name also makes the reinterpretation visible and searchable at
   * the call site.
   *
   * The caller guarantees that the bytes hold objects of T: either they were
   * created implicitly (T is trivially copyable, hence an implicit-lifetime
   * type, and the memory comes from an allocation function or was filled by
   * memcpy) or they already exist.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   * @return A buffer over the bytes
   */
  static inline GOSoundTypedBuffer fromBytes(
    const void *pBytes, unsigned nChannels, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBuffer(
      reinterpret_cast<const T *>(pBytes), nChannels, nFrames);
  }

  /** @return Pointer to the first sound item */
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
   * Calculate the index of a specific item in the buffer.
   * @param frameIndex Index of the frame from the beginning of the buffer
   * @param channelN Channel number within the frame (0-based)
   * @return Index of the sound item from the beginning of the buffer
   */
  inline unsigned GetItemIndex(
    unsigned frameIndex, unsigned channelN = 0) const {
    // For safety, we could add assertions here:
    // assert(frameIndex < m_NFrames);
    // assert(channelN < m_NChannels);
    return getNItems(m_NChannels, frameIndex) + channelN;
  }

  /**
   * Create a sub-buffer that shares the same memory region starting from
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A new buffer object pointing to a subset of the original data
   */
  inline GOSoundTypedBuffer GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) const {
    assert(firstFrameIndex + nFrames <= m_NFrames);
    return GOSoundTypedBuffer(
      p_data + GetItemIndex(firstFrameIndex), m_NChannels, nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBuffer() : p_data(nullptr) {}

  // Some subclasses may switch to another memory buffer
  inline void Assign(const T *pData, unsigned nChannels, unsigned nFrames) {
    p_data = pData;
    m_NChannels = nChannels;
    m_NFrames = nFrames;
  }
};

#endif /* GOSOUNDTYPEDBUFFER_H */
