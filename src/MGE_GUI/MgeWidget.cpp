#include "MgeWidget.h"

#include "MlWrapper.h"
#include "MgeDrawable.h"

static MgeDefaultComponent STATIC_PARENT_SYSTEM;

MgeWidget::MgeWidget(const FPoint& newPosition, const ISize& newSize)
	: MgeActor(newPosition)
{
	_ASSERT(newSize.width > 0 && newSize.height > 0);
	editMgeDefaultComponent().setRelativePosition(newPosition);
	editMgeDefaultComponent().setSize(newSize.asFloat());
	setActualSizeAsLastLayoutSize();
	lastLayoutAbsolutePosition = newPosition;
}

void MgeWidget::setIsVisible(bool visible) noexcept
{
	m_isVisible = visible;
}

bool MgeWidget::getIsVisible() const noexcept
{
	return m_isVisible;
}

bool MgeWidget::removeChildFromWidget(std::variant<WidgetId, std::shared_ptr<MgeActor>> child)
{
	if (std::holds_alternative<std::shared_ptr<MgeActor>>(child))
		return editMgeDefaultComponent().removeChild(std::get<std::shared_ptr<MgeActor>>(std::move(child)));
	else if (std::holds_alternative<WidgetId>(child))
		return editMgeDefaultComponent().removeChild(std::get<WidgetId>(child));
	else
	{
		_ASSERT(false); //unknown alternative
	}
	return false;
}

void MgeWidget::setSize(const ISize& size) noexcept
{
#ifdef _DEBUG
	[[maybe_unused]] auto id = getId();
	if (id > 0)
		id = id;
#endif
	ISize newSize = size;

	_ASSERT(m_minSize.width <= m_maxSize.width);
	_ASSERT(m_minSize.height <= m_maxSize.height);
	if (m_maxSize.width < m_minSize.width)
		m_maxSize.width = m_minSize.width;
	if (m_maxSize.height < m_minSize.height)
		m_maxSize.height = m_minSize.height;

	newSize.width = std::clamp(newSize.width, m_minSize.width, m_maxSize.width);
	newSize.height = std::clamp(newSize.height, m_minSize.height, m_maxSize.height);

	editMgeDefaultComponent().setSize(newSize.asFloat());
	setAlignment(getAlignment());
	for (auto& child : getChildren())
	{
		_ASSERT(child);
		if (!child)
			return;

		if (auto widget = std::dynamic_pointer_cast<MgeWidget>(child))
			widget->setAlignment(widget->getAlignment()); //re-align due to resize
	}
}

Mge::Widget MgeWidget::getSelfPtr() noexcept
{
	auto self = getSelf();
	_ASSERT(self);
	return std::static_pointer_cast<MgeWidget>(self);
}

FPoint MgeWidget::getAlignmentOffset() const noexcept
{
	FPoint offset{};
	Mge::Widget widget;
	try
	{
		widget = std::dynamic_pointer_cast<MgeWidget>(getParent());
	}
	catch ([[maybe_unused]]const std::exception& e)
	{
		_ASSERT(false);
	}
	catch (...)
	{
		_ASSERT(false);
	}

	if (!widget)
		return offset;

	FSize parentSize = widget->getSize().asFloat();
	auto thisSize = getSize();

 	switch (m_alignment)
	{
	case GuiAlign::TopLeft: break;
	case GuiAlign::MiddleLeft: offset.x = 0; offset.y = (parentSize.height - thisSize.height) / 2; break;
	case GuiAlign::BottomLeft: offset.x = 0; offset.y = parentSize.height - thisSize.height; break;
	case GuiAlign::TopCenter: offset.x = (parentSize.width - thisSize.width) / 2; offset.y = 0; break;
	case GuiAlign::MiddleCenter: offset.x = (parentSize.width - thisSize.width) / 2; offset.y = (parentSize.height - thisSize.height) / 2; break;
	case GuiAlign::BottomCenter: offset.x = (parentSize.width - thisSize.width) / 2; offset.y = parentSize.height - thisSize.height; break;
	case GuiAlign::TopRight: offset.x = parentSize.width - thisSize.width; offset.y = 0; break;
	case GuiAlign::MiddleRight: offset.x = parentSize.width - thisSize.width; offset.y = (parentSize.height - thisSize.height) / 2; break;
	case GuiAlign::BottomRight: offset.x = parentSize.width - thisSize.width; offset.y = parentSize.height - thisSize.height; break;
	default: _ASSERT(false); break;
	}

	return offset;
}

