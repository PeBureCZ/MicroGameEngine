#include "gtest/gtest.h"

#include "ShapeInterpreter.h"
#include "layerDefinition.h"

namespace
{
	void expectNear(const sf::Vector2f& actual, const sf::Vector2f& expected, float tolerance = 1e-3f)
	{
		EXPECT_NEAR(actual.x, expected.x, tolerance);
		EXPECT_NEAR(actual.y, expected.y, tolerance);
	}

	MgeVertices<float> makeRectangle(FPoint position, FSize size, float rotation = 0.f, MgeColor color = MgeColor(10, 20, 30, 40))
	{
		return MgeVertices<float>(mgeShape::Rectangle<float>(position, size, rotation), color);
	}
}

TEST(RotatePoint, quarterTurns)
{
	constexpr float HALF_PI = 3.14159265f / 2.f;
	expectNear(rotatePoint(sf::Vector2f(1.f, 0.f), HALF_PI), sf::Vector2f(0.f, 1.f));
	expectNear(rotatePoint(sf::Vector2f(0.f, 1.f), HALF_PI), sf::Vector2f(-1.f, 0.f));
	expectNear(rotatePoint(sf::Vector2f(3.f, 4.f), 0.f), sf::Vector2f(3.f, 4.f));
}

TEST(ShapeInterpreter, rectangleBecomesTwoTriangles)
{
	sf::VertexArray batch;
	ShapeInterpreter::convertRectangleToVertices(makeRectangle(FPoint(10.f, 20.f), FSize(30.f, 40.f)), batch);

	ASSERT_EQ(batch.getVertexCount(), 6u);
	EXPECT_EQ(batch.getPrimitiveType(), sf::PrimitiveType::Triangles);

	//corners: top-left, top-right, bottom-right | top-left, bottom-right, bottom-left
	expectNear(batch[0].position, sf::Vector2f(10.f, 20.f));
	expectNear(batch[1].position, sf::Vector2f(40.f, 20.f));
	expectNear(batch[2].position, sf::Vector2f(40.f, 60.f));
	expectNear(batch[3].position, sf::Vector2f(10.f, 20.f));
	expectNear(batch[4].position, sf::Vector2f(40.f, 60.f));
	expectNear(batch[5].position, sf::Vector2f(10.f, 60.f));
}

TEST(ShapeInterpreter, rectangleUsesShapeColor)
{
	sf::VertexArray batch;
	ShapeInterpreter::convertRectangleToVertices(makeRectangle(FPoint(), FSize(1.f, 1.f), 0.f, MgeColor(1, 2, 3, 4)), batch);
	for (size_t i = 0; i < batch.getVertexCount(); ++i)
		EXPECT_EQ(batch[i].color, sf::Color(1, 2, 3, 4));
}

TEST(ShapeInterpreter, rotationPivotIsTopLeft)
{
	sf::VertexArray batch;
	ShapeInterpreter::convertRectangleToVertices(makeRectangle(FPoint(10.f, 10.f), FSize(30.f, 10.f), 90.f), batch);

	ASSERT_EQ(batch.getVertexCount(), 6u);
	expectNear(batch[0].position, sf::Vector2f(10.f, 10.f)); //pivot stays
	expectNear(batch[1].position, sf::Vector2f(10.f, 40.f)); //width now points down
	expectNear(batch[2].position, sf::Vector2f(0.f, 40.f));
	expectNear(batch[5].position, sf::Vector2f(0.f, 10.f));  //height now points left
}

TEST(ShapeInterpreter, circleIsNotConvertedYet)
{
	sf::VertexArray batch;
	ShapeInterpreter::convertRectangleToVertices(MgeVertices<float>(mgeShape::Circle<float>(FPoint(), 5.f)), batch);
	EXPECT_EQ(batch.getVertexCount(), 0u);
}

TEST(ShapeInterpreter, batchOfRectangles)
{
	std::vector<MgeVertices<float>> shapes{ makeRectangle(FPoint(), FSize(1.f, 1.f)), makeRectangle(FPoint(5.f, 5.f), FSize(2.f, 2.f)) };
	const sf::VertexArray batch = ShapeInterpreter::convertRectanglesToVertices(shapes);
	ASSERT_EQ(batch.getVertexCount(), 12u);
	expectNear(batch[6].position, sf::Vector2f(5.f, 5.f));
	expectNear(batch[8].position, sf::Vector2f(7.f, 7.f));
}

TEST(MlVerticesObject, rescaleMultipliesPositions)
{
	MlVerticesObject object;
	object.m_batch.append(sf::Vertex(sf::Vector2f(2.f, 3.f)));
	object.m_batch.append(sf::Vertex(sf::Vector2f(-4.f, 10.f)));

	object.rescale(2.f, 0.5f);
	expectNear(object.m_batch[0].position, sf::Vector2f(4.f, 1.5f));
	expectNear(object.m_batch[1].position, sf::Vector2f(-8.f, 5.f));
}

TEST(MgeLayerObject, defaults)
{
	const MgeLayerObject object;
	EXPECT_EQ(object.zPosition, 0);
	EXPECT_EQ(object.m_layer, 0u);
	EXPECT_EQ(object.drawGroup, 0);
	EXPECT_TRUE(std::holds_alternative<MlVerticesObject>(object.data));
}
