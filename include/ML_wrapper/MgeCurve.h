#pragma once

#include <vector>
#include <cmath>
#include <cstdlib>
#include <optional>

#include "BasicTypes.h"

class MgeCurve
{
public:
    MgeCurve() = default;

    //P0 = absolute, P1-P3 = relative
    MgeCurve(const FPoint& P0, const FPoint& P1, const FPoint& P2, const FPoint& P3, float thick = 1.f,
        float desiredSegmentLength = 20.f);

    MgeCurve(MgeCurve&&) = default;
    MgeCurve& operator=(MgeCurve&&) = default;
    MgeCurve(MgeCurve&) = default;
    MgeCurve& operator=(MgeCurve&) = default;
    ~MgeCurve() = default;

    [[nodiscard]] float getLength() const;

    [[nodiscard]] FPoint getPositionAt(float distance) const;
    [[nodiscard]] FPoint pointAtPercent(float percent) const;
    [[nodiscard]] size_t getSegmentCount() const noexcept;
    [[nodiscard]] FPoint pointAtSegment(size_t segmentIndex) const;
    [[nodiscard]] const Mge::Path<float>& getPath() const;
    [[nodiscard]] float getThickness() const noexcept;

    //P0 = absolute, P1-P3 = relative
    void rebuild(const FPoint& P0, const FPoint& P1, const FPoint& P2, const FPoint& P3, float thick = 1.f,
        float desiredSegmentLength = 20.f);

    //Curve definition point (P0, P1, P2, P3), need index from 0-3
    [[nodiscard]] std::optional<FPoint> getCurvePoint(size_t curvePoint) const;

private:
    Mge::Path<float> m_sampledPoints;
    float m_totalLength = 0.f;

private:
    size_t m_segmentsCount = 0;
    float m_segmentLength = 0.f;
    float m_thickness = 1.0f;
    FPoint m_positions[4];
};
