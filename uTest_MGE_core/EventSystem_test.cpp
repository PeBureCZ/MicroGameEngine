#include "gtest/gtest.h"

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "EventSystem.h"
#include "GlobalEvents.h"

#include "../uTest_common/MgeTestEnvironment.h"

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

	//dedicated m_type for tests that inspect the subscription map (no other test uses it)
	struct PingEvent
	{
		MGE_EVENT_TYPE = MgeEventType::lastMgeReserved + 1003;
	};

	//used only by the GC test, so the subscription count for it is exact
	struct GcEvent
	{
		MGE_EVENT_TYPE = MgeEventType::lastMgeReserved + 1005;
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

	/**waits until pred() is true, at most timeout; returns the last pred() result*/
	template<typename Pred>
	bool waitFor(Pred pred, std::chrono::milliseconds timeout = std::chrono::seconds(2))
	{
		const auto deadline = std::chrono::steady_clock::now() + timeout;
		size_t counter = 0;
		while (!pred() && ++counter <= 100)
		{
			if (std::chrono::steady_clock::now() >= deadline)
				return pred();
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		return counter <= 100;
	}

	[[nodiscard]] bool resetEventSystem_local()
	{
#ifdef MGE_TESTING
		FOR_TESTING_ONLY::resetEventSystemInstance();
		return true;
#else
		return false;
#endif
	}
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

TEST(EventDataHandler, moveTransfersTypeAndData)
{
	EventDataHandler source(TextEvent{ "moved" });
	EventDataHandler target(std::move(source));
	EXPECT_EQ(target.getType(), TextEvent::mgeEventType);
	const TextEvent* data = target.get<TextEvent>();
	ASSERT_NE(data, nullptr);
	EXPECT_EQ(data->m_text, "moved");
}

TEST(EventDataHandler, wrongTypeGetReturnsNullAndAsserts)
{
	const EventDataHandler handler(NumberEvent{ 3 });
	EXPECT_MGE_ASSERT(EXPECT_EQ(handler.get<TextEvent>(), nullptr));
}

TEST(EventDataHandler, defaultHandlerGetReturnsNullAndAsserts)
{
	const EventDataHandler handler;
	EXPECT_MGE_ASSERT(EXPECT_EQ(handler.get<NumberEvent>(), nullptr));
}

TEST(EventSystemTest, queueIsFifo)
{
	EXPECT_TRUE(resetEventSystem_local());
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

TEST(EventSystemTest, pullFromEmptyQueueReturnsEmptyEvent)
{
	EXPECT_TRUE(resetEventSystem_local());
	EXPECT_EQ(getEventSystem().pullEvent().getType(), 0u);
}

TEST(EventSystemTest, eventsCanBePushedFromWorkerThread)
{
	EXPECT_TRUE(resetEventSystem_local());
	std::thread worker([] { getEventSystem().pushEvent(NumberEvent{ 42 }); });
	worker.join();
	auto& events = getEventSystem();
	ASSERT_EQ(events.getEventCount(), 1);
	EXPECT_EQ(events.pullEvent().get<NumberEvent>()->m_value, 42);
}

TEST(EventSystemTest, concurrentPushesAreAllQueued)
{
	EXPECT_TRUE(resetEventSystem_local());
	auto& events = getEventSystem();
	constexpr int THREADS = 4;
	constexpr int PER_THREAD = 250;

	std::vector<std::thread> workers;
	for (int t = 0; t < THREADS; ++t)
		workers.emplace_back([&events]
		{
			for (int i = 0; i < PER_THREAD; ++i)
				events.pushEvent(NumberEvent{ i });
		});
	for (auto& worker : workers)
		worker.join();

	EXPECT_EQ(events.getEventCount(), static_cast<size_t>(THREADS * PER_THREAD));
	EXPECT_FALSE(events.isEmpty());
}

// ---------- subscriptions ----------

TEST(EventSystemTest, publishCallsSubscribersOfThatTypeOnly)
{
	EXPECT_TRUE(resetEventSystem_local());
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

TEST(EventSystemTest, queuedEventsAreDeliveredWhenPublished)
{
	EXPECT_TRUE(resetEventSystem_local());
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

TEST(EventSystemTest, subscribersAreCalledInRegistrationOrder)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	std::vector<int> order;
	tokens.addToken<PingEvent>([&order](const PingEvent&) { order.push_back(1); });
	tokens.addToken<PingEvent>([&order](const PingEvent&) { order.push_back(2); });
	tokens.addToken<PingEvent>([&order](const PingEvent&) { order.push_back(3); });

	getEventSystem().publishEvent(EventDataHandler(PingEvent{}));

	EXPECT_EQ(order, (std::vector<int>{ 1, 2, 3 }));
}

TEST(EventSystemTest, removedTokenStopsDelivery)
{
	EXPECT_TRUE(resetEventSystem_local());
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

TEST(EventSystemTest, removeAllTokensStopsDelivery)
{
	EXPECT_TRUE(resetEventSystem_local());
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

TEST(EventSystemTest, destroyedObserverIsNotCalled)
{
	EXPECT_TRUE(resetEventSystem_local());
	int calls = 0;
	{
		ObserverTokens tokens;
		tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });
	} //tokens destroyed -> subscription expires

	getEventSystem().publishEvent(EventDataHandler(NumberEvent{}));
	EXPECT_EQ(calls, 0);
}

// the lifetime is checked when the callback's turn comes, not when the copy is taken:
// a token removed by an earlier callback is skipped within the same publish
TEST(EventSystemTest, tokenRemovedDuringPublishIsSkippedInSamePublish)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	ObserverTokenId secondId = 0;
	int firstCalls = 0;
	int secondCalls = 0;
	tokens.addToken<PingEvent>([&](const PingEvent&)
	{
		++firstCalls;
		EXPECT_TRUE(tokens.removeToken(secondId));
	});
	secondId = tokens.addToken<PingEvent>([&secondCalls](const PingEvent&) { ++secondCalls; });

	getEventSystem().publishEvent(EventDataHandler(PingEvent{}));

	EXPECT_EQ(firstCalls, 1);
	EXPECT_EQ(secondCalls, 0);
}

// an exception in one callback is swallowed (asserts in Debug) and does not stop the others
TEST(EventSystemTest, throwingCallbackDoesNotStopOtherSubscribers)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	int calls = 0;
	tokens.addToken<PingEvent>([](const PingEvent&) { throw std::runtime_error("boom"); });
	tokens.addToken<PingEvent>([&calls](const PingEvent&) { ++calls; });

	EXPECT_MGE_ASSERT(getEventSystem().publishEvent(EventDataHandler(PingEvent{})));
	EXPECT_EQ(calls, 1);
}

// ---------- thread affinity ----------

// publishEvent is main-thread only: on a worker thread it asserts and does nothing
TEST(EventSystemTest, publishFromWorkerThreadIsIgnored)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	int calls = 0;
	tokens.addToken<NumberEvent>([&calls](const NumberEvent&) { ++calls; });

	std::thread worker([&]
	{
		EXPECT_MGE_ASSERT(getEventSystem().publishEvent(EventDataHandler(NumberEvent{ 1 })));
	});
	worker.join();

	EXPECT_EQ(calls, 0);
}

// getCopyOfEventSystemCallbacks is main-thread only: on a worker thread it asserts and returns {}
TEST(EventSystemTest, getCallbacksFromWorkerThreadReturnsEmpty)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	tokens.addToken<NumberEvent>([](const NumberEvent&) {});

	std::vector<std::shared_ptr<Subscription>> fromWorker;
	std::thread worker([&]
	{
		EXPECT_MGE_ASSERT(fromWorker = getEventSystem().getCopyOfEventSystemCallbacks(EventDataHandler(NumberEvent{})));
	});
	worker.join();

	EXPECT_TRUE(fromWorker.empty());
	//the same call on the main thread still sees the subscription
	EXPECT_FALSE(getEventSystem().getCopyOfEventSystemCallbacks(EventDataHandler(NumberEvent{})).empty());
}

