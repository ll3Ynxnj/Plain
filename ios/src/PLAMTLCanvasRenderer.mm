// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#import "PLAMTLCanvasRenderer.h"

#include <algorithm>
#include <cstring>

#include "plain/canvas/PLACVSGrid.hpp"

namespace {

constexpr uint32_t kMaxTextureSize = 16384;

struct Uniforms
{
  simd_float2 axisX;     // One canvas pixel to the right, in view points
  simd_float2 axisY;     // One canvas pixel down
  simd_float2 origin;    // Top left of the canvas
  simd_float2 viewSize;
  simd_float2 imageSize;
  float checkerSize;     // In drawable pixels
  float margin;          // Around the image, in canvas pixels
};

// Positions are relative to the base of PLACVSGridLayout
struct GridUniforms
{
  simd_float4 pixelColor;
  simd_float4 tileColor;
  simd_float2 middle;    // Middle of the drawable, in drawable pixels
  simd_float2 center;    // The same place on the canvas
  simd_float2 stepX;
  simd_float2 stepY;
  simd_float2 low;       // Top left of the canvas
  simd_float2 high;      // Bottom right
  simd_float2 pixelSpacing;
  simd_float2 tileSpacing;
  simd_float2 tilePhase;
  float pixelSize;
  int32_t isAligned;
};

// Compiled when the first view is made: a static library cannot carry a
// compiled Metal library along.
NSString *const kShaderSource = @R"(
#include <metal_stdlib>
using namespace metal;

struct Uniforms {
  float2 axisX, axisY, origin, viewSize, imageSize;
  float checkerSize, margin;
};
struct GridUniforms {
  float4 pixelColor, tileColor;
  float2 middle, center, stepX, stepY, low, high;
  float2 pixelSpacing, tileSpacing, tilePhase;
  float pixelSize;
  int isAligned;
};
struct Vertex {
  float4 position [[position]];
  float2 uv;
};

vertex Vertex canvasVertex(uint id [[vertex_id]],
                           constant Uniforms &u [[buffer(0)]]) {
  float2 uv = float2(id & 1, id >> 1);
  float2 pixel = uv * u.imageSize + (uv * 2 - 1) * u.margin;
  float2 p = (u.origin + u.axisX * pixel.x + u.axisY * pixel.y) / u.viewSize;
  Vertex out;
  out.position = float4(p.x * 2 - 1, 1 - p.y * 2, 0, 1);
  out.uv = uv;
  return out;
}

fragment float4 canvasFragment(Vertex in [[stage_in]],
                               constant Uniforms &u [[buffer(0)]],
                               texture2d<float> image [[texture(0)]]) {
  constexpr sampler nearest(filter::nearest, address::clamp_to_edge);
  float4 color = image.sample(nearest, in.uv);
  int2 cell = int2(floor(in.position.xy / u.checkerSize));
  float3 checker = ((cell.x + cell.y) & 1) ? float3(0.8) : float3(1);
  return float4(mix(checker, color.rgb, color.a), 1);
}

// How much of a screen pixel at p the lines cover, 0 to 1
float gridCoverage(float2 p, float2 spacing, float2 phase,
                   constant GridUniforms &g) {
  if (spacing.x <= 0) { return 0; }
  float2 line = round((p + phase) / spacing) * spacing - phase;
  float2 isInside = step(g.low, line) * step(line, g.high);
  float2 lines, extent;
  if (g.isAligned) {
    // Exactly the pixel the line runs through. The bias keeps lines that run
    // between two pixels, as they often do, clear of rounding errors.
    float2 from = p + g.pixelSize * (0.1303 - 0.5);
    float2 to = from + g.pixelSize;
    lines = float2(from < line && line <= to);
    extent = float2(from < g.high && g.low <= to);
  } else {
    lines = saturate(1 - abs(p - line) / g.pixelSize);
    extent = saturate(0.5 + (p - g.low) / g.pixelSize) *
             saturate(0.5 + (g.high - p) / g.pixelSize);
  }
  lines *= isInside * extent.yx;
  return max(lines.x, lines.y);
}

fragment float4 gridFragment(Vertex in [[stage_in]],
                             constant GridUniforms &g [[buffer(0)]]) {
  float2 offset = in.position.xy - g.middle;
  float2 p = g.center + g.stepX * offset.x + g.stepY * offset.y;
  float tile = gridCoverage(p, g.tileSpacing, g.tilePhase, g);
  float pixel = gridCoverage(p, g.pixelSpacing, float2(0), g) * (1 - tile);
  float tileAlpha = tile * g.tileColor.a;
  float pixelAlpha = pixel * g.pixelColor.a;
  return float4(g.tileColor.rgb * tileAlpha + g.pixelColor.rgb * pixelAlpha,
                tileAlpha + pixelAlpha);
}
)";

