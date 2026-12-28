// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_CANVAS_PLACVSGRID_HPP
#define PLAIN_CANVAS_PLACVSGRID_HPP

#include <cstdint>

#include "plain/canvas/PLACVSTransform.hpp"

/// Maps the pixels of the screen to canvas coordinates for drawing grids.
///
/// Positions are relative to the canvas pixel in the middle of the view (the
/// base), so that they stay small and exact enough in the single precision of
/// a shader, however large the canvas and the scale are.
struct PLACVSGridLayout
{
  int64_t baseX = 0;   // Top left of the base pixel, in canvas coordinates
  int64_t baseY = 0;
  PLACVSVec2 center;   // Middle of the view, relative to the base
  PLACVSVec2 stepX;    // One screen pixel to the right, in canvas coordinates
  PLACVSVec2 stepY;    // One screen pixel down
  double pixelSize = 0;   // Size of a screen pixel, in canvas coordinates
  bool isAligned = false; // Grid lines run along the pixels of the screen

  /// aScreenScale: screen pixels for each view point.
  static PLACVSGridLayout Make(const PLACVSTransform &aTransform,
                               PLACVSVec2 aViewSize, double aScreenScale);

  /// How far the base is from the grid line before it, 0 to aSpacing - 1.
  static uint32_t GetPhase(int64_t aBase, uint32_t aSpacing);
};

/// Whether the lines of a grid of aWidth x aHeight canvas pixels are at least
/// aMinimumSpacing view points apart.
bool PLACVSIsGridVisible(uint32_t aWidth, uint32_t aHeight, double aScale,
                         double aMinimumSpacing);

#endif // PLAIN_CANVAS_PLACVSGRID_HPP
