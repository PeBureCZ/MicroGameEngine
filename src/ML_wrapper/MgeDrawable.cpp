#include "MgeDrawable.h"

#include <SFML\Graphics.hpp>
#include <cmath>
#include <algorithm>
#include <cstddef>

#include "MlWrapper.h"
#include "GlobalFunctions.h"
#include "MgeImage.h"

#ifndef MGE_PAINTER_WRONG_ARC_VALUE
#define MGE_PAINTER_WRONG_ARC_VALUE 200000
#endif

namespace MgePainter
{
    //VerticesCollection MgeDrawable::addArcPolygons(const FPoint& center, double radius, double angleDeg, size_t segments, double rotationDeg, const MgeColor& usedColor)
    //{
    //    _ASSERT(segments >= 1 && segments <= MGE_PAINTER_WRONG_ARC_VALUE); //probably wrong value
    //    segments = std::max<std::size_t>(segments, 1);
    //    angleDeg = std::clamp(angleDeg, 0.0, 360.0);

    //    constexpr double kPi = 3.141592653589793238462643383;
    //    const double start = rotationDeg * kPi / 180.0;
    //    const double sweep = angleDeg * kPi / 180.0;
    //    const double step = sweep / static_cast<double>(segments);

    //    std::vector<DPoint> rim;
    //    rim.reserve(segments + 1);

    //    for (std::size_t i = 0; i <= segments; ++i)
    //    {
    //        const double a = start + step * static_cast<double>(i);
    //        rim.push_back({ center.x + radius * std::cos(a),
    //                        center.y + radius * std::sin(a) });
    //    }
    //}
}

namespace ShapeInterpreter
{
    static sf::Vector2f rotatePoint(sf::Vector2f p, float rad)
    {
        float c = cosf(rad);
        float s = sinf(rad);
        return {
            p.x * c - p.y * s,
            p.x * s + p.y * c
        };
    }

    static void appendRectangleToVertices(const mgeShape::Rectangle<float>& rectanglesFloat, const MgeColor& mgeColor, sf::VertexArray& batch)
    {
        sf::Vector2f pos{ rectanglesFloat.getPosition().x, rectanglesFloat.getPosition().y };
        sf::Vector2f size{ rectanglesFloat.getSize().width, rectanglesFloat.getSize().height };

        batch.setPrimitiveType(sf::PrimitiveType::Triangles);
        float rad = rectanglesFloat.getRotation() * 3.14159265f / 180.f;

        sf::Vector2f corners[4] =
            {
                { 0.f, 0.f },
                { size.x, 0.f },
                { size.x, size.y },
                { 0.f, size.y }
            };

        sf::Vector2f world[4];
        sf::Vector2f center = pos;
        for (int i = 0; i < 4; i++)
        {
            sf::Vector2f r = rotatePoint(corners[i], rad);
            world[i] = center + r;
        }

        sf::Color color(mgeColor.r, mgeColor.g, mgeColor.b, mgeColor.a);
        batch.append({ world[0], color });
        batch.append({ world[1], color });
        batch.append({ world[2], color });

        batch.append({ world[0], color });
        batch.append({ world[2], color });
        batch.append({ world[3], color });
    }

    static sf::VertexArray convertRectanglesToVertices(const std::vector<FRectangle>& shapesToConvert, const MgeColor& color)
    {
        sf::VertexArray batch;
        for (auto& object : shapesToConvert)
            appendRectangleToVertices(object, color, batch);
        return batch;
    }
}

MgeDrawable::MgeDrawable(size_t layer)
{
    MAIN_THREAD_GUARD;
    MlVerticesObject vertices;
    vertices.m_batch.setPrimitiveType(sf::PrimitiveType::Triangles);
    auto newDrawable = std::make_shared<MgeLayerObject>(MgeLayerObject{ mgeCore::getDefaultZPosition(), layer, std::move(vertices)});
    ML_wrapper::getGlobalMlWrapper()->addMgeLayerObject(newDrawable);
    m_vertices = newDrawable;
}

MgeDrawable::MgeDrawable(const FSize& size, const FPoint& absolutePositionOffset, size_t layer, const MgeColor& color, float rotation)
{
    MAIN_THREAD_GUARD;
    sf::VertexArray convertedShapes;
    mgeShape::Rectangle<float> rectangle = { absolutePositionOffset, size, rotation };
    ShapeInterpreter::appendRectangleToVertices(rectangle, color,  convertedShapes);
    m_alpha = color.a;
    MlVerticesObject vertices;
    vertices.m_batch.setPrimitiveType(sf::PrimitiveType::Triangles);
    vertices.m_batch = convertedShapes;

    auto newDrawable = std::make_shared<MgeLayerObject>(MgeLayerObject{ mgeCore::getDefaultZPosition(), layer, std::move(vertices) });
    ML_wrapper::getGlobalMlWrapper()->addMgeLayerObject(newDrawable);
    m_vertices = newDrawable;

    moveAbsolutePosition(absolutePositionOffset);
}

