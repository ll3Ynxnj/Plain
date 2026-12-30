// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_PLAOPENCVIMAGEDECODER_HPP
#define PLAIN_PLAOPENCVIMAGEDECODER_HPP

#include <vector>
#include "plain/core/PLAImageType.hpp"
#include "plain/core/primitive/PLAPRMType.hpp"

class PLAOpenCVImageDecoder
{
public:
  /// Decodes PNG or JPEG into RGBA. aType is only used in error messages.
  static bool Decode(PLAImageType aType, const std::vector<PLAUInt8> &aInput,
                     std::vector<PLAUInt8> &aOutput,
                     PLASize &aWidth, PLASize &aHeight);
};

#endif // PLAIN_PLAOPENCVIMAGEDECODER_HPP
