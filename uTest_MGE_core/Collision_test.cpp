#include "gtest/gtest.h"

#include <memory>
#include <unordered_set>

#include "CollisionHandler.h"
#include "Trigger.h"

namespace
{
	using Rect = mgeShape::Rectangle<float>;
	using Circle = mgeShape::Circle<float>;

	/**restores the global cell size after each test*/
	class CollisionSystemTest : public ::testing::Test
	{
	protected:
		void SetUp() override { m_savedCellSize = CollisionSystem::getCellSize(); }
		void TearDown() override { CollisionSystem::setCellSize(m_savedCellSize); }
	private:
		mgeType::Size<size_t> m_savedCellSize;
	};

	struct DummyOwner
	{
		int id = 0;
	};
}

// ---------- Trigger: rectangle ----------

TEST(Trigger, typeFollowsShape)
{
	EXPECT_EQ(Trigger<float>(true, Rect(FPoint(), FSize(1.f, 1.f))).getType(), SHAPE_TYPE::box);
	EXPECT_EQ(Trigger<float>(true, Circle(FPoint(), 1.f)).getType(), SHAPE_TYPE::circle);
}

TEST(Trigger, rectangleContainsPointsIncludingEdges)
{
	const Trigger<float> trigger(true, Rect(FPoint(10.f, 10.f), FSize(20.f, 10.f)));
	EXPECT_TRUE(trigger.isPointInside(FPoint(15.f, 15.f)));
	EXPECT_TRUE(trigger.isPointInside(FPoint(10.f, 10.f))); //top-left corner
	EXPECT_TRUE(trigger.isPointInside(FPoint(30.f, 20.f))); //bottom-right corner
	EXPECT_FALSE(trigger.isPointInside(FPoint(9.9f, 15.f)));
	EXPECT_FALSE(trigger.isPointInside(FPoint(31.f, 15.f)));
	EXPECT_FALSE(trigger.isPointInside(FPoint(15.f, 21.f)));
}

TEST(Trigger, disabledTriggerContainsNothing)
{
	Trigger<float> trigger(false, Rect(FPoint(0.f, 0.f), FSize(10.f, 10.f)));
	EXPECT_FALSE(trigger.getEnabled());
	EXPECT_FALSE(trigger.isPointInside(FPoint(5.f, 5.f)));

	trigger.setEnabled(true);
	EXPECT_TRUE(trigger.isPointInside(FPoint(5.f, 5.f)));
}

TEST(Trigger, rotatedRectangleRotatesAroundTopLeft)
{
	//20x10 box rotated by 90 deg covers x in [-10, 0], y in [0, 20]
	Trigger<float> trigger(true, Rect(FPoint(0.f, 0.f), FSize(20.f, 10.f)));
	trigger.setRotation(90.f);
	EXPECT_FLOAT_EQ(trigger.getRotation(), 90.f);
	EXPECT_TRUE(trigger.isPointInside(FPoint(-5.f, 15.f)));
	EXPECT_FALSE(trigger.isPointInside(FPoint(5.f, 5.f))); //inside the unrotated box only
}

TEST(Trigger, setAbsolutePositionMovesShape)
{
	Trigger<float> trigger(true, Rect(FPoint(0.f, 0.f), FSize(10.f, 10.f)));
	trigger.setAbsolutePosition(FPoint(100.f, 100.f));
	EXPECT_EQ(trigger.getAbsolutePosition(), FPoint(100.f, 100.f));
	EXPECT_TRUE(trigger.isPointInside(FPoint(105.f, 105.f)));
	EXPECT_FALSE(trigger.isPointInside(FPoint(5.f, 5.f)));
}

TEST(Trigger, rescaleFloatBox)
{
	Trigger<float> trigger(true, Rect(FPoint(0.f, 0.f), FSize(10.f, 20.f)));
	trigger.rescaleShape(2.0, 0.5);
	EXPECT_EQ(std::get<Rect>(trigger.getShape()).getSize(), FSize(20.f, 10.f));
}

TEST(Trigger, rescaleIntBoxKeepsFractionalScale)
{
	auto sizeOf = [](const Trigger<int>& trigger)
		{ return std::get<mgeShape::Rectangle<int>>(trigger.getShape()).getSize(); };

	Trigger<int> trigger(true, mgeShape::Rectangle<int>(IPoint(0, 0), ISize(90, 60)));
	trigger.rescaleShape(1.0, 0.5); //would be truncated to 0 when the scale is cast to int
	EXPECT_EQ(sizeOf(trigger), ISize(90, 30));
	EXPECT_TRUE(trigger.isPointInside(IPoint(45, 15)));

	trigger.rescaleShape(1.5, 2.0);
	EXPECT_EQ(sizeOf(trigger), ISize(135, 60));
}

TEST(Trigger, setNewShapeReplacesShape)
{
	Trigger<float> trigger(true, Rect(FPoint(0.f, 0.f), FSize(1.f, 1.f)));
	trigger.setNewShape(Circle(FPoint(50.f, 50.f), 5.f));
	EXPECT_EQ(trigger.getType(), SHAPE_TYPE::circle);
	EXPECT_TRUE(trigger.isPointInside(FPoint(53.f, 54.f)));
}

