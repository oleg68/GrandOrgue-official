/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERSTEREOMANAGED_H
#define GOSOUNDBUFFERSTEREOMANAGED_H

#include "GOSoundTypedBufferStereoManaged.h"

/** A stereo buffer of float sound items that owns its memory. */
using GOSoundBufferStereoManaged = GOSoundTypedBufferStereoManaged<float>;

#endif /* GOSOUNDBUFFERSTEREOMANAGED_H */
