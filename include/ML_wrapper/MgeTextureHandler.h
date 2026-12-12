#pragma once
#include <unordered_map>
#include <utility>

#include "BasicTypes.h"
#include "GraphicDependencies.h"

namespace sf
{
	class Texture;
}

class MgeTextureHandler
{
	friend class MgeImage;
	static void removeTexture(TextureId textureId);
	static const sf::Texture& appendTexture(const MgeImage& image);
	[[nodiscard]] static mgeType::Size<int> getTextureSize(TextureId id);
	static void clearAllTextures();
	MgeTextureHandler() = delete;
};