TEST(Trigger, blockingAndChannels)
{
	Trigger<float> trigger(true, Rect(FPoint(), FSize(1.f, 1.f)));
	EXPECT_TRUE(trigger.getBlocking()); //blocking by default
	trigger.setIsBlocking(false);
	EXPECT_FALSE(trigger.getBlocking());

	EXPECT_TRUE(trigger.getBlockChannels().empty());
	trigger.setBlockChannels({ 1, 3 });
	EXPECT_EQ(trigger.getBlockChannels(), (std::vector<int>{ 1, 3 }));
}

// ---------- Trigger: circle ----------

TEST(Trigger, circleContainsPointsInsideRadius)
{
	const Trigger<float> trigger(true, Circle(FPoint(0.f, 0.f), 5.f));
	EXPECT_TRUE(trigger.isPointInside(FPoint(0.f, 0.f)));
	EXPECT_TRUE(trigger.isPointInside(FPoint(3.f, 4.f))); //exactly on the edge
	EXPECT_FALSE(trigger.isPointInside(FPoint(3.f, 4.1f)));
	EXPECT_FALSE(trigger.isPointInside(FPoint(-6.f, 0.f)));
}

// ---------- CellId / CollisionSystem ----------

TEST(CellId, equalityAndHash)
{
	EXPECT_TRUE(CellId(1, 2) == CellId(1, 2));
	EXPECT_TRUE(CellId(1, 2) != CellId(2, 1));

	std::unordered_set<CellId> cells{ CellId(1, 2), CellId(1, 2), CellId(2, 1) };
	EXPECT_EQ(cells.size(), 2u);
}

TEST_F(CollisionSystemTest, cellSizeCanBeChanged)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 50));
	EXPECT_EQ(CollisionSystem::getCellSize(), (mgeType::Size<size_t>(100, 50)));
}

TEST_F(CollisionSystemTest, positiveCoordinatesMapToCells)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 50));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(0.f, 0.f)), CellId(0, 0));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(99.f, 49.f)), CellId(0, 0));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(100.f, 50.f)), CellId(1, 1));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(250.f, 120.f)), CellId(2, 2));
}

TEST_F(CollisionSystemTest, negativeCoordinatesMapToNegativeCells)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(-1.f, -1.f)), CellId(-1, -1));
	EXPECT_EQ(CollisionSystem::getCellIdForPosition(FPoint(-150.f, 50.f)), CellId(-2, 0));
	EXPECT_NE(CollisionSystem::getCellIdForPosition(FPoint(-1.f, 0.f)),
		CollisionSystem::getCellIdForPosition(FPoint(1.f, 0.f)));
}

// ---------- CollisionComponent ----------
TEST_F(CollisionSystemTest, componentOriginIsAverageOfTriggerCenters)
{
	CollisionComponent<DummyOwner> component(DummyOwner{ 7 });
	component.addTrigger(std::make_shared<Trigger<float>>(true, Rect(FPoint(0.f, 0.f), FSize(20.f, 20.f))));   //center 10,10
	component.addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(30.f, 10.f), 5.f)));              //center 30,10

	EXPECT_EQ(component.getOwner().id, 7);
	EXPECT_EQ(component.getTriggers().size(), 2u);
	EXPECT_EQ(component.getOrigin(), FPoint(20.f, 10.f));
}

TEST_F(CollisionSystemTest, componentBoundCircleCoversRectangle)
{
	CollisionComponent<DummyOwner> component(DummyOwner{});
	component.addTrigger(std::make_shared<Trigger<float>>(true, Rect(FPoint(0.f, 0.f), FSize(6.f, 8.f))));

	//origin is the center (3,4), farthest corner is 5 away
	EXPECT_EQ(component.getOrigin(), FPoint(3.f, 4.f));
	EXPECT_NEAR(component.getBoundTriggerRadius(), 5.f, 1e-4f);
	EXPECT_TRUE(component.getIsBlocking());
	EXPECT_EQ(component.getBoundTrigger().getType(), SHAPE_TYPE::circle);
}

TEST_F(CollisionSystemTest, componentWithOnlyDisabledTriggersIsNotBlocking)
{
	CollisionComponent<DummyOwner> component(DummyOwner{});
	component.addTrigger(std::make_shared<Trigger<float>>(false, Rect(FPoint(0.f, 0.f), FSize(6.f, 8.f))));
	EXPECT_FALSE(component.getIsBlocking());
	EXPECT_FLOAT_EQ(component.getBoundTriggerRadius(), 0.f);
}

