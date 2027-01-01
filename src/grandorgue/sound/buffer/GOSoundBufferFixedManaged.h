/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERFIXEDMANAGED_H
#define GOSOUNDBUFFERFIXEDMANAGED_H

#include "GOSoundTypedBufferFixedManaged.h"

/** A fixed buffer of float sound items that owns its memory. */
template <unsigned nChannels>
using GOSoundBufferFixedManaged
  = GOSoundTypedBufferFixedManaged<float, nChannels>;

#endif /* GOSOUNDBUFFERFIXEDMANAGED_H */
