#include "MgeFrame.h"

#include "BasicShapes.h"
#include "BasicTypes.h"
#include "MgeDrawable.h"
#include "MlWrapper.h"
#include "Trigger.h"
#include "MgeText.h"



MgeFrame::MgeFrame(const FPoint& newPosition, const ISize& newSize, GraphicItemLayer layer, const MgeColor& color)
	: MgeWidget(newPosition, newSize)
{
	const MgeVertices<float> drawable(mgeShape::Rectangle<float>(FPoint(0,0), FSize((float)newSize.width, (float)newSize.height)), color);
	m_graphicComponent = MgeDrawable(drawable, newPosition.asFloat(), 0.f, layer);
}

MgeFrame::MgeFrame(const FPoint& newPosition, const TextureId& textureId, GraphicItemLayer layer)
	: MgeWidget(newPosition, ISize(1,1))
{
	auto newImage = MgeImage(textureId, layer, newPosition.asFloat());;
	setSize(newImage.getSize());
	setActualSizeAsLastLayoutSize();
	m_graphicComponent = std::move(newImage);
}

void MgeFrame::setImage(TextureId textureId, bool persistDrawGroup)
{
	auto image = MgeImage(std::move(textureId), getLayer(), getAbsolutePosition().asFloat());
	setSize(image.getSize());
	if (persistDrawGroup)
		image.setDrawGroup(getDrawGroup());
	m_graphicComponent = std::move(image);
	setActualSizeAsLastLayoutSize();
	setBasicCollision();
}

void MgeFrame::setImage(MgeImage&& image, bool persistDrawGroup)
{
	_ASSERT(image.getLayer() == GraphicItemLayer::GUI_LAYER
		|| image.getLayer() == GraphicItemLayer::WINDOW_LAYER); //image should be in GUI or WIN layer to avoid unrelated issues

	setSize(image.getSize());
	if (persistDrawGroup)
		image.setDrawGroup(getDrawGroup());
	m_graphicComponent = std::move(image);
	setBasicCollision();
}

void MgeFrame::setVertices(MgeDrawable&& newVertices, bool persistDrawGroup)
{
	if (persistDrawGroup)
		newVertices.setDrawGroup(getDrawGroup());
	m_graphicComponent = std::move(newVertices);
}

void MgeFrame::setColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	setColor(MgeColor(r,g,b,a));
}

void MgeFrame::setColor(const MgeColor& newColor) noexcept
{
	try
	{
		if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
		{
			auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
			drawable.setColor(newColor);
		}
		else if (std::holds_alternative<MgeImage>(m_graphicComponent))
		{
			auto& img = std::get<MgeImage>(m_graphicComponent);
			img.setColor(newColor);
		}
		else
		{
			_ASSERT(false); //should not happened!
		}
	}
	catch (...)
	{
		_ASSERT(false); //unexpected exception
	}
}

void MgeFrame::setIsVisible(bool visible) noexcept
{
	MgeWidget::setIsVisible(visible);
	borderObject.setIsVisible(visible);
	try
	{
		if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
		{
			auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
			drawable.setIsVisible(visible);
		}
		else if (std::holds_alternative<MgeImage>(m_graphicComponent))
		{
			auto& img = std::get<MgeImage>(m_graphicComponent);
			img.setVisible(visible);
		}
		else
		{
			_ASSERT(false); //should not happened!
		}

		for (auto& child : editChildren())
		{
			if (auto widget = std::dynamic_pointer_cast<MgeWidget>(child))
				widget->setIsVisible(visible);
		}
	}
	catch (...)
	{
		_ASSERT(false); // unexpected exception
	}
}

void MgeFrame::setRelativeRotation(float newRotation)
{
	auto difRotation = newRotation - getRelativeRotation();

	if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
	{
		auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
		drawable.setRotation(newRotation);
	}
	else if (std::holds_alternative<MgeImage>(m_graphicComponent))
	{
		auto& img = std::get<MgeImage>(m_graphicComponent);
		img.setRotation(newRotation);
	}
	else
	{
		_ASSERT(false); //should not happened!
	}
	
	for (auto& col : editCollisions())
		col.setRotation(col.getRotation() + difRotation);
}

float MgeFrame::getRelativeRotation()
{
	if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
	{
		auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
		return drawable.getRotation();
	}
	else if (std::holds_alternative<MgeImage>(m_graphicComponent))
	{
		auto& img = std::get<MgeImage>(m_graphicComponent);
		return img.getRotation();
	}
	else
	{
		_ASSERT(false); //should not happened!
	}

	return {0.f};
}

