/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2027 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOSOUNDTYPEDFRAME_H
#define GOSOUNDTYPEDFRAME_H

#include <array>

/**
 * One frame of a sound buffer: a value for each of nChannels channels. It is
 * an aggregate, so it can be initialised as {left, right}.
 *
 * @tparam ItemType the type of one value (item)
 * @tparam nChannels the number of channels
 */
template <typename ItemType, unsigned nChannels>
struct GOSoundTypedFrame : public std::array<ItemType, nChannels> {
  static_assert(nChannels > 0);

  /**
   * Converts every value of a frame of another item type with static_cast.
   * @param srcFrame the frame to convert
   * @return the converted frame
   */
  template <typename SrcItemType>
  static constexpr GOSoundTypedFrame convertFrom(
    const GOSoundTypedFrame<SrcItemType, nChannels> &srcFrame) {
    GOSoundTypedFrame result;
    ItemType *pDst = result.data();
    const SrcItemType *pSrc = srcFrame.data();

    for (unsigned i = nChannels; i; i--)
      *pDst++ = static_cast<ItemType>(*pSrc++);
    return result;
  }

  /**
   * Creates a new frame with the same value in every channel, where a frame is
   * needed as an expression, for example to initialise a const variable or a
   * constant. To fill an existing frame, use fill().
   *
   * @param value the value of every channel
   * @return a frame filled with value
   */
  static constexpr GOSoundTypedFrame createFilledWith(ItemType value) {
    GOSoundTypedFrame result;

    result.fill(value);
    return result;
  }

  /**
   * Adds another frame channel by channel.
   * @param srcFrame the frame to add, may be *this
   * @return *this
   */
  constexpr GOSoundTypedFrame &operator+=(const GOSoundTypedFrame &srcFrame) {
    // No __restrict: frame += frame is allowed, and then both pointers point
    // to the same items
    ItemType *pDst = this->data();
    const ItemType *pSrc = srcFrame.data();

    for (unsigned i = nChannels; i; i--)
      *pDst++ += *pSrc++;
    return *this;
  }

  /**
   * Multiplies every channel by the same coefficient.
   *
   * For an integer ItemType the product is computed in float and converted
   * back to it with truncation toward zero.
   *
   * @param coeff the multiplier
   * @return *this
   */
  constexpr GOSoundTypedFrame &operator*=(float coeff) {
    ItemType *pDst = this->data();

    for (unsigned i = nChannels; i; i--)
      *pDst++ *= coeff;
    return *this;
  }
};

#endif /* GOSOUNDTYPEDFRAME_H */
