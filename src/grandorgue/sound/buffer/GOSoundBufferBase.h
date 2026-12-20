/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDBUFFERBASE_H
#define GOSOUNDBUFFERBASE_H

#include <cassert>

/**
 * The non-template root of all sound buffers, interleaved and planar. It knows
 * only the shape: the number of channels and frames. An item is a single value;
 * a frame contains an item for each channel.
 */
class GOSoundBufferBase {
protected:
  // Number of frames in the buffer
  unsigned m_NFrames;

  // Number of channels in the buffer
  unsigned m_NChannels;

  /**
   * Creates an invalid empty shape (0 channels, 0 frames). Subclasses may
   * create an invalid instance and then they may call Assign.
   */
  inline GOSoundBufferBase() : m_NFrames(0), m_NChannels(0) {}

  /**
   * Creates the shape of a buffer.
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   */
  inline GOSoundBufferBase(unsigned nChannels, unsigned nFrames)
    : m_NFrames(nFrames), m_NChannels(nChannels) {}

public:
  /**
   * Calculate total number of sound items for given number of channels and
   * frames.
   * @param nChannels Number of channels
   * @param nFrames Number of frames
   * @return Total number of sound items (nChannels * nFrames)
   */
  static inline unsigned getNItems(unsigned nChannels, unsigned nFrames) {
    return nChannels * nFrames;
  }

  /** @return Number of channels in this buffer */
  inline unsigned GetNChannels() const { return m_NChannels; }

  /** @return Number of frames in this buffer */
  inline unsigned GetNFrames() const { return m_NFrames; }

  /**
   * Get total number of sound items in this buffer.
   * @return Total number of sound items (GetNChannels() * GetNFrames())
   */
  inline unsigned GetNItems() const {
    return getNItems(m_NChannels, m_NFrames);
  }
};

#endif /* GOSOUNDBUFFERBASE_H */
