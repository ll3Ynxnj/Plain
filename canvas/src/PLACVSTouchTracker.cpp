// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include "plain/canvas/PLACVSTouchTracker.hpp"

#include <algorithm>
#include <cmath>

namespace {
  constexpr double kTapDuration = 0.3; // Seconds from first down to last up
  constexpr double kSlop = 10;         // Points a finger may drift in a tap
}

PLACVSTouchTracker::PLACVSTouchTracker(PLACVSTransform &aTransform,
                                       PLACVSTouchListener &aListener)
: _transform(aTransform), _listener(aListener)
{}

void PLACVSTouchTracker::SetDrawsWithFingers(bool aValue)
{
  if (_drawsWithFingers == aValue) { return; }
  _drawsWithFingers = aValue;
  // Fingers already down keep the meaning they had until they lift
  if (_strokeId && _strokeTool == PLACVSTool::Finger) { CancelStroke(); }
  IgnoreFingers();
}

void PLACVSTouchTracker::Begin(TouchId aId, PLACVSTool aTool,
                               const std::vector<PLACVSSample> &aSamples)
{
  if (aSamples.empty()) { return; }

  if (aTool == PLACVSTool::Pencil) {
    if (_strokeId && _strokeTool == PLACVSTool::Pencil) { return; }
    CancelStroke();
    IgnoreFingers();
    _strokeId = aId;
    _strokeTool = aTool;
    _listener.OnStrokeBegin(aTool, ToCanvasPoints(aSamples));
    return;
  }

  if (_strokeId && _strokeTool == PLACVSTool::Pencil) {
    _ignored.push_back(aId);
    return;
  }

  const PLACVSSample &first = aSamples.front();
  if (_fingers.empty()) {
    _isTap = true;
    _isMoving = false;
    _tapStart = first.time;
    _tapFingers = 0;
  }
  _fingers.push_back({aId, first.position, aSamples.back().position});
  _tapFingers = std::max(_tapFingers, static_cast<int>(_fingers.size()));

  if (_fingers.size() > 1) {
    CancelStroke();
  } else if (_drawsWithFingers) {
    _strokeId = aId;
    _strokeTool = aTool;
    _listener.OnStrokeBegin(aTool, ToCanvasPoints(aSamples));
  }
}

void PLACVSTouchTracker::Move(TouchId aId,
                              const std::vector<PLACVSSample> &aSamples)
{
  if (aSamples.empty()) { return; }
  const bool isStroke = _strokeId == aId;
  if (isStroke) { _listener.OnStrokeMove(ToCanvasPoints(aSamples)); }
  if (!isStroke || _strokeTool == PLACVSTool::Finger) {
    MoveFinger(aId, aSamples.back().position);
  }
}

void PLACVSTouchTracker::End(TouchId aId,
                             const std::vector<PLACVSSample> &aSamples)
{
  if (RemoveIgnored(aId)) { return; }
  Move(aId, aSamples);

  if (_strokeId == aId) {
    _strokeId.reset();
    _listener.OnStrokeEnd();
    if (_strokeTool == PLACVSTool::Pencil) { return; }
  }

  const auto it = std::find_if(_fingers.begin(), _fingers.end(),
                               [aId](const Touch &t) { return t.id == aId; });
  if (it == _fingers.end()) { return; }
  _fingers.erase(it);

  if (_fingers.empty() && _isTap && _tapFingers > 1 && !aSamples.empty() &&
      aSamples.back().time - _tapStart <= kTapDuration) {
    _listener.OnTap(_tapFingers);
  }
}

void PLACVSTouchTracker::Cancel(TouchId aId)
{
  if (RemoveIgnored(aId)) { return; }
  if (_strokeId == aId) { CancelStroke(); }
  std::erase_if(_fingers, [aId](const Touch &t) { return t.id == aId; });
  _isTap = false;
}

void PLACVSTouchTracker::Reset()
{
  CancelStroke();
  _fingers.clear();
  _ignored.clear();
  _isTap = false;
}

PLACanvasPoint PLACVSTouchTracker::ToCanvasPoint(
  const PLACVSSample &aSample) const
{
  const PLACVSVec2 p = _transform.ToCanvas(aSample.position);
  return {
    static_cast<float>(p.x),
    static_cast<float>(p.y),
    static_cast<float>(std::clamp(aSample.pressure, 0.0, 1.0)),
    static_cast<float>(aSample.altitude),
    static_cast<float>(std::remainder(
      aSample.azimuth - _transform.GetRotation(), 2 * 3.14159265358979323846)),
    aSample.time,
  };
}

std::vector<PLACanvasPoint> PLACVSTouchTracker::ToCanvasPoints(
  const std::vector<PLACVSSample> &aSamples) const
{
  std::vector<PLACanvasPoint> points;
  points.reserve(aSamples.size());
  for (const PLACVSSample &sample : aSamples) {
    points.push_back(ToCanvasPoint(sample));
  }
  return points;
}

void PLACVSTouchTracker::CancelStroke()
{
  if (!_strokeId) { return; }
  _strokeId.reset();
  _listener.OnStrokeCancel();
}

void PLACVSTouchTracker::IgnoreFingers()
{
  for (const Touch &touch : _fingers) { _ignored.push_back(touch.id); }
  _fingers.clear();
  _isTap = false;
}

bool PLACVSTouchTracker::RemoveIgnored(TouchId aId)
{
  return std::erase(_ignored, aId) > 0;
}

void PLACVSTouchTracker::MoveFinger(TouchId aId, PLACVSVec2 aPosition)
{
  const auto it = std::find_if(_fingers.begin(), _fingers.end(),
                               [aId](const Touch &t) { return t.id == aId; });
  if (it == _fingers.end()) { return; }

  if (!_isMoving) {
    if (std::hypot(aPosition.x - it->start.x, aPosition.y - it->start.y) <=
        kSlop) {
      // Not moving yet. Follow the finger so that navigation starts smoothly
      it->position = aPosition;
      return;
    }
    _isMoving = true;
    _isTap = false;
  }

  const PLACVSVec2 from = it->position;
  it->position = aPosition;
  if (_strokeId) { return; }

  if (_fingers.size() == 1) {
    // One finger left from a pinch keeps panning, but not in finger drawing,
    // where one finger means a stroke
    if (_drawsWithFingers) { return; }
    _transform.Pan({aPosition.x - from.x, aPosition.y - from.y});
  } else {
    // The first two fingers navigate, the others rest
    const auto index = it - _fingers.begin();
    if (index > 1) { return; }
    const PLACVSVec2 other = _fingers[1 - index].position;
    _transform.Pinch(from, other, aPosition, other, _rotates);
  }
  _listener.OnTransformChange();
}
