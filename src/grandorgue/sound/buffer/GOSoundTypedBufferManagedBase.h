/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMANAGEDBASE_H
#define GOSOUNDTYPEDBUFFERMANAGEDBASE_H

#include <memory>
#include <utility>

/**
 * Shared implementation of an owning (heap-allocated) sound buffer. Used as
 * the base of both GOSoundTypedBufferManaged (interleaved,
 * MutableBufferType=GOSoundTypedBufferMutable<T>) and
 * GOSoundTypedBufferPlanarManaged (planar,
 * MutableBufferType=GOSoundTypedBufferPlanarMutable<T>), so that
 * Resize()/CopyDataFrom()/MoveDataFrom()/Swap() are written once for both
 * memory layouts. The read-only counterpart is
 * MutableBufferType::ReadOnlyBuffer.
 *
 * Not meant to be used directly - GOSoundTypedBufferManaged,
 * GOSoundTypedBufferPlanarManaged and GOSoundTypedBufferFixedManagedBase
 * (MutableBufferType is a FixedMutable or a MonoMutable) are its subclasses,
 * and they add the Rule-of-5 constructors/assignment operators with their own
 * signatures.
 *
 * @warning In real-time audio callbacks, heap allocation can cause latency
 * spikes. Use a stack-allocated buffer (GO_DECLARE_LOCAL_SOUND_BUFFER or
 * GO_DECLARE_LOCAL_SOUND_BUFFER_PLANAR) in such contexts when the buffer
 * size is bounded and small.
 */
template <typename MutableBufferType>
class GOSoundTypedBufferManagedBase : public MutableBufferType {
public:
  // The read-only view type of the underlying mutable buffer
  using ReadOnlyBuffer = typename MutableBufferType::ReadOnlyBuffer;

  // The type of an element of the array owned by this buffer
  using StorageElement = typename MutableBufferType::StorageElement;

private:
  // The memory buffer that contains sound items. It is deleted automatically
  // when the instance is destroyed
  std::unique_ptr<StorageElement[]> o_data;

  /**
   * @return The pointer to the first item of the storage, as Assign() takes
   *   it. The storage is an array of StorageElement, and each of them consists
   *   of items only
   */
  inline typename MutableBufferType::Item *GetItemsData() const {
    return reinterpret_cast<typename MutableBufferType::Item *>(o_data.get());
  }

protected:
  /**
   * Creates an empty invalid buffer. Resize() allocates its memory.
   */
  inline GOSoundTypedBufferManagedBase() : MutableBufferType() {}

  /**
   * Resize the buffer to new dimensions.
   * If dimensions differ, memory is reallocated and all existing data in
   * the buffer is lost. The concrete classes make it public.
   *
   * @param nChannels New number of channels
   * @param nFrames New number of frames per channel
   */
  void Resize(unsigned nChannels, unsigned nFrames) {
    const unsigned oldNElements = MutableBufferType::getNElements(
      MutableBufferType::GetNChannels(), MutableBufferType::GetNFrames());
    const unsigned newNElements
      = MutableBufferType::getNElements(nChannels, nFrames);

    // reallocate memory only if the number of elements is changed
    if (newNElements != oldNElements) {
      if (newNElements)
        o_data = std::make_unique<StorageElement[]>(newNElements);
      else
        o_data.reset();
    }
    MutableBufferType::Assign(GetItemsData(), nChannels, nFrames);
  }

  /**
   * Copy data from source buffer (resizes this buffer to match source).
   * @param srcBuffer Source buffer to copy from
   * @note srcBuffer must not be a view into this buffer's own storage:
   *   Resize() may free/reallocate it before the data is copied.
   */
  void CopyDataFrom(const ReadOnlyBuffer &srcBuffer) {
    MutableBufferType::assertBuffersDisjoint(*this, srcBuffer);
    Resize(srcBuffer.GetNChannels(), srcBuffer.GetNFrames());
    // After Resize, both buffers have same validity: either both valid or
    // both invalid
    if (MutableBufferType::IsValid())
      MutableBufferType::CopyFrom(srcBuffer);
  }

  /**
   * Move data from another GOSoundTypedBufferManagedBase.
   * Helper for move constructor and move assignment operator.
   * @param other Buffer to move from (will be left in empty state)
   */
  void MoveDataFrom(GOSoundTypedBufferManagedBase &other) noexcept {
    o_data = std::move(other.o_data);
    MutableBufferType::Assign(
      other.GetData(), other.GetNChannels(), other.GetNFrames());
    other.Assign(nullptr, 0, 0);
  }

public:
  /**
   * Swap contents with another GOSoundTypedBufferManagedBase.
   * @param other Buffer to swap with
   */
  void Swap(GOSoundTypedBufferManagedBase &other) noexcept {
    // Save current data of this buffer
    const unsigned oldChannels = MutableBufferType::GetNChannels();
    const unsigned oldFrames = MutableBufferType::GetNFrames();

    // Swap ownership of memory
    std::swap(o_data, other.o_data);

    // Update this buffer from new o_data
    MutableBufferType::Assign(
      GetItemsData(), other.GetNChannels(), other.GetNFrames());

    // Update other buffer from new other.o_data
    other.Assign(other.GetItemsData(), oldChannels, oldFrames);
  }
};

#endif /* GOSOUNDTYPEDBUFFERMANAGEDBASE_H */
