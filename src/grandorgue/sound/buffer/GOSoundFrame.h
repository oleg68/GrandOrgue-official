/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDFRAME_H
#define GOSOUNDFRAME_H

#include "GOSoundTypedFrame.h"

/** A frame of float sound items. */
template <unsigned nChannels>
using GOSoundFrame = GOSoundTypedFrame<float, nChannels>;

#endif /* GOSOUNDFRAME_H */
