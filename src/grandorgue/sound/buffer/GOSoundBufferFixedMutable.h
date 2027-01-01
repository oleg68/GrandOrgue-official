/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERFIXEDMUTABLE_H
#define GOSOUNDBUFFERFIXEDMUTABLE_H

#include "GOSoundTypedBufferFixedMutable.h"

/** A mutable fixed buffer of float sound items. */
template <unsigned nChannels>
using GOSoundBufferFixedMutable
  = GOSoundTypedBufferFixedMutable<float, nChannels>;

/** Declares a local float fixed sound buffer on the stack. */
#define GO_DECLARE_LOCAL_SOUND_BUFFER_FIXED(nChannels, varName, nFrames)       \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_FIXED(float, nChannels, varName, nFrames)

#endif /* GOSOUNDBUFFERFIXEDMUTABLE_H */
