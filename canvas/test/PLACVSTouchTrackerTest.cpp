#include <numbers>
#include <string>

#include "gtest/gtest.h"
#include "plain/canvas/PLACVSTouchTracker.hpp"

namespace {
  std::vector<PLACVSSample> At(double aX, double aY, double aTime = 0)
  {
    PLACVSSample sample;
    sample.position = {aX, aY};
    sample.time = aTime;
    return {sample};
  }
}

class PLACVSTouchTrackerTest : public ::testing::Test,
                               public PLACVSTouchListener
{
protected:
  static constexpr auto Finger = PLACVSTool::Finger;
  static constexpr auto Pencil = PLACVSTool::Pencil;

  PLACVSTransform transform;
  PLACVSTouchTracker tracker{transform, *this};
  std::string log;
  std::vector<PLACanvasPoint> points;

  void OnStrokeBegin(PLACVSTool aTool,
                     const std::vector<PLACanvasPoint> &aPoints) override
  {
    log += aTool == Pencil ? "P" : "F";
    points = aPoints;
  }
  void OnStrokeMove(const std::vector<PLACanvasPoint> &aPoints) override
  {
    log += "m";
    points = aPoints;
  }
  void OnStrokeEnd() override { log += "e"; }
  void OnStrokeCancel() override { log += "c"; }
  void OnTransformChange() override { log += "t"; }
  void OnTap(int aNumberOfFingers) override
  { log += "T" + std::to_string(aNumberOfFingers); }
};

TEST_F(PLACVSTouchTrackerTest, PencilDraws)
{
  tracker.Begin(1, Pencil, At(0, 0));
  tracker.Move(1, At(1, 0));
  tracker.End(1, At(2, 0));
  EXPECT_EQ(log, "Pmme");
  EXPECT_FALSE(tracker.IsStroking());
}

TEST_F(PLACVSTouchTrackerTest, PointsAreInCanvasCoordinates)
{
  transform.Set(2, std::numbers::pi / 2, {100, 100});
  PLACVSSample first, second;
  first.position = {100, 120};
  second.position = {96, 120};
  second.pressure = 0.5;
  second.altitude = 1;
  second.azimuth = std::numbers::pi / 2;
  second.time = 7;
  tracker.Begin(1, Pencil, {first, second});
  ASSERT_EQ(points.size(), 2u);
  EXPECT_NEAR(points[0].x, 10, 1e-5);
  EXPECT_NEAR(points[0].y, 0, 1e-5);
  EXPECT_FLOAT_EQ(points[0].pressure, 1);
  EXPECT_NEAR(points[1].y, 2, 1e-5);
  EXPECT_FLOAT_EQ(points[1].pressure, 0.5);
  EXPECT_FLOAT_EQ(points[1].altitude, 1);
  EXPECT_NEAR(points[1].azimuth, 0, 1e-5);
  EXPECT_DOUBLE_EQ(points[1].time, 7);
}

TEST_F(PLACVSTouchTrackerTest, FingerPansByDefault)
{
  tracker.Begin(1, Finger, At(0, 0));
  tracker.Move(1, At(5, 0));
  EXPECT_EQ(log, "");
  tracker.Move(1, At(25, 0));
  tracker.Move(1, At(30, 8));
  tracker.End(1, At(30, 8));
  EXPECT_DOUBLE_EQ(transform.GetTranslation().x, 25);
  EXPECT_DOUBLE_EQ(transform.GetTranslation().y, 8);
  EXPECT_EQ(log.find_first_not_of('t'), std::string::npos);
}

TEST_F(PLACVSTouchTrackerTest, FingerDrawsWhenAllowed)
{
  tracker.SetDrawsWithFingers(true);
  tracker.Begin(1, Finger, At(0, 0));
  tracker.Move(1, At(50, 0));
  tracker.End(1, At(50, 0));
  EXPECT_EQ(log, "Fmme");
  EXPECT_DOUBLE_EQ(transform.GetTranslation().x, 0);
}

