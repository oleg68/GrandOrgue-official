/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERSTEREOMUTABLE_H
#define GOSOUNDBUFFERSTEREOMUTABLE_H

#include "GOSoundTypedBufferStereoMutable.h"

/** A mutable stereo buffer of float sound items. */
using GOSoundBufferStereoMutable = GOSoundTypedBufferStereoMutable<float>;

/** Declares a local float stereo sound buffer on the stack. */
#define GO_DECLARE_LOCAL_SOUND_BUFFER_STEREO(varName, nFrames)                 \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(float, varName, nFrames)

#endif /* GOSOUNDBUFFERSTEREOMUTABLE_H */
