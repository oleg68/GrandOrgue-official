/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMONO_H
#define GOSOUNDTYPEDBUFFERMONO_H

#include <cassert>
#include <cstdint>

#include "GOSoundTypedBuffer.h"

/*
 * Forward declaration instead of including GOSoundTypedBufferMutableMono.h:
 * that header includes GOSoundTypedBufferMutable.h, which includes this one
 * (an include cycle). It is enough for the converting constructor below.
 */
template <typename T> class GOSoundTypedBufferMutableMono;

/**
 * Read-only, single-channel view of sound data - the read-only counterpart
 * of GOSoundTypedBufferMutableMono. Used to expose a "this is exactly one
 * curve/channel" contract in public signatures (e.g.
 * GOSoundTypedBufferPlanar::GetChannelBuffer()), making a channel index
 * structurally unrepresentable at the call site rather than merely
 * unnecessary by convention.
 *
 * Design note: GOSoundTypedBufferMutableMono derives from
 * GOSoundTypedBufferMutable, not from this class - a shared parent would need
 * virtual inheritance to avoid a diamond over GOSoundTypedBuffer, which is the
 * wrong tool for a value-like, non-virtual wrapper used in audio inner loops.
 * The two mono types are siblings instead; a GOSoundTypedBufferMutableMono
 * converts to this class implicitly.
 *
 * A buffer that is only ever read from, even if the memory it wraps is
 * written elsewhere (e.g. by an external library through its own pointer,
 * as with a convolver's output block), should be typed as
 * GOSoundTypedBufferMono, not GOSoundTypedBufferMutableMono.
 *
 * There is deliberately no conversion from an arbitrary single-channel
 * GOSoundTypedBuffer.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferMono : public GOSoundTypedBuffer<T> {
  using Base = GOSoundTypedBuffer<T>;

public:
  /**
   * Constructor for a mono read-only buffer.
   * @param pData Pointer to nFrames sound items
   * @param nFrames Number of frames
   */
  inline GOSoundTypedBufferMono(const T *pData, unsigned nFrames)
    : Base(pData, 1, nFrames) {}

  inline GOSoundTypedBufferMono(const GOSoundTypedBufferMono &srcBuffer)
    = default;

  /**
   * Implicit conversion: a mutable mono buffer is also a read-only one.
   * @param srcBuffer The mutable mono buffer to view; shares its data
   */
  inline GOSoundTypedBufferMono(
    const GOSoundTypedBufferMutableMono<T> &srcBuffer)
    : Base(srcBuffer) {}

  /**
   * Views raw bytes as a read-only mono buffer of T items.
   * See GOSoundTypedBuffer::fromBytes() for why it is not a constructor.
   * @param pBytes the first byte; must be aligned to alignof(T)
   * @param nFrames Number of frames
   * @return A mono buffer over the bytes
   */
  static inline GOSoundTypedBufferMono fromBytes(
    const void *pBytes, unsigned nFrames) {
    assert(reinterpret_cast<std::uintptr_t>(pBytes) % alignof(T) == 0);
    return GOSoundTypedBufferMono(reinterpret_cast<const T *>(pBytes), nFrames);
  }

protected:
  // Subclasses may create an invalid instance and then call Assign
  inline GOSoundTypedBufferMono() : Base() {}

public:
  /**
   * Creates a mono sub-buffer sharing the same memory, starting at
   * firstFrameIndex.
   * @param firstFrameIndex Index of the first frame in this buffer
   * @param nFrames Number of frames in the sub-buffer
   * @return A mono buffer over a subset of the data
   */
  inline GOSoundTypedBufferMono GetSubBuffer(
    unsigned firstFrameIndex, unsigned nFrames) const {
    assert(firstFrameIndex + nFrames <= Base::m_NFrames);
    // Mono buffer: frame index = item index
    return GOSoundTypedBufferMono(Base::GetData() + firstFrameIndex, nFrames);
  }
};

#endif /* GOSOUNDTYPEDBUFFERMONO_H */
