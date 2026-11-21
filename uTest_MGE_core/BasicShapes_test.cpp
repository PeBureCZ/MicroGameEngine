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
	//rotation pivot is the top-left corner (position)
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

TEST(MgeVertices, defaultIsRectangleWithBlackColor)
{
	MgeVertices<float> vertices;
	EXPECT_TRUE(std::holds_alternative<mgeShape::Rectangle<float>>(vertices.getShape()));
	const auto color = vertices.getColor();
	EXPECT_EQ(color.r, 0);
	EXPECT_EQ(color.a, 255);
}

TEST(MgeVertices, colorSetters)
{
	MgeVertices<float> vertices;
	vertices.setColor(1, 2, 3, 4);
	EXPECT_EQ(vertices.getColor().r, 1);
	EXPECT_EQ(vertices.getColor().g, 2);
	EXPECT_EQ(vertices.getColor().b, 3);
	EXPECT_EQ(vertices.getColor().a, 4);

	MgeColor newColor(200, 100, 50, 25);
	vertices.setColor(newColor);
	EXPECT_EQ(vertices.getColor().r, 200);
	EXPECT_EQ(vertices.getColor().a, 25);
}

TEST(MgeVertices, positionAndRotationForRectangle)
{
	MgeVertices<float> vertices(mgeShape::Rectangle<float>(FPoint(1.f, 1.f), FSize(5.f, 5.f)));
	EXPECT_EQ(vertices.getPosition(), FPoint(1.f, 1.f));

	vertices.setAbsoluteDrawablePosition(FPoint(9.f, 8.f));
	vertices.setRotation(33.f);
	EXPECT_EQ(vertices.getPosition(), FPoint(9.f, 8.f));
	EXPECT_EQ(vertices.getRotation(), 33.f);
}

TEST(MgeVertices, positionForCircle)
{
	MgeVertices<float> vertices(mgeShape::Circle<float>(FPoint(2.f, 3.f), 4.f), MgeColor(9, 9, 9));
	EXPECT_EQ(vertices.getPosition(), FPoint(2.f, 3.f));
	vertices.setAbsoluteDrawablePosition(FPoint(-1.f, -2.f));
	EXPECT_EQ(vertices.getPosition(), FPoint(-1.f, -2.f));
	EXPECT_EQ(vertices.getColor().r, 9);
}
