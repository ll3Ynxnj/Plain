// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_PLAPLATFORM_HPP
#define PLAIN_PLAPLATFORM_HPP

#include <vector>
#include "plain/core/PLAFontRasterizerType.hpp"
#include "plain/core/PLAImageType.hpp"
#include "plain/core/PLARendererType.hpp"
#include "plain/core/primitive/PLAPRMType.hpp"

class PLAOBJFontRasterizer;
class PLAOBJRenderer;

/// What core needs from each platform. Core only declares these functions; each
/// platform defines all of them once (src/plain/desktop/ for desktop), so a
/// missing one fails at link time.
namespace PLAPlatform
{
  /// Returns nullptr when the platform does not have the type.
  PLAOBJRenderer *CreateRenderer(PLARendererType aType);

  /// Returns nullptr when the platform does not have the type. The caller binds
  /// the rasterizer.
  PLAOBJFontRasterizer *CreateFontRasterizer(PLAFontRasterizerType aType,
                                             const PLAString &aName);

  /// Decodes an encoded image (PNG or JPEG) into RGBA, 8 bits per channel.
  bool DecodeImage(PLAImageType aType, const std::vector<PLAUInt8> &aInput,
                   std::vector<PLAUInt8> &aOutput,
                   PLASize &aWidth, PLASize &aHeight);
}

#endif // PLAIN_PLAPLATFORM_HPP
