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

namespace Mge
{
	template<typename T>
	class Shape
	{
	public:
		Shape(Mge::Point<T> newPosition = Mge::Point<T>(), float newRotation = 0.0f)
			: absolutePosition(newPosition), m_rotation(newRotation)
		{}
		Mge::Point<T> getPosition() const { return absolutePosition; }
		void setShapeAbsolutePosition(Mge::Point<T> newPosition) noexcept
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
		Mge::Point<T> absolutePosition; // default position at origin
		float m_rotation = 0.0f; // in degrees
		SHAPE_TYPE m_type = SHAPE_TYPE::UNDEFINED;
	};

	template<typename T>
	class Polygon : public Shape<T>
	{
	public:
		Polygon()
			: Shape<T>(Mge::Point<T>(), 0.0)
		{};

		Polygon(const Mge::Point<T>& a, const Mge::Point<T>& b, const Mge::Point<T>& c, double rotation = 0.0)
			: m_a(a), m_b(b), m_c(c), Shape<T>(a, rotation)
		{}

	private:
		Mge::Point<T>& m_a;
		Mge::Point<T>& m_b;
		Mge::Point<T>& m_c;
	};

	template<typename T>
	class Rectangle : public Shape<T>
	{
	private:
	protected:
		Mge::Size<T> m_size;
	public:
		Rectangle()
			: Shape<T>(Mge::Point<T>(), 0.0)
		{
			m_size = Mge::Size<T>();
			Shape<T>::m_type = SHAPE_TYPE::box;
		};
		Rectangle(Mge::Point<T> newPosition, Mge::Size<T> newSize, float newRotation = 0.0f)
			: Shape<T>(newPosition, newRotation)
		{
			m_size = newSize;
			Shape<T>::m_type = SHAPE_TYPE::box;
		};

		Mge::Size<T> getSize() const { return m_size; }
		void setSize(Mge::Size<T> newSize)
		{ 
			m_size = newSize;
		}

		//return the center of the rectangle, taking into account its m_rotation (absolute position)
		Mge::Point<T> getCenter() const
		{
			auto rotation = Shape<T>::getRotation();
			if (rotation == 0.0f)
				return Mge::Point<T>(Shape<T>::getPosition().x + m_size.width / 2, Shape<T>::getPosition().y + m_size.height / 2);
			else
			{
				constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.f;
				const float rad = rotation * DEG_TO_RAD;
				const float cosA = std::cos(rad);
				const float sinA = std::sin(rad);
				// Calculate the center of the rectangle before m_rotation
				Mge::Point<T> centerBeforeRotation(Shape<T>::getPosition().x + m_size.width / 2, Shape<T>::getPosition().y + m_size.height / 2);
				// Rotate the center point around the rectangle's position
				T rotatedX = (centerBeforeRotation.x - Shape<T>::getPosition().x) * cosA - (centerBeforeRotation.y - Shape<T>::getPosition().y) * sinA + Shape<T>::getPosition().x;
				T rotatedY = (centerBeforeRotation.x - Shape<T>::getPosition().x) * sinA + (centerBeforeRotation.y - Shape<T>::getPosition().y) * cosA + Shape<T>::getPosition().y;
				return Mge::Point<T>(rotatedX, rotatedY);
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
		Circle(Mge::Point<T> newPosition, T newRadius)
			: Shape<T>(newPosition, 0.f), radius(newRadius)
		{
			Shape<T>::m_type = SHAPE_TYPE::circle;
		};

		T getRadius() const noexcept
		{ return radius; }
	};
}

template<typename T>
using SHAPE_VARIANT = std::variant<Mge::Rectangle<T>, Mge::Circle<T>>;

using FPolygon = Mge::Polygon<float>;
using DPolygon = Mge::Polygon<double>;
using IPolygon = Mge::Polygon<int>;

using FRectangle = Mge::Rectangle<float>;
using DRectangle = Mge::Rectangle<double>;
using IRectangle = Mge::Rectangle<int>;

