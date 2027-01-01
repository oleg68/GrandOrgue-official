/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERFIXED_H
#define GOSOUNDBUFFERFIXED_H

#include "GOSoundTypedBufferFixed.h"

/** A read-only fixed buffer of float sound items. */
template <unsigned nChannels>
using GOSoundBufferFixed = GOSoundTypedBufferFixed<float, nChannels>;

#endif /* GOSOUNDBUFFERFIXED_H */