void MgeFrame::setOrigin(IPoint newOrigin)
{
	if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
	{
		auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
		_ASSERT(false); //not yet
	}
	else if (std::holds_alternative<MgeImage>(m_graphicComponent))
	{
		auto& img = std::get<MgeImage>(m_graphicComponent);
		img.setOrigin(newOrigin.asFloat());
	}
	else
	{
		_ASSERT(false); //should not happened!
	}
}

void MgeFrame::setBorder(BorderSide sides, unsigned int width_pxls, const MgeColor& color)
{
	auto flags = static_cast<uint8_t>(sides);
	m_borderFlags = sides;
	m_borderWidth_pxls = width_pxls;
	m_borderColor = color;

	if (sides == BorderSide::None)
	{
		borderObject = MgeDrawable{};
		return;
	}

	std::vector<MgeVertices<float>> vecVertices;
	ISize actualSize = getSize();

	if (flags & static_cast<uint8_t>(BorderSide::Top))
	{
		auto shape = mgeShape::Rectangle<float>(FPoint(0.f, 0.f), FSize((float)actualSize.width, (float)m_borderWidth_pxls));
		vecVertices.emplace_back(shape, m_borderColor);
	}

	if (flags & static_cast<uint8_t>(BorderSide::Right))
	{
		auto shape = mgeShape::Rectangle<float>(FPoint((float)actualSize.width - (float)m_borderWidth_pxls, (float)m_borderWidth_pxls), FSize((float)m_borderWidth_pxls, (float)actualSize.height - (float)m_borderWidth_pxls));
		vecVertices.emplace_back(shape, m_borderColor);
	}

	if (flags & static_cast<uint8_t>(BorderSide::Bottom))
	{
		auto shape = mgeShape::Rectangle<float>(FPoint(0.f, (float)actualSize.height - (float)m_borderWidth_pxls), FSize((float)actualSize.width, (float)m_borderWidth_pxls));
		vecVertices.emplace_back(shape, m_borderColor);
	}

	if (flags & static_cast<uint8_t>(BorderSide::Left))
	{
		auto shape = mgeShape::Rectangle<float>(FPoint(0.f, (float)m_borderWidth_pxls), FSize((float)m_borderWidth_pxls, (float)actualSize.height - (float)m_borderWidth_pxls));
		vecVertices.emplace_back(shape, m_borderColor);
	}

	MgeDrawable borders(MgeFrame::getLayer());
	borders.addObjects(std::move(vecVertices));
	borders.setPosition(getAbsolutePosition());
	borders.setIsVisible(getIsVisible()); //a border added to a hidden frame must stay hidden
	borders.setColor(m_borderColor); //sync the stored alpha with the border color
	borders.setDrawGroup(getDrawGroup()); //border is re-created in every layout
	borderObject = std::move(borders);
}

size_t MgeFrame::getLayer()
{
	if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
	{
		auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
		return drawable.getLayer();
	}
	else if (std::holds_alternative<MgeImage>(m_graphicComponent))
	{
		auto& img = std::get<MgeImage>(m_graphicComponent);
		return img.getLayer();
	}
	else
	{
		_ASSERT(false); //should not happened!
	}
	return GraphicItemLayer::GUI_LAYER;
}

void MgeFrame::setLayerToAll(GraphicItemLayer newLayer)
{
	if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
	{
		auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
		drawable.setLayer(newLayer);
	}
	else if (std::holds_alternative<MgeImage>(m_graphicComponent))
	{
		auto& img = std::get<MgeImage>(m_graphicComponent);
		img.setLayer(newLayer);
	}
	else
	{
		_ASSERT(false); //should not happened!
	}

	if (borderObject.isValid())
		borderObject.setLayer(newLayer);

	for (auto& child : editChildren())
	{
		if (auto frame = std::dynamic_pointer_cast<MgeFrame>(child))
			frame->setLayerToAll(newLayer);
	}
}