TEST_F(PLACVSTouchTrackerTest, SecondFingerTurnsStrokeIntoPinch)
{
  tracker.SetDrawsWithFingers(true);
  tracker.Begin(1, Finger, At(0, 0));
  tracker.Move(1, At(1, 0));
  tracker.Begin(2, Finger, At(101, 0));
  EXPECT_EQ(log, "Fmc");
  tracker.Move(2, At(201, 0));
  EXPECT_DOUBLE_EQ(transform.GetScale(), 2);
  tracker.End(2, At(201, 0));
  log.clear();
  // The finger left over neither draws nor pans
  tracker.Move(1, At(60, 60));
  tracker.End(1, At(60, 60));
  EXPECT_EQ(log, "");
}

TEST_F(PLACVSTouchTrackerTest, PencilCancelsFingerStrokeAndIgnoresPalm)
{
  tracker.SetDrawsWithFingers(true);
  tracker.Begin(1, Finger, At(0, 0));
  tracker.Begin(9, Pencil, At(50, 50));
  EXPECT_EQ(log, "FcP");
  tracker.Begin(2, Finger, At(300, 300));
  tracker.Move(1, At(90, 0));
  tracker.Move(2, At(400, 300));
  EXPECT_EQ(log, "FcP");
  tracker.End(9, At(50, 50));
  EXPECT_EQ(log, "FcPme");
  // The palm is still down after the pencil lifted
  tracker.Move(2, At(500, 300));
  tracker.End(2, At(500, 300));
  tracker.End(1, At(90, 0));
  EXPECT_EQ(log, "FcPme");
  EXPECT_DOUBLE_EQ(transform.GetTranslation().x, 0);
  // New fingers work again
  tracker.Begin(3, Finger, At(0, 0));
  EXPECT_EQ(log, "FcPmeF");
}

TEST_F(PLACVSTouchTrackerTest, CancelledTouchCancelsStroke)
{
  tracker.Begin(1, Pencil, At(0, 0));
  tracker.Cancel(1);
  tracker.Move(1, At(5, 5));
  EXPECT_EQ(log, "Pc");
}

TEST_F(PLACVSTouchTrackerTest, TapsReportNumberOfFingers)
{
  tracker.Begin(1, Finger, At(0, 0, 1.0));
  tracker.Begin(2, Finger, At(80, 0, 1.05));
  tracker.End(1, At(2, 0, 1.15));
  tracker.End(2, At(80, 3, 1.2));
  EXPECT_EQ(log, "T2");
  EXPECT_DOUBLE_EQ(transform.GetScale(), 1);

  log.clear();
  for (int i = 1; i <= 3; ++i) { tracker.Begin(i, Finger, At(80 * i, 0, 2)); }
  for (int i = 1; i <= 3; ++i) { tracker.End(i, At(80 * i, 0, 2.1)); }
  EXPECT_EQ(log, "T3");
}

TEST_F(PLACVSTouchTrackerTest, SlowOrMovingFingersAreNoTap)
{
  tracker.Begin(1, Finger, At(0, 0, 1));
  tracker.Begin(2, Finger, At(80, 0, 1));
  tracker.End(1, At(0, 0, 1.5));
  tracker.End(2, At(80, 0, 1.5));
  EXPECT_EQ(log, "");

  tracker.Begin(1, Finger, At(0, 0, 2));
  tracker.Begin(2, Finger, At(80, 0, 2));
  tracker.Move(2, At(120, 0, 2.05));
  tracker.End(1, At(0, 0, 2.1));
  tracker.End(2, At(120, 0, 2.1));
  EXPECT_EQ(log.find('T'), std::string::npos);
}

TEST_F(PLACVSTouchTrackerTest, OneFingerTapReportsNothing)
{
  tracker.Begin(1, Finger, At(0, 0, 1));
  tracker.End(1, At(0, 0, 1.1));
  EXPECT_EQ(log, "");
}

TEST_F(PLACVSTouchTrackerTest, ResetForgetsTouches)
{
  tracker.Begin(1, Pencil, At(0, 0));
  tracker.Reset();
  EXPECT_EQ(log, "Pc");
  tracker.Begin(2, Pencil, At(0, 0));
  EXPECT_EQ(log, "PcP");
}