simd_float2 ToFloat2(PLACVSVec2 aValue)
{
  return simd_make_float2(static_cast<float>(aValue.x),
                          static_cast<float>(aValue.y));
}

GridUniforms MakeGridUniforms(const PLACVSGridLayout &aLayout,
                              const PLACanvasImage &aImage,
                              id<MTLTexture> aTarget,
                              const PLAMTLGrid &aPixelGrid,
                              const PLAMTLGrid &aTileGrid)
{
  const auto baseX = static_cast<double>(aLayout.baseX);
  const auto baseY = static_cast<double>(aLayout.baseY);
  GridUniforms uniforms = {};
  uniforms.pixelColor = aPixelGrid.color;
  uniforms.tileColor = aTileGrid.color;
  uniforms.middle = simd_make_float2(aTarget.width / 2.0f,
                                     aTarget.height / 2.0f);
  uniforms.center = ToFloat2(aLayout.center);
  uniforms.stepX = ToFloat2(aLayout.stepX);
  uniforms.stepY = ToFloat2(aLayout.stepY);
  uniforms.low = ToFloat2({-baseX, -baseY});
  uniforms.high = ToFloat2({aImage.width - baseX, aImage.height - baseY});
  uniforms.pixelSpacing = simd_make_float2(aPixelGrid.width, aPixelGrid.height);
  uniforms.tileSpacing = simd_make_float2(aTileGrid.width, aTileGrid.height);
  uniforms.tilePhase = simd_make_float2(
    PLACVSGridLayout::GetPhase(aLayout.baseX, aTileGrid.width),
    PLACVSGridLayout::GetPhase(aLayout.baseY, aTileGrid.height));
  uniforms.pixelSize = static_cast<float>(aLayout.pixelSize);
  uniforms.isAligned = aLayout.isAligned;
  return uniforms;
}

bool IsValid(const PLACanvasImage &aImage)
{
  return aImage.pixels && aImage.width > 0 && aImage.height > 0 &&
         aImage.width <= kMaxTextureSize && aImage.height <= kMaxTextureSize &&
         aImage.stride >= static_cast<size_t>(aImage.width) * 4;
}

} // namespace

@implementation PLAMTLCanvasRenderer {
  CAMetalLayer *_layer;
  id<MTLDevice> _device;
  id<MTLCommandQueue> _queue;
  id<MTLRenderPipelineState> _pipeline;
  id<MTLRenderPipelineState> _gridPipeline;
  id<MTLTexture> _texture;
}

- (instancetype)initWithLayer:(CAMetalLayer *)layer
{
  self = [super init];
  if (!self) { return nil; }
  _device = MTLCreateSystemDefaultDevice();
  _queue = [_device newCommandQueue];
  if (!_queue) { return nil; }

  NSError *error = nil;
  id<MTLLibrary> library = [_device newLibraryWithSource:kShaderSource
                                                 options:nil
                                                   error:&error];
  MTLRenderPipelineDescriptor *descriptor = [MTLRenderPipelineDescriptor new];
  descriptor.vertexFunction = [library newFunctionWithName:@"canvasVertex"];
  descriptor.fragmentFunction = [library newFunctionWithName:@"canvasFragment"];
  descriptor.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
  if (library) {
    _pipeline = [_device newRenderPipelineStateWithDescriptor:descriptor
                                                        error:&error];
  }
  if (_pipeline) {
    descriptor.fragmentFunction = [library newFunctionWithName:@"gridFragment"];
    // Premultiplied alpha
    MTLRenderPipelineColorAttachmentDescriptor *color =
      descriptor.colorAttachments[0];
    color.blendingEnabled = YES;
    color.sourceRGBBlendFactor = MTLBlendFactorOne;
    color.sourceAlphaBlendFactor = MTLBlendFactorOne;
    color.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    color.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    _gridPipeline = [_device newRenderPipelineStateWithDescriptor:descriptor
                                                            error:&error];
  }
  if (!_gridPipeline) {
    NSLog(@"Plain: cannot build the Metal pipeline: %@", error);
    return nil;
  }

  _layer = layer;
  _layer.device = _device;
  _layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
  _layer.framebufferOnly = YES;
  CGColorSpaceRef colorSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  _layer.colorspace = colorSpace;
  CGColorSpaceRelease(colorSpace);
  return self;
}