std::vector<Trigger<int>>& MgeWidget::editCollisions() noexcept
{
	return m_collisions;
}

const std::vector<Trigger<int>>& MgeWidget::getCollisions() const noexcept
{
	return m_collisions;
}

void MgeWidget::addCollision(Trigger<int> addedCollision)
{
	auto difPos_pxl = (getParent()) ? getRelativePosition() : getAbsolutePosition();
	addedCollision.setAbsolutePosition(addedCollision.getAbsolutePosition() + difPos_pxl.asInt());
	m_collisions.push_back(std::move(addedCollision));
}


void MgeWidget::onCursorEnterCall() noexcept
{
	try
	{
		if (onCursorEnter)
			onCursorEnter();
	}
	catch (...)
	{
		_ASSERT(false); //unexpected exception
	}
}

void MgeWidget::onCursorLeaveCall() noexcept
{
	try
	{
		if (onCursorLeave)
			onCursorLeave();
	}
	catch (const std::exception&)
	{

	}
}

void MgeWidget::setBasicCollision()
{
	m_collisions.clear();
	editCollisions().push_back(Trigger<int>(true, Mge::Rectangle<int>(getAbsolutePosition().asInt(), getSize())));
}

void MgeWidget::setActualSizeAsLastLayoutSize() noexcept
{
	m_lastLayoutSize = getSize();
}

ISize MgeWidget::getLastLayoutSize() const noexcept
{
	return m_lastLayoutSize;
}

bool MgeWidget::sizeIsLayouted() const noexcept
{
	return m_lastLayoutSize == getSize();
}

void MgeWidget::setOnCursorOver(VoidCallback cursorEnterFunction, VoidCallback cursorLeaveFunction)
{
	onCursorEnter = std::move(cursorEnterFunction);
	onCursorLeave = std::move(cursorLeaveFunction);
}

void MgeWidget::initialize() noexcept
{
	_ASSERT(!m_isInitialized);
	if (m_isInitialized)
		return;

	m_isInitialized = true;
	try
	{
		onInitialize();
	}
	catch (...)
	{
		_ASSERT(false);
	}
}

void MgeWidget::onInitialize()
{
	// Could be used for custom initialization in derived classes.
	// The event is published when adding to a parent (or to the GUI for screens),
	// so it doesn't need to be called here.

	// possible to use getSelfPtr() function here
}

void MgeWidget::setAlignment(GuiAlign alignment) noexcept
{
	m_alignment = alignment;
	setPositionOffset(getAlignmentOffset());
}

GuiAlign MgeWidget::getAlignment() const noexcept
{
	return m_alignment;
}

[[nodiscard]] ISize MgeWidget::getSize() const noexcept
{
	return getMgeDefaultComponent().getSize().asInt();
}

void MgeWidget::setMinSize(const ISize& newMinSize_pxls) noexcept
{
	m_minSize = newMinSize_pxls;
}

void MgeWidget::setMaxSize(const ISize& newMaxSize_pxls) noexcept
{
	m_maxSize = newMaxSize_pxls;
}

void MgeWidget::setMinSize(const int width_pxls, const int height_pxls) noexcept
{
	m_minSize = ISize(width_pxls, height_pxls);
}

void MgeWidget::setMaxSize(const int width_pxls, const int height_pxls) noexcept
{
	m_maxSize = ISize(width_pxls, height_pxls);
}

ISize MgeWidget::getMinSize() const noexcept
{
	return m_minSize;
}

ISize MgeWidget::getMaxSize() const noexcept
{
	return m_maxSize;
}

