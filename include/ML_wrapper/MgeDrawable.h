#pragma once
#include <vector>
#include <variant>  
#include <optional>
#include "graphicdependencies.h"
#include "BasicShapes.h"
#include "BasicTypes.h"
#include "MgeComponents.h"

struct MgeLayerObject;
class MgeCurve;

class MgeDrawable : public MgeBasicComponent
{
public:
    MgeDrawable() = default;
    explicit MgeDrawable(size_t layer);

    //create a basic frame
    MgeDrawable(const FSize& size, const FPoint& absolutePositionOffset, size_t layer, const MgeColor& color, float rotation = 0.f);

    MgeDrawable(const MgeDrawable& other) = delete;
    MgeDrawable(MgeDrawable&& other) noexcept;
	MgeDrawable& operator= (const MgeDrawable& other); 
    MgeDrawable& operator= (MgeDrawable&& other) noexcept;

    void addShape(const SHAPE_VARIANT<float>& shape, const MgeColor& color);
    void addPolygon(const DPolygon& polygons, const MgeColor& color);
    void addPolygons(const std::vector<DPolygon>& polygon, const MgeColor& color);
    void addLine(const FLine& line, float width, const MgeColor& color);
    void addSimplePath(const Mge::Path<float>& path, float width, const MgeColor& color);
    void addCurve(const MgeCurve& curve, const MgeColor& color);
    void addArcPolygons(const FPoint& center, double radius, double angleDeg, size_t segments, double rotationDeg, const MgeColor& color);

    ~MgeDrawable();

    [[nodiscard]] GraphicId getUniqueId() const noexcept;
    void setRotation(float newRotation) noexcept;
    [[nodiscard]] float getRotation() const noexcept;
    [[nodiscard]] bool isValid() const noexcept;

    void setPosition(const FPoint& newPosition); //absolute coordination
    [[nodiscard]] FPoint getPosition() const noexcept; //absolute coordination

    [[nodiscard]] const std::shared_ptr<MgeLayerObject> getVertices() const noexcept;
    void setColor(const MgeColor& newColor);
    void setIsVisible(bool visible) noexcept;
    void moveAbsolutePosition(const FPoint& movedPosBy);

	void rescale(float scaleX, float scaleY) noexcept;
    [[nodiscard]] FSize getScale() const;

    [[nodiscard]] size_t getLayer() const noexcept;
    void setLayer(size_t newLayer);
    void setZPosition(const int64_t newZPosition) noexcept;
    int64_t getZPosition() const noexcept;

    //draw group = primary sort key inside the layer (see MgeLayerObject::drawGroup)
    void setDrawGroup(const int64_t newDrawGroup) noexcept;
    [[nodiscard]] int64_t getDrawGroup() const noexcept;

private:
    std::weak_ptr<MgeLayerObject> m_vertices;
    FPoint m_absolutePositionOffset;
    float m_rotation = 0.0f;
    std::uint8_t m_alpha = 255;
    bool m_isVisible = true;

    void setVerticesColor(const MgeColor& color) noexcept;
    void setVerticesVisible(bool visible) noexcept;
    void removeVertices() noexcept;
};

