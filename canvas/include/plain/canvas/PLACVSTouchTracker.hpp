// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_CANVAS_PLACVSTOUCHTRACKER_HPP
#define PLAIN_CANVAS_PLACVSTOUCHTRACKER_HPP

#include <cstdint>
#include <optional>
#include <vector>

#include "plain/canvas/PLACanvasTypes.h"
#include "plain/canvas/PLACVSTransform.hpp"

enum class PLACVSTool { Finger, Pencil };

/// A sample as the OS reports it, in view coordinates.
struct PLACVSSample
{
  PLACVSVec2 position;
  double pressure = 1;
  double altitude = 1.5707963267948966;
  double azimuth = 0; // Clockwise from the x axis of the view
  double time = 0;
};

/// What the tracker makes of the touches. Points are in canvas coordinates and
/// valid during the call only.
class PLACVSTouchListener
{
public:
  virtual ~PLACVSTouchListener() = default;
  virtual void OnStrokeBegin(PLACVSTool aTool,
                             const std::vector<PLACanvasPoint> &aPoints) = 0;
  virtual void OnStrokeMove(const std::vector<PLACanvasPoint> &aPoints) = 0;
  virtual void OnStrokeEnd() = 0;
  virtual void OnStrokeCancel() = 0;
  virtual void OnTransformChange() = 0;
  virtual void OnTap(int aNumberOfFingers) = 0;
};

/// Turns raw touches into strokes, navigation (pan, pinch, rotation) and taps.
///
/// - A pencil always draws. While it touches, fingers are ignored, and those
///   already down stay ignored until they lift (a resting palm).
/// - One finger pans, or draws if SetDrawsWithFingers(true).
/// - Two fingers pan, zoom and rotate. A second finger cancels the stroke of
///   the first.
/// - A short touch of two or more fingers that does not move is a tap.
class PLACVSTouchTracker
{
public:
  using TouchId = std::uintptr_t;

private:
  struct Touch
  {
    TouchId id;
    PLACVSVec2 start;
    PLACVSVec2 position;
  };

  PLACVSTransform &_transform;
  PLACVSTouchListener &_listener;

  bool _drawsWithFingers = false;
  bool _rotates = true;

  std::optional<TouchId> _strokeId;
  PLACVSTool _strokeTool = PLACVSTool::Finger;
  std::vector<Touch> _fingers;    // Fingers in use, in the order they came down
  std::vector<TouchId> _ignored;  // Fingers to ignore until they lift

  bool _isTap = false;            // The fingers down may still become a tap
  bool _isMoving = false;         // Past the slop: fingers navigate
  double _tapStart = 0;
  int _tapFingers = 0;

public:
  PLACVSTouchTracker(PLACVSTransform &aTransform,
                     PLACVSTouchListener &aListener);

  void SetDrawsWithFingers(bool aValue);
  bool GetDrawsWithFingers() const { return _drawsWithFingers; }
  void SetRotates(bool aValue) { _rotates = aValue; }
  bool GetRotates() const { return _rotates; }

  /// aSamples: oldest first, never empty (coalesced samples come together).
  void Begin(TouchId aId, PLACVSTool aTool,
             const std::vector<PLACVSSample> &aSamples);
  void Move(TouchId aId, const std::vector<PLACVSSample> &aSamples);
  void End(TouchId aId, const std::vector<PLACVSSample> &aSamples);
  /// The OS took the touch away, for example because it looks like a palm.
  void Cancel(TouchId aId);
  /// Cancels the stroke and forgets all touches.
  void Reset();

  bool IsStroking() const { return _strokeId.has_value(); }
  PLACanvasPoint ToCanvasPoint(const PLACVSSample &aSample) const;

private:
  std::vector<PLACanvasPoint> ToCanvasPoints(
    const std::vector<PLACVSSample> &aSamples) const;
  void CancelStroke();
  void IgnoreFingers();
  bool RemoveIgnored(TouchId aId);
  void MoveFinger(TouchId aId, PLACVSVec2 aPosition);
};

#endif // PLAIN_CANVAS_PLACVSTOUCHTRACKER_HPP