void MgeWidget::setAutoSizeFactor(float factor) noexcept
{
	m_autoSizeFactor = factor;
}

float MgeWidget::getAutoSizeFactor() const noexcept
{
	return m_autoSizeFactor;
}

bool MgeWidget::isInitialized() const noexcept
{
	return m_isInitialized;
}

void MgeWidget::layout() noexcept
{
#ifdef _DEBUG
	[[maybe_unused]] auto id = getId();
	if (id > 0)
		id = id;
#endif
	try
	{
		for (auto& child : getChildren()) //to call layout in children
		{
			if (auto widget = std::dynamic_pointer_cast<MgeWidget>(child))
				widget->layout();
		}
	}
	catch (...)
	{
		_ASSERT(false);
	}
	m_lastLayoutSize = getSize();
	lastLayoutAbsolutePosition = getAbsolutePosition();
}

void MgeWidget::addWidget(Mge::Widget child, std::optional<size_t> toIndex)
{
	auto actorChild = std::dynamic_pointer_cast<MgeActor>(child);
	_ASSERT(getSelfPtr() && actorChild && getSelfPtr() != child);
	if (getSelfPtr() && actorChild && getSelfPtr() != child)
	{
		addChild(actorChild, toIndex);
		if (!child->isInitialized())
			child->initialize();

		if (child->getAlignment() != GuiAlign::TopLeft)
			child->setAlignment(child->getAlignment()); //re-align offset due to new parent

		if (!child->ownsDrawGroup())
			child->setDrawGroup(getDrawGroup()); //drawn (and hit-tested) together with the parent
	}
}

void MgeWidget::setDrawGroup(int64_t newDrawGroup) noexcept
{
	try
	{
		m_drawGroup = newDrawGroup;
		applyDrawGroupToGraphics();

		for (auto& child : getChildren())
		{
			auto widget = std::dynamic_pointer_cast<MgeWidget>(child);
			if (widget && !widget->ownsDrawGroup())
				widget->setDrawGroup(newDrawGroup);
		}
	}
	catch (...)
	{
		_ASSERT(false); //unexpected exception
	}
}

int64_t MgeWidget::getDrawGroup() const noexcept
{
	return m_drawGroup;
}

bool MgeWidget::ownsDrawGroup() const noexcept
{
	return false;
}

void MgeWidget::applyDrawGroupToGraphics() noexcept
{
	// no own graphic in the base widget
}

bool MgeWidget::getIsFocusable() const noexcept
{
	return m_isFocusable;
}

void MgeWidget::setIsFocusable(bool focusable) noexcept
{
	m_isFocusable = focusable;
}

bool MgeWidget::isUnderCursor() const noexcept
{
	return m_isUnderMouseCursor;
}

void MgeWidget::setUnderMouseCursor(bool isUnderMouse)
{
	bool savedUnderCursor = m_isUnderMouseCursor;
	m_isUnderMouseCursor = isUnderMouse;
	if (!savedUnderCursor && isUnderMouse)
		onCursorEnterCall();
	else if (savedUnderCursor && !isUnderMouse)
		onCursorLeaveCall();
}

void MgeWidget::onFocusGet() noexcept
{
	// can be overridden in derived classes to handle focus gain events
}

void MgeWidget::onFocusLost() noexcept
{
	// can be overridden in derived classes to handle focus gain events
}

void MgeWidget::requestFocus()
{
	sendEvent(FocusWidgetEvent{ getSelfPtr(), true });
}

void MgeWidget::releaseFocus()
{
	sendEvent(FocusWidgetEvent{ getSelfPtr(), false });
}

WidgetId MgeWidget::getWidgetId() const noexcept
{
	return reinterpret_cast<WidgetId>(this);
}

namespace Mge
{
	Widget Mge::createWidget(const FPoint& position, const ISize& size)
	{
		return std::make_shared<MgeWidget>(position, size);
	}

	bool destroyWidget(Mge::Widget widgetToClose)
	{
		return destroyActor(std::move(widgetToClose));
	}
}
