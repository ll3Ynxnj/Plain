// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#import "plain/ios/PLAIOSCanvasView.h"

#import "PLAMTLCanvasRenderer.h"

#include <algorithm>
#include <memory>

#include "plain/canvas/PLACVSGrid.hpp"
#include "plain/canvas/PLACVSTouchTracker.hpp"
#include "plain/canvas/PLACVSTransform.hpp"

@interface PLAIOSCanvasView () <UIPencilInteractionDelegate>
- (void)strokeDidBegin:(PLACVSTool)tool
                points:(const std::vector<PLACanvasPoint> &)points;
- (void)strokeDidMove:(const std::vector<PLACanvasPoint> &)points;
- (void)strokeDidEnd;
- (void)strokeDidCancel;
- (void)fingersDidChangeTransform;
- (void)fingersDidTap:(int)numberOfFingers;
- (void)displayLinkDidFire;
@end

namespace {

constexpr double kFitMargin = 24;
constexpr CGFloat kMinimumGridSpacing = 8;

// Seen on both light and dark pixels
UIColor *DefaultPixelGridColor()
{
  return [UIColor colorWithWhite:0.5 alpha:0.5];
}

UIColor *DefaultTileGridColor()
{
  return [UIColor colorWithRed:0 green:0.48 blue:1 alpha:0.9];
}

class Listener final : public PLACVSTouchListener
{
  __weak PLAIOSCanvasView *_view;

public:
  explicit Listener(PLAIOSCanvasView *aView) : _view(aView) {}

  void OnStrokeBegin(PLACVSTool aTool,
                     const std::vector<PLACanvasPoint> &aPoints) override
  { [_view strokeDidBegin:aTool points:aPoints]; }
  void OnStrokeMove(const std::vector<PLACanvasPoint> &aPoints) override
  { [_view strokeDidMove:aPoints]; }
  void OnStrokeEnd() override { [_view strokeDidEnd]; }
  void OnStrokeCancel() override { [_view strokeDidCancel]; }
  void OnTransformChange() override { [_view fingersDidChangeTransform]; }
  void OnTap(int aNumberOfFingers) override
  { [_view fingersDidTap:aNumberOfFingers]; }
};

PLACVSVec2 ToVec2(CGPoint aPoint) { return {aPoint.x, aPoint.y}; }

PLACVSTouchTracker::TouchId ToId(UITouch *aTouch)
{
  return reinterpret_cast<PLACVSTouchTracker::TouchId>((__bridge void *)aTouch);
}

PLACVSSample ToSample(UITouch *aTouch, UIView *aView)
{
  PLACVSSample sample;
  sample.time = aTouch.timestamp;
  if (aTouch.type == UITouchTypePencil) {
    sample.position = ToVec2([aTouch preciseLocationInView:aView]);
    if (aTouch.maximumPossibleForce > 0) {
      sample.pressure = aTouch.force / aTouch.maximumPossibleForce;
    }
    sample.altitude = aTouch.altitudeAngle;
    sample.azimuth = [aTouch azimuthAngleInView:aView];
  } else {
    sample.position = ToVec2([aTouch locationInView:aView]);
  }
  return sample;
}

std::vector<PLACVSSample> ToSamples(UITouch *aTouch, UIEvent *aEvent,
                                    UIView *aView)
{
  std::vector<PLACVSSample> samples;
  NSArray<UITouch *> *touches = [aEvent coalescedTouchesForTouch:aTouch];
  for (UITouch *touch in touches) { samples.push_back(ToSample(touch, aView)); }
  if (samples.empty()) { samples.push_back(ToSample(aTouch, aView)); }
  return samples;
}

} // namespace

/// CADisplayLink keeps its target alive, so the view must not be the target.
@interface PLAIOSDisplayLinkTarget : NSObject
@property(nonatomic, weak) PLAIOSCanvasView *view;
@end

@implementation PLAIOSDisplayLinkTarget
- (void)fire:(CADisplayLink *)link
{
  PLAIOSCanvasView *view = self.view;
  if (view) {
    [view displayLinkDidFire];
  } else {
    [link invalidate];
  }
}
@end

@implementation PLAIOSCanvasView {
  PLACVSTransform _transform;
  std::unique_ptr<Listener> _listener;
  std::unique_ptr<PLACVSTouchTracker> _tracker;
  PLAMTLCanvasRenderer *_renderer;
  CADisplayLink *_displayLink;
  CGSize _canvasSize;
  CGSize _lastViewSize;
  BOOL _needsRedraw;
  BOOL _needsReload;
  UIColor *_pixelGridColor;
  UIColor *_tileGridColor;
  BOOL _isFitted; // Keep the whole canvas in view, until the user navigates
}

