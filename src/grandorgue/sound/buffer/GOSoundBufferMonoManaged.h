/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERMONOMANAGED_H
#define GOSOUNDBUFFERMONOMANAGED_H

#include "GOSoundTypedBufferMonoManaged.h"

/** A mono buffer of float sound items that owns its memory. */
using GOSoundBufferMonoManaged = GOSoundTypedBufferMonoManaged<float>;

#endif /* GOSOUNDBUFFERMONOMANAGED_H */