MgeDrawable::MgeDrawable(MgeDrawable&& other) noexcept
{
    MAIN_THREAD_GUARD;
    removeVertices();
    if (auto drawable = other.m_vertices.lock())
    {
        m_vertices = drawable;
        m_absolutePositionOffset = other.m_absolutePositionOffset;
        m_rotation = other.m_rotation;
        m_alpha = other.m_alpha;
        m_isVisible = other.m_isVisible;

        other.m_vertices.reset(); //to eliminate double free in layer system
    }
}

MgeDrawable& MgeDrawable::operator= (MgeDrawable&& other) noexcept
{
    MAIN_THREAD_GUARD;
    removeVertices();
    if (auto drawable = other.m_vertices.lock())
    {
        m_vertices = drawable;
        m_absolutePositionOffset = other.m_absolutePositionOffset;
        m_rotation = other.m_rotation;
        m_alpha = other.m_alpha;
        m_isVisible = other.m_isVisible;

        other.m_vertices.reset(); //to eliminate double free in layer system
    }
    return *this;
}
void MgeDrawable::addShape(const SHAPE_VARIANT<float>& shape, const MgeColor& color)
{
    auto vertices = m_vertices.lock();

    if (!vertices)
    {
        _ASSERT(false);
        return;
    }

    if (std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        sf::VertexArray convertedShapes;

        if (std::holds_alternative<FRectangle>(shape))
        {
            auto& rectangle = std::get<FRectangle>(shape);
            ShapeInterpreter::appendRectangleToVertices(rectangle, color, convertedShapes);
        }
        else
        {
            _ASSERT(false); //not implemented yet
            return;
        }

        auto& sfVertices = std::get<MlVerticesObject>(vertices->data);
        for (size_t i = 0; i < convertedShapes.getVertexCount(); ++i)
            sfVertices.m_batch.append(convertedShapes[i]);
    }
}

void MgeDrawable::addPolygon(const DPolygon& polygon, const MgeColor& color)
{
    _ASSERT(false); //not implemented yet
}

void MgeDrawable::addPolygons(const std::vector<DPolygon>& polygon, const MgeColor& color)
{
    _ASSERT(false); //not implemented yet
}

void MgeDrawable::addArcPolygons(const FPoint& center, double radius, double angleDeg, size_t segments, double rotationDeg, const MgeColor& usedColor)
{
    _ASSERT(false); //not implemented yet
}

GraphicId MgeDrawable::getUniqueId() const noexcept
{
    return reinterpret_cast<GraphicId>(this);
}

void MgeDrawable::setRotation(float newRotation) noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
    {
        m_rotation = newRotation;

        if (std::holds_alternative<MlVerticesObject>(vertices->data))
        {
            auto& sfVertices = std::get<MlVerticesObject>(vertices->data);
            sfVertices.m_state.transform = sf::Transform::Identity;
            sfVertices.m_state.transform.translate(sf::Vector2f(m_absolutePositionOffset.x, m_absolutePositionOffset.y)); //move to world position
            sfVertices.m_state.transform.rotate(sf::degrees(m_rotation)); //rotate around origin (0,0)
        }
    }
}

float MgeDrawable::getRotation() const noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    return m_rotation;
}

[[nodiscard]] bool MgeDrawable::isValid() const noexcept
{
    return !m_vertices.expired();
}

void MgeDrawable::setPosition(const FPoint& newPosition)
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    moveAbsolutePosition(newPosition - m_absolutePositionOffset);
}

FPoint MgeDrawable::getPosition() const noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    return m_absolutePositionOffset;
}

const std::shared_ptr<MgeLayerObject> MgeDrawable::getVertices() const noexcept
{
    MAIN_THREAD_GUARD;
    return m_vertices.lock();
}

void MgeDrawable::setColor(const MgeColor& newColor)
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (!m_vertices.expired())
    {
        m_alpha = newColor.a;
        setVerticesColor(newColor);
    }
}

void MgeDrawable::setIsVisible(bool visible) noexcept
{
    MAIN_THREAD_GUARD;
    m_isVisible = visible;
    if (!m_vertices.expired())
        setVerticesVisible(visible);
}

