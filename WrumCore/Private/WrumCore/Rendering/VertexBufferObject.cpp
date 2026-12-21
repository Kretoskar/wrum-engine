#include "PCH.h"
#include "WrumCore/Rendering/VertexBufferObject.h"

#include <cassert>

namespace Wrum
{
    VertexBufferObject::VertexBufferObject(const float* vertices, long long size)
    {
        Init(vertices, size);
    }

    VertexBufferObject::VertexBufferObject(const Vertices& vertices)
    {
        Init(vertices);
    }

    void VertexBufferObject::Init(const float* vertices, long long size, u32 usage)
    {
        if (_id == 0)
        {
            glGenBuffers(1, &_id);
        }
        
        glBindBuffer(GL_ARRAY_BUFFER, _id);
        glBufferData(GL_ARRAY_BUFFER, size, vertices, usage);
        _vertexCount = 0;
    }

    void VertexBufferObject::Init(const Vertices& vertices, u32 usage)
    {
        const size_t count = vertices.Positions.size();
        ASSERT(vertices.Normals.size() == count);
        ASSERT(vertices.Colors.size() == count);
        ASSERT(vertices.TexUVs.size() == count);

        const size_t attributeSize = count * sizeof(Vec3);
        const size_t uvSize = count * sizeof(Vec2);
        
        Init(nullptr, 3 * attributeSize + uvSize, usage);
        _vertexCount = count;
        if (count == 0)
        {
            return;
        }
        
        // Store each attribute in its own contiguous block.
        UpdatePositionsAndNormals(vertices);
        glBufferSubData(GL_ARRAY_BUFFER, 2 * attributeSize, attributeSize, vertices.Colors.data());
        glBufferSubData(GL_ARRAY_BUFFER, 3 * attributeSize, uvSize, vertices.TexUVs.data());
    }

    void VertexBufferObject::UpdatePositionsAndNormals(const Vertices& vertices) const
    {
        if (vertices.Positions.size() != _vertexCount || vertices.Normals.size() != _vertexCount)
        {
            LOG_ERROR("Vertex count changed during surface update")
            return;
        }

        Bind();
        const size_t attributeSize = _vertexCount * sizeof(Vec3);
        glBufferSubData(GL_ARRAY_BUFFER, 0, attributeSize, vertices.Positions.data());
        glBufferSubData(GL_ARRAY_BUFFER, attributeSize, attributeSize, vertices.Normals.data());
    }

    VertexBufferObject::VertexBufferObject(const SimpleVertices& vertices)
    {
        Init(vertices);
    }

    void VertexBufferObject::Init(const SimpleVertices& vertices)
    {
        const size_t count = vertices.Positions.size();
        assert(vertices.Colors.size() == count);
        const size_t attributeSize = count * sizeof(Vec3);
        
        Init(nullptr, 2 * attributeSize);
        if (count == 0)
        {
            return;
        }
        
        glBufferSubData(GL_ARRAY_BUFFER, 0, attributeSize, vertices.Positions.data());
        glBufferSubData(GL_ARRAY_BUFFER, attributeSize, attributeSize, vertices.Colors.data());
    }
    void VertexBufferObject::Bind() const
    {
        glBindBuffer(GL_ARRAY_BUFFER, _id);
    }

    void VertexBufferObject::Delete()
    {
        glDeleteBuffers(1, &_id);
        _id = 0;
    }
}
