/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERMUTABLE_H
#define GOSOUNDBUFFERMUTABLE_H

#include "GOSoundTypedBufferMutable.h"

/** Mutable interleaved buffer of float sound items. */
using GOSoundBufferMutable = GOSoundTypedBufferMutable<float>;

/**
 * Declares a local float sound buffer on the stack. See
 * GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER.
 *
 * Example:
 *   GO_DECLARE_LOCAL_SOUND_BUFFER(myBuffer, 2, 480);
 *   // Creates:
 *   // - float myBufferMemory[960];
 *   // - GOSoundBufferMutable myBuffer(myBufferMemory, 2, 480);
 */
#define GO_DECLARE_LOCAL_SOUND_BUFFER(varName, nChannels, nFrames)             \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER(float, varName, nChannels, nFrames)

#endif /* GOSOUNDBUFFERMUTABLE_H */
