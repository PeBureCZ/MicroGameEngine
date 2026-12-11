#include "MgeActor.h"

#include <algorithm>

constexpr size_t USE_BINARY_SEARCH_WITH_SIZE = 16;

namespace
{
	size_t g_maxChildCount = 1000;
}

const std::vector<MGE_COMPONENT>& MgeBasicActor::getComponents() const noexcept
{
	return m_components;
}

std::vector<MGE_COMPONENT>& MgeBasicActor::editComponents() noexcept
{
	return m_components;
}

MGE_COMPONENT MgeBasicActor::editComponent(uint64_t type) noexcept
{
	const auto& components = editComponents();

	if (getComponentCount() < USE_BINARY_SEARCH_WITH_SIZE)
	{
		for (auto& component : components)
		{
			if (component->getType() == type)
				return component;
		}
	}
	else
	{
		auto it = std::lower_bound(components.begin(), components.end(), type, [](const MGE_COMPONENT component, uint64_t type_id)
			{ return component->getType() < type_id; });

		if (it == components.end() || (*it)->getType() != type)
		{
			_ASSERT(false);
			return nullptr;
		}
		return *it;
	}
	return nullptr;
}

void MgeBasicActor::addComponent(MGE_COMPONENT newComponent)
{
	_ASSERT(newComponent);
	if (!newComponent)
		return;

	if (getComponentCount() + 1 == USE_BINARY_SEARCH_WITH_SIZE)
	{ //sort the vector before adding the new component
		m_components.push_back(newComponent);
		std::sort(m_components.begin(), m_components.end(), [](const MGE_COMPONENT component1, const MGE_COMPONENT component2)
			{ return component1->getType() < component2->getType(); });
	}
	else if (getComponentCount() + 1 < USE_BINARY_SEARCH_WITH_SIZE)
		m_components.push_back(newComponent);
	else
	{
		auto it = std::lower_bound(m_components.begin(), m_components.end(), newComponent->getType(), [](const MGE_COMPONENT component, uint64_t type_id)
			{ return component->getType() < type_id;  });
		m_components.insert(it, newComponent);
	}

#ifdef _DEBUG
	int64_t counter = -1;
	if (getComponentCount() >= USE_BINARY_SEARCH_WITH_SIZE)
	{
		for (auto& component : editComponents())
		{
			_ASSERT((int64_t)component->getType() > counter);
			counter = component->getType();
		}
	}
#endif
}

//##############		MgeActor			##############

MgeActor::MgeActor(const FPoint& pos) : MgeBasicActor()
{
	createMgeDefaultComponent();
	setRelativePosition(pos);
}

void MgeActor::setRelativePosition(const FPoint& newPosition) noexcept
{
#ifdef _DEBUG
	[[maybe_unused]] auto id = getId();
	if (id > 0)
		id = id;
#endif
	editMgeDefaultComponent().setRelativePosition(newPosition + m_relativeOffset);
}

void MgeActor::setAbsolutePosition(const FPoint& newPosition) noexcept
{
#ifdef _DEBUG
	[[maybe_unused]] auto id = getId();
	if (id > 0)
		id = id;
#endif
	editMgeDefaultComponent().setAbsolutePosition(newPosition);
}

std::shared_ptr<MgeActor> MgeActor::editParent() noexcept
{
	return editMgeDefaultComponent().editParent();
}

[[nodiscard]] const std::shared_ptr<MgeActor> MgeActor::getParent() const noexcept
{
	return getMgeDefaultComponent().getParent();
}

[[nodiscard]] const std::shared_ptr<MgeActor> MgeActor::getMasterParent() const noexcept
{
	return getMgeDefaultComponent().getMasterParent();
}

[[nodiscard]] const std::vector<std::shared_ptr<MgeActor>>& MgeActor::getChildren() const noexcept
{
	return getMgeDefaultComponent().getChildren();
}

std::vector<std::shared_ptr<MgeActor>>& MgeActor::editChildren() noexcept
{
	return editMgeDefaultComponent().editChildren();
}

void MgeActor::setActorMaxChild_global(size_t maxCount)
{
	g_maxChildCount = maxCount;
}