TEST(EventSystemTest, deadSubscriptionsAreCollectedAfterPublish)
{
	EXPECT_TRUE(resetEventSystem_local());
	constexpr size_t SUBSCRIPTION_ADDED = MgeEventSystemConstants::ES_GC_LIMIT * 3;
	for (size_t i = 0; ++i <= SUBSCRIPTION_ADDED;)
	{
		ObserverTokens tokens;
		tokens.addToken<GcEvent>([](const GcEvent&) {});
	} // 'SUBSCRIPTION_ADDED' tokens destroyed -> subscription expired, and GC remove some of them

	const bool afterGcClear = waitFor([]
		{
			return getEventSystem().getCopyOfEventSystemCallbacks(
				EventDataHandler(GcEvent{})).size() <= MgeEventSystemConstants::ES_GC_LIMIT;
		});
	EXPECT_TRUE(afterGcClear);

	getEventSystem().publishEvent(EventDataHandler(GcEvent{})); //wakes the GC thread

	const bool collected = waitFor([]
	{
		return getEventSystem().getCopyOfEventSystemCallbacks(EventDataHandler(GcEvent{})).empty();
	});
	EXPECT_TRUE(collected);
}

// ---------- ObserverTokens ----------

TEST(EventSystemTest, tokenIdsAreUniqueAndIncrementing)
{
	EXPECT_TRUE(resetEventSystem_local());
	ObserverTokens tokens;
	const auto first = tokens.addToken<NumberEvent>([](const NumberEvent&) {});
	const auto second = tokens.addToken<TextEvent>([](const TextEvent&) {});

	EXPECT_EQ(first, 1u);
	EXPECT_EQ(second, 2u);
	EXPECT_EQ(tokens.getTokenCount(), 2u);
	EXPECT_FALSE(tokens.removeToken(9999u)); //unknown id
}

