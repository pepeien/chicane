#include "Chicane/Runtime/Scene/Trace/Shape/Mesh.hpp"

#include "Chicane/Box/Model.hpp"
#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Runtime/Scene/Trace/Request.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Utility.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <memory>

namespace Chicane
{
    SceneTraceShapeMesh::SceneTraceShapeMesh(const Box::Mesh* inMesh, Box::Engine* inBox)
        : mesh(inMesh),
          box(inBox)
    {}

    SceneTraceShapeMesh::SceneTraceShapeMesh(Box::Engine& inBox, const FileSystem::Path& inMesh)
        : SceneTraceShapeMesh(inMesh.isEmpty() ? nullptr : inBox.load<Box::Mesh>(inMesh), &inBox)
    {}

    bool SceneTraceShapeMesh::isValid() const
    {
        ensureGeometry();

        return mesh && !m_vertices.empty();
    }

    bool SceneTraceShapeMesh::intersects(const Vec3&     inOrigin,
                                         const Vec3&     inDestination,
                                         const Bounds3D& inBounds,
                                         float&          outEnter) const
    {
        if (!isValid())
        {
            return false;
        }

        const float scale = SceneTraceShapeUtility::axisLength(inOrigin, inDestination);
        if (scale <= FLT_EPSILON)
        {
            return false;
        }

        const Mat4 model = Mat4::sTranslate(inOrigin) * Mat4::sScale(Vec3(scale));

        Bounds3D bounds = getBounds();
        bounds.transform(model);
        if (!bounds.intersects(inBounds))
        {
            return false;
        }

        SceneTraceShapeUtility::closestPointOnSegment(inBounds.getCenter(), inOrigin, inDestination, outEnter);

        return true;
    }

    const Vertex::List& SceneTraceShapeMesh::getVertices() const
    {
        ensureGeometry();

        return m_vertices;
    }

    const Vertex::Indices& SceneTraceShapeMesh::getIndices() const
    {
        ensureGeometry();

        return m_indices;
    }

    const Bounds3D& SceneTraceShapeMesh::getBounds() const
    {
        ensureGeometry();

        return m_bounds;
    }

    void SceneTraceShapeMesh::ensureGeometry() const
    {
        if (m_bHasGeometry)
        {
            return;
        }

        m_bHasGeometry = true;
        m_vertices.clear();
        m_indices.clear();
        m_bounds = Bounds3D();

        if (!mesh)
        {
            return;
        }

        for (const Box::MeshGroup& group : mesh->getGroups())
        {
            const Box::Model* model = box ? box->load<Box::Model>(group.getModel().getSource()) : nullptr;
            if (!model && box)
            {
                model = box->load<Box::Model>(Box::Model::DEFAULT_SOURCE);
            }

            if (!model)
            {
                continue;
            }

            const Box::ModelParsed& parsed = model->getModel(group.getModel().getReference());
            const Mat4&             local  = group.getModelMatrix();
            const Vertex::Index     offset = static_cast<Vertex::Index>(m_vertices.size());

            Vertex::List transformed;
            transformed.reserve(parsed.vertices.size());
            for (const Vertex& vertex : parsed.vertices)
            {
                Vertex copy   = vertex;
                copy.position = local * vertex.position;
                transformed.push_back(copy);
            }

            m_vertices.insert(m_vertices.end(), transformed.begin(), transformed.end());
            m_bounds.add(transformed);

            if (parsed.indices.empty())
            {
                continue;
            }

            m_indices.reserve(m_indices.size() + parsed.indices.size());
            for (const Vertex::Index index : parsed.indices)
            {
                m_indices.push_back(offset + index);
            }
        }
    }

    SceneTraceRequest SceneTraceRequest::sMesh(const Box::Mesh* inMesh, float inCellSize)
    {
        SceneTraceRequest request;
        request.shape    = std::make_shared<SceneTraceShapeMesh>(inMesh);
        request.cellSize = std::max(inCellSize, FLT_EPSILON);

        return request;
    }

    SceneTraceRequest SceneTraceRequest::sMesh(Box::Engine& inBox, const Box::Mesh* inMesh, float inCellSize)
    {
        SceneTraceRequest request;
        request.shape    = std::make_shared<SceneTraceShapeMesh>(inMesh, &inBox);
        request.cellSize = std::max(inCellSize, FLT_EPSILON);

        return request;
    }

    SceneTraceRequest SceneTraceRequest::sMesh(const Vec3&      inOrigin,
                                               const Vec3&      inDestination,
                                               const Box::Mesh* inMesh,
                                               float            inCellSize)
    {
        SceneTraceRequest request = sMesh(inMesh, inCellSize);
        request.origin            = inOrigin;
        request.destination       = inDestination;

        return request;
    }

    SceneTraceRequest SceneTraceRequest::sMesh(
        Box::Engine& inBox, const Vec3& inOrigin, const Vec3& inDestination, const Box::Mesh* inMesh, float inCellSize)
    {
        SceneTraceRequest request = sMesh(inBox, inMesh, inCellSize);
        request.origin            = inOrigin;
        request.destination       = inDestination;

        return request;
    }

    SceneTraceRequest SceneTraceRequest::sMesh(Box::Engine& inBox, const FileSystem::Path& inMesh, float inCellSize)
    {
        SceneTraceRequest request;
        request.shape    = std::make_shared<SceneTraceShapeMesh>(inBox, inMesh);
        request.cellSize = std::max(inCellSize, FLT_EPSILON);

        return request;
    }

    SceneTraceRequest SceneTraceRequest::sMesh(Box::Engine&            inBox,
                                               const Vec3&             inOrigin,
                                               const Vec3&             inDestination,
                                               const FileSystem::Path& inMesh,
                                               float                   inCellSize)
    {
        SceneTraceRequest request = sMesh(inBox, inMesh, inCellSize);
        request.origin            = inOrigin;
        request.destination       = inDestination;

        return request;
    }
}
