#include "gtest/gtest.h"

#include <unordered_map>

#include "GraphicDependencies.h"
#include "MlEvent.h"
#include "EventSystem.h"

// ---------- TextureId ----------

TEST(TextureId, defaultIsEmpty)
{
	const TextureId id;
	EXPECT_TRUE(id.getPath().empty());
}

TEST(TextureId, utf8AndWidePathsAreEqual)
{
	const TextureId fromUtf8(std::string("textures/\xC5\xBElut\xC3\xA1.png")); //"zluta" with Czech diacritics
	const TextureId fromWide(std::wstring(L"textures/žlutá.png"));
	EXPECT_TRUE(fromUtf8 == fromWide);
	EXPECT_TRUE(fromUtf8 == std::wstring(L"textures/žlutá.png"));
	EXPECT_TRUE(fromUtf8 == L"textures/žlutá.png");
	EXPECT_FALSE(fromUtf8 == TextureId(std::wstring(L"other.png")));
}

TEST(TextureId, filesystemPath)
{
	const TextureId id(std::wstring(L"assets/image.png"));
	EXPECT_EQ(id.getFilesystemPath().filename().wstring(), L"image.png");
	EXPECT_EQ(id.getFilesystemPath().extension().wstring(), L".png");
}

TEST(TextureId, usableAsHashMapKey)
{
	std::unordered_map<TextureId, int> textures;
	textures[TextureId(std::string("a.png"))] = 1;
	textures[TextureId(std::wstring(L"a.png"))] = 2; //same key
	textures[TextureId(std::string("b.png"))] = 3;

	EXPECT_EQ(textures.size(), 2u);
	EXPECT_EQ(textures.at(TextureId(std::string("a.png"))), 2);
	EXPECT_EQ(std::hash<TextureId>{}(TextureId(std::string("a.png"))), std::hash<TextureId>{}(TextureId(std::wstring(L"a.png"))));
}

// ---------- layers ----------

TEST(GraphicItemLayer, drawOrder)
{
	EXPECT_LT(GraphicItemLayer::UNRENDERED_LAYER, GraphicItemLayer::BOTTOM_LAYER);
	EXPECT_LT(GraphicItemLayer::BOTTOM_LAYER, GraphicItemLayer::GUI_LAYER);
	EXPECT_LT(GraphicItemLayer::GUI_LAYER, GraphicItemLayer::WINDOW_LAYER);
	EXPECT_LT(GraphicItemLayer::WINDOW_LAYER, GraphicItemLayer::DEFAULT_LAYER);
	EXPECT_LT(GraphicItemLayer::DEFAULT_LAYER, GraphicItemLayer::TOP_LAYER);
}

// ---------- ML events ----------

TEST(MouseClick, constructors)
{
	const MouseClick fromCoordinates(10, 20, PRESSED, MlEventTypeEnum::MouseLeftClick);
	EXPECT_EQ(fromCoordinates.clickPosition, IPoint(10, 20));
	EXPECT_TRUE(fromCoordinates.pressed);
	EXPECT_EQ(fromCoordinates.getType(), MlEventTypeEnum::MouseLeftClick);

	const MouseClick fromPoint(IPoint(-3, 4), RELEASED, MlEventTypeEnum::MouseRightClick);
	EXPECT_EQ(fromPoint.clickPosition, IPoint(-3, 4));
	EXPECT_FALSE(fromPoint.pressed);
	EXPECT_EQ(fromPoint.getType(), MlEventTypeEnum::MouseRightClick);
}

TEST(MlEvents, eventTypesAreDistinct)
{
	const std::vector<uint64_t> ids{ MouseClick::mgeEventType, WheelScroll::mgeEventType, AppTermination::mgeEventType, AppCloseRequest::mgeEventType };
	for (size_t i = 0; i < ids.size(); ++i)
		for (size_t j = i + 1; j < ids.size(); ++j)
			EXPECT_NE(ids[i], ids[j]);
}

TEST(MlEvents, travelThroughEventSystem)
{
	auto& events = getEventSystem();
	while (!events.isEmpty())
		(void)events.pullEvent();

	ObserverTokens tokens;
	IPoint clicked;
	int wheel = 0;
	tokens.addToken<MouseClick>([&clicked](const MouseClick& e) { clicked = e.clickPosition; });
	tokens.addToken<WheelScroll>([&wheel](const WheelScroll& e) { wheel += e.delta; });

	events.pushEvent(MouseClick(5, 6, PRESSED, MlEventTypeEnum::MouseLeftClick));
	events.pushEvent(WheelScroll(-2));
	events.pushEvent(WheelScroll(5));
	while (!events.isEmpty())
		events.publishEvent(events.pullEvent());

	EXPECT_EQ(clicked, IPoint(5, 6));
	EXPECT_EQ(wheel, 3);
}
