// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include "plain/core/PLAPlatform.hpp"
#include "plain/core/object/PLAOBJError.hpp"
#include "plain/freetype/PLAFreeTypeFontRasterizer.hpp"
#include "plain/glut/PLAGLUTRenderer.hpp"
#include "plain/opencv/PLAOpenCVFontRasterizer.hpp"
#include "plain/opencv/PLAOpenCVImageDecoder.hpp"

PLAOBJRenderer *PLAPlatform::CreateRenderer(PLARendererType aType)
{
  switch (aType)
  {
    case PLARendererType::GLUT:
      return PLAGLUTRenderer::Create();
    default:
      PLA_ERROR_ISSUE(PLAErrorType::Assert,
                      "Unexpected renderer type detected.");
      return nullptr;
  }
}

PLAOBJFontRasterizer *PLAPlatform::CreateFontRasterizer(
  PLAFontRasterizerType aType, const PLAString &aName)
{
  switch (aType)
  {
    case PLAFontRasterizerType::OpenCV:
      return PLAOpenCVFontRasterizer::Create(aName);
    case PLAFontRasterizerType::FreeType:
      return PLAFreeTypeFontRasterizer::Create(aName);
    default:
      PLA_ERROR_ISSUE(PLAErrorType::Assert,
                      "Unexpected font rasterizer type detected.");
      return nullptr;
  }
}

bool PLAPlatform::DecodeImage(PLAImageType aType,
                              const std::vector<PLAUInt8> &aInput,
                              std::vector<PLAUInt8> &aOutput,
                              PLASize &aWidth, PLASize &aHeight)
{
  return PLAOpenCVImageDecoder::Decode(aType, aInput, aOutput, aWidth, aHeight);
}
