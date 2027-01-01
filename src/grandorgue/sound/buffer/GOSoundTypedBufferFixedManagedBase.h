/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERFIXEDMANAGEDBASE_H
#define GOSOUNDTYPEDBUFFERFIXEDMANAGEDBASE_H

#include "GOSoundTypedBufferManagedBase.h"

/**
 * A sound buffer that owns its memory, for the mutable buffers that have
 * N_CHANNELS: the fixed and the mono ones.
 *
 * An empty buffer (created by default or moved from) is invalid, but its number
 * of channels is N_CHANNELS, also when seen through GOSoundBufferBase.
 *
 * @tparam FixedMutableType the mutable buffer to own the memory of
 */
template <typename FixedMutableType>
class GOSoundTypedBufferFixedManagedBase
  : public GOSoundTypedBufferManagedBase<FixedMutableType> {
  using Base = GOSoundTypedBufferManagedBase<FixedMutableType>;

public:
  using ReadOnlyBuffer = typename Base::ReadOnlyBuffer;

  /** Deleted: a managed buffer cannot be a view over foreign bytes. */
  template <typename... Args> static void fromBytes(Args &&...) = delete;

  /**
   * Resizes the buffer. The data is lost if the number of frames changes.
   * @param nFrames New number of frames
   */
  inline void Resize(unsigned nFrames) {
    Base::Resize(FixedMutableType::N_CHANNELS, nFrames);
  }

private:
  /**
   * Moves the data of other into this buffer and keeps N_CHANNELS in the
   * emptied other: the base leaves 0 channels there.
   *
   * @param other Buffer to move from
   */
  inline void TakeDataFrom(GOSoundTypedBufferFixedManagedBase &other) noexcept {
    Base::MoveDataFrom(other);
    other.Assign(nullptr, FixedMutableType::N_CHANNELS, 0);
  }

public:
  /** Creates an empty invalid buffer. */
  inline GOSoundTypedBufferFixedManagedBase() : Base() {}

  /** @param nFrames Number of frames to allocate */
  inline explicit GOSoundTypedBufferFixedManagedBase(unsigned nFrames)
    : Base() {
    Resize(nFrames);
  }

  /** @param srcBuffer Source buffer to copy from */
  inline GOSoundTypedBufferFixedManagedBase(const ReadOnlyBuffer &srcBuffer)
    : Base() {
    Base::CopyDataFrom(srcBuffer);
  }

  /** @param other Buffer to copy from */
  inline GOSoundTypedBufferFixedManagedBase(
    const GOSoundTypedBufferFixedManagedBase &other)
    : GOSoundTypedBufferFixedManagedBase(ReadOnlyBuffer(other)) {}

  /** @param other Buffer to move from */
  inline GOSoundTypedBufferFixedManagedBase(
    GOSoundTypedBufferFixedManagedBase &&other) noexcept
    : Base() {
    TakeDataFrom(other);
  }

  /**
   * @param srcBuffer Source buffer, not a view into this one: CopyDataFrom()
   *   asserts that
   */
  inline GOSoundTypedBufferFixedManagedBase &operator=(
    const ReadOnlyBuffer &srcBuffer) {
    Base::CopyDataFrom(srcBuffer);
    return *this;
  }

  inline GOSoundTypedBufferFixedManagedBase &operator=(
    const GOSoundTypedBufferFixedManagedBase &other) {
    if (this != &other)
      Base::CopyDataFrom(other);
    return *this;
  }

  inline GOSoundTypedBufferFixedManagedBase &operator=(
    GOSoundTypedBufferFixedManagedBase &&other) noexcept {
    if (this != &other)
      TakeDataFrom(other);
    return *this;
  }
};

template <typename FixedMutableType>
inline void swap(
  GOSoundTypedBufferFixedManagedBase<FixedMutableType> &a,
  GOSoundTypedBufferFixedManagedBase<FixedMutableType> &b) noexcept {
  a.Swap(b);
}

#endif /* GOSOUNDTYPEDBUFFERFIXEDMANAGEDBASE_H */
