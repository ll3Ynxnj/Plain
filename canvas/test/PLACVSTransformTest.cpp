#include <numbers>

#include "gtest/gtest.h"
#include "plain/canvas/PLACVSTransform.hpp"

namespace {
  constexpr double kPi = std::numbers::pi;

  void ExpectNear(PLACVSVec2 aActual, double aX, double aY)
  {
    EXPECT_NEAR(aActual.x, aX, 1e-9);
    EXPECT_NEAR(aActual.y, aY, 1e-9);
  }
}

TEST(PLACVSTransformTest, FitCentersCanvas)
{
  PLACVSTransform t;
  t.Fit({24, 24}, {800, 600}, 60);
  EXPECT_DOUBLE_EQ(t.GetScale(), 20);
  ExpectNear(t.ToView({0, 0}), 160, 60);
  ExpectNear(t.ToView({24, 24}), 640, 540);
}

TEST(PLACVSTransformTest, FitIgnoresEmptyCanvas)
{
  PLACVSTransform t;
  t.Fit({0, 24}, {800, 600}, 0);
  EXPECT_DOUBLE_EQ(t.GetScale(), 1);
}

TEST(PLACVSTransformTest, RotatesClockwise)
{
  PLACVSTransform t;
  t.Set(2, kPi / 2, {100, 100});
  ExpectNear(t.ToView({10, 0}), 100, 120);
}

TEST(PLACVSTransformTest, ToCanvasInvertsToView)
{
  PLACVSTransform t;
  t.Set(3.7, 0.6, {-12, 45});
  ExpectNear(t.ToCanvas(t.ToView({5.25, -8})), 5.25, -8);
}

TEST(PLACVSTransformTest, PinchKeepsPointsUnderFingers)
{
  PLACVSTransform t;
  t.Set(4, 0.2, {30, 40});
  const PLACVSVec2 a = t.ToCanvas({100, 100});
  const PLACVSVec2 b = t.ToCanvas({200, 150});
  t.Pinch({100, 100}, {200, 150}, {90, 130}, {260, 90}, true);
  ExpectNear(t.ToView(a), 90, 130);
  ExpectNear(t.ToView(b), 260, 90);
}

TEST(PLACVSTransformTest, PinchWithoutRotationKeepsAngle)
{
  PLACVSTransform t;
  t.Set(4, 0, {0, 0});
  t.Pinch({100, 100}, {200, 100}, {100, 100}, {100, 300}, false);
  EXPECT_DOUBLE_EQ(t.GetRotation(), 0);
  EXPECT_DOUBLE_EQ(t.GetScale(), 8);
}

TEST(PLACVSTransformTest, PinchStopsAtScaleLimit)
{
  PLACVSTransform t;
  t.SetScaleLimits(1, 10);
  t.Set(8, 0, {0, 0});
  const PLACVSVec2 center = t.ToCanvas({150, 100});
  t.Pinch({100, 100}, {200, 100}, {0, 100}, {300, 100}, true);
  EXPECT_DOUBLE_EQ(t.GetScale(), 10);
  ExpectNear(t.ToView(center), 150, 100);
}

TEST(PLACVSTransformTest, PinchFromSameSpotOnlyPans)
{
  PLACVSTransform t;
  t.Pinch({10, 10}, {10, 10}, {20, 10}, {40, 10}, true);
  EXPECT_DOUBLE_EQ(t.GetScale(), 1);
  ExpectNear(t.GetTranslation(), 20, 0);
}
