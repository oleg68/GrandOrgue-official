/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERPLANARMUTABLE_H
#define GOSOUNDBUFFERPLANARMUTABLE_H

#include "GOSoundTypedBufferPlanarMutable.h"

/** Mutable planar buffer of float sound items. */
using GOSoundBufferPlanarMutable = GOSoundTypedBufferPlanarMutable<float>;

/**
 * Declares a local float planar sound buffer on the stack. See
 * GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_PLANAR.
 *
 * Example:
 *   GO_DECLARE_LOCAL_SOUND_BUFFER_PLANAR(myBuffer, 2, 480);
 */
#define GO_DECLARE_LOCAL_SOUND_BUFFER_PLANAR(varName, nChannels, nFrames)      \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_PLANAR(float, varName, nChannels, nFrames)

#endif /* GOSOUNDBUFFERPLANARMUTABLE_H */
