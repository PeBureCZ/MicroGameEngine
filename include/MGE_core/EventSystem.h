#pragma once

#include <optional>
#include <memory>
#include <thread>
#include <deque>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <functional>
#include <any>

#include "GlobalFunctions.h"

using ObserverTokenId = uint64_t;

namespace MgeEventSystemConstants
{
    constexpr size_t ES_GC_LIMIT = 1024; // Prevent unlimited subscription creation without a GC tick.
}

class EventDataHandler
{
public:
    template<typename T>
    EventDataHandler(T data)
        : m_type(T::mgeEventType),
        m_data(std::move(data))
    {
    }

    EventDataHandler()
    {
		m_type = 0;
        m_data = 0;
    }

    uint64_t getType() const
    { 
        return m_type;
    }

    EventDataHandler(EventDataHandler&&) = default;
    EventDataHandler& operator=(EventDataHandler&&) = default;
    EventDataHandler(const EventDataHandler&) = delete;
    EventDataHandler& operator=(const EventDataHandler&) = delete;

    //can return nullptr!
    template<typename T>
    [[nodiscard]] const T* get() const noexcept
    {
        _ASSERT(m_type == T::mgeEventType); // Event m_type/id mismatch
        return std::any_cast<T>(&m_data);
    }

private:
    uint64_t m_type;
    std::any m_data;
};

using Callback = std::function<void(const EventDataHandler&)>;

struct LifetimeToken
{
    std::weak_ptr<void> m_observerLifetime;

    [[nodiscard]] bool isAlive() const
    {
        return !m_observerLifetime.expired();
    }
};

struct ObserverLifetime
{
    struct AliveTag {};
    std::shared_ptr<void> alive = std::make_shared<AliveTag>();
};

struct Subscription
{
public:
    Subscription(const LifetimeToken& token, Callback&& function)
        : m_token(token), m_EventSystemCallback(std::move(function)) {
    }

    LifetimeToken m_token;
    Callback m_EventSystemCallback;
};

class MgeEventSystem
{
public:
    MgeEventSystem()
    {
        m_workerThread = std::thread([this] {eventSystemGarbageCollector(); });
    }

    [[nodiscard]] EventDataHandler pullEvent()
    {
        std::lock_guard<std::mutex> lock(m_eventSystemMutex);
        if (m_eventQueue.empty())
            return {};
        EventDataHandler event = std::move(m_eventQueue.front());
        m_eventQueue.pop_front();
        m_emptyEventQueue.store(m_eventQueue.empty());
        return event;
    }
    
    template<typename T>
    void pushEvent(T&& event)
    {
        std::lock_guard lock(m_eventSystemMutex);
        m_eventQueue.emplace_back(std::forward<T>(event));
        m_emptyEventQueue.store(false);
		m_cv.notify_one();
    }

    [[nodiscard]] bool isEmpty()
    {
		// Performance critical function - should be called frequently in the main app loop
        // use atomic variable to avoid locking mutex every time in release configuration
#ifdef _DEBUG
        std::lock_guard<std::mutex> lock(m_eventSystemMutex);
		_ASSERT(m_emptyEventQueue.load() == m_eventQueue.empty());
#endif
		return m_emptyEventQueue.load();
    }

    [[nodiscard]] size_t getEventCount() noexcept
    {
        std::lock_guard lock(m_eventSystemMutex);
        return m_eventQueue.size();
    }

    template<typename Event>
    void addEventSystemCallback(const LifetimeToken& token, Callback cb)
    {
        //WARNING: could be run in child thread!!
        std::lock_guard lock(m_subscriptionMutex);

		uint64_t eventType = Event::mgeEventType;
        m_subscriptions[eventType].push_back(std::make_shared<Subscription>(token, std::move(cb)));

        doGcCheckIfCleenIsNeeded(); // prevent subscription from being added without publishing an event
    }

    std::vector<std::shared_ptr<Subscription>> getCopyOfEventSystemCallbacks(const EventDataHandler& e)
    {
        MAIN_THREAD_GUARD;
        if (!mgeCore::isMainThread()) // Cannot copy EventSystemCallbacks from a worker thread because the GUI element could be destroyed during the EventSystemCallback.
            return {};

        std::lock_guard lock(m_subscriptionMutex);
        auto it = m_subscriptions.find(e.getType());
        if (it != m_subscriptions.end())
            return { it->second };
        return {};
    }

