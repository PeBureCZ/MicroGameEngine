#include "gtest/gtest.h"

#include "BasicShapes.h"

namespace
{
	void expectNear(const FPoint& actual, const FPoint& expected, float tolerance = 1e-3f)
	{
		EXPECT_NEAR(actual.x, expected.x, tolerance);
		EXPECT_NEAR(actual.y, expected.y, tolerance);
	}
}

TEST(Rectangle, defaultIsEmptyBox)
{
	const mgeShape::Rectangle<float> rect;
	EXPECT_EQ(rect.getType(), SHAPE_TYPE::box);
	EXPECT_EQ(rect.getPosition(), FPoint());
	EXPECT_EQ(rect.getSize(), FSize());
	EXPECT_EQ(rect.getRotation(), 0.f);
}

TEST(Rectangle, storesPositionSizeAndRotation)
{
	mgeShape::Rectangle<float> rect(FPoint(1.f, 2.f), FSize(30.f, 40.f), 15.f);
	EXPECT_EQ(rect.getPosition(), FPoint(1.f, 2.f));
	EXPECT_EQ(rect.getSize(), FSize(30.f, 40.f));
	EXPECT_EQ(rect.getRotation(), 15.f);

	rect.setShapeAbsolutePosition(FPoint(5.f, 6.f));
	rect.setSize(FSize(7.f, 8.f));
	rect.setRotation(-30.f);
	EXPECT_EQ(rect.getPosition(), FPoint(5.f, 6.f));
	EXPECT_EQ(rect.getSize(), FSize(7.f, 8.f));
	EXPECT_EQ(rect.getRotation(), -30.f);
}

TEST(Rectangle, centerWithoutRotation)
{
	const mgeShape::Rectangle<float> rect(FPoint(10.f, 20.f), FSize(40.f, 60.f));
	EXPECT_EQ(rect.getCenter(), FPoint(30.f, 50.f));
}

TEST(Rectangle, centerRotatesAroundTopLeft)
{
	//m_rotation pivot is the top-left corner (position)
	const mgeShape::Rectangle<float> rect(FPoint(0.f, 0.f), FSize(20.f, 10.f), 90.f);
	expectNear(rect.getCenter(), FPoint(-5.f, 10.f));
}

TEST(Circle, storesPositionAndRadius)
{
	const mgeShape::Circle<float> circle(FPoint(3.f, 4.f), 12.f);
	EXPECT_EQ(circle.getType(), SHAPE_TYPE::circle);
	EXPECT_EQ(circle.getPosition(), FPoint(3.f, 4.f));
	EXPECT_EQ(circle.getRadius(), 12.f);
	EXPECT_EQ(circle.getRotation(), 0.f);
}

