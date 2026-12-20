/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERPLANARMANAGED_H
#define GOSOUNDTYPEDBUFFERPLANARMANAGED_H

#include "GOSoundTypedBufferManagedBase.h"
#include "GOSoundTypedBufferPlanarMutable.h"

/**
 * Planar sound buffer that owns its memory (heap-allocated via unique_ptr).
 * Inherits from GOSoundTypedBufferPlanarMutable and manages its own memory
 * allocation. Resize()/Swap() and the copy/move plumbing are implemented
 * once in GOSoundTypedBufferManagedBase and shared with
 * GOSoundTypedBufferManaged; this class only adds the Rule-of-5
 * constructors/assignment operators with GOSoundTypedBufferPlanar-specific
 * signatures.
 *
 * Use this class when:
 * - The buffer must persist beyond the current scope (e.g. as a class member)
 * - The buffer is large (to avoid stack overflow)
 *
 * @warning In real-time audio callbacks, heap allocation can cause latency
 * spikes. Use GO_DECLARE_LOCAL_SOUND_BUFFER_PLANAR for stack-allocated
 * buffers in such contexts when the buffer size is bounded and small.
 *
 * @tparam T the type of one value (item), for example float
 */
template <typename T>
class GOSoundTypedBufferPlanarManaged
  : public GOSoundTypedBufferManagedBase<GOSoundTypedBufferPlanarMutable<T>> {
  using Base
    = GOSoundTypedBufferManagedBase<GOSoundTypedBufferPlanarMutable<T>>;

public:
  // The read-only view type; it is the same as in the base
  using ReadOnlyBufferType = typename Base::ReadOnlyBufferType;

  // Resize() is protected in the base; make it public here
  using Base::Resize;

  /**
   * Deleted: a managed buffer owns its memory, so it cannot be a view over
   * foreign bytes. Use GOSoundTypedBufferPlanarMutable::fromBytes() for such
   * a view.
   */
  template <typename... Args> static void fromBytes(Args &&...) = delete;

  /**
   * Default constructor - creates empty invalid buffer.
   */
  inline GOSoundTypedBufferPlanarManaged() : Base() {}

  /**
   * Constructor that allocates memory for the buffer.
   * @param nChannels Number of channels
   * @param nFrames Number of frames per channel
   */
  inline GOSoundTypedBufferPlanarManaged(unsigned nChannels, unsigned nFrames)
    : Base() {
    Base::Resize(nChannels, nFrames);
  }

  /**
   * Copy constructor from GOSoundTypedBufferPlanar.
   * @param srcBuffer Source buffer to copy from
   */
  inline GOSoundTypedBufferPlanarManaged(const ReadOnlyBufferType &srcBuffer)
    : Base() {
    Base::CopyDataFrom(srcBuffer);
  }

  /**
   * Copy constructor from another GOSoundTypedBufferPlanarManaged.
   * This constructor is required because when a move constructor is
   * declared, the compiler does not automatically generate a copy
   * constructor (Rule of 5). Delegates to constructor from
   * GOSoundTypedBufferPlanar.
   * @param other Buffer to copy from
   */
  inline GOSoundTypedBufferPlanarManaged(
    const GOSoundTypedBufferPlanarManaged &other)
    : GOSoundTypedBufferPlanarManaged(
      static_cast<const ReadOnlyBufferType &>(other)) {}

  /**
   * Move constructor.
   * @param other Buffer to move from
   */
  inline GOSoundTypedBufferPlanarManaged(
    GOSoundTypedBufferPlanarManaged &&other) noexcept
    : Base() {
    Base::MoveDataFrom(other);
  }

  /**
   * Copy assignment operator from GOSoundTypedBufferPlanar.
   * @param srcBuffer Source buffer to copy from
   * @return Reference to this buffer
   * @note srcBuffer must not be a view into this buffer's own storage; see
   *   GOSoundTypedBufferManagedBase::CopyDataFrom().
   */
  inline GOSoundTypedBufferPlanarManaged &operator=(
    const ReadOnlyBufferType &srcBuffer) {
    if (this != &srcBuffer)
      Base::CopyDataFrom(srcBuffer);
    return *this;
  }

  /**
   * Copy assignment operator from another GOSoundTypedBufferPlanarManaged.
   * This operator is required because when a move assignment operator is
   * declared, the compiler does not automatically generate a copy
   * assignment operator (Rule of 5). Delegates to assignment operator from
   * GOSoundTypedBufferPlanar.
   * @param other Buffer to copy from
   * @return Reference to this buffer
   */
  inline GOSoundTypedBufferPlanarManaged &operator=(
    const GOSoundTypedBufferPlanarManaged &other) {
    // Delegate to the assignment operator from the read-only buffer
    return this->operator=(static_cast<const ReadOnlyBufferType &>(other));
  }

  /**
   * Move assignment operator.
   * @param other Buffer to move from
   * @return Reference to this buffer
   */
  inline GOSoundTypedBufferPlanarManaged &operator=(
    GOSoundTypedBufferPlanarManaged &&other) noexcept {
    if (this != &other)
      Base::MoveDataFrom(other);
    return *this;
  }
};

/**
 * Non-member swap function for compatibility with standard algorithms.
 */
template <typename T>
inline void swap(
  GOSoundTypedBufferPlanarManaged<T> &a,
  GOSoundTypedBufferPlanarManaged<T> &b) noexcept {
  a.Swap(b);
}

#endif /* GOSOUNDTYPEDBUFFERPLANARMANAGED_H */
