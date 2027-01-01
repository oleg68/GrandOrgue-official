/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERSTEREOMANAGED_H
#define GOSOUNDTYPEDBUFFERSTEREOMANAGED_H

#include "GOSoundTypedBufferFixedManaged.h"
#include "GOSoundTypedFrameStereo.h"

/** A stereo sound buffer that owns its memory. */
template <typename ItemType>
using GOSoundTypedBufferStereoManaged
  = GOSoundTypedBufferFixedManaged<ItemType, N_STEREO_CHANNELS>;

#endif /* GOSOUNDTYPEDBUFFERSTEREOMANAGED_H */
