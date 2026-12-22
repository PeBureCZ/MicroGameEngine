#include "MgeDrawable.h"

#include <SFML\Graphics.hpp>
#include <cmath>
#include <algorithm>
#include <cstddef>

#include "MlWrapper.h"
#include "MgeCurve.h"
#include "GlobalFunctions.h"
#include "MgeImage.h"

#ifndef MGE_PAINTER_WRONG_ARC_VALUE
#define MGE_PAINTER_WRONG_ARC_VALUE 200000
#endif

namespace
{
    static void appendLineToVertices(const sf::Vector2f& p1, const sf::Vector2f& p2, float width, const MgeColor& color,
        sf::VertexArray& batch)
    {
        sf::Vector2f direction = p2 - p1;

        float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
        _ASSERT(length > 0.f && width > 0.f);
        if (length == 0.f || width <= 0.f)
            return;

        direction /= length;

        // Perpendicular vector determines the thickness.
        sf::Vector2f normal(-direction.y, direction.x);
        normal *= width * 0.5f;

        sf::Vector2f vertices[4] =
            {
                p1 + normal,
                p1 - normal,
                p2 - normal,
                p2 + normal
            };

        batch.setPrimitiveType(sf::PrimitiveType::Triangles);

        sf::Color sfColor{ color.r, color .g, color .b, color .a};

        // Triangle 1
        batch.append(sf::Vertex(vertices[0], sfColor));
        batch.append(sf::Vertex(vertices[1], sfColor));
        batch.append(sf::Vertex(vertices[2], sfColor));

        // Triangle 2
        batch.append(sf::Vertex(vertices[0], sfColor));
        batch.append(sf::Vertex(vertices[2], sfColor));
        batch.append(sf::Vertex(vertices[3], sfColor));
    }

    static void appendTriangleToVertices(const sf::Vector2f& a, const sf::Vector2f& b, const sf::Vector2f& c,
        const MgeColor& color, sf::VertexArray& batch)
    {
        const sf::Color& sfColor { color.r, color.g, color.b, color.a};
        batch.setPrimitiveType(sf::PrimitiveType::Triangles);
        batch.append(sf::Vertex(a, sfColor));
        batch.append(sf::Vertex(b, sfColor));
        batch.append(sf::Vertex(c, sfColor));
    }

    static sf::Vector2f rotatePoint(sf::Vector2f p, float rad)
    {
        float c = cosf(rad);
        float s = sinf(rad);
        return {
            p.x * c - p.y * s,
            p.x * s + p.y * c
        };
    }