+ (Class)layerClass { return [CAMetalLayer class]; }

- (instancetype)initWithFrame:(CGRect)frame
{
  self = [super initWithFrame:frame];
  if (self) { [self setUp]; }
  return self;
}

- (instancetype)initWithCoder:(NSCoder *)coder
{
  self = [super initWithCoder:coder];
  if (self) { [self setUp]; }
  return self;
}

- (void)setUp
{
  _listener = std::make_unique<Listener>(self);
  _tracker = std::make_unique<PLACVSTouchTracker>(_transform, *_listener);
  _isFitted = YES;
  _needsRedraw = YES;
  _pixelGridColor = DefaultPixelGridColor();
  _tileGridColor = DefaultTileGridColor();
  _minimumGridSpacing = kMinimumGridSpacing;
  self.multipleTouchEnabled = YES;
  self.opaque = YES;
  if (!self.backgroundColor) {
    self.backgroundColor = UIColor.secondarySystemBackgroundColor;
  }
  _renderer = [[PLAMTLCanvasRenderer alloc]
    initWithLayer:(CAMetalLayer *)self.layer];

  [self addGestureRecognizer:[[UIHoverGestureRecognizer alloc]
    initWithTarget:self action:@selector(hoverDidChange:)]];
  UIPencilInteraction *interaction = [UIPencilInteraction new];
  interaction.delegate = self;
  [self addInteraction:interaction];
  [self registerForTraitChanges:@[UITraitUserInterfaceStyle.class]
                     withAction:@selector(setNeedsRedraw)];
}

- (void)dealloc { [_displayLink invalidate]; }

#pragma mark - Properties

- (BOOL)drawsWithFingers { return _tracker->GetDrawsWithFingers(); }
- (void)setDrawsWithFingers:(BOOL)value { _tracker->SetDrawsWithFingers(value); }
- (BOOL)rotatesWithFingers { return _tracker->GetRotates(); }
- (void)setRotatesWithFingers:(BOOL)value { _tracker->SetRotates(value); }
- (CGFloat)canvasScale { return _transform.GetScale(); }
- (CGFloat)canvasRotation { return _transform.GetRotation(); }

- (void)setShowsPixelGrid:(BOOL)value
{
  _showsPixelGrid = value;
  [self setNeedsRedraw];
}

- (void)setShowsTileGrid:(BOOL)value
{
  _showsTileGrid = value;
  [self setNeedsRedraw];
}

- (void)setTileWidth:(NSInteger)value
{
  _tileWidth = value;
  [self setNeedsRedraw];
}

- (void)setTileHeight:(NSInteger)value
{
  _tileHeight = value;
  [self setNeedsRedraw];
}

- (UIColor *)pixelGridColor { return _pixelGridColor; }
- (void)setPixelGridColor:(UIColor *)color
{
  _pixelGridColor = color ?: DefaultPixelGridColor();
  [self setNeedsRedraw];
}

- (UIColor *)tileGridColor { return _tileGridColor; }
- (void)setTileGridColor:(UIColor *)color
{
  _tileGridColor = color ?: DefaultTileGridColor();
  [self setNeedsRedraw];
}

- (void)setMinimumGridSpacing:(CGFloat)value
{
  _minimumGridSpacing = value;
  [self setNeedsRedraw];
}

- (void)setBackgroundColor:(UIColor *)color
{
  [super setBackgroundColor:color];
  [self setNeedsRedraw];
}

- (CGPoint)canvasPointFromViewPoint:(CGPoint)point
{
  const PLACVSVec2 p = _transform.ToCanvas(ToVec2(point));
  return CGPointMake(p.x, p.y);
}

- (CGPoint)viewPointFromCanvasPoint:(CGPoint)point
{
  const PLACVSVec2 p = _transform.ToView(ToVec2(point));
  return CGPointMake(p.x, p.y);
}

#pragma mark - Drawing

- (void)setNeedsRedraw
{
  _needsRedraw = YES;
  _displayLink.paused = NO;
}

- (void)reloadImage
{
  _needsReload = YES;
  [self setNeedsRedraw];
}

- (void)fitCanvas
{
  _isFitted = YES;
  [self applyFit];
  [self setNeedsRedraw];
}

