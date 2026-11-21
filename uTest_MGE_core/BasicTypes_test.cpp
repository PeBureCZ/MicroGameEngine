#include "gtest/gtest.h"

#include "BasicTypes.h"
#include "Transform.h"

// ---------- Color ----------

TEST(Color, defaultIsOpaqueBlack)
{
	constexpr MgeColor color;
	EXPECT_EQ(color.r, 0);
	EXPECT_EQ(color.g, 0);
	EXPECT_EQ(color.b, 0);
	EXPECT_EQ(color.a, 255);
}

TEST(Color, alphaDefaultsToOpaque)
{
	constexpr MgeColor color(10, 20, 30);
	EXPECT_EQ(color.r, 10);
	EXPECT_EQ(color.g, 20);
	EXPECT_EQ(color.b, 30);
	EXPECT_EQ(color.a, 255);
}

// ---------- Size ----------

TEST(Size, defaultIsZero)
{
	constexpr FSize size;
	EXPECT_EQ(size.width, 0.f);
	EXPECT_EQ(size.height, 0.f);
}

TEST(Size, equality)
{
	EXPECT_TRUE(ISize(3, 4) == ISize(3, 4));
	EXPECT_FALSE(ISize(3, 4) == ISize(4, 3));
	EXPECT_TRUE(ISize(3, 4) != ISize(3, 5));
	EXPECT_FALSE(ISize(3, 4) != ISize(3, 4));
}

TEST(Size, conversionTruncatesToInt)
{
	constexpr FSize size(10.9f, -2.7f);
	EXPECT_EQ(size.asInt(), ISize(10, -2));
	EXPECT_EQ(ISize(5, 6).asFloat(), FSize(5.f, 6.f));
}

// ---------- Point ----------

TEST(Point, defaultIsOrigin)
{
	constexpr IPoint point;
	EXPECT_EQ(point.x, 0);
	EXPECT_EQ(point.y, 0);
}

TEST(Point, arithmeticOperators)
{
	constexpr FPoint a(1.f, 2.f);
	constexpr FPoint b(3.f, 5.f);

	EXPECT_EQ(a + b, FPoint(4.f, 7.f));
	EXPECT_EQ(b - a, FPoint(2.f, 3.f));
	EXPECT_EQ(a * 2.f, FPoint(2.f, 4.f));
	EXPECT_EQ(b / 2.f, FPoint(1.5f, 2.5f));
	EXPECT_EQ(2.f * a, FPoint(2.f, 4.f));
}

TEST(Point, compoundAssignmentOperators)
{
	FPoint point(1.f, 1.f);
	point += FPoint(2.f, 3.f);
	EXPECT_EQ(point, FPoint(3.f, 4.f));
	point -= FPoint(1.f, 1.f);
	EXPECT_EQ(point, FPoint(2.f, 3.f));
	point *= 3.f;
	EXPECT_EQ(point, FPoint(6.f, 9.f));
	point /= 3.f;
	EXPECT_EQ(point, FPoint(2.f, 3.f));
}

TEST(Point, scalarOnLeftUsesCommonType)
{
	const auto result = 2.5 * IPoint(2, 4);
	static_assert(std::is_same_v<decltype(result), const DPoint>);
	EXPECT_EQ(result, DPoint(5.0, 10.0));
}

TEST(Point, conversionAndCrossTypeAssignment)
{
	EXPECT_EQ(FPoint(1.9f, -1.9f).asInt(), IPoint(1, -1));
	EXPECT_EQ(IPoint(3, 4).asFloat(), FPoint(3.f, 4.f));

	IPoint point;
	point = FPoint(7.8f, 2.2f);
	EXPECT_EQ(point, IPoint(7, 2));
}

// ---------- Line ----------

TEST(Line, lengthAndDirection)
{
	const FLine line(FPoint(1.f, 1.f), FPoint(4.f, 5.f));
	EXPECT_FLOAT_EQ(line.length(), 5.f);
	EXPECT_EQ(line.direction(), FPoint(3.f, 4.f));
}

