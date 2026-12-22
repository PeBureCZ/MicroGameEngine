#include "gtest/gtest.h"

#include "MgeCurve.h"

namespace
{
	void expectNear(const FPoint& actual, const FPoint& expected, float tolerance)
	{
		EXPECT_NEAR(actual.x, expected.x, tolerance);
		EXPECT_NEAR(actual.y, expected.y, tolerance);
	}

	//P1..P3 are relative to P0
	MgeCurve makeStraightCurve()
	{
		return MgeCurve(FPoint{ 0.f, 0.f }, FPoint{ 10.f, 0.f }, FPoint{ 20.f, 0.f }, FPoint{ 30.f, 0.f });
	}

	//symmetric arch from (0,0) to (100,0)
	MgeCurve makeArchCurve()
	{
		return MgeCurve(FPoint{ 0.f, 0.f }, FPoint{0.f, 100.f}, FPoint{100.f, 100.f}, FPoint{100.f, 0.f});
	}
}

TEST(MgeCurve, straightCurvePositions)
{
	const auto curve = makeStraightCurve();
	expectNear(curve.getPositionAt(0.f), FPoint(0.f, 0.f), 1e-3f);
	expectNear(curve.getPositionAt(15.f), FPoint(15.f, 0.f), 1e-2f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint(30.f, 0.f), 1e-3f);
	expectNear(curve.pointAtPercent(0.5f), FPoint(15.f, 0.f), 1e-2f);
	expectNear(curve.pointAtSegment(0), FPoint(0.f, 0.f), 1e-3f);
}

TEST(MgeCurve, controlPointsAreRelativeToStart)
{
	const MgeCurve curve(FPoint{ 10.f, 10.f }, FPoint{ 10.f, 0.f }, FPoint{20.f, 0.f }, FPoint{30.f, 0.f });
	expectNear(curve.getPositionAt(0.f), FPoint(10.f, 10.f), 1e-3f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint{ 40.f, 10.f }, 1e-3f);
}

TEST(MgeCurve, curvedLinePositionsFollowArcLength)
{
	const auto curve = makeArchCurve();
	expectNear(curve.getPositionAt(0.f), FPoint(0.f, 0.f), 1e-3f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint(100.f, 0.f), 1e-2f);
	expectNear(curve.pointAtPercent(0.5f), FPoint(50.f, 75.f), 1.f); //symmetric curve: half length = t 0.5

	//equal distance steps give (nearly) equal chord steps
	const float step = curve.getLength() / 10.f;
	for (int i = 1; i <= 10; ++i)
	{
		const float chord = Mge::getDistance(curve.getPositionAt(step * (i - 1)), curve.getPositionAt((std::min)(step * i, curve.getLength())));
		EXPECT_NEAR(chord, step, step * 0.05f) << "step " << i;
	}
}

