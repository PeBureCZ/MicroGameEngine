#pragma once

#include "SFML/Graphics.hpp"

struct MlVerticesObject
{
    sf::VertexArray m_batch;
    sf::RenderStates m_state; //transform

	void rescale(float scaleX, float scaleY)
    {
		m_scaleX *= scaleX;
		m_scaleY *= scaleY;
        for (size_t i = 0; i < m_batch.getVertexCount(); ++i)
        {
            auto& vertex = m_batch[i];
            vertex.position.x *= scaleX;
            vertex.position.y *= scaleY;
        }
	}

    MlVerticesObject& operator=(MlVerticesObject& other) = default;

	[[nodiscard]] float getScaleX() const noexcept { return m_scaleX; }
	[[nodiscard]] float getScaleY() const noexcept { return m_scaleY; }

private:
    float m_scaleX = 1.f;
    float m_scaleY = 1.f;
};

using Z_POSITION = int64_t;
using LAYER_NUMBER = size_t;
using DRAW_GROUP = int64_t;

struct MgeLayerObject
{
    Z_POSITION zPosition = 0;
    LAYER_NUMBER m_layer = 0;
    std::variant<MlVerticesObject, sf::Sprite, sf::Text> data = {}; // MlVerticesObject
    //draw order inside a layer is (drawGroup, zPosition): objects of one group (eg. one MgeWindow) are drawn together,
    //so zPosition only orders objects inside their group (0 = not grouped)
    DRAW_GROUP drawGroup = 0;

    MgeLayerObject& operator=(MgeLayerObject& other) = delete;
};

struct MgeLayer
{
    LAYER_NUMBER m_layerNumber = 0;
    std::vector<std::shared_ptr<MgeLayerObject>> m_layerObjects;
};

using MGE_LAYERS = std::vector<MgeLayer>;