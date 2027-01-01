/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDFRAMESTEREO_H
#define GOSOUNDTYPEDFRAMESTEREO_H

#include "GOSoundTypedFrame.h"

/** The number of channels of a stereo frame or buffer. */
constexpr unsigned N_STEREO_CHANNELS = 2;

/** A stereo frame: the left and the right item. */
template <typename ItemType>
using GOSoundTypedFrameStereo = GOSoundTypedFrame<ItemType, N_STEREO_CHANNELS>;

#endif /* GOSOUNDTYPEDFRAMESTEREO_H */
