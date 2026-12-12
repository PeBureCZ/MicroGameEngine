#include "MgeTextureHandler.h"

#include "MgeImage.h"

namespace
{
    using TEXTURE_COUNT = size_t;
    using TEXTURE_OBJECT = std::pair<TEXTURE_COUNT, sf::Texture>;
    using TEXTURES = std::unordered_map<TextureId, TEXTURE_OBJECT>;
    TEXTURES m_textures;
}

void MgeTextureHandler::removeTexture(TextureId textureId)
{
    // decrease reference count
    auto texIt = m_textures.find(textureId);
    if (texIt != m_textures.end())
    {
        texIt->second.first--;

        if (texIt->second.first == 0) // nobody uses this texture anymore → remove it
            m_textures.erase(texIt);
    }
    else
        _ASSERT(false); // texture id does not exist
}

const sf::Texture& MgeTextureHandler::appendTexture(const MgeImage& image)
{
    auto textureId = image.getTextureID();

    auto texture_it = std::find_if(m_textures.begin(), m_textures.end(), [textureId](const auto& entry)
        { return textureId == entry.first;  });

    if (texture_it != m_textures.end())
    {
        texture_it->second.first++; //increase counter
        return texture_it->second.second;
    }
    else
    {
        sf::Texture texture;
        if (!texture.loadFromFile(textureId.getFilesystemPath()))
            _ASSERT(false); //file not found
        else
        {
            m_textures.insert({ textureId, std::make_pair(1, std::move(texture)) });
            return m_textures[textureId].second;
        }
    }

    static sf::Texture empty;
    return empty;
}

ISize MgeTextureHandler::getTextureSize(TextureId id)
{
    for (const auto& texture : m_textures)
    {
        if (texture.first.getPath() == id.getPath())
        {
            sf::Vector2u texSize = texture.second.second.getSize();
            static mgeType::Size<int> size;
            size.width = static_cast<int>(texSize.x);
            size.height = static_cast<int>(texSize.y);
            return size;
        }
    }
    _ASSERT(false); //texture not found - maybe not loaded yet
    return mgeType::Size<int>();
}

void MgeTextureHandler::clearAllTextures()
{
    m_textures.clear();
}
