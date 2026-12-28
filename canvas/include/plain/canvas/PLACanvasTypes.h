// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.
//
// Types exchanged between the canvas view and the drawing library behind it.
// Plain C, so that C++, Objective-C, Swift and others can share them.

#ifndef PLAIN_CANVAS_PLACANVASTYPES_H
#define PLAIN_CANVAS_PLACANVASTYPES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// In pixels, from the top left. Empty if width or height is 0.
typedef struct PLACanvasRect {
  uint32_t x;
  uint32_t y;
  uint32_t width;
  uint32_t height;
} PLACanvasRect;

/// A borrowed image: 8-bit R, G, B, A in this byte order, straight (not
/// premultiplied) alpha, rows top to bottom.
typedef struct PLACanvasImage {
  const uint8_t *pixels;
  uint32_t width;
  uint32_t height;
  size_t stride;         ///< Bytes from one row to the next
  PLACanvasRect changed; ///< What changed since the image was last handed over
} PLACanvasImage;

/// One sample of a stroke or a hovering pencil.
typedef struct PLACanvasPoint {
  float x, y;     ///< Canvas coordinates in pixels. May lie outside the canvas
  float pressure; ///< 0 to 1. 1 if the device has no pressure
  float altitude; ///< Radians. pi/2 is perpendicular to the screen
  float azimuth;  ///< Radians, clockwise from the x axis of the canvas
  double time;    ///< Seconds on a monotonic clock
} PLACanvasPoint;

#ifdef __cplusplus
}
#endif

#endif // PLAIN_CANVAS_PLACANVASTYPES_H