// ---------- global instance ----------

TEST(EventSystemInstance, getEventSystemReturnsSameSingleton)
{
	EXPECT_TRUE(resetEventSystem_local());
	EXPECT_TRUE(getEventSystemInstance() != nullptr);
	EXPECT_EQ(&getEventSystem(), &getEventSystem());
	EXPECT_EQ(&getEventSystem(), getEventSystemInstance().get());
}

TEST(EventSystemInstance, runningInstanceCannotBeTerminated)
{
	EXPECT_TRUE(resetEventSystem_local());
	EXPECT_FALSE(getEventSystem().canBeTerminated());
}

TEST(EventSystemTest, testingOnlyResetCreatesFreshInstance)
{
	ObserverTokens tokens;
	int calls = 0;
	tokens.addToken<NumberEvent>([&calls](const NumberEvent& e) { calls += e.m_value; });

	const auto* before = &getEventSystem();
	EXPECT_TRUE(resetEventSystem_local());
	ASSERT_NE(&getEventSystem(), before); //really a new instance
	EXPECT_TRUE(getEventSystem().isEmpty());
	EXPECT_EQ(getEventSystem().getEventCount(), 0u);
	EXPECT_FALSE(getEventSystem().canBeTerminated());

	//subscriptions of the old instance died with it
	getEventSystem().publishEvent(EventDataHandler(NumberEvent{ 5 }));
	EXPECT_EQ(calls, 0);

	//the fresh instance accepts and delivers new subscriptions
	ObserverTokens freshTokens;
	freshTokens.addToken<NumberEvent>([&calls](const NumberEvent& e) { calls += e.m_value; });
	getEventSystem().publishEvent(EventDataHandler(NumberEvent{ 5 }));
	EXPECT_EQ(calls, 5);
}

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
