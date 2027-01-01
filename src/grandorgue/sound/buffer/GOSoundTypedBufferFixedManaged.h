/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERFIXEDMANAGED_H
#define GOSOUNDTYPEDBUFFERFIXEDMANAGED_H

#include "GOSoundTypedBufferFixedManagedBase.h"
#include "GOSoundTypedBufferFixedMutable.h"

/** A fixed sound buffer that owns its memory. */
template <typename ItemType, unsigned nChannels>
using GOSoundTypedBufferFixedManaged = GOSoundTypedBufferFixedManagedBase<
  GOSoundTypedBufferFixedMutable<ItemType, nChannels>>;

#endif /* GOSOUNDTYPEDBUFFERFIXEDMANAGED_H */