TEST(Line, interpolation)
{
	const FLine line(FPoint(0.f, 0.f), FPoint(10.f, -20.f));
	EXPECT_EQ(line.pointAt(0.f), FPoint(0.f, 0.f));
	EXPECT_EQ(line.pointAt(1.f), FPoint(10.f, -20.f));
	EXPECT_EQ(line.pointAt(0.25f), FPoint(2.5f, -5.f));
	EXPECT_EQ(line.midpoint(), FPoint(5.f, -10.f));
}

// ---------- tsmBasic helpers ----------

TEST(TsmBasic, distance)
{
	EXPECT_FLOAT_EQ(tsmBasic::getDistance(FPoint(0.f, 0.f), FPoint(3.f, 4.f)), 5.f);
	EXPECT_FLOAT_EQ(tsmBasic::getDistance(FPoint(2.f, 2.f), FPoint(2.f, 2.f)), 0.f);
}

TEST(TsmBasic, makeRotationInDegrees)
{
	EXPECT_NEAR(tsmBasic::makeRotation(FPoint(0.f, 0.f), FPoint(1.f, 0.f)), 0.f, 1e-4f);
	EXPECT_NEAR(tsmBasic::makeRotation(FPoint(0.f, 0.f), FPoint(0.f, 1.f)), 90.f, 1e-4f);
	EXPECT_NEAR(tsmBasic::makeRotation(FPoint(0.f, 0.f), FPoint(-1.f, 0.f)), 180.f, 1e-4f);
	EXPECT_NEAR(tsmBasic::makeRotation(FPoint(0.f, 0.f), FPoint(0.f, -1.f)), -90.f, 1e-4f);
}

TEST(TsmBasic, rotatePointAroundPivot)
{
	const FPoint pivot(10.f, 10.f);
	EXPECT_EQ(tsmBasic::getRotatedPointArountPivot(FPoint(20.f, 10.f), pivot, 90.0), FPoint(10.f, 20.f));
	EXPECT_EQ(tsmBasic::getRotatedPointArountPivot(FPoint(20.f, 10.f), pivot, 180.0), FPoint(0.f, 10.f));
	EXPECT_EQ(tsmBasic::getRotatedPointArountPivot(FPoint(20.f, 10.f), pivot, 0.0), FPoint(20.f, 10.f));
}

TEST(TsmBasic, pointToStringRoundTrip)
{
	const FPoint point(12.5f, -3.25f);
	const auto text = tsmBasic::convertFPointToStr(point);
	const auto parsed = tsmBasic::convertStrToFPoint(text);
	ASSERT_TRUE(parsed.has_value());
	EXPECT_EQ(*parsed, point);
}

TEST(TsmBasic, stringToPointParsesValidInput)
{
	const auto parsed = tsmBasic::convertStrToFPoint("1.5:-2");
	ASSERT_TRUE(parsed.has_value());
	EXPECT_EQ(*parsed, FPoint(1.5f, -2.f));
}

TEST(TsmBasic, stringToPointRejectsInvalidInput)
{
	EXPECT_FALSE(tsmBasic::convertStrToFPoint("").has_value());
	EXPECT_FALSE(tsmBasic::convertStrToFPoint("1.5").has_value());     //no colon
	EXPECT_FALSE(tsmBasic::convertStrToFPoint("a:2").has_value());     //bad x
	EXPECT_FALSE(tsmBasic::convertStrToFPoint("1:2b").has_value());    //trailing garbage
	EXPECT_FALSE(tsmBasic::convertStrToFPoint("1:").has_value());      //missing y
	EXPECT_FALSE(tsmBasic::convertStrToFPoint(":1").has_value());      //missing x
}

// ---------- BasicTransform ----------

TEST(BasicTransform, defaultsAndSetters)
{
	BasicTransform transform;
	EXPECT_EQ(transform.getPosition(), FPoint());
	EXPECT_EQ(transform.getSize(), FSize());
	EXPECT_EQ(transform.getRotation(), 0.f);

	transform.setPosition(FPoint(1.f, 2.f));
	transform.setSize(FSize(3.f, 4.f));
	transform.setRotation(45.f);
	EXPECT_EQ(transform.getPosition(), FPoint(1.f, 2.f));
	EXPECT_EQ(transform.getSize(), FSize(3.f, 4.f));
	EXPECT_EQ(transform.getRotation(), 45.f);
}
