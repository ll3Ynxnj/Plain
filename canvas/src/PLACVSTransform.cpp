// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include "plain/canvas/PLACVSTransform.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

void PLACVSTransform::SetScaleLimits(double aMin, double aMax)
{
  if (!(aMin > 0) || !(aMax >= aMin)) { return; }
  _minScale = aMin;
  _maxScale = aMax;
  _scale = std::clamp(_scale, _minScale, _maxScale);
}

void PLACVSTransform::Set(double aScale, double aRotation,
                          PLACVSVec2 aTranslation)
{
  _scale = std::clamp(aScale, _minScale, _maxScale);
  _rotation = std::remainder(aRotation, 2 * std::numbers::pi);
  _translation = aTranslation;
}

void PLACVSTransform::Fit(PLACVSVec2 aCanvasSize, PLACVSVec2 aViewSize,
                          double aMargin)
{
  if (!(aCanvasSize.x > 0) || !(aCanvasSize.y > 0)) { return; }
  const double width = std::max(aViewSize.x - 2 * aMargin, 1.0);
  const double height = std::max(aViewSize.y - 2 * aMargin, 1.0);
  _scale = std::clamp(std::min(width / aCanvasSize.x, height / aCanvasSize.y),
                      _minScale, _maxScale);
  _rotation = 0;
  _translation = {(aViewSize.x - aCanvasSize.x * _scale) / 2,
                  (aViewSize.y - aCanvasSize.y * _scale) / 2};
}

void PLACVSTransform::Pan(PLACVSVec2 aDelta)
{
  _translation.x += aDelta.x;
  _translation.y += aDelta.y;
}

void PLACVSTransform::Pinch(PLACVSVec2 aFromA, PLACVSVec2 aFromB,
                            PLACVSVec2 aToA, PLACVSVec2 aToB, bool aRotates)
{
  const PLACVSVec2 from = {aFromB.x - aFromA.x, aFromB.y - aFromA.y};
  const PLACVSVec2 to = {aToB.x - aToA.x, aToB.y - aToA.y};
  const double fromLength = std::hypot(from.x, from.y);
  const double toLength = std::hypot(to.x, to.y);
  const PLACVSVec2 fromCenter = {(aFromA.x + aFromB.x) / 2,
                                 (aFromA.y + aFromB.y) / 2};
  const PLACVSVec2 toCenter = {(aToA.x + aToB.x) / 2, (aToA.y + aToB.y) / 2};
  const PLACVSVec2 anchor = ToCanvas(fromCenter);

  // Fingers on the same spot give no usable distance or angle
  if (fromLength > 1e-6 && toLength > 1e-6) {
    _scale = std::clamp(_scale * toLength / fromLength, _minScale, _maxScale);
    if (aRotates) {
      _rotation = std::remainder(
        _rotation + std::atan2(to.y, to.x) - std::atan2(from.y, from.x),
        2 * std::numbers::pi);
    }
  }
  const PLACVSVec2 moved = ToView(anchor);
  Pan({toCenter.x - moved.x, toCenter.y - moved.y});
}

PLACVSVec2 PLACVSTransform::ToView(PLACVSVec2 aCanvasPoint) const
{
  const double c = std::cos(_rotation) * _scale;
  const double s = std::sin(_rotation) * _scale;
  return {c * aCanvasPoint.x - s * aCanvasPoint.y + _translation.x,
          s * aCanvasPoint.x + c * aCanvasPoint.y + _translation.y};
}

PLACVSVec2 PLACVSTransform::ToCanvas(PLACVSVec2 aViewPoint) const
{
  const double c = std::cos(_rotation) / _scale;
  const double s = std::sin(_rotation) / _scale;
  const double x = aViewPoint.x - _translation.x;
  const double y = aViewPoint.y - _translation.y;
  return {c * x + s * y, -s * x + c * y};
}