void MgeActor::addChild(std::shared_ptr<MgeActor> child, std::optional<size_t> toIndex) noexcept
{
	auto self = getSelf();
	_ASSERT(child && self && self != child);
	if (!child || !self || self == child)
		return;

	if (editChildren().size() >= g_maxChildCount)
	{
		_ASSERT(false); //exceeds max child count
		return;
	}

	try
	{
		mge::Actor recursionCheck = self;
		size_t counter = 0;
		while (auto nextParent = recursionCheck->getParent())
		{
			if (nextParent == child)
			{
				_ASSERT(false); //recursion detected
				return;
			}
			recursionCheck = nextParent;
			if (++counter > g_maxChildCount)
			{
				_ASSERT(false); //too deep recursion
				return;
			}
		}

		if (auto oldParentOfChild = child->editParent())
		{
			[[maybe_unused]] bool removedCorrectly = oldParentOfChild->removeChild(child);
			_ASSERT(removedCorrectly);
		}

		if (self)
		{
			child->editMgeDefaultComponent().setParent(self);
			editMgeDefaultComponent().addChild(child, toIndex);
		}
	}
	catch ([[maybe_unused]] std::exception& e)
	{
		_ASSERT(false);
	}
	catch (...)
	{
		_ASSERT(false);
	}
}

[[nodiscard]] bool MgeActor::removeChild(std::shared_ptr<MgeActor> child)
{
	return editMgeDefaultComponent().removeChild(std::move(child));
}

[[nodiscard]] bool MgeActor::removeChild(MgeObjectId childId)
{
	return editMgeDefaultComponent().removeChild(childId);
}

[[nodiscard]] FPoint MgeActor::getRelativePosition() const noexcept
{
	return getMgeDefaultComponent().getPosition() - m_relativeOffset;
}

[[nodiscard]] FPoint MgeActor::getAbsolutePosition() const noexcept
{
	return getMgeDefaultComponent().getAbsolutePosition();
}

void MgeActor::setRelativeRotation(float rotation)
{
	return editMgeDefaultComponent().setRotation(rotation);
}

void MgeActor::setPositionOffset(const FPoint& offset) noexcept
{
	auto dif = offset - m_relativeOffset;
	setRelativePosition(getRelativePosition() + dif);
	m_relativeOffset = offset;
}

const FPoint& MgeActor::getPositionOffset() const noexcept
{
	return m_relativeOffset;
}

[[nodiscard]] float MgeActor::getRelativeRotation() const noexcept
{
	return getMgeDefaultComponent().getRotation();
}

[[nodiscard]] float MgeActor::getAbsoluteRotation() const noexcept
{
	return getMgeDefaultComponent().getAbsoluteRotation();
}

void MgeActor::setAbsoluteRotation(float rotation)
{
	editMgeDefaultComponent().setAbsoluteRotation(rotation);
}

std::shared_ptr<MgeActor> MgeActor::getSelf() noexcept
{
	try
	{
		auto selfActor = shared_from_this();
		_ASSERT(selfActor);
		return selfActor;
	}
	catch (...)
	{
		_ASSERT(false);
	}
	return {};
}

size_t MgeActor::getEventBindingsCount() const
{
	return eventsLifeTimeObserver.getTokenCount();
}

void MgeActor::removeAllEventBindings()
{
	eventsLifeTimeObserver.removeAllTokens();
}

void MgeActor::removeEventBinding(ObserverTokenId id)
{
	eventsLifeTimeObserver.removeToken(id);
}

void MgeActor::createMgeDefaultComponent()
{
	defaultActorData = std::make_shared<MgeDefaultComponent>();
	addComponent(defaultActorData);
}

namespace mge
{
	bool destroyActor(std::shared_ptr<MgeActor> actor)
	{
		bool removed = false;
		MAIN_THREAD_GUARD; //must be done in MT due to event system
		_ASSERT(actor);
		if (!actor)
			return removed;

		size_t counter = actor->editChildren().size() + g_maxChildCount + 1; //to eliminate infinite recursion in case of a any kind of bug
		while (actor->editChildren().size() != 0 && --counter > 0)
		{
			mge::Actor child = actor->editChildren().front();
			_ASSERT(child);
			if (child)
				destroyActor(std::move(child));
		}

		if (auto parent = actor->getParent())
		{
			std::weak_ptr<MgeActor> observer = actor;
			removed = parent->removeChild(std::move(actor)); //remove self in parent vector (owner)
			_ASSERT(removed);
			_ASSERT(observer.expired()); //destroyed actor is still held by someone else (leak / dangling owner)
		}
		return removed;
	}
}