#include "gtest/gtest.h"

#include "MlCurve.h"

namespace
{
	using Vec = sf::Vector2f;

	void expectNear(const FPoint& actual, const FPoint& expected, float tolerance)
	{
		EXPECT_NEAR(actual.x, expected.x, tolerance);
		EXPECT_NEAR(actual.y, expected.y, tolerance);
	}

	//P1..P3 are relative to P0
	MlCurve<Vec> makeStraightCurve()
	{
		return MlCurve<Vec>(Vec(0.f, 0.f), Vec(10.f, 0.f), Vec(20.f, 0.f), Vec(30.f, 0.f));
	}

	//symmetric arch from (0,0) to (100,0)
	MlCurve<Vec> makeArchCurve()
	{
		return MlCurve<Vec>(Vec(0.f, 0.f), Vec(0.f, 100.f), Vec(100.f, 100.f), Vec(100.f, 0.f));
	}
}

// ---------- free helpers ----------

TEST(Bezier, endpointsAndMidpoint)
{
	const Vec p0(0.f, 0.f), p1(0.f, 100.f), p2(100.f, 100.f), p3(100.f, 0.f);
	EXPECT_EQ(bezierPoint(0.f, p0, p1, p2, p3), p0);
	EXPECT_EQ(bezierPoint(1.f, p0, p1, p2, p3), p3);

	const Vec middle = bezierPoint(0.5f, p0, p1, p2, p3);
	EXPECT_NEAR(middle.x, 50.f, 1e-4f);
	EXPECT_NEAR(middle.y, 75.f, 1e-4f);
}

TEST(Bezier, worksWithEnginePointType)
{
	const FPoint middle = bezierPoint(0.5f, FPoint(0.f, 0.f), FPoint(10.f, 0.f), FPoint(20.f, 0.f), FPoint(30.f, 0.f));
	expectNear(middle, FPoint(15.f, 0.f), 1e-4f);
}

TEST(Bezier, lengthTableOfStraightLine)
{
	float totalLength = 0.f;
	const auto table = buildLengthTable(Vec(0.f, 0.f), Vec(10.f, 0.f), Vec(20.f, 0.f), Vec(30.f, 0.f), 10, totalLength);

	ASSERT_EQ(table.size(), 11u);
	EXPECT_NEAR(totalLength, 30.f, 1e-3f);
	EXPECT_FLOAT_EQ(table.front().t, 0.f);
	EXPECT_FLOAT_EQ(table.front().length, 0.f);
	EXPECT_FLOAT_EQ(table.back().t, 1.f);
	for (size_t i = 1; i < table.size(); ++i)
		EXPECT_GE(table[i].length, table[i - 1].length);
}

TEST(Bezier, findTInterpolatesInTable)
{
	const std::vector<BezierSample<Vec>> table{ { 0.f, 0.f }, { 0.5f, 10.f }, { 1.f, 30.f } };
	EXPECT_FLOAT_EQ(findT(0.f, table), 0.f);
	EXPECT_FLOAT_EQ(findT(5.f, table), 0.25f);
	EXPECT_FLOAT_EQ(findT(20.f, table), 0.75f);
	EXPECT_FLOAT_EQ(findT(100.f, table), 1.f); //beyond the end
}

// ---------- MlCurve ----------

TEST(MlCurve, defaultIsEmpty)
{
	const MlCurve<Vec> curve;
	EXPECT_FLOAT_EQ(curve.getLength(), 0.f);
	EXPECT_EQ(curve.getSegmentCount(), 0u);
	EXPECT_EQ(curve.getVertices().getVertexCount(), 0u);
	EXPECT_EQ(curve.getPositionAt(10.f), FPoint());
}

TEST(MlCurve, straightCurveHasOneSegment)
{
	const auto curve = makeStraightCurve();
	EXPECT_NEAR(curve.getLength(), 30.f, 1e-3f);
	EXPECT_EQ(curve.getSegmentCount(), 1u);
	EXPECT_EQ(curve.getVertices().getVertexCount(), 6u); //two triangles per segment
	EXPECT_EQ(curve.getVertices().getPrimitiveType(), sf::PrimitiveType::Triangles);
}

TEST(MlCurve, straightCurvePositions)
{
	const auto curve = makeStraightCurve();
	expectNear(curve.getPositionAt(0.f), FPoint(0.f, 0.f), 1e-3f);
	expectNear(curve.getPositionAt(15.f), FPoint(15.f, 0.f), 1e-2f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint(30.f, 0.f), 1e-3f);
	expectNear(curve.pointAtPercent(0.5f), FPoint(15.f, 0.f), 1e-2f);
	expectNear(curve.pointAtSegment(0), FPoint(0.f, 0.f), 1e-3f);
}

TEST(MlCurve, controlPointsAreRelativeToStart)
{
	const MlCurve<Vec> curve(Vec(10.f, 10.f), Vec(10.f, 0.f), Vec(20.f, 0.f), Vec(30.f, 0.f));
	expectNear(curve.getPositionAt(0.f), FPoint(10.f, 10.f), 1e-3f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint(40.f, 10.f), 1e-3f);
}

TEST(MlCurve, curvedLineIsSplitIntoSegments)
{
	const auto curve = makeArchCurve();
	EXPECT_GT(curve.getLength(), 100.f); //longer than the chord
	EXPECT_LT(curve.getLength(), 300.f); //shorter than the control polygon
	EXPECT_GT(curve.getSegmentCount(), 1u);
	EXPECT_EQ(curve.getVertices().getVertexCount(), curve.getSegmentCount() * 6);
}

TEST(MlCurve, curvedLinePositionsFollowArcLength)
{
	const auto curve = makeArchCurve();
	expectNear(curve.getPositionAt(0.f), FPoint(0.f, 0.f), 1e-3f);
	expectNear(curve.getPositionAt(curve.getLength()), FPoint(100.f, 0.f), 1e-2f);
	expectNear(curve.pointAtPercent(0.5f), FPoint(50.f, 75.f), 1.f); //symmetric curve: half length = t 0.5

	//equal distance steps give (nearly) equal chord steps
	const float step = curve.getLength() / 10.f;
	for (int i = 1; i <= 10; ++i)
	{
		const float chord = tsmBasic::getDistance(curve.getPositionAt(step * (i - 1)), curve.getPositionAt((std::min)(step * i, curve.getLength())));
		EXPECT_NEAR(chord, step, step * 0.05f) << "step " << i;
	}
}

TEST(MlCurve, thicknessWidensTheStrip)
{
	const MlCurve<Vec> curve(Vec(0.f, 0.f), Vec(10.f, 0.f), Vec(20.f, 0.f), Vec(30.f, 0.f), 5.f, MgeColor(1, 2, 3, 4));
	const auto& vertices = curve.getVertices();
	ASSERT_EQ(vertices.getVertexCount(), 6u);

	float minY = vertices[0].position.y;
	float maxY = vertices[0].position.y;
	for (size_t i = 0; i < vertices.getVertexCount(); ++i)
	{
		minY = (std::min)(minY, vertices[i].position.y);
		maxY = (std::max)(maxY, vertices[i].position.y);
		EXPECT_EQ(vertices[i].color, sf::Color(1, 2, 3, 4));
	}
	EXPECT_NEAR(maxY - minY, 10.f, 1e-3f); //thickness on each side of the line
}
