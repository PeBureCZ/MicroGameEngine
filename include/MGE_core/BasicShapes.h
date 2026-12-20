#pragma once
#include <vector>
#include <variant>
#include "BasicTypes.h"

enum class SHAPE_TYPE
{
	box,
	circle,
	UNDEFINED
};

namespace mgeShape
{
	template<typename T>
	class Shape
	{
	public:
		Shape(mgeType::Point<T> newPosition = mgeType::Point<T>(), float newRotation = 0.0f)
			: absolutePosition(newPosition), m_rotation(newRotation)
		{}
		mgeType::Point<T> getPosition() const { return absolutePosition; }
		void setShapeAbsolutePosition(mgeType::Point<T> newPosition) noexcept
		{ 
			absolutePosition = newPosition;
		}

		float getRotation() const noexcept
		{
			return m_rotation;
		}

		void setRotation(float newRotation)
		{
			m_rotation = newRotation;
		}

		SHAPE_TYPE getType() const noexcept
		{
			return m_type;
		}

		virtual ~Shape() = default;
	protected:
		mgeType::Point<T> absolutePosition; // default position at origin
		float m_rotation = 0.0f; // in degrees
		SHAPE_TYPE m_type = SHAPE_TYPE::UNDEFINED;
	};

	template<typename T>
	class Polygon : public Shape<T>
	{
	public:
		Polygon()
			: Shape<T>(mgeType::Point<T>(), 0.0)
		{};

		Polygon(const mgeType::Point<T>& a, const mgeType::Point<T>& b, const mgeType::Point<T>& c, double rotation = 0.0)
			: m_a(a), m_b(b), m_c(c), Shape<T>(a, rotation)
		{}

	private:
		mgeType::Point<T>& m_a;
		mgeType::Point<T>& m_b;
		mgeType::Point<T>& m_c;
	};

	template<typename T>
	class Rectangle : public Shape<T>
	{
	private:
	protected:
		mgeType::Size<T> m_size;
	public:
		Rectangle()
			: Shape<T>(mgeType::Point<T>(), 0.0)
		{
			m_size = mgeType::Size<T>();
			Shape<T>::m_type = SHAPE_TYPE::box;
		};
		Rectangle(mgeType::Point<T> newPosition, mgeType::Size<T> newSize, float newRotation = 0.0f)
			: Shape<T>(newPosition, newRotation)
		{
			m_size = newSize;
			Shape<T>::m_type = SHAPE_TYPE::box;
		};

		mgeType::Size<T> getSize() const { return m_size; }
		void setSize(mgeType::Size<T> newSize)
		{ 
			m_size = newSize;
		}

		//return the center of the rectangle, taking into account its m_rotation (absolute position)
		mgeType::Point<T> getCenter() const
		{
			auto rotation = Shape<T>::getRotation();
			if (rotation == 0.0f)
				return mgeType::Point<T>(Shape<T>::getPosition().x + m_size.width / 2, Shape<T>::getPosition().y + m_size.height / 2);
			else
			{
				constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.f;
				const float rad = rotation * DEG_TO_RAD;
				const float cosA = std::cos(rad);
				const float sinA = std::sin(rad);
				// Calculate the center of the rectangle before m_rotation
				mgeType::Point<T> centerBeforeRotation(Shape<T>::getPosition().x + m_size.width / 2, Shape<T>::getPosition().y + m_size.height / 2);
				// Rotate the center point around the rectangle's position
				T rotatedX = (centerBeforeRotation.x - Shape<T>::getPosition().x) * cosA - (centerBeforeRotation.y - Shape<T>::getPosition().y) * sinA + Shape<T>::getPosition().x;
				T rotatedY = (centerBeforeRotation.x - Shape<T>::getPosition().x) * sinA + (centerBeforeRotation.y - Shape<T>::getPosition().y) * cosA + Shape<T>::getPosition().y;
				return mgeType::Point<T>(rotatedX, rotatedY);
			}
		}
	};

	template<typename T>
	class Circle : public Shape<T>
	{
	private:
	protected:
		T radius;
	public:
		Circle(mgeType::Point<T> newPosition, T newRadius)
			: Shape<T>(newPosition, 0.f), radius(newRadius)
		{
			Shape<T>::m_type = SHAPE_TYPE::circle;
		};

		T getRadius() const noexcept
		{ return radius; }
	};
}

template<typename T>
using SHAPE_VARIANT = std::variant<mgeShape::Rectangle<T>,mgeShape::Circle<T>>;

using FPolygon = mgeShape::Polygon<float>;
using DPolygon = mgeShape::Polygon<double>;
using IPolygon = mgeShape::Polygon<int>;

using FRectangle = mgeShape::Rectangle<float>;
using DRectangle = mgeShape::Rectangle<double>;
using IRectangle = mgeShape::Rectangle<int>;

