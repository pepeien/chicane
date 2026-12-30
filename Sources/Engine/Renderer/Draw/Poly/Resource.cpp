#include "Chicane/Renderer/Draw/Poly/Resource.hpp"

namespace Chicane
{
    namespace Renderer
    {
        bool DrawPolyResource::isEmpty() const
        {
            return m_draws.empty() || m_vertices.empty();
        }

        const DrawPolyResource::Draws& DrawPolyResource::getDraws() const
        {
            return m_draws;
        }

        const Vertex::List& DrawPolyResource::getVertices() const
        {
            return m_vertices;
        }

        const Vertex::Indices& DrawPolyResource::getIndices() const
        {
            return m_indices;
        }

        const DrawPolyResource::GlyphOutlines& DrawPolyResource::getGlyphOutlines() const
        {
            return m_glyphOutlines;
        }

        Draw::Id DrawPolyResource::findId(const DrawPolyData& inData)
        {
            if (!inData.reference.isEmpty())
            {
                return findId(inData.reference);
            }

            return findHash(
                inData.indices.data(),
                inData.indices.size() * sizeof(Vertex::Index),
                inData.vertices.data(),
                inData.vertices.size() * sizeof(Vertex)
            );
        }

        Draw::Id DrawPolyResource::findId(const Draw::Reference& inReference)
        {
            const auto& found = m_draws.find(inReference);

            if (found == m_draws.end())
            {
                return Draw::InvalidId;
            }

            return found->second.id;
        }

        const DrawPoly& DrawPolyResource::getDraw(const Draw::Reference& inReference)
        {
            if (findId(inReference) <= Draw::InvalidId)
            {
                return DrawPoly::sEmpty();
            }

            return m_draws.at(inReference);
        }

        const DrawPoly& DrawPolyResource::getDraw(Draw::Id inId)
        {
            for (const auto& [reference, draw] : m_draws)
            {
                if (draw.id != inId)
                {
                    continue;
                }

                return draw;
            }

            return DrawPoly::sEmpty();
        }

        Draw::Id DrawPolyResource::add(DrawPolyType inType, const DrawPolyData& inData)
        {
            const bool bIsImmediate = inType == DrawPolyType::e3D && inData.reference.isEmpty();

            if (!bIsImmediate)
            {
                reset();

                const Draw::Id id = findId(inData);

                if (id > Draw::InvalidId)
                {
                    return id;
                }
            }

            DrawPoly draw;
            draw.id       = static_cast<Draw::Id>(m_draws.size());
            draw.mode     = inData.mode;
            draw.topology = inData.topology;
            draw.reference =
                inData.reference.isEmpty() ? generateInternalReference(draw.mode, draw.id) : inData.reference;

            draw.vertexStart = m_vertices.empty() ? 0U : m_vertices.size();
            draw.vertexCount = inData.vertices.size();
            draw.indexStart  = m_indices.empty() ? 0U : m_indices.size();
            draw.indexCount  = inData.indices.size();
            draw.flags       = inData.vertices.empty() ? DrawPolyFlags::OpaqueCoverage : DrawPolyFlags::None;

            for (const Vertex& vertex : inData.vertices)
            {
                if (vertex.color.w >= 0.99f)
                {
                    draw.flags |= DrawPolyFlags::OpaqueCoverage;

                    continue;
                }

                if (vertex.color.w >= 0.01f)
                {
                    draw.flags |= DrawPolyFlags::TranslucentCoverage;
                }
            }

            m_draws.emplace(draw.reference, draw);

            m_vertices.reserve(m_vertices.size() + inData.vertices.size());
            m_vertices.insert(m_vertices.end(), inData.vertices.begin(), inData.vertices.end());

            m_indices.reserve(m_indices.size() + inData.indices.size());
            m_indices.insert(m_indices.end(), inData.indices.begin(), inData.indices.end());

            if (!bIsImmediate)
            {
                m_stableVertexCount = m_vertices.size();
                m_stableIndexCount  = m_indices.size();

                addHash(
                    inData.indices.data(),
                    inData.indices.size() * sizeof(Vertex::Index),
                    inData.vertices.data(),
                    inData.vertices.size() * sizeof(Vertex),
                    draw.id
                );
            }

            return draw.id;
        }

        Draw::Id DrawPolyResource::findGlyph(const Draw::Reference& inReference) const
        {
            const auto& found = m_glyphs.find(inReference);

            if (found == m_glyphs.end())
            {
                return Draw::InvalidId;
            }

            return found->second;
        }

        Draw::Id DrawPolyResource::addGlyph(const DrawGlyphData& inData)
        {
            if (inData.reference.isEmpty())
            {
                return Draw::InvalidId;
            }

            const Draw::Id id = findGlyph(inData.reference);

            if (id > Draw::InvalidId)
            {
                return id;
            }

            const Draw::Id offset = static_cast<Draw::Id>(m_glyphOutlines.size());
            const Draw::Id count  = static_cast<Draw::Id>(inData.points.size() / 3);

            m_glyphOutlines.reserve(m_glyphOutlines.size() + GlyphHeaderSize + (count * GlyphCurveSize));

            m_glyphOutlines.push_back(inData.boundsMin.x);
            m_glyphOutlines.push_back(inData.boundsMin.y);
            m_glyphOutlines.push_back(inData.boundsMax.x);
            m_glyphOutlines.push_back(inData.boundsMax.y);
            m_glyphOutlines.push_back(static_cast<float>(count));
            m_glyphOutlines.push_back(0.0f);

            for (Draw::Id i = 0; i < count * 3; i++)
            {
                m_glyphOutlines.push_back(inData.points[i].x);
                m_glyphOutlines.push_back(inData.points[i].y);
            }

            m_glyphs.emplace(inData.reference, offset);

            markAsDirty();

            return offset;
        }

        void DrawPolyResource::reset()
        {
            if (isVolatile())
            {
                m_draws.clear();
                m_vertices.clear();
                m_indices.clear();
                m_glyphs.clear();
                m_glyphOutlines.clear();

                m_stableVertexCount = 0;
                m_stableIndexCount  = 0;

                clearHashes();
                markAsDirty();

                return;
            }

            bool bHasImmediate = false;

            for (auto it = m_draws.begin(); it != m_draws.end();)
            {
                if (it->second.vertexStart < m_stableVertexCount)
                {
                    it++;

                    continue;
                }

                bHasImmediate = true;
                it            = m_draws.erase(it);
            }

            if (!bHasImmediate)
            {
                return;
            }

            m_vertices.resize(m_stableVertexCount);
            m_indices.resize(m_stableIndexCount);
        }

        String DrawPolyResource::generateInternalReference(DrawPolyMode inMode, Draw::Id inId) const
        {
            String result = "__internal";

            result.append('_');
            result.append(std::to_string(static_cast<int>(inMode)));
            result.append('_');
            result.append(std::to_string(static_cast<int>(inId)));

            return result;
        }
    }
}