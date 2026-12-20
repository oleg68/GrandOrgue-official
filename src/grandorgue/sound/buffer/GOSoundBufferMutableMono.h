/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERMUTABLEMONO_H
#define GOSOUNDBUFFERMUTABLEMONO_H

#include "GOSoundTypedBufferMutableMono.h"

/** Mutable single-channel buffer of float sound items. */
using GOSoundBufferMutableMono = GOSoundTypedBufferMutableMono<float>;

/**
 * Declares a local float mono sound buffer on the stack. See
 * GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO.
 */
#define GO_DECLARE_LOCAL_SOUND_BUFFER_MONO(varName, nFrames)                   \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_MONO(float, varName, nFrames)

#endif /* GOSOUNDBUFFERMUTABLEMONO_H */
