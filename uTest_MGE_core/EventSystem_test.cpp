#include "gtest/gtest.h"

#include <string>
#include <thread>
#include <vector>

#include "EventSystem.h"
#include "GlobalEvents.h"

namespace
{
	//test-only events, ids above the engine reserved range
	struct NumberEvent
	{
		MGE_EVENT_TYPE = MgeEventType::lastMgeReserved + 1001;
		int m_value = 0;
	};

	struct TextEvent
	{
		MGE_EVENT_TYPE = MgeEventType::lastMgeReserved + 1002;
		std::string m_text;
	};

	/**the event queue is global: start and finish every test with an empty queue*/
	class EventSystemTest : public ::testing::Test
	{
	protected:
		void SetUp() override { drain(); }
		void TearDown() override { drain(); }

		static void drain()
		{
			auto& events = getEventSystem();
			while (!events.isEmpty())
				(void)events.pullEvent();
		}
	};
}

// ---------- EventDataHandler ----------

TEST(EventDataHandler, defaultHasNoType)
{
	const EventDataHandler handler;
	EXPECT_EQ(handler.getType(), 0u);
}

TEST(EventDataHandler, storesTypeAndData)
{
	const EventDataHandler handler(TextEvent{ "hello" });
	EXPECT_EQ(handler.getType(), TextEvent::mgeEventType);
	const TextEvent* data = handler.get<TextEvent>();
	ASSERT_NE(data, nullptr);
	EXPECT_EQ(data->m_text, "hello");
}

// ---------- queue ----------

TEST_F(EventSystemTest, queueIsFifo)
{
	auto& events = getEventSystem();
	EXPECT_TRUE(events.isEmpty());

	events.pushEvent(NumberEvent{ 1 });
	events.pushEvent(NumberEvent{ 2 });
	events.pushEvent(TextEvent{ "three" });
	EXPECT_FALSE(events.isEmpty());
	EXPECT_EQ(events.getEventCount(), 3u);

	EXPECT_EQ(events.pullEvent().get<NumberEvent>()->m_value, 1);
	EXPECT_EQ(events.pullEvent().get<NumberEvent>()->m_value, 2);
	EXPECT_EQ(events.pullEvent().get<TextEvent>()->m_text, "three");
	EXPECT_TRUE(events.isEmpty());
	EXPECT_EQ(events.getEventCount(), 0u);
}

TEST_F(EventSystemTest, pullFromEmptyQueueReturnsEmptyEvent)
{
	EXPECT_EQ(getEventSystem().pullEvent().getType(), 0u);
}

TEST_F(EventSystemTest, eventsCanBePushedFromWorkerThread)
{
	std::thread worker([] { getEventSystem().pushEvent(NumberEvent{ 42 }); });
	worker.join();

	auto& events = getEventSystem();
	ASSERT_EQ(events.getEventCount(), 1u);
	EXPECT_EQ(events.pullEvent().get<NumberEvent>()->m_value, 42);
}

// ---------- subscriptions ----------

TEST_F(EventSystemTest, publishCallsSubscribersOfThatTypeOnly)
{
	ObserverTokens tokens;
	std::vector<int> numbers;
	std::vector<std::string> texts;
	tokens.addToken<NumberEvent>([&numbers](const NumberEvent& e) { numbers.push_back(e.m_value); });
	tokens.addToken<TextEvent>([&texts](const TextEvent& e) { texts.push_back(e.m_text); });

	auto& events = getEventSystem();
	events.publishEvent(EventDataHandler(NumberEvent{ 7 }));
	events.publishEvent(EventDataHandler(TextEvent{ "abc" }));
	events.publishEvent(EventDataHandler(NumberEvent{ 8 }));

	EXPECT_EQ(numbers, (std::vector<int>{ 7, 8 }));
	EXPECT_EQ(texts, (std::vector<std::string>{ "abc" }));
}

TEST_F(EventSystemTest, queuedEventsAreDeliveredWhenPublished)
{
	ObserverTokens tokens;
	int sum = 0;
	tokens.addToken<NumberEvent>([&sum](const NumberEvent& e) { sum += e.m_value; });

	auto& events = getEventSystem();
	events.pushEvent(NumberEvent{ 3 });
	events.pushEvent(NumberEvent{ 4 });
	while (!events.isEmpty())
		events.publishEvent(events.pullEvent());

	EXPECT_EQ(sum, 7);
}

TEST_F(EventSystemTest, removedTokenStopsDelivery)
{
	ObserverTokens tokens;
	int calls = 0;
	const auto id = tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });
	EXPECT_EQ(tokens.getTokenCount(), 1u);

	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 1);

	EXPECT_TRUE(tokens.removeToken(id));
	EXPECT_FALSE(tokens.removeToken(id)); //already removed
	EXPECT_EQ(tokens.getTokenCount(), 0u);

	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 1);
}

TEST_F(EventSystemTest, removeAllTokensStopsDelivery)
{
	ObserverTokens tokens;
	int calls = 0;
	tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });
	tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });
	EXPECT_EQ(tokens.getTokenCount(), 2u);

	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 2);

	tokens.removeAllTokens();
	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 2);
}

TEST_F(EventSystemTest, destroyedObserverIsNotCalled)
{
	int calls = 0;
	{
		ObserverTokens tokens;
		tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });
	} //tokens destroyed -> subscription expires

	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 0);
}

// ---------- LifetimeToken ----------

TEST(LifetimeToken, followsObserverLifetime)
{
	auto lifetime = std::make_shared<ObserverLifetime>();
	const LifetimeToken token{ lifetime->alive };
	EXPECT_TRUE(token.isAlive());
	lifetime.reset();
	EXPECT_FALSE(token.isAlive());
}

// ---------- global event types ----------

TEST(GlobalEvents, engineEventIdsAreBelowUserRange)
{
	EXPECT_LT(KeyPressEvent::mgeEventType, static_cast<uint64_t>(MgeEventType::lastMgeReserved));
	EXPECT_LT(TextKeyEnteredEvent::mgeEventType, static_cast<uint64_t>(MgeEventType::lastMgeReserved));
	EXPECT_NE(KeyPressEvent::mgeEventType, KeyReleaseEvent::mgeEventType);
	EXPECT_NE(ResizeWindowEvent::mgeEventType, CloseMgeWindowEvent::mgeEventType);
}

TEST(GlobalEvents, keyModifiersCombine)
{
	using MgeKeys::KeyModifier;
	const auto combined = KeyModifier::Shift | KeyModifier::Control;
	EXPECT_EQ(static_cast<uint8_t>(combined), 3u);
	EXPECT_EQ(static_cast<uint8_t>(combined | KeyModifier::Alt | KeyModifier::System), 15u);
	EXPECT_EQ(static_cast<uint8_t>(KeyModifier::None | KeyModifier::None), 0u);
}

TEST(GlobalEvents, keyEventDefaults)
{
	const KeyPressEvent press;
	EXPECT_EQ(press.m_key, MgeKeys::MgeKey::Unknown);
	EXPECT_EQ(press.m_modifiers, MgeKeys::KeyModifier::None);
	const FocusWidgetEvent focus;
	EXPECT_TRUE(focus.m_focus);
	EXPECT_TRUE(focus.m_widget.expired());
}
