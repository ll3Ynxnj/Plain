// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_CANVAS_PLACVSTRANSFORM_HPP
#define PLAIN_CANVAS_PLACVSTRANSFORM_HPP

struct PLACVSVec2
{
  double x = 0;
  double y = 0;
};

/// Maps canvas coordinates (pixels of the image) to view coordinates (points):
/// scale, then rotate, then translate. Both have the y axis pointing down.
class PLACVSTransform
{
  double _scale = 1;
  double _rotation = 0; // Radians, clockwise on the screen
  PLACVSVec2 _translation;
  double _minScale = 0.1;
  double _maxScale = 200;

public:
  double GetScale() const { return _scale; }
  double GetRotation() const { return _rotation; }
  PLACVSVec2 GetTranslation() const { return _translation; }

  void SetScaleLimits(double aMin, double aMax);
  void Set(double aScale, double aRotation, PLACVSVec2 aTranslation);

  /// Shows the whole canvas, upright and centered, with a margin around it.
  void Fit(PLACVSVec2 aCanvasSize, PLACVSVec2 aViewSize, double aMargin);

  void Pan(PLACVSVec2 aDelta);

  /// Follows two fingers moving from (aFromA, aFromB) to (aToA, aToB) in the
  /// view, keeping what was between them between them.
  void Pinch(PLACVSVec2 aFromA, PLACVSVec2 aFromB,
             PLACVSVec2 aToA, PLACVSVec2 aToB, bool aRotates);

  PLACVSVec2 ToView(PLACVSVec2 aCanvasPoint) const;
  PLACVSVec2 ToCanvas(PLACVSVec2 aViewPoint) const;
};

#endif // PLAIN_CANVAS_PLACVSTRANSFORM_HPP