- (BOOL)drawImage:(const PLACanvasImage *)image
           reload:(BOOL)reload
        transform:(const PLACVSTransform &)transform
         viewSize:(CGSize)viewSize
        pixelGrid:(const PLAMTLGrid &)pixelGrid
         tileGrid:(const PLAMTLGrid &)tileGrid
       background:(MTLClearColor)background
{
  id<MTLCommandBuffer> commands = [_queue commandBuffer];
  if (!commands) { return NO; }
  const BOOL hasImage = image && IsValid(*image);
  // Upload even if no drawable turns up: the changed rectangle comes only once
  if (hasImage && ![self uploadImage:*image reload:reload commands:commands]) {
    return NO;
  }

  id<CAMetalDrawable> drawable = [_layer nextDrawable];
  if (!drawable) {
    [commands commit];
    return NO;
  }

  MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor new];
  pass.colorAttachments[0].texture = drawable.texture;
  pass.colorAttachments[0].loadAction = MTLLoadActionClear;
  pass.colorAttachments[0].storeAction = MTLStoreActionStore;
  pass.colorAttachments[0].clearColor = background;
  id<MTLRenderCommandEncoder> encoder =
    [commands renderCommandEncoderWithDescriptor:pass];
  if (hasImage) {
    const PLACVSVec2 origin = transform.ToView({0, 0});
    const PLACVSVec2 right = transform.ToView({1, 0});
    const PLACVSVec2 down = transform.ToView({0, 1});
    Uniforms uniforms = {};
    uniforms.axisX = ToFloat2({right.x - origin.x, right.y - origin.y});
    uniforms.axisY = ToFloat2({down.x - origin.x, down.y - origin.y});
    uniforms.origin = ToFloat2(origin);
    uniforms.viewSize = ToFloat2({viewSize.width, viewSize.height});
    uniforms.imageSize = simd_make_float2(image->width, image->height);
    uniforms.checkerSize = static_cast<float>(8 * _layer.contentsScale);
    [encoder setRenderPipelineState:_pipeline];
    [encoder setVertexBytes:&uniforms length:sizeof(uniforms) atIndex:0];
    [encoder setFragmentBytes:&uniforms length:sizeof(uniforms) atIndex:0];
    [encoder setFragmentTexture:_texture atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4];

    if (pixelGrid.width > 0 || tileGrid.width > 0) {
      const auto layout = PLACVSGridLayout::Make(
        transform, {viewSize.width, viewSize.height},
        drawable.texture.width / viewSize.width);
      const GridUniforms grid = MakeGridUniforms(
        layout, *image, drawable.texture, pixelGrid, tileGrid);
      // The outermost lines may be on the pixels just outside the image
      uniforms.margin = grid.pixelSize;
      [encoder setRenderPipelineState:_gridPipeline];
      [encoder setVertexBytes:&uniforms length:sizeof(uniforms) atIndex:0];
      [encoder setFragmentBytes:&grid length:sizeof(grid) atIndex:0];
      [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                  vertexStart:0
                  vertexCount:4];
    }
  }
  [encoder endEncoding];
  [commands presentDrawable:drawable];
  [commands commit];
  return YES;
}

// Goes through a buffer and a blit, not replaceRegion, so that an earlier frame
// still reading the texture on the GPU is not disturbed.
- (BOOL)uploadImage:(const PLACanvasImage &)image
             reload:(BOOL)reload
           commands:(id<MTLCommandBuffer>)commands
{
  PLACanvasRect rect = image.changed;
  if (!_texture || _texture.width != image.width ||
      _texture.height != image.height) {
    MTLTextureDescriptor *descriptor = [MTLTextureDescriptor
      texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                   width:image.width
                                  height:image.height
                               mipmapped:NO];
    descriptor.usage = MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModePrivate;
    _texture = [_device newTextureWithDescriptor:descriptor];
    if (!_texture) { return NO; }
    reload = YES;
  }
  if (reload) { rect = {0, 0, image.width, image.height}; }
  if (rect.x >= image.width || rect.y >= image.height) { return YES; }
  rect.width = std::min(rect.width, image.width - rect.x);
  rect.height = std::min(rect.height, image.height - rect.y);
  if (rect.width == 0 || rect.height == 0) { return YES; }

  const size_t rowBytes = static_cast<size_t>(rect.width) * 4;
  id<MTLBuffer> buffer =
    [_device newBufferWithLength:rowBytes * rect.height
                         options:MTLResourceStorageModeShared];
  if (!buffer) {
    _texture = nil; // Upload everything next time
    return NO;
  }
  auto *to = static_cast<uint8_t *>(buffer.contents);
  const uint8_t *from =
    image.pixels + rect.y * image.stride + static_cast<size_t>(rect.x) * 4;
  for (uint32_t row = 0; row < rect.height; ++row) {
    std::memcpy(to + row * rowBytes, from + row * image.stride, rowBytes);
  }

  id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
  [blit copyFromBuffer:buffer
          sourceOffset:0
     sourceBytesPerRow:rowBytes
   sourceBytesPerImage:rowBytes * rect.height
            sourceSize:MTLSizeMake(rect.width, rect.height, 1)
             toTexture:_texture
      destinationSlice:0
      destinationLevel:0
     destinationOrigin:MTLOriginMake(rect.x, rect.y, 0)];
  [blit endEncoding];
  return YES;
}

@end
