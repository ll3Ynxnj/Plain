// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#import "PLAMTLCanvasRenderer.h"

#include <algorithm>
#include <cstring>
#include <simd/simd.h>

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
};

// Compiled when the first view is made: a static library cannot carry a
// compiled Metal library along.
NSString *const kShaderSource = @R"(
#include <metal_stdlib>
using namespace metal;

struct Uniforms {
  float2 axisX, axisY, origin, viewSize, imageSize;
  float checkerSize;
};
struct Vertex {
  float4 position [[position]];
  float2 uv;
};

vertex Vertex canvasVertex(uint id [[vertex_id]],
                           constant Uniforms &u [[buffer(0)]]) {
  float2 uv = float2(id & 1, id >> 1);
  float2 pixel = uv * u.imageSize;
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
)";

simd_float2 ToFloat2(PLACVSVec2 aValue)
{
  return simd_make_float2(static_cast<float>(aValue.x),
                          static_cast<float>(aValue.y));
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
  if (!_pipeline) {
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
