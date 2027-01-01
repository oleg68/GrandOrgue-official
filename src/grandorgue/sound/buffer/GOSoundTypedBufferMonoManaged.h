/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERMONOMANAGED_H
#define GOSOUNDTYPEDBUFFERMONOMANAGED_H

#include "GOSoundTypedBufferFixedManagedBase.h"
#include "GOSoundTypedBufferMonoMutable.h"

/** A mono sound buffer that owns its memory. */
template <typename ItemType>
using GOSoundTypedBufferMonoManaged
  = GOSoundTypedBufferFixedManagedBase<GOSoundTypedBufferMonoMutable<ItemType>>;

#endif /* GOSOUNDTYPEDBUFFERMONOMANAGED_H */
