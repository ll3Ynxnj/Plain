#include <numbers>

#include "gtest/gtest.h"
#include "plain/canvas/PLACVSGrid.hpp"

namespace {
  constexpr double kPi = std::numbers::pi;
  constexpr PLACVSVec2 kViewSize = {800, 600};

  /// Canvas position of a screen pixel, the way a shader computes it.
  PLACVSVec2 ToCanvas(const PLACVSGridLayout &aLayout, double aX, double aY,
                      double aScreenScale)
  {
    const double x = aX - kViewSize.x / 2 * aScreenScale;
    const double y = aY - kViewSize.y / 2 * aScreenScale;
    return {static_cast<double>(aLayout.baseX) + aLayout.center.x +
              aLayout.stepX.x * x + aLayout.stepY.x * y,
            static_cast<double>(aLayout.baseY) + aLayout.center.y +
              aLayout.stepX.y * x + aLayout.stepY.y * y};
  }
}

TEST(PLACVSGridTest, LayoutAgreesWithTransform)
{
  PLACVSTransform t;
  for (double rotation : {0.0, 0.7, kPi / 2, -2.5}) {
    t.Set(12.5, rotation, {-3000, 170});
    const PLACVSGridLayout layout = PLACVSGridLayout::Make(t, kViewSize, 2);
    for (PLACVSVec2 p : {PLACVSVec2{0, 0}, {1600, 1200}, {31, 977}}) {
      const PLACVSVec2 expected = t.ToCanvas({p.x / 2, p.y / 2});
      const PLACVSVec2 actual = ToCanvas(layout, p.x, p.y, 2);
      EXPECT_NEAR(actual.x, expected.x, 1e-9);
      EXPECT_NEAR(actual.y, expected.y, 1e-9);
    }
    EXPECT_DOUBLE_EQ(layout.pixelSize, 1 / 25.0);
  }
}

TEST(PLACVSGridTest, CenterIsWithinBasePixel)
{
  PLACVSTransform t;
  t.Set(100, 0, {1e6, -1e6}); // The canvas is far away from the view
  const PLACVSGridLayout layout = PLACVSGridLayout::Make(t, kViewSize, 2);
  EXPECT_EQ(layout.baseX, -9996);
  EXPECT_EQ(layout.baseY, 10003);
  EXPECT_GE(layout.center.x, 0);
  EXPECT_LT(layout.center.x, 1);
  EXPECT_GE(layout.center.y, 0);
  EXPECT_LT(layout.center.y, 1);
}

TEST(PLACVSGridTest, IsAlignedAtRightAngles)
{
  PLACVSTransform t;
  const auto isAligned = [&](double aRotation) {
    t.Set(10, aRotation, {});
    return PLACVSGridLayout::Make(t, kViewSize, 2).isAligned;
  };
  EXPECT_TRUE(isAligned(0));
  EXPECT_TRUE(isAligned(kPi / 2));
  EXPECT_TRUE(isAligned(-kPi));
  EXPECT_FALSE(isAligned(0.001));
  EXPECT_FALSE(isAligned(kPi / 4));
}

TEST(PLACVSGridTest, PhaseCountsFromLineBefore)
{
  EXPECT_EQ(PLACVSGridLayout::GetPhase(0, 16), 0u);
  EXPECT_EQ(PLACVSGridLayout::GetPhase(37, 16), 5u);
  EXPECT_EQ(PLACVSGridLayout::GetPhase(-1, 16), 15u);
  EXPECT_EQ(PLACVSGridLayout::GetPhase(-16, 16), 0u);
  EXPECT_EQ(PLACVSGridLayout::GetPhase(5, 0), 0u);
}

TEST(PLACVSGridTest, HidesWhenLinesAreClose)
{
  EXPECT_TRUE(PLACVSIsGridVisible(1, 1, 8, 8));
  EXPECT_FALSE(PLACVSIsGridVisible(1, 1, 7.99, 8));
  EXPECT_TRUE(PLACVSIsGridVisible(16, 8, 1, 8));
  EXPECT_FALSE(PLACVSIsGridVisible(16, 8, 0.9, 8)); // The narrower side counts
  EXPECT_FALSE(PLACVSIsGridVisible(0, 8, 100, 0));
}