- (void)applyFit
{
  const CGSize size = self.bounds.size;
  if (_canvasSize.width <= 0 || size.width <= 0 || size.height <= 0) { return; }
  _transform.Fit({_canvasSize.width, _canvasSize.height},
                 {size.width, size.height}, kFitMargin);
  if ([self.delegate respondsToSelector:
        @selector(canvasViewDidChangeTransform:)]) {
    [self.delegate canvasViewDidChangeTransform:self];
  }
}

- (void)didMoveToWindow
{
  [super didMoveToWindow];
  [_displayLink invalidate];
  _displayLink = nil;
  if (!self.window) {
    _tracker->Reset();
    return;
  }
  PLAIOSDisplayLinkTarget *target = [PLAIOSDisplayLinkTarget new];
  target.view = self;
  _displayLink = [CADisplayLink displayLinkWithTarget:target
                                             selector:@selector(fire:)];
  [_displayLink addToRunLoop:NSRunLoop.mainRunLoop
                     forMode:NSRunLoopCommonModes];
  [self setNeedsLayout];
  [self setNeedsRedraw];
}

- (void)layoutSubviews
{
  [super layoutSubviews];
  const CGSize size = self.bounds.size;
  const CGFloat scale = self.window ? self.window.screen.nativeScale
                                    : self.traitCollection.displayScale;
  CAMetalLayer *layer = (CAMetalLayer *)self.layer;
  layer.contentsScale = scale;
  layer.drawableSize = CGSizeMake(size.width * scale, size.height * scale);
  if (!CGSizeEqualToSize(size, _lastViewSize)) {
    if (_isFitted) {
      [self applyFit];
    } else {
      // Keep what was in the middle there
      _transform.Pan({(size.width - _lastViewSize.width) / 2,
                      (size.height - _lastViewSize.height) / 2});
    }
    _lastViewSize = size;
  }
  [self setNeedsRedraw];
}

- (simd_float4)resolveColor:(UIColor *)color
{
  CGFloat red = 0, green = 0, blue = 0, alpha = 0;
  [[color resolvedColorWithTraitCollection:self.traitCollection]
    getRed:&red green:&green blue:&blue alpha:&alpha];
  return simd_make_float4(red, green, blue, alpha);
}

/// A grid that is not shown if it is off or its lines are too close.
- (PLAMTLGrid)gridIfShown:(BOOL)isShown
                    width:(NSInteger)width
                   height:(NSInteger)height
                    color:(UIColor *)color
{
  PLAMTLGrid grid;
  // Lines farther apart than the largest image are all the same
  const auto clamp = [](NSInteger value) {
    return static_cast<uint32_t>(std::clamp<NSInteger>(value, 0, 1 << 20));
  };
  if (isShown && PLACVSIsGridVisible(clamp(width), clamp(height),
                                     _transform.GetScale(),
                                     _minimumGridSpacing)) {
    grid.width = clamp(width);
    grid.height = clamp(height);
    grid.color = [self resolveColor:color];
  }
  return grid;
}

- (void)displayLinkDidFire
{
  if (!_needsRedraw) {
    _displayLink.paused = YES;
    return;
  }
  const CGSize size = self.bounds.size;
  if (!_renderer || size.width <= 0 || size.height <= 0) { return; }

  PLACanvasImage image = {};
  const BOOL hasImage = [self.dataSource canvasView:self getImage:&image];
  if (hasImage &&
      (image.width != _canvasSize.width || image.height != _canvasSize.height)) {
    _canvasSize = CGSizeMake(image.width, image.height);
    _isFitted = YES;
    [self applyFit];
  }

  const simd_float4 background = [self resolveColor:self.backgroundColor];
  const PLAMTLGrid pixelGrid = [self gridIfShown:_showsPixelGrid
                                           width:1
                                          height:1
                                           color:_pixelGridColor];
  const PLAMTLGrid tileGrid = [self gridIfShown:_showsTileGrid
                                          width:_tileWidth
                                         height:_tileHeight
                                          color:_tileGridColor];
  const BOOL isDrawn = [_renderer drawImage:hasImage ? &image : nullptr
                                     reload:_needsReload
                                  transform:_transform
                                   viewSize:size
                                  pixelGrid:pixelGrid
                                   tileGrid:tileGrid
                                 background:MTLClearColorMake(background.x,
                                                              background.y,
                                                              background.z, 1)];
  if (isDrawn) {
    _needsRedraw = NO;
    if (hasImage) { _needsReload = NO; }
  } else {
    _needsReload = YES;
  }
}

