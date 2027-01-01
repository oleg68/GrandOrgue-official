/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERSTEREO_H
#define GOSOUNDTYPEDBUFFERSTEREO_H

#include "GOSoundTypedBufferFixed.h"
#include "GOSoundTypedFrameStereo.h"

/** A read-only interleaved stereo buffer. */
template <typename ItemType>
using GOSoundTypedBufferStereo
  = GOSoundTypedBufferFixed<ItemType, N_STEREO_CHANNELS>;

#endif /* GOSOUNDTYPEDBUFFERSTEREO_H */