void MgeFrame::layout() noexcept
{
#ifdef _DEBUG
	[[maybe_unused]] auto id = getId();
	if (id > 0)
		id = id;
#endif
	try
	{
		auto differencePos = getAbsolutePosition() - lastLayoutAbsolutePosition;

		ISize lastLayoutSize = getLastLayoutSize();
		const auto sizeChanged = (lastLayoutSize != getSize());
		_ASSERT(lastLayoutSize.width > 0.0001 && lastLayoutSize.height > 0.0001);
		float scaleX = (lastLayoutSize.width > 0.0001)
			? (float)getSize().width / (float)lastLayoutSize.width
			: 1.f;
		float scaleY = ((float)lastLayoutSize.height > 0.0001)
			? (float)getSize().height / (float)lastLayoutSize.height
			: 1.f;

		if (editCollisions().size() > 0)
		{
			for (auto& col : editCollisions())
			{
				col.setAbsolutePosition(col.getAbsolutePosition() + differencePos.asInt());

				if (sizeChanged && col.getType() == SHAPE_TYPE::box)
					col.rescaleShape(scaleX, scaleY);
			}
		}

		setBorder(m_borderFlags, m_borderWidth_pxls, m_borderColor); //re-draw border with aktual size

		//FRAME GRAPHIC OBJECT
		if (sizeChanged)
		{
			if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
			{
				auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
				drawable.rescale(scaleX, scaleY);
				auto difPos = drawable.getPosition() + differencePos.asFloat();
				drawable.setPosition(difPos);
			}
			else if (std::holds_alternative<MgeImage>(m_graphicComponent))
			{
				auto& img = std::get<MgeImage>(m_graphicComponent);
				img.rescale(scaleX, scaleY);
				auto difPos = img.getAbsolutePosition() + differencePos.asFloat();
				img.setImgAbsolutePosition(difPos);
			}
			else
			{
				_ASSERT(false); //should not happened!
			}
		}

		MgeWidget::layout();
	} //try block end
#ifdef _DEBUG
	catch ([[maybe_unused]] std::exception& e)
	{
		_ASSERT(false);
	}
#endif
	catch (...)
	{
		_ASSERT(false);
	}
}

std::variant<MgeDrawable, MgeImage>& MgeFrame::getGraphicComponent()
{
	return m_graphicComponent;
}

IPoint MgeFrame::getAlignedPosition(GuiAlign align, mgeType::Size<int> objectSize)
{
	IPoint framePos = getAbsolutePosition().asInt();
	auto frameSize = getSize();

	switch (align)
	{
		case GuiAlign::TopLeft:
			return framePos;
		case GuiAlign::TopCenter:
			return IPoint(framePos.x + frameSize.width / 2 - objectSize.width / 2, framePos.y);
		case GuiAlign::TopRight:
			return IPoint(framePos.x + frameSize.width - objectSize.width, framePos.y);
		case GuiAlign::MiddleLeft:
			return IPoint(framePos.x, framePos.y + frameSize.height / 2 - objectSize.height / 2);
		case GuiAlign::MiddleCenter:
			return IPoint(framePos.x + frameSize.width / 2 - objectSize.width / 2,
				framePos.y + frameSize.height / 2 - objectSize.height / 2);
		case GuiAlign::MiddleRight:
			return IPoint(framePos.x + frameSize.width - objectSize.width,
				framePos.y + frameSize.height / 2 - objectSize.height / 2);
		case GuiAlign::BottomLeft:
			return IPoint(framePos.x, framePos.y + frameSize.height - objectSize.height);
		case GuiAlign::BottomCenter:
			return IPoint(framePos.x + frameSize.width / 2 - objectSize.width / 2,
				framePos.y + frameSize.height - objectSize.height);
		case GuiAlign::BottomRight:
			return IPoint(framePos.x + frameSize.width - objectSize.width,
				framePos.y + frameSize.height - objectSize.height);
		default:
			_ASSERT(false); //unknown alignment
			break;
	}
	return framePos;
}

void MgeFrame::applyDrawGroupToGraphics() noexcept
{
	try
	{
		if (std::holds_alternative<MgeDrawable>(m_graphicComponent))
		{
			auto& drawable = std::get<MgeDrawable>(m_graphicComponent);
			drawable.setDrawGroup(getDrawGroup());
		}
		else if (std::holds_alternative<MgeImage>(m_graphicComponent))
		{
			auto& img = std::get<MgeImage>(m_graphicComponent);
			img.setDrawGroup(getDrawGroup());
		}

		if (borderObject.isValid())
			borderObject.setDrawGroup(getDrawGroup());
	}
	catch (...)
	{
		_ASSERT(false); //unexpected exception
	}
}

namespace mge
{
	Frame createFrame(const FPoint& newPosition, const ISize& newSize, GraphicItemLayer layer, const MgeColor& color)
	{
		auto newFrame = std::make_shared<MgeFrame>(newPosition, newSize, layer, color);
		return newFrame;
	}

	Frame mge::createFrame(const FPoint& newPosition, const TextureId& textureId, GraphicItemLayer layer)
	{
		auto newFrame = std::make_shared<MgeFrame>(newPosition, textureId, layer);
		return newFrame;
	}
}
