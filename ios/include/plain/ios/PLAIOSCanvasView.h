// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#ifndef PLAIN_IOS_PLAIOSCANVASVIEW_H
#define PLAIN_IOS_PLAIOSCANVASVIEW_H

#import <UIKit/UIKit.h>

#include "plain/canvas/PLACanvasTypes.h"

NS_ASSUME_NONNULL_BEGIN

@class PLAIOSCanvasView;

typedef NS_ENUM(NSInteger, PLAIOSCanvasTool) {
  PLAIOSCanvasToolFinger,
  PLAIOSCanvasToolPencil,
};

@protocol PLAIOSCanvasViewDataSource <NSObject>

/// Hands over the image to show. Called at most once for each frame drawn, so
/// this is the place to composite. The view reads image->pixels before the
/// frame is submitted and does not keep the pointer, so it only has to stay
/// valid until the main thread returns to its run loop.
/// Return NO if there is nothing to show.
- (BOOL)canvasView:(PLAIOSCanvasView *)canvasView
          getImage:(PLACanvasImage *)image
  NS_SWIFT_NAME(canvasView(_:getImage:));

@end

/// Points are in canvas coordinates and valid during the call only.
@protocol PLAIOSCanvasViewDelegate <NSObject>
@optional

- (void)canvasView:(PLAIOSCanvasView *)canvasView
    didBeginStrokeWithTool:(PLAIOSCanvasTool)tool
                    points:(const PLACanvasPoint *)points
                     count:(NSInteger)count;
- (void)canvasView:(PLAIOSCanvasView *)canvasView
    didMoveStrokeWithPoints:(const PLACanvasPoint *)points
                      count:(NSInteger)count;
- (void)canvasViewDidEndStroke:(PLAIOSCanvasView *)canvasView;
/// The stroke was a mistake (a palm, or the start of a pinch): undo it.
- (void)canvasViewDidCancelStroke:(PLAIOSCanvasView *)canvasView;

/// A short touch of two or more fingers.
- (void)canvasView:(PLAIOSCanvasView *)canvasView
    didTapWithFingers:(NSInteger)numberOfFingers;
/// The scale, rotation or position of the canvas changed.
- (void)canvasViewDidChangeTransform:(PLAIOSCanvasView *)canvasView;

/// height: distance from the screen, 0 to 1.
- (void)canvasView:(PLAIOSCanvasView *)canvasView
      didHoverAtPoint:(PLACanvasPoint)point
               height:(CGFloat)height;
- (void)canvasViewDidEndHover:(PLAIOSCanvasView *)canvasView;
- (void)canvasViewDidDoubleTapPencil:(PLAIOSCanvasView *)canvasView;
/// iOS 17.5 and later, on pencils that can be squeezed.
- (void)canvasViewDidSqueezePencil:(PLAIOSCanvasView *)canvasView;

@end

/// Shows an RGBA image with Metal, enlarged with nearest neighbor, and turns
/// touches and Apple Pencil into strokes and navigation. Main thread only.
///
/// The area around the canvas shows backgroundColor.
@interface PLAIOSCanvasView : UIView

@property(nonatomic, weak, nullable) id<PLAIOSCanvasViewDataSource> dataSource;
@property(nonatomic, weak, nullable) id<PLAIOSCanvasViewDelegate> delegate;

/// NO by default: only a pencil draws and one finger pans.
@property(nonatomic) BOOL drawsWithFingers;
/// YES by default: two fingers also rotate the canvas.
@property(nonatomic) BOOL rotatesWithFingers;

/// A line around every canvas pixel. NO by default.
@property(nonatomic) BOOL showsPixelGrid;
/// A line around every tile of tileWidth x tileHeight canvas pixels, from the
/// top left of the canvas. Drawn over the pixel grid. NO by default.
@property(nonatomic) BOOL showsTileGrid;
/// In canvas pixels. 0 by default, which shows no tile grid.
@property(nonatomic) NSInteger tileWidth;
@property(nonatomic) NSInteger tileHeight;
/// The alpha of the color is the opacity of the lines, which are one pixel of
/// the screen wide at any scale. Setting nil restores the default.
@property(nonatomic, null_resettable) UIColor *pixelGridColor;
@property(nonatomic, null_resettable) UIColor *tileGridColor;
/// A grid is hidden while its lines are closer than this many view points.
/// 8 by default.
@property(nonatomic) CGFloat minimumGridSpacing;

/// View points for each canvas pixel.
@property(nonatomic, readonly) CGFloat canvasScale;
/// Radians, clockwise.
@property(nonatomic, readonly) CGFloat canvasRotation;

/// Draws a new frame soon. Call it when the image changed other than in the
/// stroke callbacks, which do it on their own.
- (void)setNeedsRedraw;
/// Uploads the whole image with the next frame, whatever its changed rectangle.
- (void)reloadImage;
/// Shows the whole canvas, upright. The view does so on its own until the user
/// first navigates.
- (void)fitCanvas;

- (CGPoint)canvasPointFromViewPoint:(CGPoint)point;
- (CGPoint)viewPointFromCanvasPoint:(CGPoint)point;

@end

NS_ASSUME_NONNULL_END

#endif // PLAIN_IOS_PLAIOSCANVASVIEW_H
