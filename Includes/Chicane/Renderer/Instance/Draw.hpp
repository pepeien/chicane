#pragma once

#include "Chicane/Core/Mailbox.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Glyph/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/Resource.hpp"
#include "Chicane/Renderer/Draw/Sky/Resource.hpp"
#include "Chicane/Renderer/Draw/Texture/Data.hpp"
#include "Chicane/Renderer/Draw/Texture/Resource.hpp"
#include "Chicane/Renderer/Texture/Streamer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER InstanceDraw
        {
        public:
            DrawPolyResource::Map    polyResources;
            DrawTextureResource      textureResources;
            DrawSkyResource          skyResource;
            TextureStreamer          textureStreamer;
            Mailbox<DrawPolyData>    pendingPolys;
            Mailbox<DrawTextureData> pendingTextures;
            Mailbox<DrawGlyphData>   pendingGlyphs;
            Draw::Reference          fallbackPoly;
            Draw::Reference          fallbackTexture;
        };
    }
}
