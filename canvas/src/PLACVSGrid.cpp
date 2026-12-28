// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include "plain/canvas/PLACVSGrid.hpp"

#include <algorithm>
#include <cmath>

PLACVSGridLayout PLACVSGridLayout::Make(const PLACVSTransform &aTransform,
                                        PLACVSVec2 aViewSize,
                                        double aScreenScale)
{
  const PLACVSVec2 middle =
    aTransform.ToCanvas({aViewSize.x / 2, aViewSize.y / 2});
  const double pixelSize = 1 / (aTransform.GetScale() * aScreenScale);
  const double cosine = std::cos(aTransform.GetRotation());
  const double sine = std::sin(aTransform.GetRotation());

  PLACVSGridLayout layout;
  layout.baseX = static_cast<int64_t>(std::floor(middle.x));
  layout.baseY = static_cast<int64_t>(std::floor(middle.y));
  layout.center = {middle.x - static_cast<double>(layout.baseX),
                   middle.y - static_cast<double>(layout.baseY)};
  layout.stepX = {cosine * pixelSize, -sine * pixelSize};
  layout.stepY = {sine * pixelSize, cosine * pixelSize};
  layout.pixelSize = pixelSize;
  // Less than a tenth of a pixel off across the largest screens
  layout.isAligned = std::min(std::abs(cosine), std::abs(sine)) < 1e-5;
  return layout;
}

uint32_t PLACVSGridLayout::GetPhase(int64_t aBase, uint32_t aSpacing)
{
  if (aSpacing == 0) { return 0; }
  const int64_t rest = aBase % aSpacing;
  return static_cast<uint32_t>(rest < 0 ? rest + aSpacing : rest);
}

bool PLACVSIsGridVisible(uint32_t aWidth, uint32_t aHeight, double aScale,
                         double aMinimumSpacing)
{
  return aWidth > 0 && aHeight > 0 &&
         std::min(aWidth, aHeight) * aScale >= aMinimumSpacing;
}
