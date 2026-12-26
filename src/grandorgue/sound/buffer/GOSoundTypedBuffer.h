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

#include "GOSoundTypedBufferData.h"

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
template <typename T>
class GOSoundTypedBuffer : public GOSoundTypedBufferData<T> {
  using Base = GOSoundTypedBufferData<T>;

public:
  /**
   * Constructor for a read-only buffer.
   * @param pData Pointer to nChannels * nFrames sound items, interleaved
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBuffer(
    const T *pData, unsigned nChannels, unsigned nFrames)
    : Base(pData, nChannels, nFrames) {}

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

protected:
  // Subclasses may create an invalid instance and then they may call Assign
  inline GOSoundTypedBuffer() : Base() {}

public:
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
    return Base::getNItems(Base::m_NChannels, frameIndex) + channelN;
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
    Base::AssertFrameRange(firstFrameIndex, nFrames);
    return GOSoundTypedBuffer(
      Base::GetData() + GetItemIndex(firstFrameIndex),
      Base::m_NChannels,
      nFrames);
  }
};

#endif /* GOSOUNDTYPEDBUFFER_H */
