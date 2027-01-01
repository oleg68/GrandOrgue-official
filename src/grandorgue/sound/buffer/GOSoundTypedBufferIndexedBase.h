/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERINDEXEDBASE_H
#define GOSOUNDTYPEDBUFFERINDEXEDBASE_H

#include <cassert>

/**
 * Access to a frame by its index, for the buffers whose frame is one element of
 * the storage: an item in a mono buffer, a Frame in a fixed one.
 *
 * It is a CRTP mixin, so it does not take part in the chain of the buffer
 * classes. The derived buffer inherits it together with its base buffer.
 *
 * @tparam DerivedType the buffer that inherits this mixin
 * @tparam ElementType the type of a frame in the memory
 */
template <typename DerivedType, typename ElementType>
class GOSoundTypedBufferIndexedBase {
public:
  /**
   * @param frameIndex Index of the frame, less than GetNFrames()
   * @return The frame in the memory of the buffer
   */
  inline const ElementType &operator[](unsigned frameIndex) const {
    const DerivedType &buffer = static_cast<const DerivedType &>(*this);

    assert(frameIndex < buffer.GetNFrames());

    const typename DerivedType::Item *pItems = buffer.GetData();
    const ElementType *pElements
      = reinterpret_cast<const ElementType *>(pItems);

    return pElements[frameIndex];
  }
};

#endif /* GOSOUNDTYPEDBUFFERINDEXEDBASE_H */
