#include "EventSystem.h"

namespace FOR_TESTING_ONLY
{
    void resetEventSystemInstance()
    {
        MAIN_THREAD_GUARD;
        getEventSystemInstance() = std::make_unique<MgeEventSystem>();
    }
}

std::unique_ptr<MgeEventSystem>& getEventSystemInstance()
{
    static std::unique_ptr<MgeEventSystem> instance = std::make_unique<MgeEventSystem>();
    return instance;
}

MgeEventSystem& getEventSystem()
{
    auto& instance = getEventSystemInstance();
    _ASSERT(instance && "Global event system is not initialized");
    if (!instance)
        throw std::runtime_error("Global event system is not initialized");
    return *instance;
}

void MgeEventSystem::doGcCheckIfCleenIsNeeded()
{
    if (++m_gcCheckCounter >= MgeEventSystemConstants::ES_GC_LIMIT) // prevent subscription from being endless added when no event is triggered
    {
        m_cv.notify_one();
        m_gcCheckCounter.exchange(0);
        m_needClean.store(true);
    }
}