#pragma mark - Touches

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
  for (UITouch *touch in touches) {
    _tracker->Begin(ToId(touch),
                    touch.type == UITouchTypePencil ? PLACVSTool::Pencil
                                                    : PLACVSTool::Finger,
                    ToSamples(touch, event, self));
  }
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
  for (UITouch *touch in touches) {
    _tracker->Move(ToId(touch), ToSamples(touch, event, self));
  }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
  for (UITouch *touch in touches) {
    _tracker->End(ToId(touch), ToSamples(touch, event, self));
  }
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event
{
  for (UITouch *touch in touches) { _tracker->Cancel(ToId(touch)); }
}

- (void)strokeDidBegin:(PLACVSTool)tool
                points:(const std::vector<PLACanvasPoint> &)points
{
  if ([self.delegate respondsToSelector:
        @selector(canvasView:didBeginStrokeWithTool:points:count:)]) {
    [self.delegate canvasView:self
       didBeginStrokeWithTool:tool == PLACVSTool::Pencil
                                ? PLAIOSCanvasToolPencil
                                : PLAIOSCanvasToolFinger
                       points:points.data()
                        count:static_cast<NSInteger>(points.size())];
  }
  [self setNeedsRedraw];
}

- (void)strokeDidMove:(const std::vector<PLACanvasPoint> &)points
{
  if ([self.delegate respondsToSelector:
        @selector(canvasView:didMoveStrokeWithPoints:count:)]) {
    [self.delegate canvasView:self
      didMoveStrokeWithPoints:points.data()
                        count:static_cast<NSInteger>(points.size())];
  }
  [self setNeedsRedraw];
}

- (void)strokeDidEnd
{
  if ([self.delegate respondsToSelector:@selector(canvasViewDidEndStroke:)]) {
    [self.delegate canvasViewDidEndStroke:self];
  }
  [self setNeedsRedraw];
}

- (void)strokeDidCancel
{
  if ([self.delegate respondsToSelector:
        @selector(canvasViewDidCancelStroke:)]) {
    [self.delegate canvasViewDidCancelStroke:self];
  }
  [self setNeedsRedraw];
}

- (void)fingersDidChangeTransform
{
  _isFitted = NO;
  if ([self.delegate respondsToSelector:
        @selector(canvasViewDidChangeTransform:)]) {
    [self.delegate canvasViewDidChangeTransform:self];
  }
  [self setNeedsRedraw];
}

- (void)fingersDidTap:(int)numberOfFingers
{
  if ([self.delegate respondsToSelector:
        @selector(canvasView:didTapWithFingers:)]) {
    [self.delegate canvasView:self didTapWithFingers:numberOfFingers];
  }
}

#pragma mark - Pencil

- (void)hoverDidChange:(UIHoverGestureRecognizer *)recognizer
{
  if (recognizer.state == UIGestureRecognizerStateBegan ||
      recognizer.state == UIGestureRecognizerStateChanged) {
    if (![self.delegate respondsToSelector:
           @selector(canvasView:didHoverAtPoint:height:)]) { return; }
    PLACVSSample sample;
    sample.position = ToVec2([recognizer locationInView:self]);
    sample.pressure = 0;
    sample.altitude = recognizer.altitudeAngle;
    sample.azimuth = [recognizer azimuthAngleInView:self];
    sample.time = CACurrentMediaTime();
    [self.delegate canvasView:self
              didHoverAtPoint:_tracker->ToCanvasPoint(sample)
                       height:recognizer.zOffset];
  } else if ([self.delegate respondsToSelector:
               @selector(canvasViewDidEndHover:)]) {
    [self.delegate canvasViewDidEndHover:self];
  }
}

- (void)pencilInteractionDidTap:(UIPencilInteraction *)__unused interaction
{
  if ([self.delegate respondsToSelector:
        @selector(canvasViewDidDoubleTapPencil:)]) {
    [self.delegate canvasViewDidDoubleTapPencil:self];
  }
}

- (void)pencilInteraction:(UIPencilInteraction *)__unused interaction
         didReceiveSqueeze:(UIPencilInteractionSqueeze *)squeeze
  API_AVAILABLE(ios(17.5))
{
  if (squeeze.phase == UIPencilInteractionPhaseEnded &&
      [self.delegate respondsToSelector:
        @selector(canvasViewDidSqueezePencil:)]) {
    [self.delegate canvasViewDidSqueezePencil:self];
  }
}

@end
