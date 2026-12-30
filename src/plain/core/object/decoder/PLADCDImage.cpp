// Copyright (c) 2023. CLAYWORK LLC. All rights reserved.

#include "plain/core/object/decoder/PLADCDImage.hpp"
#include "plain/core/PLAPlatform.hpp"

#include <cstring>

PLADCDImage *PLADCDImage::Create(const PLAString &aName)
{
  PLADCDImage *decoder = new PLADCDImage(aName);
  if (!decoder->Initialize()) {
    delete decoder;
    return nullptr;
  }
  return decoder;
}

PLADCDImage::PLADCDImage(const PLAString &aName) :
  PLAOBJDecoder(aName)
{
}

PLADCDImage::~PLADCDImage()
{
}

bool PLADCDImage::Initialize()
{
  _isInitialized = true;
  return true;
}

PLAImageType PLADCDImage::DetectType(const PLAUInt8 *aHeader, size_t aSize)
{
  if (aSize < 8) {
    return PLAImageType::Raw;
  }

  // PNG signature: 89 50 4E 47 0D 0A 1A 0A
  static const PLAUInt8 kPNGSignature[8] = {
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A
  };
  if (std::memcmp(aHeader, kPNGSignature, 8) == 0) {
    return PLAImageType::Png;
  }

  // JPEG signature: FF D8 FF
  if (aSize >= 3 &&
      aHeader[0] == 0xFF &&
      aHeader[1] == 0xD8 &&
      aHeader[2] == 0xFF) {
    return PLAImageType::Jpg;
  }

  // Default to RAW
  return PLAImageType::Raw;
}

bool PLADCDImage::Decode(const std::vector<PLAUInt8> &aInput,
                          std::vector<PLAUInt8> &aOutput)
{
  if (!_isInitialized || aInput.empty()) {
    return false;
  }

  PLAImageType type = DetectType(aInput.data(), aInput.size());

  switch (type) {
    case PLAImageType::Png:
    case PLAImageType::Jpg:
      return PLAPlatform::DecodeImage(type, aInput, aOutput,
                                      _decodedWidth, _decodedHeight);
    case PLAImageType::Raw:
    default:
      // RAW: copy as-is (no decoding needed)
      aOutput = aInput;
      return true;
  }
}