void MgeDrawable::moveAbsolutePosition(const FPoint& newPos)
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
    {
        if (std::holds_alternative<MlVerticesObject>(vertices->data))
        {
            m_absolutePositionOffset += newPos;
            std::get<MlVerticesObject>(vertices->data).m_state.transform.translate(sf::Vector2f(newPos.x, newPos.y));
        }
        else
        {
            _ASSERT(false);
        }

    }
}

void MgeDrawable::rescale(float scaleX, float scaleY) noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
    {
        if (std::holds_alternative<MlVerticesObject>(vertices->data))
        {
            auto& verticesObj = std::get<MlVerticesObject>(vertices->data);
            verticesObj.rescale(scaleX, scaleY);
            m_absolutePositionOffset.x *= scaleX;
            m_absolutePositionOffset.y *= scaleY;
        }
        else
        { // invalid m_type
            _ASSERT(false); //invalid rescale request for this m_type of object
        }
    }
}

FSize MgeDrawable::getScale() const
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
    {
        if (std::holds_alternative<MlVerticesObject>(vertices->data))
        {
            auto& verticesObj = std::get<MlVerticesObject>(vertices->data);
            return FSize{ verticesObj.getScaleX(), verticesObj.getScaleY() };
        }
        else
        { // invalid m_type
            _ASSERT(false); //invalid rescale request for this m_type of object
        }
    }
    return FSize();
}

void MgeDrawable::setVerticesColor(const MgeColor& color) noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());

    try
    {
        if (auto vertices = m_vertices.lock())
        {
            if (std::holds_alternative<MlVerticesObject>(vertices->data))
            {
                auto& mlVertices = std::get<MlVerticesObject>(vertices->data);

                for (size_t i = 0; i < mlVertices.m_batch.getVertexCount(); ++i)
                    mlVertices.m_batch[i].color = sf::Color(color.r, color.g, color.b, (m_isVisible) ? color.a : 0);
            }
            else
            {
                _ASSERT(false);
            }
        }
    }
    catch (...)
    {
        _ASSERT(false);
    }
}

void MgeDrawable::setVerticesVisible(bool visible) noexcept
{
    //todo: need to re-do the current approach to not draw vertices!
    MAIN_THREAD_GUARD;
    try
    {
        if (auto vertices = m_vertices.lock())
        {
            if (std::holds_alternative<MlVerticesObject>(vertices->data))
            {
                auto& mlVertices = std::get<MlVerticesObject>(vertices->data);

                for (size_t i = 0; i < mlVertices.m_batch.getVertexCount(); ++i)
                    mlVertices.m_batch[i].color.a = (visible) ? m_alpha : 0;
            }
            else
            {
                _ASSERT(false);
            }
        }
    }
    catch (...)
    {
        _ASSERT(false);
    }
}

void MgeDrawable::removeVertices() noexcept
{
    MAIN_THREAD_GUARD;
    try
    {
        if (auto vertices = m_vertices.lock())
        {
            ML_wrapper::getGlobalMlWrapper()->removeMgeLayerObject(vertices);
            m_vertices.reset();
            _ASSERT(vertices.use_count() == 1); //correct = last instance is local
        }
    }
    catch (...)
    {
        _ASSERT(false);
    }
}

size_t MgeDrawable::getLayer() const noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
        return vertices->m_layer;
    return 0;
}

void MgeDrawable::setLayer(size_t newLayer)
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
        ML_wrapper::getGlobalMlWrapper()->changeLayerOfMgeObject(vertices, newLayer);
}

void MgeDrawable::setZPosition(const int64_t newZPosition) noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    try
    {
        if (auto vertices = m_vertices.lock())
        {
            vertices->zPosition = newZPosition;
            ML_wrapper::getGlobalMlWrapper()->sortLayerByGroupAndZ_delayed(getLayer());
        }
    }
    catch (...)
    {
        _ASSERT(false);
    }
}

int64_t MgeDrawable::getZPosition() const noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
        return vertices->zPosition;
    return 0;
}

void MgeDrawable::setDrawGroup(const int64_t newDrawGroup) noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    try
    {
        if (auto vertices = m_vertices.lock())
        {
            if (vertices->drawGroup == newDrawGroup)
                return;
            vertices->drawGroup = newDrawGroup;
            ML_wrapper::getGlobalMlWrapper()->sortLayerByGroupAndZ_delayed(vertices->m_layer);
        }
    }
    catch (...)
    {
        _ASSERT(false);
    }
}

int64_t MgeDrawable::getDrawGroup() const noexcept
{
    MAIN_THREAD_GUARD;
    _ASSERT(!m_vertices.expired());
    if (auto vertices = m_vertices.lock())
        return vertices->drawGroup;
    return 0;
}

MgeDrawable::~MgeDrawable()
{
    MAIN_THREAD_GUARD;
    removeVertices();
}

