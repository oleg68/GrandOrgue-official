/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDBUFFERSTEREOMUTABLE_H
#define GOSOUNDTYPEDBUFFERSTEREOMUTABLE_H

#include "GOSoundTypedBufferFixedMutable.h"
#include "GOSoundTypedFrameStereo.h"

/** A mutable interleaved stereo buffer. */
template <typename ItemType>
using GOSoundTypedBufferStereoMutable
  = GOSoundTypedBufferFixedMutable<ItemType, N_STEREO_CHANNELS>;

/**
 * The same as GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_FIXED with N_STEREO_CHANNELS
 * channels.
 */
#define GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_STEREO(ItemType, varName, nFrames) \
  GO_DECLARE_LOCAL_TYPED_SOUND_BUFFER_FIXED(                                   \
    ItemType, N_STEREO_CHANNELS, varName, nFrames)

#endif /* GOSOUNDTYPEDBUFFERSTEREOMUTABLE_H */
