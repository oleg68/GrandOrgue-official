/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERINDEXEDMUTABLEBASE_H
#define GOSOUNDTYPEDBUFFERINDEXEDMUTABLEBASE_H

#include "GOSoundTypedBufferIndexedBase.h"

/**
 * The mutable counterpart of GOSoundTypedBufferIndexedBase.
 *
 * @tparam DerivedType the mutable buffer that inherits this mixin
 * @tparam ElementType the type of a frame in the memory
 */
template <typename DerivedType, typename ElementType>
class GOSoundTypedBufferIndexedMutableBase
  : public GOSoundTypedBufferIndexedBase<DerivedType, ElementType> {
  using Base = GOSoundTypedBufferIndexedBase<DerivedType, ElementType>;

public:
  // Un-hide the const overload for a const mutable buffer
  using Base::operator[];

  /**
   * @param frameIndex Index of the frame, less than GetNFrames()
   * @return The frame in the memory of the buffer
   */
  inline ElementType &operator[](unsigned frameIndex) {
    const Base &readOnlyBase = *this;

    return const_cast<ElementType &>(readOnlyBase[frameIndex]);
  }
};

#endif /* GOSOUNDTYPEDBUFFERINDEXEDMUTABLEBASE_H */
