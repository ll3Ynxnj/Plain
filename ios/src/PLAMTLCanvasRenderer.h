// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>

#include "plain/canvas/PLACanvasTypes.h"
#include "plain/canvas/PLACVSTransform.hpp"

NS_ASSUME_NONNULL_BEGIN

/// Keeps the image in a texture and draws it into a Metal layer.
@interface PLAMTLCanvasRenderer : NSObject

/// nil if Metal is not available.
- (nullable instancetype)initWithLayer:(CAMetalLayer *)layer;

/// Uploads the changed part of the image (all of it if reload is YES or its
/// size is new) and draws. image: NULL to draw the background only.
/// Returns NO if the frame could not be shown and should be drawn again.
- (BOOL)drawImage:(nullable const PLACanvasImage *)image
           reload:(BOOL)reload
        transform:(const PLACVSTransform &)transform
         viewSize:(CGSize)viewSize
       background:(MTLClearColor)background;

@end

NS_ASSUME_NONNULL_END
