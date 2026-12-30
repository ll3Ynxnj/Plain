// Copyright (c) 2026. CLAYWORK LLC. All rights reserved.

#include <algorithm>
#include <vector>

#include <gtest/gtest.h>
#include "plain/core/object/font/PLAOBJFontRasterizer.hpp"

TEST(PLAOBJFontRasterizerTest, RasterizeWritesRGBAPixels)
{
  PLAOBJFontRasterizer *rasterizer = PLAOBJFontRasterizer::Create(
    PLAFontRasterizerType::FreeType, "font_test_pixels");
  ASSERT_NE(rasterizer, nullptr);

  std::vector<PLAUInt8> pixels;
  PLAVec2s size(0, 0);
  ASSERT_TRUE(rasterizer->Rasterize("Plain", 48.0f, PLAColor(1.0f, 0.0f, 0.0f, 1.0f), pixels, size));

  EXPECT_GT(size.x, 0u);
  EXPECT_GE(size.y, 48u);
  ASSERT_EQ(pixels.size(), size.x * size.y * 4);

  PLAUInt8 maxAlpha = 0;
  for (size_t i = 0; i < pixels.size(); i += 4)
  {
    // Red where the text is, and nothing at all elsewhere
    ASSERT_EQ(pixels[i], pixels[i + 3] > 0 ? 255 : 0);
    ASSERT_EQ(pixels[i + 1], 0);
    ASSERT_EQ(pixels[i + 2], 0);
    maxAlpha = std::max(maxAlpha, pixels[i + 3]);
  }
  EXPECT_EQ(maxAlpha, 255);
}

TEST(PLAOBJFontRasterizerTest, RasterizeLeavesOutputsWhenThereIsNothingToDraw)
{
  PLAOBJFontRasterizer *rasterizer = PLAOBJFontRasterizer::Create(
    PLAFontRasterizerType::FreeType, "font_test_empty");
  ASSERT_NE(rasterizer, nullptr);

  std::vector<PLAUInt8> pixels = {1, 2, 3, 4};
  PLAVec2s size(1, 1);
  EXPECT_FALSE(rasterizer->Rasterize("", 48.0f, kPLAColorWhite, pixels, size));
  EXPECT_EQ(pixels, (std::vector<PLAUInt8>{1, 2, 3, 4}));
  EXPECT_EQ(size.x, 1u);
  EXPECT_EQ(size.y, 1u);
}
