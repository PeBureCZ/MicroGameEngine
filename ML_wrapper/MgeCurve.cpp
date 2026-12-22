#include "MgeCurve.h"

namespace CurveInterpretation
{
    static FPoint bezierPoint(float t, const FPoint& P0, const FPoint& P1, const FPoint& P2, const FPoint& P3)
    {
        float u = 1.f - t;
        return u * u * u * P0 +
            3.f * u * u * t * P1 +
            3.f * u * t * t * P2 +
            t * t * t * P3;
    }

    // Arc-length sampling table
    struct BezierSample
    {
        float t;
        float length;
    };

    static std::vector<BezierSample> buildLengthTable(const FPoint& P0, const FPoint& P1,
        const FPoint& P2, const FPoint& P3, int samples, float& totalLength)
    {
        std::vector<BezierSample> table;
        table.reserve(samples + 1);

        totalLength = 0.0f;

        FPoint prev = bezierPoint(0.f, P0, P1, P2, P3);
        table.push_back({ 0.f, 0.f });

        for (int i = 1; i <= samples; ++i)
        {
            float t = i / static_cast<float>(samples);
            FPoint curr = bezierPoint(t, P0, P1, P2, P3);

            FPoint diff = curr - prev;
            float segLen = std::sqrt(diff.x * diff.x + diff.y * diff.y);

            totalLength += segLen;
            table.push_back({ t, totalLength });

            prev = curr;
        }

        return table;
    }

    // Find t for given arc length (linear search + interpolation)
    static float findT(float targetLength, const std::vector<BezierSample>& table)
    {
        for (size_t i = 1; i < table.size(); ++i)
        {
            if (table[i].length >= targetLength)
            {
                float l1 = table[i - 1].length;
                float l2 = table[i].length;
                float t1 = table[i - 1].t;
                float t2 = table[i].t;

                float alpha = (targetLength - l1) / (l2 - l1);
                return t1 + alpha * (t2 - t1);
            }
        }
        return 1.0f;
    }

    static float distanceFromLine(const FPoint& P, const FPoint& A, const FPoint& B)
    {
        FPoint AB = B - A;
        FPoint AP = P - A;
        float area = std::abs(AB.x * AP.y - AB.y * AP.x);
        float len = std::sqrt(AB.x * AB.x + AB.y * AB.y);

        return (len > 0.f) ? area / len : 0.f;
    }
}

MgeCurve::MgeCurve(const FPoint& P0, const FPoint& P1, const FPoint& P2, const FPoint& P3, float thick,
    float desiredSegmentLength)
{
    rebuild(P0, P1, P2, P3, thick, desiredSegmentLength);
}

void MgeCurve::rebuild(const FPoint& P0, const FPoint& P1, const FPoint& P2, const FPoint& P3, float thick, float desiredSegmentLength)
{
    m_thickness = thick;
    m_positions[0] = P0;
    m_positions[1] = P1;
    m_positions[2] = P2;
    m_positions[3] = P3;

    FPoint absoluteP1 = P0 + P1;
    FPoint absoluteP2 = P0 + P2;
    FPoint absoluteP3 = P0 + P3;

    //make as absolute

    // Build arc-length table
    const int tableSamples = 100;
    auto table = CurveInterpretation::buildLengthTable(P0, absoluteP1, absoluteP2, absoluteP3, tableSamples, m_totalLength);

    // Determine number of segments
    float d1 = CurveInterpretation::distanceFromLine(absoluteP1, P0, absoluteP3);
    float d2 = CurveInterpretation::distanceFromLine(absoluteP2, P0, absoluteP3);
    float curvature = (std::max)(d1, d2);

    constexpr float epsilon = 0.01f;

    if (curvature < epsilon)
        m_segmentsCount = 1;
    else
    {
        int lengthSegments = static_cast<int>(m_totalLength / desiredSegmentLength);
        int curvatureSegments = static_cast<int>(curvature * 0.5f); // tweak

        m_segmentsCount = (std::max)(1, (std::max)(lengthSegments, curvatureSegments));
    }
    m_segmentLength = m_totalLength / m_segmentsCount;

    // Compute positions along the curve
    auto& samplePoints = m_sampledPoints.edit();
    samplePoints.clear();
    samplePoints.reserve(m_segmentsCount + 1);
    for (int i = 0; i <= m_segmentsCount; ++i)
    {
        float t = findT(i * m_segmentLength, table);
        FPoint Px = CurveInterpretation::bezierPoint(t, P0, absoluteP1, absoluteP2, absoluteP3);
        samplePoints.emplace_back(Px.x, Px.y);
    }
}

float MgeCurve::getLength() const
{
    return m_totalLength;
}

float MgeCurve::getThickness() const noexcept
{
    return m_thickness;
}

Mge::Point<float> MgeCurve::getPositionAt(float distance) const
{
    const auto& sampledPoints = m_sampledPoints.get();
    if (sampledPoints.empty())
        return {};

    constexpr float epsilon = 0.0001f;

    if (distance <= 0.f || m_segmentLength <= epsilon)
    {
        _ASSERT(distance > -epsilon); //wrong distance
        auto& point = sampledPoints.front();
        return { point.x, point.y };
    }

    if (distance >= m_totalLength)
    {
        _ASSERT(distance == m_totalLength); //wrong distance
        auto& point = sampledPoints.back();
        return { point.x, point.y };
    }

    float segment = distance / m_segmentLength;
    size_t index = static_cast<size_t>(segment);
    index = (sampledPoints.size() > 1)
        ? (std::min)(index, sampledPoints.size() - 2)
        : 0;

    float t = segment - (float)index;

    if (index + 1 >= sampledPoints.size())
    {
        _ASSERT(false);
        auto& point = sampledPoints.back();
        return { point.x, point.y };
    }

    const auto& A = sampledPoints[index];
    const auto& B = sampledPoints[index + 1];
    const auto result = A + (B - A) * t;
    return { result.x, result.y };
}

Mge::Point<float> MgeCurve::pointAtPercent(float percent) const
{
    float distance = percent * m_totalLength;
    return getPositionAt(distance);
}

size_t MgeCurve::getSegmentCount() const noexcept
{
    return m_segmentsCount;
}

[[nodiscard]] Mge::Point<float> MgeCurve::pointAtSegment(size_t segmentIndex) const
{
    const auto& sampledPoints = m_sampledPoints.get();
    if (segmentIndex >= m_segmentsCount)
    {
        _ASSERT(false);
        auto& point = sampledPoints.back();
        return { point.x, point.y };
    }

    const auto& findedSegment = sampledPoints[segmentIndex];
    return { findedSegment.x, findedSegment.y };
}

[[nodiscard]] const Mge::Path<float>& MgeCurve::getPath() const
{
    return m_sampledPoints;
}

std::optional<FPoint> MgeCurve::getCurvePoint(size_t curvePoint) const
{
    _ASSERT(curvePoint >= 4); //invalid index
    if (curvePoint < 4)
        return m_positions[curvePoint];
    return std::nullopt;
}