    static void appendRectangleToVertices(const Mge::Rectangle<float>& rectanglesFloat, const MgeColor& mgeColor, sf::VertexArray& batch)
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

static MlVerticesObject* getMlVertices(std::weak_ptr<MgeLayerObject>& vertices) noexcept
{
    auto vert = vertices.lock();
    if (!vert || !std::holds_alternative<MlVerticesObject>(vert->data))
    {
        _ASSERT(false);
        return nullptr;
    }
    return &std::get<MlVerticesObject>(vert->data);
}

MgeDrawable::MgeDrawable(size_t layer)
{
    MAIN_THREAD_GUARD;
    MlVerticesObject vertices;
    vertices.m_batch.setPrimitiveType(sf::PrimitiveType::Triangles);
    auto newDrawable = std::make_shared<MgeLayerObject>(MgeLayerObject{ Mge::getDefaultZPosition(), layer, std::move(vertices)});
    ML_wrapper::getGlobalMlWrapper()->addMgeLayerObject(newDrawable);
    m_vertices = newDrawable;
}

MgeDrawable::MgeDrawable(const FSize& size, const FPoint& absolutePositionOffset, size_t layer, const MgeColor& color, float rotation)
{
    MAIN_THREAD_GUARD;
    sf::VertexArray convertedShapes;
    Mge::Rectangle<float> rectangle = { absolutePositionOffset, size, rotation };
    appendRectangleToVertices(rectangle, color,  convertedShapes);
    m_alpha = color.a;
    MlVerticesObject vertices;
    vertices.m_batch.setPrimitiveType(sf::PrimitiveType::Triangles);
    vertices.m_batch = convertedShapes;

    auto newDrawable = std::make_shared<MgeLayerObject>(MgeLayerObject{ Mge::getDefaultZPosition(), layer, std::move(vertices) });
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

MgeDrawable& MgeDrawable::operator=(const MgeDrawable& other)
{
    MAIN_THREAD_GUARD;
    if (this == &other)
        return *this;

    auto drawableOther = other.m_vertices.lock();
    if (!drawableOther)
        return *this;

    auto drawableThis = m_vertices.lock();
    if (!drawableThis)
    {
        _ASSERT(false);
        return *this;
    }

    if (std::holds_alternative<MlVerticesObject>(drawableOther->data))
    {
        auto& data = std::get<MlVerticesObject>(drawableOther->data);
        drawableThis->data = data;
    }
    else if (std::holds_alternative<sf::Sprite>(drawableOther->data))
    {
        auto& data = std::get<sf::Sprite>(drawableOther->data);
        drawableThis->data = data;
    }
    else if (std::holds_alternative<sf::Text>(drawableOther->data))
    {
        auto& data = std::get<sf::Text>(drawableOther->data);
        drawableThis->data = data;
    }
    else
    {
        _ASSERT(false); //invalid object
        return *this;
    }

    m_absolutePositionOffset = other.m_absolutePositionOffset;
    m_rotation = other.m_rotation;
    m_alpha = other.m_alpha;
    m_isVisible = other.m_isVisible;
    return *this;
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
            appendRectangleToVertices(rectangle, color, convertedShapes);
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
    auto vertices = m_vertices.lock();
    if (!vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }

    auto& batch = std::get<MlVerticesObject>(vertices->data).m_batch;
    appendTriangleToVertices(
        { static_cast<float>(polygon.m_a.x), static_cast<float>(polygon.m_a.y) },
        { static_cast<float>(polygon.m_b.x), static_cast<float>(polygon.m_b.y) },
        { static_cast<float>(polygon.m_c.x), static_cast<float>(polygon.m_c.y) },
        color, batch);
}

void MgeDrawable::addPolygons(const std::vector<DPolygon>& polygons, const MgeColor& color)
{
    auto vertices = m_vertices.lock();

    if (!vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }

    auto& batch = std::get<MlVerticesObject>(vertices->data).m_batch;
    for (const auto& polygon : polygons)
    {
        appendTriangleToVertices(
            { static_cast<float>(polygon.m_a.x), static_cast<float>(polygon.m_a.y) },
            { static_cast<float>(polygon.m_b.x), static_cast<float>(polygon.m_b.y) },
            { static_cast<float>(polygon.m_c.x), static_cast<float>(polygon.m_c.y) },
            color,
            batch);
    }
}

void MgeDrawable::addLine(const FLine& line, float width, const MgeColor& color)
{
    auto vertices = m_vertices.lock();
    if (!vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }

    auto& batch = std::get<MlVerticesObject>(vertices->data).m_batch;
    appendLineToVertices( { line.p1.x, line.p1.y }, { line.p2.x, line.p2.y }, width, color, batch);
}

void MgeDrawable::addSimplePath(const Mge::Path<float>& path, float width, const MgeColor& color)
{
    auto vertices = m_vertices.lock();
    if (!vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }

    const auto& points = path.get();
    if (points.size() < 2)
        return;

    auto& batch = std::get<MlVerticesObject>(vertices->data).m_batch;

    for (size_t i = 0; i + 1 < points.size(); ++i)
    {
        appendLineToVertices({ points[i].x, points[i].y },{ points[i + 1].x, points[i + 1].y },
            width, color, batch);
    }
}

void MgeDrawable::addCurve(const MgeCurve& curve, const MgeColor& color)
{    
    auto vertices = m_vertices.lock();
    if (!vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }

    auto& content = std::get<MlVerticesObject>(vertices->data).m_batch;

    // Compute miter offsets
    std::vector<sf::Vector2f> offsets;
    size_t segmentsCount = curve.getSegmentCount();
    offsets.reserve(segmentsCount + 1);

    const std::vector<FPoint>& pathPoints = curve.getPath().get();
    std::vector<sf::Vector2f> sampledPoints;

    for (const auto& point : pathPoints)
        sampledPoints.emplace_back(point.x, point.y);

    sf::Color sfColor(color.r, color.g, color.b, color.a);

    for (int i = 0; i <= segmentsCount; ++i)
    {
        sf::Vector2f prevDir, nextDir;

        if (i == 0)
        {
            // Start point: pretend prevDir = nextDir
            nextDir = sampledPoints[1] - sampledPoints[0];
            prevDir = nextDir;
        }
        else if (i == segmentsCount)
        {
            // End point: pretend nextDir = prevDir
            prevDir = sampledPoints[i] - sampledPoints[i - 1];
            nextDir = prevDir;
        }
        else
        {
            prevDir = sampledPoints[i] - sampledPoints[i - 1];
            nextDir = sampledPoints[i + 1] - sampledPoints[i];
        }

        // Normalize directions
        float lenPrev = std::sqrt(prevDir.x * prevDir.x + prevDir.y * prevDir.y);
        float lenNext = std::sqrt(nextDir.x * nextDir.x + nextDir.y * nextDir.y);
        if (lenPrev != 0.f) prevDir /= lenPrev;
        if (lenNext != 0.f) nextDir /= lenNext;

        // Compute tangent and miter
        sf::Vector2f tangent = prevDir + nextDir;
        float tLen = std::sqrt(tangent.x * tangent.x + tangent.y * tangent.y);
        if (tLen == 0.f) tangent = sf::Vector2f(-prevDir.y, prevDir.x);
        else tangent /= tLen;

        sf::Vector2f miter(-tangent.y, tangent.x);
        float dot = prevDir.x * miter.x + prevDir.y * miter.y;
        offsets.push_back(miter * curve.getThickness());
    }

    // Precompute left/right vertices
    std::vector<sf::Vector2f> left, right;
    left.reserve(segmentsCount + 1);
    right.reserve(segmentsCount + 1);
    for (int i = 0; i <= segmentsCount; ++i)
    {
        left.push_back(sampledPoints[i] + offsets[i]);
        right.push_back(sampledPoints[i] - offsets[i]);
    }

    // Build triangles per segment
    for (int i = 0; i < segmentsCount; ++i)
    {
        // Triangle 1
        content.append(sf::Vertex(left[i], sfColor));
        content.append(sf::Vertex(right[i], sfColor));
        content.append(sf::Vertex(right[i + 1], sfColor));

        // Triangle 2
        content.append(sf::Vertex(left[i], sfColor));
        content.append(sf::Vertex(right[i + 1], sfColor));
        content.append(sf::Vertex(left[i + 1], sfColor));
    }  
}

void MgeDrawable::addArcPolygons(const FPoint& center, double radius, double angleDeg, size_t segments, double rotationDeg, const MgeColor& color)
{
    _ASSERT(radius > 0.0);
    _ASSERT(segments >= 1 && segments <= MGE_PAINTER_WRONG_ARC_VALUE);
    auto vertices = m_vertices.lock();
    if (radius <= 0.0 || segments == 0 || !vertices || !std::holds_alternative<MlVerticesObject>(vertices->data))
    {
        _ASSERT(false);
        return;
    }
    auto& batch = std::get<MlVerticesObject>(vertices->data).m_batch;


    segments = std::min<std::size_t>(segments, MGE_PAINTER_WRONG_ARC_VALUE);
    angleDeg = std::clamp(angleDeg, 0.0, 360.0);

    if (angleDeg == 0.0)
        return;


    const double start = rotationDeg * Mge::PI / 180.0;
    const double sweep = angleDeg * Mge::PI / 180.0;
    const double step = sweep / static_cast<double>(segments);

    const sf::Vector2f centerPoint(
        static_cast<float>(center.x),
        static_cast<float>(center.y));

    const sf::Color sfColor(color.r, color.g, color.b, color.a);

    batch.setPrimitiveType(sf::PrimitiveType::Triangles);

    sf::Vector2f previousPoint;

    for (size_t i = 0; i <= segments; ++i)
    {
        const double angle = start + step * static_cast<double>(i);

        sf::Vector2f currentPoint(
            static_cast<float>(center.x + radius * std::cos(angle)),
            static_cast<float>(center.y + radius * std::sin(angle)));

        if (i > 0)
        {
            // Triangle connecting the center and two consecutive arc points.
            batch.append(sf::Vertex(centerPoint, sfColor));
            batch.append(sf::Vertex(previousPoint, sfColor));
            batch.append(sf::Vertex(currentPoint, sfColor));
        }

        previousPoint = currentPoint;
    }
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