    void publishEvent(const EventDataHandler& e)
    {
        MAIN_THREAD_GUARD;
        if (!mgeCore::isMainThread()) // Cannot use EventSystemCallbacks from a worker thread because the GUI element could be destroyed during the EventSystemCallback.
            return;

        auto EventSystemCallbacks = getCopyOfEventSystemCallbacks(e);
        for (auto& sub : EventSystemCallbacks)
        {
            if (sub->m_token.isAlive())
            {
                try
                {
                    sub->m_EventSystemCallback(e); //could return nullptr if no data is avalaible in the event (valid state)
                }
#ifdef _DEBUG
                catch (const std::exception& e)
                {
                    _ASSERT(false);
                    [[maybe_unused]] auto err = e.what();
                }
#endif
                catch (...)
                {
                    _ASSERT(false);
                    // not used now....
                }
            }
            else
            {
                m_cv.notify_one();
                m_needClean.store(true); //for auto GC in non-blocking thread
            }
        }
    }

    void removeInvalidCallbacks()
    {
        _ASSERT(!mgeCore::isMainThread());
        std::lock_guard lock(m_subscriptionMutex);
        for (auto it = m_subscriptions.begin(); it != m_subscriptions.end(); )
        {
            auto& EventSystemCallbacks = it->second;

            EventSystemCallbacks.erase(std::remove_if(EventSystemCallbacks.begin(), EventSystemCallbacks.end(),
                [](const auto& sub)
                {
                    return sub->m_token.m_observerLifetime.expired();
                }), EventSystemCallbacks.end());

            if (EventSystemCallbacks.empty())
                it = m_subscriptions.erase(it);
            else
                ++it;
        }
    }

    void doGcCheckIfCleenIsNeeded();

    [[nodiscard]] bool canBeTerminated() const
    {
        return m_canBeterminated.load();
	}

    MgeEventSystem(MgeEventSystem&) = delete;
    MgeEventSystem(MgeEventSystem&&) = delete;
    MgeEventSystem operator=(MgeEventSystem&) = delete;
    MgeEventSystem operator=(MgeEventSystem&&) = delete;

    ~MgeEventSystem()
    {
        m_running.store(false);
        m_cv.notify_one();
        if (m_workerThread.joinable())
            m_workerThread.join();
    }

private:
	std::atomic<bool> m_emptyEventQueue{ true };
    std::thread m_workerThread;
    std::mutex m_eventSystemMutex;
    std::deque<EventDataHandler> m_eventQueue;
    std::mutex m_subscriptionMutex;
    std::unordered_map<uint64_t, std::vector<std::shared_ptr<Subscription>>> m_subscriptions;
    std::atomic<bool> m_running{ true };
    std::atomic<bool> m_canBeterminated{ false };
    std::atomic<size_t> m_gcCheckCounter = 0;
    std::atomic<bool> m_needClean = false; //ensure auto cleaning (GC)

    std::condition_variable m_cv;
    std::mutex m_waitMutex;
    
    void eventSystemGarbageCollector()
    {
        _ASSERT(!mgeCore::isMainThread());

        std::unique_lock lock(m_waitMutex);

        while (m_running.load())
        {
            m_cv.wait(lock, [this]
                { return !m_running || m_needClean; });

            if (!m_running)
                break;

            lock.unlock();

            if (m_needClean.exchange(false)) //garbage collector
                removeInvalidCallbacks();

            lock.lock();
        }
        m_canBeterminated.store(true);
    }
};

#ifdef MGE_TESTING
// For unit tests only, to reset the event system instance.
namespace FOR_TESTING_ONLY
{
    void resetEventSystemInstance();
}
#endif

// Allows accessing the event system from anywhere in the code.
// Only one instance is created by default.
// The instance can be recreated (e.g. for unit tests).
std::unique_ptr<MgeEventSystem>& getEventSystemInstance();
MgeEventSystem& getEventSystem();

class ObserverTokens
{
public:
    ObserverTokens() = default;

    template<typename Event, typename Function>
    ObserverTokenId addToken(Function&& f)
    {
        Callback cb =
            [func = std::forward<Function>(f)](const EventDataHandler& e)
            {
                auto* event = e.get<Event>();
                _ASSERT(event); //this should not happen! (check if event id is unique)
                if (event)
                    func(*event);
            };

        auto lifetime = std::make_shared<ObserverLifetime>();
        LifetimeToken observer{ lifetime->alive };

        const ObserverTokenId id = m_nextId++;
        getEventSystem().addEventSystemCallback<Event>(observer, std::move(cb));
        m_lifetimes.emplace(id, std::move(lifetime));
        return id;
    }

    [[nodiscard]] size_t getTokenCount() const
    {
        MAIN_THREAD_GUARD;
        return m_lifetimes.size();
	}

    void removeAllTokens()
    {
        MAIN_THREAD_GUARD;
        m_lifetimes.clear();
    }

    bool removeToken(ObserverTokenId id)
    {
        MAIN_THREAD_GUARD;
        return m_lifetimes.erase(id) > 0; // weak_ptr expires -> skipped in publishEvent, collected by GC
    }

private:
    std::unordered_map<ObserverTokenId, std::shared_ptr<ObserverLifetime>> m_lifetimes;
    ObserverTokenId m_nextId = 1;
};