TEST_F(CollisionSystemTest, componentCollectsUniqueChannels)
{
	CollisionComponent<DummyOwner> component(DummyOwner{});
	auto first = std::make_shared<Trigger<float>>(true, Circle(FPoint(), 1.f));
	first->setBlockChannels({ 1, 2 });
	auto second = std::make_shared<Trigger<float>>(true, Circle(FPoint(), 1.f));
	second->setBlockChannels({ 2, 3 });

	component.addTrigger(first);
	component.addTrigger(second);
	EXPECT_EQ(component.getCollideChannels(), (std::vector<int>{ 1, 2, 3 }));
}

TEST_F(CollisionSystemTest, componentInsideOneCellOccupiesOnlyThatCell)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionComponent<DummyOwner> component(DummyOwner{});
	component.addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(150.f, 150.f), 10.f)));

	EXPECT_EQ(component.getOccupiedCells(), (std::vector<CellId>{ CellId(1, 1) }));
	EXPECT_FALSE(component.getOverlapingCells());
}

TEST_F(CollisionSystemTest, componentOnCellBorderOccupiesNeighbourCells)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionComponent<DummyOwner> component(DummyOwner{});
	component.addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(195.f, 150.f), 10.f)));

	const auto& cells = component.getOccupiedCells();
	ASSERT_EQ(cells.size(), 2u);
	EXPECT_EQ(cells[0], CellId(1, 1));
	EXPECT_EQ(cells[1], CellId(2, 1));
	EXPECT_TRUE(component.getOverlapingCells());
}

TEST_F(CollisionSystemTest, setOriginRecalculatesCellsOnRequest)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionComponent<DummyOwner> component(DummyOwner{});
	component.addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(50.f, 50.f), 1.f)));
	ASSERT_EQ(component.getOccupiedCells().front(), CellId(0, 0));

	component.setOrigin(FPoint(350.f, 450.f), false);
	EXPECT_EQ(component.getOccupiedCells().front(), CellId(0, 0)); //not recalculated
	component.setOrigin(FPoint(350.f, 450.f), true);
	EXPECT_EQ(component.getOccupiedCells().front(), CellId(3, 4));
}

// ---------- CollisionChannel / CollisionHandler ----------

TEST_F(CollisionSystemTest, channelStoresElementsPerCell)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionChannel<DummyOwner> channel(5);
	EXPECT_EQ(channel.getChannelId(), 5);

	auto component = std::make_shared<CollisionComponent<DummyOwner>>(DummyOwner{});
	component->addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(150.f, 250.f), 1.f)));
	channel.addElement(component);

	EXPECT_EQ(channel.getElementsFromCell(CellId(1, 2)).size(), 1u);
	EXPECT_EQ(channel.copyElementsFromCell(CellId(1, 2)).front(), component);
	EXPECT_TRUE(channel.getElementsFromCell(CellId(0, 0)).empty());
	EXPECT_TRUE(channel.copyElementsFromCell(CellId(9, 9)).empty());
}

TEST_F(CollisionSystemTest, channelRemovesElementFromAllItsCells)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionChannel<DummyOwner> channel(1);

	auto component = std::make_shared<CollisionComponent<DummyOwner>>(DummyOwner{});
	component->addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(195.f, 150.f), 10.f)));
	for (const auto& cell : component->getOccupiedCells())
		channel.addElement(component, cell);

	EXPECT_EQ(channel.getElementsFromCell(CellId(1, 1)).size(), 1u);
	EXPECT_EQ(channel.getElementsFromCell(CellId(2, 1)).size(), 1u);

	channel.removeAllCells(component);
	EXPECT_TRUE(channel.getElementsFromCell(CellId(1, 1)).empty());
	EXPECT_TRUE(channel.getElementsFromCell(CellId(2, 1)).empty());
}

TEST_F(CollisionSystemTest, channelCellIdsForPositionIncludesNeighbours)
{
	CollisionSystem::setCellSize(mgeType::Size<size_t>(100, 100));
	CollisionChannel<DummyOwner> channel(1);
	EXPECT_TRUE(channel.getCellIdsForPosition(FPoint(150.f, 150.f), 10.f).empty()); //no element in the central cell

	auto component = std::make_shared<CollisionComponent<DummyOwner>>(DummyOwner{});
	component->addTrigger(std::make_shared<Trigger<float>>(true, Circle(FPoint(150.f, 150.f), 1.f)));
	channel.addElement(component);

	EXPECT_EQ(channel.getCellIdsForPosition(FPoint(150.f, 150.f), 10.f), (std::vector<CellId>{ CellId(1, 1) }));
	EXPECT_EQ(channel.getCellIdsForPosition(FPoint(195.f, 105.f), 10.f),
		(std::vector<CellId>{ CellId(1, 1), CellId(1, 0), CellId(2, 0), CellId(2, 1) }));
}

TEST(CollisionHandler, channelsCanBeAddedAndWiped)
{
	CollisionHandler<DummyOwner> handler;
	EXPECT_EQ(handler.getChannelSize(), 0u);
	handler.addCollisionChannel(1);
	handler.addCollisionChannel(2);
	EXPECT_EQ(handler.getChannelSize(), 2u);
	handler.wipeAll();
	EXPECT_EQ(handler.getChannelSize(), 0u);
}
