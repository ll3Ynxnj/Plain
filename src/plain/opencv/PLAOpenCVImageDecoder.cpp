// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include "plain/opencv/PLAOpenCVImageDecoder.hpp"
#include "plain/core/object/PLAOBJError.hpp"

#include <cstring>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

bool PLAOpenCVImageDecoder::Decode(PLAImageType aType,
                                   const std::vector<PLAUInt8> &aInput,
                                   std::vector<PLAUInt8> &aOutput,
                                   PLASize &aWidth, PLASize &aHeight)
{
  cv::Mat encoded(1, static_cast<int>(aInput.size()), CV_8UC1,
                  const_cast<PLAUInt8 *>(aInput.data()));
  cv::Mat decoded = cv::imdecode(encoded, cv::IMREAD_UNCHANGED);

  if (decoded.empty()) {
    PLA_ERROR_ISSUE(PLAErrorType::Expect, "Failed to decode %s image.",
                    aType == PLAImageType::Png ? "PNG" : "JPEG");
    return false;
  }

  // Convert to RGBA
  cv::Mat rgba;
  if (decoded.channels() == 4) {
    cv::cvtColor(decoded, rgba, cv::COLOR_BGRA2RGBA);
  } else if (decoded.channels() == 3) {
    cv::cvtColor(decoded, rgba, cv::COLOR_BGR2RGBA);
  } else if (decoded.channels() == 1) {
    cv::cvtColor(decoded, rgba, cv::COLOR_GRAY2RGBA);
  } else {
    PLA_ERROR_ISSUE(PLAErrorType::Expect,
                    "Unexpected number of channels: %d", decoded.channels());
    return false;
  }

  aWidth  = static_cast<PLASize>(rgba.cols);
  aHeight = static_cast<PLASize>(rgba.rows);

  // Copy to output vector
  size_t dataSize = static_cast<size_t>(rgba.cols) * rgba.rows * 4;
  aOutput.resize(dataSize);
  std::memcpy(aOutput.data(), rgba.data, dataSize);

  return true;
}
